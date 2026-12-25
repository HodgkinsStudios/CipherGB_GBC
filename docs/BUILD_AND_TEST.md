# CipherGB_GBC — Build and testing

[Documentation index](README.md) · [User guide](USER_GUIDE.md)

## Prerequisites

Ubuntu/Debian example:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev libgtk-3-0 libcairo2 xvfb xauth unzip python3
```

On Ubuntu 24.04, use `libgtk-3-0t64` in place of `libgtk-3-0`.

Requirements: C++17, CMake ≥ 3.16, X11 and zlib development libraries. SDL2 is dynamically loaded for gamepad and audio support. The GTK3 runtime is needed for the graphical File menu picker; command-line ROM loading does not require it. Headless builds do not require X11 or a display.

## Build the emulator

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

For core-only compilation:

```bash
cmake -S . -B build/cores -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=OFF -DCIPHER_BUILD_TESTS=OFF
cmake --build build/cores --parallel 4
```

The product version is centralized in `include/cipher_version.h`; run `./built/CipherGB_GBC --version` to inspect it. The two libraries use version `0.4` and SONAME major `0`. The public C API version is independent of the product version and remains 5; ACC015 adds host channel-mask and clone entry points. Keep the matching executable and libraries together.

## Regression tests

```bash
cmake -S . -B build/test -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build build/test --parallel 4
ctest --test-dir build/test --output-on-failure
```

With Python 3 available, the configuration registers 84 headless or 89 frontend-enabled CTests. The helper `bash scripts/build-all.sh` builds and runs the frontend-enabled tests; `bash scripts/build.sh` is its compatibility entry point. `CodeBlocks/CipherGB_GBC.workspace` contains the two core projects and frontend. The Code::Blocks GUI build is not independently verified for this release.

## Release preparation verification

See [CP003 storage verification](STORAGE_VERIFICATION_CP003.md), [CP002 audio verification](AUDIO_VERIFICATION_CP002.md) and [0.4 UI release verification](RELEASE_VERIFICATION_v0.4.md) for candidate evidence and [0.3.1 historical verification](RELEASE_VERIFICATION.md) for earlier external results. Code::Blocks IDE build remains independently unverified.

## Linux x64 release packaging

After a verified Release build, run `bash scripts/package-linux-release.sh`. This packages only the executable, both shared-library version sets, release notes, user guide, legal notes and helper license; it verifies the extracted version, dependency resolution and ZIP integrity and writes a SHA-256 manifest. It never publishes. The historical v0.3.1 publication workflow is retained as reference and must not be dispatched for v0.4. The v0.4 prerelease workflow builds on Ubuntu 24.04, runs native and GUI checks (including storage migration), verifies the package, and publishes the prerelease only if the gates pass. Normal CI remains separate.

## External ROM evaluation

No ROMs, firmware or external reference image binaries are bundled. Supply lawful external inputs separately. `scripts/rom_baseline.py`, `scripts/ppu_dma_baseline.py`, `scripts/cgb_diagnostics.py` and the reusable harnesses in `tests/gb_accuracy/` and `tests/gbc_accuracy/` support additional model-qualified checks. Some tools require explicit input/archive paths; use their usage or `--help` before running. The optional `CIPHER_BUILD_DMG_TICK_TRACE=ON` builds a separate `libCipherGB_TCycleTrace.so` for trace observation without changing the production cores.

Run `python3 scripts/audit-release-docs.py` to validate the release chart rows, qualified and supplemental GBC results, recorded-budget GB comparison and commercial loader evidence without external ROMs.

The published [external accuracy report](ACCURACY.md) and [commercial compatibility report](COMPATIBILITY.md) include complete hash-indexed results. The separate checkpoint archives retain the exact sweep scripts and immutable raw logs; they are not required to build the emulator.

Compare exact ROM identity, hardware model, boot conditions and the prescribed test oracle. Execution or a nonblank frame alone is not a hardware pass, and an unresolved visual mismatch is not automatically a confirmed failure.

## GUI smoke tests

After the full build, run the following on a Linux host with `xvfb-run`:

```bash
bash scripts/smoke_dual_core.sh
bash scripts/smoke_pixels.sh
bash scripts/smoke_ui.sh
bash scripts/smoke_zip_roms.sh
bash scripts/smoke_cp32_gui.sh
```

These scripts exercise core switching, rendering, controller configuration, ZIP loading, save persistence, PNG/AVI capture, recording interlocks, per-core input/audio, actual rewind, fast-forward and fullscreen geometry with generated synthetic cartridges. The `virtual_gamepad` CTest exercises SDL2 virtual joystick buttons, axes, hats, switching and disconnect/reconnect; it is skipped if SDL2 virtual joystick support is unavailable or physical devices are present.

## Clean source tree

Build output is generated under `build/` and `built/`. Keep these directories, caches, temporary logs, ROMs, firmware, user data and generated results outside source releases. The v0.4 source package includes source, documentation, artwork, reusable tests and build helpers only.
