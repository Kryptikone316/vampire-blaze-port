/* boss <zip> <stage> <boss obj> <hero x> <hero y> [weapon]: puts the hero in front of the boss and hits it */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	const int hero = 720, boss = atoi(argv[3]);
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	{ const int n = atoi(argv[2]); g.global[9] = 5; g.global[3] = 3; g.global[8] = 16; g.global[27] = 0; g.global[31] = getenv("BLOCK") ? atoi(getenv("BLOCK")) : 1; g.global[49] = 0; g.global[26] = n; zg_change_scene(&g, n + 2); }
	if (argc > 6) g.global[11] = atoi(argv[6]);
	for (long i = 0; i < 4000; i++) {
		if (i == 700) { zg_setf(&g, hero, R_XNPOS, (float)atof(argv[4])); zg_setf(&g, hero, R_YNPOS, (float)atof(argv[5])); zg_setf(&g, hero, R_XPOS, (float)atof(argv[4])); zg_setf(&g, hero, R_YPOS, (float)atof(argv[5])); }
		if (getenv("BLOCK")) g.global[31] = atoi(getenv("BLOCK"));
		if (i < 700 && i % 25 == 0 && 0) printf("pre %ld: boss1081 state %d b20=%d | 1082 st %d | 1084 st %d | g31=%d g45=%d\n", i, zg_geti(&g, 1081, R_STATE), zg_geti(&g, 1081, R_B + 80), zg_geti(&g, 1082, R_STATE), zg_geti(&g, 1084, R_STATE), g.global[31], g.global[45]);
		unsigned keys = 0;
		if (i > 800) { keys = (i % 40 < 3) ? K_B3 : 0; if (i % 120 < 3) keys |= K_B4; keys |= (i % 200 < 100) ? K_RIGHT : K_LEFT; }
		zg_game_step(&g, keys, NULL);
		if (i >= 700 && i % 100 == 0)
			printf("%ld: hero %.0f,%.0f state %d anim %d | boss state %d pos %.0f,%.0f b20=%d b9=%d b3=%d b23=%d g22=%d g45=%d\n", i, zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS),
			       zg_geti(&g, hero, R_STATE), zg_geti(&g, hero, R_NOWANM), zg_geti(&g, boss, R_STATE), zg_getf(&g, boss, R_XNPOS), zg_getf(&g, boss, R_YNPOS),
			       zg_geti(&g, boss, R_B + 20 * 4), zg_geti(&g, boss, R_B + 9 * 4), zg_geti(&g, boss, R_B + 3 * 4), zg_geti(&g, boss, R_B + 23 * 4), g.global[22], g.global[45]);
	}
	return 0;
}
