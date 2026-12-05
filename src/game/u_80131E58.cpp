// u_80131E58.cpp (0x80131E58-0x80132EFC): the "Shotgun" type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345C68 (ghost action header + "Shotgun");
// descriptor lbl_803A0000 whose callbacks are exactly 0x80131E58-0x80132ED8 (reverse order, GunWeaponReset
// last); .sdata2 0x804D79F0-0x804D7A08, .sbss 0x804D4CF8.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int fn_80175EF8();

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// TODO (not drafted yet, 0x28 bytes at 0x80131E58): game logic
extern "C" void fn_80131E58();

// TODO (not drafted yet, 0x384 bytes at 0x80131E80): game logic
extern "C" void fn_80131E80();

// TODO (not drafted yet, 0x168 bytes at 0x80132204): game logic
extern "C" void fn_80132204();

// TODO (not drafted yet, 0x9D4 bytes at 0x8013236C): game logic
extern "C" void fn_8013236C();

// TODO (not drafted yet, 0x40 bytes at 0x80132D40): game logic
extern "C" void fn_80132D40();

// TODO (not drafted yet, 0x158 bytes at 0x80132D80): game logic (string: hotgun)
extern "C" void fn_80132D80();

int GunWeaponReset() {
    fn_80175EF8();
    return 1;
}
