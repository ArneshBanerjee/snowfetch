# snowfetch

A Christmas scene that lives in your terminal scrollback. Snow drifts past a lit tree and a moonlit cabin while Santa and his reindeer fly overhead. The header counts down to Christmas on your local clock.

## Install

Copy this line into Bash or Zsh on macOS or Linux (ARM64 or x86-64). It downloads the latest release and puts `snowfetch` on your `PATH`.

```sh
eval "$(curl -fsSL https://github.com/ArneshBanerjee/snowfetch/raw/HEAD/install.sh || echo false)"
```

Run `snowfetch` in the same terminal to play the animation. The command also works in new terminals and from any directory. To update, run the install command again.

| Command | Behavior |
| --- | --- |
| `snowfetch --still` | Print a single frame immediately |
| `snowfetch --live` | Animate inline until you quit |
| `snowfetch --ascii` | Use ASCII glyphs |
| `snowfetch --no-color` | Use plain ASCII without color |
| `snowfetch --seed 25` | Revisit the same layout |

In live mode, use **Space** to pause or resume, **S** to toggle snow, and **Q** or **Esc** to quit. Resizing during animation returns you to the prompt. A pipe or redirected file gets a single plain-text frame.

## Build from source

```sh
make
./snowfetch
```

Building from source requires a C11 compiler and Make.
