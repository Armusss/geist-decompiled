// u_802CED5C.cpp (0x802CED5C-0x802D1D7C). Names are descriptive guesses; the code is matched against the
// retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x802CED5C-0x802D439C unit, which held seven files):
//   own .rodata pool 0x8034C118 (the sActionNames header strings, "Blur", "finalboss_ringhit"); own .sdata2
//   pool 0x804DB010-0x804DB070. It ends with the weak ScreenEffectBuffer template methods (vtable
//   lbl_803C52E8, 0x802D1C24-0x802D1D7C); fn_802D1D7C reads lbl_804D3CD4 with the next file's handler.

#include <dolphin/types.h>
