/* The languages the port offers: those the sister ports (Castle of Demon, TreeFrogUI) have, less
 * Arabic, which needs right-to-left and joined letters that the text here cannot do. In ZG_...
 * order (engine.h). All but English are drafts that no native speaker has looked over yet.
 *
 * `code` is the name written in system.ini. `file` is the part of the word file's name:
 * lang/ui.<file>.txt holds the port's words (and the tutorial) in that language; the game's own
 * pictures stay English except where the port paints a word over them (see langpic.c).
 *
 * tools/bakefont.py takes the characters for the font from the word files; the language marked
 * between the "Chinese forms" marks is baked again in its Chinese shapes. */
#ifndef LANGUAGES_H
#define LANGUAGES_H

#include <stddef.h>

typedef struct {
	const char *code;       /* as written in system.ini */
	const char *file;       /* the part of lang/ui.<file>.txt */
	const char *name;       /* what the language calls itself */
} ZgLanguage;

static const ZgLanguage zg_languages[ZG_LANGUAGES] = {
	[ZG_ENGLISH]    = { "en_US", "en",    "English" },
	[ZG_JAPANESE]   = { "ja_JP", "ja",    "日本語" },
	[ZG_GERMAN]     = { "de_DE", "de",    "Deutsch" },
	[ZG_SPANISH]    = { "es_ES", "es",    "Español" },
	[ZG_FRENCH]     = { "fr_FR", "fr",    "Français" },
	[ZG_ITALIAN]    = { "it_IT", "it",    "Italiano" },
	[ZG_POLISH]     = { "pl_PL", "pl",    "Polski" },
	[ZG_PORTUGUESE] = { "pt_BR", "pt_BR", "Português (BR)" },
	[ZG_RUSSIAN]    = { "ru_RU", "ru",    "Русский" },
	[ZG_TURKISH]    = { "tr_TR", "tr",    "Türkçe" },
	/* Chinese forms */
	[ZG_CHINESE]    = { "zh_CN", "zh_CN", "简体中文" },
	/* end of Chinese forms */
};

#endif
