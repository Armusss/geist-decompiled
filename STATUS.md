# STATUS

Current page, as of 2026-12-04. Everything here is distilled from the old STATUS.md, now `STATUS-archive.md`
(history up to 2026-12-04, newest section first). Read the archive only to look up a specific unit or date; this
page is enough to start work. Paths under `~/geist-work/...` are the maintainer's private scripts and notes. Their
public equivalents are in `tools/matching/`. "Ghidra pseudocode" means the maintainer's local study copy, never published.


**2026-12-24: every game function has C source.** Only four compiler-generated functions have none (fn_8009D5E4, fn_80150018 =
__sinit_u_80142E88_cpp, fn_8017D714, Actor62InitPathScale). The 33 drafts that lacked part of the original's logic were completed.

## 1. Current state

- Totals at main 1c7a2c8 (2026-12-04): 4,384 game functions matched (of 7,123), 151 fully matched files, 167 partly
  matched. Libraries 203/203. The DOL is byte-identical: SHA-1 6612f52ce6c50bb831ffddd5264b22973304f288.
- Every game unit has C source (since 2026-11-02). Library status: all 203 library files Matching since
  the 2026-11-15 Opus round; the old fflush and gdev_cc_read leftovers are matched.
- Merging (Lead): `sh ~/geist-work/ds/lead/lead_merge.sh NAME "title"` = premerge review (flips, compiler/flag
  changes, non-placeholder renames, banned patterns) + asm_guard + full audit + push + worktree reset.
- Agents: Agent A (Opus, ~/geist-work/ds/opus-1) splits/architects large units and handles compiler questions and
  stuck shapes; recipe work (twin ports, m2c drafts, data extraction, permuter queue, mechanical sweeps) goes to
  Sonnet agents (~/geist-work/ds/sonnet-3) (user, 2026-11-29). Small tasks (~2 h) per agent. DeepSeek retired 2026-10-27.
- Every brief: ~/geist-work/ds/fullmatch.task.md (rules + "How to start a unit") and architect.task.md.

### Where the tools and notes are
- `docs/toolkit.md`: the shared matching toolkit in `tools/matching/` (`mdiff.py`, `udiff.py`, `variants.py` variant
  runner, `audit.sh`, `linked.py`, `scan_fakes.sh`). Safe by default, compiles copies in `build/scratch/`.
- `docs/permuter.md`: decomp-permuter (local mode only) as a search aid for register/scheduling-only near-misses.
- `docs/dataext.md`: `tools/matching/dataext.py`, retail data to C declarations, for units whose functions all match
  but whose data must be in source before the flip.
- `docs/matching-tricks.md`: every source-shape pattern learned (register ranking rules, name-hash idiom, loop step
  order, scheduling rules, `li r4,N` before `addi r3,rA,624`, etc.).
- Also: `docs/asm-normalize.md` (VecNormalize/FastSqrt investigation), `docs/boundary-scan.md` (59 units, 144 cuts left,
  from `tools/boundary_scan.py`), `tools/compiler_fingerprint.py` (pre-stwu load scan).
- Tools added 2026-11-29: tools/matching/unit.py (one-command unit summary), m2c.sh (C drafts via m2c at
  ~/geist-work/tools/m2c), twins.py, variants.py, declperm.py, order.py, cmpcc.py, dolread.py, fdiff.py, fnasm.py,
  linkcheck.py, dataext.py, permuter/ (pick.py ranks own-body near-misses). The 2026-11-22 pause plan and the
  2026-11-18..20 boundary moves are done (see archive).
- Next (2026-12-04): finish the ~160 remaining twin ports (Sonnet), architect the least-matched units (rank with
  report.json), m2c-draft undrafted functions, permuter on own-body near-misses, flip units whose functions all match.

## 2. Standing rules (user rules and approved exceptions, one line each)

Compiler and flags (G4):
- 2026-10-13: the original main.dol is never changed. A compiler or flag set is never chosen just because it makes a
  function line up; each file uses the compiler its retail code shows (rule G4, approved by the user).
- 2026-10-13: game code defaults to GC/1.3.2 (configure.py game block, `cflags_game`: `-lang=c++ -O4,p -inline auto
  -fp_contract on -use_lmw_stmw on`, string pooling, `-i include/libc`). `-inline auto` stays global; use
  `#pragma auto_inline off` per file only on evidence, or scoped off/on around one definition (user-approved 2026-12-10) (e.g. DataStream.cpp, u_80022B10, u_8026A37C, AppMain, ModInfo).
- 2026-12-12 (user): a new one-use inline helper is allowed when retail shows inlined-helper evidence (repeated null
  check, inline-local zero copy), cited in a comment; never for register order alone. Earlier one-offs: fn_80127D80
  KeysShow/KeyLinksShow, u_80127D80 BotSet (function order), u_80180868 per-element scale.
- 2026-10-13: a file may use `mw_version="GC/2.0"` only if (a) its retail code has a fingerprint 1.3.2 cannot make (today:
  loads scheduled before `stwu r1`, via `tools/compiler_fingerprint.py`) and (b) GC/2.0 then matches the whole
  file. Record evidence per file. Never 2.0 for a file that matches on 1.3.2 or for a merely hard function. New
  fingerprints need a control test. Game code on GC/2.6 stays ruled out.
- 2026-11-15 correction: 2.0 hoists loads before `stwu` only through pointer-to-const (`const T*`, `const T&`,
  `const void*`); non-const, `__restrict` and `void*` keep stwu first. 1.3.2/1.3.2r/1.2.5n never do. A pre-stwu load is
  necessary evidence, not sufficient (helper-a, 2026-10-14: u_800E0CB8 branches early and stays 1.3.2 until it was
  approved on 2026-11-15 with const pointers).
- Units on GC/2.0 (all with user approval): u_8012071C (qsort comparators); u_800E0CB8, u_800D32E8, u_8009DE94,
  u_8016D170, u_8016D6BC (2026-11-15; u_8016D170/u_8016D6BC are splits of u_8016C244 + Msx); u_801D8FD4 and
  u_801D4738 (2026-11-22; u_801D4738 not yet fully matched); u_8008DCDC (2026-12-24: fn_80092E88
  with a const AnimEntry* is 0 diffs on 2.0 and 9, the pre-stwu loads, on 1.3.2; the other 66 functions are the same on both); u_8029B070 (23/23, copy-ctor vptr order) and
  u_8028A8D4 (String copy ctor 6->0) (2026-11-28, "nothing else changes").
- Units on GC/2.6 (library code, not game code): MSL C, Runtime, TRK, MusyX, zlib, Gecko_ExceptionPPC (2026-10-14:
  per-file `-str nopool`, `-RTTI on`, `extab_padding=[0x02,0x55]`; local std::exception header), and all 17 ODE
  units (2026-11-28, no unit worse; ODE rotation/odemath/colliders/collision_util/quickstep had been approved on
  GC/2.0 on 2026-11-27, superseded by the 2026-11-28 all-ODE GC/2.6 move; the original does not restate each
  file's compiler after that).
- Units with extra flags: `-inline deferred` (reverse function order) on ODE matrix.cpp, memory.cpp, misc.cpp,
  obstack.cpp (2026-11-15) and, approved 2026-11-27, collision_space.cpp (u_8026C200), collision_kernel.cpp
  (u_8026A37C), collision_std (u_8026D428), joint.cpp (u_80273650), collision_util (u_8027243C), quickstep
  (u_80279558), kept only where the unit matches at least as well. SDK/MSL/zlib libraries already use it
  (`-inline auto,deferred`). Audio.c uses `cflags_game_c` (`-lang=c`) (2026-10-18).
- 2026-10-14: genuine `.c` game files stay compiled as C++ until a file shows code only C can produce; then that
  file switches to C. Audio.c is the one C file (unprototyped 3-vs-4-argument call to fn_80084540); its shared callees
  have C linkage. Store.c stays C++ (checked 2026-10-20).
- 2026-11-28: `-sym on` (per file): NOT YET. Bring back only when a unit would fully match with it.

Asm and code authenticity:
- 2026-11-15: the FastSqrt asm block (`lfs; ps_rsqrte; ps_res; stfs`) may be used (u_80230504 ExtraTrailApply) ONLY if
  the whole unit then matches byte for byte (flip + AUDIT OK); otherwise C only.
- 2026-11-17: the VecNormalize helper (`include/game/vecnorm.h`, docs/asm-normalize.md) is approved on the same
  condition: use verbatim, keep only in a unit that then fully matches. 2026-11-21: the second helper
  VecNormalizeLen0 (len=0 in the zero branch, len kept in a register), same condition.
- Asm only for hardware operations: an asm normalize in HermitSpitAmmoFire was rejected (opus-full-B9, 2026-11-15).
  Cube's four byte-swap functions are hand-written asm in retail (lwbrx/lhbrx), kept as asm pending Lead/user review
  (2026-11-02). 2026-12-14 p30: __lwbrx/__lhbrx built-ins tried first, C cannot give the 16-byte spill frame; the
  asm now spells the prologue out (cmplwi between stwu and the spills, `bne-`) and all four match.
- asm_guard (merge script): asm/vecnorm only in Matching units; no `lbl+offset`, no `&lbl_X[N]`, no lbl_ names
  missing from symbols.txt (2026-11-22/25).
- No fake patterns: fake `.sdata2` float externs became literals (~600), `lbl+offset` string tricks became real
  strings, hand-built string blobs and mangled-name calls are rejected (ds-2, 2026-10-18; sonnet round, 2026-11-14).
  `tools/matching/scan_fakes.sh` scans for them; the remaining `&lbl_X[N]` pool uses are on the cleanup list above.
- 2026-11-21: invented code is rejected. The dead-stripped pool helper for u_8013A3D4 (body unknown) was REJECTED; same
  for u_800F9458 (2026-11-26). 2026-11-27 (user): guessing unknown source values for
  code that really exists in the binary (e.g. case values of a real branch, bytes match) is fine; inventing code that
  was never in the game is not. Where no real class name exists, use a descriptive name marked as a guess in a comment (2026-11-21).
- Dropped (linker-stripped) code is restored in source only for public libraries: real ODE 0.5 functions (dRandReal,
  dRealloc, dLDLTRemove, ...) whose literals come first in the pools (2026-11-15). ODE 0.5 reference source at
  ~/geist-work/ref/ode-0.5 (read-only, download user-approved 2026-11-28). Other reference clones (pikmin2,
  Prime, zlib/MusyX refs) are read-only: never run scripts from them (helper rules).
- 2026-11-29: no game data in the repo (the font glyph bitmaps, ~11 KB of game art, stay out). Unit stays
  NonMatching unless a build-time asset extraction is added later.
- Borrowed code that workers report goes into the README credits (ODE is BSD/LGPL: credit it).
- A never-changed `orig/` and no editing of `main` from helper worktrees; helpers work only in their own worktree
  and branch (helper rules, to 2026-10-18).

Names, signatures, classes (all kept only if the build stays byte-identical):
- 2026-11-14: signature changes approved and applied (FSHSVEFollowExitState/FSHSVEDetachExitState take Actor*;
  GeomUserTest + GeomDefaultTest take (Geom*, Geom*, float*); BatsqueekRunModeHook04 (Player*, int)); ClockPageBuffer dtor
  renamed to `__dt__15ClockPageBufferFv`. 2026-10-27: AnimBankGetSetCount takes ints (`__Fiii`), PlayerModelAnimUpdate and
  PlayerSubModelAnimUpdate take (float dt, void*), fn_800913EC is (int handle, float dt, void* out), FSHSVEFollowAbort
  takes Actor*, Actor62Msg gets a 4th arg (`Actor62Msg__FUliPii`).
- 2026-11-15 (opus-names): `force_active: [StatGetDebug__Fiii]` in config.yml (u_8012071C flip), GeomRegisterClass const,
  SAMPlay__FiUll / SAMNop__FsUl / SAMReset__Fi, ChildNodeTreeInit__FP13ChildNodeTreeii, AnimBankUnref/Activate
  `__FUlUl`. PC (const) mangling for FixedToRad/RadToFixed/VecToAngles/Vec3Copy.
- 2026-11-21: all evidence-backed signature/param fixes approved (BarrierActorUpdate/Msg -> Actor*, NpcSveAdvance*State
  `__FP5OwnerPv`, GunTrailEntryInit8017AFA4 + float dt, GfxMarkPlayerLit (u32,int,int,float,float), BitsetAllocIndices
  count/out swap, GunActionMessage optional).
- 2026-11-21: free functions become class virtuals where vtables prove it (ScreenEffect* virtuals, Buffer
  Append/GetAlignment -> BufferOwner, ReturnZero__Fv in vtables, SoundList ~11 members, AnimRecordSize).
- 2026-12-04 (user): renaming functions whose current name is a wrong guess is approved when the code proves what
  they do (descriptive names marked as guesses; byte-identical; reported). E.g. ShotArrayInit/Shutdown -> ExtraListCreate/Destroy.
- 2026-12-04 (user): unreferenced string tables that really are in a unit's retail .rodata (e.g. DbRoom's
  "Never/When Outside the Database/Always" list and 21 material names) may be declared as unused static tables, like sActionNames.
- 2026-11-27/28 ODE renames: SpaceGetNumGeoms -> dSpaceGetGeom(Space*, int); AmmoRefillResetStatics (0x8026A31C) ->
  dCloseODE and collision_kernel.cpp starts there; u_80277600 "SceneNode" accessors -> real dBody names;
  collision_std renames (CapsuleGetParams->dGeomCCylinderGetParams, CapsuleCreate->dCreateCCylinder,
  BoxPointDepth->dGeomBoxPointDepth, BoxGetLengths->dGeomBoxGetLengths, BoxCreate->dCreateBox,
  SphereGetRadius->dGeomSphereGetRadius, SphereCreate->dCreateSphere, RaySphereTest->ray_sphere_helper,
  fn_80271714->dGeomCCylinderPointDepth); dWorldStep__FP7dxWorldf -> dWorldQuickStep; RaySphereTest/CollideSpheres
  mangled names follow ODE argument order; const signatures of colliders change mangled names.
- 2026-11-27: collision_kernel gets real Geom/Space classes (keep Matching).

## 3. Open decisions waiting on the user

Only items the original shows as unanswered. The original does not record answers after 2026-11-29.
- u_8028A8D4 `~ScreenEffectSlot` placement at 0x8028B258: needs `#pragma auto_inline on` around the dtor (rule allows
  only `off`) or a file split at 0x8028B2A0. Bring to the user only once the unit is otherwise 41/41.
- u_800C6E8C: re-test GC/2.0 once more is drafted, then ask (2026-11-22).
- u_8008DCDC: a class name and rename for the
  Buffer-derived record array (vtable lbl_80398608, AnimRecordSize__Fv -> member) (2026-11-20).
- u_8007EE68: the no-game-data rule was kept (2026-11-29); only reopens if a build-time asset extraction is proposed.
- Unanswered in the original (2026-11-15..20 lists, may have been settled implicitly by the 2026-11-21 approvals):
  guessed ModInfo names in u_800265C8 (ModInfoResetCount/HandlersClear/HandlersInit/Load); GunActionMessage
  `__FiP5Actor` -> `__FiPv` (optional); u_8028A77C RotateBytes/ReserveAndCopy parameter types; unproven signatures
  QueuePopEach callback, TextSetOrigin, ClockEmitParticlePage*, TextSetColor; "Actor" names three objects (renaming P5Actor
  symbols, 2026-11-16); fn_8003F15C is declared with the float 4th in u_802B2680/u_802D439C but last in u_80085CDC
  (declarations to reconcile).
- 2026-12-26 (p114): may float abs be an asm inline (`asm { fabs r, x }`), also inside the shared VecNormalize? Seven units wait for it (section 5, p114).
- 2026-12-26 (p114): u_80181644 40.0f as a one-element const array (byte-exact, but the array form is a guess).
- u_8012071C force_active and the SAM renames were listed pending on 2026-11-15 and approved the same day (opus-names).

## 4. Known recurring unsolved shapes

Notes are in `docs/matching-tricks.md` unless a tools path is given.
- Tick-function `li r4,N` before `addi r3,rA,624` (HasCondition call): blocks u_801CA16C, u_8029C0AC, u_802D8C7C,
  HostRideB/HostRide ticks, u_8024E5D0, BehParamsUpdate, CreatureUpdate, NpcSveUpdateActor, fn_801CAA48, fn_80295634,
  fn_8004C9C8, CrabUpdate (scheduler runs before coloring; `#pragma scheduling off` no help; scanner ~/geist-work/ds/opus-full-B5-tools/scan.py).
- Hoisted function address ranked r31 with `li` before `lis` in retail: u_801D8134 PropsSpawn (38), u_800776FC FxListSpawnAll.
- Load actor into r5 then late copy to r31 (HostRideMsg/HostRideBMsg 15; u_801F676C HostRideABehavior 12; RailFireloopDestroy,
  HostDestroyBehaviour): passing the actor as fn_80019F88's 2nd arg forces r4 in ours.
- `cmplwi r4,0` then parameter copies after the branch (non-leaf `void f(Owner*, Beh*)` behaviour callbacks; Credits, 2026-10-11).
  No compiler 1.0-3.0a5 or flag fixed it; `int`-returning `if (!b) return 0;` forms match.
  SOLVED 2026-12-05: make the behaviour parameter(s) `void*` and cast after the null test (or, when already void*, pass the
  cast local to callbacks). User gave standing approval for these void* renames. ~45 candidates: ~/geist-work/ds/opus-1-tools/cmpscan.out.
- Switch tree pivoting on 1: RideBehavior inline in u_802B9088 RideUpdate/RideInit (5 each); tools ~/geist-work/ds/opus-full-A9-tools/.
- Inlined icon loop does `i += 1` before the `i*8` offset (14 retail loops: StoreSave/Init, BossUpdate, AllyMsg,
  EffectEmitterInit/Shutdown/TablesLoad, fn_8003E1C8, fn_8004B378, fn_800C9D3C, u_80277600). Store.c was later reported fully matched
  (2026-11-16, Fable round); whether the rest are solved is not stated.
- Lazy type-name hash (ToolCreate 11, SpiritGunCreate 11, Homing, u_80230504, u_802B9088, u_80285ACC): idiom cracked
  2026-10-21 (needs `h *= 31`/`h +=` as two statements, a local name copy, a local type pointer); the leftovers remain.
- Crowded-regime callee-saved ranking (SAM SAMReadCallback r28/r29, GunHostState13Enter 21 with twin fn_800E8760, fn_80286EAC);
  rule in docs/matching-tricks.md ("How GC/1.3.2 ranks callee-saved registers").
- `intr` (OSDisableInterrupts result) takes a register retail gives another variable: fn_80286EAC 6, VMAllocPages 5 (VM.c; all 120 orders tried).
- GhostGunUpdate (u_802D439C, 9): 0x407 hit-message block, retail stores msg.actor first; ~3000 compiles. LEAD 2026-12-06: make the
  behaviour PARAMETER `const` (const void*; standing user approval) and copy pos/normal member by member; fixed fn_802D1D84 21->0.
- HostDie (u_802DC82C, 42 words): retail emits all 18 `pos.f[]` stores before the `desc` stores.
- MirrorObjRegister (u_801A0F2C, 11): retail obj r31 / actor r30 / objId r29; ~57k orderings tried.
- FPR numbering only: RetinalTrigger (33; 2026-12-12 opus-1: declaring the first line block's `x` before `lo` fixes that block
  (lo f31/x f30 as retail) but block 2 then needs one FPR less (lo2' reuses f31; retail f29) = 431; all block-2 decl orders
  incl. a minX local, hi2-first clamps, `if` clamp, new names for the +320 values, moving the +320 lines: no fix), LinkNodeCheck (6, linkObjSys), SensorSeeActor (5, u_80268780). (SltInit solved 2026-12-12.)
- GC/2.0 declaration-position effect on registers (open investigation, 2026-11-22).
- Doubled null check `cmplwi; beq; beq` on one compare (u_801B8FC0 fn_801BBE28 link->target, 5 lines; same at 0x800B1110 in u_800A6F18): ~30 forms tried, probably an unfound shared inline.
- Call-argument load order: retail loads the pointer arg (r3) before `lfs f1` (u_801B8FC0 fn_801BB69C SplineQuatRotateRamp, 2): ~17k permuter iterations + all 120 wrapper orders failed.

## 5. Units blocked for a known reason

### 2027-01-02 sonnet-1 p143 (Sonnet; exact matches first, then shape; no unit flipped)
- Matching now: fn_8017B7A4 (angle written as i * 30), fn_800C2514 (two node bits set in a loop).
- Better: fn_80190018 98.3, fn_8002AD50 98.1 / fn_8002CD5C 96.2 (slot-data test inline on &table[i]),
  PlayerGroundMove 79.6 and GhostActorStreamMsg 97.6 (two-return min/max inlines), ClockComputeViewTransform 72.9
  (min/max inlines, side vector after first angle), fn_800C411C 98.0 / fn_800C451C 98.8 (`a || b` early return gives
  retail's `bne; b`), RivetMsg 99.2 (StrHash(name, seed)), fn_802C01E8 98.8 (q->owner->msg), fn_80028A98 98.3
  (asset local). ClockBuildPageEntries: description source is group+0x3C, not 0x38 (still memberwise desc copy).
- RivetUpdate: retail zeroes the player offset before min(elapsed/duration, 1) (two-return inline); that form gives
  the retail shape but lowers the score 69.0 -> 68.0, so not kept.
- No gain: SplineQuatRotateRamp, fn_8001CE28, GunSlotUpdate, Crc32Compute, SpawnEffectParticleTinted,
  RideApplyDamage, HostBehaviourEnterFlinchState, ItemColorApply, AramAllocPageBuffer, PoolAlloc, fn_800345BC,
  fn_801BE690, HostTypeEnter0B, fn_800B93DC, fn_8028A4BC, fn_80202728, ActorAttachOwnerObjects, RivetCreate,
  SplineAssetResolve, RicoUpdateState4, fn_801E58BC, fn_8003C008, fn_80035A84, CrabMsg, PlayerPoseUpdate.

### 2027-01-02 lead
- EmitterDescBlend__FfUlP5ActorP11EmitterDescP11EmitterDesc -> __FUlP5ActorP11EmitterDescP11EmitterDescf: its only
  caller fn_801D1054 is exact with the float last and 97.5% with it first.
- Call targets: `blcheck.py` (lead tools) compares the callees of every function with retail; the score ignores them.
### 2027-01-02 sonnet-1 p141 (Sonnet; call targets, near misses and low functions; no unit flipped)
- Matching now: PossessedApplyRangeProperty (signed health re-read, retail compare order), PlayerStepMove (StepSet
  inline for the six axis vectors, frame order, signed flag), SplineQuatRotateRange.
- Better: SplineQuatRotateRamp 99.9 (r27/r28), fn_80028A98 97.9 (SetInverse inline, record/render pairs,
  ColorCopy), GunSlotUpdate 97.5 (local `extern "C" float fabsf` made a call; now __fabsf; same declaration
  still in u_802B7120, u_8020B77C, u_80211A84, u_80202AB8, u_801AADA8, u_800D32E8, u_80153C10), fn_8017B7A4 98.7,
  fn_80190018 98.1, fn_802C01E8 97.9, GfxSetMaterial 94.9, fn_8017B488 94.6, fn_80083534 92.0 (arguments that are
  passed on read through an int* inline; 8F09 scalars still take 16 stack bytes), fn_800FC764 86.4
  (SendSpawnLink inline; message/guard part open), fn_80176044 69.9.
- Fuzzy % lower, kept because retail proves the shape: HostDriveAnimate (HostStorePlacement, size closer),
  FxDrawStripScreenTex (mtxIndex local, size now exact, 167 -> 88 diffs).
- Tried without gain: fn_800BAB34, fn_80164138, fn_8017AB18, fn_800857A8, FxDrawStripConstColor, fn_802CFEA4,
  DistPointLineSq (den first is worse), fn_801FF9A4 (read only).
- Need the FastSqrt/VecNormalize asm helpers (units not finished): fn_801B3DE8, fn_8017DF34, fn_800C30FC,
  fn_80026B50, fn_80112D84, fn_80168BB8, fn_802CFEA4, AuxAimAngle.
- The other functions edited and callee names changed in this round: see the commits of this branch.

### 2027-01-02 opus-1 p138 (Sonnet; near misses and large low functions; no unit flipped)
- u_800D32E8: EmitterBuildFromSub 169->14 (EmitterBankAlloc/EmitterAlloc inlines), fn_800D8664 107->11 (EmitterBlock),
  SampleEmitterCurve 72->91% (table is xKeys[4], yKeys[4], grid[4][4]), EmitterDescBlend 37->38%, EmitterSpawnSample
  33->35%. Bug: `.m[3][k]` on float[3][4] read offset 48, the position is at 0x24 (PlaceF); fixed everywhere (in
  fn_800D72CC the fix lowers the fuzzy % 19.88->19.74, kept because the offset is right). Same or worse: EmitterCreate, EmitterResolveHandle,
  EmitterSubLookup, PadUpdateAll (looked only).
- u_8027D3EC: PossessedEffectUpdate 218->10 (actor->ac bit is 0x00800000, was 0x80000000), WhiteOutInit 474->17.
- u_80153C10: GhostPossessEnd 96->16, GhostPossessTick 137->84.
- ModInfo: ModelSlotSetNode callers, the (u16)model map lookups and fn_800390F4 (85.3->99.7) improved.
- u_8020B77C FxEmitterDrawText 107->25 diffs at retail size; fuzzy 95.4->94.7 kept on purpose.
- u_8018424C fn_80184BCC, u_800C5028 fn_800C5B6C/fn_800C6834: declaration/statement order, no change.
### 2027-01-02 sonnet-1 p139 (Sonnet; near misses and callee names; no unit flipped)
- Exact: fn_80233A20, fn_8004065C, fn_800B8D68, GhostHintUpdate (HudTimerTick takes dt). fn_8001CE28 28->16.
- ShardUpdate__FffPviiPvUlPUl -> ShardUpdate__FfPviifPvUlPUl: its caller loads r5 before f2 and is exact with it.
- The fuzzy % does not compare call targets: many wrong or old callee names fixed. u_8028865C ClockBuildPageEntries
  called fn_800D3D88 for EmitterCreate. u_8017D794 fn_8017DCBC passed one 0xFF too many to TrailBufferInit
  (93.26->92.12 with the right call, kept because the arguments are right).

### 2026-12-28 sonnet-1 p136 (Sonnet; near misses; no unit flipped)
- Matched: u_80176044 fn_8017744C; u_802C01E8 fn_802C0564, PossessedStatusInitState (now __FPv, void* owner +
  PossessedWantedState inline); u_8028DA1C HostDriveInit2.
- Real bugs fixed: u_80080F88 AnimTrackStop (flag mask ~0x10, missing time break); u_80202AB8 unkAC |= 0x800000;
  u_80100EB0 SplineSetup three hashes; u_8023824C FollowSelectTarget, u_8020D47C PossessShotFire, u_8017D794
  fn_8017D794 one constant each; u_80112308 GfxSetSrcsAndColor COLOR1/ALPHA1.
- Improved (diffs): AnimTrackSyncVisibility 138->7, AnimTrackStop 244->5, fn_8012D2A8 131->6 (MineToucherKind),
  SplineEntryLink 105->11, GfxSetSrcsAndColor 63->8, HostDriveMsg 193->15, HostDriveSnap 118->47,
  HostDriveSetAnim 116->81, HostDriveAnimate 805->797, fn_8001EAF8 115->40, HostActorBehaviourUpdate 412->70,
  fn_801677B4 163->157, RivetSelect 250->243, SplineSetup 144->141; GhostHintInit 82.9->99.46%,
  AnimTrackUpdateScene 76.9->89.5%, fn_800B7098 47.4->53.1% (switch on id).
- Tried, reverted: ActorAttachOwnerObjects, RoomMsgState, ActorNearBox early return (worse), fn_800BE218,
  fn_800C2514, fn_800C411C, BitsetToIndices, SplineSlotAlloc, BoneAddRotX, RivetUpdate (retail subtracts
  0x144E4B52 and 0x14D8F371 separately; our forms fold), GfxSetSrcsAndColor argument load order.
- Read only: HostActorAimTimerCheck (needs asm normalize), SensorSeeActor, ItemColorApply, fn_802C24E4,
  fn_800EBBB8, fn_801401B8, fn_80140030, SplineMsg, fn_8003F15C (frame 0x10 short, two Vec3s unexplained).

### 2026-12-28 opus-1 p137 (Sonnet; near misses; no unit flipped)
- Matched: FearActor fn_8004B378 (chain `lbl_804D2738 = player = 0`), u_8023B96C RulesDraw (RulesDrawScore inline).
- Improved (report fuzzy %): u_8009DE94 fn_800A6198 94.6 -> 99.4 (MtxSetEuler out of line, scoped auto_inline);
  u_800A6F18 fn_800AB604 94.6 -> 99.0 (RangeResetPending, OwnerValue out of line); Cube fn_8000BC5C 95.0 -> 98.3;
  u_801D4738 fn_801D5B38 93.0 -> 96.4, fn_801D6104 90.0 -> 97.3; u_802DDEDC fn_802DDEDC 86.1 -> 96.6;
  u_80227DD8 fn_80228D0C 80.6 -> 89.5; u_801EA880 fn_801ED8CC 67.2 -> 84.5.
- Fewer diffs but lower fuzzy % (kept): u_8011818C FindItemTarget (134 -> 30, retail frame and size),
  u_801D4738 fn_801D7068 (73 -> 67).
- Tried, reverted (register/schedule only or worse): u_800A6F18 ActorAimOffset3D, fn_800AD314; u_8028009C the
  five option pages (clamp early return); FearActor fn_8004C710, fn_800614E0, fn_8004BDB4; Cube fn_8000C030,
  fn_80005A64, fn_800067F8, fn_80006D2C, fn_8000C93C; u_80140A30 HuntBotMsg; u_802154B0 fn_8021DCF4;
  u_8027D3EC WhiteOutShutdown; u_800C5028 fn_800C5A44, fn_800C6560, fn_800C6664; u_801EA880 fn_801EA880;
  u_8023FA5C fn_8024311C (retail looks like one recursive function inlined 8 deep; `inline` drops it from the
  object); u_80227DD8 fn_80228F64; u_8025ECF8 fn_80265ACC; u_8009DE94 fn_800A1860; ModInfo fn_80039638;
  Msx fn_80171F40.
- Lead: Cube fn_8000C030 goes 111 -> 3 diffs if MemNop takes (void* buffer, int-size alloc, free), as retail
  passes them (MemNop__Fv would be renamed); not applied, not at 0 diffs.
- Observation: Turf fn_800137DC copies a 640-byte block with lfd/stfd in retail, lwz/stw in ours.

### 2026-12-28 opus-1 p133 (Sonnet)

- Matched: ModInfo fn_8003B538; u_80153C10 fn_801554E0; u_800FDDE4 HudMsgQuery (fn_80153B9C takes the handle).
- Closer (diffs, or fuzzy % where diffs moved with a size fix): u_800FDDE4 HudMessageN/HudMessage/HudMessagePush ~180 -> 13
  (HudPickEntry inline; left: r29/r30 swap); FearActor fn_8004E168 1136 -> 825; Cube fn_800094D8 50 -> 30; ModInfo
  ModelSetMatrix 158 -> 75 (retail does not negate the conjugate's w); u_800F77F8 EmittersUpdate, Fn800F840C (90.5 ->
  96.3%), Fn800F7F5C 18 -> 10, EffectEmitterInit 66 -> 52; u_800D14A8 ZoneLinkedUpdate (91.4 -> 96.4%) and ZoneDashNode
  (88.1 -> 91.8%) (ZoneLink sub-struct at actor+0x1D64, retail switch order); u_8011818C FindItemTarget 291 -> 134;
  u_800F396C fn_800F68AC 99 -> 85; u_800D32E8 EmitterCreate 156 -> 127; u_8023B96C RulesStart (auto_inline off for
  RulesNop); u_80140A30 HuntBotScore 135 -> 134.
- Tried without gain (reverted): u_80153C10 GhostFlashNotify; u_802154B0 MenuPageCloseResetPad; u_800FDDE4 HudNotifyCheck;
  u_800B1834 fn_800B22F8, OwnerFindSoundTarget; u_800A6F18 ActorAimOffset3D, fn_800AF5D0; Msx fn_8016F950, fn_8016F818;
  FearActor fn_80051ADC; Cube fn_80009398, fn_80007F14, fn_80008304; u_801EA880 PlayerItemBegin; u_801D4738
  fn_801D77C4; u_800D32E8 EmitterResolveHandle; u_80159AF4 fn_80159D48; u_80290C58 HostAddLinkOffset; u_80015B64
  ModelBoneNodeChain; Corona fn_80234BE0; u_80230504 ExtraTrailUpdate.
- Unit-data blockers seen: u_800D32E8 PadUpdateAll (pooled .bss lbl_80452500/560/790); u_8027D3EC
  PossessionEffectWhiteOut ("White Out" at +78 from lbl_8034B080). Details: ds/opus-1-scratch/p133-report.md.

### 2026-12-28 opus-1 p131 (Sonnet)

- Matched: FearActor fn_8004D2D8 (`tid != 1 || (tid == 1 && fn != 0)`, retail tests the host byte twice);
  u_800F77F8 fn_800F8ED0 (indexed loop).
- Closer: u_8011818C DrawItemStatusIcons 239 -> 12 (DrawTeamMark inline), fn_8011F66C 137 -> 3 (unit pool starts with
  sActionNames; its pointer table lands in .data, check before linking), IsValidAttackTarget 23 -> 22;
  u_800A6F18 fn_800B0E68 99.3 -> 99.8 (left: one doubled beq); u_8028009C list pages `gSel = --i`.
- Details of what was tried without result: ds/opus-1-scratch/p131-report.md.

### 2026-12-28 sonnet-1 p130
- CubeTev fn_801060C4 matches (99 -> 0): the warp texture object is a separate static (gTevWarpTexObj, 0x8045E970) after gTevTexObjs[4]; indirect matrix written in row order.
- Tried without gain (reverted): AppMain fn_80087428, fn_800869EC; HostBehaviourEnterFlinchState; RideApplyDamage; fn_800C2514; fn_800C451C; ModInfoLoad; ScoreBoardDrawPlayers; fn_80201DC0; AuxMsgHandler32.
- PossessedStatusUpdate: `void* arg` form with the raw pointer passed to the fn_800B* calls gives 733 -> 56 diffs (needs __FPv; not applied).
- u_8023824C: `int team` at the top of FollowPickRandomTarget gives CheckTargetState 14 -> 7, ValidateTick 68 -> 58, PickRandomTargetState 10 -> 22 (not applied).

Ranked flip queue (all NonMatching units, what's left, data split yes/no): ~/geist-work/ds/lead/flipqueue.txt (2026-12-06).

- 2026-12-28 sonnet-1 p126 (close-the-gaps round; no unit flipped):
  - Matched: u_8028DA1C HostDriveAnimEvent; u_80176044 GunTrailEntryInit8017AFA4; u_800886C8 FxApplyEntryFlags
    (inline FxEntryIndex); u_800BAA14 NavSteerToGraph (now void* owner); FearMap2 fn_80201260; u_800265C8 fn_8002756C.
  - Improved (diffs): u_8023824C FollowCheckTargetState 36->14; u_8002A274 StreamSlotIdle 13->5 (returns int);
    u_80064FD4 PlayerModelUpdate 43->11 (string table); u_800886C8 FxResolveScrollEntry 51->50,
    FxDrawStripProjected 75->53; u_800BAA14 NavTargetLinkCost 76->70 (frame 32 bytes short); u_800B5028 fn_800B93DC
    47->13; DbRoom fn_8001BC84/fn_8001CAAC (inline BitTestAt).
  - Tried, not solved: SplineSlotAlloc 5, fn_8008910C 6, AnimTrackBindResource 3, fn_80032014 7, fn_800EBBB8 2,
    Crc32Compute 2, BehParamsUpdate 2, fn_8025E7F4 15, ClearEntryFlags 10, ScriptOpConvert 34, fn_800BC01C 42,
    ObjMenuAdvance 55, fn_800B8D68 24, fn_801E4850 62: register allocation or instruction order.
- 2026-12-28 opus-1 p125 (no unit flipped; +5 matched functions, none worse):
  - u_800D32E8: EmitterSetEnabled, EmitterAttach (name hash in two statements), PadManagerInit,
    PadFirstPressedChannel (per-channel inline, 24 hold counters), PadButtonForAction (switch case order read from
    the jump tables, `return X` per case) match. fn_800D8BE4 40 -> 95.5% (same case-order method; ZeroOr written
    `v != 0 ? v : 0`, also for the int flags). Left: retail hoists the gEmitterCurveTables base (table probably
    defined in this unit), ShapeGain f3/f4 swap. EmitterSubScaleParams 7 (first loop register order).
    EVIDENCE, not applied: EmitterSubLookup passes a 4th argument to EmitterMsgHandler (FUliPi -> FUliPii,
    49 -> 10 diffs).
  - Corona fn_80234BE0 18 -> 10 diffs. u_801D4738 fn_801D6928 92.8% (force loop is an inline taking `step` by
    value; register ranking left).
  - Tried, unchanged: Msx fn_8016F818/801719BC, u_800C5028 slot functions, PadButtonState, EmitterResolveHandle,
    TurfZoneStart, u_800B1834 fn_800B1AB8/21EC, FxEmitterSetAsset, u_800776FC FxMsg, u_8027D3EC, fn_801E00C0,
    u_80142E88, MirrorObjRegister, fn_8000F990, ActorAimOffset3D, ExtrasHudDraw, FearActor small ones,
    AnimBankUnref, RideInit/RideUpdate (switch pivot), ExtraTrailUpdate, BarrierActorMsg.
- 2026-12-25 opus-1 p105 (close-the-gaps round; +9 matched functions, none worse, no unit flipped):
  - Matched: u_80093BF0 fn_80097CDC; u_80100EB0 SplineSceneUnload; u_80125DE4 PickupKeyUpdate; Corona fn_80234900/
    fn_80234EE0; u_802B4600 CrabRender/CrabSetAnim; u_802C30A4 BossInit; u_802D4D18 RideUpdatePartVisuals.
  - Improved: u_802B4600 CrabAnimate 7 diffs (99.9), CrabUpdateStrafe 95.3 (registers, 16 bytes of frame);
    u_802D4D18 RideInitBehaviour 5; u_802C30A4 BossUpdateParts 131, BossSetupHit 87; u_80230504 ExtraTrailApply 83.9;
    u_802CED5C fn_802D02EC 140; u_80125DE4 PickupKeyMessage 2.
  - Recurring shape: retail addressing many tables from one base (lis/addi, then addi r,base,NNN) means the unit
    defines those .data/.bss objects itself as separate objects, not extern lbl_ symbols.
- 2026-12-25 opus-1 p104 (close-the-gaps round; no unit reached 100%, none flipped):
  - Matched: u_80248FC8 CordUpdateRecover/CordHitCallback/CordHandlerAttack/CordUpdate/CordUpdateWalk/CordUpdateCrouch/
    CordPlayAnim/CordMsg; u_8023B96C RulesShutdown/Init/End/Update (unit data defined); u_802317E4 ShotMsg/ShardMsg;
    u_800265C8 fn_80027A8C; u_800B5028 fn_800B8A7C/8B64; u_8028865C fn_8028A554 (ParticleStepPlain takes dt last:
    FfPfii -> FPfiif); u_8020B77C FxEmitterRollText; u_8013CA38 fn_8013FCF0/801403D0/801406B0 (HUD texture table);
    u_80202AB8 HostActorStateQueryMsg (door state table + "Door" actor type); u_80140A30 HuntBotPickable; u_801A6094
    DogActorChooseAiSubState.
  - Improved, open: CordUpdateRun/Idle (7/3), CordAdvance (12); RulesStart (one unreachable b missing), RulesDraw
    (frame 16 short), RulesPlayerMsg (46); fn_80233A20 (2, load order); ModInfoLoad, fn_8002756C, fn_800277E0 (1 insn);
    fn_800B8D68 (24, counter registers); ViewFrustumClassifyPoints (3, fmadds registers), ViewOctahedronBounds (21);
    fn_8003BAD0; HostActorMessage (94, stack slots); BossMsgHandler (String slot order), BossSetupHit.
  - Tried, unchanged: RivetCreate (found/data registers swapped), RideUpdate/RideInit (switch pivot), fn_802D35B8,
    MenuEnter, fn_800B21EC, RicoUpdateState4, BehParamsUpdate, FxEmitterSetAsset, PossessedEffectMsg (conversion
    order), GeistA28A4StateUpdate, AnimTrackStart, ModelBoneNodeChain, ModelBoneHitTest, fn_800B93DC, fn_800B98F8.
- 2026-12-25 opus-1 p103 (close-the-gaps round; no unit reached 100%, none flipped; report fuzzy % before -> after):
  - Matched: u_801E3714 fn_801E4608/46A0/4738 (FearSlots is one int[64]); u_801EA880 TextSetBox/TextSetRect/TextSetPosition
    (one cursor variable per field); u_8020D47C PossessAnimQuery (StrHash returns the seeded hash; 67 -> 100);
    u_800EEFAC fn_800F016C (slots[i] throughout, no slot pointer; 86.8 -> 100); u_801D0C18 fn_801D1054 (own loop counter).
  - Improved: fn_801E3738 98.6 -> 99.3, fn_801E3F5C 93.6 -> 95.4, fn_801EA880 82.3 -> 83.2, TextDebugFlush 95.7 -> 98.3,
    TextSetStyle 91.3 -> 93.2, FearRivetUpdate 70.0 -> 77.1.
  - Open question: u_801D0C18 fn_801D0C18 (6) reaches 0 if HazardSplineZoneCreate takes its four floats last
    (HazardSplineZoneCreate__FP5ActoriPfiffff); definition is in u_80120D98, not changed.
- 2026-12-25 opus-1 p98 (close-the-gaps round, two agents; no unit reached 100%, none flipped):
  - u_8018D2D4: GhostShotDrawSprite 15->95, DrawBeam 65->82; UpdateAll: ours spills dt, retail spills steps.
  - u_80142E88: fn_80147B18 matched (MenuValueIndex takes a reference).
  - u_8018FAE8: GhostHintReset/Input matched; Update 2 diffs, fn_80190018, DrawText, Init, ScoreBoard* up.
  - u_80100EB0: SplineShutdown, ModeUpdate, Tick, ItemColorDrawQuad(Range) matched; EntryAttach 55->97,
    EntryUpdate 79->96, AssetResolve 99, BoneAddRotX 94. SendMode0/1 need the auto_inline pair.
  - u_802C30A4: MsgHandler 30->96, SetupHit 73->97, RefreshStates 49->98 (m->hitNode and dmg-as-float bugs).
  - u_802C01E8: fn_802C01E8 39->96. u_80176044: fn_8017B164 0->89. u_80068004: ChargeTick 71->98, RepelPush 87.
  - ChargeTick's dt is float in retail (name says double). AllyEnterFollow matches only as (void*).
- 2026-12-25 opus-1 p95 (close-the-gaps round; no unit reached 100%, none flipped):
  - u_80153C10: GhostPossessNotify matched; PossessAttempt 44->93, PossessEnd 74->98, FlashFindSpot 61->75,
    PossessTick 380->152 diffs, SystemReset 95.3 (r3/r4). GhostCanPossess is a forced copy of GhostSlotCanPossess.
  - u_801D25CC: ClipPoly 79, SphereCollide 93, CapsuleCollide 90, BoxCollide 69, BoxCorners 73 (dead stores).
  - u_801D0C18: fn_801D2114 matched; fn_801D12D8 4->97, fn_801D0C18/1054/1D3C 99, fn_801D1A48 92 (auto_inline pair).
  - u_80159AF4: fn_8015A78C, fn_8015A570 matched; fn_80159C0C 99.6, fn_80159D48 93, fn_8015A1A0 98 (sqrt asm).
  - Corona: fn_80234BE0 99, fn_80234900 92; fn_80234EE0/FC8/5114 unchanged.
  - u_801EDE74: PlayerZoomInput helper; five open functions 98+, only register ranking left.
  - u_802AE27C: BehParams Init/Chase/Spawn/Follow/Wait matched; Roam 99.8, FrameUpdate 97, MsgHandler 89.
  - u_80080F88: Select, Update, FrameUpdate, FileTracks matched; Start 99.6, binders 96+, ApplyPose/UpdateScene/
    Animate/SyncVisibility not worked.
  - u_801EA880: TextDrawBeginFrame matched; SetBox 99, DebugFlush 96, PlayerItemBegin 94. New .sdata2 literals:
    check the split before a flip.
  - u_802DDEDC: CardGuide1CheckFile, CardGuideFig2, CardInitStatCheck, fn_802E1728, fn_802E1B38, fn_802E1C48 matched
    (one static helper per state step, order from .rodata). Retail string "Illegal state in FUNC_SAVE_STAT" has no
    code reference and is not in the source.
  - u_80176044: GunStateTimerTick/Step/Finish, GunPoolFreeSize matched; fn_8017B488/B7A4 likely separate
    file-scope arrays (data split).
  - u_80022B10: Crc32Compute 99, PoolAlloc 93. u_80015B64: ClassifyPoints 95.
  - u_801CC6D0: unchanged; with game/vecnorm.h Update 100, Msg 99.7, Command 99.8 (trial c6a88cf1, reverted).
  - u_800FC2F4 small signed-compare gains; ZoneListInit (u_800D14A8) and fn_800F7AF0 (u_800F77F8) matched;
    Fn800F840C 63->91. u_8017D794: fn_8017D794 97; DF34 92 only with vecnorm.h (not kept).
- 2026-12-24 opus-1 p93 (close-the-gaps round; all units stay NonMatching; diffs = unit.py counts):
  - u_8028865C (13->16/25): ClockInitRenderState, fn_802886B4, ClockEmitParticlePage matched (.bss globals defined here,
    sdata2 literals). ClockCheckProximityTrigger 85->20 (retail preloads camera y,z), fn_80288CE0 195->157 (vector
    neg/scale schedule), fn_80289EB4 156->115, fn_80289CEC 108 (retail keeps pb[3] in memory), fn_8028A554 20->6,
    fn_8028A4BC 7 (r29/r30). ClockComputeViewTransform/ClockSetupPageBasis need VecNormalize; report fell 0.5 (literals).
    The split of the 0x470 object (gClockTevPass, gClockTevPassB) needs symbols.txt and a .bss split to flip.
  - u_80222D60 (4->7/12): CamTuneInit, CamTuneSet, RivetVarSet matched. CamTuneUpdate 491->88 (zero in f1 vs f2),
    RivetCreate 132->33 (RivetAdd d/found swap), RivetMsg 197->174 (StrHash r5/r6, state switch ladder),
    RivetUpdate barely tried, RivetSelect report 39.57->39.54.
  - u_802B4600 (14->15/21): CrabHitCb matched; CrabMsg 193->2; CrabUpdate 139->37 (a/b in r30/r31); CrabSetAnim
    139->129; CrabUpdateStrafe report 85.5->88.4; CrabRender is .data pooling only; CrabAnimate untried.
  - u_8020B77C: FxEmitterSetAsset 93->10, FxEmitterSetup 359->314, FxEmitterStateUpdate 547->50, FxEmitterRollText
    166->8, FxEmitterDrawText 114->107, FxEmitterAimUpdate report 63->69 (needs asm VecNormalize). The strings at
    "lbl_80349748" are pooled literals ("Pelvis").
  - u_80153C10: fn_801554E0 318->77, GhostFlashSpotPlace 208->61 (DashAim form; 16 bytes of frame left),
    GhostFlashNotify 11 (declaration order does not move the blend matrix).
  - u_8027D3EC (6->7/15): ActorCreateEffects matched; PossessedEffectMsg 326->8 (handler inlines; order of the three
    fctiwz); PossessionEffectWhiteOut report 68->97 (retail string pool starts with the action-name table and
    "Rocket", which only shifts the "White Out" address). WhiteOutShutdown 16 (r29/r30), unchanged.
- 2026-12-24 opus-1 p88 (complete half-written game functions; all units stay NonMatching; report fuzzy % before -> after):
  - u_802A9824: AllyTargetFilter 30.4->56.9, AllyMsg 16.6->81.9, AllyUpdate 54.4->93.0 (C copies of the VecNormalize and
    FastSqrt stand-ins from u_8022A180). u_802BB1F4: fn_802BB1F4 ->88.1. u_802C30A4: BossInit 70.6->70.5 (explicit AssetFind
    calls; callback fixed to BossUpdate; .data base lbl_803C4D18 and BufferArray<Pv> double vtable store still differ).
  - u_800D32E8: PadChannelUpdate 35.2->69.0 (trigger compare is cmplw vs cmpw), EmitterCreate 38.9->75.4. CubeTev:
    CubeTevSetupRingBlend15 57.5->88.7. Script: fn_80083534 53.3->83.8 (case 0x8F09 keeps stores retail drops).
  - u_800776FC: FlickerMsgThunk 33.1->68.5, FlickerLightMsg 45.7->81.1. u_8028DA1C: HostDriveUpdate 62.4->91.8. [p89: both match]
  - u_800B1834: fn_800B1AB8 69.9->86.7, fn_800B21EC 59.7->89.9, fn_800B22F8 62.7->92.4, fn_800B26B8 68.5->74.4 (owner [newer numbers: p89]
    String in ActorQuery; OwnerFindSight/SoundTarget also rose).
  - u_80100EB0: SplineSetup 68.0->95.7, SplineSceneUnload 55.1->80.2 (each query/set send has its own String).
  - u_8002A274: fn_80035A84 85.6->99.9. Msx: fn_8016F120 24.8->65.3 (retail keeps the Vec3 in memory; ours scalarises).
    u_8009DE94: fn_8009F63C 42.3->45.2 (same size, instruction order differs). u_8028703C: AramMapVirtualRange [p89: fn_8009F63C matches]
    59.3->93.6 (getters kept out of line). u_8025ECF8: ShellCrabEvent 70.4->89.1.
- 2026-12-24 opus-1 p80 (first drafts and tidy-up; all units stay NonMatching; numbers are unit.py diffs):
  - Match (0): u_800C99E8 fn_800CEB84, fn_800CECCC; u_8029E714 fn_802A12BC, fn_802A1568; u_80294548 fn_80296EF4;
    DbRoom fn_8001C6F4, fn_8001C8D0.
  - Near: u_800EBBB8 fn_800EBBB8 2 (lis/xoris order; float temps tried). u_80142E88 fn_8014CC10 4 (registers in case
    0x99488D00). u_800F396C fn_800F39E0 4 (__abs register swap; int local and operand order tried).
  - First drafts: u_800C99E8 fn_800CADE0 689 (retail frame 0x230, ours 0x1e0; C VecNormalize copy; MoveKind.leap name
    guess). u_80259AB0 fn_8025A3BC 456 (shield branches, ternary orders tried), fn_8025CCAC 700 (not tuned).
    u_80294548 fn_80298A60 121 (operand order of the vector subtraction, a few registers); its caller fn_80294CBC
    now passes the message on (diffs 181 -> 178, report 98.25 -> 97.48).
- 2026-12-23 opus-1 p66 (first drafts in game/u_8002A274, game/u_80142E88, game/DbRoom; all stay NonMatching; main.dol
  unchanged), 20 functions; numbers are unit.py diffs:
  - u_8002A274: fn_80036DC4 matches (int return, u8 result). fn_800353F8 249, fn_800357E0 131, fn_800362E0 217 (retail
    uses the VecNormalize asm block, here the C stand-in), fn_80035A84 274 (the walk is one recursion that the compiler
    inlines; retail calls fn_80036200 / fn_8003664C at depth, ours calls weak copies of the helpers), fn_80036A04 62
    (registers only). fn_80036A04 and fn_80036DC4 are Magic-Software style ray-triangle and box clip.
  - u_80142E88: fn_8014BB20, fn_8014BD5C, fn_8014C4BC, fn_8014E6C8 match. fn_8014C0C0 2 and fn_8014E46C 13 (string
    pool offsets: strings of unwritten functions are missing), fn_8014C858 13, fn_8014FA70 130 (settings loop),
    fn_8014B824 187 (retail keeps the list addresses in r22-r31; not found). fn_8014BD5C and fn_8014C4BC sit in
    `auto_inline off` pairs: without them fn_8014CF5C inlines both (100% -> 50%).
  - DbRoom: fn_8001ACD4 10, fn_8001A684 240, fn_8001AAB8 136, fn_8001AF70 242, fn_8001B3BC 141. The four cast queries
    share one sorted-insert block (CastHitInsert). Retail takes the contact count from *count in fn_8001AAB8/B3BC and
    returns the old value; kept as seen.
- 2026-12-23 opus-1 p65 (first drafts in game/u_8002A274; unit stays NonMatching; main.dol unchanged), 20 functions:
  - matching: fn_8002AAC4, fn_8003226C, fn_800331F8.
  - close: fn_80032FD4 39 (scheduling in BoxHalfCenter), fn_8003511C 40 (register allocation only, exact size),
    fn_8002F830 84.
  - open (diffs): fn_8002AD50 167, fn_8002B11C 341, fn_8002CD5C 148, fn_8002D11C 239, fn_8002D4E0 334, fn_8002F108 186,
    fn_8002F3F8 265, fn_800312B4 294, fn_8003174C 373, fn_800334A4 153, fn_800337B8 146, fn_80033AE0 403,
    fn_80034134 243, fn_80034778 442.
  - part of the open diffs is the file's C stand-ins for the asm VecNormalize/FastSqrt (retail spills the inline
    parameters); use the asm helpers once the unit flips.
  - to check: fn_8002AD50 writes the slot-loaded test twice (retail has a double bne); probably an inline in the
    original. (Renamed 2026-12-23: ModelBoneBoxes, ShortBoxToBox.) ModelBonePositions returns short boxes and Vec3Copy copies a short box to a float box: both mangled
    names look wrong (not changed).

- 2026-12-23 opus-1 p63 (first drafts in game/u_800BAA14 and game/u_80142E88; both stay NonMatching; main.dol unchanged):
  - u_800BAA14: fn_800C2E90 matches. fn_800C3AD0 14 (fmuls operand order in the midpoint block). fn_800C411C 205
    (retail keeps one register less: &m is not hoisted, and the data==0 test is bne/b). fn_800C4A30 378 (CodeWarrior
    keeps `to`/`result` in f26-f31, retail in memory; a Vec3 array and copy helpers did not help).
  - u_80142E88 matching: fn_80144634, fn_80144A8C, fn_80145F00, fn_80146318, fn_80146738, fn_80148218, fn_8014A27C,
    fn_8014B46C (list and sound pointers have to be taken before the pad reads).
  - also matching once "CheatEnabled" (fn_80144D8C) entered the string pool: fn_80147EE0, fn_801485F0, fn_80148B88,
    and the older fn_80145378 and fn_8014CF5C.
  - close: fn_8014AA94 2 (string-pool offsets), fn_80144D8C 22 (r29/r30 and r26/r29 swapped), fn_80147B18 27
    (register swap of table and base).
  - open: fn_8014A648 152 and fn_8014AE88 367 (retail keeps a zero in a callee-saved register, stored to
    lbl_804D2EDC, and has a larger frame).

- 2026-12-23 opus-1 p61 (u_800BAA14 first drafts; unit stays NonMatching; main.dol unchanged), 20/60 -> 27/60:
  - matching: fn_800BB3A0, fn_800BB8B8, fn_800BBAC0, fn_800BBCA8, fn_800BF66C, fn_800C1AD8, fn_800C2254.
  - close: fn_800BAFF8 1 (fmuls operand order), fn_800BC2AC 1 (bool result), fn_800BFD6C 4 (load order; the path
    skipping loop reads path[index + 1], which looks like an original bug), fn_800C27D4 5 (registers), fn_800BDC34 6
    (frame), fn_800C2000 9 (FPR of q = p), fn_800BDF24 25 (frame, registers), fn_800C2514 31 (retail keeps
    &gPathNodeBits in a register), fn_800BAB34 96 (frame 0x20 larger in retail, r30/r31).
  - open: fn_800BE218 138 and NavLinkCost 129 (frames, FPR numbering), fn_800C2B0C 237 (FPR allocation in the
    Pluecker triangle test), NavRouteCost 373 (four VecNormalize sites need the approved asm, unit must match first).
  - lbl_804D4854 is now gPathNodes (ScratchAAlloc(0x40000) node pool indexed by gPathNodeBits).
- 2026-12-23 opus-1 p57 (Phase 1, first source; units stay NonMatching; main.dol unchanged):
  - u_80093BF0: fn_8009C4A4, fn_80099F18 match ((float)x / GRID_CELLS stays in the inner loop, 1.0f/N gets hoisted;
    compound `t *= 0.08f` on the parameter). fn_80098C2C 199 and fn_80098FB4 152: ours addresses the verts/prims/mesh
    initialisers from one pooled .rodata base, retail uses a lis/addi each (mesh assigned by members: 146/110, not
    kept). fn_80099D74 1: retail zero-extends the alpha given to GfxSetBlendColor's plain char (clrlwi, ours extsb).
  - u_801AE50C, matching: fn_801AFF7C, fn_801B0BA4, fn_801B0D5C, fn_801B135C, fn_801B331C.
    Registers or operand order: fn_801AE50C 16, fn_801AEA0C 84, fn_801AEC68 8, fn_801B0858 20, fn_801B18CC 19,
    fn_801B1594 174, fn_801B1F18 124 (also dot-product scheduling), fn_801B2268 6 (assignment `copy = *msg` gives
    retail's member-wise copy; initialisation does not), fn_801B2CE8 10. fn_801AEEF0 197: order of the fabs/loads
    in the non-zero test. fn_801B0F14 192: two extra copies of the picked handle. fn_801B28F4 67: "\n" is reached
    as string-pool base + 0x48 in retail (the pool is not in source yet).
    fn_801AE50C's forms (EnemyClamp with `angle - 60, angle + 60` arguments, __fabsf results in locals, void*
    parameter) are worth trying on u_800A6F18 FollowOffsetUpdate.
- 2026-12-23 opus-1 p50 (Phase 1; units stay NonMatching; main.dol unchanged):
  - u_80294548 (9 drafted): fn_80295B1C, fn_80296168, fn_80296448, fn_80297068, fn_80299994 match. fn_80295CB4: string-pool offsets (strings are not in the unit's pool yet) + 3 lines in the position copy. fn_80299588: 1 line (retail loads hit->value before the 0.25f constant; value*0.25, 0.25*value, *=, /4, temp tried). fn_80298550 68: `o` and the carried-data pointer swap r30/r31 (declaration orders, parameter form, cast placement tried). fn_80298718 ~78: parameter registers and the float-difference order for the trail velocity. owner.h: unk110/unk118/unk5F4 split out of pads. CarrierList is now a derived class (second vtable, lbl_803C0080).
  - ModInfo (13 drafted): every lookup repeats one inlined block that builds a cached id->index map (helpers ModelMapTextures/ModelMapNodes, filled 8 bytes at a time from a union). All diffs left are registers around that fill (idx/map/size in r6/r3/r5) and what follows from it; loop forms, parameter order and in-body variants tried (`while (n--)` written in-body gains ~5 diffs in some functions, loses ~15 in others). ModelNodeSetup also has one callee-saved register less than retail.
- 2026-12-23 opus-1 p48 (Phase 1, first source for unwritten functions; units stay NonMatching; main.dol unchanged):
  - u_8003CC90: fn_80042294, fn_8004256C match. fn_80041D90 143 diffs (retail copies the material as 8x10
    lfd/stfd; array, union, struct and loop forms tried; also r20/r22 swap), fn_80042BB4 59, fn_80042F18 16,
    fn_80043270 19, fn_800434FC 32 (the last four: registers only). fn_8003E620 91.5 -> 95.9 (its two vector
    arguments are integer colours, ModelInstance +0x14/+0x20; +0x2C is a short[4] rectangle).
  - u_80192AC4: fn_801935D8, fn_8019382C, fn_80193E60, fn_801940A4, fn_80194248, fn_80194780, fn_80195188,
    fn_801955B0, fn_80195A5C, fn_80195CE0, fn_80195F5C all match (PlayerImp* inlines; fn_80195188/fn_80194780
    need the queries inside the inline for retail's stack slots).
  - u_80294548 (unit.py diffs): fn_80294CBC 181 (stack order of the three Strings in the inlined name reply; the
    0x3300 `!flag` gets an extra truncation), fn_8029509C 137 (registers), fn_80295398 28 (registers; its draw
    parameter blocks are local statics, retail addresses them from the 0x803C2C08 pool), fn_80295634 108 (the
    blur's clamp to 1.0f: retail loads the constant twice; if/else and helper forms were far worse).
- 2026-12-22 opus-1 p41 (Phase 1, first source; units stay NonMatching; diff words from unit.py):
  - u_80227DD8: fn_80228F64 298, fn_802293F4 54, fn_80229838 14, __ct__5Decal (was fn_80229B44) 384. The three
    trivial ctors are now compiler-generated (renamed __ct__10DecalPointFv / __ct__10DecalColorFv /
    __ct__13DecalTexCoordFv; names are guesses).
  - u_800A6F18: fn_800AEEDC matches. fn_800ADEA4 ~123, fn_800AE994 111, fn_800AEB68 48 (retail frame 16 bytes
    larger), fn_800AF198 ~86%, fn_800AFD48 ~165 (99.2%, offsets), fn_800B0E68 288 (one duplicated null test of
    Actor::hold->actor shifts the code by 4; 99.3%), fn_800B14F8 86.5%. auto_inline off for HasCondition,
    MemFlagIsSet, Vec3DistSq, FollowGetTargetPos (retail calls them): raised ZoneFindNearestVisit and the four
    FollowLineCheck functions. AF198/B14F8: retail overlaps the String with the query result.
  - u_800EBBB8: fn_800EBCC4, fn_800EBED8, fn_800EC0C4, fn_800EC214, fn_800EC614 match (static inline DrawBox,
    CloseBox, OpenBox; extern GXColor lbl_804D7258 must not be const). fn_800EC80C 29 (registers only),
    fn_800ECB60 106 (22 with the FastSqrt asm, which waits for the whole unit), fn_800ECE14 166 (retail does
    not hoist the constants inside the corner branches).
- 2026-12-22 opus-1 p39 (Phase 1 first drafts; units stay NonMatching; diff words from unit.py):
  - u_801DE7A0: fn_801DE990, fn_801DEF0C, fn_801DF840 match; fn_801DF198 51 (min/max stack order swapped, two
    register pairs; a box struct and other declaration orders are worse), fn_801E00C0 3 (`tex` r23 vs r29),
    fn_801E047C 107 (table base gets an extra copy; extern struct, static struct and a strip inline do not help).
    TrailFind now takes the low 24 bits (the message handler passes them unmasked). Inlines TrailAlloc (repeated
    null test), TrailNewHandle (counter step repeated), TrailRingSet (block repeated with own stack vectors).
  - u_80259AB0: fn_8025AD90, fn_8025EAAC match; fn_8025A138 1 (string pool offset), fn_8025E7F4 15 (where the
    first String slot address is computed), fn_80259AB0 395 by position (string pool offsets, one extra
    `mr r0,r3` after fn_800AFD20, a/skin r30/r31). StateEntry's fourth word is the state's name string. Inlines
    DescribeState (String slots ascend: an inline's locals), AppendText (as u_8011818C), SendAttachCommand (block
    repeated with own slot), StrHash/toupper (copies of u_802D77AC's).
  - u_800265C8: fn_800298B4, fn_80029A88 match; fn_80026B50 339, fn_80027158 240 (retail keeps &arr[lo] in a
    register, one instruction longer), fn_80027CD8 186, fn_80028A98 154, fn_80029F4C 201. 26B50/27CD8/29F4C
    normalize with a C stand-in (asm_guard); measured with game/vecnorm.h: 26B50 3, 27CD8 120, 29F4C 185. IntSwap
    and fn_80027158 are inline (retail inlines one level of the recursion). Inlines LightColorSave/Restore.
  - u_8006C604: fn_80073E80 69, fn_80075560 81, fn_800758E4 371, fn_800769A0 411 (by position; instruction diffs [newer: p89]
    are few: PlayerQueryName store order, String dtor test, register numbers). Scoped auto_inline off around
    PlayerResetGunTimer (retail calls it from fn_800769A0); this also improved MotionInput/Brake/Path/Sway.
    Inlines PlayerGroundVelocity (block twice in fn_800758E4) and PlayerResetTurnRamp (four stores, four uses).
- 2026-12-22 opus-1 p38 (Phase 1 first drafts, five units stay NonMatching; report fuzzy %):
  - u_800C6E8C: fn_800C8564, fn_800C94E4 match; fn_800C8944 99.48 (registers: bitset size, third loop),
    fn_800C8F6C 99.45 (one extra `mr r0,r3; mr r27,r0` after fn_800C7E80). Fixed the inverted handle test in the
    ActorSetup inline (fn_800C7E80 89.76 -> 91.27).
  - u_800C5028: fn_800C5210, 5E9C, 5FB4, 60C4, 6200 match; fn_800C5920 / 5A44 99.59 (r30/r31 saved view vs table;
    declaration orders tried, only a register-only helper gets closer), fn_800C5B6C 99.87 (r30/r31).
  - u_800E48A0: fn_800E6AD4, fn_800E75C0 match; ActorUpdate 97.7 (anim/mtx r28/r29 swapped, one struct copy);
    ActorInitBase 99.1 (one `mr r0,r3` temp; string offset). It reads a Vec3 that nothing sets (v[1], passed to
    fn_801D5810): retail does. fn_800E6D88 97.9 (struct copy word order), fn_800E708C 99.8, fn_800E7214 99.6
    (one `mr r0,r3` temp; a ModelBoneFlags(int model, int bone) inline gets 19 diffs but also not it: not kept).
  - u_8025ECF8: fn_802600AC 98.3, fn_80260788 99.0 (registers only: retail keeps the actor in r26). Keeping the
    node position in an IVec3 took both from ~250 diffs to ~60.
  - u_801DE7A0: fn_801DE7DC matches (returns the trail handle).

- 2026-12-22 opus-1 p36 (Phase 1 first drafts, 22 functions, six units stay NonMatching; report fuzzy %):
  - Script: fn_80084EF4 99.99 (string pool offset only), fn_80085150 93.9 (same size, register allocation),
    fn_800857A8 77.7 (4 bytes short; retail addresses a pooled .bss base that extern data cannot give).
  - u_800B5028: fn_800B8ED0 / fn_800B912C 98.9 (FPR numbering), fn_800B9528 97.1 (cmplwi/cmpwi: fn_800BA7FC
    returning int fixes it but drops fn_800B5028 and fn_800B5E10), fn_800B98F8 92.5 (register allocation; its
    slot-init body repeats fn_800B969C).
  - u_800F396C: fn_800F4ACC 89.3 (scheduling), fn_800F6264 90.4 (retail unrolls the zone reset two per pass),
    fn_800F68AC 80.6 (register assignment). Definitions need extern "C" (callers and symbols.txt are unmangled).
  - u_800EEFAC: fn_800EEFAC matches, fn_800EF19C 99.3, fn_800EFD80 91.5, fn_800EFF88 92.9, fn_800F016C 86.8.
  - u_8012E648: fn_8012E648 matches (it compares a `==` result with hash 0x9B934DE4, so that branch is dead as
    compiled), fn_8012EC3C 96.9, fn_8012FB54 98.3, fn_8012FFCC 97.6. Not tried beyond the first draft.
  - u_800C6E8C: fn_800C725C 92.9 (retail keeps a separate loop pointer, so the slot clear may be an inline),
    fn_800C748C 90.5 (a and &a->memFlags swap r30/r31), fn_800C7E80 89.8 (ours also keeps record+0x130 in a
    register across memcpy).
- 2026-12-09 sonnet-4 (p3): u_80150300 HostTypeMsgB matched (switch case labels were attached to the wrong bodies: retail 0x20EE36 is the 4/5 branch, 0x239807 joins the fn_800CB8BC group; bodies in order 0x1B83833F, 0x20EE36, group). HostTypeUpdateK 79 -> 22 (the String lives in an inner block with its dtor before the `if (text != 0)` use; fn_80120AC0 is StatSet(float, ...) so 0.0f not 0.0; fn_80116DC4 returns Actor*; `if ((s->f24 = s->f24 - a->dt) <= 0.0f)`). Left: retail's object at r1+20 is both the 0x41E message's 4th word (stored 0 at offset 0, read back) and the ctor/dtor object (8028C500 / 8028B9C0), i.e. its first word is a plain field, not String::mData (+4); plus the doubled dtor null check (known). HostTypeEnter0B (15) is only r30/r31 numbering (a vs id swapped; two declaration orders tried). Not touched: u_801CC6D0 (frame 176 vs 112, retail saves f30/f31: inlined VecNormalize, blocked on the asm helper), u_8020A650 TriggerModeSounds (retail loads Vec3 as f2=x,f1=y,f0=z then stores; `local = *vec`, brace init, pointer helper all worse than the current Vec3Init(x,y,z), which loads z first), BuildModel (frame 7808 vs 7728, retail keeps delta/axis Vec3 in stack temporaries at 204..224(r1); same VecNormalize dependency), u_8018D2D4 DrawSprite (retail computes all four x0/y0/x1/y1 before Draw2DBegin; ours defers three of them past the call, declaration/assignment forms tried), DrawAll (FPR numbering; `0.0f < f478` fixes the load order but flips the compare), DrawBeam (retail has one more live FPR, f15). u_801B8FC0 not retried (recorded failures above).
- u_801B8FC0 (33/35): besides the two shapes in section 4, `.sdata2` pool order (retail 0.0, 1.0, 255.0, 0x4330 double, 150.0; ours puts 150.0 before 1.0). Data splits are in place. [p116: pool now exact, 34/35, only the doubled null check is left]
- u_8013A3D4 (28/28 NonMatching): `.sdata2` pool order needs a dead-stripped function (1.0f, 0.0f, int->float before DrawWorldQuad); body unknown, so invented code. Rejected 2026-11-21. [p116: try dropping `inline` from the helper that uses these constants, see docs/matching-tricks.md p116]
  (`DrawUpdateScreenScale__Fv` is really `__sinit_u_8013A3D4_cpp`.)
- u_800F9458 cameras (19/19 NonMatching): `.sdata2` 0x4330 double order needs a dead-stripped earlier function. Rejected 2026-11-26. [p116: same idea]
- u_8007EE68 (14/14 NonMatching): the font glyph bitmaps (lbl_80395278..lbl_80397DE4, ~11 KB) are game data (user rule 2026-11-29); `.data` is 8-aligned so sFontDefs lands at 0x80397E90 instead of 0x80397E8C.
- u_8028A8D4 (u_8028A77C family): `~ScreenEffectSlot` placement at 0x8028B258 (see open decisions); on GC/2.0.
- 2026-12-09 sonnet-3 one-or-two-left sweep (no source change, all five units stay NonMatching):
  - u_8028A8D4: ReserveAndCopy (12) is the inlined BufferReserve ranking `want` r28/`store` r26 where retail has store r28,
    old r27, want r26; all 6 declaration orders of want/old/store and 3 other forms leave it at 12 (Insert, fn_8028B5FC unaffected).
    ScreenEffectMemFill (6): retail jumps over a trailing block `clrlwi r5,r5,24; b tail` placed after the loop; for/while/do-while
    tail forms, fill hoisted to a function-scope local and `size--`/`--size` forms give 6 or worse.
  - u_8018424C: using the approved include/game/vecnorm.h VecNormalize in fn_80184A70 takes it 87 -> 7 (only d f3 vs f8 and
    normal.x f4 vs f3); fn_80184BCC has the same shape (normal.x r9 vs r5, d r5 vs r9). All 24 local declaration orders, d declared
    at first use / in the condition, dot written inline, const params, swapped dot args and removing `t` did not change either.
    Not committed (asm helper only allowed once the unit fully matches).
  - u_802D8C7C: FollowStateEnterClear/UpdateActorState are exactly the recorded `li r4,N` before `addi r3,rA,624` shape; nothing new.
  - u_802B9088: RideInit/RideUpdate are the recorded switch-tree shape (retail: beq 1 / bge / cmpwi 3); opus-full-A9 forms exhausted, nothing new.
  - u_802D3090: fn_802D35B8 retail loads the trail pointer into r4 and copies to r31 after the dtor-argument load (single null test); [p116: solved, unit linked]
    ours has an extra `beq` from the dtor's own `if (this)`. `delete` via a local, assignment in condition, explicit dtor/operator
    delete and spelled-out TrailDestroy+VFree all stay at 4 or get worse. fn_802D3090 (16): only FPR numbering around the
    Clamp01 turn-rate block (tz/tx f5/f6 vs retail f6/f7); 6 declaration orders and 5 expression-order forms give 15-16.
- 2026-12-09 sonnet-3 p3 (cheap fixes, 5 units, all stay NonMatching):
  - u_80125DE4 (3/7 -> same count, but PickupKeyMessage 301 -> 3 diffs): case order in source must be 0x405, 0xC14, 0x41E, 0x41D;
    0x41D is an inlined int-returning helper (`if (KeyConfigure(...) == 1) return 1;`, which is why retail's tail is `cmpwi r3,1`
    and the params stay live: r23-r31); inside it `switch (data[1])` (signed, lis/addi/cmpw) with 0x9BD4EF06 first in source, and
    the query!=0 arm first. 0x405 uses `((KeyMsg*)dataPtr)->target` without a local (retail reloads 4(r27)), query!=0 arm first,
    send()!=0 success arm first, flags test as `(int)(flags >> 24) == 2` (srwi+cmpwi). Stack: the 0x400 reply message is 0x20
    bytes (CW sorts address-taken locals by size, so KeyResultMsg's size decided every offset). Remaining 3: the 0x405 query
    reg (retail reuses `a`'s r25, ours r23) and the string-pool offset (+231 vs +0 and +278 vs +47: retail's .rodata has the 71-byte
    POSSESS table plus HOST_KEY_*/"Base Shield Key"/"Shield Key" before the first string, so this unit NEEDS a `.rodata`
    split starting at 0x80345990 (file strings only start at +231) and `.data` 0x8039F568/0x8039F610 + `.sdata` 0x804D2E30..;
    also explains PickupKeyUpdate's 37 (every lis/addi of ScreenPrintf strings and the `lwz r3,-30444(r13)` order).
    PickupKeyInit 326 -> 177: the first QueryMsg lives in an inner block (String ctor inside the if, `lbl_804D4CD8 = 1` after the
    dtor), `switch (*(int*)info) { case 0xBA60EF56: <rest>; break; default: return 0; }` (lis/addi/cmpw, default placed after
    the body), result written before unk8, FxSpawnMsg 0x20 and HitMsg 0x2c bytes (frame 256 -> 272 now exact). Open: stack slot
    order (retail hit8 m2 20 m1 36 inl52 probe84 q108 fm140 hm172; ours m2 8 m1 24 hit40 inl52 q84 fm116 hm148 probe176;
    all 1440 declaration orders of probe/hit/m1/m2/hm/fm leave 175-181) and String/answer regs r27/r28 swapped.
    PickupKeyCmdMsg (335, frame 272 vs 288): retail converts all three pos floats (fctiwz) before `d->unk10 = 0`, d=r30
    count=r29 pos=r27; not found.
  - u_8024CAA0: CamRailUpdate (30) is one expression: retail `(id*fe8)*fc` as `fmuls f5,f5,f4` with fe8/fc loaded early; ours
    `fmuls f0,f4,f1`; 7 forms of the product and all 380 statement moves in the msg block give 29-31. ScannableRailMove (139):
    actor/obj param regs swapped (retail obj r28, actor r27), 0x407 message build order differs (retail interleaves the
    f0 converts with line->dx copies), f28-f31 numbering; not attempted further.
  - u_801FCA4C: FearRivetDraw (7) is only the load order of `unk14`/1000.0f/unkC4/255.0f around `li r0,0`; alpha forms
    (255*x, x/1000*255, *0.001f, u8 alpha) give 7 or worse. FearRivetUpdate (742) not attempted (too large for a cheap fix).
  - u_80230504: ExtraTrailUpdate (17) is register-only (r4/r5 swap in the loop). ExtraTrailApply (388): retail frame 176 and saves
    f28-f31 (ours 144, f30-f31), i.e. the VecNormalize/FastSqrt helper shape; waits on that.
  - u_8017D794: fn_8017DCBC / fn_8017DF34 / fn_8017D794 are dominated by register numbering (f/r) and .sdata2 pool order; not attempted.
- u_8029B070 (23/23 on GC/2.0): end-block order; `-sym on` fixes part of it but is NOT YET approved.
- u_8008DCDC: array-dtor position; `-sym on` fixes it but breaks u_8015AA24 project-wide.
- u_8026D428 (ODE collision_std, 34/34, GC/2.6, ODE order + -inline deferred): its 3 out-of-line inline copies
  (MatMulVec, SqrtFloat, MatTransMulVec) land after dBoxBox; retail has them at file end. No compiler reproduces it.
- u_8027BD5C (ODE util.cpp, 2/2): .sdata2 pools 1.0f and 1/6 before 1e-4 on every compiler; retail has 1e-4 first.
- u_8017EC24 (HydraSpit, 17/17): .sdata2 0x804D8270-0x804D8298 has two 4-byte gaps the source doesn't produce.
- u_8022A180 (23/24): fn_8022A180 is 19 diffs with the asm helpers (scratch ~/geist-work/ds/opus-full-C37-tools/), C committed.
- u_80230504 (5/7), u_8020A650, u_801CC6D0: wait on the VecNormalize/FastSqrt helper plus their other functions.
- u_8016A774 13/13 (opus-1 2026-12-12): flip blocked only by linkage: our callers need AnimTrackStop(char*, int, int, int)
  and AnimTrackStart(int, u32, u32) (an `int` first param / `int` handle+key changes SltUnload by 84 and SltLoadData by 28
  diffs), but symbols.txt has AnimTrackStop__Fiiii / AnimTrackStart__Fiii (u_80080F88 guesses; both 200+ diffs there, and
  AnimTrackStop's first param goes to fn_8003C008's `const char* name`). Needs a Lead/user OK to rename those two mangled
  names (u_80080F88 + symbols.txt); data and splits are already in place.
- u_80254F54 43/44: GunHostState13Enter 21 (register-only, shares an inline with fn_800E8760).
- linkObjSys 22/23: boundary first (`.text` starts at 0x802126C8; the HostRide tail 0x8021399C-0x8021427C is another file).
- SAM.cpp 12/13: SAMReadCallback r28/r29; data ready (`.sdata` 0x804D2BF0-0x804D2C28, `.sbss` 0x804D49F8-0x804D4A10, `.bss` 0x80453700-0x80455780, `.sdata2` 0x804D7178-0x804D7180).
- u_802C8900 2/5 (Lead TODO before a flip): `.rodata` pool 0x8034BF90, `.data` 0x803C4FE0-0x803C5050, `.sdata2` 0x804DAEC0.. splits; convert lbl_804DAE* externs to literals.
- u_80268780 / u_80268528: boundary TODO (HermitSpitMsg 0x80268780-0x802690C8, HermitSpitAmmo 0x802690C8-0x802698D0, Sensor 0x802698D0-0x8026A0F0).
- Largest undrafted units: FearActor (one file, 55/128), ModInfo (53/133), u_8009DE94 (42 shared math/AI helpers keep `fn_` names until relinked).
- u_801E0EDC fn_801E0EDC (2 diffs, y/z store order swapped; 2026-12-06 sonnet-3): not flipped. Tried inline VecScaleTo store orders (all 6 permutations), local decl orders, direct stores, Vec3 temp + struct copy, struct return, references, `s * x`, const s, named inverse local, hand-inlined in caller. Best stays 2 (natural x,y,z stores gives 6: loads reorder).
- u_80180868 fn_80180868 (4 diffs, 0.3f const in f2/m00 in f1 vs retail f1/f3; 2026-12-06 sonnet-3): not flipped. Tried s expression order/local/decl order, s before h or MtxSetEuler (65), Mtx33Scale/Scaled inlines, `m = m * s`, loops, pos copy forms, split AssetFind, const k. All 4 (or worse).
- u_800448D0 MeshDeferPrim (211 -> 198 diffs, 2026-12-09 sonnet-3): vertex copy is a struct assignment (`dv[i] = verts[...]`, word `lwz/stw` for the colour; the old per-field inline gave byte copies, a u32 union only a workaround). Left: retail keeps the triangle loop as a `mtctr` loop with the destination recomputed per iteration (`mr r4,r8; mulli r0,r4,24`, only the two s16 index arrays strength-reduced) and hoists four `li 0` before the second switch; ours fully unrolls the triangle loop. Tried: for/while/do-while/!=/<=, s16 and unsigned counter, per-vertex inline taking `i`, inline run-copy helper for strip/fan/linestrip, byte-offset and `copy + 1` destination forms, local pointers (all 198 or worse; do-while 176 but not a ctr loop). [p89: solved, 0 diffs, see the p89 entry]
- u_80210D80 PerturbDirectionRandom (170 -> 108 with asm helper, NOT committed: asm_guard rejects VecNormalize in a NonMatching unit, 2026-12-09 sonnet-3): retail is two VecNormalize sites (`Vec3 r; VecNormalize(&r, &r)` and the in-place one on `out`), not a C sqrtf/1/x normalize. With the helper: size is right (0x2d4 vs 0x2d0) and left diffs are float register numbers in the third rand expression/fabs block plus the `out` parameter: retail keeps `out` only in its stack slot (`stw r3,8(r1)` at entry, reloaded into r5 after the first site, one extra pointer copy at 0x18, slots ascending 8,0xc,0x10,0x14,0x18,0x1c) while ours keeps it in r30/r31 and allocates the second site's slots first. `Vec3* o = (Vec3*)out` used for the stores makes `o` memory-resident (matches the entry store) but at slot 0x1c, and the float colouring is still shifted (128). Scratch copy of the 108-diff source: ~/geist-work/ds/sonnet-3-scratch/u_80210D80.vecnorm.cpp, re-derive with `Vec3 r; r.x/y/z = RandomComponent(); VecNormalize(&r,&r); ...; VecNormalize((Vec3*)out,(Vec3*)out);` and `#include "game/vecnorm.h"`.
- u_802690C8 HermitSpitAmmoFire (475 -> 45 diffs with the asm helper, NOT committed: asm_guard rejects it in a NonMatching unit, 2026-12-09 sonnet-3): the old local C VecNormalize (`__frsqrte/__fres`) was wrong; retail uses the shared asm VecNormalize (copy the body from include/game/vecnorm.h, this file's own Mtx34 clashes with game/types.h). Other findings: delete the unused `sActionNames` array (it shifted the type descriptor to lbl_803C0238+0xfc instead of +0xd8); `ang.z += 5.0f*(rand()/32767.0f) - 2.5f;` must come before `ang.x = yaw;`; `AmmoType* type = &sHermitSpitAmmoType; AmmoTypeHash(type);` fixes the h/s register swap in the name hash but makes the name load go through r8 instead of `216(r31)` (1 diff; the global form has the load right and h/s swapped, 10 diffs). Left (all float register numbering, same instruction stream, size 0x774 = retail): ang.z/jitter constants (retail magic double f2, 5.0 f1), the cone expression constants (7800/3800 f0/f3, sub f4), the facing-normalize 0.0f/fabs registers (f1 vs f3), and the hit-message field/constant order. Expression rewrites of these (operand order, temps, split statements) all gave the identical 45. Scratch copy: ~/geist-work/ds/sonnet-3-scratch/u_802690C8.asm45.cpp. [p116: solved, unit linked]
  2026-12-09 opus-1: committed (0501a89b, C normalize still, so main stays 475) sActionNames removal, the jitter order,
  `inline float RandUnit() { return rand() / 32767.0f; }` (as in u_802CED5C) for all three rand() uses (fixes the jitter
  float regs, -7), and hit stores `source, damage, kind, unk4C` (fixes the whole hit block, -13). With the asm helper:
  35 (scratch ~/geist-work/ds/opus-1-tools/p2/u_802690C8.asm24.cpp). A no-op cast `AmmoTypeHash((AmmoType*)&sHermitSpitAmmoType)`
  (or `EffectTypeHash((EffectType*)&...)`) fixes the hash h/s swap AND keeps the 216(r31) load (-11 -> 24) but is a
  register-only cast, NOT committed; every StrHash shape from other units and AmmoTypeHash bodies gave no change.
  Left at 24: cone expression float regs (7 words; tried temps, Lerp inline in 4 forms x 0.5 sides x Ratio inline,
  CosHalf inline) and the first (facing) VecNormalize: retail 0.0f in f1 and asm x in f3, ours 0.0f f3 / x f4 (17
  words; tried FlatNormalize inline (62), VecDot inline, compare reversed, float local decl order).
- Shadow2 (opus-1 2026-12-09): fn_8009D5E4 is the compiler's `__arraydtor$5` for sShadowModels (udiff 0 ERR is only the
  name; DataStream's fn_8017D714 is the same case and links Matching). ShadowFillTris 11: retail keeps dl in r22 and p in
  r21 and loads p[25] before p[12]; no change from a/b/c order (all worse), index locals, `prim->dl + k*13`, const p,
  DL_INDEX as inline/int/swap forms, step if-form, hoisting step/p/a/b/c to the top (all 360 orders), 720 top decl orders.
  ShadowTransform 51: skin loop has retail w in f2 (ours f0) and l in r8 (ours r6); no change from MtxAddScaled inline,
  column loops, w at top, src before w; removing w/src locals is far worse.
- u_8029A5E4 (opus-1 2026-12-09): fn_8029A5E4 12 -> 6 by storing ctx[1] before ctx[0] (15c48eb3); left: the ctx[1]
  load goes through the param reg r4 instead of r30 (original order instead has only the fn_80183DD0 address scheduled
  late). Prototype variants (int flags, void* cb, C++ callback, Projectile* param) no gain. fn_8029A914 27: the
  HitMsg407 copy temps start at r29 (retail r31, then r12..r5, r29/r28); decl orders of m/damage/kind, damage outer, m
  outer, u32 kind no gain. fn_8029AC60 8: retail ranks `off` above the Count() magic and 0x43300000; operator[]/Begin()+i
  forms, unsigned off, while loop, off in body no gain.
  2026-12-12 opus-1 p14: fn_8029A914 27 -> 0 by calling the hit object through hitInfo.obj
  (`((Hit*)hitInfo.obj)->msg(0x407, &m)`) instead of through the stored copy m.target; a `Hit* hit` local is worse (72).
  Struct copies of pos/normal and VecToInt for vel: no change. fn_8029A5E4 (6) not retried (studied).
- u_800DE0C4 SaveCommand (21 diffs, register-only; opus-1 2026-12-09): the only difference is `arg` (and the case-1 `name`
  web that shares its register): ours r30, retail r28. Every other register matches (base r31, blk r30, data r29, key
  r28, end/slot r27, used r26, i r25, hdr/entry r24). arg is popped last and in ours takes r30 (blk's colour, no overlap);
  retail keeps it off r30 and r29 as if arg overlapped blk and data (the collect loop), yet no retail instruction uses
  arg/name after the strcpy. Diagnostic: with the loop or the whole collect inline removed, arg still takes r30.
  ~136 earlier variants (~/geist-work/ds/opus-1-tools/o3/, cv1-10, all local/inline/declaration orders) plus this pass
  gave nothing better. Open question: what makes a parameter's colour skip two free registers.
- u_801E14E8 BarrierActorMsg (16 diffs, was 18; opus-1 2026-12-09): case 1 now uses the function-scope `result` instead of
  a shadowing block local (fixes its r28/r29). Left: (1) case 0x405, 3 words: retail copies `result = hit` (`mr r28,r29`)
  BEFORE the `beq` with both values kept apart; every unconditional form (`result = data[4] = hit`, separate statements,
  hit in the inner block, int/u32/long/unsigned result) coalesces them (396, one word shorter); a `bool hit` gives the
  right placement but adds `clrlwi.` (18). (2) case 0x40A, 8 words: the String temp `&q.result` must be r31 and `target`
  r29 (ours swapped); declaration orders of all function-scope locals (72 perms), `target` as block local/inline local/
  `int* data` inline parameter, out-parameter and open-coded query block all fail (the open-coded block moves the dtor,
  386). (3) case 0x409, 5 words: `beh` r28 vs r29; it stays r28 whatever else is removed (diagnostic: any single case
  deleted), function-scope `beh` no change. `const void*` data parameter: 18 (worse).
- u_80158C3C fn_80159554 (87 diffs, FPR crowded regime with one spill; opus-1 2026-12-09): all 18 FPRs are live in the
  loop. Retail spills pz and keeps px/py in the lowest registers (f15/f16, reusing lift/spreadY), with the spreadZ 0.0
  at f26; ours spills the hoisted (int)fabs(spreadZ) and ranks px/py/pz high (f25-f23), 0.0 lowest (f14). Retail also
  hoists the four fabs in the order spreadY, spreadX, velSpread, spreadZ (ours X, Y, Z, V). Declaration order of every
  local (px/py/pz, spreadZ, angle, p/v/x/y/z at function scope) changes nothing; `pos[i]` read in the loop is not hoisted
  (298), `RandSpread(0.0f)` literal folds the fabs (286), `o[3]` copy array 87, RandSpread taking the int with the
  `(int)__fabs()` in the caller 87, no float cast on the return 87. The allocation looks fixed by the loop's IR, not by
  declarations; next step would be the hoisting order (why spreadY's fabs comes first in retail).
- sonnet-4 2026-12-09 (partly matched units, all still NonMatching):
  u_8003B98C fn_8003C008 (4 diffs: StreamOpen inline writes `lis r4; li r3,1`, retail `lis r3; li r4,1`): slot via
  `&slots[i]`, `(StreamSlot*)lbl + i`, slot declared at function scope, no `slots` local, slot assigned before the
  `inUse` test: 4 or worse (178). fn_8003BAD0 (168): retail builds `state` late (after stmw) and ranks
  budget r25 < read r26 < half r27 < i r28 < stream r29 < state r30; moving `state` into the loop (`&lbl[s]` or for-header
  increments) and reordering all locals changed nothing useful (168-176).
  u_8012BC04 MineMsg 127->118 (kept): the second PlayerGetPossessor call is one result reused (`player = ...;
  fn_80163854(player, player + 0x1508, hud)`) and the `(u32)arg >> 24 == 0x13` tests need an `(int)` cast on the shift
  (retail cmpwi). Remaining diffs are only the callee-saved ranking: retail state r31, info r30, data r29, arg r28; ours
  arg r31, state r30, info r29, data r28 (declaration order of d/g/busy only moves it to 108 with d r29). MineCreate (34):
  retail shares the stored constants with the call arguments (li r7=2000, r6=800, r5=-1, r4=1 used by both the stores and
  fn_800F80DC); passing `d->unk24/unk28/unk1C/unk14/unk8` gets the registers right (22) but adds reloads; named locals or
  file-scope const ints are not accepted shapes and gave 34 anyway.
  u_801BE008 fn_801BE690 (93): retail keeps a separate copy of `o` (r28) for the inlined RegLeave while ours merges it
  (stmw r27 vs r28); early return / no outer if / locals for type and arg1C: 91-93. fn_801BE008 (80): second d -= pos block
  retail converts y,z,x and stores y,z,x but loads d.x,d.y,d.z up front; statement order permutations give 79-82.
  u_8022CE78 fn_8022CFB8 (14): only the `VecScale(&t, g, 1000)` + `VecAdd` load order (retail loads g.x,g.y,g.z, then the
  constant; ours y,z,x); `s * v->x` 13, compound `+=` without `t` 258. fn_8022DD5C (33): retail reuses the same
  registers for both QueryGet inlines (query r31, target r29, p r28); ours gives the second inline fresh registers.
  u_8028C54C HostRideBMsg (15): retail keeps `actor` in volatile r5 with a separate r31 copy for HostRideBPlayQuery/0xC04;
  ours puts `actor` in r29, so something uses `actor` across a call in ours that retail does not.
- opus-1 p3 2026-12-09 (unwritten functions; all three units stay NonMatching):
  u_80150300 fn_80152990 (host motion, 0 -> 854): written after RideAction2Animate in u_802BF114 (same shape); the
  ground probe (0x400 owner query, 0x420 actor list 0x381B348D, ModelBoneHitSphere loop, fn_8001F718 with filter
  fn_80153A64, -999999 when nothing) is an inline used 3 times. Fixed: clamp `float x = rot.x; float limit; x < -limit ? ...`,
  TurnRate inline (as TurnRate2), Query inline (as Credits). Left: (1) CW hoists the six `(int)&local` arguments of
  ModelBoneHitSphere__Fiiiiii out of the probe loop (r20-r25), retail rematerialises `addi` each iteration; pointer
  parameters stop the hoisting (839) but the symbol is Fiiiiii; wrapper inline, u32/long casts, array form, block-scoped
  locals: no change (u_80221100 has the same call shape). (2) frame 0x3D0 vs 0x410 and stack slot order. (3) `rot.x * 0.5f`
  / `* 1.75` load order (both operand orders tried).
  u_80127D80: fn_80128310 matches (0); fn_80127D80 16, register-only (loop counter i r19 vs retail r18, the strength-
  reduced entries pointer the other way round; i at function/block scope, before the messages, `id` reused, a BotId
  inline: all 16). QuerySet inline = BotQuerySet body (BotQuerySet still matches). fn_80127274 (547) not touched.
  u_80181644: fn_80181DDC 845 and fn_80182BB0 780, both the retail instruction count. fn_80182BB0 is the second half of
  fn_80181DDC (a shared inline is NOT inlined by CW at this size, so the body is written twice). ClockEmitParticlePageFromInts
  (0x802899B8, FPiPiUc) is called with a 4th argument (r6 = projectile) in retail: its signature in u_8028865C is
  probably short one parameter (not changed). Left: hit/ctx stack order, `>>24` srwi vs rlwinm, msg field store order.

- sonnet-3 p5 2026-12-10 (permuter clean ports + partly matched units):
  Permuter ports (docs/permuter-clean-ports.md): only u_800886C8 fn_80088FB0 ported (local `handlers` table pointer).
  The other eight clean wins all need a copy chain, a comma operator, a one-use inline, a duplicated `q = p + 2`, or change
  semantics (HostTypeEnter0B); not ported.
  u_802B7120 ActorQueryHandler802B79DC: MATCHES except one string-pool offset (`"\n"` at +82 in the retail pool, +10 in ours;
  settles when the earlier strings of the unit are written). Fixes: the four case hashes had a lis/addi sign slip
  (0x9299D7A4, 0x8D0DBDD3, 0xBEC9C197, 0xF085E6C4), case order as in retail, the real 0x14-byte String (local class with
  mData/mLength/mStore/mOwned and a declared copy ctor; `const String& out = fn_800225C8(..)` binds the return slot),
  Actor +0x270 as a union with a FollowBlock overlay (entries[25]; no `mem` pointer local, index/entries read through `a`),
  `(float)a->vitals->max` signed (no unsigned cast), SetDamageReply takes `const float&` (constants loaded lazily).
  u_800D14A8 ZoneActorSetup (54 diffs): retail calls ZoneInit (0x800D1900) from it while ZoneInit has ZoneListInit inlined.
  A `#pragma auto_inline off` right before ZoneInit's definition and `#pragma auto_inline on` after it makes it match, but the
  audit's scan_fakes rejects `auto_inline on`, so it was not committed at first; committed 2026-12-10 after the user approved scoped pairs. ZoneListInit itself (23 diffs: retail shares one
  `li 0` between head/free stores and the loop offset) not fixed: declaration/for-init variants tried, none match.
  u_801920B8 (IMP MELEE effect): all six functions match (reset, update, query, msg, destroy, create). NOT flipped: needs data
  splits .rodata 0x80347247-0x80347258 ("IMP MELEE"), .data 0x803A8FA8-0x803A8FD8 (type descriptor lbl_803A8FA8, to be defined
  in the file) and .sdata2 0x804D8638-0x804D8654. Shapes: `&m->shot.x` null test (as in Extinguisher), msg struct 0x5C bytes,
  float constants 200/150/180/400 are real literals, switch with an empty `case 0` for the state tree.
  u_801D4738 fn_801D77C4 (227 -> 178 diffs): WIP structure confirmed (flag-4 branch first, `hits >= 16`, `bits <= 2`, clamp
  as `s < 1.0f ? 1.0f : (s > 40.0f ? 40.0f : s)` and the same for t: float part now matches). Left: all three GeomOwnerId
  inlines keep `lwz r0,8(r4); add r4,r5,r0; b cond` out of line at the function end behind a dead `b cond` stub, while the
  fourth (statement-form) copy keeps it inline. Tried: early returns, nested ifs, id variable, if/else, for-init, while,
  Begin()/End() members, static/non-static/inline: all 178-193 diffs, none move the init block.
- 2026-12-10 sonnet-4 p6 (write unwritten functions, flip units):
  u_8017F9C0 (Hydragun): all six functions written and Matching; flipped with data (.rodata 0x80346F98-0x80346FE8, .data 0x803A8538-0x803A8568
  = gHydragunType defined in the file, .sdata2 0x804D8298-0x804D82B0). Shapes: u_802D2448/Extinguisher template; `((arg >> 24) & 0xFF) == 2`
  (cmpwi after srwi), both 0x400 reply MsgResults hoisted to function scope (q1, q2) before block-scoped QueryMsg, `short model; short tex;`
  declared in that order, symbols.txt lbl_80346F87 shrunk to 0x11 and lbl_80346F98 (0x47 table) added.
  u_801C8B6C (ASHEAVY): all six functions written and Matching; flipped with data (.rodata 0x80348770-0x803487C0, .data 0x803ACAD8-0x803ACB08
  = gAsHeavyType, .sdata2 0x804D8AD8-0x804D8AF0, .sbss 0x804D5190-0x804D5198 = sAsHeavyLastFxTick). Shapes: all `int pos[3]` arrays hoisted to
  function scope in the retail slot order (posA..posD for the shot-copy cases, block-scoped ones for the rest), `if (&hit->x)` null test with
  hit->x/y/z loads (no `float* p`) for the two small fx cases, Query case 0x6FAB23FE as `if (state==1||state==2) break; return X;`.
  u_801E47D0 (credits tip screens): NOT flipped. fn_801E4AC4 and fn_801E47F0 match (both share `A == 0 || (A != 0 && B != 0)` as the
  condition around the body; an inline bool helper breaks it). fn_801E58BC is 3 diffs (the three `fmuls` operand orders `expr*h`, `h`
  is a local loaded before `v`; CW ignores source operand order here). fn_801E4850 is 62 diffs: only register numbering left (retail
  String temp r31 / query result r30, then x0 r30, x1 r29, y1 r31, y0 r28; all 6 legal declaration orders of x0/x1/y1/y0 give 62-65,
  dropping the `r` local gives 62). fn_801E4BBC (0xD00, 16 FPRs: frame drawing with Draw2DBegin/DrawVertex/DrawLine2D, three inline-looking
  quad+line blocks plus a loop of four) NOT written. Data for flipping would be .sdata 0x804D32A8-0x804D32F0, .sbss 0x804D5240-0x804D5270,
  .sdata2 0x804D8E60-0x804D8E80 (unchecked).
  u_80125DE4 (PickupKey): not attempted (out of time budget).

- 2026-12-10 sonnet-3 p7 (write unwritten functions; nothing flipped, all three units stay NonMatching):
  u_80237690 (value-tween pool, 16 slots of 0x3C at .bss 0x804A24E0, mask in .sbss 0x804D5470; messages 0x3407 start / 0x3408 stop / 0x3409 value to target):
  fn_80237690, fn_802379CC (memset + fn_80026660(0x5E, TweenMsg)), fn_80237EF0 (same-team test) and fn_80237F68 (target filter) MATCH. Renamed
  fn_80237A20 -> TweenMsg__FiiPv, fn_80237B84 -> TweenApply__FP9TweenSlotf. TweenMsg 5 diffs (only the slot address: retail keeps `addi r0,r4,lo` separate and
  adds idx*0x3C, ours folds into r4), TweenApply 29 (case 2 lerp+VecNormalize: FPR numbering only, `1.0f - t` lands in f11 vs retail f6; tried `inv` local, operand order,
  `Vec3*` local (adds a stack slot; use `&msg.value.v` twice), fn_802376BC 140 (retail keeps TWO induction variables: r31 index (dead after r24=r31*0x3C),
  r27 bit counter, and re-materialises the slot base `lis/addi` + `add r25,r3,r24` each iteration; ours strength-reduces the pointer itself. Tried u32/u8/short i,
  second counter j, slots local, bytes arithmetic, s declared outside the loop, `u32* pmask` (needed: retail keeps &mask in r30 and stores `stw r28,0(r30)`).
  Shapes that did fix things: `(float)fmod()` in the ping-pong branch, `u32 ticks` (unsigned int->double, magic 2^52), Clamp(t,0,1) inline, `PlayerTeam(a) == PlayerTeam(b)`
  with NO local (CW evaluates the right operand first), QueryGet inline (3 separate stack slots), Msg400 m + m2 at function scope, `((x >> 24) & 0xFF) == 2`.
  u_801B829C (Overlay actor): fn_801B829C (draw; needs `case 0: break;` in the 1/2 text switch), fn_801B8488, OverlayUpdate (was AiState801B84B8, it is the
  type's update: ActorUpdate(a, dt)), OverlayDestroy, OverlayInit (a->data/a->info arrays as `((int*)((char*)a->info + 0x80))[idx]`, which gives retail's
  `add; lwz 128(r)` instead of `addi; lwzx`) and OverlayMsg (5 cases 0x400/0x409/0x40A/0x41D/0x41E, `StrHash("QUERY", data[2])` as in Retinal.cpp) MATCH (6/7).
  gOverlayType (0x803AB5A0) defined in the file with the sActionNames block (needed for the `QUERY` pool offset 0x4F); symbols renamed: lbl_803AB5A0 -> gOverlayType,
  fn_801B84D8 -> OverlayMsg__FP5ActoriPvi, fn_801B894C -> OverlayDestroy__FP5Actor, fn_801B8990 -> OverlayInit__FP5Actor, AiState801B84B8 -> OverlayUpdate__FP5Actorf,
  fn_801B8A60 -> OverlayTick__FP5Actorf. OverlayTick (0x560, the per-frame callback: states 0/2/3/4, fade timers, PadPressed buttons) is written, 145 diffs: retail lays case 3's
  `if (!ok || !host) state = 4; else body` as `beq THEN; ...; beq THEN; b BODY; THEN:` (ours inverts the last test), and the QueryGet String pointer is r31/result r30 (ours swapped).
  Data splits NOT added (units not flipped). u_801E3714: fn_801E45C4 (two AssetFind preloads) matches; fn_801E4608/46A0/4738 are one loop clearing int slots[2][32]
  (outer ctr loop of 2, inner 32 stores unrolled, `addi r3,r3,0x80`); ours flattens to 64 stores (i-outer) or does not unroll (j-outer, row pointer, do-while,
  inline bank helper), 37-67 diffs. fn_801E3738/3BBC/3EA4/3F5C and the Corona drafts were not reached.

- 2026-12-10 sonnet-3 p9 (write unwritten functions; nothing flipped, no data splits added):
  u_801B829C: the real-array form for `info + 0x80` / `info + 0x30` (struct fields `float rate[20]` at 0x30, `int texture[20]` at 0x80, pad to 0xDC; also texture[1],
  [21], [100], and a local `OverlayInfo* info`) does NOT match: CW emits `addi r,128; lwzx` / `addi r,48; lfsx` where retail has `add r,r5,r4; lwz 128(r)` / `lfs 48(r)`;
  only the `(char*)info + 0x80` cast form gives retail's, so the casts stay (OverlayInit/OverlayMsg match 6/7 only with them). OverlayTick 145 -> 135: QueryGet as
  `void QueryGet(int* out, ...)` + `int seen; QueryGet(&seen, ...); if (seen == 0)` fixes the String/result register swap (r31/r30). Left: case 3's
  `if (SendMsg()==0 || (host = m.actor)==0) state = 4; else BODY` is laid out by retail as `beq THEN; ...; beq THEN; b BODY; THEN:` (ours `bne BODY` inverted last test);
  all one-instruction shifts after it make up the rest. Tried: `!a || !(h=..)`, `!(a != 0 && b != 0)`, `||0`, comma, else-if chain (139), THEN after body (B, 131), early `break`.
  u_8022BA30 (MCG gun effect, sibling of GunWithGrenade): McgReset, McgUpdate, McgQuery, McgDestroy MATCH (renamed fn_8022BA30/BAA8/BCB8/CC64 and fn_8022BF94 ->
  McgReset__FP9EffectObj, McgUpdate__FP9EffectObjf, McgQuery__FP9EffectObji, McgDestroy__FP9EffectObj, McgMsg__FP9EffectObjiiPvf); McgCreate already matched, so
  5/6. McgMsg (0xCD0) written, 18 diffs, all register numbers match: the message data is a `GunShot**` (first word deref'd for memcpy/hit), McgShotInfo is 0x24 bytes,
  case F829DB93 needs `int ret = 1` at case scope with a fall-out `return ret`, `hit = *data` before `g->unk20 = 1` in the two hit-fx cases, `short model; short tex;`
  declaration order for the 141109BD ids. Left: (1) the three `fn_8015A4AC(f1,f2,dst,&shot,0,0,0)` calls: retail loads dst (r3) BEFORE the float args (f2/f1) in 42E50A3D/24725EAA
  and after f1 in 96224FCC/315A1A7F's neighbours; ours always loads f1/f2 first (u32 dst param, void* dst: same); (2) stack slot of F829DB93's `int pos[3]`: retail 0x2c
  (between the 8FDD and 24725EAA ones), ours 0x44 (reverse source order puts it between 42E50A3D and 315A1A7F); permuting its sibling locals / hoisting it does not move it.
  Data splits NOT needed yet (needs .sdata 0x804D3470 bar colours, which is not in this unit's range: `lbl_804D3470` extern), unit not flipped.
  u_8012C5A0: fn_8012E11C (slot constructor, 1016 bytes) MATCHES EXACTLY with the asm VecNormalize from vecnorm.h (verified in a scratch edit); committed with the C stand-in
  because the unit is not fully matching (stand-in: 253 diffs, prologue saves f31 only). fn_8012DC68 (the mine's contact callback, passed to fn_8001F928 by the update) written,
  35 diffs, all stack slots: frame is 0x120 vs retail 0x160; retail reserves ~0x40 more bytes (0x30 at 0xE0 plus 12 at 0x140), exactly one more MineStick inline expansion's
  locals (data 0x30 + offset[3] 12 + msg 8), i.e. a third expansion that was optimised away, which I could not reproduce without dead code. Structure that matched: q.actor is
  re-read from the stack (no local for the toucher), `slot->f10 = slot->f10 == -1 ? q.ownerId : slot->f10`, MineTypeRec.id is u32 (cmplw), the 0x415 message is 0x10 bytes.
  fn_8012D2A8 (the type's message handler) written, 284 diffs: all after one missing instruction; retail has `mr r30,r29` (a copy of the actor for the inlined MineExplode)
  where ours merges the inline parameter (tried Actor*/void* params, local copy). MineDetonate is now `inline MineExplode(void*)` + a wrapper so D2A8 can inline it (retail does
  inline it in fn_8012CB60 x2 and fn_8012D2A8 and keeps a standalone copy at 0x8012D914); that regressed MineDetonate itself from 6 to 18 diffs (retail standalone has
  slot r30 / a r31, the inline has slot r31 / a r30: the two are different source shapes). fn_8012CB60 (update, 1864 bytes) NOT written (time). u_801E47D0 fn_801E4BBC NOT written
  (time; 835 instructions, 16 FPRs).

- 2026-12-10 opus-1 p10 (regalloc model applied to register-only stuck functions; variants compiled with
  regalloc-tools/rc.py and scored against retail by a throwaway script). Nothing flipped.
  u_801E14E8 BarrierActorMsg 16 -> 11: one function-scope `beh` assigned in cases 0x40A and 0x409 fixes case 0x409
  (beh r29). Model: beh only overlaps data (r30), so its register is the lowest one in use when it is coloured; retail
  r29 means it is coloured before the r28 values of case 0x405, i.e. earlier than a block local of a later case. Held
  in that sense, but the trigger is NOT declaration order (a function-scope beh used only in 0x409 at any of 5
  positions stays 16); sharing the variable with the earlier case moves it. Left: 0x405 copy placement (coalescing,
  not colouring) and 0x40A (retail colours the String `this` temp before `target`; target as statement, direct
  argument (41: it moves cases 2/3/4 too, so the function-scope `target` couples the cases), 6 init orders: no gain).
  u_801E3714 fn_801E3EA4: the report showed 0% because the C++ symbol fn_801E3EA4__FiPP8Particle did not pair with
  retail `fn_801E3EA4`; declared extern "C" like its neighbours -> 100%.
  u_800DE0C4 SaveCommand (21, unchanged): the 2026-12-09 lead (arg overlapping key) is wrong. Diagnostics: `name =
  sSavePath` leaves arg in r30 alone while name takes r25 (the model's lowest-used pick), so arg itself is coloured
  2nd, right after the hoisted sSave base and before every SaveCollectBlocks local; params should be last. Keeping only
  cases 1+11 gives arg r25 (late, as the model says), 1+11+12 r26, adding 9+10 r31 (first): the parameter live across
  the whole switch is a crowded node (simplify skips it, so it pops first). Retail colours it after key and before
  end, which needs blk/data/key to pop before it; no source shape found. Also no gain: 52 sampled orders of the 7
  pre-loop statements after `used = 0` and all 120 orders of the loop-head statements (arg always r30, best 22), open-coded
  SaveBaseName, the collect as loop-only inline with slot/name handled in the caller, slot as inline parameter,
  `int arg = arg0` copy, name/hdr at function scope.
  u_80127D80 fn_80127D80 (16): with the trailing `lbl_8039F714 = lbl_8039F6B0` copy removed (diagnostic) ours colours
  const 1, base, entries pointer, i: exactly the model (temps before locals). Retail with the 16-register struct copy
  has i before the pointer: a crowded-regime effect, out of the model; 9 declaration orders of both case blocks: 16.
  u_8029A5E4 fn_8029AC60 (8): retail colours `off` before the hoisted 0xAAAAAAAB and 0x43300000; ours after them. With
  `(*a)[i]` / `Begin() + i` the strength-reduced temp is also coloured after them (9). Model: temps last created
  first, so retail's off is created after the hoisting; no source shape found.
  u_80230504 ExtraTrailUpdate (17): only volatile r4/r5 (record pointer vs `time`); the model does not cover volatile
  registers. s16 local for time (185), loop increment order (18), open-coded RecTick (17).
  u_8028C54C HostRideBMsg (15): not a colouring problem. The `mr r31` copy exists only because HostRideBInfo reloads
  `*(Actor**)data` (with an Actor* parameter or `m->actor` the copy vanishes, 568); retail uses that copy for
  `actor->f904` after OwnerId, ours rewrites that use to the outer actor, which then needs r29. HostRideBUpdate /
  HostRideTick (2): the known `li r4,9` before `addi r3,r30,624` scheduling shape (section 4), out of model scope.
  u_8022CE78 fn_8022DD5C (33): retail's fresh-register order is r31 {query1 this, query2 this, &hosts[slot]}, r30 first,
  r29 {target1, target2, second}, r28 p, r27; ours r31 {query1 this, target2, second}, r30 {first, target1}, r29 p.
  Declaration orders (6) and McgWeaponMotionSetup open-coded with 720 declaration orders: 33.
  Not reached: fn_80159554, TweenMsg, fn_8029A914, HostTypeEnter0B, MineMsg, HostRideMsg.

- opus-1 p11 2026-12-10 (regalloc study, crowded regime + temp order; docs/regalloc.md "Crowded regime" / "Temp order in loops"):
  u_8029A5E4 fn_8029AC60 8 -> 0 (`(char*)a->Begin() + i * sizeof(Vec3)` instead of the `off` induction variable: an
  unsigned-scaled SR temp is created after the hoisted constants, so it is coloured before them). Unit stays
  NonMatching (fn_8029A5E4 6, fn_8029A914 27).
  u_80127D80 fn_80127D80 16 -> 0 only with the two loop cases moved into new one-use inlines (KeysShow / KeyLinksShow;
  inline locals rank above the signed SR pointer, caller locals below); the unit then matches 4/4, but new one-use
  inlines are against the rules, so NOT committed: patch in ~/geist-work/ds/regalloc-tools/p11/u_80127D80.inline-match.patch
  for a Lead/user decision. Not a crowding case (loop degrees <= 12).
  u_800DE0C4 SaveCommand 21 (unchanged): `arg` is crowded (degree 25 >= 18); blk/data/key/used/i sit at exactly 18.
  Retail needs blk/data/key crowded as well; key/data/blk declared first 52, `sSaveKeys[i]` 50, `ok`/`len` copy
  locals 21 (copies do not count). fn_80159554 not attempted (spill choice, not colouring order).

- opus-1 p12 2026-12-11 (one-function-left units; nothing flipped):
  u_801B829C OverlayTick 135 -> 8 (committed): `OverlayHost* host = 0; if (SendMsg(d->unkC, 0x400, &m) != 0) host = m.actor;
  if (host == 0) state = 4; else BODY` gives retail's case-3 layout except retail has no `li r30,0` and threads the SendMsg
  failure straight to THEN (`beq THEN; lwz; cmplwi; beq THEN; b BODY`). Not it: if/else assigning 0 (137/138), ternary
  (147), `(a||b) != 0` / fail flag (339), ternary inside the condition (339), goto into the then-block (135), cse'd
  `m.actor` test (135), new inline returning the host (159; tried as a probe only), permone 450s (only a wrong-semantics hit).
  u_80180868 fn_80180868 4 -> 0 ONLY when the scale expression is written once per element: `place.rot.m[r][c] *= 0.3f *
  host->scale;` x9, or a `for (r = 0; r < 3; r++)` row loop with the expression in each of the 3 statements. The CSE'd
  temp is then created after the m00 load, so 0.3f takes f1 and m00 f3 as in retail (unit 2/2 then). Not committed: it
  writes the expression more than once (rule); a macro `M33SCALE(m, expr)` in the original would give this. Patches:
  ~/geist-work/ds/opus-1-p12/u_80180868.expr9-match.patch / .rowloop-match.patch. With a local `s` (row loop, Mtx33Scale,
  Scaled) it stays 4. Lead/user decision. (Scaled and Mtx33Scale in the file are unused leftovers.)
  u_801E0EDC fn_801E0EDC 2 (unchanged): all 36 compute x store orders of VecScaleTo (best 2: the last two stores come out z,y
  whatever the source order), brace-init Vec3 (38), unrolled array loop (13), v at function scope / early return / inv
  local (2-6), array/ref/non-const forms of the natural order (13), permone 400s: no improvement.
  linkObjSys LinkNodeCheck 6 (unchanged): retail colours d.x/d.y after the a.y/b.y loads (f4/f5). float dx/dy/dz (10), d
  first (6), yxz/zyx/xzy orders (6-10), rowA/rowB at inline top (6), `4.0f < fabs` (12), separate ifs (66), pos pointers
  (6), expressions inside fabs (15).
  u_801D8134 fn_801D81F4 (PropsSpawn) 38: retail order const r31 > r r30 > o r29 > SR temps > i, exactly the doc's temp
  order; ours puts the hoisted `(int)fn_801D85F8` after the SR temps. `PropRec* r` declared before `o` gives 30 (r30
  coincides, o/r relative order then wrong; not committed); while/!=/unsigned i/&fn/`sObjs + i`/a `cb` local: 38-42.
  u_8018B31C fn_8018B3B0 64: two `VecScale(&t,...); VecAdd(&launch.vel,...)` blocks load y,z,x where retail loads x,y,z
  (same rotation as fn_801E0EDC); 36 temp/store orders of VecScale: best 62. Rest: FPR numbering in the int->float blocks
  and an r27/r30 swap (charged ? 150 : 375). Not attempted further.
  u_802698D0 SensorSeeActor 5 (unchanged): retail sets `addi r5,r1,8` (&out) early and `li r6,1` late; declaration orders,
  nested ifs, `u32 out[1]`: 5; seg.to/seg.from order (36), apos from actor->pos (51).
  Not reached: group B (HostRideJTick/NpcSveUpdateActor are the known `li r4,N` shape) and the 79-94% group.

- 2026-12-12 opus-1 p14: fn_8029A914 27 -> 0 and u_8022CE78 fn_8022CFB8 14 -> 0 (`t = *g; t.x *= 1000.0f; ...` then VecAdd;
  the one-use VecScale inline removed). No change (all tries scratch-only):
  - SAMReadCallback 39: `data += 0x40` / `size -= 0x40` parameter forms (43-57), all 24 decl orders of ch/block/n/src (39).
  - HostDie 42: `float* p = pos.f` / `TrailVecs* p = &pos` / `SpawnDesc* d = &desc` stores (42), fill loops over 18 or 6x3 (230+).
    Retail does not move the a->posX loads above the pos stores either, so it looks like an alias barrier or block boundary.
  - fn_8022DD5C 33: buf in an inner block, first/second order, Player local, fn_800498D0 result local (33-39); permone 600 s
    175 -> 30 only by swapping the two QueryGet calls plus pointer temps (not portable).
  - GunHostState13Enter 21: all 24 decl orders of hd/host/weapon/chain (21), no hd (25), hd once (53), ternary run/walk (51),
    chain if-forms (58-59), `chain << 1` (21).
  - fn_802D3090 16: Clamp01 if-form (25), local result (16), sum/rate locals (16), t assigned then clamped (16), no tz/tx (188). [p116: solved, unit linked]
  - u_8018424C fn_80184BCC 7: `normal->x * d` operand order 6 (not committed, only one of three mullw), IDot(&n, normal) 14,
    `int d =` at use / in condition (7), no v copy (65).
  - Not reached: u_801E47D0 (fn_801E4BBC still unwritten), Shadow2, fn_80184A70.

- 2026-12-12 opus-1 p16:
  - u_800CF2E0 20/21 (was 15/21): fn_800CF4B4 written (ImpMsg twin), 3 diffs: the state table lbl_8039B920 is now
    defined (names "" give the right .rodata pool offsets), q/am declared at function scope, the state-name Strings in an
    inner block (reverse stack order, as u_801F676C), `q.actor = m->actor; a = q.actor;` would give retail's `mr r31,r3` (0 diffs) but the user
    REJECTED it 2026-12-12 as a copy chain; plain `a = m->actor; q.actor = a;` kept (3 diffs).
    fn_800CF914 matches with a NEW one-use inline SubsysPickState (evidence: retail tests `c` against null again at
    0x800CF998 after the caller returned for null; comment above the helper) plus a `void* owner` param (ImpTick shape);
    fn_800CFB78 matches (`lbl_8039B920[0].enter`), fn_800CFC80 and fn_800CFF58 match (void* owner param; the
    u_801CA16C twin shape `SubsysActor* c = (SubsysActor*)owner`). State table entries are cast to SubsysStateFunc.
    Left: fn_800CFD84 8 (register-only: the 0x41E query's String `this` r31 vs `to` r30; query in its own block, to
    reused for the reply; 6 declaration orders, target separate 11-15). permone 300 s: 40 -> 20 only with an invented inline (DIRTY), not ported. Data split not done.
  - u_801E241C 9/9 written, all 9 match (Plant actor; twins: u_801A1D24 Pickup save/load/0x400, GrenadeFx EmitterDesc,
    u_80251CB8 Msg407). Flip attempted and reverted: `.sdata2` pool order. Retail is 0.001, -1.0, -3204.0, pad,
    0x4330 double, 0.0, 3.0, ... 360.0, 327.0, 255.0, 0.5 (the PlantHurt inline's constants and its int->float double
    first, before fn_801E26FC's); ours is fn_801E26FC's constants first (0.0, -1.0, 3.0 ... 360.0, double, 327.0, 0.001,
    -3204.0, 255.0, 0.5). Moving PlantHurt/PlantStop above all functions, making it static or non-inline: no change.
    Same family as u_8013A3D4 / u_800F9458 (dead-stripped earlier function). Splits that were otherwise right:
    .rodata 0x80348EA0-0x80348F08, .data 0x803ADF68-0x803ADF98 (the table lbl_803ADFA0 is 32-aligned, not ours),
    .sbss 0x804D5228-0x804D5230, .sdata2 0x804D8DB0-0x804D8E00; lbl_804D5228 is a float the hurt inline accumulates.
  - u_800EEFAC (14 at 0%) not started: 0x13C8 bytes, a 0x940 message handler with two inlined VecNormalize and a
    slot-callback state machine (0x24-byte slots); budget ran out.

- 2026-12-12 opus-1 p17 (small functions first):
  - u_8013CA38 1/39 -> 24/39. Written and matching: fn_8013CA38/fn_8013CF30 (AsrGrenade/AsrBullet query), fn_8013CA44/
    fn_8013CF3C (msg, u_800E39F4 fn_800E3A04 twin), fn_8013D450 (QueryBlock48 copy, u_8022CE78 twin), fn_8013D4E8/fn_8013E7B4
    (ASR RIFLE reset/destroy), fn_8013E988/fn_8013E990 (HUD alpha get/set), stubs fn_8013ECCC/EFB8/FCEC, fn_8013F8D8,
    fn_8013E998/fn_8013EB40 (HUD layout lookups: `int ws = gWideScreen` read early (fn_8013E998 uses it twice),
    `mode += wide` before the loop, `*out = table[i].mode[mode]` struct copy, `out->a = (int)(out->a * alpha)`),
    fn_8013EFBC (hunt setting switch), Fn80140778/fn_80140834/fn_801408A8 (three FILE-STATIC slot arrays at 0x8046D438/
    D498/D4B8, retail addresses them from one base; mask is `int`; store order on, a[], mask, b[]; Fn80140778 is not
    an inlined call of fn_80140834 (later definition, tried)), fn_801408C8/80140918/80140984/801409EC (HUD textures).
    Drafted, not matching: fn_801406B0 (time sprintf) and fn_80140030 use string literals at .rodata pool offsets
    +0x237/+0x217: they match only once every earlier string of the file is in source (retail `addi r4,r9,0x237`).
    Not started: everything > 0x200.
  - u_801D9A70 15/51 -> 28/51. Matching: fn_801DC354, fn_801DC8C4, fn_801DCFFC, fn_801DD4E4, fn_801DDB74, fn_801DDDB0,
    fn_801DDACC, fn_801DDE08 (`void* p` param, HostRideState0Enter twin), fn_801DD1B4/fn_801DD2B0 (`else return 0;`
    before the shared unk220 tail), fn_801DD528, fn_801DD3AC (`void* p` param fixes c r31/slot r30), CreatureSeekCallback.
    Slot callbacks take (Creature*, void* target) (r4 goes to FollowSetTargetObj): symbols.txt renamed
    Creature{Seek,Charge,Shoot}Callback__FP8Creature -> __FP8CreaturePv. CreatureCharge/ShootCallback (44 each): retail
    has `bne +8; b end` for the ai null test and c r30/target r29; void* p param (13), early returns, if/else, inline
    helper forms tried. fn_801DC930/fn_801DC388 2 diffs: ai in r6 instead of r5 at `ai->state = N` before
    ConditionUpdateBit (the same shape as CreatureStartWatch); not solved.
  - u_800C99E8 5/43 -> 17/43: fn_800C9ED0/fn_800C9F48 (zone walk, `(int)(id >> 24) == 0x13`), fn_800C9FC0, fn_800CC2D0,
    fn_800CD5B8, fn_800CC21C (14-hash || chain), fn_800CAD0C, fn_800CEE08 (type test written at each use; a local
    `type` swaps r3/r4), fn_800CAB48/fn_800CABE8 (line-crossing zone walk; intercept b computed right after the slope),
    fn_800CC8CC (fn_80153A64 twin). Left small: fn_800C9BF0/fn_800C9CD4 are list-class destructors (twins are __dt__)
    and fn_800C9C68/fn_800C9B68 the list alloc/free: need the two Buffer-derived classes + placeholder renames.
  - Script: fn_80085A94 (empty) written, matches (9 -> 10/37).
  - Not reached: u_800C6E8C, u_802154B0, u_80294548, Msx, CubeTev, u_8009DE94, Cube.
- 2026-12-13 opus-1 (p18, small functions first): u_800C6E8C 8 -> 23/34, u_802154B0 58 -> 69/100, u_80294548 36 -> 52/70.
  - u_800C6E8C: the file uses both Actor views (character: float pos +0x84, conditions +0x270; world object:
    def/info/type +0x80..+0x88), so its local Actor has a union at +0x84 (`WorldView w`). Blocked (in blocked.txt):
    fn_800C7178 (50) and fn_800C702C (75, the 4-hash lookup written as an if chain; an inline loop with `return i`
    gives retail's lwzu chain but swaps the registers): retail tests the actor in r3 and copies it to r31 only after
    the null check (`cmplwi r3,0 ... mr r31,r3`), i.e. the same late-copy shape in both; `if (a != 0) {...}`, int
    reply, an inline body helper all tried. fn_800C81DC (two copies' worth of diffs): only `li r3,0x800/0x803;
    mr r29,r3` for the mode word; ternary, if form, inline helper, 2000 declaration orders tried. ActorCollide__Fv
    takes (int, void**) in retail (r3/r4 used, passed to fn_800C94E4), so its mangled name is wrong: Lead decision
    (rename needed before it can be written). STATUS item "re-test GC/2.0 once more is drafted" still open.
  - u_802154B0: fn_8021F8C4 / fn_8021FBCC matched through a NEW 2-use inline `MenuItemDrawTex(MenuTexItem*, alpha,
    scale)` (evidence: fn_8021F8C4 repeats the `hold < 500.0f` test right after its own one, and both multiply by a
    1.0f loaded from .sdata2, which a literal folds away; fn_802200A8 has the same shape with the label's scale).
    New base `MenuTexItem : MenuItem { int tex; }` for MenuButtonE/F (no mangled-name change). fn_802200A8 (21):
    label r26/alpha r27 swapped + call-arg scheduling; 720 declaration orders, no-hold-local form tried; permone
    setup failed for this unit. MenuLabelInit / MenuConfirmPageInit: `""` literals are at lbl_80349958+0x86 in
    retail (string pool/data issue), not touched. MenuEnter (4): `table[++sel] = page` tried, no change.
  - u_80294548: Owner-based state functions match with a local `Owner* o = (Owner*)p;` declared AFTER the other
    locals when the condition block is passed 2+ times (else the `+0x270` address is CSE'd), and the plain
    `((Owner*)p)->` form when it is passed once (fn_80296CC0). fn_80294564 takes (CarrierData*, void* owner)
    (retail passes r4 = owner; its body reads r4). owner.h: Vec3 moveDir at +0x240 and trail at +0x5F0 (layout
    unchanged). fn_80297BF4 inlines the earlier fn_80297AFC. fn_80298718's 3rd argument is 0x10 in fn_80297B54 /
    fn_8029730C, 0 elsewhere (m2c showed leftover r5/r6 values as args).

- 2026-12-13 opus-1 (p19, small functions first): u_800C6E8C 23 -> 23/34 (+1 written), Msx 31 -> 33/71, CubeTev 33 -> 43/73,
  Cube 53 -> 57/112.
  - u_800C6E8C: ActorCollide__Fv renamed ActorCollide__FiPPv (user-approved; symbols.txt, EvacPoint.cpp, Hazard.cpp) and
    written as `int ActorCollide(int mode, void** q)`: 12 diffs, retail keeps `mode` in r6 (`mr r6,r3; mr r5,r4` ...
    `mr r4,r6`) where ours coalesces it into r4; or-condition, nested ifs, single result, no local, CollideQuery cast and
    a 240 s permone (no improvement) tried. In blocked.txt. GC/2.0 test (cmpcc.py, nothing committed): every function has
    the same diff count under GC/2.0 and GC/2.6 as under GC/1.3.2 (fn_800C702C 75, fn_800C7178 50, fn_800C81DC 104,
    ActorCollide 12); GC/1.2.5n is far worse. No evidence for GC/2.0 here.
  - Msx: fn_80173DD0/fn_80173DF8 match after a scoped `#pragma auto_inline off/on` around fn_8016F4DC (retail calls it).
    fn_8016E270, fn_8016E4C8, fn_8016F8EC, fn_801701B4, fn_80174FD0/fn_80175000, LevelUnload ...: the remaining diffs are
    the "Msx.cpp" literal at lbl_80346A58+0xD4 (string pool; resolves when the file's strings are complete/flip).
    fn_8016E910 (7): value r29 / offset r30 swapped; declaration orders, no value/enable locals tried.
  - CubeTev: fn_8010F7C0, fn_8010F7EC (TevStateReset body), fn_8010FB1C, fn_8010FE38, fn_8010FE64, fn_801113DC,
    fn_80111654, fn_80111D94 (`int b = m->arg4;` hoisted before the hash tests), fn_80112158, fn_80112188 (2-use inline
    LightSlotsReserve(bits, positions, limit); `bits << b` tested then or-ed) match. fn_801116E4 (8), fn_80111DF4 (10),
    fn_80111F58 (10): five separate static int arrays at 0x8045E990 (a struct folds the member offset, 42 diffs);
    the only diffs are the pool base: retail addresses them from lbl_8045E990 (offsets 0x1C/0x2C/0x4C/0x8C), ours
    from ...bss.0 = 0x8045E800 (+0x190). Making gTevSlots/gTevBaseMtx/gTevTexObjs* extern gives 0 diffs for all three
    (but breaks fn_8010883C/CubeTevSetupIndirectTwo, which use the 0x8045E800 pool). So retail has a second TU whose
    .bss starts at 0x8045E990: every function from fn_8010FE6C on references only lbl_8045E990 (none from 0x8045E800),
    the sbss 0x804D4C48-0x804D4C58 (fn_8010FB1C/fn_8010FE38/kind-0 id) belongs to the same group, the lists end at
    0x8045EA78 = u_80112308's gLightsPool, fn_80112158 reads u_80112308's gChanCur and fn_80112188 its light bitmap.
    Split candidate: CubeTev ends at 0x8010F850 or 0x8010FB1C and the rest joins u_80112308 (Lead decision).
  - u_8009DE94 (GC/2.0): ActorAim (5) / Mtx3SetRow (7): loaded-into-locals and index forms tried, no fix (permuter notes
    only had junk). BufferObjectRelease__FPvs (1): retail passes 0 to Buffer::~Buffer, an explicit dtor call passes -1;
    its twins (FxList/EffectRowListBase dtors) match as real `virtual ~X()` destructors, so this is a destructor whose
    mangled name would need to be __dt__...Fv (renamed __dt__8HashListFv 2026-12-13, user-approved; see p20 note). Not otherwise worked.
  - Cube: fn_8000C334 is an endless loop (`for (;;)`, retail has no epilogue); DebugPrintf (empty variadic), SystemIdle,
    GfxFrameEnd (`GXColor c = {r, g, b, 0}` template from .sbss2) match. fn_8000D024/D054, FatalError, fn_80008BC8/C00:
    string-pool offsets only. fn_800070C0/fn_80007118: hand asm (known).
- 2026-12-13 opus-1 (p20): CubeTev / u_80112308 boundary moved to 0x8010F850 (user-approved item A). Evidence: from
  fn_8010F850 on every function uses only .bss 0x8045E990+, .sbss 0x804D4C48+, .sdata 0x804D2DD0+, .sdata2 0x804D76B0+,
  .data 0x8039EC80+; everything before (to fn_8010F7EC) uses only lower addresses (0x8045E800/860, 0x804D4C20-44,
  0x804D2DC4/C8, 0x804D7600-76AC, 0x8039EC50), so 0x8010F850 (not 0x8010FB1C) is the earliest supported point. Moved
  fn_8010F850..fn_80112188 (and gTevTime/gTevFxScale/effect lists) into u_80112308.cpp; CubeTev 57 functions,
  u_80112308 62. fn_801116E4, fn_80111DF4, fn_80111F58 now match (pool base resolved; removed from blocked.txt).
- 2026-12-13 opus-1 (p20): BufferObjectRelease__FPvs -> __dt__8HashListFv (user-approved item B; symbols.txt +
  u_8009DE94.cpp, no other user file named it). Written as `class HashList : public Buffer { virtual ~HashList(); }`
  with an out-of-line `{ Free(); }` like EffectRowListBase: 0 diffs (was 1). Class name: the actor's +0x90C list of
  4-byte hashes (fn_800CEEC8/fn_800CF064 scan it); vtable 0x8039B67C has FxList's/EffectRowListBase's shape.
- 2026-12-13 opus-1 (p20, small functions first): u_80112308 23 -> 38/62 after the boundary move (22 -> 16 undrafted).
  - Look/follow behaviour tail fn_80116588..fn_80116A6C (10) match: state table 0x8039ED50 {enter, exit, update} x2;
    fn_80116588 = port of HazardTrackSlotStart; fn_80116928/fn_80116A6C need the behaviour param as void* (cast after
    the null test, standing rule); fn_80116690 needs an empty `case 0: break;` (switch tree pivots on 1 with cases
    {0,1,2}); fn_80116A6C calls fn_800BBCA8 with one arg (as the other caller declares it; r4=0 is a leftover).
  - GfxOwnerBrightness: switch on (int)(id >> 24), actor typed (no CSE of a+0x270). GfxLightsBeginFrame: missing
    ScreenPrintf debug block (gLightsDebug 0x804D4C7C) + stats zeroed ascending + loaded/calced before frame; the
    string pool needed the attenuation names "Off".."Steep" (0x8039ECD8 table, now defined in source).
  - Channel state: retail addresses the material half from its own base 0x8039ECCC, so gChanCur is now gAmbCur
    (0x8039ECC0) + gMatCur (0x8039ECCC). GfxPushChanCtrl order fixed (bit 8 -> GX_ALPHA1 first; spec != 0 first):
    GfxSetColorSrcs matches. GfxSetMatColor 63 -> 20, GfxSetAmbColor 69 -> 29 (bit 8 uses GX_COLOR1/GX_ALPHA1;
    `{0,0,0,a}` template). Left: retail copies the colour bytes with all four loads before the stores (no-alias
    scheduling; field-by-field and a by-value inline tried) and the if/else layout vs stack-temp order disagree.
    The word compare is written as an inline GfxColorNe(GXColor, GXColor) (retail spills both by-value copies).
  - fn_80115260/fn_80115374 (IA8 / RGB565 frame copies) match with `GXTexObj* obj = &gFbTexObj;` declared after
    the rect block. fn_80115488/566C/850/A34 (pool texture copies, 0x1E4) drafted at 80 diffs each: retail has no
    null test of the allocated image (the allocator's two success paths branch straight to GXInitTexObj, the
    success tail is duplicated); void*-returning, int-returning and two-call inline allocators tried (62 with the
    success block written twice, not kept). GfxLightSlot (15, register-only: bit r3 vs ours r4) 4 variants tried.
    GfxSetSrcsAndColor (0x264) 143 -> 63 from the struct split, not worked (> 0x200).
- 2026-12-13 opus-1 (p20): u_800EEFAC 0 -> 8/14 (source was empty): slot-state functions fn_800EF114, fn_800EFC74,
  fn_800EFD64, fn_800EFD68, fn_800EFEB4 (id as int with `(u32)` for the type extract; 0xC14 payload stored id, hash,
  arg; the 0x40D payload declared first for the stack order), fn_800F0154, fn_800F0320, fn_800F0324 match. Not
  drafted: fn_800EEFAC (0x168), fn_800EF19C (0x198), fn_800EF334 (0x940), fn_800EFD80 (0x134, uses the "POSSESS"
  string pool + 0x5B), fn_800EFF88 (0x1CC), fn_800F016C (0x1B4).

- 2026-12-13 opus-1 (p21, small functions first): Script 10 -> 26/37 (+3 more differ only by string-pool offsets),
  u_800F77F8 19 -> 29/40, u_800C5028 27/50 (fn_800C6D08 3 -> 2).
  - Script handlers: ScriptOpIntMul (`%` not `a - a/b*b`), Shift/LogicImm (dst before the immediate), ShiftReg (own
    `res`), Logic (dst local), FloatAdd/FloatMul (`res.f` loaded first, a/b order), IntAdd (cases 0/1 and 3/4 are
    separate bodies; `vm->r[...]` index form), Move (case order 0,3,1,2; per-case address forms) match.
    ScriptOpLoad/Store/StorePtr match through NEW inlines ScriptReadMem (1 use) / ScriptWriteMem (2 uses); evidence
    (comment in source): the error paths load 0x4000000x and still test it (`cmpwi r3,0; bnelr`) and `li r3,0` sits
    only at the join of the success paths; handlers end `return err` (r3 already 0). StorePtr: u32 addr with
    `addr &= 0xFFFFFFF; addr += vm->r[1];`.
  - Script drafts: fn_800848F4 (Init), fn_800849B8 (Term), fn_80085490 (InitPostLoad/UpdateFrame/KeyEvent lookups)
    via inlines ScriptRunNamed(name) -> ScriptFindFunc(name) (3+ uses; nested inline puts vm above f/i, `int i;
    ScriptFunc* f;` order): only the "Init"/"Term"/... string offsets in lbl_803438F8 differ (pool; resolves with the
    file's strings). fn_800847D8 (key events), fn_80085A98 (3-entry loop first, scheduled after), fn_80085600 (blink
    timers: no fmadds, so `t = (max-min)*(0.001f*(Rand()%1000)); x = t + min;` as statements), fn_80085B30 (link
    table messages) match. New types: ScriptHeader (= u_80080F88's ResNameTable), ScriptBucket, LinkTable,
    ScriptSlot; ScriptVM.buckets is ScriptBucket[100] (fn_80084540 148 -> 159, not worked: 0x298) and keys[27] at
    0x3B40 (fn_800847D8 reads it as lbl_80440630: one object at flip). lbl_804D29D8 is u32 (fn_80084B34's `== -1`
    is the addis/cmplwi 0xFFFF form).
  - Script blocked (blocked.txt): ScriptOpConvert (34; case 1 matches; case 0 retail keeps `stfs` of the loaded float
    into the union slot; scoped union, res.u round trip, (s32) cast tried; permuter setup fails for Script.c),
    fn_80084B34 (58; table-clear loops: retail strength-reduces vm+0x20B0/0x2240/0x3B40 pointers; index, pointer,
    global forms tried), fn_80084CF4 (0x200, inlined stream reader + name hash: not drafted).
  - u_800F77F8: RowValid as `if (row < 0 || row >= n) return 0; return 1;` and EmitterOf with the retail
    `idx < 0 && idx >= 0x100` test (sic; `(int)(handle >> 24)`) fix HashMix, fn_800F7920, fn_800F7994, fn_800F7D28,
    fn_800F80DC (`e == NULL` first), fn_800F8130 (count called before the `i < 0` test), fn_800F81EC, fn_800F8AF4;
    fn_800F7C64 row is u32 (as the other callers declare it); Fn800F8A98 as a for loop over `i * sizeof(EffectRow)`.
    Blocked: EffectKindRegister (11: StrHash keeps s in r4/h in r5, ours swapped; pointer/for/2-arg/other files'
    StrHash forms tried), EffectTablesLoad (9: inner loop offset/data temps; `(int)j * 4` gives 3 but is a cast).
  - u_800C5028: fn_800C6D08 2 diffs left = prologue copy order (fmr f30 before mr r30): declaring it
    `(int slot, float dt)` gives 0 (same registers; the one caller passes only the float), NOT committed: Lead
    decision. ActorPendingMsgHandler (8): declaration orders and an alloc inline tried.

- 2026-12-14 opus-1 (p22, small functions first): u_8003CC90 15 -> 29/52 (+ModelTableInit string-pool only),
  u_800FC2F4 18 -> 23/34 (+5 string-pool only), u_8028009C 14 -> 24/35, u_800C5028 28 -> 31/50 (incl. fn_800C6D08).
  - u_800C5028: fn_800C6D08 declared `(int slot, float dt)` (user-approved 2026-12-14; comment at the definition);
    the u_8006C604 caller keeps its float-only prototype (it passes just f1; comment there). fn_800C6C28 (`int next;
    int cur; int view;` order, `== cur ? 1 : 0`), fn_800C5E00 (four args passed through to the slot callback, so
    the callback type is (CameraObj*, int, int, int, int); retail picks r8 because r4-r7 are live) match.
    ActorPendingMsgsFlush 17 -> 10: calls ActorPlayAnim (auto-inlined as in retail); left: retail frame is 16
    bytes bigger and the `done = m` copy sits after the null test (free-list push inlines tried). fn_800C6900 31 ->
    15: `slot > -1`, prev/cur do-while; retail enters the loop past its `cur == -1` test and stores after the loop
    (for(;;), while, continue, return forms tried).
  - u_8003CC90: fn_80040600 (empty), ModelMeshWord (`mesh < 0 || mesh >= count` return 0), fn_8003CE8C (indexed for
    loop), ModelFreeIds/fn_8003D7A0/ModelLoadIds via NEW one-use inlines ModelFreeOne/ModelPrefetchOne/ModelLoadOne
    (evidence: inner loop `li r31,0; mr r29,r31`, comment in source; `ids[i]` indexing), ModelSaveBlockA/
    ModelLoadBlockA/ModelSaveBlockB (struct copies: ModelParams with GXColor col[2] at 0x30, new ModelBlockB with
    8-byte members; lbl_8040E018/lbl_80393E08/lbl_80410154 retyped), ModelFrameBegin + ModelTableInit (NEW inline
    ModelSelectParams(set), 2 uses; evidence: ModelFrameBegin stores lbl_804D435C back between the copy's loads and
    stores; colour reset as one 0x800 loop CW unrolls by 8; ModelTableInit left = "EXPAND" pool offset),
    fn_8003F0D4 (calls ShadowAdd(idx, (ShadowModelData*)e), fn_8003DEFC returns void*), ModelCollectTextures
    (out[count] indexing, ModelPrim::ids is short* read as (u16)) match. fn_8003CC90 drafted (texture uv rect of a
    node's mesh; new ModelPrim fields flags 0x04, uvs 0x24): 9 diffs, register-only (step/13*step/limit/offset
    temps; permone 400s found nothing). Blocked: fn_8003CC90, fn_8003E0FC (33: retail does not strength-reduce `out + off`; v/off forms and a loop inline
    tried).
  - u_800FC2F4: MinigameSetRule, fn_800FC3B8 (switch with `case 0: ... case 20:` as one range), MinigameMsgB
    (switch with empty `case 0`, 16-byte ScreenMsg as Credits), fn_800FD998 (same switch shape), HandleToPlayer
    (for(;;) over the slots with the chained handle as its own local `h`) match; GameType init/reset/term/update/
    restart take the minigame state (&gMinigame stays in r3 at every bctrl); PlayerSlotOf takes an int handle and
    passes it to fn_80153B9C/PlayerGetPossessor (others -111). ColorNameLocal/fn_800FD5C4 case order 2,3,1,0 from
    the jump tables; these two, fn_800FD334, fn_800FD44C, fn_800FDA10, fn_800FDC78 now differ only by string-pool
    offsets. fn_800FDA90 94 -> 27 (indexed handle/name arrays; register-only left, stuck/permuter ran out of time).
  - u_8028009C: MovieIsUnlocked (int idx, `!= -1`), ArtExists/ArtImage/fn_802837C4/Bonus2IsUnlocked (GameEvent
    returns u32; `int field = Fn800DF3B8(...)` local as in matched fn_80283864), ExtrasMenuUpdate (stick edges as
    one PadEdges object at 0x803C0CA8 replacing gPadLeftEdge/RightEdge/Down/Up; clamp as a ternary; ExtrasPadUpdate
    177 -> 154), fn_802845CC (16-byte ShowMsg per block) match. Placeholders renamed: Fn8028138C__Fv ->
    MovieMarkUnlocked__Fi, Fn80281424__Fv -> MusicMarkUnlocked__Fi (symbols.txt, CollectionHost/CollectionGhost:
    the callers now pass the GameEvent result they already left in r3; CollectionHost's GameEvent returns int);
    both match. Not worked: ExtrasModelShow (0x140, needs the 0x214-byte draw message layout).
- 2026-12-14 opus-1 (p23, small functions first):
  - u_8009DE94 (GC/2.0): fn_800A3990 (3; typed 0x928 slot array still folds `mulli; addi; lwzx`), fn_800A039C (8; [p89: fn_800A3990 and fn_800A039C match]
    x/y/z locals, Vec3 temp: loads/products reorder but FPR colouring stays), NeoAgentSaveNotify (35 -> 29 only with an
    invented 16-byte msg pad + broadcast inline; retail copies `type` and `0` through registers; not committed),
    fn_800A0030 / fn_800A1394 / fn_800A1418 (paired-single hand asm) skipped; all listed in blocked.txt.
  - u_802D3090 fn_802D35B8 (4): retail = one null test + `mr r31,r4` after `lwz r3,0(r4)`. operator delete doing the [p116: solved, unit linked]
    TrailDestroy, local t, a TrailRefFree inline: single test but the pointer lands straight in r31; permone 300s junk.
  - u_8025ECF8: ShellLeaveHurt matches (`if (next == 0x30) return true;` then the two ConditionSetBit). ShellTablesInit
    24 (divisors are the .sdata floats lbl_804D36C8/CC, now extern; retail keeps the four Vec3 addresses as pointer
    temps: reference/const/explicit forms fold them). ShellLeaveA/D: int return gives retail's mixed epilogue but
    `rlwinm`, bool gives `srwi` but no mixing. ShellLeaveE (2, beh in r5; permone 180s nothing). ShellCrabAnimCb (6):
    retail loads 1.0f last, i.e. fn_8008F4F0/fn_80090974 with the float param after the ints (other files declare
    them so); changing this file's prototypes needs a decision (rule a; callee not defined yet).
  - u_80222D60: gRivetZero is `const` (.sdata2): RivetPlayerBusy matches, RivetVarSet 109 -> 87, RivetCreate
    187 -> 132. CamTuneInit (46): FPR numbers follow load order; locals in any of 3000 orders give 40 (declperm), P*
    const no change.
  - u_80153C10 GhostSystemReset 28 -> 27: retail order is slot[0..14], count, pairs (odd word first), slot[15];
    only the table/pairs base registers (r3/r4) are swapped now; permone found only junk.
  - FearMap2: drafted fn_801FE008 (empty), fn_80201430 (pad flags), fn_80201F5C (ObjList : Buffer, `delete`),
    fn_801FDF38 (map pulse; MapColor rooms) match; fn_801FE00C and fn_801FDE34 differ only by string-pool offsets
    ("FearMap2.c", "Map not available"). Left: fn_80201FC0 is ObjList's destructor (twin of the BufferPtrArray dtors;
    needs a rename to __dt__7ObjListFv + vtable 0x803BA0E0), fn_80202090 builds the list with `new` (vtable).
  - u_800E48A0: drafted and matched fn_800E6D58, fn_800E7890, ActorSetPlacement (decl order off/bone/rot/trans/rot
    arrays from declperm), fn_800E77BC (u_80132EFC's ModelBlock draw; skin declared before model),
    fn_800E797C/7A64/7B5C/7C44/7D38 (NEW inline GhostActionIndex, evidence: every caller range-checks the index the
    search just produced; int getters test `hash != 0` around the body), fn_800E69C0 (ModelBounds of two 12-byte
    corners copied whole into actor +0x68/+0x50 via a cast of the char arrays).

### 2026-12-14 opus-1 notes (ds/opus-1, p24: string-pool round)
- CW pool facts (tested on GC/1.3.2): literals are pooled in code-generation order, a function's own literals at their
  use; an inline function's literals at the inlining site; a non-inline function's literals at its definition even when
  every call is auto-inlined and the out-of-line copy is later dead-stripped; an unused static table keeps its strings
  (the table itself is stripped by the linker). So a literal placed earlier than its only (later) user means a function
  defined earlier and inlined, or a dead-stripped function/table.
- u_800FC2F4 23 -> 28/34: header action-name table + unreferenced difficulty names ("Easy".."xXxtreme", only copy in the
  DOL) open the pool; fn_800FD44C switch in retail case order 2,3,1,0 (jump table 0x8039E9C8). Left: fn_800FDA10 (retail
  pools "Reseting current game" before "Terminating", but its only user fn_800FDA90 comes after: an earlier-defined
  helper inlined into fn_800FDA90; fn_800FDA90 itself is 27 diffs, not attempted).
- FearMap2 12 -> 17/35: action-name table; NEW static MapSetRoomColor (evidence: fn_801FE2D0 inlines the same
  AssetFind/ModelFindBone/store-or-DebugPrintf block twice, and its message sits in the pool before fn_801FDC84's
  "FearMap2.c"); fn_801FDC84 written (match; a separate counter for the release loop); fn_801FE00C, fn_801FDE34 match.
  Rename fn_80201FC0 -> __dt__7ObjListFv; ObjList : BufferArray<void*> (T unknown: the base vtable 0x8039B708 and its
  dtor/GetAlignment/Commit/Append 0x800B8D00/0x800BA7A4/0x800BA6FC/0x800BA744 are shared with u_800B5028/u_800BA6FC,
  still extern "C" placeholders there); the vtable 0x803BA0E0 is now emitted by the class (__vt__7ObjList).
  fn_80202090 written (match).
- u_8025ECF8: fn_8008F4F0/fn_80090974 prototypes float-last (as u_801BE008/u_801E241C); ShellCrabAnimCb matches, the
  other callers (ShellCrabMsg 286, ShellCrabUpdate 437) unchanged.
- Msx 33 -> 44/71: reverb names lbl_803A7CA8 defined in source, unreferenced "Sine"/"Triangle", "Off"/"On" tables and
  the output-mode names (0x803A8100). Left: fn_801701B4/fn_80170214/LevelLoaded need fn_8016F950 (0x864, undrafted debug
  overlay) for "ARAM Common..".."Out of Range"; fn_8016F818 (1, li r28,0 vs mr) not a pool issue.
- u_802DDEDC 11 -> 13/30: the card OSReport literals were "%d \n" (52 places); retail has "%d\n" only. The message-box
  null test is `msg != NULL` first (retail branch order; fn_802DDEDC 446 -> 400). Left: CardReadPrintState: retail pools
  CardGuide1CheckFile's CARD* messages in reverse of their code order ("%c%s" after them), cause not found.
- u_8028009C +1 (ExtrasMenuFxInit): action names + `const char* lbl_804D378C = "[SYSLOG_SAVE...]"` (its .sdata; read by
  u_8027D3EC). u_802CBB44 +1 (StoneMenActorInit), u_8024E5D0 +1 (HostBehaviourCreate): the state tables 0x803C51F8 /
  0x803BEB88 defined after the action names (their "" names are the next literal). u_802AE27C / u_802BB1F4: action names
  added, still need "" (state tables 0x803C4138 / 0x803C4B54) and "[FASSVE]"/"[FSHSVE]" from the save-stream case of
  their message handlers (drafts 14% / far off: case 0x7102 = StrHash tag + memcpy of 0x68 bytes).
- FearActor +1 (fn_80045EE4): unreferenced control-scheme names and LOW/MEDIUM/HIGH; next gap "MUZZLEFLASH",
  "FearActor.c" (undrafted users).
- Blocked: Script fn_800848F4/fn_800849B8/fn_80085490 (pool opens with ~0x44E bytes of a script disassembler's strings
  whose code is not in the DOL); Cube FatalError/fn_80008BC8/C00/fn_8000D024/D054 ("Cube.cpp" at +476: needs the 38
  undrafted functions' strings); u_8003CC90 ModelTableInit (needs fn_8003F15C 0x9FC light dump and the "VBones" user,
  plus unreferenced render-mode names "None".."Black-Out"); u_802154B0 MenuLabelInit/MenuConfirmPageInit (needs
  fn_802177F4 and a carrier for the unreferenced "Loading...").

### 2026-12-14 opus-1 notes (ds/opus-1, p25: near-done files)
- u_80128EC8 FLIPPED (43/43, AUDIT OK): fn_8012AF68 (102) and fn_8012B1F4 (83) were `switch (r)` statements, not
  if/else chains (retail's cmpw/beq/bge ladder is CW's binary-search switch); fn_8012B1F4 needs the cases in retail body
  order 0x4A3E183, 0xC0BECF7E, 0x11D2C025, 0x3DA260F7. Data defined in source: state table lbl_8039F7C8 (callbacks cast
  to the AnimRow field types, as u_80136884), lbl_8046D1F0[16], lbl_804D2E40/44 = -1.
- u_801289D0 BotEngineStart 135 -> 21 (kept): the spawn-point list passed to fn_800B93DC is its own .data object
  lbl_8039F7AC (0x1C, symbols.txt), not a field of the engine struct; the engine global is used directly (retail
  re-materialises its address for the slot store); StrHash in the `return 0 / u32 h = 0` form (GunWithGrenade) fixes h
  r5; spawn stores written b, a, hash (retail store order). Left: StrHash pointer/index swap r4/r6 (the known
  EffectKindRegister shape; same unsolved in u_8020A650 InitNameTables, u_8006C604, u_801D4738), and `bot` r30 in
  retail (coloured before the hoisted stack addresses) vs ours below them (function-scope `bot` moves it r26 -> r27
  only; name copy local 161; permone 600 s: no improvement).
- u_8012BC04 MineCreate 34 -> 0: fn_800F80DC takes ONE argument (every other caller declares `fn_800F80DC(int a)`); the
  r4-r7/f1 values in retail are leftovers of the stores, not arguments. MineMsg 118 -> 63 (kept): case 0xE452286F uses
  two short locals (model at 12, texture at 10), not a short[2] array. Left (REG_ONLY): retail d r31, g r30, data r29,
  arg r28; ours arg r31 (crowded parameter). d/g/busy decl orders 63-67; a shared inline for the two identical
  owner-follow tails (0x96224FCC/0x315A1A7F) 63. The stuck.py permuter found 0 only with a function-scope
  `unsigned int new_var = (u32)arg;` used for the 0x96224FCC `>> 24` test (a register-moving temp: not ported).
- u_8003B98C (unchanged): fn_8003C008 4 -> 4: nested-if open loop, function-scope `slot`, no `slots` local (all
  `((StreamSlot*)lbl)[i]`), `lbl + i * sizeof`, `slot += i`, chained zero stores: 4-6; permone 420 s no improvement.
  fn_8003BAD0 174: retail has no `stream` pointer register: it keeps `state + i*36` (r29) and folds the +40 of
  `groups[0].streams[i]` into the displacements, and `remaining` via the offset `i*36+64` (r31) indexed from state.
  Writing every `stream->f` as `state->groups[0].streams[i].f` hoists one address per field (183); `stream` at
  function scope / at the top 173-174.
- u_801BE008 fn_801BE690 93 (not changed): the only difference is that retail's inlined RegLeave (inside RegEnter)
  works on a separate copy of `o` (r28) while RegEnter's own `enter(arg, o)` uses the outer r27; not tried further.

### 2026-12-14 opus-1 notes (ds/opus-1, p26: StrHash pointer/index swap study)
- Rule found (docs/regalloc.md "StrHash pointer/index swap"): retail's pointer-below-h/i order comes only from a
  block-form StrHash (`int i; u32 h; if (s == 0) { h = 0; } else { ... }  return h;`) inlined THROUGH another inline
  (all ~30 matching twins go through EffectTypeHash). No depth-1 source shape reproduces it (30 probe shapes).
  Applied on the local side branch ds/opus-1-strhash-wrap (commit f4879d4d, new one-use wrappers = rule (b) decision):
  u_800F77F8 EffectKindRegister 11 -> 0, u_8020A650 u8020A650InitNameTables 6 -> 0, u_801D4738 fn_801D7C24 6 -> 0,
  u_800E7E20 fn_800E7E20 6 -> 0, u_801289D0 BotEngineStart 21 -> 15 (left: `bot` r30 vs our r27, see p25).
  u_8006C604 PlayerInitGunState (259; ours 0x138 bytes too long for other reasons): PlayerNameHash as a wrapper of
  the block-form StrHash gives retail-shaped hash loops (228) but was not kept.
- Small functions (p26): u_800EBBB8 fn_800ECB10, fn_800ECB18 (first code in the file; GXColor copy from .sdata2
  lbl_804D7258); u_800F396C fn_800F4EE0; u_801DE7A0 TrailCreate, TrailDestroy (inline TrailFind: retail's found path
  branches to a second null test of the result, a written-out loop gives `beq`; the match test is
  `(t->handle & 0xFFFFFF) - (id & 0xFFFFFF) == 0` = retail `subf.`, and the end pointer in the for condition);
  u_800A6F18 fn_800AFD20; u_8029E714 fn_802A1E90; u_801AE50C fn_801B35F0 (link callback); u_80161FF4 fn_80163554
  (takes the caller's float), fn_80163FB0, fn_80168B70; u_800B5028 fn_800B9A8C; u_800B1834 fn_800B2BA4 (float
  store first); u_801F7F48 CrouchDrawB/C/D + CrouchLoadColors (invented gCrouchColors*/sCrouchRgb* externs replaced
  by the real 0x20-byte .data objects lbl_803B9DD8/DF8/E18 and six .sbss bytes lbl_804D52C8-CD); u_80022B10
  PoolFree (returns void, as all callers declare it). Skipped: fn_801DEC30/fn_801E06F8, u_800C99E8
  fn_800C9BF0/C68/CD4, DbRoom fn_80022554/5C8/638 (class destructors under fn_ placeholder names: need the class,
  its vtable and a placeholder rename); Shadow2 fn_8009D5E4 (compiler __arraydtor). TargetSlotUsable (u_8006C604, 4,
  branch sense inverted): nested-if return forms and a single `&&` condition tried, no change.

### 2026-12-14 opus-1 notes (ds/opus-1, p27: destructors + real data names)
- BufferArray<void*> (u_800B5028): fn_800B8D00 -> __dt__15BufferArray<Pv>Fv, lbl_8039B708 -> __vt__15BufferArray<Pv>,
  fn_800BA6FC/744/7A4/7AC/7CC -> Commit/Append/GetAlignment__15BufferArray<Pv>..., BufferConstruct/BufferDestroy<Pv>.
  The five template copies at 0x800BA6FC-0x800BA7EC are u_800B5028's tail (a file's template instances follow all of
  its own functions; the vtable ends that file's .data, right before u_800BA6FC's 0x8039B728), so the boundary moved
  to 0x800BA7EC (unit name kept, as for other moved boundaries); u_800BA6FC stays Matching (main.dol OK, AUDIT OK).
  u_800B5028 now uses game/string.h + bufarray.h (local Buffer/String classes removed): fn_800B8B64 86 -> 88 and
  fn_800B8D68 77 -> 76 with `BufferArray<void*> buf` (retail reloads lbl_804D4830 per access; not pursued).
- u_801DE7A0: trail list = BufferPtrArray<Trail> (fn_801DEC30 -> __dt__22BufferPtrArray<5Trail>Fv, fn_801E06F8 ->
  __dt__20BufferArray<P5Trail>Fv, vtables + the five template copies renamed). New: fn_801DEB6C (shutdown) and
  fn_801DED94 (init, segment pool free list) match; fn_801DECA8 (update loop) 1 diff: retail converts `(int)dt` from
  the parameter register before `dt *= fn_802A2080()`, ours from the raw copy (scaled-local form 49; permone 300 s: no improvement).
- u_800C99E8: saved-pose list PoseSnapList : BufferArray<PoseSnap> (8-byte {bones, frameA, frameB}); fn_800C9BF0 ->
  __dt__12PoseSnapListFv, fn_800C9CD4 -> __dt__22BufferArray<8PoseSnap>Fv, vtables + template copies renamed.
  fn_800C9B68 (free), fn_800C9C68 (create) match; fn_800C99E8 drafted, 7 (register-only: count r28 / keep r27
  swapped). Matches with `count - 1` written twice in the loop clamp (forbidden; permone 300 s found the same);
  keep declaration order, for-init, reuse of n, `keep > 0 ? keep : 0` (63) tried.
- DbRoom: fn_80022638 -> __dt__6StringFv (matches; emitted with __vt__6String), fn_80022554 -> __dt__8QueryMsgFv
  (QueryMsg's implicit dtor, the out-of-line copy FearActor calls; still not emitted by our DbRoom: no drafted user).
  fn_800225C8 is String operator+(const String&, const String&) (copy a, append b's text, return by value) but ~45
  files declare and call it as fn_800225C8 (several Matching): renaming needs a Lead decision.
  2026-12-14 opus-1 (p28): renamed to __pl__FRC6StringRC6String (user-approved); declared in game/string.h and in
  each file's own String block; callers write `a + b` (`const String& t = a + b;` where the result was an out
  param, binding the returned temporary like retail's frame layout). u_802AE27C's hand-written StrObj/vtable/
  ~Buffer calls replaced by real String locals; u_801A28A4/u_8025ECF8 lose their 2-arg String ctor wrapper. All 12
  Matching users AUDIT OK; NonMatching scores unchanged except u_801A6094 GeistA28A4StateMessage 32.27 -> 30.45
  (frame slots of the two texts are retail's 0x78/0x64/0x50 and 0x3C/0x28/0x14; the drop is fuzzy noise elsewhere).
- Shadow2 fn_8009D5E4 left: it is the compiler's __arraydtor for the static sShadowModels[32] (no new[]/delete[]).
- Made-up externs -> real objects (linkcheck "?" data names mapped by the address in their declaration comment and
  checked: every new lbl_ name is referenced by the retail object of the same unit): u_800F396C (sWeather*), Turf,
  u_80112308, u_80222D60, u_802DDEDC, u_80248FC8, u_802317E4, FearMap2, u_800FA004, u_80244728, u_802A9824,
  u_800FC2F4, CubeTev, u_801F7F48, Corona, u_800F77F8, u_801F2DA4, u_800448D0. Not done: u_8028009C (its comments
  map onto existing gWhiteOutMask* names, two names onto one object: needs a look), names with no address comment
  (gSig, gCharMap, gFoeStates, gCordStates, gCrouchStates, gFearStates ...) and names inside larger objects
  (u_800FC2F4 gTeamColors/gTeamColors2, u_80222D60 gRivetPos, u_8028009C gArrowTex*, u_80248FC8 gCordAnimHash).
  u_800F396C WeatherLatchInit written in full: matches (fn_8009775C declared (x, y, z, a, b): the only caller
  evaluates the three floats first; the callee is undrafted). WeatherReset 37: retail addresses the zone tables from
  one .bss object at 0x80457BD0 (+0x0C/+0x1C/+0x4C), symbols.txt splits it into lbl_80457BDC/BEC/C1C.
  2026-12-14 opus-1 (p28): merged into lbl_80457BD0 (size 0x7C) in symbols.txt. It is CW data pooling, not a struct:
  a struct member gives `lwz 28(rX)` where retail folds +0x1C into the relocation (WeatherGetTypeId); four file
  statics (sWeatherUnk[3] at +0, sZoneMode[4] +0xC, sZoneCur[4][3] +0x1C, sZonePrev[4][3] +0x4C) give retail's
  `...bss.0+off` references. WeatherReset 37 -> 0 (one loop: mode[i], then inner j loop cur/prev);
  WeatherSetByTypeId 52 -> 0 (natural `for (i < 42)` loop, CW unrolls by 3; table is u32[42] (cmplw); the
  1000.0f check reads entry 17, not 42); WeatherBuildTable 45 -> 0 (`table[i] = 12 * sin(0.025 * (float)(i * 16))`
  in a NEW inline WeatherFillRipple (rule b: `li r30,0; mr r29,r30` inline-local zero copy, counter above the SR
  temps)). Left: 5 undrafted functions (fn_800F39E0, fn_800F4ACC, fn_800F4F0C, fn_800F6264, fn_800F68AC).

- 2026-12-14 opus-1 (p28) near-done sweep, no source change (all stay NonMatching; ideas not in earlier notes):
  - u_801A0F2C MirrorObjRegister 11: params as void* with typed Actor* locals (obj, actor declared first) leave it at 11
    (the casts coalesce; objId stays above actor).
  - u_80210D80 PerturbDirectionRandom: Vec3 r + two vecnorm.h VecNormalize sites gives 108 (as recorded); a typed
    `Vec3* v = (Vec3*)out` 107; Vec3* signature 127. Retail stores `out` to 8(r1) at entry (memory-homed param) and
    has an extra `frsp` on the third random component; not explained.
  - u_800448D0 MeshDeferPrim 198: retail's triangle loop is a 3-iteration ctr loop (not unrolled); a per-vertex inline [solved in p89]
    taking (copy, dv, verts, prim, i) and per-field copies (196, writes the index expression 6x) both still unroll.
  - u_8022A180 fn_8022A180: the asm-helper draft (19, ~/geist-work/ds/opus-full-C37-tools/u_8022A180.asm19.cpp) has two
    shapes left: FastSqrt x/y slots of the second site swapped (60/56), and FPR numbering of the `dir.z = 0.0f`
    VecNormalize site (retail constant f1). Giving the second site a `sq` local 25, removing the first site's `sq` 21.
  - u_80237690 TweenMsg 5: shared BitSet inline (5), direct `lbl_804A24E0[idx].f` indexing (14), a TweenStart inline [p116: solved, unit linked]
    for the `&req->start && &req->end` null tests, with or without caller locals (23-24): retail's ranking needs the
    caller locals, so no inline.
  - Corona fn_80235114 12: retail ranks px/py above the two table SR pointers; writing `(int)sx` in the loop (to make it
    a hoisted invariant) is not hoisted (133).
  - u_801E0EDC fn_801E0EDC, u_8018424C fn_80184BCC/fn_80184A70, u_801BE008 fn_801BE008, Shadow2: read, no idea beyond
    the recorded attempts.

### 2026-12-14 opus-1 notes (ds/opus-1, p29: big unwritten functions that gate others)
- Msx 44 -> 47/71. fn_8016F950 (SoundUpdate, 0x864) written: 23 diffs, register-only (the inlined fn_8016E910 /
  fn_8016E768 loops: inline i/enable/off order; Paused list `li` vs `mr` zero-init; Out-of-Range col/i swap). It inlines
  fn_8016E6D8 / fn_8016E910 / fn_8016E768 by calling them (auto-inline). Listing loops use `&lbl_804D4FBC[i]` (signed SR
  temp) not the explicit offset (35 -> 23); `int off; int i;` order; declaration/variable permutations of the list loops
  change nothing. fn_801701B4 moved before fn_80170214 (address order: "Tried to pop" precedes "Fear.samp" in the pool):
  fn_801701B4, fn_80170214, LevelLoaded now match. SoundSlot: pos is int[3] (fn_80175030/fn_80175A90 read it with
  lwz+xoris), 0x98 is `dist` (fn_80175A90's out parameter); fn_8016EDD8 takes int* pos (callers already did), still 26.
- u_8003CC90 27 -> 28/52 (ModelTableInit matches: pool now complete through "EXPAND").
  - fn_8003F15C (model draw + light dump, 0x9FC) written: 423 diffs with a C stand-in for VecNormalize, 213 with
    game/vecnorm.h's asm helper (frsp-fwd form `VecNormalize(&dir, &dir)`; not used: unit not matching). With the helper
    the rest is register-only plus one scheduling spot; params r29..r26 sit above the locals (crowded regime;
    declaration orders do nothing). Shapes found: ternary mode `(w0 & 0x4000) ? 4 : (lit != 0)` (removes a mr),
    alpha clamp `x < 0 ? 0 : (x > 0xFF ? 0xFF : x)`, one combined early-return condition, outline offset products as
    float locals dx/dy/dz (no fmadds; as STATUS fn_80085600), light-dump delta Vec3 declared after out[] (stack order).
    ModelDrawDefer: NEW 2-use inline (identical 0x268 ScratchBAlloc/DeferAdd block twice; v48/v4C loaded before the call).
    New types ModelLight (0x3C), ModelLights (0x200), ModelDraw typed (params/mtx/nrm/pos/lights); ModelBlockB is the
    camera `float rot[9]; Vec3 pos;` (PlaceF/Mtx33 copies flatten differently; ModelSaveBlockB still 0).
    Unreferenced pool tables added: ghost action names, render-mode names "None".."Black-Out".
  - fn_8003FF6C (skinning matrices, "VBones", 0x694) written: 469 diffs, ours 0x764. Retail blends the virtual bones
    with a paired-single asm block (psq_l/ps_madd over 12 floats from 0.0f; not an approved asm form) - written as C.
    The two PlaceF -> Mtx34 copy loops are MtxExpandPacked's body inlined (MtxExpandPacked is defined later, so a NEW
    2-use inline PlaceToMtx before it). ModelMesh got bones/weights/nBones/weightBase/nWeights (as Shadow2's
    ShadowMesh), ModelEntryMesh.vbones at 0x20.
- u_802154B0 69 -> 72/100: fn_802177F4 (MenuInit, 0x308) 0 diffs; MenuLabelInit 8 -> 0, MenuConfirmPageInit 24 -> 0.
  `new MenuLabel(...)` = MenuItem `static operator new` -> VAlloc + an inline MenuLabel ctor holding MenuLabelInit's
  stores (the folded "<missing string>" is not pooled at the constant-text site, which is why the literal follows
  "navigate"). Pool: sActionNames, unreferenced `static const char* sLoadingText = "Loading..."` carrier, and
  `const char* lbl_804D3458 = "MainMenu"` defined. MenuConfirmPageInit needed locals ok/cancel (button pointer loaded
  once). MenuPage 0x88/0x8C typed as tick(float)/exit() callbacks (GhostHintUpdate/GhostShotExit are stored there).
- Not reached: Cube (38 undrafted functions before "Cube.cpp").

### 2026-12-14 opus-1 notes (ds/opus-1, p30: library gap + asm rule round)
- dolphin/os/OSThread.c (dolsdk2004 source, unchanged) added as its own SDK unit: .text 0x8031439C-0x80315FE8, .data
  0x803C9AE0-0x803CA2F0 (OSCheckActiveThreads strings), .bss RunQueue/IdleThread/DefaultThread/IdleContext, .sdata
  SwitchThreadCallback + "", .sbss RunQueueBits/Hint/Reschedule. 26/26 match first try, main.dol OK. lbl_803C9EEE
  (a false label inside the string pool: three game asset-hash constants 0x803C9EEE in u_80142E88) removed from
  symbols.txt and blocked with config.yml `block_relocations: target .data:0x803C9EEE`.
- Runtime.PPCEABI.H/__mem.c (TP source, already in src/ but unbuilt) added: .init 0x800050B4-0x800051EC, memset /
  __fill_mem / memcpy 3/3 (retail order is the reverse of the source: the Runtime flags' `-inline deferred`). Only
  edit: `#include <cstring>` (MSL) instead of <dolphin.h>, which the Runtime include paths cannot reach.
- dolphin/os/__start.c (dolsdk2004, unchanged) added: .init 0x800051EC-0x800054EC + .sbss Debug_BBA; __check_pad3,
  __set/__get_debug_bba, __start, __init_registers, __init_data 6/6.
- TRK targsupp.s (TP assembly, already in src/ but unbuilt; the original is a .s file) added: .text 0x802E8DC0-0x802E8DE0,
  TRKAccessFile/OpenFile/CloseFile/PositionFile 4/4 (the 8 bytes before are its `.balign 16` padding).
- fn_802F4B38 = MSL `fmax` (x>=y, x<y, isnan(x) via float.h's inline __fpclassifyd): new unit
  MSL_C/.../Double_precision/fminmaxdim.c (file name a guess from link order, math flags), 1/1. Renamed fn_802F4B38 ->
  fmax (symbols.txt, u_8020D47C's extern now `double fmax(double, double)`: retail frsp's its result).
- dolphin/amcnotstub/amcnotstub.c (dolsdk2004, unchanged): AMC_IsStub 1/1, new DolphinLib "amcnotstub" before "ar".
- fn_802FF790 = CARDRename (already in CARDRename.c but outside its split): CARDRename.c .text extended to 0x802FF7D8,
  symbol renamed, `CARDRename` added to config.yml force_active (unreferenced in retail but kept). 1/1.
- dolphin/dsp/dsp_debug.c (dolsdk2004, unchanged): __DSP_debug_printf 1/1 (__DSPGetCurrentTask dead-stripped).
- dolphin/dvd/dvdFatal.c (dolsdk2004, unchanged, -char signed like the other dvd units): __DVDPrintFatalMessage 1/1,
  .sbss FatalFunc (lbl_804D5A10 renamed FatalFunc); the message tables/ShowMessage are dead-stripped.
- Cube byte-swaps (AGENTS asm rule): FileFlushBuffer 4 -> 0, fn_800070C0 2 -> 0, fn_800070E0 4 -> 0, fn_80007118 2 -> 0.
  Built-ins (`*(u32*)p = __lwbrx(p, 0)`, `__stwbrx`, a loop form) compile to frameless leaf code (cmplwi/beqlr/lwbrx/stw);
  a C body with an inline `asm {}` block is frameless too; only `&p` gives the spill frame (wrong meaning). Kept as
  asm with an explicit nofralloc prologue (fralloc emits the spills before the cmplwi) and `bne-` (retail's y bit).
- u_8009DE94 (asm rule): fn_800A1394 37 -> 0 and fn_800A1418 35 -> 0 as CW asm functions (paired-single sin/cos with
  mtfsb1/mtfsb0 31 around the wrap; constants by their existing lbl_804D6AF0.. externs); removed from blocked.txt.
  fn_800A0030 (21) NOT converted: retail has no paired-single or other non-C instructions (lfs/fmuls/fmadds only) and
  C already gives retail's exact schedule; only FPR colouring differs (v.x/v.y/v.z = f6/f7/f8 in retail, f7/f3/f8 ours).
  Tried: x/y/z locals (both declaration orders), rx/ry/rz locals, Vec3 temp copied whole or per field: all identical.
- u_8003CC90: fn_8003F15C now uses game/vecnorm.h's VecNormalize (Lead-approved for this partly matched unit;
  C stand-in removed): 423 -> 213. fn_8003FF6C blend loop as an inline asm block (register variables; ps_add zero
  from a 0.0f local, ctr loop, psq_l/ps_madd/psq_st): 469 -> 344, size 0x764 -> 0x690 (retail 0x694). The compiler
  gives retail's f31 zero / f30 weight / f0-f5 sums / f6-f8 temps; declaring bp/wp before cnt gives retail's r7/r8.
  Left in the block: j/w in r5/r6 (retail r6/r5; declaring w before d is worse), mats in r22 (retail r21), and the
  scheduler interleaves psq_l/ps_madd differently (written in retail order or loads-then-madds: same output).
- NEW unit dolphin/amcExi2/AmcExi2Comm.c (NonMatching, DolphinLib "amcExi2", SDK flags like SISamplingRate.c;
  file/lib names are guesses): the real AMC EXI2 driver (dolsdk has only amcstubs). Splits .text 0x8031DE10-0x8031EAF4,
  .data 0x803CAA94 ("Can't select EXI2 port!\n"), .bss 0x804AA1A8 (0x18 control block), .sdata 0x804D3F98 (two
  pointers), .sbss 0x804D5C68. 12/17: fn_8031DE10 = EXIImm for channel 2 (needs `s32 chan = 2;` local: retail keeps
  2 in r21 and does mulli for the unmask shift), fn_8031E054 = EXISync with EXIBios's CompleteTransfer as an inline
  with a chan parameter (absolute 0xCC006838 load), fn_8031E1EC (clear ints), fn_8031E298/E318 (select/deselect),
  fn_8031E380 (PI debug handler), fn_8031E3D0, fn_8031E410 (__SIRegs[15] = 0), fn_8031E450, EXI2_EnableInterrupts,
  EXI2_Reserve/Unreserve. File-level `#pragma auto_inline off` (evidence: retail calls every small helper defined
  above its callers). Open: fn_8031E22C 4 (epilogue `lwz r0` before `mr r3,r31`), EXI2_Init 35 / EXI2_Poll 13 /
  EXI2_WriteN 34 / EXI2_ReadN 139: retail frames are 8 bytes bigger per command sent (each command word has its own
  slot: a `static inline void WriteCmd(u32 cmd)` helper got WriteN 34 -> 32 but Init's layout still differs; not
  kept). Exi2Open is a NEW inline helper (the identical select + read-command block in EXI2_Poll and EXI2_ReadN).
  DECISION: the "Can't select" message calls the game's DebugPrintf__FPCce (C++ mangled, in Cube) from this C file;
  written as C `DebugPrintf`, so the reloc name differs until the Lead decides the real callee name.
- Not reached: auto_03_8033F990 (Hu_IsStub + odemuexi2 DebuggerDriver DB* in reverse order = `-inline deferred`, plus
  fn_8033FDF4..fn_803411A4, 48 functions, no reference source in refs/).

### 2026-12-22 opus-1 p33 notes (ds/opus-1): Phase 1 first drafts (all compile; no unit flipped)
- CubeTev fn_8010F110 319: register/layout diffs. TevSqrt is a C stand-in for the FastSqrt asm (retail likely expands an inline per texture; not done).
- u_80064FD4 PlayerModelUpdate 43: frame matches; found register r27 vs r31, DebugPrintf scheduling. Tried reordering locals.
- u_8011818C fn_8011F66C 137, fn_8011FCEC 193: register order; fn_8011FCEC HUD block has an `addi r29,r28,16` pointer in retail (adding the local: 325). fn_80117FF8 returns int; ItemStateEntry.name at 0x0C.
- u_80140A30 HuntBotScore 135: inner loop has a `li; mr` zero copy, probably an inline not reconstructed. Declarations fixed (GhostNotify takes void*).
- Turf fn_80013FBC 13, fn_800137DC 230 (material struct as f64 gives the retail copy shape, sits 4 bytes off); TurfSetDef now matches (camera position typed Vec in TurfDef).
- u_800B1834 fn_800B29FC matches (returns int; OwnerValue takes Vec3*), fn_800B4414 5, fn_800B4D94 5: only the radius `lfs` scheduled before the four colour byte loads. [p89: 0 with DebugDrawSphere floats first]
- u_801B47CC fn_801B6C18 13 (register names), fn_801B78C4 10 (retail reads set->a14 before the last branch), fn_801B7B88 23: the 0xC06 query sits above the name-query temporaries and the frame is 16 bytes larger, maybe an inlined helper (not invented).
- u_80120D98 HazardTargetAimDir 182: register allocation only as far as inspected (owner/list/self/i). NEW inline HazardTargetRemove (returns s32; retail keeps the result in a register and tests it with cmpwi).

### 2026-12-22 opus-1 p34 notes (ds/opus-1): Phase 1 drafts (all compile; no unit flipped)
- u_801F7F48: CrouchDrawA (was fn_801FAEE8; symbol renamed) 110 diffs, fn_801FC08C 342 (C stand-in for the vecnorm.h block). Inline CrouchTint (block repeated in the unwritten fn_801FB320).
- u_80202AB8: HostActorReset and HostActorBegin match; fn_80204A6C 73 (r29/r31 and local.x store order). The 0x400 reply is 0x20 bytes. Inlines AttachHostLinks, HostHoldExpired, HostBeginExpired (the last two repeat the callback bodies).
- AppMain: fn_80087BB0 matches; fn_80087428 4 (constant scheduling in TextSetStyle); fn_800880F8 255 (pooled "" offset; strings of the unwritten fn_80086B9C come first). SendQuery is a copy of Fuel.cpp's inline.
- u_80068004: AimInputFromPad 404 (C stand-in for VecNormalize: retail has the asm block twice plus once in place).
- u_8009DE94: fn_800A5558 263 (frame 16 bytes short in the handle helper's expansion), fn_800A59B0 413, fn_800A6054 19. ActorGetMatrix is kept out of line with auto_inline off (retail calls it). [p89: fn_800A5558 and fn_800A6054 match]
- u_801C02FC: fn_801C39E0 matches; fn_801C02FC 5 (string offsets: the action table's "" is pooled before "[FASSVE]" in retail), fn_801C0C14 5 (r0/r4 for the query constants).
- u_802C9818: fn_802CB654 matches; fn_802CAFF4 7 (load order of the 0.01 product); fn_802C9818 292 (mostly one-instruction shift and string offset).
- Script: fn_80084CF4 2; fn_80083534 259: retail keeps the argument reads of the compiled-out native calls on the stack, our compiler removes them (int and f32 arrays both tried).

### 2026-12-22 opus-1 p40 (Phase 1, first source)
- u_80227DD8: fn_80228688 (47 diffs: r1 slots / register of the vertex loop), fn_80228AE4 (126: retail does not hoist dy*dy out of the inner loop; FastSqrt kept as the C stand-in, the asm form only gives 117), fn_80228D0C (132: register ranking in the unrolled oldest-slot search; declaration orders tried). fn_80228AE4 is extern "C". The 0x8049F380 box is used as a separate object; retail addresses it from the spot texture's base in fn_80228AE4.
- u_8006C604: fn_800770F8 matches (parameter typed u8*; FearActor.c declares its 4th parameter as int, it is a float*). fn_80077330 (177: contact clearing loop is not strength-reduced; loop forms tried). It clears contactHit/prevContactHit with integer stores, written as an (int*) cast: the array types need a decision. [p89: fn_80077330 matches]
- u_801D9A70: fn_801DB48C, fn_801DB8FC, fn_801DC1C4, fn_801DDBC0, fn_801DDEF0 match. fn_801DC498 and fn_801DD61C: what differs is mostly the "onLostTarget" string at pool offset 0 (retail 0x67 into the pool; the earlier strings belong to fn_801D9A70), plus li/addi order in DD61C. fn_801DCA38 2 (li r4 / addi r3 order), fn_801DD05C 2 (`li r4,3` vs r0).

### 2026-12-22 opus-1 p42 (Phase 1, first source; Sonnet)
- u_800EBBB8: fn_800ED4CC matches; fn_800ED150 103 diffs (colour byte registers; declaration orders and an inline tried). fn_800ECB10 takes GXTexObj* (Store.c prototypes updated).
- u_80134164: fn_80135F6C, fn_801362A4, fn_80136594 match.
- u_8013CA38: fn_8013D520, fn_8013D7B8, fn_8013ECD0, fn_8013F130 match. fn_8013CFC4 11 diffs (StrHash loop registers; the other StrHash form gives the same). fn_8013CACC 142: C stand-in for the paired-single sqrt (asm only in matched units).
- FearMap2: fn_80202534 matches. fn_801FD994 (196: frame 0x80 vs 0x90), fn_801FE068 (143), fn_801FF2B0 (450), fn_801FF9A4 (237), fn_80200670 (373: structure differs, TextSet* u16 constants are li in retail), fn_80200D28 (32), fn_802016DC (106), fn_80201DC0 (44), fn_80202194 (241), fn_80202728 (110: retail keeps pointers to two fields, maybe an inline with pointer parameters). Struct names and MapLights size are guesses. The case 0x6901 copy loop in fn_80202194 reproduces a retail bug (index never advances). Retail addresses gFearMtx and 0x8049D2B0 from lbl_8049D208, so the u_801FCA4C .bss split at 8049D280-8049D2B0 looks wrong (splits.txt not changed).

### 2026-12-22 opus-1 p44 (Phase 1, first source)
- u_8013CA38: fn_8013F6C8 matches; fn_8013FCF0 (6) and fn_801403D0 (3) are code matches, the rest is string-pool offsets; fn_801406B0 44 -> 1 (same). fn_8013F4B8 4 (count/temp registers r29/r27), fn_8013F8E8 37, fn_80140030 15 and fn_801401B8 23 (r28/r29 swap, StrHash seed copy order). New inlines HudNameTexture (retail has fn_801409EC's body inline twice in fn_8013F8E8), HuntColorName (body twice in fn_8013FCF0), seeded StrHash. `#pragma auto_inline off/on` around fn_8013EB40 (retail calls it from fn_8013F8E8).
- u_80112308 (first source): MATCH fn_80111404, fn_80114EC8, fn_80115C18, fn_80116078; fn_80115488/1566C/15850/15A34
  89.3% -> 100 by rewriting the inline GfxFbNewTex (allocation inside it, image local, separate index increment).
  Drafts: fn_8010F850 15, fn_8010FB24 9 (FPR order), fn_8011184C 33 (register assignment), GfxSetMaterial 154
  (retail addresses the channel data from gChanDefaults: data of this unit), fn_80113AF4 175, fn_80113DBC 159,
  fn_801140E8 317, fn_801145FC 209, fn_8011498C 173, fn_80114C4C 157 (all wait for the asm VecNormalize; C stand-in).
  GfxLightsFlush now takes the three arguments it forwards (mangled GfxLightsFlush__Fv ->
  GfxLightsFlush__FP11_GXLightObjP14TevLightParamsi; Lead to confirm). fn_800A3990 takes (int id).
- u_80192AC4: fn_80193350 first source, 36 diffs (retail holds &lbl_803A8FD8[13].anims[v] in r27; pointer local,
  reference and helper forms were worse; new static inline QueryGet, a copy of the one in u_8022CE78).
### 2026-12-23 sonnet-2 p47 (Phase 1 drafts, game/Msx.cpp and game/u_8003CC90.cpp; no unit flipped)
- Msx 47 -> 49/71. fn_80173E20, fn_801740EC match. Drafted (diffs): fn_80170348 34 (i/off swap in the inlined 768/910 loops, lis order of the reverb table, li register), fn_80171250 36 and fn_80171618 33 (callee-saved ranking + strings), fn_801719BC 4, fn_80171D00 4, fn_80171F40 39 (box-test load order), fn_801723B8 1 and fn_801738D8 1 (string offset), fn_8017575C 4 (strings), fn_80175A90 138 (retail uses the asm VecNormalizeLen0; C stand-in). Strings resolve once fn_80170B14 / 80170F64 / 801710E4 are written. fn_8016EDD8 26 -> 24 (local order). Keep definitions in address order (string pool).
- u_8003CC90 28 -> 31/52. Match: fn_8003D1A0, fn_8003CF98 (was 99; inline ModelUnrelocate), fn_8003DCBC (function-local static = lbl_804D4394/4398). Drafted: fn_8003E1C8 17 (b/v register swap; decl orders, reference, pointer stepping tried), fn_8003E620 101 (register order), fn_8003FB58 260, fn_8004189C 176, fn_80041B64 150 (these three: retail inlines the asm VecNormalize, C stand-in), fn_8004065C 7 (offset/counter induction order; view cast, local counter, helper tried). fn_8003E0FC 33 -> 11.
- Note: the 2026-12 note saying fn_8003F15C uses vecnorm.h does not match the source, which has a C stand-in.

### 2026-12-23 opus-1 p52 (Phase 1 first source: ModInfo, u_800C99E8, u_802154B0)
- ModInfo (all compile, none match): fn_8003A1F0 109 diffs, fn_8003A3F0 114, ModelSetMatrix 158, ModelAnimate 183,
  fn_8003AE54 256, fn_8003B538 130. ModelDb/ModelBone laid out; fn_8003ADD4 params retyped (still matches).
  FastSqrt is the C stand-in; Fits is a copy of the helper in u_800265C8.cpp.
- u_800C99E8, matched: fn_800CB8BC, fn_800CD5D8, fn_800CE328, fn_800CE538, fn_800CE75C, fn_800CE96C.
  Open: fn_800C9D3C 35 (retail steps the counter before the offset), fn_800CBAA0 97, fn_800CC308 318 (mostly stack
  offsets: retail's message struct lies between the hit and the top/bottom vectors), fn_800CCA88 332, fn_800CCFE8 383,
  fn_800CDD10 382, fn_800CEEC8 57 and fn_800CF064 53 (retail keeps q.actor in r31 and reloads the list end each step;
  ours moves registers and loop layout; for/while forms of the search and a local for q.actor tried).
  fn_800B4C50 is declared floats-last here as in other Matching users; its definition is floats-first (same registers).
- u_802154B0 72 -> 74/100: fn_80215654 (menu fade, through the inline MenuDrawCurrent, also used by fn_80215B40,
  still 0) and fn_80217C3C (in-game menu page; two new inline constructors, MenuLabel by key hash and MenuButtonA).

### 2026-12-23 opus-1 p53 (Phase 1 first source: u_802154B0, u_80161FF4; no unit flipped)
- u_802154B0 74 -> 92/100. 0 diffs: fn_802181EC, fn_80218650, fn_80218BF8, fn_80219260, fn_8021A298, fn_8021AA14,
  fn_8021C13C, fn_8021C818, fn_8021D0B8, fn_8021E09C, fn_8021E9FC, fn_8021F120, fn_8021F454, fn_8021FDC4,
  fn_8022034C and __sinit (was fn_80220A7C); also fn_802200A8 (21 -> 0) and MenuReturnToMain (6 -> 0).
- fn_8021AE24 7 (retail schedules `mr r31,r3` before the `lis` of the page compare; ternary and reversed compare).
- fn_8021DCF4 12 -> 15: it inlines MenuPageClear, which now indexes page->items[i] (needed by __sinit and
  MenuReturnToMain). Inline helper, predecrement and declaration moves did not recover it.
- The fifteen menu pages are defined in the unit (retail addresses them from the pooled .bss base); merged .bss
  symbols split into 0xC8 each. SAMPause__Fv is called with 0/1 in r3 (name probably wrong; not changed).
- u_80161FF4 33 -> 36/59. 0 diffs: fn_80162EDC, fn_801635F4, fn_80163A80. Fn80161FF4 359 and Fn8016295C 339: complete
  logic, C stand-ins for the VecNormalize and FastSqrt asm blocks (not allowed until the unit is Matching).

### 2026-12-23 opus-1 p58 (Part A: tidy and add 16 matching drafts; Part B: first source; no unit flipped)

Part A, all 0 diffs: u_801AE50C fn_801AF410/AF4D0 (a bool return removes the last diff)/AF5AC/AF71C/B2168/B44E4
(AF674 retyped to the shared types); Cube fn_800091D4, fn_8000AEF4 (takes a file name; AppMain.c still declares it
with no argument); u_80192AC4 fn_801946CC; u_80134164 fn_80135B5C/fn_80135D20; u_80093BF0 fn_800983FC/fn_8009851C;
u_800EBBB8 fn_800EC9DC; u_80161FF4 fn_8016400C; u_8029E714 fn_8029F0BC/802A0378/802A1418. Ten plain fn_ functions
of u_8029E714 were C++-mangled (0% in report.json) and are now extern "C" (100%).

Part B:
- u_801AE50C fn_801B455C 1 (string-pool offset: names before "\n" missing), fn_801B3DE8 103 (FastSqrt stand-in
  shrinks the frame; IVec3 copies word by word, retail in pairs). auto_inline off around fn_801B2168.
- u_8029E714, 0 diffs: fn_8029EDCC, F4B8, FE54, 802A2210 (twin of Actor62Msg), 2638, 2A7C, 3F80, 51EC, 5410, 5920,
  664C, 6C48.
- fn_8029E714 7 (pool offsets -1: the empty string of the state table's names). fn_802A0D2C 12 (path fraction
  loaded before the length call). fn_802A163C 263 lines, nearly all stack offsets from the C square root; last
  "7 else 0" return is branchless.
- fn_802A3864: we unroll the texture loop and retail does not (report shows it as unmatched altogether). A count
  local and an inline helper did not stop it. Same code as u_8028865C ClockBuildPageEntries, also unmatched.
- fn_802A42C4 265: frame 0x20 short, setup of the normal scheduled differently. fn_802A5C5C 11: retail loads 0.0f
  after the abs/max.
- DbRoom fn_8001A30C 68: order of the box setup, registers of the filter loop. The 0xC unwritten bytes of
  CastSphere come from the frame size; fn_8001AAB8 reads move+0xC..0x24, so that argument is probably a record.
- Not drafted here (not in the task): fn_802A12BC, 1568, 2C94, 3688, 3EFC, 5814.

### 2026-12-23 opus-1 p73 (Phase 1 first source: 18 functions of game/u_8008DCDC; not flipped)
- unit.py: 25/67 -> 28/67 match. Matched: fn_8008EE1C, fn_8008F8C4, fn_8009352C. No function got worse;
  fn_80090DF8 15 -> 13.
- Drafts (unit.py positional diffs): Fn8008E33C 156, fn_8008E5CC 121, AnimApply 153, fn_8008FBD8 247, fn_80090778 /
  fn_80090974 / fn_80090B74 39 each, fn_80090EA4 13, Fn800910FC 131, fn_800914AC 136, fn_8009180C 246,
  fn_80091BF4 45, fn_80091E60 286, fn_800925C8 100 (registers and stack slots), fn_800929C0 286 (C FastSqrt
  stand-in).
- Recurring: where the record index is a variable, retail keeps &items in a saved register across
  BufferArray<AnimItem>::Resize (as in fn_8008DE4C).
- Types: AnimTrack {anim, prevTime, time}, AnimRequest (AnimItem 0x28 and 0x40), AnimKey, AnimTrackInfo, AnimRotKey,
  AnimRot, AnimEntry arrays 0x24-0x4E, AnimBonePose, AnimMask, AnimEndMsg (0xC06), AnimNodeMsg (0xC02).
- Signature questions (symbols.txt unchanged): Fn800910FC__Fiif takes a Vec3* as its second int; AnimApply__FiPcii's
  third int is the bone map ModelAnimate returns. fn_800914AC has exits with no return value.
- fn_80091BF4's "%s" strings sit at retail pool offsets only once the earlier printing functions are drafted.

### 2026-12-23 opus-1 p74 (Phase 1 first drafts of eight large functions; no unit flipped; Sonnet)
- u_800265C8 fn_8002828C: first draft, 332 diffs (fmadds operand order, int->float slot order, k=0/1 code shape).
  fn_8009FC6C concatenates into an uninitialised Mtx34, as retail does.
- AppMain fn_80086B9C: first draft, 152 diffs. Retail passes the level buffer to AppSystemsInit__Fv (the name may
  be wrong; not changed). FontDesc moved to include/game/fontdesc.h; AppDrawStartFrames shared with fn_80088574.
- u_8012C5A0 fn_8012CB60: 24 diffs (saved register swap). MineTrigger also took fn_8012D2A8 from 284 to 131.
- u_8012E648 fn_80130368: matches.
- Msx fn_80175030: only 5 string-pool offset diffs.
- u_801AE50C fn_801AF7EC: 92 diffs (probe-loop register order, a few stack/load-order swaps). Retail passes
  boxes[10], one past the end, to its second ray test.
- u_801DE7A0 fn_801DF948: 477 diffs with a C stand-in for VecNormalize (438 with the shared asm one, which the
  unit may not use until it fully matches); register names, allocator indexing forms.
- u_80294548 fn_80294564: only 8 string-pool offset diffs.

### 2026-12-24 opus-1 p76 (Phase 1 first source: eight large functions; no unit flipped; Sonnet)
- ModInfo fn_80039958: first draft, 451 diffs (registers, two extra mr from the inlined helpers). No callers, so
  its parameters are a guess. u_8012E648 fn_8012F350: matches (the initialiser of its static wait time is a guess).
- u_801AE50C fn_801B3610: 13 diffs (FPR numbering in the 0x1501 distance check).
- FearMap2 fn_801FE2D0: 66 diffs, registers only. StrHash/toupper there are a copy of ModInfo's (same body).
- FearMap2 fn_801FEACC: first draft, 448 diffs. Retail addresses lbl_8049D208 and gFearMtx from one base, so
  they look like one file's .bss. It takes the frame time now (fn_801FDF38 passes it on and still matches).
- u_80227DD8 fn_80227DD8: first draft, 470 diffs, mostly stack offsets (the asm FastSqrt/VecNormalize spills are
  missing from the C stand-ins). The large-mark "right" vector reads basis rot m[0][0], m[0][1], m[1][2].
- u_80259AB0 fn_8025D9E8: first draft, 502 diffs (stack and FPR saves, C stand-in VecNormalize).
- u_802C9818 fn_802C9D1C: first draft, 429 diffs raw but close in shape (register choice for two clamped
  values, stack offsets).

### 2026-12-24 opus-1 p78 (Phase 1 first source: eight large functions; no unit flipped; Sonnet)

Report fuzzy % (unit.py diff counts where not matched). No existing function got worse; main.dol OK.

- u_800265C8 fn_80029080: 0 -> 98.8. One instruction short: retail recomputes the handle/index quotient in case 0x400.
- u_800C99E8 fn_800CA1B0: 0 -> 98.6, mostly stack slots and registers. extern "C" 4th param is PlaceF* here, callers
  in u_801F2DA4 / u_801F7F48 declare Mtx34*. New inline QuatConjugate (6 identical blocks).
- u_800EEFAC fn_800EF334: 0 -> 82.6 (frame 0x130 vs 0x190: C stand-in for VecNormalize). fn_800EFF88 keeps its own
  body (sharing the helper lowered it). "QUERY" string offset is +30. fn_800EFD80 91.5 -> 96.4.
- u_800FA004 fn_800FB630: matches. New inline TeamEmitterSetup.
- FearMap2 fn_801FFD78: 0 -> 97.7, registers only. The file now includes dolphin/gx.h.
- u_80294548 fn_80297CDC: 0 -> 98.2, registers only (pitch clamp, turn-step min/max). Owner +0x24C is now `Vec3 rot`.
- u_8029E714 fn_802A2C94: 0 -> 93.2 (frame 0x360 vs 0x390: C stand-in for VecNormalize). Twin of u_802A815C
  Actor62UpdatePath; Vec3Blend and PosOrZero are copies of its static inlines.
- u_802D4D18 RideHostUpdate: 0 -> 97.8, registers and one load order. Sibling of fn_80297CDC.

### 2026-12-24 p84 (Phase 1 drafts; diffs = tools/matching/unit.py)
All were undrafted before. Nothing flipped; no function got worse (report.json).
- Cube: matched fn_800065D8, fn_800087E8, fn_8000895C, fn_80008F64, fn_8000B970, fn_8000BA8C. Open: fn_80007254 53
  (register use in the tap loops), fn_80009398 48 (fov clamp registers, as fn_800094D8), GfxFrameBegin 37 (one missing
  `mr r4,r3` of the FIFO use), fn_8000AC60 2 (string-pool offsets). auto_inline off around fn_800065D8.
- DbRoom: fn_8001BC84 31 (callee-saved registers; retail recomputes owner/32).
- u_8002A274: fn_8002CBE4 90 (FastSqrt C stand-in), fn_80032E54 65 (stack copy of the point), fn_800345BC 119 (FPR
  saves), fn_80034F74 48 (load order), fn_80036020 118 (early loads, f30/f31), fn_80036BF0 37 (scheduling).
  auto_inline off around fn_8002CBE4 and fn_80034F74 (retail calls them).
- ModInfo: fn_800390F4 47 (retail recomputes the slot address after VFree).
- u_80093BF0: matched fn_8009426C, fn_800958CC, fn_80096C74, fn_80097DD0, fn_800980F8, fn_8009863C. Open: fn_80097CDC
  58 (retail reaches lbl_80448760 from the lbl_80448340 base: the objects look defined in this unit).
- Msx: matched fn_80170B14. fn_80170F64 9 and fn_801710E4 9 (r3/r4 swap), over a shared SongQAdd static inline
  (identical retail bodies; name from the error string).

### 2026-12-24 opus-1 p91 (Phase 2 work round; no unit flipped; main.dol unchanged)
- u_8011818C 32/49. IsValidAttackTarget 98.1. Left: ItemSetupNearest (table-copy scheduling), the three pickers (retail
  keeps each query result in its own register), StatusEvent (rand-percent float regs), ActionEvent (stack slot order),
  TargetEvent (r28/r29), DropEvent (float reg), DrawItemStatusIcons, ItemSelectState.
- u_800886C8 (FxDrawStrip family raised with scoped auto_inline pairs), CubeTev (stage counters) and u_8028009C (page
  functions, PadUpdate): partial, see the p91 commits.
- u_8023824C 9/22: the local String stand-in was wrong (0xC bytes); game/string.h plus lookup inlines raised all
  scans/state functions to 88-99. The stored state id in ExtraApplyDamageTick is 0xEA31D667.
- u_8023B96C 5/12: RulesVarAccess, RulesVarChanged match (changed values are sent to list[0], not to object 0).
  Left: RulesShutdown/Init/Draw bss base pooling (lbl_803BE3A8), PlayerMsg handicap points (int->float->int in each arm).
- u_800FDDE4 12/26: HudHashText / HudExpireEntry inlines; HudNotifySet 99.9 with corrected message ids.
- u_8025ECF8 86/101: ShellCrabUpdate, fn_80261480, fn_80261D58 untouched.
- u_8002A274 25/62: the box sweep fn_8002AD50 takes radius before the hit buffer (fixes DbRoom fn_8001AAB8).
  StreamSlotIdle (li r4 / clrlwi), fn_80032014 (r5/r6), fn_80034E30 (register only), fn_8003511C (float reg order) left.
- DbRoom 46/76: CastFilterHits inline. fn_800228F4 reloads lbl_804D4264 per field (reference parameter and direct
  indexing both worse). fn_80021284 8, fn_8001ACD4 8 (registers).
- FearMap2 18/35. Evidence: fn_801FD994 addresses gFearMtx as lbl_8049D208+0x78 (one object or same-file statics; not
  changed, symbols.txt says two).

### 2026-12-24 task p92 (opus-1): per-function match gains, second half

- u_8003CC90: fn_8003D988 79->98, fn_8003DCBC 0->100.
- u_80125DE4: PickupKeyCmdMsg 75->96, PickupKeyInit 83->100.
- u_80181644: fn_80181644 94.6->94.8.
- u_8018FAE8: GhostHintInput 70->90.
- u_801A28A4: GeistA28A4DogFetchCheck 82->94, GeistA28A4DogFetchRetreatUpdate 88->97, GeistA28A4FetchTrackUpdate
  88->99, GeistA28A4SplineDebugMsg 78->95, GeistA28A4StateAttach 88->95.
- u_801A6094: DogActorInitBehaviour 79->98, GeistA7F94EnterFleeState 87->100.
- u_801AADA8: FSHSVEFollowBegin 93->94, FSHSVEFollowProcess 93->96, FSHSVEFollowTargetUpdate 85->97,
  FSHSVEFollowUpdate 90->98, FSHSVEFrameUpdate 86->96, FSHSVEPickNextState 80->98, FSHSVETargetFollowCheck 88->97,
  UpdateFSHSVE 91->94.
- u_801D4738: fn_801D72F8 70->100, fn_801D77C4 84->85.
- u_80237690: fn_802376BC 89->90. [p116: solved, unit linked]
- u_8023FA5C: HydraOnBehaviourStateMessage 85->99, SkinnedActorOnHitEvent 90->100, WalkChildNodes 75->100.
- u_80290C58: HostCarrierDropUpdate 92->94, HostEngageTargetUpdate 85->98, HostFollowLineCarryUpdate 78->97,
  HostFollowLineUpdate 84->100, HostLungeUpdate 86->94, HostUpdateBehaviour 80->95.
- u_802B7120: ActorStateTick802B7FD0 89->90.
- u_802BB1F4: FshSveBehCheckDetach 89->96, FshSveCheckTargetId 84->100, FshSveFollowAimUpdate 84->95,
  FshSveFollowStateUpdate 81->97, FshSveFollowUpdate 81->95, FshSveQueryResponse 85->98, FshSveThrowBegin 95->97,
  fn_802BB1F4 88->88, fn_802BB8E0 74->90.
- u_802CBB44: ActorCollisionHitCallback 81->91.
- u_802D4D18: RideApplyDamage 85->96, RideUpdatePartVisuals 92->93.
- u_802052B4: TurretGunOpenMsg 76->86.
- u_802CED5C: six functions given C linkage (0 -> 92-100).
- Left: FshSve/FSHSVE twins differ mostly by register order; fn_8003FF6C and ModelRestRotation callers need the
  paired-single asm forms; vecnorm.h functions only in units that can fully match.

### 2026-12-25 opus-1 p101 (Phase 2 near-miss sweep; no unit flipped)

Full match: u_801B47CC (36 -> 47/47, ready to flip). u_801AE50C +1, u_801EDE74 36 -> 40/41, u_800E48A0 14 -> 16/18,
u_801C02FC 168 -> 171/172, u_801DE7A0 fn_801DECA8, u_8020D47C PossessSelectSlotAnimUpdate (__FPv -> __FPvi), Cube
fn_800097B4/80009848/8000B604, u_80176044 GunAimStateCheck801778F0, u_80290C58 HostInitBehaviour, u_802A9824
AllyNearCallback. Partial: u_800FA004 TeamBaseUpdate 21 -> 11, u_80150300 HostTypeUpdateK 22 -> 10.

What worked: repeated blocks as static inlines; `x / 2.0f` where `x * 0.5f` gives swapped constant operands; store the
query hash before the result; an argument missing from a call or prototype (a higher register than ours, or a reload
into r3, shows it).

Tried, no gain (reverted): u_800B1834 limit ternary; u_80150300 HostTypeEnter0B (decl order); u_801BE008 subtraction
order; u_801F7F48 CrouchUpdate late decl; u_80259AB0 RicoUpdateState4 fabsf; u_8012C5A0 MineExplode typed param;
u_800EBBB8 no size local; u_801DE7A0 fn_801E00C0 decl orders; u_8003B98C fn_8003C008; u_802DDEDC AimBehScan; u_800C5028
ActorAnimState, SlotAppend; u_800886C8 FxDispatchScrollSource; u_800D32E8 PadButtonState button struct; u_8024E5D0
HostStateMsgHandler store order; u_80290C58 HostFleeEnterState RandUnit; u_800FDDE4 HudTimerReset/HudNotifyCheck;
u_80100EB0/u_80153C10 hash-first; u_8023B96C fn_800A3990(handle).

### 2026-12-25 sonnet-1 p107 (Phase 2; u_8024CAA0 linked, u_802052B4 one instruction position short)
- fn_800BAFF8: floats first (only u_800C99E8 fn_800CDD10 tells the orders apart). u_80294548 not linked: needs a shared emitter list type and new base names (user decision).
- u_8024CAA0: ScannableRailMove 115->0 (`const void*` first parameter), unit linked with its data.
- u_802052B4: TurretWeaponMessage 272->0, TurretInit 156->0, TurretAimUpdate 252->0 (`Actor*`), TurretWeaponUpdate 319->2 aligned (one store, desc.fb4 of the 2nd emitter, scheduled later in
  retail; no change from chained zeros, beacon by member/struct/pointer, a setter inline). TurretFireUpdate 0 with vecnorm.h and an `Actor*` parameter (tested), kept with the C stand-in.
- u_80120D98: HazardZoneNodeCheck 11->0, HazardActorInit 56->0. HazardMsgHandler 26 is the only open function (retail colours owner r31, data r30 first).
- u_801AE50C: fn_801AE50C 7->0, EnemyCopyState 28->0, fn_801AF7EC 36->10 (last block order x,y,z). fn_801AEEF0 (11 real) unchanged; fn_801B3DE8 waits for the asm FastSqrt.
- u_800C99E8: fn_800CA1B0 66->0. fn_800CDD10 14, fn_800CCA88 294 unchanged.
- u_8025ECF8: fn_80264D5C 26->19, fn_80265ACC conversion slots right (animA copied twice), ShellRollDustStart 84.0->88.3% (`p` is not kept in registers in retail; array, inline copy and
  struct copy forms all are; `double h` proven by the frsp).
- u_80068004: RepelPush 116->40 aligned. PlayerAimUpdate 348 and AimAssistUpdate unchanged (with the asm helpers in place 98 and 76; retail keeps one `bob` variable in f4).
- u_8018D2D4: GhostShotDrawSprite 33->30 (FPR ranks). GhostShotDrawBeam 124 (retail shares no products; in-place corners, struct, rotate inlines all do), GhostShotDrawAll 58 (alpha byte order).
- u_802A9824 AllyMsg unchanged (retail keeps the first m[0] in r4).

### 2026-12-25 opus-1 p111 (Phase 2, close the gaps)
- Matched: Turf fn_80013FBC (`void*` parameter), TurfReleaseFinished (78->0; our code had passed 0 to StreamFree, retail passes the zone's items), u_8002A274 fn_80034E30, u_802B7120 ActorInitCollection802B8308 (state reread from the actor) and ActorFollowUpdate802B860C (`void*` owner, FP5Actor->FPv).
- Turf TurfZoneStart 127->8, TurfFileHandler 92->29 (TurfCarve inline), TurfShutdown 72->3, fn_800137DC 230 unchanged (material struct).
- u_800D32E8 EmitterSetEnabled 70->4 (bank/sub locals, scaled-length inline; the length comes out in f0, retail f1).
- u_802B7120 ActorStateTick 140->178 by count but 90.5->97.3% (behaviour is at actor+0x894, gain scaled before the ratio, clamp with bounds). With a `void* owner` parameter it is 2 diffs (retail's float->int stack slot is +8); name kept because it does not reach 0.
- u_8011818C ItemWearMessage 17->2 (handle in r28/r29). u_8002A274 fn_80036BF0 37->24 (VecSet), fn_80031E48 85->84 (now retail size, __abs).
- Tried, unchanged: CubeTev fn_80107514/80107BD8 82; u_8002A274 fn_8003511C 40, fn_80034F74 48, fn_80036A04 62; u_8003CC90 fn_8003E1C8 17, fn_80042F18/80043270 (registers); ModInfo fn_80039478/80039638 55; FearMap2 fn_80200D28 28 (fn_801FE068 addresses .bss off one base: the unit probably owns it, data split needed); u_80112308 GfxSetMatColor 20/GfxSetAmbColor 29; u_80142E88 fn_80142E9C 4, fn_8014CC10 4, fn_8014E46C 7, fn_8014C858 13; u_8013CA38 fn_8013F4B8 4, fn_80140030 15; u_800D32E8 PadManagerInit 29; u_800FDDE4 HudTimerSet 63, HudTimerTick 52.

### 2026-12-26 opus-1 p112 (Phase 2, close the gaps)
- Matched: McgMsg (u_8022BA30 6/6; fn_8015A4AC parameter order (light, a, shot, active, arg, b, pos) in all six
  files), fn_800CF4B4 + fn_800CFD84 (u_800CF2E0 21/21), CordUpdateIdle, fn_8000F2F0.
- TextureFileLoad 151 -> 45 (retail size now); CordUpdateRun 7 -> 4 (VecNonZero fabs registers).
- Missing arguments found by comparing extern "C" declarations with definitions: fn_800A31A0 (BotEngine),
  fn_8008E824 speed (PlayerGunZoom), fn_800C725C msg (HostRide/B), fn_8008E7D0 anim, fn_80005A64 dt, fn_800891C8 count.
- Correcting 353 "void" declarations of int-returning callees changed no function (reverted).
- Tried, unsolved: BotEngineStart, fn_8029A5E4, SensorSeeActor, HostRideBMsg, PlayerGunZoom, OverlayTick, fn_801BBE28,
  HostDie, MirrorObjRegister, FearRivetDraw, PickupKeyCmdMsg, RideInit, fn_802D35B8, fn_8003C008, GfxSetTint,
  TextureReleaseAll.
### 2026-12-26 sonnet-1 p110 (Phase 2; u_802052B4, u_80120D98, u_8012318C, u_80125B38, u_80294548, u_802997DC linked)
- u_802052B4 14/14 linked: TurretWeaponUpdate 8->0 (EmitterSetEnabled returns int). `TurretFireUpdate__FPvf` -> `__FP5Actorf`. TurnIsZero and TurretClearOwner are ordinary helpers inferred
  from the constant pool order; which statements TurretClearOwner held is a guess.
- u_80120D98 was four files: 80120D98 (shield), 80121BB4 (spline zones), 8012318C (tracking), 80125B38 (HOST_KEY, really the start of u_80125DE4). Evidence: repeated constants in .sdata2,
  second POSSESS string pool, Buffer template functions at a file's end, 8-byte pads. HazardMsgHandler 26->0, `__FP5ActoriP13HazardMsgData` -> `..Datai`.
  u_80121BB4 is open at 21/23 (all 23 with FastSqrt); linking needs six invented base names replaced by BufferArray members.
- u_80294548 (56) and u_802997DC (14) linked. The 0x64 zero bytes are three duplicate weak vtables that the linker leaves as zeros, plus 4 pad. Seven approved renames in u_8025ECF8.
- u_801AE50C not linked: fn_801AF7EC 10, fn_801AEEF0 11 (only the FIRST member of a vector is loaded again / not substituted; no matching example in the game).
- u_802C30A4: BossUpdate, BossSetupHit, BossMsgHandler 0; BossPartInit 30, BossRefreshStates 9, BossUpdateParts 16, BossHitFeedback 6 with the shared normalize.
  fn_802D1640's parameters now stand in the order its body stores them (definition and callers).
- u_800C99E8: fn_800CC308 318->0; fn_800CCFE8 97.2 (first-member riddle); fn_800CADE0 91.4 (25 with the shared normalize).
- u_8025ECF8: ShellCrabUpdate 0 (`__FP5Actor` -> `__FPv`); with the shared normalize fn_80261480 84, fn_80261D58 41; fn_80264D5C 19.
- u_80068004 AimInputFromPad 78.3 (5 with the shared normalize). u_802A9824: AllyUpdate 99.2 (0 with a FastSqrt that uses a second register), AllyMsg one register;
  AllyUpdateState1 17 and AllyTargetFilter 66 with the shared normalize, not changed.
- u_8018D2D4: GhostShotUpdateAll 91.4->97.1 (end drift is a one-pass loop; left: dt is spilled where retail spills 1.1920929e-7). GhostShotDrawAll 58, five forms tried, not kept.
- Open riddle SpeedApproach: retail gives fabs(diff) the lower register, the square the next. The same block is all that is left in fn_801C7D78 (12) and CordAdvance (12).

### 2026-12-26 sonnet-1 p114 (Phase 2; u_80121BB4 and u_80125B38 + u_80125DE4 linked; seven more units ready as a patch)
- u_80121BB4 23/23 linked (six approved BufferArray renames, FastSqrt). u_80125DE4 merged into u_80125B38 (shared key slot, bits and string pool) and linked, 9/9:
  PickupKeyMessage 2->0 (0x405 case is an inline), PickupKeyCmdMsg 29->0 (`__FP5ActorPi` -> `__FP5ActorP11KeyEventMsg`).
- **Finding, NOT approved yet: float abs in the original looks like a small inline with a one-line asm body** (`register float r; asm { fabs r, x }`), and VecNormalize calls it for
  x, y, z and returns 0.0f for a zero vector. With it linkObjSys, u_801CC6D0, u_8022A180, u_801C02FC, u_801EDE74, u_8022ED88 and u_80210D80 match completely and link
  (main.dol identical). Nothing of it is in the tree. Patch: ~/geist-work/ds/sonnet-1-scratch/fabs/link7.patch. It also solves the SpeedApproach riddle of p110.
- With the same helper, scratch only: fn_800EF334 0, fn_800CDD10 14->0, fn_800CADE0 25->14, TweenApply 29->0 (lerp inline), AllyUpdateState1 17->0, AllyTargetFilter 66->34,
  fn_8017DF34 17->0, fn_80264D5C 19->9, CordAdvance 0 (u_80248FC8 52/52, but its constant pool holds constants of stripped functions, so it cannot link). [p116: pool explained except 150.0f]
- u_800EEFAC: fn_800EF334 82.6->85.5, fn_800EFF88 83->21 (registers). u_801AE50C: fn_801B3DE8 97.9->99.2 (0 with the two-register FastSqrt), fn_801AF7EC 10 in scratch, fn_801AEEF0 open.
- u_80181644 40.0f: a dead local leaves no constant; a one-element const array at the trail constants gives the exact pool, but the array is a guess. Decision open.
- First-member riddle (fn_801AEEF0, fn_800CCA88, fn_800CCFE8): only x is loaded again before `v.x += ..`. Tried: direct, VecSub with const / plain pointers, in-place inline, float[3].
- u_80237690 fn_802376BC 107: word loop, second counter, inlines, slot by index, pool struct, Get() are all worse (176-179). TweenMsg stays 5. [p116: solved, unit linked]

### 2026-12-27 opus-1 (Sonnet worker, p121) notes

- Matched: TextureReleaseAll (u_8000F2F0) and TurfShutdown, both with a loop moved into a static inline
  (retail `li rA,0; mr rB,rA`).
- Improved (diffs): ModelBoneHitTest 50->18, ModelBoneHitSweep 141->136, ActorAimOffset3D 23->8 (fuzzy % fell
  98.6->97.7), HudMsgDispatch 63->31, ItemStorePick Random 90->13 / Closest 128->15 / Preferred 176->42,
  SkinnedActorUpdateModel 29->2, fn_802A5C5C 10->7, HostUpdateBehaviour 41->2, HostHandleMessage 40->2.
- Shapes that helped: early-return Min/Max inline gives `bge; b; fmr`; two queries made before either is
  tested; declaration order of a pointer against the typed host.
- Tried without result: RideUpdate/RideInit switch tree (`cmpwi 1; beq; bge; cmpwi 3`), HostAddLinkOffset
  first test (`bne; b; li`), ModInfo fn_8003B400 (retail keeps a dead first store of the size globals).

### 2026-12-27 Sonnet Phase 2 round (p124, agent sonnet-1)
- u_800B5028: fn_800B5E10 missing code written (48->85%), fn_800B5028 (35->69%, fabs is __fabsf after all; its earlier drop was
  from the missing branches). FastSqrt asm still needed.
- u_8020D47C PossessSelectFrameUpdate 75->98.5% (PossessQueryText inline twice, PossessMax, switch with empty case).
- u_80222D60 RivetSelect 39.5->88.6% (two PlaceF placements, player view copy); left FastSqrt and register order.
- u_802317E4 ShardClip 52.4->85.1% (outcode/edge inlines, member copies, signed codes).
- u_80202AB8 HostActorAimTimerCheck 22->60% (HostNameQuery, int differences); rest is VecNormalize asm.
- u_800886C8 six FxBuildScroll* +6..+35% (FxNormalize inline); u_80176044 four normalize users +6..+18%; u_8028865C
  ClockSetupPageBasis/ComputeViewTransform 41->65%, 60->67%; u_8003CC90 fn_8004189C 66->79%, fn_80041B64 37->48%.
  All are C stand-ins (__frsqrte/__fres, sum of three __fabsf); exact match needs the VecNormalize block at unit flip.
- u_8028DA1C HostDriveMsg 38->93% (magic is the usual string hash, retail case order; one "" in the retail string pool is
  unaccounted for), HostDriveSnap 64->77%.
- u_80176044 fn_80177F80 72->93%, fn_80178D54 66->94% (case bodies in retail order, if/else exits).
- u_80080F88 marker id was wrong: 0x4C281E91 -> 0xB3D81E91 (three sites); AnimTrackApplyPose 68->82%.
- u_8002A274 fn_80031E48 84->81 diffs (branch order).
- Read or tried without gain: fn_801BE690, ScreenEffectMemFill, HostTypeEnter0B, HostTypeUpdateK, TriggerModeSounds,
  TeamBaseUpdate, SaveCommand, fn_801AF7EC, fn_801AEEF0, fn_8017DCBC, CrabMsg, CrabAnimate, PlayerPoseUpdate,
  RicoCheckState3, NavItemMsg, NavRouteCost, fn_800C4A30, fn_801633FC, fn_80033AE0, fn_8002CBE4, fn_8002D11C,
  fn_80027CD8, GeistA28A4FetchAimCheck, fn_80176044, fn_801FE068.

### 2026-12-28 opus-1 p128 (Sonnet 5.6 worker; Phase 2; no unit flipped)

- Matched: StoneMenTick (early-return clamp, fn_800BA84C takes int), ActorThink802CBE94 (integer-vector put inline),
  ViewFrustumClassifyPoints (plane-distance helper).
- Improved: StoneMenBeginWalkState 184->36, StoneMenProbeWalkState 261->41 (pose arrays of 254 bones), fn_800F825C
  44->19, WhiteOutMaskLoad 248->6 (name-check inline; layer 9 is read into a 0x400 scratch buffer),
  WhiteOutMaskSave 59->5, ViewFrustumTestOctahedron (one more retail store; diff count unchanged at 102).
- Tried, unchanged: FearActor fn_80060CF0/80060E94, fn_80171250, fn_8016F120, fn_8009ADC8, HostFleeEnterState,
  EmitterResolveHandle, fn_800F8ED0, StoneMenStateMessage, StoneMenUpdate, WhiteOutMaskMsg (retail indexes the OR
  loop by byte offset), RulesPlayerMsg (retail reuses the int->float stack slots; frame 0x70 vs ours 0x90),
  PlaneToPlace (needs the VecNormalize asm; unit unfinished), GhostSystemReset, fn_801E00C0 (tex register),
  ModelBoneNodeChain, TurfZoneStart, fn_802A5C5C, RideInit/RideUpdate (retail compare tree on the condition owner:
  1 -> 0, 2 -> 1, else 0), FearRivetDraw, MirrorObjRegister.
- Read only: ActorStateTick802B7FD0, ZoneLineFilter, fn_80184BCC, GeistA9484EnterState8, fn_80159C0C,
  BarrierActorMsg, fn_80142E9C, Distance2D/3D, OwnerValue, fn_800092CC/800097F0, fn_8003B400, EffectEmitterInit.

- 2027-01-02 (p142, Sonnet). Main.dol unchanged. Changed:
  u_800D32E8 fn_800D8664 11 -> 5 (`remaining` r28/r30 left); EmitterBuildFromSub 14 -> 8 (half/-half r0/r10);
  PadChannelUpdate 569 -> 553 (PadStickAxis takes the sign after the magnitudes); EmitterMsgHandler 3.3% -> 94.2%
  (retail case order, Placement struct copies instead of memcpy, state switches, fn_802A2080 takes no argument);
  fn_800D4754 47.6% -> 95.3% (inlines for wants-particles, buffer alloc and free; tail stores of fieldBC left);
  EmitterSlotRefresh 228 -> 188 (colour bytes through em->bank->sub).
  ModInfo fn_80037930 MATCH; ModelNodeSetup 144 -> 33. u_801EA880 TextStateInit MATCH; saved text states are their
  own symbol lbl_8049C294. u_800D14A8 ZoneDashNode delta from mtx.pos; ZoneLinkedUpdate 258 -> 247 (frame still
  16 bytes short). u_8006C604 PlayerInitGunState 46.9% -> 99.2% (auto_inline off on PlayerSetSlotCallbacks; left:
  StrHash h/i order).
  Tried, no gain (reverted): PossessedEffectUpdate, ActorAimOffset3D, EmitterSubScaleParams, Msx fn_8016F818 and
  fn_8016F120, fn_800376F0, RideInit/RideUpdate (switch forms), fn_802E2C30, fn_80235114, fn_8005F590,
  FearRivetDraw, ModelBoneNodeChain, TextSetColor, PlayerItemBegin, TextDebugFlush, TextDrawFlatQuad, Cube
  fn_80006D2C/fn_800067F8, fn_800F825C, BarrierActorMsg, AnimBankActivate, HostFleeEnterState, fn_800E8760.
  Not tried: EmitterSpawnAccumForce, AimBehPick, ActorAimAngleToPos use the VecNormalize asm form (allowed only in
  units that then fully match).

- 2027-01-02 (p144, Sonnet, agent opus-1). Main.dol unchanged. Changed:
  MATCH fn_800D8664 (declaration order), SkinnedActorUpdateModel (`/ 2.0f`), fn_80159C0C (passA declared first),
  ViewBezierPoint (float t; name now __FfPiP4Vec3). ViewBezierSweepLen 473 -> 143 (returns float, BezierEval
  inline; registers left). fn_8001715C 115 -> 105 (SmoothNoise/CosineLerp inlines; one extra int->float).
  FollowOffsetUpdate 73.8% -> 96.6% (follow-block accessor inlines, flag masks 0x400000/0x01000000; self/st
  r30/r31 and clamp result register left). TextureSystemInit 101 -> 98 (4x4 tile loop). HostCarrierDropUpdate
  9 -> 3. fn_80039958 451 -> 54 (indexed loop). HudNotifyDraw 73.8% -> 75.0% (needs a String-holding query
  struct). fn_802DE64C 97.6% -> 98.2% (CardMsgFind walks by pointer; one reload left). fn_80009398 48 -> 15 at
  retail size (report % fell 94.1 -> 89.6; FovAtLeast inline).
  Tried, no gain (reverted): EmitterResolveHandle, fn_80051ADC, MenuEnter, fn_802A5C5C, fn_80060B7C, fn_80060CF0,
  fn_8004F5C0, ModelNodeFind, ShellRollDustStart, CardGuide1SaveFile, HuntBotMsg, PlayerItemBegin, TurfZoneStart,
  BarrierActorMsg, RideUpdate, RideInit, GhostFlashNotify, EffectTablesLoad, fn_8004BDB4, fn_80234BE0, fn_800B22F8,
  BotEngineStart, ActorAimOffset3D, fn_8000C030, fn_800C7E80, fn_800059D0, HostFleeEnterState, fn_80159D48.

## 6. Archive

`STATUS-archive.md` holds the full original STATUS.md unchanged (plus a one-line header): the pause plan, all user decision
sections, the Team board, Opus queue (per-unit leftovers), per-round notes, sections G0-G4, and chunks 1-12 (SDK, MSL, MusyX,
zlib work). Search it by unit name, e.g. `grep -n u_8028A8D4 STATUS-archive.md`.

### 2026-12-10 sonnet-4 notes (ds/sonnet-4)
- u_801E3714: wrote fn_801E3738 (56 diffs, GPR/FPR numbering only: retail p=r28/handle=r30, ours rotated), fn_801E3BBC (12, scheduling), fn_801E3EA4 (matches via one-case switch), fn_801E3F5C (69, retail loads dir.y/x/z, ours x/y/z; a local y made it worse). Sharing a spark-respawn inline between 3738 and 3BBC changed stack layout, no gain, reverted. fn_801E4608/46A0/4738 untouched.
- u_80235388: all six functions matched, data split added, unit flipped, audit OK. lbl_803BDAA0 renamed gHostStateTable.
- Corona: not changed. Reordering dz/dx/dy in fn_80234BE0 raised diffs 28 to 36, reverted.
- u_800FA004: fn_800FBE88 written (7 diffs, only r27/r31 register swap in the 0x372C8784 case; local order swap did not fix). Added TeamBaseSetTeam inline (shared colour-node code) and gTeamNode0..7 for lbl_804D4BA0..BC. fn_800FB630 not reached; TeamBase* drafts otherwise unchanged. Swapping `int i` / `d` declaration order in TeamBaseDestroy made it worse (15 to 28 diffs), reverted.

### 2026-12-12 opus-1 notes (ds/opus-1, p13)
- u_8016A774 SltInit 5 -> 0: `SltGroupReset();` then `for (i = 0; i < 2; i++) { sSlots[i].* = ...; }` (the unrolled loop gives
  retail's sSlots-address-first schedule; the group stores are scheduled into slot 1 by themselves). Flip blocked, see section 5.
- u_8022BA30 McgMsg 18 -> 6 merged (step 1 only); step 2 REJECTED by the user 2026-12-12 (fn_8015A4AC would have three
  conflicting parameter orders: its definition in u_80159AF4, SplineGun and this one; held patch ds/opus-1-p13/). (1) FxStartAt declares `int pos[3]` itself (retail puts the three FxStartAt arrays
  after all of the caller's own locals, i.e. they are inline locals); (2) fn_8015A4AC declared `(void* dst, float a, void* src,
  int, int, float b, void* vec)` (extern "C", no mangling): retail evaluates the light pointer before the float argument.
  SplineGun's (float a, void* light, ...) form fixed 1 of 3 sites, dst-first fixed all. Do NOT use for other
  "call-argument load order" cases unless one order fits every caller and the definition (SplineQuatRotateRamp: corrected 2026-12-24 to pose first, __FPffiiUl; CrouchAdvance and fn_801BB69C match).
- u_802D8C7C FollowStateEnterClear/UpdateActorState (2+2): the s6 I/J inline-body form gives `cmplwi r3` + `mr`, not retail's
  `mr.`; nothing new. Not changed.
- u_8029A5E4 fn_8029A5E4 (6): ctx stores after the ints (33-44), aggregate initialisers (181+), callback in a local (6/12),
  self/p declaration swap (31-35), `*ctx` forms (6/12). `ctx[1] = ((Projectile*)proj)->owner` with ctx[0] first gives 5 (only
  addi r4 / mr r3 order left) but re-casts the param for one store: not committed. Not changed.
- u_8028A8D4 ScreenEffectMemFill (6): while / while(size--) / if-do / no-cast / int fill (extern "C") / c reused as the word:
  all 6 or 27. Retail's `clrlwi r5,r5,24` sits in an appended preheader block. permone setup failed (GC/2.0 unit?).
  ReserveAndCopy (12): calling fn_8028B5FC (BufferReserve's out-of-line copy) instead of the inline is not inlined (75).
- u_801B8FC0, u_802B9088, u_801A0F2C, u_802D3090 fn_802D35B8: looked, nothing beyond the recorded attempts; not changed.

### 2026-12-12 opus-1 notes (ds/opus-1, p15: write the 0% functions of partly matched files)
- u_8027C650 FLIPPED (27/27, .sdata2 804DA3B8 split; the 0x708 state table 0x803C0570, .sdata 804D3780 and .bss 804A31C8
  stay extern: shared with u_8027D3EC). The 9 new functions are twins of u_80192AC4 / u_8022CE78 states with unk638 = 0.
  Emission order: functions defined `extern "C" void f() {}` that hold a QueryMsg local were emitted after the next C++
  function (docs/matching-tricks.md template-block notes); the state functions now sit in an extern "C" { } block.
- u_801E5B3C (beam effect): all 10 written, 9 match. fn_801E5B3C 130 -> 0 (single return path; handle computed and the
  slot bit set right after the owner/key stores - found from a permone hint, ported as statement order only).
  fn_801E5F18 0 after `float sign = (i & 1) ? -1 : 1;` (retail converts the int once, keeps it in f31).
  fn_801E62BC 53: only the GX FIFO base register (retail r5, colour bytes r4/r3/r0; ours r3, colours r5/r4). Tried u8 alpha
  (worse), PlaceF declared at the copy (75), declaration orders (71), `place.pos = p->pos` (53), a 4-use vertex inline (53,
  not kept); permone 300 s best 305 -> 265 only with a junk `new_var = p->color[1]` temp. Data now defined in source (bss
  pool, sdata textures = -1, sbss mask/priority/flag); flip still needs this function plus .bss/.sdata/.sbss/.sdata2 splits.
- u_800E7E20: 11 written, 24/26 match (twins of u_80254F54 GunHostState5/9/10/11/13Enter and u_800E9418 GunUpdateState2).
  Also fixed two wrong declarations the matched functions linked against: GunMsg was extern "C" (retail GunMsg__FiPv) and
  DashUpdate took void* (retail DashUpdate__FP5Actor). Left: fn_800E7E20 6 (ghost-action name hash: string pointer r5 /
  counter r7 swapped; GunWithGrenade StrHash form; local `name` 38, u_8006C604 PlayerNameHash form 41, swapped inline
  locals 13), fn_800E8760 21 (param r30 / host-slot r31 swapped although the u_80254F54 twin source is identical; no-hd form
  25, Actor* param + cast 76).
- u_800CF2E0: (superseded 2026-12-12 p16, see section 5) 16 of 17 drafted, 15/21 match.
- Note: stuck.py with `timeout 300` left an orphaned 600 s permone running in parallel with mine (could not kill it).

### 2026-12-22 opus-1 p32 notes (ds/opus-1)
- Stack holes (GC/1.2.5 family), the cause in both files: a local or parameter that the optimizer removes completely (constant, copy, unused result) still keeps its 4-byte slot. The caller's locals sit on top (first declared highest), inlined helpers below in call order, deeper inline levels below those; inside an inline the later declared local is higher. So holes next to a command word show an inlined helper's own locals. Tool tip: `-sym on` does not change the code and `dtk dwarf dump` then prints the slot of each non-inlined local.
- DebuggerDriver.c flipped Matching (14/14). DBQueryData 80 -> 0: inlining stops at the third level; CheckMailBox now reaches DBGReadStatus/DBGReadMailbox through two one-line forwarders (NEW helpers DBGGetStatus/DBGGetMailbox; with either missing, or with a flat body, the callee is inlined). DBWrite 17 -> 0: DBGWriteMailbox keeps one result per step (writeFailed/syncFailed/deselectFailed) instead of `total |=`; the constant sync/deselect results leave the two holes, with the command word declared between them. Not unique: a copy of p1 plus a result local also gives 0 (not used, copy chain). linked.py only knows game units, so audit.sh prints NOT LINKED for this SDK unit; the object is on the main.elf link line.
- AmcExi2Comm.cpp: EXI2_Init 35 -> 0, EXI2_ReadN 139 -> 0, EXI2_Poll 13 -> 2, EXI2_WriteN 34 -> 4, fn_8031E22C 4. NEW inline helpers Exi2Select (select loop) and Exi2Command (command word as by-value parameter): the block repeats in four functions and each expansion has its own slot. Init's `ok` is assigned but not tested (its slot is in the retail frame).
- 2026-12-22 Lead, after p32: amcExi2 is TWO files, AmcExi2.c (0x8031DE10-0x8031E450, channel helpers) and AmcExi2Comm.cpp (0x8031E450-0x8031EAF4). Evidence: each half has one initialized pointer in its own 8-byte aligned .sdata block (one file gives 8 bytes, retail has 16, and the DOL did not match), and with two files the helpers stay out of line without `#pragma auto_inline off` (removed). Both Matching with GC/1.2.5 (user-approved for this library; 1.2.5n leaves fn_8031E22C 4, EXI2_Poll 2, EXI2_WriteN 4).
- 2026-12-22 Lead: DBGWriteMailbox now uses the zeldaret/tp form (`cmd`, `base`, `total |=`; user choice): several forms match, the bytes do not decide.
- 2026-12-22 Lead: MetroTRK `Generic/exception.s` (gTRKInterruptVectorTable, .init 0x80003154-0x80005088) was in src/ but not in the build; now split and Matching. PHASE 0 DONE: the only library-range bytes without a file are 8 zero bytes at 0x802E8DB8. Report entries below 100% (InitMetroTRK, Run, __RAS_OSDisableInterrupts_begin) are symbol-size/label artifacts, bytes equal.
- LESSON: 100% functions do not prove a flip; build main.dol. Extra 8-byte alignment between small-data variables means a file boundary.
- AmcExi2Comm compiler EVIDENCE (since applied): the 10 words left are only epilogue order (`lwz r0`/`mtlr` placement). The same source is 17/17 with the unpatched GC/1.2.5, and also with GC/1.0 and GC/1.1; GC/1.2.5n gives 14/17. DebuggerDriver is the opposite: 1.2.5n 14/14 (unpatched 1.2.5: 11/14, DBRead, DBInitComm and DBQueryData differ). C or C++ cannot be told from the code: compiled as C the file gives the same counts; the only C++ evidence is the call to DebugPrintf__FPCce (the only symbol at 0x8000781C).
- report.json artifacts, bytes identical to retail: InitMetroTRK (symbol 0x94, our asm function 0x98 with the trailing blr that retail has at 0x802E91E4), Run (our 0x3C function is split in symbols.txt into Run 0x28 + fn_803107F8 0x14, the dead epilogue after `blr`), __RAS_OSDisableInterrupts_begin (symbols.txt names the function after the `entry` label; ours is OSDisableInterrupts).

### 2026-12-22 opus-1 p31b notes (ds/opus-1)
- auto_03_80340418_text -> game/VMBase.c (new unit "vm", GC/1.3.2 + cflags_dolphin: stwu-first prologue, _savegpr for 5 regs), 31/31, flipped Matching. File and function names are guesses (page-table half of the ARAM virtual memory called by game/VM.c). Callees-defined-after-callers = no inlining needed. Asm (no C form): tlbie/tlbsync, mfsr/mtsr/mfsdr1 (VMEnableHashTable, manual prologue with `li r3,0` between mflr and stw), VMSwitchSDR1 (fn_80340CF8/D10/D3C merged, 0x48; rfi blocks), the DSI/ISI vector stubs (OSExceptionVector shape; `entry` labels for the patched nop slots). icbi: inline asm helper (no CW intrinsic). VMInstallHandlers: inline helper VMHookVector (the block repeats for DSI/ISI), `u32 vecAddr` param folds constants. .sbss declared in reverse address order.
- odenotstub flipped Matching (Hu_IsStub; linked.py only checks game units, object is on the link line).
- DebuggerDriver.c DBWrite (17) / DBQueryData (80) still open: DBWrite frame 112 vs retail 120 (two extra 4-byte holes under the 2nd/3rd DBGReadStatus inline); DBQueryData: retail calls DBGReadStatus/DBGReadMailbox out of line, ours inlines them (tried explicit inline, flat body, scoped auto_inline off, inline_depth). Both in blocked.txt.
- dolphin/amcExi2: AmcExi2Comm.c renamed to AmcExi2Comm.cpp (git mv, splits/configure updated): the "Can't select EXI2 port!" call targets the game's C++ `DebugPrintf(const char*, ...)` (DebugPrintf__FPCce, 0x8000781C), so the unit is C++ and declares it as an ordinary C++ function (relocation now names DebugPrintf__FPCce). <dolphin.h> is not C++-safe (CARD.h parameter named `new`): the file includes os.h/exi.h/amc header/string.h instead. Still open: fn_8031E22C 4 (epilogue order `lwz r0` before `mr r3,r31`, not found), EXI2_Init 35 / Poll 13 / WriteN 34 / ReadN 139. Frame evidence: each command word sits 12 bytes below the next slot in Init (cmd 16, mode 28, zero 32) and Poll (cmd 8, status 20, n 24): two 4-byte holes after the first command; WriteN cmd2 16, cmd1 24, status 36, length 40; ReadN cmd 20, status 28, data 32. Declaration-order reversals and a WriteCmd(u32 value,int len) inline helper (value copies get slots) did not reproduce it. Init also initialises mode/zero before the select loop (retail stores them first).

### 2026-12-23 opus-1 p56 (Phase 1 first source: u_80161FF4, u_80093BF0; no unit flipped)

u_80161FF4, 36/59 -> 39/59 matching:
- 0 diffs: fn_80164CB8, fn_8016523C, fn_80168488.
- fn_80167278 1, fn_80167D04 2, fn_80166EE0 17: only .rodata string pool offsets.
- fn_801656E4 45, fn_80166A70 51: register numbers only (struct members, pointer locals, shared index tried).
- fn_8016A3D0 30: stack slots of the two local GXColors against their argument copies, float register order.
- fn_80168988 44: one extra mr after ModelAnimate, float registers of the direction copy.
- fn_801677B4 163: the two 0..1 clamps load the low bound into the result register (bge/b); ClampF, open ternary
  and a predeclared scale all give the fmr form.
- fn_8016A158 153: retail addresses the .data settings from the pooled base (data not defined in the unit yet).
- fn_80167E9C 367: ours addresses the three local float[4] initialisers from the pooled .rodata base.
- symbols.txt: lbl_8046DFA8 0x364 -> 0x1A4; added lbl_8046E14C (0x180), lbl_8046E2CC (0x10), lbl_8046E2DC (0x30).

u_80093BF0, 37/63 -> 44/63 matching:
- 0 diffs: fn_800947C4, fn_80095E28, fn_80096390, fn_80096584, fn_800967B8, fn_80098244, fn_800989AC.
- fn_8009775C 15: max / loop counter registers swapped, one float load order.
- fn_80095AD8 147: same pooled .rodata initialiser symptom as fn_80167E9C (retail: own lis/addi for each). An
  inline helper for one pass did not change it. No pragma or flag was tried.

### 2026-12-23 opus-1 p67 (Phase 1 first source: DbRoom, Cube; no unit flipped)

game/DbRoom, 38/76 -> 41/76 matching (diffs of the final drafts):
- 0 diffs: fn_8001BE34, fn_8001C4B4, and fn_8001B3BC (was 141: CastHit +8 is a pair of ints; fn_8001AAB8 136 -> 4).
- fn_8001B5E8 272 (stand-in for VecNormalize: the real one is only allowed in a fully matched unit).
- fn_8001CAAC 36 (node-walk registers), fn_8001CE28 28 (register numbers), fn_8001D040 130 (retail recomputes
  &sSavedFog inside the loop, ours hoists it), fn_8001E370 127 (size exact), fn_8001EAF8 162, fn_8001ED98 213,
  fn_8001F0DC 156 (frame 0xd0 vs 0xe0), fn_8001F45C 147, fn_8001F718 24 (stack slots, registers),
  fn_80022698 148, fn_800228F4 59, fn_80020F58 91, fn_80021A58 167, fn_80020890 398.
- fn_80020890 / fn_80020F58: retail's name-hash loops keep a dead counter that ours drops (block, while and
  2-counter forms of RoomNameHash tried: no gain).
- (Done 2026-12-23: now __FP3BoxP5Mtx34fP4Vec3.) ModelBoneHitCapsule__Fiifi is called with the addresses of a box, a matrix and a point: as pointers the two
  callers improve (375 -> 324 summed, scratch test). Not renamed.

game/Cube, 66/112 -> 67/112:
- 0 diffs: fn_80005D64. fn_800059D0 10 -> 3 (fn_80005D64 takes the player too).
- fn_80005A64 96 (index form of the replay copy), fn_800062EC 153 (retail addresses the current poll, the last
  poll and the repeat counters from one pooled base, so they are probably statics of this file).

### 2026-12-23 opus-1 p70 (Phase 1 first source: game/Cube, fn_8008DE4C in u_8008DCDC; no unit flipped)
- Numbers are lines of an address-normalised aligned diff against retail (not unit.py's positional counts).
- Cube matched: fn_80007400. Drafted: fn_800067F8 ~41 (retail stmw r27, zero kept in r31; the inline GfxSetCullMode(0)
  keeps its compare chain), fn_80006D2C ~130 (registers, one more FPR), SystemPoll 2 and fn_8000786C / FileReadSync 2
  (string pool offsets only), fn_8000761C 15 (r30/r31), fn_80007F14 31, fn_80008304 32, fn_800094D8 10, fn_800098B8
  ~195 (C VecNormalize stand-in, stack slots), fn_8000B034 65, fn_8000B604 12, fn_8000BC5C 62, fn_8000C030 8,
  fn_8000C384 5 (cull compare chain only), fn_8000C93C 57 (one more saved register), fn_8000CE28 47 (bool set-up order).
- Inline helpers from repeated retail blocks: PadStopRumble, TrailInitOnce, SystemResetPoll, SystemDiscCheck,
  Begin2DUnit (a copy of Ortho2D: retail's matrices sit in the other stack order; Ortho2D unchanged), FogLoad,
  RenderModeSetup, DispCopySetup, DispCopyModeSetup, ShowFrame. auto_inline off/on around fn_800065A4, fn_80005A64,
  fn_80005CEC (retail calls them out of line).
- Signature questions (symbols.txt not changed): fn_8000C030 passes (frame buffer, fn_8000D024, fn_8000D054) to
  MemNop__Fv; fn_800094D8 passes a value to ResetDebugTextState__Fv; lbl_803D7328's size 0x598 covers an OSThread
  (0x803D75A8); lbl_803D88C0 (0x1800) holds a 0x1000 thread stack, the rest unknown.
- u_8008DCDC fn_8008DE4C: aligned 88 (ours 301 / retail 316). Retail keeps an &items pointer across the record-array
  resize and re-checks the clip index; new BufferArray<T>::Resize (game/bufarray.h) and record lookup inlines.

### 2026-12-24 opus-1 p83 (Phase 1 first source: the last 22 functions of game/u_8008DCDC; not flipped)
- unit.py: 28/67 -> 32/67 match; 0 undrafted. Matched: fn_8008ED30, fn_800913EC, fn_80092428, fn_80093250.
- Drafts (positional diffs): fn_8008DCDC 57, fn_8008E824 72, fn_8008E964 7 (r5/r7 swap), fn_8008EA9C 75,
  fn_8008EBE0 78, fn_8008F0EC 74, fn_8008F230 81, fn_8008F378 86, fn_8008F4F0 72, fn_8008FFFC 73,
  Fn800901AC__Fii 75, fn_800902F0 6 (r9/r10 swap), fn_80090390 81, fn_800904F0 75, fn_80090634 55,
  fn_80092E88 47 (GC/2.0 pre-stwu fingerprint), fn_80093710 45.
- Most of the 70-80 diff group share one cause: retail keeps &items in a saved register across the inlined
  BufferArray<AnimItem>::Resize (as in fn_8008DE4C); passing a reference to the resize helper did not change it.
- fn_800914AC takes (AnimItem*, float height) and returns height when there is no loaded clip: fn_800913EC
  passes r->unk10 in f1 and stores the result back. Report 97.5 -> 98.1%.
- fn_8009352C takes an unused 4th int (fn_80093250 sets r6 = 0); AnimEntryClearData inline added (the zero block
  with its null check repeats in fn_80093180/fn_80093250/fn_80093710).
- Types: AnimTrackInfo posFirst/posCount at 8/0xA (keys shared with rotKeys), AnimEntry +0x28 Vec3* positions.

### 2026-12-24 opus-1 notes (ds/opus-1, p90: one-function units; nothing improved, sources unchanged)
- MineMsg 63: inline for the repeated memcpy/unk2C/owner block (0x96224FCC, 0x315A1A7F) gives 72, `arg` still coloured
  first. MirrorObjRegister 11, GunHostState13Enter 21: read, not retried.
- OverlayTick 8: `== 0 || (host = m.actor) == 0` and `!(a != 0 && (host = m.actor) != 0)` both 135 (no `beq; b` pair).
- fn_8029A5E4 6: a `{ HitBlob* hit; void* owner; }` context struct filled hit-first gives 12, like the array form.
- fn_8022DD5C 33: a value-returning copy of QueryGet for first/second gives 39.
- fn_800E8760 21: whole body in a static inline (McgWeaponMotionSetup style) stays 21.

### 2026-12-24 sonnet-1 p89 (Phase 2; not flipped)
- u_8008DCDC: 33/67 -> 55/67 match, no function dropped. BufferArray Resize pattern solved (docs/regalloc.md, last
  section); fn_8008F8C4 / fn_800914AC range tests are the ANIM_VALID / ANIM_HAS_CONTENT macros.
  Left: fn_8008DE4C, fn_80090778, fn_80090974, fn_80090B74 13 each (one cause: item/stored flags swap in the inlined
  AnimItemSetNext; declaration order, ternary, parameter reuse tried), Fn8008E33C and fn_8008E5CC 7 (index*80 / entries /
  count registers), fn_8008E964 7 (record pointer r5/r7), fn_80091BF4 12 (inlined fn_8008E7D0 flag), fn_800925C8 6
  (name/offset r24/r27), AnimApply 27 (r27-r30 order), fn_8008FBD8 247 (entry pointer held in r4 and r28; the rest is a
  shift), fn_800929C0 286 (C FastSqrt stand-in: needs the asm block).
  Message 0xC06 and 0xC02 payloads are 0x20 bytes. AnimMask is two 256-bit sets (struct AnimBoneBits).
- 2026-12-24 p89 continued. "asm" = count with the shared VecNormalize/FastSqrt asm, which may only be committed in a Matching unit
  (the C stand-in is committed); "typed" = count when a guessed parameter list in a mangled name is corrected (names not changed).
- u_801F2DA4 27/28, left FearUpdate 39 (a/b r31/r30). u_801F7F48 34/39: CrouchAdvance 2, CrouchUpdate 37, CrouchDrawA 49, fn_801FB320 71.
- fn_80090974 / fn_8008F230 / fn_8008F4F0: argument order corrected in all units (extern "C"; 11 functions match from this).
- u_80248FC8 CordAdvance 14; u_80192AC4 fn_80193350 36 and u_802690C8 HermitSpitAmmoFire 35 (asm) unchanged; u_802DC82C HostDie 42 (invented
  statics replaced by local initialisers); u_8022ED88 SwarmUpdate 4 asm, last of the unit; u_8022A180 fn_8022A180 19 asm, unchanged.
- u_80221100 BeesUpdate 0 asm: all 14 exact, blocked by the position of ~BufferArray<Bee*>.
- u_800448D0 MeshDeferPrim matches: 8/8, order right, needs data splits. u_80210D80 PerturbDirectionRandom 72.9% (15 typed Vec3* + asm).
- u_80120D98 42/49. Left: HazardSplineProximityFx 0 asm, HazardSplineZoneCheck 2 asm, HazardZoneNodeCheck 11, HazardMsgHandler 26, HazardActorInit 56,
  HazardTargetAimDir 0 typed, HazardTrackTarget 0 typed + asm. fn_80227DD8 (extern "C"): texture precedes the three times.
- u_800B1834 28/37: fn_800B4414 / fn_800B4D94 0 typed (DebugDrawSphere), OwnerExpireAnimActors 0 typed, fn_800B21EC 4, fn_800B22F8 7, fn_800B1AB8 9,
  fn_800B1F20 18, OwnerFindSoundTarget 41, OwnerFindSightTarget 186 asm. Also u_800B5028 fn_800B985C and u_800C6E8C fn_800C81DC match.
- u_8009DE94 63/90: nine 0 with const inputs (done on main), BasisFromVecs 60, MtxInvert 4, fn_8009F7A8 60 asm, fn_800A109C 19.
- u_8006C604 40/61: 0 typed (Player*) PlayerUpdateHeldSlots, UpdateStun, UpdateMotionBrake/Seek/Input/Path, UpdateGunSway, PlayerGunFxUpdate;
  PlayerSlideByVar 3, fn_8006CF44 11, PlayerUpdateGunMotion ~10 typed; fn_800769A0 10; fn_800758E4 357; PlaneToPlace 9 asm; fn_80074018 13 asm.
  fn_80075560 takes its float last (extern "C"; FearActor.c follows). u_8002A274 fn_8002F108 67.9->84.1 (9 asm).
- u_800776FC 37/45. New: FlickerNotify, FlickerInit, FlickerStart, FlickerLightMsg, FlickerMsgThunk, LightFxSetPlace, FadeTaskTick, fn_8007AE7C.
  0 typed: LightFxBuild and FlickerSpawnAll (ActorFn8002378C takes pointers), ParticleStep (float first), FxListUpdate (float).
  LightFxMsg 3 (message copy r29/r28), LightFxSetFlash 2, FxListSpawnAll 29 typed, FxMsg 1167 of 1170 instructions.
- u_800A6F18 41/64. New: FollowLineCheckPos, JitterPositionRange. FollowLineCheck 0 typed (second Actor*). 0 asm: OwnerValue (both), Distance2D,
  Distance3D, ZoneClassifyDirection. FollowLineCheckActorDist 14 asm, FollowLineCheckSweep 42, ActorAngleToPos 58 asm, ActorAimAngleToPos 45 asm,
  ZoneFindNearestVisit 72 asm, SegmentClosestSquaredDist 88.9%, ActorAimOffset3D 98.6% (divisor is 3.0), fn_800AB604 94.6%.
  Not worked: FollowOffsetUpdate, ZoneCastVertical/Color 7. The string pool holds "MISSING (%d)" that no function here uses.
- FearActor 97/128, five improved, none new: fn_8004BDB4 12->4 (flags are ints; anim value r23/r24), fn_8005F820 22->16 (`y > |x|` order; the
  4/3 constants), fn_80060E94 14->10 (stack order m, box, v; loop registers), fn_800503A8 (Max inline; one `fmr` too many),
  fn_800614E0. Tried without effect: fn_80060B7C/fn_80060CF0 3, fn_8004F5C0 3, fn_800603D0 6 (value registers; locals
  at first use, declaration order), fn_8005F590 42 (memberwise copy with load before store, looks like a compiler-generated operator=;
  explicit field copies 44). fn_8005ADAC: the second cross product stores each component twice in retail. fn_8004C710 11 not retried.
- Tricks: a `struct p; p = *src;` assignment in an inline gives the split block copy; an inline taking `void* data` cast on its first line puts the
  message copy inside the case; `x / 2.0f` vs `x * 0.5f` changes the constant's operand place; a named `dist` before FastSqrt fixes stack slots;
  signed `/ 0x1000` gives srawi/addze.

- 2026-12-25 opus (p94), argument lists and near misses. main.dol unchanged.
  - Argument lists corrected (0 diffs with the new one unless noted): ActorFn8002378C (pointers; 23 files), ParticleStep and FxListUpdate (float), FollowLineCheck,
    PlayerUpdateHeldSlots/Stun/MotionInput/Seek/Brake/Path/GunSway (Player*), PlayerGunFxUpdate(void*, float), DebugDrawSphere (floats first), OwnerExpireAnimActors(void*),
    HazardTargetAimDir(void*, Vec3*), HazardSplineZoneCheck (int before the float; 96.4 %), (HazardTrackTarget: (ulong, ulong, float, int) and (float, int, void*, void*) both give 0, typed pointers do not; the callback form was chosen because it fits ZoneWalkFn without a cast): measured with the FastSqrt asm (scratch only)
    the typed pointers give 23, integers 0 and (float, int, void*, void*) also 0, so the code rules out the typed pointers only; integers come from ZoneWalkNodes' callback type.
    With the C square root all lists give the same code. Not changed: LightFxSetFlash (22 either way), PlayerModelAnimUpdate (matches as is).
  - u_800448D0 Matching (172nd file). Its counter lbl_804D4004 stays extern: it is in the first file's .sbss block. u_801D8134 8/8, u_801E5B3C 10/10 (BeamVertex inline taking the
    colour pointer), u_8018B31C 3/3 (RandUnit, arguments written in the calls): need data splits / a test link before a flip.
  - u_800B5028 31/45, three new (fn_800B969C, fn_800B9528, GroupMessageHandler; GroupCreate inline); fn_800B98F8 29 (registers).
  - FearActor fn_80050894 matches (GhostMaxMeter returns the value: ascending query slots), fn_8004FDE0 24 -> 6 (node/bone registers), fn_8004C710 11 -> 4 (abs r0 / limit r6).
  - RandUnit instead of the division in place: RideEnterIntactType, HydraEnterBehaviourState3, HandleItemStatusEvent, HandleItemDropEvent match.
  - No fix, tried by hand: FearUpdate 39 (pending block as inline, local orders, helpers), RetinalTrigger 33 (scratch form Retinal.62.cpp has the second block right), SAMReadCallback 39,
    MirrorObjRegister 11, u_8009DE94 AnimBank* 10/23 (all from the first Find: id r6 / items r3 in retail), fn_800A2DE8 5, u_800B1834 fn_800B21EC 4 / fn_800B22F8 7
    (limit r3 / record r4), u_801D9A70's six 2-diff functions (typed parameters are worse), fn_802C24E4 / SpawnEffectParticleTinted 28 (one shared `1`).
  - u_80221100: ~BufferArray out of class without `inline` gives retail's order but is then not inlined into ~BufferPtrArray; every inline form leaves it after BeesInit.

### 2026-12-25 opus-1 p97 (Phase 2 near misses; no unit flipped)

Percentages are report.json fuzzy match; 100 = byte match. No function got worse.
- u_8000F2F0: GfxCaptureFrame, GfxSetBlendColor, TextureLoad, TexturePrefetchIds, fn_8000F550 match.
- u_800C5028: fn_800C6DD8 matches (pending pool is 128 entries, not 64); slot functions up (SlotAlloc inline).
- u_800FA004: TeamBaseMsg, Destroy, Activate, fn_800FBE88 match; TeamBaseUpdate 99.71 (TeamBaseStop inline).
- u_802C30A4: BossIdleNext, BossStunTick, BossHitTick, BossPickMove, BossFadeTick, BossOnHurt match;
  BossUpdateParts 69.3, BossHitFeedback 60.7.
- u_80202AB8: StateSetMsg, HitTest match; StateQueryMsg 99.99, HostActorMessage 97.4 (string pool, frame).
- u_802A9824: AllyHit 97.9, AllyPickState 99.7, UpdateWander 97.9, NearCallback 99.7 (registers left).
- u_802317E4: fn_80233B60, ShardRender match; ShotMsg 94.2, ShardMsg 91.8, fn_80233A20 94.2.
- u_802C01E8: fn_802C2F5C matches.
- Turf: TurfZoneCallback matches; TurfFileHandler 71.7 (TurfCarve). TurfZoneStart: retail branches on the bool.
- u_80100EB0: SplineMsg 0 -> 96.6 (nested switches; query id is 0xCC991E05).
- u_8028DA1C: HostDriveInit matches (spawn description with rotation). AnimEvent 2 diffs (mr/lwz order).
- u_800EEFAC: fn_800EF19C, fn_800EFD80 match; fn_800EFF88 97.0. fn_800F016C: retail copies the slot pointer.
- u_8020D47C: fn_8020DD08, fn_8020DF98, PossessStateEvent match (type lbl_803BB938 and name table give the pool).
- FearMap2: ObjActorMsg matches; ObjSetState 99.99 (string pool), fn_802016DC 94.6.
- u_80093BF0: fn_8009775C matches. fn_80097CDC: lbl_80448760 is addressed as lbl_80448340+0x420.
- Cube: fn_80009324 matches (Mtx44 temporaries, from the frame size).
- Looked at only: u_8018D2D4, u_80142E88, u_8018FAE8, u_80068004, u_80161FF4, DbRoom; Script (fn_800857A8 needs
  its pooled .bss defined in the unit).

### 2026-12-25 opus-1 p100 (Phase 2; no unit flipped)
- Script 26 -> 33/37. The arrays after the machine (lbl_8043EBA0/ED30, lbl_80440630) are separate .bss objects, not
  ScriptVM members (ScriptVM is 0x20B0); defined in the unit. An unreferenced disassembler string table opens the
  pool. fn_800857A8 pools from base lbl_80440AA0 (not the unit's .bss start): it may belong to u_80085CDC's file.
- Cube 77 -> 87/112. The string pool now follows retail order (lbl_8034EE78 messages, unreferenced assert texts);
  fn_80009848 1 diff. fn_800092CC/97F0: retail keeps &lbl_803CFF80 in a saved register (member form folded).
  fn_80005CEC returns 1 in retail; adding only the return raised the diffs (not kept).
- u_800C5028 36 -> 38/50: the slot walk is `for (prev = cur; (cur = next[prev]) != slot; prev = cur)`; 6834 9,
  6664 9, 6560 8, 69B8 8, 6AE8 16 (registers).
- u_800BAA14: fn_800BDC34 (MsgResult reply) and fn_800BC2AC match.
- u_80142E88: fn_8014C0C0 matches (save screen draw at its address; "Game Slot:" pool slot). E46C/CC10 registers.
- u_80161FF4, DbRoom, u_80022B10: tried, nothing kept.

### 2026-12-25 sonnet-1 p99 (Phase 2, close the gaps; 8 units ready to flip, none flipped)
- 100%, not flipped: u_802C9818, u_801AADA8, u_802BB1F4, u_801CA16C, u_8029C0D0, u_802D8C7C, u_801D9A70, u_80244728 (state table
  lbl_803BE740 defined as gFoeStates; 26/26 only with `#include "game/vecnorm.h"`, committed with the C stand-in: 25/26, swap when flipping). Techniques: docs/matching-tricks.md, section p99.
- u_8025ECF8 95/101, u_80294548 68/70 (fn_80294CBC 1, fn_80295398 28), u_8028C54C 13/14 and u_802D77AC 13/14 (HostRideBMsg/HostRideMsg 15),
  u_8029E714 123/128 (HostReset), u_802052B4 9/14 (left: TurretAimUpdate, FireUpdate, WeaponUpdate, WeaponMessage, Init).
- u_80181644: fn_80181DDC 871->380, fn_80182BB0 771->375, fn_80181644 279->131. Left: retail reads hash, id and force before it stores any
  of them (ScannableRailMove too), hit target loaded straight into r30, 0x3E8A8A7C in r0. A message-setter inline (3 orders), locals: no.
- u_800C99E8: fn_800CCA88 332->293, fn_800C9D3C 35->16. u_8024CAA0: ScannableRailMove 139->122, CamRailUpdate 30->29.
- FearActor fn_8004A370: 23 and u_80227DD8 fn_80227DD8: 7 with the shared asm helpers (measured only). Left: String tag/result registers and
  two FPRs; r3/r4 of the triangle pointer and n.
- State-13 family (fn_80193350 now the right size, fn_8022DD5C, GunHostState13Enter, fn_800E8760): one common leftover, retail ranks the `a + host * 4`
  address first; it has 13 neighbours in ours and needs 18 (asmgraph). Tried: raw void* parameter, HostData**, bone-chain inline, hosts[] inline.
- Not improved: PlayerHandleGunEvent 108 (retail reloads 804D2988 after conditional stores), fn_80159554 87, SensorSeeActor 5 (inline with local `out`),
  fn_8029A5E4 6 (typed parameter 17, raw pointer in the sweep call 9), HazardActorInit 56 (void* 416), HazardMsgHandler 26 (case inlines 37/135, slot read
  in HazardSetSprite 26), ReserveAndCopy 12 (`want` as the inline's parameter), ScreenEffectMemFill 6 (byte-fill inline 27), fn_8022A180 19 with asm
  (VecLength inline 68). HostDie, PerturbDirectionRandom, fn_80184A70, fn_80184BCC: read, no new idea.

### 2026-12-25 sonnet-1 p102 (Phase 2; 5 units linked, 7625 -> 7645 matched functions)
- Linked from source: u_80244728, u_801AADA8, u_802C9818, u_802BB1F4, u_801B47CC. objdiff hides wrong relocation targets; every callee and data name
  of these files was compared with retail (u_802BB1F4 fn_802BB8E0 used the wrong variable). Zero tails 803C51D8-51F8 and 803C4C8C-4CB0 are not claimed:
  every file with the 0xD8 ghost-action table ends with such unreferenced zeros (probably one object of a shared header).
- u_800E48A0 now 18/18 (fn_800E7214, ActorInitBase: the bone name is a named local); not linked. Its .data still needs splits, some of it is shared.
- u_802A9824, all but four functions match: the state callbacks, AllyUpdate and AllyCreate take `void*`. AllyStartMove rewritten 449 -> 0; AllyMsg 99.4; left AllyMsg,
  AllyUpdateState1 (17 with asm vecnorm), AllyUpdate (33 with asm FastSqrt), AllyTargetFilter (66 with asm vecnorm).
- u_801AE50C: fn_801AEC68, fn_801B2CE8, fn_801AEA0C match; fn_801AE50C 7, fn_801AEEF0 196. u_8006C604: fn_8006CF44, PlayerSlideByVar match, fn_800769A0 7.
  u_800776FC: LightFxSetFlash matches (all guards in one || condition: only its last test gives `bne; blr`). u_800C99E8: fn_800CBAA0 matches.
  u_801C02FC: fn_801C7D78 12.
- Tried, not kept: EnemyCopyState 28, fn_801AF7EC 36, fn_801B3DE8 94, fn_800CEEC8/fn_800CF064 (retail reloads the list end each turn), fn_800C9D3C 16 and
  fn_800C99E8 7 (declaration order), FxListSpawnAll 29, HazardZoneNodeCheck 11, HazardMsgHandler 26, HazardActorInit 56, PlayerUpdateGunMotion 483.
- u_80181644: a target local in each block brings fn_80181DDC and fn_80182BB0 to retail's size (raw 49 and 53), but objdiff scores them 0.04 lower: not kept.

### 2026-12-25 sonnet-1 p106 (Phase 2; u_800E48A0 linked; u_80294548 and u_80181644 fully matched, not linked)
- u_800E48A0 linked from source (.rodata 80344F48, .data 8039C458 its jump table only, .bss 80455810 model lights, .sdata2 804D71F0).
- u_80294548 70/70: fn_80295398 28->0, fn_80294CBC 1->0. Before linking: its list vtables 803C0060/80 are the template instance u_8025ECF8 names ShellName(Base) (needs a
  shared type and new base names), 0x64 unreferenced zero bytes at 803C2FEC, and the .sdata2 order of functions defined extern "C".
- u_80181644 11/11: fn_80181644 131->0, fn_80181DDC 49->0, fn_80182BB0 53->0. Before linking: retail's .sdata2 has 40.0f (804D8324) before fn_801838F8's constants; ours
  pools it at its only use in fn_80183B98. Probably a dead-stripped function; not invented.
- u_8024CAA0: CamRailUpdate 29->0 (`__FfP6CamObjP8CamActor` -> `__FfPC6CamObjP8CamActor`), ScannableRailMove 122->115 (2 with a const void* first parameter, name unchanged).
- u_800C99E8 37/43: fn_800C99E8 7->0, fn_800C9D3C 16->0, fn_800CEEC8 57->0, fn_800CF064 53->0, fn_800CA1B0 430->66, fn_800CDD10 382->14 (FPR ranks of `limit` and `diff`).
  fn_800CCA88 294 unchanged (retail reloads v.x only).
- u_800776FC 43/45: LightFxMsg 3->0, FxMsg 774->41. u_801AE50C: fn_801B18CC 3->0. u_8006C604: fn_800758E4 55->38.
- Tried, not kept: fn_80184BCC 7, fn_80184A70 87, FxListSpawnAll 29, fn_801AE50C 7, EnemyCopyState 28, fn_800769A0 7, fn_80264D5C 26, GhostShotDrawSprite 33,
  GhostShotDrawAll 58, AllyUpdate 107.

### 2026-12-25 opus-1 p108 (Sonnet worker; argument orders, 6 matches; no unit flipped)
- One argument order per function for most of lead/protos.txt. Proven by a Matching unit: fn_8002B11C (radius is
  the 5th argument, definition changed), fn_802C2AEC and fn_80121BB4 (floats last). Load order: fn_80093DE4 and
  fn_800958CC float first (definitions changed). Left: fn_80122108 (Matching units need both orders), fn_80211638
  in u_80159AF4 (different int/float counts), fn_800BAFF8.
- Matches: HostStateMsgHandler (kill notice inline), AimBehUpdate and AimBehScan (void* owner, __FP5ActorPv ->
  __FPvPv), CardInitStatCheck / CardReadPrintState / fn_802E1728 (string pool: unreferenced FUNC_SAVE_STAT string;
  no newline in FUNC_INIT_STAT_CHECK).
- RideEventHandler 98.7 -> 99.7: state-name text is an inline (String slot order). Left: `mr r0; mr r29` in case 0.
- BossUpdate: with `void* owner` + copy after the null test (__FPv) diffs 1059 -> 32 (registers in the hit-timer and
  nearest-ring loops); not committed because the name may only change at 0.
- Small drops from the unified orders (unfinished functions): GhostPossessAttempt 93.2 -> 92.6, HostDriveInit2
  89.2 -> 88.1, BossUpdate 98.682 -> 98.677.

### 2026-12-25 opus-1 p109 (Sonnet worker; Phase 2, same-size gaps; no unit flipped)
- Matched: fn_8001F718, fn_8016EDD8, nine u_801A28A4 functions (__Fi -> __FPv where listed in symbols.txt),
  FetchAimProgress (second 0x411 SendMsg goes to state[4]), GeistA28A4StateUpdate / EnterState18 (__FPv),
  EnterState16, EnterDeathState, GeistA28A4Message, FollowBehaviourTick, PossessedStatusFollowTick (__FPv), and in
  u_802CBB44 MessageHandler, ActorCollisionHitCallback, the stun/timed state updates and StoneMenApplyStateAnim.
- StoneMenStateMessage 61 -> 44: the case value is 0x1B83833F (source had 0x1B84833F). Left: constant load order.
- Improved: RoomsFindAtInt 22 -> 20, fn_8001A1B4 51 -> 46, FollowPickRandomTargetState 19 -> 10 (state/handle
  registers), FollowCheckTargetState 48 -> 36, FollowTargetValidateTick 79 -> 68, fn_800B8ED0/912C 22 -> 15 (FPRs),
  StoneMenUpdate 59 -> 57, Fn800F7DEC 17 -> 10 (parameter registers), HudTimerReset 6 -> 3.
- Tried, no result: fn_801C7D78 (abs/rate registers, SpeedApproach inline), fn_80060B7C/CF0 (model result takes
  r27, retail r28), MineDetonate (param/slot registers; changes move fn_8012CB60), AnimBankGetSetCount,
  BitsetToIndices, LightsSort, Crc32Compute (`li r0,-1; xor`), fn_802846F0 (bytes register).

### 2026-12-26 opus-1 p113 (Phase 2, close the gaps)
- Matched: u_8023824C FollowProximityMessageCheck (one HitMsg, `d -= msg->x`), ExtraMsgStateChange (state table
  lbl_803BE260 defined in source; its "" names sit before "\n" in the pool), FollowMarkerUpdate (LookupQuery returns
  int); u_80142E88 fn_8014CC10; u_800A6F18 fn_800AFD48 (unreferenced "MISSING (%d)" string); Msx fn_80171D00
  (version passed to the printf).
- Lead: stack frame size differing from retail points to wrong local sizes or one local per branch (found
  FollowProximityMessageCheck, fn_8012DC68, fn_800BDF24).
- u_8012C5A0 fn_8012DC68 frame now retail (35 diffs: retail's `m` lies below the first MineStick locals).
  u_800BAA14 fn_800BDF24 25->5 (MsgResult). u_800FC2F4 SysCheckMemory 89.9->97.1% (one extra saved register).
  u_801E47D0 fn_801E58BC 3->2.
- Arguments added from retail registers: fn_800C5210, fn_800460CC, fn_800B1AB8, fn_8008E7D0, fn_800FD424,
  fn_800F7A90, fn_80116DC4, fn_80153B28, fn_800C6510, fn_80019F88.
- Not renamed (argument list not proven enough): EmitterMsgHandler probably takes a 4th int (__FUliPii; EmitterSubLookup
  10 diffs with it); ShardUpdate's floorZ comes after `count` (matches fn_80233A20, but its exact position is open).
- Tried, unchanged: RulesPlayerMsg frame (ternary worse), HostActorMessage frame, FollowPickRandomTargetState r28/r31,
  HostDriveAnimEvent 2, fn_8008910C, MenuEnter, FxListSpawnAll, u_800D32E8 EmitterResolveHandle.

### 2026-12-26 opus-1 p115 (Phase 2, close the gaps)

- New matches (6218 -> 6223): ActorPendingMsgHandler (PendingMsgAlloc/PendingMsgQueue inlines: retail loads data[3],[2],[1]),
  GhostFlashSpotPlace (0x28-byte position message as in the twin DashAim; kind tests in one condition),
  FxDispatchScrollSource (ScrollNameEntry +0x08 is a second handler), ZoneCastVertical and ZoneCastVerticalColor
  (ProbePointSet inline per segment end: retail loads pos z, y, x).
- Query messages that store `hash` before `result` in source give retail's registers in several units
  (MinigameStreakDown/Up, PlayerDashStart, GhostHintInit, SplineMsg, fn_801554E0, HostActorTimerDone, PlayerCollisionCallback).
  u_800FDDE4 HudNotifyBar got worse that way, so it keeps result first.
- u_800FC2F4: PlayerSlotOf is a while(1) loop with breaks and the rolls are plain Rand() % 100: StreakUp 148 -> 6,
  StreakDown 59 -> 29 (saved-register ranking left).
- RideInitBehaviour 5 -> 2 (one function-scope loop counter); HostActorMessage 94 -> 88 (flags test wraps the block).
- Tried, unchanged: u_800C5028 ActorPendingMsgsFlush frame (+16, unused), Init r4/r5; fn_800C5920 view/table ranking;
  GhostFlashNotify local order (declaration order has no effect on offsets); fn_8014A648 (retail keeps a 0 for
  lbl_804D2EDC in r23, a plain local is folded); fn_800B93DC (emit helper with u32*& out: 47); Msx fn_8016F818 (i=0 is
  li in retail), fn_801719BC; FearActor register-only near matches; u_8008DCDC fn_800925C8 iv/name swap; NavItemMsg
  trailing cmpwi 0xC00; u_800A6F18 Distance2D/3D and OwnerValue need the asm square root (file not finished).

- 2026-12-26 p117 (opus-1, Sonnet 5.6): u_80080F88 AnimTrackBindResourceSub matches (binders read header words through a
  ReadField(header, offset, out) template; BindResource/Id 3 diffs: retail copies name before the id test). ZoneLineFilter
  131 -> 7 (bone scan inline takes the model), ExtrasHudDraw 24 -> 9, u_8023824C follow scans 77/96/118 -> 10/28/72 (msg.obj
  tested before the copy), HostBehaviourEnterPulseState 12 -> 9. RulesPlayerMsg: retail reuses two conversion temp slots,
  ours six. FearActor fn_8004A370 needs the two-register FastSqrt (file not finishable). Tried, no gain: HudTimerSet,
  GhostActorFrameUpdate, Msx SongQAdd, HuntBotPick, ClearEntryFlags, BarrierActorMsg, ItemStorePickClosestHandle,
  ScreenEffectSlotReserveAndCopy, fn_800BFD6C.
### 2026-12-26 sonnet-1 p116 (Phase 2; linked: u_80237690, u_802D3090, u_802690C8)
- "helpers" = measured with the shared VecNormalize / FAbs / FastSqrt; the C stand-ins stay committed in units that are not finished.
- u_80237690 7/7 linked: TweenStart is an ordinary function in front of fn_802376BC (explains the pool), one-word search loop around the bit loop, BitSet before the slot is filled.
- u_802D3090 4/4 linked: angle sum as a local before the division; the trail field is a `void*` (form of RailFireloopDestroy).
- u_802690C8 3/3 linked: shared types and normalize; hash through EffectTypeHash; the cone in two steps in one variable; Msg in front of Fire.
- u_80248FC8 50/52 (52/52 helpers): pool explained by CordBlendLayers, CordPlayLook and CordPlayTaunt as ordinary functions. Left: 150.0f between CordHandlerAttack's 16.0 and
  CordUpdateRecover's epsilon (only user CordPlayAnim). A one-entry array there makes the unit link; it needs the user's decision and is not committed.
- u_801B8FC0 34/35: pool exact (HostFadeMsg, FassveKeyMsg are ordinary functions), fn_801BBE28 7 -> 5 (SendHitToGround). Left: the doubled null check of message 0x717E6E02.
- u_80221100 14/14 with helpers (VecNonZero with a plain Vec3*, x y z order). Not linked: ~BufferArray<Bee*> comes after BeesInit, retail has it in the end block.
  Tried: explicit empty BeesState constructor/destructor, BufferPtrArray with implicit members.
- Corona 8/10 (9/10 helpers): fn_80234FC8 0 (job pointer in the for header), fn_80234BE0 0 with FAbs. fn_80235114 12: px/py rank above the table pointers, 42.5f is loaded before the texture.
  Tried: depth helper with values / pointer / whole check, named table pointers (retail's registers, two extra `mr`), hoisted conversions, a point helper, 42.5 as double.
- u_802C30A4: BossRefreshStates 0 with helpers (ClampMotion). BossHitFeedback 6 and BossUpdateParts 16: declaration orders, named boss, named remainder, early returns, fade helper; BossPartInit 30:
  state declared first 33.
- u_800EEFAC fn_800EFF88 21: Actor cast, one-line ActorGet helper, declaration order. u_8018424C 7 + 7 with helpers: dot in place 13/12, reflect as inline 7, swapped factors 6 (wrong muls).
- u_801AE50C fn_801AF7EC 10: pointer helper, int locals, direct conversion, second vector (26-54), copy then subtract (order right, the block before breaks). fn_801AEEF0: zero test in x y z order, same.
- u_8025ECF8 fn_80261480 29 / fn_80261D58 23: retail converts `time` first; LerpInt, rumble helper, direct expressions, locals on top, float amounts: no change.
- u_80254F54 GunHostState13Enter 21 (family with fn_800E8760, fn_80193350, fn_8022DD5C): bone index helper 21, slot pointer helper gives `addi`.
- u_800776FC FxListSpawnAll: with FxCreate(i, inst, def) only the hoisted FxMsg address ranks differently (r24, retail r31), as in PropsSpawn.
- u_802CED5C (12/13 with helpers: fn_802CFEA4 0 with VecNormalize): fn_802D02EC 140 -> 14, both blend weights are worked out before the colours, the second inverse weight after the first four.
  Left: the fade clamp (retail loads 0.0 straight into fade, then `bge; b`). Clamp01 with named limits (u_80221100) gives exactly these branches, but its result is copied into fade.
  Tried: if/else in place, ternary Clamp, named limits in place, the fade as one helper (assigned and as initialiser), 0.0 stored first with a full clamp. A BlendInt helper for the colours is worse.
- u_802317E4 with helpers: ShotFire 1311, ShardClip 494, ShardUpdate 358, fn_80233A20 2 (argument order of ShardUpdate, position of the float still open; name left alone).

### 2026-12-27 opus-1 p119 (Sonnet worker; Phase 2; no unit flipped)
- u_801D0C18 fn_801D12D8 465 -> 42 diffs: the switch has no `case 0`; 0x407 is a one-case switch on d[5] whose default
  returns 1 while the case breaks to the default handler; 0x415 reads a PlayAnimMsg. Left: msg/data r30/r31, two stack
  slots, x/y/z load order in FireGroupLight. fn_801D1A48 (181) and fn_801D1D3C (37) unchanged.
- u_801A6094 DogActorUpdateMove 457 -> 8 diffs: the second matrix is a full 0x30 PlaceF, locals ordered place, mtx,
  angle, offset; euler.x clamp is a ternary; the compare constant is -FLT_EPSILON (we had a bogus double). Left: the four
  clamps of d use `bge; b; fmr` in retail; ternary and Min forms move d to f0, `>=` gives cror (8 words).
- Tried, no gain: fn_80159C0C (declaration orders), fn_80159D48, RulesStart (unreachable b), RideInit/RideUpdate (switch
  forms), DogActorInitBehaviour, GeistA9484EnterState8. fn_8015A1A0 needs the two-register FastSqrt (unit unfinished).
### 2026-12-27 sonnet-1 notes (ds/sonnet-1, p118)
- u_801A28A4: u801A28A4MsgHandler, GeistA28A4DogFetchPickState, GeistA28A4SplineDebugMsg match (41/44: DogFetchCheck,
  DogFetchUpdate, FetchAimCheck left). MsgHandler: cases are inline handlers (the stack order of their locals proves it).
  DogFetchCheck: retail keeps an empty `unk10 != -1` arm (flags loaded and tested, both ways to the end): not reproduced.
- u_8013A3D4 / u_800F9458: not linkable without a new helper (pool head constants); see the p118 report.
- fn_800FDA10 (u_800FC2F4): the 1 diff is pool order: "Minigame : Reseting current game" must pool before "Terminating".
- FearMap2 ObjSetState: the 1 diff is only the .rodata base (no data split yet), not code.
- Tried without gain: AnimTrackStart (add operand order), AnimTrackBindResource (mr before beq), fn_8016A158, CamTuneUpdate
  (zero in f1/f2), fn_800BFD6C (Vec set inline), FollowScanNearestTarget (r20/r21).
### 2026-12-27 sonnet-1 notes (ds/sonnet-1, p122; no unit flipped)
- u_801B829C OverlayTick matches: `if (SendMsg(..) != 0 && m.actor != 0) host = m.actor; else {..; break;}`. Unit 7/7,
  ready to link (not tried as Matching).
- u_800BAA14 NavRouteMsg, NavRouteEvent match (the tag check is a one-case switch; `index > count`). NavItemMsg 14:
  retail keeps result 0 in r3 across `beqlr`. fn_800C451C 84: `data == 0` gives `beq`, retail `bne; b`; registers.
- u_8028703C: AramMapVirtualRange and AramPageNodeMessageHandler match; AramTimerNow divisor corrected to 125000.
  TransferPage 36->26, UpdateNodeState 188->37; AllocPageBuffer 38 (retail `mr r4,r3`).
- u_80022B10: BitsetNandClear and DebugDrawAxes match; SphereWire 80.6->97.0%, AuxMsgHandler32 87.5->98.2%,
  SkinBlendTint 72.9->92.9%. DistPointLineSq 36, DebugDrawBoneBox 27: not moved. AuxAimAngle needs the asm helpers.
- u_80259AB0 RicoUpdateWatch matches (RicoActorPos inline, used twice). UpdateState4 3 (fabs register order),
  CheckState3 80 (helper gives retail size but same count; not kept).
- u_8023824C FollowScanBestTarget 72->30 (switch over the target kind). u_8024E5D0 HostRideEffectUpdate 389->10,
  HostRideSkinUpdate 33->32; EnterState6/Wait/Pulse: constant register for the state store.
- u_800B5028: fabs() calls -> __fabsf in B5BF8/B5E10/B7098/B7CE0/B84E4 (retail has no `bl fabs`; up to +15%).
  fn_800B5028 keeps the call: with __fabsf its fuzzy % drops 35.0->31.5. B5BF8 also needs the asm FastSqrt.
- AppMain ChunkTableWalk 30->13 (indexed table). u_80080F88 AnimTrackFileGroups 16->4 (global re-read left).
- Tried without gain (restored): BoneAddRotX, SplineSlotAlloc, SplineAssetResolve, ItemColorApply, SplineEntryUpdate,
  FxApplyEntryFlags, ActorAttachOwnerObjects, RoomMsgState, GeistA28A4DogFetchCheck (empty arm), RideEnterDamagedType,
  MinigameStreakUp.

### 2026-12-27 opus-1 p123 (Sonnet 5.6 worker; Phase 2; no unit flipped)

- Matching now: ActorPendingMsgsInit (free list built in lbl_804D4894); fn_800C702C/7178 (void* owner), fn_800C8F6C;
  HydraGetNextState, HydraOnBehaviourStateMessage (passes the message id to fn_80162610), ReparentChildNodes;
  HudTimerSet/Tick (expire helper takes entry number i+1), HudTimerReset (loop); fn_802E29F8 (void* owner);
  ExtrasMenuUpdate (real page names; ExtrasSecretPage__Fv -> __Ff, retail passes dt).
- Improved: fn_800C725C 132->10 (frame 0x30 vs 0x20), fn_800C7E80 194->9, Extras Art/Movie/Music/Secret pages ->10,
  Bonus page 277->25 (new inline helpers, see source), SkinnedActorUpdateBehaviour 6->5, HuntBotUpdate 38->13
  (bug fix: event key 0xF8629C97), HudNotifyTick 58->4 (string pool only; bug fix: tail tests the owner handle;
  HudNotify timer[3]), HudNotifyCheck 12->8.
- Tried or read, unchanged: ActorAnimState (extra blr), ActorPendingMsgsFlush (16 bytes unknown locals),
  fn_800C6834/6664/6560/6AE8/5920 and PlayerDashStart (registers), fn_800C8944, fn_800C748C (stack order),
  ActorCollide, ExtrasModelShow (float registers), ExtrasListDraw (title computed before TextBegin, nameKey copy;
  not solved), fn_80038230/80037230 (registers), RulesDraw and StoneMenBeginWalkState (unused locals),
  GhostSystemReset (base registers), HuntBotMsg (stored 1 shares r3), HuntBotPick (f30/f31), HudNotifySet,
  HudMsgDispatch (registers), TextSetColor/TextSetStyle (one addi order; inlined), fn_802E2C30 (r30/r31),
  fn_802DE64C (id reloaded in the lookup loop), fn_8016ED08 (needs the Msx .bss block in the TU),
  fn_800AE0A8, fn_801D12D8 (registers), fn_80264D5C (f2/f3, 8 bytes of frame).

### 2026-12-28 sonnet-1 p127 (Sonnet worker; Phase 2; no unit flipped)
- u_801A28A4 GeistA28A4DogFetchUpdate 548 -> 0: GeistA28A4State.unk04 is a float, `|| unk08 > 5000.0f` (the draft had `<=`),
  v[2] (not v[1]) is zeroed and the tag test reads the target, not the reply actor. New inline GeistA28A4SendFetch
  (retail loads target and sender before the -1 test). DogFetchCheck 62 (retail has an empty branch on unk10),
  FetchAimCheck 199 (VecNormalize asm): not changed.
- u_8003CC90: fn_8003CC90 9 -> 0; fn_8003E0FC 11 -> 9. fn_8004065C 7, fn_8003E1C8 17: decl moves, no gain.
- DbRoom: RoomsFindAtInt 20 -> 19. fn_8001ACD4 8: read only.
- No change: BossRefreshStates 9, BossPartInit 30, BossHitFeedback 6 (read), fn_8013F4B8 4, GhostHintUpdate 2,
  fn_80090778/0974/0B74 13, fn_8008910C 6, fn_800C2000 9, fn_800BF2D0 11, fn_80032014 7, fn_802C24E4 28,
  SplineSlotAlloc 5, fn_8010FB24 9, HostBehaviourEnterState6 7, HostActorTimerDone 15, HostActorMessage 88 (frame
  16 short), MineMsg 63, NavItemMsg 15, fn_801633FC 30, AnimTrackStart 10, AnimTrackBindResource/Id 3,
  AnimTrackFileGroups 4, LightsSort 16, fn_80027158 240, BehParamsGhostRoamState 7, RideEventHandler 45,
  RideEnterDamagedType 10 (read).
- SplineAssetResolve 11 looks like it needs the StrHash two-level wrapper (docs/regalloc.md): Lead decision, not tried.

### 2026-12-28 opus-1 p129 (Sonnet 5.6 worker; Phase 2; no unit flipped)
- Match: u_8011818C ItemHitMessage (posX first, then `dx -= msg->x`), Msx fn_8016E910 (index the slot table).
- u_800FDDE4 HudMenuUpdate: only the 'MainMenu' string-pool offset differs (retail +78); HudMsgQuery 98.2 -> 99.3
  (inline slot lookup, goto removed; retry lacks one `mr r3,r29`).
- u_800F396C fn_800F6264 123 -> 30 (ripple table is this unit's .bss, size 129); u_800F77F8 fn_800F86A0 size exact
  (second lookup before the free); u_8011818C HandleItemActionEvent 110 -> 95 (ItemCanUse shared).
- FearActor fn_8005ADAC: retail stores each component of the second cross product twice; no source form found.

### 2026-12-28 sonnet-1 p132 (Sonnet worker; Phase 2, close the gaps; no unit flipped)
- Match: AppMain fn_800880F8 (255 -> 0, unreferenced string tables from a shared header at their pool position;
  fn_80086B9C fuzzy 96.06 -> 96.65 but unit.py count 152 -> 367, it grew from +8 to +16 bytes).
- Improved: DebugDrawModelBones 58 -> 15, GhostHintDebugDraw 172 -> 6 (nested StrFindKeySkip in sprintf args), RivetMsg
  174 -> 81 (same string-pool idea), fn_8003D988 126 -> 24,
  fn_80029080 (colour bytes times 1/255, 98.8 -> 99.1), PlayerAirMove (97.9 -> 99.3: target locals
  in the ramp, stack order, turn local; one fmr left), fn_8012CB60 24 -> 12 (IVec3 for the old position).
- No gain (reverted): Crc32Compute, SplineSlotAlloc, SplinePoolAlloc, ItemColorApply, HostRideEffectUpdate, FearUpdate,
  fn_802C24E4, SpawnEffectParticleTinted, SplineEntryAttach, GhostHintDrawText, fn_80202728, FollowTargetValidateTick,
  fn_800BCE68, fn_800BDF24, fn_800434FC, fn_8029A5E4, fn_8025E7F4, fn_80140030, fn_801401B8, CrabUpdate, fn_80168988,
  fn_80021284, SysCheckMemory, ObjMenuAdvance, SplineSetup, fn_802D02EC (14, clamp forms worse),
  BitsetAllocIndices, ClearEntryFlags, fn_8012DC68, RicoUpdateState4, PossessableMsg (a helper re-reading the actor
  gave 331 -> 159 but only +0.04 fuzzy on weak evidence: not kept).

### 2026-12-28 opus-1 p135 (Sonnet 5.6 worker; Phase 2, close the gaps; no unit flipped)
- Match: u_800D32E8 PadButtonState (PadRuntimeChannel pointer, pads[player].count[button]), Cube fn_8000761C (`void*`
  data with a typed float(*)[2] copy), u_800D14A8 ZoneLineFilter (convert x, y, z first, then the three deltas).
- u_800D14A8 ZoneDashUpdate 318 -> 233 diffs, fuzzy 86.4 -> 97.6: the line is two int points (ZoneLineSeg) plus a
  separate ZoneLineQuery; ZoneRefInfo is 0x20; the int matrix is [4][3]; ZoneWalkNodes is called out of line
  (scoped auto_inline off); ZoneSendEvent inline for the 0xC14 message. Left: actor/saved in r31/r30 swapped.
- u_801D0C18 fn_801D1D3C 37 -> 25, fn_801D12D8 42 -> 24 (LightTurnOn inline). objdiff fuzzy of fn_801D1D3C
  98.7 -> 95.2 although the strict count fell.
- Small gains: ExtrasHudDraw 9 -> 3, TurfFileHandler 29 -> 23, StoneMenStateMessage 44 -> 41, MtxSetAxisAngle
  23 -> 21. ExtrasModelShow: retail passes alpha without clrlwi (int parameter?), not renamed (neither reaches 0).
- FearActor fn_800503A8: `scale = value; scale = Max(scale, level);` gives 132 -> 18 and retail size but fuzzy
  99.58 -> 99.09, reverted.
- No change or worse (reverted): AnimBankGetSetCount, fn_800A1BC8, AnimBankActivate, SkinnedActorUpdateModel,
  fn_80060B7C, fn_80060CF0, fn_8004F5C0, fn_80060E94, fn_800B21EC, fn_80037EC0, TextureFileLoad,
  ItemStorePickRandomHandle, ItemStorePickClosestHandle, HostRideMsg, HostRideBMsg, fn_800E8760,
  HostFollowTargetDirection, MirrorObjRegister, GfxFrameBegin, ActorAimOffset3D, HudNotifyBar,
  FxEmitterStateUpdate, RepelPush, fn_80229838, ItemSetupNearest, fn_80159D48, fn_801E3F5C.
### 2026-12-28 sonnet-1 p134 (Sonnet worker; Phase 2; no unit flipped)

- Matching now: CrabUpdate (CrabUpdate__FPv), CrouchUpdate (CrouchUpdate__FPv), FearUpdate (FearUpdate__FPv; u_801F2DA4
  28/28, ready to link, data not checked), ExtraApplyDamageTick (__FP5OwnerP8ExtraMsg), fn_800FDA10 (static
  MinigameRestartType defined before it: retail pools "Reseting current game" before "Terminating").
- Improved: AppRenderFrame 174->9 (the flag is `set->mCount > 1`, was a transcribed bit trick), FollowBehaviourMessage
  200->183 (owner read before m), FollowTargetValidateTick 68->44 (early return), CrouchDrawA 49->21 (inline
  CrouchDrawRing: retail loads col.r,g,b before the loop), HostDriveUpdate fuzzy 91.8->97.5 (diffs 303->311; signed link
  target, one else), HostDriveMsg 197->193 (message 10 is 0x210 bytes), ObjMenuAdvance (decl order), fn_80166A70 (void*
  owner), PlayerGroundMove (signed class compare).
- Lever: `void* owner` + `T* a = (T*)owner;` changes register ranking. With void* owner HostDriveUpdate reaches 204
  diffs with retail registers (not kept, not 0).
- No gain (reverted): AramAllocPageBuffer, ScriptOpConvert, fn_8013F8E8, fn_8003BAD0, fn_800BCE68, fn_800BC5E4,
  MineDetonate, FollowPickRandomTargetState, fn_800EFF88, BossPartInit (void* 35), SplineEntryUpdate, fn_8028A4BC,
  FxResolveScrollEntry, RideEventHandler, SpawnEffectParticleTinted, fn_80042F18, fn_800C451C, fn_80168988,
  DebugDrawSphereWire, fn_800BC01C (NavSteerToGraph form), fn_802D02EC, RideApplyDamage.
- fn_8008FBD8: entry pointer after the validity test gives retail size and 82 diffs (was 247) but fuzzy 97.5->95.1;
  reverted. Retail computes &t->entries[anim] before the t null test.
- fn_801AEEF0: an inline VecNonZero(&pos) gives retail size but lowers fuzzy; reverted.

### 2027-01-02 opus-1 p140 (call targets; no unit flipped)
- Call targets in 33 units now use retail names, linkage and argument lists (blcheck). Real mistakes fixed:
  MinigameAddBot(bot), ActorRender(model actor), HandleToPlayer(OwnerId()) in ItemSelectState, SaveCommand/BitsetCount
  in WhiteOutMaskMsg, two-argument fn_80008790.
- WhiteOutMaskMsg 60.9 -> 97.8, EffectEmitterInit 91.8 -> 99.0, fn_8014FA70 92.1 -> 96.4, FxEmitterAimUpdate 68.9 -> 71.0,
  ImpThrowFireball 82.9 -> 83.0. fn_800391DC (bit-set inline) and FearRivetDraw (named fade): no change.
- Left: TevNoop gets dt though the symbol is __Fv; EmitterDescBlend's float-first prototype costs 2 diffs in
  fn_801D1054 (kept fn_800D37FC); BotEngineMsg__FiiPv is passed 4 args; ZoneWalkNodes callback type; fn_8007EF48.
