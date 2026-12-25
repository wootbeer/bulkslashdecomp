/* Messages */
#include "stage.h"

extern s16 message_on, message_shown, message_wanted, flying_character_count, message_fly_step, message_frame, message_frames, message_wait;
extern s16 targets_left, message_step, stage_ending;
extern FlyingCharacter flying_characters[];
extern u8 message_characters[];
extern s32 text_locate(), fly_in_text();
extern void draw_left(), draw_mission_complete(), draw_target_destroyed(), draw_target_cleared(), draw_mission_failure(), draw_game_over();
extern void draw_continue(), draw_continue_count(), draw_time_up();

void init_message(void)
{
    message_on = 0;
    message_wanted = 0;
    message_shown = 0;
}

void draw_big_digit(digit, where)
    s32 digit;
    s16 *where;
{
    s8 digits[10][5][5] = {{{2, 1, 1, 1, 3}, {1, 0, 0, 0, 1}, {1, 0, 0, 0, 1}, {1, 0, 0, 0, 1}, {4, 1, 1, 1, 5}}, {{0, 0, 1, 0, 0}, {0, 1, 1, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 1, 0, 0}, {0, 0, 1, 0, 0}}, {{2, 1, 1, 1, 3}, {0, 0, 0, 0, 1}, {2, 1, 1, 1, 5}, {1, 0, 0, 0, 0}, {1, 1, 1, 1, 1}}, {{2, 1, 1, 1, 3}, {1, 0, 0, 0, 1}, {0, 0, 1, 1, 7}, {1, 0, 0, 0, 1}, {4, 1, 1, 1, 5}}, {{1, 0, 0, 1, 0}, {1, 0, 0, 1, 0}, {1, 0, 0, 1, 0}, {1, 1, 1, 1, 1}, {0, 0, 0, 1, 0}}, {{1, 1, 1, 1, 1}, {1, 0, 0, 0, 0}, {1, 1, 1, 1, 3}, {0, 0, 0, 0, 1}, {4, 1, 1, 1, 5}}, {{2, 1, 1, 1, 1}, {1, 0, 0, 0, 0}, {1, 1, 1, 1, 3}, {1, 0, 0, 0, 1}, {4, 1, 1, 1, 5}}, {{1, 1, 1, 1, 1}, {1, 0, 0, 0, 1}, {0, 0, 0, 0, 1}, {0, 0, 0, 0, 1}, {0, 0, 0, 0, 1}}, {{2, 1, 1, 1, 3}, {1, 0, 0, 0, 1}, {6, 1, 1, 1, 7}, {1, 0, 0, 0, 1}, {4, 1, 1, 1, 5}}, {{2, 1, 1, 1, 3}, {1, 0, 0, 0, 1}, {4, 1, 1, 1, 1}, {0, 0, 0, 0, 1}, {1, 1, 1, 1, 5}}};
    s32 i, j;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 5; j++) {
            if (digits[digit][i][j])
                (where + j)[i * 5] = (digits[digit][i][j] - 1) | 0x3F0;
            else
                (where + j)[i * 5] = 0;
        }
    }
}

void draw_letter(s8 letter, s16 *where, s32 index)
{
    u16 v;

    if (letter != ' ') {
        if (letter >= '0' && letter <= '9') {
            v = (letter - '0') * 9 + 512;
            where[0] = v;
        } else {
            v = (letter - 'A') * 9 + 768;
            where[0] = v;
        }
        where[1] = v + 3;
        where[2] = v + 6;
        where[index] = v + 1;
        where[index + 1] = v + 4;
        where[index + 2] = v + 7;
        where[index * 2] = v + 2;
        where[index * 2 + 1] = v + 5;
        where[index * 2 + 2] = v + 8;
    }
}

void draw_letters(to, value2, amount)
    s8 *to;
    s32 value2;
    s32 amount;
{
    s8 value;

    while (*to) {
        value = *to;
        to++;
        draw_letter(value, value2, amount);
        value2 += 6;
    }
}

void fly_in_text_task(void)
{
    s16 *to;
    s32 i, x, y;

    for (i = 0; i < flying_character_count; i++) {
        if (flying_characters[i].x >= 0) {
            to = text_locate((u8)flying_characters[i].x, flying_characters[i].y);
            *to = 0;
        }
    }
    for (i = 0; i < flying_character_count; i++) {
        x = flying_characters[i].from_x + (flying_characters[i].to_x - flying_characters[i].from_x) * message_frame / message_frames;
        y = flying_characters[i].from_y + (flying_characters[i].to_y - flying_characters[i].from_y) * message_frame / message_frames;
        if (x >= 0 && y >= 0 && y < 40 && y < 28) {
            to = text_locate((u8)x, (u8)y);
            if (!(*to & 0xFFF)) {
                *to = flying_characters[i].character;
                flying_characters[i].x = x;
                flying_characters[i].y = y;
            } else
                flying_characters[i].x = -1;
        } else
            flying_characters[i].x = -1;
        if (message_frame == message_frames)
            if (!message_fly_step) {
                flying_characters[i].from_x = flying_characters[i].to_x;
                flying_characters[i].from_y = flying_characters[i].to_y;
                flying_characters[i].to_x = flying_characters[i].next_x;
                flying_characters[i].to_y = flying_characters[i].next_y;
            } else if (flying_characters[i].x >= 0) {
                to = text_locate((u8)flying_characters[i].x, flying_characters[i].y);
                *to = 0;
            }
    }
}

void draw_warning(void)
{
    struct 
{ s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } value;
    s8 value2[8] = "WARNING";

    message_frames = 16;
    message_wait = 64;
    value.f0 = 10;
    value.f2 = 11;
    value.f4 = 21;
    value.f6 = 3;
    value.f8 = message_characters;
    draw_letters(value2, message_characters, 21);
    fly_in_text(*((Block12 *)(&value)), 5, 5, 3);
}

void draw_targets_left(void)
{
    struct 
{ s16 f0; s16 f2; s16 f4; s16 f6; s32 f8; } value;

    message_frames = 8;
    message_wait = 24;
    value.f0 = 17;
    value.f2 = 10;
    value.f4 = 5;
    value.f6 = 5;
    value.f8 = message_characters;
    draw_big_digit(targets_left, message_characters);
    fly_in_text(*((Block12 *)(&value)), 5, 5, 0);
}

s32 message_fly_task(void)
{
    switch (message_fly_step) {
    case 0:
        fly_in_text_task();
        if (message_frame == message_frames) {
            message_fly_step++;
            if (message_wait < 0)
                return 1;
        }
        message_frame++;
        break;
    case 1:
        if (!(--message_wait)) {
            message_fly_step++;
            message_frame = 0;
        }
        break;
    case 2:
        fly_in_text_task();
        if (message_frame == message_frames)
            return 1;
        message_frame++;
        break;
    }
    return 0;
}

s32 message_target_destroyed(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_target_destroyed();
        message_step++;
        break;
    case 1:
        if (message_fly_task()) {
            if (!targets_left) {
                message_step = 6;
                return 0;
            }
            message_step++;
        }
        break;
    case 2:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_left();
        message_step++;
        break;
    case 3:
        if (message_fly_task())
            message_step++;
        break;
    case 4:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_targets_left();
        message_step++;
        break;
    case 6:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_mission_complete();
        message_step++;
        break;
    case 5:
    case 7:
        if (message_fly_task())
            return 1;
    }
    return 0;
}

s32 message_target_cleared(void)
{
    switch (message_step) {
    case 0:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_target_cleared();
        message_step++;
        break;
    case 1:
        if (message_fly_task())
            message_step++;
        break;
    case 2:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_left();
        message_step++;
        break;
    case 3:
        if (message_fly_task())
            message_step++;
        break;
    case 4:
        message_fly_step = 0;
        message_frame = 0;
        *((u16 *)(&flying_character_count)) = 0;
        draw_targets_left();
        message_step++;
        break;
    case 5:
        if (message_fly_task())
            return 1;
    }
    return 0;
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
                    if (flying_characters[i].x >= 0)
                        *((s16 *)text_locate((u8)flying_characters[i].x, flying_characters[i].y)) = 0;
                }
            message_on = 1;
            message_shown = message_wanted - 1;
            message_wanted = 0;
            message_step = 0;
        }
    if (message_on)
        run_message();
}
