// u_80248FC8.cpp: possessed-actor state machine "Cord" (0x80248FC8-0x8024CAA0).
// A 34-state behaviour (idle, walk, run, jump, grenade, melee, hurt ...) driven from a state table
// of {enter, canLeave, update, handler, name, hash} records.  The actor message handler routes
// hit/animation messages to the current state handler, and the update callback runs the state's
// update function and switches states when it asks for another one.  Names are descriptive
// guesses; unmatched against retail so far.

#include "game/fabs.h"
#include "game/types.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned char u8;

// Stand-ins for FAbs (game/fabs.h), which may only be used once the unit is linked.

// From a shared header: names of the actor actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
int rand(void);
int SendMsg(int to, int msg, void* data);
}

struct CordBeh;
struct Actor;
void CordAdvance(Actor* a);
void CordPlayAnim(Actor* a, int variant);

struct ActorInfo {
    u32 type;               // 0x00
    char pad4[4];
    float unk08;            // 0x08
    char pad0C[0x14 - 0x0C];
    int unk14;              // 0x14
    char pad18[4];
    int unk1C;              // 0x1C
    char pad20[0x30 - 0x20];
    int maxHealth;          // 0x30
    char pad34[0xC0 - 0x34];
    float turnSpeed;        // 0xC0
};

struct Pose {
    Quat rot;               // 0x00
    Vec3 pos;               // 0x10
};

// Actor (only the fields used here).
struct Actor {
    char pad0[0x24];
    IVec3 pos;              // 0x24
    char pad30[8];          // 0x30
    int handle;             // 0x38
    char pad3C[0x84 - 0x3C];
    Vec3 p84;               // 0x84
    char pad90[0xC4 - 0x90];
    ActorInfo* info;        // 0xC4
    char padC8[4];          // 0xC8
    int model;              // 0xCC
    int unkD0;              // 0xD0
    int unkD4;              // 0xD4
    char padD8[0xF0 - 0xD8];
    Pose* pose;             // 0xF0
    float unkF4;            // 0xF4
    float unkF8;            // 0xF8
    char padFC[0x10C - 0xFC];
    void* unk10C;           // 0x10C
    int (*update)(void*);  // 0x110
    char pad114[4];         // 0x114
    void* unk118;           // 0x118
    char pad11C[0x134 - 0x11C];
    CordBeh* beh;           // 0x134
    float dt;               // 0x138
    char pad13C[0x220 - 0x13C];
    int unk220;             // 0x220
    char pad224[0x240 - 0x224];
    Vec3 vel;               // 0x240
    Vec3 rot;               // 0x24C
    float heading;          // 0x258
    float turnRate;         // 0x25C
    char pad260[0x26C - 0x260];
    int unk26C;             // 0x26C
    char flags[0x27C - 0x270]; // 0x270 condition bits
    float unk27C;           // 0x27C
    char pad280[4];
    float speed;            // 0x284
    int unk288;             // 0x288
    char pad28C[0x2B0 - 0x28C];
    float targetHeading;    // 0x2B0
    char pad2B4[0x5F0 - 0x2B4];
    void* unk5F0;           // 0x5F0
    char pad5F4[0x894 - 0x5F4];
    char sm[0x904 - 0x894]; // 0x894 sub state machine
    float unk904;           // 0x904
};

typedef int (*EnterFn)(Actor*);
typedef int (*LeaveFn)(Actor*, int);
typedef int (*UpdateFn)(Actor*);
typedef int (*HandlerFn)(int, void*);

struct StateDef {
    u32 hash;               // 0x00 animation set hash
    EnterFn enter;          // 0x04
    LeaveFn canLeave;       // 0x08
    UpdateFn update;        // 0x0C
    HandlerFn handler;      // 0x10
    const char* name;       // 0x14
};

extern StateDef gCordStates[34];

// Behaviour block (VAlloc'd, 0x38 bytes).
struct CordBeh {
    int state;              // 0x00
    int next;               // 0x04
    int prevInput;          // 0x08
    int anim;               // 0x0C
    int unk10;              // 0x10
    float unk14;            // 0x14
    float unk18;            // 0x18
    u32 fx;                 // 0x1C
    int sound;              // 0x20
    int fxId;               // 0x24
    int unk28;              // 0x28
    Vec3 vel;               // 0x2C
};

// Message block seen by the actor message handler (0x14+ bytes).
struct ActorMsg {
    Actor* actor;           // 0x00
    int arg;                // 0x04
    char* data;             // 0x08
    int size;               // 0x0C
    int unk10;              // 0x10
};

// Externals.
extern "C" {
int fn_800A1BC8(int a, int b, u32 hash, int c, int d);
int fn_8008E7D0(int anim);
void fn_8008F4F0(int h, int n, float f);
void fn_80090974(int h, int n, int v, float f, int m, int (*cb)(int, void*), Actor* a);
void fn_8008DE4C(int a, int b, int c, int d);
}
extern void RangeResetFields(void* p);
extern void ActorGetMatrix(Mtx34* m, const Actor* a);
extern void MtxSetEuler(Mtx34* m, const Vec3* e);
extern void MtxGetEuler(Vec3* e, const Mtx34* m);
extern void PlacementToMatrix(Mtx34* m, const PlaceF* place);
extern void ModelSetMatrix(int model, Mtx34* m, char* pose);
extern void BoneGetMatrix(Mtx34* m, void* p);
extern void EulerNormalize(Vec3* dst, Vec3* src);
extern void Vec3Set(Vec3* v, float x, float y, float z);
extern void BoneAddRotX(void* p, int bone, float f);
extern void SplineQuatRotateRamp(float* v, float f, int a, int b, u32 id);
extern void AnimApply(int h, char* pose, int anim, int d);
extern "C" {
void fn_800913EC(int set, Vec3* out, float t);
float fn_800CC2D0(Actor* a, int n, int* p, int* q);
int fn_800CADE0(Actor* a);
void fn_800CAD0C(Actor* a, int v);
void fn_800A0168(Mtx34* dst, Mtx34* src);
void fn_800A0030(Vec3* dst, Mtx34* m, Vec3* src);
void fn_80090390(int h, int n);
void fn_8008F4E8(int h, int n);
void fn_8008F378(int h);
void fn_8008F4EC(int h, int n);
void fn_8008F230(int h, int a, int b, float f);
}
extern void ActorPlayAnim(int h, u32 hash, int h2);
extern int TextureLoad(short* id, int n);
extern int HasCondition(void* flags, int bit);
extern void ConditionSetBit(void* flags, int bit, int on);
extern int MemFlagIsSet(void* flags, int bit);
extern void MemCopyVec3(float* dst, float* src);
extern void VFree(void* p);
extern void* VAlloc(int size);
extern int AssetFind(u32 a, u32 b);
extern int FxFind(const char* name);
extern int ModelFindBone(int model, int id);
extern int ModelAnimate(int model, char* anim, int n);
extern int ZoneClassifyDirection(void* actor, Vec3* v);
extern "C" {
int fn_8016325C(void* sm);
int fn_80162610(Actor* a, void* sm, u32 msg);
void fn_800CB8BC(Actor* a, int p1, int p2, int p3);
void fn_8015A10C(int fx);
void fn_80027690(int snd);
void fn_8015A4AC(int fx, float a, int pos, int c, int d, float b, int e);
void fn_800277B0(int snd, int pos, void* v, void* flags);
int fn_80027A58(int a, int pos, void* v, int flags, int c);
void fn_8016F120(int fx, void* pos);
int fn_8015A570(float a, float b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l);
int fn_8003A1F0(int model, int boneSet, int anim);
void fn_80090634(int a, int b, int c, int d);
void fn_800B5004(float* v, float* o);
void fn_800BBCA8(Actor* a);
int fn_8008E964(int a);
int fn_8008EA9C(int a, int b);
void fn_80122108(float a, float b, float c, float d, float e, float f, float g, int h, int i, float* v, u32 j, int k);
int fn_80212730(int h);
void fn_800CDD10(void);
}
struct Player;
extern Player* GetPlayer(void);
extern "C" void fn_8028C188(Buffer* out, char* data, int length);
extern void fn_8007EF48(int a, int b, const char* s, int c, int d, int e, int f, int g, int h, int i);


// Hash of a name, upper-cased. Inline: same helper as in Extinguisher and other units; retail tests even the
// address of a literal for null.
inline u32 StrHash(const char* s) {
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

// Appends a block to the save stream.
inline void StreamPut(ActorMsg* m, const void* src, int n) {
    memcpy(m->data, src, n);
    m->size += n;
    m->arg -= n;
    m->data += n;
}

// Tells whether the save stream goes on with the hash of `name`, and skips it (retail adds to the size here
// instead of subtracting). Inline: retail turns the result into 0/1 before testing it.
inline int StreamCheckName(ActorMsg* m, const char* name) {
    u32* sig;
    if (m->size < 4) {
        return 0;
    }
    sig = (u32*)m->data;
    m->size += 4;
    m->arg -= 4;
    m->data += 4;
    if (*sig == StrHash(name)) {
        return 1;
    }
    return 0;
}

// State name reply of the 0x41E query. An inline: the String slots ascend (docs/matching-tricks.md).
static inline void CordStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Stops the looping effect and sound of the current state and resets the sub state machine. Inline: retail
// repeats the block in two message cases.
static inline void CordStop(Actor* a, CordBeh* b) {
    if (b->fx != 0) {
        fn_8015A10C(b->fx);
        b->fx = 0;
    }
    if (b->sound != -1) {
        fn_80027690(b->sound);
        b->sound = -1;
    }
    fn_80162610(a, a->sm, 0xD19E338);
    fn_80162610(a, a->sm, 0);
}

struct SoundParams {
    float v[4];
};

static const SoundParams gCordVec0 = {255.0f, 255.0f, 255.0f, 255.0f};
static const SoundParams gCordVec1 = {255.0f, 255.0f, 255.0f, 255.0f};

// Tuning and asset handles (0x804D3590), then the two ramp rates (set by the static initialiser 0x8024CA7C).
float gCordRise = 1.0f;                 // 0x804D3590
float gCordRiseDiv = 0.3f;              // 0x804D3594
float gCordFall = 0.75f;                // 0x804D3598
float gCordFallDiv = 0.1f;              // 0x804D359C
float sCordLandSpeed = 0.75f;           // 0x804D35A0
int sCordBone = -1;                     // 0x804D35A4
int sCordHash = -1;                     // 0x804D35A8
int sCordFxHurt = -1;                   // 0x804D35AC
int sCordFxMad = -1;                    // 0x804D35B0
int sCordFxRecover = -1;                // 0x804D35B4
int sCordHash2 = -1;                    // 0x804D35B8
int sCordFxBeep = -1;                   // 0x804D35BC
int sCordFxPower = -1;                  // 0x804D35C0
int sCordFxMelee = -1;                  // 0x804D35C4
float sCordRiseRate = gCordRise / gCordRiseDiv;
float sCordFallRate = gCordFall / gCordFallDiv;

int CordEnterIdle(Actor* a);
int CordLeaveDefault(Actor* a, int next);
int CordUpdateCrouch(Actor* a);
int CordHandlerBasic(int msg, void* a);
int CordEnterIdleRun(Actor* a);
int CordEnterWalkIdle(Actor* a);
int CordEnterIdleA(Actor* a);
int CordUpdateIdle(Actor* a);
int CordEnterRunA(Actor* a);
int CordEnterStrafeA(Actor* a);
int CordEnterStrafeB(Actor* a);
int CordEnterStrafeC(Actor* a);
int CordEnterStrafeD(Actor* a);
int CordEnterStandB(Actor* a);
int CordUpdateWalk(Actor* a);
int CordEnterRunB(Actor* a);
int CordEnterWalkB(Actor* a);
int CordEnterStandStart(Actor* a);
int CordUpdateRun(Actor* a);
int CordHandlerAttack(int msg, void* a);
int CordEnterRunStart(Actor* a);
int CordEnterWalkStart(Actor* a);
int CordEnterDrop(Actor* a);
int CordUpdateLedge(Actor* a);
int CordEnterLedge(Actor* a);
int CordLeaveFx(Actor* a, int next);
int CordEnterMelee(Actor* a);
int CordUpdateAdvance(Actor* a);
int CordEnterGrenadeA(Actor* a);
int CordLeaveClear(Actor* a, int next);
int CordEnterGrenadeB(Actor* a);
int CordEnterHurt(Actor* a);
int CordUpdateRecover(Actor* a);
int CordEnterAlert(Actor* a);
int CordEnterTurnA(Actor* a);
int CordEnterTurnB(Actor* a);
int CordEnterRecoverA(Actor* a);
int CordLeaveNotify(Actor* a, int next);
int CordEnterRecoverB(Actor* a);
int CordUpdateAdvance2(Actor* a);
int CordEnterDown(Actor* a);
int CordUpdateDead(Actor* a);
int CordEnterDead(Actor* a);
int CordGetState(Actor* a);

// The 34 states (0x803BE7D0). The names are empty in retail.
StateDef gCordStates[34] = {
    {0xA8BE217B, CordEnterIdle, CordLeaveDefault, CordUpdateCrouch, CordHandlerBasic, ""},  // 0
    {0x91F31742, CordEnterIdleRun, CordLeaveDefault, CordUpdateCrouch, CordHandlerBasic, ""},  // 1
    {0x29D70F30, CordEnterWalkIdle, CordLeaveDefault, CordUpdateCrouch, CordHandlerBasic, ""},  // 2
    {0x02A1A099, CordEnterIdleA, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 3
    {0x02575C20, CordEnterRunA, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 4
    {0x5514778E, CordEnterStrafeA, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 5
    {0xF9DEA4FF, CordEnterStrafeB, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 6
    {0xB058F42A, CordEnterStrafeC, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 7
    {0x0A32E1DF, CordEnterStrafeD, CordLeaveDefault, CordUpdateIdle, CordHandlerBasic, ""},  // 8
    {0x38243A5E, CordEnterStandB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 9
    {0x2F25EFB7, CordEnterRunB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 10
    {0x340C4209, CordEnterWalkB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 11
    {0x340C4209, CordEnterWalkB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 12
    {0x340C4209, CordEnterWalkB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 13
    {0x340C4209, CordEnterWalkB, CordLeaveDefault, CordUpdateWalk, CordHandlerBasic, ""},  // 14
    {0x235DAF00, CordEnterStandStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 15
    {0x9CF52BF9, CordEnterRunStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 16
    {0x5D8FEACB, CordEnterWalkStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 17
    {0x5D8FEACB, CordEnterWalkStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 18
    {0x5D8FEACB, CordEnterWalkStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 19
    {0x5D8FEACB, CordEnterWalkStart, CordLeaveDefault, CordUpdateRun, CordHandlerAttack, ""},  // 20
    {0x04BE8B4E, CordEnterDrop, CordLeaveDefault, CordUpdateLedge, CordHandlerBasic, ""},  // 21
    {0x0D026C9F, CordEnterLedge, CordLeaveFx, CordUpdateRun, CordHandlerAttack, ""},  // 22
    {0x0664FB71, CordEnterMelee, CordLeaveDefault, CordUpdateAdvance, CordHandlerBasic, ""},  // 23
    {0x21DD8801, CordEnterGrenadeA, CordLeaveClear, CordUpdateAdvance, CordHandlerAttack, ""},  // 24
    {0xC63A8A62, CordEnterGrenadeB, CordLeaveClear, CordUpdateAdvance, CordHandlerAttack, ""},  // 25
    {0xFF33CDF2, CordEnterHurt, CordLeaveDefault, CordUpdateRecover, CordHandlerBasic, ""},  // 26
    {0xBACEBA73, CordEnterAlert, CordLeaveDefault, CordUpdateRecover, CordHandlerBasic, ""},  // 27
    {0xBACEBA73, CordEnterTurnA, CordLeaveDefault, CordUpdateRecover, CordHandlerBasic, ""},  // 28
    {0xBACEBA73, CordEnterTurnB, CordLeaveDefault, CordUpdateRecover, CordHandlerBasic, ""},  // 29
    {0xE7460801, CordEnterRecoverA, CordLeaveNotify, CordUpdateAdvance, CordHandlerBasic, ""},  // 30
    {0x806E6EB5, CordEnterRecoverB, CordLeaveNotify, CordUpdateAdvance2, CordHandlerBasic, ""},  // 31
    {0x03E7CF0D, CordEnterDown, CordLeaveDefault, CordUpdateDead, CordHandlerBasic, ""},  // 32
    {0x001FF464, CordEnterDead, CordLeaveDefault, CordGetState, CordHandlerBasic, ""},  // 33
};

inline float ClampF(float lo, float v, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

inline float MinF(float a, float b) {
    return (a < b) ? a : b;
}

inline float MaxF(float a, float b) {
    return (a > b) ? a : b;
}

int CordHitCallback(int msg, void* a);

// The next three functions are called once each and inlined there by the compiler. The functions themselves are not in the
// DOL, but their constants (0.001, 0.0; 1.0; 0.6, 32767, 0.5) come first in the pool, so they stood in front of CordMsg.

// Fades the two animation layers above the base one in and out.
void CordBlendLayers(Actor* a) {
    CordBeh* b = a->beh;

    if (fn_8008EA9C(a->unkD4, 1) == 1 && b->unk18 < gCordRise) {
        b->unk18 += 0.001 * a->dt * sCordRiseRate;
        b->unk18 = MinF(b->unk18, gCordRise);
        fn_8008F4F0(a->unkD4, 1, b->unk18);
    } else if (fn_8008EA9C(a->unkD4, 1) == 2) {
        b->unk18 += 0.001 * a->dt * -sCordRiseRate;
        if (b->unk18 <= 0.0f) {
            b->unk18 = 0.0f;
            fn_80090390(a->unkD4, 1);
        } else {
            fn_8008F4F0(a->unkD4, 1, b->unk18);
        }
    }
    a->unkF8 += 0.001 * a->dt;
    if (fn_8008EA9C(a->unkD4, 2) == 1 && a->unkF4 < gCordFall) {
        a->unkF4 += 0.001 * a->dt * sCordFallRate;
        a->unkF4 = MinF(a->unkF4, gCordFall);
        fn_8008F4F0(a->unkD4, 2, a->unkF4);
    } else if (fn_8008EA9C(a->unkD4, 2) == 2) {
        a->unkF4 += 0.001 * a->dt * -sCordFallRate;
        if (a->unkF4 <= 0.0f) {
            a->unkF4 = 0.0f;
            fn_80090390(a->unkD4, 2);
        } else {
            fn_8008F4F0(a->unkD4, 2, a->unkF4);
        }
    }
}

void CordPlayLook(Actor* a) {
    if (a == 0 || a->unkF8 < sCordLandSpeed) {
        return;
    }
    int anim = fn_800A1BC8(a->info->unk14, a->info->unk1C, 0xC5936568, 0, 0);
    if (fn_8008E7D0(anim) != 0) {
        ConditionSetBit(a->flags, 0x1C, 0);
        fn_8008F4F0(a->unkD4, 2, a->unkF4);
        fn_80090974(a->unkD4, 2, anim, 1.0f, 0x10, CordHitCallback, a);
        a->unkF8 = 0.0f;
    }
}

void CordPlayTaunt(Actor* a) {
    CordBeh* b = a->beh;
    if (a != 0 && fn_8008EA9C(a->unkD4, 1) != 1) {
        int pick;
        if (a->unk904 > 0.6f * a->info->maxHealth) {
            if (rand() / 32767.0f > 0.5f) {
                pick = 0;
            } else {
                pick = 1;
            }
        } else {
            if (rand() / 32767.0f > 0.5f) {
                pick = 2;
            } else {
                pick = 3;
            }
        }
        int anim = fn_800A1BC8(a->info->unk14, a->info->unk1C, 0xDEAFAC63, pick, 0);
        if (fn_8008E7D0(anim) != 0) {
            ConditionSetBit(a->flags, 0x1C, 0);
            fn_8008F4F0(a->unkD4, 1, b->unk18);
            fn_80090974(a->unkD4, 1, anim, 1.0f, 0x10, CordHitCallback, a);
        }
    }
}

// 0x80248FC8: actor message handler.
int CordMsg(int msg, void* p) {
    ActorMsg* m = (ActorMsg*)p;
    switch (msg) {
    case 0xC06: {
        Actor* a = m->actor;
        CordBeh* b = a->beh;
        u32 id = m->arg;
        if (id == 0x46341C3A || id == 0x239807 || id == 0x4A5C9FC) {
            fn_800CB8BC(a, (int)a->info, b->fxId, a->unk26C);
        }
        return 0;
    }
    case 0x7102: {
        CordBeh* b = m->actor->beh;
        if (b != 0) {
            u32 sig;
            if (m->arg < 0x3C) {
                m->unk10 = 0;
                return 1;
            }
            sig = StrHash("[FCOSVE]");
            StreamPut(m, &sig, 4);
            StreamPut(m, b, 0x38);
            return 1;
        }
        return 1;
    }
    case 0x7103: {
        CordBeh* b = m->actor->beh;
        if (b != 0) {
            if (m->size < 0x3C) {
                m->unk10 = 0;
                return 1;
            }
            if (StreamCheckName(m, "[FCOSVE]") == 0) {
                return 1;
            }
            memcpy(b, m->data, 0x38);
            m->size -= 0x38;
            m->data += 0x38;
            return 1;
        }
        return 1;
    }
    case 0x803: {
        Actor* a = m->actor;
        CordBeh* b = a->beh;
        if (b != 0) {
            gCordStates[b->state].enter(a);
        }
        return 0;
    }
    case 0x41E: {
        CordBeh* b = m->actor->beh;
        switch (m->arg) {
        case 0xAD8576FA:
            CordStateName((Buffer*)&m->size, gCordStates[b->state].name);
            return 0;
        }
        return 0;
    }
    case 0xC14: {
        char* player = (char*)GetPlayer();
        switch (m->size) {
        case 0x7BDA2B92:
            fn_8007EF48(*(int*)(player + 0x248), 1, "Blur Hit", 0, 0, 0, 0, 0, 0, (int)player);
            return 1;
        }
        return 0;
    }
    case 0x3000: {
        Actor* a = m->actor;
        CordBeh* b = a->beh;
        CordStop(a, b);
        return 0;
    }
    case 0xC00: {
        Actor* a = m->actor;
        CordBeh* b = a->beh;
        if (m->arg == 0) {
            CordStop(a, b);
        }
        return 0;
    }
    }
    return 0;
}

// 0x80249544: per-frame update.
int CordUpdate(void* aArg) {
    Actor* a;
    CordBeh* b;
    int next;
    if (aArg == 0) {
        return 0;
    }
    a = (Actor*)aArg;
    b = a->beh;
    if (HasCondition(a->flags, 9) != 0 && b->state != 0x20 && b->state != 0x21) {
        gCordStates[b->state].canLeave(a, 0x20);
        gCordStates[32].enter(a);
    }
    if (HasCondition(a->flags, 0x1C) != 0 || fn_8008EA9C(a->unkD4, 0) == 0 || fn_8008EA9C(a->unkD4, 0) == 2) {
        if (HasCondition(a->flags, 0xD) == 0 && HasCondition(a->flags, 9) == 0 &&
            HasCondition(a->flags, 10) == 0 && HasCondition(a->flags, 11) == 0) {
            gCordStates[b->state].enter(a);
        }
        if (HasCondition(a->flags, 0x1C) != 0 && HasCondition(a->flags, 0xD) != 0) {
            if (fn_8008E964(a->unkD4) != 0) {
                ConditionSetBit(a->flags, 0x1C, 0);
                ConditionSetBit(a->flags, 0x1D, 1);
            }
        }
    }
    if (a->unk220 == 4) {
        CordAdvance(a);
        next = b->state;
    } else {
        next = gCordStates[b->state].update(a);
    }
    if (next != b->state && gCordStates[b->state].canLeave(a, next) != 0) {
        gCordStates[next].enter(a);
    }
    if (b->fx != 0 || b->sound != -1) {
        int bone = fn_8003A1F0(a->model, (int)a->pose, ModelAnimate(a->model, 0, 0));
        if (b->fx != 0) {
            fn_8015A4AC(b->fx, 0.0f, bone + sCordBone * 0x30, 0, 0, 0.0f, 0);
        }
        if (b->sound != -1) {
            SoundParams v = gCordVec1;
            int flags = 0x180;
            fn_800277B0(b->sound, bone + sCordBone * 0x30 + 0x24, &v, &flags);
        }
    }
    return 1;
}

// 0x80249868: destroy.
void CordDestroy(Actor* a) {
    CordBeh* b = a->beh;
    a->update = 0;
    if (b->fx != 0) {
        fn_8015A10C(b->fx);
        b->fx = 0;
    }
    if (b->sound != -1) {
        fn_80027690(b->sound);
        b->sound = -1;
    }
    VFree(a->beh);
    a->beh = 0;
}

// 0x802498E4: create.
void CordCreate(int unused, Actor* a) {
    CordBeh* b;
    short id[8];
    if (a == 0) {
        return;
    }
    a->update = CordUpdate;
    a->unk118 = fn_800CDD10;
    b = (CordBeh*)VAlloc(0x38);
    if (b == 0) {
        a->beh = 0;
        return;
    }
    a->beh = b;
    if (HasCondition(a->flags, 10) != 0 || a->unk904 <= 0.0f) {
        b->state = 0x20;
        b->next = 0x21;
    } else {
        b->state = 3;
        b->next = 3;
    }
    b->unk10 = 0;
    b->unk18 = 0.0f;
    b->fx = 0;
    b->sound = -1;
    sCordHash = AssetFind(0xF2E2BEB8, 0x49BB30EF);
    sCordHash2 = AssetFind(0xF1754BF2, 0xD9404234);
    sCordFxHurt = FxFind("cord_hurt");
    sCordFxMad = FxFind("cord_mad");
    sCordFxRecover = FxFind("cord_recover");
    sCordFxBeep = FxFind("Cord_Grenade_Beep");
    sCordFxPower = FxFind("Cord_Grenade_PowerUp");
    sCordFxMelee = FxFind("Cord_Melee_Attack");
    sCordBone = AssetFind(0xF1754BF2, 0x3B5A8CE4);
    sCordBone = ModelFindBone(a->model, sCordBone);
    id[0] = (short)sCordHash;
    TextureLoad(id, 2);
    fn_80090634(a->unkD4, 0, 0, 0);
}

inline void CordHitFx(Actor* o, int fxId) {
    fn_800CB8BC(o, (int)o->info, fxId, o->unk26C);
}

// 0x80249AAC: state handler (animation/hit events).
int CordHandlerBasic(int msg, void* aArg) {
    CordBeh* b;
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    b = a->beh;
    switch (msg) {
    case 0x1B83833F:
        gCordStates[b->state].canLeave((Actor*)aArg, b->next);
        gCordStates[b->next].enter((Actor*)aArg);
        break;
    case 0x239807:
    case 0x4A5C9FC:
    case 0x46341C3A:
        CordHitFx(a, b->fxId);
        break;
    }
    return 1;
}

struct EventMsg {
    int unk0;
    int value;              // 0x04
    int target;             // 0x08
    u32 key;                // 0x0C
};

struct PosQuery {
    int unk0;
    u32 hash;
    char pad8[0x34 - 8];
    int pos[3];             // 0x34
};

// 0x80249BA8: state handler for attack states.
int CordHandlerAttack(int msg, void* aArg) {
    Actor* a;
    CordBeh* b;
    if (aArg == 0) {
        return 0;
    }
    a = (Actor*)aArg;
    b = a->beh;
    switch (msg) {
    case 0x1B83833F:
        gCordStates[b->state].canLeave((Actor*)aArg, b->next);
        gCordStates[b->next].enter((Actor*)aArg);
        if (fn_8016325C(a->sm) == 0) {
            break;
        }
        fn_80162610(a, a->sm, 0x1B83833F);
        break;
    case 0x45D9554: {
        PosQuery q;
        float v[3];
        float big;
        q.hash = sCordHash2;
        SendMsg(a->handle, 0x411, &q);
        big = 500.0f;
        v[0] = (float)q.pos[0];
        v[1] = (float)q.pos[1];
        v[2] = (float)q.pos[2];
        fn_80122108(256.0f, 256.0f, big, big, 0.75f, 0.4f, big, 0, a->handle, v, 0xB87F5DC2, a->handle);
        break;
    }
    case 0x26772E:
        fn_8016F120(sCordFxMad, &a->pos);
        break;
    case 0x216D8D: {
        SoundParams v = gCordVec0;
        int bone = fn_8003A1F0(a->model, (int)a->pose, ModelAnimate(a->model, 0, 0));
        b->fx = fn_8015A570(3.0f, 16.0f, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0, 0, -1);
        b->sound = fn_80027A58(1, bone + sCordBone * 0x30 + 0x24, &v, 0x180, 9);
        fn_8016F120(sCordFxBeep, &a->pos);
        fn_8016F120(sCordFxPower, &a->pos);
        break;
    }
    case -0x7D6246D:
    case 0x20EE36: {
        if (b->fx != 0) {
            fn_8015A10C(b->fx);
            b->fx = 0;
        }
        if (b->sound != -1) {
            fn_80027690(b->sound);
            b->sound = -1;
        }
        if (fn_8016325C(a->sm) == 5) {
            int anim = fn_80162610(a, a->sm, 0xF829DB93);
            if (anim != -1) {
                int target = a->handle;
                if (target != -1) {
                    EventMsg e;
                    e.value = anim;
                    e.target = target;
                    e.key = 0x7603EBEB;
                    SendMsg(target, 0xC14, &e);
                }
            }
        } else {
            fn_80162610(a, a->sm, 0xD19E338);
            fn_80162610(a, a->sm, 0x20EE36);
        }
        break;
    }
    case 0x239807:
    case 0x4A5C9FC:
    case 0x46341C3A:
        CordHitFx(a, b->fxId);
        break;
    }
    return 1;
}

// 0x80249F7C: callback for timed actions (hit/anim end).
int CordHitCallback(int msg, void* aArg) {
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    switch (msg) {
    case 0x1B83833F:
        if (fn_8016325C(a->sm) != 0) {
            fn_80162610(a, a->sm, 0x1B83833F);
        }
        break;
    case -0x7BC0BBB1:
    case 0x3A821DDD:
        fn_80162610(a, a->sm, 5);
        break;
    case 0x20EE36:
    case -0x7D6246D:
        if (fn_8016325C(a->sm) == 5) {
            int anim = fn_80162610(a, a->sm, 0xF829DB93);
            if (anim != -1) {
                int target = a->handle;
                if (target != -1) {
                    EventMsg e;
                    e.value = anim;
                    e.target = target;
                    e.key = 0x7603EBEB;
                    SendMsg(target, 0xC14, &e);
                }
            }
        } else {
            fn_80162610(a, a->sm, 0xD19E338);
            fn_80162610(a, a->sm, 0x20EE36);
        }
        break;
    }
    return 1;
}

// 0x8024A0E0: leave callbacks (record the next state and clear pose bits).
int CordLeaveClear(Actor* a, int next) {
    CordBeh* b = a->beh;
    b->next = next;
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 0x3B, 0);
    ConditionSetBit(a->flags, 0x30, 0);
    if (b->state == 0x15) {
        ConditionSetBit(a->flags, 0x10, 0);
    }
    return 1;
}

int CordLeaveFx(Actor* a, int next) {
    CordBeh* b = a->beh;
    b->next = next;
    if (b->fx != 0) {
        fn_8015A10C(b->fx);
        b->fx = 0;
    }
    if (b->sound != -1) {
        fn_80027690(b->sound);
        b->sound = -1;
    }
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 0x3B, 0);
    if (b->state == 0x15) {
        ConditionSetBit(a->flags, 0x10, 0);
    }
    return 1;
}

int CordLeaveNotify(Actor* a, int next) {
    CordBeh* b = a->beh;
    EventMsg e;
    b->next = next;
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 0x3B, 0);
    if (a->handle != -1) {
        e.target = a->handle;
        e.key = 0xE18980E3;
        e.value = 0;
        SendMsg(a->handle, 0xC14, &e);
    }
    if (b->state == 0x15) {
        ConditionSetBit(a->flags, 0x10, 0);
    }
    return 1;
}

int CordLeaveDefault(Actor* a, int next) {
    CordBeh* b = a->beh;
    b->next = next;
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 0x3B, 0);
    if (b->state == 0x15) {
        ConditionSetBit(a->flags, 0x10, 0);
    }
    return 1;
}

// 0x8024A330: current state accessor and trivial updates.
int CordGetState(Actor* a) { return a->beh->state; }

int CordUpdateDead(Actor* a) {
    CordBeh* b = a->beh;
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        CordAdvance(a);
    }
    return b->state;
}

int CordUpdateAdvance(Actor* a) {
    CordBeh* b = a->beh;
    CordAdvance(a);
    return b->state;
}

int CordUpdateAdvance2(Actor* a) {
    CordBeh* b = a->beh;
    CordAdvance(a);
    return b->state;
}


// Movement class of the actor: 0 still, 1 moving, 2 forced.
enum Movement { MOVE_STILL, MOVE_WALKING, MOVE_FORCED };

inline Movement MoveClass(Actor* a) {
    if (a->unk288 != 0) {
        return MOVE_FORCED;
    }
    if (FAbs(a->speed) > 25.0f) {
        return MOVE_WALKING;
    }
    return MOVE_STILL;
}

// Animation-end bookkeeping shared by the walk/run states.
inline void SmStep(Actor* a) {
    if (fn_8016325C(a->sm) == 6) {
        fn_80162610(a, a->sm, 0xE6B71BCC);
        fn_80162610(a, a->sm, 0x1B83833F);
    } else if (fn_8016325C(a->sm) == 7) {
        fn_80162610(a, a->sm, 0x968CBE3D);
        fn_80162610(a, a->sm, 0x1B83833F);
    }
}

// Blend time of CordPlayAnim. Retail's constant pool shows that it is defined here, ahead of the code that uses it; that
// it is an array of one entry is our guess.
static const float sCordBlendTime[1] = {150.0f};

// 0x8024A3F8: update for the three recover states.
int CordUpdateRecover(Actor* a) {
    CordBeh* b = a->beh;
    int next;
    CordAdvance(a);
    if (MemFlagIsSet(a->flags, 5) != 0) {
        if (a->handle != -1) {
            EventMsg e;
            e.target = a->handle;
            e.key = 0xE18980E3;
            e.value = 0;
            SendMsg(a->handle, 0xC14, &e);
        }
        next = 3;
    } else if (HasCondition(a->flags, 4) != 0 && b->state == 0x1B) {
        ConditionSetBit(a->flags, 4, 0);
        next = 0x1F;
    } else if (HasCondition(a->flags, 5) == 0 && b->state != 0x1E) {
        next = 0x1E;
    } else {
        next = b->state;
        if (next != 0x1E && next != 0x1A) {
            if (a->speed > 1.1920929e-07f) {
                next = 0x1C;
            } else if (a->speed < -1.1920929e-07f) {
                next = 0x1D;
            }
        }
    }
    return next;
}

// 0x8024A518: update for the ledge state.
int CordUpdateLedge(Actor* a) {
    CordBeh* b = a->beh;
    if (b->state == 0x16) {
        float zero[3];
        zero[0] = 0.0f;
        zero[1] = 0.0f;
        zero[2] = 0.0f;
        a->unk288 = 0;
        a->unk26C = 0;
        fn_800B5004(&a->vel.x, zero);
        MemCopyVec3((float*)a->flags, zero);
        fn_800BBCA8(a);
    }
    CordAdvance(a);
    if (HasCondition(a->flags, 5) != 0) {
        return 0x1A;
    }
    return b->state;
}

// The move state, shifted by the direction when walking (retail adds the base 3 afterwards).
static inline int CordMoveState(int next, int dir) {
    int state = next;
    state += next == 2 ? dir : 0;
    return state;
}

// 0x8024A5BC: update for the run states.
inline int VecNonZero(const Vec3* v) {
    float ax = FAbs(v->x);
    float ay = FAbs(v->y);
    float az = FAbs(v->z);
    return (ax > 1.1920929e-07f) + (ay > 1.1920929e-07f) + (az > 1.1920929e-07f);
}

int CordUpdateRun(Actor* a) {
    CordBeh* b = a->beh;
    int next = MoveClass(a);
    int dir = ZoneClassifyDirection(a, &a->vel);
    if (b->state == 0x16 && fn_8016325C(a->sm) != 0) {
        float zero[3];
        zero[0] = 0.0f;
        zero[1] = 0.0f;
        zero[2] = 0.0f;
        a->unk288 = 0;
        a->unk26C = 0;
        fn_800B5004(&a->vel.x, zero);
        MemCopyVec3((float*)a->flags, zero);
        fn_800BBCA8(a);
    }
    if (HasCondition(a->flags, 5) != 0) {
        return 0x1A;
    }
    SmStep(a);
    if (fn_8016325C(a->sm) == 0) {
        ConditionSetBit(a->flags, 0, 0);
    }
    if (fn_8016325C(a->sm) == 0 &&
        (next != 2 || VecNonZero(&a->vel) != 0)) {
        if (HasCondition(a->flags, 0x30) != 0) {
            if (rand() / 32767.0f < 0.666f) {
                return 0x17;
            }
            return 0x18;
        }
        if (MemFlagIsSet(a->flags, 3) != 0) {
            return CordMoveState(next, dir) + 3;
        }
        return next;
    }
    CordAdvance(a);
    return b->state;
}

// 0x8024A854: update for the walk states.
int CordUpdateWalk(Actor* a) {
    CordBeh* b = a->beh;
    int next = MoveClass(a);
    CordAdvance(a);
    if (HasCondition(a->flags, 5) != 0) {
        next = 0x1A;
    } else {
        SmStep(a);
        if (fn_8016325C(a->sm) == 4) {
            next = next + 0xF;
        } else if (fn_8016325C(a->sm) == 5) {
            next = 0x16;
        } else if (b->prevInput != next) {
            next = next + 9;
        } else {
            next = b->state;
        }
    }
    return next;
}

// 0x8024A9A4: update for the idle states.
int CordUpdateIdle(Actor* a) {
    CordBeh* b = a->beh;
    int next = MoveClass(a);
    int dir = ZoneClassifyDirection(a, &a->vel);
    CordAdvance(a);
    if (HasCondition(a->flags, 5) != 0) {
        return 0x1A;
    }
    if (HasCondition(a->flags, 0x30) != 0) {
        if (rand() / 32767.0f < 0.666f) {
            return 0x17;
        }
        return 0x18;
    }
    if (HasCondition(a->flags, 4) != 0) {
        ConditionSetBit(a->flags, 4, 0);
        CordPlayLook(a);
    }
    SmStep(a);
    if (fn_8016325C(a->sm) == 4 && HasCondition(a->flags, 0x2F) != 0) {
        ConditionSetBit(a->flags, 0x2F, 0);
        CordPlayTaunt(a);
    }
    if (fn_8016325C(a->sm) == 5) {
        return 0x16;
    }
    if (HasCondition(a->flags, 0x10) != 0) {
        return 0x15;
    }
    if (MemFlagIsSet(a->flags, 3) == 0) {
        return next;
    }
    if (b->prevInput != next || dir != b->unk10) {
        return CordMoveState(next, dir) + 3;
    }
    return b->state;
}

// 0x8024ADCC: update for the crouch states.
int CordUpdateCrouch(Actor* a) {
    CordBeh* b = a->beh;
    int next = MoveClass(a);
    CordAdvance(a);
    if (HasCondition(a->flags, 5) != 0) {
        return 0x1A;
    }
    SmStep(a);
    if (HasCondition(a->flags, 0x2F) != 0) {
        ConditionSetBit(a->flags, 0x2F, 0);
        return next + 0xF;
    }
    if (fn_8016325C(a->sm) == 5) {
        return 0x16;
    }
    if (HasCondition(a->flags, 0x10) != 0) {
        return 0x15;
    }
    if (MemFlagIsSet(a->flags, 3) != 0) {
        return next + 3;
    }
    if (b->prevInput != next) {
        return next;
    }
    return b->state;
}

// 0x8024AF6C
int CordEnterDead(Actor* a) {
    CordBeh* b = a->beh;
    a->unk10C = RangeResetFields;
    b->state = 0x21;
    b->next = 0x21;
    b->prevInput = 0;
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        fn_8008DE4C(a->unkD4, 0, b->anim, 0x18);
    }
    if (HasCondition(a->flags, 10) == 0) {
        ConditionSetBit(a->flags, 10, 1);
        ActorPlayAnim(a->handle, 0xDC04E3D5, a->handle);
    }
    return 1;
}

// 0x8024B02C
int CordEnterDown(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x20;
    b->next = 0x21;
    b->prevInput = 0;
    a->unk220 = 0;
    ConditionSetBit(a->flags, 0, 1);
    ConditionSetBit(a->flags, 9, 1);
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        CordPlayAnim(a, 0);
    }
    return 1;
}

// 0x8024B0C0
int CordEnterRecoverB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1F;
    b->next = 3;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    fn_8016F120(sCordFxMad, (char*)a + 0x24);
    return 1;
}

// 0x8024B130
int CordEnterRecoverA(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1E;
    b->next = 3;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    fn_8016F120(sCordFxRecover, (char*)a + 0x24);
    return 1;
}

// 0x8024B1A0
int CordEnterTurnB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1D;
    b->next = 0x1B;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 2);
    return 1;
}

// 0x8024B204
int CordEnterTurnA(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1C;
    b->next = 0x1B;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 1);
    return 1;
}

// 0x8024B268
int CordEnterAlert(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1B;
    b->next = 0x1B;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B2C8
int CordEnterHurt(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x1A;
    b->next = 0x1B;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 4, 0);
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    fn_8016F120(sCordFxHurt, (char*)a + 0x24);
    return 1;
}

// 0x8024B348
int CordEnterGrenadeB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x19;
    b->next = 3;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B3AC
int CordEnterGrenadeA(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x18;
    b->next = 3;
    b->prevInput = 0;
    b->unk14 = 0.0f;
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B418
int CordEnterMelee(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x17;
    b->next = 0x19;
    b->prevInput = 0;
    ConditionSetBit(a->flags, 4, 0);
    ConditionSetBit(a->flags, 0, 1);
    CordPlayAnim(a, 0);
    fn_8016F120(sCordFxMelee, (char*)a + 0x24);
    return 1;
}

// 0x8024B498
int CordEnterLedge(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    ConditionSetBit(a->flags, 0x3B, 1);
    b->state = 0x16;
    b->next = 3;
    b->prevInput = 0;
    float roll = (float)rand() / 32767.0f;
    CordPlayAnim(a, roll > 0.5f ? 0 : 1);
    return 1;
}

// 0x8024B550
int CordEnterDrop(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    b->state = 0x15;
    b->next = 3;
    b->prevInput = 0;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B5BC
int CordEnterRunStart(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x10;
    b->next = 4;
    b->prevInput = 1;
    if (a->unk904 < 0.5f * (float)a->info->maxHealth) {
        CordPlayAnim(a, 1);
    } else {
        CordPlayAnim(a, 0);
    }
    return 1;
}

// 0x8024B644
int CordEnterRunB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 10;
    b->next = 0x10;
    b->prevInput = 1;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B688
int CordEnterRunA(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 4;
    b->next = 4;
    b->prevInput = 1;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B6C8
int CordEnterIdleRun(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 1;
    b->next = 1;
    b->prevInput = 1;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B704
int CordEnterWalkStart(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0x11;
    b->next = 5;
    b->prevInput = 2;
    if (a->unk904 < 0.5f * (float)a->info->maxHealth) {
        CordPlayAnim(a, 1);
    } else {
        CordPlayAnim(a, 0);
    }
    return 1;
}

// 0x8024B78C
int CordEnterWalkB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 0xB;
    b->next = 0x11;
    b->prevInput = 2;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B7D0
int CordEnterStrafeD(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 8;
    b->next = 8;
    b->prevInput = 2;
    b->unk10 = 3;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B818
int CordEnterStrafeC(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 7;
    b->next = 7;
    b->prevInput = 2;
    b->unk10 = 2;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B85C
int CordEnterStrafeB(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 6;
    b->next = 6;
    b->prevInput = 2;
    b->unk10 = 1;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B8A4
int CordEnterStrafeA(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 5;
    b->next = 5;
    b->prevInput = 2;
    b->unk10 = 0;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B8EC
int CordEnterWalkIdle(Actor* a) {
    CordBeh* b = a->beh;
    b->state = 2;
    b->next = 2;
    b->prevInput = 2;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024B928
int CordEnterStandStart(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    b->state = 0xF;
    b->next = 3;
    b->prevInput = 0;
    if (a->unk904 < 0.5f * (float)a->info->maxHealth) {
        CordPlayAnim(a, 1);
    } else {
        CordPlayAnim(a, 0);
    }
    return 1;
}

// 0x8024B9DC
int CordEnterStandB(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    b->state = 9;
    b->next = 0xF;
    b->prevInput = 0;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024BA48
int CordEnterIdleA(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    b->state = 3;
    b->next = 3;
    b->prevInput = 0;
    b->unk10 = 0;
    CordPlayAnim(a, 0);
    return 1;
}

// 0x8024BAB4
int CordEnterIdle(Actor* a) {
    CordBeh* b = a->beh;
    ConditionSetBit(a->flags, 0, 1);
    b->state = 0;
    b->next = 0;
    b->prevInput = 0;
    CordPlayAnim(a, 0);
    return 1;
}


// The same helper as in u_801BF578 and u_801B8FC0: retail keeps -limit in the register of the result.
inline float ClampMotion(float value, float limit) {
    float lo = -limit;
    return value < lo ? lo : (value > limit ? limit : value);
}

inline float SignF(float v) {
    return (v < 0.0f) ? -1.0f : 1.0f;
}

// Inline setters: retail loads the target pointer once per vector and shares the zero between them.
inline void SetXyz(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Blocks that retail repeats in CordAdvance (the same helpers as in FearAdvance, u_801F2DA4).
static inline void CordStepVelocity(Actor* a, Vec3* step, Mtx34* inv) {
    float rate;

    ActorGetMatrix(inv, a);
    fn_800A0168(inv, inv);
    fn_800A0030(step, inv, step);
    a->vel.x = step->x;
    a->vel.y = step->y;
    a->vel.z = step->z;
    a->vel.z = 0.0f;
    rate = 1000.0f / a->dt;
    a->vel.x *= rate;
    a->vel.y *= rate;
    a->vel.z *= rate;
}

static inline void CordFaceHeading(Actor* a, Vec3* heading, PlaceF* place) {
    Vec3Set(heading, a->rot.z, 0.0f, 0.0f);
    EulerNormalize(heading, heading);
    MtxSetEuler((Mtx34*)place, heading);
    place->pos.x = (float)a->pos.x;
    place->pos.y = (float)a->pos.y;
    place->pos.z = (float)a->pos.z;
    PlacementToMatrix((Mtx34*)a, place);
}

static inline void CordAddStep(Actor* a, Vec3* step, Mtx34* inv, PlaceF* place) {
    ActorGetMatrix(inv, a);
    fn_800A0168(inv, inv);
    step->y = 0.0f;
    step->z = 0.0f;
    fn_800A0030(step, inv, step);
    place->pos.x = step->x + place->pos.x;
    place->pos.y = step->y + place->pos.y;
    place->pos.z = step->z + place->pos.z;
}

// Swings the upper body towards the target heading, braking in time to stop there. Inline: the identical block is in
// fn_801C7D78 (u_801C02FC).
inline void CordSwingHeading(Actor* a) {
    int sign = 1;

    if ((int)(a->targetHeading - a->heading) < 0) {
        sign = -1;
    }
    if (FAbs(a->targetHeading - a->heading) > 0.5f * FAbs(a->turnRate * a->turnRate) / 200.0f) {
        a->turnRate += 0.001f * (a->dt * (200.0f * SignF(a->targetHeading - a->heading)));
    } else if (a->turnRate > 1.1920929e-7f) {
        a->turnRate = MaxF(0.0f, a->turnRate - 0.001f * (200.0f * a->dt));
    } else if (a->turnRate < 1.1920929e-7f) {
        a->turnRate = MinF(0.0f, a->turnRate + 0.001f * (200.0f * a->dt));
    } else {
        a->turnRate = 0.0f;
    }
    a->turnRate = ClampF(-300.0f, a->turnRate, 300.0f);
    a->heading += 0.001f * (a->turnRate * a->dt);
    if (sign != SignF(a->targetHeading - a->heading) || FAbs(a->heading - a->targetHeading) < 2.0f) {
        a->heading = a->targetHeading;
        a->turnRate = 0.0f;
    }
}

// 0x8024BB18: per-frame movement/animation step shared by all states.
void CordAdvance(Actor* a) {
    CordBeh* b = a->beh;
    PlaceF place;
    Mtx34 inv;
    Vec3 heading;
    Vec3 step;
    int stand = 0;
    int anim;

    if (a->pose == 0) {
        return;
    }
    CordBlendLayers(a);
    fn_800913EC(a->unkD4, &step, a->dt);
    anim = ModelAnimate(a->model, (char*)a->pose, 1);
    AnimApply(a->unkD4, (char*)a->pose, anim, a->unkD0);
    if (HasCondition(a->flags, 10) == 0 && HasCondition(a->flags, 9) == 0) {
        int base = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x922BF04E));
        int tip = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x21C5E0));

        BoneAddRotX(a->pose, tip, a->heading);
        SplineQuatRotateRamp((float*)a->pose, a->rot.x, base, tip, a->info->type);
    }
    if (HasCondition(a->flags, 0xD) == 0 && HasCondition(a->flags, 0xC) == 0) {
        float ground = fn_800CC2D0(a, 1, &b->fxId, &b->unk28);
        float yaw;
        float pitch;
        float speed;
        float pitchSpeed;

        if (-999999.0f != ground) {
            a->p84.z = ground + a->pose->pos.z;
        }
        a->pos.z = (int)a->p84.z;
        SetXyz(&a->pose->pos, 0.0f, 0.0f, 0.0f);
        if (MemFlagIsSet(a->flags, 0x16) != 0 || 0.0f != a->heading) {
            CordSwingHeading(a);
        }
        if (HasCondition(a->flags, 0) == 0 && MemFlagIsSet(a->flags, 4) == 0 && MemFlagIsSet(a->flags, 0x17) == 0 &&
            HasCondition(a->flags, 0x40) == 0) {
            stand = fn_800CADE0(a);
            ConditionSetBit(a->flags, 0x2D, 0);
        } else {
            ConditionSetBit(a->flags, 0x2D, 1);
        }
        yaw = a->speed;
        pitch = a->unk27C;
        if (b->state == 0x1B || b->state == 0x1D || b->state == 0x1C) {
            speed = 90.0f;
        } else if (a->unk26C == 1) {
            speed = a->info->turnSpeed / 2.0f;
        } else if (a->unk26C == 0) {
            speed = 4.5f * a->info->turnSpeed;
        } else if (HasCondition(a->flags, 0x28) != 0) {
            speed = 4.0f * a->info->turnSpeed;
        } else if (HasCondition(a->flags, 0x27) == 0) {
            speed = 5.5f * a->info->turnSpeed;
        } else {
            speed = a->info->turnSpeed;
        }
        pitchSpeed = 0.4f * speed;
        if (yaw > 1.1920929e-7f) {
            a->rot.z += MinF(speed * a->dt / 1000.0f, yaw);
        } else if (yaw < -1.1920929e-7f) {
            a->rot.z += MaxF(-(speed * a->dt / 1000.0f), yaw);
        }
        if (pitch > 1.1920929e-7f) {
            a->rot.x += MinF(pitchSpeed * a->dt / 1000.0f, pitch);
        } else if (pitch < -1.1920929e-7f) {
            a->rot.x += MaxF(-(pitchSpeed * a->dt / 1000.0f), pitch);
        }
        a->rot.x = ClampMotion(a->rot.x, a->info->unk08);
        if (FAbs(yaw) > 1.1920929e-7f) {
            a->heading = a->targetHeading;
        }
        if (HasCondition(a->flags, 0) != 0) {
            b->vel.x += step.x;
            b->vel.y += step.y;
            b->vel.z += step.z;
            CordStepVelocity(a, &step, &inv);
        } else if (HasCondition(a->flags, 0x2D) == 0) {
            fn_800CAD0C(a, stand);
        }
        EulerNormalize(&a->rot, &a->rot);
        CordFaceHeading(a, &heading, &place);
        CordAddStep(a, &step, &inv, &place);
        ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->pose);
    } else if (HasCondition(a->flags, 0xC) != 0) {
        fn_800CC2D0(a, 1, &b->fxId, &b->unk28);
        if (fn_8008EA9C(a->unkD4, 0) != 0) {
            if (HasCondition(a->flags, 0xC) != 0) {
                Vec3* root;

                BoneGetMatrix((Mtx34*)&place, a->pose);
                MtxGetEuler(&a->rot, (Mtx34*)&place);
                PlacementToMatrix((Mtx34*)a, &place);
                a->p84 = a->pose->pos;
                root = &a->pose->pos;
                a->pos.x = (int)root->x;
                a->pos.y = (int)root->y;
                a->pos.z = (int)root->z;
            } else {
                CordFaceHeading(a, &heading, &place);
            }
        }
        ModelSetMatrix(a->model, 0, (char*)a->pose);
    } else {
        Mtx34 orient;
        float ground;

        a->rot.x = 0.0f;
        ground = fn_800CC2D0(a, 1, &b->fxId, &b->unk28);
        if (-999999.0f != ground) {
            a->p84.z = ground + a->pose->pos.z;
            a->pose->pos.z = 0.0f;
        }
        a->pos.z = (int)a->p84.z;
        CordStepVelocity(a, &step, &orient);
        CordFaceHeading(a, &heading, &place);
        ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->pose);
    }
}

// 0x8024C7D4: start an animation for the current state.
void CordPlayAnim(Actor* a, int variant) {
    CordBeh* b;
    int anim;
    float blend = 1.0f;
    if (a == 0) {
        return;
    }
    b = a->beh;
    if (b->state == 0x16 && a->unk904 < 0.6f * (float)a->info->maxHealth) {
        blend = 1.25f;
    }
    if (b->state == 0x19 || b->state == 0x17) {
        blend = 4.0f;
    }
    if (b->state == 0x1D || b->state == 0x1C) {
        blend = 2.0f;
    }
    if (b->state == 0x18) {
        blend = 0.6f;
    }
    b->vel.x = 0.0f;
    b->vel.y = 0.0f;
    b->vel.z = 0.0f;
    if (HasCondition(a->flags, 0xC) != 0) {
        ConditionSetBit(a->flags, 0xC, 0);
        ConditionSetBit(a->flags, 0xE, 1);
        fn_8008F4E8(a->unkD4, 0);
        fn_8008F378(a->unkD4);
        fn_8008F4EC(a->unkD4, 0);
    }
    anim = fn_800A1BC8(a->info->unk14, a->info->unk1C, gCordStates[b->state].hash, variant, 0);
    if (fn_8008E7D0(anim) != 0) {
        ConditionSetBit(a->flags, 0x1C, 0);
        if (HasCondition(a->flags, 0xE) != 0 || anim == b->anim) {
            fn_8008F230(a->unkD4, 0, 0, 0.0f);
            ConditionSetBit(a->flags, 0xE, 0);
        } else {
            float t = sCordBlendTime[0];
            if ((b->state == 0x17 || b->state == 0x18) &&
                (b->anim == fn_800A1BC8(a->info->unk14, a->info->unk1C, gCordStates[22].hash, 0, 0) ||
                 b->anim == fn_800A1BC8(a->info->unk14, a->info->unk1C, gCordStates[22].hash, 1, 0))) {
                t = 400.0f;
                t *= blend;
            }
            fn_8008F230(a->unkD4, 0, 1, t);
        }
        fn_80090974(a->unkD4, 0, anim, blend, 9, (int (*)(int, void*))gCordStates[b->state].handler, a);
        b->anim = anim;
    }
}
