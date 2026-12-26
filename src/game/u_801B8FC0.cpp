// u_801B8FC0.cpp (0x801B8FC0-0x801BD5A4): the [FASSVE] actor (descriptor/state data at .data 0x803AB5D0).
// Split from the old u_801AE50C (0x801AE50C-0x801BEC4C). Names are descriptive guesses; matched against retail
// unless noted.
// Boundary evidence (split 2026-11-22): own .sdata2 0x804D8988-0x804D8A00 (0.0f at 0x804D8988, 0x4330 double at
// 0x804D8998), .sdata 0x804D31F8-0x804D3200, .bss 0x80496CD8, .rodata 0x80348640-0x803486A0 (string pool: ghost-action
// names, "QUERY", "[FASSVE]") and .data 0x803AB5D0-0x803AB708.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4
extern "C" void fn_800872BC(int flags, const char* fmt, ...);        // debug log

inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
}

inline void QueryGetFloat(float* out, int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(float*)&m.result = 0.0f;
    m.unk8 = 1;
    SendMsg(target, 0x41E, &m);
    *out = *(float*)&m.result;
}

inline void QuerySetFloat(int target, u32 hash, float v) {
    QueryMsg m;
    m.hash = hash;
    *(float*)&m.result = v;
    m.unk8 = 1;
    SendMsg(target, 0x41D, &m);
}

// Animation set of a character type (three words used here).
struct AiAnimSet {
    u32 id;          // 0x00
    u8 pad04[4];
    float lim;       // 0x08
    u8 pad0C[0x14 - 0xC];
    int a14;         // 0x14
    int a18;         // 0x18
    int a1C;         // 0x1C
    int a20;         // 0x20
    int a24;         // 0x24
    u8 pad28[0x30 - 0x28];
    int a30;         // 0x30
    u8 pad34[0xC0 - 0x34];
    float c0;        // 0xC0
    u8 padC4[0x124 - 0xC4];
    int a124;        // 0x124
    int a128;        // 0x128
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

// Host behaviour block (VAlloc'd, at actor+0x134): current and requested state.
struct HostBeh {
    int state;       // 0x00
    int next;        // 0x04
    int f8;          // 0x08
    int fC;          // 0x0C
    float f10;       // 0x10
    int f14;         // 0x14
    float f18;       // 0x18
    float f1C;       // 0x1C
    float f20;       // 0x20
    float f24;       // 0x24
    float f28;       // 0x28
    float f2C;       // 0x2C
    int f30;         // 0x30
    int target;      // 0x34
    int spawned;     // 0x38
};

struct Actor;

// The object an actor is linked to (+0x5EC); only its target is used.
struct EnemyLink {
    u8 pad00[0x14];
    AiTarget* target; // 0x14
};

// Animation pose of an actor (only the root position is used here).
struct PoseRec {
    u8 pad00[0x10];
    float x;         // 0x10
    float y;         // 0x14
    float z;         // 0x18
};

// Per-state definition of the host (0x18 bytes each, table at 0x803AB5D0).
struct HostState {
    u32 type;                                   // 0x00
    int (*enter)(Actor* actor);                 // 0x04
    int (*setState)(Actor* actor, int state);   // 0x08
    int (*getState)(Actor* actor);              // 0x0C
    int (*event)(int msg, Actor* actor);        // 0x10
    const char* name;                           // 0x14
};

// Enemy character actor (descriptive guess; only the fields used in this file).
struct Actor {
    u8 pad00[0x24];
    int px;          // 0x24
    int py;          // 0x28
    int pz;          // 0x2C
    int (*msgFn)(int msg, void* data); // 0x30
    u8 pad34[4];
    int handle;      // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;       // 0x50
    u8 pad54[0x58 - 0x54];
    int model;       // 0x58
    u8 pad5C[0x78 - 0x5C];
    int hold;        // 0x78
    int unk7C;       // 0x7C
    u8 pad80[4];
    float f84;       // 0x84
    float f88;       // 0x88
    float f8C;       // 0x8C
    u8 pad90[0x98 - 0x90];
    int anim98;      // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int animFlagA4;  // 0xA4
    u8 padA8[0xC4 - 0xA8];
    AiAnimSet* animSet; // 0xC4
    u8 padC8[4];
    int model2;      // 0xCC
    int animCount;   // 0xD0
    int anim;        // 0xD4
    u8 padD8[0xE4 - 0xD8];
    void* cbE4;      // 0xE4
    u8 padE8[0xEC - 0xE8];
    int fEC;         // 0xEC
    PoseRec* pose;   // 0xF0
    u8 padF4[0xFC - 0xF4];
    int animFlagFC;  // 0xFC
    int f100;        // 0x100
    u8 pad104[4];
    int f108;        // 0x108
    void* f10C;      // 0x10C

    int (*cb110)(Actor* actor); // 0x110
    int f114;        // 0x114
    void (*cb118)(); // 0x118
    int anim11C;     // 0x11C
    u8 pad120[0x134 - 0x120];
    HostBeh* beh;    // 0x134
    float f138;      // 0x138
    float f13C;      // 0x13C
    u8 pad140[0x214 - 0x140];
    int f214;        // 0x214
    u8 pad218[0x220 - 0x218];
    int f220;        // 0x220
    u8 pad224[0x240 - 0x224];
    float f240;      // 0x240
    float f244;      // 0x244
    float f248;      // 0x248
    Vec3 rot;        // 0x24C
    u8 pad258[0x26C - 0x258];
    int f26C;        // 0x26C
    u8 conditions[0x27C - 0x270]; // 0x270
    Vec3 vec27C;     // 0x27C
    int f288;        // 0x288
    u8 pad28C[0x2F4 - 0x28C];
    u8 sub2F4[0x20]; // 0x2F4
    int unk314;      // 0x314
    int unk318;      // 0x318
    u32 flags31C;    // 0x31C
    u32 flags320;    // 0x320
    u8 pad324[4];
    int unk328;      // 0x328
    u8 pad32C[0x38C - 0x32C];
    float f38C;      // 0x38C
    float f390;      // 0x390
    float f394;      // 0x394
    float f398;      // 0x398
    u8 pad39C[0x5EC - 0x39C];
    EnemyLink* link; // 0x5EC
    u32 f5F0;        // 0x5F0
    u8 pad5F4[0x638 - 0x5F4];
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
    int unk7DC;      // 0x7DC
    u8 pad7E0[0x8F8 - 0x7E0];
    int state8F8;    // 0x8F8
    float f8FC;      // 0x8FC
    u8 pad900[4];
    float f904;      // 0x904
    u8 pad908[0x914 - 0x908];
    u32 flags914;    // 0x914
    float f918;      // 0x918
    u8 pad91C[0x924 - 0x91C];
    int f924;        // 0x924
    u8 pad928[0x14FC - 0x928];
    float unk14FC;   // 0x14FC
    u8 pad1500[0x1D04 - 0x1500];
    u8 unk1D04[0x1D94 - 0x1D04];
    int unk1D94;     // 0x1D94
    u8 pad1D98[0x26B0 - 0x1D98];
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
struct Player;
void PlayerSlideByVar(Player* p);
void PlayerDispatchMotionUpdate(void* a, int mode, float dt);
extern "C" int fn_802A1D04();
extern "C" int fn_800C5210(int to, int msg, void* data);

struct MsgQuery {
    int result;      // 0x00
    u32 hash;        // 0x04
    int pad08;       // 0x08
    int handle;      // 0x0C
};
extern "C" void fn_800699A8(void* a);
void PlayerSetActionMode(void* a, int mode);
void DashUpdate(Actor* a);
int ActorPlayAnim(int a, u32 b, int c);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int bone, int* out, int n);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
extern "C" int fn_80175EFC(int v);
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_800A1BC8(int a, int b, int c, int d, int e);
extern "C" void fn_8008F230(int anim, int a, int b, float f);
extern "C" void fn_8008F378(int anim);
extern "C" void fn_8008F4E8(int anim, int a);
extern "C" void fn_8008F4EC(int anim, int a);
extern "C" void fn_80090974(int anim, int a, int h, float f, int b, int (*cb)(int, Actor*), Actor* owner);
int HasCondition(void* conditions, int id);
extern "C" void* fn_800A384C(void* t);
extern "C" int fn_800498D0(Actor* a);
extern "C" void fn_80048BA8(Actor* a, void* b, int c);
extern "C" void fn_80050EB0(Actor* a);
extern "C" int fn_800F7994(int a, u32 b);
extern "C" int FxStart(void* fx, int a, int b);

// Animation lookup table: one row per animation kind, one slot per character variant (data of another unit).
struct AnimRow {
    void (*cb00)(Actor*);  // 0x00
    void (*cb04)(Actor*);  // 0x04
    void (*msg)(Actor*);   // 0x08
    int byVariant[15];     // 0x0C
};
extern AnimRow lbl_803AAE98[];
extern AnimRow lbl_803A00D0[];
int PlayerGunAction(int action, void* p);
extern int lbl_80496C98[16];
u32 AssetFind(u32 table, u32 key);
extern "C" int fn_801B7B88(int action, void* p);

struct MsgC15 {
    int unk0;       // 0x00
    int unk4;       // 0x04
    int unk8;       // 0x08
    u8 r;           // 0x0C
    u8 g;           // 0x0D
    u8 b;           // 0x0E
    u8 a;           // 0x0F
};

extern "C" int fn_800BA84C(int n);

// Fades the host's carried object with the remaining time of the possession.
void HostFadeMsg(Actor* a, HostBeh* b) {
    if (a->state8F8 == 6 && b->spawned != -1) {
        MsgC15 m;
        float total = (float)fn_800BA84C(9);
        float t = (total - a->f8FC) / total;
        t = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);
        m.unk4 = -1;
        m.unk8 = 1;
        m.r = 0xFF;
        m.g = 0xFF;
        m.b = 0xFF;
        m.a = (u8)(255.0f * t);
        SendMsg(b->spawned, 0xC15, &m);
    }
}

// Per-enemy data block (descriptive guess; only the fields used here).
struct EnemyData {
    int f0;          // 0x00
    int state;       // 0x04
    int f8;          // 0x08
    u8 padC[0x14 - 0xC];
    int f14;         // 0x14
    u8 pad18[0x24 - 0x18];
    float f24;       // 0x24
    u8 pad28[0x3C - 0x28];
    float f3C;       // 0x3C
    u8 pad40[0x50 - 0x40];
    float f50;       // 0x50
};

// Behaviour object with a data block at 0x130 (descriptive guess).
struct EnemyObj {
    u8 pad00[0x130];
    EnemyData* data; // 0x130
    u8 pad134[0x270 - 0x134];
    u8 cond[0x18];   // 0x270
    u8 pad288[0x5B8 - 0x288];
    float f5B8;      // 0x5B8
    u8 pad5BC[0x5D0 - 0x5BC];
    int i5D0;        // 0x5D0
    u8 pad5D4[0x5EC - 0x5D4];
    void* link;      // 0x5EC
    u8 pad5F0[0x91C - 0x5F0];
    float f91C;      // 0x91C
};

inline float Lerp(float lo, float hi, float t) {
    float d = hi - lo;
    return lo + d * t;
}
extern int lbl_804D31C4;
extern int lbl_804D31C0;
extern "C" int fn_800F7994(int a, u32 b);
extern "C" int FxStart(void* fx, int a, int b);
extern "C" int rand();
int Rand();
void ClearStateMachine(void* o);
void SetStateMachineState(void* o, u32 state);
extern "C" void fn_80118084(void* link, u32 hash, void* data);
extern "C" int fn_800B949C(u32 hash, int* out, int n, int x);
extern "C" int fn_801B1F18(EnemyObj* o);
extern "C" int fn_801B1594(EnemyObj* o, EnemyData* d);

// Picks the next goal: a random entry of a table or the result of the planner.
inline int EnemyPickGoal(EnemyObj* o) {
    int list[16];
    int goal;
    if (0.5f * (o->f5B8 * (float)o->i5D0) > (float)rand() / 32767.0f) {
        goal = fn_801B1F18(o);
    } else {
        int n = fn_800B949C(0x6D8FDBFF, list, 0x10, 1);
        if (n == 0) {
            goal = -1;
        } else {
            int r = Rand();
            goal = list[r - (r / n) * n];
        }
    }
    return goal;
}

// Enters the wander mode (state 4); shared tail of several mode-enter functions.
inline void EnemyEnterWanderBody(EnemyObj* o) {
    EnemyData* d = o->data;
    d->state = 4;
    d->f0 = 0;
    d->f8 = EnemyPickGoal(o);
    float speed = 1000.0f;
    ClearStateMachine(o);
    SetStateMachineState(o, 0xF1C37C5C);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    fn_80118084(o->link, 0x99A725C, (void*)1);
}

extern float lbl_804D31A8;
extern float lbl_804D31AC;
extern "C" void fn_8016EEF4(int v);
extern "C" void fn_80073E80(Actor* a);
extern "C" void fn_800B4C50(float* pos, int c, int d, int e, float a, float b);
extern "C" void fn_8016D68C(void* dst, void* src);
extern "C" int fn_80116E08(Actor* a);
extern "C" int fn_800E0DBC(void* v);

extern HostState gFassveStates[];
void RangeResetFields(void* p);
extern "C" int fn_80212730(int handle);
extern "C" void fn_8008DE4C(int anim, int a, int b, int c);
int ConditionSetBit(void* cond, int bit, int set);

inline void HostEnterState(Actor* actor, int bone = 0) {
    if (actor != 0) {
        HostBeh* b = actor->beh;
        b->f24 = 0.0f;
        b->f28 = 0.0f;
        b->f2C = 0.0f;
        if (HasCondition(actor->conditions, 12) != 0) {
            ConditionSetBit(actor->conditions, 12, 0);
            ConditionSetBit(actor->conditions, 14, 1);
            fn_8008F4E8(actor->anim, 0);
            fn_8008F378(actor->anim);
            fn_8008F4EC(actor->anim, 0);
        }
        b->f8 = fn_800A1BC8(actor->animSet->a14, actor->animSet->a1C, gFassveStates[b->state].type, bone, 0);
        if (HasCondition(actor->conditions, 14) != 0) {
            fn_8008F230(actor->anim, 0, 0, 0.0f);
            ConditionSetBit(actor->conditions, 14, 0);
        } else if (b->fC == b->f8) {
            fn_8008F230(actor->anim, 0, 0, 0.0f);
        } else {
            fn_8008F230(actor->anim, 0, 1, 150.0f);
        }
        fn_80090974(actor->anim, 0, b->f8, 1.0f, 9, gFassveStates[b->state].event, actor);
        b->fC = b->f8;
    }
}

extern "C" int fn_801B8FC0(int msg, void* p) {
    if (p == 0) {
        return 0;
    }
    Actor* actor = (Actor*)p;
    switch (msg) {
    case 0x1B83833F:
        HostEnterState(actor);
        break;
    default:
        break;
    }
    return 1;
}


struct SpawnDesc {
    Vec3 pos;        // 0x00
    Vec3 rot;        // 0x0C
    int unk18;       // 0x18
    int type;        // 0x1C
    int unk20;       // 0x20
    int unk24;       // 0x24
    int unk28;       // 0x28
    u8 pad2C[0x38 - 0x2C];
};

struct SpawnedActor {
    u8 pad00[0x38];
    int handle;      // 0x38
};

struct FxSpawnMsg {
    int unk0;        // 0x00
    int fx;          // 0x04
    int unk8;        // 0x08
    int size;        // 0x0C
    u8 pad10[0x10];
};

void Vec3Set(Vec3* v, float x, float y, float z);
extern "C" int fn_800C8198();
extern "C" SpawnedActor* fn_800C7E80(SpawnDesc* desc);
extern "C" void* memset(void* p, int c, unsigned long n);
extern "C" void fn_80158C3C(float* pos, u32 hash, int a, int b, int c, int d, int e);
extern "C" void fn_80122108(float a, float b, float c, float d, float e, float f, int h, int id, float* pos, int k,
                            float g, int id2);

extern "C" int fn_801B916C(int msg, Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    switch (msg) {
    case 0xB9FC42F5:
        if (fn_800C8198() != 0) {
            SpawnDesc sd;
            memset(&sd, 0, 0x38);
            sd.unk20 = 0;
            sd.type = AssetFind(0x87DE5E6A, actor->animSet->a124);
            sd.unk28 = AssetFind(0x2FA2416F, actor->animSet->a128);
            float r = (float)rand() / 32767.0f;
            Vec3Set(&sd.rot, 360.0f * r - 180.0f, 0.0f, 0.0f);
            sd.pos.x = actor->f84;
            sd.pos.y = actor->f88;
            sd.pos.z = actor->f8C;
            SpawnedActor* spawned = fn_800C7E80(&sd);
            if (spawned != 0) {
                HostBeh* b = actor->beh;
                FxSpawnMsg m;
                memset(&m, 0, 0x20);
                m.fx = sd.unk28;
                m.size = 0x18;
                SendMsg(spawned->handle, 0xC04, &m);
                b->spawned = spawned->handle;
            }
            fn_80158C3C(&actor->f84, 0x12DD2E2A, -1, -1, -1, -1, -1);
            fn_80122108(200.0f, 500.0f, 500.0f, 100.0f, 0.75f, 0.4f, 0, actor->handle, &actor->f84, 0x12DD2E2A,
                        500.0f, actor->handle);
        }
        break;
    case 0x1B83833F: {
        HostBeh* b = actor->beh;
        gFassveStates[b->state].setState(actor, b->next);
        gFassveStates[b->next].enter(actor);
        break;
    }
    }
    return 1;
}

extern HostState gFassveStates[];
void RangeResetFields(void* p);
extern "C" int fn_80212730(int handle);
extern "C" void fn_8008DE4C(int anim, int a, int b, int c);
struct Owner;
int OwnerId(Owner* o);
extern "C" int fn_800B42E0(float* pos, int actor, int priority, u32 flags, float value);
extern "C" float fn_800A1394(float x);
void MineSetFlagByOwner(int owner, int flag);
int MemFlagIsSet(void* c, int bit);
extern "C" void fn_800FC764(int who, int arg);
void ConditionUpdateBit(void* c, int bit, int on);
inline float fabsf(float x) { return __fabsf(x); }
int ConditionSetBit(void* cond, int bit, int set);
void Vec3Set(Vec3* v, float x, float y, float z);
extern "C" void fn_801BB69C(Actor* actor);
extern "C" void fn_800B5004(float* dst, float* src);
extern "C" void fn_800BBCA8(Actor* actor);
int gFassveAssets[16];
void MemCopyVec3(float* dst, float* src);
void RangeResetPending(void* range);

int FassveEvent(int msg, Actor* actor) {
    if (!actor) {
        return 0;
    }
    switch (msg) {
    case 0x1B83833F: {
        HostBeh* b = actor->beh;
        gFassveStates[b->state].setState(actor, b->next);
        gFassveStates[b->next].enter(actor);
    }
    }
    return 1;
}

extern "C" int fn_801B942C(Actor* actor, int next);
int fn_801B942C(Actor* actor, int next) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    QuerySetFloat(b->target, 0x2B4784C0, 0.0f);
    ConditionSetBit(actor->conditions, 0x46, 1);
    b->next = next;
    if (b->state == 4) {
        ConditionSetBit(actor->conditions, 11, 0);
    }
    return 1;
}

extern "C" int fn_801B94FC(Actor* actor, int next) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    if (next == 11) {
        return 1;
    }
    b->next = next;
    ConditionSetBit(actor->conditions, 0, 0);
    ConditionSetBit(actor->conditions, 4, 0);
    if (b->state == 2) {
        ConditionUpdateBit(actor->conditions, 11, 0);
    }
    return 0;
}

extern "C" int fn_801B9590(Actor* actor, int next) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    b->next = next;
    if (b->state == 4) {
        ConditionSetBit(actor->conditions, 11, 0);
    }
    return 1;
}

int FassveSetPendingResetCondition(Actor* actor, int pending) {
    HostBeh* beh;
    if (actor == 0) {
        return 0;
    }
    beh = actor->beh;
    beh->next = pending;
    ConditionSetBit(actor->conditions, 0, 0);
    return 1;
}

extern "C" int fn_801B962C(Actor* actor, int next) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    ConditionSetBit(actor->conditions, 0, 0);
    actor->f240 = 0.0f;
    actor->f244 = 0.0f;
    actor->f248 = 0.0f;
    b->next = next;
    ConditionSetBit(actor->conditions, 4, 0);
    return 0;
}

extern "C" int fn_801B96B0(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    Vec3Set(&actor->vec27C, 0.0f, 0.0f, 0.0f);
    fn_801BB69C(actor);
    if (b->f20 < 0.0f) {
        return 4;
    }
    if (HasCondition(actor->conditions, 9) != 0) {
        return 11;
    }
    float t = b->f1C - actor->f138;
    b->f1C = t;
    if (t <= 0.0f) {
        fn_800FC764(OwnerId((Owner*)actor), 0);
    }
    return b->state;
}

extern "C" int fn_801B9774(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    Vec3Set(&actor->vec27C, 0.0f, 0.0f, 0.0f);
    fn_801BB69C(actor);
    return b->state;
}

int FassveGetState1(Actor* actor) {
    HostBeh* b;
    if (!actor) {
        return 0;
    }
    b = actor->beh;
    fn_801BB69C(actor);
    return b->state;
}

int FassveGetState3(Actor* actor) {
    HostBeh* b;
    if (!actor) {
        return 0;
    }
    b = actor->beh;
    if (HasCondition(actor->conditions, 9) != 0 && HasCondition(actor->conditions, 10) == 0 &&
        HasCondition(actor->conditions, 11) == 0) {
        return 10;
    }
    fn_801BB69C(actor);
    return b->state;
}

int FassveGetState2(Actor* actor) {
    HostBeh* b;
    if (!actor) {
        return 0;
    }
    b = actor->beh;
    fn_801BB69C(actor);
    return b->state;
}

extern "C" int fn_801B98E4(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    fn_801BB69C(actor);
    if (HasCondition(actor->conditions, 9) != 0 && HasCondition(actor->conditions, 10) == 0 &&
        HasCondition(actor->conditions, 11) == 0) {
        return 10;
    }
    if (fabsf(actor->vec27C.z) < 1.0f) {
        return b->next;
    }
    return b->state;
}

extern "C" int fn_801B998C(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    return b->state;
}

extern "C" int fn_801B99A8(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    fn_801BB69C(actor);
    fn_800B42E0(&actor->f84, actor->handle, 1, 2, 101.0f);
    if (HasCondition(actor->conditions, 9) != 0 && HasCondition(actor->conditions, 10) == 0 &&
        HasCondition(actor->conditions, 11) == 0) {
        return 10;
    }
    float t = b->f1C - actor->f138;
    b->f1C = t;
    if (t <= 0.0f) {
        actor->flags914 = 0;
        ConditionSetBit(actor->conditions, 0x46, 1);
        MineSetFlagByOwner(actor->handle, 1);
        fn_800FC764(OwnerId((Owner*)actor), 0);
    } else {
        actor->flags914 = 0xE0000000;
        actor->flags914 |= (int)(100.0f * (fabsf(fn_800A1394(b->f1C / 8.0f)) / 2.0f + 0.35f));
    }
    return b->state;
}

extern "C" int fn_801B9AEC(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 8;
    }
    b = actor->beh;
    ConditionSetBit(actor->conditions, 0x46, 0);
    fn_801BB69C(actor);
    if (HasCondition(actor->conditions, 9) != 0 && HasCondition(actor->conditions, 10) == 0 &&
        HasCondition(actor->conditions, 11) == 0) {
        return 10;
    }
    float v = actor->vec27C.z;
    if (v < 0.0f) {
        v = -v;
    }
    if (v > 35.0f) {
        return 9;
    }
    if (b->state == 1 && MemFlagIsSet(actor->conditions, 9) == 0) {
        return 8;
    }
    if (b->state != 0 && MemFlagIsSet(actor->conditions, 9) != 0) {
        return 0;
    }
    return b->state;
}

float GfxOwnerBrightness(u32 id);

extern "C" int fn_801B9C04(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 1;
    b->next = 1;
    if (GfxOwnerBrightness(OwnerId((Owner*)actor)) <= 0.0f) {
        HostEnterState(actor, rand() % 2);
    } else {
        HostEnterState(actor, rand() % 2 + 2);
    }
    ConditionSetBit(actor->conditions, 0, 1);
    return 1;
}

extern "C" int fn_801B9F5C(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 0;
    b->next = 1;
    if (GfxOwnerBrightness(OwnerId((Owner*)actor)) <= 0.0f) {
        HostEnterState(actor, 0);
    } else {
        HostEnterState(actor, 1);
    }
    return 1;
}

extern "C" int fn_801BA26C(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 7;
    b->next = 8;
    ConditionSetBit(actor->conditions, 11, 0);
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BA424(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 6;
    b->next = 7;
    b->f20 = 10000.0f;
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BA5D0(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 5;
    b->next = 6;
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BA774(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 4;
    b->next = 8;
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BA918(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 3;
    b->next = 3;
    b->f20 = 5000.0f;
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BAAC0(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 2;
    b->next = 3;
    b->f1C = 5000.0f;
    float zero[3];
    zero[0] = 0.0f;
    zero[1] = 0.0f;
    zero[2] = 0.0f;
    actor->f288 = 0;
    actor->f26C = 0;
    fn_800B5004(&actor->f240, zero);
    MemCopyVec3((float*)actor->conditions, zero);
    fn_800BBCA8(actor);
    RangeResetPending(actor->conditions);
    ConditionSetBit(actor->conditions, 11, 1);
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BACC4(Actor* actor) {
    HostBeh* b;
    if (actor == 0) {
        return 0;
    }
    b = actor->beh;
    b->state = 11;
    b->next = 11;
    b->f1C = 5000.0f;
    actor->f10C = (void*)RangeResetFields;
    if (actor->f5F0 == 0 || fn_80212730(actor->handle) != -1) {
        ConditionSetBit(actor->conditions, 0, 1);
        fn_8008DE4C(actor->anim, 0, b->f8, 24);
    }
    if (HasCondition(actor->conditions, 10) == 0) {
        ConditionSetBit(actor->conditions, 9, 0);
        ConditionSetBit(actor->conditions, 10, 1);
        ActorPlayAnim(actor->handle, 0xDC04E3D5, actor->handle);
    }
    return 1;
}

extern "C" int fn_801BADB0(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 10;
    b->next = 11;
    ConditionSetBit(actor->conditions, 0, 1);
    ConditionSetBit(actor->conditions, 9, 1);
    if (actor->f5F0 == 0 || fn_80212730(actor->handle) != -1) {
        ConditionSetBit(actor->conditions, 0, 1);
        int bone;
        if (actor->f214 == -1) {
            bone = 8;
        } else {
            int r = ModelBoneNodeChain(actor->model2, ModelBoneName(actor->model2, actor->f214), gFassveAssets, 16);
            if (r == -1) {
                bone = 8;
            } else {
                bone = r;
            }
        }
        HostEnterState(actor, bone);
    }
    return 1;
}

extern "C" int fn_801BAFF4(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 9;
    b->next = 8;
    ConditionSetBit(actor->conditions, 0, 1);
    if (actor->vec27C.z > 0.0f) {
        gFassveStates[b->state].type = 0xFF45A5A5;
    } else {
        gFassveStates[b->state].type = 0xDAB4FC08;
    }
    HostEnterState(actor);
    return 1;
}

// Message 0x401 reply: a float at +0x10.
struct Msg401 {
    u8 pad00[0x10];
    float f10;       // 0x10
    u8 pad14[0xC];
};

extern "C" int fn_801BB1F8(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 12;
    b->next = 12;
    QueryGetFloat(&b->f1C, 0x4B000000, 0x6A055115);
    if ((int)((u32)b->target >> 24) == 2 && actor->f924 == 0) {
        Msg401 q;
        SendMsg(b->target, 0x401, &q);
        if (q.f10 > 0.0f) {
            QuerySetFloat(b->target, 0x2B4784C0, b->f1C);
        }
    }
    ConditionSetBit(actor->conditions, 0, 1);
    ConditionSetBit(actor->conditions, 70, 0);
    HostEnterState(actor);
    return 1;
}

extern "C" int fn_801BB4D8(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    b->state = 8;
    b->next = 8;
    ConditionSetBit(actor->conditions, 0, 1);
    HostEnterState(actor);
    ConditionSetBit(actor->conditions, 70, 1);
    return 1;
}

void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void SplineQuatRotateRamp(float* pose, float f, int a, int b, u32 id);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void BoneGetMatrix(Mtx34* m, void* bone);
void MtxGetEuler(Vec3* rot, const Mtx34* m);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void EulerNormalize(Vec3* in, Vec3* out);
int ModelAnimate(int model, char* bones, int a);
int ModelFindBone(int model, int name);
void ModelSetMatrix(int model, Mtx34* m, char* bones);
extern "C" void fn_800913EC(int anim, Vec3* out, float scale);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
extern "C" float fn_800E1020(float* v);
extern "C" void fn_800E1098(float* out, float* in, float len);
extern "C" void fn_8016D4EC(float* a, float* b);
extern "C" int fn_8008EA9C(int anim, int a);
void AnimApply(int anim, char* bones, int a, int count);

static inline float ClampMotion(float value, float limit) {
    float lo = -limit;
    return value < lo ? lo : (value > limit ? limit : value);
}

static inline float TurnRate(Actor* actor) {
    return actor->animSet->c0 * actor->f138 / 1000.0f;
}

extern "C" void fn_801BB69C(Actor* actor) {
    int bone1;
    int bone2;
    PlaceF place;
    Mtx34 motion;
    Mtx34 matrix;
    Vec3 rot;
    Vec3 delta;

    HostBeh* b = actor->beh;
    fn_800913EC(actor->anim, &delta, actor->f138);
    int anim = ModelAnimate(actor->model2, (char*)actor->pose, 1);
    AnimApply(actor->anim, (char*)actor->pose, anim, actor->animCount);

    if (HasCondition(actor->conditions, 10) == 0 && HasCondition(actor->conditions, 9) == 0 &&
        HasCondition(actor->conditions, 11) == 0) {
        bone1 = ModelFindBone(actor->model2, AssetFind(0xF1754BF2, 0x922BF04E));
        bone2 = ModelFindBone(actor->model2, AssetFind(0xF1754BF2, 0x21C5E0));
        SplineQuatRotateRamp((float*)actor->pose, actor->rot.x, bone1, bone2, actor->animSet->id);
    }
    if (!HasCondition(actor->conditions, 13) && !HasCondition(actor->conditions, 12)) {
        actor->rot.x = ClampMotion(actor->rot.x, actor->animSet->lim);
        if (-999999.0f != b->f10) {
            actor->f8C = b->f10 + actor->pose->z;
        }
        actor->pz = (int)actor->f8C;
        {
            PoseRec* pose = actor->pose;
            pose->x = 0.0f;
            pose->y = 0.0f;
            pose->z = 0.0f;
        }
        if (HasCondition(actor->conditions, 0)) {
            b->f24 += delta.x;
            b->f28 += delta.y;
            b->f2C += delta.z;
            ActorGetMatrix(&motion, actor);
            fn_800A0168(&motion, &motion);
            fn_800A0030(&delta, &motion, &delta);
            if (actor->f138 > 0.0f) {
                actor->f240 = delta.x;
                actor->f244 = delta.y;
                actor->f248 = delta.z;
                actor->f248 = 0.0f;
                float scale = 1000.0f / actor->f138;
                actor->f240 *= scale;
                actor->f244 *= scale;
                actor->f248 *= scale;
            } else {
                actor->f240 = 0.0f;
                actor->f244 = 0.0f;
                actor->f248 = 0.0f;
            }
        } else {
            float turn = actor->vec27C.z;
            float tilt = actor->vec27C.x;
            if (turn > 1.1920929e-07f) {
                float rate = TurnRate(actor);
                actor->rot.z += rate < turn ? rate : turn;
            } else if (turn < -1.1920929e-07f) {
                float rate = TurnRate(actor);
                actor->rot.z += -rate > turn ? -rate : turn;
            }
            if (tilt > 1.1920929e-07f) {
                float rate = TurnRate(actor);
                actor->rot.x += rate < tilt ? rate : tilt;
            } else if (tilt < -1.1920929e-07f) {
                float rate = TurnRate(actor);
                actor->rot.x += -rate > tilt ? -rate : tilt;
            }
        }
        EulerNormalize(&actor->rot, &actor->rot);
        if (HasCondition(actor->conditions, 0) == 0 && MemFlagIsSet(actor->conditions, 4) == 0) {
            float len = fn_800E1020(&actor->f240);
            fn_8016D4EC(&actor->f240, &actor->rot.x);
            fn_800E1098(&actor->f240, &actor->f240, len);
        }
        Vec3Set(&rot, actor->rot.z, 0.0f, 0.0f);
        EulerNormalize(&rot, &rot);
        MtxSetEuler((Mtx34*)&place.rot, &rot);
        place.pos.x = (float)actor->px;
        place.pos.y = (float)actor->py;
        place.pos.z = (float)actor->pz;
        PlacementToMatrix((Mtx34*)actor, &place);
        ModelSetMatrix(actor->model2, (Mtx34*)&place, (char*)actor->pose);
    } else if (HasCondition(actor->conditions, 12)) {
        if (fn_8008EA9C(actor->anim, 0) != 0) {
            if (HasCondition(actor->conditions, 12)) {
                BoneGetMatrix((Mtx34*)&place, actor->pose);
                MtxGetEuler(&actor->rot, (Mtx34*)&place);
                PlacementToMatrix((Mtx34*)actor, &place);
                PoseRec* pp = actor->pose;
                actor->f84 = pp->x;
                actor->f88 = pp->y;
                actor->f8C = pp->z;
                pp = actor->pose;
                actor->px = (int)pp->x;
                actor->py = (int)pp->y;
                actor->pz = (int)pp->z;
            } else {
                Vec3Set(&rot, actor->rot.z, 0.0f, 0.0f);
                EulerNormalize(&rot, &rot);
                MtxSetEuler((Mtx34*)&place, &rot);
                place.pos.x = (float)actor->px;
                place.pos.y = (float)actor->py;
                place.pos.z = (float)actor->pz;
                PlacementToMatrix((Mtx34*)actor, &place);
            }
        }
        ModelSetMatrix(actor->model2, 0, (char*)actor->pose);
    } else {
        fn_800913EC(actor->anim, &delta, actor->f138);
        float g = b->f10;
        if (-999999.0f != g) {
            actor->f8C = g + actor->pose->z;
            actor->pose->z = 0.0f;
        }
        actor->pz = (int)actor->f8C;
        ActorGetMatrix(&matrix, actor);
        fn_800A0168(&matrix, &matrix);
        fn_800A0030(&delta, &matrix, &delta);
        actor->f240 = delta.x;
        actor->f244 = delta.y;
        actor->f248 = delta.z;
        actor->f248 = 0.0f;
        float scale = 1000.0f / actor->f138;
        actor->f240 *= scale;
        actor->f244 *= scale;
        actor->f248 *= scale;
        Vec3Set(&rot, actor->rot.z, 0.0f, 0.0f);
        EulerNormalize(&rot, &rot);
        MtxSetEuler((Mtx34*)&place, &rot);
        place.pos.x = (float)actor->px;
        place.pos.y = (float)actor->py;
        place.pos.z = (float)actor->pz;
        PlacementToMatrix((Mtx34*)actor, &place);
        ModelSetMatrix(actor->model2, (Mtx34*)&place, (char*)actor->pose);
    }
}

int gFassveTexAsset[2] = { -1, 0 };

HostState gFassveStates[13] = {
    { 0x1B854C37, fn_801B9F5C, fn_801B94FC, FassveGetState3, FassveEvent, "" },
    { 0x0E1A94A8, fn_801B9C04, FassveSetPendingResetCondition, fn_801B9AEC, FassveEvent, "" },
    { 0x4FEF6E4C, fn_801BAAC0, fn_801B94FC, fn_801B9774, FassveEvent, "" },
    { 0x6A5089FD, fn_801BA918, fn_801B9590, fn_801B96B0, FassveEvent, "" },
    { 0x169F2494, fn_801BA774, fn_801B9590, FassveGetState2, FassveEvent, "" },
    { 0x91CDA13D, fn_801BA5D0, fn_801B94FC, FassveGetState3, FassveEvent, "" },
    { 0x6DBF368F, fn_801BA424, fn_801B962C, fn_801B9AEC, FassveEvent, "" },
    { 0x7CE29345, fn_801BA26C, fn_801B94FC, FassveGetState3, FassveEvent, "" },
    { 0xA8BE217B, fn_801BB4D8, fn_801B9590, fn_801B9AEC, FassveEvent, "" },
    { 0x967B1E50, fn_801BAFF4, fn_801B9590, fn_801B98E4, FassveEvent, "" },
    { 0x1F6F94F6, fn_801BADB0, fn_801B962C, FassveGetState1, fn_801B916C, "" },
    { 0x967B1E50, fn_801BACC4, fn_801B962C, fn_801B998C, 0, "" },
    { 0xA8BE217B, fn_801BB1F8, fn_801B942C, fn_801B99A8, (int (*)(int, Actor*))fn_801B8FC0, "" },
};

inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

inline u32 StrHash(const char* s, u32 h) {
    int i;

    if (s == 0) {
        return 0;
    }
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

struct MsgC14 {
    int unk0;       // 0x00
    int unk4;       // 0x04
    int handle;     // 0x08
    u32 key;        // 0x0C
};

inline int SendC14(int to, int unk4, int handle, u32 key) {
    MsgC14 c;
    c.handle = handle;
    c.key = key;
    c.unk4 = unk4;
    return SendMsg(to, 0xC14, &c);
}

struct MsgHost {
    Actor* actor;   // 0x00
    int unk04;      // 0x04
    int unk08;      // 0x08
    int key;        // 0x0C
    int unk10;      // 0x10
    u32 type;       // 0x14
    u8 pad18[0x2C];
    int unk44;      // 0x44
};

struct MsgSave {
    Actor* actor;   // 0x00
    int size;       // 0x04: room left
    u8* buf;        // 0x08
    int used;       // 0x0C
    int ok;         // 0x10
};

struct Msg40B {
    int unk0;       // 0x00
    int unk4;       // 0x04
    int unk8;       // 0x08
    int unk0C;      // 0x0C
    int unk10;      // 0x10
};


extern "C" int fn_80049940();
extern "C" void fn_80090390(int anim, int a);
extern "C" void fn_8013F4B8(Actor* a, u32 handle);
extern "C" void fn_800A3210(Actor* a);
extern "C" void fn_802C24E4(void* a, void* b);
extern "C" float fn_800CC2D0(Actor* a, int b, int c, void* d);
extern "C" void fn_8028C188(Buffer* b, char* data, int len);
String operator+(const String& a, const String& b);
extern "C" void* memcpy(void* dst, const void* src, u32 n);
void MineSlotsNotifyTarget(u32 handle);
void MineSlotsNotifyEither(u32 handle);
void StatSet(int stat, int kind, int index, float value);
void ActorRender(Actor* a);
extern unsigned long lbl_803A59A8[8];

// Reads a saved block's tag word and checks it against the hash of the block's name.
inline int SaveCheckTag(MsgSave* m, const char* name) {
    if (m->used < 4) {
        return 0;
    } else {
        u32* p = (u32*)m->buf;

        m->used += 4;
        m->size -= 4;
        m->buf += 4;
        if (*p == StrHash(name)) {
            return 1;
        } else {
            return 0;
        }
    }
}

inline int TargetHandle(AiTarget* t) {
    if (t != 0) {
        return t->handle;
    }
    return -1;
}

// Last part of message 0xC14. An ordinary function that the compiler inlines: its -1.0f comes before the constants of
// the handler in the pool, and retail tests the actor for null again here.
int FassveKeyMsg(MsgHost* m) {
    Actor* o = m->actor;
    HostBeh* b;

    if (o == 0) {
        return 0;
    }
    b = o->beh;
    switch (m->key) {
    case 0xEE14BF26:
        b->f20 = -1.0f;
        return 1;
    }
    return 0;
}

// Tells the thing the host stands on who hit the host. Inline: retail reads the sender before the call of OwnerId and
// keeps it in the register of an inline's value.
inline int SendHitToGround(Actor* a, HostBeh* b, int from) {
    int id = OwnerId((Owner*)a);

    if (b->f14 == -1) {
        return 0;
    }
    MsgC14 c;
    c.handle = id;
    c.key = 0x44A2E959;
    c.unk4 = from;
    return SendMsg(b->f14, 0xC14, &c);
}

extern "C" int fn_801BBE28(int msg, MsgHost* m);
int fn_801BBE28(int msg, MsgHost* m) {
    Actor* a = m->actor;
    HostBeh* b = a->beh;
    void* data = m;
    MsgResult res;
    Msg400 q;
    Msg40B r;
    u32 tag;

    switch (msg) {
    case 0xC14:
        switch (m->key) {
        case 0x1FF464:
            if (b->target != 0 && b->target != -1 && ((int)((u32)m->unk04 >> 24) != 1 || fn_802A1D04() != 3)) {
                int ok = 1;

                if ((int)((u32)b->target >> 24) == 2) {
                    float v;
                    QueryGetFloat(&v, b->target, 0x2B4784C0);
                    if (v == 0.0f) {
                        SendC14(0x4B000000, b->target, b->target, 0x7C3F4E3E);
                        ok = 0;
                    }
                }
                if (ok) {
                    SendC14(0x4B000000, b->target, b->target, 0x53D74347);
                }
                QuerySetFloat(b->target, 0x2B4784C0, 0.0f);
                if ((int)((u32)m->unk04 >> 24) != 1) {
                    if (m->unk04 != b->target) {
                        SendC14(0x4B000000, b->target, m->unk04, 0x7C3F4E3E);
                    }
                    int v;
                    QueryGet(&v, 0x4B000000, 0x2D88B734);
                    if (v != 0) {
                        fn_8013F4B8(a, a->handle);
                    }
                }
            }
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                SendC14(0x53000000, 5, a->handle, 0x2840341C);
            }
            return 1;
        case 0x6C345908: {
            int v;
            MineSlotsNotifyEither(a->handle);
            QueryGet(&v, 0x4B000000, 0x1512C7);
            if (v != 0) {
                StatSet(0x7BFB940D, 3, OwnerId((Owner*)a) & 0xFFFFFF, 0.0f);
            }
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                SendC14(0x53000000, 5, a->handle, 0xEB4A0875);
            }
            b->target = -1;
            b->f30 = -1;
            fn_800A3210(a);
            return 1;
        }
        case 0x39CB0CB0:
            MineSlotsNotifyTarget(a->handle);
            if (b->target != -1) {
                if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                    SendC14(0x53000000, 5, a->handle, 0x2840341C);
                }
                gFassveStates[b->state].setState(a, 12);
                gFassveStates[12].enter(a);
            }
            b->f30 = -1;
            return 1;
        case 0x672F35C2:
            b->f1C = 999999.0f;
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                SendC14(0x53000000, 5, a->handle, 0xEB4A0875);
            }
            if (b->target == m->unk08) {
                QuerySetFloat(b->target, 0x2B4784C0, 0.0f);
            }
            b->target = m->unk08;
            b->f30 = m->unk08;
            break;
        case 0xFCFCA566:
            if (b->spawned != -1) {
                SendMsg(b->spawned, 0x400, &res);
                ActorRender((Actor*)res.p);
                b->spawned = -1;
            }
            return 1;
        }
        return FassveKeyMsg(m);
    case 0x407:
        if (fn_800C5210(OwnerId((Owner*)a), msg, data) != 0) {
            return 1;
        }
        if (MemFlagIsSet(a->conditions, 10) != 0) {
            return 1;
        }
        if (m->type == 0x672F35C2) {
            int ok = 0;

            fn_80090390(a->anim, 0);
            ConditionSetBit(a->conditions, 13, 0);
            ConditionSetBit(a->conditions, 12, 0);
            ConditionSetBit(a->conditions, 14, 1);
            a->f918 = -999999.0f;
            b->f10 = fn_800CC2D0(a, 1, 0, &b->f14);
            if (a->f904 > 0.0f) {
                if (a->f924 == 0) {
                    ok = SendHitToGround(a, b, m->unk08);
                } else {
                    ok = 0;
                    a->f924 = 0;
                }
                for (int i = 0; i < 4; i++) {
                    if (a->handle == lbl_803A59A8[i * 2]) {
                        lbl_803A59A8[i * 2] = 0;
                        lbl_803A59A8[i * 2 + 1] = 0;
                        break;
                    }
                }
            }
            if (ok != 0) {
                int v;
                QueryGet(&v, 0x4B000000, 0x1512C7);
                if (v != 0) {
                    StatSet(0x7BFB940D, 3, OwnerId((Owner*)a) & 0xFFFFFF, 0.0f);
                }
                QuerySetFloat(b->target, 0x2B4784C0, 0.0f);
                fn_800FC764(OwnerId((Owner*)a), 0);
                return 1;
            }
            if (HasCondition(a->conditions, 12) != 0) {
                ConditionSetBit(a->conditions, 12, 0);
                fn_80090390(a->anim, 0);
            }
            if (b->state != 12) {
                gFassveStates[b->state].setState(a, 8);
                gFassveStates[8].enter(a);
            }
            ConditionUpdateBit(a->conditions, 11, 0);
            return 1;
        }
        if (m->type == 0x75715902) {
            fn_802C24E4(&m->pad18[0], &m->pad18[0xC]);
        } else if (m->type == 0x403548D0) {
            return 1;
        }
        {
            int r2;

            if (m->unk44 == -1) {
                r2 = 8;
            } else {
                r2 = ModelBoneNodeChain(a->model2, ModelBoneName(a->model2, m->unk44), gFassveAssets, 16);
                if (r2 == -1) {
                    r2 = 8;
                }
            }
            if (r2 == 0) {
                *(float*)&m->key = (float)a->animSet->a30;
            }
        }
        return 0;
    case 0x409:
        return 0;
    case 0x40A: {
        q.actor = a;
        q.ownerId = OwnerId((Owner*)a);
        m->actor->msgFn(0x400, &q);
        u32 h = StrHash("QUERY", m->unk08);
        if (ActorPlayAnim(OwnerId((Owner*)a), h, m->unk04) != 0) {
            m->key = 0;
            return 1;
        }
        if (MemFlagIsSet(a->conditions, 11) != 0) {
            return 1;
        }
        if (a->f904 > 0.0f && (q.flags & 2)) {
            if (m->unk08 == 0x3CA34BD6) {
                m->key = 0x1379C466;
                return 1;
            }
            if (m->unk08 == 0x7C44EC3D) {
                if (fn_80049940() != 0) {
                    m->key = 0xA53F7E23;
                    return 1;
                }
                r.unk4 = 0;
                r.unk0C = -1;
                m->key = 0xF21581DE;
                r.unk8 = m->key;
                r.unk0C = AssetFind(0xC0A77187, 0x25A645);
                SendMsg(m->unk04, 0x40B, &r);
                return 1;
            }
        }
        return 0;
    }
    case 0x7102: {
        MsgSave* s = (MsgSave*)data;

        if (b != 0) {
            if (s->size < 0x48) {
                s->ok = 0;
                return 1;
            }
            tag = StrHash("[FASSVE]");
            memcpy(s->buf, &tag, 4);
            s->used += 4;
            s->size -= 4;
            s->buf += 4;
            memcpy(s->buf, b, 0x44);
            s->used += 0x44;
            s->size -= 0x44;
            s->buf += 0x44;
            return 1;
        }
        return 1;
    }
    case 0x7103: {
        MsgSave* s = (MsgSave*)data;

        if (b != 0) {
            if (s->used < 0x48) {
                s->ok = 0;
                return 1;
            }
            if (!SaveCheckTag(s, "[FASSVE]")) {
                return 1;
            }
            memcpy(b, s->buf, 0x44);
            s->used -= 0x44;
            s->buf += 0x44;
            return 1;
        }
        return 1;
    }
    case 0x803:
        if (b != 0) {
            gFassveStates[b->state].enter(a);
        }
        return 0;
    case 0x41E:
        switch (m->unk04) {
        case 0xAD8576FA: {
            String name(gFassveStates[b->state].name);
            String newline("\n");
            const String& text = name + newline;

            fn_8028C188((Buffer*)&m->key, text.mData, text.mLength);
            return 0;
        }
        case 0x6C47D293:
            m->key = b->f30;
            return 1;
        case 0x1E4326A:
            m->key = b->target;
            return 1;
        case 0xDC13F8AB:
            {
                u8 busy = 0;

                if (b->f30 != -1 || b->target != -1) {
                    busy = 1;
                }
                m->key = busy ? 0 : 1;
            }
            return 1;
        case 0x717E6E02:
            m->key = (a->link != 0) ? TargetHandle(a->link->target) : -1;
            return 1;
        }
        return 0;
    case 0:
        HostFadeMsg(a, b);
        return 0;
    case 0x7300:
        HostFadeMsg(a, b);
        return 0;
    }
    return 0;
}

extern "C" int fn_8008EA9C(int anim, int a);

extern "C" int fn_801BCFA8(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    HostBeh* b = actor->beh;
    if (b->state != 12) {
        if (actor->f13C > 100.0f) {
            return 0;
        }
        if (actor->fEC == 10) {
            return 0;
        }
    }
    if (b->f18 > 0.0f) {
        b->f18 = b->f18 - actor->f138;
    }
    if (b->f10 == -99987.6f) {
        actor->f918 = -999999.0f;
        b->f10 = fn_800CC2D0(actor, 1, 0, 0);
    }
    if ((fn_8008EA9C(actor->anim, 0) == 0 || fn_8008EA9C(actor->anim, 0) == 2) &&
        HasCondition(actor->conditions, 13) == 0 && HasCondition(actor->conditions, 10) == 0) {
        gFassveStates[b->state].enter(actor);
    }
    int next;
    if (actor->f220 == 4) {
        fn_801BB69C(actor);
        next = b->state;
    } else {
        next = gFassveStates[b->state].getState(actor);
    }
    if (next != b->state) {
        if (gFassveStates[b->state].setState(actor, next) != 0) {
            gFassveStates[next].enter(actor);
        }
    }
    return 1;
}

void FassveDestroy(Actor* actor) {
    actor->cb110 = 0;
    VFree(actor->beh);
    actor->beh = 0;
}

struct Msg0C14 {
    int unk0;        // 0x00
    int kind;        // 0x04
    int handle;      // 0x08
    int hash;        // 0x0C
};

void TextureLoad(short* ids, int count);
extern int gFassveTexAsset[2];
extern "C" void fn_800CDD10();
extern "C" int fn_801BCFA8(Actor* actor);

extern "C" void fn_801BD1C8(int unused, Actor* actor) {
    if (actor != 0) {
        gFassveTexAsset[0] = AssetFind(0xF2E2BEB8, 0xEDA570C7);
        short tex = (short)gFassveTexAsset[0];
        TextureLoad(&tex, 1);
        HostBeh* b = (HostBeh*)VAlloc(0x44);
        if (b == 0) {
            actor->beh = 0;
            return;
        }
        actor->beh = b;
        actor->cb110 = fn_801BCFA8;
        actor->cb118 = fn_800CDD10;
        actor->animFlagFC = 0;
        actor->f100 = 0;
        actor->f108 = 0;
        actor->f114 = 0;
        actor->cb118 = 0;
        actor->anim11C = 0;
        b->f10 = -99987.6f;
        b->f18 = 0.0f;
        b->f1C = 5000.0f + (float)(Rand() % 5000);
        b->spawned = -1;
        b->target = -1;
        b->f30 = -1;
        if (HasCondition(actor->conditions, 11) != 0) {
            b->state = 3;
            b->next = 3;
        } else if (HasCondition(actor->conditions, 10) != 0) {
            b->state = 10;
            b->next = 11;
        } else if (actor->f904 > 0.0f) {
            b->state = 8;
            b->next = 8;
        } else {
            b->state = 10;
            b->next = 11;
        }
        if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
            Msg0C14 m;
            m.handle = actor->handle;
            m.hash = 0x2840341C;
            m.kind = 5;
            SendMsg(0x53000000, 0xC14, &m);
        }
        gFassveAssets[0] = AssetFind(0xF1754BF2, 0x21C5E0);
        gFassveAssets[1] = AssetFind(0xF1754BF2, 0x24805F);
        gFassveAssets[2] = AssetFind(0xF1754BF2, 0x101844CC);
        gFassveAssets[3] = AssetFind(0xF1754BF2, 0x48874F6E);
        gFassveAssets[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
        gFassveAssets[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
        gFassveAssets[6] = AssetFind(0xF1754BF2, 0xD9404234);
        gFassveAssets[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
        gFassveAssets[8] = AssetFind(0xF1754BF2, 0x922BF04E);
        gFassveAssets[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
        gFassveAssets[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
        gFassveAssets[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
        gFassveAssets[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
        gFassveAssets[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
        gFassveAssets[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
        gFassveAssets[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
    }
}
