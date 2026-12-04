/* The words in the rest of the game's pictures (HUD, stage names, stage clear, game over, player select, the
 * key-config and gallery screens, stage select, credits), painted anew in the chosen language as each picture is
 * loaded. Each entry is a rectangle of a picture that holds one word or line: the colours are taken from what is
 * there (the letters' fill is the brightest of its main colours, the ring round them the darkest, if the picture
 * has one), the rectangle is cleared, and the new text is put in it with the same kind of ring. Entries are only
 * used when the picture is the size they were measured on. Words are the "id"s of lang/ui.<language>.txt. */
#include "langpic.h"

#include <stdlib.h>
#include <string.h>

#include "engine.h"
#include "lang.h"

enum { A_L, A_C, A_R };                         /* alignment in the rectangle */
enum { O0 = 0, O1 = 2, O2 = 5, O3 = 8 };        /* outline: none, 1 pixel, 2 pixels, a little more */
enum { F_UL = 1, F_LINES = 2, F_WHITE = 4, F_DASH = 8 };                 /* underline under the text; "|" splits it into lines */

typedef struct {
	short x, y, w, h;
	const char *id, *en;
	unsigned char align, em, outline, flags;
} Rep;

typedef struct { const char *pic; short pw, ph, ph_alt; const Rep *reps; int n; } Sheet;

#define N(a) (int)(sizeof(a) / sizeof((a)[0]))

/* ---- the title picture: the game-over menu and the key-config screen (grey cells at x, orange at x + 192) */
#define KC(c) \
	{ (c) + 31, 1576, 150, 30, "kc.exit", "EXIT", A_L, 16, O2, 0 }, \
	{ (c) + 31, 1608, 150, 30, "kc.test", "Key Test", A_L, 16, O2, 0 }, \
	{ (c) + 31, 1638, 150, 30, "kc.config", "Key Config", A_L, 16, O2, 0 }, \
	{ (c) + 10, 1783, 140, 26, "kc.jump", "JUMP", A_C, 15, O2, 0 }, \
	{ (c) + 10, 1812, 140, 26, "kc.guard", "GUARD", A_C, 15, O2, 0 }, \
	{ (c) + 10, 1841, 140, 26, "kc.attack", "ATTACK", A_C, 15, O2, 0 }, \
	{ (c) + 10, 1870, 140, 26, "kc.pause", "PAUSE", A_C, 15, O2, 0 }
static const Rep title_reps[] = {
	{ 30, 111, 112, 28, "pic.continue", "CONTINUE", A_C, 16, O2, 0 },
	{ 168, 111, 112, 28, "pic.continue", "CONTINUE", A_C, 16, O2, 0 },
	{ 328, 111, 112, 28, "pic.continue", "CONTINUE", A_C, 16, O2, 0 },
	{ 30, 139, 78, 28, "go.stage", "STAGE", A_L, 16, O2, 0 },
	{ 168, 139, 62, 28, "go.end", "END", A_L, 16, O2, 0 },
	{ 328, 139, 62, 28, "go.end", "END", A_L, 16, O2, 0 },
	KC(0), KC(192),
	{ 0, 2137, 96, 28, "kc.pause", "PAUSE", A_C, 15, O1, 0 },
	{ 96, 2137, 96, 28, "kc.guard", "GUARD", A_C, 15, O1, 0 },
	{ 192, 2137, 96, 28, "kc.attack", "ATTACK", A_C, 15, O1, 0 },
	{ 288, 2137, 96, 28, "kc.jump", "JUMP", A_C, 15, O1, 0 },
};

/* ---- stage clear and the stage names */
static const Rep stage_reps[] = {
	{ 30, 12, 322, 52, "sc.clear", "STAGE CLEAR", A_C, 31, O3, 0 },
	{ 62, 75, 118, 24, "sc.item", "ITEM", A_L, 16, O0, 0 },
	{ 62, 99, 118, 24, "sc.time", "TIME", A_L, 16, O0, 0 },
	{ 62, 123, 118, 24, "sc.life", "LIFE", A_L, 16, O0, 0 },
	{ 0, 521, 380, 36, "stage.1", "STAGE 1  Opening", A_C, 17, O0, F_UL },
	{ 0, 586, 380, 36, "stage.2", "STAGE 2  Darknight Forest", A_C, 17, O0, F_UL },
	{ 0, 648, 380, 36, "stage.3", "STAGE 3  Deja vu II", A_C, 17, O0, F_UL },
	{ 0, 713, 380, 36, "stage.4", "STAGE 4  Symphonic Dance", A_C, 17, O0, F_UL },
	{ 0, 779, 380, 36, "stage.5", "STAGE 5  Dangerous Bridge", A_C, 17, O0, F_UL },
	{ 0, 845, 380, 36, "stage.6", "STAGE 6  Clock tower", A_C, 17, O0, F_UL },
	{ 0, 898, 380, 46, "stage.7", "FINAL BATTLE  Breaking dawn", A_C, 17, O0, F_UL },
	{ 0, 975, 380, 36, "stage.a1", "STAGE A1  Old demons", A_C, 17, O0, F_UL },
	{ 0, 1040, 380, 36, "stage.a2", "STAGE A2  A coffin", A_C, 17, O0, F_UL },
	{ 0, 1102, 380, 36, "stage.a3", "STAGE A3  The Guardians", A_C, 17, O0, F_UL },
	{ 0, 1163, 380, 38, "stage.a4", "STAGE A4  Twilight", A_C, 17, O0, F_UL },
	{ 0, 1230, 380, 36, "stage.a5", "STAGE A5  The Death", A_C, 17, O0, F_UL },
};

/* ---- the HUD: the words stand against their numbers, so they end where the original's end */
static const Rep status_reps[] = {
	{ 260, 166, 56, 20, "hud.score", "SCORE-", A_R, 12, O1, F_DASH },
	{ 260, 187, 56, 20, "hud.stage", "STAGE-", A_R, 12, O1, F_DASH },
	{ 360, 166, 24, 20, "hud.hi", "HI-", A_R, 12, O1, F_DASH },
	{ 336, 187, 48, 20, "hud.time", "TIME-", A_R, 12, O1, F_DASH },
};

/* ---- game over: the title, and the trial's end message (three paragraphs) */
static const Rep gameover_reps[] = {
	{ 84, 156, 336, 48, "go.over", "GAME OVER", A_C, 25, O0, 0 },
	{ 14, 455, 484, 88, "demo.1", "Thank you for playing Vampire Blaze.|This trial version ends here.", A_C, 14, O0, F_LINES | F_WHITE },
	{ 14, 563, 484, 62, "demo.2", "The full game is in production,|due this autumn. (If only it were done...)", A_C, 14, O0, F_LINES | F_WHITE },
	{ 14, 644, 484, 88, "demo.3", "We want to keep improving it with small|updates, so we hope you will keep|supporting us.", A_C, 14, O0, F_LINES | F_WHITE },
};

/* ---- player select */
static const Rep select_reps[] = {
	{ 198, 0, 198, 32, "ps.title", "PLAYER SELECT", A_C, 18, O2, 0 },
	{ 66, 288, 252, 36, "ps.hunter", "Vampire Hunter", A_C, 20, O0, 0 },
	{ 120, 376, 160, 34, "ps.assassin", "Assassin", A_C, 20, O0, 0 },
	{ 12, 323, 48, 22, "ps.atk", "ATK", A_L, 13, O0, 0 },
	{ 142, 323, 46, 22, "ps.def", "DEF", A_L, 13, O0, 0 },
	{ 270, 323, 46, 22, "ps.agi", "AGI", A_L, 13, O0, 0 },
	{ 12, 411, 48, 22, "ps.atk", "ATK", A_L, 13, O0, 0 },
	{ 142, 411, 46, 22, "ps.def", "DEF", A_L, 13, O0, 0 },
	{ 270, 411, 46, 22, "ps.agi", "AGI", A_L, 13, O0, 0 },
};

/* ---- the gallery menu: three pictures (144 wide) with one line lit in each */
#define GAL(x0) \
	{ (x0) + 22, 0, 76, 22, "gal.illust", "Illust", A_C, 13, O2, 0 }, \
	{ (x0) + 22, 27, 76, 22, "gal.music", "Music", A_C, 13, O2, 0 }, \
	{ (x0), 78, 100, 26, "gal.exit", "EXIT", A_L, 14, O2, 0 }
static const Rep gallery_reps[] = { GAL(0), GAL(144), GAL(288) };

/* ---- stage select */
static const Rep chip_reps[] = {
	{ 517, 0, 164, 34, "ss.title", "STAGE SELECT", A_C, 17, O2, 0 },
};

/* ---- the credits: only the roles are words (names are left as they are) */
#define CR(cx, y, h, id, en) { (cx) - 180, (y), 360, (h), id, en, A_C, 14, O0, F_WHITE }
static const Rep credit_reps[] = {
	CR(213, 122, 26, "cr.plan1", "Planning &"),
	CR(272, 148, 24, "cr.plan2", "Game Design"),
	CR(243, 209, 28, "cr.music", "Music composer"),
	CR(243, 302, 28, "cr.mdesign", "Monster Design"),
	CR(243, 353, 28, "cr.mgraphic", "Monster Graphic"),
	CR(232, 431, 24, "cr.illust", "Illustration"),
	CR(247, 483, 28, "cr.chara", "Character Design"),
	CR(243, 561, 28, "cr.bg", "Background Graphic"),
	CR(243, 665, 28, "cr.thanks1", "Special Thanks &"),
	CR(315, 692, 24, "cr.thanks2", "Adviser"),
	{ 63, 1017, 380, 36, "cr.thank", "Thank you for Playing !!", A_C, 20, O0, F_WHITE },
	{ 70, 1187, 360, 30, "cr.end", "The End", A_C, 17, O0, F_WHITE },
};

static const Sheet sheets[] = {
	{ "TITLE.PNG", 768, 2420, 2345, title_reps, N(title_reps) },
	{ "STAGE.PNG", 380, 1335, 0, stage_reps, N(stage_reps) },
	{ "STATUS.PNG", 624, 516, 0, status_reps, N(status_reps) },
	{ "GAMEOVER.PNG", 512, 812, 0, gameover_reps, N(gameover_reps) },
	{ "obj2.png", 400, 538, 0, select_reps, N(select_reps) },
	{ "gall01.png", 470, 176, 0, gallery_reps, N(gallery_reps) },
	{ "CHIP00.PNG", 990, 1149, 0, chip_reps, N(chip_reps) },
	{ "SF.PNG", 511, 1409, 0, credit_reps, N(credit_reps) },
};

/* ------------------------------------------------------------------------------------------------ painting */

static int luma(uint16_t c) { return ((c >> 11) << 3) * 3 + (((c >> 5) & 63) << 2) * 6 + ((c & 31) << 3); }

/* the letters' fill and the ring round them, from what the rectangle holds now (0 is the transparent colour) */
static void sample(const Surface *s, int x, int y, int w, int h, uint16_t *fill, uint16_t *edge, int *has_edge)
{
	enum { TOP = 6 };
	uint16_t col[TOP]; int cnt[TOP], n = 0;
	for (int j = y; j < y + h; j++)
		for (int i = x; i < x + w; i++) {
			const uint16_t c = s->px[(size_t)j * s->w + i];
			if (!c) continue;
			int k = 0;
			while (k < n && col[k] != c) k++;
			if (k == n) { if (n == TOP) continue; col[n] = c; cnt[n] = 0; n++; }
			cnt[k]++;
		}
	*fill = 0xFFFF; *edge = 0; *has_edge = 0;
	if (!n) return;
	/* of the main colours, the ones that count for at least a tenth of the commonest */
	int best = 0;
	for (int k = 0; k < n; k++) if (cnt[k] > cnt[best]) best = k;
	int lo = -1, hi = -1;
	for (int k = 0; k < n; k++) {
		if (cnt[k] * 10 < cnt[best]) continue;
		if (hi < 0 || luma(col[k]) > luma(col[hi])) hi = k;
		if (lo < 0 || luma(col[k]) < luma(col[lo])) lo = k;
	}
	*fill = col[hi];
	if (lo != hi && luma(col[hi]) - luma(col[lo]) > 200) { *edge = col[lo]; *has_edge = 1; }
}

enum { MAXW = 512, MAXH = 96 };
static uint8_t mask_buf[MAXW * MAXH];
static uint16_t cell_buf[MAXW * MAXH];

static void paint_line(Surface *s, const Rep *r, int x, int y, int w, int h, const char *text, uint16_t fill, uint16_t edge,
                       int outline, int underline)
{
	if (w > MAXW) w = MAXW;
	if (h > MAXH) h = MAXH;
	const int pad = 2 + (outline ? 2 : 0);
	int room = w - 2 * pad;
	char bare[200];
	int dash = 0;
	if (r->flags & F_DASH) {        /* a trailing "-" is drawn as a block of its own: a letter-sized one is too thin to survive scaling */
		const size_t n = strlen(text);
		if (n > 1 && n < sizeof(bare) && text[n - 1] == '-') { memcpy(bare, text, n - 1); bare[n - 1] = 0; text = bare; dash = 1; room -= 8; }
	}
	int mh = underline ? h - 6 : h;
	memset(mask_buf, 0, (size_t)w * h);
	const int tw = langpic_mask(mask_buf, w, mh, 0, text, r->em, room);
	memset(mask_buf, 0, (size_t)w * h);
	int ox = r->align == A_L ? pad : r->align == A_R ? w - pad - tw - (dash ? 8 : 0) : (w - tw) / 2;
	if (ox < 0) ox = 0;
	langpic_mask(mask_buf, w, mh, ox, text, r->em, room);
	if (dash)
		for (int j = mh / 2; j < mh / 2 + 2 && j < mh; j++)
			for (int i = w - pad - 6; i < w - pad && i >= 0; i++) mask_buf[j * w + i] = 1;
	memset(cell_buf, 0, (size_t)w * h * 2);
	langpic_outline(cell_buf, mask_buf, w, mh, fill, edge, outline);
	if (underline) for (int j = h - 5; j < h - 3; j++)
		for (int i = ox - 4 > 0 ? ox - 4 : 0; i < ox + tw + 6 && i < w; i++) cell_buf[j * w + i] = fill;
	for (int j = 0; j < h; j++)
		for (int i = 0; i < w; i++)
			if (cell_buf[j * w + i]) s->px[(size_t)(y + j) * s->w + x + i] = cell_buf[j * w + i];
}

static void paint(Surface *s, const Rep *r)
{
	int x = r->x, y = r->y, w = r->w, h = r->h;
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > s->w) w = s->w - x;
	if (y + h > s->h) h = s->h - y;
	if (w <= 0 || h <= 0) return;
	uint16_t fill, edge; int has_edge;
	sample(s, x, y, w, h, &fill, &edge, &has_edge);
	if (r->flags & F_WHITE) fill = gfx_rgb(240, 240, 240);
	const int outline = has_edge ? r->outline : 0;
	for (int j = 0; j < h; j++) memset(s->px + (size_t)(y + j) * s->w + x, 0, (size_t)w * 2);
	const char *text = L(r->id, r->en);
	if (r->flags & F_LINES) {
		int lines = 1;
		for (const char *p = text; *p; p++) if (*p == '|') lines++;
		const int pitch = h / lines;
		char line[200]; int n = 0;
		for (const char *p = text; ; ) {
			const char *end = strchr(p, '|');
			const size_t len = end ? (size_t)(end - p) : strlen(p);
			if (len < sizeof(line)) {
				memcpy(line, p, len); line[len] = 0;
				paint_line(s, r, x, y + n * pitch, w, pitch, line, fill, edge, outline, 0);
			}
			n++;
			if (!end) break;
			p = end + 1;
		}
		return;
	}
	paint_line(s, r, x, y, w, h, text, fill, edge, outline, r->flags & F_UL);
}

/* the stage-clear bonus lines: the words, then the orange "1UP" that was there, put after them */
static int is_orange(uint16_t c)
{
	const int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
	return r >= 200 && g >= 60 && g <= 190 && b <= 90;
}

static void bonus(Surface *s, int y, int h, const char *id, const char *en)
{
	static uint16_t up[64 * 40];
	if (y + h > s->h || h > 40) return;
	int x0 = s->w, x1 = -1;
	for (int j = 0; j < h; j++)
		for (int i = 20; i < s->w; i++)
			if (is_orange(s->px[(size_t)(y + j) * s->w + i])) { if (i < x0) x0 = i; if (i > x1) x1 = i; }
	if (x1 < 0) return;
	x0 -= 3; x1 += 3;
	const int upw = x1 - x0 + 1;
	if (upw > 64) return;
	for (int j = 0; j < h; j++)
		for (int i = 0; i < upw; i++) {
			const uint16_t c = s->px[(size_t)(y + j) * s->w + x0 + i];
			const int r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
			up[j * upw + i] = (r >= 80 && b <= 90 && g <= r) ? c : 0;     /* the orange and its dark ring, not the old letters' */
		}
	for (int j = 0; j < h; j++) memset(s->px + (size_t)(y + j) * s->w + 20, 0, (size_t)(s->w - 20) * 2);
	static uint8_t m[MAXW * 40];
	static uint16_t cell[MAXW * 40];
	memset(m, 0, sizeof(m)); memset(cell, 0, sizeof(cell));
	const int tx = 52;
	const int room = s->w - 4 - tx - (upw + 14) - 8;       /* the "1UP" goes after the words, inside the picture */
	const int tw = langpic_mask(m, MAXW, h, 4, L(id, en), 17, room);
	langpic_outline(cell, m, MAXW, h, 0xFFFF, gfx_rgb(0, 0, 128), O2);
	for (int j = 0; j < h; j++)
		for (int i = 0; i < tw + 10 && tx + i < s->w; i++)
			if (cell[j * MAXW + i]) s->px[(size_t)(y + j) * s->w + tx + i] = cell[j * MAXW + i];
	const int ux = tx + tw + 12;
	for (int j = 0; j < h; j++)
		for (int i = 0; i < upw && ux + i < s->w; i++)
			if (up[j * upw + i]) s->px[(size_t)(y + j) * s->w + ux + i] = up[j * upw + i];
}

static int ends_with(const char *s, const char *tail)
{
	const size_t n = strlen(s), t = strlen(tail);
	if (n < t) return 0;
	for (size_t i = 0; i < t; i++) {
		char a = s[n - t + i], b = tail[i];
		if (a >= 'a' && a <= 'z') a -= 32;
		if (b >= 'a' && b <= 'z') b -= 32;
		if (a != b) return 0;
	}
	return 1;
}

void langsheets_patch(const char *path, Surface *s)
{
	for (int k = 0; k < N(sheets); k++) {
		const Sheet *sh = &sheets[k];
		if (!ends_with(path, sh->pic) || s->w != sh->pw || (s->h != sh->ph && s->h != sh->ph_alt)) continue;
		for (int i = 0; i < sh->n; i++) {
			const Rep *r = &sh->reps[i];
			if (r->y + r->h > s->h) continue;       /* the older title picture is shorter */
			paint(s, r);
		}
		if (!strcmp(sh->pic, "STAGE.PNG")) {
			bonus(s, 156, 28, "sc.nodamage", "NO DAMAGE!! GOOD!!");
			bonus(s, 184, 28, "sc.noweapon", "NO WEAPON!! GREAT!!");
		}
	}
}
