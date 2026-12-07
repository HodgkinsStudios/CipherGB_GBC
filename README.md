<div align="center">
  <img src="assets/CipherGB_GBC_Logo.png" alt="CipherGB_GBC — HodgkinsStudios Game Boy and Game Boy Color emulator emblem" width="440">

  # CipherGB_GBC

  **A Game Boy and Game Boy Color emulator for Linux**

  **HodgkinsStudios** · **v0.3.1** · **C++17**

  [Getting started](#getting-started) · [Features](#features) · [Accuracy and testing](#accuracy-and-testing) · [Documentation](#documentation)
</div>

---

**CipherGB_GBC** is a Linux/X11 desktop emulator for the original **Nintendo Game Boy (DMG)** and **Game Boy Color (CGB)**. It contains two independently compiled, model-specific shared libraries and an X11 frontend, with cartridge ROM loading, controller remapping, audio output, and battery-backed saves.

> **v0.3.1 is an experimental accuracy and desktop update.** A passing internal regression suite does not mean complete hardware accuracy or universal game compatibility. See the [full system completeness and accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) before interpreting test numbers.

## Features

| Area | Implementation |
|---|---|
| Systems | Separate `CipherGB_Core` (DMG) and `CipherGBC_Core` (CGB) shared libraries, common C++17 implementation sources, independent C ABIs |
| Cartridge images | `.gb`, `.gbc`, `.gbx` (supported GBX 1.0 metadata), and single-ROM ZIP archives using Store or Deflate compression |
| CPU and memory | SM83-compatible instruction execution, interrupt and timer logic, ROM/RAM banking, MBC1/MBC1M/MBC2/MBC3/MBC5, Wisdom Tree, HuC1, HuC3, Sachen MMC1 and NT old type 1 on both cores; MBC7 digital model on GBC |
| Video | DMG and CGB PPU paths, background/window/OBJ rendering, CGB attributes and palette RAM, OAM DMA with refined DMG bus contention, and CGB VRAM DMA |
| Audio | Four-channel APU model with per-core channel enables, buffered PCM and host audio playback |
| Input | Independent GB and GBC keyboard/gamepad mappings, raw joystick buttons/axes/hats and automatic hotplug |
| Desktop | CipherSMS-style navy pixel interface, native choosers, integer scaling, fullscreen modes, pause/mute, speed controls, bounded in-memory rewind, PNG and AVI capture |
| Persistence | Supported cartridge SRAM and MBC3/HuC3 RTC persistence; saved application preferences |
| Development | CMake, Code::Blocks projects, 83 headless / 87 frontend-enabled native regression tests, headless public APIs |

Hardware accuracy is not complete. Unresolved areas include DMG HBlank/STAT and line-144 interrupt timing, less-validated CGB visual fetch and scroll behavior, and uncommon cartridge/peripheral functions. Link/IR electrical interfaces exist at the core API level but the application does not provide a complete two-console cable, printer, or physical IR integration.

## Getting started

**Supported development environment:** Linux with X11, C++17, CMake 3.16+, X11 headers, and zlib. SDL2 is optional at runtime for gamepads and audio. The File menu uses the GTK3 runtime for its file picker; command-line ROM loading works without GTK3. Ubuntu/Debian dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev libgtk-3-0
```

Build only the production emulator and both cores:

```bash
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

For explicitly specified cartridge metadata, see [GBX 1.0 support](docs/GBX.md).

Open a lawfully obtained `.gb`, `.gbc`, `.gbx`, or supported single-ROM `.zip` with **File → Load Rom**, or pass the path on launch:

```bash
./built/CipherGB_GBC "/path/to/game.gbc"
```

Check the build with `./built/CipherGB_GBC --version`. The executable uses `libCipherGB_Core.so` and `libCipherGBC_Core.so` from `built/`. Optional user-owned boot ROMs may be supplied with `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. **No game ROMs, boot ROMs, or external test-ROM binaries are distributed.**

## Linux x64 release

**v0.3.1 is Linux/X11 only.** Build the emulator with the instructions above. The executable and both model-specific shared libraries must be kept together for a binary distribution. The host requires compatible X11, zlib and C++ runtime libraries; SDL2 is optional at runtime for audio and gamepads; the graphical file picker requires GTK3.

This source package contains no compiled binaries. For Linux x64 release assets, see the [GitHub releases page](https://github.com/HodgkinsStudios/CipherGB_GBC/releases). Historical releases remain available independently.

## Controls and configuration

| Game Boy control | Default keyboard binding |
|---|---|
| D-pad | Arrow keys |
| A | `X` |
| B | `Z` |
| Select | `Backspace` |
| Start | `Enter` |

Use **Configure → Controller Input** to remap the separate GB and GBC profiles; configuration pauses emulation. For original GB cartridges, **System → Boot GB Rom in GBC** enables CGB compatibility mode and offers **System → GBC Palette** presets; reset the cartridge to apply a core switch. **File → Reset** restarts the current cartridge. Preferences are stored under `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/`. Escape cycles windowed/fullscreen/stretched; F12 captures PNG, F9/F10 record AVI, and holding Tab fast-forwards and holding the grave/backtick key rewinds. Both transport bindings are configurable per core. Audio → GB/GBC Channel Audio controls the active core’s four channels. See the [User guide](docs/USER_GUIDE.md) for the full menu and capture paths.

Battery-backed SRAM saves use `.sav` sidecars adjacent to the selected ROM/ZIP path. MBC3 timer cartridges also use `.rtc` timestamp sidecars; HuC3 clock state is included in the supported battery data. Back up important saves and ensure write permission to that directory.

## ROM compatibility

The v0.3 title-screen sweep covered 1,382 distinct ROM hashes and all 2,363 eligible combinations. Its startup verdicts are historical; v0.3.1 has not received a fresh title-screen sweep. All 2,363 automatic loader results were rechecked on the release candidate, with no changes.

| Core | Eligible | Historical startup PASS | FAIL | UNVERIFIED | v0.3.1 loader accepted |
|---|---:|---:|---:|---:|---:|
| GB | 981 | 869 | 2 | 110 | 979 |
| GBC | 1,382 | 1,210 | 2 | 170 | 1,380 |
| **Combined** | **2,363** | **2,079** | **4** | **280** | **2,359** |

Loader acceptance is not a title-screen or gameplay pass. See [ROM compatibility](docs/COMPATIBILITY.md) and [complete compatibility CSV](docs/COMPATIBILITY_RESULTS.csv) for per-ROM hashes, historical evidence and current loader codes.

## Accuracy and testing

v0.3.1 improves CGB boot/register state, OAM DMA bus arbitration and banking, serial clocks, CH3 wave RAM, APU power reset, VRAM DMA and PPU memory release / OBJ alignment. The independent DMG implementation was preserved during the GBC-focused accuracy series.

| GBC tracking | v0.3 baseline | v0.3.1 (ACC015) |
|---|---:|---:|
| PASS | 1,964 | **2,282** |
| Outstanding FAIL | 1,256 | **938** |
| UNVERIFIED | 722 | 722 |
| MODEL_MISMATCH | 688 | 688 |

**318 original failures resolved (25.32%).** The latest qualified GBC run tested 3,183 ROMs: 2,203 PASS, 928 FAIL, 52 UNVERIFIED; 37 supplementary checks yielded 36 PASS and one unchanged historical visual discrepancy. The other 1,410 rows were not rerun. Tracking combines historical and current evidence; ten originally failing cases remain inconclusive. ACC015 adds opt-in host audio masks and in-memory clones to both cores; all 3,183 qualified verdicts match ACC012. The subsequent paired GB comparison covers all 1,207 historical PASS/FAIL entries over their recorded frame budgets; every observable digest matches ACC014 (not a fresh hardware-oracle rerun). The historical GB diagnostic results are unchanged: 1,093 PASS, 114 FAIL, 1,371 UNVERIFIED, 324 LOAD_BLOCKED, 100 MODEL_MISMATCH (3,002 attempts).

Native verification: **87/87 CTests and 7/7 X11 integrations passed**, reproduced from the clean release source in ACC016 with identical ACC015 core hashes. See [accuracy charts and methodology](docs/ACCURACY.md), [full accuracy CSV](docs/ACCURACY_RESULTS.csv) and [release verification](docs/RELEASE_VERIFICATION.md). Neither coverage nor test-pass counts establish a universal hardware accuracy percentage.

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
- No persistent save-state menu or snapshot-based TAS is provided. Rewind is bounded to about six emulated seconds and is disabled during recording.
- The original firmware and external test cartridges are not included; boot-bypass behavior differs from some physical startup conditions.

## Documentation

| Document | Purpose |
|---|---|
| [Frontend feature parity](docs/FRONTEND_FEATURE_PARITY.md) | CipherSMS-style redesign, implemented and deferred features |
| [User guide](docs/USER_GUIDE.md) | Application menus, inputs, saves and troubleshooting |
| [Build and testing](docs/BUILD_AND_TEST.md) | Build dependencies, native CTests and external ROM protocol |
| [Architecture](docs/ARCHITECTURE.md) | Two-core structure, build-time model split, frontend and public APIs |
| [ROM compatibility](docs/COMPATIBILITY.md) | Historical startup verdicts, current v0.3.1 loader recheck and SHA-256 |
| [External hardware accuracy test ROMs](docs/ACCURACY.md) | Historical baseline and current GBC tracking, full ROM SHA-256 chart and verification methods |
| [System completeness & accuracy audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) | DMG/CGB subsystem assessment and limitations |
| [v0.3.1 release notes](docs/RELEASE_NOTES_v0.3.1.md) | Accuracy upgrade and desktop redesign; release candidate |
| [Release verification and checklist](docs/RELEASE_VERIFICATION.md) | Exact-build evidence and publication steps |
| [v0.3 release notes](docs/RELEASE_NOTES_v0.3.md) | Release highlights, Linux installation and limitations |
| [GBX cartridge metadata](docs/GBX.md) | Explicit hardware configurations and supported metadata |
| [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md) | Copyright, trademark, artwork and license caveats |
| [Contributing](CONTRIBUTING.md) | Reporting defects and developing hardware-accurate changes |

## Project status and legal notice

**CipherGB_GBC** is an independent, unofficial HodgkinsStudios project, not affiliated with or endorsed by Nintendo. Game Boy, Game Boy Color and related marks belong to their respective holders. Users are responsible for obtaining and using game/boot ROMs lawfully. The logo artwork is retained from the existing repository; its public-distribution rights must be reviewed independently.

**Licensing:** No general open-source license has been granted by this source repository. The project owner must choose and authorize any license; third-party notices and asset rights remain subject to review. See [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md).

*HodgkinsStudios · CipherGB_GBC v0.3.1.*
