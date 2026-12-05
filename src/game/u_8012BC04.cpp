// u_8012BC04.cpp (0x8012BC04-0x8012C5A0): the first "Proximity Mine" type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345B60 (ghost action header +
// "Proximity Mine"); descriptor lbl_8039FED0 whose callbacks are exactly 0x8012BC04-0x8012C424 in reverse
// descriptor order (AiNoOp first, fn_8012C424 last); .sdata2 0x804D78E8-0x804D7900, .sdata 0x804D2E48-0x804D2E58,
// .sbss 0x804D4CE8-0x804D4CF0.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

void VFree(void* p);
extern "C" void fn_800F86A0(int h);
extern "C" int fn_800F7D28(int a, int b);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

void AiNoOp() {
}

// TODO (not drafted yet, 0x1B8 bytes at 0x8012BC08): game logic
extern "C" void fn_8012BC08();

struct AiGunInfo {
    int unk0;
    int unk4;
    int unk8;
};

struct AiGunData {
    int mode;        // 0x00
    int unk4;
    int unk8;
    int unkC;        // 0x0C
    u8 pad10[0x20 - 0x10];
    AiGunInfo* info; // 0x20
    int unk24;
};

struct AiGunOwner {
    u8 pad00[8];
    int unk8;        // 0x08
    AiGunData* data; // 0x0C
};

int AiActionResult(AiGunOwner* owner, int action) {
    AiGunData* d = owner->data;
    AiGunInfo* g = d->info;
    int r;
    switch (action) {
    case 0xF829DB93:
    case 0x42E50A3D:
        return 0x4A3E183;
    case 0x96224FCC:
    case 0x20EE36:
        r = fn_800F7D28(d->unkC, g->unk4);
        if (r != 0) {
            return 0x4A3E183;
        }
        r = fn_800F7D28(owner->unk8, g->unk4);
        if (r != 0) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x0D19E338:
        if (d->mode == 1) {
            return 0x4A3E183;
        }
        return 0x3DA260F7;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        r = fn_800F7D28(d->unkC, g->unk4);
        if (g->unk8 == r) {
            return 0x4848CA1E;
        }
        r = fn_800F7D28(owner->unk8, g->unk4);
        if (r != 0) {
            return 0x4A3E183;
        }
        return 0x11D2C025;
    }
    return 0x3DA260F7;
}

// TODO (not drafted yet, 0x4A0 bytes at 0x8012BF4C): game logic
extern "C" void fn_8012BF4C();

struct MineBlock {
    u8 pad00[0xC];
    int handle;      // 0x0C
};

struct MineOwner {
    u8 pad00[0xC];
    MineBlock* block; // 0x0C
};

void MineBlockFree(MineOwner* o) {
    MineBlock* b = o->block;
    fn_800F86A0(b->handle);
    VFree(b);
}

// TODO (not drafted yet, 0x17C bytes at 0x8012C424): game logic (string: Proximity Mine)
extern "C" void fn_8012C424();
