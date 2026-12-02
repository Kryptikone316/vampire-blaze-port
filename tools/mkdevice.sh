#!/bin/bash
# tools/mkdevice.sh <out folder>: a test package for the card: <out>/roms/ports/{Vampire Blaze.sh, vampireblaze/...}
# Needs ./build.sh sf3500 first and the original archive in gamedata/.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:?usage: tools/mkdevice.sh <out folder>}
P=$OUT/roms/ports/vampireblaze
rm -rf "$OUT"; mkdir -p "$P/gamedata"
cp "package-src/Vampire Blaze.sh" "$OUT/roms/ports/"
cp package-src/run.sh "$P/"
cp build-sf3500/vampireblaze.mipsel "$P/"
cp gamedata/3556-VampireBlaze.zip "$P/gamedata/"
chmod +x "$OUT/roms/ports/Vampire Blaze.sh" "$P/run.sh" "$P/vampireblaze.mipsel"
echo "built $OUT"; find "$OUT" -type f | xargs ls -la | awk '{print $5, $9}'
