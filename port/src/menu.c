/* The player's settings: a menu over the picture (F1, or the pad's Back button), kept in settings.txt beside the saves */
#include "main.h"

const Settings as_on_the_saturn = { 0, 0, 0, 1, 0, 0, 0, 10, 0 }, modern = { 1, 1, 1, 2, 0, 1, 1, 10, 0 };
Settings settings;

enum { WIDTH = 320, HEIGHT = 240 };
static const char *const off_on[] = { "Off", "On" };
static const char *const sizes[] = { "Off", "2 x 2", "3 x 3", "4 x 4" };
static const char *const views[] = { "Saturn", "Far", "Farthest" };
static const char *const places[] = { "Middle", "Sides" };

typedef struct {
    const char *name, *key, *help;
    int *value, low, high;
    const char *const *words;       /* or numbers */
} Line;
static const Line lines[] = {
    { "Wide picture", "wide", "Stages fill the window", &settings.wide, 0, 1, off_on },
    { "Panels", "panels_out", "Where a wide picture has them", &settings.panels_out, 0, 1, places },
    { "Smooth motion", "smooth_motion", "As many pictures as your monitor", &settings.smooth_motion, 0, 1, off_on },
    { "Smooth edges", "sampling", "Higher needs a faster card", &settings.sampling, 1, 4, sizes },
    { "Smooth textures", "smooth_textures", "Softer, or square dots", &settings.smooth_textures, 0, 1, off_on },
    { "Smooth transparency", "smooth_mesh", "Instead of every second dot", &settings.smooth_mesh, 0, 1, off_on },
    { "View distance", "far_view", "How far away buildings show", &settings.far_view, 0, 2, views },
    { "Volume", "volume", "", &settings.volume, 0, 10, NULL },
    { "Full screen", "full_screen", "Also F11", &settings.full_screen, 0, 1, off_on },
};
enum { LINES = SDL_arraysize(lines), SATURN = LINES, MODERN, BACK, ALL_LINES };
static int shown, line;
static SDL_Surface *picture;
static SDL_Renderer *pen;

static void path_of(char *path, size_t size) { SDL_snprintf(path, size, "%ssettings.txt", save_folder()); }

void settings_set(const char *text)
{
    const char *p;
    int i;

    for (p = text; p && *p; p = SDL_strchr(p, '\n') ? SDL_strchr(p, '\n') + 1 : NULL)
        for (i = 0; i < LINES; i++) {
            const size_t n = SDL_strlen(lines[i].key);
            if (!SDL_strncmp(p, lines[i].key, n) && p[n] == ' ')
                *lines[i].value = SDL_clamp(SDL_atoi(p + n), lines[i].low, lines[i].high);
        }
}

void settings_read(void)
{
    char path[1024], *text;

    settings = as_on_the_saturn;
    path_of(path, sizeof path);
    text = SDL_LoadFile(path, NULL);
    settings_set(text);
    SDL_free(text);
}

void settings_write(void)
{
    char path[1024], text[1024] = "";
    size_t n = 0;
    int i;

    for (i = 0; i < LINES; i++)
        n += (size_t)SDL_snprintf(text + n, sizeof text - n, "%s %d\n", lines[i].key, *lines[i].value);
    path_of(path, sizeof path);
    if (!SDL_SaveFile(path, text, n))
        fprintf(stderr, "bulkslash: the settings can't be kept: %s\n", SDL_GetError());
}

int menu_shown(void) { return shown; }

void menu_open(void)
{
    shown = 1;
    line = 0;
}

static void close(void)
{
    shown = 0;
    settings_write();
}

static void preset(const Settings *s)
{
    const int volume = settings.volume, full_screen = settings.full_screen;

    settings = *s;
    settings.volume = volume;
    settings.full_screen = full_screen;
}

static void change(int by)
{
    const Line *l = &lines[line];
    const int count = l->high - l->low + 1;

    if (line < LINES)
        *l->value = l->words ? l->low + (*l->value - l->low + by + count) % count : SDL_clamp(*l->value + by, l->low, l->high);
}

static void press(void)
{
    if (line < LINES)
        change(1);
    else if (line == BACK)
        close();
    else
        preset(line == SATURN ? &as_on_the_saturn : &modern);
}

int menu_event(const SDL_Event *e)
{
    int up = 0, down = 0, left = 0, right = 0, yes = 0, no = 0, open = 0;

    if (e->type == SDL_EVENT_KEY_DOWN) {
        const SDL_Scancode k = e->key.scancode;
        open = k == SDL_SCANCODE_F1 && !e->key.repeat;
        up = k == SDL_SCANCODE_UP;
        down = k == SDL_SCANCODE_DOWN;
        left = k == SDL_SCANCODE_LEFT;
        right = k == SDL_SCANCODE_RIGHT;
        yes = (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_Z || k == SDL_SCANCODE_SPACE) && !e->key.repeat;
        no = k == SDL_SCANCODE_ESCAPE;
    } else if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        const int b = e->gbutton.button;
        open = b == SDL_GAMEPAD_BUTTON_BACK;
        up = b == SDL_GAMEPAD_BUTTON_DPAD_UP;
        down = b == SDL_GAMEPAD_BUTTON_DPAD_DOWN;
        left = b == SDL_GAMEPAD_BUTTON_DPAD_LEFT;
        right = b == SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
        yes = b == SDL_GAMEPAD_BUTTON_SOUTH || b == SDL_GAMEPAD_BUTTON_START;
        no = b == SDL_GAMEPAD_BUTTON_EAST;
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
        line = (line + (up ? ALL_LINES - 1 : 1)) % ALL_LINES;
    else if (left || right)
        change(left ? -1 : 1);
    else if (yes)
        press();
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

SDL_Surface *menu_picture(void)
{
    static const char *const last[] = { "Everything as on the Saturn", "Everything modern", "Back to the game" };
    const SDL_FRect box = { 24, 24, WIDTH - 48, HEIGHT - 48 };
    int i;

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
    write(36, 34, 0, "BULK SLASH  SETTINGS");
    for (i = 0; i < ALL_LINES; i++) {
        const float y = (float)(50 + i * 11 + (i >= LINES ? 6 : 0));
        char number[16];
        if (i == line)
            write(30, y, 1, ">");
        write(40, y, i == line, i < LINES ? lines[i].name : last[i - LINES]);
        if (i < LINES) {
            SDL_snprintf(number, sizeof number, "%d", *lines[i].value);
            write(216, y, i == line, lines[i].words ? lines[i].words[*lines[i].value - lines[i].low] : number);
        }
    }
    write(36, 200, 0, line < LINES ? lines[line].help : "");
    SDL_RenderPresent(pen);
    return picture;
}
