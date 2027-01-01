#!/bin/sh
cd "$(dirname "$0")"
LCC=$(command -v lcc) || { echo "GBDK-2020 must be on the PATH (its bin folder, with lcc)"; exit 1; }
$LCC -Wl-m -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -o sbtest2.gb sbtest2.c sb_mem.c sb_core.c sb_tc.c sb_decl.c sb_ind.c sb_parse.c sbtok.c sbtestdata.c sbenv.c sbd_*.c 2>&1 | grep -v "^$" | grep -v "EVELYN" | grep -iE "error|warning [0-9]+: [^c]" 
