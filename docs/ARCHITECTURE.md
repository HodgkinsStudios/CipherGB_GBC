# CipherGB_GBC — Architecture

**Architecture implementation baseline:** CP39 (15 November 2026); v0.1 GitHub packaging CP40; C++17, CMake and Code::Blocks, Ubuntu/X11.

## Core separation

Two distinct shared objects are built independently: `libCipherGB_Core.so` (original GB / DMG) and `libCipherGBC_Core.so` (Game Boy Color). Both use `src/common/{CoreState,Cpu,Ppu,Apu}.cpp` as **source-level** common implementation. CGB builds with `CIPHER_ENABLE_CGB=1`; per-model compile-time paths and state live in separate binaries. The C entry points are implemented by `src/gb/GB.cpp` and `src/gbc/GBC.cpp` using `src/common/CBridge.inc`, with independent symbol prefixes and ABI headers `include/cipher_core_api.h` and `include/cipher_gbc_core_api.h`. Objects created by either library must be handled only by that library's ABI functions.

## Runtime organization

The X11 frontend (`src/frontend/Main.cpp`) manages ROM loading, selecting the appropriate core based on cartridge CGB header and persisted user configuration, reset/switching, pacing, nearest-neighbor framebuffer presentation, menu/modal operation, keyboard/gamepad input, buffered PCM audio and battery save files. The dedicated frontend modules cover ZIP and file loading (`RomArchive`, `FileDialog`), gamepad setup, controls, and X11/audio output. Both cores handle CPU/memory/PPU/APU independently; the frontend does not contain a second hardware emulator.

The runtime supports an optional user-supplied BIOS, GB/GBC raw cartridge images, and one-ROM ZIP archives using Store/Deflate. Cartridge header validation and MBC routing live in `src/common/CoreState.cpp`. Save SRAM and RTC sidecar files are handled at the frontend boundary. Both shared libraries expose per-frame running, input, audio and diagnostic data; test harnesses access them through their public C interfaces.

## Design boundary and evidence

The compile-time split is a model distinction, **not a claim** that CGB behavior is independently silicon-verified. See `SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md` for verified scope, known accuracy gaps, DMG-specific historical improvements and outstanding CGB validation work. Test sources remain under `tests/` and are not built in the production-only build configuration.

## Public repository documentation boundary

The repository includes the README, branded image in `assets/`, GitHub Actions Linux CI, core/user/build documentation and test **source**. Internal Google Drive checkpoint markers, private handoff instructions and transfer manifests are maintained separately from the public-facing repository ZIP. No commercial or external test-ROM binaries are included.
