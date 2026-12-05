# CipherGB_GBC — Build and Testing (v0.3)

## Prerequisites

Ubuntu/Debian example:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev xvfb python3
```

Requirements: C++17, CMake ≥ 3.16, X11 and zlib development libraries. SDL2 is dynamically loaded for gamepad and audio support. The GTK3 runtime is needed for the graphical File menu picker; command-line ROM loading does not require it. Headless builds do not require X11 or a display.

## Production (no test binaries)

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

For core-only compilation:

```bash
cmake -S . -B build/cores -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=OFF -DCIPHER_BUILD_TESTS=OFF
cmake --build build/cores --parallel 4
```

The two libraries use version `0.3.0` and SONAME major `0`. The public C API version is independent of the product version and remains unchanged.

## Regression tests

```bash
cmake -S . -B build/test -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build build/test --parallel 4
ctest --test-dir build/test --output-on-failure
```

With Python 3 available, the configuration registers 82 headless or 85 frontend-enabled CTests. The helper `bash scripts/build-all.sh` builds and runs the frontend-enabled tests; `bash scripts/build.sh` is its compatibility entry point. `CodeBlocks/CipherGB_GBC.workspace` contains the two core projects and frontend. The Code::Blocks GUI build is not independently verified for this release.

## Release preparation verification

The December 5, 2026 source-only release preparation was verified on Debian 13 x64 with GCC 14.2 and CMake 3.31.6: 85/85 frontend-enabled and 82/82 headless CTests, all five X11 smoke scripts, and all five Python hexadecimal-oracle tests passed. Both Release shared library SHA-256 hashes match the exact tested diagnostic baseline. The Code::Blocks IDE build itself was not independently exercised.

## Linux x64 release packaging

v0.3 is Linux/X11 only. The prepared source tree does not contain precompiled executables or GitHub Actions workflows. Build a release locally using `scripts/build-emulator.sh`; for a separate binary distribution, include `CipherGB_GBC` and both `libCipherGB_Core.so.0` and `libCipherGBC_Core.so.0`, along with their versioned shared libraries and unversioned links. Preserve the library links or ensure equivalent actual files are supplied. The executable resolves the libraries in its own directory. The target machine requires compatible X11, zlib and C++ runtime libraries. SDL2 and GTK3 remain optional dynamically loaded dependencies.

No GitHub release or binary asset is assumed to exist until it is actually published.

## External ROM evaluation

No ROMs, firmware or external reference image binaries are bundled. Supply lawful external inputs separately. `scripts/rom_baseline.py`, `scripts/ppu_dma_baseline.py`, `scripts/cgb_diagnostics.py` and the reusable harnesses in `tests/gb_accuracy/` and `tests/gbc_accuracy/` support additional model-qualified checks. Some tools require explicit input/archive paths; use their usage or `--help` before running. The optional `CIPHER_BUILD_DMG_TICK_TRACE=ON` builds a separate `libCipherGB_TCycleTrace.so` for trace observation without changing the production cores.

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

These scripts exercise core switching, rendering, controller configuration, ZIP loading, save persistence and the native X11 interface with generated synthetic cartridges.

## Clean source tree

Build output is generated under `build/` and `built/`. Keep these directories, caches, temporary logs, ROMs, firmware, user data and generated results outside source releases. The v0.3 package includes source, documentation, artwork, reusable tests and build helpers only.
