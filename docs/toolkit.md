# Matching toolkit (tools/matching/)

One shared set of scripts so nobody rewrites variant runners, permutation scripts or DOL dumpers again. Every
command has `--help`, takes repo-relative arguments, needs no network and is **safe by default**: tools that try
source changes compile a copy in `build/scratch/` with the unit's exact `build.ninja` command (same compiler,
same flags, same file name) and never modify `src/` or the real build objects. Only `variants.py --apply`
writes a source file, and only when asked.

Arguments: `UNIT` is the splits.txt entry without directory/extension (`u_802D36E4`, `SpiritGun`) or the full
entry (`game/u_802D36E4.cpp`). `FUNC` is the symbols.txt name, its base name before `__` (`WatchCheck`), a unique
substring, or an address (`0x802D3A58`). Addresses and sizes are looked up for you.

Asm: `build/GITE01/asm` can hold stale files after splits change. The tools read a dtk split of the **current**
config in `build/dataext/asm` (re-split automatically when splits.txt/symbols.txt/config.yml are newer; files of
units that no longer exist are ignored).

## Index

| Command | What it does |
|---|---|
| `python3 tools/matching/unit.py UNIT [--full]` | One-screen summary: configure.py line and compiler, .text/data splits, per-function status (ok / N diffs / UNDRAFTED), twins of unfinished functions, matching STATUS.md "Recurring unsolved shapes" bullets and docs/matching-tricks.md sections, STATUS.md mentions, source header, data readiness (`dataext.py --suggest` summary). |
| `sh tools/matching/m2c.sh UNIT [FUNC...] [-- m2c args]` | m2c (ppc-mwcc-c) first drafts; no FUNC = every undrafted function. Base names + demangled signatures, referenced strings/floats from the DOL. m2c is not vendored: `M2C=/path/m2c.py`, `M2C_PYTHON=...` (defaults `~/geist-work/tools/m2c/m2c.py` and its venv). |
| `python3 tools/matching/fdiff.py UNIT FUNC [--full]` | Compact mdiff: ninja-builds the real object, prints `N diffs` and only the differing lines +-1. |
| `python3 tools/matching/fnasm.py UNIT [FUNC...]` | Compact retail asm (`ADDR insn`, labels) from the current split. |
| `python3 tools/matching/variants.py UNIT FUNC V.py [-j N] [--show NAME] [--apply NAME]` | Score source variants in parallel (scratch compiles). V.py: `V=[(name, old, new)]`, `V=[(name, [(old,new),...])]`, or `OLD=...; V={name: new}`. Shows `[others +k]` when other functions of the unit change. Old form `variants.py SRC FUNC ADDR SIZE V.py` still works. |
| `python3 tools/matching/declperm.py UNIT FUNC [--init] [--block N] [--template F] [--max N]` | Brute-force declaration orders of FUNC's first (or N-th) declaration block, or of any `//@perm` ... `//@end` line regions of a template copy of the source; ranked list + best text. |
| `python3 tools/matching/twins.py UNIT [FUNC...]` | Identical (`=`) and near-identical (`~`, ratio) twins in other units; `*` = the twin already matches. |
| `python3 tools/matching/twins.py --port TWIN_UNIT TWIN_FUNC UNIT FUNC` | Print the twin's source with its calls/data renamed to the target's symbols. |
| `python3 tools/matching/order.py UNIT [--all]` | Emission order of the compiled unit vs retail (MOVED / EXTRA / MISSING). |
| `python3 tools/matching/dolread.py ADDR [SIZE]`, `--sym NAME`, `--str ADDR [N]` | Retail DOL words with labels, pointed-to symbols/strings, floats. |
| `python3 tools/matching/dolread.py --cmp` | After `AUDIT FAIL: main.dol ...`: differing ranges of build vs retail main.dol, with symbol and unit. |
| `python3 tools/matching/cmpcc.py UNIT [--cc GC/2.0 ...] [--extra "-flag"]` | **Evidence only**: per-function diffs with other compilers / extra flags. Never change configure.py on this; compiler choice is the user's (G4). |
| `python3 tools/matching/mdiff.py SRC FUNC ADDR [SIZE]`, `udiff.py SRC START END` | The original single-function / whole-unit diffs (real ninja build). |
| `python3 tools/matching/dataext.py UNIT [--suggest]` | Data declarations and proposed data splits (docs/dataext.md). |
| `python3 tools/matching/linkcheck.py [UNIT...]` | Undefined symbols of compiled objects that symbols.txt lacks, with the likely fix. |
| `sh tools/matching/audit.sh [UNIT...]` | The merge audit (full build, SHA-1, linked-from-source, scan_fakes). Must print AUDIT OK. |
| `tools/matching/permuter/`, docs/permuter.md | decomp-permuter harness for register/scheduling near-misses (separate owner). |

Shared code: `ulib.py` (unit/function lookup, scratch compiles, diff counting, current asm) on top of
`common.py`. Use it for one-off scripts instead of copying paths: `sys.path.insert(0, 'tools/matching'); import ulib`.

Old scratch scripts and their replacements: var.py/vrun.py/var2.py -> variants.py; perm.py/hill.py -> declperm.py
(templates cover statement orders); twins.py/twinmap.py/port.py -> twins.py; rd.py/dd.py/dolcmp.py -> dolread.py;
cwall.py/cw20.py/cmp2.py/tc20.py -> cmpcc.py; ocmp.py/order.py -> order.py; md.sh -> fdiff.py; fa.sh/asm.sh ->
fnasm.py; score.py -> fdiff.py / variants.py counts.

## How to start a unit

1. `python3 tools/matching/unit.py UNIT` and read all of it: status, twins, known shapes, STATUS lines, header.
   A known unsolved shape listed there means: do not spend the budget re-trying what the bullet says was tried.
2. Twins marked `*`: `twins.py --port TWIN_UNIT TWIN_FUNC UNIT FUNC`, paste, fix types, `fdiff.py UNIT FUNC`.
3. UNDRAFTED functions without a matching twin: `sh tools/matching/m2c.sh UNIT` (or `UNIT FUNC`) for a first
   draft, then rewrite it as ordinary source with the shared headers (include/game/) and real names/types; no
   m2c-isms (`?`, `unkXX` casts, `M2C_*`), no Ghidra names. Check with `fdiff.py UNIT FUNC` (`fnasm.py` for the
   retail asm).
4. Near-misses: write plausible ordinary variants into a V.py and run `variants.py UNIT FUNC V.py -j 6`
   (declaration orders, temps vs re-reads, loop/if forms, types, inline helpers); `declperm.py UNIT FUNC --init`
   for declaration orders; `order.py UNIT` if functions come out in the wrong order. Read docs/matching-tricks.md
   (register ranking, scheduling, loop step order) before brute forcing.
5. Own-body register/scheduling near-misses that resist variants: the permuter (docs/permuter.md); a win is
   only a hint, port it by hand as ordinary source.
6. Data: `dataext.py UNIT --suggest` -> splits.txt lines + declarations; pool order = first use; literals in code.
7. Flip to Matching, `sh tools/matching/audit.sh UNIT` (AUDIT OK), and on failure `dolread.py --cmp` to find the
   differing bytes. `cmpcc.py` only to report evidence for a compiler question to the Lead, never to switch.
