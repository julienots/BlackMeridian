#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source versions.env
sdk=${XSDK_ROOT:-"$PWD/.deps/xsdk"}
if [[ ! -d "$sdk/.git" ]]; then
    git init -q "$sdk"
    git -C "$sdk" remote add origin https://github.com/xenosworks/xsdk.git
fi
if ! git -C "$sdk" rev-parse --verify HEAD >/dev/null 2>&1; then
    git -C "$sdk" fetch --no-tags --depth=1 origin "$XSDK_REV"
    git -C "$sdk" checkout --detach FETCH_HEAD
fi
if [[ $(git -C "$sdk" rev-parse HEAD) != "$XSDK_REV" || -n $(git -C "$sdk" status --porcelain) ]]; then
    echo "Expected a clean xsdk checkout at $XSDK_REV in $sdk" >&2
    exit 1
fi
echo "xsdk $XSDK_REV"
