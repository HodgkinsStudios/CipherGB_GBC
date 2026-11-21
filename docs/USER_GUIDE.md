# CipherGB_GBC — User Guide (v0.2)

**Platform:** Linux with an X11 session. **Status:** experimental source preview.

## Launch and load

Build with `bash scripts/build-emulator.sh`, then run `./built/CipherGB_GBC` or launch with a ROM filename. **File → Open GB/GBC ROM...** accepts `.gb`, `.gbc` or a compatible single-ROM ZIP (Store/Deflate). **File → Reset** restarts the cartridge; **File → Exit** saves supported battery data and closes the application.

CGB-only cartridges use the color core. Original GB cartridges use the DMG core unless **Config → Boot GB Rom in GBC** is enabled; use Reset to switch the loaded core. When compatibility mode is enabled, **Config → GBC Palette** exposes optional color presets.

## Controls

| D-pad | A | B | Select | Start |
|---|---|---|---|---|
| Arrow keys | X | Z | Backspace | Enter |

**Config → Controller...** opens the remapping dialog and pauses emulation. The Save, Reset and Return actions update or dismiss bindings. When SDL2 is available, an attached gamepad is preferred; unplugging it re-enables keyboard input.

## Saves and preferences

Battery SRAM is saved beside the cartridge path with `.sav` appended (including ZIP paths); supported RTC cartridges also use a `.rtc` sidecar. The ROM directory must be writable. Settings live in `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/`. Back up save files before moving games or trying a new build.

## Optional boot ROMs

The emulator supports user-provided boot ROMs through `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. No system firmware is included. The default post-boot state is a compatibility convenience, not a guarantee of exact physical power-on timing.

## Troubleshooting

- No window: start in an X11 session (or use Xwayland); SSH-only terminals need an X server.
- ROM rejected: check that the file is a valid supported cartridge or a single-ROM ZIP.
- No controller: install an SDL2 runtime and reconnect; keyboard remains available.
- Saves missing: verify cartridge battery support and write access to the ROM directory.

The application does not advertise save states, fullscreen toggles or integrated physical multiplayer peripherals. See [Build and testing](BUILD_AND_TEST.md) and [System audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
