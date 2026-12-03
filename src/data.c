#include "data.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_JPEG
#define STBI_NO_GIF
#define STBI_NO_PSD
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_NO_HDR
#define STBI_NO_TGA
#define STBI_NO_STDIO
#include "third_party/stb_image.h"

/* The folder inside caiman.us's archive that holds the game (the one with scene.scn),
 * found when the archive is opened: "vampireblaze/gamefile/". */
static char root[256];

/* Folder mode: a player-supplied unpacked copy of the game (for example the Steam
 * edition). Every file under it is indexed once, so lookups ignore case. */
struct tree_file { char *key; char *real; };
static struct tree_file *tree;
static int tree_count, tree_cap;
static char tree_base[1024];

static uint8_t *zip;
static long zip_size;
static long cd_offset;
static int cd_count;

/* Read little-endian fields byte by byte: ZIP records are not aligned, and an
 * unaligned load can kill the program on this MIPS CPU (seen on the Nikwi port). */
static uint32_t u16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static uint32_t u32(const uint8_t *p) { return u16(p) | (u16(p + 2) << 16); }

static int ends_with_zip(const char *s)
{
	size_t n = strlen(s);
	return n > 4 && (s[n - 4] == '.') && (s[n - 3] | 32) == 'z' && (s[n - 2] | 32) == 'i' && (s[n - 1] | 32) == 'p';
}

static int load_zip(const char *file)
{
	FILE *f = fopen(file, "rb");
	if (!f) return -1;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (n < 22 || n > (64L << 20)) { fclose(f); return -1; }
	uint8_t *buf = malloc((size_t)n);
	if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return -1; }
	fclose(f);
	for (long i = n - 22; i >= 0 && i >= n - 22 - 65535; i--) {
		if (u32(buf + i) != 0x06054b50) continue;
		int count = (int)u16(buf + i + 10);
		long off = (long)u32(buf + i + 16);
		if (off < 0 || off >= n) break;
		zip = buf; zip_size = n; cd_offset = off; cd_count = count;
		/* the game folder is the one that holds scene.scn */
		root[0] = 0;
		for (long q = cd_offset, k = 0; k < cd_count && q + 46 <= zip_size && u32(zip + q) == 0x02014b50; k++) {
			size_t nl = u16(zip + q + 28);
			if (nl >= 9 && nl < sizeof(root) + 9 && q + 46 + (long)nl <= zip_size) {
				static const char tail[] = "scene.scn";
				size_t j = 0;
				while (j < 9 && (zip[q + 46 + nl - 9 + j] | 32) == (unsigned char)tail[j]) j++;
				if (j == 9 && (nl == 9 || zip[q + 46 + nl - 10] == '/')) {
					memcpy(root, zip + q + 46, nl - 9);
					root[nl - 9] = 0;
					break;
				}
			}
			q += 46 + (long)nl + (long)u16(zip + q + 30) + (long)u16(zip + q + 32);
		}
		/* accept it only if it is this game */
		long size;
		uint8_t *scn = data_load("scene.scn", &size);
		if (scn) {
			free(scn);
			fprintf(stderr, "data: using %s (%d entries)\n", file, count);
			return 0;
		}
		zip = NULL;
		break;
	}
	free(buf);
	return -1;
}

static int fold(int c);

static void tree_add(const char *rel)
{
	if (tree_count == tree_cap) {
		int nc = tree_cap ? tree_cap * 2 : 512;
		struct tree_file *t = realloc(tree, sizeof(*t) * (size_t)nc);
		if (!t) return;
		tree = t;
		tree_cap = nc;
	}
	char *key = strdup(rel), *real = strdup(rel);
	if (!key || !real) { free(key); free(real); return; }
	for (char *c = key; *c; c++) *c = (char)fold((unsigned char)*c);
	tree[tree_count].key = key;
	tree[tree_count].real = real;
	tree_count++;
}

static void tree_scan(const char *rel, int depth)
{
	char dir[1024];
	if (snprintf(dir, sizeof(dir), "%s%s%s", tree_base, rel[0] ? "/" : "", rel) >= (int)sizeof(dir)) return;
	DIR *d = opendir(dir);
	if (!d) return;
	struct dirent *e;
	while ((e = readdir(d)) != NULL) {
		if (e->d_name[0] == '.') continue;
		char sub[1024];
		if (snprintf(sub, sizeof(sub), "%s%s%s", rel, rel[0] ? "/" : "", e->d_name) >= (int)sizeof(sub)) continue;
		char full[2048];
		if (snprintf(full, sizeof(full), "%s/%s", tree_base, sub) >= (int)sizeof(full)) continue;
		DIR *probe = opendir(full);
		if (probe) {
			closedir(probe);
			if (depth < 5) tree_scan(sub, depth + 1);
		} else {
			tree_add(sub);
		}
	}
	closedir(d);
}

static void tree_free(void)
{
	for (int i = 0; i < tree_count; i++) { free(tree[i].key); free(tree[i].real); }
	free(tree);
	tree = NULL;
	tree_count = tree_cap = 0;
}

/* Folder mode: find scene.scn anywhere under `path` and treat its folder as the root. */
static int load_tree(const char *path)
{
	if (snprintf(tree_base, sizeof(tree_base), "%s", path) >= (int)sizeof(tree_base)) return -1;
	tree_scan("", 0);
	int best = -1;
	size_t best_len = 0;
	for (int i = 0; i < tree_count; i++) {
		size_t n = strlen(tree[i].key);
		if (n < 9 || strcmp(tree[i].key + n - 9, "scene.scn") != 0) continue;
		if (n != 9 && tree[i].key[n - 10] != '/') continue;
		if (best < 0 || n < best_len) { best = i; best_len = n; }
	}
	if (best < 0) { tree_free(); return -1; }
	root[0] = 0;
	size_t rl = best_len - 9;
	if (rl >= sizeof(root)) { tree_free(); return -1; }
	memcpy(root, tree[best].key, rl);
	root[rl] = 0;
	fprintf(stderr, "data: using folder %s/%s (%d files)\n", path, root, tree_count);
	return 0;
}

int data_open(const char *path)
{
	if (ends_with_zip(path)) return load_zip(path);
	/* an unpacked copy (Steam edition) wins over a zip when both are there */
	if (load_tree(path) == 0) return 0;
	DIR *d = opendir(path);
	if (!d) return -1;
	struct dirent *e;
	int rc = -1;
	while (rc != 0 && (e = readdir(d)) != NULL) {
		if (!ends_with_zip(e->d_name)) continue;
		char full[1024];
		if (snprintf(full, sizeof(full), "%s/%s", path, e->d_name) < (int)sizeof(full))
			rc = load_zip(full);
	}
	closedir(d);
	return rc;
}

void data_close(void)
{
	free(zip);
	zip = NULL;
	tree_free();
}

int data_is_folder(void) { return tree != NULL; }

DataEdition data_edition(void)
{
	static DataEdition known = DATA_NONE;
	static int done;
	if (done) return known;
	long n;
	uint8_t *scn = data_load("scene.scn", &n);
	if (!scn) return DATA_NONE;
	uint32_t h = 0x811c9dc5u;
	for (long i = 0; i < n; i++) h = (h ^ scn[i]) * 0x01000193u;
	free(scn);
	if (n == 165380 && h == 0x3d7f92ddu) known = DATA_STEAM;
	else if (n == 102820 && h == 0xf28af46eu) known = DATA_FREEWARE;
	else if (n > 130000) known = DATA_STEAM_OTHER;      /* the Steam scene list is longer than the 2007 one */
	else known = DATA_UNKNOWN;
	done = 1;
	return known;
}

static int fold(int c)
{
	if (c == '\\') return '/';
	if (c >= 'A' && c <= 'Z') return c + 32;
	return c;
}

uint8_t *data_load(const char *name, long *size)
{
	char want[256];
	size_t k = 0;
	if (!zip && !tree) return NULL;
	while (name[0] == '.' && (name[1] == '/' || name[1] == '\\')) name += 2;
	for (const char *s = root; *s && k < sizeof(want) - 1; s++) want[k++] = (char)fold(*s);
	for (; *name && k < sizeof(want) - 1; name++) want[k++] = (char)fold((unsigned char)*name);
	want[k] = 0;

	if (tree) {
		for (int i = 0; i < tree_count; i++) {
			if (strcmp(tree[i].key, want) != 0) continue;
			char full[2048];
			if (snprintf(full, sizeof(full), "%s/%s", tree_base, tree[i].real) >= (int)sizeof(full)) return NULL;
			FILE *f = fopen(full, "rb");
			if (!f) return NULL;
			fseek(f, 0, SEEK_END);
			long n = ftell(f);
			fseek(f, 0, SEEK_SET);
			if (n < 0 || n > (32L << 20)) { fclose(f); return NULL; }
			uint8_t *out = malloc((size_t)n + 1);
			if (!out || fread(out, 1, (size_t)n, f) != (size_t)n) { free(out); fclose(f); return NULL; }
			fclose(f);
			out[n] = 0;
			if (size) *size = n;
			return out;
		}
		return NULL;
	}

	long p = cd_offset;
	for (int i = 0; i < cd_count; i++) {
		if (p + 46 > zip_size || u32(zip + p) != 0x02014b50) return NULL;
		int method = (int)u16(zip + p + 10);
		long csize = (long)u32(zip + p + 20), usize = (long)u32(zip + p + 24);
		size_t nlen = u16(zip + p + 28);
		long next = p + 46 + (long)nlen + (long)u16(zip + p + 30) + (long)u16(zip + p + 32);
		long local = (long)u32(zip + p + 42);
		if (p + 46 + (long)nlen > zip_size) return NULL;
		if (nlen == k) {
			size_t j = 0;
			while (j < k && fold(zip[p + 46 + j]) == (unsigned char)want[j]) j++;
			if (j == k) {
				if (local < 0 || local + 30 > zip_size || u32(zip + local) != 0x04034b50) return NULL;
				long at = local + 30 + (long)u16(zip + local + 26) + (long)u16(zip + local + 28);
				if (csize < 0 || usize < 0 || usize > (32L << 20) || at + csize > zip_size) return NULL;
				uint8_t *out = malloc((size_t)usize + 1);
				if (!out) return NULL;
				if (method == 0 && csize == usize) {
					memcpy(out, zip + at, (size_t)usize);
				} else if (method != 8 || stbi_zlib_decode_noheader_buffer((char *)out, (int)usize,
				           (const char *)zip + at, (int)csize) != (int)usize) {
					free(out);
					return NULL;
				}
				out[usize] = 0;
				if (size) *size = usize;
				return out;
			}
		}
		p = next;
	}
	return NULL;
}

int data_load_image(const char *name, Surface *out, int keyed)
{
	long n;
	uint8_t *file = data_load(name, &n);
	if (!file) { fprintf(stderr, "data: %s not found\n", name); return -1; }
	int w, h, comp;
	/* Vampire Blaze's pictures are PNGs with one extra byte ('Z') in front. */
	const uint8_t *img = file;
	long img_n = n;
	if (n > 9 && file[0] == 'Z' && !memcmp(file + 1, "\x89PNG", 4)) { img++; img_n--; }
	uint8_t *rgb = stbi_load_from_memory(img, (int)img_n, &w, &h, &comp, 3);
	free(file);
	if (!rgb) { fprintf(stderr, "data: %s: %s\n", name, stbi_failure_reason()); return -1; }
	out->w = w;
	out->h = h;
	out->px = malloc((size_t)w * h * 2);
	if (!out->px) { stbi_image_free(rgb); return -1; }
	for (long i = 0; i < (long)w * h; i++) {
		int r = rgb[i * 3], g = rgb[i * 3 + 1], b = rgb[i * 3 + 2];
		/* the original runs in 16 bit colour: the colour key is black as 565 (0), nothing else */
		out->px[i] = gfx_rgb(r, g, b);
	}
	stbi_image_free(rgb);
	return 0;
}
