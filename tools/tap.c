/* tap <zip> <steps after the title> <seed> [period]: taps buttons at random (a new random set every `period` steps, 2 by default,
 * walking right now and then) and reports when the hero stays exactly as he is for 150 steps. */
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
	g.save_dir = getenv("SK_DIR") ? getenv("SK_DIR") : "build-host/fuzz-out";
	const long steps = atol(argv[2]);
	srand((unsigned)atoi(argv[3]));
	const int period = argc > 4 ? atoi(argv[4]) : 2;
	unsigned keys = 0;
	long same = 0, active_since = -1, airstill = 0;
	float ly = -1;
	unsigned long last = 0;
	for (long i = 0; i < 1100 + steps; i++) {
		if (i < 1100) keys = (i >= 800 && i < 806) ? K_B1 : 0;
		else if ((i - 1100) % period == 0) {
			keys = 0;
			if (rand() % 2) keys |= K_RIGHT;
			if (rand() % 5 == 0) keys |= K_LEFT;
			if (rand() % 3 == 0) keys |= K_B4;
			if (rand() % 3 == 0) keys |= K_B3;
			if (rand() % 4 == 0) keys |= K_B2;
			if (rand() % 8 == 0) keys |= K_UP;
			if (rand() % 8 == 0) keys |= K_DOWN;
		}
		if (getenv("NOCANCEL") && (keys & K_B3) && (keys & K_B4)) keys &= ~K_B4;
		zg_game_step(&g, keys, NULL);
		{ static int was; if (g.weapon_change != was) { printf("WEAPON CHANGE %s at step %ld (g11=%d, total %ld)\n", g.weapon_change ? "begins" : "ends", i, g.global[11], g.weapon_changes); was = g.weapon_change; } }
		if (i > 1200 && g.scene.id != 3) { printf("scene changed to %d at step %ld\n", g.scene.id, i); return 0; }
		if (zg_geti(&g, hero, R_STATE) != ZG_ACTIVE) { same = 0; continue; }
		{
			const float y = zg_getf(&g, hero, R_YNPOS);
			airstill = zg_geti(&g, hero, R_B + 41 * 4) == 1 && y == ly ? airstill + 1 : 0;
			ly = y;
			if (airstill == 200) {
				printf("HOVER at step %ld (%ld after the title): pos %.1f,%.1f anim %d b41=1 b31=%d b10=%d b47=%d b37=%d b42=%d yadd=%g f0=%g keys=%x g2=%d g15=%d i0=%d\n", i, i - 1100,
				       zg_getf(&g, hero, R_XNPOS), y, zg_geti(&g, hero, R_NOWANM), zg_geti(&g, hero, R_B + 31 * 4), zg_geti(&g, hero, R_B + 10 * 4),
				       zg_geti(&g, hero, R_B + 47 * 4), zg_geti(&g, hero, R_B + 37 * 4), zg_geti(&g, hero, R_B + 42 * 4), zg_getf(&g, hero, R_YADD),
				       zg_getf(&g, hero, R_F), keys, g.global[2], g.global[15], zg_geti(&g, hero, R_I));
				return 1;
			}
		}
		if (zg_geti(&g, hero, R_NOWANM) < 0 || zg_geti(&g, hero, R_NOWANM) > 300) { printf("BAD ANIM %d at step %ld keys %x\n", zg_geti(&g, hero, R_NOWANM), i, keys); return 1; }
		unsigned long h = (unsigned long)(zg_getf(&g, hero, R_XNPOS) * 16) * 31 + (unsigned long)(zg_getf(&g, hero, R_YNPOS) * 16) * 17
		                  + (unsigned long)zg_geti(&g, hero, R_NOWANM) * 7 + (unsigned long)zg_geti(&g, hero, R_NOWFRM);
		same = h == last ? same + 1 : 0;
		last = h;
		if (same == 150 && zg_geti(&g, hero, R_NOWANM) >= 6) {
			printf("FROZEN at step %ld (%ld after the title): pos %.1f,%.1f anim %d frame %d b41=%d b31=%d b10=%d b47=%d yadd=%g keys=%x g2=%d g15=%d\n", i, i - 1100,
			       zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS), zg_geti(&g, hero, R_NOWANM), zg_geti(&g, hero, R_NOWFRM),
			       zg_geti(&g, hero, R_B + 41 * 4), zg_geti(&g, hero, R_B + 31 * 4), zg_geti(&g, hero, R_B + 10 * 4), zg_geti(&g, hero, R_B + 47 * 4),
			       zg_getf(&g, hero, R_YADD), keys, g.global[2], g.global[15]);
			return 1;
		}
	}
	printf("no freeze\n");
	return 0;
}
