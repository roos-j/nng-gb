#!/bin/sh
set -e
cd "$(dirname "$0")"
LCC=/home/claude/tools/gbdk/bin/lcc
TEXTS="$(ls text[0-9]*.c) textidx.c hintdata.c data9.c"
rm -f nng4.gb
BUILD_NO=$(cat BUILD)   # the number of the build being released; release.sh raises it
$LCC -DBUILD_NO=$BUILD_NO -Wa-l -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -Wm-yn"NNG4 GB" -Wl-m -o nng4.gb start.c common.c text.c util.c msgs.c data.c font.c main.c engine.c elab.c house.c screens.c shop.c world.c worldtab.c world_gfx.c world_px.c world_themes.c music.c files.c gfxload.c logo.c view.c hints.c vwf.c jingles.c rooms.c roomdata.c medals.c world_ground.c world_pxv.c $TEXTS sb/sb_mem.c sb/sb_uimem.c sb/sb_enter.c sb/sb_core.c sb/sb_tc.c sb/sb_decl.c sb/sb_ind.c sb/sb_parse.c sb/sbtok.c sb/sb_meta.c sb/sb_out.c sb/sb_elab.c sb/sb_tac.c sb/sb_tac2.c sb/sb_cases.c sb/sb_rw.c sb/sb_match.c sb/sb_aux.c sb/sb_cmd.c sb/sb_big.c sb/sb_ui.c sb/sb_ui2.c sb/sbfiles*.c sb/sbenv.c sb/sbd_*.c
/home/claude/tools/gbdk/bin/romusage nng4.gb -g 2>/dev/null | head -14 || true
# fail loudly if any banked code/data area overflows its 16 KB bank (romusage does not always catch it)
python3 -c "
import re,sys
bad=[(m.group(1), int(m.group(2),16)) for m in re.finditer(r'^(_CODE_\d+)\s+\w+\s+(\w+)', open('nng4.map').read(), re.M) if int(m.group(2),16) > 16384]
[print('BANK OVERFLOW:', b, n) for b, n in bad]
sys.exit(1 if bad else 0)" 
[ -f nng4.gb ] || { echo "BUILD FAILED (no ROM)"; exit 1; }
