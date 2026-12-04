/* The port's words in the player's language. Every text the port draws itself (the Options menu, help, notes, the
 * first-run screen, the words laid over the game's menu pictures) is asked for with L(id, english): the English is
 * in the program; the other languages are in lang/ui.<code>.txt, one "id=text" line each (UTF-8; "|" is a new
 * line; lines starting with # are comments). A word missing from a language's file is shown in English. */
#ifndef LANG_H
#define LANG_H

#include <stdint.h>
#include "gfx.h"

#include "engine.h"

/* where the files are (default "lang") */
void lang_dir(const char *dir);
/* switches to language `language` (an index of zg_languages in languages.h): loads its file */
void lang_set(int language);
int  lang_get(void);
/* the text of id in the current language, or `english` */
const char *L(const char *id, const char *english);
/* how many words the current language's file has */
int lang_count(void);
/* the language of a code like "de_DE" (-1: none) and a code of a language */
int lang_find(const char *code);
const char *lang_code(int language);
const char *lang_native_name(int language);

/* A line of text that is drawn at `pixels`, or in the small size when it would be wider than `room`. */
void lang_text(Surface *dst, int x, int y, int pixels, int room, uint16_t colour, const char *text);

#endif
