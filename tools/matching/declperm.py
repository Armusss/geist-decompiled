#!/usr/bin/env python3
"""declperm.py UNIT FUNC [--block N] [--init] [--template FILE] [--max N] [-j N] [--top K]: brute-force declaration
(or any line) orders of one function and rank them by FUNC's diff count vs retail.

Default: the N-th (default 0) block of 2+ consecutive declaration lines right after a `{` inside FUNC is permuted.
Declarations with initializers are only included with --init (orders that use a name before it is declared just fail
to compile and are skipped). With --template FILE (a full copy of the unit source), every region between a line
`//@perm` and a line `//@end` is permuted as lines (several regions -> all combinations); use it for statements too.

Every candidate is scratch-compiled with the unit's exact build.ninja command (build/scratch/); src/ is never
modified. More than --max (default 5040) combinations are sampled randomly (--seed). Stops at the first 0 unless
--all. Prints the K best orders (diffs, change of the unit's other functions, order) and the best block's text.
Example: python3 tools/matching/declperm.py u_802D36E4 WatchCheck --init -j 6"""
import argparse, itertools, math, os, random, re, shutil, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

DECL = re.compile(r'^\s*(?:(?:const|unsigned|signed|struct|volatile|static|register|long|short)\s+)*'
                  r'[A-Za-z_][\w:]*(?:<[^;]*>)?(?:\s*[*&]+\s*|\s+)[*&]*\s*[A-Za-z_]\w*\s*(?:\[[^\]]*\])*'
                  r'(?:\s*,\s*[*&]*\s*[A-Za-z_]\w*\s*(?:\[[^\]]*\])*)*\s*(?P<init>=[^;]*)?;\s*(?://.*)?$')
NOTTYPE = {'return', 'goto', 'delete', 'else', 'case', 'throw', 'new'}

def is_decl(line, init):
    m = DECL.match(line)
    if not m or line.split()[0] in NOTTYPE: return False
    return init or not m.group('init')

def func_span(text, name):
    b = re.escape(ulib.base(name))
    m = re.search(r'^[^\n;#]*\b(?:\w+::)?%s\s*\([^;{]*\)\s*(?:const\s*)?\{' % b, text, re.M)
    if not m: sys.exit(f'definition of {ulib.base(name)} not found in the source')
    depth, i = 0, m.end() - 1
    while i < len(text):
        depth += {'{': 1, '}': -1}.get(text[i], 0)
        if depth == 0: return m.start(), i + 1
        i += 1
    sys.exit('unbalanced braces in ' + name)

def auto_regions(text, name, block, init):
    """[(start, end, [lines])] for the chosen declaration block of the function (character offsets)."""
    s, e = func_span(text, name)
    lines = text[s:e].split('\n')
    offs = [s]; [offs.append(offs[-1] + len(l) + 1) for l in lines]
    blocks, k = [], 0
    while k < len(lines):
        if lines[k].rstrip().endswith('{'):
            j = k + 1
            while j < len(lines) and is_decl(lines[j], init): j += 1
            if j - (k + 1) >= 2: blocks.append((k + 1, j))
            k = max(j, k + 1)
        else: k += 1
    if not blocks: sys.exit('no block of 2+ declarations found (try --init or --template)')
    if block >= len(blocks): sys.exit(f'only {len(blocks)} declaration block(s)')
    a, b = blocks[block]
    return [(offs[a], offs[b], lines[a:b])]

def marker_regions(text):
    regs, pos = [], 0
    for m in re.finditer(r'^[ \t]*//@perm[^\n]*\n(.*?)^[ \t]*//@end[^\n]*\n', text, re.M | re.S):
        regs.append((m.start(), m.end(), m.group(1).rstrip('\n').split('\n')))
    if not regs: sys.exit('template has no //@perm ... //@end region')
    return regs

def render(text, regs, perms):
    out, pos = [], 0
    for (s, e, _), p in zip(regs, perms):
        out.append(text[pos:s]); out.append('\n'.join(p) + '\n'); pos = e
    out.append(text[pos:])
    return ''.join(out)

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('func')
    ap.add_argument('--block', type=int, default=0); ap.add_argument('--init', action='store_true')
    ap.add_argument('--template'); ap.add_argument('--max', type=int, default=5040)
    ap.add_argument('--seed', type=int, default=1); ap.add_argument('-j', type=int, default=4)
    ap.add_argument('--top', type=int, default=8); ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    entry, _ = ulib.unit(a.unit)
    tgt = ulib.func(entry, a.func)
    allf = ulib.unit_funcs(entry)
    src = os.path.join(ulib.GM, ulib.src_path(entry))
    if a.template:
        text = open(a.template).read(); regs = marker_regions(text)
    else:
        text = open(src).read(); regs = auto_regions(text, tgt[0], a.block, a.init)
    items = [r[2] for r in regs]
    total = math.prod(math.factorial(len(x)) for x in items)
    if total <= a.max:
        combos = list(itertools.product(*[itertools.permutations(x) for x in items]))
    else:
        rnd = random.Random(a.seed); seen = {tuple(tuple(x) for x in items)}; combos = [tuple(tuple(x) for x in items)]
        while len(combos) < a.max:
            c = tuple(tuple(rnd.sample(x, len(x))) for x in items)
            if c not in seen: seen.add(c); combos.append(c)
    print(f'{tgt[0]}: {len(items)} region(s) of {"/".join(str(len(x)) for x in items)} lines, '
          f'{total} orders, trying {len(combos)}', flush=True)
    d = ulib.scratch_dir('declperm')
    def run(i, c):
        w = os.path.join(d, f'p{i}')
        obj, _ = ulib.scratch_compile(entry, render(text, regs, c), w)
        sc = ulib.score_funcs(ulib.obj_funcs(obj), allf) if obj else None
        shutil.rmtree(w, ignore_errors=True)
        return sc
    res, fails = [], 0
    try:
        base = run(0, tuple(tuple(x) for x in items))  # the order as written
        if base is None: sys.exit('the source as written does not compile')
        present = {k for k, v in base.items() if v is not None}
        osum = lambda s: sum(9999 if s[k] is None else s[k] for k in present if k != tgt[0])
        b_o = osum(base)
        print(f'as written: {base[tgt[0]]}', flush=True)
        with ThreadPoolExecutor(max(1, a.j)) as ex:
            for start in range(0, len(combos), 64 * a.j):
                chunk = combos[start:start + 64 * a.j]
                for c, sc in zip(chunk, ex.map(lambda ic: run(*ic), enumerate(chunk, start))):
                    if sc is None or sc[tgt[0]] is None: fails += 1; continue
                    res.append((sc[tgt[0]], osum(sc) - b_o, c))
                if not a.all and res and min(r[0] for r in res) == 0: break
    finally:
        shutil.rmtree(d, ignore_errors=True)
    res.sort(key=lambda r: (r[0], r[1]))
    print(f'compiled {len(res)}, failed {fails}')
    short = lambda line: re.sub(r'\s*=.*', '', line.strip().rstrip(';')).split()[-1] if line.strip() else ''
    for n, o, c in res[:a.top]:
        print(f'{n:5d}' + (f' [others {o:+d}]' if o else '') + '  ' + ' | '.join(' '.join(short(l) for l in p) for p in c))
    if res:
        print('best text:'); [print('\n'.join(p)) for p in res[0][2]]

if __name__ == '__main__':
    main()
