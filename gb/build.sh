#!/bin/sh
set -e
cd "$(dirname "$0")"
LCC=/home/claude/tools/gbdk/bin/lcc
TEXTS=$(ls text*.c | grep -v '^text.c$')
$LCC -Wa-l -Wm-yt0x1B -Wm-ya4 -Wm-yo16 -Wm-yn"NNG4 GB" -Wl-m -o nng4.gb start.c common.c text.c util.c msgs.c data.c font.c main.c engine.c elab.c world.c world_gfx.c world_px.c world_themes.c $TEXTS
/home/claude/tools/gbdk/bin/romusage nng4.gb -g 2>/dev/null | head -14 || true
