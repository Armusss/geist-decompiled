// u_802A9824.cpp: companion (ally) AI behaviour of an actor (0x802A9824-0x802AE27C).
// A state machine whose states (idle, follow, pick-up, attack, ...) each have an enter function
// and an update function; the state record lives in the actor's behaviour block (+0x130).  The
// states look for a target (the actor's target-object slot at +0x270), query it through the
// variable messages 0x41E (read) / 0x41D (set) and walk, aim or interact with it.
// Names are descriptive guesses; unmatched against retail so far.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

#define NULL 0

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

struct Actor;

// Controller record at Actor + 0x5EC.
struct OwnerRec {
    u8 pad00[0xBC];
    int controller;         // 0xBC: handle of the controlling actor (-1 when none)
};

// Reply of the 0x400 "get actor info" message.
struct ActorInfoMsg {
    Actor* actor;           // 0x00
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    u32 flags;              // 0x18
    int unk1C;
};

// Damage/strike message (0x407).
struct HitMsg {
    Actor* target;          // 0x00
    Actor* source;          // 0x04
    int handle;             // 0x08
    float force;            // 0x0C
    float scale;            // 0x10
    u32 type;               // 0x14
    int pos[3];             // 0x18
    int pad24[3];
    int delta[3];           // 0x30
    int pad3C[2];
    int z0;                 // 0x44
    int z1;                 // 0x48
    float one;              // 0x4C
    float zero;             // 0x50
};

// Behaviour block of the companion (Actor + 0x130).
struct AllyBeh {
    int state;              // 0x00
    float unk04;            // 0x04
    float timer;            // 0x08
    float unk0C;            // 0x0C
    int unk10;              // 0x10
    int unk14;              // 0x14
    int targetId;           // 0x18
    float unk1C;            // 0x1C
    u32 flags;              // 0x20
    float unk24;            // 0x24: fade in 0..1
    float pos[3];           // 0x28
    float unk34;            // 0x34
    float unk38f;           // 0x38: draw fade timer
    float unk3C;            // 0x3C
    u8 pad40[0x80 - 0x40];
};

// Model tint table returned by SkinBlendTint (0x200 bytes).
struct AllyTint {
    u32 word[0x80];
};

// Skin list of a model (Actor + 0x5F8): 8-byte entries, count in the high bits of +8.
struct AllySkinEntry {
    int id;
    int unk04;
};
struct AllySkin {
    int unk00;
    int unk04;
    u32 count;              // 0x08 (count << 3)
    AllySkinEntry* entries; // 0x0C
};

// The actor the companion rides or follows: placement, attach matrix and eye position.
struct AllySource {
    Placement place;        // 0x00
    u8 pad30[0x1C0 - 0x30];
    Mtx34 mtx;              // 0x1C0
    u8 pad1F0[0x67C - 0x1F0];
    Vec3 pos;               // 0x67C
};

struct Actor {
    u8 pad00[0x24];
    int pos[3];             // 0x24
    void (*func30)(int msg, void* data); // 0x30: the actor's message entry point
    int pad34;
    int handle;             // 0x38
    u8 pad3C[0x4C - 0x3C];
    u32 flags4C;            // 0x4C
    u8 pad50[0x84 - 0x50];
    float fpos[3];          // 0x84
    u8 pad90[0xC4 - 0x90];
    int* info;              // 0xC4: type info (+0x0 name hash, +0x30 number)
    u8 padC8[4];
    int model;              // 0xCC
    int unkD0;              // 0xD0
    u8 padD4[0xE8 - 0xD4];
    int* unkE8;             // 0xE8
    u8 padEC[0x10C - 0xEC];
    void* update;           // 0x10C
    u8 pad110[0x130 - 0x110];
    AllyBeh* beh;           // 0x130
    u8 pad134[4];
    float dt;               // 0x138
    u8 pad13C[0x21C - 0x13C];
    int unk21C;             // 0x21C
    int mode;               // 0x220
    u8 pad224[0x22C - 0x224];
    Actor* other;           // 0x22C
    u8 pad230[0x24C - 0x230];
    Vec3 euler;             // 0x24C
    u8 pad258[0x268 - 0x258];
    int unk268;             // 0x268
    int unk26C;             // 0x26C
    char conds[0x288 - 0x270]; // 0x270
    int anim;               // 0x288
    u8 pad28C[0x5EC - 0x28C];
    OwnerRec* owner;        // 0x5EC
    u8 pad5F0[0x5F8 - 0x5F0];
    struct AllySkin* skin;  // 0x5F8
    u8 pad5FC[0x8FC - 0x5FC];
    float unk8FC;           // 0x8FC
    u8 pad900[4];
    float unk904;           // 0x904
    u8 pad908[0x91C - 0x908];
    float timeScale;        // 0x91C
};

extern "C" int SendMsg(int to, int msg, void* data);

inline int QueryVar(int target, u32 hash, int* out) {
    QueryMsg m;
    int r;
    *(int*)&m.result = 0;
    m.hash = hash;
    m.unk8 = 0;
    r = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return r;
}

inline void SetVar(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

struct AllyState {
    int (*enter)(void* a);          // 0x00
    int (*canLeave)(Actor* a);      // 0x04
    int (*update)(Actor* a);        // 0x08
    const char* name;               // 0x0C
};
extern AllyState gAllyStates[8];    // 0x803C40B8

// Follow-slot helpers (the target object and condition flags at Actor + 0x270).
Actor* FollowGetTargetObj(void* conds);
void FollowSetTargetObj(void* conds, void* obj);
void FollowSetTargetVec(void* conds, Vec3* v);
void RangeResetPending(void* conds);
void ConditionUpdateBit(void* conds, int bit, int on);
void ConditionSetBit(void* conds, int bit, int on);
int HasCondition(void* conds, int bit);
int MemFlagIsSet(void* flags, int bit);
int ActorPlayAnim(int handle, u32 hash, int arg);
void ActorAimOffset2D(void* actor, float* pos, float* a, float* b);
float OwnerValue(void* owner);
float OwnerValue(void* owner, void* other);
void ActorGetMatrix(Mtx34* m, const Actor* actor);
void EulerNormalize(Vec3* dst, Vec3* src);

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
void fn_8029B070(Actor* a, u32 hash);
void fn_800CEEC8(void);
void fn_800CE538(void);
void fn_800C9B68(Actor* a);
void fn_800C9C68(Actor* a);
void fn_800B6CAC(Actor* a, void* fn);
void fn_800B5028(void);
void fn_800CC984(void);
int fn_80117D80(Actor* a);
void fn_800B20B8(Actor* a, int handle);
void fn_800C99E8(float f, Actor* a, int b, int c, int d, int e);
void fn_80162658(Actor* a, void* p);
void fn_8009FB94(void* a, void* b);
void VFree(void* p);
void* VAlloc(int size);

int SendMsg(int to, int msg, void* data);
float fn_802A2080(void);
int fn_800B26B8(Actor* a);
int fn_800BAF40(Actor* a);
int fn_800B8A7C(int a, u32 hash, int b, void* fn, Actor* c);
void fn_800BC56C(Actor* a, Actor* target);
void fn_800BBCA8(Actor* a);
int fn_800B261C(Actor* a, int slot, Actor** out);
int fn_800B22F8(Actor* a, int slot);
void fn_800B1F20(Actor* a, int slot);
int fn_800B2454(Actor* a, int slot);
void fn_800B2418(float f, Actor* a, int slot);
void fn_80116E30(Actor* a);
int fn_8029B3B0(Actor* a, u32 hash);
void fn_8029B218(Actor* a, u32 hash);
extern "C" int fn_801174B0(Actor* a, Actor* target);
int fn_800B912C(int a, u32 hash, int b, int c, void* fn, Actor* d);
void fn_8001EAF8(int* pos, int radius, void* fn, Actor* a, int b);
void fn_801BDC3C(int a, Actor* b);
void fn_800C748C(void);
float sqrtf(float x);
void fn_800A70D0(void);
void fn_800A025C(Vec3* out, Mtx34* m, int col);
void fn_8016D440(float* out, Vec3* v);
void fn_8016D4EC(Vec3* out, float* e);
}
int AssetFind(u32 a, u32 b);
void* ActorGet(int i);
int ActorCount(void);
int AllyTargetFilter(int first, int second, Actor* a);
bool AllyPickFilter(int id, Actor* self);
int AllyNearCallback(void* a, Actor* b);
int AllyStartMove(Actor* a, Actor* target);
int AllyPickState(void* a);
extern "C" {
int sprintf(char* s, const char* fmt, ...);
int rand(void);
void fn_800BB8B8(Actor* a, Vec3* out);
float ActorAimAngleToPos(Actor* a, Vec3* v);
void fn_800C51AC(const char* msg);
void fn_800E1020(Vec3* v);
void fn_800E1098(float f, Vec3* out, Vec3* in);
int fn_800BB218(float f, Actor* a, int b, float* from, Vec3* to, Actor* c, int* x, int* y, int* z);
void fn_800BC5A8(Actor* a, Vec3* v);
int fn_800BF2D0(Vec3* v);
}

extern int lbl_804D38B0;         // gAllyReact0
extern int lbl_804D38B4;         // gAllyReact1
extern float lbl_804D38D4;         // gAllyTime
extern float lbl_804D38DC;         // gAllyNear
extern float lbl_804D38CC;         // gAllyPosZ

float __fabsf(float x);
extern "C" double __frsqrte(double);
extern "C" float __fres(float);
void ActorAim(int* out, const Actor* a, int idx);
void MtxGetEuler(Vec3* dst, const Mtx34* m);
extern float lbl_804D38A0;
extern float lbl_804D38A4;
extern int lbl_804D38A8;
extern int lbl_804D38AC;
extern float lbl_804D26F0;
extern float lbl_804D26F4;

// Square root through the reciprocal estimate, C stand-in for the shared paired-single asm block
// (same copy as in u_8022A180): the asm one is only allowed in a unit that fully matches.
static inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

// C stand-in for the shared VecNormalize asm block (include/game/vecnorm.h; same copy as in u_8022A180):
// the asm one is only allowed in a unit that fully matches.
static inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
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

// Reads the target actor's "owner" variable and returns the actor it names, if it is a
// player-type actor (handle type 0x13).
static inline Actor* AllyOwnerOf(int handle) {
    int owner;
    int r = QueryVar(handle, 0x1C1A4CC9, &owner);
    ActorInfoMsg info;
    if (r == 0 || owner == -1) {
        return NULL;
    }
    r = SendMsg(owner, 0x400, &info);
    if (r == 0 || info.actor == NULL) {
        return NULL;
    }
    if ((u32)info.actor->handle >> 24 != 0x13) {
        return NULL;
    }
    return info.actor;
}

static inline float AllyReactTime(int flag) {
    return (float)(flag == 0 ? lbl_804D38B0 : lbl_804D38B4);
}

int AllyUpdateWander(Actor* a) {
    AllyBeh* b = a->beh;
    if (a->mode == 0) {
        b->unk1C -= a->dt;
        if (b->unk1C > 0.0f) {
            ActorInfoMsg info;
            int v;
            fn_800B26B8(a);
            if (fn_800BAF40(a) == -1) {
                if (b->timer <= 0.0f) {
                    int h = fn_800B8A7C(0, 0x20F7E6, 0, (void*)AllyTargetFilter, a);
                    if (h == -1 || SendMsg(h, 0x400, &info) == 0 || info.actor == NULL) {
                        return 1;
                    }
                    fn_800BC56C(a, NULL);
                    a->anim = 3;
                    QueryVar(b->targetId, 0x2EAA5F62, &v);
                    b->timer = AllyReactTime(v != 0);
                } else {
                    float step = a->dt / a->timeScale / fn_802A2080();
                    int v;
                    QueryVar(b->targetId, 0x2EAA5F62, &v);
                    if ((float)lbl_804D38B4 < b->timer && v != 0) {
                        b->timer = (float)lbl_804D38B4;
                    }
                    b->timer = b->timer - step;
                    a->anim = 0;
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

int AllyReset(Actor* a) {
    AllyBeh* b = a->beh;
    b->targetId = -1;
    b->unk1C = -1.0f;
    return 1;
}

int AllyEnterFollow(Actor* a) {
    Actor* target;
    int slot;
    AllyBeh* b;
    if (a == NULL) {
        return 0;
    }
    b = a->beh;
    target = FollowGetTargetObj(a->conds);
    if (target == NULL) {
        return 0;
    }
    b->targetId = target->handle;
    b->unk1C = lbl_804D38D4;
    b->state = 7;
    a->anim = 0;
    RangeResetPending(a->conds);
    fn_800BBCA8(a);
    ConditionUpdateBit(a->conds, 4, 1);
    ConditionUpdateBit(a->conds, 3, 0);
    slot = fn_800B26B8(a);
    if (slot == 4) {
        return 0;
    }
    fn_800B261C(a, slot, &target);
    if (target == NULL) {
        return 0;
    }
    b->timer = 0.0f;
    return 1;
}

int AllyUpdateFollow(Actor* a) {
    AllyBeh* b = a->beh;
    if (a->mode != 0) {
        return 1;
    }
    if (a->owner->controller == -1) {
        return 1;
    }
    {
        int slot = fn_800B26B8(a);
        Actor* target;
        if (slot < 4) {
            fn_800B261C(a, slot, &target);
            if (target != NULL) {
                Actor* who = AllyOwnerOf(target->handle);
                if (who != NULL) {
                    fn_800B1F20(a, slot);
                    FollowSetTargetObj(a->conds, target);
                }
            }
            if (fn_800B2454(a, slot) == 0) {
                fn_800B2418(5000.0f, a, slot);
            }
        }
        target = FollowGetTargetObj(a->conds);
        if (target == NULL) {
            if ((b->flags & 4) == 0) {
                fn_80116E30(a);
                b->unk04 = -1.0f;
                return 1;
            }
        } else {
            Actor* who = AllyOwnerOf(target->handle);
            if (who == NULL) {
                RangeResetPending(a->conds);
            } else if (OwnerValue(a, target) < lbl_804D38DC) {
                HitMsg hit;
                int owner;
                ActorPlayAnim(a->owner->controller, 0xCF0164E2, a->handle);
                owner = a->owner->controller;
                if (owner != -1) {
                    QueryMsg q;
                    q.unk8 = 0;
                    q.hash = 0xCF0164E2;
                    *(int*)&q.result = a->handle;
                    SendMsg(owner, 0xC14, &q);
                }
                hit.handle = a->handle;
                hit.force = 15000.0f;
                hit.scale = 0.75f;
                hit.type = 0xB9FC42F5;
                hit.z1 = 0;
                hit.one = 1.0f;
                hit.zero = 0.0f;
                hit.z0 = 0;
                hit.target = target;
                hit.pos[0] = a->pos[0];
                hit.pos[1] = a->pos[1];
                hit.pos[2] = a->pos[2];
                hit.delta[0] = target->pos[0] - hit.pos[0];
                hit.delta[1] = target->pos[1] - hit.pos[1];
                hit.delta[2] = target->pos[2] - hit.pos[2];
                hit.source = a;
                SendMsg(target->handle, 0x407, &hit);
                fn_80116E30(a);
                b->unk04 = -1.0f;
                return 1;
            }
        }
    }
    return 0;
}

int AllyTrue1(Actor* a) {
    return 1;
}

int AllyEnterState6(Actor* a) {
    if (a == NULL) {
        return 0;
    }
    {
        a->beh->state = 6;
        a->anim = 0;
        RangeResetPending(a->conds);
        fn_800BBCA8(a);
        ConditionUpdateBit(a->conds, 4, 0);
        ConditionUpdateBit(a->conds, 3, 0);
    }
    return 1;
}

int AllyUpdateState6(Actor* a) {
    ActorInfoMsg info;
    ActorInfoMsg other;
    Actor* target;
    int slot;
    int h;
    int v;
    if (a->mode != 0) {
        return 1;
    }
    slot = fn_800B26B8(a);
    if (fn_800BAF40(a) == -1) {
        a->anim = 0;
        if (slot != 4) {
            Actor* t;
            fn_800B261C(a, slot, &t);
            if (t != NULL) {
                Actor* who = AllyOwnerOf(t->handle);
                if (who == NULL) {
                    a->anim = 0;
                    return 1;
                }
                target = FollowGetTargetObj(who->conds);
                if (target != NULL) {
                    int r = QueryVar(target->handle, 0x7C18FE9E, &v);
                    if (r != 0 && v != -1 && SendMsg(v, 0x400, &other) != 0 && other.actor != NULL) {
                        int r2 = QueryVar(v, 0x1C1A4CC9, &v);
                        if (r2 == 0 || v == -1) {
                            FollowSetTargetObj(a->conds, other.actor);
                            fn_800BC56C(a, other.actor);
                            a->anim = 3;
                        }
                    }
                }
            }
        }
    } else {
        Actor* t;
        a->anim = 3;
        t = FollowGetTargetObj(a->conds);
        if (t != NULL && SendMsg(t->handle, 0x400, &info) != 0 && info.unk0C != 0) {
            int r = QueryVar(t->handle, 0x1C1A4CC9, &v);
            if (r != 0 && v == -1) {
                float p[3];
                float dist;
                p[0] = (float)t->pos[0];
                p[1] = (float)t->pos[1];
                dist = 1000.0f;
                p[2] = (float)t->pos[2];
                ActorAimOffset2D(a, p, NULL, &dist);
                if (dist >= 500.0f) {
                    return 0;
                }
                if (fn_8029B3B0(a, 0xB3D49C39) == 0) {
                    return 0;
                }
                fn_801174B0(a, t);
                RangeResetPending(a->conds);
                return 1;
            }
        }
        fn_800BBCA8(a);
        a->anim = 0;
    }
    return 0;
}

int AllyTrue2(Actor* a) {
    return 1;
}

int AllyEnterState5(Actor* a) {
    if (a == NULL) {
        return 0;
    }
    {
        a->beh->state = 5;
        a->anim = 0;
        RangeResetPending(a->conds);
        fn_800BBCA8(a);
        ConditionUpdateBit(a->conds, 4, 1);
        ConditionUpdateBit(a->conds, 3, 0);
    }
    return 1;
}

int AllyUpdateState5(Actor* a) {
    ActorInfoMsg info;
    Actor* t;
    if (a->mode != 0) {
        return 1;
    }
    if (a->owner->controller == -1) {
        return 1;
    }
    fn_800B26B8(a);
    t = FollowGetTargetObj(a->conds);
    if (t == NULL || SendMsg(t->handle, 0x400, &info) == 0 || info.unk0C == 0) {
        return 1;
    }
    SendMsg(a->owner->controller, 0x400, &info);
    if ((info.flags & 2) == 0) {
        fn_80116E30(a);
        return 1;
    }
    if (fn_800BAF40(a) == -1) {
        t = FollowGetTargetObj(a->conds);
        if (t != NULL) {
            fn_800BC56C(a, t);
        }
    }
    return 0;
}

int AllyTrue3(Actor* a) {
    return 1;
}

int AllyEnterState4(void* p) {
    Actor* a;
    ActorInfoMsg info;
    int h;
    if (p == NULL) {
        return 0;
    }
    a = (Actor*)p;
    a->beh->state = 4;
    a->anim = 3;
    ConditionUpdateBit(a->conds, 4, 0);
    ConditionUpdateBit(a->conds, 3, 0);
    RangeResetPending(a->conds);
    fn_800BBCA8(a);
    h = fn_800B912C(0, 0x53FA489C, a->handle, 0, (void*)AllyPickFilter, a);
    if (h == -1) {
        return 0;
    }
    if (SendMsg(h, 0x400, &info) == 0 || info.actor == NULL) {
        return 0;
    }
    FollowSetTargetObj(a->conds, info.actor);
    fn_800BC56C(a, info.actor);
    return 1;
}

int AllyUpdateState4(Actor* a) {
    AllyBeh* b = a->beh;
    float step = a->dt / a->timeScale / fn_802A2080();
    if (a->mode != 0) {
        return 1;
    }
    if (fn_800B26B8(a) == 4) {
        return 1;
    }
    {
        Actor* t = FollowGetTargetObj(a->conds);
        ActorInfoMsg info;
        int v;
        if (t == NULL) {
            a->unk268 = 4;
            RangeResetPending(a->conds);
            return 1;
        }
        if (SendMsg(t->handle, 0x400, &info) == 0 || info.unk0C == 0) {
            a->unk268 = 4;
            RangeResetPending(a->conds);
            return 1;
        }
        if ((info.flags & 1) != 0) {
            a->unk268 = 4;
            RangeResetPending(a->conds);
            return 1;
        }
        {
            int r = QueryVar(t->handle, 0x6C47D293, &v);
            if (r != 0 && (u32)v >> 24 == 1) {
                a->unk268 = 4;
                RangeResetPending(a->conds);
                return 1;
            }
        }
        {
            int r = QueryVar(t->handle, 0x1C1A4CC9, &v);
            if (r != 0 && v != -1) {
                a->unk268 = 4;
                RangeResetPending(a->conds);
                return 1;
            }
        }
        if ((u32)t->handle >> 24 == 0x13 && MemFlagIsSet(t->conds, 0xB) != 0) {
            a->unk268 = 4;
            RangeResetPending(a->conds);
            return 1;
        }
        {
            int moving = fn_800BAF40(a);
            if (moving != -1) {
                float c = b->unk0C + step;
                int over = c > 1000.0f;
                b->unk0C = c;
                if (!over) {
                    goto aim;
                }
            }
            fn_800BBCA8(a);
            a->anim = 0;
            if (b->timer <= 0.0f) {
                AllyStartMove(a, t);
                a->anim = 3;
                QueryVar(t->handle, 0x2EAA5F62, &v);
                b->timer = AllyReactTime(v != 0);
            } else {
                QueryVar(t->handle, 0x2EAA5F62, &v);
                if ((float)lbl_804D38B4 < b->timer && v != 0) {
                    b->timer = (float)lbl_804D38B4;
                }
                b->timer = b->timer - step;
            }
        }
    aim:
        {
            float p[3];
            float dist;
            p[0] = (float)t->pos[0];
            p[1] = (float)t->pos[1];
            dist = 1000.0f;
            p[2] = (float)t->pos[2];
            ActorAimOffset2D(a, p, NULL, &dist);
            if (dist >= 500.0f || fn_8029B3B0(a, 0x55F3E922) == 0) {
                return 0;
            }
            fn_801174B0(a, t);
            RangeResetPending(a->conds);
            SetVar(t->handle, 0x392F63E9, 0);
            fn_8001EAF8(a->pos, 20000, (void*)AllyNearCallback, t, 0);
            return 1;
        }
    }
}

int AllyTrue4(Actor* a) {
    return 1;
}

int AllyEnterState3(Actor* a) {
    Actor* t;
    int slot;
    AllyBeh* b;
    if (a == NULL) {
        return 0;
    }
    b = a->beh;
    b->unk10 = 0;
    b->state = 3;
    a->anim = 0;
    RangeResetPending(a->conds);
    fn_800BBCA8(a);
    ConditionUpdateBit(a->conds, 4, 0);
    ConditionUpdateBit(a->conds, 3, 0);
    slot = fn_800B26B8(a);
    if (slot == 4) {
        return 0;
    }
    fn_800B261C(a, slot, &t);
    if (t == NULL) {
        return 0;
    }
    FollowSetTargetObj(a->conds, t);
    b->timer = 0.0f;
    int* tp = t->pos;
    b->pos[0] = (float)tp[0];
    b->pos[1] = (float)tp[1];
    b->pos[2] = (float)tp[2];
    AllyStartMove(a, t);
    a->anim = 3;
    b->unk34 = lbl_804D38CC;
    return 1;
}

int AllyUpdateState3(Actor* a) {
    AllyBeh* b = a->beh;
    Actor* t = FollowGetTargetObj(a->conds);
    ActorInfoMsg info;
    int v;
    b->timer -= a->dt;
    if (t == NULL || SendMsg(t->handle, 0x400, &info) == 0 || info.unk0C == 0) {
        return 1;
    }
    if (QueryVar(t->handle, 0x1C1A4CC9, &v) != 0 && v != -1) {
        return 1;
    }
    if ((u32)t->handle >> 24 == 0x13 && MemFlagIsSet(t->conds, 0xB) != 0) {
        RangeResetPending(a->conds);
        a->other = NULL;
        a->mode = 0;
        return 1;
    }
    {
        float p[3];
        float dist;
        p[0] = (float)t->pos[0];
        p[1] = (float)t->pos[1];
        dist = 1000.0f;
        p[2] = (float)t->pos[2];
        ActorAimOffset2D(a, p, NULL, &dist);
        if (dist >= 500.0f || fn_801174B0(a, t) == 0) {
            if (b->timer < 0.0f) {
                AllyStartMove(a, t);
                b->timer = (float)lbl_804D38B0;
            }
            return 0;
        }
        RangeResetPending(a->conds);
        a->other = NULL;
        a->mode = 0;
        switch ((u32)t->handle >> 24) {
        case 2:
            SetVar(t->handle, 0x392F63E9, 0);
            fn_8001EAF8(a->pos, 20000, (void*)AllyNearCallback, t, 0);
            fn_8029B218(a, 0x55F3E922);
            break;
        case 0:
            break;
        case 1:
            fn_8029B218(a, 0xB3D49C39);
            break;
        case 0x13:
            fn_801BDC3C(*(int*)(*(int*)((char*)t + 0xC4) + 0xC), a);
            break;
        }
        return 1;
    }
}

int AllyExit(Actor* a) {
    fn_800BBCA8(a);
    a->anim = 0;
    a->mode = 0;
    return 1;
}

int AllyEnterState2(Actor* a) {
    AllyBeh* b = a->beh;
    int v;
    b->state = 2;
    a->anim = 0;
    b->unk10 = 0;
    RangeResetPending(a->conds);
    fn_800BBCA8(a);
    ConditionUpdateBit(a->conds, 4, 1);
    ConditionUpdateBit(a->conds, 3, 0);
    if (a->mode == 5 && a->other != NULL) {
        ActorInfoMsg info;
        if (SendMsg(a->other->handle, 0x400, &info) != 0) {
            if (info.unk0C == 0) {
                a->mode = 0;
                return 0;
            }
            if (QueryVar(a->other->handle, 0x1C1A4CC9, &v) == 0 || v == -1) {
                FollowSetTargetObj(a->conds, a->other);
                AllyStartMove(a, a->other);
                a->anim = 3;
                b->timer = (float)lbl_804D38B0;
                return 1;
            }
            a->mode = 0;
            return 0;
        }
    }
    a->mode = 0;
    return 0;
}

int AllyUpdateState2(Actor* a) {
    if (a->mode == 5) {
        return 1;
    }
    if (a->mode == 0 && MemFlagIsSet(a->conds, 5) == 0) {
        return 1;
    }
    if (a->mode == 2) {
        a->update = (void*)fn_800C748C;
        if (FollowGetTargetObj(a->conds) != a->other) {
            FollowSetTargetObj(a->conds, a->other);
            if (a->unk21C != 0) {
                fn_800BC56C(a, a->other);
            }
        }
        if (fn_800BAF40(a) == -1 && a->unk21C != 0) {
            FollowSetTargetObj(a->conds, NULL);
            a->anim = 0;
        }
    }
    return 0;
}

int AllyLeave(Actor* a) {
    a->update = (void*)fn_800A70D0;
    if (a->mode == 4) {
        a->mode = 0;
    }
    if (HasCondition(a->conds, 0xD) != 0) {
        ConditionSetBit(a->conds, 0xD, 0);
    }
    return 1;
}

int AllyEnterState1(Actor* a) {
    a->beh->state = 1;
    return 1;
}

int AllyUpdateState1(Actor* a) {
    AllyBeh* b = a->beh;
    b->unk3C += a->dt / a->timeScale;
    if (a->mode == 0) {
        if (b->unk3C > 1000.0f) {
            Mtx34 m;
            Vec3 up;
            float e[3];
            Vec3 pos;
            ActorGetMatrix(&m, a);
            fn_800A025C(&up, &m, 1);
            if (!(up.x > 1.1920929e-07f) && !(up.y > 1.1920929e-07f)) {
                up.x = 0.0f;
                up.y = 0.0f;
                up.z = 0.0f;
            } else {
                float inv = 1.0f / sqrtf(up.x * up.x + up.y * up.y);
                up.x *= inv;
                up.y *= inv;
                up.z = 0.0f * inv;
            }
            fn_8016D440(e, &up);
            e[1] = e[1] + 90.0f;
            EulerNormalize((Vec3*)e, (Vec3*)e);
            fn_8016D4EC(&pos, e);
            pos.x += a->fpos[0];
            pos.y += a->fpos[1];
            pos.z += a->fpos[2];
            FollowSetTargetVec(a->conds, &pos);
            b->unk3C = 0.0f;
        }
        {
            int slot = fn_800B26B8(a);
            if (slot < 4) {
                Actor* t;
                int r = fn_800B22F8(a, slot);
                fn_800B261C(a, slot, &t);
                fn_800B1F20(a, slot);
                a->unk268 = r;
                if (fn_800B2454(a, slot) == 0) {
                    fn_800B2418(5000.0f, a, slot);
                    return 1;
                }
            }
        }
        return 0;
    }
    return 1;
}

int AllyTrue5(Actor* a) {
    return 1;
}

int AllyEnterState0(Actor* a) {
    AllyBeh* b = a->beh;
    b->state = 0;
    a->anim = 0;
    RangeResetPending(a->conds);
    fn_800BBCA8(a);
    ConditionUpdateBit(a->conds, 3, 0);
    ConditionUpdateBit(a->conds, 4, 1);
    b->unk3C = 0.0f;
    return 1;
}

// ---- message handler -------------------------------------------------------------------

struct AllyMsgInfo {
    Actor* actor;           // 0x00
    int unk04;
    u32 seed;               // 0x08
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
};

inline u32 StrHash(u32 h, const char* s) {
    const char* p;
    if (s == NULL) {
        return 0;
    }
    for (p = s; *p != 0; p++) {
        h = h * 31 + (unsigned char)toupper(*p);
    }
    h = h % 0xFFFFFFFF;
    return h;
}

extern "C" {
int fn_800C5210(int handle, int msg, void* data);
int fn_80019F88(void* m);
void fn_80037EC0(int model, int id, int a, int b, int c, int d, int e);
int fn_800390D8(int model, int a);
int fn_8003A1F0(int a, int b, int c);
void fn_8003F15C(float f, int a, int b, int c, void* d, int e);
int fn_8003AA9C(int model, int a, int b);
}
int ActorAnimState(int handle, u32 hash);
struct Owner;
struct Skin;
int OwnerId(Owner* o);
int PlayerInHost(Actor* a);
AllyTint* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
int ModelAnimate(int model, char* name, int frame);
void fn_8028C188(Buffer* b, char* data, int len);
void* GetPlayer(void);
extern int gAllyStates_placeholder;
extern float lbl_804D38E0;       // gAllyScaleA
extern float lbl_804D38E4;       // gAllyScaleB
extern float lbl_804D38E8;         // gAllyFade
extern int lbl_804D38EC;           // gAllyFxId
extern AllyTint lbl_804A4750;    // gAllyVisible

int AllyHit(int* m);                // message 0xC14 handler (defined below)

// Draw pass (messages 0 and 0x7300): tints the model while the companion is "ghosted" and
// draws the glow bones.
static inline int AllyDraw(Actor* a, int* m) {
    AllyBeh* b = a->beh;
    float fade = 0.0f;
    u32 owner = (u32)a->owner->controller;
    if ((owner == 0xFFFFFFFF || owner >> 24 == 0x13) && b->targetId == -1) {
        AllyTint* tint;
        int i;
        m[4] = 1;
        *((u8*)m + 0x17) = 0xFF;
        if (b->unk38f >= 0.0f) {
            int lvl;
            fade = b->unk38f / lbl_804D38E8;
            lvl = (int)(200.0f * fade + 50.0f);
            tint = SkinBlendTint((Skin*)(m + 4), 0x32, lvl, lvl, 1.0f);
            *(AllyTint*)(m + 4) = *tint;
        } else {
            tint = SkinBlendTint((Skin*)(m + 4), 0x32, 0x32, 0x32, 1.0f);
            *(AllyTint*)(m + 4) = *tint;
        }
        fn_80037EC0(a->model, lbl_804D38EC, 1, 0x80, 0x80, 0x80, (int)(64.0f * fade));
        lbl_804A4750 = *(AllyTint*)(m + 4);
        if (MemFlagIsSet(a->conds, 0x29) != 0 || (a->flags4C & 1) == 0) {
            if (a->skin != NULL && (a->skin->count >> 3) != 0 &&
                !(HasCondition(a->conds, 9) != 0 && a->info[0] == -0x1EB404B) && a->skin != NULL) {
                int skin = fn_800390D8(a->model, a->unkE8[0x48 / 4]);
                int anim = ModelAnimate(a->model, NULL, 0);
                u32 n;
                for (n = 0; n < a->skin->count >> 3; n++) {
                    float t = 1.0f;
                    int x = fn_8003A1F0(skin, a->skin->entries[n].id, anim);
                    if (HasCondition(a->conds, 10) != 0) {
                        break;
                    }
                    if (HasCondition(a->conds, 9) != 0) {
                        float v = 1.0f - a->unk8FC / 2500.0f;
                        t = (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
                    }
                    fn_8003F15C(t, skin, x, a->unkD0, &lbl_804A4750, 0);
                }
            }
        }
        return 0;
    }
    return 1;
}

// Companion message handler.  m[0] is the actor; the other words depend on the message.
int AllyMsg(int msg, int* m) {
    Actor* a = (Actor*)m[0];
    AllyBeh* b = a->beh;

    switch (msg) {
    case 10:
        if (b->targetId == -1) {
            return 1;
        }
        return 0;
    case 0:
    case 0x7300:
        return AllyDraw(a, m);
    case 0x3300:
        return 1;
    case 2:
        if (a->owner->controller != -1 && ((Actor*)m[3])->handle == a->owner->controller) {
            return 0xFFF0BDC1;
        }
        return 0;
    case 3:
        if (a->owner->controller != -1 && ((Actor*)m[4])->handle == a->owner->controller) {
            return 0xFFF0BDC1;
        }
        return 0;
    case 4:
        if (a->owner->controller != -1 && ((Actor*)m[7])->handle == a->owner->controller) {
            return 0xFFF0BDC1;
        }
        return 0;
    case 0x400:
        m[1] = OwnerId((Owner*)a);
        m[3] = (a->unk904 > 0.0f) ? 1 : 0;
        ((float*)m)[4] = 1.0f;
        ((float*)m)[5] = 1.0f;
        m[6] = (a->owner->controller != -1) ? 2 : 1;
        m[7] = 0;
        return 1;
    case 0x407:
        if (fn_800C5210(OwnerId((Owner*)a), msg, m) != 0) {
            return 1;
        }
        if (MemFlagIsSet(a->conds, 10) != 0) {
            return 1;
        }
        if (a->owner->controller == -1) {
            if (m[5] != 0x403548D0) {
                return 1;
            }
            if (a->info[0] == -0x1EB404B) {
                ((float*)m)[3] = (float)a->info[0x30 / 4] / lbl_804D38E4;
            } else {
                ((float*)m)[3] = (float)a->info[0x30 / 4] / lbl_804D38E0;
            }
            b->unk38f = lbl_804D38E8;
        } else if ((u32)a->owner->controller >> 24 == 2) {
            return 1;
        }
        return m[2] == a->owner->controller;
    case 0x41D:
        if (fn_80019F88(m) != 0) {
            return 1;
        }
        switch (m[1]) {
        case 0x15FE7E1:
            if (m[3] == 0) {
                b->flags &= ~2;
            } else {
                b->flags |= 2;
            }
            return 1;
        case -0x5DC1949E:
            if (m[3] == 0) {
                b->flags &= ~4;
            } else {
                b->flags |= 4;
            }
            return 1;
        case 0x1C1A4CC9:
            b->targetId = m[3];
            return 1;
        }
        return 0;
    case 0x41E:
        switch (m[1]) {
        case 0x1C1A4CC9:
            m[3] = b->targetId;
            return 1;
        case 0x15FE7E1:
            m[3] = (b->flags >> 1) & 1;
            return 1;
        case 0x365F2878:
            m[3] = 1;
            return 1;
        case 0xAD8576FA: {
            String name(gAllyStates[b->state].name);
            String newline("\n");
            const String& text = name + newline;

            fn_8028C188((Buffer*)&m[3], text.mData, text.mLength);
            return 0;
        }
        }
        return 0;
    case 0xC14:
        return AllyHit(m);
    case 0x7102:
        if (b == NULL) {
            return 1;
        }
        if (m[1] < 0x44) {
            m[4] = 0;
            return 1;
        } else {
            u32 tag = StrHash(0, "[FGDSVE]");
            memcpy((void*)m[2], &tag, 4);
            m[3] += 4;
            m[1] -= 4;
            m[2] += 4;
            memcpy((void*)m[2], b, 0x40);
            m[3] += 0x40;
            m[1] -= 0x40;
            m[2] += 0x40;
            return 1;
        }
    case 0x7103:
        if (b == NULL) {
            return 1;
        }
        if (m[3] < 0x44) {
            m[4] = 0;
            return 1;
        } else {
            u32* p = (u32*)m[2];
            int ok;
            if (m[3] < 4) {
                ok = 0;
            } else {
                m[3] += 4;
                m[1] -= 4;
                m[2] += 4;
                ok = (*p == StrHash(0, "[FGDSVE]"));
            }
            if (ok) {
                memcpy(b, (void*)m[2], 0x40);
                m[3] -= 0x40;
                m[2] += 0x40;
            }
            return 1;
        }
    case 0x40A: {
        struct {
            Actor* actor;
            int owner;
        } query;
        u32 h;
        void* pl;

        query.actor = a;
        query.owner = OwnerId((Owner*)a);
        ((Actor*)m[0])->func30(0x400, &query);
        h = StrHash(m[2], "QUERY");
        if (ActorPlayAnim(OwnerId((Owner*)a), h, m[1]) != 0) {
            m[3] = 0;
            return 1;
        }
        if (HasCondition(a->conds, 10) != 0 || HasCondition(a->conds, 9) != 0 ||
            HasCondition(a->conds, 0xB) != 0) {
            return 0;
        }
        if (ActorAnimState(a->handle, 0xDC35206A) == 0) {
            return 0;
        }
        if (MemFlagIsSet(a->conds, 0xB) != 0) {
            return 1;
        }
        if (m[2] == 0x3CA34BD6 && a->owner->controller != -1) {
            m[3] = 0x1379C466;
            return 1;
        }
        pl = GetPlayer();
        if (pl == NULL) {
            return 0;
        }
        {
            int* host = *(int**)((char*)pl + 0x26E4);
            if (host != NULL && (u32)host[0x38 / 4] >> 24 == 1) {
                return 0;
            }
        }
        {
            u32** slots = (u32**)((char*)pl + 0x26C4);
            if (*slots[PlayerInHost((Actor*)pl)] == 0x4624485 ||
                *slots[PlayerInHost((Actor*)pl)] == 0x13C05 ||
                *slots[PlayerInHost((Actor*)pl)] == 0xE0AB9B4F ||
                *slots[PlayerInHost((Actor*)pl)] == 0xFFF5) {
                return 0;
            }
        }
        if (MemFlagIsSet(a->conds, 0x1E) != 0) {
            return 0;
        }
        if (m[2] == 0x7C44EC3D) {
            int slot = fn_800B26B8(a);
            if (slot != 4 && fn_800B22F8(a, slot) < 2) {
                Actor* t = NULL;
                if (fn_800B261C(a, slot, &t) != 0 && t != NULL && t->handle == m[1]) {
                    return 0;
                }
            }
        }
        {
            struct {
                int unk00;
                int unk04;
                int what;
                int unk0C;
            } rq;
            rq.unk04 = 0;
            rq.unk0C = -1;
            m[3] = 0x272CAC;
            rq.what = m[3];
            SendMsg(m[1], 0x40B, &rq);
        }
        return 1;
    }
    case 0x409:
        if (ActorPlayAnim(OwnerId((Owner*)a), m[3], m[2]) != 0) {
            return 1;
        }
        switch (m[3]) {
        case 0x272CAC: {
            struct {
                int unk00;
                int who;
                int what;
                u32 type;
            } ack;
            ack.who = ActorPlayAnim(a->handle, 0xDC35206A, m[2]);
            ack.what = a->handle;
            if (m[2] != -1) {
                ack.type = 0xAF699ED0;
                SendMsg(m[2], 0xC14, &ack);
            }
            return 1;
        }
        }
        return 0;
    }
    return 0;
}

// Per-frame update of the companion.
int AllyUpdate(Actor* a) {
    AllyBeh* b;
    int canGo;

    if (a == NULL) {
        return 0;
    }
    b = a->beh;
    fn_800C99E8(25.0f, a, 0x4B, 0x96, 2, 2);
    if ((a->beh->flags & 1) == 0 && 1.0f == a->beh->unk24 && HasCondition(a->conds, 9) == 0 &&
        HasCondition(a->conds, 10) == 0) {
        canGo = 1;
    } else {
        canGo = 0;
    }
    if (canGo) {
        AllyBeh* bb = a->beh;
        if ((bb->flags & 1) == 0 && 1.0f == bb->unk24) {
            bb->flags |= 1;
        }
    }
    if (b->unk38f >= 0.0f) {
        b->unk38f -= a->dt;
    }
    if (a->owner->controller == -1 && b->targetId == -1) {
        float k = a->dt / a->timeScale / fn_802A2080();
        float norm;
        if (fn_802A2080() < 1.0f) {
            norm = (a->timeScale - 1.0f) / (lbl_804D38A0 - 1.0f);
        } else {
            norm = (a->timeScale - 1.0f) / (lbl_804D38A4 - 1.0f);
        }
        if ((b->flags & 1) != 0) {
            if (norm < 1.0f) {
                norm += k / (float)lbl_804D38AC;
                if (norm >= 1.0f) {
                    norm = 1.0f;
                }
            }
        } else {
            if (b->unk24 < 1.0f) {
                b->unk24 += a->dt / (float)lbl_804D38A8;
                b->unk24 = (b->unk24 < 1.0f) ? b->unk24 : 1.0f;
            }
            a->dt *= fn_802A2080();
            norm = 0.0f;
        }
        norm = (norm < 0.0f) ? 0.0f : ((norm > 1.0f) ? 1.0f : norm);
        if (fn_802A2080() < 1.0f) {
            a->timeScale = norm * (lbl_804D38A0 - 1.0f) + 1.0f;
        } else {
            a->timeScale = norm * (lbl_804D38A4 - 1.0f) + 1.0f;
        }
    } else {
        b->unk24 = 0.0f;
        a->timeScale = 1.0f;
    }
    if (HasCondition(a->conds, 10) != 0 || HasCondition(a->conds, 9) != 0) {
        fn_80162658(a, (int*)a + 0x225);
        return 1;
    }
    if (b->state == -1) {
        b->state = AllyPickState(a);
        gAllyStates[b->state].enter(a);
    }
    if (a->owner->controller != -1) {
        if ((u32)a->owner->controller >> 24 == 2) {
            ActorInfoMsg info;
            AllySource* src;
            SendMsg(a->owner->controller, 0x400, &info);
            src = (AllySource*)info.actor;
            a->fpos[0] = src->pos.x;
            a->fpos[1] = src->pos.y;
            a->fpos[2] = src->pos.z;
            a->fpos[2] += 200.0f;
            a->pos[0] = (int)a->fpos[0];
            a->pos[1] = (int)a->fpos[1];
            a->pos[2] = (int)a->fpos[2];
            MtxGetEuler(&a->euler, &src->mtx);
            *(Placement*)a = src->place;
        }
    } else if (b->targetId != -1) {
        ActorInfoMsg info;
        SendMsg(b->targetId, 0x400, &info);
        if ((u32)b->targetId >> 24 == 2) {
            AllySource* src = (AllySource*)info.actor;
            a->fpos[0] = src->pos.x;
            a->fpos[1] = src->pos.y;
            a->fpos[2] = src->pos.z;
            a->pos[0] = (int)a->fpos[0];
            a->pos[1] = (int)a->fpos[1];
            a->pos[2] = (int)a->fpos[2];
            MtxGetEuler(&a->euler, &src->mtx);
            *(Placement*)a = src->place;
        }
    }
    if (a->owner->controller == -1 && b->unk04 > 0.0f) {
        b->unk04 = b->unk04 - a->dt;
    }
    canGo = gAllyStates[b->state].update(a);
    if (*(int*)((char*)a + 0x128) != -0x508DA753) {
        return 1;
    }
    fn_80162658(a, (int*)a + 0x225);
    if (canGo != 0) {
        int next = AllyPickState(a);
        if (gAllyStates[b->state].canLeave(a) != 0) {
            int old = b->state;
            if (gAllyStates[next].enter(a) == 0) {
                gAllyStates[old].enter(a);
            }
            ConditionSetBit(a->conds, 0x40, 0);
            ConditionSetBit(a->conds, 0x41, 0);
            ConditionSetBit(a->conds, 0x43, 0);
            ConditionSetBit(a->conds, 0x42, 0);
        }
    }
    if (a->owner->controller == -1) {
        int i;
        for (i = 0; i < ActorCount(); i++) {
            Actor* o = (Actor*)ActorGet(i);
            if (PlayerInHost(o) != 0) {
                float dx = a->fpos[0] - (float)o->pos[0];
                float dy = a->fpos[1] - (float)o->pos[1];
                float dz = a->fpos[2] - (float)o->pos[2];
                float d2 = dz * dz + (dx * dx + dy * dy);
                if (d2 < lbl_804D26F4) {
                    float amount =
                        (lbl_804D26F0 - FastSqrt(d2)) / lbl_804D26F0 * 20.0f;
                    if (o->handle != -1) {
                        struct {
                            int unk00;
                            int amount;
                            int src;
                            u32 type;
                        } hit;
                        hit.src = a->handle;
                        hit.amount = (int)amount;
                        hit.type = 0x23D64AF0;
                        SendMsg(o->handle, 0xC14, &hit);
                    }
                }
            }
        }
    }
    return 1;
}

void AllyDestroy(Actor* a) {
    AllyBeh* b;
    *(int*)((char*)a + 0x104) = 0;
    b = a->beh;
    fn_800C9B68(a);
    VFree(b);
    a->beh = NULL;
}

void AllyCreate(Actor* a) {
    AllyBeh* b = (AllyBeh*)VAlloc(0x40);
    if (b == NULL) {
        a->beh = NULL;
        return;
    }
    a->beh = b;
    *(void**)((char*)a + 0xFC) = (void*)fn_800CE538;
    *(void**)((char*)a + 0x604) = (void*)fn_800CEEC8;
    *(void**)((char*)a + 0x5FC) = (void*)fn_800CC984;
    *(void**)((char*)a + 0x600) = (void*)fn_800CC984;
    *(int*)((char*)a + 0x8F8) = 1;
    b->state = -1;
    b->unk04 = 0.0f;
    b->flags = 0;
    b->unk24 = 1.0f;
    b->unk10 = 0;
    b->targetId = -1;
    *(float*)((int*)b + 0xE) = -1.0f;
    lbl_804D38EC = AssetFind(0xD9044CBB, 0xE9042AED);
    if (fn_80117D80(a) == 0) {
        VFree(b);
        a->beh = NULL;
        return;
    }
    ConditionUpdateBit(a->conds, 6, 0);
    ConditionUpdateBit(a->conds, 0x1C, 1);
    ConditionUpdateBit(a->conds, 0x18, 1);
    fn_800B6CAC(a, (void*)fn_800B5028);
    fn_800C9C68(a);
    *(void**)((char*)a + 0x104) = (void*)AllyUpdate;
}

// Object-search callback: picks which of two candidate targets (ids) the companion keeps.  A nearby
// second one wins outright.  Otherwise the two directions are compared with the direction of the
// current target (or of its aim point when it is close).
int AllyTargetFilter(int first, int second, Actor* a) {
    AllyBeh* b = a->beh;
    float limit = 0.17f;
    ActorInfoMsg info;
    Vec3 dirNew;
    Vec3 dirOld;
    Vec3 dirCur;
    int aim[3];
    float distNew;
    float distOld;
    float dotNew;
    float dotOld;

    if (first != -1 && SendMsg(first, 0x400, &info) != 0 && info.actor != NULL) {
        dirNew.x = info.actor->pos[0];
        dirNew.y = info.actor->pos[1];
        dirNew.z = info.actor->pos[2];
        dirNew.x -= a->fpos[0];
        dirNew.y -= a->fpos[1];
        dirNew.z -= a->fpos[2];
        distNew = dirNew.z * dirNew.z + (dirNew.x * dirNew.x + dirNew.y * dirNew.y);
    } else {
        return second;
    }
    if (distNew < 250000.0f) {
        return second;
    }
    if (second != -1 && SendMsg(second, 0x400, &info) != 0 && info.actor != NULL) {
        dirOld.x = info.actor->pos[0];
        dirOld.y = info.actor->pos[1];
        dirOld.z = info.actor->pos[2];
        dirOld.x -= a->fpos[0];
        dirOld.y -= a->fpos[1];
        dirOld.z -= a->fpos[2];
        distOld = dirOld.z * dirOld.z + (dirOld.x * dirOld.x + dirOld.y * dirOld.y);
    } else {
        return first;
    }
    VecNormalize(&dirNew, &dirNew);
    VecNormalize(&dirOld, &dirOld);
    if (SendMsg(b->targetId, 0x400, &info) != 0 && info.actor != NULL) {
        dirCur.x = info.actor->pos[0];
        dirCur.y = info.actor->pos[1];
        dirCur.z = info.actor->pos[2];
        dirCur.x -= a->fpos[0];
        dirCur.y -= a->fpos[1];
        dirCur.z -= a->fpos[2];
        if (dirCur.z * dirCur.z + (dirCur.x * dirCur.x + dirCur.y * dirCur.y) < 250000.0f) {
            ActorAim(aim, info.actor, 1);
            dirCur.x = aim[0] * (1.0f / 4096.0f);
            dirCur.y = aim[1] * (1.0f / 4096.0f);
            dirCur.z = aim[2] * (1.0f / 4096.0f);
            dirCur.x = -dirCur.x;
            dirCur.y = -dirCur.y;
            dirCur.z = -dirCur.z;
            VecNormalize(&dirCur, &dirCur);
            limit = 0.866f;
        }
    } else {
        return second;
    }
    dotOld = dirCur.x * dirOld.x + dirCur.y * dirOld.y + dirCur.z * dirOld.z;
    dotNew = dirCur.x * dirNew.x + dirCur.y * dirNew.y + dirCur.z * dirNew.z;
    if (dotOld < limit && dotNew < limit) {
        if (distNew < distOld) {
            return first;
        }
        return second;
    }
    if (dotNew < dotOld) {
        return first;
    }
    return second;
}

// Message 0xC14 (hit / command from another actor).
int AllyHit(int* m) {
    int cmd = m[3];
    Actor* a = (Actor*)m[0];
    AllyBeh* b = a->beh;
    if (cmd == -0x33A6E905) {
        ActorInfoMsg info;
        if (SendMsg(m[2], 0x400, &info) == 0 || info.actor == NULL) {
            return 0;
        }
        RangeResetPending(a->conds);
        {
            u32 id = (u32)info.actor->handle;
            switch (id >> 24) {
            case 2:
                SetVar(id, 0x392F63E9, 0);
                fn_8001EAF8(a->pos, 20000, (void*)AllyNearCallback, info.actor, 0);
                fn_8029B218(a, 0x55F3E922);
                break;
            case 0:
                break;
            case 1:
                fn_8029B218(a, 0xB3D49C39);
                break;
            case 0x13:
                fn_801BDC3C(*(int*)(*(int*)((char*)info.actor + 0xC4) + 0xC), a);
                break;
            }
        }
        return 1;
    }
    if (cmd == -0x5798CC65) {
        b->unk04 = 10000.0f;
        if ((a->beh->flags & 1) != 0) {
            a->beh->flags &= ~1;
        }
        b->unk24 = 0.0f;
        fn_8029B070(a, 0x55F3E922);
        fn_8029B070(a, 0xB3D49C39);
        *(void**)((char*)a + 0x604) = (void*)fn_800CEEC8;
        return 1;
    }
    if (cmd == 0x771E036F) {
        ActorInfoMsg info;
        fn_80116E30(a);
        *(void**)((char*)a + 0xFC) = (void*)fn_800CE538;
        if ((u32)m[2] >> 24 == 2 && SendMsg(m[2], 0x400, &info) != 0 && info.actor != NULL) {
            FollowSetTargetObj(a->conds, info.actor);
            gAllyStates[b->state].canLeave(a);
            gAllyStates[7].enter(a);
        }
        return 1;
    }
    return 0;
}

// Picks the state to switch to from the current situation.
int AllyPickState(void* aArg) {
    Actor* a;
    AllyBeh* b;
    int slot;
    if (aArg == NULL) {
        return 0;
    }
    a = (Actor*)aArg;
    b = a->beh;
    slot = fn_800B26B8(a);
    if (a->mode == 0) {
        u32 owner = (u32)a->owner->controller;
        if (owner == 0xFFFFFFFF) {
            if (slot != 4) {
                Actor* t;
                ActorInfoMsg info;
                int v;
                int w;
                memset(&info, 0, 0x20);
                fn_800B261C(a, slot, &t);
                if (t == NULL) {
                    return 0;
                }
                SendMsg(t->handle, 0x400, &info);
                QueryVar(t->handle, 0x1C1A4CC9, &v);
                if ((info.flags & 2) != 0) {
                    int r = QueryVar(t->handle, 0x6C47D293, &w);
                    if (r != 0 && (u32)w >> 24 != 1) {
                        if (v == -1 && b->unk04 <= 0.0f) {
                            return 3;
                        }
                        if (b->unk04 <= 0.0f && (b->state != 5 || FollowGetTargetObj(a->conds) == NULL)) {
                            return 5;
                        }
                        FollowSetTargetObj(a->conds, t);
                        return 7;
                    }
                }
            }
        } else {
            u32 kind = owner >> 24;
            if (kind == 2) {
                return 4;
            }
            if (kind == 1) {
                return 6;
            }
            if (kind == 0x13) {
                return 6;
            }
        }
        return 0;
    }
    return (a->mode == 5) + 1;
}

bool AllyPickFilter(int id, Actor* self) {
    ActorInfoMsg info;
    if (SendMsg(id, 0x400, &info) == 0 || info.actor == NULL) {
        return 0;
    }
    return !(OwnerValue(self, info.actor) < 4000.0f);
}

int AllyNearCallback(void* aArg, Actor* b) {
    Actor* a = (Actor*)aArg;
    if (a != NULL && b != NULL && (u32)a->handle >> 24 == 0x13 &&
        **(int**)((char*)a + 0xC8) == -0x508DA753) {
        Actor* owner = AllyOwnerOf(a->handle);
        if (owner == NULL) {
            fn_800B20B8(a, b->handle);
            *(float*)((char*)a + 0x174) = 100000.0f;
        }
    }
    return 1;
}

// Starts the companion walking toward `target`: for a player-type target it probes a few
// jittered points around the last known position ("Found Player" / "Can't Find Player"),
// otherwise it simply heads for the target.
int AllyStartMove(Actor* a, Actor* target) {
    AllyBeh* b = a->beh;
    b->unk0C = 0.0f;
    if ((u32)target->handle >> 24 == 2) {
        Vec3 from;
        float angle;
        fn_800BB8B8(a, &from);
        angle = ActorAimAngleToPos(target, &from);
        if (fn_800BAF40(a) == -1) {
            if ((angle < 0.0f ? -angle : angle) <= 40.0f) {
                float dist = OwnerValue(a, target);
                if (dist >= 1500.0f) {
                    char buf[32];
                    Vec3 dir;
                    Vec3 pt;
                    int dummy0, dummy1, dummy2;
                    int side;
                    if (b->unk34 * 0.01f <= (float)rand() / 32767.0f) {
                        sprintf(buf, "Can't Find Player (%d%%)", (int)b->unk34);
                        fn_800C51AC(buf);
                        b->unk34 = b->unk34 + 30.0f;
                    } else {
                        sprintf(buf, "Found Player (%d%%)", (int)b->unk34);
                        fn_800C51AC(buf);
                        b->pos[0] = (float)target->pos[0];
                        b->pos[1] = (float)target->pos[1];
                        b->pos[2] = (float)target->pos[2];
                        b->unk34 = lbl_804D38CC;
                    }
                    dir.x = b->pos[0] - a->fpos[0];
                    dir.y = b->pos[1] - a->fpos[1];
                    dir.z = b->pos[2] - a->fpos[2];
                    fn_800E1020(&dir);
                    side = ((float)rand() / 32767.0f >= 0.5f) ? -1 : 1;
                    {
                        float jitter = 500.0f + (2000.0f - 500.0f) * ((float)rand() / 32767.0f);
                        float yaw[3];
                        fn_8016D440(yaw, &dir);
                        yaw[1] = (float)side * (50.0f - 10.0f) * ((float)rand() / 32767.0f) + yaw[1];
                        fn_8016D4EC(&pt, yaw);
                        fn_800E1098(jitter, &pt, &pt);
                        pt.x += a->fpos[0];
                        pt.y += a->fpos[1];
                        pt.z += a->fpos[2];
                        if (fn_800BB218(*(float*)((char*)a + 0x900), a, *(int*)((char*)a + 0x2C4),
                                        a->fpos, &pt, a, &dummy0, &dummy1, &dummy2) != 0) {
                            fn_8016D440(yaw, &dir);
                            yaw[1] = -1.0f * (float)side * (50.0f - 10.0f) *
                                         ((float)rand() / 32767.0f) + yaw[1];
                            fn_8016D4EC(&pt, yaw);
                            fn_800E1098(jitter, &pt, &pt);
                            pt.x += a->fpos[0];
                            pt.y += a->fpos[1];
                            pt.z += a->fpos[2];
                            if (fn_800BB218(*(float*)((char*)a + 0x900), a,
                                            *(int*)((char*)a + 0x2C4), a->fpos, &pt, a, &dummy0,
                                            &dummy1, &dummy2) != 0) {
                                fn_800E1098(jitter, &pt, &dir);
                                pt.x += a->fpos[0];
                                pt.y += a->fpos[1];
                                pt.z += a->fpos[2];
                                if (fn_800BB218(*(float*)((char*)a + 0x900), a,
                                                *(int*)((char*)a + 0x2C4), a->fpos, &pt, a,
                                                &dummy0, &dummy1, &dummy2) != 0) {
                                    pt.x = (float)target->pos[0];
                                    pt.y = (float)target->pos[1];
                                    pt.z = (float)target->pos[2];
                                }
                            }
                        }
                    }
                    fn_800BC5A8(a, &pt);
                    a->anim = 3;
                } else {
                    fn_800BC56C(a, target);
                    a->anim = 3;
                }
            } else {
                Vec3 side;
                Mtx34 m;
                Vec3 up;
                float k = 45.0f;
                float yaw[3];
                ActorGetMatrix(&m, target);
                fn_800A025C(&up, &m, 1);
                fn_8016D440(yaw, &up);
                EulerNormalize((Vec3*)yaw, (Vec3*)yaw);
                if (b->unk10 == 0) {
                    if (0.0f < angle) {
                        k = k * -1.0f;
                    }
                } else {
                    k = k * (float)b->unk10;
                }
                yaw[2] = yaw[2] + (k + angle);
                fn_8016D4EC(&side, yaw);
                fn_800E1098(1024.0f, &side, &side);
                side.x += m.m[0][3];
                side.y += m.m[1][3];
                side.z += m.m[2][3];
                if (fn_800BF2D0(&side) == -1) {
                    if (b->unk10 != 0) {
                        fn_800BC56C(a, target);
                        return 1;
                    }
                    k = k * -2.0f;
                    yaw[2] = yaw[2] + k;
                    fn_8016D4EC(&side, yaw);
                    fn_800E1098(1024.0f, &side, &side);
                    side.x += m.m[0][3];
                    side.y += m.m[1][3];
                    side.z += m.m[2][3];
                    if (fn_800BF2D0(&side) == -1) {
                        fn_800BC56C(a, target);
                        return 1;
                    }
                }
                if (0.0f <= k) {
                    b->unk10 = 1;
                } else {
                    b->unk10 = -1;
                }
                fn_800BC5A8(a, &side);
            }
        }
    } else {
        fn_800BC56C(a, NULL);
    }
    return 1;
}

AllyState gAllyStates[8] = {
    { (int (*)(void*))AllyEnterState0, AllyTrue5, AllyUpdateState1, "" },
    { (int (*)(void*))AllyEnterState1, AllyLeave, AllyUpdateState2, "" },
    { (int (*)(void*))AllyEnterState2, AllyExit, AllyUpdateState3, "" },
    { (int (*)(void*))AllyEnterState3, AllyTrue4, AllyUpdateState4, "" },
    { AllyEnterState4, AllyTrue3, AllyUpdateState5, "" },
    { (int (*)(void*))AllyEnterState5, AllyTrue2, AllyUpdateState6, "" },
    { (int (*)(void*))AllyEnterState6, AllyTrue1, AllyUpdateFollow, "" },
    { (int (*)(void*))AllyEnterFollow, AllyReset, AllyUpdateWander, "" },
};

