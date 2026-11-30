#!/usr/bin/env python3
"""variants.py UNIT FUNC VARIANTS.py [-j N] [--show NAME] [--apply NAME]: score source variants of a unit.

Each variant is applied to a copy of the unit's source, scratch-compiled with the unit's exact build.ninja command
(build/scratch/, never src/ or the real object), and FUNC's differing words vs retail are counted (mdiff rule).
The source file is never modified unless you pass --apply NAME. Output: one line per variant,
`name  diffs  [others +k]` where "others" is the change in the summed diffs of the unit's other functions
(catches inline/pool side effects), then the best variant.

VARIANTS.py (plain Python, exec'd) defines V in any of these forms:
  V = [(name, old, new), ...]                     one replacement each
  V = [(name, [(old, new), ...]), ...]            several replacements each
  OLD = '...'; V = {name: new, ...}               every variant replaces OLD
  V = {name: [(old, new), ...]}
`old` must occur in the source (first occurrence is replaced); otherwise the variant prints NOTFOUND.
Every variant must be source the original programmer could have written (CONTRIBUTING.md).

Options: -j N parallel compiles (default 4); --show NAME print the diff lines of that variant (+-1 context, --lines N max);
--apply NAME write that variant into the source, rebuild the object with ninja and print the result;
--fn F2 ... also score these functions (summed with FUNC).
Legacy form (old tool): variants.py SRC FUNC ADDR SIZE VARIANTS.py
Example: python3 tools/matching/variants.py u_802D36E4 fn_802D3A58 /tmp/v.py -j 6"""
import argparse, os, shutil, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

def load_variants(path):
    ns = {}
    exec(open(path).read(), ns)
    V = ns['V']
    if isinstance(V, dict):
        V = list(V.items())
        if V and isinstance(V[0][1], str): V = [(k, [(ns['OLD'], v)]) for k, v in V]
    return [(v[0], [(v[1], v[2])]) if len(v) == 3 else (v[0], list(v[1])) for v in V]

def apply(text, reps):
    for old, new in reps:
        if old not in text: return None, old
        text = text.replace(old, new, 1)
    return text, None

def main():
    argv = sys.argv[1:]
    if len(argv) >= 5 and os.path.splitext(argv[0])[1] in ('.c', '.cpp'):
        # legacy: SRC FUNC ADDR SIZE VARIANTS.py
        entry = os.path.relpath(os.path.abspath(argv[0]), os.path.join(ulib.GM, 'src'))
        argv = [entry, argv[1], argv[4]] + argv[5:]
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('func'); ap.add_argument('variants')
    ap.add_argument('-j', type=int, default=4); ap.add_argument('--show'); ap.add_argument('--apply')
    ap.add_argument('--fn', nargs='*', default=[])
    ap.add_argument('--lines', type=int, default=60, help='max diff lines for --show (default 60)')
    a = ap.parse_args(argv)
    entry, _ = ulib.unit(a.unit)
    targets = [ulib.func(entry, f) for f in [a.func] + a.fn]
    tnames = {t[0] for t in targets}
    allf = ulib.unit_funcs(entry)
    src = os.path.join(ulib.GM, ulib.src_path(entry))
    orig = open(src).read()
    V = load_variants(a.variants)

    if a.apply:
        reps = dict(V).get(a.apply)
        if reps is None: sys.exit('no variant ' + a.apply)
        t, miss = apply(orig, reps)
        if t is None: sys.exit('NOTFOUND: ' + miss[:60])
        open(src, 'w').write(t)
        ok, log = ulib.ninja_obj(entry)
        if not ok:
            open(src, 'w').write(orig); sys.exit('BUILDFAIL (source restored)\n' + log)
        sc = ulib.score_funcs(ulib.obj_funcs(os.path.join(ulib.GM, ulib.obj_path(entry))), targets)
        print(f'applied {a.apply} to {ulib.src_path(entry)}:', ' '.join(f'{k}={v}' for k, v in sc.items()))
        return

    d = ulib.scratch_dir('variants')
    def run(i, text):
        obj, log = ulib.scratch_compile(entry, text, os.path.join(d, f'v{i}'))
        if obj is None: return None, log
        of = ulib.obj_funcs(obj)
        return ulib.score_funcs(of, allf), of
    tsum = lambda s: sum(9999 if s[n] is None else s[n] for n in tnames)
    present = set()
    osum = lambda s: sum(9999 if v is None else v for k, v in s.items() if k not in tnames and k in present)
    try:
        bs, blog = run('base', orig)
        if bs is None: sys.exit('base source does not compile:\n' + blog)
        present.update(k for k, v in bs.items() if v is not None)
        b_t, b_o = tsum(bs), osum(bs)
        print(f'base {b_t}  (others {b_o}; {ulib.compiler_of(ulib.compile_cmd(entry))})', flush=True)
        res = []
        with ThreadPoolExecutor(max(1, a.j)) as ex:
            futs = []
            for i, (name, reps) in enumerate(V):
                t, miss = apply(orig, reps)
                futs.append((name, miss, ex.submit(run, i, t) if t is not None else None))
            for name, miss, f in futs:
                if f is None: print(f'{name}  NOTFOUND {miss[:50]!r}', flush=True); continue
                s, of = f.result()
                if s is None:
                    print(f'{name}  BUILDFAIL', flush=True)
                    if a.show == name: print(of)
                    continue
                n, o = tsum(s), osum(s)
                res.append((n, o - b_o, name))
                print(f'{name}  {n}' + (f'  [others {o - b_o:+d}]' if o != b_o else ''), flush=True)
                if a.show == name:
                    for tn, ta, tz in targets:
                        c = ulib.find_compiled(of, tn)
                        if c: print('\n'.join(ulib.diff_lines(c[0], c[1], ta, tz)[:a.lines]))
        if res:
            best = min(res)
            print(f'best: {best[2]} {best[0]} (base {b_t})' + (f' others {best[1]:+d}' if best[1] else ''))
    finally:
        shutil.rmtree(d, ignore_errors=True)
        if open(src).read() != orig: open(src, 'w').write(orig)

if __name__ == '__main__':
    main()
