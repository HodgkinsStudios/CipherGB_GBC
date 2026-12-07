# CipherGB_GBC v0.3.1 — System Completeness & Accuracy Audit

**HodgkinsStudios**  
**Scope:** independently compiled DMG and CGB cores, shared hardware implementation, Linux/X11 frontend and native tests.  
**Status:** Experimental; not a claim of complete hardware accuracy or universal compatibility.

> **Executive assessment:** Both cores implement the major Game Boy hardware subsystems. v0.3 introduced improved cartridge decoding and explicit cartridge metadata support, and substantially refined the DMG DMA and memory-bus model. Remaining timing differences, peripherals and uncommon cartridge configurations require further validation.

## 1. Evidence hierarchy

- **Implemented:** behavior exists in the current source.
- **Native tested:** controlled implementation regressions exercise the behavior.
- **Externally tested:** a model-specific ROM and a validated reference oracle exercise the behavior.
- **Unverified:** no sufficiently independent or model-qualified result exists.

A passing internal test is not a measurement of the percentage of hardware implemented. An unresolved visual difference does not, by itself, establish a hardware failure.

## 2. Native verification

ACC015 frontend refinement verified 87/87 frontend-enabled CTests with GCC 14.2 and CMake on Debian Linux x64. All seven X11 integrations passed. The 83-test headless configuration count is documented separately. These checks establish implementation regression coverage, not full hardware correctness.

| Area | Coverage |
|---|---|
| CPU and interrupt handling | Instruction execution, HALT/STOP, IME and interrupt timing |
| Timer and memory | DIV/TIMA timing, IF/IE reads, bus restrictions, SRAM banking |
| PPU | LCD enable, LY/LYC, STAT, FIFO/window and OBJ timing |
| DMA | OAM DMA source sampling and write contention; CGB VRAM DMA |
| Cartridge controllers | Standard controllers, selected extended controllers, GBX and explicit configuration |
| APU | Channel timing, wave RAM ownership, sweep and PCM paths |
| Frontend | CipherSMS-style desktop, controller/joystick configuration, palette settings, BIOS and cartridge metadata, ZIP loading, fullscreen, capture, speed, pause/mute |

See [Build and testing](BUILD_AND_TEST.md) for reproduction. Native tests use generated data rather than distributing external ROMs.

## External hardware verification (v0.3)

The historical [external accuracy baseline](ACCURACY.md) attempted 7,632 ROM/core combinations: 3,057 PASS, 1,370 FAIL, 2,093 UNVERIFIED, 324 LOAD_BLOCKED and 788 MODEL_MISMATCH. These are model- and oracle-qualified results for 4,630 unique test ROMs. The separate [commercial compatibility sweep](COMPATIBILITY.md) executed 2,363 combinations: 2,079 PASS, 4 FAIL and 280 UNVERIFIED. The remaining failing/inconclusive diagnostics require further investigation; neither count establishes a hardware accuracy percentage.

## Current v0.3.1 evidence

The ACC015 tracking inventory has 318 confirmed GBC FAIL → PASS transitions, with 938 original failures outstanding (including ten inconclusive). The qualified and supplemental sweeps and their limitations are in [Accuracy](ACCURACY.md); all 2,363 historical commercial loader return codes were reproduced in ACC015, but startup verdicts remain historical. All 1,207 historical GB PASS/FAIL entries also matched ACC014 in the recorded-budget paired comparison; GB hardware-oracle verdicts are unchanged.

## 3. Subsystem assessment

| Subsystem | DMG | CGB | Remaining limitations |
|---|---|---|---|
| SM83 CPU | Implemented | Implemented | Exact timing at some HALT, STOP and IRQ boundaries |
| MMU and interrupts | Implemented | Implemented | Bus contention and model-specific timing refinements remain |
| PPU / LCD | DMG FIFO, window, OBJ, STAT | CGB attributes, palettes, VRAM banks, separate palette/OAM release phases, OBJ alignment | Further physical validation of pixel, HBlank, STAT and scroll edges |
| OAM DMA | Source sampling, CPU bus contention, internal IE and unusable OAM behavior | Model-specific bus ownership, extra OAM aliases, bank latches and source-bus contention | Remaining DMG high-page POP and other transfer/IRQ/HALT timing cases |
| VRAM DMA | Not applicable | GDMA setup, full destination counter and HBlank DMA | Edge conditions and bus-phase verification |
| Timer / serial | Timer and digital serial interfaces | Timer, divider-aligned serial, speed switch | Real link peer and physical timing not fully validated |
| Audio | Four channels and PCM | Four channels, active CH3 RAM and NR52 reset, PCM | Analog fidelity and edge timing require further verification |
| Persistence | Battery SRAM, supported RTC | Battery SRAM, supported RTC, MBC7 EEPROM model | Exotic cartridge persistence and hardware-specific timing |
| Infrared / external devices | Supported mapper digital signals | Digital IR and mapper signals | No complete physical IR, printer or cable integration |

## 4. Cartridge hardware

| Cartridge hardware | DMG | CGB |
|---|---|---|
| ROM-only / ROM+RAM | Supported | Supported |
| MBC1 / MBC1M | Supported | Supported |
| MBC2 | Supported | Supported |
| MBC3 and RTC | Supported | Supported |
| MBC5 | Supported | Supported |
| Wisdom Tree, HuC1 | Selected hardware supported | Selected hardware supported |
| HuC3 | Digital mailbox and RTC model | Digital mailbox and RTC model |
| Sachen MMC1, NT old type 1 | Selected detection and banking implemented | Selected detection and banking implemented |
| MBC7 | Not implemented | Digital EEPROM/tilt model; analog write timing and host sensor integration incomplete |
| GBX 1.0 | Supported subset | Supported subset |

Unlisted or unsupported hardware should not be assumed to work. Hardware configurations with ambiguous headers require independently established metadata; the project does not claim universal mapper detection. See [GBX](GBX.md).

## 5. Application completeness

The Linux/X11 frontend supports cartridge selection, reset, keyboard and optional gamepad remapping, audio output, battery saves, and DMG compatibility palettes on the CGB core. The CipherSMS-style frontend adds centered scaling, fullscreen modes, native capture, per-core input/audio profiles and bounded in-memory rewind. Persistent save-state/TAS, live cheats, Windows frontend and fully integrated multiplayer peripherals are not implemented.

## 6. Accuracy priorities

Continue investigating DMA high-page reads, stack and interrupt boundaries, PPU/STAT timing, less-validated CGB rendering behavior and unsupported or ambiguous cartridge hardware. Prefer reproducible hardware-oriented tests and avoid game-specific bypasses. Full cycle-level correctness and universal commercial playability remain unproven.
