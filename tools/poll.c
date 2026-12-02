/* poll <zip> : in stage 1, says when a script other than the pause switch looks at button 1 */
#include <stdio.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	long last = -100;
	for (long i = 0; i < 2600; i++) {
		unsigned keys = (i >= 800 && i < 806) ? K_B1 : (i >= 1150 && i < 1900 ? K_RIGHT : 0);
		if (i >= 1300 && i % 60 < 3) keys |= K_B4;
		if (i >= 1300 && i % 90 < 3) keys |= K_B3;
		zg_game_step(&g, keys, NULL);
		if (g.b1_polled == g.steps - 1 && g.scene.id == 3 && i - last > 20) { printf("polled at step %ld (scene %d)\n", i, g.scene.id); last = i; }
	}
	printf("paused=%d\n", g.paused);
	return 0;
}
