/* More to see than on the Saturn: a wide picture, a longer view, the panels at the sides.
 *
 * The game is not to notice: what it decides by what is on the screen (an enemy out of sight can't be aimed at) stays
 * as it was, for a screen of 320 dots. */
#include <math.h>
#include "main.h"
#include "../gen/stages.h"

enum { SQUARE = 512, SQUARES = 16, PARTS = 128, REGISTERS = 0x05F80000 };

int stage_number = -1;
static int extra, extra_down;       /* dots on each side; above and below */
static float slide;                 /* of the panels: 1: at the picture's sides */
static int crossed;                 /* frames until they may go there */
static u32 hidden_object;           /* one that the game must take for out of sight */
static u16 hidden_hit;

u32 stage_place(int which)
{
    const u32 *p = &stage_places[stage_number].view_matrix;

    return p[which];
}

int wide_extra(void) { return extra; }
int tall_extra(void) { return extra_down; }
float panels_out(void) { return slide; }

/* The view distance and what is added to it, in whole steps of the far fade */
int farther(void)
{
    if (stage_number < 0 || settings.far_view < 1)
        return 0;
    return (r16s(stage_place(VIEW_DISTANCE)) * settings.far_view) & ~255;
}

/* ---- the panels ---- */

/* Is there anything in a cell of the two text screens? 0: numbers, 1: pictures. Both are 64 by 64 cells */
static int cell(int screen, int column, int row)
{
    const u32 character = r16u(REGISTERS + 0x28) >> (screen * 8) & 255u, pattern = r16u(REGISTERS + 0x30 + (u32)screen * 2);
    const u32 map = r16u(REGISTERS + 0x40 + (u32)screen * 4) & 63u, high = r16u(REGISTERS + 0x3C) >> (screen * 4) & 7u;
    const u32 bytes = character & 0x70 ? 64 : 32;
    u32 e, name, a, i;

    if (!(pattern & 0x8000) || character & 3)
        return 0;
    e = r16u(0x05E00000u + (((high << 6 | map) * 0x2000 + (u32)(row * 64 + column) * 2) & 0x7FFFF));
    name = pattern & 0x4000 ? (e & 0xFFF) | (pattern >> 2 & 7) << 12 : (e & 0x3FF) | (pattern & 31) << 10;
    a = 0x05E00000u + (name * 32 & 0x7FFFF);
    for (i = 0; i < bytes; i += 4)
        if (r32u(a + i))
            return 1;
    return 0;
}

/* Something goes across the places where the picture of the panels is cut (see vdp2.frag) */
static int crossing(void)
{
    int row, screen, column;

    if (extra_down) {                       /* the upper half goes up, the lower one down */
        for (screen = 0; screen < 2; screen++)
            for (column = 0; column < 40; column++)
                if (cell(screen, column, 13) && cell(screen, column, 14))
                    return 1;
        return 0;
    }
    for (row = 0; row < 28; row++)
        for (screen = 0; screen < 2; screen++) {
            const int right = row < 24 ? 31 : 29, top = row < 5 && !screen;     /* there the bars over all */
            if (!screen && row > 10 && row < 14)        /* there are messages, and no panels */
                continue;
            if ((!top && cell(screen, 10, row) && cell(screen, 11, row)) || (cell(screen, right - 1, row) && cell(screen, right, row)))
                return 1;
        }
    return 0;
}

static void move_panels(void)
{
    if ((!extra && !extra_down) || !settings.panels_out) {
        slide = 0;
        return;
    }
    if (r16s(stage_place(TALK_SCENE)) || r16s(stage_place(CAMERA))) {
        slide = 0;
        crossed = 2;
        return;
    }
    if (crossing())
        crossed = 40;
    else if (crossed)
        crossed--;
    slide += crossed ? -0.125f : 0.125f;
    slide = SDL_clamp(slide, 0.0f, 1.0f);
}

void wide_frame(void)
{
    int stage = -1;

    if (overlay && !SDL_strncmp(overlay->name, "stage", 5) && r16u(REGISTERS + 0x20) & 16)
        stage = overlay->name[5] - '1';
    stage_number = stage;
    extra = extra_down = 0;
    if (stage >= 0) {
        const float shape = picture_shape() / (4.0f / 3);
        if (shape > 1)
            extra = (int)ceilf((float)screen_width * (shape - 1) / 2);
        else
            extra_down = (int)ceilf((float)screen_height * (1 / shape - 1) / 2);
    }
    move_panels();
}

/* ---- what is on the screen ---- */

static void now_hidden(void)
{
    if (hidden_object)
        w16u(hidden_object + 2, (hidden_hit | 0x100u) & ~1u);
    hidden_object = 0;
}

/* slCheckOnScreen, for a screen with so many more dots on each side, above and below: how far behind the nearest place a ball is, or less than 0.
 * place is its middle, size twice its radius */
static s32 ball_on_screen(u32 place, u32 size, int more, int down)
{
    const u32 m = r32u(SGL + 28), distance = r32u(SGL + 104), near = distance >> r8u(SGL + 172);
    s32 at[3], middle[2], radius;
    u32 k;
    int i;

    for (i = 0; i < 3; i++) {
        const u32 r = m + (u32)i * 16;
        at[i] = (s32)((u32)(((s64)r32s(r) * r32s(place) + (s64)r32s(r + 4) * r32s(place + 4) +
                             (s64)r32s(r + 8) * r32s(place + 8)) >> 16) + r32u(r + 12));
    }
    if (at[2] < (s32)near)
        return -1;
    if ((u32)at[2] - near > (r32u(SGL + 112) & 0xFFFF0000u))
        return -2;
    k = slDivFX((u32)at[2], distance);
    radius = (s32)slMulFX((u32)((s32)size >> 1), k);
    for (i = 0; i < 2; i++)
        middle[i] = (s32)slMulFX((u32)at[i], k);
    if (middle[0] + radius < (r16s(SGL + 120) - more) * 65536 || middle[0] - radius > (r16s(SGL + 124) + more) * 65536 ||
        middle[1] + radius < (r16s(SGL + 122) - down) * 65536 || middle[1] - radius >= (r16s(SGL + 126) + down) * 65536)
        return -2;
    return at[2] - (s32)near;
}

u32 on_screen(u32 routine, int object, u32 place, u32 size)
{
    const s32 first = ball_on_screen(place, size, 0, 0);
    s32 wide;

    (void)routine;
#ifdef PILOT
    if ((u32)first != library(routine, 2, place, size))
        printf("slCheckOnScreen: %08X is not %08X\n", (unsigned)first, (unsigned)library(routine, 2, place, size));
#endif
    now_hidden();
    if (first >= 0 || (!extra && !extra_down))
        return (u32)first;
    wide = ball_on_screen(place, size, extra, extra_down);
    if (wide >= 0 && object) {              /* place is its matrix's, 164 bytes into it */
        hidden_object = place - 164;
        hidden_hit = r16u(hidden_object + 2);
    }
    return (u32)wide;
}

void objects_drawn(void) { now_hidden(); }

/* ---- the map ---- */

enum { MAP_SITE = DRAW_SITES };

static int ours;

void before_map(void) { ours = stage_number >= 0 && (extra || extra_down || farther()); }
int map_is_ours(void) { return ours; }

/* The stage's draw_map looks at 9 by 9 squares, by a table of what a screen of 320 dots shows. This looks at all that
 * are near enough. The stage's own runs too, but nothing of it is shown: the game reads some variables that it never
 * set (a beam's place in stage 2), and gets what other routines left on the stack. */
u32 draw_wide_map(void)
{
    const u32 view = stage_number >= 0 ? stage_place(VIEW_MATRIX) : 0;
    const int more = farther();
    u32 parts, sizes, place;
    s32 eye[3];
    int camera, distance, column, row, x, z, reach, i, k;

    if (!ours)
        return 0;
    ours = 0;
    parts = r32u(stage_place(MAP_PARTS));
    sizes = stage_place(BUILDING_SIZES);
    camera = r16u(stage_place(CAMERA));
    for (i = 0; i < 3; i++)
        eye[i] = r32s(stage_place(CAMERAS) + (u32)camera * 28 + (u32)i * 4);
    distance = (r16s(stage_place(SECOND_BATTLE)) ? 0x580 : r16s(stage_place(VIEW_DISTANCE))) + more;
    column = ((eye[0] >> 16) - 0x1000) >> 9;
    row = ((eye[2] >> 16) - 0x1000) >> 9;
    reach = distance / SQUARE + 2;
    place = guest_sp -= 16;
    slPushMatrix();
    slLoadMatrix(view);
    for (z = SDL_max(row - reach, 0); z <= SDL_min(row + reach, SQUARES - 1); z++)
        for (x = SDL_max(column - reach, 0); x <= SDL_min(column + reach, SQUARES - 1); x++) {
            const int number = (SQUARES - 1 - z) * SQUARES + x;
            const u32 part = parts + (u32)number * PARTS;
            const int hidden = r8u(stage_place(BUILDING_HIDDEN) + (u32)(u16)r16s(part + 2));
            if (hidden && stage_number != 0 && stage_number != 1 && stage_number != 5)
                continue;
            for (k = 0; k < r16u(part); k++) {
                const u32 building = part + 8 + (u32)k * 8;
                const u32 kind = r16u(building + 6), model = r32u(0x0023D000u + (kind & 255) * 4), s = sizes + (kind & 255) * 6;
                const s32 at_x = (s32)((u32)(r16s(part + 4) + r16s(building)) << 16), at_y = (s32)((u32)r16s(building + 2) << 16);
                const s32 at_z = (s32)((u32)(r16s(part + 6) + r16s(building + 4)) << 16);
                const int width = r16s(s), height = r16s(s + 2), depth = r16s(s + 4), size = SDL_max(width, depth);
                int high = SDL_max(SDL_abs(height) + 64, size);
                s32 on;
                if ((s32)model <= 0)
                    continue;
                high += high >> 1;
                w32s(place, (u32)at_x);
                w32s(place + 4, (u32)at_y + ((u32)height << 16));
                w32s(place + 8, (u32)at_z);
                on = ball_on_screen(place, (u32)high << 16, extra, extra_down);
                if (!camera && SDL_abs((at_x >> 16) - (eye[0] >> 16)) < width && SDL_abs((at_z >> 16) - (eye[2] >> 16)) < depth)
                    on = 0x1000000;                         /* one is in it */
                if (on <= 0 || on >= (size + distance) << 16)
                    continue;
                slTranslate((u32)at_x, (u32)at_y, (u32)at_z);
                slRotY((u32)(s32)(s16)(kind & 0xFF00));
                drawn_by(MAP_SITE, 0, number * 64 + k);
                slPutPolygonS(model);
                slLoadMatrix(view);
            }
        }
    slPopMatrix();
    guest_sp += 16;
    return 0;
}
