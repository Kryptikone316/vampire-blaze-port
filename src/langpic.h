/* Words that are part of the game's pictures (the title menu, the config menu's lines, the pause panel),
 * painted anew in the chosen language when a picture is loaded. English is the game's own picture and is
 * left alone. The words come from lang/ui.<language>.txt (ids "pic.*", see lang.h); the letters are the
 * port's baked font, drawn at a larger size and scaled down to the picture's letter height. */
#ifndef LANGPIC_H
#define LANGPIC_H

#include <stdint.h>
#include "gfx.h"

/* Called for each picture as it is loaded (patch.c). Does nothing in English. */
void langpic_patch(const char *path, Surface *s);

/* A word as a one-bit mask of mw x mh pixels, its letters' height about `em` (a pixel size of the font) and at
 * most max_w wide (smaller if it would be wider). Drawn from x; returns the width used. */
int langpic_mask(uint8_t *mask, int mw, int mh, int x, const char *text, int em, int max_w);

/* The mask as the menu's letters: a fill with an outline of radius sqrt(r2) round it (5: two pixels, 2: one, 0: none), on a transparent (0) cell. */
void langpic_outline(uint16_t *cell, const uint8_t *mask, int w, int h, uint16_t fill, uint16_t edge, int r2);

/* A menu line in one call: text at x in a cell of cw x ch, grey or orange as the game's menu has them. */
void langpic_line(uint16_t *cell, int cw, int ch, int x, const char *text, int em, int max_w, int lit);

/* the rest of the game's pictures (langsheets.c) */
void langsheets_patch(const char *path, Surface *s);

#endif
