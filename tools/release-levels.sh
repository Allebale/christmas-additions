#!/usr/bin/env bash
# For a release made by hand (its zip built and uploaded before this workflow got to it): puts the levels the mod
# brings (tools/fetch-levels.sh) in each mod zip on the release that doesn't have them yet, and uploads it again
# under the same name. The mod's own files in the zip stay as they were built. A release with no zip yet gets
# the zip this workflow built. Run by the workflow's release job; needs the GitHub CLI (gh) and zip.
#
#   tools/release-levels.sh <tag> <the workflow's zip>
set -euo pipefail
tag="$1" built="$2"
repo="${GITHUB_REPOSITORY:-Allebale/christmas-additions}"
cd "$(dirname "$0")/.."
id=$(sed -n 's/^[[:space:]]*id[[:space:]]*=[[:space:]]*//p' mod/mod.ini | head -1 | tr -d '\r')
mapfile -t zips < <(gh release view "$tag" --repo "$repo" --json assets --jq '.assets[].name | select(endswith(".zip"))')
if (( ${#zips[@]} == 0 )); then
  gh release upload "$tag" "$built" --repo "$repo"
  echo "$tag had no zip: uploaded $(basename "$built")"
  exit 0
fi
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
tools/fetch-levels.sh "$work/add/$id/levels"
for name in "${zips[@]}"; do
  gh release download "$tag" --repo "$repo" --pattern "$name" --dir "$work/zips" --clobber
  listing=$(unzip -Z1 "$work/zips/$name")
  if ! grep -qx "$id/mod.ini" <<<"$listing"; then echo "$name: not the mod's zip (no $id/mod.ini), left as it is"; continue; fi
  if grep -q "^$id/levels/.*\.smsworld$" <<<"$listing"; then echo "$name: has its levels already"; continue; fi
  (cd "$work/add" && zip -q -r -X "$work/zips/$name" "$id/levels")
  gh release upload "$tag" "$work/zips/$name" --repo "$repo" --clobber
  echo "$name: levels added ($(cd "$work/add" && find "$id/levels" -type f | tr '\n' ' '))"
done
