/* The pad shakes when the player is hit, near explosions, and with the heavier weapons. The game knows nothing of it:
 * its energy and the sounds it asks for are looked at. */
#include "main.h"
#include "input.h"
#include "../gen/addresses.h"

/* how strong, for the slow and the fast motor, and how long; near: only within so many units of the player */
enum { BEHIND = 150 };              /* so far behind the player the camera is */
static const struct { float low, high; int time, near; } feels[32] = {
    [3] = { 0.8f, 0.5f, 260, 500 },     /* explosions */
    [4] = { 0.5f, 0.4f, 180, 400 },
    [7] = { 0.3f, 0.6f, 90, 100 },      /* the sword hits */
    [8] = { 1.0f, 0.7f, 420, 700 },     /* the charged bomb */
    [14] = { 0.3f, 0.2f, 200, 100 },    /* robot to plane and back */
    [15] = { 0.2f, 0.3f, 90, 100 },     /* jump, more speed */
    [16] = { 0.0f, 0.4f, 70, 100 },     /* the sword swings */
    [17] = { 0.4f, 0.1f, 100, 100 },    /* against a wall */
    [21] = { 0.6f, 0.4f, 250, 600 },
};
static struct { float low, high; Uint64 until; } going[8];     /* the strongest of these is felt */
static float low, high;             /* what was sent last */
static Uint64 until;
static int energy_before = -1;

void rumble(float l, float h, int milliseconds)
{
    const float part = settings.rumble == 1 ? 0.5f : 1.0f;
    int i, first = 0;

    if (!settings.rumble)
        return;
    for (i = 1; i < (int)SDL_arraysize(going); i++)
        if (going[i].until < going[first].until)
            first = i;
    going[first].low = l * part;
    going[first].high = h * part;
    going[first].until = SDL_GetTicks() + (Uint64)milliseconds;
}

static void send(void)
{
    const Uint64 now = SDL_GetTicks();
    Uint64 end = now;
    float l = 0, h = 0;
    int i;

    for (i = 0; i < (int)SDL_arraysize(going); i++)
        if (going[i].until > now) {
            l = SDL_max(l, going[i].low);
            h = SDL_max(h, going[i].high);
            end = SDL_max(end, going[i].until);
        }
    if (l == low && h == high && (end <= until || l + h == 0))
        return;
    until = l + h > 0 ? end : 0;
    low = l;
    high = h;
    input_rumble(l, h, (int)(end - now));       /* it ends by itself, should the game stop */
#ifdef PILOT
    {
        extern int say_rumble;
        if (say_rumble)
            printf("rumble %.2f %.2f for %d ms\n", l, h, (int)(end - now));
    }
#endif
}

void rumble_effect(u32 id, u32 place)
{
    float far = 0, part;

    if (!settings.rumble || id >= 32 || !feels[id].time || r16u(A_demo) || stage_number < 0)
        return;
    if (place)
        far = distance_of((float)(r32s(place) >> 16), (float)(r32s(place + 4) >> 16), (float)(r32s(place + 8) >> 16));
    part = 1 - SDL_max(far - BEHIND, 0) / (float)feels[id].near;
    if (part > 0.2f)
        rumble(feels[id].low * part, feels[id].high * part, feels[id].time);
}

void rumble_frame(void)
{
    const int energy = stage_number >= 0 && !r16u(A_demo) ? r16s(A_player_energy) : -1;

    if (energy >= 0 && energy < energy_before) {        /* of 4096 */
        const float hit = SDL_min(0.35f + (float)(energy_before - energy) / 400, 1.0f);
        rumble(hit, hit * 0.8f, energy ? 150 + (int)(hit * 150) : 900);
    }
    energy_before = energy;
    send();
}
