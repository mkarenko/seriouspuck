#!/usr/bin/env sh
# Clones GP2040-CE, OpenPuck and pico-sdk next to this repository (or into $1) at the commits pinned
# in upstream.lock, resets them to those commits and applies our patches in order:
#   GP2040-CE: patches/gp2040-ce-*.patch      OpenPuck: patches/openpuck-*.patch
# Safe to re-run. The upstream checkouts are build workspaces: local changes in them are discarded
# (build-* output folders are kept).
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
dest=${1:-"$here/.."}

grep -v '^#' "$here/upstream.lock" | while read -r name url commit _; do
    [ -n "$name" ] || continue
    if [ ! -d "$dest/$name/.git" ]; then
        git clone --quiet "$url" "$dest/$name"
    fi
    git -C "$dest/$name" fetch --quiet origin "$commit" 2>/dev/null || git -C "$dest/$name" fetch --quiet origin
    git -C "$dest/$name" reset --quiet --hard "$commit"
    git -C "$dest/$name" clean -fdq -e 'build*'
    git -C "$dest/$name" submodule update --init --recursive --quiet
    echo "$name at $commit"
done

apply_patches() {
    repo=$1
    shift
    for patch in "$@"; do
        [ -f "$patch" ] || continue
        git -C "$repo" apply "$patch"
        echo "  applied $(basename "$patch")"
    done
}

apply_patches "$dest/GP2040-CE" "$here"/patches/gp2040-ce-*.patch
apply_patches "$dest/OpenPuck" "$here"/patches/openpuck-*.patch
