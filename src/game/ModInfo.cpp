// ModInfo.cpp (0x80037230-0x8003B98C): the real ModInfo.cpp. Its MemAlloc/MemFree calls pass __FILE__
// "ModInfo.cpp" (.rodata 0x80342490) with lines 348-394 (fn_8003B400, fn_8003B30C), so this end of the old
// ModInfo range is the file of that name; the code before 0x80037230 is u_800265C8.cpp and u_8002A274.cpp.
// The model database (lbl_804D4300): node lookup by name hash, bone counts/positions, draw slots, animation.
// Boundaries: fn_80037230 is the first function using the model database .sbss 0x804D4300-0x804D4320, which
// nothing before it touches; its .sdata2 pool 0x804D61D0-0x804D61F0 has its own FLT_MAX (0x804D61D0; the
// previous file's is 0x804D6184), 1.0f, 0.0f and int-to-float double. .bss 0x803DEA58-0x803F9A00
// (draw slots 0x803E4998) and .rodata 0x80342490 are touched only from this range.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

// Model database (lbl_804D4300) and its 0x48-byte node records; layouts are partial.
struct ModelNode {
    /*0x00*/ u8 unk00[0x18 - 0x00];
    /*0x18*/ u8 field18[0x32 - 0x18];
    /*0x32*/ u16 field32;
    /*0x34*/ u16 field34;
    /*0x36*/ u16 field36;
    /*0x38*/ u8 unk38[0x3E - 0x38];
    /*0x3E*/ u16 field3E;
    /*0x40*/ u16 boneCount;
    /*0x42*/ u16 field42;
    /*0x44*/ u8 unk44[0x46 - 0x44];
    /*0x46*/ u16 positionIndex;
};

// 0x0C-byte entry of the node tree (array30); layout partial.
struct ModelBone {
    /*0x00*/ u16 position;  // index into ModelDb::restPositions
    /*0x02*/ u16 rotation;  // index into ModelDb::restRotations
    /*0x04*/ s16 parent;
    /*0x06*/ u8 unk06[2];
    /*0x08*/ int flags;
};

// 4-byte entry of the texture tree (array2C); layout partial.
struct ModelTexNode {
    /*0x00*/ s16 unk00;
    /*0x02*/ s16 parent;
};

struct ModelDb {
    /*0x00*/ int version;
    /*0x04*/ int count;
    /*0x08*/ int count2C;
    /*0x0C*/ int field0C;          // texture ids
    /*0x10*/ u8 unk10[0x14 - 0x10];
    /*0x14*/ int boneEntryCount;
    /*0x18*/ int field18;          // node ids
    /*0x1C*/ int positionCount;
    /*0x20*/ int restPositionCount;
    /*0x24*/ int restRotationCount;
    /*0x28*/ ModelNode* nodes;
    /*0x2C*/ ModelTexNode* array2C;
    /*0x30*/ ModelBone* array30;
    /*0x34*/ SBox* boxes;
    /*0x38*/ int unk38;
    /*0x3C*/ Vec3* restPositions;
    /*0x40*/ s16* restRotations;   // x, y, z of a unit quaternion, scaled by 32767
    /*0x44*/ u16* array44;
    /*0x48*/ u16* array48;
};

// One entry of a model's pose: the argument of BoneWorldMatrix.
struct Bone {
    Quat rot;
    Vec3 pos;
};

// Per-model draw slot (lbl_803E4998, 0x70 bytes each, 0x300 slots).
struct ModelSlot {
    /*0x00*/ int model;
    /*0x04*/ int field04;
    /*0x08*/ u8 color[4];
    /*0x0C*/ u32 bitsA[8];   // one bit per node: hidden state of fn_80038230 / fn_80038474
    /*0x2C*/ u32 bitsB[8];   // fn_800388A4
    /*0x4C*/ u32 bitsC[8];   // textures with a colour in data
    /*0x6C*/ u8* data;
};

// Axis-aligned boxes; layouts as in u_8016D6BC.cpp.
struct Box {
    Vec3 min;
    Vec3 max;
};
struct IBox {
    IVec3 min;
    IVec3 max;
};
void ShortBoxToBox(Box* dst, const SBox* src);

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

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

extern "C" {
extern ModelDb* lbl_804D4300;
extern ModelSlot lbl_803E4998[];
extern Mtx34 lbl_803E19F8[];    // bone matrices
extern Mtx34 lbl_803DEA58[];    // the same after PlacementToMatrix
extern int lbl_804D4304;        // size of the loaded database
void FileFlushBuffer(void* dst, int size);
void fn_800070C0(void* p);
void fn_800070E0(void* dst, int size);
void fn_80007118(void* p);
void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
void fn_800A0030(Vec3* out, Mtx34* m, Vec3* v);
void fn_800A0168(Mtx34* dst, const Mtx34* src);
void fn_800A0094(Vec3* out, Vec3* in);     // transforms a vector by the matrix in lbl_80449068
extern PlaceF lbl_80449068;
void PSQUATMultiply(float* qa, float* qb, float* qr);
extern u32 lbl_803F9998[];
extern u8* gModInfoBits0;
extern int gModInfoBits0Size;
extern int lbl_804D4310;
extern u8* gModInfoBits1;
extern int gModInfoBits1Size;
extern int lbl_804D431C;
void* MemAlloc(int size, const char* file, int line);
void MemFree(void* p, const char* file, int line);
void* memset(void* dst, int c, unsigned long n);
int fn_8003B538(void* data, int size, void* ctx);
}
void VFree(void* p);

typedef int (*FileHandlerFn)(void*, int, void*);
void FileAddHandler(int type, FileHandlerFn fn, void* ctx);

extern "C" {
void fn_8003AE54(int count, ModelBone* bones, Mtx34* root, Vec3* positions, Quat* rotations, Mtx34* out);
}
void BoneWorldMatrix(Mtx34* out, const Bone* bone, const float* pos);
void BoneGetMatrix(Mtx34* m, void* q);
void BoneSetMatrix(void* outQuat, Mtx34* m);
void QuatRotateVec(Vec3* out, const float* q, const Vec3* v);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void Mtx34GetTranslation(Vec3* out, const Mtx34* m);
void Mtx34StoreTranslation(Mtx34* m, const Vec3* v);
extern "C" double __frsqrte(double);
extern "C" float __fres(float);
int AssetFind(u32 group, u32 name);
void* VAlloc(int size);
void BitClear(u32* bits, int bit);
void BitsetClear(void* bits, int count);
int ModelCollectTextures(u32 model, int node, u32* out, int max);
u32 ModelMeshWord(u32 model, int mesh);
int BitsetFirstClear(u32* bits, int words, int count);
void BitsetSetAll(void* bits, int count);
extern "C" int fn_80037C20(int model);

// A double whose words are set separately: the id maps are filled eight bytes at a time.
union Fill64 {
    u32 w[2];
    double d;
};

static inline void ModelMapFill(u8* map, int count) {
    double* p = (double*)map;
    Fill64 fill;

    fill.w[0] = fill.w[1] = 0xFFFFFFFF;
    for (; count != 0; count--) {
        *p++ = fill.d;
    }
}

// Cached map from texture id to the model's local index (0xFF: the model has none). Retail repeats the whole
// block in every lookup below.
static inline void ModelMapTextures(int model) {
    if (lbl_804D4310 != model) {
        lbl_804D4310 = model;
        ModelMapFill(gModInfoBits0, gModInfoBits0Size);
        if (model >= 0 && model < lbl_804D4300->count) {
            ModelNode* n = &lbl_804D4300->nodes[model];
            int count = n->field34;
            u16* ids = lbl_804D4300->array44 + n->field36;
            int i;

            for (i = 0; i < count; i++) {
                gModInfoBits0[ids[i]] = i;
            }
        }
    }
}

// The same map for the node ids.
static inline void ModelMapNodes(int model) {
    if (lbl_804D431C != model) {
        lbl_804D431C = model;
        ModelMapFill(gModInfoBits1, gModInfoBits1Size);
        if (model >= 0 && model < lbl_804D4300->count) {
            ModelNode* n = &lbl_804D4300->nodes[model];
            int count = n->boneCount;
            u16* ids = lbl_804D4300->array48 + n->field42;
            int i;

            for (i = 0; i < count; i++) {
                gModInfoBits1[ids[i]] = i;
            }
        }
    }
}

// 0x80037230: flags of the node with the given id
extern "C" int fn_80037230(int model, int id) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        if (id >= 0 && id < lbl_804D4300->field18) {
            ModelMapNodes((u16)model);
            int e = gModInfoBits1[id];
            if (e != 0xFF) {
                return lbl_804D4300->array30[n->field3E + e].flags;
            }
        }
    }
    return 0;
}

// 0x80037464: the model's texture that is used by exactly the node with the given id
int ModelNodeFind(int model, int name) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        u16* textures = lbl_804D4300->array44 + n->field36;
        u16* nodes = lbl_804D4300->array48 + n->field42;
        if (name >= 0 && name < lbl_804D4300->field18) {
            ModelMapTextures((u16)model);
            int i;
            for (i = 0; i < n->field34; i++) {
                int e = gModInfoBits0[textures[i]];
                if (e != 0xFF) {
                    u32 list[0x20];
                    if (ModelCollectTextures(idx, e, list, 0x20) == 1 && name == nodes[list[0]]) {
                        return textures[i];
                    }
                }
            }
        }
    }
    return -1;
}

// 0x800376F0: the id of the single node using a texture
extern "C" int fn_800376F0(int model, int texture) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        u16* nodes = lbl_804D4300->array48 + lbl_804D4300->nodes[idx].field42;
        if (texture >= 0 && texture < lbl_804D4300->field0C) {
            ModelMapTextures((u16)model);
            int e = gModInfoBits0[texture];
            if (e != 0xFF) {
                u32 list[0x20];
                if (ModelCollectTextures(idx, e, list, 0x20) == 1) {
                    return nodes[list[0]];
                }
            }
        }
    }
    return -1;
}

// 0x80037930: the id of a node's parent
extern "C" int fn_80037930(int model, int id) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        u16* nodes = lbl_804D4300->array48 + n->field42;
        if (id >= 0 && id < lbl_804D4300->field18) {
            ModelMapNodes((u16)model);
            int e = gModInfoBits1[id];
            if (e != 0xFF) {
                ModelBone* bone = &lbl_804D4300->array30[n->field3E + e];
                if (bone->parent != -1) {
                    return nodes[bone->parent];
                }
            }
        }
    }
    return -1;
}


// 0x80037B6C (called from other units under this placeholder name)
extern "C" s16* fn_80037B6C(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return (s16*)lbl_804D4300->array48 + lbl_804D4300->nodes[idx].field42;
    return 0;
}

// 0x80037BAC (called from another unit under this placeholder name; ModelArray44)
extern "C" s16* fn_80037BAC(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return (s16*)lbl_804D4300->array44 + lbl_804D4300->nodes[idx].field36;
    return 0;
}

// 0x80037BEC
int ModelBoneCount(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return *(u16*)((u8*)lbl_804D4300->nodes + idx * 0x48 + 0x40);
    return -1;
}

// 0x80037C20 (called from other units under this placeholder name)
extern "C" int fn_80037C20(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return *(u16*)((u8*)lbl_804D4300->nodes + idx * 0x48 + 0x34);
    return -1;
}

// 0x80037C54: the colour a draw slot gives a texture
extern "C" int fn_80037C54(u32 handle, int texture, u8* color) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300 && texture >= 0 && texture < lbl_804D4300->field0C) {
        ModelSlot* s = &lbl_803E4998[slot];
        if (s->data != 0) {
            ModelMapTextures((u16)s->model);
            int e = gModInfoBits0[texture];
            if (e != 0xFF && (s->bitsC[e / 32] & (1 << (e & 31)))) {
                u8* c = s->data + e * 4;
                color[0] = c[0];
                color[1] = c[1];
                color[2] = c[2];
                color[3] = c[3];
                return 1;
            }
        }
    }
    return 0;
}

// 0x80037EC0: set or clear the colour a draw slot gives a texture
extern "C" void fn_80037EC0(u32 handle, int texture, int set, u8 r, u8 g, u8 b, u8 a) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300 && texture >= 0 && texture < lbl_804D4300->field0C) {
        ModelSlot* s = &lbl_803E4998[slot];
        if (s->data == 0) {
            if (!set) {
                return;
            }
            s->data = (u8*)VAlloc(fn_80037C20(s->model) * 4);
        }
        if (s->data != 0) {
            ModelMapTextures((u16)s->model);
            int e = gModInfoBits0[texture];
            if (e != 0xFF) {
                if (set) {
                    s->bitsC[e / 32] |= 1 << (e & 31);
                    u8* c = s->data + e * 4;
                    c[0] = r;
                    c[1] = g;
                    c[2] = b;
                    c[3] = a;
                } else {
                    BitClear(s->bitsC, e);
                }
            }
        }
    }
}

// 0x8003819C: read the colour of a draw slot; 0 if the slot is unused
extern "C" int fn_8003819C(u32 handle, u8* color) {
    int idx = handle >> 16;
    if (idx > 0 && idx < 0x300) {
        if (lbl_803E4998[idx].field04 != 0) {
            color[0] = lbl_803E4998[idx].color[0];
            color[1] = lbl_803E4998[idx].color[1];
            color[2] = lbl_803E4998[idx].color[2];
            color[3] = lbl_803E4998[idx].color[3];
            return 1;
        }
    }
    return 0;
}

// 0x800381F8 (called from other units under this placeholder name)
extern "C" void fn_800381F8(u32 handle, int value, u8 r, u8 g, u8 b, u8 a) {
    int idx = handle >> 16;
    if (idx > 0 && idx < 0x300) {
        lbl_803E4998[idx].field04 = value;
        lbl_803E4998[idx].color[0] = r;
        lbl_803E4998[idx].color[1] = g;
        lbl_803E4998[idx].color[2] = b;
        lbl_803E4998[idx].color[3] = a;
    }
}

// 0x80038230: whether a draw slot has a node's first flag set (1 when the node does not exist)
extern "C" int fn_80038230(u32 handle, int id) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300 && id >= 0 && id < lbl_804D4300->field18) {
        ModelSlot* s = &lbl_803E4998[slot];
        ModelMapNodes((u16)s->model);
        int e = gModInfoBits1[id];
        if (e != 0xFF) {
            return s->bitsA[e / 32] & (1 << (e & 31));
        }
    }
    return 1;
}

// Sets or clears a node's bit of a draw slot; nodes with flags 0x1400 are always cleared. Inlined twice into
// fn_80038474.
static inline void ModelSlotSetNode(ModelSlot* s, int node, int value) {
    ModelBone* bones = &lbl_804D4300->array30[lbl_804D4300->nodes[s->model].field3E];
    if (bones[node].flags & 0x1400) {
        value = 0;
    }
    if (value) {
        s->bitsA[node / 32] |= 1 << (node & 31);
    } else {
        BitClear(s->bitsA, node);
    }
}

// Sets or clears every node that uses a texture; textures with bit 0x400 are always cleared. Inlined into
// ModelNodeSetup (three times) and fn_800391DC.
static inline void ModelSlotSetTexture(ModelSlot* s, int texture, int value) {
    u32 list[0x20];
    int count;
    int i;

    if (ModelMeshWord(s->model, texture) & 0x400) {
        value = 0;
    }
    count = ModelCollectTextures(s->model, texture, list, 0x20);
    for (i = 0; i < count; i++) {
        ModelSlotSetNode(s, list[i], value);
    }
}

// Records a texture's own bit and applies it to the nodes. Inlined three times into ModelNodeSetup.
static inline void ModelSlotShowTexture(ModelSlot* s, int texture, int value) {
    if (value) {
        s->bitsB[texture / 32] |= 1 << (texture & 31);
    } else {
        BitClear(s->bitsB, texture);
    }
    ModelSlotSetTexture(s, texture, value);
}

// 0x80038474: set a node's flag, optionally with all the nodes below it
extern "C" void fn_80038474(u32 handle, int id, int value, int children) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300 && id >= 0 && id < lbl_804D4300->field0C) {
        ModelSlot* s = &lbl_803E4998[slot];
        ModelNode* n = &lbl_804D4300->nodes[s->model];
        ModelBone* bone = &lbl_804D4300->array30[n->field3E];
        ModelMapNodes((u16)s->model);
        int e = gModInfoBits1[id];
        if (e != 0xFF) {
            if (!children) {
                ModelSlotSetNode(s, e, value);
            } else {
                int count = n->boneCount;
                u32 done[8];
                int i;

                BitsetClear(done, 0xFE);
                done[e / 32] |= 1 << (e & 31);
                ModelSlotSetNode(s, e, value);
                bone += e;
                for (i = e; i < count; i++, bone++) {
                    int parent = bone->parent;
                    if (parent >= 0 && (done[parent / 32] & (1 << (parent & 31)))) {
                        done[i / 32] |= 1 << (i & 31);
                        ModelSlotSetNode(s, i, value);
                    }
                }
            }
        }
    }
}

// 0x800388A4: the same query as fn_80038230 on the second set of bits, by texture id
extern "C" int fn_800388A4(u32 handle, int texture) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300 && texture >= 0 && texture < lbl_804D4300->field0C) {
        ModelSlot* s = &lbl_803E4998[slot];
        ModelMapTextures((u16)s->model);
        int e = gModInfoBits0[texture];
        if (e != 0xFF) {
            return s->bitsB[e / 32] & (1 << (e & 31));
        }
    }
    return 1;
}

// 0x80038AE8: show or hide a texture of a draw slot, optionally with all the textures below it
void ModelNodeSetup(int handle, int texture, int value, int children) {
    int slot = (u32)handle >> 16;
    if (slot > 0 && slot < 0x300 && texture >= 0 && texture < lbl_804D4300->field0C) {
        ModelSlot* s = &lbl_803E4998[slot];
        ModelMapTextures((u16)s->model);
        int e = gModInfoBits0[texture];
        if (e != 0xFF) {
            if (!children) {
                ModelSlotShowTexture(s, e, value);
            } else {
                ModelNode* n = &lbl_804D4300->nodes[s->model];
                ModelTexNode* tex = &lbl_804D4300->array2C[n->field32];
                int count = n->field34;
                u32 done[8];
                int i;

                BitsetClear(done, 0xFE);
                done[e / 32] |= 1 << (e & 31);
                ModelSlotShowTexture(s, e, value);
                tex += e;
                for (i = e; i < count; i++, tex++) {
                    int parent = tex->parent;
                    if (parent >= 0 && (done[parent / 32] & (1 << (parent & 31)))) {
                        done[i / 32] |= 1 << (i & 31);
                        ModelSlotShowTexture(s, i, value);
                    }
                }
            }
        }
    }
}

// 0x800390D8 (called from other units under this placeholder name)
extern "C" int fn_800390D8(int handle, int index) {
    if (index < 0)
        return -1;
    return (handle & 0xFFFF0000) | (index & 0xFFFF);
}

// 0x800391DC: give a model its own draw slot; returns the handle with the slot in the upper half
extern "C" int fn_800391DC(int model) {
    if (model < 0 || model > lbl_804D4300->count) {
        return -1;
    }
    if ((u32)model >> 16) {
        return model;
    }
    int slot = BitsetFirstClear(lbl_803F9998, 0x19, 0x300);
    if (slot == -1) {
        return model;
    }
    ModelSlot* s = &lbl_803E4998[slot];
    s->model = model;
    s->field04 = 0;
    s->color[0] = s->color[1] = s->color[2] = s->color[3] = 0xFF;
    lbl_803F9998[slot / 32] |= 1 << (slot & 31);
    BitsetClear(s->bitsA, 0xFE);
    BitsetSetAll(s->bitsB, 0xFE);
    BitsetClear(s->bitsC, 0xFE);
    s->data = 0;
    ModelNode* n = &lbl_804D4300->nodes[s->model];
    int i;
    for (i = 0; i < n->boneCount; i++) {
        ModelSlotSetNode(s, i, 1);
    }
    for (i = 0; i < n->field34; i++) {
        ModelSlotSetTexture(s, i, 1);
    }
    return (model & 0xFFFF) | (slot << 16);
}

// 0x80039478: the node id map of a model
extern "C" u8* fn_80039478(int model) {
    ModelMapNodes((u16)model);
    return gModInfoBits1;
}

// 0x80039638: the texture id map of a model
extern "C" u8* fn_80039638(int model) {
    ModelMapTextures((u16)model);
    return gModInfoBits0;
}

// 0x800397F8: asset of a name in group 0xF1754BF2
extern "C" int fn_800397F8(const char* name) {
    if (name != 0) {
        int r = AssetFind(0xF1754BF2, StrHash(name));
        return (r == -1) ? -1 : r;
    }
    return -1;
}

// 0x800398A8: asset of a name in group 0xD9044CBB
extern "C" int fn_800398A8(const char* name) {
    if (name != 0) {
        int r = AssetFind(0xD9044CBB, StrHash(name));
        return (r == -1) ? -1 : r;
    }
    return -1;
}

// 0x8003A14C: the bone boxes of a model, one per bone.
SBox* ModelBoneBoxes(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return &lbl_804D4300->boxes[*(u16*)((u8*)lbl_804D4300->nodes + idx * 0x48 + 0x46)];
    return 0;
}

// 0x8003A18C (called from other units under this placeholder name)
extern "C" void* fn_8003A18C(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return lbl_804D4300->nodes[idx].field18;
    return 0;
}

// 0x8003A1C0 (called from other units under this placeholder name)
extern "C" ModelNode* fn_8003A1C0(u32 model) {
    int idx = model & 0xFFFF;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return &lbl_804D4300->nodes[idx];
    return 0;
}

// 0x800390F4: free a draw slot and reset it. Returns the handle's model part (a handle without a slot is returned
// unchanged).
extern "C" int fn_800390F4(u32 handle) {
    int slot = handle >> 16;
    if (slot > 0 && slot < 0x300) {
        BitClear(lbl_803F9998, slot);
        if (lbl_803E4998[slot].data != 0) {
            VFree(lbl_803E4998[slot].data);
            lbl_803E4998[slot].data = 0;
        }
        ModelSlot* s = &lbl_803E4998[slot];
        s->model = -1;
        s->field04 = 0;
        s->color[0] = s->color[1] = s->color[2] = s->color[3] = 0xFF;
        BitsetClear(s->bitsA, 0xFE);
        BitsetSetAll(s->bitsB, 0xFE);
        BitsetClear(s->bitsC, 0xFE);
        lbl_803E4998[slot].data = 0;
        return (u16)handle;
    }
    return handle;
}

// 0x80039958: the world bounds of a draw slot's node boxes under the matrices of a posed model. The first box
// covers every node, the second only the nodes whose slot bit is clear or that have no bit.
extern "C" void fn_80039958(u32 handle, Mtx34* root, Mtx34* matrices, IBox* bounds, IBox* shownBounds) {
    if (root != 0 && matrices != 0 && bounds != 0 && shownBounds != 0) {
        float minX = 3.4028235e38f;
        float minY = 3.4028235e38f;
        float minZ = 3.4028235e38f;
        float maxX = -3.4028235e38f;
        float maxY = -3.4028235e38f;
        float maxZ = -3.4028235e38f;
        float shownMinX = 3.4028235e38f;
        float shownMinY = 3.4028235e38f;
        float shownMinZ = 3.4028235e38f;
        float shownMaxX = -3.4028235e38f;
        float shownMaxY = -3.4028235e38f;
        float shownMaxZ = -3.4028235e38f;
        SBox* boxes = ModelBoneBoxes(handle);
        int count = ModelBoneCount(handle);
        u16* ids = (u16*)fn_80037B6C(handle);
        PlaceF place;
        Vec3 corners[8];
        int i;
        Mtx34* mat = matrices;

        for (i = 0; i < count; boxes++, mat++, ids++, i++) {
            Box box;

            ShortBoxToBox(&box, boxes);
            corners[0].x = box.min.x;
            corners[0].y = box.min.y;
            corners[0].z = box.min.z;
            corners[1].x = box.max.x;
            corners[1].y = box.min.y;
            corners[1].z = box.min.z;
            corners[2].x = box.max.x;
            corners[2].y = box.max.y;
            corners[2].z = box.min.z;
            corners[3].x = box.min.x;
            corners[3].y = box.max.y;
            corners[3].z = box.min.z;
            corners[4].x = box.min.x;
            corners[4].y = box.min.y;
            corners[4].z = box.max.z;
            corners[5].x = box.max.x;
            corners[5].y = box.min.y;
            corners[5].z = box.max.z;
            corners[6].x = box.max.x;
            corners[6].y = box.max.y;
            corners[6].z = box.max.z;
            corners[7].x = box.min.x;
            corners[7].y = box.max.y;
            corners[7].z = box.max.z;
            fn_800A0168((Mtx34*)&place, mat);
            fn_8009FC6C((Mtx34*)&place, root, (Mtx34*)&place);
            place.pos.x = ((PlaceF*)mat)->pos.x - ((PlaceF*)root)->pos.x;
            place.pos.y = ((PlaceF*)mat)->pos.y - ((PlaceF*)root)->pos.y;
            place.pos.z = ((PlaceF*)mat)->pos.z - ((PlaceF*)root)->pos.z;
            fn_800A0030(&place.pos, root, &place.pos);
            lbl_80449068 = place;
            if (fn_80038230(handle, *ids)) {
                int j;

                for (j = 0; j < 8; j++) {
                    Vec3 p;

                    fn_800A0094(&p, &corners[j]);
                    p.x += place.pos.x;
                    p.y += place.pos.y;
                    p.z += place.pos.z;
                    if (p.x < minX) {
                        minX = p.x;
                    } else if (p.x > maxX) {
                        maxX = p.x;
                    }
                    if (p.y < minY) {
                        minY = p.y;
                    } else if (p.y > maxY) {
                        maxY = p.y;
                    }
                    if (p.z < minZ) {
                        minZ = p.z;
                    } else if (p.z > maxZ) {
                        maxZ = p.z;
                    }
                    if (p.x < shownMinX) {
                        shownMinX = p.x;
                    } else if (p.x > shownMaxX) {
                        shownMaxX = p.x;
                    }
                    if (p.y < shownMinY) {
                        shownMinY = p.y;
                    } else if (p.y > shownMaxY) {
                        shownMaxY = p.y;
                    }
                    if (p.z < shownMinZ) {
                        shownMinZ = p.z;
                    } else if (p.z > shownMaxZ) {
                        shownMaxZ = p.z;
                    }
                }
            } else {
                int j;

                for (j = 0; j < 8; j++) {
                    Vec3 p;

                    fn_800A0094(&p, &corners[j]);
                    p.x += place.pos.x;
                    p.y += place.pos.y;
                    p.z += place.pos.z;
                    if (p.x < minX) {
                        minX = p.x;
                    } else if (p.x > maxX) {
                        maxX = p.x;
                    }
                    if (p.y < minY) {
                        minY = p.y;
                    } else if (p.y > maxY) {
                        maxY = p.y;
                    }
                    if (p.z < minZ) {
                        minZ = p.z;
                    } else if (p.z > maxZ) {
                        maxZ = p.z;
                    }
                }
            }
        }
        bounds->min.x = minX;
        bounds->min.y = minY;
        bounds->min.z = minZ;
        bounds->max.x = maxX;
        bounds->max.y = maxY;
        bounds->max.z = maxZ;
        shownBounds->min.x = shownMinX;
        shownBounds->min.y = shownMinY;
        shownBounds->min.z = shownMinZ;
        shownBounds->max.x = shownMaxX;
        shownBounds->max.y = shownMaxY;
        shownBounds->max.z = shownMaxZ;
    }
}

// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (ps_rsqrte/ps_res); kept in C while the unit does not fully match.
static inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

static inline float MaxF(float a, float b) {
    return (a > b) ? a : b;
}

// The rest pose of a node. Retail repeats both blocks in fn_8003A1F0, ModelAnimate and twice in fn_8003AE54.
static inline void ModelRestPosition(const ModelBone* bone, Vec3* out) {
    const Vec3* p = &lbl_804D4300->restPositions[bone->position];
    out->x = p->x;
    out->y = p->y;
    out->z = p->z;
}

static inline void ModelRestRotation(const ModelBone* bone, Quat* q) {
    const s16* r = &lbl_804D4300->restRotations[bone->rotation * 3];
    q->x = r[0] * (1.0f / 32767.0f);
    q->y = r[1] * (1.0f / 32767.0f);
    q->z = r[2] * (1.0f / 32767.0f);
    q->w = FastSqrt(MaxF(0.0f, 1.0f - (q->x * q->x + q->y * q->y + q->z * q->z)));
}

// 0x8003A1F0: the matrices of a model's nodes from a pose (map: node id -> pose entry, 0xFF: rest pose)
extern "C" Mtx34* fn_8003A1F0(int model, Bone* pose, u8* map) {
    if (pose == 0 || map == 0) {
        return 0;
    }
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        Mtx34* out = lbl_803E19F8;
        u16* ids = lbl_804D4300->array48 + n->field42;
        ModelBone* bone = &lbl_804D4300->array30[n->field3E];
        int count = n->boneCount;
        int i;

        for (i = 0; i < count; i++, ids++, out++, bone++) {
            int e = map[*ids];
            if (e != 0xFF) {
                BoneWorldMatrix(out, &pose[e], &pose[e].pos.x);
            } else {
                Quat rot;
                Vec3 pos;

                ModelRestPosition(bone, &pos);
                ModelRestRotation(bone, &rot);
                BoneWorldMatrix(out, (Bone*)&rot, &pos.x);
            }
        }
        return lbl_803E19F8;
    }
    return 0;
}

// 0x8003A3F0: the same matrices in PlacementToMatrix form
extern "C" Mtx34* fn_8003A3F0(int model, Bone* pose, u8* map) {
    Mtx34* src = fn_8003A1F0(model, pose, map);
    if (src != 0) {
        int count = ModelBoneCount(model);
        int i;

        for (i = 0; i < count; i++) {
            PlacementToMatrix(&lbl_803DEA58[i], (PlaceF*)&src[i]);
        }
        return lbl_803DEA58;
    }
    return 0;
}

// 0x8003A66C: turn a model's pose from node-relative into model (or matrix) space
void ModelSetMatrix(int model, Mtx34* m, char* name) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelMapNodes((u16)model);
        ModelNode* n = &lbl_804D4300->nodes[idx];
        u8* map = gModInfoBits1;
        ModelBone* bone = &lbl_804D4300->array30[n->field3E];
        u16* ids = lbl_804D4300->array48 + n->field42;
        int count = n->boneCount;
        Bone* pose = (Bone*)name;
        Bone root;

        if (m != 0) {
            BoneSetMatrix(&root.rot, m);
            root.pos.x = ((PlaceF*)m)->pos.x;
            root.pos.y = ((PlaceF*)m)->pos.y;
            root.pos.z = ((PlaceF*)m)->pos.z;
        } else {
            root.rot.x = 0.0f;
            root.rot.y = 0.0f;
            root.rot.z = 0.0f;
            root.rot.w = 1.0f;
            root.pos.x = 0.0f;
            root.pos.y = 0.0f;
            root.pos.z = 0.0f;
        }
        u16* id = ids;
        int i;
        for (i = 0; i < count; i++, bone++, id++) {
            Bone* b = &pose[map[*id]];
            int parent = bone->parent;
            if (parent >= 0 && parent < count) {
                Vec3 pos;
                Quat neg;
                Quat rot;
                Bone* p = &pose[map[ids[parent]]];

                PSQUATMultiply(&b->rot.x, &p->rot.x, &rot.x);
                neg.x = -p->rot.x;
                neg.y = -p->rot.y;
                neg.z = -p->rot.z;
                neg.w = p->rot.w;
                QuatRotateVec(&pos, &neg.x, &b->pos);
                pos.x += p->pos.x;
                pos.y += p->pos.y;
                pos.z += p->pos.z;
                b->rot.x = rot.x;
                b->rot.y = rot.y;
                b->rot.z = rot.z;
                b->rot.w = rot.w;
                b->pos.x = pos.x;
                b->pos.y = pos.y;
                b->pos.z = pos.z;
            } else {
                Vec3 pos;
                Quat conj;
                Quat rot;

                PSQUATMultiply(&b->rot.x, &root.rot.x, &rot.x);
                conj.x = -root.rot.x;
                conj.y = -root.rot.y;
                conj.z = -root.rot.z;
                conj.w = root.rot.w;
                QuatRotateVec(&pos, &conj.x, &b->pos);
                pos.x += root.pos.x;
                pos.y += root.pos.y;
                pos.z += root.pos.z;
                b->rot.x = rot.x;
                b->rot.y = rot.y;
                b->rot.z = rot.z;
                b->rot.w = rot.w;
                b->pos.x = pos.x;
                b->pos.y = pos.y;
                b->pos.z = pos.z;
            }
        }
    }
}

// 0x8003AA9C: build a model's node id map; with a flag, also fill the pose with the rest pose
u8* ModelAnimate(int model, char* name, int frame) {
    if (frame != 0 || lbl_804D431C != (u16)model) {
        int idx = (u16)model;
        lbl_804D431C = idx;
        ModelMapFill(gModInfoBits1, gModInfoBits1Size);
        if (idx >= 0 && idx < lbl_804D4300->count) {
            ModelNode* n = &lbl_804D4300->nodes[idx];
            ModelBone* bone = &lbl_804D4300->array30[n->field3E];
            int count = n->boneCount;
            u16* ids = lbl_804D4300->array48 + n->field42;
            Bone* pose = (Bone*)name;
            int i;

            if (pose != 0 && frame != 0) {
                for (i = 0; i < count; i++, ids++, bone++, pose++) {
                    gModInfoBits1[*ids] = i;
                    ModelRestPosition(bone, &pose->pos);
                    ModelRestRotation(bone, &pose->rot);
                }
            } else {
                for (i = 0; i < count; i++) {
                    gModInfoBits1[ids[i]] = i;
                }
            }
        }
    }
    return gModInfoBits1;
}

// 0x8003ADD4: build the bone matrices of a model into the shared buffer
extern "C" void* fn_8003ADD4(Mtx34* root, int model, Vec3* positions, Quat* rotations) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        fn_8003AE54(n->boneCount, &lbl_804D4300->array30[n->field3E], root, positions, rotations, lbl_803E19F8);
        return lbl_803E19F8;
    }
    return 0;
}

// Places a node relative to its parent's matrix. Retail repeats the block three times in fn_8003AE54.
static inline void ModelAttach(Mtx34* out, Mtx34* local, Mtx34* parent) {
    Mtx34 inverse;
    Vec3 pos;
    Vec3 origin;

    fn_8009FC6C(out, local, parent);
    fn_800A0168(&inverse, parent);
    Mtx34GetTranslation(&pos, local);
    fn_800A0030(&pos, &inverse, &pos);
    Mtx34GetTranslation(&origin, parent);
    pos.x += origin.x;
    pos.y += origin.y;
    pos.z += origin.z;
    Mtx34StoreTranslation(out, &pos);
}

// 0x8003AE54: the matrices of a model's nodes under a root matrix, with optional per-node positions and
// rotations in place of the rest pose
extern "C" void fn_8003AE54(int count, ModelBone* bones, Mtx34* root, Vec3* positions, Quat* rotations,
                            Mtx34* out) {
    Vec3 rootPos;
    Vec3 pos;
    Quat rot;
    Mtx34 local;
    int i;

    rootPos.x = 0.0f;
    rootPos.y = 0.0f;
    rootPos.z = 0.0f;
    if (rotations != 0) {
        rot.x = rotations[0].x;
        rot.y = rotations[0].y;
        rot.z = rotations[0].z;
        rot.w = rotations[0].w;
    } else {
        ModelRestRotation(bones, &rot);
    }
    BoneGetMatrix(&local, &rot);
    Mtx34StoreTranslation(&local, &rootPos);
    ModelAttach(out, &local, root);
    for (i = 1; i < count; i++) {
        if (rotations != 0) {
            rot.x = rotations[i].x;
            rot.y = rotations[i].y;
            rot.z = rotations[i].z;
            rot.w = rotations[i].w;
        } else {
            ModelRestRotation(&bones[i], &rot);
        }
        BoneGetMatrix(&local, &rot);
        if (positions != 0) {
            pos.x = positions[i].x;
            pos.y = positions[i].y;
            pos.z = positions[i].z;
        } else {
            ModelRestPosition(&bones[i], &pos);
        }
        Mtx34StoreTranslation(&local, &pos);
        int parent = bones[i].parent;
        if (parent >= 0 && parent < 0xFE) {
            ModelAttach(&out[i], &local, &out[parent]);
        } else if (parent == -1) {
            ModelAttach(&out[i], &local, root);
        }
    }
}

// 0x8003B30C: free the data of every used draw slot and both bit tables
extern "C" void fn_8003B30C() {
    int i;
    for (i = 0; i < 0x300; i++) {
        if (lbl_803F9998[i / 32] & (1 << (i & 31))) {
            if (lbl_803E4998[i].data != 0)
                VFree(lbl_803E4998[i].data);
        }
    }
    if (gModInfoBits0 != 0)
        MemFree(gModInfoBits0, "ModInfo.cpp", 387);
    gModInfoBits0 = 0;
    gModInfoBits0Size = 0;
    lbl_804D4310 = -1;
    if (gModInfoBits1 != 0)
        MemFree(gModInfoBits1, "ModInfo.cpp", 394);
    gModInfoBits1 = 0;
    gModInfoBits1Size = 0;
    lbl_804D431C = -1;
}

// 0x8003B400: allocate the two bit tables, sized from the model database counts
extern "C" void fn_8003B400() {
    if (lbl_804D4300->field0C > 0) {
        gModInfoBits0Size = lbl_804D4300->field0C;
        gModInfoBits0Size = (gModInfoBits0Size + 7) & ~7;
        gModInfoBits0 = (u8*)MemAlloc(gModInfoBits0Size, "ModInfo.cpp", 348);
        gModInfoBits0Size = gModInfoBits0Size / 8;
    }
    if (lbl_804D4300->field18 > 0) {
        gModInfoBits1Size = lbl_804D4300->field18;
        gModInfoBits1Size = (gModInfoBits1Size + 7) & ~7;
        gModInfoBits1 = (u8*)MemAlloc(gModInfoBits1Size, "ModInfo.cpp", 360);
        gModInfoBits1Size = gModInfoBits1Size / 8;
    }
}

// 0x8003B4A4: reset the model database and the draw slots; register the chunk 6 loader
extern "C" void fn_8003B4A4() {
    lbl_804D4300 = 0;
    gModInfoBits0 = 0;
    gModInfoBits0Size = 0;
    lbl_804D4310 = -1;
    gModInfoBits1 = 0;
    gModInfoBits1Size = 0;
    lbl_804D431C = -1;
    memset(lbl_803E4998, 0, 0x15000);
    memset(lbl_803F9998, 0, 100);
    lbl_803F9998[0] |= 1;
    FileAddHandler(6, fn_8003B538, 0);
}

static inline bool Fits(int avail, int need) {
    return avail > 0 && need > 0;
}

// 0x8003B538: chunk loader for file type 6: byte-swap the model database and relocate its tables
extern "C" int fn_8003B538(void* data, int size, void* ctx) {
    ModelDb* db;
    int left;
    char* p = (char*)data;
    int i;
    int bytes;

    lbl_804D4304 = size;
    db = (ModelDb*)(size > 0 ? p : 0);
    lbl_804D4300 = db;
    left = size - 0x50;
    p += 0x50;
    FileFlushBuffer(db, 0x50);
    if (db->version < 0x12) {
        return 0;
    }
    if (db->version > 0x12) {
        return 0;
    }
    if (db->count == 0) {
        db->nodes = 0;
        db->array2C = 0;
        db->array30 = 0;
        db->boxes = 0;
        db->unk38 = 0;
        db->restPositions = 0;
        db->restRotations = 0;
        db->array44 = 0;
        db->array48 = 0;
        return 1;
    }

    bytes = db->count * sizeof(ModelNode);
    db->nodes = (ModelNode*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    for (i = 0; i < db->count; i++) {
        ModelNode* n = &db->nodes[i];
        FileFlushBuffer(n, 0x18);
        FileFlushBuffer(n->field18, 0x18);
        fn_80007118((char*)n + 0x30);
        fn_80007118(&n->field32);
        fn_80007118(&n->field34);
        fn_80007118(&n->field36);
        fn_80007118((char*)n + 0x38);
        fn_80007118((char*)n + 0x3A);
        fn_80007118((char*)n + 0x3C);
        fn_80007118(&n->field3E);
        fn_80007118(&n->boneCount);
        fn_80007118(&n->field42);
        fn_80007118((char*)n + 0x44);
        fn_80007118(&n->positionIndex);
    }

    bytes = db->count2C * sizeof(ModelTexNode);
    db->array2C = (ModelTexNode*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    for (i = 0; i < db->count2C; i++) {
        fn_800070E0(&db->array2C[i], sizeof(ModelTexNode));
    }

    bytes = db->boneEntryCount * sizeof(ModelBone);
    db->array30 = (ModelBone*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    for (i = 0; i < db->boneEntryCount; i++) {
        ModelBone* b = &db->array30[i];
        fn_80007118(&b->position);
        fn_80007118(&b->rotation);
        fn_80007118(&b->parent);
        fn_800070C0(&b->flags);
    }

    bytes = db->positionCount * sizeof(SBox);
    db->boxes = (SBox*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    fn_800070E0(db->boxes, bytes);

    bytes = db->restPositionCount * sizeof(Vec3);
    db->restPositions = (Vec3*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    FileFlushBuffer(db->restPositions, bytes);

    bytes = db->restRotationCount * sizeof(s16[3]);
    db->restRotations = (s16*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    fn_800070E0(db->restRotations, bytes);

    bytes = db->field0C * sizeof(u16);
    db->array44 = (u16*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    fn_800070E0(db->array44, bytes);

    bytes = db->field18 * sizeof(u16);
    db->array48 = (u16*)(Fits(left, bytes) ? p : 0);
    fn_800070E0(db->array48, bytes);

    if (db->nodes != 0 && db->array2C != 0 && db->array30 != 0 && db->boxes != 0 && db->restPositions != 0
        && db->restRotations != 0 && db->array44 != 0 && db->array48 != 0) {
        return 1;
    }
    return 0;
}
