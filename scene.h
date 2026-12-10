#ifndef SNOWFETCH_SCENE_H
#define SNOWFETCH_SCENE_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

typedef uint32_t Color;

typedef struct {
    const char *glyph;
    Color fg;
    Color bg;
} Cell;

typedef struct Scene Scene;

Scene *scene_create(int width, int height, uint32_t seed, bool ascii);
void scene_destroy(Scene *scene);

/* The returned row-major frame is owned by the scene until its next render. */
const Cell *scene_render(Scene *scene, double elapsed, time_t now, bool paused,
                         bool snowfall, bool live);

#endif
