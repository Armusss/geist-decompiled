#!/usr/bin/env python3
"""fdiff.py UNIT FUNC [--ctx N] [--full] [--lines N]: compact mdiff. Builds the unit's real object with ninja
(project flags; never diffs a stale object), looks FUNC's address/size up in symbols.txt and prints
`name: N diffs (ours SIZE, retail SIZE)` plus only the differing lines +-N (default 1) unless --full.
Exit 2 on build failure, 1 if FUNC is not compiled (undrafted or named differently in the source).
Example: python3 tools/matching/fdiff.py u_8016A774 SltInit"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument('unit'); ap.add_argument('func'); ap.add_argument('--ctx', type=int, default=1)
ap.add_argument('--full', action='store_true'); ap.add_argument('--lines', type=int, default=80)
a = ap.parse_args()
entry, _ = ulib.unit(a.unit)
n, ad, z = ulib.func(entry, a.func)
ok, log = ulib.ninja_obj(entry)
if not ok: print(log + '\n!!BUILDFAIL'); sys.exit(2)
c = ulib.find_compiled(ulib.obj_funcs(os.path.join(ulib.GM, ulib.obj_path(entry))), n)
if c is None: print(f'{n}: not compiled (not drafted, or the source names it differently)'); sys.exit(1)
nd = ulib.ndiff(c[0], c[1], ad, z)
print(f'{n} @{ad:08X}: {nd} diffs (ours {len(c[0]):#x}, retail {z:#x})')
rows = ulib.diff_lines(c[0], c[1], ad, z, a.ctx, a.full)
print('\n'.join(rows[:a.lines]) + (f'\n   ... {len(rows) - a.lines} more lines (--lines)' if len(rows) > a.lines else ''))
