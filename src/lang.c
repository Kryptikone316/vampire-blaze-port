#include "lang.h"
#include "languages.h"
#include "engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char *id; char *text; } Word;
static Word *words;
static int nwords, cap;
static int current = ZG_ENGLISH;
static char dir[256] = "lang";

void lang_dir(const char *d) { snprintf(dir, sizeof(dir), "%s", d); }
int lang_get(void) { return current; }
int lang_count(void) { return nwords; }
const char *lang_code(int l) { return l >= 0 && l < ZG_LANGUAGES ? zg_languages[l].code : "en_US"; }
const char *lang_native_name(int l) { return l >= 0 && l < ZG_LANGUAGES ? zg_languages[l].name : "English"; }

int lang_find(const char *code)
{
	for (int i = 0; i < ZG_LANGUAGES; i++) if (!strcmp(zg_languages[i].code, code)) return i;
	return -1;
}

static void clear(void)
{
	for (int i = 0; i < nwords; i++) { free(words[i].id); free(words[i].text); }
	nwords = 0;
}

static void add(const char *id, size_t idn, const char *text, size_t tn)
{
	if (nwords == cap) {
		cap = cap ? cap * 2 : 512;
		Word *w = realloc(words, sizeof(Word) * (size_t)cap);
		if (!w) return;
		words = w;
	}
	words[nwords].id = malloc(idn + 1);
	words[nwords].text = malloc(tn + 1);
	if (!words[nwords].id || !words[nwords].text) return;
	memcpy(words[nwords].id, id, idn); words[nwords].id[idn] = 0;
	memcpy(words[nwords].text, text, tn); words[nwords].text[tn] = 0;
	nwords++;
}

static void load_file(const char *path)
{
	FILE *f = fopen(path, "rb");
	if (!f) return;
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (n <= 0 || n > (1 << 20)) { fclose(f); return; }
	char *buf = malloc((size_t)n + 1);
	if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return; }
	fclose(f);
	buf[n] = 0;
	char *p = buf;
	if ((unsigned char)p[0] == 0xef && (unsigned char)p[1] == 0xbb && (unsigned char)p[2] == 0xbf) p += 3;     /* a BOM */
	while (*p) {
		char *end = strchr(p, '\n');
		size_t len = end ? (size_t)(end - p) : strlen(p);
		char *next = end ? end + 1 : p + len;
		while (len && (p[len - 1] == '\r' || p[len - 1] == ' ')) len--;
		if (len && p[0] != '#') {
			const char *eq = memchr(p, '=', len);
			if (eq) {
				/* "|" -> a line break stays as "|": the drawing code splits on it */
				add(p, (size_t)(eq - p), eq + 1, len - (size_t)(eq - p) - 1);
			}
		}
		p = next;
	}
	free(buf);
}

void lang_set(int language)
{
	if (language < 0 || language >= ZG_LANGUAGES) language = ZG_ENGLISH;
	current = language;
	clear();
	zg_text_language(language);
	const char *stem = zg_languages[language].file;
	char path[400];
	snprintf(path, sizeof(path), "%s/ui.%s.txt", dir, language == ZG_ENGLISH ? "en" : stem);
	load_file(path);
	fprintf(stderr, "language: %s (%s), %d words from %s\n", zg_languages[language].name, zg_languages[language].code, nwords, path);
}

const char *L(const char *id, const char *english)
{
	for (int i = 0; i < nwords; i++) if (!strcmp(words[i].id, id)) return words[i].text;
	return english;
}

void lang_text(Surface *dst, int x, int y, int pixels, int room, uint16_t colour, const char *text)
{
	if (zg_text_width(pixels, text) <= room) zg_text(dst, x, y, pixels, colour, text);
	else zg_text(dst, x, y + (pixels > 16 ? 6 : 3), 10, colour, text);
}
