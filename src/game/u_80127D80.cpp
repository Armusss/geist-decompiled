// u_80127D80.cpp (0x80127D80-0x801289D0): bot spawn helpers ahead of the FearAIBot engine.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split of the old 0x80127D80-0x80136FE4 file into its retail units): own .data
// 0x8039F6B0-0x8039F788 and .sdata2 1000.0f/int-to-float double at 0x804D78B0 (the next unit repeats the
// double at 0x804D78C8). BotQuerySet stays here with its only caller fn_80128310. fn_80127274 in u_80125DE4
// shares lbl_8039F6B0, lbl_804D2E38 and the .sdata2 pool that starts at 0x804D78A8 and calls fn_80127D80, so the
// retail unit probably starts at 0x80127274 (not moved: needs a decision).

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4

// TODO (not drafted yet, 0x590 bytes at 0x80127D80): game logic
extern "C" void fn_80127D80();

// TODO (not drafted yet, 0x620 bytes at 0x80128310): game logic
extern "C" void fn_80128310();

int BotQuerySet(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    return SendMsg(target, 0x41D, &m);
}
