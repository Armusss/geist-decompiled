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
struct MineSlot;
extern "C" MineSlot* fn_8012E11C(Vec3* pos, Vec3* rot, Vec3* dir, int owner, int unk18, int handle, int a, int b, float f,
                                 int c);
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
    int unk54;       // 0x54
    int model;       // 0x58
    u8 pad5C[0x78 - 0x5C];
    int hold;        // 0x78
    int unk7C;       // 0x7C
    void* def80;     // 0x80
    void* info84;    // 0x84
    void* type88;    // 0x88
    int owner8C;     // 0x8C
    u8 pad90[0x98 - 0x90];
    int anim98;      // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int animFlagA4;  // 0xA4
    u8 padA8[4];
    u32 flagsAC;     // 0xAC: world-object flags (mine actor)
    u8 padB0[0xC4 - 0xB0];
    int animC4;      // 0xC4
    u8 padC8[0xE0 - 0xC8];
    union {
        Mtx34 matrix; // 0xE0: world matrix (mine actor)
        struct {
            u8 padE0[4];
            void* cbE4;      // 0xE4
            u8 padE8[0xF0 - 0xE8];
            int animF0;      // 0xF0
            u8 padF4[0xFC - 0xF4];
            int animFlagFC;  // 0xFC
        };
    };
    u8 pad110[0x118 - 0x110];
    float unk118;    // 0x118: the mine's z position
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
    u8 pad7DC[0x8F8 - 0x7DC];
    int unk8F8;      // 0x8F8
    u8 pad8FC[0x14FC - 0x8FC];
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
    int f10;         // 0x10
    int f14;         // 0x14
    int f18;         // 0x18
    float f1C;       // 0x1C
    int f20;         // 0x20
    int f24;         // 0x24
    int f28;         // 0x28
    u8 flag2C80 : 1; // 0x2C top bit
    u8 flag2C40 : 1;
    u8 flags2C20 : 1;
    u8 mode : 2;
    u8 flag2C04 : 1;
    u8 flag2C02 : 1;
    u8 flag2C01 : 1;
    u8 pad2D[3];
    float f30;       // 0x30
    float f34;       // 0x34
    Vec3 pos38;      // 0x38
    Vec3 rot44;      // 0x44
    Vec3 vel50;      // 0x50
    Vec3 jit5C;      // 0x5C
    Vec3 f68;        // 0x68
    int f74;         // 0x74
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
    MineSlot* slot;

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
    slot = fn_8012E11C((Vec3*)pos, (Vec3*)rot, (Vec3*)shot->sub3C, owner, shot->unk58, actor->handle, a, b, f, c);
    if (slot == 0) {
        ActorRender(actor);
        return 0;
    }
    actor->animFlagA4 = (int)slot;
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
        slot = fn_8012E11C((Vec3*)a->def80, (Vec3*)((char*)a->def80 + 0xC), &dir, 0, 0, a->handle, (int)info->range,
                                      (int)(0.3f * info->radius), 0.0f, (int)info->radius);
        if (slot != 0) {
            slot->mode = 2;
            a->animFlagA4 = (int)slot;
            return ActorInitBase(a);
        }
    }
    return 0;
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
inline void MineExplode(void* p) {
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


void MineDetonate(void* p);

extern "C" int fn_800F7994(int a, u32 b);
extern "C" void fn_8016F25C(int a, Vec3* pos, void (*cb)(void*), void* arg);
int Fn800F8A98(u32 hash);
int ActorDefaultMsg(Actor* a, int msg, void* data, int arg);
void MineDetonate(void* p);

// Sets the mine off: with a delayed sound when flag2C80 is set, else at once. Retail has this block twice in
// fn_8012CB60 and once in the message handler.
inline void MineTrigger(Actor* a) {
    MineSlot* slot = (MineSlot*)a->animFlagA4;

    if (!slot->flags2C20) {
        slot->flag2C40 = 1;
        slot->flags2C20 = 1;
        if (slot->flag2C80) {
            fn_8016F25C(fn_800F7994(Fn800F8A98(((MineSpawnDesc*)a->def80)->kind), 0xD0A983F0), &slot->pos38,
                        MineDetonate, a);
        } else {
            MineExplode(a);
        }
    }
}

// Like the block in fn_8012CB60 that starts the slot's second stage.
inline void MineArm(Actor* a) {
    MineSlot* slot = (MineSlot*)a->animFlagA4;

    slot->mode = 2;
    fn_8016F25C(fn_800F7994(Fn800F8A98(((MineSpawnDesc*)a->def80)->kind), 0x7F4C2645), &slot->pos38, 0, 0);
}

struct MineSeg {
    int a[3];
    int b[3];
};

struct MineHit;
extern "C" int fn_8012DC68(MineHit* hit, Actor* mine);
extern "C" int fn_8001F928(Actor* from, void* seg, int mask, int (*filter)(u32*, u32), void* ignore);
extern "C" int fn_8007C5C8(float dt, Vec3* pos, u32 mask);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" Actor* fn_800A3990(int handle);
extern "C" int fn_8001ED98(int* target, int radius, int (*cb)(Actor*, void*), void* ctx, void* mask);
void PlacementToMatrix(Mtx34* m, PlaceF* place);
void ActorGetMatrix(Mtx34* m, Actor* a);
void ActorUpdate(Actor* a, float dt);
int ActorFn80022FD8(Actor* a);
int MineActorTouch(Actor* self, void* p);

// 0x8012CB60: the mine's update: timers, flight, sticking to a character, and going off
extern "C" void fn_8012CB60(Actor* a, float dt) {
    MineSlot* slot = (MineSlot*)a->animFlagA4;

    if (slot != 0) {
        if (slot->f30 > 0.0f) {
            slot->f30 -= dt;
            if (slot->f30 <= 0.0f) {
                MineArm(a);
            }
        }
        if (slot->f34 > 0.0f) {
            slot->f34 -= dt;
            if (slot->f34 <= 0.0f) {
                slot->flag2C40 = 1;
            }
        }
        if (slot->mode == 0) {
            MineSeg seg;
            Vec3 rot;
            PlaceF place;
            int x = a->px;
            int y = a->py;
            int z = a->pz;

            fn_8007C5C8(dt, &slot->pos38, 0);
            fn_8016D440(&rot, &slot->rot44);
            MtxSetEuler((Mtx34*)&place, &rot);
            PlacementToMatrix((Mtx34*)a, &place);
            a->px = (int)slot->pos38.x;
            a->py = (int)slot->pos38.y;
            a->pz = (int)slot->pos38.z;
            seg.a[0] = x;
            seg.a[1] = y;
            seg.a[2] = z;
            seg.b[0] = a->px;
            seg.b[1] = a->py;
            seg.b[2] = a->pz;
            if (fn_8001F928(a, &seg, 0x12002000, (int (*)(u32*, u32))fn_8012DC68, a) != 0) {
                slot->f30 = 1000.0f;
                slot->mode = 1;
            }
            ActorGetMatrix(&a->matrix, a);
            a->unk118 = (float)a->pz;
            a->flagsAC |= 0x800000;
        } else {
            slot->pos38.x = (float)a->px;
            slot->pos38.y = (float)a->py;
            slot->pos38.z = (float)a->pz;
        }
        int target = slot->f08;
        Actor* other;
        if (target != -1 && ((u32)target >> 24) == 0x13 && (other = fn_800A3990(target)) != 0 && other->unk8F8 == 0) {
            MineTrigger(a);
        } else {
            ActorUpdate(a, dt);
            if (ActorFn80022FD8(a) == 0) {
                MineMsg msg;
                msg.target = slot->handle;
                msg.event = 0x505DC9AA;
                SendMsg(msg.target, 0xC14, &msg);
            } else {
                if (slot->mode == 2) {
                    slot->f1C -= dt;
                }
                if (!(slot->f1C > 0.0f)) {
                    if (!slot->flag2C04) {
                        fn_8001ED98(&a->px, (int)(0.5f * (float)slot->f28), MineActorTouch, a, 0);
                    }
                    if (slot->flag2C40) {
                        MineTrigger(a);
                    }
                }
            }
        }
    }
}

// Payload of the mine's messages (the fields each message uses).
struct MineMsgData {
    Actor* actor;    // 0x00
    int unk4;        // 0x04: property hash / on flag
    int unk8;        // 0x08: sender
    u32 unkC;        // 0x0C: value / event
    Actor* unk10;    // 0x10
    u32 unk14;       // 0x14: hash
    u8 pad18[4];
    Actor* unk1C;    // 0x1C
    Actor* unk20;    // 0x20
};

// True when `who` is a player or a character (the kinds that may touch a mine).
inline int MineToucherIsActor(Actor* who) {
    Msg400 q;

    q.actor = (::Actor*)who;
    who->handler(0x400, &q);
    int kind = (u32)q.ownerId >> 24;
    return kind == 0x13 || kind == 2;
}

inline int MineSetProp(MineSlot* slot, MineMsgData* d) {
    int ok;

    if (slot == 0) {
        ok = 0;
    } else {
        switch (d->unk4) {
        case 0x931F10FD:
            slot->f0C = d->unkC;
            ok = 1;
            break;
        case 0xAC3AEF64:
            slot->flag2C04 = d->unkC != 0;
            ok = 1;
            break;
        default:
            ok = 0;
            break;
        }
    }
    return ok;
}

inline int MineGetProp(MineMsgData* d) {
    int ok;

    switch (d->unk4) {
    case 0x5C8F66F9:
        d->unkC = 0xBE8E7AFD;
        ok = 1;
        break;
    default:
        ok = 0;
        break;
    }
    return ok;
}

// Message handler of the mine actor type.
extern "C" int fn_8012D2A8(Actor* a, int msg, void* data, int arg) {
    MineMsgData* d = (MineMsgData*)data;
    Actor* actor = d->actor;
    MineSlot* slot = (MineSlot*)actor->animFlagA4;

    if (slot == 0) {
        return 0;
    }
    switch (msg) {
    case 0x41D:
        if (MineSetProp(slot, d) == 1) {
            return 1;
        }
    case 0x41E:
        if (MineGetProp(d) == 1) {
            return 1;
        }
        break;
    case 0xC14:
        if (d->unkC == 0x3700759A) {
            if (d->unk8 == slot->state || d->unk8 == slot->handle) {
                if (!slot->flags2C20) {
                    slot->flag2C40 = 1;
                    slot->flags2C20 = 1;
                    if (slot->flag2C80) {
                        fn_8016F25C(fn_800F7994(Fn800F8A98(((MineSpawnDesc*)actor->def80)->kind), 0xD0A983F0),
                                    &slot->pos38, MineDetonate, actor);
                    } else {
                        MineExplode(actor);
                    }
                }
                return 1;
            }
        } else if (d->unkC == 0x505DC9AA) {
            if (d->unk8 == slot->state || d->unk8 == slot->handle) {
                ActorRender(actor);
                return 1;
            }
        }
        break;
    case 0x407:
        if (d->unk14 == 0x403548D0) {
            return 0;
        }
        if (d->unk14 == 0xB062628C) {
            slot->flag2C40 = 1;
            return 1;
        }
        if (!slot->flag2C40 && !slot->flag2C02) {
            slot->flag2C40 = 1;
            return 1;
        }
        break;
    case 1:
        if (d->unk20 != 0 && MineToucherIsActor(d->unk20)) {
            return 0;
        }
        break;
    case 2:
        if (d->unkC != 0 && MineToucherIsActor((Actor*)d->unkC)) {
            return 0;
        }
        break;
    case 3:
        if (d->unk10 != 0 && MineToucherIsActor(d->unk10)) {
            return 0;
        }
        break;
    case 4:
        if (d->unk1C != 0 && MineToucherIsActor(d->unk1C)) {
            return 0;
        }
        break;
    case 0xC16:
        if (d->unk4 != 0) {
            slot->flag2C02 = 1;
        } else {
            slot->flag2C02 = 0;
        }
        return 1;
    }
    return ActorDefaultMsg(a, msg, data, arg);
}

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

void MineDetonate(void* p) {
    MineExplode(p);
}

int MineHitFilter(u32* ignore, u32 target);
int OwnerIsFollowing(void* owner);
extern "C" int fn_80116E08(void* owner);
int PlayerInHost(Actor* player);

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

// A collision record handed to the mine's contact callback (fields used here).
struct MineHit {
    Actor* actor;    // 0x00: what was touched
    u8 pad04[0x10];
    int bone;        // 0x14
    u8 pad18[4];
    int model;       // 0x1C
    u8 pad20[0x10];
    int pos[3];      // 0x30
    int normal[3];   // 0x3C
};

// Message 0x413 payload: where the mine sticks (a rotation and a position).
struct MineStickData {
    float rot[9];    // 0x00
    int pos[3];      // 0x24
};

struct MineStickMsg {
    int unk0;
    MineStickData* data;
};

// Message 0x415 as sent when a mine changes hands: new owner and the bone it hangs on.
struct MineOwnerMsg {
    int unk0;
    int owner;       // 0x04
    int asset;       // 0x08
    int unkC;
};

struct MineTypeRec {
    u8 pad00[0xC];
    u32 id;          // 0x0C
};

extern "C" void fn_8009EC5C(void* out, void* in);
extern "C" void fn_800E0E9C(int* out, void* in, int scale);
extern "C" int fn_802A1D04();
Actor* OwnerGetInfo(u32 owner);
Actor* PlayerGetPossessor(int owner);
int ModelBoneName(int model, int bone);

// Tells the mine's actor where it sticks (the touched thing's contact point pushed out along its normal).
inline void MineStick(MineHit* hit, Actor* mine) {
    MineStickData data;
    int offset[3];
    MineStickMsg msg;

    fn_8009EC5C(data.rot, hit->normal);
    data.pos[0] = hit->pos[0];
    data.pos[1] = hit->pos[1];
    data.pos[2] = hit->pos[2];
    fn_800E0E9C(offset, hit->normal, -mine->unk54);
    data.pos[0] += offset[0];
    data.pos[1] += offset[1];
    data.pos[2] += offset[2];
    msg.data = &data;
    SendMsg(mine->handle, 0x413, &msg);
}

inline void MineSlotStop(MineSlot* slot) {
    slot->rot44.x = 0.0f;
    slot->rot44.y = 0.0f;
    slot->rot44.z = 0.0f;
    slot->vel50.x = 0.0f;
    slot->vel50.y = 0.0f;
    slot->vel50.z = 0.0f;
    slot->jit5C.x = 0.0f;
    slot->jit5C.y = 0.0f;
    slot->jit5C.z = 0.0f;
    slot->f68.x = 0.0f;
    slot->f68.y = 0.0f;
    slot->f68.z = 0.0f;
}

// The mine's contact callback: whatever touched it (a player or character) is told to take the mine along; the
// slot remembers the new owner and stops moving. Passed to the collision query by the mine's update.
extern "C" int fn_8012DC68(MineHit* hit, Actor* mine) {
    MineSlot* slot = (MineSlot*)mine->animFlagA4;

    if (hit->actor != 0) {
        Msg400 q;
        MineOwnerMsg m;
        int type;
        int owner;

        q.actor = (::Actor*)hit->actor;
        hit->actor->handler(0x400, &q);
        if (q.ownerId == mine->owner8C || q.ownerId == slot->state) {
            return 0;
        }
        type = (u32)q.ownerId >> 24;
        if (type == 0x13 && OwnerIsFollowing(q.actor) && fn_80116E08(q.actor) == 0) {
            return 0;
        }
        if (type == 2 && !PlayerInHost((Actor*)q.actor)) {
            return 0;
        }
        ActorPlayAnim(q.ownerId, 0xDB76B377, mine->handle);
        if (type == 0x13 || type == 2 || type == 1) {
            MineStick(hit, mine);
            slot->f08 = q.ownerId;
            owner = q.ownerId;
            m.owner = owner;
            switch ((u32)owner >> 24) {
            case 0x13:
                Query(&slot->f10, owner, 0x41E, 0x717E6E02);
                if (fn_802A1D04() != 0) {
                    slot->f10 = slot->f10 == -1 ? q.ownerId : slot->f10;
                }
                break;
            case 2: {
                Actor* p = PlayerGetPossessor(owner);
                if (p != 0 && p->host != 0) {
                    slot->f10 = p->host->handle;
                } else {
                    slot->f10 = -1;
                }
                break;
            }
            case 1: {
                Actor* info;

                slot->f10 = -1;
                info = OwnerGetInfo(q.ownerId);
                if (info != 0 && info->type88 != 0 && mine->type88 != 0 &&
                    ((MineTypeRec*)info->type88)->id == ((MineTypeRec*)mine->type88)->id) {
                    MineSlot* other = (MineSlot*)info->animFlagA4;

                    slot->f30 = 0.0f;
                    slot->f1C = 0.0f;
                    slot->flag2C80 = 1;
                    slot->flag2C40 = 1;
                    other->flag2C80 = 1;
                    other->flag2C40 = 1;
                    return 1;
                }
                break;
            }
            default:
                slot->f10 = -1;
                break;
            }
            m.asset = ModelBoneName(hit->model, hit->bone);
            m.unkC = 0;
            SendMsg(mine->handle, 0x415, &m);
            MineSlotStop(slot);
            return 1;
        } else {
            int r;

            Query(&r, q.ownerId, 0x41E, 0x5C8F66F9);
            if (r == 0x6CE2B7E8) {
                slot->f14 = q.ownerId;
            }
        }
    }
    MineSlotStop(slot);
    MineStick(hit, mine);
    return 1;
}

int MineHitFilter(u32* ignore, u32 target) {
    u32 x = *ignore;
    if (x != 0) {
        return x != target;
    }
    return 1;
}

extern "C" int rand();
void* ListAlloc(void** list, int size, u32* bits, int count);
int BitsetCount(u32* bits, int a, int b);
float __fabsf(float f);

inline int VecNonZero(const Vec3* v) {
    return (__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) + (__fabsf(v->z) > 1.1920929e-7f);
}

inline float VecNormalize(Vec3* out, const Vec3* in) {
    double x, y, z, len;
    float inv;

    if (VecNonZero(in) == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return 0.0f;
    }
    x = (double)in->x;
    y = (double)in->y;
    z = (double)in->z;
    len = x * x + y * y + z * z;
    inv = __frsqrte((float)len);
    out->x = (float)(x * inv);
    out->y = (float)(y * inv);
    out->z = (float)(z * inv);
    return __fres(inv);
}

// Mine slot constructor (descriptive name: MineSlotCreate): takes a free slot (telling the oldest armed mine to go off
// when the table is full), places it at `pos` with orientation `rot` and a launch velocity along `dir`.
extern "C" MineSlot* fn_8012E11C(Vec3* pos, Vec3* rot, Vec3* dir, int owner, int unk18, int handle, int a, int b, float f,
                                 int c) {
    MineSlot* m;
    Vec3 v;

    if (BitsetCount(&lbl_804D2E58, 24, 1) >= 24) {
        int best = 0;
        int i = 1;
        MineSlot** p = &gMineSlots[1];

        for (; i < 24; p++, i++) {
            MineSlot* o = *p;
            if (o != 0 && o->f1C != 0.0f) {
                MineSlot* cur = gMineSlots[best];
                if (cur == 0 || o->f1C < cur->f1C) {
                    best = i;
                }
            }
        }
        MineMsg msg;
        msg.target = gMineSlots[best]->handle;
        msg.event = 0x505DC9AA;
        SendMsg(msg.target, 0xC14, &msg);
    }
    m = (MineSlot*)ListAlloc((void**)gMineSlots, 0x84, &lbl_804D2E58, 24);
    if (m == 0) {
        return 0;
    }
    m->f08 = -1;
    m->pos38.x = pos->x;
    m->pos38.y = pos->y;
    m->pos38.z = pos->z;
    m->rot44.x = rot->x;
    m->rot44.y = rot->y;
    m->rot44.z = rot->z;
    m->jit5C.x = 800.0f * ((float)rand() / 32767.0f) - 400.0f;
    m->jit5C.y = 800.0f * ((float)rand() / 32767.0f) - 400.0f;
    m->jit5C.z = 800.0f * ((float)rand() / 32767.0f) - 400.0f;
    m->f74 = 0;
    v = *dir;
    VecNormalize(&v, &v);
    v.x *= 4000.0f;
    v.y *= 4000.0f;
    v.z *= 4000.0f;
    m->vel50.x = v.x;
    m->vel50.y = v.y;
    m->vel50.z = v.z;
    m->f68.x = 0.0f;
    m->f68.y = 0.0f;
    m->f68.z = -2000.0f;
    m->f18 = unk18;
    m->pos38.x = pos->x;
    m->pos38.y = pos->y;
    m->pos38.z = pos->z;
    m->state = owner;
    m->f1C = f;
    m->f20 = a;
    m->f24 = b;
    m->f28 = c;
    m->flag2C40 = 0;
    m->flag2C80 = 0;
    m->flags2C20 = 0;
    m->mode = 0;
    m->f14 = -1;
    m->f30 = 0.0f;
    m->f0C = -1;
    m->flag2C04 = 0;
    m->flag2C02 = 0;
    if (((m->state >> 24) & 0xFF) == 0x13) {
        m->f34 = 4000.0f;
    } else {
        m->f34 = -1.0f;
    }
    m->handle = handle;
    return m;
}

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
