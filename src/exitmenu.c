#include "exitmenu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { TITLE_SCENE = 1, MENU_OBJ = 76, MENU_X = 64, MENU_Y = 229, MENU_Y_ORIGINAL = 243, CELL_W = 192, CELL_H = 30, PITCH = 12 };
enum { SHEET_W = 768, SHEET_H = 2345, SHEET_H_STEAM = 2420, SHEET_MENU_Y = 240 };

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

void exitmenu_load(ExitMenu *m, ZgGame *g)
{
	memset(m, 0, sizeof(*m));
	m->sound = -1;
	if (g->scene.id != TITLE_SCENE || g->scene.nimages < 1) return;
	const Surface *sheet = &g->scene.image[0];
	if (sheet->w != SHEET_W || (sheet->h != SHEET_H && sheet->h != SHEET_H_STEAM) || MENU_OBJ >= g->scene.total) return;
	build_lines(sheet, m->grey, m->orange);
	/* the four old lines with none lit: line r from a frame where it is grey */
	for (int r = 0; r < 4; r++) {
		const uint16_t *src = cell_at(sheet, r == 0 ? 1 : 0, r);
		for (int y = 0; y < CELL_H; y++) memcpy(m->rows[r] + y * CELL_W, src + (size_t)y * sheet->w, CELL_W * 2);
	}
	/* lift the menu so that five lines fit above the bottom of the picture */
	if (zg_geti(g, MENU_OBJ, R_INITY) == MENU_Y_ORIGINAL) zg_seti(g, MENU_OBJ, R_INITY, MENU_Y);
	m->built = 1;
}

static void active_menu(const ZgGame *g, int *visible, int *cursor, int *chosen)
{
	*visible = g->scene.id == TITLE_SCENE && MENU_OBJ < g->scene.total && zg_geti(g, MENU_OBJ, R_STATE) == ZG_ACTIVE;
	*cursor = *visible ? zg_geti(g, MENU_OBJ, R_B) : 0;
	*chosen = *visible ? zg_geti(g, MENU_OBJ, R_B + 3 * 4) : 0;       /* b3: a line has been decided */
}

int exitmenu_step(ExitMenu *m, ZgGame *g, unsigned *keys)
{
	m->sound = -1;
	int visible, cursor, chosen;
	active_menu(g, &visible, &cursor, &chosen);
	const unsigned raw = *keys, pressed = raw & ~m->held;
	if (getenv("VB_EXITDBG") && (pressed & (K_UP | K_DOWN))) fprintf(stderr, "exitmenu: built %d visible %d cursor %d chosen %d sel %d\n", m->built, visible, cursor, chosen, m->sel);
	m->held = raw;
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

void exitmenu_draw(ExitMenu *m, const ZgGame *g, Surface *dst)
{
	int visible, cursor, chosen;
	active_menu(g, &visible, &cursor, &chosen);
	if (!m->built || !visible) return;
	if (m->sel) for (int r = 0; r < 4; r++) {
		const Surface cell = { CELL_W, CELL_H, m->rows[r] };
		gfx_blit(dst, MENU_X, MENU_Y + CELL_H * r, &cell, 0, 0, CELL_W, CELL_H, 1);
	}
	zg_text(dst, 292, 362, 10, gfx_rgb(150, 150, 150), "SELECT: options and help");
	const Surface line = { CELL_W, CELL_H, m->sel ? m->orange : m->grey };
	gfx_blit(dst, MENU_X, MENU_Y + CELL_H * 4, &line, 0, 0, CELL_W, CELL_H, 1);
}
