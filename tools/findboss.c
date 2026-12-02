/* findboss <zip> : for each stage, the characters whose script copies b20 into g22 (the boss life bar) */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int n = 1; n <= 8; n++) {
		g.global[31] = 1; g.global[26] = n; zg_change_scene(&g, n + 2);
		printf("stage %d (scene %d):", n, g.scene.id);
		for (int e = g.scene.charstart; e < g.scene.total; e++) {
			if (zg_geti(&g, e, R_KIND) != 1) continue;
			const int sc = zg_geti(&g, e, R_SCRIPTID);
			if (sc <= 0 || sc >= g.scene.total) continue;
			const int32_t *w = g.obj[sc] + 1;
			for (int L = 0; L < 50; L++) if (w[L * 5] == 6 && w[L * 5 + 1] == 522 && w[L * 5 + 2] == 120) { printf(" obj %d (script %d, state %d, init %d,%d)", e, sc, zg_geti(&g, e, R_STATE), zg_geti(&g, e, R_INITX), zg_geti(&g, e, R_INITY)); break; }
		}
		printf("\n");
	}
	return 0;
}
