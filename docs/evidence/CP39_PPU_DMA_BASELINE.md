# extra PPU and OAM DMA acceptance baseline
Created by Jacob Hodgkins

Input: `game-boy-test-roms-v7.0.zip` (not redistributed).
Forced DMG post-boot, 500 frames per ROM. PASS means the expected register signature; other results are inconclusive until individually diagnosed.

**PASS signatures: 15/15**

| ROM | Result |
|---|---|
| `mooneye-test-suite/acceptance/oam_dma/sources-GS.gb` | PASS |
| `mooneye-test-suite/acceptance/oam_dma/reg_read.gb` | PASS |
| `mooneye-test-suite/acceptance/oam_dma/basic.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_1_2_timing-GS.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_2_mode0_timing_sprites.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_2_0_timing.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/stat_irq_blocking.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_2_oam_ok_timing.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/vblank_stat_intr-GS.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_2_mode3_timing.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/intr_2_mode0_timing.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/hblank_ly_scx_timing-GS.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/lcdon_timing-GS.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/stat_lyc_onoff.gb` | PASS |
| `mooneye-test-suite/acceptance/ppu/lcdon_write_timing-GS.gb` | PASS |
