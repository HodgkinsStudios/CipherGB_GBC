# CipherGB_GBC — System Completeness & Hardware Accuracy Audit

**HodgkinsStudios · v0.1 release-preparation candidate · CP39 verified baseline, CP40 repository packaging · 15 November 2026**  
**Scope:** Original Nintendo Game Boy (DMG) and Game Boy Color (CGB) standalone cores, shared Ubuntu/X11 frontend, build system, and reproducible test evidence.  
**Assessment:** Source inspection and fresh local compilation/test runs; this is an engineering audit, **not** a certification of silicon-level accuracy or complete game compatibility.

## Executive assessment

**Release-preparation outcome: source and integration tests are healthy, but neither GB nor GBC is hardware-accuracy complete.** The emulator is suitable for an explicitly labelled experimental **v0.1** release if its limitations and test boundaries remain visible. The original-GB DMG core has materially stronger independent PPU/DMA regression evidence than the CGB core. The CGB implements a broad range of color-specific functionality, but most CGB visual/silicon behavior remains unverified against a reference oracle. No unsupported overall “% accurate” score is assigned.

CP39 **does not modify CPU, PPU, APU, memory, frontend, or tests**: all `src/`, `include/`, and `tests/` files are byte-identical to verified CP38. Changes are cleanup, report consolidation, build entry points, and a build-system default. This preserves the regression baseline and avoids conflating maintenance with hardware fixes.

## 1. Verification evidence — freshly measured at CP39 preparation

| Scope | Outcome | What it proves — and what it does not |
|---|---:|---|
| Release CMake C++17 build | PASS | Both separately linked `.so` cores, X11 frontend, test targets compile |
| CTest internal regression suite | **53 / 53 PASS** | Synthetic functional/timing checks pass; not exhaustive real-hardware coverage |
| Blargg CPU individual test ROMs | **11 / 11 PASS** | Explicit serial “Passed” message on selected GB CPU instruction tests |
| Other selected Mooneye acceptance ROMs | **51 / 60 PASS signatures** | The remaining 9 do not pass the selected model profile; model applicability matters |
| Selected Mooneye PPU / OAM DMA ROMs | **15 / 15 PASS signatures** | Correct expected register signatures for the selected ROMs, at 500 frames |
| X11 frontend integration | **5 / 5 PASS** | Window/menu/controls/pixel/core-switch smoke scenarios under virtual X11 display |
| GB and GBC ZIP-ROM launch/save | **2 / 2 PASS** | Synthetic ZIP cartridges load using correct core; 8 KiB battery file written |
| Supplied standalone CGB diagnostics | **8 / 8 executed; verdict INCONCLUSIVE** | 240-frame headless execution with zero invalid opcodes; no reference framebuffer verdict |
| Older Wilbertpol ROMs (CP38 investigation) | **25 PASS, 25 visual FAIL, 11 CGB-only excluded** | Historic result retained; 5 visual FAILs explicitly apply to original DMG according to source metadata |

**Test provenance.** For fresh GB external tests, the user-supplied `game-boy-test-roms-v7.0.zip` is an external test input and is not shipped. Mooneye PASS means the completed Fibonacci-register signature (`B,C,D,E,H,L = 3,5,8,13,21,34`); a missing signature by the frame budget is not automatically a definitive hardware FAIL. Blargg PASS requires a serial “Passed” line. The headless runner's serial-text path does not validate an actual cable. Full ROM-by-ROM fresh results are in `docs/evidence/CP39_ROM_BASELINE.md` and `CP39_PPU_DMA_BASELINE.md`. CGB diagnostic observations are in `CP39_CGB_DIAGNOSTICS.json`. The older-fork classifications are in `CP38_WILBERTPOL_RESULTS.csv` and `CP38_WILBERTPOL_CAPTURE_RESULTS.csv`.

## 2. Architecture and system coverage

Key: **Implemented** = substantive code exists; **Tested** = scoped local evidence exists; **Partial** = known missing or approximated behavior; **Not verified** = insufficient external evidence. Labels deliberately avoid blanket accuracy percentages.

| Subsystem | Original Game Boy (DMG) | Game Boy Color (CGB) | Evidence and remaining boundaries |
|---|---|---|---|
| CPU instruction set, control flow, interrupts | Implemented; tested; edge cases partial | Implemented; tested; edge cases partial | CPU opcode regressions, EI/DI/HALT/STOP, interrupt priority and timing; complete per-T bus/interrupt behavior not certified |
| Timers, DIV/TIMA/TMA/TAC | Implemented; tested | Implemented; tested; CGB clock interactions partial | Falling-edge timer and reload tests; boot-revision behavior and all speed-transition phases not verified |
| LCD tile BG, window, sprites, palettes | Implemented; strong selected PPU tests; partial | Implemented color BG/window/OBJ FIFOs and palette RAM; partial | DMG selected PPU/OAM 15/15; DMG sprite/STAT phase failures still exist; CGB image reference comparison largely absent |
| LCD modes, STAT, LY/LYC | Implemented; partial | Implemented; partial | DMG mode-2 OAM bus/STAT boundaries and startup corrected in recent checkpoints; LY153, window/OBJ contention and all silicon revisions not fully verified |
| OAM DMA & CPU bus contention | Implemented; selected tests | Implemented; CGB bus model partial | DMG 15-ROM subset and targeted internal regressions; entire T-cycle bus-domain and register behavior not certified |
| CGB GDMA / HBlank HDMA | Not applicable | Implemented; partial | Block scheduling, HBlank triggering and cancellation covered by synthetic tests; exact CPU halt/bus ownership and display interactions unresolved |
| Memory/banks/boot registers | Implemented; model-specific gaps | Implemented WRAM bank, VRAM bank, KEY0/KEY1, compatibility mode; gaps | Real/optional BIOS input supported; synthetic post-boot state may differ by model, region and revision |
| Cartridge MBC & SRAM | ROM-only, MBC1/1M, MBC2, MBC3/RTC, MBC5 implemented | Same families | Header size checks and bank addressing present; unsupported cartridge types explicitly rejected; uncommon peripherals/mappers missing |
| Battery save and RTC wall-clock | Implemented; scoped tests | Implemented; scoped tests | SRAM and RTC sidecar support; longer save/restore, corruption recovery and full real-time fidelity not verified |
| APU 4 channels, mixer, audio buffering | Implemented; partial | Implemented; partial | Pulse/wave/noise, length, envelope, sweep and PCM output; precise analog DAC/output and wave/envelope glitches unverified |
| Serial and link port | Bit/clock implementation, independent pin APIs; partial | Link signals, fast-clock options; partial | Targeted internal timing/serial tests; *no integrated two-console link cable scheduler, printer or cable-electrical validation* |
| Infrared | Not applicable | Register, LED and receiver hooks; partial | No real IR physical coupling, device pairing or transport |
| Joypad/input | Implemented; tested | Implemented; tested | Keyboard, gamepad detection, mapping and JOYP edge handling; peripheral-specific limitations |
| Frontend, ZIP loading, display, settings | Implemented; tested | Implemented; tested | X11 GUI, core switching, ROM/ZIP input, framebuffer/audio, persisted settings and battery saves; only Ubuntu/X11 is directly built and tested here |

**Implementation path evidence:** `src/common/Cpu.cpp`, `CoreState.cpp`, `Ppu.cpp`, `Apu.cpp`, `src/gb/GB.cpp`, `src/gbc/GBC.cpp`, `src/frontend/`, `include/cipher_core_api.h` and `include/cipher_gbc_core_api.h`. These source files are reviewed, not merely inferred from old status tables.

## 3. Original Game Boy — prioritized accuracy findings

**DMG-01: Sprite/HBlank/STAT polling phase — confirmed remaining issue.** The CP38 older Wilbertpol source suite rendered `TEST B #00 FAILED` for `gpu/intr_2_mode0_timing_sprites_nops.gb` and four SCX=1–4 variants. The original test headers identify original DMG as an expected-pass model. The trace indicates that the emulator exposes STAT mode 0 before the ROM's first poll when it should become visible on the second poll. A speculative fixed three-dot delay was **rejected and rolled back** after breaking two regressions. This demands a BG-fetch/OBJ-fetch arbitration and CPU FF41 sampling trace, **not** a per-ROM workaround. The newer `intr_2_mode0_timing_sprites` ROM still passes; both conditions must hold in the eventual fix.

**DMG-02: PPU transfer is not globally dot-perfect.** Source has detailed FIFOs, OAM search, fetch stalls and window triggers, but `mode3_length()` explicitly documents its approximation. Passing selected 15 PPU/OAM ROMs does not certify every SCX/WX, OAM X=0, fetch overlap, last-pixel, LCD power-on or STAT edge.

**DMG-03: CPU/DMA timing still needs independent silicon references.** Recent clock, bus-domain and serial tests verify valuable cases, but they do not cover all M-cycle/T-cycle interrupt, DMA, HALT/STOP and memory sampling combinations. The nine nonpassing model-specific Mooneye acceptance ROMs should be reviewed against their target hardware rather than counted as generic failures of DMG ABC.

**DMG-04: Audio fidelity incomplete.** The four logical channels and mixing are present, but analog output, trigger/sweep/envelope corner cases, wave RAM timing and audible comparison require targeted sound tests and hardware/oracle recordings.

## 4. Game Boy Color — prioritized accuracy findings

**CGB-01: Hardware diagnostics executed but no reference PASS verdict.** The eight supplied CGB `.gbc` ROMs ran 240 frames without invalid opcodes. Several outputs were uniform and two were nonuniform. Without known-good color framebuffer or ROM-defined pass criteria, **none** is scored as accurate; boot lock, MBC out-of-bounds behavior, HDMA and priorities remain unproven by these runs.

**CGB-02: Color PPU/STAT and VRAM DMA phase precision.** CGB-specific FIFO, tile attributes, sprite priority and palettes exist, as do GDMA/HDMA paths. CGB LY153/STAT, HDMA CPU blocking and OAM/VRAM ownership require dedicated CGB-targeted timing and image comparisons. The DMG 15/15 results **must not be transferred to CGB**.

**CGB-03: Boot and compatibility palette models.** Explicit boot-ROM loading and CGB/DMG-compatibility pathways are implemented. When bypassing the CGB boot ROM, preset palettes are deterministic approximations rather than proof of factory BIOS output; manual compatibility palettes are user-facing presentation options, not CGB hardware-verification evidence.

**CGB-04: Peripheral and audio realism.** Serial, infrared and rumble APIs are present; the frontend does not emulate a complete peer cable, IR transport or all peripheral hardware. CGB APU and fast-clock quirks need independent test and listening/recording comparison.

## 5. Release classification and roadmap

**v0.1 recommendation: qualified preview/experimental emulator.** Source compiles, both cores are distinct, the main GUI paths and regression checks pass. Document limitations in the future GitHub README; do **not** market either core as cycle-perfect, 100% accurate or universally compatible.

Priority 1: fix the five DMG-applicable sprite/STAT older-fork failures **without regressing** newer PPU/OAM tests. Priority 2: create a genuine CGB model-specific ROM/image/audio verification matrix with explicit oracles for the supplied eight diagnostics and speed/HDMA/STAT modes. Priority 3: improve APU wave/envelope/output fidelity and link/IR/peripheral support. Priority 4: long-duration actual-play traces, save/RTC reopen checks, and consistent Linux pacing/audio metrics. Priority 5: verify supported build configurations and prepare licensing/attribution/README/release assets *only when requested*.

## 6. Independent reference documents and methodology

- [Pan Docs — Game Boy technical reference](https://gbdev.io/pandocs/) — register/function baseline and hardware model terminology.
- [Mooneye Test Suite](https://github.com/Gekkio/mooneye-test-suite) — hardware-targeted acceptance tests; individual ROMs may be revision-specific.
- [Wilbertpol older Mooneye tests](https://github.com/wilbertpol/mooneye-gb) — original source/verified hardware headers for sprite-timing failure qualification.
- Build, toolchain and reproduction: [`BUILD_AND_TEST.md`](BUILD_AND_TEST.md). Evidence is preserved with the source archive but **no** proprietary game ROMs, boot ROMs, third-party test ROM binaries or framebuffer screenshots are redistributed.

## 7. CP40 GitHub preparation addendum

CP40 introduces the logo-backed public README, user guide, release notes, changelog, contribution instructions, GitHub Linux CI configuration, and a legal/publication review. These are release-documentation and packaging changes only; the CPU, PPU, APU, memory and X11 frontend implementation must remain byte-identical to CP39. A separate fresh local CI-equivalent test run is summarized in [`RELEASE_READINESS.md`](RELEASE_READINESS.md). The GitHub Actions workflow itself remains **unverified on the actual GitHub runner** until publication.

This CP40 addendum does not change the historical CP39 test-ROM results or claim new compatibility. No proprietary ROMs, boot images, third-party test ROM binaries or game screenshots are redistributed.

*This is a bounded, evidence-backed status report; missing independent hardware evidence remains explicitly unverified.*
