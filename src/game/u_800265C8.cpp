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
// auto_inline off: retail calls fn_80026660/fn_80026680 from LightsInit and IntSwap (0x1C bytes) from
// fn_80027158 instead of inlining them, although they are defined earlier in this file.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"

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
    /*0x50*/ f32 pos[3];
    /*0x5C*/ u8 unk5C[0x68 - 0x5C];
    /*0x68*/ f32 fieldF68;
    /*0x6C*/ s32 owner;
    /*0x70*/ u32 flags;
    /*0x74*/ f32 field74;
    /*0x78*/ f32 field78;
    /*0x7C*/ u8 unk7C[0xB4 - 0x7C];
    /*0xB4*/ f32 sphere[3];
    /*0xC0*/ f32 dir[3];
    /*0xCC*/ f32 color[4];
    /*0xDC*/ u8 unkDC[0xF8 - 0xDC];
    /*0xF8*/ f32 fieldF8;
    /*0xFC*/ f32 radius;
    /*0x100*/ f32 field100;
    /*0x104*/ f32 field104;
    /*0x108*/ u8 unk108[0x1BC - 0x108];
    /*0x1BC*/ s32 field1BC;
    /*0x1C0*/ s32 field1C0;
    /*0x1C4*/ u8 unk1C4[0x1C8 - 0x1C4];
};

// Render record of one light (lbl_804D4284, 0x64 bytes each).
struct LightRender {
    /*0x00*/ u8 unk00[0x0C - 0x00];
    /*0x0C*/ f32 scaled[3];
    /*0x18*/ f32 color[4];
    /*0x28*/ u8 unk28[0x60 - 0x28];
    /*0x60*/ int unk60;
    /*0x64*/ u8 end[0];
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
}

extern "C" {
void fn_80007118(void*);
void fn_800070C0(void*);
void FileFlushBuffer(void* dst, int size);
void fn_8016D864(Vec3* out, void* in);
void fn_8021284C(u32);
void fn_80029F4C(Actor* a, void* pos);
void fn_800277E0(int id, float* pos, void* pos2, float* color, int* delay, float* extra);
void fn_80027158(Actor** arr, int lo, int hi);
void fn_8002828C(float dt, Actor* a, int b, int c);
void fn_80028A98(int index);
void fn_80029080(int msg, void* data);
extern "C" void fn_80026680(int, ChunkHandler, void*);
extern "C" void fn_80026660(int, MsgHandler, void*);
int fn_80112188(void* p);
}
void VFree(void* p);
void* VAlloc(int size);

typedef int (*FileHandlerFn)(void*, int, void*);
void FileRemoveHandler(int type, FileHandlerFn fn, void* ctx);
void FileAddHandler(int type, FileHandlerFn fn, void* ctx);
void DebugDrawSphere(int r, int g, int b, int a, float x, float y, float z, float radius);
void DebugDrawBoneBox(Vec3* pos, void* mtx, int r, int g, int b);
void ActorGetMatrix(Mtx34* m, Actor* a);
void ActorUnlinkOwnerObjects(Actor* a);
float GfxLuma(float* color);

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
    return avail > 0 && need > 0;
}

// 0x80026944: chunk loader for file type 0xB; dispatches each chunk to its handler
int ModInfoLoad(void* data, int size, void* ctx) {
    char* p = (char*)data;
    int left;
    lbl_804D4278 = (ModInfoHeader*)(Fits(size, size) ? data : 0);
    p += 0x10;
    left = size - 0x10;
    fn_80007118(&lbl_804D4278->version);
    fn_80007118(&lbl_804D4278->chunkCount);
    fn_800070C0(&lbl_804D4278->unk04);
    fn_800070C0(&lbl_804D4278->tableCount);
    if (lbl_804D4278->version == 3) {
        int bytes = lbl_804D4278->tableCount * 16;
        int i;
        ChunkEntry* e;
        int* tab;
        lbl_804D4278->tables = Fits(left, bytes) ? p : 0;
        p += bytes;
        left -= bytes;
        FileFlushBuffer(lbl_804D4278->tables, bytes);
        tab = (int*)lbl_804D4278->tables;
        for (i = 0; i != lbl_804D4278->tableCount; i++) {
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
            for (i = 0; i < lbl_804D4278->chunkCount; i++) {
                int t;
                e->data = (int)(p + e->data);
                t = e->type;
                if (t >= 0 && t < 0x1B && sChunkFn[t] != 0)
                    sChunkFn[t](t, (void*)e->data, e->size, sChunkCtx[t]);
                e++;
            }
        }
    }
    return 1;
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

// 0x80027550
void IntSwap(int* a, int i, int j) {
    int t = a[i];
    a[i] = a[j];
    a[j] = t;
}

static inline float ActorRadius(int i) { return lbl_804D4280[i].radius; }

// 0x8002756C (called from another unit under this placeholder name; ActorDebugDrawAll): debug draw of every flagged actor (sphere + bone box)
extern "C" void fn_8002756C() {
    int i;
    if (lbl_804D429C != 0) {
        for (i = 0; i < lbl_804D4288; i++) {
            if (lbl_804D4280[i].flags & 2) {
                u8 r = (u8)(int)(255.0f * lbl_804D4280[i].color[0]);
                u8 g = (u8)(int)(255.0f * lbl_804D4280[i].color[1]);
                u8 b = (u8)(int)(255.0f * lbl_804D4280[i].color[2]);
                float rad = ActorRadius(i);
                Vec3 v;
                Mtx34 m;
                rad = (rad > 100.0f) ? rad : 100.0f;
                DebugDrawSphere(r, g, b, 100, lbl_804D4280[i].sphere[0], lbl_804D4280[i].sphere[1],
                                lbl_804D4280[i].sphere[2], rad);
                fn_8016D864(&v, lbl_804D4280[i].pos);
                ActorGetMatrix(&m, &lbl_804D4280[i]);
                DebugDrawBoneBox(&v, &m, r, g, b);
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
                a->field104 = (float)*delay;
                a->field74 = (float)*delay;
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
                    lbl_804D4284[idx].color[0] = lbl_804D4280[idx].color[0];
                    lbl_804D4284[idx].color[1] = lbl_804D4280[idx].color[1];
                    lbl_804D4284[idx].color[2] = lbl_804D4280[idx].color[2];
                    lbl_804D4284[idx].color[3] = lbl_804D4280[idx].color[3];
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
                lbl_804D4280[i].color[0] = color[0];
                lbl_804D4280[i].color[1] = color[1];
                lbl_804D4280[i].color[2] = color[2];
                lbl_804D4280[i].color[3] = color[3];
                lbl_804D4280[i].field74 = (float)delay;
                lbl_804D4280[i].field78 = spread;
                lbl_804D4280[i].field1BC = 0;
                lbl_804D4280[i].field1C0 = 0;
                lbl_804D4280[i].fieldF8 = 0.0f;
                lbl_804D4280[i].radius = 0.0f;
                lbl_804D4280[i].field100 = 0.0f;
                lbl_804D4280[i].field104 = (float)delay;
                lbl_804D4280[i].ipos[0] = (int)pos[0];
                lbl_804D4280[i].ipos[1] = (int)pos[1];
                lbl_804D4280[i].ipos[2] = (int)pos[2];
                fn_80029F4C(&lbl_804D4280[i], pos2);
                fn_80028A98(i);
                if (lbl_804D4280[i].owner == 0)
                    ActiveListRebuild();
                return (i & 0xFFFFFF) | 0xC000000;
            }
        }
    }
    return -1;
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
            lbl_804D4284[i].unk60 = fn_80112188(&lbl_804D4284[i].unk28[0]);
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

// ---- Functions not drafted yet ----
// TODO (not drafted yet, 0xAC bytes at 0x800270AC)
extern "C" void fn_800270AC();
// TODO (not drafted yet, 0x3F8 bytes at 0x80027158)
// TODO (not drafted yet, 0x300 bytes at 0x80027CD8)
extern "C" void fn_80027CD8();
// TODO (not drafted yet, 0xE0 bytes at 0x80028060)
extern "C" void fn_80028060();
// TODO (not drafted yet, 0xDC bytes at 0x800281B0)
extern "C" void fn_800281B0();
// TODO (not drafted yet, 0x76C bytes at 0x8002828C)
// TODO (not drafted yet, 0x1D4 bytes at 0x800298B4)
extern "C" void fn_800298B4();
// TODO (not drafted yet, 0x4C4 bytes at 0x80029A88)
extern "C" void fn_80029A88();
