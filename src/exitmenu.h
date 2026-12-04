/* Also here, since it is the same kind of thing (the port adding to the title's menus): a LANGUAGE line under
 * the config menu's three, "< Deutsch >", changed with Left and Right (the program does the changing:
 * `language_step`; the picture's words are made again in the new language).
 *
 * An EXIT GAME line under the title menu's four (the original left by closing its window, which a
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
	int csel;                       /* the LANGUAGE line of the config menu is chosen */
	int language_step;              /* -1 or 1 once the player has asked for the previous or next language */
	int config_ok;                  /* the picture is the one the config lines are laid out for */
	uint16_t lang_cell[2][140 * 32];        /* "< name >" in grey and in orange */
} ExitMenu;

/* After scene 1 has loaded (and whenever it loads again): builds the line, lifts the menu to make room. */
void exitmenu_load(ExitMenu *m, ZgGame *g);

/* Before each game step, with the keys for the game (changed in place). Returns 1 when EXIT GAME was chosen. */
int exitmenu_step(ExitMenu *m, ZgGame *g, unsigned *keys);

/* After the picture is drawn. */
void exitmenu_draw(ExitMenu *m, const ZgGame *g, Surface *dst);

#endif
