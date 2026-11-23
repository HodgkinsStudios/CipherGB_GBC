# CipherGB_GBC v0.2.2 — Linux-only prerelease

**HodgkinsStudios · 22 November 2026 · Experimental Linux x64 build**

## Release scope

v0.2.2 **removes the Windows port from the active project** and returns to a Linux/X11-only application. This is a platform-support change, not a new hardware-accuracy or emulation feature update.

The native Win32 frontend, Windows-specific build/linker options, Windows test configuration, cross-platform packaging workflow, and Windows release notes have been removed from the current source tree. The Linux X11 frontend, separate DMG and CGB C++17 core shared libraries, ROM and ZIP loading, controller mapping, audio output, battery saves, optional boot ROM support, and CGB compatibility palettes remain.

The original README logo and project branding are preserved. Prior GitHub versions and their historical assets remain available as historical releases, but **v0.2.2 includes no Windows binaries or installer**.

## Download: Linux x64

**Asset:** `CipherGB_GBC-v0.2.2-Linux-x64.zip`

The ZIP contains a single `CipherGB_GBC-v0.2.2-Linux-x64/` folder with:

- `CipherGB_GBC` — compiled 64-bit Linux/X11 emulator;
- `libCipherGB_Core.so*` — separate DMG emulation shared library and its versioned links;
- `libCipherGBC_Core.so*` — separate CGB emulation shared library and its versioned links;
- `README.txt` — these release notes.

A companion `.sha256` file is provided for checking the downloaded ZIP. The ZIP is intended for common Ubuntu-compatible x86-64 desktop Linux systems with X11 and zlib libraries; it is **not** a fully statically linked universal Linux package. SDL2 is optional for runtime gamepad/audio integration.

Extract the complete folder, keep the shared libraries beside the executable, and start it with `./CipherGB_GBC`. Open a user-owned `.gb`, `.gbc` or supported single-ROM `.zip` using File → Open GB/GBC ROM, or pass a cartridge path as an argument.

## Validation

The Linux GitHub Actions release job uses a fresh Ubuntu x64 runner to build the frontend and both shared libraries in Release mode, run the complete frontend-enabled CTest suite, perform a headless X11 startup smoke with synthetic GB and GBC cartridges, check for missing dynamic-library dependencies, and verify the Linux release ZIP before publication.

Native internal regression tests do not establish complete hardware compatibility. The historical CP027 source audit and CP024/CP025 test-ROM suites remain documented in `docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md`; these are previous hardware-test observations and not new v0.2.2 ROM accuracy measurements.

## Known limitations

Hardware timing/PPU differences and peripheral incompleteness documented in the v0.2 audit still apply. Fullscreen and application save-state menus are not advertised. User-owned ROMs and optional boot ROMs are not distributed. No third-party Nintendo games or copyrighted firmware are included.

## Legal

CipherGB_GBC is an independent unofficial emulator by HodgkinsStudios and is not affiliated with Nintendo. No blanket open-source license is implied by public source availability; see `docs/LEGAL_AND_ATTRIBUTION.md`.
