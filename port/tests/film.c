/* Decodes all pictures of a FILM file to raw 24-bit dots on stdout, for tests/film.py */
#include <stdio.h>
#include <stdlib.h>
#include "../src/cinepak.h"

static u32 be(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

int main(int argc, char **argv)
{
    static Cinepak c;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    long size;
    u8 *d;
    u32 i, k, bad = 0;

    if (!f || fseek(f, 0, SEEK_END) || (size = ftell(f)) < 64 || fseek(f, 0, SEEK_SET) || !(d = malloc((size_t)size)) ||
        fread(d, 1, (size_t)size, f) != (size_t)size || !cinepak_open(&c, (int)be(d + 32), (int)be(d + 28)))
        return 1;
    for (i = 0; i < be(d + 60); i++) {
        const u8 *p = d + 64 + i * 16;
        if (be(p + 8) == 0xFFFFFFFFu)
            continue;
        bad += !cinepak_decode(&c, d + be(d + 4) + be(p), be(p + 4));
        for (k = 0; k < (u32)(c.width * c.height); k++) {
            const u8 rgb[3] = { (u8)((c.dots[k] & 31) << 3), (u8)((c.dots[k] >> 5 & 31) << 3), (u8)((c.dots[k] >> 10 & 31) << 3) };
            fwrite(rgb, 1, 3, stdout);
        }
    }
    return bad != 0;
}
