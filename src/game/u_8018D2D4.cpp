// u_8018D2D4.cpp: ghost shot / ghost projectile effects ("Ghost_apart", "Ghost_impact",
// "Ghost_fire", "Ghost_fire2"). A pool of 64 effect instances is updated every frame, spawned
// with two variants of an initialiser, and drawn as billboards/sprites.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

// Ring of trail vertices (0x24 bytes, see u_8013A3D4.cpp).
struct TrailBuffer {
    float* verts;       // 0x00
    int count;          // 0x04
    int end;            // 0x08
    int max;            // 0x0C
    u8 base[4];         // 0x10
    float step[4];      // 0x14
};

struct ShotTrail {
    TrailBuffer buf;    // 0x00
    Vec3 verts[40];     // 0x24
};

// Head of the homing target (the actor of the 0x400 reply).
struct ShotTarget {
    Mtx33 rot;          // 0x00
    IVec3 pos;          // 0x24
    u8 pad30[0x10];     // 0x30
    IVec3* bounds;      // 0x40
};

// Message 0x407: damage to the actor that was hit (0x5C bytes, as in u_801E241C).
struct GhostShotHitMsg {
    void* actor;        // 0x00
    int unk04;          // 0x04
    int from;           // 0x08
    float damage;       // 0x0C
    int unk10;          // 0x10
    int type;           // 0x14
    IVec3 pos;          // 0x18
    u8 pad24[0x38];     // 0x24
};

struct GhostShot {
    ShotTrail trailA;   // 0x000
    ShotTrail trailB;   // 0x204
    Vec3 v408;          // 0x408
    Vec3 v414;          // 0x414
    Vec3 v420;          // 0x420
    Vec3 v42c;          // 0x42c
    Vec3 v438;          // 0x438
    Vec3 v444;          // 0x444
    Vec3 v450;          // 0x450
    Vec3 v45c;          // 0x45c
    Vec3 v468;          // 0x468
    float f474;         // 0x474
    float f478;         // 0x478
    Vec4 c47c;          // 0x47c..0x48b
    Vec4 c48c;          // 0x48c..0x49b
    int i49c;           // 0x49c
    int state;          // 0x4a0
    int i4a4;           // 0x4a4
    float f4a8;         // 0x4a8
    float f4ac;         // 0x4ac
    float f4b0;         // 0x4b0
    float f4b4;         // 0x4b4
    int asset;          // 0x4b8
    int count;          // 0x4bc
    int i4c0;           // 0x4c0
    int i4c4;           // 0x4c4
    int i4c8;           // 0x4c8
    int i4cc;           // 0x4cc
    int i4d0;           // 0x4d0
    float f4d4;         // 0x4d4
    int i4d8;           // 0x4d8
};

static u32 sShotActive[3];              // 0x804958D0
static GhostShot* sShots[65];           // 0x804958DC

// helpers shared with the effect/draw code (addresses in comments)
void* ListAlloc(void** list, int size, u32* bits, int count);   // 0x80024834
void ListRemoveFree(void* p, void** list, u32* bits, int count); // 0x80024794
int AssetFind(u32 a, u32 b);                                    // 0x8007EB34
extern "C" int rand(void);                                      // 0x802F2CFC
extern "C" float fn_800A1394(float x);                                     // 0x800A1394
extern "C" float fn_800A1418(float x);                                     // 0x800A1418
extern "C" void* fn_8016F120(void* fx, IVec3* pos);                        // 0x8016F120
void* FxFind(const char* name);                                 // 0x80170834
void SplineHermiteEval(float t, Vec3* p0, Vec3* m0, Vec3* p1, Vec3* m1, Vec3* out); // 0x80100EB0
void Draw3DEnd(void);                                           // 0x8013A3D4
void DrawWorldQuadFlipped(float size, float angle, float* pos, u8 r, u8 g, u8 b, u8 a); // 0x8013A834
void Draw3DBegin(int tex, void* mtx);                           // 0x8013AC68
void DrawTrailRing(TrailBuffer* p, u8 r, u8 g, u8 b, u8 a);     // 0x8013B208
void DrawDisableTexOffsets(void);                               // 0x8013B5D4
void Draw3DBeginLine(int tex, void* mtx, float width);          // 0x8013B6F8
void TrailBufferPush(TrailBuffer* trail, float* pos);           // 0x8013C76C
void TrailBufferInit(TrailBuffer* p, float* verts, u32 max, u32 r, u32 g, u32 b, u32 a, u8 r2, u8 g2, u8 b2, u8 a2); // 0x8013C7D4

void DrawFlush(void);                                           // 0x8013C030
void DrawVertex(u8, u8, u8, u8, float, float, float, float);    // 0x8013C034
void DrawSetTexture(int tex);                                   // 0x8013C074
void DrawTexQuadUV(int tex, u8, u8, u8, u8, float, float, float, float, float, float, float, float); // 0x8013C0F4
void Draw2DEnd(void);                                           // 0x8013C6C4
void Draw2DBegin(void);                                         // 0x8013C6F0

extern "C" float fn_800E1020(Vec3* v);                                     // 0x800E1020
extern "C" void fn_800E1098(float f, void* a, void* b);                    // 0x800E1098
int ViewFrustumBoxTest(IVec3* bounds, void* mtx, IVec3* point); // 0x80015B64
extern "C" int SendMsg(int to, int msg, void* data);            // 0x800265D4
extern "C" void* fn_800C9414(void);                                        // 0x800C9414
int VarEventInt(int a, u32 ev);                                 // 0x800DEF3C
void HudDrawSlotMessages(int slot);                                      // 0x800FF294
extern "C" void fn_80190018(short v);                                      // 0x80190018
struct Actor;
Actor* GetPlayer(void);                                         // 0x80049948
int PlayerHud(Actor* a);                                        // 0x80049928

extern int lbl_804D512C;
extern short lbl_804D5122;
extern float gAspectScale;                                      // 0x804D2520

static float sGhostTimeScale = 1.5f;

int GhostShotSpawnBurst(float a, float b, float c, int d, Vec3* p5, Vec3* p6, Vec3* p7,
                        Vec3* p8, Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt);
int GhostShotSpawn(float a, float b, float c, int d, Vec3* p5, Vec3* p6, int state, Vec3* p8,
                   Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt);

// 0x8018D2D4
void GhostShotDrawAll(void) {
    int i;

    for (i = 0; i < 64; i++) {
        if (sShotActive[i / 32] & (1 << (i & 31))) {
            int col;

            Draw3DBeginLine(-4, 0, (float)sShots[i]->i4c0);
            if (sShots[i]->c47c.x == 0.0f) {
                col = 0xaa;
            } else {
                col = 0xff;
            }
            DrawTrailRing(&sShots[i]->trailA.buf, col, col, col, col);
            if (sShots[i]->i4d0 != 0) {
                DrawTrailRing(&sShots[i]->trailA.buf, col, col, col, col);
            }
            DrawDisableTexOffsets();
            Draw3DBeginLine(-4, 0, (float)sShots[i]->i4c4);
            DrawTrailRing(&sShots[i]->trailB.buf, col, col, col, col);
            DrawDisableTexOffsets();

            {
                GhostShot* o = sShots[i];
                Vec3 pos;
                float alpha;

                SplineHermiteEval(o->f4a8, &o->v408, &o->v414, &o->v420, &o->v438, &pos);
                if (o->count == 0) {
                    if (o->i4d0 != 0) {
                        alpha = 300.0f;
                    } else {
                        alpha = 112.5f;
                    }
                } else if (o->count <= 20) {
                    alpha = 112.5f + 375.0f * (float)o->count / 20.0f;
                } else {
                    alpha = 487.5f * ((40.0f - (float)o->count) / 40.0f);
                }

                Draw3DBegin(o->asset, 0);
                DrawWorldQuadFlipped(alpha, 0.0f, &pos.x,
                            (u8)(int)(o->c47c.x * (float)col),
                            (u8)(int)(o->c47c.y * (float)col),
                            (u8)(int)(o->c47c.z * (float)col),
                            (u8)(int)(o->c47c.w * (float)col));
                if (o->f478 > 0.0f) {
                    {
                        float t = o->f478 / o->f474;

                        DrawWorldQuadFlipped(121.875f, 0.0f, &o->v45c.x,
                                    (u8)(int)(255.0f * (o->c47c.x * t)),
                                    (u8)(int)(255.0f * (o->c47c.y * t)),
                                    (u8)(int)(255.0f * (o->c47c.z * t)),
                                    (u8)(int)((float)col * t));
                    }
                    {
                        float t = o->f478 / o->f474;

                        DrawWorldQuadFlipped(48.75f, 0.0f, &o->v45c.x,
                                    (u8)(int)(255.0f * (o->c47c.x * t)),
                                    (u8)(int)(255.0f * (o->c47c.y * t)),
                                    (u8)(int)(255.0f * (o->c47c.z * t)),
                                    (u8)(int)((float)col * t));
                    }
                }
                Draw3DEnd();
                Draw3DBegin(o->asset, 0);
                if (o->count > 0 && i % 3 == 0) {
                    { float h = alpha; h *= 0.5f; DrawWorldQuadFlipped(h, 0.0f, &pos.x, col, col, col, col / 2); }
                } else if (o->count == 0) {
                    { float h = alpha; h *= 0.5f; DrawWorldQuadFlipped(h, 0.0f, &pos.x, col, col, col, col); }
                }
                Draw3DEnd();
            }
        }
    }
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

static inline float RandUnit(void) {
    return (float)rand() / 32767.0f;
}

// The homing point is the target plus a random offset. Both helpers appear twice in GhostShotUpdateAll
// as identical blocks: once before the flight loop and once at the end of every step.
static inline void GhostShotAimAtActor(GhostShot* o, const Msg400* info) {
    const ShotTarget* target;
    float dx, dy, dz;

    if (o->i4d0 == 0) {
        dx = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        dy = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        dz = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        target = (ShotTarget*)info->actor;
        o->v420.x = (float)target->pos.x;
        o->v420.y = (float)target->pos.y;
        o->v420.z = (float)target->pos.z;
        o->v420.x += dx;
        o->v420.y += dy;
        o->v420.z += dz;
    } else {
        dx = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        dy = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        dz = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        target = (ShotTarget*)info->actor;
        o->v420.x = (float)target->pos.x;
        o->v420.y = (float)target->pos.y;
        o->v420.z = (float)target->pos.z;
        o->v420.x += dx;
        o->v420.y += dy;
        o->v420.z += dz;
    }
}

static inline void GhostShotAimAtPoint(GhostShot* o) {
    float dx, dy, dz;

    if (o->i4d0 == 0) {
        dx = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        dy = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        dz = 2.0f * o->f4b0 * RandUnit() - o->f4b0;
        o->v420.x = o->v42c.x + dx;
        o->v420.y = o->v42c.y + dy;
        o->v420.z = o->v42c.z + dz;
    } else {
        dx = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        dy = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        dz = 0.5f * o->f4b0 * RandUnit() - 0.25f * o->f4b0;
        o->v420.x = o->v42c.x + dx;
        o->v420.y = o->v42c.y + dy;
        o->v420.z = o->v42c.z + dz;
    }
}

// Lets a shot that has ended drift off in a random direction while its trails fade. The one-pass loop is in retail:
// the constants are loaded once in front of it and kept in saved registers, which straight code never does here.
static inline void GhostShotStartDrift(GhostShot* o) {
    for (int n = 0; n < 1; n++) {
        o->f478 = 750.0f + 750.0f * RandUnit();
        o->f474 = o->f478;
        o->v468.x = 2.0f * RandUnit() - 1.0f;
        o->v468.y = 2.0f * RandUnit() - 1.0f;
        o->v468.z = 2.0f * RandUnit() - 1.0f;
        fn_800E1098(1000.0f + 1000.0f * RandUnit(), &o->v468, &o->v468);
    }
}

// 0x8018D79C
int GhostShotUpdateAll(float dt) {
    float steps = 120.0f * dt;
    int i;

    for (i = 0; i < 64; i++) {
        if ((sShotActive[i / 32] & (1 << (i & 31))) && sShots[i]->f478 > 0.0f) {
            float t = dt / 1000.0f;
            GhostShot* o = sShots[i];
            float dx = o->v468.x * t;
            float dy = o->v468.y * t;
            float dz = o->v468.z * t;

            o->v45c.x += dx;
            o->v45c.y += dy;
            o->v45c.z += dz;
            sShots[i]->f478 -= dt;
        }
        if (sShotActive[i / 32] & (1 << (i & 31))) {
            GhostShot* o = sShots[i];
            float dist = o->f4ac * dt / 1000.0f;
            Msg400 info;
            IVec3 cell;
            Vec3 pos;
            Vec3 last;
            float radiusSq;
            int blocked;

            if (o->state == -1) {
                // The shot has ended: let the trails run out, then free it.
                int n;
                int j;

                SplineHermiteEval(o->f4a8, &o->v408, &o->v414, &o->v420, &o->v438, &pos);
                n = (int)(steps / 1000.0f);
                for (j = 0; j < n; j++) {
                    TrailBufferPush(&o->trailA.buf, &pos.x);
                    TrailBufferPush(&o->trailB.buf, &pos.x);
                    o->count++;
                }
                if (o->count >= 40) {
                    ListRemoveFree(o, (void**)sShots, sShotActive, 64);
                }
                continue;
            }
            if (o->state != -2) {
                if (SendMsg(o->state, 0x400, &info) == 0) {
                    ListRemoveFree(o, (void**)sShots, sShotActive, 64);
                    continue;
                }
                GhostShotAimAtActor(o, &info);
            } else {
                GhostShotAimAtPoint(o);
            }

            last.x = o->v450.x;
            pos.x = last.x;
            last.y = o->v450.y;
            pos.y = last.y;
            last.z = o->v450.z;
            pos.z = last.z;
            blocked = 0;
            radiusSq = o->f4d4 * o->f4d4;
            while (dist > 1.1920929e-7f && o->f4a8 < 1.0f && blocked == 0) {
                Vec3 delta;

                o->f4a8 += 1.0f / 52.0f;
                if (o->f4a8 > 1.0f) {
                    o->f4a8 = 1.0f;
                }
                SplineHermiteEval(o->f4a8, &o->v408, &o->v414, &o->v420, &o->v438, &pos);
                TrailBufferPush(&o->trailA.buf, &pos.x);
                TrailBufferPush(&o->trailB.buf, &pos.x);
                delta.x = pos.x - last.x;
                delta.y = pos.y - last.y;
                delta.z = pos.z - last.z;
                last.x = pos.x;
                last.y = pos.y;
                last.z = pos.z;
                dist -= fn_800E1020(&delta);
                if (o->state != -2) {
                    cell.x = (int)pos.x;
                    cell.y = (int)pos.y;
                    cell.z = (int)pos.z;
                    blocked = ViewFrustumBoxTest(((ShotTarget*)info.actor)->bounds, info.actor, &cell);
                } else {
                    blocked = 0;
                }
                if (o->i4d0 != 0) {
                    float dy = o->v420.y - pos.y;
                    float dx = o->v420.x - pos.x;
                    float dz = o->v420.z - pos.z;
                    float distSq = dx * dx + dy * dy + dz * dz;

                    if (distSq < radiusSq) {
                        // Close to the target: split into smaller shots.
                        float d = FastSqrt(distSq);
                        IVec3 fxPos;
                        int j;

                        for (j = 0; j < o->i4d8; j++) {
                            Vec3 dir;

                            dir.x = 2.0f * RandUnit() - 1.0f;
                            dir.y = 2.0f * RandUnit() - 1.0f;
                            dir.z = 2.0f * RandUnit() - 1.0f;
                            dir.z /= 2.5f;
                            fn_800E1098(3.5f * d * (0.25f + RandUnit()), &dir, &dir);
                            fn_800E1098(1.3f * d * (1.0f + RandUnit()), &o->v444, &o->v444);
                            if (o->state != -2) {
                                GhostShotSpawn(2.0f * d, 10.0f + 90.0f * d / 5000.0f, 0.0f, o->i49c, &pos,
                                               &dir, o->state, &o->v444, &o->c47c, &o->c48c, o->i4c8,
                                               o->i4cc, 0, 0, 0);
                            } else {
                                GhostShotSpawnBurst(2.0f * d, 10.0f + 90.0f * d / 5000.0f, 0.0f, o->i49c,
                                                    &pos, &dir, &o->v42c, &o->v444, &o->c47c, &o->c48c,
                                                    o->i4c8, o->i4cc, 0, 0, 0);
                            }
                        }
                        fxPos.x = (int)pos.x;
                        fxPos.y = (int)pos.y;
                        fxPos.z = (int)pos.z;
                        fn_8016F120(FxFind("Ghost_apart"), &fxPos);
                        ListRemoveFree(o, (void**)sShots, sShotActive, 64);
                        continue;
                    }
                }
                if (o->state != -2) {
                    GhostShotAimAtActor(o, &info);
                } else {
                    GhostShotAimAtPoint(o);
                }
            }

            o->v450 = pos;
            o->f4ac += o->f4ac * (sGhostTimeScale * dt / 1000.0f);
            if (o->f4a8 >= 1.0f) {
                IVec3 fxPos;

                fxPos.x = (int)pos.x;
                fxPos.y = (int)pos.y;
                fxPos.z = (int)pos.z;
                fn_8016F120(FxFind("Ghost_impact"), &fxPos);
                GhostShotStartDrift(o);
                o->v45c = pos;
                o->i4a4 = o->state;
                o->state = -1;
            } else if (blocked != 0 && o->f4a8 >= 0.3f) {
                IVec3 fxPos;

                if (o->state != -2 && o->i4c8 != 0x24A738) {
                    GhostShotHitMsg hit;

                    hit.unk04 = 0;
                    hit.from = o->i49c;
                    hit.pos = cell;
                    hit.type = o->i4c8;
                    hit.damage = (float)o->i4cc;
                    SendMsg(o->state, 0x407, &hit);
                }
                fxPos.x = (int)pos.x;
                fxPos.y = (int)pos.y;
                fxPos.z = (int)pos.z;
                fn_8016F120(FxFind("Ghost_impact"), &fxPos);
                o->i4a4 = o->state;
                o->state = -1;
                GhostShotStartDrift(o);
                o->v45c = pos;
            }
        }
    }
    return 1;
}

// 0x8018EAA0
int GhostShotFire(float a, float b, float c, int d, Vec3* p5, Vec3* p6, Vec3* p7, Vec3* p8,
                  Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt) {
    if (GhostShotSpawnBurst(a, b, c, d, p5, p6, p7, p8, p9, p10, k, l, m, n, opt)) {
        if (m == 0) {
            IVec3 pos;

            pos.x = (int)p5->x;
            pos.y = (int)p5->y;
            pos.z = (int)p5->z;
            fn_8016F120(FxFind("Ghost_fire"), &pos);
        } else {
            IVec3 pos2;

            pos2.x = (int)p5->x;
            pos2.y = (int)p5->y;
            pos2.z = (int)p5->z;
            fn_8016F120(FxFind("Ghost_fire2"), &pos2);
        }
        return 1;
    }
    return 0;
}

// 0x8018EBBC
int GhostShotFire2(float a, float b, float c, int d, Vec3* p5, Vec3* p6, int state, Vec3* p8,
                   Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt) {
    if (GhostShotSpawn(a, b, c, d, p5, p6, state, p8, p9, p10, k, l, m, n, opt)) {
        if (m == 0) {
            IVec3 pos;

            pos.x = (int)p5->x;
            pos.y = (int)p5->y;
            pos.z = (int)p5->z;
            fn_8016F120(FxFind("Ghost_fire"), &pos);
        } else {
            IVec3 pos2;

            pos2.x = (int)p5->x;
            pos2.y = (int)p5->y;
            pos2.z = (int)p5->z;
            fn_8016F120(FxFind("Ghost_fire2"), &pos2);
        }
        return 1;
    }
    return 0;
}

// 0x8018ECD8
int GhostShotSpawnBurst(float a, float b, float c, int d, Vec3* p5, Vec3* p6, Vec3* p7, Vec3* p8,
                        Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt) {
    GhostShot* o = (GhostShot*)ListAlloc((void**)sShots, 0x4dc, sShotActive, 64);

    if (o == 0) {
        return 0;
    }
    o->v408 = *p5;
    o->v414 = *p6;
    o->v438 = *p8;
    o->v42c = *p7;
    o->v450 = *p5;
    o->state = -2;
    o->f4ac = a;
    o->f4b0 = b;
    o->i49c = d;
    o->c47c = *p9;
    o->c48c = *p10;
    o->i4d0 = m;
    o->f4d4 = c;
    o->i4d8 = n;
    if (opt != 0) {
        o->v444 = *opt;
    }
    o->i4c8 = k;
    o->i4cc = l;
    o->f4a8 = 0.0f;
    o->count = 0;
    o->asset = AssetFind(0xf2e2beb8, 0x2184ad04);
    if (m == 0) {
        o->i4c0 = (int)((float)rand() / 32767.0f * 7.0f) + 13;
        o->i4c4 = (int)((float)rand() / 32767.0f * 4.0f) + 1;
    } else {
        o->i4c0 = (int)((float)rand() / 32767.0f * 5.0f) + 17;
        o->i4c4 = (int)((float)rand() / 32767.0f * 2.0f) + 3;
    }
    o->f478 = 0.0f;
    TrailBufferInit(&o->trailA.buf, &o->trailA.verts[0].x, 40,
                (int)(255.0f * p9->x), (int)(255.0f * p9->y),
                (int)(255.0f * p9->z), (int)(255.0f * p9->w),
                (u8)(255.0f * p10->x), (u8)(255.0f * p10->y),
                (u8)(255.0f * p10->z), (u8)(255.0f * p10->w));
    if (p9->x == 0.0f) {
        TrailBufferInit(&o->trailB.buf, &o->trailB.verts[0].x, 40, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0);
    } else {
        TrailBufferInit(&o->trailB.buf, &o->trailB.verts[0].x, 40, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0);
    }
    return 1;
}

// 0x8018F130
int GhostShotSpawn(float a, float b, float c, int d, Vec3* p5, Vec3* p6, int state, Vec3* p8,
                   Vec4* p9, Vec4* p10, int k, int l, int m, int n, Vec3* opt) {
    GhostShot* o = (GhostShot*)ListAlloc((void**)sShots, 0x4dc, sShotActive, 64);

    if (o == 0) {
        return 0;
    }
    o->v408 = *p5;
    o->v414 = *p6;
    o->v438 = *p8;
    o->v450 = *p5;
    o->state = state;
    o->f4ac = a;
    o->f4b0 = b;
    o->i49c = d;
    o->c47c = *p9;
    o->c48c = *p10;
    o->i4d0 = m;
    o->f4d4 = c;
    o->i4d8 = n;
    if (opt != 0) {
        o->v444 = *opt;
    }
    o->i4c8 = k;
    o->i4cc = l;
    o->f4a8 = 0.0f;
    o->count = 0;
    o->asset = AssetFind(0xf2e2beb8, 0x2184ad04);
    if (m == 0) {
        o->i4c0 = (int)((float)rand() / 32767.0f * 7.0f) + 13;
        o->i4c4 = (int)((float)rand() / 32767.0f * 4.0f) + 1;
    } else {
        o->i4c0 = (int)((float)rand() / 32767.0f * 5.0f) + 17;
        o->i4c4 = (int)((float)rand() / 32767.0f * 2.0f) + 3;
    }
    o->f478 = 0.0f;
    TrailBufferInit(&o->trailA.buf, &o->trailA.verts[0].x, 40,
                (int)(255.0f * p9->x), (int)(255.0f * p9->y),
                (int)(255.0f * p9->z), (int)(255.0f * p9->w),
                (u8)(255.0f * p10->x), (u8)(255.0f * p10->y),
                (u8)(255.0f * p10->z), (u8)(255.0f * p10->w));
    if (p9->x == 0.0f) {
        TrailBufferInit(&o->trailB.buf, &o->trailB.verts[0].x, 40, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0);
    } else {
        TrailBufferInit(&o->trailB.buf, &o->trailB.verts[0].x, 40, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0);
    }
    return 1;
}

// 0x8018F56C
void GhostShotDrawBeam(int tex, float t, float v0, float v1, float u0, float u1,
                       int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 al) {
    float fx = (float)x;
    float fy = (float)y;
    float fw = (float)w;
    float fh = (float)h;
    float ang = 360.0f - 360.0f * t;
    float sn = fn_800A1418(ang);
    float cs = fn_800A1394(ang);
    float hw = fw * 0.5f;
    float hh = fh * 0.5f;
    float oV1 = hh - (1.0f - v1) * fh;
    float oV0 = hh - (1.0f - v0) * fh;
    float oU0 = hw - (1.0f - u0) * fw;
    float nV1 = -oV1;
    float nU0 = -oU0;
    float oU1 = hw - (1.0f - u1) * fw;
    float tu0 = 1.0f - u0;
    float tv0 = 1.0f - v0;

    float x0 = fx;
    x0 += 1.33f * (nU0 * sn - oV0 * cs) / gAspectScale;
    float y0 = fy + nU0 * cs + oV0 * sn;
    float x1 = fx;
    x1 += 1.33f * (nU0 * sn - nV1 * cs) / gAspectScale;
    float x2 = fx;
    x2 += 1.33f * (oU1 * sn - nV1 * cs) / gAspectScale;

    Draw2DBegin();
    DrawSetTexture(tex);
    DrawVertex(r, g, b, al, x0, y0, tu0, tv0);
    DrawVertex(r, g, b, al, x1, fy + nU0 * cs + nV1 * sn, tu0, v1);
    DrawVertex(r, g, b, al, x2, fy + oU1 * cs + nV1 * sn, u1, v1);
    DrawVertex(r, g, b, al, fx + 1.33f * (oU1 * sn - oV0 * cs) / gAspectScale, fy + oU1 * cs + oV0 * sn, u1, tv0);
    DrawFlush();
    Draw2DEnd();
}

// 0x8018F880
void GhostShotDrawSprite(int tex, int x, int y, int w, int h,
                         u8 r, u8 g, u8 b, u8 a,
                         float u0, float v0, float u1, float v1) {
    float fx = (float)x;
    float fy = (float)y;
    float fw = (float)w;
    float fh = (float)h;
    float x0 = fx;
    float y0 = fy;
    float x1 = fx;
    float y1 = fy;
    x0 -= 1.33f * (fw / 2.0f - (1.0f - u1) * fw) / gAspectScale;
    y0 -= fh / 2.0f - (1.0f - v0) * fh;
    x1 += 1.33f * (fw / 2.0f - (1.0f - v1) * fw) / gAspectScale;
    y1 += fh / 2.0f - (1.0f - u0) * fh;

    Draw2DBegin();
    DrawTexQuadUV(tex, r, g, b, a, x0, y0, x1, y1, 1.0f - u1, 1.0f - u0, v1, v0);
    Draw2DEnd();
}

// 0x8018FA30 SoundPlay(unsigned long)
void SoundPlay(u32 id) {
    int v = 0;
    void* p = fn_800C9414();

    (void)id;
    if (p != 0) {
        v = *(int*)((char*)p + 0xc0);
    }
    lbl_804D512C = VarEventInt(v, 0xeaa273e0);
    if (lbl_804D512C == 0 || lbl_804D512C == -1) {
        lbl_804D512C = VarEventInt(v, 0x94001120);
    }
    lbl_804D5122 = VarEventInt(v, 0x7cce3f4d);
}

// 0x8018FAB4
int GhostShotExit(void) {
    fn_80190018(lbl_804D5122);
    HudDrawSlotMessages(PlayerHud(GetPlayer()));
    return 1;
}
