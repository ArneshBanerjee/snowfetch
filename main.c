#define _POSIX_C_SOURCE 200809L

#include "terminal.h"

#include <getopt.h>
#include <inttypes.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define VERSION "0.2.0"
#define INTRO_SECONDS 2.6

static void show_help(void)
{
    puts("Usage: snowfetch [--still | --live] [--ascii] [--no-color] [--seed NUMBER]\n"
         "\n"
         "Play a short Christmas scene inline and leave the final frame above your prompt.\n"
         "\n"
         "  --still       Print one frame and return immediately\n"
         "  --live        Keep animating inline until you quit\n"
         "  --ascii       Use ASCII glyphs\n"
         "  --no-color    Use plain ASCII without color\n"
         "  --seed NUMBER Reuse a particular scene layout\n"
         "  --version     Print the version\n"
         "  -h, --help    Show this help\n"
         "\n"
         "In live mode, Space pauses, S toggles snow, and Q or Esc quits.");
}

static uint32_t default_seed(void)
{
    struct timespec now = {0};
    clock_gettime(CLOCK_REALTIME, &now);
    uint32_t seed = (uint32_t)now.tv_sec ^ (uint32_t)now.tv_nsec;
    return seed ^ ((uint32_t)getpid() * UINT32_C(2654435761));
}

static bool is_digit(char ch)
{
    return ch >= '0' && ch <= '9';
}

static bool parse_seed(const char *text, uint32_t *seed)
{
    bool negative = *text == '-';
    if (negative || *text == '+')
        ++text;
    if (!is_digit(*text))
        return false;

    /* A seed uses the low 32 bits of the supplied integer. */
    uint32_t value = 0;
    for (; *text; ++text) {
        if (*text == '_' && is_digit(text[1]))
            continue;
        if (!is_digit(*text))
            return false;
        value = value * UINT32_C(10) + (uint32_t)(*text - '0');
    }
    *seed = negative ? UINT32_C(0) - value : value;
    return true;
}

int main(int argc, char **argv)
{
    enum { STILL = 256, LIVE, ASCII, NO_COLOR, SEED, SHOW_VERSION };
    static const struct option flags[] = {
        {"help", no_argument, NULL, 'h'},
        {"still", no_argument, NULL, STILL},
        {"live", no_argument, NULL, LIVE},
        {"ascii", no_argument, NULL, ASCII},
        {"no-color", no_argument, NULL, NO_COLOR},
        {"seed", required_argument, NULL, SEED},
        {"version", no_argument, NULL, SHOW_VERSION},
        {NULL, 0, NULL, 0},
    };

    TerminalOptions options = {.duration = INTRO_SECONDS, .seed = default_seed()};
    int flag;
    while ((flag = getopt_long(argc, argv, "h", flags, NULL)) != -1) {
        switch (flag) {
        case STILL:
            options.still = true;
            break;
        case LIVE:
            options.live = true;
            break;
        case ASCII:
            options.ascii = true;
            break;
        case NO_COLOR:
            options.no_color = true;
            break;
        case SEED:
            if (!parse_seed(optarg, &options.seed)) {
                fprintf(stderr, "snowfetch: --seed expects an integer\n");
                return 2;
            }
            break;
        case 'h':
            show_help();
            return 0;
        case SHOW_VERSION:
            puts("snowfetch " VERSION);
            return 0;
        default:
            fprintf(stderr, "Run snowfetch --help for usage.\n");
            return 2;
        }
    }

    if (optind < argc) {
        fprintf(stderr, "snowfetch: unexpected argument %s\n", argv[optind]);
        return 2;
    }
    if (options.still && options.live) {
        fprintf(stderr, "snowfetch: choose either --still or --live\n");
        return 2;
    }
    return terminal_run(&options);
}
