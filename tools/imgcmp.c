/* imgcmp <ours.ppm> <wine.png 800x600 capture> [--where] [--diff out.ppm]
 * Compares in RGB565. The window is at WX,WY in the capture (default 144,121). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "PHL.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "third_party/stb_image.h"
#define W SCREEN_W
#define H SCREEN_H
int main(int argc, char **argv)
{
	static uint8_t ours[W * H * 3], file[8 << 20];
	const int wx = getenv("WX") ? atoi(getenv("WX")) : 144, wy = getenv("WY") ? atoi(getenv("WY")) : 121;
	FILE *f = fopen(argv[1], "rb"); char hdr[32];
	if (!f || !fgets(hdr, 32, f) || !fgets(hdr, 32, f) || !fgets(hdr, 32, f) || fread(ours, 1, sizeof(ours), f) != sizeof(ours)) return 2;
	fclose(f);
	f = fopen(argv[2], "rb"); if (!f) return 2; size_t n = fread(file, 1, sizeof(file), f); fclose(f);
	int w, h, c; uint8_t *rgb = stbi_load_from_memory(file, (int)n, &w, &h, &c, 3);
	if (!rgb || w != 800) return 2;
	long same = 0, near = 0, lit = 0, litsame = 0;
	static uint8_t diff[W * H * 3];
	for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
		uint8_t *p = ours + (y * W + x) * 3, *q = rgb + ((y + wy) * 800 + x + wx) * 3;
		uint16_t a = gfx_rgb(p[0], p[1], p[2]), b = gfx_rgb(q[0], q[1], q[2]);
		int d = abs(p[0] - q[0]) + abs(p[1] - q[1]) + abs(p[2] - q[2]);
		same += a == b; near += d <= 24;
		if (a) { lit++; litsame += a == b; }
		uint8_t *o = diff + (y * W + x) * 3; int v = d > 255 ? 255 : d;
		o[0] = (uint8_t)v; o[1] = a == b ? 0 : 60; o[2] = a == b ? 0 : (uint8_t)(v / 2);
	}
	printf("identical %.3f%% | within 8/channel-sum 24: %.3f%% | of %ld lit pixels %.3f%% match\n",
	       100.0 * same / (W * H), 100.0 * near / (W * H), lit, lit ? 100.0 * litsame / lit : 0);
	for (int i = 3; i < argc; i++) {
		if (!strcmp(argv[i], "--diff") && i + 1 < argc) {
			FILE *o = fopen(argv[++i], "wb"); fprintf(o, "P6\n%d %d\n255\n", W, H); fwrite(diff, 1, sizeof(diff), o); fclose(o);
		}
		if (!strcmp(argv[i], "--where")) {     /* bounding boxes of differing areas on an 8x8 grid */
			enum { GW = (W + 7) / 8, GH = (H + 7) / 8 };
			static uint8_t cell[GH][GW];
			for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
				uint8_t *p = ours + (y * W + x) * 3, *q = rgb + ((y + wy) * 800 + x + wx) * 3;
				if (gfx_rgb(p[0], p[1], p[2]) != gfx_rgb(q[0], q[1], q[2])) cell[y / 8][x / 8] = 1;
			}
			static int st[GW * GH];
			for (int j = 0; j < GH; j++) for (int i2 = 0; i2 < GW; i2++) if (cell[j][i2]) {
				int m = 0, x0 = i2, x1 = i2, y0 = j, y1 = j; st[m++] = j * GW + i2; cell[j][i2] = 0;
				while (m) { int k = st[--m], cy = k / GW, cx = k % GW;
					if (cx < x0) x0 = cx; if (cx > x1) x1 = cx; if (cy < y0) y0 = cy; if (cy > y1) y1 = cy;
					for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { int a2 = cy + dy, b2 = cx + dx;
						if (a2 >= 0 && a2 < GH && b2 >= 0 && b2 < GW && cell[a2][b2]) { cell[a2][b2] = 0; st[m++] = a2 * GW + b2; } } }
				printf("  differs in x %d..%d  y %d..%d\n", x0 * 8, x1 * 8 + 7, y0 * 8, y1 * 8 + 7);
			}
		}
	}
	return 0;
}
