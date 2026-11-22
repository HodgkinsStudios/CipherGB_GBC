CipherGB_GBC v0.2.1 — Windows + Linux (experimental prerelease)
HodgkinsStudios — 22 November 2026

This release adds a native Windows x64 frontend while preserving the existing
Linux/X11 frontend and the separate Game Boy (DMG) and Game Boy Color (CGB)
hardware core implementations. It is not a hardware-accuracy milestone.

Downloads
---------
Windows: CipherGB_GBC-v0.2.1-Windows-x64.zip
Linux:   CipherGB_GBC-v0.2.1-Linux-x64.zip

Windows x64
-----------
Extract the ZIP into one folder and run CipherGB_GBC.exe. Keep the two
libCipher*_Core.dll files and all bundled runtime DLLs next to the EXE.
No external game ROMs or boot ROMs are bundled.
Open a .gb, .gbc, or single-ROM .zip using File > Open GB/GBC ROM.
You can also pass a ROM filename on the command line.

Windows uses Win32 menus and a native file picker, GDI nearest-neighbor video,
WinMM 32,768-Hz mono audio, and XInput controller support with automatic
keyboard fallback. Controller remapping is available in Config > Controller.
Config > Boot GB ROM in GBC selects the CGB compatibility core for GB ROMs
(after Reset), with selectable GBC compatibility palettes.

User preferences live in %APPDATA%\CipherGB_GBC\; the Windows settings use
Windows virtual-key codes rather than Linux X11 key symbols, and therefore
are intentionally stored in a separate user-profile configuration directory.
ROM battery saves continue to use adjacent .sav and .rtc sidecars.

Linux x64
---------
Extract the ZIP and launch ./CipherGB_GBC. The executable requires X11 and
the system zlib and libX11 runtime libraries; the bundled two .so files must
remain beside it. The SDL2 runtime is optional for audio/gamepad and GTK3 is
used when available for the file picker. Existing Linux preference and
battery paths are unchanged.

Both platforms
--------------
Both core libraries use the exact same C++17 hardware sources as v0.2;
cartridge ROM loading, deflated ZIP loading, battery SRAM and MBC3 RTC
persistence, CGB DMG-compatibility palettes and keyboard/gamepad modes remain.

Release automation
------------------
The GitHub Actions workflow builds and executes native regression tests on
both supported hosts before uploading both platform ZIPs. The prerelease
is published only if both platform jobs complete successfully. Automated
compilation and headless CTests are not the same as manual gameplay/audio
verification on every Windows or Linux configuration.

Known limitations
-----------------
The pre-existing DMG timing regressions and CGB image/timing uncertainty
documented in docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md remain.
Win32 controller support uses XInput-compatible devices; other DirectInput
devices may require a compatible mapping layer. Gamepads are currently
selected from XInput user index 0. Video currently fills the game content
area rather than enforcing an aspect-ratio-preserving letterbox.
User-provided ROMs and firmware are required; no commercial content is shipped.

This unofficial emulator is not affiliated with or endorsed by Nintendo.
All rights and notices from v0.2 remain in force; see the legal/attribution
documentation. This source release does not grant a blanket open-source
license.
