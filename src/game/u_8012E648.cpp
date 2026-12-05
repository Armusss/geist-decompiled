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
struct FoeObj {
    u8 pad00[0x24];
    IVec3 pos;       // 0x24: fixed-point position
    int (*handler)(int msg, void* data); // 0x30
    u8 pad34[0x130 - 0x34];
    void* p130;      // 0x130
    u8 pad134[0x1E4 - 0x134];
    FoeTargetSlot slots[4]; // 0x1E4
    u8 pad214[0x240 - 0x214];
    u8 follow[0x28]; // 0x240
    int f268;        // 0x268
    u8 pad26C[4];
    u8 cond[0x18];   // 0x270
    int f288;        // 0x288
    u8 pad28C[0x5B4 - 0x28C];
    float f5B4;      // 0x5B4
    u8 pad5B8[0x5EC - 0x5B8];
    FoeBeh* beh;     // 0x5EC
    u8 pad5F0[0x894 - 0x5F0];
    u8 pad894[4];    // 0x894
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
extern FoeState lbl_8039FF90[];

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

// TODO (not drafted yet, 0x378 bytes at 0x8012E648): game logic
extern "C" void fn_8012E648();

int FollowLineCheck(void* a, void* b);

// Reply of message 0x400: the object and its handle.
struct FoeQuery {
    void* obj;       // 0x00
    int handle;      // 0x04
    int pad08[6];
};

// C stand-in for the approved FastSqrt asm block (ps_rsqrte/ps_res), which may only be used once the whole
// unit matches.
inline float FoeSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = (float)__fres((float)__frsqrte(x));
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

inline void FoeRemoveId(FoeData* d, int handle) {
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
    }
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
                if (FoeSqrt(distSq) < 5500.0f && FollowLineCheck(o, q.obj) != 0) {
                    FoeAddId(b->data, q.handle);
                }
            } else if (FoeSqrt(distSq) > 5500.0f) {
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

// TODO (not drafted yet, 0x5D4 bytes at 0x8012EC3C): game logic
extern "C" void fn_8012EC3C();

void* FollowGetTargetObj(void* c);
void fn_800E1098(Vec3* out, Vec3* in, float length);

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

// TODO (not drafted yet, 0x804 bytes at 0x8012F350): game logic
extern "C" void fn_8012F350();

// TODO (not drafted yet, 0x478 bytes at 0x8012FB54): game logic
extern "C" void fn_8012FB54();

// TODO (not drafted yet, 0x39C bytes at 0x8012FFCC): game logic
extern "C" void fn_8012FFCC();

// TODO (not drafted yet, 0x76C bytes at 0x80130368): game logic
extern "C" void fn_80130368();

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
