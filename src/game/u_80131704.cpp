// u_80131704.cpp (0x80131704-0x80131E58): the "ShotgunShell" type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345C10 (ghost action header +
// "ShotgunShell"); descriptor lbl_8039FFD0 (callbacks FoeNoMsgResult, FoeSpawnMsg in reverse order; fn_80131798
// creates the type); .sdata2 0x804D79C0-0x804D79F0, .sdata 0x804D2E60-0x804D2E68.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" void fn_80131798(u32 a, int b, int* c, int d);
int Fn80175D60(u32 a);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

int FoeNoMsgResult() {
    return 0x3DA260F7;
}

int FoeSpawnMsg(int* p, int msg, u32 param, int* extra) {
    int v = Fn80175D60(param);
    switch (msg) {
    case 0x14967:
        fn_80131798(param, v, extra, *p);
        return 1;
    }
    return 0;
}

// TODO (not drafted yet, 0x6C0 bytes at 0x80131798): game logic (string: ShotgunShell)
