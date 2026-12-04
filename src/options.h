/* The port's own Options menu, opened with Select: music and effects volume, a way to start any
 * stage (for testing and for those who want to practise), and the debug dump. The game stands
 * still while it is open. */
#ifndef OPTIONS_H
#define OPTIONS_H

#include "engine.h"

typedef struct {
	int open, row;
	int music, sfx;         /* 0..100 */
	int show_fps;           /* 1: the HUD's speed counter is shown */
	int language;           /* an index of zg_languages (languages.h) */
	int language_set;       /* set when the language was changed (the program switches over) */
	int debug;              /* the hidden debug rows are unlocked (key combination on the title menu) */
	int invuln;             /* debug: health and lives are kept full while playing */
	int weapon, weapon_set; /* debug: the weapon (the game's g11: none, dagger, crossbow, chain, axe, gun) and that it was just chosen */
	int stage;              /* the stage "Go to" offers: 1..8, 9 tutorial */
	int changed;            /* settings to be saved */
	int go_stage;           /* set when Go was chosen: the stage to start (0: none) */
	int want_dump;          /* set when the dump was chosen */
	int help;               /* the page of "How to play" shown, from 1; 0: none */
	int hints_shown;        /* how many times the weapon-panel tip has been shown (kept in system.ini) */
	unsigned held;          /* keys seen last time, for edges */
} Options;

enum { OPT_STAGES = 9, HELP_PAGES = 3, OPT_WEAPONS = 6 };

/* keys: the UP.. bits of engine.h plus OPT_OK (A, B or Start) and OPT_BACK (Select) */
enum { OPT_OK = 0x100, OPT_BACK = 0x200 };

/* one step with the keys held now; returns 1 while the menu is open (the game must not step) */
int options_step(Options *o, unsigned keys);
void options_draw(const Options *o, Surface *dst);

/* a line or two of words in a box across the bottom of the picture (for tips) */
void options_banner(Surface *dst, const char *line1, const char *line2);

/* the stage a menu number stands for: 1..8 stages, 9 the tutorial -> a scene to load, and the
 * globals the title would have set (like GAME START, or CONTINUE for a stage) */
void options_start_stage(ZgGame *g, int stage);      /* the hidden menu's Go to that stage */

#endif
