#!/usr/bin/env python3
"""fnasm.py UNIT [FUNC...] [--bytes]: compact retail asm of a unit or of some of its functions, from a dtk split of
the CURRENT config (build/dataext/asm; build/GITE01/asm can be stale after splits). One line per instruction:
`ADDR  insn` (labels kept, directives and comments dropped); --bytes keeps the instruction words.
Example: python3 tools/matching/fnasm.py u_802D36E4 WatchUpdate2"""
import argparse, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('unit'); ap.add_argument('funcs', nargs='*'); ap.add_argument('--bytes', action='store_true')
a = ap.parse_args()
entry, _ = ulib.unit(a.unit)
p = ulib.asm_file(entry)
if not p: sys.exit('no asm for ' + entry + ' in the current split')
want = {ulib.func(entry, q)[0] for q in a.funcs}
on = not want
for line in open(p):
    if line.startswith('.fn '):
        name = line.split()[1].rstrip(',')
        on = not want or name in want
        if on: print(f'# {name}')
        continue
    if not on or line.startswith('.endfn'): continue
    m = ulib.INS.match(line)
    if m: print(f'{m[1]}  ' + (m[2] + ' ' if a.bytes else '') + m[3].strip())
    elif re.match(r'^\.L_\w+:', line): print(line.strip())
