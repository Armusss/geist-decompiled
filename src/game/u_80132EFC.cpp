// u_80132EFC.cpp (0x80132EFC-0x80133574): the "Timed Powerup" types.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345CB8 (ghost action header +
// "Timed Powerup"); descriptors lbl_803A0030 and lbl_803A0060 whose callbacks are exactly 0x80132EFC-0x801334E4;
// .sdata2 0x804D7A08-0x804D7A20.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// TODO (not drafted yet, 0xC0 bytes at 0x80132EFC): game logic
extern "C" void fn_80132EFC();

int GunMaxRange() {
    return 1000;
}

// TODO (not drafted yet, 0xDC bytes at 0x80132FC4): game logic
extern "C" void fn_80132FC4();

// TODO (not drafted yet, 0x444 bytes at 0x801330A0): game logic
extern "C" void fn_801330A0();

// TODO (not drafted yet, 0x90 bytes at 0x801334E4): game logic
extern "C" void fn_801334E4();
