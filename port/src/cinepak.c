/* Cinepak: a picture is cut in strips, and those in squares of 4 by 4 dots. Each square is one entry of a book, made
 * twice as large, or four entries; or it stays as it was. The books change a little from picture to picture. */
#include <stdlib.h>
#include "cinepak.h"

static u32 be16(const u8 *p) { return (u32)p[0] << 8 | p[1]; }

int cinepak_open(Cinepak *c, int width, int height)
{
    memset(c, 0, sizeof *c);
    if (width < 4 || height < 4 || width > 1024 || height > 1024 || width & 3 || height & 3)
        return 0;
    c->width = width;
    c->height = height;
    c->dots = calloc((size_t)(width * height), sizeof *c->dots);
    return c->dots != 0;
}

void cinepak_close(Cinepak *c)
{
    free(c->dots);
    c->dots = 0;
}

static u32 five(int v) { return (u32)(v < 0 ? 0 : v > 255 ? 255 : v) >> 3; }

/* A book, or the changes to it: 4 brightnesses, and 2 for the color if there are 6 bytes */
static void read_book(CinepakEntry *book, u32 kind, const u8 *p, const u8 *end)
{
    const int size = kind & 0x400 ? 4 : 6, some = kind >> 8 & 1;
    u32 bits = 0, left = 0;
    int i, k;

    for (i = 0; i < 256; i++) {
        if (some) {
            if (!left) {
                if (end - p < 4)
                    return;
                bits = be16(p) << 16 | be16(p + 2);
                p += 4;
                left = 32;
            }
            left--;
            if (!(bits >> left & 1))
                continue;
        }
        if (end - p < size)
            return;
        for (k = 0; k < 4; k++) {
            const int y = p[k], u = size == 6 ? (s8)p[4] : 0, v = size == 6 ? (s8)p[5] : 0;
            book[i].color[k] = (u16)(0x8000 | five(y + 2 * u) << 10 | five(y - u / 2 - v) << 5 | five(y + 2 * v));
        }
        p += size;
    }
}

/* Which entries make the squares. 3000: each says whether one or four; 3100: and whether it changes; 3200: one each */
static void read_squares(Cinepak *c, CinepakEntry books[2][256], u32 kind, const u8 *p, const u8 *end, int top, int bottom)
{
    u32 bits = 0, left = 0;
    int x, y, i;

#define BIT(to) do { \
        if (!left) { \
            if (end - p < 4) return; \
            bits = be16(p) << 16 | be16(p + 2); \
            p += 4; \
            left = 32; \
        } \
        to = bits >> --left & 1; \
    } while (0)

    for (y = top; y < bottom; y += 4)
        for (x = 0; x < c->width; x += 4) {
            u16 *to = c->dots + y * c->width + x;
            u32 changes = 1, four = 0;
            if (kind == 0x3100)
                BIT(changes);
            if (!changes)
                continue;
            if (kind != 0x3200)
                BIT(four);
            if (end - p < (four ? 4 : 1))
                return;
            for (i = 0; i < 4; i++) {
                u16 *q = to + (i >> 1) * 2 * c->width + (i & 1) * 2;
                if (four) {
                    const CinepakEntry *e = &books[1][p[i]];
                    q[0] = e->color[0];
                    q[1] = e->color[1];
                    q[c->width] = e->color[2];
                    q[c->width + 1] = e->color[3];
                } else
                    q[0] = q[1] = q[c->width] = q[c->width + 1] = books[0][p[0]].color[i];
            }
            p += four ? 4 : 1;
        }
#undef BIT
}

int cinepak_decode(Cinepak *c, const u8 *data, u32 size)
{
    const u8 *p = data + 12, *end = data + size;        /* Sega's has two bytes more than others at its start */
    u32 strips, s;
    int top = 0;

    if (size < 12)
        return 0;
    strips = be16(data + 8);
    if (strips > CINEPAK_STRIPS)
        return 0;
    for (s = 0; s < strips; s++) {
        const u8 *strip_end;
        u32 bytes;
        int bottom;
        if (end - p < 12)
            return 0;
        bytes = be16(p + 2);
        if (bytes < 12 || bytes > (u32)(end - p))
            return 0;
        strip_end = p + bytes;
        if (be16(p + 4))
            top = (int)be16(p + 4), bottom = (int)be16(p + 8);
        else
            bottom = top + (int)be16(p + 8);
        if (bottom > c->height || top > bottom || top & 3 || bottom & 3)
            return 0;
        if (s && !(data[0] & 1))                        /* it goes on with the books of the strip above */
            memcpy(c->books[s], c->books[s - 1], sizeof c->books[s]);
        for (p += 12; strip_end - p >= 4;) {
            const u32 kind = be16(p), n = be16(p + 2);
            if (n < 4 || n > (u32)(strip_end - p))
                return 0;
            if ((kind & 0xF800) == 0x2000)
                read_book(c->books[s][kind & 0x200 ? 0 : 1], kind, p + 4, p + n);
            else if (kind == 0x3000 || kind == 0x3100 || kind == 0x3200)
                read_squares(c, c->books[s], kind, p + 4, p + n, top, bottom);
            p += n;
        }
        p = strip_end;
        top = bottom;
    }
    return 1;
}
