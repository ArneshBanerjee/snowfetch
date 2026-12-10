#ifndef SNOWFETCH_SPRITES_H
#define SNOWFETCH_SPRITES_H

/* Each mask token selects a color and which half of the cell to paint. */
typedef enum { FULL, UPPER, LOWER } SpritePart;

typedef struct {
    Color color;
    SpritePart part;
} SpriteInk;

#define INKS(full, upper, lower, r, g, b) \
    [full] = {RGB(r, g, b), FULL}, \
    [upper] = {RGB(r, g, b), UPPER}, \
    [lower] = {RGB(r, g, b), LOWER}

static const SpriteInk sleigh_ink[128] = {
    INKS('S', 's', '1', 243, 78, 103),   /* Santa's coat and sleigh trim */
    INKS('R', 'r', '2', 164, 42, 77),    /* sleigh panels */
    ['P'] = {RGB(248, 182, 143), FULL},
    ['3'] = {RGB(248, 182, 143), LOWER},
    INKS('W', 'w', '4', 253, 242, 224),  /* fur */
    INKS('O', 'o', '6', 246, 190, 94),   /* brass runners and ribbon */
    ['y'] = {RGB(174, 112, 60), UPPER},
    ['7'] = {RGB(174, 112, 60), LOWER},
    ['g'] = {RGB(40, 155, 132), UPPER},
    ['8'] = {RGB(40, 155, 132), LOWER},
    ['9'] = {RGB(174, 116, 216), LOWER},
    INKS('B', 'b', '0', 203, 139, 92),   /* reindeer coats */
    INKS('D', 'd', '!', 139, 84, 61),    /* reindeer shading */
    INKS('A', 'a', '@', 235, 184, 125),  /* antlers and muzzles */
    ['N'] = {RGB(255, 81, 91), FULL},
    ['*'] = {RGB(255, 81, 91), LOWER},
    ['k'] = {RGB(69, 48, 54), UPPER},
    [':'] = {RGB(69, 48, 54), LOWER},
};

#undef INKS

enum { SLEIGH_POSES = 2, MAX_SLEIGH_ROWS = 7 };

typedef struct {
    int width;
    int height;
    const char *poses[SLEIGH_POSES][MAX_SLEIGH_ROWS];
} SleighSprite;

#define LARGE_SLEIGH_TOP \
    "     w1SS1            @  @         A@ A @", \
    "      WwwP3           aA@A@A        aAAaa", \
    " 9   2rWPWW 4          @Ak00      00AB@AA*", \
    "8o88 RSSRSrssyyyyyy!!BBBBaaad777dBBBBBd"

static const SleighSprite large_sleigh = {
    .width = 42,
    .height = 7,
    .poses = {
        {LARGE_SLEIGH_TOP,
         "gggg1SSRSS2111      bDddD        d0!d",
         "rRRRRRRRRRRSs      !b     b!       :b",
         "  o66666O6666Oo    k       k"},
        {LARGE_SLEIGH_TOP,
         "gggg1SSRSS2111      BddDd        0d  d 0",
         "rRRRRRRRRRRSs        bD0        :       :",
         "  o66666O6666Oo       kk"},
    },
};

#undef LARGE_SLEIGH_TOP

#define INLINE_SLEIGH_TOP \
    "   wSS1           a@A@@       a@A@@", \
    "   wWP3           @Ak0        @Ak0", \
    "89 RwwS2w777777!!ABBaa77777!!ABBaaN"

static const SleighSprite inline_sleigh = {
    .width = 35,
    .height = 5,
    .poses = {
        {INLINE_SLEIGH_TOP,
         "SSSSRRRRSs      Ddd!        Ddd!",
         " o6666O66o     b    b       b    b"},
        {INLINE_SLEIGH_TOP,
         "SSSSRRRRSs     !ddD        !ddD",
         " o6666O66o      b:           b:"},
    },
};

#undef INLINE_SLEIGH_TOP

#define SMALL_SLEIGH_TOP \
    "   wSS1           a@A@@", \
    "   wWP3           @Ak0", \
    "89 RwwS2w777777!!ABBaaN"

static const SleighSprite small_sleigh = {
    .width = 23,
    .height = 5,
    .poses = {
        {SMALL_SLEIGH_TOP,
         "SSSSRRRRSs      Ddd!",
         " o6666O66o     b    b"},
        {SMALL_SLEIGH_TOP,
         "SSSSRRRRSs     !ddD",
         " o6666O66o      b:"},
    },
};

#undef SMALL_SLEIGH_TOP
#endif
