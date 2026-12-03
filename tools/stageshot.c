/* stageshot <zip> <stage> <outdir> <keys: r=right> <steps,...>: starts a stage (like Options) and saves pictures */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
static void shot(const Surface *s, const char *dir, long n)
{
	char p[256]; snprintf(p, sizeof(p), "%s/s%05ld.ppm", dir, n);
	FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
	for (long i = 0; i < (long)s->w * s->h; i++) { unsigned v = s->px[i]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); }
	fclose(f);
}
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	options_start_stage(&g, atoi(argv[2]));
	long want[64]; int nw = 0; for (char *t = strtok(argv[5], ","); t && nw < 64; t = strtok(NULL, ",")) want[nw++] = atol(t);
	for (long i = 1; i <= want[nw - 1]; i++) {
		int show = 0; for (int k = 0; k < nw; k++) if (want[k] == i) show = 1;
		unsigned keys = 0; for (const char *c = argv[4]; *c; c++) { if (*c == 'r') keys |= K_RIGHT; if (*c == 'b' && i % 50 < 3) keys |= K_B3; if (*c == 'j' && i % 70 < 3) keys |= K_B4; }
		if (i < 600) keys = 0;
		zg_game_step(&g, keys, &scr);
		if (show) shot(&scr, argv[3], i);
	}
	return 0;
}
