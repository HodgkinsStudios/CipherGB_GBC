# Changelog

Notable project changes are documented here. Dates describe development/repository preparation, **not** necessarily public GitHub release publication.

## [Unreleased]

- Pending independent confirmation of additional DMG sprite/STAT timing and CGB graphics/HDMA correctness.
- Longer-term coverage for audio edge cases, additional peripherals and game compatibility.

## [0.1.0] — Release candidate (15 November 2026; not yet published)

- Established the separate compiled DMG and CGB cores with an X11 frontend.
- Supported GB/GBC single-ROM ZIP loading, optional boot ROMs, controller mapping, battery saves and core switching.
- Consolidated architecture, build/usage documentation and evidence-based hardware accuracy audit.
- Added emulator-only and full test build scripts, a GitHub Actions Linux CI workflow, release-oriented docs and the official README emblem.
- Preserved CPU/PPU/APU/front-end implementation logic during GitHub-preparation work; no new hardware accuracy claim is made by these documentation and packaging changes.
