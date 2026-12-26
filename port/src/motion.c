/* Smoother motion: pictures between two of the game's own.
 *
 * A stage makes 30 pictures a second. To show more, each thing that is drawn has to be known again in the next frame.
 * tools/translate.py puts a note before each call that draws: where in the game the call is and which of the objects,
 * shots, buildings... it is for. What was drawn under the same note a frame ago is the same thing, unless it jumped.
 * What wasn't there is moved as the camera moved. render.c then draws everything part of the way from there to here. */
#include <math.h>
#include <stdlib.h>
#include "port.h"
#include "../gen/addresses.h"
#include "../gen/stages.h"

#define COMMANDS (r32u(A_CommandBuf) | 0x20000000u)
#define COMMAND_NEXT (SGL + 72)
enum { MOST_COMMANDS = 0x8000 };

typedef double Matrix[3][4];

typedef struct {
    u32 site, which;
    u8 kind, model, found;
    Matrix place;                   /* a model's; of a sprite only the column 3 is used: x, y on the screen, depth */
    float distance, middle_x, middle_y;
    Matrix back;                    /* from here to where it was a frame ago */
} Thing;

typedef struct {
    Thing *things;
    int count, room;
    Matrix view;
    int in_stage, turning_ok;
    Turning turning[2];
} Frame;
static Frame frames[2], *now = &frames[0], *before = &frames[1];
static int *table;                  /* of `before`: by site and which */
static int table_size;
static int cut = 1;                 /* the camera is somewhere else at once */

typedef struct {
    u32 site, which;
    u8 kind;
} Note;
static Note note, command_notes[MOST_COMMANDS];
static u32 calls[DRAW_SITES + 1], tree_calls, tree;

/* ---- who draws ---- */

void drawn_by(int site, int kind, int which)
{
    note.site = (u32)site;
    note.kind = (u8)kind;
    if (kind & OF_A_TREE)
        note.which = tree << 8 | (tree_calls++ & 255);
    else
        note.which = which >= 0 ? (u32)which : 0x80000000u | calls[site]++;
}

void tree_by(int site, int kind, int which)
{
    (void)kind;
    tree = (u32)site << 12 | (u32)(which + 1);
    tree_calls = 0;
}

u32 draw_sprite_by(int site, int kind, int which, u32 routine, u32 place, u32 attributes, u32 angle)
{
    const u32 from = ((r32u(COMMAND_NEXT) | 0x20000000u) - COMMANDS) / 4;
    const u32 result = library(routine, 3, place, attributes, angle);
    const u32 to = ((r32u(COMMAND_NEXT) | 0x20000000u) - COMMANDS) / 4;

    drawn_by(site, kind, which);
    if (to > from && from < MOST_COMMANDS)
        command_notes[from] = note;
    note.site = 0;
    return result;
}

void motion_commands(void) { memset(command_notes, 0, sizeof command_notes); }

static Thing *new_thing(const Note *n)
{
    Thing *t;

    if (now->count == now->room) {
        now->room = now->room * 2 + 1024;
        now->things = realloc(now->things, (size_t)now->room * sizeof *now->things);
        if (!now->things)
            fail("Not enough memory");
    }
    t = &now->things[now->count++];
    memset(t, 0, sizeof *t);
    t->site = n->site;
    t->which = n->which;
    t->kind = n->kind;
    return t;
}

int moving_model(const float place[3][4], float distance, float middle_x, float middle_y)
{
    Thing *t;
    int i, j;

    if (!note.site)
        return -1;
    t = new_thing(&note);
    note.site = 0;
    t->model = 1;
    t->distance = distance;
    t->middle_x = middle_x;
    t->middle_y = middle_y;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            t->place[i][j] = place[i][j];
    return now->count - 1;
}

int thing_kind(int thing) { return thing < 0 ? 0 : now->things[thing].kind; }

int moving_sprite(u32 command, const float at[3], u8 *kind)
{
    const u32 which = (command - COMMANDS) / 4;
    Thing *t;
    int i;

    *kind = FLAT;
    if (which >= MOST_COMMANDS || !command_notes[which].site)
        return -1;
    t = new_thing(&command_notes[which]);
    for (i = 0; i < 3; i++)
        t->place[i][3] = at[i];
    *kind = t->kind;
    return now->count - 1;
}

/* ---- where it was ---- */

static int inverse(const Matrix m, Matrix to)
{
    double d = 0;
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            const int a = (j + 1) % 3, b = (j + 2) % 3, c = (i + 1) % 3, e = (i + 2) % 3;
            to[i][j] = m[a][c] * m[b][e] - m[a][e] * m[b][c];
        }
    for (i = 0; i < 3; i++)
        d += m[0][i] * to[i][0];
    if (fabs(d) < 1e-9)
        return 0;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            to[i][j] /= d;
    for (i = 0; i < 3; i++)
        to[i][3] = -(to[i][0] * m[0][3] + to[i][1] * m[1][3] + to[i][2] * m[2][3]);
    return 1;
}

static void times(const Matrix a, const Matrix b, Matrix to)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            to[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + (j == 3 ? a[i][3] : 0);
}

static void nothing(Matrix m)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            m[i][j] = i == j;
}

static u32 mix(u32 site, u32 which) { return (site * 0x9E3779B1u ^ which * 0x85EBCA6Bu) >> 7; }

static void make_table(void)
{
    int i, size = 256;

    while (size < before->count * 2)
        size *= 2;
    if (size > table_size) {
        table = realloc(table, (size_t)size * sizeof *table);
        if (!table)
            fail("Not enough memory");
        table_size = size;
    }
    for (i = 0; i < table_size; i++)
        table[i] = -1;
    for (i = 0; i < before->count; i++) {
        u32 h = mix(before->things[i].site, before->things[i].which) & (u32)(table_size - 1);
        while (table[h] >= 0)
            h = (h + 1) & (u32)(table_size - 1);
        table[h] = i;
    }
}

static const Thing *same_before(const Thing *t)
{
    u32 h = mix(t->site, t->which) & (u32)(table_size - 1);

    for (; table[h] >= 0; h = (h + 1) & (u32)(table_size - 1)) {
        const Thing *b = &before->things[table[h]];
        if (b->site == t->site && b->which == t->which && b->model == t->model)
            return b;
    }
    return 0;
}

/* Is it turned so far that half of the way would look crushed? */
static int turned_far(const Matrix a, const Matrix b)
{
    int i, j;

    for (j = 0; j < 3; j++) {
        double dot = 0, la = 0, lb = 0;
        for (i = 0; i < 3; i++) {
            dot += a[i][j] * b[i][j];
            la += a[i][j] * a[i][j];
            lb += b[i][j] * b[i][j];
        }
        if (la > 0 && lb > 0 && dot < 0.5 * sqrt(la * lb))
            return 1;
    }
    return 0;
}

static void find_model(Thing *t, const Matrix camera, const Matrix world, const Matrix world_before)
{
    const Thing *b = same_before(t);
    Matrix a, c;
    double far = 0;
    int i;

    if (b) {
        if (t->kind & FLAT) {
            memcpy(a, t->place, sizeof a);
            memcpy(c, b->place, sizeof c);
        } else {
            times(world, t->place, a);
            times(world_before, b->place, c);
        }
        for (i = 0; i < 3; i++)
            far += (a[i][3] - c[i][3]) * (a[i][3] - c[i][3]);
        if (far > 250.0 * 250.0)            /* something else has its place now, or it jumped */
            b = 0;
        else if (turned_far(a, c)) {
            for (i = 0; i < 3; i++)         /* only its place moves */
                a[i][0] = i == 0, a[i][1] = i == 1, a[i][2] = i == 2, a[i][3] = b->place[i][3] - t->place[i][3];
            memcpy(t->back, a, sizeof a);
            t->found = 1;
            return;
        }
    }
    if (!b) {
        if (t->kind & FLAT)
            return;
        memcpy(t->back, camera, sizeof t->back);
        t->found = 1;
    } else if (inverse(t->place, a)) {
        times(b->place, a, t->back);
        t->found = 1;
    }
}

static void read_view(void)
{
    int i, j;

    now->in_stage = stage_number >= 0;
    nothing(now->view);
    if (now->in_stage)
        for (i = 0; i < 3; i++)
            for (j = 0; j < 4; j++)
                now->view[i][j] = r32s(stage_place(VIEW_MATRIX) + (u32)(j * 12 + i * 4)) / 65536.0;
}

void motion_find(void)
{
    Matrix world, world_before, camera;
    double angle, far = 0;
    int i, j;

    turning_screens(now->turning, 1);
    read_view();
    cut = now->in_stage != before->in_stage || !inverse(now->view, world) || !inverse(before->view, world_before);
    if (!cut) {
        times(before->view, world, camera);
        angle = camera[0][0] + camera[1][1] + camera[2][2];
        for (i = 0; i < 3; i++)
            far += (world[i][3] - world_before[i][3]) * (world[i][3] - world_before[i][3]);
        cut = angle < 1 + 2 * 0.8 || far > 400.0 * 400.0;          /* 37 degrees */
    }
    if (cut)
        return;
    make_table();
    for (i = 0; i < now->count; i++)
        if (now->things[i].model)
            find_model(&now->things[i], camera, world, world_before);
    for (i = 0; i < quad_count; i++) {
        Quad *q = &quads[i];
        const Thing *t = q->thing >= 0 ? &now->things[q->thing] : 0, *b;
        double x = 0, y = 0;
        memcpy(q->before_x, q->x, sizeof q->x);
        memcpy(q->before_y, q->y, sizeof q->y);
        memcpy(q->before_w, q->w, sizeof q->w);
        if (!t)
            continue;
        if (t->model) {
            if (!t->found)
                continue;
            for (j = 0; j < 4; j++) {
                const double z = q->w[j], u = (q->x[j] - t->middle_x * z) / t->distance, v = (q->y[j] - t->middle_y * z) / t->distance;
                const double c = t->back[2][0] * u + t->back[2][1] * v + t->back[2][2] * z + t->back[2][3];
                q->before_x[j] = (float)((t->back[0][0] * u + t->back[0][1] * v + t->back[0][2] * z + t->back[0][3]) * t->distance + t->middle_x * c);
                q->before_y[j] = (float)((t->back[1][0] * u + t->back[1][1] * v + t->back[1][2] * z + t->back[1][3]) * t->distance + t->middle_y * c);
                q->before_w[j] = (float)c;
            }
            continue;
        }
        b = same_before(t);
        if (b) {
            x = b->place[0][3] - t->place[0][3];
            y = b->place[1][3] - t->place[1][3];
            if (x * x + y * y > 60.0 * 60.0)
                b = 0;
        }
        if (!b && t->kind & IN_THE_WORLD) {
            const double d = screen_width / 2 * 1.7320508, z = t->place[2][3];      /* a stage sees 60 degrees */
            const double u = (t->place[0][3] - screen_width / 2) * z / d, v = (t->place[1][3] - screen_height / 2) * z / d;
            const double c = camera[2][0] * u + camera[2][1] * v + camera[2][2] * z + camera[2][3];
            if (c > 1 && z > 1) {
                x = (camera[0][0] * u + camera[0][1] * v + camera[0][2] * z + camera[0][3]) * d / c + screen_width / 2 - t->place[0][3];
                y = (camera[1][0] * u + camera[1][1] * v + camera[1][2] * z + camera[1][3]) * d / c + screen_height / 2 - t->place[1][3];
            }
            if (x * x + y * y > 60.0 * 60.0)
                x = y = 0;
        } else if (!b)
            x = y = 0;
        for (j = 0; j < 4; j++) {
            q->before_x[j] += (float)x;
            q->before_y[j] += (float)y;
        }
    }
}

int motion_cut(void) { return cut; }

void motion_next(void)
{
    Frame *f = before;

    before = now;
    now = f;
    now->count = 0;
    memset(calls, 0, sizeof calls);
    note.site = 0;
}

/* ---- the ground and the sky: VDP2's turning screens ---- */

static float number(u32 a, int bits) { return (float)((s32)(r32u(a) << (32 - bits)) >> (32 - bits) >> 6) / 1024.0f; }
static float whole(u32 a) { return (float)((s32)((u32)r16u(a) << 18) >> 18); }

static void read_turning(Turning *t, u32 a)
{
    static const u8 bits[] = { 29, 29, 29, 19, 19, 19, 19, 20, 20, 20, 20, 20, 20 };
    static const u8 places[] = { 52, 54, 56, 60, 62, 64 };
    int i;

    for (i = 0; i < 13; i++)
        t->at[i] = number(a + (u32)i * 4, bits[i]);
    for (i = 0; i < 6; i++)
        t->at[13 + i] = whole(a + places[i]);
    t->at[19] = number(a + 68, 30);
    t->at[20] = number(a + 72, 30);
    t->at[21] = number(a + 76, 24);
    t->at[22] = number(a + 80, 24);
    t->at[23] = 0;
}

void turning_screens(Turning two[2], float part)
{
    const u32 a = 0x05E00000u + ((((r16u(0x05F800BCu) & 7u) << 16 | r16u(0x05F800BEu)) << 1) & 0x7FF00u);
    int i, n;

    for (n = 0; n < 2; n++)
        read_turning(&two[n], a + (u32)n * 128);
    if (part >= 1 || cut)
        return;
    for (n = 0; n < 2; n++) {
        Turning *t = &two[n];
        const Turning *b = &before->turning[n];
        float move[24];
        for (i = 0; i < 24; i++) {
            move[i] = t->at[i] - b->at[i];
            if (i == 19 || i == 20)                 /* the sky goes around after 2048 dots */
                move[i] -= 2048 * roundf(move[i] / 2048);
        }
        for (i = 7; i < 13; i++)
            if (fabsf(move[i]) > 0.35f)
                break;
        if (i < 13)                                 /* turned in another way */
            continue;
        for (i = 0; i < 24; i++)
            t->at[i] -= move[i] * (1 - part);
    }
}

/* ---- */

void direction_of(float x, float y, float z, float to[3])
{
    const Frame *f = before;
    double d[3], far;
    int i;

    to[0] = to[1] = to[2] = 0;
    if (!f->in_stage)
        return;
    for (i = 0; i < 3; i++)
        d[i] = f->view[i][0] * (double)x + f->view[i][1] * (double)y + f->view[i][2] * (double)z + f->view[i][3];
    far = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] + 64 * 64);      /* near: from everywhere */
    to[0] = (float)(d[0] / far);
    to[1] = (float)(-d[1] / far);
    to[2] = (float)(d[2] / far);
}

float side_of(float x, float y, float z)
{
    float d[3];

    direction_of(x, y, z, d);
    return d[0];
}

float distance_of(float x, float y, float z)
{
    const Frame *f = before;
    double far = 0;
    int i;

    if (!f->in_stage)
        return 0;
    for (i = 0; i < 3; i++) {
        const double d = f->view[i][0] * (double)x + f->view[i][1] * (double)y + f->view[i][2] * (double)z + f->view[i][3];
        far += d * d;
    }
    return (float)sqrt(far);
}

/* The camera as it is shown: part of the way from the frame before to the newest one. motion_next() was already called:
 * the newest is `before`, and `now` still has the one before that. */
static void view_shown(Matrix to, float part)
{
    int i, j;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++)
            to[i][j] = cut ? before->view[i][j] : now->view[i][j] + (before->view[i][j] - now->view[i][j]) * part;
}

/* From the world to the camera's space, and from there to that of the frame before; 0: nothing to go by */
int camera_seen(float to[3][4], float was[3][4], float part)
{
    Matrix view, world, back;
    int i, j;

    if (!before->in_stage || !inverse(before->view, world))
        return 0;
    view_shown(view, part);
    if (cut)
        nothing(back);
    else
        times(now->view, world, back);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 4; j++) {
            to[i][j] = (float)view[i][j];
            was[i][j] = (float)back[i][j];
        }
    return 1;
}

/* The stages with a ground at the height 0 */
int ground_seen(float plane[4], float part)
{
    static const u8 has[7] = { 1, 1, 1, 0, 1, 1, 1 };         /* stage 4 is in space */
    Matrix view;
    int i;

    if (stage_number < 0 || !has[stage_number] || !before->in_stage)
        return 0;
    view_shown(view, part);
    plane[3] = 0;
    for (i = 0; i < 3; i++) {
        plane[i] = (float)view[i][1];
        plane[3] += plane[i] * (float)view[i][3];
    }
    return 1;
}
