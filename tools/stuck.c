/* stuck <zip> <scene> <steps> <seed> : plays with random keys (mostly right + jump) and reports when the hero
 * (event 720 in the stages) stays put in mid-air with a direction held. */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	const long d0 = getenv("DUMP") ? atol(getenv("DUMP")) : -1, dn = getenv("DUMPN") ? atol(getenv("DUMPN")) : 1, de = getenv("DUMPE") ? atol(getenv("DUMPE")) : 60;
	const int hero = argc > 5 ? atoi(argv[5]) : 720;
	if (data_open(argv[1]) || zg_game_start(&g, atoi(argv[2]))) return 2;
	g.save_dir = getenv("SK_DIR") ? getenv("SK_DIR") : "build-host/fuzz-out";
	srand((unsigned)atoi(argv[4]));
	unsigned keys = 0;
	const long steps = atol(argv[3]);
	float lx = -1, ly = -1, maxx = 0;
	long since = 0, air = 0, hurt = 0;
	for (long i = 0; i < steps; i++) {
		if (i >= 1100 && i % 15 == 0) {
			keys = K_RIGHT;
			if (rand() % 4 == 0) keys = K_LEFT;
			if (rand() % 3 == 0) keys |= K_B4;                 /* jump */
			if (rand() % 3 == 0) keys |= K_B3;                 /* attack */
			if (rand() % 6 == 0) keys |= K_B2;                 /* guard */
			if (rand() % 8 == 0) keys |= K_UP;
			if (rand() % 8 == 0) keys |= K_DOWN;
		}
		if (i < 1100) keys = (i >= 800 && i < 806) ? K_B1 : 0;       /* the title: Start */
		const int dump = d0 >= 0 && i >= d0 && i < d0 + dn * de && (i - d0) % de == 0;
		zg_game_step(&g, keys, dump ? &scr : NULL);
		if (dump) { char name[256]; snprintf(name, sizeof(name), "build-host/dump%05ld.ppm", i); FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H); for (int q = 0; q < SCREEN_W * SCREEN_H; q++) { unsigned v = px[q]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); } fclose(f); }
		if (i > 1200 && g.scene.id != 3) { printf("scene changed to %d at step %ld, furthest x %.0f\n", g.scene.id, i, maxx); return 0; }
		const float x = zg_getf(&g, hero, R_XNPOS), y = zg_getf(&g, hero, R_YNPOS);
		if (x == lx && y == ly && (keys & (K_LEFT | K_RIGHT)) && zg_geti(&g, hero, R_STATE) == ZG_ACTIVE) since++; else since = 0;
		lx = x; ly = y; if (x > maxx && zg_geti(&g, hero, R_STATE) == ZG_ACTIVE) maxx = x;
		const int b41 = zg_geti(&g, hero, R_B + 41 * 4), anim = zg_geti(&g, hero, R_NOWANM);
		air = zg_geti(&g, hero, R_STATE) == ZG_ACTIVE && b41 == 1 ? air + 1 : 0;
		hurt = zg_geti(&g, hero, R_STATE) == ZG_ACTIVE && (anim == 13 || anim == 14) ? hurt + 1 : 0;
		if (air == 600 || hurt == 300) {
			printf("LONG %s at step %ld: pos %.1f,%.1f b41=%d anim=%d yadd=%g xadd=%g keys=%x\n", air == 600 ? "AIR" : "HURT", i, x, y, b41, anim,
			       zg_getf(&g, hero, R_YADD), zg_getf(&g, hero, R_XADD), keys);
			return 1;
		}
		if (since == 240) {
			printf("STUCK at step %ld: pos %.1f,%.1f b41=%d b37=%d b47=%d b31=%d anim=%d keys=%x yadd=%g xadd=%g state=%d\n", i, x, y,
			       zg_geti(&g, hero, R_B + 41 * 4), zg_geti(&g, hero, R_B + 37 * 4), zg_geti(&g, hero, R_B + 47 * 4),
			       zg_geti(&g, hero, R_B + 31 * 4), zg_geti(&g, hero, R_NOWANM), keys, zg_getf(&g, hero, R_YADD),
			       zg_getf(&g, hero, R_XADD), zg_geti(&g, hero, R_STATE));
			return 1;
		}
	}
	printf("no stuck in %ld steps; hero ends at %.1f,%.1f\n", steps, lx, ly);
	return 0;
}
