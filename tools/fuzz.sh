#!/bin/bash
# tools/fuzz.sh [steps] "scenes" [seed] : play the given scenes with random keys under ASan + UBSan.
cd "$(dirname "$0")/.."
ZIP=${VB_ZIP:-$(ls gamedata/*.zip 2>/dev/null | head -1)}
STEPS=${1:-6000}; SCENES=${2:-"3 4 5 6 7 8 9 10 24"}; SEED=${3:-1}
mkdir -p build-host
cat > build-host/fuzz.c <<'C'
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "sound.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface s = { SCREEN_W, SCREEN_H, px };
	if (data_open(argv[1]) || zg_game_start(&g, atoi(argv[2]))) return 2;
	g.save_dir = argv[5];
	sound_open();
	srand((unsigned)atoi(argv[4]));
	unsigned keys = 0;
	long steps = atol(argv[3]);
	for (long i = 0; i < steps && !g.quit; i++) {
		if (rand() % 20 == 0) keys = (unsigned)rand() & 255;
		if (rand() % 400 == 0) keys = K_B1;
		zg_game_step(&g, keys, (i & 1) ? &s : NULL);
		for (int k = 0; k < g.naudio; k++) sound_event(&g.audio[k]);
	}
	printf("scene %s: %ld steps, now in scene %d\n", argv[2], steps, g.scene.id);
	sound_close();
	zg_game_stop(&g);
	return 0;
}
C
gcc -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -std=gnu99 -Wall -Wno-unused-function -Isrc -o build-host/fuzz build-host/fuzz.c src/engine.c src/vm.c src/vmx.c src/collision.c src/message.c src/save.c src/level.c src/sound.c src/particle.c src/trig.c src/zg.c src/patch.c src/lang.c src/langpic.c src/langsheets.c src/tutorial_text.c src/gfx.c src/draw.c src/data.c src/phl_time.c -lm -lpthread 2>&1 | grep -E "error" && exit 1
mkdir -p build-host/fuzz-out
for sc in $SCENES; do
	build-host/fuzz "$ZIP" "$sc" "$STEPS" "$SEED" build-host/fuzz-out 2>&1 | grep -a -v "^particles\|^engine:\|^script: command\|^sound:" | head -12
done
