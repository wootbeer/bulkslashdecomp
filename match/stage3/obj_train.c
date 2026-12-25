/* by itself: its declarations differ from the others' */
#include "stage.h"
extern void slGetTranslate();
extern void slRotY(), slRotZ();
extern s32 abs(), angles_to_vector(), check_far(), free_object_parts(), get_angles_to_player(), new_object(), new_shot(), new_shots_fan(), remove_parts_from(), remove_this_part(), scatter_object(), slDivFX(), slMulFX(), slPopMatrix(), slPushMatrix(), slPushUnitMatrix(), slRandom(), slTranslate(), turn_angle(), turn_angle_limited();
extern Object objects[112];
extern Player player;
void obj_train(s8 object)
{
    s16 angles[2];
    Vector place;
    s16 parts[12][13] = {
        { 0, -0x7F80, 2, 64, 28, 0, 56, 0, 0, 0, 2, 256, 100 },
        { 0, -0x7F80, 2, 64, 28, 0, 66, -144, 0, 0, 2, 256, 100 },
        { 0, -0x7F80, 2, 64, 28, 1, 61, -144, 0, 0, 2, 256, 100 },
        { 0, -0x7F80, 2, 64, 28, 2, 59, -144, 0, 0, 2, 256, 100 },
        { 128, -0x8000, 0, 16, 0, 0, 57, 17, -29, 0, 2, 64, 30 },
        { 128, -0x8000, 0, 16, 0, 0, 58, -31, -29, 0, 2, 64, 30 },
        { 128, -0x8000, 0, 48, 0, 1, 67, 0, -9, 0, 7, 128, 50 },
        { 128, -0x8000, 0, 48, 0, 2, 64, 0, -15, 0, 2, 128, 50 },
        { 0, 0, 0, 0, 0, 7, 65, 20, -5, 0, 3, 0, 0 },
        { 0, 0, 0, 0, 0, 2, 62, 0, 0, -32, 1, 0, 0 },
        { 0, 0, 0, 0, 0, 2, 63, 0, 0, 32, 1, 0, 0 },
        { 128, -0x8000, 0, 48, 0, 3, 60, 0, -24, 0, 7, 128, 50 }
    };
    s8 other;
    s32 i, part, found, distance, ratio;
    s16 turned, turn;
    s8 next;

    if (objects[object].flags > 0) {
        objects[object].flags |= 0x8100;
        objects[object].hit_by |= 0x8080;
        i = 0;
        other = object;
        do {
            objects[other].flags |= 64;
            objects[other].matrix_flags |= parts[i][0];
            objects[other].hit_by |= parts[i][1];
            if (i <= 3)
                objects[other].flags |= 256;
            objects[other].shape = parts[i][2];
            objects[other].radius = parts[i][3];
            objects[other].height = parts[i][4];
            objects[other].parent = parts[i][5];
            objects[other].model = parts[i][6];
            if (i) {
                objects[other].position.x = parts[i][7] << 16;
                objects[other].position.y = parts[i][8] << 16;
                objects[other].position.z = parts[i][9] << 16;
            }
            objects[other].turn_order = parts[i][10];
            objects[other].life = parts[i][11];
            objects[other].points = parts[i][12];
            i++;
            other = objects[other].after;
        } while (other >= 0);
        objects[object].position.y -= 0x200000;
        objects[object].work[0] = (u16)objects[object].angle.y >> 14;
        objects[object].work[1] = 0;
        objects[object].work[2] = 0;
        objects[object].work[16] = 0;
        objects[object].work[17] = 0;
    }
    if (check_far(&objects[object].position) < 0)
        free_object_parts(object);
    if (objects[object].work[16] == 511) {
        objects[object].number = 0;
        free_object_parts(object);
    }
    switch (objects[object].step) {
    case 0:
        found = 0;
        switch (objects[object].work[0]) {
        case 0:
            if (objects[object].position.x >> 16 >= 11072)
                found = 1;
            break;
        case 1:
            if (objects[object].position.z >> 16 >= 11072)
                found = 1;
            break;
        case 2:
            if (objects[object].position.x >> 16 <= 5312)
                found = 1;
            break;
        case 3:
            if (objects[object].position.z >> 16 <= 5312)
                found = 1;
            break;
        }
        if (found) {
            objects[object].step = 1;
            objects[object].work[1] = 0;
            objects[object].work[2] = objects[object].angle.y;
        }
        break;
    case 1:
        found = 0;
        turned = 0;
        distance = objects[object].work[1];
        other = object;
        for (i = 0; i <= 3; i++) {
            if (!(objects[object].work[17] >> i & 1)) {
                if (distance >= 0) {
                    if (distance > 87)
                        ratio = 0x10000;
                    else {
                        ratio = slDivFX(88, distance);
                        found = 1;
                    }
                    turn = objects[object].work[2] + (slMulFX(ratio, 0x40000000) >> 16);
                } else
                    turn = objects[object].work[2];
                objects[other].angle.y = turn - turned;
                turned += objects[other].angle.y;
                other = objects[other].after;
                distance -= -objects[other].position.x >> 19;
            }
        }
        objects[object].work[1]++;
        if (!found) {
            objects[object].step = 0;
            objects[object].work[0] = (u16)objects[object].angle.y >> 14;
        }
        break;
    }
    angles_to_vector(objects[object].angle.y, 0, 0x80000, &objects[object].speed);
    objects[object].position.x += objects[object].speed.x;
    objects[object].position.y += objects[object].speed.y;
    objects[object].position.z += objects[object].speed.z;
    other = object;
    for (i = 0; i <= 3; i++) {
        if (!(objects[other].work[17] >> i & 1)) {
            switch (objects[object].work[31]) {
            case 0:
                if (!objects[object].life) {
                    objects[object].hidden = -1;
                    part = new_object(15, &objects[object].matrix.place, 6, 1);
                    if (part >= 0) {
                        objects[part].work[3] = 24;
                        objects[part].work[4] = 24;
                        objects[part].work[5] = 24;
                        objects[part].work[11] = 24;
                        objects[part].work[12] = 24;
                        objects[part].work[13] = 24;
                    }
                    objects[object].work[31]++;
                    objects[other].work[16] |= 1 << i;
                }
                object = objects[object].after;
                break;
            case 1:
                if (objects[object].position.x < 0)
                    objects[object].position.x += 0x20000;
                if (!objects[object].position.x) {
                    if (i) {
                        next = objects[object].after;
                        remove_this_part(object);
                        objects[object].flags = 0;
                        object = next;
                    } else
                        object = objects[object].after;
                    objects[other].work[17] |= 1 << i;
                } else
                    object = objects[object].after;
                break;
            }
        }
    }
    for (i = 0; i <= 1; i++) {
        if (!(objects[other].work[16] & 16 << i)) {
            objects[object].angle.y += 512;
            if (!(objects[other].age & 31) && slRandom() < 0x2000)
                objects[object].work[0] = 3;
            if (!(objects[other].age & 3) && objects[object].work[0]) {
                new_shot(0, &objects[object].matrix.place, 0x8014, objects[object].angle.y, 0);
                new_shot(0, &objects[object].matrix.place, 0x8014, objects[object].angle.y + 0x5555, 0);
                new_shot(0, &objects[object].matrix.place, 0x8014, objects[object].angle.y + 0xAAAA, 0);
                objects[object].work[0]--;
            }
            if (objects[other].work[16] & 1 || !objects[object].life) {
                next = objects[object].after;
                objects[object].number = 0;
                objects[object].argument = 0x2000;
                remove_this_part(object);
                scatter_object(object);
                objects[other].work[16] |= 16 << i;
                object = next;
            } else
                object = objects[object].after;
        }
    }
    if (!(objects[other].work[16] & 64)) {
        if (!(objects[other].age & 3)) {
            get_angles_to_player(&objects[object].matrix.place, angles);
            objects[object].work[30] = angles[0];
            objects[object].work[31] = angles[1];
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[30], 512);
        objects[object].angle.z = turn_angle_limited(objects[object].angle.z, objects[object].work[31], 512, 0x2000);
        if (!(objects[other].age & 63) && slRandom() < 0x2000)
            objects[object].work[0] = 3;
        if (!(objects[other].age & 3) && objects[object].work[0]) {
            slPushUnitMatrix();
            slTranslate(objects[object].matrix.place.x, objects[object].matrix.place.y, objects[object].matrix.place.z);
            slRotY((s16)-objects[object].angle.y);
            slTranslate(0, -0x140000, 0);
            slRotZ((s16)-objects[object].angle.z);
            slTranslate(0x180000, 0, (objects[object].work[0] - 2) * 0x180000);
            slGetTranslate(&place);
            new_shot(3, &place, 0x8012, objects[object].angle.y, objects[object].angle.z);
            slPopMatrix();
            objects[object].work[0]--;
        }
        if (objects[other].work[16] & 2 || !objects[object].life) {
            next = objects[object].after;
            objects[object].number = 0;
            objects[object].argument = 0x2000;
            remove_this_part(object);
            scatter_object(object);
            objects[other].work[16] |= 64;
            object = next;
        } else
            object = objects[object].after;
    }
    if (!(objects[other].work[16] & 128)) {
        i = object;
        if (abs(objects[object].matrix.place.x - player.position.x) < 0x2000000 && abs(objects[object].matrix.place.z - player.position.z) < 0x2000000) {
            if (objects[object].work[1] < 32)
                objects[object].work[1]++;
            found = 0;
        } else {
            if (objects[object].work[1] > 0 && !objects[object].work[2])
                objects[object].work[1]--;
            found = 1;
        }
        if (!found) {
            if (!(objects[other].age & 3)) {
                get_angles_to_player(&objects[object].matrix.place, angles);
                objects[object].work[30] = angles[0];
                objects[object].work[31] = angles[1];
            }
            objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[30], 512);
        } else {
            objects[object].work[2] = 0;
            angles[0] = turn_angle(objects[object].angle.y, objects[other].angle.y, 1024);
            if (angles[0] != objects[object].angle.y) {
                objects[object].angle.y = angles[0];
                objects[object].work[2]++;
            }
        }
        object = objects[object].after;
        if (!found)
            objects[object].angle.z = turn_angle_limited(objects[object].angle.z, objects[objects[object].before].work[31], 512, 0x2000);
        else {
            angles[1] = turn_angle_limited(objects[object].angle.z, 0, 512, 0x2000);
            if (angles[1] != objects[object].angle.z) {
                objects[object].angle.z = angles[1];
                objects[i].work[2]++;
            }
        }
        if (!found && !(objects[other].age & 15) && slRandom() < 0x2000)
            new_shots_fan(3, &objects[object].matrix.place, 0x8018, objects[objects[object].before].angle.y, objects[object].angle.z, 3);
        object = objects[object].after;
        objects[object].angle.x = -objects[i].work[1] << 10;
        object = objects[object].after;
        objects[object].angle.x = objects[i].work[1] << 10;
        if (objects[other].work[16] & 4 || !objects[i].life) {
            next = objects[object].after;
            object = i;
            for (part = 0; part <= 3; part++) {
                objects[object].number = 0;
                objects[object].argument = 0x2000;
                object = objects[object].after;
            }
            remove_parts_from(i, 4);
            scatter_object(i);
            objects[other].work[16] |= 128;
            object = next;
        } else
            object = objects[object].after;
    }
    if (!(objects[other].work[16] & 256)) {
        if (!(objects[other].age & 3)) {
            get_angles_to_player(&objects[object].matrix.place, angles);
            objects[object].work[30] = angles[0];
            objects[object].work[31] = angles[1];
        }
        objects[object].angle.y = turn_angle(objects[object].angle.y, objects[object].work[30], 512);
        objects[object].angle.z = turn_angle_limited(objects[object].angle.z, objects[object].work[31], 512, 0x2000);
        if (!(objects[other].age & 31) && slRandom() < 0x2000)
            objects[object].work[0] = 3;
        if (!(objects[other].age & 3) && objects[object].work[0]) {
            slPushUnitMatrix();
            slTranslate(objects[object].matrix.place.x, objects[object].matrix.place.y, objects[object].matrix.place.z);
            slRotY((s16)-objects[object].angle.y);
            slRotZ((s16)-objects[object].angle.z);
            slPushMatrix();
            slTranslate(0x180000, 0, -0x220000);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8118, objects[object].angle.y, objects[object].angle.z);
            slPopMatrix();
            slTranslate(0x180000, 0, 0x220000);
            slGetTranslate(&place);
            new_shot(0, &place, 0x8118, objects[object].angle.y, objects[object].angle.z);
            slPopMatrix();
            objects[object].work[0]--;
        }
        if (objects[other].work[16] & 8 || !objects[object].life) {
            objects[object].number = 0;
            objects[object].argument = 0x2000;
            remove_this_part(object);
            scatter_object(object);
            objects[other].work[16] |= 256;
        }
    }
}



