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
    /*0x00*/ u8 unk00[4];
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
    /*0x00*/ u8 unk00[0x04 - 0x00];
    /*0x04*/ int count;
    /*0x08*/ u8 unk08[0x0C - 0x08];
    /*0x0C*/ int field0C;
    /*0x10*/ u8 unk10[0x18 - 0x10];
    /*0x18*/ int field18;
    /*0x1C*/ u8 unk1C[0x28 - 0x1C];
    /*0x28*/ ModelNode* nodes;
    /*0x2C*/ ModelTexNode* array2C;
    /*0x30*/ ModelBone* array30;
    /*0x34*/ Vec3* positions;
    /*0x38*/ u8 unk38[0x44 - 0x38];
    /*0x44*/ u16* array44;
    /*0x48*/ u16* array48;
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
extern u8 lbl_803E19F8[];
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
void fn_8003AE54(int count, ModelBone* v, void* a, void* b, void* c, void* out);
}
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
            ModelMapNodes(idx);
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
            ModelMapTextures(idx);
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
            ModelMapTextures(idx);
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
            ModelMapNodes(idx);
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
    if (lbl_804D4300->array30[lbl_804D4300->nodes[s->model].field3E + node].flags & 0x1400) {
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

// 0x8003A14C
Vec3* ModelBonePositions(int model) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count)
        return &lbl_804D4300->positions[*(u16*)((u8*)lbl_804D4300->nodes + idx * 0x48 + 0x46)];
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

// ---- Functions not drafted yet ----
// TODO (not drafted yet, 0x5C bytes at 0x8003819C)
// TODO (not drafted yet, 0xE8 bytes at 0x800390F4)
extern "C" void fn_800390F4();
// TODO (not drafted yet, 0xB0 bytes at 0x800397F8)
// TODO (not drafted yet, 0xB0 bytes at 0x800398A8)
// TODO (not drafted yet, 0x7F4 bytes at 0x80039958)
extern "C" void fn_80039958();
// TODO (not drafted yet, 0x200 bytes at 0x8003A1F0)
extern "C" void fn_8003A1F0();
// TODO (not drafted yet, 0x27C bytes at 0x8003A3F0)
extern "C" void fn_8003A3F0();
// TODO (not drafted yet, 0x430 bytes at 0x8003A66C): set a model's matrix
void ModelSetMatrix(int model, Mtx34* m, char* name);
// TODO (not drafted yet, 0x338 bytes at 0x8003AA9C): animate a model
void ModelAnimate(int model, char* name, int frame);
// TODO (not drafted yet, 0x80 bytes at 0x8003ADD4)
// TODO (not drafted yet, 0x4B8 bytes at 0x8003AE54)
// TODO (not drafted yet, 0xF4 bytes at 0x8003B30C)
// TODO (not drafted yet, 0xA4 bytes at 0x8003B400)
// TODO (not drafted yet, 0x94 bytes at 0x8003B4A4)
// TODO (not drafted yet, 0x454 bytes at 0x8003B538)


// 0x8003ADD4: build the bone matrices of a model into the shared buffer
extern "C" void* fn_8003ADD4(void* a, int model, void* b, void* c) {
    int idx = (u16)model;
    if (idx >= 0 && idx < lbl_804D4300->count) {
        ModelNode* n = &lbl_804D4300->nodes[idx];
        fn_8003AE54(n->boneCount, &lbl_804D4300->array30[n->field3E], a, b, c, lbl_803E19F8);
        return lbl_803E19F8;
    }
    return 0;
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