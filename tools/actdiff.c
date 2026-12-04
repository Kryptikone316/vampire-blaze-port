/* actdiff <data> <keys spec> <step A> <step B>: which objects are active (state 400) at step A and not at step B, and the reverse */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
static unsigned keys_at(const char *spec, long step)
{
	static const struct { const char *n; unsigned b; } names[] = { {"up",K_UP},{"right",K_RIGHT},{"down",K_DOWN},{"left",K_LEFT},{"b1",K_B1},{"b2",K_B2},{"b3",K_B3},{"b4",K_B4} };
	unsigned k = 0; char copy[4096]; snprintf(copy, sizeof(copy), "%s", spec);
	for (char *p = strtok(copy, ","); p; p = strtok(NULL, ",")) {
		long a, b; char l[128];
		if (sscanf(p, "%ld-%ld:%127s", &a, &b, l) != 3 || step < a || step > b) continue;
		for (unsigned i = 0; i < 8; i++) if (strstr(l, names[i].n)) k |= names[i].b;
	}
	return k;
}
int main(int argc, char **argv)
{
	static ZgGame g; static unsigned char A[4096], B[4096];
	if (argc < 5 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	const long sa = atol(argv[3]), sb = atol(argv[4]);
	for (long i = 1; i <= sb; i++) {
		zg_game_step(&g, keys_at(argv[2], i), NULL);
		unsigned char *dst = i == sa ? A : i == sb ? B : NULL;
		if (dst) for (int e = 0; e < g.scene.total && e < 4096; e++) dst[e] = zg_geti(&g, e, R_STATE) == ZG_ACTIVE;
	}
	for (int e = 0; e < g.scene.total && e < 4096; e++)
		if (A[e] != B[e]) printf("%s %d: script %d kind %d b0=%d b1=%d b2=%d b3=%d at %.0f,%.0f\n", A[e] ? "gone  " : "new   ", e, zg_geti(&g, e, R_SCRIPTID), zg_geti(&g, e, R_KIND),
		                         zg_geti(&g, e, R_B), zg_geti(&g, e, R_B + 4), zg_geti(&g, e, R_B + 8), zg_geti(&g, e, R_B + 12), zg_getf(&g, e, R_XNPOS), zg_getf(&g, e, R_YNPOS));
	printf("scene now %d\n", g.scene.id);
	return 0;
}
