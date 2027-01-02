// u_800265C8.cpp (0x800265C8-0x8002A274), split from the old ModInfo.cpp range: the chunk/message handler
// tables (file type 0xB; the ModInfo* function names are older guesses from the unit name),
// and the global light/actor array (0x1C8-byte records): sort, update, debug draw, load and messages.
//
// Boundaries (checked 2026-11-20, see also u_8002A274.cpp and ModInfo.cpp):
// this file's .sdata2 pool is 0x804D6118-0x804D6170 (0.0f, 255.0f, the int-to-float double 0x4330000080000000,
// 1.0f, ...); the next file has its own copies of the same constants (0.0f 0x804D6178, FLT_EPSILON 0x804D6174,
// 1.0f 0x804D617C), and the first function reading them is fn_8002A274; fn_80029F4C is the last reader of
// this pool. Its .sbss is 0x804D4278-0x804D42A8 and .bss 0x803DDB98-0x803DE5D8 (handler tables, light lists),
// touched only from this range; .sdata 0x804D2660-0x804D2678, .rodata 0x80342480.
// The handler part (to 0x80026B50) reads no pool, and LightsBroadcast/fn_80029080 call SendMsg, LightsInit
// calls fn_80026660/fn_80026680: nothing separates the two parts, so they stay one file.
// auto_inline off: retail calls fn_80026660/fn_80026680 from LightsInit instead of inlining them, although they
// are defined earlier in this file.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"

float __fabsf(float x);
extern "C" double sqrt(double x);

#pragma auto_inline off

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

// One record of the global dynamic-light array (lbl_804D4280, count lbl_804D4288).
struct Actor {
    /*0x00*/ u8 unk00[0x24 - 0x00];
    /*0x24*/ s32 ipos[3];
    /*0x30*/ u8 unk30[0x38 - 0x30];
    /*0x38*/ u32 id;
    /*0x3C*/ u8 unk3C[0x4C - 0x3C];
    /*0x4C*/ u32 actorFlags;
    /*0x50*/ int boundsMin[3];
    /*0x5C*/ int boundsMax[3];
    /*0x68*/ f32 fieldF68;
    /*0x6C*/ s32 owner;  // the light type: 1 and 2 (a cone) get their own bounds
    /*0x70*/ u32 flags;
    /*0x74*/ f32 field74;
    /*0x78*/ f32 field78;
    /*0x7C*/ int unk7C;
    /*0x80*/ u8 unk80[0x84 - 0x80];
    /*0x84*/ f32 unk84;
    /*0x88*/ f32 unk88;
    /*0x8C*/ f32 unk8C;
    /*0x90*/ f32 unk90;
    /*0x94*/ f32 unk94;
    /*0x98*/ f32 targetColor[4];  // faded to over colorTime (unk94)
    /*0xA8*/ u8 unkA8[0xB4 - 0xA8];
    /*0xB4*/ f32 sphere[3];
    /*0xC0*/ f32 dir[3];
    /*0xCC*/ f32 color[4];
    /*0xDC*/ f32 savedColor[4];
    /*0xEC*/ u8 level;
    /*0xED*/ u8 maxLevel;
    /*0xEE*/ s16 index;
    /*0xF0*/ f32 rate;
    /*0xF4*/ u32 asset;
    /*0xF8*/ f32 fieldF8;
    /*0xFC*/ f32 radius;
    /*0x100*/ f32 field100;
    /*0x104*/ f32 field104;
    /*0x108*/ u8 bone[0x118 - 0x108];  // bone record read by AnimApply/BoneGetMatrix when unk7C is set
    /*0x118*/ Vec3 bonePos;
    /*0x124*/ u8 unk124[0x154 - 0x124];
    /*0x154*/ PlaceF offset;
    /*0x184*/ u8 unk184[0x1BC - 0x184];
    /*0x1BC*/ s32 field1BC;
    /*0x1C0*/ s32 field1C0;
    /*0x1C4*/ u32 selection;
};

// The part of a light record that is copied into a light set (0x3C bytes).
struct LightParams {
    /*0x00*/ int type;
    /*0x04*/ f32 radius;
    /*0x08*/ f32 cone;
    /*0x0C*/ int flag;
    /*0x10*/ f32 color[4];
    /*0x20*/ f32 pos[3];
    /*0x2C*/ f32 dir[3];
    /*0x38*/ int handle;
};

// The lights chosen for one object (output of fn_80026B50).
struct LightSet {
    /*0x00*/ int active;
    /*0x04*/ u8 ambient[4];
    /*0x08*/ int count;
    /*0x0C*/ int intensity;
    /*0x10*/ u8 diffuse[4];
    /*0x14*/ Vec3 dir;
    /*0x20*/ LightParams lights[1];
};

// Data of the two light property messages.
struct LightSetMsg {
    /*0x00*/ Actor* light;
    /*0x04*/ int field;
    /*0x08*/ int unk08;
    union {
        /*0x0C*/ Vec3 pos;
        /*0x0C*/ u8 color[4];
        /*0x0C*/ f32 value;
    };
};

struct LightPropertyMsg {
    /*0x00*/ Actor* light;
    /*0x04*/ int hash;
    /*0x08*/ int unk08;
    /*0x0C*/ int value;
};

// Render record of one light (lbl_804D4284, 0x64 bytes each).
struct LightRender {
    /*0x00*/ f32 invRadius;
    /*0x04*/ f32 invCone;
    /*0x08*/ f32 luma;
    /*0x0C*/ f32 scaled[3];
    /*0x18*/ f32 color[4];
    /*0x28*/ LightParams params;
};

// Data of the messages handled by the light handler (fn_80029080); the first word is filled by LightMsg.
struct LightMsgData {
    /*0x00*/ Actor* light;
    union {
        /*0x04*/ int value;
        /*0x04*/ f32 dt;
        /*0x04*/ Placement* placement;
    };
    /*0x08*/ int from;
    union {
        /*0x0C*/ int arg;
        /*0x0C*/ u8 color[4];
        /*0x0C*/ PlaceF* place;
    };
    union {
        /*0x10*/ Placement placement10;
        /*0x10*/ Mtx34 mtx;
        struct {
            /*0x10*/ union {
                f32 f[2];
                int i[3];
            } v;
            /*0x1C*/ IVec3 angles;
        } m;
    };
};

// Reply of the 0x402 placement query (the same layout as the group handlers use).
struct LightPlaceQuery {
    /*0x00*/ int unk00;
    /*0x04*/ s16 bone;
    /*0x06*/ u8 pad06[0x10 - 0x06];
    /*0x10*/ Placement place;
};

typedef int (*MsgHandler)(int to, int msg, void* data, void* ctx);
typedef void (*ChunkHandler)(int type, void* data, int size, void* ctx);

// Chunk record inside a type-3 ModInfo block (0x10 bytes).
struct ChunkEntry {
    /*0x00*/ int type;
    /*0x04*/ int size;
    /*0x08*/ int data;
    /*0x0C*/ int unk0C;
};

struct ModInfoHeader {
    /*0x00*/ s16 version;
    /*0x02*/ s16 chunkCount;
    /*0x04*/ int unk04;
    /*0x08*/ int tableCount;
    /*0x0C*/ void* tables;
};

// Handler tables (0x803DDB98..0x803DE1D8), reached from one base register: one static struct.
static ChunkHandler sChunkFn[100];
static void* sChunkCtx[100];
static MsgHandler sMsgFn[100];
static void* sMsgCtx[100];

extern "C" {
extern int lbl_804D427C;
extern ModInfoHeader* lbl_804D4278;
extern Actor* lbl_804D4280;
extern LightRender* lbl_804D4284;
extern int lbl_804D4288;
extern int lbl_804D428C;
extern int lbl_804D4290;
extern int lbl_804D4294;
extern int lbl_804D429C;
extern Actor* lbl_803DE1D8[];
extern Actor* lbl_803DE3D8[];
extern int lbl_804D4298;
extern int lbl_804D42A0;
extern int lbl_804D2660;
extern int lbl_804D2664;
extern int lbl_804D2668;
extern float lbl_804D266C;
extern int lbl_804D2670;
}

extern "C" {
void fn_80007118(void*);
void fn_800070C0(void*);
void FileFlushBuffer(void* dst, int size);
void fn_8016D864(Vec3* out, void* in);
void fn_8021284C(u32);
void fn_80029F4C(Actor* a, void* pos);
void fn_800277E0(int id, float* pos, void* pos2, float* color, int* delay, float* extra);
int fn_8002828C(float dt, Actor* a, int b, PlaceF* place);
void fn_80028A98(int index);
int fn_80029080(int msg, void* data);
float fn_800A109C(float value);
float fn_800A1394(float angle);
void fn_80212814(int id, int other, int asset, int a, int b, int c);
void fn_8009F76C(void* a);
void fn_800A02C0(Mtx34* m, Vec3* v, int column);
extern "C" void fn_80026680(int, ChunkHandler, void*);
extern "C" void fn_80026660(int, MsgHandler, void*);
int fn_80112188(void* p);
void fn_800913EC(int handle, void* out, double dt);
int fn_8008EA9C(int handle, int flag);
void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);
float fn_802A2080(void);
int fn_800C5210(int to, int msg, void* data);
int fn_80084540(int to, int msg, void* data, void* out);
void fn_802127A0(int id, int other, int asset, void* mtx, int a, int b, int c);
void fn_8009F028(void* actor, void* angles);
int fn_800298B4(LightSetMsg* msg);
int fn_80029A88(LightPropertyMsg* msg);
}
void VFree(void* p);
void* VAlloc(int size);

typedef int (*FileHandlerFn)(void*, int, void*);
void FileRemoveHandler(int type, FileHandlerFn fn, void* ctx);
void FileAddHandler(int type, FileHandlerFn fn, void* ctx);
void DebugDrawSphere(float x, float y, float z, float radius, int r, int g, int b, int a);
void DebugDrawBoneBox(Vec3* pos, void* mtx, int r, int g, int b);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void ActorUnlinkOwnerObjects(Actor* a);
float GfxLuma(float* color);
void ActorAim(int* out, const Actor* a, int n);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorFn800231A8(Actor* a);
void ActorRelinkOwners(Actor* a);
void ActorRefreshHostState(Actor* a, int b);
void ObjSendC00(void* object, int value);
int SelectionSetTest(u32 set);
int AssetFind(u32 type, u32 id);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
float fn_80017084(float angle);
int ActorIsActive(Actor* a);
void ActorFn80022D98(Actor* a, int b);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void VecSwapXY(IVec3* a, IVec3* b);
void AnimApply(int anim, char* bones, int a, int count);
void BoneGetMatrix(Mtx34* m, void* bone);

static inline int Clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float Clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Stand-in for the shared VecNormalize asm helper (game/vecnorm.h, as in u_8003CC90): that helper may only be
// used once the unit fully matches. Returns the length.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    float len = 0.0f;

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        len = (float)sqrt(src->x * src->x + src->y * src->y + src->z * src->z);
        float inv = 1.0f / len;
        dst->x = src->x * inv;
        dst->y = src->y * inv;
        dst->z = src->z * inv;
    }
    return len;
}

// 0x800265C8
void ModInfoResetCount() {
    lbl_804D427C = 0;
}

// 0x800265D4
extern "C" int SendMsg(int to, int msg, void* data) {
    if (to != -1) {
        int type = (u32)to >> 24;
        int id = to & 0xFFFFFF;
        if (type >= 0) {
            if (type < 100) {
                MsgHandler fn = sMsgFn[type];
                if (fn != 0)
                    return fn(id, msg, data, sMsgCtx[type]);
            }
        }
    }
    return 0;
}

// 0x80026640 (called by no other unit; identical to the one below)
void MsgHandlerSetA(int type, MsgHandler fn, void* ctx) {
    sMsgFn[type] = fn;
    sMsgCtx[type] = ctx;
}

// 0x80026660 (called from other units under this placeholder name)
extern "C" void fn_80026660(int type, MsgHandler fn, void* ctx) {
    sMsgFn[type] = fn;
    sMsgCtx[type] = ctx;
}

// 0x80026680 (called from other units under this placeholder name)
extern "C" void fn_80026680(int type, ChunkHandler fn, void* ctx) {
    sChunkFn[type] = fn;
    sChunkCtx[type] = ctx;
}

int ModInfoLoad(void* data, int size, void* ctx);

// 0x800266A0: clear all handler tables and unregister the chunk loader
int ModInfoHandlersClear() {
    int i;
    for (i = 0; i < 100; i++) {
        sChunkFn[i] = 0;
        sChunkCtx[i] = 0;
        sMsgFn[i] = 0;
        sMsgCtx[i] = 0;
    }
    FileRemoveHandler(0xB, ModInfoLoad, 0);
    return 1;
}

// 0x800267EC: clear all handler tables and register the chunk loader
int ModInfoHandlersInit() {
    int i;
    for (i = 0; i < 100; i++) {
        sChunkFn[i] = 0;
        sChunkCtx[i] = 0;
        sMsgFn[i] = 0;
        sMsgCtx[i] = 0;
    }
    FileAddHandler(0xB, ModInfoLoad, 0);
    lbl_804D4278 = 0;
    lbl_804D427C = 0;
    return 1;
}

static inline bool Fits(int avail, int need) {
    bool ok = false;

    if (avail > 0 && need > 0) {
        ok = true;
    }
    return ok;
}

// 0x80026944: chunk loader for file type 0xB; dispatches each chunk to its handler
int ModInfoLoad(void* data, int size, void* ctx) {
    char* p = (char*)data;
    int left;
    lbl_804D4278 = (ModInfoHeader*)(Fits(size, sizeof(ModInfoHeader)) ? p : 0);
    p += 0x10;
    left = size - 0x10;
    fn_80007118(&lbl_804D4278->version);
    fn_80007118(&lbl_804D4278->chunkCount);
    fn_800070C0(&lbl_804D4278->unk04);
    fn_800070C0(&lbl_804D4278->tableCount);
    if (lbl_804D4278->version == 3) {
        int bytes = lbl_804D4278->tableCount * 16;
        ChunkEntry* e;
        lbl_804D4278->tables = Fits(left, bytes) ? p : 0;
        p += bytes;
        left -= bytes;
        FileFlushBuffer(lbl_804D4278->tables, bytes);
        for (int i = 0; i != lbl_804D4278->tableCount; i++) {
            int* tab = (int*)lbl_804D4278->tables;
            int len = tab[i * 4];
            tab[i * 4] = (int)(Fits(left, len) ? p : 0);
            p += len;
            left -= len;
        }
        {
            int n = lbl_804D4278->chunkCount;
            int ebytes = n * 16;
            e = (ChunkEntry*)(Fits(left, ebytes) ? p : 0);
            p += ebytes;
            FileFlushBuffer(e, ebytes);
            for (int i = 0; i < lbl_804D4278->chunkCount; i++) {
                int t;
                e[i].data = (int)(p + e[i].data);
                t = e[i].type;
                if (t >= 0 && t < 0x1B && sChunkFn[t] != 0)
                    sChunkFn[t](t, (void*)e[i].data, e[i].size, sChunkCtx[t]);
            }
        }
    }
    return 1;
}

void LightsSort(Actor** arr, int n);

// 0x80026B50: collect the queued lights that pass `mask` into a light set and average their colours
extern "C" void fn_80026B50(LightSet* out, int mask, int flag) {
    out->count = 0;
    out->intensity = 0;
    if (lbl_804D4280 != 0) {
        int used = 0;
        float sum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        int i;

        if (flag != 0) {
            flag = 0x80;
        }
        if (lbl_804D428C >= lbl_804D2670) {
            LightsSort(&lbl_803DE1D8[lbl_804D4294], lbl_804D428C - lbl_804D4294);
        }
        out->dir.x = 0.0f;
        out->dir.y = 0.0f;
        out->dir.z = 0.0f;
        for (i = 0; out->count < lbl_804D2670 && i < lbl_804D428C; i++) {
            Actor* a = lbl_803DE1D8[i];
            LightRender* r = &lbl_804D4284[a - lbl_804D4280];
            LightParams* dst = &out->lights[out->count];

            if ((int)(a->flags & 0x80) == flag && (a->flags & mask)) {
                used++;
                *dst = r->params;
                out->dir.x += r->scaled[0];
                out->dir.y += r->scaled[1];
                out->dir.z += r->scaled[2];
                sum[0] += r->color[0];
                sum[1] += r->color[1];
                sum[2] += r->color[2];
                if (lbl_804D2660 == 0) {
                    dst->handle = -0x20;
                }
                out->count++;
            }
        }
        if (out->count > 0) {
            if (lbl_804D42A0 == 0) {
                used = 1;
            }
            out->ambient[0] = Clamp((int)(255.0f * (lbl_804D266C * sum[0]) / used), lbl_804D2664, lbl_804D2668);
            out->ambient[1] = Clamp((int)(255.0f * (lbl_804D266C * sum[1]) / used), lbl_804D2664, lbl_804D2668);
            out->ambient[2] = Clamp((int)(255.0f * (lbl_804D266C * sum[2]) / used), lbl_804D2664, lbl_804D2668);
            out->ambient[3] = 0xFF;
            out->active = 1;
            out->diffuse[0] = Clamp((int)(255.0f * sum[0]), 0, 0xFF);
            out->diffuse[1] = Clamp((int)(255.0f * sum[1]), 0, 0xFF);
            out->diffuse[2] = Clamp((int)(255.0f * sum[2]), 0, 0xFF);
            out->diffuse[3] = 0xFF;
            VecNormalize(&out->dir, &out->dir);
            out->intensity = out->diffuse[0] + (out->diffuse[1] + out->diffuse[2]);
        }
    }
}

// 0x80027550
inline void IntSwap(int* a, int i, int j) {
    int t = a[i];
    a[i] = a[j];
    a[j] = t;
}

// 0x80027158: median-of-three quick sort of the light pointers by sort key, ranges of five or less left alone.
// Inline: retail calls it from LightsSort yet inlines one level of its own recursion, and IntSwap is inlined in
// the outer level only; both out-of-line copies follow their first caller.
extern "C" inline void fn_80027158(Actor** arr, int lo, int hi) {
    if (hi - lo > 4) {
        int mid = (hi + lo) / 2;
        int i;
        int j;
        float pivot;

        if (arr[lo]->fieldF68 > arr[mid]->fieldF68) {
            IntSwap((int*)arr, lo, mid);
        }
        if (arr[lo]->fieldF68 > arr[hi]->fieldF68) {
            IntSwap((int*)arr, lo, hi);
        }
        if (arr[mid]->fieldF68 > arr[hi]->fieldF68) {
            IntSwap((int*)arr, mid, hi);
        }
        j = hi - 1;
        IntSwap((int*)arr, mid, j);
        i = lo;
        pivot = arr[j]->fieldF68;
        for (;;) {
            while (arr[++i]->fieldF68 < pivot) {
            }
            while (arr[--j]->fieldF68 > pivot) {
            }
            if (j < i) {
                break;
            }
            IntSwap((int*)arr, i, j);
        }
        IntSwap((int*)arr, i, hi - 1);
        fn_80027158(arr, lo, j);
        fn_80027158(arr, i + 1, hi);
    }
}

// 0x800270AC: depth-sort an array of light pointers (quick sort pass, then insertion sort)
void LightsSort(Actor** arr, int n) {
    int i;
    int j;
    Actor* x;
    float key;
    n--;
    fn_80027158(arr, 0, n);
    for (i = 1; i <= n; i++) {
        x = arr[i];
        key = x->fieldF68;
        for (j = i; j > 0 && arr[j - 1]->fieldF68 > key; j--)
            arr[j] = arr[j - 1];
        arr[j] = x;
    }
}

// 0x8002756C (called from another unit under this placeholder name; ActorDebugDrawAll): debug draw of every flagged actor (sphere + bone box)
extern "C" void fn_8002756C() {
    int i;
    if (lbl_804D429C != 0) {
        for (i = 0; i < lbl_804D4288; i++) {
            if (lbl_804D4280[i].flags & 2) {
                u8 r = (u8)(int)(255.0f * lbl_804D4280[i].color[0]);
                u8 g = (u8)(int)(255.0f * lbl_804D4280[i].color[1]);
                u8 b = (u8)(int)(255.0f * lbl_804D4280[i].color[2]);
                float rad = (lbl_804D4280[i].radius > 100.0f) ? lbl_804D4280[i].radius : 100.0f;
                Vec3 box[2];     // min, max
                Mtx34 m;
                DebugDrawSphere(lbl_804D4280[i].sphere[0], lbl_804D4280[i].sphere[1],
                                lbl_804D4280[i].sphere[2], rad, r, g, b, 100);
                fn_8016D864(box, lbl_804D4280[i].boundsMin);
                ActorGetMatrix(&m, &lbl_804D4280[i]);
                DebugDrawBoneBox(box, &m, r, g, b);
            }
        }
    }
}

static inline void ActiveListRebuild() {
    int j;
    lbl_804D428C = 0;
    lbl_804D4294 = 0;
    lbl_804D4290 = 0;
    if (lbl_804D4280 != 0) {
        for (j = 0; j < lbl_804D4288; j++) {
            Actor* o = &lbl_804D4280[j];
            if ((o->flags & 2) && o->owner == 0) {
                lbl_803DE1D8[lbl_804D428C] = o;
                lbl_803DE1D8[lbl_804D428C]->fieldF68 = 0.0f;
                lbl_804D428C++;
            }
        }
    }
    lbl_804D4294 = lbl_804D428C;
}

// 0x80027690 (called from other units under this placeholder name)
extern "C" void fn_80027690(int id) {
    if (lbl_804D4280 != 0 && id != -1 && (int)((u32)id >> 24) == 0xC) {
        int idx = id & 0xFFFFFF;
        fn_8021284C(lbl_804D4280[idx].id);
        if (lbl_804D4280[idx].owner != 0)
            ActorUnlinkOwnerObjects(&lbl_804D4280[idx]);
        lbl_804D4280[idx].flags &= ~6;
        if (lbl_804D4280[idx].owner == 0)
            ActiveListRebuild();
    }
}

// 0x800277B0 (called from other units under this placeholder name): move/recolour a light
extern "C" void fn_800277B0(int id, float* pos, float* color, int* delay) {
    fn_800277E0(id, pos, pos, color, delay, 0);
}

// 0x800277E0: update an existing light (called from other units under this placeholder name)
// Copy an RGBA colour. Inline: retail computes both array addresses once, then copies the four floats.
static inline void ColorCopy(float* dst, const float* src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

extern "C" void fn_800277E0(int id, float* pos, void* pos2, float* color, int* delay, float* extra) {
    int idx;
    if (lbl_804D4280 != 0 && (int)((u32)id >> 24) == 0xC) {
        idx = id & 0xFFFFFF;
        if (idx >= 0x20)
            return;
        {
            Actor* a = &lbl_804D4280[idx];
            if (pos != 0) {
                a->ipos[0] = (int)pos[0];
                a->ipos[1] = (int)pos[1];
                a->ipos[2] = (int)pos[2];
                a->flags |= 0x60000000;
            }
            if (pos2 != 0) {
                fn_80029F4C(a, pos2);
                a->flags |= 0x60000000;
            }
            if (color != 0) {
                a->color[0] = color[0];
                a->color[1] = color[1];
                a->color[2] = color[2];
                a->color[3] = color[3];
                a->flags |= 0x20000000;
            }
            if (delay != 0) {
                a->field74 = a->field104 = (float)*delay;
                a->flags |= 0x60000000;
            }
            if (extra != 0) {
                a->field78 = *extra;
                a->flags |= 0x20000000;
            }
            {
                Actor* b = &lbl_804D4280[idx];
                if (b->owner == 0) {
                    LightRender* r = &lbl_804D4284[idx];
                    float luma = GfxLuma(b->color);
                    r->scaled[0] = b->dir[0] * luma;
                    r->scaled[1] = b->dir[1] * luma;
                    r->scaled[2] = b->dir[2] * luma;
                    ColorCopy(lbl_804D4284[idx].color, lbl_804D4280[idx].color);
                    ActiveListRebuild();
                    a->flags &= 0x9FFFFFFF;
                }
            }
        }
    }
}

// forward declaration (defined at 0x80027A8C below)
extern "C" int fn_80027A8C(float spread, int owner, float* pos, void* pos2, float* color, int delay, u32 flags);

// 0x80027A58 (called from other units under this placeholder name)
extern "C" int fn_80027A58(int owner, float* pos, float* color, int delay, int flags) {
    return fn_80027A8C(180.0f, owner, pos, pos, color, delay, flags);
}

extern "C" int fn_80027A8C(float spread, int owner, float* pos, void* pos2, float* color, int delay, u32 flags) {
    int i;
    if (lbl_804D4280 != 0) {
        for (i = 0; i < 0x20; i++) {
            if ((lbl_804D4280[i].flags & 4) == 0) {
                lbl_804D4280[i].flags = flags | 6;
                lbl_804D4280[i].owner = owner;
                ColorCopy(lbl_804D4280[i].color, color);
                lbl_804D4280[i].field74 = (float)delay;
                lbl_804D4280[i].field78 = spread;
                lbl_804D4280[i].field1BC = 0;
                lbl_804D4280[i].field1C0 = 0;
                lbl_804D4280[i].fieldF8 = 0.0f;
                lbl_804D4280[i].radius = 0.0f;
                lbl_804D4280[i].field100 = 0.0f;
                lbl_804D4280[i].field104 = (float)delay;
                {
                    Actor* a = &lbl_804D4280[i];

                    a->ipos[0] = (int)pos[0];
                    a->ipos[1] = (int)pos[1];
                    a->ipos[2] = (int)pos[2];
                }
                fn_80029F4C(&lbl_804D4280[i], pos2);
                fn_80028A98(i);
                if (lbl_804D4280[i].owner == 0)
                    ActiveListRebuild();
                return (i & 0xFFFFFF) | 0xC000000;
            }
        }
        return -1;
    }
    return -1;
}

// 0x80027CD8: queue one light for an object at `target`: near lights get their attenuated colour and
// direction and go to the active list, the others to the far list
extern "C" void fn_80027CD8(Actor* a, const Vec3* target, int mask) {
    if (lbl_804D4280 != 0 && !(a->flags & 0x80000000)) {
        int need = mask | 2;
        if (need == (int)(need & a->flags)) {
            LightRender* r = &lbl_804D4284[a - lbl_804D4280];
            if (lbl_804D428C < 0x80) {
                Vec3 d;
                float len;

                d.x = target->x - a->sphere[0];
                d.y = target->y - a->sphere[1];
                d.z = target->z - a->sphere[2];
                len = VecNormalize(&d, &d);
                if ((need & 1) || len < 1.5f * a->field74) {
                    float falloff = 1.0f - len * r->invRadius;
                    float spot;
                    float dist;
                    float scale;

                    if (a->owner == 2) {
                        spot = 1.0f - fn_800A109C(d.x * a->dir[0] + d.y * a->dir[1] + d.z * a->dir[2]) * r->invCone;
                    } else {
                        spot = 1.0f;
                    }
                    a->fieldF68 = 1.0f - r->luma * falloff;
                    dist = Clamp(falloff, 0.0f, 1.0f);
                    spot = Clamp(spot, 0.0f, 1.0f);
                    scale = spot * (r->luma * dist);
                    r->scaled[0] = d.x * scale;
                    r->scaled[1] = d.y * scale;
                    r->scaled[2] = d.z * scale;
                    r->color[0] = a->color[0] * dist;
                    r->color[1] = a->color[1] * dist;
                    r->color[2] = a->color[2] * dist;
                    r->color[3] = a->color[3] * dist;
                    a->flags |= 0x80000000;
                    lbl_803DE1D8[lbl_804D428C++] = a;
                } else if (lbl_804D4290 < 0x80) {
                    a->flags |= 0x80000000;
                    lbl_803DE3D8[lbl_804D4290++] = a;
                }
            }
        }
    }
}

// 0x80027FD8: after a frame, drop the 0x80000000 flag of the lights queued this frame
void LightsClearPending() {
    int i;
    for (i = lbl_804D4294; i < lbl_804D428C; i++)
        lbl_803DE1D8[i]->flags &= 0x7FFFFFFF;
    lbl_804D428C = lbl_804D4294;
    for (i = 0; i < lbl_804D4290; i++)
        lbl_803DE3D8[i]->flags &= 0x7FFFFFFF;
    lbl_804D4290 = 0;
}

// 0x80028060: recompute all lights and rebuild the active list
int LightsRefresh() {
    if (lbl_804D4280 != 0) {
        int i;
        for (i = 0; i < lbl_804D4288; i++)
            fn_80028A98(i);
        ActiveListRebuild();
    }
    return 1;
}

static inline bool ActorShouldUpdate(Actor* a) {
    bool r = false;
    if (a != 0) {
        if ((a->actorFlags & 0x40) || (a->actorFlags & 1) || (int)(a->id >> 24) == 0xC)
            r = true;
    }
    return r;
}

void LightsLoad(int type, void* data, int size, void* ctx);
void LightMsg(int id, int msg, void* data, void* ctx);
int LightMsgNone(int id, int msg, void* data, void* ctx);

// 0x80028140: init the light system and register its message/chunk handlers
int LightsInit() {
    lbl_804D4280 = 0;
    lbl_804D4288 = 0;
    fn_80026680(0xC, LightsLoad, 0);
    fn_80026660(0xC, (MsgHandler)LightMsg, 0);
    fn_80026660(0x3A, LightMsgNone, 0);
    lbl_804D4298 = 0;
    return 1;
}

// 0x800281B0: per-frame update of every actor
int ActorsUpdate(float dt) {
    int i;
    for (i = 0; i < lbl_804D4288; i++) {
        Actor* a = &lbl_804D4280[i];
        if (a->actorFlags & 0x400) {
            a->actorFlags &= ~0x400;
        } else {
            if (ActorShouldUpdate(a))
                fn_8002828C(dt, a, 0, 0);
        }
    }
    lbl_804D4298 += (int)dt;
    return 1;
}

// 0x8002828C: per-frame update of one light: run its timed effects, follow its bone or placement, and refresh
// its render record
extern "C" int fn_8002828C(float dt, Actor* a, int unused, PlaceF* place) {
    if (a->flags & 2) {
        int index = a - lbl_804D4280;
        if (index < 0 || index >= lbl_804D4288) {
            return 0;
        }
        if (!(a->actorFlags & 0x20000)) {
            dt *= fn_802A2080();
        }
        if (a->flags & 0x400) {
            if (dt >= a->unk94) {
                a->color[0] = a->targetColor[0];
                a->color[1] = a->targetColor[1];
                a->color[2] = a->targetColor[2];
                a->color[3] = a->targetColor[3];
                a->flags &= ~0x400;
            } else {
                float t = dt / a->unk94;
                a->color[0] += (a->targetColor[0] - a->color[0]) * t;
                a->color[1] += (a->targetColor[1] - a->color[1]) * t;
                a->color[2] += (a->targetColor[2] - a->color[2]) * t;
                a->color[3] += (a->targetColor[3] - a->color[3]) * t;
                a->unk94 -= dt;
            }
            a->flags |= 0x20000000;
        }
        if (a->flags & 0x800) {
            if (dt >= a->unk84) {
                a->field74 = a->unk88;
                a->flags &= ~0x800;
            } else {
                a->field74 += (a->unk88 - a->field74) * dt / a->unk84;
                a->unk84 -= dt;
            }
            a->flags |= 0x60000000;
        }
        if (a->flags & 0x1000) {
            if (dt >= a->unk8C) {
                a->field78 = a->unk90;
                a->flags &= ~0x1000;
            } else {
                a->field78 += (a->unk90 - a->field78) * dt / a->unk8C;
                a->unk8C -= dt;
            }
            a->flags |= 0x60000000;
        }
        if (a->flags & 0x40) {
            float s = fn_80017084((float)lbl_804D4298 * a->rate / 4096.0f + (float)(a->index << 11));
            float k;
            if (a->flags & 0x2000) {
                k = (s <= 0.0f) ? 0.0f : 1.0f;
            } else {
                k = 0.01f * a->level + 0.5f * (1.0f + s) * (0.01f * (a->maxLevel - a->level));
            }
            a->color[0] = a->savedColor[0] * k;
            a->color[1] = a->savedColor[1] * k;
            a->color[2] = a->savedColor[2] * k;
            a->color[3] = 1.0f;
            a->flags |= 0x20000000;
        }
        if (a->unk7C != -1 && (fn_800913EC(a->unk7C, 0, dt), fn_8008EA9C(a->unk7C, 0)) != 0) {
            Mtx34 m;
            PlaceF bone;
            AnimApply(a->unk7C, (char*)a->bone, 0, 1);
            BoneGetMatrix((Mtx34*)&bone, a->bone);
            bone.pos.x = a->bonePos.x;
            bone.pos.y = a->bonePos.y;
            bone.pos.z = a->bonePos.z;
            if (a->flags & 0x100) {
                if (place != 0) {
                    a->offset = *place;
                }
                // m is never set and its result is never read; retail does the same.
                fn_8009FC6C(&m, &m, (Mtx34*)&a->offset);
            }
            PlacementToMatrix((Mtx34*)a, &bone);
            a->flags |= 0x60000000;
        } else if (place != 0) {
            PlacementToMatrix((Mtx34*)a, place);
            a->flags |= 0x60000000;
        }
        if (a->flags & 0x20000000) {
            a->flags &= ~0x20000000;
            {
                Actor* b = &lbl_804D4280[index];
                LightRender* r = &lbl_804D4284[index];
                b->field78 = Clamp(b->field78, 0.0f, 90.0f);
                if (b->field78 > 0.0f) {
                    r->invCone = 1.0f / b->field78;
                } else {
                    r->invCone = 1.0f;
                }
            }
            {
                LightRender* r = &lbl_804D4284[index];
                r->luma = GfxLuma(lbl_804D4280[index].color);
            }
            {
                Actor* b = &lbl_804D4280[index];
                LightRender* r = &lbl_804D4284[index];
                r->params.type = b->owner;
                r->params.radius = b->field74;
                r->params.cone = b->field78;
                r->params.flag = (b->flags >> 7) & 1;
                r->params.color[0] = b->color[0];
                r->params.color[1] = b->color[1];
                r->params.color[2] = b->color[2];
                r->params.color[3] = b->color[3];
                r->params.pos[0] = b->sphere[0];
                r->params.pos[1] = b->sphere[1];
                r->params.pos[2] = b->sphere[2];
                r->params.dir[0] = b->dir[0];
                r->params.dir[1] = b->dir[1];
                r->params.dir[2] = b->dir[2];
            }
            if (a->flags & 0x40000000) {
                int aim[3];
                int radius;

                a->sphere[0] = (float)a->ipos[0];
                a->sphere[1] = (float)a->ipos[1];
                a->sphere[2] = (float)a->ipos[2];
                ActorAim(aim, a, 2);
                aim[0] = -aim[0];
                aim[1] = -aim[1];
                aim[2] = -aim[2];
                a->dir[0] = 0.000244140625f * aim[0];
                a->dir[1] = 0.000244140625f * aim[1];
                a->dir[2] = 0.000244140625f * aim[2];
                if (lbl_804D4280[index].field74 > 0.0f) {
                    lbl_804D4284[index].invRadius = 1.0f / lbl_804D4280[index].field74;
                } else {
                    lbl_804D4284[index].invRadius = 1.0f;
                }
                radius = (int)a->field74;
                switch (a->owner) {
                    case 1:
                        a->boundsMin[0] = a->boundsMin[1] = a->boundsMin[2] = -radius;
                        a->boundsMax[0] = a->boundsMax[1] = a->boundsMax[2] = radius;
                        break;
                    case 2: {
                        int width = (int)(a->field74 * fn_800A1394(a->field78));
                        a->boundsMin[0] = a->boundsMin[1] = -width;
                        a->boundsMin[2] = -radius;
                        a->boundsMax[0] = a->boundsMax[1] = width;
                        a->boundsMax[2] = 0;
                        break;
                    }
                }
                ActorRelinkOwners(a);
            }
        }
    }
    return 1;
}

// 0x800289F8: free the light arrays
void LightsShutdown() {
    lbl_804D4280 = 0;
    lbl_804D4288 = 0;
    if (lbl_804D4284 != 0) {
        VFree(lbl_804D4284);
        lbl_804D4284 = 0;
    }
}

// 0x80028A38: send message 0x800 to every light
void LightsBroadcast() {
    int i;
    int data[2];
    for (i = 0; i < lbl_804D4288; i++) {
        data[1] = 0;
        SendMsg((i & 0xFFFFFF) | 0xC000000, 0x800, data);
    }
}

// 1 / value, or 1 when the value is not positive.  Retail passes both addresses (fn_80028A98).
static inline void SetInverse(float* out, float* value) {
    if (*value > 0.0f) {
        *out = 1.0f / *value;
    } else {
        *out = 1.0f;
    }
}

// 0x80028A98: derive everything of one light from its record
extern "C" void fn_80028A98(int index) {
    Actor* a = &lbl_804D4280[index];
    int aim[3];
    int radius;
    int model;

    a->sphere[0] = (float)a->ipos[0];
    a->sphere[1] = (float)a->ipos[1];
    a->sphere[2] = (float)a->ipos[2];
    ActorAim(aim, a, 2);
    aim[0] = -aim[0];
    aim[1] = -aim[1];
    aim[2] = -aim[2];
    a->dir[0] = 0.000244140625f * aim[0];
    a->dir[1] = 0.000244140625f * aim[1];
    a->dir[2] = 0.000244140625f * aim[2];
    radius = (int)a->field74;
    switch (a->owner) {
        case 1:
            a->boundsMin[0] = a->boundsMin[1] = a->boundsMin[2] = -radius;
            a->boundsMax[0] = a->boundsMax[1] = a->boundsMax[2] = radius;
            break;
        case 2: {
            int width = (int)(a->field74 * fn_800A1394(a->field78));
            a->boundsMin[0] = a->boundsMin[1] = -width;
            a->boundsMin[2] = -radius;
            a->boundsMax[0] = a->boundsMax[1] = width;
            a->boundsMax[2] = 0;
            break;
        }
    }
    {
        Actor* b = &lbl_804D4280[index];
        Placement placement = *(Placement*)b;
        ActorFn8002378C(b, (index & 0xFFFFFF) | 0xC000000, &placement, fn_80029080, b->boundsMin,
                        b->boundsMin, 0);
    }
    if ((a->flags & 2) && a->owner != 0) {
        ActorFn800231A8(a);
        ActorRelinkOwners(a);
    }
    lbl_804D4280[index].unk7C = -1;
    model = AssetFind(0xFFFFFFFF, a->field1BC);
    int anim = AssetFind(0xF1754BF2, a->field1C0);
    fn_80212814(a->id, model, anim, 1, 0, 0);
    {
        LightRender* r = &lbl_804D4284[index];
        r->luma = GfxLuma(lbl_804D4280[index].color);
    }
    SetInverse(&lbl_804D4284[index].invRadius, &lbl_804D4280[index].field74);
    {
        Actor* b = &lbl_804D4280[index];
        LightRender* r = &lbl_804D4284[index];
        b->field78 = Clamp(b->field78, 0.0f, 90.0f);
        if (b->field78 > 0.0f) {
            r->invCone = 1.0f / b->field78;
        } else {
            r->invCone = 1.0f;
        }
    }
    {
        LightRender* r = &lbl_804D4284[index];
        Actor* b = &lbl_804D4280[index];
        float luma = GfxLuma(b->color);
        r->scaled[0] = b->dir[0] * luma;
        r->scaled[1] = b->dir[1] * luma;
        r->scaled[2] = b->dir[2] * luma;
        ColorCopy(lbl_804D4284[index].color, lbl_804D4280[index].color);
    }
    {
        Actor* b = &lbl_804D4280[index];
        LightRender* r = &lbl_804D4284[index];
        r->params.type = b->owner;
        r->params.radius = b->field74;
        r->params.cone = b->field78;
        r->params.flag = (b->flags >> 7) & 1;
        r->params.color[0] = b->color[0];
        r->params.color[1] = b->color[1];
        r->params.color[2] = b->color[2];
        r->params.color[3] = b->color[3];
        r->params.pos[0] = b->sphere[0];
        r->params.pos[1] = b->sphere[1];
        r->params.pos[2] = b->sphere[2];
        r->params.dir[0] = b->dir[0];
        r->params.dir[1] = b->dir[1];
        r->params.dir[2] = b->dir[2];
    }
    if (!SelectionSetTest(a->selection)) {
        ActorRefreshHostState(a, 0);
        ObjSendC00(a, 0);
    }
}

// 0x80028F2C: chunk loader for type 0xF: the light array
void LightsLoad(int type, void* data, int size, void* ctx) {
    char* base = (char*)data;
    void* hdr = (size > 0) ? data : 0;
    FileFlushBuffer(hdr, 0x10);
    if (*(int*)hdr == 0xF) {
        int i;
        lbl_804D4288 = ((int*)hdr)[1];
        lbl_804D4280 = (Actor*)(Fits(size - 0x10, lbl_804D4288 * 0x1C8) ? base + 0x10 : 0);
        lbl_804D4284 = (LightRender*)VAlloc(lbl_804D4288 * 0x64);
        for (i = 0; i < lbl_804D4288; i++) {
            FileFlushBuffer(&lbl_804D4280[i], 0x50);
            FileFlushBuffer((char*)&lbl_804D4280[i] + 0x50, 0x178);
            lbl_804D4284[i].params.handle = fn_80112188(&lbl_804D4284[i].params);
        }
    }
}

// 0x80029040
int LightMsgNone(int id, int msg, void* data, void* ctx) {
    return 0;
}

// 0x80029048: light message handler: fetch the light record, then process the message
void LightMsg(int id, int msg, void* data, void* ctx) {
    *(Actor**)data = &lbl_804D4280[id];
    fn_80029080(msg, data);
}

// Remember a light's colour and reset its level before a colour effect. Inline: retail repeats the whole
// block for both effect messages.
static inline void LightColorSave(Actor* a) {
    a->level = 0;
    a->maxLevel = 100;
    a->rate = 64.0f;
    a->index = a - lbl_804D4280;
    a->savedColor[0] = a->color[0];
    a->savedColor[1] = a->color[1];
    a->savedColor[2] = a->color[2];
    a->savedColor[3] = a->color[3];
}

// Undo a colour effect; repeated in retail for both effect messages.
static inline void LightColorRestore(Actor* a) {
    if (a->flags & 0x40) {
        a->color[0] = a->savedColor[0];
        a->color[1] = a->savedColor[1];
        a->color[2] = a->savedColor[2];
        a->color[3] = a->savedColor[3];
        a->flags &= ~0x2040;
    }
}

// 0x80029080: light message handler (the record is chosen by LightMsg)
extern "C" int fn_80029080(int msg, void* data) {
    LightMsgData* m = (LightMsgData*)data;
    int result;

    if (lbl_804D4280 == 0) {
        return 0;
    }
    Actor* a = m->light;
    int handle = ((a - lbl_804D4280) & 0xFFFFFF) | 0x0C000000;
    switch (msg) {
        case 0x400: {
            int index = a - lbl_804D4280;
            if (index < 0 || index >= lbl_804D4288) {
                return 0;
            }
            m->value = handle;
            m->arg = 1;
            m->m.v.f[0] = 1.0f;
            m->m.v.f[1] = 1.0f;
            m->m.v.i[2] = 0;
            m->m.angles.x = 0;
            return 1;
        }
        case 0x411:
        case 0x412:
            if (a != 0) {
                m->placement10 = *(Placement*)a;
                return 1;
            }
            return 0;
        case 0x413:
            if (a != 0) {
                *(Placement*)a = *m->placement;
                a->flags |= 0x60000000;
                return 1;
            }
            return 0;
        case 0x414:
            fn_8002828C(m->dt, a, 0, m->place);
            m->light->actorFlags |= 0x400;
            return 1;
        case 0x3409:
            return fn_800298B4((LightSetMsg*)data);
        case 0x3000:
            a->actorFlags |= 1;
            return 1;
        case 0x3001:
            a->actorFlags &= ~1;
            return 1;
        case 0:
            if (a->flags & 0x10) {
                DebugDrawSphere(a->sphere[0], a->sphere[1], a->sphere[2], a->field104,
                                (int)(256.0f * a->color[0]), (int)(256.0f * a->color[1]),
                                (int)(256.0f * a->color[2]), 0x60);
            }
            return 1;
        case 1:
        case 2:
            return 0;
        case 0xC04:
        case 0xC09:
        case 0xC0D:
        case 0xC10:
        case 0xC11:
        case 0xC12:
            return 1;
        case 0xC00:
            if (m->value != 0) {
                if (!(a->flags & 2)) {
                    a->flags |= 2;
                    if (a->owner != 0) {
                        ActorFn80022D98(a, 1);
                    } else {
                        ActiveListRebuild();
                    }
                }
            } else {
                if (a->flags & 2) {
                    a->flags &= ~2;
                    if (a->owner != 0) {
                        ActorFn80022D98(a, 0);
                    } else {
                        ActiveListRebuild();
                    }
                }
            }
            if (ActorIsActive(a)) {
                ActorRelinkOwners(a);
            }
            return 1;
        case 0xC15:
            a->targetColor[0] = m->color[0] * (1.0f / 255.0f);
            a->targetColor[1] = m->color[1] * (1.0f / 255.0f);
            a->targetColor[2] = m->color[2] * (1.0f / 255.0f);
            a->targetColor[3] = m->color[3] * (1.0f / 255.0f);
            if (!(a->flags & 0x400)) {
                a->flags |= 0x400;
                a->unk94 = 0.0f;
            }
            return 1;
        case 0x41D:
            return fn_80029A88((LightPropertyMsg*)data);
        case 0x41E:
            switch (m->value) {
                case 0x7C18FE9E:
                    m->arg = AssetFind(0xFFFFFFFF, a->asset);
                    return 1;
                case 0xCD52CF56:
                    m->arg = a->actorFlags & 0x20000;
                    return 1;
                default:
                    return 0;
            }
        case 0x41A:
            m->value = AssetFind(0xFFFFFFFF, a->asset);
            return 1;
        case 0x415:
            if (m->value != -1) {
                if (m->arg != 0) {
                    Vec3 euler;
                    Mtx34 rot;
                    euler.z = 0.0f;
                    euler.x = 90.0f;
                    euler.y = 0.0f;
                    MtxSetEuler(&rot, &euler);
                    Mtx34* mtx = &m->mtx;
                    fn_8009FC6C(mtx, mtx, &rot);
                    fn_802127A0(a->id, m->value, m->from, mtx, 1, 0, 0);
                } else {
                    fn_80212814(a->id, m->value, m->from, 1, 0, 0);
                }
            } else {
                fn_8021284C(a->id);
            }
            break;
        case 0xC07: {
            if (m->value & 4) {
                LightPlaceQuery query;
                query.bone = -1;
                if (SendMsg(m->from, 0x402, &query) == 0) {
                    return 0;
                }
                *(Placement*)a = query.place;
            }
            if (m->value & 2) {
                IVec3 angles;
                VecSwapXY(&angles, &m->m.angles);
                fn_8009F028(a, &angles);
            }
            if (m->value & 1) {
                a->ipos[0] = m->m.v.i[0];
                a->ipos[1] = m->m.v.i[1];
                a->ipos[2] = m->m.v.i[2];
            }
            a->flags |= 0x60000000;
            return 1;
        }
        default:
            result = fn_800C5210(handle, msg, data);
            if (result != 0) {
                return result;
            }
            result = fn_80084540(handle, msg, data, &result);
            return result != 0 ? result : 0;
    }
}

// 0x800298B4: message: set one basic property of a light
extern "C" int fn_800298B4(LightSetMsg* msg) {
    Actor* a = msg->light;
    int index = a - lbl_804D4280;

    if (index < 0 || index >= lbl_804D4288) {
        return 0;
    }
    switch ((u16)msg->field) {
        case 1:
            a->ipos[0] = (int)msg->pos.x;
            a->ipos[1] = (int)msg->pos.y;
            a->ipos[2] = (int)msg->pos.z;
            a->flags |= 0x60000000;
            break;
        case 2:
            fn_80029F4C(a, &msg->pos);
            a->flags |= 0x60000000;
            break;
        case 4:
            a->color[0] = (1.0f / 255.0f) * msg->color[0];
            a->color[1] = (1.0f / 255.0f) * msg->color[1];
            a->color[2] = (1.0f / 255.0f) * msg->color[2];
            a->color[3] = (1.0f / 255.0f) * msg->color[3];
            a->flags |= 0x20000000;
            break;
        case 0x10:
            a->field74 = a->field104 = msg->value;
            a->flags |= 0x60000000;
            break;
        case 0x20:
            a->field78 = msg->value;
            a->flags |= 0x60000000;
            break;
    }
    return 1;
}

// 0x80029A88: message: set a named property of a light
extern "C" int fn_80029A88(LightPropertyMsg* msg) {
    Actor* a = msg->light;

    switch (msg->hash) {
        case 0x9A6E9C08:
            a->unk94 = (float)msg->value;
            a->flags |= 0x400;
            return 1;
        case 0x8FA16092:
            a->unk88 = (float)msg->value;
            if (!(a->flags & 0x800)) {
                a->unk84 = 0.0f;
                a->flags |= 0x800;
            }
            return 1;
        case 0xCD52CF56:
            if ((u32)msg->value != 0) {
                a->actorFlags |= 0x20000;
            } else {
                a->actorFlags &= ~0x20000;
            }
            return 1;
        case 0x4FC44E17:
            a->unk84 = (float)msg->value;
            a->flags |= 0x800;
            return 1;
        case 0x3B880B3:
            a->unk90 = (float)msg->value;
            if (!(a->flags & 0x1000)) {
                a->unk8C = 0.0f;
                a->flags |= 0x1000;
            }
            return 1;
        case 0xAFB11178:
            a->unk8C = (float)msg->value;
            a->flags |= 0x1000;
            return 1;
        case 0xFCC8CDD8:
            if (msg->value == 0) {
                LightColorRestore(a);
            } else {
                a->flags |= 0x40;
                a->flags &= ~0x2000;
                LightColorSave(a);
            }
            return 1;
        case 0x9942AC41:
            if (msg->value == 0) {
                LightColorRestore(a);
            } else {
                a->flags |= 0x2040;
                LightColorSave(a);
            }
            return 1;
        case 0xAD8DD7EA:
            a->level = Clamp(msg->value, 0, 100);
            if (a->level > a->maxLevel) {
                a->level = a->maxLevel;
            }
            return 1;
        case 0xAD8DD6FC:
            a->maxLevel = Clamp(msg->value, 0, 100);
            if (a->maxLevel < a->level) {
                a->maxLevel = a->level;
            }
            return 1;
        case 0x42F4E28:
            a->rate = (float)msg->value;
            return 1;
        case 0x42FCFB9:
            a->index = msg->value;
            return 1;
        default:
            return 0;
    }
}

// 0x80029F4C: point a light along `dir` (without a direction, or for type 1, only reset its matrix)
extern "C" void fn_80029F4C(Actor* a, void* dir) {
    Mtx34 m;
    Vec3 axis;
    Vec3 right;
    Vec3 up;

    if (dir == 0 || a->owner == 1) {
        IVec3 pos = *(IVec3*)a->ipos;

        fn_8009F76C(a);
        *(IVec3*)a->ipos = pos;
        return;
    }
    ActorGetMatrix(&m, a);
    VecNormalize(&axis, (const Vec3*)dir);
    axis.x = -axis.x;
    axis.y = -axis.y;
    axis.z = -axis.z;
    if (0.0f != axis.y || 0.0f != axis.x) {
        right.x = axis.y;
        right.y = -axis.x;
        right.z = 0.0f;
        VecNormalize(&right, &right);
    } else {
        right.x = 1.0f;
        right.y = 0.0f;
        right.z = 0.0f;
    }
    up.z = axis.x * right.y - axis.y * right.x;
    up.y = axis.z * right.x - axis.x * right.z;
    up.x = axis.y * right.z - axis.z * right.y;
    right.x = up.y * axis.z - up.z * axis.y;
    right.z = up.x * axis.y - up.y * axis.x;
    right.y = up.z * axis.x - up.x * axis.z;
    fn_800A02C0(&m, &up, 0);
    fn_800A02C0(&m, &right, 1);
    fn_800A02C0(&m, &axis, 2);
    PlacementToMatrix((Mtx34*)a, (PlaceF*)&m);
}
