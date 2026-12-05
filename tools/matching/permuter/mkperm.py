#!/usr/bin/env python3
"""mkperm.py UNIT FUNC [--repo W] [--out DIR] [--helpers a,b]: set up a decomp-permuter run dir for one function.

  target.o   = build/GITE01/obj/game/UNIT.o (dtk's split of the retail DOL; relocations carry symbols.txt names)
  base.c     = the unit's source preprocessed by mwcc -EP itself (exact headers/macros), cut at the function:
               * everything before the function is kept VERBATIM (C++) as an ignored literal
                 (#pragma _permuter b64literal), so the compiler sees exactly the real context;
               * a C-only copy of those declarations (extern "C" removed, struct tags typedef'd, methods and
                 unparsable chunks dropped, inline bodies reduced to prototypes) is a "pretend" block
                 (#pragma _permuter latedefine) that only pycparser sees;
               * the function itself (and --helpers inline functions just before it) are plain C the permuter edits.
  compile.sh = the unit's exact mw_version + cflags from build.ninja (same as ninja, through wibo + sjiswrap),
               compiling base.c as C++ (-lang=c++ is in the cflags), so C-vs-C++ codegen differences cannot occur.
  objdump    = objdump.py: only FUNC's block, our reloc names renamed to retail names (names.map).
Checks (printed): base.o's FUNC bytes == the real ninja build's FUNC bytes (masked relocs), and the line diff
count base-vs-target. A run dir is only trustworthy if the first check says SAME."""
import argparse, base64, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
# upstream decomp-permuter checkout (never vendored into this repo); run this script with its venv's python
PERM = os.path.expanduser(os.environ.get('GEIST_PERMUTER', '~/geist-work/tools/decomp-permuter'))
if not os.path.exists(os.path.join(PERM, 'permuter.py')):
    sys.exit(f'decomp-permuter not found at {PERM}: set GEIST_PERMUTER')
sys.path.insert(0, PERM)

ap = argparse.ArgumentParser()
ap.add_argument('unit'); ap.add_argument('func')
ap.add_argument('--repo', default=os.environ.get('GM', os.getcwd()))
ap.add_argument('--out')
ap.add_argument('--helpers', default='', help='comma list of inline functions before FUNC to keep as C (editable)')
a = ap.parse_args()
GM = os.path.abspath(a.repo)
# run dirs: $GEIST_PERMUTER_RUNS/UNIT.FUNC, default build/permuter/ in the repo (ignored by git)
runs = os.path.expanduser(os.environ.get('GEIST_PERMUTER_RUNS', os.path.join(GM, 'build/permuter')))
out = os.path.abspath(a.out or os.path.join(runs, f'{a.unit}.{a.func}'))
os.makedirs(out, exist_ok=True)

# ---- unit source, compiler, flags (from build.ninja, exactly what ninja runs)
nin = open(os.path.join(GM, 'build.ninja')).read().replace('$\n', '')
srcrel = None
for ext in ('.cpp', '.c', '.cp'):
    if os.path.exists(os.path.join(GM, 'src/game', a.unit + ext)): srcrel = f'src/game/{a.unit}{ext}'
if not srcrel: sys.exit('no source for ' + a.unit)
m = re.search(r'^build build/GITE01/src/game/%s\.o: (\S+) .*\n((?:  .*\n)+)' % re.escape(a.unit), nin, re.M)
blk = dict(re.findall(r'^  (\w+) = (.*)$', m.group(2), re.M))
mwver = blk['mw_version']; cflags = re.sub(r'\s+', ' ', blk['cflags']).strip()
wibo = os.path.join(GM, 'build/tools/wibo'); sjis = os.path.join(GM, 'build/tools/sjiswrap.exe')
cc = os.path.join(GM, 'build/compilers', mwver, 'mwcceppc.exe')
objdump = os.path.join(GM, 'build/binutils/powerpc-eabi-objdump')

def mwcc(args):
    return subprocess.run(f'"{wibo}" "{sjis}" "{cc}" {cflags} {args}', shell=True, cwd=GM, capture_output=True, text=True)

with open(os.path.join(out, 'compile.sh'), 'w') as f:
    f.write(f'''#!/bin/bash
# {a.unit} {a.func}: {mwver}, cflags from build.ninja (do not edit: must equal the real build)
in=$(readlink -f "$1"); outo=$(readlink -f "$3")
cd "{GM}" && exec "{wibo}" "{sjis}" "{cc}" {cflags} -c "$in" -o "$outo"
''')
os.chmod(os.path.join(out, 'compile.sh'), 0o755)
with open(os.path.join(out, 'env.txt'), 'w') as f:
    f.write(f'FUNC={a.func}\nOBJDUMP={objdump}\nUNIT={a.unit}\nGM={GM}\nSRC={srcrel}\n')
with open(os.path.join(out, 'settings.toml'), 'w') as f:
    # func_name is the name in base.c (a C++ function's source name); objdump.py scores the mangled FUNC
    f.write(f'func_name = "{a.func.split("__")[0] if not a.func.startswith("__") else a.func}"\ncompiler_type = "mwcc"\n'
            f'objdump_command = "{sys.executable} {os.path.join(HERE, "objdump.py")} {out}"\n'
            '\n[weight_overrides]\n# changing the signature makes a C++ overload (mangled name), never a match\n'
            'perm_randomize_function_type = 0\n')
shutil.copy(os.path.join(GM, 'build/GITE01/obj/game', a.unit + '.o'), os.path.join(out, 'target.o'))

# ---- preprocess with the real compiler
r = mwcc(f'-EP {srcrel}')
if r.returncode: sys.exit('mwcc -EP failed\n' + r.stderr[-2000:])
pp = r.stdout

# ---- top-level scanner
def scan(t):
    """yield (start, end, kind) of top-level chunks: kind 'fn' (function definition, end after '}'),
    'decl' (ends after ';'), 'externc' (extern "C" { ... } block, recursed separately)."""
    i, n, start = 0, len(t), 0
    depth = 0; last_close_paren = False; opener_fn = False
    res = []
    while i < n:
        c = t[i]
        if c in '"\'':
            j = i + 1
            while j < n and t[j] != c:
                j += 2 if t[j] == '\\' else 1
            i = j + 1; continue
        if depth == 0:
            mm = re.match(r'extern\s*"C"\s*\{', t[i:])
            if mm and not t[start:i].strip():
                # find matching }
                d = 1; j = i + mm.end()
                while d:
                    if t[j] in '"\'':
                        q = t[j]; j += 1
                        while t[j] != q: j += 2 if t[j] == '\\' else 1
                    elif t[j] == '{': d += 1
                    elif t[j] == '}': d -= 1
                    j += 1
                res.append((i + mm.end(), j - 1, 'externc'))
                i = j; start = j; continue
            if c == ';':
                res.append((start, i + 1, 'decl')); start = i + 1
            elif c == '{':
                prev = t[start:i].rstrip()
                opener_fn = bool(re.search(r'\)\s*(const)?$', prev)) and '=' not in prev.split('(')[0]
                depth = 1
        else:
            if c == '{': depth += 1
            elif c == '}':
                depth -= 1
                if depth == 0 and opener_fn:
                    res.append((start, i + 1, 'fn')); start = i + 1
        i += 1
    if t[start:].strip(): res.append((start, n, 'decl'))
    return res

def chunks(t, base=0):
    for s, e, k in scan(t):
        if k == 'externc':
            yield from chunks(t[s:e], base + s)
        else:
            yield base + s, base + e, k

srcname = a.func.split('__')[0] if not a.func.startswith('__') else a.func
allc = list(chunks(pp))
def fn_name_of(txt):
    head = txt.split('{', 1)[0]
    mm = re.search(r'([A-Za-z_]\w*)\s*\([^()]*(\([^()]*\)[^()]*)*\)\s*(const)?\s*$', head.strip())
    return mm.group(1) if mm else None
hits = [c for c in allc if c[2] == 'fn' and fn_name_of(pp[c[0]:c[1]]) == srcname]
if len(hits) != 1: sys.exit(f'found {len(hits)} definitions of {srcname} in the preprocessed source')
fs, fe, _ = hits[0]
helpers = [h for h in a.helpers.split(',') if h]

# ---- C-ification of one chunk (for the pretend block only)
def cify(txt, kind):
    t = re.sub(r'\bextern\s*"C"\s*', '', txt)
    pre = ''
    for k2, tag in re.findall(r'\b(struct|union|class|enum)\s+([A-Za-z_]\w*)\s*(?:\{|:[^:])', t):
        pre += f'typedef {"struct" if k2 == "class" else k2} {tag} {tag};\n'
    t = re.sub(r'\bclass\b', 'struct', t)
    fwd = re.fullmatch(r'\s*(struct|union|class)\s+(\w+)\s*;\s*', txt)
    if fwd:
        return f'typedef {"struct" if fwd[1] == "class" else fwd[1]} {fwd[2]} {fwd[2]};\n'
    # struct bodies: drop access labels, methods, ctors, statics, base clauses
    t = re.sub(r'\b(public|private|protected)\s*:', '', t)
    t = re.sub(r'(struct\s+\w+)\s*:\s*[^{]*\{', r'\1 {', t)
    if kind == 'fn':
        t = t.split('{', 1)[0].rstrip() + ';'
    t = re.sub(r'\binline\b', '', t)
    # reference params/returns -> pointers (parse only)
    t = re.sub(r'(\w|\*)\s*&(?=\s*\w|\s*[,)])', r'\1 *', t)
    t = re.sub(r'\bbool\b', 'int', t)
    return pre + t

def strip_methods(t):
    """inside struct bodies, drop members that look like methods (name( not (* ), with or without bodies"""
    outp = []; i = 0
    res = re.sub(r'\b(virtual|static|explicit|operator\W*)\b[^;{}]*(\{[^{}]*\}|;)', '', t)
    if re.search(r'\b(struct|union)\s+\w+\s*\{', res):
        head, _, body = res.partition('{')
        body = re.sub(r'~?\b\w+\s*\((?!\s*\*)[^;{}]*\)\s*(const)?\s*(\{[^{}]*\}\s*;?|;)', '', body)
        if not re.search(r'\w', body.rsplit('}', 1)[0]):
            body = ' char __empty; ' + body
        res = head + '{' + body
    return res

from src.ast_util import parse_c, process_pragmas  # the permuter's own parser and pragma handling
from src.error import CandidateConstructionFailure
def parses(txt):
    try:
        parse_c(txt); return True
    except Exception:
        return False

prelude = 'typedef int bool;\n'
pieces = []
for s, e, k in allc:
    if s >= fs: break
    txt = pp[s:e]
    if k == 'fn':
        nm = fn_name_of(txt)
        if nm in helpers:
            continue   # emitted as editable C after the pretend block
    pieces.append(('P', strip_methods(cify(txt, k))))

accepted = prelude
dropped = 0
dropped_txt = []
def try_add(group):
    global accepted, dropped
    cand = accepted + ''.join(g[1] + '\n' for g in group)
    if parses(cand):
        accepted = cand; return
    if len(group) == 1:
        # last resort for a struct: keep the tag typedef only
        # unknown CamelCase types (templates, classes) used inside: declare them opaque and retry
        known_now = set(re.findall(r'\b(\w+)\s*;', ' '.join(re.findall(r'typedef[^;]*;', accepted))))
        unk = [T for T in dict.fromkeys(re.findall(r'\b([A-Z]\w*)\s*\*', group[0][1])) if T not in known_now]
        extra = ''.join(f'typedef struct {T} {T};\n' for T in unk)
        if unk and parses(accepted + extra + group[0][1] + '\n'):
            accepted += extra + group[0][1] + '\n'; return
        dropped_txt.append(group[0][1])
        tds = ''.join(re.findall(r'typedef (?:struct|union|enum) \w+ \w+;\n', group[0][1]))
        if tds and parses(accepted + tds): accepted += tds
        else: dropped += 1
        if group[0][0] == 'C': print('WARNING: helper did not parse as C:', group[0][1][:80])
        return
    h = len(group) // 2
    try_add(group[:h]); try_add(group[h:])
for i in range(0, len(pieces), 32):
    try_add(pieces[i:i + 32])

ftxt = re.sub(r'\bextern\s*"C"\s*', '', pp[fs:fe])
header = pp[fs:fe].split('{', 1)[0].rstrip()
# helpers kept as C are emitted after the pretend block, in order; the real context still has them too,
# so remove them from the ignored literal to avoid redefinition.
lit = pp[:fs]
helper_txt = ''
for s, e, k in allc:
    if s >= fs: break
    if k == 'fn' and fn_name_of(pp[s:e]) in helpers:
        helper_txt += re.sub(r'\bextern\s*"C"\s*', '', pp[s:e]) + '\n'
for s, e, k in sorted([c for c in allc if c[0] < fs and c[2] == 'fn' and fn_name_of(pp[c[0]:c[1]]) in helpers], reverse=True):
    lit = lit[:s] + pp[s:e].split('{', 1)[0].rstrip() + ';\n' + lit[e:]   # keep a prototype in place
lit += '\n' + header + ';\n'          # keeps extern "C" linkage for the C-printed definition
# C++ `new T` in the editable code: an object-like macro the real compiler expands, a variable for pycparser
news = sorted(set(re.findall(r'\bnew\s+([A-Za-z_]\w*)\b(?!\s*[\[(])', helper_txt + ftxt)))
for T in news:
    lit += f'#define __new_{T} (new {T})\n'
    accepted += f'{T}* __new_{T};\n'
    helper_txt = re.sub(r'\bnew\s+%s\b(?!\s*[\[(])' % T, f'__new_{T}', helper_txt)
    ftxt = re.sub(r'\bnew\s+%s\b(?!\s*[\[(])' % T, f'__new_{T}', ftxt)
if re.search(r'\bdelete\s+\w', helper_txt + ftxt):
    lit += '#define __delete(p) (delete (p))\n'
    accepted += 'void __delete(void* p);\n'
    helper_txt = re.sub(r'\bdelete\s+([\w>.-]+)', r'__delete(\1)', helper_txt)
    ftxt = re.sub(r'\bdelete\s+([\w>.-]+)', r'__delete(\1)', ftxt)
    print('rewrote delete p as __delete(p) (the compiler still sees delete)')
if news: print('rewrote new', ', '.join(news), 'as __new_T macros (the compiler still sees new T)')
# type names the editable code declares/casts with but the C copy lacks (templates, classes with bases):
# give pycparser an opaque struct so `T* a = ...` parses as a declaration and not as a multiplication
known = set(re.findall(r'\b(\w+)\s*;', ' '.join(re.findall(r'typedef[^;]*;', accepted))))
ckw = {'int', 'char', 'short', 'long', 'float', 'double', 'void', 'unsigned', 'signed', 'const', 'volatile',
       'struct', 'union', 'enum', 'return', 'sizeof', 'static', 'register', 'else', 'case', 'goto'}
opaque = []
for T in re.findall(r'(?:^|[;{(,]\s*)(?:const\s+)?([A-Za-z_]\w*)\s*\*+\s*(?:\w+\s*[=;,)\[]|\))', helper_txt + ftxt, re.M):
    if T[0].isupper() and T not in known and T not in ckw and T not in opaque: opaque.append(T)
for T in opaque:
    accepted += f'typedef struct {T} {T};\n'
if opaque: print('opaque types for the parser only (no field types for the randomizer):', ', '.join(opaque))
pretend = re.sub(r'(?m)^\s*#.*$', '', accepted)
pretend_only = '\n'.join(l for l in pretend.split('\n'))
# helper prototypes are in the pretend copy already (as prototypes); drop them there to avoid conflicts with defs
for h in helpers:
    pretend_only = re.sub(r'(?m)^[^;{}\n]*\b%s\s*\([^;{}]*\)\s*;' % re.escape(h), '', pretend_only)
b64 = base64.b64encode(lit.encode()).decode()
base = (f'#pragma _permuter b64literal {b64}\n'
        '#pragma _permuter latedefine start\n' + pretend_only + '\n#pragma _permuter latedefine end\n'
        + helper_txt + ftxt + '\n')
open(os.path.join(out, 'base.c'), 'w').write(base)
if not parses(pretend_only + '\n' + helper_txt + ftxt):
    try:
        parse_c(pretend_only + '\n' + helper_txt + ftxt)
    except Exception as ex:
        print('PARSE FAIL for the function (edit base.c by hand):', str(ex)[:600])
open(os.path.join(out, 'dropped.txt'), 'w').write('\n/* ---- */\n'.join(dropped_txt))
print(f'{out}: {len(pieces)} context chunks, {dropped} not representable in C (kept only in the real context)')

# ---- compile base.c exactly as the permuter will, compare with the real build and the target
def compiled_source():
    cpp = subprocess.run(['cpp', '-P', '-nostdinc', '-DPERMUTER', os.path.join(out, 'base.c')], capture_output=True, text=True, check=True).stdout
    return process_pragmas(cpp)
open(os.path.join(out, 'base_expanded.c'), 'w').write(compiled_source())
bo = os.path.join(out, 'base.o')
r = subprocess.run([os.path.join(out, 'compile.sh'), os.path.join(out, 'base_expanded.c'), '-o', bo], capture_output=True, text=True)
if r.returncode: sys.exit('base compile failed:\n' + (r.stdout + r.stderr)[-3000:])
sys.path.insert(0, os.path.join(GM, 'tools/matching'))
os.environ['GM'] = GM
import common
real_o = os.path.join(GM, 'build/GITE01', os.path.splitext(srcrel)[0] + '.o')
subprocess.run(['ninja', os.path.relpath(real_o, GM)], cwd=GM, capture_output=True)
fb = {n: (c, k) for n, c, k in common.elf_funcs(bo)}
fr = {n: (c, k) for n, c, k in common.elf_funcs(real_o)}
# FUNC is the retail (symbols.txt) name. Our object may carry another name for it: a placeholder fn_X that the
# source defines as a C++ function compiles to fn_X__F<args> (NonMatching units need not link, so this is legal).
# Look the function up in base.o by exact name, else by FUNC + '__' (unique); objdump.py scores that block.
def own_name(names):
    if a.func in names: return a.func
    c = [n for n in names if '__' not in a.func.lstrip('_') and n.startswith(a.func + '__')]
    return c[0] if len(c) == 1 else None
bfunc = own_name(fb)
if not bfunc: sys.exit(f'{a.func} not found in base.o (functions: {", ".join(sorted(fb))[:400]})')
if bfunc != a.func:
    print(f'note: {a.func} is {bfunc} in our object (scored under the retail name)')
with open(os.path.join(out, 'env.txt'), 'a') as f:
    f.write(f'BASEFUNC={bfunc}\n')
same = bfunc in fr and fb[bfunc] == fr[bfunc]
print('base.o vs ninja build of', a.func, ':', 'SAME' if same else 'DIFFERENT (do not trust this run dir)')

# ---- names.map: align reloc sequences of FUNC in base.o and target.o
def relocs(path):
    o = subprocess.run([objdump, '-dr', path], capture_output=True, text=True).stdout.split('\n')
    on = False; rs = []
    for l in o:
        mm = re.match(r'^[0-9a-f]+ <(.*)>:$', l)
        if mm: on = mm[1] == (a.func if path.endswith('target.o') else bfunc); continue
        if on and 'R_PPC_' in l:
            t, s = l.split()[-2:]
            rs.append((t, s.split('+')[0]))
    return rs
rb, rt = relocs(bo), relocs(os.path.join(out, 'target.o'))
mp = {}
if len(rb) == len(rt) and all(x[0] == y[0] for x, y in zip(rb, rt)):
    for (_, x), (_, y) in zip(rb, rt):
        if mp.setdefault(x, y) != y: print(f'WARNING: {x} maps to {mp[x]} and {y}')
else:
    # different reloc layout: pair per relocation type in order
    from collections import defaultdict
    bt, tt = defaultdict(list), defaultdict(list)
    for t, s in rb: bt[t].append(s)
    for t, s in rt: tt[t].append(s)
    for t in bt:
        for x, y in zip(bt[t], tt.get(t, [])): mp.setdefault(x, y)
    print(f'WARNING: reloc layouts differ ({len(rb)} vs {len(rt)}); names.map paired per type, check it')
with open(os.path.join(out, 'names.map'), 'w') as f:
    for x, y in mp.items():
        if x != y: f.write(f'{x} {y}\n')

def lines(path):
    return subprocess.run([sys.executable, os.path.join(HERE, 'objdump.py'), out, path], capture_output=True, text=True).stdout
import difflib
norm = lambda x: re.sub(r'\b[0-9a-f]+ (<[^>]*>)', r'\1', x)
lb = [norm(l.split('\t', 2)[-1]) for l in lines(bo).split('\n')[2:] if '\t' in l and 'R_PPC' not in l]
lt = [norm(l.split('\t', 2)[-1]) for l in lines(os.path.join(out, 'target.o')).split('\n')[2:] if '\t' in l and 'R_PPC' not in l]
nd = sum(max(i2 - i1, j2 - j1) for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, lb, lt, autojunk=False).get_opcodes() if op != 'equal')
sm = re.search(r'^%s = \.text:0x([0-9A-F]+); // type:function size:0x([0-9A-F]+)' % re.escape(a.func), open(os.path.join(GM, 'config/GITE01/symbols.txt')).read(), re.M)
md = subprocess.run([sys.executable, os.path.join(GM, 'tools/matching/mdiff.py'), srcrel, a.func, sm[1], sm[2]], cwd=GM, capture_output=True, text=True).stdout.count('!!')
print(f'{a.func}: {len(lb)} vs {len(lt)} instructions, {nd} differing lines here, mdiff says {md}')
dbg = subprocess.run([sys.executable, os.path.join(PERM, 'permuter.py'), '--debug', out], cwd=out, capture_output=True, text=True).stdout
sc = re.search(r'base score = (\d+)', dbg)
print('permuter --debug:', f'base score {sc[1]}' if sc else 'FAILED\n' + dbg[-1500:])
print(f'run: cd {out} && timeout 900 {sys.executable} {PERM}/permuter.py -j2 --best-only --stop-on-zero .')
