# CipherGB_GBC — Build and Testing (v0.2.1)

## Prerequisites

Ubuntu/Debian example:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev xvfb python3
```

Requirements: C++17, CMake ≥ 3.16 and zlib development libraries. On Linux the frontend requires X11; on Windows the frontend uses native Win32. Linux gamepads require SDL2 at runtime; Windows gamepads use XInput. Core-only builds do not need a display.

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

With frontend disabled, 68 CTests are registered; Linux frontend-enabled configuration registers 70. Windows omits the two Linux/X11-specific settings tests, so its native frontend-enabled configuration registers 68. The shared ZIP loader suite runs on both systems with portable temporary-directory handling. Other convenience scripts are `scripts/build-all.sh` and `scripts/build.sh`. `CodeBlocks/CipherGB_GBC.workspace` is provided for users of Code::Blocks; its GUI build was not separately verified in CP027.

## Windows x64 (native MinGW-w64)

Use an MSYS2 MinGW64 terminal with GCC, CMake, Ninja and zlib installed:

```bash
pacman -S --needed mingw-w64-x86_64-{gcc,cmake,ninja,zlib}
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build build/windows --parallel 4
PATH="$PWD/built:/mingw64/bin:$PATH" ctest --test-dir build/windows --output-on-failure
```

The Windows executable is `built/CipherGB_GBC.exe` and its two
independent core DLLs are `built/libCipherGB_Core.dll` and
`built/libCipherGBC_Core.dll`. The EXE is a native Win32 GUI executable,
not a Linux binary under emulation. Bundle MinGW runtime DLLs (including
zlib1.dll, libstdc++-6.dll, libgcc_s_seh-1.dll and libwinpthread-1.dll if used)
with the distributed Windows EXE. The v0.2.1 GitHub Actions Windows job builds
on a hosted Windows runner and packages these dependencies.

There are two categories of checks: native headless CTests for both core
libraries and Windows GUI operation, which requires target-system interaction
to verify file dialogs, graphics, audio, keyboard/controller remapping and
battery files. Passing native CTests is not proof that all GUI functions have
been manually verified.

## Cross-platform CI and release

`.github/workflows/v021-build-release.yml` runs Linux and Windows
native builds plus CTests. The prerelease stage runs only on a push to the
`0.2.1` branch and only after both build/test jobs succeed.
It produces two archives:

- `CipherGB_GBC-v0.2.1-Linux-x64.zip`
- `CipherGB_GBC-v0.2.1-Windows-x64.zip`

Compiled binaries are GitHub Actions artifacts and release assets; do not
commit them to the source tree.

## External ROM evaluation

The source does **not** contain external ROM suites, commercial game ROMs, system firmware, or reference-image binaries. Place test archives elsewhere and supply them as inputs to the scripts or your own harness. `scripts/rom_baseline.py` supports the selected DMG Blargg/Mooneye acceptance suite (explicit serial or CPU-register signatures only). `scripts/ppu_dma_baseline.py` and `scripts/cgb_diagnostics.py` cover narrower diagnostics.

The v0.2 system audit references separate CP024 / CP025 model-qualified full ROM datasets. Its fresh CP027 4,630-ROM inventory covers 7,308 DMG/CGB model executions. The fresh 15-frame sweep is deliberately bounded and **does not replace the longer reference-budget oracle pass**. The 512 DMG GBMicrotests were independently rerun with their prescribed four-frame budget and a source-audited secondary oracle.

Rules for grading: compare exact ROM SHA-256 and model, verify the required number of frames and any reference conditions, and separate PASS / FAIL / VISUAL_DIFFERENCE / UNVERIFIED / NOT_GRADED. Do not count missing signatures or a palette/image mismatch as a confirmed hardware FAIL without source-validated expectations.

## GUI smoke tests

After the full build, use `scripts/smoke_dual_core.sh`, `scripts/smoke_pixels.sh`, `scripts/smoke_ui.sh`, and `scripts/smoke_zip_roms.sh` in a Linux system with `xvfb-run` to exercise core switching, rendering, input configuration, ROM import and save files.

## Clean repository

Build output appears under `build/` or `built/` and is ignored by Git. No compiled outputs, copyrighted ROMs, firmware, RTC sidecars or user save data should be committed. The v0.2 GitHub repository publishes implementation and test **source**, not executable artifacts.
