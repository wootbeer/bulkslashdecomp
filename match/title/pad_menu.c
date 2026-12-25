/* Pad menu */
#include "menu.h"

extern s16 menu_choice, data_06036760[], data_06036780[], data_060FFD50, data_060FFD52, data_060FFD54, data_060FFD56, pad_type, menu_pad_new;
extern s16 menu_frames;
extern u8 data_06028074[], data_0602807C[], data_06028084[], data_0602808C[], data_06028094[], data_0602809C[], data_060280A4[], data_060280B4[];
extern u8 data_060280C0[], data_060280C8[], data_060280D0[], data_060280D8[], data_060280E0[];
extern s32 data_060FFD30, data_060FFD34, data_060FFD40, data_060FFD44;
extern s32 clear_screens(), color_fade_task(), draw_kanji_text(), fill_text(), new_part(), send_palettes(), slDynamicFrame(), slScrAutoDisp();
extern s32 start_color_fade(), sound_play(), read_menu_pad(), cd_music_fade_out(), cd_music_stop(), menu_frame(), start_color_offset_fade();
extern void draw_pad_menu(), slBack1ColSet(), slCharNbg0(), slCharNbg1(), slMapNbg0(), slMapNbg1(), slPageNbg0(), slPageNbg1(), slPlaneNbg0();
extern void slPlaneNbg1(), slPriority(), slScrTransparent(), slSetScrTVMode(), slSpriteColMode(), slSpriteType(), slSynch(), slTVOff();
extern void cd_music_task(), slTVOn();

void init_pad_menu(void)
{
    s8 *to;
    s8 *forward = "\221O\201@\220i";
    s8 *back = "\214\343\201@\220i";
    s8 *left = "\215\266\210\332\223\256";
    s8 *right = "\211E\210\332\223\256";
    s8 *turn_left = "\215\266\220\371\211\361";
    s8 *turn_right = "\211E\220\371\211\361";
    s8 *radar = "\203\214\201[\203_\201[\220\330\221\326";
    s8 *jump = "\203W\203\203\203\223\203v";
    s8 *attack = "\215U\201@\214\202";
    s8 *transform = "\225\317\201@\214`";
    s8 *down = "\211\272\201@\215~";
    s8 *up = "\217\343\201@\217\270";
    s8 *speed = "\221\254\223x\222\262\220\256";
    s8 *texts[13] = {forward, back, left, right, turn_left, turn_right, radar, jump, attack, transform, down, up, speed};
    u8 place[12];
    s16 i, first, length;

    slTVOff();
    slSynch();
    clear_screens();
    slSetScrTVMode(0);
    slDynamicFrame(1);
    slCharNbg0(16, 0);
    slPageNbg0(0x25E28000, 0, 0xC000);
    slMapNbg0(0x25E2C000, 0x25E2C000, 0x25E2C000, 0x25E2C000);
    slPlaneNbg0(0);
    slCharNbg1(0, 0);
    slPageNbg1(0x25E20000, 0, 0xC000);
    slMapNbg1(0x25E38000, 0x25E38000, 0x25E38000, 0x25E38000);
    slPlaneNbg1(0);
    slScrTransparent(0);
    slPriority(1, 1);
    slPriority(0, 2);
    slPriority(-7, 3);
    slSpriteType(2);
    slSpriteColMode(1);
    to = 0x25E2BFE0;
    for (i = 0; i <= 31; i++) {
        *to = 0;
        to++;
    }
    fill_text(0x25E38000, 64, 64, 1535);
    i = 0;
    slBack1ColSet(0x25E7FFFE, 0x8000);
    start_color_fade(1, 0, 0x1000, 2048, 0, 0);
    first = 0;
    color_fade_task();
    send_palettes();
    data_060FFD30 = (data_060FFD34 = (data_060FFD40 = (data_060FFD44 = 0)));
    data_060FFD50 = (data_060FFD52 = (data_060FFD54 = (data_060FFD56 = 0)));
    new_part(8, place, 0, 0);
    to = 0x25E30000;
    do {
        data_06036760[i] = first;
        length = draw_kanji_text(texts[i], to);
        data_06036780[i] = length;
        first += length;
        to += length * 128;
        i++;
    } while (i <= 12);
    menu_choice = pad_type;
    draw_pad_menu();
    slScrAutoDisp(67);
}

s32 pad_menu_step(void)
{
    u16 pad;

    if (menu_frames & 3)
        return 0;
    pad = read_menu_pad();
    if (!((pad >> 14) & 1)) {
        if (--menu_choice < 0)
            menu_choice = 2;
        draw_pad_menu();
        sound_play(0);
    }
    if (!(pad >> 15)) {
        if (++menu_choice > 2)
            menu_choice = 0;
        draw_pad_menu();
        sound_play(0);
    }
    if ((menu_pad_new & 0xE00) != 0xE00) {
        *((u16 *)(&pad_type)) = menu_choice;
        sound_play(1);
        return 1;
    }
    if (!(menu_pad_new & 0x100)) {
        sound_play(22);
        return 1;
    }
    return 0;
}

void end_pad_menu(void)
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

void pad_menu(void)
{
    Vector value = {-256, -256, -256};
    Vector value2 = {0, 0, 0};
    Vector value3 = {-80, -80, -80};

    init_pad_menu();
    start_color_offset_fade(0, 67, 16, &value, &value2);
    slSynch();
    slTVOn();
    slSynch();
    do {
        menu_frame();
    } while (!pad_menu_step());
    start_color_offset_fade(0, 67, 16, &value2, &value);
    end_pad_menu();
}
