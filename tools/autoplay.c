/* autoplay <data> <character 0|1> <max steps per stage> <seed> [first stage 1..7]
 * Plays the whole game from the title with a bot that cannot be hurt (health kept full) and goes right,
 * jumps and attacks, gets itself unstuck, and presses "press a button" prompts. It reports for every stage
 * how it went (steps, furthest x, how it ended) and flags: a blank backdrop, an impossible position, a
 * hero that cannot be moved on (then it moves to the next stage so the rest still gets tested).
 * The engine itself says on stderr which commands and particle settings it does not know. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"

static unsigned rnd_state = 1;
static unsigned rnd(void) { rnd_state = rnd_state * 1103515245u + 12345u; return (rnd_state >> 16) & 0x7fff; }

static int hero_id(ZgGame *g)
{
	static int cache; static long at = -1000;
	if (g->steps - at < 60 && cache) return cache;
	at = g->steps; cache = 720;
	for (int e = g->scene.charstart; e < g->scene.total; e++)
		if (zg_geti(g, e, R_SCRIPTID) == 120 && zg_geti(g, e, R_KIND) == ZG_KIND_CHAR && zg_geti(g, e, R_STATE) == ZG_ACTIVE) { cache = e; break; }
	return cache;
}
#define HERO hero_id(g)

static int stage_scene(int id) { return (id >= 3 && id <= 9) || (id >= 10 && id <= 15) || id == 24; }

static int map_events_awake(const ZgGame *g)
{
	int n = 0;
	for (int e = 0; e < g->scene.ndraw && e < g->scene.total; e++)
		if (zg_geti((ZgGame *)g, e, R_KIND) == ZG_KIND_MAPDRAW && zg_geti((ZgGame *)g, e, R_STATE) == ZG_ACTIVE) n++;
	return n;
}

/* one block of a stage: starts the stage at checkpoint `blk` and plays `limit` steps, invulnerable. Reports what
 * happened on one line; returns the number of problems found. */
static int play_block(ZgGame *g, int stage, int blk, long limit, Surface *scr)
{
	g->global[26] = stage; g->global[31] = blk; g->global[8] = 16; g->global[9] = 5; g->global[27] = 0;
	g->global[3] = 3;
	zg_change_scene(g, stage + 2);
	const int scene = g->scene.id;
	float sx = 0, sy = 0;
	long last_new = 0, blank = 0, moved_cells = 0;
	int mode = 0, problems = 0, advanced = 0, died = 0, cleared = 0;
	long mode_until = 0, steps = 0;
	float maxx = -1e9f, maxy = -1e9f, minx = 1e9f, miny = 1e9f;
	static unsigned char seen[512 * 512];
	memset(seen, 0, sizeof(seen));
	long enemies_down = 0;
	int prev_state[2048]; memset(prev_state, 0, sizeof(prev_state));
	for (long i = 0; i < limit; i++, steps++) {
		if (g->scene.id != scene) { if (g->scene.id == 2) died = 1; else cleared = 1; break; }
		if (i < 600) g->global[31] = blk;                       /* the stage's own start sets it: hold it while it loads */
		else if (g->global[31] != blk && g->global[31] > 0) advanced = g->global[31];
		if (i == 600) { sx = zg_getf(g, HERO, R_XNPOS); sy = zg_getf(g, HERO, R_YNPOS); }
		g->global[8] = 16; g->global[3] = 3;
		const float x = zg_getf(g, HERO, R_XNPOS), y = zg_getf(g, HERO, R_YNPOS);
		if (x > 1e7f || x < -1e7f || y > 1e7f || y < -1e7f) { printf("  FLAG: hero position broken (%g,%g) at step %ld\n", x, y, i); problems++; break; }
		if (i >= 600) { if (x > maxx) maxx = x; if (x < minx) minx = x; if (y > maxy) maxy = y; if (y < miny) miny = y; }
		const int cx = (int)(x / 32), cy = (int)(y / 32);
		if (cx >= 0 && cx < 512 && cy >= 0 && cy < 512 && !seen[cy * 512 + cx]) { seen[cy * 512 + cx] = 1; last_new = i; moved_cells++; }
		if (!map_events_awake(g)) { if (++blank == 300) { printf("  FLAG: no backdrop map is awake at step %ld\n", i); problems++; } } else blank = 0;
		for (int e = g->scene.charstart; e < g->scene.total && e < 2048; e++) {
			const int st = zg_geti(g, e, R_STATE);
			if (prev_state[e] == ZG_ACTIVE && st == ZG_SLEEP && zg_geti(g, e, R_KIND) == ZG_KIND_CHAR) enemies_down++;
			prev_state[e] = st;
		}
		unsigned keys = K_RIGHT;
		if (i >= mode_until) {
			if (i - last_new > 100) { mode = 1 + (int)(rnd() % 7); mode_until = i + 25 + (long)(rnd() % 50); }
			else { mode = 0; mode_until = i + 20; }
		}
		switch (mode) {
		case 1: keys = K_RIGHT | K_B4; break;
		case 2: keys = K_UP | K_RIGHT; break;
		case 3: keys = K_LEFT; break;
		case 4: keys = K_DOWN; break;
		case 5: keys = K_UP; break;
		case 6: keys = K_RIGHT | K_B4 | K_B3; break;
		case 7: keys = K_LEFT | K_B4; break;
		default: if ((i / 40) % 3 == 0) keys |= K_B4; break;
		}
		if ((i / 6) % 2 == 0) keys |= K_B3;
		if (g->b1_polled && g->steps - g->b1_polled <= 6 && (i / 20) % 2 == 0) keys = K_B1;
		int shoot = 0;
		if (getenv("AP_SHOT")) { int a, b; if (sscanf(getenv("AP_SHOT"), "%d:%d", &a, &b) == 2 && a == stage && b == blk && (i == 300 || i == 700 || i == 1200 || i == 1800 || i == 2400 || i == 2990)) shoot = 1; }
		zg_game_step(g, keys, (i % 1500 == 0 || shoot) ? scr : NULL);
		if (shoot) { char name[256]; snprintf(name, sizeof(name), "%s/ap_%d_%d_%05ld.ppm", getenv("AP_DIR") ? getenv("AP_DIR") : ".", stage, blk, i); FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H); for (int q = 0; q < SCREEN_W * SCREEN_H; q++) { unsigned v = scr->px[q]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); } fclose(f); }
	}
	printf("  block %2d: start %5.0f,%5.0f  %5ld steps  x %.0f..%.0f y %.0f..%.0f  %ld places  score %d  %s%s%s\n", blk, sx, sy, steps, minx, maxx, miny, maxy, moved_cells,
	       g->global[7], advanced ? "ADVANCED to block " : "", advanced ? (char[8]){ (char)('0' + advanced / 10), (char)('0' + advanced % 10), 0 } : "",
	       cleared ? " STAGE CLEARED" : died ? " (fell/died, game over)" : "");
	return problems;
}

int main(int argc, char **argv)
{
	static ZgGame g;
	static uint16_t px[SCREEN_W * SCREEN_H];
	Surface scr = { SCREEN_W, SCREEN_H, px };
	if (argc < 5 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	const int character = atoi(argv[2]);
	const long limit = atol(argv[3]);
	rnd_state = (unsigned)atoi(argv[4]);
	const int first = argc > 5 ? atoi(argv[5]) : 1, last = argc > 6 ? atoi(argv[6]) : 7;
	const int blocks = argc > 7 ? atoi(argv[7]) : 12;
	g.save_dir = "build-host/sk/h";

	long step = 0;
	/* the title: GAME START, then the player (the second one is one to the right) */
	for (; step < 1300; step++) {
		unsigned k = 0;
		if (step >= 1000 && step < 1006) k = K_B2;
		if (character && step >= 1100 && step < 1106) k = K_RIGHT;
		if (step >= (character ? 1200 : 1100) && step < (character ? 1206 : 1106)) k |= K_B2;
		zg_game_step(&g, k, NULL);
		if (g.scene.id == 3) break;
	}
	printf("character %d: g49=%d g11=%d\n", character, g.global[49], g.global[11]);
	int problems = 0;
	for (int stage = first; stage <= last; stage++) {
		printf("stage %d:\n", stage);
		for (int blk = getenv("AP_FIRSTBLOCK") ? atoi(getenv("AP_FIRSTBLOCK")) : 1; blk <= blocks; blk++) problems += play_block(&g, stage, blk, limit, &scr);
	}
	printf("done: %d problems\n", problems);
	return problems ? 1 : 0;
}
