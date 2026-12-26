/* Reads .chd images of CDs (version 5, as chdman makes them): LZMA, deflate and FLAC, each piece by itself. Written for
 * this port, so that it needs no library. What chdman takes out of data sectors because it can be worked out again (the
 * codes that correct errors) stays 0 here: nothing reads it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "chd.h"

#ifdef _WIN32
#define SEEK _fseeki64
#else
#define SEEK(f, to, from) fseek(f, (long)(to), from)
#endif

enum { SECTOR = 2352, WITH_SUB = 2448, KEPT = 4, TRACKS = 99 };
enum { LZMA = 0x63646C7A, DEFLATE = 0x63647A6C, FLAC = 0x6364666C };        /* cdlz, cdzl, cdfl */
typedef struct { const u8 *p, *end; u32 hold; int count, over; } Bits;      /* the highest bit first */
typedef struct { u8 kind; u32 size; u64 at; } Hunk;

static FILE *file;
static u32 hunk_bytes, hunk_count, codecs[4];
static Hunk *hunks;
static struct { u32 first, count, stored; int audio; } tracks[TRACKS];      /* on the disc, how many, in the image */
static int track_count;
static struct { u32 number, used; u8 *data; } kept[KEPT];
static u8 *packed;

static u32 big(const u8 *p, int n) { u32 v = 0; while (n--) v = v << 8 | *p++; return v; }
static u64 big64(const u8 *p) { return (u64)big(p, 4) << 32 | big(p + 4, 4); }

static u32 bits(Bits *b, int n)
{
    u32 v = 0;

    while (n--) {
        if (!b->count) {
            b->over |= b->p >= b->end;
            b->hold = b->p < b->end ? *b->p++ : 0;
            b->count = 8;
        }
        v = v << 1 | (b->hold >> --b->count & 1);
    }
    return v;
}

/* ---- LZMA ---- */

typedef struct { const u8 *p, *end; u32 range, code; } Range;

static u32 lz_bit(Range *r, u16 *chance)
{
    const u32 bound = (r->range >> 11) * *chance;
    u32 bit;

    if (r->code < bound) {
        r->range = bound;
        *chance = (u16)(*chance + ((2048 - *chance) >> 5));
        bit = 0;
    } else {
        r->range -= bound;
        r->code -= bound;
        *chance = (u16)(*chance - (*chance >> 5));
        bit = 1;
    }
    if (r->range < 1u << 24) {
        r->range <<= 8;
        r->code = r->code << 8 | (r->p < r->end ? *r->p++ : 0);
    }
    return bit;
}

static u32 lz_tree(Range *r, u16 *chances, int n)
{
    u32 m = 1;
    int i;

    for (i = 0; i < n; i++)
        m = m << 1 | lz_bit(r, chances + m);
    return m - (1u << n);
}

static u32 lz_tree_back(Range *r, u16 *chances, int n)
{
    u32 m = 1, v = 0;
    int i;

    for (i = 0; i < n; i++) {
        const u32 b = lz_bit(r, chances + m);
        m = m << 1 | b;
        v |= b << i;
    }
    return v;
}

typedef struct { u16 choice, choice2, low[16][8], middle[16][8], high[256]; } Length;

static u32 lz_length(Range *r, Length *l, u32 place)
{
    if (!lz_bit(r, &l->choice))
        return 2 + lz_tree(r, l->low[place], 3);
    if (!lz_bit(r, &l->choice2))
        return 10 + lz_tree(r, l->middle[place], 3);
    return 18 + lz_tree(r, l->high, 8);
}

/* 3 bits of the byte before choose the chances of a byte, 2 bits of the place those of the rest, as chdman has it */
static int lzma(const u8 *from, u32 size, u8 *to, u32 wanted)
{
    static struct {
        u16 match[12][16], rep[12], rep0[12], rep1[12], rep2[12], rep0_long[12][16];
        u16 slot[4][64], special[128], align[16], literal[8][0x300];
        Length length, rep_length;
    } c;
    Range r = { from + 5, from + size, 0xFFFFFFFFu, big(from + 1, 4) };
    u32 rep[4] = { 0, 0, 0, 0 }, state = 0, at = 0, i;
    u16 *p = (u16 *)&c;

    if (size < 5)
        return 0;
    for (i = 0; i < sizeof c / 2; i++)
        p[i] = 1024;
    while (at < wanted) {
        const u32 place = at & 3;
        u32 n;
        if (!lz_bit(&r, &c.match[state][place])) {
            u16 *l = c.literal[at ? to[at - 1] >> 5 : 0];
            u32 m = 1;
            if (state >= 7) {
                u32 other = to[at - rep[0] - 1];
                while (m < 0x100) {
                    const u32 o = other >> 7 & 1, b = lz_bit(&r, l + ((1 + o) << 8) + m);
                    other <<= 1;
                    m = m << 1 | b;
                    if (o != b)
                        break;
                }
            }
            while (m < 0x100)
                m = m << 1 | lz_bit(&r, l + m);
            to[at++] = (u8)m;
            state = state < 4 ? 0 : state < 10 ? state - 3 : state - 6;
            continue;
        }
        if (lz_bit(&r, &c.rep[state])) {
            if (!lz_bit(&r, &c.rep0[state])) {
                if (!lz_bit(&r, &c.rep0_long[state][place])) {
                    if (rep[0] >= at)
                        return 0;
                    to[at] = to[at - rep[0] - 1];
                    at++;
                    state = state < 7 ? 9 : 11;
                    continue;
                }
            } else {
                u32 d;
                if (!lz_bit(&r, &c.rep1[state]))
                    d = rep[1];
                else {
                    if (!lz_bit(&r, &c.rep2[state]))
                        d = rep[2];
                    else {
                        d = rep[3];
                        rep[3] = rep[2];
                    }
                    rep[2] = rep[1];
                }
                rep[1] = rep[0];
                rep[0] = d;
            }
            n = lz_length(&r, &c.rep_length, place);
            state = state < 7 ? 8 : 11;
        } else {
            u32 slot;
            rep[3] = rep[2];
            rep[2] = rep[1];
            rep[1] = rep[0];
            n = lz_length(&r, &c.length, place);
            state = state < 7 ? 7 : 10;
            slot = lz_tree(&r, c.slot[n - 2 < 3 ? n - 2 : 3], 6);
            rep[0] = slot;
            if (slot >= 4) {
                const int more = (int)(slot >> 1) - 1;
                rep[0] = (2 | (slot & 1)) << more;
                if (slot < 14)
                    rep[0] += lz_tree_back(&r, c.special + rep[0] - slot, more);
                else {
                    u32 v = 0;
                    int k;
                    for (k = 0; k < more - 4; k++) {
                        r.range >>= 1;
                        v <<= 1;
                        if (r.code >= r.range) {
                            r.code -= r.range;
                            v |= 1;
                        }
                        if (r.range < 1u << 24) {
                            r.range <<= 8;
                            r.code = r.code << 8 | (r.p < r.end ? *r.p++ : 0);
                        }
                    }
                    rep[0] += (v << 4) + lz_tree_back(&r, c.align, 4);
                }
            }
        }
        if (rep[0] >= at || n > wanted - at)
            return 0;
        for (; n; n--, at++)
            to[at] = to[at - rep[0] - 1];
    }
    return 1;
}

/* ---- deflate ---- */

typedef struct { const u8 *p, *end; u32 hold; int count, over; } Low;       /* the lowest bit first */
typedef struct { u16 count[16], symbol[288]; } Codes;

static u32 low(Low *b, int n)
{
    u32 v;

    while (b->count < n) {
        b->over |= b->p >= b->end;
        b->hold |= (u32)(b->p < b->end ? *b->p++ : 0) << b->count;
        b->count += 8;
    }
    v = b->hold & ((1u << n) - 1);
    b->hold >>= n;
    b->count -= n;
    return v;
}

static void make_codes(Codes *c, const u8 *lengths, int n)
{
    u16 start[16];
    int i;

    memset(c, 0, sizeof *c);
    for (i = 0; i < n; i++)
        c->count[lengths[i]]++;
    c->count[0] = 0;
    for (start[1] = 0, i = 1; i < 15; i++)
        start[i + 1] = (u16)(start[i] + c->count[i]);
    for (i = 0; i < n; i++)
        if (lengths[i])
            c->symbol[start[lengths[i]]++] = (u16)i;
}

static int symbol(Low *b, const Codes *c)
{
    int code = 0, first = 0, index = 0, n;

    for (n = 1; n < 16; n++) {
        code |= (int)low(b, 1);
        if (code - c->count[n] < first)
            return c->symbol[index + code - first];
        index += c->count[n];
        first = (first + c->count[n]) << 1;
        code <<= 1;
    }
    return -1;
}

static int inflate(const u8 *from, u32 size, u8 *to, u32 wanted)
{
    static const u16 bases[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115,
        131, 163, 195, 227, 258 };
    static const u8 more[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const u16 far[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537,
        2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const u8 order[] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    Low b = { from, from + size, 0, 0, 0 };
    Codes texts, places;
    u32 at = 0;
    int last;

    do {
        u8 lengths[320];
        u32 kind;
        int i, s;
        last = (int)low(&b, 1);
        kind = low(&b, 2);
        if (kind == 0) {
            u32 n;
            low(&b, b.count & 7);
            n = low(&b, 16);
            low(&b, 16);
            if (n > wanted - at)
                return 0;
            while (n--)
                to[at++] = (u8)low(&b, 8);
            continue;
        }
        if (kind == 3)
            return 0;
        if (kind == 1) {
            for (i = 0; i < 288; i++)
                lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            make_codes(&texts, lengths, 288);
            memset(lengths, 5, 30);
            make_codes(&places, lengths, 30);
        } else {
            const int t = (int)low(&b, 5) + 257, d = (int)low(&b, 5) + 1, c = (int)low(&b, 4) + 4;
            memset(lengths, 0, sizeof lengths);
            for (i = 0; i < c; i++)
                lengths[order[i]] = (u8)low(&b, 3);
            make_codes(&texts, lengths, 19);
            for (i = 0; i < t + d;) {
                int n = 1, v;
                s = symbol(&b, &texts);
                if (s < 0 || (s == 16 && !i))
                    return 0;
                v = s < 16 ? s : s == 16 ? lengths[i - 1] : 0;
                n = s < 16 ? 1 : s == 16 ? 3 + (int)low(&b, 2) : s == 17 ? 3 + (int)low(&b, 3) : 11 + (int)low(&b, 7);
                if (i + n > t + d)
                    return 0;
                while (n--)
                    lengths[i++] = (u8)v;
            }
            make_codes(&places, lengths + t, d);
            make_codes(&texts, lengths, t);
        }
        while ((s = symbol(&b, &texts)) != 256) {
            u32 n, back;
            if (s < 0 || s > 285 || b.over || at >= wanted)
                return 0;
            if (s < 256) {
                to[at++] = (u8)s;
                continue;
            }
            n = bases[s - 257] + low(&b, more[s - 257]);
            s = symbol(&b, &places);
            if (s < 0 || s > 29)
                return 0;
            back = far[s] + low(&b, s < 4 ? 0 : s / 2 - 1);
            if (back > at || n > wanted - at)
                return 0;
            for (; n; n--, at++)
                to[at] = to[at - back];
        }
    } while (!last);
    return at == wanted;
}

/* ---- FLAC: 16 bits, two channels ---- */

static s32 signed_bits(Bits *b, int n) { return n ? (s32)(bits(b, n) << (32 - n)) >> (32 - n) : 0; }

static int flac_channel(Bits *b, s32 *s, int count, int width)
{
    static const s8 fixed[5][4] = { { 0 }, { 1 }, { 2, -1 }, { 3, -3, 1 }, { 4, -6, 4, -1 } };
    s32 factors[32];
    int kind, wasted = 0, order, shift = 0, i, k, five, parts, part;

    bits(b, 1);
    kind = (int)bits(b, 6);
    if (bits(b, 1))
        for (wasted = 1; !bits(b, 1); wasted++)
            if (b->over)
                return 0;
    width -= wasted;
    if (kind < 2) {
        const s32 v = kind ? 0 : signed_bits(b, width);
        for (i = 0; i < count; i++)
            s[i] = (s32)((u32)(kind ? signed_bits(b, width) : v) << wasted);
        return 1;
    }
    if (kind >= 32)
        order = kind - 31;
    else if (kind >= 8 && kind <= 12)
        order = kind - 8;
    else
        return 0;
    if (order > count)
        return 0;
    for (i = 0; i < order; i++)
        s[i] = signed_bits(b, width);
    if (kind >= 32) {
        const int precision = (int)bits(b, 4) + 1;
        shift = signed_bits(b, 5);
        if (shift < 0)
            return 0;
        for (i = 0; i < order; i++)
            factors[i] = signed_bits(b, precision);
    } else
        for (i = 0; i < order; i++)
            factors[i] = fixed[order][i];
    five = (int)bits(b, 2);
    parts = 1 << bits(b, 4);
    if (five > 1 || count / parts * parts != count || count / parts < order)
        return 0;
    for (part = 0, i = order; part < parts; part++) {
        const int rice = (int)bits(b, 4 + five), end = count / parts * (part + 1), raw = rice == (five ? 31 : 15);
        const int plain = raw ? (int)bits(b, 5) : 0;
        for (; i < end; i++) {
            s64 sum = 0;
            s32 rest;
            if (raw)
                rest = signed_bits(b, plain);
            else {
                u32 v = 0;
                while (!bits(b, 1))
                    if (b->over)
                        return 0;
                    else
                        v++;
                v = v << rice | bits(b, rice);
                rest = (s32)(v >> 1) ^ -(s32)(v & 1);
            }
            for (k = 0; k < order; k++)
                sum += (s64)factors[k] * s[i - 1 - k];
            s[i] = rest + (s32)(sum >> shift);
        }
    }
    for (i = 0; i < count; i++)
        s[i] = (s32)((u32)s[i] << wasted);
    return 1;
}

static int flac(const u8 *from, u32 size, u8 *to, u32 wanted)
{
    enum { MOST = 8192 };
    static s32 a[MOST], c[MOST];
    Bits b = { from, from + size, 0, 0, 0 };
    u32 at = 0;

    while (at < wanted) {
        int count, blocks, rate, channels, i;
        if (bits(&b, 14) != 0x3FFE || b.over)
            return 0;
        bits(&b, 2);
        blocks = (int)bits(&b, 4);
        rate = (int)bits(&b, 4);
        channels = (int)bits(&b, 4);
        bits(&b, 4);
        for (i = (int)bits(&b, 8); (i & 0xC0) == 0xC0; i = i << 1 & 0xFF)       /* the frame's number */
            bits(&b, 8);
        count = blocks == 1 ? 192 : blocks < 6 ? 576 << (blocks - 2) : blocks == 6 ? (int)bits(&b, 8) + 1
            : blocks == 7 ? (int)bits(&b, 16) + 1 : 256 << (blocks - 8);
        bits(&b, rate == 12 ? 8 : rate == 13 || rate == 14 ? 16 : 0);
        bits(&b, 8);
        if (count > MOST || (channels != 1 && (channels < 8 || channels > 10)) || (u32)count * 4 > wanted - at)
            return 0;
        if (!flac_channel(&b, a, count, 16 + (channels == 9)) || !flac_channel(&b, c, count, 16 + (channels == 8 || channels == 10)))
            return 0;
        b.count = 0;                    /* to the next byte */
        bits(&b, 16);
        for (i = 0; i < count; i++) {
            s32 l = a[i], r = c[i];
            if (channels == 8)
                r = l - r;
            else if (channels == 9)
                l += r;
            else if (channels == 10) {
                const s32 middle = (s32)((u32)l << 1) | (r & 1);
                l = (middle + r) >> 1;
                r = (middle - r) >> 1;
            }
            to[at++] = (u8)(l >> 8);
            to[at++] = (u8)l;
            to[at++] = (u8)(r >> 8);
            to[at++] = (u8)r;
        }
    }
    return 1;
}

/* ---- the image ---- */

static int read_at(u64 at, void *to, u32 size) { return !SEEK(file, at, SEEK_SET) && fread(to, 1, size, file) == size; }

/* The list of pieces is packed too: first what kind each is, then their sizes */
static int read_map(u64 at)
{
    u8 head[16], lengths[16] = { 0 }, *all;
    u32 start[34] = { 0 }, code[16], size, i, n, last = 0, repeat = 0, self = 0;
    u64 place;
    Bits b = { 0 };
    int k;

    if (!read_at(at, head, 16) || !(size = big(head, 4)) || size > 1u << 26 || !(all = malloc(size)))
        return 0;
    if (!read_at(at + 16, all, size)) {
        free(all);
        return 0;
    }
    b.p = all;
    b.end = all + size;
    place = (u64)big(head + 4, 2) << 32 | big(head + 6, 4);
    for (i = 0; i < 16;) {
        u32 v = bits(&b, 4);
        n = 1;
        if (v == 1) {
            v = bits(&b, 4);
            if (v != 1)
                n = bits(&b, 4) + 3;
        }
        while (n-- && i < 16)
            lengths[i++] = (u8)v;
    }
    for (i = 0; i < 16; i++)
        start[lengths[i]]++;
    for (n = 0, k = 32; k > 0; k--) {   /* the longest codes have the lowest numbers */
        const u32 next = (n + start[k]) >> 1;
        start[k] = n;
        n = next;
    }
    for (i = 0; i < 16; i++)
        code[i] = lengths[i] ? start[lengths[i]]++ : 0;
#define NEXT(v) do { u32 c_ = 0, l_; for (v = 16, l_ = 1; l_ < 16 && v == 16; l_++) { c_ = c_ << 1 | bits(&b, 1); \
        for (i = 0; i < 16; i++) if (lengths[i] == l_ && code[i] == c_) v = i; } if (v == 16) { free(all); return 0; } } while (0)
    for (n = 0; n < hunk_count; n++) {
        u32 v;
        if (repeat)
            repeat--;
        else {
            NEXT(v);
            if (v == 7) {
                NEXT(v);
                repeat = 2 + v;
            } else if (v == 8) {
                u32 w;
                NEXT(v);
                NEXT(w);
                repeat = 18 + (v << 4) + w;
            } else
                last = v;
        }
        hunks[n].kind = (u8)last;
    }
#undef NEXT
    for (n = 0; n < hunk_count; n++) {
        Hunk *h = &hunks[n];
        h->at = place;
        if (h->kind < 5) {
            h->size = h->kind < 4 ? bits(&b, head[12]) : hunk_bytes;
            bits(&b, 16);
            place += h->size;
        } else if (h->kind == 5)
            h->at = self = bits(&b, head[13]);
        else if (h->kind == 9 || h->kind == 10) {
            self += h->kind == 10;
            h->at = self;
            h->kind = 5;
        } else                          /* in another image */
            break;
        if (h->kind == 5 ? h->at >= n : h->size > hunk_bytes)
            break;
    }
    free(all);
    return n == hunk_count && !b.over;
}

static int read_tracks(u64 at)
{
    u32 on_disc = 0, stored = 0;

    track_count = 0;
    while (at && track_count < TRACKS) {
        u8 head[16];
        char text[257] = "", type[32], sub[32], gap_type[32] = "";
        int number, frames, gap = 0;
        u32 size;
        if (!read_at(at, head, 16))
            return 0;
        size = big(head + 5, 3);
        if ((!memcmp(head, "CHT2", 4) || !memcmp(head, "CHTR", 4)) && read_at(at + 16, text, size < 256 ? size : 256) &&
            sscanf(text, "TRACK:%d TYPE:%31s SUBTYPE:%31s FRAMES:%d PREGAP:%d PGTYPE:%31s", &number, type, sub, &frames, &gap,
                   gap_type) >= 4) {
            if (gap_type[0] != 'V')     /* the silence before it isn't in the image */
                on_disc += (u32)gap;
            tracks[track_count].first = on_disc;
            tracks[track_count].count = (u32)frames;
            tracks[track_count].stored = stored;
            tracks[track_count++].audio = !strcmp(type, "AUDIO");
            on_disc += (u32)frames;
            stored += ((u32)frames + 3) & ~3u;
        }
        if (big64(head + 8) <= at)      /* they follow each other; 0: the last one */
            break;
        at = big64(head + 8);
    }
    return track_count > 0;
}

void chd_close(void)
{
    int i;

    if (file)
        fclose(file);
    file = NULL;
    free(hunks);
    hunks = NULL;
    free(packed);
    packed = NULL;
    for (i = 0; i < KEPT; i++) {
        free(kept[i].data);
        kept[i].data = NULL;
        kept[i].number = ~0u;
    }
}

const char *chd_open(const char *path)
{
    u8 h[124];
    int i;

    chd_close();
    file = open_file(path);
    if (!file)
        return "%s can't be opened";
    if (!read_at(0, h, 124) || memcmp(h, "MComprHD", 8))
        return chd_close(), "%s is not a .chd image";
    hunk_bytes = big(h + 56, 4);
    for (i = 0; i < 4; i++)
        codecs[i] = big(h + 16 + 4 * i, 4);
    for (i = 0; i < 4 && (!codecs[i] || codecs[i] == LZMA || codecs[i] == DEFLATE || codecs[i] == FLAC); i++)
        ;
    if (big(h + 12, 4) != 5 || big(h + 60, 4) != WITH_SUB || !hunk_bytes || hunk_bytes % WITH_SUB || hunk_bytes > 1u << 20 ||
        !codecs[0] || i < 4)
        return chd_close(), "%s is of a kind that can't be read: make it again with chdman createcd -c cdlz,cdzl,cdfl";
    hunk_count = (u32)((big64(h + 32) + hunk_bytes - 1) / hunk_bytes);
    if (hunk_count > 1u << 22)
        return chd_close(), "%s is damaged";
    hunks = calloc(hunk_count, sizeof *hunks);
    packed = malloc(hunk_bytes);
    for (i = 0; i < KEPT; i++)
        kept[i].data = malloc(hunk_bytes);
    if (!hunks || !packed || !kept[0].data || !kept[1].data || !kept[2].data || !kept[3].data || !read_map(big64(h + 40)) ||
        !read_tracks(big64(h + 48)))
        return chd_close(), "%s is damaged";
    return NULL;
}

/* A piece: for each sector 2352 bytes, all of them first; the 96 of the sub channels are left out */
static u8 *piece(u32 number)
{
    static u32 now;
    const u32 sectors = hunk_bytes / WITH_SUB, bytes = sectors * SECTOR, marks = (sectors + 7) / 8;
    const u32 wide = hunk_bytes < 65536 ? 2 : 3;
    const Hunk *h = &hunks[number];
    u32 i, oldest = 0, codec;
    u8 *to;
    int ok = 0;

    while (h->kind == 5)
        h = &hunks[number = (u32)h->at];
    for (i = 0; i < KEPT; i++) {
        if (kept[i].number == number) {
            kept[i].used = ++now;
            return kept[i].data;
        }
        if (kept[i].used < kept[oldest].used)
            oldest = i;
    }
    to = kept[oldest].data;
    kept[oldest].number = ~0u;
    if (!read_at(h->at, packed, h->size))
        return NULL;
    if (h->kind == 4) {
        for (i = 0; i < sectors; i++)
            memcpy(to + i * SECTOR, packed + i * WITH_SUB, SECTOR);
        ok = 1;
    } else {
        codec = codecs[h->kind];
        if (codec == FLAC)
            ok = flac(packed, h->size, to, bytes);
        else if (h->size > marks + wide) {
            const u32 size = big(packed + marks, (int)wide);
            const u8 *from = packed + marks + wide;
            if (size <= h->size - marks - wide)
                ok = codec == LZMA ? lzma(from, size, to, bytes) : codec == DEFLATE && inflate(from, size, to, bytes);
            for (i = 0; ok && i < sectors; i++)
                if (packed[i / 8] >> (i % 8) & 1) {
                    memset(to + i * SECTOR, 0xFF, 12);
                    to[i * SECTOR] = to[i * SECTOR + 11] = 0;
                }
        }
    }
    if (!ok)
        return NULL;
    kept[oldest].number = number;
    kept[oldest].used = ++now;
    return to;
}

int chd_read(u32 sector, int from, int size, void *to)
{
    const u32 sectors = hunk_bytes / WITH_SUB;
    int i, k;

    for (i = 0; i < track_count; i++)
        if (sector - tracks[i].first < tracks[i].count) {
            const u32 s = sector - tracks[i].first + tracks[i].stored;
            const u8 *p = s / sectors < hunk_count ? piece(s / sectors) : NULL;
            if (!p)
                return 0;
            p += s % sectors * SECTOR + (u32)from;
            if (tracks[i].audio)                /* there its samples have the high byte first */
                for (k = 0; k < size; k++)
                    ((u8 *)to)[k] = p[((from + k) ^ 1) - from];
            else
                memcpy(to, p, (size_t)size);
            return 1;
        }
    memset(to, 0, (size_t)size);                /* silence between tracks */
    return track_count && sector < tracks[track_count - 1].first;
}
