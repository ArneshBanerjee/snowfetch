"""The North Pole in terminal pixels (two vertical pixels per character)."""

from datetime import datetime
from math import cos, hypot, pi, sin
from random import Random

from snowfetch_sprites import SLEIGH, SLEIGH_PALETTE, SLEIGH_SMALL


INK = (10, 20, 40)
RULE = (37, 58, 84)
LABEL = (144, 177, 200)
FROST = (218, 238, 247)
GOLD = (255, 210, 126)
ASCII_SPRITE = {"█": "#", "▀": "^", "▄": "_", "─": "-", "╱": "/", "╲": "\\",
                "●": "o", "•": ".", "▪": "*", "◆": "*", "·": "."}
ASCII_RAMP = " .:-=+*#%@"
HALF_BLOCK = "▀"


def mix(first, second, amount):
    return tuple(round(a + (b - a) * amount) for a, b in zip(first, second))


def point(pixels, x, y, color):
    if 0 <= y < len(pixels) and 0 <= x < len(pixels[0]):
        pixels[y][x] = color


def span(pixels, y, left, right, color):
    if 0 <= y < len(pixels):
        start = max(0, left)
        end = min(len(pixels[0]), right + 1)
        if start < end:
            pixels[y][start:end] = [color] * (end - start)


def polygon(pixels, vertices, color):
    """Fill each scanline between polygon edges."""
    edges = tuple(zip(vertices, vertices[1:] + vertices[:1]))
    start = max(0, min(y for _, y in vertices))
    end = min(len(pixels), max(y for _, y in vertices) + 1)
    for y in range(start, end):
        intersections = sorted(
            round(x1 + (x2 - x1) * (y - y1) / (y2 - y1))
            for (x1, y1), (x2, y2) in edges
            if min(y1, y2) <= y < max(y1, y2)
        )
        for left, right in zip(intersections[::2], intersections[1::2]):
            span(pixels, y, left, right, color)


def line(pixels, x1, y1, x2, y2, color):
    distance = max(abs(x2 - x1), abs(y2 - y1), 1)
    for step in range(distance + 1):
        t = step / distance
        point(pixels, round(x1 + (x2 - x1) * t), round(y1 + (y2 - y1) * t), color)


def christmas_countdown(now, compact):
    if (now.month, now.day) == (12, 25):
        return "Merry Xmas!" if compact else "Merry Christmas!"
    year = now.year + ((now.month, now.day) > (12, 25))
    remaining = datetime(year, 12, 25, tzinfo=now.tzinfo) - now
    hours, seconds = divmod(remaining.seconds, 3600)
    minutes, seconds = divmod(seconds, 60)
    if compact:
        return f"{remaining.days}d to Xmas"
    return f"{remaining.days}d {hours:02}h {minutes:02}m {seconds:02}s to Christmas"


class Scene:
    def __init__(self, width, height, seed=25, ascii_only=False):
        self.width = width
        self.height = height
        self.ascii_only = ascii_only
        self.margin = 2 if height >= 18 else 1
        self.pixel_height = (height - 2 * self.margin) * 2
        self.random = Random(seed)
        self.lights = []
        self.windows = []
        self.tree_star = None
        self.chimney = None
        self.sleigh = SLEIGH if width >= 78 and height >= 24 else SLEIGH_SMALL
        self.sleigh_width = max(len(row) for pose in self.sleigh for row in pose)
        self.sleigh_height = max(len(pose) for pose in self.sleigh)
        self.sky = self.draw_sky()
        self.stars = self.make_stars()
        self.draw_landscape(self.sky)
        self.draw_cabin(self.sky)
        self.draw_tree(self.sky)
        self.snow = [
            (self.random.randrange(width), self.random.randrange(self.pixel_height),
             self.random.uniform(1.7, 7.5), self.random.uniform(0, 2 * pi))
            for _ in range(max(12, int(width * self.pixel_height * 0.0105)))
        ]

    def draw_sky(self):
        width, height = self.width, self.pixel_height
        moon_x, moon_y = round(width * 0.80), max(4, round(height * 0.21))
        radius = max(2, min(8, round(height * 0.104), width // 11))
        craters = ((-0.40, -0.16, 0.26), (-0.12, 0.35, 0.20),
                   (0.39, 0.15, 0.23), (0.20, -0.45, 0.12))
        pixels = []
        for y in range(height):
            sky = mix((9, 19, 43), (59, 86, 126), min(1, y / (height * 0.70)))
            row = []
            for x in range(width):
                dx, dy = (x - moon_x) / radius, (y - moon_y) / radius
                distance = hypot(dx, dy)
                if distance <= 1:
                    surface = mix((244, 242, 215), (156, 189, 211), (dy + 1) * 0.29)
                    if any(hypot(dx - cx, dy - cy) < size for cx, cy, size in craters):
                        surface = mix(surface, (108, 153, 183), 0.39)
                    color = surface
                else:
                    glow = max(0, 1 - (distance - 1) / 3)
                    color = mix(sky, (104, 144, 168), glow ** 2 * 0.34)
                row.append(color)
            pixels.append(row)
        self.moon = (moon_x, moon_y, radius)
        return pixels

    def make_stars(self):
        moon_x, moon_y, radius = self.moon
        stars = []
        for _ in range(max(10, int(self.width * self.pixel_height * 0.008))):
            x = self.random.randrange(self.width)
            y = self.random.randrange(max(1, int(self.pixel_height * 0.53)))
            if hypot(x - moon_x, y - moon_y) > radius + 3:
                stars.append((x, y, self.random.uniform(0, 2 * pi)))
        return stars

    def draw_landscape(self, pixels):
        width, height = self.width, self.pixel_height
        mountains = (
            ((-0.10, 0.51), (0.08, 0.34), (0.21, 0.49), (0.39, 0.39), (0.56, 0.54),
             (0.70, 0.37), (0.87, 0.46), (0.96, 0.39), (1.10, 0.48)),
            ((-0.10, 0.64), (0.07, 0.51), (0.15, 0.55), (0.28, 0.45), (0.44, 0.59),
             (0.58, 0.47), (0.69, 0.56), (0.83, 0.49), (1.10, 0.59)),
        )
        for peaks, color, cap in zip(mountains, ((52, 76, 110), (33, 57, 90)),
                                     ((109, 139, 170), (73, 104, 140))):
            ridge = tuple((round(x * width), round(y * height)) for x, y in peaks)
            polygon(pixels, ridge + ((width, height), (0, height)), color)
            for start, peak, end in zip(ridge[::2], ridge[1::2], ridge[2::2]):
                x, y = peak
                snow_x = max(2, round(min(x - start[0], end[0] - x) * 0.56))
                if start[0] != x and end[0] != x:
                    left_y = round(y + (start[1] - y) * snow_x / (x - start[0]))
                    right_y = round(y + (end[1] - y) * snow_x / (end[0] - x))
                    polygon(pixels, ((x, y), (x + snow_x, right_y + 1),
                                     (x + snow_x // 3, right_y), (x, right_y + 2),
                                     (x - snow_x // 3, left_y), (x - snow_x, left_y + 1)), cap)
        for i in range(0, width, 3):
            x = min(width - 1, i + self.random.randrange(3))
            base = round(height * 0.70) + self.random.randrange(2)
            pine_height = self.random.randint(3, max(3, height // 9))
            self.draw_pine(pixels, x, base, pine_height, (31, 61, 81), (47, 77, 99))

        for x in range(width):
            phase = x / width * 2 * pi
            far = round(height * 0.68 + 1.5 * sin(phase + 0.52))
            drift = round(height * 0.81 + 2.0 * sin(phase - 0.25))
            foreground = round(height * 0.92 + 2.0 * sin(phase + 1.50))
            for y in range(far, height):
                color = (99, 135, 167)
                if y >= drift:
                    color = (148, 181, 205) if y == drift else (97, 137, 177)
                if y >= foreground:
                    color = (138, 174, 207) if y == foreground else (71, 112, 158)
                if y == far:
                    color = (129, 161, 185)
                pixels[y][x] = color

        for _ in range(max(5, width // 2)):
            y = self.random.randrange(round(height * .74), height)
            x = self.random.randrange(width)
            color = mix(pixels[y][x], FROST, self.random.uniform(0.08, 0.23))
            span(pixels, y, x, x + self.random.randrange(3), color)

        pines = ((.06, .79, .21), (.13, .77, .13), (.47, .73, .12),
                 (.53, .76, .18), (.88, .76, .13), (.95, .81, .22))
        for x, y, size in pines:
            self.draw_pine(pixels, round(width * x), round(height * y),
                           max(3, round(height * size)), (24, 65, 79), (91, 139, 159))

    def draw_pine(self, pixels, x, base, height, needle, snow):
        top = base - height
        for offset, fraction in ((0, .53), (.28, .54), (.54, .46)):
            peak = top + round(offset * height)
            bottom = min(base, peak + max(2, round(fraction * height)))
            radius = max(1, round((bottom - peak) * 0.49))
            polygon(pixels, ((x, peak), (x + radius, bottom), (x - radius, bottom)), needle)
            line(pixels, x, peak, x + radius - 1, bottom - 1, snow)
        point(pixels, x, base, (83, 85, 104))

    def draw_cabin(self, pixels):
        width, height = self.width, self.pixel_height
        x, y = round(width * 0.74), round(height * 0.84)
        half = max(4, min(15, round(width * 0.12)))
        body = max(3, round(height * .15))
        roof = max(2, round(body * .93))
        eave, peak = y - body, y - body - roof

        span(pixels, y + 1, x - half - 4, x + half + 4, (62, 99, 139))
        for row in range(eave, y + 1):
            span(pixels, row, x - half, x + half, (109, 62, 58) if row % 2 else (133, 77, 66))
            span(pixels, row, x + half - half // 3, x + half, (83, 52, 60))
        ridge = x - half // 3
        chimney = x + half // 2
        for row in range(peak - 1, eave + 1):
            span(pixels, row, chimney, chimney + 1, (133, 81, 74))
        span(pixels, peak - 1, chimney - 1, chimney + 2, (180, 197, 205))
        self.chimney = (chimney + 1, peak - 2)

        roof_left, roof_right = x - half - 2, x + half + 2
        polygon(pixels, ((ridge, peak), (roof_right, eave + 1),
                         (roof_left, eave + 1)), (67, 72, 100))
        polygon(pixels, ((ridge, peak), (roof_right, eave),
                         (roof_left, eave)), (164, 193, 210))
        line(pixels, ridge, peak, roof_left, eave - 1, (224, 237, 240))
        line(pixels, ridge, peak, roof_right, eave - 1, (201, 220, 231))
        span(pixels, eave + 1, x - half - 1, x + half + 1, (49, 47, 70))
        point(pixels, ridge, eave - 1, (255, 187, 102))

        window_y = min(y - 2, max(eave + 2, round(y - body * .60)))
        for window_x in (x - half + 2, x + half - 4):
            span(pixels, window_y - 1, window_x - 1, window_x + 3, (75, 50, 59))
            for row in range(window_y, y):
                span(pixels, row, window_x - 1, window_x + 3, (82, 50, 53))
                span(pixels, row, window_x, window_x + 2, (250, 179, 92))
                self.windows.append((window_x, row, (254, 213, 130)))
                self.windows.append((window_x + 2, row, (249, 162, 75)))
                point(pixels, window_x + 1, row, (169, 108, 64))
            span(pixels, y, window_x - 1, window_x + 3, (173, 122, 105))
        door = x - 1
        for row in range(window_y, y + 1):
            span(pixels, row, door, door + 2, (65, 48, 61))
        point(pixels, door + 2, y - 1, GOLD)
        span(pixels, y + 1, door - 1, door + 3, (170, 188, 200))

    def draw_tree(self, pixels):
        width, height = self.width, self.pixel_height
        x, y = round(width * .28), round(height * .88)
        size = max(6, min(52, round(height * .55)))
        spread = min(round(size * .64), max(4, round(width * .22)))
        top = y - size
        trunk = max(1, spread // 7)
        for row in range(y - 3, y + 2):
            span(pixels, row, x - trunk, x + trunk, (105, 68, 64))
            point(pixels, x - trunk, row, (155, 103, 81))
        span(pixels, y + 2, x - spread, x + spread, (65, 104, 149))
        foliage = set()
        scales = ((.00, .41, .42), (.22, .58, .61), (.40, .76, .82), (.56, .94, 1.))
        for start, end, full_width in scales:
            peak, bottom = top + round(size * start), top + round(size * end)
            radius = max(2, round(spread * full_width))
            for row in range(peak, bottom + 1):
                progress = (row - peak) / max(1, bottom - peak)
                half = round(radius * progress)
                for column in range(x - half, x + half + 1):
                    side = (column - x) / max(1, half)
                    random = self.random.random()
                    if row == bottom and (abs(side) > .82 or random < .18):
                        continue
                    shade = .43 + side * .20 + random * .22 - (progress ** 4) * .35
                    needle = mix((12, 58, 57), (53, 152, 113), shade)
                    if (side > .32 and random > .81) or (row > peak + 1 and abs(side) > .77 and random > .48):
                        needle = mix(needle, (132, 187, 167), .37 + random * .24)
                    point(pixels, column, row, needle)
                    foliage.add((column, row))

        for fraction, direction in ((.31, 1), (.51, -1), (.69, 1), (.83, -1)):
            center = top + round(size * fraction)
            for column in range(x - spread, x + spread + 1):
                offset = (column - x) / spread
                row = center + round(direction * offset * size * .14 + (1 - offset ** 2) * size * .05)
                if (column, row) in foliage:
                    point(pixels, column, row, (169, 148, 78))
                    if (column + center) % 3 == 0:
                        self.lights.append((column, row, GOLD, self.random.uniform(0, 2 * pi)))

        ornaments = ((242, 80, 118), (255, 174, 91), (118, 226, 210), (245, 224, 191))
        for column, row in sorted(foliage, key=lambda xy: (xy[1], xy[0])):
            if self.random.random() < .068:
                color = self.random.choice(ornaments)
                self.lights.append((column, row, color, self.random.uniform(0, 2 * pi)))
        self.tree_star = (x, top - 3)

        for dx, dy, gift_width, red in ((-.54, 0, .37, True), (.22, 0, .35, False),
                                         (.51, 2, .35, True), (-.30, 3, .39, False)):
            box_x = x + round(spread * dx)
            box_y = y - 3 + dy
            box_width = max(3, round(spread * gift_width))
            box_height = max(2, min(4, size // 8))
            paper = (188, 60, 93) if red else (49, 135, 139)
            lid = (233, 98, 121) if red else (87, 182, 169)
            for row in range(box_y, box_y + box_height):
                span(pixels, row, box_x, box_x + box_width - 1, lid if row == box_y else paper)
                point(pixels, box_x + box_width // 2, row, GOLD)
            if box_width >= 5:
                point(pixels, box_x + box_width // 2 - 1, box_y - 1, GOLD)
                point(pixels, box_x + box_width // 2 + 1, box_y - 1, GOLD)

    def animate_pixels(self, pixels, elapsed):
        for x, y, phase in self.stars:
            # A ridge drawn over a low star occludes it.
            if pixels[y][x][0] < 44:
                brightness = (1 + sin(elapsed * 1.5 + phase)) / 2
                point(pixels, x, y, mix(pixels[y][x], (174, 213, 231), .20 + brightness * .52))
        for x, y, color, phase in self.lights:
            brightness = (1 + sin(elapsed * 3.4 + phase)) / 2
            point(pixels, x, y, mix((51, 83, 67), color, .37 + brightness * .63))
        for index, (x, y, color) in enumerate(self.windows):
            brightness = sin(elapsed * 3 + index * .4) * .12 + .86
            point(pixels, x, y, mix((131, 72, 55), color, brightness))

        x, y = self.tree_star
        glow = (1 + sin(elapsed * 2.8)) / 2
        for dx in range(-3, 4):
            for dy in range(-3, 4):
                distance = hypot(dx, dy)
                if distance <= 3 and 0 <= y + dy < self.pixel_height and 0 <= x + dx < self.width:
                    base = pixels[y + dy][x + dx]
                    point(pixels, x + dx, y + dy, mix(base, GOLD, (.28 + glow * .13) / (distance + .8)))
        for distance in (-2, -1, 1, 2):
            beam = mix((157, 120, 88), GOLD, .55 + glow * .43)
            point(pixels, x + distance, y, beam)
            point(pixels, x, y + distance, beam)
        point(pixels, x, y, (255, 252, 197))

        x, y = self.chimney
        for i in range(4):
            age = (elapsed * .8 + i) % 4
            drift = round(age * 1.25 + sin(age * 2 + elapsed) * .72)
            column, row = x + drift, y - round(age * 1.7)
            if 0 <= row < self.pixel_height and 0 <= column < self.width:
                base = pixels[row][column]
                point(pixels, column, row, mix(base, FROST, .34 - age * .065))

    def pixel_cell(self, upper, lower):
        if self.ascii_only:
            # Treat the midnight sky as negative space in monochrome output.
            upper_light = (upper[0] * 3 + upper[1] * 6 + upper[2]) // 10
            lower_light = (lower[0] * 3 + lower[1] * 6 + lower[2]) // 10
            peak = max(upper_light, lower_light)
            shade = max(0, min(9, (peak - 44) // 20))
            return ASCII_RAMP[shade], upper if upper_light >= lower_light else lower, INK
        if upper == lower:
            return " ", upper, lower
        return HALF_BLOCK, upper, lower

    def draw_sleigh(self, cells, pixels, elapsed):
        loop = self.width + self.sleigh_width + max(12, self.width // 4)
        start = min(round(self.width * .39), self.width - self.sleigh_width - 1)
        x = round((elapsed * max(5.2, self.width * .10) + start + self.sleigh_width) % loop) - self.sleigh_width
        flight_band = max(0, self.pixel_height // 2 - self.sleigh_height)
        # Bob only where the sleigh fits between the header and the treetop.
        height = max(0, min(flight_band, round(self.pixel_height * .065 + sin(elapsed * 1.56))))
        pose = self.sleigh[int(elapsed * 4) % len(self.sleigh)]
        for index in range(1, 12):
            dx = x - index * 2
            dy = height + len(pose) - 2 - round(sin(index * .60 + elapsed) * .75)
            if 0 <= dx < self.width and 0 <= dy < len(pixels) // 2 and (index + int(elapsed * 8)) % 3:
                bg = pixels[dy * 2 + 1][dx]
                cells[dy][dx] = ("." if self.ascii_only else "·", mix(bg, GOLD, .78 - index * .047), INK if self.ascii_only else bg)
        for dy, row in enumerate(pose, start=height):
            if dy >= len(cells):
                break
            for dx, token in enumerate(row, start=x):
                if token != " " and 0 <= dx < self.width:
                    glyph, color = SLEIGH_PALETTE[token]
                    if self.ascii_only:
                        glyph = ASCII_SPRITE.get(glyph, glyph if glyph.isascii() else "*")
                    bg = pixels[dy * 2 + (glyph == HALF_BLOCK)][dx]
                    cells[dy][dx] = (glyph, color, INK if self.ascii_only else bg)

    def draw_snow(self, cells, pixels, elapsed):
        choices = (".", ".", "+" if self.ascii_only else "✧")
        available = " .:" if self.ascii_only else " " + HALF_BLOCK
        for index, (origin_x, origin_y, speed, phase) in enumerate(self.snow):
            x = round(origin_x + elapsed * (speed * .34 + .38) +
                      1.9 * sin(elapsed * .87 + phase)) % self.width
            y = int(origin_y + elapsed * speed) % self.pixel_height
            bg = pixels[y][x]
            # Leave highlights in the moon, ornaments and sleigh readable.
            if cells[y // 2][x][0] not in available:
                continue
            color = mix(bg, FROST, min(.97, .42 + speed * .065))
            glyph = choices[index % len(choices)]
            if glyph == "." and not self.ascii_only and y % 2 == 0:
                glyph = "·"
            cells[y // 2][x] = (glyph, color, INK if self.ascii_only else bg)

    def frame(self, elapsed, now, paused=False, snowfall=True):
        pixels = [row[:] for row in self.sky]
        self.animate_pixels(pixels, elapsed)
        cells = [
            [self.pixel_cell(upper, lower) for upper, lower in zip(pixels[y], pixels[y + 1])]
            for y in range(0, self.pixel_height, 2)
        ]
        self.draw_sleigh(cells, pixels, elapsed)
        if snowfall:
            self.draw_snow(cells, pixels, elapsed)

        header = self.interface_row()
        footer = self.interface_row()
        self.label(header, 1, "snowfetch", GOLD)
        if self.width >= 59:
            place = "  /  NORTH POLE" if self.ascii_only else "  ·  NORTH POLE"
            self.label(header, 10, place, LABEL)
        countdown = christmas_countdown(now, self.width < 43)
        self.label(header, self.width - len(countdown) - 1, countdown, FROST)

        status = "Paused" if paused else "Snowing" if snowfall else "Snow off"
        icon = "*" if self.ascii_only else "❄"
        self.label(footer, 1, f"{icon}  {status}", GOLD if paused else LABEL)
        motion = "resume" if paused else "pause"
        controls = f"Space {motion}   S snow   Q quit"
        if self.width < len(controls) + 15:
            controls = "S snow  Q quit" if self.width >= 29 else "Q quit"
        self.label(footer, self.width - len(controls) - 1, controls, LABEL)
        if self.margin == 1:
            return [header, *cells, footer]
        rule = self.interface_row("-" if self.ascii_only else "─")
        return [header, rule, *cells, rule, footer]

    def interface_row(self, glyph=" "):
        return [(glyph, RULE, INK)] * self.width

    @staticmethod
    def label(row, x, text, color):
        for column, glyph in enumerate(text, start=x):
            if 0 <= column < len(row):
                row[column] = (glyph, color, INK)
