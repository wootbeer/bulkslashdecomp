/* The player's disc image: .bin or .iso (or a .cue that names one), or a .chd */
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "port.h"
#include "chd.h"

#ifdef _WIN32
#define SEEK _fseeki64
#define TELL _ftelli64
#else
#define SEEK(f, to, from) fseek(f, (long)(to), from)
#define TELL ftell
#endif

enum { RAW = 2352, DATA = 2048 };

DiscFile disc_files[64];
int disc_file_count;
static struct {
    FILE *f;
    u32 first;                      /* the tracks' files follow each other */
} images[8];
static int image_count, step, skip, chd;

/* Its path is UTF-8, which fopen doesn't know on Windows */
FILE *open_file(const char *path)
{
#ifdef _WIN32
    wchar_t *wide = (wchar_t *)SDL_iconv_string("UTF-16LE", "UTF-8", path, SDL_strlen(path) + 1);
    FILE *f = wide ? _wfopen(wide, L"rb") : NULL;
    SDL_free(wide);
    return f;
#else
    return fopen(path, "rb");
#endif
}

static int read_part(u32 sector, int from, int size, void *to)
{
    int i;

    if (chd)
        return chd_read(sector, from, size, to);
    i = image_count - 1;
    while (i > 0 && sector < images[i].first)
        i--;
    if (i < 0)
        return 0;
    sector -= images[i].first;
    if (SEEK(images[i].f, (s64)sector * step + from, SEEK_SET))
        return 0;
    return fread(to, 1, (size_t)size, images[i].f) == (size_t)size;
}

/* The music is read by the sound's thread */
static int read_at(u32 sector, int from, int size, void *to)
{
    static SDL_Mutex *one;
    int ok;

    if (!one)
        one = SDL_CreateMutex();
    SDL_LockMutex(one);
    ok = read_part(sector, from, size, to);
    SDL_UnlockMutex(one);
    return ok;
}

static int add_image(const char *path)
{
    static u32 next;

    if (image_count == 8)
        return 0;
    if (!image_count)
        next = 0;
    images[image_count].f = open_file(path);
    if (!images[image_count].f)
        return 0;
    images[image_count].first = next;
    SEEK(images[image_count].f, 0, SEEK_END);
    next += (u32)(TELL(images[image_count].f) / RAW);
    image_count++;
    return 1;
}

int disc_read(u32 sector, void *to) { return read_at(sector, skip, DATA, to); }
int disc_read_raw(u32 sector, void *to) { return step == RAW && read_at(sector, 0, RAW, to); }

static u32 little(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

/* The game's files are all in the root folder */
static int read_folder(void)
{
    u8 d[DATA];
    u32 first, size, s, p;

    if (!disc_read(16, d) || memcmp(d + 1, "CD001", 5))
        return 0;
    first = little(d + 158);
    size = little(d + 166);
    disc_file_count = 0;
    for (s = 0; s * DATA < size; s++) {
        if (!disc_read(first + s, d))
            return 0;
        for (p = 0; p < DATA && d[p]; p += d[p]) {
            DiscFile *f = &disc_files[disc_file_count];
            int i;
            if (disc_file_count == 64)
                break;
            for (i = 0; i < d[p + 32] && i < 15 && d[p + 33 + i] != ';'; i++)
                f->name[i] = (char)d[p + 33 + i];
            f->name[i] = 0;
            f->first = little(d + p + 2);
            f->size = little(d + p + 10);
            disc_file_count++;          /* the folder itself and the one above too: the game counts them */
        }
    }
    return 1;
}

static const char *ending(const char *path)
{
    const char *dot = strrchr(path, '.');
    return dot ? dot : "";
}

static int same(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if ((*a | 32) != (*b | 32))
            return 0;
    return *a == *b;
}

int disc_open(const char *path, char *why, int size)
{
    u8 head[16];
    char line[1024], name[2100];
    int i;

    while (image_count)
        fclose(images[--image_count].f);
    chd_close();
    chd = 0;
    if (same(ending(path), ".cue")) {
        FILE *f = open_file(path);
        const char *slash = strrchr(path, '/');
#ifdef _WIN32
        if (strrchr(path, '\\') > slash)
            slash = strrchr(path, '\\');
#endif
        while (f && fgets(line, sizeof line, f)) {
            char *a = strchr(line, '"'), *b = a ? strchr(a + 1, '"') : 0;
            if (!strstr(line, "FILE") || !b)
                continue;
            *b = 0;
            snprintf(name, sizeof name, "%.*s%s", slash ? (int)(slash + 1 - path) : 0, path, a + 1);
            if (!add_image(name)) {
                snprintf(why, (size_t)size, "%s can't be opened", name);
                fclose(f);
                return 0;
            }
        }
        if (f)
            fclose(f);
        if (!image_count) {
            snprintf(why, (size_t)size, "%s names no image", path);
            return 0;
        }
        step = RAW;
    } else
    if (same(ending(path), ".chd")) {
        const char *wrong = chd_open(path);
        if (wrong) {
            snprintf(why, (size_t)size, wrong, path);
            return 0;
        }
        chd = 1;
        step = RAW;
    } else {
        if (!add_image(path)) {
            snprintf(why, (size_t)size, "%s can't be opened", path);
            return 0;
        }
        step = RAW;
    }
    skip = 16;
    if (!read_at(0, 0, 12, head) || head[0] || head[1] != 0xFF || head[11]) {
        step = DATA;
        skip = 0;
    }
    if (!read_folder()) {
        snprintf(why, (size_t)size, "%s is not an image of the disc", path);
        return 0;
    }
    for (i = 0; i < disc_file_count; i++)
        if (!strcmp(disc_files[i].name, "1ST.BIN"))
            return 1;
    snprintf(why, (size_t)size, "%s is another game's disc", path);
    return 0;
}
