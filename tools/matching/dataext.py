#!/usr/bin/env python3
"""dataext.py: turn a unit's retail data into paste-ready C/C++ declarations (see docs/dataext.md).

  dataext.py UNIT                      data ranges of UNIT from config/GITE01/splits.txt
  dataext.py UNIT --suggest            for a unit without data splits: find the data its .text references
                                       (plus data those objects point to), propose splits.txt lines, emit them
  dataext.py --range .data:0x803B3B60-0x803B4268 [--range ...]
  options: --struct FILE --as SYM=Type    lay SYM out as Type (array if SYM is larger), Type from FILE (C structs)
           --stride SYM=N                 infer an N-byte record struct for SYM (fields typed across all rows)
           --sym NAME                     only this symbol

Bytes come from orig/GITE01/sys/main.dol (read only). Symbol names/sizes/types come from config/GITE01/symbols.txt.
Relocations come from a fresh `dtk dol split` of the current config into build/dataext/ (rerun only when
splits.txt/symbols.txt/config.yml change); the build/GITE01/asm tree can hold stale files from old splits."""
import argparse, os, re, struct, subprocess, sys

GM = os.environ.get('GM') or os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CFG = os.path.join(GM, 'config/GITE01')
DOL = os.path.join(GM, 'orig/GITE01/sys/main.dol')
CACHE = os.path.join(GM, 'build/dataext')
DATA_SECS = ['.rodata', '.data', '.bss', '.sdata', '.sbss', '.sdata2', '.sbss2']
BSS = {'.bss', '.sbss', '.sbss2'}

# ---------------------------------------------------------------- inputs
def load_splits():
    units, cur = {}, None
    for l in open(os.path.join(CFG, 'splits.txt')):
        if l and not l[0].isspace() and l.rstrip().endswith(':') and l.strip() != 'Sections:':
            cur = l.strip()[:-1]; units[cur] = {}
        elif cur:
            m = re.match(r'\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)', l)
            if m: units[cur][m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return units

class Sym:
    def __init__(s, name, sec, addr, attrs):
        s.name, s.sec, s.addr = name, sec, addr
        s.type = attrs.get('type', 'object'); s.size = int(attrs.get('size', '0'), 16)
        s.data = attrs.get('data'); s.scope = attrs.get('scope', 'global'); s.align = attrs.get('align')
    @property
    def end(s): return s.addr + s.size

def load_symbols():
    syms = []
    for l in open(os.path.join(CFG, 'symbols.txt')):
        m = re.match(r'(\S+) = (\.?\w+):0x([0-9A-Fa-f]+); //(.*)', l)
        if not m: continue
        attrs = dict(a.split(':', 1) for a in m.group(4).split() if ':' in a)
        syms.append(Sym(m.group(1), m.group(2), int(m.group(3), 16), attrs))
    return syms

class Dol:
    def __init__(s):
        d = open(DOL, 'rb').read(); s.d = d
        offs = struct.unpack_from('>18I', d, 0); addrs = struct.unpack_from('>18I', d, 0x48)
        sizes = struct.unpack_from('>18I', d, 0x90)
        s.secs = [(a, o, z) for o, a, z in zip(offs, addrs, sizes) if z]
    def read(s, addr, n):
        for a, o, z in s.secs:
            if a <= addr and addr + n <= a + z: return s.d[o + addr - a:o + addr - a + n]
        return None  # bss

def fresh_split():
    """dtk dol split of the current config into build/dataext (cached on input mtimes)."""
    stamp = os.path.join(CACHE, 'stamp')
    ins = [os.path.join(CFG, f) for f in ('splits.txt', 'symbols.txt', 'config.yml')]
    if not (os.path.exists(stamp) and all(os.path.getmtime(f) <= os.path.getmtime(stamp) for f in ins)):
        r = subprocess.run([os.path.join(GM, 'build/tools/dtk'), 'dol', 'split', 'config/GITE01/config.yml', CACHE],
                           cwd=GM, capture_output=True, text=True)
        if r.returncode: sys.exit('dtk dol split failed:\n' + r.stderr[-2000:])
        open(stamp, 'w').close()
    return os.path.join(CACHE, 'asm')

def unescape(lit):
    out = bytearray(); i = 0
    while i < len(lit):
        c = lit[i]
        if c != '\\': out += c.encode('latin-1', 'replace'); i += 1; continue
        n = lit[i + 1]
        if n == 'x':
            m = re.match(r'[0-9A-Fa-f]{1,2}', lit[i + 2:]); out.append(int(m.group(0), 16)); i += 2 + len(m.group(0))
        elif n in '01234567':
            m = re.match(r'[0-7]{1,3}', lit[i + 1:]); out.append(int(m.group(0), 8) & 0xff); i += 1 + len(m.group(0))
        else:
            out.append({'n': 10, 't': 9, 'r': 13, '0': 0, 'a': 7, 'b': 8, 'f': 12, 'v': 11}.get(n, ord(n))); i += 2
    return bytes(out)

SIGNED = {}

def parse_asm(asmdir):
    """relocs: addr -> (target name or None, target addr or None, addend); refs: unit -> set of symbol names."""
    relocs, refs = {}, {}
    global SIGNED
    t0 = os.path.getmtime(os.path.join(CACHE, 'stamp')) - 120  # dtk leaves .s files of units that no longer exist
    for root, _, files in os.walk(asmdir):
        for f in files:
            if not f.endswith('.s'): continue
            path = os.path.join(root, f)
            if os.path.getmtime(path) < t0: continue
            unit = os.path.relpath(path, asmdir)[:-2]
            cur = None; mine = refs.setdefault(unit, set()); recent = []
            for l in open(path, errors='replace'):
                if l.startswith('/*'):   # text line
                    for m in re.finditer(r'(?:"([^"]+)"|([A-Za-z_.@$][\w.@$<>]*))@(ha|l|h|sda21)', l): mine.add(m.group(1) or m.group(2))
                    # signedness of small globals: lbz + extsb -> signed char, lha -> s16, lhz -> u16
                    m = re.search(r'\t(lbz|lha|lhz) (r\d+), ([\w.@$]+)@(sda21|l)', l)
                    if m: SIGNED.setdefault(m.group(3), set()).add({'lha': 's', 'lhz': 'u'}.get(m.group(1), 'u'))
                    m = re.search(r'\textsb\.? r\d+, (r\d+)', l)
                    if m:
                        for (reg, nm) in recent:
                            if reg == m.group(1): SIGNED.setdefault(nm, set()).add('s')
                    m = re.search(r'\tlbz (r\d+), ([\w.@$]+)@(sda21|l)', l)
                    recent = (recent + [(m.group(1), m.group(2))])[-6:] if m else (recent + [(None, None)])[-6:]
                    continue
                m = re.match(r'# \.\w+:0x[0-9A-Fa-f]+ \| 0x([0-9A-Fa-f]+) \| size', l)
                if m: cur = int(m.group(1), 16); continue
                if cur is None: continue
                t = l.strip()
                if not t or t.startswith('#') or t.startswith('.obj') or t.startswith('.endobj') or t.startswith('.hidden'):
                    continue
                d, _, arg = t.partition(' ')
                if d == '.4byte':
                    for a in [x.strip() for x in arg.split(',')]:
                        if not re.match(r'^-?(0x[0-9A-Fa-f]+|\d+)$', a):
                            m = re.match(r'(.+?)([+-]0x[0-9A-Fa-f]+)?$', a)
                            relocs[cur] = (m.group(1).strip('"'), None, int(m.group(2), 16) if m.group(2) else 0)
                            mine.add(m.group(1).strip('"'))
                        cur += 4
                elif d == '.rel':
                    m = re.match(r'"?([^",]+)"?,\s*(\S+)', arg)
                    lab = m.group(2); ta = int(lab[3:], 16) if lab.startswith('.L_') else None
                    relocs[cur] = (lab if ta is None else None, ta, 0); cur += 4
                elif d == '.2byte': cur += 2 * len(arg.split(','))
                elif d == '.byte': cur += len(arg.split(','))
                elif d == '.float': cur += 4 * len(arg.split(','))
                elif d == '.double': cur += 8 * len(arg.split(','))
                elif d == '.skip': cur += int(arg, 0)
                elif d == '.string': cur += len(unescape(arg.strip()[1:-1])) + 1
                elif d == '.string16': cur += 2 * (len(unescape(arg.strip()[1:-1])) + 1)
                elif d in ('.balign', '.section', '.data', '.rodata', '.text', '.include', '.file', '.fn', '.endfn'):
                    cur = None if d in ('.section', '.data', '.rodata', '.text') else cur
    return relocs, refs

# ---------------------------------------------------------------- formatting
def flit(bits):
    v = struct.unpack('>f', struct.pack('>I', bits))[0]
    if v != v or v in (float('inf'), float('-inf')): return None
    if bits == 0x80000000: return '-0.0f'
    for p in range(1, 10):
        s = '%.*g' % (p, v)
        try:
            if struct.unpack('>I', struct.pack('>f', float(s)))[0] == bits: break
        except OverflowError:   # rounding past FLT_MAX: try more digits
            continue
    else:
        return None             # no float literal gives these bits: callers fall back to a hex word
    s = repr(float(s))
    try:
        if struct.unpack('>I', struct.pack('>f', float(s)))[0] != bits: return None
    except OverflowError:
        return None
    return s + 'f'

def dlit(b8):
    v = struct.unpack('>d', b8)[0]
    if v != v or v in (float('inf'), float('-inf')): return None
    for p in range(1, 18):
        s = '%.*g' % (p, v)
        if float(s) == v: break
    return repr(float(s))

def looks_float(bits):
    if bits in (0, 0x80000000): return False
    e = (bits >> 23) & 0xff
    if not (0x70 <= e <= 0x90): return False
    s = flit(bits)
    return s is not None and len(s.lstrip('-').replace('.', '').rstrip('f').lstrip('0').split('e')[0]) <= 6

def ilit(v, size=4):
    return str(v) if v < 0x100 else '0x%0*X' % (size * 2, v)

def cstr(b):
    out = ''
    for c in b:
        ch = chr(c)
        if ch == '"': out += '\\"'
        elif ch == '\\': out += '\\\\'
        elif ch == '\n': out += '\\n'
        elif ch == '\t': out += '\\t'
        elif 0x20 <= c < 0x7f: out += ch
        else: out += '\\x%02X' % c
    return '"' + re.sub(r'(\\x[0-9A-F]{2})(?=[0-9A-Fa-f])', r'\1""', out) + '"'

def as_strings(b):
    """bytes -> [strings] if b is one or more NUL-terminated printable strings followed by zero padding."""
    out = []; i = 0
    while i < len(b) and b[i] != 0:
        if 0 not in b[i:]: return None
        n = b.index(0, i); body = b[i:n]
        if not all(0x20 <= c < 0x7f or c in (9, 10, 13) or c >= 0x80 for c in body): return None
        out.append(body); i = n + 1
    if not out or any(b[i:]): return None
    if len(b) - i >= 8: return None      # long zero tail: probably not just padding
    return out

def as_string(b):
    """bytes -> string if b is NUL-terminated printable text (trailing zero padding allowed)."""
    if not b or b[0] == 0 or 0 not in b: return None
    n = b.index(0); body = b[:n]
    if any(x != 0 for x in b[n:]): return None
    if not all(0x20 <= c < 0x7f or c in (9, 10, 13) or c >= 0x80 for c in body): return None
    return body

# ---------------------------------------------------------------- struct layouts
BASE = {'char': (1, 'i'), 's8': (1, 'i'), 'u8': (1, 'u'), 'bool': (1, 'u'), 'signed char': (1, 'i'),
        'unsigned char': (1, 'u'), 'short': (2, 'i'), 's16': (2, 'i'), 'u16': (2, 'u'), 'unsigned short': (2, 'u'),
        'int': (4, 'i'), 's32': (4, 'i'), 'u32': (4, 'u'), 'long': (4, 'i'), 'unsigned long': (4, 'u'),
        'unsigned': (4, 'u'), 'unsigned int': (4, 'u'), 'float': (4, 'f'), 'f32': (4, 'f'), 'double': (8, 'd'),
        'f64': (8, 'd')}

def parse_structs(path):
    """struct Name { fields; };  ->  {Name: (size, align, [(off, kind, size, count, name, sub)])}"""
    txt = re.sub(r'//[^\n]*|/\*.*?\*/', '', open(path).read(), flags=re.S)
    types = {}
    for m in re.finditer(r'struct\s+(\w+)\s*\{(.*?)\}\s*;', txt, re.S):
        off = 0; al = 1; fields = []
        for f in [x.strip() for x in m.group(2).split(';') if x.strip()]:
            f = re.sub(r'\s+', ' ', f)
            dims = [int(x, 0) for x in re.findall(r'\[\s*(\w+)\s*\]', f)]
            cnt = 1
            for x in dims: cnt *= x
            base = re.sub(r'\[.*', '', f)
            fp = re.match(r'.*\(\s*\*\s*(\w+)\s*\)', f)
            if fp or '*' in base:
                name = fp.group(1) if fp else re.findall(r'\w+', base)[-1]; kind, sz = 'p', 4
                sub = re.sub(r'\b' + name + r'\b', '', re.sub(r'\[.*?\]', '', f), count=1).strip()  # cast type
            else:
                words = base.split(); name = words[-1]; t = ' '.join(w for w in words[:-1] if w not in ('const', 'volatile'))
                if t.startswith('struct '): t = t[7:]
                if t in types: kind = 's'; sz = types[t][0]; sub = t
                elif t in BASE: sz, kind = BASE[t]; sub = None
                else: sys.exit(f'{path}: unknown field type {t!r} in struct {m.group(1)}')
            if kind == 'p' and not fp: sub = re.sub(r'\s*\*\s*$', '*', sub)
            a = types[sub][1] if kind == 's' else sz
            off = (off + a - 1) // a * a; al = max(al, a)
            fields.append((off, kind, sz, cnt, name, sub, len(dims) > 0)); off += sz * cnt
        types[m.group(1)] = ((off + al - 1) // al * al, al, fields)
    return types

# ---------------------------------------------------------------- emitter
class Ctx:
    def __init__(s):
        s.syms = load_symbols(); s.dol = Dol(); s.splits = load_splits()
        asm = fresh_split(); pk = os.path.join(CACHE, 'parsed2.pickle')
        import pickle
        if os.path.exists(pk) and os.path.getmtime(pk) >= os.path.getmtime(os.path.join(CACHE, 'stamp')):
            s.relocs, s.refs, sg = pickle.load(open(pk, 'rb')); SIGNED.update(sg)
        else:
            s.relocs, s.refs = parse_asm(asm)
            pickle.dump((s.relocs, s.refs, SIGNED), open(pk, 'wb'))
        s.by_name = {x.name: x for x in s.syms}
        s.data = sorted((x for x in s.syms if x.sec in DATA_SECS), key=lambda x: x.addr)
        s.funcs = {}; s.objs = {}; s.notes = []; s.dm = {}
        s.secof = {}
        for u, secs in s.splits.items():
            for sec, (a, b) in secs.items(): s.secof.setdefault(sec, []).append((a, b, u))

    def sym_at(s, addr):
        import bisect
        if not hasattr(s, 'daddr'): s.daddr = [x.addr for x in s.data]
        i = bisect.bisect_right(s.daddr, addr) - 1
        while i >= 0 and s.data[i].addr == addr and i > 0 and s.data[i - 1].addr == addr: i -= 1
        if i >= 0 and s.data[i].addr <= addr < max(s.data[i].end, s.data[i].addr + 1): return s.data[i]
        return None

    def string_at(s, addr):
        b = s.dol.read(addr, 1)
        if b is None: return None
        n = 0
        while s.dol.read(addr + n, 1) not in (b'\0', None) and n < 4096: n += 1
        return as_string(s.dol.read(addr, n + 1))

    def target(s, rel, want_fn=False):
        """C expression for a relocated word."""
        name, ta, add = rel
        if name and name.startswith('.L_'): ta, name = int(name[3:], 16), None
        sym = s.by_name.get(name) if name else None
        if sym is None and ta is not None: sym = s.sym_at(ta); add = ta - sym.addr if sym else 0
        if sym is None and ta is not None:
            st = s.string_at(ta)
            return cstr(st) if st is not None else '/* ?? 0x%08X */ 0' % ta
        if sym is None: return '/* ?? %s */ 0' % name
        if sym.type == 'function' or sym.sec in ('.text', '.init'):
            if add: s.notes.append(f'{sym.name}+0x{add:X}: pointer into code (switch jump table? belongs to the function)')
            s.funcs[sym.name] = sym
            return s.srcname(sym.name) + ('' if not add else ' /* +0x%X: jump table */' % add)
        if sym.sec == '.rodata' and (sym.data == 'string' or sym.name.startswith('lbl_')):
            st = s.string_at(sym.addr + add)
            if st is not None and (add == 0 or sym.name.startswith('lbl_')): return cstr(st)
        s.objs[sym.name] = sym
        if add: return '(char*)&%s + 0x%X /* TODO: real element/field */' % (sym.name, add)
        return '&' + sym.name

    def srcname(s, n):
        """source-level name of a (possibly mangled) function"""
        if '__' not in n[1:] or re.match(r'^(fn|func)_[0-9A-F]{8}$', n): return n
        if n not in s.dm:
            s.dm[n] = subprocess.run([os.path.join(GM, 'build/tools/dtk'), 'demangle', n], capture_output=True, text=True).stdout.strip()
        return (s.dm[n] or n).split('(')[0]

    def word(s, addr, kind='?', size=4):
        if addr in s.relocs: return s.target(s.relocs[addr]), 'p'
        b = s.dol.read(addr, size)
        if b is None: return '0', 'u'
        if size == 8 and kind == 'd': return dlit(b) or '/* nan */ 0', 'd'
        v = int.from_bytes(b, 'big')
        if size == 4 and (kind == 'f' or (kind == '?' and looks_float(v))):
            f = flit(v)
            if f: return f, 'f'
        if kind == 'i' and v >= 1 << (8 * size - 1): return str(v - (1 << (8 * size))), 'i'
        if kind == 'p' and v: return '(void*)0x%08X /* not relocated */' % v, 'p'
        return ilit(v, size), 'u'

    # ---- one symbol
    def emit(s, sym, args, layout):
        st = '' if sym.scope == 'global' else 'static '
        cst = 'const ' if sym.sec in ('.rodata', '.sdata2') else ''
        out = []
        if sym.sec in BSS:
            t = {'float': 'float', 'double': 'double', 'byte': 'u8', '2byte': 'u16', '4byte': 'int'}.get(sym.data)
            if sym.name in layout: t = layout[sym.name]; n = sym.size // s.types[t][0]
            elif t: n = sym.size // {'float': 4, 'double': 8, 'u8': 1, 'u16': 2, 'int': 4}[t]
            elif sym.size % 4 == 0 and sym.addr % 4 == 0: t, n = 'int', sym.size // 4
            else: t, n = 'u8', sym.size
            if t in ('u8', 'u16') and 's' in SIGNED.get(sym.name, ()):
                t = 'signed char' if t == 'u8' else 's16'   # the code sign-extends it (extsb / lha)
            out.append(f'{st}{t} {sym.name}{"" if n == 1 else "[%d]" % n};')
            return out
        b = s.dol.read(sym.addr, sym.size)
        if b is None: return [f'// {sym.name}: no bytes']
        pool = sym.name.startswith('lbl_') and sym.sec in ('.sdata2', '.rodata')
        if sym.name.startswith('jumptable_'):
            return [f'// {sym.name}: switch jump table (compiler-emitted from a switch in code; write nothing)']
        if sym.name.startswith('__vt__'):
            ents = [s.word(a)[0] for a in range(sym.addr, sym.end, 4)]
            return [f'// {sym.name}: vtable (compiler-emitted from the class; declare its virtuals in this order, write no table):'] + \
                   ['//   +0x%02X %s' % (4 * i, e) for i, e in enumerate(ents)]
        # strings: one string, or a string pool (several NUL-terminated strings: a matched file's @stringBase0)
        strs = as_strings(b) if sym.addr not in s.relocs else None
        fl = sym.data in ('float', 'double') or (len(b) in (4, 8) and looks_float(int.from_bytes(b[:4], 'big')))
        if strs and not fl and sym.data in ('string', None):
            if len(strs) > 1 or (pool and sym.sec == '.rodata'):
                return [f'// {sym.name}: string pool (@stringBase0): literals in code, in first-use order:'] + \
                       ['//   ' + cstr(x) for x in strs]
            sb = strs[0]
            pad = '' if len(sb) + 1 == sym.size else f'  // array padded to 0x{sym.size:X}'
            dim = '' if len(sb) + 1 == sym.size else str(sym.size)
            return [f'{st}{cst}char {sym.name}[{dim}] = {cstr(sb)};{pad}']
        # pool constants: one value plus zero padding (dtk gives the padding to the symbol)
        if pool and sym.data in ('float', 'double') and sym.addr not in s.relocs:
            esz = 4 if sym.data == 'float' else 8
            if not any(b[esz:]):
                if esz == 8 and b[:4] == b'\x43\x30\x00\x00':
                    kind = 'int' if b[4] == 0x80 else 'unsigned int'
                    return [f'// {sym.name} = 0x{b[:8].hex().upper()}: {kind}->float conversion constant (compiler emits it; write nothing)']
                v = (flit(int.from_bytes(b[:4], 'big')) or '0x%08X' % int.from_bytes(b[:4], 'big')) if esz == 4 else dlit(b[:8])
                return [f'// {sym.name}: pool literal {v}' + (' (double)' if esz == 8 else '') +
                        ('' if len(b) == esz else f' + 0x{len(b) - esz:X} padding') + ': write it in code (pool order = first use)']
        if sym.name in layout:
            t = layout[sym.name]; tsz = s.types[t][0]; n = sym.size // tsz
            rows = [s.struct_init(t, sym.addr + k * tsz) for k in range(n)]
            if sym.size % tsz: s.notes.append(f'{sym.name}: size 0x{sym.size:X} not a multiple of {t} (0x{tsz:X})')
            if n == 1: return [f'{st}{cst}{t} {sym.name} = {rows[0]};']
            return [f'{st}{cst}{t} {sym.name}[{n}] = {{'] + ['    %s,' % r for r in rows] + ['};']
        if sym.name in args.stride:
            return s.infer_struct(sym, args.stride[sym.name], st, cst)
        # a float/double whose symbol size includes trailing padding
        if sym.data in ('float', 'double') and sym.addr not in s.relocs:
            esz = 4 if sym.data == 'float' else 8
            if len(b) > esz and not any(b[esz:]):
                v = (flit(int.from_bytes(b[:4], 'big')) or '0x%08X' % int.from_bytes(b[:4], 'big')) if esz == 4 else dlit(b[:esz])
                return [f'{st}{cst}{sym.data} {sym.name} = {v};  // + 0x{len(b) - esz:X} padding in the symbol (check symbols.txt size)']
        # scalars and plain arrays
        k = {'float': 'f', 'double': 'd', 'byte': 'u', '2byte': 'u', '4byte': 'u'}.get(sym.data, '?')
        esz = {'double': 8, 'byte': 1, '2byte': 2}.get(sym.data, 4)
        if sym.data is None and (sym.size % 4 or sym.addr % 4): esz = 2 if sym.size % 2 == 0 and sym.addr % 2 == 0 else 1
        if sym.data is None and sym.size == 8 and sym.addr % 8 == 0 and sym.sec in ('.sdata2', '.rodata'):
            hi = int.from_bytes(b[:4], 'big')
            if hi in (0x43300000,) or looks_float(hi) is False and dlit(b) and len(dlit(b)) < 10: k, esz = 'd', 8
        n = sym.size // esz
        vals = [s.word(sym.addr + i * esz, k, esz) for i in range(n)]
        kinds = set(v[1] for v in vals)
        if esz == 8: t = 'double'
        elif esz == 4 and kinds == {'f'} or (k == 'f'): t = 'float'
        elif 'p' in kinds and kinds <= {'p', 'u'} and all(v[0] == '0' for v in vals if v[1] == 'u'):
            t = 'void*'
            if any(v[0].startswith('"') for v in vals) and all(v[0].startswith('"') or v[0] == '0' for v in vals): t = 'const char*'
        elif 'p' in kinds or ('f' in kinds and len(kinds) > 1):
            return s.infer_struct(sym, s.guess_stride(sym), st, cst)
        else:
            t = {1: 'u8', 2: 'u16', 4: 'u32'}[esz]
            iv = [int(v[0], 0) for v in vals if v[1] == 'u']
            if esz == 4 and len(iv) == n and all(x < 0x100000 or x >= 0xFFF00000 for x in iv):
                t = 'int'; vals = [(str(x - (1 << 32) if x >= 0x80000000 else x), 'i') for x in iv]
        if t == 'double' and b[:4] == b'\x43\x30\x00\x00' and pool:
            return [f'// {sym.name} = {b.hex().upper()}: int->float conversion constant, emitted by the compiler (write nothing)']
        if pool and n == 1 and t in ('float', 'double'):
            return [f'// pool literal (write it in code at first use): {vals[0][0]}' + ('' if t == 'float' else ' (double)')]
        vs = [v[0] if t != 'void*' or v[0] == '0' or v[0].startswith('&') or v[0].startswith('(char')
              else '(void*)' + v[0] for v in vals]
        if t == 'float': vs = [v if v.endswith('f') or '/*' in v else v for v in vs]
        if n == 1 and t == 'u32' and vals[0][1] == 'u' and vals[0][0].startswith('0x') and int(vals[0][0], 16) >= 0xFFFF8000:
            return [f'{st}{cst}int {sym.name} = {int(vals[0][0], 16) - (1 << 32)};']
        if n == 1: return [f'{st}{cst}{t} {sym.name} = {vs[0]};']
        if all(v in ('0', '0.0f') for v in vs): return [f'{st}{cst}{t} {sym.name}[{n}];  // all zero' if not cst else f'{st}{cst}{t} {sym.name}[{n}] = {{0}};']
        lines = [f'{st}{cst}{t} {sym.name}[{n}] = {{']
        per = 8 if t in ('u8', 'u16') else 4
        for i in range(0, n, per): lines.append('    ' + ', '.join(vs[i:i + per]) + ',')
        return lines + ['};']

    def struct_init(s, t, addr):
        _, _, fields = s.types[t]; parts = []
        for off, kind, sz, cnt, name, sub, isarr in fields:
            vals = []
            for i in range(cnt):
                a = addr + off + i * sz
                if kind == 's': vals.append(s.struct_init(sub, a))
                else:
                    v, got = s.word(a, kind, sz)
                    if kind == 'p' and got == 'p' and not v.startswith('"'): v = f'({sub}){v}'
                    vals.append(v)
            parts.append('{' + ', '.join(vals) + '}' if isarr else vals[0])
        return '{' + ', '.join(parts) + '}'

    def guess_stride(s, sym):
        """Record size of a table: the stride whose columns never mix pointers and nonzero plain words,
        with the fewest pointer columns (then the smallest stride)."""
        best = None
        for stride in range(4, sym.size // 2 + 1, 4):
            if sym.size % stride: continue
            pc, conf = set(), 0
            for off in range(0, stride, 4):
                p = u = False
                for r in range(sym.size // stride):
                    a = sym.addr + r * stride + off
                    if a in s.relocs: p = True
                    elif any(s.dol.read(a, 4) or b''): u = True
                if p: pc.add(off)
                if p and u: conf += 1
            if conf == 0 and pc:
                key = (len(pc), stride)
                if best is None or key < best[0]: best = (key, stride)
        return best[1] if best else sym.size

    def infer_struct(s, sym, stride, st, cst):
        """Record struct for sym: one field per word, typed from every row (pointer > float > int)."""
        n = sym.size // stride; kinds = {}
        for off in range(0, stride, 4):
            ks = set()
            for r in range(n):
                a = sym.addr + r * stride + off
                if a in s.relocs: ks.add('p'); continue
                b = s.dol.read(a, 4); v = int.from_bytes(b, 'big') if b else 0
                if v: ks.add('f' if looks_float(v) else 'u')
            kinds[off] = 'p' if 'p' in ks else ('f' if ks == {'f'} else 'u')
        tn = sym.name[0].upper() + sym.name[1:] + ('Entry' if n > 1 else 'Data')
        decl = {'p': 'void*', 'f': 'float', 'u': 'u32'}
        groups = []   # (off, kind, count): runs of >= 3 plain words of one kind become an array field
        for off, k in kinds.items():
            if groups and k != 'p' and groups[-1][1] == k: groups[-1][2] += 1
            else: groups.append([off, k, 1])
        out = []
        for off, k, c in groups:
            if c >= 3 or k == 'p': out.append((off, k, c))
            else: out += [(off + 4 * i, k, 1) for i in range(c)]
        lines = [f'struct {tn} {{  // inferred: rename fields/types from the code that reads them']
        lines += [f'    {decl[k]} f{off:02X}' + (f'[{c}]' if c > 1 else '') + ';' for off, k, c in out] + ['};']
        rows = []
        for r in range(n):
            vals = []
            for off, k, c in out:
                vs = []
                for i in range(c):
                    v, got = s.word(sym.addr + r * stride + off + 4 * i, k)
                    if k == 'p' and got == 'p' and not (v.startswith('&') or v.startswith('(')): v = '(void*)' + v
                    vs.append(v)
                vals.append('{' + ', '.join(vs) + '}' if c > 1 else vs[0])
            rows.append('{' + ', '.join(vals) + '}')
        if stride != sym.size and sym.size % stride: s.notes.append(f'{sym.name}: size 0x{sym.size:X} not a multiple of stride 0x{stride:X}')
        if n == 1: return lines + [f'{st}{cst}{tn} {sym.name} = {rows[0]};']
        return lines + [f'{st}{cst}{tn} {sym.name}[{n}] = {{'] + ['    %s,' % r for r in rows] + ['};']

    # ---- unit ranges / suggestion
    def owner(s, sec, addr):
        for a, b, u in s.secof.get(sec, []):
            if a <= addr < b: return u
        return None

    def suggest(s, unit):
        asmu = 'game/' + unit if not unit.startswith('game/') else unit
        mine = s.refs.get(asmu)
        if mine is None: sys.exit(f'no asm for {asmu} in {CACHE}/asm')
        want = {}
        todo = [s.by_name[n] for n in mine if n in s.by_name and s.by_name[n].sec in DATA_SECS]
        todo += [s.sym_at(int(n[3:], 16)) for n in mine if n.startswith('.L_')]
        seen = set()
        while todo:
            x = todo.pop()
            if x is None or x.name in seen: continue
            seen.add(x.name); want.setdefault(x.sec, []).append(x)
            for a in range(x.addr, x.end, 4):   # data this object points to, if no other unit's code uses it
                if a in s.relocs:
                    n, ta, _ = s.relocs[a]
                    y = s.by_name.get(n) if n else s.sym_at(ta)
                    if y and y.sec in DATA_SECS and not s.used_elsewhere(y, asmu): todo.append(y)
        lib = [x for x in list(seen) if any(not u.startswith(('game/', 'auto_')) for u in s.users(s.by_name[x]) if x in s.by_name)]
        for n in lib:
            x = s.by_name[n]; want[x.sec].remove(x); seen.discard(n)
            print(f'// skipped {n} ({x.sec} 0x{x.addr:08X}): a library object (also used by {sorted(s.users(x))[0]})')
        want = {k: v for k, v in want.items() if v}
        ranges = {}
        for sec in DATA_SECS:
            if sec not in want: continue
            xs = sorted(want[sec], key=lambda x: x.addr)
            lo, hi = xs[0].addr, max(x.end for x in xs)
            claimed = [(x.name, s.owner(sec, x.addr)) for x in xs if s.owner(sec, x.addr)]
            shared = [(x.name, sorted(u for u in s.users(x) if u != asmu)) for x in xs if s.users(x) - {asmu}]
            inner = [x for x in s.data if x.sec == sec and lo <= x.addr < hi and x.name not in seen]
            ranges[sec] = (lo, hi)
            print(f'// {sec} 0x{lo:08X}-0x{hi:08X}: {len(xs)} referenced objects')
            for n, u in claimed: print(f'//   WARNING {n} already in {u}')
            for n, us in shared: print(f'//   SHARED {n} also used by {" ".join(us[:4])} (a shared object belongs to one file)')
            for x in inner: print(f'//   unreferenced object inside the range: {x.name} (0x{x.addr:08X}, size 0x{x.size:X}) users={sorted(s.users(x))[:3]}')
            # unclaimed, unreferenced neighbours: candidates for range extension
            nb = [x for x in s.data if x.sec == sec and not s.owner(sec, x.addr) and not s.users(x) and (hi <= x.addr < hi + 0x40 or lo - 0x40 <= x.addr < lo)]
            for x in nb: print(f'//   unreferenced neighbour (nobody uses it): {x.name} 0x{x.addr:08X} size 0x{x.size:X}; may belong to this file')
        return ranges

    def users(s, x):
        if not hasattr(s, 'uidx'):
            s.uidx = {}
            for u, names in s.refs.items():
                for n in names: s.uidx.setdefault(n, set()).add(u)
        return set(s.uidx.get(x.name, ()))

    def used_elsewhere(s, y, unit):
        return bool(s.users(y) - {unit})

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?')
    ap.add_argument('--range', action='append', default=[])
    ap.add_argument('--suggest', action='store_true')
    ap.add_argument('--struct'); ap.add_argument('--as', dest='as_', action='append', default=[])
    ap.add_argument('--stride', action='append', default=[])
    ap.add_argument('--sym', action='append', default=[])
    ap.add_argument('--src', help='source file whose existing declarations are not repeated (default src/UNIT)')
    args = ap.parse_args()
    args.stride = {k: int(v, 0) for k, v in (x.split('=') for x in args.stride)}
    s = Ctx(); s.types = parse_structs(args.struct) if args.struct else {}
    layout = dict(x.split('=') for x in args.as_)
    for k, t in layout.items():
        if t not in s.types: sys.exit(f'--as {k}={t}: no struct {t} in --struct file')
    ranges = {}
    unit = args.unit
    if unit and not unit.startswith('game/') and not unit.endswith(('.c', '.cpp')):
        cand = [u for u in s.splits if u in (f'game/{unit}.cpp', f'game/{unit}.c', unit)]
        if not cand: sys.exit(f'unit {unit} not in splits.txt')
        unit = cand[0]
    if args.suggest:
        ranges = s.suggest(unit.rsplit('.', 1)[0])
    elif unit:
        ranges = {k: v for k, v in s.splits[unit].items() if k in DATA_SECS}
    for r in args.range:
        m = re.match(r'(\.\w+):0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)$', r)
        if not m: sys.exit(f'bad --range {r}')
        ranges[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    if not ranges: sys.exit('no data ranges (unit has none in splits.txt: try --suggest)')
    body = []
    for sec in DATA_SECS:
        if sec not in ranges: continue
        lo, hi = ranges[sec]
        body.append(f'\n// ---- {sec} 0x{lo:08X}-0x{hi:08X}')
        prev = lo
        for x in s.data:
            if x.sec != sec or not (lo <= x.addr < hi): continue
            if args.sym and x.name not in args.sym: continue
            if x.addr > prev and not args.sym:
                gap = s.dol.read(prev, x.addr - prev)
                body.append(f'// 0x{prev:08X}: 0x{x.addr - prev:X} byte gap' + (' (zero: alignment padding)' if not gap or not any(gap) else f' NONZERO {gap.hex()}: missing symbol'))
            al = 8 if x.addr % 8 == 0 else 4 if x.addr % 4 == 0 else 2 if x.addr % 2 == 0 else 1
            hint = f'  // 0x{x.addr:08X} size 0x{x.size:X}' + (f' align {x.align}' if x.align else '')
            lines = s.emit(x, args, layout)
            if lines and not lines[0].startswith('//'): lines[0 if not lines[0].startswith('struct') else lines.index('};') + 1] += hint
            body += lines; prev = max(prev, x.end)
        if prev < hi and not args.sym:
            gap = s.dol.read(prev, hi - prev)
            body.append(f'// 0x{prev:08X}: 0x{hi - prev:X} byte tail' + (' (zero: alignment padding)' if not gap or not any(gap) else f' NONZERO {gap.hex()}'))
    # prototypes for pointer targets
    head = ['// ---- generated by tools/matching/dataext.py: check every TODO / note before pasting']
    src = ''
    if args.src or unit:
        sp = args.src or os.path.join(GM, 'src', unit)
        if os.path.exists(sp): src = open(sp, errors='replace').read()
    for n, f in sorted(s.funcs.items(), key=lambda kv: kv[1].addr):
        if src and re.search(r'\b' + re.escape(s.srcname(n).split('::')[-1]) + r'\s*\(', src): continue
        if re.match(r'^(fn|func)_[0-9A-F]{8}$', n) or '__' not in n[1:]:
            head.append(f'extern "C" void {n}();')
        else:
            s.srcname(n); dm = s.dm.get(n)
            head.append(f'void {dm};  // {n}: return type unknown' if dm and '::' not in dm.split('(')[0] else f'// {n} = {dm}: declare in its class')
    ranges_set = [(sec, lo, hi) for sec, (lo, hi) in ranges.items()]
    for n, o in sorted(s.objs.items(), key=lambda kv: kv[1].addr):
        if src and re.search(r'\b' + re.escape(n) + r'\b', src): continue
        if not any(sec == o.sec and lo <= o.addr < hi for sec, lo, hi in ranges_set):
            head.append(f'extern u8 {n}[];  // 0x{o.addr:08X} {o.sec} (external object: use its real type)')
    print('\n'.join(head + body))
    if s.notes: print('\n// NOTES\n' + '\n'.join('// ' + n for n in dict.fromkeys(s.notes)))
    print('\n// splits.txt')
    for sec in DATA_SECS:
        if sec in ranges: print(f'\t{sec:<11} start:0x{ranges[sec][0]:08X} end:0x{ranges[sec][1]:08X}')

if __name__ == '__main__':
    main()
