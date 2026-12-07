# Batch 2 porting pass 4 (2026-12-07, best > 30)

Worker sonnet-3 (Sonnet), worktree ds/sonnet-3, source `ds/lead/permbatch2/portlist.tsv` rows with best > 30,
top-down. Each port verified with the real build (`tools/matching/fdiff.py`); no renames, no signature changes.
`asm_guard.py` passes, DOL SHA-1 check (`build/GITE01/ok`) passes. No unit became fully matched.

## Ported (match)
- u_8009DE94 fn_800A0094: 25 -> 0 (the three `v` components are read into locals `x`, `y`, `z` first; the rows are `m[0]*x + m[1]*y + m[2]*z`)
- u_800FC2F4 MinigameAddBot: 37 -> 0 (`if (count >= 8) return -1;` first, then the format string in a local `fmt` before the `sprintf`)
- u_802317E4 fn_80233928: 32 -> 0 (`p->life > zero`, the flag-set branch first, `ShardPool* p` declared before `it`)
- u_800A6F18 ConditionUpdateBit: 21 -> 0 (`return 1;` in both paths)
- u_800A6F18 FollowBoneMatrix: 26 -> 0 (`bone != -1` branch first; the `ModelAnimate` call is the third argument of `fn_8003A3F0`, no `frame` local)
- u_801EA880 TextFontInit: 38 -> 0 (the `GXInitTexObj` format parameter is enum-sized `int` in the local extern "C" prototype (the asm has no `clrlwi`); the arena end `tex = (u8*)gTextFont + 0x20120` is computed before the globals and passed to `OSSetArenaLo(tex)`)

## Partial
- u_800C5028 ActorPendingMsgHandler: 22 -> 9 (`if (lbl_804D4894 != 0) { link walk } else { m = 0; }`; the `link`/`target` registers still differ)
- u_800886C8 ClearEntryFlags: 24 -> 10 (no `old` local; `return lbl_804482A0.key;` at the end; register order of entry/-1/base still differs, all declaration orders give 10)
- u_800886C8 FxAdvanceRingRandom: 39 -> 11 (`(float)(int)delta`, retail converts the count as signed; r3/r4 and period/scale registers swapped, declaration orders and `period = delta` do not help)
- u_800886C8 fn_80088FB0: 23 -> 17 (`if (source->prev != -1) { unlink } else { head = next }`; register numbering of index/source still differs)
- u_8000F2F0 TextureLoad: 39 -> 18 (`int v = *ids; int idx = v & 0xFFF;` single read, `v >= 0`; the ids/n/i/e register rotation remains; `for`/`while` forms do not change it)
- u_800776FC LightFxBuild: 8 -> 4 (`int id` instead of `u32 id`; only the schedule of two instructions differs)
- u_800776FC FlickerNotify: 11 -> 4 (message stores in the order b, z, a, data, out; the remaining 4 diffs are the stack frame, retail's frame is 48 bytes against our 32)

## Not portable / no win
- u_800D32E8 EmitterAttach (already 6 from pass 4): the win hoists the `__upper_map` pointer through two `new_var` copies; no natural form found
- u_80022B10 PoolFree: 12 -> 12, retail shares one register for the shifted `1` and the return value; only a dead `new_var = 1` copy chain does that
- u_800886C8 CopyState12Randomize, u_80015B64 ViewFrustumBoxTest, u_800F77F8 fn_800F8A30, u_80068004 ActorRepel, u_801EA880 TextSetOrigin, u_802C01E8 fn_802C2D5C/2E5C, u_8009DE94 NeoAgentFindRecord, Cube fn_80005974, u_800886C8 RunActiveStackEntry, u_8029E714 LevelFileName, u_80068004 PlayerStateValue, u_80068004 fn_8006B360, u_802C30A4 BossEnterDie: stale rows, already 0 on main
- u_802AE27C BehParamsUpdate: already 2 on main, the win only adds `do {} while (0)` and `if (1) {}` noise
- u_800FDDE4 HudNotifyCheck: win packs two results into `int new_var[2]` (an array used as two scalars); not natural, left at 12
- u_80100EB0 SplineAssetResolve: win is `entries[index & 0xFFFFFFFFFFFFFFFFu]`
- AppMain ChunkTableWalk: win is `new_var2[0] = e; new_var2[1] = new_var2[0]` plus `if (!i && !i) {}`
- u_80140A30 HuntBotPick: 23 -> 19 only by writing `dx*dx+dy*dy+dz*dz` twice (once in the compare, once in the assignment); not applied (duplicate expression, no `d` local), the f30/f31 constant/best swap stays
- u_80140A30 HuntBotMsg: win routes the constant 1 through `new_var2`/`new_var` copies of `data`
- u_80022B10 BitsetToIndices, u_800265C8 LightsSort: rejected in pass 4 (not retried)
- u_8028DA1C HostDriveAnimEvent: win is a `new_var = b` copy declared before the switch
- u_80022B10 BitsetAllocIndices: 23 -> 23, all 120 orders of the five locals give 23; the win is a `new_var = i` copy
- u_801FCA4C FearRivetDraw: 7 -> 7, the win is `inline_fn()` plus a dead `(actor && actor) && actor` test; a named inline `(unk14 - unkC4) / 1000.0f` helper compiles identically (constants still load first)
- Turf TurfStartPending: win is the `gTurfLoadedDirty = (off = 0)` chained assignment (rejected pattern)
- u_8009DE94 ActorAim: win stores through an uninitialised `new_var`
- u_8000F2F0 GfxSetTint: 10 -> 10, pointer, reversed and index forms stay at 10-11; the win only reorders the byte stores 0,2,3,1
- u_800D32E8 EmitterResolveHandle: win assigns a dead `em = *out` after the call and leaves `em` uninitialised at the test
- u_80022B10 DistPointLineSq: win is `dir[(char)0]`, `den = b[2]` reuse and `new_var` copies
- u_80125DE4 PickupKeyUpdate: win reads `pos.x` into a `new_var` before the `if`
- u_80153C10 GhostSystemReset: retail stores `[0..14]`, the global, then `[1],[0],[3],[2],...` pairs, then `[15]`; the win only moves one store; no natural order
- u_800886C8 CopyState17Scaled: win is a copy-scheduling mess with `new_var` temporaries
- u_8011818C HandleItemDropEvent (already 10): the win needs an `inline_fn()` for the rand division, plus a dead `short pad` local
- u_8028703C fn_802876F0: 26 -> 25, `while (lbl != 0) { node = lbl; ... }` and `while ((node = lbl) != 0)` both leave the retail loop-top re-test missing
- u_8028703C AramAllocPageBuffer: win declares `short lo`
- u_802154B0 MenuConfirmPageInit, u_8009DE94 Mtx3SetRow: wins are `new_var` copies and `inline_fn(row) & 0xFFFFFFFFu`
- u_8002A274 StreamSlotIdle: 13 -> 11 at best (`else r = false`), still 11 with a different register layout; the win only moves `return r` into the `if`; left unchanged
- u_8009DE94 fn_800A3990: 3 -> 24-37 with a `slot` pointer local (top or inside the condition); left at 3

Stopped at row: u_8009DE94 fn_800A3990 (best 250; the remaining rows from `u_8027D3EC ActorCreateEffects` on, best 250 and above, were not reached).

## Pass 5 (2026-12-07)

Worked down `permbatch2/portlist.tsv` from line 96 (u_8027D3EC ActorCreateEffects). Diff counts are before -> after on this branch.

Ported (0 diffs):
- u_800C5028 fn_800C6D08 36 -> 3 (index the slot array directly); ActorAnimTableSet 26 -> 0 (counted for loop)
- u_8000F2F0 TextureSlotDone 40 -> 0 (`result > 0` first)
- u_80290C58 HostTrackTargetUpdate 27 -> 0 (named weapon pointer, early returns)
- u_8025ECF8 ShellUpdateN 21 -> 0, ShellUpdateK 36 -> 0 (early returns, `!= 0` tests)
- u_8029E714 HostStateEnterF 35 -> 0 (fn_800769A0 prototype fixed to `(void* o, float dt)`, 7 call sites updated; extern "C" name unchanged)
- u_800886C8 CopyState17BindTexture 25 -> 0, CopyState17Randomize 29 -> 0 (struct copy, float rand scale), CopyState17Scaled 17 -> 0
- u_8006C604 PlayerStartGunCharge 33 -> 0, PlayerHandleSoundMsg 32 -> 0 (single-case switch)
- u_800FC2F4 MinigameIsArenaMap 27 -> 0 (switch over the hash constants; fn_800872BC prototype made variadic)
- u_8003CC90 fn_8003D710 30 -> 0, fn_8003D8F4 31 -> 0 (signed index range test)
- u_80068004 fn_800699B8 23 -> 0 (float result, early returns)
- u_801EA880 DebugText 30 -> 0
- Turf TurfGetRegionBounds 21 -> 0 (bounds copied as floats)
- CubeTev TevFreeBuffers 35 -> 0 (frees all 8 buffers; added externs gTevBufB/C/G/H)

Partial:
- u_800C5028 ActorPendingMsgsFlush 27 -> 17 (frame size 48 vs 32 remains)
- u_802AE27C BehParamsInit 32 -> 1 (string-pool relocation only)
- u_8000F2F0 fn_8000F2F0 20 -> 6
- u_801A6094 GeistA7DA0EnterDeathState 36 -> 27
- u_8009DE94 MtxSetEuler 32 -> 27
- u_800886C8 FxDispatchScrollSource 39 -> 27
- u_8006C604 PlayerApplyFrameOffset 23 -> 5
- u_800FC2F4 fn_800FDA10 25 -> 7 (unit total also dropped by about 50)
- u_8003CC90 ModelLoadIds 39 -> 17, ModelFreeIds 38 -> 17, fn_8003D7A0 40 -> 18
- u_8028009C ArtExists 22 -> 18, ArtImage 27 -> 23, fn_802837C4 30 -> 26, Bonus2IsUnlocked 30 -> 26
- Turf TurfSetDef 21 -> 7 (struct copy)
- u_801D9A70 CreatureShouldLeave 24 -> 8, CreatureCanChase 35 -> 16
- u_800776FC LightFxSetFlash 27 -> 23
- u_80112308 GfxLightSlot 37 -> 15 (added `gLightsDisabled` for the sbss word at 0x804D4C80; name inferred)
- u_800F77F8 EffectKindRegister 38 -> 11 (unit-local StrHash inline, same shape as u_800D14A8)

Stale (already 0 or renamed on main): BossEnterDie, PlayerStateValue, fn_8006B360, NeoAgentFindRecord, RunActiveStackEntry, LevelFileName, FshSveUpdatePossession (now FPv), CreatureStartSeek (now FPv)

Not portable:
- ActorCreateEffects: hoisted constant local made it worse (7 -> 12)
- Crc32Compute: win moves `crc = 0xffffffff` after the loop, changes semantics
- HudDrawSlotMessages: re-assigns `zero`
- NeoAgentSaveNotify, Cube fn_80005CEC: copy chains
- fn_8003E0FC: `stride += stride` changes semantics
- TexturePrefetchIds: win leaves `v` uninitialised; natural variant 18 -> 39
- ShellCrabAnimCb: `& 0xFFFF...` u64 cast
- ZoneCastVertical, ZoneCastVerticalColor: win is a `long long` temp; natural variants 10-16
- fn_800A0030 (21 stays), fn_800C6900 (31), fn_800FD998 (23), MinigameSetRule (40), fn_800FC3B8 (29): no natural variant improved
- HostFleeEnterState: win writes `timer` twice
- HazardTargetStartTrack: retail has an extra `bge; b`
- CreatureStartShoot: a local made it 88
- RulesInit: chained assignment
- CrouchUpdate, FearUpdate, fn_80009848, ItemColorApply, FshSveCheckTargetId: `new_var` aliases / dummy locals
- TextSetColor, GeistA28A4StateUpdate (28 -> 40), fn_8003F0D4 (26 -> 27), GunStateStep8017BBBC (33 vs 31), MinigameMsgB (retail frame 32, extra cases): variants worse
- NeoAgentIsCurrent (cntlzw vs branches), WeatherReset (needs a single-anchor static layout), fn_800BF2D0, fn_80034E30, GunTrailEntryInit8017AFA4, u_80176044 GunTrail: no plausible source change

Stopped at row: MinigameSetRule / TurfGetRegionBounds area (rows after TurfGetRegionBounds, starting with CrabRender, HazardCreate, HazardSplineZoneCreate, FollowInit, were not reached).
