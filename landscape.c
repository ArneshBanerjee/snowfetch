#include "scene_internal.h"

#include <math.h>
#include <stdint.h>

#define COUNT(array) (sizeof(array) / sizeof((array)[0]))

static const double full_circle = 6.283185307179586;

typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    double x;
    double y;
} Fraction;

static int min_int(int a, int b)
{
    return a < b ? a : b;
}

static int max_int(int a, int b)
{
    return a > b ? a : b;
}

static int scaled(int value, double fraction)
{
    return (int)lround(value * fraction);
}

static uint32_t next_random(uint32_t *state)
{
    *state = *state * UINT32_C(1664525) + UINT32_C(1013904223);
    return *state;
}

static double random_fraction(uint32_t *state)
{
    return next_random(state) / 4294967296.0;
}

static int random_below(uint32_t *state, int limit)
{
    return (int)(random_fraction(state) * limit);
}

static void plot(Scene *scene, int x, int y, Color color)
{
    if (x >= 0 && x < scene->width && y >= 0 && y < scene->art_height) {
        scene->base[(size_t)y * (size_t)scene->width + (size_t)x] = color;
    }
}

static void span(Scene *scene, int y, int left, int right, Color color)
{
    if (y < 0 || y >= scene->art_height) {
        return;
    }
    Color *row = scene->base + (size_t)y * (size_t)scene->width;
    left = max_int(0, left);
    right = min_int(scene->width - 1, right);
    for (int x = left; x <= right; x++) {
        row[x] = color;
    }
}

static void line(Scene *scene, Point start, Point end, Color color)
{
    const int dx = end.x - start.x;
    const int dy = end.y - start.y;
    const int steps = max_int(1, max_int(max_int(dx, -dx), max_int(dy, -dy)));
    for (int i = 0; i <= steps; i++) {
        const double t = (double)i / steps;
        plot(scene, start.x + scaled(dx, t), start.y + scaled(dy, t), color);
    }
}

static void polygon(Scene *scene, const Point *vertices, size_t length, Color color)
{
    /* Each scanline crosses the same number of incoming and outgoing edges. */
    int crossings[16];
    int low = scene->art_height;
    int high = 0;
    for (size_t i = 0; i < length; i++) {
        low = min_int(low, vertices[i].y);
        high = max_int(high, vertices[i].y);
    }
    low = max_int(0, low);
    high = min_int(scene->art_height, high);
    for (int y = low; y < high; y++) {
        size_t count = 0;
        for (size_t i = 0; i < length; i++) {
            const Point a = vertices[i];
            const Point b = vertices[(i + 1) % length];
            if (y < min_int(a.y, b.y) || y >= max_int(a.y, b.y)) {
                continue;
            }
            const double t = (double)(y - a.y) / (b.y - a.y);
            const int crossing = a.x + scaled(b.x - a.x, t);
            size_t position = count++;
            while (position > 0 && crossings[position - 1] > crossing) {
                crossings[position] = crossings[position - 1];
                position--;
            }
            crossings[position] = crossing;
        }
        for (size_t i = 1; i < count; i += 2) {
            span(scene, y, crossings[i - 1], crossings[i], color);
        }
    }
}

static void draw_sky(Scene *scene)
{
    const int width = scene->width;
    const int height = scene->art_height;
    const int moon_x = scaled(width, .79);
    const int moon_y = max_int(3, scaled(height, .21));
    const int radius = max_int(2, min_int(8, min_int(scaled(height, .127), width / 10)));
    static const struct {
        double x;
        double y;
        double radius;
    } craters[] = {
        {-.41, -.16, .24}, {-.12, .35, .20}, {.39, .15, .23}, {.20, -.45, .12}
    };

    scene->moon_x = moon_x;
    scene->moon_y = moon_y;
    scene->moon_radius = radius;
    for (int y = 0; y < height; y++) {
        const double vertical = fmin(1, y / (height * .73));
        const Color night = color_mix(RGB(9, 19, 43), RGB(57, 83, 125), vertical);
        for (int x = 0; x < width; x++) {
            const double dx = (double)(x - moon_x) / radius;
            const double dy = (double)(y - moon_y) / radius;
            const double distance = sqrt(dx * dx + dy * dy);
            Color color;
            if (distance <= 1) {
                color = color_mix(RGB(248, 246, 220), RGB(158, 188, 211), (dy + 1) * .30);
                for (size_t i = 0; i < COUNT(craters); i++) {
                    const double crater_x = dx - craters[i].x;
                    const double crater_y = dy - craters[i].y;
                    if (crater_x * crater_x + crater_y * crater_y < craters[i].radius * craters[i].radius) {
                        color = color_mix(color, RGB(108, 153, 183), .39);
                        break;
                    }
                }
            } else {
                const double halo = fmax(0, 1 - (distance - 1) / 3);
                color = color_mix(night, RGB(104, 144, 168), halo * halo * .37);
            }
            plot(scene, x, y, color);
        }
    }
}

static void draw_ridge(Scene *scene, const Fraction *profile, size_t length,
                       Color mountain, Color snow)
{
    Point ridge[11];
    for (size_t i = 0; i < length; i++) {
        ridge[i] = (Point){scaled(scene->width, profile[i].x),
                           scaled(scene->art_height, profile[i].y)};
    }
    ridge[length] = (Point){scene->width, scene->art_height};
    ridge[length + 1] = (Point){0, scene->art_height};
    polygon(scene, ridge, length + 2, mountain);
    for (size_t i = 1; i + 1 < length; i += 2) {
        const Point left = ridge[i - 1];
        const Point peak = ridge[i];
        const Point right = ridge[i + 1];
        const int left_width = peak.x - left.x;
        const int right_width = right.x - peak.x;
        if (left_width < 1 || right_width < 1) {
            continue;
        }
        const int cap_width = max_int(1, scaled(min_int(left_width, right_width), .58));
        const int left_y = peak.y + scaled(left.y - peak.y, (double)cap_width / left_width);
        const int right_y = peak.y + scaled(right.y - peak.y, (double)cap_width / right_width);
        const Point cap[] = {
            peak, {peak.x + cap_width, right_y + 1}, {peak.x + cap_width / 3, right_y},
            {peak.x, right_y + 2}, {peak.x - cap_width / 3, left_y}, {peak.x - cap_width, left_y + 1}
        };
        polygon(scene, cap, COUNT(cap), snow);
    }
}

static void draw_pine(Scene *scene, int x, int y, int height, Color needles, Color snow)
{
    const int top = y - height;
    static const Fraction tiers[] = {{0, .56}, {.30, .54}, {.55, .45}};
    for (size_t i = 0; i < COUNT(tiers); i++) {
        const int peak = top + scaled(height, tiers[i].x);
        const int bottom = min_int(y, peak + max_int(2, scaled(height, tiers[i].y)));
        const int radius = max_int(1, scaled(bottom - peak, .56));
        const Point branch[] = {{x, peak}, {x + radius, bottom}, {x - radius, bottom}};
        polygon(scene, branch, COUNT(branch), needles);
        line(scene, (Point){x, peak}, (Point){x + radius - 1, bottom - 1}, snow);
    }
    plot(scene, x, y, RGB(75, 78, 100));
}

static void draw_snowbanks(Scene *scene, uint32_t *random)
{
    const int width = scene->width;
    const int height = scene->art_height;
    for (int x = 0; x < width; x++) {
        const double t = full_circle * x / width;
        const int far = scaled(height, .67) + scaled(2, sin(t + .52));
        const int drift = scaled(height, .81) + scaled(2, sin(t - .25));
        const int front = scaled(height, .94) + scaled(1, sin(t + 1.5));
        for (int y = far; y < height; y++) {
            Color color = RGB(101, 139, 176);
            if (y >= drift) {
                color = y == drift ? RGB(151, 185, 212) : RGB(101, 142, 180);
            }
            if (y >= front) {
                color = y == front ? RGB(143, 179, 210) : RGB(77, 119, 161);
            }
            if (y == far) {
                color = RGB(133, 162, 188);
            }
            plot(scene, x, y, color);
        }
    }
    for (int i = 0; i < width / 2; i++) {
        const int x = random_below(random, width);
        const int start = scaled(height, .76);
        const int y = start + random_below(random, height - start);
        const Color base = scene->base[(size_t)y * (size_t)width + (size_t)x];
        const Color color = color_mix(base, RGB(218, 238, 247), .08 + random_fraction(random) * .19);
        span(scene, y, x, x + random_below(random, 3), color);
    }
}

static void draw_landscape(Scene *scene, uint32_t *random)
{
    const int width = scene->width;
    const int height = scene->art_height;
    static const Fraction far[] = {
        {-.10, .49}, {.08, .31}, {.21, .47}, {.39, .38}, {.56, .54},
        {.68, .36}, {.84, .45}, {.93, .36}, {1.10, .47}
    };
    static const Fraction near[] = {
        {-.10, .64}, {.07, .50}, {.15, .55}, {.27, .43}, {.44, .59},
        {.57, .45}, {.69, .56}, {.82, .48}, {1.10, .59}
    };
    draw_ridge(scene, far, COUNT(far), RGB(52, 75, 110), RGB(110, 140, 171));
    draw_ridge(scene, near, COUNT(near), RGB(33, 57, 90), RGB(74, 105, 142));
    for (int i = 0; i < width; i += 3) {
        const int x = min_int(width - 1, i + random_below(random, 3));
        const int y = scaled(height, .70) + random_below(random, 2);
        draw_pine(scene, x, y, 2 + random_below(random, max_int(2, height / 9)),
                  RGB(31, 61, 81), RGB(47, 77, 99));
    }
    draw_snowbanks(scene, random);
    static const struct {
        double x;
        double y;
        double size;
    } pines[] = {
        {.05, .81, .25}, {.12, .78, .17}, {.46, .74, .14},
        {.51, .76, .18}, {.91, .79, .18}, {.96, .84, .26}
    };
    for (size_t i = 0; i < COUNT(pines); i++) {
        draw_pine(scene, scaled(width, pines[i].x), scaled(height, pines[i].y),
                  max_int(3, scaled(height, pines[i].size)), RGB(24, 65, 79), RGB(91, 139, 159));
    }
}

static void draw_window(Scene *scene, int x, int top, int bottom, bool wide)
{
    const int half = wide ? 1 : 0;
    span(scene, top - 1, x - half - 1, x + half + 1, RGB(75, 50, 59));
    for (int y = top; y < bottom; y++) {
        span(scene, y, x - half - 1, x + half + 1, RGB(88, 51, 57));
        plot(scene, x - half, y, RGB(254, 208, 118));
        if (scene->window_count < COUNT(scene->windows)) {
            scene->windows[scene->window_count++] =
                (Light){x - half, y, RGB(254, 213, 130), y * .39};
        }
        if (wide) {
            plot(scene, x, y, RGB(170, 106, 64));
            plot(scene, x + 1, y, RGB(249, 162, 75));
            if (scene->window_count < COUNT(scene->windows)) {
                scene->windows[scene->window_count++] =
                    (Light){x + 1, y, RGB(249, 162, 75), y * .39 + 1.25};
            }
        }
    }
    span(scene, bottom, x - half - 1, x + half + 1, RGB(179, 127, 102));
}

static void draw_cabin(Scene *scene)
{
    const int width = scene->width;
    const int height = scene->art_height;
    const int x = scaled(width, .74);
    const int y = scaled(height, .83);
    const int half = max_int(4, min_int(15, scaled(width, .118)));
    const int wall = max_int(3, scaled(height, .178));
    const int roof = max_int(2, scaled(wall, .91));
    const int eave = y - wall;
    const int peak = eave - roof;
    const int ridge = x - half / 4;
    const int chimney = x + half / 2;

    span(scene, y + 1, x - half - 4, x + half + 4, RGB(63, 101, 140));
    for (int row = eave; row <= y; row++) {
        const Color log = row % 2 ? RGB(111, 61, 56) : RGB(133, 77, 66);
        span(scene, row, x - half, x + half, log);
        span(scene, row, x + half - half / 5, x + half, RGB(85, 53, 59));
    }
    for (int row = peak - 1; row <= eave; row++) {
        span(scene, row, chimney, chimney + 1, RGB(133, 81, 74));
    }
    span(scene, peak - 1, chimney - 1, chimney + 2, RGB(181, 198, 208));
    scene->chimney_x = chimney + 1;
    scene->chimney_y = peak - 2;

    const int roof_left = x - half - 2;
    const int roof_right = x + half + 2;
    const Point roof_shadow[] = {{ridge, peak}, {roof_right, eave + 1}, {roof_left, eave + 1}};
    const Point roof_snow[] = {{ridge, peak}, {roof_right, eave}, {roof_left, eave}};
    polygon(scene, roof_shadow, COUNT(roof_shadow), RGB(67, 72, 100));
    polygon(scene, roof_snow, COUNT(roof_snow), RGB(163, 189, 211));
    line(scene, (Point){ridge, peak}, (Point){roof_left, eave - 1}, RGB(225, 237, 241));
    line(scene, (Point){ridge, peak}, (Point){roof_right, eave - 1}, RGB(204, 225, 235));
    span(scene, eave + 1, x - half - 1, x + half + 1, RGB(54, 48, 66));
    plot(scene, ridge, eave - 1, RGB(255, 188, 99));

    const int window_top = min_int(y - 1, max_int(eave + 2, y - scaled(wall, .58)));
    draw_window(scene, x - half + 2, window_top, y, half >= 7);
    draw_window(scene, x + half - 2, window_top, y, half >= 7);
    const int door_half = half >= 6 ? 1 : 0;
    for (int row = window_top; row <= y; row++) {
        span(scene, row, x - door_half, x + door_half, RGB(68, 45, 58));
    }
    plot(scene, x + door_half, y - 1, RGB(239, 185, 104));
    span(scene, y + 1, x - 2, x + 2, RGB(176, 195, 206));
}

enum { TREE_LENGTH = 52, TREE_RADIUS = 42 };

typedef struct {
    int x;
    int top;
    int size;
    int radius;
    bool needles[TREE_LENGTH + 1][TREE_RADIUS * 2 + 1];
} Tree;

static void paint_foliage(Scene *scene, Tree *tree, uint32_t *random)
{
    static const struct {
        double start;
        double end;
        double radius;
    } tiers[] = {
        {0, .42, .44}, {.20, .59, .63}, {.39, .77, .81}, {.56, .94, 1}
    };
    for (size_t i = 0; i < COUNT(tiers); i++) {
        const int peak = scaled(tree->size, tiers[i].start);
        const int bottom = scaled(tree->size, tiers[i].end);
        const int radius = max_int(2, scaled(tree->radius, tiers[i].radius));
        for (int row = peak; row <= bottom; row++) {
            const double progress = (double)(row - peak) / max_int(1, bottom - peak);
            const int half = scaled(radius, progress);
            for (int x = -half; x <= half; x++) {
                const double side = (double)x / max_int(1, half);
                const double noise = random_fraction(random);
                if (row == bottom && (fabs(side) > .85 || noise < .14)) {
                    continue;
                }
                const double shadow = progress * progress;
                const double shade = .43 + side * .20 + noise * .24 - shadow * shadow * .35;
                Color color = color_mix(RGB(12, 58, 57), RGB(58, 155, 119), shade);
                if ((side > .32 && noise > .81) ||
                    (row > peak + 1 && fabs(side) > .77 && noise > .48)) {
                    color = color_mix(color, RGB(137, 190, 174), .37 + noise * .24);
                }
                plot(scene, tree->x + x, tree->top + row, color);
                tree->needles[row][x + TREE_RADIUS] = true;
            }
        }
    }
}

static void add_light(Scene *scene, int x, int y, Color color, uint32_t *random)
{
    if (scene->light_count < COUNT(scene->lights) &&
        x >= 0 && x < scene->width && y >= 0 && y < scene->art_height) {
        const double phase = random_fraction(random) * full_circle;
        scene->lights[scene->light_count++] = (Light){x, y, color, phase};
    }
}

static void decorate_tree(Scene *scene, const Tree *tree, uint32_t *random)
{
    const Color gold = RGB(255, 210, 126);
    static const double ribbons[] = {.30, .50, .69, .84};
    for (size_t i = 0; i < COUNT(ribbons); i++) {
        const int turn = i % 2 ? -1 : 1;
        const int center = scaled(tree->size, ribbons[i]);
        for (int x = -tree->radius; x <= tree->radius; x++) {
            const double t = (double)x / tree->radius;
            const int row = center + scaled(tree->size, turn * t * .12 + (1 - t * t) * .05);
            if (row >= 0 && row <= tree->size && tree->needles[row][x + TREE_RADIUS]) {
                plot(scene, tree->x + x, tree->top + row, RGB(173, 149, 76));
                if ((x + tree->radius + center) % 3 == 0) {
                    add_light(scene, tree->x + x, tree->top + row, gold, random);
                }
            }
        }
    }

    static const Color ornaments[] = {
        RGB(242, 80, 118), RGB(255, 174, 91), RGB(118, 226, 210), RGB(245, 224, 191)
    };
    for (int row = 1; row <= tree->size; row++) {
        for (int x = -tree->radius; x <= tree->radius; x++) {
            if (tree->needles[row][x + TREE_RADIUS] && random_fraction(random) < .09) {
                const Color color = ornaments[random_below(random, COUNT(ornaments))];
                add_light(scene, tree->x + x, tree->top + row, color, random);
            }
        }
    }
}

static void draw_gift(Scene *scene, int x, int y, int width, int height, bool red)
{
    const Color gold = RGB(255, 210, 126);
    const Color paper = red ? RGB(188, 60, 93) : RGB(49, 135, 139);
    const Color lid = red ? RGB(232, 97, 122) : RGB(87, 183, 169);
    const int ribbon = x + width / 2;
    for (int row = 0; row < height; row++) {
        span(scene, y + row, x, x + width - 1, row == 0 ? lid : paper);
        plot(scene, ribbon, y + row, gold);
    }
    if (width >= 4) {
        plot(scene, ribbon - 1, y - 1, gold);
        plot(scene, ribbon + 1, y - 1, gold);
    }
}

static void draw_tree(Scene *scene, uint32_t *random)
{
    const int x = scaled(scene->width, .27);
    const int y = min_int(scene->art_height - 2, scaled(scene->art_height, .89));
    const int size = max_int(6, min_int(TREE_LENGTH, scaled(scene->art_height, .57)));
    const int radius = min_int(TREE_RADIUS, min_int(scaled(size, .83), max_int(3, scaled(scene->width, .21))));
    Tree tree = {.x = x, .top = y - size, .size = size, .radius = radius};
    const int trunk = max_int(1, radius / 8);
    for (int row = y - 3; row <= y + 1; row++) {
        span(scene, row, x - trunk, x + trunk, RGB(105, 68, 62));
        plot(scene, x - trunk, row, RGB(151, 102, 79));
    }
    span(scene, y + 2, x - radius, x + radius + 2, RGB(65, 103, 148));

    paint_foliage(scene, &tree, random);
    decorate_tree(scene, &tree, random);
    scene->topper_x = x;
    scene->topper_y = max_int(1, tree.top - 2);

    const int gift_height = max_int(2, min_int(4, size / 7));
    const int gift_width = max_int(3, scaled(radius, .38));
    draw_gift(scene, x - scaled(radius, .58), y - 3, gift_width, gift_height, true);
    draw_gift(scene, x + scaled(radius, .20), y - 3, gift_width, gift_height, false);
    draw_gift(scene, x + scaled(radius, .59), y - 1, gift_width, gift_height, true);
    draw_gift(scene, x - scaled(radius, .28), y, gift_width + 1, gift_height, false);
}

void scene_backdrop(Scene *scene)
{
    uint32_t random = scene->seed ^ UINT32_C(0x94a53f6d);
    draw_sky(scene);
    draw_landscape(scene, &random);
    draw_cabin(scene);
    draw_tree(scene, &random);
}
