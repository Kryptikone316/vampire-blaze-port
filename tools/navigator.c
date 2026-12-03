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
		g->global[8] = 16;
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
typedef struct { unsigned char mv, dur; } Macro;
typedef struct { unsigned key; Snap *snap; int parent; Macro m[3]; int nm; int visits, block; long depth; } Cell;
static Cell *cells; static int ncells, cells_cap;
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
	table[-1 - slot] = ncells;
	return ncells++;
}

/* ---------------------------------------------------------------- one stage */
static const unsigned moves[] = {
	K_RIGHT, K_LEFT, K_UP, K_DOWN, K_RIGHT | K_B4, K_LEFT | K_B4, K_B4, K_UP | K_RIGHT, K_UP | K_LEFT, K_DOWN | K_RIGHT, K_RIGHT | K_B3, K_B3, K_UP | K_B3,
	K_RIGHT | K_B4 | K_B3, K_UP | K_B4, 0
};
enum { NMOVES = sizeof(moves) / sizeof(moves[0]) };
static const unsigned char durs[] = { 6, 12, 20, 32, 48 };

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
		unsigned keys = mv;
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
				const double w = (1.0 / (1.0 + cells[i].visits)) * (0.5 + (rnd() % 100) / 100.0);
				if (w > best) { best = w; pick = i; }
			}
			cells[pick].visits++;
			snap_put(g, cells[pick].snap);
			Macro chain[3]; int nchain = 0, parent = pick, from = 0;
			const int want = 1 + (int)(rnd() % 3);
			for (int m = 0; m < want && !done; m++) {
				const unsigned mv = moves[rnd() % NMOVES];
				const unsigned char dur = durs[rnd() % (sizeof(durs) / sizeof(durs[0]))];
				chain[nchain].mv = (unsigned char)mv; chain[nchain].dur = dur; nchain++;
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

int main(int argc, char **argv)
{
	static ZgGame g;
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
