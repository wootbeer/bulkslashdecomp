/* Gallery */
#include "menu.h"

typedef struct { s16 f0; } Of_saved_words;
extern s16 menu_choice, gallery_pictures[], gallery_count;
extern s32 data_060FFD40, data_060FFD44;
extern u8 data_06027DA8[], data_06027F30[];
extern Of_saved_words saved_words[];
extern s32 init_parts(), music_play(), new_part(), close_stage(), color_fade_task(), load_overlay(), menu_frame(), read_section_again();
extern s32 send_palettes(), slScrAutoDisp(), start_color_fade(), music_fade_out(), gallery_step(), start_color_offset_fade();
extern void load_gallery_picture(), slBack1ColSet(), slCharNbg1(), slMapNbg1(), slPageNbg1(), slPlaneNbg1(), slScrDisp(), slScrTransparent();
extern void slSynch(), slTVOff(), slTVOn();

void init_gallery(void)
{
    u8 values[12];

    slTVOff();
    slSynch();
    init_parts();
    slScrDisp(0x10000);
    slCharNbg1(16, 0);
    slPageNbg1(0x25E40000, 0, 0);
    slPlaneNbg1(1);
    slMapNbg1(0x25E38000, 0x25E38000, 0x25E38000, 0x25E38000);
    slScrTransparent(0);
    slBack1ColSet(0x25E7FFFE, 0x8000);
    data_060FFD40 = (data_060FFD44 = 0);
    new_part(12, values, 0, 0);
    new_part(13, values, 0, 0);
    menu_choice = 0;
    (&menu_choice)[4] = 0;
    music_play(1);
    load_gallery_picture(0);
}

void load_gallery_picture(number)
    s16 number;
{
    s32 value;

    slScrAutoDisp(0x20000);
    menu_frame();
    load_overlay(data_06027DA8, -1);
    value = number * 2;
    read_section_again(*((s16 *)((u8 *)gallery_pictures + value)) * 3);
    read_section_again(*((s16 *)((u8 *)gallery_pictures + value)) * 3 + 1);
    read_section_again(*((s16 *)((u8 *)gallery_pictures + value)) * 3 + 2);
    close_stage();
    start_color_fade(1, 3072, 0x1200, 256, 0, 0);
    color_fade_task();
    send_palettes();
    slScrAutoDisp(2);
}

void end_gallery(void)
{
    s32 i;

    music_fade_out(24);
    i = 0;
    do {
        i++;
        menu_frame();
    } while (i <= 31);
    load_overlay(data_06027F30, -1);
    read_section_again(4);
    close_stage();
}

void gallery(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};
    s32 gallery_picture, i;

    gallery_picture = 0;
    for (i = 0; i <= 21; i++) {
        if (saved_words[i].f0) {
            gallery_pictures[gallery_picture] = i;
            gallery_picture++;
        }
    }
    if (gallery_picture) {
        gallery_count = gallery_picture;
        init_gallery();
        start_color_offset_fade(0, 66, 16, &value, &value2);
        slSynch();
        slTVOn();
        slSynch();
        do {
            menu_frame();
        } while (gallery_step());
        start_color_offset_fade(0, 66, 16, &value2, &value);
        end_gallery();
    }
}
