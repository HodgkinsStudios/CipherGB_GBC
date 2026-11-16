# CipherGB_GBC — v0.1 GitHub Release Readiness

**Project:** HodgkinsStudios CipherGB_GBC  
**Status:** v0.1 source release prepared; final publication status is shown on the [GitHub Releases page](https://github.com/HodgkinsStudios/CipherGB_GBC/releases)  
**Source lineage:** CP38 verified → CP39 cleaned and audited → CP40 GitHub packaging

## Repository-preparation checklist

| Area | Status | Evidence / notes |
|---|---|---|
| Repository branding | **Prepared** | `assets/CipherGB_GBC_Logo.png` displayed at top of `README.md` |
| README and navigation | **Prepared** | Platform requirements, features, controls, builds, status and docs |
| Developer documentation | **Prepared** | Architecture, user/build guide, verified accuracy audit and source test evidence |
| Community/project docs | **Prepared** | `CONTRIBUTING.md`, bug-report template and v0.1 release notes (no ongoing changelog) |
| CI configuration | **PASS on GitHub** | [Linux build and regression tests](https://github.com/HodgkinsStudios/CipherGB_GBC/actions/runs/43793944777); invokes CMake, Xvfb and CTest |
| Production-only build | **Verified at CP40** | `bash scripts/build-emulator.sh`; builds application and two shared libraries only |
| Full internal test baseline | **53/53 at CP39 and CP40** | Preserved verification summary and CTest source; CP40 recheck recorded below |
| External test baseline | **Bounded** | Blargg 11/11; Mooneye selected acceptance 51/60; selected PPU/OAM 15/15; no blanket accuracy claim |
| Commercial ROMs / BIOS | **Not bundled** | Game/boot ROMs supplied by users for legal local testing only |
| Hardware source preservation | **Verified at CP39** | CP38→CP39 source byte-identical; CP40 source-change audit recorded below |
| Source license | **PENDING OWNER DECISION** | No license selected; do not assume redistribution authorization |
| Artwork release rights | **PENDING OWNER REVIEW** | Brand/visual references require copyright/trademark publication review |
| GitHub upload/tag/release | **Source uploaded; release prepared** | Main branch is public; consult [GitHub Releases](https://github.com/HodgkinsStudios/CipherGB_GBC/releases) for the live tag/publication status |

## Accuracy disclosures required at release

- v0.1 is an **experimental preview**, not “100% accurate” or “all games supported.”
- Selected Mooneye tests can be model-specific. A nonpassing signature can be a model mismatch, not an independently established hardware bug.
- Five original-DMG-applicable Wilbertpol sprite/STAT timing cases remain unresolved; 15/15 selected PPU/OAM signatures must be preserved.
- Eight supplied standalone CGB diagnostic ROMs executed, but lack independently validated expected-image oracles.
- Audio hardware edge cases, full CGB DMA/priority/STAT behavior, link/IR coupling and long play sessions are not certified.

## Remaining steps before public publication

1. Obtain an explicit source **license** decision and add `LICENSE` after checking third-party contributions.
2. Review redistribution of the supplied logo and any third-party characters, handheld trademarks or visual details; confirm permission or substitute cleared artwork.
3. Review dependency and test-sample attributions. Do **not** include commercial ROMs or unauthorized BIOS data.
4. The clean source was uploaded, and GitHub Actions passed on main. Confirm the `v0.1` tag and release metadata on the live GitHub Releases page.
5. Do not publish compiled Ubuntu binaries until they have been independently checked for runtime library resolution on the intended distribution.

## Verification evidence

- **CP39:** 53/53 CTest; 5/5 X11 GUI smoke, 2/2 synthetic GB/GBC ZIP/save smoke; external suites as listed above. Source evidence is in `docs/evidence/`.
- **CP40:** See verification addendum below; the repository preparation changes documentation, metadata, artwork, CI and packaging, not emulator hardware logic.

### CP40 fresh verification — 15 November 2026 (EST)

| Verification | Result | Scope |
|---|---|---|
| Full-build script (`scripts/build-all.sh`) | **PASS** | Both C++17 shared cores, X11 frontend, all test targets compiled; 53/53 CTest PASS |
| Production-only build (`scripts/build-emulator.sh`) | **PASS** | Built only `CipherGB_GBC` and its two required shared-core libraries |
| GitHub CI equivalent (`xvfb-run -a ctest --test-dir build/test --output-on-failure`) | **PASS** | 53/53 CTest at CP40; GitHub-hosted workflow subsequently completed successfully |
| X11 GUI (`scripts/smoke_cp32_gui.sh`) | **PASS** | 5/5 X11 integration checks under Xvfb |
| GB/GBC ZIP and battery save (`scripts/smoke_zip_roms.sh`) | **PASS** | 2/2 synthetic ROMs, proper core selection and 8192-byte battery files |
| Hardware and C ABI diff against CP39 | **UNCHANGED** | `src/`, `include/`, `tests/` byte-identical to CP39 |
| Compiler diagnostics | **2 warnings** | Existing unused local variables in `Ppu.cpp` and `Apu.cpp`; no compilation errors |

The logo/README/docs/CI work has no asserted hardware correctness improvement. CP39 external Blargg/Mooneye/CGB diagnostics were **not rerun in CP40**; their CP39 results remain explicitly historical and independently scoped.

See [README](../README.md), [release notes](RELEASE_NOTES_v0.1.md), [legal review](LEGAL_AND_ATTRIBUTION.md), and [accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
