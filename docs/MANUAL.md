# DualBank 2 manual

DualBank 2 is a dual resonant filter bank effect for Akai MPC standalones (version 0.3.1). DualBank SC Send (version
0.1.2) is its sidechain companion. This manual gives every page, every control, the programs, procedures and limits.

## 1. Signal flow

1. Input level and drive (Input, Hi EQ, Sense).
2. Filter 1 and filter 2: two switched-capacitor 12 dB state-variable filters. Par<>Ser sets parallel or serial routing.
3. Modulation of the two cutoffs: ADSR or envelope follower, LFO, FM, pitch tracking, harmonic lock.
4. VCA: open, or gated by the AR envelope. AM modulates its level.
5. Output: Byp<>Eff (dry/wet), Volume, Limiter.
6. Feedback: the output goes back to the input or to FM.

## 2. Pages and Q-Links

Each row of four knobs is one Q-Link bank, read left to right. Touch a control to put its row on the Q-Links.
Switches are touch keys in the bay at the right of the page. A lit LED shows the selected key. Double-tap a knob to
open the large editor. BENT and CALIB share F4: push F4 once for BENT, push it again for CALIB.

## 3. Controls

### FILTERS (F1)

| Control | Range | Default | Function |
|---|---|---|---|
| Freq 1 | 0 to 10 (0.6 Hz to 19.7 kHz) | 6 | Cutoff of filter 1. |
| Reso 1 | 0 to 10 | 3 | Resonance of filter 1. High values self-oscillate. |
| L-B-H 1 | -5 (LP) to 0 (BP) to +5 (HP) | -5 | Blend of lowpass, bandpass and highpass outputs. |
| Corr 1 | -5 to +5 | 0 | Correction: subtracts bandpass (-) or adds the inverted bandpass to LP + HP (+). Gives notch and phase effects. |
| Freq 2, Reso 2, L-B-H 2, Corr 2 | as filter 1 | 5, 3, -5, 0 | The same for filter 2. Filter 2 has more resonance. |
| Input | 0 to 10 (shown in dB) | 5 | Input gain into the drive stage. It also sets the trigger sensitivity. |
| Par<>Ser | 0 (parallel) to 10 (serial) | 0 | Routing. Serial gives 24 dB per octave. |
| Harmonics | Free, 1, 1.5, 2, 3, 4, 5, 6, 7, 8, 9, 16 | Free | Locks filter 2 to filter 1 divided by the number. Not Free: Freq 2 and ADSR>F2 have no effect. |
| FM | 0 to 10 | 0 | Frequency modulation depth of both cutoffs. With Track on, FM is the tracking amount (5 = 1:1). |
| Volume | -60 to +6 dB | 0 dB | Output level. |
| Byp<>Eff | 0 to 100 % | 100 % | Dry/wet balance. |
| AM | 0 to 10 | 0 | Amplitude modulation depth of the VCA. |
| Feedback | 0 to 10 | 0 | Feedback level (the same parameter as on PATCH). |

| Key | Choices | Default | Function |
|---|---|---|---|
| Effect | on, off | on | Effect on. Off = bypass. |
| Limiter | on, off | on | Soft output limiter. |
| Hi EQ | Boost, Flat, Cut | Flat | Boost: high shelf before the drive. Cut: lowpass after the drive. |
| Sense | SensiTrg, Normal, Limit | Normal | SensiTrg: triggers twice as sensitive. Limit: a limiter after the drive gives room for self-oscillation. |
| Track | Off, Track, Trk Low | Off | Pitch tracking: filter 2 follows the pitch of the input. Turn up FM to use it. |
| Transpose | Off, +Quint, +Octave | Off | Adds a fifth or an octave to the FM source. |
| Channels | Mono, Stereo, Split | Stereo | Split: left = filter 1, right = main output. |

### ENV LFO (F2)

| Control | Range | Default | Function |
|---|---|---|---|
| Attack | 0 to 10 (time) | 1 | ADSR attack, up to about 40 s. The attack always runs to the transition level. |
| Decay | 0 to 10 (time) | 3 | ADSR decay to the sustain level. Not used in Follow mode. |
| Sustain | 0 to 10 | 6 | Sustain level. In Follow mode: follower sensitivity. |
| Release | 0 to 10 (time) | 3 | ADSR release. |
| ADSR>F1 | -5 to +5 | 0 | Envelope depth and polarity on filter 1 (up to 8 octaves). |
| ADSR>F2 | -5 to +5 | 0 | Envelope depth and polarity on filter 2. |
| ADSR Speed | 0 to 127 | 63 (x1.00) | Time scale of the ADSR. 0 = fast. |
| AR Speed | 0 to 127 | 63 (x1.00) | Time scale of the AR envelope. |
| AR Attack | 0 to 10 (time) | 0 | VCA envelope attack (3 ms minimum). |
| AR Release | 0 to 10 (time) | 3 | VCA envelope release. |
| Clk Div | 1/1 to 1/32, 1/4T, 1/8T, 1/16T | 1/16 | Note value of the tempo triggers (Clk Trig). |
| Gate | 1 to 99 % | 50 % | Length of each tempo trigger. |
| LFO Speed | 0 to 10 | 3 | Left of centre: LFO range (0.02 to 20 Hz). Right of centre: audio range (to 2.5 kHz). |
| LFO Depth | -5 to +5 | 0 | Positive: both filters. Negative: filter 1 moves in the opposite direction. |
| LFO Sync | Free, 4 Bar to 1/16T | Free | Locks the LFO to the MPC tempo. |
| LFO Mode | Normal, Saw, AR Trig | Normal | Shape. AR Trig restarts the LFO on each AR trigger. |

| Key | Choices | Default | Function |
|---|---|---|---|
| ADSR Mode | ADSR, Follow | ADSR | Follow: envelope follower (Attack, Sustain = sensitivity, Release). |
| VCA | Open, AR Gate | Open | AR Gate: the output follows the AR envelope. No trigger = no sound. |
| Clk Trig | Off, ADSR, AR, Both | Off | Tempo triggers for the envelopes. |
| Man Gate | on, off | off | Manual gate for the envelopes. |
| Blk ADSR | on, off | off | Blocks audio triggers to the ADSR. |
| Blk AR | on, off | off | Blocks audio triggers to the AR envelope. |

### PATCH (F3)

| Control | Choices or range | Default | Function |
|---|---|---|---|
| ADSR Trig | Input, SC 1-4 | Input | Trigger source of the ADSR (and the follower input). |
| AR Trig | Input, SC 1-4, ADSR | Input | Trigger source of the AR envelope. |
| FM In | Input, SC 1-4, ADSR, Main Out | Input | Source of FM. |
| AM In | Filter 2, SC 1-4, ADSR | Filter 2 | Source of AM. |
| Feedback | 0 to 10 | 0 | Feedback level. |
| FB Tone | 0 to 10 | 5 | Tone of the feedback signal. |
| Noise | 0 to 10 | 0 | Noise generator level into the filters. |
| FB Path | Input, FM | Input | Input: feedback into the drive stage. FM: feedback into FM. |

SC 1-4 are the channels of DualBank SC Send (section 5).

### BENT (F4)

The circuit-bent board. While Bend is off, every bend has no effect and the output is the same as with no bends.
All bend knobs start at Off.

| Control | Range | Function |
|---|---|---|
| Clk Skew | Off to 127 (shows the clock ratio) | Lowers the filter clock below the cutoff ratio. Gives aliasing and clock whine. |
| Touch | Off to 100 % | Random cutoff wobble on each filter and 50 Hz mains hum on the input. |
| Loop | Off to 100 % | The output goes back to the input through a saturator. High values self-oscillate. |
| Chaos | Off to 100 % | The envelope sets the LFO speed, the LFO retriggers the ADSR, the filters move in opposite directions. |
| Leak | Off to 100 % | The cutoff drops while a signal holds and comes back on a new hit. |
| X-FM | Off to 100 % | Each filter output modulates the cutoff of the other filter at audio rate. |
| Rail | 15V, 9V, Starve | Supply of the op-amps. 9V clips earlier. Starve gives uneven clipping, a drifting bias and drop-outs. |
| Bend | off, on | Master switch for the bends. Off = stock sound. |

### CALIB (F4 again)

Factory trimmers. Use them to match the sound of a hardware unit by ear.

| Control | Range | Default | Function |
|---|---|---|---|
| Engine | Reference, Hardware | Hardware | Hardware: sampled-data switched-capacitor model with clock tone. Reference: clean continuous filter. |
| Clk Ratio | 100:1, 50:1 | 100:1 | Clock-to-cutoff ratio of the switched-capacitor model. |
| Clk Feed | 0 to 10 | 3 | Level of the clock tone. |
| Suppress | 0 to 10 | 4 | Clock suppression filter. |
| F1 Trim | -100 to +100 cents | 0 | Bottom frequency of filter 1. |
| F2 Trim | -100 to +100 cents | 0 | Bottom frequency of filter 2. |
| Reso1 Max | 0 to 10 | 4 | Maximum resonance of filter 1. |
| Reso2 Max | 0 to 10 | 6 | Maximum resonance of filter 2. |
| Asymmetry | 0 to 10 | 3 | Even harmonics of the drive stage. |
| Headroom | 0 to 10 | 5 | Op-amp rail level. |
| Drift | 0 to 10 | 2 | Slow random drift of the cutoffs. |
| Hiss | 0 to 10 | 2 | Noise floor (about -80 dBFS). |

### DualBank SC Send: SEND

| Control | Range | Default | Function |
|---|---|---|---|
| Gain | -24 to +24 dB | 0 dB | Send level. The trigger threshold is fixed, so Gain sets the sensitivity. |
| Channel | SC 1 to SC 4 | SC 1 | Sidechain channel. |
| Source | L+R, Left, Right | L+R | Signal to send. |
| Thru (key) | on, off | on | Off: this track is silent. The send continues. |

## 4. Programs

DualBank 2: 1 Init, 2 Sync Sweep, 3 Notch Phaser, 4 24dB Acid Gate, 5 Funk Follower, 6 Audio LFO Growl, 7 AM
Aggressor, 8 Tracking Bass, 9 Kick Pump SC1, 10 Self-Osc Perc, 11 Clock Dirt, 12 Feedback Scream, 13 Bent: Clock Rot,
14 Bent: Body Hum, 15 Bent: MS-20 Scream, 16 Bent: Chaos Engine, 17 Bent: Cross Wires, 18 Bent: Dying Rails.

DualBank SC Send: SC 1, SC 2, SC 3, SC 4, Ghost SC 1 (Thru off).

## 5. Procedures

### 5.1 Trigger the VCA from a kick

1. On the kick track, insert DualBank SC Send.
2. Set Channel to SC 1.
3. On the track to process, insert DualBank 2.
4. Load the program Kick Pump SC1.
5. Turn AR Attack and AR Release to set the pump shape.

### 5.2 Make a ghost trigger track

1. Put a trigger pattern on an empty track.
2. Insert DualBank SC Send on that track.
3. Set Thru to Off. The track is silent and the send continues.
4. On DualBank 2, set a jack on PATCH to the same SC.

### 5.3 Get 24 dB per octave

1. Set Par<>Ser to 10.
2. Set Harmonics to 1. Filter 2 follows filter 1.
3. Turn Freq 1 to set the cutoff.

### 5.4 Track the pitch of a bass line

1. Set Track to Track (or Trk Low for low notes).
2. Set FM to 5. The filter then follows the pitch 1:1.
3. Turn up Reso 1 and Reso 2.

### 5.5 Remove the clock tone

1. Open CALIB (push F4 two times).
2. Turn Clk Feed down, or set Engine to Reference.

## 6. Behaviour to know

- VCA = AR Gate: with no trigger there is no sound. The Init program uses Open.
- Harmonics not Free: Freq 2 and ADSR>F2 have no effect.
- Track needs FM above 0.
- Very high Input reduces the resonance peaks. Set Sense to Limit to give self-oscillation more room.
- The Hardware engine adds a faint high tone at low cutoff settings, more on filter 2.
- The sidechain arrives 1 to 2 audio blocks late (5.8 ms or less with 128-sample blocks).
- With silent input, the output has a small noise floor (about -79 dBFS) from the modelled hiss and clock tone.

## 7. Limits and CPU

- MPC effects get no MIDI. The MIDI features of the hardware are knobs and keys here.
- The hardware is mono. Stereo mode runs two filter banks with shared modulators.
- Not implemented: LINK between units, panel LEDs (trigger, envelope, tracking lock), CV.
- The sidechain needs a writable `/dev/shm` or `/tmp` on the MPC. If neither is writable, the SC sources are silent.
- CPU on a desktop PC (host simulator): 1.1 % of one core on average with 128-frame blocks. The stereo Hardware engine
  with FM and tracking runs at about 58 times real time on the test PC. CPU on the MPC is not measured.
