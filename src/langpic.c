#include "langpic.h"

#include <stdlib.h>
#include <string.h>

#include "data.h"
#include "engine.h"
#include "lang.h"
#include "languages.h"

enum { BIG = 30, SCR_H = 44, SCR_MAXW = 640, TOP_PAD = 6 };

/* cap height of the big font, found once by drawing an H: rows [cap_top, cap_bottom] of the scratch picture */
static int cap_top, cap_bottom;

static void measure_caps(void)
{
	if (cap_bottom) return;
	static uint16_t px[64 * SCR_H];
	Surface s = { 64, SCR_H, px };
	memset(px, 0, sizeof(px));
	zg_text(&s, 4, TOP_PAD, BIG, 0xFFFF, "H");
	cap_top = SCR_H; cap_bottom = 0;
	for (int y = 0; y < SCR_H; y++)
		for (int x = 0; x < 64; x++)
			if (((px[y * 64 + x] >> 5) & 63) > 31) { if (y < cap_top) cap_top = y; if (y > cap_bottom) cap_bottom = y; }
	if (cap_bottom <= cap_top) { cap_top = TOP_PAD + 7; cap_bottom = TOP_PAD + 28; }
}

int langpic_mask(uint8_t *mask, int mw, int mh, int x, const char *text, int em, int max_w)
{
	measure_caps();
	static uint16_t scr[SCR_MAXW * SCR_H];
	int w = zg_text_width(BIG, text) + 8;
	if (w > SCR_MAXW) w = SCR_MAXW;
	Surface s = { w, SCR_H, scr };
	memset(scr, 0, (size_t)w * SCR_H * 2);
	zg_text(&s, 2, TOP_PAD, BIG, 0xFFFF, text);
	/* the words are scaled so that capitals are `em` pixels tall; narrower still if the word would not fit */
	const int caps = cap_bottom - cap_top + 1;
	int tw = (w - 8) * em / caps;                  /* the letters' own width at that scale */
	int h_scale = em;                              /* output pixels per `caps` source rows */
	if (tw > max_w && tw > 0) { h_scale = em * max_w / tw; if (h_scale < 8) h_scale = 8; tw = (w - 8) * h_scale / caps; }
	const int cx = (cap_top + cap_bottom + 1) / 2;
	/* the horizontal scale is the same as the vertical one unless that is still too wide: then squeezed */
	int xs_num = h_scale, xs_den = caps;
	if (tw > max_w && tw > 0) { xs_num = max_w; xs_den = w - 8; tw = max_w; }
	for (int oy = 0; oy < mh; oy++) {
		const int sy0 = cx + (oy - mh / 2) * caps / h_scale;
		const int sy1 = cx + (oy + 1 - mh / 2) * caps / h_scale;
		for (int ox = 0; ox < tw + 2; ox++) {
			const int mx = x + ox;
			if (mx < 0 || mx >= mw) continue;
			const int sx0 = 2 + ox * xs_den / xs_num - 0, sx1 = 2 + (ox + 1) * xs_den / xs_num;
			int sum = 0, n = 0;
			for (int yy = sy0; yy < (sy1 > sy0 ? sy1 : sy0 + 1); yy++)
				for (int xx = sx0; xx < (sx1 > sx0 ? sx1 : sx0 + 1); xx++) {
					n++;
					if (yy >= 0 && yy < SCR_H && xx >= 0 && xx < w) sum += (scr[yy * w + xx] >> 5) & 63;
				}
			if (n && sum * 100 > n * 63 * 38) mask[oy * mw + mx] = 1;
		}
	}
	return tw;
}

void langpic_outline(uint16_t *cell, const uint8_t *mask, int w, int h, uint16_t fill, uint16_t edge, int r2)
{
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++) {
			if (mask[y * w + x]) { cell[y * w + x] = fill; continue; }
			int near = 0;
			for (int dy = -2; dy <= 2 && !near; dy++)
				for (int dx = -2; dx <= 2; dx++) {
					const int yy = y + dy, xx = x + dx;
					if (r2 > 0 && dy * dy + dx * dx <= r2 && yy >= 0 && yy < h && xx >= 0 && xx < w && mask[yy * w + xx]) { near = 1; break; }
				}
			if (near) cell[y * w + x] = edge;
		}
}

void langpic_line(uint16_t *cell, int cw, int ch, int x, const char *text, int em, int max_w, int lit)
{
	static uint8_t mask[256 * 64];
	if (cw > 256 || ch > 64) return;
	memset(mask, 0, (size_t)cw * ch);
	langpic_mask(mask, cw, ch, x, text, em, max_w);
	langpic_outline(cell, mask, cw, ch, lit ? gfx_rgb(255, 128, 0) : 0xC618, lit ? gfx_rgb(128, 0, 0) : gfx_rgb(64, 64, 64), 5);
}

/* ---------------------------------------------------------------- the pictures */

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

static void clear_rect(Surface *s, int x, int y, int w, int h)
{
	for (int j = 0; j < h; j++) memset(s->px + (size_t)(y + j) * s->w + x, 0, (size_t)w * 2);
}

/* one line of a cell strip: 'line' words, `frame` lit */
static void put_line_cell(Surface *s, int x, int y, int cw, int ch, int tx, const char *text, int em, int max_w, int lit)
{
	static uint16_t cell[256 * 64];
	memset(cell, 0, (size_t)cw * ch * 2);
	langpic_line(cell, cw, ch, tx, text, em, max_w, lit);
	for (int j = 0; j < ch; j++)
		for (int i = 0; i < cw; i++)
			if (cell[j * cw + i]) s->px[(size_t)(y + j) * s->w + x + i] = cell[j * cw + i];
}

/* the title menu: four frames (192 wide) of four lines (30 apart from y 240), the line of the frame lit */
static void patch_title(Surface *s)
{
	const char *const words[4] = { L("pic.start", "GAME START"), L("pic.continue", "CONTINUE"), L("pic.config", "CONFIG"), L("pic.tutorial", "TUTORIAL") };
	for (int f = 0; f < 4; f++)
		for (int r = 0; r < 4; r++) {
			clear_rect(s, 192 * f, 240 + 30 * r, 192, 30);
			put_line_cell(s, 192 * f, 240 + 30 * r, 192, 30, 36, words[r], 17, 150, r == f);
		}
	if (s->h != 2420) return;
	/* the config menu: KEYCONFIG and GALLERY in three frames (120 wide: one lit, the other, none), and the
	 * difficulty in four (96 wide, its arrows left alone: grey normal, grey easy, lit normal, lit easy) */
	const char *const cfg[2] = { L("pic.keyconfig", "KEYCONFIG"), L("pic.gallery", "GALLERY") };
	for (int f = 0; f < 3; f++) {
		clear_rect(s, 120 * f, 2272, 120, 64);
		for (int r = 0; r < 2; r++) put_line_cell(s, 120 * f, 2272 + 29 * r, 120, 30, 2, cfg[r], 15, 112, r == f);
	}
	const char *const level[2] = { L("pic.normal", "NORMAL"), L("pic.easy", "EASY") };
	for (int f = 0; f < 4; f++) {
		clear_rect(s, 96 * f + 18, 2336, 60, 32);
		static uint16_t cell[60 * 32];
		static uint8_t mask[60 * 32];
		memset(cell, 0, sizeof(cell)); memset(mask, 0, sizeof(mask));
		const int w = langpic_mask(mask, 60, 32, 0, level[f & 1], 15, 56);
		memset(mask, 0, sizeof(mask));
		langpic_mask(mask, 60, 32, (60 - w) / 2, level[f & 1], 15, 56);
		langpic_outline(cell, mask, 60, 32, f < 2 ? 0xC618 : gfx_rgb(255, 128, 0), f < 2 ? gfx_rgb(64, 64, 64) : gfx_rgb(128, 0, 0), 5);
		for (int j = 0; j < 32; j++)
			for (int i = 0; i < 60; i++)
				if (cell[j * 60 + i]) s->px[(size_t)(2336 + j) * s->w + 96 * f + 18 + i] = cell[j * 60 + i];
	}
}

/* a plain grey word on the pause panel's dark ground, centred on cx */
static void panel_word(Surface *s, int ox, int oy, int cx, int cy, const char *text, int em, int max_w, int arrow)
{
	static uint8_t mask[256 * 40];
	memset(mask, 0, sizeof(mask));
	int w = langpic_mask(mask, 256, 40, 0, text, em, max_w);
	int shift = cx - w / 2;
	static uint8_t moved[256 * 40];
	memset(moved, 0, sizeof(moved));
	for (int y = 0; y < 40; y++)
		for (int x = 0; x < 256; x++)
			if (mask[y * 256 + x] && x + shift >= 0 && x + shift < 256) moved[y * 256 + x + shift] = 1;
	for (int y = 0; y < 40; y++)
		for (int x = 0; x < 256; x++)
			if (moved[y * 256 + x]) s->px[(size_t)(oy + cy - 20 + y) * s->w + ox + x] = gfx_rgb(128, 128, 128);
	if (arrow) {                                    /* the cursor: a small triangle before the word */
		const int ax = cx - w / 2 - 15;
		for (int j = -6; j <= 6; j++)
			for (int i = 0; i < 11 - (j < 0 ? -j : j) * 11 / 7; i++)
				if (ax + i >= 0) s->px[(size_t)(oy + cy + j) * s->w + ox + ax + i] = gfx_rgb(128, 128, 128);
	}
}

/* the pause panel: four copies on 256 x 128, "PAUSE", the question, YES and NO, one of the two with the cursor */
static void patch_pause(Surface *s)
{
	static const int at[4][2] = { { 256, 529 }, { 512, 529 }, { 768, 529 }, { 0, 657 } };
	for (int k = 0; k < 4; k++) {
		const int ox = at[k][0], oy = at[k][1];
		for (int y = 0; y < 128; y++)
			for (int x = 0; x < 256; x++) s->px[(size_t)(oy + y) * s->w + ox + x] = gfx_rgb(16, 16, 16);
		panel_word(s, ox, oy, 120, 30, L("pic.pause", "PAUSE"), 20, 190, 0);
		panel_word(s, ox, oy, 120, 71, k < 2 ? L("pic.backtitle", "BACK TO TITLE?") : L("pic.really", "REALLY?"), 14, 210, 0);
		panel_word(s, ox, oy, 120, 92, L("pic.yes", "YES"), 14, 100, k % 2 == 0);
		panel_word(s, ox, oy, 120, 111, L("pic.no", "NO"), 14, 100, k % 2 == 1);
	}
}

void langpic_patch(const char *path, Surface *s)
{
	if (lang_get() == ZG_ENGLISH) return;
	langsheets_patch(path, s);
	if (ends_with(path, "TITLE.PNG") && s->w == 768 && (s->h == 2345 || s->h == 2420)) patch_title(s);
	if (ends_with(path, "OBJECT.PNG") && s->w == 1024 && s->h == 894) patch_pause(s);
}
