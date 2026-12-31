# DualBank 2

A dual resonant filter bank effect for Akai MPC standalones, with a sidechain companion plugin.

![DualBank 2, FILTERS page](docs/screenshots/dualbank-2.png)

This repo has two plugins:

| Plugin | Insert it on | Function |
|---|---|---|
| **DualBank 2** | the track to process | Two switched-capacitor 12 dB filters, drive, ADSR, envelope follower, AR-gated VCA, LFO, FM, AM, feedback, 4 sidechain inputs |
| **DualBank SC Send** | a track that triggers or modulates DualBank 2 (kick, hats, bass) | Sends the audio of its track to sidechain channel SC 1-4 |

DualBank 2 is the repo root. DualBank SC Send is in [DualBank SC Send/](DualBank%20SC%20Send). The two plugins
share a small file in `/dev/shm` (or `/tmp`) as the sidechain bus. This is the only file they write outside their
own folders.

Full manual: [docs/MANUAL.md](docs/MANUAL.md).

## Requirements

- MPC OS 3.10.1 or later.
- On the MPC, set Preferences > Enhancements (Beta) > Enable Enhancements and External Plugin Support.

## Install

1. Get the plugin from the OpenMPC Plugin Manager, or download the release zips from this repo.
2. Copy the folders `GreasyCratez - VST - DualBank 2` and `GreasyCratez - VST - DualBank SC Send` into the folder
   `VST2 Plugins` at the root of an MPC drive (SD card, USB drive or internal drive).
3. Restart the MPC. The two plugins show as insert effects.

Each folder holds the 32-bit build (Key 61, Key 37, Live, Live II, One, One+, X, Force) and the 64-bit build
(Live III, XL).

## MPC Sample (Knob FX)

DualBank 2 runs on the MPC Sample as a Knob FX (firmware 1.4.0 or later). Set MIDI Config > Dev Enhancements (Beta) >
Custom Plug-In Support. Install it through the microSD card of the MPC Sample in SD Card Access mode. The MPC Sample
shows no plugin screen. The six knobs below are the full control set.

| Knob | DualBank 2 | DualBank 2 with Shift | SC Send | SC Send with Shift |
|---|---|---|---|---|
| 1 | Freq 1 | Input | Gain | Thru |
| 2 | Reso 1 | Par<>Ser | Channel | - |
| 3 | Mix (Byp<>Eff) | Freq 2 | Source | - |

On the MPC Sample, keep the four jacks of DualBank 2 on their internal sources. The sidechain is not tested on the
MPC Sample.

## Pages and Q-Links

Each row of four knobs on the screen is one Q-Link bank. The four Q-Link knobs turn the four controls of a row, left to
right. Touch a control to put its row on the Q-Links. The switches are touch keys in the bay at the right, outside the
Q-Link banks. They are parameters, so the MPC can automate them. Double-tap a knob to open the large editor.

| Page (key) | Bank | Q-Link 1 | Q-Link 2 | Q-Link 3 | Q-Link 4 |
|---|---|---|---|---|---|
| FILTERS (F1) | FILTER 1 | Freq 1 | Reso 1 | L-B-H 1 | Corr 1 |
| | FILTER 2 | Freq 2 | Reso 2 | L-B-H 2 | Corr 2 |
| | INPUT | Input | Par<>Ser | Harmonics | FM |
| | OUTPUT | Volume | Byp<>Eff | AM | Feedback |
| ENV LFO (F2) | ADSR | Attack | Decay | Sustain | Release |
| | ENV AMOUNT | ADSR>F1 | ADSR>F2 | ADSR Speed | AR Speed |
| | AR / CLOCK | AR Attack | AR Release | Clk Div | Gate |
| | LFO | LFO Speed | LFO Depth | LFO Sync | LFO Mode |
| PATCH (F3) | JACKS | ADSR Trig | AR Trig | FM In | AM In |
| | FEEDBACK | Feedback | FB Tone | Noise | FB Path |
| BENT (F4) | top row | Clk Skew | Touch | Loop | Chaos |
| | bottom row | Leak | X-FM | Rail | Bend |
| CALIB (F4 again) | CLOCK | Engine | Clk Ratio | Clk Feed | Suppress |
| | TRIM | F1 Trim | F2 Trim | Reso1 Max | Reso2 Max |
| | ANALOG | Asymmetry | Headroom | Drift | Hiss |
| SEND (SC Send) | SIDECHAIN | Gain | Channel | Source | - |

Touch keys: FILTERS has Effect, Limiter, Hi EQ, Sense, Track, Transpose and Channels. ENV LFO has ADSR Mode, VCA,
Clk Trig, Man Gate, Blk ADSR and Blk AR. SEND has Thru.

Program-mode Q-Links (the main screen of the MPC), Q-Link 1 to 16: Freq 1, Reso 1, Freq 2, Reso 2, L-B-H 1, L-B-H 2,
Par<>Ser, Input, Attack, Decay, ADSR>F1, LFO Speed, LFO Depth, FM, AM, Byp<>Eff. SC Send: Gain, Channel, Source, Thru.

The banks are rows because the layout follows the front panel of the rack unit.

| | | |
|---|---|---|
| ![FILTERS](docs/skin-preview/DualBank%202%20-%20FILTERS.png) | ![ENV LFO](docs/skin-preview/DualBank%202%20-%20ENV%20LFO.png) | ![PATCH](docs/skin-preview/DualBank%202%20-%20PATCH.png) |
| ![BENT](docs/skin-preview/DualBank%202%20-%20BENT.png) | ![CALIB](docs/skin-preview/DualBank%202%20-%20CALIB.png) | ![SEND](docs/skin-preview/DualBank%20SC%20Send%20-%20SEND.png) |

## Use the sidechain

1. On the key track, insert DualBank SC Send.
2. Set Channel to SC 1.
3. Set Thru to Off if the key track must be silent.
4. On the track with DualBank 2, open PATCH.
5. Set TRIG AR (or TRIG ADSR, FM IN, AM IN) to SC 1.

The program Kick Pump SC1 does steps 4 and 5 for TRIG AR.

## Tested on

From [tested.json](tested.json):

| Plugin | Version | Device | MPC OS | Date |
|---|---|---|---|---|
| DualBank 2 | 0.3.1 | MPC Key 61 | 3.10.1.12 | 2026-12-05 |
| DualBank 2 | 0.3.2 | MPC Key 61 | 3.10.1.12 | 2026-12-06 |
| DualBank SC Send | 0.1.2 | MPC Key 61 | 3.10.1.12 | 2026-12-05 |

Not tested: the 64-bit MPCs, the MPC Sample, and CPU use on the device.

## Build from source

Put this repo in `plugins/DualBank 2` of Akai's MPC Plugin SDK, then run `python tools/build_all.py` (Python with
Pillow). Release steps: [docs/RELEASING.md](docs/RELEASING.md).

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence and credits

MIT ([LICENSE](LICENSE)), both plugins. All DSP is original. Fonts baked into the
skin images: Barlow Semi Condensed and Sedgwick Ave, both SIL Open Font License ([tools/fonts/](tools/fonts)).
Built with Akai's MPC Plugin SDK.

## Changes

| Version | Date | Change |
|---|---|---|
| 0.3.5 | 2026-12-25 | Windows builds only: the audio link from DualBank SC Send now works between the two plugins. The MPC sound, parameters and layout are unchanged. |
| SC Send 0.1.6 | 2026-12-25 | Windows builds only: the audio link to DualBank 2 now works. The MPC sound and parameters are unchanged. |
| SC Send 0.1.5 | 2026-12-21 | DualBank SC Send only: its Q-Link file listed 4 of the 16 knobs, and the MPC ignores such a file. Now all 16 are listed. Sound and parameters unchanged. Not yet tried on an MPC. |
| 0.3.4 (SC Send 0.1.4) | 2026-12-14 | The Greasy.wtf mark replaces the old logo on the panel; refreshed screenshots. Sound and parameters unchanged. |
| 0.3.3 (SC Send 0.1.3) | 2026-12-12 | Picking a preset in the MPC's PRESET menu now moves the knobs on the screen to the preset's values. Before, the sound changed but the knobs kept showing the old settings. Sound and parameters unchanged. |
| 0.3.1 (SC Send 0.1.2) | 2026-12-05 | Knobs drawn in the shape and colours of the hardware. Screen only. |
| 0.3.2 | 2026-12-06 | Level-matched: switching it on no longer jumps in volume against the dry signal (Volume set in the loud programs; Funk Follower also had Corr 2 -5 cutting it by ~15 dB, now 0 with Sens up) |
| 0.3.0 (SC Send 0.1.1) | 2026-12-05 | New rack-panel skin (4 function keys). MPC Sample Knob FX mapping. |
| 0.2.0 | 2026-12-04 | BENT page: 8 parameters and 6 programs added at the end. |
| 0.1.0 | 2026-11-19 | First version. |

Projects saved with an earlier version load in this version.
