// u_802D221C.cpp (0x802D221C-0x802D2448): the "Damage Area" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .rodata pool 0x8034C178 (sActionNames header strings +
// "Damage Area"), own .sdata2 50.0f at 0x804DB0A0 (padded: the pool ends there), descriptor lbl_803C5350
// whose callbacks are exactly 0x802D221C/0x802D2220/0x802D222C (reverse descriptor order, as in every effect file).

#include <dolphin/types.h>
