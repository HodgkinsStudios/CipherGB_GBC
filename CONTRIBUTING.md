# Contributing to CipherGB_GBC

Thank you for helping improve DMG and CGB emulation. **v0.2 remains an experimental source preview.** Changes should be model-correct and backed by independent, reproducible tests, not game-specific workarounds.

## Report an issue

Provide the affected model (DMG or CGB), exact ROM/test title and permitted test ROM checksum (not the commercial ROM), OS/processor, build type, reproduction steps, actual and expected behavior, and any serial/STAT/PPU screenshots or trace evidence. For timed tests, give the hardware revision, test oracle and frame or T-clock budget.

Do not upload third-party copyrighted ROMs, boot ROMs, BIOS files, save files with private content, or credentials.

## Development and review

```bash
bash scripts/build-emulator.sh
bash scripts/build-all.sh
```

The two cores have distinct ABIs. Preserve model-specific DMA, CPU, timer, PPU, serial and APU semantics. For timing corrections, add independent regression tests and run both CTest configurations. Where an external ROM oracle exists, rerun it on the intended hardware model and compare all previously passing ROMs. Visual differences and missing pass signatures are *not* automatically confirmed failures.

See [Architecture](docs/ARCHITECTURE.md), [Build and testing](docs/BUILD_AND_TEST.md) and [System audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## Legal note

The project owner has not selected a public source license. Coordinate contribution permission and reuse terms with the owner before submitting code for redistribution.
