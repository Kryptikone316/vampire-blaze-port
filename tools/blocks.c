/* blocks <zip> <stage> <obj>...: for g31 = 1..12 forced, which of the objects are active after 400 steps */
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
	const int n = atoi(argv[2]);
	for (int blk = 1; blk <= 12; blk++) {
		g.global[9] = 5; g.global[3] = 3; g.global[8] = 16; g.global[27] = 0; g.global[49] = 0; g.global[26] = n; g.global[31] = blk;
		zg_change_scene(&g, n + 2);
		for (int i = 0; i < 400; i++) { g.global[31] = blk; zg_game_step(&g, 0, NULL); }
		printf("block %2d: hero %.0f,%.0f", blk, zg_getf(&g, 720, R_XNPOS), zg_getf(&g, 720, R_YNPOS));
		for (int a = 3; a < argc; a++) printf("  obj %s st %d b20=%d", argv[a], zg_geti(&g, atoi(argv[a]), R_STATE), zg_geti(&g, atoi(argv[a]), R_B + 80));
		printf("\n");
	}
	return 0;
}
