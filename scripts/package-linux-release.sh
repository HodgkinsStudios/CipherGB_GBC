#!/usr/bin/env bash
# Package an already verified Linux x64 Release build; never publishes anything.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
version="$(sed -n 's/^#define CIPHER_PRODUCT_VERSION "\([^"]*\)"$/\1/p' "$ROOT/include/cipher_version.h")"
[[ -n "$version" && "$(uname -m)" == x86_64 ]]
[[ "$("$ROOT/built/CipherGB_GBC" --version)" == "CipherGB_GBC $version" ]]
name="CipherGB_GBC-v${version}-Linux-x64"
out="${1:-$ROOT/dist}"; mkdir -p "$out"; out="$(cd "$out" && pwd)"
temp="$(mktemp -d)"; trap 'rm -rf "$temp"' EXIT
stage="$temp/$name"; mkdir "$stage"
cp "$ROOT/built/CipherGB_GBC" "$stage/"
for core in GB GBC; do
  for suffix in so so.0 "so.$version"; do
    cp -L "$ROOT/built/libCipher${core}_Core.$suffix" "$stage/"
  done
done
cp "$ROOT/docs/RELEASE_NOTES_v$version.md" "$stage/README.txt"
cp "$ROOT/docs/LEGAL_AND_ATTRIBUTION.md" "$ROOT/docs/USER_GUIDE.md" "$ROOT/docs/FRONTEND_FEATURE_PARITY.md" "$stage/"
cp "$ROOT/third_party/ciphernes_ui/LICENSE" "$stage/CIPHER_UI_LICENSE.txt"
(cd "$temp"; cmake -E tar cf "$out/$name.zip" --format=zip "$name")
unzip -tq "$out/$name.zip"
mkdir "$temp/check"; unzip -q "$out/$name.zip" -d "$temp/check"
exe="$temp/check/$name/CipherGB_GBC"
[[ "$("$exe" --version)" == "CipherGB_GBC $version" ]]
ldd "$exe" | tee "$temp/ldd.txt"
if grep -q 'not found' "$temp/ldd.txt"; then exit 1; fi
(cd "$out"; sha256sum "$name.zip" > "$name.zip.sha256")
printf 'Verified archive: %s/%s.zip\n' "$out" "$name"
