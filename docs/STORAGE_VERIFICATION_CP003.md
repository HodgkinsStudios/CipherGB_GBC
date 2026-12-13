# CP003 — Central runtime storage and v0.4 prerelease preparation

December 12, 2026 (EST). CP002 source SHA-256 `008d2ccd677eb54646612e9be87f8ed08f3c841a1dee78adbce847a7d8164a12` verified. The original GitHub ZIP identifies parent `d1c4eeee1a3704ea3df1a662634d0996a7fc1288`. No emulation-core or API changes in CP003; both local Release core libraries match CP002 byte-for-byte.

## Runtime behavior

Default data root: `~/.local/share/HodgkinsStudios/CipherGB_GBC/`. An absolute `XDG_DATA_HOME` overrides the data-home prefix, and an absent HOME falls back to the Linux account home, never the application working directory. Settings and captures use their dedicated subfolders. SRAM/RTC identity is the normalized absolute cartridge path (including ZIP or explicit mapper override suffix), encoded in bounded path components; same filenames in different folders are isolated. Legacy files are read only when the corresponding central file is absent; the next successful save writes centrally and preserves the old files. SRAM and RTC are read from the same storage generation. Writes use temporary files in the destination directory and rename. The existing custom recording directory and external BIOS inputs remain supported. Moving a ROM changes its save identity. Extremely long paths can exceed filesystem limits; write failures are reported, not redirected beside the ROM. Persistent disk save states are not implemented; future states should use `SaveStates/`.

## Local checks

| Check | Result |
|---|---|
| Release CMake build | PASS |
| Native CTest | 89/89 PASS |
| New storage GUI smoke | PASS: default root, legacy SRAM and RTC import, two same-name ROMs, central precedence, legacy originals unchanged |
| ZIP smoke | GB and GBC PASS, central 8192-byte SRAM and no adjacent save |
| X11 integrations | First pass stopped at timing-sensitive timer assertion; complete second run 8/8 PASS |
| Accuracy and compatibility audit | PASS, historical records unchanged; CP002 overlay verified |
| Core hashes | GB `4e1274a8c50e8d0dff03d7b21e15b8c87599a078d9e6bc00838ccfa89d106596`; GBC `f56a3772261cf957acaec7f96b2f82b4d090545d44cbaf35645e994b1ca12660` |
| Package | Local Debian 13 x64 ZIP integrity, executable version 0.4 and dependency check PASS |

The large expanded CP002 CSV could not be transferred as a single GitHub API blob. The unchanged historical index plus 94-row `docs/accuracy/release/cp002_audio_overlay.csv` and `scripts/merge-audio-index.py` reproduce the full expanded CP002 CSV byte-for-byte (SHA-256 `93ef2d0acdead51a9bbf33a93e932d2b473040fda2d2c39c5ef3fdc356148ca4`). No evidence or historical rows were discarded.

The Ubuntu prerelease workflow builds and tests both cores and frontend, runs all GUI and storage probes, packages and checksum-verifies, then publishes a prerelease only if gates pass. It refuses to replace an existing v0.4 tag. Physical controller/audio playback, real chooser, high-DPI and Code::Blocks testing remain manual; no fresh whole-ROM compatibility or hardware sweep was performed for CP003. Local logs are retained in the private checkpoint. See the GitHub Actions run for the actual publication status.
