<div align="center">
  <img src="assets/CipherGB_GBC_Logo.png" alt="CipherGB_GBC — HodgkinsStudios Game Boy and Game Boy Color emulator emblem" width="440">

  # CipherGB_GBC

  **A Game Boy and Game Boy Color emulator for Windows and Linux**

  **HodgkinsStudios** · **v0.2.1 (experimental cross-platform prerelease)** · **C++17**

  [Getting started](#getting-started) · [Features](#features) · [Accuracy and testing](#accuracy-and-testing) · [Documentation](#documentation)
</div>

---

**CipherGB_GBC** is a Windows/Win32 and Linux/X11 desktop emulator for the original **Nintendo Game Boy (DMG)** and **Game Boy Color (CGB)**. It contains two independently compiled, model-specific shared libraries and an X11 frontend, with cartridge ROM loading, controller remapping, audio output, and battery-backed saves.

> **v0.2.1 remains experimental.** A passing internal regression suite does not mean complete hardware accuracy or universal game compatibility. See the [full system completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) before interpreting test numbers.

## Features

| Area | v0.2 implementation |
|---|---|
| Systems | Separate `CipherGB_Core` (DMG) and `CipherGBC_Core` (CGB) shared libraries, common C++17 implementation sources, independent C ABIs |
| Cartridge images | `.gb`, `.gbc`, and single-ROM ZIP archives using Store or Deflate compression |
| CPU and memory | SM83-compatible instruction execution, interrupt and timer logic, ROM/RAM banking, MBC1/MBC1M/MBC2/MBC3/MBC5 support |
| Video | DMG and CGB PPU paths, background/window/OBJ rendering, CGB attributes and palette RAM, OAM DMA and CGB VRAM DMA |
| Audio | Four-channel APU model with buffered PCM and host audio playback |
| Input | Keyboard remapping; optional SDL2 gamepad support with runtime detection |
| Persistence | Supported cartridge SRAM and MBC3 RTC sidecars; saved application preferences |
| Development | CMake, Code::Blocks projects (Linux), headless/native regression tests, Windows and Linux CI and prerelease builds |

Hardware accuracy is not complete. Unresolved areas include DMG HBlank/STAT and line-144 interrupt timing, less-validated CGB visual fetch and scroll behavior, and uncommon cartridge/peripheral functions. Link/IR electrical interfaces exist at the core API level but the application does not provide a complete two-console cable, printer, or physical IR integration.

## Getting started

**Linux development environment:** Linux with X11, C++17, CMake 3.16+, X11 headers, and zlib. SDL2 is optional at runtime for gamepads. Ubuntu/Debian dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev
```

Build only the production emulator and both cores:

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

Open a lawfully obtained `.gb`, `.gbc`, or supported single-ROM `.zip` with **File → Open GB/GBC ROM...**, or pass the path on launch:

```bash
./built/CipherGB_GBC "/path/to/game.gbc"
```

The Linux executable uses `libCipherGB_Core.so` and `libCipherGBC_Core.so` from `built/`. On Windows, `CipherGB_GBC.exe` uses `libCipherGB_Core.dll` and `libCipherGBC_Core.dll` from the same directory. Optional user-owned boot ROMs may be supplied with `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. **No game ROMs, boot ROMs, or external test-ROM binaries are distributed.**

## Windows x64 build

Download **CipherGB_GBC-v0.2.1-Windows-x64.zip** from the
[latest GitHub release](https://github.com/HodgkinsStudios/CipherGB_GBC/releases)
or build using 64-bit MinGW-w64 with CMake and zlib. Extract the entire ZIP, keeping
the core DLLs and bundled MinGW runtime DLLs next to `CipherGB_GBC.exe`.
Run the EXE directly; it uses native Windows menus, an Open File dialog,
GDI rendering, WinMM audio and XInput-compatible controllers. No SDL2 or GTK3
installation is needed on Windows.

From an MSYS2 MinGW64 terminal with GCC, CMake, Ninja and zlib installed:

```bash
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON
cmake --build build/windows --parallel 4
```

The output is placed in `built/`. When running outside the development
environment, include the required runtime DLLs; the published Windows ZIP is
designed to contain these dependencies. Windows application preferences are
stored in `%APPDATA%\CipherGB_GBC\`. Controller configurations use Windows
virtual-key codes, not Linux X11 key symbols.

## Controls and configuration

| Game Boy control | Default keyboard binding |
|---|---|
| D-pad | Arrow keys |
| A | `X` |
| B | `Z` |
| Select | `Backspace` |
| Start | `Enter` |

Use **Config → Controller...** to remap inputs; configuration pauses emulation. For original GB cartridges, **Config → Boot GB Rom in GBC** enables CGB compatibility mode and offers **Config → GBC Palette** presets; reset the cartridge to apply a core switch. **File → Reset** restarts the current cartridge. Preferences are stored under `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/` on Linux, and `%APPDATA%\CipherGB_GBC\` on Windows.

Battery-backed SRAM saves use `.sav` sidecars adjacent to the selected ROM/ZIP path. Supported RTC cartridges can also use `.rtc` sidecars. Back up important saves and ensure write permission to that directory.

## Accuracy and testing

**Latest source audit (CP027, 21 Nov 2026):** fresh builds and CTests passed, and a model-aware 4,630-unique-ROM inventory sweep completed without loader or input-integrity failures. Full-accuracy verdicts below are from the most recent longer-budget, hardware-model-qualified suites. These are **not percent-accurate scores**.

| Test group | Result | How to read it |
|---|---|---|
| DMG, 512 GBMicrotest, original FF82 | **465 PASS / 17 FAIL / 30 UNVERIFIED** | Fresh CP027 run, explicit ROM oracle |
| DMG, same 512 with separately audited source oracles | **476 PASS / 18 FAIL / 18 NOT_GRADED** | Source-audited expanded grading; 18 excluded from confirmed verdicts |
| Selected DMG Mooneye | **23/23 PASS** | Last complete CP024 selected suite; core unchanged in CP027 |
| CGB-only test ROMs | **14 confirmed PASS / 0 explicit confirmed FAIL / 1,938 UNVERIFIABLE** | Last full CP025 image/signature suite; 114 visual mismatches included among unverified |
| All CGB-relevant ROMs, incl. dual-mode & GB compatibility | **236 PASS / 279 visual differences / 3,603 UNVERIFIED** | Last full CP025 test suite; visual differences are not confirmed hardware failures |
| Fresh CP027 ROM loading/early-execution inventory | **7,308/7,308 successful executions** | 4,630 on CGB, 2,678 compatible ROMs on DMG; not a pass/fail hardware oracle |
| Fresh native regressions | **68/68 headless; 70/70 frontend-enabled** | Executed from the v0.2 source tree |
| X11 / ZIP smoke checks | **4 scripts passed** | Core switching, pixel rendering, controller dialog, ZIP/battery saves |

The CP027 15-frame bounded ROM sweep is a broad sanity check, **not** a substitute for the longer CP024 and CP025 accuracy budgets. No production hardware behavior was changed between CP026 and v0.2 preparation.

To run native regressions:

```bash
bash scripts/build-all.sh
# or: cmake -S . -B build/test -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_TESTS=ON -DCIPHER_BUILD_FRONTEND=ON
#     cmake --build build/test --parallel 4 && ctest --test-dir build/test --output-on-failure
```

See [Build and testing](docs/BUILD_AND_TEST.md) for reproduction and model selection. External ROM suites must be provided separately and verified against their own oracles.

## Known limitations

- DMG HBlank/STAT, OAM interrupt boundary and several HALT/PPU edge cases still have confirmed model-specific failing tests.
- CGB PPU pixel/scroll timing and image-reference mismatches remain insufficiently verified on physical hardware; a visual mismatch alone is not an independent FAIL verdict.
- Real link-cable peer emulation, printer integration, physical infrared pairing, exotic cartridge controllers and complete coverage of all desktop devices are not guaranteed.
- No application-level save-state menu or fullscreen mode is advertised in this build. On Windows, controller detection currently supports XInput index 0.
- The original firmware and external test cartridges are not included; boot-bypass behavior differs from some physical startup conditions.
- The Windows native frontend needs manual graphics/audio/gamepad testing on target Windows installations in addition to automated native builds and CTests.

## Documentation

| Document | Purpose |
|---|---|
| [User guide](docs/USER_GUIDE.md) | Application menus, inputs, saves and troubleshooting |
| [Build and testing](docs/BUILD_AND_TEST.md) | Build dependencies, native CTests and external ROM protocol |
| [Architecture](docs/ARCHITECTURE.md) | Two-core structure, build-time model split, frontend and public APIs |
| [System completeness & accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | Full DMG/CGB subsystem assessment and test-ROM statistics |
| [v0.2.1 release notes](docs/RELEASE_NOTES_v0.2.1.md) | Windows and Linux binaries, installation, and limitations |
| [v0.2 release notes](docs/RELEASE_NOTES_v0.2.md) | Previous version baseline |
| [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md) | Copyright, trademark, artwork and license caveats |
| [Contributing](CONTRIBUTING.md) | Reporting defects and developing hardware-accurate changes |

## Project status and legal notice

**CipherGB_GBC** is an independent, unofficial HodgkinsStudios project, not affiliated with or endorsed by Nintendo. Game Boy, Game Boy Color and related marks belong to their respective holders. Users are responsible for obtaining and using game/boot ROMs lawfully. The logo artwork is retained from the existing repository; its public-distribution rights must be reviewed independently.

**Licensing:** No general open-source license has been granted by this source repository. The project owner must choose and authorize any license; third-party notices and asset rights remain subject to review. See [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md).

*HodgkinsStudios · CipherGB_GBC v0.2.1 experimental cross-platform prerelease.*
