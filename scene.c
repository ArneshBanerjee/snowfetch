#define _POSIX_C_SOURCE 200809L

#include "scene_internal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Color muted = RGB(148, 179, 203);
static const Color frost = RGB(219, 238, 247);
static const Color gold = RGB(255, 210, 126);

Color color_mix(Color first, Color second, double amount)
{
    if (amount <= 0.0)
        return first;
    if (amount >= 1.0)
        return second;

    Color result = 0;
    for (unsigned shift = 0; shift <= 16; shift += 8) {
        int from = (int)((first >> shift) & 255u);
        int to = (int)((second >> shift) & 255u);
        result |= (Color)lround(from + (to - from) * amount) << shift;
    }
    return result;
}

Scene *scene_create(int width, int height, uint32_t seed, bool ascii)
{
    if (width < 26 || height < 10 || width > 512 || height > 128)
        return NULL;

    Scene *scene = calloc(1, sizeof(*scene));
    if (!scene)
        return NULL;

    scene->width = width;
    scene->height = height;
    scene->band = 1;
    scene->art_height = (height - 2 * scene->band) * 2;
    scene->seed = seed;
    scene->ascii = ascii;

    size_t pixels = (size_t)width * (size_t)scene->art_height;
    size_t cells = (size_t)width * (size_t)height;
    scene->base = calloc(pixels, sizeof(*scene->base));
    scene->pixels = malloc(pixels * sizeof(*scene->pixels));
    scene->cells = malloc(cells * sizeof(*scene->cells));
    if (!scene->base || !scene->pixels || !scene->cells) {
        scene_destroy(scene);
        return NULL;
    }

    scene_backdrop(scene);
    return scene;
}

void scene_destroy(Scene *scene)
{
    if (!scene)
        return;
    free(scene->cells);
    free(scene->pixels);
    free(scene->base);
    free(scene);
}

static const char *ascii_glyph(unsigned char ch)
{
    static const char glyphs[] =
        " \0!\0\"\0#\0$\0%\0&\0'\0(\0)\0*\0+\0,\0-\0.\0/\0"
        "0\x00" "1\x00" "2\x00" "3\x00" "4\x00"
        "5\x00" "6\x00" "7\x00" "8\x00" "9\x00"
        ":\0;\0<\0=\0>\0?\0@\0"
        "A\0B\0C\0D\0E\0F\0G\0H\0I\0J\0K\0L\0M\0"
        "N\0O\0P\0Q\0R\0S\0T\0U\0V\0W\0X\0Y\0Z\0"
        "[\0\\\0]\0^\0_\0`\0"
        "a\0b\0c\0d\0e\0f\0g\0h\0i\0j\0k\0l\0m\0"
        "n\0o\0p\0q\0r\0s\0t\0u\0v\0w\0x\0y\0z\0"
        "{\0|\0}\0~";
    _Static_assert(sizeof(glyphs) == 95 * 2, "one string for every printable ASCII byte");

    return ch >= ' ' && ch <= '~' ? glyphs + (ch - ' ') * 2 : "?";
}

static unsigned luminance(Color color)
{
    unsigned r = (color >> 16) & 255u;
    unsigned g = (color >> 8) & 255u;
    unsigned b = color & 255u;
    return (3 * r + 6 * g + b) / 10;
}

static Cell pixel_cell(Color upper, Color lower, bool ascii)
{
    if (!ascii)
        return (Cell){upper == lower ? " " : "▀", upper, lower};

    static const char shades[] = " .:-=+*#%@";
    unsigned top = luminance(upper);
    unsigned bottom = luminance(lower);
    unsigned bright = top >= bottom ? top : bottom;
    unsigned index = bright > 44 ? (bright - 44) / 20 : 0;
    if (index >= sizeof(shades) - 1)
        index = sizeof(shades) - 2;
    return (Cell){ascii_glyph((unsigned char)shades[index]),
                  top >= bottom ? upper : lower, SCENE_INK};
}

static void label(Cell *row, int width, int start, const char *text, Color color)
{
    for (int column = start; *text && column < width; ++column, ++text) {
        if (column >= 0)
            row[column] = (Cell){ascii_glyph((unsigned char)*text), color, SCENE_INK};
    }
}

static void countdown(char *text, size_t size, time_t now, bool compact)
{
    struct tm christmas;
    if (!localtime_r(&now, &christmas)) {
        snprintf(text, size, "Christmas");
        return;
    }

    if (christmas.tm_mon == 11 && christmas.tm_mday == 25) {
        snprintf(text, size, "%s", compact ? "Merry Xmas!" : "Merry Christmas!");
        return;
    }
    if (christmas.tm_mon == 11 && christmas.tm_mday > 25)
        ++christmas.tm_year;

    christmas.tm_mon = 11;
    christmas.tm_mday = 25;
    christmas.tm_hour = 0;
    christmas.tm_min = 0;
    christmas.tm_sec = 0;
    christmas.tm_isdst = -1;
    time_t midnight = mktime(&christmas);
    if (midnight == (time_t)-1) {
        snprintf(text, size, "Christmas");
        return;
    }

    long remaining = (long)fmax(0, difftime(midnight, now));
    long days = remaining / 86400;
    if (compact) {
        snprintf(text, size, "%ldd to Xmas", days);
    } else {
        snprintf(text, size, "%ldd %02ldh %02ldm %02lds to Christmas",
                 days, remaining / 3600 % 24, remaining / 60 % 60, remaining % 60);
    }
}

static void draw_interface(Scene *scene, time_t now, bool paused, bool snowfall, bool live)
{
    int width = scene->width;
    Cell *title = scene->cells;
    Cell *footer = scene->cells + (size_t)(scene->height - 1) * (size_t)width;
    for (int x = 0; x < width; ++x) {
        title[x] = (Cell){" ", muted, SCENE_INK};
        footer[x] = title[x];
    }

    label(title, width, 1, "snowfetch", gold);
    if (width >= 57) {
        title[12] = (Cell){scene->ascii ? "/" : "·", muted, SCENE_INK};
        label(title, width, 15, "NORTH POLE", muted);
    }
    char text[48];
    countdown(text, sizeof(text), now, width < 43);
    label(title, width, width - (int)strlen(text) - 1, text, frost);

    if (!live)
        return;

    const char *status = paused ? "Paused" : snowfall ? "Snowing" : "Snow off";
    footer[1] = (Cell){scene->ascii ? "*" : "❄", muted, SCENE_INK};
    label(footer, width, 4, status, paused ? gold : muted);
    const char *controls = paused ? "Space resume   S snow   Q quit" : "Space pause   S snow   Q quit";
    if (width < (int)strlen(controls) + 15)
        controls = width >= 28 ? "S snow  Q quit" : "Q quit";
    label(footer, width, width - (int)strlen(controls) - 1, controls, muted);
}

const Cell *scene_render(Scene *scene, double elapsed, time_t now, bool paused,
                         bool snowfall, bool live)
{
    size_t width = (size_t)scene->width;
    size_t count = width * (size_t)scene->art_height;
    memcpy(scene->pixels, scene->base, count * sizeof(*scene->pixels));
    scene_animate_pixels(scene, elapsed);

    for (int y = 0; y < scene->art_height; y += 2) {
        const Color *upper = scene->pixels + (size_t)y * width;
        const Color *lower = upper + width;
        Cell *row = scene->cells + (size_t)(scene->band + y / 2) * width;
        for (size_t x = 0; x < width; ++x)
            row[x] = pixel_cell(upper[x], lower[x], scene->ascii);
    }
    scene_animate_cells(scene, elapsed, snowfall);
    draw_interface(scene, now, paused, snowfall, live);
    return scene->cells;
}
