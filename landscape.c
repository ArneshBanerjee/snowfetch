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
        scene->base[(size_t)y * scene->width + x] = color;
    }
}

static void span(Scene *scene, int y, int left, int right, Color color)
{
    if (y < 0 || y >= scene->art_height) {
        return;
    }
    Color *row = scene->base + (size_t)y * scene->width;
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
        const Color base = scene->base[(size_t)y * width + x];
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

void scene_backdrop(Scene *scene)
{
    uint32_t random = scene->seed ^ UINT32_C(0x94a53f6d);
    draw_sky(scene);
    draw_landscape(scene, &random);
}
