/* What Sega's SGL does each frame, and its models and sprites.
 *
 * On the Saturn SGL leaves commands in a buffer for the second CPU, which turns the models' points, lights and sorts
 * their polygons, and writes commands for the graphics chip VDP1. Its routines that leave the commands are kept as they
 * are; what the second CPU does is done here, with exact corners instead of whole pixels, for render.c to draw. */
#include <math.h>
#include <stdlib.h>
#include "port.h"
#include "../gen/addresses.h"

/* SGL's variables that are used here */
#define FUNCTION_VBLANK r32u(SGL + 20)
#define SPRITE_NEXT (SGL + 48)          /* where the first CPU puts its own sprites */
#define TEXTURES r32u(SGL + 60)
#define COMMAND_NEXT (SGL + 72)
#define COMMANDS (r32u(A_CommandBuf) | 0x20000000u)

enum { FAR = 0x7FFF };

/* how things are seen now, on the second CPU's side */
typedef struct {
    float distance;                     /* of the screen */
    int level;                          /* how near things may come: a fraction of the distance */
    int limit;                          /* how far they may be */
    int window;
    float middle_x, middle_y;
    s32 light[3];
    s32 back;                           /* below this a polygon's front is seen */
} View;
static View view, first_view;           /* first_view: the one a frame starts with */
Window windows[2];
int screen_width = 320, screen_height = 224;

Quad *quads;
int quad_count;
static int quad_room;
static s16 depth_before;                /* of the last polygon, for those that go with it */

typedef struct {
    u32 from, to, size;
} Transfer;
static Transfer transfers[64];
static int transfer_count;

static float seen = 277;
float seen_from(void) { return seen; }

static Quad *new_quad(void)
{
    Quad *q;

    if (quad_count == quad_room) {
        quad_room = quad_room ? quad_room * 2 : 4096;
        quads = realloc(quads, (size_t)quad_room * sizeof *quads);
        if (!quads)
            fail("Not enough memory");
    }
    q = &quads[quad_count++];
    memset(q, 0, sizeof *q);
    q->window = (u8)view.window;
    q->thing = -1;
    return q;
}

/* What is farther is drawn first; at the same depth what came first, but the polygons of one model backwards */
static u32 group;

static void sort_by(Quad *q, int depth, u32 number)
{
    q->depth = (u32)(0x7FFF - (depth & 0x7FFF));
    q->group = group;
    q->number = number;
}

static int compare(const void *a, const void *b)
{
    const Quad *p = a, *q = b;

    if (p->window != q->window)
        return p->window - q->window;
    if (p->depth != q->depth)
        return p->depth < q->depth ? -1 : 1;
    if (p->group != q->group)
        return p->group < q->group ? -1 : 1;
    return p->number < q->number ? 1 : -1;
}

static void set_mode(u32 mode)
{
    const u32 size = r32u(A_TVSizeTbl + (mode & 31) * 4);

    view.distance = (float)(size >> 16);
    view.level = 1;
    view.limit = FAR;
    view.window = 0;
    view.middle_x = (float)(size >> 16);
    view.middle_y = (float)(size & 0xFFFF);
    view.back = 0;
    screen_width = (int)(size >> 16) * 2;
    screen_height = (int)(size & 0xFFFF) * 2;
    windows[0].left = windows[0].top = 0;
    windows[0].right = (s16)((size >> 16) * 2 - 1);
    windows[0].bottom = (s16)((size & 0xFFFF) * 2 - 1);
    windows[1] = windows[0];
    first_view = view;
}

/* ---- models ---- */

typedef struct {
    float x, y, z;
    int depth;
} Point;

static float fixed(u32 a) { return (float)(r32s(a) * (1.0 / 65536.0)); }

/* The light on a polygon, 0 to 255: SGL's sum may be negative or more than 1 */
static int light_on(const s32 normal[3])
{
    s64 sum = 0;
    s32 high;
    int i;

    for (i = 0; i < 3; i++)
        sum += (s64)normal[i] * view.light[i];
    high = (s32)(sum >> 32);
    if (high == 0)
        return 128 | (int)((u32)sum >> 25);
    if (high == -1)
        return (int)((u32)sum >> 25);
    return high > 0 ? 255 : 0;
}

/* points, their number, polygons, their number, their looks; the matrix has rows of four */
static void draw_model(u32 points, u32 point_count, u32 polygons, u32 polygon_count, u32 looks, u32 matrix)
{
    static Point *out;
    static u32 room;
    s32 m[3][4];
    float f[3][4];
    const int nearest = (int)view.distance >> view.level;
    int thing;
    u32 i, j, k;

    group++;
    seen = view.distance;
    if (point_count > room) {
        room = point_count + 256;
        out = realloc(out, room * sizeof *out);
        if (!out)
            fail("Not enough memory");
    }
    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++) {
            m[i][j] = r32s(matrix + i * 16 + j * 4);
            f[i][j] = (float)m[i][j] / 65536.0f;
        }
    thing = moving_model(f, view.distance, view.middle_x, view.middle_y);
    for (i = 0; i < point_count; i++) {
        const float x = fixed(points + i * 12), y = fixed(points + i * 12 + 4), z = fixed(points + i * 12 + 8);
        out[i].x = f[0][0] * x + f[0][1] * y + f[0][2] * z + f[0][3];
        out[i].y = f[1][0] * x + f[1][1] * y + f[1][2] * z + f[1][3];
        out[i].z = f[2][0] * x + f[2][1] * y + f[2][2] * z + f[2][3];
        out[i].depth = (int)floorf(fmaxf(out[i].z, view.distance / (float)(4 << view.level)));
    }
    for (i = 0; i < polygon_count; i++) {
        const u32 p = polygons + i * 20, look = looks + i * 12;
        const u32 flags = r8u(look), sort = r8u(look + 1);
        const Point *c[4];
        s32 normal[3];
        float facing = 0;
        int depth;
        u16 color, gouraud, mode;
        Quad *q;

        for (j = 0; j < 4; j++) {
            k = r16u(p + 12 + j * 2);
            if (k >= point_count)
                break;
            c[j] = &out[k];
        }
        if (j < 4)
            continue;
        for (j = 0; j < 3; j++) {
            s64 sum = 0;
            for (k = 0; k < 3; k++)
                sum += (s64)m[j][k] * r32s(p + k * 4);
            normal[j] = (s32)(sum >> 16);
        }
        facing = (float)normal[0] * c[0]->x + (float)normal[1] * c[0]->y + (float)normal[2] * c[0]->z;
        if (facing >= (float)view.back) {
            if (!(flags & 1))
                continue;
            for (j = 0; j < 3; j++)
                normal[j] = -normal[j];
        }
        switch (sort & 3) {
        case 0:
            depth = depth_before;
            break;
        case 1:
            depth = c[0]->depth;
            for (j = 1; j < 4; j++)
                if (c[j]->depth < depth)
                    depth = c[j]->depth;
            break;
        case 2:
            depth = c[0]->depth;
            for (j = 1; j < 4; j++)
                if (c[j]->depth > depth)
                    depth = c[j]->depth;
            break;
        default:
            depth = (int)floorf((c[0]->z + c[1]->z + c[2]->z + c[3]->z) / 4);
        }
        depth_before = (s16)depth;
        if (sort & 0x40 ? depth <= nearest / 2 || depth - nearest > view.limit
                        : depth < nearest || depth - nearest > view.limit)
            continue;
        q = new_quad();
        q->thing = thing;
        q->model = 1;
        q->shine = (u8)(thing_kind(thing) & (SHINES | SHINES_A_LITTLE));
        q->front = view.distance / (float)(4 << view.level);
        q->control = r16u(look + 10);
        mode = r16u(look + 4);
        color = r16u(look + 6);
        gouraud = r16u(look + 8);
        if (sort & 4) {
            const u32 texture = TEXTURES + r16u(look + 2) * 8u;
            q->picture = r16u(texture + 4);
            q->size = r16u(texture + 6);
        }
        if (sort & 8) {
            const int light = light_on(normal);
            if (!(sort & 4)) {
                const u32 table = r32u(SGL + 100) + (u32)(light >> 3) * 32;
                color = (u16)(0x8000 | r8u(table + (color & 31)) | r8u(table + 0x400 + (color >> 5 & 31)) << 5 |
                              r8u(table + 0x800 + (color >> 10 & 31)) << 10);
            } else if ((mode & 0x38) == 0x28) {
                gouraud = (u16)(0xFFE0 + (light >> 3));
                mode = (u16)((mode & ~7) | 4);
            }
        }
        q->mode = mode;
        q->color = color;
        q->gouraud = gouraud;
        sort_by(q, depth, i);
        for (j = 0; j < 4; j++) {
            q->x[j] = c[j]->x * view.distance + view.middle_x * c[j]->z;
            q->y[j] = c[j]->y * view.distance + view.middle_y * c[j]->z;
            q->w[j] = c[j]->z;
        }
    }
}

/* ---- sprites ---- */

/* slDispSprite and slPutSprite: a picture around a point, made larger or smaller, and turned if turned */
static void draw_sprite(u32 c, int turned)
{
    static const float across[4] = { 0.5f, 0, 0.5f, 1 };
    const u32 direction = r16u(c + 4), texture = TEXTURES + r16u(c + 8) * 8u;
    const float scale = fixed(c + 24);
    const float width = r16u(texture) * scale, height = r16u(texture + 2) * scale;
    const float sine = turned ? fixed(c + 28) : 0, cosine = turned ? fixed(c + 32) : 1;
    int place = direction >> 8 & 15, corner;
    const int depth = r16u(c + 6);
    const float at[3] = { view.middle_x + fixed(c + 16), view.middle_y + fixed(c + 20), (float)depth };
    float left, top;
    Quad *q;
    u8 kind;

    if (depth > view.limit)
        return;
    if (!(place & 3) || !(place & 12))
        place = turned ? 10 : (place & 3 ? place : place | 2) | (place & 12 ? 0 : 8);
    left = -across[place & 3] * width;
    top = -across[place >> 2] * height;
    q = new_quad();
    q->thing = moving_sprite(c, at, &kind);
    q->flat = !(kind & IN_THE_WORLD);
    q->shine = kind & (SHINES | SHINES_A_LITTLE);
    q->radar = (kind & ON_THE_RADAR) != 0;
    q->control = (u16)((direction & 0x30) | 2);
    q->mode = r16u(c + 12);
    q->color = r16u(c + 14);
    q->gouraud = r16u(c + 10);
    q->picture = r16u(texture + 4);
    q->size = r16u(texture + 6);
    group++;
    sort_by(q, depth, 0);
    for (corner = 0; corner < 4; corner++) {
        const float x = left + (corner == 1 || corner == 2 ? width : 0), y = top + (corner >= 2 ? height : 0);
        q->x[corner] = at[0] + x * cosine - y * sine;
        q->y[corner] = at[1] + x * sine + y * cosine;
        q->w[corner] = 1;
    }
}

/* A command for VDP1 as it is, from the game (slSetSprite) */
static void draw_command(u32 s)
{
    Quad *q = new_quad();
    float x[4], y[4];
    const int kind = r16u(s) & 15, place = r16u(s) >> 8 & 15;
    int i;

    q->control = r16u(s);
    q->mode = r16u(s + 4);
    q->color = r16u(s + 6);
    q->picture = r16u(s + 8);
    q->size = r16u(s + 10);
    q->gouraud = r16u(s + 28);
    group++;
    sort_by(q, r16u(s + 30), 0);
    for (i = 0; i < 4; i++) {
        x[i] = r16s(s + 12 + (u32)i * 4);
        y[i] = r16s(s + 14 + (u32)i * 4);
    }
    if (kind == 0) {
        x[1] = x[2] = x[0] + (q->size >> 8 & 63) * 8;
        y[2] = y[3] = y[0] + (q->size & 255);
        x[3] = x[0];
        y[1] = y[0];
    } else if (kind == 1 && place) {
        const float w = x[1], h = y[1];
        static const float across[4] = { 0, 0, 0.5f, 1 };
        x[0] -= w * across[place & 3];
        y[0] -= h * across[place >> 2];
        x[1] = x[2] = x[0] + w;
        y[2] = y[3] = y[0] + h;
        x[3] = x[0];
        y[1] = y[0];
    } else if (kind == 1) {
        x[1] = x[2] = x[2] + 1;
        y[3] = y[2] = y[2] + 1;
        x[3] = x[0];
        y[1] = y[0];
    } else if (kind < 5 && x[0] == x[3] && x[1] == x[2] && y[0] == y[1] && y[2] == y[3]) {
        x[x[1] < x[0] ? 0 : 1]++;       /* the last dots belong to it */
        x[2] = x[1];
        x[3] = x[0];
        y[y[2] < y[0] ? 0 : 2]++;
        y[1] = y[0];
        y[3] = y[2];
    }
    for (i = 0; i < 4; i++) {
        q->x[i] = view.middle_x + x[i];
        q->y[i] = view.middle_y + y[i];
        q->w[i] = 1;
    }
}

static void set_window(u32 c)
{
    const int n = r16u(c + 4) & 1;
    Window *w = &windows[n];

    view.window = n;
    view.limit = r16s(c + 6);
    w->left = r16s(c + 8);
    w->top = r16s(c + 10);
    w->right = r16s(c + 12);
    w->bottom = r16s(c + 14);
    view.middle_x = r16s(c + 16);
    view.middle_y = r16s(c + 18);
    if (!n)
        first_view = view;
}

/* Does what the second CPU would have to do now */
void sgl_drain(void)
{
    u32 c = COMMANDS, end = r32u(COMMAND_NEXT) | 0x20000000u, i;

    while (c < end) {
        switch (r32u(c)) {
        case 4:                                 /* the end of a frame, which slSynch below does */
            c += 4;
            break;
        case 8:
            set_mode(r32u(c + 4) / 4);
            c += 8;
            break;
        case 12:
            view.distance = fixed(c + 4);
            if (!view.window)
                first_view.distance = view.distance;
            c += 8;
            break;
        case 16:
            set_window(c);
            c += 20;
            break;
        case 20:
            draw_model(r32u(c + 8), r32u(c + 4), r32u(c + 16), r32u(c + 12), r32u(c + 20), c + 24);
            c += 72;
            break;
        case 24:
            draw_sprite(c, 1);
            c += 36;
            break;
        case 28:
            draw_sprite(c, 0);
            c += 28;
            break;
        case 36:
            for (i = 0; i < 3; i++) {
                view.light[i] = r32s(c + 4 + i * 4);
                w32u(SGL + 88 + i * 4, r32u(c + 4 + i * 4));
            }
            c += 16;
            break;
        case 40:
            for (i = 0; i < r32u(c + 8); i++)
                draw_command(r32u(c + 4) - i * 36);
            w32u(SPRITE_NEXT, r32u(SPRITE_NEXT) + r32u(c + 8) * 36);
            c += 16;
            break;
        case 44:
            c += 4;
            break;
        case 52:
            view.level = (int)r32u(c + 4);
            if (!view.window)
                first_view.level = view.level;
            c += 8;
            break;
        case 60:                                /* how near things are cut, and what is cut at the window: all is here */
        case 68:
            c += 8;
            break;
        case 64:
            view.back = r32s(c + 4);
            c += 8;
            break;
        default:
            fail("SGL's command %u at %08X is not known", r32u(c), c);
        }
    }
    w32u(COMMAND_NEXT, COMMANDS);
    motion_commands();
}

/* The first CPU's matrix, or a model's place as the second CPU gets it */
static u32 put_model(u32 p)
{
    const u32 vertices = r32u(p + 4), polygons = r32u(p + 12), used = r32u(SGL + 116), most = r32u(SGL + 136);

    w8u(SGL + 115, 1);
    w16u(SGL + 170, r16u(SGL + 170) + 1u);
    if ((used & 0xFFFF) + vertices <= (most & 0xFFFF) && (used >> 16) + polygons <= most >> 16)
        w32u(SGL + 116, used + (polygons << 16) + vertices);
    else if (!wide_extra() && !farther())       /* more than the Saturn could draw: it isn't seen */
        return 0;
    if (map_is_ours())
        return 1;
    draw_model(r32u(p) & ~3u, vertices, r32u(p + 8) & ~3u, polygons, r32u(p + 16) & ~1u, r32u(SGL + 28));
    return 1;
}

u32 slPutPolygon(u32 p) { return put_model(p); }
u32 slPutPolygonS(u32 p) { return put_model(p); }
u32 slDispPolygon(u32 p, u32 step) { (void)step; return put_model(p); }

/* ---- the frame ---- */

/* The game's fade_far_sprites goes over SGL's sorted lists, one for each 256 of depth, and mixes what is far with what
 * is behind it. Here it gets such lists of what was drawn so far, 40 bytes for each as on the Saturn. */
static void fade_far(u32 routine)
{
    enum { LISTS = 0x07900000, FIRST = LISTS + 0x400, SIZE = 40, MOST = 0x8000 };
    const u32 kept = r32u(SGL + 56);
    int i, more, count;

    sgl_drain();
    more = farther();
    count = quad_count < MOST ? quad_count : MOST;
    zero(LISTS, 0x400);
    for (i = 0; i < count; i++) {
        const u32 s = FIRST + (u32)i * SIZE;
        int depth = 0x7FFF - (int)quads[i].depth;
        u32 list;
        depth = quads[i].flat || depth < more ? 0 : depth - more;
        if (depth > 0x7FF && stage_number >= 0 && depth >= (r16s(stage_place(FAR_FADE)) + 6) * 256)
            depth = (r16s(stage_place(FAR_FADE)) + 6) * 256 - 1;    /* what the Saturn didn't show at all */
        list = LISTS + (u32)(depth >> 8 & 255) * 4;
        w16u(s + 6, quads[i].color);
        w16u(s + 30, (u32)depth);
        w32u(s + 32, r32u(list));
        w32u(list, s);
    }
    w32u(SGL + 56, LISTS);
    call_at(routine, 0, 0, 0, 0, 0, 0, 0, 0);
    w32u(SGL + 56, kept);
    for (i = 0; i < count; i++)
        quads[i].color = r16u(FIRST + (u32)i * SIZE + 6);
}

/* A routine for the second CPU. It is done at once; it must not see the first one's matrices change */
u32 slSlaveFunc(u32 routine, u32 argument)
{
    u8 kept[20 * 48];
    const u32 matrix = r32u(SGL + 28), depth = r8u(SGL + 32);
    const Routine *r = routine_at(routine);

    if (r && strstr(r->name, "_fade_far_sprites")) {
        fade_far(routine);
        return 0;
    }
    memcpy(kept, at(A_MatrixBuf), sizeof kept);
    call_at(routine, argument, 0, 0, 0, 0, 0, 0, 0);
    memcpy(at(A_MatrixBuf), kept, sizeof kept);
    w32u(SGL + 28, matrix);
    w8u(SGL + 32, depth);
    return 0;
}

u32 slTransferEntry(u32 from, u32 to, u32 size)
{
    if (!size || transfer_count == 64)
        return 0;
    transfers[transfer_count].from = from;
    transfers[transfer_count].to = to;
    transfers[transfer_count++].size = size;
    return 1;
}

u32 slCashPurge(void) { return 0; }
u32 slRequestCommand(u32 command, u32 wait) { (void)command; (void)wait; return 0; }
u32 slGetSoundOutput(void) { return 1; }

u32 DMA_ScuMemCopy(u32 to, u32 from, u32 size)
{
    copy(to, from, size);
    return 0;
}

static u32 run(u32 address, int count, u32 a, u32 b)
{
    u32 args[2];
    args[0] = a;
    args[1] = b;
    return sh2_run(address, 0, count, args);
}

/* What SGL's interrupt does at the start of the vertical blank */
static void vertical_blank(int last)
{
    int i;

    if (last) {
        copy(0x05F80000u, VDP2_REGISTERS, 0x120);
        if (r16u(SGL + 224) & 48 && r8u(SGL + 204) & 1) {
            const u32 to = r32u(SGL + 532);
            copy(to, A_RotScrParA, 96);
            copy(to + 128, A_RotScrParA + 104, 96);
        }
    }
    for (i = 0; i < transfer_count; i++)
        copy(transfers[i].to, transfers[i].from, transfers[i].size);
    transfer_count = 0;
    if (FUNCTION_VBLANK)
        call_at(FUNCTION_VBLANK, 0, 0, 0, 0, 0, 0, 0, 0);
    w16u(SGL + 34, r16u(SGL + 34) + 1u);
}

static void read_pads(void)
{
    const u32 pads = 0x07A00000u;

    w32u(A_pads, pads);
    w8u(A_pads_connected, 1);
    w8u(pads, 2);
    w8u(pads + 1, 2);
    w16u(pads + 2, pad_buttons());
}

static u32 pair(int high, int low) { return (u32)high << 16 | (u16)low; }

/* A frame starts with the first window. What the first CPU knows of it: slCheckOnScreen and others look there */
static void first_cpu_window(void)
{
    const Window w = windows[0];
    int x, y;

    view = first_view;
    x = (int)view.middle_x;
    y = (int)view.middle_y;
    w8u(SGL + 172, (u32)view.level);
    w16u(SGL + 112, (u32)view.limit);
    w32u(SGL + 104, (u32)(s32)(view.distance * 65536));
    w32u(SGL + 144, pair(x - w.left, y - w.top));
    w32u(SGL + 152, pair(0x140 + x - w.left, 0x200 + y - w.top));
    w32u(SGL + 132, pair(w.right - w.left + 1, w.bottom - w.top + 1));
    w32u(SGL + 140, pair(w.right - w.left + 0x281, w.bottom - w.top + 0x401));
    w32u(SGL + 124, pair(w.right - x, w.bottom - y));
    w32u(SGL + 120, pair(w.left - x, w.top - y));
}

/* How light and dark each of the 32 steps of a color gets, for the 32 steps of light; and VDP1's shades for them */
static void make_light_tables(void)
{
    const u32 table = r32u(A_CLOfstBuf);
    int light, color, i;

    w32u(SGL + 100, table);
    for (light = 0; light < 32; light++) {
        for (color = 0; color < 32; color++) {
            int v = color - 16 + light;
            v = v < 0 ? 0 : v > 31 ? 31 : v;
            for (i = 0; i < 3; i++)
                w8u(table + (u32)(light * 32 + color + i * 0x400), (u32)v);
        }
        for (i = 0; i < 4; i++)
            w16u(0x05C7FF00u + (u32)(light * 8 + i * 2), (u32)light * 0x0421);
    }
}

u32 slSynch(void)
{
    const u32 frames = r8u(SGL + 18);           /* blanks for each picture; from 128 on: as many as it needs, but so many */
    int blanks, i;

    sgl_drain();
    if (quad_count)
        qsort(quads, (size_t)quad_count, sizeof *quads, compare);
    run(A_slRandom, 0, 0, 0);
    blanks = frames >= 128 ? (int)(256 - frames) : (int)frames;
    if (blanks < 1)
        blanks = 1;
    for (i = 0; i < blanks; i++)
        vertical_blank(i == blanks - 1);
    if (r32u(SGL + 972))
        call_at(r32u(SGL + 972), 0, 0, 0, 0, 0, 0, 0, 0);
    wide_frame();
    motion_find();
    frame_shown(blanks);
    motion_next();
    read_pads();

    quad_count = 0;
    group = 0;
    depth_before = 0;
    w8u(SGL + 19, frames);
    w32u(SGL + 116, 0);
    w16u(SGL + 170, 0);
    w32u(SPRITE_NEXT, r32u(A_SpriteBuf) + (r32u(A_SpriteBufSize) >> 1) - 36);
    w32u(COMMAND_NEXT, COMMANDS);
    first_cpu_window();
    w16u(SGL + 114, 0);
    w16u(SGL + 162, 0);
    w16u(SGL + 196, 0);
    return 0;
}

u32 slInitSynch(void) { return slSynch(); }

u32 slDynamicFrame(u32 on)
{
    w8u(SGL + 176, (r8u(SGL + 176) & 127u) | (on ? 128u : 0));
    return 1;
}

u32 slInitSystem(u32 mode, u32 textures, u32 frames)
{
    mode &= 31;
    run(A_slInitMatrix, 0, 0, 0);
    run(A_slInitScroll, 1, mode, 0);
    run(A_slInitInterrupt, 2, mode, (u32)(s32)(s8)frames);
    run(A_slInitSprite, 2, mode, textures);
    set_mode(mode);
    w32u(COMMAND_NEXT, COMMANDS);
    w32u(SGL + 108, r32u(SGL + 104));
    w8u(SGL + 19, 5);
    make_light_tables();
    read_pads();
    slSynch();
    slSynch();
    slSynch();
    return 0;
}
