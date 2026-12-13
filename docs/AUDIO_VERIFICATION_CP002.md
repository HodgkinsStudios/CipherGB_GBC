# CP002 — Audio startup and hardware accuracy

December 12, 2026 (EST). Local 0.4 development; CP001 source SHA-256 `7254075c97217ecf6508a43262f00dae1b65bff5740994291e19d6ba5e306832` matched local and Google Drive metadata. No GitHub changes. No game-specific patches. UI preserved. Both core binaries necessarily changed; API/SONAME unchanged.

## Defects and changes

* Boot-bypass DMG CH1 previously restarted with volume 15. Corrected to zero (enabled but faded at hardware handoff), consistent with existing CGB preset. Real BIOS path unchanged. Tetris (World) (Rev 1), SHA-256 `0d6535aef23969c7e5af2b077acaddb4a445b3d0df7bf34c8acef07b51b015c3`, first 100 ms peak 1849 → 0 in GB and 0 → 0 in GBC. First game sound at samples 7656 and 7667 respectively (32768 Hz). Direct PCM evidence, no physical listening or game audio included.
* Shared SDL output now starts paused, accumulates two device periods (~62.5 ms at 32768 Hz/1024 samples), then starts playback. Clear/queue-overflow/empty-queue recovery re-prime instead of immediately playing into an empty queue; SDL queue errors also reset queue. No alteration to AVI source PCM. Dummy SDL regression passes. Physical host underruns and user-reported GBC static not yet acoustically confirmed.
* Extra length clock on enable and zero-length trigger when next DIV-APU step does not clock length. DMG length writes accepted while NR52 off; CGB unchanged. Sweep initial negate calculation sets latch; periodic shift-zero calculation can overflow or set latch but cannot write frequency. Existing CP22 sweep synthetic test had a contrary assumption about initial negate; revised it to cover both trigger with zero shift (no calc) and nonzero shift (calc), plus periodic latch. No unrelated assertions removed.

References: [Pan Docs Audio Details](https://github.com/gbdev/pandocs/blob/master/src/Audio_details.md), [GB sound hardware reference](https://www.retroisle.com/others/nintendogameboy/Technical/Firmware/GBsound.php), [SDL QueueAudio](https://wiki.libsdl.org/SDL2/SDL_QueueAudio), [SDL PauseAudioDevice](https://wiki.libsdl.org/SDL2/SDL_PauseAudioDevice). Bundled Blargg sound readme specifies DE B0 61 at A001–A003 and A000 = 0 pass, 0x80 running, other final value fail. SameSuite APU readme documents silicon revisions and DMG eligibility.

## Fresh executed results

| Suite | CP001 | CP002 |
|---|---|---|
| Blargg DMG 12 singles | 3 PASS / 8 FAIL / 1 UNVERIFIED | 9 PASS / 3 FAIL |
| Blargg CGB 12 singles | 8 PASS / 3 FAIL / 1 UNVERIFIED | 12 PASS |
| SameSuite DMG 2 documented pre-CGB eligible tests | 1 PASS_SIGNATURE / 1 UNVERIFIED | same |
| SameSuite CGB 70 tests (mixed revision raw probe) | 10 PASS_SIGNATURE / 60 UNVERIFIED | 11 PASS_SIGNATURE / 59 UNVERIFIED |
| Native regression | 87/87 CP001 | 89/89 |

SameSuite newly passing `channel_3_stop_div.gb`; no previous signature lost. The other 59 non-passing CGB raw results are not all valid failures of a single hardware model. DMG `div_write_trigger_10.gb` did not return pass signature (all registers 66). Blargg before/after scripts run directly against independent shared libraries, with 3600 frame cap. SameSuite 200 frames each. All 24 + 72 model/ROM pairs have matching original hash index entries; fresh results recorded separately, not substituted for historical whole-suite counts. CP003 stores these six columns in a compact hash-keyed overlay; the merge script reconstructs the original expanded CP002 CSV exactly.

## Open completeness work

1. DMG Blargg `09-wave read while on`, `10-wave trigger while on`, `12-wave write while on`: investigate exact CH3 fetch window, trigger latency and active-wave RAM corruption. Current implementation lacks retrigger corruption, and the 2-clock window phase is approximate. Do not fake CRC results.
2. SameSuite detailed pulse/noise timing, sweep reload and frame sequencer alignment; DMG DIV-write edge case; CGB-specific PCM sampling glitches and envelope zombie behavior. Model-specific results must be classified against the selected silicon reference.
3. Analog output still mono 32768 Hz with simple point-sampled waveforms and fixed high-pass filter. No true stereo API, hardware-model analog response, proper band-limited resampling, VIN path or complete per-channel DAC offset handling. Noise and envelope edge cases require further verification. Plan separately to preserve API and recording compatibility.
4. User must confirm startup sound on their actual Ubuntu audio backend; no physical speaker/BIOS-equipped hardware available. Fresh full hardware oracle and commercial gameplay sweeps are not conducted in CP002. No broad accuracy percentage implied. No version bump beyond 0.4.

Evidence: `verification/CP002_audio/` includes native/GUI logs, per-ROM before/after results, Tetris metrics and per-ms register trace, and core hashes. Reproduce using `scripts/audio_audit.py` and `scripts/audio_timing_audit.py` against the CP001 and CP002 builds using supplied ROM archives. Commercial ROMs, raw copyrighted game audio and BIOS payloads excluded.

GUI integration: 8/8 PASS; document audit PASS.
