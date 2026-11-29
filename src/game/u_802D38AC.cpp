// u_802D38AC.cpp (0x802D38AC-0x802D439C): behaviour with state callbacks (lbl_803C5408); a twin of ThermoBeh.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): the state table lbl_803C5408 points at 0x802D38AC-0x802D3A10
// only and is read only by 0x802D3A58/0x802D4178/0x802D4288; own .sdata2 0x804DB0E8-0x804DB0F8 (0.0f duplicated).

#include <dolphin/types.h>
