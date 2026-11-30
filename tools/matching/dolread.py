#!/usr/bin/env python3
"""dolread.py: read the retail main.dol (orig/, read only) with symbols.txt names.

  dolread.py ADDR [SIZE]        words at ADDR (hex, default size 0x40): label, word, pointed-to symbol or string,
                                float value; runs of zero words are collapsed
  dolread.py --sym NAME         the same for a symbols.txt data symbol (its whole size)
  dolread.py --str ADDR [N]     N (default 1) consecutive C strings at ADDR, with their addresses
  dolread.py --cmp [--max N]    differing ranges between build/GITE01/main.dol and retail, each with the symbol and
                                unit that contain it (use after AUDIT FAIL: main.dol ...); --ours DOL compares another file
Example: python3 tools/matching/dolread.py 0x803C5408 0x60"""
import argparse, bisect, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ulib

class Dol:
    def __init__(s, path):
        d = open(path, 'rb').read(); s.d = d
        offs, addrs, sizes = (struct.unpack_from('>18I', d, o) for o in (0, 0x48, 0x90))
        s.secs = [(a, o, z) for o, a, z in zip(offs, addrs, sizes) if z]
        s.bss = struct.unpack_from('>II', d, 0xD8)
    def read(s, addr, n):
        for a, o, z in s.secs:
            if a <= addr < a + z: return s.d[o + addr - a:o + min(addr + n, a + z) - a]
        return None

def names():
    by = {}
    for n, sec, a, at in ulib.symbols(): by.setdefault(a, n)
    keys = sorted(by)
    return by, keys

def owner(addr, by, keys):
    i = bisect.bisect_right(keys, addr) - 1
    return (by[keys[i]], addr - keys[i]) if i >= 0 else ('?', 0)

def cstr(dol, a, maxn=120):
    b = dol.read(a, maxn)
    if not b: return None
    t = b.split(b'\0')[0]
    return t.decode('latin-1') if len(t) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in t) else None

def dump(dol, a, n, by):
    b = dol.read(a, n)
    if b is None: print(f'{a:08X}: not in an initialised DOL section (bss?)'); return
    zrun = 0
    for i in range(0, len(b) - len(b) % 4, 4):
        w, = struct.unpack_from('>I', b, i)
        lab = by.get(a + i, '')
        if w == 0 and not lab:
            zrun += 1; continue
        if zrun: print(f'         ({zrun} zero word{"s" * (zrun > 1)})'); zrun = 0
        ann = by.get(w, '')
        if 0x80000000 <= w < 0x81800000:
            s = cstr(dol, w)
            if s: ann += f' "{s[:60]}"'
        f = struct.unpack('>f', b[i:i + 4])[0]
        fs = f'{f:.6g}' if w and 1e-6 < abs(f) < 1e9 else ''
        print(f'{a + i:08X} {lab[:28]:28s} {w:08X} {ann[:60]:60s} {fs}'.rstrip())
    if zrun: print(f'         ({zrun} zero word{"s" * (zrun > 1)})')

def cmp(mx, ours=None):
    a = Dol(os.path.join(ulib.GM, 'orig/GITE01/sys/main.dol'))
    p = ours or os.path.join(ulib.GM, 'build/GITE01/main.dol')
    if not os.path.exists(p): sys.exit('no build/GITE01/main.dol (run ninja)')
    b = Dol(p)
    by, keys = names()
    if a.bss != b.bss: print(f'bss retail {a.bss[0]:#x}+{a.bss[1]:#x} ours {b.bss[0]:#x}+{b.bss[1]:#x}')
    sa = {x[0]: x for x in a.secs}; sb = {x[0]: x for x in b.secs}
    for addr in sorted(set(sa) | set(sb)):
        if addr not in sa or addr not in sb or sa[addr][2] != sb[addr][2]:
            print(f'section {addr:#x}: retail size {sa.get(addr, (0, 0, 0))[2]:#x} ours {sb.get(addr, (0, 0, 0))[2]:#x}')
    n = 0
    for base, oa, za in a.secs:
        if base not in sb: continue
        da = a.d[oa:oa + za]; ob, zb = sb[base][1], sb[base][2]; db = b.d[ob:ob + zb]
        j, m = 0, min(len(da), len(db))
        while j < m and n < mx:
            if da[j] != db[j]:
                k = j
                while k < m and (da[k] != db[k] or (k + 4 < m and da[k + 1:k + 5] != db[k + 1:k + 5])): k += 1
                sym, off = owner(base + j, by, keys)
                u = ulib.unit_of_addr(base + j) or next((e for e, s in ulib.units().items()
                                                        if any(lo <= base + j < hi for lo, hi in s.values())), '?')
                print(f'{base + j:08X}-{base + k:08X} {sym}+{off:#x} [{u}]  retail {da[j:min(k, j + 12)].hex()} '
                      f'ours {db[j:min(k, j + 12)].hex()}')
                n += 1; j = k
            j += 1
    if n == 0: print('main.dol sections identical' + ('' if a.d == b.d else ' (header differs)'))

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('addr', nargs='?'); ap.add_argument('size', nargs='?')
    ap.add_argument('--sym'); ap.add_argument('--str', action='store_true')
    ap.add_argument('--cmp', action='store_true'); ap.add_argument('--max', type=int, default=20)
    ap.add_argument('--ours', help='DOL to compare instead of build/GITE01/main.dol')
    a = ap.parse_args()
    if a.cmp: return cmp(a.max, a.ours)
    dol = Dol(os.path.join(ulib.GM, 'orig/GITE01/sys/main.dol'))
    by, _ = names()
    if a.sym:
        s = next((x for x in ulib.symbols() if x[0] == a.sym), None)
        if not s: sys.exit('no symbol ' + a.sym)
        z = int(s[3].get('size', '4'), 16)
        print(f'{s[0]} {s[1]}:{s[2]:#x} size {z:#x}'); return dump(dol, s[2], z, by)
    if not a.addr: ap.error('ADDR, --sym or --cmp')
    addr = int(a.addr, 16)
    if a.str:
        for _ in range(int(a.size or '1', 0)):
            s = cstr(dol, addr, 4096)
            if s is None: print(f'{addr:08X}: not a string'); break
            print(f'{addr:08X} {by.get(addr, ""):24s} "' + s.encode('unicode_escape').decode() + '"')
            addr += len(s) + 1
            while dol.read(addr, 1) == b'\0': addr += 1
        return
    dump(dol, addr, int(a.size or '0x40', 16), by)

if __name__ == '__main__':
    main()
