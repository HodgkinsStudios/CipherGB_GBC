# CipherGB_GBC — Build and Testing (v0.2.2)

## Prerequisites

Ubuntu/Debian example:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev xvfb python3
```

Requirements: C++17, CMake ≥ 3.16, X11 and zlib development libraries. Gamepads require an SDL2 runtime; headless builds do not need an X11 display.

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

## Regression tests

```bash
cmake -S . -B build/test -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build build/test --parallel 4
xvfb-run -a ctest --test-dir build/test --output-on-failure
```

With frontend disabled, 68 CTests are registered; frontend-enabled configuration registers 70. Other convenience scripts are `scripts/build-all.sh` and `scripts/build.sh`. `CodeBlocks/CipherGB_GBC.workspace` is provided for users of Code::Blocks; its GUI build was not separately verified in CP027.

## Linux x64 binary prerelease

The `0.2.2` release workflow (`.github/workflows/v022-linux-release.yml`) compiles the Linux executable and **both core shared libraries** on Ubuntu, runs all 70 frontend-enabled CTests under Xvfb, packages the Linux binaries and a SHA-256 checksum, then publishes `v0.2.2` as a prerelease only after those steps pass.

The downloadable ZIP is `CipherGB_GBC-v0.2.2-Linux-x64.zip`. Extract the entire `CipherGB_GBC-v0.2.2-Linux-x64/` directory, retain both shared libraries and their versioned links alongside `CipherGB_GBC`, and run `./CipherGB_GBC` on a Linux desktop with X11 and zlib runtime libraries available. No user ROMs, boot ROMs or test ROMs are included in the binary.

The project is **Linux/X11-only** as of v0.2.2. The native Windows frontend, platform-specific build settings and cross-platform release workflow from v0.2.1 have been removed. Historical tags remain available for provenance, but no Windows binaries are built or attached to v0.2.2.

## External ROM evaluation

The source does **not** contain external ROM suites, commercial game ROMs, system firmware, or reference-image binaries. Place test archives elsewhere and supply them as inputs to the scripts or your own harness. `scripts/rom_baseline.py` supports the selected DMG Blargg/Mooneye acceptance suite (explicit serial or CPU-register signatures only). `scripts/ppu_dma_baseline.py` and `scripts/cgb_diagnostics.py` cover narrower diagnostics.

The v0.2 system audit references separate CP024 / CP025 model-qualified full ROM datasets. Its fresh CP027 4,630-ROM inventory covers 7,308 DMG/CGB model executions. The fresh 15-frame sweep is deliberately bounded and **does not replace the longer reference-budget oracle pass**. The 512 DMG GBMicrotests were independently rerun with their prescribed four-frame budget and a source-audited secondary oracle.

Rules for grading: compare exact ROM SHA-256 and model, verify the required number of frames and any reference conditions, and separate PASS / FAIL / VISUAL_DIFFERENCE / UNVERIFIED / NOT_GRADED. Do not count missing signatures or a palette/image mismatch as a confirmed hardware FAIL without source-validated expectations.

## GUI smoke tests

After the full build, use `scripts/smoke_dual_core.sh`, `scripts/smoke_pixels.sh`, `scripts/smoke_ui.sh`, and `scripts/smoke_zip_roms.sh` in a Linux system with `xvfb-run` to exercise core switching, rendering, input configuration, ROM import and save files.

## Clean repository

Build output appears under `build/` or `built/` and is ignored by Git. No compiled outputs, copyrighted ROMs, firmware, RTC sidecars or user save data should be committed. The Git repository tracks only implementation and test **source**. The v0.2.2 Linux binary is attached to a GitHub prerelease; compiled output remains excluded from Git commits.
