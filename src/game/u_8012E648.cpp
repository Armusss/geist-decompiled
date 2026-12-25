// u_8012E648.cpp (0x8012E648-0x80131704): weapon-object (Foe) behaviour states of the lbl_8039FF90 table.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): .data 0x8039FF90-0x8039FFD0 (state table), .sdata2
// 0x804D7948-0x804D79C0 (the next unit repeats 32767/0.0f/1.0f/1000.0f and the double), .sbss 0x804D4CF0. No string
// pool. Starts with fn_8012E648 (called only by fn_8012F350 here).

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4

extern "C" int rand();
extern "C" void* memset(void* dst, int value, unsigned long size);

// Weapon-object behaviour support (descriptive guesses; fields used by this file).
struct FoeBeh;
struct FoeData {
    int mode;        // 0x00
    int h4;          // 0x04
    int f8;          // 0x08
    float fC;        // 0x0C
    int f10;         // 0x10
    int f14;         // 0x14
    int f18;         // 0x18
    float f1C;       // 0x1C
    int count;       // 0x20: entries in ids
    float f24;       // 0x24
    int f28;         // 0x28
    int f2C;         // 0x2C
    int ids[4];      // 0x30: handles of the objects in range
};
struct FoeBeh {
    void (*notify)(u32 hash, void* obj); // 0x00
    u8 pad04[0xBC - 0x04];
    int fBC;         // 0xBC
    u8 padC0[0xD8 - 0xC0];
    void* cbD8;      // 0xD8
    u8 padDC[4];
    FoeData* data;   // 0xE0
    u8 padE4[0x1E8 - 0xE4];
    u8 zones[4];     // 0x1E8: zone list walked by the update
};
// Target slot of the owner (0xC bytes; the first word is the target handle).
struct FoeTargetSlot {
    int handle;
    int pad4[2];
};
// Type data of an actor; only the word the target test reads is named.
struct FoeKind {
    u8 pad00[0x174];
    u32 f174;        // 0x174
};
struct FoeObj {
    u8 pad00[0x24];
    IVec3 pos;       // 0x24: fixed-point position
    int (*handler)(int msg, void* data); // 0x30
    u8 pad34[4];
    int handle38;    // 0x38
    u8 pad3C[0x84 - 0x3C];
    Vec3 fpos;       // 0x84: float position
    u8 pad90[0xC4 - 0x90];
    FoeKind* kindC4; // 0xC4
    u8 padC8[0x130 - 0xC8];
    void* p130;      // 0x130
    u8 pad134[4];
    float dt138;     // 0x138
    u8 pad13C[0x140 - 0x13C];
    float f140;      // 0x140
    u8 pad144[0x1E4 - 0x144];
    FoeTargetSlot slots[4]; // 0x1E4
    u8 pad214[0x240 - 0x214];
    u8 follow[0x28]; // 0x240
    int f268;        // 0x268
    u8 pad26C[4];
    u8 cond[0x18];   // 0x270
    int f288;        // 0x288
    u8 pad28C[0x2AC - 0x28C];
    float f2AC;      // 0x2AC: steering scale
    u8 pad2B0[0x2C4 - 0x2B0];
    int cell2C4;     // 0x2C4: navigation cell the object is in
    u8 pad2C8[0x5B4 - 0x2C8];
    float f5B4;      // 0x5B4
    float f5B8;      // 0x5B8
    u8 pad5BC[0x5D0 - 0x5BC];
    int f5D0;        // 0x5D0
    u8 pad5D4[0x5EC - 0x5D4];
    FoeBeh* beh;     // 0x5EC
    u8 pad5F0[0x894 - 0x5F0];
    u8 pad894[4];    // 0x894
    u8 pad898[0x8B2 - 0x898];
    u16 h8B2;        // 0x8B2: with h8B4, the range OwnerValue is compared against
    u16 h8B4;        // 0x8B4
    u8 pad8B6[0x8F0 - 0x8B6];
    u32 f8F0;        // 0x8F0
    u8 pad8F4[0x900 - 0x8F4];
    float f900;      // 0x900: aim radius
};
extern "C" int fn_80162940(void* a, int b);
extern "C" void fn_800B6CAC(void* o, void* cb);
extern "C" void fn_800B6D04(void* o, void* cb);
extern "C" void fn_800BBCA8(void* o);
void ConditionUpdateBit(void* c, int bit, int on);
void RangeResetPending(void* c);
void FollowSetTargetObj(void* c, void* t);
extern "C" void fn_800BC56C(void* o, void* t);
extern "C" int fn_800BAF40(void* o);
extern "C" int fn_800B26B8(void* o);
extern "C" void fn_800B1AB8(float f, void* o, int r, int n);
void* VAlloc(int n);
struct FoeState {
    int (*enter)(FoeObj*, FoeBeh*);
    int (*exit)(FoeObj*, FoeBeh*);
    int (*update)(FoeObj*, FoeBeh*);
};
typedef int (*FoeStateFn)(FoeObj*, FoeBeh*);

extern "C" {
int fn_8012F350(FoeObj* o, FoeBeh* b);
int fn_8012FB54(FoeObj* o, FoeBeh* b);
int fn_8012FFCC(FoeObj* o, FoeBeh* b);
int fn_80130368(FoeObj* o, FoeBeh* b);
}
int FoeCheckDown(FoeObj* o, FoeBeh* b);
int FoeLeave(FoeObj* o, FoeBeh* b);
int FoeDetach(FoeObj* o);
int FoeReturnTrue();
int FoeEnterWait(FoeObj* o, FoeBeh* b);
int FoeEnterChase(FoeObj* o, FoeBeh* b);
int FoeEnterTrack(FoeObj* o, FoeBeh* b);
int FoeEnterAttack(FoeObj* o, FoeBeh* b);
int FoeEnterIdle(FoeObj* o, FoeBeh* b);

// The behaviour states (0x8039FF90).
FoeState lbl_8039FF90[5] = {
    { FoeEnterIdle, (FoeStateFn)FoeReturnTrue, FoeCheckDown },
    { FoeEnterAttack, (FoeStateFn)FoeDetach, fn_80130368 },
    { FoeEnterTrack, (FoeStateFn)FoeDetach, fn_8012FFCC },
    { FoeEnterChase, (FoeStateFn)FoeDetach, fn_8012FB54 },
    { FoeEnterWait, FoeLeave, fn_8012F350 },
};

void VFree(void* p);
struct Owner;
int OwnerId(Owner* o);
struct OwnerMsg {
    int pad0;
    int a;           // 0x04
    int b;           // 0x08
    u32 hash;        // 0x0C
};
struct ZoneList;
typedef int (*ZoneWalkFn)(u32, u32, float, int);
void ZoneWalkNodes(ZoneList* list, ZoneWalkFn fn, int arg);
int Fn800F8A98(u32 id);
int FollowLineCheckActorDist(void* a, void* b, float dist);
extern "C" int fn_802A1D04(void);

// Asks the target's 0x41E handler for the value stored under a name hash.
inline void QueryNameOut(int* out, int target, u32 hash) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

int HandleToPlayer(int handle);
int PlayerTeam(int player);

int FollowLineCheck(Actor* a, Actor* b);

// 0x8012E648: whether the object may go after `handle`: a live target (state 1) that is not the object itself,
// not a friend (except the listed cases in mode 3) and not already excluded by the 0x41E name queries.
extern "C" int fn_8012E648(FoeObj* o, int handle) {
    if (handle == OwnerId((Owner*)o)) {
        return 0;
    }
    Msg400 q;
    if (SendMsg(handle, 0x400, &q) != 0 && q.actor != 0 && q.state == 1) {
        if (PlayerTeam(HandleToPlayer(OwnerId((Owner*)o))) == PlayerTeam(HandleToPlayer(handle))) {
            if (PlayerTeam(HandleToPlayer(handle)) != -1 && fn_802A1D04() == 3) {
                int host;
                QueryNameOut(&host, handle, 0x00E321FA);
                if (host != -1) {
                    Msg400 q2;
                    memset(&q2, 0, sizeof(q2));
                    SendMsg(handle, 0x400, &q2);
                    if (q2.actor != 0) {
                        if ((int)((u32)handle >> 24) == 0x13) {
                            return *(int*)((u8*)((FoeObj*)q2.actor)->p130 + 0x10) != -1;
                        } else if ((int)((u32)handle >> 24) == 2) {
                            return *(int*)((u8*)q2.actor + 0x2794) != 0;
                        }
                    }
                } else {
                    return 0;
                }
            }
            return 0;
        }
        if (PlayerTeam(HandleToPlayer(handle)) == -1) {
            int value;
            QueryNameOut(&value, handle, 0xDC13F8AB);
            if (value != 0) {
                return 0;
            }
            int other;
            QueryNameOut(&other, handle, 0x6C47D293);
            if (other == -1) {
                QueryNameOut(&other, handle, 0x01E4326A);
            }
            if (other == -1) {
                return 0;
            }
            if (PlayerTeam(HandleToPlayer(OwnerId((Owner*)o))) == PlayerTeam(HandleToPlayer(other))) {
                return 0;
            }
        }
        // As compiled: a comparison result compared with a hash, so this never returns here.
        if ((o->f8F0 == o->kindC4->f174) == 0x9B934DE4) {
            return 1;
        }
        if (q.flags & 2) {
            return 1;
        }
    }
    return 0;
}

// Reply of message 0x400: the object and its handle.
struct FoeQuery {
    void* obj;       // 0x00
    int handle;      // 0x04
    int pad08[6];
};

// The approved FastSqrt asm block (as in u_800E0CB8): square root from the paired-single estimates, which C
// cannot produce. With it every function of the unit matches.
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        float y;
        register float t;
        asm {
            lfs t, x
            ps_rsqrte t, t
            ps_res t, t
            stfs t, y
        }
        r = y;
    }
    return r;
}

inline int FoeHasId(FoeObj* o, FoeBeh* b, int handle) {
    FoeData* d;
    int i;
    if (o == 0 || b == 0) {
        return 0;
    }
    d = b->data;
    for (i = 0; i < d->count; i++) {
        if (handle == d->ids[i]) {
            return 1;
        }
    }
    return 0;
}

inline void FoeAddId(FoeData* d, int handle) {
    if (d->count != 4) {
        d->ids[d->count] = handle;
        d->count++;
    }
}

inline int FoeRemoveId(FoeData* d, int handle) {
    int found = 0;
    int i;
    for (i = 0; i < d->count; i++) {
        if (handle == d->ids[i]) {
            found = 1;
        } else if (found) {
            d->ids[i - 1] = d->ids[i];
        }
    }
    if (found) {
        d->count--;
        d->ids[d->count] = -1;
        return 1;
    }
    return 0;
}

// Zone walk callback (placeholder name kept): keeps the list of objects of type 0xBE8E7AFD within 5500 units.
extern "C" int fn_8012E9C0(u32 kind, u32 node, float distSq, int arg) {
    FoeObj* o;
    FoeBeh* b;
    FoeQuery q;

    if (node == 0) {
        return 0;
    }
    o = (FoeObj*)arg;
    b = o->beh;
    q.obj = (void*)node;
    ((FoeObj*)node)->handler(0x400, &q);
    switch (kind) {
    case 0:
    case 1: {
        int name;
        QueryNameOut(&name, q.handle, 0x5C8F66F9);
        if (q.obj != 0 && name == 0xBE8E7AFD) {
            if (!FoeHasId(o, b, q.handle)) {
                if (FastSqrt(distSq) < 5500.0f && FollowLineCheck((Actor*)o, (Actor*)q.obj) != 0) {
                    FoeAddId(b->data, q.handle);
                }
            } else if (FastSqrt(distSq) > 5500.0f) {
                FoeRemoveId(b->data, q.handle);
            }
        }
        break;
    }
    case 2:
        break;
    }
    return 1;
}

float SegmentClosestSquaredDist(float* p1, float* p2, float* p3, float* p4, float* p5);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
class Actor;
void ActorGetMatrix(Mtx34* out, const Actor* actor);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);

// The swept segment ahead of the object and the closest target capsule found along it (the same layout as
// HazardAimSweep in u_80120D98.cpp).
struct FoeAimSweep {
    Vec3 start;    // 0x00
    Vec3 end;      // 0x0C
    Vec3 bottom;   // 0x18, capsule of the closest target
    Vec3 top;      // 0x24
    float radius;  // 0x30
    float t;       // 0x34, position of the closest point along the segment
    float dist;    // 0x38, its squared distance
};

// The point at `t` along a segment. The same block is expanded for the path and for the capsule, here and in
// HazardTargetAimDir (u_80120D98), which matches.
static inline void SegmentPoint(Vec3* out, const Vec3* from, const Vec3* to, float t) {
    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
    out->x *= t;
    out->y *= t;
    out->z *= t;
    out->x += from->x;
    out->y += from->y;
    out->z += from->z;
}

// Steering callback: sums a direction away from the listed objects ahead into `out` and returns the
// accumulated weight. Twin of HazardTargetAimDir (u_80120D98.cpp).
extern "C" float fn_8012EC3C(void* owner, Vec3* out) {
    int i;
    FoeObj* o = (FoeObj*)owner;
    FoeBeh* b = o->beh;
    FoeData* d = b->data;

    if (owner == 0 || out == 0) {
        return 0.0f;
    }
    if (d == 0) {
        return 0.0f;
    }
    if (d->count <= 0) {
        return 0.0f;
    }

    float weight = 0.0f;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;

    for (i = 0; i < d->count; i++) {
        FoeAimSweep sweep;
        Mtx34 matrix;
        Msg400 probe;
        Vec3 push;
        Vec3 bottom;
        Vec3 top;
        Vec3 near;
        Vec3 side;
        float t;

        sweep.dist = 999999.0f;
        sweep.t = 1.1f;
        sweep.radius = o->f900;
        sweep.start.x = (float)o->pos.x;
        sweep.start.y = (float)o->pos.y;
        sweep.start.z = (float)o->pos.z;
        sweep.end.x = ((Vec3*)o->follow)->x;
        sweep.end.y = ((Vec3*)o->follow)->y;
        sweep.end.z = ((Vec3*)o->follow)->z;
        sweep.end.x *= 5.0f;
        sweep.end.y *= 5.0f;
        sweep.end.z *= 5.0f;
        sweep.end.x = sweep.start.x + sweep.end.x;
        sweep.end.y = sweep.start.y + sweep.end.y;
        sweep.end.z = sweep.start.z + sweep.end.z;

        if (SendMsg(d->ids[i], 0x400, &probe) == 0) {
            if (FoeRemoveId(b->data, d->ids[i])) {
                i--;
                d->f24 = 5000.0f;
            }
            continue;
        }

        FoeObj* target = (FoeObj*)probe.actor;
        bottom.x = (float)target->pos.x;
        bottom.y = (float)target->pos.y;
        bottom.z = (float)target->pos.z;
        top.x = 0.0f;
        top.y = 0.0f;
        top.z = 0.0f;
        top.x = bottom.x + top.x;
        top.y = bottom.y + top.y;
        top.z = bottom.z + top.z;

        float dist = SegmentClosestSquaredDist(&sweep.start.x, &sweep.end.x, &bottom.x, &top.x, &t);
        float reach = 4500.0f + sweep.radius;
        reach *= reach;
        reach *= 1.5f;
        if (dist < reach && t < sweep.t && t > 0.0f) {
            sweep.t = t;
            sweep.dist = dist;
            sweep.bottom = bottom;
            sweep.top = top;
        }

        SegmentPoint(&near, &sweep.start, &sweep.end, sweep.t);
        SegmentPoint(&side, &sweep.bottom, &sweep.top, sweep.t);

        ActorGetMatrix(&matrix, (Actor*)o);
        fn_800A0030(&near, &matrix, &near);
        fn_800A0030(&side, &matrix, &side);

        push.x = 0.0f;
        push.y = 0.0f;
        push.z = 0.0f;
        float dy = side.y - near.y;
        if (dy > 5.0f) {
            push.y = -512.0f;
        } else if (dy < -5.0f) {
            push.y = 512.0f;
        }
        float dx = side.x - near.x;
        if (dx > 5.0f) {
            push.x = -512.0f;
        } else if (dx < -5.0f) {
            push.x = 512.0f;
        } else if (side.x < 0.0f) {
            push.x = 512.0f;
        } else {
            push.x = -512.0f;
        }
        fn_800A0168(&matrix, &matrix);
        fn_800A0030(&push, &matrix, &push);
        out->x += push.x;
        out->y += push.y;
        out->z += push.z;
        fn_800E1098(out, out, o->f2AC * o->dt138 / 1000.0f);

        if (sweep.t <= 0.2f) {
            weight += 1.0f;
        } else {
            weight += 0.2f + (0.8f - 0.8f * (sweep.t - 0.2f) / 0.8f);
        }
    }

    if (d->count > 0) {
        return weight;
    }
    return 0.0f;
}

void* FollowGetTargetObj(void* c);

// Steering callback (placeholder name kept): points `dir` from the followed target to the object, scaled by
// 200 * (1 - f5B4), and returns its weight.
extern "C" float fn_8012F210(FoeObj* o, Vec3* dir) {
    FoeObj* t;

    if (o == 0 || dir == 0) {
        return 0.0f;
    }
    void* follow = o->follow;
    void* cond = o->cond;
    if (o == 0 || follow == 0 || cond == 0 || o->p130 == 0) {
        return 0.0f;
    }
    t = (FoeObj*)FollowGetTargetObj(cond);
    if (o->beh->data == 0) {
        return 0.0f;
    }
    if (t == 0) {
        return 0.0f;
    }
    IVec3 d;
    d.x = o->pos.x - t->pos.x;
    d.y = o->pos.y - t->pos.y;
    d.z = o->pos.z - t->pos.z;
    dir->x = d.x;
    dir->y = d.y;
    dir->z = d.z;
    fn_800E1098(dir, dir, 200.0f * (1.0f - o->f5B4));
    return 0.7f;
}

extern "C" void fn_800B261C(void* o, int slot, FoeObj** target);
extern "C" int fn_800B1EF4(void* o, int slot);
extern "C" void fn_800B1F20(void* o, int slot);
extern "C" int fn_800B1ED4(void* o, int slot);
extern "C" int fn_800A1F94(u32 handle);
extern "C" void fn_80162610(void* o, void* state, int value);

extern "C" int fn_800BB218(FoeObj* o, int cell, Vec3* from, Vec3* to, FoeObj* self, float* frac, int* hit, int* part, float radius);
extern "C" int fn_800BF2D0(Vec3* pos);
extern "C" void fn_800BAFF8(void* o, Vec3* dir, int hit, int part, Vec3* to, float frac, float rest);
extern "C" void fn_800BC5A8(void* o, Vec3* pos);
extern "C" void fn_800CCA88(void* o, int* side);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800B2418(float time, void* o, int slot);
int MemFlagIsSet(void* flags, int bit);
float OwnerValue(Owner* owner, void* target);

// The one-time initialiser behind the guard byte at 0x804D4CF4; retail only stores 500 to 0x804D4CF0 and never
// reads it, so the name and the form of the initialiser are guesses.
inline int FoeDefaultWait() { return 500; }

// 0x8012F350: update of the wait state (4).
extern "C" int fn_8012F350(FoeObj* o, FoeBeh* b) {
    FoeObj* target;
    int slot;
    FoeData* d;
    int sameTeam = 0;
    Vec3 pos;
    Vec3 to;
    Vec3 dir;
    static int sWait = FoeDefaultWait();

    if (o == 0 || b == 0) {
        return 0;
    }
    d = b->data;
    if ((int)((u32)d->h4 >> 24) == 0x13 && fn_800A1F94(d->h4) == 0) {
        d->h4 = -1;
        RangeResetPending(o->cond);
        return 1;
    }
    target = (FoeObj*)FollowGetTargetObj(o->cond);
    if (fn_80162940(o->pad894, 0x1000) != 0) {
        b->notify(0xE929ADB6, o);
        return 1;
    }
    OwnerValue((Owner*)o, target);
    slot = fn_800B26B8(o);
    FoeObj* hit;
    fn_800B261C(o, slot, &hit);
    if (slot < 4 && fn_800B1EF4(o, slot) == 0 && hit != 0 && fn_8012E648(o, hit->handle38) != 0) {
        Msg400 q;
        int other;

        q.actor = (Actor*)hit;
        hit->handler(0x400, &q);
        QueryNameOut(&other, hit->handle38, 0x6C47D293);
        fn_800B1F20(o, slot);
        if (!(fn_800B1ED4(o, slot) & 0x80) && (other == -1 || (int)((u32)other >> 24) != 1)) {
            fn_800B1AB8(-1.0f, o, slot, 1);
        }
        if (fn_800B1ED4(o, slot) & 0x80) {
            b->notify(0x7A16C04F, o);
        } else {
            int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
            int enemy = PlayerTeam(HandleToPlayer(q.ownerId));
            if (enemy != team) {
                d->f10 = q.ownerId;
                if (slot == 1) {
                    b->notify(0x64F367A2, o);
                } else if (slot == 2) {
                    b->notify(0x5A19E256, o);
                }
            } else {
                if (slot == 1) {
                    b->notify(0xBEDCE15E, o);
                } else if (slot == 2) {
                    b->notify(0xCD30830A, o);
                }
                return 1;
            }
        }
    }
    if (fn_8012E648(o, d->h4) == 0) {
        d->h4 = -1;
        b->notify(0x30A0D567, o);
        return 1;
    }
    if (FollowLineCheckActorDist(o, target, 0.8f) == 0) {
        return 1;
    }
    if (fn_80162940(o->pad894, 0x80) != 0 || fn_80162940(o->pad894, 0x800) != 0) {
        return 1;
    }
    if (fn_802A1D04() == 3) {
        int team = PlayerTeam(HandleToPlayer(d->h4));
        int mine = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
        if (mine == team) {
            sameTeam = 1;
        }
    }
    if (fn_80162940(o->pad894, 2) != 0 && fn_80162940(o->pad894, 8) != 0 &&
        (o->f5B8 > (float)rand() / 32767.0f || sameTeam)) {
        fn_80162610(o, o->pad894, 2);
    } else if (!sameTeam && fn_80162940(o->pad894, 1) != 0 && fn_80162940(o->pad894, 4) != 0) {
        fn_80162610(o, o->pad894, 1);
    }
    if (fn_80162940(o->pad894, 0x40) != 0 || fn_80162940(o->pad894, 0x400) != 0) {
        dir.x = (float)target->pos.x;
        dir.y = (float)target->pos.y;
        dir.z = (float)target->pos.z;
        dir.x = o->fpos.x - dir.x;
        dir.y = o->fpos.y - dir.y;
        dir.z = o->fpos.z - dir.z;
        fn_800E1098(&dir, &dir, 2000.0f);
        to.x = dir.x + o->fpos.x;
        to.y = dir.y + o->fpos.y;
        to.z = dir.z + o->fpos.z;
        int hitA;
        int hitB;
        float frac;
        if (fn_800BB218(o, o->cell2C4, &o->fpos, &to, o, &frac, &hitA, &hitB, o->f900) != 0) {
            float rest = fn_800E1020(&dir);
            rest *= 1.0f - frac;
            fn_800BAFF8(o, &dir, hitA, hitB, &to, frac, rest);
        }
        int cell = fn_800BF2D0(&o->fpos);
        int other = fn_800BF2D0(&to);
        if (other == cell) {
            fn_800BC5A8(o, &to);
            o->f288 = 3;
            ConditionUpdateBit(o->cond, 0x1D, 1);
        }
    } else if (fn_800BAF40(o) != -1) {
        float value = OwnerValue((Owner*)o, target);
        if (o->f140 >= 500.0f) {
            ConditionUpdateBit(o->cond, 0x1D, 0);
            fn_800BBCA8(o);
        }
        if (MemFlagIsSet(o->cond, 0x1D) != 0 && value > (float)o->h8B2 && value < (float)o->h8B4) {
            ConditionUpdateBit(o->cond, 0x1D, 0);
            fn_800BBCA8(o);
        }
    } else {
        pos.x = (float)target->pos.x;
        pos.y = (float)target->pos.y;
        pos.z = (float)target->pos.z;
        int cell = fn_800BF2D0(&pos);
        int other = fn_800BF2D0(&o->fpos);
        if (other == cell) {
            d->fC -= o->dt138;
            if (d->fC < 0.0f) {
                d->f8 = 0;
                fn_800CCA88(o, &d->f8);
                d->fC = 1000.0f * ((float)rand() / 32767.0f) + 500.0f;
            }
        }
    }
    if (fn_800BAF40(o) == -1) {
        ConditionUpdateBit(o->cond, 0x17, 0);
        ConditionUpdateBit(o->cond, 0x1D, 0);
    }
    fn_800B2418(5000.0f, o, slot);
    return 0;
}

// Use the ability of the current slot on its target.
// Evidence for the helper: the same 0x1F8-byte block is in fn_8012FB54 and fn_8012FFCC.
static inline void FoeUseSlot(FoeObj* o, FoeBeh* b, FoeData* d, Msg400& q, int slot) {
    FoeObj* target;

    fn_800B261C(o, slot, &target);
    if (slot < 4 && fn_800B1EF4(o, slot) == 0 && target != 0 && fn_8012E648(o, target->handle38) != 0) {
        q.actor = (Actor*)target;
        target->handler(0x400, &q);
        if (q.state != 0 && b->fBC != -1 && (q.flags & 2)) {
            int host;
            QueryNameOut(&host, target->handle38, 0x6C47D293);
            fn_800B1F20(o, slot);
            if (!(fn_800B1ED4(o, slot) & 0x80) && (host == -1 || (int)((u32)host >> 24) != 1)) {
                fn_800B1AB8(-1.0f, o, slot, 1);
            }
            if (fn_800B1ED4(o, slot) & 0x80) {
                b->notify(0x7A16C04F, o);
            } else {
                int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
                int enemy = PlayerTeam(HandleToPlayer(q.ownerId));
                if (enemy != team) {
                    d->f10 = q.ownerId;
                    if (slot == 1) {
                        b->notify(0x64F367A2, o);
                    } else if (slot == 2) {
                        b->notify(0x5A19E256, o);
                    }
                } else {
                    if (slot == 1) {
                        b->notify(0xBEDCE15E, o);
                    } else if (slot == 2) {
                        b->notify(0xCD30830A, o);
                    }
                }
            }
        }
    }
}

// 0x8012FB54: update of the chase state (3).
extern "C" int fn_8012FB54(FoeObj* o, FoeBeh* b) {
    if (o == 0 || b == 0) {
        return 0;
    }
    int slot;
    FoeData* d = b->data;
    Msg400 q;

    while (d->count > 0) {
        if (SendMsg(d->ids[0], 0x400, &q) == 1) {
            FollowSetTargetObj(o->cond, q.actor);
            break;
        }
        if (!FoeRemoveId(b->data, d->ids[0])) {
            RangeResetPending(o->cond);
            return 1;
        }
    }
    if (fn_80162940(o->pad894, 0x1000) != 0) {
        b->notify(0xE929ADB6, o);
        return 1;
    }
    slot = fn_800B26B8(o);
    FoeUseSlot(o, b, d, q, slot);
    if (d->h4 == -1) {
        return 1;
    }
    if (d->count <= 0) {
        return 1;
    }
    if (fn_80162940(o->pad894, 2) != 0 && fn_80162940(o->pad894, 8) != 0 &&
        o->f5B8 > (float)rand() / 32767.0f) {
        fn_80162610(o, o->pad894, 2);
    } else if (fn_80162940(o->pad894, 1) != 0 && fn_80162940(o->pad894, 4) != 0) {
        fn_80162610(o, o->pad894, 1);
    }
    if ((d->f24 -= o->dt138) < 0.0f) {
        d->f24 = 5000.0f;
        return 1;
    }
    return 0;
}

// 0x8012FFCC: update of the track state (2).
extern "C" int fn_8012FFCC(FoeObj* o, FoeBeh* b) {
    if (o == 0 || b == 0) {
        return 0;
    }
    int slot;
    FoeData* d = b->data;
    if ((int)((u32)d->h4 >> 24) == 0x13 && fn_800A1F94(d->h4) == 0) {
        d->h4 = -1;
        RangeResetPending(o->cond);
        return 1;
    }
    if (fn_80162940(o->pad894, 0x1000) != 0) {
        b->notify(0xE929ADB6, o);
        return 1;
    }
    if (FollowGetTargetObj(o->cond) == 0) {
        return 1;
    }
    Msg400 q;
    SendMsg(d->h4, 0x400, &q);
    FollowSetTargetObj(o->cond, q.actor);
    slot = fn_800B26B8(o);
    FoeUseSlot(o, b, d, q, slot);
    if (d->h4 == -1) {
        return 1;
    }
    if (d->count <= 0) {
        fn_800B6CAC(o, (void*)fn_8012EC3C);
        return 1;
    }
    if ((d->f24 -= o->dt138) < 0.0f) {
        return 1;
    }
    if (fn_800BAF40(o) == -1) {
        b->notify(0xACBEC0A8, o);
    }
    return 0;
}

extern "C" void fn_800B4C50(Vec3* pos, int actor, int priority, u32 flags, float value, float radius);
// 0x80130368: update of the attack state: uses the object's weapon slot on the target it finds, then keeps
// following the current target
extern "C" int fn_80130368(FoeObj* o, FoeBeh* b) {
    if (o == 0) {
        return 0;
    }
    int slot;
    FoeData* d = b->data;
    if ((int)((u32)d->h4 >> 24) == 0x13 && fn_800A1F94(d->h4) == 0) {
        d->h4 = -1;
        RangeResetPending(o->cond);
        return 1;
    }
    FoeObj* target = (FoeObj*)FollowGetTargetObj(o->cond);
    if (fn_80162940(o->pad894, 0x1000) != 0) {
        b->notify(0xE929ADB6, o);
        return 1;
    }
    d->f1C -= o->dt138;
    if (d->f1C <= 0.0f) {
        fn_800B4C50(&o->fpos, o->handle38, 1, 0, 1000.0f, 32000.0f);
    }
    slot = fn_800B26B8(o);
    FoeObj* hit;
    fn_800B261C(o, slot, &hit);
    if (slot < 4 && fn_800B1EF4(o, slot) == 0) {
        if (hit != 0 && fn_8012E648(o, hit->handle38) != 0) {
            Msg400 q;
            int other;

            q.actor = (Actor*)hit;
            hit->handler(0x400, &q);
            QueryNameOut(&other, hit->handle38, 0x6C47D293);
            fn_800B1F20(o, slot);
            if (!(fn_800B1ED4(o, slot) & 0x80) && (other == -1 || (int)((u32)other >> 24) != 1)) {
                fn_800B1AB8(-1.0f, o, slot, 1);
            }
            if (fn_800B1ED4(o, slot) & 0x80) {
                b->notify(0x7A16C04F, o);
            } else {
                int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
                int enemy = PlayerTeam(HandleToPlayer(q.ownerId));
                if (enemy != team) {
                    d->f10 = q.ownerId;
                    if (slot == 1) {
                        b->notify(0x64F367A2, o);
                    } else if (slot == 2) {
                        b->notify(0x5A19E256, o);
                    }
                } else if (slot == 1) {
                    b->notify(0xBEDCE15E, o);
                } else if (slot == 2) {
                    b->notify(0xCD30830A, o);
                }
            }
        } else if (d->f1C <= 0.0f && slot == 3) {
            b->notify(0x3529A482, o);
            fn_800B1F20(o, slot);
            d->f1C = 10000.0f;
        }
    }
    {
        Msg400 q;
        q.actor = (Actor*)target;
        target->handler(0x400, &q);
    }
    if (d->h4 == -1) {
        return 1;
    }
    if (target == 0 || fn_8012E648(o, target->handle38) == 0) {
        b->notify(0x30A0D567, o);
        return 1;
    }
    if (d->count > 0) {
        return 1;
    }
    Vec3 pos;
    pos.x = (float)target->pos.x;
    pos.y = (float)target->pos.y;
    pos.z = (float)target->pos.z;
    if (FollowLineCheckActorDist(o, target, 1.0f) != 0) {
        d->f1C = 10000.0f;
        ConditionUpdateBit(o->cond, 4, 1);
        float value = OwnerValue((Owner*)o, target);
        int sameTeam = 0;
        if (fn_802A1D04() == 3) {
            int team = PlayerTeam(HandleToPlayer(d->h4));
            int mine = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
            if (mine == team) {
                sameTeam = 1;
            }
        }
        if ((d->f2C & 1) || o->f5B8 > (float)rand() / 32767.0f || sameTeam) {
            if (!(d->f2C & 2) && fn_80162940(o->pad894, 2) != 0 && fn_80162940(o->pad894, 8) != 0) {
                fn_80162610(o, o->pad894, 2);
                if (o->f5B8 > (float)rand() / 32767.0f) {
                    return 1;
                }
            }
        } else if (!(d->f2C & 1) && fn_80162940(o->pad894, 1) != 0 && fn_80162940(o->pad894, 4) != 0) {
            fn_80162610(o, o->pad894, 1);
            if (o->f5B8 > (float)rand() / 32767.0f) {
                return 1;
            }
        }
        if (value < 4000.0f) {
            return 1;
        }
    } else {
        float frac;
        int hitA;
        int hitB;
        if (fn_800BB218(o, o->cell2C4, &o->fpos, &pos, o, &frac, &hitA, &hitB, o->f900) == 0 &&
            o->cell2C4 == fn_800BF2D0(&pos)) {
            b->notify(0xACBEC0A8, o);
            return 1;
        }
        if (fn_80162940(o->pad894, 0x10) != 0 && o->f5D0 != 0 && o->f5B8 > (float)rand() / 32767.0f) {
            fn_80162610(o, o->pad894, 3);
        } else if (fn_80162940(o->pad894, 0x20) != 0 && o->f5D0 != 0 && o->f5B8 > (float)rand() / 32767.0f) {
            fn_80162610(o, o->pad894, 4);
        }
    }
    if (fn_800BAF40(o) == -1) {
        b->notify(0xACBEC0A8, o);
    }
    return 0;
}

int FoeCheckDown(FoeObj* o, FoeBeh* b) {
    int r;
    if (o == 0) {
        r = 0;
    } else {
        FoeData* d = b->data;
        if (fn_80162940(o->pad894, 0x1000) != 0) {
            b->notify(0xE929ADB6, o);
            r = 1;
        } else if (d->h4 != -1) {
            r = 1;
        } else {
            b->notify(0xACBEC0A8, o);
            r = 1;
        }
    }
    return r;
}

int FoeLeave(FoeObj* o, FoeBeh* b) {
    FoeData* d = b->data;
    if (d->f14 != 0) {
        fn_800B6CAC(o, (void*)fn_8012F210);
        d->f14 = 0;
    }
    ConditionUpdateBit(o->cond, 0x17, 0);
    RangeResetPending(o->cond);
    return 1;
}

int FoeDetach(FoeObj* o) {
    fn_800BBCA8(o);
    fn_800B6CAC(o, (void*)fn_8012EC3C);
    return 1;
}

int FoeReturnTrue() {
    return 1;
}

int FoeEnterWait(FoeObj* o, FoeBeh* b) {
    FoeData* d;
    int msg[8];
    if (o == 0) {
        return 0;
    }
    {
        d = b->data;
        d->mode = 4;
        d->f8 = 0;
        d->fC = 1000.0f * ((float)rand() / 32767.0f) + 500.0f;
        d->f10 = -1;
        d->f14 = 0;
        SendMsg(d->h4, 0x400, msg);
        FollowSetTargetObj(o->cond, (void*)msg[0]);
        ConditionUpdateBit(o->cond, 4, 1);
        ConditionUpdateBit(o->cond, 3, 1);
        o->f288 = 3;
    }
    return 1;
}

int FoeEnterChase(FoeObj* o, FoeBeh* b) {
    float t = 3000.0f;
    if (o == 0) {
        return 0;
    }
    int msg[8];
    FoeData* d = b->data;
    d->mode = 3;
    d->f10 = -1;
    d->f24 = t;
    RangeResetPending(o->cond);
    ConditionUpdateBit(o->cond, 3, 1);
    ConditionUpdateBit(o->cond, 4, 1);
    o->f288 = 0;
    if (SendMsg(d->ids[0], 0x400, msg) != 0) {
        FollowSetTargetObj(o->cond, (void*)msg[0]);
    }
    return 1;
}

int FoeEnterTrack(FoeObj* o, FoeBeh* b) {
    float t = 5000.0f;
    if (o == 0 || b == 0) {
        return 0;
    }
    int msg[8];
    FoeData* d = b->data;
    d->mode = 2;
    d->f10 = -1;
    d->f24 = t;
    ConditionUpdateBit(o->cond, 3, 1);
    ConditionUpdateBit(o->cond, 4, 1);
    o->f288 = 3;
    RangeResetPending(o->cond);
    if (SendMsg(d->ids[0], 0x400, msg) != 0) {
        FollowSetTargetObj(o->cond, (void*)msg[0]);
        fn_800B6CAC(o, (void*)fn_8012EC3C);
        fn_800B6D04(o, (void*)fn_8012EC3C);
    }
    return 1;
}

int FoeEnterAttack(FoeObj* o, FoeBeh* b) {
    float t = 10000.0f;
    if (o == 0) {
        return 0;
    }
    int msg[8];
    FoeData* d = b->data;
    d->mode = 1;
    d->f1C = t;
    SendMsg(d->h4, 0x400, msg);
    FollowSetTargetObj(o->cond, (void*)msg[0]);
    ConditionUpdateBit(o->cond, 4, 0);
    ConditionUpdateBit(o->cond, 3, 1);
    o->f288 = 3;
    fn_800BC56C(o, (void*)msg[0]);
    int r = fn_800BAF40(o);
    if (r == -1) {
        r = fn_800B26B8(o);
        if (r != 4) {
            fn_800B1AB8(1000.0f, o, r, 5);
            b->notify(0x30A0D567, o);
        }
    }
    return 1;
}

int FoeEnterIdle(FoeObj* o, FoeBeh* b) {
    if (o == 0) {
        return 0;
    }
    b->data->mode = 0;
    ConditionUpdateBit(o->cond, 4, 0);
    ConditionUpdateBit(o->cond, 3, 1);
    o->f288 = 3;
    return 1;
}

// Message handler (placeholder name kept: u_80116B28's behaviour table references it): a 0xC14 notice that the
// object with handle data[2] went away clears the target slots and tells the owner.
extern "C" int fn_80131004(int msg, int* p) {
    int sender;
    FoeObj* o = (FoeObj*)p[0];
    switch (msg) {
    case 0xC14: {
        FoeData* d;
        FoeBeh* b = o->beh;
        d = b->data;
        switch (p[3]) {
        case 0x1FF464: {
            if (p[2] == d->h4) {
                o->slots[0].handle = -1;
                o->slots[1].handle = -1;
                o->slots[2].handle = -1;
                o->slots[3].handle = -1;
                d->h4 = -1;
                b->notify(0xBAB106C1, o);
            } else if (p[2] == d->f10) {
                d->f10 = -1;
            }
            sender = p[2];
            int id = OwnerId((Owner*)o);
            int target = OwnerId((Owner*)o);
            if (target != -1) {
                OwnerMsg m;
                m.b = id;
                m.hash = 0x8140BB1F;
                m.a = sender;
                SendMsg(target, 0xC14, &m);
            }
            return 1;
        }
        }
        return 0;
    }
    }
    return 0;
}

// Property access (placeholder name kept: u_80116B28 references it): set == 0 writes, otherwise reads.
extern "C" int fn_80131118(void* sub, int msg, int v, int set) {
    FoeData* d = ((FoeBeh*)sub)->data;
    if (set == 0) {
        switch (msg) {
        case 0x315C41D:
        case -0x45DC69E:
            d->h4 = *(int*)v;
            QueryNameOut(&d->f28, d->h4, 0x1C1A4CC9);
            return 1;
        case 0x4D4915E6:
            d->f10 = *(int*)v;
        case 0x4A6C281E:
            if (v == 0) {
                d->f2C |= 1;
            } else {
                d->f2C &= ~1;
            }
        case 0x99A725C:
            if (v == 0) {
                d->f2C |= 2;
            } else {
                d->f2C &= ~2;
            }
            break;
        }
        return 0;
    } else {
        switch (msg) {
        case 0x315C41D:
        case -0x45DC69E:
            *(int*)v = d->h4;
            return 1;
        case 0x4D4915E6:
            *(int*)v = d->f10;
            break;
        }
    }
    return 0;
}

// Which state the object should be in next (0 idle, 1 attack, 2 track, 3 chase, 4 wait).
inline int FoePickState(FoeObj* o, FoeBeh* b) {
    FoeData* d;
    int next;

    if (o == 0) {
        next = 0;
    } else {
        d = b->data;
        if (d->h4 != -1) {
            MsgResult m;
            SendMsg(d->h4, 0x400, &m);
            if (fn_80162940(o->pad894, 0x80) != 0 || fn_80162940(o->pad894, 0x800) != 0) {
                if (d->count > 0) {
                    int kind;
                    QueryNameOut(&kind, OwnerId((Owner*)o), 0xDFF3097A);
                    if (kind != Fn800F8A98(0x5FC4CF74) && kind != Fn800F8A98(0x78DE5990) && d->f24 < 0.0f) {
                        next = 3;
                    } else {
                        next = 2;
                    }
                } else {
                    next = 1;
                }
            } else if (FollowLineCheckActorDist(o, m.p, 1.0f) == 0) {
                next = 1;
            } else {
                next = 4;
            }
        } else {
            next = 0;
        }
    }
    return next;
}

// Per-frame update (placeholder name kept: u_80116B28 references it).
extern "C" int fn_801312E0(FoeObj* o, void* p) {
    FoeBeh* b;
    FoeData* d;
    int next;

    if (o == 0) {
        return 0;
    }
    b = (FoeBeh*)p;
    d = b->data;
    if ((b->fBC == -1 && d->f18 != 1) || (b->fBC != -1 && (d->f18 & 2) == 0)) {
        return 0;
    }
    if (fn_802A1D04() == 3) {
        int name;
        QueryNameOut(&name, d->h4, 0x1C1A4CC9);
        if (name != d->f28) {
            return 0;
        }
    }
    ZoneWalkNodes((ZoneList*)b->zones, (ZoneWalkFn)fn_8012E9C0, (int)o);
    if (lbl_8039FF90[d->mode].update(o, b) != 0) {
        next = FoePickState(o, b);
        if (lbl_8039FF90[d->mode].exit(o, b) != 0) {
            lbl_8039FF90[next].enter(o, b);
        }
    }
    return 1;
}

void FoeFree(FoeObj* o, FoeBeh* b) {
    if (o != 0) {
        VFree(b->data);
        fn_800B6CAC(o, (void*)fn_8012F210);
        fn_800B6CAC(o, (void*)fn_8012EC3C);
    }
}

void FoeInit(FoeObj* o, void* p) {
    if (o != 0) {
        FoeBeh* b = (FoeBeh*)p;
        FoeData* d = (FoeData*)VAlloc(0x40);
        if (d == 0) {
            b->data = 0;
        } else {
            b->cbD8 = (void*)fn_801312E0;
            float attack = 10000.0f;
            b->data = d;
            float track = 5000.0f;
            d->mode = 0;
            d->h4 = -1;
            d->f8 = 0;
            d->f10 = -1;
            d->f14 = 0;
            d->f18 = (b->fBC == -1) ? 1 : 2;
            d->f1C = attack;
            d->count = 0;
            d->f24 = track;
            d->f28 = -1;
            d->f2C = 0;
            d->ids[0] = -1;
            d->ids[1] = -1;
            d->ids[2] = -1;
            d->ids[3] = -1;
            fn_800BBCA8(o);
            RangeResetPending(o->cond);
            lbl_8039FF90[d->mode].enter(o, b);
        }
    }
}
