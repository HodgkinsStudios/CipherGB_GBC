# v0.3.1 release verification and publication checklist

**Candidate:** ACC016 release audit of the ACC015 frontend refinement, 2026-12-06; additive host controls on both cores. No emulator implementation changes in ACC016. This local audit predates publication. This document records local verification; it is not a statement that a release has been published.

## Exact build and evidence

| Item | Result |
|---|---|
| Build environment | Debian 13 x86_64; GCC 14.2.0; CMake 3.31.6; Release |
| Product version | 0.3.1 (`--version` verified) |
| Public C API / SONAME major | 5 / 0, unchanged |
| GB core SHA-256 | `f0592174eeaf999b0033f634f12a63efaa0c1a32e4b89ad3db85bbfdaba880e6` |
| GBC core SHA-256 | `71f6d32084ecdf2776da00b33118c43b56cddf011e9f19d1d9fbc20b5bca7ad8` |
| Core hashes vs ACC012 | Changed for host audio masks and snapshots; fresh paired verification below |
| Native frontend-enabled CTest | 87/87 PASS, freshly reproduced in ACC016 |
| X11 synthetic GUI integrations | 7/7 PASS, freshly reproduced in ACC016 |
| SDL2 virtual joystick | Button/axis/hat, switching and hotplug PASS (included in CTest) |
| GTK3 chooser under Openbox | ACC014 ROM selection and cancel PASS; chooser unchanged |
| Host pacing | 150% hold, per-core rewind, recording interlocks PASS; ACC014 100/50% pacing carried forward |
| Captured AVI | ACC014 ffprobe: raw 160×144, 262144/4389 fps; mono PCM 32768 Hz |
| Commercial loader recheck (ACC015) | All 1,382 unique ROM SHA-256 verified; all 2,363 eligible return codes MATCH |
| Linux x64 binary ZIP | ZIP integrity, extracted version and `ldd` dependency checks PASS |

The local binary was built on Debian 13, not Ubuntu. Its executable requires glibc symbol versions through GLIBC_2.34 and libstdc++ through GLIBCXX_3.4.32; system libraries must supply these symbols. SDL2 and GTK3 are optional dynamically loaded runtime dependencies. Two Ubuntu 24.04 staging builds on GitHub Actions passed the documentation audit, all 87 native tests, all seven X11 integrations and ZIP integrity/checksum verification. The first publication attempt was blocked by Actions artifact storage quota; the second by the runner token's workflow-file write restriction. The release workflow now publishes the verified ZIP directly as a release asset. The Code::Blocks IDE build, physical gamepad, audible hardware output and full physical hardware comparisons are not independently verified in this pass.

ACC016 rebuilt the clean public source on Debian 13, verified both ACC015 core hashes, repeated the native and GUI suites, and checked all chart rows against the CSVs and execution evidence. The external ROM sweeps are retained by exact core identity; they were not executed again in ACC016.

### Hardware accuracy scope

ACC015 reran the qualified GBC suite and supplementary tests, reproducing every ACC012 verdict. Qualified 3,183-ROM sweep: 2,203 PASS / 928 FAIL / 52 UNVERIFIED; additional 37 image/serial cases: 36 PASS and one unchanged visual discrepancy. The 4,630-row GBC tracking inventory contains 2,282 PASS / 938 outstanding FAIL / 722 UNVERIFIED / 688 MODEL_MISMATCH; 1,410 other rows were not rerun, and ten historical failures remain inconclusive. GB external diagnostics and commercial title-screen/gameplay verdicts remain historical. The initial 1,093-entry, 15-frame GB comparison matched ACC014. The subsequent recovered-binary verification covered all 1,207 historical GB PASS/FAIL entries over recorded frame budgets, with all observable digests matching (CPU, framebuffer, serial, invalid/frame counts, PCM and supported battery data at fixed RTC). This is a parent comparison, not a new hardware-oracle verdict. The core host-feature test verifies all four independent audio masks and deterministic clone restoration for both models. No new hardware accuracy fixes or claims of universal regression freedom are made in this pass.

See [Accuracy](ACCURACY.md), [Compatibility](COMPATIBILITY.md), and [release evidence](accuracy/release/README.md) for reproducible data and distinctions between tracking and actual execution. The full private development checkpoint retains the original raw logs, rejected experiments, historical reports and continuation instructions; the public source tree retains the complete chart and relevant release evidence without development-only files.

## Reproduction

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build build/release --parallel 4
xvfb-run -a ctest --test-dir build/release --output-on-failure --no-tests=error
bash scripts/smoke_cp32_gui.sh
python3 scripts/audit-release-docs.py
sha256sum -c docs/accuracy/release/libraries.sha256
bash scripts/package-linux-release.sh
```

Core hashes are reproducible under the tested toolchain; a different compiler or linker can produce different bytes and requires its own verification. The commercial loader script requires the original archives outside the source tree.

## Publication procedure

1. Review the clean source tree, the v0.3.1 release notes, the licensing/asset-rights caveat in [Legal and attribution](LEGAL_AND_ATTRIBUTION.md) and the outstanding accuracy/compatibility limits. Confirm public-distribution permission; no license has been invented.
2. After explicit approval, replace/update the corresponding tracked source on GitHub main, including **deleting** the old `.github/workflows/v03-linux-release.yml`. Preserve unrelated repository history; do not push private checkpoint data or ROMs. Inspect the staged diff and run normal CI.
3. The owner-authorized `.github/workflows/v031-linux-release.yml` runs on main when that workflow file changes, or by manual dispatch. It builds/tests/packages on Ubuntu 24.04, verifies the ZIP checksum, and publishes the ZIP and checksum directly as release assets (no intermediate Actions artifact storage). The local Debian build is a separate candidate, not a substitute for the Ubuntu workflow run.
4. After successful checks the workflow creates tag `v0.3.1` on its tested commit and publishes a GitHub prerelease titled `CipherGB_GBC v0.3.1 (Linux x64)` with the release notes and verified Linux ZIP plus `.sha256` asset. It refuses to overwrite an existing tag. Verify the tag, commit and assets on the release page; do not assert publication before it occurs.

Ordinary source pushes do not trigger the prerelease workflow unless they change its workflow file. The old v0.3 release and tag remain historical.
