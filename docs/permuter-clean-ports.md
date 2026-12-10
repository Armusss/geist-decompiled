# Permuter clean-win ports (sonnet-3, 2026-12-10)

Ported means the idea of the permuter's minimal diff was applied to current main and the function now matches.

| Unit / function | Result | Notes |
| --- | --- | --- |
| u_800886C8 fn_80088FB0 | ported (committed) | The permuter win only hoists the handler-table cast into a local pointer (`handlers = (ScrollNameHandlerEntry*)lbl_80398468; handlers[source->type].handler`). Matches 100%. |
| u_801EA880 TextSetPosition | not portable | Only matching form recomputes `q = p + 2` a second time before the y store (expression written twice). Natural pointer-advance forms (`p += 2`, `gTextCmdCursor = p + 2`) all leave 8 diffs. |
| u_800D32E8 EmitterDestroyAll | not portable | Win needs a one-use inline `inline_fn(em)->bank` (or a `new_var = em->bank; bank = new_var` copy chain). Declaration reorder and block-scoped `bank` locals do not help (28 diffs). |
| u_8011818C HandleItemDropEvent | not portable | Win needs a comma operator `(0, (float)rand() / 32767.0f)`. A `limit` local or reversed comparison keeps the same register/constant-order diffs. |
| u_801D9A70 CreatureShouldLeave | not portable | Win needs `new_var = c->ai; ai = new_var;` and `fn_800B26B8(new_var2 = c)` copy chains. Declaration/statement reorders leave 8-12 diffs. |
| u_80120D98 HazardSetActive | not portable | Win uses `new_var = &(new_var2 = obj)->id` aliasing; hoisting `end` alone changes allocation but not to the target. |
| u_80150300 HostTypeEnter0B | not portable | The "win" moves `id = OwnerId(a)` inside the if block, which leaves `id` uninitialised on the other path (changes semantics). |
| u_802A9824 AllyEnterFollow | not portable | Needs `new_var2 = (new_var = a)` copy chain. |
| u_8028865C fn_80289CEC | not portable | Needs `new_var = 1` used as `pb[new_var]` plus swapped comparison; gratuitous temp. |
