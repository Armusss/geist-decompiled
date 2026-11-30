#!/usr/bin/env python3
"""twins.py UNIT [FUNC...] [--near R] | twins.py --port TWIN_UNIT TWIN_FUNC UNIT FUNC

List twins of a unit's functions anywhere in the game: `=` identical normalised asm (labels, symbol names and call
targets ignored), `~` near-identical (difflib ratio >= R on normalised instructions, default 0.90, size within 15%).
A trailing `*` marks a twin whose function already matches (report.json 100%): its source can be ported.
Asm comes from a dtk split of the CURRENT config (build/dataext/asm, refreshed when splits/symbols change), not the
possibly stale build/GITE01/asm. Index cached in build/dataext/twins.pickle.

--port prints TWIN_FUNC's source from its unit with the twin's relocated symbols (calls, data) renamed to the
target's symbols, pairing relocations in order. Read it before pasting: types and field names may need care.
Examples: python3 tools/matching/twins.py u_802D36E4
          python3 tools/matching/twins.py --port ThermoBeh ThermoCheck u_802D36E4 WatchCheck"""
import argparse, difflib, os, pickle, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

def norm(l):
    l = re.sub(r'(\.L_|lbl_|fn_|jumptable_)[0-9A-F]{8}', 'X', l)
    l = re.sub(r'\b(bl|b) \S+', r'\1 F', l)
    l = re.sub(r'\S+@(ha|l|sda21)', r'S@\1', l)
    return l

def index():
    """{(entry, fn): (addr, [normalised insns])} over every unit of the current split."""
    d = ulib.fresh_asm_dir()
    pk = os.path.join(os.path.dirname(d), 'twins.pickle')
    stamp = os.path.join(os.path.dirname(d), 'stamp')
    if os.path.exists(pk) and os.path.getmtime(pk) >= os.path.getmtime(stamp):
        return pickle.load(open(pk, 'rb'))
    byfile = {os.path.splitext(k)[0] + '.s': k for k in ulib.units()}
    idx = {}
    for relp, path in ulib.current_asm_files():
        entry = byfile.get(relp, relp[:-2])
        for fn, ins in ulib.asm_funcs(path).items():
            code = [norm(t) for a, t in ins if a is not None]
            if code: idx[(entry, fn)] = (next(a for a, t in ins if a is not None), code)
    pickle.dump(idx, open(pk, 'wb'))
    return idx

def matched_set():
    """{(entry, fn)} of functions at 100% in report.json."""
    import json
    p = os.path.join(ulib.GM, 'build/GITE01/report.json')
    out = set()
    if not os.path.exists(p): return out
    ent = {'main/' + os.path.splitext(k)[0]: k for k in ulib.units()}
    for u in json.load(open(p))['units']:
        e = ent.get(u['name'])
        for f in u.get('functions', []):
            if f.get('fuzzy_match_percent') == 100.0: out.add((e, f['name']))
    return out

def find_twins(entry, fns, near=0.90, idx=None, matched=None, limit=6):
    """{fn: [(kind '='/'~', entry, fn, ratio, matched)]} for twins outside this unit."""
    idx = idx or index()
    matched = matched if matched is not None else matched_set()
    exact = {}
    for k, (a, c) in idx.items(): exact.setdefault(tuple(c), []).append(k)
    out = {}
    for fn in fns:
        me = idx.get((entry, fn))
        if not me: continue
        code = me[1]
        if len(code) < 4:
            out[fn] = [('trivial', len(exact.get(tuple(code), [])) - 1)]; continue
        hits = [('=', k[0], k[1], 1.0, k in matched) for k in exact.get(tuple(code), []) if k[0] != entry]
        if near and near < 1 and len(code) >= 8:
            have = {(h[1], h[2]) for h in hits}
            sm = difflib.SequenceMatcher(None, autojunk=False); sm.set_seq2(code)
            lo, hi = len(code) * 0.85, len(code) * 1.15
            for k, (a, c) in idx.items():
                if k[0] == entry or k in have or not lo <= len(c) <= hi: continue
                sm.set_seq1(c)
                if sm.real_quick_ratio() < near or sm.quick_ratio() < near: continue
                r = sm.ratio()
                if r >= near: hits.append(('~', k[0], k[1], r, k in matched))
        hits.sort(key=lambda h: (h[0] != '=', not h[4], -h[3]))
        out[fn] = hits[:limit]
    return out

def fmt(h):
    if h[0] == 'trivial': return f'({h[1]} trivial twins)'
    return f'{h[0]}{ulib.stem(h[1])}:{h[2]}' + (f'({h[3]:.2f})' if h[0] == '~' else '') + ('*' if h[4] else '')

# ------------------------------------------------------------------ port
def relocs(entry, fn):
    p = ulib.asm_file(entry)
    out = []
    for a, ins in ulib.asm_funcs(p).get(fn, []):
        if a is None: continue
        b = re.match(r'b(l)?\s+(\S+)$', ins)
        if b and not b[2].startswith('.L_'): out.append(b[2]); continue
        out += re.findall(r'([\w$@.]+)@(?:ha|l|sda21)', ins)
    return out

def port(tu, tf, gu, gf):
    te, _ = ulib.unit(tu); ge, _ = ulib.unit(gu)
    tf = ulib.func(te, tf)[0]; gf = ulib.func(ge, gf)[0]
    a, b = relocs(te, tf), relocs(ge, gf)
    if len(a) != len(b): print(f'// WARNING relocation count {len(a)} vs {len(b)}: not a clean twin')
    mp = {}
    for x, y in zip(a, b):
        if x != y:
            bx, by = ulib.base(x), ulib.base(y)
            if bx in mp and mp[bx] != by: print(f'// CONFLICT {bx} -> {mp[bx]} / {by}')
            mp[bx] = by
    src = open(os.path.join(ulib.GM, ulib.src_path(te))).read()
    bn = ulib.base(tf)
    m = re.search(r'^[^\n;#]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(bn), src, re.M)
    if not m: sys.exit(f'// definition of {bn} not found in {ulib.src_path(te)}')
    i = m.start()
    k = src.rfind('\n', 0, i - 1)
    while k > 0 and src[src.rfind('\n', 0, k) + 1:k].lstrip().startswith('//'): k = src.rfind('\n', 0, k)
    depth, j = 0, m.end() - 1
    while True:
        depth += {'{': 1, '}': -1}.get(src[j], 0)
        if depth == 0: break
        j += 1
    body = src[i:j + 1]
    mp[bn] = ulib.base(gf)
    for x, y in sorted(mp.items(), key=lambda t: -len(t[0])):
        body = re.sub(r'\b%s\b' % re.escape(x), y, body)
    print(f'// ported from {ulib.stem(te)} {tf}; renamed: ' + ', '.join(f'{x}->{y}' for x, y in mp.items() if x != y))
    print(body)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('args', nargs='+'); ap.add_argument('--near', type=float, default=0.90)
    ap.add_argument('--port', action='store_true'); ap.add_argument('--limit', type=int, default=6)
    a = ap.parse_args()
    if a.port:
        if len(a.args) != 4: sys.exit('--port TWIN_UNIT TWIN_FUNC UNIT FUNC')
        return port(*a.args)
    entry, _ = ulib.unit(a.args[0])
    fl = ulib.unit_funcs(entry)
    if len(a.args) > 1: fl = [ulib.func(entry, q) for q in a.args[1:]]
    tw = find_twins(entry, [f[0] for f in fl], a.near, limit=a.limit)
    for n, ad, z in fl:
        print(f'{ad:08X} {n[:40]:40s} {z:#6x}  ' + ' '.join(fmt(h) for h in tw.get(n, [])))

if __name__ == '__main__':
    main()
