// u_80133574.cpp (0x80133574-0x80134164): gun-object behaviour states of the lbl_803A0090 table.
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
    u8 pad00[0x268];
    int f268;        // 0x268
    u8 pad26C[4];
    u8 cond[0x18];   // 0x270
    int f288;        // 0x288
    u8 pad28C[0x894 - 0x28C];
    u8 pad894[4];    // 0x894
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
    u8 pad00[0xBC];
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
extern GunState lbl_803A0090[];
extern "C" float fn_800AA050(void* a, void* b);

void VFree(void* p);

// TODO (not drafted yet, 0xC0 bytes at 0x80133574): game logic
extern "C" void fn_80133574();

int GunReturnFalse_80133634() {
    return 0;
}

int GunReturnFalse_8013363C() {
    return 0;
}

// TODO (not drafted yet, 0x220 bytes at 0x80133644): game logic
extern "C" void fn_80133644();

// TODO (not drafted yet, 0x2C0 bytes at 0x80133864): game logic
extern "C" void fn_80133864();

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
    Owner* obj = (Owner*)p[0];
    if (msg == 0xC14) {
        switch (p[3]) {
        case 0x1FF464:
            if (p[1] == OwnerId(obj)) {
                int id = OwnerId(obj);
                int target = OwnerId(obj);
                if (target != -1) {
                    OwnerMsg m;
                    m.a = p[1];
                    m.b = id;
                    m.hash = 0x8140BB1F;
                    SendMsg(target, 0xC14, &m);
                }
            }
            return 1;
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

int GunUpdate(FoeObj* o, GunBeh* b) {
    if (o == 0) {
        return 0;
    }
    GunData* d = b->data;
    if ((b->fBC == -1 && d->f14 != 1) || (b->fBC != -1 && (d->f14 & 2) == 0)) {
        return 0;
    }
    if (lbl_803A0090[d->mode].update(o, b) == 0) {
        return 1;
    }
    int next;
    if (o == 0) {
        next = 0;
    } else {
        GunData* e = b->data;
        if (e->hC != -1) {
            next = 1;
        } else {
            int msg[10];
            if (e->h4 == -1) {
                if (o->f268 < 4) {
                    next = 3;
                } else {
                    next = 0;
                }
            } else {
                SendMsg(e->h4, 0x400, msg);
                float dist = fn_800AA050(o, (void*)msg[0]);
                if (e->f8 < dist) {
                    next = 4;
                } else {
                    next = 0;
                }
            }
        }
    }
    if (next != d->mode && lbl_803A0090[d->mode].exit(o, b) != 0) {
        lbl_803A0090[next].enter(o, b);
    }
    return 1;
}

void GunFree(FoeObj* o, GunBeh* b) {
    if (o != 0) {
        VFree(b->data);
    }
}

void GunInit(FoeObj* o, GunBeh* b) {
    if (o != 0) {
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
            lbl_803A0090[d->mode].enter(o, b);
        }
    }
}
