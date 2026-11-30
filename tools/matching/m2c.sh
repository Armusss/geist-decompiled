#!/bin/sh
# m2c.sh UNIT [FUNC...] [-- M2C_ARGS...]: first-draft C for functions of a unit with m2c (ppc-mwcc-c).
# No FUNC: every function of the unit that the current source does not compile yet (undrafted).
# Input is the unit's asm from a dtk split of the CURRENT config (build/dataext/asm, refreshed when splits/symbols
# change; build/GITE01/asm can be stale). Names are symbols.txt names; mangled names are shortened to their base
# name with the demangled signature listed in a header comment, and referenced lbl_ strings/floats from the retail
# DOL are listed after each function. The draft is a starting point only: rewrite it as ordinary source.
# m2c is not vendored: M2C=path/to/m2c.py (default ~/geist-work/tools/m2c/m2c.py),
# M2C_PYTHON=interpreter (default ~/geist-work/tools/m2c-venv/bin/python if present, else python3).
# Extra m2c options after `--`, e.g. -- --context ctx.c --globals none
# Example: sh tools/matching/m2c.sh u_802D36E4 fn_802D3A58
cd "$(dirname "$0")/../.." || exit 1
[ $# -ge 1 ] && [ "$1" != -h ] && [ "$1" != --help ] || { sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'; exit 0; }
M2C=${M2C:-$HOME/geist-work/tools/m2c/m2c.py}
if [ -z "$M2C_PYTHON" ]; then
  if [ -x "$HOME/geist-work/tools/m2c-venv/bin/python" ]; then M2C_PYTHON=$HOME/geist-work/tools/m2c-venv/bin/python; else M2C_PYTHON=python3; fi
fi
[ -f "$M2C" ] || { echo "m2c not found at $M2C (set M2C=/path/to/m2c.py)"; exit 1; }
M2C="$M2C" M2C_PYTHON="$M2C_PYTHON" exec python3 - "$@" <<'EOF'
import os, re, shutil, struct, subprocess, sys
sys.path.insert(0, 'tools/matching')
import ulib, dolread
args = sys.argv[1:]
extra = args[args.index('--') + 1:] if '--' in args else []
args = args[:args.index('--')] if '--' in args else args
entry, _ = ulib.unit(args[0])
asm = ulib.asm_file(entry)
if not asm: sys.exit(f'no asm for {entry} in the current split')
if len(args) > 1:
    fl = [ulib.func(entry, q) for q in args[1:]]
else:
    d = ulib.scratch_dir('m2c')
    try:
        obj, log = ulib.scratch_compile(entry, open(ulib.src_path(entry)).read(), d)
        sc = ulib.score_funcs(ulib.obj_funcs(obj), ulib.unit_funcs(entry)) if obj else {}
    finally:
        shutil.rmtree(d, ignore_errors=True)
    if not sc: print('// note: the current source does not compile; drafting every function')
    fl = [f for f in ulib.unit_funcs(entry) if sc.get(f[0]) is None]
    if not fl: print(f'// {ulib.stem(entry)}: every function is already drafted'); sys.exit(0)
dol = dolread.Dol('orig/GITE01/sys/main.dol')
symsz = {n: (s, a, int(at.get('size', '0'), 16)) for n, s, a, at in ulib.symbols()}
for name, ad, z in fl:
    r = subprocess.run([os.environ['M2C_PYTHON'], os.environ['M2C'], '-t', 'ppc-mwcc-c', '-f', name] + extra + [asm],
                       capture_output=True, text=True)
    out = r.stdout if r.returncode == 0 else f'/* m2c failed for {name}:\n{r.stderr[-1500:]}*/\n'
    mangled = sorted(set(re.findall(r'\b[A-Za-z_]\w*__\w+', out)), key=len, reverse=True)
    dm = ulib.demangle(mangled)
    print(f'// ---- {name} @{ad:08X} size {z:#x}' + (f'  [{dm[name]}]' if name in dm else ''))
    sig = [f'//   {ulib.base(m)}: {dm[m]}' for m in mangled if m != name and dm[m] != m]
    if sig: print('// calls/refs (demangled):\n' + '\n'.join(sig))
    for m in mangled: out = re.sub(r'\b%s\b' % re.escape(m), ulib.base(m), out)
    print(out.rstrip())
    notes = []
    for lbl in sorted(set(re.findall(r'\blbl_[0-9A-F]{8}\b', out))):
        s, a, sz = symsz.get(lbl, ('?', int(lbl[4:], 16), 0))
        t = dolread.cstr(dol, a, 200)
        if t: notes.append(f'//   {lbl} ({s}) = "' + t.encode('unicode_escape').decode()[:80] + '"')
        elif s in ('.sdata2', '.rodata') and sz in (4, 8):
            b = dol.read(a, sz)
            if b: notes.append(f'//   {lbl} ({s}) = ' + (f'{struct.unpack(">f", b)[0]!r}f' if sz == 4 else
                                                      f'{struct.unpack(">d", b)[0]!r} (0x{b.hex()})'))
    if notes: print('// referenced data (retail DOL):\n' + '\n'.join(notes))
    print()
EOF
