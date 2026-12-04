#include "options.h"
#include "debug.h"

#include <stdio.h>
#include <string.h>

enum { ROW_HELP, ROW_MUSIC, ROW_SFX, ROW_FPS, ROW_INVULN, ROW_WEAPON, ROW_STAGE, ROW_GO, ROW_DUMP, ROW_BACK };
/* the rows in order; the hidden ones (testing aids) are there only once unlocked */
static int row_list(const Options *o, int *out)
{
	int n = 0;
	out[n++] = ROW_HELP; out[n++] = ROW_MUSIC; out[n++] = ROW_SFX; out[n++] = ROW_FPS;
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
		if (row == ROW_SFX) { o->sfx += 10 * step; o->sfx = o->sfx < 0 ? 0 : o->sfx > 100 ? 100 : o->sfx; o->changed = 1; }
		if (row == ROW_INVULN) o->invuln = !o->invuln;
		if (row == ROW_STAGE) o->stage = (o->stage - 1 + step + OPT_STAGES) % OPT_STAGES + 1;
		if (row == ROW_WEAPON) { o->weapon = (o->weapon + step + OPT_WEAPONS) % OPT_WEAPONS; o->weapon_set = 1; }
	}
	if (pressed & OPT_OK) {
		if (row == ROW_HELP) o->help = 1;
		else if (row == ROW_FPS) { o->show_fps = !o->show_fps; o->changed = 1; }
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
static const char *const help_title[HELP_PAGES] = { "CONTROLS", "WEAPONS", "MOVES AND TIPS" };
static const char *const help_text[HELP_PAGES][11] = {
	{ "D-pad: move.   Down: crouch.",
	  "A: jump.",
	  "B: attack.",
	  "X or Y: guard (with a weapon) or dodge.",
	  "Start: pause.",
	  "Select: this menu (volume, stages, help).",
	  "Select + Start: leave the game.",
	  "",
	  "In menus, A or B or Start decides.",
	  "Stage clear: hold A or B to speed it up.",
	  0 },
	{ "Candles hold weapon panels, crystals, food.",
	  "Taking a PANEL changes your weapon for",
	  "good: you cannot go back to the old one.",
	  "",
	  "While the panel is being taken, press",
	  "JUMP + ATTACK together to KEEP your weapon.",
	  "",
	  "Your weapon shows in the ring, top left.",
	  "Special attacks cost crystals.",
	  0 },
	{ "STAIRS: stand at the foot, press UP alone",
	  "(not Up + Right). Left or Down goes down.",
	  "You cannot jump on stairs.",
	  "",
	  "Axe: UP + ATTACK reaches high targets.",
	  "Some bosses can only be hit up high: jump",
	  "and attack, or aim up.",
	  "GUARD stops attacks that flash red.",
	  "DODGE (no weapon, full gauge) avoids all.",
	  0 }
};

static void draw_help(const Options *o, Surface *dst)
{
	const int w = 460, h = 300, x0 = (dst->w - w) / 2, y0 = (dst->h - h) / 2;
	const uint16_t panel = gfx_rgb(16, 16, 32), edge = gfx_rgb(200, 200, 220), text = gfx_rgb(220, 220, 220), pick = gfx_rgb(255, 200, 60);
	const int page = o->help - 1;
	gfx_fill(dst, x0 - 2, y0 - 2, w + 4, h + 4, edge);
	gfx_fill(dst, x0, y0, w, h, panel);
	char head[48];
	snprintf(head, sizeof(head), "HOW TO PLAY  -  %s  (%d/%d)", help_title[page], o->help, HELP_PAGES);
	zg_text(dst, x0 + 16, y0 + 12, 16, pick, head);
	for (int i = 0; help_text[page][i]; i++) zg_text(dst, x0 + 20, y0 + 52 + i * 22, 16, text, help_text[page][i]);
	zg_text(dst, x0 + 16, y0 + h - 24, 10, text, "Left / Right: next page.  A or B: back.");
}

void options_banner(Surface *dst, const char *line1, const char *line2)
{
	const int h = line2 && line2[0] ? 58 : 36, y0 = dst->h - h - 14;
	gfx_fill(dst, 18, y0 - 2, dst->w - 36, h + 4, gfx_rgb(220, 220, 240));
	gfx_fill(dst, 20, y0, dst->w - 40, h, gfx_rgb(16, 16, 40));
	zg_text(dst, 30, y0 + 8, 16, gfx_rgb(255, 220, 90), line1);
	if (line2 && line2[0]) zg_text(dst, 30, y0 + 32, 16, gfx_rgb(235, 235, 235), line2);
}

void options_draw(const Options *o, Surface *dst)
{
	if (o->help) { draw_help(o, dst); return; }
	int rows[16];
	const int ROWS = row_list(o, rows);
	const int w = 340, h = 40 + 28 * ROWS + 34, x0 = (dst->w - w) / 2, y0 = (dst->h - h) / 2;
	const uint16_t panel = gfx_rgb(16, 16, 32), edge = gfx_rgb(200, 200, 220), text = gfx_rgb(220, 220, 220), pick = gfx_rgb(255, 200, 60);
	gfx_fill(dst, x0 - 2, y0 - 2, w + 4, h + 4, edge);
	gfx_fill(dst, x0, y0, w, h, panel);
	zg_text(dst, x0 + 16, y0 + 10, 16, pick, "OPTIONS");
	char line[64];
	for (int r = 0; r < ROWS; r++) {
		switch (rows[r]) {
		case ROW_HELP:  snprintf(line, sizeof(line), "How to play  >"); break;
		case ROW_MUSIC: snprintf(line, sizeof(line), "Music volume    < %3d%% >", o->music); break;
		case ROW_SFX:   snprintf(line, sizeof(line), "Effects volume  < %3d%% >", o->sfx); break;
		case ROW_FPS:   snprintf(line, sizeof(line), "Speed counter   < %s >", o->show_fps ? "on" : "off"); break;
		case ROW_INVULN: snprintf(line, sizeof(line), "Invulnerable  < %s >", o->invuln ? "on" : "off"); break;
		case ROW_WEAPON: snprintf(line, sizeof(line), "Weapon  < %s >", weapon_names[o->weapon]); break;
		case ROW_STAGE: snprintf(line, sizeof(line), "Stage  < %s >", stage_names[o->stage]); break;
		case ROW_GO:    snprintf(line, sizeof(line), "Go to that stage now"); break;
		case ROW_DUMP:  snprintf(line, sizeof(line), "Save a debug dump"); break;
		default:        snprintf(line, sizeof(line), "Back to the game"); break;
		}
		const int y = y0 + 44 + r * 28;
		if (r == o->row) zg_text(dst, x0 + 16, y, 16, pick, ">");
		zg_text(dst, x0 + 36, y, 16, r == o->row ? pick : text, line);
	}
	zg_text(dst, x0 + 16, y0 + h - 22, 10, text, "Select closes. Select+Start leaves the game.");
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
