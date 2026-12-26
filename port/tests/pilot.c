/* Plays stages by itself, for tests: cmake -DPILOT=ON, then  bulkslash --pilot STAGE ...
 *
 * It goes from target to target, and hits what the game lists for the player's shots as they would (hits.c). Energy and
 * time don't run out. All the rest is left to the game: what an enemy does, what a stage asks for, its boss, its end. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/main.h"
#include "../src/game.h"
#include "../gen/addresses.h"
#include "../gen/pilot.h"

enum { OBJECT = 240, HIT = 2, HIT_BY = 6, KIND = 8, STEP = 18, PLACE = 20, ROOT = 95, AFTER = 97, LIFE = 116, POINTS = 118,
    MATRIX_PLACE = 164, ONE = 0x10000 };

int pilot_stage = -1, pilot_hit = 24, pilot_every = 0;
const char *pilot_folder = ".";
static const StagePlaces *v;
static int now = -1, frames, was_left, was_room, was_battle, was_result, bored;
static u32 kinds[8];

#define OBJ(n) (v->objects + (u32)(n) * OBJECT)

static void say(const char *what, int n) { printf("%6d  %s %d\n", frames, what, n); fflush(stdout); }

/* as hit_player_shots_objects does it */
static void hit(u32 o, int damage)
{
    w16u(o + HIT, r16u(o + HIT) | 0x8000);
    if (r16s(o + LIFE) > 0) {
        const int life = r16s(o + LIFE) - damage;
        w16u(o + LIFE, (u32)(life > 0 ? life : 0));
        if (life <= 0) {
            w16u(o + HIT_BY, r16u(o + HIT_BY) & 0x7F7F);
            w32u(v->player + 0x70, r32u(v->player + 0x70) + r16u(o + POINTS));
        }
    }
}

/* What the player has to bring or to protect */
static int is_ours(int n)
{
    int i;

    if (n >= 0 && pilot_stage == 2 && !r16s(A_second_battle) && r32u(OBJ(n) + PLACE) == r32u(v->targets + 4) &&
        r32u(OBJ(n) + PLACE + 8) == r32u(v->targets + 12))
        return 1;
    for (i = 0; i < 4 && pilot_stage == 3; i++)
        if (r8s(v->bomb_objects + (u32)i) == n)
            return 1;
    return 0;
}

static void shoot(void)
{
    int n, k;

    for (n = r8s(v->next_target_object + 112); n >= 0; n = r8s(v->next_target_object + (u32)n)) {
        if (r16s(OBJ(n) + HIT) < 0 || is_ours(n) || is_ours(r8s(OBJ(n) + ROOT)))
            continue;
        w16u(OBJ(n) + HIT, r16u(OBJ(n) + HIT) | 1);
        kinds[r16u(OBJ(n) + KIND) >> 5 & 7] |= 1u << (r16u(OBJ(n) + KIND) & 31);
        if (r16u(OBJ(n)) & 16)
            for (k = r8s(OBJ(n) + ROOT); k >= 0; k = r8s(OBJ(k) + AFTER))
                hit(OBJ(k), pilot_hit);
        else
            hit(OBJ(n), pilot_hit);
    }
}

static int want_x, want_y, want_z, wanted;               /* where it is going */
static int at_x, at_y, at_z, at_room = -1;
static int turn, stay;                                  /* which target, and for how long it is there */

static void go(int x, int y, int z) { want_x = x, want_y = y, want_z = z, wanted = 1; }

static int toward(int from, int to) { return from + SDL_clamp(to - from, -24, 24); }

/* A little each time, as a player would: the game puts objects at the edge of what is near. Walls don't stop it. */
static void fly(void)
{
    const int room = v->room ? r16s(v->room) : 0;
    const u32 p = v->player + 8;

    if (!wanted || room != at_room || r32u(v->player_warp)) {
        at_x = r16s(p), at_y = r16s(p + 4), at_z = r16s(p + 8);
        at_room = room;
        return;
    }
    at_x = toward(at_x, want_x), at_y = toward(at_y, want_y), at_z = toward(at_z, want_z);
    w32s(p, at_x * ONE), w32s(p + 4, at_y * ONE), w32s(p + 8, at_z * ONE);
}

static int target(int i, int field) { return r16s(v->targets + (u32)i * 20 + (u32)field); }

/* What the player would do next in this stage */
static void choose(void)
{
    const int room = v->room ? r16s(v->room) : 0;
    const int round = frames / 90 & 3, dx = (round & 1 ? 200 : -200), dz = (round & 2 ? 200 : -200);
    int i, k;

    wanted = 0;
    if (pilot_stage == 4) {
        if (room < 5) {                                 /* a key card on each floor, then the lift */
            u32 e = v->elevators + (u32)room * 20;
            if (r16s(e + 4) != room + 1)
                e += 10;                                /* the other one goes up */
            if (r8u(v->object_destroyed + (u32)room))
                go(r16s(e), -16, r16s(e + 2));
            else if (target(room, 0) & 1)
                go(target(room, 4), target(room, 8), target(room, 12));
        } else if (!r16s(A_second_battle))
            go(10752, -60, 4992);
        return;
    }
    if (pilot_stage == 6) {
        if (room == 4)
            go(11264, -320, 7168);                      /* the crystal */
        else if (!r8u(v->object_destroyed))             /* the open door */
            go(r16s(v->room_doors + (u32)room * 12 + 6), -16, r16s(v->room_doors + (u32)room * 12 + 8));
        return;
    }
    if (r16s(A_second_battle))
        return;
    if (pilot_stage == 3) {                             /* a bomb to each place, as if the plane carried it */
        for (i = 0; i < 4; i++) {
            const int b = r8s(v->bomb_objects + (u32)i);
            if (b < 0 || r16s(OBJ(b) + STEP))
                continue;
            k = turn & 3;
            go(target(k, 4), -508, target(k, 12));
            if (at_x == want_x && at_y == want_y && at_z == want_z && ++stay > 60)
                turn++, stay = 0;               /* one was here already */
            w32s(OBJ(b) + PLACE, at_x * ONE);
            w32s(OBJ(b) + PLACE + 4, (at_y + 60) * ONE);
            w32s(OBJ(b) + PLACE + 8, at_z * ONE);
            return;
        }
        for (i = 0; i < 4; i++)                         /* none here: to one that is left */
            if (!r8u(v->object_destroyed + 4 + (u32)i)) {
                go(target(4 + i, 4) + dx, -200, target(4 + i, 12) + dz);
                return;
            }
        return;
    }
    if (pilot_stage == 2 && target(0, 0)) {             /* beside the ship */
        go(target(0, 4) + dx, target(0, 8) - 100, target(0, 12) + dz);
        return;
    }
    for (i = k = 0; i < 16; i++)
        k += target(i, 0) > 0;
    k = k ? turn % k : 0;
    for (i = 0; i < 16; i++)
        if (target(i, 0) > 0 && k-- == 0) {             /* round and round: a destroyed one stays in the list */
            go(target(i, 4) + dx, -200, target(i, 12) + dz);
            if (abs(at_x - target(i, 4)) < 300 && abs(at_z - target(i, 12)) < 300 && ++stay > 240)
                turn++, stay = 0;
            return;
        }
}

/* After each picture; 1: this one is to be saved too */
int pilot_frame(void)
{
    static int won;
    int i, in_stage;

    if (pilot_stage < 0)
        return 0;
    if (!won && overlay && !strcmp(overlay->name, "select")) {  /* as if the stages before were won */
        const int before = pilot_stage / 3 * 3;
        w16s(A_stages_cleared, before);
        for (i = 0; i < before; i++)
            w8u(A_stage_cleared + (u32)i, 1);
        w16s(A_stage, pilot_stage);
    }
    in_stage = overlay && !strncmp(overlay->name, "stage", 5);
    if (!in_stage) {
        if (now >= 0)
            printf("%6d  left the stage for %s: result %d, stages cleared %d; kinds hit %08X %08X %08X\n", frames,
                overlay ? overlay->name : "main", was_result, r16s(A_stages_cleared), kinds[0], kinds[1], kinds[2]);
        fflush(stdout);
        won |= now >= 0 && was_result > 0;
        now = -1;
        return 0;
    }
    if (now < 0) {
        now = overlay->name[5] - '1';
        v = &stage_places[now];
        frames = was_result = was_battle = bored = 0;
        was_left = was_room = -1;
        say("starts stage", now + 1);
    }
    if (now != pilot_stage)
        return 0;
    frames++;
    if (frames < 60)
        return 0;
#define TELL(was, value, what) do { const int n_ = value; if (n_ != was) { was = n_; say(what, n_); bored = 0; } } while (0)
    TELL(was_left, r16s(v->targets_left), "targets left");
    if (v->room)
        TELL(was_room, r16s(v->room), "room");
    TELL(was_battle, r16s(A_second_battle), "boss");
    TELL(was_result, r16s(A_stage_result), "result");
    w16s(A_player_energy, 0x1000);
    if (r32s(A_time_left) > 0)
        w32s(A_time_left, 9000);
    if (!was_result && !r16s(v->talk_scene) && !r16s(v->camera)) {
        if (frames % 4 == 0)
            shoot();
        choose();
        fly();
    } else
        wanted = 0;
    if (++bored % 3000 == 0) {
        say("nothing new for this many frames:", bored);
        for (i = 0; i < 16; i++)
            if (r16u(v->targets + (u32)i * 20))
                printf("        target %d: %d at %d %d\n", i, r16s(v->targets + (u32)i * 20), r16s(v->targets + (u32)i * 20 + 4),
                    r16s(v->targets + (u32)i * 20 + 12));
        for (i = 0; i < 112; i++)
            if (r16u(OBJ(i)) & 1 && r16s(OBJ(i)) < 0 && !r8u(OBJ(i) + 98))
                printf("        object %d: kind %d step %d life %d at %d %d %d\n", i, r16u(OBJ(i) + KIND), r16s(OBJ(i) + STEP),
                    r16s(OBJ(i) + LIFE), r16s(OBJ(i) + PLACE), r16s(OBJ(i) + PLACE + 4), r16s(OBJ(i) + PLACE + 8));
        printf("        player at %d %d %d\n", r16s(v->player + 8), r16s(v->player + 12), r16s(v->player + 16));
    }
    return pilot_every && frames % pilot_every == 0;
}

/* its buttons, 0 for up: turns, shoots, jumps, changes its form now and then */
u16 pilot_buttons(void)
{
    static const u16 bit[] = { 0x0400, 0x0100, 0x0200, 0x1000, 0x8000, 0x4000, 0x2000, 0x0040, 0x0020, 0x0010 };
    u16 b = 0;

    if (now != pilot_stage || pilot_stage < 0 || frames < 60)
        return 0;
    if (frames % 8 < 4)
        b |= 0x0100;
    b |= bit[(u32)(frames / 40) * 2654435761u >> 16 & 7];
    return b;
}
