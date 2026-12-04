/* PC build with no window: for checking pictures and for comparing with the
 * original under Wine. COD_DUMP=<folder> saves every COD_DUMP_EVERY'th frame. */
#include "../PHL.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Button btnUp, btnDown, btnLeft, btnRight;
Button btnA, btnB, btnX, btnY, btnL, btnR;
Button btnStart, btnSelect;

static uint16_t frame[SCREEN_W * SCREEN_H];
static long presented;
static int quit;

int  PHL_Init(void)     { return 0; }
void PHL_Deinit(void)   { fprintf(stderr, "host: %ld frames presented\n", presented); }
int  PHL_MainLoop(void) { return !quit; }
void PHL_GameQuit(void) { quit = 1; }
/* VB_SCRIPT="from-to:up+a,..." (lb, rb: the shoulder buttons) presses buttons for pictures from..to (counted from 1), for tests */
static void set(Button *b, int down) { b->pressed = down && !b->held; b->released = !down && b->held; b->held = down; }
void PHL_ScanInput(void)
{
	static long picture;
	const char *spec = getenv("VB_SCRIPT");
	int up = 0, down = 0, left = 0, right = 0, a = 0, b = 0, x = 0, y = 0, start = 0, select = 0, l1 = 0, r1 = 0;
	picture++;
	for (const char *p = spec; p && *p; ) {
		long from, to; int n = 0; char names[96];
		if (sscanf(p, "%ld-%ld:%95[a-z+]%n", &from, &to, names, &n) == 3 && picture >= from && picture <= to) {
			up |= strstr(names, "up") != NULL; down |= strstr(names, "down") != NULL; left |= strstr(names, "left") != NULL;
			right |= strstr(names, "right") != NULL; start |= strstr(names, "start") != NULL; select |= strstr(names, "select") != NULL;
			x |= strstr(names, "x") != NULL; y |= strstr(names, "y") != NULL; l1 |= strstr(names, "lb") != NULL; r1 |= strstr(names, "rb") != NULL;
			for (char *q = names; *q; q++) { if (*q == 'a' && (q == names || q[-1] == '+') && (q[1] == '+' || !q[1])) a = 1; if (*q == 'b' && (q == names || q[-1] == '+') && (q[1] == '+' || !q[1])) b = 1; }
		}
		const char *c = strchr(p, ',');
		if (!c) break;
		p = c + 1; (void)n;
	}
	set(&btnUp, up); set(&btnDown, down); set(&btnLeft, left); set(&btnRight, right);
	set(&btnL, l1); set(&btnR, r1); set(&btnA, a); set(&btnB, b); set(&btnX, x); set(&btnY, y); set(&btnStart, start); set(&btnSelect, select);
}
uint16_t *PHL_Framebuffer(void) { return frame; }
/* no sound here: tools/headless.c writes the mixer's output to a file instead */
int  PHL_AudioStart(void (*mix)(int16_t *stereo, int frames)) { (void)mix; return -1; }
void PHL_AudioStop(void) { }
void PHL_AudioStats(PhlAudioStats *out) { out->underruns = out->dropped = 0; out->mix_cpu_ns = 0; }

void PHL_Present(void)
{
	const char *dir = getenv("COD_DUMP"), *every = getenv("COD_DUMP_EVERY");
	long n = every ? atol(every) : 600;
	presented++;
	if (!dir || n <= 0 || presented % n) return;
	char path[512];
	snprintf(path, sizeof(path), "%s/frame%06ld.ppm", dir, presented);
	FILE *f = fopen(path, "wb");
	if (!f) return;
	fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
	for (long i = 0; i < SCREEN_W * SCREEN_H; i++) {
		unsigned v = frame[i], r = v >> 11, g = (v >> 5) & 63, b = v & 31;
		fputc((r << 3) | (r >> 2), f);
		fputc((g << 2) | (g >> 4), f);
		fputc((b << 3) | (b >> 2), f);
	}
	fclose(f);
}
