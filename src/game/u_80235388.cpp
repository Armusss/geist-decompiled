// u_80235388.cpp (0x80235388-0x80237268): player state functions (enter/update/exit per mode) and their
// type callbacks and asset loads. Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from Corona): every function reads the state table lbl_803BDAA0 or the
// player-state API, none reads the Corona pools; own .sdata2 pool 0x804D9920-0x804D9938 (its 0.0f duplicates
// the Corona copy at 0x804D98F0 and the SELF EXPLODE copy at 0x804D9944); .bss lbl_804A24A0.

#include <dolphin/types.h>
