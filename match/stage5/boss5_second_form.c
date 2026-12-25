/* by itself: its declarations differ from the others' */
#include "stage.h"
extern s32 draw_gauge();
extern Camera cameras[4];
extern Object objects[112];
extern Target targets[16];
extern u16 camera;
extern s8 object_destroyed[];
extern s32 angles_between();
extern s32 angles_to_vector();
extern void boss5_pose();
extern s32 clear_shots();
extern s32 free_objects_from_kind();
extern s32 get_angles_to_player();
extern s32 new_object();
extern void point_ahead_of_object();
extern s32 rotate_matrix();
extern s32 say_line();
extern s32 slCalcPoint();
extern void slGetTranslate();
extern void slLoadTranslate();
extern s32 slMulFX();
extern s32 slPopMatrix();
extern s32 slPushUnitMatrix();
extern s32 slRandom();
extern void slTranslate();
extern s32 turn_angle();
extern FIXED slDivFX(FIXED, FIXED);
extern u16 strength;
extern s16 debug_on, stage_over;
void boss5_second_form(s8 object)
{
    Vector place;
    ANGLE angles[2];
    Vector unused;
    Gauge gauge;
    s32 colors[3][3] = { { -255, -255, -255 }, { 0, 0, 0 }, { 255, 255, 255 } };
    s16 speeds[5][3] = { { 24, 0, 0 }, { 0, 0, 24 }, { -24, 0, 0 }, { 0, 0, -24 }, { 0, -24, 0 } };
    s16 steps[16] = { 2, 7, 4, 2, 4, 4, 5, 2, 6, 2, 7, 5, 2, 6, 2, 4 };
    s8 part;
    s32 i, turn;

    switch (objects[object].step) {
    case 0:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].offset.x = slMulFX(slRandom(), 0x40000);
            objects[object].offset.z = slMulFX(slRandom(), 0x40000);
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 48;
                objects[object].offset.x = objects[object].offset.z = 0;
                part = objects[object].after;
                while (part >= 0) {
                    objects[part].hidden = 0;
                    objects[part].scale.x = 0;
                    objects[part].scale.y = objects[part].scale.z = 0x10000;
                    part = objects[part].after;
                }
            }
            break;
        case 1:
            if (objects[object].position.y > -0x500000) {
                objects[object].position.y -= 0xA0000;
                if (objects[object].position.y < -0x500000)
                    objects[object].position.y = -0x500000;
            }
            part = objects[object].after;
            while (part >= 0) {
                if (objects[part].scale.x < 0x10000)
                    objects[part].scale.x += 0x2000;
                objects[part].position.x = slMulFX(objects[part].scale.x, objects[part].speed.x);
                objects[part].position.y = slMulFX(objects[part].scale.x, objects[part].speed.y);
                objects[part].position.z = slMulFX(objects[part].scale.x, objects[part].speed.z);
                objects[part].middle.x = slMulFX(objects[part].scale.x, objects[part].work[30] << 16) >> 16;
                part = objects[part].after;
            }
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                part = object;
                while (part >= 0) {
                    if (objects[part].life)
                        objects[part].hit_by |= -0x7F80;
                    part = objects[part].after;
                }
                place.x = 0x2A000000;
                place.y = objects[object].position.y;
                place.z = 0x14000000;
                angles_between(&objects[object].position, &place, angles);
                objects[object].work[2] = angles[0];
                objects[object].work[0] = 2;
                objects[object].work[1] = 16;
                if ((u16)(objects[object].work[2] - objects[object].angle.y) < 0x8000)
                    objects[object].work[19] = 1;
                else
                    objects[object].work[19] = -1;
                objects[object].work[20] = 4;
                objects[object].step = 2;
                camera = 0;
            }
            break;
        }
        cameras[2].yaw += 64;
        cameras[2].roll += 32;
        object_destroyed[255] = 0;
        return;
    case 1:
        if (!objects[object].work[9]) {
            if (objects[object].work[8])
                objects[object].work[8] -= 4;
            else {
                objects[object].work[0] = 0;
                objects[object].step = steps[objects[object].work[6]++];
                objects[object].work[6] &= 15;
                objects[object].work[9] = (slRandom() & 31) + 32;
                objects[object].work[20] = 0;
            }
        } else {
            if (objects[object].work[8] < 16)
                objects[object].work[8] += 4;
            objects[object].work[9]--;
        }
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[8] << 16, &objects[object].speed);
        point_ahead_of_object(object, &place, 0xBE0000);
        turn = 0;
        if (place.x < 0x28200000 || place.x > 0x2BE00000) {
            if ((u16)(objects[object].angle.y - 0x4000) >= 0x8000)
                objects[object].work[2] = 0;
            else
                objects[object].work[2] = -0x8000;
            turn = 1;
            objects[object].work[3] = objects[object].angle.z + 0x4000;
        }
        if (place.z < 0x12200000 || place.z > 0x15E00000) {
            if (objects[object].angle.y >= 0)
                objects[object].work[2] = 0x4000;
            else
                objects[object].work[2] = -0x4000;
            objects[object].work[3] = objects[object].angle.z + 0x4000;
            turn = 1;
        }
        if (turn) {
            objects[object].step = 3;
            objects[object].work[0] = 0;
            objects[object].work[1] = 32;
            objects[object].work[8] = 16;
        }
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                if (objects[object].angle.z < 0 && slRandom() < 0x2000) {
                    objects[object].work[0] = 3;
                    objects[object].speed.y = 0;
                } else {
                    objects[object].work[0]++;
                    objects[object].work[1] = 32;
                    get_angles_to_player(&objects[object].position, angles);
                    if (objects[object].angle.z < 0)
                        angles[0] -= 0x8000;
                    objects[object].work[2] = angles[0];
                    if ((u16)(angles[0] - objects[object].angle.y) < 0x8000)
                        objects[object].work[19] = 1;
                    else
                        objects[object].work[19] = -1;
                    objects[object].work[20] = 4;
                }
            }
            break;
        case 2:
            if (objects[object].angle.y != objects[object].work[2])
                objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[2], 1024);
            else
                objects[object].work[20] = 0;
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[19] = 1;
                objects[object].work[20] = 2;
            }
            break;
        case 3:
            objects[object].speed.y += 0x10000;
            objects[object].angle.z = turn_angle(objects[object].angle.z, 0, 2048);
            if (objects[object].position.y + objects[object].speed.y > -0x500000) {
                objects[object].position.y = -0x500000;
                objects[object].speed.y = 0;
                objects[object].step = 1;
                objects[object].work[20] = 2;
            }
            break;
        }
        break;
    case 3:
        switch (objects[object].work[0]) {
        case 0:
            if (objects[object].work[8] > 4)
                objects[object].work[8] -= 4;
            if (!--objects[object].work[1])
                objects[object].work[0]++;
            break;
        case 1:
            if (objects[object].work[8] < 16)
                objects[object].work[8] += 4;
            point_ahead_of_object(object, &place, 0xBE0000);
            if (place.y < -0x2000000 || place.y > 0) {
                objects[object].work[3] += 0x4000;
                objects[object].work[0]++;
                objects[object].work[1] = 32;
            }
            break;
        case 2:
            if (objects[object].work[8] > 4)
                objects[object].work[8] -= 4;
            if (!--objects[object].work[1])
                objects[object].step = 1;
            break;
        }
        angles[0] = turn_angle(objects[object].angle.y, objects[object].work[2], 512);
        if (angles[0] != objects[object].angle.y)
            objects[object].angle.y = angles[0];
        angles[1] = turn_angle(objects[object].angle.z, objects[object].work[3], 512);
        if (angles[1] != objects[object].angle.z)
            objects[object].angle.z = angles[1];
        angles_to_vector(objects[object].angle.y, objects[object].angle.z, objects[object].work[8] << 16, &objects[object].speed);
        break;
    case 4:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            break;
        case 1:
            objects[object].work[0]++;
            objects[object].work[2] = 16;
            objects[object].work[20] = 4;
            objects[object].work[24] = -0x1000;
            break;
        case 2:
            get_angles_to_player(&objects[object].position, angles);
            if (objects[object].angle.z < 0)
                angles[0] -= 0x8000;
            angles[1] = turn_angle(objects[object].angle.y, angles[0], 1024);
            if (objects[object].angle.y != angles[1]) {
                if ((u16)(objects[object].angle.y - angles[1]) < 0x8000)
                    objects[object].work[19] = 1;
                else
                    objects[object].work[19] = -1;
                objects[object].angle.y = angles[1];
            } else
                objects[object].work[19] = 0;
            if (objects[object].work[2] && !(objects[object].age & 1)) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                rotate_matrix(objects[object].turn_order, &objects[object].angle);
                slCalcPoint(0x280000, 0x180000, -0x140000, &place);
                if (strength < 0x8000) {
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                } else {
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y - 0x800;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y + 0x800;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                }
                slCalcPoint(0x280000, 0x180000, 0x140000, &place);
                if (strength < 0x8000) {
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                } else {
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y - 0x800;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                    part = new_object(76, &place, 0, 1);
                    if (part >= 0) {
                        objects[part].angle.y = objects[object].angle.y + 0x800;
                        objects[part].angle.z = objects[object].angle.z + objects[object].work[24];
                    }
                }
                slPopMatrix();
                objects[object].work[2]--;
                objects[object].work[24] += 512;
                if (!objects[object].work[2])
                    objects[object].work[0]++;
            }
            break;
        case 3:
            objects[object].step = 1;
            objects[object].work[19] = 1;
            objects[object].work[20] = 2;
            objects[object].work[24] = 0;
            break;
        }
        break;
    case 5:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            break;
        case 1:
            if (!--objects[object].work[1]) {
                for (i = 0; i < 5; i++) {
                    part = new_object(75, &place, object, 1);
                    if (part >= 0) {
                        objects[part].speed.x = speeds[i][0] << 16;
                        objects[part].speed.y = speeds[i][1] << 16;
                        objects[part].speed.z = speeds[i][2] << 16;
                    }
                }
                objects[object].step = 1;
                objects[object].work[20] = 2;
            }
            break;
        }
        break;
    case 6:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            objects[object].work[2] = 32;
            break;
        case 1:
            if (!objects[object].work[1]) {
                if (objects[object].work[2]) {
                    slPushUnitMatrix();
                    slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                    rotate_matrix(objects[object].turn_order, &objects[object].angle);
                    slTranslate(slMulFX(slRandom(), 0x100000) - 0x80000, -0x180000, slMulFX(slRandom(), 0x100000) - 0x80000);
                    slGetTranslate(&place);
                    slPopMatrix();
                    new_object(74, &place, objects[object].angle.z & 0x8000, 1);
                    if (!--objects[object].work[2]) {
                        objects[object].work[0]++;
                        objects[object].work[1] = 16;
                    }
                }
            } else
                objects[object].work[1]--;
            break;
        case 2:
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[19] = 1;
                objects[object].work[20] = 2;
            }
            break;
        }
        break;
    case 7:
        switch (objects[object].work[0]) {
        case 0:
            objects[object].work[0]++;
            objects[object].work[1] = 16;
            objects[object].work[2] = 8;
            break;
        case 1:
            if (!objects[object].work[1]) {
                if (objects[object].work[2]) {
                    new_object(73, &objects[object].position, objects[object].angle.z & 0x8000, 1);
                    if (!--objects[object].work[2]) {
                        objects[object].work[0]++;
                        objects[object].work[1] = 16;
                    }
                }
            } else
                objects[object].work[1]--;
            break;
        case 2:
            if (!--objects[object].work[1]) {
                objects[object].step = 1;
                objects[object].work[9] = 8;
                objects[object].work[19] = 1;
                objects[object].work[20] = 2;
            }
            break;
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
        if (objects[object].work[0] < 3) {
            if (!(objects[object].age & 1)) {
                part = new_object(15, &objects[object].matrix.place, 0x8003, 1);
                if (part >= 0) {
                    objects[part].sprite_scale = 0x20000;
                    objects[part].work[0] = objects[object].angle.y;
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
        }
        cameras[2].yaw -= 64;
        cameras[2].roll -= 32;
        if (cameras[2].distance > 0x800000)
            cameras[2].distance -= 0x10000;
        cameras[2].position.x = objects[object].position.x;
        cameras[2].position.y = objects[object].position.y;
        cameras[2].position.z = objects[object].position.z;
        return;
    }
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    targets[0].on = -1;
    targets[0].number = 8;
    targets[0].x = objects[object].position.x;
    targets[0].unknown_08 = objects[object].position.y;
    targets[0].z = objects[object].position.z;
    boss5_pose(object);
    if (objects[object].work[19]) {
        objects[object].work[18] += objects[object].work[20];
        if (objects[object].work[19] > 0) {
            if (objects[object].work[18] > 7) {
                objects[object].work[16] = objects[object].work[17];
                objects[object].work[17]++;
                if (objects[object].work[17] > 3)
                    objects[object].work[17] = 0;
                objects[object].work[18] = 0;
            }
        } else if (objects[object].work[18] > 7) {
            objects[object].work[16] = objects[object].work[17];
            objects[object].work[17]--;
            if (objects[object].work[17] < 0)
                objects[object].work[17] = 3;
            objects[object].work[18] = 0;
        }
    }
    gauge.column = 10;
    gauge.row = 2;
    gauge.length = 19;
    gauge.color = 0;
    gauge.amount = slDivFX(0x8000000, objects[object].life << 16);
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
        new_object(7, &objects[object].position, object, 1);
        targets[0].on = 0;
    }
    part = object;
    object = objects[object].after;
    for (i = 0; i < 2; i++) {
        objects[object].angle.z = objects[part].work[24];
        object = objects[object].after;
    }
}


