#!/usr/bin/env bash
# Puts the levels the mod brings in its levels/ folder: Christmas Mountain, the World editor level file
# (.smsworld) from a release of Allebale/Allebale-SMS-Levels, as levels/christmas-mountain.smsworld. SMS
# Launcher builds each level file there from the player's own disc when they play (its file's name is the
# level's: christmas-mountain), removes it with the mod and puts it away while the mod is switched off.
#
#   tools/fetch-levels.sh [folder] [release tag]   (default: mod/levels, LEVELS_TAG below)
#
# Raise LEVELS_TAG to ship a newer level with the next mod release. Needs the GitHub CLI (gh).
set -euo pipefail
LEVELS_REPO=Allebale/Allebale-SMS-Levels
LEVELS_TAG=v1.3.0

cd "$(dirname "$0")/.."
out="${1:-mod/levels}"
tag="${2:-$LEVELS_TAG}"
mkdir -p "$out"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
gh release download "$tag" --repo "$LEVELS_REPO" --pattern '*.smsworld' --dir "$tmp"
files=("$tmp"/*.smsworld)
[[ ${#files[@]} -eq 1 && -f "${files[0]}" ]] || { echo "$LEVELS_REPO $tag: expected one .smsworld, got ${#files[@]}" >&2; exit 1; }
mv "${files[0]}" "$out/christmas-mountain.smsworld"
echo "$out/christmas-mountain.smsworld: $(basename "${files[0]}") from $LEVELS_REPO $tag"
