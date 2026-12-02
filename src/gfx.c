#include "gfx.h"

#include <stdlib.h>
#include <string.h>

#include "third_party/font8x8_basic.h"

/* Copy n pixels, leaving out those equal to GFX_KEY. Two at a time: both clear is skipped, both set
 * is one 32-bit store. (Loads and stores go through memcpy: the pointers are only 2-byte aligned.) */
void gfx_copy_keyed(uint16_t *d, const uint16_t *s, int n)
{
	int i = 0;
	for (; i + 2 <= n; i += 2) {
		uint32_t v;
		memcpy(&v, s + i, 4);
		if (!v) continue;
		if ((s[i] != GFX_KEY) & (s[i + 1] != GFX_KEY)) memcpy(d + i, &v, 4);
		else if (s[i] != GFX_KEY) d[i] = s[i];
		else d[i + 1] = s[i + 1];
	}
	if (i < n && s[i] != GFX_KEY) d[i] = s[i];
}

void gfx_fill(Surface *dst, int x, int y, int w, int h, uint16_t colour)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > dst->w) w = dst->w - x;
	if (y + h > dst->h) h = dst->h - y;
	for (int j = 0; j < h; j++) {
		uint16_t *d = dst->px + (size_t)(y + j) * dst->w + x;
		if (!colour) { memset(d, 0, (size_t)w * 2); continue; }
		for (int i = 0; i < w; i++) d[i] = colour;
	}
}

void gfx_blit(Surface *dst, int dx, int dy, const Surface *src, int sx, int sy, int w, int h, int keyed)
{
	if (sx < 0) { w += sx; dx -= sx; sx = 0; }
	if (sy < 0) { h += sy; dy -= sy; sy = 0; }
	if (sx + w > src->w) w = src->w - sx;
	if (sy + h > src->h) h = src->h - sy;
	if (dx < 0) { w += dx; sx -= dx; dx = 0; }
	if (dy < 0) { h += dy; sy -= dy; dy = 0; }
	if (dx + w > dst->w) w = dst->w - dx;
	if (dy + h > dst->h) h = dst->h - dy;
	if (w <= 0 || h <= 0) return;
	for (int j = 0; j < h; j++) {
		const uint16_t *s = src->px + (size_t)(sy + j) * src->w + sx;
		uint16_t *d = dst->px + (size_t)(dy + j) * dst->w + dx;
		if (!keyed) {
			memcpy(d, s, (size_t)w * 2);
		} else {
			gfx_copy_keyed(d, s, w);
		}
	}
}

void gfx_text(Surface *dst, int x, int y, int scale, uint16_t colour, const char *text)
{
	for (; *text; text++, x += 8 * scale) {
		const unsigned char *g = font8x8_basic[(unsigned char)*text & 127];
		for (int r = 0; r < 8; r++)
			for (int c = 0; c < 8; c++)
				if (g[r] & (1 << c))
					gfx_fill(dst, x + c * scale, y + r * scale, scale, scale, colour);
	}
}

static uint32_t le32(const uint8_t *p)
{
	return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* As zg.exe does it (0x42ebd0): in five bits a colour, the level is added and
 * stops at 31, or taken away and stops at 0; 31 is plain white or black. */
/* two 16-bit pixels at a time, which swapped as one word also change places */
typedef uint32_t __attribute__((may_alias)) pair_t;

void gfx_mirror(Surface *s, int x, int y, int w, int h)
{
	for (int j = 0; j < h; j++) {
		uint16_t *l = s->px + (size_t)(y + j) * s->w + x, *r = l + w;
		if (!(((uintptr_t)l | (uintptr_t)r) & 3)) {
			for (; r - l >= 4; l += 2) {
				r -= 2;
				const uint32_t a = *(pair_t *)l, b = *(pair_t *)r;
				*(pair_t *)l = (b >> 16) | (b << 16);
				*(pair_t *)r = (a >> 16) | (a << 16);
			}
		}
		while (r - l >= 2) {
			const uint16_t a = *l;
			*l++ = *--r;
			*r = a;
		}
	}
}

void gfx_fade(Surface *dst, int level)
{
	if (level > 31) level = 31;
	if (level < -31) level = -31;
	if (!level) return;
	uint16_t red[32], green[64], blue[32];
	for (int c = 0; c < 32; c++) {
		int v = c + level;
		v = v < 0 ? 0 : v > 31 ? 31 : v;
		red[c] = (uint16_t)(v << 11);
		green[2 * c] = green[2 * c + 1] = (uint16_t)(v << 6);
		blue[c] = (uint16_t)v;
	}
	const size_t n = (size_t)dst->w * dst->h;
	for (size_t i = 0; i < n; i++) {
		const uint16_t p = dst->px[i];
		dst->px[i] = red[p >> 11] | green[(p >> 5) & 63] | blue[p & 31];
	}
}

int gfx_map_init(TileMap *m, const uint8_t *file, long size, const Surface *art)
{
	if (size < 32) return -1;
	m->w = (int)le32(file);
	m->h = (int)le32(file + 4);
	m->tile = (int)le32(file + 8);
	m->perrow = (int)le32(file + 16);
	if ((m->tile != 32 && m->tile != 64) || m->w <= 0 || m->h <= 0 || 32 + (long)m->w * m->h > size) return -1;
	if (m->perrow <= 0 || m->perrow * m->tile > 4096) return -1;
	m->padded = NULL;
	m->art = *art;
	if (m->perrow * m->tile > art->w) {         /* the last column of tiles hangs over: pad with black */
		const int w = m->perrow * m->tile;
		m->padded = calloc((size_t)w * art->h, 2);
		if (!m->padded) return -1;
		for (int y = 0; y < art->h; y++) memcpy(m->padded + (size_t)y * w, art->px + (size_t)y * art->w, (size_t)art->w * 2);
		m->art.px = m->padded;
		m->art.w = w;
	}
	art = &m->art;
	m->cells = file + 32;
	const int T = m->tile;
	for (int n = 0; n < 256; n++) {
		Tile *t = &m->tiles[n];
		memset(t, 0, sizeof(*t));
		const int tx = (n % m->perrow) * T, ty = (n / m->perrow) * T;
		if (ty + T > art->h) continue;          /* beyond the picture: empty */
		int solid = 0;
		for (int r = 0; r < T; r++) {
			const uint16_t *s = art->px + (size_t)(ty + r) * art->w + tx;
			int first = T, last = 0, count = 0;
			for (int c = 0; c < T; c++)
				if (s[c] != GFX_KEY) { if (first == T) first = c; last = c + 1; count++; }
			t->first[r] = (uint8_t)first;
			t->last[r] = (uint8_t)last;
			if (count && count == last - first) t->whole |= (uint64_t)1 << r;
			solid += count;
		}
		t->kind = solid == 0 ? TILE_EMPTY : solid == T * T ? TILE_OPAQUE : TILE_MIXED;
	}
	/* Tile 0 is the transparent chip by definition (ZGE manual, chapter 6). */
	m->tiles[0].kind = TILE_EMPTY;
	return 0;
}

static inline int cell(const TileMap *m, int tx, int ty)
{
	if (tx < 0 || ty < 0 || tx >= m->w || ty >= m->h) return 0;
	return m->cells[(size_t)ty * m->w + tx];
}

/* Draw the map's tiles over what is there; camx, camy is the map position at the top left.
 * `mode`: 0 keyed (black shows through), 1 direct (everything copied). */
void gfx_map_draw(Surface *dst, const TileMap *m, int camx, int camy, int direct)
{
	const int T = m->tile;
	int ty0 = camy >= 0 ? camy / T : -((-camy + T - 1) / T), tx0 = camx >= 0 ? camx / T : -((-camx + T - 1) / T);
	for (int ty = ty0; ty * T < camy + dst->h; ty++) {
		const int top = ty * T - camy;
		const int r0 = top < 0 ? -top : 0, r1 = top + T > dst->h ? dst->h - top : T;
		for (int tx = tx0; tx * T < camx + dst->w; tx++) {
			const int n = cell(m, tx, ty);
			Tile whole_tile;
			const Tile *t = &m->tiles[n];
			if (direct && n != 0) {         /* every pixel, black too (chip 0 is never drawn) */
				memset(&whole_tile, 0, sizeof(whole_tile));
				whole_tile.kind = TILE_OPAQUE;
				t = &whole_tile;
			}
			if (t->kind == TILE_EMPTY) continue;
			const int left = tx * T - camx;
			const int c0 = left < 0 ? -left : 0, c1 = left + T > dst->w ? dst->w - left : T;
			const uint16_t *art = m->art.px + (size_t)((n / m->perrow) * T) * m->art.w + (n % m->perrow) * T;
			for (int r = r0; r < r1; r++) {
				uint16_t *d = dst->px + (size_t)(top + r) * dst->w + left;
				const uint16_t *s = art + (size_t)r * m->art.w;
				int a = c0, b = c1;
				if (t->kind == TILE_MIXED) {
					if (a < t->first[r]) a = t->first[r];
					if (b > t->last[r]) b = t->last[r];
				}
				if (b <= a) continue;
				if (t->kind == TILE_OPAQUE || ((t->whole >> r) & 1)) {
					memcpy(d + a, s + a, (size_t)(b - a) * 2);
				} else {
					for (int c = a; c < b; c++) if (s[c] != GFX_KEY) d[c] = s[c];
				}
			}
		}
	}
}
