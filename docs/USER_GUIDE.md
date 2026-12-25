# CipherGB_GBC — User guide

[Documentation index](README.md) · [Build and testing](BUILD_AND_TEST.md)

**Platform:** Linux/X11 (including compatible Xwayland sessions). The v0.4 desktop uses native X11 and optional GTK3/SDL2 runtimes.

## Launch and load

Build with `bash scripts/build-emulator.sh` and run `./built/CipherGB_GBC`, or pass a ROM path on launch. **File → Open ROM** accepts `.gb`, `.gbc`, `.gbx` and supported single-ROM ZIPs (Store/Deflate). **Emulation → Reset** resets the active cartridge, and **File → Quit** saves supported battery data and closes the emulator. The native chooser runs in a separate helper process; command-line loading works without GTK3.

## Menus

| Menu | Controls |
|---|---|
| File | Open ROM, import GB BIOS, import GBC BIOS, quit |
| Emulation | Pause/resume, reset, speed (100/50/25%) |
| View | Windowed, fullscreen, stretched fullscreen, status bar, screenshot |
| Settings | Preferences, controller configuration, mute, active-core APU channels |
| Tools | Video recording submenu: start/stop, indicator/timer, choose/default output folder |
| Help | Keyboard shortcuts, About |

### Preferences

Open **Settings → Preferences**. Changes apply and save immediately. Controller edits are staged separately until Save.

| Page | Controls |
|---|---|
| General | System, Light, Dark appearance; status bar visibility |
| Video | Windowed, fullscreen, stretched fullscreen; native aspect explanation |
| Audio | Host mute, independent GB/GBC channel masks (including inactive profile) |
| Input | Automatic/gamepad or keyboard only, device status and controller configuration |
| Emulation | Speed, Boot GB ROM in GBC, twelve GBC compatibility palettes |
| Recording | Start/stop, indicator, timer, output folder |
| Advanced | GB/GBC BIOS paths/import, settings and battery storage information |

System theme is sampled at launch from desktop environment overrides or supported GNOME color-scheme settings. Explicit Light/Dark overrides it. Optional Cairo uses system sans-serif fonts; the original bitmap renderer remains a fallback if Cairo is unavailable. Settings v1–v4 remain readable, with v5 written on save. Legacy configuration is read when the central file is absent; the next explicit save writes to the new data directory. Existing capture files are not moved.

The status bar shows the cartridge title, active core, speed, and mute/pause status. Opening a menu, settings panel, native chooser or switching away from the emulator pauses emulation and clears held inputs. Return to the game to resume, unless manually paused.

## GB and GBC selection

CGB-only and color-capable cartridges use the GBC core automatically. Original GB cartridges use the separate GB core by default. Toggle **Settings → Preferences → Emulation → Boot GB ROM in GBC** and **Emulation → Reset** to run the loaded original GB ROM on the GBC core. Switching the option alone does not immediately change the active core. Disable it and reset to return to the original GB core. Twelve GBC compatibility palette presets are selectable when compatibility mode is enabled; changes apply live to a monochrome cartridge on the GBC core. They do not recolor native color games.

Cartridge metadata is detected automatically from the ROM or a supported GBX footer. Explicit command-line overrides remain available for independently established cartridge hardware; there is no metadata override menu. See [GBX support](GBX.md).

## Controls and display

| D-pad | A | B | Select | Start |
|---|---|---|---|---|
| Arrow keys | X | Z | Backspace | Enter |

Use **Settings → Controller configuration** to select a keyboard or gamepad cell in the Game Boy or Game Boy Color tab and press the desired control. Reset defaults stages defaults for the selected profile; Unassign clears the selected cell; Save commits; Return discards unsaved edits. Escape cancels binding capture. SDL2 gamepads are preferred by default; mapped game controllers and raw joysticks (buttons, axes, hats) are supported. The active controller is selected automatically. Keyboard-only disables automatic pad selection. When the active pad disconnects, keyboard input resumes until a pad reconnects. Physical devices may require individual remapping.

The default windowed viewport is centered, aspect-preserving and integer-scaled (fractional downscaling only when necessary). View provides both fullscreen modes; windowed mode always preserves aspect ratio. In fullscreen, move the mouse to the top edge to reveal menus.

| Shortcut | Action |
|---|---|
| Ctrl+O | Open ROM |
| Alt / F6 | Open menu; arrows/Tab and Enter navigate/select when a menu or panel is open |
| Escape | Close menu/panel or cycle windowed → fullscreen → stretched → windowed |
| F11 | Toggle fullscreen/windowed |
| F5 | Reset |
| F8 | Pause/resume |
| F9 / F10 | Start/stop recording |
| F12 | PNG screenshot |
| Hold Tab | 150% fast-forward; release to restore selected speed |
| Hold grave/backtick | Rewind to earlier emulated states; release to resume |

Escape and Ctrl+O are reserved. Function-key shortcuts yield to assigned gameplay bindings. Fast-forward and rewind have their own configurable keyboard/gamepad cells in each profile; transport gamepad bindings are initially unassigned. Recording uses native emulation speed and raw framebuffer/audio, independent of host mute, viewport scale or overlays. Channel enables affect the mixed PCM, including recording. Rewind and fast-forward are unavailable during recording. Slow/fast host audio uses simple sample repetition/decimation, not pitch-preserving time stretch.

## Capture, saves and preferences

Screenshots are 160×144 PNG files. AVI recordings use uncompressed 160×144 video at the native frame rate (~59.7275 fps), with 32,768 Hz mono PCM. Recordings stop on ROM load/reset/quit and are bounded below the legacy AVI 2 GB limit. The indicator and timer are on-screen only. Default capture directories: `${XDG_DATA_HOME:-~/.local/share}/HodgkinsStudios/CipherGB_GBC/Screenshots` and `Videos`. A custom video directory can be selected through Tools → Video recording or Preferences → Recording. When idle, Stop Recording is disabled. During recording, Start recording, Recording indicator, Recording timer, Choose output folder and Use default folder are disabled; the existing selections are used. Stop Recording becomes enabled; after completion the controls return to idle. Screenshots remain available. Recording files can become large.

Rewind stores up to 180 in-memory snapshots at two-frame intervals (about six emulated seconds). It restores CPU, RAM, video, APU and supported cartridge state, including battery RAM; resuming continues from the restored point. History is cleared by ROM load/reset/core change, palette or channel-mask changes and recording start. Audio is silent while rewinding. No disk save states are created.

All generated runtime data defaults to `~/.local/share/HodgkinsStudios/CipherGB_GBC/` (or an absolute `XDG_DATA_HOME` override). `Saves/` holds battery SRAM and MBC3 `.rtc` sidecars, using the normalized absolute cartridge path encoded in bounded directory components to distinguish same-name cartridges and explicit mapper overrides. ZIP saves use the archive identity. HuC3 clock state remains part of supported battery data. If no central save exists, legacy cartridge-adjacent `.sav` and corresponding `.rtc` are read, and the next successful save writes centrally; original files are never deleted or changed. Central files take precedence. Moving a ROM to a different path changes its save identity; copy the central save to the new identity if needed. `Settings/` holds options.cfg, controls.cfg and controls_gbc.cfg; legacy XDG config locations are read if central files are absent. GBC initially inherits GB mappings if no GBC profile exists. Explicit custom video directories and externally selected BIOS files remain supported; BIOS files are not generated or copied. Persistent disk save states are not implemented yet (rewind is memory-only); future disk states should use `SaveStates/` under this root. Back up saves before upgrading.

## Optional boot ROMs

Choose your own boot ROMs via File. GB accepts 256 bytes; GBC accepts 2,048 or 2,304 bytes. Selections are saved and applied to the corresponding core. A change for the active core restarts the cartridge. The clear-BIOS menu was removed. To return to the environment/default selection, close the emulator and replace the corresponding quoted BIOS path with an empty quoted string (`""`) in options.cfg (GB is line 6, GBC line 7 in the v4/v5 format) (back up the file first). The environment fallbacks are `CIPHERGB_DMG_BOOT_ROM` and `CIPHERGBC_BOOT_ROM`. No firmware is distributed. Default post-boot initialization is a compatibility convenience.

## Troubleshooting and limits

- No window: use an X11/Xwayland graphical session.
- File picker unavailable: install GTK3 runtime or use command-line ROM loading.
- No controller/audio: install SDL2 runtime; check device access and remap controls.
- Saves missing: confirm cartridge battery support and write access to the ROM directory.
- Persistent save states, snapshot-based TAS, live cheat overlays and physical link/IR integration are not implemented in this release. Battery saves are not save states.

See [frontend parity](FRONTEND_FEATURE_PARITY.md), [Build and testing](BUILD_AND_TEST.md) and [System audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
