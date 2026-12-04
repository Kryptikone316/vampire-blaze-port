#!/bin/bash
# tools/sweep.sh <data> <scene> <g26> <steps> <seed> : builds and runs the random-play sweep (see sweep.c)
cd "$(dirname "$0")/.."
mkdir -p build-host build-host/sk/h
gcc -O2 -std=gnu99 -Wall -Wno-unused-function -Isrc -o build-host/sweep tools/sweep.c src/engine.c src/vm.c src/vmx.c src/collision.c src/message.c src/save.c src/level.c src/sound.c src/particle.c src/trig.c src/zg.c src/patch.c src/lang.c src/langpic.c src/langsheets.c src/tutorial_text.c src/gfx.c src/phl_time.c src/draw.c src/data.c -lm -lpthread 2> build-host/sweep.log || { grep -m5 error build-host/sweep.log; exit 1; }
build-host/sweep "$@" 2>&1 | grep -v "^data:"
