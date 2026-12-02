/* An EXIT GAME line under the title menu's four (the original left by closing its window, which a
 * handheld has not got). The line is built from the letters of the menu's own picture (the X, which
 * the menu words lack, is drawn in the same style) and added by the port: the game's scripts are
 * not changed. Down from TUTORIAL (or Up from GAME START) lands on it; deciding there leaves the
 * game by the normal way. */
#ifndef EXITMENU_H
#define EXITMENU_H

#include "engine.h"

typedef struct {
	int built, sel;
	unsigned held, suppress;
	int sound;                      /* an effect to play: an index of scene 1's list, or -1 */
	uint16_t grey[192 * 30], orange[192 * 30];      /* the new line, as a cell of the menu picture */
	uint16_t rows[4][192 * 30];     /* the four old lines in grey (to show no choice among them) */
} ExitMenu;

/* After scene 1 has loaded (and whenever it loads again): builds the line, lifts the menu to make room. */
void exitmenu_load(ExitMenu *m, ZgGame *g);

/* Before each game step, with the keys for the game (changed in place). Returns 1 when EXIT GAME was chosen. */
int exitmenu_step(ExitMenu *m, ZgGame *g, unsigned *keys);

/* After the picture is drawn. */
void exitmenu_draw(ExitMenu *m, const ZgGame *g, Surface *dst);

#endif
