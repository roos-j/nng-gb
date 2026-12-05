#!/bin/sh
set -e
cd "$(dirname "$0")"
python3 gen.py > /dev/null
/home/claude/tools/gbdk/bin/lcc -Wa-l -Wm-yt0x1B -Wm-ya1 -Wm-yn"NATNUMGAME" -o nng.gb main.c data.c font.c
/home/claude/tools/gbdk/bin/romusage nng.gb -g 2>/dev/null | head -20 || true
