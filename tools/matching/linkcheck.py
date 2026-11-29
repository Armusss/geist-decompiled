#!/usr/bin/env python3
"""linkcheck.py [UNIT...]: report symbols of compiled game objects whose names symbols.txt does not define.

For each game unit (default: every NonMatching game unit in configure.py; name units like u_80157730 to limit it),
reads the undefined symbols of build/GITE01/src/game/UNIT.o (run `ninja` first) with powerpc-eabi-nm and prints each
one that no symbols.txt line defines, with the likely fix:
  C-NAME     a mangled reference whose base name exists unmangled in symbols.txt -> declare it extern "C"
  CXX        an unmangled reference whose name exists mangled (name__...) -> C++ declaration with that signature
  SIGNATURE  a mangled reference whose base name exists mangled with other parameters -> fix the prototype
  RENAMED    an fn_/lbl_ placeholder whose address symbols.txt now names -> use the real name
  ?          nothing matches (a call the retail object does not make, or a name symbols.txt lacks)
Each line also says whether the retail object (build/GITE01/obj/game/UNIT.o) references the suggested name.
Functions the unit DEFINES are checked the same way (marked "def"): objdiff pairs a compiled function with the retail
one by name, so a definition named fn_X__Fv (a C++ forward declaration) when the retail one is fn_X never matches.
Undefined (called) names only matter for linking; relocation names do not change the match.
Options: --all (every game unit, Matching ones too), --quiet (only units with findings)."""
import os, re, subprocess, sys

GM = os.environ.get('GM') or os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NM = os.path.join(GM, 'build/binutils/powerpc-eabi-nm')

def symbols():
    names, by_addr = set(), {}
    for line in open(os.path.join(GM, 'config/GITE01/symbols.txt')):
        m = re.match(r'(\S+) = (\.\w+):0x([0-9A-Fa-f]+);', line)
        if m:
            names.add(m.group(1)); by_addr.setdefault(int(m.group(3), 16), []).append(m.group(1))
    return names, by_addr

def base(name):
    """Base name of a CodeWarrior-mangled name (foo__FiPv -> foo, __ct__5ActorFv -> __ct), or None if unmangled."""
    m = re.match(r'(_*[^_].*?)__(?=[0-9FQC])', name)
    return m.group(1) if m else None

def undefined(obj):
    out = subprocess.run([NM, '-u', obj], capture_output=True, text=True).stdout
    return [l.split()[-1] for l in out.splitlines() if l.strip()]

def defined_text(obj):
    out = subprocess.run([NM, '--defined-only', obj], capture_output=True, text=True).stdout
    return [l.split()[2] for l in out.splitlines() if len(l.split()) == 3 and l.split()[1] in 'Tt']

def units(all_units):
    cfg = open(os.path.join(GM, 'configure.py')).read()
    return [(m.group(2), m.group(1)) for m in re.finditer(r'Object\((\w+),\s*"game/([^"]+)\.c(?:pp)?"', cfg)
            if all_units or m.group(1) != 'Matching']

def check(unit, names, by_addr, by_base):
    obj = os.path.join(GM, 'build/GITE01/src/game', unit + '.o')
    if not os.path.exists(obj): return None
    tobj = os.path.join(GM, 'build/GITE01/obj/game', unit + '.o')
    retail = set(undefined(tobj)) if os.path.exists(tobj) else set()
    rdef = set(defined_text(tobj)) if os.path.exists(tobj) else set()
    res = []
    refs = [(u, False) for u in undefined(obj)] + [(d, True) for d in defined_text(obj)
                                                    if not d.startswith(('@', '__sinit_')) and '$' not in d]
    for u, isdef in refs:
        if u in names: continue
        kind, sugg = '?', []
        m = re.match(r'(?:fn|lbl)_([0-9A-Fa-f]{8})$', u)
        b = base(u)
        if m and int(m.group(1), 16) in by_addr:
            kind, sugg = 'RENAMED', by_addr[int(m.group(1), 16)]
        elif b is not None and b in names:
            kind, sugg = 'C-NAME', [b]
        elif b is not None and b in by_base:
            kind, sugg = 'SIGNATURE', by_base[b]
        elif b is None and u in by_base:
            kind, sugg = 'CXX', by_base[u]
        if isdef:
            tag = lambda s: s + (' [retail defines]' if s in rdef else '')
            kind = 'def ' + kind
        else:
            tag = lambda s: s + (' [retail uses]' if s in retail else '')
        res.append((u, kind, [tag(s) for s in sugg]))
    return res

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    quiet = '--quiet' in sys.argv
    names, by_addr = symbols()
    by_base = {}
    for n in names:
        b = base(n)
        if b: by_base.setdefault(b, []).append(n)
    todo = [(u, s) for u, s in units('--all' in sys.argv or bool(args)) if not args or u in args]
    total = 0
    for unit, st in todo:
        res = check(unit, names, by_addr, by_base)
        if res is None:
            if not quiet: print(f'{unit}: no compiled object (run ninja)')
            continue
        if not res and quiet: continue
        print(f'{unit} ({st}): {len(res)} unresolved')
        for u, kind, sugg in res:
            print(f'  {kind:13} {u}' + (' -> ' + ', '.join(sugg[:4]) + (' ...' if len(sugg) > 4 else '') if sugg else ''))
        total += len(res)
    print(f'{total} unresolved references in {len(todo)} units')

if __name__ == '__main__':
    main()
