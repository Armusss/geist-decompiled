// u_8022CE78.cpp (0x8022CE78-0x8022EC64), split from the old u_80226DE8 range: the "MCG Ammo" and
// "MCG Grenade" effect types (descriptors 0x803BD1F8 / 0x803BD224) and the MCG host's states with its 25-entry
// host behaviour table 0x803BD250.
// Boundary evidence:
// - .rodata pool 0x80349D18-0x80349D78: its own copy of the ghost-action name table followed by "MCG Ammo" and
//   "MCG Grenade"; the MCG file before it has its own table at 0x80349CC8.
// - .sdata2: own pool 0x804D9758-0x804D9770 (int-to-float double 0x804D9760 duplicates the MCG file's
//   0x804D9730); .data 0x803BD1F8-0x803BD958 ends where Streamer.cpp's data starts.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/types.h"
#include "game/msg.h"
#include "game/effect.h"

// The host/player object, as laid out in u_80222D60.cpp's player state callbacks.
struct HostInfo {
    int type;               // 0x00
    u8 pad04[0x14 - 0x04];
    int animA;              // 0x14
    int animB;              // 0x18
    int animC;              // 0x1C
};
// A host's view/animation parameters (target +0x84).
struct HostView {
    u8 pad00[0x94];
    int anim94;             // 0x94
    int anim98;             // 0x98
};
struct Player {
    u8 pad00[0x24];
    int pos[3];             // 0x24
    int pad30[2];
    int handle;             // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;              // 0x50
    u8 pad54[0x58 - 0x54];
    int model;              // 0x58
    u8 pad5C[0x78 - 0x5C];
    int unk78;              // 0x78
    int unk7C;              // 0x7C
    u8 pad80[0x84 - 0x80];
    struct HostView* view;  // 0x84
    u8 pad88[0x8C - 0x88];
    void* fn8C;             // 0x8C
    u8 pad90[0x98 - 0x90];
    int v98;                // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int vA4;                // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int vC4;                // 0xC4
    u8 padC8[0xE4 - 0xC8];
    void* fnE4;             // 0xE4
    u8 padE8[0xF0 - 0xE8];
    int vF0;                // 0xF0
    u8 padF4[0xFC - 0xF4];
    int vFC;                // 0xFC
    u8 pad100[0x11C - 0x100];
    int v11C;               // 0x11C
    u8 pad120[0x314 - 0x120];
    int v314;               // 0x314
    u8 pad318[0x38C - 0x318];
    float move38C;          // 0x38C
    u8 pad390[0x394 - 0x390];
    float move394;          // 0x394
    u8 pad398[0x638 - 0x398];
    int v638;               // 0x638
    u8 pad63C[0x678 - 0x63C];
    u32 flags678;           // 0x678
    float x67C;             // 0x67C
    float y680;             // 0x680
    float z684;             // 0x684
    u8 pad688[0x73C - 0x688];
    int hostIndex;          // 0x73C
    u8 pad740[0x7A4 - 0x740];
    int sub7A4;             // 0x7A4: movement sub-state object
    u8 pad7A8[0x7B4 - 0x7A8];
    u32 flags7B4;           // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int v7D0;               // 0x7D0
    u8 pad7D4[0x7D8 - 0x7D4];
    float f7D8;             // 0x7D8
    u8 pad7DC[0x14FC - 0x7DC];
    float f14FC;            // 0x14FC
    u8 pad1500[0x26B0 - 0x1500];
    int bone26B0;           // 0x26B0
    u8 pad26B4[0x26C4 - 0x26B4];
    HostInfo* hosts[2];     // 0x26C4 (indexed by PlayerInHost)
    u8 pad26CC[0x26E0 - 0x26CC];
    int obj26E0;            // 0x26E0
    Player* target;         // 0x26E4
    Player* held;           // 0x26E8
    u8 pad26EC[0x279C - 0x26EC];
    int v279C;              // 0x279C
};

// Per-host-type behaviour table (25 entries of 0x48 bytes), as in GunWithGrenade.cpp.
struct HostType {
    void (*enter)(Player* p);
    void (*update)(Player* p, int arg, float dt);
    void (*msg)(Player* p);
    u32 actions[14];
    void* name;
};

extern HostType gMcgHostTypes[25];

void PlayerResetGunTimer(void* p);
void PlayerSetValue4(void* p, int v);
void PlayerSelectCollisionUpdate(void* p, float dt);
extern "C" void fn_800769A0(float dt, void* p);
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_80175EFC(int id);
int Fn80175D60(unsigned long arg);
int GrenadeSpawn(int target, Vec3* pos, Vec3* rot, int duration, float power);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_8022CFB8(int arg, int busy, void* data, int owner);
struct Actor;
int PlayerInHost(Actor* a);
void PlayerSetHeldSlotIndex(void* p, int v);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSetActionMode(void* p, int mode);
int HasCondition(void* conds, int bit);
extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_800A384C(void* o);
int fn_800A1BC8(int a, int b, int c, int d, int e);
int fn_8022E7E0(int msg, void* data);
void fn_80050EB0(void* p);
int fn_800498D0(void* p);
void fn_8008E824(int obj, int flag);
int fn_8022E4C4(Player* p);
}
void PlayerSetHeldSlotMode(void* p, int v);
float __fabsf(float x);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f); // 0x800F7F5C
int Fn800F7DEC(int a, int b, int c, int d, void* e);      // 0x800F7DEC
int ModelBoneName(int obj, int index);
int ModelBoneNodeChain(int obj, int name, int* chain, int count);
extern int lbl_8049F398[16];

// Asks the target for a value; the reply is the first word of the answer string.
static inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg query;
    query.hash = hash;
    *(int*)&query.result = 0;
    query.unk8 = 0;
    SendMsg(target, 0x41E, &query);
    *out = *(int*)&query.result;
}

static inline void HeldCheckA(Player* held, int* info, int* special) {
    if ((int)((u32)held->handle >> 24) == 0x13) {
        *info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            *special = 1;
        }
    }
}


//@@8022CE78
extern "C" unsigned long fn_8022CE78(void* obj, int msg);
unsigned long fn_8022CE78(void* obj, int msg) {
    return 0x3DA260F7;
}
//@@end
//@@8022CE84
extern "C" int fn_8022CE84(EffectObj* obj, int msg, int arg, void* data, float dt);
int fn_8022CE84(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Fn80175D60(arg);

    switch (msg) {
    case 0x14967: {
        char* shot = *(char**)data;
        float power = ((float*)data)[1];
        Vec3 rot;

        fn_8016D440(&rot, (Vec3*)(shot + 0x3C));
        return GrenadeSpawn(arg, (Vec3*)(shot + 0x30), &rot, 0x646, power);
    }
    }
    return 0;
}
//@@end
//@@8022CF24
extern "C" unsigned long fn_8022CF24(void* obj, int msg);
unsigned long fn_8022CF24(void* obj, int msg) {
    return 0x3DA260F7;
}
//@@end
//@@8022CF30
extern "C" int fn_8022CF30(EffectObj* obj, int msg, int arg, void* data, float dt);
int fn_8022CF30(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8022CFB8(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}
//@@end
// TODO (not drafted yet, 0x538 bytes at 0x8022CFB8)
// fn_8022CFB8
// A 0x48-byte query result block, copied out whole (laid out like u_802A815C's Actor62State, whose
// copy has the same paired word moves).
struct QueryBlock48 {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;  // 0x00
    int p0[2];   // 0x28
    int p1[2];   // 0x30
    int f10;     // 0x38
    int p2[2];   // 0x3C
    int f11;     // 0x44
};

//@@8022D4F0
extern "C" u32 fn_8022D4F0(QueryBlock48* src, QueryBlock48* dst);
u32 fn_8022D4F0(QueryBlock48* src, QueryBlock48* dst) {
    *dst = *src;
    return 1;
}
//@@end
//@@8022D588
extern "C" void fn_8022D588(float dt, Player* p);
void fn_8022D588(float dt, Player* p) {
    p->v638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->vC4 == -1) {
        if (p->v7D0 != 0) {
            PlayerSetValue4(&p->sub7A4, 3);
        } else {
            PlayerSetValue4(&p->sub7A4, 1);
        }
    } else {
        PlayerSetValue4(&p->sub7A4, 0x16);
    }
}
//@@end
//@@8022D624
extern "C" void fn_8022D624(Player* p);
void fn_8022D624(Player* p) {
    p->fn8C = 0;
    if (p->vC4 != -1) {
        p->v98 = p->vC4;
    }
    if (p->v11C != -1) {
        p->vF0 = p->v11C;
    }
}
//@@end
//@@8022D650
extern "C" void fn_8022D650(Player* p);
void fn_8022D650(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->sub7A4, 0x15);
    if (p->v279C == -1 || fn_80175EFC(p->v279C) != 0) {
        PlayerSetValue4(&p->sub7A4, 3);
        fn_80155A84(&p->obj26E0, p->held, 1);
    }
}
//@@end
//@@8022D6D0
extern "C" void fn_8022D6D0(Player* p);
void fn_8022D6D0(Player* p) {
    Player* held = p->held;
    int info;
    int special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[21].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x19;
    p->vF0 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x1C), gMcgHostTypes[21].actions[tbl], special, 0);
    p->vFC = 0x19;
    PlayerSetValue4(&p->sub7A4, 0x15);
}
//@@end
//@@8022D7CC
extern "C" void fn_8022D7CC(float dt, Player* p);
void fn_8022D7CC(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (PlayerGetHeldSlotIndex(p) != 0) {
        PlayerSetValue4(&p->sub7A4, 2);
    } else {
        PlayerSetValue4(&p->sub7A4, 1);
    }
    PlayerInHost((Actor*)p);
}
//@@end
//@@8022D864
extern "C" void fn_8022D864(Player* p);
void fn_8022D864(Player* p) {
    PlayerInHost((Actor*)p);
    p->unk78 = 0;
    p->flags &= ~0x20000;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->target->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(p, 1);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 3);
        }
    }
}
//@@end
//@@8022D954
extern "C" void fn_8022D954(Player* p);
void fn_8022D954(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    if ((p->flags7B4 & 1) != 0) {
        p->flags7B4 &= ~1;
    } else {
        p->flags |= 0x20000;
        p->unk78 = 1;
    }
}
//@@end
//@@8022D9B0
extern "C" void fn_8022D9B0(Player* p);
void fn_8022D9B0(Player* p) {
    int info;
    int special = 0;
    HeldCheckA(p->held, &info, &special);
    int idx = PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[19].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x19;
    HostInfo* host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gMcgHostTypes[19].actions[tbl], 0, 0);
    p->vFC = 0x19;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@8022DB10
extern "C" void fn_8022DB10(Player* p);
void fn_8022DB10(Player* p) {
    fn_80155A84(&p->obj26E0, p->held, 1);
}
//@@end
//@@8022DB3C
extern "C" void fn_8022DB3C(Player* p);
void fn_8022DB3C(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    p->flags |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->sub7A4, 0x13);
}
//@@end
//@@8022DB98
extern "C" void fn_8022DB98(Player* p);
void fn_8022DB98(Player* p) {
    int info;
    int idx;
    Player* held;
    int tbl;
    int special;
    HostInfo* host;
    idx = PlayerInHost((Actor*)p);
    held = p->held;
    tbl = p->hostIndex;
    special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[18].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x59;
    host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gMcgHostTypes[18].actions[tbl], 0, 0);
    p->vFC = 0x59;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@8022DCF4
extern "C" void fn_8022DCF4(Player* p);
void fn_8022DCF4(Player* p) {
    p->flags &= ~0x40000;
}
//@@end
//@@8022DD04
extern "C" void fn_8022DD04(float dt, Player* p);
void fn_8022DD04(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}
//@@end
// Sets up the host-mode motions for the held weapon: one for the host, one per bone chain (as in
// u_80208238's PlayerBatsqueekWeaponMotionSetup).
static inline void McgWeaponMotionSetup(Player* p) {
    int slot;
    int index;
    int bone;

    PlayerResetGunTimer(p);
    p->flags |= 0x40000;
    fn_80050EB0(p);

    slot = PlayerInHost((Actor*)p);
    index = p->hostIndex;

    p->v98 = fn_800A1BC8(p->hosts[slot]->animA, p->hosts[slot]->animB, gMcgHostTypes[13].actions[index], 0, 0);
    p->vA4 = 0x50;

    if (p->bone26B0 == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone26B0), lbl_8049F398, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->vF0 = fn_800A1BC8(p->hosts[slot]->animA, p->hosts[slot]->animC, gMcgHostTypes[13].actions[index], bone << 1, 0);
    p->fnE4 = (void*)fn_8022E7E0;
    p->vFC = 0x50;
}

//@@8022DD5C
extern "C" void fn_8022DD5C(Player* p);
void fn_8022DD5C(Player* p) {
    int first;
    int second;
    char buf[0x60];

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    McgWeaponMotionSetup(p);
    Fn800F7F5C(first, second, 0x0D19E338, fn_800498D0(p), buf, p->f14FC);
}
//@@end
// With the magazine empty, starts the reload (0x0D19E338) and leaves the fire state; returns whether
// there is ammo left to fire.
static inline int McgCheckAmmo(Player* p) {
    if (p->v314 == 0) {
        int first;
        int second;
        char buf[0x60];

        QueryGet(&first, p->handle, 0x2DA8293C);
        QueryGet(&second, p->handle, 0xDFF3097A);
        Fn800F7F5C(first, second, 0x0D19E338, fn_800498D0(p), buf, p->f14FC);
        PlayerSetValue4(&p->sub7A4, 3);
        return 0;
    }
    PlayerResetGunTimer(p);
    return 1;
}

//@@8022DF48
extern "C" void fn_8022DF48(float dt, Player* p);
void fn_8022DF48(float dt, Player* p) {
    int first;
    int second;

    p->v638 = 1;
    p->flags7B4 &= ~1;
    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->sub7A4, 5);
    if (McgCheckAmmo(p)) {
        if (Fn800F7DEC(first, second, 0x20EE36, fn_800498D0(p), 0) != 0x04A3E183) {
            PlayerSetHeldSlotMode(p, 3);
        }
    } else {
        PlayerSetHeldSlotMode(p, 3);
    }
}
//@@end
//@@8022E1E4
extern "C" void fn_8022E1E4(Player* p);
void fn_8022E1E4(Player* p) {
    Player* t;

    PlayerInHost((Actor*)p);
    t = p->target;
    p->v98 = t->view->anim98;
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x11;
    p->vF0 = t->view->anim94;
    p->vFC = 0x11;
}
//@@end
//@@8022E244
extern "C" void fn_8022E244(float dt, Player* p);
void fn_8022E244(float dt, Player* p) {
    int first;
    int second;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);

    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    p->v7D0 = 1;

    float speed;
    {
        float x = p->move394;
        float z = p->move38C;
        speed = __fabsf(z) > __fabsf(x) ? __fabsf(z) : __fabsf(x);
    }

    if (0.0f != speed)
        fn_8008E824(p->unk7C, 0);

    if (0.0f == p->f7D8) {
        PlayerSetHeldSlotMode(p, 0);
        return;
    }

    if ((p->flags678 & 0x80) != 0) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 3);
        return;
    }

    PlayerSetValue4(&p->sub7A4, 3);
    fn_8022E4C4(p);
}
//@@end
//@@8022E40C
extern "C" void fn_8022E40C(Player* p);
void fn_8022E40C(Player* p) {
    p->v98 = -1;
}
//@@end
//@@8022E418
extern "C" void fn_8022E418(float dt, Player* p);
void fn_8022E418(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->flags678 & 0x80) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 1);
    }
    PlayerSetValue4(&p->sub7A4, 1);
    p->v7D0 = 0;
    PlayerSetActionMode(p, 3);
}
//@@end
//@@8022E4B0
extern "C" void fn_8022E4B0(Player* p);
void fn_8022E4B0(Player* p) {
    p->v98 = -1;
    p->v7D0 = 0;
}
//@@end
// Fires one shot (0x96224FCC) with the current query handles.
static inline void McgFire(Player* p) {
    int first;
    int second;
    char buf[0x60];

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    Fn800F7F5C(first, second, 0x96224FCC, fn_800498D0(p), buf, p->f14FC);
}

//@@8022E4C4
int fn_8022E4C4(Player* p) {
    int first;
    int second;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);

    if (p->v314 >= 1) {
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(first, second, 0x20EE36, fn_800498D0(p), 0)) {
        case 0x04A3E183:
            McgFire(p);
            PlayerSetHeldSlotMode(p, 5);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(first, second, 0xE6B71BCC, fn_800498D0(p), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(p, 10);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0x3DA260F7:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else {
        if (p->sub7A4 == 5) {
            PlayerSetHeldSlotMode(p, 3);
        }
    }
    return 0;
}
//@@end
// TODO (not drafted yet, 0x3A0 bytes at 0x8022E7E0)
// fn_8022E7E0
//@@8022EB80
extern "C" void* fn_8022EB80(Player* p);
void* fn_8022EB80(Player* p) {
    return gMcgHostTypes[p->sub7A4].name;
}
//@@end
//@@8022EB9C
extern "C" void fn_8022EB9C(Player* p);
void fn_8022EB9C(Player* p) {
    if (gMcgHostTypes[p->sub7A4].msg) {
        gMcgHostTypes[p->sub7A4].msg(p);
    }
}
//@@end
//@@8022EBE0
extern "C" void fn_8022EBE0(Player* p, int arg, float dt);
void fn_8022EBE0(Player* p, int arg, float dt) {
    if (gMcgHostTypes[p->sub7A4].update) {
        gMcgHostTypes[p->sub7A4].update(p, arg, dt);
    }
}
//@@end
//@@8022EC24
extern "C" void fn_8022EC24(Player* p);
void fn_8022EC24(Player* p) {
    if (gMcgHostTypes[p->sub7A4].enter) {
        gMcgHostTypes[p->sub7A4].enter(p);
    }
}
//@@end
