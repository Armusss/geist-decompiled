#!/usr/bin/env python3
"""order.py UNIT [--all]: function emission order of the compiled unit vs retail.

Scratch-compiles the current source (exact build.ninja command; src/ untouched) and lists retail's functions in
address order beside the object's .text functions in emission order. Flags: `ok` same position and name,
`MOVED` (name matches a retail function at another position; the longest in-order run is kept as reference),
`EXTRA` (in ours only: out-of-line inline, helper, weak), `MISSING` (retail function not compiled, or named
differently in the source). Diffs are positional (mdiff rule) against the retail function of the same name.
Only non-ok rows are printed unless --all. CW emits in source order except for known cases (struct assignment,
see docs/matching-tricks.md "Function order").
Example: python3 tools/matching/order.py u_802D36E4"""
import argparse, os, shutil, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

def lis(seq):
    """indices of a longest increasing subsequence of seq."""
    import bisect
    tails, prev, idx = [], [-1] * len(seq), []
    for i, v in enumerate(seq):
        k = bisect.bisect_left([seq[t] for t in tails], v)
        if k == len(tails): tails.append(i)
        else: tails[k] = i
        prev[i] = tails[k - 1] if k else -1
    out, i = [], tails[-1] if tails else -1
    while i != -1: out.append(i); i = prev[i]
    return set(out)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    entry, _ = ulib.unit(a.unit)
    rf = ulib.unit_funcs(entry)
    d = ulib.scratch_dir('order')
    try:
        obj, log = ulib.scratch_compile(entry, open(os.path.join(ulib.GM, ulib.src_path(entry))).read(),
                                        os.path.join(d, 'o'))
        if obj is None: sys.exit('BUILDFAIL\n' + log)
        ours = ulib.elf_funcs(obj)
    finally:
        shutil.rmtree(d, ignore_errors=True)
    rpos = {}
    for i, (n, ad, z) in enumerate(rf): rpos.setdefault(n, i); rpos.setdefault(ulib.base(n), i)
    mapped = [(k, rpos.get(n, rpos.get(ulib.base(n)))) for k, (n, c, m) in enumerate(ours)]
    seq = [(k, r) for k, r in mapped if r is not None]
    keep = {seq[i][0] for i in lis([r for k, r in seq])}
    seen = set()
    rows, bad = [], 0
    for k, (n, c, m) in enumerate(ours):
        r = mapped[k][1]
        if r is None:
            rows.append((False, f'{k:3d} {"":40s}       | {n[:40]:40s} {len(c):#6x}  EXTRA')); bad += 1; continue
        seen.add(r)
        rn, ad, z = rf[r]
        nd = ulib.ndiff(c, m, ad, z)
        tag = 'ok' if k in keep else 'MOVED'
        bad += tag != 'ok'
        rows.append((tag == 'ok', f'{k:3d} {rn[:40]:40s} {z:#6x} | {"" if n == rn else n[:40]:40s} {len(c):#6x}  {tag}'
                    f'{"" if nd == 0 else f" ({nd} diffs)"}'
                    f'{"" if tag == "ok" else f" retail #{r}"}'))
    for r, (rn, ad, z) in enumerate(rf):
        if r not in seen: rows.append((False, f'  - {rn[:40]:40s} {z:#6x} |  {"":40s}        MISSING (retail #{r})')); bad += 1
    print(f'{ulib.stem(entry)}: retail {len(rf)} functions, ours {len(ours)}; '
          f'{"order matches" if bad == 0 else f"{bad} out of order / extra / missing"}')
    for ok, row in rows:
        if a.all or not ok: print(row)

if __name__ == '__main__':
    main()
