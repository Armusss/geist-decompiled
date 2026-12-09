# Permuter batch 5, list A (sonnet-4, 2026-12-09)

Worker sonnet-4, `ds/lead/permbatch5/portA.tsv`, all 25 rows examined top-down. Diffs are before -> after from `tools/matching/fdiff.py`.
No renames, no symbol renames, no unit fully matched.

Ported:
- u_800886C8 FxAdvanceRingRandom 11 -> 0 (no `step`/`period`/`scale` locals; `fn_802A2080()` inline in the expression, `ring[1]`/`ring[4]` indexed directly)
- u_800A6F18 ZoneCastVertical 10 -> 7, ZoneCastVerticalColor 10 -> 7 (segment stores in order start[1], start[2], start[0], end[0..2]; brute force over all 720 store orders, 7 is the best; the win's `long long` temp was not needed)
- u_800C5028 ActorPendingMsgHandler 9 -> 8 (locals declared target, arg0, arg1 in message order; left: link/arg1 register swap)

Not portable / no win:
- u_800886C8 fn_80088FB0 17: win is `new_var = 1` used as `-new_var` plus a pointer copy
- u_80140A30 HuntBotPickable 10: win is a `u32 new_var2[2]` array used as two scalars
- u_80150300 HostTypeEnter0B 15: win only makes `id` an `unsigned long long`; retail ranks `a` above `id` (r31/r30), declaration orders do not move it
- u_800D32E8 EmitterDestroyAll 17: win is an invented `inline_fn(em)` returning `em->bank` (inline temp ranking); all 24 declaration orders give 17-32
- u_801A0F2C MirrorObjRegister 11: `(long long)` index cast and `& 0xFFFF...` chains
- u_800886C8 fn_8008910C 6: win wraps `(int)dt` in an invented inline; declaration order unchanged
- u_8006C604 Fn8006CE5C 7: win adds `new_var2 = p + 0x80C` pointer temps
- Msx fn_8016E910 7: `value++; value--` and `& 0xFFFF...` noise
- u_80120D98 HazardMove 7, HazardSetActive 7: invented `inline_fn` iterator wrappers
- Cube fn_8000D054 8, fn_800092CC 20, fn_800097F0 20, FatalError 9, fn_80008BC8 9: `new_var++/--` string-pool noise, `(c && c)` tests (retail uses one pool base register)
- u_80022B10 BitsetToIndices 16: `new_var2[2]` array copy (rejected before)
- u_80100EB0 SplineSlotAlloc 5: `(x && x) && x` noise
- u_8006C604 PlayerApplyFrameOffset 5: win drops the `p` local and wraps PlayerInHost in an invented inline; no-`host` and declaration-order variants give 5-8
- u_8000F2F0 fn_8000F2F0 6: win re-assigns `s = lbl_804D4138` inside the loop; five declaration/loop forms give 6-10
- u_800F77F8 EffectTablesLoad 9: win is cast noise; all 720 orders of the six outer locals stay at 9
- u_800886C8 FxAdvanceRingRandom: see ported

Rows not reached: none.
