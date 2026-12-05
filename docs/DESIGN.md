# DualBank 2: engineering notes

DualBank 2 is a native MPC insert effect (Akai MPC Plugin SDK, VST2, arm32 + arm64) that models the behaviour of a
dual LTC1060 filter bank, with a companion sidechain plugin (DualBank SC Send). This note gives the sources, the
signal flow, the algorithms, the tests, the CPU figures and the limits.

## 1. Sources

| Source | Used for | Confidence |
|---|---|---|
| Sherman Filterbank 2 owner's manual (English, 2001) | controls, switches, routing, harmonics table, ADSR logic, jack normalling | primary source |
| LTC1060 datasheet (Linear Technology) | switched-capacitor operation: f0 = fclk/100 or fclk/50, sampled-data behaviour | confirmed for the chip |
| Published reviews | cross-checks of follower mode, LFO modes, serial/parallel | secondary |

No schematic, service manual or measurement of a hardware unit was available. Values marked *provisional* below come
from the described behaviour. The CALIB page exposes them.

## 2. Hardware-to-DSP map

| Hardware function | DSP model | Status |
|---|---|---|
| INPUT level | gain (centre = unity, +30 dB at 10) into an asymmetric soft clipper; triggers read the post-gain signal | curve provisional |
| HI BOOST / HI CUT | +10 dB shelf before the drive, lowpass after it | values provisional |
| SENSITRIG / LIMIT | threshold halved; soft limiter at -9 dB after the drive | as described |
| FREQ 1 / FREQ 2 | exponential CV, 0.6 Hz to 19.7 kHz | end points provisional |
| RESO 1 / RESO 2 | SVF damping from Q = 1 to slightly negative; Reso Max per filter; op-amp rails bound the oscillation | as described |
| L-B-H 1 / 2 | crossfade of the three SVF outputs | as described |
| CORR 1 / 2 | -B ... 0 ... -B+L+H arithmetic on the SVF outputs | tested |
| HARMONICS | filter 2 CV = filter 1 CV - log2(n), 12 positions | tested |
| PAR <> SER | F2 input = (1-s) in + s F1; main = F2 + (1-s) F1 | tested |
| ADSR | state machine with a fixed transition level; attack not interrupted; RC segments; up to about 40 s | tested |
| Follower | rectifier + attack/release smoother with sensitivity gain | as described |
| AR + VCA | gated attack/release (3 ms minimum); VCA gain = AR + AM x source | as described |
| LFO | 0.02-20 Hz left of centre, 20 Hz-2.5 kHz right; triangle, saw, AR-retriggered | end points provisional |
| FM / AM | expo FM from the driven input or a jack source; AM from filter 2 or a jack source | as described |
| TRACK | period tracker (Schmitt trigger, median, lock); FM = amount (5 = 1:1) | detector provisional |
| + QUINT / + OCTAVE | FM source = input x flip-flop (f/2 square) / full-wave rectified input | provisional |
| Rear jacks | source selectors fed by the sidechain bus (section 4) | as described |
| MIDI features | on-screen controls (MPC effects get no MIDI): speed scales, Clk Trig, Blk ADSR / Blk AR, Man Gate | adapted |
| Clock tone | Hardware engine (section 3) | provisional |
| Feedback, noise | main to input or to FM; FB Tone; noise generator | provisional |

## 3. The two engines

**Reference** runs a zero-delay-feedback state-variable filter (topology-preserving transform) per filter at the
host rate, with `g = tan(pi f0 / fs)` and per-sample cutoff.

**Hardware** updates the same SVF only on clock edges, at fclk = ratio x f0, with the fixed coefficient
`g = tan(pi / ratio)`, and holds the outputs between edges. While fclk is below 44.1 kHz this gives the sampled-data
artefacts of a switched-capacitor filter: aliasing, clock images and the clock tone. Above fclk = fs it switches to
the continuous filter with the same coefficient (the test measures 0.00 dB difference at 1 kHz and 200 Hz). Two
2-pole lowpasses at `fclk / (2 + 0.6 x Suppress)` model the anti-alias and clock suppression filters.

Both engines share the analog-stage models: asymmetric drive, op-amp rails on the integrator states, DC blocking, slow
random drift per filter, and a guard that resets a filter if a state is not finite or above 64.

## 4. Sidechain bus

The MPC host gives an insert effect exactly two inputs, so a VST sidechain bus is not possible. The two plugins
therefore share a bus:

- DualBank SC Send mixes L+R, L or R at a set gain into channel SC 1-4. Thru off mutes the track.
- DualBank 2 reads SC 1-4 on four source selectors: ADSR Trig, AR Trig, FM In and AM In.
- Transport: one 128 KB file in `/dev/shm` (else `/tmp`, else process-local memory). It holds four lock-free
  single-writer rings (relaxed atomic floats plus one release/acquire counter per block). Nothing is opened or
  allocated on the audio thread.
- The reader follows the writer by 0 to 1 host blocks, for either track processing order. It restarts only on fresh
  data, so a stopped sender does not replay its last block.
- Measured with the two real libraries (`tests/sc_e2e.cpp`): the VCA opens 44 samples (sender first) or 176 samples
  (receiver first) after a kick.

32-bit ARM note: on the arm32 build, `fstat()` binds to an old glibc symbol whose `struct stat` layout does not match
the compiler headers. The bus therefore never calls `fstat`. It always calls `ftruncate`, checks the size with
`lseek(SEEK_END)`, and falls back to the process-local bus on failure. `tests/dsp_test.cpp` starts from a 0-byte file.

## 5. Screen and Q-Links

`tools/make_skin.py` lays out every page and writes `skins/` (TUI.json, Q-Links.json, images) from
`build/params.json`. `tools/sherman_panel.py` draws the panel, knobs, keys and lettering, checks the layout and writes
the TUI and Q-Link files. QuadBank uses the same file. `tools/bent_board.py` (the same in every GreasyCratez plugin)
draws the BENT page from `tools/bent_spec.py`.

The layout checks: every knob row is one Q-Link bank of up to four, in line and in order (`RowTopDown`); no other
control is inside a Q-Link frame; nothing overlaps or leaves the 1280 x 628 tab area. The Q-Links are rows because the
layout follows the front panel of the rack unit. Switches are touch keys outside the frames. There are no menu
overlays.

Everything is drawn from code: no photographs and no manufacturer marks.

## 6. BENT parameters

Eight parameters at the end of the list (`b_clkskew`, `b_touch`, `b_loop`, `b_chaos`, `b_leak`, `b_xfm`, `b_rail`,
`b_bend`). With `b_bend` off the engine runs the stock arithmetic (every bend branch is skipped; the bends use their
own random generators), so the output is bit-identical to the stock engine. `tests/dsp_test.cpp` checks this in both
engines. Control values are computed once per chunk (64 samples or less).

| Bend | Model |
|---|---|
| Clk Skew | clock ratio = nominal x 2^(-4 s), coefficient tan(pi / ratio); uneven clock periods; more clock tone; the suppression filter stays at the nominal clock. Reference engine: zero-order hold at the skewed clock. |
| Touch | random cutoff targets per filter at 3-20 Hz, up to +-1.5 octaves; 50 Hz + 100 Hz hum before the drive. |
| Loop | main output -> 40 Hz highpass -> soft saturator -> 32-sample delay -> x 1.6 Loop into the input. |
| Chaos | LFO rate x 2^(5 c (env - 0.3)) (free LFO only); ADSR retrigger at LFO wrap with probability 0.8 c; opposite LFO x envelope offsets on the two filters. |
| Leak | input peak followers; held signal makes the cutoff drop up to 2 octaves per second; a new hit restores it. |
| X-FM | cv1 += 4 x^2 tanh(2 y2[n-1]), cv2 += 4 x^2 tanh(2 y1[n-1]); the cutoff clamp and rails keep it stable. |
| Rail | 9V: rails x 0.5, clipper at 0.45. Starve: rails x 0.32, uneven clipper with a random-walk bias, sputter gate and random 5-85 ms drop-outs. |

Idea sources (no code taken): LTC1060 / MF10 clock-tuned operation (TI application note AN-307), the external-input
feedback patch of classic semi-modular synthesizers, no-input mixing, circuit-bending body contacts and supply
starving.

## 7. Tests

1. `tests/dsp_test.cpp` (60 checks; on Linux also under ASan/UBSan): filter slopes, serial 24 dB/oct, BP-BP null,
   notch depth, correction, Hardware = Reference above the clock boundary, clock tone, self-oscillation bounds,
   harmonics, drive harmonics, ADSR timing and attack skipping, AR gating, triggers, sidechain gating, tracking, LFO
   ranges, bus order, latency and silence, BENT bit-identity and bounds, 35 s random-parameter fuzz.
2. SDK `build.py` (native, arm32, arm64) and validation: 0 errors, 0 warnings, both plugins.
3. SDK `host_sim test`: DualBank 2 PASS (19 pass, 1 warning: about -79 dBFS output with silent input, from the
   modelled hiss and clock tone); DualBank SC Send PASS (20 pass).
4. `tests/sc_e2e.cpp` (Linux, `tools/check_linux.sh`): both real libraries, both processing orders.

## 8. CPU

On the test PC: stereo Hardware engine with FM and tracking at 58 times real time; with every bend on, 49 times.
host_sim: 1.1 % of a 128-frame block on average (desktop CPU). CPU on an MPC is not measured.

## 9. Limits

- Curves without hard data (cutoff end points, LFO range, envelope tapers, drive shape, rails, suppression filter,
  clock ratio) are provisional. CALIB exposes them.
- LTC1060 integrator non-idealities (op-amp GBW, charge injection, offset) are not modelled beyond the sampled-data
  structure, rails and noise.
- The hardware is mono. Stereo mode runs two filter banks with shared modulators. Split = OUT 1 + MAIN.
- Not implemented: LINK between units, pedal input, CV, panel LEDs.
