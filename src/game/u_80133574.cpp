// u_80133574.cpp (0x80133574-0x80134164): gun-object behaviour states of the gGunStates table.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): .data 0x803A0090-0x803A00D0 (state table; its last entry is
// fn_80133574), .sdata2 0x804D7A20-0x804D7A38 (repeats the previous unit's double and 1000.0f; the next unit
// repeats its 32767). No string pool.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4

struct FoeObj {
    u8 pad00[0x38];
    int handle;      // 0x38
    u8 pad3C[0x268 - 0x3C];
    int f268;        // 0x268
    u8 pad26C[4];
    u8 cond[0x18];   // 0x270
    int f288;        // 0x288
    u8 pad28C[0x5B8 - 0x28C];
    float f5B8;      // 0x5B8
    u8 pad5BC[0x894 - 0x5BC];
    u8 anim[4];      // 0x894
};

// An object that answers message 0x400 through its handler (only the handler is used here).
struct GunTarget {
    u8 pad00[0x30];
    int (*handler)(int msg, void* data);  // 0x30
};

// Reply of message 0x400.
struct GunQuery {
    GunTarget* obj;  // 0x00
    int handle;      // 0x04
    int pad08[4];
    int flags;       // 0x18
    int pad1C;
};
extern "C" void fn_800BBCA8(void* o);
void ConditionUpdateBit(void* c, int bit, int on);
void RangeResetPending(void* c);
void FollowSetTargetObj(void* c, void* t);
extern "C" void fn_800BC56C(void* o, void* t);
void* VAlloc(int n);
struct Owner;
int OwnerId(Owner* o);
struct OwnerMsg {
    int pad0;
    int a;           // 0x04
    int b;           // 0x08
    u32 hash;        // 0x0C
};
struct GunData {
    int mode;        // 0x00
    int h4;          // 0x04
    float f8;        // 0x08
    int hC;          // 0x0C
    int f10;         // 0x10
    int f14;         // 0x14
};
struct GunBeh {
    int (*notify)(u32 hash, FoeObj* o);  // 0x00
    u8 pad04[0xBC - 0x04];
    int fBC;         // 0xBC
    u8 padC0[0xD8 - 0xC0];
    void* cbD8;      // 0xD8
    u8 padDC[4];
    GunData* data;   // 0xE0
};
struct GunState {
    int (*enter)(FoeObj*, GunBeh*);
    int (*exit)(FoeObj*, GunBeh*);
    int (*update)(FoeObj*, GunBeh*);
};
extern GunState gGunStates[];
extern "C" float fn_800AA050(void* a, void* b);
extern "C" int rand(void);
extern "C" int fn_800B26B8(FoeObj* o);
extern "C" int fn_800BAF40(FoeObj* o);
extern "C" int fn_800A1F94(int handle);
extern "C" int fn_80162940(void* anim, int bit);
extern "C" void fn_80162610(FoeObj* o, void* anim, int which);
extern "C" void fn_800CCFE8(FoeObj* o, int* timer, int ms);
extern "C" void fn_800B261C(FoeObj* o, int type, GunTarget** out);
extern "C" int fn_800B1EF4(FoeObj* o, int type);
extern "C" void fn_800B1F20(FoeObj* o, int type);
extern "C" int fn_800B22F8(FoeObj* o, int type);
extern "C" int fn_800B2454(FoeObj* o, int type);
float OwnerValue(Owner* o, void* target);
void* FollowGetTargetObj(void* c);
int HandleToPlayer(int handle);
int PlayerTeam(int player);

void VFree(void* p);

// State 4 (track) update: stays while the tracked object is closer than the range; afterwards
// falls back to following (3) or idle (0).
int GunUpdateTrack(FoeObj* o, GunBeh* b) {
    GunData* d;
    int msg[8];

    if (o == 0) {
        return 0;
    }
    d = b->data;
    SendMsg(d->h4, 0x400, msg);
    fn_800B26B8(o);
    if (d->h4 == -1) {
        return 1;
    }
    if (OwnerValue((Owner*)o, (void*)msg[0]) < d->f8) {
        return 1;
    }
    if (fn_800BAF40(o) == -1) {
        FollowSetTargetObj(o->cond, 0);
        o->f288 = 0;
    } else {
        o->f288 = 3;
    }
    return 0;
}

int GunReturnFalse_80133634() {
    return 0;
}

int GunReturnFalse_8013363C() {
    return 0;
}

// State 1 (follow) update.
int GunUpdateFollow(FoeObj* o, GunBeh* b) {
    GunData* d;
    GunTarget* t;
    GunQuery q;

    if (o == 0) {
        return 0;
    }
    d = b->data;
    if ((int)((u32)d->hC >> 24) == 0x13 && fn_800A1F94(d->hC) == 0) {
        d->hC = -1;
        RangeResetPending(o->cond);
        return 1;
    }
    t = (GunTarget*)FollowGetTargetObj(o->cond);
    q.obj = t;
    t->handler(0x400, &q);
    if (d->hC == -1) {
        return 1;
    }
    if ((b->fBC != -1 && q.flags == 1) || (b->fBC == -1 && (q.flags & 2))) {
        d->hC = -1;
        o->f268 = 4;
        return 1;
    }
    if (fn_80162940(o->anim, 0x1000)) {
        b->notify(0xE929ADB6, o);
    } else if (fn_80162940(o->anim, 2) && fn_80162940(o->anim, 8) && o->f5B8 > rand() / 32767.0f) {
        fn_80162610(o, o->anim, 2);
    } else if (fn_80162940(o->anim, 1) && fn_80162940(o->anim, 4)) {
        fn_80162610(o, o->anim, 1);
    }
    fn_800CCFE8(o, &d->f10, 500);
    if (OwnerValue((Owner*)o, t) > 10000.0f) {
        d->hC = -1;
        o->f268 = 4;
        return 1;
    }
    return 0;
}

// State 0 (idle) update: picks up an enemy the sensors report, else keeps watching the
// tracked object.
int GunUpdateIdle(FoeObj* o, GunBeh* b) {
    int type;
    GunData* d;
    GunTarget* target;
    GunQuery q1;
    GunQuery q2;
    int msg[8];

    if (o == 0) {
        return 0;
    }
    d = b->data;
    type = fn_800B26B8(o);
    fn_800B261C(o, type, &target);
    if (type < 4) {
        if (fn_800B1EF4(o, type) == 0) {
            if (target != 0) {
                q1.obj = target;
                target->handler(0x400, &q1);
                if (q1.handle != d->hC && q1.handle != d->h4 && q1.handle != o->handle) {
                    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
                    int other = PlayerTeam(HandleToPlayer(q1.handle));
                    if (other != team &&
                        ((b->fBC != -1 && (q1.flags & 2)) || (b->fBC == -1 && q1.flags == 1)) &&
                        OwnerValue((Owner*)o, target) < 10000.0f) {
                        fn_800B1F20(o, type);
                        d->hC = q1.handle;
                        o->f268 = fn_800B22F8(o, type);
                        return 1;
                    }
                } else if (q1.handle == o->handle) {
                    fn_800B1F20(o, type);
                }
            }
        } else if (fn_800B2454(o, type) != 0) {
            if (target != 0) {
                q2.obj = target;
                target->handler(0x400, &q2);
                if (q2.handle != d->hC && q2.handle != d->h4 && q2.handle != o->handle) {
                    int team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)o)));
                    int other = PlayerTeam(HandleToPlayer(q2.handle));
                    if (other != team &&
                        ((b->fBC != -1 && (q2.flags & 2)) || (b->fBC == -1 && q2.flags == 1)) &&
                        OwnerValue((Owner*)o, target) < 10000.0f) {
                        fn_800B1F20(o, type);
                        d->hC = q2.handle;
                        o->f268 = fn_800B22F8(o, type);
                        return 1;
                    }
                }
            }
        }
    }
    if (d->hC != -1) {
        return 1;
    }
    SendMsg(d->h4, 0x400, msg);
    if (d->h4 != -1 && OwnerValue((Owner*)o, (void*)msg[0]) > d->f8) {
        return 1;
    }
    return 0;
}

int GunDetach(FoeObj* o) {
    fn_800BBCA8(o);
    return 1;
}

int GunReturnTrue_80133B48() {
    return 1;
}

int GunReturnTrue_80133B50() {
    return 1;
}

int GunClearBit(FoeObj* o) {
    ConditionUpdateBit(o->cond, 0x17, 0);
    return 1;
}

int GunReturnTrue_80133B88() {
    return 1;
}

int GunEnterTrack(FoeObj* o, GunBeh* b) {
    int msg[8];
    if (o == 0) {
        return 0;
    }
    GunData* d = b->data;
    d->mode = 4;
    SendMsg(d->h4, 0x400, msg);
    FollowSetTargetObj(o->cond, (void*)msg[0]);
    ConditionUpdateBit(o->cond, 3, 1);
    o->f288 = 3;
    fn_800BC56C(o, (void*)msg[0]);
    return 1;
}

int GunReturnTrue_80133C14() {
    return 1;
}

int GunReturnTrue_80133C1C() {
    return 1;
}

int GunEnterFollow(FoeObj* o, GunBeh* b) {
    int msg[8];
    if (o == 0) {
        return 0;
    }
    GunData* d = b->data;
    d->mode = 1;
    d->f10 = 0;
    ConditionUpdateBit(o->cond, 3, 1);
    ConditionUpdateBit(o->cond, 4, 1);
    o->f288 = 2;
    SendMsg(d->hC, 0x400, msg);
    FollowSetTargetObj(o->cond, (void*)msg[0]);
    return 1;
}

int GunEnterIdle(FoeObj* o, GunBeh* b) {
    if (o == 0) {
        return 0;
    }
    b->data->mode = 0;
    ConditionUpdateBit(o->cond, 4, 0);
    ConditionUpdateBit(o->cond, 3, 1);
    o->f288 = 0;
    return 1;
}

int GunMsg(int msg, int* p) {
    int sender;
    Owner* obj = (Owner*)p[0];
    switch (msg) {
    case 0xC14:
        switch (p[3]) {
        case 0x1FF464: {
            int me = OwnerId(obj);
            sender = p[1];
            if (sender == me) {
                int id = OwnerId(obj);
                int target = OwnerId(obj);
                if (target != -1) {
                    OwnerMsg m;
                    m.b = id;
                    m.hash = 0x8140BB1F;
                    m.a = sender;
                    SendMsg(target, 0xC14, &m);
                }
            }
            return 1;
        }
        }
        return 0;
    }
    return 0;
}

int GunAccess(GunBeh* b, int msg, int* p, int set) {
    GunData* d = b->data;
    if (set == 0) {
        switch (msg) {
        case 0x315C41D:
            d->h4 = *p;
            break;
        case 0x33FA508:
            d->f8 = *(float*)p;
            break;
        case -0x45DC69E:
            d->hC = *p;
            break;
        default:
            return 0;
        }
    } else {
        switch (msg) {
        case 0x315C41D:
            *p = d->h4;
            break;
        case 0x33FA508:
            *(float*)p = d->f8;
            break;
        case -0x45DC69E:
            *p = d->hC;
            break;
        default:
            return 0;
        }
    }
    return 1;
}

// Which state the gun object should be in: 1 while it has a target, 4 when the tracked object
// is out of range, 3 when there is nothing to track and fewer than 4 sensors fired, else 0.
inline int GunPickState(FoeObj* o, GunBeh* b) {
    GunData* d;
    int sensed;

    if (o == 0) {
        return 0;
    }
    d = b->data;
    sensed = o->f268;
    if (d->hC != -1) {
        return 1;
    }
    if (d->h4 != -1) {
        int msg[8];
        SendMsg(d->h4, 0x400, msg);
        if (OwnerValue((Owner*)o, (void*)msg[0]) > d->f8) {
            return 4;
        }
    } else if (sensed < 4) {
        return 3;
    }
    return 0;
}

int GunUpdate(FoeObj* o, void* p) {
    GunBeh* b;
    GunData* d;
    int next;

    if (o == 0) {
        return 0;
    }
    b = (GunBeh*)p;
    d = b->data;
    if ((b->fBC == -1 && d->f14 != 1) || (b->fBC != -1 && (d->f14 & 2) == 0)) {
        return 0;
    }
    if (gGunStates[d->mode].update(o, b) != 0) {
        next = GunPickState(o, b);
        if (next != d->mode && gGunStates[d->mode].exit(o, b) != 0) {
            gGunStates[next].enter(o, b);
        }
    }
    return 1;
}

void GunFree(FoeObj* o, GunBeh* b) {
    if (o != 0) {
        VFree(b->data);
    }
}

void GunInit(FoeObj* o, void* p) {
    if (o != 0) {
        GunBeh* b = (GunBeh*)p;
        GunData* d = (GunData*)VAlloc(0x18);
        if (d == 0) {
            b->data = 0;
        } else {
            b->cbD8 = (void*)GunUpdate;
            float range = 1000.0f;
            b->data = d;
            d->mode = 0;
            d->h4 = -1;
            d->f8 = range;
            d->hC = -1;
            d->f14 = (b->fBC == -1) ? 1 : 2;
            d->f10 = 0;
            fn_800BBCA8(o);
            RangeResetPending(o->cond);
            gGunStates[d->mode].enter(o, b);
        }
    }
}

typedef int (*GunStateFn)(FoeObj*, GunBeh*);

// The five states (0x803A0090): idle, follow, 2, 3, track.
GunState gGunStates[] = {
    {GunEnterIdle, (GunStateFn)GunReturnTrue_80133B88, GunUpdateIdle},
    {GunEnterFollow, (GunStateFn)GunClearBit, GunUpdateFollow},
    {(GunStateFn)GunReturnTrue_80133C1C, (GunStateFn)GunReturnTrue_80133B50, (GunStateFn)GunReturnFalse_8013363C},
    {(GunStateFn)GunReturnTrue_80133C14, (GunStateFn)GunReturnTrue_80133B48, (GunStateFn)GunReturnFalse_80133634},
    {GunEnterTrack, (GunStateFn)GunDetach, GunUpdateTrack},
};
