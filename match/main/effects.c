#include "game.h"

extern s16 music_wanted, music_wanted_after, music_fading, sound_map_change, sound_map_wanted;
extern u8 SND_PauseSeq(u8 x), SND_ContSeq(u8 x);
void sound_mark_maps_loaded(void);
extern u32 slSquart(u32 x);
extern int abs(int x);

typedef struct {
    s16 x, angle;
    int y, z;
} Place;

/* A sound effect that waits to be played: the lowest level wins */
typedef struct {
    s16 level;
    s16 id;
    u8 time;
    u8 volume;
    u8 state;
    u8 placed;                  /* it comes from a place */
    int x, y, z;
} Effect;

extern Effect sound_requests[8];
extern u8 sound_table[][2];           /* of each effect: level, channel */
extern s16 effects_wait;               /* no effects now */

typedef struct {
    s16 level;
    s16 id;
    u8 time, volume, pan;
} Playing;
typedef struct { s16 x, y, z; } Ear;
extern Playing sounds_to_send[4];
extern void slSynch(void);
extern u8 sound_try_all_off(u8), sound_try_dsp_stop(u8), sound_try_change_map(u8);
extern int SND_SetSeqVl(u8, u8, u8), SND_StartSeq(u8, u8, u8, u8), SND_SetSeqPan(u8, u8, u8);

extern Ear ear;
extern s16 sounds_playing[8], sound_turn, music_now, music_before, no_disc;
extern u8 sound_map_wanted_low;                /* the low byte of sound_map_wanted */
extern int SND_StopSeq(int), slPushMatrix(void), slPopMatrix(void);
extern void SND_GetSeqStat(u16 *state, u8 channel);

void sound_reset_requests(void)
{
    int i;

    for (i = 0; i < 8; i++)
        sounds_playing[i] = -1;
    for (i = 0; i < 4; i++) {
        sounds_to_send[i].level = -1;
        sound_requests[i].level = -1;
        sound_requests[i + 4].level = -1;
        sound_requests[i].placed = 0;
        sound_requests[i + 4].placed = 0;
    }
    ear.x = ear.y = ear.z = 0;
    music_wanted = music_wanted_after = -1;
    music_fading = 0;
    sound_map_wanted = sound_map_change = 0;
    effects_wait = 0;
    sound_turn = 0;
    music_now = music_before = 0;
}

/* An entry of the sound driver's map: what is where in the sound RAM */
typedef struct {
    u8 where[4];
    u8 flags;                   /* 0x80: loaded */
    u8 size[3];
} MapEntry;

void sound_mark_maps_loaded(void)
{
    volatile u8 i;
    MapEntry *p;

    p = (MapEntry *)0x25A00500;
    for (i = 0; i < 8; i++) {
        p->flags |= 0x80;
        p++;
    }
}

void music_pause(void)
{
    if (sound_map_change == 0)
        SND_PauseSeq(0);
}

void music_continue(void)
{
    if (sound_map_change == 0)
        SND_ContSeq(0);
}

void music_play(u8 x)
{
    music_wanted = x;
}

void music_play_after(u8 x)
{
    music_wanted_after = x;
}

void music_fade_out(s16 step)
{
    if (music_fading == 0) {
        if (step == 0)
            step = 1;
        music_fading = -step;
    }
}

void music_fade_to(u8 x, s16 step)
{
    music_fade_out(step);
    music_play(x);
}

void music_fade_to_after(u8 x, s16 step)
{
    music_fade_out(step);
    music_play_after(x);
}

int sound_change_map_start(u8 x, s16 step)
{
    int done = 0;

    if (sound_map_change == 0) {
        music_fade_out(step);
        sound_map_change = -3;
        sound_map_wanted = x;
        done = 1;
    }
    return done;
}

void sound_change_map_end(void)
{
    if (sound_map_change > 0) {
        sound_mark_maps_loaded();
        sound_map_wanted = sound_map_change = 0;
    }
}

s16 sound_request(u16 first, u16 level, u16 id, u8 volume)
{
    u32 k;

    k = sound_table[id][1];
    if ((u16)sound_requests[k += first].level >= level && id <= 31) {
        sound_requests[k].level = level;
        sound_requests[k].id = id;
        sound_requests[k].time = (sound_table[id][0] >> 3) + 30;
        sound_requests[k].volume = volume;
        sound_requests[k].state = 0;
        return k;
    }
    return -1;
}

void sound_play(u16 id)
{
    u8 volume;
    s16 level, k;

    volume = 120;
    level = (sound_table[id][0] << 8) + (127 - volume) * 2;
    k = sound_request(0, level, id, volume);
    if (k >= 0)
        sound_requests[k].placed = 0;
}

void sound_play_2(u16 id)
{
    u8 volume;
    s16 level, k;

    volume = 120;
    level = (sound_table[id][0] << 8) + (127 - volume) * 2;
    k = sound_request(4, level, id, volume);
    if (k >= 0)
        sound_requests[k].placed = 0;
}

/* How loud something is there: 120 at the ear, 0 from 4096 or so on */
int sound_volume_at(Place *p)
{
    s16 d[3];
    s16 a;
    int far, sum, volume;

    d[0] = abs(ear.x - p->x);
    d[1] = abs(ear.y - (s16)(p->y >> 16));
    d[2] = abs(ear.z - (s16)(p->z >> 16));
    a = d[0] >= d[1] ? d[0] : d[1];
    far = a;
    if (far < d[2])
        far = d[2];
    sum = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
    volume = 0;
    if (sum <= 0xC3FFFF && far <= 0x0FFF)
        volume = 120 - (s16)(slSquart(sum) >> 5);
    return volume;
}

void sound_play_at(u16 id, Place *p)
{
    s16 volume, level, k;

    if (effects_wait == 0) {
        volume = sound_volume_at(p);
        level = (sound_table[id][0] << 8) + (127 - volume) * 2;
        k = sound_request(0, level, id, volume);
        if (k >= 0) {
            sound_requests[k].placed = 1;
            sound_requests[k].x = *(int *)p;
            sound_requests[k].y = p->y;
            sound_requests[k].z = p->z;
        }
    }
}

void sound_play_at_2(u16 id, Place *p)
{
    s16 volume, level, k;

    if (effects_wait == 0) {
        volume = sound_volume_at(p);
        level = (sound_table[id][0] << 8) + (127 - volume) * 2;
        k = sound_request(4, level, id, volume);
        if (k >= 0) {
            sound_requests[k].placed = 1;
            sound_requests[k].x = *(int *)p;
            sound_requests[k].y = p->y;
            sound_requests[k].z = p->z;
        }
    }
}

extern u16 stereo;               /* stereo */
extern int slConvert3Dto2D(int *from, int *to);

/* Where between the speakers: 0 to 127, 128 if mono */
u8 sound_pan_at(int *place)
{
    int seen[2];
    int x;

    if (stereo) {
        slConvert3Dto2D(place, seen);
        x = (seen[0] >> 2) + 64;
        if (x < 0)
            x = 0;
        if (x > 127)
            x = 127;
    } else
        x = 128;
    return x;
}

void sound_send(u8 channel, Playing it)
{
    u8 mono;

    mono = it.pan & 0x80;
    SND_SetSeqVl(channel, it.volume, 0);
    SND_StartSeq(channel, it.id >> 8, it.id, it.time);
    SND_SetSeqPan(channel, mono, it.pan & 0x7F);
}

void sound_task(void)
{
    int unused[4];
    u16 state[2];
    s16 i, n, k, c;

    if (no_disc == 0) {
        if (music_fading != 0) {
            if (music_fading < 0) {
                music_fading = -music_fading;
                SND_SetSeqVl(0, 0, (music_fading * 3) >> 3);
            } else {
                music_fading--;
                if (music_fading == 0)
                    SND_StopSeq(0);
            }
            effects_wait = 16;
        } else if (sound_map_change != 0) {
            if (sound_map_change < 0) {
                if (sound_map_change < -2) {
                    if (!sound_try_all_off(sound_map_wanted_low))
                        sound_map_change = -2;
                } else if (sound_map_change < -1) {
                    if (!sound_try_dsp_stop(sound_map_wanted_low))
                        sound_map_change = -1;
                } else {
                    if (!sound_try_change_map(sound_map_wanted_low))
                        sound_map_change = 1;
                }
            }
            effects_wait = 16;
        } else {
            n = music_wanted_after;
            if (music_wanted >= 0)
                n = music_wanted;
            if (n >= 0) {
                music_before = music_now;
                music_now = n;
                SND_SetSeqVl(0, 127, 0);
                SND_StartSeq(0, 1, n, 0);
                effects_wait = 96;
            }
            music_wanted = music_wanted_after = -1;
        }
    } else {
        sound_map_wanted = sound_map_change = 0;
    }
    slPushMatrix();
    for (i = 0; i < 2; i++) {
        k = i;
        if ((u16)sound_requests[i].level > (u16)sound_requests[i + 4].level)
            k = i + 4;
        if ((u16)sounds_to_send[i].level > (u16)sound_requests[k].level) {
            sounds_to_send[i].level = sound_requests[k].level;
            sounds_to_send[i].id = sound_requests[k].id;
            sounds_to_send[i].time = sound_requests[k].time;
            sounds_to_send[i].volume = sound_requests[k].volume;
            if (sound_requests[k].placed)
                sounds_to_send[i].pan = sound_pan_at(&sound_requests[k].x);
            else
                sounds_to_send[i].pan = 128;
        }
        sound_requests[i].level = sound_requests[i + 4].level = -1;
    }
    slPopMatrix();
    for (i = 6; i < 8; i++) {
        SND_GetSeqStat(state, i);
        if (state[0] == 0 && (sounds_playing[i] & 0xFF))
            sounds_playing[i] = -1;
        c = sounds_playing[i] & 0xFF;
        if (c <= 254)
            c++;
        sounds_playing[i] = c | (sounds_playing[i] & 0xFF00);
    }
    for (i = 0; i < 2; i++) {
        if (((sound_turn + i) & 1) == 0) {
            k = i + 6;
            if (sounds_to_send[i].level >= 0) {
                if ((u16)sounds_playing[k] > (u16)(sounds_to_send[i].level & 0xFF00)) {
                    if (*(u8 *)0x25A004E0 == 0) {
                        if (sound_map_change == 0)
                            sound_send(k, sounds_to_send[i]);
                        sounds_playing[k] = sounds_to_send[i].level & 0xFF00;
                        sounds_to_send[i].level = -1;
                    }
                } else
                    sounds_to_send[i].level = -1;
            }
        }
    }
    sound_turn++;
    if (effects_wait > 0)
        effects_wait--;
    else
        effects_wait = 0;
}
