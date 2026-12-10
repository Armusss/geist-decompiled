# stuck.py: one command for a function that is close but not matching

Run from your worktree root after `ninja`. It never edits the source; you port a result by hand under the project rules.

```
stuck.py UNIT FUNC [--budget SECS] [--dry-run] [--only TOOL] [--stackperm DECLS_JSON TARGET_JSON]
One command for a function that is close but not matching: it measures what is still different, classifies it,
runs the search tool that fits that kind of problem, falls back to the next tool in the chain, and appends one
JSON line per run to ~/geist-work/ds/lead/stuck_log.jsonl (override: STUCK_LOG) so the routing can be learned later.
It never edits the source: it prints the best candidate per tool and a recommendation; port by hand under the rules.
Run it from your worktree root after `ninja` (it builds the unit's object itself). See docs/stuck.md.

CLASSES (stable names, used in the log; counts use the permuter's vocabulary, see ~/geist-work/ds/lead/permbandit.md)
  MATCH       0 differing words.
  REG_ONLY    same opcodes and offsets; only register numbers differ (a commutative operand swap such as
              `fmuls f2,f0` vs `fmuls f0,f2` is REG_ONLY with commut>0).
  STACK_ONLY  same opcodes; only r1-relative offsets differ (slot order / frame size).
  REG_STACK   register numbers and r1 offsets differ.
  ORDER       same multiset of opcodes, different order (scheduling / evaluation order).
  MIXED       ORDER plus a different multiset of r1 offsets (stack slots moved too).
  BRANCH      branch layout: only branch opcodes were added/removed/moved, or branch targets differ.
  POOL        only constant-pool / SDA / string-offset immediates differ: not fixable inside this function.
  STRUCTURAL  different opcodes, calls, constants or instruction count: fix the source logic first (no tool).
  NOTCOMPILED the function is not in the unit's object.
Counts: n/tn (our/retail words), bad (differing words), same_diff (same opcode, operands differ), reg (differing
register operand fields), stack (differing r1 offsets), pool, imm (other immediates), br (branch targets),
reord (bad words with another opcode while the multiset is equal), ins/del (surplus opcodes ours/retail),
blocks (non-equal opcode blocks), commut (REG_ONLY words that are a commutative operand swap).

ROUTING (first tool that reaches 0 ends the run; every other tool is the fallback of the previous one)
  REG_ONLY    declperm -> variants -> permone        (variants = operand swaps + adjacent-statement swaps)
  STACK_ONLY  stackperm (only with --stackperm) -> declperm -> permone
  REG_STACK   declperm -> permone
  ORDER       variants -> permone
  MIXED       declperm -> variants -> permone
  BRANCH      permone
  POOL / STRUCTURAL / NOTCOMPILED / MATCH: stop and say why.
--budget is the overall wall-clock budget (default 900). Tools run one at a time under nice with at most 2 workers
(-j2). Only processes started by stuck.py are ever killed.
Example: python3 tools/matching/stuck.py u_800DE0C4 SaveCommand --budget 300
```

## Log

Each run appends one JSON line to `~/geist-work/ds/lead/stuck_log.jsonl` (`STUCK_LOG` overrides): `time, unit, func, cls, counts, budget, planned, tools[{tool, seconds, best, zero, clean, note, ...}], reached_zero, clean, fixed_by, seconds`. `best` is a real diff count for declperm/variants and `0`/null for permone (its score is not a diff count; see `perm_score`/`minimal_score`). Class names are stable: they are the label for learning the routing.

## Limits

* stackperm needs hand-written aggregate sizes, so it only runs with `--stackperm DECLS_JSON TARGET_JSON`.
* variants are generated automatically only as adjacent independent call-free statement swaps and (REG_ONLY with commutative swaps) `a * b` operand swaps.
* permone's CLEAN/DIRTY comes from permlint; a DIRTY zero (for example an invented inline) is a hint, not a fix.
