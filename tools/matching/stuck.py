#!/usr/bin/env python3
"""stuck.py UNIT FUNC [--budget SECS] [--dry-run] [--only TOOL] [--stackperm DECLS_JSON TARGET_JSON]
One command for a function that is close but not matching: it measures what is still different, classifies it,
runs the search tool that fits that kind of problem, falls back to the next tool in the chain, and appends one
JSON line per run to ~/geist-work/ds/lead/stuck_log.jsonl (override: STUCK_LOG) so the routing can be learned later.
It never edits the source: it prints the best candidate per tool and a recommendation; port by hand under the rules.
Run it from your worktree root after `ninja` (it builds the unit's object itself). See docs/stuck.md.

CLASSES (stable names, used in the log; counts use the permuter's vocabulary, see ~/geist-work/ds/lead/permbandit.md)
  MATCH       0 differing words.
  REG_ONLY    same opcodes and offsets; only register numbers differ (a commutative operand swap such as
              `fmuls f2,f0` vs `fmuls f0,f2` is REG_ONLY with commut>0).
  STACK_ONLY  same opcodes; only r1-relative offsets differ (slot order / frame size).
  REG_STACK   register numbers and r1 offsets differ.
  ORDER       same multiset of opcodes, different order (scheduling / evaluation order).
  MIXED       ORDER plus a different multiset of r1 offsets (stack slots moved too).
  BRANCH      branch layout: only branch opcodes were added/removed/moved, or branch targets differ.
  POOL        only constant-pool / SDA / string-offset immediates differ: not fixable inside this function.
  STRUCTURAL  different opcodes, calls, constants or instruction count: fix the source logic first (no tool).
  NOTCOMPILED the function is not in the unit's object.
Counts: n/tn (our/retail words), bad (differing words), same_diff (same opcode, operands differ), reg (differing
register operand fields), stack (differing r1 offsets), pool, imm (other immediates), br (branch targets),
reord (bad words with another opcode while the multiset is equal), ins/del (surplus opcodes ours/retail),
blocks (non-equal opcode blocks), commut (REG_ONLY words that are a commutative operand swap).

ROUTING (first tool that reaches 0 ends the run; every other tool is the fallback of the previous one)
  REG_ONLY    declperm -> variants -> permone        (variants = operand swaps + adjacent-statement swaps)
  STACK_ONLY  stackperm (only with --stackperm) -> declperm -> permone
  REG_STACK   declperm -> permone
  ORDER       variants -> permone
  MIXED       declperm -> variants -> permone
  BRANCH      permone
  POOL / STRUCTURAL / NOTCOMPILED / MATCH: stop and say why.
--budget is the overall wall-clock budget (default 900). Tools run one at a time under nice with at most 2 workers
(-j2). Only processes started by stuck.py are ever killed.
Example: python3 tools/matching/stuck.py u_800DE0C4 SaveCommand --budget 300"""
import argparse, collections, difflib, json, os, re, shutil, signal, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib
import declperm

HOME = os.path.expanduser('~')
LOG = os.environ.get('STUCK_LOG') or os.path.join(HOME, 'geist-work/ds/lead/stuck_log.jsonl')
PERMONE = os.path.join(HOME, 'geist-work/ds/lead/permone.sh')
STACKPERM = os.path.join(HOME, 'geist-work/helper-game-b/stackperm.py')

CHAINS = {
    'REG_ONLY': ['declperm', 'variants', 'permone'],
    'STACK_ONLY': ['stackperm', 'declperm', 'permone'],
    'REG_STACK': ['declperm', 'permone'],
    'ORDER': ['permone'],  # 2026-12-10 test: generated swaps never helped ORDER; permone found the only fix
    'MIXED': ['declperm', 'variants', 'permone'],
    'BRANCH': ['permone'],
    'POOL': [], 'STRUCTURAL': [], 'NOTCOMPILED': [], 'MATCH': [],
}
STOP_MSG = {
    'MATCH': 'already matches; nothing to do.',
    'POOL': 'only constant-pool / SDA / string-offset immediates differ. That is decided by data layout and other '
            'functions of the unit, not by this function: no search tool can fix it here.',
    'STRUCTURAL': 'opcodes, calls, constants or the instruction count differ. Fix the source logic first; '
                  'permutation tools only help once the same instructions are emitted.',
    'NOTCOMPILED': 'the function is not in the compiled object (undrafted, or named differently in the source).',
}

# --------------------------------------------------------------------------- classification
BRANCH_MN = re.compile(r'^b(dnz|dz|lt|le|eq|ge|gt|ne|nl|ng|so|ns|un|nu|ctr|lr|c)?[+-]?(ctr|lr)?$')
REGATOM = re.compile(r'^(r\d+|f\d+|cr\d|crf\d|\d)$')
COMMUT = {'fmuls', 'fmul', 'fadds', 'fadd', 'add', 'mullw', 'and', 'or', 'xor'}

def is_branch(mn): return BRANCH_MN.match(mn) is not None

def parse(line):
    line = line.split('#')[0].split('<')[0].strip()
    p = line.split(None, 1)
    mn = p[0] if p else ''
    ops = []
    for o in (p[1].split(',') if len(p) > 1 else []):
        o = o.strip()
        m = re.match(r'^(-?\w+)\((\w+)\)$', o)
        ops += [m[1], m[2]] if m else [o]
    return mn, ops

def classify(code, mask, addr, size):
    tgt = ulib.retail(addr, size)
    mine, theirs = ulib.disasm(code, addr), ulib.disasm(tgt, addr)
    po = [parse(x) for x in mine]; pt = [parse(x) for x in theirs]
    no, nt = len(code) // 4, size // 4
    for k in range(min(no, len(po))):    # `addi rD,rA,sym@l` with rA masked by its relocation prints as `li`
        if po[k][0] == 'li' and mask[4 * k:4 * k + 4] != b'\xff\xff\xff\xff':
            po[k] = ('addi', [po[k][1][0], '?', po[k][1][1]])
    c = dict(n=no, tn=nt, bad=0, same_diff=0, reg=0, stack=0, pool=0, imm=0, br=0, reord=0, ins=0, dele=0,
             blocks=0, commut=0)
    bad = [k for k in range(max(no, nt)) if not (k < no and k < nt and all(
        (code[4 * k + j] & mask[4 * k + j]) == (tgt[4 * k + j] & mask[4 * k + j]) for j in range(4)))]
    c['bad'] = len(bad)
    if not bad: return 'MATCH', c
    mo = collections.Counter(m for m, _ in po); mt = collections.Counter(m for m, _ in pt)
    c['ins'] = sum((mo - mt).values()); c['dele'] = sum((mt - mo).values())
    sm = difflib.SequenceMatcher(None, [m for m, _ in po], [m for m, _ in pt], autojunk=False)
    c['blocks'] = sum(1 for t in sm.get_opcodes() if t[0] != 'equal')
    # r1 offset multisets (stack slots in use)
    def slots2(p):
        out = collections.Counter()
        for m, o in p:
            if 'r1' in o:
                imm = [x for x in o if re.match(r'^-?\d+$', x)]
                out[(m, tuple(imm))] += 1
        return out
    if c['ins'] or c['dele'] or no != nt:
        extra = (mo - mt) + (mt - mo)
        if extra and all(is_branch(m) for m in extra) and all(is_branch(m) for m in (mt - mo)):
            return 'BRANCH', c
        return 'STRUCTURAL', c
    if [m for m, _ in po] != [m for m, _ in pt]:
        c['reord'] = sum(1 for k in bad if po[k][0] != pt[k][0])
        c['same_diff'] = c['bad'] - c['reord']
        so, st = slots2(po), slots2(pt)
        c['stack'] = sum(((so - st) + (st - so)).values()) // 2
        # reg diffs among aligned equal-mnemonic bad words
        for k in bad:
            if po[k][0] == pt[k][0] and len(po[k][1]) == len(pt[k][1]):
                c['reg'] += sum(1 for a, b in zip(po[k][1], pt[k][1]) if a != b and REGATOM.match(a) and REGATOM.match(b))
        return ('MIXED' if c['stack'] else 'ORDER'), c
    # same opcode sequence: analyse operands of the differing words
    for k in bad:
        (mn, a), (_, b) = po[k], pt[k]
        c['same_diff'] += 1
        if len(a) != len(b): c['imm'] += 1; continue
        prev_reloc = k > 0 and mask[4 * (k - 1):4 * k] != b'\xff\xff\xff\xff'
        uses_r1 = 'r1' in a or 'r1' in b
        reloc_k = mask[4 * k:4 * k + 4] != b'\xff\xff\xff\xff'
        regdiff = immdiff = False
        for x, y in zip(a, b):
            if x == y or '?' in (x, y): continue
            if REGATOM.match(x) and REGATOM.match(y): c['reg'] += 1; regdiff = True
            elif not reloc_k: immdiff = True
        if immdiff:
            if is_branch(mn): c['br'] += 1
            elif uses_r1: c['stack'] += 1
            elif prev_reloc or 'r2' in b or 'r13' in b: c['pool'] += 1
            else: c['imm'] += 1
        if regdiff and not immdiff and mn in COMMUT and sorted(a[1:]) == sorted(b[1:]) and a[0] == b[0]:
            c['commut'] += 1
    if c['br']: return 'BRANCH', c
    if c['imm']: return 'STRUCTURAL', c
    if c['reg'] and c['stack']: return 'REG_STACK', c
    if c['stack']: return 'STACK_ONLY', c
    if c['reg']: return 'REG_ONLY', c
    return 'POOL', c

# --------------------------------------------------------------------------- running tools
class Runner:
    def __init__(self, t0, budget):
        self.t0, self.budget = t0, budget
    def left(self): return self.budget - (time.time() - self.t0)

_CHILD = []  # process groups of running tools, killed if stuck.py itself is terminated

def _on_term(signum, frame):
    """stuck.py killed (e.g. by an outer `timeout`): stop our tools' process groups too, then exit."""
    for pid in _CHILD:
        try: os.killpg(pid, signal.SIGTERM)
        except ProcessLookupError: pass
    sys.exit(128 + signum)

signal.signal(signal.SIGTERM, _on_term)
signal.signal(signal.SIGHUP, _on_term)

def run_proc(argv, timeout, cwd=None, env=None):
    """Run argv under nice in its own session; kill that process group (ours only) on timeout."""
    try:
        return _run_proc(argv, timeout, cwd, env)
    finally:
        _CHILD.clear()  # finished (or killed): never signal a group id that may be reused

def _run_proc(argv, timeout, cwd=None, env=None):
    p = subprocess.Popen(['nice', '-n', '19'] + argv, cwd=cwd or ulib.GM, stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, start_new_session=True, env=env)
    _CHILD.append(p.pid)
    try:
        out, _ = p.communicate(timeout=timeout)
        return out, False
    except KeyboardInterrupt:
        _on_term(signal.SIGINT, None)
    except subprocess.TimeoutExpired:
        try: os.killpg(p.pid, signal.SIGTERM)
        except ProcessLookupError: pass
        try: out, _ = p.communicate(timeout=10)
        except subprocess.TimeoutExpired:
            try: os.killpg(p.pid, signal.SIGKILL)
            except ProcessLookupError: pass
            out, _ = p.communicate()
        return out or '', True

def compile_seconds(entry):
    t = time.time()
    obj, _ = ulib.scratch_compile(entry, open(os.path.join(ulib.GM, ulib.src_path(entry))).read(),
                                  ulib.scratch_dir('stuckt'))
    shutil.rmtree(ulib.scratch_dir('stuckt'), ignore_errors=True)
    return time.time() - t if obj else None

def decl_blocks(entry, fname, init):
    """[(block index, lines, orders)] of the declaration blocks declperm would permute."""
    text = open(os.path.join(ulib.GM, ulib.src_path(entry))).read()
    out, b = [], 0
    while True:
        try: regs = declperm.auto_regions(text, fname, b, init)
        except SystemExit: break
        n = len(regs[0][2]); out.append((b, n, __import__('math').factorial(n))); b += 1
    return out

def tool_declperm(entry, fname, secs, tc):
    res = dict(tool='declperm', best=None, zero=False, clean=True, note='', detail='')
    blocks, init = decl_blocks(entry, fname, False), False
    if not blocks: blocks, init = decl_blocks(entry, fname, True), True
    if not blocks:
        res['note'] = 'no block of 2+ local declarations'; return res
    perhead = max(1.0, tc or 2.0)
    best_overall = None; log = []; t_end = time.time() + secs
    for b, n, total in sorted(blocks, key=lambda x: x[2]):
        left = t_end - time.time()
        if left < 10: break
        feasible = int(left * 2 * 0.75 / perhead)      # -j2
        mx = max(2, min(total, feasible))
        argv = [sys.executable, os.path.join(ulib.HERE, 'declperm.py'), entry, fname, '--block', str(b), '--max', str(mx),
                '-j', '2', '--top', '3'] + (['--init'] if init else [])
        out, to = run_proc(argv, left + 5)
        m = re.search(r'as written: (\d+)', out)
        rows = re.findall(r'^\s*(\d+)(?: \[others ([+-]\d+)\])?  (.+)$', out.split('compiled')[-1], re.M) if 'compiled' in out else []
        best = int(rows[0][0]) if rows else (int(m[1]) if m else None)
        complete = mx >= total
        log.append(f'block {b} ({n} decls, {total} orders, tried {"all" if complete else mx}{", timed out" if to else ""}):'
                   f' as written {m[1] if m else "?"}, best {rows[0][0] if rows else "?"}'
                   + (f' [others {rows[0][1]}]' if rows and rows[0][1] else '') + (f'  order: {rows[0][2]}' if rows else ''))
        if rows and (best_overall is None or best < best_overall[0]):
            txt = out.split('best text:')[-1].strip() if 'best text:' in out else ''
            best_overall = (best, txt)
        if rows and best == 0: res['zero'] = True; break
    res['best'] = best_overall[0] if best_overall else None
    res['detail'] = '\n'.join(log) + (('\nbest block text:\n' + best_overall[1]) if best_overall and best_overall[0] is not None else '')
    res['note'] = f'{len(log)} block(s) searched'
    return res

def func_text(entry, fname):
    text = open(os.path.join(ulib.GM, ulib.src_path(entry))).read()
    s, e = declperm.func_span(text, fname)
    return text, s, e

CAST = {'float', 'int', 'u8', 'u16', 'u32', 's8', 's16', 's32', 'f32', 'f64', 'char', 'short', 'long', 'double',
        'unsigned', 'signed', 'sizeof', 'void', 'u64', 's64', 'BOOL', 'bool'}
def has_call(line):
    return any(m.group(2) not in CAST for m in re.finditer(r'(^|[^\w])([A-Za-z_]\w*)\s*\(', line))

def idents(s): return set(re.findall(r'[A-Za-z_]\w*', s))

DESC = {}
def operand_right(l, i):
    if i >= len(l): return None
    if l[i] == '(':
        d = 0
        for j in range(i, len(l)):
            d += {'(': 1, ')': -1}.get(l[j], 0)
            if d == 0: return j + 1
        return None
    m = re.match(r'-?[\w.]+(?:(?:->|\.)\w+|\[\w+\])*', l[i:])
    return i + m.end() if m else None

def operand_left(l, i):
    if i > 0 and l[i - 1] == ')':
        d = 0
        for j in range(i - 1, -1, -1):
            d += {')': 1, '(': -1}.get(l[j], 0)
            if d == 0: return j if (j == 0 or not re.match(r'\w', l[j - 1])) else None
        return None
    m = re.search(r'-?[\w.]+(?:(?:->|\.)\w+|\[\w+\])*$', l[:i])
    return m.start() if m else None

def make_variants(entry, fname, commut):
    text, s, e = func_text(entry, fname)
    body = text[s:e]; lines = body.split('\n'); V = []
    stm = lambda l: (l.strip().endswith(';') and not has_call(l) and not declperm.is_decl(l, True)
                     and not re.match(r'\s*(return|if|for|while|else|case|break|continue|goto|switch)\b', l)
                     and '{' not in l and '}' not in l and not l.strip().startswith('//'))
    def lhs(l):
        m = re.match(r'\s*([A-Za-z_]\w*)[^=;]*?\s(?:[-+*/|&^]|<<|>>)?=\s', l)
        return m[1] if m else None
    for i in range(len(lines) - 1):
        a, b = lines[i], lines[i + 1]
        if not (stm(a) and stm(b)): continue
        la, lb = lhs(a), lhs(b)
        if not la or not lb or la == lb: continue
        if la in idents(b.split('=', 1)[-1] if True else b) or lb in idents(a.split('=', 1)[-1]): continue
        if la in idents(b) and la != lhs(b): continue
        new = lines[:i] + [b, a] + lines[i + 2:]
        V.append((f'swap_L{i}', body, '\n'.join(new))); DESC[f'swap_L{i}'] = f'swap `{a.strip()}` and `{b.strip()}`'
    if commut:
        for i, l in enumerate(lines):
            if has_call(l) or l.strip().startswith(('//', '#')) or declperm.is_decl(l, False) or '*' not in l: continue
            for m in re.finditer(r' \* ', l):
                lo, ro = operand_left(l, m.start()), operand_right(l, m.end())
                if lo is None or ro is None: continue
                if re.search(r'[/*]\s*$', l[:lo]): continue        # a / b * c is not commutative with a / c * b
                nl = l[:lo] + l[m.end():ro] + ' * ' + l[lo:m.start()] + l[ro:]
                nm = f'mulswap_L{i}_{lo}'
                V.append((nm, body, '\n'.join(lines[:i] + [nl] + lines[i + 1:]))); DESC[nm] = f'`{l.strip()}` -> `{nl.strip()}`'
    return V[:48]

def tool_variants(entry, fname, secs, cls, c):
    res = dict(tool='variants', best=None, zero=False, clean=True, note='', detail='')
    V = make_variants(entry, fname, commut=c.get('commut', 0) > 0)
    if not V: res['note'] = 'no simple variants could be generated'; return res
    d = ulib.scratch_dir('stuckv'); path = os.path.join(d, 'v.py')
    open(path, 'w').write('V = ' + repr(V) + '\n')
    out, to = run_proc([sys.executable, os.path.join(ulib.HERE, 'variants.py'), ulib.stem(entry), fname, path, '-j', '2'], secs)
    shutil.rmtree(d, ignore_errors=True)
    rows = re.findall(r'^(\S+)  (\d+)(?:  \[others ([+-]\d+)\])?$', out, re.M)
    base = re.search(r'^base (\d+)', out, re.M)
    if rows:
        b = min(rows, key=lambda r: (int(r[1]), abs(int(r[2] or 0))))
        res['best'] = int(b[1]); res['zero'] = res['best'] == 0 and int(b[2] or 0) <= 0
        res['detail'] = f'{len(V)} variants ({"timed out, " if to else ""}base {base[1] if base else "?"}); best {b[0]} -> {b[1]} diffs' + \
            (f' [others {b[2]}]' if b[2] else '') + f'\n  {DESC.get(b[0], b[0])}'
        res['_best_variant'] = b[0]
    res['note'] = f'{len(V)} generated variants'
    return res

def tool_stackperm(args, secs):
    res = dict(tool='stackperm', best=None, zero=False, clean=True, note='', detail='')
    if not args.stackperm:
        res['note'] = 'skipped: needs hand-written aggregate sizes (--stackperm DECLS_JSON TARGET_JSON)'; res['skipped'] = True
        return res
    out, to = run_proc([sys.executable, STACKPERM, ulib.scratch_dir('stuckp'), args.stackperm[0], args.stackperm[1]], secs)
    m = re.search(r'hits (\d+) of (\d+)', out)
    res['detail'] = '\n'.join(out.strip().split('\n')[-6:])
    res['note'] = f'{m[1]} order(s) reproduce the target slots of {m[2]}' if m else 'no result'
    res['zero'] = bool(m and int(m[1]) > 0)
    res['best'] = 0 if res['zero'] else None
    return res

def tool_permone(entry, fname, secs):
    res = dict(tool='permone', best=None, zero=False, clean=None, note='', detail='')
    S = int(min(600, secs - 45))
    if S < 30: res['note'] = 'skipped: not enough budget left'; res['skipped'] = True; return res
    out, to = run_proc(['sh', PERMONE, ulib.stem(entry), fname, str(S)], secs + 5)
    tail = '\n'.join(out.strip().split('\n')[-8:])
    m = re.search(r'minimal diff: (\S+)', out)
    verdict = re.search(r'^(CLEAN|DIRTY)[^\n]*', out, re.M)
    base = re.search(r'base score (\d+)', out)
    res['detail'] = tail
    if 'setup failed' in out: res['note'] = 'setup failed'; return res
    if 'no improvement' in out: res['note'] = f'no improvement over base score {base[1] if base else "?"}'; return res
    if verdict: res['clean'] = verdict[1] == 'CLEAN'; res['verdict'] = verdict[0]
    if m:
        res['minimal_diff'] = m[1]
        try:
            mj = json.load(open(os.path.join(os.path.dirname(m[1]), 'minimal.json')))
            res['perm_score'] = mj.get('recorded_score'); res['minimal_score'] = mj.get('minimal_score')
            res['base_score'] = mj.get('base_score')
            if mj.get('recorded_score') is not None and mj.get('base_score') is not None and \
                    mj['recorded_score'] >= mj['base_score']:
                res['note'] = f'no improvement over base score {mj["base_score"]}'
                res.pop('verdict', None); res['clean'] = None; res.pop('minimal_diff', None); res['ran'] = S; res['detail'] = ''
                return res
            res['zero'] = mj.get('minimal_score') == 0
            res['best'] = 0 if res['zero'] else None
            res['note'] = f'permuter score {mj.get("base_score")} -> {mj.get("recorded_score")} (minimal {mj.get("minimal_score")}; not a diff count)'
        except Exception as ex:
            res['note'] = f'no minimal.json ({ex})'
    res['note'] = (res['note'] + ' ' if res['note'] else '') + f'ran {S}s'
    return res

def approx_from_log(snap):
    """Best candidate of the permuter's edit log as a rough diff count (same_diff+ins+del), None if unavailable."""
    best = None
    try:
        for l in open(os.path.join(snap, 'edit_log.jsonl')):
            j = json.loads(l)
            if 'meta' in j or not j.get('diff'): continue
            d = j['diff']; v = d['same_diff'] + d['ins'] + d['del']
            if best is None or v < best: best = v
    except Exception: pass
    return best

# --------------------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('func')
    ap.add_argument('--budget', type=int, default=900)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--only', choices=['declperm', 'variants', 'stackperm', 'permone'])
    ap.add_argument('--stackperm', nargs=2, metavar=('DECLS_JSON', 'TARGET_JSON'))
    a = ap.parse_args()
    t0 = time.time()
    entry, _ = ulib.unit(a.unit)
    fname, addr, size = ulib.func(entry, a.func)
    ok, log = ulib.ninja_obj(entry)
    if not ok: print(log + '\n!!BUILDFAIL'); sys.exit(2)
    of = ulib.obj_funcs(os.path.join(ulib.GM, ulib.obj_path(entry)))
    comp = ulib.find_compiled(of, fname)
    if comp is None: cls, cnt = 'NOTCOMPILED', {}
    else: cls, cnt = classify(comp[0], comp[1], addr, size)
    print(f'{fname} @{addr:08X} in {entry}: class {cls}')
    if cnt: print('counts: ' + ' '.join(f'{k}={v}' for k, v in cnt.items()))
    chain = CHAINS[cls]
    if a.only: chain = [t for t in chain if t == a.only] or [a.only]
    if not chain:
        print('STOP: ' + STOP_MSG[cls])
    else:
        print('chain: ' + ' -> '.join(chain) + f'  (budget {a.budget}s)')
    rec = dict(time=time.strftime('%Y-%m-%dT%H:%M:%S'), unit=ulib.stem(entry), func=fname, cls=cls, counts=cnt,
               budget=a.budget, planned=chain, tools=[], reached_zero=False, clean=None, dry_run=a.dry_run)
    if a.dry_run:
        if 'declperm' in chain:
            for init in (False, True):
                bl = decl_blocks(entry, fname, init)
                if bl:
                    print(f'declperm: {len(bl)} declaration block(s){" (with --init)" if init else ""}: ' +
                          ', '.join(f'#{b}={n} decls/{t} orders' for b, n, t in bl)); break
            else: print('declperm: no block of 2+ declarations (would be skipped)')
        if 'variants' in chain:
            V = make_variants(entry, fname, cnt.get('commut', 0) > 0)
            print(f'variants: {len(V)} generated ({", ".join(v[0] for v in V[:6])}{" ..." if len(V) > 6 else ""})')
        if 'stackperm' in chain and not a.stackperm:
            print('stackperm: would be skipped (needs --stackperm DECLS_JSON TARGET_JSON)')
        return
    R = Runner(t0, a.budget)
    best_msgs, rec_clean = [], None
    tc = compile_seconds(entry) if 'declperm' in chain else None
    for i, tool in enumerate(chain):
        left = R.left()
        if left < 20: print(f'-- out of budget before {tool}'); break
        later = [t for t in chain[i + 1:] if t != 'stackperm']
        if tool == 'permone': secs = left
        elif tool == 'declperm': secs = left * (0.4 if later else 1)
        elif tool == 'variants': secs = left * (0.25 if 'permone' in later else 1)
        else: secs = min(left * 0.2, 120)
        t1 = time.time()
        print(f'-- {tool} (up to {int(secs)}s)', flush=True)
        r = {'declperm': lambda: tool_declperm(entry, fname, secs, tc),
             'variants': lambda: tool_variants(entry, fname, secs, cls, cnt),
             'stackperm': lambda: tool_stackperm(a, secs),
             'permone': lambda: tool_permone(entry, fname, secs)}[tool]()
        r['seconds'] = round(time.time() - t1, 1)
        if r.get('skipped'): r['seconds'] = 0
        print(f'   best diffs: {r["best"]}  zero: {r["zero"]}' + (f'  verdict: {r.get("verdict")}' if r.get('verdict') else '') +
              f'  [{r["note"]}]  {r["seconds"]}s')
        if r['detail']: print('   ' + r['detail'].replace('\n', '\n   '))
        if r.get('minimal_diff'): print(f'   minimal.diff: {r["minimal_diff"]}')
        rec['tools'].append({k: v for k, v in r.items() if k not in ('detail',)})
        if r['zero']:
            rec['reached_zero'] = True
            rec['clean'] = r.get('clean') if tool == 'permone' else True
            rec['fixed_by'] = tool
            if tool != 'permone' or r.get('clean'): break
    print('\nRECOMMENDATION:')
    if not chain:
        print('  ' + STOP_MSG[cls])
    z = [t for t in rec['tools'] if t['zero']]
    if not chain: pass
    elif z:
        t = z[0]
        if t['tool'] == 'permone':
            print(f'  permone reached 0 ({t.get("verdict")}); read {t.get("minimal_diff")}. '
                  + ('Port the idea by hand if it is an allowed shape.' if t.get('clean') else
                     'It is DIRTY (see lint); only port it if you can express it as an allowed shape.'))
        else:
            print(f'  {t["tool"]} reached 0: apply the best order/variant shown above by hand and re-run fdiff.py.')
    else:
        bests = [(t['best'], t['tool']) for t in rec['tools'] if t['best'] is not None and t['best'] < cnt.get('bad', 0)]
        if bests:
            b = min(bests)
            print(f'  no tool reached 0; closest: {b[1]} with {b[0]} diffs (class {cls}, {cnt.get("bad")} before).')
        else:
            print(f'  no tool improved anything (class {cls}).')
        print('  Consider a different source shape (types, expression form, loop form) or leave it for later.')
    rec['seconds'] = round(time.time() - t0, 1)
    os.makedirs(os.path.dirname(LOG), exist_ok=True)
    with open(LOG, 'a') as f: f.write(json.dumps(rec) + '\n')
    print(f'logged to {LOG}  ({rec["seconds"]}s total)')

if __name__ == '__main__':
    main()
