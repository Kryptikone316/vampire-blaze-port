/* Small repairs to the game's pictures, made once when they are loaded. Only what the original gets
 * wrong or what a language needs; nothing is added to the game's files. */
#include "engine.h"
#include "data.h"
#include "langpic.h"

#include <string.h>

static int ends_with(const char *s, const char *tail)
{
	const size_t n = strlen(s), t = strlen(tail);
	if (n < t) return 0;
	for (size_t i = 0; i < t; i++) {
		char a = s[n - t + i], b = tail[i];
		if (a >= 'a' && a <= 'z') a -= 32;
		if (b >= 'a' && b <= 'z') b -= 32;
		if (a != b) return 0;
	}
	return 1;
}

/* The button list of the key-config screen (and the line under it) says "GURD", the original's
 * spelling. The word is set in the picture, so "GUARD" is put together from the letters it has:
 * GU and RD from GURD itself, the A from PAUSE in the same row. Three copies: grey, orange (the
 * chosen one) and the yellow line.  gx, gy: the word's left top; px, py: PAUSE's; place: where the
 * new word starts. */
#define WORD_H 22
static void fix_guard(Surface *s, int gx, int gy, int px, int py, int place)
{
	enum { GU_W = 37, A_W = 17, RD_W = 35 };
	uint16_t word[WORD_H][GU_W + A_W + RD_W];
	if (gy + WORD_H > s->h || py + WORD_H > s->h || place < 0 || place + GU_W + A_W + RD_W > s->w) return;
	for (int y = 0; y < WORD_H; y++) {
		const uint16_t *g = s->px + (size_t)(gy + y) * s->w, *p = s->px + (size_t)(py + y) * s->w;
		memcpy(word[y], g + gx, GU_W * 2);
		memcpy(word[y] + GU_W, p + px + 15, A_W * 2);
		memcpy(word[y] + GU_W + A_W, g + gx + 38, RD_W * 2);
	}
	for (int y = 0; y < WORD_H; y++) {
		uint16_t *row = s->px + (size_t)(gy + y) * s->w;
		memset(row + gx - 3, 0, 79 * 2);                       /* the old word and its margin */
		memcpy(row + place, word[y], sizeof(word[y]));
	}
}

/* The pause menu's second question reads "REALY?". The second L is a copy of the first, and the
 * line is set back five pixels so that it stays centred. (x0, y0): the R's left, and the top row of
 * the letters, in the picture. */
static void fix_really(Surface *s, int x0, int y0)
{
	enum { ROWS = 18, FROM = 0, L_AT = 35, L_W = 10, REST_AT = 45, REST_W = 35, SHIFT = 5 };
	if (y0 < 2 || y0 + ROWS > s->h || x0 - 12 < 0 || x0 + REST_AT + REST_W + L_W > s->w) return;
	for (int j = y0 - 2; j < y0 - 2 + ROWS; j++) {
		uint16_t *row = s->px + (size_t)j * s->w;
		uint16_t old[L_AT + L_W + REST_W + 16];
		const int n = REST_AT + REST_W;
		memcpy(old, row + x0, n * 2);
		const uint16_t bg = row[x0 - 10];
		for (int i = x0 - 10; i < x0 + n + L_W; i++) row[i] = bg;
		memcpy(row + x0 - SHIFT, old, (L_AT + L_W) * 2);                   /* R E A L */
		memcpy(row + x0 - SHIFT + L_AT + L_W, old + L_AT, L_W * 2);       /* the second L */
		memcpy(row + x0 - SHIFT + L_AT + 2 * L_W, old + REST_AT, REST_W * 2);   /* Y ? */
	}
	(void)FROM;
}

/* The HUD's speed counter: its word "FPS-" is part of the status picture (STATUS.PNG, 624x516), at (264,204) 32x17;
 * the two digits are objects (events 737 and 738, drawn by script 164), skipped in engine.c. */
enum { FPS_X = 264, FPS_Y = 152 + 52, FPS_W = 32, FPS_H = 17 };
static int fps_hidden;
static uint16_t fps_saved[FPS_H][FPS_W];
static int fps_have_saved;

static void fps_label(Surface *s, int hide)
{
	if (s->w != 624 || s->h != 516) return;
	for (int y = 0; y < FPS_H; y++) {
		uint16_t *row = s->px + (size_t)(FPS_Y + y) * s->w + FPS_X;
		if (hide) {
			if (!fps_have_saved) memcpy(fps_saved[y], row, sizeof(fps_saved[y]));
			memset(row, 0, FPS_W * 2);              /* black is the transparent colour */
		} else if (fps_have_saved) {
			memcpy(row, fps_saved[y], sizeof(fps_saved[y]));
		}
	}
	if (hide) fps_have_saved = 1;
}

void zg_set_fps_shown(ZgGame *g, int shown)
{
	fps_hidden = !shown;
	if (!g) return;
	g->hide_fps = !shown;
	for (int i = 0; i < g->scene.nimages; i++) fps_label(&g->scene.image[i], !shown);
}

void zg_patch_image(const char *path, Surface *s)
{
	if (fps_hidden && ends_with(path, "STATUS.PNG")) fps_label(s, 1);
	if (ends_with(path, "STZ1.PNG") && data_edition() != DATA_FREEWARE) zg_tutorial_text(s);
	/* the Steam release has these spelled right already; only the 2007 archive needs them */
	if (data_edition() == DATA_FREEWARE) {
		if (ends_with(path, "OBJECT.PNG") && s->w == 1024 && s->h == 894) {
			fix_really(s, 81, 722);
			fix_really(s, 849, 594);
		}
		if (ends_with(path, "TITLE.PNG") && s->w == 768 && s->h == 2345) {
			fix_guard(s, 45, 1814, 41, 1872, 37);           /* grey */
			fix_guard(s, 237, 1814, 233, 1872, 229);        /* orange */
			fix_guard(s, 111, 2140, 9, 2140, 98);           /* yellow line: GUARD in its own cell */
		}
	}
	langpic_patch(path, s);         /* last: the words of another language replace those (repaired or not) */
}

/* The moment in which a weapon being taken can still be cancelled (jump + attack) lasts a second in the
 * original, which nobody sees coming. The port gives one more second: the count in the four panel
 * scripts goes from 60 to 120 steps, and a cancel carries on from 90 (not 30) so that what follows
 * takes as long as it did. The scripts are the copy in memory; the game's files are not touched. */
void zg_patch_scripts(ZgGame *g)
{
	static const int panel_scripts[] = { 254, 540, 551, 554 };
	for (unsigned k = 0; k < sizeof(panel_scripts) / sizeof(panel_scripts[0]); k++) {
		const int id = panel_scripts[k];
		if (id >= g->scene.total || zg_geti(g, id, R_STATE) != ZG_DATA) continue;
		int32_t *line = g->obj[id] + 1;
		for (int i = 0; i < ZG_SCRIPT_LINES; i++, line += 5) {
			if (line[0] == 16 && line[2] == 60) line[2] = 120;                                   /* cnt_goto b0 60 */
			else if (line[0] == 6 && line[1] == 100 && line[2] == 0 && line[3] == 3000) line[3] = 9000;   /* let b0 30 */
		}
	}
}
