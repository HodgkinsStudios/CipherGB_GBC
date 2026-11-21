# CipherGB_GBC v0.2 — Release Notes

**Release candidate:** experimental, Linux/X11 **source-only** preparation. The repository main branch is updated for v0.2, but this document does not itself create a GitHub tag or published Release.

## Highlights since v0.1

- Continued accuracy research in both independently compiled DMG and CGB cores.
- DMG GBMicrotest source-audited baseline reached 476 PASS / 18 FAIL / 18 NOT_GRADED (512 unique ROMs).
- CGB-only longer-budget baseline characterized 1,952 ROMs: 14 explicit PASS; no explicit confirmed nonvisual FAIL; remaining 1,938 require verification (including 114 visual differences).
- Improved internal regression coverage: 68 headless / 70 frontend-enabled CTests passing.
- Source-only repository cleanup and refreshed documentation, with the original README logo retained.
- v0.2 CMake project and shared-object version metadata.

## Verification snapshot

- Fresh CP027 headless CTest: **68/68 PASS**.
- Fresh CP027 frontend-enabled CTest: **70/70 PASS**.
- Fresh model-aware ROM inventory: **4,630 unique ROMs, 7,308 executions, 0 load errors** (up to 15 frames in the broad fresh sweep).
- Fresh GBMicrotest FF82 suite: **465/17/30** (PASS/FAIL/UNVERIFIED).
- X11 frontend smoke: four scripts passing, including ZIP save path and GB↔GBC core switching.

The deeper CP024/CP025 ROM verdicts were run at their originally defined budgets and carried forward after source-code identity checks. **Do not interpret these numbers as overall accuracy percentages.**

## Known limitations

Hardware timing remains incomplete for certain DMG STAT/OAM and interrupt boundaries. CGB visual/scroll timing, HDMA corner cases, external link/IR and uncommon mappers remain incompletely hardware-verified. The supported frontend is Linux/X11; Windows/macOS builds and fullscreen/save-state menus are not advertised. No game ROMs, BIOS files, compiled executables or an automatically published GitHub v0.2 release are included.

See [System completeness and accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md), [Build guide](BUILD_AND_TEST.md) and [README](../README.md).
