/* Mixing and turning pictures: Vampire Blaze's blend, additive and "3D" drawing methods. */
#include "gfx.h"
#include "trig.h"

#include <math.h>
#include <string.h>

/* two 565 pixels with weight a (0..32) of s */
static inline uint16_t mix_normal(uint16_t d, uint16_t s, unsigned a)
{
	const uint32_t D = (d | ((uint32_t)d << 16)) & 0x07E0F81Fu, S = (s | ((uint32_t)s << 16)) & 0x07E0F81Fu;
	const uint32_t R = ((((S - D) * a) >> 5) + D) & 0x07E0F81Fu;
	return (uint16_t)(R | (R >> 16));
}

/* d + s * a, stopping at full */
static inline uint16_t mix_add(uint16_t d, uint16_t s, unsigned a)
{
	unsigned r = (s >> 11) * a >> 5, g = ((s >> 5) & 63) * a >> 5, b = (s & 31) * a >> 5;
	r += d >> 11; g += (d >> 5) & 63; b += d & 31;
	if (r > 31) r = 31;
	if (g > 63) g = 63;
	if (b > 31) b = 31;
	return (uint16_t)(r << 11 | g << 5 | b);
}

static inline unsigned weight(int alpha)
{
	if (alpha <= 0) return 0;
	if (alpha >= 100) return 32;
	return (unsigned)((alpha * 32 + 50) / 100);
}

void gfx_mix(Surface *dst, int dx, int dy, const Surface *src, int sx, int sy, int w, int h,
             int alpha, int additive)
{
	const unsigned a = weight(alpha);
	if (!a) return;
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
		if (additive) {
			for (int i = 0; i < w; i++) if (s[i]) d[i] = mix_add(d[i], s[i], a);
		} else {
			/* textures are keyed on black like every picture */
			if (a == 32) gfx_copy_keyed(d, s, w);
			else for (int i = 0; i < w; i++) if (s[i]) d[i] = mix_normal(d[i], s[i], a);
		}
	}
}

void gfx_quad(Surface *dst, const Surface *src, int sx, int sy, int sw, int sh,
              float cx, float cy, int dw, int dh, int angle, int alpha, int additive)
{
	const unsigned a = weight(alpha);
	if (!a || dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
	if (sx < 0 || sy < 0 || sx + sw > src->w || sy + sh > src->h) return;
	angle &= 255;
	const float left = cx - (float)dw * 0.5f, top = cy - (float)dh * 0.5f;
	if (angle == 0) {
		const int x0 = (int)floorf(left + 0.5f), y0 = (int)floorf(top + 0.5f);
		if (dw == sw && dh == sh) { gfx_mix(dst, x0, y0, src, sx, sy, sw, sh, alpha, additive); return; }
		/* only the visible part, stepping through the source in fixed point (no division per pixel) */
		int j0 = y0 < 0 ? -y0 : 0, j1 = y0 + dh > dst->h ? dst->h - y0 : dh;
		int i0 = x0 < 0 ? -x0 : 0, i1 = x0 + dw > dst->w ? dst->w - x0 : dw;
		if (j0 >= j1 || i0 >= i1) return;
		const uint32_t kx = (uint32_t)(((uint64_t)sw << 16) / (uint32_t)dw);
		for (int j = j0; j < j1; j++) {
			const uint16_t *s = src->px + (size_t)(sy + (int)((long)j * sh / dh)) * src->w + sx;
			uint16_t *d = dst->px + (size_t)(y0 + j) * dst->w + x0;
			uint32_t u = kx * (uint32_t)i0;
			for (int i = i0; i < i1; i++, u += kx) {
				const uint16_t p = s[u >> 16];
				if (additive) { if (p) d[i] = mix_add(d[i], p, a); }
				else if (p) d[i] = mix_normal(d[i], p, a);
			}
		}
		return;
	}
	/* turned: for every pixel of the bounding box, look where it comes from */
	const float rad = (float)angle * (6.2831853f / 256.0f);
	const float c = cosf(rad), s = sinf(rad);
	const float hw = (float)dw * 0.5f, hh = (float)dh * 0.5f;
	const float ex = fabsf(c) * hw + fabsf(s) * hh, ey = fabsf(s) * hw + fabsf(c) * hh;
	int x0 = (int)floorf(cx - ex), x1 = (int)ceilf(cx + ex), y0 = (int)floorf(cy - ey), y1 = (int)ceilf(cy + ey);
	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > dst->w) x1 = dst->w;
	if (y1 > dst->h) y1 = dst->h;
	const float kx = (float)sw / (float)dw, ky = (float)sh / (float)dh;
	for (int y = y0; y < y1; y++) {
		uint16_t *d = dst->px + (size_t)y * dst->w;
		for (int x = x0; x < x1; x++) {
			const float px = (float)x + 0.5f - cx, py = (float)y + 0.5f - cy;
			const float u = px * c + py * s + hw, v = -px * s + py * c + hh;     /* clockwise */
			if (u < 0 || v < 0 || u >= (float)dw || v >= (float)dh) continue;
			const uint16_t p = src->px[(size_t)(sy + (int)(v * ky)) * src->w + sx + (int)(u * kx)];
			if (additive) { if (p) d[x] = mix_add(d[x], p, a); }
			else if (p) d[x] = mix_normal(d[x], p, a);
		}
	}
}
