#!/bin/sh
set -eu
cd "$(dirname "$0")"
testbin=$(mktemp)
trap 'unlink "$testbin"' EXIT
${CC:-cc} -std=c11 ${CFLAGS:-} -I. overlay.c -o "$testbin"
"$testbin"
for screen in EMERY GABBRO; do
  for mode in DEFAULT COMPACT ROW_ONLY MESSAGE_ONLY PLAYER_ONLY SERVICE_BADGES; do
    ${CC:-cc} -std=c11 ${CFLAGS:-} -I. -DPBL_PLATFORM_$screen -DMEUI_CARD_$mode render.c -o "$testbin"
    "$testbin"
  done
done
echo 'Overlay and renderer checks passed for both display shapes.'
