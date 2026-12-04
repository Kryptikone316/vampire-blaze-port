/* clearprof <data> <stage> [normal]: puts the stage-clear script (script 204, the one that waits for a button after the boss)
 * on its waiting prompt, then times what is drawn for 200 steps: per drawing method and the slowest objects.
 * With "normal" the same is done for ordinary play (no jump), for comparison. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (argc < 3 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	const int stage = atoi(argv[2]);
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	g.global[26] = stage; g.global[31] = 1; g.global[8] = 16; g.global[3] = 3; g.global[9] = 5; g.global[27] = 0;
	zg_change_scene(&g, stage + 2);
	for (int i = 0; i < 900; i++) zg_game_step(&g, 0, NULL);
	int obj = -1;
	for (int e = g.scene.charstart; e < g.scene.total; e++) if (zg_geti(&g, e, R_SCRIPTID) == 204 && zg_geti(&g, e, R_KIND) == ZG_KIND_CHAR) { obj = e; break; }
	printf("stage %d: clear-script object %d (state %d)\n", stage, obj, obj >= 0 ? zg_geti(&g, obj, R_STATE) : -1);
	if (argc < 4 && obj >= 0) {
		zg_seti(&g, obj, R_STATE, ZG_ACTIVE);
		zg_seti(&g, obj, R_B, 829);
		for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
		printf("after 300 steps: b0=%d g2=%d g31=%d scene %d\n", zg_geti(&g, obj, R_B), g.global[2], g.global[31], g.scene.id);
	}
	g.prof = 1;
	g.fast_forward = getenv("FF") != NULL;
	printf("running: %d (clear object %d)\n", zg_clear_running(&g), g.clear_obj);
	PHL_Init();
	const int64_t t0 = PHL_Now();
	for (int i = 0; i < 200; i++) zg_game_step(&g, 0, &scr);
	const double ms = (PHL_Now() - t0) / 1e6;
	printf("200 steps (100 drawn... all drawn here): %.2f ms each, fade %d\n", ms / 200, g.fade);
	for (int k = 0; k < 8; k++) { int best = 0; for (int o = 1; o < 4096; o++) if (g.prof_obj[o] > g.prof_obj[best]) best = o; if (!g.prof_obj[best]) break; printf("  object %d: %.1f ms (script %d)\n", best, g.prof_obj[best] / 1e6, zg_geti(&g, best, R_SCRIPTID)); g.prof_obj[best] = 0; }
	for (int f = 0; f < 64; f++) if (g.prof_n[f]) printf("  draw method %2d: %6ld draws, %7.1f us each, %7.1f ms in all\n", f, g.prof_n[f], g.prof_ns[f] / 1e3 / g.prof_n[f], g.prof_ns[f] / 1e6);
	return 0;
}
