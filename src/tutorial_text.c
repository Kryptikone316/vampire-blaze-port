/* The tutorial's words. In the Steam release they are pictures (STZ1.PNG: 52 boxes of 96 rows, each with one to
 * three lines, and small icons inside the lines) in an English that is hard to follow. The port draws them anew
 * into the same picture when it is loaded, in its own font, with the icons written as words (D-pad, JUMP, ATTACK,
 * GUARD) so that they fit the handheld's buttons too. This table is the one place to translate them.
 * "|" starts a new line; "^" switches red on and off (as the original does for the missiles that can be guarded). */
#include "engine.h"

#include <string.h>

enum { BOX_H = 96, BOXES = 53, TEXT_X = 26, CLEAR_X0 = 15, CLEAR_X1 = 431, LINE_W = 404 };

static const char *const text_en[BOXES] = {
	[1]  = "Welcome to the tutorial mode.|Are you the candidate?",
	[2]  = "We have heard about you from the big boss.|This time, you have a special mission.",
	[3]  = "We would like to put you to the test.",
	[4]  = "First, walking practice.|Walk with the D-pad.",
	[5]  = "Very good!!",
	[6]  = "Next, jumping.|Hold the D-pad and press JUMP.",
	[7]  = "Great!!|If you fall into a deep hole,|you lose a life.",
	[8]  = "You can climb stairs: stand near them|and press Up on the D-pad.",
	[9]  = "On the stairs, walk with the D-pad.",
	[10] = "To go down, press Down on the D-pad|near the stairs that lead downward.",
	[11] = "You cannot jump while on the stairs.|Be careful.",
	[13] = "Next, let's learn about attacking!",
	[14] = "Press ATTACK to attack.|Please do some practice swings!",
	[15] = "If you break a candle,|items will come out of it.",
	[16] = "Please take the item.",
	[17] = "This item raises your score!",
	[18] = "A crystal brings out the power of your|weapon. I'll explain more about it later.",
	[19] = "This part is about the weapon panel.|Destroy the candle.",
	[20] = "Take the weapon panel!",
	[21] = "Well done! You got the chain!|Your weapon is shown in the ring.",
	[22] = "Next is combat. Hit the enemy|with your weapon: press ATTACK.",
	[23] = "You are hurt when an enemy hits you.|When your life gauge is empty, you lose a life.",
	[24] = "Wait a minute!|That enemy throws missiles.|Use GUARD in a case like this. Try it!",
	[25] = "That is a guard.|Guarding stops the enemy's attack.",
	[26] = "The missile is slow. Stay calm.",
	[27] = "Great! Now fight back!|While guarding, watch the remaining|amount in your guard gauge.",
	[28] = "^Glowing red missiles^ can be guarded.",
	[29] = "Now I will tell you about \"avoiding\".|Break the candle below and take the weapon.|Then please go on.",
	[30] = "With a weapon like this, the GUARD|button \"avoids\" instead. Try it!",
	[31] = "\"Avoiding\" completely evades an enemy's|attack, but the gauge must be full first.|It is difficult...",
	[32] = "Can you avoid the bat?|The trick is to press GUARD as it comes close.",
	[33] = "Bats are coming!",
	[34] = "You can avoid enemies that are not|glowing red, too. That is the|difference from guarding.",
	[35] = "Pressing avoid during ATTACK|cancels the attack.",
	[36] = "Break the candle below and take the axe.|Then please go on.",
	[37] = "Now I will teach you the special attack.|Press the D-pad and ATTACK together.",
	[38] = "That's it. A special attack uses crystals,|so keep an eye on how many you have.",
	[39] = "The axe can also reach enemies in high|places, for example on a roof.|Isn't that convenient?",
	[40] = "Next, the extra attack.|Press the D-pad and ATTACK while jumping!",
	[41] = "Great!|It is a little difficult, but it is a|useful technique. Do not forget it.",
	[42] = "Special: D-pad + ATTACK|Extra: JUMP + D-pad + ATTACK|Each weapon has its own. Keep practicing!",
	[43] = "Oh, and one more thing:|JUMP + ATTACK while picking up a weapon|cancels it. Please remember this.",
	[44] = "Next is a challenging technique.|Can you jump over a big hole?",
	[45] = "Is it difficult?|The trick is to jump with momentum.",
	[46] = "Good job!!|This is difficult, but it is an|important technique.",
	[47] = "To check how well you jump,|try jumping!!",
	[48] = "Hmm.|It looks like there is no problem.",
	[49] = "Next, please attack a high place.|Destroy the candle.",
	[50] = "Try pressing ATTACK right after JUMP.|Press ATTACK quickly.",
	[51] = "Great! This technique is important.|Please keep practicing.",
	[52] = "The test is over. You did well!|If there is no problem, I will report|to the big boss. Good luck!!!",
};

/* the baked font has no italic; text goes in as it is */
static void put_box(Surface *s, int box, const char *text)
{
	const int y0 = box * BOX_H;
	if (y0 + BOX_H > s->h) return;
	for (int y = 0; y < BOX_H - 2; y++)
		memset(s->px + (size_t)(y0 + y) * s->w + CLEAR_X0, 0, (CLEAR_X1 - CLEAR_X0 + 1) * 2);
	char line[160];
	int lines = 1;
	for (const char *p = text; *p; p++) if (*p == '|') lines++;
	static const int tops3[3] = { 8, 35, 62 }, tops2[2] = { 22, 49 }, top1 = 36;
	int n = 0, red = 0;
	for (const char *p = text; ; ) {
		const char *end = strchr(p, '|');
		const size_t len = end ? (size_t)(end - p) : strlen(p);
		if (len < sizeof(line)) {
			memcpy(line, p, len);
			line[len] = 0;
			const int y = y0 + (lines == 1 ? top1 : lines == 2 ? tops2[n] : tops3[n % 3]);
			int x = TEXT_X;
			char piece[160];
			for (const char *q = line; *q; ) {
				size_t k = 0;
				while (q[k] && q[k] != '^' && k < sizeof(piece) - 1) { piece[k] = q[k]; k++; }
				piece[k] = 0;
				if (k) {
					zg_text(s, x, y, 16, red ? gfx_rgb(255, 40, 40) : gfx_rgb(255, 255, 255), piece);
					x += zg_text_width(16, piece);
				}
				q += k;
				if (*q == '^') { red = !red; q++; }
			}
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
		if (text_en[box]) put_box(s, box, text_en[box]);
}

/* the widest line of every box, in pixels, for checking that they fit (tools) */
int zg_tutorial_text_widest(int box)
{
	if (box < 1 || box >= BOXES || !text_en[box]) return 0;
	int widest = 0;
	char line[160];
	for (const char *p = text_en[box]; ; ) {
		const char *end = strchr(p, '|');
		const size_t len = end ? (size_t)(end - p) : strlen(p);
		size_t k = 0;
		for (size_t i = 0; i < len && k < sizeof(line) - 1; i++) if (p[i] != '^') line[k++] = p[i];
		line[k] = 0;
		const int w = zg_text_width(16, line);
		if (w > widest) widest = w;
		if (!end) break;
		p = end + 1;
	}
	return widest;
}
