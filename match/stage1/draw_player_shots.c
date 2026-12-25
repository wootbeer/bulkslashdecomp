/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s32 points, count, polygons, polygon_count, attributes, unknown_14[3]; } Model;
extern Matrix view_matrix;
extern s32 slPushMatrix(), slPopMatrix(), slCheckOnScreen(), slConvert3Dto2D(), slPutPolygonS(), slPutSprite();
extern void slTranslate();
extern void slScale();
extern void slRotX();
extern void slMultiMatrix();
extern void slLoadMatrix();
extern u8 WORK_RAM_LOW[];
extern PlayerShot player_shots[48];
extern Model *data_06094000[];
extern s32 slPutPolygon();
extern u8 debug_show_balls;
extern Player player;
extern s16 slAtan();
extern s32 slDispSprite();
void draw_player_shots(void)
{
    s32 sprite[4];
    Vector from;
    Model unused;
    s16 attributes[6];
    s32 middle[2], edge[2];
    s8 n, i;
    s16 turn;
    s32 model;
    s32 distance, depth, flash;

    slPushMatrix();
    slLoadMatrix(&view_matrix);
    from.z = slConvert3Dto2D(&player.position, &from) + 0x200000;
    from.x <<= 16;
    from.y <<= 16;
    flash = 0;
    for (i = 0; i < 48; i++)
        if (player_shots[i].flags & 1 && player_shots[i].flags & 2 && player_shots[i].flags < 0)
            for (n = i; n >= 0; n = player_shots[n].after) {
                if (player_shots[n].hidden)
                    continue;
                slLoadMatrix(&view_matrix);
                if (debug_show_balls) {
                    if (player_shots[n].hits < 0 && player_shots[n].damage) {
                        slMultiMatrix(&player_shots[n].matrix);
                        slScale(player_shots[n].radius << 16, player_shots[n].radius << 16, player_shots[n].radius << 16);
                        model = (s32)data_06094000;
                        slPutPolygon(*(Model **)model);
                    }
                } else if ((s8)player_shots[n].flags < 0) {
                    sprite[3] = slCheckOnScreen(&player_shots[n].position, 0x400000);
                    if (sprite[3] > 0 && sprite[3] < 0x6000000) {
                        attributes[0] = player_shots[n].model + player_shots[n].frame;
                        attributes[1] = 0x80;
                        attributes[2] = player_shots[n].color;
                        attributes[3] = 0;
                        attributes[4] = (player_shots[n].sprite_flags & 3) << 4 | 2;
                        sprite[3] = player_shots[n].sprite_scale;
                        if ((s16)player_shots[n].sprite_flags >= 0) {
                            sprite[0] = player_shots[n].position.x + player_shots[n].offset.x;
                            sprite[1] = player_shots[n].position.y + player_shots[n].offset.y;
                            sprite[2] = player_shots[n].position.z + player_shots[n].offset.z;
                            slPutSprite(sprite, attributes, player_shots[n].sprite_angle);
                        } else {
                            sprite[0] = from.x + player_shots[n].offset.x;
                            sprite[1] = from.y + player_shots[n].offset.y;
                            sprite[2] = from.z + player_shots[n].offset.z;
                            slDispSprite(sprite, attributes, player_shots[n].sprite_angle);
                            flash |= player_shots[n].offset.z;
                        }
                    }
                } else {
                    sprite[3] = slCheckOnScreen(&player_shots[n].matrix.place, 0x400000);
                    if (sprite[3] > 0 && sprite[3] < 0x6000000) {
                        slMultiMatrix(&player_shots[n].matrix);
                        if (player_shots[n].sprite_flags) {
                            sprite[0] = sprite[1] = sprite[2] = 0;
                            distance = slConvert3Dto2D(sprite, middle);
                            sprite[0] = 0x400000;
                            depth = slConvert3Dto2D(sprite, edge) - distance;
                            turn = slAtan(edge[0] - middle[0] << 16, edge[1] - middle[1] << 16);
                            sprite[1] = 0x400000;
                            sprite[0] = 0;
                            slConvert3Dto2D(sprite, edge);
                            turn -= slAtan(edge[0] - middle[0] << 16, edge[1] - middle[1] << 16);
                            if (depth < 0)
                                turn = -turn;
                            slRotX(turn);
                        } else
                            slTranslate(player_shots[n].offset.x, player_shots[n].offset.y, player_shots[n].offset.z);
                        slScale(player_shots[n].scale.x, player_shots[n].scale.y, player_shots[n].scale.z);
                        model = player_shots[n].model;
                        model += player_shots[n].frame;
                        slPutPolygonS(((Model **)0x250000)[model]);
                    }
                }
            }
    slPopMatrix();
    player.hit_flash |= (s16)(flash >> 16) >> 8;
}
