// u_80237690.cpp (0x80237690-0x8023824C). Names are descriptive guesses; the code is matched against the
// retail DOL.
//
// Boundaries (2026-11-29, split from Corona): starts after SelfExplodeCreate (the SELF EXPLODE type's
// callbacks run in reverse descriptor order and end with the create function); every function here uses
// the .sbss lbl_804D5470 / .bss lbl_804A24E0 or the jump table 0x803BE1D8; own .sdata2 pool
// 0x804D9968-0x804D9990 (0.0f duplicated).

#include <dolphin/types.h>
