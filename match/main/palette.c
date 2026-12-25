#include "game.h"

/* A change of colors that goes on by itself */
typedef struct {
    u16 id;                     /* 0: free */
    s8 kind;                    /* 0 fill, 1 copy: at once; 2, 3 fade; 4 fade that stays; 5 turn */
    s8 state;
    s16 step;
    u16 now;                    /* of 256 */
    u16 from, to;               /* in color RAM */
    u16 count;
    u16 color;
    u16 back;                   /* 5: the other way round */
    u16 mask;                   /* 4: which of the colors change, 0 for all */
} ColorFade;

/* A change of what VDP2 adds to the colors: A and B */
typedef struct {
    u16 on;
    u16 screens;
    s16 step;
    u16 now;
    s16 from[3], to[3];
} ColorOffsetFade;

extern ColorFade color_fades[16];
extern ColorOffsetFade color_offset_fades[2];
extern u16 last_fade_id;               /* the last id given */
extern u8 palette_changed[16];            /* which 256 bytes of the palettes have changed */
extern u8 palettes_loaded[];               /* palettes to fade from */
extern u8 palettes_shown[], VDP2_CRAM[];  /* the palettes shown, here and in color RAM */
extern int slTransferEntry(void *from, void *to, u16 size);
extern void slDMAXCopy(void *from, void *to, int size, int mode), slDMAWait(void);
extern void slColOffsetAUse(u16 screens), slColOffsetA(s16 r, s16 g, s16 b);
extern void slColOffsetBUse(u16 screens), slColOffsetB(s16 r, s16 g, s16 b);
extern void slColOffsetOff(u16 screens);

int mix_colors(u16 from, u16 to, s16 part);

void send_palettes(void)
{
    int i, start, size;

    i = 0;
    start = 0;
    size = 0;
    for (; i < 16; i++) {
        if (palette_changed[i]) {
            if (size == 0)
                start = i * 256;
            size += 256;
            palette_changed[i] = 0;
        } else if (size) {
            slTransferEntry(palettes_shown + start, VDP2_CRAM + start, size);
            size = 0;
        }
    }
    if (size)
        slTransferEntry(palettes_shown + start, VDP2_CRAM + start, size);
}

void clear_color_fade(int i)
{
    color_fades[i].id = 0;
    color_fades[i].kind = color_fades[i].state = 0;
    color_fades[i].step = color_fades[i].now = 0;
    color_fades[i].from = color_fades[i].to = color_fades[i].count = color_fades[i].color = 0;
    color_fades[i].back = color_fades[i].mask = 0;
}

void clear_color_fades(void)
{
    int i;

    last_fade_id = 8;
    for (i = 0; i < 16; i++)
        clear_color_fade(i);
}

void clear_color_offset_fades(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        color_offset_fades[i].on = color_offset_fades[i].screens = 0;
        color_offset_fades[i].step = color_offset_fades[i].now = 0;
        color_offset_fades[i].from[0] = color_offset_fades[i].from[1] = color_offset_fades[i].from[2] = 0;
        color_offset_fades[i].to[0] = color_offset_fades[i].to[1] = color_offset_fades[i].to[2] = 0;
    }
}

int new_color_fade(int kind)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (color_fades[i].id == 0) {
            clear_color_fade(i);
            color_fades[i].id = ++last_fade_id;
            color_fades[i].kind = color_fades[i].state = kind;
            return i;
        }
    }
    return -1;
}

void mark_palette_changed(u16 at, int size)
{
    u16 i;

    i = (at - 0x2000) >> 8;
    if (i > 15)
        return;
    palette_changed[i++] = 1;
    if (i > 15)
        return;
    do {
        size -= 128;
        if (size <= 0)
            return;
        palette_changed[i++] = 1;
    } while (i <= 15);
}

void stop_color_fade(u16 id)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (color_fades[i].id == id) {
            color_fades[i].id = 0;
            return;
        }
    }
}

int find_color_fade(u16 id)
{
    s8 i;

    for (i = 0; i < 16; i++)
        if (color_fades[i].id == id)
            break;
    if (i > 15)
        i = -1;
    return i;
}

u16 start_color_fade(int kind, int from, int to, int count, int value, int speed)
{
    int id, i;
    u8 *src, *dst;

    id = 0;
    from = (from * 2) & 0x3FFF;
    to = (to * 2) & 0x3FFF;
    if (from & 0x2000)
        src = palettes_shown + (from & 0xFFF);
    else
        src = palettes_loaded + from;
    if (to & 0x2000)
        dst = palettes_shown + (to & 0xFFF);
    else
        dst = palettes_loaded + to;
    switch (kind) {
    case 0:
        *(u16 *)dst = value;
        slDMAXCopy(dst, dst, count * 2, 10);
        id = 1;
        mark_palette_changed(to, count);
        break;
    case 1:
        slDMAXCopy(src, dst, count * 2, 7);
        id = 1;
        mark_palette_changed(to, count);
        break;
    case 2:
    case 3:
    case 4:
        i = new_color_fade(kind);
        if (i >= 0) {
            if (kind == 4)
                color_fades[i].state = 2;
            color_fades[i].from = from;
            color_fades[i].to = to;
            color_fades[i].count = count;
            color_fades[i].color = value;
            if (speed == 0)
                speed = 8;
            color_fades[i].step = speed;
            id = color_fades[i].id;
        }
        break;
    case 5:
        i = new_color_fade(kind);
        if (i >= 0) {
            color_fades[i].count = count - 1;
            if (speed == 0)
                speed = 8;
            if (speed > 0) {
                color_fades[i].back++;
                color_fades[i].from = from + (count - 2) * 2;
                color_fades[i].to = from + (count - 1) * 2;
            } else {
                speed = -speed;
                color_fades[i].from = from + 2;
                color_fades[i].to = from;
            }
            color_fades[i].step = speed;
            id = color_fades[i].id;
        }
        break;
    }
    slDMAWait();
    return id;
}

u16 start_masked_color_fade(int a, int b, int c, int d, int e, int last)
{
    u16 id;
    s8 i;

    id = start_color_fade(4, a, b, c, d, e);
    if (id) {
        i = find_color_fade(id);
        color_fades[i].mask = last;
    }
    return id;
}

int start_color_offset_fade(int which, u16 screens, s16 step, int *from, int *to)
{
    u16 before;

    which &= 1;
    color_offset_fades[which].on = 1;
    color_offset_fades[which].step = step;
    color_offset_fades[which].now = 0;
    color_offset_fades[which].from[0] = from[0];
    color_offset_fades[which].from[1] = from[1];
    color_offset_fades[which].from[2] = from[2];
    color_offset_fades[which].to[0] = to[0];
    color_offset_fades[which].to[1] = to[1];
    color_offset_fades[which].to[2] = to[2];
    if (which == 0) {
        slColOffsetAUse(screens);
        slColOffsetA(from[0], from[1], from[2]);
    } else {
        slColOffsetBUse(screens);
        slColOffsetB(from[0], from[1], from[2]);
    }
    before = color_offset_fades[which].screens;
    color_offset_fades[which].screens = screens;
    /* the screens that neither of the two uses now go without */
    which = (which + 1) & 1;
    if (color_offset_fades[which].on)
        screens |= color_offset_fades[which].screens;
    screens = ~screens;
    slColOffsetOff(before & screens);
    return 0;
}

static inline int mix(int from, int to, int part)
{
    return (to - from) * part + (from << 8);
}

/* A color between two: part is of 256 */
int mix_colors(u16 from, u16 to, s16 part)
{
    int color = 0;

    color |= mix(from & 0x1F, to & 0x1F, part) & 0x1F00;
    color |= mix(from & 0x3E0, to & 0x3E0, part) & 0x3E000;
    color |= mix(from & 0x7C00, to & 0x7C00, part) & 0x7C0000;
    return (u32)color >> 8;
}

void color_fade_task(void)
{
    int color[3];
    int i, n, count, id;
    s16 bits;
    u16 *from, *to;

    for (i = 0; i < 16; i++) {
        if (color_fades[i].id == 0)
            continue;
        if (color_fades[i].from & 0x2000)
            from = (u16 *)((color_fades[i].from & 0xFFF) + (u32)palettes_shown);
        else
            from = (u16 *)(color_fades[i].from + (u32)palettes_loaded);
        if (color_fades[i].to & 0x2000)
            to = (u16 *)((color_fades[i].to & 0xFFF) + (u32)palettes_shown);
        else
            to = (u16 *)(color_fades[i].to + (u32)palettes_loaded);
        switch (color_fades[i].state) {
        case 2:
        case 3:
            n = color_fades[i].now & 0xFF8;
            color_fades[i].now += color_fades[i].step;
            if ((color_fades[i].now & 0xFF8) == n)
                break;
            id = color_fades[i].id;
            n = color_fades[i].now;
            if (n > 0xFF) {
                n = 0x100;
                id = 0;
                color_fades[i].now = 0;
            }
            count = color_fades[i].count;
            mark_palette_changed(color_fades[i].to, count);
            if (color_fades[i].state == 2) {
                if (id == 0)
                    color_fades[i].state = 3;
                n = 0x100 - n;
            } else {
                if (id == 0)
                    color_fades[i].state = 2;
            }
            if (color_fades[i].mask) {
                bits = color_fades[i].mask;
                while (count > 0) {
                    if (bits < 0) {
                        *to++ = mix_colors(color_fades[i].color, *from++, n);
                        bits = (bits << 1) | 1;
                    } else {
                        to++;
                        from++;
                        bits <<= 1;
                    }
                    count--;
                }
            } else {
                while (count > 0) {
                    *to++ = mix_colors(color_fades[i].color, *from++, n);
                    count--;
                }
            }
            if (color_fades[i].kind != 4)
                color_fades[i].id = id;
            break;
        case 5:
            color_fades[i].now += color_fades[i].step;
            if (color_fades[i].now & 0xFF8) {
                color_fades[i].now &= 7;
                count = color_fades[i].count;
                n = *to;
                if (color_fades[i].back) {
                    while (count > 0) {
                        *to-- = *from--;
                        count--;
                    }
                    mark_palette_changed(color_fades[i].to - (color_fades[i].count << 1), color_fades[i].count + 1);
                } else {
                    while (count > 0) {
                        *to++ = *from++;
                        count--;
                    }
                    mark_palette_changed(color_fades[i].to, color_fades[i].count + 1);
                }
                *to = n;
            }
            break;
        }
    }
    for (i = 0; i < 2; i++) {
        if (color_offset_fades[i].on) {
            color_offset_fades[i].now += color_offset_fades[i].step;
            if (color_offset_fades[i].now > 0xFF) {
                color_offset_fades[i].now = 0x100;
                color_offset_fades[i].on = 0;
            }
            n = color_offset_fades[i].now;
            count = color_offset_fades[i].to[0] - color_offset_fades[i].from[0];
            color[0] = (count * n >> 8) + color_offset_fades[i].from[0];
            count = color_offset_fades[i].to[1] - color_offset_fades[i].from[1];
            color[1] = (count * n >> 8) + color_offset_fades[i].from[1];
            count = color_offset_fades[i].to[2] - color_offset_fades[i].from[2];
            color[2] = (count * n >> 8) + color_offset_fades[i].from[2];
            if (i == 0)
                slColOffsetA(color[0], color[1], color[2]);
            else
                slColOffsetB(color[0], color[1], color[2]);
        }
    }
}
