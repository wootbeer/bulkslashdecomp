/* The program: finds the player's disc, opens the window, and starts the game's own main */
#include <setjmp.h>
#include <stdarg.h>
#include <stdlib.h>
#include "main.h"
#include <SDL3/SDL_main.h>
#include "../gen/addresses.h"

Settings settings = { 0, 0, NULL, 3 };

enum { RIGHT = 0x8000, LEFT = 0x4000, DOWN = 0x2000, UP = 0x1000, START = 0x0800, A = 0x0400, C = 0x0200, B = 0x0100,
       R = 0x0080, X = 0x0040, Y = 0x0020, Z = 0x0010, L = 0x0008 };

static SDL_Window *window;
static SDL_Gamepad *gamepad;
static char *folder;
static Uint64 next_frame;                   /* nanoseconds */
static int shown, last = -1, hurry;         /* hurry: without waiting */
static const char *script;                  /* FRAME:BUTTONS,... presses them for 4 frames, for tests */
static jmp_buf out;

#ifdef PILOT                                /* tests/pilot.c plays by itself */
extern int pilot_stage, pilot_hit, pilot_every;
extern const char *pilot_folder;
int pilot_frame(void);
u16 pilot_buttons(void);
#endif

void fail(const char *format, ...)
{
    char text[1024];
    va_list args;

    va_start(args, format);
    SDL_vsnprintf(text, sizeof text, format, args);
    va_end(args);
    fprintf(stderr, "bulkslash: %s\n", text);
    if (window)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Bulk Slash", text, window);
    exit(1);
}

const char *save_folder(void) { return folder ? folder : ""; }

void quit_game(void) { longjmp(out, 1); }

u32 host_call(u32 which, u32 a, u32 b, u32 c, u32 d)
{
    if (which == HOST_NOTHING)
        return 0;
    if (which == HOST_EXIT)
        quit_game();
    return backup_call(which - HOST_BUP_INIT, a, b, c, d);
}

/* ---- the pad ---- */

static u16 scripted(void)
{
    static const struct { char name; u16 bit; } names[] = { { 's', START }, { 'a', A }, { 'b', B }, { 'c', C },
        { 'x', X }, { 'y', Y }, { 'z', Z }, { 'l', L }, { 'r', R }, { '^', UP }, { 'v', DOWN }, { '<', LEFT }, { '>', RIGHT } };
    const char *p = script;
    u16 pressed = 0;

    while (p && *p) {
        char *end;
        const long from = strtol(p, &end, 10);
        long to = from + 4;
        size_t i;
        if (end == p)
            break;
        if (*end == '-')
            to = strtol(end + 1, &end, 10);
        for (p = *end ? end + 1 : end; *p && *p != ','; p++)
            for (i = 0; i < SDL_arraysize(names); i++)
                if (*p == names[i].name && shown >= from && shown < to)
                    pressed |= names[i].bit;
        if (*p)
            p++;
    }
    return pressed;
}

u16 pad_buttons(void)
{
    static const struct { SDL_Scancode key; u16 bit; } keys[] = {
        { SDL_SCANCODE_UP, UP }, { SDL_SCANCODE_DOWN, DOWN }, { SDL_SCANCODE_LEFT, LEFT }, { SDL_SCANCODE_RIGHT, RIGHT },
        { SDL_SCANCODE_RETURN, START }, { SDL_SCANCODE_Z, A }, { SDL_SCANCODE_X, B }, { SDL_SCANCODE_C, C },
        { SDL_SCANCODE_A, X }, { SDL_SCANCODE_S, Y }, { SDL_SCANCODE_D, Z }, { SDL_SCANCODE_Q, L }, { SDL_SCANCODE_W, R },
    };
    static const struct { SDL_GamepadButton button; u16 bit; } buttons[] = {
        { SDL_GAMEPAD_BUTTON_DPAD_UP, UP }, { SDL_GAMEPAD_BUTTON_DPAD_DOWN, DOWN }, { SDL_GAMEPAD_BUTTON_DPAD_LEFT, LEFT },
        { SDL_GAMEPAD_BUTTON_DPAD_RIGHT, RIGHT }, { SDL_GAMEPAD_BUTTON_START, START }, { SDL_GAMEPAD_BUTTON_WEST, A },
        { SDL_GAMEPAD_BUTTON_SOUTH, B }, { SDL_GAMEPAD_BUTTON_EAST, C }, { SDL_GAMEPAD_BUTTON_NORTH, Y },
        { SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, X }, { SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, Z },
    };
    const bool *down = SDL_GetKeyboardState(NULL);
    u16 pressed = scripted();
    size_t i;

#ifdef PILOT
    pressed |= pilot_buttons();
#endif
    for (i = 0; i < SDL_arraysize(keys); i++)
        if (down[keys[i].key])
            pressed |= keys[i].bit;
    if (gamepad) {
        const int x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        for (i = 0; i < SDL_arraysize(buttons); i++)
            if (SDL_GetGamepadButton(gamepad, buttons[i].button))
                pressed |= buttons[i].bit;
        pressed |= x < -16000 ? LEFT : x > 16000 ? RIGHT : 0;
        pressed |= y < -16000 ? UP : y > 16000 ? DOWN : 0;
        if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 12000)
            pressed |= L;
        if (SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000)
            pressed |= R;
    }
    return (u16)~pressed;
}

static void events(void)
{
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT)
            quit_game();
        if (e.type == SDL_EVENT_GAMEPAD_ADDED && !gamepad)
            gamepad = SDL_OpenGamepad(e.gdevice.which);
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED && gamepad && e.gdevice.which == SDL_GetGamepadID(gamepad)) {
            SDL_CloseGamepad(gamepad);
            gamepad = NULL;
        }
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && e.key.mod & SDL_KMOD_ALT)))
            SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
    }
}

/* ---- frames ---- */

static void time_goes_on(int blanks)
{
    Uint64 now;

    sound_frame(blanks);
    if (hurry)
        return;
    now = SDL_GetTicksNS();
    next_frame += (Uint64)blanks * 1001000000ull / 60;      /* 59.94 a second */
    if (next_frame + 100000000ull < now)                    /* far behind: don't rush after it */
        next_frame = now;
    if (next_frame > now)
        SDL_DelayPrecise(next_frame - now);
}

void frame_shown(int blanks)
{
    events();
#ifdef PILOT
    if (pilot_frame()) {
        char path[1024];
        SDL_snprintf(path, sizeof path, "%s/%06d.bmp", pilot_folder, shown);
        render_frame();
        render_save(path);
    }
#endif
    if (!hurry || shown == last || window)
        render_frame();
    if (shown++ == last) {
        if (settings.shot && !render_save(settings.shot))
            fail("%s can't be written", settings.shot);
        quit_game();
    }
    time_goes_on(blanks);
}

void wait_blank(void)
{
    events();
    time_goes_on(1);
}

static void load_main(void)
{
    static const u32 bios[] = { A_BIOS_SYS_SETSINT, A_BIOS_SYS_GETSINT, A_BIOS_SYS_SETUINT, A_BIOS_SYS_GETUINT,
        A_BIOS_SYS_CHGSYSCK, A_BIOS_SYS_CHGSCUIM, A_BIOS_SYS_SETSCUIM, A_BIOS_SYS_TASSEM, A_BIOS_SYS_CLRSEM };
    u8 d[2048];
    u32 i, s, where = 0x06004000u;

    for (i = 0; i < (u32)disc_file_count; i++)
        if (!strcmp(disc_files[i].name, "1ST.BIN"))
            for (s = 0; s * 2048 < disc_files[i].size; s++, where += 2048) {
                if (!disc_read(disc_files[i].first + s, d))
                    fail("The disc image is damaged");
                memcpy(at(where), d, 2048);
            }
    /* the BIOS's tables: interrupts and clocks are of no use here */
    for (i = 0; i < SDL_arraysize(bios); i++)
        w32u(bios[i], HOST_CALLS);
    w32u(A_BIOS_EXIT_TO_CDPLAYER, HOST_CALLS + HOST_EXIT * 4);
    w32u(A_BIOS_BUP_LIB_ADDRESS, HOST_CALLS + HOST_BUP_INIT * 4);
    w32u(A_BIOS_BUP_VECTOR_ADDRESS, HOST_CALLS + 0x800);
    for (i = 1; i < 11; i++)
        w32u(HOST_CALLS + 0x800 + i * 4, HOST_CALLS + (HOST_BUP_INIT + i) * 4);
}

int main(int count, char **args)
{
    const char *disc = NULL;
    char why[1200];
    int i, no_window = 0;

    for (i = 1; i < count; i++) {
        const char *a = args[i], *next = i + 1 < count ? args[i + 1] : "";
        if (!strcmp(a, "--smooth-mesh"))
            settings.smooth_mesh = 1;
        else if (!strcmp(a, "--no-window"))
            no_window = 1;
        else if (!strcmp(a, "--fast"))
            hurry = 1;
        else if (!strcmp(a, "--shot"))
            settings.shot = next, i++;
        else if (!strcmp(a, "--wav")) {
            if (!sound_record(next))
                fail("%s can't be written", next);
            i++;
        } else if (!strcmp(a, "--frames"))
            last = atoi(next), i++;
        else if (!strcmp(a, "--scale"))
            settings.scale = SDL_clamp(atoi(next), 1, 16), i++;
#ifdef PILOT
        else if (!strcmp(a, "--pilot"))
            pilot_stage = SDL_atoi(next) - 1, i++;
        else if (!strcmp(a, "--pilot-hit"))
            pilot_hit = SDL_atoi(next), i++;
        else if (!strcmp(a, "--pilot-every"))
            pilot_every = SDL_atoi(next), i++;
        else if (!strcmp(a, "--pilot-folder"))
            pilot_folder = next, i++;
#endif
        else if (!strcmp(a, "--keys"))
            script = next, i++;
        else if (a[0] == '-') {
            printf("bulkslash [--smooth-mesh] [--scale N] [--no-window] [--fast] [--frames N] [--shot FILE.bmp] [--wav FILE.wav]\n"
                   "          [--keys FRAME:sabcxyzlr^v<>,...] DISC.bin|.cue|.iso\n");
            return a[1] != 'h' && strcmp(a, "--help");
        } else
            disc = a;
    }
    if (!SDL_Init(no_window ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
        fail("SDL can't start: %s", SDL_GetError());
    if (no_window && !SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
            fail("SDL can't start: %s", SDL_GetError());
    }
    if (!disc)
        fail("Which disc? Drop the image of your Bulk Slash disc on this program, or name it: bulkslash DISC.cue");
    if (!disc_open(disc, why, sizeof why))
        fail("%s", why);
    folder = SDL_GetPrefPath(NULL, "Bulk Slash");
    if (!no_window) {
        window = SDL_CreateWindow("Bulk Slash", 320 * settings.scale, 240 * settings.scale,
                                  SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        if (!window)
            fail("No window: %s", SDL_GetError());
    }
    if (!render_init(window))
        fail("This needs a graphics card with Vulkan: %s", SDL_GetError());
    if (!no_window && !sound_open())
        fprintf(stderr, "bulkslash: no sound: %s\n", SDL_GetError());
    memory_init();
    load_main();
    if (!setjmp(out))
        call_at(A_main, 0, 0, 0, 0, 0, 0, 0, 0);
    sound_close();
    render_end();
    SDL_Quit();
    return 0;
}
