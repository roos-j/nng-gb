#!/bin/sh
# The proof engine compiled for the host. run.sh [N] [SEED]: N random steps (see fuzz.c).
# run.sh dump: what against_lean.py needs.
# run.sh shorter: for every level a proof with fewer steps than par, if a quick search finds one (how many bonus coins there are).
cd "$(dirname "$0")"; G=../../../src/gb; T=${TMPDIR:-/tmp}/nng_engine_fuzz; mkdir -p $T
python3 - $G $T <<'P'
import sys
s = open(sys.argv[1] + '/shop.c').read()
i = s.index('/* ------------------------------------------------------------ shop tactics */'); j = s.index('/* Undo snapshots'); k = s.index('#define G0 (&st.g[0])'); e = s.index('/* ring:', k)
open(sys.argv[2] + '/shopf.c', 'w').write('#include <string.h>\n#include "engine.h"\n#include "data.h"\n#include "elab.h"\n' + s[i:j] + s[k:e])
P
SRC="$G/engine.c $G/elab.c $G/util.c $G/msgs.c $G/generated/data.c"; F="-funsigned-char -w -I. -I$G -I$G/generated"
if [ "$1" = shorter ]; then gcc $F -O3 -o $T/shorter shorter.c $SRC && exec $T/shorter 0 102 ${2:-10}; fi
if [ "$1" = dump ]; then gcc $F -O2 -fsanitize=address,undefined -fno-sanitize=alignment -o $T/dump dump.c $SRC $T/shopf.c; exit; fi
gcc $F -O2 -fsanitize=address,undefined -fno-sanitize=alignment -o $T/fuzz fuzz.c $SRC $T/shopf.c && exec $T/fuzz ${1:-1000000} ${2:-7}
