// u_8012E648.cpp (0x8012E648-0x80131704): weapon-object (Foe) behaviour states of the lbl_8039FF90 table.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): .data 0x8039FF90-0x8039FFD0 (state table), .sdata2
// 0x804D7948-0x804D79C0 (the next unit repeats 32767/0.0f/1.0f/1000.0f and the double), .sbss 0x804D4CF0. No string
// pool. Starts with fn_8012E648 (called only by fn_8012F350 here).

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4

extern "C" int rand();

// Weapon-object behaviour support (descriptive guesses; fields used by this file).
struct FoeData {
    int mode;        // 0x00
    int h4;          // 0x04
    int f8;          // 0x08
    float fC;        // 0x0C
    int f10;         // 0x10
    int f14;         // 0x14
    int f18;         // 0x18
    float f1C;       // 0x1C
    int f20;         // 0x20
    float f24;       // 0x24
    int f28;         // 0x28
    int f2C;         // 0x2C
    int h30;         // 0x30
    int f34;         // 0x34
    int f38;         // 0x38
    int f3C;         // 0x3C
};
struct FoeBeh {
    void (*notify)(u32 hash, void* obj); // 0x00
    u8 pad04[0xBC - 0x04];
    int fBC;         // 0xBC
    u8 padC0[0xD8 - 0xC0];
    void* cbD8;      // 0xD8
    u8 padDC[4];
    FoeData* data;   // 0xE0
};
struct FoeObj {
    u8 pad00[0x268];
    int f268;        // 0x268
    u8 pad26C[4];
    u8 cond[0x18];   // 0x270
    int f288;        // 0x288
    u8 pad28C[0x894 - 0x28C];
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
    int (*unk4)();
    int (*unk8)();
};
extern FoeState lbl_8039FF90[];

void VFree(void* p);

// TODO (not drafted yet, 0x378 bytes at 0x8012E648): game logic
extern "C" void fn_8012E648();

// TODO (not drafted yet, 0x27C bytes at 0x8012E9C0): game logic
extern "C" void fn_8012E9C0();

// TODO (not drafted yet, 0x5D4 bytes at 0x8012EC3C): game logic
extern "C" void fn_8012EC3C();

// TODO (not drafted yet, 0x140 bytes at 0x8012F210): game logic
extern "C" void fn_8012F210();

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
    if (SendMsg(d->h30, 0x400, msg) != 0) {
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
    if (SendMsg(d->h30, 0x400, msg) != 0) {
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

// TODO (not drafted yet, 0x114 bytes at 0x80131004): game logic
extern "C" void fn_80131004();

// TODO (not drafted yet, 0x1C8 bytes at 0x80131118): game logic
extern "C" void fn_80131118();

// TODO (not drafted yet, 0x2CC bytes at 0x801312E0): game logic
extern "C" void fn_801312E0();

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
            d->f20 = 0;
            d->f24 = track;
            d->f28 = -1;
            d->f2C = 0;
            d->h30 = -1;
            d->f34 = -1;
            d->f38 = -1;
            d->f3C = -1;
            fn_800BBCA8(o);
            RangeResetPending(o->cond);
            lbl_8039FF90[d->mode].enter(o, b);
        }
    }
}
