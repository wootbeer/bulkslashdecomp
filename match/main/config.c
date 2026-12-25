#include "game.h"

/* The buttons, as bits of a pad */
#define PAD_B 0x0100
#define PAD_C 0x0200
#define PAD_A 0x0400
#define PAD_UP 0x1000
#define PAD_DOWN 0x2000
#define PAD_Z 0x0010
#define PAD_Y 0x0020
#define PAD_X 0x0040
#define PAD_L 0x0008
#define PAD_R 0x0080

extern u16 button_robot_left, button_robot_right, button_robot_turn_left, button_robot_turn_right;
extern u16 button_plane_left, button_plane_right, button_plane_turn_left, button_plane_turn_right;
extern u16 button_a, button_b, button_c, button_x, button_y, button_z;
extern u16 button_up_2, button_up, button_down_2, button_down;

/* Which way a stick turns: four of the options' layouts */
void set_buttons(u16 layout)
{
    typedef struct {
        u16 a, b, c, d, e, f, g, h;
    } Turns;
    Turns turns[4] = {
        { 0x4000, 0x8000, 0x0008, 0x0080, 0x0008, 0x0080, 0x4000, 0x8000 },
        { 0x4000, 0x8000, 0x0008, 0x0080, 0x4000, 0x8000, 0x0008, 0x0080 },
        { 0x0008, 0x0080, 0x4000, 0x8000, 0x4000, 0x8000, 0x0008, 0x0080 },
        { 0x0008, 0x0080, 0x4000, 0x8000, 0x0008, 0x0080, 0x4000, 0x8000 },
    };
    Turns *p;
    u16 buttons[8];

    buttons[0] = PAD_A;
    buttons[1] = PAD_B;
    buttons[2] = PAD_C;
    buttons[3] = PAD_X;
    buttons[4] = PAD_Y;
    buttons[5] = PAD_Z;
    buttons[6] = PAD_UP;
    buttons[7] = PAD_DOWN;
    p = &turns[layout & 3];
    button_robot_left = p->a;
    button_robot_right = p->b;
    button_robot_turn_left = p->c;
    button_robot_turn_right = p->d;
    button_plane_left = p->e;
    button_plane_right = p->f;
    button_plane_turn_left = p->g;
    button_plane_turn_right = p->h;
    button_a = buttons[0];
    button_b = buttons[1];
    button_c = buttons[2];
    button_x = buttons[3];
    button_y = buttons[4];
    button_z = buttons[5];
    button_up_2 = button_up = buttons[6];
    button_down_2 = button_down = buttons[7];
}
