#!/bin/bash
# The matching pilot: compiles the public libraries and the reconstructed functions and compares them with the game.
#   pwsh tools/capped.ps1 -LimitMB 500 -TimeoutS 100 wsl bash tools/matching/pilot.sh
set -u
ulimit -v 6000000
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
export RA_MATCH=${RA_MATCH:-$HOME/ra-match}; S=$RA_MATCH/src; T=tools/matching; ROM=baserom/RA_ipad_1.8.20
GAME="-marm -fPIC -Os -march=armv7-a"
ENGINE="-fPIC -Os -march=armv6k -miphoneos-version-min=2.0"
sweep() { python3 $T/sweep.py $ROM src/index.tsv --top 1 "$@"; }
echo "== game code, reconstructed functions (gcc-5666.3 $GAME)"
python3 $T/match.py $ROM src/index.tsv matching/pilot.cpp --map $T/maps/pilot.txt --flags="$GAME"
echo; echo "== game code, zlib 1.2.2 (gcc-5666.3 $GAME -DNO_GZIP)"
sweep --map $T/maps/zlib_game.txt --files adler32.c inffast.c inftrees.c inflate.c --dirs $S/zlib-1.2.2 --opt="$GAME -DNO_GZIP"
echo; echo "== engine library, TinyXML 2.5.3 (gcc-5575.11 -marm $ENGINE), what does not match:"
sweep --brief --gcc 5575.11 --files tinyxml.cpp tinyxmlparser.cpp tinystr.cpp tinyxmlerror.cpp --dirs $S/tinyxml_engine --opt="-marm $ENGINE -fno-builtin-fprintf -include $T/include/engine_new.h"
echo; echo "== engine library, zlib (gcc-5575.11 -mthumb $ENGINE -DNO_GZIP)"
sweep --gcc 5575.11 --files adler32.c inffast.c inftrees.c inflate.c --dirs $S/zlib-1.2.2 $S/zlib-1.2.3 --opt="-mthumb $ENGINE -DNO_GZIP"