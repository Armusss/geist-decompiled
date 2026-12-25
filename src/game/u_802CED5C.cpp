// u_802CED5C.cpp (0x802CED5C-0x802D1D7C). Names are descriptive guesses; the code is matched against the
// retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x802CED5C-0x802D439C unit, which held seven files):
//   own .rodata pool 0x8034C118 (the sActionNames header strings, "Blur", "finalboss_ringhit"); own .sdata2
//   pool 0x804DB010-0x804DB070. It ends with the weak ScreenEffectBuffer template methods (vtable
//   lbl_803C52E8, 0x802D1C24-0x802D1D7C); fn_802D1D7C reads lbl_804D3CD4 with the next file's handler.

#include "game/types.h"
#include "game/string.h"
#include <dolphin/gx.h>

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

int SendMsg(int to, int msg, void* data);
void* FxFind(const char* name);
int FxStart(void* fx, int a, int b);

struct HitSource {
    Placement place;                           // 0x00
    char pad30[8];
    unsigned long handle;                      // 0x38
};

struct Hitter {
    Placement place;                           // 0x00
    char pad30[0x50];
    int unk80;                                 // 0x80
    float unk84;                               // 0x84
    int unk88;                                 // 0x88
    char pad8C[0x10];
    float unk9C;                               // 0x9C
};

struct Msg400Reply {
    int unk0;
    int state;
    char pad8[0x18];
};

struct HitMsg407 {
    HitSource* target;                         // 0x00
    Hitter* source;                            // 0x04
    int unk8;                                  // 0x08
    float f0C;                                 // 0x0C
    int unk10;                                 // 0x10
    int unk14;                                 // 0x14
    IVec3 srcPos;                              // 0x18
    IVec3 delta0;                              // 0x24
    IVec3 delta1;                              // 0x30
    int unk3C, unk40, unk44, unk48;            // 0x3C
    float unk4C;                               // 0x4C
    char pad50[8];
    int unk58;                                 // 0x58
};

// The ring object: the 0x9/0x400/0x41D handler and the ring update below work on it.
struct RingObj {
    Placement place;                           // 0x00
    char pad30[8];
    unsigned long handle;                      // 0x38
    char pad3C[0x10];
    unsigned long flags4C;                     // 0x4C
    int box[6];                                // 0x50
    float f68;                                 // 0x68 radius start
    float f6C;                                 // 0x6C radius end
    float f70;                                 // 0x70 grow time
    float f74;                                 // 0x74 grow rate
    float f78;                                 // 0x78 start delay
    float f7C;                                 // 0x7C radius
    unsigned long i80;                         // 0x80
    float f84;                                 // 0x84
    int i88;                                   // 0x88
    unsigned long mask8C;                      // 0x8C segments already hit
    unsigned long flags90;                     // 0x90
    float f94;                                 // 0x94
    float f98;                                 // 0x98
    float f9C;                                 // 0x9C
    float fA0;                                 // 0xA0 previous radius
    float fA4;                                 // 0xA4 spin speed
    float fA8;                                 // 0xA8 rise speed
    float fAC;                                 // 0xAC low height
    float fB0;                                 // 0xB0 high height
    float fB4;                                 // 0xB4
    int blur;                                  // 0xB8 blur effect handle, -1 if none
    float fBC;                                 // 0xBC age
    float fC0;                                 // 0xC0
    float fC4;                                 // 0xC4
    float fC8;                                 // 0xC8
    unsigned long maskCC;                      // 0xCC segments touched by a ray
};

struct Actor;
struct RingPlayer {
    char pad000[0x248];
    int i248;                                  // 0x248
    char pad24C[0x58C - 0x24C];
    int i58C;                                  // 0x58C
    char pad590[0x67C - 0x590];
    Vec3 pos;                                  // 0x67C
};

void ActorAim(int* out, const Actor* a, int mode);
void EulerNormalize(Vec3* out, Vec3* in);
void MtxSetEuler(Mtx34* m, const Vec3* e);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void Vec3Set(Vec3* v, float x, float y, float z);
void FontRelease(int h);
RingPlayer* GetPlayer();
int fn_8007EF48(int a, int b, const char* name, int c, int d, int e, int f, int g, int h, int i);
void fn_8007EE6C(int h, int a, int b, int c, int d, int e);
float __fabsf(float x);
extern "C" {
void fn_8016D440(Vec3* out, Vec3* in);
void fn_8016D4EC(Vec3* out, Vec3* in);
void fn_8009EC5C(void* actor, int* pos);
float fn_800A1394(float angle);
void fn_8016E1E4(int* box);
void fn_800E1098(Vec3* out, Vec3* in, float length);
int fn_8001F45C(void* self, int* box, Mtx34* m, int mask, int (*cb)(HitSource*, Hitter*), void* arg);
float fn_800E1020(Vec3* v);
float fn_802A2080(void);
void fn_800C5E00(int a, int b, int c, int d, int e);
void fn_800E1C04(int chan, int mode, int a, int b, int c, int d, int e);
int rand(void);
}
extern "C" int fn_802CF860(HitSource* p, Hitter* source);
extern float lbl_804D3C08;
extern float lbl_804D3C88;
extern float lbl_804D3C8C;
extern float lbl_804D3C90;
extern float lbl_804D3C94;
extern float lbl_804D3C98;
extern float lbl_804D3C9C;
extern float lbl_804D3CA0;
extern float lbl_804D3CA4;
extern float lbl_804D3CA8;
extern float lbl_804D3CAC;
extern float lbl_804D3CB0;
extern float lbl_804D3CB4;
extern float lbl_804D3CB8;
extern float lbl_804D3CBC;
extern float lbl_804D3CC0;
extern float lbl_804D3CC4;
extern float lbl_804D3CC8;
extern float lbl_804D3CCC;
extern float lbl_804D57F8;
extern float lbl_804D57FC;

inline float RandUnit() { return rand() / 32767.0f; }
inline int RandRange(int lo, int hi) { return (hi - lo) * RandUnit() + lo; }
inline float Lerp(float lo, float hi, float t) { return t * (hi - lo) + lo; }
inline int ScaleInt(int v, float f) { return v * f; }
inline int LerpInt(float lo, float hi, float t) { return t * (hi - lo) + lo; }
// Ring update: counts down the start delay, rises between two heights, grows the radius and spins;
// every unhit 15-degree segment of the ring sends its hit test, and near the player the ring drives
// the blur effect, the camera shake and the pad rumble.
extern "C" int fn_802CED5C(RingObj* o, float dt) {
    int aim[3];
    Vec3 aimF;
    Vec3 euler;
    Vec3 segEuler;
    Vec3 d;
    int box[6];
    Mtx34 mtx;
    PlaceF place;
    float x;
    float y;
    float z;
    float yaw;
    int i;

    if (o->f78 > 0.0f) {
        o->f78 -= dt;
        return 1;
    }
    if (o->fC0 >= 0.0f) {
        o->fC0 -= dt;
        if (o->fC0 < 0.0f) {
            return 0;
        }
    }
    if (0.0f != o->fA8) {
        o->place.pos.z += 0.001f * (o->fA8 * dt);
        if (o->place.pos.z < o->fAC || o->place.pos.z > o->fB0) {
            if (o->fC0 < 0.0f) {
                o->fC0 = lbl_804D3C08;
            }
        } else if (o->flags90 & 1) {
            float lo;
            o->f7C = 180.0f * (o->place.pos.z - o->fAC) / (o->fB0 - o->fAC);
            lo = o->f68;
            o->f7C = (o->f6C - lo) * fn_800A1394(o->f7C) + lo;
        }
    }
    if (o->fC8 >= 0.0f) {
        o->fC8 -= dt;
        if (o->fC8 < 0.0f) {
            o->f68 = o->f94;
            o->f6C = o->f98;
            o->fC8 = -1.0f;
            o->fBC = 0.0f;
            o->flags90 &= ~2;
            o->flags90 |= 1;
        } else {
            return 1;
        }
    }
    if (o->fC4 >= 0.0f) {
        o->fC4 -= dt;
        if (o->fC4 < 0.0f) {
            o->flags90 &= ~1;
            o->flags90 |= 2;
            o->f94 = o->f68;
            o->f98 = o->f6C;
            o->f68 = o->f7C;
            o->f6C = 3.0f * o->f68;
            o->f74 = (o->f6C - o->f68) / o->f70;
        }
    }
    o->fBC += dt;
    ActorAim(aim, (Actor*)o, 1);
    aimF.x = aim[0];
    aimF.y = aim[1];
    aimF.z = aim[2];
    fn_8016D440(&euler, &aimF);
    if (0.0f != o->fA4) {
        euler.z += 0.001f * (o->fA4 * dt);
        EulerNormalize(&euler, &euler);
        fn_8016D4EC(&aimF, &euler);
        aim[0] = 4096.0f * aimF.x;
        aim[1] = 4096.0f * aimF.y;
        aim[2] = 4096.0f * aimF.z;
        fn_8009EC5C(o, aim);
    }
    yaw = euler.z;
    x = o->place.pos.x;
    y = o->place.pos.y;
    z = o->place.pos.z;
    o->fA0 = o->f7C;
    if (!(o->flags90 & 1)) {
        o->f7C = dt * o->f74 + o->f7C;
        if (o->f7C >= o->f6C) {
            if (o->blur != -1) {
                FontRelease(o->blur);
                o->blur = -1;
            }
            if (o->flags90 & 2) {
                o->fC8 = o->fB4;
                return 1;
            }
            return 0;
        }
    }
    fn_8016E1E4(box);
    box[3] = (int)(3.1415927f * o->f7C / 24.0f);
    box[0] = -box[3];
    box[4] = 0;
    {
        int dr = (int)(o->f7C - o->fA0);
        box[1] = -(dr > 10 ? dr : 10);
    }
    {
        int w = (int)(0.5f * o->f9C);
        box[5] = w > 10 ? w : 10;
        box[2] = -box[5];
    }
    if (!(o->flags90 & 1) && o->i80 != 0) {
        for (i = 0; i < 24; i++) {
            if (!(o->mask8C & (1 << i))) {
                Vec3Set(&segEuler, 15.0f * (0.5f + i) + yaw, 0.0f, 0.0f);
                MtxSetEuler((Mtx34*)&place, &segEuler);
                fn_8016D4EC(&place.pos, &segEuler);
                fn_800E1098(&place.pos, &place.pos, o->f7C);
                place.pos.x += x;
                place.pos.y += y;
                place.pos.z += z;
                PlacementToMatrix(&mtx, &place);
                {
                    int w = (int)(0.5f * o->f9C);
                    box[5] = w > 10 ? w : 10;
                    box[2] = -box[5];
                }
                if (fn_8001F45C(o, box, &mtx, 0x40000000, fn_802CF860, o) != 0) {
                    return 0;
                }
            }
        }
        {
            RingPlayer* pl = GetPlayer();
            float dist;
            d.x = o->place.pos.x;
            d.y = o->place.pos.y;
            d.z = o->place.pos.z;
            d.x -= pl->pos.x;
            d.y -= pl->pos.y;
            d.z -= pl->pos.z;
            d.z = 0.0f;
            dist = __fabsf(fn_800E1020(&d) - o->f7C);
            if (dist < lbl_804D3C8C) {
                float s = fn_802A2080();
                float t = 1.0f - (dist - lbl_804D3C88) / (lbl_804D3C8C - lbl_804D3C88);
                float k = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                if (o->f9C > 1.1920929e-07f) {
                    int a0, a1, b0, b1, n;
                    int m;
                    if (o->blur == -1) {
                        o->blur = fn_8007EF48(-1, 0, "Blur", 0, 0, 0, 0, 0, 0, 0);
                    }
                    a0 = k * (lbl_804D3CC0 - lbl_804D57F8) + lbl_804D57F8;
                    a1 = k * (lbl_804D3CC4 - lbl_804D3CB8) + lbl_804D3CB8;
                    b0 = k * (lbl_804D3CC8 - lbl_804D57FC) + lbl_804D57FC;
                    b1 = k * (lbl_804D3CCC - lbl_804D3CBC) + lbl_804D3CBC;
                    if (s < 1.0f && !(o->flags4C & 0x20000)) {
                        a0 = ScaleInt(a0, s);
                        a1 = ScaleInt(a1, s);
                        b0 = ScaleInt(b0, s);
                        b1 = ScaleInt(b1, s);
                    }
                    n = RandRange(b0, b1);
                    n = n >= 1 ? n : 1;
                    m = RandRange(a0, a1);
                    m = m >= 1 ? m : 1;
                    fn_8007EE6C(o->blur, m, n, 0, 0, 0);
                }
                {
                    int shake0 = LerpInt(lbl_804D3C90, lbl_804D3C94, k);
                    int shake1 = LerpInt(lbl_804D3C98, lbl_804D3C9C, k);
                    fn_800C5E00(pl->i248, 1, shake0, shake1, 0);
                }
                {
                    int p0 = LerpInt(lbl_804D3CA0, lbl_804D3CA4, k);
                    int p1 = LerpInt(lbl_804D3CA8, lbl_804D3CAC, k);
                    int p2 = LerpInt(lbl_804D3CB0, lbl_804D3CB4, k);
                    int q1 = p1;
                    int q2 = p2;
                    if (s < 1.0f) {
                        q1 = ScaleInt(p1, s);
                        q2 = ScaleInt(p2, 2.0f);
                    }
                    fn_800E1C04(pl->i58C, 3, p0, q1, q1, q2, q2);
                }
            } else if (o->blur != -1) {
                FontRelease(o->blur);
                o->blur = -1;
            }
        }
    }
    return 1;
}

extern "C" int fn_802CF860(HitSource* p, Hitter* source) {
    HitSource* target = p;
    Msg400Reply reply;
    HitMsg407 msg;
    if (target == 0) {
        return 0;
    }
    if (SendMsg(target->handle, 0x400, &reply) == 0 || reply.state == source->unk88 || (int)(target->handle >> 24) == 1) {
        return 0;
    }
    msg.source = source;
    msg.unk8 = source->unk88;
    msg.unk14 = source->unk80;
    msg.f0C = source->unk84;
    msg.unk4C = 1.0f;
    msg.delta1.x = target->place.pos.x - source->place.pos.x;
    msg.delta1.y = target->place.pos.y - source->place.pos.y;
    msg.delta1.z = target->place.pos.z - source->place.pos.z;
    msg.delta0 = msg.delta1;
    msg.srcPos.x = source->place.pos.x;
    msg.srcPos.y = source->place.pos.y;
    msg.srcPos.z = source->place.pos.z;
    msg.unk3C = msg.unk40 = msg.unk44 = msg.unk48 = 0;
    msg.target = target;
    msg.unk58 = 0;
    if ((int)(target->handle >> 24) == 2 && source->unk9C > 1.1920929e-07f) {
        FxStart(FxFind("finalboss_ringhit"), 0, 0);
    }
    SendMsg(target->handle, 0x407, &msg);
    return 1;
}

#include "game/msg.h"

void DeferAdd(int layer, Vec3* pos, void (*fn)(void*), void* arg);
extern "C" int fn_802CFEA4(void* data);
extern Buffer* lbl_804D57E0;
extern "C" void fn_802D02EC(void* arg);

extern "C" int fn_802CF9AC(int id, int msg, void* data) {
    Msg400* q0 = (Msg400*)data;
    RingObj* o0;
    q0->actor = 0;
    if (lbl_804D57E0 != 0) {
        RingObj* e;
        char* begin = lbl_804D57E0->mUnk0C;
        char* p = begin;
        for (; p != begin + lbl_804D57E0->mLength; p += 4) {
            e = *(RingObj**)p;
            if ((int)(e->handle & 0xFFFFFF) == id) {
                q0->actor = (Actor*)e;
                break;
            }
        }
    }
    o0 = (RingObj*)q0->actor;
    if (o0 == 0) {
        return 0;
    }
    switch (msg) {
    case 0x400: {
        Msg400* q = (Msg400*)data;
        RingObj* o = o0;
        if ((o->flags90 & 1) && o->fC4 < 0.0f) {
            q->state = 1;
        } else {
            q->state = 0;
        }
        q->f10 = 1.0f;
        q->f14 = 1.0f;
        q->flags = 0;
        q->unk1C = 0;
        return 1;
    }
    case 9: {
        RingObj* o = o0;
        Vec3 pos;
        pos.x = (float)o->place.pos.x;
        pos.y = (float)o->place.pos.y;
        pos.z = (float)o->place.pos.z;
        DeferAdd(4, &pos, fn_802D02EC, o);
        return 1;
    }
    case 0x41D: {
        Msg41D* m = (Msg41D*)data;
        RingObj* o = o0;
        switch (m->cmd) {
        case 0xCD52CF56:
            if (m->arg != 0) {
                o->flags4C |= 0x20000;
            } else {
                o->flags4C &= ~0x20000;
            }
            return 1;
        case 0x170B68B4:
            if (m->arg != 0) {
                o->flags90 |= 1;
            } else {
                o->fC4 = 1000.0f;
            }
            return 1;
        case 0x1FF464:
            if (m->arg != 0) {
                if (o->flags90 & 2) {
                    o->flags90 &= ~2;
                    o->fC0 = 1.0f;
                } else {
                    o->flags90 &= ~1;
                    o->f68 = o->f7C;
                    o->f6C = 3.0f * o->f68;
                    o->f74 = (o->f6C - o->f68) / o->f70;
                    o->f84 = 0.0f;
                    o->i80 = 0;
                }
            }
            return 1;
        default:
            return 0;
        }
    }
    case 1:
        return fn_802CFEA4(data);
    default:
        return 0;
    }
}

extern "C" int fn_802CFC54(int msg, void* data) {
    switch (msg) {
    case 0x400: {
        Msg400* q = (Msg400*)data;
        RingObj* o = (RingObj*)q->actor;
        if ((o->flags90 & 1) && o->fC4 < 0.0f) {
            q->state = 1;
        } else {
            q->state = 0;
        }
        q->f10 = 1.0f;
        q->f14 = 1.0f;
        q->flags = 0;
        q->unk1C = 0;
        return 1;
    }
    case 9: {
        RingObj* o = (RingObj*)((Msg400*)data)->actor;
        Vec3 pos;
        pos.x = (float)o->place.pos.x;
        pos.y = (float)o->place.pos.y;
        pos.z = (float)o->place.pos.z;
        DeferAdd(4, &pos, fn_802D02EC, o);
        return 1;
    }
    case 0x41D: {
        Msg41D* m = (Msg41D*)data;
        RingObj* o = (RingObj*)m->actor;
        switch (m->cmd) {
        case 0xCD52CF56:
            if (m->arg != 0) {
                o->flags4C |= 0x20000;
            } else {
                o->flags4C &= ~0x20000;
            }
            return 1;
        case 0x170B68B4:
            if (m->arg != 0) {
                o->flags90 |= 1;
            } else {
                o->fC4 = 1000.0f;
            }
            return 1;
        case 0x1FF464:
            if (m->arg != 0) {
                if (o->flags90 & 2) {
                    o->flags90 &= ~2;
                    o->fC0 = 1.0f;
                } else {
                    o->flags90 &= ~1;
                    o->f68 = o->f7C;
                    o->f6C = 3.0f * o->f68;
                    o->f74 = (o->f6C - o->f68) / o->f70;
                    o->f84 = 0.0f;
                    o->i80 = 0;
                }
            }
            return 1;
        default:
            return 0;
        }
    }
    case 1:
        return fn_802CFEA4(data);
    default:
        return 0;
    }
}

extern "C" double __frsqrte(double);
extern "C" float __fres(float);

// C stand-in for the shared VecNormalize of include/game/vecnorm.h (retail's ps_rsqrte/ps_res block, same zero
// test). The asm helper may only be used once the whole unit flips to Matching; swap it in then.
inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        double sq = (double)src->x * src->x + (double)src->y * src->y + (double)src->z * src->z;
        double r = __frsqrte(sq);
        dst->x = src->x * r;
        dst->y = src->y * r;
        dst->z = src->z * r;
        len = __fres(r);
    }
    return len;
}

// Message 1 payload: a segment test against the ring. The handler fills the hit point and the
// surface normal (both 20.12 fixed point) when the segment crosses an unhit segment of the ring.
struct RingRayMsg {
    RingObj* obj;                              // 0x00
    IVec3* seg;                                // 0x04 start, end
    int unk08;                                 // 0x08
    int unk0C;                                 // 0x0C
    int material;                              // 0x10
    int unk14;                                 // 0x14
    int unk18;                                 // 0x18
    int unk1C;                                 // 0x1C
    char pad20[0x10];
    IVec3 hit;                                 // 0x30
    IVec3 normal;                              // 0x3C
};

void ActorGetMatrix(Mtx34* m, const Actor* a);
extern "C" {
void fn_800A025C(Vec3* out, Mtx34* m, int row);
int fn_8002A274(Vec3* start, Vec3* end, Vec3* center, Vec3* axis, Vec3* out, float radius, float width);
}
extern int lbl_804D3C3C;

// Message 1: tests a segment against the ring's band; a crossing of an unhit 15-degree segment fills the
// hit point and the in-plane normal. Draft: with vecnorm.h's VecNormalize instead of VecNormalizeC this is
// at 10 diffs (the shared 0.0f constant of the wrap loop and the zero branch is f3 here, f2 in retail, and
// the fabs temps swap with it); the C stand-in frees f30/f31 and reshapes the frame (271 diffs).
extern "C" int fn_802CFEA4(void* data) {
    RingRayMsg* q = (RingRayMsg*)data;
    RingObj* o = q->obj;
    Vec3 start;
    Vec3 end;
    Vec3 axis;
    Vec3 hit;
    Vec3 d;
    int aim[3];
    Vec3 aimF;
    Vec3 euler;
    PlaceF place;
    float yaw;
    int seg;

    if (o->f9C <= 1.1920929e-07f) {
        return 0;
    }
    start.x = q->seg[0].x;
    start.y = q->seg[0].y;
    start.z = q->seg[0].z;
    end.x = q->seg[1].x;
    end.y = q->seg[1].y;
    end.z = q->seg[1].z;
    ActorGetMatrix((Mtx34*)&place, (Actor*)o);
    fn_800A025C(&axis, (Mtx34*)&place, 2);
    if (fn_8002A274(&start, &end, &place.pos, &axis, &hit, o->f7C, o->f9C) != 0) {
        d.x = hit.x - place.pos.x;
        d.y = hit.y - place.pos.y;
        d.z = hit.z - place.pos.z;
        d.z = 0.0f;
        if (d.x * d.x + d.y * d.y + d.z * d.z > 0.997f * (o->f7C * o->f7C)) {
            fn_8016D440(&euler, &d);
            yaw = euler.z;
            ActorAim(aim, (Actor*)o, 1);
            aimF.x = aim[0];
            aimF.y = aim[1];
            aimF.z = aim[2];
            fn_8016D440(&euler, &aimF);
            yaw -= euler.z;
            while (yaw > 360.0f) {
                yaw -= 360.0f;
            }
            while (yaw < 0.0f) {
                yaw += 360.0f;
            }
            seg = (int)(yaw / 15.0f) % 24;
            o->maskCC |= 1 << seg;
            if (!(o->mask8C & (1 << seg))) {
                q->hit.x = hit.x;
                q->hit.y = hit.y;
                q->hit.z = hit.z;
                VecNormalizeC(&d, &d);
                q->normal.x = 4096.0f * d.x;
                q->normal.y = 4096.0f * d.y;
                q->normal.z = 4096.0f * d.z;
                q->material = lbl_804D3C3C;
                q->unk14 = 0;
                q->unk18 = 0;
                q->unk1C = -1;
                return 1;
            }
        }
    }
    return 0;
}

extern int lbl_804D3C40;
extern int lbl_804D3C44;
extern int lbl_804D57E4;
extern float lbl_804D3C48;
extern float lbl_804D3C4C;
extern float lbl_804D3C50;
extern float lbl_804D3C54;
extern float lbl_804D3C58;
extern float lbl_804D3C5C;
extern float lbl_804D3C60;
extern float lbl_804D3C64;
extern float lbl_804D3C68;
extern float lbl_804D3C6C;
extern float lbl_804D3C70;
extern float lbl_804D3C74;
extern float lbl_804D3C78;
extern float lbl_804D3C7C;
extern float lbl_804D3C80;
extern float lbl_804D3C84;
int AssetFind(unsigned long a, unsigned long b);
int ActorCount();
RingPlayer* ActorGet(int i);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorFn800231A8(Actor* a);

// Spawns a ring, registers it in the global ring list and returns its handle; every player is then given
// blur and rumble settings by distance (unless the ring is a ray ring).
extern "C" int fn_802D1640(float rStart, float rEnd, float f84, float growTime, float delay, float width,
                           float spin, float rise, HitSource* owner, Vec3* pos, unsigned long hash,
                           unsigned long mask, int flag, float low, float high, float fB4) {
    RingObj* o;
    Placement place;
    int aim[3];
    Vec3 aimF;
    Vec3 euler;
    Vec3 d;
    int* box;
    int h;
    int rz;
    int i;

    if (owner == 0 || pos == 0) {
        return -1;
    }
    o = (RingObj*)VAlloc(0xD0);
    if (o == 0) {
        return -1;
    }
    lbl_804D57E4++;
    if (lbl_804D57E4 > 0xFFFFFF) {
        lbl_804D57E4 = 1;
    }
    if (width > 1.1920929e-07f && lbl_804D3C3C == -1) {
        lbl_804D3C3C = AssetFind(0xF2E2BEB8, 0x35E0C459);
        lbl_804D3C40 = AssetFind(0xF2E2BEB8, 0x92373E14);
    } else if (width <= 1.1920929e-07f && lbl_804D3C44 == -1) {
        lbl_804D3C44 = AssetFind(0xF2E2BEB8, 0x4A9BE9A9);
    }
    place = owner->place;
    rz = 100;
    place.pos.x = (int)pos->x;
    place.pos.y = (int)pos->y;
    place.pos.z = (int)pos->z;
    h = (int)(0.5f * width);
    if (h > 100) {
        rz = h;
    }
    box = o->box;
    box[4] = box[3] = (int)rEnd;
    box[5] = rz;
    box[0] = -box[3];
    box[1] = -box[4];
    box[2] = -box[5];
    ActorFn8002378C((Actor*)o, (lbl_804D57E4 & 0xFFFFFF) | 0x1A000000, &place, fn_802CFC54,
                    box, box, 0);
    ActorFn800231A8((Actor*)o);
    o->flags4C = 0x44;
    if (width > 1.1920929e-07f) {
        o->flags4C |= 8;
    }
    *(RingObj**)lbl_804D57E0->Insert((char*)(lbl_804D57E0->mUnk0C + lbl_804D57E0->mLength), 4) = o;
    o->f7C = rStart;
    o->f68 = rStart;
    o->f6C = rEnd;
    o->f70 = growTime;
    o->i80 = hash;
    o->f84 = f84;
    o->mask8C = mask;
    o->i88 = owner->handle;
    o->f74 = (o->f6C - o->f68) / o->f70;
    o->f78 = delay;
    o->f9C = width;
    o->blur = -1;
    o->flags90 = 0;
    o->fBC = 0.0f;
    o->fC0 = -1.0f;
    o->fC4 = -1.0f;
    o->fC8 = -1.0f;
    o->fB4 = fB4;
    o->fA4 = spin;
    o->fA8 = rise;
    o->fAC = low;
    o->fB0 = high;
    if (flag != 0) {
        o->flags90 |= 1;
    }
    ActorAim(aim, (Actor*)o, 1);
    aimF.x = aim[0];
    aimF.y = aim[1];
    aimF.z = aim[2];
    fn_8016D440(&euler, &aimF);
    if (!(o->flags90 & 1)) {
        for (i = 0; i < ActorCount(); i++) {
            RingPlayer* pl = ActorGet(i);
            float t;
            d.x = pl->pos.x - pos->x;
            d.y = pl->pos.y - pos->y;
            d.z = pl->pos.z - pos->z;
            t = 1.0f - (fn_800E1020(&d) - lbl_804D3C48) / (lbl_804D3C4C - lbl_804D3C48);
            if (t < 0.0f) {
                t = 0.0f;
            } else if (t > 1.0f) {
                t = 1.0f;
            }
            {
                int s0 = LerpInt(lbl_804D3C50, lbl_804D3C54, t);
                int s1 = LerpInt(lbl_804D3C58, lbl_804D3C5C, t);
                fn_800C5E00(pl->i248, 1, s0, s1, 0);
            }
            {
                int p0 = LerpInt(lbl_804D3C60, lbl_804D3C64, t);
                int p1 = LerpInt(lbl_804D3C68, lbl_804D3C6C, t);
                int p2 = LerpInt(lbl_804D3C70, lbl_804D3C74, t);
                int p3 = LerpInt(lbl_804D3C78, lbl_804D3C7C, t);
                int p4 = LerpInt(lbl_804D3C80, lbl_804D3C84, t);
                fn_800E1C04(pl->i58C, 3, p0, p1, p3, p2, p4);
            }
        }
    }
    return o->handle;
}

extern int lbl_804D3C0C, lbl_804D3C10, lbl_804D3C14, lbl_804D3C18, lbl_804D3C1C, lbl_804D3C20;
extern int lbl_804D3C24, lbl_804D3C28, lbl_804D3C2C, lbl_804D3C30, lbl_804D3C34, lbl_804D3C38;
extern int lbl_804D57E8, lbl_804D57EC, lbl_804D57F0, lbl_804D57F4;
extern float lbl_804D3C00;
extern float lbl_804D3C04;
struct RingCamera {
    char pad00[0x24];
    Vec3 pos;                                  // 0x24
};
extern "C" {
RingCamera* fn_800C6448(void);
void fn_800092CC(void);
int fn_80010448(int id, int alpha);
int fn_80010330(int id, int alpha);
}
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);

// Ring draw (deferred from the 0x9 message): quads over every unhit 15-degree segment of the ring band.
extern "C" void fn_802D02EC(void* arg) {
    RingObj* o = (RingObj*)arg;
    int aim[3];
    Vec3 aimF;
    Vec3 euler;
    Vec3 e0, e1, e2;
    Vec3 p0, p2, p1;
    Vec3 cam;
    Vec3 q0, q2;
    Vec3 r0, r2;
    Vec3 s0, s2;
    RingCamera* camObj;
    float ez;
    float cx, cy, cz;
    float ang;
    float fade;
    int seg;
    int n0, n1, k;
    int a0, a1, a2, a3;
    int b0, b1, b2, b3;

    if (!(o->f78 > 0.0f)) {
        ActorAim(aim, (Actor*)o, 1);
        aimF.x = aim[0];
        aimF.y = aim[1];
        aimF.z = aim[2];
        fn_8016D440(&euler, &aimF);
        ez = euler.z;
        camObj = fn_800C6448();
        cx = o->place.pos.x;
        cy = o->place.pos.y;
        cz = o->place.pos.z;
        if (!(o->flags90 & 1)) {
            float lo = o->f6C - lbl_804D3C00;
            if (o->f7C > lo) {
                float t;
                fade = 0.0f;
                t = 1.0f - (o->f7C - lo) / (o->f6C - lo);
                if (t >= 0.0f) {
                    if (t > 1.0f) {
                        fade = 1.0f;
                    } else {
                        fade = t;
                    }
                }
            } else {
                fade = 1.0f;
            }
        } else {
            if (o->fBC < lbl_804D3C04) {
                fade = o->fBC / lbl_804D3C04;
            } else {
                fade = 1.0f;
            }
        }
        if (o->fC0 >= 0.0f) {
            float f = o->fC0 / lbl_804D3C08;
            if (fade > f) {
                fade = f;
            }
        }
        if (o->fC4 >= 0.0f) {
            fade = 0.5f + fn_800A1394(180.0f * o->fC4 / 200.0f) / 0.5f;
        }
        fn_800092CC();
        GXEnableTexOffsets(GX_TEXCOORD0, GX_TRUE, GX_FALSE);
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GfxSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        seg = 0;
        do {
            n0 = -1;
            n1 = -1;
            if (!(o->mask8C & (1 << seg))) {
                for (k = 1; k < 3; k++) {
                    int lo = seg - k;
                    int hi = seg + k;
                    while (lo < 0) {
                        lo += 24;
                    }
                    while (hi >= 24) {
                        hi -= 24;
                    }
                    if (o->mask8C & (1 << lo)) {
                        n0 = k;
                        n1 = k + 1;
                        break;
                    }
                    if (o->mask8C & (1 << hi)) {
                        n1 = k;
                        n0 = k + 1;
                        break;
                    }
                }
                {
                    float m = 15.0f * seg;
                    ang = ez + m;
                }
                Vec3Set(&e0, ang, 0.0f, 0.0f);
                fn_8016D4EC(&p0, &e0);
                fn_800E1098(&p0, &p0, o->f7C);
                p0.x += cx;
                p0.y += cy;
                p0.z += cz;
                Vec3Set(&e1, 7.5f + ang, 0.0f, 0.0f);
                fn_8016D4EC(&p1, &e1);
                fn_800E1098(&p1, &p1, o->f7C);
                p1.x += cx;
                p1.y += cy;
                p1.z += cz;
                Vec3Set(&e2, 15.0f + ang, 0.0f, 0.0f);
                fn_8016D4EC(&p2, &e2);
                fn_800E1098(&p2, &p2, o->f7C);
                p2.x += cx;
                p2.y += cy;
                p2.z += cz;
                cam.x = p1.x - camObj->pos.x;
                cam.y = p1.y - camObj->pos.y;
                cam.z = p1.z - camObj->pos.z;
                fn_800E1020(&cam);
                if (o->f9C > 1.1920929e-07f) {
                    if (n0 == -1 || n1 == -1) {
                        a0 = b0 = lbl_804D3C24;
                        a1 = b1 = lbl_804D3C28;
                        a2 = b2 = lbl_804D3C2C;
                        a3 = b3 = lbl_804D3C30;
                    } else {
                        float w = 1.0f - ((float)n0 - 1.0f) / 2.0f;
                        float iw = 1.0f - w;
                        float w2;
                        float iw2;
                        a0 = (int)((float)lbl_804D3C34 * w + (float)lbl_804D3C24 * iw);
                        a1 = (int)((float)lbl_804D57F0 * w + (float)lbl_804D3C28 * iw);
                        a2 = (int)((float)lbl_804D57F4 * w + (float)lbl_804D3C2C * iw);
                        a3 = (int)((float)lbl_804D3C38 * w + (float)lbl_804D3C30 * iw);
                        w2 = 1.0f - ((float)n1 - 1.0f) / 2.0f;
                        iw2 = 1.0f - w2;
                        b0 = (int)((float)lbl_804D3C34 * w2 + (float)lbl_804D3C24 * iw2);
                        b1 = (int)((float)lbl_804D57F0 * w2 + (float)lbl_804D3C28 * iw2);
                        b2 = (int)((float)lbl_804D57F4 * w2 + (float)lbl_804D3C2C * iw2);
                        b3 = (int)((float)lbl_804D3C38 * w2 + (float)lbl_804D3C30 * iw2);
                    }
                } else {
                    if (n0 == -1 || n1 == -1) {
                        a0 = b0 = lbl_804D3C0C;
                        a1 = b1 = lbl_804D3C10;
                        a2 = b2 = lbl_804D3C14;
                        a3 = b3 = lbl_804D3C18;
                    } else {
                        float w = 1.0f - ((float)n0 - 1.0f) / 2.0f;
                        float iw = 1.0f - w;
                        float w2;
                        float iw2;
                        a0 = (int)((float)lbl_804D3C1C * w + (float)lbl_804D3C0C * iw);
                        a1 = (int)((float)lbl_804D57E8 * w + (float)lbl_804D3C10 * iw);
                        a2 = (int)((float)lbl_804D57EC * w + (float)lbl_804D3C14 * iw);
                        a3 = (int)((float)lbl_804D3C20 * w + (float)lbl_804D3C18 * iw);
                        w2 = 1.0f - ((float)n1 - 1.0f) / 2.0f;
                        iw2 = 1.0f - w2;
                        b0 = (int)((float)lbl_804D3C1C * w2 + (float)lbl_804D3C0C * iw2);
                        b1 = (int)((float)lbl_804D57E8 * w2 + (float)lbl_804D3C10 * iw2);
                        b2 = (int)((float)lbl_804D57EC * w2 + (float)lbl_804D3C14 * iw2);
                        b3 = (int)((float)lbl_804D3C20 * w2 + (float)lbl_804D3C18 * iw2);
                    }
                }
                if (fade != 1.0f) {
                    a3 = (int)((float)a3 * fade);
                    b3 = (int)((float)b3 * fade);
                }
                if (o->f9C > 1.1920929e-07f) {
                    switch (fn_80010448(lbl_804D3C3C, 1)) {
                    case 2:
                        fn_80010330(lbl_804D3C3C, 1);
                        break;
                    case 8:
                    case 0:
                        fn_80010448(-3, 1);
                        break;
                    }
                    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
                    GXPosition3f32(p0.x, p0.y, -(0.5f * o->f9C - p0.z));
                    GXColor4u8(a0, a1, a2, a3);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(p0.x, p0.y, 0.5f * o->f9C + p0.z);
                    GXColor4u8(a0, a1, a2, a3);
                    GXTexCoord2f32(0.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(p2.x, p2.y, 0.5f * o->f9C + p2.z);
                    GXColor4u8(b0, b1, b2, b3);
                    GXTexCoord2f32(1.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(p2.x, p2.y, -(0.5f * o->f9C - p2.z));
                    GXColor4u8(b0, b1, b2, b3);
                    GXTexCoord2f32(1.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    switch (fn_80010448(lbl_804D3C40, 1)) {
                    case 2:
                        fn_80010330(lbl_804D3C40, 1);
                        break;
                    case 8:
                    case 0:
                        fn_80010448(-3, 1);
                        break;
                    }
                    fn_8016D4EC(&q0, &e0);
                    fn_800E1098(&q0, &q0, 0.98f * o->f7C);
                    q0.x += cx;
                    q0.y += cy;
                    q0.z += cz;
                    fn_8016D4EC(&q2, &e2);
                    fn_800E1098(&q2, &q2, 0.98f * o->f7C);
                    q2.x += cx;
                    q2.y += cy;
                    q2.z += cz;
                    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
                    GXPosition3f32(q0.x, q0.y, -(0.5f * o->f9C - q0.z));
                    GXColor4u8(a0, a1, a2, a3);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(q0.x, q0.y, 0.5f * o->f9C + q0.z);
                    GXColor4u8(a0, a1, a2, a3);
                    GXTexCoord2f32(0.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(q2.x, q2.y, 0.5f * o->f9C + q2.z);
                    GXColor4u8(b0, b1, b2, b3);
                    GXTexCoord2f32(1.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(q2.x, q2.y, -(0.5f * o->f9C - q2.z));
                    GXColor4u8(b0, b1, b2, b3);
                    GXTexCoord2f32(1.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    if (!(o->flags90 & 1)) {
                        fn_8016D4EC(&r0, &e0);
                        fn_800E1098(&r0, &r0, -(8.0f * (o->f7C - o->fA0) - o->f7C));
                        r0.x += cx;
                        r0.y += cy;
                        r0.z += cz;
                        fn_8016D4EC(&r2, &e2);
                        fn_800E1098(&r2, &r2, -(8.0f * (o->f7C - o->fA0) - o->f7C));
                        r2.x += cx;
                        r2.y += cy;
                        r2.z += cz;
                        GXBegin(GX_QUADS, GX_VTXFMT2, 8);
                        GXPosition3f32(p0.x, p0.y, -(0.5f * o->f9C - p0.z));
                        GXColor4u8(a0, a1, a2, a3);
                        GXTexCoord2f32(0.0f, 0.5f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(r0.x, r0.y, -(0.5f * o->f9C - r0.z));
                        GXColor4u8(a0, a1, a2, 0);
                        GXTexCoord2f32(0.0f, 1.0f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(r2.x, r2.y, -(0.5f * o->f9C - r2.z));
                        GXColor4u8(b0, b1, b2, 0);
                        GXTexCoord2f32(1.0f, 1.0f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(p2.x, p2.y, -(0.5f * o->f9C - p2.z));
                        GXColor4u8(b0, b1, b2, b3);
                        GXTexCoord2f32(1.0f, 0.5f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(p0.x, p0.y, 0.5f * o->f9C + p0.z);
                        GXColor4u8(a0, a1, a2, a3);
                        GXTexCoord2f32(0.0f, 0.5f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(r0.x, r0.y, 0.5f * o->f9C + r0.z);
                        GXColor4u8(a0, a1, a2, 0);
                        GXTexCoord2f32(0.0f, 1.0f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(r2.x, r2.y, 0.5f * o->f9C + r2.z);
                        GXColor4u8(b0, b1, b2, 0);
                        GXTexCoord2f32(1.0f, 1.0f);
                        GXTexCoord2f32(0.0f, 0.0f);
                        GXPosition3f32(p2.x, p2.y, 0.5f * o->f9C + p2.z);
                        GXColor4u8(b0, b1, b2, b3);
                        GXTexCoord2f32(1.0f, 0.5f);
                        GXTexCoord2f32(0.0f, 0.0f);
                    }
                } else {
                    fn_8016D4EC(&s0, &e0);
                    fn_800E1098(&s0, &s0, 0.2f * o->f7C);
                    s0.x += cx;
                    s0.y += cy;
                    s0.z += cz;
                    fn_8016D4EC(&s2, &e2);
                    fn_800E1098(&s2, &s2, 0.2f * o->f7C);
                    s2.x += cx;
                    s2.y += cy;
                    s2.z += cz;
                    switch (fn_80010448(lbl_804D3C44, 1)) {
                    case 2:
                        fn_80010330(lbl_804D3C44, 1);
                        break;
                    case 8:
                    case 0:
                        fn_80010448(-3, 1);
                        break;
                    }
                    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
                    GXPosition3f32(s0.x, s0.y, p0.z);
                    GXColor4u8(a0, a1, a2, 0.2f * (float)a3);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(p0.x, p0.y, p0.z);
                    GXColor4u8(a0, a1, a2, a3);
                    GXTexCoord2f32(0.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(p2.x, p2.y, p2.z);
                    GXColor4u8(b0, b1, b2, b3);
                    GXTexCoord2f32(1.0f, 1.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                    GXPosition3f32(s2.x, s2.y, p2.z);
                    GXColor4u8(b0, b1, b2, 0.2f * (float)b3);
                    GXTexCoord2f32(1.0f, 0.0f);
                    GXTexCoord2f32(0.0f, 0.0f);
                }
            }
            seg++;
        } while (seg < 24);
    }
}

// The weak list-class helpers (4-byte pointer elements) emitted after the file's own functions.
class ActionListBase : public Buffer {
public:
    virtual ~ActionListBase();
};

ActionListBase::~ActionListBase() {
    Free();
}

void ActionListArrayClear(void* begin, void* end);
void ActionListArrayNop(void* begin, void* end);

void ActionListArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    ActionListArrayClear(begin, (u8*)begin + (size & ~3u));
}

void ActionListArrayDestruct(void* self, void* begin, u32 size) {
    u32 start = (u32)begin;
    ActionListArrayNop((void*)start, (void*)(start + (size & ~3u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)begin, size);
}

int ActionListElementSize(void) {
    return 4;
}

void ActionListArrayClear(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}

void ActionListArrayNop(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}
