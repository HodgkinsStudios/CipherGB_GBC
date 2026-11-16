# Legal and Attribution Review — CipherGB_GBC v0.1

**Status:** pre-publication checklist; no license grant implied.

## Project ownership and open-source license

The source identifies HodgkinsStudios / Jacob Hodgkins as the project author. This repository-preparation pass does **not** verify ownership of every contribution or choose an open-source license on the owner's behalf. No `LICENSE` document is shipped until a license is explicitly selected and the rights holder authorizes it.

A public GitHub repository without a license does **not** automatically give others permission to copy, modify or redistribute the source. Before a public release: choose and add the intended license, verify all contributions are compatible with it, and verify any incorporated third-party code and asset obligations.

## Trademark, artwork and games

CipherGB_GBC is independent software and is not affiliated with Nintendo. Nintendo, Game Boy, Game Boy Color and any depicted game imagery/names are third-party marks or creative works owned by their respective rights holders. The supplied project emblem depicts branded devices and recognizable game-style content. **Use of the supplied image in this prepared repository does not establish that publication, modification or merchandising rights have been cleared.** Obtain permission or replace the relevant portions if necessary before public distribution.

Do not bundle third-party game ROMs, console boot ROMs or redistributable test-ROM binaries unless their licenses and permissions have been independently confirmed. User-provided test inputs from the private development work were intentionally excluded from the source ZIP.

## Build/test dependencies

The build uses CMake, compiler toolchains, X11 and zlib. The optional controller backend loads SDL2 dynamically at runtime. Refer to the applicable licenses of those external dependencies in their distributions; they are not bundled here. External Blargg/Mooneye/Wilbertpol test-ROM projects remain linked as references only; their test binaries are not packaged.

## Actions before publication

1. Choose a source license and add an accurate `LICENSE` file.
2. Review the supplied emblem for third-party rights and approve its public use or replace it.
3. Review third-party code/assets, notice obligations, and dependencies.
4. Make sure publication contains no private ROMs, BIOS images, saves or secrets.
5. Keep the accuracy caveats visible in the public README and release description.
