#!/bin/sh
# Clone the pinned upstream sources into .work/ at exactly the pinned commits.
set -eu
# A git hook exports GIT_DIR and friends, which override -C: the init and
# remote add below would then rewrite the repository running the hook.
# shellcheck disable=SC2046 # one variable name per word is what unset needs
unset $(git rev-parse --local-env-vars)
here=$(cd "$(dirname "$0")" && pwd)
# shellcheck source=pins.sh
. "$here/pins.sh"

fetch_pinned() {
  name=$1; repo=$2; commit=$3
  # With patterns after the commit, only those files are downloaded: blobs come on demand, at checkout.
  shift 3
  dir="$here/.work/$name"
  if [ -d "$dir/.git" ] && [ "$(git -C "$dir" rev-parse HEAD)" = "$commit" ]; then
    return 0
  fi
  rm -rf "$dir"
  mkdir -p "$dir"
  git -C "$dir" init -q
  git -C "$dir" remote add origin "$repo"
  if [ $# -gt 0 ]; then
    git -C "$dir" sparse-checkout set --no-cone "$@"
    git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$commit"
  else
    git -C "$dir" fetch -q --depth 1 origin "$commit"
  fi
  git -C "$dir" checkout -q FETCH_HEAD
  got=$(git -C "$dir" rev-parse HEAD)
  if [ "$got" != "$commit" ]; then
    echo "fetch.sh: $name is at $got, pinned $commit" >&2
    exit 1
  fi
}

fetch_pinned wdsp "$WDSP_REPO" "$WDSP_COMMIT"
fetch_pinned kissfft "$KISSFFT_REPO" "$KISSFFT_COMMIT"
fetch_pinned ft8_lib "$FT8_REPO" "$FT8_COMMIT"
fetch_pinned thetis "$THETIS_REPO" "$THETIS_COMMIT" "/$THETIS_SPECBLEACH_SUBDIR/"
fetch_pinned rnnoise "$RNNOISE_REPO" "$RNNOISE_COMMIT"
fetch_pinned ftx "$FTX_REPO" "$FTX_COMMIT" /src/ftx/ /LICENSE
echo "fetched wdsp $WDSP_COMMIT, kissfft $KISSFFT_COMMIT, ft8_lib $FT8_COMMIT, thetis $THETIS_COMMIT, rnnoise $RNNOISE_COMMIT and ftx $FTX_COMMIT"
