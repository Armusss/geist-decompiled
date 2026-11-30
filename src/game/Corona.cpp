// Corona.cpp (0x80234AD8-0x80235388): corona (light flare) sprites drawn through a second GX FIFO thread.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x80234AD8-0x8023824C unit):
//   own .rodata pool "Out of coronas\n", "Corona.cpp" (0x8034A030); own .sdata2 pool 0x804D98F0-0x804D9920;
//   own .data 0x803BDA78/0x803BDA8C, .bss 0x8049F460/0x804A0180, .sbss 0x804D5450-0x804D546C.
//   The next file (0x80235388) reads none of these and shares lbl_803BDAA0 with the player-state code.

#include <dolphin/types.h>
