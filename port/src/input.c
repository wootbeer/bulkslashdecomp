/* Keys, mouse and pad. Each button of the Saturn's pad has two places for a key or a mouse button and one for the pad;
 * the left stick is always the direction keys too. */
#include "main.h"
#include "input.h"

enum { UP = 0x1000, DOWN = 0x2000, LEFT = 0x4000, RIGHT = 0x8000, START = 0x0800, A = 0x0400, B = 0x0100, C = 0x0200,
       X = 0x0040, Y = 0x0020, Z = 0x0010, L = 0x0008, R = 0x0080 };
/* codes: a key's scancode; from MOUSE on the mouse's buttons, then its wheel; the pad's buttons; its axes, two for each */
enum { MOUSE = 1000, WHEEL = 1100, PAD = 2000, AXIS = 2100, CODES = 2200 };
enum { STICK = 16000, TRIGGER = 12000, WHEEL_TIME = 80 };

static const u16 bits[BUTTONS] = { UP, DOWN, LEFT, RIGHT, A, B, C, X, Y, Z, L, R, START };
const char *const button_names[BUTTONS] = { "Up", "Down", "Left", "Right", "A", "B", "C", "X", "Y", "Z", "L", "R", "Start" };
const char *const button_keys[BUTTONS] = { "up", "down", "left", "right", "a", "b", "c", "x", "y", "z", "l", "r", "start" };
const char *const button_helps[BUTTONS] = { "Forward; plane: down", "Back; plane: up", "Steps aside", "Steps aside",
    "Robot or plane", "Attack; hold: charge", "Jump; plane: speed", "Calls your navigator", "Calls your navigator",
    "Calls your navigator", "Turns left", "Turns right", "Pause" };
static const int first_bound[BUTTONS][SLOTS] = {
    { SDL_SCANCODE_UP, 0, PAD + SDL_GAMEPAD_BUTTON_DPAD_UP },
    { SDL_SCANCODE_DOWN, 0, PAD + SDL_GAMEPAD_BUTTON_DPAD_DOWN },
    { SDL_SCANCODE_LEFT, 0, PAD + SDL_GAMEPAD_BUTTON_DPAD_LEFT },
    { SDL_SCANCODE_RIGHT, 0, PAD + SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
    { SDL_SCANCODE_Z, 0, PAD + SDL_GAMEPAD_BUTTON_WEST },
    { SDL_SCANCODE_X, 0, PAD + SDL_GAMEPAD_BUTTON_SOUTH },
    { SDL_SCANCODE_C, 0, PAD + SDL_GAMEPAD_BUTTON_EAST },
    { SDL_SCANCODE_A, 0, PAD + SDL_GAMEPAD_BUTTON_LEFT_SHOULDER },
    { SDL_SCANCODE_S, 0, PAD + SDL_GAMEPAD_BUTTON_NORTH },
    { SDL_SCANCODE_D, 0, PAD + SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
    { SDL_SCANCODE_Q, 0, AXIS + 2 * SDL_GAMEPAD_AXIS_LEFT_TRIGGER },
    { SDL_SCANCODE_W, 0, AXIS + 2 * SDL_GAMEPAD_AXIS_RIGHT_TRIGGER },
    { SDL_SCANCODE_RETURN, 0, PAD + SDL_GAMEPAD_BUTTON_START },
};
int bound[BUTTONS][SLOTS];
static SDL_Gamepad *gamepad;
static Uint64 wheel_until[4];           /* the wheel can't be held: a turn is a short press */

void input_defaults(void) { memcpy(bound, first_bound, sizeof bound); }

int input_pad(void) { return gamepad != NULL; }

void input_close(void)
{
    if (gamepad)
        SDL_CloseGamepad(gamepad);
    gamepad = NULL;
}

static int wheel_of(const SDL_Event *e)
{
    const float turned = e->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
    const float x = e->wheel.x * turned, y = e->wheel.y * turned;

    return y > 0 ? 0 : y < 0 ? 1 : x < 0 ? 2 : x > 0 ? 3 : -1;
}

void input_event(const SDL_Event *e)
{
    if (e->type == SDL_EVENT_GAMEPAD_ADDED && !gamepad)
        gamepad = SDL_OpenGamepad(e->gdevice.which);
    else if (e->type == SDL_EVENT_GAMEPAD_REMOVED && gamepad && e->gdevice.which == SDL_GetGamepadID(gamepad)) {
        int count = 0;
        SDL_JoystickID *others = SDL_GetGamepads(&count);
        input_close();
        if (count > 0)                  /* another one was there all the time */
            gamepad = SDL_OpenGamepad(others[0]);
        SDL_free(others);
    } else if (e->type == SDL_EVENT_MOUSE_WHEEL && wheel_of(e) >= 0)
        wheel_until[wheel_of(e)] = SDL_GetTicks() + WHEEL_TIME;
}

static int pressed(int code, const bool *keys, int key_count, SDL_MouseButtonFlags mouse)
{
    if (code <= 0)
        return 0;
    if (code < MOUSE)
        return code < key_count && keys[code];
    if (code < WHEEL)
        return code > MOUSE && code <= MOUSE + 32 && (mouse >> (code - MOUSE - 1) & 1);
    if (code < PAD)
        return code - WHEEL < 4 && SDL_GetTicks() < wheel_until[code - WHEEL];
    if (!gamepad || code >= CODES)
        return 0;
    if (code < AXIS)
        return code - PAD < SDL_GAMEPAD_BUTTON_COUNT && SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)(code - PAD));
    else {
        const int axis = (code - AXIS) / 2;
        const int v = axis < SDL_GAMEPAD_AXIS_COUNT ? SDL_GetGamepadAxis(gamepad, (SDL_GamepadAxis)axis) : 0;
        return (code & 1 ? -v : v) > (axis >= SDL_GAMEPAD_AXIS_LEFT_TRIGGER ? TRIGGER : STICK);
    }
}

u16 input_buttons(void)
{
    int count, i, k;
    const bool *keys = SDL_GetKeyboardState(&count);
    const SDL_MouseButtonFlags mouse = SDL_GetMouseFocus() ? SDL_GetMouseState(NULL, NULL) : 0;
    u16 all = 0;

    for (i = 0; i < BUTTONS; i++)
        for (k = 0; k < SLOTS; k++)
            if (pressed(bound[i][k], keys, count, mouse))
                all |= bits[i];
    if (gamepad) {
        const int x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        const int right_x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX);
        const int right_y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTY);
        all |= x < -STICK ? LEFT : x > STICK ? RIGHT : 0;
        all |= y < -STICK ? UP : y > STICK ? DOWN : 0;
        if (settings.right_stick == 1)
            all |= right_x < -STICK ? L : right_x > STICK ? R : 0;
        else if (settings.right_stick == 2) {   /* as Sega's Twin-Stick has it: layout D of the English version */
            all |= right_x < -STICK ? X : right_x > STICK ? Z : 0;
            all |= right_y < -STICK ? Y : right_y > STICK ? B : 0;
        }
    }
    return all;
}

int input_code(const SDL_Event *e, int *pad)
{
    *pad = e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
    if (e->type == SDL_EVENT_KEY_DOWN)
        return e->key.repeat ? 0 : (int)e->key.scancode;
    if (e->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
        return MOUSE + e->button.button;
    if (e->type == SDL_EVENT_MOUSE_WHEEL && wheel_of(e) >= 0)
        return WHEEL + wheel_of(e);
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
        return PAD + e->gbutton.button;
    if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && SDL_abs(e->gaxis.value) > 24000 && e->gaxis.axis > SDL_GAMEPAD_AXIS_LEFTY)
        return AXIS + 2 * e->gaxis.axis + (e->gaxis.value < 0);
    return 0;
}

void input_bind(int button, int slot, int code)
{
    int i, k;

    for (i = 0; i < BUTTONS; i++)
        for (k = 0; k < SLOTS; k++)
            if (code && bound[i][k] == code)
                bound[i][k] = 0;
    bound[button][slot] = code;
}

const char *input_name(int code)
{
    static const char *const mouse[] = { "?", "Mouse L", "Mouse M", "Mouse R" };
    static const char *const wheel[] = { "Wheel up", "Wheel dn", "Wheel l", "Wheel r" };
    static const char *const pad[] = { "South", "East", "West", "North", "Back", "Guide", "Start", "L stick", "R stick", "LB",
        "RB", "D up", "D down", "D left", "D right", "Misc", "Paddle 1", "Paddle 2", "Paddle 3", "Paddle 4", "Touchpad" };
    static const char *const axes[] = { "L right", "L left", "L down", "L up", "R right", "R left", "R down", "R up", "LT", "LT",
        "RT", "RT" };
    static const char *const labels[] = { NULL, "A", "B", "X", "Y", "Cross", "Circle", "Square", "Triangle" };
    static char text[9];

    if (code <= 0)
        return "-";
    if (code < MOUSE) {
        const char *n = SDL_GetScancodeName((SDL_Scancode)SDL_min(code, SDL_SCANCODE_COUNT - 1));
        const SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)code, SDL_KMOD_NONE, false);
        if (k > ' ' && k < 127)         /* what is printed on it, whatever the country */
            n = SDL_GetKeyName(k);
        SDL_snprintf(text, sizeof text, "%s", n && *n ? n : "?");
        return text;
    }
    if (code < WHEEL) {
        if (code - MOUSE < 4)
            return mouse[code - MOUSE];
        SDL_snprintf(text, sizeof text, "Mouse %d", code - MOUSE);
        return text;
    }
    if (code < PAD)
        return code - WHEEL < 4 ? wheel[code - WHEEL] : "?";
    if (code < AXIS) {
        const int b = code - PAD;
        const int label = gamepad && b < 4 ? (int)SDL_GetGamepadButtonLabel(gamepad, (SDL_GamepadButton)b) : 0;
        if (label > 0 && label < (int)SDL_arraysize(labels))
            return labels[label];
        return b < (int)SDL_arraysize(pad) ? pad[b] : "?";
    }
    return code - AXIS < (int)SDL_arraysize(axes) ? axes[code - AXIS] : "?";
}

/* Capitals, spaces and the like don't matter */
int same_word(const char *a, const char *b)
{
    for (;; a++, b++) {
        while (*a == ' ' || *a == '-' || *a == '_')
            a++;
        while (*b == ' ' || *b == '-' || *b == '_')
            b++;
        if (SDL_tolower((unsigned char)*a) != SDL_tolower((unsigned char)*b))
            return 0;
        if (!*a)
            return 1;
    }
}

int input_code_of(const char *name)
{
    int code;

    if (!*name || same_word(name, "none"))
        return 0;
    code = (int)SDL_GetScancodeFromName(name);
    if (code)
        return code;
    for (code = 1; code < CODES; code++) {
        if (code == SDL_SCANCODE_COUNT)
            code = MOUSE + 1;
        if (same_word(input_name(code), name))
            return code;
    }
    return -1;
}

void input_rumble(float low, float high, int milliseconds)
{
    if (gamepad)
        SDL_RumbleGamepad(gamepad, (Uint16)(SDL_clamp(low, 0.0f, 1.0f) * 65535), (Uint16)(SDL_clamp(high, 0.0f, 1.0f) * 65535),
                          (Uint32)milliseconds);
}
