#ifndef SNOWFETCH_TERMINAL_H
#define SNOWFETCH_TERMINAL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool still;
    bool live;
    bool ascii;
    bool no_color;
    double duration;
    uint32_t seed;
} TerminalOptions;

int terminal_run(const TerminalOptions *options);

#endif
