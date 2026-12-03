/* sweep <data> <scene> <g26> <steps> <seed> : starts a stage directly and plays it with random keys (mostly right,
 * jump and attack). Prints scene changes, the furthest x of the hero (event 720) and how it ends; the engine itself
 * reports commands and particle settings it does not know yet on stderr. */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (argc < 6 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	g.global[26] = atoi(argv[3]); g.global[31] = 1; g.global[8] = 16; g.global[3] = 3; g.global[9] = 5;
	zg_change_scene(&g, atoi(argv[2]));
	srand((unsigned)atoi(argv[5]));
	const long steps = atol(argv[4]);
	int last = g.scene.id;
	unsigned keys = 0;
	float maxx = 0;
	long idle = 0;
	printf("start scene %d g26=%d (%d events)\n", last, g.global[26], g.scene.total);
	for (long i = 0; i < steps; i++) {
		if (i % 15 == 0) {
			keys = K_RIGHT;
			if (rand() % 5 == 0) keys = K_LEFT;
			if (rand() % 3 == 0) keys |= K_B4;
			if (rand() % 2 == 0) keys |= K_B3;
			if (rand() % 8 == 0) keys |= K_UP;
			if (rand() % 12 == 0) keys |= K_DOWN;
			if (rand() % 25 == 0) keys = K_B1;
		}
		zg_game_step(&g, keys, (i % 600 == 0) ? &scr : NULL);
		if (g.scene.id != last) { printf("step %ld: scene %d -> %d (g26=%d maxx %.0f)\n", i, last, g.scene.id, g.global[26], maxx); last = g.scene.id; }
		float x = zg_getf(&g, 720, R_XNPOS);
		if (zg_geti(&g, 720, R_STATE) == ZG_ACTIVE && x > maxx && x < 1e7f) maxx = x;
		if (x > 1e8f || x < -1e8f) { printf("hero position broken at step %ld: %g\n", i, x); return 1; }
		(void)idle;
	}
	printf("done %ld steps in scene %d: hero x %.0f (furthest %.0f) state %d hp-ish g=%d,%d\n", steps, g.scene.id,
	       zg_getf(&g, 720, R_XNPOS), maxx, zg_geti(&g, 720, R_STATE), g.global[3], g.global[9]);
	return 0;
}
