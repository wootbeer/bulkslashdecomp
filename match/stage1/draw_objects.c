/* by itself: its declarations differ from the others' */
#include "stage.h"
typedef struct { s32 points, count, polygons, polygon_count, attributes, unknown_14[3]; } Model;
extern Matrix view_matrix;
extern s32 slPushMatrix(), slPopMatrix(), slCheckOnScreen(), slConvert3Dto2D(), slPutPolygonS(), slPutSprite();
extern Object objects[112];
extern void slLoadMatrix();
extern void slMultiMatrix();
extern void slTranslate();
extern s16 sprite_draw_modes[], frame_count;
extern u8 debug_show_balls;
extern s32 flash_attributes[];
extern s32 slScale();
void draw_objects(void)
{
    s32 sprite[4];
    Model flash;
    s16 attributes[6];
    s8 i, n;
    s16 size;
    u32 distance;
    s32 model;
    s32 *from, *entry;

    slPushMatrix();
    for (i = 0; i < 112; i++)
        if (objects[i].flags & 1 && objects[i].flags & 2 && objects[i].flags < 0)
            for (n = i; n >= 0; n = objects[n].after) {
                if (objects[n].hidden)
                    continue;
                slLoadMatrix(&view_matrix);
                if (!objects[n].shape)
                    size = objects[n].radius;
                else if (objects[n].radius > objects[n].height)
                    size = objects[n].radius * 4;
                else
                    size = objects[n].height * 4;
                distance = slCheckOnScreen(&objects[n].matrix.place, size << 16);
                if (distance < 0x8000000) {
                    objects[n].hit &= ~0x100;
                    if (debug_show_balls) {
                        if (objects[n].hit_by) {
                            slMultiMatrix(&objects[n].matrix);
                            switch (objects[n].shape) {
                            case 0:
                                slScale(objects[n].radius << 16, objects[n].radius << 16, objects[n].radius << 16);
                                break;
                            case 1:
                                slScale(objects[n].radius << 16, objects[n].height << 16, objects[n].radius << 16);
                                break;
                            case 2:
                                slScale(objects[n].radius << 16, objects[n].height << 16, objects[n].height << 16);
                                break;
                            }
                            entry = &((s32 *)0x6094000)[objects[n].shape];
                            slPutPolygonS(*entry);
                        }
                    } else if ((s8)objects[n].flags < 0) {
                        sprite[0] = objects[n].matrix.place.x;
                        sprite[1] = objects[n].matrix.place.y;
                        sprite[2] = objects[n].matrix.place.z;
                        sprite[3] = objects[n].sprite_scale;
                        attributes[0] = objects[n].model + objects[n].frame;
                        attributes[1] = (objects[n].sprite_flags & 4) << 6 | 0x1080;
                        attributes[2] = objects[n].color;
                        attributes[3] = 0;
                        attributes[4] = sprite_draw_modes[(u16)objects[n].sprite_flags >> 8 & 15] | (objects[n].sprite_flags & 3) << 4 | 2;
                        slPutSprite(sprite, attributes, objects[n].sprite_angle);
                    } else {
                        slMultiMatrix(&objects[n].matrix);
                        slTranslate(objects[n].offset.x, objects[n].offset.y, objects[n].offset.z);
                        slScale(objects[n].scale.x, objects[n].scale.y, objects[n].scale.z);
                        entry = &((s32 *)0x6094000)[objects[n].model + objects[n].frame];
                        if (objects[n].hit & frame_count & 1) {
                            from = (s32 *)*entry;
                            flash.points = from[0];
                            flash.count = from[1];
                            flash.polygons = from[2];
                            flash.polygon_count = from[3];
                            flash.attributes = (s32)flash_attributes;
                            slPutPolygonS(&flash);
                            objects[n].hit &= ~1;
                        } else
                            slPutPolygonS(*entry);
                    }
                } else
                    objects[n].hit = (objects[n].hit | 0x100) & ~1;
            }
    slPopMatrix();
}



