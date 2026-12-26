/* The saves. The game calls the BIOS's backup routines through a table; here each save is a file, NAME.bup, in the
 * player's folder: the 40 bytes that describe it, then its data. */
#include <stdio.h>
#include <stdlib.h>
#include "port.h"
#include "main.h"

enum { INIT, SELECT, FORMAT, STAT, WRITE, READ, DELETE, DIR, VERIFY, GET_DATE, SET_DATE };
enum { NOT_FOUND = 5, NO_MATCH = 7, NOT_CONNECTED = 1, HEAD = 40, MOST = 0x8000 };

static u8 data[HEAD + MOST];

static void path_of(char *path, int size, u32 name)
{
    char n[12];
    int i;

    for (i = 0; i < 11 && r8u(name + (u32)i); i++) {
        const char c = (char)r8u(name + (u32)i);
        n[i] = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ? c : '_';
    }
    n[i] = 0;
    snprintf(path, (size_t)size, "%s%s.bup", save_folder(), n);
}

static int read_save(u32 name)
{
    char path[1024];
    FILE *f;
    int n;

    path_of(path, sizeof path, name);
    f = fopen(path, "rb");
    if (!f)
        return -1;
    n = (int)fread(data, 1, sizeof data, f) - HEAD;
    fclose(f);
    return n;
}

u32 backup_call(u32 which, u32 a, u32 b, u32 c, u32 d)
{
    char path[1024], other[1030];
    FILE *f;
    int n, i;

    if (which == INIT) {                    /* library, work, settings: one device with one part */
        zero(c, 12);
        w16u(c, 1);
        w16u(c + 2, 1);
        return 0;
    }
    if (which != SET_DATE && a)
        return NOT_CONNECTED;
    switch (which) {
    case STAT:
        w32u(c, 0x8000);
        w32u(c + 4, 512);
        w32u(c + 8, 64);
        w32u(c + 12, 0x7000);
        w32u(c + 16, 448);
        w32u(c + 20, 448 / (b / 64 + 2));
        return 0;
    case WRITE:                             /* what describes it, data, 1: not over another */
        n = (int)r32u(b + 28);
        if (n > MOST)
            return NOT_CONNECTED;
        path_of(path, sizeof path, b);
        if (d && read_save(b) >= 0)
            return 6;
        snprintf(other, sizeof other, "%s.new", path);
        f = fopen(other, "wb");
        if (!f)
            return NOT_CONNECTED;
        i = fwrite(at(b), 1, HEAD, f) == HEAD && fwrite(at(c), 1, (size_t)n, f) == (size_t)n;
        if (fclose(f) || !i)
            return NOT_CONNECTED;
        remove(path);
        return rename(other, path) ? NOT_CONNECTED : 0;
    case READ:
        n = read_save(b);
        if (n < 0)
            return NOT_FOUND;
        memcpy(at(c), data + HEAD, (size_t)n);
        return 0;
    case VERIFY:
        n = read_save(b);
        return n < 0 ? NOT_FOUND : memcmp(at(c), data + HEAD, (size_t)n) ? NO_MATCH : 0;
    case DELETE:
        path_of(path, sizeof path, b);
        return remove(path) ? NOT_FOUND : 0;
    case DIR:                               /* name, how many it may give, where */
        n = read_save(b);
        if (n < 0)
            return 0;
        memcpy(at(d), data, 36);
        return 1;
    case SET_DATE: {                        /* year from 1980, month, day, hour, minute: minutes since then */
        static const int before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
        const u32 year = r8u(a), month = (r8u(a + 1) + 11u) % 12;
        const u32 days = year * 365 + (year + 3) / 4 + (u32)before[month] + (year % 4 == 0 && month > 1) + r8u(a + 2) - 1;
        return (days * 24 + r8u(a + 3)) * 60 + r8u(a + 4);
    }
    }
    return 0;
}
