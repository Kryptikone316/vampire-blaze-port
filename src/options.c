#include "options.h"

#include <stdio.h>
#include <string.h>

enum { ROW_MUSIC, ROW_SFX, ROW_STAGE, ROW_GO, ROW_DUMP, ROW_BACK, ROWS };

static const char *const stage_names[OPT_STAGES + 1] = {
	"", "Stage 1", "Stage 2", "Stage 3", "Stage 4", "Stage 5", "Stage 6", "Stage 7", "Stage 8 (last)", "Tutorial"
};

int options_step(Options *o, unsigned keys)
{
	const unsigned pressed = keys & ~o->held;
	o->held = keys;
	if (!o->open) {
		if (pressed & OPT_BACK) { o->open = 1; o->row = 0; }
		return o->open;
	}
	if (pressed & OPT_BACK) { o->open = 0; return 0; }
	if (pressed & K_UP) o->row = (o->row + ROWS - 1) % ROWS;
	if (pressed & K_DOWN) o->row = (o->row + 1) % ROWS;
	const int step = ((pressed & K_RIGHT) ? 1 : 0) - ((pressed & K_LEFT) ? 1 : 0);
	if (step) {
		if (o->row == ROW_MUSIC) { o->music += 10 * step; o->music = o->music < 0 ? 0 : o->music > 100 ? 100 : o->music; o->changed = 1; }
		if (o->row == ROW_SFX) { o->sfx += 10 * step; o->sfx = o->sfx < 0 ? 0 : o->sfx > 100 ? 100 : o->sfx; o->changed = 1; }
		if (o->row == ROW_STAGE) o->stage = (o->stage - 1 + step + OPT_STAGES) % OPT_STAGES + 1;
	}
	if (pressed & OPT_OK) {
		if (o->row == ROW_GO) { o->go_stage = o->stage; o->open = 0; }
		else if (o->row == ROW_DUMP) { o->want_dump = 1; }
		else if (o->row == ROW_BACK) { o->open = 0; }
		else if (o->row == ROW_STAGE) o->stage = o->stage % OPT_STAGES + 1;
	}
	return o->open;
}

void options_draw(const Options *o, Surface *dst)
{
	const int w = 340, h = 232, x0 = (dst->w - w) / 2, y0 = (dst->h - h) / 2;
	const uint16_t panel = gfx_rgb(16, 16, 32), edge = gfx_rgb(200, 200, 220), text = gfx_rgb(220, 220, 220), pick = gfx_rgb(255, 200, 60);
	gfx_fill(dst, x0 - 2, y0 - 2, w + 4, h + 4, edge);
	gfx_fill(dst, x0, y0, w, h, panel);
	zg_text(dst, x0 + 16, y0 + 10, 16, pick, "OPTIONS");
	char line[64];
	for (int r = 0; r < ROWS; r++) {
		switch (r) {
		case ROW_MUSIC: snprintf(line, sizeof(line), "Music volume    < %3d%% >", o->music); break;
		case ROW_SFX:   snprintf(line, sizeof(line), "Effects volume  < %3d%% >", o->sfx); break;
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
