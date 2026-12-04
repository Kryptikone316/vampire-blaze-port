/* seqshot <game folder> <outdir> <language index> <scene> <events> : plays a scene with a key script and takes pictures.
 * events: comma list of  <step>:<keys>  (keys: U D L R, A=B1 B=B2 S=B3 C=B4, held for 3 steps)  and  <step>@<name> (a picture). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "exitmenu.h"
#include "lang.h"
static void shot(const Surface *s, const char *dir, const char *name)
{
	char p[300]; snprintf(p, sizeof(p), "%s/%s.ppm", dir, name);
	FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s->w, s->h);
	for (long i = 0; i < (long)s->w * s->h; i++) { unsigned v = s->px[i]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); }
	fclose(f);
}
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	static ExitMenu m;
	lang_dir("lang"); lang_set(atoi(argv[3]));
	if (data_open(argv[1]) || zg_game_start(&g, atoi(argv[4]))) return 2;
	g.save_dir = argv[2]; g.language = lang_get();
	exitmenu_load(&m, &g);
	struct { long at; unsigned keys; char name[40]; } ev[200]; int n = 0; long last = 0;
	char *list = strdup(argv[5]);
	for (char *t = strtok(list, ","); t && n < 200; t = strtok(NULL, ",")) {
		ev[n].at = atol(t); ev[n].keys = 0; ev[n].name[0] = 0;
		char *c = strchr(t, ':'), *a = strchr(t, '@');
		if (a) snprintf(ev[n].name, sizeof(ev[n].name), "%s", a + 1);
		if (c) for (c++; *c; c++) ev[n].keys |= *c == 'U' ? K_UP : *c == 'D' ? K_DOWN : *c == 'L' ? K_LEFT : *c == 'R' ? K_RIGHT : *c == 'A' ? K_B1 : *c == 'B' ? K_B2 : *c == 'S' ? K_B3 : *c == 'C' ? K_B4 : 0;
		if (ev[n].at > last) last = ev[n].at;
		n++;
	}
	for (long i = 0; i <= last && !g.quit; i++) {
		unsigned keys = 0;
		for (int e = 0; e < n; e++) if (ev[e].keys && i >= ev[e].at && i < ev[e].at + 3) keys |= ev[e].keys;
		if (exitmenu_step(&m, &g, &keys)) break;
		if (m.language_step) { int l = (lang_get() + ZG_LANGUAGES + m.language_step) % ZG_LANGUAGES; lang_set(l); g.language = l; zg_scene_reload_images(&g.scene); exitmenu_load(&m, &g); }
		const long loads = g.loads;
		zg_game_step(&g, keys, &scr);
		if (g.loads != loads) exitmenu_load(&m, &g);
		exitmenu_draw(&m, &g, &scr);
		for (int e = 0; e < n; e++) if (ev[e].name[0] && ev[e].at == i) shot(&scr, argv[2], ev[e].name);
	}
	printf("scene %d step %ld\n", g.scene.id, g.steps);
	return 0;
}
