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

/* A file inside the game folder, e.g. "pct/map.png" or ".\\STAGE1\\STAGE1.MAP":
 * case and slash direction do not matter. Returns malloc'd bytes or NULL. */
uint8_t *data_load(const char *name, long *size);

/* A PNG from the archive as RGB565. With `keyed`, near-black becomes GFX_KEY;
 * without it, the colours are kept as they are. 0 on success. */
int data_load_image(const char *name, Surface *out, int keyed);

#endif
