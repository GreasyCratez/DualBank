# DualBank SC Send

Sends the audio of its track to the sidechain inputs (SC 1-4) of DualBank 2 and QuadBank. Use it together with one of
these plugins. Insert it on the track that triggers or modulates the filter bank.

![DualBank SC Send](../docs/screenshots/dualbank-sc-send.png)

| Control | Range | Function |
|---|---|---|
| Gain | -24 to +24 dB | Send level. The trigger threshold is fixed, so Gain sets the sensitivity. |
| Channel | SC 1 to SC 4 | Sidechain channel. Set the same SC on a jack of the PATCH page of DualBank 2. |
| Source | L+R, Left, Right | Signal to send. |
| Thru | on, off | Off: this track is silent. The send continues (a ghost trigger track). |

The two plugins share a small file in `/dev/shm` (or `/tmp`) as the sidechain bus.

Version 0.1.5 (2026-12-21: the Q-Link file lists all 16 knobs, as the MPC needs; not yet tried on an MPC; 0.1.2 was tested on the MPC Key 61 (MPC OS 3.10.1.12, 2026-12-05)). Licence: MIT. Install, requirements, the
MPC Sample knob mapping, build and credits: see the [README](../README.md) at the root of this repo.
