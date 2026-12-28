// u_80227DD8.cpp (0x80227DD8-0x8022A180), split from the old u_80226DE8 range: a texture-plotting overlay
// (TurfPlotPixel, GXInitTexObj, a 0x8049EF60 texture block) and the actor list at .sbss 0x804D5418.
// Boundary evidence:
// - .sdata2: own pool 0x804D9678-0x804D96F0 (0.0f at 0x804D967C, int-to-float doubles 0x804D96B0/0x804D96B8);
//   the previous file has its own 0.0f at 0x804D9660 and the next its own at 0x804D96F0. fn_80227DD8 is the
//   first reader, fn_8022A170 the last.
// - .rodata 0x80349CB8-0x80349CC8 (a 16-byte zero initialiser read by fn_80227DD8), .sbss 0x804D5418-0x804D542C.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include <dolphin/gx.h>
#include "game/types.h"

#undef NULL
#define NULL 0   // C++ null for the object pointers below (the SDK headers define (void*)0)

struct Vec2f {
    float x, y;
};

// Integer bounding box (as in u_8016D6BC.cpp).
struct IBox {
    IVec3 min, max;
};

// The textured triangle meshes this unit draws (64 slots in lbl_804D5418). The position, colour and texture
// coordinate arrays follow the object in one allocation (fn_80228D0C).
struct Actor {
    Mtx34 matrix;    // 0x00
    u32 pad30[2];
    u32 handle;      // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;       // 0x50: bit 0 = draw this frame
    Vec3* pos;       // 0x54
    GXColor* color;  // 0x58
    Vec2f* uv;       // 0x5C
    s16 count;       // 0x60: vertices
    s16 texture;     // 0x62: texture id, -1 for the built-in spot texture
    float age;       // 0x64
    float fadeIn;    // 0x68
    float life;      // 0x6C
    float fadeOut;   // 0x70
};

// The built-in spot texture and its 32x32 I8 image (retail addresses the image from the object's base).
struct SpotTexture {
    GXTexObj obj;
    u8 data[0x400];
};

extern Actor** lbl_804D5418;     // 64 slots, indexed by the low 24 bits of the handle
extern SpotTexture lbl_8049EF60;
extern IBox lbl_8049F380;        // bounding box shared by all of them

void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void ActorGetMatrix(Mtx34* m, const Actor* actor);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
int ActorSetOwnerLayer(Actor* actor, int layer);
void ActorUnlinkOwnerObjects(Actor* actor);
void* VAlloc(int size);
void VFree(void* p);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
void GfxSetBlendMode(int a, int b, int c, int d);
void GfxLoadTexObj(GXTexObj* obj, int map);
void CubeTevOneStageSwapA();
void MtxExpandPacked(float* in, float* out);
void TurfPlotPixel(u8* base, int width, int y, int x, u8 value);
extern "C" {
void fn_800087E8(int a, int b, int c, int d);
void fn_80009324(Mtx34* view, int mode);
void fn_800097F0(void);
void fn_8000FF7C(void);
void fn_80010330(int tex, int mode);
int fn_80010448(int tex, int mode);
int fn_801D89A4(int mode);
float fn_800A1394(float deg);
void fn_8016E1E4(IBox* bounds);
void fn_8016E13C(IBox* bounds, const IVec3* pts, int count);
int fn_80228F14(int mode, Actor** pp);
}

// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (lfs/ps_rsqrte/ps_res/stfs); kept in C while the unit does not fully match.
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

// The decal projector (fn_80229838 - fn_8022A170): a box of six planes placed on a surface; the triangles of
// the level inside it are clipped against the planes and collected into one mesh. Type and member names are
// descriptive guesses.
struct DecalPoint : Vec3 {
    DecalPoint() { z = y = x = 0.0f; }
    DecalPoint& operator=(const Vec3& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
};

struct DecalTexCoord : Vec2f {
    DecalTexCoord() { y = x = 0.0f; }
};

struct DecalColor : Quat {   // r, g, b, a
    DecalColor() {
        x = y = z = 0.0f;
        w = 1.0f;
    }
};

struct DecalPlane {
    DecalPoint n;
    float d;
    DecalPlane() : d(0.0f) {}
};

struct DecalTri {
    u16 v[3];
};

struct Decal {
    DecalPoint center;       // 0x00
    DecalPoint dir;          // 0x0C
    DecalPlane planes[6];    // 0x18: +right, -right, +up, -up, back, front
    int numVerts;            // 0x78
    int numTris;             // 0x7C
    DecalPoint pos[256];     // 0x80
    DecalTexCoord uv[256];   // 0xC80
    DecalColor color[256];   // 0x1480
    DecalTri tris[256];      // 0x2480 (size not seen)

    Decal(const Vec3& at, const Vec3& facing, const Vec3& right, float width, float height, float depth);
};

// A mesh found by the box query (fn_8001F368) and the triangle of it that was hit.
struct DecalCorner {
    u16 vertex;
    u16 unk2[4];
};

struct DecalCorners {
    u32 unk0[3];
    DecalCorner corner[1];   // 0x0C
};

struct DecalMesh {
    u8 unk0[0x2C];
    DecalCorners* corners;   // 0x2C
    u32 unk30;
    DecalPoint* pos;         // 0x34
    DecalPoint* nrm;         // 0x38
};

struct DecalHit {
    DecalMesh* mesh;
    int first;               // first corner of the triangle
};

struct DecalHitList {
    int count;
    int capacity;
    DecalHit* data;

    DecalHitList(int n) : count(0), capacity(0), data(0) {
        data = (DecalHit*)VAlloc(n * sizeof(DecalHit));
        capacity = n;
    }
    ~DecalHitList() {
        if (data != NULL) {
            VFree(data);
        }
    }
    DecalHit* At(int i) {
        if (data != NULL && i >= 0 && i < count) {
            return data + i;
        }
        return NULL;
    }
};

struct DecalBox {
    Vec3 min;
    Vec3 max;
};

extern "C" int fn_8001F368(const DecalBox* box, int* count);

extern int __float_nan[];

// Classify a float the way the standard fpclassify macro does: 1 NaN, 2 inf,
// 3 zero, 5 subnormal, 4 anything else. (Same helpers as u_80272060.)
static inline int FpClassifyF(float x)
{
    switch (*(u32*)&x & 0x7F800000U) {
    case 0x7F800000U:
        if (*(u32*)&x & 0x007FFFFFU) {
            return 1;
        }
        return 2;
    case 0:
        if (*(u32*)&x & 0x007FFFFFU) {
            return 5;
        }
        return 3;
    default:
        return 4;
    }
}

static inline float SqrtF(float x)
{
    static const double _half = 0.5;
    static const double _three = 3.0;

    if (x > 0.0f) {
        double dmag = (double)x;
        double guess = __frsqrte(dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        return (float)(dmag * guess);
    } else if (x < 0.0) {
        return *(float*)__float_nan;
    } else if (FpClassifyF(x) == 1) {
        return *(float*)__float_nan;
    }
    return x;
}

static inline float Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Dot(n, a - b) without the temporary.
static inline float DotDelta(const Vec3& n, const Vec3& a, const Vec3& b) {
    return n.x * (a.x - b.x) + n.y * (a.y - b.y) + n.z * (a.z - b.z);
}

static inline float Length(const Vec3& v) {
    if (!((*(const u32*)&v.x | *(const u32*)&v.y | *(const u32*)&v.z) & 0x7FFFFFFF)) {
        return 0.0f;
    }
    return SqrtF(Dot(v, v));
}

static inline Vec3 Scale(const Vec3& a, float s) {
    Vec3 r;
    r.x = a.x * s;
    r.y = a.y * s;
    r.z = a.z * s;
    return r;
}

// (p1 - p0) x (p2 - p0).
static inline void TriNormal(Vec3& r, const Vec3& p0, const Vec3& p1, const Vec3& p2) {
    float ax = p1.x - p0.x;
    float ay = p1.y - p0.y;
    float az = p1.z - p0.z;
    float bx = p2.x - p0.x;
    float by = p2.y - p0.y;
    float bz = p2.z - p0.z;
    r.x = ay * bz - az * by;
    r.y = az * bx - ax * bz;
    r.z = ax * by - ay * bx;
}

extern int lbl_804D541C;
extern int lbl_804D5420;
extern int lbl_804D5424;
extern int lbl_804D5428;

extern "C" int fn_800C5B6C(Vec3* pos, float radius);
extern "C" float fn_800C5A44(Vec3* normal);
extern "C" float fn_800C5920(Vec3* pos);
extern "C" void fn_8016D4EC(Vec3* out, Vec3* angles);
extern "C" void fn_800A0030(Vec3* out, PlaceF* m, Vec3* in);
extern "C" void fn_800A0168(PlaceF* out, PlaceF* in);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float scale);
extern "C" int rand(void);
extern "C" Actor* fn_80228D0C(int count, PlaceF* place);
extern "C" float __fres(float);
float __fabsf(float x);
void LinkInfoInit(void* info);
void Vec3Set(Vec3* v, float x, float y, float z);
void BasisFromVecs(float* m, Vec3* a, Vec3* b, Vec3* facing);

// C stand-in for the shared VecNormalize asm block (include/game/vecnorm.h; same copy as in u_801DE7A0 and
// u_800BAA14), which may only be used once the whole unit matches.
static inline float VecNormalize(Vec3* dst, const Vec3* src) {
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

// Component stores. Inline: retail loads the three (two) source components last to first and then stores them
// first to last, as for the arguments of an inlined set(x, y, z).
static inline void VecSet(Vec3& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void VecSet(IVec3& v, int n) {
    v.x = n;
    v.y = n;
    v.z = n;
}

static inline void VecAdd(Vec3& v, const Vec3& a) {
    v.x += a.x;
    v.y += a.y;
    v.z += a.z;
}

static inline void UvSet(Vec2f& t, float u, float v) {
    t.x = u;
    t.y = v;
}

static inline void ColorSet(GXColor& c, u8 r, u8 g, u8 b, u8 a) {
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
}

// One vertex of the flat quad. Inline: retail repeats the block for each of its six vertices.
static inline void SetVertex(Actor* actor, int i, const Vec3& p, float u, float v, u8 r, u8 g, u8 b) {
    Vec3& pos = actor->pos[i];
    pos.x = p.x;
    pos.y = p.y;
    pos.z = p.z;
    UvSet(actor->uv[i], u, v);
    ColorSet(actor->color[i], r, g, b, 0xFF);
}

// Puts a mark of the given size on the surface at pos. Small ones are a flat quad turned by a random angle;
// large ones are projected onto the level triangles around them (Decal).
extern "C" void fn_80227DD8(float size, Vec3* pos, Vec3* normal, u8 r, u8 g, u8 b, int texture, float fadeIn,
                            float life, float fadeOut) {
    float lift = 3.0f;

    if (fn_800C5B6C(pos, size) == 0) {
        return;
    }
    if (fn_800C5A44(normal) > 0.0f) {
        return;
    }
    if (fn_800C5920(pos) > 100000000.0f) {
        lift = 64.0f;
        if (life <= 0.0f) {
            life = 5000.0f;
            fadeOut = 2000.0f;
        }
    }
    if (lbl_804D5418 != NULL && pos != NULL && normal != NULL) {
        float reach = size / 2.0f;
        if (reach > lbl_8049F380.max.x) {
            IVec3 extent = { 0, 0, 0 };
            VecSet(extent, (int)reach);
            fn_8016E13C(&lbl_8049F380, &extent, 1);
            extent.x = -extent.x;
            extent.y = -extent.y;
            extent.z = -extent.z;
            fn_8016E13C(&lbl_8049F380, &extent, 1);
        }

        PlaceF place;
        LinkInfoInit(&place);
        fn_800E1098(&place.pos, normal, lift);
        VecAdd(place.pos, *pos);

        Actor* actor;
        if (size < 48.0f) {
            actor = fn_80228D0C(6, &place);
            if (actor == NULL) {
                return;
            }
            float half = FastSqrt(size * size + size * size);

            Vec3 angles;
            Vec3 n;
            VecNormalize(&n, normal);
            PlaceF basis;
            BasisFromVecs(&basis.rot.m[0][0], NULL, NULL, &n);
            fn_800A0168(&basis, &basis);
            basis.pos.x = place.pos.x;
            basis.pos.y = place.pos.y;
            basis.pos.z = place.pos.z;

            Vec3Set(&angles, 360.0f * (rand() / 32767.0f), 0.0f, 0.0f);
            fn_8016D4EC(&n, &angles);
            Vec3 c0;
            fn_800A0030(&c0, &basis, &n);
            fn_800E1098(&c0, &c0, half);
            angles.z += 90.0f;
            fn_8016D4EC(&n, &angles);
            Vec3 c1;
            fn_800A0030(&c1, &basis, &n);
            fn_800E1098(&c1, &c1, half);
            angles.z += 90.0f;
            fn_8016D4EC(&n, &angles);
            Vec3 c2;
            fn_800A0030(&c2, &basis, &n);
            fn_800E1098(&c2, &c2, half);
            angles.z += 90.0f;
            fn_8016D4EC(&n, &angles);
            Vec3 c3;
            fn_800A0030(&c3, &basis, &n);
            fn_800E1098(&c3, &c3, half);

            SetVertex(actor, 0, c0, 0.0f, 0.0f, r, g, b);
            SetVertex(actor, 1, c1, 0.0f, 1.0f, r, g, b);
            SetVertex(actor, 2, c2, 1.0f, 1.0f, r, g, b);
            SetVertex(actor, 3, c0, 0.0f, 0.0f, r, g, b);
            SetVertex(actor, 4, c2, 1.0f, 1.0f, r, g, b);
            SetVertex(actor, 5, c3, 1.0f, 0.0f, r, g, b);
        } else {
            Vec3 at;
            VecSet(at, pos->x, pos->y, pos->z);
            Vec3 facing;
            VecSet(facing, normal->x, normal->y, normal->z);
            PlaceF basis;
            BasisFromVecs(&basis.rot.m[0][0], NULL, NULL, normal);
            Vec3 right;
            right.x = basis.rot.m[0][0];
            right.y = basis.rot.m[0][1];
            right.z = basis.rot.m[1][2];   // sic: not the third element of the same row or column
            Decal decal(at, facing, right, size, size, size);

            actor = fn_80228D0C(decal.numTris * 3, &place);
            if (actor == NULL) {
                return;
            }
            for (int i = 0; i != decal.numTris; i++) {
                const u16* v = decal.tris[i].v;
                for (int k = 0; k < 3; k++) {
                    int n = i * 3 + k;
                    const DecalPoint& p = decal.pos[v[k]];
                    VecSet(actor->pos[n], p.x, p.y, p.z);
                    Vec3& d = actor->pos[n];
                    d.x -= pos->x;
                    d.y -= pos->y;
                    d.z -= pos->z;
                    ColorSet(actor->color[n], r, g, b, 255.0f * decal.color[v[k]].w);
                    const DecalTexCoord& t = decal.uv[v[k]];
                    UvSet(actor->uv[n], t.x, t.y);
                }
            }
        }
        actor->texture = texture;
        actor->fadeIn = fadeIn;
        actor->fadeOut = fadeOut;
        actor->life = life;
    }
}

extern "C" void fn_802285D8(float size, Vec3* pos, Vec3* normal, u8 r, u8 g, u8 b);
void fn_802285D8(float size, Vec3* pos, Vec3* normal, u8 r, u8 g, u8 b) {
    fn_80227DD8(size, pos, normal, r, g, b, -1, 0.0f, 0.0f, 0.0f);
}
//@@end
// Frees every mesh and the slot table.
extern "C" void fn_80228608(void) {
    int i;

    if (lbl_804D5418 != 0) {
        for (i = 0; i != 64; i++) {
            if (lbl_804D5418[i] != 0) {
                ActorUnlinkOwnerObjects(lbl_804D5418[i]);
                VFree(lbl_804D5418[i]);
            }
        }
        VFree(lbl_804D5418);
        lbl_804D5418 = 0;
    }
}
//@@80228688
// Draws every mesh marked for this frame and clears the mark. Vertex colours fade towards white while a mesh
// appears and disappears.
extern "C" void fn_80228688(void) {
    Mtx34 view;
    Mtx34 mtx;
    int lastTexture = 0;
    int prevMode;
    int i;

    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    prevMode = fn_801D89A4(0);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GfxSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    for (i = 0; i != 64; i++) {
        Actor* actor = lbl_804D5418[i];
        if (actor != NULL) {
            if (actor->flags & 1) {
                float fade;

                s16 texture = actor->texture;
                if (lastTexture != texture) {
                    lastTexture = texture;
                    if (texture >= 0) {
                        switch (fn_80010448(lastTexture, 1)) {
                        case 2:
                            fn_80010330(actor->texture, 1);
                            break;
                        case 0:
                        case 8:
                            fn_80010448(-3, 1);
                            break;
                        }
                    } else {
                        GfxLoadTexObj(&lbl_8049EF60.obj, 0);
                    }
                    fn_800087E8(1, 0xFF, 0xFF, 0xFF);
                    CubeTevOneStageSwapA();
                    GfxSetBlendMode(1, 0, 2, 3);
                }
                ActorGetMatrix(&mtx, actor);
                MtxExpandPacked(&mtx.m[0][0], &view.m[0][0]);
                fn_80009324(&view, 0);

                fade = 0.0f;
                if (actor->age < actor->fadeIn) {
                    fade = 1.0f - actor->age / actor->fadeIn;
                } else if (actor->life > 0.0f && actor->life - actor->age < actor->fadeOut) {
                    fade = 1.0f - (actor->life - actor->age) / actor->fadeOut;
                }

                GXBegin(GX_TRIANGLES, GX_VTXFMT2, actor->count);
                for (int n = 0; n != actor->count; n++) {
                    Vec3* p = &actor->pos[n];
                    GXPosition3f32(p->x, p->y, p->z);
                    GXColor* c = &actor->color[n];
                    GXColor4u8((u8)(fade * (0xFF - c->r) + c->r), (u8)(fade * (0xFF - c->g) + c->g),
                               (u8)(fade * (0xFF - c->b) + c->b), (u8)(fade * (0xFF - c->a) + c->a));
                    Vec2f* t = &actor->uv[n];
                    GXTexCoord2f32(t->x, t->y);
                    GXTexCoord2f32(0.0f, 0.0f);
                }
            }
            actor->flags &= ~1;
        }
    }
    fn_8000FF7C();
    fn_801D89A4(prevMode);
    fn_800097F0();
}
//@@end
// Ages the 64 objects of the list and frees the ones whose life has run out (life 0: they stay).
extern "C" void fn_80228A0C(float dt) {
    int i;

    for (i = 0; i < 64; i++) {
        Actor* actor = lbl_804D5418[i];
        if (actor != 0) {
            actor->age += dt;
            if (actor->life > 0.0f && actor->age >= actor->life) {
                ActorUnlinkOwnerObjects(actor);
                lbl_804D5418[actor->handle & 0xFFFFFF] = 0;
                VFree(actor);
            }
        }
    }
}
//@@80228ACC
extern "C" void fn_80228ACC(void);
void fn_80228ACC(void) {
    lbl_804D541C = 0;
    lbl_804D5420 = 0;
    lbl_804D5424 = 0;
    lbl_804D5428 = 0;
}
//@@end
//@@80228AE4
// Module init: the slot table, and the spot texture (a sine falloff over the distance from the centre).
extern "C" void fn_80228AE4(void) {
    u32 y;
    u32 x;

    lbl_804D5418 = (Actor**)VAlloc(64 * sizeof(Actor*));
    memset(lbl_804D5418, 0, 64 * sizeof(Actor*));
    for (y = 0; y < 32; y++) {
        float dy = (float)y - 16.0f;
        for (x = 0; x < 32; x++) {
            float dx = (float)x - 16.0f;
            float dist = FastSqrt(dy * dy + dx * dx);
            if (dist < 1.1920929e-7f) {
                dist = 0.0f;
            } else if (dist > 16.0f) {
                dist = 16.0f;
            }
            TurfPlotPixel(lbl_8049EF60.data, 32, y, x, (int)(255.0f * fn_800A1394(90.0f * dist * 0.0625f)));
        }
    }
    GXInitTexObj(&lbl_8049EF60.obj, lbl_8049EF60.data, 32, 32, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&lbl_8049EF60.obj, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(lbl_8049EF60.data, sizeof(lbl_8049EF60.data));
    fn_8016E1E4(&lbl_8049F380);
}
//@@end
//@@80228D0C
// Creates a mesh of `count` vertices in a free slot; when all 64 are used, the oldest one is replaced.
extern "C" Actor* fn_80228D0C(int count, PlaceF* place) {
    Mtx34 mtx;
    float oldestAge = -1.0f;
    int oldest = -1;
    int slot = -1;
    int i;
    Actor* actor;

    for (i = 0; i < 64; i++) {
        Actor* a = lbl_804D5418[i];
        if (a == NULL) {
            slot = i;
            break;
        }
        if (a->age > oldestAge) {
            oldest = i;
            oldestAge = a->age;
        }
    }
    if (slot == -1) {
        slot = oldest;
        ActorUnlinkOwnerObjects(lbl_804D5418[oldest]);
        VFree(lbl_804D5418[oldest]);
        lbl_804D5418[oldest] = NULL;
    }
    int posSize = count * sizeof(Vec3);
    int colorSize = count * sizeof(GXColor);
    void* mem = VAlloc(sizeof(Actor) + posSize + colorSize + count * sizeof(Vec2f));
    if (mem == NULL) {
        return NULL;
    }
    actor = (Actor*)mem;
    u8* pos = (u8*)(actor + 1);
    actor->pos = (Vec3*)pos;
    u8* color = pos + posSize;
    actor->color = (GXColor*)color;
    actor->uv = (Vec2f*)(color + colorSize);
    actor->count = count;
    actor->age = 0.0f;
    actor->fadeIn = 0.0f;
    actor->fadeOut = 0.0f;
    actor->life = 0.0f;
    actor->texture = -1;
    PlacementToMatrix(&mtx, place);
    ActorFn8002378C(actor, (slot & 0xFFFFFF) | 0x19000000, &mtx, (ActorHandler)fn_80228F14, &lbl_8049F380,
                    &lbl_8049F380, 0);
    if (!ActorSetOwnerLayer(actor, 2)) {
        VFree(actor);
        return NULL;
    }
    lbl_804D5418[slot] = actor;
    return actor;
}
//@@end
//@@80228F14
int fn_80228F14(int mode, Actor** pp) {
    int id = (*pp)->handle & 0xFFFFFF;
    switch (mode) {
    case 0:
        if (id >= 0 && id < 64) {
            lbl_804D5418[id]->flags |= 1;
            return 1;
        }
    }
    return 0;
}
//@@end
//@@80228F64
// Clips a polygon (positions and normals) against one plane; returns the number of vertices written.
extern "C" int fn_80228F64(const DecalPlane* plane, int count, const DecalPoint* pos, const DecalPoint* nrm,
                           DecalPoint* outPos, DecalPoint* outNrm) {
    bool outside[16];
    int numOutside = 0;
    int i;

    Vec3 n;
    float d;

    n.x = plane->n.x;
    n.y = plane->n.y;
    n.z = plane->n.z;
    d = plane->d;
    for (i = 0; i < count; i++) {
        numOutside += outside[i] = d + Dot(n, pos[i]) < 0.0f;
    }
    if (numOutside == count) {
        return 0;
    }
    int num = 0;
    for (i = 0; i < count; i++) {
        int prev = count - 1;
        if (i != 0) {
            prev = i - 1;
        }
        if (outside[i]) {
            if (!outside[prev]) {
                float t = (plane->d + Dot(plane->n, pos[prev])) / DotDelta(plane->n, pos[prev], pos[i]);
                float s = 1.0f - t;
                Vec3 p = Scale(pos[prev], s);
                Vec3 q = Scale(nrm[prev], s);
                outPos[num].x = p.x + pos[i].x * t;
                outPos[num].y = p.y + pos[i].y * t;
                outPos[num].z = p.z + pos[i].z * t;
                outNrm[num].x = q.x + nrm[i].x * t;
                outNrm[num].y = q.y + nrm[i].y * t;
                outNrm[num].z = q.z + nrm[i].z * t;
                num++;
            }
        } else {
            if (outside[prev]) {
                float t = (plane->d + Dot(plane->n, pos[i])) / DotDelta(plane->n, pos[i], pos[prev]);
                float s = 1.0f - t;
                Vec3 p = Scale(pos[i], s);
                Vec3 q = Scale(nrm[i], s);
                outPos[num].x = p.x + pos[prev].x * t;
                outPos[num].y = p.y + pos[prev].y * t;
                outPos[num].z = p.z + pos[prev].z * t;
                outNrm[num].x = q.x + nrm[prev].x * t;
                outNrm[num].y = q.y + nrm[prev].y * t;
                outNrm[num].z = q.z + nrm[prev].z * t;
                num++;
            }
            outPos[num] = pos[i];
            outNrm[num] = nrm[i];
            num++;
        }
    }
    return num;
}
//@@end
extern "C" bool fn_80229838(Decal* decal, int count, const DecalPoint* pos, const DecalPoint* nrm);

//@@802293F4
// Adds the triangles that face the projector, clipped to its box.
extern "C" void fn_802293F4(Decal* decal, int numTris, const u16* index, const DecalPoint* pos,
                            const DecalPoint* nrm) {
    DecalPoint polyPos[9];
    DecalPoint polyNrm[9];
    int i;

    for (i = 0; i < numTris; index += 3, i++) {
        int i0 = index[0];
        int i1 = index[1];
        int i2 = index[2];
        Vec3 normal;
        TriNormal(normal, pos[i0], pos[i1], pos[i2]);

        if (Dot(decal->dir, normal) > 0.25f * Length(normal)) {
            polyPos[0] = pos[i0];
            polyPos[1] = pos[i1];
            polyPos[2] = pos[i2];
            polyNrm[0] = nrm[i0];
            polyNrm[1] = nrm[i1];
            polyNrm[2] = nrm[i2];

            DecalPoint clipNrm[9];
            DecalPoint clipPos[9];
            int n;

            if ((n = fn_80228F64(&decal->planes[0], 3, polyPos, polyNrm, clipPos, clipNrm)) &&
                (n = fn_80228F64(&decal->planes[1], n, clipPos, clipNrm, polyPos, polyNrm)) &&
                (n = fn_80228F64(&decal->planes[2], n, polyPos, polyNrm, clipPos, clipNrm)) &&
                (n = fn_80228F64(&decal->planes[3], n, clipPos, clipNrm, polyPos, polyNrm)) &&
                (n = fn_80228F64(&decal->planes[5], n, polyPos, polyNrm, clipPos, clipNrm))) {
                n = fn_80228F64(&decal->planes[4], n, clipPos, clipNrm, polyPos, polyNrm);
            }
            if (n != 0 && !fn_80229838(decal, n, polyPos, polyNrm)) {
                break;
            }
        }
    }
}
//@@end
//@@80229838
// Appends one clipped polygon to the mesh as a triangle fan, fading it where the surface turns away.
extern "C" bool fn_80229838(Decal* decal, int count, const DecalPoint* pos, const DecalPoint* nrm) {
    int base = decal->numVerts;

    if (base + count >= 256) {
        return false;
    }
    DecalTri* tri = &decal->tris[decal->numTris];
    decal->numTris += count - 2;
    for (int i = 2; i < count; i++) {
        tri->v[0] = base;
        tri->v[1] = base + i - 1;
        tri->v[2] = base + i;
        tri++;
    }
    for (int j = 0; j < count; j++) {
        int i = j;
        decal->pos[base] = pos[i];
        float alpha = 1.3333334f * (Dot(decal->dir, nrm[i]) / Length(nrm[i]) - 0.25f);
        alpha = alpha > 0.0f ? alpha : 0.0f;
        decal->color[base].x = 1.0f;
        decal->color[base].y = 1.0f;
        decal->color[base].z = 1.0f;
        decal->color[base].w = alpha;
        base++;
    }
    decal->numVerts = base;
    return true;
}
//@@end
//@@80229B44
// Builds the projector's planes, gathers the level triangles inside its box and assigns texture coordinates.
Decal::Decal(const Vec3& at, const Vec3& facing, const Vec3& right, float width, float height, float depth) {
    float halfWidth = 0.5f * width;
    float halfHeight = 0.5f * height;

    center = at;
    dir = facing;

    Vec3 up;
    up.x = facing.y * right.z - facing.z * right.y;
    up.y = facing.z * right.x - facing.x * right.z;
    up.z = facing.x * right.y - facing.y * right.x;
    float rightPos = Dot(center, right);
    float upPos = Dot(center, up);
    float depthPos = Dot(center, facing);

    planes[0].n = right;
    planes[0].d = halfWidth - rightPos;
    planes[1].n.x = -right.x;
    planes[1].n.y = -right.y;
    planes[1].n.z = -right.z;
    planes[1].d = halfWidth + rightPos;
    planes[2].n = up;
    planes[2].d = halfHeight - upPos;
    planes[3].n.x = -up.x;
    planes[3].n.y = -up.y;
    planes[3].n.z = -up.z;
    planes[3].d = halfHeight + upPos;
    planes[4].n.x = -facing.x;
    planes[4].n.y = -facing.y;
    planes[4].n.z = -facing.z;
    planes[4].d = depth + depthPos;
    planes[5].n = facing;
    planes[5].d = depth - depthPos;
    numVerts = 0;
    numTris = 0;

    DecalHitList hits(64);
    float radius = width > height ? width : height;
    radius = radius > depth ? radius : depth;

    int x = (int)at.x;
    int y = (int)at.y;
    int z = (int)at.z;
    DecalBox box;
    box.min.x = x - radius;
    box.min.y = y - radius;
    box.min.z = z - radius;
    box.max.x = x + radius;
    box.max.y = y + radius;
    box.max.z = z + radius;
    if (!fn_8001F368(&box, &hits.count)) {
        return;
    }

    u16 index[3];
    index[0] = 0;
    index[1] = 1;
    index[2] = 2;
    int i;
    for (i = 0; i != hits.count; i++) {
        DecalHit* hit = hits.At(i);
        DecalMesh* mesh = hit->mesh;
        int first = hit->first;
        DecalPoint triPos[3];
        DecalPoint triNrm[3];

        for (int k = 0; k < 3; k++) {
            int v = mesh->corners->corner[first + k].vertex;
            triPos[k].x = mesh->pos[v].x;
            triPos[k].y = mesh->pos[v].y;
            triPos[k].z = mesh->pos[v].z;
            triNrm[k].x = mesh->nrm[v].x;
            triNrm[k].y = mesh->nrm[v].y;
            triNrm[k].z = mesh->nrm[v].z;
        }
        fn_802293F4(this, 1, index, triPos, triNrm);
    }

    float scaleU = 1.0f / width;
    float scaleV = 1.0f / height;
    for (i = 0; i < numVerts; i++) {
        Vec3 offset;
        offset.x = pos[i].x - at.x;
        offset.y = pos[i].y - at.y;
        offset.z = pos[i].z - at.z;
        uv[i].x = scaleU * Dot(offset, right) + 0.5f;
        uv[i].y = scaleV * Dot(offset, up) + 0.5f;
    }
}
//@@end
