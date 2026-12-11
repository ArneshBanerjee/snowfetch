#!/bin/sh

# Keep installer options and cleanup traps in a child shell when sourced.
sh -eu <<'SNOWFETCH_INSTALL' &&

case "$(uname -s)" in
    Darwin) platform=darwin ;;
    Linux) platform=linux ;;
    *) printf 'snowfetch supports macOS and Linux.\n' >&2; exit 1 ;;
esac

case "$(uname -m)" in
    arm64|aarch64) arch=arm64 ;;
    x86_64|amd64) arch=amd64 ;;
    *) printf 'snowfetch has downloads for ARM64 and x86-64.\n' >&2; exit 1 ;;
esac

bin_dir=$HOME/.local/bin
mkdir -p "$bin_dir"
if [ -d "$bin_dir/snowfetch" ]; then
    printf 'Cannot install snowfetch because %s is a directory.\n' "$bin_dir/snowfetch" >&2
    exit 1
fi

temp_dir=$(mktemp -d "$bin_dir/.snowfetch.XXXXXXXX")
trap 'rm -rf "$temp_dir"' EXIT
trap 'exit 1' HUP INT TERM

release_url=https://github.com/ArneshBanerjee/snowfetch/releases/latest/download
curl -fsSL --retry 3 "$release_url/snowfetch-$platform-$arch" -o "$temp_dir/snowfetch"
chmod 755 "$temp_dir/snowfetch"
mv -f "$temp_dir/snowfetch" "$bin_dir/snowfetch"

add_bin_to_profile() {
    profile=$1
    path_line='case ":$PATH:" in *":$HOME/.local/bin:"*) ;; *) export PATH="$HOME/.local/bin:$PATH" ;; esac'
    if [ -f "$profile" ] && grep -Fxq "$path_line" "$profile"; then
        return
    fi
    printf '\n# Add the user bin directory to PATH for snowfetch.\n%s\n' "$path_line" >> "$profile"
}

case ":$PATH:" in
    *":$bin_dir:"*) ;;
    *)
        case "${SHELL:-}" in
            */zsh|zsh) add_bin_to_profile "${ZDOTDIR:-$HOME}/.zshrc" ;;
            */bash|bash)
                add_bin_to_profile "$HOME/.bashrc"
                if [ -f "$HOME/.bash_profile" ]; then
                    add_bin_to_profile "$HOME/.bash_profile"
                elif [ -f "$HOME/.bash_login" ]; then
                    add_bin_to_profile "$HOME/.bash_login"
                else
                    add_bin_to_profile "$HOME/.profile"
                fi
                ;;
        esac
        ;;
esac

printf 'Installed snowfetch to %s. Run snowfetch to play.\n' "$bin_dir/snowfetch"
SNOWFETCH_INSTALL
case "$PATH" in
    "$HOME/.local/bin"|"$HOME/.local/bin":*) ;;
    *) export PATH="$HOME/.local/bin${PATH:+:$PATH}" ;;
esac
