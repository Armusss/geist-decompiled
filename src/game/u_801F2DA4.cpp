// u_801F2DA4.cpp: fear behaviour of a possessed/AI actor (0x801F2DA4-0x801F676C).
// An actor with a ten-state machine (idle, run away, cower, corner ...) driven from a state table of
// {anim hash, enter, canLeave, update, handler, name} records.  The message handler answers the
// state-name query, forwards hits to the damage code and stashes one pending 0x1800 message to
// replay when the state machine ends.  Names are descriptive guesses; unmatched against retail so far.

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
void* memcpy(void* dst, const void* src, unsigned long n);
int rand(void);
int SendMsg(int to, int msg, void* data);
}

struct FearBeh;

// Root bone of a pose.
struct Pose {
    Quat rot;               // 0x00
    Vec3 pos;               // 0x10
};

struct ActorInfo {
    char pad0[8];
    float unk08;            // 0x08
    char pad0C[0xC4 - 0x0C];
    float turnSpeed;        // 0xC4 degrees per second
    char padC8[0x160 - 0xC8];
    u32 animSetB;           // 0x160
    u32 animSetA;           // 0x164
};

// Actor (only the fields used here).
struct Actor {
    Mtx33 orient;           // 0x00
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
    char padF4[0x110 - 0xF4];
    int (*update)(Actor*);  // 0x110
    char pad114[4];         // 0x114
    void* unk118;           // 0x118
    char pad11C[0x134 - 0x11C];
    FearBeh* beh;           // 0x134
    float dt;               // 0x138
    char pad13C[0x220 - 0x13C];
    int unk220;             // 0x220
    char pad224[0x240 - 0x224];
    Vec3 vel;               // 0x240
    Vec3 rot;               // 0x24C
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

// Behaviour block (VAlloc'd, 0x68 bytes).
struct FearBeh {
    u32 animSet;            // 0x00
    u32 hash;               // 0x04
    int state;              // 0x08
    int next;               // 0x0C
    int anim;               // 0x10
    int unk14;              // 0x14
    int unk18;              // 0x18
    float timer;            // 0x1C
    float timer2;           // 0x20
    float unk24;            // 0x24
    PlaceF start;           // 0x28 placement when state 0 began
    float unk58;            // 0x58
    u32 flags;              // 0x5C
    int pendingMsg;         // 0x60
    void* pendingData;      // 0x64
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
int AnimBankGetSetCount(int a, int b, int hash);
int fn_8008E7D0(void);
void fn_8008F4F0(int h, int n, float f);
void fn_80090974(int h, int n, int v, int m, int (*cb)(int, void*), Actor* a, float f);
void fn_8008F4E8(int h, int n);
void fn_8008F378(int h);
void fn_8008F4EC(int h, int n);
void fn_8008F230(int h, int a, int b, float f);
void fn_800BBCA8(Actor* a);
}
extern void ActorGetMatrix(Mtx34* m, Actor* actor);
extern void MtxSetEuler(Mtx34* m, Vec3* e);
extern void MtxGetEuler(Vec3* e, Mtx34* m);
extern void PlacementToMatrix(Mtx34* m, PlaceF* place);
extern void ModelSetMatrix(int model, Mtx34* m, char* pose);
extern void BoneGetMatrix(Mtx34* m, void* p);
extern void BoneSetMatrix(void* quat, Mtx34* m);
extern void LinkInfoInit(void* m);
extern void EulerNormalize(Vec3* dst, Vec3* src);
extern void Vec3Set(Vec3* v, float x, float y, float z);
extern int FollowGetTargetPos(void* flags, Vec3* out);
extern int ModelAnimate(int model, char* anim, int n);
extern int ModelFindBone(int model, int id);
extern void AnimApply(int h, char* pose, int anim, int d);
extern "C" {
void fn_800913EC(int set, Vec3* out, float t);
void fn_801BE4B8(Actor* a);
void fn_800A0168(Mtx34* dst, Mtx34* src);
void fn_800A0030(Vec3* dst, Mtx34* m, Vec3* src);
void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
void fn_800CA1B0(Actor* a, int base, int tip, PlaceF* root, Vec3* target);
void PSQUATMultiply(const Quat* p, const Quat* q, Quat* pq);
void C_QUATSlerp(const Quat* p, const Quat* q, Quat* r, float t);
}
struct Bone;
extern void BoneWorldMatrix(Mtx34* out, Bone* bone, float* pos);
extern void ActorPlayAnim(int h, u32 hash, int h2);
extern int SendMsgOut(int to, int msg, void* data);
extern int lbl_804D3338;      // sFearUnk
extern int lbl_804D333C;     // sFearBone

int FearUpdate(Actor* a);
int FearSmHandlerA(int msg, void* p);
int FearSmHandlerB(int msg, void* p);
int FearLeaveClear(Actor* a);
int FearLeaveCower(Actor* a, int next);
int FearLeaveDefault(Actor* a, int next);
int FearGetState(Actor* a);
int FearUpdateAdvance(Actor* a);
int FearUpdateIdle(Actor* a);
int FearUpdateRun(Actor* a);
int FearUpdateCower(Actor* a);
int FearUpdateWait(Actor* a);
int FearEnterDead(Actor* a);
int FearEnterHit(Actor* a);
int FearEnterStagger(Actor* a);
int FearEnterCower(Actor* a);
int FearEnterState6(Actor* a);
int FearEnterState5(Actor* a);
int FearEnterState4(Actor* a);
int FearEnterState3(Actor* a);
int FearEnterState2(Actor* a);
int FearEnterState1(Actor* a);
int FearEnterState0(Actor* a);

// The states (0x803b9b30).
static StateDef gFearStates[11] = {
    { 0x3333CFE5, FearEnterState0, FearLeaveDefault, FearUpdateCower, FearSmHandlerB, "" },
    { 0xA933A480, FearEnterState1, FearLeaveDefault, FearUpdateCower, FearSmHandlerA, "" },
    { 0x3333CFE5, FearEnterState2, FearLeaveCower, FearUpdateWait, FearSmHandlerB, "" },
    { 0x0025695B, FearEnterState3, FearLeaveCower, FearUpdateWait, FearSmHandlerB, "" },
    { 0x73133600, FearEnterState4, FearLeaveDefault, FearUpdateCower, FearSmHandlerB, "" },
    { 0x04B38BFF, FearEnterState5, FearLeaveCower, FearUpdateRun, FearSmHandlerB, "" },
    { 0xEF53A1B3, FearEnterState6, FearLeaveDefault, FearUpdateCower, FearSmHandlerB, "" },
    { 0x8FDD7599, FearEnterCower, FearLeaveCower, FearUpdateIdle, FearSmHandlerB, "" },
    { 0x806E6EB5, FearEnterStagger, FearLeaveDefault, FearUpdateCower, FearSmHandlerB, "" },
    { 0x03DE9A54, FearEnterHit, FearLeaveCower, FearUpdateAdvance, FearSmHandlerB, "" },
    { 0x001FF464, FearEnterDead, (LeaveFn)FearLeaveClear, FearGetState, 0, "" },
};

void FearAdvance(Actor* a);

// Start an animation of the current state's set and blend to it.
inline void FearPlayAnim(Actor* a, int variant, int mode) {
    FearBeh* b;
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
    if (variant < 0) {
        int count = AnimBankGetSetCount(b->hash, b->animSet, gFearStates[b->state].hash);
        variant = rand();
        variant = variant - (variant / count) * count;
    }
    anim = fn_800A1BC8(b->hash, b->animSet, gFearStates[b->state].hash, variant, 0);
    if (fn_8008E7D0() != 0) {
        ConditionSetBit(a->flags, 0x1C, 0);
        fn_80090974(a->unkD4, 0, anim, mode, gFearStates[b->state].handler, a, 1.0f);
        if (HasCondition(a->flags, 0xE) != 0 || b->anim == anim) {
            fn_8008F230(a->unkD4, 0, 0, 0.0f);
            ConditionSetBit(a->flags, 0xE, 0);
        } else if (b->state == 0) {
            fn_8008F230(a->unkD4, 0, 1, 350.0f);
        } else {
            fn_8008F230(a->unkD4, 0, 1, 150.0f);
        }
        b->anim = anim;
    }
}

inline int RandBit(void) {
    return rand() % 2;
}

// Asks `source` for its kind (message 0x41E, hash 0x273A5D). An inline: retail gives the query the lowest stack
// slot and repeats the destructor's null check, as in u_801C02FC.
static inline int FearQueryKind(int source, u32* kind) {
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
static inline void FearStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Message 0xC14: a keyed event of the actor.
static inline int FearEvent(ActorMsg* m) {
    Actor* a = m->actor;
    FearBeh* b = a->beh;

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
static inline int FearStash(ActorMsg* m) {
    FearBeh* b = m->actor->beh;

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
static inline int FearHit(HitMsg* m) {
    Actor* a = m->actor;

    if (fn_800C5210(OwnerId((Owner*)a), 0x407, m) != 0) {
        return 1;
    }
    // Hits from actors of the same kind are ignored.
    if (a->unk908 != 0 && m->from != a->handle) {
        u32 kind;

        if (FearQueryKind(m->from, &kind) != 0 && kind == a->unk908) {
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
    if (lbl_804D333C == ModelBoneName(a->model, m->bone) && MemFlagIsSet(a->flags, 0x22) == 0) {
        m->damage *= 3.0f;
    }
    return 0;
}

// 0x801F2DA4: actor message handler.
int FearMsg(int msg, void* p) {
    switch (msg) {
    case 0:
        return fn_800CBAA0(p, 0, 0);
    case 10:
        return fn_800CBAA0(p, 0, 1);
    case 0x7300:
        return fn_800CBAA0(p, 1, 0);
    case 0x41E: {
        Msg41E* query = (Msg41E*)p;
        FearBeh* b = query->actor->beh;

        switch (query->cmd) {
        case 0xAD8576FA:
            FearStateName(&query->result, gFearStates[b->state].name);
            return 0;
        }
        return 0;
    }
    case 0xC14:
        return FearEvent((ActorMsg*)p);
    case 0x1800:
        return FearStash((ActorMsg*)p);
    case 0x407:
        return FearHit((HitMsg*)p);
    }
    return 0;
}

// 0x801F3184: per-frame update.
int FearUpdate(Actor* a) {
    FearBeh* b;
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
         HasCondition(a->flags, 10) == 0 && b->state != 9 && b->state != 10)) {
        gFearStates[b->state].enter(a);
    }
    if (a->unk220 == 4) {
        FearAdvance(a);
        next = b->state;
    } else {
        next = gFearStates[b->state].update(a);
    }
    if (next != b->state) {
        if (gFearStates[b->state].canLeave(a, next) != 0) {
            gFearStates[next].enter(a);
        }
    }
    if ((b->flags & 2) != 0) {
        int msg = b->pendingMsg;
        void* data = b->pendingData;
        b->pendingMsg = -1;
        b->pendingData = 0;
        a->unk2B0 = 0.0f;
        a->unk258 = 0.0f;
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

// 0x801F33FC: destroy.
void FearDestroy(Actor* a) {
    FearBeh* b = a->beh;
    AnimBankUnref(b->hash, b->animSet);
    a->update = 0;
    if (b->pendingMsg != -1) {
        b->pendingMsg = -1;
        VFree(b->pendingData);
    }
    VFree(a->beh);
    a->beh = 0;
}

// 0x801F3470: create (animation set from the actor info, variant A).
void FearCreateA(int unused, Actor* a) {
    FearBeh* b;
    if (a != 0) {
        a->update = FearUpdate;
        a->unk118 = fn_800CDD10;
        b = (FearBeh*)VAlloc(0x68);
        if (b == 0) {
            a->beh = 0;
        } else {
            u32 h = 0;
            const char* name = "FearAI_AnimWayCorner";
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
            a->unk918 = -999999.0f;
            b->unk58 = fn_800CC2D0(a, 1, &b->unk14, &b->unk18);
            lbl_804D3338 = AssetFind(0xF2E2BEB8, 0x154CDE5C);
            lbl_804D333C = AssetFind(0xF1754BF2, 0x21C5E0);
            fn_80090634(a->unkD4, 0, 0, 0);
            ConditionSetBit(a->flags, 0x1C, 1);
            ConditionSetBit(a->flags, 1, 1);
        }
    }
    b = a->beh;
    if (a != 0 && b != 0) {
        b->animSet = a->info->animSetA;
        AnimBankActivate(b->hash, b->animSet);
    }
}

// 0x801F3678: create (variant B).
void FearCreateB(int unused, Actor* a) {
    FearBeh* b;
    if (a != 0) {
        a->update = FearUpdate;
        a->unk118 = fn_800CDD10;
        b = (FearBeh*)VAlloc(0x68);
        if (b == 0) {
            a->beh = 0;
        } else {
            u32 h = 0;
            const char* name = "FearAI_AnimWayCorner";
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
            a->unk918 = -999999.0f;
            b->unk58 = fn_800CC2D0(a, 1, &b->unk14, &b->unk18);
            lbl_804D3338 = AssetFind(0xF2E2BEB8, 0x154CDE5C);
            lbl_804D333C = AssetFind(0xF1754BF2, 0x21C5E0);
            fn_80090634(a->unkD4, 0, 0, 0);
            ConditionSetBit(a->flags, 0x1C, 1);
            ConditionSetBit(a->flags, 1, 1);
        }
    }
    b = a->beh;
    if (a != 0 && b != 0) {
        b->animSet = a->info->animSetB;
        AnimBankActivate(b->hash, b->animSet);
    }
}

// 0x801F3880: state-machine handler A (arms the finish flag on the end-of-state message).
int FearSmHandlerA(int msg, void* aArg) {
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    fn_80162610(a, a->sm, msg);
    switch (msg) {
    case 0x1B83833F:
        a->beh->flags |= 2;
        a->unk5E4 = 0.0f;
        break;
    }
    return 1;
}

// 0x801F3904: state-machine handler B (switches state on the end-of-state message).
int FearSmHandlerB(int msg, void* aArg) {
    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    fn_80162610(a, a->sm, msg);
    switch (msg) {
    case 0x1B83833F:
        FearBeh* b = a->beh;
        gFearStates[b->state].canLeave((Actor*)aArg, b->next);
        gFearStates[b->next].enter((Actor*)aArg);
        break;
    }
    return 1;
}

// 0x801F39C8: leave callback that only clears the pose bits.
int FearLeaveClear(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 4, 0);
    return 0;
}

// 0x801F3A20: leave callback (cower).
int FearLeaveCower(Actor* a, int next) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->next = next;
    b->flags &= ~4;
    if (b->state == 7) {
        fn_80162610(a, a->sm, 0);
    }
    return 1;
}

// 0x801F3A7C: leave callback (default).
int FearLeaveDefault(Actor* a, int next) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (next == 9 || next == 10) {
        return 1;
    }
    b->next = next;
    b->flags &= ~4;
    ConditionSetBit(a->flags, 0, 0);
    ConditionSetBit(a->flags, 4, 0);
    return 0;
}

// 0x801F3B00: current state accessor.
int FearGetState(Actor* a) {
    if (a == 0) {
        return 0;
    }
    return a->beh->state;
}

// 0x801F3B1C: update that only steps the movement.
int FearUpdateAdvance(Actor* a) {
    FearBeh* b = a->beh;
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        FearAdvance(a);
    }
    return b->state;
}

// 0x801F3B78: update for the idle state (checks whether a message is queued).
int FearUpdateIdle(Actor* a) {
    FearBeh* b;
    int r;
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

// 0x801F3C48: update for the run states.
int FearUpdateRun(Actor* a) {
    FearBeh* b;
    int next;
    if (a == 0) {
        return 5;
    }
    b = a->beh;
    FearAdvance(a);
    if ((b->flags & 1) != 0 && (b->flags & 8) == 0) {
        b->flags |= 2;
    }
    if (HasCondition(a->flags, 9) != 0 && HasCondition(a->flags, 10) == 0 && HasCondition(a->flags, 0xB) == 0) {
        next = 9;
    } else {
        if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 &&
            HasCondition(a->flags, 10) == 0) {
            if (b->timer2 <= 0.0f) {
                ConditionSetBit(a->flags, 4, 0);
                fn_801BE5D4(a);
            }
        }
        if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0x20EE36, a->handle, 0) == -0x3F413082 ||
            Fn800F7DEC(a->unk8EC, a->unk8F0, 0xF829DB93, a->handle, 0) == -0x3F413082) {
            next = 7;
        } else if (MemFlagIsSet(a->flags, 3) == 0) {
            next = 6;
        } else {
            next = b->state;
        }
    }
    return next;
}

// 0x801F3DCC: update for the cower state.
int FearUpdateCower(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (HasCondition(a->flags, 9) == 0 || HasCondition(a->flags, 10) != 0 || HasCondition(a->flags, 0xB) != 0) {
        if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 &&
            HasCondition(a->flags, 10) == 0 && b->state != 8) {
            if (b->timer2 <= 0.0f) {
                ConditionSetBit(a->flags, 4, 0);
                fn_801BE5D4(a);
            }
        }
        FearAdvance(a);
        return b->state;
    }
    return 9;
}

// 0x801F3ED0: update for the idle states.
int FearUpdateWait(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 2;
    }
    b = a->beh;
    FearAdvance(a);
    if (HasCondition(a->flags, 9) == 0 || HasCondition(a->flags, 10) != 0 || HasCondition(a->flags, 0xB) != 0) {
        if (HasCondition(a->flags, 4) != 0 && HasCondition(a->flags, 9) == 0 &&
            HasCondition(a->flags, 10) == 0 && b->timer2 <= 0.0f) {
            ConditionSetBit(a->flags, 4, 0);
            fn_801BE5D4(a);
        }
        if (Fn800F7DEC(a->unk8EC, a->unk8F0, 0x20EE36, a->handle, 0) != -0x3F413082 &&
            Fn800F7DEC(a->unk8EC, a->unk8F0, 0xF829DB93, a->handle, 0) != -0x3F413082) {
            if ((b->flags & 1) != 0) {
                return 1;
            }
            if (b->state != 3) {
                if (HasCondition(a->flags, 0x1A) == 0) {
                    b->timer -= a->dt;
                    if (b->timer <= 0.0f) {
                        return 3;
                    }
                }
                if (MemFlagIsSet(a->flags, 3) != 0) {
                    return 4;
                }
            }
            return b->state;
        }
        return 7;
    }
    return 9;
}

// 0x801F4098: enter the dead state.
int FearEnterDead(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 10;
    b->next = 10;
    a->unk26C = 0;
    fn_8008DE4C(a->unkD4, 0, b->anim, 0x18);
    if (HasCondition(a->flags, 10) == 0) {
        ConditionSetBit(a->flags, 10, 1);
        ActorPlayAnim(a->handle, 0xDC04E3D5, a->handle);
    }
    return 1;
}

// 0x801F4134: enter the hit-reaction state.
int FearEnterHit(Actor* a) {
    FearBeh* b;
    int prev;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    prev = b->state;
    b->state = 9;
    b->next = 10;
    a->unk26C = 0;
    b->timer = 0.0f;
    ConditionSetBit(a->flags, 9, 1);
    if (a->unk5F0 == 0 || fn_80212730(a->handle) != -1) {
        b->flags |= 4;
        if (prev - 4U < 2 || prev == 6) {
            if ((b->flags & 8) == 0) {
                FearPlayAnim(a, 2, 9);
            } else {
                FearPlayAnim(a, 3, 9);
            }
        } else {
            FearPlayAnim(a, RandBit(), 9);
        }
    }
    return 1;
}

// 0x801F4674: enter the stagger state.
int FearEnterStagger(Actor* a) {
    FearBeh* b;
    int prev;
    int variant;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    prev = b->state;
    if (prev == 4 || prev == 5 || prev == 6) {
        if ((b->flags & 8) == 0) {
            variant = 2;
        } else {
            variant = 3;
        }
    } else {
        variant = RandBit();
    }
    b->next = b->state;
    b->state = 8;
    b->timer2 = 3000.0f;
    a->unk26C = 0;
    ConditionSetBit(a->flags, 4, 1);
    b->flags |= 4;
    FearPlayAnim(a, variant, 9);
    return 1;
}

// 0x801F48E4: enter the cower state.
int FearEnterCower(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (b->state != 7) {
        b->next = b->state;
    }
    b->state = 7;
    a->unk26C = 0;
    fn_80162610(a, a->sm, 3);
    return 1;
}

// 0x801F4944: enter state 6.
int FearEnterState6(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 6;
    b->next = 2;
    a->unk26C = 0;
    b->flags |= 4;
    if ((b->flags & 8) == 0) {
        FearPlayAnim(a, 0, 9);
    } else {
        FearPlayAnim(a, 1, 9);
    }
    return 1;
}

// 0x801F4C84: enter state 5.
int FearEnterState5(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 5;
    b->next = 5;
    a->unk26C = 0;
    b->flags |= 4;
    if ((b->flags & 8) == 0) {
        FearPlayAnim(a, 0, 9);
    } else {
        FearPlayAnim(a, 1, 9);
    }
    ConditionSetBit(a->flags, 8, 0);
    return 1;
}

// 0x801F4FD0: enter state 4.
int FearEnterState4(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 4;
    b->next = 5;
    a->unk26C = 0;
    b->flags |= 4;
    b->flags &= ~8;
    FearPlayAnim(a, 0, 9);
    return 1;
}

// 0x801F51A8: enter state 3.
int FearEnterState3(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 3;
    b->next = 2;
    a->unk26C = 0;
    b->timer = 3000.0f * ((float)rand() / 32767.0f) + 2000.0f;
    b->flags |= 4;
    FearPlayAnim(a, 0, 9);
    return 1;
}

// 0x801F53B0: enter state 2.
int FearEnterState2(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 2;
    b->next = 2;
    a->unk26C = 0;
    b->flags |= 4;
    FearPlayAnim(a, 0, 9);
    return 1;
}

// 0x801F5578: enter state 1.
int FearEnterState1(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 1;
    b->next = 2;
    a->unk26C = 0;
    b->flags |= 4;
    FearPlayAnim(a, 0, 0x18);
    return 1;
}

// 0x801F5744: enter state 0.
int FearEnterState0(Actor* a) {
    FearBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    b->state = 0;
    b->next = 2;
    a->unk26C = 0;
    b->flags |= 4;
    b->unk24 = 0.0f;
    if (a->unk608 != -1) {
        Msg400 info;
        if (SendMsg(a->unk608, 0x400, &info) != 0) {
            Mtx34 m;
            ActorGetMatrix(&m, info.actor);
            BoneWorldMatrix((Mtx34*)&b->start, (Bone*)a->pose, &a->pose->pos.x);
        }
    }
    FearPlayAnim(a, 0, 9);
    return 1;
}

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

// Inline setters: retail loads the target pointer once per vector and shares the zero between them.
inline void SetXyz(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

inline void SetXyzw(Quat* q, float x, float y, float z, float w) {
    q->x = x;
    q->y = y;
    q->z = z;
    q->w = w;
}

// Blocks that retail repeats in FearAdvance (velocity from the animation step twice, heading four times, step added
// to the new placement twice).
static inline void FearStepVelocity(Actor* a, Vec3* step, Mtx34* inv) {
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

static inline void FearFaceHeading(Actor* a, Vec3* heading, PlaceF* place) {
    Vec3Set(heading, a->rot.z, 0.0f, 0.0f);
    EulerNormalize(heading, heading);
    MtxSetEuler((Mtx34*)place, heading);
    place->pos.x = (float)a->pos.x;
    place->pos.y = (float)a->pos.y;
    place->pos.z = (float)a->pos.z;
    PlacementToMatrix((Mtx34*)a, place);
}

static inline void FearAddStep(Actor* a, Vec3* step, Mtx34* inv, PlaceF* place) {
    ActorGetMatrix(inv, a);
    fn_800A0168(inv, inv);
    step->y = 0.0f;
    step->z = 0.0f;
    fn_800A0030(step, inv, step);
    place->pos.x = step->x + place->pos.x;
    place->pos.y = step->y + place->pos.y;
    place->pos.z = step->z + place->pos.z;
}

// 0x801F5954: per-frame movement/animation step shared by all states.
void FearAdvance(Actor* a) {
    FearBeh* b = a->beh;
    PlaceF place;
    Mtx34 inv;
    Vec3 heading;
    Vec3 step;
    int anim;

    if (a->pose == 0) {
        return;
    }
    fn_800913EC(a->unkD4, &step, a->dt);
    anim = ModelAnimate(a->model, (char*)a->pose, 1);
    AnimApply(a->unkD4, (char*)a->pose, anim, a->unkD0);
    fn_801BE4B8(a);
    if (HasCondition(a->flags, 0xD) == 0 && HasCondition(a->flags, 0xC) == 0) {
        if (b->state == 0) {
            // Blend from the starting placement to the one given by the other actor.
            Msg400 info;
            PlaceF parent;
            PlaceF turned;
            Vec3 local;
            Quat from;
            Quat to;
            float t;
            float x, y, z;
            float dx, dy, dz;

            a->rot.x = ClampF(-a->info->unk08, a->rot.x, a->info->unk08);
            if (a->unk608 != -1 && SendMsg(a->unk608, 0x400, &info) != 0) {
                ActorGetMatrix((Mtx34*)&parent, info.actor);
            } else {
                ActorGetMatrix((Mtx34*)&parent, a);
            }
            t = ClampF(0.0f, b->unk24 / 350.0f, 1.0f);
            b->unk24 += a->dt;
            fn_800A0168(&inv, (Mtx34*)&parent);
            x = b->start.pos.x;
            y = b->start.pos.y;
            z = b->start.pos.z;
            fn_800A0030(&local, &inv, &a->pose->pos);
            local.x += parent.pos.x;
            local.y += parent.pos.y;
            local.z += parent.pos.z;
            dx = local.x - x;
            dy = local.y - y;
            dz = local.z - z;
            dx *= t;
            dy *= t;
            dz *= t;
            dx += x;
            dy += y;
            dz += z;
            a->p84.x = dx;
            a->p84.y = dy;
            a->p84.z = dz;
            a->pos.x = (int)a->p84.x;
            a->pos.y = (int)a->p84.y;
            a->pos.z = (int)a->p84.z;
            if (-999999.0f != b->unk58) {
                a->p84.z = b->unk58 + a->pose->pos.z;
            }
            a->pos.x = (int)a->p84.x;
            a->pos.y = (int)a->p84.y;
            a->pos.z = (int)a->p84.z;
            a->pose->pos = a->p84;
            // Unused; the float initializer makes it a guarded (run-time) static, laid out before its guard byte.
            static int sBlend = (int)1.0f;
            BoneSetMatrix(&from, (Mtx34*)&b->start);
            BoneSetMatrix(&to, (Mtx34*)&parent);
            PSQUATMultiply(&a->pose->rot, &to, &to);
            C_QUATSlerp(&from, &to, &a->pose->rot, t);
            BoneGetMatrix((Mtx34*)&place, a->pose);
            MtxGetEuler(&a->rot, (Mtx34*)&place);
            a->rot.z -= 90.0f;
            EulerNormalize(&a->rot, &a->rot);
            MtxSetEuler((Mtx34*)&turned, &a->rot);
            turned.pos.x = (float)a->pos.x;
            turned.pos.y = (float)a->pos.y;
            turned.pos.z = (float)a->pos.z;
            PlacementToMatrix((Mtx34*)a, &turned);
            LinkInfoInit(&place);
        } else if ((b->flags & 4) != 0) {
            // The animation moves the actor: take its placement from the root bone.
            Msg400 info;
            PlaceF parent;
            PlaceF turned;
            Vec3 local;

            a->rot.x = ClampF(-a->info->unk08, a->rot.x, a->info->unk08);
            if (a->unk608 != -1 && SendMsg(a->unk608, 0x400, &info) != 0) {
                ActorGetMatrix((Mtx34*)&parent, info.actor);
            } else {
                ActorGetMatrix((Mtx34*)&parent, a);
            }
            fn_800A0168(&inv, (Mtx34*)&parent);
            fn_800A0030(&local, &inv, &a->pose->pos);
            a->p84.x = parent.pos.x + local.x;
            a->p84.y = parent.pos.y + local.y;
            a->p84.z = parent.pos.z + local.z;
            if (-999999.0f != b->unk58) {
                a->p84.z = b->unk58 + a->pose->pos.z;
            }
            a->pos.x = (int)a->p84.x;
            a->pos.y = (int)a->p84.y;
            a->pos.z = (int)a->p84.z;
            place.pos = a->p84;
            BoneGetMatrix((Mtx34*)&place, a->pose);
            fn_8009FC6C((Mtx34*)&place, (Mtx34*)&place, (Mtx34*)&parent);
            MtxGetEuler(&a->rot, (Mtx34*)&place);
            a->rot.z -= 90.0f;
            EulerNormalize(&a->rot, &a->rot);
            MtxSetEuler((Mtx34*)&turned, &a->rot);
            turned.pos.x = (float)a->pos.x;
            turned.pos.y = (float)a->pos.y;
            turned.pos.z = (float)a->pos.z;
            PlacementToMatrix((Mtx34*)a, &turned);
            SetXyz(&a->pose->pos, 0.0f, 0.0f, 0.0f);
            SetXyzw(&a->pose->rot, 0.0f, 0.0f, 0.0f, 1.0f);
        } else if (HasCondition(a->flags, 0) != 0) {
            // The animation step becomes the velocity.
            a->rot.x = ClampF(-a->info->unk08, a->rot.x, a->info->unk08);
            if (-999999.0f != b->unk58) {
                a->p84.z = b->unk58 + a->pose->pos.z;
            }
            a->pos.z = (int)a->p84.z;
            SetXyz(&a->pose->pos, 0.0f, 0.0f, 0.0f);
            FearStepVelocity(a, &step, &inv);
            FearFaceHeading(a, &heading, &place);
            FearAddStep(a, &step, &inv, &place);
        } else {
            // Turn towards the wanted heading, limited by the turn speed.
            float yaw;
            float pitch;
            float speed;

            a->rot.x = ClampF(-a->info->unk08, a->rot.x, a->info->unk08);
            if (-999999.0f != b->unk58) {
                a->p84.z = b->unk58 + a->pose->pos.z;
            }
            a->pos.z = (int)a->p84.z;
            SetXyz(&a->pose->pos, 0.0f, 0.0f, 0.0f);
            yaw = a->speed;
            pitch = a->unk27C;
            speed = a->info->turnSpeed;
            if (yaw > 1.1920929e-7f) {
                a->rot.z += MinF(speed * a->dt / 1000.0f, yaw);
            } else if (yaw < -1.1920929e-7f) {
                a->rot.z += MaxF(-(speed * a->dt / 1000.0f), yaw);
            }
            if (pitch > 1.1920929e-7f) {
                a->rot.x += MinF(speed * a->dt / 1000.0f, pitch);
            } else if (pitch < -1.1920929e-7f) {
                a->rot.x += MaxF(-(speed * a->dt / 1000.0f), pitch);
            }
            EulerNormalize(&a->rot, &a->rot);
            FearFaceHeading(a, &heading, &place);
            FearAddStep(a, &step, &inv, &place);
        }
        {
            int base = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x8C73DFA9));
            int tip = ModelFindBone(a->model, AssetFind(0xF1754BF2, 0x21C5E0));
            Vec3 target;

            if (MemFlagIsSet(a->flags, 0x16) != 0 && FollowGetTargetPos(a->flags, &target) != 0) {
                fn_800CA1B0(a, base, tip, &place, &target);
            } else {
                fn_800CA1B0(a, base, tip, &place, 0);
            }
            ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->pose);
        }
    } else if (HasCondition(a->flags, 0xC) != 0) {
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
                FearFaceHeading(a, &heading, &place);
            }
        }
        ModelSetMatrix(a->model, 0, (char*)a->pose);
    } else {
        Mtx34 orient;

        if (-999999.0f != b->unk58) {
            a->p84.z = b->unk58 + a->pose->pos.z;
            a->pose->pos.z = 0.0f;
        }
        a->pos.z = (int)a->p84.z;
        FearStepVelocity(a, &step, &orient);
        FearFaceHeading(a, &heading, &place);
        ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->pose);
    }
}
