#!/usr/bin/env python3
"""ulib.py: shared helpers for the tools/matching toolkit (see docs/toolkit.md). Not a command.

Units are named like their splits.txt entry without directory/extension (u_802D36E4, SpiritGun) or by the full
entry (game/u_802D36E4.cpp). Functions are named by their symbols.txt name, its base name before `__`, a unique
substring, or an address (0x802D3A58). Everything is repo-relative (GM env var overrides the repo root, as in
common.py). Scratch compiles use the unit's exact build.ninja command (same compiler, same flags) and write only
under build/scratch/; they never touch src/ or the real build objects."""
import os, re, shlex, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from common import GM, dol_text, elf_funcs, disasm  # noqa: E402,F401

CFG = os.path.join(GM, 'config/GITE01')
SCRATCH = os.path.join(GM, 'build/scratch')

# ------------------------------------------------------------------ config
_units = None
def units():
    """{'game/u_X.cpp': {'.text': (lo, hi), ...}} in splits.txt order."""
    global _units
    if _units is None:
        _units, cur = {}, None
        for l in open(os.path.join(CFG, 'splits.txt')):
            if l and not l[0].isspace() and l.rstrip().endswith(':') and l.strip() != 'Sections:':
                cur = l.strip()[:-1]; _units[cur] = {}
            elif cur:
                m = re.match(r'\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)', l)
                if m: _units[cur][m[1]] = (int(m[2], 16), int(m[3], 16))
    return _units

def unit(q):
    """Resolve a unit name -> (entry, sections). Exits with a message if unknown/ambiguous."""
    us = units()
    if q in us: return q, us[q]
    hits = [k for k in us if os.path.splitext(os.path.basename(k))[0] == q or os.path.splitext(k)[0] == q]
    if len(hits) != 1:
        sys.exit(f'unit {q!r}: ' + ('not in splits.txt' if not hits else 'ambiguous: ' + ' '.join(hits)))
    return hits[0], us[hits[0]]

def stem(entry): return os.path.splitext(os.path.basename(entry))[0]
def src_path(entry): return os.path.join('src', entry)
def obj_path(entry): return os.path.join('build/GITE01/src', os.path.splitext(entry)[0] + '.o')

def unit_of_addr(addr):
    for k, secs in units().items():
        lo, hi = secs.get('.text', (0, 0))
        if lo <= addr < hi: return k
    return None

_syms = None
def symbols():
    """[(name, sec, addr, attrs)] from symbols.txt."""
    global _syms
    if _syms is None:
        _syms = []
        for l in open(os.path.join(CFG, 'symbols.txt')):
            m = re.match(r'(\S+) = (\.?\w+):0x([0-9A-Fa-f]+); //(.*)', l)
            if m:
                attrs = dict(a.split(':', 1) for a in m[4].split() if ':' in a)
                _syms.append((m[1], m[2], int(m[3], 16), attrs))
    return _syms

def funcs_in(lo, hi):
    """[(name, addr, size)] of .text functions in [lo, hi), by address."""
    return sorted(((n, a, int(at.get('size', '0'), 16)) for n, s, a, at in symbols()
                   if s == '.text' and at.get('type') == 'function' and lo <= a < hi), key=lambda t: t[1])

def unit_funcs(entry):
    lo, hi = units()[entry]['.text']
    return funcs_in(lo, hi)

def base(name):
    m = re.match(r'(.+?)__', name)
    return m[1] if m else name

def func(entry, q):
    """Resolve a function of the unit -> (name, addr, size)."""
    fs = unit_funcs(entry)
    if re.fullmatch(r'(0x)?[0-9A-Fa-f]{8}', q):
        a = int(q, 16); hits = [f for f in fs if f[1] == a]
    else:
        hits = [f for f in fs if f[0] == q] or [f for f in fs if base(f[0]) == q] or [f for f in fs if q in f[0]]
    if len(hits) != 1:
        sys.exit(f'function {q!r} in {entry}: ' + ('not found' if not hits else
                 'ambiguous: ' + ' '.join(h[0] for h in hits)))
    return hits[0]

def configure_line(entry):
    for l in open(os.path.join(GM, 'configure.py')):
        if f'"{entry}"' in l and 'Object(' in l: return l.strip()
    return None

# ------------------------------------------------------------------ retail bytes / diffs
_texts = None
def retail(addr, size):
    global _texts
    if _texts is None: _texts = dol_text()
    for b, t in _texts:
        if b <= addr < b + len(t): return t[addr - b:addr - b + size]
    return b''

def obj_funcs(obj):
    """{name: (code, mask)} of an ELF object's functions."""
    return {n: (c, m) for n, c, m in elf_funcs(obj)}

def find_compiled(of, name):
    """Look up a symbols.txt name in obj_funcs output: exact, else a unique same-base name."""
    if name in of: return of[name]
    hits = [k for k in of if base(k) == base(name)]
    return of[hits[0]] if len(hits) == 1 else None

def ndiff(code, mask, addr, size):
    """Differing instruction words (relocations masked), same rule as mdiff.py; None if not compiled."""
    if code is None: return None
    tgt = retail(addr, size)
    n = 0
    for k in range(max(len(code), size) // 4):
        same = k < len(code) // 4 and k < size // 4 and all(
            (code[4 * k + j] & mask[4 * k + j]) == (tgt[4 * k + j] & mask[4 * k + j]) for j in range(4))
        n += not same
    return n

def score_funcs(of, fl):
    """{name: diffs or None} for [(name, addr, size)] against an obj_funcs dict."""
    out = {}
    for n, a, z in fl:
        f = find_compiled(of, n)
        out[n] = None if f is None else ndiff(f[0], f[1], a, z)
    return out

# ------------------------------------------------------------------ building
def ninja_obj(entry):
    """Build the unit's real object with ninja (project flags). Returns (ok, log)."""
    r = subprocess.run(['ninja', obj_path(entry)], cwd=GM, capture_output=True, text=True)
    return r.returncode == 0, r.stdout[-3000:] + r.stderr[-1000:]

_cmds = {}
def compile_cmd(entry):
    """The unit's compile command from build.ninja as an argv list containing the placeholders @SRC@ / @OBJ@."""
    if entry not in _cmds:
        r = subprocess.run(['ninja', '-t', 'commands', obj_path(entry)], cwd=GM, capture_output=True, text=True)
        line = r.stdout.strip().split('\n')[-1].split(' && ')[0]
        argv = shlex.split(line)
        if '-c' not in argv or '-o' not in argv: sys.exit('cannot parse compile command for ' + entry + ':\n' + line)
        argv = [a for a in argv if a != '-MMD']
        argv[argv.index('-c') + 1] = '@SRC@'; argv[argv.index('-o') + 1] = '@OBJ@'
        _cmds[entry] = argv
    return list(_cmds[entry])

def compiler_of(argv):
    m = next((re.search(r'build/compilers/(.+)/mwcc', a) for a in argv if 'mwcceppc' in a), None)
    return m[1] if m else '?'

def scratch_dir(tag):
    d = os.path.join(SCRATCH, f'{tag}-{os.getpid()}')
    os.makedirs(d, exist_ok=True)
    return d

def scratch_compile(entry, text, workdir, cc=None, extra=(), flags=None):
    """Compile `text` as the unit's source with its build.ninja command, as workdir/<unit file name> (same base name
    as the real source, so __sinit_<name> and similar names are unchanged) -> workdir/<stem>.o.
    cc (e.g. 'GC/2.0') / extra flags / full flag list override are for evidence tools only (cmpcc.py).
    Returns (obj path or None, compiler log tail)."""
    os.makedirs(workdir, exist_ok=True)
    src = os.path.join(workdir, os.path.basename(entry))
    obj = os.path.join(workdir, stem(entry) + '.o')
    open(src, 'w').write(text)
    if os.path.exists(obj): os.remove(obj)
    argv = compile_cmd(entry)
    if cc:
        argv = [re.sub(r'build/compilers/[^ ]+?/mwcceppc', f'build/compilers/{cc}/mwcceppc', a) for a in argv]
    i = argv.index('-c')
    if flags is not None: argv = argv[:3] + flags + argv[i:]
    argv = argv[:argv.index('-c')] + list(extra) + argv[argv.index('-c'):]
    argv = [src if a == '@SRC@' else obj if a == '@OBJ@' else a for a in argv]
    r = subprocess.run(argv, cwd=GM, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    return (obj if os.path.exists(obj) else None), (r.stdout + r.stderr)[-2500:]

# ------------------------------------------------------------------ current asm (dtk split of the current config)
def fresh_asm_dir():
    """build/dataext/asm: dtk split of the CURRENT config (re-split when splits/symbols/config.yml are newer).
    build/GITE01/asm can hold stale files from older splits; use this instead."""
    import dataext
    return dataext.fresh_split()

def current_asm_files():
    """[(path relative to the asm dir, abs path)] written by the latest split (dtk leaves files of units that no
    longer exist; those are older than the split and skipped)."""
    d = fresh_asm_dir()
    t0 = os.path.getmtime(os.path.join(os.path.dirname(d), 'stamp')) - 120
    out = []
    for root, _, files in os.walk(d):
        for f in files:
            p = os.path.join(root, f)
            if f.endswith('.s') and os.path.getmtime(p) >= t0: out.append((os.path.relpath(p, d), p))
    return sorted(out)

def asm_file(entry):
    p = os.path.join(fresh_asm_dir(), os.path.splitext(entry)[0] + '.s')
    return p if os.path.exists(p) else None

INS = re.compile(r'/\* ([0-9A-F]{8}) [0-9A-F]+ +((?:[0-9A-F]{2} ){4})\*/\s+(.*)')
def asm_funcs(path):
    """{fn: [(addr, insn text)]} from a dtk .s file."""
    out, cur = {}, None
    for line in open(path):
        if line.startswith('.fn '): cur = line.split()[1].rstrip(','); out[cur] = []; continue
        if line.startswith('.endfn'): cur = None; continue
        if cur:
            m = INS.match(line)
            if m: out[cur].append((int(m[1], 16), m[3].strip()))
            elif line.startswith('.L_'): out[cur].append((None, line.strip()))
    return out

# ------------------------------------------------------------------ misc
def report_unit(entry):
    """objdiff report.json entry of the unit (may be older than the object: it is written by a full ninja)."""
    import json
    p = os.path.join(GM, 'build/GITE01/report.json')
    if not os.path.exists(p): return None
    name = 'main/' + os.path.splitext(entry)[0]
    return next((u for u in json.load(open(p))['units'] if u['name'] == name), None)

_dm = {}
def demangle(names):
    """{mangled: demangled} using build/tools/dtk demangle (names without `__` are returned as is)."""
    todo = [n for n in names if n not in _dm]
    for n in todo:
        if '__' not in n: _dm[n] = n; continue
        r = subprocess.run([os.path.join(GM, 'build/tools/dtk'), 'demangle', n], capture_output=True, text=True)
        _dm[n] = r.stdout.strip() or n
    return {n: _dm[n] for n in names}

def rel(p): return os.path.relpath(p, GM)

def diff_lines(code, mask, addr, size, ctx=1, full=False):
    """mdiff-style lines (ours | retail, `!!` on differing words); only differing lines +-ctx unless full."""
    tgt = retail(addr, size)
    mine, theirs = disasm(code, addr), disasm(tgt, addr)
    n = max(len(code), size) // 4
    bad = []
    rows = []
    for k in range(n):
        same = k < len(code) // 4 and k < size // 4 and all(
            (code[4 * k + j] & mask[4 * k + j]) == (tgt[4 * k + j] & mask[4 * k + j]) for j in range(4))
        if not same: bad.append(k)
        rows.append(f'{addr + 4 * k:08x} {"  " if same else "!!"} {mine[k] if k < len(mine) else "":38s} | '
                    f'{theirs[k] if k < len(theirs) else ""}')
    if full: return rows
    keep = sorted({j for k in bad for j in range(k - ctx, k + ctx + 1) if 0 <= j < n})
    out, prev = [], None
    for j in keep:
        if prev is not None and j != prev + 1: out.append('   ...')
        out.append(rows[j]); prev = j
    return out
