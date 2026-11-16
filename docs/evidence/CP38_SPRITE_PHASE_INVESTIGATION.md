# CP38 — DMG sprite/STAT HBlank timing trace

## Source and test criterion

Original older Wilbertpol Mooneye source: https://github.com/wilbertpol/mooneye-gb/blob/master/tests/acceptance/gpu/intr_2_mode0_timing_sprites_nops.s

The ROM enables mode-2 STAT interrupts, then executes two carefully calibrated NOP sequences (`testcase_round_a` and `_b`) per sprite arrangement. On returning from each sequence, it counts STAT polls until mode 0. For the first case (one sprite with OAM X=0), part A expects first poll to be in mode 0, and part B expects the second poll to be the first in mode 0. The original source lists DMG among the passing hardware models.

## Exact observed initial failure on CP37

- Failure rendered on screen: `TEST B #00 FAILED` for the first sprite case, including SCX variants 1 through 4.
- CPU enters part B polling code around PC `0x0EAA`, with a trace beginning at emulator T-cycle **636,876**.
- First mode-0 result is observed after the `LDH A,(STAT)` read at approximately T-cycle **636,900**. The CPU then reports B=1, where the ROM expects B=2.
- The emulator changes STAT to mode 0 around T-cycle **636,897**, PPU dot **262**, LY=68, after 160 visible pixels have been emitted. The mode-0 edge precedes the first poll by approximately three T-cycles. The timing target is a *polling boundary*; this trace alone does not prove a universal three-dot hardware delay.

## Rejected trial

An experimental extra three-dot tail after a sprite fetch was tried and not kept. It broke the existing CP25 OBJ tile timing and CP36 BG/OBJ arbitration regressions and failed the five older ROMs; therefore all edited hardware files were restored from CP37 and rebuilt byte-identically.

## Recommended next hardware investigation

1. Trace the original DMG fetcher's tile-push retry and sprite arbitration, including whether a sprite fetch waits for a background fetch stage to finish.
2. Trace STAT's mode value separately from CPU sampling of FF41 and CPU interrupt-service phase; compare the A/B poll split at OAM X=0 for SCX=0–4.
3. Preserve older `intr_2_mode0_timing_sprites_nops` as a DMG-relevant target **and** the newer suite's `intr_2_mode0_timing_sprites` as a hard regression, along with the 15/15 selected group and all internal tests.
4. Avoid fixed timing offsets keyed to case positions/SCX or a single high-level mode-3 tail: previous generalizations caused unrelated regressions.

No third-party test or game ROMs are distributed with this checkpoint.
