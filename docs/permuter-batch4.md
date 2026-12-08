# Permuter batch 4

## Porting pass 1 (2026-12-08)

Worker sonnet-4 (Sonnet), worktree ds/sonnet-4, rows 1-34 of `ds/lead/permbatch4/portlist.tsv`, top-down.
Diffs are before -> after from `tools/matching/fdiff.py`. No renames, no signature changes, no unit fully matched.

Ported (0 diffs):
- u_801A6094 GeistA85BCEnterState17 96 -> 0, GeistA8940EnterState15 96 -> 0 (`int pick = rand() % count;` named local before the call)
- u_801A6094 GeistA8AE0EnterState14 105 -> 0 (after the pick local: `state != 0x16` branch first)
- u_802AE27C BehParamsGhostTurnState 169 -> 0 (`turn.z > 0.0f` first, variant 0 block first)
- u_80150300 HostTypeInit 150 -> 0 (`f904 > 0.0f` branch first)
- u_800776FC LightFxLoad 84 -> 0 (header words through `lbl_804D4560->field`, loop fields as `lbl_804D4564[i].field`, no `d` pointer)

Ported (partial):
- u_8006C604 PlayerGunFxUpdate 150 -> 2 (in-host branch first, `value > target`; 2 left: fmr/mr prologue order)
- u_8024E5D0 HostBehaviourCreate 83 -> 4 (`float zero` local for the four constant stores; 4 left are string pool offsets)
- u_8023FA5C HydraSetupBehaviour 136 -> 20 (same float local; rest string pool offsets and two lfs)
- u_8023FA5C HydraGetHitNextState 81 -> 30 (single scratch int for rand result and anim handle)
- u_8023FA5C HydraEnterBehaviourState3 127 -> 62 (no `value` local, `mPad22 <= 0`; retail still 4 bytes smaller)
- u_801A6094 GeistA8370EnterState18 106 -> 38 (trail test first, `ai` declared before `anim`; actor/anim register swap remains)
- u_802C01E8 fn_802C28EC 120 -> 11, SpawnEffectParticleTinted 125 -> 39 (123 on main), fn_802C24E4 121 -> 39 (119 on main): `s16 handle = lbl_803C4D00[n].handle;` read early into a local, `vec` declared before `pos`
- CubeTev fn_801060C4 104 -> 99 (`GXSetTevColor(.., *color)`, dead copy `c` removed; texobj base addi still differs)
- u_800265C8 ModInfoLoad 95 -> 91 (header pointer from `p`)
- u_8028865C fn_80289CEC 112 -> 108 (declaration order basis, boneMtx, neg; retail keeps `pb` in memory, no natural form)

Not portable:
- u_8018FAE8 GhostHintDebugDraw: win wraps StrFindKeySkip in an invented inline_fn
- u_800D14A8 ZoneLineFilter: win is comma-expression and `if (1) {}` noise
- u_8003CC90 ModelTableInit: win moves `c += 8` out of the loop (changes behaviour)
- u_80248FC8 CordPlayAnim: win routes zero through `new_var` plus a do/while wrapper
- u_801A28A4 FetchSlotRangeCheck, FollowSlotRangeCheck, FollowOffsetStateUpdate: win reuses `updated`/`pending` as an actor copy or flag (copy hack; flag reuse gave 103 unchanged)
- u_8025ECF8 ShellEnterBoneSnapMsg 81: reusing `p` for the delta gives 49 but the size is then 12 bytes under retail; split copy form and all 120 declaration orders do not reach retail
- u_8028009C ExtrasMenuUpdate: win is `old = PadPressed(..) == 1` noise
- u_8024E5D0 HostBehaviourEnterIdleState: win stores the pick in `same`; a named `pick` local changes nothing (120)
- u_80080F88 AnimTrackBindResource: win drops the `i == count` condition
- u_800FDDE4 HudMsgQuery: win moves a store into the loop (behaviour change)
- u_801A6094 GeistA7F94EnterFleeState: win is `fn_80090974((new_var = actor)->zone, .., new_var, ..)` copy chain
- u_80022B10 BitsetNandClear: win only adds a dead `b[i] = bv` store and re-reads

Stopped at row: 34 (u_802C01E8 PossessedStatusInitState); row 32 GhostHintDrawText (u_8018FAE8) not attempted; rows 34 onward not reached.
