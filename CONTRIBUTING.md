# Contributing to CipherGB_GBC

Thank you for helping improve GB/GBC emulation. **v0.1 is an experimental preview**; accuracy improvements should be reproducible and avoid game-specific workarounds.

## Report a bug

Explain whether the issue concerns **DMG (original Game Boy)** or **CGB (Game Boy Color)**. Include your Linux distribution, compiler, build type, exact menu/input steps, expected behavior, observed behavior and relevant logs. For rendering/timing errors, specify the test ROM name, hardware revision it targets, and an explicit PASS/FAIL or image oracle if known. Do **not** attach commercial ROMs, BIOS dumps, saves containing private data or proprietary test files without rights to share them.

## Build and verify locally

```bash
bash scripts/build-emulator.sh   # normal GUI and both cores
bash scripts/build-all.sh        # GUI, internal tests, CTest
```

The core libraries are separated at compile time: `CipherGB_Core` is DMG and `CipherGBC_Core` is CGB. Common sources live in `src/common/`; the frontend lives in `src/frontend/`. Avoid modifying the other core's behavior accidentally. See [Architecture](docs/ARCHITECTURE.md), [Build guide](docs/BUILD_AND_TEST.md) and the [hardware audit](docs/SYSTEM_COMPLETENESS_ACCURACY_AUDIT.md).

## Change expectations

- Prefer model-correct CPU/PPU/APU/MMU fixes over game-specific conditions.
- Preserve DMG and CGB differences and their public C ABIs.
- Add targeted regression coverage for every timing or state-machine correction.
- Run the full internal suite and, where relevant, a matching external ROM subset with the expected model and pass criteria.
- Describe any non-passing or inconclusive test results precisely; do not claim 100% accuracy from internal tests.
- Do not commit compiled outputs, ROMs, saves, BIOS files, temporary captures or unrelated checkpoint archives.

## Licensing before accepting contributions

The project owner has **not selected a public source license yet**. Please coordinate permission and contribution terms with the project owner before sending code intended for public redistribution.
