/* What the English patch 1.001 changed in the game's code: a fourth layout of the buttons, D, with the map on another
 * one, and room for it in the pad menu. The texts, their letters, the voices and the films are on its disc. */
#include "game.h"
#include "port.h"
#include "english.h"
#include "../gen/addresses.h"
#include "../gen/main.h"
#include "../gen/title.h"

enum { LAYOUT_D = 3 };

/* tables on its disc, in 1ST.BIN and TITLE.ALL */
#define RADAR_BUTTONS 0x06004DAAu               /* X, Y and Z, or R */
#define BUTTONS 0x06004DACu                     /* 8 words for each of two kinds: A B C X Y Z, up, down */
#define TURNS 0x06004DCCu                       /* 8 words for each layout: which buttons move and turn */
#define TEXT_PLACES 0x060283EAu                 /* for 20 texts: column, row */
#define TEXT_ORDERS 0x0602843Au                 /* 20 bytes for each layout: which text, or -1 */

/* the title program's variables */
#define MENU_FRAMES 0x06038FF0u
#define MENU_PAD_NEW 0x06038FF2u
#define MENU_CHOICE 0x06014F7Cu
#define PARTS 0x060367F0u
#define PAD_LINE_FIRST 0x06036760u
#define PAD_LINE_LENGTH 0x06036780u
#define TEXT_MAP 0x25E38000u

int english;

void english_look(void) { english = r16u(0x06004CD0u) == 0x2F86u; }     /* set_buttons starts there, not 40 bytes later */

u32 radar_buttons(void) { return english ? r16u(RADAR_BUTTONS) : 0x70u; }

/* The patch leaves the map on R when another layout is chosen after D; here it comes back to X, Y and Z */
u32 english_set_buttons(u32 layout)
{
    static const u32 moves[8] = { A_button_robot_left, A_button_robot_right, A_button_robot_turn_left,
        A_button_robot_turn_right, A_button_plane_left, A_button_plane_right, A_button_plane_turn_left,
        A_button_plane_turn_right };
    static const u32 buttons[8] = { A_button_a, A_button_b, A_button_c, A_button_x, A_button_y, A_button_z, A_button_up,
        A_button_down };
    const u32 from = BUTTONS + ((layout & 3) == LAYOUT_D ? 16 : 0);
    u32 i;

    for (i = 0; i < 8; i++) {
        w16u(buttons[i], r16u(from + 2 * i));
        w16u(moves[i], r16u(TURNS + (layout & 3) * 16 + 2 * i));
    }
    w16u(A_button_up_2, r16u(from + 12));
    w16u(A_button_down_2, r16u(from + 14));
    w16u(RADAR_BUTTONS, (layout & 3) == LAYOUT_D ? 0x80u : 0x70u);
    return 0;
}

/* The mark under the layout's letter; it is always the first part */
u32 english_part_pad_cursor(u32 number)
{
    static const u8 columns[4] = { 16, 0, 48, 64 };
    const u32 choice = r16u(MENU_CHOICE) & 3;

    (void)number;
    if (r32s(PARTS) > 0) {
        w32u(PARTS, r32u(PARTS) | 0x80808380u);
        w32u(PARTS + 8, 0);
        w32u(PARTS + 12, 0xFFFF0000u);
        w32u(PARTS + 16, (u32)(r32s(0x060FFC68u) >> 1) | 1);
    }
    w16u(PARTS + 144, choice);
    w16u(PARTS + 78, choice + 0x727);
    w16u(PARTS + 84, columns[choice] + 0x100u);
    return 0;
}

u32 english_draw_pad_menu(void)
{
    const u32 order = TEXT_ORDERS + (r16u(MENU_CHOICE) & 3) * 20;
    u32 i;

    for (i = 0; i < 20; i++) {
        const s32 text = r8s(order + i);
        const u32 column = r16u(TEXT_PLACES + 4 * i), row = r16u(TEXT_PLACES + 4 * i + 2);
        if (text >= 0)
            title_draw_text_cells(r16u(PAD_LINE_FIRST + 2 * (u32)text), TEXT_MAP + 2 * (column + 64 * row),
                                  (u32)r16s(PAD_LINE_LENGTH + 2 * (u32)text));
    }
    return 0;
}

/* Clears the texts; those of D stand a little farther right */
static void clear_texts(int d)
{
    u32 a;

    for (a = TEXT_MAP; a < TEXT_MAP + 0x1FFC; a += 4)
        w32u(a, 0x05FF05FFu);
    w16u(TEXT_PLACES + 4 * 4, d ? 14 : 13);
    w16u(TEXT_PLACES + 4 * 6, d ? 30 : 28);
    w16u(TEXT_PLACES + 4 * 14, d ? 14 : 13);
    w16u(TEXT_PLACES + 4 * 16, d ? 30 : 28);
}

static void play(u32 sound)
{
    effect_asked(sound, 0);
    main_sound_play(sound);
}

u32 english_pad_menu_step(void)
{
    u32 pad, choice;

    if (r16u(MENU_FRAMES) & 3)
        return 0;
    pad = title_read_menu_pad() & 0xFFFF;
    choice = r16u(MENU_CHOICE);
    if ((pad >> 14) != 3) {
        play(0);
        choice = (choice + (pad >> 15 ? 0u : 1u) - (pad >> 14 & 1 ? 0u : 1u)) & 3;
        w16u(MENU_CHOICE, choice);
    }
    w16u(A_VDP2_SCYIN0, choice == LAYOUT_D ? 256 : 0);          /* the picture of the pad has a second half for D */
    clear_texts(choice == LAYOUT_D);
    title_draw_pad_menu();
    if ((r16u(MENU_PAD_NEW) & 0xE00) != 0xE00) {
        w16u(A_pad_type, choice);
        play(1);
        return 1;
    }
    if (!(r16u(MENU_PAD_NEW) & 0x100)) {
        play(22);
        return 1;
    }
    return 0;
}
