# snowfetch

A Christmas scene that lives in your terminal scrollback. Snow drifts past a lit tree and a moonlit cabin while Santa and his reindeer fly overhead. The header counts down to Christmas on your local clock.

## Install

Copy this line into Bash or Zsh on macOS or Linux (ARM64 or x86-64). It downloads the latest release and puts `snowfetch` on your `PATH`.

```sh
snowfetch_installer=$(curl -fsSL https://raw.githubusercontent.com/ArneshBanerjee/snowfetch/main/install.sh) && sh -c "$snowfetch_installer" && export PATH="$HOME/.local/bin:$PATH" && unset snowfetch_installer
```

Run `snowfetch` from any directory to play the animation. It leaves the final frame above your prompt and returns to the shell. To update, run the install command again.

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
