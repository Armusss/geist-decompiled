// u_800776FC.cpp: placed light / glow effects ("LightFx", 0x800776FC-0x8007C868).
// Two actor kinds loaded from level chunks 6 and 9/10: lights (0x174 bytes each, with a matrix, a
// flash/fade state and a particle-ish sub-state) and a second effect kind (0x64 bytes each) with a
// large message handler.  Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

// Fixed point (Q12) 3x4 matrix as 12 ints.
// A 3x4 fixed-point (Q12) matrix, copied as a whole.
struct RotQ12 {
    int m[9];
};
struct PosQ12 {
    int x, y, z;
};
struct MtxQ12 {
    RotQ12 rot;
    PosQ12 pos;
};

struct Actor;

typedef int (*ActorHandler)(int msg, void* msgData);

// Common actor header; the effect actors below embed it at offset 0.
struct Actor : Placement {
    ActorHandler handler;   // 0x30
    u8 unk34;               // 0x34
    u8 unk35;               // 0x35
    u16 unk36;              // 0x36
    u32 id;                 // 0x38
    int unk3C;              // 0x3C
    int model40;            // 0x40
    int unk44;              // 0x44
    int unk48;              // 0x48
    u32 flags4C;            // 0x4C
};

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

struct Msg {
    Actor* actor;           // 0x00
    int arg1;               // 0x04
    int arg2;               // 0x08
    int arg3;               // 0x0C
    int arg4;               // 0x10
    int arg5;               // 0x14
    int arg6;               // 0x18
    int arg7;               // 0x1C
};

// Message 0x414: the same message, seen as a placement (LightFxSetPlace reads these fields).
struct PlaceMsg {
    Actor* actor;           // 0x00
    float dt;               // 0x04
    int unk08;
    PlaceF* place;          // 0x0C
};

// Functions called from other units under their placeholder names.
struct Particle;
extern "C" void fn_8007902C(void);
extern "C" void fn_8007AE7C(void);
extern "C" void fn_8007AFBC(void);
extern "C" int fn_8007C5C8(float dt, Particle* p, u32 mask);

// One light placed in a level (0x3C bytes in the chunk).
struct LightDef {
    Vec3 pos;               // 0x00
    Vec3 rot;               // 0x0C
    float f18;              // 0x18
    float f1C;              // 0x1C
    float f20;              // 0x20
    float f24;              // 0x24
    u8 r;                   // 0x28
    u8 g;                   // 0x29
    u8 b;                   // 0x2A
    u8 pad2B;
    u32 hash2C;             // 0x2C
    u32 hash30;             // 0x30
    u32 hash34;             // 0x34
    u32 select38;           // 0x38
};

struct LightHeader {
    int magic;              // 0x00 (6)
    int count;              // 0x04
    float f08;              // 0x08
    float f0C;              // 0x0C
    float f10;              // 0x10
    float f14;              // 0x14
    u8 r;                   // 0x18
    u8 g;                   // 0x19
    u8 b;                   // 0x1A
    u8 pad1B[5];
};

struct AnimPose {
    float q[4];
    Vec3 pos;
};

// Light actor (0x174 bytes).
struct LightInst {
    Actor base;             // 0x000
    u8 pad50[0x30];         // 0x050: matrix copy (12 words), pos at 0x74
    u32 flags80;            // 0x080
    float f84;              // 0x084
    float f88;              // 0x088
    float f8C;              // 0x08C
    float f90;              // 0x090
    float f94;              // 0x094
    float f98;              // 0x098
    int i9C;                // 0x09C
    int iA0;                // 0x0A0
    int iA4;                // 0x0A4
    int animA8;             // 0x0A8
    int iAC;                // 0x0AC
    int boundsB0[6];        // 0x0B0
    Mtx34 mtx;              // 0x0C8 (pos at 0xEC)
    Mtx34 savedMtx;         // 0x0F8
    int handle128;          // 0x128
    u32 hash12C;            // 0x12C
    u32 hash130;            // 0x130
    u32 hash134;            // 0x134
    AnimPose pose138;       // 0x138 (position at 0x148)
    int fxKind;             // 0x154
    int fxTime;             // 0x158
    int fxTotal;            // 0x15C
    int fxStep;             // 0x160
    int fxFrames;           // 0x164
    int fxElapsed;          // 0x168
    int pad16C[2];          // 0x16C
};

extern LightHeader* lbl_804D4560;
extern LightDef* lbl_804D4564;
extern LightInst* lbl_804D4568;
extern int lbl_804D2998;
extern int (*lbl_80394A40[3])(void*, void*);   // light FX handlers for fxKind 1..3

extern "C" {
int fn_800A1624(int);
int fn_800A1688(int);
void fn_8009F76C(int* m);
void fn_800913EC(int handle, void* out, double dt);
int fn_8008EA9C(int handle, int flag);
void fn_800A0168(void* a, void* b);
void fn_800A0030(void* out, void* a, void* b);
void fn_8009FC6C(void* out, void* a, void* b);
int rand(void);
void fn_8009F5B0(int* m);
void fn_8009F50C(int* out, int* in);
void fn_8009F63C(int* out, int* in);
void fn_8009F44C(int* out, int* a, int* b);
int fn_8021284C(int h);
int fn_800C6558(void);
void fn_800C654C(float a, float b);
void fn_800C653C(int r, int g, int b);
void fn_800C6534(float a);
int fn_800C69B8(void* a, void* update, void* cb);
void fn_800A025C(void* out, void* m, int axis);
void fn_800A02C0(void* m, void* v, int axis);
int fn_80212814(u32 a, int b, int c, int d, int e, int f);
int SendMsg(int to, int msg, void* data);
void* memset(void* p, int c, u32 n);
void fn_80026680(int kind, void* cb, int arg);
void fn_80026660(int kind, void* cb, int arg);
void fn_800070C0(void* p);
void FileFlushBuffer(void* p, int n);
void fn_800070E0(void* p, int n);
}
int AssetFind(u32 a, u32 b);

void MtxMulQ12(int*, int*, int*);
void* VAlloc(int size);
void VFree(void* p);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorFn800231A8(Actor* a);
int SelectionSetTest(u32 sel);
void ActorRefreshHostState(Actor* a, int v);
int AnimApply(int handle, char* out, int a, int b);
void BoneGetMatrix(Mtx34* m, void* q);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void ActorRelinkOwners(Actor* a);
void ObjSendC00(void* o, int v);
int LightFxMsg(int msg, Msg* m);
void LightFxUpdate(float dt, void* sub, int unused);
void LightFxSetFlash(int sub, int kind, int frames, int amount, int force);
int LightFxSetPlace(Msg* m);
void LightFxBuild(int index);
void LightFxLoad(int unused, void* data);
void LightFxMsgThunk(int index, int msg, Msg* m);

// Rotates a placement by a pseudo-random angle derived from a seed, scaled by the distance.
void LightFxJitterMatrix(void* desc, int* m) {
    struct Desc {
        u8 pad[8];
        int amount;     // 0x08
        u8 padC[8];
        u32 seed;       // 0x14
    };
    Desc* d = (Desc*)desc;
    int div;
    int sinA;
    int cosA;
    int sinB;
    MtxQ12 rot;
    MtxQ12 tmp;
    sinA = fn_800A1624((d->seed & 0x1FF) << 3) * 4;
    cosA = fn_800A1688((d->seed & 0x1FF) << 3) * 2;
    sinB = fn_800A1624(d->seed * 4 + 0x800 & 0xFFF) * 4;
    div = 0x101 - d->amount / 0x1000;
    fn_8009F76C(rot.rot.m);
    rot.rot.m[0] = 0x1000 - sinA / div;
    rot.rot.m[8] = sinB / div + 0x1000;
    rot.rot.m[4] = cosA / div + 0x1000;
    tmp = *(MtxQ12*)m;
    MtxMulQ12(m, rot.rot.m, tmp.rot.m);
}

void LightFxApplyOffset(void* desc, int* m) {
    struct Desc {
        u8 pad[8];
        int amount;     // 0x08
        u8 padC[4];
        u32 flags;      // 0x10
    };
    Desc* d = (Desc*)desc;
    int v[3];
    int t[3];
    if (d->flags & 1) {
        v[0] = -d->amount / 0x8000;
    } else {
        v[0] = d->amount / 0x8000;
    }
    v[1] = d->amount / 4096;
    v[2] = -d->amount / 0x2000;
    fn_8009F5B0(m);
    fn_8009F50C(t, v);
    m[9] += t[0];
    m[10] += t[1];
    m[11] += t[2];
}

void LightFxRandomOffset(void* desc, int* m) {
    struct Desc {
        u8 pad[8];
        int amount;     // 0x08
    };
    Desc* d = (Desc*)desc;
    int v[3];
    int out[3];
    int mtx[12];
    int amp;
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    amp = d->amount / 0x1000;
    if (amp > 0) {
        v[0] = rand() % 2 ? amp : -amp;
        if (rand() % 2) {
            v[2] = amp;
        } else {
            v[2] = -amp;
        }
    }
    fn_8009F63C(mtx, m);
    fn_8009F44C(out, mtx, v);
    m[9] += out[0];
    m[10] += out[1];
    m[11] += out[2];
}

void LightFxFreeAll(void) {
    if (lbl_804D4568 != NULL) {
        int i;
        for (i = 0; i < lbl_804D4560->count; i++)
            fn_8021284C(lbl_804D4568[i].base.id);
        VFree(lbl_804D4568);
    }
}

void LightFxSpawnAll(void) {
    if (lbl_804D4560 != NULL) {
        int i;
        if (lbl_804D4560->f08) {
            fn_800C6558();
            fn_800C654C(lbl_804D4560->f10, lbl_804D4560->f14);
            fn_800C653C(lbl_804D4560->r, lbl_804D4560->g, lbl_804D4560->b);
            fn_800C6534(lbl_804D4560->f0C);
        }
        if (lbl_804D4560->count > 0) {
            lbl_804D4568 = (LightInst*)VAlloc(lbl_804D4560->count * sizeof(LightInst));
            if (lbl_804D4568 != NULL) {
                memset(lbl_804D4568, 0, lbl_804D4560->count * sizeof(LightInst));
                for (i = 0; i < lbl_804D4560->count; i++)
                    LightFxBuild(i);
            }
        }
    }
}

// Turns a light's matrix to the axes the renderer wants: its up axis becomes the third one.
static inline void LightFxSwapAxes(PlaceF* place) {
    Vec3 up;
    Vec3 dir;
    fn_800A025C(&up, place, 1);
    fn_800A025C(&dir, place, 2);
    fn_800A02C0(place, &up, 2);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    fn_800A02C0(place, &dir, 1);
}

// Builds light actor `index` from its level definition.
void LightFxBuild(int index) {
    LightInst* inst = &lbl_804D4568[index];
    int* sub;
    int id;
    Placement place;
    float tmp[4];

    lbl_804D4568[index].handle128 = fn_800C69B8(&lbl_804D4568[index].pad50, (void*)LightFxUpdate, (void*)LightFxSetFlash);
    MtxSetEuler(&lbl_804D4568[index].mtx, &lbl_804D4564[index].rot);
    *(Vec3*)&lbl_804D4568[index].mtx.m[2][1] = lbl_804D4564[index].pos;
    {
        LightInst* li = &lbl_804D4568[index];
        sub = (int*)((u8*)li + 0x50);
        *(PlaceF*)sub = *(PlaceF*)&li->mtx;
    }
    LightFxSwapAxes((PlaceF*)sub);
    lbl_804D4568[index].f84 = lbl_804D4564[index].f18;
    lbl_804D4568[index].f90 = lbl_804D4564[index].f1C;
    lbl_804D4568[index].f94 = lbl_804D4564[index].f20;
    lbl_804D4568[index].f98 = lbl_804D4564[index].f24;
    lbl_804D4568[index].i9C = lbl_804D4564[index].r;
    lbl_804D4568[index].iA0 = lbl_804D4564[index].g;
    lbl_804D4568[index].iA4 = lbl_804D4564[index].b;
    lbl_804D4568[index].hash12C = lbl_804D4564[index].hash2C;
    lbl_804D4568[index].hash130 = lbl_804D4564[index].hash30;
    lbl_804D4568[index].hash134 = lbl_804D4564[index].hash34;
    inst->boundsB0[0] = -32;
    inst->boundsB0[1] = -32;
    inst->boundsB0[2] = -32;
    inst->boundsB0[3] = 32;
    inst->boundsB0[4] = 32;
    inst->boundsB0[5] = 32;
    PlacementToMatrix((Mtx34*)&place, (PlaceF*)&inst->pad50);
    id = (index & 0xFFFFFF) | 0x9000000;
    place.pos.x = (int)((PlaceF*)&inst->pad50)->pos.x;
    place.pos.y = (int)((PlaceF*)&inst->pad50)->pos.y;
    place.pos.z = (int)((PlaceF*)&inst->pad50)->pos.z;
    ActorFn8002378C(&inst->base, id, &place, (ActorHandler)LightFxMsg, inst->boundsB0, inst->boundsB0, 0);
    ActorFn800231A8(&inst->base);
    {
        int a = AssetFind(0xFFFFFFFF, inst->hash130);
        int b = AssetFind(0xF1754BF2, inst->hash134);
        fn_80212814(inst->base.id, a, b, 1, 0, 0);
    }
    SendMsg(id, 0x800, tmp);
    if (SelectionSetTest(lbl_804D4564[index].select38) == 0) {
        ActorRefreshHostState(&inst->base, 0);
        ObjSendC00(inst, 0);
    }
}

// Level chunk 9 / 6 hooks: first the setup that clears the globals.
void LightFxInit(void) {
    lbl_804D4560 = NULL;
    lbl_804D4564 = NULL;
    lbl_804D4568 = NULL;
    fn_80026680(9, (void*)LightFxLoad, 0);
    fn_80026660(9, (void*)LightFxMsgThunk, 0);
    memset(&lbl_804D2998, 0, 4);
}

// The light actor that a sub-state (its part from +0x50 on) belongs to.
inline LightInst* LightSubToInst(void* sub) {
    return sub != NULL ? (LightInst*)((u8*)sub - 0x50) : NULL;
}

// Starts a timed flash effect on a light (kinds 1..3); ignored if one is running unless forced.
void LightFxSetFlash(int sub, int kind, int frames, int amount, int force) {
    LightInst* inst;
    void* p = (void*)sub;
    if (frames == 0 || kind <= 0 || kind >= 4 || p == NULL)
        return;
    inst = LightSubToInst(p);
    if (inst->fxKind != 0 && force == 0)
        return;
    inst->fxKind = kind;
    inst->fxTime = frames;
    inst->fxTotal = amount << 12;
    inst->fxStep = inst->fxTotal / frames;
    inst->fxFrames = 0;
    inst->fxElapsed = 0;
}

// Per-frame update of a light: follows its animation, fades, runs the flash effect.
// The part of a light actor from +0x50 on: the placement the world sees, then the fade state.
struct LightSub {
    PlaceF place;           // 0x00
    u32 flags;              // 0x30
    float f34;              // 0x34
    float f38;              // 0x38
    float f3C;              // 0x3C
    u8 pad40[0x18];
    int anim;               // 0x58
};

void LightFxUpdate(float dt, void* subp, int unused) {
    LightSub* s = (LightSub*)subp;
    LightInst* inst = LightSubToInst(subp);
    bool active;
    u32 flags;
    Mtx34 outMtx;
    PlaceF w;
    Mtx34 tmpMtx;
    float anim[3];
    Vec3 axT;
    Vec3 mT;
    Vec3 ax1;
    Vec3 m1;
    Vec3 ax2;
    Vec3 m2;

    flags = inst->base.flags4C;
    if ((flags & 0x400) != 0) {
        inst->base.flags4C = flags & ~0x400;
        return;
    }
    active = false;
    if (inst != NULL && ((flags & 0x40) != 0 || (flags & 1) != 0 || (int)(inst->base.id >> 24) == 0xC))
        active = true;
    if (!active)
        return;
    if (s->anim != -1) {
        LightInst* li = LightSubToInst(subp);
        fn_800913EC(s->anim, anim, dt);
        if (fn_8008EA9C(s->anim, 0) != 0) {
            if ((s->flags & 0x1000) != 0) {
                AnimApply(s->anim, (char*)&li->pose138, 0, 1);
                w = *(PlaceF*)&li->savedMtx;
                fn_800A025C(&m1, &w, 1);
                fn_800A025C(&ax1, &w, 2);
                fn_800A02C0(&w, &m1, 2);
                ax1.x = -ax1.x;
                ax1.y = -ax1.y;
                ax1.z = -ax1.z;
                fn_800A02C0(&w, &ax1, 1);
                fn_800A0168(&w, &w);
                fn_800A0030(&li->mtx.m[2][1], &w, &li->pose138.pos);
                li->mtx.m[2][1] += li->savedMtx.m[2][1];
                li->mtx.m[2][2] += li->savedMtx.m[2][2];
                li->mtx.m[2][3] += li->savedMtx.m[2][3];
                BoneGetMatrix(&tmpMtx, &li->pose138);
                w = *(PlaceF*)&li->savedMtx;
                fn_800A025C(&m2, &w, 1);
                fn_800A025C(&ax2, &w, 2);
                fn_800A02C0(&w, &m2, 2);
                ax2.x = -ax2.x;
                ax2.y = -ax2.y;
                ax2.z = -ax2.z;
                fn_800A02C0(&w, &ax2, 1);
                fn_8009FC6C(&li->mtx, &tmpMtx, &w);
            } else {
                AnimApply(s->anim, (char*)&li->pose138, 0, 1);
                BoneGetMatrix(&li->mtx, &li->pose138);
                li->mtx.m[2][1] = li->pose138.pos.x;
                li->mtx.m[2][2] = li->pose138.pos.y;
                li->mtx.m[2][3] = li->pose138.pos.z;
            }
        }
    }
    if ((s->flags & 0x4000) != 0) {
        if (dt >= s->f3C) {
            s->f34 = s->f38;
            s->flags &= ~0x4000;
        } else {
            s->f34 += (s->f38 - s->f34) * (dt / s->f3C);
            s->f3C = s->f3C - dt;
        }
    }
    s->place = *(PlaceF*)&inst->mtx;
    fn_800A025C(&mT, subp, 1);
    fn_800A025C(&axT, subp, 2);
    fn_800A02C0(subp, &mT, 2);
    axT.x = -axT.x;
    axT.y = -axT.y;
    axT.z = -axT.z;
    fn_800A02C0(subp, &axT, 1);
    if (inst->fxKind != 0) {
        int step;
        PlacementToMatrix(&outMtx, (PlaceF*)subp);
        lbl_80394A40[inst->fxKind - 1](&inst->fxKind, &outMtx);
        step = (int)dt;
        inst->fxTime -= step;
        if (inst->fxTime < 0) {
            inst->fxKind = 0;
        } else {
            inst->fxTotal -= inst->fxStep * step;
            if (inst->fxTotal < 0)
                inst->fxKind = 0;
            inst->fxFrames += 1;
            inst->fxElapsed += step;
        }
        ActorGetMatrix((Mtx34*)subp, (Actor*)&outMtx);
    }
    PlacementToMatrix((Mtx34*)inst, (PlaceF*)subp);
    ActorRelinkOwners((Actor*)inst);
}

// Level chunk 6 loader: byte-swaps the header and the light definitions in place.
void LightFxLoad(int unused, void* data) {
    int* hdr = (int*)data;
    int i;
    lbl_804D4560 = (LightHeader*)data;
    fn_800070C0(&lbl_804D4560->magic);
    fn_800070C0(&lbl_804D4560->count);
    fn_800070C0(&lbl_804D4560->f08);
    fn_800070C0(&lbl_804D4560->f0C);
    fn_800070C0(&lbl_804D4560->f10);
    fn_800070C0(&lbl_804D4560->f14);
    if (lbl_804D4560->magic == 6) {
        if (lbl_804D4560->count > 0) {
            lbl_804D4564 = (LightDef*)(hdr + 8);
            for (i = 0; i < lbl_804D4560->count; i++) {
                FileFlushBuffer(&lbl_804D4564[i].pos, 0xC);
                FileFlushBuffer(&lbl_804D4564[i].rot, 0xC);
                fn_800070C0(&lbl_804D4564[i].f18);
                fn_800070C0(&lbl_804D4564[i].f1C);
                fn_800070C0(&lbl_804D4564[i].f20);
                fn_800070C0(&lbl_804D4564[i].f24);
                fn_800070C0(&lbl_804D4564[i].hash2C);
                fn_800070C0(&lbl_804D4564[i].hash30);
                fn_800070C0(&lbl_804D4564[i].hash34);
            }
        }
    } else {
        lbl_804D4560 = NULL;
    }
}

void LightFxMsgThunk(int index, int msg, Msg* m) {
    m->actor = (Actor*)&lbl_804D4568[index];
    LightFxMsg(msg, m);
}

extern "C" {
int fn_800C5210(u32 id, int msg, Msg* m);
int fn_80084540(u32 id, int msg, Msg* m, void* buf);
void fn_8009EC5C(void* m, void* v);
void fn_800C6664(int h);
void fn_800C6834(int h);
void fn_800C6560(int h, int v);
void fn_800C6760(int h, int v);
int fn_80090EA4(u32 id, int v);
void fn_8008F378(int h);
void fn_80090778(int h, int b, int c, int d, int e, int f, double a);
void fn_80090974(int h, int b, int c, double a, int d, int e, int f);
}
void DebugDrawAxes(Vec3* pos, void* m, float size);
void VecSwapXY(IVec3* out, IVec3* in);
void FixedToRad(Vec3* out, const IVec3* in);

// Message 0x41E: reads a property.
static inline int LightFxGetProperty(LightInst* inst, Msg* m) {
    switch (m->arg1) {
    case 0x110AD:
        return (int)inst->f84;
    case 0x4F498E60:
        return (int)inst->f8C;
    case 0x7C18FE9E:
        m->arg3 = AssetFind(0xFFFFFFFF, inst->hash12C);
        return 1;
    }
    return 0;
}

// Message 0x41D: 0x110AD sets the level to fade to, 0x99E83DF2 the time it takes.
static inline int LightFxSetProperty(LightSub* sub, Msg* m) {
    switch (m->arg1) {
    case 0x110AD:
        sub->f38 = (float)m->arg3;
        if ((sub->flags & 0x4000) == 0) {
            sub->f3C = 0.0f;
            sub->flags |= 0x4000;
        }
        return 1;
    case 0x99E83DF2:
        sub->f3C = (float)m->arg3;
        sub->flags |= 0x4000;
        return 1;
    }
    return 0;
}

// Message 0: draws the light's axes when the debug flag is on.
static inline void LightFxDraw(Mtx34* mtx) {
    PlaceF place;
    place = *(PlaceF*)mtx;
    LightFxSwapAxes(&place);
    DebugDrawAxes(&place.pos, &place, 128.0f);
}

// Message 0x1801: turns the light to the actor m->arg1.
static inline void LightFxAim(LightInst* inst, Msg* m) {
    if (inst != NULL) {
        Msg found;
        if (SendMsg(m->arg1, 0x400, &found) != 0 && found.actor != NULL) {
            Placement mt;
            IVec3 delta;
            Vec3 a;
            Vec3 b;
            PlacementToMatrix((Mtx34*)&mt, (PlaceF*)&inst->mtx);
            delta.x = found.actor->pos.x - mt.pos.x;
            delta.y = found.actor->pos.y - mt.pos.y;
            delta.z = found.actor->pos.z - mt.pos.z;
            fn_8009EC5C(&mt, &delta);
            ActorGetMatrix(&inst->mtx, (Actor*)&mt);
            fn_800A025C(&a, &inst->mtx, 1);
            fn_800A025C(&b, &inst->mtx, 2);
            fn_800A02C0(&inst->mtx, &b, 1);
            a.x = -a.x;
            a.y = -a.y;
            a.z = -a.z;
            fn_800A02C0(&inst->mtx, &a, 2);
        }
    }
}

// Message 0xC07: 2 sets the angles, 1 the position.
static inline void LightFxMove(LightInst* inst, Msg* m) {
    if ((m->arg1 & 2) != 0) {
        IVec3 swapped;
        Vec3 euler;
        Vec3 a;
        Vec3 b;
        VecSwapXY(&swapped, (IVec3*)&m->arg7);
        FixedToRad(&euler, &swapped);
        MtxSetEuler(&inst->mtx, &euler);
        fn_800A025C(&a, &inst->mtx, 1);
        fn_800A025C(&b, &inst->mtx, 2);
        a.x = -a.x;
        a.y = -a.y;
        a.z = -a.z;
        fn_800A02C0(&inst->mtx, &b, 1);
        fn_800A02C0(&inst->mtx, &a, 2);
    }
    if ((m->arg1 & 1) != 0) {
        inst->mtx.m[2][1] = (float)m->arg4;
        inst->mtx.m[2][2] = (float)m->arg5;
        inst->mtx.m[2][3] = (float)m->arg6;
    }
}

// Message handler of the light actors.
int LightFxMsg(int msg, Msg* m) {
    u32 id = m->actor->id;
    u32 index = id & 0xFFFFFF;

    switch (msg) {
    case 0x414: {
        // Places the light, and skips its own update this frame.
        PlaceMsg* place = (PlaceMsg*)m;
        LightFxSetPlace((Msg*)place);
        place->actor->flags4C |= 0x400;
        return 1;
    }
    }
    if (fn_800C5210(id, msg, m) == 0) {
        char buf[4];
        if (fn_80084540(id, msg, m, buf) == 0) {
            switch (msg) {
            case 0xC00:
                if (m->arg1 != 0)
                    fn_800C6834(lbl_804D4568[index].handle128);
                else
                    fn_800C6664(lbl_804D4568[index].handle128);
                return 1;
            case 0xC18:
                if (m->arg1 != 0)
                    fn_800C6760(lbl_804D4568[index].handle128, m->arg3);
                else
                    fn_800C6560(lbl_804D4568[index].handle128, m->arg3);
                return 1;
            case 0x41E:
                return LightFxGetProperty(&lbl_804D4568[index], m);
            case 0x41D:
                return LightFxSetProperty((LightSub*)&lbl_804D4568[index].pad50, m);
            case 0x41A: {
                LightInst* li = &lbl_804D4568[index];
                m->arg1 = AssetFind(0xFFFFFFFF, li->hash12C);
                return 1;
            }
            case 0xC04:
            case 0xC09:
            case 0xC0D:
            case 0xC10:
            case 0xC11:
            case 0xC12: {
                LightInst* li = &lbl_804D4568[index];
                float rate;
                if (li->animA8 == -1) {
                    li->animA8 = fn_80090EA4(index | 0x9000000, -2);
                    if (li->animA8 == -1)
                        return 0;
                }
                li->flags80 &= ~0x3000;
                if (msg == 0xC0D || msg == 0xC10) {
                    li->flags80 |= 0x1000;
                    *(PlaceF*)&li->savedMtx = *(PlaceF*)&li->mtx;
                } else if (msg == 0xC09 || msg == 0xC11) {
                    li->flags80 |= 0x2000;
                }
                if (m->arg4 != 0)
                    rate = (float)m->arg4 / 4096.0f;
                else
                    rate = 1.0f;
                fn_8008F378(li->animA8);
                switch (msg) {
                case 0xC10:
                case 0xC11:
                case 0xC12:
                    fn_80090974(li->animA8, 0, m->arg1, rate, m->arg3, m->arg5, m->arg6);
                    break;
                case 0xC04:
                case 0xC09:
                case 0xC0D:
                    fn_80090778(li->animA8, 0, m->arg1, m->arg3, m->arg5, m->arg6, rate);
                    break;
                }
                return 1;
            }
            case 0x411:
            case 0x412: {
                LightInst* li = LightSubToInst(&lbl_804D4568[index].pad50);
                if (li != NULL) {
                    PlacementToMatrix((Mtx34*)&m->arg4, (PlaceF*)&li->mtx);
                    return 1;
                }
                return 0;
            }
            case 0x413: {
                LightInst* li = LightSubToInst(&lbl_804D4568[index].pad50);
                if (li != NULL) {
                    ActorGetMatrix(&li->mtx, (Actor*)m->arg1);
                    return 1;
                }
                return 0;
            }
            case 0x400:
                m->arg1 = index | 0x9000000;
                return 1;
            case 0:
                if (lbl_804D2998 != 0)
                    LightFxDraw(&lbl_804D4568[index].mtx);
                return 1;
            case 0x1801:
                LightFxAim(LightSubToInst(&lbl_804D4568[index].pad50), m);
                return 1;
            case 0xC07:
                LightFxMove(LightSubToInst(&lbl_804D4568[index].pad50), m);
                return 1;
            case 0x7203:
                ActorRefreshHostState(m->actor, m->arg1);
                return 1;
            }
        }
    }
    return 0;
}

// Message 0x414: copies a placement into the light and applies it.
int LightFxSetPlace(Msg* m) {
    PlaceMsg* msg = (PlaceMsg*)m;
    PlaceF* src = msg->place;
    LightInst* inst = (LightInst*)msg->actor;
    Vec3 a;
    Vec3 b;
    if (src != NULL) {
        *(PlaceF*)&inst->mtx = *src;
        fn_800A025C(&a, &inst->mtx, 1);
        fn_800A025C(&b, &inst->mtx, 2);
        a.x = -a.x;
        a.y = -a.y;
        a.z = -a.z;
        fn_800A02C0(&inst->mtx, &a, 2);
        fn_800A02C0(&inst->mtx, &b, 1);
    }
    LightFxUpdate(msg->dt, (u8*)inst + 0x50, 0);
    return 1;
}

void fn_8007902C(void) {}

// ---- Second effect kind (level chunk 9/10): "spirit trail" markers, 0x64 bytes per instance ----

// Definition in the level chunk (0x4C bytes).
struct FxDef {
    IVec3 pos;              // 0x00
    IVec3 rot;              // 0x0C (angles)
    int bounds[6];          // 0x18
    u32 hash30;             // 0x30
    u32 hash34;             // 0x34
    u32 hash38;             // 0x38
    u32 hash3C;             // 0x3C
    u32 kind40;             // 0x40
    u32 hash44;             // 0x44
    u32 select48;           // 0x48
};

struct FxInst {
    Actor base;             // 0x00
    u32 kind50;             // 0x50
    u8 rgba[4];             // 0x54
    float f58;              // 0x58
    int h5C;                // 0x5C
    u32 h60;                // 0x60 (id of the host standing in it, or -1)
};

// One entry of the list of touched-effect handles: the toucher's id and its running fx handle.
struct FxTouchEntry {
    int id;                 // 0x00
    int fx;                 // 0x04
};

// The touched markers, the newest last.
class FxList : public Buffer {
public:
    virtual ~FxList() { Free(); }
    FxTouchEntry* End() const { return (FxTouchEntry*)(mUnk0C + mLength); }
    static void* operator new(unsigned long n) { return VAlloc(n); }
    static void operator delete(void* p) { VFree(p); }
};

extern FxDef* lbl_804D4570;
extern FxInst* lbl_804D4574;
extern int lbl_804D4578;
extern FxList* lbl_804D457C;

extern "C" {
int ActorIsActive(Actor* a);                    // 0x80022D80
void fn_80022D98(void* actor, int v);
void fn_8009F028(void* m, void* euler);
}
int FxMsg(int msg, Msg* m);
void FxListLoad(int unused, void* data);
void FxMsgThunk(int index, int msg, Msg* m);
float __fabsf(float);
int SaveIsBusy(void);
void ActorFn80022D98(Actor* a, int v);

void FxListFree(void) {
    if (lbl_804D4574 != NULL)
        VFree(lbl_804D4574);
    if (lbl_804D457C != NULL)
        delete lbl_804D457C;
}

// True for an actor that is updated on its own (flag 0x40 or 1, or kind 0xC).
inline bool ActorIsRunning(Actor* a) {
    return a != NULL && ((a->flags4C & 0x40) != 0 || (a->flags4C & 1) != 0 || (int)(a->id >> 24) == 0xC);
}

// Updates one instance, unless message 0x414 already did it this frame.
inline void FxInstUpdate(FxInst* inst, float dt) {
    if (!ActorIsRunning(&inst->base))
        return;
    if ((inst->base.flags4C & 0x400) != 0) {
        inst->base.flags4C &= ~0x400;
    } else if (ActorIsActive(&inst->base) != 0) {
        struct { Actor* a; int unused; float dt; int unkC; } msg;
        msg.dt = dt;
        msg.unused = 0;
        msg.a = &inst->base;
        inst->base.handler(0x801, &msg);
        if (0.0f != inst->f58) {
            float left = __fabsf(inst->f58);
            if (dt >= left)
                inst->f58 = 0.0f;
            else
                inst->f58 -= dt * (inst->f58 < 0.0f ? -1.0f : 1.0f);
        }
        ActorRelinkOwners(&inst->base);
    }
}

// Per-frame update of every instance: sends the 0x801 update message and fades f58 toward zero.
int FxListUpdate(float dt) {
    int i;
    for (i = 0; i < lbl_804D4578; i++) {
        FxInstUpdate(&lbl_804D4574[i], dt);
    }
    return 1;
}

void FxListBroadcast(void) {
    struct {
        Actor* a;
        int info[3];
    } m;
    int i;
    int msg;
    if (SaveIsBusy() != 0) {
        msg = 0x803;
    } else {
        msg = 0x800;
    }
    for (i = 0; i < lbl_804D4578; i++) {
        FxInst* o = &lbl_804D4574[i];
        m.a = &o->base;
        o->base.handler(msg, &m);
    }
}

int FxMsgCallback(void* a, void* b);
int FxStateTick(void* a);

// Creates marker `i` from its definition.
static inline void FxCreate(int i, FxDef* def, FxInst* inst) {
    Placement mt;
    int a;
    fn_8009F028(&mt, &def->rot);
    mt.pos = def->pos;
    inst->kind50 = 0x101AB;
    inst->rgba[0] = 0xFF;
    inst->rgba[1] = 0xFF;
    inst->rgba[2] = 0xFF;
    inst->rgba[3] = 0xFF;
    inst->f58 = 0.0f;
    inst->h60 = -1;
    ActorFn8002378C(&inst->base, (i & 0xFFFFFF) | 0xA000000, &mt, (ActorHandler)FxMsg, def->bounds,
                    def->bounds, def->hash3C);
    ActorFn800231A8(&inst->base);
    if ((inst->base.flags4C & 0x10000) != 0)
        ActorFn80022D98(&inst->base, 0);
    a = AssetFind(0xFFFFFFFF, def->hash34);
    fn_80212814(inst->base.id, a, AssetFind(0xF1754BF2, def->hash38), 1, 0, 0);
    if (def->kind40 == 0x1F85A947)
        inst->h5C = AssetFind(0x92234D44, def->hash44);
    else
        inst->h5C = -1;
    if (SelectionSetTest(def->select48) == 0) {
        ActorRefreshHostState(&inst->base, 0);
        ObjSendC00(inst, 0);
    }
}

void FxListSpawnAll(void) {
    int i;
    if (lbl_804D4578 != 0)
        lbl_804D4574 = (FxInst*)VAlloc(lbl_804D4578 * sizeof(FxInst));
    for (i = 0; i < lbl_804D4578; i++)
        FxCreate(i, &lbl_804D4570[i], &lbl_804D4574[i]);
}

int FxListInit(void) {
    FxList* list;
    lbl_804D4570 = NULL;
    lbl_804D4574 = NULL;
    lbl_804D4578 = 0;
    list = new FxList;
    lbl_804D457C = list;
    fn_80026680(10, (void*)FxListLoad, 0);
    fn_80026660(10, (void*)FxMsgThunk, 0);
    return 1;
}

// Level chunk 10 loader: byte-swaps the definitions in place.
void FxListLoad(int unused, void* data) {
    short* hdr = (short*)data;
    int i;
    fn_800070E0(hdr, 0x10);
    if (hdr[0] == 9) {
        lbl_804D4570 = (FxDef*)((u8*)data + 0x10);
        lbl_804D4578 = hdr[1];
        for (i = 0; i < lbl_804D4578; i++) {
            FxDef* d = &lbl_804D4570[i];
            FileFlushBuffer(d->bounds, 0x18);
            FileFlushBuffer(&d->rot, 0xC);
            FileFlushBuffer(&d->pos, 0xC);
            fn_800070C0(&d->hash30);
            fn_800070C0(&d->hash34);
            fn_800070C0(&d->hash38);
            fn_800070C0(&d->hash3C);
            fn_800070C0(&d->kind40);
            fn_800070C0(&d->hash44);
            fn_800070C0(&d->select48);
        }
    }
}

void FxMsgThunk(int index, int msg, Msg* m) {
    m->actor = &lbl_804D4574[index].base;
    FxMsg(msg, m);
}

int FxMsg(int msg, Msg* m);

struct FadeTask {
    int fx;                 // 0x00
    int level;              // 0x04
    int fadeIn;             // 0x08
};

extern "C" void fn_8016F018(int fx, int level);
extern "C" int FxStart(int a, int b, int c);
int TimerAdd(int a, float (*cb)(void*), void* arg, float delay);
float FadeTaskTick(void* p);

// Payload of message 0x407 (0x5C bytes, the whole record is cleared first).
struct FxTouchMsg407 {
    int pad00;              // 0x00
    Actor* actor;           // 0x04
    int actorId;            // 0x08
    float value;            // 0x0C
    int pad10;              // 0x10
    u32 hash;               // 0x14
    int x, y, z;            // 0x18
    int i24, i28;           // 0x24
    int s2C;                // 0x2C
    int i30, i34;           // 0x30
    int s38;                // 0x38
    int m3C, m40, m44;      // 0x3C
    int i48;                // 0x48
    float f4C, f50;         // 0x4C
    int i54, i58;           // 0x54
};

// Payload of message 0xC14.
struct FxTouchMsgC14 {
    int pad00;              // 0x00
    int i04;                // 0x04
    int actorId;            // 0x08
    u32 hash;               // 0x0C
};

extern "C" int fn_802A1D04();
int PlayerInHost(Actor* a);
float VarFindFloat(u32 set, u32 id, u32 key);
u32 VarFindHash(u32 set, u32 id, u32 key);

// Message stream view of Msg: the save/load messages 0x7100/0x7101 use the same words as a cursor.
struct FxMsgStream {
    Actor* actor;           // 0x00
    int remaining;          // 0x04
    u8* cursor;             // 0x08
    int written;            // 0x0C
    int status;             // 0x10
};

extern "C" {
void* memcpy(void* d, const void* s, u32 n);
int fn_802127A0(u32 id, int a, int b, int* c, int d, int e, int f);
int fn_80212730(u32 id);
void fn_8009F190(void* out, void* in);
void fn_8016EEF4(int fx);
void fn_8016D864(void* out, int src);
int fn_8016F120(int fx, void* pos);
void fn_800A0030(void* out, void* a, void* b);
}
char* lbl_804D29A8 = "[TRIGBX]";
void ActorGetMatrix(Mtx34* m, const Actor* a);
void* GetPlayer();
int PlayerInHost(Actor* a);
int ActorIsActive(Actor* a);
void ActorRelinkOwners(Actor* a);
void VecSwapXY2(IVec3* out, IVec3* in);
int ActorPlayAnim(int actor, u32 anim, int arg);
struct Box;
int ModelBoneHitBox(Box* boxA, Mtx34* mtxA, Box* boxB, Mtx34* mtxB);
extern const u8 __upper_map[];
void FxTouch(Actor* fx, FxDef* def, Actor* other);

inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Hash of a name (upper case, base 31). Same helper as in the other units.
inline u32 StrHash(const char* s) {
    u32 h;
    if (s == 0) {
        h = 0;
    } else {
        int i;
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// The same, going on from the hash of a first part.
inline u32 StrHash(const char* s, u32 h) {
    if (s == 0)
        return 0;
    for (int i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    return h % 0xFFFFFFFF;
}

// Save stream helpers, as in the other units with a save message.
static inline void* StreamTake(FxMsgStream* s, int size) {
    void* data = s->cursor;
    s->written += size;
    s->remaining -= size;
    s->cursor += size;
    return data;
}

// Reads the leading tag of a block; 0 when it is not the hash of `name`.
static inline int StreamCheckTag(FxMsgStream* s, const char* name) {
    if (s->written < 4) {
        return 0;
    } else {
        u32* tag = (u32*)StreamTake(s, 4);
        if (*tag == StrHash(name)) {
            return 1;
        } else {
            return 0;
        }
    }
}

// Copies `size` bytes to the stream.
static inline void StreamWrite(FxMsgStream* s, const void* data, int size) {
    memcpy(s->cursor, data, size);
    s->written += size;
    s->remaining -= size;
    s->cursor += size;
}

// Payload of the matrix messages 0x402, 0x403, 0x411 and 0x412.
struct FxMatrixMsg {
    Actor* actor;           // 0x00
    short unk4;             // 0x04
    int unk8;               // 0x08
    int unkC;               // 0x0C
    MtxQ12 mtx;             // 0x10
};

// Six-word snapshot of the actor's collision source.
struct FxHitBox {
    u32 data[6];
};

// Kind of the marker with this id.
static inline u32 FxKind(u32 id) {
    FxDef* def = &lbl_804D4570[id & 0xFFFFFF];
    return def->kind40;
}

// Tells actor `to` (if any) that marker `from` did `what` to it.
static inline void FxNotify(int to, int value, int from, u32 what) {
    if (to != -1) {
        FxTouchMsgC14 msg;
        msg.actorId = from;
        msg.hash = what;
        msg.i04 = value;
        SendMsg(to, 0xC14, &msg);
    }
}

// Message 0x41D: sets a property of a marker.
static inline int FxSetProperty(Msg* m) {
    u32 index = m->actor->id & 0xFFFFFF;
    int done = 0;
    switch (m->arg1) {
    case 0x169B5712:
        if (m->arg3 == 0x48AE23C)
            lbl_804D4574[index].kind50 = 0x48AE23C;
        else
            lbl_804D4574[index].kind50 = 0x101AB;
        done = 1;
        break;
    }
    return done;
}

// Message 0x7002: gets a property of a marker.
static inline int FxGetProperty(Msg* m) {
    u32 index = m->actor->id & 0xFFFFFF;
    int done = 0;
    switch (m->arg1) {
    case 0xB43E38AC:
        m->arg2 = lbl_804D4570[index].hash30;
        done = 1;
        break;
    }
    return done;
}

// Message 1: can the marker be used now?
static inline int FxCanUse(Msg* m) {
    u32 index = m->actor->id & 0xFFFFFF;
    FxDef* d = &lbl_804D4570[index];
    FxInst* inst = &lbl_804D4574[index];
    if (inst->h60 != -1 && fn_802A1D04() == 0 && PlayerInHost((Actor*)GetPlayer()) == 0)
        return 0;
    if (d->kind40 == 0x72C27236 && (m->arg2 & 0x800) != 0)
        return 1;
    return 0;
}

// Message 0x40A: plays the query animation, or answers with 0x40B.
static inline int FxQueryAnim(u32 id, Msg* m) {
    if (FxKind(id) != 0x72C27236)
        return 0;
    if (((FxInst*)m->actor)->h60 != -1 && fn_802A1D04() == 0 && PlayerInHost((Actor*)GetPlayer()) == 0)
        return 0;
    if (ActorPlayAnim(id, StrHash("QUERY", m->arg2), m->arg1) != 0)
        return 1;
    {
        struct { Actor* actor; int unk4; int anim; int asset; int unk10; } reply;
        reply.unk4 = 0;
        reply.asset = -1;
        m->arg3 = 0x26BE7D;
        reply.anim = m->arg3;
        reply.asset = AssetFind(0xC0A77187, 0x26BE7D);
        SendMsg(m->arg1, 0x40B, &reply);
    }
    return 1;
}

// Message 0x409: plays the use animation and tells the user.
static inline int FxUseAnim(u32 id, Msg* m) {
    Actor* other;
    if (FxKind(id) != 0x72C27236)
        return 0;
    other = (Actor*)m->arg1;
    if (ActorPlayAnim(id, m->arg3, m->arg2) != 0)
        return 1;
    FxNotify(other->id, ActorPlayAnim(id, 0xDC35206A, other->id), id, 0xAF699ED0);
    return 1;
}

// Message 0xC15: sets the colour.
static inline int FxSetColor(Msg* m) {
    u32 index = m->actor->id & 0xFFFFFF;
    lbl_804D4574[index].rgba[0] = ((u8*)&m->arg3)[0];
    lbl_804D4574[index].rgba[1] = ((u8*)&m->arg3)[1];
    lbl_804D4574[index].rgba[2] = ((u8*)&m->arg3)[2];
    return 1;
}

// Message 0xC07: 4 takes the place of another actor, 1 sets the position, 2 the angles.
static inline int FxMove(Msg* m) {
    Actor* a = m->actor;
    int active;
    if (fn_80212730(a->id) != -1)
        fn_8021284C(a->id);
    if ((m->arg1 & 4) != 0) {
        FxMatrixMsg from;
        IVec3 angles;
        from.unk4 = 0;
        if (SendMsg(m->arg2, 0x402, &from) == 0)
            return 0;
        fn_8009F190(&angles, &from.mtx);
        VecSwapXY2((IVec3*)&m->arg7, &angles);
        m->arg4 = from.mtx.pos.x;
        m->arg5 = from.mtx.pos.y;
        m->arg6 = from.mtx.pos.z;
    }
    if ((m->arg1 & 1) != 0) {
        a->pos.x = m->arg4;
        a->pos.y = m->arg5;
        a->pos.z = m->arg6;
    }
    if ((m->arg1 & 2) != 0) {
        IVec3 angles;
        VecSwapXY(&angles, (IVec3*)&m->arg7);
        fn_8009F028(a, &angles);
    }
    active = ActorIsActive(a);
    ActorRelinkOwners(a);
    if (active == 0) {
        struct { Actor* actor; int on; int unk8; int unkC; } show;
        show.on = 0;
        SendMsg(a->id, 0xC00, &show);
    }
    return 1;
}

// Tests the message's actor against the marker's box (or its upper half) and remembers the host in it.
static inline int FxTouchTest(Msg* m) {
    u32 index = m->actor->id & 0xFFFFFF;
    int hit = 0;
    switch (lbl_804D4574[index].kind50) {
    case 0x101AB: {
        Mtx34 selfMtx;
        Mtx34 otherMtx;
        FxHitBox selfBox;
        FxHitBox otherBox;
        ActorGetMatrix(&selfMtx, m->actor);
        ActorGetMatrix(&otherMtx, (Actor*)m->arg1);
        fn_8016D864(&selfBox, m->actor->model40);
        fn_8016D864(&otherBox, ((Actor*)m->arg1)->model40);
        if (ModelBoneHitBox((Box*)&selfBox, &selfMtx, (Box*)&otherBox, &otherMtx) != 0) {
            if ((int)(((Actor*)m->arg1)->id >> 24) == 2 && fn_802A1D04() == 0) {
                if (PlayerInHost((Actor*)GetPlayer()) != 0)
                    lbl_804D4574[index].h60 = ((Actor*)m->arg1)->id;
            }
            hit = 1;
        }
        break;
    }
    case 0x48AE23C: {
        Mtx34 selfMtx;
        Mtx34 otherMtx;
        FxHitBox selfBox;
        FxHitBox otherBox;
        Vec3 d;
        ActorGetMatrix(&selfMtx, m->actor);
        ActorGetMatrix(&otherMtx, (Actor*)m->arg1);
        fn_8016D864(&selfBox, m->actor->model40);
        fn_8016D864(&otherBox, ((Actor*)m->arg1)->model40);
        if (ModelBoneHitBox((Box*)&selfBox, &selfMtx, (Box*)&otherBox, &otherMtx) != 0) {
            d.x = otherMtx.m[2][1] - selfMtx.m[2][1];
            d.y = otherMtx.m[2][2] - selfMtx.m[2][2];
            d.z = otherMtx.m[2][3] - selfMtx.m[2][3];
            fn_800A0030(&d, &selfMtx, &d);
            if (d.y >= 0.0f) {
                if ((int)(((Actor*)m->arg1)->id >> 24) == 2 && fn_802A1D04() == 0) {
                    if (PlayerInHost((Actor*)GetPlayer()) != 0)
                        lbl_804D4574[index].h60 = ((Actor*)m->arg1)->id;
                }
                hit = 1;
            }
        }
        break;
    }
    }
    return hit;
}

// Message 0x7100: saves which markers are on.
static inline int FxSave(FxMsgStream* s) {
    int i;
    int count = lbl_804D4578;
    int words = count / 32 + (count % 32 != 0) + 1;     // the count, then a bit each
    u32* bits;
    u32 tag;
    if (s->remaining < words * 4 + 4) {
        s->status = 0;
        return 0;
    }
    tag = StrHash(lbl_804D29A8);
    StreamWrite(s, &tag, 4);
    bits = (u32*)StreamTake(s, words * 4);
    *bits++ = lbl_804D4578;
    memset(bits, 0, (words - 1) * 4);
    for (i = 0; i < lbl_804D4578; i++) {
        if (ActorIsActive(&lbl_804D4574[i].base) != 0)
            bits[i / 32] |= 1 << (i & 31);
    }
    return 1;
}

// Message 0x7101: loads them.
static inline int FxLoad(FxMsgStream* s) {
    int i;
    int count;
    u32* bits;
    if (!StreamCheckTag(s, lbl_804D29A8))
        return 0;
    count = *(int*)StreamTake(s, 4);
    bits = (u32*)StreamTake(s, (count / 32 + (count % 32 != 0)) * 4);
    for (i = 0; i < count; i++)
        ActorFn80022D98(&lbl_804D4574[i].base, (1 << (i & 31)) & bits[i / 32]);
    return 1;
}

// The host has left a marker.
static inline void FxLeave(Actor* fx, FxDef* def, Actor* other) {
    FxInst* inst = (FxInst*)fx;
    if (fx != NULL && def != NULL && other != NULL) {
        if (inst->h60 == other->id && fn_802A1D04() == 0) {
            if (PlayerInHost((Actor*)GetPlayer()) != 0)
                inst->h60 = -1;
        }
        switch (def->kind40) {
        case 0x1F85A947:
            if ((int)(other->id >> 24) == 2) {
                FxTouchEntry* it = (FxTouchEntry*)lbl_804D457C->mUnk0C;
                FxTouchEntry* end = (FxTouchEntry*)((char*)it + lbl_804D457C->mLength);
                int id = inst->base.id;
                for (; it != end; it++) {
                    if (it->id == id) {
                        u32 size;
                        if (it == end - 1) {
                            FadeTask* t = (FadeTask*)VAlloc(sizeof(FadeTask));
                            t->fx = it->fx;
                            t->level = 0x1000;
                            t->fadeIn = 0;
                            TimerAdd(0, FadeTaskTick, t, 0.0f);
                        }
                        lbl_804D457C->Erase((char*)it, 8);
                        size = lbl_804D457C->mLength;
                        if (size != 0) {
                            // back to the sound of the marker touched before this one
                            FxTouchEntry* last = lbl_804D457C->End() - 1;
                            int handle = -1;
                            FxInst* marker = &lbl_804D4574[last->id & 0xFFFFFF];
                            FadeTask* t;
                            if (marker->h5C != -1)
                                handle = FxStart(marker->h5C, 0, 0);
                            fn_8016F018(handle, 0x64);
                            t = (FadeTask*)VAlloc(sizeof(FadeTask));
                            t->fx = handle;
                            t->level = 0x64;
                            t->fadeIn = 1;
                            TimerAdd(0, FadeTaskTick, t, 100.0f);
                            last->fx = handle;
                        }
                        break;
                    }
                }
            }
            break;
        }
    }
}

// The host stays in a marker: damages it.
static inline void FxStay(Actor* fx, FxDef* def, Actor* other) {
    if (fx != NULL && def != NULL && other != NULL) {
        switch (def->kind40) {
        case 0x72C27236:
        case 0x86DF6221:
            break;
        case 0x20CFC0:
        case 0x37E73403:
        case 0x20EE36:
        case 0x922BE52D:
        case 0xB96F8651:
        default:
            if (0.0f != VarFindFloat(0x085B43DE, def->kind40, 0x4D18C229) &&
                ((int)(other->id >> 24) != 2 || PlayerInHost(other) != 0)) {
                FxTouchMsg407 hit;
                memset(&hit, 0, 0x5C);
                hit.actor = fx;
                hit.actorId = fx->id;
                hit.value = VarFindFloat(0x085B43DE, def->kind40, 0x4D18C229);
                hit.hash = VarFindHash(0x085B43DE, def->kind40, 0xAFAA454B);
                hit.x = other->pos.x;
                hit.y = other->pos.y;
                hit.z = other->pos.z;
                hit.i24 = 0;
                hit.i28 = 0;
                hit.s2C = 0x1000;
                hit.i30 = 0;
                hit.i34 = 0;
                hit.s38 = 0x1000;
                hit.m3C = -1;
                hit.m40 = -1;
                hit.m44 = -1;
                hit.i48 = 0;
                hit.f4C = 0.0f;
                hit.f50 = 0.0f;
                hit.i54 = 0;
                hit.i58 = 0;
                SendMsg(other->id, 0x407, &hit);
            }
            break;
        }
    }
}

// Message handler of the FxInst actors.
int FxMsg(int msg, Msg* m) {
    Actor* actor = m->actor;
    FxInst* inst = &lbl_804D4574[actor->id & 0xFFFFFF];
    FxDef* def = &lbl_804D4570[actor->id & 0xFFFFFF];

    switch (msg) {
    case 0x415:
        if (m->arg1 != -1) {
            if (m->arg3 != 0)
                return fn_802127A0(actor->id, m->arg1, m->arg2, &m->arg4, 1, 0, 0);
            return fn_80212814(actor->id, m->arg1, m->arg2, 1, 0, 0);
        }
        return fn_8021284C(actor->id);
    case 0x414: {
        FxInstUpdate((FxInst*)actor, *(float*)&m->arg1);
        m->actor->flags4C |= 0x400;
        return 1;
    }
    case 0x413:
        if (actor != NULL) {
            *(MtxQ12*)actor = *(MtxQ12*)m->arg1;
            return 1;
        }
        return 0;
    case 0x7100:
        return FxSave((FxMsgStream*)m);
    case 0x7101:
        return FxLoad((FxMsgStream*)m);
    case 0x406:
        inst->f58 = -600.0f;
        FxLeave(&inst->base, def, (Actor*)m->arg1);
        break;
    case 0x422:
        FxStay(&inst->base, def, (Actor*)m->arg1);
    // fall through
    case 0x405: {
        int hit = FxTouchTest(m);
        m->arg4 = hit;
        if (hit == 1) {
            fn_800C5210(actor->id, msg, m);
            inst->f58 = 600.0f;
            FxTouch(&inst->base, def, (Actor*)m->arg1);
        }
        return hit;
    }
    default:
        break;
    }

    if (fn_800C5210(actor->id, msg, m) == 0) {
        char buf[4];
        if (fn_80084540(actor->id, msg, m, buf) == 0) {
            switch (msg) {
            case 0x41D:
                return FxSetProperty(m);
            case 0x7002:
                return FxGetProperty(m);
            case 0x1:
                return FxCanUse(m);
            case 0x2:
                return 0;
            case 0xC00:
                ActorFn80022D98(m->actor, m->arg1);
                return 1;
            case 0xC01:
                return ActorIsActive(m->actor);
            case 0x400:
                m->arg1 = m->actor->id;
                m->arg7 = (int)m->actor;
                m->arg6 = -1;
                return 1;
            case 0x40A:
                return FxQueryAnim(actor->id, m);
            case 0x409:
                return FxUseAnim(actor->id, m);
            case 0x3000:
                actor->flags4C |= 1;
                return 1;
            case 0x3001:
                actor->flags4C &= ~1;
                return 1;
            case 0x2400: {
                FxInst* o = (FxInst*)m->actor;
                if (o != NULL) {
                    if (o->h5C != -1)
                        fn_8016EEF4(o->h5C);
                    o->h5C = fn_8016F120(m->arg1, &m->actor->pos.x);
                    return 1;
                }
                return 0;
            }
            case 0x2401: {
                FxInst* o = (FxInst*)m->actor;
                if (o != NULL) {
                    if (o->h5C != -1) {
                        fn_8016EEF4(o->h5C);
                        o->h5C = -1;
                    }
                    return 1;
                }
                return 0;
            }
            case 0x402:
            case 0x403:
            case 0x411:
            case 0x412:
                if (m != NULL && m->actor != NULL) {
                    m->arg2 = 0;
                    ((FxMatrixMsg*)m)->mtx = *(MtxQ12*)m->actor;
                    return 1;
                }
                return 0;
            case 0x41A:
                m->arg1 = AssetFind(0xFFFFFFFF, lbl_804D4570[m->actor->id & 0xFFFFFF].hash30);
                return 1;
            case 0xC15:
                return FxSetColor(m);
            case 0xC07:
                return FxMove(m);
            }
            return 0;
        }
    }
    return 1;
}

// Spawns the spirit-trail effects when an actor is touched.
void FxTouch(Actor* fx, FxDef* def, Actor* other) {
    if (fx != NULL && def != NULL && other != NULL) {
        switch (def->kind40) {
        case 0x792A625D:
            if ((int)(other->id >> 24) != 2 || PlayerInHost(other) != 0) {
                FxTouchMsg407 msg;
                memset(&msg, 0, 0x5C);
                msg.actor = fx;
                msg.actorId = fx->id;
                msg.value = 3.4028234663852886e+38f;
                msg.hash = 0x20C4AB6B;
                msg.x = other->pos.x;
                msg.y = other->pos.y;
                msg.z = other->pos.z;
                msg.i24 = 0;
                msg.i28 = 0;
                msg.s2C = 0x1000;
                msg.i30 = 0;
                msg.i34 = 0;
                msg.s38 = 0x1000;
                msg.m3C = -1;
                msg.m40 = -1;
                msg.m44 = -1;
                msg.i48 = 0;
                msg.f4C = 0.0f;
                msg.f50 = 0.0f;
                msg.i54 = 0;
                msg.i58 = 0;
                SendMsg(other->id, 0x407, &msg);
            }
            break;
        case 0x1F85A947:
            if ((int)(other->id >> 24) == 2) {
                FxInst* inst = (FxInst*)fx;
                int h = inst->h5C;
                FxTouchEntry* it = (FxTouchEntry*)lbl_804D457C->mUnk0C;
                u32 count = lbl_804D457C->mLength;
                FxTouchEntry* end = (FxTouchEntry*)((char*)it + count);
                int id = fx->id;
                for (; it != end; it++) {
                    if (it->id == id)
                        return;
                }
                if (count != 0) {
                    int last = end[-1].fx;
                    FadeTask* t = (FadeTask*)VAlloc(sizeof(FadeTask));
                    t->fx = last;
                    t->level = 0x1000;
                    t->fadeIn = 0;
                    TimerAdd(0, FadeTaskTick, t, 0.0f);
                }
                int handle = -1;
                if (h != -1) {
                    handle = FxStart(h, 0, 0);
                    fn_8016F018(handle, 0x64);
                    FadeTask* t = (FadeTask*)VAlloc(sizeof(FadeTask));
                    t->fx = handle;
                    t->level = 0x64;
                    t->fadeIn = 1;
                    TimerAdd(0, FadeTaskTick, t, 100.0f);
                }
                FxTouchEntry* e = (FxTouchEntry*)lbl_804D457C->Insert(lbl_804D457C->mUnk0C + lbl_804D457C->mLength, 8);
                e->id = id;
                e->fx = handle;
            }
            break;
        case 0x86DF6221:
        case 0x72C27236:
            break;
        case 0x20EE36:
        case 0x37E73403:
        case 0xB96F8651:
        case 0x20CFC0:
        case 0x922BE52D:
        default:
            if ((int)(other->id >> 24) == 2 && PlayerInHost(other) != 0) {
                FxNotify(other->id, 0, fx->id, 0xEB9EE198);
            }
            if (fn_802A1D04() == 3 && 0.0f != VarFindFloat(0x085B43DE, def->kind40, 0x4D18C229) &&
                ((int)(other->id >> 24) != 2 || PlayerInHost(other) != 0)) {
                FxTouchMsg407 msg;
                memset(&msg, 0, 0x5C);
                msg.actor = fx;
                msg.actorId = fx->id;
                msg.value = 1000000.0f;
                msg.hash = VarFindHash(0x085B43DE, def->kind40, 0xAFAA454B);
                msg.x = other->pos.x;
                msg.y = other->pos.y;
                msg.z = other->pos.z;
                msg.i24 = 0;
                msg.i28 = 0;
                msg.s2C = 0x1000;
                msg.i30 = 0;
                msg.i34 = 0;
                msg.s38 = 0x1000;
                msg.m3C = -1;
                msg.m40 = -1;
                msg.m44 = -1;
                msg.i48 = 0;
                msg.f4C = 0.0f;
                msg.f50 = 0.0f;
                msg.i54 = 0;
                msg.i58 = 0;
                SendMsg(other->id, 0x407, &msg);
            }
            break;
        }
    }
}

// ---- Flicker lights (level chunk 5) and the pool of running flicker patterns ----


extern int lbl_804D29A0;
extern int lbl_804D29A4;


extern "C" {
void fn_8016EEF4(int fx);
void fn_8016F018(int fx, int level);
int FxStart(int a, int b, int c);
int fn_8016F390(int a, int b, int c);
int fn_8003A1C0(int v);
int fn_8003A18C(int v);
int fn_8003ADD4(void* m, int a, int b, int c, int d);
int fn_8003E620(int a, int b, int c, int d, void* e, void* f);
void fn_8003E5AC(void);
void fn_8003E5B0(void);
void fn_8003D8F4(int v);
int stricmp(const char* a, const char* b);
double fmod(double a, double b);
void* memcpy(void* d, const void* s, u32 n);
}
int ModelBoneCount(int v);
void ActorGetMatrix(Mtx34* m, const Actor* a);
int TimerAdd(int a, float (*cb)(void*), void* arg, float delay);

inline int Min(int a, int b) { return a < b ? a : b; }
inline int Max(int a, int b) { return b < a ? a : b; }

// Fades a music/fx handle in or out each tick; returns the delay until the next call.
float FadeTaskTick(void* p) {
    FadeTask* t = (FadeTask*)p;
    if (t->fadeIn != 0) {
        t->level += 400;
        t->level = Min(t->level, lbl_804D29A0);
        fn_8016F018(t->fx, t->level);
        if (t->level == 0x1000) {
            VFree(t);
            return 0.0f;
        }
        return 100.0f;
    }
    t->level -= 400;
    t->level = Max(t->level, lbl_804D29A4);
    if (t->level == 0) {
        fn_8016EEF4(t->fx);
        VFree(t);
        return 0.0f;
    }
    fn_8016F018(t->fx, t->level);
    return 100.0f;
}

// Buffer's inline virtual GetSpan (0x8007AD60, see include/game/string.h) is emitted here with the FxList
// vtable; it is not written out by hand.

struct ListObj {
    u8 pad[4];
};

void FlickerBufClear(void* begin, void* end);
void FlickerBufNop(void* begin, void* end);

void FlickerBufConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    FlickerBufClear(begin, (u8*)begin + (size & ~7));
}

void FlickerBufDestruct(void* self, void* data, u32 size) {
    u32 start = (u32)data;
    FlickerBufNop((void*)start, (void*)(start + (size & ~7u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)data, size);
}

int ReturnEight(void) {
    return 8;
}

void FlickerBufClear(void* begin, void* end) {
    for (int* p = (int*)begin; p < (int*)end; p += 2) {
        if (p != NULL) {
            p[0] = 0;
            p[1] = 0;
        }
    }
}

void FlickerBufNop(void* begin, void* end) {
    for (u8* p = (u8*)begin; p < (u8*)end; p += 8) {
    }
}

extern int lbl_804D4584;
// Flicker light definition in the level chunk (0x90 bytes).
struct FlickerDef {
    Actor base;             // 0x00 (the actor is constructed in place)
    u8 pad50[0xC];
    int model5C;            // 0x5C
    int enabled;            // 0x60
    int kind;               // 0x64 (set by the pattern ops 21-31)
    int unk68;              // 0x68
    int p1[3];              // 0x6C
    int unk78;              // 0x78
    int p2[3];              // 0x7C
    int unk88;              // 0x88
    u32 select;             // 0x8C
};

extern FlickerDef* lbl_804D4580;
extern int* lbl_804D4588;       // one bit per light: drawn since the last frame
extern int lbl_804D458C;
extern int lbl_804D4590;

void FlickerResetCount(void) {
    lbl_804D4584 = 0;
}

// Draws the shadow casters of every flicker light queued since the last frame.
void fn_8007AE7C(void) {
    if (lbl_804D4590 != 0) {
        int w;
        int bit;
        for (w = 0; w < lbl_804D458C; w++) {
            if (lbl_804D4588[w] != 0) {
                for (bit = 0; bit < 32; bit++) {
                    int n = w * 32 + bit;
                    if ((1 << bit) & lbl_804D4588[w]) {
                        FlickerDef* def = &lbl_804D4580[n];
                        int p1[3];
                        int p2[3];
                        Mtx34 mt;
                        int model;
                        int r;
                        p1[0] = def->p1[0];
                        p1[1] = def->p1[1];
                        p1[2] = def->p1[2];
                        p2[0] = def->p2[0];
                        p2[1] = def->p2[2];
                        p2[2] = def->p2[1];
                        ActorGetMatrix(&mt, &def->base);
                        model = ModelBoneCount(def->model5C);
                        r = fn_8003ADD4(&mt, def->model5C, 0, 0, model);
                        fn_8003E620(def->model5C, r, model, def->kind, p1, p2);
                    }
                }
                lbl_804D4588[w] = 0;
            }
        }
        lbl_804D4590 = 0;
    }
    fn_8003E5AC();
}

void fn_8007AFBC(void) {
    fn_8003E5B0();
}

// One step (0x1C bytes) of a flicker pattern (tables at 0x80394AA8-0x80395154).
struct FlickerStep {
    float time;             // 0x00
    u32 op;                 // 0x04
    int i08;                // 0x08 (target step of the ops 0, 5, 8 and 11)
    int i0C;                // 0x0C
    int i10;                // 0x10
    int i14;                // 0x14
    int i18;                // 0x18
};

// One running pattern (0x44 bytes) in the flicker pool.
struct FlickerEntry {
    int key;                // 0x00
    FlickerStep* steps;     // 0x04
    int pos;                // 0x08
    int len;                // 0x0C
    float timeScale;        // 0x10 (op 11 multiplies the step values by these)
    int scale[5];           // 0x14
    int (*cb)(int, int, FlickerEntry*); // 0x28
    FlickerEntry* cbArg;    // 0x2C
    int target;             // 0x30
    int cbData;             // 0x34
    int next;               // 0x38
    int prev;               // 0x3C
    FlickerDef* owner;      // 0x40
};

struct FlickerPattern {
    const char* name;
    const char* data;
    int len;
};

extern FlickerEntry lbl_80423870[16];
extern char lbl_80423CB0[16][700];
extern FlickerPattern lbl_80395154[11];
extern int lbl_804D4594;
extern int lbl_804D4598;

int FlickerEntryRun(float dt, FlickerEntry* e);

int FlickerUpdateAll(float dt) {
    int i = lbl_804D4598;
    while (i != -1) {
        int next = lbl_80423870[i].next;
        if (FlickerEntryRun(dt, &lbl_80423870[i]) == 0) {
            lbl_80423870[i].steps = NULL;
            if (lbl_804D4598 == i)
                lbl_804D4598 = lbl_80423870[i].next;
            else
                lbl_80423870[lbl_80423870[i].prev].next = lbl_80423870[i].next;
            if (lbl_80423870[i].next != -1)
                lbl_80423870[lbl_80423870[i].next].prev = lbl_80423870[i].prev;
            lbl_80423870[i].next = lbl_804D4594;
            lbl_804D4594 = i;
        }
        i = next;
    }
    return 1;
}

// Message 0x6000: starts the pattern `name` on a light.
struct FlickerStartMsg {
    Actor* actor;           // 0x00
    int target;             // 0x04 (told when the pattern ends, or -1)
    int cbData;             // 0x08
    int key;                // 0x0C (priority)
    int unk10;              // 0x10
    const char* name;       // 0x14
    float timeScale;        // 0x18
    int scale[5];           // 0x1C
    int result;             // 0x30 (answer: the pattern's place in the pool)
};

inline int FlickerLightMsg(int msg, Msg* m);
void FlickerLoad(int unused, void* data);
int FlickerMsgThunk(int index, int msg, Msg* m);
int FlickerStart(Msg* m, void* def, int (*cb)(int, int, FlickerEntry*), FlickerEntry* cbArg);
int FlickerNotify(int a, int b, FlickerEntry* e);

// No light has been drawn yet.
static inline void FlickerClearDrawn(void) {
    if (lbl_804D4588 != NULL) {
        int w;
        for (w = 0; w < lbl_804D458C; w++)
            lbl_804D4588[w] = 0;
    }
    lbl_804D4590 = 0;
}

// Creates the actor of light `i` in place, from the values its definition was saved with.
static inline void FlickerCreate(FlickerDef* def, int i) {
    Actor init;
    *(Mtx34*)&init = *(Mtx34*)&def->base;
    init.handler = def->base.handler;
    init.unk34 = def->base.unk34;
    init.unk35 = def->base.unk35;
    init.unk36 = def->base.unk36;
    init.id = def->base.id;
    init.unk3C = def->base.unk3C;
    init.model40 = def->base.model40;
    init.unk44 = def->base.unk44;
    init.unk48 = def->base.unk48;
    init.flags4C = def->base.flags4C;
    init.unk3C = fn_8003A1C0(def->model5C);
    init.model40 = fn_8003A18C(def->model5C);
    ActorFn8002378C(&def->base, (i & 0xFFFFFF) | 0x6000000, &init, (ActorHandler)FlickerLightMsg, (void*)init.unk3C,
                    (void*)init.model40, init.flags4C);
    ActorFn800231A8(&def->base);
    ActorFn80022D98(&def->base, def->enabled);
    if (SelectionSetTest(def->select) == 0) {
        ActorRefreshHostState(&def->base, 0);
        ObjSendC00(def, 0);
    }
}

// (Re)creates every flicker light actor from the chunk.
void FlickerSpawnAll(void) {
    int i;
    for (i = 0; i < lbl_804D4584; i++)
        FlickerCreate(&lbl_804D4580[i], i);
    FlickerClearDrawn();
}

int FlickerInit(void) {
    int i;
    lbl_804D4584 = 0;
    lbl_804D458C = 0;
    lbl_804D4580 = NULL;
    lbl_804D4588 = NULL;
    fn_80026680(6, (void*)FlickerLoad, 0);
    fn_80026660(6, (void*)FlickerMsgThunk, 0);
    lbl_804D4590 = 0;
    memset(lbl_80423870, 0, sizeof(lbl_80423870));
    for (i = 0; i < 16; i++) {
        lbl_80423870[i].next = i + 1;
        lbl_80423870[i].prev = i - 1;
    }
    lbl_80423870[15].next = -1;
    lbl_804D4594 = 0;
    lbl_804D4598 = -1;
    return 1;
}

void FlickerLoad(int unused, void* data) {
    int off;
    short* hdr = (short*)data;
    int i;
    fn_800070E0(hdr, 0x10);
    if (hdr[0] == 5) {
        lbl_804D4580 = (FlickerDef*)((u8*)data + 0x10);
        lbl_804D4584 = hdr[1];
        for (i = 0, off = 0; i < lbl_804D4584; off += 0x90, i++) {
            FileFlushBuffer((u8*)lbl_804D4580 + off, 0x50);
            fn_800070C0((u8*)lbl_804D4580 + off + 0x5C);
            FileFlushBuffer((u8*)lbl_804D4580 + off + 0x50, 0xC);
            FileFlushBuffer((u8*)lbl_804D4580 + off + 0x60, 0x20);
        }
        lbl_804D4588 = (int*)((u8*)data + lbl_804D4584 * sizeof(FlickerDef) + 0x10);
        lbl_804D458C = lbl_804D4584 / 32 + 1;
        FileFlushBuffer(lbl_804D4588, lbl_804D458C * 4);
    }
}

// Unlinks pattern `i` from the active list and returns it to the free list.
static inline void FlickerRelease(int i) {
    lbl_80423870[i].steps = NULL;
    if (lbl_804D4598 == i)
        lbl_804D4598 = lbl_80423870[i].next;
    else
        lbl_80423870[lbl_80423870[i].prev].next = lbl_80423870[i].next;
    if (lbl_80423870[i].next != -1)
        lbl_80423870[lbl_80423870[i].next].prev = lbl_80423870[i].prev;
    lbl_80423870[i].next = lbl_804D4594;
    lbl_804D4594 = i;
}

inline int FlickerLightMsg(int msg, Msg* m);

// Message handler of one flicker light actor. An inline: retail repeats the whole switch in
// FlickerMsgThunk, which sits before FlickerLightMsg.
inline int FlickerLightMsg(int msg, Msg* m) {
    switch (msg) {
    case 0: {
        int index = (FlickerDef*)m->actor - lbl_804D4580;
        int word = index / 32;
        lbl_804D4588[word] |= 1 << (index - word);  // (retail: not index % 32)
        lbl_804D4590++;
        return 1;
    }
    case 0xC00: {
        FlickerDef* def = (FlickerDef*)m->actor;
        def->enabled = m->arg1;
        ActorFn80022D98(&def->base, def->enabled);
        return 1;
    }
    case 0x3000:
        m->actor->flags4C |= 1;
        return 1;
    case 0x3001:
        m->actor->flags4C &= ~1;
        return 1;
    case 6:
        fn_8003D8F4(((FlickerDef*)m->actor)->model5C);
        return 1;
    }
    return 0;
}

// Message 0x6000: starts a pattern on light `index`.
static inline void FlickerStartOn(int index, void* data) {
    FlickerStartMsg* start = (FlickerStartMsg*)data;
    if (start->target != -1) {
        start->result = FlickerStart((Msg*)start, &lbl_804D4580[index], FlickerNotify, NULL);
        lbl_80423870[start->result].cbArg = &lbl_80423870[start->result];
        lbl_80423870[start->result].cbData = start->cbData;
    } else {
        start->result = FlickerStart((Msg*)start, &lbl_804D4580[index], NULL, NULL);
    }
}

int FlickerMsgThunk(int index, int msg, Msg* m) {
    switch (msg) {
    case 0x6000:
        FlickerStartOn(index, m);
        break;
    case 0x6001:
        FlickerRelease(m->arg1);
        break;
    default:
        m->actor = &lbl_804D4580[index].base;
        return FlickerLightMsg(msg, m);
    }
    return 1;
}


// Payload of message 0x6002 (the tail is not filled in here).
struct FlickerNotifyMsg {
    Actor* actor;           // 0x00
    int a;                  // 0x04
    int b;                  // 0x08
    int data;               // 0x0C
    int result;             // 0x10 (answered by the target)
    int unk14[4];           // 0x14
};

// Notifies the owning actor that a pattern finished or advanced.
int FlickerNotify(int a, int b, FlickerEntry* e) {
    FlickerNotifyMsg n;
    n.actor = NULL;
    n.a = a;
    n.b = b;
    n.data = e->cbData;
    n.result = 0;
    SendMsg(e->target, 0x6002, &n);
    return n.result;
}

// Starts a pattern described by message `m`; returns the pool index or -1.
int FlickerStart(Msg* m, void* def, int (*cb)(int, int, FlickerEntry*), FlickerEntry* cbArg) {
    FlickerStartMsg* start = (FlickerStartMsg*)m;
    int idx;
    u32 k;

    for (k = 0; k < 11; k++) {
        if (stricmp(start->name, lbl_80395154[k].name) == 0)
            break;
    }
    if (k == 11)
        return -1;
    if (lbl_804D4594 == -1)
        return -1;
    idx = lbl_804D4594;
    lbl_804D4594 = lbl_80423870[idx].next;
    lbl_80423870[idx].steps = (FlickerStep*)lbl_80423CB0[idx];
    lbl_80423870[idx].pos = 0;
    lbl_80423870[idx].key = start->key;
    memcpy(lbl_80423870[idx].steps, lbl_80395154[k].data, lbl_80395154[k].len);
    lbl_80423870[idx].len = lbl_80395154[k].len;
    lbl_80423870[idx].timeScale = start->timeScale;
    lbl_80423870[idx].scale[0] = start->scale[0];
    lbl_80423870[idx].scale[1] = start->scale[1];
    lbl_80423870[idx].scale[2] = start->scale[2];
    lbl_80423870[idx].scale[3] = start->scale[3];
    lbl_80423870[idx].scale[4] = start->scale[4];
    lbl_80423870[idx].cb = cb;
    lbl_80423870[idx].cbArg = cbArg;
    lbl_80423870[idx].target = start->target;
    lbl_80423870[idx].owner = (FlickerDef*)def;

    // the active list is sorted by key, the highest first
    if (lbl_804D4598 == -1) {
        lbl_804D4598 = idx;
        lbl_80423870[idx].prev = -1;
        lbl_80423870[idx].next = -1;
    } else {
        int cur = lbl_804D4598;
        while (cur != -1) {
            if (lbl_80423870[cur].key < start->key) {
                lbl_80423870[idx].prev = lbl_80423870[cur].prev;
                if (lbl_80423870[idx].prev == -1)
                    lbl_804D4598 = idx;
                lbl_80423870[cur].prev = idx;
                lbl_80423870[idx].next = cur;
                break;
            }
            if (lbl_80423870[cur].next == -1) {
                lbl_80423870[cur].next = idx;
                lbl_80423870[idx].prev = cur;
                lbl_80423870[idx].next = -1;
                break;
            }
            cur = lbl_80423870[cur].next;
        }
    }
    return idx;
}

int Rand(void);

// Runs the current step of a flicker pattern for dt; returns 0 when the pattern is finished.
int FlickerEntryRun(float dt, FlickerEntry* e) {
    FlickerStep* step = &e->steps[e->pos];

    switch (step->op) {
    case 0:     // jump
        e->pos = step->i08;
        return FlickerEntryRun(dt, e);
    case 1:     // end
        if (e->cb != NULL)
            e->cb(0, 0, e->cbArg);
        return 0;
    case 8: {   // set a step to random values between the next two steps
        FlickerStep* dst = &e->steps[step->i08];
        FlickerStep* lo = &e->steps[e->pos + 1];
        FlickerStep* hi = &e->steps[e->pos + 2];
        float timeRange = hi->time - lo->time;
        int range;

        if (0.0f != timeRange)
            dst->time = lo->time + Rand() % (int)timeRange;
        range = hi->i08 - lo->i08;
        if (range != 0)
            dst->i08 = lo->i08 + Rand() % range;
        range = hi->i0C - lo->i0C;
        if (range != 0)
            dst->i0C = lo->i0C + Rand() % range;
        range = hi->i10 - lo->i10;
        if (range != 0)
            dst->i10 = lo->i10 + Rand() % range;
        range = hi->i14 - lo->i14;
        if (range != 0)
            dst->i14 = lo->i14 + Rand() % range;
        range = hi->i18 - lo->i18;
        if (range != 0)
            dst->i18 = lo->i18 + Rand() % range;
        e->pos += 3;
        return FlickerEntryRun(dt, e);
    }
    case 5: {   // copy the next step to a step
        FlickerStep* dst = &e->steps[step->i08];
        FlickerStep* src = &e->steps[e->pos + 1];

        dst->time = src->time;
        dst->i08 = src->i08;
        dst->i0C = src->i0C;
        dst->i10 = src->i10;
        dst->i14 = src->i14;
        dst->i18 = src->i18;
        e->pos += 2;
        return FlickerEntryRun(dt, e);
    }
    case 11: {  // set a step to the next step times the caller's scales
        FlickerStep* dst = &e->steps[step->i08];
        FlickerStep* src = &e->steps[e->pos + 1];

        if (0.0f != src->time)
            dst->time = e->timeScale * src->time;
        if (src->i08 != 0)
            dst->i08 = e->scale[0] * src->i08;
        if (src->i0C != 0)
            dst->i0C = e->scale[1] * src->i0C;
        if (src->i10 != 0)
            dst->i10 = e->scale[2] * src->i10;
        if (src->i14 != 0)
            dst->i14 = e->scale[3] * src->i14;
        if (src->i18 != 0)
            dst->i18 = e->scale[4] * src->i18;
        e->pos += 2;
        return FlickerEntryRun(dt, e);
    }
    case 2: {   // add to the previous step until it passes the next one
        FlickerStep* cur = &e->steps[e->pos - 1];
        FlickerStep* end = &e->steps[e->pos + 1];
        int done = 0;

        cur->time += step->time;
        if (step->time < 0.0f) {
            if (cur->time < end->time)
                done = 1;
        } else if (step->time > 0.0f) {
            if (cur->time > end->time)
                done = 1;
        }
        cur->i08 += step->i08;
        if (step->i08 < 0) {
            if (cur->i08 < end->i08)
                done = 1;
        } else if (step->i08 > 0) {
            if (cur->i08 > end->i08)
                done = 1;
        }
        cur->i0C += step->i0C;
        if (step->i0C < 0) {
            if (cur->i0C < end->i0C)
                done = 1;
        } else if (step->i0C > 0) {
            if (cur->i0C > end->i0C)
                done = 1;
        }
        cur->i10 += step->i10;
        if (step->i10 < 0) {
            if (cur->i10 < end->i10)
                done = 1;
        } else if (step->i10 > 0) {
            if (cur->i10 > end->i10)
                done = 1;
        }
        cur->i14 += step->i14;
        if (step->i14 < 0) {
            if (cur->i14 < end->i14)
                done = 1;
        } else if (step->i14 > 0) {
            if (cur->i14 > end->i14)
                done = 1;
        }
        cur->i18 += step->i18;
        if (step->i18 < 0) {
            if (cur->i18 < end->i18)
                done = 1;
        } else if (step->i18 > 0) {
            if (cur->i18 > end->i18)
                done = 1;
        }
        if (done == 1)
            e->pos += 2;
        else
            e->pos -= 1;
        return FlickerEntryRun(dt, e);
    }
    case 13: {  // add to the previous step at a rate per unit of time (Q12)
        FlickerStep* cur = &e->steps[e->pos - 1];

        cur->time = dt - 0.5f;
        if (step->i08 != 0)
            cur->i08 += (int)(dt * step->i08) / 4096;
        if (step->i0C != 0)
            cur->i0C += (int)(dt * step->i0C) / 4096;
        if (step->i10 != 0)
            cur->i10 += (int)(dt * step->i10) / 4096;
        if (step->i14 != 0)
            cur->i14 += (int)(dt * step->i14) / 4096;
        if (step->i18 != 0)
            cur->i18 += (int)(dt * step->i18) / 4096;
        e->pos += 1;
        return FlickerEntryRun(dt, e);
    }
    case 4:     // ask the callback whether to go on
        if (e->cb != NULL) {
            if (e->cb(1, 0, e->cbArg) == 0)
                return 0;
            return FlickerEntryRun(dt, e);
        }
        // fall through
    case 20:    // turn the owner on or off
        if (step->i08 != 0) {
            if (e->owner->enabled == 0) {
                ActorFn80022D98(&e->owner->base, 1);
                e->owner->enabled = 1;
            }
        } else {
            if (e->owner->enabled == 1) {
                ActorFn80022D98(&e->owner->base, 0);
                e->owner->enabled = 0;
            }
        }
        e->pos += 1;
        return FlickerEntryRun(dt, e);
    case 21:
        e->owner->kind = 0;
        e->owner->p1[0] = step->i10;
        e->owner->p1[1] = step->i14;
        e->owner->p1[2] = step->i18;
        break;
    case 22:
        e->owner->kind = 1;
        e->owner->p1[0] = step->i10;
        e->owner->p1[1] = step->i14;
        e->owner->p1[2] = step->i18;
        break;
    case 23:
        e->owner->kind = 2;
        e->owner->p1[0] = step->i10;
        e->owner->p1[1] = step->i14;
        e->owner->p1[2] = step->i18;
        e->owner->p2[0] = step->i10 / 2;
        e->owner->p2[1] = step->i14 / 2;
        e->owner->p2[2] = step->i18 / 2;
        break;
    case 24:
        e->owner->kind = 3;
        e->owner->p1[0] = step->i10;
        e->owner->p1[1] = step->i14;
        e->owner->p1[2] = step->i18;
        e->owner->p2[0] = step->i10 / 2;
        e->owner->p2[1] = step->i14 / 2;
        e->owner->p2[2] = step->i18 / 2;
        break;
    case 25:
        e->owner->kind = 4;
        break;
    case 26:
        e->owner->kind = 0x45;
        e->owner->p1[0] = step->i08 / 32;
        break;
    case 27: {
        float level = step->i0C * (fn_800A1624(step->i08) / 4096.0f) / 4096.0f;

        e->owner->kind = 0x45;
        e->owner->p1[0] = (int)(127.0f * level);
        break;
    }
    case 28:
        e->owner->kind = 0x47;
        e->owner->p1[0] = step->i08;
        break;
    case 29: {
        float level = step->i0C * ((fn_800A1624(step->i08) + 0x1000) / 8192.0f) / 4096.0f;

        e->owner->kind = 0x47;
        e->owner->p1[0] = (int)(7.0f * level) + 2;
        break;
    }
    case 30:
        e->owner->kind = 0x46;
        e->owner->p1[0] = step->i08;
        e->owner->p1[1] = step->i0C;
        break;
    case 31:
        e->owner->kind = 0x48;
        e->owner->p1[0] = step->i08;
        e->owner->p1[1] = step->i0C;
        break;
    }

    step->time -= dt;
    if (step->time < 0.0f) {
        dt = -step->time;
        step->time = 0.0f;
        e->pos += 1;
        if (dt > 1.0f)
            return FlickerEntryRun(dt, e);
    }
    return 1;
}

struct Particle;
int ParticleStep(float dt, Particle* p, u32 mask);

struct Particle {
    Vec3 pos;               // 0x00
    Vec3 rot;               // 0x0C
    Vec3 vel;               // 0x18
    Vec3 spin;              // 0x24
    Vec3 accel;             // 0x30
    void (*custom)(float dt, Particle* p, Vec3* newPos, Vec3* newVel, Vec3* newRot); // 0x3C
};

int fn_8007C5C8(float dt, Particle* p, u32 mask) {
    return ParticleStep(dt / 1000.0f, p, mask);
}

// Integrates a particle for dt; mask bit 1 keeps rotation, 2 keeps velocity, 4 keeps position.
int ParticleStep(float dt, Particle* p, u32 mask) {
    Vec3 vel;
    Vec3 pos;
    Vec3 rot;
    int keepVel;
    if (p == NULL)
        return 0;
    keepVel = mask & 2;
    if (keepVel == 0) {
        vel.x = p->accel.x * dt + p->vel.x;
        vel.y = p->accel.y * dt + p->vel.y;
        vel.z = p->accel.z * dt + p->vel.z;
    } else {
        vel.x = p->vel.x;
        vel.y = p->vel.y;
        vel.z = p->vel.z;
    }
    if ((mask & 4) == 0) {
        if (keepVel == 0) {
            float half = dt / 2.0f;
            pos.x = half * (p->vel.x + vel.x) + p->pos.x;
            pos.y = half * (p->vel.y + vel.y) + p->pos.y;
            pos.z = half * (p->vel.z + vel.z) + p->pos.z;
        } else {
            pos.x = p->vel.x * dt + p->pos.x;
            pos.y = p->vel.y * dt + p->pos.y;
            pos.z = p->vel.z * dt + p->pos.z;
        }
    } else {
        pos.x = p->pos.x;
        pos.y = p->pos.y;
        pos.z = p->pos.z;
    }
    if ((mask & 1) == 0) {
        rot.x = p->spin.x * dt + p->rot.x;
        rot.y = p->spin.y * dt + p->rot.y;
        rot.z = p->spin.z * dt + p->rot.z;
        rot.x = (float)fmod(2048.0f + rot.x, 4096.0) - 2048.0f;
        rot.y = (float)fmod(2048.0f + rot.y, 4096.0) - 2048.0f;
        rot.z = (float)fmod(2048.0f + rot.z, 4096.0) - 2048.0f;
    } else {
        rot.x = p->rot.x;
        rot.y = p->rot.y;
        rot.z = p->rot.z;
    }
    if (p->custom != NULL) {
        p->custom(dt, p, &pos, &vel, &rot);
    } else {
        p->vel.x = vel.x;
        p->vel.y = vel.y;
        p->vel.z = vel.z;
        p->pos.x = pos.x;
        p->pos.y = pos.y;
        p->pos.z = pos.z;
        p->rot.x = rot.x;
        p->rot.y = rot.y;
        p->rot.z = rot.z;
    }
    return 1;
}

