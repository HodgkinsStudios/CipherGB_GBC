<div align="center">
  <img src="assets/CipherGB_GBC_Logo.png" alt="CipherGB_GBC — HodgkinsStudios Game Boy and Game Boy Color emulator emblem" width="440">

  # CipherGB_GBC

  **A Game Boy and Game Boy Color emulator for Linux**

  **HodgkinsStudios** · **v0.1 (experimental preview)** · **C++17**

  [Getting started](#getting-started) · [Features](#features) · [Accuracy and testing](#accuracy-and-testing) · [Documentation](#documentation)
</div>

---

**CipherGB_GBC** is a desktop emulator for the original **Nintendo Game Boy (DMG)** and **Game Boy Color (CGB)**. It provides two model-specific shared-library cores behind a single X11 frontend, with ROM loading, controller configuration, audio, and battery-backed cartridge saves.

> **Release status:** v0.1 is an **experimental preview**, not a declaration of complete hardware accuracy or universal game compatibility. Development is active; review the [system accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) before relying on model-specific timing behavior.

## Features

| Area | v0.1 support |
|---|---|
| Systems | Independently compiled original-Game-Boy (DMG) and Game Boy Color (CGB) cores; shared C++ implementation sources, separate C ABIs |
| Cartridge loading | `.gb`, `.gbc` and single-ROM `.zip` archives (Store/Deflate) |
| CPU and memory | LR35902-compatible execution, interrupts, timers, cartridge header handling, banking and supported MBC families |
| Video | Background/window/sprite rendering, palettes, GBC color attributes, model-specific PPU and DMA paths |
| Sound | Emulated four-channel Game Boy APU with host audio playback |
| Input | Configurable keyboard controls; SDL2-backed gamepad detection and automatic switching when available |
| Persistence | Battery-backed SRAM and MBC3 RTC sidecars for supported cartridges; saved control and display options |
| Developer tooling | Headless core APIs, CTest regressions, Code::Blocks workspace and separate emulator/test build scripts |

**Important limitations:** accuracy is not complete, particularly for some DMG sprite/STAT timing cases and less-verified CGB visual/DMA behavior. Linked-console multiplayer, Game Boy Printer and real infrared transport are not integrated as complete end-user peripherals. The current frontend targets **Linux/X11**; other operating systems are not confirmed supported. See [Known limitations](#known-limitations).

## Getting started

**Requirements:** Linux with X11, a C++17 compiler, CMake 3.16+, X11 development headers and zlib development files. An SDL2 runtime library enables gamepad support when installed.

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev
```

Clone or extract the source, open a terminal in the project root and build **only the emulator**:

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

Open a legally obtained `.gb`, `.gbc` or compatible `.zip` from **File → Open GB/GBC ROM...**, or provide its path on launch:

```bash
./built/CipherGB_GBC "/path/to/your/game.gbc"
```

The executable loads the `libCipherGB_Core.so` and `libCipherGBC_Core.so` libraries from `built/`; keep the generated executable and libraries together. Optional user-provided boot ROMs can be configured with `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. **No commercial game ROMs or console boot ROMs are included.**

For advanced builds, headless cores, Code::Blocks and troubleshooting, read the [build and test guide](docs/BUILD_AND_TEST.md).

## Controls and configuration

Default keyboard mapping:

| Game Boy control | Keyboard |
|---|---|
| D-pad | Arrow keys |
| A | `X` |
| B | `Z` |
| Select | `Backspace` |
| Start | `Enter` |

Open **Config → Controller...** to remap keyboard or gamepad inputs and save bindings. When an SDL2-compatible controller is connected, it takes priority; disconnecting it returns control to the keyboard. Controller configuration pauses the emulation.

**Config → Boot GB Rom in GBC** selects GBC compatibility mode for original Game Boy cartridges; reset the loaded ROM to switch cores. When that option is selected, **Config → GBC Palette** exposes compatibility palette presets. **File → Reset** restarts the loaded cartridge.

Preferences are stored under `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/`. Battery saves are written alongside the selected ROM path using `.sav` and, for supported RTC cartridges, `.rtc` sidecars. Check that the ROM location is writable; back up saves before testing experimental builds. For ZIP input the save files use the ZIP path as their filename prefix.

## Accuracy and testing

The verified baseline (CP39) and fresh GitHub preparation build/regression run (CP40) are documented below. The CTest/GUI/ZIP counts were rerun at CP40; external ROM counts are retained from CP39. Counts are **specific measured test subsets**, not an overall compatibility or hardware-accuracy percentage.

| Test area | Most recent verified result |
|---|---:|
| Internal CTest regressions | **53 / 53 passed** |
| Selected Blargg CPU instruction ROMs | **11 / 11 passed** |
| Selected Mooneye acceptance ROMs | **51 / 60 pass signatures** |
| Selected Mooneye PPU/OAM DMA ROMs | **15 / 15 pass signatures** |
| X11 GUI smoke tests | **5 / 5 passed** |
| GB/GBC ZIP loading and save checks | **2 / 2 passed** |
| Supplied GBC standalone diagnostics | **8 executed; correctness inconclusive** |

**Test the repository checkout:**

```bash
bash scripts/build-all.sh
```

This builds the emulator **and** test executables, then runs CTest. External ROM suites are **not** included; their exact provenance, pass criteria and relevant test scripts are documented in the [accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) and [build guide](docs/BUILD_AND_TEST.md).

## Known limitations

- Certain original-DMG sprite/STAT phase cases still fail older hardware-targeted tests; the latest selected PPU/DMA suite passes but does not cover every edge case.
- Game Boy Color HDMA, color-PPU priority, boot behavior and some model-specific timing have not been comprehensively confirmed against reference hardware.
- Fine APU behavior, RTC persistence edge cases, extended real-game compatibility and physical link/IR peripherals require additional verification or implementation.
- The Linux X11 frontend and core tests are the supported development baseline; no Windows/macOS builds are advertised for v0.1.

Full, separate DMG/CGB assessments appear in the [system completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md). Please include the game/system model, reproduction steps and relevant output when reporting a defect—**do not upload copyrighted ROM or boot-ROM files**.

## Documentation

| Document | Purpose |
|---|---|
| [User guide](docs/USER_GUIDE.md) | Menus, setup, input, ROM files and saves |
| [Build and testing](docs/BUILD_AND_TEST.md) | Dependencies, production and test builds, CI and external validation |
| [Architecture](docs/ARCHITECTURE.md) | The two cores, public APIs, frontend boundaries and persistence |
| [System completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | Evidence-based subsystem assessments and known inaccuracies |
| [v0.1 release notes](docs/RELEASE_NOTES_v0.1.md) | Version scope and known limitations |
| [Development history](docs/DEVELOPMENT_HISTORY.md) | Concise engineering milestones |
| [Release readiness](docs/RELEASE_READINESS.md) | Historical pre-publication review and outstanding legal/compatibility checks |
| [Contributing](CONTRIBUTING.md) | Bug reports, development practices and test criteria |

## Project status and legal notice

This is an **independent, unofficial** HodgkinsStudios project; it is **not affiliated with, endorsed by, or sponsored by Nintendo**. Game Boy, Game Boy Color and associated trademarks belong to their respective owners. The project artwork includes references to third-party hardware/imagery; confirm the rights to public use before publishing the artwork. You must obtain and use game ROMs/boot ROMs in compliance with applicable law.

**License:** no open-source license has been selected in the source checkpoint. A license and any third-party attributions need the rights holder's explicit approval before public release; do not assume permission to redistribute this code or the artwork. See [Legal and attribution review](docs/LEGAL_AND_ATTRIBUTION.md).

*Created by HodgkinsStudios · CipherGB_GBC v0.1 experimental source preview.*
