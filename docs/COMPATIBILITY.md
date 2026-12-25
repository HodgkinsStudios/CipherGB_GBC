# CipherGB_GBC — Game compatibility

[Documentation index](README.md) · [Project README](../README.md)

The documented collection contains 1,382 unique cartridge hashes and 2,363 eligible core/ROM combinations. It is not exhaustive. Historical startup results and subsequent loader-only verification are reported separately.

> **v0.4 initial desktop verification (December 12, 2026):** At CP001, GB and GBC core sources and public API were unchanged. Both Release libraries were rebuilt byte-identical to the v0.3.1 parent on the same toolchain. A fresh v0.4 loader-only recheck of all 2,363 eligible combinations (1,382 SHA-256-verified ROMs) matched the historical loader return codes exactly: 979/981 GB and 1,380/1,382 GBC accepted; four known loader rejections unchanged. The tables below retain their original historical startup verdicts and qualification; no fresh title-screen/gameplay sweep is claimed. New loader evidence is in `verification/v0.4/compatibility_load_v04.csv`. See [v0.4 verification](RELEASE_VERIFICATION_v0.4.md).

**HodgkinsStudios** · Linux / C++17 · Release candidate ACC015; loader recheck 2026-12-06

## v0.3.1 release-candidate recheck (ACC015)

All 1,382 distinct archived commercial ROMs were located and SHA-256 verified; all 2,363 eligible core/ROM combinations were rechecked using automatic cartridge loading, fresh instances, no boot ROM or saved data. Every loader return code matches v0.3. This is **not a fresh title-screen sweep**: no emulated frames were run during the loader-only recheck. The historical startup results remain useful but have not been re-established on the changed GBC renderer.

| Core | Eligible | Loader accepted (0) | Loader rejected (-5) | Changed loader results |
|---|---:|---:|---:|---:|
| GB | 981 | 979 | 2 | 0 |
| GBC | 1,382 | 1,380 | 2 | 0 |
| **Combined** | **2,363** | **2,359** | **4** | **0** |

Current core SHA-256: GB `f0592174eeaf999b0033f634f12a63efaa0c1a32e4b89ad3db85bbfdaba880e6`; GBC `71f6d32084ecdf2776da00b33118c43b56cddf011e9f19d1d9fbc20b5bca7ad8`. These builds include new host-facing audio and snapshot interfaces. The CSV has distinct `v031_*_load_code` and `v031_*_loader_comparison` columns; the `gb_status` and `gbc_status` columns remain v0.3 startup verdicts. Reproduce with `python3 scripts/recheck_compatibility_load.py --archive-dir /path/to/archives --output /tmp/compatibility_load.csv` from the repository root after building.

ACC015 reran the complete historical loader inventory on its new libraries; all return codes match ACC013 and v0.3. The startup sweep was not repeated. See the [per-core loader evidence](accuracy/release/compatibility_load.csv) for the 2,363 comparisons.

## Historical v0.3 startup sweep

**Coverage:** 2,363/2,363 eligible core/ROM combinations executed (100.00%). 280 startup verdicts remain unresolved. Execution coverage is not a compatibility percentage.

## Scope and methodology

- 1,620 ROM archive entries, 1,382 distinct byte-for-byte SHA-256 hashes, 238 exact duplicates excluded from the chart. Regional revisions, translations and prototypes with distinct hashes remain separate. Hashes refer to the uncompressed cartridge bytes, not their ZIP wrappers.
- GB and dual-mode cartridges are eligible on both independent cores; CGB-exclusive cartridges are tested only on GBC. Seven exact-hash dual-header cartridges have previously demonstrated an explicit color-only warning and are excluded on GB (eligibility evidence only, not imported startup verdicts).
- Fresh Release build from the clean v0.3 source; default automatic mapper identification, fresh power-on state, no optional boot ROM, no battery saves, no explicit GBX mapper override. Headless execution uses the same core APIs as the frontend.
- Inputs: no buttons for 180 frames, then alternating eight-frame Start/A bursts every 120 frames. Initial sweep budgets of 420 or 720 emulated frames. Frames sampled every 60; title/menu/equivalent visually reviewed using temporary images (Pass 02 reviewed frames 360/420 initially, then frame 420). Separate 1200-frame follow-up runs are recorded without replacing the initial evidence; selected frames are visually reviewed. No screenshots or ROM files distributed.
- **PASS:** a recognizable title, game selection/menu or initial gameplay screen was observed. **FAIL:** a confirmed startup failure, including independently reproduced automatic loader rejection (not merely a missing screen during a limited run). **UNVERIFIED:** executed, but startup not established; extend or change inputs. **PENDING:** not yet run. **N/A:** mode not intended for this cartridge.
- Header/checksum/size warnings are retained as separate dump metadata in the companion results. They do not by themselves establish a bad dump or emulator failure. No distinct hash is omitted because of a warning.
- A title-screen PASS is not a claim of full gameplay, sound, persistence, or hardware accuracy. Diagnostic test ROMs are documented independently in [External hardware accuracy test ROMs](ACCURACY.md).

## Historical startup summary

| Core | Eligible | Executed | PASS | FAIL | UNVERIFIED | PENDING | N/A |
|---|---:|---:|---:|---:|---:|---:|---:|
| GB | 981 | 981 | 869 | 2 | 110 | 0 | 401 |
| GBC | 1,382 | 1,382 | 1,210 | 2 | 170 | 0 | 0 |

## Confirmed automatic loader failures

Binary Monsters II (ID 216; potentially broken dump flag, not a proven bad dump) and Mofa Qiu — Magic Ball (ID 512) were rejected twice by both cores with -5 (unsupported cartridge controller). These are automatic raw-ROM startup failures for the listed hashes; no explicit mapper override was attempted. Mick & Mack (ID 498) remains UNVERIFIED after a blank frame and 23 invalid opcodes on each core in v0.3. The two -5 rejections were reproduced in the ACC013 and ACC015 loader rechecks.

## Historical v0.3 tested core build hashes

- Source ZIP SHA-256: `dee47feca2be9e24529819c99641e5b08f4de389aba9cb78b2c0a6720dc74a28`
- GB Release library SHA-256: `f35afccbef80f17644647c5f45c1bafdadb1d9a29e6fd6223cea637ce235dabb`
- GBC Release library SHA-256: `c82d7ba1020934f01b5c6f0b57e00c1beb05abf0b3fce6d04f564b003f63763b`

## Compatibility chart — historical startup and current loader

One row per unique cartridge hash, sorted by stable inventory ID. The filename is the first encountered source alias. Alternate filenames and raw execution evidence are retained in the separate sweep-state archive. The [complete results CSV](COMPATIBILITY_RESULTS.csv) includes per-core evidence, hashes and dump metadata.

| ID | ROM name | SHA-256 | GB v0.3 startup | GBC v0.3 startup | GB v0.3.1 load | GBC v0.3.1 load |
|---:|---|---|---|---|---|---|
| 1 | Adventures of Star Saver, The (USA, Europe).gb | `e946c9e9c819cb9ba37eb1718903aa3cd5ea101d5890e27681b370a44fe0f1d8` | PASS | PASS | 0 | 0 |
| 2 | Aerostar (USA, Europe).gb | `cb1d45fca310ef4b7013d094663bddcd209362f272bb3e54ce10540828c8c212` | PASS | PASS | 0 | 0 |
| 3 | Amazing Penguin (USA, Europe).gb | `db4e590899aab75bceb31e84a2ec77c34b561838a61fd9dc9fda004a0507a01c` | PASS | PASS | 0 | 0 |
| 4 | Astro Rabby (Japan).gb | `66a361f81b19af107577d36e792c731f61164c514559a86813786b83978b5b1c` | PASS | PASS | 0 | 0 |
| 5 | Atomic Punk (USA).gb | `2df8eb5d48a204d9609e0c12fed81304cc0b23421c5015ab2296d51ffc8b36ad` | PASS | PASS | 0 | 0 |
| 6 | Avenging Spirit (USA, Europe).gb | `0d80b2ad776053f50c3eb0e0e32c675f24acf94923bf3ac4c156c7c28bc76a6e` | PASS | PASS | 0 | 0 |
| 7 | Balloon Kid (USA, Europe).gb | `1b48b454bb421836c33c2d572c61f69145a077ebcecbf8194dfb05fc6581ff82` | PASS | PASS | 0 | 0 |
| 8 | Batman - Return of the Joker (USA, Europe).gb | `152fc252bba7130e786d408eed310b3009b8e05834f8003dfbf514ec804cbaea` | PASS | PASS | 0 | 0 |
| 9 | Batman - The Video Game (World).gb | `d0e4ff010ab013e519abd9950ab465f3369c76e23d82927c0f39b5e259d4febf` | PASS | PASS | 0 | 0 |
| 10 | Battle Arena Toshinden (USA) (SGB Enhanced).gb | `519ca6523e54b67a4b4dcc7f525d56df986e0d77c84699dcf9e022f0ae6fbd0e` | PASS | PASS | 0 | 0 |
| 11 | Battle Unit Zeoth (USA, Europe).gb | `b9909506f566ea7998d6170e9610bad62dbda7d38e42830cd187592e262acfed` | PASS | PASS | 0 | 0 |
| 12 | Bionic Commando (USA).gb | `692e62d9e0048350256ee124d55c6ef225dc2bb54e0808fd882312d4dcaf0f28` | PASS | PASS | 0 | 0 |
| 13 | Blaster Master Boy (USA).gb | `01bb3527ea235380895b8df07a864829b2ad9e399f8cd90bb816110e2bfb1693` | PASS | PASS | 0 | 0 |
| 14 | Booby Boys (Japan) [T-En by HTI v1.00].gb | `58a9c365670b7274712459b93b8e442d18f5da7362c0fa1f6cc4bc9761a1ad2c` | PASS | PASS | 0 | 0 |
| 15 | Boxxle (USA, Europe) (Rev 1).gb | `c859503342db1f86dadeb7e6f3d8a8a2918e9b6a7c8756311b7cc7bb0a7e892f` | PASS | PASS | 0 | 0 |
| 16 | Boxxle II (USA, Europe).gb | `f08dc5b17223b36ce108b18a80822e2b4a5354e2ea60e8003ca5095e069fccea` | PASS | PASS | 0 | 0 |
| 17 | Bubble Ghost (USA, Europe).gb | `106d5443e092df3dc53035930766061f1ae4eae670470a93d648dc1adcda01c0` | PASS | PASS | 0 | 0 |
| 18 | Bugs Bunny Crazy Castle 2, The (USA).gb | `cf1a8d9c9d4fc9e58740f6e008e5280ff2831c099aecab642e64e5195c0ad0bc` | PASS | PASS | 0 | 0 |
| 19 | Bugs Bunny Crazy Castle, The (USA, Europe).gb | `a0bd5d25545de941e719437f7829f4edf32b3a140a399387f96dda2f8059fe4e` | PASS | PASS | 0 | 0 |
| 20 | Castlevania - The Adventure (USA).gb | `edb101e924f22149bdcbcfe6603801fdb4ec0139a40493d700fa0205f6dab30c` | PASS | PASS | 0 | 0 |
| 21 | Castlevania II - Belmont's Revenge (USA, Europe).gb | `17570ceec1b22153604622c4412d048dd8f7ccb4626daf9ddea96de8a062dbf2` | PASS | PASS | 0 | 0 |
| 22 | Castlevania Legends (USA, Europe) (SGB Enhanced).gb | `56d3dee063b8801704a284bd1bc229b94f15a3a448f485d347f04283d9bd16d7` | PASS | PASS | 0 | 0 |
| 23 | Catrap (USA).gb | `e796fd4a0f61733b123332b4ec1bed1955dbd4e63a292d0f7703f11c3d23883a` | PASS | PASS | 0 | 0 |
| 24 | Cave Noire (Japan) [T-En by Aeon Genesis v1.00].gb | `a3f5be801504fe3e8aaa0f11fc48136215645de389996bbce5ffc6c68970f970` | PASS | PASS | 0 | 0 |
| 25 | Chalvo 55 - Super Puzzle Action (Japan) [T-En by Lame Boy v1.0].gb | `4d980ae439a9288769d0f1e4d98ad61ecfd575b55c154abdfc88c2cb2fbc9401` | PASS | PASS | 0 | 0 |
| 26 | Contra - The Alien Wars (USA) (SGB Enhanced).gb | `d8e44a2c2aa67f9afa49365f62802160842aef48d2003a69daeb109813f6f20c` | PASS | PASS | 0 | 0 |
| 27 | Cosmo Tank (USA).gb | `e0dafd8b66cc6c19c3b64471d198e1dc87f3e5e1000c4fd8d71122a004fea5ae` | PASS | PASS | 0 | 0 |
| 28 | Darkwing Duck (USA).gb | `122a1d3bd99c87a337f770fbdef2b7cf8538673df1595585af6684d4d4807614` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 29 | Dead Heat Scramble (USA).gb | `d534102be843dc15a465709164e09e82c6bdf6df2ac440930af2e34c2f0e01ce` | PASS | PASS | 0 | 0 |
| 30 | Dexterity (USA, Europe).gb | `37dce5c1ea97691d82e93b508db25704d5ca313f3297ec95a8600d18322b48d2` | PASS | PASS | 0 | 0 |
| 31 | Donkey Kong (Japan, USA) (SGB Enhanced).gb | `2781f6b1014336e3318073f162cadd970329c8148fc62b5e795441cd6fd57051` | PASS | PASS | 0 | 0 |
| 32 | Donkey Kong Land (USA, Europe) (SGB Enhanced).gb | `eaf831ddd75e7cbc9990e478a139ac162034c03377670fdb79615a9aa2cc570d` | PASS | PASS | 0 | 0 |
| 33 | Donkey Kong Land 2 (USA, Europe) (SGB Enhanced).gb | `7722555df42413c6fd5434b717e82ba4a842cc0df3ef02fd0cd9b45b1bb5f2ca` | PASS | PASS | 0 | 0 |
| 34 | Donkey Kong Land III (USA, Europe) (Rev 1) (SGB Enhanced).gb | `d5162631a4e9be122013fb491f2a3d04b72476cc4c052607d3bc9e9e5250e850` | PASS | PASS | 0 | 0 |
| 35 | Dr. Franken (USA).gb | `d81e96d8b8621bdde1220599febd5a3854ddcc4a01100f9df18841c0064461ed` | PASS | PASS | 0 | 0 |
| 36 | Dr. Franken II (USA, Europe) (En,Fr,De,Es,It,Nl,Sv).gb | `b546395009cd606389b9eba1ba980383e2abcdfaa642ef98777f92e4bb953bf5` | PASS | PASS | 0 | 0 |
| 37 | Dr. Mario (World) (Rev 1).gb | `507939ba5a53506d0ee52abb0eb6749f497c492e8be79eb106010020b50065bd` | PASS | PASS | 0 | 0 |
| 38 | DragonHeart (USA, Europe).gb | `498d2fc2b818207b3ccde17e203f765cff469e04bd5597b5f4814f4f9a12442a` | PASS | PASS | 0 | 0 |
| 39 | Dropzone (Europe).gb | `975c7f1ee6ab5d3d3fdf82f8788ed3646f27ee01ea2f1cef11f2999d97a32222` | PASS | PASS | 0 | 0 |
| 40 | DuckTales (USA).gb | `8182c444dd9457c0396cb1b5b17aeaba0e8d428ac16599cd1d7528e3fe50314c` | PASS | PASS | 0 | 0 |
| 41 | DuckTales 2 (USA).gb | `0175d150df92e4e5823bf82b77eb27e44ba0ff83b63044c77f86d6973ac485ea` | PASS | PASS | 0 | 0 |
| 42 | F-1 Race (World) (Rev 1).gb | `32ff6a1b3e5a53584dfe9e90ce5311b5afac48c9e0d2c0a3ac81fc39d333a961` | PASS | PASS | 0 | 0 |
| 43 | Faceball 2000 (USA).gb | `7689773cb3f483aa7bfcef61aa965041b3d11cd88642083992d50c0856dc9ddd` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 44 | Fastest Lap (USA).gb | `4e6aba29aa4d30e1437aefe4995839231843e255c4dd1db6a3cf21a2722a3e1d` | PASS | PASS | 0 | 0 |
| 45 | Fighting Simulator 2 in 1 - Flying Warriors (USA, Europe).gb | `9b72e7d44d1cb31a06cf4e630c83abc61fb7218e3d55d7dc6aa1ecbf9e490cf0` | PASS | PASS | 0 | 0 |
| 46 | Final Fantasy Adventure (USA).gb | `5a462f1bbb4e75823c04c7a0b2a7497cbe7e709a425854c71c1fc4d60f16f445` | PASS | PASS | 0 | 0 |
| 47 | Final Fantasy Legend II (USA).gb | `2d89231f9e264a024d634bcf7d00de5a66d8a45f6f4ca33e1fc1602a35b9840b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 48 | Final Fantasy Legend III (USA).gb | `5ed87f65225b72a74c3c04a4e5d67683fb5cc33e5f1266157350828ab973fc1d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 49 | Final Fantasy Legend, The (USA).gb | `e5b1d116a8fb01b7a7213f906b3ef1bcc91a18f6826b01ee1bccd89429a0d906` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 50 | For the Frog the Bell Tolls (Japan) [T-En by Ryanbgstl v1.0] [n].gb | `bcef31bd31117c05975d5665719b8371d9b185f2aac539e457cdc51aa617c3bc` | PASS | PASS | 0 | 0 |
| 51 | Fortified Zone (USA, Europe).gb | `06643cffc888b1c0c80ccae3cef66babb9b878ee594c29de8c9216bddd48287f` | PASS | PASS | 0 | 0 |
| 52 | Game & Watch Gallery (USA) (Rev 1) (SGB Enhanced).gb | `f2099eb0fc0bbee1351e4937be69d8e92410dfc23950b42bc45b9b9b3cb6c7df` | PASS | PASS | 0 | 0 |
| 53 | Gargoyle's Quest (USA, Europe).gb | `ad6f9fe97a40418279d3b834a64d9c6c52c0da209f430718f2bd02611892326f` | PASS | PASS | 0 | 0 |
| 54 | Makai Mura Gaiden - The Demon Darkness [T-En by Bailli v1.0] [n].gb | `6931218ca343e5b3a1ccd19a43701091d0353817e2b5711a4a1354a646aaa209` | PASS | PASS | 0 | 0 |
| 55 | Ghostbusters II (USA, Europe).gb | `1d47b7e1d6654747e41bd38bf2f6064c23537e9bcea280634f263cdccc6ec5e4` | PASS | PASS | 0 | 0 |
| 56 | Golf (World).gb | `896d9ffbdfe35c802cdcb66b5a6ce84a4ad6bc356c85067904883944a621cbb4` | PASS | PASS | 0 | 0 |
| 57 | Great Greed (USA).gb | `da9bbcdbd8baba652599419c3d828697c206fb9290b9e008c2ed9ca6103561e8` | PASS | PASS | 0 | 0 |
| 58 | Gremlins 2 - The New Batch (World).gb | `e4441ef97336cf282b4c143e106eab87fe47875ec6bd26f6e219f30ff5c22e18` | PASS | PASS | 0 | 0 |
| 59 | Hammerin' Harry (Europe).gb | `2d01eb9c1f1fed31dfa0d7c17ddbcdce25dc74ffa65d9a946c882bb1f8c14462` | PASS | PASS | 0 | 0 |
| 60 | Harvest Moon GB (USA) (SGB Enhanced).gb | `92b0bb9c4dc011470295ff5af2afa604c612b45671a2842c4cf95b43b984350b` | PASS | PASS | 0 | 0 |
| 61 | Heiankyo Alien (USA).gb | `3f9d3767803ec4d9ab9092a3326705a68693b9a036b74768f6029eac15d71c20` | PASS | PASS | 0 | 0 |
| 62 | James Bond 007 (USA, Europe) (SGB Enhanced).gb | `69ae10262dd7c5f3e55ed94a2b549e47de4c9e2ba4c2fa022ef234a882890519` | PASS | PASS | 0 | 0 |
| 63 | Kid Dracula (USA, Europe).gb | `b0a1019b6199c923a6a764c15e7bf6d1bb0bef8a042c383f3e3ead74ab171ede` | PASS | PASS | 0 | 0 |
| 64 | Kid Icarus - Of Myths and Monsters (USA, Europe).gb | `92c1fbf422abb8f09ca7fdbb563d1284108cc042e60e1222422986d9a59f9d97` | PASS | PASS | 0 | 0 |
| 65 | Kingdom Crusade (USA).gb | `44e120413f59c71b46713b22f89b4f161ee3c4f98e335d77cdf616db7468a707` | PASS | PASS | 0 | 0 |
| 66 | Kirby's Block Ball (USA, Europe) (SGB Enhanced).gb | `0b5f1ddb0b40b34735c1adf42b46651526d1e55c14c13969659cf04fc2173e16` | PASS | PASS | 0 | 0 |
| 67 | Kirby's Dream Land (USA, Europe).gb | `0f6dba94fae248d419083001c42c02a78be6bd3dff679c895517559e72c98d58` | PASS | PASS | 0 | 0 |
| 68 | Kirby's Dream Land 2 (USA, Europe) (SGB Enhanced).gb | `08ddc36709d551b6c2b768e8280e0213ebe89a5088b34e1cc6c0e14977b8e312` | PASS | PASS | 0 | 0 |
| 69 | Kirby's Pinball Land (USA, Europe).gb | `43bbc3111fe66b5d87940da810a1a0839ab7d48b50c327807538026241b40295` | PASS | PASS | 0 | 0 |
| 70 | Kirby's Star Stacker (USA, Europe) (SGB Enhanced).gb | `e497ee2ed48507c32bb3a0c89f449d6f3e3e6b3850534f6af814aaa6d5dcefbd` | PASS | PASS | 0 | 0 |
| 71 | Kung-Fu Master (USA, Europe).gb | `dff23b973c6c5e85da109dfb346ee396625fa7f934bc7c4b853ce4f237dfa42a` | PASS | PASS | 0 | 0 |
| 72 | Kwirk - He's A-maze-ing! (USA, Europe).gb | `e1340810c6dd12f55ab5928f08fbec92975f2303bda68e2a4b94cd8bc5ddec33` | PASS | PASS | 0 | 0 |
| 73 | Legend of the River King GB (USA) (SGB Enhanced).gb | `132a351de80a98f41ca61344d26c420ded553a914de3eb0d4d34e067c072096d` | PASS | PASS | 0 | 0 |
| 74 | Legend of Zelda, The - Link's Awakening (USA, Europe) (Rev 2).gb | `ed42628d5cd8c73a6f8c6a8965f19674876a4fa04e616834e26b81b35963ad87` | PASS | PASS | 0 | 0 |
| 75 | Lock n' Chase ~ Lock 'n' Chase (World).gb | `0d6c56da2fdb6b27d388912604ad97c2f71729604a075d76c1fcd923f29e6915` | PASS | PASS | 0 | 0 |
| 76 | Magic Knight Rayearth (Japan) (SGB Enhanced) [T-En by LIPEMCO! Translations v1.0].gb | `e51d36c8f4f62729f3e7184d09c2cafb3b49fb7c751d451ca3492d657f6a4860` | PASS | PASS | 0 | 0 |
| 77 | Mario's Picross (USA, Europe) (SGB Enhanced).gb | `0d479d68a4ac800ab9fde8b3db016af718c13a979163b3eb34b00af96550cd3e` | PASS | PASS | 0 | 0 |
| 78 | Maru's Mission (USA).gb | `2c45623446cf82896830712223079e9be5e79b3e5faf550c07f92f082bef419e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 79 | Mega Man - Dr. Wily's Revenge (USA).gb | `33d16365318411f063edd9100c79458aabb7ea71bb1873e30f38b93814f0ec6e` | PASS | PASS | 0 | 0 |
| 80 | Mega Man II (USA).gb | `be3fc7ab2d7eb79a9e2538b090bdecc2694740f3beda933f34cb1e4059b10a11` | PASS | PASS | 0 | 0 |
| 81 | Mega Man III (USA).gb | `7344a36fcfc8151098238529218762e44c5a1546fab7e7fd5d32927e06cbf5a8` | PASS | PASS | 0 | 0 |
| 82 | Mega Man IV (USA).gb | `4d980ca46a83cd127312dbc445ed1a83e97ed7a8026dce6fdd22a01b1895781b` | PASS | PASS | 0 | 0 |
| 83 | Mega Man V (USA) (SGB Enhanced).gb | `7a108770a7c1ad592b52d0c46d7ead422d0a20961abaafca3d40086e3f2f588f` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 84 | Mercenary Force (USA, Europe).gb | `302a7555c6cc066192f9bcf6b0d737dac38266fa3cbbc64a425213eb3a61bec5` | PASS | PASS | 0 | 0 |
| 85 | Metal Masters (USA).gb | `80eaf0d8804cafd349af92d1fa36500fafae1d5b9db78f0d5fefc47f74dfaf23` | PASS | PASS | 0 | 0 |
| 86 | Metroid II - Return of Samus (World).gb | `3080bcc2eb9965de463f5f4e02f0dabbb13b060e1654a18da8b50948c10af4a6` | PASS | PASS | 0 | 0 |
| 87 | Mickey Mouse - Magic Wands! (USA, Europe) (SGB Enhanced).gb | `bc14dac53de625535cc2825efa3d2399bf0c8c661f8a9417c4b97414a630cd0e` | PASS | PASS | 0 | 0 |
| 88 | Mickey's Dangerous Chase (USA).gb | `fedb0c8100987cb466c116a3ac3a6572675b6aa721a7a8930cec1ae39f677bc6` | PASS | PASS | 0 | 0 |
| 89 | Mole Mania (USA, Europe) (SGB Enhanced).gb | `1c8b436fa73bf7f7053858c3a75f8c3995f22d7b3fdc2f232f54984f1e0d8401` | PASS | PASS | 0 | 0 |
| 90 | Monster Max (Europe) (En,Fr,De,Es,It,Nl).gb | `e92df0ffe6a49c250d6dbd5a75600a1456e67acc7151d5b794cccb1befe3502b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 91 | Montezuma's Return! (Europe) (En,Fr,De,Es,It).gb | `8ce89a5eabb365bcf692db85cc74a69578184ba480dc4bf3579e48ed4165eea4` | PASS | PASS | 0 | 0 |
| 92 | Motocross Maniacs (USA).gb | `abc725f10251ae954a23c46b7e33b101bc52203fed4ffad49018858d82361964` | PASS | PASS | 0 | 0 |
| 93 | Mystical Ninja Starring Goemon (USA) (SGB Enhanced).gb | `220915c980318a194273d11d7a22836734ae6365ea2d8658956c3be374fc89f0` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 94 | Nemesis (USA).gb | `58c4da647070388c9e77ddf1a0fce6777c63ff96efcd804d0917f555c3e02369` | PASS | PASS | 0 | 0 |
| 95 | Nemesis II - The Return of the Hero (Europe).gb | `89fe8f0c84f938abc996e160e4820a9958c01191fd0868aacd439b3c93f51849` | PASS | PASS | 0 | 0 |
| 96 | Ninja Boy (USA, Europe).gb | `f513d07ace08618cb2d8a39471b617982f23e0b4f7814a62809b9969ff41635b` | PASS | PASS | 0 | 0 |
| 97 | Ninja Boy 2 (USA, Europe).gb | `722489acda14eb58e0abccdb9138683edd6c0ac49b49989eb18101b234bddee9` | PASS | PASS | 0 | 0 |
| 98 | Ninja Gaiden Shadow (USA).gb | `efc3b14064153fd16b690034c078188d7d1f424ad210b585aaa4e7b0f7f171ee` | PASS | PASS | 0 | 0 |
| 99 | Ninja Taro (USA).gb | `58ce4e32820b1313d86c96555abcc53220c9c221ae785338b0ebcf360eb5aaa7` | PASS | PASS | 0 | 0 |
| 100 | Noobow (Japan) [T-En by Stardust Crusaders v1.00].gb | `1512bff638d672206d4b359861c899ea5057a6e1f25f99f7ec768c04441e82c2` | PASS | PASS | 0 | 0 |
| 101 | Operation C (USA).gb | `0b6670e44cc2edc6fbf32fc78f499e774cf0802019480f2bf7bdb836ee15c433` | PASS | PASS | 0 | 0 |
| 102 | Out of Gas (USA).gb | `efcce0d4264fbfff4b1b3a0843a681194b2d7a597e842d2895c2eadcfc6998c3` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 103 | Painter Momopie (Japan) [T-En by Stardust Crusaders v1.00].gb | `0b76ecaa496c3d2bb893bd5004b90b81b9b0d4c7297ee604934fadbab16f2799` | PASS | PASS | 0 | 0 |
| 104 | Parodius (Europe).gb | `3bcf1b2fe43907d96e58b9aca893a9124bfb3c35774926279f9368a975665086` | PASS | PASS | 0 | 0 |
| 105 | Penguin Wars (USA).gb | `4d435dd6008cd2a7b7a4343bee188a717eedebec1acc98eefedd0a71ed1e6ab3` | PASS | PASS | 0 | 0 |
| 106 | Picross 2 (Japan) (SGB Enhanced) [T-En by Zed v1.0].gb | `cf16c7b52f07c9318af4e19b92a22b0f0491d7eb4dc1b96460933e73579d1f78` | PASS | PASS | 0 | 0 |
| 107 | Pinball - Revenge of the 'Gator (USA, Europe).gb | `d84a2382b358d83a0891d40b2de65494f060d8be1a048d5aa8721282218b04b6` | PASS | PASS | 0 | 0 |
| 108 | Pocket Bomberman (Europe) (SGB Enhanced).gb | `401b65fbdcf5228ff63ae1d7578d7eb25db8b20fc8f74061ab927c9a5eb8f4f6` | PASS | PASS | 0 | 0 |
| 109 | Pokemon - Blue Version (USA, Europe) (SGB Enhanced).gb | `2a951313c2640e8c2cb21f25d1db019ae6245d9c7121f754fa61afd7bee6452d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 110 | Pokemon - Red Version (USA, Europe) (SGB Enhanced).gb | `5ca7ba01642a3b27b0cc0b5349b52792795b62d3ed977e98a09390659af96b7b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 111 | Pokemon - Yellow Version - Special Pikachu Edition (USA, Europe) (CGB+SGB Enhanced).gb | `8cbaa499397e4f1a679c992ea9382a2dd7942ab398b48c19829c2d9529de47bf` | PASS | PASS | 0 | 0 |
| 112 | Pop'n TwinBee (Europe).gb | `cfff247d91c3c448d3588a5c5fc3ee4c19b0031e45679022bdbdadae6d545802` | PASS | PASS | 0 | 0 |
| 113 | Q Billion (USA).gb | `4e624ad741077f574c1d0b57cbc45171ed4ca9f23fa89dfd8f282897aa53ab9a` | PASS | PASS | 0 | 0 |
| 114 | Quarth (USA, Europe).gb | `7d8e122f6f70f6ca49521f2c24fd987e91f621977da2912702285735438be901` | PASS | PASS | 0 | 0 |
| 115 | R-Type (USA, Europe).gb | `8cebc4b128b79dd1b53a5b5a99450bb2783b86840ec61b22e70245dd6df8c39b` | PASS | PASS | 0 | 0 |
| 116 | R-Type II (Europe).gb | `2b059983d79efc5a4f77b41a4efbad68c65ae259715dc008f20a3c11226a943b` | PASS | PASS | 0 | 0 |
| 117 | Rolan's Curse (USA).gb | `e3d0b1ddea8b4ada14c3bb5e990171e6b2e26935d9dbc15e5de90fb5f7f9595d` | PASS | PASS | 0 | 0 |
| 118 | Rolan's Curse II (USA).gb | `cf3f8f41498cdd32f5b3ee0cdccde1901b073798f3edac1a7d9ccc0141cb16be` | PASS | PASS | 0 | 0 |
| 119 | Skate or Die - Bad 'N Rad (USA).gb | `415a508f65b0a9ac2e060c973291a7f27b90de6dda8e172a2f0a11d12ad9abed` | PASS | PASS | 0 | 0 |
| 120 | SolarStriker (World).gb | `fece5b09e599c1f8116602fcabd558cc8dbbfe1c6c253853c5e871b0d732c11c` | PASS | PASS | 0 | 0 |
| 121 | Solomon's Club (USA).gb | `b876faa05d3fa8c9e6d2812a7e17cbc8be83463e1d1536f13e9719ba0e7108b5` | PASS | PASS | 0 | 0 |
| 122 | Spanky's Quest (USA).gb | `6ffe31b21d429801b8e5a460e58bd857e41aef888d19297fc558cf25def0d10d` | PASS | PASS | 0 | 0 |
| 123 | Spud's Adventure (USA).gb | `966883149824ad2542a03a6402278d1397cdf0cbc0a7ba8410265410426ebfb9` | PASS | PASS | 0 | 0 |
| 124 | Super Mario Land (World) (Rev 1).gb | `49fbd2f61f953d5ef28cab73e357e524c3009ad19fcf30f6a9ee0ae273be41dc` | PASS | PASS | 0 | 0 |
| 125 | Super Mario Land 2 - 6 Golden Coins (USA, Europe) (Rev 2).gb | `42045a1642f77b568534ab85b9db93c8a33d2b95c38ae84c987f497e8d52f97f` | PASS | PASS | 0 | 0 |
| 126 | Super R.C. Pro-Am (USA, Europe).gb | `e1517cc2d44bbcde58ea547cc4a777b475b1ddd0770fe231e2c3c5331cf0d19e` | PASS | PASS | 0 | 0 |
| 127 | Sword of Hope II, The (USA).gb | `33c8a29f6677dafbc4b1f2ec41c5760acd67c1b86f0536ec178a7fc543ba7472` | PASS | PASS | 0 | 0 |
| 128 | Sword of Hope, The (USA).gb | `3e7a15c930db627b82b83f1e2a499436b0419e4d05b85bdfeb2a475e6a07c9b1` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 129 | Tail 'Gator (USA, Europe).gb | `351a3b24efa68f60009bc7e05d554034c8dc3d360d51d7399c80e65370899679` | PASS | PASS | 0 | 0 |
| 130 | Teenage Mutant Ninja Turtles - Fall of the Foot Clan (USA).gb | `f4ef2ca5506f493f48833c16dff5eaa2b18ba488c352ed5bc03059d150e46620` | PASS | PASS | 0 | 0 |
| 131 | Teenage Mutant Ninja Turtles II - Back from the Sewers (USA).gb | `b2588721a1a298cfbd1f2fca465ac70f0b2aa488fab8eed1b7f49cac592ac438` | PASS | PASS | 0 | 0 |
| 132 | Teenage Mutant Ninja Turtles III - Radical Rescue (USA).gb | `95c804c1a851b502c15a3418eef75e491aec9371e2fb2a34e4aaa27b37e02023` | PASS | PASS | 0 | 0 |
| 133 | Tennis (World).gb | `cdcb6ba23ea2c32a2af47abb267d8bd065a8bc10777b435de6a9be421e5bf919` | PASS | PASS | 0 | 0 |
| 134 | Tetris (World) (Rev 1).gb | `0d6535aef23969c7e5af2b077acaddb4a445b3d0df7bf34c8acef07b51b015c3` | PASS | PASS | 0 | 0 |
| 135 | Tetris 2 (USA, Europe) (Rev 1) (SGB Enhanced).gb | `7a92487f8bc463462cc1227dfb68ebed5b164e446efb4bdfed9b7062493d2b87` | PASS | PASS | 0 | 0 |
| 136 | Tetris Attack (USA, Europe) (Rev 1) (SGB Enhanced).gb | `252e9981ba15054b5b8e2eeab22ccbae7ac3cbe9d7cd7a895c75fb35054717f9` | PASS | PASS | 0 | 0 |
| 137 | Tetris Blast (USA, Europe) (SGB Enhanced).gb | `6c687144a84157e13a6eee2ff2a587d387155f9a00289ebdb1dc4dd2f7039ded` | PASS | PASS | 0 | 0 |
| 138 | Tiny Toon Adventures - Babs' Big Break (USA, Europe).gb | `20a351a423108cb61528d22d3dc8314c66603332bf5c6e0b89190ec460a6af30` | PASS | PASS | 0 | 0 |
| 139 | Tiny Toon Adventures 2 - Montana's Movie Madness (USA, Europe).gb | `379f9034b2702f06247e1dd4a6e21d51a76aff84d12ff851e4e962b105094d10` | PASS | PASS | 0 | 0 |
| 140 | Trax (USA, Europe).gb | `c471c9fe936e59389fffb346e489781efdfad67cd7e0ce4ddcf4d8aa55e6061d` | PASS | PASS | 0 | 0 |
| 141 | Trip World (Europe).gb | `1edb7f324fa5fd5d3a677e5aa4a7a64d702669fabe0c96a62f34322eda953ad6` | PASS | PASS | 0 | 0 |
| 142 | Vattle Giuce (Japan).gb | `27dd4ea8685c5fa48ad69d44f8eb980b13dc3074e1b573c542195a777ce4ef9e` | PASS | PASS | 0 | 0 |
| 143 | Wario Blast Featuring Bomberman! (USA, Europe) (SGB Enhanced).gb | `1af2d4b29552fb2cf141955e1d77f8dd99e856b1f04fbff5240d5a1c3c2c41bf` | PASS | PASS | 0 | 0 |
| 144 | Wario Land - Super Mario Land 3 (World).gb | `ac1682f17abcf590311a233289ee325214c2d71ab3a5aa175004002d85075e56` | PASS | PASS | 0 | 0 |
| 145 | Wario Land II (USA, Europe) (SGB Enhanced).gb | `e95a791b521c23792a3eecdaed73dfbcc98938980223796e6d2bbdf64f0fc63d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 146 | Wave Race (USA, Europe).gb | `5c11041f10b7ee96d433ef167dcb331acbf92deece796cdc10eb30ab7da1efee` | PASS | PASS | 0 | 0 |
| 147 | World Heroes 2 Jet (USA, Europe) (SGB Enhanced).gb | `03e6c6bcd5c9942a7fd30917c70524f961e152bdd3b4e70bf1fd9f012635c065` | PASS | PASS | 0 | 0 |
| 148 | X (Japan) [T-En by Anthropogon v0.9].gb | `f84bb359e21da7f9c5256c74267cc7bcc2f11f6d891d6a4c0c32411698ced6a8` | PASS | PASS | 0 | 0 |
| 149 | Yoshi (USA).gb | `a41d3ab34e91fccdf6b4e3a203dbf606d1097b702039fdf2f252cb18c4c9f925` | PASS | PASS | 0 | 0 |
| 150 | Yoshi's Cookie (USA, Europe).gb | `fb29a19cae1b04bf0f3e20e9f9853d62a5b3bf536c8aece32943442d5bb0a049` | PASS | PASS | 0 | 0 |
| 151 | 10-Pin Bowling (Prototype).gb | `2920c755dea482c7e465cce62ee54ccdc103181b18a867fac289d0cd68b5d262` | PASS | PASS | 0 | 0 |
| 152 | 4 in 1 (EU).gb | `45e6fe936bd4b003acc5a2164be4624081e4fe8065bd19a66145f392a90c5845` | PASS | PASS | 0 | 0 |
| 153 | 4 in 1 (TW).gb | `559b3c17b33687dea36ff30920fdb7283653d4661d63e85050884e7af4a78006` | PASS | PASS | 0 | 0 |
| 154 | 4-in-1 Fun Pak (NA).gb | `da5eb5a56ab97f7b6779fa70b894cb94abf351aaf0c9430bd775156528a334a0` | PASS | PASS | 0 | 0 |
| 155 | 4-in-1 Fun Pak - Volume II (NA).gb | `d16375478a455270b758eb61f9c9fb380fbf5187e32a8fe3fc93ba4f4a330959` | PASS | PASS | 0 | 0 |
| 156 | 8-in-1 (TW).gb | `d44b51ac50df3c1d5e71be88604b777fe17154612e7b1a57f2478e0c8980d3b4` | PASS | PASS | 0 | 0 |
| 157 | A-mazing Tater (NA).gb | `52ee7edb02d42bfc7a9a5a52df082424cd8d9b3cbd2aa47fc84bd32f79cd059a` | PASS | PASS | 0 | 0 |
| 158 | Addams Family, The (NA).gb | `f267738e785f43a09c92511bcbb7f16d2e8acbe43b36f75bee35ff3fb0c21621` | PASS | PASS | 0 | 0 |
| 159 | Addams Family, The - Pugsley's Scavenger Hunt (NA).gb | `18746d4607424feca05aee056c3ed5f840195c792409881e9145d4bd96800dbd` | PASS | PASS | 0 | 0 |
| 160 | Adventure Island (NA).gb | `7771919d5f5a114fb8685345eab290be22e99c59d8798ed9c5f29e3079c11c56` | PASS | PASS | 0 | 0 |
| 161 | Adventure Island II - Aliens in Paradise (NA).gb | `bbb38ee1e9877404dd999ef7067aa238a1039ca603b987f8adeff4488e318331` | PASS | PASS | 0 | 0 |
| 162 | Adventures of Lolo (EU).gb | `4c156c4d826b9cba5741feb621de60c6294adb36553fc43971794bd2a4ffb34a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 163 | Adventures of Pinocchio, The (Prototype).gb | `50c3a2193005c9134699ab00de16510fb946db10cdbc33bfacd8a3132926b72e` | PASS | PASS | 0 | 0 |
| 164 | Adventures of Rocky and Bullwinkle and Friends, The (NA).gb | `cd3601b3c09371694940f9cd8d32f033c9e5c92146e3d8009e50710c78532291` | PASS | PASS | 0 | 0 |
| 165 | After Burst (JP).gb | `c7e2c34315b6186608a2fb9468bafe448def49824fe5ecb868fe6a316455ca69` | PASS | PASS | 0 | 0 |
| 166 | Akumajou Dracula - Shikkoku Taru Zensoukyoku - Dark Night Prelude (JP).gb | `8e45c7d6b5498d4048653e92b2a792bb2eea00b2897a7711fb7be1b6bed0534f` | PASS | PASS | 0 | 0 |
| 167 | Akumajou Special - Boku Dracula-kun (JP).gb | `6a4f52d2860848faa055423be20daad9fb196f65ea96c2a77ed12468a994c327` | PASS | PASS | 0 | 0 |
| 168 | Aladdin (NA).gb | `4940bf228fb2095daa6b382d84ebd0cf05cd81fc2e6e5244a03ab458593e53f5` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 169 | Alfred Chicken (NA).gb | `944df9d20c715099ef6bf0e418d928684b284d4a4562391a661a7978fa7f5417` | PASS | PASS | 0 | 0 |
| 170 | Alien 3 (NA).gb | `4790f55d0917f4418c63d29c5c528362b1c7ae39546f6fc3ae94e867d1e9f270` | PASS | PASS | 0 | 0 |
| 171 | Alien Olympics (EU).gb | `073f82f8bf4ab9d15569b5a7a4aa152351c177b9072a9481563b26562215f55b` | PASS | PASS | 0 | 0 |
| 172 | Alien vs. Predator - The Last of His Clan (NA).gb | `e1a71b44a1c5dcacfe90e76907766fd48518482950531bee34208114d4a03e53` | PASS | PASS | 0 | 0 |
| 173 | All-Star Baseball '99 (NA).gb | `04c5507efe0beb40ea1a887538bd8a04acc70622bf9ef800951a71f4804c9cbc` | PASS | PASS | 0 | 0 |
| 174 | Alleyway (NA).gb | `ed8070e011713527bdc03e2b9cec9f9c4a7e3aaa00e57e8786a186b265da1bb2` | PASS | PASS | 0 | 0 |
| 175 | Altered Space - A 3-D Alien Adventure (NA).gb | `4f6450321ee163d5fd8a942816b10af1ce41bbcad62185a550c97b16cac125a1` | PASS | PASS | 0 | 0 |
| 176 | Amazing Spider-Man, The (NA).gb | `a52b036d637b59950749de679208785480b8ad2d5e95c0ea2a6f638750cc645e` | PASS | PASS | 0 | 0 |
| 177 | Amida (JP).gb | `c4eb652e47d458b8faba7fd753a3eff8e875658f2b4cee0ae6194dc8cb0783e7` | PASS | PASS | 0 | 0 |
| 178 | Animaniacs (NA).gb | `4d2cca30eb8804ed6fffa07da2dea1992ff1ce12bded2195d05cf912b879b951` | PASS | PASS | 0 | 0 |
| 179 | Another Bible (English Translated by Aeon Genesis, Rev 1.01).gb | `7a2a524b34880ee6c69c6824ba8ff13a45f6905414ae5125fbe17261728f5363` | PASS | PASS | 0 | 0 |
| 180 | Arcade Classic No. 1 - Asteroids - Missile Command (NA).gb | `194f70c0df1d1f2936869af889344f4464abf92e48ad3c5c99f18ce14f7d9513` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 181 | Arcade Classic No. 2 - Centipede - Millipede (NA).gb | `7cebe1e446c56061f71e94b99cf6dfb7267cac0e21cb37b0f9a8118d5a127eb0` | PASS | PASS | 0 | 0 |
| 182 | Arcade Classic No. 3 - Galaga - Galaxian (NA).gb | `5775aba89eea82bb2a3095e8590e7c552e458c93b6403dd985e3b3e646f190ab` | PASS | PASS | 0 | 0 |
| 183 | Arcade Classic No. 4 - Defender - Joust (NA).gb | `abc01ace274760d0a963cf01b8e5d2d220dc971fd72ce252e1897aeab9b9aa41` | PASS | PASS | 0 | 0 |
| 184 | Arcade Classics - Super Breakout - Battlezone (NA).gb | `23b432a52aefcca6731fccace793f58ee5cac030b27ad18ac8d354430a388f01` | PASS | PASS | 0 | 0 |
| 185 | Asmik-kun World 2 (JP).gb | `edcd7350a4b716e023d4e709a7ebef1d573d8b4012ea40dfd0ec8d9be31d1da5` | PASS | PASS | 0 | 0 |
| 186 | Asterix & Obelix (EU).gb | `ec7ee66c72c1c13a7f655932aaa7a37d1d355e3eee0c849cd8e57e9150dcf1ca` | PASS | PASS | 0 | 0 |
| 187 | Asterix (EU).gb | `d735648ef98d982a982c61ecf0e4e7e229701ecaee66898a452b409b8fd398c8` | PASS | PASS | 0 | 0 |
| 188 | Asteroids (NA).gb | `b34d96392f38b6b7c5462ce166f26e5c42f356dff6cff74ef9ac3e940ad7c6de` | PASS | PASS | 0 | 0 |
| 189 | Attack of the Killer Tomatoes (NA).gb | `ac3656cb5b86c13ad67a486d11d21643fdec306500d989fbd770b5939bab22f0` | PASS | PASS | 0 | 0 |
| 190 | Ayakashi no Shiro (English Translated by KingMike's Translations, Rev 1.1b).gb | `14ce6f215fa5b69a2a037f43ff5bfdd50c0c7d2e1d20ba07a49d5f22969a1571` | PASS | PASS | 0 | 0 |
| 191 | Baby's Day Out (Prototype).gb | `841d20e35f9bd1befaecb475f0e05ccba7b3573308800aeaec9d9ee7ed9e3d03` | PASS | PASS | 0 | 0 |
| 192 | Banishing Racer (English Translated by Stardust Crusaders).gb | `e41ad0da661d89f212a375d31763f926221b09a33595d1f78888a352d9df5691` | PASS | PASS | 0 | 0 |
| 193 | Barbie - Game Girl (NA).gb | `c71663c9172c69b3daded65aaaa3735d1f50379a471af345e8421a6a6c9aaa98` | PASS | PASS | 0 | 0 |
| 194 | Bart Simpson's Escape from Camp Deadly (NA).gb | `86e5b7037d7c61248adfdc316d61b5c58fe46c5d3fe376bcdfeda9d6538b197d` | PASS | PASS | 0 | 0 |
| 195 | Baseball (NA).gb | `debc4ac9d7587166f4754d99955c8ed8c5ae014bb10e91764fe9e632cdbcb3fc` | PASS | PASS | 0 | 0 |
| 196 | Bases Loaded (NA).gb | `0eedbdd6530f30adcc8ee88b32e852b7983de8bba8122ddd2c1adaf2805a454c` | PASS | PASS | 0 | 0 |
| 197 | Batman - The Animated Series (NA).gb | `9ac1f4a299d32ba21cf65f67ab210afeb4c629adbd8e5779f76b6667ca3a0a4a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 198 | Batman Forever (NA).gb | `442d94316cf031ea096ea1f7df59ac2091844c1c1068616d17306db819bd3d10` | PASS | PASS | 0 | 0 |
| 199 | Battle Bull (NA).gb | `a084a625e83ebc029e3b9b0737c6a25d768b3535b110e9fbaeb5d07816247637` | PASS | PASS | 0 | 0 |
| 200 | Battle City (JP).gb | `c38fc7e54ed27bd82c9829a6535f5be0d2ff81822863ab9c088bf345ab01b734` | PASS | PASS | 0 | 0 |
| 201 | Battle Crusher (JP).gb | `2eb0708771791f2e126bd97e672a365c70c3d7064ecc391433545352133dad60` | PASS | PASS | 0 | 0 |
| 202 | Battle Dodge Ball (JP).gb | `ef24d0ddd2388fdc56096c14b460c5e0f6b26c13ef014a46bfee1cb6220d594b` | PASS | PASS | 0 | 0 |
| 203 | Battle of Kingdom (English Translated by Stardust Crusaders).gb | `7b5bdbc3e7ba3517b9b48ce321bf41d3f92583d37eae0340f7429343c51b0966` | PASS | PASS | 0 | 0 |
| 204 | Battle of Olympus, The (EU).gb | `ea30dd015164e6895547d518a96cee60a17767f985b68c50d07ca560c80956ae` | PASS | PASS | 0 | 0 |
| 205 | Battle Pingpong (JP).gb | `5afbb7354d04c7e3b72fc5545944169ac2a68b09b188c841bfa0828bc907f0fe` | PASS | PASS | 0 | 0 |
| 206 | Battleship (NA).gb | `5be274d1557bfc6d43ea42a15f15a6b160d135528c534b5bdc6725ce5e03dd97` | PASS | PASS | 0 | 0 |
| 207 | Battletoads (NA).gb | `dfa8ec0354c2c364398686cac91545dd2729ab4e0784e6f0b3a23cfe2f7d253b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 208 | Battletoads - Double Dragon (NA).gb | `c73c9b1e749c8061ebb8fd698fa4c370fb92307b3d2834ea23e97e144998ddc9` | PASS | PASS | 0 | 0 |
| 209 | Battletoads in Ragnarok's World (NA).gb | `e10716e26a1b4edddc8c8fbf24cdad4decd054e555c77a6c0cd64fe283fa2287` | PASS | PASS | 0 | 0 |
| 210 | Beavis and Butt-Head (NA).gb | `42c802fea69d8dd54b9bc108315c3710694ace974c170194e11e3d9c8da4ca7e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 211 | Beethoven (EU).gb | `a74bf8700c6a10c110c7f25093682fdefa5b8483e6b4a18e085888e8a57d4707` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 212 | Beetlejuice (NA).gb | `436918dc75ffe606f458206caad6c063369ecbf650afcf96499eb98b2b85a72f` | PASS | PASS | 0 | 0 |
| 213 | Best of the Best - Championship Karate (NA).gb | `f4d41cbd0361c21c9279d4123559e2edc0ec11e328ce19fa88a01231d0c1e319` | PASS | PASS | 0 | 0 |
| 214 | Bill & Ted's Excellent Game Boy Adventure - A Bogus Journey! (NA).gb | `0e825ec2c23a16fac1f33cdfd7402f218e3813961e95ddb4ca9fed19bfd79d04` | PASS | PASS | 0 | 0 |
| 215 | Bill Elliott's NASCAR Fast Tracks (NA).gb | `378435aa66290a4d8a930e000eddf08dcb7b00fd36341991b0abedc488bb8c5d` | PASS | PASS | 0 | 0 |
| 216 | Binary Monsters II - Adventure of Hell (TW).gb | `e5b57850ce8ef5609cc13b94ff4bfdcd969bcc1e4d6cf734f7c74fc61a22ad02` | FAIL | FAIL | -5 | -5 |
| 217 | Bionic Battler (NA).gb | `1c2d52e275995e7760cc33d0d222a2e1e39765947a152be9987b7e6a3baa7bac` | PASS | PASS | 0 | 0 |
| 218 | Bishoujo Senshi Sailor Moon (English Translated by EsperKnight and Some Good Shit Translations, Rev 0.95).gb | `9a4d4549328d7684ca54526c0b3daa52e230a74bede38c0e58a3a9ad1c0b38b6` | PASS | PASS | 0 | 0 |
| 219 | Black Bass - Lure Fishing (NA).gb | `78671925d59738101c1fb4edf0e0f59787ed668fb321e1fb648c390ffafcde0a` | PASS | PASS | 0 | 0 |
| 220 | Blade Warrior (Prototype).gb | `30f7faf0b57b8fd86a6e956d4813844758af261ad9d3a3f9b8fbd453fe5dac06` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 221 | Blades of Steel (NA).gb | `9338af642104f7f286687b2e6e55759917c0db35bc89ef398a92c18570bff681` | PASS | PASS | 0 | 0 |
| 222 | Block Kuzushi GB (English Translated by PentarouZero).gb | `5dad92fcada9b27a44f3f806266dc272a5cf5fe11b7afdf8685d7af98f277fab` | PASS | PASS | 0 | 0 |
| 223 | Blodia (JP).gb | `907b9a2b490deee62dc03a94dd56959f6a205fc0e64a22e779855b5ba868895d` | PASS | PASS | 0 | 0 |
| 224 | Blues Brothers, The (NA).gb | `04aeb80ff35bd863c3922ad9b8cac7ee379e78feac4ce3cef2d58ccca142fc03` | PASS | PASS | 0 | 0 |
| 225 | Blues Brothers, The - Jukebox Adventure (EU).gb | `7053a5057c6360f3797a8050874e7990df24db042197c594ddfb1b069876adcd` | PASS | PASS | 0 | 0 |
| 226 | Bo Jackson - Two Games in One (NA).gb | `9053443a6c786a54bebc2fa9c10acd3875887134c953e5bdf0a07dc554721fb6` | PASS | PASS | 0 | 0 |
| 227 | Bobby's World (Prototype).gb | `b638b3b4e2a43e6e8d4f84a3602e1c300eb908bcc0fb6d68adeb351efccc9c19` | PASS | PASS | 0 | 0 |
| 228 | Boggle Plus (NA).gb | `195f5a9e97bfec6f071bfd6b82a39ffa25185b687a26a1f2937f9718c4d4d16e` | PASS | PASS | 0 | 0 |
| 229 | Bomb Jack (EU).gb | `beca58b71a27884d2c2820da0c7eb806fa945b2fab66da271588281e03153900` | PASS | PASS | 0 | 0 |
| 230 | Bomberman GB (JP).gb | `6d5de1b94660ab41ae82e4130ddb3df44761579a30c7161615a58b2380b20364` | PASS | PASS | 0 | 0 |
| 231 | Bomberman GB (NA).gb | `16d6a4650566ede0ec9e3e23a85544737faab4154d6381668e8547047340eee6` | PASS | PASS | 0 | 0 |
| 232 | Bomberman GB 3 (English Translated by MakoKnight and Duke Serkol).gb | `906f7fe139f7fe69b12934954bb8072a15cdf3a9522134aa69e156f0a8a01b7b` | PASS | PASS | 0 | 0 |
| 233 | Bonk's Adventure (NA).gb | `6081309e7f5b63e4f6694965060c68baf82a775eb18e667c2c89898096e6e3d8` | PASS | PASS | 0 | 0 |
| 234 | Bonk's Revenge (NA).gb | `90b0621aa5579f969a61d99a782545aa23381050824e284c527001e7fa9bae57` | PASS | PASS | 0 | 0 |
| 235 | Boomer's Adventure in Asmik World (NA).gb | `6ac93cc5186a2e92e13260fd61951c1b28f0df2278b9003b2bcb1ddcbf51543c` | PASS | PASS | 0 | 0 |
| 236 | Boulder Dash (EU).gb | `3392d98b440bd9eb13a41b5ea374b83f061ba921311fd75fec16d86eb6d2e735` | PASS | PASS | 0 | 0 |
| 237 | Brain Bender (NA).gb | `49b9422befab1a9fd42cbce25db82a49a59ca2862f9dd903e326dee4e04278cd` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 238 | Brain Drain (NA).gb | `c2fdb7f5887132d1d5ba4081f1332d347089dd73bf1e30a47af21bacc314e601` | PASS | PASS | 0 | 0 |
| 239 | Bram Stoker's Dracula (NA).gb | `b164bafab4da7f92a33a2cdfce706b35407f3aa0ac379cd770fe2f78447bdf7a` | PASS | PASS | 0 | 0 |
| 240 | BreakThru! (NA).gb | `fccffd68702a3eaaab6ca41652174fa8b9f66e94ee630307af011b8b30ad8846` | PASS | PASS | 0 | 0 |
| 241 | Bubble Bobble (NA).gb | `c5ddbb08e8509633853346c5f35850cc3abe5afaabb0d0ee294b40e804253b7f` | PASS | PASS | 0 | 0 |
| 242 | Bubble Bobble, Part 2 (NA).gb | `29f17b604be580c0132a6d0bd7a966c82930069ca82f83798c955d532c6b4694` | PASS | PASS | 0 | 0 |
| 243 | Bubsy II (NA).gb | `1499fe6fe4ab1e57ba928ad962334f44e3b04828188f8ec718baebe617c41b6c` | PASS | PASS | 0 | 0 |
| 244 | Bung's Math Test (NA).gb | `157a77addfcd9a4f8b4698edd4370b55c09660988a7d3161168e1682250ad4f4` | PASS | PASS | 0 | 0 |
| 245 | Burai Fighter Deluxe (NA).gb | `704c24466e0f92e280073af3191dae54b842a8736281c697f8c9d1f35f91b065` | PASS | PASS | 0 | 0 |
| 246 | BurgerTime Deluxe (NA).gb | `2f4254faaa4bda89486c4820c601917cd034c7965eae075ba81acef4295fa8bd` | PASS | PASS | 0 | 0 |
| 247 | Burning Paper (JP).gb | `27c799b6c9c05700f90d14b124f22fd315156e7b4f605e65707b0516813aed01` | PASS | PASS | 0 | 0 |
| 248 | Bust-a-Move 2 - Arcade Edition (NA).gb | `ebb1f595136c3954bb6797505af09693c438ea7afff1bba4f1d47093e226698c` | PASS | PASS | 0 | 0 |
| 249 | Bust-a-Move 3 DX (EU).gb | `d37f4baa6d1857606c5bd8569d6f013026509caf326766ce6908d8fd19eae238` | PASS | PASS | 0 | 0 |
| 250 | Buster Bros. (NA).gb | `2223993b7a91a5f2ccca1f43652df0062528e3fb37128f61a0ec8a779bcf65a1` | PASS | PASS | 0 | 0 |
| 251 | Caesars Palace (NA, Rev 1).gb | `b8c8fd4686feb98f078b88a1eb5d821f1a2675de615764d918b90f97e73dd573` | PASS | PASS | 0 | 0 |
| 252 | Caihong Zhanshi - Rainbow Prince (TW).gb | `30cfb169e5850f1fd05cc510fff81a776fb0d1af5bc3ed04347a932e7ade1498` | PASS | PASS | 0 | 0 |
| 253 | Captain America and the Avengers (NA).gb | `f0b147eb3429b1b480424a31eb2d800b5676d01a701b494b2c9e9d2de63d31c5` | PASS | PASS | 0 | 0 |
| 254 | Card Game (JP).gb | `d503761effa6003f5e287f742791b8ba1afc284af56cba4ba16eab5dae58b6b9` | PASS | PASS | 0 | 0 |
| 255 | Casino FunPak (NA).gb | `11d783fdcdfe0b55886df714abc3fed8e6faa43087cd767ec63176616b852a3f` | PASS | PASS | 0 | 0 |
| 256 | Casper (NA).gb | `1bedb523a9612d48adafe8d70c88408f35e1fc84d0e70031649f3d113d5d9d09` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 257 | Castelian (NA).gb | `0d1230db8d3a634934cb244d1d6a138865a60956667c539f0fbe583581266db3` | PASS | PASS | 0 | 0 |
| 258 | Castle Quest (EU).gb | `49049b9e39327ec27a79374835c50700b8dac9359e1f2cec435816690b04483d` | PASS | PASS | 0 | 0 |
| 259 | Centipede (NA).gb | `c49c7a57c8aeec50f7ca3b736738921657ec0fdd50313fd975cced132490ee30` | PASS | PASS | 0 | 0 |
| 260 | Chachamaru Panic (JP).gb | `4aac991cb5cbbb74a3a10cfdab14af9158b86d4fce8b39e9b8f8e6713b75e9f6` | PASS | PASS | 0 | 0 |
| 261 | Championship Pool (NA).gb | `38ea56a045656b94e691ae16175d6b826228a6edd335e0d95307277e0e488f68` | PASS | PASS | 0 | 0 |
| 262 | Chase H.Q. (NA).gb | `4424900339aad0514538250aaea1d407869dad2b0df7310b8ce778de8c35c5c3` | PASS | PASS | 0 | 0 |
| 263 | Chessmaster, The (NA, Rev 1).gb | `0a44d1f127436d73fc2f64201da0e0fd40793a414e533bba0a08e02dfb51cb10` | PASS | PASS | 0 | 0 |
| 264 | Chiki Chiki Machine Mou Race (JP).gb | `ec578005083f99a09a41ff1c9a67bd528ec953c0387e8571c2e6a3cea01aabe2` | PASS | PASS | 0 | 0 |
| 265 | Chiki Chiki Tengoku (JP).gb | `2eb1ab19a19e688ebc047497922b17218da3cb673084846999bd81a4dd73eba4` | PASS | PASS | 0 | 0 |
| 266 | Chikyuu Kaihou Gun ZAS (JP).gb | `8b5f5f3f615136b83a5f8b60ba5cf1ba32048dd0a6ddfa127c1ad3a024c7de5b` | PASS | PASS | 0 | 0 |
| 267 | Choplifter II - Rescue & Survive (NA).gb | `0b3aa116b78239191bc8ac07726b5600267f89e9d1312a08c8f7585db89b15a3` | PASS | PASS | 0 | 0 |
| 268 | Choplifter III (EU).gb | `b856963ecabcd23ded711bcddd548aa9684c08ee2c19e8f00e00d4dfe56a46bb` | PASS | PASS | 0 | 0 |
| 269 | Chuck Rock (NA).gb | `78bf19dad4d8221cece7b88d0b4a0363d4ce9338d55ba957b09f9bd20094df9d` | PASS | PASS | 0 | 0 |
| 270 | Cliffhanger (NA).gb | `b1f7be786b9a61277360c9a076e54e55fe6ee49a465c10593a6cd7c79711c58c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 271 | Collection Pocket (JP).gb | `feb6fd05bd3a5e88bad6f37e78245d0328d3465fd84e15011b2059de59396a08` | PASS | PASS | 0 | 0 |
| 272 | College Slam (NA).gb | `53199f624a81f566104c143b835ca648ee9bbccc2c10efa21a3f4b3f5b5e7ea7` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 273 | Cool Ball (NA).gb | `830e46d203dee9775b76849a3aa259b530e6bf5ea17cf8c79cc19549d61bce37` | PASS | PASS | 0 | 0 |
| 274 | Cool Hand (EU).gb | `c8f7bb7b1223b833917bb85702b94f08ec27ff9811a19c2837e6eb94ba5baeb2` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 275 | Cool Spot (NA).gb | `805c18920e01f4b5746827c201e9a88554f085a8c297ed45f119700fe54da52e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 276 | Cool World (NA).gb | `0d944d343c4a3deb6aee8e89af441e73fd5088fe13bdf9a9f17378a65ce54170` | PASS | PASS | 0 | 0 |
| 277 | Crayon Shin-chan - Ora to Shiro wa Otomodachi Da yo (JP).gb | `4fecb523b034023923e30440ebcffe502858e48c536301db0284d14db6f7d01e` | PASS | PASS | 0 | 0 |
| 278 | Crayon Shin-chan 2 - Ora to Wanpaku Gokko Dazo (JP).gb | `a5b5edaf38ae044add807f6dd997b80efbf807b01e1c36a1a499b6f298440344` | PASS | PASS | 0 | 0 |
| 279 | Crayon Shin-chan 4 - Ora no Itazura Daihenshin (JP).gb | `0f15d92687983f32520d53b7af240a24bbb4fbfa509240a5f3b62ac4e065dd58` | PASS | PASS | 0 | 0 |
| 280 | Crayon Shin-chan 6 (TW).gb | `a9101a684588d44a48cabc89de42fe4ef62296ba6026075d387c6f90ba156247` | PASS | PASS | 0 | 0 |
| 281 | Crystal Quest (NA).gb | `3c86f30b11442c93b011287310dfea0a9c23a182527d8447769226e52ef29d5e` | PASS | PASS | 0 | 0 |
| 282 | Cutthroat Island (NA).gb | `11991b6a9d19dc7eff45a78052648b298109a0ea57323890063f6a47d89ac04b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 283 | Cyraid (NA).gb | `d5a1c0e7af970859449c47fcc80a5f4dfa4f456b20fdfcd49e753ce46f2dc3da` | PASS | PASS | 0 | 0 |
| 284 | Daedalian Opus (NA).gb | `06d2f49483cf16f00580ba227d86174fdb9f72e555d9a9afea6aebcbfff012e4` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 285 | Daffy Duck (NA).gb | `704481030958e3c8fa1f8f1d0d9abad25a7ace5a88527bd1490f2ee6b245b5e3` | PASS | PASS | 0 | 0 |
| 286 | Daiku no Gen-san - Robot Teikoku no Yabou (JP).gb | `7277dc76fa75daf249f1257ee98dd86e5289fc801848ed0873032551bc6f59f5` | PASS | PASS | 0 | 0 |
| 287 | Daisenryaku (English Translated by Gaijin Productions).gb | `4c5b1a37c2cc849246152621f1a3c8c85a0db02b99c2278e2f8dff4c7c0ffea2` | PASS | PASS | 0 | 0 |
| 288 | Darkman (NA).gb | `b482f9a96a292dea1fcc94bdeae24b664a3222c9eb820795388aab274eebdaf0` | PASS | PASS | 0 | 0 |
| 289 | Days of Thunder (NA).gb | `1a62bbcaff8d12b752826472beac346e5fce9d8640f7ae23c6e390b79e55346d` | PASS | PASS | 0 | 0 |
| 290 | Death Track (Prototype).gb | `d784aa4113952bbcab74f223249b60fde98dbdba268599285659e73606e8502b` | PASS | PASS | 0 | 0 |
| 291 | Dennis the Menace (NA).gb | `b4c5297168cd1974a4e05d847dc6db1a35d32c4d665238a730089f9a750fab7c` | PASS | PASS | 0 | 0 |
| 292 | Desert Strike - Return to the Gulf (NA).gb | `93c392efb263474c3a40f0b71c131826aae0cf19f5ab58a5dd49e337486479c5` | PASS | PASS | 0 | 0 |
| 293 | Diablo (Prototype).gb | `60ac59a5b48b2dfb2b74af9a6fd8b642a57e0ddfa6f6a9a5bf09f9b006c4621c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 294 | Dick Tracy (NA).gb | `ec3127901f6a2b45bfa2274f7cf67590587df0d5cf4991d57cae3e14983ec94f` | PASS | PASS | 0 | 0 |
| 295 | Dig Dug (NA).gb | `2d8fb80ece07198260fb47b6a2e8d0097e2d6ca27fb21bc3c439f90d7880317d` | PASS | PASS | 0 | 0 |
| 296 | Dirty Racing (JP).gb | `5769b5cdea88b62a402baa2831230c5b6dddb085a9266e7c663fd569264992aa` | PASS | PASS | 0 | 0 |
| 297 | Dodge Boy (JP).gb | `4cb3c528165cd54351d2627537f51fee26784def057e70d4b22832f3148940d7` | PASS | PASS | 0 | 0 |
| 298 | Donkey Kong (NA, Rev 1).gb | `b490c89efe718633b07381def66ce0ed58a5075aabe40c6e644baf2b408a76f4` | PASS | PASS | 0 | 0 |
| 299 | Doomsayer - A Hero's Crusade (Prototype).gb | `5c8541e42a2c7887eedb4f4781dd3d349e90f523777dfeddb367676614fcde0e` | PASS | PASS | 0 | 0 |
| 300 | Doraemon Kart (English Translated by Magecraft Translations, Rev 1.01).gb | `2136a69cc910c371d8eb5ab0bd97a7a0a840b8348e6989ce0fb6c4df31370db0` | PASS | PASS | 0 | 0 |
| 301 | Double Dragon (NA).gb | `75f902ab8674c3cd379438fbd54cfe7e87ca3ddf9727679547261d1b77db720b` | PASS | PASS | 0 | 0 |
| 302 | Double Dragon 3 - The Arcade Game (NA).gb | `ba60449b8e57d1288e78a2cb69c6df46e1443cc611d139d27f4c5d5fad307fd3` | PASS | PASS | 0 | 0 |
| 303 | Double Dragon II (NA).gb | `21639689078496d4c2d000b120d493b69e7df603e5c2b5cd337974665e597878` | PASS | PASS | 0 | 0 |
| 304 | Double Dribble - 5 on 5 (NA).gb | `936df4d0f74620c784129259a22fc3216eea04f70c10cab6005457a0f681e313` | PASS | PASS | 0 | 0 |
| 305 | Dr. Franken 3 (Prototype).gb | `757696d637287ced78bd064428a62cf0f8d576906bdb9ec3cac9be1b7642c33b` | PASS | PASS | 0 | 0 |
| 306 | Dracula Densetsu (JP).gb | `5d8ba1f7cd9ee6cd14dca5132b651cf248e08ff7d4274c1d883fbaa5597309e5` | PASS | PASS | 0 | 0 |
| 307 | Dracula Densetsu II (JP).gb | `1e09b8dd7032db157a422d0b69cc6a384036a4ef560b08f5deed39a2fe0e21f8` | PASS | PASS | 0 | 0 |
| 308 | Dragon Ball Z - Gokuu Hishouden (English Translated by Kazetrigger).gb | `5f5dde069e0997ecb9f30fd4cff3189b712fdfdbbc4aff85bad3ba18ab82454b` | PASS | PASS | 0 | 0 |
| 309 | Dragon Ball Z 3 (TW).gb | `791810e74a5cf3668b16a253970d860859903401002317f73f9ad352c05c5838` | PASS | PASS | 0 | 0 |
| 310 | Dragon Slayer I (JP).gb | `d0755e591cfb24d31087f8be3773695c3615e932e74c404e8949846971cf277d` | PASS | PASS | 0 | 0 |
| 311 | Dragon's Lair - The Legend (NA).gb | `15fecc6e3d9f72e9cf3f5af7c1f034cc94a2007d29ea0a204976adcc0ff9a52e` | PASS | PASS | 0 | 0 |
| 312 | Druaga no Tou (JP).gb | `64d791cadae2500ddd7dfd3ebedc48a182fdc0e027f9bfd74c8ff65b56371dbf` | PASS | PASS | 0 | 0 |
| 313 | Dungeon Warrior (Prototype).gb | `372c25deaabe768ae8e65ce3b976f9ca7fda874cb8690ffbbd9f20d97e5ab16f` | PASS | PASS | 0 | 0 |
| 314 | Earthworm Jim (NA).gb | `a1fd5b594c20c6a8095865c963b26c10f92b706d209c8c50e98d98daf602b8b8` | PASS | PASS | 0 | 0 |
| 315 | Eclipse (Prototype).gb | `e3e5029b772bc8166f6ef4ebdddc835d3461c34bf56d3bcaf586e9c1e623e9e7` | PASS | PASS | 0 | 0 |
| 316 | Eddie's Puzzle Time (Prototype).gb | `3a9b5e7b6838b7d3594fd4327d4cdc7e515a720aa45e0ebe741a4860f8c3fc25` | PASS | PASS | 0 | 0 |
| 317 | Elevator Action (NA).gb | `95aa3f4ea3ed99633394490beac1a5bb2df09aafacb530bf1a26b102853154f5` | PASS | PASS | 0 | 0 |
| 318 | Elite Soccer (NA).gb | `72c229e40868c9e90580ef0a76e902d3150792bef313f57e6806bef57299d64b` | PASS | PASS | 0 | 0 |
| 319 | Exodus - Journey to the Promised Land (NA).gb | `b6dcde70ef6ff32ad96e45fa25bf77ba8bfcee763006669b195f4246cfb1b1fa` | PASS | PASS | 0 | 0 |
| 320 | Extra Bases (NA).gb | `9eee3454a1198c01c7adb9562507f2eb5791888c63885bea2e933948f66f6321` | PASS | PASS | 0 | 0 |
| 321 | F-15 Strike Eagle (NA).gb | `571e45610cae528b3c50304c42c946f307d71797fc2029e9ca1978045dd5186d` | PASS | PASS | 0 | 0 |
| 322 | F-15 Strike Eagle II (Prototype).gb | `209b12c6f6e9ba4e35f885486f142efd296d0550b0b3853eff0064606568d3e3` | PASS | PASS | 0 | 0 |
| 323 | F1 Pole Position (NA).gb | `333d1f46efb1582ea444950d6e820543fea445e907e597e921ccfd3e4e9304f8` | PASS | PASS | 0 | 0 |
| 324 | Famista 2 (JP).gb | `3cdcc66d4e25ecc7e737afa2b8f8994faffe09f3ae79aea4247cba326379800d` | PASS | PASS | 0 | 0 |
| 325 | Famista 3 (JP).gb | `ad8e99fdf0e7b3c7a24c8f4ffe12cd5a0a7730353318583cb7abbc039090241d` | PASS | PASS | 0 | 0 |
| 326 | Felix the Cat (NA).gb | `c67ce6fbb81f0509d48b022db5a2d39f35c76788218c36cc144bfcec3f986e17` | PASS | PASS | 0 | 0 |
| 327 | Ferrari Grand Prix Challenge (NA).gb | `db506cb639b6336bf17c993c597da3990398ec01e235e0d9236e9df87ab0439e` | PASS | PASS | 0 | 0 |
| 328 | Fidgetts, The (NA).gb | `88861da7b596cdb3fb718810588bd093b490f8dde5b3a2b7a7a79ff0110432ed` | PASS | PASS | 0 | 0 |
| 329 | FIFA - Road to World Cup '98 (EU, Rev 1).gb | `46bb9d0fdf07f4e5fedf785cb9fc1fd20345dd0f27c6ebed7c360f62acc9137d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 330 | FIFA International Soccer (NA).gb | `b3700adbc6dd4d3312e826c5e888e11e095a5ce14635540f8050e1c7e04cd953` | PASS | PASS | 0 | 0 |
| 331 | FIFA Soccer '96 (NA).gb | `f25984b31aebc9bfd56de3117211a27d7e1297ff3ac4478f110ac3326701d81d` | PASS | PASS | 0 | 0 |
| 332 | FIFA Soccer '97 (NA).gb | `6cdd81ddf12646f24d8b8bec1f06928e39c75f2dd3c972fa6a8ca43891c0b735` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 333 | Final Reverse (JP).gb | `3441b2770738b8809e1c87090cf88e7ea0cb3d9cdba2be0b8540f41f618ba8e0` | PASS | PASS | 0 | 0 |
| 334 | Fire Fighter (EU).gb | `9c44ac4c987176e60abaa7435d5fb39d16c63d38be10f3d3ac91db50c53d4514` | PASS | PASS | 0 | 0 |
| 335 | Fish Dude (NA).gb | `8327ed0d686d223995f86c267eeaf5f450c0d16a9bf9b6925dcb52cd1481f0e1` | PASS | PASS | 0 | 0 |
| 336 | Fist of the North Star (NA).gb | `da62ce2133b788e88605fad8f8d15582457d2a08de88124f231ef943ffba8805` | PASS | PASS | 0 | 0 |
| 337 | Flappy Special (JP).gb | `b6ab078dd759a96be2914771dd3f30f161cc65696fe0076092134d06aa09d4ee` | PASS | PASS | 0 | 0 |
| 338 | Flash, The (NA).gb | `eededd0318cc5b80a2aa019a9a7eb3dfb9cb9ac11d974d24d704d7d4cf771a94` | PASS | PASS | 0 | 0 |
| 339 | Flintstones, The (NA).gb | `3b550ead7630a355fee97d8ac1327dd3325af6c4b082538a775d0156e044c8a1` | PASS | PASS | 0 | 0 |
| 340 | Flintstones, The - King Rock Treasure Island (NA).gb | `ea23466633ac0f9c458d43adfae6f8beb11cabadced33d3926e72c2da8b5c106` | PASS | PASS | 0 | 0 |
| 341 | Flipull (NA).gb | `23fe1e88229645354f665908eb0dcd39cd8f3fbbeebec4bd93d11f7740a478e4` | PASS | PASS | 0 | 0 |
| 342 | Football International (EU).gb | `5f0c6f8181ea2f618efc19be5bbccaaacc3ddedd4cf27e4b1384c0e970a7d20c` | PASS | PASS | 0 | 0 |
| 343 | Foreman for Real (NA).gb | `44bd5dd98b6ca3730435197d5af7f4fb6fa0f86fecf9b74005d5a76c28870f88` | PASS | PASS | 0 | 0 |
| 344 | Frank Thomas Big Hurt Baseball (NA).gb | `0d16f9a2d938cc99281c02c9d2e19b8c9cdd025c53c19a371b4607ddd2ee597b` | PASS | PASS | 0 | 0 |
| 345 | Franky, Joe, & Dirk - On the Tiles (EU).gb | `f5b00d7ec6cf164889a8e7604875b37d5b242b63ea6c868ab395f6e7ee0a864e` | PASS | PASS | 0 | 0 |
| 346 | Frisky Tom (JP).gb | `ec31df235d1e2b652ef654dcc4d7d9b3e8b7c0141e497bd1fdbd96beadd47951` | PASS | PASS | 0 | 0 |
| 347 | Frogger (NA).gb | `f07e6f63023d997a83066b422024242d6a7b61cee1af0c1fc41e6fbf4b54b65b` | PASS | PASS | 0 | 0 |
| 348 | Game Boy Gallery 2 (JP).gb | `67e059d5e270c692250f0a69bd2f4d171b0d238ee0e6d7d28e139ef2ef9ffde0` | PASS | PASS | 0 | 0 |
| 349 | Game Boy Wars (English Translated by Nezz, Rev 1.01).gb | `76effaf51a74a9f87bcbed776e9a2f92ca58abbfa2bca33fba3a2d56a28f64aa` | PASS | PASS | 0 | 0 |
| 350 | Game Boy Wars Turbo (English Translated by TransBRC, Rev 0.91).gb | `e4f69bce4d6be018cb6da58b21e8d6e9db795300c1764c26bb3cf1e2d28fb894` | PASS | PASS | 0 | 0 |
| 351 | Game Boy Wars Turbo - Famitsu Version (JP).gb | `8f5731cc1673c57580094651c1ec65090e1a8a48461307eb09ae5da4c0aa1fac` | PASS | PASS | 0 | 0 |
| 352 | Game of Harmony, The (NA).gb | `7fec2db6df7671a97d5c39605cd6095719f107333e1bdcfb85f3b08f5272bad8` | PASS | PASS | 0 | 0 |
| 353 | Gamera - Daikaijuu Kuuchuu Kessen (English Translated by Stardust Crusaders, Rev 1.01).gb | `bd8db09b0f7807cd26a4f98be4ee18a931b1f30846351c24440d97b8f72ec086` | PASS | PASS | 0 | 0 |
| 354 | Ganso!! Yancha Maru (JP).gb | `af4fda51b28e426f6cab8b48037cf2cbc18ad6c1f02311ad901365aa52c918b7` | PASS | PASS | 0 | 0 |
| 355 | Garfield Labyrinth (EU).gb | `7361a5fbe09bb850936f7f4a00df60d9130cdb0b6e7a3a6d5420dfe881e06353` | PASS | PASS | 0 | 0 |
| 356 | Gauntlet II (NA).gb | `b7774eb039d335d8870b28e05ff7bc0869c46d0accc0d7f467affd71bbae8871` | PASS | PASS | 0 | 0 |
| 357 | GB Pachi-Slot Hisshouhou! Jr. (JP).gb | `2722f9a943d689979de15607ee6178b182743bd53a89e40aa132c627f75d48c7` | PASS | PASS | 0 | 0 |
| 358 | Gear Works (NA).gb | `04e22ef9999f11186fd71cda0785e4914717383bd54c6e18eb4186a9a234b16e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 359 | Genjin Cottsu (JP).gb | `bde0573eb9b1632f3b998081eb1ae473e7a3f9b26985c5e38865f2c3523e5037` | PASS | PASS | 0 | 0 |
| 360 | Genki Bakuhatsu Gambaruger (JP).gb | `15d5849bfc57ec3096a04e73de708b28ef8bb3b31d5238528b5811628b4a77c1` | PASS | PASS | 0 | 0 |
| 361 | George Foreman's KO Boxing (NA).gb | `78d35816612a521315e0b0618886e4b9e1005c58e459248c7e7585d8c04e71ac` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 362 | Getaway, The - High Speed II (NA).gb | `6517b72bc8d4eb9417c094c19fc289f6ebaa1e163113410a81e113324964960e` | PASS | PASS | 0 | 0 |
| 363 | Ginga - Card & Puzzle Collection (JP).gb | `bab9356cd5e32cd5794b16b823c75e9816eab0e38d5f6b2d46ab9e7bfaeadb7b` | PASS | PASS | 0 | 0 |
| 364 | Go Go Ackman (JP).gb | `1edf3538ebe85437d3e6446239112b18470b60d05351e38019fc4f665818efb2` | PASS | PASS | 0 | 0 |
| 365 | Go! Go! Tank (NA).gb | `da28a447c7f5278d9fa669e4a9592815b588e20c7b5d78be437a613a94034fef` | PASS | PASS | 0 | 0 |
| 366 | Goal! (NA).gb | `dc898d66af6c2ada73946f1cb68f1539c16240060f72e31da5bee2ba2655fcbc` | PASS | PASS | 0 | 0 |
| 367 | God Medicine - Fantasy Sekai no Tanjou (English Translated by Aeon Genesis).gb | `2f98c0daf1f30e61e33d8a602959d6f29b8b8928c2f8f5a47e571a42773b7288` | PASS | PASS | 0 | 0 |
| 368 | Godzilla (NA).gb | `66127c0dd9b72df11036452c9ec9ef69f78555fd4d88f72cdf51cbc1cc82279e` | PASS | PASS | 0 | 0 |
| 369 | Gradius - The Interstellar Assault (NA).gb | `2ed249eb86d4fd01e10efd1787a545f4921c19dc0e00b5c516b8bbdfe4c4aedc` | PASS | PASS | 0 | 0 |
| 370 | HAL Wrestling (NA).gb | `c1b7a9c2c3df31292b70824159e8c102045f23ac38b263b23ef17a96d8b60c44` | PASS | PASS | 0 | 0 |
| 371 | Hatris (NA).gb | `6281ee9af82cbd882250de4802465876a630239b1bc27c1c58b2b3c4ac6fa5d3` | PASS | PASS | 0 | 0 |
| 372 | Heavyweight Championship Boxing (NA).gb | `bfbed25beef74dec194a7330e3f4864a4b82f28927121cf03d9b871965553420` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 373 | Heisei Tensai Bakabon (JP).gb | `b25c1fd95b019555af9a4a8dd95784ed24bf3486848e77ff48061b3c87b594bb` | PASS | PASS | 0 | 0 |
| 374 | Heracles no Eikou - Ugokidashita Kamigami (English Translated by Aishsha and Stardust Crusaders, Rev 1.01).gb | `c0147a5a043514a4ed0e33aac344eb334f41f62ec50a141624f8b15af6a6c1f4` | PASS | PASS | 0 | 0 |
| 375 | Hercules (NA).gb | `222bfdc74d63735db188e200587614594a861a40c06779187dd9edd87d4fcc86` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 376 | Hero Shuugou!! Pinball Party (JP).gb | `36cf892e1c7792c87749abf97810c5b09c11de9afe690b5112cc9533affd98cf` | PASS | PASS | 0 | 0 |
| 377 | Hiden Inyou Kikouhou - Ca Da (JP).gb | `e31e5f1a92c0fa171aec19699ab0932608ae58a799efa8f2bab6802a62be2178` | PASS | PASS | 0 | 0 |
| 378 | Higashio Osamu Kanshuu Pro Yakyuu Stadium '91 (JP).gb | `527263c64eb693a20cfc85ac28666cf248f7a310e7e516380265e95aef10957a` | PASS | PASS | 0 | 0 |
| 379 | Higashio Osamu Kanshuu Pro Yakyuu Stadium '92 (JP).gb | `e8acf952d7695359615f50f71039645246a3e7c4394ef3db058c0e39c9033eaa` | PASS | PASS | 0 | 0 |
| 380 | High Stakes Gambling (NA).gb | `6bf16580b0047f7b0dbaf2bf9a2d34095e057efe70414feeda48de8dcf8952fd` | PASS | PASS | 0 | 0 |
| 381 | Hit the Ice (NA).gb | `f6bdf9f2c4148ce7da23986524781ee844729f360ff9ef27d695ecf0886ff9e0` | PASS | PASS | 0 | 0 |
| 382 | Home Alone (NA).gb | `2449307e540566135734977b01ca488a3feb2ce9d887f69a275a308b5a78cc3f` | PASS | PASS | 0 | 0 |
| 383 | Home Alone 2 - Kevin's Dream (Prototype).gb | `357ca2b6df30a7234e21308ea4d3bebb3cd308a06977493d055fb8ed760345ae` | PASS | PASS | 0 | 0 |
| 384 | Home Alone 2 - Lost in New York (NA).gb | `f1506c97b36e776a8839187b278efacdfacaa6bb5cf0b3f18e04ced31d0d4a01` | PASS | PASS | 0 | 0 |
| 385 | Hong Kong (JP).gb | `75a1a21e7659ce0689def42d14b732666330c33e4e5a861eb61cb235c34a4e87` | PASS | PASS | 0 | 0 |
| 386 | Hook (NA).gb | `0dc2278500feb3844ba0ceabee289be011da1084903ab1c3fd681c83e7191118` | PASS | PASS | 0 | 0 |
| 387 | Hudson Hawk (NA).gb | `c91cc7d8afb4201e85da779f964cc36a009e61322d9e9a7b40e52104b988859a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 388 | Hugo (EU).gb | `34958460fc04be7e478b2b21e5cbf46ded6c5313eb195e04eb7de181280db0f3` | PASS | PASS | 0 | 0 |
| 389 | Hugo 2 (English Translated by USC).gb | `e53cc7fc9b243020b9019f2313d0eee8cd66ef6d396ddb8ed08c955525b430df` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 390 | Humans, The (NA).gb | `a04db245f19a55cd3ff43e2b3fc51cc747fc048a551c4e18639fef4af77553e1` | PASS | PASS | 0 | 0 |
| 391 | Hunchback of Notre Dame, The - 5 Foolishly Fun Topsy Turvy Games (NA).gb | `4b0db91c4d26f06895bcaa3e9e2bd9697be6e95b50178f104b413f120416da5d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 392 | Hunt for Red October, The (NA).gb | `0ea3c547fb5f74c99cc721d45886ca0ad2fea032b6648a82046351251f754eae` | PASS | PASS | 0 | 0 |
| 393 | Hyper Black Bass '95 (JP).gb | `d01eaf0905c1eb187b634b7f48292d37865cca26fe5459b5f3c2c076ece12f96` | PASS | PASS | 0 | 0 |
| 394 | Hyper Lode Runner (NA, Rev 1).gb | `bc551a36b67b18b64a21320a51db6d2025930991437d15b5d53f1217a942bd0f` | PASS | PASS | 0 | 0 |
| 395 | Ikari no Yousai (JP).gb | `24354ae3e28bbae8efc9537287a405d949819c59aa1de475d254b68792d7c207` | PASS | PASS | 0 | 0 |
| 396 | Ikari no Yousai 2 (English Translated by Stardust Crusaders).gb | `ad694ea6cec5c4ead3d680ed337aac6069ade98e8d7bd82b5f5086488c0e44eb` | PASS | PASS | 0 | 0 |
| 397 | In Your Face (NA).gb | `a900ffcc69fa1fa94dc99584b94914de46d2fa9f1a38c8c303c493a5ee008fec` | PASS | PASS | 0 | 0 |
| 398 | Incredible Crash Dummies, The (NA).gb | `ef563c4a4b063ea045d71b435dd078c19d0738f85079928803167cee8f34a4ec` | PASS | PASS | 0 | 0 |
| 399 | Indiana Jones and the Last Crusade (NA).gb | `8acbc80561997d81048082f7d9ca939a9c792300264dd1485e1ceca3543efb92` | PASS | PASS | 0 | 0 |
| 400 | Indien dans la Ville, Un (EU).gb | `14926c3f388ef6c7a29e158e94520c3af754697bdc54ffbccbe68aed386ed0a3` | PASS | PASS | 0 | 0 |
| 401 | Initial D Gaiden (JP).gb | `eb27e1d1dca3dffe17bbf0588fcc87f324a2da2aaf8cbd962da2e9bc665ef392` | PASS | PASS | 0 | 0 |
| 402 | International Superstar Soccer (NA).gb | `4c0c035c25dde45c960d9e6dc5cf6cf3ee736d672451fd266cf85e0bbc00e3f5` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 403 | Iron Man - X-O Manowar in Heavy Metal (NA).gb | `b64a627d89a3496a7ad6129a20929796d28ebaea3607ebee9493b0646c4e515d` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 404 | Ishido - The Way of Stones (NA).gb | `7701d971196a1b20670eb4c1e80098f1ccb76f68efae2d22a6e920ba5a2c1b25` | PASS | PASS | 0 | 0 |
| 405 | J.League Fighting Soccer - The King of Ace Strikers (JP).gb | `9a2c1c1b832567a2b0b767b01bc9cac32563b3562e8e9b440c4c760b27e630f7` | PASS | PASS | 0 | 0 |
| 406 | J.League Live '95 (JP).gb | `dc10634bbf35e2f20da3a0d1429db17e1d412aaff7e4c6cf1c7be5012a74af25` | PASS | PASS | 0 | 0 |
| 407 | J.League Winning Goal (JP).gb | `3abf4856665db568c9532b01053b746ba8c9ee83979f0627899268cba2c87b3c` | PASS | PASS | 0 | 0 |
| 408 | Jack Nicklaus Golf (NA).gb | `0af6387def322559ca5ebc207e85977d3baa18670b3e356465c096528a1349b3` | PASS | PASS | 0 | 0 |
| 409 | Jankenman (JP).gb | `18247a0c222a161e95182e420b3f4d3f7626f6cf3080105b8067a81342fa61da` | PASS | PASS | 0 | 0 |
| 410 | Jeep Jamboree - Off-Road Adventure (NA).gb | `616202e0c2bea4898268c9b3a4eb22e198f1b559e29406057e039dded3db9637` | PASS | PASS | 0 | 0 |
| 411 | Jelly Boy (EU).gb | `9bcc81753d69be720fc6a201b225b874b233c304f6264be1f5567019f6f8684f` | PASS | PASS | 0 | 0 |
| 412 | Jeopardy! (NA).gb | `7459baee09bf535b8a5402c4c9f9ffc91642a473b7a0ef6085f1df47a35354a0` | PASS | PASS | 0 | 0 |
| 413 | Jeopardy! - Platinum Edition (NA).gb | `36d586b8e62db77f08807da3b766fe1d73de7feeb8576a66c6949e66c5cca4ba` | PASS | PASS | 0 | 0 |
| 414 | Jeopardy! - Sports Edition (NA).gb | `5eaa028521fbff19dd87cd65a89a1a964ab098e343f4df6a94acae0d24b65e7d` | PASS | PASS | 0 | 0 |
| 415 | Jeopardy! - Teen Tournament (NA).gb | `9f8a2dec7c3faa1ca2c12dd819cb36dc331a0ff7c2bb1b49786568e9df016357` | PASS | PASS | 0 | 0 |
| 416 | Jet Pak Jak (Prototype).gb | `4c1b700ade58e544d78344d7da2bea74b25e814993d815bc6767ebc3fd121371` | PASS | PASS | 0 | 0 |
| 417 | Jetsons, The - Robot Panic (NA, Rev 1).gb | `a1765dfd3ef8a58aa13faf93ea6775f6a64041b9534b7a0a6a0aec4bc40666ad` | PASS | PASS | 0 | 0 |
| 418 | Jimmy Connors Tennis (NA).gb | `ad32f0f3f55f3d42609cf5dc08fc57c5c05d233e1b923ac6be3a62507d420a56` | PASS | PASS | 0 | 0 |
| 419 | Joe & Mac (NA).gb | `bbc006dcf175f1fec822c533bed6abc136a98bcb3b6f8d726cc87c8e17c62e1f` | PASS | PASS | 0 | 0 |
| 420 | John Madden Football (Prototype).gb | `e9c56610c50184e78e39b9bbc8b2caf524a2c969804d6c0faf9f36da03647d6e` | PASS | PASS | 0 | 0 |
| 421 | Jordan vs. Bird - One on One (NA).gb | `63a7bfef616b1f9c19c90fdbbea1a096fd1ab6aad16f67d619b07842b0ad04c1` | PASS | PASS | 0 | 0 |
| 422 | Joshua & the Battle of Jericho (NA).gb | `25f94e37c8a3036e7740ed66909e9bc3cf76823b6f650151dd26d323525ab86f` | PASS | PASS | 0 | 0 |
| 423 | Judge Dredd (NA).gb | `5ae78df70070ae41752bed03f866e3e9e701fbdb80dd08e13031823a4559d42b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 424 | Jungle Book, The (NA).gb | `e438f362b2344dc8ddb77071fbbedc18084958bc8770523b2bc18f27e0ae2fbd` | PASS | PASS | 0 | 0 |
| 425 | Jungle Strike (NA).gb | `06609a7d1a3722916374b7b5429f5f461d54ff68e8d6fafbf46169244a731a2f` | PASS | PASS | 0 | 0 |
| 426 | Jurassic Park (NA).gb | `6b13a664a3c74e6e61b019f4024f65b3fb301ee5518a9cf9e2a27dc41bbdd561` | PASS | PASS | 0 | 0 |
| 427 | Jurassic Park, Part 2 - The Chaos Continues (NA).gb | `d1f49235704e86070bcd04569be7d2d58643cc4021b1f7bc9eb5133e27457329` | PASS | PASS | 0 | 0 |
| 428 | Kaeru no Tame ni Kane wa Naru (English Translated by Ryanbgstl With Addition by Hamikon).gb | `5d9e2b7b0561828f52f4821a4ed3050645522296e81b2f6f1be2f5c468aeedcc` | PASS | PASS | 0 | 0 |
| 429 | Kaijuu Ou Gojira (JP).gb | `2072f3ff1101287de486ecee9c0000e8547e2ea3855d784ca55dc33b4168fcc6` | PASS | PASS | 0 | 0 |
| 430 | Kamen Rider SD - Hashire! Mighty Riders (JP).gb | `c608b0285e85cd364a3e11887d2b500a3ebeb802646551aafd3aea523fd4c601` | PASS | PASS | 0 | 0 |
| 431 | Kandume Monsters (JP).gb | `8fa023229111e68670a5d3792d2c3b1b1def55c9983148e19116df72650a3627` | PASS | PASS | 0 | 0 |
| 432 | Karakuri Kengou Den Musashi Lord (English Translated by Aishsha and Stardust Crusaders).gb | `241b11611a079906b7f071b72ed12d623b62e1f80581baf3e65f55d8791bc75f` | PASS | PASS | 0 | 0 |
| 433 | Karamuchou no Daijiken (JP).gb | `db3853c894f118801ef92961d510bbef1df1ab720a241a9ef37477aa5ddd6b6a` | PASS | PASS | 0 | 0 |
| 434 | Kattobi Road (JP).gb | `e231dacb818e3d1f9cb0e4e79c5679848be73d59b4c3f7b6ee09d50c58a32abb` | PASS | PASS | 0 | 0 |
| 435 | Ken Griffey Jr. Presents Major League Baseball (NA).gb | `f3963064307d99bffc5acc17980616f4510074a5acb2dbce5e8e10dfdc23d221` | PASS | PASS | 0 | 0 |
| 436 | Kick Off 3 (Prototype).gb | `f4451aa35fd48832d492c0733daa88497b77337ec2c0dfe14c0ff5dfa8cb3a84` | PASS | PASS | 0 | 0 |
| 437 | Killer Instinct (NA).gb | `4a091956a579de541aa2eef831e6d0c07d8324255cff7cc889c8ed9b70847769` | PASS | PASS | 0 | 0 |
| 438 | King of Fighters '95, The (NA).gb | `0eac0600e7d9b243c5c648fc3d9f8b5d9962e3634d6ff0d6f1873281d31e8ff7` | PASS | PASS | 0 | 0 |
| 439 | King of Fighters '97, The (TW).gb | `25762f3b68d284f725a5ae4462e4cf64859544146ba02f646b560fee1b69c8ec` | PASS | PASS | 0 | 0 |
| 440 | King of Fighters, The - Heat of Battle (EU).gb | `4ccecaa47b975dedd502e9bfbff6e2f4f8884148a4456d89016a2950f6b2eae7` | PASS | PASS | 0 | 0 |
| 441 | Kinin Koumaroku Oni (English Translated by Aishsha and Stardust Crusaders, Rev 1.01).gb | `05124cbe2af1503d079ec32c1bf94d3bc63366f2e73bc3e3391e55121814eeea` | PASS | PASS | 0 | 0 |
| 442 | Kinnikuman - The Dream Match (JP).gb | `afbdffbc47be7d12d853996068102c1d056672a5a660a9e9e2ba09c2939dbb09` | PASS | PASS | 0 | 0 |
| 443 | Kitchen Panic (JP).gb | `f1303c9d3e052e04600c50f9624f70bf0bc82f64525312cf2c45154f4e3d5d65` | PASS | PASS | 0 | 0 |
| 444 | Kiteretsu Daihyakka - Bouken Ooedo Juraki (JP).gb | `4f7a5f4ae59b5ac43b0ec2841bb7334152a3fcb29075bab1c479af22994cdecf` | PASS | PASS | 0 | 0 |
| 445 | Klax (JP).gb | `422952721d20ef004b76de2c9e3928c23c2ddc04db637e9fc6b395bff750046c` | PASS | PASS | 0 | 0 |
| 446 | Klax (NA).gb | `6257eaa23f493943eb15ba1f8e36022cb2c0b0e066384f374bb9416e09e217c2` | PASS | PASS | 0 | 0 |
| 447 | Klustar (Prototype).gb | `a57535bd6fb14c63b92ee4b062c7dd92f8c0dbe90091a884816e503f1976c265` | PASS | PASS | 0 | 0 |
| 448 | Knight Quest (NA).gb | `4e2d83d3cc3150df8e7b9bf0b07389b42bd9e351b8dfa5ad3f2b21f3524f300f` | PASS | PASS | 0 | 0 |
| 449 | Koi wa Kakehiki (JP).gb | `c7df59cc1f172ba723a1ef9b65e22daa0f0e4fb900d574f2316e232ada62aa9a` | PASS | PASS | 0 | 0 |
| 450 | Konami GB Collection Vol. 1 (JP).gb | `7c4edefe1c662016e9b398c29164ac6c8bec013c9ce20dc860f39c49f58b9add` | PASS | PASS | 0 | 0 |
| 451 | Konami GB Collection Vol. 2 (JP).gb | `0079143ada820fc7d95f3f6ae9faa85feb372ec696a23e992fe9da774a6d298a` | PASS | PASS | 0 | 0 |
| 452 | Konami GB Collection Vol. 3 (JP).gb | `d48110170106e2f50941ee4cca92e96347b175c5f110b5e978f45a6618805f56` | PASS | PASS | 0 | 0 |
| 453 | Konami GB Collection Vol. 4 (JP).gb | `81cf137c1f0ec3a2e3f73991a51535680a5a634cb72ff6df5aefd8f9efb85000` | PASS | PASS | 0 | 0 |
| 454 | Koro Dice (JP).gb | `c1dd87ce5ecc0b1c77b0be65cc681f1e09daf19e3088f5af1908d42c1fa62e59` | PASS | PASS | 0 | 0 |
| 455 | Krusty's Fun House (NA).gb | `cca2e1e06b50869a16b0b7bcef0095ff7d53af926419808da2b82fbab3762750` | PASS | PASS | 0 | 0 |
| 456 | Kuusou Kagaku Sekai Gulliver Boy - Kuusou Kagaku Puzzle Purittopon!! (JP).gb | `4a7f6ddb80f0c847b4c5d8e36f9bb22695cea730f12a9bb9892947773270cffb` | PASS | PASS | 0 | 0 |
| 457 | La Sa Ma Chuan Qi - Story of Lasama (TW).gb | `e91594164636640899cc7ace57b5f8734fb88e04a23065e48d6785503ecc11f0` | PASS | PASS | 0 | 0 |
| 458 | Lamborghini American Challenge (NA).gb | `dbcecd9ed9ee70e8f3a231eb0bda95c882ff0e9697d52fe919a02f076962de91` | PASS | PASS | 0 | 0 |
| 459 | Last Action Hero (NA).gb | `2451d61085652f25d36e35f1fa50dc7e6b51c6e20a50120decc33efcf1c91109` | PASS | PASS | 0 | 0 |
| 460 | Lawnmower Man, The (EU).gb | `26c7fd748c4f34b6c091870ebaa0d4798216df6389642493681deb644752508c` | PASS | PASS | 0 | 0 |
| 461 | Lazlos' Leap (NA).gb | `96db9c11cff58dd637efbdc11416580d1a05bb6cc119d9efa0b17bfb0d0f80ad` | PASS | PASS | 0 | 0 |
| 462 | Learn and Play - Blackjack & Solitaire (Prototype).gb | `4cbff7eb7fdffe4004e24b6503d15a057be7e42283bf2da28e6d79ba68ca2a0f` | PASS | PASS | 0 | 0 |
| 463 | Legend of the Sea King GB (Prototype).gb | `999cfaf20d1862a959092735c20bee5e1a6ba71b2837ec0d84360e25bafceb9c` | PASS | PASS | 0 | 0 |
| 464 | Lemmings (NA).gb | `6848ff1d8ee2183ea5bd73210b9215f1cf72e8a7caeccf8ed46a4a331ec621bb` | PASS | PASS | 0 | 0 |
| 465 | Lemmings 2 - The Tribes (EU).gb | `fb1a9712f225146d2acf56e74191400d87267607f8d58c6f99a2c8be5ebee833` | PASS | PASS | 0 | 0 |
| 466 | Lethal Weapon (NA).gb | `68e708010f14daa6013370d43b9ee00a2305b1a95285e7daafa6642a0677b8c2` | PASS | PASS | 0 | 0 |
| 467 | Lingo (EU).gb | `13a778d4e147e7cebd6b19a1aa7df284b52c67f259c2f9d6c75da0dac50eef8d` | PASS | PASS | 0 | 0 |
| 468 | Lion King, The (NA).gb | `cac662f7425aa5284363b1761ae6f3b77b118168869e0daaae88106de5c79bae` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 469 | Little Master - Raikuban no Densetsu (English Translated by Zatos Hacks).gb | `5bcfa70ddfa87d9c542fff5eaa43c3494069e121a2ad73bd4a28bf1ea4071ee6` | PASS | PASS | 0 | 0 |
| 470 | Little Master 2 - Raikou no Kishi (English Translated by DrBlackbarn and DeMille).gb | `8c8511ce67cd03cff983d03337b07acb9ad3965c8885799f6532d739951420a3` | PASS | PASS | 0 | 0 |
| 471 | Little Mermaid, The (NA).gb | `f15722ebebdae93e08bd6642d642614114f2d128778d6a131748c9855603e052` | PASS | PASS | 0 | 0 |
| 472 | Long Xing Tianxia (TW).gb | `d50a5649f16976aea8528b23f2a59ad79bdc34bca0544e703f16e6746b160824` | PASS | PASS | 0 | 0 |
| 473 | Looney Tunes (NA).gb | `a62f8d94d9eb0633c03d6a67100b354ffee92bee2fff26c0de8c35796a544a53` | PASS | PASS | 0 | 0 |
| 474 | Loopz (NA).gb | `05b4810814dabff10d51d6dbefc8c53f7e344b69273364846307839b0aa924ca` | PASS | PASS | 0 | 0 |
| 475 | Lost World, The - Jurassic Park (NA).gb | `5ef20093a663a4f9e15884606638ee4e1b5dd3d8f9149b3a6f87e12246fcd2fe` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 476 | Lucky Luke (EU).gb | `a07c14f7c3086ee93b08348b9023e57dc9207604be40b084ff1e91fd2e4cfe69` | PASS | PASS | 0 | 0 |
| 477 | Lucle (JP).gb | `24cb81818c579dbfbaec8c2fa7ca8430ded496fe988bf3a652ab2eee7a50b576` | PASS | PASS | 0 | 0 |
| 478 | Lunar Chase (Prototype).gb | `d146c867cc4b140e7910cf73ab8e21fba94ee41170d2c8c7c2a93427d3203a31` | PASS | PASS | 0 | 0 |
| 479 | Lunar Lander (JP).gb | `93ab705844af5c298a48b03388bad8b5613e434065535c2798efd6fe2abfe061` | PASS | PASS | 0 | 0 |
| 480 | Madden '95 (NA).gb | `bf4cae27bd0dfdede3838d50f92d03cb7cd183a15091bd2a76c7b3fc7b3e718b` | PASS | PASS | 0 | 0 |
| 481 | Madden '96 (NA).gb | `29e4cff598fa39f9d47abef076c419c75204a2f085992488832b7fcc20c392e4` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 482 | Madden '97 (NA).gb | `fb6572a92d968a18f67378e33947af3cdfecd9fd7e0464f0fd8c9046a8baba87` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 483 | Magical Taruruuto-kun (JP).gb | `79d1a1fea9db02d7a14fc2e6ae2600001726c1cb7f060513d933279fb03a3a1f` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 484 | Magnetic Soccer (EU).gb | `904f13b532400775fb0431d57d74ee9889ca89ed4d2c21cf5724af7f13bcc233` | PASS | PASS | 0 | 0 |
| 485 | Mahou Kishi Rayearth 2nd - The Missing Colors (English Translated by Pearse Hillock, Rev 0.99).gb | `f37eab820ca12cbb841541b1fa25eff8d3b7fbcb57e11920ad5b709573fb0243` | PASS | PASS | 0 | 0 |
| 486 | Malibu Beach Volleyball (NA).gb | `eabe2a1c9116871837ddb1d39d643621dc144c18490b5673bd8eedc88b8ceff9` | PASS | PASS | 0 | 0 |
| 487 | Marble Madness (NA).gb | `b7800105d01ed21019478352ff311e0ef34d35817c2f9fb138b6bcf3e2af2858` | PASS | PASS | 0 | 0 |
| 488 | Masakari Densetsu - Kintarou Action Hen (English Translated by FlyingClimber).gb | `3b15a90ef7153e49c9bb50faa2a6f9403cde7e89e68769c6b942dc18c9426dda` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 489 | Master Karateka (JP).gb | `199641c5bb42760ff05f19d29993ef7d999ea2932ae586b3aeb4fa14e82a9870` | PASS | PASS | 0 | 0 |
| 490 | Matthias Sammer Soccer (EU).gb | `90eb81dfb4ea49792f32aa9fa6e1f066d3ecb074aecd4282359507b2ac7681bd` | PASS | PASS | 0 | 0 |
| 491 | Maui Mallard in Cold Shadow (NA).gb | `eba14607978c26b6982e8a406e2926fe0c795d49b1b7179dd8c0caa53e4cb5c6` | PASS | PASS | 0 | 0 |
| 492 | Maus, Die (EU).gb | `01eb6668e23f9f98bfeeceddc43c9403e5083366ad062fd1e1a17035e7a9ccb9` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 493 | Max (EU).gb | `3fe6e53d0a44081f90a91004aa2ea4253a5a5933fff940c22e30e84029e4b2ef` | PASS | PASS | 0 | 0 |
| 494 | McDonaldland (EU).gb | `550995df4740397fccdc70d480c9a595260afb59bfcea0b0ec50cb5d55cfe9b0` | PASS | PASS | 0 | 0 |
| 495 | Medarot - Kabuto Version (English Translated by Cash Medal Chameleon, Rev 20240408).gb | `a420551571f480044e25a5ac3b4ead2118894a9217db7cf72b0563ff7bb719fd` | PASS | PASS | 0 | 0 |
| 496 | Medarot - Kuwagata Version (English Translated by Cash Medal Chameleon, Rev 20240408).gb | `2e5dbe1fbe79cd90275d84c2e8d47f9b3de0494a1eb6b8b2fb73d4e419002512` | PASS | PASS | 0 | 0 |
| 497 | Megalit (NA).gb | `bed7986ba7428470bf946a174810db1a49494f05a0985270a7c6d1ab6fe86f2b` | PASS | PASS | 0 | 0 |
| 498 | Mick & Mack as the Global Gladiators (Prototype).gb | `dc7c84b1d8edd522ce31a7cad5a0a65378679da6efb8bb018140bfe3b73d3da4` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 499 | Mickey Mouse IV - Mahou no Labyrinth (JP).gb | `1cead447fed8e01315c5a65961d478e7576e439affe43e5fbcca06e4520a027f` | PASS | PASS | 0 | 0 |
| 500 | Mickey's Ultimate Challenge (NA).gb | `ff49d2120f59b0ece23893c745d3fe348b7a2eed17b40449c37557bef8476052` | PASS | PASS | 0 | 0 |
| 501 | Micro Machines (NA).gb | `eadb51c24b2a47462b6fbc0ef73632df477824f7e0c25a46af70078c2a92615b` | PASS | PASS | 0 | 0 |
| 502 | Micro Machines 2 - Turbo Tournament (EU).gb | `b85e56c975ee5faf3d9d1f069b2658dc4efa93c671b2e26fc8d78663ef21e1e0` | PASS | PASS | 0 | 0 |
| 503 | Mighty Morphin' Power Rangers (NA).gb | `573798e5dfa80c13f2c7f77795fa3460c0c41ffbc49ab3b830fb4bf30c89f179` | PASS | PASS | 0 | 0 |
| 504 | Mighty Morphin' Power Rangers - The Movie (NA).gb | `67f16ea0f0afdb20fa75cc988466c0726203412a57a36e0f866eb341ede5d311` | PASS | PASS | 0 | 0 |
| 505 | Milon's Secret Castle (NA).gb | `70124937963d44c034d73e3e3c7ecf9c3440cdb934cd1a8b6fd4629381343d02` | PASS | PASS | 0 | 0 |
| 506 | Mind Bender (Prototype).gb | `edc05a325ace5ebe323de2f5071b142f9cb1475e5d9f9f561ca6206fb574d894` | PASS | PASS | 0 | 0 |
| 507 | Miner 2049er, Starring Bounty Bob (NA).gb | `d74962fe1750b3918c6b5e34dd30851df50e33eaeb27659097d52090c9803705` | PASS | PASS | 0 | 0 |
| 508 | Minesweeper - Soukaitei (JP).gb | `b136c40a4ca52d6567e7f71790690b1e71ddad3b9df8d1ee98135ac46a2e7637` | PASS | PASS | 0 | 0 |
| 509 | Mini-Putt (JP).gb | `62117fdda58ad1ac0cbacf57caa2a54dc0fd32dea931e30a8c7c502816b34244` | PASS | PASS | 0 | 0 |
| 510 | Miracle Adventure of Esparks - Ushinawareta Seiseki Perivron (JP).gb | `dc5e8d0e9bc3fb2af2625a5ede30e32e458b0f79fdaf1557dddb52a10788cf84` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 511 | Missile Command (NA).gb | `f6d779c4882e032919903b4874dec1b6f06716911f77eb9f8acd1727215eb791` | PASS | PASS | 0 | 0 |
| 512 | Mofa Qiu - Magic Ball (TW).gb | `186ca709c2e3eb835ce9eb90cca02c46f0cf5a5e0a2e9ec2c31e8ecec75c204b` | FAIL | FAIL | -5 | -5 |
| 513 | Mogura de Pon! (JP).gb | `ae0f14742d085c4904c7ef9f5f5a8a00a87abcaeb4bfcd29d9136e2cdb4a9f05` | PASS | PASS | 0 | 0 |
| 514 | Momotarou Dengeki (English Translated by The Spoony Bard, Rev 0.91).gb | `b4750b4b132a4242440db5721310add7a3f62cfcd23bec47e0aaaa3f0f01680e` | PASS | PASS | 0 | 0 |
| 515 | Momotarou Dengeki 2 (JP).gb | `f1bf118bd383a91ecf81f7ee759ce702b85cfee9f8cf11d8365cb243d555c607` | PASS | PASS | 0 | 0 |
| 516 | Money Idol Exchanger (JP).gb | `0d6a15fdcd1175f49ca99b713f99ba4dc0229adf0b2c8357ab913a053a7f914f` | PASS | PASS | 0 | 0 |
| 517 | Monopoly (NA).gb | `5bc4ca50f5cbbc2cf5e2fc98f4a4df661faab495369ab41d9a63c0f8d49c0fa3` | PASS | PASS | 0 | 0 |
| 518 | Monster Truck (JP).gb | `e00078afd63b3044f21df6086d621d97a5afc20d545c5dbd366e2d801498986a` | PASS | PASS | 0 | 0 |
| 519 | Monster Truck Wars (NA).gb | `f8f0bddf612e9dae0f15e716a8d25feb559654afe89d96ab26ee2a3006b01709` | PASS | PASS | 0 | 0 |
| 520 | Mortal Kombat (NA).gb | `84686cd3c77c533926fc2c56783613ecc5781de1bff7065e00112a69d17a5e69` | PASS | PASS | 0 | 0 |
| 521 | Mortal Kombat 3 (NA).gb | `6c2733c0a57bbfe5075bec42e0735c685c934780db45b33f899f62dfea549f69` | PASS | PASS | 0 | 0 |
| 522 | Mortal Kombat II (NA).gb | `29d69e0f71b692f348a0954cc3aaa86dcd9a32d8a7268ce6b76ba26b0c0e4629` | PASS | PASS | 0 | 0 |
| 523 | Mouse Trap Hotel (NA).gb | `e493b87e119d61268af2f97c9e16e65daab3c8223c15261214656667108cc817` | PASS | PASS | 0 | 0 |
| 524 | Mr. Chin's Gourmet Paradise (NA).gb | `6e4876c4e6516d8f3325a7341bea05a275d91de178af080e174d697a4e3d5921` | PASS | PASS | 0 | 0 |
| 525 | Mr. Do! (NA).gb | `c19f7ec9ff29fa438d7ef189f81711dcaedaa55c86b192d6d9020f5f7dc22702` | PASS | PASS | 0 | 0 |
| 526 | Mr. Nutz (EU).gb | `acb645dde76ddcccdb48652fed1d7f376e75de0066b9e0b93c1df1ac0e913b4f` | PASS | PASS | 0 | 0 |
| 527 | Ms. Pac-Man (NA).gb | `21db857936d7eff3d57d576f0a01a52e012d0dcf5dc8f2a6cdb0e92a131a72b6` | PASS | PASS | 0 | 0 |
| 528 | Muhammad Ali Heavyweight Boxing (NA).gb | `88a8a2040d76b07bc09a03a69335700ca925a625c22227922c821d82c7a8f536` | PASS | PASS | 0 | 0 |
| 529 | Mulan (NA).gb | `799b8f5990745936c95d0bfc9adbdae06d8d60cd4e325aa0de5842cf619f98a1` | PASS | PASS | 0 | 0 |
| 530 | Mysterium (NA).gb | `ba1afcea3239c1acc9af228cebe6872f5547ad04480e71652e2e56dcd4e2f08e` | PASS | PASS | 0 | 0 |
| 531 | Nail 'n Scale (NA).gb | `424ca9fc4d842444a01c4dbf7375558035f4cb04a7d7056a4c1a1a18b769643d` | PASS | PASS | 0 | 0 |
| 532 | Nakajima Satoru - F-1 Hero GB - World Championship '91 (JP).gb | `e0bfaa9500c76145a4784db372361310a28c0985d10e2b9674d65e3694a9978d` | PASS | PASS | 0 | 0 |
| 533 | Namco Classic (JP).gb | `076d0a6bb0cb237ad394f8c3235284ac08ffcd7c7b3004eece0d1ce709451adf` | PASS | PASS | 0 | 0 |
| 534 | Namco Gallery Vol. 1 (JP).gb | `9d1d9435045ec7a634a4e8dd4a07e6fd28be2a869c624bdd20265eb5a22ef1c5` | PASS | PASS | 0 | 0 |
| 535 | Namco Gallery Vol. 2 (JP).gb | `c6d3d08563a1e92f8e4e5c980dfb4648fb40e4a4918a016aaaf5faeee021f0bd` | PASS | PASS | 0 | 0 |
| 536 | Namco Gallery Vol. 3 (JP).gb | `7192e79c1b0eb7a1da5d68d4c6be7ced468695e4f4ba26bbd129412687eee8e6` | PASS | PASS | 0 | 0 |
| 537 | Nangoku Shounen Papuwa-kun - Ganmadan no Yabou (English Translated by Adventurous Translations).gb | `7d6d52ea27604dc8aebee11906cb6e84db6ddeb5d8f8269bde5b84aaff5bd8d4` | PASS | PASS | 0 | 0 |
| 538 | Navy SEALs (NA).gb | `d15b102c95e17dcc2e6ba03d468094725ca2c575823e07f3f6cf6fddf586b6d0` | PASS | PASS | 0 | 0 |
| 539 | NBA All-Star Challenge (NA).gb | `2ba24f2c5b692caff2d2fd09e0ee75e2b843d96f676ce7288b2ec3aacb62a1e2` | PASS | PASS | 0 | 0 |
| 540 | NBA All-Star Challenge 2 (NA).gb | `1123a124dc8f882b148994362a094886a32147ad69c6d5ba4ffbdebd414cb996` | PASS | PASS | 0 | 0 |
| 541 | NBA Jam (NA).gb | `24797d8f8f74f56fd619f346db92b1829b2262c979a0dca58875ae86d93abe66` | PASS | PASS | 0 | 0 |
| 542 | NBA Jam - Tournament Edition (NA).gb | `a5f14484ff4b1d91f287d38f7b0dba0a686368fc3cfbefaf24e83cc711a6dc2b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 543 | NBA Live '96 (NA).gb | `e13a1106081049fd748ba818a293d052efb202193ab09a34123ed6cd30c4abf2` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 544 | Nectaris GB (English Translated by TransBRC, Rev 1.11).gb | `b7caded931f4b76f668a3bbb04228a277d626bff7fcf41a25959946e87504604` | PASS | PASS | 0 | 0 |
| 545 | Nekketsu Koukou Dodgeball-bu - Kyouteki! Dodge Soldier no Maki (JP).gb | `9eadcd25c2f364a1d0320e4e74ca3a7083469e53e41747bf7eeb555e5f233f0c` | PASS | PASS | 0 | 0 |
| 546 | Nekketsu! Beach Volley Da yo Kunio-kun (JP).gb | `310a362b8eed5b6246585d947f9fd1ba5b22127b83f4fdc79d1d56039748b770` | PASS | PASS | 0 | 0 |
| 547 | Nekojara Monogatari (English translated by Asbetoast).gb | `446811aacbd59f3e89fa3fed55a7a6c479e6a2234af82e4dc2d6cd910796b829` | PASS | PASS | 0 | 0 |
| 548 | Nettou Garou Densetsu 2 - Aratanaru Tatakai (JP).gb | `9ee539f631e964cb0fbf3564de53f8261b55ad61ca4b022ee423bfc8367f5002` | PASS | PASS | 0 | 0 |
| 549 | Nettou Real Bout Garou Densetsu Special (JP).gb | `d4cb178ae73c5cb1751b1e4c44937e02ea73a71686ffb5b089b9117326251eb8` | PASS | PASS | 0 | 0 |
| 550 | Nettou Samurai Spirits - Zankurou Musouken (JP).gb | `4681769ede9cbaa7c5e2d3dcf56dda539c074ac4b7f12588abd37e6f482b45d6` | PASS | PASS | 0 | 0 |
| 551 | New Chessmaster, The (NA).gb | `999509a861bc9a54f24e192354d30a5a00b8fc1a718c5d0da299fdc881453b74` | PASS | PASS | 0 | 0 |
| 552 | NFL Football (NA).gb | `e8b4326469231ba798657cfa8032bc6c2000c0a61e11fbad8406711642a184eb` | PASS | PASS | 0 | 0 |
| 553 | NFL Quarterback Club '96 (NA).gb | `820bc17f64ce5b236bf256199ea7331e4507266b69a52c04dc696ec518cb09d9` | PASS | PASS | 0 | 0 |
| 554 | NFL Quarterback Club (NA).gb | `d50625512f089c7a8c6ce3a44de7357466d61a2ef91ae0a0b87afce2a2e9621c` | PASS | PASS | 0 | 0 |
| 555 | NFL Quarterback Club II (NA).gb | `ca4cab26f1ebdcb80cda1b719f90ce6403e6e62e544392446383bfe17bf6e43d` | PASS | PASS | 0 | 0 |
| 556 | NHL '96 (NA).gb | `fd41bdda502445ba367c1e21f13800456f0c279ba69b5053d52b24a9d54f1541` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 557 | NHL Hockey '95 (NA).gb | `b35559713631953f627137c1ba15674b07e01d7180bda93ec8daf31616328462` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 558 | Nick Faldo Championship Golf (Prototype).gb | `8cd281938caa606bacbb988e7f506e90e14ac182087a74decdef514757c7c30f` | PASS | PASS | 0 | 0 |
| 559 | Nigel Mansell's World Championship Racing (NA).gb | `b575529175131b256c6f3a2241084839d794d2aefeb152375c0eaad29d92b534` | PASS | PASS | 0 | 0 |
| 560 | Nihon Daihyou Team - Eikou no Eleven (JP).gb | `c1046822c69a9e500e971db2b72c9ba435480550b96ef77dc74ca232760e7b9e` | PASS | PASS | 0 | 0 |
| 561 | Nintendo World Cup (NA).gb | `ea284fad45e612ab2fcd721152ab815fe8e58062155ab6e182195f637d7b6da4` | PASS | PASS | 0 | 0 |
| 562 | NIV Bible & the 20 Lost Levels of Joshua (NA).gb | `662ea71ce31d7e3a8a4869d61863b61e786eaf9d16b9c3bcefe38934dd7beb0d` | PASS | PASS | 0 | 0 |
| 563 | Nobunaga's Ambition (NA).gb | `79b35e46b8258cccf8a858b6d66caf16855399fdc54bb1c0a5342e409908363f` | PASS | PASS | 0 | 0 |
| 564 | Nontan to Issho - Kurukuru Puzzle (JP).gb | `afc2ef7d405114c696135f115966638609dc8470dac76e00f3614c6e37a26a55` | PASS | PASS | 0 | 0 |
| 565 | Oddworld Adventures (NA).gb | `52ad82cb79d557d37c4fd92a9782c594f49340d493f007900b901b3aa232bb9e` | PASS | PASS | 0 | 0 |
| 566 | Olympic Summer Games (NA).gb | `22034200e0ec0ec7d88a408589d667004942fd9e0a004d8920e575911a8f350c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 567 | Oni IV - Kijin no Ketsuzoku (English Translated by Akujin, Rev 0.30).gb | `147c684c33a8ae711398c172e49db7890b5aea71f5caf212bc44edfb32eab5a0` | PASS | PASS | 0 | 0 |
| 568 | Othello (EU).gb | `96a92e09412346a26aceafe5a42dce4480ee7d72d1ed89948aead96c74a85c4b` | PASS | PASS | 0 | 0 |
| 569 | Othello World (JP).gb | `c8df19a1b185733fbbf00660fe502658f4d6deb0d72d4591041175375f0a0ecb` | PASS | PASS | 0 | 0 |
| 570 | Otto's Ottifanten - Baby Bruno's Alptraum (EU).gb | `bd2e9714abcce6d78758524d065138ca284ac29abcb4458c556ed26bb774c74e` | PASS | PASS | 0 | 0 |
| 571 | Pac-Attack (NA).gb | `0f174c449dfe690d722b9455d21250991dc5ba3b6560b697cb00a66571af18c0` | PASS | PASS | 0 | 0 |
| 572 | Pac-in-Time (NA).gb | `3470bad66d47167926c52c724f425189b11150241ad28f5ead329fb936ebc746` | PASS | PASS | 0 | 0 |
| 573 | Pac-Man (NA).gb | `d07986785d76db33e96ccbbe840ac962542f1c359e5b896e6478afd5cf9586b3` | PASS | PASS | 0 | 0 |
| 574 | Pachinko CR Daiku no Gen-san GB (JP).gb | `dcc94de047a986b64a7a5c31abd76adcddf15fdb868ef0e242227d4b5a552333` | PASS | PASS | 0 | 0 |
| 575 | Pachio-kun - Puzzle Castle (JP).gb | `8044f4cb877f55130522bd95fb290bdb8d346e29363f023402f78e4d7846bca5` | PASS | PASS | 0 | 0 |
| 576 | Pagemaster, The (NA).gb | `8b81c75dd11e24ba5e1d2f439a6fabf7313024829df397409a20dd37995122cb` | PASS | PASS | 0 | 0 |
| 577 | Palamedes (EU).gb | `0923fff2557fee64b746502b29ac03fb14d8d4664b9f8ef5b24aaa1052f1332a` | PASS | PASS | 0 | 0 |
| 578 | Panel Action Bingo (NA).gb | `014909bbaaa44f780ea73046b0322e566895d25624fec570d869b39c58bd1d1d` | PASS | PASS | 0 | 0 |
| 579 | Panel no Ninja Kesamaru (English Translated by Zynk Oxhyde).gb | `26c236a71f1646a3f7c9eac5d8e3ad1275a94d0bf771e0b411fe39c92d9f5349` | PASS | PASS | 0 | 0 |
| 580 | Paperboy (NA).gb | `a08126e93954d5fb59b5555219715d39b67846668cfdaddf97c42ca072fe5462` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 581 | Paperboy 2 (NA).gb | `5c357df199e755eae719588a3424d49bc5212289922f11968e47954276941d6a` | PASS | PASS | 0 | 0 |
| 582 | Parasol Henbee (JP).gb | `5e3c31f60b09dd31dc957f81bcd5187a771eee65fb58c5586feba0dbe244c3d6` | PASS | PASS | 0 | 0 |
| 583 | Parasol Stars - Rainbow Islands II (EU).gb | `1faa4b3ead3c0f7910dfea30ac3ef6f8e66a3a96ee5028b8a86142a4417b10ba` | PASS | PASS | 0 | 0 |
| 584 | Peetan (JP).gb | `8e7f33cf2d5b603f205254629ae7e5a2c6712a9a5ebee6188c6582b0d711fee1` | PASS | PASS | 0 | 0 |
| 585 | Peke to Poko no Daruman Busters (English Translated by Aishsha and Stardust Crusaders).gb | `4ac049e47da162a79a53a4ffaaa2f181dcbf98e48b59b4d5ef5af08ef14e6ea7` | PASS | PASS | 0 | 0 |
| 586 | Penguin Land (JP).gb | `b5c0c1e3bc4ee2f1ca3cba1bed9483707f4ab72b87e517ca80f1bbb612fd86cd` | PASS | PASS | 0 | 0 |
| 587 | Penta Dragon (English Translated by HTI).gb | `c46365ff6a6cb8c68a6291ea22fc875354ef970c5e10f4ce34e8654fbf163fbc` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 588 | PGA European Tour (NA).gb | `ccdab388a87b8bd813b457f8bb46f579cd7795b49010c840529a7c0b889bf13f` | PASS | PASS | 0 | 0 |
| 589 | PGA Tour '96 (NA).gb | `84ab263f0771e3c802f43ac0f131eb7983aa201adb9f24ce1988b5a62f7af3a1` | PASS | PASS | 0 | 0 |
| 590 | Pierre le Chef is... Out to Lunch (EU).gb | `de3082f020200de1478e9b55033ccdd41aee464d7a427daeb4a665f7a9dd09ad` | PASS | PASS | 0 | 0 |
| 591 | Pinball Dreams (NA).gb | `ec2420a8d1b129379435e9a217ef8e6be7fcece10a17d72affa8b1b2449888cb` | PASS | PASS | 0 | 0 |
| 592 | Pinball Fantasies (NA).gb | `f8553970aa60e1645a5e4044f342e723247800a9835a7e066318229c478c6441` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 593 | Pinball Mania (EU).gb | `54c67dfd244d40e8fcab98d1f47f14c22c143565010d04519f589a27a3b8bb6a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 594 | Pingu - Sekai de 1ban Genki na Penguin (JP).gb | `d9f4d20b6bdd891e8018f1241cfca09c95b5aa9eda5e92d36fc793d2eb4c2b63` | PASS | PASS | 0 | 0 |
| 595 | Pinocchio (NA).gb | `fddf9b0ebdc5294554339b59dd9b949286e5281bf81f05bc4c1759844effc0a9` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 596 | Pipe Dream (NA).gb | `4cb04f7e7d444732240e43c72d054dc2012fe28db43b40fc4ecf45858f3f73db` | PASS | PASS | 0 | 0 |
| 597 | Pit-Fighter (NA).gb | `6b56c201fbc8ebfd69521c9eb055a0fa589e315858dda52f287939f8049e5da1` | PASS | PASS | 0 | 0 |
| 598 | Play Action Football (NA).gb | `027a8bb2843c3f96373ca60830f58fbc2fcf15d51756649e002b87a97f438a41` | PASS | PASS | 0 | 0 |
| 599 | Pocahontas (NA).gb | `a11401735f5f16a7a9a7582cbd134ac7c467290278dedf7981bc899ec170619e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 600 | Pocket Bass Fishing (JP).gb | `79732ec0761297a60ca25fdaa0d910625df15beef47c39676dcb86d5ef13a681` | PASS | PASS | 0 | 0 |
| 601 | Pocket Golf (JP).gb | `2ed01286401bce6a4c01204dcacb22b333d1c08dcae3bce4ee8c7b6867f1f45a` | PASS | PASS | 0 | 0 |
| 602 | Pocket Monsters - Midori (English Translated by Dracrius, Rev 1.0.1).gb | `40f01b6ffbd8845c7e337c655df4729a3084636111bb99bce90d752d0eeab1e0` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 603 | Pocket Puyo Puyo Tsuu (JP, Rev 1).gb | `b162662fdcfefbe6630b60eb8a57b454e361c9f0612b52d18f311744337cacbe` | PASS | PASS | 0 | 0 |
| 604 | Ponta to Hinako no Chindouchuu - Yuujou Hen (JP).gb | `8457b468598c4142511e2994f08e80d30a301f788651c1e1bc677ed19f84f150` | PASS | PASS | 0 | 0 |
| 605 | Popeye (JP).gb | `ea5931abb52ecc81153e654f97064fc73aec9e74d0cd541654ce4970658dfaea` | PASS | PASS | 0 | 0 |
| 606 | Popeye 2 (NA).gb | `4a1c9750f77deffb8e003b8938d2ffe5f520fb43143aedd309909b8a9907856d` | PASS | PASS | 0 | 0 |
| 607 | Populous (EU).gb | `22d0895001c8d29834b929f2f538ec476970d9dabd546116b50f4880a31c56a7` | PASS | PASS | 0 | 0 |
| 608 | Power Mission (NA).gb | `0be0eab050e8d5ddb8a01c895c1f46d85163eaa2820f44cd9d86e11c2014cd42` | PASS | PASS | 0 | 0 |
| 609 | Power Racer (NA).gb | `db2c1bd50e6a3503ce7d7a8405083dadbef47d9e9140f848162734aac7ca115c` | PASS | PASS | 0 | 0 |
| 610 | Prehistorik Man (NA).gb | `b81ff42ea4168aed1f8da3b36a61d1c6d6d6a646268aebee0a7c75dc1c26814e` | PASS | PASS | 0 | 0 |
| 611 | Pri Pri - Primitive Princess! (JP).gb | `5080f24eaf0f6c21d0e82b315a4e194b6c90d4ce8737844a855c62047cb6fe18` | PASS | PASS | 0 | 0 |
| 612 | Primal Rage (NA).gb | `0a23aa9c6e6eb1f281b5685736f3886cbf1309dc44c8379dde78c46f44e207f9` | PASS | PASS | 0 | 0 |
| 613 | Prince of Persia (NA).gb | `f0e857de436c5d2abaf56be408b9fe9c2845652227e413e00d5995d19c6be39b` | PASS | PASS | 0 | 0 |
| 614 | Prince YehRude (TW).gb | `fd65e5be14f6b0dcb517b61847c4688640b5ce18eb21f0b942ac2c3574e21cb9` | PASS | PASS | 0 | 0 |
| 615 | Prophecy - The Viking Child (NA).gb | `e1b69e85caebf764bfa6cece5c1d33b67b370cf055480f309644b937e4a7ebdb` | PASS | PASS | 0 | 0 |
| 616 | Punisher, The - The Ultimate Payback (NA).gb | `4e318ddf8c7d11236ebc4ce998171b285ef5163a56861540c8dceaef277a9f43` | PASS | PASS | 0 | 0 |
| 617 | Puyo Puyo (JP, Rev 1).gb | `783e1176c18c0a89393b32596e2c70bb71bd8213d4e4cbd50c009767ccb62b6a` | PASS | PASS | 0 | 0 |
| 618 | Puzzle Nintama Rantarou GB (JP).gb | `574d794dd7ebfae993188a781ec9eb99dc6059bc523a68366ee9c427d34cf2d8` | PASS | PASS | 0 | 0 |
| 619 | Puzznic (JP).gb | `bf4847f1b6e6a3f490366aad3a8fe4a779e1ee208df7575986ebd67747c4e591` | PASS | PASS | 0 | 0 |
| 620 | Pyramids of Ra (NA).gb | `567aef8ea27486a4fa38ef4a4ae6ebae2a9138dc8a6a675d155895936e1318d8` | PASS | PASS | 0 | 0 |
| 621 | Q-bert for Game Boy (NA).gb | `d049bdb43d9dc02fec2e8a6e262ae48b877acdefa5010fed984546801df5616f` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 622 | Qix (NA).gb | `ed110933b5a41ed89d2b980e6e984733833fa6b2c15e5235eff1f5df54175df4` | PASS | PASS | 0 | 0 |
| 623 | Race Days (NA).gb | `4b536434e9f7f52946d8b40a6c07e766b0d71205ba6b4c616aa72a6d226d63c8` | PASS | PASS | 0 | 0 |
| 624 | Race Drivin' (NA).gb | `8a63d8a1da39f3b4c371590f6e6b38f9b8bcb5a61bba9fd5c5356d69dfed4a94` | PASS | PASS | 0 | 0 |
| 625 | Racing Damashii (JP).gb | `90ee92718eb239d959263274854b41a17f01f2aaca8fc1476c91c4514c7884a1` | PASS | PASS | 0 | 0 |
| 626 | Radar Mission (NA).gb | `b3f2838cb64dfa12f93ab4767c3b0786cba0993015fefe1f592146f9d8f47d40` | PASS | PASS | 0 | 0 |
| 627 | Raging Fighter (NA).gb | `9e30f9c36cfa1bc1fd6f111fa38a43f3c5907c26d81a65309279eec54a3d05d6` | PASS | PASS | 0 | 0 |
| 628 | Rampart (NA).gb | `ad5d681fa599b6cf9dae135c304317ac41f33bee0a5a583d7fa2a178ca66506f` | PASS | PASS | 0 | 0 |
| 629 | Ranma 1-2 (JP).gb | `bbdd2ad8b46c838672f2e31da59fb2de631024348cdf9a326274132c6c1d7491` | PASS | PASS | 0 | 0 |
| 630 | Rap Quest (Prototype).gb | `2891674fed48ce65263798294fcb87d0d4dfcc56998203394ec1ad2466afadb4` | PASS | PASS | 0 | 0 |
| 631 | Ray-Thunder (JP).gb | `8718e1304d84d851a33a22f17f6e9cd46134426973111277dee7a396c88937e4` | PASS | PASS | 0 | 0 |
| 632 | Real Ghostbusters, The (NA).gb | `2fbb8469ee2667af60f785498c40601f714538600aed333a285bd3d4384212b3` | PASS | PASS | 0 | 0 |
| 633 | Ren & Stimpy Show, The - Space Cadet Adventures (NA).gb | `46cfbba977f7d4cb8df51d5cb51f00dc0a4d9c129868a1ed88f2b0fa97454905` | PASS | PASS | 0 | 0 |
| 634 | Ren & Stimpy Show, The - Veediots! (NA).gb | `7b55d0c65c8e7a2f1343ec6860b05cb621843d58f30033f21ce2975272888893` | PASS | PASS | 0 | 0 |
| 635 | Rescue of Princess Blobette The (NA).gb | `61d632a2e17526cc55cc8e107abaf9aa11830cd4dd94c0b0f94d10a12a0c9f71` | PASS | PASS | 0 | 0 |
| 636 | Reservoir Rat (EU).gb | `839a31f3d5a2a880b67e4c295924706f1fb5cb82af24b911d60e76f13c2229b8` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 637 | Riddick Bowe Boxing (NA).gb | `1feb4371cc4a02ebf563b545b34b47047bf051d46e85b5ca77f8629cbf51e2bb` | PASS | PASS | 0 | 0 |
| 638 | Ring Rage (NA).gb | `220ed791d1f483668cef33ce2ec10720622176ae411be376df628840bd4376f3` | PASS | PASS | 0 | 0 |
| 639 | Road Rash (NA).gb | `e430ed00161ec7e0676985e8b09f0f92ce766c52fdf79178e3a61a8d64bfe1f8` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 640 | Roadster (JP).gb | `320835f792a7b1c5674a119b1c7eea4397b5e365a7487774f669acde62d3f7e0` | PASS | PASS | 0 | 0 |
| 641 | Robin Hood - Prince of Thieves (NA).gb | `2fd6cc8f52e0c5f665b5c70368e4594aa93a4cbda7c76fd9c3ecc2b0724a5785` | PASS | PASS | 0 | 0 |
| 642 | RoboCop (NA, Rev 1).gb | `02673c553bc99394b34e3420630621a65c1f920a9e7b2ec97a1d838866353926` | PASS | PASS | 0 | 0 |
| 643 | RoboCop 2 (NA).gb | `c6d02170734d6b533d4599b6fca10ac83141e5ffe4902c4a98001aa61c00dffc` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 644 | RoboCop Versus The Terminator (NA).gb | `9fb0e41e4c8afe737a688dbdc1b6f7019874f7e9ef4c0a27cba2b8be329ce45b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 645 | Rock'n! Monster!! (JP).gb | `a4d68a430c011b0a8a0f845356ab2afa4a1092f9e1555e4e9aeaf6a6075512a6` | PASS | PASS | 0 | 0 |
| 646 | Rockman 8 (TW).gb | `b0273f279b547ed8639b26cea19ab0e45634827da0a404b900f4fdfdb0d4ae75` | PASS | PASS | 0 | 0 |
| 647 | Rodland (EU).gb | `c1f32cdfc6350126afe223dcaf11fd848a2616e4d6b21976c9753cee54419f8d` | PASS | PASS | 0 | 0 |
| 648 | Roger Clemens' MVP Baseball (NA, Rev 1).gb | `896af35d822c6f98d1748d16127fe61c9be658f40e8378c317a52a7a07f82182` | PASS | PASS | 0 | 0 |
| 649 | Rugrats Movie, The (NA).gb | `9d0e2b2a7dd3dc5e0578a9e2549a7267333c138f1a56f867dbf63eb04a436e5b` | PASS | PASS | 0 | 0 |
| 650 | Sagaia (JP).gb | `7ddb7a972c2aee5af6240f6f4cd46fcef68bfaebd5d68216c6712a42ebfa147b` | PASS | PASS | 0 | 0 |
| 651 | Saigo no Nindou (JP).gb | `5c271bb56e9d77773dd72e8fb30a00b9aa035a4461b2432bd0db5991022bd4a2` | PASS | PASS | 0 | 0 |
| 652 | Sakigake!! Otoko Juku - Meioutou Kessen (JP).gb | `011d618175d853a92742867128378c81b35844bc872c31de3a1a66efe118fc9a` | PASS | PASS | 0 | 0 |
| 653 | Same Game (JP).gb | `31cefe15fdcc59750dfaf1a9fa8bd8a0c649afd94a1de74d84e4814b74f2e760` | PASS | PASS | 0 | 0 |
| 654 | Samurai Shodown (NA).gb | `e0a07f84198e062c9ba8d617ef15679ba044f96510e5c62309ea1f743499a2c9` | PASS | PASS | 0 | 0 |
| 655 | Sanrio Carnival (English Translated by Six Feet Under, Rev 1.2).gb | `1df1d2d6b5d82c926070209827551fca0d0c5190c70192f0ddd0d734de299620` | PASS | PASS | 0 | 0 |
| 656 | Sanrio Carnival 2 (JP).gb | `865f9b0575c59adca904f5e138845efff2e2e2ba690b22ecb291a2b0baf337cf` | PASS | PASS | 0 | 0 |
| 657 | Sarakon (Prototype).gb | `d2265d5b95bdf573d7ccff0914bef88c256d01c54bca1b28d6245cecbeb23e37` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 658 | Scotland Yard (JP).gb | `433edaf6cc16daefa7ab3ce75a73fcd2486765837654692a2aa0e7ec7de0038b` | PASS | PASS | 0 | 0 |
| 659 | SD Hiryuu no Ken Gaiden (JP).gb | `ebbf2ff857439f1b364953d1fe80edeb78e568acb8f8ad7fd388717100f6f3bb` | PASS | PASS | 0 | 0 |
| 660 | SD Hiryuu no Ken Gaiden 2 (JP).gb | `f1bbcb6be3dd97712be6c22749ab497cf21df3d3cbb2498b720356c58e5df56d` | PASS | PASS | 0 | 0 |
| 661 | SD Lupin Sansei - Kinko Yaburi Daisakusen (JP).gb | `01c54794191aa9e44d05844ca8fd4fec33dda300371d75a5ce30c2ccf4fb287b` | PASS | PASS | 0 | 0 |
| 662 | Sea Battle (EU).gb | `239e24bd788b53a365b0394b401b0eb2c12f4aa4fc54db450db964bee990c3c8` | PASS | PASS | 0 | 0 |
| 663 | SeaQuest DSV (NA).gb | `384885e8eb8c7396a8c7df08729f61022cc740b3234a8d35bebe17cc7aef3c71` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 664 | Sensible Soccer - European Champions (EU).gb | `fe55957145003683b7abce6d32d9d96cf476d1169d221f36a95fb6cbed727c7f` | PASS | PASS | 0 | 0 |
| 665 | Serpent (NA).gb | `52924262f2c60fc1c387a92bfdb43835c84968daf4ba465e7cc6627774e7b8a5` | PASS | PASS | 0 | 0 |
| 666 | Shanghai (NA).gb | `8068158a4868eea9a8148e5d239ede5c97ac0eeba8609327175b998a0c448d3c` | PASS | PASS | 0 | 0 |
| 667 | Shanghai Pocket (JP).gb | `d4673edc82269460cb22b4bcae3ceb5127841d0e52c45d02a1f6c7fbd38fcfb2` | PASS | PASS | 0 | 0 |
| 668 | Shaq Fu (NA).gb | `4a7e58f1d9c08e6ce5f704d7c48532c38a88c2f35b302bda095dfc1eb1475dc8` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 669 | Shikinjou (JP).gb | `2ea960dc23af63a82da3a568936874b74dc1d39b0322d5a92eccd5d01e553ef1` | PASS | PASS | 0 | 0 |
| 670 | Shin Nihon Pro Wrestling - Toukon Sanjuushi (JP).gb | `ac53ccf8a6ca8d0c1afd4bc193035cb21dd0faaf5c2df1db847a7acb06bc5e49` | PASS | PASS | 0 | 0 |
| 671 | Shisenshou - Match-Mania (JP).gb | `dd1782d1834b06caef644ad0f6c399fc9af86304083553434a59eb7271fe0cb3` | PASS | PASS | 0 | 0 |
| 672 | Shuyaku Sentai Irem Fighter (JP).gb | `5f3757f034cf9cfd83e03b917ad028fea9c4deba6d1dd58de70e3d94225638bc` | PASS | PASS | 0 | 0 |
| 673 | Side Pocket (NA).gb | `788ec95fcd99650557175e1cd10a2a1cea7b5200e9d5164b82bb184ee4c63c19` | PASS | PASS | 0 | 0 |
| 674 | Simpsons, The - Bart & the Beanstalk (NA).gb | `c8979ad731912452dabedff2c9fb23b19aa68cfdedbf5e99fec902547ce1bb76` | PASS | PASS | 0 | 0 |
| 675 | Simpsons, The - Bart vs. the Juggernauts (NA).gb | `6ecab90879e06226ed6b2f6bdeb2d3ffa0736ee77c2132891083671465dd6934` | PASS | PASS | 0 | 0 |
| 676 | Simpsons, The - Itchy & Scratchy - Miniature Golf Madness (NA).gb | `534478ebd2558ab6a871540062fadbb0ea27808d7f6860942b2e6805fd15e87b` | PASS | PASS | 0 | 0 |
| 677 | Skate or Die - Tour de Thrash (NA).gb | `ed2947d152cb5d15209790e51103d797976e12e5aec194c2308a962b6d407e52` | PASS | PASS | 0 | 0 |
| 678 | Small Soldiers (NA).gb | `3edb1313969994ee6769023e3837b07bde7748cda28e5fce48583611da37c23f` | PASS | PASS | 0 | 0 |
| 679 | Smurfs Nightmare, The (EU).gb | `39047ae2fb663705029b94c22a1bfc5cfecc7a1780374f4cd0adf9717cd481a5` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 680 | Smurfs Travel the World, The (EU).gb | `b836019fec85c398ae252c8acea4ae2a44874ec44d26c1af5812f8549b681e56` | PASS | PASS | 0 | 0 |
| 681 | Smurfs, The (NA, Rev 1).gb | `5d9c9ce079923b92034c7c2d172b5abfad9ec37332102cb247ea849393db9a99` | PASS | PASS | 0 | 0 |
| 682 | Sneaky Snakes (NA).gb | `c088f89d07e651e9e70f4f64e61d0502773b464bd6ba69d5350c5e12d27444e8` | PASS | PASS | 0 | 0 |
| 683 | Snoopy no Hajimete no Otsukai (English Translated by Zynk Oxhyde).gb | `8246b01bb3db6a358834fef91bcd65e526034bc4a904052bd3207b5f725b143f` | PASS | PASS | 0 | 0 |
| 684 | Snoopy's Magic Show (NA).gb | `a1e0c6d8385ab8c39569217f28cb335ccac8c85d31e01c9a2343c79494164478` | PASS | PASS | 0 | 0 |
| 685 | Snow Brothers (NA).gb | `aba1654c1ab347a08d3f2bf9d175e8f4881334d152f9cea9bf86125522cbbf6f` | PASS | PASS | 0 | 0 |
| 686 | Soccer Mania (NA).gb | `5e7dcd31f78995148bf5c23efede2f0373c57d56278e551de2ec7e37ce7ebb4a` | PASS | PASS | 0 | 0 |
| 687 | Soldam (JP).gb | `5186601d0e64f509c06f9961f8c2d59dd35fc058e679b04302061452acadd334` | PASS | PASS | 0 | 0 |
| 688 | Solitaire FunPak (NA).gb | `3d6fd2f730d66266215b06c7d40ebd060aca9a48f8117d25a4411fa5d644ff57` | PASS | PASS | 0 | 0 |
| 689 | Sonic 6 (TW).gb | `21d0c939ab8328349ab86a8839117bd44bcb6dd5c6cecde50ccb190fb2110322` | PASS | PASS | 0 | 0 |
| 690 | Sorcerer (Prototype).gb | `a31bb8d3f0cbe0eca256177882420b7223e24fbbc8f92b313eeaf0342cd7ca0f` | UNVERIFIED | PASS | 0 | 0 |
| 691 | Soreyuke!! Kid (JP).gb | `2cf783fd58eceecfdeebff50ed27a8006896a2f7025c99d2f2db0a715a48f884` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 692 | Space Invaders (NA).gb | `1d272eb5ea816c24a6dc8a6c09e3068f1948a636bd9a7e4b7f9cb23aab609d79` | PASS | PASS | 0 | 0 |
| 693 | Speedball 2 - Brutal Deluxe (NA).gb | `7b96653450c5fb4522a77d46ecfa50d479b3dac28bafb1a13e416e43c42caae3` | PASS | PASS | 0 | 0 |
| 694 | Speedy Gonzales (NA).gb | `5bfae99484fe74c42b55a0dd8835861cfeb7d05590882aab8f4253e4e7138b92` | PASS | PASS | 0 | 0 |
| 695 | Spider-Man - X-Men - Arcade's Revenge (NA).gb | `0e700bc3168f51b22b0c0c6768550198e293ed01a83c6d233c26192ea688bdde` | PASS | PASS | 0 | 0 |
| 696 | Spider-Man 2 (NA).gb | `89c4151a31f00dc0f20133ee5ec8f71f3023331de93e017e97d66dc497eb2aa9` | PASS | PASS | 0 | 0 |
| 697 | Spider-Man 3 - Invasion of the Spider-Slayers (NA).gb | `664dae41e2d08070ead51e76c2d6865e52a122566cf79203b7c6c496968ded6e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 698 | Spiritual Warfare (NA).gb | `203505dd790ff1937cee3005bbaf671149f507caf836db43ee561deb30cb3a02` | PASS | PASS | 0 | 0 |
| 699 | Spirou (EU).gb | `6c7e8b59255dc27bcc55af21ceb80ab14876c2009ae901f369fca9e8501ff70d` | PASS | PASS | 0 | 0 |
| 700 | Splitz (EU).gb | `31b92ae1c10e59372e14fe78cda20556d6ceba86930c60cc2a6bab8100f3a4b5` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 701 | Sports Illustrated - Championship Football & Baseball (NA).gb | `7068cf0b73854963c1905eaf8df232a22d958e0283a4b32a64685e1db09d54c9` | PASS | PASS | 0 | 0 |
| 702 | Sports Illustrated - Golf Classic (NA).gb | `d5b9424faacc444df913c46329daef029b174093c8204ac76b86618373b2fb71` | PASS | PASS | 0 | 0 |
| 703 | Sports Illustrated for Kids - The Ultimate Triple Dare! (NA).gb | `c185d0c597d539768b6d8d804e62c7c7869aa458e935056ebde14cf79731e96c` | PASS | PASS | 0 | 0 |
| 704 | Spot - The Cool Adventure (NA).gb | `3c1dd17404a2387bed143956121a87426fb87592596720c08d51a35d5fec63d2` | PASS | PASS | 0 | 0 |
| 705 | Spot - The Video Game (NA).gb | `252516e4dd77c011163016b633bcb6d961948c202bae86f1996f4dd1838e6316` | PASS | PASS | 0 | 0 |
| 706 | Spy vs. Spy - Operation Boobytrap (NA).gb | `f0f1f547332965963ae2f8b3f3b5fd62203e0690cc0299d38e1a3aa56f6a263b` | PASS | PASS | 0 | 0 |
| 707 | Square Deal - The Game of Two-Dimensional Poker (NA).gb | `5b6bdf85e9083f328449b1316f5dd9c2789f4a57bdac5b16d74fe10bbea1b03c` | PASS | PASS | 0 | 0 |
| 708 | Star Sweep (JP).gb | `bb3e8ff09097b213f10283099dfd131aade9d6818f139d2dfb1ca351a7959040` | PASS | PASS | 0 | 0 |
| 709 | Star Trek - 25th Anniversary (NA).gb | `ddb104cc59d5391cd5954e884c9e8f41f90b3ae6c35b7b77de845c63d1245270` | PASS | PASS | 0 | 0 |
| 710 | Star Trek - The Next Generation (NA).gb | `9c08d6bdf045668d64934c7cc773bb2353ec15e9dc3e3f5d8ea2e02f2a22be40` | PASS | PASS | 0 | 0 |
| 711 | Star Trek Generations - Beyond the Nexus (NA).gb | `2085a11062131fd64c2bc836200a6e203c0bd45909d193c8ad82c0f79f2c025b` | PASS | PASS | 0 | 0 |
| 712 | Star Wars (NA, Rev 1).gb | `748207e8ee61d86eba84a3ff49b618a1e11c0c3f8ad64dff2f12f3a00f5dd69a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 713 | Star Wars - The Empire Strikes Back (NA).gb | `a62719fa767547a11ac20e0ad5d1fd43b68f92908a5c81dd3aba95f921458c51` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 714 | Stargate (NA).gb | `2cdf2edac4e6230e063c867c60f92d5bb5f37969a19a32fb65c33fe9fafaa378` | PASS | PASS | 0 | 0 |
| 715 | StarHawk (EU).gb | `3123e4bcd304d84819c589775db3bf4a2b4fa6d23209b3da691ea7eda6045037` | PASS | PASS | 0 | 0 |
| 716 | Stop That Roach! (NA).gb | `480ba45131feb1e926789ae61342c087f46cbc7e4870312db0d2898a64ad1e5f` | PASS | PASS | 0 | 0 |
| 717 | Street Fighter II (NA, Rev 1).gb | `8730c69cb2aa82260ac07257e0e29d61f598de2f8fa3e65da1d694790fa5db16` | PASS | PASS | 0 | 0 |
| 718 | Street Racer (NA).gb | `ac011e9750a737476c9c4c81a91a9ea7deeb8eee5716b0a5fa2b8ca0716cfc82` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 719 | Sumo Fighter (NA).gb | `201aec9eb615f1434100e0db39d6039e3f80670a680b8af9df15915315c170b1` | PASS | PASS | 0 | 0 |
| 720 | Sunsoft Grand Prix (EU).gb | `9e059fe2bda5a58ddcd2edc989e74d7d8b6a8450275eb1577373413bc2ad9e84` | PASS | PASS | 0 | 0 |
| 721 | Super B-Daman - Fighting Phoenix (JP).gb | `df821b2574bbe93061b62d85e7237fbc7c7ece631a4c0a9d2df91d2408ae0894` | PASS | PASS | 0 | 0 |
| 722 | Super Battletank (NA).gb | `79da9658fdd3b92910f0a63ba6c7a45fb680b0e0ebe03ad1ed982d3dc92edae1` | PASS | PASS | 0 | 0 |
| 723 | Super Bikkuriman - Densetsu no Sekiban (English Translated by Eien Ni Hen and PentarouZero).gb | `5b602b668edbad4db7cac06a70f544bb34478ee3516f11b2369bcd9ffd834d32` | PASS | PASS | 0 | 0 |
| 724 | Super Black Bass (NA).gb | `5e5cc926d9cc82dbe77808925ab4fb677223ae539e66aa451ee90204b3d5aa9d` | PASS | PASS | 0 | 0 |
| 725 | Super Breakout (NA).gb | `f607ad68fdfd8cbaabe554fea2075050a7055f0fafef9a0fd2825a67b2fd038a` | PASS | PASS | 0 | 0 |
| 726 | Super Chase H.Q. (NA).gb | `dab87fd694aa1358278b4850371ff1303dea2295b7b7cc14842c969014a73fb1` | PASS | PASS | 0 | 0 |
| 727 | Super Chinese Fighter GB (JP).gb | `137bac4650f234b571eef67fcb05cc137ef0aca4300389c2b6e5aa96fe9497fe` | PASS | PASS | 0 | 0 |
| 728 | Super Donkey Kong 3 (TW).gb | `2ccfaebcb07e8da9ec1112117820c648bb59a6b32f3c1790c91f7fe364a718f0` | PASS | PASS | 0 | 0 |
| 729 | Super Donkey Kong GB (JP).gb | `2aa98088f22cf9affc314bf526558f1f458471d9323c8d4f9830188627f555b9` | PASS | PASS | 0 | 0 |
| 730 | Super Hunchback (NA).gb | `ee865237b932c633347aeb8ac03fad9604d704cc87c9237f252c46d0212be530` | PASS | PASS | 0 | 0 |
| 731 | Super James Pond (EU).gb | `d53758c06b940d9e91fe343ea6e55aa365c25dcced7bc34b55283522f505260a` | PASS | PASS | 0 | 0 |
| 732 | Super Kick Off (EU).gb | `15ea5927f2d7c91fe243da014dfcb0ef9248637842fab81f4954aa50e3c7eca3` | PASS | PASS | 0 | 0 |
| 733 | Super Mario 4 (TW).gb | `ae7196684c710b312fb2dfabf7c7bfb41950448062df104f558fd32d32146ebe` | PASS | PASS | 0 | 0 |
| 734 | Super Mario World 7 (TW).gb | `1c56fbd2649b2f8f2c42e71463fb9cae2d0c89a3e5242391685bb09fbbff05bd` | PASS | PASS | 0 | 0 |
| 735 | Super Off Road (NA).gb | `91bd1f24827bde4dbb58ead76a8b4e5a507431ec9b6bbc7ef9473b852538a4d5` | PASS | PASS | 0 | 0 |
| 736 | Super Pachinko Taisen (JP).gb | `d454961351aa59d1d1e925884d55722ec0dd5f9cc40daf7a05e5002970fd8c9a` | PASS | PASS | 0 | 0 |
| 737 | Super Robot Taisen (English Translated by Aeon Genesis).gb | `c7fe5e0dfd058310f7a185af0acc456331bd6444148a07a0b0112cbaefd3e5ab` | PASS | PASS | 0 | 0 |
| 738 | Super Scrabble (NA).gb | `ecafe4e6ab5f201b8a74cc6e79798c3aae5023f86df93996f1f67e4c60d3bc4f` | PASS | PASS | 0 | 0 |
| 739 | Super Star Wars - Return of the Jedi (NA).gb | `3df76e57f86da7036f396bfbbf6b767e02bf3a8912b6ca2b469df83dabf5369b` | PASS | PASS | 0 | 0 |
| 740 | Super Street Basketball (JP).gb | `bd620a9ef60cab6b679c67fdfac266c8008572327a0b4e62f8cd93c754fb9cb5` | PASS | PASS | 0 | 0 |
| 741 | Super Street Basketball 2 (JP).gb | `154ed7320968e3714dbb95a7a623100b25fa99a791875e298da4a9f85aeddfa2` | PASS | PASS | 0 | 0 |
| 742 | Superman (NA).gb | `dbc0790f597b61f990e410ce9954a652ebd2cf91ca52ec4814982f8dc75d6c54` | PASS | PASS | 0 | 0 |
| 743 | Sutte Hakkun (Prototype).gb | `e98fbeec74c9e11aad1083300c810e9031fbce956e2dae32e84239fd5010a5e6` | PASS | PASS | 0 | 0 |
| 744 | Swamp Thing (NA).gb | `f522c83d9dc77825a8bd5933e0877173fcb260fe72c5b032ef38b109250a63e9` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 745 | T2 - The Arcade Game (NA).gb | `f55e542cc82dc5fbefc0fc5f42e95e882fba7895e73a8ff084ce7aa8408bdd85` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 746 | Taikyoku Renju (JP).gb | `0699a4677917abc9be3a5094f61af5b7c414f3878c9f3e25cc3ea2089bd1db95` | PASS | PASS | 0 | 0 |
| 747 | Taiyou no Tenshi Marlowe - Ohanabatake wa Dai-panic (English Translated by Stardust Crusaders, Rev 1.01).gb | `b0af225d8e878667f803534b78764c8d3f092099712a058464b6579ed7aac65b` | PASS | PASS | 0 | 0 |
| 748 | Taiyou no Yuusha - Fighbird GB (English Translated by Zynk Oxhyde).gb | `cf6d6586f3309e9ccf8df717f22e31857b54ddd7260cb752ed04baa68afbca29` | PASS | PASS | 0 | 0 |
| 749 | TaleSpin (NA).gb | `f20ef9ae0cf8c19f78d1446aa0c66b8e6b9d3ad64d4824cbaad8ad471b4b9a7b` | PASS | PASS | 0 | 0 |
| 750 | Tamagotchi (NA).gb | `4465bc27fa63411864e607cf7d3753792691d28c21ce818cd813ae3005cacdc5` | PASS | PASS | 0 | 0 |
| 751 | Tarzan - Lord of the Jungle (NA).gb | `731385527be39125a2044edbc46da9f5d9bc48cff7e320b213c45d77c5069067` | PASS | PASS | 0 | 0 |
| 752 | Tasmania Story (NA).gb | `e8c44c443ed4fddc2ba2e2d919acaaaa6ab975294c6351ebdd6657482a894db4` | PASS | PASS | 0 | 0 |
| 753 | Taz-Mania (NA).gb | `596787d9f1dfeef0151b20ce330ef78220e041d0a360b34dea75ce21c7cbb889` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 754 | Taz-Mania 2 (NA).gb | `8b5f65da035664baedd19c55ddfe06682e2dd7d45970bcb10917078c855aa19c` | PASS | PASS | 0 | 0 |
| 755 | Tecmo Bowl (NA).gb | `1f3c9ff627b0445e57a7425bc433c0476a0eeafe25ea5c6522b102d1ef8f875e` | PASS | PASS | 0 | 0 |
| 756 | Tekkyu Fight! - The Great Battle Gaiden (JP).gb | `fe76673214837f179cd340b99763da1834324383061b28d681b6f5c6ec589479` | PASS | PASS | 0 | 0 |
| 757 | Terminator 2 - Judgment Day (NA).gb | `5fa11359e8147b295bebd1e5631c7b96908c649d9d33fdc45a2dd3de8d69ca73` | PASS | PASS | 0 | 0 |
| 758 | Tesserae (NA).gb | `49c137648761153cd192152e2630c65bc3a202b27fdca360d0421b55b30f8e54` | PASS | PASS | 0 | 0 |
| 759 | Tetris Plus (NA).gb | `2526a8d3a5704d6bed3cd5cf64472ce77981f4adf98836066dcc19893c6053ce` | PASS | PASS | 0 | 0 |
| 760 | Tintin - Prisoners of the Sun (EU).gb | `04456f9204b0ed9c17781212ea64956aa17aaceccb38cd490b55211bcb7f88e8` | PASS | PASS | 0 | 0 |
| 761 | Tintin in Tibet (EU).gb | `3ef0bafa2d17a9f51c440cb8af1f227ec66559ee8780b83ebfe72daf8e6100a6` | PASS | PASS | 0 | 0 |
| 762 | Tiny Toon Adventures - Wacky Sports (NA).gb | `b811c654938a4f8648abe20ea215a2865e0dbb8f62c2c2adc7a53ff9620539a9` | PASS | PASS | 0 | 0 |
| 763 | Tip Off (EU).gb | `bb845953b8dfc950d2376f3a15cd2893297dbe68c6b1f33a5ba71d6a90f13db9` | PASS | PASS | 0 | 0 |
| 764 | Titus the Fox (NA).gb | `4d078174031509ca7b63c237e176e9f5c0aed88b42352ad23aee98a777d3a0d7` | PASS | PASS | 0 | 0 |
| 765 | Tokyo Disneyland - Mickey no Cinderella-jou Mystery Tour (JP).gb | `1d11bcd2f9297da7be0308da771f3a0b1af76a460e9c1f4f1770595706e22bf8` | PASS | PASS | 0 | 0 |
| 766 | Tom & Jerry (NA).gb | `fd44fdc2419f87a1cd5890fb407f2cdff172d0e56392e4af145cd0285dd3729f` | PASS | PASS | 0 | 0 |
| 767 | Tom and Jerry - Frantic Antics! (NA).gb | `bcd52c83f3662165baaeff2527fd221c04b734214d5dacb8cdda6fbcb95fbc3b` | PASS | PASS | 0 | 0 |
| 768 | Top Gun - Guts & Glory (NA).gb | `bb2f56c5035b47183c55b197bc380ea02df00dd733ce732d062f7c7695bd330f` | PASS | PASS | 0 | 0 |
| 769 | Top Rank Tennis (NA).gb | `b6d848f3311331f2a73e1705ee08017ba49c22d70746dc3c7979998682a27982` | PASS | PASS | 0 | 0 |
| 770 | Torpedo Range (NA).gb | `a8d9a65a523a5ff40c27d25f30a5eac19fc92edaf47e50b83387953b8083b47c` | PASS | PASS | 0 | 0 |
| 771 | Total Carnage (NA).gb | `13a6106b5548261764b0f0d676b07265e6ed37b4cf2f85fc763b05dde749eb64` | PASS | PASS | 0 | 0 |
| 772 | Toxic Crusaders (NA).gb | `d3f0d872da7f7b4b5b8bb6336f034c2c9abc18108af4c9ee00ee4190a282d609` | PASS | PASS | 0 | 0 |
| 773 | Toy Story (NA, Rev 1).gb | `815c45c7df1f952ee2991986cf20999b9c93e7a24011b4ed2919eb2e25b6ae56` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 774 | Track & Field (NA).gb | `eae3b192006eff607dffdae3d7720af579f85335be81e6cacb55276bfc32424c` | PASS | PASS | 0 | 0 |
| 775 | Track Meet (NA).gb | `1b5c95ceadfd10fd6f716e3960c3a3de0f414c13c6f49d7465225a5d3e6ab4ff` | PASS | PASS | 0 | 0 |
| 776 | Triumph (Prototype).gb | `8c7fe4e24c7f192041c66bf76a82917ea92c377c82d93b76f53e5c4364e9d1a1` | PASS | PASS | 0 | 0 |
| 777 | True Lies (NA).gb | `327ff2f48830dcdafad25c188f84159b327b4f535c97f37acf0e5bf93e9cd25a` | PASS | PASS | 0 | 0 |
| 778 | Tumble Pop (NA).gb | `3990c42543e74387c30ac935eb45067e291b4a5e93702d5520acd0e91d14f34f` | PASS | PASS | 0 | 0 |
| 779 | Turn and Burn - The F-14 Dogfight Simulator (NA).gb | `954ed263a5133c608636af442c4c0ade7f9b7dfdc768e7bfbf31d2528a8d7796` | PASS | PASS | 0 | 0 |
| 780 | Turok - Battle of the Bionosaurs (NA).gb | `0ca41e5faef09acc0f440ddb57624fb66cfb5f945145b7acc9390dd6ab07803c` | PASS | PASS | 0 | 0 |
| 781 | Turrican (NA).gb | `c1b0765cbfbd8f021891275fddf23fb73c5b0b40fdde4144781ed0bad7575e97` | PASS | PASS | 0 | 0 |
| 782 | Uchiiwai - Kyoudaijingi no Puzzle Game (JP).gb | `77c5986f6713875461028797d192f944cf1a2b3f1d55aecc72e434ab7b98a0f1` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 783 | Uchuu no Kishi Tekkaman Blade (English Translated by Strag0, Rev 0.99).gb | `3abe2b8d14dc3581d8160db6f2bd3662db948fc3542c7303b7efde24f8882e42` | PASS | PASS | 0 | 0 |
| 784 | Ultima - Runes of Virtue (NA).gb | `9008df8d950b4e6966b38218e43bc3baf9bad91ef44b271b558aee6f38c993d7` | PASS | PASS | 0 | 0 |
| 785 | Ultima - Runes of Virtue II (NA).gb | `60d23465ffb1a84cb8c72a51146fd3bf2fa2fc323424098d801622e6190af761` | PASS | PASS | 0 | 0 |
| 786 | Ultra Golf (NA).gb | `e7e08f451b0a247bf270025ffcc8f134da24e3883386718fc68f95fa29f96809` | PASS | PASS | 0 | 0 |
| 787 | Ultraman (JP).gb | `818dfa819862136567f2ad3677312d9e2b7ded16da481141c3fac7c4b2f0570b` | PASS | PASS | 0 | 0 |
| 788 | Ultraman Ball (English Translated by Suicidal Translations, Rev 0.99).gb | `6d94f5d9c74c0e635bf7149b3cc4027e36ee700d72cb4702ce7687a34bf82dce` | PASS | PASS | 0 | 0 |
| 789 | Ultraman Chou Toushi Gekiden (English Translated by Gorgyrip).gb | `d5cd4f4ae5e6379d34a7f6dab84aa18f12755d5b2e80e7a544518279fbe7dab1` | PASS | PASS | 0 | 0 |
| 790 | Undercover Cops Gaiden - Hakaishin Garumaa (English Translated by Stardust Crusaders).gb | `7928f03f6cda3453c2647e48602971784ffc96d7aba85cd15cf529e5083e5cdb` | PASS | PASS | 0 | 0 |
| 791 | Universal Soldier (NA).gb | `850a429b64b7ebcb8034da2c25789dff631d64682b1ce65f8de346c9744ae31e` | PASS | PASS | 0 | 0 |
| 792 | Uno - Small World (JP).gb | `56b00fb68b829dabe56e88f3074316ee2f3022a15c6f45bd70bda5e8f62c2e8f` | PASS | PASS | 0 | 0 |
| 793 | Uno 2 - Small World (JP).gb | `88773be9e71529b35ce03d39f417e866f48df97cdfb894943f729dab7beefb90` | PASS | PASS | 0 | 0 |
| 794 | Urban Strike (NA).gb | `5dc5e2639cb40a7bbde7e2d6d2784e6ebb5b8b11091448f83bc93fdb3a2e260d` | PASS | PASS | 0 | 0 |
| 795 | V-Rally - Championship Edition (EU).gb | `deb9835984215aac71d989ca0a5cabdd8f3e7751703ebce6b7d7ef412acaf373` | PASS | PASS | 0 | 0 |
| 796 | Vegas Stakes (NA).gb | `b94143f91edb0c2f4dee7d13448715cd910204e5fdc680d1c2fe3a72be1e3f1c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 797 | Versus Hero - Kakutou Ou e no Michi (JP).gb | `4724f610ac49ee33e36ef033d722cea63d933c8794174cdb6b61c9a468cf94c8` | PASS | PASS | 0 | 0 |
| 798 | Volley Fire (JP).gb | `a614390080c5a6c78664594d8546136ec9065747fbd063442ffed397015f47b1` | PASS | PASS | 0 | 0 |
| 799 | Waterworld (EU).gb | `22878384aa58cb72e4da724db5e2554b494364fc167548fe1bfca40b715a429d` | PASS | PASS | 0 | 0 |
| 800 | Wayne's World (NA).gb | `63472c0a5eff79800d86d7fb2b4b8d118e8ecfe915c32c3a66c17fbf0d4376ba` | PASS | PASS | 0 | 0 |
| 801 | WCW - The Main Event (NA).gb | `a3bd35fb1d2466868b5308a45e8ad3844925bd5dfa819b27ff67d0391b8e3511` | PASS | PASS | 0 | 0 |
| 802 | We're Back! - A Dinosaur's Story (NA).gb | `d2ffedfc0bea64badf4b8690d83e0b82190b934a94bd0068cd93669399b8a95b` | PASS | PASS | 0 | 0 |
| 803 | Wheel of Fortune (NA).gb | `2f7150ab0f6b0782a9bf5d7001dfe7a343f864f1bf1b557ebf13c24c518b3807` | PASS | PASS | 0 | 0 |
| 804 | Who Framed Roger Rabbit (NA).gb | `afce417f64b1858ed03cbe3fddc7936d2d728d75500e9d53c2fcb3e73bb29e8c` | PASS | PASS | 0 | 0 |
| 805 | Wild Snake (NA).gb | `db8029c84c99c1bff1724656d0887636497986fac02892f4d4334c60f646c84f` | PASS | PASS | 0 | 0 |
| 806 | Winter Olympic Games (NA).gb | `7e59acb2d958a6b0bc6d1e35b54de84c2971c4a0a4f9f1745d408d60390a4b50` | PASS | PASS | 0 | 0 |
| 807 | Wizardry Gaiden I - Joou no Junan (English Translated by Tangyi_Chang, Rev 1.1).gb | `e95a59c23c13af3832b85df6e88eb37aff5e0c9a639a121b6101464f01c6220f` | PASS | PASS | 0 | 0 |
| 808 | Wizardry Gaiden II - Kodai Koutei no Noroi (English Translated by MrRichard999 and Tangyi_Chang, Rev 1.1).gb | `f248c2c87f01f7779369c6ff1c0094321fb1f970e9007980743183673d881573` | PASS | PASS | 0 | 0 |
| 809 | Wizardry Gaiden III - Yami no Seiten (English Translated by Tangyi_Chang, Rev 1.03 With Letter Reversion).gb | `9730507b27ffb7644b327aad795caa8f3d8b9d85bd53f41e334c6dd652e0ec12` | PASS | PASS | 0 | 0 |
| 810 | Wizards & Warriors X - The Fortress of Fear (NA).gb | `d671e54e6de85e5a5259ed4167dd46d382aee94a6ea10c849071c86bd070f824` | PASS | PASS | 0 | 0 |
| 811 | Wordtris (NA).gb | `639f7cb807e96d3a2d4016fd2f3f2802c4164f842de03bf5547d288152c1f60a` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 812 | WordZap (NA).gb | `b396d2a15563b6144630d5ec5f0a8a2928a4b289ca215e6cc581df7a5fe295ff` | PASS | PASS | 0 | 0 |
| 813 | World Beach Volley - 1992 GB Cup (EU).gb | `d535ba4ce5dc3a78f0d224d31d11d5e7f0a59845d0f1771f868b9a21fb8d66a8` | PASS | PASS | 0 | 0 |
| 814 | World Bowling (NA).gb | `439854d8d2ec85bffb171efe3ec0d6ba98fed2443b26053340daaf8190611859` | PASS | PASS | 0 | 0 |
| 815 | World Circuit Series (NA).gb | `246d48cb2a6ed53a7cf78d94fc219762aaaea0111467a5fcf415ca76f9170124` | PASS | PASS | 0 | 0 |
| 816 | World Cup '98 (NA).gb | `cd4ef14e3fc56e962bb154252c15c2f581d0005e83efebbff7f8d30b4a8d8a48` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 817 | World Cup USA '94 (EU).gb | `a8f04cce865ee0afaee2e8446c72e7ed581b8630740b2ed1abf9600f16594e6c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 818 | World Ice Hockey (JP).gb | `d9017ffcdc75defd43de0cfef39f9bb4b61055acd5955418765cbe97ff8c9b33` | PASS | PASS | 0 | 0 |
| 819 | Worms (EU).gb | `f4917d6b080a0775b955eed5157be273855913d115cd72f388f7068cad07627a` | PASS | PASS | 0 | 0 |
| 820 | WWF King of the Ring (NA).gb | `0ba3d3b9be8c615bd29956887584aff9446a88fb2606bfb8ccc75907164c4cf9` | PASS | PASS | 0 | 0 |
| 821 | WWF Raw (NA).gb | `770a3c6cd89d34af0d452eb4f52cd5a2f9d2651b9b54b247de349ff701f59a52` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 822 | WWF Superstars (NA).gb | `3e9ea5a9215c7f0921797e9c414b7eed031843ff20ffbb638b5715f0ae319781` | PASS | PASS | 0 | 0 |
| 823 | WWF Superstars 2 (NA).gb | `1ff227a095aa6779b243cd83f2c8bf04341056e4b16b35699abb08b9067438e4` | PASS | PASS | 0 | 0 |
| 824 | WWF War Zone (NA).gb | `424a6199ee532fa1c27edce468df20e9584d6eb913c190139998a53bcfe50d58` | PASS | PASS | 0 | 0 |
| 825 | Xenon 2 (NA).gb | `3843f2cdb0746ff0cf7dc97e1aab4fc6a15219e7ac8e1970ead475a835c57aea` | PASS | PASS | 0 | 0 |
| 826 | Yakuman (English Translated by Marvo, Rev 1.2).gb | `e1f0df865e90f3b6ed3726745c01e21b384901b2c065895406ff242bf53b0d8f` | PASS | PASS | 0 | 0 |
| 827 | Yogi Bear's Gold Rush (NA).gb | `98fb28e23fa2bdb969317544bf0fd5c24fb377134cac12897b29889bc67f6ca6` | PASS | PASS | 0 | 0 |
| 828 | Yu-Gi-Oh! Duel Monsters (English Translated by Darrman).gb | `3ca55d03608eef25e3b96b4d57608abb1f30156c478554dc71dcdd19ece55ecf` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 829 | Zen - Intergalactic Ninja (NA).gb | `1f6a79c3a548718eea5cf530f30d67f8fd76ee9693cd2da164caef36d310a501` | PASS | PASS | 0 | 0 |
| 830 | Zen-Nihon Pro Wrestling Jet (JP).gb | `abaae3407e4a3e36203f45b21da25b2c7a6d8104cb074b9d94c7756bc1ff5f22` | PASS | PASS | 0 | 0 |
| 831 | Zettai Muteki Raijin-Oh (English Translated by PentarouZero).gb | `71185c33484a0a08ae2c1a3e5bffd74fc4ee03a5953d255b3edea89785d819a2` | PASS | PASS | 0 | 0 |
| 832 | Zoids Densetsu (English Translated by MrRichard999).gb | `1d1122402281db191ecf92c8132521280d0a2c83cbdafa139eeaff36ad46f414` | PASS | PASS | 0 | 0 |
| 833 | Zool - Ninja of the ''Nth'' Dimension (NA).gb | `d30da01c00e62b1d2a1af402a3b206c49ee55ac39acc0eab533465b72fa7effe` | PASS | PASS | 0 | 0 |
| 834 | Zoop (NA).gb | `e67484157358ba714f5d4c9c0591c4a4cc92bc41cd17352e60484b361a98f793` | PASS | PASS | 0 | 0 |
| 835 | Zuigao Jimi - Top Secret (TW).gb | `de0adcb8c2910641f0ceffa3685b986234ba5599c7452694b292535c957f5104` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 836 | Aliens - Thanatos Encounter (USA, Europe).gbc | `b1781a281994a280d7fb1c8cb3d6193bda0395d09d2dbd57b4dc2e02f7a04779` | N/A | UNVERIFIED | N/A | 0 |
| 837 | Alone in the Dark - The New Nightmare (USA) (En,Fr,Es).gbc | `995dc210efdf7c12ae7d4c731e2ea0ae758554fc7f545dae72aa97a99dd10ed7` | N/A | PASS | N/A | 0 |
| 838 | Animorphs (USA).gbc | `da72b44e4023672bd79b063be100e569d629a542d809fe898a4da27682d0473f` | N/A | PASS | N/A | 0 |
| 839 | Asterix & Obelix (Europe) (En,Fr,De,Es).gbc | `0c6822e4f11ccf67619493fb50cc44660bc9b4d516e38d43cf4281d7300c4746` | N/A | PASS | N/A | 0 |
| 840 | Azure Dreams (USA) (SGB Enhanced) (GB Compatible).gbc | `a0316407ec3caab7bdf7c2d3d44c9a788051f49a4e0d17dc225cf6166357b6ad` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 841 | Batman - Chaos in Gotham (USA).gbc | `6fa34986ea46897216a8eda2a083affa490fd68b59134285596ed17f628728f7` | N/A | PASS | N/A | 0 |
| 842 | Batman Beyond - Return of the Joker (USA).gbc | `bfb324176949811c6e116cb8e3d434b4937634d95b4f9bdfb54e0157c612dea0` | N/A | UNVERIFIED | N/A | 0 |
| 843 | Bionic Commando - Elite Forces (USA, Australia).gbc | `209eb947d0c5104264308a3bc769df48c77b13be1711daff8d51000bc98e4d76` | N/A | PASS | N/A | 0 |
| 844 | Blade (USA, Europe).gbc | `fcb408bb34497a5f5558c8a12baf7eb8967854ec80da5d73997869ad5e09ca64` | N/A | PASS | N/A | 0 |
| 845 | Blaster Master - Enemy Below (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `e0258871c84d18cb0b4cf9a41e1be2ad010c04fad45d97b23baca7746edcfa76` | PASS | PASS | 0 | 0 |
| 846 | Bomberman Max - Blue Champion (USA).gbc | `27d2eb237362b5647b020d0b22a08b079b40e50347dacc43b732830b9519a852` | N/A | PASS | N/A | 0 |
| 847 | Bomberman Max - Red Challenger (USA).gbc | `5f7c1cdf6adbe6d6dcef488bd37d0da82fa356b79fd579b2022a149e983abc39` | N/A | PASS | N/A | 0 |
| 848 | Bomberman Quest (USA) (SGB Enhanced) (GB Compatible).gbc | `0e885739f2b4ce4a6a196e4db9f317d3346ce270276e44adce078927231096df` | PASS | PASS | 0 | 0 |
| 849 | Bugs Bunny - Crazy Castle 3 (USA, Europe) (GB Compatible).gbc | `89e43fdc94ec1d2a67aaab39d72afa50dd01df4323df7bf3d0909247cc490c24` | PASS | PASS | 0 | 0 |
| 850 | Bugs Bunny in - Crazy Castle 4 (USA).gbc | `de92fa0d737517afab6a64aecbe8844a3bc112b95cbe0ea61f47f22ecd7f4e8b` | N/A | UNVERIFIED | N/A | 0 |
| 851 | Bust-A-Move Millennium (USA, Europe).gbc | `2fbf14a5bffb070e183537c3ff4cd8e05626a94b3949785ed240b28642d0a259` | N/A | PASS | N/A | 0 |
| 852 | Conker's Pocket Tales (USA, Europe) (En,Fr,De) (SGB Enhanced) (GB Compatible).gbc | `a06e5fb235a54ae62d2d969312ffbca4289c4969cb53f476b0996e5046ff4d13` | PASS | PASS | 0 | 0 |
| 853 | Croc (USA, Europe).gbc | `5437ce255372eca79a5e33cfca4158e70c7a9d46fd93c6a38ed1e1a13cab4b73` | N/A | PASS | N/A | 0 |
| 854 | Croc 2 (USA, Europe).gbc | `002ad8e22b4d846d3185c2e42af284dcb5f9b040bb174c9b5e9670de4df79278` | N/A | UNVERIFIED | N/A | 0 |
| 855 | Crystalis (USA).gbc | `3ab8bcd08f0aa01c16ccc2bc286fc6c50cf2d140fd3ed411ef0e16e586410110` | N/A | PASS | N/A | 0 |
| 856 | Dexter's Laboratory - Robot Rampage (USA, Europe).gbc | `4663390575ada987fd7a130545a07c2a00354e0be355e9c97cba93446c5aff7f` | N/A | PASS | N/A | 0 |
| 857 | Donald Duck - Quack Attack (Europe) (En,Fr,De,Es,It).gbc | `72ddac4d3ae9b4d062406d99688bc94f23e7a3ad93e2ce2c7b4e3afb05bd297f` | N/A | PASS | N/A | 0 |
| 858 | Donkey Kong Country (USA, Europe) (En,Fr,De,Es,It).gbc | `e22324dfd7884a593d265bc3776af6d06c9cf049a060ac7d05613c5303672fca` | N/A | PASS | N/A | 0 |
| 859 | Dragon Ball Z - Legendary Super Warriors (USA).gbc | `8dab48cc81d14bcee7c73274df09cf5c4dd44c3b93d10a5a3175e04fead25dee` | N/A | PASS | N/A | 0 |
| 860 | Dragon Warrior I & II (USA) (SGB Enhanced) (GB Compatible).gbc | `3996cbfb2f133a48f58a0d81420362caceaa3e348704d496ba6cbff0eb47139f` | PASS | PASS | 0 | 0 |
| 861 | Dragon Warrior III (USA).gbc | `34f11935cb3c23102462aab9d96c09e25b81b35eef91f5e5456b2c3665734f0e` | N/A | PASS | N/A | 0 |
| 862 | Dragon Warrior Monsters (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `137a9bd2b0ab83f0547f12560b1bc5392e5412514645d18ac7d79c607902cc01` | PASS | PASS | 0 | 0 |
| 863 | Dragon Warrior Monsters 2 - Cobi's Journey (USA) (SGB Enhanced) (GB Compatible).gbc | `8e38a7420ef5239c7196aa4fd4b1499e65db2823e875bbf8241bb2199e766d4e` | PASS | PASS | 0 | 0 |
| 864 | Dragon Warrior Monsters 2 - Tara's Adventure (USA) (SGB Enhanced) (GB Compatible).gbc | `fc6809c31ff69c889dee80c5f39f4d8069042a2b4d933edd83d1627c32e013cc` | PASS | PASS | 0 | 0 |
| 865 | Driver - You Are the Wheelman (USA) (En,Fr,De,Es,It).gbc | `81b8fa33f746c093b8af0778b96cb014951760d1f6e8cc65761244e3fa2a0108` | N/A | UNVERIFIED | N/A | 0 |
| 866 | Game & Watch Gallery 2 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `73b65f66f485da7500cca25e51dd0eea9b2b535d217cbcc5d9c5c188f49e6ae3` | PASS | PASS | 0 | 0 |
| 867 | Game & Watch Gallery 3 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `22d2ab0ba8d90bff2113a1c10a7e8838e71a4603c1d6f43969098fed47e8dba5` | PASS | PASS | 0 | 0 |
| 868 | Gen the Carpenter (Japan) (SGB Enhanced) (GB Compatible) [T-En by PentarouZero v1.0] [n].gbc | `927fb5900ed168856f49f5fc08e9c957b9d1b418e114d1a703b5df5c70523c0c` | PASS | PASS | 0 | 0 |
| 869 | Grandia - Parallel Trippers (Japan) [T-En by Adventurous Translations v1.03].gbc | `be87dbb880328a6766197486d0da6b12af303915346dc579b988fabc83c554b1` | N/A | UNVERIFIED | N/A | 0 |
| 870 | Gremlins - Unleashed (Europe) (En,Fr,De,Es,It,Pt).gbc | `e0113b632799f3e72d247f9dfe90e72045c8e259468fc729bcc119b34c8f3ed1` | N/A | PASS | N/A | 0 |
| 871 | Hamtaro - Ham-Hams Unite! (USA).gbc | `fb84ba6003d614c07d7917d67782c89330a38f0cec56bfb406301413591bf15d` | N/A | PASS | N/A | 0 |
| 872 | Hands of Time (USA, Europe) (En,Fr,De,Es,It,Nl).gbc | `f0922cfae23e496066de70cb87301e49b82072ac3b08a38bc5b2f74266441e44` | N/A | PASS | N/A | 0 |
| 873 | Harry Potter and the Chamber of Secrets (USA, Europe) (En,Fr,De,Es,It,Nl,Pt,Sv,Da).gbc | `2788df60fc6373bdf7c9fa241a4409da14726f23017953adc1121bb90ad6b99a` | N/A | PASS | N/A | 0 |
| 874 | Harry Potter and the Sorcerer's Stone (USA, Europe) (En,Fr,De,Es,It,Nl,Pt,Sv,No,Da,Fi).gbc | `8eb56e0d55a04aa3fcf940f172757f4f60baa6c53c82707def8ae4e78844b1da` | N/A | PASS | N/A | 0 |
| 875 | Harvest Moon 2 GBC (USA) (SGB Enhanced) (GB Compatible).gbc | `44a86e671cfbd0c6c33cc52ee7e8b21072b6f113ac84aeb89ced28e8d4d3563d` | PASS | PASS | 0 | 0 |
| 876 | Harvest Moon 3 GBC (USA).gbc | `6324b84bda4939f81a79262cd8652178658221f4bfdf4154c16b75bcd06b39ad` | N/A | PASS | N/A | 0 |
| 877 | Harvest Moon GBC (USA) (SGB Enhanced) (GB Compatible).gbc | `54fe95af5ded33631db84b6ba4ecc4a86f9f7528c9c56ca678150a3246d49623` | PASS | PASS | 0 | 0 |
| 878 | John Romero's Daikatana (Europe) (En,Fr,It).gbc | `e4a40a4c961f937950a69da5a9de654a121ebffe307d3ad9e834731b68d4e347` | N/A | PASS | N/A | 0 |
| 879 | Jungle Book, The - Mowgli's Wild Adventure (USA) (En,Fr,De,Es,It).gbc | `6ca54452e5b30622c316e65109857f8e8ae2d30b128f5b25a6699a371720da34` | N/A | PASS | N/A | 0 |
| 880 | Kirby - Tilt 'n' Tumble (USA).gbc | `6cf412aeb1ec60da1a401019d95dee1e76f0297154a7f06b55fb1657a71ed44f` | N/A | PASS | N/A | 0 |
| 881 | Legend of the River King 2 (USA) (SGB Enhanced) (GB Compatible).gbc | `6dd9814d6f6124a335e8be2044cd600bf9f4a25db3f5aa37e8e893bdee0591c4` | PASS | PASS | 0 | 0 |
| 882 | Legend of the River King GBC (USA) (SGB Enhanced) (GB Compatible).gbc | `30d75f76a3a04f8dc9b7d57070e72208ecad269ce6b1b92201763d9b8ae70a0f` | PASS | PASS | 0 | 0 |
| 883 | Legend of Zelda, The - Link's Awakening DX (USA, Europe) (Rev 2) (SGB Enhanced) (GB Compatible).gbc | `5dee5816ed9b46cfc4a2d94f275e555dd3c5080eca00ded975a41a881a6d4c06` | PASS | PASS | 0 | 0 |
| 884 | Legend of Zelda, The - Oracle of Ages (USA, Australia).gbc | `0b56b78a9e45452e98c33edd111234931f1e034dc097f6f23082eb8db6055474` | N/A | PASS | N/A | 0 |
| 885 | Legend of Zelda, The - Oracle of Seasons (USA, Australia).gbc | `862a51368fb30539279d336b3fe193b43876d2cb15c87a36f5da517804ab3971` | N/A | PASS | N/A | 0 |
| 886 | Lufia - The Legend Returns (USA).gbc | `4231fd9f25a5729208475d2d6aa6c2a6e53b1e918e7731a1eee3ce532993301b` | N/A | PASS | N/A | 0 |
| 887 | Magi Nation (USA).gbc | `36081c644b06c1947c7389ae5c9c2e4792fd9ca71a645e0ac2829e4ccd8c757f` | N/A | PASS | N/A | 0 |
| 888 | Mario Golf (USA).gbc | `3b6938db5bb58350957cd0dd79daa8c15ab3560913e548588bd6382d2f556b9a` | N/A | PASS | N/A | 0 |
| 889 | Mario Tennis (USA).gbc | `7dc77712f477e3813a80731a842371e98501964787dbe4a6096886c9dc609893` | N/A | PASS | N/A | 0 |
| 890 | Mega Man Xtreme (USA, Europe) (GB Compatible).gbc | `638225d961484c8749ff8ceba1c865d267a5401b0d37a3a84cac7a6fb6bd8b9a` | PASS | PASS | 0 | 0 |
| 891 | Mega Man Xtreme 2 (USA, Europe).gbc | `e37a14a8e61bd64f2226dacc26a7ee75dd90abfcf88c5016eb97b76ecda0ddca` | N/A | UNVERIFIED | N/A | 0 |
| 892 | Metal Gear Solid (USA).gbc | `56a69d19ba26941a25adad8bdf17c7baba12245097e901999f4c897eec877ddb` | N/A | PASS | N/A | 0 |
| 893 | Metal Walker (USA) (GB Compatible).gbc | `58130b462d7760624fa150938f5e3958f9185ef827644855acdef38ff6d55749` | PASS | PASS | 0 | 0 |
| 894 | Mickey's Racing Adventure (USA, Europe) (En,Fr,De,Es,It).gbc | `b289e0f55c6d3e8c230e2ccaa29f821e417e7a19e5b31d35b61c5f0516ccdca1` | N/A | PASS | N/A | 0 |
| 895 | Mickey's Speedway USA (USA, Europe) (En,Fr,De,Es).gbc | `9263a2138f5852177ea8a2436c6ddf6ec4ad41fc155d184b1773749533d6a470` | N/A | PASS | N/A | 0 |
| 896 | Mission - Impossible (USA) (En,Fr,Es).gbc | `f8a9daa63a36874e56221c391182880b8ddc792da156f3fba0ca8266049df676` | N/A | PASS | N/A | 0 |
| 897 | Mobile Golf (Japan) [T-En by ProstatePunch & Darkshade & REON Dev Team & Marc_Max v1.1] [Vanilla Unlock].gbc | `2d870994dcd24f18498fd0413257e9ed48d347c9385aece6aa56d4a4edb36fee` | N/A | PASS | N/A | 0 |
| 898 | Monkey Puncher (Europe) (SGB Enhanced) (GB Compatible).gbc | `f51b76f85619bc75dc9fe9470f201d9b663d95850dfd3f899b339f3f43360b02` | PASS | PASS | 0 | 0 |
| 899 | Monster Rancher Explorer (USA).gbc | `8f66b5972bf76ed15985815ccdecc459fab9e84221454139b05d1d6654b69e7a` | N/A | PASS | N/A | 0 |
| 900 | Motocross Maniacs 2 (USA).gbc | `9afa715de8594d02ba5c4402d37cbf68afedb5cf7b01243e5b69b8a57fcc0beb` | N/A | PASS | N/A | 0 |
| 901 | Mr. Driller (USA).gbc | `ccf89ab34bbea5c54cf8da205bd5db9364c1e81136a8ffd009fa0f822d0373a8` | N/A | PASS | N/A | 0 |
| 902 | Pocket Bomberman (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `952660d14941a2ab77810c3fe36658c8e8dd490e2c4e744fb3d41ce2eb31e703` | PASS | PASS | 0 | 0 |
| 903 | Pokemon - Crystal Version (USA, Europe) (Rev 1).gbc | `fdcc3c8c43813cf8731fc037d2a6d191bac75439c34b24ba1c27526e6acdc8a2` | N/A | PASS | N/A | 0 |
| 904 | Pokemon - Gold Version (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `fb0016d27b1e5374e1ec9fcad60e6628d8646103b5313ca683417f52b97e7e4e` | PASS | PASS | 0 | 0 |
| 905 | Pokemon - Silver Version (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `72b190859a59623cbef6c49d601f8de52c1d2331b4f08a8d2acc17274fc19a8c` | PASS | PASS | 0 | 0 |
| 906 | Pokemon Pinball (USA, Australia) (Rumble Version) (SGB Enhanced) (GB Compatible).gbc | `7672001d4710272009df6a41e3cbada65decd56e0eb2f185cb3d59c08d33ea0e` | PASS | PASS | 0 | 0 |
| 907 | Pokemon Puzzle Challenge (USA, Australia).gbc | `42e6bf3b26f186f1ddf23d2ab0e78dea423c55562119f1988ffab906e8f86fe6` | N/A | PASS | N/A | 0 |
| 908 | Pokemon Trading Card Game (USA, Australia) (SGB Enhanced) (GB Compatible).gbc | `a54515bb6b3e364964d3c0226f5a6b0c8c0f7318c9296ef2e321df0bbb8541ce` | PASS | PASS | 0 | 0 |
| 909 | Pokemon Card GB2 - GR Dan Sanjou! (Japan).gbc | `6d17e05ed9b509de201915e3245cccdc522a59792e22564bb05a1de2ba16ac3a` | N/A | PASS | N/A | 0 |
| 910 | Project S-11 (USA).gbc | `584f8fcfde1ae9f262747be425df0ed4d1a7421d24b8d62af05b075875b1cb35` | N/A | UNVERIFIED | N/A | 0 |
| 911 | R-Type DX (USA, Europe) (GB Compatible).gbc | `3d20b3fef48771f0d3ea2cdcf80812b02122a0a04dee0e8c8ae8e3e027f36741` | PASS | PASS | 0 | 0 |
| 912 | Rayman (USA) (En,Fr,De,Es,It,Nl).gbc | `9ca5b01d04985e0c83c68d5b434f322d2e7ee494fffed08cd747e8ade1569b0a` | N/A | PASS | N/A | 0 |
| 913 | Rayman 2 (USA) (En,Fr,De,Es,It).gbc | `bf88d77267fbe3cca6590c45bd74f779b6b458b92ff9d5016cd15ee2b0f6e774` | N/A | PASS | N/A | 0 |
| 914 | Resident Evil Gaiden (USA).gbc | `9a97678cbd8da02c8763e977674e17f460c06ea8b73bad35c52fe6817f506d44` | N/A | PASS | N/A | 0 |
| 915 | Return of the Ninja (USA).gbc | `ebe140f2c6dcd4e99192d5676b4cfe443a071daa9ff243a23a26ae98a53fead8` | N/A | PASS | N/A | 0 |
| 916 | Revelations - The Demon Slayer (USA) (SGB Enhanced) (GB Compatible).gbc | `883a007cc7ef8a1091193dc72eca7ce224e7a2df6ba2c98a329debef23707df6` | PASS | PASS | 0 | 0 |
| 917 | Shantae (USA).gbc | `1b92e22d5510c51bab97d23074e4aad7464d93eb15f7596ef7da0a5efa27a19d` | N/A | PASS | N/A | 0 |
| 918 | Shin Megami Tensei Devil Children - Kuro no Sho (Japan) (SGB Enhanced) (GB Compatible) [T-En by Higsby & SpecialAgentApe v1.2].gbc | `73df6686b89388fedd894ac93d044793ed13b87a791108f59143853d81e3a27c` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 919 | Super Mario Bros. Deluxe (USA, Europe) (Rev 2).gbc | `c06af1a1c2a804e4169fd9bfd6eee7073545d88c97febc96c345dd10efd77547` | N/A | PASS | N/A | 0 |
| 920 | Super Robot Pinball (Japan) [T-En by Kurenaikurai & Luis16bits & Marc_max v1.0].gbc | `1258ef7d7def19678708c0dce794e96f93240204124fc3be979f3b8839ba6b2d` | N/A | PASS | N/A | 0 |
| 921 | Survival Kids (USA) (SGB Enhanced) (GB Compatible).gbc | `1c93028e0882746e91721fedda27165281603744afa15f25fd7247d7c04071e8` | PASS | PASS | 0 | 0 |
| 922 | Survival Kids 2 - Dasshutsu!! Futago-Jima! (Japan) (SGB Enhanced) (GB Compatible) [T-En by Hattontown & NikcDC v0.9].gbc | `34ce850141cfb29b396b30e580ec598a87931cb2a791bec0d305002aedee2cfa` | PASS | PASS | 0 | 0 |
| 923 | Tetris DX (World) (SGB Enhanced) (GB Compatible).gbc | `d349dc93423c6abcd775d3b6a8797df715a44a42ec837afb21bf17ae43b40a9e` | PASS | PASS | 0 | 0 |
| 924 | Toki Tori (USA, Europe) (En,Ja,Fr,De,Es).gbc | `17e1629cd8a95ef8d09643d62f7336efa7c0983f03ceda5038632d2125885fa6` | N/A | UNVERIFIED | N/A | 0 |
| 925 | Tomb Raider (USA, Europe) (En,Fr,De,Es,It).gbc | `ebcba74ab890e56676a4c1720f89719a489b73c7c688d1fd0c6a98074dc7afeb` | N/A | PASS | N/A | 0 |
| 926 | Tomb Raider - Curse of the Sword (USA, Europe).gbc | `a75109b2730df5bef628f05660d670f07a1be6c6249d73f7f88375061c3f3bbb` | N/A | UNVERIFIED | N/A | 0 |
| 927 | Turok - Rage Wars (USA, Europe) (En,Fr,De,Es).gbc | `0e82076895f9aa7f8b787d5c76a33d72394f611bd0ac93ecd550873b7ce21b60` | N/A | PASS | N/A | 0 |
| 928 | Turok 2 - Seeds of Evil (USA, Europe) (En,Fr,De,Es) (GB Compatible).gbc | `21f2b0f417dd94f8aaa75adf09b849c97780ab9140b1d7d53ed4516f33233037` | PASS | PASS | 0 | 0 |
| 929 | Turok 3 - Shadow of Oblivion (USA, Europe) (En,Fr,De,Es).gbc | `1710b81824ea2044e7c475c3a8befe52fb8ba92f5dfc8866d7362c1e11393859` | N/A | UNVERIFIED | N/A | 0 |
| 930 | Wacky Races (USA) (En,Fr,Es).gbc | `1709e340bc089dc179bbc0c24242c9bd5fab9aa7bd1e57b1328725b9b4787786` | N/A | UNVERIFIED | N/A | 0 |
| 931 | Wario Land 3 (World) (En,Ja).gbc | `b625ed03e7553cc29ebc4203d919838312fc9f9f85915f5d2eddfe14aec77406` | N/A | UNVERIFIED | N/A | 0 |
| 932 | Wario Land II (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `40f366ccd5bd6a9643dc317db63a286f9104f164f9fc46ff037e548d5e83ed52` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 933 | Warlocked (USA).gbc | `d0456720a477d8fa52a221f8853475bdf200430820dc4bf84d47da96deab9510` | N/A | PASS | N/A | 0 |
| 934 | Wendy - Every Witch Way (USA, Europe).gbc | `e424a9893faed6a486d66002ed606cf32d68dab71971ec461103396042800b63` | N/A | PASS | N/A | 0 |
| 935 | Yu-Gi-Oh! - Dark Duel Stories (USA).gbc | `4336ce47861a57c2127aebb3d81cf02e4eb418bf01f3a342afca9f8dd3a1c618` | N/A | PASS | N/A | 0 |
| 936 | 007 - The World Is Not Enough (USA, Europe).gbc | `4b9edbb8bfa01af9fe525e3b645d396493af7e5abaffd1245d11de698a23257f` | N/A | UNVERIFIED | N/A | 0 |
| 937 | 10-Pin Bowling (USA) (Rumble Version).gbc | `d48cece02fb8143b699aa6c2a3c899532f5ea2ea113a3195d69609da6c2b02fe` | N/A | PASS | N/A | 0 |
| 938 | 102 Dalmatians - Puppies to the Rescue (USA, Europe).gbc | `bfe2bc3682e92d3d6583e4e06539f61add816e3566c292f890865f18d885aeb2` | N/A | PASS | N/A | 0 |
| 939 | 1942 (USA, Europe).gbc | `c8497ee7a25d1eb7cf4ef1604b2fd7836a64c5c30e8334f7a48f1ed2a27b5cc1` | N/A | PASS | N/A | 0 |
| 940 | 3-D Ultra Pinball - Thrillride (USA) (Rumble Version).gbc | `7c143f922358347525054304bd866fb1b42d12105f807ba212df6cfe6bce6d65` | N/A | PASS | N/A | 0 |
| 941 | 3D Pocket Pool (Europe) (En,Fr,De,Es,It,Nl).gbc | `bca569b0d52c85d79e4231e2ea8a5e6e7198cc31f11a8aa997e40bd2abb7b6d9` | N/A | PASS | N/A | 0 |
| 942 | 720 Degrees (USA, Europe) (GB Compatible).gbc | `f66a6c521c706bf3bf4536731becacf1336a711bd40658d853646cd6b20fdb2b` | PASS | PASS | 0 | 0 |
| 943 | Action Man - Search for Base X (USA, Europe).gbc | `fa9fe020c07a5194dcd61ab33be44779ce5c9de4074fac3eb68bae9311d7c2f6` | N/A | PASS | N/A | 0 |
| 944 | Adventures of the Smurfs, The (Europe) (En,Fr,De,Es,It,Nl).gbc | `29a39e0ccf66a1eb5d456e027b2c1abcd9d2ea8bbf6b6d19d86fff61a493e008` | N/A | PASS | N/A | 0 |
| 945 | AirForce Delta (USA).gbc | `efee40857f6310f5437732198d998779711f86d80673e72cfc93a3378ca26303` | N/A | PASS | N/A | 0 |
| 946 | Aladdin (USA).gbc | `71fe9bf216be4d62a9516b9281f3a45d9cb083e99c6b75cc308fb1b2fcabf025` | N/A | PASS | N/A | 0 |
| 947 | Alfred's Adventure (Europe) (En,Fr,De,Es,It).gbc | `7475977b9899be44681a2dd422f0a98ff3e94060e8a6107768421186f1340f54` | N/A | UNVERIFIED | N/A | 0 |
| 948 | Alice in Wonderland (USA, Australia).gbc | `f8eba0d0f74c5fc5da5a13381bfc085fea9d21f8deaddf040d140ba2a9fd16a4` | N/A | PASS | N/A | 0 |
| 949 | All Star Tennis 2000 (Europe) (AZTP) (GB Compatible).gbc | `bd0427cecea939e2647bd5ccc67d3a9b0d07d2a313924306a8ff68bc05ffdb6a` | PASS | UNVERIFIED | 0 | 0 |
| 950 | All-Star Baseball 2000 (USA, Europe).gbc | `21d507b3ee6acbde8427d8e5cc5de1083eec03df8bd55745e4384ee0be14460e` | N/A | PASS | N/A | 0 |
| 951 | All-Star Baseball 2001 (USA).gbc | `c0bd16cfe156f36a0bcbf70c537a172ad4780641da6e23eacf47cc5f155d2640` | N/A | UNVERIFIED | N/A | 0 |
| 952 | Antz (USA) (En,Fr,Es) (GB Compatible).gbc | `3fed70ccec9abd62b523ee0288fb270672da64f4357b3419fa2db4544726c3c2` | PASS | PASS | 0 | 0 |
| 953 | Antz Racing (USA) (En,Fr,De,Es,It,Nl).gbc | `02928ef4a0ce60b75078dc03ae72733d192d050b46d366aacd628b9e1971ee36` | N/A | PASS | N/A | 0 |
| 954 | Antz World Sportz (Europe) (En,Fr,De,Es,It,Nl).gbc | `457b98d432186d0a7634a5f4a9d0d80c22639020c335b167e60ef52859f43095` | N/A | PASS | N/A | 0 |
| 955 | Armada - FX Racers (USA).gbc | `08053a57284110e8acdbef5153c6f26206f768cf4024036314e9cd3c9857da7c` | N/A | PASS | N/A | 0 |
| 956 | Armorines - Project S.W.A.R.M. (USA, Europe) (En,De).gbc | `001f0d444877a72dc4faa62205684c985f3df5a327c7af94fe5473b486d3c9ed` | N/A | PASS | N/A | 0 |
| 957 | Army Men (USA, Europe) (En,Fr,De).gbc | `c504be420e7bfdcf9905fc4d6674fd4b7466e832976a7a48660b901086536d1f` | N/A | PASS | N/A | 0 |
| 958 | Army Men - Air Combat (USA, Europe) (En,Fr,De).gbc | `4cdeaa6d2f37891394dbeecc952dff8950ea5c80959a1d4d9d5839bba2782a09` | N/A | PASS | N/A | 0 |
| 959 | Army Men - Sarge's Heroes 2 (USA, Europe) (En,Fr,De).gbc | `a6357faa528f11919f77da369d09a03fc7a5d41fcfa02c4bc5a43a33f6818003` | N/A | UNVERIFIED | N/A | 0 |
| 960 | Army Men 2 (USA, Europe) (En,Fr,De).gbc | `6da0357c4b00a1b8393f4e9fb5dbbe620e9b1680a7c4032303a058178fa245b7` | N/A | PASS | N/A | 0 |
| 961 | Arthur's Absolutely Fun Day! (USA).gbc | `75f609b55fccc7f768cecf40a98a6c16c9a33b59c8b26616974340f5e9c5fdf4` | N/A | PASS | N/A | 0 |
| 962 | Asterix & Obelix Contre Cesar (Europe) (En,Fr,De,Es,Nl) (GB Compatible).gbc | `118f2403e9104723fa6178ea95f7ad3d0304bd106951644ff5456670104d3c3e` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 963 | Asterix - Sur la Trace D'Idefix (Europe) (En,Fr,De,Es,It,Nl).gbc | `801660458dc65c29701f21985943ba84c1f55cf57c9be3527b17548c33be260d` | N/A | PASS | N/A | 0 |
| 964 | Asteroids (USA, Europe) (GB Compatible).gbc | `3f0688ed9219c44ce133647f0668cde50fdcba7ed8f04c34c3a0fc5ce596bfe5` | PASS | PASS | 0 | 0 |
| 965 | Atlantis - The Lost Empire (USA, Europe).gbc | `d5306853c8dc7d402808cc340064fdf48d930bbc5a531c8ece3661bfa7f7ff55` | N/A | PASS | N/A | 0 |
| 966 | Austin Powers - Oh, Behave! (USA).gbc | `aa15bc97ca7b3d66077f28012e8f1a86ce849651abda0871ab6b72dc6bc729cc` | N/A | PASS | N/A | 0 |
| 967 | Austin Powers - Welcome to My Underground Lair! (USA).gbc | `8509be8f8720fea154b81ce8e47b72251916d94da534aed998d13277b131fd05` | N/A | PASS | N/A | 0 |
| 968 | Babe and Friends (USA) (GB Compatible).gbc | `65100aeb10692be3cb74aa3a52db1db34c43d2fb0f4fb5084652bd8d43d00228` | PASS | PASS | 0 | 0 |
| 969 | Baby Felix - Halloween (Europe) (En,Fr,De,Es,It,Nl).gbc | `b67697286b8d32850ec1467f439f2c6943ff76e5e4f1cc745d80476655d5e509` | N/A | PASS | N/A | 0 |
| 970 | Backgammon (Europe) (En,Fr,De,Es) (GB Compatible).gbc | `a369e3eef3615d5387114cf9668aefead53d5b25a6fcb4cf75177422621b2635` | PASS | PASS | 0 | 0 |
| 971 | Ballistic (USA) (GB Compatible).gbc | `f8beb0482f7f37094ebd05ada654d43f5632954a71f02eb7b3c0834d27b9d4e2` | PASS | PASS | 0 | 0 |
| 972 | Barbie - Fashion Pack Games (USA, Europe) (GB Compatible).gbc | `0b3a7a3e55cb903a023ea04d3d894082fd78eeb7d399b7d3748e7cf254cc3e40` | PASS | PASS | 0 | 0 |
| 973 | Barbie - Magic Genie Adventure (USA).gbc | `f86617d6dde74ef2a04557dd0f61223d740b6d0460d20ffdde1925cc63113561` | N/A | UNVERIFIED | N/A | 0 |
| 974 | Barbie - Ocean Discovery (USA) (GB Compatible).gbc | `7a755b748986491007d003fe077bdf0aa7dfb1c82d876cf141ec0bd8383b2c2f` | PASS | PASS | 0 | 0 |
| 975 | Barbie - Pet Rescue (USA).gbc | `3bd87eb2f3bc4822ef0350a50eaefdf61c904830c19eb8de05198ea847fb7d9f` | N/A | UNVERIFIED | N/A | 0 |
| 976 | Bass Masters Classic (USA, Europe) (GB Compatible).gbc | `c461c93fcaa2cea857582029b61599015b69bfe2239ca8b22f6b9a64c44e1d5e` | PASS | PASS | 0 | 0 |
| 977 | Battleship (USA, Europe) (GB Compatible).gbc | `d4d9c1a31db1d1dfca9a5e8b2cf7708899d259e7a137a0b336d885056da7540b` | PASS | PASS | 0 | 0 |
| 978 | BattleTanx (USA).gbc | `b449bab1b0a422fdb462d0dc5c55fbc8e50d8c18a5e2fd836e7db016ee63aa62` | N/A | PASS | N/A | 0 |
| 979 | Beauty and the Beast - A Board Game Adventure (USA, Australia) (SGB Enhanced) (GB Compatible).gbc | `1cbdbf760d84d62933f1b66410a80dda4185b138d964e6ec51780d391d09143d` | PASS | PASS | 0 | 0 |
| 980 | Billy Bob's Huntin' 'n' Fishin' (USA, Europe).gbc | `745f2e3cbd194c42f27fd16a2c6be4d63f2382ac3f807f4ab948b4a249be7261` | N/A | PASS | N/A | 0 |
| 981 | Black Bass - Lure Fishing (USA, Europe) (GB Compatible).gbc | `4ad5ce27225972410284882a19a996cf891ce61485ec2ff12411ea93e22a6ebc` | PASS | PASS | 0 | 0 |
| 982 | Blue's Clues - Blue's Alphabet Book (USA).gbc | `b0ff175ce873d458a32d6c11dc1684902c7ffd4b25ad2229fb96185307fd9482` | N/A | PASS | N/A | 0 |
| 983 | Boarder Zone (USA).gbc | `6fd2a5f51948ccb417b5d1143de6b3d650145ad5e62b0d9a2069f859ba830d32` | N/A | PASS | N/A | 0 |
| 984 | Bob et Bobette - Les Dompteurs du Temps (Europe) (Fr,Nl).gbc | `31d40ab7e65bd154dad9321654214b6846a3cf912ab20cf8e278c89a90375aa6` | N/A | PASS | N/A | 0 |
| 985 | Bob the Builder - Fix it Fun! (USA).gbc | `6739e73634e0b86b9d5f7ae28f06dc43995ee24f037b33deeab56ba6113b236b` | N/A | UNVERIFIED | N/A | 0 |
| 986 | Buffy the Vampire Slayer (USA, Europe).gbc | `2fce57192be43a58a139ea37ed6a240de4d72b2caaac56bd64e3c24852035a02` | N/A | PASS | N/A | 0 |
| 987 | Bug's Life, A (USA) (SGB Enhanced) (GB Compatible).gbc | `e5abce2a219fe38e53d1a572d371008f3b6d70be4607c1722139a9ea95fa7422` | PASS | UNVERIFIED | 0 | 0 |
| 988 | Bust-A-Move 4 (USA, Europe) (GB Compatible).gbc | `fe70c859ff7b975c59cf5ea530907243c7293a487762986abc8c798f9b432d03` | PASS | PASS | 0 | 0 |
| 989 | Buzz Lightyear of Star Command (USA, Europe).gbc | `ce892641c500ddd0ccb804208556113ad4b9736f89cc94c6822f863508eb81f0` | N/A | PASS | N/A | 0 |
| 990 | Caesars Palace II (USA, Europe).gbc | `7528495dd565adc5f809422550f9c83b98fdc3e5c4f8b786509b8bce2c6fe6d5` | N/A | PASS | N/A | 0 |
| 991 | Cannon Fodder (USA) (En,Fr,De,Es,It).gbc | `b380c3d3bd875d75fca468b3356562c9dfd5fabc610ab3a673cf39116dd70d25` | N/A | PASS | N/A | 0 |
| 992 | Carl Lewis Athletics 2000 (Europe) (En,Fr,De,Es,It,Nl).gbc | `37861e9dcebe83b01a1ae34706a6996ab8a6b1fc8ccdf01741d92b15aea222d4` | N/A | PASS | N/A | 0 |
| 993 | Carmageddon - Carpocalypse Now (USA, Europe) (En,Fr,Es,It).gbc | `20769f4c9a1eff4ff40d358df542a6845cc66a6d46d9cdb05b9341257acbdac8` | N/A | PASS | N/A | 0 |
| 994 | Casper (USA).gbc | `1ff537c010391d6b865b5113d03a9c6601e43659f341f5db2bfc5cc501b6aa04` | N/A | PASS | N/A | 0 |
| 995 | Caterpillar Construction Zone (USA, Europe) (GB Compatible).gbc | `e74dadc67ab96044b8c3b5dfc9715323ed51b5e4800b0dbc0615f36b886d339c` | PASS | PASS | 0 | 0 |
| 996 | Catwoman (USA).gbc | `37ee7f56d0a53319c066069b526adeebd7f0f9bd4be3a817a229e06bbae231b9` | N/A | PASS | N/A | 0 |
| 997 | Catz (USA).gbc | `6efbd46b36c5aa64853304be73899526b3f5de4c0f3ec40722c30cb95470b6c8` | N/A | PASS | N/A | 0 |
| 998 | Centipede (USA) (GB Compatible).gbc | `679e235b9279e0cc03405223880ef30509438cc05d9d21237d6ca5bd262152f5` | PASS | PASS | 0 | 0 |
| 999 | Championship Motocross 2001 featuring Ricky Carmichael (USA, Europe).gbc | `407fc5ed1215b2198ff51e5e2fa62b7744ded32c3ffbfc90fa329d756fb1130e` | N/A | PASS | N/A | 0 |
| 1000 | Chase H.Q. - Secret Police (USA) (SGB Enhanced) (GB Compatible).gbc | `78c555bf51a2cac279d7299f59e33de936cd1b2ec65644859b1f9fde432e4397` | PASS | PASS | 0 | 0 |
| 1001 | Checkmate (Japan) (En,Ja) (GB Compatible).gbc | `2df6f0899aea9c376c204d77d98040f6cf7861381b4db5325c4539b48894cf91` | PASS | PASS | 0 | 0 |
| 1002 | Chessmaster (USA, Europe) (GB Compatible).gbc | `781b31deb923c544b42b2116d973a103fd5c21b3cf25e920968ef392a5df917b` | PASS | PASS | 0 | 0 |
| 1003 | Chicken Run (USA, Europe) (En,Fr,De,Es,It).gbc | `50a6ddd98a515f530ca031f86e5491c8d77d16b0694c0d1054bcc964991eba41` | N/A | UNVERIFIED | N/A | 0 |
| 1004 | Classic Bubble Bobble (USA) (SGB Enhanced) (GB Compatible).gbc | `e1303f81aaf867a7920df813b8039bbb4f71c44c0d0db685466b505c03f1ca5d` | PASS | PASS | 0 | 0 |
| 1005 | Colin McRae Rally (Europe).gbc | `8073fc3573f86f455d13b55c85ff9718c2eaa2b57114c3ce423f2efe41b931d2` | N/A | PASS | N/A | 0 |
| 1006 | Commander Keen (USA, Europe).gbc | `a7d8b7ded91011d4e04894e4a90dd679328d1767427ae0d625f57fccf19f93a5` | N/A | PASS | N/A | 0 |
| 1007 | Cool Bricks (Europe) (En,Fr,De,Es,It).gbc | `aa993ef6fd692435f869c63add9d49bf08db6fc8d6ee7baa9b406982d7b38c7c` | N/A | PASS | N/A | 0 |
| 1008 | Cruis'n Exotica (USA).gbc | `321abeb3ab03906a39d792dfb8beeb0e744e627ba2fbd2eb3fa5afc4f5b9948a` | N/A | UNVERIFIED | N/A | 0 |
| 1009 | Cubix - Robots for Everyone - Race 'n Robots (USA) (En,Fr,De,Es,It).gbc | `289f60c364ec6241f81245de56b21716a6bc5455570ff7d1107b0b84cf01050c` | N/A | UNVERIFIED | N/A | 0 |
| 1010 | CyberTiger (USA, Europe).gbc | `071e4efad6e1079b1e7674c1f22bbb5dba4689686ef9fc717aa40a06f3ef4593` | N/A | PASS | N/A | 0 |
| 1011 | Daffy Duck - Fowl Play (USA, Europe) (GB Compatible).gbc | `41efc67c190e13c7924409763baca5503584dd6541e665da191673a709a691c2` | PASS | PASS | 0 | 0 |
| 1012 | Dave Mirra Freestyle BMX (USA, Europe).gbc | `62651903f410ff81815fb28cbfc438fddd29a87c763e5deb6e565800ace4e5fc` | N/A | PASS | N/A | 0 |
| 1013 | David Beckham Soccer (Europe) (En,Fr,De,Es,It).gbc | `5a9b132a41d90ab76455b53afadb64c1826be848eb4b55fd4acb1e1e6d7774e6` | N/A | PASS | N/A | 0 |
| 1014 | David O'Leary's Total Soccer 2000 (Europe) (En,Fr,De,Es,It,Nl).gbc | `7770749bb1d5046d13f17b1c65dda25ab68bd8973447b952f5a6adfd4165ce13` | N/A | PASS | N/A | 0 |
| 1015 | Deer Hunter (USA).gbc | `a089bea1d6eec0e99f03276744aea293fe3fe3a2889791ab8f3a00b83e2cf58b` | N/A | PASS | N/A | 0 |
| 1016 | Deja Vu I & II - The Casebooks of Ace Harding (USA).gbc | `b3ca745829e018513eae8d760484140a031c0f031e1881fca3374a9194e3ecac` | N/A | PASS | N/A | 0 |
| 1017 | Denki Blocks! (Europe) (En,Fr,De,Es,It).gbc | `2f6809588448b279d76c21766a99e60a75987e96c74784faaf8ddd0da0ced013` | N/A | PASS | N/A | 0 |
| 1018 | Dinosaur (USA).gbc | `aea0cd13dc84fcbdf541560c71add456248648b501eac03d3d591ccae18e00c2` | N/A | UNVERIFIED | N/A | 0 |
| 1019 | Dinosaur'us (Europe) (En,Fr,De,Es,It,Nl).gbc | `fafb25d3ce6a296060c234e93b9496ac3a8beee3f11b2d7a8bac2f79a2c0c9cc` | N/A | PASS | N/A | 0 |
| 1020 | Diva Starz - Mall Mania (USA).gbc | `95e3a2a2322a8140df7c20f39e57d73b01bb1b1885a42dba2e71d634e3bf80c6` | N/A | PASS | N/A | 0 |
| 1021 | Dogz (USA).gbc | `c6057e7507b414617ac8f9418aeadfb3e8f0ce64cb6169e247af200e0e614c9f` | N/A | PASS | N/A | 0 |
| 1022 | Donald Duck - Goin' Quackers (USA) (En,Fr,De,Es,It).gbc | `0ee26b1a12c91560ab852510a792b13d7391c2fcebf4c0c0a1d8323194eb473a` | N/A | PASS | N/A | 0 |
| 1023 | Doug's Big Game (USA).gbc | `6a38938ec0c07b543ef987badfb8e8313b602987d98b70ddc182aece46f00787` | N/A | PASS | N/A | 0 |
| 1024 | Dracula - Crazy Vampire (USA).gbc | `8b59de826dfbf00246cc1eb6766f0fc01eb1813064c3d9d66cab49ebecd1b3d8` | N/A | PASS | N/A | 0 |
| 1025 | Dragon Dance (USA) (SGB Enhanced) (GB Compatible).gbc | `0f4aa6cf863efa5b04beadf7014358ddb5b53e58e5261510277e4c8507623110` | PASS | PASS | 0 | 0 |
| 1026 | Dragon Tales - Dragon Adventures (USA).gbc | `dd0fe004bec44ae36b3f41dc2d78ff685009baa650a7f07a26a8b913806c716a` | N/A | PASS | N/A | 0 |
| 1027 | Dragon Tales - Dragon Wings (USA).gbc | `fb7a8e049769d32cd8429a14b0039e28e8e0335b746dd2d859ec85642e342f33` | N/A | PASS | N/A | 0 |
| 1028 | Dragon's Lair (USA, Europe) (En,Ja,Fr,De,Es,Zh).gbc | `95d7f6d33eade364e066236bea7a46cf26495f3b7f2d0952ffe95fc4ff14b9b8` | N/A | PASS | N/A | 0 |
| 1029 | Dropzone (Europe) (GB Compatible).gbc | `7693f5a868d01a2618666aa70c27699525b9e1123fe08e8e729a20573d80d08c` | PASS | PASS | 0 | 0 |
| 1030 | Duke Nukem (USA) (En,Fr,De,Es,It).gbc | `1652ff230257b04cefa1a3c82be9578d04b1330879daacc90bfa0dc2a978111e` | N/A | UNVERIFIED | N/A | 0 |
| 1031 | Dukes of Hazzard, The - Racing for Home (USA).gbc | `5d9fd602654d9bfbf2d06c6ebcef991b8a460b6a9261e2998b1c033883831e89` | N/A | PASS | N/A | 0 |
| 1032 | E.T. - The Extra-Terrestrial - Digital Companion (USA).gbc | `9f9944ec409482ebc467655acdbf58234129e88b7eed913cc52810761b51f6cd` | N/A | PASS | N/A | 0 |
| 1033 | E.T. - The Extra-Terrestrial - Escape from Planet Earth (USA).gbc | `4ce1820ce0b4f64180d5eafc08ac917c681e7592168d9a944291d82f96bfab6d` | N/A | PASS | N/A | 0 |
| 1034 | E.T. - The Extra-Terrestrial and the Cosmic Garden (USA).gbc | `a2cfcba43a11d8f4c05fb7b3926502c8bb0820fbdeb9dc3103865164e654a2bc` | N/A | UNVERIFIED | N/A | 0 |
| 1035 | Earthworm Jim - Menace 2 the Galaxy (USA, Europe) (GB Compatible).gbc | `715970fe3eeb3e1010808f5bd7d01d64bdbcbeed31be07291e1bdeadee5cbdf7` | PASS | PASS | 0 | 0 |
| 1036 | ECW Hardcore Revolution (USA, Europe).gbc | `5c7824be2d9e06376f73660de90d76f2959149a4e18ba21bbb18c6284b3512e0` | N/A | PASS | N/A | 0 |
| 1037 | Emperor's New Groove, The (USA).gbc | `7027441b7ead92dcb5e931c8a3ac5608611717e2dafdab4741dca108e1a33027` | N/A | PASS | N/A | 0 |
| 1038 | ESPN International Track & Field (USA).gbc | `221a3d10567319eb975431ff855e665506b92cfd9481b66037bb1929fb32860f` | N/A | PASS | N/A | 0 |
| 1039 | ESPN National Hockey Night (USA).gbc | `91539dc7b72ac406c2aec8890cb90d8f9b59273ddef3babce6abf1bb052243e6` | N/A | UNVERIFIED | N/A | 0 |
| 1040 | Evel Knievel (USA) (GB Compatible).gbc | `5f8d6a6443d7c8a64a87f708da4eb004e84d667cb4a06ab26d4cded66459ec5b` | PASS | PASS | 0 | 0 |
| 1041 | Extreme Ghostbusters (Europe) (En,Fr,De,Es,It,Pt).gbc | `b7afe0e80e5fe6ebff53d7bff35befb329028a23e0ef0893dc508a496efb4908` | N/A | PASS | N/A | 0 |
| 1042 | Extreme Sports with the Berenstain Bears (USA, Europe) (En,Fr,De,Es,It).gbc | `359a5701fd9162fad3e142a5e19cb1dfd0dacf91adaee4d654e156f61a14fbc1` | N/A | PASS | N/A | 0 |
| 1043 | F-1 World Grand Prix (Europe) (En,Fr,De,Es).gbc | `78e91740ecdc7aaad788e1c8f3fac21865a5cc7c5feb04c6cc3e016a0c8c93a4` | N/A | PASS | N/A | 0 |
| 1044 | F-18 Thunder Strike (USA, Europe).gbc | `3a14a115217d80ee5a95d0e0b006e9da66b239ead3f7dc852bca4ceb3522a0b7` | N/A | PASS | N/A | 0 |
| 1045 | F.A. Premier League Stars 2001, The (Europe).gbc | `06a1e00856ae230c94a5690f7bab3bb52c8172111a77497add6291b4d02968c5` | N/A | UNVERIFIED | N/A | 0 |
| 1046 | F1 Championship Season 2000 (Europe) (En,Fr,De,Es,It).gbc | `bb49c1afcb4fd619eaec4ddd0219b723059301e96fb75d266a7b040ab149a3f4` | N/A | PASS | N/A | 0 |
| 1047 | F1 Racing Championship (Europe) (En,Fr,De,Es,It).gbc | `4ab779981c8f0c5a7025a485b46804561df614214e698ee362f6a3b769649720` | N/A | PASS | N/A | 0 |
| 1048 | F1 World Grand Prix II for Game Boy Color (USA) (En,Fr,De,Es).gbc | `b102aca8a970c12603ae35d4f8ccf15f105b86141530be12e30d8ddfbe18fa94` | N/A | PASS | N/A | 0 |
| 1049 | FIFA 2000 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `94fde72e13196595fc03a097efeea6e899763cda1d6a907d489566f4fd09b1d2` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1050 | Fish Files, The (Europe) (En,Fr,De,Es,It).gbc | `bbefd503d7f43eacf10fdcf0a8b588489e7acc776ef6dcf2d0b3070258bacc5f` | N/A | PASS | N/A | 0 |
| 1051 | Fix & Foxi - Episode 1 - Lupo (Europe) (En,Fr,De).gbc | `1316dd89da140931d4f658bcc66f3c18a6ae78944c5bde8f46e429c92d2d596c` | N/A | PASS | N/A | 0 |
| 1052 | Flintstones, The - Burgertime in Bedrock (USA).gbc | `d8e7692c4bacc456d598843f8e0ed4a68120d582c62b798ef448c107883be43c` | N/A | PASS | N/A | 0 |
| 1053 | Flipper & Lopaka (Europe) (En,Fr,De,Es,It,Nl,Pt,Sv,No,Da).gbc | `93f052b08bbdc773b1cfc75ac1403ccf299ff5d3384171162f47598fb502287f` | N/A | PASS | N/A | 0 |
| 1054 | Force 21 (USA) (En,Fr,De).gbc | `1e81354b488f29e77512d9f40b4fa916065ccbaa027846c1805141514556efd6` | N/A | UNVERIFIED | N/A | 0 |
| 1055 | Formula One 2000 (USA).gbc | `97f4530c9671e4524c7604eee9f94fe248971dddd5ff2d3d3dc719b1fc2b9077` | N/A | PASS | N/A | 0 |
| 1056 | Fort Boyard (Europe) (En,Fr,De,Es,It,Nl,Pt).gbc | `dd577efc7844c150c577e8cf6f5fe5d54155ec43e3bd4c201aa2781251d02b45` | N/A | PASS | N/A | 0 |
| 1057 | Frogger (USA) (Rev 2) (GB Compatible).gbc | `167ab5831b01e964d105a59b176bcaf95987914f9ae4d97db27be25ba99fcc56` | PASS | PASS | 0 | 0 |
| 1058 | Frogger 2 (USA) (Rev 1).gbc | `80b60b53393cbd389c0976eea7b33cebdee9cb5048a1e89fe8b5983f5aa8d4c4` | N/A | PASS | N/A | 0 |
| 1059 | Galaga - Destination Earth (USA).gbc | `d96da0c0c17a164c398b2d5b02cbe92e7eafbfa755fee649d159b46e61814dc6` | N/A | PASS | N/A | 0 |
| 1060 | Gex - Enter the Gecko (USA, Europe) (GB Compatible).gbc | `ca9d168e068492644cf054a2e35f0bccc31af5899e54c05a2cbc740247014a51` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1061 | Gex 3 - Deep Pocket Gecko (USA).gbc | `af1c1c11d7039fbf03932b17629b8ad17c275d1cb638fdb2e00dab5084919cb9` | N/A | UNVERIFIED | N/A | 0 |
| 1062 | Ghosts'n Goblins (USA, Europe) (GB Compatible).gbc | `895524c63a57b94718e63cd8f71db21617e1692788659cd7cec8e3470b7921f2` | PASS | PASS | 0 | 0 |
| 1063 | Gift (Europe).gbc | `82bd853057738919822ac9c98dfb7987ecb3db3e83d9947fb8503467694b1a0f` | N/A | PASS | N/A | 0 |
| 1064 | Gobs of Games (USA) (En,Fr,De).gbc | `453e5969f5915dc2a0817e136b97f9f8bf21e997348160fa57337f090f325441` | N/A | PASS | N/A | 0 |
| 1065 | Godzilla - The Series (USA) (En,Fr,De) (GB Compatible).gbc | `d30e058e6cc5e7bd42d4616268af3a9cba9c47110585d579318f5dc85c9f9662` | PASS | PASS | 0 | 0 |
| 1066 | Godzilla - The Series - Monster Wars (USA) (En,Fr,De).gbc | `ef34c9b13105f87bdb679179548cac9f89220a08eb7d99287640552930b0f9bc` | N/A | PASS | N/A | 0 |
| 1067 | Gold and Glory - The Road to El Dorado (USA).gbc | `0f129d30e71c578d737cc9ca6be57abe68d8ba12a934da7d90a3949e192b0dfb` | N/A | PASS | N/A | 0 |
| 1068 | Golden Goal (Europe) (En,Fr,De,Es,It,Nl,Sv) (GB Compatible).gbc | `e5e5920e3515800d44e4870478a003e7833af48ab5109ec9fdb93f5d4c7d5c96` | UNVERIFIED | PASS | 0 | 0 |
| 1069 | Grand Theft Auto (USA) (GB Compatible).gbc | `77e9ab506b0995d958fa4b320b9076ee3408de063f76140663c01ae6c32ae3aa` | PASS | PASS | 0 | 0 |
| 1070 | Grand Theft Auto 2 (USA).gbc | `52e8248389c93f3efd82b19029a2eb91318d498d6c683f1e8b2d537cdd509a08` | N/A | PASS | N/A | 0 |
| 1071 | Grinch, The (USA).gbc | `e0b992222f88f970c7748c1e931c1b7773d6da206131118be4c1fb4688d359c6` | N/A | UNVERIFIED | N/A | 0 |
| 1072 | Halloween Racer (Europe) (En,Fr,De,Es,It,Pt).gbc | `a927b64fb1a2f1a06affc2f4e1e96bf9906914795e04d6f35771438b6b94c527` | N/A | PASS | N/A | 0 |
| 1073 | Harley-Davidson Motor Cycles - Race Across America (USA).gbc | `16e5a7d405dfe4d365436b4d62e0b5d271b1ec5b79c4d5b5fdd2318601cea1ce` | N/A | PASS | N/A | 0 |
| 1074 | Hello Kitty's Cube Frenzy (USA) (GB Compatible).gbc | `5dd9eac1dabd6973b33e65acee2676d124c615fe8114731a704c47e0dec79647` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1075 | Hercules - The Legendary Journeys (Europe) (En,Fr,De,Es,It,Nl).gbc | `387370606f3c7aa602a0573123bfc1cce493d187393e05841de67aef15ad9684` | N/A | PASS | N/A | 0 |
| 1076 | Heroes of Might and Magic (USA) (En,Fr,De).gbc | `f22eca467536aab1fc43dd7969513d087ed1940c808c5b130dd5a249ed980873` | N/A | PASS | N/A | 0 |
| 1077 | Heroes of Might and Magic II (USA) (En,Fr,De).gbc | `9f658458ec3007a4f5e29afe116f40575dc892e22f81ffeb86f8ee15c66bf8d1` | N/A | PASS | N/A | 0 |
| 1078 | Hexcite - The Shapes of Victory (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `7b059325a2e74ed09ccd1db7e0c9d336e45f39bdcc5f46c2aa99d1868c8df1e4` | PASS | PASS | 0 | 0 |
| 1079 | Hole in One Golf (USA) (Rumble Version) (SGB Enhanced) (GB Compatible).gbc | `1b9d53e8a6382aa34a99a9ad0d5f8fc0b686ad2d5471808d8496afd4b230be59` | PASS | PASS | 0 | 0 |
| 1080 | Hollywood Pinball (Europe) (En,Fr,De,It) (GB Compatible).gbc | `3bdace6779698e10246716164a3b5f638e686f63214149696e231a7070a34010` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1081 | Hot Wheels - Stunt Track Driver (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `805429d9dfa58783acee4b7649b0fa1d4a1f851f06f8042d53c6b873cea3e1ee` | PASS | PASS | 0 | 0 |
| 1082 | Hoyle Card Games (USA).gbc | `65bea0fa7ce00a2a2ab3f4f278d74137ca1a586de9e58bdcb396522b42fe580a` | N/A | PASS | N/A | 0 |
| 1083 | Hoyle Casino (USA).gbc | `e4a2eb4dc6bdd1eae14ebf55540b368514867aa5801dad1525047aa61f6f7265` | N/A | PASS | N/A | 0 |
| 1084 | Hugo - Black Diamond Fever (Europe) (En,Fr,De,Es,It,Nl,Pt,Sv,No,Da,Fi).gbc | `636c8634c67a2d1a3e065aba46672edb8d58b2cb10896eda0287b89ac7a4e8c3` | N/A | PASS | N/A | 0 |
| 1085 | Hugo - The Evil Mirror (Europe) (En,Fr,De,Es,It,Nl,Pt,Sv,No,Da,Fi).gbc | `f2eefc423cf582697bf5065c8e03e0b2fa4814f5f065c062262b07390c5e665a` | N/A | PASS | N/A | 0 |
| 1086 | Hype - The Time Quest (Europe) (En,Fr,De,Es,It,Nl,Sv,Da).gbc | `d1a1777f915392fc2c4c55a9d5f2571707e56842aced754d2aab698a25fce0b8` | N/A | PASS | N/A | 0 |
| 1087 | Indiana Jones and the Infernal Machine (USA, Europe) (En,Fr,De).gbc | `42568dbaba8e8e62d14154e023adc6719ddf30081b47fdb8d87c45065af09d64` | N/A | PASS | N/A | 0 |
| 1088 | Inspector Gadget - Operation Madkactus (USA).gbc | `e78988f13fa2dc00e723f3c17ed89a76ffd009756f311ca2b7d8c4b3029b49d0` | N/A | PASS | N/A | 0 |
| 1089 | International Karate 2000 (Europe).gbc | `3d0c0833af25e6369d00b00f587f68c4122d54a564789e335d16f1a7589ad2be` | N/A | PASS | N/A | 0 |
| 1090 | International Rally (USA) (SGB Enhanced) (GB Compatible).gbc | `cc2b6209b78e332d8a0d531be8dc1cbe17e9c309bb14d52bd800c7445ea23809` | PASS | PASS | 0 | 0 |
| 1091 | International Superstar Soccer 2000 (USA).gbc | `6955bb27ae81f5959a5c7b89ecfbe04f7efd6221571ecdeb2dfae2b0d0ceb4ba` | N/A | PASS | N/A | 0 |
| 1092 | International Superstar Soccer 99 (USA) (SGB Enhanced) (GB Compatible).gbc | `6618212b61c41b695c97ad0ba325b9e47839cafb2690ff5407172a345065df30` | PASS | PASS | 0 | 0 |
| 1093 | International Track & Field (USA) (SGB Enhanced) (GB Compatible).gbc | `d7b1e58add0c2ed685f2ec0d90b75f0f1d2d1f1d8e9fbed9aabe4113cc393705` | PASS | PASS | 0 | 0 |
| 1094 | Jeff Gordon XS Racing (USA) (GB Compatible).gbc | `bd4e88fb311897cef99ffe8707e1ec04f6e9a832cc1f732b829bb74f192e8175` | PASS | PASS | 0 | 0 |
| 1095 | Jeremy McGrath Supercross 2000 (USA, Europe).gbc | `876b27a884cef786dc3e3892cad474b21634e7cde674b919cec72b44b28b1a8c` | N/A | PASS | N/A | 0 |
| 1096 | Jim Henson's Bear in the Big Blue House (USA) (En,Fr,De,Es,It,Nl).gbc | `881c5ea6bbbee4a29f411dc3fa9e831323ea4703b8d52107e9920228cebd42c6` | N/A | PASS | N/A | 0 |
| 1097 | Jim Henson's Muppets (USA).gbc | `f759072e45e478335cbf57fdfdcde2a0c31aa9cdd3e0077cac9fe993137d6cda` | N/A | PASS | N/A | 0 |
| 1098 | Jimmy White's Cueball (Europe).gbc | `0bdbca4df66c0be62e3c08f816b3a53c3942ab855bf7c98bc1446933fbfe1789` | N/A | PASS | N/A | 0 |
| 1099 | JumpStart Dino Adventure - Field Trip (USA).gbc | `ccc975dedea6c0bb95333a605dc94dc6d27fb5d5a5d16fafd4026b2fb05b5b0d` | N/A | PASS | N/A | 0 |
| 1100 | Keep the Balance (Europe) (En,Fr,De,Es,It).gbc | `342a598720ec3d93899e1da5bf7d0eb91c056e3f176db9acbaa3376c78264f54` | N/A | UNVERIFIED | N/A | 0 |
| 1101 | Kelly Club (USA).gbc | `8047e5fc4701a6cd30ed5819089e8976c30c0e42a45946d5be524cbca3e34384` | N/A | PASS | N/A | 0 |
| 1102 | Ken Griffey Jr.'s Slugfest (USA).gbc | `5759871de43dd530b6e54bbd8025018576c0e5f97a2aa7128c091df33554ea91` | N/A | PASS | N/A | 0 |
| 1103 | Kirikou (Europe) (En,Fr,De,Es,It,Pt).gbc | `ddd3cc5fc53fcec81867ffbf40f89809635ed66fca5020997c5524921a5a2f10` | N/A | PASS | N/A | 0 |
| 1104 | Klax (USA, Europe).gbc | `4709a7160a834dcc3eb8537b4461ce7c2cfe3bddc427bdc3fe9d6c4be8f9f812` | N/A | PASS | N/A | 0 |
| 1105 | Klustar (USA) (GB Compatible).gbc | `532bbda059ce133cfb6e95fe555d697bfcd095bbcd4c2de8f3c34c78d12aa3f9` | PASS | PASS | 0 | 0 |
| 1106 | Knockout Kings (USA, Europe).gbc | `214710311150029f87ab0c8d67713ac446f3b75057cbebdc8960455acb1824eb` | N/A | PASS | N/A | 0 |
| 1107 | Konami GB Collection Vol.1 (Europe) (GB Compatible).gbc | `04101e6b6aa9ed4098cabc91e07e087fe03349bd18a82834f3e9987986120717` | PASS | PASS | 0 | 0 |
| 1108 | Konami GB Collection Vol.2 (Europe) (GB Compatible).gbc | `fb5a36968e09be051c15b697f899f08c3e5ca356f6a946b3723572c59660c3a2` | PASS | PASS | 0 | 0 |
| 1109 | Konami GB Collection Vol.3 (Europe) (GB Compatible).gbc | `738e6c60bea513db4e80b02b8a4ff894a8060fa1740f5021c8bc8049c42eb256` | PASS | PASS | 0 | 0 |
| 1110 | Konami GB Collection Vol.4 (Europe) (GB Compatible).gbc | `9c19f5d5e94ec9c2215d7d5505cfbb6d13b256143723c641a41b314ad19572b3` | PASS | PASS | 0 | 0 |
| 1111 | Land Before Time, The (USA).gbc | `48ad553460a47b3633ec901d3723f2bd54d5db4aad34a3eb5c7f449cea2590b9` | N/A | PASS | N/A | 0 |
| 1112 | Las Vegas Cool Hand (USA) (GB Compatible).gbc | `b4a41fbf140bb657a52548228fb8f8e6b01a603ad39b0889c1f9ea7eb88dc629` | UNVERIFIED | PASS | 0 | 0 |
| 1113 | Laura (USA).gbc | `5c4f32cbaf3e05797c5664287116480df8e640958329ba62421039326fca2a3d` | N/A | PASS | N/A | 0 |
| 1114 | LEGO Alpha Team (USA).gbc | `3e4b4f7a289eb75252539ea28f8a2310aa365099940e2f5edc03105317081c2b` | N/A | PASS | N/A | 0 |
| 1115 | LEGO Island 2 - The Brickster's Revenge (USA) (En,Fr,Es).gbc | `ba286f3d2f685e1a430ed2911eabdeb958fe9b7bed981e3ba443e06386efb9cb` | N/A | PASS | N/A | 0 |
| 1116 | LEGO Racers (USA) (En,Fr,Es).gbc | `d83362d8a3c7e7ec799faa67255bd07a9a8b5600a7599de36b4c4757a10a83c9` | N/A | PASS | N/A | 0 |
| 1117 | LEGO Stunt Rally (USA).gbc | `a89338abb26bdfc74fcefcda505411bd7b5d47f805c779997d6409dc795cb3cd` | N/A | PASS | N/A | 0 |
| 1118 | Lemmings & Oh No! More Lemmings (USA).gbc | `38b022304e44e0e2412a24a27627335c96dad80b130336ff7b8d88f08227dae2` | N/A | PASS | N/A | 0 |
| 1119 | Lil' Monster (USA) (SGB Enhanced) (GB Compatible).gbc | `e48ec7a412a65fdf763af2f12f31011796365ebc275782e8ad665abffe068b38` | PASS | PASS | 0 | 0 |
| 1120 | Lion King, The - Simba's Mighty Adventure (USA, Europe).gbc | `51143c921dfa4e7c656413f1d33e18205ea420e221b31dde88caa26ef6039ce6` | N/A | UNVERIFIED | N/A | 0 |
| 1121 | Little Mermaid II, The - Pinball Frenzy (USA) (En,Fr,De,Es,It) (Rumble Version).gbc | `e9e3b8f82c84aabf06f5061567fa23d1bfacb1c2d5cb83e31d93e0cd04716728` | N/A | PASS | N/A | 0 |
| 1122 | Little Nicky (USA).gbc | `7c4b3b579508f01b34820b4ff34f3cc6a26a265cb63ded737ad1804a8162e471` | N/A | UNVERIFIED | N/A | 0 |
| 1123 | Logical (USA).gbc | `56e4850fa6c850eee812212231ddddc25210504769f790642dd5fcafdfe5b793` | N/A | PASS | N/A | 0 |
| 1124 | Looney Tunes (USA) (GB Compatible).gbc | `17b55c1a46af87f5dae066b0fdbe2b7cac05c29c3d86800e0717ed4c6325af3e` | PASS | PASS | 0 | 0 |
| 1125 | Looney Tunes - Carrot Crazy (USA) (En,Fr,Es) (GB Compatible).gbc | `53c29bbf5a96a600e4879374215c3bc840df0343bce7ef37a2b7f043b383cb1c` | PASS | PASS | 0 | 0 |
| 1126 | Looney Tunes - Twouble! (USA) (En,Fr,Es) (GB Compatible).gbc | `36fbb05a5c6356c2e32baa7365bcd3c660f671019fcaab1bd1800acbe4823605` | PASS | PASS | 0 | 0 |
| 1127 | Looney Tunes Collector - Alert! (USA) (En,Fr,Es).gbc | `396b17eda7e0068026cd19430f26221f3c82ab48388323601e02319beeff8879` | N/A | PASS | N/A | 0 |
| 1128 | Looney Tunes Racing (USA) (En,Fr,De,Es,It,Nl).gbc | `e35c2f936f4dcffbb1fc3c5052e8f7c93594e42ee3e8765154741e258ee5172a` | N/A | PASS | N/A | 0 |
| 1129 | Lucky Luke (USA) (En,Fr,De,Es).gbc | `ff9b75f13d25595ebf286d284f6bb951648f3d67f0fd043947d3c48132441c7f` | N/A | PASS | N/A | 0 |
| 1130 | Lucky Luke - Desperado Train (Europe) (En,Fr,De,Es,It,Nl).gbc | `74197e8e74ef823b5806c86cb0a32b9a1fd8857ce8d44fd1bdd5f38e93a73d4e` | N/A | UNVERIFIED | N/A | 0 |
| 1131 | M&M's Minis Madness (USA).gbc | `2e102efe39e0825933f1fbf4b0b8cc2dbef42f3df809311a5c8a8c1d84899bf7` | N/A | PASS | N/A | 0 |
| 1132 | Madden NFL 2000 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `6fd04b08db4f6a23270c924a77a1d43037c998acf139711bc5898b810bf25cc8` | PASS | PASS | 0 | 0 |
| 1133 | Madden NFL 2001 (USA).gbc | `9d9914a8e57089bb448fd057d1b7e8e7a1d3adecdd423373a52c092818f50e32` | N/A | PASS | N/A | 0 |
| 1134 | Madden NFL 2002 (USA).gbc | `8d0389999d82ae577f752070494781fa0b3f86aac951a5f8cc16442a989c4acf` | N/A | PASS | N/A | 0 |
| 1135 | Magical Drop (USA).gbc | `ad441cb783d74a9904e70d1662253139cfc754f4ca2c1a8b65becd7f236455a5` | N/A | PASS | N/A | 0 |
| 1136 | Magical Tetris Challenge (USA).gbc | `667bd79cc7600d60d59be2f4bc8ed84589a0ab93fd88d046ebb18ef54b022d6f` | N/A | PASS | N/A | 0 |
| 1137 | Marble Madness (USA, Europe).gbc | `c1df41a27743c2a7598fba6ee6a7e4dee954861c434d4c6316c19dcf2b4aff62` | N/A | PASS | N/A | 0 |
| 1138 | Marvin Strikes Back! (USA) (En,Fr,Es).gbc | `23067c7f28e6c514e0d00a3bffb38eb12650ecce3a397df3951e9d8a2858c3ab` | N/A | PASS | N/A | 0 |
| 1139 | Mary-Kate & Ashley - Get a Clue! (USA, Europe) (GB Compatible).gbc | `d3c72565675f4f0de8f761eda91aa86a23d54b8eeac3fea68cc43397db77bf8b` | UNVERIFIED | PASS | 0 | 0 |
| 1140 | Mary-Kate and Ashley - Crush Course (USA, Europe).gbc | `d22041420c83a5c8ab630f1b9ceb65e518625426b5422685a355a319db632c1d` | N/A | UNVERIFIED | N/A | 0 |
| 1141 | Mary-Kate and Ashley - Pocket Planner (USA, Europe) (GB Compatible).gbc | `3afc54651b9a6d71d7a5a884c6b86b9e2f6d5c6380aeff2e533cd14280444f21` | PASS | PASS | 0 | 0 |
| 1142 | Mary-Kate and Ashley - Winners Circle (USA, Europe).gbc | `0e66768e70065e0af93b6c9caee8f7ed44ea4a0d0caa6d8c64441e5d60f2c1f0` | N/A | UNVERIFIED | N/A | 0 |
| 1143 | Mask of Zorro, The (USA).gbc | `0c55ff90484c1bbad58837a1830cf228186c123bec0c62d5c9eebed3b0443736` | N/A | UNVERIFIED | N/A | 0 |
| 1144 | Mat Hoffman's Pro BMX (USA, Europe).gbc | `f94de39f64347d8a77d6a179c0c7175407ea69b41cb3752648c595b41e46a5d6` | N/A | PASS | N/A | 0 |
| 1145 | Matchbox Emergency Patrol (USA, Europe).gbc | `2af36e0a28de9fb7da48a042b9719b10e1d1ca571e2ce4bce9eacdf9ef804ff0` | N/A | UNVERIFIED | N/A | 0 |
| 1146 | Maus, Die (Europe) (En,Fr,De,Es).gbc | `8fea457cfd620ac3d92df7d5c5dd73b9d424da12c993244678864069611a5191` | N/A | PASS | N/A | 0 |
| 1147 | Maya the Bee & Her Friends (Europe) (En,Fr,De) (GB Compatible).gbc | `529d9462a5279a794c47a3e3ac6685909fdc44b0cc43ee41d4eb37b635ead5aa` | PASS | PASS | 0 | 0 |
| 1148 | Maya the Bee - Garden Adventures (Europe) (En,Fr,De,Es).gbc | `4c50435da644cd769315d72e1a324837270fed1c8b284d9c715290c5f651deaf` | N/A | UNVERIFIED | N/A | 0 |
| 1149 | Men in Black - The Series (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `79b4b7a0eb41b5c20b80bbe1336dd4914666cce94da374c1611451def408cd04` | PASS | UNVERIFIED | 0 | 0 |
| 1150 | Men in Black 2 - The Series (USA) (En,Fr,De).gbc | `12221b85e44d458aac884bcd76bd993a2ab278fbc055e41a1036983b891e3b45` | N/A | UNVERIFIED | N/A | 0 |
| 1151 | Merlin (Europe) (En,Fr,De,Es,It,Nl).gbc | `0430cbbcdd56b693d40ab7b424603c639d98d5ec97e91e17ce1ede766104e765` | N/A | PASS | N/A | 0 |
| 1152 | Mia Hamm Soccer Shootout (USA).gbc | `3184f6e379e039e100f828142be344b271638bcc6e1a1dffe876d9c725c288c3` | N/A | PASS | N/A | 0 |
| 1153 | Micro Machines 1 and 2 - Twin Turbo (USA, Europe).gbc | `a4db0a776d2bc6aa7cd05ca2ae5bccc8021cde1dcb17da373b0d7d160d679a12` | N/A | PASS | N/A | 0 |
| 1154 | Micro Machines V3 (USA, Europe).gbc | `426cd51642fdf235d18f1409b4ab722486b8d378bdc7b9d4eb7143b5d6a5f95a` | N/A | PASS | N/A | 0 |
| 1155 | Micro Maniacs (Europe).gbc | `98041e3fe1887f9aa67970f75c84454e05a41dd9b265eaad371d7b306f3df4a3` | N/A | PASS | N/A | 0 |
| 1156 | Microsoft - The 6 in 1 Puzzle Collection Entertainment Pack (USA).gbc | `b256c63060b7de0386492c5d7088729be83be1851f311de42cc344fa8103f69b` | N/A | PASS | N/A | 0 |
| 1157 | Microsoft - The Best of Entertainment Pack (USA).gbc | `ac933a1136ee51af988787b4c2026c0b4cd7316ee30609face26ff79dbbb4029` | N/A | PASS | N/A | 0 |
| 1158 | Microsoft Pinball Arcade (USA).gbc | `944e6e6ee1b06bb609252cd42be0afa214d41ef2cabd0c7b1546759ba3c003d9` | N/A | PASS | N/A | 0 |
| 1159 | Midway Presents Arcade Hits - Joust & Defender (USA, Europe) (GB Compatible).gbc | `fff135261ffa7c0f04e061d865511548ee51e2008aa5c6559fc909f83dd9bd30` | PASS | PASS | 0 | 0 |
| 1160 | Midway Presents Arcade Hits - Moon Patrol & Spy Hunter (USA, Europe) (GB Compatible).gbc | `4eb0115c97133a956526f5f552c492e950a798a59ca7f5de05174e621d6c3ef7` | PASS | PASS | 0 | 0 |
| 1161 | Millennium Winter Sports (USA).gbc | `6ef4f4eda68224aafb2c41c7d647c40f6069734a6fd66e28911228ad6065b71f` | N/A | PASS | N/A | 0 |
| 1162 | Missile Command (USA) (Rumble Version).gbc | `0b3e5a9611551cc135cebfa67fe3f9aa1a54ef9855c0888b715351035908e126` | N/A | PASS | N/A | 0 |
| 1163 | Monopoly (USA) (GB Compatible).gbc | `43f1cbd786df89bfcda7f1b25fcc74b6515433a3dbe221e5c7a3e9525842afff` | PASS | PASS | 0 | 0 |
| 1164 | Monster Rancher Battle Card GB (USA) (SGB Enhanced) (GB Compatible).gbc | `aa68ab32ed97026e7cc450ff458d46c1712181e7def37512c719222ab3e1583a` | PASS | PASS | 0 | 0 |
| 1165 | Monsters, Inc. (USA, Europe).gbc | `2e35f37e830ac957a441ea27a13ce9c63ef78638ad332f6ddcd54bb57cb98fec` | N/A | PASS | N/A | 0 |
| 1166 | Montezuma's Return! (USA) (En,Es) (GB Compatible).gbc | `003097c7a363da268fa2853262c1924ee72fe23fc546834b247c359f69a684aa` | PASS | PASS | 0 | 0 |
| 1167 | Moomin's Tale (Europe) (En,Fr,De).gbc | `d9ea816b3f647f8d2164b60816abc49f598c15519e19cbae1168f0f21fb6cf8e` | N/A | PASS | N/A | 0 |
| 1168 | Moorhuhn 3 - ...Es Gibt Huhn! (Europe) (En,Fr,De,Es,It).gbc | `d33fbd840707c73d2d8b6d1392a8732b82bb14679ab6520ffa1dabcc60385fac` | N/A | UNVERIFIED | N/A | 0 |
| 1169 | Mortal Kombat 4 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `cd999acce90fb40bb1231fda253fa8a0db9e26517ed4723353429aedf4ddf5db` | PASS | PASS | 0 | 0 |
| 1170 | Mr. Nutz (USA) (En,Fr,Es).gbc | `d3148649d39fc4f5a8ca3624e022a6c92afbb82b335a3b568b514c60894bfd6b` | N/A | PASS | N/A | 0 |
| 1171 | Ms. Pac-Man - Special Color Edition (USA) (SGB Enhanced) (GB Compatible).gbc | `8e556307f484b3451429f695391820e896202b1046312473911abb72222acee3` | PASS | PASS | 0 | 0 |
| 1172 | MTV Sports - Pure Ride (USA, Europe).gbc | `08c850b0ffd7699b3a21b7e3df1fd3a9bf1b8a6488c1f3bf0f0a665486ae3207` | N/A | PASS | N/A | 0 |
| 1173 | MTV Sports - Skateboarding Featuring Andy MacDonald (USA, Europe).gbc | `528c39b67e245ec7cfd5ba1a39f4e1faf6f11d719de5b2ae56a59f9d7ba96a6b` | N/A | PASS | N/A | 0 |
| 1174 | MTV Sports - T.J. Lavin's Ultimate BMX (USA, Europe).gbc | `4e3291e8b0d729e02ed950de1b09a7dcb2eacbb82a6e4f3988ebae3085e0edf7` | N/A | PASS | N/A | 0 |
| 1175 | Mummy Returns, The (USA).gbc | `4f72ab5518786bdb03522322ef15e428c7ef46888fa82aff47b3697b512b04b9` | N/A | UNVERIFIED | N/A | 0 |
| 1176 | Mummy, The (USA).gbc | `a4dd02694ca2b9874fab8420193ba57968f7b179a5855cc0909d937b42553b44` | N/A | UNVERIFIED | N/A | 0 |
| 1177 | NASCAR 2000 (USA, Europe).gbc | `df4c492ad7636ed85d8ec631046ba20bc9720a210e4f8a47bb18a7d1ce40bfcd` | N/A | PASS | N/A | 0 |
| 1178 | NASCAR Challenge (USA) (Rumble Version).gbc | `173f7b3a9101a8f4b7ee190e7c405ae4a460fa80569b16d6d08bc41803d3d60e` | N/A | PASS | N/A | 0 |
| 1179 | NASCAR Heat (USA).gbc | `6f44e13d0e4050c4ca308a40cfc09409feeb893adf17c09c9da3493d78f8433f` | N/A | PASS | N/A | 0 |
| 1180 | NASCAR Racers (USA).gbc | `7741b1849922f0ae9f597c7ceaa73199abecebe379ca37d5a603c2798439165a` | N/A | PASS | N/A | 0 |
| 1181 | Nations, The - Land of Legends (Europe) (En,De).gbc | `e77ac10240e7eda63913e12c4c9db49b052a107682990a92bf7825c76e7ab7b0` | N/A | PASS | N/A | 0 |
| 1182 | NBA 3 on 3 Featuring Kobe Bryant (USA) (SGB Enhanced) (GB Compatible).gbc | `f8dc959d15980e85572fb16c736b819b77aab749510f486827df2d6ae4902c96` | PASS | PASS | 0 | 0 |
| 1183 | NBA Hoopz (USA).gbc | `9471eacf355a381420c65bae169e4ec7e48f651401de13664eda7b178b55e2bf` | N/A | PASS | N/A | 0 |
| 1184 | NBA in the Zone (USA) (Rev 1) (SGB Enhanced) (GB Compatible).gbc | `367222783509a7957cd0407fc8ee78e72804de0e75e0c0afd2973a655d119323` | PASS | PASS | 0 | 0 |
| 1185 | NBA in the Zone 2000 (USA).gbc | `60f56ffa14d5998836b9e03d89fef058b834cc58cce5f3e190b9db655cf4a28b` | N/A | PASS | N/A | 0 |
| 1186 | NBA Jam 2001 (USA, Europe).gbc | `aa222a14efdfc5f8e90dda0410293b8ebe7d04338d2497555e40c0d01d1206f7` | N/A | PASS | N/A | 0 |
| 1187 | NBA Jam 99 (USA, Europe) (GB Compatible).gbc | `533156768dc22029b7a3063e7d0c3e1ac6fbd347f8c313416c94c46548931618` | PASS | PASS | 0 | 0 |
| 1188 | NBA Show Time - NBA on NBC (USA).gbc | `35eaefac7713e1e7cad6829a6301bdb8a06be1daece341d2af9c0c4e64820fa6` | N/A | UNVERIFIED | N/A | 0 |
| 1189 | New Addams Family Series, The (Europe) (En,Fr,De,Es,It,Pt).gbc | `f6e4801331fc8cc44f005ca7269625922156878c19d3cbb558114bc9e35a5cec` | N/A | PASS | N/A | 0 |
| 1190 | New Adventures of Mary-Kate & Ashley, The (USA, Europe) (GB Compatible).gbc | `d83fe8332911ae860e18ba58df7daad1571664c1c38511f7f43093a27446ff39` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1191 | NFL Blitz (USA, Europe) (Rev 1) (GB Compatible).gbc | `11183ac1ed08ad438b784fb4aee43cb34e0d038735d11315204ee2be88467e12` | PASS | PASS | 0 | 0 |
| 1192 | NFL Blitz 2000 (USA).gbc | `1da4c3e328db54623adcce3ff3faa1d09f1f098ff467f30ba98ed845b90182a2` | N/A | PASS | N/A | 0 |
| 1193 | NFL Blitz 2001 (USA).gbc | `805dc311e5653e13ac4c52cb6e278971f64c6e336641f3bdfae27869742df9d1` | N/A | PASS | N/A | 0 |
| 1194 | NHL 2000 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `0514d9725e1c8f18fc36fe8428c072c4d684010390cadd89f96f48141e1c7b4b` | UNVERIFIED | UNVERIFIED | 0 | 0 |
| 1195 | NHL Blades of Steel (USA).gbc | `5a7915efb3edcbb4b4bce512359e63ad6f6ba782b0534f4bd37d8838d5df6f53` | N/A | UNVERIFIED | N/A | 0 |
| 1196 | NHL Blades of Steel 2000 (USA).gbc | `96a1592e2b744293a5deb121704f3f30f8a7c1b8ca4657b11e35a44d50cc630e` | N/A | UNVERIFIED | N/A | 0 |
| 1197 | Nicktoons Racing (USA).gbc | `32f1b6b77b50ae942d85c9563377c575ba363bb6fa14d7c730322722e3432b74` | N/A | PASS | N/A | 0 |
| 1198 | Ninja JaJaMaru - The Great World Adventure DX (USA, Europe) (Ninja JaJaMaru Retro Collection) (Switch).gbc | `1954bb60c0a7983271f247b1a815b8d47d3399ba9427cd065e52056f8dca54ad` | N/A | PASS | N/A | 0 |
| 1199 | No Fear - Downhill Mountain Biking (Europe).gbc | `466d644d30e47679c62db5364dc9d222d51f0b10f47e48e99c33a12d09568b17` | N/A | PASS | N/A | 0 |
| 1200 | Noddy and the Birthday Party (Europe) (En,Fr,De,Es).gbc | `db7a03143dee1dbeca33a3940f73ab507cdf794b45c0792ac77029811442f92a` | N/A | PASS | N/A | 0 |
| 1201 | NSYNC - Get to the Show (USA).gbc | `b7b982e2204f0f5f566b5b93e39805d980859b9190f08756d5d628437f9affb7` | N/A | PASS | N/A | 0 |
| 1202 | NYR - New York Race (Europe) (En,Fr,De,Es,It,Pt).gbc | `79a45336efd30b260c8d71721fdf364c12c049eac97ac0b12e7546c13aa31da5` | N/A | PASS | N/A | 0 |
| 1203 | O'Leary Manager 2000 (Europe) (En,Fr,De,Es,It,Nl,Ca).gbc | `08287532b74a420164e166edbd17ae79b729df822a64e91da0fddd0cd89f8463` | N/A | PASS | N/A | 0 |
| 1204 | Oddworld Adventures 2 (USA) (En,Fr,De,Es,It) (GB Compatible).gbc | `578ba02a475a7f072f221cd520853ba1bf6012c8f387c60b8f974e64a6bb8049` | PASS | PASS | 0 | 0 |
| 1205 | Pac-Man - Special Color Edition (USA) (SGB Enhanced) (GB Compatible).gbc | `dcbbc8f8128940a35c9b09624a9987a80cecb2edc8db8e48605de30b4887a3a9` | PASS | PASS | 0 | 0 |
| 1206 | Paperboy (USA, Europe).gbc | `b36e2bb2642a385ce67c059e8fb2a1cc4f63ccff56c023a3f211d81ebd4a8a77` | N/A | PASS | N/A | 0 |
| 1207 | Papyrus (Europe) (En,Fr,De,Es,It,Nl).gbc | `4e3ebae8db8c2924df2385989ff031c59de0ed5aa1f12b6fcaa9d589fb6803d5` | N/A | PASS | N/A | 0 |
| 1208 | Perfect Dark (USA, Europe) (En,Fr,De,Es,It) (Rumble Version).gbc | `f07ac278ae1dab9ce5478192701949f07de866101cd1c73bb0cf6eaa9e648ca3` | N/A | PASS | N/A | 0 |
| 1209 | Pitfall - Beyond the Jungle (USA, Europe) (GB Compatible).gbc | `11347375400080c6e2bfac1ae908d571b91bd4a5406b823c912eb9df1bd3d014` | PASS | UNVERIFIED | 0 | 0 |
| 1210 | Planet of the Apes (USA) (En,Fr,De,Es,It,Nl).gbc | `634c932dafbc56bdf9b88c02cd69540b327523c2b1d21edcb672884c9a06ef68` | N/A | UNVERIFIED | N/A | 0 |
| 1211 | Player Manager 2001 (Europe) (En,Fr).gbc | `ab6b253500be7b9a15436dec9c3771baba16e2852b995de293dea7481e0d9af6` | N/A | UNVERIFIED | N/A | 0 |
| 1212 | Pocket Bowling (USA) (GB Compatible).gbc | `34e2045b7dbdf708b33b733963e5c958b9f989ad9b334bfe00c090a7efe72dbb` | PASS | PASS | 0 | 0 |
| 1213 | Pocket Music (Europe) (En,Fr,De,Es,It).gbc | `e1fc19d3107e1f90f39d48bb2749791170d0b41bbcf139c809be2db5c6e4b714` | N/A | PASS | N/A | 0 |
| 1214 | Pocket Racing (Europe).gbc | `2829ea2c290f3c68b59b58b53d804a82df2be5a8c908cf7587636c52123c197b` | N/A | PASS | N/A | 0 |
| 1215 | Pocket Soccer (Europe) (En,Fr,De,Es,It,Pt).gbc | `28eaaeaa6b3b6b6aa97daab8fd19ad19fdaa1690aca8c0f6c86b103aa438bf9a` | N/A | PASS | N/A | 0 |
| 1216 | Polaris SnoCross (USA) (Rumble Version).gbc | `84eb1a0f7ce82719ec81c4cfcb764841b6b0a605eb65bb6d5def4401d60cd080` | N/A | PASS | N/A | 0 |
| 1217 | Pong - The Next Level (USA, Europe).gbc | `2f74f1a512d862372e0bccf09260ffb91a676cdb2391fd91f2f6bc8487d75974` | N/A | PASS | N/A | 0 |
| 1218 | Pooh and Tigger's Hunny Safari (USA).gbc | `0738cbd9348166ea844bfdf76a24ea5e6bd9aebe8411e192c32b9ec40b978f15` | N/A | PASS | N/A | 0 |
| 1219 | Portal Runner (USA).gbc | `71263e3c69c10712b5b5f5499fe2b38c25c9639b897a06cb44543eda4cf236d7` | N/A | PASS | N/A | 0 |
| 1220 | Power Quest (USA) (En-US,En-GB,Fr,De,Es,It) (SGB Enhanced) (GB Compatible).gbc | `8fe813c33c533bbee15419090eac90205f7a04ba1aa9ab6943ad7a27c31378e6` | PASS | PASS | 0 | 0 |
| 1221 | Power Spike - Pro Beach Volleyball (USA).gbc | `31b74f6377aec0043149f6e7c5e9db8ff0603625fa3c9412d8f8d8e5f479f4f5` | N/A | PASS | N/A | 0 |
| 1222 | Powerpuff Girls, The - Bad Mojo Jojo (USA) (Rev 2).gbc | `34b15cf563dc27a6179483b06498906dd0a7162694e00320148bcbbc898ca3be` | N/A | UNVERIFIED | N/A | 0 |
| 1223 | Powerpuff Girls, The - Battle Him (USA) (Rev 1).gbc | `55ead4dfec4eeed3bbb000bad8c9622929405c2ddd5074ff758658ac9bec6102` | N/A | UNVERIFIED | N/A | 0 |
| 1224 | Powerpuff Girls, The - Paint the Townsville Green (USA) (Rev 2).gbc | `94f5100985f3f95ba522bce4d85aadee60fce651984f8f169d8a2349bffc230a` | N/A | UNVERIFIED | N/A | 0 |
| 1225 | Prince Naseem Boxing (Europe) (En,Fr,De).gbc | `f37be66463e29fb8c82228f26f3150b4e61bed4fc121f9d93e621b22a8153e6b` | N/A | PASS | N/A | 0 |
| 1226 | Prince of Persia (USA, Europe) (En,Fr,De,Es,It) (GB Compatible).gbc | `1be467d23153e9c7e9fb77213c639e502299a059a0085c51289fc006109bd6e6` | PASS | PASS | 0 | 0 |
| 1227 | Pro Darts (USA).gbc | `de5926f07e97a086aaf504f6048c4e3493e572878ff2f3331eb99b0020ddb7a2` | N/A | PASS | N/A | 0 |
| 1228 | Pro Pool (USA) (En,Fr,De).gbc | `2c67b700546b9f4c3ec8790218a473316e824b8cc0baf5cb79afb0e8eb3ca33b` | N/A | PASS | N/A | 0 |
| 1229 | Puchi Carat (Europe) (SGB Enhanced) (GB Compatible).gbc | `fbf8c7ae3e5eb86bf8469b8c25e04bf2a68625bd466a09b4c9c9ffd81d789e67` | PASS | PASS | 0 | 0 |
| 1230 | Puzzle Master (USA) (GB Compatible).gbc | `0eb85ed981b9b8840c041bd7edb685ef9834e2d92ea3516856631c0f8edbc53e` | PASS | PASS | 0 | 0 |
| 1231 | Puzzled (USA).gbc | `cfc6560d1385808cfd5c242a9f3aa38892c6ab2cb242d0767115144c633708b6` | N/A | PASS | N/A | 0 |
| 1232 | Q-bert (USA).gbc | `878a21de57986965bf2c68774119180d21dbd5111eef4a9a70ffd0f9f6bdbf7b` | N/A | PASS | N/A | 0 |
| 1233 | Qix Adventure (Europe).gbc | `0ccfd1166f7e6158c8d4189e5dc9a11724fce01f375f2a78f54ed4a41d7beb0c` | N/A | PASS | N/A | 0 |
| 1234 | Quest - Brian's Journey (USA) (GB Compatible).gbc | `6242b49e85e9652c278ceae22fd5c888495222b4ba78c0a82bb925f2acf66ac1` | PASS | PASS | 0 | 0 |
| 1235 | Quest - Fantasy Challenge (USA) (SGB Enhanced) (GB Compatible).gbc | `3f6cdd669637c8a3aaaf02c9ae833e820a3e7f9e882e5cbb246bda5aa616ff87` | PASS | PASS | 0 | 0 |
| 1236 | Quest for Camelot (USA, Australia) (En,Fr,Es) (SGB Enhanced) (GB Compatible).gbc | `d6f87bca0273bed53e657b241bee53e9d760759eaed318507906dbe8f10ef277` | PASS | PASS | 0 | 0 |
| 1237 | Racin' Ratz (USA).gbc | `664a532bbaef3f044ceeda8ce696f1a24cdb613525e8990cea0fb6458c067d9d` | N/A | PASS | N/A | 0 |
| 1238 | Rainbow Islands (Europe) (En,Fr,De,Es,It).gbc | `68307334b762be9822ea099848df983565f9c2d861a32fd81008a7593c09e517` | N/A | PASS | N/A | 0 |
| 1239 | Rampage - World Tour (USA, Europe) (GB Compatible).gbc | `1a8bfa0e55e89241a9843e440e8e2a93dae906c654378e8b27df27e360de826c` | PASS | PASS | 0 | 0 |
| 1240 | Rampage 2 - Universal Tour (USA, Europe).gbc | `ff3915dab21e648cc8f30b28702db6d6784c8e01792d9a5c17a50a9f5994e48c` | N/A | UNVERIFIED | N/A | 0 |
| 1241 | Rampart (USA).gbc | `7a7c6e496fbca4aa39d42d3a3af4d79e9795dbef35c01ab34db0ac7ab003b793` | N/A | PASS | N/A | 0 |
| 1242 | Rats! (USA) (En,Es) (GB Compatible).gbc | `aa71cc17d6726670cf8f310709126a57857b6d236c75f808ce7457ece604a984` | UNVERIFIED | PASS | 0 | 0 |
| 1243 | Razor Freestyle Scooter (USA).gbc | `9bae7bcfc9f5e2acdcd5d08e766633fd67fabf5bfd61bb086ca7f1c6963602e0` | N/A | PASS | N/A | 0 |
| 1244 | Ready 2 Rumble Boxing (USA) (Rumble Version).gbc | `82ae6847816b6c92ab766c233f876249bc771760e016a7609ee5f92d70e88352` | N/A | PASS | N/A | 0 |
| 1245 | Rescue Heroes - Fire Frenzy (USA).gbc | `985986e19f0d993b5fc9ffc55cabffe2a230c9cd79e5a9c858a8995a275c2c9a` | N/A | PASS | N/A | 0 |
| 1246 | Rhino Rumble (USA, Europe).gbc | `5d7efe8f937eda0f42836482b728db9be2a5caf95d95b7985387e95b5448e3d3` | N/A | PASS | N/A | 0 |
| 1247 | Rip-Tide Racer (Europe) (En,Fr,De,Es,It) (GB Compatible).gbc | `fe2e8b11645406428c42ada7667bfcf9f4d7f6bd0001f976604601d96305af0a` | PASS | PASS | 0 | 0 |
| 1248 | Road Champs - BXS Stunt Biking (USA, Europe).gbc | `c447358cabfb1d72d872732b47684990ba800a4e18d312d82bc70f2b54a83205` | N/A | PASS | N/A | 0 |
| 1249 | Road Rash (USA, Europe).gbc | `ea6b20a61c3b4735f984ea9de77619b4ab39b83425fc78e7e30f281c8b8f769e` | N/A | PASS | N/A | 0 |
| 1250 | Roadsters (USA) (En,Fr,De,Es,It,Nl) (GB Compatible).gbc | `43ddfe9f974fb76e79f83016a40604642c6d0b750e65eac107f9b556139eac0f` | PASS | PASS | 0 | 0 |
| 1251 | Robin Hood (Europe) (En,Fr,De,Es,It,Nl).gbc | `407128e484d288fda8a32c18e8cc4bf7e5faca0b32495c147095b5df6e6cd6c1` | N/A | PASS | N/A | 0 |
| 1252 | RoboCop (Europe) (En,Fr,De,Es,It,Nl).gbc | `4b27ea8b8de6da9939654d7df6b863eee4f0c0cc04f9172076a45ebbcf13ecb2` | N/A | PASS | N/A | 0 |
| 1253 | Robopon - Sun Version (USA) (SGB Enhanced) (GB Compatible).gbc | `211362382e3637edece46d5ccd470061466a37cd7794777f140ec3f228166e5a` | PASS | PASS | 0 | 0 |
| 1254 | Robot Wars - Metal Mayhem (Europe) (En,Fr,De,It,Nl,Sv).gbc | `0a7d07a07d3b1b8d157ed23785ed93760ba8fe30c9223c5838e57afd46f60557` | N/A | UNVERIFIED | N/A | 0 |
| 1255 | Rocket Power - Gettin' Air (USA, Europe).gbc | `d47bc7d265d70a141d378add0423db6da750a0f5dfd14c913583880d4d52efe9` | N/A | UNVERIFIED | N/A | 0 |
| 1256 | Rocky Mountain - Trophy Hunter (USA).gbc | `83150bb5524b4729eac403c74e8e92d7193f9b7e7dbcd5ad50b60f3c83ade0dc` | N/A | PASS | N/A | 0 |
| 1257 | Roland Garros French Open (Europe) (En,Fr,De,Es,It,Nl).gbc | `3efc2e63eba0239925554afa45499964b7be7325bdd0fd6a1befe517cfd0bd4f` | N/A | PASS | N/A | 0 |
| 1258 | Ronaldo V-Soccer (USA) (En,Fr,Es,Pt) (GB Compatible).gbc | `d8dcf848f5e17885e0cfe585d2729a70a8706ecd470faacf2b4d92e1907995b7` | PASS | PASS | 0 | 0 |
| 1259 | Roswell Conspiracies - Aliens, Myths & Legends (USA) (En,Fr,De).gbc | `66d600c244ddc9ccbc80b62f9e4fb6c2f11fdcd6b36685bed7d49054a75955b5` | N/A | PASS | N/A | 0 |
| 1260 | Rox (USA, Europe) (GB Compatible).gbc | `e71bb9ef999b5dac8f09f0e8c0f25ee5e318a0635889a7bd51354e2b2756ec20` | PASS | PASS | 0 | 0 |
| 1261 | Rugrats - Time Travelers (USA, Europe) (GB Compatible).gbc | `a1d4ca4eb27f14080bfa7e48be047d33f67b5f43f488fe378efabdd7fef1b262` | PASS | PASS | 0 | 0 |
| 1262 | Rugrats - Totally Angelica (USA, Europe).gbc | `409ec5e4dbf87a8f6fe4e86d52402ea70c24ceb2653fe83a94f7cb0646a08333` | N/A | PASS | N/A | 0 |
| 1263 | Rugrats in Paris - The Movie (USA, Europe).gbc | `d769aad02ded9685ae14a5286a0f0a2a109e444376e3956f3a99b9b1a07e7f5c` | N/A | UNVERIFIED | N/A | 0 |
| 1264 | Rugrats Movie, The (USA) (SGB Enhanced) (GB Compatible).gbc | `31a91811870ad2017fda7334f63c077b0566f9cf57652a9c34a0319134a12805` | PASS | PASS | 0 | 0 |
| 1265 | Saban's Power Rangers - Lightspeed Rescue (USA, Europe).gbc | `ee63015ae6eba9e7f51446af4ae6941cd1b46cac1cd6d0c1b6cc1154ddf4cdb6` | N/A | PASS | N/A | 0 |
| 1266 | Saban's Power Rangers - Time Force (USA, Europe).gbc | `91368206a6fa408d50a9f6e606f4c06646e23255e94ad04ac1df7acb7853e1b6` | N/A | PASS | N/A | 0 |
| 1267 | Sabrina - The Animated Series - Spooked! (USA, Europe).gbc | `47dbe306f7bf01fd2500ebc40cac9b0af633daa3b4fd9499e03a4150423d9301` | N/A | PASS | N/A | 0 |
| 1268 | Sabrina - The Animated Series - Zapped! (USA, Europe).gbc | `783881f1a93f802f6dc96b7961d35cf1c1dbd4ef76b61d02b6bf19c1678adfc0` | N/A | PASS | N/A | 0 |
| 1269 | San Francisco Rush 2049 (USA, Europe).gbc | `4d6d40ebac2e6aa3dc7c2c006fe4e499d75d0f2a8d6bfec346e352b743418dcc` | N/A | PASS | N/A | 0 |
| 1270 | Santa Claus Junior (Europe).gbc | `301883cec3dea499814d76c273ebfbcbc9f9cc3b2b12b8ca2d36eb45cf2dcad2` | N/A | PASS | N/A | 0 |
| 1271 | Scooby-Doo! - Classic Creep Capers (USA, Europe).gbc | `da934314ae7934480bcb64b43046a1de8702b69b43439fa233fd67863b6dad1b` | N/A | PASS | N/A | 0 |
| 1272 | Scrabble (Europe).gbc | `4bfb4d2f92b1258513c36c0eb09dd1fb84e84518e0bc1fc578eef8e421c5394f` | N/A | PASS | N/A | 0 |
| 1273 | Sesame Street - Elmo's 123s (USA) (GB Compatible).gbc | `c3c4c77c08d0d709ecaa2042aa03d5e0b4edbc398de53cc4d27038654f73b4f5` | PASS | PASS | 0 | 0 |
| 1274 | Sesame Street - Elmo's ABCs (USA) (GB Compatible).gbc | `87a841928dad3dd1f9ccbf8ac03872a9e7271c94818a1703bfa9ee2202f350ea` | PASS | PASS | 0 | 0 |
| 1275 | Sesame Street - The Adventures of Elmo in Grouchland (USA) (GB Compatible).gbc | `597fa8f5d7c06dc6537e5f6e310e70666a9829b8d53b2e9c96c6d38f9285c94c` | PASS | PASS | 0 | 0 |
| 1276 | Sesame Street Sports (USA).gbc | `fe53e8f020a9f522c41990f7f0f95443c9953117523299d1f57c7d318ce5422a` | N/A | PASS | N/A | 0 |
| 1277 | Sgt. Rock - On the Frontline (USA).gbc | `10afe3d9e05f61dd375dd028d983f3f4f32800d203f94a418da30417d75d66c8` | N/A | PASS | N/A | 0 |
| 1278 | Shadowgate Classic (USA, Europe) (En,Fr,De,Es,Sv) (GB Compatible).gbc | `2e3e9bfd375c3eeb7b50428935eda7fbc323a6107d49b83683b0e97c21c7c087` | PASS | PASS | 0 | 0 |
| 1279 | Shamus (USA, Europe) (GB Compatible).gbc | `adbcfca8bc1d91efe69853182a5d183d0d3d3e8b32b2590411b9b54ed8c78a5f` | UNVERIFIED | PASS | 0 | 0 |
| 1280 | Shanghai Pocket (USA) (SGB Enhanced) (GB Compatible).gbc | `ef549917fddd223cf6afaee79f6475c507bba4ef5ad1a94491df0dad72d78286` | PASS | PASS | 0 | 0 |
| 1281 | Shaun Palmer's Pro Snowboarder (USA, Australia).gbc | `ffec556c29c47faa81c44ab803fbd088c008f23f13c6113ff2104ec88c2ceb5a` | N/A | PASS | N/A | 0 |
| 1282 | Shrek - Fairy Tale Freakdown (USA, Europe) (En,Fr,De,Es,It).gbc | `6a4f67f84d3ddd43385aacacdedc38aa58d091912465bf6a5f6b6278a4f3247b` | N/A | PASS | N/A | 0 |
| 1283 | Simpsons, The - Night of the Living Treehouse of Horror (USA, Europe).gbc | `22182e21179bd56028a1c9be09b83c7800d04a3b4d8cd0186be615f54647ddf8` | N/A | PASS | N/A | 0 |
| 1284 | Smurfs Nightmare, The (USA).gbc | `7eed902380f9119adacbf6d7324d0e6924388b452baa353989358ef3d51dc3cd` | N/A | PASS | N/A | 0 |
| 1285 | Snoopy Tennis (USA) (En,Fr,Es).gbc | `f6ecba22c85de73e4139451ca9dea59cb3d68bfa2474e97a3f207ad73a81c077` | N/A | PASS | N/A | 0 |
| 1286 | Snow White and the Seven Dwarfs (USA).gbc | `2de3baca10d62a1be7c2316516815e1988cb1661588d48f89928b365b9945f97` | N/A | PASS | N/A | 0 |
| 1287 | Soccer Manager (Europe) (En,Fr,De,Es).gbc | `8fccc934ad888f6d84fad871bdba96e9f81d78e2f90036556b4cec737a69b320` | N/A | PASS | N/A | 0 |
| 1288 | Space Invaders (USA, Europe) (GB Compatible).gbc | `48f70d850203beb151f4bbcedd721921c00437fa2c7bda56904ef0a64ac8752a` | PASS | UNVERIFIED | 0 | 0 |
| 1289 | Space Marauder (USA).gbc | `c84accad1cc05913a034ff54bc936a908438c84b0dddce5138d79c11006c9cf2` | N/A | PASS | N/A | 0 |
| 1290 | Spacestation Silicon Valley (Europe) (En,Fr,De,Es,It,Nl,Sv) (GB Compatible).gbc | `e56503d3524c746d88256320e6d47ebea5e5e300b2e618d5e21def9dab3a8981` | UNVERIFIED | PASS | 0 | 0 |
| 1291 | Spawn (USA).gbc | `9449a119c3331eab9cb01f4884c4c04b9dbf3f27a8784bb7395dfd46c1529f89` | N/A | PASS | N/A | 0 |
| 1292 | Speedy Gonzales - Aztec Adventure (USA, Europe) (GB Compatible).gbc | `290f9d2ebd3221142873aa9650dc3276b577f1cfaf4ea2bc407f66a1ae110139` | UNVERIFIED | PASS | 0 | 0 |
| 1293 | Spider-Man (USA, Europe).gbc | `10d4bf7347f4dd91047dd30d0a078db5183dd5b7e0e6b38a0c72601232315e55` | N/A | UNVERIFIED | N/A | 0 |
| 1294 | Spider-Man 2 - The Sinister Six (USA, Europe).gbc | `a17ecdd9dec7903cace690cd97ed3e4568940abd6106cb949c9e95994e5967f9` | N/A | PASS | N/A | 0 |
| 1295 | Spirou - The Robot Invasion (Europe) (En,Fr,De,Es,It,Nl,Da).gbc | `681c6404c120268b1f3f23438e621ae5cd5f5d328053d43cbd8ba02e65164bf8` | N/A | PASS | N/A | 0 |
| 1296 | SpongeBob SquarePants - Legend of the Lost Spatula (USA, Europe).gbc | `d79e0795066dad3b87f51965463715394769c8904352d6d429b4698067faef26` | N/A | PASS | N/A | 0 |
| 1297 | Spy vs Spy (USA).gbc | `21dff6ecc8628075838e84f13977a1cc172e94188868e13ccca5a1e6f193920f` | N/A | UNVERIFIED | N/A | 0 |
| 1298 | Star Wars - Yoda Stories (USA, Europe) (GB Compatible).gbc | `7face6a651ffcafcd18f7673ce1ae5cb254253a9e00b7fe0bbac37de61835d5d` | UNVERIFIED | PASS | 0 | 0 |
| 1299 | Star Wars Episode I - Obi-Wan's Adventures (USA).gbc | `3d1141ec4547e1809ddc5276c15427e1c1f5932de132bafb90dd153ba8f45b38` | N/A | PASS | N/A | 0 |
| 1300 | Star Wars Episode I - Racer (USA, Europe) (Rumble Version).gbc | `b6d957a75f12a26a5f3bb40f71c0cb7fae7448db090044c494305d402757efb8` | N/A | PASS | N/A | 0 |
| 1301 | Street Fighter Alpha - Warriors' Dreams (USA).gbc | `5393db89f3763c973438d8a6abd4ff83c404fe6cd58a8041adf2cd6d85535835` | N/A | PASS | N/A | 0 |
| 1302 | Stuart Little - The Journey Home (USA, Europe).gbc | `e73db77294d3fe82ae5b19797be0996801e204a7ec4cd2abfe1b7964b3b08863` | N/A | PASS | N/A | 0 |
| 1303 | Super Breakout! (USA) (GB Compatible).gbc | `be805b8c607bbf1fdaade6345f244da20ba6ca8ac587402445b8f272a0d708d7` | PASS | PASS | 0 | 0 |
| 1304 | Super Mario Bros. Deluxe (USA, Europe) (Rev 1).gbc | `db81dd4acbd0c7a3b9004f169ee278450c764c842ae777abd28073fbedf4078b` | N/A | PASS | N/A | 0 |
| 1305 | Supercross Freestyle (Europe) (En,Fr,De,Es,It).gbc | `eeb6746a2ef06a3bdf49ceef1fef904fed34ee9d03e8e60d256a46fa281dafb5` | N/A | PASS | N/A | 0 |
| 1306 | Suzuki Alstare Extreme Racing (Europe) (En,Fr,De,Es,It,Nl).gbc | `5ae217530face3c08a434f6d02fa5fb2d3d7769ee849890af69e3af429347970` | N/A | PASS | N/A | 0 |
| 1307 | SWiV (Europe) (En,Fr,De,Es,It).gbc | `312d9a1fc74689ee7d3b19eeb21655ec3f65dfea70042d7cefe1feacb9a2b2d3` | N/A | PASS | N/A | 0 |
| 1308 | Tarzan (USA, Europe).gbc | `375ef1a7885eaf145a6209f7053578687f21751f064a3bbd37dab183cbbf0aed` | N/A | PASS | N/A | 0 |
| 1309 | Tasmanian Devil - Munching Madness (USA) (En,Fr,De,Es,It) (GB Compatible).gbc | `a4e0144c259a2ee1ac9c859161e483a0be36245ffac663f7475aeb8e7d3aa9fe` | PASS | PASS | 0 | 0 |
| 1310 | Tech Deck Skateboarding (USA, Europe).gbc | `e195c06f44a5eb12ff4b8d41b8c19bbbf819aba0d84a6d7cb3ba79bd2c628e77` | N/A | PASS | N/A | 0 |
| 1311 | Test Drive 2001 (USA).gbc | `f42d2f887e75a308b431987f564f8c01f2cfcbc4613a19d770f82e81e3b551af` | N/A | PASS | N/A | 0 |
| 1312 | Test Drive 6 (USA) (GB Compatible).gbc | `3e3eaca840d2bf6f23253191bb7f0e081a84499a26586a14c117507f462ceb9f` | PASS | PASS | 0 | 0 |
| 1313 | Test Drive Cycles (USA).gbc | `f8ba0cd870130130118b3a1c7e3b74de39a74d5a0ebb7b3976983d7636e01dae` | N/A | PASS | N/A | 0 |
| 1314 | Test Drive Le Mans (USA) (En,Fr,Es).gbc | `fe1d7d2bb2eb3dc7b7729702bb4faf2a21c1ca4147bd2b6a6374d4c4fc9a99ed` | N/A | PASS | N/A | 0 |
| 1315 | Test Drive Off-Road 3 (USA) (Rumble Version) (SGB Enhanced) (GB Compatible).gbc | `9ecb72731dce21bbef9b98ea05bb5cd1552673705377f55963d41fcc0e530513` | PASS | PASS | 0 | 0 |
| 1316 | Thunderbirds (Europe) (En,Fr,De,Es,It).gbc | `a0a542454f26b2f19b3f6fba8815b25564cc44908a074ffa0773c6285efb75f7` | N/A | PASS | N/A | 0 |
| 1317 | Tiger Woods PGA Tour 2000 (USA, Europe) (GB Compatible).gbc | `d95e72f7411677ec81704e3c9a1d93701d1248e3682279b854c676c27078ea24` | PASS | PASS | 0 | 0 |
| 1318 | Tintin - Le Temple Du Soleil (Europe) (En,Fr,De).gbc | `4c859ad08f74bcc004f01a69a7d380cdcdea79eb731a09f935337921096e4c20` | N/A | PASS | N/A | 0 |
| 1319 | Tintin au Tibet (Europe) (En,Fr,De,Es,It,Nl,Sv).gbc | `23bd5133e9e15bff7149aa1664e633223825987ae83d39ebdab78833be6fcc32` | N/A | PASS | N/A | 0 |
| 1320 | Tiny Toon Adventures - Buster Saves the Day (USA).gbc | `ef8b5fb4cc993f2e6093be5b106bb4d81b54dd00771f7191e92c6babae8b98f4` | N/A | UNVERIFIED | N/A | 0 |
| 1321 | Tiny Toon Adventures - Dizzy's Candy Quest (Europe) (En,Fr,De,Es,It,Nl).gbc | `d880795da3cf08c1d41cb2aec1ae6ce31e1e2ccbc0b07bee6db59805ea6e5579` | N/A | PASS | N/A | 0 |
| 1322 | Titus the Fox (USA) (GB Compatible).gbc | `7efdacefa6dfb33cfd24698484dc1007c6b526b1ec7f9932efb5f747471f2176` | PASS | PASS | 0 | 0 |
| 1323 | TNN Outdoors Fishing Champ (USA) (SGB Enhanced) (GB Compatible).gbc | `a72873ebbd66422463ad5aa6d96584414ff8cac7547a249091a5b146b04c8077` | PASS | PASS | 0 | 0 |
| 1324 | TOCA Touring Car Championship (USA, Europe).gbc | `5400a42077f4aa74918bf6ba3d5e19981cfc1d3412c88d8b402f6c39ca6df005` | N/A | PASS | N/A | 0 |
| 1325 | Tom and Jerry (USA, Europe).gbc | `597f70c8d600427fee6f3a3714115bad30b24402dd830c36dc010a7b3a92a7a3` | N/A | PASS | N/A | 0 |
| 1326 | Tom and Jerry - Mouse Hunt (USA) (En,Fr,Es).gbc | `e425e7d651b08a436439a9066334e44fdc668f959494b4f0be6dcb4f22540425` | N/A | PASS | N/A | 0 |
| 1327 | Tom and Jerry in - Mouse Attacks! (USA) (Rev 1).gbc | `0b08fdaeb445c0121f2e1797d4229838215a89f64289be30b02fb7bc9091a3bd` | N/A | PASS | N/A | 0 |
| 1328 | Tom Clancy's Rainbow Six (USA, Europe) (En,Fr,De).gbc | `aceaf844999ea06e30bb7ee60f722e2e022d2e4f521ba26a9f60dfa9eb15de98` | N/A | PASS | N/A | 0 |
| 1329 | Tonic Trouble (Europe) (En,Fr,De,Es,It,Nl).gbc | `dbe953d62dd9b1ca3b341b19da6c4d20c4e2e902a580f8a579881db6d4d8186f` | N/A | PASS | N/A | 0 |
| 1330 | Tonka Construction Site (USA).gbc | `534b99128d132872295f6827733b88e9a2861fe1df759aaab324ddc34683f67c` | N/A | UNVERIFIED | N/A | 0 |
| 1331 | Tonka Raceway (USA) (Rumble Version).gbc | `2a1cac8b2124ce670f6b67d84cd3712e84f82186355afecdbd7cd175b63fdb53` | N/A | PASS | N/A | 0 |
| 1332 | Tony Hawk's Pro Skater (USA, Europe).gbc | `a365aa4da19001f6894ce64ba1cf184e9144362353cdf3db3eae49ac8a8a347c` | N/A | PASS | N/A | 0 |
| 1333 | Tony Hawk's Pro Skater 2 (USA, Europe).gbc | `9b3505986288ff7f7648472e3caa555c044ec1f6b0e8f656f64811fd65b489a3` | N/A | PASS | N/A | 0 |
| 1334 | Tony Hawk's Pro Skater 3 (USA, Europe).gbc | `1320a14ccfcd0e36a578620ea943da13655f85ed2a99f31eb96bd43b7bde57ec` | N/A | PASS | N/A | 0 |
| 1335 | Toobin' (USA).gbc | `7bb6166645cf51153f7deefe77d274a5a616b2149f43d8ad128a9781066327c8` | N/A | PASS | N/A | 0 |
| 1336 | Toonsylvania (USA).gbc | `8ab810218773a7c4e2d4d47f8a3090fd07bca34643c834b161aef2b157008f94` | N/A | PASS | N/A | 0 |
| 1337 | Tootuff (Europe) (En,Fr,De,Es,It,Nl).gbc | `2c858be7f821072dd099673e597282d03d0d85ce7ac7fce39d3740017ef78151` | N/A | PASS | N/A | 0 |
| 1338 | Top Gear Pocket (USA) (Rumble Version).gbc | `1878a9fa68e052362b0fbb13421db1ae822ffd74b69db34217455f9e43ce61dd` | N/A | PASS | N/A | 0 |
| 1339 | Top Gear Pocket 2 (USA).gbc | `976b837a48218903e55ae86b943db2a3bf49c1aba0e5d6e135cb2e775416382e` | N/A | PASS | N/A | 0 |
| 1340 | Top Gun - Fire Storm (USA, Europe) (En,Fr,De,Es,It,Nl).gbc | `5a8e55e4093dcb55ada3dd67df5a3ef10eece5162950abb3d5f11f11663c91ba` | N/A | PASS | N/A | 0 |
| 1341 | Towers - Lord Baniff's Deceit (USA, Europe).gbc | `8904819fceb0a8b725a3cb54aa5337d3a31cb237bb1fa06f9f547db4e98140b1` | N/A | PASS | N/A | 0 |
| 1342 | Toy Story 2 (USA, Europe) (SGB Enhanced) (GB Compatible).gbc | `d1d87a478143bc157242d78f27c9563c5a9c0932608e020b2a26f0fe780842c2` | PASS | PASS | 0 | 0 |
| 1343 | Toy Story Racer (USA, Europe).gbc | `9eb9901ecc2a7f73da451989c3ec1c664e0198ebc71c6886b9da67d27c0fde1b` | N/A | PASS | N/A | 0 |
| 1344 | Trick Boarder (USA).gbc | `9438048093f6b1d5d02d181548687d8510c4982973bdfd5bd721701f2fad1ebb` | N/A | PASS | N/A | 0 |
| 1345 | Triple Play 2001 (USA, Europe).gbc | `9047447e6ff5b0b510732befa3f48a464aebfa9ba06274b3cf6120b25e8dd033` | N/A | UNVERIFIED | N/A | 0 |
| 1346 | Trouballs (USA).gbc | `2a9aa5ad0ea2900ca7333128861e37d79ed4a3bc7c308d894d5b15dcceed442c` | N/A | PASS | N/A | 0 |
| 1347 | Tweenies - Doodles' Bones (Europe) (En,De,Es,It).gbc | `01b4c6e82281be113eaff5acc7704b1458cab9bc3c10c4505a0fade60c9899b3` | N/A | PASS | N/A | 0 |
| 1348 | Tweety's High-Flying Adventure (USA).gbc | `6980d4f587b1c9f51108ebfb4e6bb651661001562c6d61142cfdf406b2918638` | N/A | PASS | N/A | 0 |
| 1349 | Ultimate Fighting Championship (USA).gbc | `da38056c1adf104cb51b21543aa9652a66056e4ac364635858a65ec9722c1852` | N/A | PASS | N/A | 0 |
| 1350 | Ultimate Paintball (USA, Europe).gbc | `dfb26e2e1380281e26099a683a94c7fe10aca7d099c4f2fb9bc4dbf13fd2c2e3` | N/A | PASS | N/A | 0 |
| 1351 | Ultimate Surfing (USA).gbc | `d754df17f15bfc0f8b611a570dd0104110b852f582fb29b894aad4fd26bc31ac` | N/A | PASS | N/A | 0 |
| 1352 | Uno (USA) (GB Compatible).gbc | `102dabffa56271534c651579445c13a375e7978f37bdcccc3271e9320c3710fa` | PASS | PASS | 0 | 0 |
| 1353 | V-Rally - Edition 99 (USA) (En,Fr,Es).gbc | `16ceed5ade848711b11b3af437756bdb7d2b21c05ad72e6944612ead3d96c4c4` | N/A | PASS | N/A | 0 |
| 1354 | Vegas Games (USA).gbc | `1e22d9be7e8b1466aca8dd989ba87c8b67dc1bb67e3fb663dfdbe41b16ab06fe` | N/A | PASS | N/A | 0 |
| 1355 | Vigilante 8 (USA) (Rumble Version).gbc | `051d4572f04045bf3677f67ef508b208c6b9c9c1d56eeed6001ad5d4608f4d19` | N/A | PASS | N/A | 0 |
| 1356 | VIP (USA) (En,Fr,Es).gbc | `e638424ffbf7b8b5477b088a73a3a6b1d16bf40bb4a9c26607ff08b8850b9975` | N/A | PASS | N/A | 0 |
| 1357 | Walt Disney World Quest - Magical Racing Tour (USA, Europe).gbc | `26641ac05cac90c70d9ad0fcce15d175bd71bb631638ee21df9b719ab643850a` | N/A | PASS | N/A | 0 |
| 1358 | Warriors of Might and Magic (USA) (En,Fr,De).gbc | `69f23d391a278a749c1d414990a0348f0f24c991dc0c37caedcb733cfa92b276` | N/A | PASS | N/A | 0 |
| 1359 | WCW Mayhem (USA, Europe).gbc | `ba9f622de5f4b0d9ad5e43be1f51ce08f33375dc53a21bd737fea17a16de22db` | N/A | PASS | N/A | 0 |
| 1360 | WDL - World Destruction League - Thunder Tanks (USA) (En,Fr,De).gbc | `111d001da1c88554a831e1900f6138ae4fe535bbdbde777e5ef39f2d9e754c81` | N/A | PASS | N/A | 0 |
| 1361 | Wetrix (Europe) (En,Fr,De).gbc | `867ce3c107553d01ab41fad1d18d56d72744e70ae6971a07804e79b840b7340d` | N/A | PASS | N/A | 0 |
| 1362 | Who Wants to Be a Millionaire - 2nd Edition (USA).gbc | `b915f6ffe0dd3ab9fe8972468013334a0c6d3f664982bc8ed8888e54d5bbbebf` | N/A | UNVERIFIED | N/A | 0 |
| 1363 | Wild Thornberrys, The - Rambler (USA).gbc | `d44ae33b81fc2ffebcb3a68a325265f10adcb696675d1b4de7f3f77cb910f8fe` | N/A | PASS | N/A | 0 |
| 1364 | Wings of Fury (USA) (GB Compatible).gbc | `ab7848c777b461c1b4d04d564b3fcc4da2d7ea5817aba142af49e96813fc3a27` | PASS | PASS | 0 | 0 |
| 1365 | Winnie the Pooh - Adventures in the 100 Acre Wood (USA).gbc | `48781a21e2aeb055c0d1cc59240b83ae8eed34ea933b421d0a861c6a5eba5af8` | N/A | UNVERIFIED | N/A | 0 |
| 1366 | Woody Woodpecker (USA).gbc | `2c7a8b3cb8f78c133de141f9b28f1a57d067029c7e142bae37036c2d2a49b76f` | N/A | UNVERIFIED | N/A | 0 |
| 1367 | Woody Woodpecker Racing (USA).gbc | `dbf0232cccc516a0a52d8932d1a824cdf5e9ff0b61ebb8a531044c5b199b81e7` | N/A | PASS | N/A | 0 |
| 1368 | Worms Armageddon (USA) (En,Fr,Es).gbc | `1dcf6c7397b5a5660f19d7ef103e09e7ad7059396f79de6b94475478ee3c9a6a` | N/A | PASS | N/A | 0 |
| 1369 | WWF Attitude (USA, Europe).gbc | `39ac758fdc93ff256eb0373b74e3c19176c157d4c166cfc8b3ab365e4ba4ed97` | N/A | PASS | N/A | 0 |
| 1370 | WWF Betrayal (USA, Europe).gbc | `26edc5a691ccbb92c44aa73f261709f8f875d7323ae35c5375715b07a5e16909` | N/A | PASS | N/A | 0 |
| 1371 | WWF WrestleMania 2000 (USA, Europe) (GB Compatible).gbc | `e5971b4a0c14a8dc06386844975ea76a65a9f81539e43bbe90a6bed198990b15` | PASS | PASS | 0 | 0 |
| 1372 | X-Men - Mutant Academy (USA, Europe) (Rev 1).gbc | `c8ff7126786e842abad5ec674957e543b535c49236656d5d7b8254c785999ad3` | N/A | PASS | N/A | 0 |
| 1373 | X-Men - Mutant Wars (USA, Europe).gbc | `e8b42d935ea865f0b00f2a5447c8695799116e33dea30eaec5159ce7df225348` | N/A | PASS | N/A | 0 |
| 1374 | X-Men - Wolverine's Rage (USA).gbc | `f0a11dc5f08f3841ca8cc0a13a53298f7a1ea639259355c90fb889209cce1ce2` | N/A | PASS | N/A | 0 |
| 1375 | Xena - Warrior Princess (USA, Europe) (En,Fr,De,Es,It,Nl).gbc | `e004c6c53fb1f5d97b7d75788d8c023512cc2ebcae96d0470f28f1966367a1ca` | N/A | PASS | N/A | 0 |
| 1376 | Xtreme Sports (USA).gbc | `c7cc3b37b21529a933c4e5c11582a5e111911130bfb9f1797f7cb32c983d69e8` | N/A | PASS | N/A | 0 |
| 1377 | Xtreme Wheels (USA).gbc | `05fcd4a0ee6ffcbd4c7cc35801b36da35d35dd4f2128eda1b084b6e6d78836ee` | N/A | PASS | N/A | 0 |
| 1378 | Yars' Revenge (USA, Europe) (GB Compatible).gbc | `f9545c9ab61004d9e96d52f24a0f22222566fcb33f91fd951a098e086cf830a8` | PASS | PASS | 0 | 0 |
| 1379 | Yogi Bear - Great Balloon Blast (USA).gbc | `79847fc3769d81c17f95f7d4797b25129c5bf416e9da2a16ab2d09d71e9b9bbe` | N/A | PASS | N/A | 0 |
| 1380 | Zebco Fishing! (USA) (Rumble Version).gbc | `99cf951803b7fb3bfb16bd7c0affa410f56cb9f59b8ade3eeceebdf027d7a4c1` | N/A | PASS | N/A | 0 |
| 1381 | Zidane - Football Generation (Europe) (En,Fr,De,Es,It).gbc | `b4f7387b9a74d7501147567be9539007a0baa7f27bdd150a6743984b31f6bb3a` | N/A | PASS | N/A | 0 |
| 1382 | Zoboomafoo - Playtime in Zobooland (USA).gbc | `f259b50b97841718bf1535abd1d1b7c9b33a14ad19e65ceccedc0d6926bf918a` | N/A | PASS | N/A | 0 |

## Historical completed extended verification

All 1,221 initially UNVERIFIED combinations were retested for 1,200 emulated frames. 941 were promoted to PASS; 280 remain UNVERIFIED. Initial evidence is preserved separately.

## Remaining work

Initial execution and the first extended sweep are complete. Revisit the remaining 280 unverified results in a separate follow-up stage using longer execution and alternate inputs. Initial and follow-up statuses are recorded separately in the CSV; the chart shows the latest evidence-supported status. A future v0.3.1 title-screen rerun should check all combinations, with particular attention to the 280 unresolved historical cases and changed GBC rendering/timing. The current loader sweep does not alter startup verdicts.
