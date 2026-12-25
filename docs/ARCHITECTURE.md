# CipherGB_GBC — Core architecture

[Documentation index](README.md) · [Build and testing](BUILD_AND_TEST.md)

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

`src/frontend/Main.cpp` provides the X11 application and menu handling; `RomArchive` supports Store/Deflate ZIP archives; `DesktopStyle`, `Main` and `LogoData` implement the X11 desktop with optional Cairo system typography, semantic themes and unified Preferences; `NativeChooser` isolates runtime GTK3 in a child process, `Controls` persists remaps, `Gamepad` dynamically loads SDL2 mapped/raw joystick support, and `AudioOutput` drives host PCM. `Capture` writes unscaled PNG/AVI from the existing public framebuffer and PCM APIs. `FrontendOptions` owns viewport, UI and host-speed configuration; `RuntimePaths` centralizes generated data, legacy fallback and collision-free path encoding for battery saves. `CartridgeOptions` validates explicit GBX metadata without modifying ROM files. Per-core channel masks operate only at PCM mixing, not the APU clocks or registers. `ciphergb[_c]_clone` (actual names `ciphergb_clone` / `ciphergbc_clone`) deep-copies mutable machine state and shares immutable cartridge bytes. The frontend owns a bounded deque of these opaque handles; it restores by replacing the active handle, drains stale audio and clears history on reset/load/core switch or relevant settings changes. Clones are same-process, same-library objects, not portable save-state files. Cartridge selection chooses the CGB core for color-only/color-capable cartridges or optionally for original GB ROMs in CGB compatibility mode.

## Testing / source packages

`tests/` contains the native regression suite. The v0.4 build guide records 84 headless or 89 frontend-enabled CTests with Python 3 available. CMake uses a Release build by default in the helper scripts; `CIPHER_BUILD_DMG_TICK_TRACE` is an opt-in diagnostic target and OFF by default. The Code::Blocks workspace uses the same maintained source boundaries. External ROM/BIOS files and local generated outputs are not included in source exports.

This architecture documents **implemented code**, not independent proof of cycle-level hardware correctness. For model-specific evidence, see [System audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## Native CGB OBJ fetch alignment (ACC012)

The sprite's unclipped screen coordinate (OAM X minus eight) determines BG/window tile alignment. Off-left sprites meet the pixel output at X=0 but retain their own sub-tile phase; the X=0 OAM exception remains unchanged. The GB build is explicitly unaffected. See [accuracy evidence](ACCURACY.md).

## CGB PPU bus release (ACC011)

CPU access to palette RAM and native-CGB OAM has independent per-scanline release deadlines. The visible STAT HBlank transition, renderer and HDMA activation remain at their previous timing; palette memory unlocks two CPU M-cycles later and native-CGB OAM one M-cycle later (dot intervals scale with CPU speed). Reset, LCD transitions and scanline rollover clear the deadlines. CPU access checks use these deadlines, not STAT mode alone. The DMG-compatibility OAM path retains its old timing pending separate measurement. These are test-supported provisional CGB-C phases, not a completed dot-accurate bus model. See [accuracy evidence](ACCURACY.md).
