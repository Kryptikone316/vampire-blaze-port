/* globals <data> <steps> <keys spec like headless> : plays from the title and prints g0..g99 that are not 0 at the end */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
static unsigned keys_at(const char *spec, long step)
{
	static const struct { const char *n; unsigned b; } names[] = { {"up",K_UP},{"right",K_RIGHT},{"down",K_DOWN},{"left",K_LEFT},{"b1",K_B1},{"b2",K_B2},{"b3",K_B3},{"b4",K_B4} };
	unsigned k = 0; char copy[4096]; snprintf(copy, sizeof(copy), "%s", spec);
	for (char *p = strtok(copy, ","); p; p = strtok(NULL, ",")) {
		long a, b; char l[128];
		if (sscanf(p, "%ld-%ld:%127s", &a, &b, l) != 3 || step < a || step > b) continue;
		for (unsigned i = 0; i < 8; i++) if (strstr(l, names[i].n)) k |= names[i].b;
	}
	return k;
}
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	long steps = atol(argv[2]);
	for (long i = 1; i <= steps; i++) zg_game_step(&g, keys_at(argv[3], i), NULL);
	printf("scene %d\n", g.scene.id);
	for (int k = 0; k < 100; k++) if (g.global[k]) printf("g%d=%d ", k, g.global[k]);
	printf("\n");
	return 0;
}
