"""Terminal input and output for snowfetch."""

from argparse import ArgumentParser
from contextlib import contextmanager
from datetime import datetime
from functools import lru_cache
import os
import re
import secrets
import select
import signal
import sys
import termios
import time
import tty

from snowfetch_scene import Scene


VERSION = "0.1.0"
MIN_WIDTH = 26
MIN_HEIGHT = 12
DEFAULT_WIDTH = 100
DEFAULT_HEIGHT = 30
FRAME_INTERVAL = 1 / 24

ESC = "\x1b["
RESET = f"{ESC}0m"
CLEAR = f"{ESC}2J"
ENTER_SCREEN = f"{ESC}?1049h{ESC}?25l{CLEAR}"
LEAVE_SCREEN = f"{RESET}{ESC}?25h{ESC}?1049l"
KEY_SEQUENCE = re.compile(rb"\x1b(?:\[[0-?]*[ -/]*[@-~]|O[ -~])")

CUBE = (0, 95, 135, 175, 215, 255)
ANSI_PALETTE = (
    (0, 0, 0), (205, 0, 0), (0, 205, 0), (205, 205, 0),
    (0, 0, 238), (205, 0, 205), (0, 205, 205), (229, 229, 229),
    (127, 127, 127), (255, 0, 0), (0, 255, 0), (255, 255, 0),
    (92, 92, 255), (255, 0, 255), (0, 255, 255), (255, 255, 255),
)


def terminal_color_mode(term, no_color):
    if no_color or "NO_COLOR" in os.environ or term == "dumb":
        return 0
    if os.environ.get("COLORTERM", "").lower() in {"truecolor", "24bit"} or term.endswith("-direct"):
        return 24
    if term.endswith("-256color"):
        return 8
    return 4


def squared_distance(first, second):
    return sum((left - right) ** 2 for left, right in zip(first, second))


@lru_cache(maxsize=4096)
def palette_index(rgb, color_mode):
    if color_mode == 4:
        return min(range(16), key=lambda i: squared_distance(rgb, ANSI_PALETTE[i]))

    red, green, blue = (min(range(6), key=lambda i: abs(CUBE[i] - value)) for value in rgb)
    cube_color = (CUBE[red], CUBE[green], CUBE[blue])
    gray_level = max(0, min(23, round((sum(rgb) / 3 - 8) / 10)))
    gray = 8 + 10 * gray_level
    if squared_distance(rgb, (gray, gray, gray)) < squared_distance(rgb, cube_color):
        return 232 + gray_level
    return 16 + 36 * red + 6 * green + blue


@lru_cache(maxsize=8192)
def color_escape(foreground, background, color_mode):
    if color_mode == 24:
        fr, fg, fb = foreground
        br, bg, bb = background
        return f"{ESC}38;2;{fr};{fg};{fb};48;2;{br};{bg};{bb}m"

    foreground = palette_index(foreground, color_mode)
    background = palette_index(background, color_mode)
    if color_mode == 8:
        return f"{ESC}38;5;{foreground};48;5;{background}m"

    foreground = 30 + foreground if foreground < 8 else 90 + foreground - 8
    background = 40 + background if background < 8 else 100 + background - 8
    return f"{ESC}{foreground};{background}m"


def style_cells(cells, color_mode):
    if not color_mode:
        return "".join(cell[0] for cell in cells)

    parts = []
    last_colors = None
    for glyph, foreground, background in cells:
        colors = (foreground, background)
        if colors != last_colors:
            parts.append(color_escape(foreground, background, color_mode))
            last_colors = colors
        parts.append(glyph)
    return "".join(parts)


def changed_spans(row, old_row):
    if old_row is None:
        yield 0, row
        return

    start = None
    for column, (cell, old_cell) in enumerate(zip(row, old_row)):
        if cell != old_cell:
            if start is None:
                start = column
        elif start is not None:
            yield start, row[start:column]
            start = None
    if start is not None:
        yield start, row[start:]


def format_update(frame, previous_frame, color_mode):
    parts = []
    for row_index, row in enumerate(frame):
        old_row = previous_frame[row_index] if previous_frame is not None else None
        for start, cells in changed_spans(row, old_row):
            parts.append(f"{ESC}{row_index + 1};{start + 1}H")
            parts.append(style_cells(cells, color_mode))
    if color_mode and parts:
        parts.append(RESET)
    return "".join(parts)


def write_screen(output):
    sys.stdout.write(output)
    sys.stdout.flush()


def screen_size():
    try:
        columns, lines = os.get_terminal_size(sys.stdout.fileno())
    except OSError:
        return DEFAULT_WIDTH, DEFAULT_HEIGHT

    if not columns or not lines:
        return DEFAULT_WIDTH, DEFAULT_HEIGHT

    # Leave the last column free to avoid wrapping at the bottom of the screen.
    return max(1, columns - 1), lines


def resize_message(width):
    return f"Resize to {MIN_WIDTH + 1}x{MIN_HEIGHT}"[:width]


def show_still(width, height, seed, ascii_only, color_mode):
    if width < MIN_WIDTH or height < MIN_HEIGHT:
        write_screen(resize_message(width) + "\n")
        return

    scene = Scene(width, height, seed=seed, ascii_only=ascii_only)
    frame = scene.frame(0, datetime.now())
    if color_mode:
        rows = [style_cells(row, color_mode) + RESET for row in frame]
    else:
        rows = [style_cells(row, 0).rstrip() for row in frame]
    write_screen("\n".join(rows) + "\n")


def terminate(signum, _frame):
    raise SystemExit(128 + signum)


@contextmanager
def alternate_screen(input_fd):
    original_settings = termios.tcgetattr(input_fd)
    original_handler = signal.signal(signal.SIGTERM, terminate)
    entered = False
    try:
        tty.setcbreak(input_fd, termios.TCSANOW)
        entered = True
        write_screen(ENTER_SCREEN)
        yield
    finally:
        try:
            termios.tcsetattr(input_fd, termios.TCSANOW, original_settings)
        finally:
            try:
                if entered:
                    write_screen(LEAVE_SCREEN)
            finally:
                signal.signal(signal.SIGTERM, original_handler)


def read_keys(input_fd, timeout):
    if not select.select([input_fd], [], [], timeout)[0]:
        return b""
    keys = os.read(input_fd, 1024)
    if not keys:
        return b"q"

    # An escape key also starts arrow and function-key sequences.
    if keys.endswith(b"\x1b") and select.select([input_fd], [], [], 0.035)[0]:
        keys += os.read(input_fd, 1024)
    return KEY_SEQUENCE.sub(b"", keys)


def animate(input_fd, seed, ascii_only, color_mode):
    start = time.monotonic()
    next_frame = start
    paused_at = None
    snowfall = True
    size = None
    scene = None
    previous_frame = None

    while True:
        clock = time.monotonic()
        if clock >= next_frame:
            width, height = screen_size()
            output = ""
            if size != (width, height):
                size = (width, height)
                previous_frame = None
                output = CLEAR
                if width >= MIN_WIDTH and height >= MIN_HEIGHT:
                    scene = Scene(width, height, seed=seed, ascii_only=ascii_only)
                else:
                    scene = None
                    message = resize_message(width)
                    column = 1 + (width - len(message)) // 2
                    output += f"{ESC}{1 + height // 2};{column}H{message}"

            if scene is not None:
                elapsed = (paused_at if paused_at is not None else clock) - start
                frame = scene.frame(elapsed, datetime.now(), paused_at is not None, snowfall)
                output += format_update(frame, previous_frame, color_mode)
                previous_frame = frame

            if output:
                write_screen(output)
            next_frame = clock + (FRAME_INTERVAL if scene is not None and paused_at is None else 0.12)

        timeout = max(0, next_frame - time.monotonic())
        for key in read_keys(input_fd, timeout):
            if key in b"qQ\x1b":
                return 0
            if key == 3:
                return 130
            if key == ord(" "):
                clock = time.monotonic()
                if paused_at is None:
                    paused_at = clock
                else:
                    start += clock - paused_at
                    paused_at = None
                next_frame = clock
            if key in b"sS":
                snowfall = not snowfall
                next_frame = time.monotonic()


def parse_args(argv):
    parser = ArgumentParser(
        prog="snowfetch",
        description="A live Christmas scene for your terminal.",
        epilog="Keys: Space pauses, S toggles snow, and Q or Esc quits.",
    )
    parser.add_argument("--still", action="store_true", help="print one frame and exit")
    parser.add_argument("--ascii", action="store_true", help="use only ASCII characters")
    parser.add_argument("--no-color", action="store_true", help="use plain ASCII without color")
    parser.add_argument("--seed", type=int, help="repeat a particular scene layout")
    parser.add_argument("--version", action="version", version=f"%(prog)s {VERSION}")
    return parser.parse_args(argv)


def main(argv=None):
    args = parse_args(argv)
    term = os.environ.get("TERM", "")
    stdout_is_tty = sys.stdout.isatty()
    color_mode = terminal_color_mode(term, args.no_color) if stdout_is_tty else 0
    encoding = (sys.stdout.encoding or "").lower().replace("-", "")
    ascii_only = args.ascii or not color_mode or encoding != "utf8"
    seed = args.seed if args.seed is not None else secrets.randbits(32)
    interactive = stdout_is_tty and sys.stdin.isatty() and term != "dumb" and not args.still

    try:
        if interactive:
            input_fd = sys.stdin.fileno()
            with alternate_screen(input_fd):
                return animate(input_fd, seed, ascii_only, color_mode)

        width, height = screen_size()
        show_still(width, height, seed, ascii_only, color_mode)
    except KeyboardInterrupt:
        return 130
    except BrokenPipeError:
        # Discard buffered output when the reader of a pipe has already exited.
        with open(os.devnull, "wb") as sink:
            os.dup2(sink.fileno(), sys.stdout.fileno())
    return 0
