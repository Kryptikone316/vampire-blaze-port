/* Portable RGB565 software drawing (shared by every platform). */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>

/* Transparent pixels are stored as 0. ZG-Engine treats near-black (R, G and B
 * all below 16) as transparent by default (ZGE manual, chapter 6), and every
 * colour with a channel of 16 or more is non-zero in RGB565. */
#define GFX_KEY 0

typedef struct {
	int w, h;
	uint16_t *px;
} Surface;

/* Map tiles with their transparency worked out once, so drawing a row of a
 * tile is a copy (opaque), nothing (empty) or a few copies (runs). */
enum { TILE_EMPTY, TILE_OPAQUE, TILE_MIXED };

typedef struct {
	uint8_t kind;
	/* TILE_MIXED: per row, up to 17 runs of solid pixels as (start, length). */
	uint8_t nruns[32];
	uint8_t run[32][17][2];
	const uint16_t *row[32];
} Tile;

typedef struct {
	int w, h;               /* in tiles */
	int tile;               /* tile size in pixels (32 here) */
	const uint8_t *cells;   /* w*h tile numbers, row by row */
	Tile tiles[256];
} TileMap;

void gfx_fill(Surface *dst, int x, int y, int w, int h, uint16_t colour);
/* The w by h box at x,y (inside the picture) turned left to right in place. */
void gfx_mirror(Surface *s, int x, int y, int w, int h);
/* The whole picture toward white (level 1..31) or black (-1..-31). */
void gfx_fade(Surface *dst, int level);
void gfx_blit(Surface *dst, int dx, int dy, const Surface *src, int sx, int sy, int w, int h, int keyed);
/* Drawing with mixing (Vampire Blaze's "3D" methods): the rectangle sx,sy,sw,sh of `src` is
 * stretched to dw x dh, turned by angle (256 = a full turn, clockwise) about its centre, which
 * is put at cx,cy; then mixed into dst with weight alpha (0..100 percent): "normal" blends it
 * over what is there, "additive" adds it (stopping at full). Pixels equal to GFX_KEY are
 * ordinary black here, which changes nothing when adding. rgb* scale the colours (0..100). */
void gfx_quad(Surface *dst, const Surface *src, int sx, int sy, int sw, int sh,
              float cx, float cy, int dw, int dh, int angle, int alpha, int additive);
/* The same without stretching or turning: top left at dx,dy. */
void gfx_mix(Surface *dst, int dx, int dy, const Surface *src, int sx, int sy, int w, int h,
             int alpha, int additive);
void gfx_text(Surface *dst, int x, int y, int scale, uint16_t colour, const char *text);

/* 0 on success: the map must use 32-pixel tiles taken 16 to a row from `art`. */
int  gfx_map_init(TileMap *m, const uint8_t *file, long size, const Surface *art);

/* The tiles only, over what is already there. */
void gfx_map_draw(Surface *dst, const TileMap *m, int camx, int camy);

/* Draw the whole background, then every tile over it (the plain way). */
void gfx_scene_simple(Surface *dst, const Surface *back, const TileMap *m, int camx, int camy);
/* The same picture, writing each pixel once where possible: background pixels
 * hidden behind a tile are never copied. */
void gfx_scene_fast(Surface *dst, const Surface *back, const TileMap *m, int camx, int camy);

static inline uint16_t gfx_rgb(int r, int g, int b)
{
	return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

#endif
