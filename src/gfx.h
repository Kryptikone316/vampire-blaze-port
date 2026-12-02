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

/* Map tiles with their transparency worked out once: nothing (empty), a copy (opaque) or,
 * per row, the span that holds solid pixels and whether it is solid all through. Tiles are
 * 32 or 64 pixels square, taken `perrow` to a row from the map's picture. */
enum { TILE_EMPTY, TILE_OPAQUE, TILE_MIXED };
#define GFX_TILE_MAX 64

typedef struct {
	uint8_t kind;
	uint8_t first[GFX_TILE_MAX], last[GFX_TILE_MAX];        /* solid pixels lie in [first, last) */
	uint64_t whole;                                         /* bit r: row r is solid from first to last */
} Tile;

typedef struct {
	int w, h;               /* in tiles */
	int tile;               /* tile size in pixels (32 or 64) */
	int perrow;             /* tiles to a row of the picture */
	uint16_t *padded;       /* a widened copy of the picture, when its width is no whole number of tiles */
	Surface art;           /* the picture the tiles are taken from (a copy: the scene moves) */
	const uint8_t *cells;   /* w*h tile numbers, row by row */
	Tile tiles[256];
} TileMap;

void gfx_copy_keyed(uint16_t *d, const uint16_t *s, int n);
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

/* 0 on success: tile size and tiles per row come from the file's header. */
int  gfx_map_init(TileMap *m, const uint8_t *file, long size, const Surface *art);

/* The tiles only, over what is already there. */
void gfx_map_draw(Surface *dst, const TileMap *m, int camx, int camy, int direct);


static inline uint16_t gfx_rgb(int r, int g, int b)
{
	return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

#endif
