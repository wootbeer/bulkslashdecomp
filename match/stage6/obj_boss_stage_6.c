/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct {
    s16 parent, model;
    s16 x, y, z;
    s16 turn_order;
    s16 middle_x, middle_y, middle_z;
    s16 shape, radius, height;
} BossPart;
extern Object objects[];
extern Target targets[16];
extern Camera cameras[4];
extern Player player;
extern s8 object_destroyed[];
extern u16 camera;
extern u16 strength;
extern s16 debug_on;
extern s16 stage_over;
extern s16 second_battle;
extern s16 section_loading;
extern s16 sound_map_change[];
extern s16 no_disc;
extern void memcpy();
extern void boss6_set_pose();
extern void boss6_animate();
extern void slTranslate();
extern void slLoadTranslate();
extern void slRotY();
extern void slGetTranslate();
extern void slInversMatrix();
extern s32 new_object();
extern s32 new_shot();
extern s32 new_shots_fan();
extern s32 slRandom();
extern s32 slSin();
extern s32 slCos();
extern s32 slDivFX();
extern s32 turn_angle();
extern s32 turn_angle_smooth();
extern s32 turn_angle_limited();
extern s32 section_load_later();
extern s32 sound_change_map_start();
extern s32 sound_change_map_end();
extern s32 music_play_after();
extern s32 stop_stage_fades();
extern s32 start_color_fade();
extern s32 angles_between();
extern s32 get_angles_to_player();
extern s32 angles_to_vector();
extern s32 rotate_matrix();
extern s32 slCalcPoint();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slow_down();
extern s32 slow_down_x();
extern s32 slow_down_z();
extern s32 boss6_player_range();
extern s32 collide_with_map();
extern s32 clear_gauge();
extern s32 scatter_object();
extern s32 free_object_parts();
extern s32 start_color_offset_fade();
extern s32 slMulFX();
extern s32 draw_gauge();
extern s32 say_line();
extern s32 free_objects_from_kind();
extern s32 clear_shots();
extern u32 slSquart();
extern s32 boss6_hit_often();
void obj_boss_stage_6(s8 object)
{
    BossPart parts[22] = {
        { 0, 0, 0, 0, 0, 13, 0, 0, 0, 0, 0, 0 },
        { 0, 96, 0, 0, 0, 15, 0, 0, 0, 0, 12, 0 },
        { 0, 97, 0, 10, 0, 15, 0, -6, 0, 0, 4, 0 },
        { 2, 98, -1, 13, 0, 15, 0, -8, 0, 0, 12, 0 },
        { 1, 99, -19, 3, 0, 15, 0, 0, 0, 0, 12, 0 },
        { 1, 100, -4, -11, 0, 15, 0, 8, 0, 0, 8, 0 },
        { 1, 101, -8, -4, 21, 15, 0, 0, -12, 0, 10, 0 },
        { 6, 102, 0, 11, -2, 15, 0, -8, 0, 0, 8, 0 },
        { 7, 103, 0, 15, 0, 15, 0, -8, 0, 0, 6, 0 },
        { 8, 104, 0, 12, 0, 15, 0, -4, 0, 0, 4, 0 },
        { 1, 105, -8, -4, -21, 15, 0, 0, 12, 0, 10, 0 },
        { 10, 106, 0, 11, 2, 15, 0, -8, 0, 0, 8, 0 },
        { 11, 107, 0, 15, 0, 15, 0, -8, 0, 0, 6, 0 },
        { 12, 108, 0, 12, 0, 15, 0, -4, 0, 0, 4, 0 },
        { 3, 109, -1, 9, 9, 15, 0, -8, 0, 1, 6, 10 },
        { 14, 110, 0, 33, 0, 15, -8, -18, 0, 1, 4, 18 },
        { 15, 111, 11, 25, 0, 15, 0, -4, 0, 0, 8, 0 },
        { 3, 112, -1, 9, -9, 15, 0, -8, 0, 1, 6, 10 },
        { 17, 113, 0, 33, 0, 15, -8, -18, 0, 1, 4, 18 },
        { 18, 114, 11, 25, 0, 15, 0, -4, 0, 0, 8, 0 },
        { 0, 115, -1, 48, -19, 15, 0, 0, 0, 0, 0, 0 },
        { 9, 120, 1, 23, -2, 15, 0, 0, 0, 0, 48, 0 }
    };
    s32 colors[3][3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    Vector place;
    Vector unused;
    ANGLE angles[2];
    Vector way;
    Gauge gauge;
    s16 i, flash, last, part;
    s32 hit, range, often;
    u32 length, slowed;

    if (objects[object].flags > 0) {
        if (!no_disc) {
            if (!objects[object].work[0]) {
                second_battle = 1;
                if (section_load_later(7))
                    return;
                objects[object].work[0] = 1;
                return;
            }
            if (section_loading)
                return;
            if (sound_map_change[0] < 0)
                return;
            switch (objects[object].work[0]) {
            case 1:
                sound_change_map_start(8, 0);
                objects[object].work[0]++;
                return;
            case 2:
                if (section_load_later(8))
                    return;
                objects[object].work[0]++;
                return;
            case 3:
                sound_change_map_end();
                music_play_after(0);
                break;
            }
        }
        stop_stage_fades();
        start_color_fade(1, 3328, 0x1400, 256, 0, 0);
        objects[object].flags |= -0x7EA0;
        i = 0;
        part = object;
        while (part >= 0) {
            objects[part].flags |= 112;
            if (parts[i].shape >= 0) {
                objects[part].hit_by |= -0x7F80;
                objects[part].shape = parts[i].shape;
                objects[part].radius = parts[i].radius;
                objects[part].height = parts[i].height;
                objects[part].life = -1;
            } else {
                objects[part].shape = 0;
                objects[part].radius = parts[i].radius;
                objects[part].height = parts[i].height;
                objects[part].life = 0;
            }
            objects[part].middle.x = objects[part].middle.y = objects[part].middle.z = 0;
            if (i) {
                objects[part].position.x = parts[i].x << 16;
                objects[part].position.y = parts[i].y << 16;
                objects[part].position.z = parts[i].z << 16;
            }
            objects[part].model = parts[i].model;
            if (!objects[part].model)
                objects[part].hidden = -1;
            objects[part].turn_order = parts[i].turn_order;
            objects[part].parent = parts[i].parent;
            objects[part].damage = 256;
            if (objects[part].index == 4) {
                flash = new_object(73, &objects[object].position, 1, 1);
                if (flash >= 0) {
                    objects[flash].position.x = 0;
                    objects[flash].position.y = 0x100000;
                    objects[flash].position.z = 0;
                    objects[flash].parent = part;
                    objects[flash].angle.y = objects[flash].work[30] = 0;
                    objects[flash].angle.z = objects[flash].work[31] = -0x4000;
                }
                objects[object].work[14] = flash;
            }
            i++;
            last = part;
            part = objects[part].after;
        }
        objects[last].damage_type = 6;
        objects[last].damage = 1024;
        objects[object].life = 2560;
        objects[object].points = 10000;
        objects[object].work[0] = 0;
        objects[object].work[1] = 64;
        objects[object].work[6] = 0;
        objects[object].work[12] = -1;
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
        objects[object].work[18] = 0;
        objects[object].work[19] = -1;
        objects[object].work[20] = 0;
        objects[object].work[22] = 0;
        objects[object].work[23] = 0;
        objects[object].work[24] = 0;
        objects[object].work[25] = 0;
        objects[object].work[26] = 1;
        objects[object].work[31] = last;
        boss6_animate(object);
        objects[object].work[18] = 32;
        boss6_animate(object);
        objects[last].hit_by &= 0x7F7F;
        objects[last].damage = 512;
        place.x = 0x2000;
        place.y = objects[object].position.y;
        place.z = 0x2000;
        angles_between(&player.position, &place, angles);
        slPushUnitMatrix();
        slTranslate(player.position.x, -0x2000000, player.position.z);
        slRotY(angles[0]);
        slTranslate(0x20000000, 0, 0);
        slGetTranslate(&objects[object].position);
        slPopMatrix();
        objects[object].angle.y = -(angles[0] + 0x8000);
        camera = 2;
        cameras[2].yaw = objects[object].angle.y - 0x2000;
        cameras[2].roll = -0x2000;
        cameras[2].distance = 0x2000000;
        cameras[2].height = 0;
        angles_to_vector(objects[object].angle.y, 0, 0x200000, &objects[object].speed);
        start_color_fade(4, 3358, 5150, 1, 0, 8);
        start_color_fade(0, 0x140E, 0x140E, 1, 0, 0);
        for (part = 0; part < 16; part++)
            targets[part].on = 0;
        object_destroyed[255] = 0;
        targets[0].on = -1;
        targets[0].number = 0;
        object_destroyed[0] = 0;
    }
    switch (objects[object].step) {
    case 0:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                cameras[2].yaw = objects[object].angle.y;
                cameras[2].roll = 0x2000;
                cameras[2].distance = 0xA00000;
            } else if (cameras[2].distance > 0x800000)
                cameras[2].distance -= 0x80000;
            break;
        case 1:
            slow_down(object, 0x8000);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 48;
                objects[object].work[20] = 0x2000;
                angles_to_vector(objects[object].angle.y, 0, 0x40000, &objects[object].speed);
            } else if (objects[object].work[1] == 48)
                objects[object].work[24] = 1;
            cameras[2].yaw += 512;
            cameras[2].roll -= 128;
            break;
        case 2:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[20] = 0;
                objects[object].work[24] = 1;
                cameras[2].yaw = objects[object].angle.y - 0x8000;
                cameras[2].roll = -0x2000;
                cameras[2].distance = 0x800000;
            }
            if (objects[object].work[1] > 36) {
                cameras[2].yaw += 512;
                cameras[2].roll -= 128;
                if (cameras[2].distance > 0x800000)
                    cameras[2].distance -= 0x40000;
            } else if (cameras[2].roll < 0x1000)
                cameras[2].roll += 256;
            if (objects[object].work[1] == 36)
                objects[object].work[31] = start_color_fade(3, 3342, 0x140E, 1, 0, 16);
            break;
        case 3:
            if (!--objects[object].work[1]) {
                angles_to_vector(objects[object].angle.y, 0, 0x400000, &objects[object].speed);
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                cameras[2].yaw = objects[object].angle.y + 0x2000;
                cameras[2].roll = -2048;
            }
            cameras[2].yaw -= 128;
            break;
        case 4:
            if (!--objects[object].work[1]) {
                objects[object].work[0] = 0;
                objects[object].step++;
                objects[object].angle.x = 0;
                camera = 0;
            } else if (objects[object].work[1] > 48) {
                cameras[2].yaw -= 512;
                cameras[2].distance -= 0x40000;
            } else {
                objects[object].angle.x += 0x1000;
                cameras[2].distance += 0x400000;
            }
            break;
        }
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        objects[object].position.x += objects[object].speed.x;
        objects[object].position.y += objects[object].speed.y;
        objects[object].position.z += objects[object].speed.z;
        break;
    case 1:
        range = boss6_player_range(object);
        often = boss6_hit_often(object);
        switch (objects[object].work[26]) {
        case 0:
            if (!objects[object].work[25] && !objects[object].work[27]) {
                switch (range) {
                case 0:
                    if (range != objects[object].work[12]) {
                        objects[object].work[1] = 0;
                        objects[object].work[5] = 0;
                        objects[object].work[8] = objects[object].work[9] = 0;
                    }
                    if (objects[object].work[1]) {
                        if (!--objects[object].work[1]) {
                            angles_to_vector(objects[object].angle.y, 0, 0xC0000, &way);
                            objects[object].speed.x = way.x;
                            objects[object].speed.z = way.z;
                            get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                        } else {
                            slow_down_x(object, 0x8000);
                            slow_down_z(object, 0x8000);
                        }
                    } else
                        objects[object].work[1] = (slRandom() & 7) + 8;
                    angles[0] = turn_angle_smooth(objects[object].angle.y, objects[object].work[2]);
                    if (angles[0] != objects[object].angle.y) {
                        if ((u16)(angles[0] - objects[object].angle.y) > 0x8000) {
                            if (objects[object].work[17] != 4) {
                                objects[object].work[16] = -0x7FFF;
                                objects[object].work[17] = 4;
                                objects[object].work[19] = 4;
                                objects[object].work[15] |= 2;
                            }
                        } else {
                            if (objects[object].work[17] != 2) {
                                objects[object].work[16] = -0x7FFF;
                                objects[object].work[17] = 2;
                                objects[object].work[19] = 4;
                                objects[object].work[15] |= 1;
                            }
                        }
                        objects[object].angle.y = angles[0];
                    } else {
                        if (objects[object].work[17] != 1) {
                            objects[object].work[16] = -0x8000;
                            objects[object].work[17] = 1;
                            objects[object].work[19] = 1;
                        }
                    }
                    break;
                case 1:
                    if (range != objects[object].work[12]) {
                        objects[object].work[1] = 1;
                        objects[object].work[4] = 0;
                        objects[object].work[5] = 0;
                        objects[object].work[8] = objects[object].work[9] = 0;
                    }
                    get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                    if ((u16)(objects[object].work[2] - objects[object].angle.y) > 0x1000)
                        objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[2]);
                    if (objects[object].work[1]) {
                        if (!--objects[object].work[1]) {
                            slPushUnitMatrix();
                            rotate_matrix(objects[object].turn_order, &objects[object].angle);
                            slInversMatrix();
                            slCalcPoint(player.position.x - objects[object].position.x, player.position.y - objects[object].position.y, player.position.z - objects[object].position.z, &place);
                            slPopMatrix();
                            if (place.x > 0) {
                                if (abs(place.z) < 0x400000) {
                                    angles_to_vector(objects[object].angle.y, 0, 0xC0000, &way);
                                    objects[object].speed.x = way.x;
                                    objects[object].speed.z = way.z;
                                    if (objects[object].work[17] != 1) {
                                        objects[object].work[16] = -0x8000;
                                        objects[object].work[17] = 1;
                                        objects[object].work[19] = 1;
                                    }
                                    hit = 0;
                                } else if (place.z > 0) {
                                    angles_to_vector(objects[object].angle.y + 0x4000, 0, 0xC0000, &way);
                                    objects[object].speed.x = way.x;
                                    objects[object].speed.z = way.z;
                                    if (objects[object].work[17] != 4) {
                                        objects[object].work[16] = -0x7FFF;
                                        objects[object].work[17] = 4;
                                        objects[object].work[19] = 4;
                                        objects[object].work[15] |= 2;
                                    }
                                    hit = 2;
                                } else {
                                    angles_to_vector(objects[object].angle.y - 0x4000, 0, 0xC0000, &way);
                                    objects[object].speed.x = way.x;
                                    objects[object].speed.z = way.z;
                                    if (objects[object].work[17] != 2) {
                                        objects[object].work[16] = -0x7FFF;
                                        objects[object].work[17] = 2;
                                        objects[object].work[19] = 4;
                                        objects[object].work[15] |= 1;
                                    }
                                    hit = 3;
                                }
                            }
                            objects[object].work[4] = hit;
                        }
                    } else
                        objects[object].work[1] = (slRandom() & 7) + 8;
                    break;
                case 2:
                    objects[object].work[24] = 1;
                    objects[object].speed.x = objects[object].speed.z = 0;
                    break;
                }
                if (!objects[object].work[24] && (objects[object].work[7] || often)) {
                    objects[object].step = 7;
                    objects[object].work[0] = 0;
                }
                if (range < 2 && !objects[object].work[24] && objects[object].step == 1) {
                    if (objects[object].work[9]) {
                        if (!--objects[object].work[9])
                            objects[object].work[8] = 4;
                    } else
                        objects[object].work[9] = (slRandom() & 31) + 32;
                    if (objects[object].work[8] && !(objects[object].age & 3)) {
                        new_shot(31, &objects[object].position, 20, objects[object].angle.y, 0);
                        objects[object].work[8]--;
                    }
                    if (objects[object].work[5]) {
                        if (!--objects[object].work[5]) {
                            if (player.form) {
                                objects[object].work[24] = 1;
                                objects[object].speed.x = objects[object].speed.z = 0;
                            } else {
                                hit = slRandom() & 7;
                                if (hit < 2)
                                    objects[object].step = 2;
                                else if (hit < 6)
                                    objects[object].step = 3;
                                else if (hit < 7)
                                    objects[object].step = 4;
                                else
                                    objects[object].step = 5;
                                objects[object].work[0] = 0;
                            }
                        }
                    } else
                        objects[object].work[5] = (slRandom() & 31) + 32;
                }
            }
            break;
        case 1:
            if (!objects[object].work[25]) {
                switch (range) {
                case 0:
                case 1:
                    if (range != objects[object].work[12]) {
                        objects[object].work[1] = 0;
                        objects[object].work[4] = (slRandom() & 15) + 16;
                        objects[object].work[5] = 0;
                        objects[object].work[8] = objects[object].work[9] = 0;
                    }
                    if (objects[object].work[1])
                        objects[object].work[1]--;
                    else {
                        get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                        objects[object].work[1] = (slRandom() & 3) + 4;
                    }
                    objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
                    if (!objects[object].work[7])
                        objects[object].angle.z = turn_angle(objects[object].angle.z, objects[object].work[3], 512);
                    else
                        objects[object].angle.z = turn_angle(objects[object].angle.z, 0x2000, 512);
                    if (objects[object].work[6] != 20) {
                        if (objects[object].work[6] < 20)
                            objects[object].work[6] += 2;
                        else
                            objects[object].work[6] -= 2;
                    }
                    if (!player.form && !objects[object].work[4])
                        objects[object].work[24] = 1;
                    else {
                        if (objects[object].work[4])
                            objects[object].work[4]--;
                        if (often && slRandom() < 0x8000)
                            objects[object].work[24] = 1;
                        else if (objects[object].work[5]) {
                            if (!--objects[object].work[5]) {
                                get_angles_to_player(&objects[object].position, angles);
                                if (abs(objects[object].angle.y - angles[0]) < 0x5000)
                                    objects[object].step = 6;
                                else
                                    objects[object].step = 8;
                                objects[object].work[0] = 0;
                            }
                        } else
                            objects[object].work[5] = (slRandom() & 31) + 32;
                    }
                    break;
                case 2:
                    if (range != objects[object].work[12]) {
                    }
                    get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                    objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[2]);
                    if (objects[object].position.y > -0x2000000)
                        objects[object].angle.z = turn_angle_smooth(objects[object].angle.z, 0x2000);
                    else
                        objects[object].angle.z = turn_angle_smooth(objects[object].angle.z, 0);
                    if (objects[object].work[6] < 32)
                        objects[object].work[6] += 2;
                    break;
                }
                if (range < 2 && !objects[object].work[24] && objects[object].step == 1) {
                    if (objects[object].work[9]) {
                        if (!--objects[object].work[9]) {
                            get_angles_to_player(&objects[object].position, angles);
                            if (abs(objects[object].angle.y - angles[0]) < 2048 && abs(objects[object].angle.z - angles[1]) < 2048)
                                objects[object].work[8] = 4;
                        }
                    } else
                        objects[object].work[9] = (slRandom() & 7) + 8;
                    if (objects[object].work[8] && !(objects[object].age & 1)) {
                        slPushUnitMatrix();
                        slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                        rotate_matrix(objects[object].turn_order, &objects[object].angle);
                        slCalcPoint(0x80000, -0x40000, 0x100000, &place);
                        new_shot(0, &place, 0x8028, objects[object].angle.y, objects[object].angle.z);
                        slCalcPoint(0x80000, -0x40000, -0x100000, &place);
                        new_shot(0, &place, 0x8028, objects[object].angle.y, objects[object].angle.z);
                        slPopMatrix();
                        objects[object].work[8]--;
                    }
                }
            }
            break;
        }
        objects[object].work[12] = range;
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 24;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 7;
            objects[object].work[19] = 2;
            new_object(78, &objects[object].position, objects[object].work[31], 1);
            break;
        case 1:
            if (objects[object].work[1] > 12) {
                get_angles_to_player(&objects[object].position, &objects[object].work[2]);
                objects[object].angle.y = turn_angle_smooth(objects[object].angle.y, objects[object].work[2]);
                angles_to_vector(objects[object].angle.y, 0, 0x100000, &objects[object].speed);
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 1;
                objects[object].work[19] = 1;
            }
            break;
        default:
            if (objects[object].work[18] > 8) {
                objects[object].step = 1;
                objects[object].work[12] = -1;
                objects[object].work[16] = 0;
            }
            break;
        }
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 4;
            objects[object].work[16] = -0x7FFF;
            if (objects[object].work[17] == 2 || objects[object].work[17] == 4)
                objects[object].work[17]++;
            else
                objects[object].work[17] = 6;
            objects[object].work[19] = 8;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].work[4] = 3;
            }
            break;
        case 2:
            get_angles_to_player(&objects[object].position, &objects[object].work[2]);
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 1024);
            if (objects[object].work[4] && !(objects[object].age & 3)) {
                slPushUnitMatrix();
                slTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x500000, 0, -0x180000, &place);
                part = objects[object].work[3];
                if (part > 0x1000)
                    part = 0x1000;
                if (part < -0x1000)
                    part = -0x1000;
                if (strength < 0xA000)
                    i = 3;
                else
                    i = 5;
                new_shots_fan(30, &place, 28, objects[object].angle.y, part, i);
                objects[object].work[4]--;
                slPopMatrix();
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 1;
                objects[object].work[19] = 1;
            }
            break;
        default:
            if (objects[object].work[18] > 8) {
                objects[object].step = 1;
                objects[object].work[12] = -1;
                objects[object].work[16] = 0;
            }
            break;
        }
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[24] = 1;
            objects[object].speed.x = objects[object].speed.z = 0;
            break;
        case 1:
            if (!objects[object].work[25])
                objects[object].work[0]++;
            break;
        case 2:
            if (objects[object].work[6] != 20) {
                if (objects[object].work[6] < 20)
                    objects[object].work[6] += 2;
                else
                    objects[object].work[6] -= 2;
            }
            objects[object].angle.z = turn_angle(objects[object].angle.z, 0x3000, 512);
            if (objects[object].position.y < -0x2000000) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                objects[object].work[24] = 1;
            }
            break;
        case 3:
            slow_down(object, 0x8000);
            if (!objects[object].work[25])
                objects[object].angle.z = turn_angle(objects[object].angle.z, -0x4000, 1024);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 48;
                objects[object].work[2] = 8;
            }
            break;
        case 4:
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 2048);
            angles_to_vector(objects[object].angle.y, 0, 0x100000, &objects[object].speed);
            if (objects[object].work[2] && !(objects[object].age & 3)) {
                for (i = 0; i < 4; i++) {
                    part = new_object(72, &objects[object].position, 24, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y + (slSin((s16)(i * 0x4000 + ((objects[object].work[2] & 1) << 13))) >> 4);
                        objects[part].angle.z = objects[object].angle.z + (slCos((s16)(i * 0x4000 + ((objects[object].work[2] & 1) << 13))) >> 4);
                    }
                }
                objects[object].work[2]--;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 1;
                objects[object].work[19] = 1;
            }
            break;
        default:
            objects[object].angle.z = turn_angle(objects[object].angle.z, 0, 2048);
            if (objects[object].work[18] > 8) {
                objects[object].step = 1;
                objects[object].work[12] = -1;
                objects[object].work[16] = 0;
            }
            break;
        }
        break;
    case 5:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 8;
            objects[object].work[19] = 4;
            break;
        case 1:
            if (objects[object].work[18] > 31) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].speed.y = -0x200000;
            }
            break;
        case 2:
            get_angles_to_player(&objects[object].position, angles);
            objects[object].angle.y = turn_angle(objects[object].angle.y, angles[0], 1024);
            objects[object].angle.z = turn_angle(objects[object].angle.z, -0x2000, 1024);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 16;
                objects[object].work[2] = 4;
            }
            break;
        default:
            objects[object].angle.z = turn_angle(objects[object].angle.z, 0, 1024);
            if (objects[object].work[2] && !(objects[object].age & 1)) {
                for (i = 0; i < 4; i++) {
                    part = new_object(72, &objects[object].position, 24, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y + (slSin((s16)(i * 0x4000 + ((objects[object].work[2] & 1) << 13))) >> 4);
                        objects[part].angle.z = objects[object].angle.z + (slCos((s16)(i * 0x4000 + ((objects[object].work[2] & 1) << 13))) >> 4);
                    }
                }
                objects[object].work[2]--;
            }
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[12] = -1;
            }
            break;
        }
        break;
    case 6:
        if (!objects[object].work[26]) {
            objects[object].step = 1;
            objects[object].work[12] = -1;
        } else {
            switch (objects[object].work[0]) {
            case 0:
                objects[object].work[0]++;
                objects[object].work[1] = 8;
                break;
            case 1:
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[5] = 6;
                }
                break;
            case 2:
                if (objects[object].work[5] && !(objects[object].age & 1)) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slCalcPoint(0x400000, 0, 0, &place);
                    slPopMatrix();
                    new_shot(31, &place, 2080, objects[object].angle.y + (slCos((s16)(objects[object].work[5] * 0x2AAA)) >> 4), objects[object].angle.z + (slSin((s16)(objects[object].work[5] * 0x2AAA)) >> 4));
                    if (!--objects[object].work[5]) {
                        objects[object].work[0]++;
                        objects[object].work[1] = 8;
                    }
                }
                break;
            default:
                if (!--objects[object].work[1]) {
                    objects[object].step = 1;
                    objects[object].work[12] = -1;
                }
                break;
            }
        }
        break;
    case 7:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[16] = -0x7FFF;
            objects[object].work[17] = 8;
            objects[object].work[19] = 4;
            break;
        case 1:
            slow_down_x(object, 0x8000);
            slow_down_z(object, 0x8000);
            if (objects[object].work[18] > 31) {
                angles_to_vector(objects[object].angle.y, 0, 0x180000, &objects[object].speed);
                objects[object].speed.y = -0x180000;
                objects[object].work[15] = 3;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 1;
                objects[object].work[19] = 16;
                objects[object].work[0]++;
            }
            break;
        case 2:
            if (objects[object].speed.y >= 0) {
                if (objects[object].work[7]) {
                    angles_to_vector(objects[object].angle.y, 0, 0x180000, &objects[object].speed);
                    objects[object].speed.y = -0x180000;
                    objects[object].work[15] = 3;
                    objects[object].work[23] = 1;
                }
                objects[object].step = 1;
            }
            break;
        }
        break;
    case 8:
        if (!objects[object].work[26]) {
            objects[object].step = 1;
            objects[object].work[12] = -1;
        } else {
            switch (objects[object].work[0]) {
            case 0:
                objects[object].work[0]++;
                objects[object].work[1] = 8;
                break;
            case 1:
                if (objects[object].work[6] > 8)
                    objects[object].work[6] -= 2;
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    if (strength < 0x8000)
                        objects[object].work[5] = 4;
                    else
                        objects[object].work[5] = 8;
                }
                break;
            case 2:
                if (objects[object].work[5] && !(objects[object].age & 1)) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slCalcPoint(-0x400000, 0, 0, &place);
                    slPopMatrix();
                    if (strength < 0x8000)
                        new_shot(1, &place, 1024, objects[object].angle.y + 0x8000 + (slCos((s16)(objects[object].work[5] * 0x4000)) >> 3), objects[object].angle.z + (slSin((s16)(objects[object].work[5] * 0x4000)) >> 3));
                    else
                        new_shot(1, &place, 1024, objects[object].angle.y + 0x8000 + (slCos((s16)(objects[object].work[5] * 0x2000)) >> 3), objects[object].angle.z + (slSin((s16)(objects[object].work[5] * 0x2000)) >> 3));
                    if (!--objects[object].work[5]) {
                        objects[object].work[0]++;
                        objects[object].work[1] = 8;
                    }
                }
                break;
            default:
                if (!--objects[object].work[1]) {
                    objects[object].step = 1;
                    objects[object].work[12] = -1;
                }
                break;
            }
        }
        break;
    default:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 64;
            }
            break;
        case 1:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                start_color_offset_fade(0, 16, 8, colors[1], colors[2]);
                start_color_offset_fade(1, 64, 8, colors[1], colors[0]);
                objects[object].work[0]++;
                objects[object].work[1] = 48;
                part = objects[object].after;
                objects[object].flags &= ~4;
                objects[object].parts = 1;
                objects[object].after = -1;
                scatter_object(part);
            }
            break;
        case 2:
            objects[object].work[1]--;
            if (!objects[object].work[1]) {
                gauge.column = 10;
                gauge.row = 2;
                gauge.length = 19;
                clear_gauge(gauge);
                free_object_parts(object);
                start_color_offset_fade(0, 16, 8, colors[2], colors[1]);
                start_color_offset_fade(1, 64, 8, colors[0], colors[1]);
                if (!debug_on)
                    stage_over = 1;
                camera = 0;
                return;
            }
            break;
        }
        if (objects[object].work[0] == 1 || objects[object].work[0] == 2) {
            if (!(objects[object].age & 1)) {
                part = new_object(15, &objects[object].matrix.place, 0x8003, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x20000;
                    objects[part].work[0] = 0;
                    objects[part].work[1] = objects[object].angle.z + 0x4000;
                    objects[part].work[2] = 16;
                    objects[part].work[3] = 32;
                    objects[part].work[4] = 32;
                    objects[part].work[5] = 32;
                }
            }
            if (!(objects[object].age & 3)) {
                part = new_object(15, &objects[object].matrix.place, 0xB002, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x20000;
                    objects[part].work[3] = 64;
                    objects[part].work[4] = 64;
                    objects[part].work[5] = 64;
                }
            }
            objects[object].position.x = slMulFX(0x80000, slRandom()) + objects[object].speed.x - 0x40000;
            objects[object].position.y = slMulFX(0x80000, slRandom()) + objects[object].speed.y - 0x40000;
            objects[object].position.z = slMulFX(0x80000, slRandom()) + objects[object].speed.z - 0x40000;
        }
        cameras[2].yaw -= 64;
        cameras[2].roll -= 32;
        if (cameras[2].distance > 0x800000)
            cameras[2].distance -= 0x10000;
        return;
    }
    if (objects[object].work[24]) {
        objects[object].work[24] = 0;
        objects[object].work[25] = -0x7FFF;
    }
    if (objects[object].work[25]) {
        if (!objects[object].work[26]) {
            if (objects[object].work[25] < 0) {
                objects[object].work[25] &= 0x7FFF;
                objects[object].work[16] = -0x7FFF;
                objects[object].work[17] = 0;
                objects[object].work[18] = 0;
                objects[object].work[19] = 1;
                part = objects[object].work[14];
                if (part >= 0)
                    objects[part].work[31] = -0x4000;
            } else if (objects[object].work[18] > 31) {
                objects[object].work[25] = 0;
                objects[object].work[26] = 1;
                objects[object].work[6] = 0;
                objects[object].work[12] = -1;
            }
        } else {
            if (objects[object].work[25] < 0) {
                objects[object].work[25] &= 0x7FFF;
                objects[object].work[16] = 1;
                objects[object].work[17] = 0;
                objects[object].work[18] = 32;
                objects[object].work[19] = -1;
                part = objects[object].work[14];
                if (part >= 0)
                    objects[part].work[31] = -0x6000;
                boss6_set_pose(object, 0);
            } else {
                if (!objects[object].work[18]) {
                    objects[object].work[16] = 0;
                    objects[object].work[18] = 0;
                    objects[object].work[19] = 1;
                    objects[object].work[25] = 0;
                    objects[object].work[26] = 0;
                    objects[object].work[12] = -1;
                }
                objects[object].angle.z = turn_angle(objects[object].angle.z, 0, 1024);
            }
        }
    }
    if (objects[object].step) {
        if (!objects[object].work[26]) {
            objects[object].flags &= -513;
            way.x = objects[object].speed.x;
            way.y = objects[object].speed.y;
            way.z = objects[object].speed.z;
            length = slSquart((way.x >> 16) * (way.x >> 16) + (way.z >> 16) * (way.z >> 16));
            hit = collide_with_map(&objects[object].position, &way, 48, 112);
            slowed = slSquart((way.x >> 16) * (way.x >> 16) + (way.z >> 16) * (way.z >> 16));
            if ((hit & 15) == 15 || (hit & 15 && length > 4 && slowed < length >> 2))
                objects[object].work[7] = 1;
            else
                objects[object].work[7] = 0;
            if (objects[object].step != 4 && hit < 0) {
                if (objects[object].speed.y < 0x100000)
                    objects[object].speed.y += 0x10000;
                slow_down_x(object, 0x8000);
                slow_down_z(object, 0x8000);
                if (!objects[object].work[27]) {
                    objects[object].work[16] = -0x7FFF;
                    objects[object].work[17] = 1;
                    objects[object].work[19] = 8;
                }
                objects[object].work[27] = 16;
            } else if ((hit & 15) != 15)
                objects[object].speed.y = 0;
            if (objects[object].position.y >> 16 >= -112 && !(objects[object].age & 1)) {
                place.x = objects[object].position.x;
                place.y = 0;
                place.z = objects[object].position.z;
                new_object(74, &place, 1, 1);
            }
            if (hit >= 0) {
                switch (objects[object].work[27]) {
                case 0:
                    break;
                case 16:
                    boss6_set_pose(object, 18);
                    objects[object].work[16] = 1;
                    objects[object].work[17] = 1;
                    objects[object].work[18] = 1;
                    objects[object].work[19] = 1;
                default:
                    objects[object].work[27]--;
                    break;
                }
            }
        } else {
            objects[object].flags |= 512;
            angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[6] << 16, &objects[object].speed);
            way.x = objects[object].speed.x;
            way.y = objects[object].speed.y;
            way.z = objects[object].speed.z;
            hit = collide_with_map(&objects[object].position, &way, 48, 32);
            if (objects[object].position.y + way.y > -0x600000) {
                objects[object].position.y = -0x600000;
                way.y = 0;
            }
            slowed = slSquart((way.x >> 16) * (way.x >> 16) + (way.y >> 16) * (way.y >> 16) + (way.z >> 16) * (way.z >> 16));
            if ((hit & 15) == 15 || (objects[object].work[6] > 7 && slowed < 4))
                objects[object].work[7] = 1;
            else
                objects[object].work[7] = 0;
        }
        if (!objects[object].work[23]) {
            objects[object].position.x += way.x;
            objects[object].position.y += way.y;
            objects[object].position.z += way.z;
        } else {
            objects[object].position.x += objects[object].speed.x;
            objects[object].position.y += objects[object].speed.y;
            objects[object].position.z += objects[object].speed.z;
        }
    }
    if (objects[object].work[23] && !(hit & 15))
        objects[object].work[23] = 0;
    if (objects[object].work[7]) {
        if (++objects[object].work[22] > 127) {
            objects[object].work[7] = 0;
            objects[object].work[23] = 1;
        }
    } else
        objects[object].work[22] = 0;
    if (objects[object].step) {
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].yaw = objects[object].angle.y;
        cameras[2].roll = -1024;
    }
    targets[0].x = objects[object].position.x;
    targets[0].unknown_08 = objects[object].position.y;
    targets[0].z = objects[object].position.z;
    if (objects[object].work[16]) {
        if (objects[object].work[16] < 0) {
            objects[object].work[16] &= 0x7FFF;
            objects[object].work[18] = 0;
        } else if ((objects[object].work[19] > 0 && objects[object].work[18] < 32) || (objects[object].work[19] < 0 && objects[object].work[18] > 0))
            objects[object].work[18] += objects[object].work[19];
        boss6_animate(object);
    } else if (!objects[object].work[26]) {
        objects[object].work[17] = 1;
        objects[object].work[18] += objects[object].work[19];
        boss6_animate(object);
        if ((objects[object].work[19] < 0 && objects[object].work[18] <= 16) || (objects[object].work[19] > 0 && objects[object].work[18] > 31))
            objects[object].work[19] = -objects[object].work[19];
    }
    gauge.column = 10;
    gauge.row = 2;
    gauge.length = 19;
    gauge.color = 0;
    gauge.amount = slDivFX(0xA000000, objects[object].life << 16);
    draw_gauge(gauge);
    if (!object_destroyed[255] && objects[object].life < 512) {
        say_line(3, 1);
        object_destroyed[255] = 1;
    }
    if (!objects[object].life && objects[object].step >= 0) {
        objects[object].step = -1;
        objects[object].work[0] = 0;
        objects[object].work[1] = 128;
        free_objects_from_kind(65);
        clear_shots();
        part = object;
        while (part >= 0) {
            objects[part].hit_by &= 0x7F7F;
            objects[part].argument = 0;
            part = objects[part].after;
        }
        camera = 2;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        cameras[2].distance = 0x2000000;
        cameras[2].height = 0;
        cameras[3].position.x = 0;
        cameras[2].yaw = -0x1000;
        cameras[2].yaw = slRandom();
        cameras[2].roll = 512;
        objects[object].speed.x = objects[object].position.x;
        objects[object].speed.y = objects[object].position.y;
        objects[object].speed.z = objects[object].position.z;
        new_object(7, &objects[object].position, 0, 1);
        targets[0].on = 0;
    }
    part = object;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    if (objects[part].step && !objects[part].work[26]) {
        get_angles_to_player(&objects[part].position, angles);
        objects[part].work[20] = angles[0] - objects[part].angle.y;
        objects[part].work[21] = angles[1] - objects[part].angle.z;
    }
    objects[object].angle.y += objects[object].work[0];
    objects[object].angle.z += objects[object].work[1];
    objects[object].work[0] = turn_angle_limited(objects[object].work[0], objects[part].work[20], 1024, 0x4000);
    objects[object].work[1] = turn_angle_limited(objects[object].work[1], objects[part].work[21], 1024, 0x2000);
    objects[object].angle.y = objects[object].work[0];
    objects[object].angle.z = objects[object].work[1];
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    if (objects[part].work[15] & 1) {
        i = new_object(73, &objects[part].position, 0, 1);
        if (i >= 0) {
            objects[i].position.x = -0x1C0000;
            objects[i].position.y = -0x40000;
            objects[i].position.z = 0;
            objects[i].parent = object;
            objects[i].angle.y = 0x2000;
            objects[i].angle.z = -0x3000;
        }
        objects[part].work[15] &= ~1;
    }
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    if (objects[part].work[15] & 2) {
        i = new_object(73, &objects[part].position, 0, 1);
        if (i >= 0) {
            objects[i].position.x = -0x1C0000;
            objects[i].position.y = -0x40000;
            objects[i].position.z = 0;
            objects[i].parent = object;
            objects[i].angle.y = -0x2000;
            objects[i].angle.z = -0x3000;
        }
        objects[part].work[15] &= ~2;
    }
    object = objects[object].after;
    object = objects[object].after;
    if (!objects[part].work[17]) {
        if (objects[object].step) {
            objects[object].parent = 0;
            objects[object].position.x = objects[object].speed.x = -0x10000;
            objects[object].position.y = objects[object].speed.y = 0x300000;
            objects[object].position.z = objects[object].speed.z = -0x130000;
            objects[object].angle.x = objects[object].angle.y = objects[object].angle.z = 0;
            objects[object].step = 0;
        }
    } else if (!objects[object].step) {
        objects[object].parent = 13;
        objects[object].position.x = objects[object].speed.x = 0x70000;
        objects[object].position.y = objects[object].speed.y = 0xD0000;
        objects[object].position.z = objects[object].speed.z = 0;
        objects[object].angle.x = objects[object].angle.y = objects[object].angle.z = 0;
        objects[object].step = 1;
    }
    object = objects[object].after;
    if (objects[part].step == 2) {
        if (objects[object].hidden) {
            objects[object].hidden = 0;
            objects[object].hit_by |= -0x7F80;
        }
        if (objects[object].scale.y < 0x10000)
            objects[object].scale.y += 0x2000;
        objects[object].hit |= 1;
    } else if (objects[object].scale.y > 0) {
        objects[object].scale.y -= 0x2000;
        if (!objects[object].scale.y) {
            objects[object].hidden = -1;
            objects[object].hit_by &= 0x7F7F;
        }
    }
}


