# reproducible ROM baseline
Created by Jacob Hodgkins

Test archive: `game-boy-test-roms-v7.0.zip` (input only; not bundled).
Hardware mode: forced DMG (`gb`). Blargg: 1,600 frames. Mooneye selection: 500 frames.
Blargg PASS requires an explicit serial `Passed` line. Mooneye PASS requires the known final B,C,D,E,H,L signature (3,5,8,13,21,34).
A missing PASS is NOT a confirmed hardware accuracy failure: tests may still be running, be designed for another model, or require longer frames. No sound/display-based pass is inferred.

| Group | Confirmed PASS | Tested |
|---|---:|---:|
| Blargg | 11 | 11 |
| Mooneye | 51 | 60 |

| Suite | ROM | Frames | Result |
|---|---|---:|---|
| Blargg | `blargg/cpu_instrs/individual/01-special.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/02-interrupts.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/03-op sp,hl.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/04-op r,imm.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/05-op rp.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/06-ld r,r.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/07-jr,jp,call,ret,rst.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/08-misc instrs.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/09-op r,r.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/10-bit ops.gb` | 1600 | PASS |
| Blargg | `blargg/cpu_instrs/individual/11-op a,(hl).gb` | 1600 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/add_sp_e_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/bits/mem_oam.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/bits/reg_f.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/bits/unused_hwio-GS.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/boot_div-S.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_div-dmg0.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_div-dmgABCmgb.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/boot_div2-S.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_hwio-S.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_hwio-dmg0.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_hwio-dmgABCmgb.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/boot_regs-dmg0.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_regs-dmgABC.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/boot_regs-mgb.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_regs-sgb.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/boot_regs-sgb2.gb` | 500 | NOT PASSED |
| Mooneye | `mooneye-test-suite/acceptance/call_cc_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/call_cc_timing2.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/call_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/call_timing2.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/di_timing-GS.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/div_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/ei_sequence.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/ei_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/halt_ime0_ei.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/halt_ime0_nointr_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/halt_ime1_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/halt_ime1_timing2-GS.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/if_ie_registers.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/instr/daa.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/interrupts/ie_push.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/intr_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/jp_cc_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/jp_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/ld_hl_sp_e_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/oam_dma_restart.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/oam_dma_start.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/oam_dma_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/pop_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/push_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/rapid_di_ei.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/ret_cc_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/ret_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/reti_intr_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/reti_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/rst_timing.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/serial/boot_sclk_align-dmgABCmgb.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/div_write.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/rapid_toggle.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim00.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim00_div_trigger.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim01.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim01_div_trigger.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim10.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim10_div_trigger.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim11.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tim11_div_trigger.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tima_reload.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tima_write_reloading.gb` | 500 | PASS |
| Mooneye | `mooneye-test-suite/acceptance/timer/tma_write_reloading.gb` | 500 | PASS |

## Limitations
- This limited suite is not a whole-system or compatibility percentage.
- Individual Mooneye ROMs can be designed for specific revision/hardware variants.
- Sound tests, PPU image comparisons and RTC tests are not covered by these summary results.
- The headless runner uses the core serial test-output capture shim; it does not validate serial-link electrical timing.
