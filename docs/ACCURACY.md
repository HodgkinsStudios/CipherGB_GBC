# CipherGB_GBC — Hardware accuracy

[Documentation index](README.md) · [Project README](../README.md)

## Scope

The historical diagnostic register contains 4,630 distinct test ROM hashes. Results are model-specific and depend on the applicable test oracle. Focused v0.4 evidence is reported separately from historical tracking.

> **v0.4 desktop update (December 12, 2026):** At CP001, GB and GBC core sources and public API were unchanged; both Release libraries were byte-identical to the v0.3.1 parent on the same toolchain. CP002 subsequently changes APU behavior in both cores (API unchanged). The hash-indexed tables below retain their original historical verdicts and qualification; no fresh full external ROM sweep is claimed. See [v0.4 verification](RELEASE_VERIFICATION_v0.4.md).

**Release candidate (ACC015, host-control update)** · CGB-C and DMG-C reference profiles where applicable. Results are ROM-, oracle- and model-specific, not a hardware-completeness score.

## v0.4 audio and APU verification (December 12, 2026)

Fresh Blargg memory-signature results: DMG 3 PASS / 8 FAIL / 1 UNVERIFIED → **9 PASS / 3 FAIL / 0 UNVERIFIED**; CGB 8 PASS / 3 FAIL / 1 UNVERIFIED → **12 PASS / 0 FAIL / 0 UNVERIFIED**. No prior PASS lost. SameSuite 70 CGB raw signature checks: 10 → 11 PASS_SIGNATURE; 2 applicable DMG checks: 1 → 1 PASS_SIGNATURE. Non-passing SameSuite raw results remain UNVERIFIED in this comparison because silicon targets vary. The 24 Blargg and 72 SameSuite model/ROM pairs are recorded in the hash-keyed [CP002 audio evidence overlay](accuracy/release/cp002_audio_overlay.csv) alongside the unchanged 4,630-row [historical accuracy index](ACCURACY_RESULTS.csv). Run `python3 scripts/merge-audio-index.py /path/to/expanded.csv` to reproduce CP002’s combined columns. Historical counts below are not regraded; fresh CP002 evidence supersedes old inconclusive records only for the explicitly retested model/hash. See [audio verification](AUDIO_VERIFICATION_CP002.md).

## Historical tracking results

318 originally failing GBC ROMs have confirmed FAIL → PASS transitions since v0.3 (25.32% of the original 1,256 failures). The GB implementation was not the accuracy-development target; the GB external verdicts below remain historical; ACC015 paired 1,093 historical GB PASS entries against ACC014 for 15 frames. The subsequent recovery verification extended the comparison to all 1,207 historical GB PASS/FAIL entries over their recorded frame budgets, with all observable digests matching.

| Core / evidence | PASS | FAIL / outstanding | UNVERIFIED | LOAD_BLOCKED | MODEL_MISMATCH | N/A |
|---|---:|---:|---:|---:|---:|---:|
| GB (v0.3 historical) | 1,093 | 114 | 1,371 | 324 | 100 | 1,628 |
| GBC (v0.3 historical) | 1,964 | 1,256 | 722 | 0 | 688 | 0 |
| GBC (v0.3.1 tracking) | **2,282** | **938** | 722 | 0 | 688 | 0 |

Tracking retains historical verdicts where not re-established. It is **not a fresh full-suite result**. All 4,630 distinct test-ROM hashes remain in the CSV.

## Latest executed GBC evidence

The ACC015 qualified 3,183-ROM sweep recorded 2,203 PASS, 928 FAIL, 52 UNVERIFIED. An additional 37 historical image/serial cases produced 36 PASS and one unchanged visual difference (192 RGB5 pixels, `gambatte/bgen/bgoff_bgon_sprite_above_window.gbc`). Combined, 3,220 distinct rows were rerun: 2,239 PASS, 928 FAIL, 52 UNVERIFIED, one VISUAL_DIFFERENCE. The other 1,410 rows were not rerun. Ten originally failing tests have inconclusive verdicts and remain in the 938 outstanding count. The historical visual PASS is retained only in the tracking column; it is not a fresh pass. ACC015 adds host-facing mixer and clone functions. Every qualified verdict matches ACC012, and the supplementary cases match ACC014; these are fresh executions.

- [Qualified per-ROM results](accuracy/release/qualified.csv)
- [Supplemental image/serial results](accuracy/release/historical_passes.csv)
- [Paired GB short behavior results](accuracy/release/gb_behavior.csv)
- [Paired GB recorded-budget results (1,207 entries)](accuracy/release/gb_parent_compare.csv)
- [Release verification and provenance](RELEASE_VERIFICATION.md)
- [Full CSV with all original and checkpoint verdicts](ACCURACY_RESULTS.csv)

## Accuracy development history

| Checkpoint | Main change | New passes | GBC tracking PASS | Outstanding FAIL |
|---|---|---:|---:|---:|
| v0.3 baseline | Original evidence | — | 1,964 | 1,256 |
| ACC001 | Boot handoff and OAM DMA bus domains | 54 | 2,018 | 1,202 |
| ACC002 | OAM DMA source-bus sampling / I/O | 69 | 2,087 | 1,133 |
| ACC003 | DMA source decoding and WRAM address-line contention | 102 | 2,189 | 1,031 |
| ACC004 | Extra OAM storage and DMA blocking | 24 | 2,213 | 1,007 |
| ACC005 | DMA bank latching | 4 | 2,217 | 1,003 |
| ACC006 | Serial divider and IRQ timing | 21 | 2,238 | 982 |
| ACC007 | CH3 wave RAM ownership and trigger delay | 13 | 2,251 | 969 |
| ACC008 | NR52 power reset; version retarget | 0 | 2,251 | 969 |
| ACC009 | VRAM DMA counter and source reads | 3 | 2,254 | 966 |
| ACC010 | GDMA setup and extra OAM aliases | 3 | 2,257 | 963 |
| ACC011 | Independent PPU palette/OAM bus release | 24 | 2,281 | 939 |
| ACC012 | Unclipped OBJ fetch alignment | 1 | 2,282 | 938 |
| ACC013 | Release preparation / loader recheck | 0 | 2,282 | 938 |
| ACC014 | CipherSMS-style frontend redesign | 0 | 2,282 | 938 |
| ACC015 | Per-core controls/audio and bounded rewind; fresh regression verification | 0 | 2,282 | 938 |
| ACC016 | Release audit; incorporate expanded GB comparison | 0 | 2,282 | 938 |

All retained changes were evaluated against prior qualified passes. ACC001–ACC007 originally targeted v0.4; the product target was changed to v0.3.1 in ACC008. No new core changes in ACC013 or ACC014. The exact parent checkpoint and historical experimental logs remain preserved separately.

## Current tracking by suite

| Suite | GBC baseline PASS | GBC baseline FAIL | GBC tracking PASS | GBC outstanding FAIL | GBC UNVERIFIED | GBC MODEL_MISMATCH |
|---|---:|---:|---:|---:|---:|---:|
| age-test-roms | 2 | 0 | 2 | 0 | 33 | 12 |
| blargg | 20 | 0 | 20 | 0 | 16 | 22 |
| bully | 0 | 0 | 0 | 0 | 1 | 0 |
| cgb-acid-hell | 0 | 0 | 0 | 0 | 1 | 0 |
| cgb-acid2 | 1 | 0 | 1 | 0 | 0 | 0 |
| dmg-acid2 | 0 | 0 | 0 | 0 | 1 | 0 |
| gambatte | 1740 | 1250 | 2055 | 935 | 472 | 60 |
| gbc-colorbars | 0 | 0 | 0 | 0 | 1 | 0 |
| gbmicrotest | 0 | 0 | 0 | 0 | 0 | 512 |
| little-things-gb | 1 | 0 | 1 | 0 | 1 | 0 |
| local-cgb-diagnostics | 0 | 0 | 0 | 0 | 8 | 0 |
| mbc3-tester | 0 | 0 | 0 | 0 | 1 | 0 |
| mealybug-tearoom-tests | 0 | 0 | 0 | 0 | 35 | 0 |
| mooneye-test-suite | 144 | 6 | 147 | 3 | 29 | 50 |
| mooneye-test-suite-wilbertpol | 42 | 0 | 42 | 0 | 55 | 24 |
| rtc3test | 0 | 0 | 0 | 0 | 1 | 0 |
| same-suite | 11 | 0 | 11 | 0 | 59 | 8 |
| scribbltests | 2 | 0 | 2 | 0 | 6 | 0 |
| strikethrough | 0 | 0 | 0 | 0 | 1 | 0 |
| turtle-tests | 1 | 0 | 1 | 0 | 1 | 0 |

## Historical v0.3 results summary

| Core | PASS | FAIL | UNVERIFIED | LOAD_BLOCKED | MODEL_MISMATCH | PENDING | N/A (header) | Attempted |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| GB | 1,093 | 114 | 1,371 | 324 | 100 | 0 | 1,628 | 3,002 |
| GBC | 1,964 | 1,256 | 722 | 0 | 688 | 0 | 0 | 4,630 |
| **Combined** | 3,057 | 1,370 | 2,093 | 324 | 788 | 0 | 1,628 | 7,632 |

- PASS: an explicit documented diagnostic result or exact applicable reference was satisfied.
- FAIL: a decoded diagnostic result explicitly differed from its expected result (including an explicit FF82 failure or Mooneye failure signature). A failing test is a measured result under this setup, not proof of a specific hardware defect.
- UNVERIFIED: a run completed, but the result oracle, completion, visual normalization, audio, manual input or model interpretation did not establish a reliable verdict. A visual difference alone is not a confirmed FAIL.
- LOAD_BLOCKED: a documented DMG-target test carried header 0xC0 and the unchanged automatic GB loader rejected it with -3. This is not an executed hardware diagnostic or an accuracy FAIL.
- MODEL_MISMATCH: the ROM ran, but its documented reference targets a different hardware model/revision. Excluded from qualified PASS/FAIL counts.
- N/A: CGB-exclusive 0xC0 header with no documented DMG target; not run on the GB core. PENDING: applicable run not yet executed.

## Historical v0.3 test suites

| Suite | GB PASS | GB FAIL | GB UNVERIFIED | GB load blocked | GB model mismatch | GB N/A | GBC PASS | GBC FAIL | GBC UNVERIFIED | GBC load blocked | GBC model mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| age-test-roms | 0 | 0 | 8 | 0 | 24 | 15 | 2 | 0 | 33 | 0 | 12 |
| blargg | 19 | 0 | 25 | 0 | 0 | 14 | 20 | 0 | 16 | 0 | 22 |
| bully | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| cgb-acid-hell | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| cgb-acid2 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 0 |
| dmg-acid2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| gambatte | 332 | 91 | 1,174 | 324 | 9 | 1,592 | 1,740 | 1,250 | 472 | 0 | 60 |
| gbc-colorbars | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 |
| gbmicrotest | 472 | 17 | 23 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 512 |
| little-things-gb | 0 | 0 | 2 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 |
| local-cgb-diagnostics | 0 | 0 | 0 | 0 | 4 | 4 | 0 | 0 | 8 | 0 | 0 |
| mbc3-tester | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| mealybug-tearoom-tests | 1 | 0 | 34 | 0 | 0 | 0 | 0 | 0 | 35 | 0 | 0 |
| mooneye-test-suite | 179 | 6 | 10 | 0 | 34 | 0 | 144 | 6 | 29 | 0 | 50 |
| mooneye-test-suite-wilbertpol | 82 | 0 | 19 | 0 | 20 | 0 | 42 | 0 | 55 | 0 | 24 |
| rtc3test | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| same-suite | 2 | 0 | 67 | 0 | 9 | 0 | 11 | 0 | 59 | 0 | 8 |
| scribbltests | 3 | 0 | 5 | 0 | 0 | 0 | 2 | 0 | 6 | 0 | 0 |
| strikethrough | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| turtle-tests | 2 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 |

## Historical v0.3 reproducible methodology

- Exact source baseline: clean v0.3 archive SHA-256 `dee47feca2be9e24529819c99641e5b08f4de389aba9cb78b2c0a6720dc74a28`. Fresh instances, default automatic mapper configuration, no BIOS/boot ROM, no battery saves or controller input. No game-specific changes. GB core runs DMG; GBC core uses header-selected native CGB or backwards-compatible mode.
- Core hashes match the commercial sweep:
  - GB: `f35afccbef80f17644647c5f45c1bafdadb1d9a29e6fd6223cea637ce235dabb`
  - GBC: `c82d7ba1020934f01b5c6f0b57e00c1beb05abf0b3fce6d04f564b003f63763b`
- ROM bytes were deduplicated by full SHA-256, not name. All four test archives and the eight standalone diagnostics were inventoried; no ROMs or reference images are bundled. The input archives passed ZIP integrity checks. Gambatte fixtures naming DMG08 or providing a DMG08 PNG were also attempted on GB despite a 0xC0 cartridge header; diagnostic applicability is distinct from commercial eligibility.
- The test archive `game-boy-test-roms-v7.0.zip` includes suite-specific `game-boy-test-roms-howto.md` documents. Protocols used here: GBMicrotest FF82 (1/FF, 4 frames or 35 for the long case); Gambatte 15 LCD frames with documented model-specific hexadecimal tile patterns; Blargg serial output at suite-specific budgets; Mooneye, AGE and SameSuite Fibonacci CPU registers. Mooneye explicit six-register 0x42 indicates failure. Mooneye/Wilbertpol runs were initially bounded at 500 frames, SameSuite/AGE 200 frames, Mealybug 120 frames; other visual/manual tests typically 120–240 frames. Blargg aggregate CPU/sound runs up to 3,600/2,500 frames, singles up to 2,400 frames. Some tests require longer budgets.
- Later batches stop early only on documented stable terminal register/serial signals; the actual frame count and early-stop flag are recorded. No missing signature is automatically treated as FAIL.
- Hardware group suffixes in [Mooneye upstream test naming](https://github.com/Gekkio/mooneye-test-suite#test-naming) are explicitly qualified; DMG-C and CGB-C are reference comparators where a revision is named, not a claim that the cores implement selectable silicon revisions. GBMicrotest is qualified against DMG; GBC executions are informational. Other model-specific exclusions are recorded in the CSV. Raw statuses are preserved separately.
- Supplemental checks reran unresolved tests with supplied model-specific PNGs (logical DMG shades, CGB RGB5 or documented Gambatte color transform), plus seven exact-hash GBMicrotest source oracles at frames 4 and 128. The latter reuse source-defined criteria from the existing `grade_cp019_diagnostics.py`, not historical outcomes.
- Remaining visual differences, unrecognized hexadecimal glyphs, audio-only, RTC/manual tests, and nonmatching reference palettes remain UNVERIFIED. The initial run does not establish electrical serial-link accuracy or authenticate real boot-ROM timing. A CGB-C result should not be generalized to every CGB revision.
- All initial execution records, supplemental evidence, inventory/aliases, qualification changes and source hashes are saved in a separate accuracy state archive. No commercial ROM results were changed.

## Inputs

| Archive | SHA-256 |
|---|---|
| game-boy-test-roms-v7.0.zip | `b9a9d7a1075aa35a3d07c07c34974048672d8520dca9e07a50178f5860c3832c` |
| gb-test-roms-master.zip | `cf874113a853e2a752508c94355ca2ee4e78830c128753ce8df60b7a760c00af` |
| MoonEye Tests.zip | `39d077c9a7068d6f7fc1ef37bddd16d89ca68bc379fbf9425644e50567970263` |
| gbc_colorbars_v1.0..zip | `7d8912d597f41ef5832ef52c0e2d9e6638871f96dad0cd3626faccedaf8d0969` |

The standalone diagnostic ROM hashes are included in the complete chart linked below.

## Complete accuracy chart — baseline and current evidence

All 4,630 distinct ROM hashes are listed once, sorted by suite, ROM path and SHA-256. Each page includes both historical core statuses, GBC tracking and the latest GBC execution. Per-ROM verification methods and checkpoint history are in the CSV. Use the [complete results CSV](ACCURACY_RESULTS.csv) to search or filter every result and its evidence.

| Page | Rows | First test suite | Last test suite |
|---|---:|---|---|
| [Part 01](accuracy/PART_01.md) | 1–500 | age-test-roms | gambatte |
| [Part 02](accuracy/PART_02.md) | 501–1,000 | gambatte | gambatte |
| [Part 03](accuracy/PART_03.md) | 1,001–1,500 | gambatte | gambatte |
| [Part 04](accuracy/PART_04.md) | 1,501–2,000 | gambatte | gambatte |
| [Part 05](accuracy/PART_05.md) | 2,001–2,500 | gambatte | gambatte |
| [Part 06](accuracy/PART_06.md) | 2,501–3,000 | gambatte | gambatte |
| [Part 07](accuracy/PART_07.md) | 3,001–3,500 | gambatte | gambatte |
| [Part 08](accuracy/PART_08.md) | 3,501–4,000 | gambatte | gbmicrotest |
| [Part 09](accuracy/PART_09.md) | 4,001–4,500 | gbmicrotest | mooneye-test-suite-wilbertpol |
| [Part 10](accuracy/PART_10.md) | 4,501–4,630 | mooneye-test-suite-wilbertpol | turtle-tests |
