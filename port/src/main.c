/* The program: finds the player's disc, opens the window, and starts the game's own main */
#include <setjmp.h>
#include <stdarg.h>
#include <stdlib.h>
#include "main.h"
#include "input.h"
#include "english.h"
#include <SDL3/SDL_main.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "../gen/addresses.h"

enum { RIGHT = 0x8000, LEFT = 0x4000, DOWN = 0x2000, UP = 0x1000, START = 0x0800, A = 0x0400, C = 0x0200, B = 0x0100,
       R = 0x0080, X = 0x0040, Y = 0x0020, Z = 0x0010, L = 0x0008 };

static SDL_Window *window;
static const char *shot;                    /* a picture of the last frame is written here */
static int menu_at_end;
static int was_menu;                        /* the button that closed it is not for the game */
static float shot_part = 1;                 /* and it is only so far on the way from the frame before */
static char *folder;
static int no_window;
static Uint64 next_frame;                   /* nanoseconds */
static int shown, last = -1, hurry;         /* hurry: without waiting */
static const char *script;                  /* FRAME:BUTTONS,... presses them for 4 frames, for tests */
static jmp_buf out;

#ifdef PILOT                                /* tests/pilot.c plays by itself */
extern int pilot_stage, pilot_hit, pilot_every;
extern const char *pilot_folder;
static int hash_every, say_pictures;
int say_rumble;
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
    if (!no_window)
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
    u16 pressed = scripted() | input_buttons();

#ifdef PILOT
    pressed |= pilot_buttons();
#endif
    if (was_menu && pressed)
        return 0xFFFF;
    was_menu = 0;
    return (u16)~pressed;
}

static void events(void)
{
    SDL_Event e;

    while (SDL_PollEvent(&e)) {
        input_event(&e);
        if (menu_event(&e))
            continue;
        if (e.type == SDL_EVENT_QUIT) {
            if (window)
                settings_write_window();
            quit_game();
        }
        if (e.type == SDL_EVENT_WINDOW_RESIZED && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) {
            settings.window_width = e.window.data1;
            settings.window_height = e.window.data2;
        }
        if (e.type == SDL_EVENT_AUDIO_DEVICE_ADDED || e.type == SDL_EVENT_AUDIO_DEVICE_REMOVED ||
            e.type == SDL_EVENT_AUDIO_DEVICE_FORMAT_CHANGED)
            sound_devices();
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && e.key.mod & SDL_KMOD_ALT)))
            settings.full_screen ^= 1, settings_write_window();
    }
    if (window && settings.full_screen != ((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0)) {
        SDL_SetWindowFullscreen(window, settings.full_screen);
        SDL_SyncWindow(window);
        if (settings.full_screen != ((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0))
            settings.full_screen ^= 1;                  /* it can't be */
    }
    if (window && SDL_CursorVisible() == (settings.full_screen != 0))       /* the pointer is of no use there */
        settings.full_screen ? SDL_HideCursor() : SDL_ShowCursor();
}

/* ---- frames ---- */

/* When the next frame is due, after so many blanks: 59.94 a second */
static Uint64 due(int blanks)
{
    const Uint64 now = SDL_GetTicksNS();

    next_frame += (Uint64)blanks * 1001000000ull / 60;
    if (next_frame + 100000000ull < now)                    /* far behind: don't rush after it */
        next_frame = now;
    return next_frame;
}

static void wait_until(Uint64 time)
{
    const Uint64 now = SDL_GetTicksNS();

    if (time > now)
        SDL_DelayPrecise(time - now);
}

/* How long the monitor shows a picture */
static Uint64 refresh_time(void)
{
    const SDL_DisplayMode *mode = window ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window)) : NULL;
    const float rate = mode && mode->refresh_rate > 20 ? mode->refresh_rate : 60;

    return (Uint64)(1e9f / rate);
}

/* Shows a frame for as long as it lasts, moving from the one before to it */
static void show_moving(int blanks)
{
    static Uint64 clock;                    /* when the picture is seen; steadier than the time render_frame returns */
    const Uint64 length = (Uint64)blanks * 1001000000ull / 60, refresh = refresh_time(), end = due(blanks), start = end - length;
    const Uint64 even = (length + refresh / 2) / refresh;       /* so many pictures for each frame, if that comes out */
    const int comes_out = SDL_abs((int)(length - even * refresh)) < (int)(length / 25);
    Uint64 now = SDL_GetTicksNS(), till, count = 0;
    float part;

    do {
        const Uint64 began = now;
        clock += refresh;
        if (clock > now + refresh || clock + refresh < now)
            clock = now;
        else
            clock += (Uint64)((Sint64)(now - clock) / 8);
        till = clock + refresh;             /* it is seen until then */
        part = till + refresh / 8 >= end ? 1 : till <= start ? 0 : (float)(till - start) / (float)length;
        if (comes_out)
            part = ++count < even ? (float)count / (float)even : 1;
#ifdef PILOT
        if (say_pictures)
            printf("picture of frame %d at %.3f, %.2f ms\n", shown, part, (double)SDL_GetTicksNS() / 1e6);
#endif
        render_frame(part);
        now = SDL_GetTicksNS();
        if (now < began + refresh / 2)      /* nothing waits for the monitor */
            wait_until(SDL_min(began + refresh, end));
        now = SDL_GetTicksNS();
    } while (now + refresh / 2 < end);
}

/* The menu stops the game */
static void menu(void)
{
    if (!menu_shown())
        return;
    sound_pause(1);
    while (menu_shown()) {
        const Uint64 end = SDL_GetTicksNS() + 16000000;
        wide_frame();
        render_frame(1);
        wait_until(end);
        events();
    }
    sound_pause(0);
    next_frame = SDL_GetTicksNS();
    was_menu = 1;
}

void frame_shown(int blanks)
{
    render_new();
    rumble_frame();
    events();
    menu();
#ifdef PILOT
    if (pilot_frame()) {
        char path[1024];
        SDL_snprintf(path, sizeof path, "%s/%06d.bmp", pilot_folder, shown);
        render_frame(1);
        render_save(path);
    }
#endif
#ifdef PILOT
    if (hash_every && shown % hash_every == 0) {            /* is the game the same with other settings? */
        u32 h = 2166136261u, a;
        for (a = 0x06022000u; a < 0x06094000u; a += 4)
            h = (h ^ r32u(a)) * 16777619u;
        printf("hash %d %08X\n", shown, (unsigned)h);
    }
#endif
    if (shown == last) {
        if (menu_at_end)
            menu_open();
        render_frame(shot_part);
        if (shot && !render_save(shot))
            fail("%s can't be written", shot);
        quit_game();
    }
    shown++;
    sound_frame(blanks);
    if (hurry) {
        if (window)
            render_frame(1);
    } else if (settings.smooth_motion && !motion_cut())
        show_moving(blanks);
    else {
        render_frame(1);
        wait_until(due(blanks));
    }
}

void wait_blank(void)
{
    events();
    sound_frame(1);
    if (!hurry)
        wait_until(due(1));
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
    english_look();
    /* the BIOS's tables: interrupts and clocks are of no use here */
    for (i = 0; i < SDL_arraysize(bios); i++)
        w32u(bios[i], HOST_CALLS);
    w32u(A_BIOS_EXIT_TO_CDPLAYER, HOST_CALLS + HOST_EXIT * 4);
    w32u(A_BIOS_BUP_LIB_ADDRESS, HOST_CALLS + HOST_BUP_INIT * 4);
    w32u(A_BIOS_BUP_VECTOR_ADDRESS, HOST_CALLS + 0x800);
    for (i = 1; i < 11; i++)
        w32u(HOST_CALLS + 0x800 + i * 4, HOST_CALLS + (HOST_BUP_INIT + i) * 4);
}

/* ---- which disc ---- */

/* The folder of the program, or NULL */
static const char *program_folder(void) { return SDL_GetBasePath(); }

static int can_write(const char *in)
{
    char path[2100];
    int ok;

    SDL_snprintf(path, sizeof path, "%stry.tmp", in);
    ok = SDL_SaveFile(path, "", 0);
    if (ok)
        SDL_RemovePath(path);
    return ok;
}

/* Saves and settings are in the folder data beside the program, so that all can be moved together. Where nothing can be
 * written there, they are where the system wants them. What an older version kept there is copied once. */
static void find_folder(const char *wanted)
{
    const char *here = program_folder();
    char path[2048], from[2100], to[2100], *old;
    SDL_PathInfo info;
    char **names;
    int i, count = 0;

    if (wanted) {
        const size_t n = SDL_strlen(wanted);
        SDL_CreateDirectory(wanted);
        SDL_asprintf(&folder, "%s%s", wanted, n && (wanted[n - 1] == '/' || wanted[n - 1] == '\\') ? "" : "/");
        if (!can_write(folder))
            fail("Nothing can be written in %s", wanted);
        return;
    }
    SDL_snprintf(path, sizeof path, "%sdata/", here ? here : "");
    if (here && SDL_GetPathInfo(path, NULL) && can_write(path)) {
        folder = SDL_strdup(path);
        return;
    }
    if (!here || !SDL_CreateDirectory(path) || !can_write(path)) {
        folder = SDL_GetPrefPath(NULL, "Bulk Slash");
        return;
    }
    folder = SDL_strdup(path);
    old = SDL_GetPrefPath(NULL, "Bulk Slash");
    names = old ? SDL_GlobDirectory(old, "*", 0, &count) : NULL;
    for (i = 0; i < count; i++) {
        SDL_snprintf(from, sizeof from, "%s%s", old, names[i]);
        SDL_snprintf(to, sizeof to, "%s%s", folder, names[i]);
        if (SDL_GetPathInfo(from, &info) && info.type == SDL_PATHTYPE_FILE)
            SDL_CopyFile(from, to);
    }
    SDL_free(names);
    SDL_free(old);
}

/* An image that lies beside the program */
static int disc_beside(char *path, size_t size)
{
    static const char *const kinds[] = { "*.chd", "*.cue", "*.iso", "*.bin" };
    const char *here = program_folder();
    char why[1200];
    int i, k, count, found = 0;

    for (k = 0; here && !found && k < (int)SDL_arraysize(kinds); k++) {
        char **names = SDL_GlobDirectory(here, kinds[k], SDL_GLOB_CASEINSENSITIVE, &count);
        for (i = 0; names && !found && i < count; i++) {
            if (SDL_strpbrk(names[i], "/\\"))           /* not in its folders */
                continue;
            SDL_snprintf(path, size, "%s%s", here, names[i]);
            found = disc_open(path, why, sizeof why);
        }
        SDL_free(names);
    }
    return found;
}

/* Beside the program or below it, only the way from there is kept: a USB stick has another letter elsewhere */
static void keep_disc(const char *kept, const char *disc)
{
    const int whole = disc[0] == '/' || disc[0] == '\\' || (disc[0] && disc[1] == ':');
    const char *here = program_folder();
    const size_t n = here ? SDL_strlen(here) : 0;
    char *from = whole ? NULL : SDL_GetCurrentDirectory();
    char all[4096];

    SDL_snprintf(all, sizeof all, "%s%s", from ? from : "", disc);
    disc = n && !SDL_strncmp(all, here, n) ? all + n : all;
    SDL_SaveFile(kept, disc, SDL_strlen(disc));
    SDL_free(from);
}

static void disc_kept(char *path, size_t size) { SDL_snprintf(path, size, "%sdisc.txt", save_folder()); }

static void SDLCALL disc_chosen(void *to, const char *const *files, int filter)
{
    static char path[4096];                             /* to: SDL_AtomicInt: 1 a disc, 2 none, 3 it can't ask */

    (void)filter;
    if (files && files[0])
        SDL_strlcpy(path, files[0], sizeof path);
    else
        path[0] = 0;
    SDL_SetPointerProperty(SDL_GetGlobalProperties(), "bulkslash.disc", path);
    SDL_SetAtomicInt(to, !files ? 3 : files[0] ? 1 : 2);
}

/* The system's own window for choosing a file; NULL: none was */
static const char *ask_for_disc(void)
{
    static const SDL_DialogFileFilter kinds[] = { { "Disc images", "chd;cue;iso;bin" }, { "All files", "*" } };
    SDL_AtomicInt answer;
    int a;

    SDL_SetAtomicInt(&answer, 0);
    SDL_ShowOpenFileDialog(disc_chosen, &answer, NULL, kinds, SDL_arraysize(kinds), NULL, false);
    while (!(a = SDL_GetAtomicInt(&answer))) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    if (a == 3)
        fail("Which disc? Name the image of your Bulk Slash disc: bulkslash DISC.chd");
    return a == 1 ? SDL_GetPointerProperty(SDL_GetGlobalProperties(), "bulkslash.disc", NULL) : NULL;
}

/* The one that is named, or that of the last time; else the player is asked, until it is right. 0: they don't want to */
static int find_disc(const char *disc)
{
    char path[1024], why[1200], *before = NULL;

    disc_kept(path, sizeof path);
    if (!disc && !no_window) {
        char there[4096];
        int found;
        before = SDL_LoadFile(path, NULL);
        SDL_snprintf(there, sizeof there, "%s%s", before && (before[0] == '/' || before[0] == '\\' || (before[0] &&
                     before[1] == ':')) ? "" : program_folder() ? program_folder() : "", before ? before : "");
        found = before && *before && disc_open(there, why, sizeof why);
        SDL_free(before);
        if (found)
            return 1;
        if (disc_beside(there, sizeof there)) {
            keep_disc(path, there);
            return 1;
        }
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Bulk Slash", "Please choose the image of your Bulk Slash disc: "
            "Japanese or English, .chd, .cue, .iso or .bin.\n\nIt is remembered. To change it later, drop another one on "
            "this program.", NULL);
        disc = ask_for_disc();
        if (!disc)
            return 0;
        while (!disc_open(disc, why, sizeof why)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Bulk Slash", why, NULL);
            disc = ask_for_disc();
            if (!disc)
                return 0;
        }
    } else if (!disc)
        fail("Which disc? bulkslash DISC.chd");
    else if (!disc_open(disc, why, sizeof why))
        fail("%s", why);
    if (!no_window)
        keep_disc(path, disc);
    return 1;
}

static void help(void)
{
    printf("bulkslash [OPTIONS] [DISC.chd|.cue|.iso|.bin]\n\n"
           "  --original | --modern  everything as on the Saturn, or everything modern; options after it change it further\n"
           "  --size 1280x720        the window's size; --scale N: so many times the Saturn's\n"
           "  --data FOLDER          where saves and settings are, instead of the folder data beside the program\n"
           "  --help\n\n"
           "These are the lines of the settings (F1), only for this time. Closing that menu keeps them.\n");
    settings_help();
    printf("\nFor tests: [--no-window] [--fast] [--frames N] [--shot FILE.bmp] [--part 0.5] [--menu] [--wav FILE.wav]\n"
           "           [--keys FRAME:sabcxyzlr^v<>,...] [--set 'NAME VALUE']\n");
    fflush(stdout);
}

int main(int count, char **args)
{
    const char *disc = NULL, *data = NULL;
    int i, scale = 3, original = 0, wide = 0, high = 0, sized = 0;

#ifdef _WIN32
    if (!GetStdHandle(STD_OUTPUT_HANDLE) && AttachConsole(ATTACH_PARENT_PROCESS)) {     /* started from a command line */
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif
    for (i = 1; i < count; i++) {
        no_window |= !strcmp(args[i], "--no-window");
        original |= !strcmp(args[i], "--original");
        if (!strcmp(args[i], "--help") || !strcmp(args[i], "-h")) {
            help();
            return 0;
        }
        if (!strcmp(args[i], "--data")) {
            data = args[i + 1];
            if (!data)
                fail("--data: which folder?");
        }
    }
    find_folder(data);
    settings_read();
    if (no_window || original)
        settings = as_on_the_saturn;
    for (i = 1; i < count; i++) {
        const char *a = args[i], *next = i + 1 < count ? args[i + 1] : "";
        if (!strcmp(a, "--no-window") || !strcmp(a, "--original"))
            continue;
        else if (!strcmp(a, "--modern"))
            settings = modern;
        else if (!strcmp(a, "--data"))
            i++;
        else if (!strcmp(a, "--set"))
            settings_set(next), i++;
        else if (!strcmp(a, "--menu"))
            menu_at_end = 1;
        else if (!strcmp(a, "--part"))
            shot_part = (float)SDL_atof(next), i++;
        else if (!strcmp(a, "--fast"))
            hurry = 1;
        else if (!strcmp(a, "--shot"))
            shot = next, i++;
        else if (!strcmp(a, "--wav")) {
            if (!sound_record(next))
                fail("%s can't be written", next);
            i++;
        } else if (!strcmp(a, "--frames"))
            last = atoi(next), i++;
        else if (!strcmp(a, "--size")) {                    /* 1280x720 */
            wide = SDL_atoi(next);
            high = SDL_strchr(next, 'x') ? SDL_atoi(SDL_strchr(next, 'x') + 1) : 0;
            i++;
        } else if (!strcmp(a, "--scale"))
            scale = SDL_clamp(atoi(next), 1, 16), sized = 1, i++;
#ifdef PILOT
        else if (!strcmp(a, "--pilot"))
            pilot_stage = SDL_atoi(next) - 1, i++;
        else if (!strcmp(a, "--pilot-hit"))
            pilot_hit = SDL_atoi(next), i++;
        else if (!strcmp(a, "--pilot-every"))
            pilot_every = SDL_atoi(next), i++;
        else if (!strcmp(a, "--say-pictures"))
            say_pictures = 1;
        else if (!strcmp(a, "--say-rumble"))
            say_rumble = 1;
        else if (!strcmp(a, "--hash"))
            hash_every = SDL_atoi(next), i++;
        else if (!strcmp(a, "--pilot-folder"))
            pilot_folder = next, i++;
#endif
        else if (!strcmp(a, "--keys"))
            script = next, i++;
        else if (a[0] == '-') {
            const int used = a[1] == '-' ? settings_option(a + 2, next) : 0;
            if (!used)
                fail("There is no option %s. --help lists them", a);
            i += used - 1;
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
    if (!find_disc(disc)) {
        SDL_Quit();
        return 0;
    }
    if (!no_window && !wide && !sized) {                     /* as it was left */
        wide = settings.window_width;
        high = settings.window_height;
    }
    if (wide < 64 || high < 64) {
        wide = settings.shape ? 240 * scale * 16 / 9 : 320 * scale;
        high = 240 * scale;
    }
    if (!no_window) {
        window = SDL_CreateWindow("Bulk Slash   F1: settings", wide, high, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        SDL_SetWindowMinimumSize(window, 160, 120);
        if (!window)
            fail("No window: %s", SDL_GetError());
    }
    if (!render_init(window, wide, high))
        fail("This needs a graphics card with Vulkan: %s", SDL_GetError());
    if (!no_window && !sound_open())
        fprintf(stderr, "bulkslash: no sound: %s\n", SDL_GetError());
    memory_init();
    load_main();
    if (!setjmp(out))
        call_at(A_main, 0, 0, 0, 0, 0, 0, 0, 0);
    sound_close();
    render_end();
    input_close();
    SDL_Quit();
    return 0;
}
