# snowfetch

A live Christmas scene for your terminal. Snow drifts across the North Pole, tree lights twinkle, and Santa flies past a moonlit cabin. The header counts down to Christmas using your local clock.

## Run locally

Open an ANSI-compatible terminal on macOS or Linux with Python 3 available. Run the command from this folder.

```sh
./snowfetch
```

The full scene works best in a window around 100 columns by 30 rows. It adapts to smaller windows as you resize.

| Key | Action |
| --- | --- |
| Space | Pause or resume the animation |
| S | Toggle snowfall |
| Q or Esc | Return to the shell |

`snowfetch --still` prints a single frame. Use `--ascii` for ASCII glyphs, `--no-color` for plain text, or `--seed 25` to revisit the same layout. Redirected output is a plain-text still.

## Run from any folder

If `~/.local/bin` is on your `PATH`, you can create a symlink from the project folder.

```sh
mkdir -p "$HOME/.local/bin"
ln -s "$PWD/snowfetch" "$HOME/.local/bin/snowfetch"
```

Then run `snowfetch` from any folder. The symlink points to this checkout.
