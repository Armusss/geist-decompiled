// u_801AE50C.cpp (0x801AE50C-0x801B47CC): an enemy character (mode-enter and per-mode update functions, the 8-mode table at .data 0x803AAE18).
// Split from the old u_801AE50C (0x801AE50C-0x801BEC4C). Names are descriptive guesses; matched against retail
// unless noted.
// Boundary evidence (split 2026-11-22): own .sdata2 pool 0x804D8870-0x804D8938 (0.0f at 0x804D8880, the 0x4330 double at
// 0x804D8890), own .sdata 0x804D3180-0x804D31C0, .rodata 0x80348510-0x803485E8 (a 0x78-byte table, then the string pool
// that starts with the shared ghost-action names and holds "Ghost_Speed_01_L"), .data 0x803AAE18-0x803AAE98 (mode
// table that points only at functions in this range) and .sbss 0x804D5170. AiIsZero_801B47BC is taken by address in
// fn_801B455C. The next file has its own 0x4330 double (0x804D8940).

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"
#include <math.h>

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

inline int QueryGet(int* out, int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    int ret = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return ret;
}

// Animation set of a character type (three words used here).
struct AiAnimSet {
    u8 pad00[0x14];
    int a14;         // 0x14
    int a18;         // 0x18
    int a1C;         // 0x1C
    int a20;         // 0x20
    int a24;         // 0x24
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
    u32 flags31C;    // 0x31C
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
    int unk7DC;      // 0x7DC
    u8 pad7E0[0x14FC - 0x7E0];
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
int HasCondition(void* conditions, int id);
void ActorPlayAnim(int a, u32 b, int c);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int bone, int* out, int n);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
extern "C" int fn_80175EFC(int v);
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_800A1BC8(int a, int b, int c, int d, int e);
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
int AssetFind(u32 table, u32 key);
extern "C" int fn_801B7B88(int action, void* p);

// Per-enemy data block (descriptive guess; only the fields used here).
struct EnemyData {
    int f0;          // 0x00
    int state;       // 0x04
    int f8;          // 0x08
    int fC;          // 0x0C: -1 unless held
    int f10;         // 0x10: handle of the body this one follows
    int f14;         // 0x14
    float f18;       // 0x18
    float f1C;       // 0x1C
    float f20;       // 0x20: scale target
    float f24;       // 0x24: time left
    float f28;       // 0x28
    float f2C;       // 0x2C
    int f30;         // 0x30
    float f34;       // 0x34
    float f38;       // 0x38
    float f3C;       // 0x3C
    float f40;       // 0x40: phase
    float f44;       // 0x44: last value of the phase's sine
    float f48;       // 0x48
    float f4C;       // 0x4C
    float f50;       // 0x50
};

// Character description shared by the objects of one type (only the fields used here).
struct EnemyDesc {
    u32 type;          // 0x00
    u8 pad04[0xC - 0x04];
    int fC;            // 0x0C
    u8 pad10[0x30 - 0x10];
    int health;        // 0x30
    u8 pad34[0xE4 - 0x34];
    float scale[3];    // 0xE4
    float fF0;         // 0xF0
    float fF4[3];      // 0xF4
    u8 pad100[0x16C - 0x100];
    int f16C;          // 0x16C: extra-trail asset, 0 for none
};

// Steering block at 0x270; its first word group doubles as the condition bits (same layout as FollowState in
// u_800A6F18.cpp).
struct EnemyFollow {
    Vec3 offset;       // 0x00
    Vec3 rot;          // 0x0C
    int index;         // 0x18
    float scale;       // 0x1C
    int mode;          // 0x20
    u32 flags;         // 0x24
    u8 pad28[0x38 - 0x28];
    float f38;         // 0x38
    float f3C;         // 0x3C
    float angle;       // 0x40
};

// Rotation part of an object's placement.
struct EnemyRot {
    float m[3][3];
};

// Behaviour object with a data block at 0x130 (descriptive guess).
// The body held by the object at +0x5EC: its own health copy sits at a type-dependent offset.
struct EnemyHeld {
    u8 pad00[0x38];
    int handle;      // 0x38
    u8 pad3C[0x904 - 0x3C];
    float health904; // 0x904: type 4
    u8 pad908[0x1500 - 0x908];
    float health1500; // 0x1500: type 2 (player)
};

struct EnemyLink {
    void* callback;  // 0x00: fn_801B35F0, with owner as its second argument
    struct EnemyObj* owner; // 0x04
    float f8;        // 0x08
    u8 padC[0x14 - 0xC];
    EnemyHeld* held; // 0x14
    u8 pad18[0x60 - 0x18];
    float f60;       // 0x60
    u8 pad64[0xBC - 0x64];
    int fBC;         // 0xBC: handle, -1 when none
    u8 padC0[0xDC - 0xC0];
    int (*cbDC)(int msg, void* data); // 0xDC: first chance at a message
};

struct ExtraHolder;

struct EnemyObj {
    EnemyRot rot;    // 0x00
    IVec3 pos;       // 0x24: fixed-point position
    u8 pad30[0x38 - 0x30];
    int handle;      // 0x38
    u8 pad3C[0x4C - 0x3C];
    int flags4C;     // 0x4C
    u8 pad50[0x84 - 0x50];
    float x;         // 0x84
    float y;         // 0x88
    float z;         // 0x8C
    u8 pad90[0xC4 - 0x90];
    EnemyDesc* desc; // 0xC4
    u8 padC8[0xCC - 0xC8];
    int model;       // 0xCC
    int fD0;         // 0xD0
    int fD4;         // 0xD4
    u8 padD8[0xE0 - 0xD8];
    int fE0;         // 0xE0: bone name shaken by the draw function
    int fE4;         // 0xE4: model node name
    u8 padE8[0xF0 - 0xE8];
    char* bones;     // 0xF0
    u8 padF4[0xFC - 0xF4];
    void* cbFC;      // 0xFC
    u8 pad100[0x104 - 0x100];
    int unk104;      // 0x104: cleared on release
    u8 pad108[0x10C - 0x108];
    void* cb10C;     // 0x10C: state copy callback
    u8 pad110[0x130 - 0x110];
    EnemyData* data; // 0x130
    u8 pad134[0x138 - 0x134];
    float f138;      // 0x138
    float f13C;      // 0x13C
    u8 pad140[0x214 - 0x140];
    int f214;        // 0x214: bone last hit
    u8 pad218[0x240 - 0x218];
    Vec3 vel;        // 0x240
    float pitch;     // 0x24C
    float f250;      // 0x250
    float yaw;       // 0x254
    float f258;      // 0x258
    u8 pad25C[0x270 - 0x25C];
    EnemyFollow follow; // 0x270
    u8 pad2B4[0x5B0 - 0x2B4];
    u8 skill[0x5B8 - 0x5B0]; // 0x5B0: set from the difficulty (fn_800CD5D8)
    float f5B8;      // 0x5B8
    u8 pad5BC[0x5D0 - 0x5BC];
    int i5D0;        // 0x5D0
    u8 pad5D4[0x5EC - 0x5D4];
    EnemyLink* link; // 0x5EC
    ExtraHolder* trail; // 0x5F0
    void* f5F4;      // 0x5F4
    u8 pad5F8[0x600 - 0x5F8];
    void* cb600;     // 0x600
    void* cb604;     // 0x604
    u8 pad608[0x894 - 0x608];
    u8 sm894[0x8EC - 0x894]; // 0x894
    int itemState;   // 0x8EC
    int f8F0;        // 0x8F0
    u8 pad8F4[0x8F8 - 0x8F4];
    int f8F8;        // 0x8F8
    float f8FC;      // 0x8FC
    u8 pad900[0x904 - 0x900];
    float health;    // 0x904
    u8 pad908[0x918 - 0x908];
    float f918;      // 0x918
    float f91C;      // 0x91C
};

// One row of the unit's mode table (.data 0x803AAE18).
struct EnemyModeRow {
    int (*enter)(void* o);
    int (*leave)(EnemyObj* o);
    int (*update)(EnemyObj* o);
    const char* name; // 0x0C
};

extern "C" {
int fn_801B135C(void* oArg);
int fn_801B0F14(void* oArg);
int fn_801B0D5C(void* oArg);
int fn_801B0BA4(void* oArg);
int fn_801B0858(void* oArg);
int fn_801AFF7C(void* oArg);
int fn_801AF7EC(void* oArg);
int fn_801AF71C(EnemyObj* o);
int fn_801AF674(EnemyObj* o);
int fn_801AF5AC(EnemyObj* o);
bool fn_801AF4D0(EnemyObj* o);
bool fn_801AF410(EnemyObj* o);
int fn_801AEEF0(void* oArg);
}
int EnemyEnterWander(void* oArg);
int EnemyEnterMode6(void* oArg);
int EnemyEnterMode7(void* oArg);
int EnemyMsg801B027C(EnemyObj* o);
int AiReturnTrue_801B0290();
int AiReturnTrue_801B0298();
int AiReturnTrue_801B02A0();
int EnemyMsg801B02A8(EnemyObj* o);
int EnemyMsg801B02BC(EnemyObj* o);
int EnemyMsg801B02D0(EnemyObj* o);
int EnemyMsg801B02E4(EnemyObj* o);

typedef int (*EnemyModeFn)(EnemyObj* o);

EnemyModeRow lbl_803AAE18[8] = {
    { fn_801B135C, EnemyMsg801B02E4, (EnemyModeFn)fn_801AFF7C, "" },
    { fn_801B0F14, EnemyMsg801B02D0, (EnemyModeFn)fn_801AF7EC, "" },
    { fn_801B0D5C, EnemyMsg801B02BC, fn_801AF71C, "" },
    { fn_801B0BA4, EnemyMsg801B02A8, fn_801AF674, "" },
    { EnemyEnterWander, (EnemyModeFn)AiReturnTrue_801B02A0, fn_801AF5AC, "" },
    { fn_801B0858, (EnemyModeFn)AiReturnTrue_801B0298, (EnemyModeFn)fn_801AF4D0, "" },
    { EnemyEnterMode6, (EnemyModeFn)AiReturnTrue_801B0290, (EnemyModeFn)fn_801AF410, "" },
    { EnemyEnterMode7, EnemyMsg801B027C, (EnemyModeFn)fn_801AEEF0, "" },
};
void* ActorGet(int index);
int ActorCount();
extern float lbl_804D5170;

extern "C" int rand();
// Random value in 0..1 (the same inline as in the sibling units).
static inline float RandUnit() {
    return (float)rand() / 32767.0f;
}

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
void ConditionUpdateBit(void* c, int bit, int on);
extern "C" void fn_80118084(void* link, u32 hash, void* data);
extern "C" int fn_800B949C(u32 hash, int* out, int n, int x);
extern "C" int fn_800B26B8(EnemyObj* o);
extern "C" void fn_800B261C(EnemyObj* o, int kind, EnemyObj** out);
extern "C" int fn_801B1F18(EnemyObj* o);
extern "C" int fn_801B1594(EnemyObj* o, EnemyData* d);

// Picks the next goal: a random entry of a table or the result of the planner.
inline int EnemyPickGoal(EnemyObj* o) {
    int list[16];
    int goal;
    if (0.5f * (o->f5B8 * (float)o->i5D0) > RandUnit()) {
        goal = fn_801B1F18(o);
    } else {
        int n = fn_800B949C(0x6D8FDBFF, list, 0x10, 1);
        if (n == 0) {
            goal = -1;
        } else {
            goal = list[Rand() % n];
        }
    }
    return goal;
}

// Enters the wander mode (state 4); shared tail of several mode-enter functions.
// An inline copy of EnemyEnterWander: retail repeats the null check and copies the object.
static inline int EnemyStartWander(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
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
    return 1;
}

extern float lbl_804D31A8;
extern float lbl_804D31AC;
extern "C" void fn_8016EEF4(int v);
extern "C" void fn_80073E80(Actor* a);
extern "C" void fn_800B4C50(float a, float b, float* pos, int c, int d, int e);
extern "C" void fn_8016D68C(void* dst, void* src);
extern "C" int fn_80116E08(Actor* a);
extern "C" int fn_800E0DBC(void* v);

struct Actor;
void ActorGetMatrix(Mtx34* mtx, const Actor* actor);
void MtxGetEuler(Vec3* out, const Mtx34* mtx);
void EulerNormalize(Vec3* out, Vec3* in);
void Vec3Set(Vec3* v, float x, float y, float z);
float ActorAngleToPos(void* self, Vec3* pos);
void FollowGetTargetPos(void* follow, Vec3* out);
void* FollowGetTargetObj(void* follow);
int MemFlagIsSet(void* bits, int index);
extern "C" void fn_800BB8B8(void* obj, Vec3* out);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" float fn_800E1020(Vec3* v);

// Reply of message 0x411: the placement of a named bone.
struct EnemyBoneMsg {
    int unk0;        // 0x00
    u32 bone;        // 0x04
    int unk8;        // 0x08
    int unkC;        // 0x0C
    Placement place; // 0x10
};

static inline float EnemyClamp(float x, float lo, float hi) {
    float r;
    if (x < lo) {
        r = lo;
    } else if (x > hi) {
        r = hi;
    } else {
        r = x;
    }
    return r;
}

// The zero test of the shared VecNormalize (game/vecnorm.h: the same three locals in the same order).
static inline bool VecIsZero(const Vec3* v) {
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);
    return (ax > 1.1920929e-07f) + (ay > 1.1920929e-07f) + (az > 1.1920929e-07f) == 0;
}

// Steers the enemy towards its follow target: movement offset, turn angles and the speed scales of its type
// (the enemy version of FollowOffsetUpdate).
extern "C" int fn_801AE50C(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyFollow* st = &o->follow;
    EnemyData* d = o->data;
    float baseX = o->x;
    float baseY = o->y;
    float baseZ = o->z;
    Mtx34 mtx;
    EnemyBoneMsg msg;
    Vec3 dir;
    Vec3 pos;
    Vec3 euler;
    Vec3 ang;
    Vec3 delta;
    fn_800BB8B8(o, &pos);
    st->offset.x = pos.x - baseX;
    st->offset.y = pos.y - baseY;
    st->offset.z = pos.z - baseZ;

    u32 type;
    if (st->mode != 0 && MemFlagIsSet(st, 0x16) && (type = o->desc->type) != 0x8FA05C1A && type != 0x00013C05 &&
        type != 0xE0AB9B4F && type != 0x0000FFF5 && type != 0x04624485 && type != 0x04A86D09) {
        FollowGetTargetPos(st, &ang);
        st->angle = ActorAngleToPos(o, &ang);

        msg.bone = AssetFind(0xF1754BF2, 0x8C73DFA9);
        SendMsg(o->handle, 0x411, &msg);

        ActorGetMatrix(&mtx, (Actor*)&msg.place);
        MtxGetEuler(&euler, &mtx);
        euler.z -= o->yaw;
        EulerNormalize(&euler, &euler);

        while (st->angle < -180.0f) {
            st->angle += 360.0f;
        }
        while (st->angle >= 180.0f) {
            st->angle -= 360.0f;
        }

        st->angle = EnemyClamp(st->angle, euler.z - 60.0f, euler.z + 60.0f);

        EnemyObj* target = (EnemyObj*)FollowGetTargetObj(st);
        if (target != 0) {
            msg.bone = AssetFind(0xF1754BF2, 0x21C5E0);
            SendMsg(o->handle, 0x411, &msg);

            IVec3 from;
            from.x = msg.place.pos.x;
            from.y = msg.place.pos.y;
            from.z = msg.place.pos.z;
            SendMsg(target->handle, 0x411, &msg);

            IVec3 to;
            to.x = msg.place.pos.x;
            to.y = msg.place.pos.y;
            to.z = msg.place.pos.z;
            to.x -= from.x;
            to.y -= from.y;
            to.z -= from.z;
            delta.x = to.x;
            delta.y = to.y;
            delta.z = to.z;
            fn_8016D440(&euler, &delta);
            st->rot.x = euler.x;
        }
    } else {
        st->angle = 0.0f;
    }

    if (MemFlagIsSet(st, 4)) {
        if (!MemFlagIsSet(st, 0x16) || __fabsf(st->angle - o->f258) < 20.0f) {
            FollowGetTargetPos(st, &pos);
        }
    } else if (fn_800E1020(&o->vel) < 1.1920929e-07f) {
        pos.x = baseX;
        pos.y = baseY;
        pos.z = baseZ;
    }

    pos.x -= baseX;
    pos.y -= baseY;
    pos.z -= baseZ;

    if (!VecIsZero(&pos)) {
        fn_8016D440(&dir, &pos);
        Vec3Set(&st->rot, dir.z - o->yaw, dir.x - o->pitch, 0.0f);
        if (HasCondition(st, 0x38)) {
            st->rot.z += 180.0f;
        }
        EulerNormalize(&st->rot, &st->rot);
    } else {
        Vec3Set(&st->rot, 0.0f, -o->pitch, 0.0f);
    }

    if (!MemFlagIsSet(st, 4) && !MemFlagIsSet(st, 0x16)) {
        st->rot.x = -o->pitch;
    }

    st->f3C = d->f34 * o->desc->fF4[o->follow.index];
    st->f38 = d->f34 * o->desc->fF0;
    st->scale = d->f34 * o->desc->scale[o->follow.index];

    if (o->desc->fC == 0x00012EC1 && MemFlagIsSet(&o->follow, 4)) {
        st->scale *= 0.6666f;
    }
    return 1;
}

int FollowOffsetUpdate(void* self);
float fn_80017084(float degrees);
extern "C" void fn_8016D614(Vec3* out, Vec3* a, Vec3* b);
extern "C" void fn_8016D648(Vec3* out, Vec3* a, Vec3* b);
extern float lbl_804D31B0;
extern float lbl_804D31B4;
extern float lbl_804D31B8;

static inline void Vec3Scale(Vec3* v, float s) {
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

// Blends this body with the one it follows, with a weight that pulses with time.
extern "C" int fn_801AEA0C(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyData* d;
    EnemyObj* other;
    EnemyObj* o = (EnemyObj*)oArg;
    d = o->data;
    Actor* msg[8];
    if (SendMsg(d->f10, 0x400, msg) == 0 || msg[0] == 0) {
        return FollowOffsetUpdate(o);
    }
    other = (EnemyObj*)msg[0];
    float t = lbl_804D31B4 * fn_80017084(0.04f * d->f38);
    t += lbl_804D31B0;
    fn_8016D68C(&o->pitch, &other->pitch);
    FollowOffsetUpdate(o);
    FollowOffsetUpdate(other);
    Vec3 turn;
    fn_8016D614(&turn, &other->follow.rot, &o->follow.rot);
    turn.z *= t;
    turn.x *= t;
    turn.y *= t;
    fn_8016D648(&o->follow.rot, &o->follow.rot, &turn);
    o->follow.rot.x *= 0.1f;
    Vec3Scale(&other->follow.offset, t);
    Vec3Scale(&o->follow.offset, 1.0f - t);
    o->follow.offset.x += other->follow.offset.x;
    o->follow.offset.y += other->follow.offset.y;
    o->follow.offset.z += other->follow.offset.z;
    return 1;
}

struct PhysLink {
    u8 pad00[0xBC];
    int handle;      // 0xBC
};

struct PhysObj {
    u8 pad00[0x270];
    float vel[3];    // 0x270
    float v27C[4];   // 0x27C
    float f28C;      // 0x28C
    u8 pad290[0x2A8 - 0x290];
    float f2A8;      // 0x2A8
    float f2AC;      // 0x2AC
    u8 pad2B0[0x5EC - 0x2B0];
    PhysLink* link;  // 0x5EC
};

int EnemyCopyState(PhysObj* o) {
    void* msg[8];
    PhysObj* src;
    if (o == 0) {
        return 0;
    }
    if (SendMsg(o->link->handle, 0x400, msg) != 0 && msg[0] != 0) {
        src = (PhysObj*)msg[0];
    } else {
        return 1;
    }
    o->vel[0] = src->vel[0];
    o->vel[1] = src->vel[1];
    o->vel[2] = src->vel[2];
    fn_8016D68C(o->v27C, src->v27C);
    o->f2AC = src->f2AC;
    o->f2A8 = src->f2A8;
    o->f28C = src->f28C;
    return 1;
}

float EnemyZero() {
    return 0.0f;
}

extern "C" void fn_800B5BF8(void* obj, Vec3* out);

// Advances the pulse and blends the two bodies' vectors (fn_800B5BF8) with it; returns 0.4f unless the result is zero.
extern "C" float fn_801AEC68(void* oArg, Vec3* out) {
    if (oArg == 0) {
        return 0.0f;
    }
    EnemyData* d;
    EnemyObj* other;
    EnemyObj* o = (EnemyObj*)oArg;
    d = o->data;
    EnemyObj* msg[8];
    if (SendMsg(d->f10, 0x400, msg) != 0) {
        other = msg[0];
        d->f38 += o->f138;
        float t = lbl_804D31B4 * fn_80017084(0.04f * d->f38);
        t += lbl_804D31B0;
        t -= d->f3C * lbl_804D31B8;
        Vec3 a;
        Vec3 b;
        fn_800B5BF8(other, &a);
        fn_800B5BF8(o, &b);
        float s = 1.0f - t;
        Vec3Scale(&a, t);
        Vec3Scale(&b, s);
        out->x = a.x + b.x;
        out->y = a.y + b.y;
        out->z = a.z + b.z;
        if (VecIsZero(out)) {
            return 0.0f;
        }
        return 0.4f;
    }
    return 0.0f;
}

struct HitQuery {
    Actor* ignore;   // 0x00
    int* target;     // 0x04
    u8 pad08[0x20 - 0x08];
    Actor* owner;    // 0x20
    u8 pad24[0x30 - 0x24];
    int x;           // 0x30
    int y;           // 0x34
    int z;           // 0x38
};

int EnemyHitFilter(HitQuery* q, int* out) {
    Actor* h = q->ignore;
    if (h != 0) {
        if (h == q->owner) {
            return 0;
        }
        int t = (int)((u32)h->handle >> 24);
        if (t == 0x13) {
            if (fn_80116E08(h) == 0) {
                return 0;
            }
        } else if (t == 2 && PlayerInHost(h) != 0) {
            return 0;
        }
    }
    int* p = q->target;
    int v[3];
    v[0] = q->x - p[0];
    v[1] = q->y - p[1];
    v[2] = q->z - p[2];
    *out = fn_800E0DBC(v);
    return 2;
}

void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void FollowSetTargetVec(void* follow, Vec3* vec);
extern "C" int fn_80117FB4(void);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);
extern "C" int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
extern "C" void fn_8009F63C(Mtx34* out, Mtx34* in);
extern "C" void fn_8009F44C(IVec3* out, void* m, IVec3* in);
extern "C" int fn_80162940(void* sm, int id);
extern "C" void fn_80162610(void* obj, void* sm, int id);
extern float lbl_804D3180;
extern float lbl_804D3184;
extern float lbl_804D3188;
extern float lbl_804D318C;
extern float lbl_804D3190;
extern float lbl_804D3194;

// Data of message 0xC14.
struct EnemyReleaseMsg {
    int unk0;        // 0x00
    int unk4;        // 0x04
    int from;        // 0x08
    int hash;        // 0x0C
};

// An inline: the sender handle is read before the target is tested.
static inline void EnemySendRelease(int to, int from) {
    if (to != -1) {
        EnemyReleaseMsg release;
        release.from = from;
        release.hash = 0x771E036F;
        release.unk4 = 0;
        SendMsg(to, 0xC14, &release);
    }
}

// Per-frame update while following a body: pulse, meter, move towards it and look for it along a ray.
extern "C" int fn_801AEEF0(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    if (d->f10 == -1) {
        return 1;
    }
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x3529A482:
        break;
    }
    if (d->f8 == -1) {
        return 1;
    }
    Vec3 pos;
    fn_800BB8B8(o, &pos);
    d->f40 += o->f138;
    float wave = fn_80017084(d->f40 * lbl_804D3194);
    float rise;
    switch (o->i5D0) {
    case 0:
        rise = lbl_804D3180;
        break;
    case 1:
        rise = lbl_804D3184;
        break;
    case 2:
        rise = lbl_804D3188;
        break;
    case 3:
        rise = lbl_804D318C;
        break;
    default:
        rise = lbl_804D3184;
        break;
    }
    if (d->f44 * wave < 0.0f) {
        d->f3C += 0.001f * o->f138 * rise;
    } else {
        d->f3C -= 0.001f * o->f138 * lbl_804D3190;
        d->f3C = d->f3C > 0.0f ? d->f3C : 0.0f;
    }
    d->f44 = wave;

    if (d->f3C >= 1.0f) {
        EnemySendRelease(d->f10, o->handle);
    }
    float az = __fabsf(pos.z);
    float ay = __fabsf(pos.y);
    float ax = __fabsf(pos.x);
    if ((ax > 1.1920929e-07f) + (ay > 1.1920929e-07f) + (az > 1.1920929e-07f)) {
        pos.x -= o->x;
        pos.y -= o->y;
        pos.z -= o->z;
        pos.z = 0.0f;
        fn_800E1098(&pos, &pos, 350.0f);
        pos.z = -300.0f;
        pos.x += o->x;
        pos.y += o->y;
        pos.z += o->z;
        FollowSetTargetVec(&o->follow, &pos);
        ConditionUpdateBit(&o->follow, 4, 1);
    }

    int best = 5000;
    d->f14 = 0;
    IVec3 reach;
    reach.x = 0;
    reach.y = 5000;
    reach.z = 0;
    Mtx34 m;
    int box[6];
    EnemyObj* msg[8];
    SendMsg(d->f10, 0x400, msg);
    int type = (u32)d->f10 >> 24;
    if (type == 2) {
        PlacementToMatrix(&m, (PlaceF*)((u8*)msg[0] + 0x1C0));
        fn_8009F63C(&m, &m);
        fn_8009F44C(&reach, &m, &reach);
        box[3] = o->pos.x + reach.x;
        box[4] = o->pos.y + reach.y;
        box[5] = o->pos.z + reach.z;
        box[0] = o->pos.x;
        box[1] = o->pos.y;
        box[2] = o->pos.z;
        fn_8001F928(o, box, 0x20000000, (void*)EnemyHitFilter, &best);
        if (best < Rand() % 1500 + 1500) {
            d->f14 = 1;
        }
    } else if (type == 0x13) {
        EnemyObj* other = msg[0];
        fn_8009F44C(&reach, o, &reach);
        box[3] = o->pos.x + reach.x;
        box[4] = o->pos.y + reach.y;
        box[5] = o->pos.z + reach.z;
        box[0] = o->pos.x;
        box[1] = o->pos.y;
        box[2] = o->pos.z;
        fn_8001F928(o, box, 0x20000000, (void*)EnemyHitFilter, &best);
        if (best < Rand() % 1500 + 1500 && fn_80162940(o->sm894, 2) != 0) {
            float theirs = RandUnit();
            float ours = RandUnit();
            if (o->f5B8 * ours > other->f5B8 * theirs) {
                fn_80162610(o, o->sm894, 2);
            }
        }
    }
    return 0;
}

// Mode query: true when the mode is one of two, or nothing is being followed up (data->f8 is -1).
extern "C" bool fn_801AF410(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x30A0D567:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x3529A482:
    case 0x6D5846FD:
        break;
    }
    return d->f8 == -1;
}

// The same query with one more mode in the list.
extern "C" bool fn_801AF4D0(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0x30A0D567:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x6D5846FD:
    case 0x3529A482:
        break;
    }
    return d->f8 == -1;
}

// The same kind of query for the followed body: always true while f10 is set.
extern "C" int fn_801AF5AC(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if (d->f10 != -1) {
        return 1;
    }
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x3529A482:
    default:
        if (d->f8 == -1) {
            return 1;
        }
        return 0;
    }
}

// Whether the object's tag is one of three (or fn_80117FB4 says no).
extern "C" int fn_801AF674(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x3529A482:
        return 1;
    }
    return 0;
}

// Counts down data->f18 by the frame time unless the mode is one of three; true once it has run out.
extern "C" int fn_801AF71C(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0xACBEC0A8:
        return 1;
    case 0x3529A482:
        return 1;
    }
    return (d->f18 -= o->f138) <= 0.0f;
}

// Message 0x407 (damage); same layout as u_80181644's DamageMsg.
struct EnemyDamageMsg {
    void* target;    // 0x00
    void* source;    // 0x04
    int owner;       // 0x08
    float amount;    // 0x0C
    float f10;       // 0x10
    int hash;        // 0x14
    IVec3 pos;       // 0x18
    IVec3 normal;    // 0x24
    IVec3 dir;       // 0x30
    int material;    // 0x3C
    int f40;         // 0x40
    int bone;        // 0x44
    int surface;     // 0x48
    float force;     // 0x4C
    float f50;       // 0x50
    int f54;         // 0x54: set to 1 on entry, 0 on death
    int result;      // 0x58
};

extern "C" void fn_8016D4EC(Vec3* out, Vec3* in);
extern "C" void* memset(void* dst, int value, unsigned long size);
extern "C" void* fn_800A3990(int handle);

struct Owner;
float OwnerValue(Owner* o, void* target);        // 0x800AA050

// The mode 1 target search over list 0x53FA489C; each helper is inlined twice in fn_801B0F14, the second also in fn_801AF7EC.
static inline int EnemyRandomSpot() {
    int list[16];
    int found;
    int n = fn_800B949C(0x53FA489C, list, 0x10, 1);
    if (n == 0) {
        found = -1;
    } else {
        found = list[Rand() % n];
    }
    return found;
}

static inline int EnemyNearestSpot(EnemyObj* o) {
    int i;
    float best = 3.4028235e38f;
    int found = -1;
    int list[16];
    int n = fn_800B949C(0x53FA489C, list, 0x10, 1);
    if (n == 0) {
        found = -1;
    } else {
        for (i = 0; i < n; i++) {
            EnemyObj* msg[8];
            SendMsg(list[i], 0x400, msg);
            float value = OwnerValue((Owner*)o, msg[0]);
            if (value < best) {
                best = value;
                found = list[i];
            }
        }
    }
    return found;
}

// -1.0f or 1.0f (the same block stands twice in fn_801AF7EC).
static inline float SignOf(float v) {
    float size = __fabsf(v);
    return v / size;
}

// An angle in degrees with whole turns removed (the same block appears twice in fn_801AF7EC).
static inline float EnemyWrapDegrees(float a) {
    return a - 360.0f * (float)(int)(a / 360.0f);
}

extern float lbl_804D319C;

// The part of a followed body used below: its float placement.
struct EnemyBodyPlace {
    u8 pad00[0x1C0];
    PlaceF place;    // 0x1C0
};

// Per-frame update while following: picks a new spot now and then, hurts itself on another timer, and
// steers towards the clearest of ten probe rays.
extern "C" int fn_801AF7EC(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    switch (d->f0) {
    case 0x3147A953:
        return 1;
    case 0xACBEC0A8:
        return 1;
    }
    if (o->link->fBC == -1) {
        return 1;
    }
    if ((d->f18 -= o->f138) <= 0.0f) {
        d->f18 = 7000.0f * RandUnit() + 1500.0f;
        d->f8 = EnemyNearestSpot(o);
    }
    if ((d->f1C -= o->f138) <= 0.0f && o->health > 0.0f) {
        EnemyDamageMsg damage;
        memset(&damage, 0, sizeof(damage));
        damage.target = o;
        damage.amount = 30.0f;
        damage.hash = 0x8E6B7D5C;
        damage.source = o;
        damage.owner = o->handle;
        damage.pos = o->pos;
        SendMsg(o->handle, 0x407, &damage);
        if (o->link->fBC == -1) {
            return 1;
        }
        d->f1C = 200.0f;
    }

    IVec3 reach[10] = {
        {0, 10000, 0},     {0, -10000, 0},     {0, 10000, 600},    {0, 10000, -600},    {600, 10000, 0},
        {-600, 10000, 0},  {600, 10000, 600},  {-600, 10000, 600}, {600, 10000, -600},  {-600, 10000, -600},
    };
    int i;
    int bestIndex;
    int best = -1;
    bestIndex = -1;
    ConditionUpdateBit(&o->follow, 4, 1);
    d->f48 += o->f138 * RandUnit();

    Placement frame;
    IVec3 eye;
    if ((int)((u32)o->link->fBC >> 24) == 2) {
        EnemyBodyPlace* msg[8];
        SendMsg(o->link->fBC, 0x400, msg);
        EnemyBodyPlace* body = msg[0];
        PlacementToMatrix((Mtx34*)&frame, &body->place);
        fn_8009F63C((Mtx34*)&frame, (Mtx34*)&frame);
        eye.x = (int)body->place.pos.x;
        eye.y = (int)body->place.pos.y;
        eye.z = (int)body->place.pos.z;
    } else {
        frame = *(Placement*)fn_800A3990(o->link->fBC);
        eye = frame.pos;
    }

    int boxes[10][6];
    int hit;
    for (i = 0; i < 10; i++) {
        fn_8009F44C(&reach[i], &frame, &reach[i]);
        boxes[i][3] = eye.x + reach[i].x;
        boxes[i][4] = eye.y + reach[i].y;
        boxes[i][5] = eye.z + reach[i].z;
        boxes[i][0] = eye.x;
        boxes[i][1] = eye.y;
        boxes[i][2] = eye.z;
        if (fn_8001F928(o, boxes[i], 0x20000000, (void*)EnemyHitFilter, &hit) != 0 && hit > best) {
            best = hit;
            bestIndex = i;
        }
    }

    Vec3 unused;
    Vec3 first;
    first.x = (float)reach[0].x;
    first.y = (float)reach[0].y;
    first.z = (float)reach[0].z;
    fn_8016D440(&unused, &first);
    if (bestIndex > -1) {
        Vec3 dir;
        dir.x = (float)reach[bestIndex].x;
        dir.y = (float)reach[bestIndex].y;
        dir.z = (float)reach[bestIndex].z;
        float length = fn_800E1020(&dir);
        Vec3 angles;
        fn_8016D440(&angles, &dir);
        Vec3 turn;
        fn_8016D614(&turn, &angles, (Vec3*)&o->pitch);
        turn.z = 4.0f * SignOf(turn.z);
        turn.x = 4.0f * SignOf(turn.x);
        if (EnemyWrapDegrees(0.3f * d->f48) < lbl_804D319C) {
            turn.x *= -1.0f;
        }
        if (EnemyWrapDegrees(0.5f * d->f48) < lbl_804D319C) {
            turn.z *= -1.0f;
        }
        fn_8016D648(&angles, (Vec3*)&o->pitch, &turn);
        fn_8016D4EC(&dir, &angles);
        fn_800E1098(&dir, &dir, length);
        IVec3 step;
        step.y = (int)dir.y;
        step.z = (int)dir.z;
        step.x = (int)dir.x;
        boxes[bestIndex][3] = eye.x + step.x;
        boxes[bestIndex][4] = eye.y + step.y;
        boxes[bestIndex][5] = eye.z + step.z;
        boxes[bestIndex][0] = eye.x;
        boxes[bestIndex][1] = eye.y;
        boxes[bestIndex][2] = eye.z;
        // Retail passes boxes[i] with i left at 10 by the loop, one past the end.
        fn_8001F928(o, boxes[i], 0x20000000, (void*)EnemyHitFilter, &hit);
        dir.x = (float)boxes[bestIndex][3];
        dir.y = (float)boxes[bestIndex][4];
        dir.z = (float)boxes[bestIndex][5];
        step.x = o->pos.x - eye.x;
        step.y = o->pos.y - eye.y;
        step.z = o->pos.z - eye.z;
        dir.x += (float)step.x;
        dir.y += (float)step.y;
        dir.z += (float)step.z;
        FollowSetTargetVec(&o->follow, &dir);
    }
    return 0;
}

int ConditionSetBit(void* cond, int bit, int set);
extern "C" int fn_801174B0(EnemyObj* o, EnemyObj* other);
extern "C" void fn_800B6CAC(EnemyObj* o, void* fn);
extern "C" void fn_800B6D04(EnemyObj* o, void* fn);
extern "C" void fn_800B5028();
extern "C" int fn_8016F120(int sound, IVec3* pos);
extern "C" void fn_8016EDD8(int handle, IVec3* pos);
extern float lbl_804D31A4;
extern float lbl_804D31A8;
extern float lbl_804D31AC;
extern int lbl_804D31BC;

// Per-frame update: lets the size pulse (with its looping sound) and takes hold of the body it has reached.
extern "C" int fn_801AFF7C(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    if (fn_80117FB4() == 0) {
        return 1;
    }
    if (d->f24 > 0.0f) {
        d->f24 -= o->f138;
        if (d->f24 <= 0.0f) {
            d->f20 = 1.39f;
        }
    }
    if (d->f24 <= 0.0f) {
        if (o->f91C < d->f20) {
            o->f91C += 0.39f * (o->f138 / lbl_804D31A4);
            if (o->f91C > d->f20) {
                o->f91C = d->f20;
                d->f20 = 1.0f;
            }
        } else if (o->f91C > d->f20) {
            o->f91C -= 0.39f * (o->f138 / lbl_804D31A4);
            if (o->f91C < d->f20) {
                o->f91C = d->f20;
                d->f24 = Lerp(lbl_804D31A8, lbl_804D31AC, RandUnit());
            }
        }
        if (-1.0f == d->f50) {
            d->f50 = fn_8016F120(lbl_804D31BC, &o->pos);
        }
        fn_8016EDD8((int)d->f50, &o->pos);
    } else if (-1.0f != d->f50) {
        fn_8016EEF4((int)d->f50);
        d->f50 = -1.0f;
    }
    switch (d->f0) {
    case 0x3147A953: {
        EnemyObj* msg[8];
        SendMsg(d->f8, 0x400, msg);
        if (msg[0] != 0) {
            if (fn_801174B0(o, msg[0]) == 1 && (int)((u32)d->f8 >> 24) == 0x13) {
                EnemyObj* other = msg[0];
                fn_800B6CAC(o, (void*)fn_800B5BF8);
                fn_800B6CAC(o, (void*)fn_800B5028);
                fn_800B6D04(o, (void*)EnemyZero);
                ConditionSetBit(&o->follow, 0x2D, 0);
                fn_800B6CAC(other, (void*)fn_800B5BF8);
                fn_800B6CAC(other, (void*)fn_800B5028);
                fn_800B6D04(other, (void*)fn_801AEC68);
                ConditionSetBit(&other->follow, 0x2D, 0);
                o->cb10C = (void*)EnemyCopyState;
                other->cb10C = (void*)fn_801AEA0C;
            }
            return 1;
        }
        break;
    }
    case 0xACBEC0A8:
        return 1;
    }
    if (d->f8 == -1) {
        return 1;
    }
    return 0;
}

int EnemyMsg801B027C(EnemyObj* o) {
    o->data->f14 = 0;
    return 1;
}

int AiReturnTrue_801B0290() {
    return 1;
}

int AiReturnTrue_801B0298() {
    return 1;
}

int AiReturnTrue_801B02A0() {
    return 1;
}

int EnemyMsg801B02A8(EnemyObj* o) {
    o->data->f8 = -1;
    return 1;
}

int EnemyMsg801B02BC(EnemyObj* o) {
    o->data->f8 = -1;
    return 1;
}

int EnemyMsg801B02D0(EnemyObj* o) {
    o->data->f8 = -1;
    return 1;
}

int EnemyMsg801B02E4(EnemyObj* o) {
    EnemyData* d = o->data;
    d->f8 = -1;
    o->f91C = 1.0f;
    if (-1.0f != d->f50) {
        fn_8016EEF4((int)d->f50);
        d->f50 = -1.0f;
    }
    d->f24 = Lerp(lbl_804D31A8, lbl_804D31AC, RandUnit());
    return 1;
}

int EnemyEnterMode7(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    if (d->state != 7) {
        d->f3C = 0.0f;
    }
    d->state = 7;
    d->f0 = 0;
    d->f8 = EnemyPickGoal(o);
    d->f14 = 0;
    if (d->f8 == -1) {
        EnemyStartWander(o);
        return 1;
    }
    float speed = 1000.0f;
    int one = 1;
    ClearStateMachine(o);
    SetStateMachineState(o, 0xF1C37C5C);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    fn_80118084(o->link, 0x7B88DA40, &one);
    ConditionUpdateBit(&o->follow, 4, 1);
    return 1;
}

int EnemyEnterMode6(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 6;
    d->f0 = 0;
    d->f8 = fn_801B1594(o, d);
    if (d->f8 == -1) {
        EnemyStartWander(o);
        return 1;
    }
    float speed = 2500.0f;
    ClearStateMachine(o);
    SetStateMachineState(o, 0xDF1271D9);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    fn_80118084(o->link, 0x4A6C281E, (void*)1);
    return 1;
}

// Drops the goal (mode 5); with none left it goes straight back to wandering.
extern "C" int fn_801B0858(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 5;
    d->f0 = 0;
    d->f8 = -1;
    if (d->f8 == -1) {
        EnemyStartWander(o);
        return 1;
    }
    float speed = 300.0f;
    ClearStateMachine(o);
    SetStateMachineState(o, 0xF1C37C5C);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    return 1;
}

int EnemyEnterWander(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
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
    return 1;
}

// A random entry of the goal list (-1 when empty); inlined three times in each of fn_801B0BA4 and fn_801B0D5C
// (separate stack lists).
static inline int EnemyRandomGoal() {
    int list[16];
    int n = fn_800B949C(0x6D8FDBFF, list, 0x10, 1);
    if (n == 0) {
        return -1;
    }
    return list[Rand() % n];
}

// Enters mode 3: picks a goal (the same way whatever the difficulty) and heads there.
extern "C" int fn_801B0BA4(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 3;
    d->f0 = 0;
    float speed;
    int goal;
    switch (o->i5D0) {
    case 0:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    case 1:
    default:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    case 2:
    case 3:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    }
    d->f8 = goal;
    ClearStateMachine(o);
    SetStateMachineState(o, 0x469ABA3B);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    return 1;
}

// Enters mode 2 (same as mode 3 otherwise).
extern "C" int fn_801B0D5C(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 2;
    d->f0 = 0;
    float speed;
    int goal;
    switch (o->i5D0) {
    case 0:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    case 1:
    default:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    case 2:
    case 3:
        speed = 300.0f;
        goal = EnemyRandomGoal();
        break;
    }
    d->f8 = goal;
    ClearStateMachine(o);
    SetStateMachineState(o, 0x469ABA3B);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    return 1;
}

// Enters mode 1: heads for a spot picked by difficulty; falls back to mode 3 without one.
// Picks the next spot by difficulty. Inline: retail writes every result straight into the callee-saved register of
// one variable, as for a value returned through two levels of inlining.
static inline int EnemyPickSpot(EnemyObj* o) {
    int found;
    switch (o->i5D0) {
    case 0:
        found = EnemyRandomSpot();
        break;
    case 1:
    default:
        if (o->f5B8 < 0.3f) {
            found = EnemyRandomSpot();
        } else {
            found = EnemyNearestSpot(o);
        }
        break;
    case 2:
    case 3:
        found = EnemyNearestSpot(o);
        break;
    }
    return found;
}

extern "C" int fn_801B0F14(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 1;
    d->f0 = 0;
    d->f8 = EnemyPickSpot(o);
    d->f1C = 200.0f;
    d->f18 = 7000.0f * RandUnit() + 1500.0f;
    if (d->f8 == -1) {
        fn_801B0BA4(oArg);
        return 1;
    }
    float speed = 200.0f;
    int flag = 1;
    ClearStateMachine(o);
    SetStateMachineState(o, 0xF1C37C5C);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    fn_80118084(o->link, 0x7B88DA40, &flag);
    return 1;
}

extern "C" int fn_801B18CC(EnemyObj* o, EnemyData* d);

// Enters mode 0 with the planner's goal; falls back to mode 3 without one.
extern "C" int fn_801B135C(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    d->state = 0;
    d->f0 = 0;
    d->f8 = fn_801B18CC(o, d);
    if (d->f8 == -1) {
        fn_801B0BA4(oArg);
        return 1;
    }
    float speed = 300.0f;
    ClearStateMachine(o);
    SetStateMachineState(o, 0x469ABA3B);
    fn_80118084(o->link, 0x315C41D, &d->f8);
    fn_80118084(o->link, 0x33FA508, &speed);
    return 1;
}

struct Owner;
int OwnerId(Owner* o);                           // 0x800A3A40
int HandleToPlayer(int handle);                  // 0x800FD720
int PlayerTeam(int player);                      // 0x800FD68C
extern "C" int fn_800FD3EC(void);                // player count
extern "C" int fn_800FD6EC(int player);          // player handle
extern "C" void* memset(void* dst, int c, unsigned long n);

// The one field read from a player (handle type 2).
struct EnemyPreyPlayer {
    u8 pad00[0x2794];
    void* f2794;     // 0x2794
};

// Picks a team mate to go for: usually one that can be taken (a creature with a body, or a player with
// +0x2794 set), and by chance (rising with +0x5D0) the one with the lowest OwnerValue.
// The nearest team mate that can be possessed. Inline: retail moves the handle straight to its register.
static inline int EnemyNearestMate(EnemyObj* o) {
    int i;
    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
    float best = -1.0f;
    int found = -1;
    for (i = 0; i < fn_800FD3EC(); i++) {
        if (team == PlayerTeam(i)) {
            int handle = fn_800FD6EC(i);
            int reply;
            QueryGet(&reply, handle, 0xE321FA);
            if (reply != -1) {
                EnemyObj* msg[8];
                memset(msg, 0, 0x20);
                SendMsg(handle, 0x400, msg);
                if (msg[0] != 0) {
                    QueryGet(&reply, handle, 0x1C1A4CC9);
                    if (reply != -1) {
                        float value = OwnerValue((Owner*)o, msg[0]);
                        if (best < 0.0f || value < best) {
                            found = handle;
                            best = value;
                        }
                    }
                }
            }
        }
    }
    return found;
}

// A random team mate that already has a goal.
static inline int EnemyRandomMate(EnemyObj* o) {
    int i;
    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
    int found = -1;
    int n = fn_800FD3EC();
    int count = n + rand() % n;
    for (i = 0; i < count; i++) {
        if (team == PlayerTeam(i)) {
            int handle = fn_800FD6EC(i);
            int reply;
            QueryGet(&reply, handle, 0xE321FA);
            if (reply != -1) {
                EnemyObj* msg[8];
                memset(msg, 0, 0x20);
                SendMsg(handle, 0x400, msg);
                if (msg[0] != 0) {
                    int type = (u32)handle >> 24;
                    if (type == 0x13) {
                        if (msg[0]->data->f10 != -1) {
                            found = handle;
                        }
                    } else if (type == 2 && ((EnemyPreyPlayer*)msg[0])->f2794 != 0) {
                        found = handle;
                    }
                }
            }
        }
    }
    return found;
}

extern "C" int fn_801B1594(EnemyObj* o, EnemyData* d) {
    if (0.5f * (o->f5B8 * (float)o->i5D0) > RandUnit()) {
        return EnemyNearestMate(o);
    } else {
        return EnemyRandomMate(o);
    }
}

void* OwnerGetInfo(u32 handle);                  // 0x8002394C
extern "C" int fn_800BC01C(EnemyObj* o, Vec3* target);

// Reply to message 0x401 as used by the rival search below.
struct EnemyRivalReply {
    u8 pad00[0x10];
    float f10;       // 0x10
    u8 pad14[0x20 - 0x14];
};

// A living player of another team, starting at a random one. Inlined twice in fn_801B18CC (two identical
// blocks with their own stack buffers).
static inline int EnemyRandomRival(EnemyObj* o) {
    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
    int n = fn_800FD3EC();
    int found = -1;
    if (n < 0) {
        return found;
    }
    int count = n + rand() % n;
    for (int i = 0; i < count; i++) {
        int reply;
        int player = i % n;
        int handle = fn_800FD6EC(player);
        if (team != PlayerTeam(player) && handle != -1) {
            if (QueryGet(&reply, handle, 0xE321FA) != 0 && reply != -1) {
                EnemyObj* msg[8];
                SendMsg(handle, 0x400, msg);
                EnemyRivalReply info;
                SendMsg(handle, 0x401, &info);
                Msg40A ask;
                ask.actor = (Actor*)msg[0];
                ask.unk04 = o->handle;
                ask.anim = 0x3CA34BD6;
                if (SendMsg(handle, 0x40A, &ask) != 0 && info.f10 > 0.0f) {
                    found = handle;
                }
            }
        }
    }
    return found;
}

// The same with the lowest OwnerValue instead; also inlined twice.
static inline int EnemyNearestRival(EnemyObj* o) {
    int i;
    float best = 3.4028235e38f;
    int found = -1;
    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
    for (i = 0; i < fn_800FD3EC(); i++) {
        int handle = fn_800FD6EC(i);
        if (team != PlayerTeam(i) && handle != -1) {
            int reply;
            if (QueryGet(&reply, handle, 0xE321FA) != 0 && reply != -1) {
                EnemyObj* msg[8];
                SendMsg(handle, 0x400, msg);
                EnemyRivalReply info;
                SendMsg(handle, 0x401, &info);
                Msg40A ask;
                ask.actor = (Actor*)msg[0];
                ask.unk04 = o->handle;
                ask.anim = 0x3CA34BD6;
                if (SendMsg(handle, 0x40A, &ask) != 0 && info.f10 > 0.0f) {
                    float value = OwnerValue((Owner*)o, msg[0]);
                    if (value < best) {
                        best = value;
                        found = handle;
                    }
                }
            }
        }
    }
    return found;
}

// Picks a rival to go for, by difficulty (+0x5D0) and by +0x5B8; gives up (-1) when fn_800BC01C refuses
// its position.
extern "C" int fn_801B18CC(EnemyObj* o, EnemyData* d) {
    int found;
    switch (o->i5D0) {
    case 0:
        found = EnemyRandomRival(o);
        break;
    case 1:
    default:
        if (o->f5B8 < 0.3f) {
            found = EnemyRandomRival(o);
        } else {
            found = EnemyNearestRival(o);
        }
        break;
    case 2:
    case 3:
        found = EnemyNearestRival(o);
        break;
    }
    if (found != -1) {
        EnemyObj* info = (EnemyObj*)OwnerGetInfo(found);
        Vec3 pos;
        pos.x = (float)info->pos.x;
        pos.y = (float)info->pos.y;
        pos.z = (float)info->pos.z;
        if (fn_800BC01C(o, &pos) == 0) {
            found = -1;
        }
    }
    return found;
}

// The nearest goal (by OwnerValue, at least 3000 off) lying away from the current follow target; a random
// one when there is none.
extern "C" int fn_801B1F18(EnemyObj* o) {
    int i;
    float best = 3.4028235e38f;
    int found = -1;
    int list[16];
    int n = fn_800B949C(0x6D8FDBFF, list, 0x10, 1);
    EnemyObj* target = (EnemyObj*)FollowGetTargetObj(&o->follow);
    if (target == 0) {
        int kind = fn_800B26B8(o);
        fn_800B261C(o, kind, &target);
    }
    if (n == 0) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        EnemyObj* msg[8];
        SendMsg(list[i], 0x400, msg);
        float value = OwnerValue((Owner*)o, msg[0]);
        Vec3 to;
        to.x = (float)msg[0]->pos.x;
        to.y = (float)msg[0]->pos.y;
        to.z = (float)msg[0]->pos.z;
        to.x -= o->x;
        to.y -= o->y;
        to.z -= o->z;
        Vec3 away;
        if (target != 0) {
            away.x = (float)target->pos.x;
            away.y = (float)target->pos.y;
            away.z = (float)target->pos.z;
            away.x -= o->x;
            away.y -= o->y;
            away.z -= o->z;
        } else {
            away.x = to.x;
            away.y = to.y;
            away.z = to.z;
            Vec3Scale(&away, -1.0f);
        }
        float dot = away.x * to.x + away.y * to.y + away.z * to.z;
        if (value < best && value > 3000.0f && dot < 0.0f) {
            best = value;
            found = list[i];
        }
    }
    if (found == -1) {
        found = EnemyRandomGoal();
    }
    return found;
}

// Kept out of line: fn_801B3DE8 calls it twice in retail.
#pragma auto_inline off
// Chooses the next mode (the EnemyEnterMode number is this value) from what the enemy holds or follows.
extern "C" int fn_801B2168(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
    if (d->fC != -1) {
        if (d->f10 != -1) {
            return 7;
        }
        if (fn_801B1594(o, d) != -1 && o->f5B8 * RandUnit() > 0.5f) {
            return 6;
        }
        return 4;
    }
    if (o->link->fBC != -1) {
        return 1;
    }
    if (d->f18 > 0.0f) {
        return 2;
    }
    return 0;
}
#pragma auto_inline on

extern "C" int fn_800F7C64(int state, u32 hash);
extern "C" int fn_800FC3B8(int arg);
extern "C" void fn_80116E30(void* owner);
extern "C" void fn_80090390(int p, int value);
extern "C" void fn_801D55CC(void* p);
extern "C" void fn_800B20B8(EnemyObj* owner, int handle);
struct ExtraMsg;
void ExtraTrailApply(ExtraHolder* holder, ExtraMsg* msg);
void ExtraTrailAttach(ExtraHolder* holder);

// Tells the world (0x4B000000) who killed whom; inlined twice in fn_801B2268 (two message slots).
static inline void EnemySendKilled(int killer, int victim) {
    EnemyReleaseMsg msg;
    msg.from = killer;
    msg.hash = 0x7C3F4E3E;
    msg.unk4 = victim;
    SendMsg(0x4B000000, 0xC14, &msg);
}

// Damage (message 0x407).
extern "C" int fn_801B2268(EnemyObj* o, EnemyDamageMsg* msg) {
    EnemyData* d;
    int killed = 0;
    if (o == 0) {
        return 0;
    }
    d = o->data;
    float damage = 0.0f;
    msg->f54 = 1;
    int reply;
    QueryGet(&reply, 0x4B000000, 0x0E83B88B);
    if (reply == 0 && msg->hash != 0x2EFC66CA) {
        if (msg->owner != OwnerId((Owner*)o)) {
            if (PlayerTeam(HandleToPlayer(OwnerId((Owner*)o))) == PlayerTeam(HandleToPlayer(msg->owner))) {
                return 1;
            }
        }
    }
    if (ModelBoneName(o->model, msg->bone) == AssetFind(0xF1754BF2, 0x21C5E0)) {
        msg->amount = 3.0f * msg->amount;
    }
    if (fn_800F7C64(o->itemState, 0x32819B90) != 0 || fn_800FC3B8(0x13) != 0) {
        msg->amount = 0.5f * msg->amount;
    }
    switch (msg->hash) {
    case 0x2EFC66CA:
        if (d->fC == -1) {
            if (fn_80116E08((Actor*)o) != 0) {
                fn_80116E30(o);
                d->f18 = 5000.0f;
            } else {
                d->f34 = lbl_804D5170;
            }
        } else if (d->f10 != -1) {
            SendMsg(d->f10, 0x407, msg);
            return 1;
        }
        break;
    case 0x403548D0:
        if (d->fC == -1 && fn_80116E08((Actor*)o) == 0) {
            damage = msg->amount / 2.0f;
            d->f28 = 255.0f;
            d->f30 = -1;
            d->f4C = 300.0f;
        }
        break;
    case 0x672F35C2:
        return 1;
    case 0x8E6B7D5C:
        if (fn_80116E08((Actor*)o) != 0) {
            damage = msg->amount;
        }
        if (msg->owner == o->handle && o->link->fBC != -1) {
            EnemyDamageMsg copy;
            copy = *msg;
            copy.target = 0;
            SendMsg(o->link->fBC, 0x407, &copy);
        }
        break;
    case 0xD6439522:
    case 0x20C4AB6B:
    case 0x20EE36:
    case 0xA1DA5A0F:
    case 0xABAC17BC:
    case 0xA1DA7885:
    case 0x8FC151EE:
        if (fn_80116E08((Actor*)o) != 0) {
            damage = msg->amount;
        }
        break;
    default:
        damage = msg->amount;
        break;
    }
    if (o->health <= 0.0f) {
        if (o->trail != 0) {
            ExtraTrailApply(o->trail, (ExtraMsg*)msg);
        }
        return 1;
    }
    if (damage > 1.1920929e-07f) {
        o->health -= damage;
        o->f214 = msg->bone;
        if (fn_80116E08((Actor*)o) != 0) {
            o->link->f60 = o->health;
        } else {
            o->link->f8 = o->health;
        }
        if (msg->hash != 0x6CA5F172) {
            fn_800B20B8(o, msg->owner);
        }
        if (o->health <= 0.0f) {
            if (o->link->fBC != -1 && d->fC == -1 && o->link->held != 0 && fn_802A1D04() == 3) {
                EnemyHeld* held = o->link->held;
                int type = (u32)held->handle >> 24;
                if (type == 4) {
                    held->health904 = o->health;
                } else if (type == 2) {
                    held->health1500 = o->health;
                }
            }
            if (HasCondition(&o->follow, 0xC) != 0) {
                ConditionSetBit(&o->follow, 0xC, 0);
                fn_80090390(o->fD4, 0);
            }
            ConditionSetBit(&o->follow, 9, 1);
            msg->f54 = 0;
            if (o->trail != 0) {
                ExtraTrailAttach(o->trail);
                if (o->f5F4 != 0) {
                    fn_801D55CC(o->f5F4);
                    o->f5F4 = 0;
                }
            }
            if (d->f10 != -1) {
                EnemySendKilled(d->f10, o->handle);
                killed = 1;
            } else if (o->link->fBC == -1 || d->fC != -1) {
                EnemySendKilled(msg->owner, o->handle);
                killed = 1;
            }
        } else {
            ConditionSetBit(&o->follow, 4, 1);
        }
        if (msg->hash != 0x6CA5F172 && o->trail != 0) {
            ExtraTrailApply(o->trail, (ExtraMsg*)msg);
        }
    }
    if (fn_802A1D04() == 3 && killed == 0) {
        msg->f54 = 1;
    }
    return 1;
}

// Payload of message 0x41E (value query).
struct EnemyQueryMsg {
    int unk0;        // 0x00
    int hash;        // 0x04
    int unk8;        // 0x08
    union {
        int result;  // 0x0C
        float resultF;
    };
};

extern "C" void fn_8028C188(void* out, char* data, int len);

// Answers value queries (message 0x41E). The possessed-body cases forward the query with the address of the
// parameter itself (retail passes r1+8).
extern "C" int fn_801B28F4(EnemyObj* o, EnemyQueryMsg* q) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    switch (q->hash) {
    case 0x5ED5BF20:
        if (o->health <= 0.0f) {
            q->result = -1;
            return 1;
        }
        switch (PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)))) {
        case 1:
            if (fn_80116E08((Actor*)o) != 0) {
                q->result = 0x8EB9A32A;
            } else {
                q->result = 0xFF13CD01;
            }
            break;
        case 0:
            if (fn_80116E08((Actor*)o) != 0) {
                q->result = 0xA78FF993;
            } else {
                q->result = 0x010843B8;
            }
            break;
        case 2:
            if (fn_80116E08((Actor*)o) != 0) {
                q->result = 0xEF89229C;
            } else {
                q->result = 0xB8343BCF;
            }
            break;
        case 3:
            if (fn_80116E08((Actor*)o) != 0) {
                q->result = 0x05C6D2AD;
            } else {
                q->result = 0x69AC8DDE;
            }
            break;
        default:
            q->result = 0x9BCFA01C;
            break;
        }
        return 1;
    case 0x9BD4EF06:
        q->result = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
        return 1;
    case 0x0C343772:
        q->result = o->i5D0;
        return 1;
    case 0xE321FA:
        q->result = d->fC;
        return 1;
    case 0xCB366D36:
        q->result = d->f14;
        return 1;
    case 0x2DA8293C:
        if (o->link->fBC != -1) {
            return SendMsg(o->link->fBC, 0x41E, &q);
        }
        q->result = o->itemState;
        return 1;
    case 0xDFF3097A:
        if (o->link->fBC != -1) {
            return SendMsg(o->link->fBC, 0x41E, &q);
        }
        q->result = o->f8F0;
        return 1;
    case 0x1C1A4CC9:
        q->result = d->f10;
        return 1;
    case 0xAD8576FA: {
        String name(lbl_803AAE18[d->state].name);
        String newline("\n");
        const String& text = name + newline;
        fn_8028C188(&q->result, text.mData, text.mLength);
        return 0;
    }
    case 0x8132F1B1:
        q->result = 1;
        return 1;
    case 0xFCA3F0E8:
        q->resultF = d->f3C;
        return 1;
    }
    return 0;
}

struct Skin;

// The draw parameters handed to fn_801B2CE8.
struct EnemyDrawArgs {
    u8 pad00[0x10];
    int mode;        // 0x10: a Skin starts here
    u8 color[4];     // 0x14
};

extern "C" float* fn_800FD424(int team);
extern "C" int fn_801409EC(int index);
void ItemColorDrawQuad(int drawId, int pos, int width, int height, float* color);
void ItemColorApply(int model, int color, int variant);
void CrouchSpawnFx(Actor* a, int b);
Actor* GetPlayer(void);
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
extern "C" int fn_800AFD20(void* owner);
unsigned char* ModelAnimate(int model, char* bones, int a);
extern "C" Mtx34* fn_8003A1F0(int model, char* bones, unsigned char* anim);
extern "C" void fn_8003F15C(int model, Mtx34* mtx, int a, Skin* skin, int flags, float t);
int ModelNodeIndex(int model, int name);
int ModelFindBone(int model, int name);
void ModelNodeSetupByName(int model, int node, int a, int b);
void Mtx34SetTranslation(Mtx34* m, const Vec3* v);
extern "C" void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);
extern "C" int fn_800C5E6C(void);
extern "C" int fn_800BA84C(int id);

// The team marker above the body; inlined twice in fn_801B2CE8 (two position slots).
static inline void EnemyDrawTeamMarker(EnemyObj* o) {
    float* color = fn_800FD424(PlayerTeam(HandleToPlayer(OwnerId((Owner*)o))));
    Vec3 pos;
    pos.x = (float)o->pos.x;
    pos.y = (float)o->pos.y;
    pos.z = (float)o->pos.z;
    pos.z += 450.0f;
    ItemColorDrawQuad(fn_801409EC(5), (int)&pos, 0x60, 0x60, color);
}

// Draw function: marker, flash tint, a shaking bone, team colour and the model itself.
extern "C" int fn_801B2CE8(EnemyObj* o, EnemyDrawArgs* args) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    Mtx34* mtx;
    int model;
    Skin* skin;
    if (d->fC != -1) {
        if (fn_80116E08((Actor*)o) == 0) {
            return 1;
        }
        if (d->f10 != -1 && (int)((u32)d->f10 >> 24) == 2) {
            EnemyDrawTeamMarker(o);
            return 1;
        }
    } else if (o->link->fBC != -1) {
        if (o->link->f60 > 0.0f) {
            CrouchSpawnFx((Actor*)o, 3);
        }
        return 1;
    }
    if (d->fC == -1 && fn_80116E08((Actor*)o) == 0) {
        if (PlayerInHost(GetPlayer()) != 0) {
            int fade = (int)d->f28;
            args->color[0] = fade;
            args->color[1] = fade;
            args->color[2] = fade;
            args->color[3] = 0;
            args->mode = 1;
        } else {
            args->color[0] = 0xFF;
            args->color[1] = 0xFF;
            args->color[2] = 0xFF;
            args->color[3] = 0xFF;
            args->mode = 1;
        }
    }
    float flash = d->f4C;
    if (flash > 0.0f) {
        float t;
        if (flash < 67.0f) {
            t = flash / 67.0f;
        } else if (flash > 233.0f) {
            t = (300.0f - flash) / 67.0f;
        } else {
            t = 1.0f;
        }
        skin = SkinBlendTint((Skin*)&args->mode, 0xFF, 0, 0, t);
    } else {
        skin = (Skin*)&args->mode;
    }
    EnemyDrawTeamMarker(o);
    if (o->f13C > 20000.0f) {
        ActorPlayAnim(o->handle, 0xDBE2CAE6, o->handle);
    }
    o->f13C = 0.0f;
    model = fn_800AFD20(o);
    mtx = fn_8003A1F0(model, o->bones, ModelAnimate(o->model, 0, 0));
    if (!(o->flags4C & 1)) {
        if (fn_80162940(o->sm894, 0x100000) != 0) {
            int node = ModelNodeIndex(o->model, o->fE4);
            int bone = ModelFindBone(o->model, o->fE0);
            if (node != -1) {
                ModelNodeSetupByName(o->model, node, 1, 1);
            }
            if (bone != -1) {
                Vec3 jitter;
                jitter.x = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                jitter.y = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                jitter.z = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                Mtx34 shake;
                Mtx34SetTranslation(&shake, &jitter);
                fn_8009FC6C(&mtx[bone], &mtx[bone], &shake);
            }
        } else {
            int node = ModelNodeIndex(o->model, o->fE4);
            if (node != -1) {
                ModelNodeSetupByName(o->model, node, 0, 1);
            }
        }
    }
    if (fn_802A1D04() != 0) {
        int found;
        QueryGet(&found, 0x4B000000, 0x896F8C7F);
        if (found != 0 && PlayerInHost((Actor*)ActorGet(fn_800C5E6C())) == 0) {
            found = 0;
        }
        if (found != 0) {
            ItemColorApply(o->model, -1, -1);
        } else {
            ItemColorApply(o->model, -1, PlayerTeam(HandleToPlayer(o->handle)));
        }
    }
    if (o->f8F8 == 6) {
        float length = (float)fn_800BA84C(9);
        float t = EnemyClamp((length - o->f8FC) / length, 0.0f, 1.0f);
        if (t > 0.0f) {
            fn_8003F15C(model, mtx, o->fD0, skin, 0, t);
        }
    } else {
        fn_8003F15C(model, mtx, o->fD0, skin, 0, fn_80116E08((Actor*)o) != 0 ? 1.0f : d->f28 / 255.0f);
    }
    return 1;
}

void* VAlloc(int size);
void VFree(void* p);
void ActorUnlinkOwnerObjects(Actor* a);
void ExtraTrailClear(ExtraHolder* holder);
void ExtraTrailInit(ExtraHolder* holder, unsigned long handle, unsigned long model, char* bones, unsigned long arg);
extern "C" void* fn_800A3990(int handle);
extern "C" void fn_800A3210(void* owner);
extern "C" void fn_800CD5D8(void* block, int value);

// Payload of message 0x40D as sent here.
struct EnemyMsg40D {
    int unk0;        // 0x00
    int unk4;        // 0x04
    int unk8;        // 0x08
};

// Handles the commands of message 0xC14.
extern "C" int fn_801B331C(EnemyObj* o, EnemyReleaseMsg* cmd) {
    if (o == 0 || cmd == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    switch (cmd->hash) {
    case 0x6C345908: {
        int held = d->fC;
        if (o->link->fBC != -1) {
            fn_80116E30(o);
        }
        int difficulty = o->i5D0;
        fn_800A3210(o);
        o->i5D0 = difficulty;
        fn_800CD5D8(o->skill, difficulty);
        EnemyData* fresh = o->data;
        o->f8F8 = 1;
        o->cb10C = (void*)fn_801AE50C;
        fresh->fC = held;
        if (fresh->fC != -1) {
            EnemyObj* other = (EnemyObj*)fn_800A3990(fresh->fC);
            fn_800A3210(other);
            other->pos.x = o->pos.x;
            other->pos.y = o->pos.y;
            other->pos.z = o->pos.z;
            other->f8F8 = 0;
            fn_801174B0(o, other);
        }
        return 1;
    }
    case 0x672F35C2:
        if (o->trail != 0) {
            ExtraTrailClear(o->trail);
            VFree(o->trail);
            o->trail = 0;
        }
        return 1;
    case 0x39CB0CB0:
        o->cb10C = (void*)fn_801AE50C;
        fn_800B6CAC(o, (void*)fn_801AEC68);
        fn_800B6D04(o, (void*)fn_800B5BF8);
        ConditionSetBit(&o->follow, 0x2D, 1);
        if (o->trail == 0) {
            if (o->desc->f16C != 0) {
                o->trail = (ExtraHolder*)VAlloc(0x20);
                ExtraTrailInit(o->trail, o->handle, o->model, o->bones, o->desc->f16C);
            } else {
                o->trail = 0;
            }
        }
        o->f918 = -999999.0f;
        return 1;
    case 0xA867339B:
        o->cb10C = (void*)fn_801AE50C;
        fn_800B6CAC(o, (void*)EnemyZero);
        fn_800B6D04(o, (void*)fn_800B5BF8);
        ConditionSetBit(&o->follow, 0x2D, 1);
        return 1;
    case 0x771E036F:
        fn_80116E30(o);
        d->f18 = 5000.0f;
        return 1;
    case 0x8140BB1F:
        return 1;
    case 0xE00D8842: {
        EnemyMsg40D msg;
        msg.unk4 = 1;
        msg.unk8 = 8;
        SendMsg(o->handle, 0x40D, &msg);
        o->f8F8 = 0;
        ActorUnlinkOwnerObjects((Actor*)o);
        return 1;
    }
    }
    return 0;
}

//@@801B35F0
// Link callback (installed in link[0] with the object in link[1] by the 0x801B4618 setup): stores the value.
extern "C" int fn_801B35F0(int v, EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    o->data->f0 = v;
    return 1;
}
//@@end

extern "C" int fn_80019F88(void* data, Actor* actor);
extern "C" int fn_80117FF8(EnemyLink* link, int id, void* out);
extern "C" int U80116B28RampValue(void* owner, void* rate);
extern "C" int fn_80116D40(void* owner, void* out);
void Fn800F840C(int emitter, int id, int count);
int Fn800F8A98(unsigned long id);
int ActorFn80022FD8(Actor* a);

// Arguments of the object's messages; each message reads a few of these words.
struct EnemyHandlerArgs {
    EnemyObj* self;  // 0x00
    int id;          // 0x04
    unsigned int key; // 0x08
    EnemyObj* other0C; // 0x0C
    EnemyObj* other10; // 0x10
    int count;       // 0x14
    int f18;         // 0x18
    EnemyObj* other1C; // 0x1C
    Vec3 pos;        // 0x20
};

// Messages 2, 3 and 4 pass another actor; retail repeats this block for each.
static inline int EnemyMayTouch(EnemyObj* o, EnemyObj* other) {
    if (o == 0) {
        return 0;
    }
    int handle = o->data->f10;
    if (handle != -1 && other->handle == handle) {
        return 0xFFF0BDC1;
    }
    handle = o->link->fBC;
    if (handle != -1 && other->handle == handle) {
        return 0xFFF0BDC1;
    }
    if ((int)((u32)other->handle >> 24) == 2 && fn_80116E08((Actor*)o) == 0 && PlayerInHost((Actor*)other) == 0) {
        return 0xFFF0BDC1;
    }
    return 0;
}

// The per-message helpers below are guesses at inlined functions: retail re-reads o->data in each and re-tests o
// (or the payload) for null although the handler already dereferenced both.
// Message 1.
static inline int EnemyMayBeHeld(EnemyObj* o) {
    if (o == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    if ((fn_80116E08((Actor*)o) != 0 && d->fC == -1) || (d->fC != -1 && d->f10 != -1)) {
        return 0xFFF0BDC1;
    }
    return 0;
}

// Message 0x400: state reply.
static inline int EnemyQueryState(EnemyObj* o, Msg400* reply) {
    if (o == 0 || reply == 0) {
        return 0;
    }
    EnemyData* d = o->data;
    reply->ownerId = OwnerId((Owner*)o);
    reply->state = o->health > 0.0f ? 1 : 0;
    reply->f10 = 1.0f;
    reply->f14 = 1.0f;
    reply->unk1C = (int)(100.0f * d->f3C);
    if (ActorFn80022FD8((Actor*)o) == 0) {
        reply->f10 = 0.0f;
        reply->f14 = 0.0f;
    }
    if (d->fC != -1) {
        reply->flags = 2;
    } else {
        reply->flags = o->link->fBC == -1 ? 1 : 2;
    }
    return 1;
}

// Message 0x40A: animation query.
static inline int EnemyAnimQuery(EnemyObj* o, Msg40A* q) {
    EnemyData* d = o->data;
    if (o->health <= 0.0f) {
        return 0;
    }
    int other;
    if (QueryGet(&other, o->handle, 0x1C1A4CC9) != 0 && other != -1) {
        return 0;
    }
    if (q->anim == 0x3CA34BD6 && d->fC != -1 && fn_800F7C64(o->itemState, 0xDC95C315) <= 0) {
        int team = PlayerTeam(HandleToPlayer(((EnemyObj*)q->actor)->handle));
        int enemy = PlayerTeam(HandleToPlayer(q->unk04));
        if (enemy != team) {
            q->result = 0x1379C466;
            return 1;
        }
    }
    return 0;
}

// Message 0x41D: keyed commands.
static inline int EnemyCommand(EnemyObj* o, Msg41D* cmd) {
    if (o == 0) {
        return 0;
    }
    if (fn_80019F88(cmd, (Actor*)o) != 0) {
        return 1;
    }
    EnemyData* d = o->data;
    switch (cmd->cmd) {
    case 0x0C343772:
        fn_800CD5D8(o->skill, cmd->arg);
        return 1;
    case 0x00E321FA:
        d->fC = cmd->arg;
        if (d->fC != -1) {
            Msg400 reply;
            SendMsg(d->fC, 0x400, &reply);
            fn_801174B0(o, (EnemyObj*)reply.actor);
        }
        return 1;
    case 0x1C1A4CC9:
        d->f10 = cmd->arg;
        return 1;
    }
    return 0;
}

// 0x801B3610: the object's message handler.
extern "C" int fn_801B3610(int msg, EnemyHandlerArgs* args) {
    EnemyObj* o = args->self;
    EnemyData* d = o->data;
    if (o->link->cbDC != 0 && o->link->cbDC(msg, args) != 0) {
        return 1;
    }
    switch (msg) {
    case 0:
        return fn_801B2CE8(o, (EnemyDrawArgs*)args);
    case 0x3300:
        if (d->fC == -1 && o->link->fBC != -1) {
            return 1;
        }
        if (d->fC != -1 && d->f10 != -1) {
            return 1;
        }
        return 0;
    case 0xA:
        return fn_80116E08((Actor*)o) ? 0 : 1;
    case 2:
        return EnemyMayTouch(o, args->other0C);
    case 1:
        return EnemyMayBeHeld(o);
    case 3:
        return EnemyMayTouch(o, args->other10);
    case 4:
        return EnemyMayTouch(o, args->other1C);
    case 0xC14:
        return fn_801B331C(o, (EnemyReleaseMsg*)args);
    case 0x1501: {
        Vec3 delta;
        delta.x = (float)o->pos.x;
        delta.y = (float)o->pos.y;
        delta.z = (float)o->pos.z;
        delta.x -= args->pos.x;
        delta.y -= args->pos.y;
        delta.z -= args->pos.z;
        if (__fabsf(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z) > 90000.0f) {
            return 0;
        }
        if (args->key == 0) {
            return 0;
        }
        int item = Fn800F8A98(args->key);
        if (item == 0) {
            return 0;
        }
        switch (args->key) {
        case 0x1F5A5ED3:
            Fn800F840C(o->itemState, item, args->count);
            return 1;
        }
        return 0;
    }
    case 0xC0A:
        return U80116B28RampValue(o, args);
    case 0x400:
        return EnemyQueryState(o, (Msg400*)args);
    case 0x401:
        return fn_80116D40(o, args);
    case 0x407:
        return fn_801B2268(o, (EnemyDamageMsg*)args);
    case 0x40A:
        return EnemyAnimQuery(o, (Msg40A*)args);
    case 0x41E:
        if (fn_80117FF8(o->link, args->id, &args->other0C) != 0) {
            return 1;
        }
        return fn_801B28F4(o, (EnemyQueryMsg*)args);
    case 0x41D:
        return EnemyCommand(o, (Msg41D*)args);
    }
    return 0;
}

extern "C" void fn_800CE75C();
extern "C" void fn_800CEE08();
extern "C" int fn_800BF2D0(void* p);
extern "C" void fn_800FC764(int handle, int arg);
extern "C" int fn_800B42E0(float* pos, int actor, int priority, u32 flags, float value);
extern "C" void fn_80162658(void* owner, void* mem);
int NeoAgentIsCurrentSlot(int agent);
extern float lbl_804D26F0;
extern float lbl_804D26F4;
extern float lbl_804D3198;
extern float lbl_804D31A0;

// What is read of the followed body when it is a player (handle type 2).
struct EnemyHostBody {
    EnemyRot rot;    // 0x00
    IVec3 pos;       // 0x24
    u8 pad30[0x1C0 - 0x30];
    Mtx34 mtx;       // 0x1C0
    u8 pad1F0[0x67C - 0x1F0];
    float x;         // 0x67C
    float y;         // 0x680
    float z;         // 0x684
};

// Square root through the paired-single estimates (stand-in for the FastSqrt asm block, which may only be
// used once the whole unit matches).
static inline float EnemySqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres((float)__frsqrte(x));
    }
    return r;
}

// An inline, like EnemySendRelease: the sender and the amount are read before the target is tested.
static inline void EnemySendDrain(int to, int from, float amount) {
    if (to != -1) {
        EnemyReleaseMsg msg;
        msg.from = from;
        msg.hash = 0x23D64AF0;
        msg.unk4 = (int)amount;
        SendMsg(to, 0xC14, &msg);
    }
}

// Per-frame update: moves with the followed body, runs the mode table and reaches players close by.
extern "C" int fn_801B3DE8(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = o->data;
    if (d->f4C >= 0.0f) {
        d->f4C -= o->f138;
    }
    d->f2C = 255.0f * fn_800E1020(&o->vel) / o->desc->fF0;
    float prev = d->f28;
    d->f28 += d->f30 * (0.001f * o->f138 * (2.0f * d->f2C / lbl_804D31A0));

    if (NeoAgentIsCurrentSlot((int)o) &&
        ((d->fC != -1 && d->f10 == -1) || (d->fC == -1 && o->link->fBC == -1)) && fn_800BF2D0(&o->x) == -1) {
        fn_800FC764(o->handle, 0);
        return 1;
    }

    if (d->f30 == 1 && d->f28 > d->f2C) {
        if (prev < d->f2C) {
            d->f28 = d->f2C;
        }
        d->f30 = -1;
    } else if (d->f30 == -1 && d->f28 < 0.0f) {
        if (prev > 0.0f) {
            d->f28 = 0.0f;
        }
        d->f30 = 1;
    }

    if (d->f10 != -1) {
        EnemyObj* msg[8];
        SendMsg(d->f10, 0x400, msg);
        int type = (u32)d->f10 >> 24;
        if (type == 2) {
            EnemyHostBody* body = (EnemyHostBody*)msg[0];
            o->x = body->x;
            o->y = body->y;
            o->z = body->z;
            o->pos.x = o->x;
            o->pos.y = o->y;
            o->pos.z = o->z;
            MtxGetEuler((Vec3*)&o->pitch, &body->mtx);
            *(Placement*)o = *(Placement*)body;
        }
    } else if (d->fC == -1 && o->link->fBC != -1) {
        EnemyObj* msg[8];
        SendMsg(o->link->fBC, 0x400, msg);
        int type = (u32)o->link->fBC >> 24;
        if (type == 2) {
            EnemyHostBody* body = (EnemyHostBody*)msg[0];
            o->x = body->x;
            o->y = body->y;
            o->z = body->z;
            o->pos.x = o->x;
            o->pos.y = o->y;
            o->pos.z = o->z;
            MtxGetEuler((Vec3*)&o->pitch, &body->mtx);
            *(Placement*)o = *(Placement*)body;
        } else if (type == 0x13) {
            EnemyObj* other = msg[0];
            o->x = other->x;
            o->y = other->y;
            o->z = other->z;
            *(Placement*)o = *(Placement*)other;
            fn_8016D68C(&o->pitch, &other->pitch);
        }
    }

    if (o->health > 0.0f) {
        if (d->state == -1) {
            d->state = fn_801B2168(o);
            lbl_803AAE18[d->state].enter(o);
        }
        if (d->f34 < 1.0f) {
            d->f34 += o->f138 * ((1.0 - lbl_804D5170) / lbl_804D3198);
            if (d->f34 > 1.0f) {
                d->f34 = 1.0f;
            }
        }
        if (o->link->fBC == -1) {
            fn_800B42E0(&o->x, o->handle, 1, 1, 101.0f);
        } else {
            fn_800B42E0(&o->x, o->handle, 1, 2, 101.0f);
        }
        int done = lbl_803AAE18[d->state].update(o);
        fn_80162658(o, o->sm894);
        o->cbFC = (void*)fn_800CE75C;
        o->cb604 = (void*)fn_800CEE08;
        if (done != 0) {
            int next = fn_801B2168(o);
            if (next != d->state || (next == d->state && next != 1)) {
                if (lbl_803AAE18[d->state].leave(o) != 0) {
                    lbl_803AAE18[next].enter(o);
                }
            }
        }
        if (fn_80116E08((Actor*)o) == 0) {
            for (int i = 0; i < ActorCount(); i++) {
                Actor* other = (Actor*)ActorGet(i);
                if (PlayerInHost(other) != 0) {
                    Vec3 d;
                    d.x = (float)other->px;
                    d.y = (float)other->py;
                    d.z = (float)other->pz;
                    d.x = o->x - d.x;
                    d.y = o->y - d.y;
                    d.z = o->z - d.z;
                    float dist = d.x * d.x + d.y * d.y + d.z * d.z;
                    if (dist < lbl_804D26F4) {
                        dist = EnemySqrt(dist);
                        float amount = (lbl_804D26F0 - dist) / lbl_804D26F0;
                        amount *= 20.0f;
                        EnemySendDrain(other->handle, o->handle, amount);
                    }
                }
            }
        }
    }
    return 1;
}

// Release: tells 0x53000000 the object is gone, stops the state machine and frees the data block.
extern "C" void fn_801B44E4(void* oArg) {
    if (oArg == 0) {
        return;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyReleaseMsg msg;
    msg.from = o->handle;
    msg.hash = 0xEB4A0875;
    msg.unk4 = 0;
    SendMsg(0x53000000, 0xC14, &msg);
    ClearStateMachine(o);
    VFree(o->data);
    o->data = 0;
    o->unk104 = 0;
}

void* FxFind(const char* name);
bool AiIsZero_801B47BC(int* p);
extern "C" int fn_80117D80(EnemyObj* o);

// Set-up: allocates the data block, installs the callbacks and the link to the body, then announces itself.
extern "C" void fn_801B455C(void* oArg) {
    if (oArg == 0) {
        return;
    }
    EnemyObj* o = (EnemyObj*)oArg;
    EnemyData* d = (EnemyData*)VAlloc(sizeof(EnemyData));
    if (d == 0) {
        o->data = 0;
        return;
    }
    o->data = d;
    o->cbFC = (void*)fn_800CE75C;
    o->cb604 = (void*)fn_800CEE08;
    o->health = o->desc->health;
    o->cb10C = (void*)fn_801AE50C;
    o->cb600 = (void*)AiIsZero_801B47BC;
    if (fn_80117D80(o) == 0) {
        VFree(d);
        o->data = 0;
        return;
    }
    o->link->callback = (void*)fn_801B35F0;
    o->link->owner = o;
    d->fC = -1;
    d->f10 = -1;
    d->f8 = -1;
    d->state = -1;
    d->f0 = 0;
    d->f14 = 0;
    d->f18 = 200.0f;
    d->f38 = rand();
    d->f44 = rand();
    d->f1C = 0.0f;
    d->f48 = 0.0f;
    d->f28 = 0.0f;
    d->f2C = 0.0f;
    d->f30 = 1;
    d->f20 = 1.0f;
    d->f24 = Lerp(lbl_804D31A8, lbl_804D31AC, RandUnit());
    d->f50 = -1.0f;
    if (lbl_804D31BC == -1) {
        lbl_804D31BC = (int)FxFind("Ghost_Speed_01_L");
    }
    ConditionSetBit(&o->follow, 1, 0);
    ConditionUpdateBit(&o->follow, 6, 0);
    ConditionUpdateBit(&o->follow, 0xD, 0);
    ConditionUpdateBit(&o->follow, 0x23, 1);
    fn_800B6CAC(o, (void*)fn_800B5028);
    EnemyReleaseMsg msg;
    msg.from = o->handle;
    msg.hash = 0x2840341C;
    msg.unk4 = 3;
    SendMsg(0x53000000, 0xC14, &msg);
}

bool AiIsZero_801B47BC(int* p) {
    return *p == 0;
}
