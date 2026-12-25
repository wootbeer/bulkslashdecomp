/* Title */
#include "menu.h"

typedef struct { s32 f0; } Of_title_result;
typedef struct { s16 choice; } Menu;
extern Of_title_result title_result;
extern u8 data_060B0000[], VDP2_VRAM[];
extern s8 data_060FFC12;
extern s32 data_060FFC3C, data_060FFC68, data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44;
extern s16 next_program, menu_choice, title_choice, menu_moving, menu_frames, data_060FFD50, data_060FFD52, data_060FFD54, data_060FFD56;
extern s16 title_time_left, movie_asked;
extern Part parts[64];
extern u16 menu_pad_new;
extern s32 allow_soft_reset(), title_loop(), new_part(), slMulFX(), clear_screens(), color_fade_task(), send_palettes(), slDynamicFrame();
extern s32 slScrAutoDisp(), start_color_fade(), read_menu_pad(), sound_play(), cd_music_fade_out(), cd_music_stop(), menu_frame();
extern s32 cd_music_play(), options_menu(), start_color_offset_fade();
extern void slBack1ColSet(), slCharNbg0(), slCharNbg1(), slMapNbg0(), slMapNbg1(), slPageNbg0(), slPageNbg1(), slPlaneNbg0(), slPlaneNbg1();
extern void slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch(), slTVOff(), slVRAMMode();
extern void cd_music_task(), slTVOn();

void title_run(void)
{
    data_060FFC3C = data_060B0000;
    data_060FFC12 = 1;
    allow_soft_reset(1);
    title_loop();
    if (title_result.f0 == 2)
        next_program = -1;
    else
        next_program = 0;
    allow_soft_reset(0);
}

void part_title_menu(s16 number)
{
    u8 place[12];
    s32 depth, depth2;
    s8 part;
    s16 state;

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= -0x7C80;
        parts[number].flags |= 128;
        parts[number].draw_flags |= -0x7C80;
        parts[number].hidden = 0;
        parts[number].position.x = 0;
        parts[number].position.y = 0x580000;
        depth = (data_060FFC68 >> 1) | 1;
        parts[number].position.z = depth;
        parts[number].model = 2;
        parts[number].color = 272;
        part = parts[number].after;
        parts[part].flags |= 128;
        parts[part].draw_flags |= -0x7C80;
        parts[part].position.x = 0;
        parts[part].position.y = 0x380000;
        parts[part].position.z = depth;
        parts[part].model = 3;
        parts[part].color = 288;
        part = parts[part].after;
        parts[part].hidden = -1;
    }
    switch (parts[number].step) {
    case 0:
        part = parts[number].after;
        if (menu_frames & 32)
            parts[part].hidden = -1;
        else
            parts[part].hidden = 0;
        if (menu_moving) {
            parts[number].step++;
            parts[number].work[0] = 0;
            parts[number].work[1] = 32;
        }
        break;
    case 1:
        state = parts[number].work[0];
        if (!state) {
            parts[number].work[0]++;
            part = parts[number].after;
            parts[part].hidden = 0;
            parts[part].position.x = state;
            parts[part].position.y = 0x2C0000;
            depth2 = (data_060FFC68 >> 1) | 1;
            parts[part].position.z = depth2;
            parts[part].model = 0;
            parts[part].color = 256;
            part = parts[part].after;
            parts[part].flags |= 128;
            parts[part].draw_flags |= -0x7C80;
            parts[part].hidden = 0;
            parts[part].position.y = 0x3C0000;
            parts[part].position.z = depth2;
            parts[part].model = 1;
            parts[part].color = 256;
        }
        part = parts[number].after;
        parts[part].position.x = slMulFX(parts[number].work[1] * 512 << 2, -0xE00000);
        if (!title_choice)
            parts[part].color = 256;
        else
            parts[part].color = 272;
        part = parts[part].after;
        parts[part].position.x = slMulFX(parts[number].work[1] * 512 << 2, 0xE00000);
        if (!title_choice)
            parts[part].color = 272;
        else
            parts[part].color = 256;
        if (parts[number].work[1] && !(--parts[number].work[1])) {
            menu_choice = 0;
            new_part(1, place, 0, 0);
        }
        break;
    }
}

void part_title_cursor(s16 part)
{
    if (parts[part].flags > 0) {
        parts[part].flags |= -32640;
        parts[part].draw_flags |= -0x7C80;
        parts[part].position.x = -0x200000;
        parts[part].position.z = (data_060FFC68 >> 1) | 1;
        parts[part].model = 4;
        parts[part].color = 256;
    }
    parts[part].position.y = title_choice * 0x100000 + 0x2C0000;
}

void part_title_cursor_2(s16 part)
{
    if (parts[part].flags > 0) {
        parts[part].flags |= -32640;
        parts[part].draw_flags |= -0x7C80;
        parts[part].position.x = -0x480000;
        parts[part].position.z = (data_060FFC68 >> 1) | 1;
        parts[part].model = 4;
        parts[part].color = 256;
    }
    parts[part].position.y = title_choice * 0x100000 - 0x6A0000;
}

void part_pad_cursor(s16 number)
{
    s16 colors[3] = {16, 0, 48};

    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= -0x7C80;
        parts[number].position.x = 0;
        parts[number].position.y = -0x10000;
        parts[number].position.z = (data_060FFC68 >> 1) | 1;
        parts[number].model = (*((Menu *)(&menu_choice))).choice + 6;
        parts[number].color = colors[(*((Menu *)(&menu_choice))).choice] + 256;
        parts[number].work[0] = (*((Menu *)(&menu_choice))).choice;
    }
    if (parts[number].work[0] != (*((Menu *)(&menu_choice))).choice) {
        parts[number].model = (*((Menu *)(&menu_choice))).choice + 6;
        parts[number].color = colors[(*((Menu *)(&menu_choice))).choice] + 256;
        parts[number].work[0] = (*((Menu *)(&menu_choice))).choice;
    }
}

void part_gallery_arrows(s16 number)
{
    s16 after;

    after = parts[number].after;
    if (parts[number].flags > 0) {
        parts[number].flags |= -32640;
        parts[number].draw_flags |= -0x7C80;
        parts[number].position.x = 0x780000;
        parts[number].position.y = 0x600000;
        parts[number].position.z = (data_060FFC68 >> 1) | 1;
        parts[number].model = 19;
        parts[number].color = 272;
        parts[after].flags |= 128;
        parts[after].draw_flags |= 768;
        parts[after].position.x = 0x100000;
        parts[after].position.y = (parts[after].position.z = 0);
        parts[after].model = 20;
        parts[after].color = 272;
    }
    if (parts[number].work[2] && !(--parts[number].work[2]))
        if (!parts[number].work[1])
            parts[number].color = 272;
        else
            parts[after].color = 272;
    if (menu_moving)
        if (menu_moving < 0) {
            parts[number].color = 256;
            parts[number].work[1] = 0;
            parts[number].work[2] = 8;
        } else {
            parts[after].color = 256;
            parts[number].work[1] = 1;
            parts[number].work[2] = 8;
        }
    if (!(&menu_choice)[0])
        parts[number].hidden = -1;
    else
        parts[number].hidden = 0;
    if ((&menu_choice)[0] == (&menu_choice)[1] - 1)
        parts[after].hidden = -1;
    else
        parts[after].hidden = 0;
}

void init_title(void)
{
    u8 values[12];

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(24);
    slDynamicFrame(1);
    slVRAMMode(2);
    slCharNbg0(16, 0);
    slPageNbg0(VDP2_VRAM, 0, 0xC000);
    slMapNbg0(0x25E18000, 0x25E18000, 0x25E18000, 0x25E18000);
    slPlaneNbg0(1);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E60000, 0, 0xC000);
    slMapNbg1(0x25E78000, 0x25E78000, 0x25E78000, 0x25E78000);
    slPlaneNbg1(1);
    slScrTransparent(0);
    slPriority(1, 1);
    slPriority(0, 2);
    slPriority(-7, 3);
    slSpriteType(2);
    slSpriteColMode(1);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    color_fade_task();
    send_palettes();
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    data_060FFD50 = (data_060FFD52 = (data_060FFD54 = (data_060FFD56 = 0)));
    new_part(0, values, 0, 0);
    menu_choice = 1;
    (&menu_choice)[2] = 0;
    (&menu_choice)[4] = 0;
    title_result.f0 = 0;
    title_time_left = 1800;
    slScrAutoDisp(67);
}

void title_step(void)
{
    if (!(menu_frames & 3))
        if (!menu_moving) {
            read_menu_pad();
            if (!(menu_pad_new & 2048)) {
                menu_moving = 1;
                title_time_left = -1;
                sound_play(1);
            }
        } else if (!menu_choice) {
            read_menu_pad();
            if (!(menu_pad_new & 0x1000)) {
                (&menu_choice)[2] = ((&menu_choice)[2] - 1) & 1;
                sound_play(0);
            }
            if (!(menu_pad_new & 0x2000)) {
                title_choice = (title_choice + 1) & 1;
                sound_play(0);
            }
            if (3584 != (menu_pad_new & 3584)) {
                if (!title_choice)
                    title_result.f0 = 2;
                else
                    title_result.f0 = -1;
                sound_play(1);
            }
            if (!(menu_pad_new & 256)) {
                title_result.f0 = -2;
                sound_play(22);
            }
        }
}

void end_title(void)
{
    s32 value;

    cd_music_fade_out(32);
    value = 0;
    do {
        value++;
        cd_music_task();
        menu_frame();
    } while (value <= 31);
    cd_music_stop();
    slSetScrTVMode(0);
    slSynch();
}

s32 title_loop(void)
{
    Vector value2 = {-256, -256, -256};
    Vector value3 = {0, 0, 0};
    Vector value4 = {-80, -80, -80};
    s32 value;

    do {
        init_title();
        cd_music_play(0);
        start_color_offset_fade(0, 67, 16, &value2, &value3);
        slSynch();
        slTVOn();
        slSynch();
        for (;;) {
            if (title_result.f0)
                break;
            title_step();
            if (title_time_left > 0 && !(--title_time_left))
                title_result.f0 = 1;
            cd_music_task();
            menu_frame();
        }
        start_color_offset_fade(0, 67, 16, &value3, &value2);
        if (title_result.f0 == -1) {
            value = 0;
            do {
                value++;
                cd_music_task();
                menu_frame();
            } while (value <= 17);
            cd_music_stop();
            options_menu();
            if (movie_asked)
                title_result.f0 = 1;
        }
    } while (title_result.f0 < 0);
    end_title();
}
