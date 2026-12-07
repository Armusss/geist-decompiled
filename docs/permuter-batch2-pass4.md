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
