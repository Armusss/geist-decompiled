# decomp-permuter for Geist

decomp-permuter (simonlindholm/decomp-permuter, local mode only; never `-J`/permuter@home) randomly rewrites one
C function and keeps the variants whose compiled code is closer to retail. Here it is a search aid for
register/scheduling-only near-misses. It never decides what goes into src/: a win is read, turned into ordinary
source by hand and verified with the real build (rules in fullmatch.task.md still apply: no compiler/flag
changes, no fake matches, nothing invented).

Locations:
- tool: `~/geist-work/tools/decomp-permuter` (upstream, unmodified, outside the repo; `$GEIST_PERMUTER`),
  Python: `~/geist-work/tools/permuter-venv/bin/python`
- harness (in the repo): `tools/matching/permuter/` (`pick.py`, `mkperm.py`, `objdump.py`, `verify.sh`, README);
  run dirs in `build/permuter/UNIT.FUNC/` (`$GEIST_PERMUTER_RUNS`)

## How to run

    P=~/geist-work/tools/permuter-venv/bin/python
    cd <worktree>                      # its build must be up to date (ninja)
    python3 tools/matching/permuter/pick.py | head -40       # candidates (see "Picking candidates")
    $P tools/matching/permuter/mkperm.py u_8029A5E4 fn_8029AC60 [--helpers InlineFn,...]
    cd build/permuter/u_8029A5E4.fn_8029AC60
    timeout 900 $P ~/geist-work/tools/decomp-permuter/permuter.py -j2 --best-only --stop-on-zero .
    # improvements land in output-SCORE-N/source.c (+ diff.txt); read them, port by hand, then:
    tools/matching/permuter/verify.sh . u_8029A5E4         # ninja + udiff + asm_guard

Always run with `timeout`, and kill only your own runs by PID. FUNC is the symbols.txt name; a mangled
name (`Foo__FPv`) is looked up as `Foo` in the source. Member functions are not supported.

A placeholder that the source defines as a C++ function (`int fn_802CED5C(RingObj*, float)` in a NonMatching
unit) is `fn_802CED5C` in target.o but `fn_802CED5C__FP7RingObjf` in our object. mkperm.py looks FUNC up in
base.o by exact name, else as the unique `FUNC__...`, prints `note: FUNC is X in our object`, and records X as
`BASEFUNC` in env.txt; objdump.py scores that block under the retail name (header and branch targets renamed).
Before this fix (2026-12-05) such runs found no function on our side: "reloc layouts differ (0 vs N)",
"0 vs N instructions", a huge base score, and a false `SAME` (both lookups were empty).

## Picking candidates (pick.py)

`pick.py` lists the functions of src/game units with 1..40 differing slots (mdiff's count) and splits them:
- by kind: `r` same instruction, other registers; `o` other instruction or order; `i` only an immediate
  differs (a constant or field offset: fix the source fact by hand); `d` only the relocated part differs
  (SDA vs absolute, symbol section/size: a data/linkage question). Rows with only `i`/`d` are hidden.
- by origin: a probe compiles the unit's `-EP` output as one file with the unit's flags plus `-sym on` and
  checks that its code equals the ninja build. mwcc's line table puts inlined code on the caller's line, so a
  differing instruction counts as inlined when its statement (or the previous one: the scheduler mixes
  neighbours) calls a function whose body the file or a header defines and that line has no `bl` to it.
  This reproduces the first runs below (VecScaleTo, Count/Begin, PropSpawn, AnimRecSetResetItems).
Order: codegen diffs first, 100% own-body, free functions, fewest diffs. `--all` shows everything.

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

Batch 2 (2026-11-29, sonnet-3; candidates from pick.py, 10 min each, `-j2`, one at a time):

| unit / function | diffs | best score (base) | outcome |
|---|---|---|---|
| u_801CA16C HostRideJTick | 2 | 60 (60), 16k candidates | no gain: the open `li r4,N` before `addi r3,rA,624` shape (matching-tricks.md) |
| Cube fn_8000706C | 5 | 0 (90), 1 s | **match**: permuter cast `~mask` to int; ported as `int mask` (the prototype u_8028A8D4 already uses) |
| AppMain ChunkStart | 2 | 5 (10) | **match** from the hint (index the typed table): `e = &sEntries[i]` instead of a byte offset |
| u_800E7E20 fn_800E7FA4 | 2 | - (10) | **match** by hand during the run: `fn_80175EFC(p->v279C)` takes the id (as u_80225E34 calls it) |
| u_80127D80 AiState80129804 | 2 | 10 (10) | no gain |
| u_802698D0 SensorSeeActor | 5 | 245 (280) | nonsense only (a `volatile` copy of s->handle); a plain local is worse (65) |
| u_801A0F2C MirrorObjRegister | 11 | 155 (295) | not ported: a second copy of `actor` (coalesced away in plain source) |
| u_80254F54 GunHostState13Enter | 21 | 140 (165) | not ported: reuses `host` as -1 (changes meaning) and an `(x = a)->` copy |
| u_802D439C GhostGunUpdate | 9 | 385 (490) | no portable variant read |
| u_801F7F48 CrouchAdvancePhases | 1 | 0 (10), seconds | **match**: permuter passed 1.75f through an inline (constant keeps the operand order); ported as a local `float rate = 1.75f` |
| u_802CED5C fn_802CED5C (705 instr.) | 11 | 60 (60), 1.4k candidates in ~10 min `-j4` | no gain (first run after the BASEFUNC fix); **match** by hand with variants.py: int-returning `LerpInt` inline for the shake/rumble lerps, `ScaleInt(p2, 2.0f)` keeps the operand order |
| u_802CED5C fn_802CFEA4 (draft, shared VecNormalize) | 22 | 55 (165), ~1k candidates `-j3` | same win as variants.py (`1 << seg` written again in the test: 22 -> 10); the leftover f2/f3 swap of the shared 0.0f constant has no portable variant |

Found with pick.py while the runs went (operand order and types, no permuter needed): u_800F77F8 fn_800F7A90,
u_800FC2F4 MinigameSetTeam/fn_800FD924, u_8000F2F0 x11 (masked id in `idx`, -9999 reset constant, `id >= 0`,
TexSlot.state u16), Turf TurfRegionItems, u_8003CC90 ModelFlushRequests/fn_8003DEFC.
Lessons: comparisons written `count <= i` instead of `i >= count`, and `> -1` vs `>= 0`, are common 1-2 diff
leftovers; `cmplw` vs `cmpw`/`lhz` vs `lha` diffs are type facts. The permuter helps most on tiny functions
(zero in seconds); on 100+ instruction functions it mostly finds register-pressure tricks that do not port.
Not supported yet: Script.c (mkperm's cut fails on ScriptOpIntMul).

## Batch 2026-12-05

Source: `ds/lead/permbatch/results.tsv` (rows are against main 7125cd9 at batch start; sonnet-3 read it at start and
before stopping; 9 rows, 3 with best < base). Ports verified with the real build (0 diffs, DOL SHA-1 holds).

| unit / function | score base -> best | outcome |
|---|---|---|
| u_800776FC LightFxSpawnAll | 20 -> 0 | **ported, match**: `if (lbl_804D4560->f08)` instead of `!= 0.0f` (float truthiness loads the field before the constant) |
| u_802154B0 MenuToggleB | 10 -> 0 | **ported, match**: the permuter's inline/`new_var` are not needed; two statements `v = (-v | v) >> 31; v = (v + delta) & 1;` |
| u_80244728 FoeLeaveFire | 200 -> 105 | **ported, match**: the `(char)` cast was nonsense; the real shape is `if (HasCondition(a->flags, 0x30) != 0) { return 0; } return 1;` (and `int` return) instead of `return !HasCondition(...)` (which gives `rlwinm r3,r0,27,24,31` instead of `srwi`) |
| u_800C5028 ActorAnimState | 100 -> 100 | no win |
| u_801AADA8 FSHSVEFollowSelectTarget | 10 -> 10 | no win |
| u_801B47CC AiState801B5948 | 10 -> 10 | no win |
| Cube fn_800070C0, fn_80007118; Script ScriptOpIntMul | setup-failed | not run |

By hand after the batch (variants.py): u_8012BC04 MineUpdate 8 -> 0 with a local `float half = 0.5f;` used in
`d->unk8 * half`. MineCreate (34 diffs) not solved: retail keeps the call arguments and the stored constants in the same
registers (li r4..r7 once, reused by the stores and the fn_800F80DC call); locals, chains, an inline init helper and
re-reading through `d` do not reproduce it (best 24 with reads through `d`, which is not retail's shape).

### Porting pass (sonnet-4, 2026-12-05, `ds/lead/permbatch/results.tsv` second half)

Rows with best == 0 first, then the largest drops; each re-checked on current main, ported as ordinary source, verified
with the real build (DOL SHA-1 holds after every commit).

| unit / function | score base -> best | outcome |
|---|---|---|
| u_800C5028 fn_800C6448 | 320 -> 0 | **ported, match**: `if (idx != -1) { c = slot.camera; } else { c = 0; }` (branch order) |
| u_8029E714 FrameCounterAdd | 300 -> 0 | **ported, match**: `lbl_804D5720 += dt;` (the double casts forced `fadd`+`frsp`) |
| u_800A6F18 ActorAimOffset2D | 235 -> 0 | **ported, match**: `float half = 0.5f;` local used in `mn * half` (same trick as MineUpdate) |
| u_801A6094 DogActorSetTargetDelay | 50 -> 0 | **ported, match**: `(float)rand()` inline instead of an `int roll` local |
| u_802AE27C BehParamsGhostPauseState | 40 -> 0 | **ported, match**: `int arg;` declared first |
| u_8028DA1C HostDriveWalkB, HostDriveWalkA | 35, 320 -> 0 | **ported, match**: `b` through an inline accessor `HostDriveBeh(a)` (inline temp ranks above locals); WalkA also needs the tail as `if (x != 4 && x != 5) return target; return b->state;` |
| Turf fn_80012E6C | 40 -> 0 | **ported, match**: a `size` local (`size = zone->size`), declared first |
| Cube fn_80006558 | 35 -> 0 | **ported, match**: `lbl_804D2580 \|= 1;` before the `lbl_804D40FC = 0` store |
| u_8029E714 LevelFlagPush | 30 -> 0 | **ported, match**: `n` from an inline `LevelFlagNextDepth()` (= depth + 1) |
| u_80259AB0 RicoExitAttack, RicoExitState5 | 20 -> 0 | **ported, match**: `lbl_804D3694 = lbl_804D3698;` before `lbl_804D54E0 = 0;` |
| u_800F396C WeatherSetSq | 210 -> 5 | **ported, match**: store the call result in `sWeatherSq`, then `sWeatherSq = sWeatherSq * sWeatherSq` (no local) |
| u_800C5028 fn_800C5E00 | 230 -> 25 | partial 6 -> 5: index in a local, `lbl_8044FE00[i]` used for callback and camera; only `r4` vs `r8` left |
| u_8028703C AramWritePageFromDmaBuffer | 415 -> 20 | partial 5 -> 4: `__ARGetInterruptStatus` returns u32 (was u16), `u16 intr`; AramTransferPage also better; still `cmpwi` vs `cmplwi` and a register swap |
| u_8028703C AramCopyPageStateRecord, u_80064FD4 Pose48Copy | 170 -> 170 | **ported, match** (twin shape of StructCopy18): copy through a local struct with ten words, two pairs, a word, a pair, a word; the pairs move as 8-byte units |
| u_800A6F18 ZoneProbeHitQuery | 450 -> 450 | **ported, match**: same paired-word block copy |
| u_80120D98 HazardTrackRestart, HazardTargetStartMode | 120 -> 120 | **ported, match** (not the permuter's idea): `extern const float lbl_804D7888 / lbl_804D7844` (const sdata2 externs move the `lfs`); HazardTrackStateInit also better |
| u_8000F2F0 TextureFlushReleases | 200 -> 200 | **ported, match**: `if (pending != 0) {free} else {flag = 1}` and `TexSlot::pending` as `u32` (unsigned compare); TextureReleaseAll/SlotDone also better |
| u_801EA880 TextSetSize | 20 -> 20 | partial 9 -> 6: `*p = 3; q = p + 1; cursor = q; *(u16*)q = size; p = q + 2; cursor = p; *p = 0;`; retail's register choice (p+1 in r4) still differs |
| u_80153C10 GhostRecordReset | 290 -> 290 | partial 6 -> 5: const sdata2 externs for lbl_804D7CA0/CC8 |
| u_8006C604 Fn8006CE5C | 325 -> 0 | nonsense: needs `new_var = 0x114` used as an offset variable; not reproducible as plain source (slwi ordering unchanged by every plausible local) |
| u_802B4600 CrabAnimEventB | 240 -> 0 | nonsense: `fn(new_var = a, new_var->x)` assignment inside an argument; not reproduced with a plain temp (10 diffs either way) |
| u_801EDE74 PlayerGunZoomSetupUpdate, PlayerGunZoomUpdateAlt | 120 -> 0 | **needs approval**: the permuter casts `(PlayerObj*)pv` at every use; the real shape that gives 0 diffs is a typed parameter `PlayerObj* p` (the void* sweep made it `void*`), i.e. a mangled-name change `FPvf` -> `FP9PlayerObjf` |
| u_80140A30 HuntBotPickable | 105 -> 0 | nonsense: needs `u32 new_var2[2]` (array local); plain declaration orders do not help |
| u_801B47CC AiState801B4C8C | 20 -> 0 | nonsense: a second `t = a->target;` inside the if; not reproduced |
| u_8025ECF8 ShellLeaveE | 10 -> 0 | nonsense: `if ((next && next) && next) {}` |
| u_8006C604 TargetSlotUsable | 210 -> 10 | nonsense: `p == ((p == other) * 0)` |
| Cube FatalError | 120 -> 10 | data (the strings share a pool with other literals); permuter output nonsense |
| u_800776FC FxListLoad | 500 -> 15 | no plausible port (the win drops the `hdr` local, which retail keeps as a second `mr`) |
| u_80259AB0 RicoCheckBehavior | 475 -> 10 | not ported (branch-order win still leaves the r3/r4 `lwz` swap; not reached) |
| u_80022B10 Crc32Compute | 445 -> 255 | nonsense: declaration/assignment split of `crc` does nothing |
| u_8009DE94 Mtx3SetRow | 485 -> 205 | nonsense: `inline_fn(row)` plus a `& 0xFFFFFFFF` index |
| u_80120D98 HazardMove, HazardSetActive | 50 -> 20 | nonsense: the win changes the loop condition to re-read `used`; an inline `end()` helper made it worse (21) |
| u_801EA880 TextSetAlign | 220 -> 40 | no win (inline Put8/Put16, p/q chains, `++p` forms all score >= 6) |
| u_8025ECF8 ShellNameArrayDestruct | 205 -> 40 | nonsense: `if ((self && self) && self)` |
| u_801EA880 TextSetMode, TextSetPosition, TextDrawChar | | not reached |
| the remaining rows of the table | | not reached (time) |

### Porting pass 2 (sonnet-4, 2026-12-05, rows through the end of `results.tsv` at 136 lines)

| unit / function | score base -> best | outcome |
|---|---|---|
| u_801EDE74 PlayerGunZoomSetupUpdate, PlayerGunZoomUpdateAlt | 120 -> 0 | **ported, match** (user-approved): typed `PlayerObj* p` parameter, symbols `FPvf` -> `FP9PlayerObjf` |
| u_801EA880 TextSetMode, TextSetAlign, TextSetSize, TextDrawChar | 220/220/20/45 -> 0 | **ported, match**: `*p++ = id; gTextCmdCursor = p; q = p + N; *p = value; gTextCmdCursor = q; *q = 0;` (the next pointer is computed before the value store, no `p++` on the value) |
| u_801EA880 TextSetPosition | 90 -> 55 | partial 11 -> 8: same shape with `p`, `q = p + 2`, `r = q + 2`, `p[4] = 0`; only the register choice (p in r7 instead of r5) differs; declaration orders do not change it |
| u_800FC2F4 MinigameRemovePlayer | 1145 -> 725 | **ported, match** (not the permuter's idea): plain `for (i = 0; i < gMinigame.count; i++) { if (handle[i] == h) { slot = i; break; } }` and `slot >= ActorCount()` |
| u_800A6F18 FollowGetTargetObj | 320 -> 200 | **ported, match**: `if (range == 0 \|\| mode != 2) return 0; return target;` (the permuter output was garbage) |
| u_80290C58 HostFollowLineAction | 175 -> 60 | **ported, match**: `HostBehaviour* behaviour;` declared before `host`, and `extern const float lbl_804DA62C` |
| u_802C30A4 BossUpdateWalk | 620 -> 320 | **ported, match** (not the permuter's idea): `__fabsf` (float) and `if (... < 5.0f) return 0; return s->type;` |
| u_8000F2F0 GfxSetTint | 470 -> 255 | partial 12 -> 10: `slot >= 2` bound; retail loads `c[0]` into a temp before the indexed store (win is nonsense: `& 0xFFFFFFFF` chains) |
| u_800B1834 OwnerSlotRemove | 645 -> 125 | already 0 on main (the row is stale: the function is `OwnerSlotRemove__FPv`) |
| u_802C30A4 BossEnterDie | 795 -> 515 | not ported: the 8 diffs are `lfd` vs `lfs` for the 0.0f argument, i.e. `fn_8008F230`/`fn_800913EC` take `float` in retail; declaring them `float` in the unit fixes BossEnterDie but lowers 10 other Boss functions' scores (they pass doubles), so reverted |
| u_8009DE94 fn_800A3990 | 405 -> 265 | no win: retail does `mulli; add; lwz 0x8F8(r3)` (pointer then field), CW folds every typed-pointer/array/inline form into `addi; lwzx` (3 diffs in all of them) |
| u_8009DE94 ActorAim | 235 -> 225 | no win: retail loads e0 with `lwzx`, e1 through the pointer before storing e0, then e2; temps, `row *= 3`, struct copy all give 5-7 diffs |
| u_80022B10 PoolFree | 160 -> 45 | no win: `idx >> 5` shrinks it to 0x30 bytes but drops the `addze` (changes the signed division); not ported |
| u_8002A274 StreamSlotIdle | 335 -> 215 | no win: retail keeps `r` as a register (`li r4,1; clrlwi r3,r4,24`); `int`/`u8` `r` or a `u8` return type do not reproduce it |
| u_800776FC FlickerNotify | 285 -> 185 | nonsense: moves `n.b = b` after the call |
| u_801FCA4C FearRivetDraw, u_800776FC LightFxBuild | 115->110, 160->140 | nonsense / negligible (`do {} while (0)` wrapper, inline pointer helper) |
| u_8028DA1C HostDriveAnimEvent | 120 -> 100 | nonsense: `new_var = b` inside the switch body |
| u_800A6F18 / others | | `MirrorObjRegister`, `GunSpawnTimer8017A918`, u_8025ECF8, u_802B4600, u_801A6094 skipped (assigned to Agent A) |
| EmitterResolveHandle, HostFleeEnterState, fn_80225CF8, GhostGunUpdate, SplineSlotAlloc, fn_8006B360, Cube fn_800059D0/fn_80005974/fn_80008BC8/C00, EffectTablesLoad, GeistA28A4DogFetchRetreat, PlayerUpdateHeldEffectDelta | | not reached |
| u_80150300 HostTypeUpdateF | 65 -> 0 | **ported, match**: `HostState* s;` declared before `int slotIdx;` |
| u_8009DE94 NeoAgentFindRecord | 750 -> 530 | not reached |

### Porting pass 3 (sonnet-4, 2026-12-06, rows through the end of `results.tsv` at 192 lines; batch 1 complete)

Each port verified with the real build (DOL SHA-1 holds, no function worse).

| unit / function | score base -> best | outcome |
|---|---|---|
| u_802C30A4 BossEnterDie + Hurt/AttackA/AttackB/Stun/Idle/Walk/Move/Run/IdleBase/Death | 795 -> 515 | **ported, match** (not the permuter's idea): `fn_8008F230(anim, 0, float, flag)`, `fn_800913EC(anim, out, float)`, `fn_80090974(..., float)` take the float LAST in the prototype (args go in source order), `fn_8008F378(anim)` has no float; the shared inline `BossPlayStateAnim` rewritten to retail's shape (anim re-read, `Rand() % count`, `fn_8008E7D0(idx)`); `if (health < k * max)` branch order; `extern const float` for sdata2 constants; `if (b == NULL) return 0;` early return. 11 functions 75-85% -> 0 (BossEnterPhaseOut still 113 diffs: the list-erase loop) |
| u_80248FC8 CordEnterLedge | 60 -> 0 | **ported, match**: `float roll` local |
| u_80222D60 fn_80225CF8 | 425 -> 180 | **ported, match**: `extern const float gCamZero/gCamOne` |
| u_80068004 fn_8006B360 | 1700 -> 1200 | **ported, match**: one clear loop plus six `((float*)s)[0x26..0x2B] = 0.0f` (the second loop was invented) |
| u_8009DE94 NeoAgentFindRecord | 750 -> 530 | **ported, match**: counted loop `for (i = 0; i < n; i++)` with `record = base = lbl_804D47D4;` |
| Cube fn_80005974 | 1390 -> 205 | **ported, match**: `for (i = 0; i < 4; i++) { if (p->button) return 1; p++; }` (CW unrolls to `lhzu`) |
| Cube fn_800071CC | 560 -> 0 | **ported, match**: do not reassign x/y; `GXSetScissorBoxOffset(x * (r->x1 - r->x0) / 640, y * (...) / 448)` |
| u_801EDE74 PlayerUpdateHeldEffectDelta | setup-failed | **ported, match**: the state callback takes `(PlayerObj*, int, float)` and is passed the function's own `arg`, `dt` (they stay in r4/f1) |
| Msx fn_8016E910 | 40 -> 0 | **ported, match**: `long long value` (type fact; only changes register order) |
| u_8023B96C RulesMsg | 855 -> 0 | **ported, match**: `int* src = list; void* dst = (void*)data[4]; memcpy(dst, src, ...)` |
| u_802D4D18 RideHandleBehaviourMsg | 275 -> 0 | **ported, match**: the state calls use `(RideActor*)argp` |
| u_80120D98 HazardSetFlag | 145 -> 0 | **ported, match**: declaration order `found, end, z, p` with `z = *p` |
| u_8028009C fn_80283DC4 | 110 -> 0 | **ported, match**: `int i` (and `int field` before it) |
| u_8003CC90 fn_8003E5B0 | 105 -> 10 | **ported, match**: `lbl_8040E054[i]` indexed loop |
| u_80112308 GfxMarkPlayerLit | 320 -> 20 | **ported, match**: `if (v < 1.0f) {bit 0x19} else {bit 0x18}` |
| u_800886C8 CopyState12Randomize | 160 -> 60 | **ported, match**: `rand` returns `int` (signed conversion `xoris`) |
| u_80290C58 HostFleeEnterState | 515 -> 320 | partial 11 -> 8: `HostBehaviour::field2c` is float; constant load order and `li r4`/`addi r3` order remain |
| u_800D32E8 EmitterResolveHandle | 170 -> 160 | no win (GC/2.0; copies of `out`/`arg` are coalesced away) |
| u_800D32E8 EmitterDestroyAll | 280 -> 0 | not ported: offset/bank register swap; declaration orders, local banks and a combined step all fail |
| u_802D439C GhostGunUpdate | 490 -> 415 | no win: moving `msg.actor` down worsens it (9 -> 14) |
| u_80100EB0 SplineSlotAlloc | 220 -> 80 | no win (retail computes `slot*stride` before `slwi`; locals/orders do not change it) |
| u_800F77F8 EffectTablesLoad | 65 -> 65 | no win |
| Cube fn_800059D0 | 450 -> 140 | no win (permuter win is a `volatile`) |
| Cube fn_800092CC, fn_800097F0 | 1090 -> 10 | no win: retail keeps `&lbl_803CFF80` in r31; nonsense win (`new_var++; new_var--`) |
| Cube fn_80008BC8, fn_8000D024, fn_8000D054, FatalError | | data: string literals share one pool (`lbl+0x14AC`) |
| Cube FileFlushBuffer, fn_800070C0/E0/18 | setup-failed | 2-4 diffs, `cmplwi` before the `stw` of the args; not solved |
| u_801E47D0 fn_801E47F0 | 100 -> 100 | nonsense: matches only with a redundant re-test `if (x != 0) { if (x == 0) return; if (y == 0) return; }` |
| u_801A28A4 GeistA28A4DogFetchRetreat | 250 -> 250 | no win (actor/state register swap) |
| u_80150300 HostTypeEnter0B | 275 -> 10 | no win (a/id register swap; the win is `& 0xFFFFFFFFFFFFFFFFu`) |
| u_8027D3EC WhiteOutShutdown | 80 -> 20 | no win (obj/i register swap; decl orders and types fail) |
| u_800886C8 CopyState17Randomize | 1170 -> 565 | partial: the `rand` fix removes the float diffs; the paired-word copy (pairs 0/1, 5/6, 7/8, 9/10) is not reproduced by a 17-word struct copy (53) |
| remaining rows 141-192 | | done in pass 4 |

### Porting pass 4 (sonnet-4, 2026-12-06, rows 141-192 of `results.tsv`)

Each port verified with the real build (DOL SHA-1 holds, no function worse).

| unit / function | score base -> best | outcome |
|---|---|---|
| u_800F77F8 fn_800F8A30 | 530 -> 0 | **ported, match**: `(e - gEmitters) & 0xFFFFFF` (pointer difference of 16-byte `Emitter`, signed divide) instead of a shifted int difference |
| u_80015B64 ViewFrustumBoxTest | 1010 -> 0 | **ported, match**: `diff = a \| b; diff \|= c; diff \|= d; ...` compound chain instead of one expression |
| u_8029E714 LevelFileName | 590 -> 0 | **ported, match**: positive early returns (`if (slash != 0) return slash + 1;` twice, then `return buf`) |
| u_80068004 PlayerStateValue | 1245 -> 0 | **ported, match**: a `switch (state)` with the cases written in retail's block order 15, 12, 14, 13 |
| u_800886C8 RunActiveStackEntry | 655 -> 0 | **ported, match**: the argument `void* arg = lbl_804415B8[idx]` is loaded with the callback, `if (callback != 0) { time += dt; return callback(arg); } return 0;` |
| u_80068004 ActorRepel | 395 -> 0 | **ported, match**: `RepelPush(..., &pos, (int)other)` (retail passes `other` as the probe-ignore argument, the permuter's `self = other` was the same fact) |
| u_8025ECF8 ShellCrabFree | 100 -> 0 | **ported, match**: `delete b->name;` without the extra `if (b->name != 0)` (delete already null-checks) |
| u_8028009C fn_802810BC | 320 -> 0 | **ported, match**: positive nested ifs `if (idx != -1) { if (bits != NULL) return BitTest(...); } return 0;` |
| u_801EA880 TextSetOrigin | 395 -> 0 | **ported, match**: pass-2 shape `*p++ = 7; cursor = p; q = p + 1; *p = mode; cursor = q; r = q + 2; *q = x; ...` |
| u_802C01E8 fn_802C2D5C, fn_802C2E5C | 305 -> 0 | **ported, match**: the alpha argument of `DrawWorldQuadFlipped` is the float expression without the `(int)` cast (implicit float to `u8` conversion has no `clrlwi`), and the loop is `i != 32` |
| u_802AE27C BehParamsUpdate | 500 -> 2 | partial 18 -> 2: `if (HasCondition && ctx == magic) { next = update } else { GhostActorFrameUpdate; next = state }`; only the first `HasCondition` call has `li r4,9` before `addi r3` (declaration order, `a`/`actorPtr` copies do not change it) |
| u_800D32E8 EmitterAttach | 270 -> 6 | partial 15 -> 6: the name hash is an inline `StrHashKey` with the shared `toupper` inline (as in NoBot.cpp); `p` and the `__upper_map` pointer swap registers |
| u_80120D98 HazardTrackStateInit | 565 -> 3 | partial 6 -> 3: `float speed = lbl_804D785C;` loaded after `self->update` and `RangeResetPending(owner->pad270)` (the condition block is the owner's); retail loads the second constant after the `self->list` store |
| u_8011818C HandleItemDropEvent | 280 -> 10 | partial 14 -> 10: `Msg400` padded to 0x20 bytes (moves the int-to-float temp to retail's slot) and `if (target == -1) return 1; return 0;` (not `return a == b`, which adds a `clrlwi`); the float constants still load in a different order |
| u_8027D3EC ActorCreateEffects | 470 -> 7 | partial 15 -> 7: `extern const f32 lbl_804DA3C0;` (const zero); only the f1/f2 assignment of two later constants differs |
| u_800FDDE4 HudNotifyCheck | 90 -> 12 | partial 18 -> 12: the two query blocks are one inline `HudQueryResult(arg, hash)` (fn_800FD6EC call inside); the found0/found1 registers still swap |
| u_800FDDE4 HudDrawSlotMessages | 1020 -> 7 | partial 20 -> 7: `extern const float lbl_804D7518/7500`, the 0.0 compare uses the extern directly (no `zero` local), `float t = e->timer;` once; only `a` (f0 vs f1) differs |
| u_800A6F18 ZoneCastVertical, ZoneCastVerticalColor | 900 -> 10 | partial 16 -> 10: position read as `z = pos[2]; y = pos[1]; x = pos[0];` (retail order) and stored from the locals; the else branch keeps `pos[2] - 0x8000`; x/y/z register numbering still differs |
| u_801EA880 TextSetColor | 405 -> 3 | partial 19 -> 3: chain `p`, `q1 = p + 1`, ... `q4`; retail computes the last `+1` into r3 after the `stb` (a register-reuse difference) |
| u_8009DE94 fn_800A039C | 905 -> 8 | partial 20 -> 8: `float s = sc[0];` read once; retail computes all three products before the stores |
| u_8009DE94 NeoAgentIsCurrent | 695 -> 5 | partial 14 -> 5: `if (cursor == slot) return 1; return 0;` (retail branches, `return a == b` gives `cntlzw`); retail also loads `lbl_804D47D0` before the cursor |
| u_800BAA14 NavItemMsg | 1560 -> 210 | nonsense: retail keeps three dead tests (`out`, `gItems`, `msg == 0xC00`, all returning 0); the compiler removes them in every plausible form, and the early-return form gets a `subfic/nor/andc` boolean tail. Not ported |
| u_802A9824 AllyEnterFollow, u_801AADA8 FSHSVEFollowCheckTarget | 270 -> 185 / 260 -> 260 | nonsense: retail keeps the actor parameter in r31 (above the `kind`/`beh` locals); the permuter does it with a first-declared local copy `target = a`, which does nothing in the real build (copy coalesced) |
| u_80022B10 BitsetToIndices | 140 -> 85 | no win: all six declaration orders of the locals score 16 or worse; the win is an inline `(n + 31) / 32` helper |
| u_800265C8 LightsSort | 120 -> 95 | no win: declaration orders, `key` before `x`, `while` form, `n - 1` bound all score 16-18; the win adds a dead `if (1)` |
| Cube fn_80005CEC | 1260 -> 305 | nonsense: retail keeps the `lbl_803CFEE0` address in r31 across the memsets; the permuter reaches it with `if (!p && !p && !p)` |
| u_80015B64 ModelBoneNodeChain | 55 -> 55 | no win: explicit second pointer over `table` and declaration orders (8 -> 74+) |
| u_80100EB0 ItemColorDrawQuad, ItemColorDrawQuadRange | 80 -> 80 | no win: retail puts the int-to-float temp of `(start + count)` in the first stack slot; computing it first, in a local or before `fn_8013AC68` does not move it |
| u_8006C604 PlayerInitGhostFx | 110 -> 110 | data: the two string literals come from a larger pool (`lbl+1174`, `lbl+1191`) and the second store goes through an `addi r4,r13` base |
| u_801F7F48 CrouchLoadColors | 825 -> 735 | data: `sCrouchRgb*` / `gCrouchColors*` placement (`lbzu` base, SDA stores); no source change |
| u_801EA880 TextSetPosition (pass 2 leftover) | | unchanged (8 diffs, `p` in r7) |
| Msx fn_8016E270, u_8000F2F0 fn_8000F2F0, u_8003CC90 fn_8003CE8C, u_800886C8 CopyState17Scaled, u_8027D3EC WhiteOutShutdown | | not reached / size differs (0x9c vs 0xa4, 0x64 vs 0x60) |

## Batch 2 porting pass 1 (2026-12-06)

Source: `ds/lead/permbatch2/port1` snapshots. Each port verified with the real build (DOL SHA-1 holds, no function worse).

| unit / function | diffs before -> after | outcome |
|---|---|---|
| u_8025ECF8 ShellNameArrayDestruct | 4 -> 0 | **ported, match**: `char* p = (char*)begin;` used for the clear call (`Nop(p, p + (size & ~7))`), `Append` still takes `begin`; the permuter's `if (!x && !x)` noise was not needed |
| u_802BB1F4 FshSvePrepareFollow | 4 -> 4 | rejected by lead: the win needs one store through `((Actor*)selfArg)` while every other store uses `self` (a cast only to move a register); reverted |
| u_802BB1F4 FshSveFollowBegin | 3 -> 3 | rejected by lead: same one-off parameter cast (3 -> 1); reverted |
| u_8028703C AramWritePageFromDmaBuffer | 4 -> 0 | **ported, match**: `int intr` declared before `irq`, `intr = __ARGetInterruptStatus() & 0xFFFF;` (signed int compare gives `cmpwi`); the permuter's `short new_var = 0` compare was the same type fact |
| u_80153C10 GhostRecordReset | 5 -> 0 | **ported, match**: `float flash` local declared before `float reset` (plain declaration order) |
| u_80120D98 HazardSetActive | 7 -> 7 | not portable: the win needs `new_var = &(new_var2 = obj)->id` copy chains; all declaration orders, `idp`/`cur` locals, `==` and indexing forms stay at 7 |
| u_801EA880 TextSetPosition | 8 -> 8 | not portable: the win is `if (!q && !q && !q) {}` noise; all 6 orders of p/q/r (declared or assigned late) and late-declared q/r stay at 8 |

No signature renames in this pass.

## Batch 2 porting pass 2 (2026-12-07, zeros)

Source: `ds/lead/permbatch2/portlist.tsv` rows with best == 0 (19 functions). Ported rows verified with the real build (no other function in the unit changed).

| unit / function | diffs before -> after | outcome |
|---|---|---|
| u_80290C58 HostDestroyBehaviour | 21 -> 0 | **ported, match**: `void* weapon = host->behaviour->weapon;` (read through the host, not the `behaviour` local) |
| u_800D32E8 fn_800D9E44, ShapeRampA, ShapeRampB, ShapeRampC | 22 -> 0 each | **ported, match**: `float* t;` declared before `a`, then `t = lbl_80452500;` after `a` is computed, and the table read as `t[N]` (the permuter's `float (*)[]` was the same fact) |
| u_8023824C FollowStateTimerUpdate | 26 -> 0 | **ported, match**: the 0x5A19E256/0x64F367A2 case falls through into `default: return 0` (no trailing `return 0`), and the four `return 1` cases are written in retail's block order (0x3147A953, 0xBAB106C1, 0xACBFC0A8, 0x3529A482) |
| u_800886C8 fn_80088E68 | 23 -> 0 | **ported, match**: `source = lbl_804D4700[index];` is re-read after the `source->unk00 = value` store, before the handler lookup |
| u_80150300 HostTypeEnter0B | 15 -> 15 | not portable: the win assigns `id = OwnerId(a)` inside the `if` (uninitialised on the other path) plus a `new_var = &a->i270` copy; all declaration orders of `s/msg/id/a` stay at 15 |
| Msx fn_8016F018 | 38 -> 0 | **ported, match**: no `slot` pointer local; each access is `lbl_804D4FBC[idx].field` (retail reloads the base and recomputes the address) |
| u_802A9824 AllyEnterFollow | 15 -> 15 | not portable: the win is a `new_var2 = (new_var = a)` copy chain mixed with `a`; all 5 declaration orders of `target/slot/b` stay at 15 |
| u_801A0F2C MirrorObjRegister | 11 -> 11 | not portable: the win's only effective change is a `(long long)` index cast (9 diffs) plus `& 0xFFFFFFFFFFFFFFFFu` chains; `-2 == r`, declaration orders, loop forms, nested ifs, an element pointer (24) do not move the actor/objId register swap |
| u_801A6094 GeistA8C98EnterState13, GeistA8E2CEnterState12, GeistA9158EnterState10, GeistA92ECEnterState9, GeistA81D0EnterState19 | 0 on main | stale rows: the symbols are `...FPv` and already match on main (the snapshot used an `Actor*` parameter, a name that does not exist) |
| u_801A6094 DogActorChooseIndexedSubState | 34 -> 0 | **ported, match**: `if (MemFlagIsSet(&actor->conditions, 9) == 0) { ...; result = 9; } else { result = ai->state; }` (zero test first) |
| u_802AE27C BehParamsGhostSearchState | 24 -> 0 | **ported, match** (not the permuter's re-cast of `actorPtr`): declaration order `beh`, `buf`, then `a = (BehActor*)actorPtr` |
| u_801AADA8 FSHSVEFollowRetargetUpdate | 29 -> 29 | not portable: the win is a `new_var2 = actor` copy chain used for later accesses; declaration orders of `st/kind` give 28-29 |

No signature renames in this pass.

## Batch 2 porting pass 3 (2026-12-07, best 1-30)

Worker sonnet-3, worktree ds/sonnet-3. Each port verified with the real build; no renames, no signature changes.

| unit / function | diffs before -> after | outcome |
|---|---|---|
| u_8003CC90 fn_8003E5B0 | 0 -> 0 | already matches on main (nothing to port) |
| Cube fn_800092CC, fn_800097F0 | 20 -> 20 | not portable: retail addresses the camera globals as `base-128` + offsets from one register (`addi r31,r3,-128`); the permuter win only adds dead `new_var++/--` noise; data-base question, would need lbl+offset |
| Cube FatalError, fn_80008BC8 | 9 -> 9 | not portable: retail takes the string pool address once and offsets (`addi r5,r3,5292`; `r3,r5,476`; `r5,r5,676`); the win is `new_var++; new_var = ..; new_var--` noise |
| u_8006C604 TargetSlotUsable | 4 -> 4 | not portable: retail lays out `return 1` before `return 0`; positive/negative if forms, a result local and else forms give 7-15 diffs; the win is `(p == other) * 0` noise |
| u_80100EB0 SplineSlotAlloc | 5 -> 5 | not portable: `stride * slot` (retail operand order) moves the mullw operands but not the schedule; result-first local, word local, `full = count / 32` local stay at 5; the win is `slot * (slot * 0, stride)` noise |
| u_80259AB0 RicoCheckBehavior | 8 -> 2 | partial: `else if (fn_800B26B8() != 4) { r = 1; } else { fn_800BBCA8(a); r = 0; }` (retail branches on the negated test); `a->data` is in r3 instead of r4 (a `d` local does not change it) |
| u_80120D98 HazardTrackStateInit | 3 -> 2 | partial: `float speed = lbl_804D785C;` moved after the `self->list = list` store; the speed/timer constants still use f0/f1 swapped |
| u_800C6E8C ActorAimPoint | 34 -> 0 | **ported, match**: `TargetPoint` starts with `char pad0[0x24]` (the point really is at +0x24, as the member comment said) and the target is read once, `else if (a->targetMode == 2 && (t = a->target) != 0)`; borderline only for the assignment inside the condition |
| u_800776FC FxListLoad | 8 -> 0 | **ported, match**: the list data pointer is `(int)data + 0x10` (header is 0x10 bytes, as the flush length says) instead of `hdr + 16` shorts (= 0x20); data and hdr are then both live like retail |
| u_80112308 GfxMarkPlayerLit | 0 -> 0 | already matches on main |
| u_8025ECF8 ShellCrabEventSimple | 0 -> 0 | already matches on main (it is `ShellCrabEventSimple__FiPv` now) |
| u_80120D98 HazardMove | 7 -> 7 | not portable: the win is a dead `long long new_var = used` copy; `for` form, end-first order and a `start` local give 13-23 |
| u_8027D3EC WhiteOutShutdown | 16 -> 16 | not portable: the win adds a dead load `obj = lbl_804D559C;` before the first loop |
| ModInfo fn_8003B400 | 31 -> 31 | not portable: retail keeps the first store of the unaligned size to the global and the +7 stays in a register; the compiler drops the first store for `size = f; size = (size+7)&~7`; `+=`/`&=` keeps an intermediate store (34), a local drops the store (31); the win is `new_var = 1` / `field0C += 0` noise |


## Batch 3 porting pass 1 (2026-12-07)

Worker sonnet-4, worktree ds/sonnet-4, list `ds/lead/permbatch3/portlist.tsv` rows 1-33. Each port verified with the real build (no function of the unit got worse; no renames, no signature changes, no unit fully matched).

| unit / function | diffs before -> after | outcome |
|---|---|---|
| u_8028009C SecretMarkUnlocked | 45 -> 0 | **ported, match**: `ev = GameEvent(hash, Fn800DF3B8(...))` nested, no `field` local |
| u_801F2DA4 FearUpdateRun | 59 -> 0 | **ported, match**: positive test first (`HasCondition(9) != 0 && (10) == 0 && (0xB) == 0` -> `next = 9`, else the rest) |
| u_801A6094 GeistA9484EnterState8 | 5 -> 5 | not portable: the win re-casts `(Actor*)p` in the second block (a parameter re-cast to move a register) |
| u_802BB1F4 FshSveCreateBehaviour | 44 -> 2 | **ported**: `(f32)lbl_804D3988` is a signed int-to-float (`xoris`), no `(u32)` cast; the 2 left are string pool offsets (`+11` vs `+83`) |
| u_800776FC FlickerUpdateAll | 57 -> 0 | **ported, match**: index `lbl_80423870[i].field` everywhere, no entry pointer local |
| u_800265C8 fn_8002756C | 54 -> 8 | partial: radius read through a small inline accessor `ActorRadius(i)` (borderline: invented helper, but a plain field getter); v/m stack slots (12 bytes) still differ, the win's `if (!i) {}` is noise |
| u_80150300 HostTypeTrails | 70 -> 0 | **ported, match**: `for (i = 0; i != 3; i++) { if (s->trail[i] >= 0) { TrailDestroy(s->trail[i]); s->trail[i] = -1; } }` (CW turns the index into the `s += 4` walk) |
| u_80290C58 HostRecoilAction | 67 -> 2 | **ported**: the bounce amount `norm * (c - scale)` is a small inline `RecoilAmount(norm, scale)` (borderline: invented helper); the 2 left are the `lfs`/`lwz` order of `fn_800BB218` arguments |
| u_801BE008 fn_801BE008 | 80 -> 74 | not portable: the win only adds a reused `k = (int)pos[0].z;` temp (reverted) |
| u_80015B64 ViewFrustumClassifyPoints | 48 -> 48 | not portable: the win hoists `p` out of the `while` (changes behaviour) and adds `new_var = 5` noise; assigning `p` after `*out = 0` does not change the hoisted `add` |
| u_80015B64 ModelBoneHitTest | 53 -> 53 | not portable: the win only reorders the nodes/pos calls plus a copy; neither declaration order changes the extra saved register (retail frame 0x50) |
| u_802D3090 fn_802D35B8 | 4 -> 4 | not portable: win is a `new_var = (new_var3 = host)->trail` copy chain; a `t` local before/inside the `if` stays at 4 |
| u_802C01E8 fn_802C2AEC | 45 -> 0 | **ported, match**: `rand` declared `int` (signed `xoris` conversion; the unit declared it `unsigned int`) and `p = &lbl_804D57A0[idx];` before the cursor store. The `rand` fix also took three other functions down (Randomize 106 -> 98, fn_802C24E4 121 -> 119, SpawnEffectParticleTinted 125 -> 123) |
| u_80176044 GunAimStateCheck801778F0 | 65 -> 3 | partial: one test `result == 0xC0BECF7E \|\| Fn800F7DEC(...) == 0x11D2C025` then `field04 = 7`; the 3 left are the `mr r30,r3` position (before vs after the `beq`) |
| u_801A28A4 GeistA28A4DogFetchInit | 68 -> 68 | not portable: retail copies the parameter through r0 (`mr r0,r3; li r3,36; ...; mr r30,r0`); the win is only `& 0xFF`, `u8*` mem does not change it |
| u_800A6F18 FollowGetTargetPos | 51 -> 0 | **ported, match**: `st = (FollowState*)range; if (range == 0 \|\| st->mode == 0) return 0;` |
| u_80290C58 HostTimerCountdownUpdate | 47 -> 10 | partial: `lbl_803C2B38[host->behaviour->state]` (read through the host, as in HostDestroyBehaviour); retail has a duplicated `li r3,0; b` return tail that no form gave |
| u_800776FC FlickerLoad | 59 -> 0 | **ported, match**: the list data is `(u8*)data + 0x10` (header is 0x10 bytes, not `hdr + 16` shorts), the count store has no `(u16)`, `int off; short* hdr; int i;` in that order with `for (i = 0, off = 0; ...; off += 0x90, i++)` |
| u_80022B10 ListAlloc | 66 -> 57 | partial: `(max % 32 != 0) + max / 32`; retail is 4 bytes smaller (the `goto done` search loop shape differs) |
| u_801A28A4 GeistA28A4SlotTargetCheck | 74 -> 0 | **ported, match**: `if (state[0] < 400.0f) return 0;` instead of `!(400.0f <= state[0])` |
| u_802BB1F4 FshSveFollowTargetUpdate | 42 -> 40 | not portable: `mode <= 1` and `else if` do not change the register ranking (self in r31 above bd/target); all 120 orders of the first five locals stay at 37-40 |
| u_8020D47C PossessSelectResetHostValue | 63 -> 13 | partial: `int host = obj->unk38;` read in each block before the query (retail loads it before the String constructor) and the reply word cleared before `unk08`; only the host/q register swap remains |
| u_80202AB8 HostActorTimerDone | 54 -> 52 | not portable: win is an inline accessor for `actor->behaviour` (54 -> 52); the retail frame is 16 bytes larger |
| u_800D32E8 EmitterSubLookup | 49 -> 49 | not portable: retail keeps the fourth argument in its own saved register; the win is an `id = arg` copy chain |
| u_8020D47C PossessableInit | 71 -> 0 | **ported, match**: `if (actor->possess == 0) { alloc } else { info = actor->possess; }` and `extern "C" const float lbl_804D93F0` (the constant is loaded first). The unit total dropped 2091 -> 2020 |
| u_800C5028 fn_800C6C28 | 43 -> 6 | partial: index `lbl_8044FE00[cur]` directly (no slot pointer); left: the `top` argument (`srwi` vs `rlwinm`) and the view/cur register swap |
| u_80022B10 DebugDrawModelBones | 58 -> 58 | not portable: only brace/operand noise in the win; retail keeps a second copy of the position pointer (`mr r31,r28`) |
| u_8009DE94 BoneGetMatrix | 56 -> 56 | not portable: the win is `new_var` temporaries around the FP products (scheduling only) |
| u_802DC82C HostDie | 42 -> 42 | not portable: the win is `& 0xFFFFFFFF` chains; a `bone` local for `BoneWorldMatrix` does not change the position-store schedule |
| u_802A9824 AllyEnterState3 | 48 -> 20 | partial: the target position is copied through `int* tp = t->pos;` (fixes the size, 0x158 -> 0x150); only the a/b register swap (a must be r31) remains, same as AllyEnterFollow |
| u_80140A30 HuntBotUpdate | 43 -> 38 | partial: the `1000.0f * (float)limit` threshold is written in the comparison instead of a local; the stack slots of the message structs still differ |
| u_801F7F48 CrouchUpdateWait | 53 -> 0 | **ported, match**: `if (HasCondition(4) != 0 && (9) == 0 && (10) == 0 && b->timer2 <= 0.0f) { ConditionSetBit(...) } else { ... }` |
| u_801F7F48 CrouchUpdateRun | 51 -> 0 | **ported, match**: same polarity flip (the `fn_801BE5D4(a)` call stays in the positive branch) |
| u_802CBB44 StoneMenTimedStateUpdate | 52 -> 43 | not portable: only an inline accessor for `self->control` helps (52 -> 43), the rest of the win is a `new_var = self` copy chain |
| u_800BAA14 fn_800BC01C | 42 -> 41 | not portable: dropping the `link` local and `int b; int a;` order barely change it (retail is 4 bytes smaller) |
| u_801A28A4 GeistA28A4StateAttach | | not portable (same as DogFetchInit: parameter copied through r0; the win adds a `volatile` index) |

Stopped at row 33 (u_801A28A4 GeistA28A4StateAttach); rows 34 onward (fn_802CEAAC, fn_8017B7A4, BehParamsGhostIdleState, ...) not reached.

Lead review (2026-12-07): the fn_8002756C `ActorRadius` and HostRecoilAction `RecoilAmount` one-use inline helpers were removed (register-only, not plausible); both are back at 54 and 67 diffs.

## Batch 3 porting pass 2 (2026-12-07)

Worker sonnet-4, worktree ds/sonnet-4, list `ds/lead/permbatch3/portlist.tsv` from fn_802CEAAC (row 34) to FSHSVEFollowBegin (row 64). Each port verified with the real build (no function of the unit got worse; no mangled-name renames; no unit fully matched).

| unit / function | diffs before -> after | outcome |
|---|---|---|
| u_802CBB44 fn_802CEAAC | 55 -> 0 | ported, match: scale chosen as if (flag != 0) scaled = value; else scaled = value * fn_802A2080(); loop body is if (fn_802CED5C(...) == 0) { remove } else { it++ } with actor declared first (permuter's identity inline *arg0 not needed) |
| u_80176044 fn_8017B7A4 | 47 -> 47 | not portable: retail keeps points and angleOffsets in two separate base registers (lis/addi twice); the win is only a (i%3)*120 temp; one data object gives one base |
| u_8029E714 EffectListUpdate | 50 -> 6 | partial: test written `rec->time < dt` (retail compares time first) and `int i;` declared first; left: i vs entry-pointer register swap (6 diffs) |
| u_80290C58 HostFollowStateCheck | 44 -> 0 | ported, match: flags&4 test positive first (mode = 2 / else object = host; mode = 1), `behaviour->mode = mode`, `void* object;` declared before behaviour and assigned after the target lookup, mode declared before result (the permuter's &random copy was noise) |
| Shadow2 ShadowTransform | 51 -> 51 | not portable: win is an invented accessor inline (`inline_fn(src)[i]` returning src->t); a float* local gives the same 51 |
| u_801A6094 DogActorChooseFlagSubState | 54 -> 0 | ported, match: the unit's ZoneClassifyDirection prototype returned u8 (extra clrlwi); the real function returns int (as in 4 other units); plus zero-test-first tail `if (MemFlagIsSet(.., 0x10) == 0) return 0;`. Unit 30 -> 31 functions matching |
| u_801A28A4 GeistA28A4FetchRangeUpdate | 67 -> 0 | ported, match: `if (state[0] < 400.0f) return 0;` early return, `OwnerValue(..) > 750.0f`, and the two position vectors are function-scope arrays (`pos`, then `slotPos`) instead of block locals |
| u_80120D98 fn_80122108 | 74 -> 9 | partial: the constant stored to unk28 and unk70 is read once into a local (`f32 base = lbl_804D7810;`, retail uses one register for both stores; size now equal 0x1fc); left: that lfs sits before the fsubs in retail and the id register (r6 vs r7). The permuter's `new_var = obj` / `unk6C = (new_var2 = typeA)` copy chain was noise |
| u_802AE27C BehParamsGhostWatchState | 55 -> 0 | ported, match: positive test first (`HasCondition(9) != 0 && (10) == 0 && (0xb) == 0` -> return 0xb), `unk26c != 0` return 7, `fabs(z) < 1.0f` return 0 then `return beh->state` |
| u_802AE27C BehParamsGhostIdleState | 55 -> 0 | ported, match: same positive-test-first shape as GhostWatchState, `fabs(z) < 1.0f` return 4, else `return beh->state` |
| u_80120D98 HazardCreateSpline | 74 -> 9 | partial: same `f32 base = lbl_804D7810;` shared by the unk28/unk70 stores as in fn_80122108 (size now equal); same left-over (lfs before fsubs, id register); the win's `typeA & 0xFFu` is noise |
| u_800BAA14 NavTargetLinkCost | 76 -> 76 | not portable: the win is three FP temps (`new_var = dx * t` etc.) that only reorder the multiplies; retail frame is 112 vs our 80 and a 4-byte-per-dest scratch layout we cannot reproduce from the win |
| u_800886C8 fn_8008910C | 46 -> 6 | partial: `elapsed = (int)dt` after the early return (frame 32 -> 48 like retail), list head read in the loop init inside the if, `index > -1` test; left: elapsed/offset register swap (r29/r30) |
| u_80080F88 AnimTrackBindResourceSub | 65 -> 65 | not portable: the win only adds a `do { if (..) break; } while (0)` wrapper; separate pointer locals or `header += 4` for the three aligned reads do not move retail's header (r4), the name temp (`lwz r5; mr r28,r5`) or the i/name register order |
| u_80080F88 AnimTrackBindResourceId | 73 -> 73 | not portable: same header-read shape as AnimTrackBindResourceSub (retail header in r4, name via r5 temp); the win is only a do/while(0) wrapper |
| u_801EDE74 PlayerGunZoomActionUpdate | 78 -> 2 | ported (2 left): the fov update is `switch (p->field7e0) { case 0: ...; break; case 3: ...; break; }` (retail's cmpwi 3 / beq / bge / cmpwi 0 shape, case 0 body first); left: `mr r31,r3` vs `li r5,1` order in the prologue |
| u_800BAA14 NavSteerToGraph | 48 -> 48 | not portable: the win only hoists `new_var = owner` before the null test (parameter copy to move a register); retail is 16 bytes larger (0x140 vs 0x130), not explained by the win |
| u_800C5028 fn_800C6AE8 | 71 -> 71 | not portable: the win is a `new_var = (head == -1)` / `new_var2 = slot` copy chain; if/else polarity gives 70; retail keeps the popped slot in r31 straight from the load (looks like an inlined slot-pop helper, which would be a one-use invented inline) |
| u_800A6F18 ActorUpdateBoneBounds | 57 -> 0 | ported, match: `!(v > 100.0f)` test, animation branch first (field +0xf0 read as unsigned, so cmplwi), the frame is the nested `ModelAnimate(..)` argument of fn_8003A1F0 (no `frame` local), and poseMtx declared before attachMtx (the `100.0f + 1` and `new_var` of the win are noise) |
| u_8023824C FollowStateRandUpdate | 79 -> 1 | ported (1 left): case blocks in retail order (0xBAB106C1, 0x30A0D567, 0xACBFC0A8, 0x3529A482, then the 0x64F367A2 random case, then the 0xE92AADB6 `fn_80116E30; return 1` case) and `float unit = (float)rand() / lbl_804D99A8;` as a local; left: the final `srwi` is `rlwinm 27,24,31` (the win's moving fn_80116E30 after the switch changes behaviour, so it was not used) |
| u_8000F2F0 fn_8000F550 | 41 -> 19 | partial: `int v = *ids;` read before `idx` and `v >= 0` test (size now equal); left: callee-saved ranking (retail e r31, ids r30, i r29, n r28); declaration orders of i/e give 16-19 |
| u_800FC2F4 fn_800FDC78 | 61 -> 8 | partial: the unit declared fn_800872BC as (int, const char*) but it is the variadic log function used everywhere else (retail has the `crclr 4*cr1+eq`), prototype fixed to `(int level, const char* format, ...)` and the type test written `>= 0`; left: the string pool offset (+485 vs +582), lwzu base reuse and a `cmplwi` on the type; no other function of the unit changed (17/34 before and after) |
| u_801D9A70 CreatureShootUpdate | 58 -> 28 | partial: `if (c->unk288 != 0) { fn_800BBCA8; unk288 = 0 } else if ...` (retail tests the nonzero case first) and fn_800AA050 declared `float` like the other two units (the unit had `double`, giving lfd instead of lfs); left: c/ai register swap (retail c r31, ai r29); declaration orders of ai/slot do not move it; the win's `new_var = who` alias is noise |
| u_80259AB0 RicoUpdateWatch | 74 -> 44 | partial: `if (d->unk84 > 0.0f) { fn_80162610(.., 1) } else { fn_80162610(.., 0); ConditionUpdateBit(.., 3, 0); unk84 = ...; }` (size now equal 0x278); left: FP/int-to-float scheduling and the `li r3,1` / `li r3,0` tail order |
| u_800C5028 fn_800C69B8 | 72 -> 72 | not portable: the win only adds `(unsigned long)` and a `new_var = callback` copy; head read inside the else, if/else polarity and dropping the isEmpty local give 63-64 but retail is 8 bytes smaller (the same slot-pop shape as fn_800C6AE8, looks like an inlined helper) |
| u_80015B64 ViewOctahedronBounds | 45 -> 45 | not portable: the win is a dead `IVec3 new_var = pts[i];` struct copy used for one of six min/max reads |
| u_8018D2D4 GhostShotDrawAll | 58 -> 58 | not portable: the win wraps the float-to-int casts in an invented `inline_fn(float)` helper (register scheduling only); not attempted further |
| u_80022B10 DebugDrawBoneBox | 73 -> 27 | partial: no `u8* bone` local, the bone pointer parameter is used directly (`fn_800A0100(bonep)`, `*(f32*)((u8*)bonep + 0x24)`); left: load/store scheduling of the eight corner copies (the win's `v[1].z = (v[0].z = p[1].z)` chain is not used) |
| u_802BB1F4 FshSveThrowBegin | 42 -> 42 | not portable: the win is a `new_var2 = 6000.0f` temp for one store and an unused `Actor* new_var`; retail is 4 bytes larger |
| u_8009DE94 fn_8009F190 | 42 -> 42 | not portable: the win stores `angles[1]` a second time after the normal branch (changes the result); retail is 4 bytes smaller (a shared `angles[1] = fn_800A1558(-mtx[1], mtx[0])` tail), neither a >= first form nor > 0xFFF reproduces it |
| u_801AADA8 FSHSVEFollowBegin | 43 -> 43 | not portable: the win is an `Actor* new_var = actor` copy chain inside the call arguments (`fn_800B1ED4(new_var = actor, kind)`) |

Stopped at row 64 (u_801AADA8 FSHSVEFollowBegin); row 65 (CubeTev TevSetupViewMtx) onward not reached.
