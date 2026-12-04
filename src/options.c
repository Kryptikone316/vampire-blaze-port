#include "options.h"
#include "debug.h"
#include "lang.h"
#include "languages.h"

#include <stdio.h>
#include <string.h>

enum { ROW_HELP, ROW_MUSIC, ROW_SFX, ROW_FPS, ROW_LANG, ROW_INVULN, ROW_WEAPON, ROW_STAGE, ROW_GO, ROW_DUMP, ROW_BACK };
/* the rows in order; the hidden ones (testing aids) are there only once unlocked */
static int row_list(const Options *o, int *out)
{
	int n = 0;
	out[n++] = ROW_HELP; out[n++] = ROW_MUSIC; out[n++] = ROW_SFX; out[n++] = ROW_FPS; out[n++] = ROW_LANG;
	if (o->debug) {
		out[n++] = ROW_INVULN; out[n++] = ROW_WEAPON; out[n++] = ROW_STAGE; out[n++] = ROW_GO;
#ifdef VB_DEBUG
		out[n++] = ROW_DUMP;
#endif
	}
	out[n++] = ROW_BACK;
	return n;
}
static const char *const weapon_names[OPT_WEAPONS] = { "none", "dagger", "crossbow", "chain", "axe", "gun" };
static const char *const stage_names[OPT_STAGES + 1] = {
	"", "Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8 (unused)", "Tutorial"
};

int options_step(Options *o, unsigned keys)
{
	const unsigned pressed = keys & ~o->held;
	o->held = keys;
	if (!o->open) {
		if (pressed & OPT_BACK) { o->open = 1; o->row = 0; o->help = 0; }
		return o->open;
	}
	if (o->help) {          /* the help pages: left and right turn them, anything else leaves */
		if (pressed & K_RIGHT) o->help = o->help % HELP_PAGES + 1;
		else if (pressed & K_LEFT) o->help = (o->help + HELP_PAGES - 2) % HELP_PAGES + 1;
		else if (pressed & (OPT_OK | OPT_BACK)) o->help = 0;
		return 1;
	}
	if (pressed & OPT_BACK) { o->open = 0; return 0; }
	int rows[16];
	const int nrows = row_list(o, rows);
	if (o->row >= nrows) o->row = 0;
	if (pressed & K_UP) o->row = (o->row + nrows - 1) % nrows;
	if (pressed & K_DOWN) o->row = (o->row + 1) % nrows;
	const int step = ((pressed & K_RIGHT) ? 1 : 0) - ((pressed & K_LEFT) ? 1 : 0);
	const int row = rows[o->row];
	if (step) {
		if (row == ROW_MUSIC) { o->music += 10 * step; o->music = o->music < 0 ? 0 : o->music > 100 ? 100 : o->music; o->changed = 1; }
		if (row == ROW_FPS) { o->show_fps = !o->show_fps; o->changed = 1; }
		if (row == ROW_LANG) { o->language = (o->language + step + ZG_LANGUAGES) % ZG_LANGUAGES; o->language_set = 1; o->changed = 1; }
		if (row == ROW_SFX) { o->sfx += 10 * step; o->sfx = o->sfx < 0 ? 0 : o->sfx > 100 ? 100 : o->sfx; o->changed = 1; }
		if (row == ROW_INVULN) o->invuln = !o->invuln;
		if (row == ROW_STAGE) o->stage = (o->stage - 1 + step + OPT_STAGES) % OPT_STAGES + 1;
		if (row == ROW_WEAPON) { o->weapon = (o->weapon + step + OPT_WEAPONS) % OPT_WEAPONS; o->weapon_set = 1; }
	}
	if (pressed & OPT_OK) {
		if (row == ROW_HELP) o->help = 1;
		else if (row == ROW_FPS) { o->show_fps = !o->show_fps; o->changed = 1; }
		else if (row == ROW_LANG) { o->language = (o->language + 1) % ZG_LANGUAGES; o->language_set = 1; o->changed = 1; }
		else if (row == ROW_BACK) { o->open = 0; }
		else if (row == ROW_GO) { o->go_stage = o->stage; o->open = 0; }
		else if (row == ROW_DUMP) { o->want_dump = 1; }
		else if (row == ROW_INVULN) o->invuln = !o->invuln;
		else if (row == ROW_STAGE) o->stage = o->stage % OPT_STAGES + 1;
		else if (row == ROW_WEAPON) { o->weapon = (o->weapon + 1) % OPT_WEAPONS; o->weapon_set = 1; }
	}
	return o->open;
}

/* How to play: what the original's manual says, and what its tutorial only shows once. Lines are
 * kept short (the face is proportional: about 40 characters fit). */
typedef struct { const char *id, *en; } Line;
static const Line help_title[HELP_PAGES] = { { "help.t1", "CONTROLS" }, { "help.t2", "WEAPONS" }, { "help.t3", "MOVES AND TIPS" } };
static const Line help_text[HELP_PAGES][11] = {
	{ { "help.1.1", "D-pad: move.   Down: crouch." },
	  { "help.1.2", "A: jump." },
	  { "help.1.3", "B: attack." },
	  { "help.1.4", "X or Y: guard (with a weapon) or dodge." },
	  { "help.1.5", "Start: pause." },
	  { "help.1.6", "Select: this menu (volume, language, help)." },
	  { "help.1.7", "Select + Start: leave the game." },
	  { "help.1.8", "" },
	  { "help.1.9", "In menus, A or B or Start decides." },
	  { "help.1.10", "Stage clear: hold A or B to speed it up." },
	  { 0, 0 } },
	{ { "help.2.1", "Candles hold weapon panels, crystals, food." },
	  { "help.2.2", "Taking a PANEL changes your weapon for" },
	  { "help.2.3", "good: you cannot go back to the old one." },
	  { "help.2.4", "" },
	  { "help.2.5", "While the panel is being taken, press" },
	  { "help.2.6", "JUMP + ATTACK together to KEEP your weapon." },
	  { "help.2.7", "" },
	  { "help.2.8", "Your weapon shows in the ring, top left." },
	  { "help.2.9", "Special attacks cost crystals." },
	  { 0, 0 } },
	{ { "help.3.1", "STAIRS: stand at the foot, press UP alone" },
	  { "help.3.2", "(not Up + Right). Left or Down goes down." },
	  { "help.3.3", "You cannot jump on stairs." },
	  { "help.3.4", "" },
	  { "help.3.5", "Axe: UP + ATTACK reaches high targets." },
	  { "help.3.6", "Some bosses can only be hit up high: jump" },
	  { "help.3.7", "and attack, or aim up." },
	  { "help.3.8", "GUARD stops attacks that flash red." },
	  { "help.3.9", "DODGE (no weapon, full gauge) avoids all." },
	  { 0, 0 } }
};

/* a line that does not fit the panel is set in the small size */
static void fit_text(Surface *dst, int x, int y, int room, uint16_t colour, const char *text)
{
	if (zg_text_width(16, text) <= room) zg_text(dst, x, y, 16, colour, text);
	else zg_text(dst, x, y + 3, 10, colour, text);
}

static void draw_help(const Options *o, Surface *dst)
{
	const int w = 460, h = 300, x0 = (dst->w - w) / 2, y0 = (dst->h - h) / 2;
	const uint16_t panel = gfx_rgb(16, 16, 32), edge = gfx_rgb(200, 200, 220), text = gfx_rgb(220, 220, 220), pick = gfx_rgb(255, 200, 60);
	const int page = o->help - 1;
	gfx_fill(dst, x0 - 2, y0 - 2, w + 4, h + 4, edge);
	gfx_fill(dst, x0, y0, w, h, panel);
	char head[160];
	snprintf(head, sizeof(head), "%s  -  %s  (%d/%d)", L("help.head", "HOW TO PLAY"), L(help_title[page].id, help_title[page].en), o->help, HELP_PAGES);
	fit_text(dst, x0 + 16, y0 + 12, w - 32, pick, head);
	for (int i = 0; help_text[page][i].id; i++) fit_text(dst, x0 + 20, y0 + 52 + i * 22, w - 40, text, L(help_text[page][i].id, help_text[page][i].en));
	zg_text(dst, x0 + 16, y0 + h - 24, 10, text, L("help.foot", "Left / Right: next page.  A or B: back."));
}

void options_banner(Surface *dst, const char *line1, const char *line2)
{
	const int h = line2 && line2[0] ? 58 : 36, y0 = dst->h - h - 14;
	gfx_fill(dst, 18, y0 - 2, dst->w - 36, h + 4, gfx_rgb(220, 220, 240));
	gfx_fill(dst, 20, y0, dst->w - 40, h, gfx_rgb(16, 16, 40));
	fit_text(dst, 30, y0 + 8, dst->w - 60, gfx_rgb(255, 220, 90), line1);
	if (line2 && line2[0]) fit_text(dst, 30, y0 + 32, dst->w - 60, gfx_rgb(235, 235, 235), line2);
}

void options_draw(const Options *o, Surface *dst)
{
	if (o->help) { draw_help(o, dst); return; }
	int rows[16];
	const int ROWS = row_list(o, rows);
	const int w = 420, h = 38 + 26 * ROWS + 30, x0 = (dst->w - w) / 2, y0 = (dst->h - h) / 2;
	const uint16_t panel = gfx_rgb(16, 16, 32), edge = gfx_rgb(200, 200, 220), text = gfx_rgb(220, 220, 220), pick = gfx_rgb(255, 200, 60);
	gfx_fill(dst, x0 - 2, y0 - 2, w + 4, h + 4, edge);
	gfx_fill(dst, x0, y0, w, h, panel);
	zg_text(dst, x0 + 16, y0 + 10, 16, pick, L("opt.title", "OPTIONS"));
	char label[96], value[64];
	for (int r = 0; r < ROWS; r++) {
		value[0] = 0;
		switch (rows[r]) {
		case ROW_HELP:  snprintf(label, sizeof(label), "%s", L("opt.help", "How to play")); snprintf(value, sizeof(value), ">"); break;
		case ROW_MUSIC: snprintf(label, sizeof(label), "%s", L("opt.music", "Music volume")); snprintf(value, sizeof(value), "< %d%% >", o->music); break;
		case ROW_SFX:   snprintf(label, sizeof(label), "%s", L("opt.sfx", "Effects volume")); snprintf(value, sizeof(value), "< %d%% >", o->sfx); break;
		case ROW_FPS:   snprintf(label, sizeof(label), "%s", L("opt.fps", "Speed counter")); snprintf(value, sizeof(value), "< %s >", o->show_fps ? L("opt.on", "on") : L("opt.off", "off")); break;
		case ROW_LANG:  snprintf(label, sizeof(label), "%s", L("opt.language", "Language")); snprintf(value, sizeof(value), "< %s >", lang_native_name(o->language)); break;
		case ROW_INVULN: snprintf(label, sizeof(label), "Invulnerable"); snprintf(value, sizeof(value), "< %s >", o->invuln ? "on" : "off"); break;
		case ROW_WEAPON: snprintf(label, sizeof(label), "Weapon"); snprintf(value, sizeof(value), "< %s >", weapon_names[o->weapon]); break;
		case ROW_STAGE: snprintf(label, sizeof(label), "Stage"); snprintf(value, sizeof(value), "< %s >", stage_names[o->stage]); break;
		case ROW_GO:    snprintf(label, sizeof(label), "Go to that stage now"); break;
		case ROW_DUMP:  snprintf(label, sizeof(label), "Save a debug dump"); break;
		default:        snprintf(label, sizeof(label), "%s", L("opt.back", "Back to the game")); break;
		}
		const int y = y0 + 40 + r * 26;
		if (r == o->row) zg_text(dst, x0 + 16, y, 16, pick, ">");
		zg_text(dst, x0 + 36, y, 16, r == o->row ? pick : text, label);
		if (value[0]) zg_text(dst, x0 + w - 16 - zg_text_width(16, value), y, 16, r == o->row ? pick : text, value);
	}
	zg_text(dst, x0 + 16, y0 + h - 22, 10, text, L("opt.foot", "Select closes. Select+Start leaves the game."));
}

/* What the title screen does for GAME START and CONTINUE (scripts in ST00/TITLE.EVD): lives, crystals
 * and health are set, the stage number goes to g26, and the scene is that stage's (3..10 = stages 1..8). */
void options_start_stage(ZgGame *g, int stage)
{
	if (stage == 9) {
		g->global[9] = 5; g->global[3] = 3; g->global[8] = 16; g->global[27] = 0; g->global[31] = 1; g->global[49] = 0;
		zg_change_scene(g, 24);
		return;
	}
	g->global[9] = 5;
	g->global[3] = 3;
	g->global[8] = 16;
	g->global[27] = 0;
	g->global[31] = 1;
	g->global[49] = 0;
	g->global[26] = stage;
	zg_change_scene(g, stage + 2);
}
