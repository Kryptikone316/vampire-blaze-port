/* weap2 <zip> <weapon> <when>: stage 1; the weapon (g11) is set before the stage (when=0) or at step 900 (when=1); then attacks; prints the hero's animations */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	const int w = atoi(argv[2]), when = atoi(argv[3]);
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	g.global[9] = 5; g.global[3] = 3; g.global[8] = 16; g.global[27] = 0; g.global[31] = 1; g.global[49] = 0; g.global[26] = 1;
	if (!when) g.global[11] = w;
	zg_change_scene(&g, 3);
	int last = -1;
	printf("anims:");
	for (long i = 0; i < 1500; i++) {
		if (when && i == 900) g.global[11] = w;
		unsigned keys = 0;
		if (i >= 1000 && i % 90 < 4) keys = K_B3;
		zg_game_step(&g, keys, NULL);
		const int a = zg_geti(&g, 720, R_NOWANM);
		if (i >= 1000 && a != last) { printf(" %d", a); last = a; }
	}
	printf("\ng11=%d g42=%d b50=%d b56=%d b57=%d b59=%d\n", g.global[11], g.global[42], zg_geti(&g, 720, R_B + 200), zg_geti(&g, 720, R_B + 224), zg_geti(&g, 720, R_B + 228), zg_geti(&g, 720, R_B + 236));
	return 0;
}
