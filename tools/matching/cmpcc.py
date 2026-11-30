#!/usr/bin/env python3
"""cmpcc.py UNIT [--cc GC/2.0 ...] [--extra "-flag ..."] [--fn FUNC ...] [--all]: EVIDENCE ONLY.

Scratch-compiles the unit's current source with its own build.ninja command (column `build`) and again with each
other compiler (--cc, default GC/2.0) and/or extra flags appended (--extra, one column per string), then prints
per-function differing words vs retail (`-` = not compiled). Only rows where some column differs from the build
column, or the build column is nonzero, are shown unless --all. Output goes to build/scratch/ and is deleted.

Never act on this by changing configure.py: compiler and flag choices are the user's decision (fullmatch rule 1,
STATUS G4). Report the evidence instead. Available compilers: ls build/compilers/GC.
Example: python3 tools/matching/cmpcc.py u_8028A8D4 --cc GC/1.3.2 GC/2.0 --extra "-inline deferred" """
import argparse, os, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('--cc', nargs='*'); ap.add_argument('--extra', nargs='*', default=[])
    ap.add_argument('--fn', nargs='*', default=[]); ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    if a.cc is None: a.cc = [] if a.extra else ['GC/2.0']
    entry, _ = ulib.unit(a.unit)
    fl = [ulib.func(entry, q) for q in a.fn] if a.fn else ulib.unit_funcs(entry)
    text = open(os.path.join(ulib.GM, ulib.src_path(entry))).read()
    cur = ulib.compiler_of(ulib.compile_cmd(entry))
    cols = [('build', None, [])] + [(cc, cc, []) for cc in a.cc] + [(f'+{e}', None, e.split()) for e in a.extra]
    for cc in a.cc:
        if not os.path.exists(os.path.join(ulib.GM, 'build/compilers', cc, 'mwcceppc.exe')):
            sys.exit(f'no compiler build/compilers/{cc}')
    d = ulib.scratch_dir('cmpcc')
    res = []
    try:
        for i, (label, cc, extra) in enumerate(cols):
            obj, log = ulib.scratch_compile(entry, text, os.path.join(d, f'c{i}'), cc=cc, extra=extra)
            if obj is None:
                print(f'{label}: BUILDFAIL\n{log[-800:]}'); res.append(None); continue
            res.append(ulib.score_funcs(ulib.obj_funcs(obj), fl))
    finally:
        shutil.rmtree(d, ignore_errors=True)
    print(f'EVIDENCE ONLY (build uses {cur}; do not change compilers/flags without the user)')
    w = max(8, *(len(c[0]) for c in cols))
    print(f'{"addr":8s} {"function":40s} ' + ' '.join(f'{c[0]:>{w}s}' for c in cols))
    tot = [0] * len(cols)
    for n, ad, z in fl:
        vals = [r[n] if r else None for r in res]
        for k, v in enumerate(vals): tot[k] += v or 0
        if not a.all and (vals[0] == 0 and all(v == vals[0] for v in vals)): continue
        print(f'{ad:08X} {n[:40]:40s} ' + ' '.join(f'{"-" if v is None else v:>{w}}' for v in vals))
    print(f'{"":8s} {"total diffs":40s} ' + ' '.join(f'{t:>{w}}' for t in tot))

if __name__ == '__main__':
    main()
