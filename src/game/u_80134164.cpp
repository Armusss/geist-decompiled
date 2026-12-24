// u_80134164.cpp (0x80134164-0x80136FE4): player gun AI states of the lbl_803A00D0 table, the gun action
// handler, the three per-type dispatchers and the asset table fill.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345D10 (ghost action header +
// "gun_empty"), .data 0x803A00D0-0x803A07D8 (0x708-byte state table, first callback AiState80134164), .sdata2
// 0x804D7A38-0x804D7A58, .sdata 0x804D2E68-0x804D2E70, .bss 0x8046D230.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4

inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
}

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
    u8 pad30[0x38 - 0x30];
    int handle;      // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;       // 0x50
    u8 pad54[0x58 - 0x54];
    int model;       // 0x58
    u8 pad5C[0x78 - 0x5C];
    int hold;        // 0x78
    int unk7C;       // 0x7C
    u8 pad80[0x8C - 0x80];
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
    int flags320;    // 0x320
    u32 flags324;    // 0x324
    int unk328;      // 0x328
    u8 pad32C[0x38C - 0x32C];
    float f38C;      // 0x38C
    float f390;      // 0x390
    float f394;      // 0x394
    float f398;      // 0x398
    u8 pad39C[0x588 - 0x39C];
    int unk588;      // 0x588
    u8 pad58C[0x5E8 - 0x58C];
    float unk5E8;    // 0x5E8
    u8 pad5EC[0x638 - 0x5EC];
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

// Engine services (names in symbols.txt come from other units).
void PlayerSetValue4(void* state, int v);
void PlayerResetGunTimer(void* a);
void PlayerSelectCollisionUpdate(void* a, float dt);
extern "C" void fn_800769A0(void* a, float dt);
int PlayerInHost(Actor* a);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSetHeldSlotIndex(void* a, int slot);
void PlayerSetHeldSlotMode(void* a, int mode);
extern "C" int fn_800C5210(int to, int msg, void* data);

struct MsgQuery {
    int result;      // 0x00
    u32 hash;        // 0x04
    int pad08;       // 0x08
    int handle;      // 0x0C
    int pad10[4];    // 0x10
};
void PlayerSetActionMode(void* a, int mode);
void DashUpdate(Actor* a);
int HasCondition(void* conditions, int id);
void ActorPlayAnim(int a, u32 b, int c);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
extern "C" int fn_80175EFC(int v);
extern "C" int rand();
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_800A1BC8(int a, int b, int c, int d, int e);
extern "C" void* fn_800A384C(void* t);
extern "C" int fn_800498D0(Actor* a);
extern "C" void fn_80048BA8(Actor* a, void* b, int c);
extern "C" int fn_800F7994(int a, u32 b);
extern "C" int FxStart(void* fx, int a, int b);

extern "C" void fn_80050EB0(Actor* a);
extern "C" void fn_8008E824(int model, int a);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* nodes, int count);
float __fabsf(float x);
u32 lbl_8046D230[16];  // bones used by the gun code

extern "C" int fn_80135F6C(Actor* a, float dt);
extern "C" int fn_80136594(Actor* a);
extern "C" int fn_801362A4(Actor* a);
extern "C" void fn_800699A8(void* p);
extern "C" float fn_800699B8(Actor* a);
extern "C" int fn_802A1D04();
int lbl_804D2E68 = -1;  // effect started by state 2
int lbl_804D2E6C = -1;  // effect started by state 9

// One gun state: its callbacks and its animation per character variant.
struct AnimRow {
    void (*cb00)(Actor*);  // 0x00
    void (*cb04)(Actor*, int);  // 0x04
    void (*msg)(Actor*);   // 0x08
    u32 byVariant[15];     // 0x0C
};
extern AnimRow lbl_803A00D0[25];
struct LargeActor;
void PlayerDashStart(Actor* a);
void PlayerDashCheck(Actor* a);
void LargeActorResetFlags(LargeActor* a);
int PlayerGunAction(int action, void* p);
u32 AssetFind(u32 table, u32 key);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

void AiState80134164(Actor* a, float dt) {
    a->unk638 = 0;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (a->animC4 == -1) {
        if (a->unk7D0 != 0) {
            PlayerSetValue4(&a->state, 3);
        } else {
            PlayerSetValue4(&a->state, 1);
        }
    } else {
        PlayerSetValue4(&a->state, 0x16);
    }
}

void AiState80134200(Actor* a) {
    a->cb8C = 0;
    if (a->animC4 != -1) {
        a->anim98 = a->animC4;
    }
    if (a->anim11C == -1) {
        return;
    }
    a->animF0 = a->anim11C;
}

void AiState8013422C(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    PlayerSetValue4(&a->state, 0x15);
    if (a->unk279C == -1 || fn_80175EFC(a->unk279C) != 0) {
        PlayerSetValue4(&a->state, 3);
        fn_80155A84(a->sub26E0, a->target, 1);
    }
}

void AiState801342AC(Actor* a) {
    AiTarget* t;
    AiAnimSet* set;
    int ride;

    ride = 0;
    t = a->target;
    if ((int)(t->handle >> 24) == 0x13) {
        set = (AiAnimSet*)fn_800A384C(t);
        if (HasCondition(t->conditions, 0xB) != 0) {
            ride = 1;
        }
    }
    PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(set->a14, set->a18, lbl_803A00D0[21].byVariant[v], ride, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x19;
    a->animF0 = fn_800A1BC8(set->a14, set->a1C, lbl_803A00D0[21].byVariant[v], ride, 0);
    a->animFlagFC = 0x19;
    PlayerSetValue4(&a->state, 0x15);
}

extern "C" void fn_801343A8(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (PlayerGetHeldSlotIndex(a) != 0) {
        PlayerSetValue4(&a->state, 2);
    } else {
        PlayerSetValue4(&a->state, 1);
    }
    PlayerInHost(a);
    DashUpdate(a);
}

void AiState80134448(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->hold = 0;
    a->flags &= ~0x20000;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[20].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[20].byVariant[v], 0, 0);
    a->animFlagFC = 1;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(a->host->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(a, 0);
        if (a->anim98 == -1) {
            PlayerSetActionMode(a, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(a, 1);
        if (a->anim98 == -1) {
            PlayerSetActionMode(a, 3);
        }
    }
}

void AiState801345B8(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    if (a->flags7B4 & 1) {
        a->flags7B4 &= ~1;
    } else {
        a->flags |= 0x20000;
        a->hold = 1;
    }
}

void AiState80134614(Actor* a) {
    int idx;
    AiTarget* t;
    AiAnimSet* set;
    int ride;

    ride = 0;
    t = a->target;
    if ((int)(a->target->handle >> 24) == 0x13) {
        set = (AiAnimSet*)fn_800A384C(t);
        if (HasCondition(t->conditions, 0xB) != 0) {
            ride = 1;
        }
    }
    idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(set->a14, set->a18, lbl_803A00D0[19].byVariant[v], ride, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x19;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[19].byVariant[v], 0, 0);
    a->animFlagFC = 0x19;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(a->target->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(a, 0);
    } else {
        PlayerSetHeldSlotIndex(a, 1);
    }
}

void AiState80134774(Actor* a) {
    fn_80155A84(a->sub26E0, a->target, 1);
}

void AiState801347A0(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    a->flags |= 0x20000;
    a->hold = 1;
    PlayerSetValue4(&a->state, 0x13);
}

void AiState801347FC(Actor* a) {
    AiAnimSet* set;
    int idx = PlayerInHost(a);
    AiTarget* t = a->target;
    int v = a->variant;
    int ride = 0;
    if ((int)(t->handle >> 24) == 0x13) {
        set = (AiAnimSet*)fn_800A384C(t);
        if (HasCondition(t->conditions, 0xB) != 0) {
            ride = 1;
        }
    }
    a->anim98 = fn_800A1BC8(set->a14, set->a18, lbl_803A00D0[18].byVariant[v], ride, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x59;
    AiAnimSet* set2 = a->set[idx];
    a->animF0 = fn_800A1BC8(set2->a14, set2->a1C, lbl_803A00D0[18].byVariant[v], 0, 0);
    a->animFlagFC = 0x59;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(a->target->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(a, 0);
    } else {
        PlayerSetHeldSlotIndex(a, 1);
    }
}

void AiState80134958(Actor* a) {
    a->flags &= ~0x40000;
}

void AiState80134968(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(a, dt);
}

// Starts the animations of table row 13; the second one plays on the bone chain of the actor's bone (node 8 without one).
// Same as WeaponState13Enter.
extern "C" void fn_801349C0(Actor* a) {
    int idx;
    int v;
    int node;

    PlayerResetGunTimer(a);
    a->flags |= 0x40000;
    fn_80050EB0(a);
    idx = PlayerInHost(a);
    v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[13].byVariant[v], 0, 0);
    a->animFlagA4 = 0x50;
    if (a->unk26B0 == -1) {
        node = 8;
    } else {
        node = ModelBoneNodeChain(a->model, ModelBoneName(a->model, a->unk26B0), (int*)lbl_8046D230, 16);
        if (node == -1) {
            node = 8;
        }
    }
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[13].byVariant[v], node * 2, 0);
    a->cbE4 = (void*)PlayerGunAction;
    a->animFlagFC = 0x50;
}

void AiState80134AD0(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState80134B3C(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 0);
    Fn800F7F5C(id1, id2, 0xBC78F550, fn_800498D0(a), a->unk1D04, a->unk14FC);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[11].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[11].byVariant[v], 0, 0);
    a->animFlagFC = 0x11;
}

void AiState80134CF4(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState80134D60(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 0);
    Fn800F7F5C(id1, id2, 0xBC792AF5, fn_800498D0(a), a->unk1D04, a->unk14FC);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[15].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[15].byVariant[v], 0, 0);
    int r = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[3].byVariant[v], 0, 0);
    if (a->animF0 == r) {
        a->animFlagFC = 1;
    } else {
        a->animFlagFC = 0x11;
    }
}

void AiState80134F58(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    fn_80136594(a);
    fn_801362A4(a);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 10);
}

// Starts the animations of table row 10; the second one's flag tells whether row 3 has the same one.
extern "C" void fn_80134FD4(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[10].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[10].byVariant[v], 0, 0);
    int r = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[3].byVariant[v], 0, 0);
    if (a->animF0 == r) {
        a->animFlagFC = 1;
    } else {
        a->animFlagFC = 0x11;
    }
}

void AiState801350D0(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 10);
}

void AiState8013513C(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 0);
    Fn800F7F5C(id1, id2, 0x0E567C7E, fn_800498D0(a), a->unk1D04, a->unk14FC);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[14].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[14].byVariant[v], 0, 0);
    int r = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[3].byVariant[v], 0, 0);
    if (a->animF0 == r) {
        a->animFlagFC = 1;
    } else {
        a->animFlagFC = 0x11;
    }
}

void AiState80135334(Actor* a) {
    ActorPlayAnim(0x2000000, 0xD39F69B4, fn_800498D0(a));
}

void AiState80135368(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 1);
}

void AiState801353D4(Actor* a) {
    int id;
    QueryGet(&id, a->handle, 0xDFF3097A);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[9].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 0x10;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[9].byVariant[v], 0, 0);
    a->animFlagFC = 0x10;
    lbl_804D2E6C = fn_800F7994(id, 0x9D1C245C);
    FxStart((void*)lbl_804D2E6C, 0, 0);
}

extern "C" void fn_80135514(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->state, 8);
    DashUpdate(a);
    if (a->unk318 == 0) {
        PlayerSetValue4(&a->state, 3);
    } else {
        PlayerResetGunTimer(a);
    }
}

void AiState801355A4(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[8].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[8].byVariant[v], 0, 0);
    a->animFlagFC = 1;
}

extern "C" void fn_80135658(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->state, 5);
    DashUpdate(a);
    if (a->unk314 == 0) {
        PlayerSetValue4(&a->state, 3);
    } else {
        PlayerResetGunTimer(a);
    }
}

void AiState801356E8(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[5].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[5].byVariant[v], 0, 0);
    a->animFlagFC = 1;
}

// State update of table row 3, same as WeaponAimUpdate: stops the model's animation when there is movement input, then
// leaves for the held-slot action (weight 0), action mode 3 (flag 0x80 was raised) or runs the gun-button checks.
extern "C" void fn_8013579C(Actor* a, float dt) {
    float m;

    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    a->unk7D0 = 1;
    {
        float z = a->f394;
        float x = a->f38C;

        m = __fabsf(x) > __fabsf(z) ? __fabsf(x) : __fabsf(z);
    }
    if (m != 0.0f) {
        fn_8008E824(a->unk7C, 0);
    }
    if (a->unk7D8 == 0.0f) {
        PlayerSetHeldSlotMode(a, 0);
    } else if (a->flags678 & 0x80) {
        a->flags678 &= ~0x80;
        PlayerSetActionMode(a, 3);
    } else {
        PlayerSetValue4(&a->state, 3);
        DashUpdate(a);
        if (!fn_80136594(a) && !fn_801362A4(a)) {
            fn_80135F6C(a, dt);
        }
    }
}

void AiState801358C0(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[3].byVariant[v], 0, 0);
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[3].byVariant[v], 0, 0);
    a->animFlagFC = 1;
    DashUpdate(a);
}

void AiState8013597C(Actor* a) {
    ActorPlayAnim(0x2000000, 0x8B3A27A3, fn_800498D0(a));
}

void AiState801359B0(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState80135A1C(Actor* a) {
    int id;
    QueryGet(&id, a->handle, 0xDFF3097A);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[2].byVariant[v], 0, 0);
    a->animFlagA4 = 0x10;
    a->cb8C = (void*)PlayerGunAction;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[2].byVariant[v], 0, 0);
    a->animFlagFC = 0x10;
    lbl_804D2E68 = fn_800F7994(id, 0xAFEF562B);
    FxStart((void*)lbl_804D2E68, 0, 0);
}

// State update with the held-slot action: after the collision update, takes action mode 1 if flag 0x80 was raised.
extern "C" void fn_80135B5C(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (a->flags678 & 0x80) {
        a->flags678 &= ~0x80;
        PlayerSetActionMode(a, 1);
    }
    PlayerSetValue4(&a->state, 1);
    a->unk7D0 = 0;
    DashUpdate(a);
    if (!fn_80136594(a) && !fn_801362A4(a) && (a->flags320 & 1)) {
        if (a->unk7D0 == 0) {
            PlayerSetHeldSlotMode(a, 2);
        } else {
            PlayerSetHeldSlotMode(a, 9);
        }
    }
}

// TODO (not drafted yet, 0xBC bytes at 0x80135C44): game logic
// Starts the animations of table row 1 for the actor's variant, with PlayerGunAction as the action callback.
extern "C" void fn_80135C44(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;

    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[1].byVariant[v], 0, 0);
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[1].byVariant[v], 0, 0);
    a->cbE4 = (void*)PlayerGunAction;
    a->animFlagFC = 1;
    a->unk7D0 = 0;
}

void AiState80135D00(Actor* a) {
    PlayerResetGunTimer(a);
}


// State update: runs the gun-button checks and switches to action mode 3 on any movement input.
extern "C" void fn_80135D20(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    a->unk7D0 = 1;
    PlayerSetValue4(&a->state, 3);
    DashUpdate(a);
    if (!fn_80136594(a) && !fn_801362A4(a)) {
        fn_80135F6C(a, dt);
    }
    if (a->f394 != 0.0f || a->f38C != 0.0f || a->f390 != 0.0f || a->f398 != 0.0f || a->unk328 != 0) {
        PlayerSetActionMode(a, 3);
    }
}

void AiState80135E00(Actor* a) {
    if ((float)rand() / 32767.0f >= 0.5f) {
        a->unk7D4 = 0;
    } else {
        a->unk7D4 = 1;
    }
    int idx = PlayerInHost(a);
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[0].byVariant[0], a->unk7D4, 0);
    if (a->anim98 == -1) {
        a->unk7D4 = 0;
        a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_803A00D0[0].byVariant[0], a->unk7D4, 0);
    }
    a->cb8C = (void*)PlayerGunAction;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[0].byVariant[0], a->unk7D4, 0);
    if (a->animF0 == -1) {
        a->unk7D4 = 0;
        a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_803A00D0[0].byVariant[0], a->unk7D4, 0);
    }
    a->cbE4 = (void*)PlayerGunAction;
    a->animFlagFC = 1;
}

// Same message, no answer expected: the receiver overwrites the preset value (a copy of u_800E9418's inline).
inline void SendNodeMsg(int target, int msg, u32 hash, int value) {
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
}

// The per-frame check of the primary and secondary buttons (compare u_800E9418's GunCheckCommon).
extern "C" int fn_80135F6C(Actor* a, float dt) {
    int q1;
    int q2;

    QueryGet(&q1, a->handle, 0x2DA8293C);
    QueryGet(&q2, a->handle, 0xDFF3097A);

    if (a->unk588 == 5 || a->unk588 == 4) {
        if (a->flags320 & 1) {
            PlayerResetGunTimer(a);
            if (a->unk7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            return 1;
        }
        if (a->flags324 & 1) {
            PlayerResetGunTimer(a);
            if (Fn800F7DEC(q1, q2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xE);
                return 1;
            }
            if (Fn800F7DEC(q1, q2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xE);
                return 1;
            }
        }
    } else if (a->flags320 != 0) {
        PlayerResetGunTimer(a);
        a->unk5E8 += dt;
        if (fn_800699B8(a) == 1.0f) {
            if (a->unk7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            fn_800699A8(a->sub2F4);
            return 1;
        }
    } else {
        float d = fn_800699B8(a);

        if (d > -1.0f && d < 0.0f) {
            if (Fn800F7DEC(q1, q2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xE);
                fn_800699A8(a->sub2F4);
                return 1;
            }
            if (Fn800F7DEC(q1, q2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xE);
                fn_800699A8(a->sub2F4);
                return 1;
            }
        }
        fn_800699A8(a->sub2F4);
    }
    return 0;
}

// State-8 check (compare u_800E9418's GunCheckState8).
extern "C" int fn_801362A4(Actor* a) {
    int q1;
    int q2;

    QueryGet(&q1, a->handle, 0x2DA8293C);
    QueryGet(&q2, a->handle, 0xDFF3097A);

    if (a->unk318 >= 1) {
        if (a->state.cur == 1) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        PlayerResetGunTimer(a);
        int r = Fn800F7DEC(q1, q2, 0xF829DB93, fn_800498D0(a), 0);

        switch (r) {
        case 0x04A3E183:
            if (a->state.cur != 8) {
                PlayerSetHeldSlotMode(a, 8);
                return 1;
            }
            break;
        case 0xC0BECF7E:
            if (Fn800F7DEC(q1, q2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                if (a->state.cur != 0xE && a->state.cur != 0xA) {
                    PlayerSetHeldSlotMode(a, 0xE);
                }
                return 1;
            }
            break;
        case 0x11D2C025:
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                SendNodeMsg(a->handle, 0x41D, 0x7FFCFD4F, 0x91A0CEF7);
            }
            if (a->state.cur == 8) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        case 0x3DA260F7:
            if (a->state.cur == 8) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        }
    } else {
        if (a->state.cur == 8) {
            PlayerSetHeldSlotMode(a, 3);
        }
    }
    return 0;
}

// State-5 check (compare u_800E9418's GunCheckState5).
extern "C" int fn_80136594(Actor* a) {
    int q1;
    int q2;

    QueryGet(&q1, a->handle, 0x2DA8293C);
    QueryGet(&q2, a->handle, 0xDFF3097A);

    if (a->unk314 >= 1) {
        if (a->state.cur == 1) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        PlayerResetGunTimer(a);
        int r = Fn800F7DEC(q1, q2, 0x20EE36, fn_800498D0(a), 0);

        switch (r) {
        case 0x04A3E183:
            if (a->state.cur != 5) {
                PlayerSetHeldSlotMode(a, 5);
                return 1;
            }
            break;
        case 0xC0BECF7E:
            if (Fn800F7DEC(q1, q2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                if (a->state.cur != 0xE && a->state.cur != 0xA) {
                    PlayerSetHeldSlotMode(a, 0xE);
                }
                return 1;
            }
            break;
        case 0x11D2C025:
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                SendNodeMsg(a->handle, 0x41D, 0x7FFCFD4F, 0x91A0CEF7);
            }
            if (a->state.cur == 5) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        case 0x3DA260F7:
            if (a->state.cur == 5) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        }
    } else {
        if (a->state.cur == 5) {
            PlayerSetHeldSlotMode(a, 3);
        }
    }
    return 0;
}


void* FxFind(const char* name);                               // 0x80170834

// 0x80136884: player gun action handler.
int PlayerGunAction(int action, void* p) {
    Actor* actor = (Actor*)p;
    int r1;
    int r2;
    MsgQuery q0;

    q0.handle = actor->handle;
    q0.hash = action;
    if (fn_800C5210(q0.handle, 0xC06, &q0) == 1) {
        return 0;
    }
    QueryGet(&r1, actor->handle, 0x2DA8293C);
    QueryGet(&r2, actor->handle, 0xDFF3097A);

    switch (action) {
    case 0x1B83833F:
        if (actor->state.cur == 5) {
            int r = Fn800F7DEC(r1, r2, 0x0020EE36, fn_800498D0(actor), 0);
            if (r != 0x04A3E183) {
                if (r == 0xC0BECF7E || r == 0x11D2C025) {
                    FxStart(FxFind("gun_empty"), 0, 0);
                }
                PlayerSetHeldSlotMode(actor, 3);
            } else {
                PlayerSetActionMode(actor, actor->state.next);
            }
        } else if (actor->state.cur == 8) {
            int r = Fn800F7DEC(r1, r2, 0xF829DB93, fn_800498D0(actor), 0);
            if (r != 0x04A3E183) {
                if (r == 0xC0BECF7E || r == 0x11D2C025) {
                    FxStart(FxFind("gun_empty"), 0, 0);
                }
                PlayerSetHeldSlotMode(actor, 3);
            } else {
                PlayerSetActionMode(actor, actor->state.next);
            }
        } else if (actor->state.cur == 0xD) {
            actor->flags7B4 |= 0x20000;
        } else if (actor->state.cur == 0xA) {
            int r = Fn800F7DEC(r1, r2, 0xE6B71BCC, fn_800498D0(actor), 0);
            if (r != 0x04A3E183) {
                PlayerSetHeldSlotMode(actor, 15);
            } else {
                PlayerSetActionMode(actor, 10);
            }
        } else {
            PlayerSetActionMode(actor, actor->state.next);
        }
        break;
    case 0x0020EE36:
        fn_80048BA8(actor, actor->unk1D04, 0);
        Fn800F7F5C(r1, r2, action, fn_800498D0(actor), actor->unk1D04, actor->unk14FC);
        break;
    case 0xF829DB93:
        fn_80048BA8(actor, actor->unk1D04, 0);
        Fn800F7F5C(r1, r2, action, fn_800498D0(actor), actor->unk1D04, actor->unk14FC);
        break;
    case 0x9791AF51:
    case 0x96224FCC:
    case 0x0D19E338:
    case 0x42E50A3D:
        fn_80048BA8(actor, actor->unk1D04, 0);
        Fn800F7F5C(r1, r2, action, fn_800498D0(actor), actor->unk1D04, actor->unk14FC);
        break;
    case 0xE6B71BCC:
        fn_80048BA8(actor, actor->unk1D04, 0);
        Fn800F7F5C(r1, r2, action, fn_800498D0(actor), actor->unk1D04, actor->unk14FC);
        break;
    case 0x968CBE3D:
        fn_80048BA8(actor, actor->unk1D04, 0);
        Fn800F7F5C(r1, r2, action, fn_800498D0(actor), actor->unk1D04, actor->unk14FC);
        break;
    }
    return 0;
}

// The player's gun states, indexed by state.cur: start, per-frame and end callbacks, then the animation of each
// character variant. Rows 23 and 24 are empty.
AnimRow lbl_803A00D0[25] = {
    {AiState80135E00, (void (*)(Actor*, int))fn_80135D20, AiState80135D00,  // 0
     {0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4,
      0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4}},
    {fn_80135C44, (void (*)(Actor*, int))fn_80135B5C, 0,  // 1
     {0xA8BE217B, 0x744B56B9, 0x90A41C8E, 0x29D70F30, 0xA81C49F3, 0x0A798111, 0x35FC8E1C,
      0xA9D72F66, 0x8254AA67, 0xD3193F08, 0x81548F05, 0x40EC2F58, 0xB1BEC6A3, 0x11042941}},
    {AiState80135A1C, (void (*)(Actor*, int))AiState801359B0, AiState8013597C,  // 2
     {0x34CD59AA, 0xD84584AC, 0x23823037, 0x30B56155, 0x454C4232, 0x58FCAF54, 0x83AE54E9,
      0xB0B5625F, 0x230C033E, 0x9101D67D, 0x4C4E12E0, 0xFFE79C2D, 0x140F6F82, 0x1F644124}},
    {AiState801358C0, (void (*)(Actor*, int))fn_8013579C, 0,  // 3
     {0x02A1A099, 0xC5D70D57, 0x3BE1446C, 0x5514778E, 0xD9DF8711, 0xC1BBEDAF, 0xE424C17A,
      0x2FEB2D44, 0x3BDD7485, 0xDC50BD66, 0x1C29E8A3, 0x5BC381B6, 0x1A596FC1, 0x0A32E1DF}},
    {0, 0, 0,  // 4
     {0x6DB3B0E5, 0x3940E623, 0x5599ABF8, 0xEECC9E9A, 0x6D11D95D, 0xCF6F107B, 0xFAF21D86,
      0x6ECCBED0, 0x474A39D1, 0x980ECE72, 0x464A1E6F, 0x05E1BEC2, 0x76B4560D, 0xD5F9B8AB}},
    {AiState801356E8, (void (*)(Actor*, int))fn_80135658, 0,  // 5
     {0xCE83F460, 0x50AEF7E2, 0xF9A70A2D, 0x5D8FEACB, 0xCD335EE8, 0x1F00AC8A, 0x0F98B35F,
      0x2AD0A655, 0x7DC7F2F4, 0xCD4789F3, 0x2A2D8316, 0x4D42FBA3, 0xB681A038, 0xCEC2725A}},
    {0, 0, 0,  // 6
     {0x48C2836E, 0xEEDBF5F0, 0x5D9BEABB, 0xEAC74C59, 0x352969F6, 0x1E731698, 0x6351AAED,
      0x6ACB32E3, 0xA1FD1802, 0x69CB1781, 0x82F9C724, 0xB6563131, 0x5FD68346, 0xE93D7468}},
    {0, 0, 0,  // 7
     {0x21820DA8, 0xA708E7AA, 0x659ED5B5, 0x557847D3, 0x8FC97230, 0x4D5A7E52, 0xD4E55167,
      0xE41CB3DD, 0x1669CD3C, 0x22B5E8FB, 0xAAF73BDE, 0x78E156AB, 0xC3957780, 0x8F04A822}},
    {AiState801355A4, (void (*)(Actor*, int))fn_80135514, 0,  // 8
     {0x48C24DC9, 0xEEDBC04B, 0x5D9BB516, 0xEAC716B4, 0x35293451, 0x1E72E0F3, 0x63517548,
      0x6ACAFD3E, 0xA1FCE25D, 0x69CAE1DC, 0x82F9917F, 0xB655FB8C, 0x5FD64DA1, 0xE93D3EC3}},
    {AiState801353D4, (void (*)(Actor*, int))AiState80135368, AiState80135334,  // 9
     {0x64DDF349, 0x306B2887, 0x4CC3EE5C, 0xE5F6E0FE, 0x643C1BC1, 0xC69952DF, 0xF21C5FEA,
      0x65F70134, 0x3E747C35, 0x8F3910D6, 0x3D7460D3, 0xFD0C0126, 0x6DDE9871, 0xCD23FB0F}},
    {fn_80134FD4, (void (*)(Actor*, int))AiState80134F58, 0,  // 10
     {0x51979943, 0xF50FC445, 0x404C6FD0, 0x4D7FA0EE, 0x621681CB, 0x75C6EEED, 0xA0789482,
      0xCD7FA1F8, 0x3FD642D7, 0xADCC1616, 0x69185279, 0x1CB1DBC6, 0x30D9AF1B, 0x3C2E80BD}},
    {AiState80134B3C, (void (*)(Actor*, int))AiState80134AD0, 0,  // 11
     {0x1DE2C92C, 0xA369A32E, 0x61FF9139, 0x51D90357, 0x8C2A2DB4, 0x49BB39D6, 0xD1460CEB,
      0xE07D6F61, 0x12CA88C0, 0x1F16A47F, 0xA757F762, 0x7542122F, 0xBFF63304, 0x8B6563A6}},
    {PlayerDashStart, (void (*)(Actor*, int))PlayerDashCheck, (void (*)(Actor*))LargeActorResetFlags,  // 12
     {0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236,
      0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236}},
    {fn_801349C0, (void (*)(Actor*, int))AiState80134968, AiState80134958,  // 13
     {0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6,
      0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6}},
    {AiState8013513C, (void (*)(Actor*, int))AiState801350D0, 0,  // 14
     {0xF8B4BD22, 0x15C99AE0, 0x7F083F75, 0x97491197, 0x992AA79A, 0xD9168F38, 0x300A8583,
      0x17C1FC4D, 0xC6CCBB0E, 0xF8BEAB6F, 0x0565F02C, 0x3D96C7BF, 0xC420B84A, 0x6797EB68}},
    {AiState80134D60, (void (*)(Actor*, int))AiState80134CF4, 0,  // 15
     {0x1DE2FED1, 0xA369D8D3, 0x61FFC6DE, 0x51D938FC, 0x8C2A6359, 0x49BB6F7B, 0xD1464290,
      0xE07DA506, 0x12CABE65, 0x1F16DA24, 0xA7582D07, 0x754247D4, 0xBFF668A9, 0x8B65994B}},
    {0, 0, 0,  // 16
     {0x3FE4C227, 0x5CF99FE5, 0xC638447A, 0xDE79169C, 0xE05AAC9F, 0x2046943D, 0x773A8A88,
      0x5EF20152, 0x0DFCC013, 0x3FEEB074, 0x4C95F531, 0x84C6CCC4, 0x0B50BD4F, 0xAEC7F06D}},
    {0, 0, 0,  // 17
     {0x38243A5E, 0xDB9C6560, 0x26D910EB, 0x340C4209, 0x48A322E6, 0x5C539008, 0x8705359D,
      0xB40C4313, 0x2662E3F2, 0x9458B731, 0x4FA4F394, 0x033E7CE1, 0x17665036, 0x22BB21D8}},
    {AiState801347FC, (void (*)(Actor*, int))AiState801347A0, AiState80134774,  // 18
     {0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C,
      0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C}},
    {AiState80134614, (void (*)(Actor*, int))AiState801345B8, 0,  // 19
     {0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466,
      0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466}},
    {AiState80134448, (void (*)(Actor*, int))fn_801343A8, 0,  // 20
     {0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85,
      0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85}},
    {AiState801342AC, (void (*)(Actor*, int))AiState8013422C, 0,  // 21
     {0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89,
      0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89}},
    {AiState80134200, (void (*)(Actor*, int))AiState80134164, 0,  // 22
     {0x02A1A099, 0xC5D70D57, 0x3BE1446C, 0x5514778E, 0xD9DF8711, 0xC1BBEDAF, 0xE424C17A,
      0x2FEB2D44, 0x3BDD7485, 0xDC50BD66, 0x1C29E8A3, 0x5BC381B6, 0x1A596FC1, 0x0A32E1DF}},
};

// 0x80136D00: runs the current type's message callback, if it has one.
void PlayerGunTypeMsg(void* p) {
    Actor* actor = (Actor*)p;

    if (lbl_803A00D0[actor->state.cur].msg) {
        lbl_803A00D0[actor->state.cur].msg(actor);
    }
}

// 0x80136D44: runs the current type's 0x04 callback, if it has one.
void PlayerGunTypeCallback04(void* p, int arg) {
    Actor* actor = (Actor*)p;

    if (lbl_803A00D0[actor->state.cur].cb04) {
        lbl_803A00D0[actor->state.cur].cb04(actor, arg);
    }
}

// 0x80136D88: runs the current type's 0x00 callback, if it has one.
void PlayerGunTypeCallback00(void* p) {
    Actor* actor = (Actor*)p;

    if (lbl_803A00D0[actor->state.cur].cb00) {
        lbl_803A00D0[actor->state.cur].cb00(actor);
    }
}

// 0x80136DC8: resolves the sixteen assets used by the gun code into the table
// that starts at 0x8046D230.
extern "C" void fn_80136DC8(void) {
    lbl_8046D230[0] = AssetFind(0xF1754BF2, 0x0021C5E0);
    lbl_8046D230[1] = AssetFind(0xF1754BF2, 0x0024805F);
    lbl_8046D230[2] = AssetFind(0xF1754BF2, 0x101844CC);
    lbl_8046D230[3] = AssetFind(0xF1754BF2, 0x48874F6E);
    lbl_8046D230[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
    lbl_8046D230[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
    lbl_8046D230[6] = AssetFind(0xF1754BF2, 0xD9404234);
    lbl_8046D230[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
    lbl_8046D230[8] = AssetFind(0xF1754BF2, 0x922BF04E);
    lbl_8046D230[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
    lbl_8046D230[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
    lbl_8046D230[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
    lbl_8046D230[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
    lbl_8046D230[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
    lbl_8046D230[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
    lbl_8046D230[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
}
