/* Vampire Blaze for the SF3500: the original game data run by our rewrite of
 * ZG-Engine. 30 pictures a second, two of the game's 1/60 s steps in each.
 * Run from the folder that holds the game archive (as the HCL port does). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>

#include "PHL.h"
#include "data.h"
#include "engine.h"
#include "debug.h"
#include "exitmenu.h"
#include "lang.h"
#include "languages.h"
#include "options.h"
#include "sound.h"

#define SCENE_TITLE 1
#define PICTURE_RATE 30
#define STEPS_PER_PICTURE 2
#define FAST_FORWARD_STEPS 6    /* steps a picture while a button is held through the stage-clear sequence */
#define WEAPON_TIPS 6          /* the weapon-panel tip is shown for this many panels, then no more */
#define START_DELAY 0          /* steps Start is held before it counts (0: at once; never while Select is down) */

/* Controls: the original's Shift (button 1) starts and pauses, Z (button 2) guards or dodges,
 * X (button 3) attacks and C (button 4) jumps. On the handheld: Start is button 1, X or Y button 2,
 * B button 3, A button 4. On the title screen A and B decide too. */
static unsigned read_keys(int scene, const ZgGame *g)
{
	unsigned k = 0;
	if (btnUp.held) k |= K_UP;
	if (btnDown.held) k |= K_DOWN;
	if (btnLeft.held) k |= K_LEFT;
	if (btnRight.held) k |= K_RIGHT;
	/* Start is also half of the Select+Start way out. It only counts once it has been held a
	 * moment (and never with Select down), so that leaving does not first pause the game. */
	static int start_pictures;
	start_pictures = btnStart.held && !btnSelect.held ? start_pictures + 1 : 0;
	if (start_pictures > START_DELAY) k |= K_B1;
	if (btnX.held || btnY.held) k |= K_B2;
	if (btnB.held) k |= K_B3;
	if (btnA.held) k |= K_B4;
	/* A and B also decide wherever the game is waiting for button 1: menus, prompts and its pause menu */
	const int deciding = g->paused || g->steps - g->b1_polled <= 6;
	if (deciding && (btnA.held || btnB.held)) k |= K_B1;
	(void)scene;
	return k;
}

/* The music volume lives in system.ini beside the game archive, written with the default on
 * the first run. */
static int start_scene = 1;     /* system.ini "scene=": where to begin (debug builds only) */

/* replaced whole, so it is never left half written */
static int g_language = ZG_ENGLISH;     /* the language chosen (kept in system.ini) */

static void write_settings(int music, int sfx, int hints, int show_fps)
{
	FILE *f = fopen("system.ini.new", "w");
	if (!f) return;
	fprintf(f, "# volumes, 0 to 100\r\nmusic=%d\r\nsfx=%d\r\n# the speed counter in the HUD: 1 shown, 0 hidden\r\nshow_fps=%d\r\n# how often the weapon-panel tip has been shown\r\nweapon_tips=%d\r\n# the language: en_US ja_JP de_DE es_ES fr_FR it_IT pl_PL pt_BR ru_RU tr_TR zh_CN\r\nlanguage=%s\r\n", music, sfx, show_fps, hints, lang_code(g_language));
	if (fclose(f) != 0 || rename("system.ini.new", "system.ini") != 0)
		fprintf(stderr, "settings: could not write system.ini\n");
}

static void read_settings(int *music, int *sfx, int *hints, int *show_fps)
{
	char line[128];
	*music = *sfx = 100;
	*hints = 0;
	*show_fps = 1;
	FILE *f = fopen("system.ini", "r");
	if (!f) { write_settings(*music, *sfx, *hints, *show_fps); return; }
	while (fgets(line, sizeof(line), f)) {
		if (!strncmp(line, "music=", 6)) *music = atoi(line + 6);
		else if (!strncmp(line, "sfx=", 4)) *sfx = atoi(line + 4);
		else if (!strncmp(line, "weapon_tips=", 12)) *hints = atoi(line + 12);
		else if (!strncmp(line, "show_fps=", 9)) *show_fps = atoi(line + 9) != 0;
		else if (!strncmp(line, "language=", 9)) {
			char code[32]; size_t k = 0;
			for (const char *c = line + 9; *c && *c != '\r' && *c != '\n' && k < sizeof(code) - 1; c++) code[k++] = *c;
			code[k] = 0;
			const int l = lang_find(code);
			if (l >= 0) g_language = l;
		}
#ifdef VB_DEBUG
		else if (!strncmp(line, "scene=", 6) && atoi(line + 6) > 0) start_scene = atoi(line + 6);
#endif
	}
	fclose(f);
	if (*music < 0) *music = 0;
	if (*music > 100) *music = 100;
	if (*sfx < 0) *sfx = 0;
	if (*sfx > 100) *sfx = 100;
}

/* What the log says every ten seconds, for judging speed on the handheld.
 * Pictures in which a scene was loaded are left out and reported on their own. */
typedef struct {
	int64_t since, cpu_since, mix_since;
	long pictures, late;
	double work_sum, work_max, send_sum;
	int particles_most, particles_at_max;
	unsigned underruns_since, dropped_since;
	/* [0] pictures on time, [1] late ones: milliseconds added up */
	struct { long n; double first, second, send, waiting; } part[2];
	long late_start;        /* late ones that already started late */
} Perf;

/* one picture's times, in nanoseconds */
typedef struct { int64_t start_delay, first, second, send, waiting; } Times;

static void perf_reset(Perf *p, int64_t now)
{
	PhlAudioStats a;
	PHL_AudioStats(&a);
	memset(p, 0, sizeof(*p));
	p->since = now;
	p->cpu_since = PHL_ProcessCpu();
	p->mix_since = a.mix_cpu_ns;
	p->underruns_since = a.underruns;
	p->dropped_since = a.dropped;
}

static void perf_report(Perf *p, int scene, int64_t now)
{
	const double wall = (double)(now - p->since);
	PhlAudioStats a;
	PHL_AudioStats(&a);
	int voices;
	long clipped;
	sound_stats(&voices, &clipped);
	if (p->pictures)
		fprintf(stderr, "perf: scene %d: %.1f pictures/s, %ld late; game+draw ms avg %.1f max %.1f, "
		        "send ms avg %.1f; processor %.0f%%; particles most %d (%d in the slowest); "
		        "sound: mixing %.1f%%, ran dry %u, dropped %u, effects at once %d, clipped %ld\n",
		        scene, p->pictures * 1e9 / wall, p->late, p->work_sum / p->pictures, p->work_max,
		        p->send_sum / p->pictures, (PHL_ProcessCpu() - p->cpu_since) * 100.0 / wall,
		        p->particles_most, p->particles_at_max, (a.mix_cpu_ns - p->mix_since) * 100.0 / wall,
		        a.underruns - p->underruns_since, a.dropped - p->dropped_since, voices, clipped);
	/* how late pictures differ from the others: which part took longer, and
	 * how long the game's thread stood waiting while it had work to do */
	if (p->part[1].n && p->part[0].n) {
		const double a = (double)p->part[1].n, b = (double)p->part[0].n;
		fprintf(stderr, "late: %ld, %ld of them already started over 3 ms late; ms late/on time: "
		        "first step %.1f/%.1f, second step with drawing %.1f/%.1f, send %.1f/%.1f, "
		        "kept waiting during the steps %.1f/%.1f\n",
		        p->part[1].n, p->late_start,
		        p->part[1].first / a, p->part[0].first / b, p->part[1].second / a, p->part[0].second / b,
		        p->part[1].send / a, p->part[0].send / b, p->part[1].waiting / a, p->part[0].waiting / b);
	}
	perf_reset(p, now);
}

/* Select on its own (a diagnostic for the tester): writes the game's state to the log and the picture to
 * dumpN.ppm, to find out what the game is waiting for when it seems stuck. */
#ifdef VB_DEBUG
/* the keys the game was given, one entry per step, newest last (shown by the dump) */
#define KEY_HISTORY 512
static unsigned key_history[KEY_HISTORY];
static long key_steps;

static void dump_state(const ZgGame *g, const Surface *screen, int n)
{
	const int hero = 720;
	fprintf(stderr, "dump %d: scene %d, step %ld\n", n, g->scene.id, g->steps);
	if (hero < g->scene.total) {
		const int32_t *h = g->obj[hero];
		fprintf(stderr, "dump hero: state %d pos %g,%g add %g,%g anim %d script %d hit %d,%d,%d,%d hitevt %d\n", h[R_STATE / 4],
		        zg_getf(g, hero, R_XNPOS), zg_getf(g, hero, R_YNPOS), zg_getf(g, hero, R_XADD), zg_getf(g, hero, R_YADD),
		        h[R_NOWANM / 4], h[R_SCRIPTID / 4], h[0x134 / 4], h[0x138 / 4], h[0x13c / 4], h[0x140 / 4], h[R_HITEVT / 4]);
		fprintf(stderr, "dump b:");
		for (int i = 0; i < 64; i++) if (h[R_B / 4 + i]) fprintf(stderr, " b%d=%d", i, h[R_B / 4 + i]);
		fprintf(stderr, "\ndump f:");
		for (int i = 0; i < 12; i++) fprintf(stderr, " f%d=%g", i, zg_getf(g, hero, R_F + 4 * i));
		fprintf(stderr, "\ndump i:");
		for (int i = 0; i < 64; i++) if (h[R_I / 4 + i]) fprintf(stderr, " i%d=%d", i, h[R_I / 4 + i]);
		fprintf(stderr, "\n");
		const float hx = zg_getf(g, hero, R_XNPOS), hy = zg_getf(g, hero, R_YNPOS);
		for (int e = g->scene.charstart; e < g->scene.total; e++) {
			if (e == hero || g->obj[e][R_STATE / 4] != ZG_ACTIVE || g->obj[e][R_KIND / 4] != ZG_KIND_CHAR) continue;
			const float dx = zg_getf(g, e, R_XNPOS) - hx, dy = zg_getf(g, e, R_YNPOS) - hy;
			if (dx > -160 && dx < 160 && dy > -160 && dy < 160)
				fprintf(stderr, "dump near %d: pos %g,%g script %d anim %d hit %d,%d,%d,%d\n", e, zg_getf(g, e, R_XNPOS), zg_getf(g, e, R_YNPOS),
				        g->obj[e][R_SCRIPTID / 4], g->obj[e][R_NOWANM / 4], g->obj[e][0x134 / 4], g->obj[e][0x138 / 4], g->obj[e][0x13c / 4], g->obj[e][0x140 / 4]);
		}
	}
	fprintf(stderr, "dump keys (steps ago : keys, up=1 right=2 down=4 left=8 start=16 guard=32 attack=64 jump=128):");
	{
		const long have = key_steps < KEY_HISTORY ? key_steps : KEY_HISTORY;
		unsigned last = ~0u;
		for (long k = have - 1; k >= 0; k--) {
			const unsigned v = key_history[(key_steps - 1 - k) % KEY_HISTORY];
			if (v != last) fprintf(stderr, " %ld:%x", k, v);
			last = v;
		}
		fprintf(stderr, "\n");
	}
	fprintf(stderr, "dump g:");
	for (int i = 0; i < 100; i++) if (g->global[i]) fprintf(stderr, " g%d=%d", i, g->global[i]);
	fprintf(stderr, "\n");
	char name[64];
	snprintf(name, sizeof(name), "dump%d.ppm", n);
	FILE *f = fopen(name, "wb");
	if (f) {
		fprintf(f, "P6\n%d %d\n255\n", screen->w, screen->h);
		for (long i = 0; i < (long)screen->w * screen->h; i++) {
			const unsigned v = screen->px[i];
			fputc((v >> 11) << 3, f); fputc(((v >> 5) & 63) << 2, f); fputc((v & 31) << 3, f);
		}
		fclose(f);
	}
}

#endif /* VB_DEBUG */


/* Said on the screen (and in the log) when the game's files are not there, or are not the ones this
 * port is made for: the player supplies them from their own Steam install, so this is the first thing
 * a new user may see. Waits for a button (or a while), then returns. */
static void say_on_screen(const char *const *lines, int seconds)
{
	if (PHL_Init() != 0) return;
	Surface screen = { SCREEN_W, SCREEN_H, PHL_Framebuffer() };
	const int64_t until = PHL_Now() + (int64_t)seconds * 1000000000LL;
	int armed = 0;                  /* a button held on arrival must be let go first */
	while (PHL_MainLoop() && PHL_Now() < until) {
		PHL_ScanInput();
		const int any = btnA.held || btnB.held || btnX.held || btnY.held || btnStart.held || btnSelect.held;
		if (!any) armed = 1;
		else if (armed) break;
		gfx_fill(&screen, 0, 0, SCREEN_W, SCREEN_H, gfx_rgb(16, 8, 24));
		gfx_fill(&screen, 14, 14, SCREEN_W - 28, 3, gfx_rgb(160, 30, 30));
		int y = 34;
		for (int i = 0; lines[i]; i++) {
			if (lines[i][0] == '#') { zg_text(&screen, 28, y, 24, gfx_rgb(255, 200, 60), lines[i] + 1); y += 40; }
			else if (lines[i][0] == '!') { lang_text(&screen, 28, y, 16, SCREEN_W - 56, gfx_rgb(120, 220, 255), lines[i] + 1); y += 24; }
			else if (!lines[i][0]) y += 12;
			else { lang_text(&screen, 28, y, 16, SCREEN_W - 56, gfx_rgb(225, 225, 225), lines[i]); y += 24; }
		}
		zg_text(&screen, 28, SCREEN_H - 40, 12, gfx_rgb(150, 150, 150), L("any.leave", "Press any button to leave."));
		PHL_Present();
		PHL_SleepUntil(PHL_Now() + 33000000);
	}
	PHL_Deinit();
}

static void where_text(char *out, size_t size)
{
	char cwd[512];
	if (getcwd(cwd, sizeof(cwd))) {
		const char *from = strstr(cwd, "/roms/");        /* on the card: from "roms/" on */
		snprintf(out, size, "%s/", from ? from + 1 : cwd);
	}
	else snprintf(out, size, "gamedata/");
}

/* The first time the game is run (and again if its files change), every picture of the player's copy is decoded once
 * and kept in cache/, in a form that loads several times faster; a progress bar is shown. Interrupting it
 * (Select + Start) is harmless: what is done stays, and the game just loads slower until it is finished. */
static void prepare_cache(void)
{
	if (!data_is_folder()) return;
	mkdir("cache", 0777);
	if (data_cache_setup("cache")) { fprintf(stderr, "cache: ready\n"); return; }
	const int n = data_cache_count();
	fprintf(stderr, "cache: none yet (or the game's files changed): making it for %d pictures\n", n);
	Surface screen = { SCREEN_W, SCREEN_H, PHL_Framebuffer() };
	const int64_t t0 = PHL_Now();
	int failed = 0, stopped = 0;
	for (int i = 0; i < n && !stopped; i++) {
		if (data_cache_bake_one(i) != 0) { failed++; fprintf(stderr, "cache: picture %d could not be made\n", i); }
		if (i % 15 == 14) fprintf(stderr, "cache: %d of %d done, %ld ms\n", i + 1, n, (long)((PHL_Now() - t0) / 1000000));
		if (i % 4 == 0 || i == n - 1) {
			PHL_ScanInput();
			if (!PHL_MainLoop() || (btnSelect.held && btnStart.held)) { stopped = 1; break; }
			gfx_fill(&screen, 0, 0, SCREEN_W, SCREEN_H, gfx_rgb(16, 8, 24));
			gfx_fill(&screen, 14, 14, SCREEN_W - 28, 3, gfx_rgb(160, 30, 30));
			zg_text(&screen, 28, 40, 24, gfx_rgb(255, 200, 60), L("cache.head", "Getting the game ready"));
			lang_text(&screen, 28, 94, 16, SCREEN_W - 56, gfx_rgb(225, 225, 225), L("cache.1", "This happens once, the first time (and again if the"));
			lang_text(&screen, 28, 118, 16, SCREEN_W - 56, gfx_rgb(225, 225, 225), L("cache.2", "game's files change). It takes about a minute."));
			lang_text(&screen, 28, 160, 16, SCREEN_W - 56, gfx_rgb(225, 225, 225), L("cache.3", "Your own game files are not changed."));
			const int bar_w = SCREEN_W - 56, done = (int)((long)bar_w * (i + 1) / n);
			gfx_fill(&screen, 26, 220, bar_w + 4, 28, gfx_rgb(200, 200, 220));
			gfx_fill(&screen, 28, 222, bar_w, 24, gfx_rgb(16, 16, 40));
			gfx_fill(&screen, 28, 222, done, 24, gfx_rgb(255, 140, 0));
			char line[64];
			snprintf(line, sizeof(line), "%d %s %d", i + 1, L("cache.of", "of"), n);
			lang_text(&screen, 28, 262, 16, SCREEN_W - 56, gfx_rgb(180, 180, 200), line);
			zg_text(&screen, 28, SCREEN_H - 40, 12, gfx_rgb(150, 150, 150), L("cache.4", "Select + Start: skip this (loads are slower then)"));
			PHL_Present();
		}
	}
	if (!stopped && data_cache_finish() != 0) fprintf(stderr, "cache: could not write the stamp\n");
	long bytes = 0; int files = 0;
	{
		DIR *d = opendir("cache");
		struct dirent *e;
		while (d && (e = readdir(d)) != NULL) {
			char full[300]; struct stat st;
			snprintf(full, sizeof(full), "cache/%s", e->d_name);
			if (stat(full, &st) == 0 && S_ISREG(st.st_mode)) { bytes += (long)st.st_size; files++; }
		}
		if (d) closedir(d);
	}
	fprintf(stderr, "cache: %d pictures, %d failed, %ld ms%s; the cache folder holds %d files, %.1f MB\n", n, failed,
	        (long)((PHL_Now() - t0) / 1000000), stopped ? " (stopped: it will be asked for again)" : "", files, bytes / 1048576.0);
}

/* Switches the language everywhere: the words, the baked glyph shapes, the words laid over the game's pictures
 * (which are made again from the files, in the new language), and the setting. */
static void apply_language(ZgGame *g, ExitMenu *exitmenu, int language)
{
	if (language < 0 || language >= ZG_LANGUAGES) return;
	g_language = language;
	lang_set(language);
	g->language = language;
	zg_scene_reload_images(&g->scene);
	exitmenu_load(exitmenu, g);
}

/* the language is known before anything else is shown (the missing-files and first-run screens speak it too) */
static void early_language(void)
{
	lang_dir(getenv("VB_LANG_DIR") ? getenv("VB_LANG_DIR") : "../lang");
	FILE *f = fopen("system.ini", "r");
	char line[128];
	while (f && fgets(line, sizeof(line), f)) {
		if (strncmp(line, "language=", 9)) continue;
		char code[32]; size_t k = 0;
		for (const char *c = line + 9; *c && *c != '\r' && *c != '\n' && k < sizeof(code) - 1; c++) code[k++] = *c;
		code[k] = 0;
		const int l = lang_find(code);
		if (l >= 0) g_language = l;
	}
	if (f) fclose(f);
	lang_set(g_language);
}

int main(int argc, char **argv)
{
	static ZgGame game;
	const char *where = argc > 1 ? argv[1] : ".";
	const char *limit = getenv("VB_PICTURES");     /* PC and emulator checks */
	long max_pictures = limit ? atol(limit) : 0;

	setvbuf(stderr, NULL, _IOLBF, 0);
	#ifdef VB_DEBUG
	fprintf(stderr, "Vampire Blaze port 1.0.0 (development build, %s %s)\n", __DATE__, __TIME__);
#else
	fprintf(stderr, "Vampire Blaze port 1.0.0 (release build, %s %s)\n", __DATE__, __TIME__);
#endif
	early_language();
	if (data_open(where) != 0) {
		char path[560];
		where_text(path, sizeof(path));
		fprintf(stderr, "cannot find the game's files in %s\n", where);
		char h1[100], l1[100], l2[100], l3[100], l4[100], l5[100], l6[100], l7[140];
		snprintf(h1, sizeof(h1), "#%s", L("miss.head", "The game's files are missing"));
		snprintf(l1, sizeof(l1), "%s", L("miss.1", "This port runs the free Steam game"));
		snprintf(l2, sizeof(l2), "%s", L("miss.2", "\"Vampire Blaze\" but does not contain it."));
		snprintf(l3, sizeof(l3), "%s", L("miss.3", "Get the game on a PC:"));
		snprintf(l4, sizeof(l4), "!  %s", L("miss.4", "steam: Vampire Blaze (free, app 4434310)"));
		snprintf(l5, sizeof(l5), "%s", L("miss.5", "Then copy the game's folder \"vampireblaze\""));
		snprintf(l6, sizeof(l6), "%s", L("miss.6", "(the one with scene.scn in it) here:"));
		snprintf(l7, sizeof(l7), "!%s", L("miss.7", "See README.txt: from a Steam install, or SteamCMD."));
		const char *const lines[] = { h1, l1, l2, l3, l4, "", l5, l6, path, "", l7, 0 };
		say_on_screen(lines, 120);
		return 2;
	}
	const DataEdition edition = data_edition();
	if (edition == DATA_UNKNOWN || edition == DATA_NONE) {
		char path[560];
		where_text(path, sizeof(path));
		fprintf(stderr, "game files in %s are not a version this port knows\n", where);
		char h1[100], l1[100], l2[100], l3[100], l4[100];
		snprintf(h1, sizeof(h1), "#%s", L("unk.head", "Unknown game files"));
		snprintf(l1, sizeof(l1), "%s", L("unk.1", "The files found are not the Steam release"));
		snprintf(l2, sizeof(l2), "%s", L("unk.2", "of Vampire Blaze this port is made for."));
		snprintf(l3, sizeof(l3), "%s", L("unk.3", "Copy the folder \"vampireblaze\" from the Steam"));
		snprintf(l4, sizeof(l4), "%s", L("unk.4", "game (free, app 4434310) into:"));
		const char *const lines[] = { h1, l1, l2, "", l3, l4, path, 0 };
		say_on_screen(lines, 120);
		return 2;
	}
	fprintf(stderr, "game files: %s\n", edition == DATA_STEAM ? "Steam release (known build)" :
	        edition == DATA_FREEWARE ? "2007 freeware archive" : "newer or different Steam build (not tested)");
	if (PHL_Init() != 0) return 3;
	prepare_cache();
	static ExitMenu exitmenu;
	exitmenu_load(&exitmenu, &game);
	Options options;
	memset(&options, 0, sizeof(options));
	options.stage = 1;
	read_settings(&options.music, &options.sfx, &options.hints_shown, &options.show_fps);
	options.language = g_language;
	zg_set_fps_shown(NULL, options.show_fps);
#ifdef VB_DEBUG
	if (start_scene != 1) fprintf(stderr, "settings: starting in scene %d\n", start_scene);
#endif
	if (zg_game_start(&game, start_scene) != 0) return 2;
	zg_set_fps_shown(&game, options.show_fps);
	game.language = g_language;
	exitmenu_load(&exitmenu, &game);       /* the game starts on the title's scene */
	/* run from gamedata/: saves stay there, the port's translations are in
	 * ../lang */
	game.save_dir = ".";
	fprintf(stderr, "settings: music %d%%, effects %d%%\n", options.music, options.sfx);

	int sound = sound_open() == 0;
	if (sound) {
		sound_set_music_level(options.music);
		sound_set_sfx_level(options.sfx);
		if (PHL_AudioStart(sound_mix) != 0) sound = 0;
	}
	if (!sound) fprintf(stderr, "sound: none\n");
	Surface screen = { SCREEN_W, SCREEN_H, PHL_Framebuffer() };
	const int64_t period = 1000000000 / PICTURE_RATE;
	int64_t next = PHL_Now();
	long total = 0;
	Perf perf;
	perf_reset(&perf, next);
	unsigned blocked = 0;           /* keys held across a scene change */
	long unlock_banner_until = 0;    /* the picture count the "debug menu unlocked" note is shown until */
	int64_t fps_t0 = next;          /* the speed shown on the HUD: game steps a second, measured over a second */
	long fps_s0 = game.steps;
	int scene = game.scene.id;

	while (PHL_MainLoop() && !game.quit) {
		PHL_SleepUntil(next);
		const int64_t slot_end = next + period;
		const int64_t t0 = PHL_Now(), cpu0 = PHL_ThreadCpu();
		Times times = { t0 - next, 0, 0, 0, 0 };
		int64_t half = t0;
		PHL_ScanInput();
		if (!PHL_MainLoop()) break;
		int loaded = 0;

		/* The hidden debug menu: on the title menu, Up Down Up Down Left Right Left Right L1 R1 (one button at a
		 * time, in that order; any other button starts again) unlocks its rows in the Options menu until the game
		 * is left. */
		{
			static int at;
			static long banner_until;
			static const int combo[10] = { 1, 2, 1, 2, 3, 4, 3, 4, 5, 6 };    /* 1 up 2 down 3 left 4 right 5 L1 6 R1 */
			const int title_menu = game.scene.id == 1 && 76 < game.scene.total && zg_geti(&game, 76, R_STATE) == ZG_ACTIVE;
			int pressed = 0, many = 0;
			if (btnUp.pressed) { pressed = 1; many++; }
			if (btnDown.pressed) { pressed = 2; many++; }
			if (btnLeft.pressed) { pressed = 3; many++; }
			if (btnRight.pressed) { pressed = 4; many++; }
			if (btnL.pressed) { pressed = 5; many++; }
			if (btnR.pressed) { pressed = 6; many++; }
			if (btnA.pressed || btnB.pressed || btnX.pressed || btnY.pressed || btnStart.pressed || btnSelect.pressed) many += 2;
			if (!title_menu || options.open || options.debug) at = 0;
			else if (many) {
				if (many == 1 && pressed == combo[at]) {
					if (++at == 10) {
						at = 0;
						options.debug = 1;
						banner_until = total + 90;
						fprintf(stderr, "debug menu unlocked\n");
						if (sound) { const AudioEvent ok = { AUDIO_SFX, 1, 0, game.scene.id }; sound_event(&ok); }
					}
				} else at = (many == 1 && pressed == combo[0]) ? 1 : 0;
			}
			unlock_banner_until = banner_until;
		}
		/* Select opens our Options; the game stands still while they are up */
		{
			unsigned ok = 0;
			if (btnUp.held) ok |= K_UP;
			if (btnDown.held) ok |= K_DOWN;
			if (btnLeft.held) ok |= K_LEFT;
			if (btnRight.held) ok |= K_RIGHT;
			if (btnA.held || btnB.held || btnStart.held) ok |= OPT_OK;
			if (btnSelect.held) ok |= OPT_BACK;
			const int was_open = options.open;
			const int open = options_step(&options, ok);
			if (options.changed && sound) { sound_set_music_level(options.music); sound_set_sfx_level(options.sfx); }
			if (options.changed) zg_set_fps_shown(&game, options.show_fps);
			if (options.language_set) { options.language_set = 0; apply_language(&game, &exitmenu, options.language); }
			if (was_open && !open && options.changed) {
				write_settings(options.music, options.sfx, options.hints_shown, options.show_fps);
				fprintf(stderr, "settings: music %d%%, effects %d%%\n", options.music, options.sfx);
				options.changed = 0;
			}
#ifdef VB_DEBUG
			if (options.want_dump) { static int dumps; options.want_dump = 0; dump_state(&game, &screen, ++dumps); }
#endif
			if (options.weapon_set) {
				game.global[11] = options.weapon;
				fprintf(stderr, "options: weapon set to %d (g11=%d g42=%d)\n", options.weapon, game.global[11], game.global[42]);
				options.weapon_set = 0;
			}
			if (!was_open && open) options.weapon = game.global[11] >= 0 && game.global[11] < OPT_WEAPONS ? game.global[11] : 0;
			if (options.go_stage) {
				Surface *scr = &screen;
				gfx_fill(scr, 0, 0, scr->w, scr->h, 0);
				zg_text(scr, 150, 180, 30, gfx_rgb(255, 255, 255), L("any.loading", "Loading..."));
				PHL_Present();
				fprintf(stderr, "options: going to stage %d\n", options.go_stage);
				options_start_stage(&game, options.go_stage);
				scene = game.scene.id;
				options.go_stage = 0;
				blocked = read_keys(scene, &game);
				loaded = 1;
			}
			if (open) {
				fps_t0 = PHL_Now(); fps_s0 = game.steps;       /* standing still is not slowness */
				options_draw(&options, &screen);
				PHL_Present();
				next = slot_end;
				if (PHL_Now() - next > 2 * period) next = PHL_Now();
				continue;
			}
		}
		/* the stage-clear sequence can be sped up: hold A, B, X, Y or Start. The score still builds, in front of you,
		 * only faster, and the full-screen fades are left out */
		const int fast = zg_clear_running(&game) && (btnA.held || btnB.held || btnX.held || btnY.held || btnStart.held);
		game.fast_forward = fast;
		const int steps_now = fast ? FAST_FORWARD_STEPS : STEPS_PER_PICTURE;
		for (int s = 0; s < steps_now && !game.quit; s++) {
			/* a key held while the scene changed counts again only
			 * after it has been let go, so one press never acts twice */
			unsigned k = read_keys(game.scene.id, &game);
			blocked &= k;
			unsigned for_game = k & ~blocked;
			if (exitmenu_step(&exitmenu, &game, &for_game)) game.quit = 1;      /* EXIT GAME on the title menu */
			if (exitmenu.language_step) {                                      /* the LANGUAGE line of the config menu */
				apply_language(&game, &exitmenu, (g_language + ZG_LANGUAGES + exitmenu.language_step) % ZG_LANGUAGES);
				options.language = g_language;
				write_settings(options.music, options.sfx, options.hints_shown, options.show_fps);
			}
			if (exitmenu.sound >= 0 && sound) {
				const AudioEvent click = { AUDIO_SFX, exitmenu.sound, 0, game.scene.id };
				sound_event(&click);
			}
#ifdef VB_DEBUG
			key_history[key_steps++ % KEY_HISTORY] = for_game;
#endif
			const long loads = game.loads;
			/* hidden menu: invulnerable. Health stays full while the hero is alive (a fall into a pit still costs a life, as
			 * in the game), and lives are kept at three so that it never ends in game over. */
			if (options.invuln && ((game.scene.id >= 3 && game.scene.id <= 15) || game.scene.id == 24)) {
				if (game.global[8] > 0) game.global[8] = 16;
				if (game.global[3] < 3) game.global[3] = 3;
			}
			zg_game_step(&game, for_game, s == steps_now - 1 ? &screen : NULL);
#ifdef VB_DEBUG
			/* what happens while playing, in the log: keys, score (g7), health (g8), lives (g3), weapon (g11);
			 * a line whenever one of them changes, at most 4000 lines */
			if (game.scene.id >= 3) {
				static unsigned t_keys; static int t_g[5]; static int lines;
				const int now[5] = { game.global[7], game.global[8], game.global[3], game.global[11], game.global[9] };
				if (lines < 4000 && (for_game != t_keys || memcmp(now, t_g, sizeof(now)))) {
					fprintf(stderr, "trace: step %ld scene %d keys %02x score %d hp %d lives %d weapon %d crystals %d\n",
					        game.steps, game.scene.id, for_game, now[0], now[1], now[2], now[3], now[4]);
					t_keys = for_game; memcpy(t_g, now, sizeof(now)); lines++;
				}
			}
#endif
			if (game.loads != loads) { loaded = 1; exitmenu_load(&exitmenu, &game); }    /* the same scene again, too */
			if (sound)
				for (int i = 0; i < game.naudio; i++) sound_event(&game.audio[i]);
			if (game.scene.id != scene) {
				scene = game.scene.id;
				blocked = read_keys(scene, &game);
			}
			if (s == 0) half = PHL_Now();
		}
		if (game.quit) break;
		exitmenu_draw(&exitmenu, &game, &screen);
		/* the weapon-panel tip: while a panel is being taken (the moment to cancel), and a little after */
		{
			static long seen_changes, tip_until;
			if (game.weapon_changes != seen_changes) {
				seen_changes = game.weapon_changes;
				if (options.hints_shown < WEAPON_TIPS) {
					options.hints_shown++;
					tip_until = game.steps + 60 * 4;
					write_settings(options.music, options.sfx, options.hints_shown, options.show_fps);
				}
			}
			if (game.weapon_change && game.steps < tip_until)
				options_banner(&screen, L("tip.new1", "NEW WEAPON!  JUMP + ATTACK now"), L("tip.new2", "keeps the weapon you have."));
			else if (game.steps < tip_until)
				options_banner(&screen, L("tip.panel1", "Tip: while a panel is being taken,"), L("tip.panel2", "JUMP + ATTACK together keeps your weapon."));
		}

		if (loaded) { fps_t0 = PHL_Now(); fps_s0 = game.steps; }      /* a load is not slowness */
		else if (PHL_Now() - fps_t0 >= 1000000000LL) {
			const int64_t now = PHL_Now();
			int fps = (int)(((game.steps - fps_s0) * 1000000000LL + (now - fps_t0) / 2) / (now - fps_t0));
			game.fps = fps < 1 ? 1 : fps > 60 ? 60 : fps;
			fps_t0 = now; fps_s0 = game.steps;
		}
		if (total < unlock_banner_until) options_banner(&screen, "Debug menu unlocked", "It is in the Options menu (Select).");
		const int64_t t1 = PHL_Now(), cpu1 = PHL_ThreadCpu();
		PHL_Present();
		const int64_t t2 = PHL_Now();
		times.first = half - t0;
		times.second = t1 - half;
		times.send = t2 - t1;
		times.waiting = (t1 - t0) - (cpu1 - cpu0);

		const double work = (t1 - t0) / 1e6;
		const int particles = zg_particles_total(&game);
		if (loaded) {
			fprintf(stderr, "perf: the picture that loaded scene %d took %.0f ms\n", scene, work);
		} else {
			perf.work_sum += work;
			perf.send_sum += (t2 - t1) / 1e6;
			if (work > perf.work_max) { perf.work_max = work; perf.particles_at_max = particles; }
			if (particles > perf.particles_most) perf.particles_most = particles;
			const int is_late = t2 > slot_end;
			if (is_late) {
				perf.late++;
				if (times.start_delay > 3000000) perf.late_start++;
			}
			perf.part[is_late].n++;
			perf.part[is_late].first += times.first / 1e6;
			perf.part[is_late].second += times.second / 1e6;
			perf.part[is_late].send += times.send / 1e6;
			perf.part[is_late].waiting += times.waiting / 1e6;
			perf.pictures++;
		}
		total++;
		next = slot_end;
		if (PHL_Now() - next > 2 * period) next = PHL_Now();   /* as HCL: drop a large backlog */

		if (t2 - perf.since >= 10000000000LL) perf_report(&perf, scene, t2);
		if (max_pictures && total >= max_pictures) break;
	}

	perf_report(&perf, scene, PHL_Now());  /* the last, shorter stretch */
	const int64_t left_at = PHL_Now();
	fprintf(stderr, "leaving after %ld pictures%s\n", total, game.quit ? " (Quit chosen)" : "");
	/* said step by step, so a hang on the way out shows where it was */
	fprintf(stderr, "leaving: stopping the sound (%ld ms since leaving began)\n", (long)((PHL_Now() - left_at) / 1000000));
	PHL_AudioStop();
	sound_close();
	fprintf(stderr, "leaving: finishing saves, freeing the game (%ld ms since leaving began)\n", (long)((PHL_Now() - left_at) / 1000000));
	zg_game_stop(&game);
	fprintf(stderr, "leaving: closing the display (%ld ms since leaving began)\n", (long)((PHL_Now() - left_at) / 1000000));
	PHL_Deinit();
	data_close();
	fprintf(stderr, "leaving: done (%ld ms since leaving began)\n", (long)((PHL_Now() - left_at) / 1000000));
	return 0;
}
