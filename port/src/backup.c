/* The saves. The game calls the BIOS's backup routines through a table; here each save is a file, NAME.bup, in the
 * player's folder: the 40 bytes that describe it, then its data. */
#include "port.h"
#include "main.h"

enum { INIT, SELECT, FORMAT, STAT, WRITE, READ, DELETE, DIR, VERIFY, GET_DATE, SET_DATE };
enum { NOT_FOUND = 5, NO_MATCH = 7, BROKEN = 8, NOT_CONNECTED = 1, HEAD = 40, MOST = 0x8000 };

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
    SDL_snprintf(path, (size_t)size, "%s%s.bup", save_folder(), n);
}

/* How long its data is; -1: there is none; -2: it is not all there */
static int read_save(u32 name)
{
    char path[1024];
    size_t size;
    void *all;
    u32 n;

    path_of(path, sizeof path, name);
    all = SDL_LoadFile(path, &size);
    if (!all)
        return -1;
    memset(data, 0, sizeof data);
    memcpy(data, all, SDL_min(size, sizeof data));
    SDL_free(all);
    n = (u32)data[28] << 24 | (u32)data[29] << 16 | (u32)data[30] << 8 | data[31];
    return size < HEAD || n > MOST || size - HEAD < n ? -2 : (int)n;
}

u32 backup_call(u32 which, u32 a, u32 b, u32 c, u32 d)
{
    char path[1024], other[1030];
    int n;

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
        if (n < 0 || n > MOST)
            return NOT_CONNECTED;
        path_of(path, sizeof path, b);
        if (d && read_save(b) != -1)
            return 6;
        memcpy(data, at(b), HEAD);
        memcpy(data + HEAD, at(c), (size_t)n);
        SDL_snprintf(other, sizeof other, "%s.new", path);       /* the old one stays until the new one is all there */
        return SDL_SaveFile(other, data, HEAD + (size_t)n) && SDL_RenamePath(other, path) ? 0 : NOT_CONNECTED;
    case READ:
        n = read_save(b);
        if (n < 0)
            return n == -1 ? NOT_FOUND : BROKEN;
        memcpy(at(c), data + HEAD, (size_t)n);
        return 0;
    case VERIFY:
        n = read_save(b);
        return n < 0 ? NOT_FOUND : memcmp(at(c), data + HEAD, (size_t)n) ? NO_MATCH : 0;
    case DELETE:
        path_of(path, sizeof path, b);
        SDL_snprintf(other, sizeof other, "%s.damaged", path);   /* the game only deletes what it can't read */
        return SDL_RenamePath(path, other) ? 0 : NOT_FOUND;
    case DIR:                               /* name, how many it may give, where */
        n = read_save(b);
        if (n == -1)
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
