/* stair2 <zip> <xright> <xstop>: walk right to xright, walk left to xstop, wait 20 steps, then hold Up; print the hero each 10 steps. */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	const int hero = 720;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	const float xr = (float)atof(argv[2]), xs = (float)atof(argv[3]);
	int phase = 0; long t = 0;
	for (long i = 0; i < 3000; i++) {
		unsigned keys = 0;
		const float x = zg_getf(&g, hero, R_XNPOS);
		if (i >= 800 && i < 806) keys = K_B1;
		else if (i >= 1100) {
			if (phase == 0) { keys = K_RIGHT; if (x >= xr) phase = 1; }
			else if (phase == 1) { keys = K_LEFT; if (x <= xs) { phase = 2; t = i; } }
			else if (phase == 2) { keys = 0; if (i - t > 20) { phase = 3; t = i; } }
			else keys = K_UP;
		}
		zg_game_step(&g, keys, NULL);
		if (phase == 3 && (i - t) % 10 == 0 && i - t < 200)
			printf("+%ld: pos %.1f,%.1f anim %d b41 %d b10 %d b11 %d g28 %d g29 %d f1 %g\n", i - t, x, zg_getf(&g, hero, R_YNPOS), zg_geti(&g, hero, R_NOWANM),
			       zg_geti(&g, hero, R_B + 41 * 4), zg_geti(&g, hero, R_B + 10 * 4), zg_geti(&g, hero, R_B + 11 * 4), g.global[28], g.global[29], zg_getf(&g, hero, R_F + 4));
	}
	return 0;
}
