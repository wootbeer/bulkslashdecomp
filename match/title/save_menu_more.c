/* Save menu more */
#include "menu.h"

typedef struct { s16 status; u16 device, unknown_4, unknown_6; } SaveFile;
extern u16 menu_pad_now, save_pad_before;
extern s16 save_message_shown, menu_pad_now, menu_frames, gallery_count, current_save, menu_choice;
extern u16 menu_pad_new;
extern SaveFile save_files[];
extern s32 sound_play(), save_game(), reset_save(), read_menu_pad(), load_game();
extern void show_save_message(), hide_save_message(), draw_save_frame();

s32 save_menu_step(void)
{
    Vector black = {-256, -256, -256};
    Vector normal = {0, 0, 0};
    Vector dark = {-192, -192, -192};
    s32 i, chosen, error;
    u16 moved, pad, pressed;

    if (menu_frames & 3)
        return 0;
    moved = 0;
    pad = read_menu_pad();
    if (!((pad >> 12) & 1)) {
        moved = 1;
        menu_choice--;
    }
    if (!((pad >> 13) & 1)) {
        menu_choice++;
        moved++;
    }
    menu_choice &= 3;
    if (moved) {
        sound_play(0);
        for (i = 0; i <= 3; i++) {
            if (i == menu_choice)
                chosen = 1;
            else
                chosen = 0;
            draw_save_frame(i, chosen);
        }
        if (save_message_shown) {
            hide_save_message();
            save_message_shown = 0;
        }
    }
    pad = menu_pad_now;
    pressed = menu_pad_new;
    *((s16 *)(&save_pad_before)) = pad;
    if (save_message_shown) {
        if ((pressed & 0xF00) != 0xF00) {
            hide_save_message();
            save_message_shown = 0;
        }
    } else {
        if (!((pressed >> 8) & 1)) {
            sound_play(22);
            return 1;
        }
        if ((pressed & 0xE00) != 0xE00) {
            error = 0;
            if (!save_files[menu_choice].status) {
                *((u16 *)(&current_save)) = menu_choice;
                if (load_game()) {
                    show_save_message(1);
                    save_message_shown = 1;
                    error = 1;
                }
            } else if (save_files[menu_choice].status > 0) {
                *((u16 *)(&current_save)) = menu_choice;
                reset_save();
                if (save_game()) {
                    show_save_message(2);
                    save_message_shown = 1;
                    error++;
                }
            } else {
                show_save_message(0);
                save_message_shown = 1;
                error++;
            }
            if (!error) {
                sound_play(1);
                return 1;
            }
            sound_play(24);
            *((u16 *)(&current_save)) = (&menu_choice)[1];
        }
    }
    return 0;
}
