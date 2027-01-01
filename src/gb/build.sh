#!/bin/sh
set -e
cd "$(dirname "$0")"
LCC=$(command -v lcc) || { echo "GBDK-2020 must be on the PATH (its bin folder, with lcc)"; exit 1; }
TEXTS="$(ls generated/text[0-9]*.c) generated/textidx.c generated/hintdata.c generated/data9.c"
rm -f nng4.gb
BUILD_NO=$(cat BUILD)   # the number of the build being released; release.sh raises it
# the order matters for the RAM: the data of what is linked between main.c and sb_mem.c lies under the stack of the sandbox (sb_enter.c). What the sandbox uses itself
# (rows.c, view.c: flush) comes after that. sbd_*.c come before the code that shares their banks: the nodes are read from the beginning of a bank
SRC="start.c common.c player.c text.c util.c msgs.c generated/data.c generated/font.c main.c builder.c engine.c elab.c draft.c simp.c house.c screens.c shop.c convert.c results.c generated/digits.c world.c worldtab.c generated/maptab.c reveal.c generated/movetab.c npc.c generated/npcdata.c generated/npclines.c generated/sayings.c generated/sayings2.c generated/dogdata.c generated/hero.c $(ls generated/maps_[0-9]*.c) generated/music.c files.c gfxload.c title.c sweep.c generated/titledata.c generated/titlecode.c generated/filedata.c page.c hints.c generated/vwf.c generated/vwf6.c menu.c rooms.c finale.c generated/finaledata.c generated/finalefont.c generated/finaletext.c generated/roomdata.c generated/medals.c $TEXTS generated/sbd_*.c sb/sb_mem.c rows.c face.c sb/sb_uimem.c sb/sb_enter.c sb/sb_core.c sb/sb_tc.c sb/sb_decl.c sb/sb_ind.c sb/sb_parse.c generated/sbtok.c sb/sb_meta.c sb/sb_out.c sb/sb_elab.c sb/sb_tac.c sb/sb_auto.c sb/sb_auto2.c sb/sb_simp.c sb/sb_tac2.c sb/sb_cases.c sb/sb_rw.c sb/sb_match.c sb/sb_aux.c sb/sb_cmd.c sb/sb_big.c sb/sb_ui.c sb/sb_ui2.c sb/sb_doc.c view.c generated/sbfiles*.c generated/sbenv.c"
# compile what changed (obj/ keeps the objects under a hash of source, headers and options), two files at a time
mkdir -p obj
HEAD=$(cat *.h sb/*.h generated/*.h | md5sum | cut -c1-8)
OBJS=""; TODO=""
for f in $SRC; do
    b=$(grep -q BUILD_NO $f && echo $BUILD_NO || true)
    o=obj/$(echo $f | tr / _ | sed 's/\.c$//').$( (echo "$HEAD $b"; cat $f) | md5sum | cut -c1-10).o
    OBJS="$OBJS $o"
    [ -f $o ] || { rm -f obj/$(echo $f | tr / _ | sed 's/\.c$//').[0-9a-f]*.o*; TODO="$TODO $f:$o"; }
done
echo $TODO | tr ' ' '\n' | grep . | xargs -P 2 -I{} sh -c 'x={}; '$LCC' -I. -Isb -Igenerated -DBUILD_NO='$BUILD_NO' -c -o ${x#*:} ${x%%:*}' || { echo "COMPILE FAILED"; exit 1; }
$LCC -DBUILD_NO=$BUILD_NO -Wa-l -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -Wm-yn"NNG4 GB" -Wl-m -o nng4.gb $OBJS
romusage nng4.gb -g 2>/dev/null | head -14 || true
# fail loudly if any banked code/data area overflows its 16 KB bank (romusage does not always catch it)
python3 -c "
import re,sys
bad=[(m.group(1), int(m.group(2),16)) for m in re.finditer(r'^(_CODE_\d+)\s+\w+\s+(\w+)', open('nng4.map').read(), re.M) if int(m.group(2),16) > 16384]
# the areas of bank 0 lie behind each other and must end before 0x4000
bad += [(m.group(1), int(m.group(2), 16) + int(m.group(3), 16)) for m in re.finditer(r'^(_CODE|_HOME|_BASE|_INITIALIZER|_GSINIT|_GSFINAL)\s+(\w+)\s+(\w+) =', open('nng4.map').read(), re.M)
        if int(m.group(3), 16) and int(m.group(2), 16) < 0x4010 and int(m.group(2), 16) + int(m.group(3), 16) > 0x4000]
[print('BANK OVERFLOW:', b, n) for b, n in bad]
sys.exit(1 if bad else 0)" 
[ -f nng4.gb ] || { echo "BUILD FAILED (no ROM)"; exit 1; }
