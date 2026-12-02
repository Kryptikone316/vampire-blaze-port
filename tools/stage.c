/* stage <zip> <n> : starts stage n the way Options does, and walks right; prints the hero */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	const int hero = 720;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	options_start_stage(&g, atoi(argv[2]));
	for (long i = 0; i < 2200; i++) {
		zg_game_step(&g, i > 700 ? K_RIGHT : 0, NULL);
		if (i % 200 == 0) printf("%ld: scene %d hero state %d pos %.1f,%.1f anim %d  g26=%d g3=%d g8=%d\n", i, g.scene.id, zg_geti(&g, hero, R_STATE), zg_getf(&g, hero, R_XNPOS), zg_getf(&g, hero, R_YNPOS), zg_geti(&g, hero, R_NOWANM), g.global[26], g.global[3], g.global[8]);
	}
	return 0;
}
