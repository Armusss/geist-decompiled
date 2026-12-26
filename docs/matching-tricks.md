# Game-code matching tricks (CodeWarrior GC/1.3.2, cflags_game)

Collected by helper-game-a and helper-game-b (2026-10-11 to 10-15). Try these first on stuck diffs.
Tools named here live in ~/geist-work/ (helper-game-a/var2.py + cdiff.py brute-force declaration orders
without touching src; helper-game-b/stackperm.py brute-forces stack slot orders).

## helper-game-b

Geist game-code matching (CodeWarrior GC/1.3.2, cflags_game). Non-obvious source shapes that reproduced retail:
- Actor files: descriptor {0, name, msg, update, init, 0, destroy, ...} in .data; msg handlers take 4 args (actor, msg, data, arg).
- Each actor file's string pool starts with the header table "POSSESS..SCAN"; recreate with an unused `static const char* sActionNames[]`.
- Name hash: inline with seed param `StrHash(s, h)` and index loop `for (i=0; s[i]; i++) h = h*31 + (u8)toupper(s[i])` gives the retail two-pointer loop; `h %= 0xFFFFFFFF; return h;` vs `return h % ...` changes the result register.
- Inline message-case helpers returning int (result in r0, then `mr r3,r0`); a single-case `switch` gives `cmpw; beq; b`.
- `cond ? 1 : 0` gives neg/or/srwi; `(int)(x >> 24) == 2` for cmpwi.
- String class: Buffer base (virtual dtor 0x8028B9C0 out of line), String : Buffer; String wrapped as first member of a struct inside a msg gives the retail double null-check in the inlined dtor.
- Locals in different case blocks share stack slots; retail often declares msg structs at function scope (set frame size accordingly).
- `a + (b->size | 0) + 32` keeps the a + (b+32) add order (CW otherwise reassociates).
- Stack slots of aggregate locals depend on declaration order in a non-obvious way; ~/geist-work/helper-game-b/stackperm.py brute-forces orders (and object sizes, from gaps) to hit retail offsets.
- Reusing a variable (`bone *= 28`) or splitting a call result into a temp (`int name = f(); g(name)`) fixes register choices.
- Unsolved pattern: `cmplwi r4,0` then parameter copies inside the if (instead of `mr.`).


## helper-game-a

Learned while matching game code 0x80005800-0x80150000 (helper-game-a, 2026-10-11/12):
- A file's static arrays are addressed from one anchor symbol (asm shows `lbl_X+0x28C`): write separate `static` arrays, not one struct.
- Volatile/callee register ranking changes with: copying a param into a local declared first (`u8* p = data; int n = size;`), declaring a loop var in its own `else` block (`int j`), or moving a loop into an `inline` helper (CRC table builder).
- Inline walk helpers matched only as `{ int i; T* n; n = list; i = index; while (...) }`.
- Retail repeated tails come from nested if/else with a copy of the tail in each branch, not `continue`.
- Single-case `switch` gives `cmpw; beq; b` (used for TPL format checks).
- Brute force declaration orders: ~/geist-work/helper-game-a/var2.py + cdiff.py (compile-only, never touches src; safe in background). mwprobe/var.py-style runners that write src get clobbered by their final restore.
- When renaming symbols from `objdump -t`, sort by offset first; scrambled names showed up as "dead-stripped" DOL size mismatches.
- Callee-saved ranking off in a caller of an out-param inline: wrap the lookup and type check in a second inline (`return VarFloat(0, GameEvent(..), var)`), declaring `def` before `obj`.
- `return group->objs[i].values[x]` swapped regs; `VarObj* obj = &group->objs[i]; return obj->values[x];` matched.
- Switch on the assignment (`switch (sMode = mode)`) gave the unfolded `li r0,0; cmpwi r0,1` after inlining a constant.
- A second loop over the same range needed its own counter variable (`m`), not a reused `j`.
- Retail reloading globals just stored (no forwarding): read them with `*(T* volatile*)&g`. Declaring the globals volatile instead reorders stores in other functions.
- cdiff/var2 show sda21 relocs as `0(0)`, so they can't see WHICH global is accessed. Always confirm with the DOL check (or `objdump -dr` relocs).
- Flat `a*16 + b*16 + c*4` matched; parenthesizing let CW fold the sizeof terms differently.
- Random-range floats `lo + (hi-lo)*rand()/32767` whose loads come after the rand() call matched as `inline float Lerp(float lo, float hi, float t) { float d = hi - lo; return lo + d * t; }`, called with rand last (args are evaluated right to left). A macro or plain inline hoisted the loads into f29-f31.
- MSL string hash: reuse StrHash from CollectionGhost.cpp. When a `li rX,0` null result shares a register with the hash, use the `if (s == 0) h = 0; else { h = key; ... }` form.
- ps_rsqrte/ps_res sqrt with retail `stfs x,0xc / frsp / stfs y,0x8`: statement asm on MEMORY operands (`lfs f0,x; ps_rsqrte f0,f0; ps_res f0,f0; stfs f0,y`); CW forwards the store/load. Register-qualified asm vars give no stack traffic.
- A loop that matched only inside an inline helper (`StrUpper(dst, src)`) after declaration orders failed; LogoShow-style repeated wait loops must reuse the function's `i` (an inline helper adds a new counter register).
- An aggregate literal declared inside a loop (`Vec3 pos = {0,0,0};`) gives retail's per-iteration lwz copy from .rodata; a file-scope const struct gets hoisted lfs.
- Pre-stwu param loads (G4 2.0 fingerprint) did NOT reproduce on 2.0 for branchy functions (u_800E0CB8), only on branch-free ones.
- Field loads in the wrong order before an inlined call: CW evaluates call arguments right to left, so permute the inline helper's PARAMETER order (brute force 5! with var2) until the loads line up.
- Index vs i*size offset register swap (`lhax rX,base,off`) or a loop counter/pointer swap: move that code into an inline helper that takes the index as a parameter (TimerFire(int i), TimerReset()). This fixed what declaration orders couldn't.
- Store forms: `sTimers[i].x = ...` vs `Timer* t = &sTimers[i]; t->x = ...` changes which register holds the element address.
- Calls to a function with fewer args than another call site (r6 left unset) = unprototyped C call; C++ can't produce it (Audio.c, asked the Lead).


## DeepSeek workers (2026-10-18)
- "[INVENT]"-style string hashes in pickup code need a one-argument `StrHash(s)` with a local `h = 0`. That gives
  the null path and the loop path their own `li 0`. The two-argument (seeded) form merges them and makes the
  function 4 bytes short (u_801A1D24, ds-3).
- Spin angles handled by the 0x8009F190/0x8009F028 helpers are 12-bit fixed point. Use an IVec3 and
  `angle.z += (int)dt` (an integer add on the raw word), not floats (u_801A1D24 PickupUpdate).
- Address-taken result vectors (`float r[3]`) and function-scope message structs set the stack layout. Declaring a
  struct in a block instead of at function scope moves it to a different slot (u_80243B0C DashAim).
- Direct expressions like `gTable[w->state].fn(w)` vs `T* n = &gTable[w->state]; n->fn(w)` pick different
  addressing modes. Try both (u_80160188, ds-2).

## opus-1 (2026-10-18): register ranking of parameters, locals and inline values
CW 1.3.2 colours callee-saved registers in a rank order (first ranked gets r31). Observed ranks:
values produced inside an inline (its locals and its return value) rank first, then the caller's
locals in declaration order, then the parameters (last parameter first). A local that is just a copy
of a parameter of the same type is merged into the parameter and keeps the parameter's rank.
- A pointer parameter that retail keeps in r31 ahead of the locals: declare the parameter `void*` and
  cast it to a typed local (`int F(int action, void* p) { Actor* actor = (Actor*)p; ...`). The cast
  makes a real local that ranks with the locals (HostAction, WeaponMsg, Credits NoBotUpdate/State0Update).
- An inline's returned value (`int r1 = Query(...)`) outranks everything. If retail ranks it after a
  local, return it through an out pointer instead: `Query(&r1, ...)` (HostAction, WeaponMsg).
- The reverse: a plain caller local that retail ranks first can come from an inline's return value
  (PickupLoad: `tag = (u32*)StreamTake(s, 4)`, a helper that advances the stream).
- The lazy type-name hash (ToolCreate etc.) is solved; see "The lazy type-name hash" below.

## Loop counter vs. pointer walker register swap: move the loop into an inline helper
When retail keeps a loop's counter and its pointer walker in each other's registers (or adds/drops a
`mr` copy of the base), moving the loop into a small `static inline` helper that takes the array and the
count as parameters often fixes it, because inline-produced values rank first for callee-saved registers.
Fixed GrenadeRemoveAll (`EmitterSlotsClear(gGrenadeEmitters, 8)`) and the scan loop of PickupScanMsg.
Related: an `inline float fabsf(float x) { return __fabsf(x); }` wrapper ranks float registers differently
from a direct `__fabsf` call (RideActionAnimate), and a `struct { float v[4]; }` copies word-wise with
`lwzu` where four named floats copy with `lfs` (GrenadeUpdate).

## More register fixes from opus-1 (2026-10-21)
- A block moved into its own `static inline` helper fixed a register again (PickupScanMsg: the host setup
  became `HostSetup(target)`).
- A ternary min `n = (m < k - n) ? m : k - n;` instead of an if-min fixed a register reuse (ToolMsg).
- Reusing an existing counter instead of a new local fixed one (QueueForEach: `e = q.write; e -= q.size;`).
- Actor units whose split lists only .text may need their type descriptor in a `.data` split before they
  link as Matching (u_801A1D24's gPickupType).
- Variant runners: wibo's file names are case-insensitive, so never use variant names that differ only in case.

## The zero-copy idiom (`li rA,0; mr rB,rA`): solved by opus-1, 2026-10-21
CW 1.3.2 merges zero-initialised locals into a register that already holds zero (`li rA,0; mr rB,rA`) only
when those locals belong to an **inline**; a caller's own locals always get separate `li` instructions,
however they are written. So retail li/mr means both zero-initialised locals live in an inline helper.
Evidence: FileReadStream (an inline in File.cpp, `void* buf = 0; u32 size = 0;`) and GrenadeRemoveAll's
hoisted zero; isolated probes give li/li in a plain function and li/mr in an `inline`.
Side effect: an inline's locals take callee-saved registers in reverse declaration order, so permute the
declarations after wrapping code in an inline. SaveRestoreBlocks matched this way
(`static inline void SaveSendBlocks(SaveSlot*)`, `int* hdr; u8* blocks; int i; int offset;`, `offset = 0; i = 0;`).
- Refinement (opus-1 scan): a plain `for (i = 0; ...) a[i]` loop inside an inline already gives `li i,0;
  mr off,i` (the compiler-made offset copies i); use plain indexing in the inline, not an explicit offset.
- Outside inlines the opposite ranking holds: declaring `int i;` before `int words` matched seven Bitset
  helpers in u_80022B10.

## The lazy type-name hash: solved by opus-1, 2026-10-21
Retail (ToolCreate, SpiritGunCreate, DogMeleeCreate, HomingMsg and ~22 more effect Create/Msg
functions) keeps the type pointer and the name pointer ahead of the hash (`s r4, type r5, h r6, c r7`);
our shapes always gave `h r4`. Three things are needed together, none works alone:
```
for (i = 0; s[i] != 0; i++) {
    h *= 31;                                    // two statements, not h = h * 31 + ...
    h += (unsigned char)toupper(s[i]);
}
inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;          // name copied into a local first
        type->hash = StrHash(name);
    }
    return type->hash;
}
void* ToolCreate(int a, int id) {
    EffectType* type = &gToolType;              // a local type pointer, not &gToolType in the call
    Tool* t;
    EffectTypeHash(type);
```
The StrHash null-check form (return 0 / shared h) does not matter. Findings on the way:
- `h = h * 31 + x` makes a temp for `h * 31` that is ranked like an inline value and pulls h to the
  front; `h *= 31; h += x` keeps h a plain variable.
- Volatile ranking seen in 1.3.2: an inline's locals rank before its parameters, inline parameters
  rank outer-first, the CSE'd `*s` byte ranks after them, and caller locals rank last (unless they
  are temps). The walked pointer is never ranked by declaration order.
- DashOnEvent and RideMsg (u_802B9088) use the seeded `StrHash(s, seed)` with the result in a
  callee-saved register. Retail accumulates directly in that register (the caller's variable), which
  `inline void StrHash(u32& h, const char* s)` + `h *= 31` reproduces; the callee-saved ranking is
  still off there.
- HomingMsg: the 0x400 query result is a 32-byte struct (`MsgResult`, as in ThermoBeh), and the
  target velocity add is `float x = v->x; ... x *= 1000.0f; ... info.vel.x += x;`.

## State-name String blocks and actor loads in message handlers (opus-1, 2026-10-21)
- A message handler that builds String locals for a state-name reply, with the String stack slots in
  ascending order (name 12, newline 32, result 52), needs that block as a `static inline` helper
  (`HostBehStateName(Buffer* out, const char* s)`): inline locals get ascending stack slots. Fixed HostBehMsg
  and HostRideCMsg, then HostRideDMsg. Only when retail's String slots ascend: PossessHostMsg's descend,
  and there the block stays in the outer function.
- If a handler keeps the actor in r6 with an `mr r3` copy, make that case an inline that loads the actor
  from `data` itself (HostBehMsg's 0x41E query).
- A `cond == 0 ? 1 : x` ternary gave retail's branch polarity where if/else shapes did not (HostBehState2Update).
- Buffer/String: matching files declare `virtual ~Buffer()` so the vptr is at 0.

## Effect Create functions (opus-1, 2026-10-22)
The lazy name-hash recipe matched 18 more `XCreate(int, int)` functions (Pistol, Sniper, Rpg, ...). The extern
type descriptor must be declared with the full 0x30-byte EffectType: an 8-byte struct gets addressed as small
data and breaks the match. Generator: ~/geist-work/ds/opus-1-tools/cgen.py.

## Seeded hash and the "temp then late copy" pattern (opus-1, 2026-10-23)
- The seeded StrHash variant also needs `h *= 31; h += c;` as two statements, and `h %= 0xFFFFFFFF; return h;`
  rather than `return h % 0xFFFFFFFF;` (HostRideABehavior, HostRideCHandle40A).
- Retail's "load into a volatile register, use it, then copy it to r31" comes from mixing a message-field
  expression (`m->actor`, which becomes the CSE temp) with a local (`a`, which becomes the r31 copy).
- A unit can be at N/N functions by udiff and still fail the DOL check through its .data jump table: swapped
  case labels change only the table (HostRideAMsg's 0x41D/0x41E).

## Max of two fabs (opus-1, 2026-10-26)
When retail evaluates the right-hand operand first in a max of two absolute values, copy both operands to
locals, declaring the right-hand one first, then compare their fabs in a ternary:
`{ float z = a->move[2]; float x = a->move[0]; m = __fabsf(x) > __fabsf(z) ? __fabsf(x) : __fabsf(z); }`.
Inline Max/fabs helpers get the load order but not the registers. Fixed GunHostAimUpdate and GunUpdateState3.
Also: in the FastSqrt asm helper, use a `register float` temp instead of naming f0, so the compiler does not
reserve f0 for the whole function (if/else form, `r = 0.0f` in the if branch).

## Near-miss patterns (opus-1 sweep, 2026-10-27; 56 functions)
- **Dropped callee arguments.** If retail loads a field into r3/r4 right before a call and ours loads it into r0
  (or not at all), the callee takes that value as an argument the draft left out (`fn_80175EFC(slot)`,
  `fn_8016EEF4(handle)`, `fn_800A1F94(handle)`, `VMAllocPages(addr, size)`).
- **Table of structs via a typed base pointer.** For per-mode 0x48-byte tables, `T* table = (T*)&lbl; table[i].f`
  matched where `((T*)lbl)[i].f` and `(&lbl[i])->f` did not.
- **`if (p) p->vtbl[2](p, 1)` is `delete p`** through a virtual destructor. C++ views of these objects need an
  8-byte vtable header (virtuals start at +8, and the destructor comes first).
- **Branch order.** `if (x != 0) A else B` vs `if (x == 0) B else A` changes block layout; try both.
- **Two `li` loop inits in the wrong order:** use a comma init `for (i = 1, off = 0x28; ...)`.
- **Signedness.** A field compared or extended with the wrong sign (e.g. the FOV word at +0x104 is signed) shows up as
  `lha`/`lhz` or `extsh` diffs.
- **Not fixable in a free function:** retail calling `~Buffer(this, 0)` means the caller is itself a derived
  destructor; model the class, don't fake the call.
- **Float literals, not lbl_ externs.** Writing `0.0f`/`600.0f` where a draft read a `.sdata2` lbl_ extern changes
  float-load scheduling; it is also what the original source did (the constants come from the source once the
  unit's data is split).
- **Return types from the tail.** `cntlzw; srwi r3,r0,5` is a `bool` return; a trailing `rlwinm ...,24,31` means the
  declared return type is wrong (u8/char).
- **Small static inlines.** Repeated release/lock/loop code is often a small inline helper; inlining changes register
  ranking where declaration permutations cannot.
- **A parameter copied into a local of a different type** (`void* buf` -> `u8* data`) is not merged into the
  parameter, which changes its register rank.
- **Word arrays at a byte offset:** `((u32*)(p + 0x24))[i / 32]`, not `*(u32*)(p + 0x24 + ...)`.
- **Replace .sdata2 constants per function, not per unit.** Swapping a lbl_ float for its literal unit-wide can
  disturb an unrelated function's scheduling (EmitterSubScaleParams 20 -> 27); change only the target functions
  first. SDA2 base is 0x804DDE80 (r2), SDA base r13.
- **Small arrays in .sbss/.sdata:** declare externs with their size (`lbl_804D5040[2]`) so they are addressed through
  r13; a 1-word bitmap's range check is `index >= 1`.
- **`cmpwi N; beq; bge; ... b`** is a switch; add the explicit case that shares the end label (`case 4: break;`) or
  write a one-case switch.
- **Pointer loads before a run of stores:** load the sub-struct pointer into a local first (`st = actor->unk130;`).
- **Arithmetic association:** `dir + (row * 13 + k)` gives `mulli; add; addi`.
- **Use the `void*` parameter directly.** In many `F(void* p)` functions retail works on `((T*)p)->f`; a typed local
  copy gets its own register and outranks the parameter. Try it per function, never unit-wide (it makes others worse).
  Sweep helper: ~/geist-work/ds/opus-1-tools/pvsweep.py (local).
- **Pointer re-read per use:** `views[i]->a, views[i]->b` re-loads the pointer for each argument; a cached local does
  not match.
- **Copy a source pointer into a local of another type** (`char* start`, `u32 start`) and compute the end from it,
  for range-copy helpers.
- **String pools starting at +71:** the unit defines the shared ghost-action name table (POSSESS..SCAN) before its
  own strings.

## How GC/1.3.2 ranks callee-saved registers (fable-regrank, 2026-11-16)
Measured with ~150 toy functions compiled with the game flags (~/geist-work/ds/fable-regrank-tools/p*.cpp, tc.py).
The allocator is a Chaitin/Briggs graph colouring: nodes are pushed on a stack, then popped and given the first free
register (r31 downward for values that live across a call, r3 upward for the rest). Two regimes:

**Small regime (every node interferes with fewer than 10 other register candidates).** The pop order, i.e. the
rank (first = r31), is fixed and does not depend on use counts, loop depth, live-range length or first use:
1. **Uncopied call results**: a local assigned straight from a call (`x = f()`) that is never copied to a register
   (not an argument, not `return x`, not a function pointer, not `y = x`): **last call first** (p5.cpp Q2-Q5, S3:
   declaration order is irrelevant here). One such copy drops the local into group 3 (p3.cpp grid, p6.cpp M0-M7).
2. **Inline locals**: the locals of an inline helper, **last declared first** (p15.cpp Y4: `int q; int r;` gives r r31,
   q r30), above everything of the caller except group 1 (p23.cpp PR2). Address constants / CSE temps hoisted by
   the compiler (`&table`, `i*4`, `a + host*4`) also sit here, above the caller's locals (p12.cpp H1-H4, p21.cpp PT1-4).
3. **The caller's locals in declaration order** (first declared = highest), whatever the definition order or use
   pattern (p1.cpp A1-A3, p4.cpp N0-N7, p10.cpp K3_L/K3_Cc). A local initialised from another local or a parameter
   is still a local; copies that can be merged (`w = x`, x dead) take the merged local's slot.
4. **Parameters, last parameter first** (p1.cpp B1-B2, p7.cpp PA-PE, p9.cpp W1-W5), below all locals and temps.
   A parameter copied into a typed local (`void*` trick) moves into group 3.
Verified by prediction before compiling: p23.cpp PR1 (z r31, x r30, y r29, b r28, a r27) and PR3.
Practical moves: an argument copy or `return x` demotes a call result from group 1 to group 3; declaring a value
inside an inline promotes it to group 2; `void*`-casting a parameter promotes it to group 3; declaration order
only reorders group 3; parameters cannot be reordered among themselves.

**Crowded regime (corrected by fable-cost, 2026-11-16; toys in ~/geist-work/ds/fable-cost-tools/c1-c11.cpp, predictions
and hit/miss log in c6.pred.txt).** There is no cost term: use counts, loop depth and number of definitions never
moved a register (c2.cpp S9/C12, c9.cpp T6, c10.cpp U7/U8). The rule is a plain degree threshold:
- A call-crossing value can be simplified while it has **fewer than 18 neighbours** (18 callee-saved GPRs r14-r31).
  The allocator walks the named values from the lowest rank to the highest; lower-ranked values already taken
  out no longer count, but **every temporary it overlaps still counts** (temporaries are removed after the named
  values). A value with 18 or more neighbours at that moment is skipped and pushed in the next pass, so it is
  popped first: the skipped values take r31 downward (in the fixed rank order among themselves), then come the
  rest in the fixed rank order.
- Evidence: c11.cpp V1-V5, predicted before compiling, 5/5 including both sides of the threshold (V3: 3 higher
  locals + 14 temps = 17, stays in declaration order; V4: one more local = 18, jumps to r31). It also explains
  the older toys exactly: c4/c5 X4a/X4b/Y4 (`return v0+...+vN`: v_j overlaps N-1 locals and j-2 partial sums, the
  promoted set is j >= 21-N), p18.cpp KK10 (all ten locals reach 18, only the inline local does not, so it is
  pushed first and lands in r21) and p20.cpp TA9/TB8 (v0 alone reaches 18).
- What the old "10 neighbours" was: 10 locals plus the 8 temporaries of the sum chain.
- A second, separate effect was found (c9.cpp T1/T3/T5, c10.cpp U6, c8.cpp S2-S7): a local that is **used again
  after its definition with no call in between** (`v = g; other = v;`) ranks above the caller's locals, like a
  compiler temporary. With a call between the definition and the use (U3, U7, U8) or with the extra use at the
  end (T6) nothing moves.
- Scorecard for this pass: 31 predictions written before compiling, 21 hit, 10 missed (c6 2/6, c7 4/4, c8 3/6,
  c9 4/5, c10 3/5, c11 5/5). The misses in c6, c8 and c10 come from the forwarding effect above, which was not
  known when they were written; the c9 miss (T6) is what ruled out a use-count cost.

**Consequence for the evidence functions.** When our build has every instruction right and only two registers
swapped, our interference graph is the same as retail's, so no change of uses, live ranges or "cost" can be the
fix: only the rank (the order the values are created in) differs. What worked:
- VM.c VMAllocPages (5 -> 0) and fn_80286EAC (6 -> 2): `intr` was `int intr = (u16)__ARGetInterruptStatus()`, an
  uncopied call result (group 1, always on top, deaf to declaration order). Declaring it `u16 intr` and assigning
  the call directly makes it a converted value, i.e. an ordinary group 3 local, and declaration order then puts
  it below `level`. The retail `cmpwi` needs `(int)intr == 0`. So: **a call result stored in a narrower local is
  a group 3 local**; try the narrow type whenever a call result is masked right after the call.
- Still open: fn_80286EAC keeps `li r31,0` (the strength-reduced index) after `bl OSDisableInterrupts` where
  retail has it before (explicit second index, `for` forms, comma forms: no change). SAM.cpp SAMReadCallback
  (`block` r29 vs the hoisted `&sRingWrite` r28): 30 more shapes (no `block` local, header pointer local, const,
  parameter reuse, definition after the range check, whole body in one inline, no inline) gave 39 or worse; the
  open question is how a local gets ranked between two hoisted address temporaries.

**"Retail ranks the parameter above a local loaded from it" (opus-1, 2026-12-05).** Parameters are always popped
last (group 4), so when retail has a parameter (or a pointer loaded from one) in a HIGHER callee-saved register than
a function local, the parameter is not really a parameter in the ranking. Three causes, each confirmed by a match:
1. **The parameter only borrows a local's colour.** A parameter that dies early (a `switch (msg)` selector) is
   popped last and takes the first register no overlapping value holds, often the register of a later, non-
   overlapping local. Retail `msg=r30, def=r29` really meant `kind` (a case-block local `(arg >> 24) & 0xFF`)
   ranked above `def`: declaring `int kind;` at function scope between `g` and `def` fixed it (u_80131E58
   ShotgunMsg 69 -> 9). Look at which local reuses the parameter's register, and move that local.
2. **`void*` parameter copied into a typed local declared first** (the known group-3 move): `int
   MineActorTouch(Actor* self, void* p) { Actor* other = (Actor*)p; MineSlot* slot = ...` gives other r31, slot
   r30, self r29 (13 -> 0); same for MineDetonate(void* p). Both are callbacks registered with a context pointer.
3. **A value loaded from the parameter inside one case ranks above the function's locals: the case body is an
   inline**, and the value is that inline's local (group 2). TimedPowerupMsg: `case 0x405: PowerupGive(m, self);`
   with `Actor* other = m->other;` inside the inline gives other r31 above the function's `self` r30, and the
   scan case as `PowerupScan(m)` (own `Actor* other = m->actor;`) pushes the caller's block-local `player` down to
   r25. Inline locals are last-declared-first: `int skin;` before `int part; int model;` gives part/model r30,
   skin r25. Re-declaring the value in the case block or at function scope (5 shapes) never moved it.
Related facts found on the way:
- A **dead `fcmpo` with no branch** after it is the last iteration of a small unrolled loop whose `break` jumps to
  the loop exit: `for (i = 0; i < 2; i++) { ActorLod* l = &info->lod[i]; if (l->part != -1) part = l->part;
  if (dist < (float)l->range) break; }` also gave the per-iteration reload of `other->info` (85 -> 4).
- Float temporaries of an int vector: `Vec3 p; p.x = ipos.x; ...; v.x -= p.x;` ordered f6/f7 like retail where
  three `float px, py, pz` locals in any order did not (4 -> 0).
- A 0x20 "extra" stack object is often a payload that is simply bigger: message 0x415's payload is 0x40 bytes
  (Foam/Fuel SpawnMsg, LaserScope LinkMsg), not a 0x20 Msg400 (MineDetonate frame 0xA0 -> 0xC0). An unused
  local adds no stack space at all.
- Splitting `n = (m < max - n) ? m : max - n;` into `n = max - n; if (m < n) n = m;` keeps both values of n in one
  register (ShotgunMsg 9 -> 0).
- Candidates (same size, a parameter copied to a higher register in retail than ours; scanner
  ~/geist-work/ds/opus-1-tools/rankscan.py, 29 functions on 2026-12-05): ShellCrabEventSimple, CrabAnimEventA/B,
  MirrorObjRegister, GeistA28A4DogFetchRetreat, the u_801A6094 EnterState* family, FshSveUpdatePossession,
  GunSpawnStart8017A698, CreatureSeekUpdate, PlayerDashStart, ActorInitCollection802B8308, ...

## Shared engine types (fable-types, 2026-11-16)
`include/game/` now holds one definition per shared type: `types.h` (Vec3, IVec3, Vec4, Quat, Mtx33, Mtx34, PlaceF,
Placement), `string.h` (Buffer, String), `msg.h` (QueryMsg, QueryResult, MsgResult, Msg400/409/40A/41D/41E),
`effect.h` (EffectObj, EffectType), `actor.h` (world-object Actor, ActorType) and `owner.h` (character Owner, Beh).
151 units include them. New units should include them instead of declaring partial copies. Findings:
- **String/Buffer are 0x14 bytes with the vptr at 0.** Units that declared a smaller String (an empty class, or a
  Buffer with only a virtual destructor) had every later stack slot wrong: fixing only the size improved seven
  functions of u_8006C604, five of u_80208238, SlotOwnerMatches (u_800A6F18) and matched FxListInit (u_800776FC).
- **How a struct is declared changes copies.** `struct IVec3 { int v[3]; }` (Extinguisher, ExtinguisherHitCopy) and
  `struct Vec4 { float v[4]; }` (u_80247EB0, GrenadeUpdate) copy word-wise; the named-member forms in types.h do
  not match there, so these two units keep local types. `Mtx34` as `m[12]` or `m[3][4]` gives the same code.
- **"Actor" is three retail objects** that share only the first 0x3C bytes: the world object (actor.h), the
  character (owner.h, called Actor in ~25 units) and the player/host object (~0x27A0 bytes). A unit must use the
  layout of its own kind; the common prefix is Placement at 0, `handler(msg, data)` at +0x30, handle/id at +0x38.
- **The handle at actor +0x38 is unsigned** (top byte = object kind): `(int)(handle >> 24) == 2` needs the logical
  shift; compare with -1 through `(int)handle`.
- **Per-type pointers are untyped in the shared structs** (`def`, `info`, `data`, `beh.data`): cast at the use
  (`((HazardInfo*)a->info)->size`). The casts do not change code: 19 converted units have byte-identical objects, and
  ThermoBeh/Thermostat have identical code (only their symbol tables changed).
- The owner words at +0x8EC/+0x8F0 are the last two words of the behaviour block at +0x894 (`beh.unk58/unk5C`).
- Tools (local): ~/geist-work/ds/fable-types-tools/ — `ud.py snap|cmp` (per-function diff counts and object hash
  for all units in 3 s), `fields.py NAME` (merged offset table of every local definition of a struct),
  `conv.py` / `sconv.py` (replace local definitions by a header, keep only if no function gets worse).

## Loop step order: counter before the offset means a second induction variable in the source (fable-loop, 2026-11-16)
Retail has for/while loops (entered by a jump to the test) whose latch is `addi rI,rI,1` followed by the offset or
pointer step (`addi rO,rO,8`). A plain `for (i = 0; i < n; i++) a[i]` never gives that: the offset the compiler
makes by strength reduction is always stepped **before** the counter. The rule, measured with toys
(~/geist-work/ds/fable-loop-tools/l1.cpp, l2.cpp; predictions in l1.pred.txt and the head of l2.cpp, 19 of 19 hit):
- **The compiler's own strength-reduced offset is stepped before the counter**, whatever the index expression:
  `a[k]`, `*(T*)(base + k * 4)`, `k << 2`, `k * sizeof(T)`, an `int off = k * 4` local in the body, an inline
  accessor `At(v, k)`, a template `operator[]`, signed or unsigned, in an inline or not (l1 A/C/F/G, l2 all 7).
- **Two induction variables written in the source keep the source order of their updates**: `k++, off += 4` gives
  counter first, `off += 4, k++` (or `off += 4;` as the last body statement before the for step) gives offset first
  (l1 B/B2/H/I). A second index (`i++, j++` with `a[j]`) also keeps the order (l1 E/E2), but its derived offset is a
  compiler temporary, which ranks below the named locals.
- So retail's order means the source had an explicit second variable stepped after the counter, usually a byte
  offset added to a base that is reloaded every iteration: `for (k = 0, off = 0; k < v->bytes >> 2; k++, off += 4)
  { T* p = *(T**)(v->data + off); ... }`.
- Registers: inside an inline the two rank like any inline locals (last declared = highest) and the zero
  initialisers merge (`li k,0; mr off,k`, l1 D/D2); in a plain function they are `li`/`li`. Retail's init pair
  therefore tells whether the loop sits in an inline (EffectEmitterInit/Shutdown: li/mr; EffectTablesLoad: li/li).
- The opposite order (offset, counter, pointer: BitsetAllocIndices `addi base,32; addi i,1; addi bits,4`) is a
  derived value (`idx = i * 32`) plus an explicit `i++, bits++`.
Matched with it: Store.c StoreSave/StoreInit (the inline StoreLoadBanner: `u8* dst; int i; int off;`,
`for (dst = icons, i = 1, off = 8; ...; i++, off += 8)`, `tex = *(TPLHeader**)((u8*)pal->descriptorArray + off)`;
this also gives retail's dst=r27/i=r28/off=r29), EffectEmitterShutdown (inline `EffectKindsCall`), and the loops of
EffectEmitterInit and EffectTablesLoad (78 -> 9). Scanner for the remaining retail sites:
~/geist-work/ds/fable-loop-tools/scan.py (25 for-loops; most are in functions not written yet: fn_8003E1C8,
fn_8004B378, fn_800C9D3C, AnimApply and three neighbours, u_80277600, fn_8029AC60).
Side finds in u_800F73C8: a vector clear is `erase(first, last)` on typed pointers
(`fn(v, first, (last - first) * sizeof(T))` gives `add; subf; srawi; addze; slwi`), and `delete v` on a class with a
virtual destructor in a vptr-only base gives the `lwz r12,0(r3); li r4,1; lwz r12,8(r12)` call.

## Instruction scheduling: argument order at calls (fable-sched, 2026-11-16)
Toys: ~/geist-work/ds/fable-sched-tools/s1-s9.cpp (compile with fable-regrank-tools/tc.py; `first.py SRC N` prints the
N instructions before each function's first call; predictions and results in pred.txt: 52 of 62 hit). Tools there:
`scan2.py TARGET` / `scan3.py` (retail call sites with `li r4` before `addi r3`), `pair.py` (a block before and after
scheduling, probe only), `sim.py` (a first model of the scheduler; reproduces 278 of 292 toy blocks, not finished).
What is established:
- **Without the scheduler the arguments are set up in order** (`addi r3,rA,624` then `li r4,9`); every reversed pair
  in retail is the scheduler's work, not the argument expression. 22 ways of writing the arguments (constant in a
  local, enum, `static const`, inline returning the constant, inline wrappers in both parameter orders, member
  function, casts, comma, pointer in a local) all give addi first (s1, s2).
- **The scheduler works per basic block and keeps an instruction away from the one that produces its operand.** If
  the base register of the `addi` is written in the same block (`mr r30,r3`), the independent `li r4,N` is issued
  first: `mr r30,r3 | li r4,5 | addi r3,r30,624`. Retail has 28 such two-argument sites (scan3.py). Sources:
  - null test on the raw parameter, typed copy afterwards: `if (p == 0) return 0; a = (Actor*)p;` gives
    `cmplwi r3,0 ... bne | mr r30,r3 | li r4,5 | addi r3,r30,624` (s3 A, exactly fn_801CC3A4 and fn_8029E058);
    `Actor* a = (Actor*)p; if (a == 0)` gives `mr. r30,r3` in the test block and addi first.
  - no null test at all: the parameter copy is in the entry block, so the first call of the function is reversed
    (FollowLineCheckActorDist, CrabUpdate; s5 A/C/E/F). Nothing special is needed in the source.
  - an inline whose body starts with `Actor* a = (Actor*)p;` called after the caller's own null test (s6 I/J).
- Ties: `mr r4,rX` is issued before `addi r3,rA,K`, while `li r4,N` stays after it (s1 F, s9 D-F). Two `mr`, or
  `mr r3` + `addi r4`, keep their order.
- **Pass order.** `mr rA,r3` + `cmplwi rA,0` is merged to `mr.` before scheduling (the `mr.` is then hoisted between
  the prologue stores). Copy forwarding (`mr r31,r3 | lwz r30,304(r31)` becoming `lwz r30,304(r3)`) happens after
  scheduling: the load is scheduled as depending on the copy (s3 B, peephole-off probe).
- In the entry block the scheduler mixes the prologue with the body: a free `li r4,N` moves up to just after `mflr`,
  `li rS,K` moves to just after `stw rS`, stores keep their order, and in the epilogue `lwz r0` (feeding `mtlr`)
  comes first (s5). `#pragma peephole off` (probe) also stops this mixing, so it cannot be used to see the
  scheduler's input for entry blocks.
- **Still open: `mr.` in the test block and `lwz rB,304(rA) | li r4,N | addi r3,rA,624` after it** (HostRideBUpdate,
  HostRideTick, CreatureUpdate, NpcSveUpdateActor, fn_801CAA48, BehParamsUpdate, fn_80295634, fn_801DCA38,
  fn_801DD61C, FoeUpdateChase, UpdateActorState). The block is instruction-for-instruction the one of the small state
  callbacks that have addi first (fn_801B9814, fn_802969A8), so something the scheduler saw is no longer visible.
  Facts for the next attempt: all 11 load the actor's pointer at **+0x130** (9 of them) or +0x134 before the call,
  and no retail function with a +0x130 load before the call has addi first; the actor ranks above the loaded pointer
  (it is a typed local, not the parameter); only the first call of the function is affected. Ruled out by toys: every
  argument form above, a second typed local (`o = a`, coalesced before scheduling: s4 A/B/H), inline-made actor or
  behaviour pointer (s6), a sub-struct pointer at +0x130 shared by the load and the condition pointer (s8), the
  constant in a variable set before the test (s9 A-C). A loop counter (`for (c = 9; ...)`) gives `mr r4,r29 | addi r3`
  but keeps the counter register (s9 D-F).
- **A compiler temp initialised on the wrong side of a call is an explicit variable in the source.** VM.c fn_80286EAC:
  retail has `li r29,0 | li r31,0 | bl OSDisableInterrupts`, the strength-reduced `i*2` of `refs[i]` gave
  `li r29,0 | bl | li r31,0` (the scheduler never moves anything across a call). Written as its own variable, set
  before the call and stepped in the loop test, it matches: `i = 0; off = 0; OSDisableInterrupts();
  while (off += 2, i++ <= count) { if (*(s16*)((u8*)refs + off) != 0) continue; ...`, with `off` declared first
  (r31). VM.c is now Matching.
- Tried without effect: SltInit (address of sSlots before sGroups: pointer locals for either table, `sGroups + 1`,
  9 variants in fable-sched-tools/slt_var.py, all 5); GhostGunUpdate message block (31 statement orders and temp
  choices in gg_var.py: 24-27, the committed form stays at 9).

## The tick-function `li r4,N` before `addi r3,rA,624` (opus-hostride, 2026-11-21): mechanism found, source form not found
Cases: HostRideJTick, NpcSveUpdateActor, UpdateActorState (+ HostRideBUpdate, HostRideTick, CreatureUpdate,
BehParamsUpdate, fn_80295634, fn_801DCA38, fn_801DD61C, FoeUpdateChase): `mr. rA,r3` in the entry block, then
`lwz rB,304(rA) | li r4,N | addi r3,rA,624 | bl`. Toys: ~/geist-work/ds/opus-hostride-tools/t1-t26.cpp (`first.py SRC N`
prints the N instructions before each first call; `probe.py SRC N "pragma"` is probe-only). `scanboth.py` lists every
retail site of this block shape: all 11 li-first sites are the big tick functions (3+ saved registers); the 11
addi-first ones are small state callbacks or other shapes.
What is established:
- **The scheduler runs before register coloring.** `h1 = g1+1; h2 = g2+2; h3 = g3+3;` gets r5/r4/r3 with scheduling and
  r3/r3/r3 with `#pragma scheduling off` (probe), so it sees virtual registers; a copy that coloring later coalesces
  away is still an instruction to the scheduler. The pass list in mwcceppc.exe confirms the order: INITIAL CODE,
  BEFORE SCHEDULING, AFTER INSTRUCTION SCHEDULING, PEEPHOLE FORWARD, REGISTER COLORING, VALUE NUMBERING (POST
  COLORING), prologue/epilogue, PEEPHOLE, FINAL CODE AFTER INSTRUCTION SCHEDULING.
- **The scheduler never puts an independent `li r4,N` before `addi r3,rA,K`**, but it does move `mr r4,rX` ahead of
  it (t16 C: `addi | mr r4,r29` with scheduling off, `mr r4,r29 | addi` with it on).
- **The retail order appears exactly when the constant comes from its own statement.** `b = a->beh; c = 10;
  if (HasCondition(a->st, c) ...` gives `lwz r30,304(r31) | li r4,10 | addi r3,r31,624` under
  `#pragma optimization_level 1` (probe), even with scheduling off: the `c = 10` instruction comes first and `c`
  is coalesced into r4. At -O4 the constant is folded into the call and the order goes back to addi first. O1 is not
  the answer either: the rest of HostRideJTick then differs (an extra `lwz r0,0(r30)`, other moves).
- Loops keep the constant in a register (`for/do (c = 10; ...)` gives `li r29,10 | mr r4,r29 | addi`), but they keep
  the loop as well, and retail has no back edge.
- Ruled out at -O4 (all addi first, or other code): the constant in a local (before or after the test, `c += 0`,
  `register`, `u8`/`short`/`long long`, reached through `int*`, set through an `int&` inline, two equal assignments
  (gives a branch), `x ? 10 : 10`, an inline with two returns, a one-element array, a union, a struct with a
  constructor, an inline returning a struct, a template argument, a default argument, a `const int&` parameter (loads
  from .rodata), `static const` scalar/array/struct (loads)); the actor through a copy (`o = a` at O1 too, `for (o =
  a;;)`, a reassigned copy, a reference local, `Actor* const`, `if ((a = ...) == 0)`, `owner ? ... : 0`, an
  inline cast), the whole body or the check in an inline (constants as parameters, null test inside or outside), a
  null-checking condition accessor, member calls (`a->st.Has(10)`, static member, `Cond&` parameter, base class at
  +0x270, `a->Has(10)` forwarding), callee parameter types, the load before the test, a second parameter, `goto`,
  `switch (0)`, the full HostRideJTick body with a constant local, and the optimizer pragmas as probes
  (opt_propagation, opt_common_subs, global_optimizer, opt_lifetimes, opt_dead_code, scheduling 601/604/750).
- So the retail IR had an extra instruction in that block (most likely `li vC,N` + `mr r4,vC` with vC coalesced into
  r4) that no ordinary -O4 source form found so far produces. Next ideas: decompile Scheduler.c's priority function in
  mwcceppc.exe; a constant the backend's global optimizer creates late (strings in the exe: CONSTANT PROPAGATION 2,
  ARRAY => REGISTER TRANSFORM, VALUE NUMBERING 2/3 run after the front end).

## Entry-block order: params copied before the first `obj->data` load means the field is `int` (sonnet-3, 2026-11-26)
Effect message handlers `fn(EffectObj* obj, int msg, ...)` whose retail entry block is `mr r30,r3 | mr r31,r4 | lwz
r29,8(r3)` (the parameter copies scheduled BEFORE the load of `obj->data`) while ours loads first and copies after:
the struct field that is later compared with/passed the handle (`g->arg`, the holder's handle at 0x1C) is `int`, not
`u32`. With `u32` CW emits `lwz` first; with `int` the copies move up and the rest of the function is unchanged.
Tests of the top byte then read `((g->arg >> 24) & 0xFF) == 2` (the `(int)(g->arg >> 24)` form needs the u32).
Evidence: u_800E2414 AUG (26fb426, Aug::arg), u_801E65F0 Sniper (b874ffc, Sniper::arg, 7 diffs -> 0), the same
effect reproduced on GunWithGrenadeMsg. Look for it whenever a near-match differs only in the first 3-5 instructions.

## Function order: a struct assignment makes CW emit the function out of source order (2026-11-15 .. 11-26)
A function that contains a struct assignment (`b->start = v;` of a Vec3/IVec3) is held back by CW: it is emitted after
the following functions (at the end of .text when nothing intervenes; with inline definitions after it, the held
functions come out in reverse at the next inline definition, see u_801D8FD4's header). Field-by-field copies
(`b->start.x = v->x; ...`) generate the same instructions and keep source order. So if a unit's functions all match
but sit in the wrong order (objdiff shows them shifted, report fuzzy < 100 only through relocations), look for a
struct assignment in the function that came out late and copy member-wise.
Evidence: u_80116B28 (IVec3, 2026-11-15), u_801D8FD4 (fn_801D9114 after SpawnAttach; fn_801D8FD4 copies v
member-wise), u_801E092C Lightning (0c10d12: Update emitted last with `b->start = ...pos`, in order with field copies).
Related (2026-11-26, u_80184F70 fn_80184F74 / u_80180868 fn_80180968): when retail's parameter copies come first
and loads through a read-only parameter are hoisted above stores into a local message block, declare that
parameter `const T*` (extern "C" callbacks can take typed parameters without a mangling change; the descriptor's
function-pointer type follows). In BarrierActorUpdate (u_801E14E8) the same entry-block order came from passing the
original `Actor*` parameter to ActorUpdate instead of the casted copy.

## Emission order and scheduling findings from the BufferArray units (sonnet-3, 2026-11-27 .. 11-28)
- **Loop-invariant end pointer**: CW hoists `p != arr->End()` out of a loop condition when the loop body only calls on
  its exit paths (return right after the call). The hoisted end is created late, so it gets a different volatile
  register than an explicit `T* end = arr->End();` local: when retail's outer end and inner end registers come out
  swapped, write the End() call in the condition (u_8029B070 fn_8029B070/B218/B3B0). Loops that store through the
  walker (fn_8029B85C) are not hoisted: there retail re-reads End() every iteration.
- **Walker before counters**: `Entry12* e = list.Begin(); Entry12* best = 0; int count = 0;` gives the walker the
  lower volatile register; declaration order of the walker vs. the counters decides it (u_8029B070).
- **An inline-looking call that stays a call**: a small function (`Buffer::TextEnd`, 0x8029BC3C) called from an inline
  is not inlined when its definition comes after the caller in the file; it is emitted at its definition, among the
  file's own functions. A template member defined in the .cpp is instead emitted with the template instances.
- **Delete through the base type**: `delete arr;` of a BufferArray<T>* emits the array's inline destructor right after
  that function; `delete (Buffer*)arr;` (same virtual call) leaves it for the template block at the end of the file
  (u_80185A9C, u_8029B070 fn_8029B7D0).
- **Locals with an implicit destructor pull it**: a local struct holding a BufferArray (u_8029B070's Slot) makes CW emit
  the struct's implicit dtor (weak, unreferenced) and the member array's dtor right after the function. A
  user-declared `~Slot() {}` or `Slot() {}` does not change this; an extern "C" { } block around the functions does
  not defer it either. Still open: retail has the Entry12 array dtor in the end block, not after fn_8029B560.
- **Template block order is sensitive to every use**: removing one local or one copy changes the order of the
  BufferConstruct/BufferDestroy instances and of the copy constructor relative to the vtable methods; moving the copy
  constructor's declaration in the class or the range-loop templates' definitions does not.
- **Copy constructors read the source before the vptr store** in retail (String(const String&) 0x8028C46C,
  BufferArray<Entry12>(const&) 0x8029BEBC); ordinary bodies (also through a const local pointer) give the store first.
  Explained (2026-11-28, next section): a GC/2.0 trait, not a source form.
- **Float argument after the int arguments**: in `ParticleStepPlain(dt, buf, 0x24, min(n, 0x40))` retail sets f1 after
  the conditional; an inline min helper gets r3/r4 before the branch (24 -> 20 diffs), f1 is still early.

## Copy-constructor vptr order and the template block order (opus-ctor1, 2026-11-28)
Toy programs (cflags_game, GC/1.3.2 unless noted; sources in ~/geist-work/ds/opus-ctor1-tools/s, tools tc.py/gen.py/uc.py).

**1. Loads hoisted above the vptr store are the GC/2.0 const-pointer trait.** In a constructor CW 1.3.2 emits, in this
order: base constructor call, vptr store, member initialisers, body. Member-initialiser lists, explicit `: Base()`,
an inline helper doing the work, a pointer instead of a reference, const vs non-const: the vptr store stays first.
The scheduler never moves a load above an earlier store through a different base register: `void f(S* d, const S* s)
{ d->vp = &vt; g(s->len * 3); }` keeps `stw` first on 1.3.2 (also 1.3, 1.3.2r, 1.2.5n); GC/2.0, 2.0p1 and 2.5 put
`lwz r0,8(r4)` first, but only when `s` is const (a non-const `S*` keeps the order). So retail's
`bl Buffer(); lwz r0,8(src); ... stw vptr` cannot come from 1.3.2 source. Evidence on the real files (scratch only):
u_8029B070 on GC/2.0 is 23/23 exact (the copy constructor 10 -> 0, every other function unchanged; 2.0p1 breaks 4 other
functions); u_8028A8D4's String(const String&) is 6 -> 0 on 2.0 with all other counts unchanged. Not switched: per-file
GC/2.0 is the user's decision (STATUS G4).

**2. Where CW emits implicit, inline and template functions** (all compilers 1.2.5n .. 3.0a5 behave the same):
- Constructing or destroying an object whose class has a member (or is itself a template class) with a template
  destructor (a local, `new S`, `new S(*p)`, placement new, a temporary) makes CW emit that destructor, and the
  containing class's implicit destructor when a local is destroyed, **right after the function being compiled**
  (`f1 ~S ~A<E> f2`). User-declared inline ctors/dtors, `S` as a template, extern "C" blocks or an earlier use of the
  vtable do not change this. Only a destructor defined out of class after the function moves it to the end, but then
  it is called instead of inlined.
- Inline template members that were inlined but are also needed out of line (a qualified `p->A<E>::~A()` or a
  vtable entry) and inline virtuals of ordinary classes (Buffer::GetSpan) come first in the end block, newest first.
- End block: class-template instances newest first by the first mention of the specialisation (even `A<E>* p;`);
  within an instance the constructors first (wherever declared or defined), then the other members in declaration
  order (request order does not matter); then the function templates grouped per template in reverse definition
  order (BufferDestroy is defined before BufferConstruct, so the BufferConstruct instances come first); inside a group
  newest first by the first reference in compiled code (a direct call in a file function counts; otherwise the member
  that calls it when compiled in the end block).
- Functions defined as `extern "C" void f() { ... }` (linkage on the definition) whose body needs a generated
  function (a class local, `new` of a template class, a struct assignment) are held back and emitted after the next
  C++ function definition (an unused inline one counts) or, if none follows, after the last function, in reverse
  order, each followed by its own immediate instantiations. The declaration-then-definition form
  (`extern "C" void f(); void f() { ... }`) never holds. This is the mechanism behind the "struct assignment" rule
  above (u_801E092C's Update was defined extern "C" on the definition).
**Retail u_8029B070 contradicts these rules in three places**, so its source differs in a way not found yet:
~BufferArray<Entry12> comes after TextEnd although fn_8029B560 constructs and destroys Slot locals (retail inlines both,
so they exist); the copy constructor comes after GetAlignment<Entry12> although constructors lead their instance; and
BufferConstruct/Destroy<Slot> precede the Entry12 ones, which would need the Entry12 instances referenced before
Commit<Slot>/Append<Slot> are compiled. u_8008DCDC has the first shape too (fn_800938C4's placement-new of
AnimRecSet emits ~BufferArray<AnimItem> after it; retail has it after the last function, fn_80093990). Both
retail files put the array destructor right after the last file function, where a deadstripped weak function
(the implicit ~Slot) followed by its immediate destructor would sit, but no source form here reproduces that.

## Random numbers, arguments and pointers (p94, 2026-12-25)
- `(float)rand() / 32767.0f` written in place numbers the FP registers differently from an inline `RandUnit()` returning it. When a near miss with `rand` differs only in
  FPRs or constant load order, use the inline (fn_8018B3B0, RideEnterIntactType, HydraEnterBehaviourState3, HandleItemStatusEvent, HandleItemDropEvent).
- A conditional or `Min(...)` retail computes just before a call may stand in the argument list: a named local gave other callee-saved registers (fn_8018B3B0).
- A vertex inline that takes the colour bytes by pointer instead of the whole object gave retail's registers (fn_801E62BC).
- `int* box = o->box;` used for the stores and as call argument changes the order the arguments are set up (fn_802D1640, fn_800B969C).
- Judge an argument list with the unit's asm helpers in place, not their C stand-ins: with the C square root every list of HazardTrackTarget gave the same code, with the asm the
  typed pointers gave 23 and untyped or integer parameters copied to a typed local 0. Compile the alternatives too: 0 diffs with one list does not exclude another.

## Raw `void*` parameters, handler inlines and prototypes (p99, 2026-12-25)
- **`li r4,N` before `addi r3,rA,off` is solved** (see the opus-hostride section): the function takes `void* owner`, tests the RAW
  parameter (`if (owner == 0) return 0;`), then `T* a = (T*)owner;`, and one later call still gets the raw `owner`. It also fixes the
  callee-saved numbering (parameter ranked last). Which call takes the raw pointer matters: the first call after the copy can keep two registers.
- **Message handlers**: a `switch` whose cases are inlines that read the actor from the data again. Stack order tells the nesting: locals of
  the function body lie highest, then the inlined cases, the later ones lower; a second inline level lies lowest.
- Prototypes the asm proves: `fn_80037EC0` takes `u8 r, g, b, a`; the floats come LAST in fn_8003F15C, fn_800BB218, Fn800F7F5C, fn_802C2AEC, fn_801ED8CC
  (moves the constant loads); fn_800C99E8 has a sixth, float argument; `rand` must return `int` (a u32 loses the xoris).
- Draw-message tint: `int* draw = &m->arg10; Skin* tint = (Skin*)draw; if (...) tint = SkinBlendTint(...);` (RicoDraw, FoeDraw).
- In an inline, `int r;` declared before the actor/behaviour locals and assigned from the call later fixes the r/actor ranking (TurretMoved).
- `dx = (float)pos; dx -= p;` gives fsubs pairs in one register; `x / 2.0f` and `0.5f * x` differ in operand order; `Min`/`Max`/`Clamp01` are ternary inlines.
- `pos` changed through an inline `VecAdd(Vec3&, const Vec3&)` is reloaded afterwards; written in place it is not.
- A constant stack shift with equal code is a trailing unused word in a message or description struct.
- 0x407 hit messages are filled in one field order in every unit (source, owner, kind, damage, force, velocity, position, ...); a wrong order costs 100+ diffs.

## Const pointers, hoisting and value sharing (p106, 2026-12-25)
- **Loads that retail moves above the stores into a local message or vector** come from a `const T*` (a const parameter, or a cast from `const void*`): GC/1.3.2 only
  lifts loads over stores through a const pointer (CamRailUpdate, the projectile updates of u_80181644).
- **Raw `void*` or typed parameter**: `T* o = (T*)owner;` puts the `mr` after the first load (fn_800CDD10), a typed parameter puts it before (fn_80182BB0).
- **Loop hoisting is one level deep**: an inline search that takes the owner (`o->known->Begin()` in the loop) reloads the list fields every turn, one that takes the list does not
  (fn_800CEEC8, fn_800CF064).
- **Mixed access stops sharing**: a local Vec3 read partly through an inline's pointer and partly by name is loaded twice. Use inlines for all of its reads, or for none (fn_800CDD10:
  VecSub, VecIsZero and VecCopy on the same vector).
- A struct copy `a = b;` loads the words again; copied member by member the values stay in registers.
- `i * sizeof(T)` (unsigned) as index ranks the strength-reduced offset below the named locals (fn_800C9D3C); `MaxI(count - 1, 0)` as inline gives srawi/andc on its own copy.
- The last element of a pointer/length buffer as `End() - 1` gives `addi rX,len,-size; add rX,base,rX`.
- Stack slots: locals of the function scope lie from the top down in declaration order, so the slot addresses give the order (fn_800CDD10 382 -> 29 with int instead of u32 for a -1 test).

## Branch layout, late constants and variable ranks (p107, 2026-12-25)
- **`beq X; b END; X:` (a branch over a branch)** is the LAST term of an `a || b` whose body is only `return`/`break`: `if (home == 0 || (beh->flags & 1) != 0) return;`. Two separate ifs give
  a plain `bne END` (TurretAimUpdate; fn_800F6D54 has the same shape).
- **`beq THEN; ..; beq THEN; b BODY`**: the reply is `void* msg[8]` and the taken branch starts with `src = (T*)msg[0];`. The cast is a copy that only colouring removes, so the branch is not
  empty when branches are laid out (EnemyCopyState). A candidate for OverlayTick.
- **`x / 2.0f` is not `x * 0.5f`**: the division becomes a multiplication late, so the operand order is `x * c` and the constant ranks differently (RepelPush, GhostShotDrawSprite).
- Float ranks: a clamp or sign written as if/else into a named result ranks after the named single-assignment locals; the ternary form ranks before them (TurretAimUpdate).
- A parameter changed in place (`lift = scale * (..lift..)`) keeps its saved register; a new local gets another one (RepelPush).
- Reading ALL uses of an address-taken field through one pointer local avoids a second address temp (ScannableRailMove).
- An inline that takes the converted value as its argument (`SqrtF(double)`) frees the conversion's stack slot for the next one (HazardZoneNodeCheck).
- An unrolled loop with its own loop-scoped counter gives `li rX,0` instead of a copy of a shared counter's zero (fn_800CA1B0).
- Copying a vector to an IVec3 local, `-=` in place and then converting reverses the volatile temp order of `to - from` (fn_801AE50C).
- `mr r29,r3` before the other parameter moves means a typed pointer parameter; `T* self = (T*)owner` puts it after them.

## Callee types, inlines, loops and file boundaries (p110, 2026-12-26)
- An ignored result still counts: a callee that really returns int shifts the scheduling window. Check the callee's definition first. u8 parameters: no `& 0xFF` at the call.
- **Constants loaded into saved registers in front of straight-line code with calls** mean a one-pass counted loop (`for (n = 0; n < 1; n++)`), not do/while(0) (GhostShotUpdateAll).
  Members at fixed offsets with one constant loaded first: a small loop, fully unrolled (BossSetupHit).
- A value with 18 or more neighbours is coloured first; one more live parameter can decide it (HazardMsgHandler's fourth parameter).
- A callback taking `void*` with `T* o = (T*)self;`: the cast local ranks above the parameters, and below the other locals when declared last (ShellCrabUpdate, fn_800CCFE8).
- Values ranked like the caller's named locals mean the block is written in place, not an inline. A message case that is an inline gives single copies of call results (BossMsgHandler).
- A second load of the same member pointer in the middle of a function points to a separate inline (ShellEmittersUpdate).
- Coordinates never on the stack are int scalars, or a Vec3 whose address is never taken; such members rank below the named scalars (fn_800CADE0).
- `r = f(expr with r)` makes a temp copy; `v = expr; r = f(v);` stores straight into r. An operand named before a test is loaded before the branch.
- `!(s == A || s == A + 1)` folds into one unsigned range test; `!= && !=` does not.
- extern "C" functions: the int/float parameter interleaving decides the load order at the callers; the store order in the body shows it (fn_802D1640).
- Pool order: a constant assigned to a local is pooled before the constant of the test in front of it. extern "C" functions defined without an earlier declaration get their constants late.
- **Zero blocks after a file's .data** are duplicate weak vtables: the linker keeps the first copy and leaves the later ones as zeros. For String write `inline int String::GetSpan() { return 1; }`
  after the includes (u_80294548). Same block at 803C4C8C (u_802BB1F4), 8039EC2C (u_80142E88), 803C44D0.
- File boundaries: a constant repeated in .sdata2, a second string pool, template functions at the end of a block, an 8-byte pad.
- C stand-ins for VecNormalize/FastSqrt hide the real state: measure with the shared asm helper, then put the stand-in back before committing.

## Vec3 inlines, stack slots and file evidence (p114, 2026-12-26)
- **`Vec3*` against `const Vec3*` in a small inline**: with a plain `Vec3*` the argument is substituted and members stay in registers across the inline; `const Vec3*` makes a pointer copy and the
  members are loaded again (VecIsZero in fn_800EF334, SwarmUpdate, fn_800CDD10).
- A `Vec3* out` parameter passed on to an inline that needs its address keeps its own stack slot (`stw r3,8(r1)` at entry): the parameter replaces the inline's `dst` (PerturbDirectionRandom).
- Stack slots: function-scope locals lie top-down in declaration order, inline locals ascend. The gaps give message sizes and show when a "separate local" is a field of the message (fn_800EFF88).
- The same null test twice around a block means that block is an inline (KeyPickup). A case body written as an inline also fixes ranks.
- An id read before a `!= -1` test means an inline sender that takes the id as a parameter.
- Two `return 0;` in nested ifs give a duplicated `li r,0`.
- A value ranked ahead of the locals of the inline behind it is a local of an EARLIER inline (`1 - t` in TweenApply: the lerp is an inline).
- `to - from` on a Vec3 converted from ints: convert into the Vec3, then subtract in place (fn_801B3DE8). Converted coordinates that retail holds in registers across a store are named before that store.
- `RandUnit() - 0.5f` belongs at the call site, not in a wrapper that returns the difference.
- Pool position: a small const array sits in .sdata2 where it is defined, a plain `static const float` where it is used. An unused division by a constant leaves nothing in the pool.
- Two files are one when they share a .sbss slot and a string pool (u_80125B38 + u_80125DE4). An extern "C" on the definition changes the order in which functions are emitted (u_801C02FC).
- Float abs as an inline with an asm body: approved 2026-12-26 (include/game/fabs.h), only in units that are then matched and linked.

## Constant pools, reused variables and helper forms (p116, 2026-12-26)
- **Constants at the head of a pool that no function uses there** can come from an ordinary (non-`inline`) function that the compiler inlined by itself into its callers. Its own copy is stripped at link
  time, but its constants stay in .sdata2 at the place of its definition. An `inline` function pools its constants only where it is inlined. So first try dropping the word `inline` from an
  existing helper that uses exactly these constants, or moving it to that place (u_80237690, u_80248FC8, u_801B8FC0). Nothing is invented.
- **A value worked out over several statements in one reused variable is not folded into its use**; a new variable with one use is. The pool order shows how the statements were split
  (HermitSpitAmmoFire: 7800, 3800, 1, 4 = first the fraction, then the angle).
- A named local for part of an expression (`float angle = FAbs(z) + FAbs(x);`) moves the temporaries of that part in front (fn_802D3090).
- With FAbs, zero tests read x, y, z in source order. The z, y, x order was only needed by the `__fabsf` stand-ins.
- Clamp to +-limit: ClampMotion (`float lo = -limit;`) keeps -limit in the register of the result (BossRefreshStates).
- A `void*` field: `void* p = o->field; if (p != 0) { T* t = (T*)p; ... }` gives one null test and a late `mr r31,r4` (fn_802D35B8, RailFireloopDestroy).
- `for (i = 0, p = table; i < N; i++, p++)`: a named walker ranks by its declaration; an indexed one is a temporary and ranks above the locals (fn_80234FC8).
- Stores to different named globals do not alias, so the scheduler moves them past each other; the source order of the calls between them decides (TweenMsg).
- `for (word = 0; word < 1; word++)` around a 32-bit loop gives an index `word * 32 + bit` with two induction variables (fn_802376BC).
- Stack slots of int-to-float conversions are handed out in source order: a conversion whose slot lies next to an earlier one stands next to it in the source, even when its code comes much later
  (fn_802D02EC: both weights before the colours, 140 -> 18).
