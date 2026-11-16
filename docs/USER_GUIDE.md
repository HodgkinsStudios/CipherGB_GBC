# CipherGB_GBC — User Guide

**Target:** v0.1 experimental preview · **Platform:** Ubuntu/Linux with an X11 graphical session.

## Start and load a ROM

Build with `bash scripts/build-emulator.sh` and run `./built/CipherGB_GBC` from the project root. Select **File → Open GB/GBC ROM...** to choose a `.gb`, `.gbc` or compatible `.zip` containing one GB/GBC cartridge image. Alternatively run `./built/CipherGB_GBC "/absolute/path/to/game.gb"`.

The emulator selects the GBC core for GBC-marked ROMs. For original GB ROMs it uses the GB core unless **Config → Boot GB Rom in GBC** is enabled. Switching that setting while playing requires **File → Reset** to switch the loaded core.

ZIP archives with one supported ROM and Store or Deflate compression are supported; more complex ROM collections are not the target of the current loader. For the most predictable behavior, use a single `.gb` or `.gbc` file.

## Application menus

| Menu | Option | Behavior |
|---|---|---|
| File | Open GB/GBC ROM... | Selects a new cartridge image; the current battery state is saved before the switch |
| File | Reset | Restarts the loaded cartridge; applies changes to the chosen compatible core |
| File | Exit | Saves supported battery data and closes the application |
| Config | Controller... | Remaps keyboard/gamepad inputs; emulation pauses in the mapping dialog |
| Config | Boot GB Rom in GBC | Toggles whether an original GB ROM runs through the GBC core's compatibility mode |
| Config | GBC Palette | Selects a preset for original GB games running in GBC compatibility mode |

There is no application-level save-state menu, integrated cable multiplayer menu or dedicated fullscreen action in this build. Do not infer them from other HodgkinsStudios emulator projects.

## Default controls

| D-pad | A | B | Select | Start |
|---|---|---|---|---|
| Arrow keys | `X` | `Z` | `Backspace` | `Enter` |

Under **Config → Controller...**, click an input mapping and press the corresponding keyboard key or controller button. Use **Save** to persist changes; **Reset** restores default assignments; **Return** closes the dialog. If an SDL2 game controller is connected it is preferred over the keyboard. A missing SDL2 runtime may leave controller support unavailable while keyboard controls continue working.

## Saves and user settings

- Battery-backed SRAM is saved adjacent to the original input path, with `.sav` appended: `mygame.gb.sav`.
- Cartridge RTC timekeeping may write an additional `mygame.gb.rtc` sidecar.
- For zipped ROMs the suffix is appended to the `.zip` filename rather than an extracted cartridge filename.
- User options and controls are written to `${XDG_CONFIG_HOME:-~/.config}/CipherGB_GBC/options.cfg` and `controls.cfg`.

**Caution:** ROM locations need write permission for battery saves. Make backup copies before moving a ROM, changing cores or trying newer experimental builds. Not all cartridges have battery-backed storage.

## Optional custom boot ROMs

If you legally possess compatible boot ROM files, supply file paths through environment variables:

```bash
CIPHERGB_DMG_BOOT_ROM=/path/to/dmg_boot.bin ./built/CipherGB_GBC /path/to/game.gb
CIPHERGBC_BOOT_ROM=/path/to/cgb_boot.bin ./built/CipherGB_GBC /path/to/game.gbc
```

These inputs are optional. The program rejects unexpected boot-ROM sizes; boot behavior can vary by hardware revision and is not a substitute for verified real-hardware timing. No boot ROMs are distributed with CipherGB_GBC.

## Troubleshooting

**“Cannot open X11 display.”** Launch within a Linux X11 graphical session or configure Xwayland appropriately; headless/SSH-only terminals cannot show the desktop UI.

**ROM rejected.** Check the file extension and cartridge header, avoid multiple-ROM ZIPs, and note that not every exotic mapper/peripheral is supported.

**Controller not detected.** Install the SDL2 runtime, reconnect the controller, then reopen the controller dialog. Keyboard input remains available.

**Saves not persisted.** Confirm the cartridge has battery memory and verify write permission for the ROM's directory; look for `.sav` / `.rtc` next to the selected ROM path.

For compilation and testing, see [Build and testing](BUILD_AND_TEST.md); for known emulation accuracy gaps, see [System audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).
