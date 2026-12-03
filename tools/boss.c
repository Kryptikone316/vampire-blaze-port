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
	{ const int n = atoi(argv[2]); g.global[9] = 5; g.global[3] = 3; g.global[8] = 16; g.global[27] = 0; g.global[31] = getenv("BLOCK") ? atoi(getenv("BLOCK")) : 1; g.global[49] = 0; if (getenv("WEAPON")) g.global[11] = atoi(getenv("WEAPON")); g.global[26] = n; zg_change_scene(&g, n + 2); }
	int minlife = 99, hits = 0, last = 99;
	for (long i = 0; i < 4000; i++) {
		if (i == 700 && getenv("FORCE")) { const char *p = getenv("FORCE"); int id; while (*p) { id = atoi(p); zg_seti(&g, id, R_STATE, ZG_ACTIVE); while (*p && *p != ',') p++; if (*p) p++; } }
		if (i == 700) { zg_setf(&g, hero, R_XNPOS, (float)atof(argv[4])); zg_setf(&g, hero, R_YNPOS, (float)atof(argv[5])); zg_setf(&g, hero, R_XPOS, (float)atof(argv[4])); zg_setf(&g, hero, R_YPOS, (float)atof(argv[5])); }
		if (getenv("BLOCK")) g.global[31] = atoi(getenv("BLOCK"));
		if (i < 700 && i % 25 == 0 && 0) printf("pre %ld: boss1081 state %d b20=%d | 1082 st %d | 1084 st %d | g31=%d g45=%d\n", i, zg_geti(&g, 1081, R_STATE), zg_geti(&g, 1081, R_B + 80), zg_geti(&g, 1082, R_STATE), zg_geti(&g, 1084, R_STATE), g.global[31], g.global[45]);
		if (getenv("LOWLIFE") && i >= 850 && i < 3500) zg_seti(&g, boss, R_B + 80, atoi(getenv("LOWLIFE")));
		{ static int ls; if (g.scene.id != ls) { if (ls) printf("SCENE %d -> %d at step %ld\n", ls, g.scene.id, i); ls = g.scene.id; } }
		unsigned keys = 0;
		if (getenv("CHASE") && i > 850) {          /* stand next to the boss while it shows itself, and swing */
			const float bx = zg_getf(&g, boss, R_XNPOS);
			if (bx > 0 && bx < 440 && zg_geti(&g, boss, R_NOWANM) != 0) {
				const float hx = bx + atof(getenv("CHASE")); zg_setf(&g, hero, R_XNPOS, hx); zg_setf(&g, hero, R_XPOS, hx);
				keys = (i % 10 < 3) ? K_B3 : 0; keys |= (hx < bx) ? K_RIGHT : K_LEFT;
				if (getenv("JUMPY") && i % 60 < 20) keys |= K_B4;
				if (getenv("UPATK")) keys |= K_UP;
			}
		}
		else if (i > 800) { keys = (i % 40 < 3) ? K_B3 : 0; if (i % 120 < 3) keys |= K_B4; keys |= (i % 200 < 100) ? K_RIGHT : K_LEFT; }
		zg_game_step(&g, keys, NULL);
		if (i > 800) { const int l = zg_geti(&g, boss, R_B + 20 * 4); if (l > 0 && l < last && last != 99 && l >= last - 12) hits++; if (l > 0) last = l; if (l > 0 && l < minlife) minlife = l; }
		if (getenv("G21") && i % 100 == 0 && i >= 700 && i < 1300) printf("%ld: g14=%d g20=%d g21=%d g25=%d g13=%d | camera? obj13 pos %.0f,%.0f\n", i, g.global[14], g.global[20], g.global[21], g.global[25], g.global[13], zg_getf(&g, 13, R_XNPOS), zg_getf(&g, 13, R_YNPOS));
		if (getenv("TRACE8") && i >= 920 && i < 1060 && i % 3 == 0) printf("%ld: hero %.0f anim %d | 723 st %d pos %.0f,%.0f box %d,%d,%d,%d | boss pos %.0f,%.0f anim %d box %d,%d,%d,%d b0=%d\n", i, zg_getf(&g, hero, R_XNPOS), zg_geti(&g, hero, R_NOWANM), zg_geti(&g, 723, R_STATE), zg_getf(&g, 723, R_XNPOS), zg_getf(&g, 723, R_YNPOS), zg_geti(&g, 723, 0x134), zg_geti(&g, 723, 0x138), zg_geti(&g, 723, 0x13c), zg_geti(&g, 723, 0x140), zg_getf(&g, boss, R_XNPOS), zg_getf(&g, boss, R_YNPOS), zg_geti(&g, boss, R_NOWANM), zg_geti(&g, boss, 0x134), zg_geti(&g, boss, 0x138), zg_geti(&g, boss, 0x13c), zg_geti(&g, boss, 0x140), zg_geti(&g, boss, R_B));
		if (getenv("TRACEEND") && i >= 900 && i % 100 == 0 && i < 4000) printf("%ld: 1171 st %d b0=%d | 1199 st %d | 1191 st %d | 1193 st %d | 1463 st %d | clear obj? scene %d g45=%d g2=%d\n", i, zg_geti(&g, 1171, R_STATE), zg_geti(&g, 1171, R_B), zg_geti(&g, 1199, R_STATE), zg_geti(&g, 1191, R_STATE), zg_geti(&g, 1193, R_STATE), zg_geti(&g, 1463, R_STATE), g.scene.id, g.global[45], g.global[2]);
		if (getenv("TRACE7") && i >= 850 && i % 20 == 0 && i < 2400) printf("%ld: boss x %.0f anim %d st %d b0=%d b1=%d b2=%d b4=%d life=%d | hero %.0f,%.0f anim %d\n", i, zg_getf(&g, boss, R_XNPOS), zg_geti(&g, boss, R_NOWANM), zg_geti(&g, boss, R_STATE), zg_geti(&g, boss, R_B), zg_geti(&g, boss, R_B + 4), zg_geti(&g, boss, R_B + 8), zg_geti(&g, boss, R_B + 16), zg_geti(&g, boss, R_B + 80), zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS), zg_geti(&g, hero, R_NOWANM));
		if (i >= 700 && i % 100 == 0 && !getenv("QUIET"))
			printf("%ld: hero %.0f,%.0f st %d anim %d | boss st %d pos %.0f,%.0f life b20=%d | b0=%d b3=%d b4=%d b5=%d b7=%d b9=%d g45=%d\n", i, zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS),
			       zg_geti(&g, hero, R_STATE), zg_geti(&g, hero, R_NOWANM), zg_geti(&g, boss, R_STATE), zg_getf(&g, boss, R_XNPOS), zg_getf(&g, boss, R_YNPOS),
			       zg_geti(&g, boss, R_B + 80), zg_geti(&g, boss, R_B), zg_geti(&g, boss, R_B + 12), zg_geti(&g, boss, R_B + 16), zg_geti(&g, boss, R_B + 20), zg_geti(&g, boss, R_B + 28), zg_geti(&g, boss, R_B + 36), g.global[45]);
	}
	printf("RESULT min boss life %d, damage events %d\n", minlife, hits);
	return 0;
}
