# dataext.py: retail data to C declarations

`tools/matching/dataext.py` turns a unit's retail data into C/C++ declarations you can paste. Use it once every
function of a unit matches and the unit still needs its `.rodata/.data/.sdata/.sdata2/.bss/.sbss` in source before
it can flip to Matching.

```
python3 tools/matching/dataext.py u_801E7534                 # the data ranges the unit already has in splits.txt
python3 tools/matching/dataext.py u_8029B070 --suggest       # no data splits yet: find the data its .text uses
python3 tools/matching/dataext.py --range .data:0x803C3148-0x803C3188 [--range .sdata2:0x...-0x...]
  --struct FILE --as SYM=Type    lay SYM out as Type from FILE (plain C struct definitions); an array if SYM is larger
  --stride SYM=N                 infer an N-byte record struct for SYM (each field typed from every row)
  --sym NAME                     only this symbol
  --src FILE                     do not repeat declarations FILE already has (default src/<unit>)
```

## Where the facts come from
- Bytes: `orig/GITE01/sys/main.dol`, read only, located through the DOL section table.
- Names, sizes, `data:` hints, `scope:local` (gives `static`): `config/GITE01/symbols.txt`.
- Relocations (which words are pointers, and what they point to): a fresh `dtk dol split` of the current config
  into `build/dataext/`. It is rerun only when splits.txt, symbols.txt or config.yml change (about 2 s), and the
  parsed result is cached (later runs take about 0.3 s). Do not use `build/GITE01/asm`: dtk never deletes asm files,
  so files from old splits stay there with old names and old ranges.
- Signedness of small globals comes from the code: `lbz` + `extsb` gives `signed char`, `lha` gives `s16`.

## What it prints
- **Floats and doubles** as shortest round-trip literals (`480.0f`, `0.0003f`, `0.0001` for a double).
- **.sdata2/.rodata pool constants** (`lbl_` floats and doubles) as comments: write them as literals in code.
  Pool order is the order of first use in the file. `0x4330000080000000` / `0x4330000000000000` are the
  int/unsigned->float conversion constants that the compiler emits by itself. Write nothing for them.
- **String pools**: a `.rodata` `lbl_` object that holds several NUL-terminated strings is the file's
  `@stringBase0`. Its literals are listed in order. They come from string literals in code, or from an unused
  `static const char*` table (the sActionNames header trick).
- **Named strings** as `char name[] = "..."`, with the array size given when the symbol has padding.
- **Pointer tables**: function pointers use the source-level name (mangled names are demangled with
  `dtk demangle`). Data pointers print as `&sym`, and pointers into `.rodata` strings as `"literal"`. A pointer
  with an addend prints as `(char*)&sym + 0xN /* TODO */`: replace it with the real element or field. Never keep
  `lbl_X + N` or `&lbl_X[N]`, because asm_guard rejects them.
- **Structs**: with `--struct`, each field is filled by its declared type, and function-pointer fields get a cast
  to the field type. Without `--struct`, any object that mixes pointers and plain words gets an inferred record
  struct. The stride is guessed as the period whose columns never mix pointers with nonzero plain words. Runs of
  three or more plain words become an array field. Rename the fields, or better, pass the unit's real struct with
  `--struct`.
- **Ints**: an array whose values are all small, or small negative, prints as `int` in decimal (`{0, -840, 912}`).
  Hashes print as hex `u32`. A scalar `0xFFFFFFFF` prints as `int x = -1`.
- **bss/sbss** as plain declarations (`int gCams[1168];`, `float x;`). The element type is only a guess, so use
  the type the code needs (the bytes do not depend on it).
- **Vtables** (`__vt__...`) and **jump tables** (`jumptable_...`) as comments. The compiler emits both. Declare
  the class's virtuals in the order shown, and write no table.
- **Gaps** between symbols: zero gaps are alignment padding. A nonzero gap means a symbol is missing from symbols.txt.
- At the end: the `splits.txt` lines for the ranges.

`--suggest` collects the data symbols the unit's `.text` references, plus the data those objects point to when
no other unit uses it. It then prints one range per section. It warns about objects that splits.txt already gives
to another unit, objects that other units' code also uses (SHARED: a shared object belongs to one file), objects
inside the range that nobody references, and unclaimed unreferenced neighbours that may belong to the file. It
leaves out library objects (for example MSL's `__float_nan`).

## Rules it does not decide for you
- **static or global**: the tool follows `scope:` in symbols.txt. It makes no difference to the bytes.
- **Placement order**: CW emits `.data`/`.sdata`/`.bss` objects in definition order. Keep the address order the
  tool prints.
- **Alignment**: CW aligns each object to its type (an 8-byte double pool entry leaves a 4-byte hole before
  it). dtk can give a symbol its trailing padding (for example `size:0x8` for one float). In that case the tool
  prints one value with a "+ padding" note. Fix the size in symbols.txt only if dtk complains. When a section's
  first object is 8-aligned in the object file but the retail address is only 4-aligned, the unit has data in
  front of it that the file still lacks (u_8007EE68).
- The prototypes it prints for pointer targets (`extern "C" void fn_X();`, or demangled names with an unknown
  return type) are only suggestions. Lines the source file already declares are left out.

## Workflow to flip a unit
1. Run `dataext.py UNIT --suggest` (or plain `UNIT` when splits.txt already has its data). Check every warning.
2. Paste the declarations, put pool literals in the code, add the splits.txt lines, and flip the configure.py line.
3. Run `sh tools/matching/audit.sh UNIT`. If main.dol differs, compare the built DOL with the original by address.
   A difference in `.sdata2` together with a few `lfs` offsets in `.text` means the pool order is wrong (the code
   uses its constants in a different first-use order). If `.text` grows, the source object emits functions retail
   does not have, or in a different order. Check that with `powerpc-eabi-objdump -t` on the object.

## Validation (2026-11-29)
For u_801E7534 (gSniperHostTypes plus .sdata/.sbss/.bss), u_80225E34 (gZoomHostTypes, sSeatOffset, .bss/.sbss)
and u_8015DCAC (sWeaponNodes, .sdata), the hand-written data was replaced by dataext output. Each table used the
file's own HostType via `--struct`. All three rebuilt main.dol with SHA-1 OK.
