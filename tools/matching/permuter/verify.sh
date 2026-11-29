#!/bin/bash
# verify.sh REPO UNIT: after porting a permuter win back into src/game/UNIT.cpp by hand, rebuild the real
# object with ninja and diff every function of the unit against retail (udiff), then run the asm guard
# ($ASM_GUARD, default ~/geist-work/ds/lead/asm_guard.py; skipped with a warning if missing).
# The permuter only searches; this is the check that the real C++ source matches.
set -e
GM=$(readlink -f "$1"); U=$2
cd "$GM"
src=$(ls src/game/$U.c* | head -1)
rng=$(grep -A1 "^game/$U\.c[p]*:" config/GITE01/splits.txt | grep -o 'start:0x[0-9A-F]* end:0x[0-9A-F]*' | sed 's/start://;s/end://')
python3 tools/matching/udiff.py "$src" $rng
guard=${ASM_GUARD:-~/geist-work/ds/lead/asm_guard.py}
if [ -f "$guard" ]; then python3 "$guard" "$GM"; else echo "WARNING: asm guard not found at $guard (set ASM_GUARD)"; fi
