/* The program: finds the player's disc, opens the window, and starts the game's own main */
#include <stdarg.h>
#include <stdlib.h>
#include "main.h"
#ifdef RENDERER_GLES
#include "gles/handheld.h"
#endif
#include "phone.h"
#include "input.h"
#include "touch.h"
#include "english.h"
#include "state.h"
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
static float shot_part = 1;                 /* and it is only so far on the way from the frame before */
static int menu_at_end;
static int was_menu;                        /* the button that closed it is not for the game */
static char *folder;
static int no_window;
static Uint64 next_frame;                   /* nanoseconds */
static int shown, last = -1, hurry;         /* hurry: without waiting */
static const char *script;                  /* FRAME:BUTTONS,... presses them for 4 frames, for tests */

#ifdef PILOT                                /* tests/pilot.c plays by itself */
extern int pilot_stage, pilot_hit, pilot_every;
extern const char *pilot_folder;
static int halves_from;                     /* --halves N: all pictures of smooth motion from that frame on */
static int bench;                           /* --bench N: draws each frame of the stage, waits for the card, says every N how long that took */
static int hash_every, say_pictures, restart_at = -1;   /* --restart-at N: once, and the frames are counted from 0 again */
static const char *states_script;           /* --states s1000:0,l1400:1,... saves and loads at those frames, one after the other */
int say_rumble;
int pilot_frame(void);
u16 pilot_buttons(void);
#endif

static SDL_IOStream *log_file;
static char other_text[1024], fail_text[1024];
static SDL_AtomicInt other_failed;
static int started;                         /* the game's main has run */
static int starting = 1;                    /* the game doesn't run yet */

void log_line(const char *format, ...)
{
    char text[1100], line[1130];                            /* no memory is asked for: after a crash there may be none */
    va_list args;

    if (!log_file)
        return;
    va_start(args, format);
    SDL_vsnprintf(text, sizeof text, format, args);
    va_end(args);
    SDL_snprintf(line, sizeof line, "%6d ms  %s\r\n", (int)SDL_GetTicks(), text);
    SDL_WriteIO(log_file, line, SDL_strlen(line));
    SDL_FlushIO(log_file);
}

static void fail_now(int number)
{
    (void)number;
    fprintf(stderr, "bulkslash: %s\n", fail_text);
    log_line("failed: %s", fail_text);
    if (!no_window)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Bulk Slash", fail_text, window);
#if PHONE
    fflush(NULL);
    _Exit(1);                               /* Android's own threads still draw: they would crash in exit() */
#endif
    exit(1);
}

void fail(const char *format, ...)
{
    char text[1024];
    va_list args;

    va_start(args, format);
    SDL_vsnprintf(text, sizeof text, format, args);
    va_end(args);
    if (!SDL_IsMainThread()) {              /* the window's thread says it: see events() */
        SDL_strlcpy(other_text, text, sizeof other_text);
        SDL_SetAtomicInt(&other_failed, 1);
        for (;;)
            SDL_Delay(1000);
    }
    SDL_strlcpy(fail_text, text, sizeof fail_text);
    state_host(fail_now, 0);
    exit(1);
}

const char *save_folder(void) { return folder ? folder : ""; }

void quit_game(void) { state_leave(LEFT_QUIT); }
static void restart_game(void) { state_leave(LEFT_RESTART); }

static u32 asked[4], answer;                /* of the saves: Android looks for files with Java */
static void backup_work(int number) { answer = backup_call((u32)number, asked[0], asked[1], asked[2], asked[3]); }

u32 host_call(u32 which, u32 a, u32 b, u32 c, u32 d)
{
    if (which == HOST_NOTHING)
        return 0;
    if (which == HOST_EXIT)
        quit_game();
    asked[0] = a, asked[1] = b, asked[2] = c, asked[3] = d;
    state_host(backup_work, (int)(which - HOST_BUP_INIT));
    return answer;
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

int frame_number(void) { return shown; }

u16 pad_buttons(void)
{
    static u16 not_yet;
    static Uint64 closed;
    u16 pressed = scripted() | input_buttons(play_state());

#ifdef PILOT
    pressed |= pilot_buttons();
#endif
    pressed |= mouse_buttons(play_state(), pressed);
    if (was_menu) {
        was_menu = 0;
        not_yet = pressed;
        closed = SDL_GetTicks();
    }
    not_yet &= pressed;                     /* each until it is let go. The others work: a stick may be held, or a pad say so */
    if (!not_yet)
        closed = 0;
    else if (closed && SDL_GetTicks() - closed > 2000) {
        closed = 0;
        input_log_held(not_yet);
    }
    pressed &= (u16)~not_yet;
    return (u16)~pressed;
}

void events(void)
{
    static Uint64 before;
    const Uint64 now = SDL_GetTicks();
    SDL_Event e;

    if (before && now - before > 1000)
        log_line("the window didn't answer for %d ms, frame %d", (int)(now - before), shown);
    before = now;
    if (SDL_GetAtomicInt(&other_failed))
        fail("%s", other_text);
#if PHONE
    phone_events();
    if (shown == 120)
        phone_driver_works();
#endif

    while (SDL_PollEvent(&e)) {
        input_event(&e);
        if (!starting && touch_event(&e))
            continue;
        if (!starting && menu_event(&e))
            continue;
        mouse_moved(&e);
        if (e.type == SDL_EVENT_QUIT) {
            if (window)
                menu_shown() ? settings_write() : settings_write_window();
            if (starting)
                _Exit(0);                   /* the graphics driver may still be at work */
            quit_game();
        }
        if (PHONE && e.type == SDL_EVENT_DID_ENTER_FOREGROUND && !starting && !menu_shown())
            menu_open(0);                    /* the game waits until the player is ready again */
        if (!PHONE && e.type == SDL_EVENT_WINDOW_RESIZED && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) {
            settings.window_width = e.window.data1;
            settings.window_height = e.window.data2;
        }
        if (e.type == SDL_EVENT_AUDIO_DEVICE_ADDED || e.type == SDL_EVENT_AUDIO_DEVICE_REMOVED ||
            e.type == SDL_EVENT_AUDIO_DEVICE_FORMAT_CHANGED)
            sound_devices();
        if (!PHONE && e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && e.key.mod & SDL_KMOD_ALT)))
            settings.full_screen ^= 1, settings_write_window();
    }
    if (!PHONE && window && settings.full_screen != ((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0)) {
        SDL_SetWindowFullscreen(window, settings.full_screen);
        SDL_SyncWindow(window);
        if (settings.full_screen != ((SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0))
            settings.full_screen ^= 1;                  /* it can't be */
    }
    if (window)
        mouse_capture(window);
    if (window && SDL_CursorVisible() == (settings.full_screen && !menu_shown()))       /* it is of use only in the menu */
        settings.full_screen && !menu_shown() ? SDL_HideCursor() : SDL_ShowCursor();
}

/* ---- frames ---- */

/* When the next frame is due, after so many blanks: 59.94 a second. On a handheld as many as its panel shows, 60, and a frame
 * begins just after the panel began with a picture: then each is seen for as long */
static Uint64 due(int blanks)
{
    const Uint64 now = SDL_GetTicksNS();
#ifdef RENDERER_GLES
    enum { BLANK = 1000000000 / 60, AFTER = 1500000, AT_ONCE = 250000 };
    Uint64 ago;

    if (window && !hurry && panel_blank(&ago)) {
        Sint64 off;
        next_frame += (Uint64)blanks * BLANK;
        off = ((Sint64)(next_frame - (now - ago)) - AFTER) % BLANK;     /* how much later than wanted */
        if (off > BLANK / 2)
            off -= BLANK;
        else if (off < -BLANK / 2)
            off += BLANK;
        next_frame = (Uint64)((Sint64)next_frame - SDL_clamp(off, -AT_ONCE, AT_ONCE));
    } else
#endif
    next_frame += (Uint64)blanks * 1001000000ull / 60;
    if (next_frame + 250000000ull < now)                    /* far behind: don't rush after it */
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

/* A picture for as long as the monitor shows it. Where nothing waits for the monitor, or it isn't as fast as it says, a
 * steady clock does */
static int blanks_now;                      /* how many the frame lasts */
static int turns = 1;                       /* of the monitor, for each picture: pace.c */

static void show_at(float part)
{
    static Uint64 tick;
    const Uint64 refresh = refresh_time() * (Uint64)turns;
    Uint64 now;

#ifdef PILOT
    if (say_pictures)
        printf("picture of frame %d at %.3f, %.2f ms\n", shown, part, (double)SDL_GetTicksNS() / 1e6);
#endif
    movie_at(part * (float)blanks_now);
    render_frame(part);
    if (turns == 2 && render_waits())       /* the monitor keeps the pace. For more turns the clock does: the card would wait for */
        render_stay();                      /* all of them before it begins with the next picture, and show far fewer */
    now = SDL_GetTicksNS();
    tick += refresh;
    if (tick > now + refresh * 2 || tick + refresh * 4 < now)      /* a little late: it catches up */
        tick = now;
    else if (now + (turns > 2 || !render_waits() ? 0 : refresh / 4) < tick)
        wait_until(tick);
    else
        tick = (Uint64)((Sint64)tick + (Sint64)(now - tick) / 16);
}

static Uint64 one_picture(void)
{
    const Uint64 refresh = refresh_time();

    turns = pace_turns(refresh);
    return refresh * (Uint64)turns;
}

/* Shows a frame for as long as it lasts, moving from the one before to it. The clock doesn't follow short hold-ups of the
 * system: waiting pictures hide those, and things would jump. */
static void show_moving(int blanks)
{
    static Sint64 off;                      /* how late it is, as a rule */
    static Uint64 took;                     /* one picture, on average */
    static int slow;
    static Uint64 clock;                    /* when the picture is seen; steadier than the time render_frame returns */
    const Uint64 length = (Uint64)blanks * 1001000000ull / 60, refresh = one_picture(), end = due(blanks), start = end - length;
    const int even = (int)((length + refresh / 2) / refresh);   /* so many pictures for each frame, if that comes out */
    Uint64 now = SDL_GetTicksNS();
    int i, count = even;

    blanks_now = blanks;
    slow = took > refresh * (slow ? 11 : 13) / 10;
    if (slow) {                             /* the card can't do as many: each shows things where they are just then */
        do {
            const Uint64 from = now;
            show_at(now <= start ? 0 : now >= end ? 1 : (float)(now - start) / (float)length);
            now = SDL_GetTicksNS();
            took = (took * 7 + SDL_min(now - from, length * 4)) / 8;
        } while (now < end);
        clock = now;
        return;
    }
    if (even && SDL_abs((int)(length - (Uint64)even * refresh)) < (int)(length / 200)) {
        /* The monitor sets the pace then: always as many, unless the time is off by most of a picture */
        const Sint64 late = (Sint64)(now + (Uint64)even * refresh - end);
        off = SDL_abs(late) > (Sint64)refresh * 4 ? late : off + (late - off) / 8;
        if (off > (Sint64)refresh * 3 / 4 && even > 1)
            count--, off -= (Sint64)refresh;
        else if (off < -(Sint64)refresh * 3 / 4)
            count++, off += (Sint64)refresh;
        for (i = 1; i <= count; i++)
            show_at((float)i / (float)count);
        took = (took * 7 + SDL_min((SDL_GetTicksNS() - now) / (Uint64)count, length * 4)) / 8;
        now = SDL_GetTicksNS();
        next_frame = now > end + refresh * 2 ? end : (Uint64)((Sint64)end + SDL_clamp((Sint64)(now - end), -(Sint64)refresh, (Sint64)refresh) / 8);
        return;
    }
    do {
        const Uint64 from = now;
        clock += refresh;
        if (clock > now + refresh * 4 || clock + refresh * 4 < now)
            clock = now;
        else
            clock = (Uint64)((Sint64)clock + (Sint64)(now - clock) / 16);
        show_at(clock <= start ? 0 : clock >= end ? 1 : (float)(clock - start) / (float)length);
        now = SDL_GetTicksNS();
        took = (took * 7 + SDL_min(now - from, length * 4)) / 8;
    } while (clock + refresh < end);
}

/* The card is too slow: some frames aren't shown, so that the game keeps its speed */
static int leave_out(int blanks)
{
    enum { MOST = 8 };
    static int left_out;

    if (hurry || shown < 2 || SDL_GetTicksNS() < next_frame + (Uint64)blanks * 1001000000ull / 60 || left_out == MOST) {
        left_out = 0;
        return 0;
    }
    left_out++;
    due(blanks);
    return 1;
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
#if PHONE
        phone_test_step();
#endif
        render_frame(1);
        wait_until(end);
        events();
    }
    sound_pause(0);
    next_frame = SDL_GetTicksNS();
    was_menu = 1;
    pace_rest(1);
    perf_on();
    perf_pause();
    if (menu_quits()) {
        if (window)
            settings_write_window();
        quit_game();
    }
    if (menu_restarts())
        restart_game();
}

/* The sound of a frame is made on another thread while the pictures of it are shown: the game stands still then, so nothing
 * that either looks at changes. With --fast and in tests it is made in turn */
static SDL_Thread *sound_thread;
static SDL_Semaphore *sound_asked, *sound_made;
static int sound_blanks, sound_going;       /* sound_blanks: 0 ends it */
static Uint64 sound_took;

static int SDLCALL make_sound(void *data)
{
    (void)data;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_HIGH);
    for (;;) {
        Uint64 from;
        SDL_WaitSemaphore(sound_asked);
        if (!sound_blanks)
            return 0;
        from = SDL_GetTicksNS();
        sound_frame(sound_blanks);
        sound_took = SDL_GetTicksNS() - from;
        SDL_SignalSemaphore(sound_made);
    }
}

static void sound_begin(int blanks)
{
    if (!sound_thread && !hurry && SDL_GetNumLogicalCPUCores() > 1) {
        sound_asked = SDL_CreateSemaphore(0);
        sound_made = SDL_CreateSemaphore(0);
        sound_thread = sound_asked && sound_made ? SDL_CreateThread(make_sound, "sound", NULL) : NULL;
    }
    if (sound_thread) {
        sound_blanks = blanks;
        sound_going = 1;
        SDL_SignalSemaphore(sound_asked);
    } else {
        const Uint64 from = SDL_GetTicksNS();
        sound_frame(blanks);
        perf_add(TIME_SOUND, from);
    }
}

static void sound_wait(void)
{
    if (!sound_going)
        return;
    while (!SDL_WaitSemaphoreTimeout(sound_made, 100))
        if (SDL_GetAtomicInt(&other_failed))
            fail("%s", other_text);
    sound_going = 0;
    perf_add(TIME_SOUND, SDL_GetTicksNS() - sound_took);
}

static void sound_end(void)
{
    if (!sound_thread)
        return;
    sound_wait();
    sound_blanks = 0;
    SDL_SignalSemaphore(sound_asked);
    SDL_WaitThread(sound_thread, NULL);
    sound_thread = NULL;
}

static Uint64 game_from;                    /* since when the game itself works, without what it waited */

#ifdef PILOT
static void scripted_state(void)
{
    char *end;
    const char *p = states_script;

    if (!p || !*p || SDL_strtol(p + 1, &end, 10) != shown || *end != ':')
        return;
    state_ask(*p == 's', (int)SDL_strtol(end + 1, &end, 10));
    states_script = *end ? end + 1 : end;
}
#endif

static void frame_begins(void)
{
    if (game_from)
        perf_add(TIME_GAME, game_from);
    else
        perf_pause();
    rumble_frame();                         /* before a cheat fills the energy up */
    cheats_frame();
    render_new();
    events();
#ifdef PILOT
    scripted_state();
#endif
}

static void frame_goes_on(int blanks)
{
#ifdef PILOT
    if (halves_from && shown >= halves_from) {              /* each frame, and the picture half of the way to it */
        char path[1024];
        int half;
        for (half = 0; half < 2; half++) {
            SDL_snprintf(path, sizeof path, "%s/%06d.bmp", pilot_folder, shown * 2 + half);
            render_frame(half ? 1 : 0.5f);
            render_save(path);
        }
    }
    if (bench && stage_number >= 0) {
        static double sum, most;
        static int count;
        const Uint64 from = SDL_GetTicksNS();
        double ms;
        render_frame(1);
        render_save(NULL);
        ms = (double)(SDL_GetTicksNS() - from) / 1e6;
        sum += ms;
        most = SDL_max(most, ms);
        if (++count == bench) {
            printf("bench frame %d stage %d: %.2f ms on average, %.2f at most, %d polygons\n", shown, stage_number + 1, sum / count, most, quad_count);
            fflush(stdout);
            sum = most = count = 0;
        }
    }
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
#ifdef PILOT
    if (SDL_getenv("PILOT_NAVIGATOR") && stage_number >= 0 && r16s(A_navigator) < 0)     /* with her comes the arrow to the target */
        w16s(A_navigator, 0);
    if (SDL_getenv("PILOT_WEAPON") && stage_number >= 0) {      /* its name and its bar */
        w16u(stage_place(PLAYER) + 0x9A, (u32)SDL_atoi(SDL_getenv("PILOT_WEAPON")));
        w16u(stage_place(PLAYER) + 0xA0, 500);
    }
#endif
#ifdef PILOT
    if (shown == restart_at) {
        restart_at = -1;
        shown = 0;
        restart_game();
    }
#endif
    movie_begin();
    movie_at(0);
    if (shown == last) {
        if (menu_at_end)
            menu_open(0);
        render_frame(shot_part);
        if (shot && !render_save(shot))
            fail("%s can't be written", shot);
        quit_game();
    }
    shown++;
    sound_begin(blanks);
    if (hurry) {
        if (window)
            render_frame(1);
    } else if (leave_out(blanks)) {
        ;
    } else if ((settings.smooth_motion && !motion_cut()) || movie_moves())
        show_moving(blanks);
    else {
        render_frame(1);
        if (stage_number >= 0)
            pace_turns(2 * 1001000000ull / 60);     /* a picture has all of a frame's time */
        wait_until(due(blanks));
    }
    sound_wait();
    perf_frame(blanks);
    events();                               /* what is pressed now, not what was before those pictures */
    game_from = SDL_GetTicksNS();
}

static int frame_blanks;                    /* the game's frame takes so many of the Saturn's 60 pictures a second */

static void frame_work(int number)
{
    (void)number;
    frame_begins();
    for (menu(); state_point(); menu()) {   /* after loading it is another frame */
#ifdef PILOT
        printf("state: %s\n", state_said());
#endif
        menu_after_state();
    }
    frame_goes_on(frame_blanks);
}

void frame_shown(int blanks)
{
    frame_blanks = blanks;
    state_host(frame_work, 0);
}

void main_state(void)
{
    KEEP(shown), KEEP(frame_blanks);
    if (!state_loads())
        return;
    next_frame = SDL_GetTicksNS();
    game_from = 0;
    pace_rest(1);
    perf_pause();
}

static void blank_work(int number)
{
    const Uint64 from = SDL_GetTicksNS();

    (void)number;
    events();
    if (!hurry && movie_moves()) {          /* a film goes on between the game's own frames */
        movie_begin();
        sound_begin(1);
        render_again(1);
        show_moving(1);
        render_again(0);
        sound_wait();
    } else {
        sound_frame(1);
        if (!hurry)
            wait_until(due(1));
    }
    game_from += SDL_GetTicksNS() - from;
}

void wait_blank(void) { state_host(blank_work, 0); }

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

/* Everything as if the program had just started, but for the window, the settings and the saves */
static void forget_all(void)
{
    log_line("the game starts again");
    game_from = 0;
    sound_forget();
    movie_forget();
    gfs_forget();
    motion_forget();
    sgl_forget();
    far_forget();
    wide_forget();
    cheats_forget();
    sh2_forget();
    memory_forget();
    load_main();
}

static void start_game(void)
{
    if (started)
        forget_all();
    started = 1;
    call_at(A_main, 0, 0, 0, 0, 0, 0, 0, 0);
}

/* ---- which disc ---- */

/* The folder of the program, or NULL */
static const char *program_folder(void) { return PHONE ? NULL : SDL_GetBasePath(); }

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
    static char path[32768];                            /* to: SDL_AtomicInt: 1 a disc, 2 none, 3 it can't ask */
    int i;

    (void)filter;
    path[0] = 0;
    for (i = 0; files && files[i]; i++) {               /* a line each: only a phone gives more than one */
        SDL_strlcat(path, i ? "\n" : "", sizeof path);
        SDL_strlcat(path, files[i], sizeof path);
    }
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
    SDL_ShowOpenFileDialog(disc_chosen, &answer, NULL, PHONE ? NULL : kinds, PHONE ? 0 : SDL_arraysize(kinds), NULL, PHONE);
    while (!(a = SDL_GetAtomicInt(&answer))) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    if (a == 3)
        fail("No window for choosing a file can be opened here.\n\nPut the image of your Bulk Slash disc (.chd, .cue, .iso or .bin) "
             "in the folder of this program and start it again.\n\n%s", program_folder() ? program_folder() : "");
#if PHONE
    if (a == 1) {
        const char *disc = phone_disc(SDL_GetPointerProperty(SDL_GetGlobalProperties(), "bulkslash.disc", NULL));
        return disc ? disc : "";
    }
#endif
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
#if PHONE
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Bulk Slash", "Please choose the image of your Bulk Slash disc, "
            "Japanese or English: a .chd, or a .cue and all of its .bin files together (press long to choose several).\n\n"
            "It is copied into the app. To change it later: settings, page Android.", NULL);
#else
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Bulk Slash", "Please choose the image of your Bulk Slash disc: "
            "Japanese or English, best a .chd or .cue. With an .iso or a single .bin the title and the ending have no music.\n\nIt is remembered. To change it later, drop another one on "
            "this program.", NULL);
#endif
#if PHONE
        phone_driver_pauses();              /* the driver isn't to blame if the player leaves now */
#endif
        disc = ask_for_disc();
        if (!disc)
            return 0;
        while (!*disc || !disc_open(disc, why, sizeof why)) {
            if (!*disc)
                SDL_strlcpy(why, SDL_GetError(), sizeof why);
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
    printf("Bulk Slash " BULKSLASH_VERSION "\n\nbulkslash [OPTIONS] [DISC.chd|.cue|.iso|.bin]\n\n"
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
    int i, scale = 3, original = 0, wide = 0, high = 0, sized = 0, steered;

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
    steered = settings.mouse;
    if (no_window || original)
        settings_all(&as_on_the_saturn);
    if (PHONE)
        settings.full_screen = 1;
    for (i = 1; i < count; i++) {
        const char *a = args[i], *next = i + 1 < count ? args[i + 1] : "";
        if (!strcmp(a, "--no-window") || !strcmp(a, "--original"))
            continue;
        else if (!strcmp(a, "--modern"))
            settings_all(&modern);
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
        else if (!strcmp(a, "--restart-at"))
            restart_at = SDL_atoi(next), i++;
        else if (!strcmp(a, "--states"))
            states_script = next, i++;
        else if (!strcmp(a, "--bench"))
            bench = SDL_max(SDL_atoi(next), 1), i++;
        else if (!strcmp(a, "--hash"))
            hash_every = SDL_atoi(next), i++;
        else if (!strcmp(a, "--pilot-folder"))
            pilot_folder = next, i++;
        else if (!strcmp(a, "--halves"))
            halves_from = SDL_atoi(next), i++;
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
    settings_given();
    if (settings.mouse && !steered)
        input_mouse_buttons();
    SDL_SetAppMetadata("Bulk Slash", BULKSLASH_VERSION, "bulkslash");
    if (!SDL_Init(no_window ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
        fail("SDL can't start: %s", SDL_GetError());
    if (no_window && !SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
            fail("SDL can't start: %s", SDL_GetError());
    }
    if (!no_window) {
        char path[2100], before[2100];
        SDL_snprintf(path, sizeof path, "%slog.txt", save_folder());
        SDL_snprintf(before, sizeof before, "%sbefore-log.txt", save_folder());
        SDL_RenamePath(path, before);                       /* the last run's, if there is one */
        log_file = SDL_IOFromFile(path, "wb");
        crash_begin();
        log_line("Bulk Slash " BULKSLASH_VERSION ", %s, SDL %d, %d processors, video %s", SDL_GetPlatform(), SDL_GetVersion(), SDL_GetNumLogicalCPUCores(),
                 SDL_GetCurrentVideoDriver());
    }
#if PHONE
    phone_driver_load();
#endif
    if (!render_start())
        fail("This needs a graphics card with Vulkan.\n\nA newer driver from the card's maker may help"
#ifdef __linux__
             ", or the package of Vulkan drivers (mesa-vulkan-drivers, vulkan-radeon, vulkan-intel, nvidia-utils)"
#endif
             ".\n\n%s", SDL_GetError());
    log_line("graphics card found");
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
        SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");       /* touch.c and the menu take the fingers themselves */
        SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#ifdef RENDERER_GLES
        window = window_on_display(wide, high);
#else
        window = SDL_CreateWindow("Bulk Slash   F1: settings", wide, high, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                  (PHONE ? SDL_WINDOW_FULLSCREEN : 0));
#endif
        SDL_SetWindowMinimumSize(window, 160, 120);
        if (!window)
            fail("No window: %s", SDL_GetError());
    }
#if PHONE
    phone_driver_device();
#endif
    log_line("window %d x %d", wide, high);
    if (!render_init(window, wide, high))
        fail("The window can't be drawn to: %s", SDL_GetError());
    log_line("shaders ready");
#ifdef RENDERER_GLES
    if (window && !hurry) {                     /* all of it before the first sound: reading beside the game takes the time that this needs */
        disc_read_ahead();
        render_loading(0);
        render_prepare();
        while (disc_ahead() < 1) {
            render_loading(disc_ahead());
            events();
        }
        render_loading(1);
        log_line("all is read");
    }
#endif
    if (!no_window && !sound_open())
        fprintf(stderr, "bulkslash: no sound: %s\n", SDL_GetError());
    memory_init();
    load_main();
    disc_read_ahead();
    log_line("the %s game starts", english ? "English" : "Japanese");
    starting = 0;
#ifdef RENDERER_GLES
    if (window)
        back_begin();
#endif
    touch_begin(window);
    while (state_run(start_game) == LEFT_RESTART)
        ;
    sound_end();
    movie_forget();
    sound_close();
    disc_close();
    render_end();
#if PHONE
    phone_end();
#endif
    input_close();
    if (log_file)
        SDL_CloseIO(log_file);
    SDL_Quit();
    return 0;
}
