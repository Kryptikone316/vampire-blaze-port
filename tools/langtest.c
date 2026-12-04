/* exittest <zip> <outdir> : title menu with the EXIT GAME line: walks down to it, back up, wraps, and decides there */
#include <stdio.h>
#include <stdlib.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "exitmenu.h"
#include "lang.h"
#include "languages.h"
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
	static ExitMenu m;
	lang_dir("lang"); if (argc > 3) lang_set(atoi(argv[3])); else lang_set(0);
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.language = lang_get();
	g.save_dir = argv[2];
	exitmenu_load(&m, &g);
	/* script: key presses at steps */
	struct { long at; unsigned key; const char *shot; } ev[] = {
		{ 700, 0, "a_menu" }, { 710, K_DOWN, 0 }, { 730, K_DOWN, 0 }, { 750, 0, "b_config_sel" }, { 760, K_B1, 0 }, { 800, 0, "c_cfg0" },
		{ 810, K_DOWN, 0 }, { 830, K_DOWN, 0 }, { 850, 0, "d_cfg_diff" }, { 860, K_DOWN, 0 }, { 880, 0, "e_cfg_lang" }, { 890, K_RIGHT, 0 }, { 910, 0, "f_cfg_lang_next" },
		{ 920, K_LEFT, 0 }, { 940, K_LEFT, 0 }, { 960, 0, "g_cfg_lang_prev" }, { 970, K_DOWN, 0 }, { 990, 0, "h_cfg_wrap" } };
	unsigned held = 0; long until = 0;
	for (long i = 0; i < 1000 && !g.quit; i++) {
		unsigned keys = 0;
		for (unsigned e = 0; e < sizeof(ev) / sizeof(ev[0]); e++) {
			if (ev[e].key && i >= ev[e].at && i < ev[e].at + 3) keys = ev[e].key;
		}
		(void)held; (void)until;
		unsigned fg = keys;
		if (exitmenu_step(&m, &g, &fg)) { printf("EXIT chosen at step %ld\n", i); g.quit = 1; }
		if (m.language_step) { int n = (lang_get() + ZG_LANGUAGES + m.language_step) % ZG_LANGUAGES; lang_set(n); g.language = n; zg_scene_reload_images(&g.scene); exitmenu_load(&m, &g); printf("language -> %d (%s) global71=%d\n", n, lang_native_name(n), g.global[71]); }
		zg_game_step(&g, fg, &scr);
		if (g.loads && 0) exitmenu_load(&m, &g);
		exitmenu_draw(&m, &g, &scr);
		for (unsigned e = 0; e < sizeof(ev) / sizeof(ev[0]); e++) if (ev[e].shot && i == ev[e].at) shot(&scr, argv[2], ev[e].shot);
		if (i % 50 == 0 && i >= 700) printf("%ld: cursor b0=%d sel=%d scene=%d\n", i, zg_geti(&g, 76, R_B), m.sel, g.scene.id);
	}
	printf("quit=%d scene=%d\n", g.quit, g.scene.id);
	return 0;
}
