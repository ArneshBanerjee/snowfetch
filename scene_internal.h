#ifndef SNOWFETCH_SCENE_INTERNAL_H
#define SNOWFETCH_SCENE_INTERNAL_H

#include <stddef.h>

#include "scene.h"

#define RGB(r, g, b) (((Color)(r) << 16) | ((Color)(g) << 8) | (Color)(b))
#define SCENE_INK RGB(10, 20, 40)

typedef struct {
    int x;
    int y;
    Color color;
    double phase;
} Light;

struct Scene {
    int width;
    int height;
    int band;
    int art_height;
    bool ascii;
    uint32_t seed;

    Color *base;
    Color *pixels;
    Cell *cells;

    int moon_x, moon_y, moon_radius;
    int topper_x, topper_y;
    int chimney_x, chimney_y;
    Light lights[1024], windows[64];
    size_t light_count, window_count;
};

Color color_mix(Color first, Color second, double amount);
void scene_backdrop(Scene *scene);
void scene_animate_pixels(Scene *scene, double elapsed);
void scene_animate_cells(Scene *scene, double elapsed, bool snowfall);

#endif
