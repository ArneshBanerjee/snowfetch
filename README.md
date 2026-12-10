# snowfetch

A Christmas scene that lives in your terminal scrollback. Snow drifts past a lit tree and a moonlit cabin while Santa and his reindeer fly overhead. The header counts down to Christmas on your local clock.

## Build and run

Build with a C11 compiler and Make on macOS or Linux.

```sh
make
./snowfetch
```

`snowfetch` plays a short animation inline, leaves the final frame above your prompt, and returns to the shell.

| Command | Behavior |
| --- | --- |
| `snowfetch --still` | Print a single frame immediately |
| `snowfetch --live` | Animate inline until you quit |
| `snowfetch --ascii` | Use ASCII glyphs |
| `snowfetch --no-color` | Use plain ASCII without color |
| `snowfetch --seed 25` | Revisit the same layout |

In live mode, use **Space** to pause or resume, **S** to toggle snow, and **Q** or **Esc** to quit. Resizing during animation returns you to the prompt. A pipe or redirected file gets a single plain-text frame.

## Run from any folder

If `~/.local/bin` is on your `PATH`, you can link the executable from the project folder after building it.

```sh
mkdir -p "$HOME/.local/bin"
ln -s "$PWD/snowfetch" "$HOME/.local/bin/snowfetch"
```
