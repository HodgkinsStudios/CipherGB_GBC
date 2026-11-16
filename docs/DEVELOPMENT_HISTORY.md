# CipherGB_GBC — Consolidated Development History

This deliberately short engineering history replaces dozens of legacy checkpoint reports in the clean CP39 distribution. Exact earlier engineering snapshots remain preserved in their immutable Google Drive checkpoint folders. This summary does **not** assert unseen improvements between those snapshots.

| Milestone | Main outcome |
|---|---|
| CP17–CP23 | GB and GBC independent C ABI shared libraries, CGB hardware pathways, CPU coverage, RTC/APU/IRQ improvements, initial synthetic tests and external baseline |
| CP24 | Shared X11 frontend gained single-ROM ZIP loading with battery save support |
| CP25–CP28 | DMG PPU incremental OAM selection and tile-row latching, BG/window FIFOs, WY/WX trigger, OBJ fetch phase work |
| CP29–CP31 | DMG STAT/LCD startup, OAM DMA and PPU/CPU bus details, wave channel latch, additional regression tests |
| CP32 | Window and GBC compatibility palette frontend improvements, options persistence, strengthened GUI tests |
| CP33–CP36 | DMG LY read phases, mode-2 tail OAM bus behavior, LCD enable boundary, BG/OBJ FIFO arbitration; selected PPU/OAM suite grew to 15/15 |
| CP37 | DMG OAM DMA bus-domain behavior and serial clock phase; 53 internal regressions; selected other Mooneye signatures reached 51/60 |
| CP38 | Independent older Wilbertpol visual triage clarified 25 framebuffer FAILs, of which 5 have an original-DMG expected-pass source declaration; failed speculative hardware trial was reverted |
| **CP39** | Verified CP38 source, cleaned archival debris, consolidated docs, added production/test build entry points, reran selected baseline and authored independent dual-core audit; **no emulator hardware change** |
| **CP40** | Prepared public-facing v0.1 repository source: README with supplied emblem, release and user docs, legal review, GitHub Actions Linux test workflow and explicit pre-publication blockers; **no emulator hardware change** |

**Test interpretation:** Selected ROM suites and synthetic regressions are not percentages of total hardware correctness. Preserve hardware model specificity, frame budgets and criteria shown in the completeness/accuracy audit.
