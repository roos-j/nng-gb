#!/bin/sh
cd "$(dirname "$0")"
LCC=$(command -v lcc) || { echo "GBDK-2020 must be on the PATH (its bin folder, with lcc)"; exit 1; }
rm -f sbtest3.gb
$LCC -DSB_DEBUG -Wl-m -Wl-j -Wm-yt0x1B -Wm-ya16 -Wm-yo64 -o sbtest3.gb sbtest3.c sb_mem.c sb_core.c sb_tc.c sb_decl.c sb_ind.c sb_parse.c sbtok.c sbtestdata.c sbenv.c sbd_*.c sb_meta.c sb_out.c sb_elab.c sb_tac.c sb_tac2.c sb_cases.c sb_rw.c sb_match.c sb_aux.c sb_cmd.c sb_big.c 2>&1 | grep -v "^$" | grep -v "EVELYN" | grep -iE "error|warning [0-9]+: [^c]" | head -60
python3 -c "
import re,sys
bad=[(m.group(1), int(m.group(2),16)) for m in re.finditer(r'^(_CODE_\d+)\s+\w+\s+(\w+)', open('sbtest3.map').read(), re.M) if int(m.group(2),16) > 16384]
[print('BANK OVERFLOW:', b, n) for b, n in bad]" 2>/dev/null
ls -la sbtest3.gb 2>/dev/null | head -1
