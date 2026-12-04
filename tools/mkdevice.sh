#!/bin/bash
# tools/mkdevice.sh <out folder> [<Steam game folder>]
# Builds the card layout: <out>/roms/ports/{Vampire Blaze.sh, vampireblaze/...}. Needs ./build.sh sf3500 first.
# Without the second argument the package holds no game files (what is distributed: the player puts their own
# Steam folder "vampireblaze" into gamedata/). With it, that folder is copied into gamedata/ too, for testing on
# the owner's own card only - such a package must never be shared.
set -euo pipefail
cd "$(dirname "$0")/.."
OUT=${1:?usage: tools/mkdevice.sh <out folder> [<Steam game folder>]}
BOXART=${BOXART:-$HOME/handhelds/Development/Datafrog/SF3500/ports/vampire-blaze/boxart.png}
P=$OUT/roms/ports/vampireblaze
rm -rf "${OUT:?}"; mkdir -p "$P/gamedata" "$P/lang"
cp "package-src/Vampire Blaze.sh" "$OUT/roms/ports/"
cp package-src/run.sh "$P/"
cp build-sf3500/vampireblaze.mipsel "$P/"
[ -f "$BOXART" ] && cp "$BOXART" "$P/boxart.png"
cp package-src/PUT-GAME-FILES-HERE.txt "$P/gamedata/"
cp lang/ui.*.txt "$P/lang/"
if [ -n "${2:-}" ]; then
	[ -f "$2/scene.scn" ] || { echo "$2 has no scene.scn"; exit 1; }
	mkdir -p "$P/gamedata/vampireblaze"
	cp -r "$2"/. "$P/gamedata/vampireblaze/"
	echo "NOTE: this package holds the game's files: for your own card only."
fi
chmod +x "$OUT/roms/ports/Vampire Blaze.sh" "$P/run.sh" "$P/vampireblaze.mipsel"
echo "built $OUT"; find "$OUT" -type f | head -12 | xargs ls -la | awk '{print $5, $9}'; du -sh "$OUT"
