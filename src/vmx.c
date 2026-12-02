/* Script commands Castle of Demon does not use, found in Vampire Blaze (ZG-Engine 1.6.1b2).
 * Numbers and names are ZGE's (func.csv); behaviour is as read from Vampireblaze.exe.
 * zg_vm_extra() is asked first by the command interpreter in vm.c: 1 = handled. */
#include "engine.h"
#include "data.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
	}
	return 0;
}
