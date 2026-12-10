# How CodeWarrior GC/1.3.2 numbers callee-saved registers (regalloc study, 2026-12-10)

Black-box study of the register colouring of `mwcceppc.exe` GC/1.3.2 with the game flags (`-O4,p -inline auto
-fp_contract on -use_lmw_stmw on ...`). It extends "How GC/1.3.2 ranks callee-saved registers" in
docs/matching-tricks.md (fable-regrank / fable-cost) and corrects one of its assumptions: which free register a
value takes. Tools and raw data are local (not in the repo): `~/geist-work/ds/regalloc-tools/`.

## Tools (local)
- `rc.py FILE.cpp [--fn NAME]`: compiles with the exact game command line (cached by content hash), prints the
  disassembly with relocations and the register stored to each global (`G_x = x` gives x's register).
- `dsl.py`: a tiny straight-line function format (`call`/`load`/`arith` definitions, `vcall` = `h()`, `arg` = `k(x)`,
  `store` = `G_x = x`, `inline` blocks, int or float) and its C++ emitter. Every global is per function, so one
  object holds hundreds of test functions.
- `gen.py` + `run.py OUT SEED N [opts]`: random functions, one compile, actual vs predicted per value (JSONL).
- `predict.py`: the model below. `score.py MODEL_JSON FILES`, `show.py FILE` (misses with live ranges).
- `probes.py`: the single-factor probes cited below. `real.py`: hand-written descriptions of 13 matching retail functions and their retail registers.

## The model (predict.py)
1. **Values.** Each named local, parameter, inline local and compiler temporary is one node. A value that is live
   across a call needs a callee-saved register (r14-r31 / f14-f31, separate classes with the same rules); the rest
   go to volatile registers and only count as neighbours.
2. **Rank** (the pop order, first = coloured first):
   1. uncopied call results (`x = f()`, x never passed as an argument): last call first;
   2. compiler temporaries (CSE'd addresses, hoisted constants, unnamed call results) and inline locals.
      Temporaries: last created first. Inline locals: **earlier inline call first**, inside one inline **last
      declared first**. A load whose value is used before the next call (`v = g; ...; use(v)` with no call
      between) also ranks here;
   3. the caller's own locals in declaration order (first declared first);
   4. parameters, last parameter first.
3. **Simplify** (crowded functions only): walk from the lowest rank up; a value with >= K remaining neighbours
   is skipped to the next pass and so is popped first (takes r31 down). K = 17 fits the random data slightly
   better than 18 (1699 vs 1695 of 1740), not settled.
4. **Pick (new):** each value takes the **lowest-numbered callee-saved register already used by an earlier value
   that it does not overlap**; only if there is none does it open the next new register (r31, r30, ... down).
   It is not "the highest free register".
5. **Forward substitution:** `v = a + 3` with exactly one use is not a value at all; it is recomputed at its use and
   `a` stays live instead. With two or more uses it is a real value.

## Evidence (each rule by a probe; files in regalloc-tools)
- Pick rule, t2.cpp E1-E10 (`rc.py t2.cpp`) and probes.py P1/P3: `h(); G_p1 = p1; a = f_a(); b = f_b(); h();` gives b r31, a r30,
  p0 r29 and p1 **r30** (a's register), although r31 was free (E1). With three call results p1 takes r29, the lowest
  (E2). P1: values a r31, b r30, c r31 (reuses a's), then w overlapping nothing takes **r30**, neither r31 (highest
  free) nor c's (most recent). Across all 1740 random functions: lowest-used pick 1699 hit, highest-free 1167.
- Real code shows the same: CollectionGhostShow's `user` takes player's r30 (lowest used), not the free r31.
- Ranks 1/3/4 (already known) are confirmed by 380 random int functions (res2-res4: 380/380).
- Floats: 300 random functions, all float or mixed int/float (res7, res8): 300/300 with the same rules per class.
- Forward substitution, res5/res6 (`arith`): single-use `v = a + 3` never gets a register (the store shows `addi
  r0,rA,3` at the use), two-use ones do. With it, 288/300 hit.
- Inline locals: earlier inline first, res9 91/100 vs 79/100 with later inline first. Inside one inline: I0-I15
  probes.py: uncopied call results still rank above loads; loads last-declared first.
- Load used before the next call ranks above the locals: res4 F4_56 (v1 loaded, passed to `k(v1)` before any
  call: r28, above every declared local).

## Accuracy
- Held-out random functions (fresh seeds, never used for fitting): 200/200 int+float straight-line (held20);
  191/200 with `arith` values (held22; 988/1007 values); 187/200 with inline helpers (held21; 1569/1595 values,
  43/47 of the functions using 8 or more callee-saved registers).
- All recorded random functions: 1699/1740.
- 13 real matching functions (real.py, descriptions hand-written from the source and our matching asm, values
  classified by me, branches and loops linearised): 12/13. The template family (WeaponState5Enter,
  PlayerWeaponHandlesInit, fn_80236690, PlayerGunSetupActionSlot1, fn_80187878), CollectionGhostShow,
  fn_800BA744, BufferArray::Append, WorldToScreen, ImpAttackBehState5Update, ImpFireBallDestroy and
  PlayerGunStartAction hit. **Miss: GunInitState1 (u_800E9418)**, the same template plus an if/else: retail has the
  parameter `a` in r31 and the two temporaries r30/r29, i.e. the parameter is coloured first. Not explained.

## Where the model fails
- **Loads next to stores.** Almost all remaining random misses are plain loads: the scheduler runs before colouring
  and moves a load above a store in the same block, so the loaded value overlaps a value the source order says is
  dead. The model uses source order.
- **Branches and loops** are not modelled (live ranges are straight-line intervals); GunInitState1 shows that a
  branch can reorder even a three-value function.
- **Crowding** (a value overlapping about 17 others): K and which temporaries count are not pinned down. With many
  simultaneous volatile temporaries the temporaries themselves spill into callee-saved registers (crowd1.py),
  which pushes everything else down.
- Multi-use `arith` values: about 4% still wrong, cause unknown.
- What counts as a "temporary" in real code (CSE, hoisting) must be read from the asm; the model does not predict it.

## Practical advice for matching
- **A value that dies early does not take the highest free register; it takes the lowest register already used
  by a non-overlapping value.** So when retail has a short-lived value (a parameter used only at the start, a
  case-block local) in a LOWER register than ours, look for the value it shares with in retail: it is the lowest
  used register it does not overlap. Changing which values are coloured before it (rank) or which ones it overlaps
  moves it.
- When only two registers are swapped and every instruction matches, the overlaps are the same, so only the rank
  can differ. Rank moves, from strongest: make a call result uncopied (or copy it, `k(x)`/`return x`, to demote
  it); move code into an inline (its locals rank above the caller's; earlier inline above later); declaration
  order of the caller's locals; `void*` parameter copied into a typed local (moves it from rank 4 to 3); use a
  load before the next call (rank 2).
- `x = a + 3; G = x;` (one use) never has a register of its own: retail's `addi r0,rA,3` at the use means the
  source had either the expression or a single-use local; a second use makes it a real register value.
- Floats follow the same rules independently of the integer registers.
- To test a hypothesis cheaply, write the function shape in the dsl.py format and run `predict.py`, or compile a
  toy with `rc.py` (one compile holds hundreds of functions).

## Not done
- The inversion step (search source shapes with the model, confirm with the compiler) was not attempted for
  SaveCommand (u_800DE0C4), TweenMsg (u_80237690) or fn_801E58BC (u_801E47D0). It needs a front end that turns real
  code with branches into model input (webs and overlaps from our asm, ranks from the source). For SaveCommand the
  pick rule gives a lead: `arg` taking r28 (key's register) in retail means that, when `arg` is coloured, r28 is the
  lowest used register it does not overlap; in ours it overlaps key (or is coloured at another time), so compare the
  live range of `arg` against key's, not against blk's.

## Field results (opus-1, 2026-12-10, register-only stuck functions)
- **Hit, BarrierActorMsg case 0x409** (16 -> 11): `beh` overlaps only `data`, so by the pick rule its register is
  the lowest one in use when it is coloured; retail's r29 meant "coloured before the r28 values of the earlier
  case". But in switch code the lever was not declaration order: a function-scope `beh` used only in 0x409 stays
  put at any declaration position; assigning the same function-scope variable in the earlier case 0x40A moved it.
  Likewise removing the function-scope `target` from one case re-coloured `target` in three other cases. Treat
  "rank" in multi-case functions as tied to the variable and its earliest use, not only to its declaration.
- **Correction to the SaveCommand lead above**: `arg` is not placed by an overlap with `key`. A parameter that is
  live across a large switch is a crowded node: with only cases 1+11 it is coloured late (r25, rank 4 as
  predicted), with cases 1+11+12 r26, with 9+10 added it pops first (r31 when the base is not hoisted). In the full
  function it is coloured second (r30), right after the hoisted base. Retail colours it after blk/data/key; why is
  open. Practical: when a parameter of a big switch sits too high, it is the simplify step, not the rank classes.
- **Crowded regime confirmed as the limit** (fn_80127D80): with the trailing 16-register struct copy removed the
  loop values follow the model exactly (hoisted constant, base, strength-reduced pointer, then `i`); retail, with
  the copy, has `i` before the pointer. fn_80159554 (FPR, one spill) is the same regime.
- **Temps among temps** (fn_8029AC60): retail colours the loop offset before two hoisted constants; ours (named
  local or strength-reduced temp) after them. "Temporaries: last created first" does not say how a source shape
  could create the offset after the hoisting; open.
- **Out of scope, not colouring**: volatile-register swaps (ExtraTrailUpdate r4/r5), copy propagation choosing
  which of two equal values a use reads (HostRideBMsg: the `mr r31` copy comes from an inline re-reading
  `*(Actor**)data`), and the `li` before `addi` scheduling shape (HostRideBUpdate/HostRideTick).
