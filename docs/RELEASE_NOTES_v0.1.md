# CipherGB_GBC v0.1 — Release Notes

**Status:** release candidate / experimental preview (not published as a GitHub Release).

## Overview

CipherGB_GBC v0.1 is the initial public-facing source release candidate of HodgkinsStudios' Nintendo Game Boy and Game Boy Color emulator for Linux/X11, written in C++17. Its two model-specific shared cores share implementation source while providing separate C ABIs behind one frontend.

## Included

- GB (DMG) and GBC (CGB) CPU/PPU/APU/memory subsystem implementations with model-dependent timing logic.
- Built-in X11 frontend, keyboard remapping, optional SDL2-controller input, emulator audio and ROM selection.
- `.gb`, `.gbc` and single-ROM `.zip` loading; cartridge battery saves and supported MBC3 RTC sidecars.
- CMake and Code::Blocks source projects; fast production-only build and full CTest build/run scripts.
- Evidence-backed subsystem audit, per-test baseline records, architecture and user/build instructions.
- HodgkinsStudios CipherGB_GBC emblem in repository assets and README.
- GitHub Actions Ubuntu build/test workflow (runs only after publishing to a GitHub repository).

## Verification status

- 53/53 internal CTest cases passed on the CP39 baseline and the CP40 GitHub-preparation re-run.
- Selected external GB CPU tests: 11/11 Blargg PASS signatures, selected Mooneye acceptance: 51/60, selected Mooneye PPU/OAM DMA: 15/15.
- Five X11 GUI smoke checks and two GB/GBC ZIP + save checks passed at CP39.
- Eight separate CGB diagnostics executed without invalid opcodes; expected visual results were **not verified**.

These are bounded test subsets, **not total compatibility figures**. Test-ROM binaries and commercial ROMs are not redistributed.

## Known limitations

- Remaining DMG sprite/STAT timing discrepancies in original hardware-targeted Wilbertpol cases.
- Incomplete CGB reference-oracle coverage of HDMA, color priority and boot timing.
- Audio edge cases, infrared and physical link communication, long-duration gameplay, unusual MBC peripherals and cross-platform ports still need work.
- The frontend has no integrated save-state or fullscreen UI in this version.

## Platform and release caveats

- **Primary platform:** Linux with X11, C++17 and CMake >= 3.16.
- **No ready-to-run binary is included** in the clean source candidate. Run `bash scripts/build-emulator.sh` to build locally.
- **License/legal review is outstanding.** Confirm code ownership, permissions to publish logo artwork and third-party attributions; no license is silently assigned.

See [README](../README.md), [System accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md), [Build guide](BUILD_AND_TEST.md) and [Release readiness](RELEASE_READINESS.md).
