/* Tries src/input.c with a pad that isn't there: SDL makes one up. Build it like the port, with src/input.c only:
 *   cc -Iport/src port/tests/input.c port/src/input.c $(pkg-config --cflags --libs sdl3) */
#include "main.h"
#include "input.h"

Settings settings;
static int shaken, bad;

static bool SDLCALL shake(void *data, Uint16 low, Uint16 high)
{
    (void)data;
    shaken = low / 256 * 1000 + high / 256;
    return true;
}

static void check(const char *what, int is, int wanted)
{
    printf("%s %-34s %04X\n", is == wanted ? "ok " : "BAD", what, (unsigned)is);
    bad += is != wanted;
}

static void pump(int code_wanted, const char *what)
{
    SDL_Event e;
    int code = 0, pad;

    SDL_UpdateJoysticks();
    while (SDL_PollEvent(&e)) {
        input_event(&e);
        if (input_code(&e, &pad))
            code = input_code(&e, &pad);
    }
    if (what)
        check(what, code, code_wanted);
}

int main(void)
{
    SDL_VirtualJoystickDesc d;
    SDL_JoystickID id;
    SDL_Joystick *j;
    SDL_Event e;
    int i;

    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
        return printf("%s\n", SDL_GetError()), 1;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    d.naxes = SDL_GAMEPAD_AXIS_COUNT;
    d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.Rumble = shake;
    id = SDL_AttachVirtualJoystick(&d);
    input_defaults();
    pump(0, NULL);
    check("a pad", input_pad(), 1);
    j = SDL_GetJoystickFromID(id);
    for (i = 4; i < 6; i++)
        SDL_SetJoystickVirtualAxis(j, i, -32768);       /* triggers rest at the end */
    pump(0, NULL);
    check("nothing pressed", input_buttons(), 0);
    for (i = 0; i < 15; i++) {
        static const int wanted[15] = { 0x100, 0x200, 0x400, 0x20, 0, 0, 0x800, 0, 0, 0x40, 0x10, 0x1000, 0x2000, 0x4000, 0x8000 };
        char what[40];
        SDL_snprintf(what, sizeof what, "button %d", i);
        SDL_SetJoystickVirtualButton(j, i, true);
        pump(2000 + i, NULL);
        check(what, input_buttons(), wanted[i]);
        SDL_SetJoystickVirtualButton(j, i, false);
        pump(0, NULL);
    }
    SDL_SetJoystickVirtualAxis(j, 4, 32767);
    pump(2100 + 8, "left trigger's code");
    check("left trigger is L", input_buttons(), 0x8);
    SDL_SetJoystickVirtualAxis(j, 4, -32768);
    SDL_SetJoystickVirtualAxis(j, 0, -30000);
    pump(0, "the left stick can't be chosen");
    check("left stick left", input_buttons(), 0x4000);
    SDL_SetJoystickVirtualAxis(j, 0, 0);
    SDL_SetJoystickVirtualAxis(j, 2, 30000);
    pump(2100 + 4, "right stick's code");
    check("right stick: nothing", input_buttons(), 0);
    settings.right_stick = 1;
    check("right stick right is R", input_buttons(), 0x80);
    settings.right_stick = 2;
    check("Twin-Stick: right is Z", input_buttons(), 0x10);
    settings.right_stick = 0;
    input_bind(4, PAD_SLOT, 2104);
    check("bound to A", input_buttons(), 0x400);
    input_bind(5, PAD_SLOT, 2104);
    check("then to B instead", input_buttons(), 0x100);
    check("A has none now", bound[4][PAD_SLOT], 0);
    SDL_SetJoystickVirtualAxis(j, 2, 0);
    input_rumble(1, 0.5f, 100);
    check("rumble", shaken, 255127);
    SDL_zero(e);
    e.type = SDL_EVENT_MOUSE_WHEEL;
    e.wheel.y = 1;
    input_event(&e);
    input_bind(6, 1, 1100);
    pump(0, NULL);
    check("wheel up is C", input_buttons(), 0x200);
    SDL_Delay(120);
    check("and then no more", input_buttons(), 0);
    for (i = -3; i < 2300; i++)                 /* whatever is in settings.txt */
        input_bind(0, 0, i), input_buttons(), input_name(i);
    input_bind(0, 0, 0x7FFFFFFF);
    input_buttons();
    SDL_DetachVirtualJoystick(id);
    pump(0, NULL);
    check("pad gone", input_pad() + input_buttons(), 0);
    input_rumble(1, 1, 10);
    input_close();
    SDL_Quit();
    printf("%d bad\n", bad);
    return bad != 0;
}
