/* cachecheck <data> <cache dir>: every picture the scenes name, loaded from the cache and decoded fresh: identical? and how long each takes */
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
	if (argc < 3 || data_open(argv[1])) return 2;
	long n; uint8_t *scn = data_load("scene.scn", &n);
	int same = 0, diff = 0, missing = 0; double t_cache = 0, t_png = 0;
	for (long p = 4; p + 136 <= n; p += 136) {
		const int kind = (int)(scn[p + 4] | scn[p + 5] << 8);
		if (kind != 100 && kind != 110) continue;
		const char *name = (const char *)scn + p + 8;
		Surface a, b;
		unsetenv("VB_NOCACHE");
		if (!data_cache_setup(argv[2])) { printf("cache not ready\n"); return 3; }
		double t0 = now();
		const int ra = data_load_image(name, &a, 1);
		t_cache += now() - t0;
		setenv("VB_NOCACHE", "1", 1);
		data_cache_setup(argv[2]);
		t0 = now();
		const int rb = data_load_image(name, &b, 1);
		t_png += now() - t0;
		if (ra || rb) { missing++; continue; }
		if (a.w == b.w && a.h == b.h && !memcmp(a.px, b.px, (size_t)a.w * a.h * 2)) same++; else { diff++; printf("DIFFERENT: %s\n", name); }
		free(a.px); free(b.px);
	}
	printf("%d pictures identical, %d different, %d not loadable; from the cache %.0f ms, decoded %.0f ms (%.1fx)\n", same, diff, missing, t_cache, t_png, t_png / (t_cache > 0 ? t_cache : 1));
	return diff != 0;
}
