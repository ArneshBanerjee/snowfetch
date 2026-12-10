#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include "terminal.h"
#include "scene.h"

#include <errno.h>
#include <langinfo.h>
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define CSI "\033["
#define RESET CSI "0m"

enum {
    MAX_WIDTH = 88,
    MAX_HEIGHT = 19,
    MIN_WIDTH = 26,
    MIN_HEIGHT = 10,
    FRAME_CAPACITY = MAX_WIDTH * MAX_HEIGHT * 64 + 512,
    KEY_NONE = -1,
    KEY_EOF = -2
};

typedef enum { COLOR_NONE, COLOR_16, COLOR_256, COLOR_RGB } ColorMode;

typedef struct {
    int columns;
    int lines;
} WindowSize;

typedef struct {
    char bytes[FRAME_CAPACITY];
    size_t length;
    bool overflow;
} Output;

static volatile sig_atomic_t interrupted_by;

static void record_signal(int signal_number)
{
    interrupted_by = signal_number;
}

static WindowSize window_size(void)
{
    struct winsize size = {0};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0 || !size.ws_col || !size.ws_row) {
        return (WindowSize){MAX_WIDTH + 1, MAX_HEIGHT + 2};
    }
    return (WindowSize){size.ws_col, size.ws_row};
}

static bool size_changed(WindowSize original)
{
    WindowSize current = window_size();
    return current.columns != original.columns || current.lines != original.lines;
}

static bool can_control_tty(int fd)
{
    pid_t foreground = tcgetpgrp(fd);
    return foreground < 0 || foreground == getpgrp();
}

static ColorMode terminal_colors(const TerminalOptions *options, const char *term)
{
    if (!term || !*term || !strcmp(term, "dumb") ||
        options->no_color || getenv("NO_COLOR") || !isatty(STDOUT_FILENO)) {
        return COLOR_NONE;
    }
    const char *colorterm = getenv("COLORTERM");
    if ((colorterm && (!strcasecmp(colorterm, "truecolor") || !strcasecmp(colorterm, "24bit"))) ||
        strstr(term, "-direct")) {
        return COLOR_RGB;
    }
    return strstr(term, "256color") ? COLOR_256 : COLOR_16;
}

static bool unicode_supported(void)
{
    setlocale(LC_CTYPE, "");
    const char *encoding = nl_langinfo(CODESET);
    return !strcasecmp(encoding, "UTF-8") || !strcasecmp(encoding, "UTF8");
}

static void append_text(Output *out, const char *text)
{
    size_t length = strlen(text);
    if (length > sizeof out->bytes - out->length) {
        out->overflow = true;
        return;
    }
    memcpy(out->bytes + out->length, text, length);
    out->length += length;
}

static void append_format(Output *out, const char *format, ...)
{
    size_t remaining = sizeof out->bytes - out->length;
    va_list args;
    va_start(args, format);
    int count = vsnprintf(out->bytes + out->length, remaining, format, args);
    va_end(args);
    if (count < 0 || (size_t)count >= remaining) {
        out->overflow = true;
        return;
    }
    out->length += (size_t)count;
}

static bool send_output(const Output *out)
{
    return !out->overflow &&
           fwrite(out->bytes, 1, out->length, stdout) == out->length &&
           fflush(stdout) == 0;
}

static int difference_sq(int a, int b)
{
    int difference = a - b;
    return difference * difference;
}

static int red(Color color) { return (int)((color >> 16) & 255); }
static int green(Color color) { return (int)((color >> 8) & 255); }
static int blue(Color color) { return (int)(color & 255); }

static int color_distance(Color a, Color b)
{
    return difference_sq(red(a), red(b)) +
           difference_sq(green(a), green(b)) +
           difference_sq(blue(a), blue(b));
}

static int ansi16_index(Color color)
{
    static const Color palette[] = {
        0x000000, 0xcd0000, 0x00cd00, 0xcdcd00,
        0x0000ee, 0xcd00cd, 0x00cdcd, 0xe5e5e5,
        0x7f7f7f, 0xff0000, 0x00ff00, 0xffff00,
        0x5c5cff, 0xff00ff, 0x00ffff, 0xffffff
    };
    int best = 0;
    for (int i = 1; i < 16; ++i) {
        if (color_distance(color, palette[i]) < color_distance(color, palette[best])) {
            best = i;
        }
    }
    return best;
}

static int cube_index(int level)
{
    if (level < 48) {
        return 0;
    }
    if (level < 115) {
        return 1;
    }
    return (level - 35) / 40;
}

static int ansi256_index(Color color)
{
    static const int levels[] = {0, 95, 135, 175, 215, 255};
    int r = red(color), g = green(color), b = blue(color);
    int cr = cube_index(r), cg = cube_index(g), cb = cube_index(b);
    int gray = ((r + g + b) / 3 - 3) / 10;
    if (gray > 23) {
        gray = 23;
    }
    int intensity = 8 + 10 * gray;
    int gray_difference = difference_sq(r, intensity) + difference_sq(g, intensity) +
                          difference_sq(b, intensity);
    int cube_difference = difference_sq(r, levels[cr]) + difference_sq(g, levels[cg]) +
                          difference_sq(b, levels[cb]);
    return gray_difference < cube_difference ? 232 + gray : 16 + 36 * cr + 6 * cg + cb;
}

static void append_color(Output *out, Color foreground, Color background, ColorMode mode)
{
    if (mode == COLOR_RGB) {
        append_format(out, CSI "38;2;%d;%d;%d;48;2;%d;%d;%dm",
                      red(foreground), green(foreground), blue(foreground),
                      red(background), green(background), blue(background));
    } else if (mode == COLOR_256) {
        append_format(out, CSI "38;5;%d;48;5;%dm",
                      ansi256_index(foreground), ansi256_index(background));
    } else {
        int fg = ansi16_index(foreground), bg = ansi16_index(background);
        append_format(out, CSI "%d;%dm", fg < 8 ? 30 + fg : 82 + fg,
                      bg < 8 ? 40 + bg : 92 + bg);
    }
}

static void append_cells(Output *out, const Cell *cells, int count, ColorMode mode)
{
    Color previous_fg = 0, previous_bg = 0;
    for (int x = 0; x < count; ++x) {
        const Cell *cell = &cells[x];
        if (mode && (x == 0 || cell->fg != previous_fg || cell->bg != previous_bg)) {
            append_color(out, cell->fg, cell->bg, mode);
            previous_fg = cell->fg;
            previous_bg = cell->bg;
        }
        append_text(out, cell->glyph);
    }
}

static bool same_cell(Cell a, Cell b, ColorMode mode)
{
    return (!mode || (a.fg == b.fg && a.bg == b.bg)) &&
           (a.glyph == b.glyph || !strcmp(a.glyph, b.glyph));
}

static bool print_frame(const Cell *cells, int width, int height, ColorMode mode, bool animated)
{
    Output out = {.length = 0};
    const char *line_break = "\n";
    struct termios tty;
    if (animated && (tcgetattr(STDOUT_FILENO, &tty) != 0 ||
                     (tty.c_oflag & (OPOST | ONLCR)) != (OPOST | ONLCR))) {
        line_break = "\r\n";
    }
    for (int y = 0; y < height; ++y) {
        const Cell *row = &cells[y * width];
        int end = width;
        while (!mode && !animated && end > 0 && !strcmp(row[end - 1].glyph, " ")) {
            --end;
        }
        append_cells(&out, row, end, mode);
        if (mode) {
            append_text(&out, RESET);
        }
        append_text(&out, line_break);
    }
    return send_output(&out);
}

static bool repaint(const Cell *next, Cell *previous, int width, int height, ColorMode mode)
{
    Output out = {.length = 0};
    // The cursor starts on the blank line after the scene and ends there again.
    int cursor_row = height;
    for (int y = 0; y < height; ++y) {
        const Cell *fresh = &next[y * width];
        const Cell *prior = &previous[y * width];
        int x = 0;
        while (x < width) {
            if (same_cell(fresh[x], prior[x], mode)) {
                ++x;
                continue;
            }
            int start = x;
            do {
                ++x;
            } while (x < width && !same_cell(fresh[x], prior[x], mode));
            if (y < cursor_row) {
                append_format(&out, CSI "%dA", cursor_row - y);
            } else if (y > cursor_row) {
                append_format(&out, CSI "%dB", y - cursor_row);
            }
            cursor_row = y;
            append_text(&out, "\r");
            if (start) {
                append_format(&out, CSI "%dC", start);
            }
            append_cells(&out, &fresh[start], x - start, mode);
        }
    }
    if (cursor_row == height) {
        return true;
    }
    if (mode) {
        append_text(&out, RESET);
    }
    append_format(&out, CSI "%dB\r", height - cursor_row);
    if (!send_output(&out)) {
        return false;
    }
    memcpy(previous, next, (size_t)width * (size_t)height * sizeof *previous);
    return true;
}

static double monotonic_seconds(void)
{
    struct timespec clock;
    clock_gettime(CLOCK_MONOTONIC, &clock);
    return (double)clock.tv_sec + (double)clock.tv_nsec / 1e9;
}

static int wait_key(int timeout_ms)
{
    struct pollfd input = {STDIN_FILENO, POLLIN, 0};
    if (poll(&input, 1, timeout_ms) <= 0) {
        return KEY_NONE;
    }
    unsigned char key;
    ssize_t read_count = read(STDIN_FILENO, &key, 1);
    if (read_count == 1) {
        return key;
    }
    return read_count == -1 && errno == EINTR ? KEY_NONE : KEY_EOF;
}

static int read_key(int timeout_ms)
{
    int key = wait_key(timeout_ms);
    if (key != 27) {
        return key;
    }
    // An arrow or function key is an escape followed by a short sequence.
    int next = wait_key(25);
    if (next != '[' && next != 'O') {
        return 27;
    }
    for (int i = 0; i < 16; ++i) {
        next = wait_key(5);
        if (next < 0 || (next >= 0x40 && next <= 0x7e)) {
            break;
        }
    }
    return KEY_NONE;
}

static int animate(Scene *scene, int width, int height, WindowSize window,
                   ColorMode mode, const TerminalOptions *options)
{
    Cell previous[MAX_WIDTH * MAX_HEIGHT];
    const Cell *frame = scene_render(scene, 0, time(NULL), false, true, options->live);
    if (!print_frame(frame, width, height, mode, true)) {
        return 1;
    }
    memcpy(previous, frame, (size_t)width * (size_t)height * sizeof *previous);

    double start = monotonic_seconds();
    double paused_at = 0;
    bool paused = false;
    bool snowfall = true;
    for (;;) {
        double now = monotonic_seconds();
        if (interrupted_by || size_changed(window)) {
            break;
        }

        double remaining = start + options->duration - now;
        bool finished = !options->live && remaining <= 0;
        double elapsed = paused ? paused_at - start : now - start;
        frame = scene_render(scene, finished ? options->duration : elapsed,
                             time(NULL), paused, snowfall, options->live);
        if (size_changed(window)) {
            break;
        }
        if (!repaint(frame, previous, width, height, mode)) {
            return 1;
        }
        if (finished) {
            break;
        }

        double frame_time = paused ? 0.12 : 1.0 / 24.0;
        if (!options->live && remaining < frame_time) {
            frame_time = remaining;
        }
        double wait = now + frame_time - monotonic_seconds();
        int timeout_ms = wait > 0 ? (int)(wait * 1000 + 0.5) : 0;
        if (!options->live) {
            poll(NULL, 0, timeout_ms);
            continue;
        }
        int key = read_key(timeout_ms);
        if (key == 3) {
            return 130;
        }
        if (key == 'q' || key == 'Q' || key == 27 || key == KEY_EOF) {
            break;
        }
        if (key == 's' || key == 'S') {
            snowfall = !snowfall;
        }
        if (key == ' ') {
            double pressed_at = monotonic_seconds();
            if (paused) {
                start += pressed_at - paused_at;
            } else {
                paused_at = pressed_at;
            }
            paused = !paused;
        }
    }
    return interrupted_by ? 128 + interrupted_by : 0;
}

static int live_run(Scene *scene, int width, int height, WindowSize window,
                    ColorMode mode, const TerminalOptions *options)
{
    static const int signals[] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT, SIGTSTP};
    struct sigaction previous[sizeof signals / sizeof *signals];
    struct sigaction handler = {.sa_handler = record_signal};
    sigemptyset(&handler.sa_mask);
    interrupted_by = 0;
    size_t installed = 0;
    for (; installed < sizeof signals / sizeof *signals; ++installed) {
        if (sigaction(signals[installed], &handler, &previous[installed]) != 0) {
            break;
        }
    }

    int result = 1;
    struct termios original;
    int tty_fd = options->live ? STDIN_FILENO : STDOUT_FILENO;
    if (installed == sizeof signals / sizeof *signals &&
        tcgetattr(tty_fd, &original) == 0) {
        struct termios direct = original;
        // Echoed keystrokes could displace the cursor while we repaint.
        direct.c_lflag &= (tcflag_t)~(ECHO | ECHONL);
        if (options->live) {
            direct.c_lflag &= (tcflag_t)~ICANON;
            direct.c_cc[VMIN] = 1;
            direct.c_cc[VTIME] = 0;
        }
        if (tcsetattr(tty_fd, TCSANOW, &direct) == 0) {
            if (!interrupted_by) {
                result = animate(scene, width, height, window, mode, options);
            }
            tcsetattr(tty_fd, TCSANOW, &original);
        }
    }

    if (interrupted_by) {
        result = 128 + interrupted_by;
    }
    while (installed > 0) {
        --installed;
        sigaction(signals[installed], &previous[installed], NULL);
    }
    return result;
}

int terminal_run(const TerminalOptions *options)
{
    const char *term = getenv("TERM");
    bool tty = isatty(STDOUT_FILENO);
    bool ansi = tty && term && *term && strcmp(term, "dumb");
    ColorMode mode = terminal_colors(options, term);
    bool ascii = options->ascii || !mode || !unicode_supported();
    WindowSize window = tty ? window_size() : (WindowSize){MAX_WIDTH + 1, MAX_HEIGHT + 2};
    int width = window.columns - 1;
    int height = window.lines - 2;
    if (width > MAX_WIDTH) {
        width = MAX_WIDTH;
    }
    if (height > MAX_HEIGHT) {
        height = MAX_HEIGHT;
    }
    if (width < MIN_WIDTH || height < MIN_HEIGHT) {
        return puts("snowfetch needs 27 columns and 12 rows") < 0;
    }

    Scene *scene = scene_create(width, height, options->seed, ascii);
    if (!scene) {
        fputs("snowfetch could not allocate the scene\n", stderr);
        return 1;
    }
    int result;
    if (options->still || !ansi || !can_control_tty(STDOUT_FILENO) ||
        (options->live && (!isatty(STDIN_FILENO) || !can_control_tty(STDIN_FILENO)))) {
        const Cell *frame = scene_render(scene, 0, time(NULL), false, true, false);
        result = !print_frame(frame, width, height, mode, false);
    } else {
        result = live_run(scene, width, height, window, mode, options);
    }
    scene_destroy(scene);
    return result;
}
