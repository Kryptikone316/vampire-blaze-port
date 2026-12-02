/* hero <zip> <from step> <to step> : prints the hero's state each step (the title's Start is pressed for you). */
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
	const long from = atol(argv[2]), to = atol(argv[3]);
	for (long i = 0; i < to; i++) {
		zg_game_step(&g, (i >= 800 && i < 806) ? K_B1 : 0, NULL);
		if (i >= from)
			printf("%ld: state %d pos %.1f,%.1f yadd %g xadd %g b41 %d i0 %d i1 %d b9 %d b37 %d anim %d cnt %d\n", i, zg_geti(&g, hero, R_STATE),
			       zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS), zg_getf(&g, hero, R_YADD), zg_getf(&g, hero, R_XADD),
			       zg_geti(&g, hero, R_B + 41 * 4), zg_geti(&g, hero, R_I), zg_geti(&g, hero, R_I + 4), zg_geti(&g, hero, R_B + 9 * 4),
			       zg_geti(&g, hero, R_B + 37 * 4), zg_geti(&g, hero, R_NOWANM), zg_geti(&g, hero, R_SCRCNT));
	}
	return 0;
}
