// u_802317E4.cpp: glass shatter effect (0x802317E4-0x80234784).
// Split from u_80231550 (2026-12-04). Evidence: it starts right after the holder-list file's BufferPtrArray
// template block (0x802316F4-0x802317E4) and ends with its own copy of that block (0x8023462C-0x80234784,
// vtables 0x803BDA34/0x803BDA54 for the shard-pool list 0x804D544C); its .sdata2 pool 0x804D9838-0x804D98D8
// is read only here, and the next code (0x80234784) repeats constants of its own (boundary_scan.py).
// Shot messages (ShotMsg), the shatter spawn (ShotFire), shard clipping/physics/drawing and the per-id
// message handler. Names are descriptive guesses; unmatched against retail so far.

#include "game/bufarray.h"
#include <dolphin/gx.h>

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;


struct Vec3 {
    float x, y, z;
};

struct Mtx34 {
    float m[12];
};

struct Actor {
    u8 pad00[0x38];
    int handle;             // 0x38
};

int ShardClip(char* shard, float* rect);

struct ShardBox {
    Vec3 min;               // 0x00
    Vec3 max;               // 0x0C
};

// One glass shard (0xEC bytes).
struct Shard {
    Mtx34 mtx;              // 0x00
    Vec3 verts[6];          // 0x30
    float uv[6][2];         // 0x78
    float quatFrom[4];      // 0xA8 landing turn: start, end and progress
    float quatTo[4];        // 0xB8
    float turn;             // 0xC8
    float age;              // 0xCC negative: still waiting
    float life;             // 0xD0
    u8 prim;                // 0xD4 GX primitive: 0x90 triangles, 0xA0 fan
    u8 numVerts;            // 0xD5 0: clipped away
    u8 ring;                // 0xD6
    u8 flags;               // 0xD7 1: still in the pane, 2: turning flat, 4: lies flat
    int id;                 // 0xD8 the same for the two pieces of a point
    int tex;                // 0xDC
    Vec3 vel;               // 0xE0
};

void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
extern "C" {
void* VAlloc(int size);
void VFree(void* p);
extern unsigned char __upper_map[256];
float fn_802A2080(void);
void fn_80026660(int msg, void* fn, int arg);
void fn_8021284C(int id);
void fn_8000F874(int tex);
void fn_8013A30C(int tex, Mtx34* mtx);
void fn_8013A2E8(void);
}
void GfxSetLightingEnable(int a, int* b);
int FxFind(const char* name);
int AssetFind(u32 a, u32 b);

// The live shard pools: vtables 0x803BDA34 (BufferArray<ShardPool*>) and 0x803BDA54 (BufferPtrArray<ShardPool>).
struct ShardPool;
typedef BufferPtrArray<ShardPool> ShardList;
extern ShardList* lbl_804D544C;  // gShardArray
extern int lbl_804D5448;          // gShardInit
extern float lbl_804D9848;        // gShardZero
extern const float lbl_804D9838;   // gShardOne
extern short lbl_804D349C;       // gGlassTexId
extern int lbl_804D3498;          // gGlassFxId
extern int lbl_804D4084;        // gGfxDisabled

inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    int i;
    if (s == 0) {
        return 0;
    }
    u32 h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h = h % 0xFFFFFFFF;
    return h;
}

// Functions called from other units under their placeholder names (names in comments).
void HazardDestroy(int hazard);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void BoneGetMatrix(Mtx34* m, void* bone);
void BoneSetMatrix(void* outQuat, Mtx34* m);
extern "C" void fn_80233848(void);
extern "C" void fn_80233928(void);
extern "C" void fn_80233A20(float dt);
extern "C" void fn_80233B60(void);
extern "C" void fn_80233C30(void);


// Message handler for a shot: answers the position query (0x400), hands out the shot's
// placement matrix (0x411/0x412) and takes a new one (0x413).
// A shot's placement: the first 0x30 bytes of the record.
struct ShotPos {
    int x, y, z;
};
struct ShotPlacement {
    int rot[9];
    ShotPos pos;
};

// Messages 0x411/0x412 and 0x413; retail repeats the null check of each inside ShotMsg.
static inline int ShotGetPlacement(const ShotPlacement* shot, ShotPlacement* out) {
    if (shot != NULL) {
        *out = *shot;
        return 1;
    }
    return 0;
}

static inline int ShotSetPlacement(ShotPlacement* shot, int* m) {
    if (shot != NULL) {
        ((int*)shot)[0x17] = ((ShotPlacement*)m[1])->pos.x - shot->pos.x;
        ((int*)shot)[0x18] = ((ShotPlacement*)m[1])->pos.y - shot->pos.y;
        ((int*)shot)[0x19] = ((ShotPlacement*)m[1])->pos.z - shot->pos.z;
        *shot = *(ShotPlacement*)m[1];
        return 1;
    }
    return 0;
}

int ShotMsg(int msg, int* m) {
    int* shot = (int*)m[0];
    if (shot == NULL) {
        return 0;
    }
    switch (msg) {
    case 0x400: {
        m[1] = shot[0xE];
        float scale = lbl_804D9838;
        m[3] = 1;
        ((float*)m)[4] = scale;
        ((float*)m)[5] = scale;
        m[6] = 0;
        m[7] = 0;
        return 1;
    }
    case 0x411:
    case 0x412:
        return ShotGetPlacement((ShotPlacement*)shot, (ShotPlacement*)&m[4]);
    case 0x413:
        return ShotSetPlacement((ShotPlacement*)shot, m);
    }
    return 0;
}

// One shatter: an actor (its first 0x4C bytes) and its pieces.
struct ShardPool {
    u8 pad00[0x38];
    int handle;             // 0x38
    u8 pad3C[0x4C - 0x3C];
    u32 flags;              // 0x4C 1: the pieces stay attached
    Vec3 pos;               // 0x50
    u8 pad5C[0x68 - 0x5C];
    int count;              // 0x68
    float life;             // 0x6C
    float step;             // 0x70 height of the floor
    int unk74;              // 0x74
    char shards[1];         // 0x78
};

// Settings of the shatter effect (names are guesses).
extern float lbl_804D34A0;          // speed scale (0.025)
extern float lbl_804D34A4;          // speed of the pieces at the centre (2.0)
extern float lbl_804D34A8;          // half angle of their cone in radians (60 degrees)
extern float lbl_804D34AC;          // radius of the first ring (30.0)
extern float lbl_804D34B0;          // growth of the radius per ring (1.5)
extern int lbl_804D34B4;            // number of rings (12)
extern float lbl_804D34B8;          // delay per ring (80.0)
extern int lbl_804D34BC;            // points per ring (7)
extern float lbl_804D34C0;          // random turn of a ring in degrees (30.0)
extern int lbl_804D34C4;            // layers of pieces at the centre (5)
extern int lbl_804D34C8;            // 1: use the glass texture
extern float lbl_8049F410[4][4];    // the four clip planes of the pane (normal, distance)

struct PlaceF;
struct ShardPool;
extern "C" {
extern int __float_nan[];
int fn_8003CC90(int a, int b, float* u0, float* v0, float* u1, float* v1);
u32 fn_80010000(void);
void fn_8016F120(int fx, int* pos);
void fn_80212814(u32 id, u32 owner, int a, int b, int c, int d);
int fn_800201E4(int a, Vec3* seg, u32 mask, int (*fn)(ShardPool*, float*), float* out);
double cos(double x);
double sin(double x);
float fn_800A1394(float x);         // sine of an angle in degrees
float fn_800A1418(float x);         // cosine of an angle in degrees
void fn_800A0168(void* out, void* m);
void fn_800A0030(float* out, void* m, float* v);
int fn_802A1D04(void);
int rand(void);
}
void ViewPlaneFromNormal(float* plane, const Vec3* n, const Vec3* p);                    // 0x8001734C
int HazardCreateSpline(Actor* actor, int id, Vec3* pos, int hash, float a, float b, float c, float d, float e,
                       float f, float g);                                                 // 0x80121D60
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags); // 0x8002378C
void PlacementToMatrix(Mtx34* out, const PlaceF* place);                                       // 0x8009EF04
float DistPointLineSq(const float* p, const float* a, const float* b, float* t, float* u); // 0x8002388C
void LinkInfoInit(void* m);
int ShardGetId(ShardPool* p, float* out);

static const Vec3 kPaneOrigin = {0.0f, 0.0f, 0.0f};    // 0x80349FB8
static const Vec3 kFloorProbe = {0.0f, 0.0f, -10000.0f}; // 0x80349FC4

// C stand-in for the approved asm block of game/vecnorm.h (ps_rsqrte/ps_res), which may only be used once the
// whole unit matches.
static inline void VecNormalizeC(Vec3* out, const Vec3* v) {
    if ((__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) + (__fabsf(v->z) > 1.1920929e-7f) == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
    } else {
        double x = v->x;
        double y = v->y;
        double z = v->z;
        double scale = __frsqrte(x * x + y * y + z * z);

        out->x = (float)(x * scale);
        out->y = (float)(y * scale);
        out->z = (float)(z * scale);
    }
}

// C stand-in for the approved FastSqrt asm block, for the same reason.
static inline float FastSqrtC(float x) {
    if (x <= 0.0f) {
        return 0.0f;
    }
    return (float)__fres((float)__frsqrte(x));
}

// The game's MSL sqrtf (inline in its math.h), as in ode/matrix.cpp.
static inline int FpClassifyF(float x) {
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

static inline float MslSqrtf(float x) {
    static const double _half = 0.5;
    static const double _three = 3.0;

    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        return (float)(x * guess);
    } else if (x < 0.0) {
        return *(float*)__float_nan;
    } else if (FpClassifyF(x) == 1) {
        return *(float*)__float_nan;
    }
    return x;
}

// The usual random helpers of the game.
static inline float RandUnit(void) { return (float)rand() / 32767.0f; }
static inline float RandRange(float lo, float hi) { return lo + (hi - lo) * (float)rand() / 32767.0f; }

static inline float Max(float a, float b) { return a > b ? a : b; }

// Unit vector at a random angle around `dir`. The helper is a guess: retail keeps the address of the result and
// copies of the direction for this block, as for inlined parameters.
static inline void RandomInCone(Vec3* out, const Vec3* dir, float angle) {
    float s = (float)sin(angle);
    float along = RandRange(-1.0f, 1.0f);
    float turn = RandRange(0.0f, 6.2831855f);
    float across = MslSqrtf(1.0f - along * along);
    float c = (float)cos(turn);

    out->x = dir->x + across * c * s;
    out->y = dir->y + across * (float)sin(turn) * s;
    out->z = dir->z + along * s;
    VecNormalizeC(out, out);
}

// Spawns a glass shatter: a pool of triangular pieces around the point where the line from `hit` along `dir`
// meets the pane, in rings of lbl_804D34BC points. The centre has several layers of pieces that fly off in a
// cone; every later ring has two pieces per point, slower and later the further out they are. Each piece is
// clipped to the pane `box`. fA scales the speed, fB is the radius in which pieces may start at once.
// Returns 0 when there is no memory.
int ShotFire(Actor* actor, int texA, int texB, float fA, float fB, Vec3* box, Mtx34* mtx,
             Vec3* hit, Vec3* dir) {
    float radius = lbl_804D34AC;
    int numRings = lbl_804D34B4;
    int layers = lbl_804D34C4;
    int owner = actor->handle;
    int attached = 0;
    int straight = 0;
    int tex;
    float u0, v0, u1, v1;
    Vec3 n;
    Vec3 pt;
    int fxPos[3];
    ShardBox pane;
    Mtx34 inv;
    Mtx34 place;
    Vec3 normal;                    // of the shot, in world space
    Vec3 local;                     // the same in the space of the pane
    Vec3 p;                         // the hit point in the space of the pane
    float plane[4];
    float sizeX, sizeY, sizeZ;
    int segs;
    int count;
    ShardPool* pool;
    u32 handle;
    Vec3 probe[2];
    float floorZ;
    float reach;
    Vec3 outer[32];
    Vec3 inner[32];
    Vec3 vel;
    Shard* sh;
    int nextId;
    int ring;
    int i;
    int j;
    int k;

    tex = fn_8003CC90(texA, texB, &u0, &v0, &u1, &v1);
    if ((fn_80010000() & 0x20000) != 0) {
        attached = 1;
        if (2.0 == dir->x) {
            straight = 1;
            dir->x = 0.0f;
        }
    }

    n.x = 0.0f;
    n.y = 0.0f;
    n.z = -1.0f;
    pt.x = 0.0f;
    pt.y = 0.0f;
    pt.z = ((ShardBox*)box)->max.z;
    ViewPlaneFromNormal(lbl_8049F410[0], &n, &pt);
    n.x = -1.0f;
    n.y = 0.0f;
    n.z = 0.0f;
    pt.x = ((ShardBox*)box)->max.x;
    pt.y = 0.0f;
    pt.z = 0.0f;
    ViewPlaneFromNormal(lbl_8049F410[1], &n, &pt);
    n.x = 0.0f;
    n.y = 0.0f;
    n.z = 1.0f;
    pt.x = 0.0f;
    pt.y = 0.0f;
    pt.z = ((ShardBox*)box)->min.z;
    ViewPlaneFromNormal(lbl_8049F410[2], &n, &pt);
    n.x = 1.0f;
    n.y = 0.0f;
    n.z = 0.0f;
    pt.x = ((ShardBox*)box)->min.x;
    pt.y = 0.0f;
    pt.z = 0.0f;
    ViewPlaneFromNormal(lbl_8049F410[3], &n, &pt);

    fxPos[0] = (int)mtx->m[9];
    fxPos[1] = (int)mtx->m[10];
    fxPos[2] = (int)mtx->m[11];
    fn_8016F120(lbl_804D3498, fxPos);

    pane = *(ShardBox*)box;
    if (pane.max.x <= pane.min.x) {
        pane.max.x = 1.0f + pane.min.x;
    }
    if (pane.max.y <= pane.min.y) {
        pane.max.y = 1.0f + pane.min.y;
    }
    if (pane.max.z <= pane.min.z) {
        pane.max.z = 1.0f + pane.min.z;
    }

    if (mtx != 0) {
        fn_800A0168(&inv, mtx);
        inv.m[9] = mtx->m[9];
        inv.m[10] = mtx->m[10];
        inv.m[11] = mtx->m[11];
    } else {
        LinkInfoInit(&inv);
    }

    // Shot line in the space of the pane, and the point where it meets the plane y = 0.
    VecNormalizeC(&normal, dir);
    p.x = hit->x - inv.m[9];
    p.y = hit->y - inv.m[10];
    p.z = hit->z - inv.m[11];
    fn_800A0030(&p.x, mtx, &p.x);
    fn_800A0030(&local.x, mtx, &normal.x);
    {
        Vec3 origin = kPaneOrigin;
        Vec3 end;
        Vec3 up;
        float da, db, t;

        end.x = local.x * 500.0f;
        end.y = local.y * 500.0f;
        end.z = local.z * 500.0f;
        end.x = p.x + end.x;
        end.y = p.y + end.y;
        end.z = p.z + end.z;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        ViewPlaneFromNormal(plane, &up, &origin);
        da = plane[0] * p.x + plane[1] * p.y + plane[2] * p.z;
        db = plane[0] * end.x + plane[1] * end.y + plane[2] * end.z;
        if (da != db) {
            t = (-plane[3] - da) / (db - da);
        } else {
            t = 0.0f;
        }
        p.x = p.x + (end.x - p.x) * t;
        p.y = p.y + (end.y - p.y) * t;
        p.z = p.z + (end.z - p.z) * t;
    }

    sizeX = pane.max.x - pane.min.x;
    sizeY = pane.max.y - pane.min.y;
    sizeZ = pane.max.z - pane.min.z;
    if ((attached == 0 || straight != 0) && lbl_804D34C8 != 0 && lbl_804D349C >= 0) {
        tex = lbl_804D349C;
        u0 = 0.0f;
        v0 = 0.0f;
        u1 = sizeY / 600.0f;
        v1 = sizeZ / 600.0f;
    }

    segs = lbl_804D34BC;
    count = layers * segs + (numRings - 1) * segs * 2;
    pool = (ShardPool*)VAlloc(count * sizeof(Shard) + 0x78);
    if (pool == 0) {
        return 0;
    }
    *(ShardPool**)lbl_804D544C->Insert((char*)lbl_804D544C->End(), 4) = pool;
    handle = (lbl_804D5448++ & 0xFFFFFF) | 0xD000000;
    if (fn_802A1D04() != 0) {
        pool->unk74 = HazardCreateSpline(0, owner, &p, 0xB062628C, 14000.0f, 14000.0f, 100.0f, 0.6f, 0.75f, 0.4f,
                                         500.0f);
    } else {
        pool->unk74 = -1;
    }
    ActorFn8002378C((Actor*)pool, handle, &place, (ActorHandler)ShotMsg, 0, 0, 0);
    PlacementToMatrix((Mtx34*)pool, (PlaceF*)mtx);
    pool->flags |= attached;
    pool->flags &= ~0x20000;
    fn_80212814(handle, owner, -1, 0, 0, 0);

    // The floor behind the pane, where the pieces land.
    probe[0].x = normal.x;
    probe[0].y = normal.y;
    probe[0].z = 0.0f;
    VecNormalizeC(&probe[0], &probe[0]);
    probe[0].x *= 250.0f;
    probe[0].y *= 250.0f;
    probe[0].z *= 250.0f;
    probe[0].x += hit->x;
    probe[0].y += hit->y;
    probe[0].z += hit->z;
    probe[1].x = probe[0].x + kFloorProbe.x;
    probe[1].y = probe[0].y + kFloorProbe.y;
    probe[1].z = probe[0].z + kFloorProbe.z;
    if (fn_800201E4(0, probe, 0x90002000, ShardGetId, &floorZ) != 0) {
        pool->step = 10.0f + floorZ;
    } else {
        pool->step = -3.4028235e38f;
    }
    pool->pos.x = mtx->m[9];
    pool->pos.y = mtx->m[10];
    pool->pos.z = mtx->m[11];
    pool->count = count;
    pool->life = 3000.0f;

    reach = Max(__fabsf(sizeX / 10.0f * 0.5f), Max(__fabsf(sizeY / 10.0f * 0.5f), __fabsf(sizeZ / 10.0f * 0.5f)));

    sh = (Shard*)pool->shards;
    nextId = 0;
    for (ring = 0; ring < numRings; ring++) {
        float angle = lbl_804D34C0 * RandUnit() - 0.5f * lbl_804D34C0;
        float step = 360.0f / (float)segs;

        for (j = 0; j < segs; j++) {
            float s = fn_800A1394(angle);
            float c = fn_800A1418(angle);

            outer[j].x = radius * s + p.x;
            outer[j].y = 0.0f;
            outer[j].z = radius * c + p.z;
            angle += step;
        }

        if (ring == 0) {
            Vec3 away;

            if (straight == 0) {
                away.x = -normal.x;
                away.y = -normal.y;
                away.z = -normal.z;
            } else {
                away.x = normal.x;
                away.y = normal.y;
                away.z = normal.z;
            }
            for (j = 0; j < segs; j++) {
                Shard* piece = sh;

                for (k = 0; k < layers; k++) {
                    piece->verts[0].x = p.x;
                    piece->verts[0].y = p.y;
                    piece->verts[0].z = p.z;
                    piece->verts[1].x = outer[j].x;
                    piece->verts[1].y = outer[j].y;
                    piece->verts[1].z = outer[j].z;
                    if (j < segs - 1) {
                        piece->verts[2].x = outer[j + 1].x;
                        piece->verts[2].y = outer[j + 1].y;
                        piece->verts[2].z = outer[j + 1].z;
                    } else {
                        piece->verts[2].x = outer[0].x;
                        piece->verts[2].y = outer[0].y;
                        piece->verts[2].z = outer[0].z;
                    }
                    RandomInCone(&vel, &away, lbl_804D34A8);
                    vel.z = __fabsf(vel.z);
                    vel.z *= 2.0f;
                    VecNormalizeC(&vel, &vel);
                    vel.x *= lbl_804D34A4;
                    vel.y *= lbl_804D34A4;
                    vel.z *= lbl_804D34A4;
                    piece->prim = 0x90;
                    piece->numVerts = 3;
                    piece->age = 0.0f;
                    piece->life = 3000.0f;
                    piece->vel.x = vel.x;
                    piece->vel.y = vel.y;
                    piece->vel.z = vel.z;
                    piece->ring = ring;
                    piece->flags = 0;
                    piece->id = 0;
                    piece->mtx = *mtx;
                    piece++;
                }
                sh += layers;
            }
        } else {
            for (j = 0; j < segs; j++) {
                float dist;
                float delay;
                float speed;

                sh[0].verts[0].x = inner[j].x;
                sh[0].verts[0].y = inner[j].y;
                sh[0].verts[0].z = inner[j].z;
                sh[0].verts[1].x = outer[j].x;
                sh[0].verts[1].y = outer[j].y;
                sh[0].verts[1].z = outer[j].z;
                sh[1].verts[0].x = outer[j].x;
                sh[1].verts[0].y = outer[j].y;
                sh[1].verts[0].z = outer[j].z;
                if (j < segs - 1) {
                    sh[1].verts[1].x = sh[0].verts[2].x = inner[j + 1].x;
                    sh[1].verts[1].y = sh[0].verts[2].y = inner[j + 1].y;
                    sh[1].verts[1].z = sh[0].verts[2].z = inner[j + 1].z;
                    sh[1].verts[2].x = outer[j + 1].x;
                    sh[1].verts[2].y = outer[j + 1].y;
                    sh[1].verts[2].z = outer[j + 1].z;
                } else {
                    sh[1].verts[1].x = sh[0].verts[2].x = inner[0].x;
                    sh[1].verts[1].y = sh[0].verts[2].y = inner[0].y;
                    sh[1].verts[1].z = sh[0].verts[2].z = inner[0].z;
                    sh[1].verts[2].x = outer[0].x;
                    sh[1].verts[2].y = outer[0].y;
                    sh[1].verts[2].z = outer[0].z;
                }

                dist = FastSqrtC(DistPointLineSq(&outer[j].x, &p.x, &normal.x, 0, 0));
                if (dist < fB * RandUnit()) {
                    delay = 0.0f;
                } else {
                    delay = -lbl_804D34B8 * (float)ring;
                }
                speed = (1.0f - fn_800A1394(90.0f * (dist / reach))) * (fA * lbl_804D34A0);
                if (attached != 0 && straight == 0) {
                    if (local.y < 0.0f) {
                        local.y = 0.0f;
                    }
                    VecNormalizeC(&local, &local);
                    fn_800A0030(&normal.x, mtx, &local.x);
                }
                vel.x = normal.x * speed;
                vel.y = normal.y * speed;
                vel.z = normal.z * speed;
                vel.x += 0.2f * (2.0f * RandUnit() - 1.0f);
                if (straight != 0) {
                    vel.y += 0.2f * (8.0f * RandUnit());
                } else if (attached == 0) {
                    vel.y += 0.2f * (2.0f * RandUnit() - 1.0f);
                }
                vel.z += 0.2f * (2.0f * RandUnit() - 1.0f);

                nextId++;
                for (k = 0; k < 2; k++) {
                    sh[k].id = nextId;
                    sh[k].prim = 0x90;
                    sh[k].numVerts = 3;
                    sh[k].age = delay;
                    sh[k].life = 3000.0f;
                    sh[k].vel.x = vel.x;
                    sh[k].vel.y = vel.y;
                    sh[k].vel.z = vel.z;
                    sh[k].ring = ring;
                    sh[k].flags = 1;
                    sh[k].mtx = *mtx;
                }
                sh += 2;
            }
        }

        for (i = 0; i < segs; i++) {
            inner[i].x = outer[i].x;
            inner[i].y = outer[i].y;
            inner[i].z = outer[i].z;
        }
        radius *= lbl_804D34B0;
    }

    // Clip every piece to the pane and give it its texture coordinates. Retail really divides x by the y size of
    // the box here (and for u1 above).
    {
        float du = u1 - u0;
        float dv = v1 - v0;
        int lastRing = 0;

        sh = (Shard*)pool->shards;
        for (i = 0; i < count; i++) {
            sh->tex = tex;
            if (ShardClip((char*)sh, &pane.min.x) != 0) {
                sh->age -= 400.0 * RandUnit();
            }
            if (sh->numVerts != 0 && sh->ring > lastRing) {
                lastRing = sh->ring;
            }
            for (j = 0; j < sh->numVerts; j++) {
                sh->uv[j][0] = (sh->verts[j].x - pane.min.x) / sizeY * du + u0;
                sh->uv[j][1] = v1 - (sh->verts[j].z - pane.min.z) / sizeZ * dv;
            }
            // An empty loop over the corners is in retail (unrolled by 8): probably debug code that was removed.
            for (j = 0; j < sh->numVerts; j++) {
            }
            sh++;
        }
    }
    return 1;
}

// One vertex of a clip polygon.
struct ClipVert {
    float x, y, z;

    void operator=(const ClipVert& v) {
        x = v.x;
        y = v.y;
        z = v.z;
    }
};

void DebugPrintf(const char* fmt, ...);      // 0x8000781C

// Outcode of vertex `v` against the rectangle {minX, minZ, ?, maxX, ?, maxZ}.
static inline void ClipOutcode(const ClipVert* v, const float* rect, int* code) {
    *code = 0;
    if (v->x < rect[0]) {
        *code |= 8;
    } else if (v->x > rect[3]) {
        *code |= 2;
    }
    if (v->z < rect[2]) {
        *code |= 4;
    } else if (v->z > rect[5]) {
        *code |= 1;
    }
}

// The point where the edge from `a` to `b` crosses the plane.
static inline void ClipEdge(const ClipVert* a, const ClipVert* b, const float* plane,
                            ClipVert* out) {
    float d0 = plane[0] * a->x + plane[1] * a->y + plane[2] * a->z;
    float d1 = plane[0] * b->x + plane[1] * b->y + plane[2] * b->z;
    float t = 0.0f;
    if (d0 != d1) {
        t = (-plane[3] - d0) / (d1 - d0);
    }
    ClipVert step;
    step.x = b->x - a->x;
    step.y = b->y - a->y;
    step.z = b->z - a->z;
    step.x *= t;
    step.y *= t;
    step.z *= t;
    out->x = a->x + step.x;
    out->y = a->y + step.y;
    out->z = a->z + step.z;
}

// Clips the shard's triangle against the screen rectangle: returns 1 when the clipped polygon
// replaced it (type 0xA0, up to 6 vertices), 0 when it needs no clipping or is outside.
int ShardClip(char* shard, float* rect) {
    Shard* s = (Shard*)shard;
    int any = 0;
    int all = 15;
    int cur = 0;
    int other = 1;
    ClipVert buf[2][7];
    int codes[6];
    int n = s->numVerts;
    int i;
    if (n <= 0 || n > 6) {
        DebugPrintf("ACK!!! vert ct : %d\n", n);
    }
    if (n != 3) {
        return 0;
    }
    for (i = 1; i < n; i++) {
        buf[0][i].x = s->verts[i - 1].x;
        buf[0][i].y = s->verts[i - 1].y;
        buf[0][i].z = s->verts[i - 1].z;
    }
    buf[0][0] = *(const ClipVert*)&s->verts[s->numVerts - 1];
    for (i = 0; i < s->numVerts; i++) {
        ClipOutcode(&buf[0][i], rect, &codes[i]);
        any |= codes[i];
        all &= codes[i];
    }
    if (any == 0) {
        return 0;
    }
    if (all != 0) {
        s->numVerts = 0;
        return 0;
    }
    int plane;
    for (plane = 0; plane < 4; plane++) {
        ClipVert* in = buf[cur];
        ClipVert* out = buf[other];
        int bit = 1 << plane;
        int count = 0;
        for (i = 0; i < n; i++) {
            ClipOutcode(&in[i], rect, &codes[i]);
        }
        for (i = 0; i < n; i++) {
            int next = i + 1;
            if (next == n) {
                next = 0;
            }
            int a = bit & codes[i];
            if (a == 0 && (bit & codes[next]) == 0) {
                out[++count] = in[next];
            } else if (a == 0 || (bit & codes[next]) == 0) {
                if (a == 0 && (bit & codes[next]) != 0) {
                    ClipEdge(&in[i], &in[next], lbl_8049F410[plane], &out[++count]);
                } else {
                    ClipEdge(&in[i], &in[next], lbl_8049F410[plane], &out[++count]);
                    out[++count] = in[next];
                }
                if (count > 6) {
                    DebugPrintf("NOT ENOUGH ROOM! : %d\n", count);
                    s->numVerts = 0;
                    return 0;
                }
            }
        }
        out[0] = out[count];
        cur ^= 1;
        other ^= 1;
        n = count;
    }
    for (i = 0; i < n; i++) {
        s->verts[i].x = buf[cur][i + 1].x;
        s->verts[i].y = buf[cur][i + 1].y;
        s->verts[i].z = buf[cur][i + 1].z;
    }
    s->numVerts = n;
    s->prim = 0xA0;
    return 1;
}

// Deletes every shard and then the shard array.
// ShardArrayShutdown
void fn_80233848(void) {
    while (lbl_804D544C->Count() != 0) {
        VFree(*(void**)lbl_804D544C->Begin());
        lbl_804D544C->Erase((char*)lbl_804D544C->Begin(), 4);
    }
    delete lbl_804D544C;
}

int ShardUpdate(float dt, void* shards, int stride, int count, float floorZ, void* owner, u32 flags,
                u32* hit);
void ShardRender(void* shards, int stride, int count, Mtx34* m, int r, int g, int b, int a, u32 flags);
void ShardDrawFn(void* pool);
int ShardMsg(u32 id, int msg, int* m);

// Draws the live glass pools: those not yet shattered are deferred, the rest drawn at once.
// ShardPoolsDraw
void fn_80233928(void) {
    ShardPool* p;
    void** it;
    float zero = lbl_804D9848;
    for (it = (void**)lbl_804D544C->Begin(); it != (void**)lbl_804D544C->End();
         it++) {
        p = (ShardPool*)*it;
        if (p->life > zero && (lbl_804D4084 == 0 || (p->flags & 1) == 0)) {
            if ((p->flags & 1) != 0) {
                if (lbl_804D4084 == 0) {
                    Mtx34 m;
                    ActorGetMatrix(&m, (Actor*)p);
                    ShardRender(p->shards, 0xEC, p->count, &m, 0xFF, 0xFF, 0xFF, 0xFF, p->flags);
                }
            } else {
                DeferAdd(1, (Vec3*)((char*)p + 0x50), (void (*)(void*))ShardDrawFn, p);
            }
        }
    }
}

// Ages every glass pool by dt and frees the ones that ran out or finished.
// ShardPoolsUpdate
void fn_80233A20(float dt) {
    void** it = (void**)lbl_804D544C->Begin();
    float raw = dt;
    float scaled = dt * fn_802A2080();
    while (it != (void**)lbl_804D544C->End()) {
        ShardPool* p = (ShardPool*)*it;
        char* shards = p->shards;
        if ((p->flags & 0x20000) != 0) {
            dt = raw;
        } else {
            dt = scaled;
        }
        p->life -= dt;
        if (p->life > 0.0f &&
            ShardUpdate(dt, shards, 0xEC, p->count, p->step, p, p->flags, (u32*)((char*)p + 0x5C)) != 0) {
            it++;
        } else {
            if (((ShardPool*)*it)->unk74 != -1) {
                HazardDestroy(((ShardPool*)*it)->unk74);
            }
            fn_8021284C(*(int*)((char*)p + 0x38));
            VFree(*it);
            lbl_804D544C->Erase((char*)it, 4);
        }
    }
}

// Loads the shatter texture and effect.
// GlassInit
void fn_80233B60(void) {
    u32 h = StrHash("P:\\Fear\\Data\\Effects\\GlassShatter.tga");
    lbl_804D349C = (short)AssetFind(0xF2E2BEB8, h);
    lbl_804D3498 = FxFind("glassshatter");
    fn_8000F874(lbl_804D349C);
    lbl_804D5448 = 0;
}

// Creates the shard array and registers its message handler.
// ShardArrayInit
void fn_80233C30(void) {
    lbl_804D544C = new ShardList;
    fn_80026660(0xD, (void*)ShardMsg, 0);
}

// Message handler registered for type 0xD: finds the pool whose handle matches `id` and
// answers like ShotMsg.
int ShardMsg(u32 id, int msg, int* m) {
    void** it = (void**)lbl_804D544C->Begin();
    ShardPool* found = 0;
    for (; it != (void**)lbl_804D544C->End(); it++) {
        ShardPool* p = (ShardPool*)*it;
        if ((int)(p->handle & 0xFFFFFF) == (int)id) {
            found = p;
            break;
        }
    }
    if (found == 0) {
        return 0;
    }
    m[0] = (int)found;
    return ShotMsg(msg, m);
}

extern float lbl_803BDA28[3];      // gShardGravity
extern float lbl_804D34CC;          // gShardSpread
extern "C" {
void C_QUATSlerp(float* a, float* b, float* out, float t);          // 0x8030D4D0
void PSQUATMultiply(float* a, float* b, float* out);                // 0x8030D420
void fn_800A0030(float* out, void* m, float* v);
void fn_800A025C(float* out, void* m, int col);
void fn_800A039C(float f, float* out, float* axis);
void fn_800A0168(void* out, void* m);
int rand(void);
}

// Advances `count` shards (stride `stride`) by dt: gravity, spin, bounce on the floor `floorZ`
// and merge-back when the pool is `flags & 1` (attached).  Returns the number still alive.
int ShardUpdate(float dt, void* shards, int stride, int count, float floorZ, void* owner,
                u32 flags, u32* hit) {
    float zero = lbl_804D9848;
    char* sh = (char*)shards;
    int alive = 0;
    int k;
    if (shards == NULL) {
        return 0;
    }
    {
        float damp = -(0.35f * ((float)rand() / 32767.0f));
        float m[12];
        ActorGetMatrix((Mtx34*)m, (Actor*)owner);
        for (k = 0; k < count; k++) {
            float* f = (float*)sh;
            if (zero < f[0x34]) {
                f[0x33] += dt;
                if (zero < f[0x33] && (sh[0xD7] & 8) == 0) {
                    if ((flags & 1) == 0) {
                        if ((sh[0xD7] & 1) != 0 && zero <= f[0x33]) {
                            int i;
                            int best = 0;
                            float low;
                            float off[3];
                            float add[12];
                            f[0x38] += (float)(int)hit[0] * lbl_804D34CC;
                            f[0x39] += (float)(int)hit[1] * lbl_804D34CC;
                            f[0x3A] += (float)(int)hit[2] * lbl_804D34CC;
                            for (i = 0; i < 12; i++) {
                                f[i] = m[i];
                            }
                            sh[0xD7] &= ~1;
                            low = f[0xE];
                            for (i = 1; i < (u8)sh[0xD5]; i++) {
                                if (f[0xE + i * 3] < low) {
                                    best = i;
                                    low = f[0xE + i * 3];
                                }
                            }
                            off[0] = f[0xC + best * 3];
                            off[1] = f[0xD + best * 3];
                            off[2] = f[0xE + best * 3];
                            for (i = 0; i < (u8)sh[0xD5]; i++) {
                                f[0xC + i * 3] -= off[0];
                                f[0xD + i * 3] -= off[1];
                                f[0xE + i * 3] -= off[2];
                            }
                            fn_800A0168(add, f);
                            fn_800A0030(off, add, off);
                            f[9] += off[0];
                            f[10] += off[1];
                            f[11] += off[2];
                        }
                        if ((sh[0xD7] & 2) != 0) {
                            float q[4];
                            C_QUATSlerp(&f[0x2A], &f[0x2E], q, f[0x32]);
                            f[0x32] += dt / 1000.0f;
                            BoneGetMatrix((Mtx34*)f, q);
                            if (lbl_804D9838 <= f[0x32]) {
                                sh[0xD7] &= ~2;
                                sh[0xD7] |= 4;
                            }
                        }
                    }
                    f[0x34] -= dt;
                    f[0x38] += lbl_803BDA28[0] * dt;
                    f[0x39] += lbl_803BDA28[1] * dt;
                    f[0x3A] += lbl_803BDA28[2] * dt;
                    if ((flags & 1) == 0) {
                        f[9] += f[0x38] * dt;
                        f[10] += f[0x39] * dt;
                        f[11] += f[0x3A] * dt;
                        if (f[11] < floorZ) {
                            f[11] = floorZ;
                            if ((sh[0xD7] & 6) == 0) {
                                float rel[3];
                                float axis[3];
                                float q[4];
                                float side;
                                sh[0xD7] |= 2;
                                rel[0] = f[9] - m[9];
                                rel[1] = f[10] - m[10];
                                rel[2] = f[11] - m[11];
                                fn_800A0030(axis, f, rel);
                                side = (axis[1] <= zero) ? -1.0f : 1.0f;
                                f[0x32] = zero;
                                fn_800A025C(axis, f, 0);
                                BoneSetMatrix(&f[0x2A], (Mtx34*)f);
                                fn_800A039C(zero, q, axis);
                                fn_800A039C(90.0f * side, q, axis);
                                PSQUATMultiply(q, &f[0x2A], &f[0x2E]);
                            }
                            f[0x38] *= 0.85f;
                            f[0x39] *= 0.85f;
                            f[0x3A] *= damp;
                        }
                    } else {
                        int i;
                        float* v = f;
                        for (i = 0; i < (u8)sh[0xD5]; i++) {
                            v[0xC] += f[0x38] * dt;
                            v[0xD] += f[0x39] * dt;
                            v[0xE] += f[0x3A] * dt;
                            v += 3;
                        }
                    }
                }
                alive++;
            }
            sh += stride;
        }
    }
    return alive;
}

// Deferred draw callback for a pool.
void ShardDrawFn(void* pool) {
    ShardPool* p = (ShardPool*)pool;
    Mtx34 m;
    ActorGetMatrix(&m, (Actor*)p);
    ShardRender(p->shards, 0xEC, p->count, &m, 0xFF, 0xFF, 0xFF, 0xFF, p->flags);
}

// Draws `count` shards (stride `stride`) as triangle fans with the given matrix.
void ShardRender(void* shards, int stride, int count, Mtx34* m, int r, int g, int b, int a,
                 u32 flags) {
    if (shards != NULL) {
        GfxSetLightingEnable(0, 0);
        Shard* sh = (Shard*)shards;
        for (int i = 0; i < count; i++) {
            Mtx34* use;
            int thrown = flags & 1;
            if ((sh->flags & 1) && !thrown) {
                use = m;
            } else {
                use = &sh->mtx;
            }
            if (sh->life > 0.0f && sh->numVerts > 2 && (sh->prim == 0x90 || sh->prim == 0xA0)) {
                fn_8013A30C(((Shard*)shards)->tex, use);
                GXBegin((GXPrimitive)sh->prim, GX_VTXFMT2, sh->numVerts);
                for (int k = 0; k < sh->numVerts; k++) {
                    GXPosition3f32(sh->verts[k].x, sh->verts[k].y, sh->verts[k].z);
                    GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
                    GXTexCoord2f32(sh->uv[k][0], sh->uv[k][1]);
                    GXTexCoord2f32(0.0f, 0.0f);
                }
                fn_8013A2E8();
            }
            sh = (Shard*)((char*)sh + stride);
        }
    }
}

// Returns the pool handle's low 24 bits as a float id.
int ShardGetId(ShardPool* p, float* out) {
    *out = (float)*(int*)((char*)p + 0x38);
    return 1;
}
