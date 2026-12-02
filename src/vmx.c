/* Script commands Castle of Demon does not use, found in Vampire Blaze (ZG-Engine 1.6.1b2).
 * Numbers and names are ZGE's (func.csv); behaviour is as read from Vampireblaze.exe.
 * zg_vm_extra() is asked first by the command interpreter in vm.c: 1 = handled. */
#include "engine.h"
#include "data.h"
#include "PHL.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "trig.h"

#define GET(v)       zg_var_get(g, self, (v))
#define SET(v, x)    zg_var_set(g, self, (v), (x))
#define NUMBER(n)    ((float)((n) * 0.01))
#define VALUE(v, n)  ((v) ? GET(v) : NUMBER(n))
#define INDEX(v, n)  ((v) ? (int)GET(v) : (n))
#define JUMP(line)   zg_seti(g, self, R_PC, (line) - 1)

static int event_ok(const ZgGame *g, int id) { return id >= 0 && id < g->scene.total; }

/* ---- global data files: scene number + g0..g99 (the original's "save<n>.dat", 404 bytes).
 * Ours are "gdata<n>.dat" in the save folder; the shipped save1.dat is the starting point. */
typedef struct { int32_t scene; int32_t g[100]; } GlobalFile;

static void gfile_name(const ZgGame *g, int n, char *out, size_t size)
{
	snprintf(out, size, "%s/gdata%d.dat", g->save_dir ? g->save_dir : ".", n);
}

/* 1 if there was a file (or the shipped one) */
static int gfile_read(const ZgGame *g, int n, GlobalFile *f)
{
	char path[512];
	uint8_t raw[404];
	gfile_name(g, n, path, sizeof(path));
	FILE *fp = fopen(path, "rb");
	size_t got = fp ? fread(raw, 1, sizeof(raw), fp) : 0;
	if (fp) fclose(fp);
	if (got != sizeof(raw)) {
		char name[32];
		snprintf(name, sizeof(name), "save%d.dat", n);
		long len;
		uint8_t *shipped = data_load(name, &len);
		if (!shipped || len < (long)sizeof(raw)) { free(shipped); return 0; }
		memcpy(raw, shipped, sizeof(raw));
		free(shipped);
	}
	f->scene = zg_int(raw, 0);
	for (int i = 0; i < 100; i++) f->g[i] = zg_int(raw, 4 + i * 4);
	return 1;
}

static int gfile_write(const ZgGame *g, int n, const GlobalFile *f)
{
	char path[512];
	uint8_t raw[404];
	for (int i = 0; i < 101; i++) {
		const int32_t v = i == 0 ? f->scene : f->g[i - 1];
		raw[i * 4] = (uint8_t)v; raw[i * 4 + 1] = (uint8_t)(v >> 8);
		raw[i * 4 + 2] = (uint8_t)(v >> 16); raw[i * 4 + 3] = (uint8_t)((uint32_t)v >> 24);
	}
	gfile_name(g, n, path, sizeof(path));
	FILE *fp = fopen(path, "wb");
	if (!fp) return 0;
	const int ok = fwrite(raw, 1, sizeof(raw), fp) == sizeof(raw);
	fclose(fp);
	return ok;
}

int zg_vm_extra(ZgGame *g, int self, int op, const int32_t *arg)
{
	const int a = arg[0], b = arg[1], c = arg[2], d = arg[3];
	switch (op) {
	case 16: {      /* cnt_goto: variable a counts up to b: below it, count and go to line c;
	                 * at it, go to line d (no count) */
		const int n = (int)GET(a);
		if (n < b) {
			SET(a, (float)(n + 1));
			JUMP(c);
		} else if (d) {
			JUMP(d);
		}
		return 1;
	}
	case 68: {      /* show_num: variable c = digit number b (1 = ones) of variable a;
	                 * cRetVal 0 if that digit is a leading zero (not the ones) */
		static const int ten[12] = { 1, 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000,
		                             100000000, 1000000000, 0 };
		int v = (int)GET(a);
		if (v < 0) v = -v;
		const int at = b < 0 || b > 10 ? 1 : b;
		SET(c, (float)((v / ten[at]) % 10));
		zg_seti(g, self, R_RETVAL, ten[at] <= v || ten[at] <= ten[1] ? 1 : 0);
		return 1;
	}
	case 74: {      /* let2: variable a of the event named by variable d = variable b, or c */
		const int e = (int)GET(d);
		const float v = VALUE(b, c);
		if (event_ok(g, e)) zg_var_set(g, e, a, v);
		return 1;
	}
	case 89: {      /* active_num: how many characters of events a..b are active; to variable c */
		int n = 0;
		for (int e = a; e <= b && event_ok(g, e); e++)
			if (zg_geti(g, e, R_STATE) == ZG_ACTIVE && zg_geti(g, e, R_KIND) == ZG_KIND_CHAR) n++;
		zg_seti(g, self, R_RETVAL, 0);
		if (c) SET(c, (float)n);
		zg_seti(g, self, R_RETVAL, n);
		return 1;
	}
	case 141:       /* abs */
		SET(a, GET(b) < 0 ? -GET(b) : GET(b));
		return 1;
	case 139: {     /* get_prev_data: read global file a (or var b): cRetVal = its scene (0: none);
	                 * variable c = the file's global d */
		GlobalFile f;
		const int n = INDEX(b, a);
		zg_seti(g, self, R_RETVAL, 0);
		if (!gfile_read(g, n, &f)) return 1;
		zg_seti(g, self, R_RETVAL, f.scene);
		if (c && d >= 500 && d <= 599) SET(c, (float)f.g[d - 500]);
		return 1;
	}
	case 176: {     /* save_g_data: file a (or var b) keeps global c = variable d */
		GlobalFile f;
		const int n = INDEX(b, a);
		zg_seti(g, self, R_RETVAL, 0);
		if (!gfile_read(g, n, &f)) {
			memset(&f, 0, sizeof(f));
			f.scene = -1;
		}
		if (d && c >= 500 && c <= 599) f.g[c - 500] = (int32_t)GET(d);
		zg_seti(g, self, R_RETVAL, gfile_write(g, n, &f));
		return 1;
	}
	case 48: {      /* 256way: move in direction a (or var b) of 256 at speed c (or var d) */
		const int dir = INDEX(b, a) & 255;
		const float speed = VALUE(d, c);
		zg_setf(g, self, R_XADD, (float)((double)zg_dir_x(256, dir) * speed * 0.0001));
		zg_setf(g, self, R_YADD, (float)((double)zg_dir_y(256, dir) * speed * 0.0001));
		zg_seti(g, self, R_MANGLE, dir);
		zg_setf(g, self, R_MSPEED, speed);
		return 1;
	}
	case 85: {      /* char_move_vec: step along cMAngle (256 ways) at cMSpeed */
		const int dir = zg_geti(g, self, R_MANGLE) & 255;
		const float speed = zg_getf(g, self, R_MSPEED);
		zg_seti(g, self, R_MANGLE, dir);
		zg_setf(g, self, R_XNPOS, (float)((double)zg_dir_x(256, dir) * speed * 0.0001) + zg_getf(g, self, R_XNPOS));
		zg_setf(g, self, R_YNPOS, (float)((double)zg_dir_y(256, dir) * speed * 0.0001) + zg_getf(g, self, R_YNPOS));
		return 1;
	}
	case 55: {      /* 256angle: variable c = the way to event a (or var b), 256 ways */
		const int target = INDEX(b, a);
		if (!event_ok(g, target)) return 1;
		float dx, dy;
		if (target == self) {
			dx = zg_getf(g, self, R_XPOS) - zg_getf(g, self, R_XNPOS);
			dy = zg_getf(g, self, R_YPOS) - zg_getf(g, self, R_YNPOS);
		} else {
			dx = (float)zg_geti(g, target, R_CENTX) + zg_getf(g, target, R_XNPOS)
			     - ((float)zg_geti(g, self, R_CENTX) + zg_getf(g, self, R_XNPOS));
			dy = (float)zg_geti(g, target, R_CENTY) + zg_getf(g, target, R_YNPOS)
			     - ((float)zg_geti(g, self, R_CENTY) + zg_getf(g, self, R_YNPOS));
		}
		SET(c, (float)zg_direction((int)dx, (int)dy, 256));
		return 1;
	}
	case 82: {      /* slp_active: put active characters of events a..b to sleep, at most c (0: all);
	                 * d: they start again from their first step */
		int n = 0;
		for (int e = a; e <= b && event_ok(g, e); e++) {
			if (zg_geti(g, e, R_STATE) != ZG_ACTIVE || zg_geti(g, e, R_KIND) != ZG_KIND_CHAR) continue;
			zg_seti(g, e, R_STATE, ZG_SLEEP);
			if (d) zg_seti(g, e, R_SCRCNT, 0);
			if (++n == c) break;
		}
		return 1;
	}
	case 81: {      /* anim_no_loop: like anim_loop, but stays on the last frame (cRetVal 0 there) */
		zg_seti(g, self, R_RETVAL, 0);
		if (zg_geti(g, self, R_ANIMID) && zg_geti(g, self, R_STATE) != ZG_SLEEP) zg_animate_hold(g, self);
		return 1;
	}
	case 94:        /* stop_sound: effect a (or var b), played in a loop */
		zg_audio(g, AUDIO_STOP_SFX, INDEX(b, a), 0);
		return 1;
	case 95:        /* stop_music (the original's midi) */
	case 124:       /* play_music: midi, not used here */
		return 1;
	case 121: {     /* let_sync: variable a, b = the parent's cXadd, cYadd; cRetVal: parent active */
		const int p = self + zg_geti(g, self, R_PARENT);
		if (event_ok(g, p)) {
			SET(a, zg_getf(g, p, R_XADD));
			SET(b, zg_getf(g, p, R_YADD));
		}
		zg_seti(g, self, R_RETVAL, event_ok(g, p) && zg_geti(g, p, R_STATE) == ZG_ACTIVE);
		return 1;
	}
	case 180: {     /* act_sleep_chi: wake up to c sleeping characters of events a..b as children of this one */
		int n = 0;
		for (int e = a; e <= b && event_ok(g, e); e++) {
			if (zg_geti(g, e, R_STATE) != ZG_SLEEP || zg_geti(g, e, R_KIND) != ZG_KIND_CHAR) continue;
			zg_init_pos(g, e);
			zg_seti(g, e, R_PARENT, self - e);
			zg_seti(g, e, R_STATE, ZG_ACTIVE);
			zg_seti(g, e, R_ACTEVT, self);
			if (++n == c) break;
		}
		return 1;
	}
	case 186: {     /* get_array: variable a = element (var c, else d) of the array data event b;
	                 * the array goes on in the next events after 256 elements */
		zg_seti(g, self, R_RETVAL, 0);
		const int idx = c ? (int)GET(c) : d;
		if (idx < 0) return 1;
		const int e = b + idx / 256;
		if (!event_ok(g, e) || zg_geti(g, e, R_KIND) != 4) return 1;
		SET(a, zg_getf(g, e, 4 + (idx & 255) * 4));      /* the elements are floats */
		zg_seti(g, self, R_RETVAL, 1);
		return 1;
	}
	case 196: {     /* chg_mapcid: in the map of event a (0: this one), every chip var b becomes chip var c */
		TileMap *m = zg_event_map(g, a ? a : self);
		if (!m) return 1;
		const int from = (int)GET(b), to = (int)GET(c);
		for (long i = 0; i < (long)m->w * m->h; i++)
			if (m->cells[i] == (uint8_t)from) ((uint8_t *)m->cells)[i] = (uint8_t)to;
		return 1;
	}
	case 175: {     /* hit_rect: does this one's hit box (where it will be) touch the box a,b..c,d? */
		const float x = zg_getf(g, self, R_XNPOS), y = zg_getf(g, self, R_YNPOS);
		const int hit = !((float)zg_geti(g, self, 0x134) + x > (float)c || (float)zg_geti(g, self, 0x138) + y > (float)d
		                  || (float)zg_geti(g, self, 0x13c) + x < (float)a || (float)zg_geti(g, self, 0x140) + y < (float)b);
		zg_seti(g, self, R_RETVAL, hit);
		return 1;
	}
	case 187: {     /* get_systime: variables a.. = year, month, day, hour, minute, second, millisecond, weekday */
		time_t now = time(NULL);
		struct tm t;
		localtime_r(&now, &t);
		const int v[8] = { t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, 0, t.tm_wday };
		for (int i = 0; i < 8; i++) SET(a + i, (float)v[i]);
		return 1;
	}
	case 35: {      /* in_screen: keep this one inside the view of drawing event a (overhang b, c) */
		int x1 = 0, y1 = 0, x2 = SCREEN_W, y2 = SCREEN_H;
		if (a) {
			if (!event_ok(g, a) || zg_geti(g, a, R_SCRCNT) == 0) return 1;
			if (zg_geti(g, a, 0x08c)) {
				x1 = zg_geti(g, a, R_DRAWX1); y1 = zg_geti(g, a, R_DRAWY1);
				x2 = zg_geti(g, a, R_DRAWX2); y2 = zg_geti(g, a, R_DRAWY2);
			}
		}
		const float vx = zg_getf(g, a, R_XNPOS), vy = zg_getf(g, a, R_YNPOS);
		const float left = (float)(x1 - b) + vx, top = (float)(y1 - c) + vy;
		const float right = (float)(x2 + b) + vx, bottom = (float)(y2 + c) + vy;
		float x = zg_getf(g, self, R_XNPOS), y = zg_getf(g, self, R_YNPOS);
		if (left > x) { x = left; zg_seti(g, self, R_XADD, 0); }
		if (top > y) { y = top; zg_seti(g, self, R_YADD, 0); }
		if ((float)zg_geti(g, self, R_SXSIZ) + x > right) { x = right - (float)zg_geti(g, self, R_SXSIZ); zg_seti(g, self, R_XADD, 0); }
		if ((float)zg_geti(g, self, R_SYSIZ) + y > bottom) { y = bottom - (float)zg_geti(g, self, R_SYSIZ); zg_seti(g, self, R_YADD, 0); }
		zg_setf(g, self, R_XNPOS, x);
		zg_setf(g, self, R_YNPOS, y);
		return 1;
	}
	case 93:        /* hit_evt_act2: events a..b are pushed out of this one; sides met to variable c, mask d */
		SET(c, (float)zg_hit_rects_push(g, self, a, b, d));
		return 1;
	case 57: {      /* 128addway: add movement in direction a (or var b) of 128 at speed c (or var d) */
		const int dir = INDEX(b, a) & 127;
		const float speed = VALUE(d, c);
		zg_setf(g, self, R_XADD, (float)((double)zg_dir_x(256, dir * 2) * speed * 0.0001) + zg_getf(g, self, R_XADD));
		zg_setf(g, self, R_YADD, (float)((double)zg_dir_y(256, dir * 2) * speed * 0.0001) + zg_getf(g, self, R_YADD));
		zg_seti(g, self, R_MANGLE, dir * 2);
		zg_setf(g, self, R_MSPEED, speed);
		return 1;
	}
	case 113: {     /* 256add_way2: cXadd = cXadd x ratio (var d) + the step in direction a (or var b) at speed c */
		const int dir = INDEX(b, a) & 255;
		const float speed = NUMBER(c), ratio = GET(d);
		zg_setf(g, self, R_XADD, ratio * zg_getf(g, self, R_XADD) + (float)((double)zg_dir_x(256, dir) * speed * 0.0001));
		zg_setf(g, self, R_YADD, ratio * zg_getf(g, self, R_YADD) + (float)((double)zg_dir_y(256, dir) * speed * 0.0001));
		zg_seti(g, self, R_MANGLE, dir);
		zg_seti(g, self, R_MSPEED, a);          /* as the original leaves it */
		return 1;
	}
	case 135:       /* set_move: cXadd = var a or c, cYadd = var b or d */
		zg_setf(g, self, R_XADD, a ? GET(a) : NUMBER(c));
		zg_setf(g, self, R_YADD, b ? GET(b) : NUMBER(d));
		return 1;
	case 70:        /* bit_l_shift: variable c = variable a << b */
		SET(c, (float)((int)GET(a) << (b & 31)));
		return 1;
	case 164:       /* get_keyinput: the key-config screen asks for any key; none is ever typed here */
		zg_seti(g, self, R_RETVAL, 0);
		return 1;
	case 166:       /* j_btn_chg: the buttons are fixed on the handheld */
		return 1;
	}
	return 0;
}
