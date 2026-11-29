# decomp-permuter for Geist

decomp-permuter (simonlindholm/decomp-permuter, local mode only; never `-J`/permuter@home) randomly rewrites one
C function and keeps the variants whose compiled code is closer to retail. Here it is a search aid for
register/scheduling-only near-misses. It never decides what goes into src/: a win is read, turned into ordinary
source by hand and verified with the real build (rules in fullmatch.task.md still apply: no compiler/flag
changes, no fake matches, nothing invented).

Locations (outside the repo):
- tool: `~/geist-work/tools/decomp-permuter` (upstream, unmodified), Python: `~/geist-work/tools/permuter-venv/bin/python`
- harness: `~/geist-work/tools/permuter-harness/` (`mkperm.py`, `objdump.py`, `verify.sh`), run dirs in `runs/UNIT.FUNC/`

## How to run

    P=~/geist-work/tools/permuter-venv/bin/python
    cd <worktree>                      # its build must be up to date (ninja)
    $P ~/geist-work/tools/permuter-harness/mkperm.py u_8029A5E4 fn_8029AC60 [--helpers InlineFn,...]
    cd ~/geist-work/tools/permuter-harness/runs/u_8029A5E4.fn_8029AC60
    timeout 900 $P ~/geist-work/tools/decomp-permuter/permuter.py -j2 --best-only --stop-on-zero .
    # improvements land in output-SCORE-N/source.c (+ diff.txt); read them, port by hand, then:
    ~/geist-work/tools/permuter-harness/verify.sh <worktree> u_8029A5E4    # ninja + udiff + asm_guard

Always run with `timeout`, and kill only your own runs by PID. FUNC is the symbols.txt name; a mangled
name (`Foo__FPv`) is looked up as `Foo` in the source. Member functions are not supported.

## What mkperm.py builds

- `target.o`: `build/GITE01/obj/game/UNIT.o`, dtk's split of the retail DOL (relocations carry symbols.txt names).
- `compile.sh`: the unit's exact `mw_version` and `cflags` read from build.ninja (wibo + sjiswrap + mwcceppc, as ninja
  runs it). The candidate is compiled as **C++** (`-lang=c++` is in the flags), so no C-vs-C++ codegen difference.
- `base.c`: the unit preprocessed by mwcc itself (`-EP`), cut at FUNC:
  - everything before FUNC is kept verbatim (C++) as an ignored literal (`#pragma _permuter b64literal`), plus an
    `extern "C"` forward declaration of FUNC, so the compiler sees the real context;
  - a C-only copy of those declarations for pycparser (`#pragma _permuter latedefine`): `extern "C"` removed,
    struct tags typedef'd, methods/ctors/access labels stripped, inline bodies reduced to prototypes, unknown
    CamelCase types (templates, classes) made opaque; chunks that still do not parse are listed in `dropped.txt`;
  - FUNC (and `--helpers` inline functions) as plain C, the only part the permuter edits. `new T` / `delete p`
    are rewritten to macros (`__new_T`, `__delete(p)`) that the compiler still expands to `new`/`delete`.
- `objdump.py` (settings `objdump_command`): only FUNC's block is scored, and our relocation names are renamed to
  the retail names through `names.map` (built by aligning FUNC's relocations in base.o and target.o,
  e.g. `sCount -> lbl_804D51D8`, `@48 -> lbl_804D8C78`).
- `settings.toml`: `compiler_type = "mwcc"`, `perm_randomize_function_type = 0` (a changed signature is a C++
  overload with a mangled name; such candidates score as empty).

mkperm prints three checks; trust a run dir only if all hold:
1. `base.o vs ninja build of FUNC: SAME` (masked bytes of base.c's FUNC == the real build's FUNC);
2. `N differing lines here, mdiff says N` (same diff as tools/matching/mdiff.py);
3. `permuter --debug: base score S` (pycparser accepted base.c).

## Limits

- The randomizer edits only FUNC's body. Code inside an inline helper (e.g. PropSpawn in u_801D8134) is compiled
  but not edited; inlining it by hand into FUNC changes the codegen (inline locals rank differently), so wins
  there do not port back directly.
- C++ in the body: template/class method calls (`a->Count()`, `r->items.Begin()`) and virtual calls parse as
  calls through fields of opaque structs; passes that need their types fail ("permuter failures", harmless but
  wasted iterations). References, member functions and templates as FUNC itself are not supported.
- Speed: about 8-25 candidates/s per thread on an idle machine (wibo compile ~40%, objdump+score ~50%); a
  15-minute `-j2` run tried 26k-58k candidates. A busy machine (file indexer) cut that by 10x.
- Many "permuter failures" per run: passes that need a type the C copy lacks give up (harmless).
- Stack-slot-only differences are ignored unless `--stack-diffs`.
- The permuter produces nonsense-looking variants; only shapes the original programmer could plausibly have
  written may go into src/.

## Results

First runs (2026-11-29, 15 min each, `-j2`, randomization only):

| unit / function | diffs | candidates | best score (base) | outcome |
|---|---|---|---|---|
| u_801E0EDC fn_801E1230 | 6 | 231 (30 s) | 0 (275) | **match**: hold `VAlloc`'s result in a `void*` local before the cast (permuter wrapped the cast in an inline; the plain local is the same thing) |
| u_801E0EDC fn_801E0EDC | 2 | 46k | 10 (10) | no gain: the swapped stores are inside the inline VecScaleTo, which the permuter cannot edit |
| u_8029A5E4 fn_8029AC60 | 8 | 26k | 45 (45) | no gain: diffs come from the template Count()/Begin() inlines |
| u_8008DCDC fn_80090138 | 8 | 30k | 60 (60) | no gain: same (items.Count()/Begin()) |
| u_801D8134 fn_801D81F4 | 38 | 58k | 280 (595) | only nonsense (an uninitialised pointer read): diffs are in the inline PropSpawn |
| u_801D8134 fn_801D81F4, PropSpawn inlined by hand | (620) | 34k | 480 (620) | hint only: a second read of `i` for the handle argument helps |

Manual mode also works (PERM_LINESWAP over fn_8029AC60's declarations: 6 orders, none better).

Recommended use: set up with mkperm.py and run 10-15 minutes on register-only near-misses whose differing
code is in the function's own body (not in an inline helper or template method). Treat a win as a hint, rewrite
it as plausible source, and verify with verify.sh. For diffs inside inlines, brute-force the helper by hand
or with PERM_ macros in a hand-edited base.c.
