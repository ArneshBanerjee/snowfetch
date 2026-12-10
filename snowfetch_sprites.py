"""Terminal-cell artwork for Santa's sleigh and the reindeer."""

# Each palette entry specifies keys for a full, upper, and lower block.
SLEIGH_PALETTE = {
    key: (glyph, color)
    for keys, color in (
        ("Ss1", (243, 78, 103)),    # coat and sleigh trim
        ("Rr2", (164, 42, 77)),     # sleigh panels
        ("P 3", (248, 182, 143)),   # Santa's face
        ("Ww4", (253, 242, 224)),   # fur
        ("Oo6", (246, 190, 94)),    # brass runners and ribbon
        (" y7", (174, 112, 60)),    # reins
        (" g8", (40, 155, 132)),    # green gift wrap
        ("  9", (174, 116, 216)),   # purple gift wrap
        ("Bb0", (203, 139, 92)),    # reindeer coats
        ("Dd!", (139, 84, 61)),     # reindeer shading
        ("Aa@", (235, 184, 125)),   # antlers and muzzles
        ("N *", (255, 81, 91)),     # Rudolph's nose
        (" k:", (69, 48, 54)),      # eyes and hooves
    )
    for key, glyph in zip(keys, "█▀▄")
    if key != " "
}

_SLEIGH_TOP = (
    "     w1SS1            @  @         A@ A @",
    "      WwwP3           aA@A@A        aAAaa",
    " 9   2rWPWW 4          @Ak00      00AB@AA*",
    "8o88 RSSRSrssyyyyyy!!BBBBaaad777dBBBBBd",
)

SLEIGH = (
    (
        *_SLEIGH_TOP,
        "gggg1SSRSS2111      bDddD        d0!d",
        "rRRRRRRRRRRSs      !b     b!       :b",
        "  o66666O6666Oo    k       k",
    ),
    (
        *_SLEIGH_TOP,
        "gggg1SSRSS2111      BddDd        0d  d 0",
        "rRRRRRRRRRRSs        bD0        :       :",
        "  o66666O6666Oo       kk",
    ),
)

_SLEIGH_SMALL_TOP = (
    "   wSS1           a@A@@",
    "   wWP3           @Ak0",
    "89 RwwS2w777777!!ABBaaN",
)

SLEIGH_SMALL = (
    (
        *_SLEIGH_SMALL_TOP,
        "SSSSRRRRSs      Ddd!",
        " o6666O66o     b    b",
    ),
    (
        *_SLEIGH_SMALL_TOP,
        "SSSSRRRRSs     !ddD",
        " o6666O66o      b:",
    ),
)
