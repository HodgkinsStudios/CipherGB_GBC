# CipherGB_GBC — Architecture (v0.2)

**Target:** C++17, Linux/X11, two standalone shared-library cores with independent C ABIs.

## Model-specific architecture

The source tree builds `libCipherGB_Core.so` for the original monochrome Game Boy and `libCipherGBC_Core.so` for Game Boy Color. Both compile shared implementation **source** (`src/common/CoreState.cpp`, `Cpu.cpp`, `Ppu.cpp`, `Apu.cpp`) into separate libraries, not a shared runtime state or common hardware binary. `src/gb/GB.cpp` and `src/gbc/GBC.cpp` expose distinct `ciphergb_*` and `ciphergbc_*` public C API functions through `src/common/CBridge.inc`. `CIPHER_ENABLE_CGB=1` selects CGB implementation paths at compile time. Objects from one core must only be used through that core's API.

## Core subsystems

- **CPU:** SM83 instruction dispatch, CPU state, HALT/STOP/IME, bus timing and interrupts (`Cpu.cpp`).
- **MMU/cartridges:** ROM header parsing, bank controllers, SRAM, RTC, MMIO, timer and serial/IR digital interfaces (`CoreState.cpp`).
- **Video:** DMG and CGB PPU rendering, FIFO/window/OBJ fetch, STAT, OAM DMA, banked VRAM and CGB HDMA (`Ppu.cpp` and `CoreState.cpp`).
- **Audio:** 4-channel APU and buffered PCM audio (`Apu.cpp`).
- **C ABI:** ROM loading, lifecycle, frames/cycles, registers, framebuffer, PCM, battery state and input/serial debug interfaces (`include/`).

## Frontend

`src/frontend/Main.cpp` provides the X11 application and menu handling; `RomArchive` supports Store/Deflate ZIP archives; `FileDialog` and `Controls` implement native UI and remapping; `Gamepad` optionally uses SDL2; `AudioOutput` drives host audio. Cartridge selection chooses the CGB core for color-only/color-capable cartridges or optionally for original GB ROMs in CGB compatibility mode.

## Testing / source packages

`tests/` contains 68 headless and 70 frontend-enabled registered CTests. CMake uses a Release build by default in the helper scripts; `CIPHER_BUILD_DMG_TICK_TRACE` is an opt-in diagnostic target and OFF by default. The Code::Blocks workspace uses the same maintained source boundaries. External ROM/BIOS files and local generated outputs are not included in source exports.

This architecture documents **implemented code**, not independent proof of cycle-level hardware correctness. For model-specific evidence, see [System audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
