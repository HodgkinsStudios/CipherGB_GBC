# CipherGB_GBC v0.3 — Release Notes

**HodgkinsStudios** · Experimental Linux/X11 release · C++17

## Highlights

- Independent DMG and CGB cores remain the foundation of the emulator.
- Expanded cartridge handling includes selected Wisdom Tree, HuC1, HuC3, Sachen MMC1 and NT old type 1 configurations, plus the CGB MBC7 digital device model.
- GBX 1.0 support and explicit command-line cartridge configuration permit independently identified hardware metadata without modifying original ROM bytes.
- DMG OAM DMA improvements refine source-bus sampling, write contention, internal IE access and unusable OAM behavior.
- Expanded native implementation tests and source-only project organization.
- Completed the initial commercial startup sweep (2,363 applicable combinations) and first extended follow-up; all 1,382 distinct ROM hashes are documented.
- Documented a fresh hardware diagnostic baseline covering 4,630 unique test ROMs, with 7,632 attempted combinations, separate model and loader qualifications, and complete per-core verification evidence.

## Linux installation

```bash
sudo apt install build-essential cmake libx11-dev zlib1g-dev libsdl2-dev
bash scripts/build-emulator.sh
./built/CipherGB_GBC
```

Use a Linux/X11 session (or Xwayland). Install the GTK3 runtime for the graphical file picker. Both shared libraries are required alongside the executable. No commercial ROMs, boot ROMs, external test-ROM binaries or compiled outputs are included in this source package.

## Compatibility and limitations

Hardware accuracy remains experimental. Some DMA stack-read and interrupt/transfer timing cases remain unresolved, as do uncommon cartridge configurations and CGB visual timing. Explicit cartridge metadata is not proof of automatic hardware detection or universal game compatibility. See [System completeness and accuracy audit](SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md) for scope and limitations.

Commercial startup results: **2,079 PASS, 4 FAIL, 280 UNVERIFIED**, with no pending initial runs. External accuracy results: **3,057 PASS, 1,370 FAIL, 2,093 UNVERIFIED, 324 LOAD_BLOCKED and 788 MODEL_MISMATCH**. These are different test populations; neither is a full-game or universal hardware accuracy score.

Existing SRAM and RTC sidecar formats and configuration paths remain unchanged. Back up important saves before upgrading. Public API versioning remains independent of the product release number.

## Documentation

- [User guide](USER_GUIDE.md)
- [Build and testing](BUILD_AND_TEST.md)
- [Architecture](ARCHITECTURE.md)
- [Commercial ROM compatibility](COMPATIBILITY.md)
- [External hardware accuracy](ACCURACY.md)
- [GBX cartridge metadata](GBX.md)
- [Legal and attribution](LEGAL_AND_ATTRIBUTION.md)
