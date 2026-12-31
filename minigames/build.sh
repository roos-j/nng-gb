#!/bin/sh
# builds the test ROM with the eight minigames: minigames.gb (it does not touch the game itself)
set -e
cd "$(dirname "$0")"
python3 gen.py
LCC=/home/claude/tools/gbdk/bin/lcc
cd build
$LCC -Wa-l -Wm-yt0x1B -Wm-ya1 -Wm-yo16 -Wm-yn"NNG MINI" -Wl-m -Wl-j -o ../minigames.gb main.c d_common.c d_people.c cards.c rush.c d_rush.c tauto.c d_tauto.c sieve.c d_sieve.c euclid.c d_euclid.c nim.c d_nim.c stack.c d_stack.c fetch.c d_fetch.c domino.c d_domino.c
mv ../minigames.map ../minigames.noi . 2>/dev/null || true; rm -f ../minigames.ihx
/home/claude/tools/gbdk/bin/romusage ../minigames.gb -g 2>/dev/null | head -14 || true
