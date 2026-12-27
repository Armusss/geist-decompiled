// Actor support: owner/object links, visibility flags, collision bitsets,
// debug drawing, sphere meshes, CRC32 and allocation pools.
// Unit u_80022B10 (.text 0x8002388C-0x800265C8). Its first part (0x80022B10-0x8002388C, the actor/room
// links ending with String::GetSpan) moved to DbRoom.c on 2026-12-04 (Lead-approved): those functions read
// only DbRoom's data and __vt__6String is DbRoom's last .data object.

#include "game/types.h"

#pragma auto_inline off

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

struct Actor;

// Node of both the owner-object lists and the per-actor object list.
// word 1: high byte = owner id, low 24 bits = next node index (signed).
struct ObjNode {
    Actor* actor;
    s32 owner : 8;
    s32 next : 24;
};

struct Owner {
    u8 pad0[0x20];
    u8 shape[0x28];   // 0x20, passed to fn_80031E48
    s32 head[3];      // 0x48
    u8 pad54[0x14];
};

struct Actor {
    u8 pad00[0x30];
    void (*msgFn)(int, void*);   // 0x30
    s8 layer;                    // 0x34
    u8 pad35[3];
    u32 id;                      // 0x38
    void* model;                 // 0x3C
    void* ptr40;                 // 0x40
    s32 objIndex;                // 0x44
    s32 objIndex2;               // 0x48
    u32 flags;                   // 0x4C
};

struct Msg {
    Actor* actor;
    s32 arg;
    s32 arg2;
    s32 arg3;
};

extern "C" {
extern ObjNode* lbl_804D41EC;   // node array
extern Owner* lbl_804D41D4;     // owner array
extern s32 lbl_804D41D0;        // owner count
extern s32 lbl_804D41E8;        // free node head
extern s32 lbl_80393C50[];      // triangle corner table (8 * 3)

void fn_8009F5B0(Actor*);
void fn_8009F50C(s32* out, const s32* in);
void fn_8009F6E4(s32* out, Actor*);
int fn_80031E48(void* box, void* shape);
void fn_8001CAAC(void* a, void* b, s32 nbits, Actor* actor);
int ActorPlayAnim(u32 id, u32 anim, u32 arg);
}

// ---------------------------------------------------------------------------


extern "C" void memset(void*, int, u32);
extern "C" void* memcpy(void*, const void*, u32);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void fn_8009F76C(void*);
extern "C" int fn_800090BC(Vec3*, Vec3*, u8, u8, u8);
void DebugDrawBoneBox(Vec3*, void*, int, int, int);
extern "C" void* fn_80037B6C(int);
extern "C" u32 fn_80037230(int, u16);
SBox* ModelBoneBoxes(int model);
struct Box {
    Vec3 min;
    Vec3 max;
};
void ShortBoxToBox(Box* out, const SBox* in);

f32 DistPointLineSq(const f32* a, const f32* b, const f32* dir,
                           f32* tOut, f32* pOut) {
    f32 dy = a[1] - b[1];
    f32 dx = a[0] - b[0];
    f32 dz = a[2] - b[2];
    f32 dir0sq = dir[0] * dir[0];
    f32 dir1sq = dir[1] * dir[1];
    f32 dir2sq = dir[2] * dir[2];
    f32 den = dir0sq + dir1sq + dir2sq;
    f32 num = dir[0] * dx + dir[1] * dy + dir[2] * dz;
    f32 t = num / den;
    f32 px = dir[0] * t;
    f32 py = dir[1] * t;
    f32 pz = dir[2] * t;
    px += b[0];
    py += b[1];
    pz += b[2];
    f32 ex = a[0] - px;
    f32 ey = a[1] - py;
    f32 ez = a[2] - pz;
    if (tOut)
        *tOut = t;
    if (pOut) {
        pOut[0] = px;
        pOut[1] = py;
        pOut[2] = pz;
    }
    return ey * ey + ex * ex + ez * ez;
}

u32 OwnerGetInfo(u32 owner) {
    u32 info[6];
    info[0] = 0;
    SendMsg(owner, 0x416, info);
    return info[0];
}

void DebugDrawModelBones(int model, int count, u8* colors, int filter) {
    SBox* pos = ModelBoneBoxes(model);
    u16* idx = (u16*)fn_80037B6C(model);
    for (int i = 0; i < count; i++, pos++, idx++, colors += 0x30) {
        if (filter != -1 && filter != i)
            continue;
        Box v;
        ShortBoxToBox(&v, pos);
        u32 f = fn_80037230(model, *idx);
        if (f & 0x1000)
            DebugDrawBoneBox(&v.min, colors, 0xff, 0xff, 0);
        else if (f & 0x800)
            DebugDrawBoneBox(&v.min, colors, 0, 0xff, 0);
        else if (f & 0x2000)
            DebugDrawBoneBox(&v.min, colors, 0, 0, 0xff);
        else
            DebugDrawBoneBox(&v.min, colors, 0xff, 0xff, 0xff);
    }
}

extern "C" const float lbl_80342208[54];
extern "C" const s32 lbl_803422E0[96];

void DebugDrawSphereWire(int cr, int cg, int cb, f32 cx, f32 cy, f32 cz,
                            f32 rad) {
    Vec3 v[20];
    Vec3* p = v;
    const f32* src = lbl_80342208;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 5; j++) {
            p[j].x = cx + rad * (0.01f * src[j * 3 + 0]);
            p[j].y = cy + rad * (0.01f * src[j * 3 + 1]);
            p[j].z = cz + rad * (0.01f * src[j * 3 + 2]);
        }
        src += 15;
        p += 5;
    }
    for (int i = 0; i < 32; i++) {
        fn_800090BC(&v[lbl_803422E0[i * 3 + 0]], &v[lbl_803422E0[i * 3 + 1]], (u8)cr, (u8)cg, (u8)cb);
        fn_800090BC(&v[lbl_803422E0[i * 3 + 1]], &v[lbl_803422E0[i * 3 + 2]], (u8)cr, (u8)cg, (u8)cb);
        fn_800090BC(&v[lbl_803422E0[i * 3 + 2]], &v[lbl_803422E0[i * 3 + 0]], (u8)cr, (u8)cg, (u8)cb);
    }
}

int ActorRefreshHostState(Actor* a, int host);

struct DbgVertex {
    Vec3 p;
    f32 zero0;
    f32 zero1;
    u8 r, g, b, a;
};

struct DbgTri {
    s32 type;
    s32 unk;
    u16 i0, i1, i2;
    u16 pad;
};

struct DbgList {
    s32 field0;
    void* verts;
    void* tris;
    u16 nverts;
    u16 ntris;
};

extern "C" void fn_80044948(DbgList*);
extern "C" void fn_800A0100(void*);
extern "C" void fn_800A0094(Vec3*, Vec3*);

void DebugDrawSphere(f32 cx, f32 cy, f32 cz, f32 rad, int r, int g, int b, int a) {
    DbgTri tris[32];
    DbgVertex verts[20];
    const f32* src = lbl_80342208;
    for (int i = 0; i < 20; i++) {
        verts[i].r = (u8)r;
        verts[i].g = (u8)g;
        verts[i].b = (u8)b;
        verts[i].a = (u8)a;
        verts[i].p.x = cx + rad * (0.01f * src[i * 3 + 0]);
        verts[i].p.y = cy + rad * (0.01f * src[i * 3 + 1]);
        verts[i].p.z = cz + rad * (0.01f * src[i * 3 + 2]);
        verts[i].zero0 = 0.0f;
        verts[i].zero1 = 0.0f;
    }
    for (int i = 0; i < 32; i++) {
        tris[i].unk = 0;
        tris[i].type = -3;
        tris[i].i0 = (u16)lbl_803422E0[i * 3 + 0];
        tris[i].i1 = (u16)lbl_803422E0[i * 3 + 1];
        tris[i].i2 = (u16)lbl_803422E0[i * 3 + 2];
    }
    DbgList list;
    list.tris = tris;
    list.ntris = 32;
    list.verts = verts;
    list.nverts = 20;
    list.field0 = 0;
    fn_80044948(&list);
}

void DebugDrawBoneBox(Vec3* p, void* bonep, int cr, int cg, int cb) {
    Vec3 v[8];
    v[0].x = p[0].x;
    v[0].y = p[1].y;
    v[0].z = p[1].z;
    v[1].x = p[1].x;
    v[1].y = p[1].y;
    v[1].z = p[1].z;
    v[2].x = p[0].x;
    v[2].y = p[1].y;
    v[2].z = p[0].z;
    v[3].x = p[1].x;
    v[3].y = p[1].y;
    v[3].z = p[0].z;
    v[4].x = p[0].x;
    v[4].y = p[0].y;
    v[4].z = p[1].z;
    v[5].x = p[1].x;
    v[5].y = p[0].y;
    v[5].z = p[1].z;
    v[6].x = p[0].x;
    v[6].y = p[0].y;
    v[6].z = p[0].z;
    v[7].x = p[1].x;
    v[7].y = p[0].y;
    v[7].z = p[0].z;
    fn_800A0100(bonep);
    for (int i = 0; i < 8; i++) {
        fn_800A0094(&v[i], &v[i]);
        v[i].x += *(f32*)((u8*)bonep + 0x24);
        v[i].y += *(f32*)((u8*)bonep + 0x28);
        v[i].z += *(f32*)((u8*)bonep + 0x2c);
    }
    fn_800090BC(&v[0], &v[1], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[0], &v[2], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[0], &v[4], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[3], &v[1], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[3], &v[2], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[3], &v[7], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[5], &v[1], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[5], &v[4], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[5], &v[7], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[6], &v[2], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[6], &v[4], (u8)cr, (u8)cg, (u8)cb);
    fn_800090BC(&v[6], &v[7], (u8)cr, (u8)cg, (u8)cb);
}

// ---------------------------------------------------------------------------
// Debug axes, snapshot buffers, CRC32, bit pools and message handlers.

extern "C" void fn_800A025C(Vec3*, void*, int);
extern "C" f32 fn_800A1394(f32);
extern "C" f32 fn_800A109C(f32);
extern "C" f32 fn_800A127C(f32);
extern "C" int fn_800A1494(int);
extern "C" int fn_800A14F8(int);
extern "C" int fn_800A1624(int);
extern "C" int fn_800A1688(int);
void* VAlloc(int);
void VFree(void*);
extern "C" void fn_80026660(int, void*, int);
extern "C" int fn_80088C10(int, int, int, int, int, int, int, int);
extern "C" int fn_80088BA0(int, int, int, int, int, int, int);
extern "C" int fn_80088FB0(int, int);
extern "C" int fn_80088F0C(int, int);
extern "C" int fn_80088E68(int, int);
int Rand();
extern "C" int fn_800E0DBC(int*);
void ActorGetMatrix(Mtx34*, const Actor*);
extern "C" void fn_8016D864(void*, void*);
int ModelBoneHitBox(Box* a, Mtx34* ma, Box* b, Mtx34* mb);
int ActorAim(int*, const Actor*, int);
extern "C" int stricmp(const char*, const char*);
void DebugPrintf(const char*, ...);

static inline void DbgVecCopy(Vec3* out, const Vec3* v) {
    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
}

static inline void DbgVecScale(Vec3* out, const Vec3* v, f32 s) {
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

static inline void DbgVecAdd(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

// Inlined three times in DebugDrawAxes, once per matrix axis: the end point starts from the origin again each time.
static inline void DrawAxis(Vec3* start, Vec3* end, Vec3* dir, void* a, int axis, f32 s, int cr, int cg,
                            int cb) {
    fn_800A025C(dir, a, axis);
    DbgVecScale(dir, dir, s);
    DbgVecAdd(end, end, dir);
    fn_800090BC(start, end, (u8)cr, (u8)cg, (u8)cb);
}

void DebugDrawAxes(Vec3* p, void* a, f32 s) {
    Vec3 line[2];
    Vec3 dir;
    DbgVecCopy(&line[0], p);
    DbgVecCopy(&line[1], &line[0]);
    DrawAxis(&line[0], &line[1], &dir, a, 0, s, 255, 0, 0);
    DbgVecCopy(&line[1], p);
    DrawAxis(&line[0], &line[1], &dir, a, 1, s, 0, 255, 0);
    DbgVecCopy(&line[1], p);
    DrawAxis(&line[0], &line[1], &dir, a, 2, s, 0, 0, 255);
}

struct SkinBone {
    u8 pad0[0x10];
    Vec3 vec;        // 0x10
    u8 pad1[0x1c];
    s32 field38;     // 0x38
};

struct SkinColor {
    u8 r, g, b, a;
};

struct Skin {
    u32 f00;            // 0x00
    SkinColor color;    // 0x04
    s32 count;          // 0x08
    u32 f0C, f10;
    u32 f14[2];
    u32 f1C;
    SkinBone bones[8];  // 0x20
};

u8 lbl_803DD598[0x400];
Skin lbl_803DD998;
s32 lbl_804D2658[2] = {1, 0};

Skin* SkinBlendTint(Skin* src, int r, int g, int b, f32 t) {
    if (src) {
    t = fn_800A1394(90.0f * t);
    lbl_803DD998 = *src;
    f32 inv = 1.0f - t;
    lbl_803DD998.color.r = (u8)((f32)lbl_803DD998.color.r * inv + (f32)(u8)r * t);
    lbl_803DD998.color.g = (u8)((f32)lbl_803DD998.color.g * inv + (f32)(u8)g * t);
    lbl_803DD998.color.b = (u8)((f32)lbl_803DD998.color.b * inv + (f32)(u8)b * t);
    for (int i = 0; i < lbl_803DD998.count; i++) {
        lbl_803DD998.bones[i].vec.x *= inv;
        lbl_803DD998.bones[i].vec.y *= inv;
        lbl_803DD998.bones[i].vec.z *= inv;
        lbl_803DD998.bones[i].field38 = -1;
    }
    return &lbl_803DD998;
    }
    return 0;
}

void ActorNoOp24514() {}
void ActorNoOp24518() {}

int AuxMsgHandler32(void*, int, int*);
int AuxMsgHandler6300(int, int, int*);
int AuxAimAngle(int*);

void RegisterAuxMsgHandlers() {
    fn_80026660(0x32, (void*)AuxMsgHandler32, 0);
    fn_80026660(0x3f, (void*)AuxMsgHandler6300, 0);
}

static inline void Crc32MakeTable(void) {
    for (u32 i = 0; i < 256; i++) {
        u32 c = i;
        for (int j = 0; j < 8; j++)
            c = (c & 1) ? ((c >> 1) ^ 0xEDB88320) : (c >> 1);
        ((u32*)lbl_803DD598)[i] = c;
    }
}

u32 Crc32Compute(u8* data, int len) {
    if (lbl_804D2658[0] != 0) {
        Crc32MakeTable();
        lbl_804D2658[0] = 0;
    }
    u32 crc = 0xffffffff;
    while (len != 0) {
        s32 b = (s32)(f32)*data;
        crc = (crc >> 8) ^ ((u32*)lbl_803DD598)[(crc ^ b) & 0xff];
        data++;
        len--;
    }
    return crc ^ -1;
}

void ListRemoveFree(void* p, void** list, u32* bits, int count) {
    if (!p)
        return;
    if (list) {
        for (int i = 0; i < count; i++) {
            if (list[i] == p) {
                bits[i / 32] &= ~(1u << (i & 31));
                VFree(p);
                list[i] = 0;
            }
        }
    } else {
        VFree(p);
    }
}

inline s32 FindFreeBit(u32* bits, s32 max) {
    s32 words = max / 32 + (max % 32 != 0);
    for (s32 i = 0; i < words; i++) {
        u32 w = bits[i];
        if (w == 0xffffffff)
            continue;
        for (s32 j = 0; j < 32; j++) {
            if (!(w & (1u << j))) {
                s32 idx = j + (i << 5);
                if (idx < max)
                    return idx;
                return -1;
            }
        }
    }
    return -1;
}

void* ListAlloc(void** arr, int size, u32* bits, int max) {
    if (arr) {
        s32 found = FindFreeBit(bits, max);
        if (found == -1)
            return 0;
        arr[found] = VAlloc(size);
        if (arr[found]) {
            bits[found / 32] |= 1u << (found & 31);
            return arr[found];
        }
        return 0;
    }
    return VAlloc(size);
}

void PoolFree(void* base, void* ptr, int stride,
                                  void* bitsv) {
    u32* bits = (u32*)bitsv;
    int idx = ((u8*)base - (u8*)ptr) / stride;
    bits[idx / 32] &= ~(1 << (idx & 31));
}

void* PoolAlloc(void* pool, int stride, void* bitsv,
                                    int max) {
    u32* bits = (u32*)bitsv;
    s32 idx = FindFreeBit(bits, max);
    if (idx == -1)
        return 0;
    bits[idx / 32] |= 1u << (idx & 31);
    return (u8*)pool + idx * stride;
}

int BitsetSubset(u32* a, u32* b, int n) {
    int words = (n + 31) / 32;
    u32* pa = a;
    u32* pb = b;
    for (int i = 0; i < words; i++) {
        if ((*pa | *pb) != *pa)
            return 0;
        pa++;
        pb++;
    }
    return 1;
}

int BitsetEqual(u32* a, u32* b, int n) {
    int words = (n + 31) / 32;
    for (int i = 0; i < words; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}

void BitsetNot(u32* dst, u32* src, int n) {
    int i;
    int words = (n + 31) / 32;
    for (i = 0; i < words; i++)
        dst[i] = ~src[i];
}

static inline void BitsetZero(u32* p, int nbits) {
    int i;
    int words = (nbits + 31) / 32;
    for (i = 0; i < words; i++)
        p[i] = 0;
}

void BitsetFromIndices(u32* bits, int n, const s32* idx, int count) {
    BitsetZero(bits, n);
    for (int i = 0; i < count; i++) {
        s32 v = idx[i];
        bits[v / 32] |= 1u << (v & 31);
    }
}

s32 BitsetToIndices(s32* out, int max, u32* bits, int n) {
    s32 idx;
    s32 base;
    int i;
    int words;
    s32 count;
    int j;
    count = 0;
    base = 0;
    words = (n + 31) / 32;
    for (i = 0; i < words; i++) {
        if (*bits) {
            idx = base;
            for (j = 0; j < 32; j++) {
                if (*bits & (1u << j)) {
                    out[count] = idx;
                    if (++count >= max)
                        return count;
                }
                idx++;
            }
        }
        bits++;
        base += 32;
    }
    return count;
}

u32 BitsetAndAcc(u32* dst, u32* a, u32* b, int n) {
    int i;
    u32 acc = 0;
    int words = (n + 31) / 32;
    if (dst) {
        for (i = 0; i < words; i++) {
            dst[i] = a[i] & b[i];
            acc |= dst[i];
        }
    } else {
        for (i = 0; i < words; i++)
            acc |= a[i] & b[i];
    }
    return acc;
}

void BitsetOr(u32* dst, u32* a, u32* b, int n) {
    int i;
    int words = (n + 31) / 32;
    for (i = 0; i < words; i++)
        dst[i] = a[i] | b[i];
}

u32 BitsetXorAcc(u32* dst, u32* a, u32* b, int n) {
    int i;
    u32 acc = 0;
    int words = (n + 31) / 32;
    if (dst) {
        for (i = 0; i < words; i++) {
            dst[i] = a[i] ^ b[i];
            acc |= dst[i];
        }
    } else {
        for (i = 0; i < words; i++)
            acc |= a[i] ^ b[i];
    }
    return acc;
}

void BitsetNandClear(u32* a, u32* b, int n) {
    int i;
    int words = (n + 31) / 32;
    for (i = 0; i < words; i++) {
        u32 mask = ~(a[i] & b[i]);
        a[i] &= mask;
        b[i] &= mask;
    }
}

void BitsetClear(void* bitsv, int nbits) {
    u32* p = (u32*)bitsv;
    int i;
    int words = (nbits + 31) / 32;
    for (i = 0; i < words; i++)
        p[i] = 0;
}

void BitsetSetAll(void* bitsv, int nbits) {
    int i;
    u32* p = (u32*)bitsv;
    int words = (nbits + 31) / 32;
    for (i = 0; i < words; i++)
        p[i] = 0xffffffff;
}

void BitsetAllocIndices(u32* bits, int n, int count, s32* out) {
    s32 idx;
    int i;
    int j;
    int words;
    u32 w;
    words = (n - 1) / 32 + 1;
    for (i = 0; i < words; i++, bits++) {
        w = *bits;
        if (w == 0xffffffff)
            continue;
        idx = i * 32;
        for (j = 0; j < 32; j++) {
            if (!(w & (1u << j))) {
                *bits |= 1u << j;
                *out++ = idx;
                if (--count == 0)
                    return;
            }
            idx++;
        }
    }
}

s32 BitsetCount(u32* bits, int n, int flag) {
    u32 w;
    s32 count;
    int words;
    int remaining;
    int i;
    int nb;
    words = (n + 31) / 32;
    remaining = n;
    count = 0;
    for (i = 0; i < words; i++) {
        nb = remaining < 32 ? remaining : 32;
        w = bits[i];
        if (w != 0) {
            for (int j = 0; j < nb; j++)
                count += (w >> j) & 1;
        }
        remaining -= 32;
    }
    return flag ? count : n - count;
}

s32 BitFind(u32* bits, int n, int flag) {
    int i;
    int j;
    s32 w;
    int words;
    s32 idx;

    if (flag)
        flag = 1;
    words = n / 32 + 1;
    for (i = 0; i < words; i++) {
        w = bits[i];
        if (flag != 1 || w == 0) {
            if (w == 0xffffffff)
                continue;
        }
        for (j = 0; j < 32; j++) {
            if ((s32)(w & (1u << j)) == flag) {
                idx = i * 32 + j;
                if (idx >= n)
                    return -2;
                return idx;
            }
        }
    }
    return -1;
}

s32 BitsetFirstSet(u32* bits, int words, int n) {
    int i, j;
    s32 w;
    for (i = 0; i < words; i++) {
        w = bits[i];
        if (w != 0) {
            for (j = 0; j < 32; j++) {
                if (w & (1u << j)) {
                    s32 idx = i * 32 + j;
                    if (idx >= n)
                        return -1;
                    return idx;
                }
            }
        }
    }
    return -1;
}

s32 BitsetFirstClear(u32* bits, int words, int n) {
    int i, j;
    u32 w;
    for (i = 0; i < words; i++) {
        w = bits[i];
        if (w == 0xffffffff)
            continue;
        for (j = 0; j < 32; j++) {
            if (!(w & (1u << j))) {
                s32 idx = i * 32 + j;
                if (idx >= n)
                    return -1;
                return idx;
            }
        }
    }
    return -1;
}

void BitToggle(u32* bits, int idx) {
    int word = idx / 32;
    u32 m = 1u << (idx & 31);
    if (bits[word] & m)
        bits[word] &= ~m;
    else
        bits[word] |= m;
}

int BitTestAndClear(u32* bits, int idx) {
    int word = idx / 32;
    u32 m = 1u << (idx & 31);
    if (bits[word] & m) {
        bits[word] &= ~m;
        return 1;
    }
    return 0;
}

void BitClear(u32* bits, int idx) {
    bits[idx / 32] &= ~(1 << (idx & 31));
}

void BitsetCopy(void* dstv, void* srcv, int n) {
    u32* dst = (u32*)dstv;
    u32* src = (u32*)srcv;
    int i;
    int words = (n + 31) / 32;
    for (i = 0; i < words; i++)
        dst[i] = src[i];
}

int AuxMsgHandler6300(int unused, int msg, int* a) {
    switch (msg) {
    case 0x6300:
        fn_80088C10(a[1], a[2], a[4], a[5], a[6], a[8], a[9], a[10]);
        break;
    case 0x6301:
        fn_80088BA0(a[1], a[4], a[5], a[6], a[8], a[9], a[10]);
        break;
    case 0x6302:
        fn_80088FB0(a[1], a[2]);
        break;
    case 0x6303:
        fn_80088F0C(a[1], a[2]);
        break;
    case 0x6304:
        fn_80088E68(a[1], a[2]);
        break;
    default:
        return 0;
    }
    return 1;
}

struct Buf402 {
    s32 f0;          // 0x00
    s16 f4;          // 0x04
    u8 pad0[0xa];    // 0x06
    void* actor;     // 0x10
    u8 pad1[0x20];   // 0x14
    s32 px, py, pz;  // 0x34
};

// Request block of message 0x400: the object's handle first, the answer in the second word.
struct AuxQueryMsg {
    int actor;
    int value;
    u8 pad8[0x18];
};

int AuxMsgHandler32(void* self, int msg, int* arg) {
    switch (msg) {
    case 0x4000: {
        int range = arg[2] - arg[1];
        arg[3] = Rand() % range + arg[1];
        return 1;
    }
    case 0x4001: {
        AuxQueryMsg query;
        query.actor = arg[1];
        ((Actor*)arg[1])->msgFn(0x400, (int*)&query);
        arg[2] = query.value;
        return 1;
    }
    case 0x4003: {
        Buf402 b;
        Buf402 a;
        a.f0 = 0;
        a.f4 = 0;
        b.f0 = 0;
        b.f4 = 0;
        if (SendMsg(arg[1], 0x402, &a) && SendMsg(arg[2], 0x402, &b)) {
            int d[3];
            d[0] = a.px - b.px;
            d[1] = a.py - b.py;
            d[2] = a.pz - b.pz;
            arg[3] = fn_800E0DBC(d);
            return 1;
        }
        return 0;
    }
    case 0x4004:
        return AuxAimAngle(arg);
    case 0x4005:
        switch (arg[1]) {
        case 0x140b8:
            arg[3] = fn_800A1624(arg[2]);
            return 1;
        case 0x10567:
            arg[3] = fn_800A1688(arg[2]);
            return 1;
        case 0x14381:
            arg[3] = (int)(4096.0f * fn_800A127C(0.087890625f * (f32)arg[2]));
            return 1;
        case 0x738e3d46:
            arg[3] = fn_800A1494(arg[2]);
            return 1;
        case 0x738e01f5:
            arg[3] = fn_800A14F8(arg[2]);
            return 1;
        }
        return arg[3] = 0;
    case 0x4007: {
        Mtx34 m2;
        Mtx34 m1;
        Box box2;
        Box box1;
        AuxQueryMsg b;
        AuxQueryMsg a;
        a.actor = 0;
        b.actor = 0;
        if (SendMsg(arg[1], 0x400, &a) && SendMsg(arg[2], 0x400, &b)) {
            ActorGetMatrix(&m1, (Actor*)a.actor);
            ActorGetMatrix(&m2, (Actor*)b.actor);
            fn_8016D864(&box1, ((Actor*)a.actor)->ptr40);
            fn_8016D864(&box2, ((Actor*)b.actor)->ptr40);
            if (ModelBoneHitBox(&box1, &m1, &box2, &m2)) {
                return arg[3] = 1;
            }
        }
        return arg[3] = 0;
    }
    }
    return 0;
}

inline f32 NormVec(Vec3& v) {
    if ((__fabs(v.z) > 1.1920929e-07f) + (__fabs(v.x) > 1.1920929e-07f) +
            (__fabs(v.y) > 1.1920929e-07f) ==
        0) {
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        return 0.0f;
    }
    f32 len = v.x * v.x + v.y * v.y + v.z * v.z;
    f32 inv = __frsqrte(len);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    return __fres(len);
}

int AuxAimAngle(int* arg) {
    Buf402 a, b;
    a.f0 = 0;
    a.f4 = 0;
    b.f0 = 0;
    b.f4 = 0;
    if (!SendMsg(arg[1], 0x402, &a))
        return 0;
    if (!SendMsg(arg[2], 0x402, &b))
        return 0;
    int aim[3];
    ActorAim(aim, (Actor*)a.actor, 1);
    Vec3 v1;
    v1.x = (f32)aim[0];
    v1.y = (f32)aim[1];
    v1.z = (f32)aim[2];
    v1.z = 0.0f;
    Vec3 v2;
    v2.x = (f32)(b.px - a.px);
    v2.y = (f32)(b.py - a.py);
    v2.z = (f32)(b.pz - a.pz);
    v2.z = 0.0f;
    NormVec(v1);
    NormVec(v2);
    f32 dot = v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
    f32 cross = v1.x * v2.y - v1.y * v2.x;
    f32 ang = fn_800A109C(dot);
    if (!(cross > 0.0f))
        ang = -ang;
    arg[3] = (int)ang;
    return 1;
}

u32 lbl_804D427C;

int SelectionSetTest(u32 mask) {
    if (lbl_804D427C == 0)
        return 1;
    return (lbl_804D427C & mask) != 0;
}

struct SelSetEntry {
    char* name;
    u8 pad[0xc];
};

struct SelSetTable {
    u8 pad0[8];
    s32 count;              // 0x08
    SelSetEntry* entries;   // 0x0C
};

extern SelSetTable* lbl_804D4278;

void SelectionSetAdd(char* name) {
    for (s32 i = 0; i != lbl_804D4278->count; i++) {
        if (stricmp(lbl_804D4278->entries[i].name, name) == 0) {
            lbl_804D427C |= 1u << i;
            return;
        }
    }
    DebugPrintf("SelectionSet %s not found\n", name);
}
