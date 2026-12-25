/* Messages */
#include "stage.h"

typedef struct { s32 x[3]; } Block12;
typedef struct { s16 f0; s8 f2; s8 f3; s8 f4; s8 f5; s8 f6; u8 f7; s8 f8; s8 f9; } Of_flying_characters;
extern s16 message_on, message_shown, message_wanted, message_frames, message_wait, flying_character_count, message_fly_step, message_frame;
extern s16 message_step, stage_ending;
extern s8 data_0605A4D3;
extern u8 message_characters[];
extern Of_flying_characters flying_characters[];
extern void draw_letter(), draw_warning(), draw_mission_complete(), draw_mission_failure(), draw_game_over(), draw_continue(), draw_time_up();
extern void message_target_cleared(), message_target_destroyed();
extern s32 fill_text(), fly_in_text(), text_locate(), message_fly_task();

void init_message(void)
{
    message_on = 0;
    message_wanted = 0;
    message_shown = 0;
}

void draw_letters(s8 *to, s32 value2, s32 amount)
{
    s8 value;

    while (*to) {
        value = *to;
        to++;
        draw_letter(value, value2, amount);
        value2 += 6;
    }
}

void draw_continue_count(void)
{
    struct 
{ s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } value3;
    s8 values[4];
    s16 value, value2;

    values[0] = data_0605A4D3 + 48;
    values[1] = 0;
    message_frames = 8;
    message_wait = -1;
    value3.f0 = 30;
    value3.f2 = 11;
    value3.f4 = 3;
    value3.f6 = 3;
    value3.f8 = message_characters;
    draw_letters(values, message_characters, 3);
    fly_in_text(*((Block12 *)(&value3)), 5, 0, 0);
    value = value3.f4;
    value2 = value3.f6;
    fill_text(text_locate((u8)value3.f0, (u8)value3.f2), value2, value, 0);
}

s32 message_warning(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_warning();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_mission_complete(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_mission_complete();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_mission_failure(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_mission_failure();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_game_over(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_game_over();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_continue(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_continue();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_continue_count(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_continue_count();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_time_up(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        flying_character_count = 0;
        draw_time_up();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 call_message(s32 routine)
{
    (*((void (*)())routine))();
}

void run_message(void)
{
    s32 values[9];

    values[0] = message_target_destroyed;
    values[1] = message_target_cleared;
    values[2] = message_mission_complete;
    values[3] = message_mission_failure;
    values[4] = message_warning;
    values[5] = message_time_up;
    values[6] = message_continue;
    values[7] = message_continue_count;
    values[8] = message_game_over;
    if (call_message(*((s32 *)((u8 *)values + message_shown * 4))))
        message_on = 0;
}

void message_task(void)
{
    s32 i;

    if (message_wanted)
        if (stage_ending && message_wanted <= 5)
            message_wanted = 0;
        else {
            if (message_on)
                for (i = 0; i < flying_character_count; i++) {
                    if (flying_characters[i].f6 >= 0)
                        *((s16 *)text_locate((u8)flying_characters[i].f6, flying_characters[i].f7)) = 0;
                }
            message_on = 1;
            message_shown = message_wanted - 1;
            message_wanted = 0;
            message_step = 0;
        }
    if (message_on)
        run_message();
}
