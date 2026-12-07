# v0.3.1 release evidence (ACC015)

- `qualified.csv`: fresh 3,183 qualified GBC ROM executions; 2,203 PASS, 928 FAIL, 52 UNVERIFIED; all verdicts match ACC012.
- `historical_passes.csv`: 37 paired supplementary cases against ACC014, 36 PASS and one identical pre-existing visual difference.
- `gb_behavior.csv`: 1,093 historical GB passing entries, 15-frame paired execution against ACC014; all load and CPU/framebuffer/PCM evidence matches. Not a fresh hardware-oracle PASS determination.
- `gb_parent_compare.csv`: 1,207 recorded-budget paired GB PASS/FAIL entries (1,093 historical PASS and 114 historical FAIL); all observable digests match. `compare_gb_parent.py` reproduces the comparison with both exact libraries and the external archives. It does not assign new hardware verdicts.
- `compatibility_load.csv`: fresh loader-only 2,363 eligible ROM/core pairs, all return codes match the historical inventory. No title-screen or gameplay claim.
- `libraries.sha256`: exact ACC015 shared-library hashes.

See [Accuracy](../../ACCURACY.md), [Compatibility](../../COMPATIBILITY.md), [Release verification](../../RELEASE_VERIFICATION.md), and the complete results CSVs. Full private checkpoint retains runners and logs.
