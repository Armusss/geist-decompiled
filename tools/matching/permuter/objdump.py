#!/usr/bin/env python3
"""objdump.py RUNDIR FILE.o: the permuter's objdump_command for this project.
Runs the project's powerpc-eabi-objdump -dr on FILE.o and prints only the block of the run's function
(settings.toml func_name), so the rest of the unit (earlier functions kept as real context) does not count.
For every file except the run's target.o, relocation symbol names are renamed through RUNDIR/names.map
(our source names -> retail dtk names, e.g. sCount -> lbl_804D51D8, @48 -> lbl_804D8C78), built by mkperm.py."""
import os, re, subprocess, sys

rundir, path = sys.argv[1], sys.argv[2]
env = dict(l.split('=', 1) for l in open(os.path.join(rundir, 'env.txt')).read().split('\n') if '=' in l)
fn = env['FUNC']
# our object may name FUNC differently (a C++-mangled placeholder: fn_X__FPv); mkperm.py records that name as
# BASEFUNC. A candidate whose signature the randomizer changed gets yet another name: no block, worst score.
own = fn if os.path.basename(path) == 'target.o' else env.get('BASEFUNC', fn)
out = subprocess.run([env['OBJDUMP'], '-dr', '-EB', '-mpowerpc', '-M', 'broadway', path],
                     capture_output=True, text=True, check=True).stdout.split('\n')
names = {}
if os.path.basename(path) != 'target.o' and os.path.exists(os.path.join(rundir, 'names.map')):
    for l in open(os.path.join(rundir, 'names.map')):
        a, _, b = l.strip().partition(' ')
        if a: names[a] = b
keep = []; on = False
for l in out:
    if re.match(r'^[0-9a-f]+ <(.*)>:$', l):
        on = l.split('<', 1)[1][:-2] == own
        if on: keep.append(l)
        continue
    if not on: continue
    if 'R_PPC_' in l and names:
        p = l.rstrip().rsplit(None, 1)
        sym, plus, add = p[1].partition('+')
        if sym in names:
            l = l[:l.rindex(p[1])] + names[sym] + plus + add
    keep.append(l)
if own != fn:   # header and branch targets under the retail name, like target.o
    keep = [re.sub(r'<%s([+>])' % re.escape(own), r'<%s\1' % fn, l) for l in keep]
if not keep and os.path.basename(path) == 'target.o':
    sys.exit(f'objdump.py: {fn} not found in {path}')
# a candidate whose signature the randomizer changed gets a C++-mangled name: empty output = worst score
# the permuter skips the first few lines (file header) of objdump output
print(path + ':     file format elf32-powerpc')
print('\n'.join(keep))
