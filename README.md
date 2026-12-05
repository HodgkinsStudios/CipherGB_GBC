<div align="center">
  <img src="assets/CipherGB_GBC_Logo.png" alt="CipherGB_GBC — HodgkinsStudios Game Boy and Game Boy Color emulator emblem" width="440">

  # CipherGB_GBC

  **A Game Boy and Game Boy Color emulator for Linux**

  **HodgkinsStudios** · **v0.3 (experimental Linux release)** · **C++17**

  [Getting started](#getting-started) · [Features](#features) · [Accuracy and testing](#accuracy-and-testing) · [Documentation](#documentation)
</div>

---

**CipherGB_GBC** is a Linux/X11 desktop emulator for the original **Nintendo Game Boy (DMG)** and **Game Boy Color (CGB)**. It contains two independently compiled, model-specific shared libraries and an X11 frontend, with cartridge ROM loading, controller remapping, audio output, and battery-backed saves.

> **v0.3 remains experimental.** A passing internal regression suite does not mean complete hardware accuracy or universal game compatibility. See the [full system completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) before interpreting test numbers.

## Features

| Area | v0.3 implementation |
|---|---|
| Systems | Separate `CipherGB_Core` (DMG) and `CipherGBC_Core` (CGB) shared libraries, common C++17 implementation sources, independent C ABIs |
| Cartridge images | `.gb`, `.gbc`, `.gbx` (supported GBX 1.0 metadata), and single-ROM ZIP archives using Store or Deflate compression |
| CPU and memory | SM83-compatible instruction execution, interrupt and timer logic, ROM/RAM banking, MBC1/MBC1M/MBC2/MBC3/MBC5, Wisdom Tree, HuC1, HuC3, Sachen MMC1 and NT old type 1 on both cores; MBC7 digital model on GBC |
| Video | DMG and CGB PPU paths, background/window/OBJ rendering, CGB attributes and palette RAM, OAM DMA with refined DMG bus contention, and CGB VRAM DMA |
| Audio | Four-channel APU model with buffered PCM and host audio playback |
| Input | Keyboard remapping; optional SDL2 gamepad support with runtime detection |
| Persistence | Supported cartridge SRAM and MBC3/HuC3 RTC persistence; saved application preferences |
| Development | CMake, Code::Blocks projects, 82 headless / 85 frontend-enabled native regression tests, headless public APIs |

Hardware accuracy is not complete. Unresolved areas include DMG HBlank/STAT and line-144 interrupt timing, less-validated CGB visual fetch and scroll behavior, and uncommon cartridge/peripheral functions. Link/IR electrical interfaces exist at the core API level but the application does not provide a complete two-console cable, printer, or physical IR integration.

## Getting started

**Supported development environment:** Linux with X11, C++17, CMake 3.16+, X11 headers, and zlib. SDL2 is optional at runtime for gamepads and audio. The File menu uses the GTK3 runtime for its file picker; command-line ROM loading works without GTK3. Ubuntu/Debian dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev
```

Build only the production emulator and both cores:

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

For explicitly specified cartridge metadata, see [GBX 1.0 support](docs/GBX.md).

Open a lawfully obtained `.gb`, `.gbc`, `.gbx`, or supported single-ROM `.zip` with **File → Open GB/GBC ROM...**, or pass the path on launch:

```bash
./built/CipherGB_GBC "/path/to/game.gbc"
```

The executable uses `libCipherGB_Core.so` and `libCipherGBC_Core.so` from `built/`. Optional user-owned boot ROMs may be supplied with `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. **No game ROMs, boot ROMs, or external test-ROM binaries are distributed.**

## Linux x64 release

**v0.3 is Linux/X11 only.** Build the emulator with the instructions above. The executable and both model-specific shared libraries must be kept together for a binary distribution. The host requires compatible X11, zlib and C++ runtime libraries; SDL2 is optional at runtime for audio and gamepads; the graphical file picker requires GTK3.

This source package contains no compiled binaries. A downloadable Linux x64 release asset, if published, will be available from the [GitHub releases page](https://github.com/HodgkinsStudios/CipherGB_GBC/releases). Historical releases remain available independently.

## Controls and configuration

| Game Boy control | Default keyboard binding |
|---|---|
| D-pad | Arrow keys |
| A | `X` |
| B | `Z` |
| Select | `Backspace` |
| Start | `Enter` |

Use **Config → Controller...** to remap inputs; configuration pauses emulation. For original GB cartridges, **Config → Boot GB Rom in GBC** enables CGB compatibility mode and offers **Config → GBC Palette** presets; reset the cartridge to apply a core switch. **File → Reset** restarts the current cartridge. Preferences are stored under `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/`.

Battery-backed SRAM saves use `.sav` sidecars adjacent to the selected ROM/ZIP path. MBC3 timer cartridges also use `.rtc` timestamp sidecars; HuC3 clock state is included in the supported battery data. Back up important saves and ensure write permission to that directory.

## ROM compatibility

The fresh v0.3 commercial title-screen sweep and first extended follow-up are complete; 280 startup verdicts remain UNVERIFIED. Exact duplicate ROM bytes across collections are counted only once; GB-compatible cartridges are tested on both cores, CGB-exclusive cartridges on GBC only.

| Core | Eligible | PASS | FAIL | UNVERIFIED | PENDING |
|---|---:|---:|---:|---:|---:|
| GB | 981 | 869 | 2 | 110 | 0 |
| GBC | 1,382 | 1,210 | 2 | 170 | 0 |
| **Combined** | **2,363** | **2,079** | **4** | **280** | **0** |

**Coverage: 2,363 / 2,363 executed (100.00%).** Startup verification is not a full-game or hardware-accuracy score. See [ROM compatibility](docs/COMPATIBILITY.md) for the complete SHA-256 chart and methodology, or download the [compatibility CSV](docs/COMPATIBILITY_RESULTS.csv).

## Accuracy and testing

v0.3 expands the native test suite and improves DMG OAM DMA source sampling, write contention, IE access and unusable OAM behavior. Implementation tests and external hardware diagnostics measure different things; neither is a universal hardware-accuracy or game-compatibility percentage.

| Test group | Coverage |
|---|---|
| Native regressions | **82/82 headless; 85/85 frontend-enabled PASS** (with Python 3) |
| GB and GBC cartridge tests | Standard and selected extended controllers; explicit GBX metadata |
| DMG hardware diagnostics | DMA, CPU/interrupt, timer, STAT, PPU and audio timing |
| CGB hardware diagnostics | CPU clocks, VRAM DMA, palettes, serial, infrared and banking |
| X11 / ZIP smoke checks | **5 scripts passed** — core switching, pixel rendering, controller dialog, ZIP/battery saves |

The fresh external diagnostic baseline attempted all 7,632 applicable ROM/core combinations across 4,630 distinct test ROMs. 7,308 executed; the 324 documented DMG-target tests with CGB-exclusive headers were blocked by the unchanged GB loader. An additional 398 diagnostic executions checked reference images or source-defined oracles.

| Core | PASS | FAIL | UNVERIFIED | LOAD_BLOCKED | MODEL_MISMATCH |
|---|---:|---:|---:|---:|---:|
| GB | 1,093 | 114 | 1,371 | 324 | 100 |
| GBC | 1,964 | 1,256 | 722 | 0 | 688 |
| **Combined** | **3,057** | **1,370** | **2,093** | **324** | **788** |

See [external hardware accuracy results](docs/ACCURACY.md) and the [detailed CSV](docs/ACCURACY_RESULTS.csv) for the complete name/SHA-256/status/verification-method chart, organized into ten linked pages for easier browsing. Test results are model- and oracle-qualified; neither the attempted coverage nor these totals establish a universal hardware accuracy percentage. Commercial compatibility is reported separately.

To run native regressions:

```bash
bash scripts/build-all.sh
# or: cmake -S . -B build/test -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_TESTS=ON -DCIPHER_BUILD_FRONTEND=ON
#     cmake --build build/test --parallel 4 && ctest --test-dir build/test --output-on-failure
```

See [Build and testing](docs/BUILD_AND_TEST.md) for reproduction and model selection. External ROM suites must be provided separately and verified against their own oracles.

## Known limitations

- DMG DMA high-page stack reads, transfer and interrupt boundaries, HBlank/STAT and HALT/PPU edge cases remain incomplete.
- CGB PPU pixel/scroll timing and image-reference mismatches remain insufficiently verified on physical hardware; a visual mismatch alone is not an independent FAIL verdict.
- Real link-cable peer emulation, printer integration, physical infrared pairing, exotic cartridge controllers and full portability beyond Linux/X11 are not guaranteed.
- No application-level save-state menu or fullscreen mode is advertised in this build.
- The original firmware and external test cartridges are not included; boot-bypass behavior differs from some physical startup conditions.

## Documentation

| Document | Purpose |
|---|---|
| [User guide](docs/USER_GUIDE.md) | Application menus, inputs, saves and troubleshooting |
| [Build and testing](docs/BUILD_AND_TEST.md) | Build dependencies, native CTests and external ROM protocol |
| [Architecture](docs/ARCHITECTURE.md) | Two-core structure, build-time model split, frontend and public APIs |
| [ROM compatibility](docs/COMPATIBILITY.md) | Completed initial and extended v0.3 commercial startup sweep; unique ROM SHA-256 and per-core status |
| [External hardware accuracy test ROMs](docs/ACCURACY.md) | Fresh dual-core diagnostic sweep, full ROM SHA-256 chart and verification methods |
| [System completeness & accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | DMG/CGB subsystem assessment and limitations |
| [v0.3 release notes](docs/RELEASE_NOTES_v0.3.md) | Release highlights, Linux installation and limitations |
| [GBX cartridge metadata](docs/GBX.md) | Explicit hardware configurations and supported metadata |
| [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md) | Copyright, trademark, artwork and license caveats |
| [Contributing](CONTRIBUTING.md) | Reporting defects and developing hardware-accurate changes |

## Project status and legal notice

**CipherGB_GBC** is an independent, unofficial HodgkinsStudios project, not affiliated with or endorsed by Nintendo. Game Boy, Game Boy Color and related marks belong to their respective holders. Users are responsible for obtaining and using game/boot ROMs lawfully. The logo artwork is retained from the existing repository; its public-distribution rights must be reviewed independently.

**Licensing:** No general open-source license has been granted by this source repository. The project owner must choose and authorize any license; third-party notices and asset rights remain subject to review. See [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md).

*HodgkinsStudios · CipherGB_GBC v0.3 experimental Linux release.*
