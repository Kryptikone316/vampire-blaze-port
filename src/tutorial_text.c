/* The tutorial's words. In the Steam release they are pictures (STZ1.PNG: 52 boxes of 96 rows, each with one to
 * three lines, and small icons inside the lines) in an English that is hard to follow. The port draws them anew
 * into the same picture when it is loaded, in its own font, with the icons written as words (D-pad, JUMP, ATTACK,
 * GUARD) so that they fit the handheld's buttons too. This table is the one place to translate them.
 * "|" starts a new line; "^" switches red on and off (as the original does for the missiles that can be guarded).
 * "{n}" puts in the n-th small picture (button, D-pad, candle...) that the original box had, cut out of the picture
 * before it is cleared: numbered by line, then from the left (the table `icons` says where they are).
 * Boxes are 96 rows apart, but the strip has a stray mark inside box 11, so from "Next, let's learn about
 * attacking!" on every box is one place earlier than its number in the original's order (no box 12). */
#include "engine.h"
#include "lang.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BOX_H = 96, BOXES = 52, TEXT_X = 26, CLEAR_X0 = 15, CLEAR_X1 = 431, LINE_W = 404 };


typedef struct { short x, y, w, h; } IconRect;
enum { MAX_ICONS = 5 };
/* where the original's small pictures are, per box (found by looking for pixels that are not pure white) */
static const IconRect icons[BOXES][MAX_ICONS + 1] = {
	[4] = { {140, 53, 17, 17} },
	[6] = { {127, 50, 17, 17}, {192, 55, 13, 12} },
	[8] = { {339, 22, 17, 17} },
	[9] = { {381, 33, 17, 17}, {406, 33, 17, 17} },
	[10] = { {318, 21, 17, 17} },
	[13] = { {315, 22, 13, 12} },
	[14] = { {181, 18, 16, 26} },
	[16] = { {28, 19, 22, 20} },
	[17] = { {112, 25, 9, 10} },
	[18] = { {125, 48, 16, 26} },
	[19] = { {120, 35, 24, 23} },
	[20] = { {333, 43, 36, 35} },
	[21] = { {179, 57, 13, 12} },
	[22] = { {233, 45, 74, 16} },
	[23] = { {145, 65, 13, 12} },
	[24] = { {401, 47, 13, 12} },
	[26] = { {329, 76, 54, 4} },
	[28] = { {295, 31, 16, 26}, {384, 31, 24, 22} },
	[29] = { {251, 15, 23, 23}, {205, 52, 13, 12} },
	[31] = { {161, 51, 13, 12} },
	[34] = { {388, 29, 13, 12} },
	[35] = { {290, 22, 16, 24}, {379, 19, 24, 23} },
	[36] = { {225, 44, 17, 17}, {248, 48, 13, 12} },
	[37] = { {408, 18, 10, 10}, {174, 71, 10, 10} },
	[39] = { {51, 47, 17, 17}, {74, 49, 13, 12} },
	[41] = { {109, 10, 17, 17}, {132, 14, 13, 12}, {249, 14, 13, 12}, {287, 10, 17, 17}, {310, 12, 13, 12} },
	[42] = { {218, 41, 13, 12}, {249, 41, 13, 12} },
	[48] = { {120, 47, 16, 26} },
	[49] = { {287, 13, 13, 12}, {234, 40, 13, 12}, {178, 68, 13, 12} },
};

static const char *const text_en[BOXES] = {
	[1]  = "Welcome to the tutorial mode.|Are you the candidate?",
	[2]  = "We have heard about you from the big boss.|This time, you have a special mission.",
	[3]  = "We would like to put you to the test.",
	[4]  = "First, walking practice.|Walk with the D-pad {1}.",
	[5]  = "Very good!!",
	[6]  = "Next, jumping.|Hold the D-pad {1} and press JUMP {2}.",
	[7]  = "Great!!|If you fall into a deep hole,|you lose a life.",
	[8]  = "You can climb stairs: stand near them|and press Up on the D-pad {1}.",
	[9]  = "On the stairs, walk with the D-pad {1}{2}.",
	[10] = "To go down, press Down on the D-pad {1}|near the stairs that lead downward.",
	[11] = "You cannot jump while on the stairs.|Be careful.",
	[12] = "Next, let's learn about attacking!",
	[13] = "Press ATTACK {1} to attack.|Please do some practice swings!",
	[14] = "If you break a candle {1},|items will come out of it.",
	[15] = "Please take the item.",
	[16] = "{1} This item raises your score!",
	[17] = "A crystal {1} brings out the power of your|weapon. I'll explain more about it later.",
	[18] = "This part is about the weapon panel.|Destroy the candle {1}.",
	[19] = "Take the weapon panel {1}!",
	[20] = "Well done! You got a new weapon!|Your weapon is shown in the ring {1}.",
	[21] = "Next is combat. Hit the enemy|with your weapon: press ATTACK {1}.",
	[22] = "You are hurt when an enemy hits you.|When the life gauge {1}|is empty, you lose a life.",
	[23] = "Wait a minute!|That enemy throws missiles.|Use GUARD {1} in a case like this. Try it!",
	[24] = "That is a guard.|Guarding {1} stops the enemy's attack.",
	[25] = "The missile is slow. Stay calm.",
	[26] = "Great! Now fight back!|While guarding, watch the remaining|amount in your guard gauge {1}.",
	[27] = "^Glowing red missiles^ can be guarded.",
	[28] = "Now I will tell you about \"avoiding\".|Break the candle {1} and take the weapon {2}.|Then please go on.",
	[29] = "With a weapon like this {1}, the GUARD {2}|button \"avoids\" instead. Try it!",
	[30] = "\"Avoiding\" completely evades an enemy's|attack, but the gauge must be full first.|It is difficult...",
	[31] = "Can you avoid the bat?|The trick is to press GUARD {1} as it comes close.",
	[32] = "Bats are coming!",
	[33] = "You can avoid enemies that are not|glowing red, too. That is the|difference from guarding.",
	[34] = "Pressing avoid during ATTACK {1}|cancels the attack.",
	[35] = "Break the candle {1} below, take the weapon {2}.|Then please go on.",
	[36] = "Now I will teach you the special attack.|Press the D-pad {1} and ATTACK {2} together.",
	[37] = "That's it. A special attack uses crystals {1},|so keep an eye on how many {2} you have.",
	[38] = "Some weapons, like the axe, can also reach|enemies in high places, for example on a roof.|Isn't that convenient?",
	[39] = "Next, the extra attack.|Press the D-pad {1} and ATTACK {2} while jumping!",
	[40] = "Great!|It is a little difficult, but it is a|useful technique. Do not forget it.",
	[41] = "Special: D-pad {1} + ATTACK {2}|Extra: JUMP {3} + D-pad {4} + ATTACK {5}|Each weapon has its own. Keep practicing!",
	[42] = "Oh, and one more thing:|JUMP {1} + ATTACK {2} while picking up a weapon|cancels it. Please remember this.",
	[43] = "Next is a challenging technique.|Can you jump over a big hole?",
	[44] = "Is it difficult?|The trick is to jump with momentum.",
	[45] = "Good job!!|This is difficult, but it is an|important technique.",
	[46] = "To check how well you jump,|try jumping!!",
	[47] = "Hmm.|It looks like there is no problem.",
	[48] = "Next, please attack a high place.|Destroy the candle {1}.",
	[49] = "Try pressing ATTACK {1} right after JUMP {2}.|Press ATTACK {3} quickly.",
	[50] = "Great! This technique is important.|Please keep practicing.",
	[51] = "The test is over. You did well!|If there is no problem, I will report|to the big boss. Good luck!!!",
};

/* the box's words in the chosen language (lang/ui.<language>.txt, "tut.<box>"), else the English above */
static const char *box_text(int box)
{
	char id[16];
	snprintf(id, sizeof(id), "tut.%d", box);
	return L(id, text_en[box]);
}

/* a small picture cut out of the box before it is cleared */
typedef struct { int w, h; uint16_t px[74 * 36]; } Icon;

/* draws one line (with ^ and {n}) at (TEXT_X, y); returns its width in pixels. With dst NULL, only measures */
static int put_line(Surface *dst, int y, const char *line, const Icon *icon, int icons, int *red, int size)
{
	int x = TEXT_X;
	char piece[160];
	for (const char *q = line; *q; ) {
		if (*q == '{') {
			const int n = atoi(q + 1);
			while (*q && *q != '}') q++;
			if (*q == '}') q++;
			if (n >= 1 && n <= icons) {
				const Icon *ic = &icon[n - 1];
				if (dst) {
					const int top = y + 9 - ic->h / 2;
					for (int j = 0; j < ic->h; j++)
						for (int i = 0; i < ic->w; i++) {
							const uint16_t v = ic->px[j * ic->w + i];
							const int px = x + i, py = top + j;
							if (v && px < dst->w && py >= 0 && py < dst->h) dst->px[(size_t)py * dst->w + px] = v;
						}
				}
				x += ic->w + 2;
			}
			continue;
		}
		size_t k = 0;
		while (q[k] && q[k] != '^' && q[k] != '{' && k < sizeof(piece) - 1) { piece[k] = q[k]; k++; }
		piece[k] = 0;
		if (k) {
			if (dst) zg_text(dst, x, y + (16 - size) / 2, size, *red ? gfx_rgb(255, 40, 40) : gfx_rgb(255, 255, 255), piece);
			x += zg_text_width(size, piece);
		}
		q += k;
		if (*q == '^') { *red = !*red; q++; }
	}
	return x - TEXT_X;
}

static void put_box(Surface *s, int box, const char *text)
{
	const int y0 = box * BOX_H;
	if (y0 + BOX_H > s->h) return;
	/* cut out the small pictures first */
	static Icon icon[MAX_ICONS];
	int nicons = 0;
	for (; nicons < MAX_ICONS && icons[box][nicons].w; nicons++) {
		const IconRect *r = &icons[box][nicons];
		Icon *ic = &icon[nicons];
		ic->w = r->w;
		ic->h = r->h;
		for (int j = 0; j < r->h; j++)
			memcpy(ic->px + j * r->w, s->px + (size_t)(y0 + r->y + j) * s->w + r->x, (size_t)r->w * 2);
	}
	/* the corner marks sit at the top and bottom of the box, at the very left and right: between them, a word
	 * of the original may start right at the left edge */
	for (int y = 0; y < BOX_H - 2; y++) {
		const int edge = y >= 18 && y < 78;
		const int x0 = edge ? 2 : CLEAR_X0, x1 = edge ? s->w - 3 : CLEAR_X1;
		memset(s->px + (size_t)(y0 + y) * s->w + x0, 0, (size_t)(x1 - x0 + 1) * 2);
	}
	char line[160];
	int lines = 1;
	for (const char *p = text; *p; p++) if (*p == '|') lines++;
	/* a translation that is too long for the box is set in the small size, all of its lines */
	int size = 16;
	for (const char *p = text; size == 16; ) {
		const char *end = strchr(p, '|');
		const size_t len = end ? (size_t)(end - p) : strlen(p);
		if (len < sizeof(line)) {
			int r = 0;
			memcpy(line, p, len); line[len] = 0;
			if (put_line(NULL, 0, line, icon, nicons, &r, 16) > LINE_W) size = 10;
		}
		if (!end) break;
		p = end + 1;
	}
	static const int tops3[3] = { 8, 35, 62 }, tops2[2] = { 22, 49 }, top1 = 36;
	int n = 0, red = 0;
	for (const char *p = text; ; ) {
		const char *end = strchr(p, '|');
		const size_t len = end ? (size_t)(end - p) : strlen(p);
		if (len < sizeof(line)) {
			memcpy(line, p, len);
			line[len] = 0;
			put_line(s, y0 + (lines == 1 ? top1 : lines == 2 ? tops2[n] : tops3[n % 3]), line, icon, nicons, &red, size);
		}
		n++;
		if (!end) break;
		p = end + 1;
	}
}

/* called with the picture when it has just been loaded */
void zg_tutorial_text(Surface *s)
{
	if (s->w != 448 || s->h != 5120) return;
	for (int box = 1; box < BOXES; box++)
		if (text_en[box]) put_box(s, box, box_text(box));
}

/* the widest line of every box, in pixels, for checking that they fit (tools) */
int zg_tutorial_text_widest(int box)
{
	if (box < 1 || box >= BOXES || !text_en[box]) return 0;
	Icon icon[MAX_ICONS];
	int nicons = 0;
	for (; nicons < MAX_ICONS && icons[box][nicons].w; nicons++) { icon[nicons].w = icons[box][nicons].w; icon[nicons].h = icons[box][nicons].h; }
	int widest = 0, red = 0;
	char line[160];
	for (const char *p = text_en[box]; ; ) {
		const char *end = strchr(p, '|');
		const size_t len = end ? (size_t)(end - p) : strlen(p);
		if (len < sizeof(line)) {
			memcpy(line, p, len);
			line[len] = 0;
			const int w = put_line(NULL, 0, line, icon, nicons, &red, 16);
			if (w > widest) widest = w;
		}
		if (!end) break;
		p = end + 1;
	}
	return widest;
}
