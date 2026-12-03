/* sweep <data> <scene> <g26> <steps> <seed> : starts a stage directly and plays it with random keys (mostly right,
 * jump and attack). Prints scene changes, the furthest x of the hero (event 720) and how it ends; the engine itself
 * reports commands and particle settings it does not know yet on stderr. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"
int main(int argc, char **argv)
{
	static ZgGame g; static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
	if (argc < 6 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	for (int i = 0; i < 300; i++) zg_game_step(&g, 0, NULL);
	g.global[26] = atoi(argv[3]); g.global[31] = 1; g.global[8] = 16; g.global[3] = 3; g.global[9] = 5;
	zg_change_scene(&g, atoi(argv[2]));
	srand((unsigned)atoi(argv[5]));
	const long steps = atol(argv[4]);
	int last = g.scene.id;
	static int prev[4096]; long died = 0; int killed_ids[64]; int nk = 0;
	unsigned keys = 0;
	float maxx = 0;
	long idle = 0;
	printf("start scene %d g26=%d (%d events)\n", last, g.global[26], g.scene.total);
	for (long i = 0; i < steps; i++) {
		if (getenv("WALKFIGHT")) { keys = K_RIGHT; if ((i / 5) % 3 == 0) keys |= K_B3; if ((i / 40) % 5 == 4) keys |= K_B4; }
		else if (i % 15 == 0) {
			keys = K_RIGHT;
			if (rand() % 5 == 0) keys = K_LEFT;
			if (rand() % 3 == 0) keys |= K_B4;
			if (rand() % 2 == 0) keys |= K_B3;
			if (rand() % 8 == 0) keys |= K_UP;
			if (rand() % 12 == 0) keys |= K_DOWN;
			if (rand() % 25 == 0) keys = K_B1;
		}
		if (getenv("HIDE")) { char *c = strdup(getenv("HIDE")); for (char *t = strtok(c, ","); t; t = strtok(NULL, ",")) zg_seti(&g, atoi(t), R_DRAWFN, ZG_DRAW_NONE); free(c); }
		int shoot = 0;
		if (getenv("SHOTS")) { char *c = strdup(getenv("SHOTS")); for (char *t = strtok(c, ","); t; t = strtok(NULL, ",")) if (atol(t) == i) shoot = 1; free(c); }
		zg_game_step(&g, keys, (shoot || i % 600 == 0) ? &scr : NULL);
		if (shoot) { char name[256]; snprintf(name, sizeof(name), "%s/sw%05ld.ppm", getenv("SHOTDIR") ? getenv("SHOTDIR") : ".", i); FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H); for (int q = 0; q < SCREEN_W * SCREEN_H; q++) { unsigned v = px[q]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); } fclose(f); }
		if (g.scene.id != last) { printf("step %ld: scene %d -> %d (g26=%d maxx %.0f)\n", i, last, g.scene.id, g.global[26], maxx); last = g.scene.id; }
		for (int e = g.scene.charstart; e < g.scene.total && e < 4096; e++) {
			const int st = zg_geti(&g, e, R_STATE);
			if (prev[e] == ZG_ACTIVE && st == ZG_DEAD && zg_geti(&g, e, R_KIND) == ZG_KIND_CHAR) { died++; if (nk < 64) killed_ids[nk++] = e; if (getenv("WALKFIGHT")) printf("step %ld: event %d died (script %d, hero x %.0f)\n", i, e, zg_geti(&g, e, R_SCRIPTID), zg_getf(&g, 720, R_XNPOS)); }
			if (getenv("WAKELOG") && prev[e] != ZG_ACTIVE && st == ZG_ACTIVE && zg_geti(&g, e, R_KIND) == ZG_KIND_CHAR) { static int seen[4096]; const int sid = zg_geti(&g, e, R_SCRIPTID); if (sid < 4096 && !seen[sid]++) printf("step %ld: event %d script %d woke at %.0f,%.0f (hero x %.0f)\n", i, e, sid, zg_getf(&g, e, R_XNPOS), zg_getf(&g, e, R_YNPOS), zg_getf(&g, 720, R_XNPOS)); }
			prev[e] = st;
		}
		{ static int pg[100]; static int init;
		  if (getenv("GWATCH")) { if (init) for (int k = 0; k < 100; k++) if (g.global[k] != pg[k]) printf("step %ld: g%d %d -> %d\n", i, k, pg[k], g.global[k]); for (int k = 0; k < 100; k++) pg[k] = g.global[k]; init = 1; } }
		if (getenv("FORCEID") && i == 400) {
			const int id = atoi(getenv("FORCEID"));
			zg_seti(&g, id, R_INITX, (int)zg_getf(&g, 720, R_XNPOS) + 90);
			zg_seti(&g, id, R_INITY, (int)zg_getf(&g, 720, R_YNPOS) - 10);
			zg_init_pos(&g, id);
			zg_seti(&g, id, R_STATE, ZG_ACTIVE);
			printf("step %ld: forced %d (script %d) next to the hero at %.0f,%.0f\n", i, id, zg_geti(&g, id, R_SCRIPTID), zg_getf(&g, id, R_XNPOS), zg_getf(&g, id, R_YNPOS));
		}
		if (getenv("FORCEID") && i > 400) {
			const int id = atoi(getenv("FORCEID"));
			static int last_state = -1, last_hp[64];
			const int st = zg_geti(&g, id, R_STATE);
			if (st != last_state) { printf("step %ld: enemy %d state %d (g7 %d)\n", i, id, st, g.global[7]); last_state = st; }
			for (int k = 0; k < 64; k++) { int v = zg_geti(&g, id, R_B + 4 * k); if (v != last_hp[k] && k != 2 && k != 3 && k != 0 && k != 1) { printf("step %ld: enemy b%d %d -> %d\n", i, k, last_hp[k], v); last_hp[k] = v; } }
			keys = getenv("GUARD") ? K_B2 : (i % 60 < 30) ? K_B3 : 0;
			{ static int hp = -1; if (g.global[8] != hp) { printf("step %ld: g8 (hp?) %d -> %d\n", i, hp, g.global[8]); hp = g.global[8]; } }
			zg_setf(&g, 720, R_XNPOS, zg_getf(&g, 720, R_XNPOS));
		}
		if (getenv("FIGHTID")) {
			const int id = atoi(getenv("FIGHTID"));
			static int prevb[64]; static int engaged;
			if (zg_geti(&g, id, R_STATE) == ZG_ACTIVE) {
				if (!engaged) { engaged = 1; printf("step %ld: enemy %d active at %.0f,%.0f script %d\n", i, id, zg_getf(&g, id, R_XNPOS), zg_getf(&g, id, R_YNPOS), zg_geti(&g, id, R_SCRIPTID)); }
				const float ex = zg_getf(&g, id, R_XNPOS);
				if (i % 400 == 0) { zg_setf(&g, 720, R_XNPOS, ex - 80); zg_setf(&g, 720, R_YNPOS, zg_getf(&g, id, R_YNPOS)); }
				keys = ((i / 6) % 2 ? K_B3 : 0) | (i % 400 < 8 ? K_RIGHT : 0);
				for (int k = 0; k < 64; k++) { int v = zg_geti(&g, id, R_B + 4 * k); if (v != prevb[k]) { printf("step %ld: enemy b%d %d -> %d\n", i, k, prevb[k], v); prevb[k] = v; } }
				if (zg_geti(&g, id, R_STATE) != ZG_ACTIVE) printf("step %ld: enemy left ACTIVE\n", i);
			}
		}
		if (getenv("MAPWATCH")) { static int ps[8]; const int ids[5] = { 10, 11, 12, 13, 49 };
			for (int k = 0; k < 5; k++) { int st = zg_geti(&g, ids[k], R_STATE); if (st != ps[k]) { printf("step %ld: map event %d state %d -> %d (current event %d script %d)\n", i, ids[k], ps[k], st, g.current, zg_geti(&g, g.current, R_SCRIPTID)); ps[k] = st; } } }
		float x = zg_getf(&g, 720, R_XNPOS);
		if (zg_geti(&g, 720, R_STATE) == ZG_ACTIVE && x > maxx && x < 1e7f) maxx = x;
		if (x > 1e8f || x < -1e8f) { printf("hero position broken at step %ld: %g\n", i, x); return 1; }
		(void)idle;
	}
	printf("done %ld steps in scene %d: hero x %.0f (furthest %.0f) state %d hp-ish g=%d,%d\n", steps, g.scene.id,
	       zg_getf(&g, 720, R_XNPOS), maxx, zg_geti(&g, 720, R_STATE), g.global[3], g.global[9]);
	printf("characters that went ACTIVE -> DEAD: %ld (first ids:", died); for (int k = 0; k < nk && k < 20; k++) printf(" %d", killed_ids[k]); printf(")\n");
	for (int k = 0; k < 100; k++) if (g.global[k]) printf("g%d=%d ", k, g.global[k]);
	printf("\n");
	return 0;
}
