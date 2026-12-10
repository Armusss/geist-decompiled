// u_80128EC8.cpp (0x80128EC8-0x8012BC04): enemy-character AI state callbacks of the lbl_8039F7C8 table.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): .data 0x8039F7C8-0x8039FED0 (the 0x708-byte state table whose
// callbacks start with AiState80128EC8), .sdata2 0x804D78D0-0x804D78E8 (0.0f/32767/0.5f + own double; the
// neighbours repeat them), .sdata 0x804D2E40-0x804D2E48, .bss 0x8046D1F0 (AiLoadAssets). No string pool.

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

// Same body as BotQuerySet in u_80127D80; retail inlines it here, so this unit has its own copy.
inline int QuerySet(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    return SendMsg(target, 0x41D, &m);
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

// Engine services (names in symbols.txt come from other units).
void PlayerSetValue4(void* state, int v);
void PlayerResetGunTimer(void* a);
void PlayerSelectCollisionUpdate(void* a, float dt);
extern "C" void fn_800769A0(void* a, float dt);
int PlayerInHost(Actor* a);
void PlayerSetHeldSlotIndex(void* a, int slot);
void PlayerSetHeldSlotMode(void* a, int mode);
extern "C" int fn_8012B1F4(Actor* a);
extern "C" int fn_802A1D04();
extern "C" int fn_800C5210(int to, int msg, void* data);

struct MsgQuery {
    int result;      // 0x00
    u32 hash;        // 0x04
    int pad08;       // 0x08
    int handle;      // 0x0C
    int pad10[4];    // 0x10
};
extern "C" void fn_800699A8(void* a);
void PlayerSetActionMode(void* a, int mode);
void DashUpdate(Actor* a);
int HasCondition(void* conditions, int id);
void ActorPlayAnim(int a, u32 b, int c);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int bone, int* out, int n);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
extern "C" int fn_80175EFC(int v);
extern "C" int rand();
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_800A1BC8(int a, int b, int c, int d, int e);
extern "C" void* fn_800A384C(void* t);
extern "C" int fn_800498D0(Actor* a);
extern "C" void fn_80048BA8(Actor* a, void* b, int c);
extern "C" void fn_80050EB0(Actor* a);
extern "C" int fn_800F7994(int a, u32 b);
extern "C" int FxStart(void* fx, int a, int b);
extern "C" int fn_8012AF68(Actor* a);

extern int lbl_804D2E44;
extern int lbl_804D2E40;

// Animation lookup table: one row per animation kind, one slot per character variant (data of another unit).
struct AnimRow {
    void (*cb00)(Actor*);  // 0x00
    void (*cb04)(Actor*, int);  // 0x04
    void (*msg)(Actor*);   // 0x08
    int byVariant[15];     // 0x0C
};
extern AnimRow lbl_8039F7C8[];
extern int lbl_8046D1F0[16];
u32 AssetFind(u32 table, u32 key);
extern "C" int fn_8012B4C8(int action, void* p);

void AiState80128EC8(Actor* a, float dt) {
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

void AiState80128F64(Actor* a) {
    a->cb8C = 0;
    if (a->animC4 != -1) {
        a->anim98 = a->animC4;
    }
    if (a->anim11C == -1) {
        return;
    }
    a->animF0 = a->anim11C;
}

void AiState80128F90(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    PlayerSetValue4(&a->state, 0x15);
    if (a->unk279C == -1 || fn_80175EFC(a->unk279C) != 0) {
        PlayerSetValue4(&a->state, 3);
        fn_80155A84(a->sub26E0, a->target, 1);
    }
}

void AiState80129010(Actor* a) {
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
    a->anim98 = fn_800A1BC8(set->a14, set->a18, lbl_8039F7C8[21].byVariant[v], ride, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x19;
    a->animF0 = fn_800A1BC8(set->a14, set->a1C, lbl_8039F7C8[21].byVariant[v], ride, 0);
    a->animFlagFC = 0x19;
    PlayerSetValue4(&a->state, 0x15);
}

void AiState8012910C(Actor* a, float dt) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->state, 2);
    PlayerInHost(a);
    Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
    DashUpdate(a);
}

void AiState8012928C(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->hold = 0;
    a->flags &= ~0x20000;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[20].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[20].byVariant[v], 0, 0);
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

void AiState801293FC(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    if (a->flags7B4 & 1) {
        a->flags7B4 &= ~1;
    } else {
        a->flags |= 0x20000;
        a->hold = 1;
    }
}

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(int* anims, int variant) {
    return (u32*)&anims[variant];
}

// The linked host's animation set and whether it is in condition 11 (only for a host of kind 0x13).
inline void LinkHostSet(AiTarget* link, AiAnimSet** m, int* blend) {
    if ((int)(link->handle >> 24) == 0x13) {
        *m = (AiAnimSet*)fn_800A384C(link);
        if (HasCondition(link->conditions, 11)) {
            *blend = 1;
        }
    }
}

void AiState80129458(Actor* a) {
    u32* anim;
    AiAnimSet* m;
    int blend = 0;
    int host;
    LinkHostSet(a->target, &m, &blend);
    host = PlayerInHost(a);
    anim = StateAnimEntry(lbl_8039F7C8[19].byVariant, a->variant);
    a->anim98 = fn_800A1BC8(m->a14, m->a18, *anim, blend, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x19;
    a->animF0 = fn_800A1BC8(a->set[host]->a14, a->set[host]->a1C, *anim, 0, 0);
    a->animFlagFC = 0x19;
    QueryMsg q;
    q.hash = 0x8783452;
    SendMsg(a->target->handle, 0x41E, &q);
    if (*(int*)&q.result != 0) {
        PlayerSetHeldSlotIndex(a, 0);
    } else {
        PlayerSetHeldSlotIndex(a, 1);
    }
}

void AiState801295B8(Actor* a) {
    fn_80155A84(a->sub26E0, a->target, 1);
}

void AiState801295E4(Actor* a) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    a->flags |= 0x20000;
    a->hold = 1;
    PlayerSetValue4(&a->state, 0x13);
}

void AiState80129640(Actor* a) {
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
    a->anim98 = fn_800A1BC8(set->a14, set->a18, lbl_8039F7C8[18].byVariant[v], ride, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x59;
    AiAnimSet* set2 = a->set[idx];
    a->animF0 = fn_800A1BC8(set2->a14, set2->a1C, lbl_8039F7C8[18].byVariant[v], 0, 0);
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

void AiState8012979C(Actor* a) {
    a->flags &= ~0x40000;
}

void AiState801297AC(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(a, dt);
}

void AiState80129804(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    PlayerResetGunTimer(a);
    a->flags |= 0x40000;
    fn_80048BA8(a, a->unk1D04, 1);
    Fn800F7F5C(id1, id2, 0xF829DB93, fn_800498D0(a), a->unk1D04, a->unk14FC);
    fn_80050EB0(a);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[13].byVariant[v], 0, 0);
    a->animFlagA4 = 0x50;
    int n;
    int e = a->unk26B0;
    if (e == -1) {
        n = 8;
    } else {
        int bone = ModelBoneName(a->model, e);
        n = ModelBoneNodeChain(a->model, bone, lbl_8046D1F0, 0x10);
        if (n == -1) {
            n = 8;
        }
    }
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[13].byVariant[v], n << 1, 0);
    a->cbE4 = (void*)fn_8012B4C8;
    a->animFlagFC = 0x50;
}

void AiState80129A18(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState80129A84(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 1);
    Fn800F7F5C(id1, id2, 0xBC78F550, fn_800498D0(a), a->unk1D04, a->unk14FC);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[11].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[11].byVariant[v], 0, 0);
    int r = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[3].byVariant[v], 0, 0);
    if (a->animF0 == r) {
        a->animFlagFC = 1;
    } else {
        a->animFlagFC = 0x11;
    }
}

void AiState80129C7C(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    fn_8012AF68(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState80129CF0(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 1);
    Fn800F7F5C(id1, id2, 0x8FDD7599, fn_800498D0(a), a->unk1D04, a->unk14FC);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[10].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[10].byVariant[v], 0, 0);
    int r = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[3].byVariant[v], 0, 0);
    if (a->animF0 == r) {
        a->animFlagFC = 1;
    } else {
        a->animFlagFC = 0x11;
    }
}

void AiState80129EE8(Actor* a) {
    ActorPlayAnim(0x2000000, 0xD39F69B4, fn_800498D0(a));
}

void AiState80129F1C(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 1);
}

void AiState80129F88(Actor* a) {
    int id;
    QueryGet(&id, a->handle, 0xDFF3097A);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[9].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x10;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[9].byVariant[v], 0, 0);
    a->animFlagFC = 0x10;
    lbl_804D2E44 = fn_800F7994(id, 0x9D1C245C);
    FxStart((void*)lbl_804D2E44, 0, 0);
}

void AiState8012A0C8(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->state, 3);
    DashUpdate(a);
}

void AiState8012A134(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[8].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[8].byVariant[v], 0, 0);
    a->animFlagFC = 0x11;
}

void AiState8012A1E8(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->state, 10);
    DashUpdate(a);
    fn_8012AF68(a);
}

void AiState8012A25C(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[5].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 0x11;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[5].byVariant[v], 0, 0);
    a->animFlagFC = 0x11;
    ActorPlayAnim(a->handle, 0xFB38FB7A, a->handle);
}

// Fires the held gun when the trigger flag is set: forwards the two linked names to the motion system.
inline void AiGunFire(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    if (a->flags320 & 1) {
        PlayerResetGunTimer(a);
        int r = Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
        if (a->unk7D0 == 0) {
            if (r != 0x11D2C025) {
                PlayerSetHeldSlotMode(a, 2);
            }
        } else {
            PlayerSetHeldSlotMode(a, 9);
        }
        fn_800699A8(a->sub2F4);
    }
}

float __fabsf(float x);
inline float fabsf(float x) { return __fabsf(x); }
extern "C" void fn_8008E824(int model, int a);

void AiState8012A324(Actor* a, float dt) {
    float speed;

    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    a->unk7D0 = 1;
    {
        float side = a->f394;
        float fwd = a->f38C;
        speed = fabsf(fwd) > fabsf(side) ? fabsf(fwd) : fabsf(side);
    }
    if (0.0f != speed) {
        fn_8008E824(a->unk7C, 0);
    }
    if (0.0f == a->unk7D8) {
        PlayerSetHeldSlotMode(a, 0);
        return;
    }
    if (a->flags678 & 0x80) {
        a->flags678 &= ~0x80;
        PlayerSetActionMode(a, 3);
        return;
    }
    PlayerSetValue4(&a->state, 3);
    DashUpdate(a);
    if (fn_8012B1F4(a) == 0 && fn_8012AF68(a) == 0) {
        AiGunFire(a);
    }
}

void AiState8012A588(Actor* a) {
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[3].byVariant[v], 0, 0);
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[3].byVariant[v], 0, 0);
    a->animFlagFC = 1;
    DashUpdate(a);
}

void AiState8012A644(Actor* a) {
    ActorPlayAnim(0x2000000, 0x8B3A27A3, fn_800498D0(a));
}

void AiState8012A678(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->state, 3);
}

void AiState8012A6E4(Actor* a) {
    int id;
    QueryGet(&id, a->handle, 0xDFF3097A);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[2].byVariant[v], 0, 0);
    a->animFlagA4 = 0x10;
    a->cb8C = (void*)fn_8012B4C8;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[2].byVariant[v], 0, 0);
    a->animFlagFC = 0x10;
    lbl_804D2E40 = fn_800F7994(id, 0xAFEF562B);
    FxStart((void*)lbl_804D2E40, 0, 0);
}

void AiState8012A824(Actor* a, float dt) {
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
    if (fn_8012B1F4(a) == 0 && fn_8012AF68(a) == 0) {
        AiGunFire(a);
    }
}

void AiState8012AA24(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
    int idx = PlayerInHost(a);
    int v = a->variant;
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[1].byVariant[v], 0, 0);
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[1].byVariant[v], 0, 0);
    a->cbE4 = (void*)fn_8012B4C8;
    a->animFlagFC = 1;
    a->unk7D0 = 0;
}

void AiState8012ABD0(Actor* a) {
    PlayerResetGunTimer(a);
}

void AiState8012ABF0(Actor* a) {
    a->unk638 = 1;
    a->flags7B4 &= ~1;
    a->unk7D0 = 1;
    PlayerSetValue4(&a->state, 3);
    DashUpdate(a);
    if (fn_8012B1F4(a) == 0 && fn_8012AF68(a) == 0) {
        AiGunFire(a);
    }
    if (a->f394 != 0.0f || a->f38C != 0.0f || a->f390 != 0.0f || a->f398 != 0.0f || a->unk328 != 0) {
        PlayerSetActionMode(a, 3);
    }
}

void AiState8012ADFC(Actor* a) {
    if ((float)rand() / 32767.0f >= 0.5f) {
        a->unk7D4 = 0;
    } else {
        a->unk7D4 = 1;
    }
    int idx = PlayerInHost(a);
    a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[0].byVariant[0], a->unk7D4, 0);
    if (a->anim98 == -1) {
        a->unk7D4 = 0;
        a->anim98 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a18, lbl_8039F7C8[0].byVariant[0], a->unk7D4, 0);
    }
    a->cb8C = (void*)fn_8012B4C8;
    a->animFlagA4 = 1;
    a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[0].byVariant[0], a->unk7D4, 0);
    if (a->animF0 == -1) {
        a->unk7D4 = 0;
        a->animF0 = fn_800A1BC8(a->set[idx]->a14, a->set[idx]->a1C, lbl_8039F7C8[0].byVariant[0], a->unk7D4, 0);
    }
    a->cbE4 = (void*)fn_8012B4C8;
    a->animFlagFC = 1;
}

int fn_8012AF68(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    if (a->unk318 >= 1) {
        int r = Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
        if (a->state.cur == 1 && r == 0x4A3E183) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        r = Fn800F7DEC(id1, id2, 0xF829DB93, fn_800498D0(a), 0);
        PlayerResetGunTimer(a);
        if (r == 0x4A3E183) {
            fn_80048BA8(a, a->unk1D04, 1);
            Fn800F7F5C(id1, id2, 0xF829DB93, fn_800498D0(a), a->unk1D04, a->unk14FC);
            return 1;
        }
        if (r < 0x4A3E183) {
            if (r != -0x3F413082) {
                return 0;
            }
        } else if (r != 0x11D2C025) {
            return 0;
        }
        if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
            QuerySet(a->handle, 0x7FFCFD4F, 0x91A0CEF7);
        }
    } else {
        if (a->state.cur == 8) {
            PlayerSetHeldSlotMode(a, 3);
        }
    }
    return 0;
}

int fn_8012B1F4(Actor* a) {
    int id1;
    int id2;
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    if (a->unk314 >= 1) {
        int r = Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
        if (a->state.cur == 1 && r == 0x4A3E183) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        PlayerResetGunTimer(a);
        if (r == 0x11D2C025) {
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                QuerySet(a->handle, 0x7FFCFD4F, 0x91A0CEF7);
            }
            if (a->state.cur == 5) {
                PlayerSetHeldSlotMode(a, 3);
            }
        } else if (r < 0x11D2C025) {
            if (r == 0x4A3E183) {
                if (a->state.cur != 5) {
                    PlayerSetHeldSlotMode(a, 5);
                    return 1;
                }
            } else if (r < 0x4A3E183 && r == -0x3F413082) {
                if (Fn800F7DEC(id1, id2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x4A3E183) {
                    PlayerSetHeldSlotMode(a, 10);
                    return 1;
                }
            }
        } else if (r == 0x3DA260F7 && a->state.cur == 5) {
            PlayerSetHeldSlotMode(a, 3);
        }
    } else {
        if (a->state.cur == 5) {
            PlayerSetHeldSlotMode(a, 3);
        }
    }
    return 0;
}

int fn_8012B4C8(int action, void* p) {
    Actor* a = (Actor*)p;
    int id1;
    int id2;
    MsgQuery q;
    q.handle = a->handle;
    q.hash = action;
    if (fn_800C5210(q.handle, 0xC06, &q) == 1) {
        return 0;
    }
    QueryGet(&id1, a->handle, 0x2DA8293C);
    QueryGet(&id2, a->handle, 0xDFF3097A);
    switch (action) {
    case 0x1B83833F:
        if (a->state.cur == 5) {
            int r = Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
            if (r == 0x11D2C025) {
                PlayerSetActionMode(a, 1);
            } else {
                PlayerSetActionMode(a, 10);
            }
        } else if (a->state.cur == 8) {
            int r = Fn800F7DEC(id1, id2, 0xF829DB93, fn_800498D0(a), 0);
            if (r != 0x4A3E183) {
                PlayerSetHeldSlotMode(a, 3);
            } else {
                PlayerSetActionMode(a, a->state.next);
            }
        } else if (a->state.cur == 2) {
            int r = Fn800F7DEC(id1, id2, 0x20EE36, fn_800498D0(a), 0);
            if (r == -0x3F413082) {
                fn_80048BA8(a, a->unk1D04, 1);
                Fn800F7F5C(id1, id2, 0xE6B71BCC, fn_800498D0(a), a->unk1D04, a->unk14FC);
            }
            PlayerSetActionMode(a, a->state.next);
        } else if (a->state.cur == 0xD) {
            a->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(a, a->state.next);
        }
        break;
    case 0x20EE36:
        fn_80048BA8(a, a->unk1D04, 1);
        Fn800F7F5C(id1, id2, action, fn_800498D0(a), a->unk1D04, a->unk14FC);
        break;
    case 0xF829DB93:
        fn_80048BA8(a, a->unk1D04, 1);
        Fn800F7F5C(id1, id2, action, fn_800498D0(a), a->unk1D04, a->unk14FC);
        break;
    case 0x9791AF51:
    case 0x96224FCC:
    case 0x0D19E338:
    case 0x42E50A3D:
        fn_80048BA8(a, a->unk1D04, 1);
        Fn800F7F5C(id1, id2, action, fn_800498D0(a), a->unk1D04, a->unk14FC);
        break;
    case 0xE6B71BCC:
        fn_80048BA8(a, a->unk1D04, 1);
        Fn800F7F5C(id1, id2, action, fn_800498D0(a), a->unk1D04, a->unk14FC);
        break;
    case 0x968CBE3D:
        fn_80048BA8(a, a->unk1D04, 1);
        Fn800F7F5C(id1, id2, action, fn_800498D0(a), a->unk1D04, a->unk14FC);
        break;
    }
    return 0;
}

int AiState8012B904(Actor* a) {
    return lbl_8039F7C8[a->state.cur].byVariant[14];
}

void AiTypeMsg(Actor* a) {
    if (lbl_8039F7C8[a->state.cur].msg) {
        lbl_8039F7C8[a->state.cur].msg(a);
    }
}

void AiTypeCallback04(Actor* a, int arg) {
    if (lbl_8039F7C8[a->state.cur].cb04) {
        lbl_8039F7C8[a->state.cur].cb04(a, arg);
    }
}

void AiTypeCallback00(Actor* a) {
    if (lbl_8039F7C8[a->state.cur].cb00) {
        lbl_8039F7C8[a->state.cur].cb00(a);
    }
}

void AiLoadAssets() {
    lbl_8046D1F0[0] = AssetFind(0xF1754BF2, 0x0021C5E0);
    lbl_8046D1F0[1] = AssetFind(0xF1754BF2, 0x0024805F);
    lbl_8046D1F0[2] = AssetFind(0xF1754BF2, 0x101844CC);
    lbl_8046D1F0[3] = AssetFind(0xF1754BF2, 0x48874F6E);
    lbl_8046D1F0[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
    lbl_8046D1F0[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
    lbl_8046D1F0[6] = AssetFind(0xF1754BF2, 0xD9404234);
    lbl_8046D1F0[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
    lbl_8046D1F0[8] = AssetFind(0xF1754BF2, 0x922BF04E);
    lbl_8046D1F0[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
    lbl_8046D1F0[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
    lbl_8046D1F0[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
    lbl_8046D1F0[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
    lbl_8046D1F0[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
    lbl_8046D1F0[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
    lbl_8046D1F0[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
}
