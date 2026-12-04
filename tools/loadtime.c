/* loadtime <data> <scene>: how long each picture of a scene takes to load (decode), and the scene's whole load */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000.0 + t.tv_nsec / 1e6; }
int main(int argc, char **argv)
{
	static ZgGame g;
	if (argc < 3 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	const int scene = atoi(argv[2]);
	long n; uint8_t *scn = data_load("scene.scn", &n);
	double total = 0; long px = 0; int count = 0;
	for (long p = 4; p + 136 <= n; p += 136) {
		const int sc = (int)(scn[p] | scn[p+1] << 8), kind = (int)(scn[p+4] | scn[p+5] << 8);
		if (sc != scene || (kind != 100 && kind != 110)) continue;
		Surface s; const double t0 = now();
		const int rc = data_load_image((const char *)scn + p + 8, &s, 1);
		const double dt = now() - t0;
		if (!rc) { printf("  %-40s %5dx%-5d %7.1f ms\n", (const char *)scn + p + 8, s.w, s.h, dt); total += dt; px += (long)s.w * s.h; count++; free(s.px); }
	}
	printf("%d pictures, %.0f ms decoding, %.1f Mpixels (%.1f MB as RGB565)\n", count, total, px / 1e6, px * 2 / 1e6);
	const double t0 = now();
	zg_change_scene(&g, scene);
	printf("zg_change_scene(%d): %.0f ms (includes the pictures once more)\n", scene, now() - t0);
	return 0;
}
