/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slTranslate();
extern s32 slSin();
extern void slRotY();
extern s32 slRandom();
extern s32 slPushUnitMatrix();
extern s32 slPopMatrix();
extern s32 slMulFX();
extern void slLoadTranslate();
extern void slGetTranslate();
extern s32 slDivFX();
extern s32 slCos();
extern s32 say_line();
extern s32 new_shot();
extern s32 new_object();
extern s32 free_objects_from_kind();
extern s32 draw_gauge();
extern s32 clear_shots();
extern s32 angles_to_vector();
extern u16 camera;
extern Target targets[16];
extern Object objects[112];
extern Camera cameras[4];
extern u16 strength;
void boss5_first_form(s8 object)
{
    ANGLE angles[2];
    Vector place;
    Gauge gauge;
    s8 part;
    s32 i;

    if (objects[object].step < 3) {
        gauge.column = 10;
        gauge.row = 2;
        gauge.length = 19;
        gauge.color = 1;
        gauge.amount = slDivFX(0x4000000, objects[object].life << 16);
        draw_gauge(gauge);
    }
    switch (objects[object].step) {
    case 0:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                part = object;
                objects[object].work[0]++;
                objects[object].work[1] = 64;
                objects[object].speed.y = -0x40000;
                for (i = 0; i < 10; i++) {
                    objects[part].hidden = 0;
                    part = objects[part].after;
                }
            }
            break;
        case 1:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                for (i = 0; i < 8; i++) {
                    part = new_object(65, &objects[object].position, i, 1);
                    if (part >= 0)
                        objects[part].work[31] = object;
                }
            }
            break;
        case 2:
            objects[object].speed.y += 0x10000;
            if (objects[object].position.y + objects[object].speed.y > -0x880000) {
                objects[object].position.y = -0x880000;
                objects[object].speed.y = 0;
                objects[object].step++;
                objects[object].work[1] = (slRandom() & 31) + 64;
                part = object;
                while (part >= 0) {
                    if (objects[part].life)
                        objects[part].hit_by |= -0x7F80;
                    part = objects[part].after;
                }
                camera = 0;
            }
            break;
        }
        cameras[2].yaw += 64;
        cameras[2].roll += 32;
        break;
    case 1:
        objects[object].work[4] += objects[object].work[5];
        angles_to_vector(objects[object].work[4], 0, 0x100000, &objects[object].speed);
        place.x = objects[object].position.x + objects[object].speed.x;
        place.z = objects[object].position.z + objects[object].speed.z;
        if (place.x < 0x28400000 || place.x > 0x2BC00000 || place.z < 0x12400000 || place.z > 0x15C00000) {
            objects[object].work[4] -= 0x8000;
            angles_to_vector(objects[object].work[4], 0, 0x180000, &objects[object].speed);
        }
        if (!--objects[object].work[1]) {
            objects[object].step++;
            objects[object].work[0] = 0;
            objects[object].work[1] = 16;
            objects[object].speed.x = objects[object].speed.z = 0;
        }
        if (!(objects[object].age & 63))
            objects[object].work[2] = 1;
        if (objects[object].work[2] && objects[object].age & 3) {
            angles[0] = objects[object].angle.y;
            for (part = 0; part < 4; part++) {
                slPushUnitMatrix();
                slLoadTranslate(objects[object].position.x, objects[object].position.y, objects[object].position.z);
                slRotY((s16)-angles[0]);
                slTranslate(0x280000, 0x500000, 0);
                slGetTranslate(&place);
                slPopMatrix();
                new_shot(1, &place, 0x1014, angles[0], 0);
                angles[0] += 0x4000;
            }
            objects[object].work[2]--;
        }
        if (!objects[object].life) {
            objects[object].step = 3;
            objects[object].work[0] = 0;
            objects[object].work[1] = 128;
            free_objects_from_kind(65);
            clear_shots();
            part = objects[object].after;
            for (i = 0; i < 4; i++) {
                objects[part].hit_by &= 0x7F7F;
                switch (i) {
                case 0:
                    objects[part].speed.x = 0x200000;
                    break;
                case 1:
                    objects[part].speed.z = 0x200000;
                    break;
                case 2:
                    objects[part].speed.x = -0x200000;
                    break;
                case 3:
                    objects[part].speed.z = -0x200000;
                    break;
                }
                part = objects[part].after;
            }
            while (part >= 0) {
                objects[part].hidden = -1;
                part = objects[part].after;
            }
            say_line(4, 0);
        }
        break;
    case 2:
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[9] = -objects[object].work[8];
                objects[object].work[11] = 512;
                objects[object].speed.y = -0x180000;
            }
            break;
        case 1:
            objects[object].speed.y += 0x10000;
            if (objects[object].speed.y > 0) {
                objects[object].work[0]++;
                objects[object].work[1] = 8;
                objects[object].speed.y = 0;
            }
            break;
        case 2:
            if (!(objects[object].age & 1)) {
                if (strength < 0x8000) {
                    if (strength < 0x4000)
                        i = 3;
                    else
                        i = 0;
                    place.y = objects[object].position.y;
                    for (part = 0; part < 8; part++) {
                        place.x = slMulFX(0x200000, slCos((s16)(part << 13))) + objects[object].position.x;
                        place.z = slMulFX(0x200000, slSin((s16)(part << 13))) + objects[object].position.z;
                        if (part & 1)
                            new_shot(i, &place, 0x8018, part << 13, objects[object].work[1] << 12);
                        else
                            new_shot(i, &place, 0x8018, part << 13, -objects[object].work[1] << 12);
                    }
                } else {
                    place.y = objects[object].position.y;
                    for (part = 0; part < 4; part++) {
                        place.x = slMulFX(0x200000, slCos((s16)(part << 14))) + objects[object].position.x;
                        place.z = slMulFX(0x200000, slSin((s16)(part << 14))) + objects[object].position.z;
                        if (part & 1)
                            new_shot(1, &place, 0x8020, part << 13, objects[object].work[1] << 12);
                        else
                            new_shot(1, &place, 0x8020, part << 13, -objects[object].work[1] << 12);
                    }
                }
                if (!--objects[object].work[1]) {
                    objects[object].work[0]++;
                    objects[object].work[10] = 128;
                    objects[object].work[11] = 0;
                }
            }
            break;
        case 3:
            objects[object].speed.y += 0x10000;
            if (objects[object].position.y + objects[object].speed.y > -0x880000) {
                objects[object].position.y = -0x880000;
                objects[object].speed.y = 0;
                objects[object].step = 1;
                objects[object].work[1] = (slRandom() & 31) + 64;
                objects[object].work[4] = slRandom();
                objects[object].work[11] = 64;
            }
            break;
        }
        break;
    case 3:
        if (objects[object].position.y < -0x260000)
            objects[object].position.y += 0x20000;
        switch (objects[object].work[0]) {
        case 0:
            if (!--objects[object].work[1]) {
                objects[object].work[0]++;
                objects[object].work[1] = 32;
                objects[object].work[2] = 0;
            }
            break;
        case 1:
            if (objects[object].work[2] < 1024)
                objects[object].work[2] += 32;
            if (!--objects[object].work[1])
                objects[object].work[0]++;
            break;
        case 2:
            objects[object].work[0] = -1;
            objects[object].work[1] = 32;
            break;
        default:
            if (!--objects[object].work[1])
                objects[object].step = -1;
            return;
        }
        if (objects[object].work[0] < 2 && !(objects[object].age & 3)) {
            part = new_object(15, &objects[object].matrix.place, 6, 1);
            if (part >= 0) {
                objects[part].work[3] = 64;
                objects[part].work[4] = 64;
                objects[part].work[5] = 64;
                objects[part].work[11] = 64;
                objects[part].work[12] = 64;
                objects[part].work[13] = 64;
            }
        }
        part = object;
        object = objects[object].after;
        for (i = 0; i < 4; i++) {
            switch (objects[part].work[0]) {
            case 0:
                switch (i) {
                case 0:
                    if (objects[object].speed.x > 0)
                        objects[object].speed.x -= 0x20000;
                    break;
                case 1:
                    if (objects[object].speed.z > 0)
                        objects[object].speed.z -= 0x20000;
                    break;
                case 2:
                    if (objects[object].speed.x < 0)
                        objects[object].speed.x += 0x20000;
                    break;
                case 3:
                    if (objects[object].speed.z < 0)
                        objects[object].speed.z += 0x20000;
                    break;
                }
                objects[object].position.x += objects[object].speed.x;
                objects[object].position.y += objects[object].speed.y;
                objects[object].position.z += objects[object].speed.z;
                break;
            case 1:
                objects[object].angle.x -= objects[part].work[2];
                break;
            case 2:
                new_object(15, &objects[object].matrix.place, 0, 1);
                objects[object].hidden = -1;
                break;
            }
            object = objects[object].after;
        }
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
    objects[object].angle.y += objects[object].work[8];
    if (objects[object].work[8] != objects[object].work[9]) {
        if (objects[object].work[8] > objects[object].work[9]) {
            objects[object].work[8] -= 128;
            if (objects[object].work[8] < objects[object].work[9])
                objects[object].work[8] = objects[object].work[9];
        } else {
            objects[object].work[8] += 128;
            if (objects[object].work[8] > objects[object].work[9])
                objects[object].work[8] = objects[object].work[9];
        }
    }
    if (objects[object].work[10] != objects[object].work[11]) {
        if (objects[object].work[10] > objects[object].work[11]) {
            objects[object].work[10] -= 8;
            if (objects[object].work[10] < objects[object].work[11])
                objects[object].work[10] = objects[object].work[11];
        } else {
            objects[object].work[10] += 8;
            if (objects[object].work[10] > objects[object].work[11])
                objects[object].work[10] = objects[object].work[11];
        }
    }
    part = object;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    object = objects[object].after;
    while (object >= 0) {
        if (objects[part].age & 1)
            objects[object].scale.x = objects[part].work[10] << 8;
        else
            objects[object].scale.x = (objects[part].work[10] << 8) + 0x2000;
        objects[object].scale.y = objects[object].scale.z = objects[object].scale.x;
        object = objects[object].after;
    }
}


