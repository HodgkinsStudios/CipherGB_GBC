# CipherGB_GBC v0.4 — Local verification (CP001)

December 12, 2026 America/Toronto. Status: local release candidate; no GitHub writes, tags, Actions runs or publication.

## Authoritative source and exact-core protection

- Parent: supplied `CipherGB_GBC-main.zip` (SHA-256 `3845eaaa2de05919b817f6a8b0edf98b7ed2d98677df1a76a47f639ddafd5b19`). Design reference: supplied CipherNES v1.3 ZIP (SHA-256 `c947318a2d399015ddecba9c82ec0e09a41a8c24f74e0bc702ab0fac16d46125`). No NES emulation code copied.
- Both independent core source directories and common implementation files compare identically with the original. Core Release shared libraries built from both versions on the same toolchain are **byte-for-byte identical**. The product/library file version changes to 0.4, while API 5 and SONAME 0 are retained.

| Core | Local parent / candidate SHA-256 (identical) |
|---|---|
| GB | `f0592174eeaf999b0033f634f12a63efaa0c1a32e4b89ad3db85bbfdaba880e6` |
| GBC | `71f6d32084ecdf2776da00b33118c43b56cddf011e9f19d1d9fbc20b5bca7ad8` |

## Executed verification

| Check | Result |
|---|---|
| Parent Release CMake + native tests | 87/87 PASS |
| Parent X11 integration suite | 6/7 PASS; timing-sensitive fast-forward measurement below the 130% test bound (standalone retest 129.722%, with both core rewind checks passing). Historical parent report was 7/7. |
| Candidate Release CMake + native tests | 87/87 PASS, fresh compile |
| Candidate X11 integration suite | 8/8 PASS, including all seven inherited behaviors adapted to the new menu routes plus new appearance/Preferences/minimum-size test |
| Source accuracy and compatibility chart audit | PASS: 4,630 accuracy rows, 3,183 qualified + 37 supplemental, 1,207 GB paired records, 1,382 compatibility rows and 2,363 historical loader comparisons |
| Fresh v0.4 commercial loader-only recheck | 2,363/2,363 identical return codes, 1,382 exact ROM SHA-256s; 2,359 accepted, four known rejections unchanged |
| Linux x64 package | ZIP integrity, extracted `--version` = 0.4, and `ldd` dependency resolution PASS |
| Visual inspection | Actual Xvfb screenshots of idle, game (synthetic ROM), light/dark Preferences, audio, controller and About included under assets/screenshots |

The X11 probes exercise palette gating/persistence, actual pixel output and scaling, independent GB/GBC keyboard binding save/reset/unassign/discard, core switching, ZIP load/exit, PNG dimensions, AVI video+PCM finalization, fullscreen/restore, active and inactive per-core masks, recording interlocks, rewind counters, 150% fast-forward, Light/Dark/System, status visibility, seven Preferences categories, and 640x480 routes. GUI tests run with a synthetic JP $0100 ROM and dummy audio. Test coordinate updates reflect new menu geometry; assertions for preserved behavior remain. The new layout uses optional Cairo; absence falls back to the existing bitmap renderer.

## Limitations and decisions

- Same core binaries and unchanged historical external results are not equivalent to a fresh full hardware-oracle or title-screen sweep. No PASS/FAIL/UNVERIFIED accuracy verdict changed. No fresh commercial gameplay sweep; new recheck was loader-only.
- The X11 backend is intentionally retained rather than porting SDL2 rendering; Cairo and GIO are optional runtime loads. System appearance is sampled at startup. The old bitmap renderer is an optional fallback. UI settings save immediately; controller remaps stage until Save. Reset defaults affects the selected core tab only. Non-ASCII labels in the custom renderer are currently rendered using a safe ASCII replacement. No automatic runtime storage migration.
- Physical gamepad hotplug, audible audio quality, real GTK3 chooser interactions, desktop window manager/high-DPI behavior and Code::Blocks IDE build remain manual acceptance tasks. No physical device or display was available. Performance timing has a real-host dependency; synthetic Xvfb checks are not a full performance benchmark. No persistent save states, TAS or live cheats added.
- Local x64 binary built on Debian 13 (not Ubuntu). Frontend requires GLIBC through 2.34 and GLIBCXX through 3.4.32, plus X11/zlib; optional SDL2, GTK3 and Cairo runtime libraries. Use source build if the machine's runtime symbols differ. No actual Ubuntu package/CI run performed. Local workflow is build-only; historical v0.3.1 publish workflow guarded against 0.4 execution.

Evidence: `verification/v0.4/` (native/GUI logs, loader CSV and hashes). Checkpoint handoff documents are retained in the private development archive.

## Subsequent checkpoint

CP002 includes intentional audio core changes; see [CP002 audio verification](AUDIO_VERIFICATION_CP002.md) for the current focused evidence. CP003 centralizes generated runtime storage; see [CP003 storage verification](STORAGE_VERIFICATION_CP003.md). This CP001 report remains historical.
