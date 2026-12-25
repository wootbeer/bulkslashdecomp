/* by itself: its declarations differ from the others' */
#include "menu.h"
extern s16 title_choice;
extern u8 navigator_voice_files[];
extern u16 menu_text_color;
extern s32 options_unused;
extern s16 movie_asked;
extern s16 sound_map_change[];
extern s32 stereo_choice;
extern u16 strength;
extern s16 voice_choice;
extern s16 voice_choice_count;
extern s16 voice_navigator;
extern s16 voice_navigators[];
extern s16 voice_number;
extern s32 backup_init();
extern s32 close_stage();
extern void draw_difficulty();
extern void draw_music_number();
extern void draw_options();
extern void draw_sound_number();
extern void draw_stereo();
extern void draw_voice_number();
extern s32 gallery();
extern void init_options();
extern s32 init_parts();
extern s32 load_overlay();
extern s32 menu_frame();
extern s32 music_fade_out();
extern s16 music_play();
extern s32 new_part();
extern s32 pad_menu();
extern s32 read_menu_pad();
extern void read_options();
extern s32 read_section_again();
extern s32 save_game();
extern s32 save_menu();
extern s32 sound_change_map_end();
extern s32 sound_change_map_start();
extern s32 sound_play();
extern s32 start_color_offset_fade();
extern s32 step_number();
extern s32 voice_close();
extern s32 voice_frames_played();
extern s32 voice_open();
extern s32 voice_play();
extern s32 voice_stop();
extern s32 voice_task_2();
extern void write_options();
extern s32 music_choice, sound_choice;
extern s16 title_result;
#define RAISE(pad, bit) (((pad) >> (bit)) & 1)
void options_menu(void)
{
    Vector dark = { -256, -256, -256 };
    Vector clear = { 0, 0, 0 };
    Vector dim = { -128, -128, -128 };
    u8 sideways[8] = { 1, 0, 0, 0, 1, 1, 0, 0 };
    u8 tracks[15][2] = {
        { 0, 0 }, { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 },
        { 7, 0 }, { 8, 0 }, { 9, 0 }, { 1, 1 }, { 1, 2 }, { 1, 3 }, { 8, 1 }
    };
    Vector part;
    u16 wait;
    s16 choice, move, fire, step, i;
    u16 pad;
    s32 result;

    choice = 0;
    do {
        result = 0;
        init_options();
        start_color_offset_fade(0, 1, 32, &dark, &dim);
        start_color_offset_fade(1, 66, 32, &dark, &clear);
        backup_init();
        title_result = 0;
        options_unused = 0;
        sound_choice = 0;
        music_choice = 0;
        read_options();
        menu_text_color = 0;
        voice_open(navigator_voice_files + voice_navigators[0] * 16);
        load_overlay("BGM.DAT", -1);
        step = 0;
        init_parts();
        draw_options();
        menu_frame();
        draw_difficulty(strength);
        draw_music_number(0);
        draw_sound_number(0);
        draw_voice_number(0);
        draw_stereo(stereo_choice);
        new_part(2, &part, 0, 0);
        wait = 4;
        do {
            if (!--wait) {
                pad = ~read_menu_pad();
                wait = 4;
            } else
                pad = 0;
            move = 0;
            if (pad >> 12 & 1)
                move = -1;
            if (pad >> 13 & 1)
                move++;
            choice = step_number(choice, move, 8);
            if (move)
                sound_play(0);
            fire = 0;
            move = 0;
            if (pad >> 14 & 1)
                move = -1;
            if (pad >> 15 & 1)
                move++;
            if (pad & 0x600)
                fire = 1;
            if (sideways[choice] && move)
                sound_play(0);
            if (!step) {
                switch (choice) {
                case 0:
                    strength = step_number((s16)strength, move, 2);
                    draw_difficulty(strength);
                    break;
                case 1:
                    stereo_choice = stereo_choice + move & 1;
                    draw_stereo(stereo_choice);
                    break;
                case 2:
                    if (fire)
                        result = 2;
                    break;
                case 3:
                    draw_music_number(music_choice = (s16)step_number((s16)music_choice, move, 14));
                    if (fire) {
                        if (music_choice) {
                            step = 1;
                            voice_stop();
                        } else
                            music_fade_out(16);
                    }
                    break;
                case 4:
                    draw_sound_number(sound_choice = (s16)step_number((s16)sound_choice, move, 31));
                    if (fire)
                        sound_play(sound_choice);
                    break;
                case 5:
                    { s16 last = voice_choice_count - 1;
voice_choice = step_number(voice_choice, move, last); }
                    draw_voice_number(voice_choice);
                    if (voice_navigator != (s16)(voice_choice / 76)) {
                        voice_navigator = voice_choice / 76;
                        voice_close();
                        voice_open(navigator_voice_files + voice_navigators[voice_navigator] * 16);
                    }
                    voice_number = voice_choice % 76;
                    if (fire && voice_frames_played() > 30)
                        voice_play(voice_number, 0);
                    break;
                case 6:
                    if (fire)
                        result = 1;
                    break;
                case 7:
                    if (fire)
                        result = 3;
                    break;
                case 8:
                    if (fire)
                        result = -1;
                    break;
                case 9:
                    if (fire)
                        result = -2;
                    break;
                }
            } else {
                switch (step) {
                case 1:
                    sound_change_map_start(tracks[music_choice][0], 16);
                    step++;
                    break;
                case 2:
                    if (sound_map_change[0] >= 0) {
                        read_section_again(tracks[music_choice][0]);
                        step = 0;
                        sound_change_map_end();
                        music_play(tracks[music_choice][1]);
                    }
                    break;
                }
            }
            title_choice = choice + 3;
            if (choice > 6)
                title_choice = choice + 4;
            if (pad >> 8 & 1) {
                result = -1;
                sound_play(22);
            }
            menu_frame();
            voice_task_2();
        } while (!result || step);
        write_options();
        save_game();
        voice_close();
        music_fade_out(12);
        switch (result) {
        case 1:
            sound_change_map_start(tracks[2][0], 16);
            while (sound_map_change[0] < 0)
                menu_frame();
            read_section_again(tracks[2][0]);
            sound_change_map_end();
            close_stage();
            gallery();
            break;
        default:
            close_stage();
            switch (result) {
            case 2:
                pad_menu();
                break;
            case 3:
                save_menu();
                break;
            }
        }
    } while (result >= 0);
    movie_asked = 0;
    if (result == -2)
        movie_asked = 1;
    start_color_offset_fade(0, 67, 16, &dim, &dark);
    for (i = 0; i <= 15; i++)
        menu_frame();
    title_result = -1;
}


