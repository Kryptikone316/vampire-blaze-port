#!/bin/bash
# tools/navigator.sh <data> <character> <replay out> <seed> [first] [last] [macros]   (PC: finds the way and records it)
# tools/navigator.sh <data> --replay <file>                                              (PC)
# With QEMU=1 the same program is built for the handheld's MIPS and run under qemu-user (use it with --replay).
cd "$(dirname "$0")/.."
mkdir -p build-host build-host/sk/h
SRC="tools/navigator.c src/engine.c src/vm.c src/vmx.c src/collision.c src/message.c src/save.c src/level.c src/sound.c src/particle.c src/trig.c src/zg.c src/patch.c src/lang.c src/langpic.c src/langsheets.c src/tutorial_text.c src/gfx.c src/phl_time.c src/draw.c src/data.c"
if [ -n "$QEMU" ]; then
	TC=${SF3500_TC:-$HOME/handhelds/sf3000-work/buildroot/output/host}
	SR=$TC/mipsel-buildroot-linux-gnu/sysroot
	$TC/bin/mips-mti-linux-gnu-gcc --sysroot=$SR -EL -mips32r2 -mtune=74kc -mhard-float -O2 -std=gnu99 -Isrc -DVB_RELEASE=1 -o build-host/navigator.mipsel $SRC -lm -lpthread 2> build-host/navigator.log || { grep -m5 error build-host/navigator.log; exit 1; }
	Q=$(flatpak-spawn --host sh -c 'command -v qemu-mipsel-static || ls /timeshift/snapshots/*/localhost/usr/bin/qemu-mipsel-static 2>/dev/null | tail -1')
	flatpak-spawn --host $Q -L $SR "$PWD/build-host/navigator.mipsel" "$@" 2>&1 | grep -v "^data:\|^particles\|^engine"
else
	gcc -O2 -std=gnu99 -Wall -Wno-unused-function -Isrc -DVB_RELEASE=1 -o build-host/navigator $SRC -lm -lpthread 2> build-host/navigator.log || { grep -m5 -E "error|warning" build-host/navigator.log; exit 1; }
	build-host/navigator "$@" 2>&1 | grep -v "^data:\|^particles\|^engine"
fi
