#!/bin/sh
set -eu

PORT_DIR=/mnt/sdcard/roms/ports/vampireblaze
# As in the Hydra Castle Labyrinth port: the program runs from gamedata/, where
# the game's original archive lives, so saves stay apart from shipped files.
cd "$PORT_DIR/gamedata"
rm -f /mnt/sdcard/cubegm/port_error.txt
[ -f "$PORT_DIR/log.txt" ] && mv -f "$PORT_DIR/log.txt" "$PORT_DIR/log.prev.txt"

# The first run (the one that makes the picture cache) is kept apart: its whole log is copied to log.first.txt
# when the game ends, so that it is not overwritten by later runs.
FIRST=0
[ -f "$PORT_DIR/gamedata/cache/stamp.txt" ] || FIRST=1

# The port's own output goes to log.txt in the port folder, ending with an
# exit code line, so a problem can be diagnosed from the card.
rc=0
"$PORT_DIR/vampireblaze.mipsel" < /dev/null > "$PORT_DIR/log.txt" 2>&1 || rc=$?
echo "EXIT CODE: $rc" >> "$PORT_DIR/log.txt"
[ "$FIRST" = 1 ] && cp -f "$PORT_DIR/log.txt" "$PORT_DIR/log.first.txt"
exit "$rc"
