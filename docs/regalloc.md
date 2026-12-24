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
   is skipped to the next pass and so is popped first (takes r31 down). Settled in p11 (see "Crowded regime"):
   a call-crossing value is skipped at >= 18 remaining neighbours of any kind (K = 29 incl. 11 volatile regs).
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
- **(Corrected in p11: not crowding, temp order; see "Temp order in loops".) Crowded regime confirmed as the limit** (fn_80127D80): with the trailing 16-register struct copy removed the
  loop values follow the model exactly (hoisted constant, base, strength-reduced pointer, then `i`); retail, with
  the copy, has `i` before the pointer. fn_80159554 (FPR, one spill) is the same regime.
- **(Solved in p11: unsigned SR temp.) Temps among temps** (fn_8029AC60): retail colours the loop offset before two hoisted constants; ours (named
  local or strength-reduced temp) after them. "Temporaries: last created first" does not say how a source shape
  could create the offset after the hoisting; open.
- **Out of scope, not colouring**: volatile-register swaps (ExtraTrailUpdate r4/r5), copy propagation choosing
  which of two equal values a use reads (HostRideBMsg: the `mr r31` copy comes from an inline re-reading
  `*(Actor**)data`), and the `li` before `addi` scheduling shape (HostRideBUpdate/HostRideTick).

## Crowded regime (opus-1 p11, 2026-12-10)
Probes: `~/geist-work/ds/regalloc-tools/p11/crowd3-9.py` (+ crowd1.py), scored with `p11/score2.py`.
- **Rule.** Simplify is Chaitin with K = 29 colours (r0, r3-r12, r14-r31). A value live across a call cannot use the
  11 volatile registers, so it is skipped while it has **>= 18 remaining neighbours**; a value not crossing a call
  only at >= 29 (in practice never). Passes walk the nodes in ascending index (the reverse of the uncrowded
  colouring order: params first); a skipped node waits for the next pass and so is popped, i.e. coloured, before
  every node pushed in an earlier pass.
- **Neighbours = every overlapping value, counted over the whole live range** (not "simultaneously live"): named
  values, call results, loads, and volatile-only expression temporaries alike. crowd5: a parameter live across a
  chain of n short values pops first exactly from n = 18, whether the chain values cross calls, do not, or alternate.
  crowd1/crowd3: a clique flips at 19 values whatever the number of parameters (so incoming parameter registers do
  not count). Copies (`w = v`) do not count (coalesced); `G = v + 1` counts its temp; **a call result later passed as
  an argument (`v = f(); ... k(v)`) counts twice**, a load passed as an argument or `k(v + 1)` once (crowd7/crowd8).
- **Degrees are dynamic**: a node whose lower-index neighbours were already pushed in the same pass sees the
  reduced degree (crowd9: a local declared first, overlapping 20 chain locals, is never crowded). So crowding
  mostly affects low-index nodes: parameters, then early-declared caller locals.
- A clique where every node is crowded keeps the normal order (crowd4: when nothing can be pushed the lowest index
  goes first, after which the rest simplify normally).
- K is fitted, not assumed: 28/29/30 score 497/522/495 of 546 probe functions. The remaining probe misses are real
  spills (more values than registers) and the known load/store scheduling overlap.
- predict.py now colours every value (`colour_full`, default; `{"full": 0}` = old K=17 approximation): random sets
  1699 -> 1701/1740 (no regressions per file), probes 307 -> 522/546, two fresh crowded held-out sets (held31/32,
  heavy inline use) 179 -> 209/300, real.py still 12/13.
- `p11/asmgraph.py OBJ FUNC`: rebuilds webs and interference degrees from our compiled asm (jump tables followed),
  marks call-crossing webs with degree >= 18. Copied-call-result doubles are invisible in asm, so it can be 1 low.
- **fn_80127D80 was not a crowding case**: every loop value has degree <= 12 (asmgraph); the 16-register struct
  copy only changes the pick (its temporaries are coloured first because they are created last, and the loop
  values then take the lowest used registers in their own order). The real question was temp order (below).
- **SaveCommand**: `arg` has degree 25 (crowded, as the field notes said); blk/data/key/used/i are all at exactly
  18 in the asm graph, i.e. on the threshold. Retail's order (base, blk, data, key, arg, end, used, i) needs
  blk/data/key crowded too, which with their current (highest) inline indices needs several more neighbours;
  declaring key/data/blk first (lowest index) or `sSaveKeys[i]` instead of the key pointer (makes key a signed SR
  temp, ranked last) both made it worse (52 / 50). Unsolved; the lever is "one more neighbour for blk/data/key
  only", which no tried source shape gives (`ok`/`len` locals are copies and do not count: 21).

## Temp order in loops (opus-1 p11, 2026-12-10)
Probes `p11/tempB.py` (b1-b3.cpp), `p11/s1.cpp`, `p11/loopA-D.py`. Colouring order of loop values, first to last:
1. strength-reduced induction temps of an **unsigned** product (`i * sizeof(T)`, `i * 12u`, `(unsigned)i * 12`,
   `i * 12UL`, `(unsigned)i << 3`);
2. hoisted loop-invariant constants and addresses (0x43300000, `lis/addi` magic, `&global`);
3. inline locals (a loop counter declared inside an inline helper);
4. strength-reduced temps of a **signed** product (`i * 12`, `i * 12L`, `i << 3`, `p[i]`, `&p[i]`, `a->Begin()[i]`);
5. the caller's named locals (an explicit `off += 12` induction variable is one of these), then parameters.
Read as vreg creation: unsigned scaled indices are strength-reduced after loop-invariant hoisting, signed ones
before it. s1.cpp: 9/9 shapes fit (signed vs unsigned decides, not sizeof or shift). loopD: one loop with all
kinds gives uSR r31 > 0x4330 r30 > base r29 > [inline i r28] > sSR > [caller i r27].
- **Hit, fn_8029AC60 (u_8029A5E4, 8 -> 0, committed)**: retail's `off` above the two constants means an unsigned
  SR temp: `(char*)a->Begin() + i * sizeof(Vec3)` instead of the `off` induction variable.
- **Hit, fn_80127D80 (u_80127D80, 16 -> 0, NOT committed)**: retail's `i` above the SR pointer means `i` is an
  inline local (a caller local, a parameter, function-scope/shared `i`, while/do forms all keep the pointer above
  `i`, loopA/loopB). Moving the two loop cases into inline helpers (`KeysShow()` for 0x02D7303A, `KeyLinksShow()`
  for 0x9C3599CE, each with its own show/link/i) matches the function and the whole unit (4/4), but both helpers
  are new one-use inlines, which the standing rules forbid; patch kept as
  `regalloc-tools/p11/u_80127D80.inline-match.patch` for the Lead/user to decide.
- Negative: off as u32, in-body increment, for-scoped, initialised at declaration, while/do-while, `i * 12` (int),
  `(*a)[i]`, reusing i/off in an earlier web: all keep the constants above `off` (tempB b1-b3).

## StrHash pointer/index swap (opus-1 p26, 2026-12-14)
Symptom: an inlined StrHash (`h = h * 31 + toupper(s[i])`, `h %= 0xFFFFFFFF`) where retail keeps the string pointer
in the LOWER volatile register (retail `lwz r4,0(rX)` / h r5 / dead counter i r6; ours pointer r5 or r6). Volatile
registers only, every instruction otherwise identical. Probes: build/p26/t1f-t6f.cpp (rc.py, minimal
`k->hash = StrHash(k->name)` + a call, 30 shapes).
Finding: retail's order (pointer, then h, then i) appears ONLY when StrHash is inlined from inside another inline
(depth 2) AND StrHash is in the block form (h assigned in both branches, or `return 0; } else { u32 h = 0; ...}`):
```
inline u32 StrHash(const char* s) {          // block form; `int i` first matters only when i survives
    int i; u32 h;                            // (a dead counter kept in loops: h r5 / i r6 needs i first)
    if (s == 0) { h = 0; } else { h = 0;
        for (i = 0; s[i] != 0; i++) { h *= 31; h += (unsigned char)toupper(s[i]); }
        h %= 0xFFFFFFFF; }
    return h;
}
inline u32 KindNameHash(const char* name) { return StrHash(name); }   // depth 2
void EffectKindRegister(EffectKind* k) { k->hash = KindNameHash(k->name); ... }   // matches retail
```
Every matching twin with pointer < h (AugCreate, PistolCreate, GrenadeEffectLaunch, RocketLaunch, ShotgunShellSpawn,
the ~25 `*Create__Fii`) reaches StrHash through `EffectTypeHash(type) { const char* name = type->name; type->hash =
StrHash(name); }`, i.e. depth 2. Every matching site with h < pointer (CollectionGhost, LaserScope, Foam, SltLoadData,
PickupMsg, ...) calls StrHash directly. Depth 2 forms that work: wrapper taking the name (`return StrHash(name)`), an
inline with a `name` local, an inline taking `(name, k)`; returning u32 or void does not matter.
Ruled out (all keep pointer above h, or worse): every StrHash body at depth 1 (early-return, block, GunWithGrenade
`return 0/else`, pointer `while (*s) s++`, 2-arg `(s, h)` with h = 0, an internal `const char* p = s` copy, `u32 h = 0`
initialised at declaration with `if (s != 0)`); a caller local `const char* name = k->name` or a nested block
(gives an extra `mr r3,r0`); `u32 h = StrHash(..); k->hash = h`; a depth-2 early-return StrHash (H_A) or 2-arg
StrHash(s, h) (still swapped); a 1-arg wrapper around a 2-arg block-form StrHash(s, 0) (hoists `li h,0` out of the
branches). Moving the whole loop body into an inline does not inline (too big).
Applying it needs a NEW one-use inline wrapper per site, which rule (b) forbids for register order alone, so the
fixes are on the local side branch ds/opus-1-strhash-wrap for a Lead/user decision: EffectKindRegister 11 -> 0,
u8020A650InitNameTables 6 -> 0, fn_801D7C24 (u_801D4738) 6 -> 0, fn_800E7E20 6 -> 0, BotEngineStart 21 -> 15 (left:
`bot` r30). PlayerInitGunState (u_8006C604) is 0x138 bytes too long for other reasons; the same rule makes its hash
loops retail-shaped (PlayerNameHash -> StrHash, 259 -> 228) but was not kept.

## BufferArray Resize pattern in u_8008DCDC (p89, 2026-12-24, GC/2.0): solved
Retail keeps `&r->items` in a saved register across the inlined `BufferArray<T>::Resize`; ours folded it into the load
offsets. The form that matches is a pointer local, with the member called through it:
```
AnimRecordArray* items = &r->items;
items->Resize(index + 1);
```
What does NOT work (always folded): calling the member on `r->items` directly, passing `&r->items` or a reference as the
parameter of an inline, a `Buffer*` helper. Mixed use is normal in retail: `Begin()` through `r`, `End()`/`Erase()`
through `items` (fn_80093710). Matched 12 functions at once (33 -> 45); with the forms below the unit is at 55/67.
Other forms of the same file that decided registers or temps:
- `table->entries[i].field` everywhere, with no entry pointer local, when retail computes the entry address in the loop
  condition and reuses it in the body, or keeps a second `entries + 0x20` (fn_800914AC, fn_80091E60).
- `int on = x != -1 ? 1 : 0;` has no register copy; `int on = x != -1;` adds a `mr` when it is live over a call.
- Test `tbl[set].active` first and take `r = &tbl[set]` after it: the load is shared with a nested getter.
- Range tests repeated back to back are macros: an inline returning int leaves a `clrlwi.`/`cmpwi` flag test in GC/2.0.
- One message struct declared at function scope when two branches send it (the frame shows a single slot).
- `li rA,0; mr rB,rA` for a loop's two counters, or arguments loaded before a null test: an inlined helper.
Open: a pointer local that retail holds twice, `add r4,r4,r0; mr r28,r4` (fn_8008FBD8); getter inline, second local and
direct indexing were tried by hand.
