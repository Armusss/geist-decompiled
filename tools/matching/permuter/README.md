# decomp-permuter harness

Scripts that set up [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) runs for one function of
a game unit, with the unit's exact compiler and flags. The permuter itself is **not** part of this repo; point
the scripts at an upstream checkout. Full notes, limits and results: `docs/permuter.md`.

| env var | default | meaning |
|---|---|---|
| `GEIST_PERMUTER` | `~/geist-work/tools/decomp-permuter` | upstream checkout (unmodified) |
| `GEIST_PERMUTER_RUNS` | `build/permuter` (git-ignored) | where run dirs `UNIT.FUNC/` go |
| `ASM_GUARD` | `~/geist-work/ds/lead/asm_guard.py` | checked by `verify.sh` (skipped with a warning if missing) |

Run `mkperm.py` with the Python of a venv that has the permuter's requirements
(default here: `~/geist-work/tools/permuter-venv/bin/python`).

    P=~/geist-work/tools/permuter-venv/bin/python
    ninja                                                       # report.json and objects up to date
    python3 tools/matching/permuter/pick.py                     # ranked near-miss candidates
    $P tools/matching/permuter/mkperm.py u_8029A5E4 fn_8029AC60 # prints three checks, then the run command
    cd build/permuter/u_8029A5E4.fn_8029AC60
    timeout 900 $P ~/geist-work/tools/decomp-permuter/permuter.py -j2 --best-only --stop-on-zero .
    # read output-*/source.c, rewrite the win as plain source in src/game/UNIT.cpp by hand, then
    tools/matching/permuter/verify.sh . u_8029A5E4              # ninja + udiff + asm_guard

- `pick.py`: near-miss functions (default <= 40 differing slots) from `build/GITE01/report.json`, with the
  differing slots split by kind (registers / other instructions / immediates / relocated part only) and by where
  they come from (the function's own body or an inlined helper/template, found with a `-sym on` line-table
  probe of the preprocessed unit whose code must equal the ninja build). Best permuter candidates first.
- `mkperm.py UNIT FUNC [--helpers a,b]`: builds the run dir (`base.c`, `target.o`, `compile.sh`, `settings.toml`).
  Trust it only if it prints `SAME`, matching diff counts, and a base score.
- `objdump.py`: the run's `objdump_command` (scores only FUNC, renames our relocation names to retail ones).
- `verify.sh REPO UNIT`: the real check after porting a win by hand.

Local mode only (never `-J`/permuter@home); always under `timeout`, `-j2`; kill only your own runs by PID.
A permuter result is a hint: what goes into `src/` must be ordinary source a programmer would write.
