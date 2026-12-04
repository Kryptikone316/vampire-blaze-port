/* Reads the game straight from the author's original, unchanged ZIP archive. */
#ifndef DATA_H
#define DATA_H

#include <stdint.h>
#include "gfx.h"

/* Opens the game data. `path` may be a .zip, a folder holding one, or a folder holding
 * an unpacked copy (anywhere inside it: the folder with scene.scn is found). 0 on success. */
int data_open(const char *path);
void data_close(void);

/* 1 when the data came from an unpacked folder (a player-supplied Steam copy), 0 for the zip. */
int data_is_folder(void);

/* Which edition the data is, judged from scene.scn (size and FNV-1a hash of its bytes). */
typedef enum {
	DATA_NONE,              /* nothing opened */
	DATA_STEAM,             /* the Steam release, build 22208563 (March 2026): what the port is made for */
	DATA_STEAM_OTHER,       /* looks like a newer or different Steam build: may or may not run */
	DATA_FREEWARE,          /* the 2007 freeware archive: runs, with the old repairs applied */
	DATA_UNKNOWN            /* something else with a scene.scn */
} DataEdition;
DataEdition data_edition(void);

/* A file inside the game folder, e.g. "pct/map.png" or ".\\STAGE1\\STAGE1.MAP":
 * case and slash direction do not matter. Returns malloc'd bytes or NULL. */
uint8_t *data_load(const char *name, long *size);

/* A PNG from the archive as RGB565. With `keyed`, near-black becomes GFX_KEY;
 * without it, the colours are kept as they are. 0 on success. */
int data_load_image(const char *name, Surface *out, int keyed);

/* The picture cache (see data.c): made on the first run, in a folder of its own.
 * data_cache_setup: use the cache in `dir` if it was made for these game files (1), or not (0: it has to be made).
 * To make it: data_cache_bake_one(0..data_cache_count()-1), then data_cache_finish(). Failures only mean slower loads. */
int data_cache_setup(const char *dir);
int data_cache_ready(void);
int data_cache_count(void);
int data_cache_bake_one(int index);
int data_cache_finish(void);

#endif
