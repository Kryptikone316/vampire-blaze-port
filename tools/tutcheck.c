/* tutcheck <data> [out.ppm] : checks that every tutorial box's lines fit, and writes the redrawn strip (STZ1.PNG) */
#include <stdio.h>
#include <stdlib.h>
#include "engine.h"
#include "data.h"
int main(int argc, char **argv)
{
	static ZgGame g;
	Surface s;
	if (argc < 2 || data_open(argv[1]) || zg_game_start(&g, 1)) return 2;
	for (int b = 1; b < 52; b++) {
		const int w = zg_tutorial_text_widest(b);
		if (w > 404) printf("box %d is too wide: %d\n", b, w);
	}
	if (argc > 2) {
		if (data_load_image("BMP/STZ1.PNG", &s, 1)) return 3;
		zg_tutorial_text(&s);
		FILE *f = fopen(argv[2], "wb");
		fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
		for (long i = 0; i < (long)s.w * s.h; i++) { unsigned p = s.px[i]; fputc((p >> 11) << 3, f); fputc(((p >> 5) & 63) << 2, f); fputc((p & 31) << 3, f); }
		fclose(f);
	}
	printf("checked\n");
	return 0;
}
