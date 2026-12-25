# CipherGB_GBC v0.4 — Release notes

[Documentation index](README.md) · [Project README](../README.md)

HodgkinsStudios · Experimental Linux/X11 x64 prerelease · C++17

## What's new

- Updated desktop interface: six menus, clean system typography, Light/Dark/System appearance, unified seven-page Preferences, optional status bar, and redesigned About and keyboard shortcuts screens.
- Separate Game Boy and Game Boy Color controller tabs with staged remapping, per-profile default reset, unassign, save and discard. Existing keyboard/SDL2 gamepad paths and raw joystick support retained.
- Separate GB/GBC audio profiles are editable in Preferences even when inactive; the active core's channel controls remain available from Settings.
- Recording and screenshots retain native dimensions and PCM. Start/stop and recording-setting interlocks are shared by all UI routes.
- Native GB/GBC BIOS selectors, cartridge/GBX/ZIP detection, compatibility mode and palettes, rewind, speed/fast-forward, battery SRAM and RTC persistence remain intact.
- Existing configuration schemas remain readable; v5 extends v4 with theme and status bar settings. Generated runtime data now defaults to `~/.local/share/HodgkinsStudios/CipherGB_GBC/`: settings, controller profiles, SRAM/RTC, screenshots and videos. Older configuration and save files remain readable without deletion; explicit custom video folders remain supported.
- C++17/X11 backend retained. Cairo is optional at runtime for antialiased system fonts, with fallback renderer. Product version 0.4, public API 5, SONAME 0.

## Verification and limitations

CP001 Release core libraries were byte-identical to the v0.3.1 parent; CP002 corrects shared APU timing and DMG boot handoff, and adds host SDL queue prefill. Blargg sound singles: GB 9/12, GBC 12/12 (21/24 combined, previously 11/24). Historical accuracy and compatibility evidence is preserved with new focused audio results in separate CP002 columns. See [audio verification](AUDIO_VERIFICATION_CP002.md) and [release verification](RELEASE_VERIFICATION_v0.4.md) for the current local test results and known limitations. Persistent disk states, cheats, TAS and physical link/IR remain out of scope. No ROM or BIOS data is included. Publication is gated by the Ubuntu prerelease workflow.

## Linux installation

Extract the Linux x64 package into one folder and run `./CipherGB_GBC` under X11/Xwayland. Keep both model-specific libraries alongside the executable. Verify `./CipherGB_GBC --version` prints `CipherGB_GBC 0.4`. Optional runtime packages: SDL2 for audio/controllers, GTK3 for the graphical chooser, Cairo for system fonts. Back up existing battery saves before upgrading.
