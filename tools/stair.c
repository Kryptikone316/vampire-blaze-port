/* stair <zip> <x> <keys> : walks right to hero x, then holds the keys (names: up down left right b1..b4) and prints the hero each 10 steps. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	const int hero = 720;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	const float x0 = (float)atof(argv[2]);
	unsigned want = 0;
	if (strstr(argv[3], "up")) want |= K_UP;
	if (strstr(argv[3], "down")) want |= K_DOWN;
	if (strstr(argv[3], "left")) want |= K_LEFT;
	if (strstr(argv[3], "right")) want |= K_RIGHT;
	if (strstr(argv[3], "b4")) want |= K_B4;
	if (strstr(argv[3], "b3")) want |= K_B3;
	unsigned last_keys = 0;
	long started = -1, still = 0;
	float lx = 0, ly = 0;
	srand(argc > 4 ? atoi(argv[4]) : 0);
	for (long i = 0; i < 4000; i++) {
		unsigned keys = 0;
		if (i >= 800 && i < 806) keys = K_B1;
		else if (i >= 1100) {
			if (started < 0 && zg_getf(&g, hero, R_XNPOS) >= x0) started = i;
			keys = started < 0 ? K_RIGHT : want;
			if (started >= 0 && argc > 4 && i - started > 25 && ((i - started) % 2) == 0) {   /* random taps once climbing */
				keys = 0;
				for (int b = 0; b < 7; b++) if (rand() % 4 == 0) keys |= (1u << b);
				keys &= 0x6f;
				if (rand() % 3 == 0) keys |= K_UP;
			} else if (started >= 0 && argc > 4 && i - started > 25) keys = last_keys;
		}
		last_keys = keys;
		zg_game_step(&g, keys, NULL);
		if (started >= 0 && argc > 4) {
			const float x = zg_getf(&g, hero, R_XNPOS), y = zg_getf(&g, hero, R_YNPOS);
			still = (x == lx && y == ly && zg_geti(&g, hero, R_B + 41 * 4) == 2) ? still + 1 : 0;
			lx = x; ly = y;
			if (still == 100) { printf("CLIMB STUCK at +%ld: pos %.1f,%.1f anim %d g28 %d g29 %d keys %x\n", i - started, x, y, zg_geti(&g, hero, R_NOWANM), g.global[28], g.global[29], keys); return 1; }
		}
		if (argc <= 4 && started >= 0 && (i - started) % 10 == 0 && i - started < 600)
			printf("+%ld: pos %.1f,%.1f anim %d b41 %d b10 %d g28 %d g29 %d g30 %d f2 %g f3 %g yadd %g\n", i - started, zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS),
			       zg_geti(&g, hero, R_NOWANM), zg_geti(&g, hero, R_B + 41 * 4), zg_geti(&g, hero, R_B + 10 * 4), g.global[28], g.global[29], g.global[30],
			       zg_getf(&g, hero, R_F + 8), zg_getf(&g, hero, R_F + 12), zg_getf(&g, hero, R_YADD));
	}
	return 0;
}
