# snowfetch

A Christmas scene that lives in your terminal scrollback. Snow drifts past a lit tree and a moonlit cabin while Santa and his reindeer fly overhead. The header counts down to Christmas on your local clock.

## Install

### Homebrew

```sh
brew install arneshbanerjee/tap/snowfetch
```

To use the short name, add the tap once. Homebrew 6 and later also require the `brew trust` step.

```sh
brew tap arneshbanerjee/tap
brew trust --formula arneshbanerjee/tap/snowfetch
brew install snowfetch
```

### Shell installer

Copy this line into Bash or Zsh on macOS or Linux (ARM64 or x86-64). It downloads the latest release and puts `snowfetch` on your `PATH`.

```sh
eval "$(curl -fsSL https://github.com/ArneshBanerjee/snowfetch/raw/HEAD/install.sh || echo false)"
```

To update a shell installation, run its install command again.

## Run

Run `snowfetch` to play the animation. The command works immediately in the same terminal and from any directory.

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
