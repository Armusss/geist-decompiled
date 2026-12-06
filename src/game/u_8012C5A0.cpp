// u_8012C5A0.cpp (0x8012C5A0-0x8012E648): the second "Proximity Mine" type and the mine slot table.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345BB8 (ghost action header +
// "Proximity Mine"); .data 0x8039FF00 (mine slots) + descriptor lbl_8039FF60 (callbacks MineSlotsRelease ..
// fn_8012D2A8); .sdata2 0x804D7900-0x804D7948 (repeats 0.0f/1000.0f of the previous unit), .sdata 0x804D2E58.
// Ends after MineSlotsNotifyEither: fn_8012E648 is only called from the next unit's fn_8012F350.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" int fn_800C8198();
extern "C" void* fn_800C7E80(void* desc);
extern "C" void fn_8016D68C(void* out, void* in);
extern "C" u32 fn_8012E11C(void* pos, void* rot, void* shot, int owner, int unk58, int handle, int a, int b, float f, int c);
void ActorRender(struct Actor* a);
void ActorPlayAnim(int handle, unsigned long anim, int arg);

// Animation set of a character type (three words used here).
struct AiAnimSet {
    u8 pad00[0x14];
    int a14;         // 0x14
    int a18;         // 0x18
    int a1C;         // 0x1C
};

// The actor a character is currently targeting / carried by.
struct AiTarget {
    u8 pad00[0x38];
    u32 handle;      // 0x38: type in the top byte
    u8 pad3C[0x270 - 0x3C];
    u8 conditions[4]; // 0x270
};

// Current / next state of a character (a Player-style state record).
struct AiStateRec {
    int cur;         // 0x00
    int next;        // 0x04
    int unk8;        // 0x08
    int unkC;        // 0x0C
};

// Enemy character actor (descriptive guess; only the fields used in this file).
struct Actor {
    u8 pad00[0x24];
    int px;          // 0x24
    int py;          // 0x28
    int pz;          // 0x2C
    int (*handler)(int msg, void* data);  // 0x30
    u8 pad34[4];
    int handle;      // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;       // 0x50
    u8 pad54[0x58 - 0x54];
    int model;       // 0x58
    u8 pad5C[0x78 - 0x5C];
    int hold;        // 0x78
    int unk7C;       // 0x7C
    void* def80;     // 0x80
    void* info84;    // 0x84
    void* type88;    // 0x88
    void* cb8C;      // 0x8C
    u8 pad90[0x98 - 0x90];
    int anim98;      // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int animFlagA4;  // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int animC4;      // 0xC4
    u8 padC8[0xE4 - 0xC8];
    void* cbE4;      // 0xE4
    u8 padE8[0xF0 - 0xE8];
    int animF0;      // 0xF0
    u8 padF4[0xFC - 0xF4];
    int animFlagFC;  // 0xFC
    u8 pad100[0x11C - 0x100];
    int anim11C;     // 0x11C
    u8 pad120[0x2F4 - 0x120];
    u8 sub2F4[0x20]; // 0x2F4
    int unk314;      // 0x314
    int unk318;      // 0x318
    u8 pad31C[4];
    u32 flags320;    // 0x320
    u8 pad324[4];
    int unk328;      // 0x328
    u8 pad32C[0x38C - 0x32C];
    float f38C;      // 0x38C
    float f390;      // 0x390
    float f394;      // 0x394
    float f398;      // 0x398
    u8 pad39C[0x638 - 0x39C];
    int unk638;      // 0x638
    u8 pad63C[0x678 - 0x63C];
    u32 flags678;    // 0x678
    u8 pad67C[0x73C - 0x67C];
    int variant;     // 0x73C
    u8 pad740[0x7A4 - 0x740];
    AiStateRec state;   // 0x7A4
    u32 flags7B4;    // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int unk7D0;      // 0x7D0
    int unk7D4;      // 0x7D4
    float unk7D8;    // 0x7D8
    u8 pad7DC[0x14FC - 0x7DC];
    float unk14FC;   // 0x14FC
    u8 pad1500[0x1D04 - 0x1500];
    u8 unk1D04[0x26B0 - 0x1D04];
    int unk26B0;     // 0x26B0
    u8 pad26B4[0x26C4 - 0x26B4];
    AiAnimSet* set[7]; // 0x26C4
    u8 sub26E0[4];   // 0x26E0
    Actor* host;   // 0x26E4
    AiTarget* target; // 0x26E8
    u8 pad26EC[0x279C - 0x26EC];
    int unk279C;     // 0x279C
};

// Proximity mine slots (24 pointers at 0x8039FF00, in-use bits at 0x804D2E58).
struct MineSlot {
    int state;       // 0x00
    int handle;      // 0x04
    u32 f08;         // 0x08
    int f0C;         // 0x0C
    u32 f10;         // 0x10
    int f14;         // 0x14
    int f18;         // 0x18
    float f1C;       // 0x1C
    u8 pad20[8];
    int f28;         // 0x28
    u8 flag2C80 : 1; // 0x2C top bit
    u8 flag2C40 : 1;
    u8 flags2C20 : 1;
    u8 mode : 2;
    u8 flags2C : 3;
    u8 pad2D[7];
    float f34;       // 0x34
    Vec3 pos38;      // 0x38
};
struct MineMsg {
    u32 size;
    int on;
    int target;
    u32 event;
};
extern MineSlot* gMineSlots[24];
extern u32 lbl_804D2E58;
inline int MineSlotUsed(int i) {
    return (1 << (i & 0x1F)) & (&lbl_804D2E58)[i / 32];
}
void VFree(void* p);
void ListRemoveFree(void* a, void** list, u32* bits, int n);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

void MineSlotsFree() {
    for (int i = 0; i < 24; i++) {
        if (gMineSlots[i] != 0) {
            VFree(gMineSlots[i]);
        }
        gMineSlots[i] = 0;
    }
    lbl_804D2E58 = 0;
}

void MineSlotsClear() {
    for (int i = 0; i < 24; i++) {
        gMineSlots[i] = 0;
    }
    lbl_804D2E58 = 0;
}

void MineSetStateByOwner(int owner, int value) {
    for (int i = 0; i < 24; i++) {
        if (MineSlotUsed(i)) {
            MineSlot* m = gMineSlots[i];
            if (m != 0) {
                if (m->f18 == owner) {
                    m->state = value;
                }
            }
        }
    }
}

// Spawn description passed to fn_800C7E80 (0x38 bytes).
struct MineSpawnDesc {
    float pos[3];    // 0x00
    u8 rot[0xC];     // 0x0C
    int unk18;
    int def;         // 0x1C
    u32 kind;        // 0x20
    int unk24;
    int unk28;       // 0x28
    int unk2C[3];
};

// The shot the mine was fired with (fields used here).
struct MineSpawnShot {
    u8 pad00[0x3C];
    u8 sub3C[0x1C];  // 0x3C
    int unk58;       // 0x58
};

extern u8 lbl_8039FF60[];  // the mine type descriptor (0x30 bytes)

// Place a mine actor: when the slot table is full, the oldest armed mine is told to go off first.
extern "C" int fn_8012C7B4(int def, float* pos, void* rot, int owner, float f, int a, int b, int c, MineSpawnShot* shot) {
    MineSpawnDesc desc;
    Actor* actor;
    u32 slot;

    memset(&desc, 0, 0x38);
    desc.def = def;
    desc.kind = 0x5FC4CF74;
    desc.unk28 = -1;
    desc.pos[0] = pos[0];
    desc.pos[1] = pos[1];
    desc.pos[2] = pos[2];
    fn_8016D68C(desc.rot, rot);
    if (fn_800C8198() == 0) {
        int best = 0;
        int i = 1;
        MineSlot** p = &gMineSlots[1];

        for (; i < 24; p++, i++) {
            MineSlot* m = *p;
            if (m != 0 && m->f1C != 0.0f) {
                MineSlot* cur = gMineSlots[best];
                if (cur == 0 || m->f1C < cur->f1C) {
                    best = i;
                }
            }
        }
        MineMsg msg;
        msg.target = gMineSlots[best]->handle;
        msg.event = 0x505DC9AA;
        SendMsg(msg.target, 0xC14, &msg);
    }
    actor = (Actor*)fn_800C7E80(&desc);
    if (actor == 0) {
        return 0;
    }
    slot = fn_8012E11C(pos, rot, shot->sub3C, owner, shot->unk58, actor->handle, a, b, f, c);
    if (slot == 0) {
        ActorRender(actor);
        return 0;
    }
    actor->animFlagA4 = slot;
    actor->type88 = lbl_8039FF60;
    return 1;
}

void MineSlotsNotify(int owner) {
    for (int i = 0; i < 24; i++) {
        MineSlot* m = gMineSlots[i];
        if (m != 0) {
            m->flag2C80 = 0;
            if (MineSlotUsed(i) && m->f14 == owner) {
                MineMsg msg;
                msg.target = m->handle;
                msg.event = 0x3700759A;
                SendMsg(msg.target, 0xC14, &msg);
            }
        }
    }
}

void MineSlotsRelease(Actor* a) {
    ListRemoveFree((void*)a->animFlagA4, (void**)gMineSlots, &lbl_804D2E58, 24);
}

struct MineInfo {
    u8 pad00[0x30];
    float range;     // 0x30
    float radius;    // 0x34
};

void MtxSetEuler(Mtx34* m, Vec3* rot);
extern "C" void fn_800A025C(Vec3* out, void* m, int row);
int ActorInitBase(Actor* a);

int MineActorInit(Actor* a) {
    if (a->info84 != 0) {
        Mtx34 m;
        Vec3 dir;
        MineSlot* slot;

        MtxSetEuler(&m, (Vec3*)((char*)a->def80 + 0xC));
        fn_800A025C(&dir, &m, 2);
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        MineInfo* info = (MineInfo*)a->info84;
        slot = (MineSlot*)fn_8012E11C(a->def80, (char*)a->def80 + 0xC, &dir, 0, 0, a->handle, (int)info->range,
                                      (int)(0.3f * info->radius), 0.0f, (int)info->radius);
        if (slot != 0) {
            slot->mode = 2;
            a->animFlagA4 = (int)slot;
            return ActorInitBase(a);
        }
    }
    return 0;
}

// TODO (not drafted yet, 0x748 bytes at 0x8012CB60): game logic
extern "C" void fn_8012CB60();

// TODO (not drafted yet, 0x598 bytes at 0x8012D2A8): game logic
extern "C" void fn_8012D2A8();

void MineSetFlagByOwner(int owner, int on) {
    for (int i = 0; i < 24; i++) {
        MineSlot* m = gMineSlots[i];
        if (m != 0) {
            m->flag2C80 = on;
            if (MineSlotUsed(i) && (m->f18 == owner || owner == -1)) {
                MineMsg msg;
                msg.target = m->handle;
                msg.event = 0x3700759A;
                SendMsg(msg.target, 0xC14, &msg);
            }
        }
    }
}

void HazardCreateSpline(Actor* actor, int type, Vec3* pos, int id, float f1, float f2, float f3, float f4, float f5,
                        float f6, float f7);
extern "C" void fn_80158C3C(Vec3* pos, u32 hash, int a, int b, int c, int d, int e);
extern "C" int fn_800F7C64(int emitter, u32 hash);
extern "C" int fn_800FC3B8(int a);

inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

// Message 0x415 payload (0x40 bytes, as in Foam/Fuel SpawnMsg and LaserScope LinkMsg): owner -1 detaches.
struct Msg415 {
    int unk0;
    int owner;       // 0x04
    int asset;       // 0x08
    int unkC;
    float rot[9];    // 0x10
    Vec3 pos;        // 0x34
};

// A mine goes off: the blast spline, the sound/effect, then the mine actor is removed.
void MineDetonate(void* p) {
    Actor* a = (Actor*)p;
    Msg415 m;
    Msg400 q;
    MineSlot* slot = (MineSlot*)a->animFlagA4;
    float range = 8700.0f;

    if (slot->flags2C20) {
        if (((slot->state >> 24) & 0xFF) == 2) {
            int r;

            SendMsg(slot->state, 0x400, &q);
            Query(&r, ((Actor*)q.actor)->handle, 0x41E, 0x2DA8293C);
            if (fn_800F7C64(r, 0x20A5AA68) > 0 || fn_800FC3B8(0x12) != 0) {
                range *= 1.5f;
            }
        }
        HazardCreateSpline(0, slot->state, &slot->pos38, 0xB9FC42F5, (float)slot->f28, (float)slot->f28, range, 0.0f,
                           0.75f, 0.4f, 750.0f);
        fn_80158C3C(&slot->pos38, 0x3BB8992E, -1, -1, -1, -1, -1);
        slot->f34 = -1.0f;
        slot->f08 = -1;
        m.owner = -1;
        SendMsg(a->handle, 0x415, &m);
        ActorPlayAnim(a->handle, 0xFD3666FF, a->handle);
        ActorRender(a);
    }
}

int MineHitFilter(u32* ignore, u32 target);
int OwnerIsFollowing(void* owner);
extern "C" int fn_80116E08(void* owner);
extern "C" int fn_8001F928(Actor* from, void* seg, int mask, int (*filter)(u32*, u32), void* ignore);
int PlayerInHost(Actor* player);

struct MineSeg {
    int a[3];
    int b[3];
};

// A character walked into a mine: arm it and play the reaction on the character if nothing blocks the line.
int MineActorTouch(Actor* self, void* p) {
    Actor* other = (Actor*)p;
    MineSlot* slot = (MineSlot*)other->animFlagA4;
    Msg400 q;
    MineSeg seg;

    q.actor = (::Actor*)self;
    q.ownerId = -1;
    self->handler(0x400, &q);
    if (q.state == 0) {
        return 0;
    }
    switch ((u32)q.ownerId >> 24) {
    case 2:
        if (!PlayerInHost(self)) {
            return 0;
        }
        break;
    case 0x13:
        if (OwnerIsFollowing(self) && !fn_80116E08(self)) {
            return 0;
        }
        break;
    default:
        return 0;
    }
    if (self->handle == slot->f0C) {
        return 0;
    }
    seg.a[0] = self->px;
    seg.a[1] = self->py;
    seg.a[2] = self->pz;
    seg.b[0] = other->px;
    seg.b[1] = other->py;
    seg.b[2] = other->pz;
    if (!fn_8001F928(other, &seg, 0x12002000, MineHitFilter, self)) {
        slot->flag2C80 = 1;
        slot->flag2C40 = 1;
        ActorPlayAnim(other->handle, 0x8B3F9DCA, self->handle);
    }
    return 1;
}

// TODO (not drafted yet, 0x48C bytes at 0x8012DC68): game logic
extern "C" void fn_8012DC68();

int MineHitFilter(u32* ignore, u32 target) {
    u32 x = *ignore;
    if (x != 0) {
        return x != target;
    }
    return 1;
}

// TODO (not drafted yet, 0x3F8 bytes at 0x8012E11C): game logic (declared above)

void MineSlotsNotifyTarget(u32 target) {
    for (int i = 0; i < 24; i++) {
        MineSlot* m = gMineSlots[i];
        if (m != 0 && target == m->f10) {
            MineMsg msg;
            msg.target = m->handle;
            msg.event = 0x3700759A;
            SendMsg(msg.target, 0xC14, &msg);
        }
    }
}

void MineSlotsNotifyEither(u32 target) {
    for (int i = 0; i < 24; i++) {
        MineSlot* m = gMineSlots[i];
        if (m != 0 && (target == m->f10 || target == m->f08)) {
            MineMsg msg;
            msg.target = m->handle;
            msg.event = 0x505DC9AA;
            SendMsg(msg.target, 0xC14, &msg);
        }
    }
}
