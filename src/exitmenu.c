#include "exitmenu.h"
#include "lang.h"
#include "langpic.h"
#include "languages.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TITLE_SCENE = 1, MENU_OBJ = 76, MENU_X = 64, MENU_Y = 229, MENU_Y_ORIGINAL = 243, CELL_W = 192, CELL_H = 30, PITCH = 12 };
enum { CONFIG_OBJ = 67, LEVEL_OBJ = 68, LEVEL_GLOBAL = 71, FADE_OBJ = 118, LROW_W = 140, LROW_H = 32, SHEET_W = 768, SHEET_H = 2345, SHEET_H_STEAM = 2420, SHEET_MENU_Y = 240 };

/* the sheet holds the menu in four frames, 192 wide, each with one line lit; the line at row r of
 * frame f is at (192 f, 240 + 30 r) */
static const uint16_t *cell_at(const Surface *sheet, int frame, int row)
{
	return sheet->px + (size_t)(SHEET_MENU_Y + CELL_H * row) * sheet->w + CELL_W * frame;
}

/* The face is drawn as a fill with an outline two pixels thick round it (the outline is the fill grown
 * by a disc of radius 2, exactly). So a word is put together from the letters' fill alone, and its outline
 * made afresh: the letters then join as they would have if they had stood together. */
#define GREY_FILL 0xC618u       /* gfx_rgb(192,192,192) */

static void put_fill(const Surface *sheet, uint8_t mask[CELL_H][CELL_W], int to, int frame, int row, int start, int index)
{
	const uint16_t *src = cell_at(sheet, frame, row);
	for (int y = 0; y < CELL_H; y++)
		for (int x = 0; x < PITCH; x++)
			if (src[(size_t)y * sheet->w + start + PITCH * index + x] == GREY_FILL) mask[y][to + x] = 1;
}

/* the X: two diagonals, two pixels thick, with a short foot at each end, as tall as the E beside it */
static void put_x_fill(uint8_t mask[CELL_H][CELL_W], int to, int top, int bottom)
{
	for (int y = top; y <= bottom; y++) {
		const int d = (y - top) * 8 / (bottom - top);
		const int a = 1 + d, b = 9 - d;
		mask[y][to + a] = mask[y][to + a + 1] = 1;
		mask[y][to + b] = mask[y][to + b + 1] = 1;
	}
	for (int x = 0; x < 4; x++) mask[top][to + x] = mask[top][to + 7 + x] = mask[bottom][to + x] = mask[bottom][to + 7 + x] = 1;
}

static void paint(uint16_t *out, uint8_t mask[CELL_H][CELL_W], uint16_t fill, uint16_t edge)
{
	memset(out, 0, CELL_W * CELL_H * 2);
	for (int y = 0; y < CELL_H; y++)
		for (int x = 0; x < CELL_W; x++) {
			if (mask[y][x]) { out[y * CELL_W + x] = fill; continue; }
			int near = 0;
			for (int dy = -2; dy <= 2 && !near; dy++)
				for (int dx = -2; dx <= 2; dx++) {
					const int yy = y + dy, xx = x + dx;
					if (dy * dy + dx * dx <= 5 && yy >= 0 && yy < CELL_H && xx >= 0 && xx < CELL_W && mask[yy][xx]) { near = 1; break; }
				}
			if (near) out[y * CELL_W + x] = edge;
		}
}

/* "EXIT GAME" as a cell of the menu picture, in grey and in orange */
static void build_lines(const Surface *sheet, uint16_t *grey, uint16_t *orange)
{
	uint8_t mask[CELL_H][CELL_W];
	memset(mask, 0, sizeof(mask));
	int at = 37;
	put_fill(sheet, mask, at, 1, 0, 37, 3); at += PITCH;                           /* E (of GAME) */
	int top = CELL_H, bottom = 0;
	for (int y = 0; y < CELL_H; y++) for (int x = 37; x < 37 + PITCH; x++) if (mask[y][x]) { if (y < top) top = y; if (y > bottom) bottom = y; }
	if (bottom - top < 8) { top = 6; bottom = 22; }
	put_x_fill(mask, at, top, bottom); at += PITCH;                                /* X */
	put_fill(sheet, mask, at, 0, 1, 36, 4); at += PITCH;                           /* I (of CONTINUE) */
	put_fill(sheet, mask, at, 0, 1, 36, 3); at += PITCH;                           /* T */
	at += PITCH;
	for (int k = 0; k < 4; k++) { put_fill(sheet, mask, at, 1, 0, 37, k); at += PITCH; }   /* GAME */
	paint(grey, mask, GREY_FILL, gfx_rgb(64, 64, 64));
	paint(orange, mask, gfx_rgb(255, 128, 0), gfx_rgb(128, 0, 0));
}

/* "< name >" as a cell: arrows as the difficulty line has them (grey, dark red when chosen), the name between */
static void build_language_cells(ExitMenu *m)
{
	const char *name = lang_native_name(lang_get());
	for (int lit = 0; lit < 2; lit++) {
		uint16_t *cell = m->lang_cell[lit];
		memset(cell, 0, sizeof(m->lang_cell[lit]));
		const uint16_t arrow = lit ? gfx_rgb(128, 0, 0) : gfx_rgb(72, 72, 72);
		for (int j = 0; j < 20; j++) {
			const int d = j < 10 ? 19 - 2 * j : 2 * j - 19;      /* 19 at the edge, 1 in the middle */
			for (int x = d * 16 / 20; x < 16; x++) {
				cell[(6 + j) * LROW_W + x] = arrow;                  /* the left one points left */
				cell[(6 + j) * LROW_W + LROW_W - 1 - x] = arrow;     /* the right one points right */
			}
		}
		uint8_t mask[LROW_W * LROW_H];
		memset(mask, 0, sizeof(mask));
		const int w = langpic_mask(mask, LROW_W, LROW_H, 0, name, 15, LROW_W - 44);
		uint8_t moved[LROW_W * LROW_H];
		memset(moved, 0, sizeof(moved));
		const int shift = (LROW_W - w) / 2;
		for (int y = 0; y < LROW_H; y++)
			for (int x = 0; x < LROW_W; x++)
				if (mask[y * LROW_W + x] && x + shift >= 0 && x + shift < LROW_W) moved[y * LROW_W + x + shift] = 1;
		/* the arrows are drawn into the cell first; the letters (with their outline) go over the middle */
		uint16_t letters[LROW_W * LROW_H];
		memset(letters, 0, sizeof(letters));
		langpic_outline(letters, moved, LROW_W, LROW_H, lit ? gfx_rgb(255, 128, 0) : 0xC618, lit ? gfx_rgb(128, 0, 0) : gfx_rgb(64, 64, 64), 5);
		for (int i = 0; i < LROW_W * LROW_H; i++) if (letters[i]) cell[i] = letters[i];
	}
}

void exitmenu_load(ExitMenu *m, ZgGame *g)
{
	const unsigned held = m->held, suppress = m->suppress;
	const int sel = m->sel, csel = m->csel;
	memset(m, 0, sizeof(*m));
	m->held = held; m->suppress = suppress; m->sel = sel; m->csel = csel;
	m->sound = -1;
	if (g->scene.id != TITLE_SCENE || g->scene.nimages < 1) return;
	const Surface *sheet = &g->scene.image[0];
	if (sheet->w != SHEET_W || (sheet->h != SHEET_H && sheet->h != SHEET_H_STEAM) || MENU_OBJ >= g->scene.total) return;
	if (lang_get() == ZG_ENGLISH) build_lines(sheet, m->grey, m->orange);
	else {                  /* the words of the other languages are drawn from the font: this one as well */
		const char *word = L("pic.exit", "EXIT GAME");
		langpic_line(m->grey, CELL_W, CELL_H, 36, word, 17, 150, 0);
		langpic_line(m->orange, CELL_W, CELL_H, 36, word, 17, 150, 1);
	}
	/* the four old lines with none lit: line r from a frame where it is grey */
	for (int r = 0; r < 4; r++) {
		const uint16_t *src = cell_at(sheet, r == 0 ? 1 : 0, r);
		for (int y = 0; y < CELL_H; y++) memcpy(m->rows[r] + y * CELL_W, src + (size_t)y * sheet->w, CELL_W * 2);
	}
	/* lift the menu so that five lines fit above the bottom of the picture */
	if (zg_geti(g, MENU_OBJ, R_INITY) == MENU_Y_ORIGINAL) zg_seti(g, MENU_OBJ, R_INITY, MENU_Y);
	m->config_ok = sheet->h == SHEET_H_STEAM && CONFIG_OBJ < g->scene.total && LEVEL_OBJ < g->scene.total;
	build_language_cells(m);
	m->built = 1;
}

static void active_menu(const ZgGame *g, int *visible, int *cursor, int *chosen)
{
	*visible = g->scene.id == TITLE_SCENE && MENU_OBJ < g->scene.total && zg_geti(g, MENU_OBJ, R_STATE) == ZG_ACTIVE;
	*cursor = *visible ? zg_geti(g, MENU_OBJ, R_B) : 0;
	*chosen = *visible ? zg_geti(g, MENU_OBJ, R_B + 3 * 4) : 0;       /* b3: a line has been decided */
}

/* the config menu: its lines (objects 67 and 68) are on show */
static int config_visible(const ExitMenu *m, const ZgGame *g)
{
	return m->config_ok && g->scene.id == TITLE_SCENE && zg_geti(g, CONFIG_OBJ, R_STATE) == ZG_ACTIVE
	       && zg_geti(g, LEVEL_OBJ, R_STATE) == ZG_ACTIVE && zg_geti(g, FADE_OBJ, R_STATE) != ZG_ACTIVE;
}

static void config_hide(ZgGame *g, int hide)
{
	zg_seti(g, CONFIG_OBJ, R_DRAWFN, hide ? ZG_DRAW_NONE : ZG_DRAW_LAYER);
	zg_seti(g, LEVEL_OBJ, R_DRAWFN, hide ? ZG_DRAW_NONE : ZG_DRAW_LAYER);
}

/* Down from the difficulty (or Up from KEYCONFIG) lands on the LANGUAGE line; there Left and Right ask for another language */
static void config_step(ExitMenu *m, ZgGame *g, unsigned raw, unsigned pressed, unsigned *keys)
{
	const int cursor = zg_geti(g, CONFIG_OBJ, R_B);
	enum { MOVE = K_UP | K_DOWN | K_LEFT | K_RIGHT | K_B1 };
	if (!m->csel) {
		if (((pressed & K_DOWN) && cursor == 2) || ((pressed & K_UP) && cursor == 0)) {
			m->csel = 1;
			if (pressed & K_UP) zg_seti(g, CONFIG_OBJ, R_B, 2);
			m->suppress |= pressed & (K_UP | K_DOWN);
			m->sound = 0;
			config_hide(g, 1);
		}
	} else {
		if (pressed & K_UP) { m->csel = 0; config_hide(g, 0); m->sound = 0; }
		else if (pressed & K_DOWN) { m->csel = 0; config_hide(g, 0); zg_seti(g, CONFIG_OBJ, R_B, 0); m->sound = 0; }
		else if (pressed & K_LEFT) { m->language_step = -1; m->sound = 0; }
		else if (pressed & K_RIGHT) { m->language_step = 1; m->sound = 0; }
		m->suppress |= pressed & MOVE;
	}
	m->suppress &= raw;
	*keys = raw & ~(m->suppress | (m->csel ? (unsigned)MOVE : 0u));
}

int exitmenu_step(ExitMenu *m, ZgGame *g, unsigned *keys)
{
	m->sound = -1;
	m->language_step = 0;
	int visible, cursor, chosen;
	active_menu(g, &visible, &cursor, &chosen);
	const unsigned raw = *keys, pressed = raw & ~m->held;
	if (getenv("VB_EXITDBG") && (pressed & (K_UP | K_DOWN))) fprintf(stderr, "exitmenu: built %d visible %d cursor %d chosen %d sel %d\n", m->built, visible, cursor, chosen, m->sel);
	m->held = raw;
	if (m->built && config_visible(m, g)) { config_step(m, g, raw, pressed, keys); return 0; }
	if (m->csel) { m->csel = 0; config_hide(g, 0); }
	if (!m->built || !visible || chosen) {
		if (m->sel && visible) zg_seti(g, MENU_OBJ, R_DRAWFN, ZG_DRAW_LAYER);
		m->sel = 0;
		m->suppress &= raw;
		*keys = raw & ~m->suppress;
		return 0;
	}
	int leave = 0;
	if (!m->sel) {
		if (((pressed & K_DOWN) && cursor == 3) || ((pressed & K_UP) && cursor == 0)) {
			m->sel = 1;
			if (pressed & K_UP) zg_seti(g, MENU_OBJ, R_B, 3);
			m->suppress |= pressed & (K_UP | K_DOWN);
			m->sound = 0;
		}
	} else {
		if (pressed & K_UP) { m->sel = 0; m->suppress |= K_UP; m->sound = 0; }
		else if (pressed & K_DOWN) { m->sel = 0; zg_seti(g, MENU_OBJ, R_B, 0); m->suppress |= K_DOWN; m->sound = 0; }
		else if (pressed & K_B1) { leave = 1; m->sound = 1; }
		m->suppress |= pressed & (K_UP | K_DOWN | K_B1);
	}
	zg_seti(g, MENU_OBJ, R_DRAWFN, m->sel ? ZG_DRAW_NONE : ZG_DRAW_LAYER);
	m->suppress &= raw;
	*keys = raw & ~(m->suppress | (m->sel ? (K_UP | K_DOWN | K_B1) : 0u));
	return leave;
}

static void config_draw(const ExitMenu *m, const ZgGame *g, Surface *dst)
{
	const Surface *sheet = &g->scene.image[0];
	const int x = zg_geti(g, CONFIG_OBJ, R_INITX), y = zg_geti(g, CONFIG_OBJ, R_INITY);
	const int lx = zg_geti(g, LEVEL_OBJ, R_INITX), ly = zg_geti(g, LEVEL_OBJ, R_INITY);
	if (m->csel) {          /* the game's lines are hidden: they are drawn here with none of them chosen */
		gfx_blit(dst, x, y, sheet, 240, 2272, 120, 64, 1);
		gfx_blit(dst, lx, ly, sheet, g->global[LEVEL_GLOBAL] ? 96 : 0, 2336, 96, 32, 1);
	}
	const Surface cell = { LROW_W, LROW_H, (uint16_t *)m->lang_cell[m->csel] };
	gfx_blit(dst, lx, ly + 30, &cell, 0, 0, LROW_W, LROW_H, 1);
}

void exitmenu_draw(ExitMenu *m, const ZgGame *g, Surface *dst)
{
	int visible, cursor, chosen;
	active_menu(g, &visible, &cursor, &chosen);
	if (m->built && config_visible(m, g)) config_draw(m, g, dst);
	if (!m->built || !visible) return;
	if (m->sel) for (int r = 0; r < 4; r++) {
		const Surface cell = { CELL_W, CELL_H, m->rows[r] };
		gfx_blit(dst, MENU_X, MENU_Y + CELL_H * r, &cell, 0, 0, CELL_W, CELL_H, 1);
	}
	zg_text(dst, 292, 362, 10, gfx_rgb(150, 150, 150), L("hint.select", "SELECT: options and help"));
	const Surface line = { CELL_W, CELL_H, m->sel ? m->orange : m->grey };
	gfx_blit(dst, MENU_X, MENU_Y + CELL_H * 4, &line, 0, 0, CELL_W, CELL_H, 1);
}
