#!/usr/bin/env python3
"""pick.py [--max N] [--unit U] [--all]: rank near-miss functions as decomp-permuter candidates.

Reads build/GITE01/report.json (run `ninja` first), keeps functions of src/game units that are not yet
matching and whose estimated diff count is small, then for each unit:
  * diffs the ninja build's function against the retail DOL (relocated fields masked, as mdiff.py does);
    `diffs` is mdiff's count (differing instruction slots), so the two tools agree;
  * compiles a probe of the unit: the source preprocessed by mwcc (-EP) into one file, compiled with the unit's
    own cflags plus `-sym on` (line info only).  The probe's code must be byte-identical to the ninja build
    (checked per function; `probe!=build` otherwise and the line mapping is not used);
  * maps every differing instruction (aligned with difflib, so insertions do not smear) to its source line in
    the preprocessed file, and that line to the innermost function definition containing it.  Lines inside
    FUNC's own body count as `own`; lines inside an inline function, template or class method defined earlier
    (or in a header) count as inlined code and are named.
`r/o/i/d` splits the differing slots: r = same instruction, other registers; o = other instruction/order;
i = only an immediate differs (constant/offset); d = only the relocated part differs (SDA vs absolute etc.).
i and d are source facts or data/linkage fixes, not permuter jobs.
Output, best first: codegen diffs before imm/data-only, all differences in FUNC's own body first, free functions
before member functions (`member`: mkperm.py cannot set those up), then fewest diffs.
Without --all, member functions, data-only and mostly-inline (<50% own) rows are hidden.
The probe only reads the compiler's line table; it never changes the real build or its flags."""
import argparse, difflib, json, os, re, struct, subprocess, sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import common                                            # noqa: E402  (tools/matching/common.py)
GM = common.GM

ap = argparse.ArgumentParser()
ap.add_argument('--max', type=int, default=40, help='largest diff count to list (default 40)')
ap.add_argument('--unit', help='only this unit (e.g. u_801E0EDC)')
ap.add_argument('--all', action='store_true', help='also list member functions and mostly-inline candidates')
a = ap.parse_args()
os.chdir(GM)
work = os.path.join(GM, 'build/permuter/pick'); os.makedirs(work, exist_ok=True)

rep = json.load(open('build/GITE01/report.json'))
nin = open('build.ninja').read().replace('$\n', '')
texts = common.dol_text()
def dol(addr, size):
    return next(t[addr - b:addr - b + size] for b, t in texts if b <= addr < b + len(t))

def line_table(obj):
    """DWARF 1 .line of a single-CU object: [(text_offset, line)] sorted by offset"""
    e = open(obj, 'rb').read()
    shoff, = struct.unpack_from('>I', e, 0x20); shnum, shstr = struct.unpack_from('>HH', e, 0x30)
    sh = [struct.unpack_from('>10I', e, shoff + 40 * i) for i in range(shnum)]
    nm = lambda o: e[sh[shstr][4] + o:e.index(b'\0', sh[shstr][4] + o)].decode()
    out = []
    for s in sh:
        if nm(s[0]) != '.line': continue
        d = e[s[4]:s[4] + s[5]]; p = 0
        while p + 8 <= len(d):
            ln, = struct.unpack_from('>I', d, p); end = p + ln; q = p + 8   # base address relocates to .text+0
            while q + 10 <= end:
                line, _, off = struct.unpack_from('>IHI', d, q); q += 10
                if line: out.append((off, line))
            p = end if ln else len(d)
    return sorted(out)

def func_ranges(pp):
    """(first_line, last_line, name) of every function body in the preprocessed text, nested ones included"""
    res = []; stack = []; line = 1; i = 0; n = len(pp); last = 0
    while i < n:
        c = pp[i]
        if c == '\n': line += 1
        elif c in '"\'':
            j = i + 1
            while j < n and pp[j] != c:
                j += 2 if pp[j] == '\\' else 1
            line += pp[i:j].count('\n'); i = j + 1; last = i; continue
        elif c == '/' and pp.startswith('//', i):
            j = pp.find('\n', i); i = j if j > 0 else n; continue
        elif c == '{':
            head = pp[last:i]
            mm = re.search(r'([~\w:]+|operator\s*\S+)\s*\(([^()]|\([^()]*\))*\)\s*(const)?\s*(:[^{;]*)?$', head.strip())
            isfn = bool(mm) and not re.match(r'(if|for|while|switch|catch)$', mm.group(1))
            stack.append((line, mm.group(1) if isfn else None)); last = i + 1
        elif c == '}':
            if stack:
                l0, name = stack.pop()
                if name: res.append((l0, line, name))
            last = i + 1
        elif c == ';':
            last = i + 1
        i += 1
    return res

def unit_cmd(u):
    m = re.search(r'^build build/GITE01/src/game/%s\.o: .*\n((?:  .*\n)+)' % re.escape(u), nin, re.M)
    blk = dict(re.findall(r'^  (\w+) = (.*)$', m.group(1), re.M))
    return (f'build/tools/wibo build/tools/sjiswrap.exe build/compilers/{blk["mw_version"]}/mwcceppc.exe '
            + re.sub(r'\s+', ' ', blk['cflags']).strip())

def diff_slots(code, mask, tgt):
    """mdiff.py's count: instruction slots that differ (masked), over max(len) words"""
    n = max(len(code), len(tgt)) // 4; c = 0
    for k in range(n):
        if not (4 * k + 4 <= len(code) and 4 * k + 4 <= len(tgt)
                and all((code[4 * k + j] & mask[4 * k + j]) == (tgt[4 * k + j] & mask[4 * k + j]) for j in range(4))):
            c += 1
    return c

def kinds(code, mask, tgt):
    """per differing slot: 'd' = our instruction carries a relocation and only the relocated/base-register
    part differs (a data/linkage question: SDA vs absolute, symbol size or section, not codegen),
    'i' = same instruction and registers, only an immediate differs (a constant or field offset in the source),
    'r' = same mnemonic, other registers, 'o' = other instruction or order"""
    mine, theirs = common.disasm(code, 0), common.disasm(tgt, 0)
    c = Counter()
    for k in range(max(len(code), len(tgt)) // 4):
        if 4 * k + 4 <= len(code) and 4 * k + 4 <= len(tgt):
            if all((code[4 * k + j] & mask[4 * k + j]) == (tgt[4 * k + j] & mask[4 * k + j]) for j in range(4)):
                continue
            if mask[4 * k:4 * k + 4] != b'\xff\xff\xff\xff' and code[4 * k] >> 2 == tgt[4 * k] >> 2:
                c['d'] += 1; continue
            if k < len(mine) and k < len(theirs) and mine[k].split()[:1] == theirs[k].split()[:1]:
                regs = lambda t: re.findall(r'\b(?:r|f|cr)\d+\b', t.split(None, 1)[-1]) if ' ' in t else []
                c['i' if regs(mine[k]) == regs(theirs[k]) and 'b' not in mine[k][:1] else 'r'] += 1; continue
        c['o'] += 1
    return c

def our_diff_idx(code, mask, tgt):
    """indices of our instructions that differ after aligning both sides (masked words)"""
    w = lambda b, m, k: bytes(b[4 * k + j] & m[4 * k + j] for j in range(4))
    tm = mask[:len(tgt)] + b'\xff' * max(0, len(tgt) - len(mask))
    ours = [w(code, mask, k) for k in range(len(code) // 4)]
    theirs = [w(tgt, tm, k) for k in range(len(tgt) // 4)]
    idx = set()
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ours, theirs, autojunk=False).get_opcodes():
        if op == 'equal': continue
        if i2 > i1: idx.update(range(i1, i2))
        else: idx.add(min(i1, len(ours) - 1))        # retail has extra instructions here: blame the neighbour
    return sorted(idx)

cands = []
for u in rep['units']:
    md = u.get('metadata', {}); sp = md.get('source_path', '')
    if md.get('auto_generated') or not sp.startswith('src/game/'): continue
    unit = os.path.splitext(os.path.basename(sp))[0]
    if a.unit and unit != a.unit: continue
    fns = []
    for f in u.get('functions', []):
        fz = f.get('fuzzy_match_percent', 0); size = int(f['size'])
        if fz >= 100 or fz <= 0: continue
        if (100 - fz) / 100 * size / 4 > 3 * a.max: continue          # cheap prefilter; exact count below
        fns.append((f['name'], int(f['metadata']['virtual_address']), size))
    if fns: cands.append((unit, sp, fns))

def sym_offsets(obj):
    e = open(obj, 'rb').read()
    shoff, = struct.unpack_from('>I', e, 0x20); shnum, = struct.unpack_from('>H', e, 0x30)
    sh = [struct.unpack_from('>10I', e, shoff + 40 * i) for i in range(shnum)]
    st = next(s for s in sh if s[1] == 2); strt = sh[st[6]]
    offs = {}
    for k in range(st[5] // 16):
        nmo, val, sz, info, other, shndx = struct.unpack_from('>IIIBBH', e, st[4] + 16 * k)
        if info & 0xf == 2:
            offs[e[strt[4] + nmo:e.index(b'\0', strt[4] + nmo)].decode()] = val
    return offs

def text_relocs(obj):
    """{offset in .text: symbol} for the R_PPC_REL24 (bl/b) relocations of a one-.text object"""
    out = subprocess.run([os.path.join(GM, 'build/binutils/powerpc-eabi-objdump'), '-r', '-j', '.text', obj],
                         capture_output=True, text=True).stdout
    return {int(m[1], 16): m[2] for m in re.finditer(r'^([0-9a-f]+) R_PPC_REL24\s+(\S+)', out, re.M)}

def innermost(ranges, ln):
    inner = [r for r in ranges if r[0] <= ln <= r[1]]
    return min(inner, key=lambda r: r[1] - r[0]) if inner else None

rows = []
for unit, sp, fns in cands:
    obj = f'build/GITE01/src/game/{unit}.o'
    if not os.path.exists(obj): continue
    built = {n: (c, k) for n, c, k in common.elf_funcs(obj)}
    todo = []
    for name, addr, size in fns:
        if name not in built: continue                       # not in the source yet
        code, mask = built[name]; tgt = dol(addr, size)
        nd = diff_slots(code, mask, tgt)
        if 0 < nd <= a.max: todo.append((name, nd, size // 4, code, mask, tgt, kinds(code, mask, tgt)))
    if not todo: continue
    cmd = unit_cmd(unit)
    ppf = os.path.join(work, unit + '.pp.cpp'); po = os.path.join(work, unit + '.probe.o')
    r = subprocess.run(f'{cmd} -EP {sp}', shell=True, capture_output=True, encoding='latin-1')  # keeps SJIS bytes
    ok = r.returncode == 0
    if ok:
        open(ppf, 'w', encoding='latin-1').write(r.stdout)
        ok = subprocess.run(f'{cmd} -sym on -c {os.path.relpath(ppf, GM)} -o {os.path.relpath(po, GM)}',
                            shell=True, capture_output=True).returncode == 0
    if ok:
        probe = {n: c for n, c, k in common.elf_funcs(po)}
        offs = sym_offsets(po); ltab = line_table(po); ranges = func_ranges(r.stdout)
        relocs = text_relocs(po); pplines = r.stdout.split('\n')
        inline_names = {rg[2].split('::')[-1] for rg in ranges}
    for name, nd, ninsn, code, mask, tgt, kd in todo:
        member = (name.startswith('__') or ('__' in name and not re.match(r'^\w+?__F', name)))
        if not ok:
            rows.append((unit, name, nd, ninsn, member, kd, 'probe failed', None)); continue
        if probe.get(name) != code or name not in offs:
            rows.append((unit, name, nd, ninsn, member, kd, 'probe!=build', None)); continue
        base = offs[name]; short = name.split('__')[0] if not name.startswith('__') else name
        fl = [ln for lo, ln in ltab if base <= lo < base + len(code)]
        own = innermost(ranges, fl[0]) if fl else None
        # mwcc's line table puts inlined code on the CALLER's line, so a differing instruction is blamed on an
        # inline when its line calls a function whose body this file (or a header) defines and the line's code
        # has no `bl` to it (= it was expanded there); otherwise on FUNC's own body.
        spans = [(lo, ltab[j + 1][0] if j + 1 < len(ltab) else 1 << 30, ln) for j, (lo, ln) in enumerate(ltab)]
        fspans = [(max(lo, base), min(hi, base + len(code)), ln) for lo, hi, ln in spans
                  if lo < base + len(code) and hi > base]
        flines = sorted(set(ln for _, _, ln in fspans))
        where = Counter()
        for k in our_diff_idx(code, mask, tgt):
            o = base + 4 * k
            ln = next((l2 for lo, hi, l2 in fspans if lo <= o < hi), None)
            if ln is None: where['?'] += 1; continue
            # the scheduler mixes neighbouring statements: look at this line's statement and the previous one
            nxt = next((l2 for l2 in flines if l2 > ln), ln + 1)
            prv = max([l2 for l2 in flines if l2 < ln] or [ln])
            txt = '\n'.join(pplines[prv - 1:max(ln, min(nxt - 1, ln + 8))])
            called = set()
            for lo, hi, l2 in fspans:
                if l2 in (prv, ln):
                    called.update(relocs.get(x, '') for x in range(lo, hi, 4))
            called = {c.split('__')[0] if not c.startswith('__') else c for c in called if c}
            inl = [n for n in inline_names if n != short and n not in called
                   and re.search(r'(?<![\w.])' + re.escape(n) + r'\s*(<[^;()]*>)?\s*\(', txt)
                   or n in inline_names and n != short and n not in called
                   and re.search(r'(\.|->)\s*' + re.escape(n) + r'\s*\(', txt)]
            where[','.join(sorted(set(inl))) if inl else 'own'] += 1
        rows.append((unit, name, nd, ninsn, member, kd, None, where))

out = []
for unit, name, nd, ninsn, member, kd, err, where in rows:
    if where:
        tot = sum(where.values()); ownc = where.get('own', 0)
        share = ownc / tot if tot else 0
        inl = ', '.join(f'{k}:{v}' for k, v in where.most_common() if k != 'own')
    else:
        share, inl = -1, err
    dataonly = kd.get('d', 0) + kd.get('i', 0) == sum(kd.values())
    out.append((share, nd, unit, name, ninsn, member, inl, kd, dataonly))
# best first: codegen (not data-only) diffs, all in FUNC's own body, free functions, then fewest diffs
out.sort(key=lambda r: (r[8], -(r[0] >= 0.999), r[5], -r[0], r[1]))
print(f'{"own%":>5} {"diffs":>5} {"insns":>5} {"r/o/i/d":>9}  {"unit":12} {"function":34} notes / inlined code with diffs')
for share, nd, unit, name, ninsn, member, inl, kd, dataonly in out:
    if not a.all and (member or dataonly or (0 <= share < 0.5)): continue
    s = f'{100 * share:5.0f}' if share >= 0 else '    ?'
    rod = f"{kd.get('r', 0)}/{kd.get('o', 0)}/{kd.get('i', 0)}/{kd.get('d', 0)}"
    print(f'{s} {nd:5d} {ninsn:5d} {rod:>9}  {unit:12} {name:34} {"member " if member else ""}'
          f'{"imm/data-only " if dataonly else ""}{inl}')
