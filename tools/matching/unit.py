#!/usr/bin/env python3
"""unit.py UNIT [--full] [--no-twins] [--no-data]: one-screen summary of a unit for starting work on it.

Prints (compact, ~80 lines by default): the configure.py line and the compiler build.ninja uses; .text range and
data splits; per-function status from a fresh scratch compile of the current source (`ok`, N diffs, `UNDRAFTED`
= not compiled / named differently) with report.json fuzzy % and size; twins of the unfinished functions in other
units (`*` = twin already matches: port it with twins.py --port); "Recurring unsolved shapes" bullets of STATUS.md
and docs/matching-tricks.md sections that mention the unit or its functions; other STATUS.md lines about the unit;
the source's header comment; data readiness (existing data splits, or the `dataext.py --suggest` summary).
--full lifts the line limits. Nothing is modified (scratch output in build/scratch/ is deleted).
Example: python3 tools/matching/unit.py u_802D36E4"""
import argparse, os, re, shutil, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

def clip(s, n=150): s = s.strip(); return s if len(s) <= n else s[:n - 3] + '...'

def section(title): print(f'-- {title}')

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('--full', action='store_true')
    ap.add_argument('--no-twins', action='store_true'); ap.add_argument('--no-data', action='store_true')
    a = ap.parse_args()
    L = 10 ** 6 if a.full else 1
    entry, secs = ulib.unit(a.unit)
    st = ulib.stem(entry)
    fl = ulib.unit_funcs(entry)
    srcp = os.path.join(ulib.GM, ulib.src_path(entry))

    # config
    cl = ulib.configure_line(entry)
    try: cc = ulib.compiler_of(ulib.compile_cmd(entry))
    except SystemExit: cc = '?'
    print(f'== {st}  ({entry})  cc {cc}')
    print('   ' + clip(cl or '(no configure.py line)', 200))
    lo, hi = secs['.text']
    data = [f'{k} {v[0]:08X}-{v[1]:08X}' for k, v in secs.items() if k != '.text']
    print(f'   .text {lo:08X}-{hi:08X} ({hi - lo:#x}, {len(fl)} functions); data: ' + (', '.join(data) or 'none'))

    # functions
    sc = {}
    if os.path.exists(srcp):
        d = ulib.scratch_dir('unit')
        try:
            obj, log = ulib.scratch_compile(entry, open(srcp).read(), d)
            if obj: sc = ulib.score_funcs(ulib.obj_funcs(obj), fl)
            else: print('   SOURCE DOES NOT COMPILE: ' + clip(log.strip().split('\n')[-1]))
        finally:
            shutil.rmtree(d, ignore_errors=True)
    rep = ulib.report_unit(entry) or {}
    fz = {f['name']: f.get('fuzzy_match_percent') for f in rep.get('functions', [])}
    ok = [f for f in fl if sc.get(f[0]) == 0]
    todo = [f for f in fl if sc.get(f[0]) != 0]
    und = [f for f in todo if sc.get(f[0]) is None]
    section(f'functions: {len(ok)}/{len(fl)} match, {len(und)} undrafted'
            + ('' if os.path.exists(srcp) else ' (no source file)'))
    lim = 30 * L
    for n, ad, z in todo[:lim]:
        v = sc.get(n)
        s = 'UNDRAFTED' if v is None else f'{v} diffs'
        f = fz.get(n)
        print(f'   {ad:08X} {n[:44]:44s} {z:#6x}  {s}' + (f'  (report {f:.1f}%)' if f is not None and v else ''))
    if len(todo) > lim: print(f'   ... {len(todo) - lim} more (--full)')
    if ok:
        names = ' '.join(ulib.base(n) for n, _, _ in ok)
        print('   ok: ' + (names if a.full or len(names) < 300 else names[:297] + '...'))

    # twins
    if todo and not a.no_twins:
        import twins
        tw = twins.find_twins(entry, [f[0] for f in todo[:20 * L]], limit=3)
        rows = [(n, h) for n, h in tw.items() if h and h[0][0] != 'trivial']
        section(f'twins of unfinished functions: ' + (f'{len(rows)} have twins (* = twin matches)' if rows else 'none'))
        for n, h in rows[:12 * L]:
            print(f'   {ulib.base(n)[:36]:36s} ' + ' '.join(twins.fmt(x) for x in h))

    # known shapes
    keys = {st} | {ulib.base(n) for n, _, _ in todo if len(ulib.base(n)) >= 6}
    keyre = re.compile(r'\b(' + '|'.join(re.escape(k) for k in sorted(keys, key=len, reverse=True)) + r')\b')
    status = open(os.path.join(ulib.GM, 'STATUS.md')).read().split('\n')
    rs = next((i for i, l in enumerate(status) if l.startswith('**Recurring unsolved shapes')), None)
    rec, rec_lines = [], set()
    if rs is not None:
        re_ = next((i for i in range(rs + 1, len(status)) if status[i].startswith('**') or status[i].startswith('#')),
                   len(status))
        bullet = None
        for i in range(rs + 1, re_):
            if status[i].startswith('- '): bullet = [i]; rec.append(bullet)
            elif bullet is not None and status[i].startswith('  '): bullet.append(i)
        rec = [b for b in rec if keyre.search(' '.join(status[i] for i in b))]
        rec_lines = {i for b in rec for i in b}
    tricks = []
    tp = os.path.join(ulib.GM, 'docs/matching-tricks.md')
    if os.path.exists(tp):
        head, hits = None, {}
        for l in open(tp):
            if l.startswith('#'): head = l.strip('# \n')
            elif head and keyre.search(l): hits.setdefault(head, set()).update(keyre.findall(l))
        tricks = [f'{h} [{", ".join(sorted(k))[:60]}]' for h, k in hits.items()]
    if rec or tricks:
        section('known shapes (STATUS.md recurring / docs/matching-tricks.md)')
        for b in rec[:6 * L]: print('   S: ' + clip(' '.join(status[i].strip() for i in b), 220))
        for t in tricks[:6 * L]: print('   T: ' + clip(t))

    # STATUS mentions
    sre = re.compile(r'\b' + re.escape(st) + r'\b')
    ment = [l for i, l in enumerate(status) if sre.search(l) and i not in rec_lines]
    if ment:
        section(f'STATUS.md mentions ({len(ment)})')
        for l in ment[:8 * L]: print('   ' + clip(l))
        if len(ment) > 8 * L: print(f'   ... {len(ment) - 8 * L} more (--full)')

    # header comment
    if os.path.exists(srcp):
        hdr = []
        for l in open(srcp):
            if l.startswith('//') or (hdr and l.strip().startswith('*')) or l.startswith('/*'): hdr.append(l.rstrip())
            elif l.strip() == '' and not hdr: continue
            else: break
        if hdr:
            section('source header')
            for l in hdr[:10 * L]: print('   ' + clip(l, 160))

    # data readiness
    if not a.no_data:
        if data:
            section('data: splits present (dataext.py ' + st + ' prints the declarations)')
        else:
            r = subprocess.run([sys.executable, os.path.join(ulib.HERE, 'dataext.py'), st, '--suggest'],
                               cwd=ulib.GM, capture_output=True, text=True)
            out = r.stdout.split('\n')
            summ = [l for l in out if l.startswith('// ') and not l.startswith('// ----') and not l.startswith('// lbl')
                    and not l.startswith('// 0x') and l != '// splits.txt'][:8 * L]
            sp = out.index('// splits.txt') if '// splits.txt' in out else None
            splits = [' '.join(l.split()) for l in out[sp + 1:] if l.strip()] if sp is not None else []
            section('data: no splits yet; dataext.py --suggest' + ('' if r.returncode == 0 else ' FAILED'))
            for l in summ: print('   ' + clip(l, 160))
            if splits: print('   proposed: ' + '; '.join(splits)[:300])
            if r.returncode: print('   ' + clip(r.stderr.strip().split('\n')[-1]))

if __name__ == '__main__':
    main()
