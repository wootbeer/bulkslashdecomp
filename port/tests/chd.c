/* Compares a .chd with the .bin files chdman takes out of it:
 *   chdman extractcd -i GAME.chd -o a.cue -ob a.bin
 *   cc -Iport/src port/tests/chd.c port/src/chd.c -o chd && ./chd GAME.chd a.bin [FIRST COUNT]
 * All of a sector counts but the codes that correct errors, which src/chd.c leaves out. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "chd.h"

FILE *open_file(const char *path) { return fopen(path, "rb"); }

int main(int count, char **args)
{
    static u8 a[2352], b[2352];
    const char *wrong = chd_open(args[1]);
    FILE *f = fopen(args[2], "rb");
    u32 s, end, bad = 0, data = 0;

    if (wrong || !f)
        return printf(wrong ? wrong : "%s: no", args[1]), 1;
    s = count > 3 ? (u32)atoi(args[3]) : 0;
    end = count > 4 ? s + (u32)atoi(args[4]) : ~0u;
    fseek(f, (long)s * 2352, SEEK_SET);
    for (; s < end && fread(b, 1, 2352, f) == 2352; s++) {
        const int is_data = b[0] == 0 && b[1] == 255 && b[11] == 0;
        data += (u32)is_data;
        if (!chd_read(s, 0, 2352, a) || memcmp(a, b, is_data ? 2064 : 2352))
            if (bad++ < 5)
                printf("sector %u differs\n", s);
    }
    printf("up to sector %u: %u of data, %u different\n", s, data, bad);
    return bad != 0;
}
