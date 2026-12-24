// u_801F7F48.cpp: crouching fear behaviour variant (0x801F7F48-0x801FC634).
// The crouch sibling of the fear AI in u_801F2DA4: an actor with a ten-state machine (idle, run, cower, crouch ...) driven from a state table of
// {anim hash, enter, canLeave, update, handler, name} records.  The message handler answers the
// state-name query, forwards hits to the damage code and stashes one pending 0x1800 message to
// replay when the state machine ends.  Names are descriptive guesses; unmatched against retail so far.

#include <dolphin/gx.h>
#include "game/msg.h"
#include "game/string.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the actor actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

extern "C" {
int rand(void);
int SendMsg(int to, int msg, void* data);
}

struct CrouchBeh;

struct Pose {
    char pad0[0x10];
    float pos[3];           // 0x10
};

struct ActorInfo {
    char pad0[8];
    float unk08;            // 0x08
    char pad0C[0xC4 - 0x0C];
    float unkC4;            // 0xC4
    char padC8[0x168 - 0xC8];
    u32 animSet;            // 0x168
};

// Actor (only the fields used here).
struct Actor {
    char pad0[0x24];
    int pos[3];             // 0x24
    char pad30[8];          // 0x30
    int handle;             // 0x38
    char pad3C[4];          // 0x3C
    int* bounds;            // 0x40  min x, y, z then max x, y, z
    char pad44[0x84 - 0x44];
    float p84[3];           // 0x84
    char pad90[0xC4 - 0x90];
    ActorInfo* info;        // 0xC4
    char padC8[4];          // 0xC8
    int model;              // 0xCC
    int unkD0;              // 0xD0
    int unkD4;              // 0xD4
    char padD8[0xF0 - 0xD8];
    Pose* pose;             // 0xF0
    char padF4[0x110 - 0xF4];
    int (*update)(Actor*);  // 0x110
    char pad114[4];         // 0x114
    void* unk118;           // 0x118
    char pad11C[0x134 - 0x11C];
    CrouchBeh* beh;           // 0x134
    float dt;               // 0x138
    char pad13C[0x220 - 0x13C];
    int unk220;             // 0x220
    char pad224[0x240 - 0x224];
    float vel[3];           // 0x240
    float rot[3];           // 0x24C
    float unk258;           // 0x258
    char pad25C[0x26C - 0x25C];
    int unk26C;             // 0x26C
    char flags[0x27C - 0x270]; // 0x270 condition bits
    float unk27C;           // 0x27C
    char pad280[4];
    float speed;            // 0x284
    char pad288[0x2B0 - 0x288];
    float unk2B0;           // 0x2B0
    char pad2B4[0x5E4 - 0x2B4];
    float unk5E4;           // 0x5E4
    char pad5E8[8];
    void* unk5F0;           // 0x5F0
    char pad5F4[0x608 - 0x5F4];
    int unk608;             // 0x608
    char pad60C[0x894 - 0x60C];
    char sm[0x8EC - 0x894]; // 0x894 sub state machine
    int unk8EC;             // 0x8EC
    int unk8F0;             // 0x8F0
    char pad8F4[0x908 - 0x8F4];
    u32 unk908;             // 0x908
    char pad90C[0x918 - 0x90C];
    float unk918;           // 0x918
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

// Behaviour block (VAlloc'd, 0x34 bytes).
struct CrouchBeh {
    u32 animSet;            // 0x00
    u32 hash;               // 0x04
    int state;              // 0x08
    int next;               // 0x0C
    int anim;               // 0x10
    int unk14;              // 0x14
    int unk18;              // 0x18
    float timer;            // 0x1C
    float timer2;           // 0x20
    float ground;           // 0x24
    u32 flags;              // 0x28
    int pendingMsg;         // 0x2C
    void* pendingData;      // 0x30
};

// Message block seen by the actor message handler.
struct ActorMsg {
    Actor* actor;           // 0x00
    int unk04;              // 0x04
    int unk08;              // 0x08
    int unk0C;              // 0x0C
    int unk10;              // 0x10
    int unk14;              // 0x14
};

// Message 0x407: the actor is hit.
struct HitMsg {
    Actor* actor;           // 0x00
    int unk04;              // 0x04
    int from;               // 0x08
    float damage;           // 0x0C
    int unk10;              // 0x10
    u32 type;               // 0x14
    IVec3 pos;              // 0x18
    IVec3 dir;              // 0x24
    char pad30[0x14];       // 0x30
    int bone;               // 0x44
};

struct EventMsg {
    int unk0;
    int value;              // 0x04
    int target;             // 0x08
    u32 key;                // 0x0C
};

extern "C" {
int fn_800CBAA0(void* msg, int a, int b);
int fn_800C5210(int id, int msg, void* data);
void fn_802C24E4(void* a, void* b);
void fn_8028C188(Buffer* b, char* data, int len);
void fn_801BE690(Actor* a);
void fn_801BD7D4(Actor* a);
void fn_801BE5D4(Actor* a);
int fn_8016325C(void* sm);
int fn_80162610(Actor* a, void* sm, u32 msg);
int fn_8008EA9C(int a, int b);
void fn_8008DE4C(int a, int b, int c, int d);
int fn_80212730(int h);
void fn_80090634(int a, int b, int c, int d);
void fn_800CDD10(void);
float fn_800CC2D0(Actor* a, int n, int* p, int* q);
}
struct Owner;
extern int OwnerId(Owner* o);
extern int ModelBoneName(int model, int bone);
extern void AnimBankUnref(u32 a, u32 b);
extern void AnimBankActivate(u32 a, u32 b);
extern int Fn800F7DEC(int a, int b, int c, int d, void* e);
extern int HasCondition(void* flags, int bit);
extern void ConditionSetBit(void* flags, int bit, int on);
extern int MemFlagIsSet(void* flags, int bit);
extern void VFree(void* p);
extern void* VAlloc(int size);
extern int AssetFind(u32 a, u32 b);

extern "C" {
int fn_800A1BC8(int a, int b, u32 hash, int c, int d);
int fn_800A1AC4(int a, int b, u32 hash);
int fn_8008E7D0(void);
void fn_8008F4F0(float f, int h, int n);
void fn_80090974(float f, int h, int n, int v, int m, int (*cb)(int, void*), Actor* a);
void fn_8008F4E8(int h, int n);
void fn_8008F378(int h);
void fn_8008F4EC(int h, int n);
void fn_8008F230(float f, int h, int a, int b);
void fn_800BBCA8(Actor* a);
}
extern void ActorGetMatrix(Mtx34* m, int actor);
extern void MtxSetEuler(Mtx34* m, Vec3* e);
extern void MtxGetEuler(Vec3* e, Mtx34* m);
extern void PlacementToMatrix(Actor* a, Mtx34* m);
extern void ModelSetMatrix(int model, Mtx34* m, Pose* pose);
extern void BoneGetMatrix(Mtx34* m, void* p);
extern void BoneSetMatrix(float* q, float* v);
extern void LinkInfoInit(Mtx34* m);
extern void EulerNormalize(Vec3* dst, Vec3* src);
extern void Vec3Set(Vec3* v, float x, float y, float z);
extern int FollowGetTargetPos(void* flags, Vec3* out);
extern int ModelAnimate(int model, char* anim, int n);
extern int ModelFindBone(int model, int id);
extern void AnimApply(int h, Pose* p, int anim, int d);
extern "C" {
void fn_800913EC(float dt, int h, float* out);
void fn_801BE4B8(Actor* a);
void fn_800A0168(Mtx34* dst, Mtx34* src);
void fn_800A0030(float* dst, Mtx34* m, float* src);
void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
void fn_800CA1B0(Actor* a, int b1, int b2, Mtx34* m, void* extra);
void PSQUATMultiply(Pose* a, float* b, float* c);
void C_QUATSlerp(float t, float* a, float* b, Pose* out);
}
extern void BoneWorldMatrix(float* dst, Pose* p, float* src);
extern void ActorPlayAnim(int h, u32 hash, int h2);
extern void SplineQuatRotateRamp(float f, Pose* pose, int bone1, int bone2, u32 id);
extern int SendMsgOut(int to, int msg, void* data);
extern int lbl_804D3348;      // sCrouchUnk
extern int lbl_804D334C;     // sCrouchBone

int CrouchUpdate(Actor* a);
int CrouchSmHandlerA(int msg, void* p);
int CrouchSmHandlerB(int msg, void* p);
int CrouchLeaveClear(Actor* a);
int CrouchLeaveCower(Actor* a, int next);
int CrouchLeaveDefault(Actor* a, int next);
int CrouchGetState(Actor* a);
int CrouchUpdateAdvance(Actor* a);
int CrouchUpdateIdle(Actor* a);
int CrouchUpdateRun(Actor* a);
int CrouchUpdateCower(Actor* a);
int CrouchUpdateWait(Actor* a);
int CrouchEnterDead(Actor* a);
int CrouchEnterHit(Actor* a);
int CrouchEnterStagger(Actor* a);
bool CrouchEnterCower(Actor* a);
int CrouchEnterState5(Actor* a);
int CrouchEnterState4(Actor* a);
int CrouchEnterState3(Actor* a);
int CrouchEnterState2(Actor* a);
int CrouchEnterState1(Actor* a);
int CrouchEnterState0(Actor* a);

// The states (0x803b9ce8).
static StateDef gCrouchStates[10] = {
    { 0xFBF3054B, CrouchEnterState0, CrouchLeaveDefault, CrouchUpdateCower, CrouchSmHandlerB, "" },
    { 0x826DBBC8, CrouchEnterState1, CrouchLeaveDefault, CrouchUpdateCower, CrouchSmHandlerA, "" },
    { 0x3333CFE5, CrouchEnterState2, CrouchLeaveCower, CrouchUpdateWait, CrouchSmHandlerB, "" },
    { 0x73133600, CrouchEnterState3, CrouchLeaveDefault, CrouchUpdateCower, CrouchSmHandlerB, "" },
    { 0x0020EE36, CrouchEnterState4, CrouchLeaveCower, CrouchUpdateRun, CrouchSmHandlerB, "" },
    { 0xEF53A1B3, CrouchEnterState5, CrouchLeaveDefault, CrouchUpdateCower, CrouchSmHandlerB, "" },
    { 0x8FDD7599, (EnterFn)CrouchEnterCower, CrouchLeaveCower, CrouchUpdateIdle, CrouchSmHandlerB, "" },
    { 0x806E6EB5, CrouchEnterStagger, CrouchLeaveDefault, CrouchUpdateCower, CrouchSmHandlerB, "" },
    { 0x03E7CF0D, CrouchEnterHit, CrouchLeaveCower, CrouchUpdateAdvance, CrouchSmHandlerB, "" },
    { 0x001FF464, CrouchEnterDead, (LeaveFn)CrouchLeaveClear, CrouchGetState, CrouchSmHandlerB, "" },
};

void CrouchAdvance(Actor* a);

// Start an animation of the current state's set and blend to it.
inline void CrouchPlayAnim(Actor* a, int variant) {
    CrouchBeh* b;
    int anim;
    if (a == 0) {
        return;
    }
    b = a->beh;
    if (HasCondition(a->flags, 0xC) != 0) {
        ConditionSetBit(a->flags, 0xC, 0);
        ConditionSetBit(a->flags, 0xE, 1);
        fn_8008F4E8(a->unkD4, 0);
        fn_8008F378(a->unkD4);
        fn_8008F4EC(a->unkD4, 0);
    }
    anim = fn_800A1BC8(b->hash, b->animSet, gCrouchStates[b->state].hash, variant, 0);
    if (fn_8008E7D0() != 0) {
        ConditionSetBit(a->flags, 0x1C, 0);
        fn_80090974(1.0f, a->unkD4, 0, anim, 9, gCrouchStates[b->state].handler, a);
        if (HasCondition(a->flags, 0xE) != 0 || b->anim == anim) {
            fn_8008F230(0.0f, a->unkD4, 0, 0);
            ConditionSetBit(a->flags, 0xE, 0);
        } else {
            fn_8008F230(150.0f, a->unkD4, 0, 1);
        }
        b->anim = anim;
    }
}

// Asks `source` for its kind (message 0x41E, hash 0x273A5D). An inline: retail gives the query the lowest stack
// slot and repeats the destructor's null check, as in u_801C02FC.
static inline int CrouchQueryKind(int source, u32* kind) {
    QueryMsg q;
    int ok;

    q.hash = 0x273A5D;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    ok = SendMsg(source, 0x41E, &q);
    *kind = *(u32*)&q.result;
    return ok;
}

// State name reply of the 0x41E query. An inline: the String slots ascend (docs/matching-tricks.md).
static inline void CrouchStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Message 0xC14: a keyed event of the actor.
static inline int CrouchEvent(ActorMsg* m) {
    Actor* a = m->actor;
    CrouchBeh* b = a->beh;

    switch (m->unk0C) {
    case 0x93F5146E:
        b->flags |= 1;
        return 1;
    case 0x672F35C2:
        ConditionSetBit(a->flags, 0xE, 1);
        fn_8008DE4C(a->unkD4, 0, b->anim, 0x18);
        fn_801BE690(a);
        fn_801BD7D4(a);
        break;
    }
    return 0;
}

// Message 0x1800: kept until the state machine ends.
static inline int CrouchStash(ActorMsg* m) {
    CrouchBeh* b = m->actor->beh;

    if (b->pendingMsg != -1) {
        b->pendingMsg = -1;
        VFree(b->pendingData);
    }
    b->pendingMsg = 0x1800;
    b->pendingData = VAlloc(0x20);
    memcpy(b->pendingData, m, 0x20);
    b->flags |= 1;
    return 1;
}

// Message 0x407. An inline: retail gives its message blocks lower stack slots than the state-name Strings.
static inline int CrouchHit(HitMsg* m) {
    Actor* a = m->actor;

    if (fn_800C5210(OwnerId((Owner*)a), 0x407, m) != 0) {
        return 1;
    }
    // Hits from actors of the same kind are ignored.
    if (a->unk908 != 0 && m->from != a->handle) {
        u32 kind;

        if (CrouchQueryKind(m->from, &kind) != 0 && kind == a->unk908) {
            return 1;
        }
    }
    if (m->type == 0x672F35C2) {
        ConditionSetBit(a->flags, 0xB, 0);
        return 0;
    }
    if (m->type == 0x75715902) {
        fn_802C24E4(&m->pos, &m->dir);
    } else if (m->type == 0x403548D0) {
        Msg400 info;

        SendMsg(a->handle, 0x400, &info);
        if ((info.flags & ~1) != 0) {
            return 1;
        }
    }
    // Triple damage on the weak bone.
    if (lbl_804D334C == ModelBoneName(a->model, m->bone) && MemFlagIsSet(a->flags, 0x22) == 0) {
        m->damage *= 3.0f;
    }
    return 0;
}

// 0x801F7F48: actor message handler.
int CrouchMsg(int msg, void* p) {
    switch (msg) {
    case 0:
        return fn_800CBAA0(p, 0, 0);
    case 10:
        return fn_800CBAA0(p, 0, 1);
    case 0x7300:
        return fn_800CBAA0(p, 1, 0);
    case 0x41E: {
        Msg41E* query = (Msg41E*)p;
        CrouchBeh* b = query->actor->beh;

        switch (query->cmd) {
        case 0xAD8576FA:
            CrouchStateName(&query->result, gCrouchStates[b->state].name);
            return 0;
        }
        return 0;
    }
    case 0xC14:
        return CrouchEvent((ActorMsg*)p);
    case 0x1800:
        return CrouchStash((ActorMsg*)p);
    case 0x407:
        return CrouchHit((HitMsg*)p);
    }
    return 0;
}

// 0x801F8328: per-frame update.
int CrouchUpdate(Actor* a) {
    CrouchBeh* b;
    int next;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (b->timer2 > 0.0f) {
        b->timer2 -= a->dt;
    }
    if (HasCondition(a->flags, 0x1C) != 0 ||
        ((fn_8008EA9C(a->unkD4, 0) == 0 || fn_8008EA9C(a->unkD4, 0) == 2) &&
         HasCondition(a->flags, 0xD) == 0 && HasCondition(a->flags, 9) == 0 &&
         HasCondition(a->flags, 10) == 0 && b->state != 8 && b->state != 9)) {
        gCrouchStates[b->state].enter(a);
    }
    if (a->unk220 == 4) {
        CrouchAdvance(a);
        next = b->state;
    } else {
        next = gCrouchStates[b->state].update(a);
    }
    if (next != b->state) {
        if (gCrouchStates[b->state].canLeave(a, next) != 0) {
            gCrouchStates[next].enter(a);
        }
    }
    if ((b->flags & 2) != 0) {
        int msg = b->pendingMsg;
        void* data = b->pendingData;
        b->pendingMsg = -1;
        b->pendingData = 0;
        ConditionSetBit(a->flags, 0xE, 1);
        fn_8008DE4C(a->unkD4, 0, b->anim, 0x18);
        fn_801BE690(a);
        fn_801BD7D4(a);
        if (a->handle != -1) {
            EventMsg e;
            e.key = 0x7DF38296;
            e.value = 0;
            e.target = a->handle;
            SendMsg(a->handle, 0xC14, &e);
        }
        if (msg != -1 && data != 0) {
            SendMsg(a->handle, msg, data);
            VFree(data);
        }
    }
    return 1;
}

// 0x801F8594: destroy.
void CrouchDestroy(Actor* a) {
    CrouchBeh* b = a->beh;
    AnimBankUnref(b->hash, b->animSet);
    a->update = 0;
    if (b->pendingMsg != -1) {
        b->pendingMsg = -1;
        VFree(b->pendingData);
    }
    VFree(a->beh);
    a->beh = 0;
}

// 0x801F8608: create.
void CrouchCreate(int unused, void* aArg) {
    CrouchBeh* b;
    if (aArg != 0) {
        Actor* a = (Actor*)aArg;
        a->update = CrouchUpdate;
        a->unk118 = fn_800CDD10;
        b = (CrouchBeh*)VAlloc(0x34);
        if (b == 0) {
            a->beh = 0;
        } else {
            u32 h = 0;
            const char* name = "FearAI_AnimWayCrouch";
            const char* p = name;
            const char* q = name;
            a->beh = b;
            b->state = 0;
            b->next = 2;
            b->anim = -1;
            b->flags = 0;
            b->timer = 3000.0f * ((float)rand() / 32767.0f) + 2000.0f;
            b->timer2 = 0.0f;
            b->pendingMsg = -1;
            b->pendingData = 0;
            a->unk918 = -999999.0f;
            b->ground = fn_800CC2D0(a, 1, &b->unk14, &b->unk18);
            lbl_804D3348 = AssetFind(0xF2E2BEB8, 0x154CDE5C);
            lbl_804D334C = AssetFind(0xF1754BF2, 0x21C5E0);
            for (; *q != 0; q++) {
                u32 c;
                if ((unsigned char)*p == 0xFF) {
                    c = 0xFFFFFFFF;
                } else {
                    c = __upper_map[(unsigned char)*p];
                }
                h = h * 31 + (c & 0xFF);
                p++;
            }
            b->hash = h % 0xFFFFFFFF;
            b->animSet = a->info->animSet;
            AnimBankActivate(b->hash, b->animSet);
            fn_80090634(a->unkD4, 0, 0, 0);
            ConditionSetBit(a->flags, 0x1C, 1);
        }
    }
}

// 0x801F87F4: state-machine handler A.
int CrouchSmHandlerA(int msg, void* aArg) {
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    fn_80162610(a, a->sm, msg);
    switch (msg) {
    case 0x1B83833F:
        a->beh->flags |= 2;
        break;
    }
    return 1;
}

// 0x801F8870: state-machine handler B.
int CrouchSmHandlerB(int msg, void* aArg) {
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    fn_80162610(a, a->sm, msg);
    switch (msg) {
    case 0x1B83833F:
        CrouchBeh* b = a->beh;
        gCrouchStates[b->state].canLeave((Actor*)aArg, b->next);
        gCrouchStates[b->next].enter((Actor*)aArg);
        break;
    }
    return 1;
}

// 0x801F8934: leave callback that only clears the pose bits.
int CrouchLeaveClear(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 4, 0);
    return 0;
}

// 0x801F898C: leave callback (cower).
int CrouchLeaveCower(Actor* a, int next) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->next = next;
    b->flags &= ~4;
    if (b->state == 6) {
        fn_80162610(a, a->sm, 0);
    }
    return 1;
}

// 0x801F89E8: leave callback (default).
int CrouchLeaveDefault(Actor* a, int next) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (next == 8 || next == 9) {
        return 1;
    }
    b->next = next;
    b->flags &= ~4;
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 4, 0);
    return 0;
}

// 0x801F8A6C: current state accessor.
int CrouchGetState(Actor* a) {
    if (a == 0) {
        return 0;
    }
    return a->beh->state;
}

// 0x801F8A88: update that only steps the movement.
int CrouchUpdateAdvance(Actor* a) {
    CrouchBeh* b = a->beh;
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        CrouchAdvance(a);
    }
    return b->state;
}

// 0x801F8AE4: update for the idle state.
int CrouchUpdateIdle(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    fn_80162610(a, a->sm, 0x1B83833F);
    if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0x20EE36, a->handle, 0) == -0x3F413082) {
        fn_80162610(a, a->sm, 0xE6B71BCC);
    } else if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0xF829DB93, a->handle, 0) == -0x3F413082) {
        fn_80162610(a, a->sm, 0x968CBE3D);
    }
    return b->next;
}

// 0x801F8BB4: update for the run state.
int CrouchUpdateRun(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 4;
    }
    b = a->beh;
    CrouchAdvance(a);
    if ((b->flags & 1) != 0) {
        return 1;
    }
    if (HasCondition(a->flags, 9) != 0 && HasCondition(a->flags, 10) == 0 && HasCondition(a->flags, 0xB) == 0) {
        return 8;
    }
    if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 && HasCondition(a->flags, 10) == 0 &&
        b->timer2 <= 0.0f) {
        ConditionSetBit(a->flags, 4, 0);
        fn_801BE5D4(a);
    } else {
        if (MemFlagIsSet(a->flags, 3) == 0) {
            return 5;
        }
        if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0x20EE36, a->handle, 0) == -0x3F413082 ||
            Fn800F7DEC(a->unk8EC, a->unk8F0, 0xF829DB93, a->handle, 0) == -0x3F413082) {
            return 5;
        }
    }
    return b->state;
}

// 0x801F8D34: update for the cower state.
int CrouchUpdateCower(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (HasCondition(a->flags, 9) == 0 || HasCondition(a->flags, 10) != 0 || HasCondition(a->flags, 0xB) != 0) {
        if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 &&
            HasCondition(a->flags, 10) == 0 && b->state != 7) {
            if (b->timer2 <= 0.0f) {
                ConditionSetBit(a->flags, 4, 0);
                if (b->state != 0) {
                    fn_801BE5D4(a);
                }
            }
        }
        CrouchAdvance(a);
        return b->state;
    }
    return 8;
}

// 0x801F8E44: update for the wait states.
int CrouchUpdateWait(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 2;
    }
    b = a->beh;
    CrouchAdvance(a);
    if (HasCondition(a->flags, 9) != 0 && HasCondition(a->flags, 10) == 0 && HasCondition(a->flags, 0xB) == 0) {
        return 8;
    }
    if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 && HasCondition(a->flags, 10) == 0 &&
        b->timer2 <= 0.0f) {
        ConditionSetBit(a->flags, 4, 0);
    } else {
        if ((b->flags & 1) != 0) {
            return 1;
        }
        if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0x20EE36, a->handle, 0) == -0x3F413082 ||
            Fn800F7DEC(a->unk8EC, a->unk8F0, 0xF829DB93, a->handle, 0) == -0x3F413082) {
            return 6;
        }
    }
    if (MemFlagIsSet(a->flags, 3) != 0) {
        return 3;
    }
    return b->state;
}

// 0x801F8FBC: enter the dead state.
int CrouchEnterDead(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 9;
    b->next = 9;
    a->unk26C = 0;
    fn_8008DE4C(a->unkD4, 0, b->anim, 0x18);
    if (HasCondition(a->flags, 10) == 0) {
        ConditionSetBit(a->flags, 10, 1);
        ActorPlayAnim(a->handle, 0xDC04E3D5, a->handle);
    }
    return 1;
}

// 0x801F9058: enter the hit-reaction state.
int CrouchEnterHit(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 8;
    b->next = 9;
    a->unk26C = 0;
    b->timer = 0.0f;
    ConditionSetBit(a->flags, 0, 1);
    ConditionSetBit(a->flags, 9, 1);
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        if ((b->flags & 8) == 0) {
            CrouchPlayAnim(a, 0);
        } else {
            CrouchPlayAnim(a, 1);
        }
    }
    return 1;
}

// 0x801F9388: enter the stagger state.
int CrouchEnterStagger(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->next = b->state;
    b->state = 7;
    b->timer2 = 3000.0f;
    a->unk26C = 0;
    ConditionSetBit(a->flags, 0, 1);
    ConditionSetBit(a->flags, 4, 1);
    CrouchPlayAnim(a, 0);
    return 1;
}

// 0x801F9550: enter the cower state.
bool CrouchEnterCower(Actor* a) {
    if (a == 0) {
        return false;
    }
    CrouchBeh* b = a->beh;
    b->next = b->state;
    b->state = 6;
    a->unk26C = 0;
    fn_80162610(a, a->sm, 3);
    return true;
}

// 0x801F95A8: enter state 5.
int CrouchEnterState5(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 5;
    b->next = 2;
    a->unk26C = 0;
    b->flags &= ~4;
    if ((b->flags & 8) == 0) {
        CrouchPlayAnim(a, 0);
    } else {
        CrouchPlayAnim(a, 1);
    }
    return 1;
}

// 0x801F98A0: enter state 4.
int CrouchEnterState4(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 4;
    b->next = 4;
    a->unk26C = 0;
    b->flags &= ~4;
    if ((b->flags & 8) == 0) {
        CrouchPlayAnim(a, 0);
    } else {
        CrouchPlayAnim(a, 1);
    }
    ConditionSetBit(a->flags, 8, 0);
    return 1;
}

// 0x801F9BA4: enter state 3.
int CrouchEnterState3(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 3;
    b->next = 4;
    a->unk26C = 0;
    b->flags &= ~4;
    b->flags |= 8;
    CrouchPlayAnim(a, 1);
    return 1;
}

// 0x801F9D58: enter state 2.
int CrouchEnterState2(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 2;
    b->next = 2;
    a->unk26C = 0;
    CrouchPlayAnim(a, 0);
    return 1;
}

// 0x801F9EF0: enter state 1.
int CrouchEnterState1(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 1;
    b->next = 2;
    a->unk26C = 0;
    CrouchPlayAnim(a, 0);
    return 1;
}

// 0x801FA08C: enter state 0.
int CrouchEnterState0(Actor* a) {
    CrouchBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 0;
    b->next = 2;
    a->unk26C = 0;
    CrouchPlayAnim(a, 0);
    return 1;
}

// 0x801FA224: per-frame movement/animation step shared by all states.
void CrouchAdvance(Actor* a) {
    CrouchBeh* b = a->beh;
    if (a->pose == 0) {
        return;
    }
    {
        float d[3];
        Mtx34 mInv;
        Mtx34 mRot;
        Mtx34 mBone;
        Mtx34 mPlace;
        Mtx34 mTmp;
        Vec3 e;
        int msgbuf[8];
        fn_800913EC(a->dt, a->unkD4, d);
        AnimApply(a->unkD4, a->pose, ModelAnimate(a->model, (char*)a->pose, 1), a->unkD0);
        {
            int bone1 = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x922BF04E));
            int bone2 = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x21C5E0));
            SplineQuatRotateRamp(a->rot[0], a->pose, bone1, bone2, *(u32*)a->info);
        }
        if (HasCondition(a->flags, 0xD) == 0 && HasCondition(a->flags, 0xC) == 0) {
            if ((b->flags & 4) == 0) {
                float lim = a->info->unk08;
                float r = a->rot[0];
                float lo = -lim;
                if (lo <= r) {
                    lo = r;
                    if (lim < r) {
                        lo = lim;
                    }
                }
                a->rot[0] = lo;
                if (HasCondition(a->flags, 0) == 0) {
                    float spd;
                    float side;
                    float step;
                    if (-999999.0f != b->ground) {
                        a->p84[2] = b->ground + a->pose->pos[2];
                    }
                    a->pos[2] = (int)a->p84[2];
                    a->pose->pos[0] = 0.0f;
                    a->pose->pos[1] = 0.0f;
                    a->pose->pos[2] = 0.0f;
                    spd = a->speed;
                    side = a->unk27C;
                    step = a->info->unkC4;
                    if (spd > 1.1920929e-07f) {
                        float t = (step * a->dt) / 1000.0f;
                        if (t < spd) {
                            spd = t;
                        }
                        a->rot[2] = a->rot[2] + spd;
                    } else if (spd < -1.1920929e-07f) {
                        float t = -((step * a->dt) / 1000.0f);
                        if (spd < t) {
                            spd = t;
                        }
                        a->rot[2] = a->rot[2] + spd;
                    }
                    if (side > 1.1920929e-07f) {
                        float t = (step * a->dt) / 1000.0f;
                        if (t < side) {
                            side = t;
                        }
                        a->rot[0] = a->rot[0] + side;
                    } else if (side < -1.1920929e-07f) {
                        float t = -((step * a->dt) / 1000.0f);
                        if (side < t) {
                            side = t;
                        }
                        a->rot[0] = a->rot[0] + side;
                    }
                    EulerNormalize((Vec3*)a->rot, (Vec3*)a->rot);
                    Vec3Set(&e, a->rot[2], 0.0f, 0.0f);
                    EulerNormalize(&e, &e);
                    MtxSetEuler(&mBone, &e);
                    PlacementToMatrix(a, &mBone);
                    ActorGetMatrix(&mInv, (int)a);
                    fn_800A0168(&mInv, &mInv);
                    d[1] = 0.0f;
                    d[2] = 0.0f;
                    fn_800A0030(d, &mInv, d);
                    ModelSetMatrix(a->model, &mBone, a->pose);
                } else {
                    if (-999999.0f != b->ground) {
                        a->p84[2] = b->ground + a->pose->pos[2];
                    }
                    a->pos[2] = (int)a->p84[2];
                    a->pose->pos[0] = 0.0f;
                    a->pose->pos[1] = 0.0f;
                    a->pose->pos[2] = 0.0f;
                    ActorGetMatrix(&mInv, (int)a);
                    fn_800A0168(&mInv, &mInv);
                    fn_800A0030(d, &mInv, d);
                    if (a->dt <= 0.0f) {
                        a->vel[0] = 0.0f;
                        a->vel[1] = 0.0f;
                        a->vel[2] = 0.0f;
                    } else {
                        float inv;
                        a->vel[0] = d[0];
                        a->vel[1] = d[1];
                        a->vel[2] = d[2];
                        a->vel[2] = 0.0f;
                        inv = 1000.0f / a->dt;
                        a->vel[0] = a->vel[0] * inv;
                        a->vel[1] = a->vel[1] * inv;
                        a->vel[2] = a->vel[2] * inv;
                    }
                    Vec3Set(&e, a->rot[2], 0.0f, 0.0f);
                    EulerNormalize(&e, &e);
                    MtxSetEuler(&mBone, &e);
                    PlacementToMatrix(a, &mBone);
                    ModelSetMatrix(a->model, &mBone, a->pose);
                }
            } else {
                float lim = a->info->unk08;
                float r = a->rot[0];
                float lo = -lim;
                if (lo <= r) {
                    lo = r;
                    if (lim < r) {
                        lo = lim;
                    }
                }
                a->rot[0] = lo;
                if (a->unk608 == -1 || SendMsg(a->unk608, 0x400, msgbuf) == 0) {
                    ActorGetMatrix(&mPlace, (int)a);
                } else {
                    ActorGetMatrix(&mPlace, msgbuf[0]);
                }
                fn_800A0168(&mInv, &mPlace);
                fn_800A0030(d, &mInv, a->pose->pos);
                a->p84[0] = mPlace.m[0][3] + d[0];
                a->p84[1] = mPlace.m[1][3] + d[1];
                a->p84[2] = mPlace.m[2][3] + d[2];
                if (-999999.0f != b->ground) {
                    a->p84[2] = b->ground + a->pose->pos[2];
                }
                a->pos[0] = (int)a->p84[0];
                a->pos[1] = (int)a->p84[1];
                a->pos[2] = (int)a->p84[2];
                BoneGetMatrix(&mBone, a->pose);
                fn_8009FC6C(&mBone, &mBone, &mPlace);
                MtxGetEuler((Vec3*)a->rot, &mBone);
                a->rot[2] = a->rot[2] - 90.0f;
                EulerNormalize((Vec3*)a->rot, (Vec3*)a->rot);
                MtxSetEuler(&mRot, (Vec3*)a->rot);
                PlacementToMatrix(a, &mRot);
                a->pose->pos[0] = 0.0f;
                a->pose->pos[1] = 0.0f;
                a->pose->pos[2] = 0.0f;
                ModelSetMatrix(a->model, &mBone, a->pose);
            }
        } else if (HasCondition(a->flags, 0xC) == 0) {
            fn_800913EC(a->dt, a->unkD4, d);
            if (-999999.0f != b->ground) {
                a->p84[2] = b->ground + a->pose->pos[2];
                a->pose->pos[2] = 0.0f;
            }
            a->pos[2] = (int)a->p84[2];
            ActorGetMatrix(&mInv, (int)a);
            fn_800A0168(&mInv, &mInv);
            fn_800A0030(d, &mInv, d);
            if (a->dt <= 0.0f) {
                a->vel[0] = 0.0f;
                a->vel[1] = 0.0f;
                a->vel[2] = 0.0f;
            } else {
                float inv;
                a->vel[0] = d[0];
                a->vel[1] = d[1];
                a->vel[2] = d[2];
                a->vel[2] = 0.0f;
                inv = 1000.0f / a->dt;
                a->vel[0] = a->vel[0] * inv;
                a->vel[1] = a->vel[1] * inv;
                a->vel[2] = a->vel[2] * inv;
            }
            Vec3Set(&e, a->rot[2], 0.0f, 0.0f);
            EulerNormalize(&e, &e);
            MtxSetEuler(&mBone, &e);
            PlacementToMatrix(a, &mBone);
            ModelSetMatrix(a->model, &mBone, a->pose);
        } else {
            if (fn_8008EA9C(a->unkD4, 0) != 0) {
                if (HasCondition(a->flags, 0xC) == 0) {
                    Vec3Set(&e, a->rot[2], 0.0f, 0.0f);
                    EulerNormalize(&e, &e);
                    MtxSetEuler(&mBone, &e);
                    PlacementToMatrix(a, &mBone);
                } else {
                    BoneGetMatrix(&mBone, a->pose);
                    MtxGetEuler((Vec3*)a->rot, &mBone);
                    PlacementToMatrix(a, &mBone);
                    a->p84[0] = a->pose->pos[0];
                    a->p84[1] = a->pose->pos[1];
                    a->p84[2] = a->pose->pos[2];
                    a->pos[0] = (int)a->pose->pos[0];
                    a->pos[1] = (int)a->pose->pos[1];
                    a->pos[2] = (int)a->pose->pos[2];
                }
            }
            ModelSetMatrix(a->model, 0, a->pose);
        }
    }
}

extern int lbl_804D3364;     // sCrouchFlag
extern int lbl_804D3350;  // sCrouchTexture
extern int lbl_804D3354;     // sCrouchMode
extern int lbl_804D52B8;     // sCrouchAngA
extern int lbl_804D52BC;     // sCrouchAngB
extern int lbl_804D52C0;     // sCrouchAngC
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
extern "C" {
float fn_801FC08C(Actor* a, int tex);
float fn_800A1394(float deg);
float fn_800A1418(float deg);
PlaceF* fn_800C6448(void);
int fn_802A1D04(void);
void fn_8004320C(PlaceF* src, Mtx34* dst);
void fn_80009324(Mtx34* view, int mode);
int fn_80010448(int tex, int mode);
void fn_80010330(int tex, int mode);
void fn_800F1138(int a, float* v, void (*cb)(Actor*));
void fn_8000F874(void);
}
void CrouchDrawA(Actor* a);
void CrouchDrawB(Actor* a);
void CrouchDrawC(Actor* a);
void CrouchDrawD(Actor* a);

// 0x801FAD18: spawn the effect of the given kind at the actor position.
void CrouchSpawnFx(Actor* a, int kind) {
    float v[3];
    v[0] = (float)a->pos[0];
    v[1] = (float)a->pos[1];
    v[2] = (float)a->pos[2];
    switch (kind) {
    case 1:
        fn_800F1138(lbl_804D3354, v, CrouchDrawA);
        break;
    case 2:
        fn_800F1138(lbl_804D3354, v, CrouchDrawB);
        break;
    case 3:
        fn_800F1138(lbl_804D3354, v, CrouchDrawC);
        break;
    default:
        fn_800F1138(lbl_804D3354, v, CrouchDrawD);
        break;
    }
}

// 0x801FAE14: set the effect mode flag.
void CrouchSetFlag(int v) { lbl_804D3364 = v; }

// 0x801FAE1C: empty.
void CrouchNop(void) {}

// 0x801FAE20: advance the three effect phase counters.
void CrouchAdvancePhases(float dt) {
    float rate = 1.75f;
    float f = dt * rate;
    lbl_804D52B8 = lbl_804D52B8 + (int)f;
    lbl_804D52BC = lbl_804D52BC + (int)(0.9f * f);
    lbl_804D52C0 = lbl_804D52C0 + (int)(0.8f * f);
}

// 0x801FAE8C: load the effect texture.
void CrouchInit(void) {
    lbl_804D3350 = AssetFind(0xF2E2BEB8, 0xFA52DE75);
    if (lbl_804D3350 != -1) {
        fn_8000F874();
        lbl_804D3354 = 3;
    }
}

// 0x801FAED4: reset the phase counters.
void CrouchResetPhases(void) {
    lbl_804D52B8 = 0;
    lbl_804D52BC = 0;
    lbl_804D52C0 = 0;
}

struct DrawColors {
    u8 c[3];
    u8 pad03[0x20 - 3];
};
extern DrawColors lbl_803B9DD8;      // first colour set
extern DrawColors lbl_803B9DF8;      // second colour set
extern DrawColors lbl_803B9E18;      // third colour set
extern u8 lbl_804D52C8;              // base colour A (r, g, b)
extern u8 lbl_804D52C9;
extern u8 lbl_804D52CA;
extern u8 lbl_804D52CB;              // base colour B (r, g, b)
extern u8 lbl_804D52CC;
extern u8 lbl_804D52CD;
int HandleToPlayer(int handle);
int PlayerTeam(int player);
extern "C" {
void fn_801FB320(Actor* a, GXColor* colors);
float* fn_800FD3FC(int team);        // the team's colour (r, g, b in 0..1)
}

extern GXColor lbl_803B9E38[8];      // colours of effect kind 1
extern int lbl_804D335C;             // fade-in length
extern GXColor lbl_804D52C4;         // the team's colour in bytes
extern float lbl_804D52D0;           // effect half width x
extern float lbl_804D52D4;           // effect half width y
extern float lbl_804D52D8;           // effect height
extern float lbl_804D52DC;           // effect centre x
extern float lbl_804D52E0;           // effect centre y
extern float lbl_804D52E4;           // effect centre z

// Fades a colour from mid grey (s = 0) to `c` (s = 1); the alpha is not set. The effect draws repeat this block
// once per strip, each time with the 4-byte copy of the returned colour.
inline GXColor CrouchTint(GXColor c, float s) {
    GXColor t;
    t.r = (u8)(c.r * s + 128.0f * (1.0f - s));
    t.g = (u8)(c.g * s + 128.0f * (1.0f - s));
    t.b = (u8)(c.b * s + 128.0f * (1.0f - s));
    return t;
}

// 0x801FAEE8: the single-ring effect (kind 1), one colour per actor handle.
void CrouchDrawA(Actor* a) {
    float t = fn_801FC08C(a, lbl_804D3350);
    if (-999999.0f != t) {
        float s;
        float phase;
        int i;
        if (lbl_804D3364 == 0) {
            s = 1.0f;
        } else if (t < (float)lbl_804D335C) {
            s = fn_800A1418(90.0f * (t / (float)lbl_804D335C));
        } else {
            s = 0.0f;
        }
        lbl_804D52D0 *= 0.75f;
        lbl_804D52D4 *= 0.75f;
        phase = (float)(((lbl_804D52B8 / 2 + (a->handle << 9)) & 0xFFF) * 0x5A0) / 4095.0f;
        GXColor col = CrouchTint(lbl_803B9E38[a->handle & 7], s);
        GXBegin(GX_LINESTRIP, GX_VTXFMT2, 60);
        for (i = 0; i < 60; i++) {
            float f = (float)(600 - i * 10) / 600.0f;
            float w = fn_800A1394(90.0f * f);
            float lift = w * (s * (192.0f * (w * w)));
            float ang = phase + (float)(i * 10);
            float q = fn_800A1394(90.0f * (f * s));
            q = q * q;
            float x = lbl_804D52D0 * (q * fn_800A1394(ang)) + lbl_804D52DC;
            float y = lbl_804D52D4 * (q * fn_800A1418(ang)) + lbl_804D52E0;
            GXPosition3f32(x, y, 16.0f + lbl_804D52E4 + lift);
            GXColor4u8(col.r, col.g, col.b, (u8)(255.0f * (s * f)));
            GXTexCoord2f32(0.0f, f);
            GXTexCoord2f32(0.0f, 0.0f);
        }
    }
    GfxSetCullMode(GX_CULL_FRONT);
    GXEnableTexOffsets(GX_TEXCOORD0, GX_FALSE, GX_FALSE);
}

// 0x801FB2A8: draw with the third colour set.
void CrouchDrawC(Actor* a) {
    fn_801FB320(a, (GXColor*)lbl_803B9DF8.c);
}

// 0x801FB2D0: draw with the first colour set.
void CrouchDrawB(Actor* a) {
    fn_801FB320(a, (GXColor*)lbl_803B9DD8.c);
}

// 0x801FB2F8: draw with the second colour set.
void CrouchDrawD(Actor* a) {
    fn_801FB320(a, (GXColor*)lbl_803B9E18.c);
}

// One strip of the three-strand effect: 20 points, 10 degrees apart, turning up or down and fading to 0 along the
// strip. Retail repeats this block six times in fn_801FB320, each with its own copy of the colour.
inline void CrouchDrawStrip(const GXColor& col, float phase, bool down, float s, float grow) {
    GXBegin(GX_LINESTRIP, GX_VTXFMT2, 20);
    for (int i = 0; i < 20; i++) {
        float f = (float)(200 - i * 10) / 200.0f;
        float ang = phase + (float)(down ? -(i * 10) : i * 10);
        float x = lbl_804D52D0 * fn_800A1394(ang) + lbl_804D52DC;
        float y = lbl_804D52D4 * fn_800A1418(ang) + lbl_804D52E0;
        GXPosition3f32(x, y, grow * (lbl_804D52D8 * fn_800A1394(0.75f * ang)) + lbl_804D52E4);
        GXColor4u8(col.r, col.g, col.b, (u8)(255.0f * (s * f)));
        GXTexCoord2f32(0.0f, f);
        GXTexCoord2f32(0.0f, 0.0f);
    }
}

// 0x801FB320: the three-strand effect, in three neighbouring colours of the set or in the team's colour.
void fn_801FB320(Actor* a, GXColor* colors) {
    float grow = fn_801FC08C(a, lbl_804D3350);
    if (-999999.0f != grow) {
        float s;
        int c0;
        int c1;
        int c2;
        float phase;
        if (lbl_804D3364 == 0) {
            s = 1.0f;
        } else if (grow < (float)lbl_804D335C) {
            s = fn_800A1418(90.0f * (grow / (float)lbl_804D335C));
            grow = 0.25f + s;
            if (grow > 1.0f) {
                grow = 1.0f;
            }
        } else {
            grow = s = 0.0f;
        }
        c0 = a->handle & 7;
        c1 = (c0 + 1) & 7;
        c2 = (c1 + 2) & 7;
        if (fn_802A1D04() == 0) {
            phase = 1440.0f * (float)((lbl_804D52B8 + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(colors[c0], grow), phase, false, s, grow);
            phase = -1440.0f * (float)((lbl_804D52BC + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(colors[c1], grow), phase, true, s, grow);
            phase = 1440.0f * (float)((lbl_804D52C0 + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(colors[c2], grow), phase, false, s, grow);
        } else {
            float* rgb = fn_800FD3FC(PlayerTeam(HandleToPlayer(a->handle)));
            lbl_804D52C4.r = (u8)(255.0f * rgb[0]);
            lbl_804D52C4.g = (u8)(255.0f * rgb[1]);
            lbl_804D52C4.b = (u8)(255.0f * rgb[2]);
            phase = 1440.0f * (float)((lbl_804D52B8 + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(lbl_804D52C4, grow), phase, false, s, grow);
            phase = -1440.0f * (float)((lbl_804D52BC + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(lbl_804D52C4, grow), phase, true, s, grow);
            phase = 1440.0f * (float)((lbl_804D52C0 + (a->handle << 9)) & 0xFFF) / 4095.0f;
            CrouchDrawStrip(CrouchTint(lbl_804D52C4, grow), phase, false, s, grow);
        }
    }
    GfxSetCullMode(GX_CULL_FRONT);
    GXEnableTexOffsets(GX_TEXCOORD0, GX_FALSE, GX_FALSE);
}

extern int lbl_804D3358;             // view distance
extern int lbl_804D3360;             // view distance while fn_802A1D04() is set

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches: retail does the length math with ps_rsqrte/ps_res here.
inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// 0x801FC08C: shared set-up of the effect draws. Returns -999999 when the actor is too far from the camera,
// else the value the draws fade with; also derives the effect box from the actor bounds.
float fn_801FC08C(Actor* a, int tex) {
    PlaceF* cam = fn_800C6448();
    Vec3 d;
    float t;
    float fade;
    d.x = (float)a->pos[0] - cam->pos.x;
    d.y = (float)a->pos[1] - cam->pos.y;
    d.z = (float)a->pos[2] - cam->pos.z;
    if (lbl_804D3364 == 0) {
        t = VecNormalizeC(&d, &d) / 6000.0f;
    } else {
        int range = lbl_804D3358;
        if (fn_802A1D04() != 0) {
            range = lbl_804D3360;
        }
        t = VecNormalizeC(&d, &d) / (float)range;
    }
    if (t > 1.0f) {
        return -999999.0f;
    }
    GXSetLineWidth((u8)(96.0f * fn_800A1418(90.0f * t)), GX_TO_ONE);
    if (lbl_804D3364 == 0) {
        fade = 10.0f * (d.x * cam->rot.m[1][0] + d.y * cam->rot.m[1][1] + d.z * cam->rot.m[1][2] - 0.9f);
        if (fade < 0.5f) {
            fade = 0.5f;
        }
    } else {
        fade = 90.0f * (1.0f - (d.x * cam->rot.m[1][0] + d.y * cam->rot.m[1][1] + d.z * cam->rot.m[1][2]));
    }
    lbl_804D52D0 = (float)a->bounds[3] - 0.5f * (float)a->bounds[0];
    lbl_804D52DC = (float)((a->bounds[3] + a->bounds[0]) / 2);
    lbl_804D52D4 = (float)a->bounds[4] - 0.5f * (float)a->bounds[1];
    lbl_804D52E0 = (float)((a->bounds[4] + a->bounds[1]) / 2);
    lbl_804D52D8 = (float)a->bounds[5] - 0.25f * (float)a->bounds[2];
    lbl_804D52E4 = (float)((a->bounds[5] + a->bounds[2]) / 2);
    if (lbl_804D52D8 < 20.0f) {
        lbl_804D52D8 += 128.0f;
        lbl_804D52E4 += 96.0f;
    }
    {
        Mtx34 m;
        Mtx34 view;
        ActorGetMatrix(&m, (int)a);
        fn_8004320C((PlaceF*)&m, &view);
        fn_80009324(&view, 0);
    }
    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    switch (fn_80010448(tex, 1)) {
    case 2:
        fn_80010330(tex, 1);
        break;
    case 0:
    case 8:
        fn_80010448(-3, 1);
        break;
    }
    GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_FALSE);
    GfxSetCullMode(GX_CULL_NONE);
    return fade;
}

// 0x801FC5F4: copy the base colours.
void CrouchLoadColors(void) {
    lbl_804D52C8 = lbl_803B9DD8.c[0];
    lbl_804D52C9 = lbl_803B9DD8.c[1];
    lbl_804D52CA = lbl_803B9DD8.c[2];
    lbl_804D52CB = lbl_803B9DF8.c[0];
    lbl_804D52CC = lbl_803B9DF8.c[1];
    lbl_804D52CD = lbl_803B9DF8.c[2];
}
