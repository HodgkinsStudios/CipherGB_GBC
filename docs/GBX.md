# GBX 1.0 cartridge metadata

Both cores accept the public GBX 1.0 format (64-byte big-endian footer) for ROM-only, MBC1, MBC1M, MBC2, MBC3 and MBC5 configurations supported by the existing implementation. `.gbx` can be opened directly or as the only ROM entry in a ZIP. The footer describes hardware, is excluded from mapped ROM, and does not change the game bytes. The original internal title and CGB mode flag remain authoritative; a real BIOS can still reject an invalid original logo/header. Invalid metadata or unsupported controller/feature combinations are rejected; raw loading behavior is unchanged.

Use `scripts/wrap_gbx.py` with independently established hardware metadata. The script does not guess hardware or overwrite source or destination files:

```sh
python3 scripts/wrap_gbx.py original.gb game.gbx --mapper MBC1
```

Optional arguments: `--ram-bytes`, `--battery`, `--timer`, `--rumble`, `--expect-sha256`. Only supported mapper geometries and flags are accepted. GBX versions other than 1.0, custom mapper variables and unimplemented mapper tags are not supported yet. A successful startup with a chosen controller is evidence of software compatibility under that configuration, not proof of physical cartridge wiring or a full gameplay pass. Explicit cartridge configuration is not a substitute for verified automatic detection.

Specification: https://hhug.me/gbx/1.0 and https://hhug.me/gbx/mappers

## Graphical and direct launch with explicit cartridge configuration

The frontend automatically detects supported ROM/GBX hardware. The cartridge metadata override menu has been removed; explicit command-line or backend overrides remain available for independently established hardware configurations.

The frontend can apply the same standard GBX metadata directly in memory to an original raw `.gb`/`.gbc` image or single-ROM ZIP, without writing a second file:

```sh
./built/CipherGB_GBC --mapper MBC1 /path/to/original.gb
```

Supported values: `ROM`, `MBC1`, `MB1M`, `MBC2`, `MBC3`, `MBC5`. Optional flags: `--ram-bytes N`, `--battery`, `--rumble`, `--timer`. The original ROM and mode flag remain unchanged. Only the initial command-line load uses this selection; opening another ROM from the File menu returns to normal detection. Explicit configurations have separate save-file identities (`.cart-MAPPER-RAM-FLAGS.sav` and `.rtc`) to prevent overwriting an ordinary save. Existing GBX files cannot be rewrapped using these flags. Use an independently established hardware configuration, not a speculative automatic mapper override.
