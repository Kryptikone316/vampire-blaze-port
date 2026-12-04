/* optshot <zip> <outdir>: draws the Options menu, its help pages and the weapon banner over a stage picture */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "options.h"
#include "lang.h"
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
	lang_dir("lang"); lang_set(argc > 3 ? atoi(argv[3]) : 0);
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = argv[2];
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	options_start_stage(&g, 1);
	for (int i = 0; i < 900; i++) zg_game_step(&g, 0, &scr);
	Surface keep = scr; static uint16_t copy[SCREEN_W * SCREEN_H]; for (int i = 0; i < SCREEN_W * SCREEN_H; i++) copy[i] = px[i]; (void)keep;
	Options o = { 0 }; o.music = 70; o.sfx = 100; o.stage = 3; o.open = 1;
	options_draw(&o, &scr); shot(&scr, argv[2], "menu");
	for (int p = 1; p <= HELP_PAGES; p++) { for (int i = 0; i < SCREEN_W * SCREEN_H; i++) px[i] = copy[i]; o.help = p; options_draw(&o, &scr); char n[16]; snprintf(n, sizeof(n), "help%d", p); shot(&scr, argv[2], n); }
	for (int i = 0; i < SCREEN_W * SCREEN_H; i++) px[i] = copy[i];
	options_banner(&scr, "NEW WEAPON!  JUMP + ATTACK now", "keeps the weapon you have."); shot(&scr, argv[2], "banner");
	return 0;
}
