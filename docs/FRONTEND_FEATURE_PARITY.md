# CipherSMS-style frontend — v0.3.1

The supplied CipherSMS v0.4 desktop source is the reference for the navy/pixel-font style, menu layout, inline configuration, viewport, native chooser and capture behavior. CipherGB_GBC remains an X11 frontend using optional SDL2 for audio/input. This is an adaptation to Game Boy hardware, not a port of the SMS core.

| CipherSMS capability | GB/GBC release candidate |
|---|---|
| Dark pixel-font desktop, menus, About, inline settings | Implemented using the GB/GBC emblem and version |
| Native ROM/BIOS chooser | Implemented; separate GB and GBC BIOS paths, ZIP/GBX preserved |
| Controller remap, reset/defaults, unassign, saved settings | Implemented with separate GB/GBC profiles, transport remapping, automatic device selection, raw buttons/axes/hats and keyboard-only mode |
| Aspect-correct windowed and fullscreen display | Implemented; stretched fullscreen retained, stretched windowed removed |
| Pause, mute, 100/50/25% speed, hold fast-forward | Implemented as host behavior; 150% hold Tab, 100% while recording; transport controls per core |
| PNG capture, AVI+PCM video, indicator/timer, custom folder | Implemented with native GB/GBC dimensions and timing; active recording locks start and settings, enables stop |
| Hardware profiles and mapper controls | Adapted to independent GB/GBC selection, compatibility palette and optional boot ROMs through menus. Hardware and cartridge metadata panels removed; automatic header/GBX detection and explicit CLI overrides remain |
| Game Boy compatibility mode | Retained (native GB by default; optional GB ROM on GBC after reset) |
| Rewind | Implemented: bounded in-memory state snapshots, approximately six seconds; keyboard/gamepad remappable |
| Five save-state slots, snapshot-based TAS | Deferred: persistent versioned state serialization and TAS playback are separate work |
| Live cheats and code encoder/decoder | Deferred: GB/GBC formats and bank-aware patch/write semantics require independent implementation and validation |
| Per-channel audio mask | Implemented: active-core Pulse 1, Pulse 2, Wave and Noise enables; separately saved for GB and GBC |
| SMS region, NTSC/PAL, VDP model, FM, card/expansion and two controller ports | Not applicable to the built-in GB/GBC system; link/IR accessories are a separate future feature |

No fake or disabled placeholder menus for deferred features are included. ACC015 adds two host-facing functions to each core (channel mask and clone). Existing API/SONAME versions are retained; ship the matched new libraries with the executable. Hardware timing is not intentionally changed. All 3,183 qualified GBC verdicts and 1,207 recorded-budget paired GB behavior comparisons match the preceding evidence.

See [User guide](USER_GUIDE.md) for the actual controls and [Release verification](RELEASE_VERIFICATION.md) for local verification. The adapted MIT helper license is retained at `third_party/ciphernes_ui/LICENSE`.
