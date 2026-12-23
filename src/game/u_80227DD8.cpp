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
extern float lbl_8049F380[6];    // bounding box shared by all of them

void PlacementToMatrix(Mtx34* m, PlaceF* place);
void ActorGetMatrix(Mtx34* m, Actor* actor);
void ActorFn8002378C(Actor* actor, int a, int b, int c, int d, int e, int f);
int ActorSetOwnerLayer(Actor* actor, int layer);
void ActorUnlinkOwnerObjects(Actor* actor);
void* VAlloc(int size);
void VFree(void* p);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(int mode);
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
void fn_8016E1E4(float* bounds);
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

extern int lbl_804D541C;
extern int lbl_804D5420;
extern int lbl_804D5424;
extern int lbl_804D5428;

// TODO (not drafted yet, 0x800 bytes at 0x80227DD8)
// fn_80227DD8
//@@802285D8
extern "C" void fn_80227DD8(int a, int b, int c, int d, int e, float f, float x, float y, float z, int g);
extern "C" void fn_802285D8(int a, int b, int c, int d, int e, float f);
void fn_802285D8(int a, int b, int c, int d, int e, float f) {
    fn_80227DD8(a, b, c, d, e, f, 0.0f, 0.0f, 0.0f, -1);
}
//@@end
// TODO (not drafted yet, 0x80 bytes at 0x80228608)
// fn_80228608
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
    GfxSetCullMode(0);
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
// TODO (not drafted yet, 0xC0 bytes at 0x80228A0C)
// fn_80228A0C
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
    fn_8016E1E4(lbl_8049F380);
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
    actor = (Actor*)VAlloc(sizeof(Actor) + count * sizeof(Vec3) + count * sizeof(GXColor) + count * sizeof(Vec2f));
    if (actor == NULL) {
        return NULL;
    }
    actor->pos = (Vec3*)(actor + 1);
    actor->color = (GXColor*)(actor->pos + count);
    actor->uv = (Vec2f*)(actor->color + count);
    actor->count = count;
    actor->age = 0.0f;
    actor->fadeIn = 0.0f;
    actor->fadeOut = 0.0f;
    actor->life = 0.0f;
    actor->texture = -1;
    PlacementToMatrix(&mtx, place);
    ActorFn8002378C(actor, (slot & 0xFFFFFF) | 0x19000000, (int)&mtx, (int)fn_80228F14, (int)lbl_8049F380,
                    (int)lbl_8049F380, 0);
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
// TODO (not drafted yet, 0x47C bytes at 0x80228F64)
// fn_80228F64
//@@802293E0
extern "C" void fn_802293E0(Vec3* v);
void fn_802293E0(Vec3* v) {
    v->z = v->y = v->x = 0.0f;
}
//@@end
// TODO (not drafted yet, 0x444 bytes at 0x802293F4)
// fn_802293F4
// TODO (not drafted yet, 0x30C bytes at 0x80229838)
// fn_80229838
// TODO (not drafted yet, 0x610 bytes at 0x80229B44)
// fn_80229B44
//@@8022A154
extern "C" void fn_8022A154(Quat* q);
void fn_8022A154(Quat* q) {
    q->x = q->y = q->z = 0.0f;
    q->w = 1.0f;
}
//@@end
//@@8022A170
extern "C" void fn_8022A170(Vec2f* v);
void fn_8022A170(Vec2f* v) {
    v->y = v->x = 0.0f;
}
//@@end
