# CipherGB_GBC v0.3.1 — Release Notes

HodgkinsStudios · Experimental Linux/X11 x64 release candidate · C++17

## Highlights

- GBC boot divider and hardware I/O initialization corrected, including monochrome compatibility mode.
- OAM DMA improvements: cartridge/VRAM/WRAM bus ownership and sampled data, write contention, CPU-local I/O, high source addresses, extra OAM storage/aliases, WRAM address lines and delayed bank-control latches.
- Divider-aligned serial transfer clocks and interrupt ordering; qualified serial group 46/46 passing.
- GBC CH3 wave-RAM access and trigger timing, NR52 power reset while retaining wave RAM.
- VRAM DMA setup and full destination counter, invalid-source handling and overflow behavior.
- Separate native-CGB palette/OAM CPU bus-release timing and unclipped sprite fetch alignment.
- 318 previously failing GBC diagnostic ROMs now pass (from the 1,256 original failures). The release candidate preserves the prior qualified passes; GBC hardware timing is still incomplete.
- Product and shared-library version 0.3.1; public API 5 and SONAME 0 remain unchanged. Independent GB/GBC implementation retained; additive host audio-mask and snapshot functions require the matching new libraries.
- Complete visual redesign based on CipherSMS: navy pixel-font desktop, in-window dual-core controller/About panels, GB/GBC BIOS selectors, automatic cartridge metadata detection, centered integer scaling and fullscreen modes.
- Automatic and keyboard-only input modes, independent GB/GBC raw joystick and keyboard remaps, hotplug, pause/mute, four per-core channel enables, 100/50/25% speed, hold fast-forward and rewind, native PNG and AVI+PCM recording with recording-state interlocks.
- Original GB core remains the default for monochrome ROMs; Boot GB Rom in GBC remains selectable and applies on Reset.

## Verification and limitations

Historical GBC tracking: 2,282 PASS, 938 outstanding FAIL, 722 UNVERIFIED, 688 MODEL_MISMATCH out of 4,630. The latest executed qualified subset (ACC015) has 2,203 PASS, 928 FAIL, 52 UNVERIFIED; another 37 image/serial tests have 36 PASS and one unchanged visual discrepancy. 1,410 other rows were not rerun. The release candidate reproduces every ACC012 qualified verdict; native tests (87/87) and X11 integrations (7/7) passed. All 1,207 historical GB PASS/FAIL entries match ACC014 over their recorded frame budgets in a paired observable-state comparison, not a fresh external hardware-oracle sweep. The earlier 1,093-entry short comparison is also retained.

In ACC015, all 2,363 commercial loader outcomes match the v0.3 historical inventory (2,359 accepted, four rejected). The historical startup sweep has 2,079 PASS, four FAIL and 280 UNVERIFIED; startup and gameplay have not been freshly validated on v0.3.1. These are separate evidence populations. Neither is a universal compatibility/accuracy percentage.

The frontend does not yet implement persistent save states, snapshot-based TAS or live cheats. In-memory rewind is bounded to roughly six seconds and disabled while recording. See FRONTEND_FEATURE_PARITY.md in the source. Remaining hardware limitations include precise CGB BG/OBJ fetch arbitration, speed switching, window and LCD startup, STAT/interrupt timing, uncommon mapper/peripheral behavior, and physical link/IR integrations. The historical GB external suite retains its limitations. See the source documentation for exact ROM hashes and qualification.

## Linux installation

Extract the Linux x64 ZIP into one folder and run `./CipherGB_GBC` in an X11 session (or Xwayland). Keep both model-specific shared libraries alongside the executable. Check `./CipherGB_GBC --version` for 0.3.1. Install compatible X11, zlib and C++ runtime libraries; SDL2 enables host audio/gamepads, GTK3 enables the graphical file picker. Source builds use `bash scripts/build-emulator.sh` and `./built/CipherGB_GBC`.

Back up battery saves before upgrading. No game ROMs, BIOS/boot ROMs, or external test-ROM binaries are distributed. This is an independent experimental emulator, not affiliated with Nintendo.

See the repository's README, Accuracy, Compatibility, Build and testing, System audit and Legal and attribution documentation for complete evidence and caveats.
