/* navigator <data> <character 0|1> <out replay file> <seed> [first stage] [last stage] [macros per stage]
 *   or: navigator <data> --replay <replay file>
 *
 * Plays the game from the title and clears the stages, with a bot that cannot be hurt (health, lives and time are
 * topped up every step). It keeps an archive of saved game states, one for every place (32-pixel cell and checkpoint
 * block) the hero has stood on, and keeps expanding from the most advanced and least visited ones with short random
 * moves, until the stage is cleared (the game goes on to another scene). The buttons of the winning way are written
 * to the replay file, one byte a step, and --replay plays them back: the engine is deterministic, so that is the
 * end-to-end check on any machine (and on the MIPS build under QEMU).
 * It reports how every stage went and flags blank backdrops, impossible positions and stages it could not clear. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "PHL.h"
#include "data.h"
#include "engine.h"

/* ---------------------------------------------------------------- helpers */
static unsigned rnd_state = 1;
static unsigned rnd(void) { rnd_state = rnd_state * 1103515245u + 12345u; return (rnd_state >> 16) & 0x7fff; }

static int stage_scene(int id) { return (id >= 3 && id <= 9) || (id >= 10 && id <= 15) || id == 24; }

static int hero_id(ZgGame *g)
{
	static int cache = 720;
	if (zg_geti(g, cache, R_SCRIPTID) == 120 && zg_geti(g, cache, R_STATE) == ZG_ACTIVE) return cache;
	for (int e = g->scene.charstart; e < g->scene.total; e++)
		if (zg_geti(g, e, R_SCRIPTID) == 120 && zg_geti(g, e, R_KIND) == ZG_KIND_CHAR && zg_geti(g, e, R_STATE) == ZG_ACTIVE) return cache = e;
	return cache;
}

static unsigned char *timeline;      /* the buttons of every step of the main way */
static long tl_len, tl_cap;

/* one step of the bot's world: cheats first (invulnerable, time), then the game */
static void world_step(ZgGame *g, unsigned keys, int record)
{
	if (stage_scene(g->scene.id)) {
		if (g->global[8] > 0) g->global[8] = 16;     /* not while dying: a fall into a pit must still end in a respawn */
		if (g->global[3] < 3) g->global[3] = 3;
		if (g->global[6] < 120) g->global[6] = 200;
	}
	if (record) {
		if (tl_len == tl_cap) { tl_cap = tl_cap ? tl_cap * 2 : 1 << 16; timeline = realloc(timeline, (size_t)tl_cap); }
		timeline[tl_len++] = (unsigned char)keys;
	}
	zg_game_step(g, keys, NULL);
}

/* ---------------------------------------------------------------- snapshots */
typedef struct {
	int32_t global[100];
	unsigned keys, key_mask_seen;
	int key_count[9], current, next_scene, save_slot, load_slot, music, fade, cur_script, weapon_change, paused;
	long weapon_changes, b1_polled, steps;
	uint32_t rng, fx_rng;
	ZgMessage *msg;
	int n;
	uint32_t *idx;
	int32_t *val;
} Snap;

static int32_t *base;       /* the objects and particle arrays as they were when the stage's search began */
static long words;          /* the objects' words */
static long all_words;      /* those and the particles' */
static int32_t *scratch;

/* one buffer with every object's record and every particle array */
static void gather(const ZgGame *g, int32_t *out)
{
	memcpy(out, g->obj, (size_t)words * 4);
	long at = words;
	for (int ev = 0; ev < ZG_MAX_DRAWS; ev++) {
		const size_t b = zg_particles_bytes(g, ev);
		if (!b) continue;
		memcpy(out + at, g->particles[ev], b);
		at += (long)(b / 4);
	}
}

static void scatter(ZgGame *g, const int32_t *in)
{
	memcpy(g->obj, in, (size_t)words * 4);
	long at = words;
	for (int ev = 0; ev < ZG_MAX_DRAWS; ev++) {
		const size_t b = zg_particles_bytes(g, ev);
		if (!b) continue;
		memcpy(g->particles[ev], in + at, b);
		at += (long)(b / 4);
	}
}

static long count_words(const ZgGame *g)
{
	long w = (long)g->scene.total * ZG_WORDS;
	for (int ev = 0; ev < ZG_MAX_DRAWS; ev++) w += (long)(zg_particles_bytes(g, ev) / 4);
	return w;
}

static Snap *snap_take(const ZgGame *g)
{
	Snap *s = calloc(1, sizeof(*s));
	memcpy(s->global, g->global, sizeof(s->global));
	s->keys = g->keys; s->key_mask_seen = g->key_mask_seen; memcpy(s->key_count, g->key_count, sizeof(s->key_count));
	s->current = g->current; s->next_scene = g->next_scene; s->save_slot = g->save_slot; s->load_slot = g->load_slot;
	s->music = g->music; s->fade = g->fade; s->cur_script = g->cur_script; s->weapon_change = g->weapon_change; s->paused = g->paused;
	s->weapon_changes = g->weapon_changes; s->b1_polled = g->b1_polled; s->steps = g->steps; s->rng = g->rng; s->fx_rng = g->fx_rng;
	if (g->msg.open) { s->msg = malloc(sizeof(ZgMessage)); *s->msg = g->msg; }
	gather(g, scratch);
	const int32_t *o = scratch;
	int n = 0;
	for (long i = 0; i < all_words; i++) if (o[i] != base[i]) n++;
	s->n = n; s->idx = malloc((size_t)n * 4 + 4); s->val = malloc((size_t)n * 4 + 4);
	n = 0;
	for (long i = 0; i < all_words; i++) if (o[i] != base[i]) { s->idx[n] = (uint32_t)i; s->val[n] = o[i]; n++; }
	return s;
}

static void snap_put(ZgGame *g, const Snap *s)
{
	memcpy(g->global, s->global, sizeof(g->global));
	g->keys = s->keys; g->key_mask_seen = s->key_mask_seen; memcpy(g->key_count, s->key_count, sizeof(g->key_count));
	g->current = s->current; g->next_scene = s->next_scene; g->save_slot = s->save_slot; g->load_slot = s->load_slot;
	g->music = s->music; g->fade = s->fade; g->cur_script = s->cur_script; g->weapon_change = s->weapon_change; g->paused = s->paused;
	g->weapon_changes = s->weapon_changes; g->b1_polled = s->b1_polled; g->steps = s->steps; g->rng = s->rng; g->fx_rng = s->fx_rng;
	if (s->msg) g->msg = *s->msg; else g->msg.open = 0;
	memcpy(scratch, base, (size_t)all_words * 4);
	for (int i = 0; i < s->n; i++) scratch[s->idx[i]] = s->val[i];
	scatter(g, scratch);
	g->naudio = 0;
}

/* ---------------------------------------------------------------- the archive */
typedef struct { unsigned short mv; unsigned char dur; } Macro;
typedef struct { unsigned key; Snap *snap; int parent; Macro m[3]; int nm; int visits, block; long depth; float near_warp; } Cell;
static Cell *cells; static int ncells, cells_cap;
static float warp_x[64], warp_y[64]; static int warp_id[64], nwarps;      /* the stage's doors and stair tops (scripts 172, 173, 174): where the way on is */

static void find_warps(ZgGame *g)
{
	nwarps = 0;
	for (int e = g->scene.charstart; e < g->scene.total && nwarps < 64; e++) {
		const int sid = zg_geti(g, e, R_SCRIPTID);
		if (zg_geti(g, e, R_KIND) == ZG_KIND_CHAR && (sid == 172 || sid == 173 || sid == 174)) { warp_x[nwarps] = zg_getf(g, e, R_XNPOS); warp_y[nwarps] = zg_getf(g, e, R_YNPOS); warp_id[nwarps] = e; nwarps++; }
	}
}
static int *table; static int table_size;

static unsigned cell_key(ZgGame *g)
{
	const int h = hero_id(g);
	const int cx = (int)(zg_getf(g, h, R_XNPOS) / 32.0f), cy = (int)(zg_getf(g, h, R_YNPOS) / 32.0f);
	return ((unsigned)(cx + 64) & 0x3ff) | (((unsigned)(cy + 64) & 0x7ff) << 10) | ((unsigned)(g->global[31] & 31) << 21)
	       | ((unsigned)(zg_geti(g, h, R_B + 41 * 4) & 1) << 26);      /* in the air or not */
}

static int cell_find(unsigned key)
{
	unsigned h = (key * 2654435761u) % (unsigned)table_size;
	while (table[h] >= 0) { if (cells[table[h]].key == key) return table[h]; h = (h + 1) % (unsigned)table_size; }
	return -1 - (int)h;      /* where it would go */
}

static void archive_reset(void)
{
	for (int i = 0; i < ncells; i++) { free(cells[i].snap->idx); free(cells[i].snap->val); free(cells[i].snap->msg); free(cells[i].snap); }
	ncells = 0;
	if (!table) { table_size = 1 << 17; table = malloc((size_t)table_size * sizeof(int)); cells_cap = 20000; cells = malloc((size_t)cells_cap * sizeof(Cell)); }
	for (int i = 0; i < table_size; i++) table[i] = -1;
}

static int archive_add(ZgGame *g, unsigned key, int parent, const Macro *m, int nm)
{
	if (ncells >= cells_cap) return -1;
	const int slot = cell_find(key);
	if (slot >= 0) return -1;
	Cell *c = &cells[ncells];
	c->key = key; c->snap = snap_take(g); c->parent = parent; c->nm = nm; for (int i = 0; i < nm; i++) c->m[i] = m[i]; c->visits = 0; c->block = g->global[31];
	c->depth = 0;
	{ const int hh = hero_id(g); const float hx = zg_getf(g, hh, R_XNPOS), hy = zg_getf(g, hh, R_YNPOS); float best = 1e9f; for (int i = 0; i < nwarps; i++) { if (zg_geti(g, warp_id[i], R_STATE) == ZG_ACTIVE) continue; const float dx = warp_x[i] - hx, dy = warp_y[i] - hy; const float d = sqrtf(dx * dx + dy * dy); if (d < best) best = d; } c->near_warp = best; }
	table[-1 - slot] = ncells;
	return ncells++;
}

/* ---------------------------------------------------------------- one stage */
static const unsigned moves[] = {
	K_RIGHT, K_LEFT, K_UP, K_DOWN, K_RIGHT | K_B4, K_LEFT | K_B4, K_B4, K_UP | K_RIGHT, K_UP | K_LEFT, K_DOWN | K_RIGHT, K_RIGHT | K_B3, K_B3, K_UP | K_B3,
	K_RIGHT | K_B4 | K_B3, K_UP | K_B4, 0,
	K_DOWN | K_B4, K_DOWN | K_B4 | K_RIGHT, K_DOWN | K_B4 | K_LEFT, K_DOWN | K_LEFT, K_DOWN | K_B3, K_LEFT | K_B3, K_UP | K_B4 | K_RIGHT
};
enum { NPLAIN = sizeof(moves) / sizeof(moves[0]) };
static const unsigned char durs[] = { 6, 12, 20, 32, 48 };
enum { CHASE = 0x100, CHASE_JUMP = 0x101, CHASE_JUMP_ONLY = 0x102, CHASE_UP = 0x103, RUN_UP_R = 0x104, RUN_UP_L = 0x105, RUN_DOWN_R = 0x106, RUN_DOWN_L = 0x107, NSPECIAL = 8 };

/* the keys of a special move now: toward the nearest object that is not the hero's own and hit it */
static unsigned special_keys(ZgGame *g, unsigned mv, int step)
{
	const int h = hero_id(g);
	if (mv >= RUN_UP_R) {
		/* walk the way until blocked (x unchanged for 8 steps), then hold up or down for the rest */
		static float lastx; static int still, phase;
		if (step == 0) { lastx = -1e9f; still = 0; phase = 0; }
		const float x = zg_getf(g, h, R_XNPOS);
		const int right = mv == RUN_UP_R || mv == RUN_DOWN_R;
		if (!phase) {
			if (x == lastx) still++; else still = 0;
			lastx = x;
			if (still >= 8) phase = 1;
			return right ? K_RIGHT : K_LEFT;
		}
		return (mv == RUN_UP_R || mv == RUN_UP_L) ? K_UP : K_DOWN;
	}
	const float hx = zg_getf(g, h, R_XNPOS), hy = zg_getf(g, h, R_YNPOS);
	float best = 1e9f; int bx = 0, by = 0, found = 0;
	for (int e = g->scene.charstart; e < g->scene.total; e++) {
		if (e == h || zg_geti(g, e, R_STATE) != ZG_ACTIVE || zg_geti(g, e, R_KIND) != ZG_KIND_CHAR) continue;
		if (zg_geti(g, e, 0x13c) == 0 && zg_geti(g, e, 0x140) == 0) continue;     /* nothing to hit */
		const float dx = zg_getf(g, e, R_XNPOS) - hx, dy = zg_getf(g, e, R_YNPOS) - hy;
		const float d = dx * dx + dy * dy;
		if (d < 24 * 24 || d > 500.0f * 500.0f) continue;                                 /* the hero's own boxes, and far things */
		if (d < best) { best = d; bx = dx > 0 ? 1 : -1; by = dy < -40 ? -1 : dy > 40 ? 1 : 0; found = 1; }
	}
	unsigned k = 0;
	if (found) k |= bx > 0 ? K_RIGHT : K_LEFT;
	else k |= K_RIGHT;
	if (mv == CHASE || mv == CHASE_JUMP || mv == CHASE_UP) k |= ((step / 4) % 2 == 0) ? K_B3 : 0;
	if (mv == CHASE_JUMP || mv == CHASE_JUMP_ONLY) k |= ((step / 24) % 2 == 0) ? K_B4 : 0;
	if (mv == CHASE_UP || (found && by < 0 && mv == CHASE)) k |= K_UP;
	return k;
}

/* the cells from the root to cell c, in order */
static int path_of(int c, int *out)
{
	int n = 0, stack[30000];
	for (; c >= 0 && n < 30000; c = cells[c].parent) stack[n++] = c;
	for (int i = 0; i < n; i++) out[i] = stack[n - 1 - i];
	return n;
}

/* one macro: the keys held for `dur` steps (a prompt that waits for button 1 gets it); returns 1 if the scene changed */
static int run_macro(ZgGame *g, unsigned mv, int dur, int record, int scene, int *used)
{
	for (int s = 0; s < dur; s++) {
		unsigned keys = mv >= CHASE ? special_keys(g, mv, s) : mv;
		if (g->b1_polled && g->steps - g->b1_polled <= 6 && (s / 3) % 2 == 0) keys = K_B1;
		world_step(g, keys, record);
		if (used) (*used)++;
		if (g->scene.id != scene) return 1;
	}
	return 0;
}

/* the stage's way, block by block. Returns 1 when the scene changed (cleared), 0 when a block could not be passed, -1 on a flag */
static int explore_stage(ZgGame *g, int stage, long max_macros, int *best_block, long *sim_steps)
{
	const int scene = g->scene.id;
	words = (long)g->scene.total * ZG_WORDS;
	all_words = count_words(g);
	base = realloc(base, (size_t)all_words * 4);
	scratch = realloc(scratch, (size_t)all_words * 4);
	*best_block = g->global[31];
	find_warps(g);
	for (;;) {
		gather(g, base);
		archive_reset();
		archive_add(g, cell_key(g), -1, NULL, 0);
		const int block = g->global[31];
		long macros = 0;
		if (g->global[31] > *best_block) *best_block = g->global[31];
		const clock_t t0 = clock();
		int done = 0, advanced = 0, stuck_msg = 0;
		while (macros < max_macros && !done) {
			int pick = -1; double best = -1;
			for (int tries = 0; tries < 24; tries++) {
				const int i = (int)(rnd() % (unsigned)ncells);
				const double w = (1.0 / (1.0 + cells[i].visits)) * (0.5 + (rnd() % 100) / 100.0) * (1.0 + 3.0 * 300.0 / (300.0 + cells[i].near_warp));
				if (w > best) { best = w; pick = i; }
			}
			cells[pick].visits++;
			snap_put(g, cells[pick].snap);
			Macro chain[3]; int nchain = 0, parent = pick, from = 0;
			const int want = 1 + (int)(rnd() % 3);
			for (int m = 0; m < want && !done; m++) {
				const unsigned r = rnd() % (NPLAIN + 12);
				const unsigned mv = r < NPLAIN ? moves[r] : CHASE + (r - NPLAIN) % NSPECIAL;
				static const unsigned char long_durs[] = { 90, 140, 200, 250 };
				const unsigned char dur = mv >= RUN_UP_R ? long_durs[rnd() % 4] : durs[rnd() % (sizeof(durs) / sizeof(durs[0]))];
				chain[nchain].mv = (unsigned short)mv; chain[nchain].dur = dur; nchain++;
				const int left = run_macro(g, mv, dur, 0, scene, (int *)sim_steps);
				macros++;
				if (left) { done = 1; break; }
				const int h = hero_id(g);
				const float x = zg_getf(g, h, R_XNPOS), y = zg_getf(g, h, R_YNPOS);
				if (x > 1e7f || x < -1e7f || y > 1e7f || y < -1e7f) { printf("  FLAG: hero position broken (%g,%g)\n", x, y); return -1; }
				if (g->global[31] > *best_block) { advanced = g->global[31]; done = 1; break; }
				const int added = archive_add(g, cell_key(g), parent, chain + from, nchain - from);
				if (added >= 0) { parent = added; from = nchain; }
			}
			if (done) {
				/* the way: from the root, the picked cell's macros, then this chain, recorded */
				int path[30000];
				const int n = path_of(pick, path);
				snap_put(g, cells[path[0]].snap);
				for (int i = 1; i < n; i++) for (int j = 0; j < cells[path[i]].nm; j++) run_macro(g, cells[path[i]].m[j].mv, cells[path[i]].m[j].dur, 1, scene, NULL);
				int out = 0;
				for (int i = 0; i < nchain && !out; i++) out = run_macro(g, chain[i].mv, chain[i].dur, 1, scene, NULL);
				if (out || g->scene.id != scene) return 1;
				if (advanced && g->global[31] != advanced) printf("  MISMATCH: search saw block %d, replay ended at block %d (hero %.0f,%.0f)\n", advanced, g->global[31], zg_getf(g, hero_id(g), R_XNPOS), zg_getf(g, hero_id(g), R_YNPOS));
				if (advanced) { *best_block = advanced; printf("  block %d passed (%ld macros, %d cells, %.0f s), timeline %ld steps\n", block, macros, ncells, (double)(clock() - t0) / CLOCKS_PER_SEC, tl_len); }
				break;
			}
			if (getenv("NAV_VERBOSE") && (macros & 4095) == 0) { if (!stuck_msg) stuck_msg = 1; printf("    block %d: %ld macros, %d cells, %.0f s\n", block, macros, ncells, (double)(clock() - t0) / CLOCKS_PER_SEC); }
		}
		if (!advanced) {
			/* the hero's range in this block, for the report */
			float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
			for (int i = 0; i < ncells; i++) { unsigned k = cells[i].key; float cx = (float)((int)(k & 0x3ff) - 64) * 32, cy = (float)((int)((k >> 10) & 0x7ff) - 64) * 32; if (cx < x0) x0 = cx; if (cx > x1) x1 = cx; if (cy < y0) y0 = cy; if (cy > y1) y1 = cy; }
			printf("  stuck in block %d after %ld macros, %d cells, x %.0f..%.0f y %.0f..%.0f\n", block, macros, ncells, x0, x1, y0, y1);
			if (getenv("NAV_NEAR")) {
				for (int w = 0; w < nwarps; w++) {
					float best = 1e9f; int bi = -1;
					for (int i = 0; i < ncells; i++) {
						snap_put(g, cells[i].snap);
						const int hh = hero_id(g);
						const float dx = warp_x[w] - zg_getf(g, hh, R_XNPOS), dy = warp_y[w] - zg_getf(g, hh, R_YNPOS);
						const float d = sqrtf(dx * dx + dy * dy);
						if (d < best) { best = d; bi = i; }
					}
					printf("    warp %d (script %d) at %.0f,%.0f: nearest hero cell %.0f px away\n", warp_id[w], zg_geti(g, warp_id[w], R_SCRIPTID), warp_x[w], warp_y[w], best);
					(void)bi;
				}
			}
			if (getenv("NAV_CLOSEST")) {
				int ci = 0;
				for (int i = 1; i < ncells; i++) if (cells[i].near_warp < cells[ci].near_warp) ci = i;
				snap_put(g, cells[ci].snap);
				static uint16_t px2[SCREEN_W * SCREEN_H]; Surface scr2 = { SCREEN_W, SCREEN_H, px2 };
				zg_game_step(g, 0, &scr2);
				printf("    closest to a warp object: cell %d, %.0f px away, hero %.0f,%.0f\n", ci, cells[ci].near_warp, zg_getf(g, hero_id(g), R_XNPOS), zg_getf(g, hero_id(g), R_YNPOS));
				char name[300]; snprintf(name, sizeof(name), "%s/closest_%d_%d.ppm", getenv("NAV_CLOSEST"), stage, block);
				FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
				for (int q = 0; q < SCREEN_W * SCREEN_H; q++) { unsigned v = px2[q]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); }
				fclose(f);
			}
			if (getenv("NAV_WARPS")) {
				snap_put(g, cells[0].snap);
				for (int e = g->scene.charstart; e < g->scene.total; e++) {
					const int sid = zg_geti(g, e, R_SCRIPTID);
					if (sid == 172 || sid == 173 || sid == 174 || sid == 163)
						printf("    warp object %d script %d state %d at %.0f,%.0f init %d,%d\n", e, sid, zg_geti(g, e, R_STATE), zg_getf(g, e, R_XNPOS), zg_getf(g, e, R_YNPOS), zg_geti(g, e, R_INITX), zg_geti(g, e, R_INITY));
				}
			}
			if (getenv("NAV_STAIRS")) {
				int on = 0, hist[8] = { 0 };
				for (int i = 0; i < ncells; i++) {
					snap_put(g, cells[i].snap);
					const int b = zg_geti(g, hero_id(g), R_B + 41 * 4);
					if (b >= 0 && b < 8) hist[b]++;
					if (b == 2) { on++; if (on <= 6) printf("    on stairs: hero %.0f,%.0f\n", zg_getf(g, hero_id(g), R_XNPOS), zg_getf(g, hero_id(g), R_YNPOS)); }
				}
				printf("    hero b41 values over the cells: 0:%d 1:%d 2:%d 3:%d 4:%d\n", hist[0], hist[1], hist[2], hist[3], hist[4]);
			}
			if (getenv("NAV_MAPDUMP")) {
				/* the obstacle map (map event 13 here), solid tiles grey, the places the bot has been in this block red */
				TileMap *m = zg_event_map(g, 13);
				if (m) {
					const int sc = 3;
					unsigned char *img = calloc((size_t)m->w * sc * m->h * sc, 3);
					for (int ty = 0; ty < m->h; ty++) for (int tx = 0; tx < m->w; tx++) {
						const int id = m->cells[ty * m->w + tx];
						const int solid = id != 0 && m->tiles[id].kind != 0;
						for (int yy = 0; yy < sc; yy++) for (int xx = 0; xx < sc; xx++) {
							unsigned char *p = img + (((size_t)(ty * sc + yy)) * m->w * sc + tx * sc + xx) * 3;
							p[0] = p[1] = p[2] = solid ? 150 : (id ? 60 : 20);
						}
					}
					for (int i = 0; i < ncells; i++) {
						const unsigned k = cells[i].key; const int cx = (int)(k & 0x3ff) - 64, cy = (int)((k >> 10) & 0x7ff) - 64;
						if (cx < 0 || cy < 0 || cx >= m->w || cy >= m->h) continue;
						unsigned char *p = img + (((size_t)(cy * sc + 1)) * m->w * sc + cx * sc + 1) * 3; p[0] = 255; p[1] = 40; p[2] = 40;
					}
					char name[300]; snprintf(name, sizeof(name), "%s/map_%d_%d.ppm", getenv("NAV_MAPDUMP"), stage, block);
					FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", m->w * sc, m->h * sc); fwrite(img, 3, (size_t)m->w * sc * m->h * sc, f); fclose(f);
					free(img);
					printf("    map %dx%d tiles written to %s\n", m->w, m->h, name);
				}
			}
			if (getenv("NAV_DUMP")) {
				static uint16_t px[SCREEN_W * SCREEN_H]; Surface scr = { SCREEN_W, SCREEN_H, px };
				for (int k = 0; k < 8; k++) {
					const int ci = k == 0 ? 0 : (int)(rnd() % (unsigned)ncells);
					snap_put(g, cells[ci].snap);
					zg_game_step(g, 0, &scr);
					char name[300]; snprintf(name, sizeof(name), "%s/stuck_%d_%d_%d.ppm", getenv("NAV_DUMP"), stage, block, k);
					FILE *f = fopen(name, "wb"); fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
					for (int q = 0; q < SCREEN_W * SCREEN_H; q++) { unsigned v = px[q]; fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f); }
					fclose(f);
					printf("    cell %d: hero %.0f,%.0f block %d\n", ci, zg_getf(g, hero_id(g), R_XNPOS), zg_getf(g, hero_id(g), R_YNPOS), g->global[31]);
				}
			}
			return 0;
		}
	}
}

/* ---------------------------------------------------------------- the game's flow */
static void title(ZgGame *g, int character)
{
	for (long step = 0; step < 1300; step++) {
		unsigned k = 0;
		if (step >= 1000 && step < 1006) k = K_B2;
		if (character && step >= 1100 && step < 1106) k = K_RIGHT;
		if (step >= (character ? 1200 : 1100) && step < (character ? 1206 : 1106)) k |= K_B2;
		world_step(g, k, 1);
		if (g->scene.id == 3) break;
	}
}

/* story, map, tally: buttons until a stage scene (or the ending) is up */
static int between(ZgGame *g, long limit)
{
	for (long i = 0; i < limit; i++) {
		if (stage_scene(g->scene.id) || g->scene.id == 25) return 1;
		unsigned k = ((i / 15) % 2 == 0) ? (((i / 30) % 2) ? K_B2 : K_B1) : 0;
		if (g->scene.id == 2) k = ((i / 15) % 2 == 0) ? K_B1 : 0;
		world_step(g, k, 1);
	}
	return stage_scene(g->scene.id) || g->scene.id == 25;
}

static int replay(const char *data, const char *file)
{
	static ZgGame g;
	FILE *f = fopen(file, "rb");
	if (!f || data_open(data) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
	unsigned char *buf = malloc((size_t)n);
	if (fread(buf, 1, (size_t)n, f) != (size_t)n) return 2;
	fclose(f);
	int last = g.scene.id; long entered = 0;
	for (long i = 0; i < n; i++) {
		world_step(&g, buf[i], 0);
		if (g.scene.id != last) { printf("step %ld: scene %d -> %d (g26=%d g7=%d)\n", i, last, g.scene.id, g.global[26], g.global[7]); last = g.scene.id; entered++; if (last == 25) break; }
	}
	printf("replay: %ld steps, ended in scene %d, %s\n", n, g.scene.id, g.scene.id == 25 ? "ENDING reached" : "ending NOT reached");
	return g.scene.id == 25 ? 0 : 1;
}

/* navigator <data> --stairprobe <stage> <block> <step>: hero put on every <step>th x of the floor he starts on, Up pressed:
 * where does he get on a staircase (hero var b41 == 2)? */
static int stairprobe(const char *data, int stage, int blk, int xstep)
{
	static ZgGame g;
	if (data_open(data) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	title(&g, 0);
	g.global[26] = stage; g.global[8] = 16; g.global[9] = 5; g.global[27] = 0; g.global[3] = 3;
	zg_change_scene(&g, stage + 2);
	for (int i = 0; i < 700; i++) { g.global[31] = blk; world_step(&g, 0, 0); }
	words = (long)g.scene.total * ZG_WORDS; all_words = count_words(&g);
	base = realloc(base, (size_t)all_words * 4); scratch = realloc(scratch, (size_t)all_words * 4);
	gather(&g, base);
	Snap *s0 = snap_take(&g);
	const int h = hero_id(&g);
	const float y0 = zg_getf(&g, h, R_YNPOS);
	printf("start hero %.0f,%.0f (block %d); trying Up from every %d px\n", zg_getf(&g, h, R_XNPOS), y0, blk, xstep);
	int run = 0, start = 0;
	for (int x = 0; x < 3200; x += xstep) {
		snap_put(&g, s0);
		zg_setf(&g, h, R_XNPOS, (float)x); zg_setf(&g, h, R_XPOS, (float)x);
		for (int i = 0; i < 15; i++) world_step(&g, 0, 0);
		int got = 0; const float yy = zg_getf(&g, h, R_YNPOS);
		for (int i = 0; i < 40; i++) { world_step(&g, K_UP, 0); if (zg_geti(&g, h, R_B + 41 * 4) == 2) { got = 1; break; } }
		if (got && !run) { run = 1; start = x; }
		if (!got && run) { printf("  Up gets on stairs from x %d..%d (floor y %.0f)\n", start, x - xstep, yy); run = 0; }
	}
	return 0;
}

/* navigator <data> --warptest <stage> <block> <x> <y> <object>: hero put at x,y with checkpoint block `block`: what becomes of the object, the block, the hero */
static int warptest(const char *data, int stage, int blk, int x, int y, int obj)
{
	static ZgGame g;
	if (data_open(data) || zg_game_start(&g, 1)) return 2;
	g.save_dir = "build-host/sk/h";
	title(&g, 0);
	g.global[26] = stage; g.global[8] = 16; g.global[9] = 5; g.global[27] = 0; g.global[3] = 3;
	zg_change_scene(&g, stage + 2);
	for (int i = 0; i < 700; i++) { g.global[31] = blk; world_step(&g, 0, 0); }
	const int h = hero_id(&g);
	zg_setf(&g, h, R_XNPOS, (float)x); zg_setf(&g, h, R_XPOS, (float)x); zg_setf(&g, h, R_YNPOS, (float)y); zg_setf(&g, h, R_YPOS, (float)y);
	for (int i = 0; i < 120; i++) {
		world_step(&g, 0, 0);
		if (i % 10 == 0) printf("  step %3d: hero %.0f,%.0f b41=%d  object %d state %d at %.0f,%.0f  g31=%d\n", i, zg_getf(&g, h, R_XNPOS), zg_getf(&g, h, R_YNPOS), zg_geti(&g, h, R_B + 41 * 4), obj, zg_geti(&g, obj, R_STATE), zg_getf(&g, obj, R_XNPOS), zg_getf(&g, obj, R_YNPOS), g.global[31]);
	}
	return 0;
}

int main(int argc, char **argv)
{
	static ZgGame g;
	if (argc >= 8 && !strcmp(argv[2], "--warptest")) return warptest(argv[1], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]), atoi(argv[7]));
	if (argc >= 6 && !strcmp(argv[2], "--stairprobe")) return stairprobe(argv[1], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	setvbuf(stdout, NULL, _IOLBF, 0);
	if (argc >= 4 && !strcmp(argv[2], "--replay")) return replay(argv[1], argv[3]);
	if (argc < 5) { fprintf(stderr, "usage: navigator <data> <character> <replay out> <seed> [first] [last] [macros]\n"); return 2; }
	if (data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	const int character = atoi(argv[2]);
	rnd_state = (unsigned)atoi(argv[4]);
	const int first = argc > 5 ? atoi(argv[5]) : 1, last = argc > 6 ? atoi(argv[6]) : 7;
	const long macros = argc > 7 ? atol(argv[7]) : 20000;
	g.save_dir = "build-host/sk/h";
	title(&g, character);
	printf("character %d: g49=%d g11=%d, stage scene %d\n", character, g.global[49], g.global[11], g.scene.id);
	if (first > 1) { g.global[26] = first; g.global[31] = 1; zg_change_scene(&g, first + 2); }
	int cleared_all = 1;
	for (int stage = first; stage <= last; stage++) {
		if (!stage_scene(g.scene.id)) { if (!between(&g, 12000)) { printf("FLAG: no stage scene came up before stage %d (scene %d)\n", stage, g.scene.id); cleared_all = 0; break; } }
		if (g.scene.id == 25) break;
		printf("stage %d (scene %d):\n", stage, g.scene.id);
		int best = 0; long sim = 0;
		const long before = tl_len;
		const int r = explore_stage(&g, stage, macros, &best, &sim);
		printf("  stage %d: %s, simulated %ld steps, way %ld steps long, best checkpoint block %d, g7=%d, now in scene %d\n", stage,
		       r == 1 ? "CLEARED" : r == 0 ? "NOT CLEARED (budget used up)" : "FLAG", sim, tl_len - before, best, g.global[7], g.scene.id);
		if (r != 1) { cleared_all = 0; break; }
	}
	if (cleared_all) between(&g, 20000);
	printf("end: scene %d, timeline %ld steps%s\n", g.scene.id, tl_len, g.scene.id == 25 ? " (ENDING)" : "");
	FILE *f = fopen(argv[3], "wb");
	if (f) { fwrite(timeline, 1, (size_t)tl_len, f); fclose(f); }
	return cleared_all ? 0 : 1;
}
