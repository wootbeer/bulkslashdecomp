/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s16 f0; } Of_talk_request;
extern Camera cameras[4];
extern Player player;
extern s16 talk_request;
extern u8 VDP2_VRAM[];
extern s16 bonus_step[];
extern u16 camera;
extern u16 camera_wanted;
extern s16 continue_step[];
extern s16 data_06021FC4;
extern s16 data_060235DC;
extern s16 data_060235E6;
extern u8 data_0605A440[];
extern u8 data_0605C980[];
extern s32 data_0605C9D4;
extern s16 data_0605C9D8;
extern s16 data_0605CAF0;
extern s32 data_0605EFA8;
extern u8 data_06069F30[];
extern u16 data_060B5200;
extern u16 data_060B5202;
extern s16 data_060FFD90;
extern s16 demo;
extern s16 frame_count;
extern s16 item_energy;
extern s16 message_wanted;
extern s16 navigator;
extern s16 next_program;
extern u16 pad_before;
extern u16 pad_new;
extern u16 pad_now[];
extern s16 paused;
extern s16 room;
extern s16 second_battle;
extern s16 stage;
extern s16 stage_end_asked;
extern s16 stage_end_wait;
extern s16 stage_ending;
extern s16 stage_result;
extern s16 talk_scene;
extern s16 targets_left;
extern s32 time_left;
extern u8 view_matrix[];
extern s16 slave_steps;
extern s32 bonus_task();
extern s32 camera_task();
extern s32 chain_task();
extern s32 clear_color_fades();
extern s32 color_fade_task();
extern s16 continue_task();
extern s16 demo_pad();
extern s32 draw_energy();
extern s32 draw_ground();
extern s32 draw_map();
extern s32 draw_map_targets();
extern s32 draw_objects();
extern void draw_pause_or_demo();
extern s32 draw_player();
extern void draw_player_shots();
extern s32 draw_score();
extern s32 draw_shots();
extern void draw_sparks();
extern s32 draw_speed();
extern s32 draw_time();
extern void draw_weather();
extern void fade_far_sprites();
extern s32 fill_text();
extern void follow_map();
extern void follow_map_task();
extern s16 get_horizon();
extern s32 hit_task();
extern s32 init_bonus();
extern void init_map();
extern s32 init_navigator_level();
extern s32 init_objects();
extern s32 init_panels();
extern void init_player();
extern void init_player_shots();
extern s32 init_radar();
extern s32 init_shots();
extern void init_sparks();
extern void init_stage_colors();
extern void init_stage_effects();
extern void init_weather();
extern void load_demo_pad();
extern s32 load_faces();
extern void load_player_picture();
extern s32 make_player_shot_matrices();
extern void map_task();
extern s32 message_task();
extern s16 mix_colors();
extern s32 music_continue();
extern s32 music_fade_out();
extern s32 music_fade_to();
extern s32 music_pause();
extern s32 music_play();
extern s32 navigator_task();
extern s32 new_object();
extern void object_task();
extern void place_ear();
extern s32 place_objects_around();
extern s32 place_objects_task();
extern s32 player_panel_task();
extern void player_shot_task();
extern void player_task();
extern s32 raise_navigator_level();
extern s32 random();
extern s32 read_pad();
extern s32 reset_chain();
extern s32 reset_continue();
extern s32 room_task();
extern s32 say_line();
extern s32 section_load_task();
extern s32 send_palettes();
extern s32 send_text_screen();
extern void shot_task();
extern s32 show_time_bar();
extern void sl16MapRA();
extern void sl1MapRB();
extern void slBack1ColSet();
extern void slCashPurge();
extern void slCharNbg0();
extern void slCharNbg1();
extern void slCharRbg0();
extern void slColRate();
extern void slColorCalc();
extern void slColorCalcOn();
extern void slFrameClipSize();
extern s32 slGetMatrix();
extern void slKtableRA();
extern void slLine1ColSet();
extern void slLineColDisp();
extern void slLoadMatrix();
extern s32 slLocate();
extern void slMakeKtable();
extern void slMapNbg0();
extern void slMapNbg1();
extern void slOverPatRA();
extern void slOverRA();
extern void slOverRB();
extern void slPageNbg0();
extern void slPageNbg1();
extern void slPageRbg0();
extern void slPerspective();
extern void slPlaneNbg0();
extern void slPlaneNbg1();
extern void slPlaneRA();
extern void slPlaneRB();
extern void slPriority();
extern void slRotY();
extern void slRotZ();
extern void slRparaInitSet();
extern void slRparaMode();
extern s32 slScrAutoDisp();
extern void slScrPosNbg0();
extern void slScrPosNbg1();
extern void slScrTransparent();
extern void slSlaveFunc();
extern void slSpecialCCalcModeNbg1();
extern void slSpriteCCalcCond();
extern void slSpriteCCalcNum();
extern void slSpriteColMode();
extern void slSpriteType();
extern void slSynch();
extern void slTVOff();
extern void slTVOn();
extern s32 slTranslate();
extern void slUnitMatrix();
extern void slWindowClipLevel();
extern void slZdspLevel();
extern void slave_done();
extern s32 soft_reset_asked();
extern s32 sound_play();
extern s32 sound_task();
extern void spark_task();
extern s32 start_color_fade();
extern s32 start_color_offset_fade();
extern s32 start_navigator();
extern s32 stop_lines();
extern s32 stop_navigator();
extern s32 talk_task();
extern s32 text_locate();
extern s32 voice_frames_left();
extern s32 voice_task();
extern void voice_task_2();
extern void weather_task();
void stage_loop(void)
{
    s32 asked = 0;
    s16 was_paused;
    u16 frames;
    volatile s16 *slaves = (volatile s16 *)((u32)&slave_steps | 0x20000000);
    s32 skip = 0;
    s16 pads[3];
    Vector place;
    Vector dark = {-255, -255, -255};
    Vector clear = {0, 0, 0};
    s8 map[16] = {-112, -112, -112, -112, -112, -128, -124, -112, -112, -120, -116, -112, -112, -112, -112, -112};
    u16 planes[7] = {3, 3, 3, 3, 0, 3, 0};
    s16 n;
    s32 y;
    u8 *p;

    slCashPurge();
    slSlaveFunc(slCashPurge, slCashPurge);
    slSynch();
    if (navigator >= 0)
        load_faces(navigator);
    for (p = data_0605A440; p < data_06069F30; p++)
        *p = 0;
    load_demo_pad();
    slTVOff();
    slSynch();
    slSynch();
    slBack1ColSet(0x25E3FFFE, 0);
    clear_color_fades();
    slScrAutoDisp(0x1F0000);
    data_060FFD90 = 0;
    slPerspective(0x2AAA);
    slZdspLevel(2);
    slFrameClipSize(512, 512);
    slWindowClipLevel(50);
    slSynch();
    slCharNbg0(0, 0);
    slPageNbg0(0x25E60000, 0, 0xC000);
    slPlaneNbg0(0);
    slMapNbg0(0x25E7C000, 0x25E7C000, 0x25E7C000, 0x25E7C000);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E68000, 1536, 0xC000);
    slPlaneNbg1(0);
    slMapNbg1(0x25E7E000, 0x25E7E000, 0x25E7E000, 0x25E7E000);
    slScrPosNbg0(0, 0);
    slScrPosNbg1(0, 0);
    slRparaInitSet(0x25E3FE00);
    slMakeKtable(0x25E20000);
    slCharRbg0(0, 1);
    slPageRbg0(VDP2_VRAM, 3584, 0x8000);
    slScrTransparent(16);
    slPlaneRA(planes[stage]);
    sl16MapRA(map);
    slOverRA(1);
    slOverPatRA(*(u16 *)0x25E40000);
    slKtableRA(0x25E20000, 97);
    if (stage != 3)
        slPlaneRB(3);
    else
        slPlaneRB(1);
    sl1MapRB(0x25E50000);
    slOverRB(0);
    slSpriteType(2);
    slSpriteColMode(1);
    slScrAutoDisp(0xC0053);
    if (stage != 5 && stage != 1) {
        slLine1ColSet(0x25E7FFFE, 1023);
        *(s16 *)0x25E7FFFE = 1023;
        slLineColDisp(32);
    } else
        slLineColDisp(0);
    slSpecialCCalcModeNbg1(3);
    slColRate(0, 11);
    slSpriteCCalcCond(2);
    slSpriteCCalcNum(1);
    slColorCalc(66);
    slColorCalcOn(66);
    slPriority(1, 7);
    slPriority(0, 7);
    slPriority(-7, 6);
    slPriority(-8, 7);
    if (stage != 3)
        slRparaMode(2);
    else
        slRparaMode(1);
    slSynch();
    slSynch();
    clear_color_fades();
    init_stage_colors();
    frame_count = 0;
    time_left = 18000;
    paused = data_0605CAF0 = talk_scene = 0;
    data_0605C9D4 = data_0605EFA8 = 0;
    slUnitMatrix(data_0605C980);
    init_objects();
    if (data_06021FC4 && !skip)
        new_object(0, &place, 0, -1);
    init_player_shots();
    init_sparks();
    init_player();
    init_weather();
    if (!skip)
        place_objects_around();
    init_map();
    init_shots();
    init_panels();
    init_radar();
    reset_chain();
    reset_continue(0);
    init_bonus(0);
    init_navigator_level();
    start_navigator();
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    start_color_fade(1, 2048, 0x1380, 128, 0, 0);
    start_color_offset_fade(0, 3, 64, &dark, &clear);
    start_color_offset_fade(1, 80, 16, &dark, &clear);
    slBack1ColSet(0x25E3FFFE, 0);
    color_fade_task();
    send_palettes();
    init_stage_effects();
    slSynch();
    slSynch();
    if (!data_060235DC)
        music_play(0);
    slTVOn();
    slSynch();
    stage_ending = 0;
    talk_request = 0;
    frames = 0;
    pad_now[0] = pad_new = pad_before = 0xFFFF;
    do {
        *slaves = 0;
        read_pad();
        if (demo) {
            if (demo_pad(frames++)) {
                stage_end_asked = 1;
                next_program = -1;
            }
            if (demo > 0) {
                if (frames > 1536)
                    stage_end_asked = 1;
            } else if (frames > 1568)
                stage_end_asked = 1;
        }
        pads[0] = pad_now[0];
        pads[1] = pad_new;
        pads[2] = pad_before;
        show_time_bar(0xFDE0);
        if (stage == 4 || stage == 6)
            room_task();
        random();
        if (!demo && !talk_scene) {
            if (stage_result) {
                data_0605CAF0 = 0;
                paused = 0;
            } else if (!(pad_new & 2048)) {
                if (!paused) {
                    if (!camera) {
                        data_0605CAF0 = 1;
                        paused = 1;
                        music_pause();
                        if (paused)
                            sound_play(2);
                    }
                } else {
                    data_0605CAF0 = 0;
                    paused = 0;
                    music_continue();
                }
            }
            if (paused) {
                if (data_06021FC4 && !(pad_new & 16)) {
                    paused = 0;
                    data_0605CAF0 = 1;
                }
            } else if (data_0605CAF0)
                paused = 1;
        }
        player.old_position.x = player.position.x;
        player.old_position.y = player.position.y;
        player.old_position.z = player.position.z;
        if (camera && !data_06021FC4)
            pad_now[0] = pad_new = pad_before = 0xFFFF;
        was_paused = paused;
        if (talk_scene)
            paused = 1;
        show_time_bar(0xE000);
        if (!paused || (data_06021FC4 && !(pad_now[0] & 32)))
            slSlaveFunc(player_task, player_task);
        slSlaveFunc(slave_done, slave_done);
        if (!paused) {
            slSlaveFunc(player_shot_task, player_shot_task);
            slSlaveFunc(spark_task, spark_task);
        }
        slSlaveFunc(weather_task, weather_task);
        if (!camera) {
            follow_map();
            follow_map_task();
        }
        slSlaveFunc(slave_done, slave_done);
        slSlaveFunc(slave_done, slave_done);
        object_task();
        shot_task();
        show_time_bar(0xFFFF);
        while (*slaves <= 0)
            ;
        show_time_bar(0xDEF7);
        slCashPurge();
        pad_now[0] = pads[0];
        pad_new = pads[1];
        pad_before = pads[2];
        player_panel_task();
        camera_task();
        n = camera;
        slUnitMatrix(0);
        slRotY(-0x4000);
        slTranslate(cameras[n].distance, cameras[n].height, 0);
        slRotZ(cameras[n].roll);
        slGetMatrix(data_0605A440);
        slRotY(cameras[n].yaw);
        slTranslate(-cameras[n].position.x, -cameras[n].position.y, -cameras[n].position.z);
        slGetMatrix(view_matrix);
        n = get_horizon(data_0605A440);
        draw_map(n);
        draw_objects();
        draw_shots();
        while (*slaves <= 1)
            ;
        show_time_bar(0xBDEF);
        make_player_shot_matrices();
        show_time_bar(0xA108);
        if (camera_wanted != 1) {
            draw_player_shots();
            draw_sparks();
        }
        draw_weather();
        show_time_bar(0xFDE0);
        slCashPurge();
        load_player_picture();
        draw_player();
        if (!skip && !paused)
            place_objects_task();
        if (targets_left != data_0605C9D8)
            data_0605C9D8 = targets_left;
        if (!stage_result)
            map_task();
        if (!talk_scene) {
            if (!stage_result)
                draw_map_targets();
            if (paused)
                draw_pause_or_demo(0);
        }
        if (demo)
            draw_pause_or_demo(1);
        slSlaveFunc(fade_far_sprites, fade_far_sprites);
        slSlaveFunc(slave_done, slave_done);
        draw_ground(data_0605A440, n);
        n = mix_colors(data_060B5200, data_060B5202, (u32)-player.position.y >> 19);
        start_color_fade(0, 0x13FF, 0x13FF, 1, n, 0);
        show_time_bar(0x83E0);
        voice_task(0);
        if (!paused) {
            if (!stage_result) {
                if (!camera && !stage_ending)
                    hit_task();
                if (!second_battle && !data_06021FC4 && !camera) {
                    n = 0;
                    if (stage == 4) {
                        if (room != 5)
                            n++;
                    } else if (targets_left)
                        n++;
                    if (n) {
                        if (time_left >= 0) {
                            if (--time_left < 0 && !stage_end_asked) {
                                message_wanted = 6;
                                stage_end_asked = -3;
                            }
                        }
                    }
                }
            }
            if (stage_result >= 0) {
                show_time_bar(0x83FF);
                draw_time();
                draw_score();
                draw_speed();
                draw_energy();
            }
        }
        paused = was_paused;
        if (bonus_step[0] > 0)
            bonus_task();
        if (!paused) {
            if (talk_request && !stage_ending)
                talk_task();
            else
                navigator_task();
            chain_task();
            message_task();
            if (camera != 1) {
                y = (camera & 3) == 2 ? 0x1000000 : 0;
                slScrPosNbg0(0, y);
                slScrPosNbg1(0, y);
            }
        }
        color_fade_task();
        send_palettes();
        send_text_screen();
        show_time_bar(0x801F);
        while (*slaves <= 3)
            ;
        show_time_bar(0x8000);
        show_time_bar(0xFFFF);
        slLoadMatrix(view_matrix);
        place_ear();
        sound_task();
        show_time_bar(0x8000);
        voice_task(0);
        slSynch();
        voice_task(1);
        section_load_task();
        frame_count++;
        if (stage_result) {
            stage_end_wait--;
            if (stage_result > 0) {
                if (!stage_end_wait)
                    break;
                if (stage_end_wait == 48) {
                    Vector *to = &dark, *from = &clear;
                    start_color_offset_fade(0, 3, 6, from, to);
                    start_color_offset_fade(1, 80, 8, from, to);
                }
            } else {
                if (!continue_step[0]) {
                    stage_end_wait = 256;
                    asked = continue_task(pad_new);
                    if (asked)
                        stage_end_wait = 32;
                }
                if (!stage_end_wait) {
                    if (stage_result == -2)
                        n = 0;
                    break;
                }
                y = stage_end_wait;
                if (y == 32) {
                    start_color_offset_fade(0, 80, 8, &clear, &dark);
                    music_fade_out(y);
                }
                item_energy = -0x2000;
            }
        } else {
            n = 0;
            if (demo) {
                if (data_060235E6 | stage_end_asked)
                    n = 1;
            } else if (data_060235E6 | stage_end_asked && !talk_scene)
                n = 1;
            if (n) {
                if (stage_end_asked) {
                    stage_result = stage_end_asked;
                    stage_end_asked = 0;
                } else {
                    stage_result = data_060235E6;
                    data_060235E6 = 0;
                }
                stage_end_wait = stage_result > 0 ? 80 : 256;
                if (second_battle && stage_result > 0) {
                    stage_end_wait = 192;
                    if (stage != 6) {
                        music_fade_to(1, 32);
                        if (navigator != 4)
                            say_line(6, 20);
                        else
                            say_line(6, 12);
                    }
                }
                if (stage_result < 0) {
                    if (stage_result <= -2)
                        stop_lines();
                    if (stage_result == -3)
                        n = 64;
                    else
                        n = 1;
                    reset_continue(n);
                }
                if (demo) {
                    start_color_offset_fade(0, 83, 16, &clear, &dark);
                    music_fade_out(16);
                    stage_end_wait = 16;
                }
                stage_ending = 1;
                if (stage_result > 0 && !demo)
                    init_bonus(raise_navigator_level() + 1);
            }
        }
    } while (!soft_reset_asked());
    if (!soft_reset_asked()) {
        slScrAutoDisp(0x100003);
        if (asked) {
            if (asked <= 0)
                say_line(7, 5);
            for (n = 0; n <= 127; n++) {
                if (n == 112)
                    start_color_offset_fade(1, 3, 17, &clear, &dark);
                slLoadMatrix(view_matrix);
                place_ear();
                sound_task();
                navigator_task();
                chain_task();
                message_task();
                color_fade_task();
                send_palettes();
                voice_task_2();
                slSynch();
                voice_task_2();
                if (n <= 103) {
                    if (n > 31 && voice_frames_left() <= 0)
                        n = 104;
                    if (asked > 0) {
                        read_pad();
                        if (!(pad_new & 2048))
                            n = 104;
                    }
                }
            }
        }
        if (stage_result < 0 && asked > 0)
            stage_result = 0;
    }
    slTVOff();
    slSynch();
    stop_navigator();
    slScrAutoDisp(0x130000);
    fill_text(slLocate(0, 0), 32, 64, 0);
    fill_text(text_locate(0, 0), 32, 64, 0);
    slSynch();
    if (demo < 0) {
        do {
            slSynch();
            read_pad();
        } while (pad_new & 2048);
    }
}
