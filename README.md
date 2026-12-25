<p align="center">
  <img src="assets/CipherGB_GBC_Logo.png" width="144" alt="CipherGB_GBC logo" />
</p>
<h1 align="center">CipherGB_GBC</h1>
<p align="center"><strong>Game Boy and Game Boy Color emulation for Linux</strong><br />C++17 / X11</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherGB_GBC/releases"><img alt="Source version v0.4" src="https://img.shields.io/badge/version-v0.4-2563eb?style=flat-square" /></a>
  <img alt="Linux x86-64" src="https://img.shields.io/badge/platform-Linux%20x86--64-475569?style=flat-square" />
  <img alt="C++17" src="https://img.shields.io/badge/language-C%2B%2B17-00599C?style=flat-square" />
  <a href="docs/AUDIO_VERIFICATION_CP002.md"><img alt="GBC Blargg sound singles 12 of 12" src="https://img.shields.io/badge/GBC%20sound-12%2F12-16803c?style=flat-square" /></a>
  <a href="docs/STORAGE_VERIFICATION_CP003.md"><img alt="Native regression tests 89 of 89" src="https://img.shields.io/badge/regressions-89%2F89-16803c?style=flat-square" /></a>
</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherGB_GBC/releases"><strong>Download</strong></a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/BUILD_AND_TEST.md">Build from source</a> ·
  <a href="docs/README.md">Documentation</a> ·
  <a href="docs/RELEASE_NOTES_v0.4.md">Release notes</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

## Overview

CipherGB_GBC is a Game Boy and Game Boy Color emulator for Linux written in C++17. It uses separate model-specific emulation libraries with independent C APIs and a unified X11 desktop frontend.

| Blargg sound tests (GB / GBC) | Historical startup compatibility | Native regressions |
| :---: | :---: | :---: |
| **9 / 12 · 12 / 12** | **2,079 / 2,363 (87.98%)** | **89 / 89** |

Startup results are from v0.3; sound and regression results are from v0.4 verification.

**Source version:** v0.4.

**Platform support:** Linux (available), Windows and macOS (coming soon).

## Release highlights — v0.4

- Updated desktop interface with unified preferences and Light, Dark and System themes.
- Improved audio startup and channel behavior on both cores.
- Added independent audio controls, improved host buffering and recording safeguards.
- Centralized user data storage with non-destructive legacy save fallback.
- Recorded 89 passing native regressions and eight passing X11 integration checks.

[Release notes](docs/RELEASE_NOTES_v0.4.md) · [Release verification](docs/RELEASE_VERIFICATION_v0.4.md)

## Desktop experience

The desktop supports configurable keyboard and gamepad input, separate GB/GBC profiles, integer scaling, fullscreen modes, compatibility palettes, rewind and video recording. See the [user guide](docs/USER_GUIDE.md) for configuration and controls.

## Compatibility

| Historical v0.3 startup status | GB | GBC | Combined | Share |
|---|---:|---:|---:|---:|
| PASS | 869 | 1,210 | 2,079 | 87.98% |
| FAIL | 2 | 2 | 4 | 0.17% |
| UNVERIFIED | 110 | 170 | 280 | 11.85% |
| **Total eligible combinations** | **981** | **1,382** | **2,363** | **100.00%** |

Compatibility testing covers 1,382 distinct SHA-256 cartridge hashes from 1,620 archive entries; 238 exact duplicates were excluded. Original GB and dual-mode cartridges can be eligible on both cores, so the combined denominator counts core/ROM combinations rather than unique games. The collection is not exhaustive; additional releases, revisions, translations and homebrew may remain untested.

### Loader verification

| Core | Eligible | Accepted | Rejected |
|---|---:|---:|---:|
| GB | 981 | 979 | 2 |
| GBC | 1,382 | 1,380 | 2 |
| **Combined** | **2,363** | **2,359** | **4** |

Loader results matched the historical baseline during subsequent verification. Loader acceptance is not a startup pass; the startup verdicts remain historical. A startup PASS indicates a recognizable title, menu or equivalent milestone, not full gameplay. Dump warnings are retained separately and do not independently establish corruption.

[Complete compatibility register](docs/COMPATIBILITY.md) · [Per-ROM results and SHA-256 hashes](docs/COMPATIBILITY_RESULTS.csv)

## Hardware accuracy

| Diagnostic tracking | Pass | Fail / outstanding | Unverified | Load blocked | Model mismatch |
|---|---:|---:|---:|---:|---:|
| GB (v0.3 historical) | 1,093 | 114 | 1,371 | 324 | 100 |
| GBC (v0.3 historical) | 1,964 | 1,256 | 722 | 0 | 688 |
| GBC (v0.3.1 cumulative) | 2,282 | 938 | 722 | 0 | 688 |

The GBC accuracy series resolved 318 of the original 1,256 failures. Ten originally failing cases remain inconclusive and are included in the outstanding count. The GB register excludes 1,628 non-applicable entries.

### Focused v0.4 verification

| Check | Previous | Recorded result |
|---|---:|---:|
| Blargg GB sound singles | 3 / 12 | 9 / 12 |
| Blargg GBC sound singles | 8 / 12 | 12 / 12 |
| Native CTest regressions | — | 89 / 89 |
| X11 integration checks | — | 8 / 8 |

CGB SameSuite raw signature matches also improved from 10 to 11 of 70; non-passing signatures remain unverified in that comparison.

The [accuracy documentation](docs/ACCURACY.md) identifies the diagnostic suites, 4,630 distinct test ROM hashes, model-specific results, verification methodology and supporting evidence. Historical tracking and focused v0.4 results are reported separately; neither establishes a universal hardware accuracy percentage.

[Diagnostic ROM register](docs/ACCURACY_RESULTS.csv) · [Focused audio evidence](docs/accuracy/release/cp002_audio_overlay.csv) · [Hardware completeness](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md)

## Getting started

See [Releases](https://github.com/HodgkinsStudios/CipherGB_GBC/releases) for available Linux x64 packages. Keep the executable and both model-specific shared libraries together. The desktop requires an X11 or compatible Xwayland session. SDL2 provides host audio and gamepad support; GTK3 provides the graphical file picker, and Cairo optionally improves font rendering.

For source builds on Ubuntu/Debian, install the dependencies (older distributions use `libgtk-3-0` instead of `libgtk-3-0t64`):

```bash
sudo apt update
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev libgtk-3-0t64 libcairo2
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

Open a lawfully obtained `.gb`, `.gbc`, `.gbx` or supported single-ROM `.zip` through **File → Open ROM**, or pass its path on launch:

```bash
./built/CipherGB_GBC "/path/to/game.gbc"
```

Check the version using `./built/CipherGB_GBC --version`. To build and run native regressions, use `bash scripts/build-all.sh`. The [build guide](docs/BUILD_AND_TEST.md) covers CMake 3.16+, Code::Blocks, headless APIs and external test reproduction. No external ROMs or firmware are supplied.

## Features

| Emulation | Desktop and peripherals |
|---|---|
| Separate DMG and CGB cores with automatic cartridge-based selection | Six menus, Light/Dark/System appearance and unified Preferences |
| SM83-compatible CPU, interrupts, timers and model-specific memory behavior | Independent GB/GBC keyboard and gamepad mappings, automatic hotplug |
| MBC1/MBC1M/MBC2/MBC3/MBC5; Wisdom Tree, HuC1, HuC3, Sachen MMC1 and NT old type 1; GBC MBC7 digital model | GB/GBC/GBX cartridge images and single-ROM ZIP loading (Store/Deflate) |
| DMG/CGB PPU, OAM DMA, CGB palettes, attributes and VRAM DMA | Integer scaling, fullscreen modes, twelve GBC compatibility palettes |
| Four-channel APU and per-core audio masks | Host mute, speed control, rewind, PNG screenshots and AVI video/PCM recording |
| Battery-backed SRAM and supported MBC3/HuC3 RTC persistence | Centralized settings and save storage, optional owner-supplied boot ROMs |
| Independent public C APIs, serial and infrared electrical interfaces | CMake and Code::Blocks projects, headless native regression tools |

Original GB games normally use the GB core. Enable **Boot GB ROM in GBC** in Emulation preferences and reset to use the GBC compatibility mode. See [GBX metadata](docs/GBX.md) for supported explicit cartridge configurations. Optional boot ROMs can be imported through File or supplied through `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`.

## Controls

| Action | Default |
| :--- | :--- |
| D-pad | Arrow keys |
| A / B | X / Z |
| Select / Start | Backspace / Enter |
| Open ROM | Ctrl+O |
| Display mode cycle | Esc |
| Toggle fullscreen | F11 |
| Reset / pause | F5 / F8 |
| Screenshot | F12 |
| Start / stop AVI | F9 / F10 |
| Rewind / fast-forward | Hold grave (backtick) / Tab |
| Configure keyboard or controller | Settings → Controller configuration |

See the [user guide](docs/USER_GUIDE.md) for configuration, save file locations, boot ROMs, recording and shortcuts.

## Known limitations

- DMG DMA high-page stack reads, HBlank/STAT, line-144 interrupt and HALT/PPU edge cases remain incomplete.
- CGB pixel fetch, scroll timing and some image-reference discrepancies require further hardware validation.
- Uncommon cartridge hardware, complete link-cable peer emulation, printer and physical infrared integration are not fully supported.
- Persistent disk save states, snapshot-based TAS and live cheat overlays are not implemented. Rewind is memory-only, limited to about six emulated seconds and disabled during recording, as is fast-forward.
- Physical controller hotplug, audio playback, real GTK chooser interaction, high-DPI behavior and the Code::Blocks IDE build remain manual verification tasks.
- Linux/X11 is the supported platform. Boot-bypass initialization may differ from physical startup behavior; startup compatibility is not full-game verification.

## Documentation

| Getting started | Technical reference |
|---|---|
| [User guide](docs/USER_GUIDE.md) | [Core architecture](docs/ARCHITECTURE.md) |
| [Build and testing](docs/BUILD_AND_TEST.md) | [Accuracy and diagnostics](docs/ACCURACY.md) |
| [Frontend feature parity](docs/FRONTEND_FEATURE_PARITY.md) | [ROM compatibility](docs/COMPATIBILITY.md) |
| [GBX cartridge metadata](docs/GBX.md) | [System completeness audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) |
| [v0.4 release notes](docs/RELEASE_NOTES_v0.4.md) | [v0.4 verification](docs/RELEASE_VERIFICATION_v0.4.md) |
| [v0.3.1 release notes](docs/RELEASE_NOTES_v0.3.1.md) · [v0.3 release notes](docs/RELEASE_NOTES_v0.3.md) | [Release verification and checklist](docs/RELEASE_VERIFICATION.md) |
| [Contributing](CONTRIBUTING.md) | [Legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md) |
| [Runtime storage verification](docs/STORAGE_VERIFICATION_CP003.md) | [Audio verification](docs/AUDIO_VERIFICATION_CP002.md) |

See the [documentation index](docs/README.md) for additional technical references and historical records.

## Reporting issues

Please include the CipherGB_GBC version, Linux distribution, active GB/GBC core, cartridge SHA-256, expected and observed behavior, and steps to reproduce. Mention optional boot ROM use, mapper configuration or relevant diagnostic model when applicable. Search [existing issues](https://github.com/HodgkinsStudios/CipherGB_GBC/issues) first. Do not attach copyrighted game ROMs or firmware.

## Acknowledgements

CipherGB_GBC benefits from independent hardware diagnostic suites and the wider Game Boy emulation and preservation community.

| Project / test collection | Contribution |
| :--- | :--- |
| Blargg test ROMs | CPU and audio diagnostic coverage |
| Mooneye test suite | Model-specific hardware timing and behavior checks |
| Gambatte test collection | Detailed hardware and visual reference cases |
| SameSuite | Hardware signatures and APU behavior checks |
| dmg-acid2, cgb-acid2 and other independent diagnostics | Model-specific visual and subsystem validation |
| CipherNES / CipherSMS | Desktop design and shared UI helper lineage |

For the full suite inventory and recorded model-specific results, see [hardware accuracy](docs/ACCURACY.md). The adapted desktop helpers retain their supplied MIT notice; see [legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md).

## License

CipherGB_GBC is an independent HodgkinsStudios project. No general open-source license has been selected or granted for the repository. The MIT notice for adapted desktop helpers does not license the rest of the project. Existing logo artwork distribution rights require independent review. See [legal and attribution](docs/LEGAL_AND_ATTRIBUTION.md) for details.

No commercial game ROMs, console boot ROMs, external test-ROM binaries or compiled executables are included in the source distribution. Nintendo, Game Boy and Game Boy Color are trademarks of their respective owners. CipherGB_GBC is not affiliated with or endorsed by Nintendo.
