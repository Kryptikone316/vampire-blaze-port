/* Small repairs to the game's pictures, made once when they are loaded. Only what the original gets
 * wrong or what a language needs; nothing is added to the game's files. */
#include "zg.h"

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

void zg_patch_image(const char *path, Surface *s)
{
	if (ends_with(path, "TITLE.PNG") && s->w == 768 && s->h == 2345) {
		fix_guard(s, 45, 1814, 41, 1872, 37);           /* grey */
		fix_guard(s, 237, 1814, 233, 1872, 229);        /* orange */
		fix_guard(s, 111, 2140, 9, 2140, 98);           /* yellow line: GUARD in its own cell */
	}
}
