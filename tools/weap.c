/* weap <zip> <out dir>: stage 1, sets g11 (the weapon) at step 1200 and takes pictures of the HUD before and after */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
static void shot(const Surface *s, const char *dir, const char *name)
{
	char p[256]; snprintf(p, sizeof(p), "%s/%s.ppm", dir, name);
	FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
	for (long i = 0; i < (long)s->w * s->h; i++) { unsigned v = s->px[i]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); }
	fclose(f);
}
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = argv[2];
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	options_start_stage(&g, 1);
	char name[32];
	for (long i = 0; i < 1500; i++) {
		if (i == 700) g.global[11] = atoi(argv[3]);
		zg_game_step(&g, 0, (i == 690 || i == 800 || i == 1000) ? &scr : NULL);
		if (i == 690 || i == 800 || i == 1000) { snprintf(name, sizeof(name), "w%ld", i); shot(&scr, argv[2], name); }
	}
	printf("g11=%d b57=%d\n", g.global[11], zg_geti(&g, 720, R_B + 57 * 4));
	return 0;
}
