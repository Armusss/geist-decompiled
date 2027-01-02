// u_8002A274.cpp (0x8002A274-0x80037230), split from the old ModInfo.cpp range.
// Integer-box geometry and the streaming slot table (file type 0x2E), plus large undrafted collision code.
// Boundaries: its .sdata2 pool 0x804D6170-0x804D61D0 holds its own copies of constants the previous file
// also has (0.0f 0x804D6178 vs 0x804D6118, 0.5f, 1.0f, the int-to-float doubles 0x804D61B8/0x804D61C0 vs 0x804D6128/0x804D6158);
// fn_8002A274 is the first reader and fn_80036DC4 the last. The next file has its own
// FLT_MAX (0x804D61D0 vs 0x804D6184 here). Its .sbss 0x804D42A8-0x804D4300 (stream slot table, chunk 6 records,
// debug option) and .bss 0x803DE5D8-0x803DEA58 are touched only from this range; the model database
// (.sbss 0x804D4300...) belongs to the next file. fn_800320F4 inlines fn_8002FD68 and StreamSlotsRelease
// (defined earlier here), so unlike u_800265C8.cpp this file is built with automatic inlining.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <dolphin/gx.h>
#include "game/types.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

// Stream slot table (lbl_804D42E4, count lbl_804D42E8), 0x40 bytes per slot.
struct StreamEntry;
// Node of the collision box tree of a loaded stream block (0x14 bytes): two children and a box. A child with bit 0
// set is a triangle index (<< 1), otherwise an offset that is relocated to a node.
struct StreamLink {
    int a;
    int b;
    s16 pos[3];
    u16 size[3];
};

struct StreamSlot {
    /*0x00*/ int count0;
    /*0x04*/ int count4;
    /*0x08*/ int linkCount;
    /*0x0C*/ void* buffer;
    /*0x10*/ Vec3 posScale;    // box-tree units to world, for node centres
    /*0x1C*/ Vec3 sizeScale;   // and for node half sizes
    /*0x28*/ void* data28;
    /*0x2C*/ void* data2C;
    /*0x30*/ u16 state;
    /*0x32*/ u8 unk32[0x38 - 0x32];
    /*0x38*/ int size;
    /*0x3C*/ u8 unk3C[0x40 - 0x3C];
};

extern "C" {
extern StreamSlot* lbl_804D42E4;
extern int lbl_804D42E8;
extern int lbl_804D42D4;
extern int lbl_804D42D8;
extern int lbl_804D2678;
extern int* lbl_804D42CC;
extern int lbl_804D42D0;
extern char* lbl_804D42BC;
extern int lbl_804D42C0;
extern int lbl_804D42A8;
extern int lbl_804D42AC;
extern void* lbl_804D42B0;
extern int lbl_804D42B4;
extern int lbl_804D42B8;
extern void* lbl_804D42C4;
extern int lbl_804D42C8;
extern int lbl_804D42DC;
extern int* lbl_804D42E0;
extern char* lbl_804D42EC;
extern int fn_80036688(void*, int, void*);
void fn_8002FC30(int, void*, void*);
void fn_800368CC(StreamSlot* s, char* p);
int fn_800334A4(int a, float* box, void* c);
int fn_800337B8(int a, float* box, Mtx34* m, void* d);
float fn_800E1020(const Vec3* v);
void fn_800E1098(Vec3* out, const Vec3* in, float length);
}
void LinkInfoInit(void* m);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
void GfxSetBlendMode(int a, int b, int c, int d);
extern "C" {
void fn_800097F0();
void fn_8000FF7C();
int fn_80010448(int id, int alpha);
}

// Hit result shared by the ray tests (0x803DE5D8, 0x5C bytes).
struct RayHit {
    /*0x00*/ Vec3 origin;
    /*0x0C*/ Vec3 dir;
    /*0x18*/ Vec3 absHalf;   // |half|
    /*0x24*/ Vec3 half;      // half of the segment
    /*0x30*/ Vec3 mid;       // middle of the segment
    /*0x3C*/ float len;
    /*0x40*/ int mask;
    /*0x44*/ f32 u;
    /*0x48*/ f32 v;
    /*0x4C*/ f32 t;
    /*0x50*/ int tri;
    /*0x54*/ u8 unk54[0x5C - 0x54];
};

inline void VecSet(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// 0x18-byte record passed with each matrix to fn_800331F8.
struct Rec18 {
    u8 data[0x18];
};

// One triangle of the collision mesh: three vertex indices and a surface value (8 bytes).
struct CollTri {
    u16 v[3];
    u16 surface;
};

// Last triangle hit of a caller, so that the next ray can try it first (0x2C bytes).
struct TriCache {
    /*0x00*/ Vec3 v[3];
    /*0x24*/ u8 shade[3];
    /*0x27*/ u8 valid;
    /*0x28*/ int surface;
};

// The collision mesh (0x803DEA34, 0x24 bytes).
struct CollMesh {
    /*0x00*/ Vec3 center;
    /*0x0C*/ Vec3 half;
    /*0x18*/ int mask;
    /*0x1C*/ CollTri* tris;
    /*0x20*/ Vec3* verts;
};

extern "C" {
extern RayHit lbl_803DE5D8;
extern int lbl_803DE634[];
extern CollMesh lbl_803DEA34;
extern int lbl_804D42FC;
extern Vec3* lbl_804D42F0;
extern CollTri* lbl_804D42F4;
extern StreamSlot* lbl_804D42F8;
struct CollBox;
int fn_800331F8(Vec3* org, Vec3* end, CollBox* box, PlaceF* place, Vec3* pos, Vec3* nrm, float* t);
void fn_80034F74(void* node);
int fn_80036A04(Vec3* org, Vec3* dir, Vec3* a, Vec3* b, Vec3* c, float* t, float* u, float* v);
}

// Keep the nearest hit of the current ray.
extern "C" inline void fn_8003664C(int tri, float t, float u, float v) {
    if (t >= 0.0f && t <= lbl_803DE5D8.t) {
        lbl_803DE5D8.u = u;
        lbl_803DE5D8.v = v;
        lbl_803DE5D8.t = t;
        lbl_803DE5D8.tri = tri;
    }
}

// Copy of the body of fn_80035330 (calling it from the wrapper changes fn_80035330's registers): retail expands the
// same range check and corner copies in the triangle loops of fn_8002AD50 and its siblings.
inline int CollTriGet(int index, Vec3* out, int* surface) {
    CollTri* t;
    Vec3* verts;
    Vec3* a;
    Vec3* b;
    Vec3* c;
    if (index < 0 || index >= lbl_804D42FC)
        return 0;
    t = &lbl_803DEA34.tris[lbl_803DE634[index]];
    verts = lbl_803DEA34.verts;
    a = &verts[t->v[0]];
    b = &verts[t->v[1]];
    c = &verts[t->v[2]];
    VecSet(&out[0], a->x, a->y, a->z);
    VecSet(&out[1], b->x, b->y, b->z);
    VecSet(&out[2], c->x, c->y, c->z);
    if (surface != 0)
        *surface = t->surface;
    return 1;
}

typedef int (*FileHandlerFn)(void*, int, void*);
void StreamRead(int pri, StreamEntry* e, void (*done)(int, void*, void*), void* arg);
void StreamFree(void* p);
void GunStateTimerTick8017BAD0(void* p);
void GunStateStep8017BBBC(void* p);
void GunStateFinish8017BC5C(void* p);
int GunBlockClear8017BD20(void* p);
void GunBlockClear8017BCD0(void* p);
void FileRemoveHandler(int type, FileHandlerFn fn, void* ctx);
void FileAddHandler(int type, FileHandlerFn fn, void* ctx);

static inline bool Fits(int avail, int need) {
    return avail > 0 && need > 0;
}

extern "C" double __frsqrte(double);
extern "C" float __fres(float);

float __fabsf(float x);

// C stand-in for the shared VecNormalize of include/game/vecnorm.h and the FastSqrt of u_800E0CB8.cpp (retail's
// ps_rsqrte/ps_res asm blocks). The asm helpers may only be used once the whole unit flips to Matching: replace
// both by the header and the asm FastSqrt then.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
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

// The second approved form: the length is 0 when the vector is zero.
inline float VecNormalizeLen0(Vec3* dst, const Vec3* src) {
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
        double sq = (double)src->x * src->x + (double)src->y * src->y + (double)src->z * src->z;
        double r = __frsqrte(sq);
        dst->x = src->x * r;
        dst->y = src->y * r;
        dst->z = src->z * r;
        len = __fres(r);
    }
    return len;
}

inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}
// End of the stand-ins

// 0x8002A274: segment against a capped cylinder (centre, axis, radius, height). Same algorithm as Magic Software's
// line-cylinder test: a frame (u, v, w) around the axis, the caps first, then the quadratic of the side.
// Returns 1 and the hit nearest to the start of the parameter range in *hit (may be null).
extern "C" int fn_8002A274(Vec3* start, Vec3* end, Vec3* center, Vec3* axis, Vec3* hit, float radius, float height) {
    float t[2];
    float discr;
    Vec3 w;
    Vec3 dir;
    float len;
    float midX, midY, midZ;
    float ux, uy, uz;
    float vx, vy, vz;
    float dx, dy, dz;
    float px, py, pz;
    float ox, oy, oz;
    float radiusSq;
    float half;
    float best;
    int count = 0;
    int i;

    dir.x = end->x - start->x;
    dir.y = end->y - start->y;
    dir.z = end->z - start->z;
    len = fn_800E1020(&dir);
    midX = dir.x * 0.5f;
    midY = dir.y * 0.5f;
    midZ = dir.z * 0.5f;
    midX += start->x;
    midY += start->y;
    midZ += start->z;
    VecNormalize(&dir, &dir);
    VecNormalize(&w, axis);
    if (__fabsf(w.x) >= __fabsf(w.y)) {
        float inv = 1.0f / FastSqrt(w.x * w.x + w.z * w.z);
        ux = -w.z * inv;
        uy = 0.0f;
        uz = w.x * inv;
    } else {
        float inv = 1.0f / FastSqrt(w.y * w.y + w.z * w.z);
        ux = 0.0f;
        uy = w.z * inv;
        uz = -w.y * inv;
    }
    vx = w.y * uz - w.z * uy;
    vy = w.z * ux - w.x * uz;
    vz = w.x * uy - w.y * ux;
    radiusSq = radius * radius;
    dz = w.x * dir.x + w.y * dir.y + w.z * dir.z;
    ox = midX - center->x;
    oy = midY - center->y;
    oz = midZ - center->z;
    half = 0.5f * height;
    pz = w.x * ox + w.y * oy + w.z * oz;
    py = vx * ox + vy * oy + vz * oz;
    px = ux * ox + uy * oy + uz * oz;
    if (__fabsf(dz) >= 0.9999999f) {
        // parallel to the axis: only the caps
        if (radiusSq - px * px - py * py < 0.0f)
            return 0;
        if (dz > 0.0f) {
            count = 2;
            t[0] = -pz - half;
            t[1] = -pz + half;
        } else {
            count = 2;
            t[0] = pz - half;
            t[1] = pz + half;
        }
    }
    if (count == 0) {
        dy = vx * dir.x + vy * dir.y + vz * dir.z;
        dx = ux * dir.x + uy * dir.y + uz * dir.z;
        if (__fabsf(dz) <= 1.1920929e-7f) {
            // perpendicular to the axis: only the side
            float a, b, c;
            if (__fabsf(pz) > half)
                return 0;
            a = dx * dx + dy * dy;
            b = px * dx + py * dy;
            c = px * px + py * py - radiusSq;
            discr = b * b - c * a;
            if (discr < 0.0f)
                return 0;
            if (discr > 1.1920929e-7f) {
                float root = FastSqrt(discr);
                float inv = 1.0f / a;
                count = 2;
                t[0] = inv * (-b - root);
                t[1] = inv * (-b + root);
            } else {
                count = 1;
                t[0] = -b / a;
            }
        }
        if (count == 0) {
            float inv = 1.0f / dz;
            float t0 = inv * (-half - pz);
            float t1;
            float x = t0 * dx + px;
            float y = t0 * dy + py;
            if (x * x + y * y <= radiusSq)
                t[count++] = t0;
            t1 = inv * (half - pz);
            x = t1 * dx + px;
            y = t1 * dy + py;
            if (x * x + y * y <= radiusSq)
                t[count++] = t1;
            if (count == 2) {
                if (t[0] > t[1]) {
                    float tmp = t[0];
                    t[0] = t[1];
                    t[1] = tmp;
                }
            } else {
                float a = dx * dx + dy * dy;
                float b = px * dx + py * dy;
                float c = px * px + py * py - radiusSq;
                float s;
                discr = b * b - c * a;
                if (discr < 0.0f)
                    return 0;
                if (discr > 1.1920929e-7f) {
                    float root = FastSqrt(discr);
                    float invA = 1.0f / a;
                    s = invA * (-b - root);
                    if (t0 <= t1) {
                        if (t0 <= s && s <= t1)
                            t[count++] = s;
                    } else {
                        if (t1 <= s && s <= t0)
                            t[count++] = s;
                    }
                    if (count != 0) {
                        s = invA * (-b + root);
                        if (t0 <= t1) {
                            if (t0 <= s && s <= t1)
                                t[count++] = s;
                        } else {
                            if (t1 <= s && s <= t0)
                                t[count++] = s;
                        }
                    }
                } else {
                    s = -b / a;
                    if (t0 <= t1) {
                        if (t0 <= s && s <= t1)
                            t[count++] = s;
                    } else {
                        if (t1 <= s && s <= t0)
                            t[count++] = s;
                    }
                }
            }
        }
    }
    if (count > 0) {
        best = 3.4028235e38f;
        for (i = 0; i < count; i++) {
            if (__fabsf(t[i]) < 0.5f * len && t[i] < best)
                best = t[i];
        }
        if (best < 3.4028235e38f) {
            if (hit != 0) {
                fn_800E1098(hit, &dir, best);
                hit->x += midX;
                hit->y += midY;
                hit->z += midZ;
            }
            return 1;
        }
    }
    return 0;
}

// 0x8002AAC4 (called from DbRoom under this placeholder name): debug draw of the collision mesh of a stream slot,
// one textured triangle per face. surface 0 draws the unflagged faces, -1 the flagged (bit 7) ones; otherwise the
// faces with that surface value.
extern "C" int fn_8002AAC4(int index, u32 surface) {
    int i;

    lbl_804D42F8 = &lbl_804D42E4[index];
    if (lbl_804D42F8->count0 == 0 || lbl_804D42F8->linkCount == 0)
        return 0;
    if (lbl_804D42F8->buffer == 0)
        return 0;
    lbl_804D42F0 = (Vec3*)lbl_804D42F8->data28;
    lbl_804D42F4 = (CollTri*)lbl_804D42F8->data2C;
    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GfxSetCullMode(GX_CULL_FRONT);
    GfxSetBlendMode(1, 1, 1, 3);
    fn_80010448(-3, 1);
    for (i = 0; i < lbl_804D42F8->count4; i++) {
        u32 id = lbl_804D42F4[i].surface & 0xFF;
        int flag = lbl_804D42F4[i].surface & 0x80;
        if ((!flag && surface == 0) || (flag && surface == -1) || id == surface) {
            GXBegin(GX_TRIANGLES, GX_VTXFMT2, 3);
            CollTri* tri = &lbl_804D42F4[i];
            GXPosition3f32(lbl_804D42F0[tri->v[0]].x, lbl_804D42F0[tri->v[0]].y, lbl_804D42F0[tri->v[0]].z);
            GXColor4u8(255, 0, 0, 255);
            GXTexCoord2f32(0.0f, 1.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(lbl_804D42F0[tri->v[1]].x, lbl_804D42F0[tri->v[1]].y, lbl_804D42F0[tri->v[1]].z);
            GXColor4u8(0, 255, 0, 255);
            GXTexCoord2f32(1.0f, 0.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(lbl_804D42F0[tri->v[2]].x, lbl_804D42F0[tri->v[2]].y, lbl_804D42F0[tri->v[2]].z);
            GXColor4u8(0, 0, 255, 255);
            GXTexCoord2f32(1.0f, 1.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXEnd();
        }
    }
    fn_8000FF7C();
    fn_800097F0();
    return 1;
}

inline void VecCopy(Vec3* out, const Vec3* in) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

inline void VecAdd(Vec3* v, const Vec3* d) {
    v->x += d->x;
    v->y += d->y;
    v->z += d->z;
}

inline int VecIsZero(const Vec3* v) {
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);
    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0;
}

inline void VecDiff(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

extern "C" int fn_8002C014(Vec3* start, Vec3* delta, Vec3* poly, int count, Vec3* outPoint, Vec3* outCenter,
                           Vec3* outNormal, float* outT, float radius);

// An axis box, and one contact found by the sweep tests (0x34 bytes).
struct CollBox {
    Vec3 min;
    Vec3 max;
};

struct CollHit {
    /*0x00*/ Vec3 point;
    /*0x0C*/ Vec3 center;
    /*0x18*/ Vec3 normal;
    /*0x24*/ int unk24;
    /*0x28*/ u8 unk28[0x34 - 0x28];
};

extern "C" {
void fn_8016DBD4(CollBox* out, const CollBox* in);
int fn_80034E30(int index, float* box, int mask);
}

// Move a box to start and merge in the same box moved by delta: the tail of every sweep box.
inline void SweepBox(CollBox* box, const Vec3* start, const Vec3* delta) {
    CollBox end;
    VecAdd(&box->min, start);
    VecAdd(&box->max, start);
    end.min.x = box->min.x + delta->x;
    end.min.y = box->min.y + delta->y;
    end.min.z = box->min.z + delta->z;
    end.max.x = box->max.x + delta->x;
    end.max.y = box->max.y + delta->y;
    end.max.z = box->max.z + delta->z;
    fn_8016DBD4(box, &end);
}

// The box swept by a sphere from start by delta. The same block opens fn_8002AD50 and fn_8002B11C.
inline void SweptSphereBox(CollBox* box, const Vec3* start, const Vec3* delta, float radius) {
    VecSet(&box->min, -radius, -radius, -radius);
    VecSet(&box->max, radius, radius, radius);
    SweepBox(box, start, delta);
}

// Is the stream slot's collision data resident?  Retail's address arithmetic (slwi; addi r0,r3,12; lwzx) on
// &lbl_804D42E4[index] comes from an inline taking the slot.
static inline bool StreamSlotHasData(const StreamSlot* s) {
    return s->buffer != 0;
}

// 0x8002AD50: sphere moving from start by delta against the collision mesh of a stream slot: gathers the triangles of
// the swept box and stores every contact (up to max); returns their number.
extern "C" int fn_8002AD50(int index, Vec3* start, Vec3* delta, int mask, float radius, CollHit* out, int max) {
    Vec3 tri[3];
    CollBox box;
    Vec3 point;
    Vec3 center;
    Vec3 normal;
    Vec3 e0;
    Vec3 e1;
    Vec3 e2;
    float t;
    int n;
    int i;
    int count;
    CollHit* hit;

    if (start == 0 || delta == 0 || out == 0)
        return 0;
    bool loaded = StreamSlotHasData(&lbl_804D42E4[index]);
    if (!loaded)
        return 0;
    // Retail branches on the same test twice (0x8002ADC4 and 0x8002ADD0); the second one can never be taken. How the
    // original wrote it is unknown.
    if (!loaded)
        return 0;
    SweptSphereBox(&box, start, delta, radius);
    n = fn_80034E30(index, &box.min.x, mask);
    hit = out;
    count = 0;
    for (i = 0; i < n; i++) {
        CollTriGet(i, tri, 0);
        VecDiff(&e0, &tri[0], &tri[1]);
        if (VecIsZero(&e0))
            continue;
        VecDiff(&e1, &tri[0], &tri[2]);
        if (VecIsZero(&e1))
            continue;
        VecDiff(&e2, &tri[2], &tri[1]);
        if (VecIsZero(&e2))
            continue;
        if (fn_8002C014(start, delta, tri, 3, &point, &center, &normal, &t, radius)) {
            if (count >= max)
                return count;
            VecCopy(&hit->point, &point);
            VecCopy(&hit->center, &center);
            VecCopy(&hit->normal, &normal);
            hit->unk24 = -1;
            hit++;
            count++;
        }
    }
    return count;
}

extern "C" {
void fn_8016DA30(CollBox* out, CollBox* in, PlaceF* place);
int fn_80037230(int model, int bone);
u16* fn_80037B6C(int model);
int fn_80038230(int model, int bone);
}
int ModelBoneCount(int model);
SBox* ModelBoneBoxes(int model);
struct Box;
void ShortBoxToBox(Box* out, const SBox* in);

// Do two axis boxes overlap (centre distance against the sum of the half sizes on each axis)?
inline int BoxOverlap(const CollBox* a, const CollBox* b) {
    float dx = 0.5f * (b->max.x + b->min.x) - 0.5f * (a->max.x + a->min.x);
    float dy = 0.5f * (b->max.y + b->min.y) - 0.5f * (a->max.y + a->min.y);
    float dz = 0.5f * (b->max.z + b->min.z) - 0.5f * (a->max.z + a->min.z);
    float ax = 0.5f * (a->max.x - a->min.x);
    float ay = 0.5f * (a->max.y - a->min.y);
    float az = 0.5f * (a->max.z - a->min.z);
    float bx = 0.5f * (b->max.x - b->min.x);
    float by = 0.5f * (b->max.y - b->min.y);
    float bz = 0.5f * (b->max.z - b->min.z);
    if (__fabsf(dx) <= ax + bx && __fabsf(dy) <= ay + by && __fabsf(dz) <= az + bz)
        return 1;
    return 0;
}

// Bounds of a box placed in the world.
inline void BoxPlace(CollBox* out, CollBox* in, PlaceF* place) {
    fn_8016DA30(out, in, place);
    VecAdd(&out->min, &place->pos);
    VecAdd(&out->max, &place->pos);
}

extern "C" int fn_8002B760(Vec3* start, Vec3* delta, Vec3* box, PlaceF* place, Vec3* outPoint, Vec3* outNormal,
                           Vec3* outCenter, float radius);

// 0x8002B11C: sphere moving from start by delta against the bone boxes of a model (flag 0x20000000: against the one
// box given), places[] holding the placement of each bone. Returns the number of contacts stored (up to max).
extern "C" int fn_8002B11C(int model, CollBox* box, PlaceF* places, Vec3* start, float radius, Vec3* delta, int flags,
                           CollHit* out, int max) {
    CollBox bones[254];
    CollBox swept;
    CollBox whole;
    CollBox placed;
    Vec3 point;
    Vec3 normal;
    Vec3 center;
    int count;
    int i;
    int num;
    SBox* src;
    u16* list;
    CollHit* hit;

    if (model == 0 || box == 0 || places == 0 || start == 0 || delta == 0 || out == 0)
        return 0;
    SweptSphereBox(&swept, start, delta, radius);
    count = 0;
    if (box == 0)
        return 0;
    BoxPlace(&whole, box, places);
    if (!BoxOverlap(&swept, &whole))
        return 0;
    if (flags & 0x20000000) {
        if (fn_8002B760(start, delta, &box->min, places, &point, &normal, &center, radius) && max > 0) {
            count = 1;
            VecCopy(&out->point, &point);
            VecCopy(&out->center, &center);
            VecCopy(&out->normal, &normal);
            out->unk24 = 0;
        }
    } else {
        num = ModelBoneCount(model);
        src = ModelBoneBoxes(model);
        list = fn_80037B6C(model);
        for (i = 0; i < num; i++)
            ShortBoxToBox((Box*)&bones[i], &src[i]);
        if (list == 0)
            return 0;
        hit = out;
        for (i = 0; i < num && count < max; i++) {
            int f = fn_80037230(model, list[i]);
            if ((!(f & 0x800) || (flags & 0x800) != 0) && (!(f & 0x2000) || (flags & 0x2000) == 0) &&
                fn_80038230(model, list[i])) {
                BoxPlace(&placed, &bones[i], &places[i]);
                if (BoxOverlap(&swept, &placed) &&
                    fn_8002B760(start, delta, &bones[i].min, &places[i], &point, &normal, &center, radius)) {
                    if (count >= max)
                        return count;
                    count++;
                    VecCopy(&hit->point, &point);
                    VecCopy(&hit->center, &center);
                    VecCopy(&hit->normal, &normal);
                    hit->unk24 = i;
                    hit++;
                }
            }
        }
    }
    return count;
}

extern "C" {
void fn_800A0094(Vec3* out, Vec3* in);
void fn_800A0030(Vec3* out, PlaceF* place, Vec3* in);
void fn_800A0100(PlaceF* m);
}

// Four corners of a box face. The same copy precedes each of the six face tests of fn_8002B760 and fn_8002DB24.
inline void QuadSet(Vec3* q, const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d) {
    q[0] = *a;
    q[1] = *b;
    q[2] = *c;
    q[3] = *d;
}

// 0x8002B760: moving sphere against the six faces of a placed box; keeps the earliest contact.
extern "C" int fn_8002B760(Vec3* start, Vec3* delta, Vec3* box, PlaceF* place, Vec3* outPoint, Vec3* outNormal,
                           Vec3* outCenter, float radius) {
    Vec3 corner[8];
    Vec3 face[4];
    Vec3 point;
    Vec3 normal;
    Vec3 center;
    float t;
    float best;

    // the eight corners of the box {min, max}, turned and moved by its placement
    VecSet(&corner[0], box[0].x, box[0].y, box[0].z);
    VecSet(&corner[1], box[0].x, box[0].y, box[1].z);
    VecSet(&corner[2], box[0].x, box[1].y, box[0].z);
    VecSet(&corner[3], box[0].x, box[1].y, box[1].z);
    VecSet(&corner[4], box[1].x, box[0].y, box[0].z);
    VecSet(&corner[5], box[1].x, box[0].y, box[1].z);
    VecSet(&corner[6], box[1].x, box[1].y, box[0].z);
    VecSet(&corner[7], box[1].x, box[1].y, box[1].z);
    fn_800A0100(place);
    fn_800A0094(&corner[0], &corner[0]);
    fn_800A0094(&corner[1], &corner[1]);
    fn_800A0094(&corner[2], &corner[2]);
    fn_800A0094(&corner[3], &corner[3]);
    fn_800A0094(&corner[4], &corner[4]);
    fn_800A0094(&corner[5], &corner[5]);
    fn_800A0094(&corner[6], &corner[6]);
    fn_800A0094(&corner[7], &corner[7]);
    VecAdd(&corner[0], &place->pos);
    VecAdd(&corner[1], &place->pos);
    VecAdd(&corner[2], &place->pos);
    VecAdd(&corner[3], &place->pos);
    VecAdd(&corner[4], &place->pos);
    VecAdd(&corner[5], &place->pos);
    VecAdd(&corner[6], &place->pos);
    VecAdd(&corner[7], &place->pos);
    best = 1.1f;

    QuadSet(face, &corner[1], &corner[0], &corner[4], &corner[5]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[6], &corner[2], &corner[3], &corner[7]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[2], &corner[0], &corner[1], &corner[3]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[4], &corner[6], &corner[7], &corner[5]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[1], &corner[5], &corner[7], &corner[3]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[2], &corner[6], &corner[4], &corner[0]);
    if (fn_8002C014(start, delta, face, 4, &point, &center, &normal, &t, radius) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    return best <= 1.0f;
}

// A plane: unit normal and offset (0x10 bytes).
struct Plane {
    Vec3 n;
    float d;
};

// The vector and plane helpers below repeat in retail wherever they are used (the plane frame is rebuilt for every
// point that is converted).
inline float VecDot(const Vec3* a, const Vec3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

inline void VecAddScaled(Vec3* out, const Vec3* a, const Vec3* b, float s) {
    float x = b->x * s;
    float y = b->y * s;
    float z = b->z * s;
    out->x = a->x + x;
    out->y = a->y + y;
    out->z = a->z + z;
}

// Coordinates of a point in the frame (u, v) of the plane; u is perpendicular to the normal, v = u x n.
inline void PlaneToLocal(Vec3* out, const Plane* p, const Vec3* in) {
    float ux, uy, uz;
    float vx, vy, vz;
    if (__fabsf(p->n.x) > __fabsf(p->n.y)) {
        float len = FastSqrt(p->n.x * p->n.x + p->n.z * p->n.z);
        ux = p->n.z / len;
        uy = 0.0f;
        uz = -p->n.x / len;
    } else {
        float len = FastSqrt(p->n.y * p->n.y + p->n.z * p->n.z);
        ux = 0.0f;
        uy = p->n.z / len;
        uz = -p->n.y / len;
    }
    vx = uy * p->n.z - uz * p->n.y;
    vy = uz * p->n.x - ux * p->n.z;
    vz = ux * p->n.y - uy * p->n.x;
    VecSet(out, ux * in->x + uy * in->y + uz * in->z, vx * in->x + vy * in->y + vz * in->z, 0.0f);
}

// Range [t1, t2] of the movement start + t * delta, t in 0..1, in which a sphere touches the plane.
inline int PlaneSweepRange(const Plane* p, const Vec3* start, const Vec3* delta, float radius, float* t1, float* t2) {
    float speed = VecDot(&p->n, delta);
    float dist = p->d + VecDot(&p->n, start);
    if (__fabsf(speed) < 1.1920929e-7f) {
        if (__fabsf(dist) > radius)
            return 0;
        *t1 = 0.0f;
        *t2 = 1.0f;
    } else {
        *t1 = (radius - dist) / speed;
        *t2 = (-radius - dist) / speed;
        if (*t1 > *t2) {
            float t = *t2;
            *t2 = *t1;
            *t1 = t;
        }
        if (*t1 > 1.0f || *t2 < 0.0f)
            return 0;
        if (*t1 < 0.0f)
            *t1 = 0.0f;
        if (*t2 > 1.0f)
            *t2 = 1.0f;
    }
    return 1;
}

extern "C" {
void fn_8002CBE4(Vec3* out, const Plane* plane, const Vec3* in);
int fn_8002F3F8(Vec3* poly, int count, Vec3* start, Vec3* delta, Vec3* outPoint, float* outT, float a, float b, float c);
int fn_8002F830(Vec3* poly, int count, Vec3* center, Vec3* outPoint, float radiusSq);
}

// 0x8002C014: sphere moving from start by delta against a convex polygon of 3 or 4 vertices: the contact point, the
// sphere centre just before the contact, the polygon normal and the fraction of the movement.
extern "C" int fn_8002C014(Vec3* start, Vec3* delta, Vec3* poly, int count, Vec3* outPoint, Vec3* outCenter,
                           Vec3* outNormal, float* outT, float radius) {
    Vec3 local[4];
    Plane plane;
    Vec3 start2;
    Vec3 delta2;
    Vec3 center;
    float t;
    float t1;
    float t2;
    float speed, dist;
    float a, b, c;
    float e1x = poly[1].x - poly[0].x;
    float e1y = poly[1].y - poly[0].y;
    float e1z = poly[1].z - poly[0].z;
    float e2x = poly[2].x - poly[0].x;
    float e2y = poly[2].y - poly[0].y;
    float e2z = poly[2].z - poly[0].z;

    outNormal->x = e1y * e2z - e1z * e2y;
    outNormal->y = e1z * e2x - e1x * e2z;
    outNormal->z = e1x * e2y - e1y * e2x;
    VecNormalize(outNormal, outNormal);
    if (VecIsZero(outNormal))
        return 0;
    if (VecDot(outNormal, delta) > 0.0f && !VecIsZero(delta))
        return 0;
    plane.n.x = outNormal->x;
    plane.n.y = outNormal->y;
    plane.n.z = outNormal->z;
    plane.d = -VecDot(outNormal, &poly[0]);
    if (!PlaneSweepRange(&plane, start, delta, radius, &t1, &t2))
        return 0;

    PlaneToLocal(&start2, &plane, start);
    PlaneToLocal(&delta2, &plane, delta);
    PlaneToLocal(&local[0], &plane, &poly[0]);
    PlaneToLocal(&local[1], &plane, &poly[1]);
    PlaneToLocal(&local[2], &plane, &poly[2]);
    if (count > 3)
        PlaneToLocal(&local[3], &plane, &poly[3]);

    // squared radius of the circle in which the sphere cuts the plane: a * t * t + b * t + c
    speed = VecDot(&plane.n, delta);
    dist = plane.d + VecDot(&plane.n, start);
    a = -(speed * speed);
    b = -(2.0f * speed * dist);
    c = radius * radius - dist * dist;
    center.x = delta2.x * t1 + start2.x;
    center.y = delta2.y * t1 + start2.y;
    center.z = 0.0f;
    if (fn_8002F830(local, count, &center, outPoint, c + (a * t1 * t1 + b * t1))) {
        float s;
        fn_8002CBE4(outPoint, &plane, outPoint);
        outCenter->x = start->x;
        outCenter->y = start->y;
        outCenter->z = start->z;
        s = 0.95f * t1;
        VecAddScaled(outCenter, start, delta, s);
        *outT = s;
        return 1;
    }
    if (!VecIsZero(delta) && fn_8002F3F8(local, count, &start2, &delta2, outPoint, &t, a, b, c)) {
        float s;
        fn_8002CBE4(outPoint, &plane, outPoint);
        s = 0.95f * t;
        VecAddScaled(outCenter, start, delta, s);
        *outT = 0.95f * t;
        return 1;
    }
    return 0;
}

extern "C" {
void fn_800A0030(Vec3* out, PlaceF* m, Vec3* v);
void fn_800A02C0(Vec3* arr, const Vec3* v, int index);
}
void Mtx34StoreColumn(Mtx34* m, const Vec3* v, int col);
void MtxInvert(Mtx34* dst, Mtx34* src);

extern "C" void fn_8002D11C(CollBox* out, Vec3* start, Vec3* delta, Vec3* axisX, Vec3* axisY, Vec3* axisZ);
extern "C" int fn_8002E438(Vec3* start, Vec3* delta, Vec3* worldDelta, PlaceF* world, PlaceF* toUnit, Vec3* poly,
                           int count, Vec3* outPoint, Vec3* outCenter, Vec3* outNormal, float* outT);

// 0x8002CBE4: the inverse of PlaneToLocal: a point given in the plane's frame (u, v) back in space.
// retail calls this out of line (fn_8002E438)
#pragma auto_inline off
extern "C" void fn_8002CBE4(Vec3* out, const Plane* plane, const Vec3* in) {
    float ux, uy, uz;
    Vec3 v;

    if (__fabsf(plane->n.x) > __fabsf(plane->n.y)) {
        float len = FastSqrt(plane->n.x * plane->n.x + plane->n.z * plane->n.z);
        ux = plane->n.z / len;
        uy = 0.0f;
        uz = -plane->n.x / len;
    } else {
        float len = FastSqrt(plane->n.y * plane->n.y + plane->n.z * plane->n.z);
        ux = 0.0f;
        uy = plane->n.z / len;
        uz = -plane->n.y / len;
    }
    v.x = uy * plane->n.z - uz * plane->n.y;
    v.y = uz * plane->n.x - ux * plane->n.z;
    v.z = ux * plane->n.y - uy * plane->n.x;
    VecSet(out, ux * in->x, uy * in->x, uz * in->x);
    VecAddScaled(out, out, &v, in->y);
    VecAddScaled(out, out, &plane->n, -plane->d);
}
#pragma auto_inline on

// 0x8002CD5C: ellipsoid (half axes axisX/Y/Z) moving from start by delta against the collision mesh of a stream slot;
// faces with surface bit 8 are skipped. Stores every contact (up to max); returns their number.
extern "C" int fn_8002CD5C(int index, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ, Vec3* delta, int mask,
                           CollHit* out, int max) {
    PlaceF world;
    PlaceF toUnit;
    Vec3 tri[3];
    CollBox box;
    Vec3 unitStart;
    Vec3 unitDelta;
    Vec3 point;
    Vec3 center;
    Vec3 normal;
    Vec3 e0;
    Vec3 e1;
    Vec3 e2;
    float t;
    int surface;
    int n;
    int i;
    int count;
    CollHit* hit;

    if (start == 0 || axisX == 0 || axisY == 0 || axisZ == 0 || delta == 0 || out == 0)
        return 0;
    if (!StreamSlotHasData(&lbl_804D42E4[index]))
        return 0;
    fn_8002D11C(&box, start, delta, axisX, axisY, axisZ);
    n = fn_80034E30(index, &box.min.x, mask);
    count = 0;
    if (n > 0) {
        Mtx34StoreColumn((Mtx34*)&world, axisX, 0);
        Mtx34StoreColumn((Mtx34*)&world, axisY, 1);
        Mtx34StoreColumn((Mtx34*)&world, axisZ, 2);
        VecSet(&world.pos, 0.0f, 0.0f, 0.0f);
        MtxInvert((Mtx34*)&toUnit, (Mtx34*)&world);
        fn_800A0030(&unitStart, &toUnit, start);
        fn_800A0030(&unitDelta, &toUnit, delta);
    }
    hit = out;
    for (i = 0; i < n; i++) {
        CollTriGet(i, tri, &surface);
        if (surface & 0x100)
            continue;
        VecDiff(&e0, &tri[0], &tri[1]);
        if (VecIsZero(&e0))
            continue;
        VecDiff(&e1, &tri[0], &tri[2]);
        if (VecIsZero(&e1))
            continue;
        VecDiff(&e2, &tri[2], &tri[1]);
        if (VecIsZero(&e2))
            continue;
        if (fn_8002E438(&unitStart, &unitDelta, delta, &world, &toUnit, tri, 3, &point, &center, &normal, &t)) {
            if (count >= max)
                return count;
            VecCopy(&hit->point, &point);
            VecCopy(&hit->center, &center);
            VecCopy(&hit->normal, &normal);
            hit->unk24 = -1;
            hit++;
            count++;
        }
    }
    return count;
}

// 0x8002D11C: the box around an ellipsoid (half axes axisX/Y/Z) swept from start by delta.
extern "C" void fn_8002D11C(CollBox* out, Vec3* start, Vec3* delta, Vec3* axisX, Vec3* axisY, Vec3* axisZ) {
    Vec3 axes[3];
    Vec3 dir;

    out->max.x = VecNormalizeLen0(&dir, axisX);
    fn_800A02C0(axes, &dir, 0);
    out->min.x = -out->max.x;
    out->max.y = VecNormalizeLen0(&dir, axisY);
    fn_800A02C0(axes, &dir, 1);
    out->min.y = -out->max.y;
    out->max.z = VecNormalizeLen0(&dir, axisZ);
    fn_800A02C0(axes, &dir, 2);
    out->min.z = -out->max.z;
    fn_8016DA30(out, out, (PlaceF*)axes);
    SweepBox(out, start, delta);
}

extern "C" int fn_8002DB24(Vec3* start, PlaceF* world, PlaceF* toUnit, Vec3* delta, Vec3* worldDelta, Vec3* box,
                           PlaceF* place, Vec3* outPoint, Vec3* outNormal, Vec3* outCenter);

// 0x8002D4E0: the ellipsoid version of fn_8002B11C (half axes axisX/Y/Z, bone boxes of a model).
extern "C" int fn_8002D4E0(int model, CollBox* box, PlaceF* place, PlaceF* places, Vec3* start, Vec3* axisX,
                           Vec3* axisY, Vec3* axisZ, Vec3* delta, int flags, CollHit* out, int max) {
    CollBox bones[254];
    PlaceF world;
    PlaceF toUnit;
    CollBox swept;
    CollBox whole;
    CollBox placed;
    Vec3 point;
    Vec3 normal;
    Vec3 center;
    Vec3 unitStart;
    Vec3 unitDelta;
    int count;
    int i;
    int num;
    SBox* src;
    u16* list;
    CollHit* hit;

    if (model == 0 || box == 0 || places == 0 || start == 0 || axisX == 0 || axisY == 0 || axisZ == 0 || delta == 0 ||
        out == 0)
        return 0;
    count = 0;
    fn_8002D11C(&swept, start, delta, axisX, axisY, axisZ);
    Mtx34StoreColumn((Mtx34*)&world, axisX, 0);
    Mtx34StoreColumn((Mtx34*)&world, axisY, 1);
    Mtx34StoreColumn((Mtx34*)&world, axisZ, 2);
    VecSet(&world.pos, 0.0f, 0.0f, 0.0f);
    MtxInvert((Mtx34*)&toUnit, (Mtx34*)&world);
    fn_800A0030(&unitStart, &toUnit, start);
    fn_800A0030(&unitDelta, &toUnit, delta);
    if (box == 0)
        return 0;
    BoxPlace(&whole, box, place);
    if (!BoxOverlap(&swept, &whole))
        return 0;
    if (flags & 0x20000000) {
        if (fn_8002DB24(&unitStart, &world, &toUnit, &unitDelta, delta, &box->min, place, &point, &normal, &center) &&
            max > 0) {
            count = 1;
            VecCopy(&out->point, &point);
            VecCopy(&out->center, &center);
            VecCopy(&out->normal, &normal);
            out->unk24 = 0;
        }
    } else {
        num = ModelBoneCount(model);
        src = ModelBoneBoxes(model);
        for (i = 0; i < num; i++)
            ShortBoxToBox((Box*)&bones[i], &src[i]);
        list = fn_80037B6C(model);
        if (list == 0)
            return 0;
        hit = out;
        for (i = 0; i < num; i++) {
            int f = fn_80037230(model, list[i]);
            if ((!(f & 0x800) || (flags & 0x800) != 0) && (!(f & 0x2000) || (flags & 0x2000) == 0) &&
                fn_80038230(model, list[i])) {
                BoxPlace(&placed, &bones[i], &places[i]);
                if (BoxOverlap(&swept, &placed) &&
                    fn_8002DB24(&unitStart, &world, &toUnit, &unitDelta, delta, &bones[i].min, &places[i], &point,
                                &normal, &center)) {
                    if (count >= max)
                        return count;
                    count++;
                    VecCopy(&hit->point, &point);
                    VecCopy(&hit->center, &center);
                    VecCopy(&hit->normal, &normal);
                    hit->unk24 = i;
                    hit++;
                }
            }
        }
    }
    return count;
}

// 0x8002DB24: moving ellipsoid against the six faces of a placed box. start and delta are in the space where the
// ellipsoid is the unit sphere (toUnit leads there, world back); keeps the earliest contact.
extern "C" int fn_8002DB24(Vec3* start, PlaceF* world, PlaceF* toUnit, Vec3* delta, Vec3* worldDelta, Vec3* box,
                           PlaceF* place, Vec3* outPoint, Vec3* outNormal, Vec3* outCenter) {
    Vec3 corner[8];
    Vec3 face[4];
    Vec3 point;
    Vec3 normal;
    Vec3 center;
    float t;
    float best;

    // the eight corners of the box {min, max}, turned and moved by its placement
    VecSet(&corner[0], box[0].x, box[0].y, box[0].z);
    VecSet(&corner[1], box[0].x, box[0].y, box[1].z);
    VecSet(&corner[2], box[0].x, box[1].y, box[0].z);
    VecSet(&corner[3], box[0].x, box[1].y, box[1].z);
    VecSet(&corner[4], box[1].x, box[0].y, box[0].z);
    VecSet(&corner[5], box[1].x, box[0].y, box[1].z);
    VecSet(&corner[6], box[1].x, box[1].y, box[0].z);
    VecSet(&corner[7], box[1].x, box[1].y, box[1].z);
    fn_800A0100(place);
    fn_800A0094(&corner[0], &corner[0]);
    fn_800A0094(&corner[1], &corner[1]);
    fn_800A0094(&corner[2], &corner[2]);
    fn_800A0094(&corner[3], &corner[3]);
    fn_800A0094(&corner[4], &corner[4]);
    fn_800A0094(&corner[5], &corner[5]);
    fn_800A0094(&corner[6], &corner[6]);
    fn_800A0094(&corner[7], &corner[7]);
    VecAdd(&corner[0], &place->pos);
    VecAdd(&corner[1], &place->pos);
    VecAdd(&corner[2], &place->pos);
    VecAdd(&corner[3], &place->pos);
    VecAdd(&corner[4], &place->pos);
    VecAdd(&corner[5], &place->pos);
    VecAdd(&corner[6], &place->pos);
    VecAdd(&corner[7], &place->pos);
    best = 1.1f;

    QuadSet(face, &corner[1], &corner[0], &corner[4], &corner[5]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[6], &corner[2], &corner[3], &corner[7]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[2], &corner[0], &corner[1], &corner[3]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[4], &corner[6], &corner[7], &corner[5]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[1], &corner[5], &corner[7], &corner[3]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    QuadSet(face, &corner[2], &corner[6], &corner[4], &corner[0]);
    if (fn_8002E438(start, delta, worldDelta, world, toUnit, face, 4, &point, &center, &normal, &t) && t < best) {
        best = t;
        VecCopy(outPoint, &point);
        VecCopy(outNormal, &normal);
        VecCopy(outCenter, &center);
    }
    return best <= 1.0f;
}

extern "C" {
void fn_800A0030(Vec3* out, PlaceF* m, Vec3* v);
void fn_800A0168(PlaceF* out, PlaceF* in);
int fn_8002F108(PlaceF* out, Plane* plane);
extern PlaceF lbl_80449068;
}
void MtxGetColumn(Vec3* out, const Mtx34* m, int col);

inline void VecNegate(Vec3* v) {
    v->x = -v->x;
    v->y = -v->y;
    v->z = -v->z;
}

inline void VecScaleAdd(Vec3* out, const Vec3* b, float s, const Vec3* a) {
    float x = b->x * s;
    float y = b->y * s;
    float z = b->z * s;
    out->x = x + a->x;
    out->y = y + a->y;
    out->z = z + a->z;
}

// out = m * v (rotation and position).
inline void PlaceApply(Vec3* out, PlaceF* m, Vec3* v) {
    fn_800A0030(out, m, v);
    out->x += m->pos.x;
    out->y += m->pos.y;
    out->z += m->pos.z;
}

// 0x8002E438: ellipsoid (unit sphere in its own space; world leads back) moving by delta against a convex polygon
// given in world space. Same test as fn_8002C014, done in the unit-sphere space.
extern "C" int fn_8002E438(Vec3* start, Vec3* delta, Vec3* worldDelta, PlaceF* world, PlaceF* toUnit, Vec3* poly,
                           int count, Vec3* outPoint, Vec3* outCenter, Vec3* outNormal, float* outT) {
    Vec3 local[4];
    PlaceF frame;
    PlaceF rot;
    Plane plane;
    Plane unit;
    Vec3 u;
    Vec3 v;
    Vec3 start2;
    Vec3 delta2;
    Vec3 center;
    Vec3 p;
    float t1;
    float t2;
    float t;
    float speed, dist;
    float a, b, c;
    int i;
    float e1x, e1y, e1z;
    float e2x, e2y, e2z;

    *outT = 1.1f;
    e1x = poly[1].x - poly[0].x;
    e1y = poly[1].y - poly[0].y;
    e1z = poly[1].z - poly[0].z;
    e2x = poly[2].x - poly[0].x;
    e2y = poly[2].y - poly[0].y;
    e2z = poly[2].z - poly[0].z;
    outNormal->x = e1y * e2z - e1z * e2y;
    outNormal->y = e1z * e2x - e1x * e2z;
    outNormal->z = e1x * e2y - e1y * e2x;
    VecNormalize(outNormal, outNormal);
    if (VecIsZero(outNormal))
        return 0;
    if (VecDot(outNormal, worldDelta) > 0.0f && !VecIsZero(worldDelta))
        return 0;
    plane.n.x = outNormal->x;
    plane.n.y = outNormal->y;
    plane.n.z = outNormal->z;
    plane.d = -VecDot(outNormal, &poly[0]);

    // the plane in the unit-sphere space
    fn_800A0168(&rot, world);
    rot.pos.x = 0.0f;
    rot.pos.y = 0.0f;
    rot.pos.z = 0.0f;
    unit.d = plane.d;
    fn_800A0030(&unit.n, &rot, &plane.n);
    unit.d /= VecNormalizeLen0(&unit.n, &unit.n);
    if (!PlaneSweepRange(&unit, start, delta, 1.0f, &t1, &t2))
        return 0;

    // everything in the frame of that plane
    fn_8002F108(&frame, &unit);
    fn_800A0168(&frame, &frame);
    MtxGetColumn(&u, (Mtx34*)&frame, 0);
    MtxGetColumn(&v, (Mtx34*)&frame, 2);
    VecSet(&start2, VecDot(&u, start), VecDot(&v, start), 0.0f);
    VecSet(&delta2, VecDot(&u, delta), VecDot(&v, delta), 0.0f);
    lbl_80449068 = *toUnit;
    for (i = 0; i < count; i++) {
        fn_800A0030(&p, toUnit, &poly[i]);
        VecSet(&local[i], VecDot(&u, &p), VecDot(&v, &p), 0.0f);
    }

    // squared radius of the circle in which the sphere cuts the plane: a * t * t + b * t + c
    speed = VecDot(&unit.n, delta);
    dist = unit.d + VecDot(&unit.n, start);
    a = -(speed * speed);
    b = -(2.0f * speed * dist);
    c = 1.0f - dist * dist;
    center.x = delta2.x * t1 + start2.x;
    center.y = delta2.y * t1 + start2.y;
    center.z = 0.0f;
    if (fn_8002F830(local, count, &center, outPoint, c + (a * t1 * t1 + b * t1))) {
        Vec3 pos;
        Vec3 off;
        t1 *= 0.95f;
        fn_800E1098(&pos, &u, outPoint->x);
        fn_800E1098(&off, &v, outPoint->y);
        VecAdd(&pos, &off);
        fn_800E1098(&off, &unit.n, unit.d);
        VecNegate(&off);
        VecAdd(&pos, &off);
        VecCopy(outPoint, &pos);
        PlaceApply(outPoint, world, outPoint);
        PlaneToLocal(outPoint, &plane, outPoint);
        fn_8002CBE4(outPoint, &plane, outPoint);
        VecScaleAdd(outCenter, delta, t1, start);
        PlaceApply(outCenter, world, outCenter);
        *outT = t1;
        return 1;
    }
    if (!VecIsZero(delta) && fn_8002F3F8(local, count, &start2, &delta2, outPoint, &t, a, b, c)) {
        Vec3 pos;
        Vec3 off;
        t *= 0.95f;
        fn_800E1098(&pos, &u, outPoint->x);
        fn_800E1098(&off, &v, outPoint->y);
        VecAdd(&pos, &off);
        fn_800E1098(&off, &unit.n, unit.d);
        VecNegate(&off);
        VecAdd(&pos, &off);
        VecCopy(outPoint, &pos);
        PlaceApply(outPoint, world, outPoint);
        PlaneToLocal(outPoint, &plane, outPoint);
        fn_8002CBE4(outPoint, &plane, outPoint);
        VecScaleAdd(outCenter, delta, t, start);
        PlaceApply(outCenter, world, outCenter);
        *outT = t;
        return 1;
    }
    return 0;
}

// a x b; `out` may be one of the operands.
static inline void VecCross(Vec3* out, const Vec3* a, const Vec3* b) {
    float x = a->y * b->z - a->z * b->y;
    float y = a->z * b->x - a->x * b->z;
    float z = a->x * b->y - a->y * b->x;

    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x8002F108: the frame of a plane: columns 0..2 are a tangent, the normal and another tangent; the position is the
// point of the plane closest to the origin. Returns 0 for a zero normal.
extern "C" int fn_8002F108(PlaceF* out, Plane* plane) {
    Vec3 v;
    float x;
    float offset;

    if (VecIsZero(&plane->n))
        return 0;
    fn_800A02C0((Vec3*)out, &plane->n, 1);
    x = plane->n.x;
    if (__fabsf(x) < 1.1920929e-7f && __fabsf(plane->n.y) < 1.1920929e-7f) {
        VecSet(&v, 0.0f, plane->n.z, 0.0f);
    } else {
        float y = plane->n.y;

        if (__fabsf(x) > __fabsf(y)) {
            float len = FastSqrt(x * x + plane->n.z * plane->n.z);

            VecSet(&v, plane->n.z / len, 0.0f, -plane->n.x / len);
        } else {
            float len = FastSqrt(y * y + plane->n.z * plane->n.z);

            VecSet(&v, 0.0f, plane->n.z / len, -plane->n.y / len);
        }
    }
    VecNormalize(&v, &v);
    fn_800A02C0((Vec3*)out, &v, 2);
    VecCross(&v, &plane->n, &v);
    fn_800A02C0((Vec3*)out, &v, 0);
    offset = -plane->d;
    out->pos.x = plane->n.x * offset;
    out->pos.y = plane->n.y * offset;
    out->pos.z = plane->n.z * offset;
    return 1;
}

// Smallest root of a t^2 + b t + c in (0, *t): the same block is expanded twice in fn_8002F3F8 (vertex and edge).
inline bool QuadraticSmaller(float a, float b, float c, float* t) {
    float disc = b * b - 4.0f * a * c;
    float sign;
    float q;
    float r1;
    float r2;
    float best;
    if (disc < 0.0f)
        return false;
    sign = b < 0.0f ? -1.0f : 1.0f;
    q = -0.5f * (sign * FastSqrt(disc) + b);
    r1 = -1.0f;
    r2 = -1.0f;
    if (__fabsf(a) > 1.1920929e-7f)
        r1 = q / a;
    if (__fabsf(q) > 1.1920929e-7f)
        r2 = c / q;
    best = *t;
    if (r1 > 0.0f && r1 < *t)
        best = r1;
    if (r2 > 0.0f && r2 < best)
        best = r2;
    bool found = best != *t;
    *t = best;
    return found;
}

// 0x8002F3F8: first time in 0..1 at which the circle of squared radius a t^2 + b t + c, centred at start + t * delta,
// reaches a vertex or an edge of the polygon.
extern "C" int fn_8002F3F8(Vec3* poly, int count, Vec3* start, Vec3* delta, Vec3* outPoint, float* outT, float a,
                           float b, float c) {
    float best = 1.0f;
    int found = 0;
    Vec3* prev = &poly[count - 1];
    Vec3* p;

    for (p = poly; p < &poly[count]; p++) {
        float wx = p->x - start->x;
        float wy = p->y - start->y;
        float wz = p->z - start->z;
        float ca = a - (delta->x * delta->x + delta->y * delta->y + delta->z * delta->z);
        float cb = 2.0f * (delta->x * wx + delta->y * wy + delta->z * wz) + b;
        float cc = c - (wx * wx + wy * wy + wz * wz);
        float t = best;
        float ex, ey, ez;
        float ed, ew, ee;

        if (QuadraticSmaller(ca, cb, cc, &t)) {
            found = 1;
            best = t;
            VecCopy(outPoint, p);
        }

        ex = prev->x - p->x;
        ey = prev->y - p->y;
        ez = prev->z - p->z;
        ed = ex * delta->x + ey * delta->y + ez * delta->z;
        ew = ex * wx + ey * wy + ez * wz;
        ee = ex * ex + ey * ey + ez * ez;
        t = best;
        if (QuadraticSmaller(ee * ca + ed * ed, ee * cb - 2.0f * ew * ed, ee * cc + ew * ew, &t)) {
            float s = t * ed - ew;
            if (s >= 0.0f && s <= ee) {
                s /= ee;
                found = 1;
                outPoint->x = ex * s;
                outPoint->y = ey * s;
                outPoint->z = ez * s;
                best = t;
                VecAdd(outPoint, p);
            }
        }
        prev = p;
    }
    if (!found)
        return 0;
    *outT = best;
    return 1;
}

// Is the point inside the convex polygon, looking down the z axis (the plane frame of fn_8002C014)?
inline int PolygonContains(Vec3* poly, int count, Vec3* point) {
    Vec3* end = poly + count;
    Vec3* prev = end - 1;
    Vec3* p;
    for (p = poly; p < poly + count; p++) {
        if ((p->x - prev->x) * (point->y - p->y) - (point->x - p->x) * (p->y - prev->y) > 0.0f)
            return 0;
        prev = p;
    }
    return 1;
}

// 0x8002F830: the point of the polygon nearest to center, if its squared distance is at most radiusSq.
extern "C" int fn_8002F830(Vec3* poly, int count, Vec3* center, Vec3* outPoint, float radiusSq) {
    if (PolygonContains(poly, count, center)) {
        VecCopy(outPoint, center);
        return 1;
    }

    Vec3* end = poly + count;
    Vec3* prev = end - 1;
    Vec3* p;
    int found = 0;

    for (p = poly; p < poly + count; p++) {
        float wx = center->x - p->x;
        float wy = center->y - p->y;
        float wz = center->z - p->z;
        float ex = prev->x - p->x;
        float ey = prev->y - p->y;
        float ez = prev->z - p->z;
        float d = wx * ex + wy * ey + wz * ez;
        if (d < 0.0f) {
            float len = wx * wx + wy * wy + wz * wz;
            if (len <= radiusSq) {
                VecCopy(outPoint, p);
                radiusSq = len;
                found = 1;
            }
        } else {
            float len = ex * ex + ey * ey + ez * ez;
            if (d <= len) {
                float t = d / len;
                Vec3 q;
                float dx, dy, dz;
                q.x = ex * t + p->x;
                q.y = ey * t + p->y;
                q.z = ez * t + p->z;
                dx = q.x - center->x;
                dy = q.y - center->y;
                dz = q.z - center->z;
                float dist = dx * dx + dy * dy + dz * dz;
                if (dist <= radiusSq) {
                    VecCopy(outPoint, &q);
                    radiusSq = dist;
                    found = 1;
                }
            }
        }
        prev = p;
    }
    return found;
}

// 0x8002FA34
int StreamSlotIdle(int index) {
    if (index >= 0 && index < lbl_804D42E8) {
        StreamSlot* s = &lbl_804D42E4[index];
        bool r = false;
        if (s->buffer != 0 || s->size == 0)
            r = true;
        return r;
    }
    return false;
}

// 0x8002FA84 (called from another unit under this placeholder name): total bytes of all slots, and of the slots in state 1 or 4
extern "C" void fn_8002FA84(int* loaded, int* total) {
    int a = 0;
    int b = 0;
    int i;
    for (i = 0; i < lbl_804D42E8; i++) {
        StreamSlot* s = &lbl_804D42E4[i];
        b += s->size;
        if (s->state == 1 || s->state == 4)
            a += s->size;
    }
    if (loaded != 0)
        *loaded = a;
    if (total != 0)
        *total = b;
}

// 0x8002FAE4: start reading every slot that is waiting (state 2)
void StreamSlotsStartPending() {
    if (lbl_804D42D4 != 0 && lbl_804D2678 != 0) {
        int i;
        lbl_804D42D4 = 0;
        for (i = 0; i < lbl_804D42E8; i++) {
            StreamSlot* s = &lbl_804D42E4[i];
            if (s->state == 2) {
                s->state = 1;
                StreamRead(0x2E, (StreamEntry*)&s->state, fn_8002FC30, s);
            }
        }
    }
}

// 0x8002FB90: release finished slots (state 3)
void StreamSlotsRelease() {
    if (lbl_804D42D8 != 0 && lbl_804D2678 != 0) {
        int i;
        lbl_804D42D8 = 0;
        for (i = 0; i < lbl_804D42E8; i++) {
            StreamSlot* s = &lbl_804D42E4[i];
            if (s->state == 3) {
                if (s->buffer != 0) {
                    s->state = 0;
                    StreamFree(s->buffer);
                    s->buffer = 0;
                } else {
                    lbl_804D42D8 = 1;
                }
            }
        }
    }
}


inline void LinksRelocate(StreamLink* l, int n, int base) {
    int i;
    for (i = 0; i < n; i++) {
        if (!(l->a & 1))
            l->a += base;
        if (!(l->b & 1))
            l->b += base;
        l++;
    }
}

inline void LinksUnrelocate(StreamLink* l, int n, int base) {
    int i;
    for (i = 0; i < n; i++) {
        if (!(l->a & 1))
            l->a -= base;
        if (!(l->b & 1))
            l->b -= base;
        l++;
    }
}

// 0x8002FC30: stream read callback of a slot: relocate the block on success, retry or drop it on failure
void fn_8002FC30(int result, void* data, void* arg) {
    StreamSlot* s = (StreamSlot*)arg;
    if (result > 0) {
        if (data != 0) {
            fn_800368CC(s, (char*)data);
        } else {
            char* p = (char*)s->buffer + (s->count0 + 3) / 4 * 4;
            s->buffer = 0;
            p += s->count0 * 12;
            s->data28 = 0;
            p += s->count4 * 8;
            s->data2C = 0;
            LinksUnrelocate((StreamLink*)p, s->linkCount, (int)p);
        }
    } else if (result < 0) {
        int r = GunBlockClear8017BD20(&s->state);
        if (r == 2 || r == 1) {
            if (s->buffer == 0)
                StreamRead(0x2E, (StreamEntry*)&s->state, fn_8002FC30, s);
            s->state = 1;
        } else {
            s->buffer = 0;
        }
    } else {
        GunBlockClear8017BCD0(&s->state);
        s->buffer = 0;
    }
}

// 0x8002FD68 (called from another unit under this placeholder name)
extern "C" void fn_8002FD68() {
    int i;
    lbl_804D42D8 = 1;
    for (i = 0; i < lbl_804D42E8; i++)
        GunStateFinish8017BC5C(&lbl_804D42E4[i].state);
}

// 0x8002FDCC
void StreamSlotTick(int index) {
    if (index >= 0 && index < lbl_804D42E8) {
        lbl_804D42D8 = 1;
        GunStateTimerTick8017BAD0(&lbl_804D42E4[index].state);
    }
}

// 0x8002FE18
void StreamSlotStep(int index) {
    if (index >= 0 && index < lbl_804D42E8) {
        lbl_804D42D4 = 1;
        GunStateStep8017BBBC(&lbl_804D42E4[index].state);
    }
}

extern "C" {
float fn_800312B4(const Vec3* point, const Vec3* v0, const Vec3* e0, const Vec3* e1, float* s, float* t);
float fn_8003174C(const Vec3* start, const Vec3* dir, const Vec3* org, const Vec3* edge, float* r, float* t);
}

inline float VecSqLen(const Vec3* v) {
    float xx = v->x * v->x;
    float yy = v->y * v->y;
    float zz = v->z * v->z;
    return zz + (xx + yy);
}

inline float DotXYZ(float x, float y, float z, const Vec3* v) {
    return x * v->x + y * v->y + z * v->z;
}

inline void VecSum(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

// 0x800312B4: squared distance between a point and the triangle v0 + s * e0 + t * e1; the parameters of the nearest
// point go to *s and *t (either may be null). Same algorithm as Magic Software's point-triangle test.
float fn_800312B4(const Vec3* point, const Vec3* v0, const Vec3* e0, const Vec3* e1, float* sOut, float* tOut) {
    float dx = v0->x - point->x;
    float dy = v0->y - point->y;
    float dz = v0->z - point->z;
    float a00 = e0->x * e0->x + e0->y * e0->y + e0->z * e0->z;
    float a01 = e0->x * e1->x + e0->y * e1->y + e0->z * e1->z;
    float a11 = e1->x * e1->x + e1->y * e1->y + e1->z * e1->z;
    float b0 = dx * e0->x + dy * e0->y + dz * e0->z;
    float b1 = dx * e1->x + dy * e1->y + dz * e1->z;
    float c = dx * dx + dy * dy + dz * dz;
    float det = __fabsf(a00 * a11 - a01 * a01);
    float s = a01 * b1 - a11 * b0;
    float t = a01 * b0 - a00 * b1;
    float dist;

    if (s + t <= det) {
        if (s < 0.0f) {
            if (t < 0.0f) {
                // region 4
                if (b0 < 0.0f) {
                    t = 0.0f;
                    if (-b0 >= a00) {
                        s = 1.0f;
                        dist = a00 + 2.0f * b0 + c;
                    } else {
                        s = -b0 / a00;
                        dist = b0 * s + c;
                    }
                } else {
                    s = 0.0f;
                    if (b1 >= 0.0f) {
                        t = 0.0f;
                        dist = c;
                    } else if (-b1 >= a11) {
                        t = 1.0f;
                        dist = a11 + 2.0f * b1 + c;
                    } else {
                        t = -b1 / a11;
                        dist = b1 * t + c;
                    }
                }
            } else {
                // region 3
                s = 0.0f;
                if (b1 >= 0.0f) {
                    t = 0.0f;
                    dist = c;
                } else if (-b1 >= a11) {
                    t = 1.0f;
                    dist = a11 + 2.0f * b1 + c;
                } else {
                    t = -b1 / a11;
                    dist = b1 * t + c;
                }
            }
        } else if (t < 0.0f) {
            // region 5
            t = 0.0f;
            if (b0 >= 0.0f) {
                s = 0.0f;
                dist = c;
            } else if (-b0 >= a00) {
                s = 1.0f;
                dist = a00 + 2.0f * b0 + c;
            } else {
                s = -b0 / a00;
                dist = b0 * s + c;
            }
        } else {
            // region 0: inside
            float inv = 1.0f / det;
            s *= inv;
            t *= inv;
            dist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
        }
    } else if (s < 0.0f) {
        // region 2
        float tmp0 = a01 + b0;
        float tmp1 = a11 + b1;
        if (tmp1 > tmp0) {
            float numer = tmp1 - tmp0;
            float denom = a11 + (a00 - 2.0f * a01);
            if (numer >= denom) {
                s = 1.0f;
                t = 0.0f;
                dist = a00 + 2.0f * b0 + c;
            } else {
                s = numer / denom;
                t = 1.0f - s;
                dist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
            }
        } else {
            s = 0.0f;
            if (tmp1 <= 0.0f) {
                t = 1.0f;
                dist = a11 + 2.0f * b1 + c;
            } else if (b1 >= 0.0f) {
                t = 0.0f;
                dist = c;
            } else {
                t = -b1 / a11;
                dist = b1 * t + c;
            }
        }
    } else if (t < 0.0f) {
        // region 6
        float tmp0 = a01 + b1;
        float tmp1 = a00 + b0;
        if (tmp1 > tmp0) {
            float numer = tmp1 - tmp0;
            float denom = a11 + (a00 - 2.0f * a01);
            if (numer >= denom) {
                t = 1.0f;
                s = 0.0f;
                dist = a11 + 2.0f * b1 + c;
            } else {
                t = numer / denom;
                s = 1.0f - t;
                dist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
            }
        } else {
            t = 0.0f;
            if (tmp1 <= 0.0f) {
                s = 1.0f;
                dist = a00 + 2.0f * b0 + c;
            } else if (b0 >= 0.0f) {
                s = 0.0f;
                dist = c;
            } else {
                s = -b0 / a00;
                dist = b0 * s + c;
            }
        }
    } else {
        // region 1
        float numer = a11 + b1 - a01 - b0;
        if (numer <= 0.0f) {
            s = 0.0f;
            t = 1.0f;
            dist = a11 + 2.0f * b1 + c;
        } else {
            float denom = a11 + (a00 - 2.0f * a01);
            if (numer >= denom) {
                s = 1.0f;
                t = 0.0f;
                dist = a00 + 2.0f * b0 + c;
            } else {
                s = numer / denom;
                t = 1.0f - s;
                dist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
            }
        }
    }
    if (sOut != 0)
        *sOut = s;
    if (tOut != 0)
        *tOut = t;
    return __fabsf(dist);
}

// 0x8003174C: squared distance between the segments start + s * dir and org + t * edge; the parameters of the nearest
// points go to *sOut and *tOut (either may be null). Same algorithm as Magic Software's segment-segment test.
float fn_8003174C(const Vec3* start, const Vec3* dir, const Vec3* org, const Vec3* edge, float* sOut, float* tOut) {
    float dx = start->x - org->x;
    float dy = start->y - org->y;
    float dz = start->z - org->z;
    float a00 = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
    float a01 = -(dir->x * edge->x + dir->y * edge->y + dir->z * edge->z);
    float a11 = edge->x * edge->x + edge->y * edge->y + edge->z * edge->z;
    float b0 = dx * dir->x + dy * dir->y + dz * dir->z;
    float c = dx * dx + dy * dy + dz * dz;
    float det = __fabsf(a00 * a11 - a01 * a01);
    float s;
    float t;
    float tmp;
    float dist;

    if (det >= 1.1920929e-7f) {
        float b1 = -(dx * edge->x + dy * edge->y + dz * edge->z);
        s = a01 * b1 - a11 * b0;
        t = a01 * b0 - a00 * b1;
        if (s >= 0.0f) {
            if (s <= det) {
                if (t >= 0.0f) {
                    if (t <= det) {
                        // region 0: both interior
                        float inv = 1.0f / det;
                        t *= inv;
                        s *= inv;
                        dist = s * (a00 * s + a01 * t + 2.0f * b0) + t * (a01 * s + a11 * t + 2.0f * b1) + c;
                    } else {
                        // region 3
                        t = 1.0f;
                        tmp = a01 + b0;
                        if (tmp >= 0.0f) {
                            s = 0.0f;
                            dist = a11 + 2.0f * b1 + c;
                        } else if (-tmp >= a00) {
                            s = 1.0f;
                            dist = c + (a00 + a11) + 2.0f * (b1 + tmp);
                        } else {
                            s = -tmp / a00;
                            dist = c + (a11 + (2.0f * b1 + tmp * s));
                        }
                    }
                } else {
                    // region 7
                    t = 0.0f;
                    if (b0 >= 0.0f) {
                        s = 0.0f;
                        dist = c;
                    } else if (-b0 >= a00) {
                        s = 1.0f;
                        dist = a00 + 2.0f * b0 + c;
                    } else {
                        s = -b0 / a00;
                        dist = b0 * s + c;
                    }
                }
            } else if (t >= 0.0) {
                if (t <= det) {
                    // region 1
                    s = 1.0f;
                    tmp = a01 + b1;
                    if (tmp >= 0.0f) {
                        t = 0.0f;
                        dist = a00 + 2.0f * b0 + c;
                    } else if (-tmp >= a11) {
                        t = 1.0f;
                        dist = c + (a00 + a11) + 2.0f * (b0 + tmp);
                    } else {
                        t = -tmp / a11;
                        dist = c + (a00 + (2.0f * b0 + tmp * t));
                    }
                } else {
                    // region 2
                    tmp = a01 + b0;
                    if (-tmp <= a00) {
                        t = 1.0f;
                        if (tmp >= 0.0f) {
                            s = 0.0f;
                            dist = a11 + 2.0f * b1 + c;
                        } else {
                            s = -tmp / a00;
                            dist = c + (a11 + (2.0f * b1 + tmp * s));
                        }
                    } else {
                        s = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            t = 0.0f;
                            dist = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            t = 1.0f;
                            dist = c + (a00 + a11) + 2.0f * (b0 + tmp);
                        } else {
                            t = -tmp / a11;
                            dist = c + (a00 + (2.0f * b0 + tmp * t));
                        }
                    }
                }
            } else {
                // region 8
                if (-b0 < a00) {
                    t = 0.0f;
                    if (b0 >= 0.0f) {
                        s = 0.0f;
                        dist = c;
                    } else {
                        s = -b0 / a00;
                        dist = b0 * s + c;
                    }
                } else {
                    s = 1.0f;
                    tmp = a01 + b1;
                    if (tmp >= 0.0f) {
                        t = 0.0f;
                        dist = a00 + 2.0f * b0 + c;
                    } else if (-tmp >= a11) {
                        t = 1.0f;
                        dist = c + (a00 + a11) + 2.0f * (b0 + tmp);
                    } else {
                        t = -tmp / a11;
                        dist = c + (a00 + (2.0f * b0 + tmp * t));
                    }
                }
            }
        } else if (t >= 0.0f) {
            if (t <= det) {
                // region 5
                s = 0.0f;
                if (b1 >= 0.0f) {
                    t = 0.0f;
                    dist = c;
                } else if (-b1 >= a11) {
                    t = 1.0f;
                    dist = a11 + 2.0f * b1 + c;
                } else {
                    t = -b1 / a11;
                    dist = b1 * t + c;
                }
            } else {
                // region 4
                tmp = a01 + b0;
                if (tmp < 0.0f) {
                    t = 1.0f;
                    if (-tmp >= a00) {
                        s = 1.0f;
                        dist = c + (a00 + a11) + 2.0f * (b1 + tmp);
                    } else {
                        s = -tmp / a00;
                        dist = c + (a11 + (2.0f * b1 + tmp * s));
                    }
                } else {
                    s = 0.0f;
                    if (b1 >= 0.0f) {
                        t = 0.0f;
                        dist = c;
                    } else if (-b1 >= a11) {
                        t = 1.0f;
                        dist = a11 + 2.0f * b1 + c;
                    } else {
                        t = -b1 / a11;
                        dist = b1 * t + c;
                    }
                }
            }
        } else {
            // region 6
            if (b0 < 0.0f) {
                t = 0.0f;
                if (-b0 >= a00) {
                    s = 1.0f;
                    dist = a00 + 2.0f * b0 + c;
                } else {
                    s = -b0 / a00;
                    dist = b0 * s + c;
                }
            } else {
                s = 0.0f;
                if (b1 >= 0.0f) {
                    t = 0.0f;
                    dist = c;
                } else if (-b1 >= a11) {
                    t = 1.0f;
                    dist = a11 + 2.0f * b1 + c;
                } else {
                    t = -b1 / a11;
                    dist = b1 * t + c;
                }
            }
        }
    } else {
        // parallel
        float b1;
        if (a01 > 0.0f) {
            if (b0 >= 0.0f) {
                s = 0.0f;
                t = 0.0f;
                dist = c;
            } else if (-b0 <= a00) {
                s = -b0 / a00;
                t = 0.0f;
                dist = b0 * s + c;
            } else {
                b1 = -(dx * edge->x + dy * edge->y + dz * edge->z);
                s = 1.0f;
                tmp = a00 + b0;
                if (-tmp >= a01) {
                    t = 1.0f;
                    dist = c + (a11 + (a00 + 2.0f * (b1 + (a01 + b0))));
                } else {
                    t = -tmp / a01;
                    dist = t * (a11 * t + 2.0f * (a01 + b1)) + (c + (2.0f * b0 + a00));
                }
            }
        } else if (-b0 >= a00) {
            s = 1.0f;
            t = 0.0f;
            dist = a00 + 2.0f * b0 + c;
        } else if (b0 <= 0.0f) {
            s = -b0 / a00;
            t = 0.0f;
            dist = b0 * s + c;
        } else {
            b1 = -(dx * edge->x + dy * edge->y + dz * edge->z);
            s = 0.0f;
            if (b0 >= -a01) {
                t = 1.0f;
                dist = a11 + 2.0f * b1 + c;
            } else {
                t = -b0 / a01;
                dist = t * (a11 * t + 2.0f * b1) + c;
            }
        }
    }
    if (sOut != 0)
        *sOut = s;
    if (tOut != 0)
        *tOut = t;
    return __fabsf(dist);
}

// 0x8002FE64: squared distance between the segment start + r * dir and the triangle v0 + s * e0 + t * e1; the
// parameters of the nearest points are optional outputs. Same algorithm as Magic Software's segment-triangle
// distance: solve for the lines, then pick the edges and ends to try from the signs of r, s, t and s + t - 1.
extern "C" float fn_8002FE64(const Vec3* start, const Vec3* dir, const Vec3* v0, const Vec3* e0, const Vec3* e1,
                             float* outR, float* outS, float* outT) {
    Vec3 org;
    Vec3 edge;
    Vec3 pt;
    float r, s, t;
    float r0, s0, t0;
    float dist, dist0;
    float dx = v0->x - start->x;
    float dy = v0->y - start->y;
    float dz = v0->z - start->z;
    float a00 = VecSqLen(dir);
    float a01 = -VecDot(dir, e0);
    float a02 = -VecDot(dir, e1);
    float a11 = VecDot(e0, e0);
    float a12 = VecDot(e0, e1);
    float a22 = VecDot(e1, e1);
    float b0 = -DotXYZ(dx, dy, dz, dir);
    float b1 = DotXYZ(dx, dy, dz, e0);
    float b2 = DotXYZ(dx, dy, dz, e1);
    float nx = e0->y * e1->z - e0->z * e1->y;
    float ny = e0->z * e1->x - e0->x * e1->z;
    float nz = e0->x * e1->y - e0->y * e1->x;
    float dn = dir->x * nx + dir->y * ny + dir->z * nz;

    if (dn * dn >= 1.1920929e-7f * a00 * (nx * nx + ny * ny + nz * nz)) {
        float cof00 = a11 * a22 - a12 * a12;
        float cof01 = a02 * a12 - a01 * a22;
        float cof02 = a01 * a12 - a02 * a11;
        float cof11 = a00 * a22 - a02 * a02;
        float cof12 = a02 * a01 - a00 * a12;
        float cof22 = a00 * a11 - a01 * a01;
        float inv = 1.0f / (a00 * cof00 + a01 * cof01 + a02 * cof02);
        float rhs0 = -b0 * inv;
        float rhs1 = -b1 * inv;
        float rhs2 = -b2 * inv;

        r = cof00 * rhs0 + cof01 * rhs1 + cof02 * rhs2;
        s = cof01 * rhs0 + cof11 * rhs1 + cof12 * rhs2;
        t = cof02 * rhs0 + cof12 * rhs1 + cof22 * rhs2;
        if (r < 0.0f) {
            if (s + t <= 1.0f) {
                if (s < 0.0f) {
                    if (t < 0.0f) {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                        VecCopy(&org, v0);
                        VecCopy(&edge, e0);
                        dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &s0);
                        t0 = 0.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                        dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                        r0 = 0.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                    } else {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                        dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                        r0 = 0.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                    dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                    r0 = 0.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else {
                    dist = fn_800312B4(start, v0, e0, e1, &s, &t);
                    r = 0.0f;
                }
            } else {
                if (s < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e1);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                    dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                    r0 = 0.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                    dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                    r0 = 0.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else {
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 1.0f - t;
                    dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
                    r0 = 0.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                }
            }
        } else if (r <= 1.0f) {
            if (s + t <= 1.0f) {
                if (s < 0.0f) {
                    if (t < 0.0f) {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                        VecCopy(&org, v0);
                        VecCopy(&edge, e0);
                        dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &s0);
                        t0 = 0.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                    } else {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                } else {
                    dist = 0.0f;
                }
            } else {
                if (s < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e1);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else {
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 1.0f - t;
                }
            }
        } else {
            if (s + t <= 1.0f) {
                if (s < 0.0f) {
                    if (t < 0.0f) {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                        VecCopy(&org, v0);
                        VecCopy(&edge, e0);
                        dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &s0);
                        t0 = 0.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                        VecSum(&pt, start, dir);
                        dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                        r0 = 1.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                    } else {
                        VecCopy(&org, v0);
                        VecCopy(&edge, e1);
                        dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                        s = 0.0f;
                        VecSum(&pt, start, dir);
                        dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                        r0 = 1.0f;
                        if (dist0 < dist) {
                            dist = dist0;
                            r = r0;
                            s = s0;
                            t = t0;
                        }
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                    VecSum(&pt, start, dir);
                    dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                    r0 = 1.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else {
                    VecSum(&pt, start, dir);
                    dist = fn_800312B4(&pt, v0, e0, e1, &s, &t);
                    r = 1.0f;
                }
            } else {
                if (s < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e1);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                    VecSum(&pt, start, dir);
                    dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                    r0 = 1.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else if (t < 0.0f) {
                    VecCopy(&org, v0);
                    VecCopy(&edge, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
                    t = 0.0f;
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
                    s0 = 1.0f - t0;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                    VecSum(&pt, start, dir);
                    dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                    r0 = 1.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                } else {
                    VecSum(&org, v0, e0);
                    VecDiff(&edge, e1, e0);
                    dist = fn_8003174C(start, dir, &org, &edge, &r, &t);
                    s = 1.0f - t;
                    VecSum(&pt, start, dir);
                    dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
                    r0 = 1.0f;
                    if (dist0 < dist) {
                        dist = dist0;
                        r = r0;
                        s = s0;
                        t = t0;
                    }
                }
            }
        }
    } else {
        // the segment is parallel to the plane: try every edge and both ends
        VecCopy(&org, v0);
        VecCopy(&edge, e0);
        dist = fn_8003174C(start, dir, &org, &edge, &r, &s);
        t = 0.0f;
        VecCopy(&edge, e1);
        dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
        s0 = 0.0f;
        if (dist0 < dist) {
            dist = dist0;
            r = r0;
            s = s0;
            t = t0;
        }
        VecSum(&org, v0, e0);
        VecDiff(&edge, e1, e0);
        dist0 = fn_8003174C(start, dir, &org, &edge, &r0, &t0);
        s0 = 1.0f - t0;
        if (dist0 < dist) {
            dist = dist0;
            r = r0;
            s = s0;
            t = t0;
        }
        dist0 = fn_800312B4(start, v0, e0, e1, &s0, &t0);
        r0 = 0.0f;
        if (dist0 < dist) {
            dist = dist0;
            r = r0;
            s = s0;
            t = t0;
        }
        VecSum(&pt, start, dir);
        dist0 = fn_800312B4(&pt, v0, e0, e1, &s0, &t0);
        r0 = 1.0f;
        if (dist0 < dist) {
            dist = dist0;
            r = r0;
            s = s0;
            t = t0;
        }
    }
    if (outR != 0)
        *outR = r;
    if (outS != 0)
        *outS = s;
    if (outT != 0)
        *outT = t;
    return dist;
}

// 0x80031E48 (called from other units under this placeholder name): do two integer boxes overlap?
// Each box is {min x, y, z, max x, y, z}.
extern "C" int fn_80031E48(int* a, int* b) {
    int ahx = (a[3] - a[0]) / 2;
    int ahy = (a[4] - a[1]) / 2;
    int ahz = (a[5] - a[2]) / 2;
    int acx = (a[3] + a[0]) / 2;
    int acy = (a[4] + a[1]) / 2;
    int acz = (a[5] + a[2]) / 2;
    int bhx = (b[3] - b[0]) / 2;
    int bhy = (b[4] - b[1]) / 2;
    int bhz = (b[5] - b[2]) / 2;
    int bcx = (b[3] + b[0]) / 2;
    int bcy = (b[4] + b[1]) / 2;
    int bcz = (b[5] + b[2]) / 2;
    if (__abs(bcx - acx) <= ahx + bhx && __abs(bcy - acy) <= ahy + bhy && __abs(bcz - acz) <= ahz + bhz)
        return 1;
    return 0;
}

// 0x80031FAC (called from another unit under this placeholder name; Chunk6Load): file chunk handler for type 6 (array of 0x68-byte records)
extern "C" int fn_80031FAC(void* data, int size, void* ctx) {
    int* p = (size > 0) ? (int*)data : 0;
    if (*p == 6) {
        lbl_804D42D0 = p[1];
        lbl_804D42CC = Fits(size - 0x20, p[1] * 0x68) ? (int*)data + 8 : 0;
    }
    return 1;
}

// 0x80032014 (called from another unit under this placeholder name; ChunkNodesLoad): file chunk handler (0x48-byte records followed by 0x20-byte records)
extern "C" int fn_80032014(void* data, int size, void* ctx) {
    int* h = (size > 0) ? (int*)data : 0;
    int left;
    int bytes;
    int pad;
    left = size - 0x20;
    data = (char*)data + 0x20;
    bytes = h[1] * 0x48;
    pad = ((bytes + 0x1F) & ~0x1F) - bytes;
    left -= bytes;
    data = (char*)data + bytes;
    left -= pad;
    data = (char*)data + pad;
    lbl_804D42BC = (char*)(Fits(left, h[2] << 5) ? data : 0);
    lbl_804D42C0 = h[2];
    return 1;
}

// 0x80032094 (called from another unit under this placeholder name; DebugOptionSet): debug option 0: value -1 toggles, 0/1 sets; returns the new value
extern "C" int fn_80032094(int which, int value) {
    int r = -1;
    switch (which) {
    case 0:
        switch (value) {
        case -1:
            r = (u32)__cntlzw(lbl_804D42A8) >> 5;
            lbl_804D42A8 = r;
            break;
        case 0:
        case 1:
            r = value;
            lbl_804D42A8 = value;
            break;
        default:
            r = lbl_804D42A8;
            break;
        }
        break;
    case 1:
        break;
    }
    return r;
}

static inline void SlotsRelease() {
    if (lbl_804D42D8 != 0 && lbl_804D2678 != 0) {
        int i;
        lbl_804D42D8 = 0;
        for (i = 0; i < lbl_804D42E8; i++) {
            StreamSlot* s = &lbl_804D42E4[i];
            if (s->state == 3) {
                if (s->buffer != 0) {
                    s->state = 0;
                    StreamFree(s->buffer);
                    s->buffer = 0;
                } else {
                    lbl_804D42D8 = 1;
                }
            }
        }
    }
}

static inline void SlotsFinishAll() {
    int i;
    lbl_804D42D8 = 1;
    for (i = 0; i < lbl_804D42E8; i++)
        GunStateFinish8017BC5C(&lbl_804D42E4[i].state);
}

// 0x800320F4 (called from another unit under this placeholder name; StreamSlotsShutdown)
extern "C" void fn_800320F4() {
    SlotsFinishAll();
    SlotsRelease();
    lbl_804D42AC = 0;
    lbl_804D42B0 = 0;
    lbl_804D42B4 = 0;
    lbl_804D42BC = 0;
    lbl_804D42C4 = 0;
    lbl_804D42CC = 0;
    lbl_804D42E0 = 0;
    lbl_804D42E4 = 0;
    lbl_804D42E8 = 0;
    lbl_804D42EC = 0;
    lbl_804D42D4 = 0;
    lbl_804D42D8 = 0;
}

// 0x80032200 (called from another unit under this placeholder name; StreamSlotsInit)
extern "C" int fn_80032200() {
    lbl_804D42AC = 0;
    lbl_804D42B0 = 0;
    lbl_804D42B4 = 0;
    lbl_804D42BC = 0;
    lbl_804D42C4 = 0;
    lbl_804D42CC = 0;
    lbl_804D42E0 = 0;
    lbl_804D42E4 = 0;
    lbl_804D42E8 = 0;
    lbl_804D42EC = 0;
    lbl_804D42DC = 0;
    lbl_804D42D4 = 0;
    lbl_804D42D8 = 0;
    FileAddHandler(0x2E, fn_80036688, 0);
    return 1;
}

// ---- Functions not drafted yet (declarations only; retail assembly is used for them) ----

// ---- Functions not drafted yet ----
// TODO (not drafted yet, 0x120 bytes at 0x80032D34)
// TODO (not drafted yet, 0x70 bytes at 0x800333E0)
// TODO (not drafted yet, 0x54 bytes at 0x80033450)
// TODO (not drafted yet, 0x144 bytes at 0x80034E30)
// TODO (not drafted yet, 0xC8 bytes at 0x80035330)
extern "C" int fn_80036020(s16* pos, u16* size);
// TODO (not drafted yet, 0x3C bytes at 0x8003664C)
// TODO (not drafted yet, 0x138 bytes at 0x800368CC)


// Model records (declared the same way in u_8003CC90.cpp).
struct ModelPrim {
    int tex;            // 0x00: texture id
    int flags;          // 0x04: bit 0: triangle list, else triangle strip
    int count;          // 0x08: vertex count
    u8 pad0C[0x14 - 0x0C];
    u8* recs;           // 0x14: 13-byte vertex records, big-endian vertex index at +12
    Vec3* verts;        // 0x18
    u8 pad1C[0x30 - 0x1C];
};

struct ModelMesh {
    ModelPrim* prims;   // 0x00
    u8 pad04[0x0C - 0x04];
    int nPrims;         // 0x0C
    u8 pad10[0x1C - 0x10];
    int bone;           // 0x1C: placement index, -1: none
    u32 flags;          // 0x20
    u8 pad24[0x30 - 0x24];
};

struct ModelEntry {
    int texCount;       // 0x00
    int meshCount;      // 0x04
    u8 pad08[0x68 - 0x08];
};

extern "C" {
ModelMesh* fn_8003DEFC(ModelEntry* e);
u32 fn_800102F8(int tex);
}

// Ray (o, d) against the triangle (a, b, c): the usual determinant form (det = ab . (ac x d)); retail returns 0/1
// through r0 from three places, so it was an inlined function.
inline int RayTriangle(const Vec3* o, const Vec3* d, float ax, float ay, float az,
                       float bx, float by, float bz, float cx, float cy, float cz, float* t) {
    float e1x = bx - ax;
    float e1y = by - ay;
    float e1z = bz - az;
    float e2x = cx - ax;
    float e2y = cy - ay;
    float e2z = cz - az;
    float px = d->z * e2y - d->y * e2z;
    float py = d->x * e2z - d->z * e2x;
    float pz = d->y * e2x - d->x * e2y;
    float det = e1x * px + e1y * py + e1z * pz;
    float inv, u, v;
    float sx, sy, sz;
    float qx, qy, qz;
    if (det > -0.0001f && det < 0.0001f)
        return 0;
    inv = 1.0f / det;
    sx = o->x - ax;
    sy = o->y - ay;
    sz = o->z - az;
    u = inv * (sx * px + sy * py + sz * pz);
    if (u < 0.0f || u > 1.0f)
        return 0;
    qx = sz * e1y - sy * e1z;
    qy = sx * e1z - sz * e1x;
    qz = sy * e1x - sx * e1y;
    v = inv * (d->x * qx + d->y * qy + d->z * qz);
    if (v < 0.0f || u + v > 1.0f)
        return 0;
    *t = inv * (e2x * qx + e2y * qy + e2z * qz);
    return 1;
}

// The second kind of model records (lbl_804D42C4): a primitive list per model.
struct ShapePrim {
    u8 pad00[6];
    s16 bone;           // 0x06
    u8 pad08[4];
    u32 flags;          // 0x0C
    u8 pad10[0x20 - 0x10];
};

struct ShapeEntry {
    ShapePrim* prims;   // 0x00
    int count;          // 0x04
};

extern "C" int fn_8003247C(u32 id, int mesh, Vec3* start, Vec3* end, PlaceF* places, Vec3* outPoint, Vec3* outNormal,
                           u32* flags, int* outTex, float* outDistSq);

// 0x8003226C: segment start-end against one mesh (or primitive) of a model, after a quick test of its bone's box.
extern "C" int fn_8003226C(u32 id, int mesh, Vec3* start, Vec3* end, PlaceF* places, CollBox* boxes, Vec3* outPoint,
                           Vec3* outNormal, u32* flags, int* outTex, float* outDistSq) {
    int model = id & 0xFFFF;

    *outDistSq = 3.4028235e38f;
    if (lbl_804D42CC != 0) {
        ModelEntry* e;
        ModelMesh* m;
        ModelMesh* meshes;
        if (model < 0 || model >= lbl_804D42D0)
            return 0;
        e = (ModelEntry*)lbl_804D42CC + model;
        if (mesh < 0 || mesh >= e->meshCount)
            return 0;
        meshes = fn_8003DEFC(e);
        if (meshes == 0)
            return 0;
        m = &meshes[mesh];
        if (m->flags & 0x140F)
            return 0;
        if (m->bone >= 0 && m->bone < 0xFFFF) {
            Vec3 hit;
            Vec3 nrm;
            float t;
            if (!fn_800331F8(start, end, &boxes[m->bone], &places[m->bone], &hit, &nrm, &t))
                return 0;
        }
        return fn_8003247C(id, mesh, start, end, places, outPoint, outNormal, flags, outTex, outDistSq);
    }
    {
        ShapeEntry* e;
        ShapePrim* prim;
        if (lbl_804D42C4 == 0 || model < 0 || model >= lbl_804D42C8)
            return 0;
        e = (ShapeEntry*)lbl_804D42C4 + model;
        if (mesh < 0 || mesh >= e->count)
            return 0;
        prim = &e->prims[mesh];
        if (prim->flags & 0x140F)
            return 0;
        if (prim->bone >= 0) {
            Vec3 hit;
            Vec3 nrm;
            float t;
            if (!fn_800331F8(start, end, &boxes[prim->bone], &places[prim->bone], &hit, &nrm, &t))
                return 0;
        }
    }
    return 0;
}

// 0x8003247C: segment start-end against the triangles of one mesh of a model; places holds the placement of each
// bone. Primitives whose texture flags meet *flags (or 0x1000) are skipped. Returns 1 with the nearest hit: point,
// normal, texture flags (in *flags), texture id and squared distance (start-point distance along the segment).
extern "C" int fn_8003247C(u32 id, int mesh, Vec3* start, Vec3* end, PlaceF* places, Vec3* outPoint, Vec3* outNormal,
                           u32* flags, int* outTex, float* outDistSq) {
    int model = id & 0xFFFF;
    int found = 0;
    Vec3 delta;
    Vec3 dir;
    Vec3 localStart;
    Vec3 localEnd;

    *outDistSq = 3.4028235e38f;
    if (model >= 0 && model < lbl_804D42D0) {
        ModelEntry* e = &((ModelEntry*)lbl_804D42CC)[model];
        ModelMesh* m = fn_8003DEFC(e);
        if (m == 0)
            return 0;
        if (mesh >= 0 && mesh < e->meshCount) {
            u32 hitFlags = 0;
            int hitTex = 0;
            int flip;
            float ax, ay, az;
            float bx, by, bz;
            float cx, cy, cz;
            float best;
            float len;
            float hitT;
            float t;
            int nPrims;
            int p;

            m += mesh;
            if (m->flags & 0x140F)
                return 0;
            if (m->bone >= 0) {
                PlaceF* place = &places[m->bone];
                localStart.x = start->x - place->pos.x;
                localStart.y = start->y - place->pos.y;
                localStart.z = start->z - place->pos.z;
                localEnd.x = end->x - place->pos.x;
                localEnd.y = end->y - place->pos.y;
                localEnd.z = end->z - place->pos.z;
                lbl_80449068 = *place;
                fn_800A0094(&localStart, &localStart);
                fn_800A0094(&localEnd, &localEnd);
                delta.x = localEnd.x - localStart.x;
                delta.y = localEnd.y - localStart.y;
                delta.z = localEnd.z - localStart.z;
                len = best = VecNormalizeLen0(&dir, &delta);
                nPrims = m->nPrims;
                for (p = 0; p < nPrims; p++) {
                    ModelPrim* prim = &m->prims[p];
                    u32 texFlags = fn_800102F8(prim->tex);
                    int tex = prim->tex;
                    int step;
                    int n;
                    int i;
                    if (texFlags & (*flags | 0x1000))
                        continue;
                    step = 1;
                    if (prim->flags & 1)
                        step = 3;
                    n = prim->count - 2;
                    for (i = 0; i < n; i += step) {
                        u8* rec = &prim->recs[i * 13];
                        int a = (rec[12] << 8) | rec[13];
                        int b = (rec[25] << 8) | rec[26];
                        int c = (rec[38] << 8) | rec[39];
                        Vec3* va;
                        Vec3* vb;
                        Vec3* vc;
                        float x0, y0, z0;
                        float x1, y1, z1;
                        float x2, y2, z2;
                        if (a == b || a == c || b == c)
                            continue;
                        va = &prim->verts[a];
                        vb = &prim->verts[b];
                        vc = &prim->verts[c];
                        x0 = va->x;
                        y0 = va->y;
                        z0 = va->z;
                        x1 = vb->x;
                        y1 = vb->y;
                        z1 = vb->z;
                        x2 = vc->x;
                        y2 = vc->y;
                        z2 = vc->z;
                        if (RayTriangle(&localStart, &dir, x0, y0, z0, x1,
                                        y1, z1, x2, y2, z2, &t) &&
                            t >= 0.0f && t <= best) {
                            ax = x0;
                            ay = y0;
                            az = z0;
                            bx = x1;
                            by = y1;
                            bz = z1;
                            cx = x2;
                            cy = y2;
                            cz = z2;
                            hitFlags = texFlags;
                            hitTex = tex;
                            flip = step == 1 && (i & 1);
                            hitT = t;
                            best = t;
                            found = 1;
                        }
                    }
                }
            }
            if (found) {
                float e1x, e1y, e1z;
                float e2x, e2y, e2z;
                *flags = hitFlags;
                *outTex = hitTex;
                if (m->flags & 0x10000)
                    *flags |= 0x8B;
                e1x = bx - ax;
                e1y = by - ay;
                e1z = bz - az;
                e2x = cx - ax;
                e2y = cy - ay;
                e2z = cz - az;
                outNormal->x = e1y * e2z - e1z * e2y;
                outNormal->y = e1z * e2x - e1x * e2z;
                outNormal->z = e1x * e2y - e1y * e2x;
                VecNormalize(outNormal, outNormal);
                if (flip)
                    VecNegate(outNormal);
                *outDistSq = hitT * hitT;
                if (m->bone >= 0) {
                    fn_800A0100(&places[m->bone]);
                    fn_800A0094(outNormal, outNormal);
                    VecDiff(&dir, end, start);
                    if (0.0f != len)
                        hitT = hitT / len;
                    else
                        hitT = 0.0f;
                }
                outPoint->x = dir.x * hitT + start->x;
                outPoint->y = dir.y * hitT + start->y;
                outPoint->z = dir.z * hitT + start->z;
            }
        }
    }
    return found;
}

// 0x80032D34: nearest of count hits (records of 0x18 and 0x30 bytes): index, position and normal
inline float SqDist(Vec3* a, Vec3* b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    float xx = dx * dx;
    float yy = dy * dy;
    float zz = dz * dz;
    return zz + (xx + yy);
}

extern "C" int fn_80032D34(Vec3* org, void* b, Rec18* p18, Mtx34* p30, int count, int* outIndex, Vec3* outPos,
                           Vec3* outNormal) {
    Vec3 pos;
    Vec3 nrm;
    float t;
    float best = 2147483648.0f;
    int i;
    int found = 0;
    for (i = 0; i < count; i++) {
        if (fn_800331F8(org, (Vec3*)b, (CollBox*)&p18[i], (PlaceF*)&p30[i], &pos, &nrm, &t)) {
            float d = SqDist(&pos, org);
            if (d < best) {
                *outIndex = i;
                best = d;
                found = 1;
                *outPos = pos;
                *outNormal = nrm;
            }
        }
    }
    return found;
}

// Half size and centre of a box {min, max}; used for both boxes of fn_80032FD4.
inline void BoxHalfCenter(Vec3* half, Vec3* center, const CollBox* box) {
    half->x = 0.5f * (box->max.x - box->min.x);
    half->y = 0.5f * (box->max.y - box->min.y);
    half->z = 0.5f * (box->max.z - box->min.z);
    center->x = box->max.x - half->x;
    center->y = box->max.y - half->y;
    center->z = box->max.z - half->z;
}

extern "C" {
int fn_80033AE0(Vec3* halfA, Vec3* centerA, Vec3* axesA, Vec3* halfB, Vec3* centerB, Vec3* axesB);
int fn_80034134(Vec3* seg, Vec3* box, Vec3* pos, Vec3* nrm, float* t);
}

// Adds the square of how far v lies outside [lo, hi] (retail repeats this block for x, y and z).
static inline void AxisDistSq(float* sum, float v, float lo, float hi) {
    if (v < lo) {
        *sum += (v - lo) * (v - lo);
    } else if (v > hi) {
        *sum += (v - hi) * (v - hi);
    }
}

// 0x80032E54: does a sphere touch a box? With a placement, the centre is first taken into the box's frame.
extern "C" int fn_80032E54(CollBox* box, PlaceF* place, float radius, Vec3* center) {
    float distSq = 0.0f;
    float radiusSq = radius * radius;
    Vec3 local;
    Vec3 p;

    if (place != 0) {
        local.x = center->x - place->pos.x;
        local.y = center->y - place->pos.y;
        local.z = center->z - place->pos.z;
        fn_800A0030(&local, place, &local);
    } else {
        VecCopy(&local, center);
    }
    VecCopy(&p, &local);
    AxisDistSq(&distSq, p.x, box->min.x, box->max.x);
    AxisDistSq(&distSq, p.y, box->min.y, box->max.y);
    AxisDistSq(&distSq, p.z, box->min.z, box->max.z);
    return distSq <= radiusSq;
}

// 0x80032FD4: do two placed boxes overlap? Builds centre, half size and axes of both.
extern "C" int fn_80032FD4(CollBox* boxA, PlaceF* placeA, CollBox* boxB, PlaceF* placeB) {
    Vec3 axesA[3];
    Vec3 axesB[3];
    Vec3 halfA;
    Vec3 halfB;
    Vec3 worldA;
    Vec3 worldB;
    Vec3 centerA;
    Vec3 centerB;

    VecCopy(&axesA[0], (Vec3*)&placeA->rot.m[0]);
    VecCopy(&axesB[0], (Vec3*)&placeB->rot.m[0]);
    VecCopy(&axesA[1], (Vec3*)&placeA->rot.m[1]);
    VecCopy(&axesB[1], (Vec3*)&placeB->rot.m[1]);
    VecCopy(&axesA[2], (Vec3*)&placeA->rot.m[2]);
    VecCopy(&axesB[2], (Vec3*)&placeB->rot.m[2]);
    BoxHalfCenter(&halfA, &centerA, boxA);
    fn_800A0100(placeA);
    fn_800A0094(&centerA, &centerA);
    worldA.x = placeA->pos.x + centerA.x;
    worldA.y = placeA->pos.y + centerA.y;
    worldA.z = placeA->pos.z + centerA.z;
    BoxHalfCenter(&halfB, &centerB, boxB);
    fn_800A0100(placeB);
    fn_800A0094(&centerB, &centerB);
    worldB.x = placeB->pos.x + centerB.x;
    worldB.y = placeB->pos.y + centerB.y;
    worldB.z = placeB->pos.z + centerB.z;
    return fn_80033AE0(&halfA, &worldA, axesA, &halfB, &worldB, axesB);
}

// 0x800331F8: segment start-end against one placed box (in its own frame). Returns 1 with the hit point and normal,
// -1 when start is inside the box, 0 for a miss or an empty segment.
extern "C" int fn_800331F8(Vec3* start, Vec3* end, CollBox* box, PlaceF* place, Vec3* pos, Vec3* nrm, float* t) {
    Vec3 seg[2];
    Vec3 localStart;
    Vec3 localEnd;
    int r;

    localStart.x = start->x - place->pos.x;
    localStart.y = start->y - place->pos.y;
    localStart.z = start->z - place->pos.z;
    localEnd.x = end->x - place->pos.x;
    localEnd.y = end->y - place->pos.y;
    localEnd.z = end->z - place->pos.z;
    if (start->x == end->x && start->y == end->y && start->z == end->z)
        return 0;
    lbl_80449068 = *place;
    fn_800A0094(&seg[0], &localStart);
    fn_800A0094(&seg[1], &localEnd);
    r = fn_80034134(seg, &box->min, pos, nrm, t);
    if (r == 1) {
        fn_800A0100(place);
        fn_800A0094(&localStart, pos);
        fn_800A0094(nrm, nrm);
        pos->x = localStart.x + place->pos.x;
        pos->y = localStart.y + place->pos.y;
        pos->z = localStart.z + place->pos.z;
        return 1;
    }
    if (r == -1) {
        VecCopy(pos, start);
        nrm->x = nrm->y = nrm->z = 0.0f;
        *t = 0.0f;
        return -1;
    }
    return 0;
}

// 0x800333E0: test a box against the node table with an identity matrix
extern "C" int fn_800333E0(int a, float* box, void* d) {
    Mtx34 m;
    LinkInfoInit(&m);
    if (lbl_804D42BC != 0)
        return fn_800337B8(a, box, &m, d);
    return 0;
}

extern "C" int fn_80033450(int a, float* box, void* c) {
    int r = 0;
    if (lbl_804D42BC != 0)
        r = fn_800337B8(a, box, (Mtx34*)c, 0);
    else if (lbl_804D42B0 != 0)
        r = fn_800334A4(a, box, c);
    return r;
}

// Primitive of the model lists at lbl_804D42B0 (vertex positions in a plain float array).
struct CollPrim {
    int tex;            // 0x00
    u8 pad04[4];
    int count;          // 0x08: vertex count
    u32 flags;          // 0x0C: bit 0: triangle list, else strip
    u8 pad10[4];
    Vec3* verts;        // 0x14
};

struct CollPrimList {
    CollPrim** prims;   // 0x00
    int count;          // 0x04
};

// The turf zone items and regions of Turf.cpp, as read here (same layout).
struct TurfItem {
    int tex;            // 0x00
    u8 pad04[4];
    int vtxCount;       // 0x08
    u32 flags;          // 0x0C
    u8 pad10[0x2C - 0x10];
    u8* offA;           // 0x2C: display list
    u8 pad30[4];
    Vec3* offB;         // 0x34: vertex positions
    u8 pad38[0x44 - 0x38];
};

struct TurfRegion {
    float bounds[6];    // 0x00
    s16* indices;       // 0x18
    s16 count;          // 0x1C
    s16 zone;           // 0x1E
};

// A 10-byte vertex of the display list; the first word is the position index.
struct TurfDlVertex {
    u16 pos;
    u8 rest[8];
};

// Hit list filled by fn_800337B8 when the caller wants more than a yes/no answer.
struct ItemHit {
    TurfItem* item;
    int first;
};

struct ItemHitList {
    int count;          // 0x00
    int max;            // 0x04
    ItemHit* hits;      // 0x08
};

extern "C" u32 fn_800102F8(int tex);
TurfItem* TurfRegionItems(TurfRegion* region);
extern "C" int fn_80034778(Vec3* center, Vec3* half, Vec3* tri);

inline int VecEqual(const Vec3* a, const Vec3* b) {
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

// 0x800334A4: does a box touch any solid triangle of the model list of region `index`?
extern "C" int fn_800334A4(int index, float* bounds, void* m) {
    CollBox* box = (CollBox*)bounds;
    PlaceF* place = (PlaceF*)m;
    if (index >= 0 && index < lbl_804D42B8) {
        Vec3 local[3];
        Vec3 tri[3];
        Vec3 center;
        Vec3 half;
        Vec3 tmp;
        Vec3 origin;
        CollPrimList* list;
        CollPrim** prim;
        int i;
        int n;

        list = &((CollPrimList*)lbl_804D42B0)[index];
        half.x = (box->max.x - box->min.x) * 0.5f;
        center.x = box->min.x + half.x;
        half.y = (box->max.y - box->min.y) * 0.5f;
        center.y = box->min.y + half.y;
        half.z = (box->max.z - box->min.z) * 0.5f;
        center.z = box->min.z + half.z;
        lbl_80449068 = *place;
        origin = place->pos;
        n = list->count;
        prim = list->prims;
        for (i = 0; i < n; i++) {
            CollPrim* p = *prim++;
            int step;
            int v;
            if (fn_800102F8(p->tex) & 0x1000)
                continue;
            step = 1;
            if (p->flags & 1)
                step = 3;
            for (v = 0; v < p->count - 2; v += step) {
                int k;
                VecSet(&tri[0], p->verts[v].x, p->verts[v].y, p->verts[v].z);
                VecSet(&tri[1], p->verts[v + 1].x, p->verts[v + 1].y, p->verts[v + 1].z);
                VecSet(&tri[2], p->verts[v + 2].x, p->verts[v + 2].y, p->verts[v + 2].z);
                if (VecEqual(&tri[0], &tri[1]) || VecEqual(&tri[1], &tri[2]) || VecEqual(&tri[2], &tri[0]))
                    continue;
                for (k = 0; k < 3; k++) {
                    tri[k].x -= origin.x;
                    tri[k].y -= origin.y;
                    tri[k].z -= origin.z;
                    fn_800A0094(&tmp, &tri[k]);
                    local[k].x = tmp.x;
                    local[k].y = tmp.y;
                    local[k].z = tmp.z;
                }
                if (fn_80034778(&center, &half, local))
                    return 1;
            }
        }
    }
    return 0;
}

// 0x800337B8: does a box touch a solid turf triangle of region `index`? With hits, collects every touching triangle.
extern "C" int fn_800337B8(int index, float* bounds, Mtx34* m, void* d) {
    CollBox* box = (CollBox*)bounds;
    PlaceF* place = (PlaceF*)m;
    ItemHitList* hits = (ItemHitList*)d;
    int found = 0;
    if (index >= 0 && index < lbl_804D42C0) {
        Vec3 local[3];
        Vec3 tri[3];
        Vec3 center;
        Vec3 half;
        Vec3 tmp;
        Vec3 origin;
        int idx[3];
        TurfRegion* region;
        TurfItem* items;
        s16* list;
        int count;
        int i;

        region = &((TurfRegion*)lbl_804D42BC)[index];
        half.x = 0.5f * (box->max.x - box->min.x);
        center.x = box->min.x + half.x;
        half.y = 0.5f * (box->max.y - box->min.y);
        center.y = box->min.y + half.y;
        half.z = 0.5f * (box->max.z - box->min.z);
        center.z = box->min.z + half.z;
        lbl_80449068 = *place;
        origin = place->pos;
        items = TurfRegionItems(region);
        list = region->indices;
        count = region->count;
        if (items == 0)
            return 0;
        for (i = 0; i < count; i++) {
            TurfItem* item = &items[list[i]];
            int step;
            int v;
            if (fn_800102F8(item->tex) & 0x1000)
                continue;
            step = 1;
            if (item->flags & 1)
                step = 3;
            for (v = 0; v < item->vtxCount - 2; v += step) {
                int k;
                TurfDlVertex* dl = (TurfDlVertex*)(item->offA + 0xC);
                idx[0] = dl[v].pos;
                idx[1] = dl[v + 1].pos;
                idx[2] = dl[v + 2].pos;
                if (idx[0] == idx[1] || idx[1] == idx[2] || idx[2] == idx[0])
                    continue;
                for (k = 0; k < 3; k++) {
                    tri[k].x = item->offB[idx[k]].x - origin.x;
                    tri[k].y = item->offB[idx[k]].y - origin.y;
                    tri[k].z = item->offB[idx[k]].z - origin.z;
                    fn_800A0094(&tmp, &tri[k]);
                    local[k].x = tmp.x;
                    local[k].y = tmp.y;
                    local[k].z = tmp.z;
                }
                if (fn_80034778(&center, &half, local)) {
                    found = 1;
                    if (hits == 0)
                        return 1;
                    if (hits->hits != 0 && hits->count < hits->max) {
                        hits->hits[hits->count].item = item;
                        hits->hits[hits->count].first = v;
                        hits->count++;
                    }
                }
            }
        }
    }
    return found;
}

// Absolute value by branch (the form retail expands in fn_80033AE0, not fabs).
inline float BranchAbs(float x) {
    if (x < 0.0f)
        x = -x;
    return x;
}

// 0x80033AE0: separating-axis test of two oriented boxes (half sizes, centres, rows of axes).
extern "C" int fn_80033AE0(Vec3* halfA, Vec3* centerA, Vec3* axesA, Vec3* halfB, Vec3* centerB, Vec3* axesB) {
    float rot[3][3];
    float ab[3][3];
    float dist[3];
    float dx = centerB->x - centerA->x;
    float dy = centerB->y - centerA->y;
    float dz = centerB->z - centerA->z;
    int i;

    dist[0] = dx * axesA[0].x + dy * axesA[0].y + dz * axesA[0].z;
    dist[1] = dx * axesA[1].x + dy * axesA[1].y + dz * axesA[1].z;
    dist[2] = dx * axesA[2].x + dy * axesA[2].y + dz * axesA[2].z;
    for (i = 0; i < 3; i++) {
        rot[i][0] = axesA[i].x * axesB[0].x + axesA[i].y * axesB[0].y + axesA[i].z * axesB[0].z;
        rot[i][1] = axesA[i].x * axesB[1].x + axesA[i].y * axesB[1].y + axesA[i].z * axesB[1].z;
        rot[i][2] = axesA[i].x * axesB[2].x + axesA[i].y * axesB[2].y + axesA[i].z * axesB[2].z;
    }
    for (i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++)
            ab[i][j] = BranchAbs(rot[i][j]);
    }
    if (BranchAbs(dist[0]) > halfA->x + (halfB->x * ab[0][0] + halfB->y * ab[0][1] + halfB->z * ab[0][2]))
        return 0;
    if (BranchAbs(dist[1]) > halfA->y + (halfB->x * ab[1][0] + halfB->y * ab[1][1] + halfB->z * ab[1][2]))
        return 0;
    if (BranchAbs(dist[2]) > halfA->z + (halfB->x * ab[2][0] + halfB->y * ab[2][1] + halfB->z * ab[2][2]))
        return 0;
    for (i = 0; i < 3; i++) {
        if (BranchAbs(dist[0] * rot[0][i] + dist[1] * rot[1][i] + dist[2] * rot[2][i]) >
            halfA->x * ab[0][i] + halfA->y * ab[1][i] + halfA->z * ab[2][i] + ((float*)halfB)[i])
            return 0;
    }
    if (BranchAbs(dist[2] * rot[1][0] - dist[1] * rot[2][0]) > halfA->y * ab[2][0] + halfA->z * ab[1][0] + (halfB->y * ab[0][2] + halfB->z * ab[0][1]))
        return 0;
    if (BranchAbs(dist[2] * rot[1][1] - dist[1] * rot[2][1]) > halfA->y * ab[2][1] + halfA->z * ab[1][1] + (halfB->x * ab[0][2] + halfB->z * ab[0][0]))
        return 0;
    if (BranchAbs(dist[2] * rot[1][2] - dist[1] * rot[2][2]) > halfA->y * ab[2][2] + halfA->z * ab[1][2] + (halfB->x * ab[0][1] + halfB->y * ab[0][0]))
        return 0;
    if (BranchAbs(dist[0] * rot[2][0] - dist[2] * rot[0][0]) > halfA->x * ab[2][0] + halfA->z * ab[0][0] + (halfB->y * ab[1][2] + halfB->z * ab[1][1]))
        return 0;
    if (BranchAbs(dist[0] * rot[2][1] - dist[2] * rot[0][1]) > halfA->x * ab[2][1] + halfA->z * ab[0][1] + (halfB->x * ab[1][2] + halfB->z * ab[1][0]))
        return 0;
    if (BranchAbs(dist[0] * rot[2][2] - dist[2] * rot[0][2]) > halfA->x * ab[2][2] + halfA->z * ab[0][2] + (halfB->x * ab[1][1] + halfB->y * ab[1][0]))
        return 0;
    if (BranchAbs(dist[1] * rot[0][0] - dist[0] * rot[1][0]) > halfA->x * ab[1][0] + halfA->y * ab[0][0] + (halfB->y * ab[2][2] + halfB->z * ab[2][1]))
        return 0;
    if (BranchAbs(dist[1] * rot[0][1] - dist[0] * rot[1][1]) > halfA->x * ab[1][1] + halfA->y * ab[0][1] + (halfB->x * ab[2][2] + halfB->z * ab[2][0]))
        return 0;
    if (BranchAbs(dist[1] * rot[0][2] - dist[0] * rot[1][2]) > halfA->x * ab[1][2] + halfA->y * ab[0][2] + (halfB->x * ab[2][1] + halfB->y * ab[2][0]))
        return 0;
    return 1;
}

// The six face normals of a box, in the order of the bits of the face mask below (.data of this unit).
extern "C" Vec3 lbl_80393DC0[6];
void ViewPlaneFromNormal(float* plane, const Vec3* normal, const Vec3* point);

inline bool PointInBox(const Vec3* p, const Vec3* box) {
    bool inside = false;
    if (p->x >= box[0].x && p->y >= box[0].y && p->z >= box[0].z && p->x <= box[1].x && p->y <= box[1].y &&
        p->z <= box[1].z)
        inside = true;
    return inside;
}

// Which side of the plane {n, d} a point is on: 0 near, 1 in front, 2 behind.
inline int PlaneSide(float d) {
    if (d > 0.0001f)
        return 1;
    if (d < -0.0001f)
        return 2;
    return 0;
}

// Where the segment from a to b crosses the plane; 0 when both ends are on one side.
inline int SegmentPlane(const float* plane, const Vec3* a, const Vec3* b, Vec3* point, float* t) {
    float da = plane[0] * a->x + plane[1] * a->y + plane[2] * a->z;
    int sa = PlaneSide(da + plane[3]);
    float db = plane[0] * b->x + plane[1] * b->y + plane[2] * b->z;
    int sb = PlaneSide(db + plane[3]);
    if (sa == sb)
        return 0;
    if (da != db)
        *t = (-plane[3] - da) / (db - da);
    else
        *t = 0.0f;
    float x = (b->x - a->x) * *t;
    float y = (b->y - a->y) * *t;
    float z = (b->z - a->z) * *t;
    point->x = a->x + x;
    point->y = a->y + y;
    point->z = a->z + z;
    return 1;
}

// Is the point on the box face set, ignoring the faces in the mask?
inline bool PointOnBox(const Vec3* p, const Vec3* box, int mask) {
    bool on = false;
    if ((!(mask & 0x4) || p->x >= box[0].x) && (!(mask & 0x10) || p->y >= box[0].y) &&
        (!(mask & 0x1) || p->z >= box[0].z) && (!(mask & 0x8) || p->x <= box[1].x) &&
        (!(mask & 0x20) || p->y <= box[1].y) && (!(mask & 0x2) || p->z <= box[1].z))
        on = true;
    return on;
}

// 0x80034134: segment seg[0]-seg[1] against the box {min, max}. -1: both ends inside; 1: it enters or leaves through
// a face (point, face normal and fraction); 0: no face is crossed.
extern "C" int fn_80034134(Vec3* seg, Vec3* box, Vec3* pos, Vec3* nrm, float* t) {
    float best = 1.0f;
    int face = -1;
    bool in0 = PointInBox(&seg[0], box);
    bool in1 = PointInBox(&seg[1], box);
    float dx, dy, dz;
    int mask;
    int i;

    if (in0 && in1)
        return -1;
    dz = seg[1].z - seg[0].z;
    dx = seg[1].x - seg[0].x;
    dy = seg[1].y - seg[0].y;
    mask = 0;
    if (dz < 0.0f)
        mask |= 0x1;
    else if (dz > 0.0f)
        mask |= 0x2;
    if (dx < 0.0f)
        mask |= 0x4;
    else if (dx > 0.0f)
        mask |= 0x8;
    if (dy < 0.0f)
        mask |= 0x10;
    else if (dy > 0.0f)
        mask |= 0x20;
    if (!in0)
        mask = ~mask & 0x3F;
    for (i = 0; i < 6; i++) {
        int bit = 1 << i;
        if (mask & bit) {
            float plane[4];
            Vec3 point;
            float u;
            ViewPlaneFromNormal(plane, &lbl_80393DC0[i], (bit & 0x15) ? &box[0] : &box[1]);
            if (SegmentPlane(plane, &seg[0], &seg[1], &point, &u) && u <= best && PointOnBox(&point, box, ~(1 << i))) {
                VecCopy(pos, &point);
                best = u;
                face = i;
            }
        }
    }
    if (face != -1) {
        *t = best;
        VecCopy(nrm, &lbl_80393DC0[face]);
        return 1;
    }
    return 0;
}

// Smallest and largest of three values.
inline void MinMax3(float a, float b, float c, float* min, float* max) {
    *min = *max = a;
    if (b < *min)
        *min = b;
    if (b > *max)
        *max = b;
    if (c < *min)
        *min = c;
    if (c > *max)
        *max = c;
}

// Does the box (half size on the two other axes: rad = fa * ha + fb * hb) miss the interval [p, q]?
inline int AxisSeparated(float p, float q, float fa, float ha, float fb, float hb) {
    float min, max, rad;
    if (p < q) {
        min = p;
        max = q;
    } else {
        min = q;
        max = p;
    }
    rad = fa * ha + fb * hb;
    if (min > rad || max < -rad)
        return 1;
    return 0;
}

// Does the plane {normal, d} cross the box of half size half around the origin?
inline int PlaneBoxOverlap(const Vec3* normal, float d, const Vec3* half) {
    float vmin[3];
    float vmax[3];
    if (normal->x > 0.0f) {
        vmin[0] = -half->x;
        vmax[0] = half->x;
    } else {
        vmin[0] = half->x;
        vmax[0] = -half->x;
    }
    if (normal->y > 0.0f) {
        vmin[1] = -half->y;
        vmax[1] = half->y;
    } else {
        vmin[1] = half->y;
        vmax[1] = -half->y;
    }
    if (normal->z > 0.0f) {
        vmin[2] = -half->z;
        vmax[2] = half->z;
    } else {
        vmin[2] = half->z;
        vmax[2] = -half->z;
    }
    if (normal->x * vmin[0] + normal->y * vmin[1] + normal->z * vmin[2] + d > 0.0f)
        return 0;
    if (normal->x * vmax[0] + normal->y * vmax[1] + normal->z * vmax[2] + d > 0.0f)
        return 1;
    return 0;
}

// 0x800345BC: segment or ray org + t * dir against the triangle tri[0..2] (both faces): t and the barycentric (u, v).
extern "C" int fn_800345BC(Vec3** tri, Vec3* org, Vec3* dir, float* t, float* u, float* v) {
    Vec3* v0 = tri[0];
    Vec3* v1 = tri[1];
    Vec3* v2 = tri[2];
    float e2x = v2->x - v0->x;
    float e2y = v2->y - v0->y;
    float e2z = v2->z - v0->z;
    float e1x = v1->x - v0->x;
    float e1y = v1->y - v0->y;
    float e1z = v1->z - v0->z;
    float px = dir->z * e2y - dir->y * e2z;
    float py = dir->x * e2z - dir->z * e2x;
    float pz = dir->y * e2x - dir->x * e2y;
    float det = e1x * px + e1y * py + e1z * pz;
    float inv;
    float tx, ty, tz;
    float qx, qy, qz;

    if (det > -0.0001f && det < 0.0001f)
        return 0;
    inv = 1.0f / det;
    tx = org->x - v0->x;
    ty = org->y - v0->y;
    tz = org->z - v0->z;
    *u = inv * (tx * px + ty * py + tz * pz);
    if (*u < 0.0f || *u > 1.0f)
        return 0;
    qx = e1y * tz - e1z * ty;
    qy = e1z * tx - e1x * tz;
    qz = e1x * ty - e1y * tx;
    *v = inv * (dir->x * qx + dir->y * qy + dir->z * qz);
    if (*v < 0.0f || *u + *v > 1.0f)
        return 0;
    *t = inv * (e2x * qx + e2y * qy + e2z * qz);
    return 1;
}

// 0x80034778: does the triangle tri[3] overlap the box {center, half}? Separating-axis test after Akenine-Moller.
extern "C" int fn_80034778(Vec3* center, Vec3* half, Vec3* tri) {
    Vec3 normal;
    float v0x = tri[0].x - center->x;
    float v1x = tri[1].x - center->x;
    float v2x = tri[2].x - center->x;
    float v0y = tri[0].y - center->y;
    float v0z = tri[0].z - center->z;
    float v1y = tri[1].y - center->y;
    float v1z = tri[1].z - center->z;
    float v2y = tri[2].y - center->y;
    float v2z = tri[2].z - center->z;
    float min, max;
    float e0x, e0y, e0z;
    float e1x, e1y, e1z;
    float e2x, e2y, e2z;
    float fex, fey, fez;

    MinMax3(v0x, v1x, v2x, &min, &max);
    if (min > half->x || max < -half->x)
        return 0;
    MinMax3(v0y, v1y, v2y, &min, &max);
    if (min > half->y || max < -half->y)
        return 0;
    MinMax3(v0z, v1z, v2z, &min, &max);
    if (min > half->z || max < -half->z)
        return 0;

    e0x = v1x - v0x;
    e1z = v2z - v1z;
    e0z = v1z - v0z;
    e1y = v2y - v1y;
    e1x = v2x - v1x;
    e0y = v1y - v0y;
    normal.x = e0y * e1z - e0z * e1y;
    normal.y = e0z * e1x - e0x * e1z;
    normal.z = e0x * e1y - e0y * e1x;
    if (!PlaneBoxOverlap(&normal, -(normal.x * v0x + normal.y * v0y + normal.z * v0z), half))
        return 0;

    fex = __fabsf(e0x);
    fey = __fabsf(e0y);
    fez = __fabsf(e0z);
    e2x = v0x - v2x;
    e2y = v0y - v2y;
    e2z = v0z - v2z;
    if (AxisSeparated(e0z * v0y - e0y * v0z, e0z * v2y - e0y * v2z, fez, half->y, fey, half->z))
        return 0;
    if (AxisSeparated(-e0z * v0x + e0x * v0z, -e0z * v2x + e0x * v2z, fez, half->x, fex, half->z))
        return 0;
    if (AxisSeparated(e0y * v2x - e0x * v2y, e0y * v1x - e0x * v1y, fey, half->x, fex, half->y))
        return 0;

    fex = __fabsf(e1x);
    fey = __fabsf(e1y);
    fez = __fabsf(e1z);
    if (AxisSeparated(e1z * v0y - e1y * v0z, e1z * v2y - e1y * v2z, fez, half->y, fey, half->z))
        return 0;
    if (AxisSeparated(-e1z * v0x + e1x * v0z, -e1z * v2x + e1x * v2z, fez, half->x, fex, half->z))
        return 0;
    if (AxisSeparated(e1y * v0x - e1x * v0y, e1y * v1x - e1x * v1y, fey, half->x, fex, half->y))
        return 0;

    fex = __fabsf(e2x);
    fey = __fabsf(e2y);
    fez = __fabsf(e2z);
    if (AxisSeparated(e2z * v0y - e2y * v0z, e2z * v1y - e2y * v1z, fez, half->y, fey, half->z))
        return 0;
    if (AxisSeparated(-e2z * v0x + e2x * v0z, -e2z * v1x + e2x * v1z, fez, half->x, fex, half->z))
        return 0;
    if (AxisSeparated(e2y * v2x - e2x * v2y, e2y * v1x - e2x * v1y, fey, half->x, fex, half->y))
        return 0;
    return 1;
}

// 0x80034E30: collect the triangles of a slot's mesh inside a box; returns their number (0 if over 256)
extern "C" int fn_80034E30(int index, float* box, int mask) {
    CollMesh* m;
    CollTri* tris;
    Vec3* verts;
    CollTri* root;
    StreamSlot* s;
    if (lbl_804D42E4 == 0 || index < 0 || index >= lbl_804D42E0[1])
        return 0;
    s = &lbl_804D42E4[index];
    lbl_804D42F8 = s;
    if (s->count0 == 0 || s->linkCount == 0)
        return 0;
    if (s->buffer == 0)
        return 1;
    m = &lbl_803DEA34;
    lbl_804D42F0 = verts = (Vec3*)s->data28;
    lbl_804D42F4 = tris = (CollTri*)s->data2C;
    root = &tris[s->count4];
    lbl_804D42FC = 0;
    m->center.x = 0.5f * (box[0] + box[3]);
    m->center.y = 0.5f * (box[1] + box[4]);
    m->center.z = 0.5f * (box[2] + box[5]);
    m->half.x = 0.5f * (box[3] - box[0]);
    m->half.y = 0.5f * (box[4] - box[1]);
    m->half.z = 0.5f * (box[5] - box[2]);
    m->mask = mask;
    m->tris = tris;
    m->verts = verts;
    fn_80034F74(root);
    return lbl_804D42FC < 0x100 ? lbl_804D42FC : 0;
}

inline float MinF(float a, float b) {
    return a < b ? a : b;
}

inline float MaxF(float a, float b) {
    return a > b ? a : b;
}

// Does the box {center, half} overlap the query box of the collision mesh?
inline int QueryOverlaps(float cx, float cy, float cz, float hx, float hy, float hz) {
    if (__fabsf(cx - lbl_803DEA34.center.x) > hx + lbl_803DEA34.half.x)
        return 0;
    if (__fabsf(cy - lbl_803DEA34.center.y) > hy + lbl_803DEA34.half.y)
        return 0;
    if (__fabsf(cz - lbl_803DEA34.center.z) > hz + lbl_803DEA34.half.z)
        return 0;
    return 1;
}

extern "C" void fn_8003511C(int tri);

// 0x80034F74: walk the box tree of the current slot, adding the triangles of the nodes that overlap the query box.
// A child word is a triangle index (bit 0 set, index above it) or a node pointer.
// retail calls this out of line (itself, with no expanded recursion)
#pragma auto_inline off
extern "C" void fn_80034F74(void* node) {
    StreamLink* link = (StreamLink*)node;
    StreamSlot* s = lbl_804D42F8;

    if (QueryOverlaps(link->pos[0] * s->posScale.x, link->pos[1] * s->posScale.y, link->pos[2] * s->posScale.z,
                      link->size[0] * s->sizeScale.x, link->size[1] * s->sizeScale.y,
                      link->size[2] * s->sizeScale.z)) {
        if (link->a & 1) {
            fn_8003511C((u32)link->a >> 1);
        } else {
            fn_80034F74((void*)(link->a & ~1));
        }
        if (link->b & 1) {
            fn_8003511C((u32)link->b >> 1);
        } else {
            fn_80034F74((void*)(link->b & ~1));
        }
    }
}
#pragma auto_inline on

// 0x8003511C: add a triangle to the query list when its bounds overlap the query box (surface bit 12: never).
extern "C" void fn_8003511C(int tri) {
    int n = lbl_804D42FC;
    CollTri* c;
    Vec3* a;
    Vec3* b;
    Vec3* d;
    float minX, minY, minZ;
    float maxX, maxY, maxZ;

    if (n >= 0x100)
        return;
    c = &lbl_803DEA34.tris[tri];
    if (c->surface & 0x1000)
        return;
    a = &lbl_803DEA34.verts[c->v[0]];
    b = &lbl_803DEA34.verts[c->v[1]];
    d = &lbl_803DEA34.verts[c->v[2]];
    minX = MinF(a->x, b->x);
    minY = MinF(a->y, b->y);
    minZ = MinF(a->z, b->z);
    maxX = MaxF(a->x, b->x);
    maxY = MaxF(a->y, b->y);
    maxZ = MaxF(a->z, b->z);
    minX = MinF(minX, d->x);
    minY = MinF(minY, d->y);
    minZ = MinF(minZ, d->z);
    maxX = MaxF(maxX, d->x);
    maxY = MaxF(maxY, d->y);
    maxZ = MaxF(maxZ, d->z);
    float cx = 0.5f * (minX + maxX);
    float cy = 0.5f * (minY + maxY);
    float cz = 0.5f * (minZ + maxZ);
    float hx = 0.5f * (maxX - minX);
    float hy = 0.5f * (maxY - minY);
    float hz = 0.5f * (maxZ - minZ);
    if (QueryOverlaps(cx, cy, cz, hx, hy, hz)) {
        lbl_803DE634[n] = tri;
        lbl_804D42FC++;
    }
}

// 0x80035330: the three corners (and optionally the surface value) of a collision triangle
extern "C" int fn_80035330(int index, Vec3* out, int* surface) {
    CollTri* t;
    Vec3* verts;
    Vec3* a;
    Vec3* b;
    Vec3* c;
    if (index < 0 || index >= lbl_804D42FC)
        return 0;
    t = &lbl_803DEA34.tris[lbl_803DE634[index]];
    verts = lbl_803DEA34.verts;
    a = &verts[t->v[0]];
    b = &verts[t->v[1]];
    c = &verts[t->v[2]];
    VecSet(&out[0], a->x, a->y, a->z);
    VecSet(&out[1], b->x, b->y, b->z);
    VecSet(&out[2], c->x, c->y, c->z);
    if (surface != 0)
        *surface = t->surface;
    return 1;
}

// Unit normal of a triangle. Retail repeats this block in fn_800353F8 and fn_800362E0.
inline void TriNormal(Vec3* out, const Vec3* a, const Vec3* b, const Vec3* c) {
    float e1x = b->x - a->x;
    float e1y = b->y - a->y;
    float e1z = b->z - a->z;
    float e2x = c->x - a->x;
    float e2y = c->y - a->y;
    float e2z = c->z - a->z;
    out->x = e1y * e2z - e1z * e2y;
    out->y = e1z * e2x - e1x * e2z;
    out->z = e1x * e2y - e1y * e2x;
    VecNormalize(out, out);
}

// Vertex shades interpolated at (u, v) of a triangle. Retail repeats this block in fn_800353F8 and fn_800362E0.
inline u8 TriShade(u8 s0, u8 s1, u8 s2, float u, float v) {
    float s = s0 * (1.0f - u - v) + s1 * u + s2 * v;
    return s < 0.0f ? 0.0f : s > 255.0f ? 255.0f : s;
}

extern "C" int fn_80036A04(Vec3* org, Vec3* dir, Vec3* a, Vec3* b, Vec3* c, float* t, float* u, float* v);

// 0x800353F8: segment start-end against the cached triangle of a caller. Returns 1 with the hit point, normal,
// surface and shade; a miss drops the cache.
extern "C" int fn_800353F8(TriCache* cache, Vec3* start, Vec3* end, Vec3* outPoint, Vec3* outNormal,
                           int* outSurface, u8* outShade) {
    Vec3 dir;
    float len;
    float t;
    float u;
    float v;

    if (cache->valid == 0)
        return 0;
    VecDiff(&dir, end, start);
    len = VecNormalizeLen0(&dir, &dir);
    if (!fn_80036A04(start, &dir, &cache->v[0], &cache->v[1], &cache->v[2], &t, &u, &v)) {
        cache->valid = 0;
        return 0;
    }
    if (t < 0.0f || t > len) {
        cache->valid = 0;
        return 0;
    }
    if (outSurface != 0)
        *outSurface = cache->surface;
    if (outNormal != 0)
        TriNormal(outNormal, &cache->v[0], &cache->v[1], &cache->v[2]);
    if (outPoint != 0) {
        outPoint->x = dir.x * t;
        outPoint->y = dir.y * t;
        outPoint->z = dir.z * t;
        VecAdd(outPoint, start);
    }
    if (outShade != 0)
        *outShade = TriShade(cache->shade[0], cache->shade[1], cache->shade[2], u, v);
    return 1;
}

extern "C" void fn_80035A84(StreamLink* node);
extern "C" int fn_800362E0(Vec3* outPoint, Vec3* outNormal, int* outSurface, u8* outShade, TriCache* cache);

// 0x800357E0: segment start-end against the streamed mesh of slot `index`. surface is in/out: the surface bits to
// ignore on entry, the surface of the hit on return. A slot that is not loaded counts as a hit at start.
extern "C" int fn_800357E0(int index, Vec3* start, Vec3* end, Vec3* outPoint, Vec3* outNormal, int* surface,
                           u8* outShade, TriCache* cache) {
    StreamSlot* s;
    CollTri* tris;
    Vec3 delta;

    if (lbl_804D42E0 == 0 || index < 0 || index >= lbl_804D42E0[1])
        return 0;
    s = &lbl_804D42E4[index];
    lbl_804D42F8 = s;
    if (s->count0 == 0 || s->linkCount == 0)
        return 0;
    if (s->buffer == 0) {
        VecCopy(outPoint, start);
        outNormal->x = 0.0f;
        outNormal->y = 1.0f;
        outNormal->z = 0.0f;
        *surface = 0x1000000;
        return 1;
    }
    lbl_804D42F0 = (Vec3*)s->data28;
    lbl_804D42F4 = tris = (CollTri*)s->data2C;
    VecCopy(&lbl_803DE5D8.origin, start);
    VecDiff(&delta, end, start);
    lbl_803DE5D8.len = VecNormalizeLen0(&lbl_803DE5D8.dir, &delta);
    lbl_803DE5D8.mask = 0x1000;
    if (surface != 0)
        lbl_803DE5D8.mask = *surface | 0x1000;
    delta.x *= 0.5f;
    delta.y *= 0.5f;
    delta.z *= 0.5f;
    lbl_803DE5D8.tri = -1;
    lbl_803DE5D8.t = lbl_803DE5D8.len;
    VecCopy(&lbl_803DE5D8.half, &delta);
    lbl_803DE5D8.absHalf.x = __fabsf(delta.x);
    lbl_803DE5D8.absHalf.y = __fabsf(delta.y);
    lbl_803DE5D8.absHalf.z = __fabsf(delta.z);
    lbl_803DE5D8.mid.x = start->x + delta.x;
    lbl_803DE5D8.mid.y = start->y + delta.y;
    lbl_803DE5D8.mid.z = start->z + delta.z;
    fn_80035A84((StreamLink*)(tris + s->count4));
    return fn_800362E0(outPoint, outNormal, surface, outShade, cache);
}

// 0x80036200: test the current ray against one triangle of the mesh at lbl_804D42F4. Retail expands it in the
// first levels of the walk of fn_80035A84 and calls it from the deepest one.
extern "C" inline int fn_80036200(int tri) {
    CollTri* c = &lbl_804D42F4[tri];
    float t;
    float u;
    float v;
    if (c->surface & lbl_803DE5D8.mask)
        return 0;
    if (fn_80036A04(&lbl_803DE5D8.origin, &lbl_803DE5D8.dir, &lbl_804D42F0[c->v[0]], &lbl_804D42F0[c->v[1]],
                    &lbl_804D42F0[c->v[2]], &t, &u, &v)) {
        fn_8003664C(tri, t, u, v);
    }
    return 1;
}

// 0x80035A84: walk the box tree with the current ray.
extern "C" void fn_80035A84(StreamLink* node) {
    if (fn_80036020(node->pos, node->size)) {
        int a = node->a;
        int b;
        if (a & 1)
            fn_80036200((u32)a >> 1);
        else
            fn_80035A84((StreamLink*)(a & ~1));
        b = node->b;
        if (b & 1)
            fn_80036200((u32)b >> 1);
        else
            fn_80035A84((StreamLink*)(b & ~1));
    }
}

// 0x80036020: does the current ray segment touch the box of a tree node? Separating-axis test (box faces, then the
// segment crossed with each axis).
extern "C" int fn_80036020(s16* pos, u16* size) {
    StreamSlot* s = lbl_804D42F8;
    float cx = pos[0] * s->posScale.x;
    float hx = size[0] * s->sizeScale.x;
    float cy = pos[1] * s->posScale.y;
    float hy = size[1] * s->sizeScale.y;
    float cz = pos[2] * s->posScale.z;
    float hz = size[2] * s->sizeScale.z;
    float dx, dy, dz;

    dx = lbl_803DE5D8.mid.x - cx;
    if (__fabsf(dx) > hx + lbl_803DE5D8.absHalf.x)
        return 0;
    dy = lbl_803DE5D8.mid.y - cy;
    if (__fabsf(dy) > hy + lbl_803DE5D8.absHalf.y)
        return 0;
    dz = lbl_803DE5D8.mid.z - cz;
    if (__fabsf(dz) > hz + lbl_803DE5D8.absHalf.z)
        return 0;
    if (__fabsf(lbl_803DE5D8.half.y * dz - lbl_803DE5D8.half.z * dy) >
        hy * lbl_803DE5D8.absHalf.z + hz * lbl_803DE5D8.absHalf.y)
        return 0;
    if (__fabsf(lbl_803DE5D8.half.z * dx - lbl_803DE5D8.half.x * dz) >
        hx * lbl_803DE5D8.absHalf.z + hz * lbl_803DE5D8.absHalf.x)
        return 0;
    return !(__fabsf(lbl_803DE5D8.half.x * dy - lbl_803DE5D8.half.y * dx) >
             hx * lbl_803DE5D8.absHalf.y + hy * lbl_803DE5D8.absHalf.x);
}

// 0x800362E0: results of the box tree walk (the fn_800357E0 outputs), and the hit triangle into the cache.
extern "C" int fn_800362E0(Vec3* outPoint, Vec3* outNormal, int* outSurface, u8* outShade, TriCache* cache) {
    CollTri* tri;
    Vec3* a;
    Vec3* b;
    Vec3* c;

    if (lbl_803DE5D8.tri == -1) {
        if (outShade != 0)
            *outShade = 0xFF;
        if (cache != 0)
            cache->valid = 0;
        return 0;
    }
    tri = &lbl_804D42F4[lbl_803DE5D8.tri];
    a = &lbl_804D42F0[tri->v[0]];
    b = &lbl_804D42F0[tri->v[1]];
    c = &lbl_804D42F0[tri->v[2]];
    if (outSurface != 0)
        *outSurface = tri->surface;
    if (outNormal != 0)
        TriNormal(outNormal, a, b, c);
    if (outPoint != 0) {
        outPoint->x = lbl_803DE5D8.dir.x * lbl_803DE5D8.t;
        outPoint->y = lbl_803DE5D8.dir.y * lbl_803DE5D8.t;
        outPoint->z = lbl_803DE5D8.dir.z * lbl_803DE5D8.t;
        VecAdd(outPoint, &lbl_803DE5D8.origin);
    }
    if (outShade != 0) {
        u8* shades = (u8*)lbl_804D42F8->buffer;
        *outShade = TriShade(shades[tri->v[0]], shades[tri->v[1]], shades[tri->v[2]], lbl_803DE5D8.u,
                             lbl_803DE5D8.v);
    }
    if (cache != 0) {
        VecCopy(&cache->v[0], a);
        VecCopy(&cache->v[1], b);
        VecCopy(&cache->v[2], c);
        cache->shade[0] = ((u8*)lbl_804D42F8->buffer)[tri->v[0]];
        cache->shade[1] = ((u8*)lbl_804D42F8->buffer)[tri->v[1]];
        cache->shade[2] = ((u8*)lbl_804D42F8->buffer)[tri->v[2]];
        cache->valid = 1;
        cache->surface = tri->surface;
    }
    return 1;
}


// 0x80036688: chunk loader for file type 0x2E: the stream slot table and the blocks resident in the file
extern "C" int fn_80036688(void* data, int size, void* ctx) {
    int* h = (size > 0) ? (int*)data : 0;
    int left;
    char* p;
    int bytes;
    int i;
    int n;
    lbl_804D42E0 = h;
    left = size - 0x10;
    p = (char*)data + 0x10;
    if (h[0] != 4)
        return 0;
    lbl_804D42DC = h[2];
    n = h[1];
    lbl_804D42E8 = n;
    bytes = n * (int)sizeof(StreamSlot);
    lbl_804D42E4 = (StreamSlot*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    if (h[2] & 1) {
        for (i = 0; i < lbl_804D42E8; i++) {
            lbl_804D42E4[i].buffer = 0;
            lbl_804D42E4[i].data28 = 0;
            lbl_804D42E4[i].data2C = 0;
        }
        lbl_804D42EC = 0;
        return 1;
    }
    lbl_804D42EC = (char*)(lbl_804D42E4 + n);
    for (i = 0; i < lbl_804D42E8; i++) {
        StreamSlot* s = &lbl_804D42E4[i];
        char* base;
        bytes = (s->count0 + 3) / 4 * 4;
        left -= bytes;
        p += bytes;
        bytes = s->count0 * 12;
        left -= bytes;
        p += bytes;
        bytes = s->count4 * 8;
        left -= bytes;
        p += bytes;
        bytes = s->linkCount * 0x14;
        base = Fits(left, bytes) ? p : 0;
        p += bytes;
        left -= bytes;
        LinksRelocate((StreamLink*)base, s->linkCount, (int)base);
    }
    for (i = 0; i < lbl_804D42E8; i++) {
        StreamSlot* s = &lbl_804D42E4[i];
        s->state = 4;
        s->buffer = lbl_804D42EC + (int)s->buffer;
        s->data28 = (char*)s->buffer + (s->count0 + 3) / 4 * 4;
        s->data2C = (char*)s->data28 + s->count0 * 12;
    }
    return 1;
}

// 0x800368CC: point a slot's tables into its loaded block and relocate the links
extern "C" void fn_800368CC(StreamSlot* s, char* p) {
    int left = s->size;
    int bytes = (s->count0 + 3) / 4 * 4;
    s->buffer = Fits(left, bytes) ? p : 0;
    left -= bytes;
    p += bytes;
    bytes = s->count0 * 12;
    s->data28 = Fits(left, bytes) ? p : 0;
    left -= bytes;
    p += bytes;
    bytes = s->count4 * 8;
    s->data2C = Fits(left, bytes) ? p : 0;
    left -= bytes;
    p += bytes;
    bytes = s->linkCount * 0x14;
    p = Fits(left, bytes) ? p : 0;
    LinksRelocate((StreamLink*)p, s->linkCount, (int)p);
}

// 0x80036A04: ray org + t * dir against the front face of the triangle (a, b, c): t and the barycentric (u, v).
extern "C" int fn_80036A04(Vec3* org, Vec3* dir, Vec3* a, Vec3* b, Vec3* c, float* t, float* u, float* v) {
    float e1x = b->x - a->x;
    float e1y = b->y - a->y;
    float e1z = b->z - a->z;
    float e2x = c->x - a->x;
    float e2y = c->y - a->y;
    float e2z = c->z - a->z;
    float px = dir->z * e2y - dir->y * e2z;
    float py = dir->x * e2z - dir->z * e2x;
    float pz = dir->y * e2x - dir->x * e2y;
    float det = e1x * px + e1y * py + e1z * pz;
    float inv, hu, hv;
    float sx, sy, sz;
    float qx, qy, qz;

    if (det > -1.1920929e-7f && det < 1.1920929e-7f)
        return 0;
    if ((e1y * e2z - e1z * e2y) * dir->x + (e1z * e2x - e1x * e2z) * dir->y + (e1x * e2y - e1y * e2x) * dir->z > 0.0f)
        return 0;
    inv = 1.0f / det;
    sx = org->x - a->x;
    sy = org->y - a->y;
    sz = org->z - a->z;
    hu = inv * (sx * px + sy * py + sz * pz);
    if (hu < 0.0f || hu > 1.0f)
        return 0;
    qx = sz * e1y - sy * e1z;
    qy = sx * e1z - sz * e1x;
    qz = sy * e1x - sx * e1y;
    hv = inv * (dir->x * qx + dir->y * qy + dir->z * qz);
    if (hv < 0.0f || hu + hv > 1.0f)
        return 0;
    *t = inv * (e2x * qx + e2y * qy + e2z * qz);
    *u = hu;
    *v = hv;
    return 1;
}

// TODO (not drafted yet, 0x1D4 bytes at 0x80036BF0)

// Narrow [t0, t1] by one slab; false when nothing is left.
inline int ClipTest(float denom, float numer, float* t0, float* t1) {
    if (denom > 0.0f) {
        if (numer > denom * *t1)
            return 0;
        if (numer > denom * *t0)
            *t0 = numer / denom;
        return 1;
    }
    if (denom < 0.0f) {
        if (numer > denom * *t0)
            return 0;
        if (numer > denom * *t1)
            *t1 = numer / denom;
        return 1;
    }
    return numer <= 0.0f;
}

extern "C" int fn_80036DC4(const Vec3* org, const Vec3* dir, const Vec3* half, float* t0, float* t1);

// 0x80036BF0: segment from-to against the box: the parameter and point where it crosses the box's surface.
// Returns what the clip returns; t and pos may be null.
extern "C" int fn_80036BF0(Vec3* from, Vec3* to, CollBox* box, float* t, Vec3* pos) {
    Vec3 dir;
    Vec3 org;
    Vec3 half;
    Vec3 center;
    float t0;
    float t1;
    int hit;

    VecSet(&half, 0.5f * (box->max.x - box->min.x), 0.5f * (box->max.y - box->min.y),
           0.5f * (box->max.z - box->min.z));
    VecSet(&center, 0.5f * (box->max.x + box->min.x), 0.5f * (box->max.y + box->min.y),
           0.5f * (box->max.z + box->min.z));
    VecDiff(&org, from, &center);
    VecDiff(&dir, to, from);
    t0 = 0.0f;
    t1 = 1.0f;
    hit = fn_80036DC4(&org, &dir, &half, &t0, &t1);
    if (hit != 0) {
        if (t0 > 0.0f) {
            if (t != 0)
                *t = t0;
            if (pos != 0) {
                pos->x = t0 * dir.x + from->x;
                pos->y = t0 * dir.y + from->y;
                pos->z = t0 * dir.z + from->z;
            }
        } else if (t1 < 1.0f) {
            if (t != 0)
                *t = t1;
            if (pos != 0) {
                pos->x = t1 * dir.x + from->x;
                pos->y = t1 * dir.y + from->y;
                pos->z = t1 * dir.z + from->z;
            }
        }
    }
    return hit;
}

// 0x80036DC4: clip the line org + t * dir, t in [t0, t1], against the box of half size `half` around the origin.
// True when the box cuts the interval.
extern "C" int fn_80036DC4(const Vec3* org, const Vec3* dir, const Vec3* half, float* t0, float* t1) {
    float save0 = *t0;
    float save1 = *t1;
    bool inside = ClipTest(dir->x, -org->x - half->x, t0, t1) && ClipTest(-dir->x, org->x - half->x, t0, t1) &&
                  ClipTest(dir->y, -org->y - half->y, t0, t1) && ClipTest(-dir->y, org->y - half->y, t0, t1) &&
                  ClipTest(dir->z, -org->z - half->z, t0, t1) && ClipTest(-dir->z, org->z - half->z, t0, t1);
    u8 cut = 0;
    if (inside && (*t0 != save0 || *t1 != save1))
        cut = 1;
    return cut;
}
