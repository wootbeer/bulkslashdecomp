/* The player's settings: a menu over the picture (F1, or the pad's Back button), kept in settings.txt beside the saves */
#include <string.h>
#include "main.h"
#include "input.h"

const Settings as_on_the_saturn = { .sampling = 1, .volume = 10, .music_volume = 10, .effects_volume = 10, .voice_volume = 10 };
const Settings modern = { .shape = 5, .panels_out = 1, .sampling = 2, .smooth_motion = 1, .far_view = 1, .smooth_mesh = 1,
                          .glow = 1, .explosion_light = 1, .corners = 1, .water = 1, .calm_ground = 1, .speakers = 1, .clear = 1, .volume = 10, .music_volume = 10, .effects_volume = 10,
                          .voice_volume = 10, .more_effects = 1 };
Settings settings;

enum { WIDTH = 320, HEIGHT = 240 };
static const char *const off_on[] = { "Off", "On" };
static const char *const shapes[] = { "4:3", "16:10", "16:9", "21:9", "32:9", "The window's" };
static const char *const resolutions[] = { "The window's", "Saturn", "480 lines", "720 lines", "1080 lines", "1440 lines",
                                           "4K", "5K", "8K" };
static const char *const sizes[] = { "Off", "2 x 2", "3 x 3", "4 x 4" };
static const char *const views[] = { "Saturn", "Far", "Farthest" };
static const char *const places[] = { "Middle", "Sides" };
static const char *const strengths[] = { "Off", "Light", "Strong" };
static const char *const textures[] = { "Off", "Soft", "Drawn" };
static const char *const calm[] = { "Saturn", "Calm" };
static const char *const many[] = { "Two", "All" };
static const char *const darks[] = { "Off", "Light", "Medium", "Dark" };

enum { SCREEN, PICTURE, EFFECTS, SOUND, VOLUME, CONTROLS, ON_PAD, PAGES, NOWHERE };
static const char *const sticks[] = { "Off", "L and R", "Twin-Stick" };
static const char *const speakers[] = { "Stereo", "Automatic", "Headphones", "5.1", "7.1" };
static const char *const pages[] = { "SCREEN", "PICTURE", "EFFECTS", "SOUND", "VOLUME", "CONTROLS", "BUTTONS" };
typedef struct {
    int page;
    const char *name, *key, *help;
    int *value, low, high;
    const char *const *words;       /* or numbers */
} Line;
static const Line lines[] = {
    { SCREEN, "Picture shape", "shape", "Wider: more to see at the sides", &settings.shape, 0, 5, shapes },
    { SCREEN, "Panels", "panels_out", "Where they are in a wide picture", &settings.panels_out, 0, 1, places },
    { SCREEN, "Resolution", "resolution", "How finely all is drawn", &settings.resolution, 0, 8, resolutions },
    { SCREEN, "Smooth edges", "sampling", "Needs a fast card at 4K and up", &settings.sampling, 1, 4, sizes },
    { SCREEN, "Smooth motion", "smooth_motion", "As many pictures as your monitor", &settings.smooth_motion, 0, 1, off_on },
    { SCREEN, "View distance", "far_view", "How far away buildings show", &settings.far_view, 0, 2, views },
    { SCREEN, "Full screen", "full_screen", "Also F11", &settings.full_screen, 0, 1, off_on },
    { PICTURE, "Smooth textures", "smooth_textures", "Soft, or edges drawn anew", &settings.smooth_textures, 0, 2, textures },
    { PICTURE, "Sharper", "sharper", "Finer lines stand out more", &settings.sharper, 0, 2, strengths },
    { PICTURE, "TV colors", "tv_colors", "Deeper, as on a TV of 1997", &settings.tv_colors, 0, 1, off_on },
    { PICTURE, "Scan lines", "scan_lines", "Dark between a TV's lines", &settings.scan_lines, 0, 3, darks },
    { PICTURE, "Brightness", "brightness", "", &settings.brightness, -5, 5, NULL },
    { PICTURE, "Contrast", "contrast", "", &settings.contrast, -5, 5, NULL },
    { PICTURE, "Gamma", "gamma", "More: lighter in the middle", &settings.gamma, -5, 5, NULL },
    { PICTURE, "Saturation", "saturation", "How colorful it is", &settings.saturation, -5, 5, NULL },
    { EFFECTS, "Glow", "glow", "Explosions, shots and engines", &settings.glow, 0, 2, strengths },
    { EFFECTS, "Light of explosions", "explosion_light", "It falls on what is near", &settings.explosion_light, 0, 2, strengths },
    { EFFECTS, "Darker corners", "corners", "Where things stand or meet", &settings.corners, 0, 2, strengths },
    { EFFECTS, "Water mirrors", "water", "Sky and buildings, stages 1 and 6", &settings.water, 0, 2, strengths },
    { EFFECTS, "Shiny floors", "floors", "Stages 2, 5 and 7", &settings.floors, 0, 2, strengths },
    { EFFECTS, "Motion blur", "motion_blur", "Your machine stays sharp", &settings.motion_blur, 0, 2, strengths },
    { EFFECTS, "Distant ground", "calm_ground", "Calm: it flickers less", &settings.calm_ground, 0, 1, calm },
    { EFFECTS, "Smooth transparency", "smooth_mesh", "Instead of every second dot", &settings.smooth_mesh, 0, 1, off_on },
    { VOLUME, "Volume", "volume", "Of everything", &settings.volume, 0, 10, NULL },
    { VOLUME, "Music", "music_volume", "", &settings.music_volume, 0, 10, NULL },
    { VOLUME, "Effects", "effects_volume", "", &settings.effects_volume, 0, 10, NULL },
    { VOLUME, "Voices", "voice_volume", "The navigators", &settings.voice_volume, 0, 10, NULL },
    { SOUND, "Effects at once", "more_effects", "The Saturn's game plays only two", &settings.more_effects, 0, 1, many },
    { SOUND, "Speakers", "speakers", "All around: with all effects", &settings.speakers, 0, 4, speakers },
    { SOUND, "Echo", "echo", "Of streets, tunnels and halls", &settings.echo, 0, 2, strengths },
    { SOUND, "Deep bass", "bass", "Explosions and music", &settings.bass, 0, 2, strengths },
    { SOUND, "Clear sound", "clear", "Finer than the Saturn's chip", &settings.clear, 0, 1, off_on },
    { SOUND, "Night mode", "night", "Loud things quieter, others louder", &settings.night, 0, 1, off_on },
    { CONTROLS, "Rumble", "rumble", "Hits, explosions, heavy weapons", &settings.rumble, 0, 2, strengths },
    { CONTROLS, "Right stick", "right_stick", "Twin-Stick: for controller type D", &settings.right_stick, 0, 2, sticks },
    { NOWHERE, "", "window_width", "", &settings.window_width, 0, 16384, NULL },
    { NOWHERE, "", "window_height", "", &settings.window_height, 0, 16384, NULL },
};
enum { LINES = SDL_arraysize(lines), SATURN = 0, MODERN, BACK, LAST };
static int shown, page, line;       /* line 0: the page; then its lines; then the last three */
static int slot, asking;            /* on the page of the buttons: which of a button's places; what is pressed next goes there */
static SDL_Surface *picture;
static SDL_Renderer *pen;

static int lines_here(void)
{
    int i, n = 0;

    if (page == ON_PAD)
        return BUTTONS + 1;             /* and all as at first */
    for (i = 0; i < LINES; i++)
        n += lines[i].page == page;
    return n;
}

/* The line of the page that is chosen, or 0 */
static const Line *chosen(void)
{
    int i, n = 0;

    for (i = 0; i < LINES; i++)
        if (lines[i].page == page && ++n == line)
            return &lines[i];
    return NULL;
}

static void path_of(char *path, size_t size) { SDL_snprintf(path, size, "%ssettings.txt", save_folder()); }

void settings_set(const char *text)
{
    const char *p;
    int i;

    for (p = text; p && *p; p = SDL_strchr(p, '\n') ? SDL_strchr(p, '\n') + 1 : NULL) {
        for (i = 0; i < LINES; i++) {
            const size_t n = SDL_strlen(lines[i].key);
            if (!SDL_strncmp(p, lines[i].key, n) && p[n] == ' ')
                *lines[i].value = SDL_clamp(SDL_atoi(p + n), lines[i].low, lines[i].high);
        }
        for (i = 0; i < BUTTONS; i++) {     /* button_a 29 0 2002 */
            const size_t n = SDL_strlen(button_keys[i]);
            int b[SLOTS], k;
            if (!SDL_strncmp(p, "button_", 7) && !SDL_strncmp(p + 7, button_keys[i], n) && p[7 + n] == ' ' &&
                sscanf(p + 7 + n, "%d %d %d", &b[0], &b[1], &b[2]) == SLOTS)
                for (k = 0; k < SLOTS; k++)
                    bound[i][k] = b[k];
        }
    }
}

static int value_of(const Line *l, const char *text, int *value)
{
    char *end, word[40];
    long v;
    int i;

    for (i = 0; l->words && i <= l->high - l->low; i++) {
        SDL_snprintf(word, sizeof word, "%s lines", text);          /* 720 is 720 lines */
        if (same_word(text, l->words[i]) || same_word(word, l->words[i]) ||
            (same_word(text, "window") && !strcmp(l->words[i], "The window's"))) {
            *value = l->low + i;
            return 1;
        }
    }
    v = SDL_strtol(text, &end, 10);
    if (end == text || *end || v < l->low || v > l->high)
        return 0;
    *value = (int)v;
    return 1;
}

/* Z,Mouse 4,West: two keys or mouse buttons and one of the pad, in any order */
static void set_button(int button, const char *text)
{
    char name[64];
    int k, keys = 0, codes[SLOTS] = { 0 };

    while (*text) {
        const size_t n = strcspn(text + (*text == ','), ",") + (*text == ',');      /* a comma can be a key too */
        int code;
        SDL_strlcpy(name, text, SDL_min(n + 1, sizeof name));
        code = input_code_of(name);
        if (code < 0)
            fail("--button-%s: there is no key or button %s", button_keys[button], name);
        if (code >= 2000)
            codes[PAD_SLOT] = code;
        else if (code && keys < PAD_SLOT)
            codes[keys++] = code;
        text += n;
        text += *text == ',';
    }
    for (k = 0; k < SLOTS; k++)
        input_bind(button, k, codes[k]);
}

int settings_option(const char *name, const char *value)
{
    char words[400] = "";
    int i, k;

    for (i = 0; i < BUTTONS; i++)
        if (!SDL_strncasecmp(name, "button", 6) && same_word(name + 6, button_keys[i])) {
            set_button(i, value);
            return 2;
        }
    for (i = 0; i < LINES; i++) {
        const Line *l = &lines[i];
        if (l->page == NOWHERE || !same_word(name, l->key))
            continue;
        if (value_of(l, value, l->value))
            return 2;
        if (l->words == off_on) {       /* --full-screen alone */
            *l->value = 1;
            return 1;
        }
        for (k = 0; l->words && k <= l->high - l->low; k++)
            SDL_snprintf(words + SDL_strlen(words), sizeof words - SDL_strlen(words), "%s%s", k ? ", " : "", l->words[k]);
        if (!l->words)
            SDL_snprintf(words, sizeof words, "%d to %d", l->low, l->high);
        fail("--%s can't be \"%s\", only: %s", name, value, words);
    }
    return 0;
}

void settings_help(void)
{
    int i, k, last = -1;

    for (i = 0; i < LINES; i++) {
        const Line *l = &lines[i];
        char name[40], *c;
        if (l->page == NOWHERE)
            continue;
        if (l->page != last)
            printf("\n%s\n", pages[last = l->page]);
        SDL_strlcpy(name, l->key, sizeof name);
        for (c = name; *c; c++)
            if (*c == '_')
                *c = '-';
        printf("  --%-18s ", name);
        for (k = 0; l->words && k <= l->high - l->low; k++)
            printf("%s%s", k ? " | " : "", strcmp(l->words[k], "The window's") ? l->words[k] : "Window");
        if (!l->words)
            printf("%d to %d", l->low, l->high);
        printf("\n");
    }
    printf("\nBUTTONS: --button-NAME KEY,KEY,PAD   for example --button-a \"Z,Mouse 4,West\"; none: nothing\n  names:");
    for (i = 0; i < BUTTONS; i++)
        printf(" %s", button_keys[i]);
    printf("\n  mouse: Mouse L, Mouse M, Mouse R, Mouse 4, Mouse 5, Wheel up, Wheel dn\n"
           "  pad: South, East, West, North, LB, RB, LT, RT, Start, L stick, R stick, D up, D down, D left, D right,\n"
           "       R up, R down, R left, R right (the right stick), Paddle 1 to Paddle 4\n");
}

void settings_read(void)
{
    char path[1024], *text;

    settings = as_on_the_saturn;
    input_defaults();
    path_of(path, sizeof path);
    text = SDL_LoadFile(path, NULL);
    settings_set(text);
    SDL_free(text);
}

void settings_write(void)
{
    char path[1024], text[4096] = "";
    size_t n = 0;
    int i;

    for (i = 0; i < LINES; i++)
        n += (size_t)SDL_snprintf(text + n, sizeof text - n, "%s %d\n", lines[i].key, *lines[i].value);
    for (i = 0; i < BUTTONS; i++)
        n += (size_t)SDL_snprintf(text + n, sizeof text - n, "button_%s %d %d %d\n", button_keys[i], bound[i][0], bound[i][1],
                                  bound[i][2]);
    path_of(path, sizeof path);
    if (!SDL_SaveFile(path, text, n))
        fprintf(stderr, "bulkslash: the settings can't be kept: %s\n", SDL_GetError());
}

void settings_write_window(void)
{
    const Settings now = settings;
    int keys[BUTTONS][SLOTS];

    SDL_memcpy(keys, bound, sizeof keys);
    settings_read();
    settings.window_width = now.window_width;
    settings.window_height = now.window_height;
    settings.full_screen = now.full_screen;
    settings_write();
    settings = now;
    SDL_memcpy(bound, keys, sizeof keys);
}

int menu_shown(void) { return shown; }

void menu_open(void)
{
    shown = 1;
    line = asking = 0;
}

static void close(void)
{
    shown = 0;
    settings_write();
}

static void preset(const Settings *s)
{
    const Settings was = settings;

    settings = *s;
    settings.volume = was.volume;
    settings.music_volume = was.music_volume;
    settings.effects_volume = was.effects_volume;
    settings.voice_volume = was.voice_volume;
    settings.night = was.night;
    settings.rumble = was.rumble;
    settings.right_stick = was.right_stick;
    settings.full_screen = was.full_screen;
    settings.window_width = was.window_width;
    settings.window_height = was.window_height;
}

static void change(int by)
{
    const Line *l = chosen();

    if (!line)
        page = (page + by + PAGES) % PAGES;
    else if (page == ON_PAD)
        slot = (slot + by + SLOTS) % SLOTS;
    else if (l) {
        const int count = l->high - l->low + 1;
        *l->value = l->words ? l->low + (*l->value - l->low + by + count) % count : SDL_clamp(*l->value + by, l->low, l->high);
    }
}

static void press(void)
{
    const int last = line - lines_here() - 1;

    if (page == ON_PAD && line == BUTTONS + 1)
        input_defaults();
    else if (page == ON_PAD && line)
        asking = 1;
    else if (last < 0)
        change(1);
    else if (last == BACK)
        close();
    else
        preset(last == SATURN ? &as_on_the_saturn : &modern);
}

/* The key, mouse button or button of the pad that was asked for. Those of the menu itself stay what they are, and so do
 * F11 for the full screen and Escape, which here means: nothing. */
static int answer(const SDL_Event *e)
{
    int pad, code;

    if (e->type == SDL_EVENT_QUIT)
        return 0;
    if (e->type == SDL_EVENT_KEY_DOWN && (e->key.scancode == SDL_SCANCODE_ESCAPE || e->key.scancode == SDL_SCANCODE_F1)) {
        asking = 0;
        return 1;
    }
    code = input_code(e, &pad);
    if (!code || code == SDL_SCANCODE_F11 || pad != (slot == PAD_SLOT))
        return e->type == SDL_EVENT_KEY_DOWN && code != SDL_SCANCODE_F11;
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
        asking = 0;
        return 1;
    }
    input_bind(line - 1, slot, code);
    asking = 0;
    return 1;
}

int menu_event(const SDL_Event *e)
{
    const int count = 1 + lines_here() + (page == ON_PAD ? 0 : LAST);
    int up = 0, down = 0, left = 0, right = 0, yes = 0, no = 0, open = 0, clear = 0;

    if (shown && asking)
        return answer(e);

    if (e->type == SDL_EVENT_KEY_DOWN) {
        const SDL_Scancode k = e->key.scancode;
        open = k == SDL_SCANCODE_F1 && !e->key.repeat;
        up = k == SDL_SCANCODE_UP;
        down = k == SDL_SCANCODE_DOWN;
        left = k == SDL_SCANCODE_LEFT;
        right = k == SDL_SCANCODE_RIGHT;
        yes = (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_Z || k == SDL_SCANCODE_SPACE) && !e->key.repeat;
        no = k == SDL_SCANCODE_ESCAPE;
        clear = k == SDL_SCANCODE_DELETE || k == SDL_SCANCODE_BACKSPACE;
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        const int b = e->gbutton.button;
        open = b == SDL_GAMEPAD_BUTTON_BACK;
        up = b == SDL_GAMEPAD_BUTTON_DPAD_UP;
        down = b == SDL_GAMEPAD_BUTTON_DPAD_DOWN;
        left = b == SDL_GAMEPAD_BUTTON_DPAD_LEFT;
        right = b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
        yes = b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_START;
        no = b == SDL_GAMEPAD_BUTTON_EAST;
        clear = b == SDL_GAMEPAD_BUTTON_WEST;
    } else
        return 0;
    if (!shown) {
        if (open)
            menu_open();
        return open;
    }
    if (open || no)
        close();
    else if (up || down)
        line = (line + (up ? count - 1 : 1)) % count;
    else if (left || right)
        change(left ? -1 : 1);
    else if (yes)
        press();
    else if (clear && page == ON_PAD && line && line <= BUTTONS)
        input_bind(line - 1, slot, 0);
    return 1;
}

static void write(float x, float y, int bright, const char *text)
{
    SDL_SetRenderDrawColor(pen, 0, 0, 0, 255);
    SDL_RenderDebugText(pen, x + 1, y + 1, text);
    if (bright)
        SDL_SetRenderDrawColor(pen, 255, 220, 60, 255);
    else
        SDL_SetRenderDrawColor(pen, 200, 220, 240, 255);
    SDL_RenderDebugText(pen, x, y, text);
}

/* The page of the buttons fills the menu: it has no room for the last three lines */
static void write_buttons(void)
{
    static const char *const heads[SLOTS] = { "Key", "/ mouse", "Pad" };
    const int here = line - 1;
    int i, k;

    for (k = 0; k < SLOTS; k++)
        write((float)(100 + 68 * k), 60, 0, heads[k]);
    for (i = 0; i < BUTTONS; i++) {
        const float y = (float)(70 + 9 * i);
        write(40, y, i == here, button_names[i]);
        for (k = 0; k < SLOTS; k++) {
            const int at = i == here && k == slot;
            write((float)(100 + 68 * k), y, at, at && asking ? "press..." : input_name(bound[i][k]));
        }
    }
    write(40, 70 + 9 * BUTTONS, here == BUTTONS, "All as at first");
    write(30, (float)(line ? 70 + 9 * here : 48), 1, ">");
    write(36, 203, 0, !line ? "Left and right: another page" : here == BUTTONS ? "Enter: these buttons again"
        : asking ? slot == PAD_SLOT ? "A button of the pad, or Escape" : "Key, mouse, wheel, or Escape" : button_helps[here]);
}

SDL_Surface *menu_picture(void)
{
    static const char *const last[] = { "Everything as on the Saturn", "Everything modern", "Back to the game" };
    const SDL_FRect box = { 20, 24, WIDTH - 40, HEIGHT - 48 };
    const Line *here = chosen();
    char text[32];
    int i, n = 0;

    if (!pen) {
        picture = SDL_CreateSurface(WIDTH, HEIGHT, SDL_PIXELFORMAT_RGBA32);
        pen = picture ? SDL_CreateSoftwareRenderer(picture) : NULL;
        if (!pen)
            fail("No menu: %s", SDL_GetError());
    }
    SDL_SetRenderDrawBlendMode(pen, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(pen, 0, 0, 0, 0);
    SDL_RenderClear(pen);
    SDL_SetRenderDrawColor(pen, 8, 16, 48, 224);
    SDL_RenderFillRect(pen, &box);
    SDL_SetRenderDrawColor(pen, 120, 160, 220, 255);
    SDL_RenderRect(pen, &box);
    write(36, 32, 0, "BULK SLASH  SETTINGS");
    SDL_snprintf(text, sizeof text, "< %s >", pages[page]);
    write(40, 48, line == 0, text);
    SDL_snprintf(text, sizeof text, "%d of %d", page + 1, PAGES);
    write(216, 48, 0, text);
    if (page == ON_PAD) {
        write_buttons();
        SDL_RenderPresent(pen);
        return picture;
    }
    for (i = 0; i < LINES; i++) {
        const Line *l = &lines[i];
        const float y = (float)(62 + n * 11);
        if (l->page != page)
            continue;
        n++;
        write(40, y, n == line, l->name);
        SDL_snprintf(text, sizeof text, "%d", *l->value);
        write(200, y, n == line, l->words ? l->words[*l->value - l->low] : text);
    }
    for (i = 0; i < LAST; i++)
        write(40, (float)(160 + i * 11), n + 1 + i == line, last[i]);
    write(30, (float)(line == 0 ? 48 : line > n ? 160 + (line - n - 1) * 11 : 51 + line * 11), 1, ">");
    write(36, 200, 0, here ? here->help : line == 0 ? "Left and right: another page" : "");
    SDL_RenderPresent(pen);
    return picture;
}
