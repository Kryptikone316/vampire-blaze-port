/* flow <zip> <g26> <scene>: starts <scene> with g26 and lists the scenes the game goes through by itself */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	g.global[26] = atoi(argv[2]); g.global[31] = 1; g.global[8] = 16; g.global[3] = 3;
	zg_change_scene(&g, atoi(argv[3]));
	int last = g.scene.id;
	printf("start scene %d g26=%d\n", last, g.global[26]);
	for (long i = 0; i < 6000; i++) {
		zg_game_step(&g, (i % 300 < 3) ? K_B1 : 0, &scr);
		if (g.scene.id != last) { printf("step %ld: scene %d -> %d (g26=%d)\n", i, last, g.scene.id, g.global[26]); last = g.scene.id; }
	}
	return 0;
}
