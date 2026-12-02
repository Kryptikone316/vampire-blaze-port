/* poll2 <zip> : for each stage, how many steps (of 2500 with random moves) a script other than the pause switch looks at button 1 */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int n = 1; n <= 9; n++) {
		options_start_stage(&g, n);
		srand(n);
		unsigned keys = 0; long polled = 0, maxrun = 0, run = 0; long lastp = -1;
		for (long i = 0; i < 2500; i++) {
			if (i % 6 == 0) { keys = K_RIGHT; if (rand() % 3 == 0) keys |= K_B4; if (rand() % 3 == 0) keys |= K_B3; if (rand() % 6 == 0) keys = K_LEFT; }
			zg_game_step(&g, keys, NULL);
			const int p = g.b1_polled == g.steps - 1;
			if (i > 120) { polled += p; run = p ? run + 1 : 0; if (run > maxrun) maxrun = run; }
			(void)lastp;
		}
		printf("stage %d (scene %d): polled in %ld of 2380 steps, longest run %ld\n", n, g.scene.id, polled, maxrun);
	}
	return 0;
}
