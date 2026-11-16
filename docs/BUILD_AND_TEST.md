# CipherGB_GBC — Build, Run & Test

**Platforms directly exercised:** Ubuntu Linux with CMake ≥3.16, a C++17 compiler, X11 development headers/libraries, zlib development headers and a normal POSIX shell. For GUI smoke tests install `xvfb`, `python3` and `xvfb-run`. SDL2 is dynamically loaded at runtime for compatible gamepads (install `libsdl2-dev` or your distribution's SDL2 runtime). Optional visual probes use Python Pillow. The optional Code::Blocks workspace is `CodeBlocks/CipherGB_GBC.workspace`.

## Quick dependency installation

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev xvfb python3
```

## Two deliberately distinct build entry points

**Production emulator only — no test executables:**

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
# or: ./built/CipherGB_GBC /path/to/game.gbc
```

**Emulator + all core/integration CTest executables:**

```bash
bash scripts/build-all.sh
# compatibility alias from earlier checkpoints:
bash scripts/build.sh
```

**Direct CMake** (test building OFF unless explicitly enabled):

```bash
cmake -S . -B build/manual -DCMAKE_BUILD_TYPE=Release \
  -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=OFF
cmake --build build/manual -j4 --target CipherGB_GBC
```

For standalone `.so` cores without X11 frontend, configure `-DCIPHER_BUILD_FRONTEND=OFF -DCIPHER_BUILD_TESTS=OFF` and build. The CMake-generated `build/` cache and emitted `built/` executables/libraries are **local build products** and deliberately omitted from the clean source archive.

## GitHub Actions CI

`.github/workflows/linux-ci.yml` configures the source with tests enabled, builds the emulator and all test targets, and runs `ctest` under a virtual X11 display. The workflow is staged in the source repository and is **not proven successful on GitHub** until the owner publishes the repository and the Actions run completes. It does not fetch or distribute game ROMs or third-party test-ROM archives.

## External and GUI testing

After `bash scripts/build-all.sh`:

```bash
python3 scripts/rom_baseline.py /path/to/game-boy-test-roms-v7.0.zip build/rom_baseline.md
python3 scripts/ppu_dma_baseline.py /path/to/game-boy-test-roms-v7.0.zip build/ppu_dma_baseline.md
python3 scripts/cgb_diagnostics.py /path/to/cgb-tests
bash scripts/smoke_cp32_gui.sh
bash scripts/smoke_zip_roms.sh
```

The CGB diagnostics runner writes `docs/CGB_DIAGNOSTICS.json` if launched; this is a generated diagnostic output, **not** a release report. Use `docs/evidence/CP39_CGB_DIAGNOSTICS.json` for the preserved audit run. Internal tests and GUI smokes are written in C++ and use synthetic, redistributable test cartridges for integration checks. When testing a fresh source export, the external ROM ZIP/GB/GBC diagnostics must be supplied separately and must not be copied into source or release ZIPs.

CPU and Mooneye pass criteria, frame limits and model qualifications are documented in `SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md`. If a ROM does not produce an explicit serial or register pass indicator, report it as not-passed/unverified instead of guessing. For CP38 historical visual checks see `scripts/wilbertpol_visual_probe.py` and `docs/evidence/CP38_WILBERTPOL_RESULTS.csv`.

## Source preservation and release hygiene

Do not commit or ship `build/`, `built/`, `.o`, `.so`, test executables, generated log files, user save data, copyright-protected ROMs or BIOS images. Test inputs are available only in their owners' separately supplied archives. This v0.1 source package includes test **source code** for reproduction and a separate script that avoids compiling test targets. See [`RELEASE_READINESS.md`](RELEASE_READINESS.md) for publication blockers and [`LEGAL_AND_ATTRIBUTION.md`](LEGAL_AND_ATTRIBUTION.md) for trademark and licensing review.
