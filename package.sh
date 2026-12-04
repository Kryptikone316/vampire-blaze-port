#!/bin/bash
# package.sh [box art]: assembles the download in dist/. It holds NO game files: the player brings their own copy of
# the free Steam game (see README.txt and gamedata/PUT-GAME-FILES-HERE.txt in it).
#   [box art]   500x500 PNG for the Ports list (the port's own, not part of this repository)
# Needs ./build.sh sf3500 release first.
set -euo pipefail
cd "$(dirname "$0")"
VERSION=1.0.0
ART=${1:-}
BIN=build-sf3500-release/vampireblaze.mipsel
[ -f "$BIN" ] || { echo "build first: ./build.sh sf3500 release" >&2; exit 1; }
mkdir -p dist
STAGE=$(mktemp -d dist/stage.XXXXXX)
P=$STAGE/vampireblaze
mkdir -p "$P/gamedata" "$P/licenses" "$P/lang"
cp "package-src/Vampire Blaze.sh" "$STAGE/"
cp "$BIN" package-src/run.sh package-src/README.txt package-src/NOTICE.md "$P/"
cp package-src/PUT-GAME-FILES-HERE.txt "$P/gamedata/"
cp lang/ui.*.txt "$P/lang/"
cp package-src/licenses/*.txt licenses/*.txt "$P/licenses/"
if [ -n "$ART" ]; then
	mkdir -p "$STAGE/.res"
	cp "$ART" "$P/boxart.png"
	cp "$ART" "$STAGE/.res/Vampire Blaze.png"
fi
chmod +x "$STAGE/Vampire Blaze.sh" "$P/run.sh" "$P/vampireblaze.mipsel"
OUT=dist/vampire-blaze-sf3500-v$VERSION.zip
rm -f "$OUT"
python3 -I - "$STAGE" "$OUT" <<'PY'
import os, sys, zipfile
stage, out = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for root, dirs, files in os.walk(stage):
        dirs.sort()
        for f in sorted(files):
            full = os.path.join(root, f)
            info = zipfile.ZipInfo.from_file(full, os.path.relpath(full, stage))
            info.date_time = (2026, 1, 1, 0, 0, 0)
            with open(full, "rb") as fh:
                z.writestr(info, fh.read(), zipfile.ZIP_DEFLATED)
print("wrote", out)
PY
rm -rf "$STAGE"
sha256sum "$OUT"
# nothing of the game may be in it
if unzip -l "$OUT" | grep -qiE "scene\.scn|\.evd|\.png.*BMP|MUSIC|WAV/"; then echo "THE PACKAGE CONTAINS GAME FILES" >&2; exit 1; fi
unzip -l "$OUT"
