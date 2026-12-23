#!/bin/sh
PAK_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export MINES_FULLSCREEN=1
export MINES_SAVE_PATH="$PAK_DIR/records.txt"
cd "$PAK_DIR" || exit 1
if [ -n "$LOGS_PATH" ]; then
    mkdir -p "$LOGS_PATH"
    exec >>"$LOGS_PATH/Brick Mines.txt" 2>&1
fi
exec "$PAK_DIR/brick-mines"
