# Permuter batch 5, list B (2026-12-09)

Worker sonnet-3 (Sonnet), worktree ds/sonnet-3, `ds/lead/permbatch5/portB.tsv` rows 1-24 (all reached) plus the
MirrorObjRegister flip check. Diffs are before -> after from `tools/matching/fdiff.py`. No renames, no signature
changes, no placeholder-symbol renames, no unit fully matched.

Ported:
- u_802C01E8 fn_802C28EC 11 -> 0: `p = &lbl_804D57A0[idx];` taken before the ring index store `lbl_804D57A4 = (idx + 1) % 32;`
  (plain statement order). The same reorder in the two siblings fn_802C24E4 and SpawnEffectParticleTinted took them 39 -> 28.
- u_802154B0 MenuCursorNext 7 -> 0, MenuCursorPrev 8 -> 0: plain indexed loops (`page->items[i]->canFocus()`), no `MenuItem** p` walker.
- u_801A6094 GeistA28A4Message 9 -> 2: `int anim = actor->anim;` read before the `id != -1` test. The 2 left are `addi r0` vs `addi r5` for the
  first switch constant (register only).

Not portable / no win:
- u_801AADA8 FSHSVEFollowSelectTarget (2): win is `new_var2 = actor` copy chain plus `& 0xFFFFFFFFu` and `(double)1` noise.
- u_8025ECF8 ShellLeaveE (2): win is `r && r` noise; a `ShellBeh* b` local gives the same 2 (retail loads the behaviour into r5, ours r3).
- u_8025ECF8 ShellLeaveD (4), ShellLeaveA (3): win is new_var copy chains and `(long long)` casts; a result local after the call changes nothing (retail schedules the epilogue lwz before the cntlzw).
- u_8020D47C PossessSelectResetHostValue (13): win is an invented `inline_fn(obj)` accessor; dropping the host locals gives 56.
- u_801EDE74 PlayerGunZoomAnimUpdate (3), PlayerGunZoomActionUpdate (2): win re-casts `(PlayerObj*)pv` at every use instead of the typed local (register-only; rejected pattern).
- u_801B47CC AiState801B4C8C (4): win re-reads `t = a->target` inside the if; written both ways it does not change the r29/r30 pair.
- u_802BB1F4 FshSvePrepareFollow (4), FshSveFollowBegin (3/5): one store through the re-cast `selfArg` (already rejected by lead).
- u_801D9A70 CreatureShouldLeave (8), u_802A9824 AllyEnterFollow (15), AllyEnterState3 (20): `new_var2 = (new_var = a)` copy chains / `long long` temp to move the actor register.
- u_8029E714 EffectListUpdate (6): win keeps `i` in a `new_var2[2]` array; `int i` declared inside the block gives 15.
- u_801EA880 TextSetPosition (8): win recomputes `q = p + 2` a second time; `r = p + 4` gives 8.
- u_8029E714 HostReset (2), u_802D8C7C FollowStateEnterClear (2): retail does `li r4,4` before `addi r3,r31,624`; win is constant temporaries and `if (1)` noise.
- u_8027D3EC WhiteOutShutdown (16): win adds a dead `obj = lbl_804D559C;` load; ActorCreateEffects (7): the f14/f18 swap in the win only changes which float register is loaded first and stays at 7.
- u_801A6094 GeistA9484EnterState8 (5): win re-casts `(Actor*)p` in the second block.
- u_801A0F2C MirrorObjRegister (11, not in list B, checked for the flip): the win's only effect is `(long long)` and `& 0xFFFFFFFFFFFFFFFFu` index noise; a `id` local (98), `i` at function scope or before/after `place` (11) do not swap the actor/objId registers (retail actor r30, objId r29). Unit stays 22/23.
