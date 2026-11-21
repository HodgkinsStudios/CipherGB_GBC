# CipherGB_GBC v0.2 — System Completeness & Accuracy Audit

**HodgkinsStudios**  
**Audit baseline:** CP027 (21 November 2026); authoritative source CP026 (SHA-256 `0960198bbdd25730f6a9a10a5c9b1251c36a0dc5fc46b993f11fb0eed5961157`), source-only v0.2 preparation.  
**Scope:** independently compiled DMG and CGB cores, shared hardware implementation, Linux/X11 frontend, source and regression-test structure, external model-qualified ROM suites.  
**Status:** Experimental; no claim of complete transistor-level or game compatibility accuracy.

> **Executive assessment:** Both hardware cores are substantially implemented and pass all registered native regression tests. DMG has broad microtest coverage with **18 confirmed source-audited failures remaining**. CGB executes a large external test corpus, but most CGB-only ROMs do not provide trustworthy automatic grading; its 114 image-reference differences require physical/model-appropriate verification. Internal CTests measure regressions, not universal hardware correctness.

## 1. Evidence hierarchy and methodology

We distinguish four things that must never be combined into a single unsupported accuracy percentage:

1. **Implemented** means the corresponding hardware or frontend behavior is present in current source code.
2. **Native tested** means a targeted C++ regression test passes in a controlled environment.
3. **Externally passed/failed** means a hardware-model-appropriate ROM and source-validated oracle provide explicit evidence at the prescribed frame budget.
4. **Unverified** includes ROMs lacking an oracle, absent pass signatures, unresolved visual mismatches, revision/boot mismatches and tests outside the target model. **NOT_GRADED** items are explicitly excluded from verified PASS/FAIL.

Fresh CP027: verified CP026 source checksum and ZIP integrity; compiled headless and frontend Release builds; ran both CTest suites; ran four X11/ZIP smoke scripts; executed all 4,630 unique ROMs on the CGB core and 2,678 compatible ROMs on the DMG core for a bounded up-to-15-frame inventory sweep; separately reran all 512 DMG GBMicrotests at their four-frame budget. The full reference-budget CGB-only and broad GBC assessments are **inherited from CP025**, and selected DMG Mooneye from CP024; hardware source files are unchanged since those runs. The bounded sweep does **not** prove longer-ROM outcomes.

## 2. Native build and application verification

| Verification | Result | Evidence |
|---|---:|---|
| CP026 source archive SHA-256 and ZIP integrity | PASS | Checksum, archive member validation |
| Headless Release build and CTests | **68 / 68 PASS** | Fresh CP027 CMake + CTest |
| Frontend-enabled Release build and CTests | **70 / 70 PASS** | Fresh CP027 CMake + CTest |
| X11 core-selection smoke | PASS | DMG → CGB → DMG |
| X11 pixel framebuffer smoke | PASS | Expected pixel output |
| X11 controller configuration smoke | PASS | Save / Return modal |
| ZIP ROM open, shutdown and battery save smoke | **2 / 2 PASS** | DMG/CGB single-ROM ZIPs |
| Code::Blocks graphical IDE compilation | NOT EXECUTED | Projects retained; CMake frontend built |
| Windows, macOS and actual handheld hardware | NOT EXECUTED | No supported cross-platform build claim |

Native regressions were run against both separate model libraries and the frontend when enabled. A successful regression suite is evidence only for covered cases.

## 3. Complete DMG test-ROM status

| Suite / oracle | PASS | FAIL | UNVERIFIED / NOT_GRADED | Provenance |
|---|---:|---:|---:|---|
| **GBMicrotest (512 unique), original FF82** | **465** | **17** | **30 UNVERIFIED** | Fresh CP027 model-correct four-frame run |
| **GBMicrotest (same 512), source-audited expanded** | **476** | **18** | **18 NOT_GRADED** | Fresh ROM SHA-256 and FF82 comparison to CP024 independently audited oracle |
| Selected Mooneye DMG (23 ROMs) | **23** | **0** | **0** | Last complete CP024 selected ROM run, source unchanged |

**Open DMG accuracy issues:** 12 HBlank/STAT boundary cases, 3 line-144 OAM interrupt cases, and `halt_op_dupe_delay.gb`, `stat_write_glitch_l154_d.gb`, `ppu_spritex_vs_scx.gb`. `sprite4_0_a.gb` was fixed during CP024. The source-audited FAIL category includes source-validated expected bytes and should not be collapsed into the original FF82 oracle totals. The HALT/DIV discrepancy and interrupt-poll phase require actual hardware evidence before changes.

## 4. Complete CGB test-ROM status

**Last full reference-budget assessment: CP025, unchanged production GBC hardware code.**

| Target set | PASS | Confirmed explicit FAIL | Visual differences (unverified) | Other UNVERIFIED | Total |
|---|---:|---:|---:|---:|---:|
| **CGB-only ROMs** | **14** | **0** | **114** | **1,824** | **1,952** |
| Dual-mode ROMs | 29 | 0 | 101 | 1,506 | 1,636 |
| Original GB ROMs in CGB compatibility mode (excluding DMG-only microtests) | 193 | 0 | 64 | 273 | 530 |
| **CGB-relevant subtotal** | **236** | **0** | **279** | **3,603** | **4,118** |

CGB-only three-way summary: **14 PASS / 0 confirmed FAIL / 1,938 UNVERIFIABLE**, with 114 visual differences included in the 1,938. A screenshot mismatch may result from palette colorimetry, boot-ROM/register state, target revision, scroll timing or a true PPU defect. **No model-independent hardware failure is inferred from screenshot differences alone.**

The remaining 512 DMG-specific GBMicrotest diagnostics were executed in CGB mode for informational purposes only and **must not be graded as CGB hardware failures**. In the earlier CP025 run, they produced 293 FF82 PASS, 189 mismatched FAIL and 30 unverified, but those 189 have no model-appropriate fail meaning for CGB.

**Notable narrower signals:** Blargg individual CPU instruction tests: 11/11 pass signatures in the previous reference run. `cgb-acid2` matches the supplied RGB5 reference; `cgb-acid-hell` differs at only 2 of 23,040 reference pixels. These are useful visual checks, not comprehensive CGB PPU validation.

## 5. Fresh CP027 ROM inventory and bounded execution

The test input inventory contains **4,630 unique ROMs** identified by SHA-256 and grouped by model. A total of **7,308 model/ROM executions** were performed: 4,630 on CGB and 2,678 on DMG for all but the 1,952 CGB-only cartridges. The fresh bounded sweep capped each execution at 15 frames (or the original smaller budget); it was paired with a separate one-frame full inventory load test.

| Check | Result |
|---|---:|
| ROM data SHA-256 mismatches | **0** |
| ROM loader errors / unsupported input during this inventory | **0** |
| Executions through the two core ABIs | **7,308 / 7,308** |
| Bounded early outcomes | Collected per ROM; NOT substitutes for reference-budget accuracy grades |
| 512 DMG GBMicrotests at exact original four-frame budget | **465 / 17 / 30** |

The 15-frame input smoke sweep's intermediate PASS_SIGNATURE, RGB5 comparison and FF82 flags are retained only as evidence and are not merged into full-budget hardware-accuracy grades. The full CP025 CGB reference-budget results and CP024 DMG oracles remain the authoritative accuracy verdicts until a genuinely comparable complete rerun.

## 6. Hardware subsystem completeness matrix

The assessments below are **qualitative, source-driven**, not an invented numerical percentage. 'Implemented' means the feature exists; 'confidence' is based on current test evidence.

| Subsystem | DMG implementation / confidence | CGB implementation / confidence | Open risks |
|---|---|---|---|
| SM83 CPU and interrupts | Implemented; **high native, moderate external** | Implemented; **high native, partial external** | HALT bug, IRQ acceptance/read sampling phases |
| MMU, boot defaults and I/O | Implemented; **moderate** | Implemented with banked RAM/VRAM, KEY0/KEY1; **moderate** | Hardware-revision/firmware boot-state accuracy |
| Timers, divider, IF/IE and STAT IRQ | Implemented; **partial** | Implemented; **partial** | 12 HBlank/STAT and 3 line-144 OAM failures on DMG |
| PPU BG/window/OBJ/FIFO | Implemented; **partial high-sensitivity** | Implemented with CGB attributes/palettes; **partial visual evidence** | Pixel/scroll phase, sprite arbitration, priority and color comparisons |
| OAM DMA, memory bus contention | Implemented incl. DMG OAM corruption; **moderate** | Implemented; **moderate** | Edge-phase DMA/PPU arbitration |
| CGB GDMA / HBlank VRAM DMA | Not applicable | Implemented; **partial** | Timing, cancellation and uncommon source-bus cases |
| APU square, wave, noise, mixer | Implemented; **moderate native** | Implemented; **moderate native** | Analog/output and rare sweep/wave corner cases |
| ROM banking, SRAM, RTC | MBC1/MBC1M/2/3/5 and MBC3 RTC implemented; **moderate** | Same core cartridge support; **moderate** | Unusual mappers, out-of-range SRAM and very long RTC runs |
| Serial / link-port digital lines | Implemented bit-shift and external-edge APIs; **partial** | Implemented including CGB fast serial; **partial** | No complete peer link cable or printer frontend |
| Infrared / rumble | Not model-native (rumble cart API present) | Digital LED/input and MBC5 rumble state implemented; **limited** | No real optical link / physical peripheral integration |
| Frontend/display/input/saves | Linux/X11 implemented; GUI smokes PASS | Same frontend; GUI smokes PASS | Cross-platform support, long-play validation, unadvertised features |

### Priority accuracy debt

1. **DMG interrupt phase:** target HBlank/STAT and line-144 pending IF synchronization without regressing Mooneye `vblank_stat_intr-GS`.
2. **DMG HALT & timer phase:** distinguish HALT-bug DIV behavior and PPU-pixel fetch boundary; preserve known OAM corruption fix.
3. **CGB PPU reference validation:** rerun model/revision/boot-matched SCX-in-mode-3 and FIFO tests with physical-machine reference or hardware-validated oracle before changing code.
4. **CGB DMA & peripheral verification:** extended HDMA cancellation, blocked buses, serial fast clock, RTC carry and real peer connection cases.
5. **Real-game soak and portability:** longer audio/save/session tests and non-X11 builds where intended.

## 7. Release engineering and policy

v0.2 is a **source-only experimental preview** for Linux/X11. The old README's top logo is retained at `assets/CipherGB_GBC_Logo.png`. The project version in CMake is `0.2.0`. Obsolete CP39/CP40 evidence snapshots, old v0.1 release notes and the **automatic v0.1 publishing workflow** are removed; a v0.2 Linux build-and-test CI workflow remains. The repository contains no source-bundled copyrighted ROMs, boot firmware, compiled binaries, or personal checkpoint records.

The author has not chosen a public source license; no license grant is inferred or created. The logo's third-party rights must be checked before public distribution. **Updating main is not itself creating a GitHub tag or published Release**. The official CP027 checkpoint (outside the GitHub repo) retains raw run data, SHA-256 manifests and full handoff information.

## 8. External hardware reference and reproducibility

Technical criteria are cross-checked against public Game Boy documentation, particularly [Pan Docs](https://gbdev.io/pandocs/) (CPU/PPU, CGB registers, DMA and MBC behavior) and the [Open Game Boy Documentation Project](https://mgba-emu.github.io/gbdoc/). Neither reference substitutes for a physical DMG/CGB oracle when the reference model or boot state is disputed.

**Evidence locations:** private CP027 checkpoint for full 7,308-run CSV and native logs; CP025 Google Drive folder for the 4,630-ROM longer-budget CGB baseline and per-ROM image comparisons; CP024 folder for DMG 512-ROM source-audited oracle and 23 selected Mooneye tests. External copyrighted test input files are never included in GitHub source or checkpoint archives.
