#include "scene_internal.h"
#include "sprites.h"

#include <math.h>

static const double turn = 6.283185307179586;
static const Color frost = RGB(218, 238, 247);
static const Color gold = RGB(255, 210, 126);

static Color *pixel_at(Scene *scene, int x, int y)
{
    if (x < 0 || x >= scene->width || y < 0 || y >= scene->art_height) {
        return NULL;
    }
    return &scene->pixels[(size_t)y * (size_t)scene->width + (size_t)x];
}

static Cell *cell_at(Scene *scene, int x, int y)
{
    return &scene->cells[(size_t)(scene->band + y) * (size_t)scene->width + (size_t)x];
}

static double next_unit(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state / 4294967296.0;
}

static double pulse(double phase)
{
    return 0.5 + 0.5 * sin(phase);
}

static void twinkle_sky(Scene *scene, double elapsed)
{
    size_t area = (size_t)scene->width * (size_t)scene->art_height;
    size_t count = 5 + area / 115;
    uint32_t rng = (scene->seed ^ UINT32_C(0x97e2f511)) | 1;

    for (size_t i = 0; i < count; ++i) {
        int x = (int)(next_unit(&rng) * scene->width);
        int y = (int)(next_unit(&rng) * scene->art_height * 0.54);
        double brightness = 0.18 + 0.48 * pulse(elapsed * 1.5 + next_unit(&rng) * turn);
        Color *pixel = pixel_at(scene, x, y);
        int dx = x - scene->moon_x;
        int dy = y - scene->moon_y;
        int clearance = scene->moon_radius + 2;

        /* The ridgeline and the moon obscure any stars behind them. */
        if ((*pixel >> 16) < 40 && dx * dx + dy * dy > clearance * clearance) {
            *pixel = color_mix(*pixel, frost, brightness);
        }
    }
}

static void twinkle_lights(Scene *scene, const Light *lights, size_t count,
                           double clock, Color dim, double low, double range)
{
    for (size_t i = 0; i < count; ++i) {
        const Light *light = &lights[i];
        Color *pixel = pixel_at(scene, light->x, light->y);
        if (pixel != NULL) {
            *pixel = color_mix(dim, light->color, low + range * pulse(clock + light->phase));
        }
    }
}

static void light_topper(Scene *scene, double elapsed)
{
    int x = scene->topper_x;
    int y = scene->topper_y;
    if (pixel_at(scene, x, y) == NULL) {
        return;
    }

    double glow = pulse(elapsed * 2.8);
    Color beam = color_mix(RGB(157, 120, 88), gold, 0.55 + glow * 0.43);
    for (int dy = -3; dy <= 3; ++dy) {
        for (int dx = -3; dx <= 3; ++dx) {
            Color *pixel = pixel_at(scene, x + dx, y + dy);
            double distance = hypot(dx, dy);
            if (pixel == NULL || distance > 3.0) {
                continue;
            }
            if (distance == 0.0) {
                *pixel = RGB(255, 252, 197);
            } else if ((dx == 0 || dy == 0) && distance <= 2.0) {
                *pixel = beam;
            } else {
                *pixel = color_mix(*pixel, gold, (0.28 + glow * 0.13) / (distance + 0.8));
            }
        }
    }
}

static void drift_smoke(Scene *scene, double elapsed)
{
    if (scene->chimney_x < 0 || scene->chimney_y < 0) {
        return;
    }

    for (int i = 0; i < 4; ++i) {
        double age = fmod(elapsed * 0.92 + i, 4.0);
        int x = scene->chimney_x + (int)lround(age * 1.25 + sin(age * 2.0 + elapsed) * 0.65);
        int y = scene->chimney_y - (int)lround(age * 1.65);
        Color *pixel = pixel_at(scene, x, y);
        if (pixel != NULL) {
            *pixel = color_mix(*pixel, frost, 0.40 - age * 0.085);
        }
    }
}

void scene_animate_pixels(Scene *scene, double elapsed)
{
    twinkle_sky(scene, elapsed);
    twinkle_lights(scene, scene->lights, scene->light_count,
                   elapsed * 3.4, RGB(51, 83, 67), 0.38, 0.62);
    twinkle_lights(scene, scene->windows, scene->window_count,
                   elapsed * 3.0, RGB(131, 72, 55), 0.74, 0.24);
    light_topper(scene, elapsed);
    drift_smoke(scene, elapsed);
}

static void drift_snow(Scene *scene, double elapsed)
{
    size_t area = (size_t)scene->width * (size_t)scene->art_height;
    size_t count = 8 + area / 70;
    uint32_t rng = (scene->seed ^ UINT32_C(0x5f13e85a)) | 1;
    const char *spark = scene->ascii ? "+" : "✧";
    const char *dot = scene->ascii ? "." : "·";

    for (size_t i = 0; i < count; ++i) {
        double origin_x = next_unit(&rng) * scene->width;
        double origin_y = next_unit(&rng) * scene->art_height;
        double speed = 1.8 + next_unit(&rng) * 5.3;
        double sway = sin(elapsed * 0.95 + next_unit(&rng) * turn) * 1.45;
        double wind_x = fmod(origin_x + elapsed * (0.45 + speed * 0.42) + sway, scene->width);
        int x = (int)floor(wind_x);
        if (x < 0) {
            x += scene->width;
        }
        int y = (int)fmod(origin_y + elapsed * speed, scene->art_height);
        Color background = *pixel_at(scene, x, y);

        /* Keep flakes out of bright windows, the moon, and the topper's center. */
        if ((background >> 16) < 195) {
            Cell *cell = cell_at(scene, x, y / 2);
            cell->glyph = i % 5 == 0 ? spark : dot;
            cell->fg = color_mix(background, frost, 0.45 + speed * 0.062);
            if (!scene->ascii) {
                cell->bg = background;
            }
        }
    }
}

static const SleighSprite *choose_sleigh(const Scene *scene)
{
    if (scene->width >= 90 && scene->art_height >= 42) {
        return &large_sleigh;
    }
    if (scene->width >= 54) {
        return &inline_sleigh;
    }
    return &small_sleigh;
}

static void leave_sleigh_trail(Scene *scene, int x, int y, double elapsed)
{
    for (int i = 1; i <= 9; ++i) {
        int col = x - i * 2;
        int row = y - (int)lround(sin(i * 0.60 + elapsed) * 0.60);
        Color *sky = pixel_at(scene, col, row * 2 + 1);
        int glint = (int)fmod(elapsed * 8.0 + i, 3.0);

        if (sky != NULL && glint != 0) {
            Cell *cell = cell_at(scene, col, row);
            cell->glyph = scene->ascii ? "." : "·";
            cell->fg = color_mix(*sky, gold, 0.76 - i * 0.053);
            if (!scene->ascii) {
                cell->bg = *sky;
            }
        }
    }
}

static void fly_sleigh(Scene *scene, double elapsed)
{
    static const char *const blocks[] = {"█", "▀", "▄"};
    static const char *const ascii_blocks[] = {"#", "^", "_"};
    const SleighSprite *sprite = choose_sleigh(scene);
    double room = fmax(0.0, scene->width - sprite->width - 1);
    double lead = fmin(round(scene->width * 0.17), room * 0.55);
    double speed = fmax(2.0, fmin(scene->width * 0.12, (room - lead) / 2.8));
    int gap = 8 + scene->width / 5;
    double period = scene->width + sprite->width + gap;
    int x = (int)floor(fmod(elapsed * speed + lead + sprite->width, period)) - sprite->width;
    int max_y = scene->art_height / 2 - sprite->height;
    int above_tree = scene->topper_y / 2 - sprite->height;
    int y = (int)lround(fmax(0.0, fmin(fmin(max_y, above_tree),
                                      scene->art_height * 0.034 + sin(elapsed * 1.7))));
    int pose = (int)fmod(elapsed * 4, SLEIGH_POSES);

    leave_sleigh_trail(scene, x, y + sprite->height - 2, elapsed);
    for (int dy = 0; dy < sprite->height && y + dy < scene->art_height / 2; ++dy) {
        const unsigned char *mask = (const unsigned char *)sprite->poses[pose][dy];
        for (int dx = 0; mask[dx] != '\0'; ++dx) {
            int col = x + dx;
            if (mask[dx] == ' ' || col < 0 || col >= scene->width) {
                continue;
            }
            SpriteInk ink = sleigh_ink[mask[dx]];
            Cell *cell = cell_at(scene, col, y + dy);
            cell->glyph = scene->ascii ? ascii_blocks[ink.part] : blocks[ink.part];
            cell->fg = ink.color;
            if (!scene->ascii) {
                int background_y = (y + dy) * 2 + (ink.part == UPPER);
                cell->bg = *pixel_at(scene, col, background_y);
            }
        }
    }
}

void scene_animate_cells(Scene *scene, double elapsed, bool snowfall)
{
    if (snowfall) {
        drift_snow(scene, elapsed);
    }
    fly_sleigh(scene, elapsed);
}
