// u_8003CC90.cpp: model table (0x8003CC90-0x800448D0).
// The model counterpart of the texture table in u_8000F2F0.cpp: entries of 0x68 bytes with a list
// of texture ids and a disc streaming slot, load / free / prefetch by id, plus the larger model
// loading, bone, instance and drawing code that follows.  Every function is written; the larger drawing
// functions do not match retail yet.
// Names are descriptive guesses.

#include <dolphin/gx.h>
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned short u16;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};
// Render mode names (unreferenced in the DOL; kept for their pool slots).
static const char* sRenderModeNames[] = {
    "None", "Unlit", "Unlit + Ink", "Cell Shaded", "Cell Shaded + Ink", "Blue Print", "Aura Glow", "Highlight Shell",
    "Refract", "White-Out", "Black-Out",
};

// Functions called from other units under their placeholder names (C linkage).
struct ModelEntry;
extern "C" void fn_8003CE8C(int* resident, int* total);
extern "C" void fn_8003D710(unsigned long id);
extern "C" void fn_8003D7A0(short* ids, int n);
extern "C" void fn_8003D8F4(unsigned long id);
extern "C" void* fn_8003DEFC(ModelEntry* e);
struct ShadowModelData;
void ShadowAdd(int id, ShadowModelData* model);   // 0x8009C87C
extern "C" void fn_8003E5AC(void);
extern "C" void fn_8003E5B0();
extern "C" void fn_8003F0D4(unsigned long id);
extern "C" void fn_80040600(void);

struct StreamEntry;

// Model table entry (0x68 bytes).
struct ModelEntry {
    int texCount;       // 0x00
    char pad04[0x28];
    int data;           // 0x2C: loaded data pointer
    char pad30[4];
    u16 state;          // 0x34: stream slot state (0 free, 1 queued, 2 requested, 4 resident)
    char prio;          // 0x36
    char pad37;
    int unk38;
    int size;           // 0x3C
    char pad40[4];
    void* hasData;      // 0x44: stream buffer (freed through ModelEntryRaw::base)
    char pad48[0x68 - 0x48];
};

// The texture id list lives at +0x30 (index 0xC of the word view), the stream entry at +0x34.
struct ModelEntryView {
    int texCount;       // 0x00
    char pad04[0x2C];
    int* texIds;        // 0x30
    char stream[4];     // 0x34
};

void StreamFree(void* p);                                       // 0x8017C1F4
void StreamRead(int pri, StreamEntry* e, void (*done)(int, void*, void*), void* arg);
void GunStateTimerTick8017BAD0(void* p);
void GunStateStep8017BBBC(void* p);

extern "C" {
void fn_8000F60C(int id);
void fn_8000F7E4(int id, char prio);
void fn_8000F874(int id);
int fn_80049940(void);
void fn_8004256C(struct ModelInstance* inst, int flag);
}

typedef unsigned char u8;

struct ModelMesh;

// Mesh table view of a model entry: mesh count at +4, mesh array (0x30 bytes each) at +0x2C.
struct ModelEntryMesh {
    int texCount;       // 0x00
    int meshCount;      // 0x04
    char pad08[0x18];
    int vbones;         // 0x20: has skinned (blended) meshes
    char pad24[8];
    ModelMesh* meshes;      // 0x2C
};

// Mesh and primitive records as read by the skinning code.
struct ModelPrim {
    int tex;            // 0x00: texture id
    int flags;          // 0x04: bit 0: triangle list (fn_8003CC90 steps by 3)
    int count;          // 0x08: vertex count
    int listSize;       // 0x0C: size of the display list
    int nIds;           // 0x10
    u8* recs;           // 0x14: display list of 13-byte vertex records, big-endian vertex index at +12
    float* verts;       // 0x18
    Vec3* normals;      // 0x1C
    GXColor* colors;    // 0x20
    short* uvs;         // 0x24: 4.12 fixed-point u,v pairs
    short* ids;         // 0x28: texture ids (read as u16)
    char pad2C[4];
};

// A bone reference of a skinned mesh (0x20 bytes, as in Shadow2.cpp).
struct Bone {
    char pad0[0x10];
    float pos[3];       // 0x10
    int index;          // 0x1C: bone (link) index
};

// Blend of up to four bones into one virtual bone (0x24 bytes).
struct ModelWeight {
    int count;
    int bones[4];
    float weights[4];
};

struct ModelMesh {
    ModelPrim* prims;   // 0x00
    Bone* bones;        // 0x04
    ModelWeight* weights;   // 0x08
    int nPrims;         // 0x0C
    int nBones;         // 0x10
    int weightBase;     // 0x14: first virtual bone
    int nWeights;       // 0x18: number of virtual bones
    int bone;           // 0x1C: bone index / texture override (-1: none)
    u32 word20;         // 0x20
    char pad24[0x04];
    GXColor color0;     // 0x28
    GXColor color1;     // 0x2C
};

// Render parameter block (0x3C bytes): the active copy at .bss 0x8040E018, one per set in the table at
// .data 0x80393E08.  ModelSaveBlockA copies the two colours at 0x30 as one 8-byte member.
struct ModelParams {
    int w0;
    float f4, f8, fC;
    int w10, w14, w18, w1C, w20, w24, w28, w2C;
    GXColor col[2];     // 0x30
    GXColor* meshColors;    // 0x38: one blend colour per mesh (render flag 0x2000)
};

// Second saved block (0x30 bytes, .bss 0x80410154): the camera placement (fn_8003F15C reads its position).
struct ModelBlockB {
    float rot[9];       // 0x00
    Vec3 pos;           // 0x24
};

// A model light (0x3C bytes).
struct ModelLight {
    int type;           // 0x00: 0 parallel, 1 point, 2 spot
    float range;        // 0x04
    float angle;        // 0x08
    int applyAlpha;     // 0x0C
    float color[4];     // 0x10
    Vec3 origin;        // 0x20
    Vec3 dir;           // 0x2C
    int unk38;          // 0x38
};

// The light set a model is drawn with (0x200 bytes).
struct ModelLights {
    int applyAmbient;   // 0x00
    GXColor ambient;    // 0x04
    int count;          // 0x08
    int applySpecular;  // 0x0C
    GXColor specular;   // 0x10
    Vec3 specDir;       // 0x14
    ModelLight light[8];    // 0x20
};

// The table entry as fn_800434FC sees it: array sizes, then the pointers into the loaded data.
struct ModelEntryReloc {
    int texCount;       // 0x00
    int meshCount;      // 0x04
    int nPrims;         // 0x08
    int listBytes;      // 0x0C
    int nVerts;         // 0x10
    int nNormals;       // 0x14: entries of the shared normal table
    int nColors;        // 0x18
    int nUvs;           // 0x1C
    int nBones;         // 0x20
    int nWeights;       // 0x24
    int nIds;           // 0x28
    ModelMesh* meshes;  // 0x2C
    char pad30[0x0C];
    int size;           // 0x3C: bytes of model data
    char pad40[4];
    ModelPrim* prims;   // 0x44
    u8* lists;          // 0x48
    Vec3* verts;        // 0x4C
    int unk50;          // 0x50
    GXColor* colors;    // 0x54
    short* uvs;         // 0x58
    Bone* bones;        // 0x5C
    ModelWeight* weights;   // 0x60
    short* ids;         // 0x64
};

// Queued model draw request.
struct ModelDraw {
    int model;          // 0x000
    int anim;           // 0x004: render flags
    int flag;           // 0x008: bone count
    ModelParams params; // 0x00C
    Mtx34* mtx;         // 0x048: skinning matrices (fn_8003FF6C)
    Mtx33* nrm;         // 0x04C: their normal matrices
    Vec3 pos;           // 0x050
    ModelLights lights; // 0x05C
    int hasSkin;        // 0x25C: lights valid
    int flags;          // 0x260
    int extra;          // 0x264: alpha
};

extern "C" {
void fn_80096390(int a, void* b);
void fn_8010D024(void);
void fn_8010CF00(void);
void fn_80042BB4(void* m);
void fn_80040AE0(u32 model, int flags, ModelParams* params, Mtx34* mtx, Mtx33* nrm, int count, Vec3* pos,
                 ModelLights* lights, int alpha, int mode);
void fn_800A0100(float* m);
void fn_800A0094(float* out, float* in);
void fn_8003E0FC(struct ModelMesh* mesh, struct ModelPrim* prim, void* mats, float* out, int stride);
void fn_8003E1C8(struct ModelPrim* prim, void* mats, float* out, int stride);
void fn_8004320C(float* src, float* dst);
}
void GfxSetVtxDesc(int v);                  // 0x80008DAC
void GfxSetBlendMode(int a, int b, int c, int d);   // 0x801D8A10
void GfxSetCullMode(GXCullMode mode);              // 0x80008B44

extern int lbl_804D437C;
extern int lbl_804D4380;
extern int lbl_804D4384;
extern int lbl_804D4388;
extern int lbl_804D438C;
extern int lbl_804D4390;
extern GXColor lbl_804D6208;
extern int lbl_804D4334;
extern int lbl_804D4338;
extern int lbl_804D4378;
extern int lbl_804D435C;
extern int lbl_804D4360;
extern int lbl_804D269C;
extern ModelParams lbl_80393E08[];
extern ModelEntry* lbl_804D4340;
extern int lbl_804D4350;
extern int lbl_804D4354;
extern int lbl_804D4358;
extern int lbl_804D26D0;
extern int lbl_804D26C4;
extern int lbl_804D4330;
extern ModelParams lbl_8040E018;
extern ModelBlockB lbl_80410154;
// A model instance queued for drawing (0x34 bytes, built by fn_8003E620).
struct ModelInstance {
    int model;          // 0x00
    int slot;           // 0x04: -1
    int anim;           // 0x08
    Mtx34* mtx;         // 0x0C
    Mtx33* nrm;         // 0x10
    IVec3 color0;       // 0x14: r, g, b of the mesh's first colour
    IVec3 color1;       // 0x20: r, g, b of its second colour
    short rect[4];      // 0x2C: screen rectangle {left, right, top, bottom}
};

extern ModelInstance* lbl_8040E054[64];
extern int lbl_804D2568;
extern int lbl_804D256C;
extern "C" void fn_8016D864(float* out, int* in);
extern "C" int* fn_8003A1C0(u32 model);

extern "C" u16* fn_80037BAC(int model);
void ScreenPrintf(const char* fmt, ...);
void* ScratchBAlloc(int size);
void DeferAdd(int layer, Vec3* pos, void (*fn)(void*), void* arg);
void ModelDrawQueue(ModelDraw* d);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800A0168(PlaceF* dst, PlaceF* src);
extern "C" void fn_8003FB58(u32 model, ModelEntry* e, ModelMesh* meshes, PlaceF* bones);
struct ModelMesh;
extern "C" int fn_8003FF6C(ModelEntry* e, ModelMesh* meshes, PlaceF* bones, int count, Mtx34** mtx, Mtx33** nrm);
extern "C" float __fabsf(float x);
extern "C" double sqrt(double x);
void ScratchAReset();
void* ScratchAAlloc(int size);
void BoneWorldMatrix(Mtx34* out, const Bone* bone, const float* pos);
void MtxExpandPacked(float* src, float* dst);
extern "C" void fn_8009FE18(PlaceF* out, PlaceF* link, Mtx34* m);
extern "C" void fn_800091D4(Mtx34* src, Mtx34* mtx, Mtx33* nrm, int count);
extern int lbl_804D4370;   // report virtual bone counts
extern int lbl_804D26C0;   // models are drawn
extern int lbl_804D436C;   // dump each model's lights
extern int lbl_804D4364;   // force the active parameter set

// Texture rectangle of the mesh bound to node `node` of model `id`: returns the first primitive's texture
// id and the min/max of its 4.12 fixed-point uvs (as floats), or -1 when the model is not loaded.
extern "C" int fn_8003CC90(u32 id, int node, float* u0, float* v0, float* u1, float* v1) {
    int idx = id & 0xFFFF;
    ModelEntry* e;
    int mesh = -1;
    e = &lbl_804D4340[idx];
    u16* nodes = fn_80037BAC(idx);
    ModelMesh* meshes;
    ModelPrim* prim;
    int step;
    int i;
    int k;
    short minU, minV, maxU, maxV;

    for (k = 0; k < ((ModelEntryMesh*)e)->meshCount; k++) {
        if (node == nodes[k]) {
            mesh = k;
            break;
        }
    }
    meshes = e->hasData != 0 ? (ModelMesh*)e->data : 0;
    if (meshes == 0) {
        return -1;
    }
    minU = 0x7FFF;
    minV = 0x7FFF;
    maxU = -0x8000;
    prim = meshes[mesh].prims;
    maxV = -0x8000;
    step = (prim->flags & 1) ? 3 : 1;
    for (i = 0; i < prim->count - 2; i += step) {
        u8* rec = prim->recs + i * 13;
        short* uv = prim->uvs + ((rec[0x16] << 8) | rec[0x17]) * 2;
        if (uv[0] > maxU) {
            maxU = uv[0];
        }
        if (uv[0] < minU) {
            minU = uv[0];
        }
        if (uv[1] > maxV) {
            maxV = uv[1];
        }
        if (uv[1] < minV) {
            minV = uv[1];
        }
    }
    *u0 = minU / 4096.0f;
    *v0 = minV / 4096.0f;
    *u1 = maxU / 4096.0f;
    *v1 = maxV / 4096.0f;
    return prim->tex;
}

// (0x8003CE88 below is the empty function.)
void ModelNop(float dt) {}

// Total and resident streaming memory.
void fn_8003CE8C(int* resident, int* total) {
    int r = 0;
    int t = 0;
    int i;

    for (i = 0; i < lbl_804D4350; i++) {
        t += lbl_804D4340[i].size;
        if (lbl_804D4340[i].state == 1 || lbl_804D4340[i].state == 4) {
            r += lbl_804D4340[i].size;
        }
    }
    if (resident != 0) {
        *resident = r;
    }
    if (total != 0) {
        *total = t;
    }
}

extern "C" void fn_8003D1A0(int result, void* arg, void* entry);

// Queue every model whose load was requested.
void ModelFlushRequests() {
    if (lbl_804D4354 != 0 && lbl_804D26D0 != 0) {
        lbl_804D4354 = 0;
        for (int i = 0; i < lbl_804D4350; i++) {
            ModelEntry* e = &lbl_804D4340[i];
            if (e->state == 2) {
                e->state = 1;
                StreamRead(0x2B, (StreamEntry*)&e->state, fn_8003D1A0, e);
            }
        }
    }
}

// Raw integer views used while a model's pointers are turned back into offsets.
struct PrimWords {
    int w[12];          // 0x30 bytes
};

struct MeshWords {
    PrimWords* prims;   // 0x00: becomes an index
    int w04;            // 0x04
    int w08;            // 0x08
    int nPrims;         // 0x0C
    char pad10[0x20];
};

struct ModelEntryRaw {
    int texCount;       // 0x00
    int meshCount;      // 0x04
    char pad08[0x24];
    MeshWords* meshes;  // 0x2C
    char pad30[4];
    u16 state;          // 0x34
    char pad36[0x0E];
    u8* base;           // 0x44
    int off48;          // 0x48
    int off4C;          // 0x4C
    int off50;          // 0x50
    int off54;          // 0x54
    int off58;          // 0x58
    int off5C;          // 0x5C
    int off60;          // 0x60
    int off64;          // 0x64
};

// ModelUnrelocate: turns the pointers inside the model back into offsets, clears the bases and returns the data
// block (the body repeats three times in fn_8003D1A0 and once in fn_8003CF98, so it was an inline).
static inline u8* ModelUnrelocate(ModelEntryRaw* e) {
    u8* data = e->base;
    if (data != 0) {
        for (int k = 0; k < e->meshCount; k++) {
            MeshWords* m = &e->meshes[k];
            for (int j = 0; j < m->nPrims; j++) {
                PrimWords* pr = &m->prims[j];
                pr->w[5] -= e->off48;
                pr->w[6] = (pr->w[6] - e->off4C) / 12;
                pr->w[8] = (pr->w[8] - e->off54) / 4;
                pr->w[9] = (pr->w[9] - e->off58) / 4;
                pr->w[10] = (pr->w[10] - e->off64) / 2;
            }
            m->prims = (PrimWords*)(((int)m->prims - (int)e->base) / 0x30);
            m->w04 = (m->w04 - e->off5C) / 32;
            m->w08 = (m->w08 - e->off60) / 0x24;
        }
    }
    e->base = 0;
    e->off4C = 0;
    e->off50 = 0;
    e->off54 = 0;
    e->off58 = 0;
    e->off5C = 0;
    e->off60 = 0;
    e->off64 = 0;
    return data;
}

int GunBlockClear8017BD20(void* p);
void GunBlockClear8017BCD0(void* p);
extern "C" void fn_800434FC(ModelEntry* e, void* data);

// Stream completion callback of a model: fixes the data up (fn_800434FC) or releases it again.
extern "C" void fn_8003D1A0(int result, void* arg, void* entry) {
    ModelEntryRaw* e = (ModelEntryRaw*)entry;

    if (result > 0) {
        if (arg != 0) {
            fn_800434FC((ModelEntry*)e, arg);
            return;
        }
        ModelUnrelocate(e);
    } else if (result < 0) {
        int r = GunBlockClear8017BD20(&e->state);

        if (r == 2 || r == 1) {
            if (e->base == 0) {
                StreamRead(0x2B, (StreamEntry*)&e->state, fn_8003D1A0, e);
            }
            e->state = 1;
            return;
        }
        ModelUnrelocate(e);
    } else {
        GunBlockClear8017BCD0(&e->state);
        ModelUnrelocate(e);
    }
}

// Releases the data of models whose streaming slot is in the "releasing" state: converts the
// pointers inside the model back into offsets and clears the relocation bases.
extern "C" void fn_8003CF98(void) {
    if (lbl_804D4358 != 0 && lbl_804D26D0 != 0) {
        lbl_804D4358 = 0;
        for (int i = 0; i < lbl_804D4350; i++) {
            ModelEntryRaw* e = (ModelEntryRaw*)&lbl_804D4340[i];
            if (e->state == 3) {
                if (e->base != 0) {
                    e->state = 0;
                    StreamFree(ModelUnrelocate(e));
                } else {
                    lbl_804D4358 = 1;
                }
            }
        }
    }
}


// Inline (evidence: the inner loop's counter and offset start as `li r31,0; mr r29,r31`, the zero copy CW
// makes only for an inline's locals; one use; the out-of-line single-id form is fn_8003D710 below).
static inline void ModelFreeOne(u32 id) {
    int index = id & 0xFFFF;
    if (index >= 0 && index < lbl_804D4350) {
        lbl_804D4358 = 1;
        ModelEntryView* e = (ModelEntryView*)&lbl_804D4340[index];
        GunStateTimerTick8017BAD0(e->stream);
        for (int j = 0; j < e->texCount; j++) {
            fn_8000F60C(e->texIds[j]);
        }
    }
}

void ModelFreeIds(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        ModelFreeOne(ids[i]);
    }
}

void fn_8003D710(u32 id) {
    int index = id & 0xFFFF;
    if (index >= 0 && index < lbl_804D4350) {
        lbl_804D4358 = 1;
        ModelEntryView* e = (ModelEntryView*)&lbl_804D4340[index];
        GunStateTimerTick8017BAD0(e->stream);
        for (int j = 0; j < e->texCount; j++) {
            fn_8000F60C(e->texIds[j]);
        }
    }
}

// Inline (evidence: the inner loop's counter and offset start as `li r31,0; mr r29,r31`, the zero copy CW
// makes only for an inline's locals; one use).
static inline void ModelPrefetchOne(u32 id) {
    int index = id & 0xFFFF;
    if (index >= 0 && index < lbl_804D4350) {
        lbl_804D4354 = 1;
        ModelEntryView* e = (ModelEntryView*)&lbl_804D4340[index];
        ((ModelEntry*)e)->prio = 1;
        GunStateStep8017BBBC(e->stream);
        for (int j = 0; j < e->texCount; j++) {
            fn_8000F7E4(e->texIds[j], 1);
        }
    }
}

void fn_8003D7A0(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        ModelPrefetchOne(ids[i]);
    }
}

// Inline (evidence: the inner loop's counter and offset start as `li r31,0; mr r29,r31`, the zero copy CW
// makes only for an inline's locals; one use; the out-of-line single-id form is fn_8003D8F4 below).
static inline void ModelLoadOne(u32 id) {
    int index = id & 0xFFFF;
    if (index >= 0 && index < lbl_804D4350) {
        lbl_804D4354 = 1;
        ModelEntryView* e = (ModelEntryView*)&lbl_804D4340[index];
        GunStateStep8017BBBC(e->stream);
        ((ModelEntry*)e)->prio = 0;
        for (int j = 0; j < e->texCount; j++) {
            fn_8000F874(e->texIds[j]);
        }
    }
}

void ModelLoadIds(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        ModelLoadOne(ids[i]);
    }
}

void fn_8003D8F4(u32 id) {
    int index = id & 0xFFFF;
    if (index >= 0 && index < lbl_804D4350) {
        lbl_804D4354 = 1;
        ModelEntryView* e = (ModelEntryView*)&lbl_804D4340[index];
        GunStateStep8017BBBC(e->stream);
        ((ModelEntry*)e)->prio = 0;
        for (int j = 0; j < e->texCount; j++) {
            fn_8000F874(e->texIds[j]);
        }
    }
}

extern "C" u32 fn_80010000(int id);
extern "C" int fn_8003D988(float* box, u32 id);
extern "C" void fn_80008C00(const char* msg);
extern float lbl_804D6220;
extern float lbl_804D6224;

static inline float BoxMin(float a, float b) {
    return a < b ? a : b;
}

static inline float BoxMax(float a, float b) {
    return a > b ? a : b;
}

// (ModelMirrorBounds) Computes the bounding box (min xyz, max xyz) of the mirror-textured primitives of a model;
// returns the mirror texture id, -1 when there is no model data, -2 on error.
int fn_8003D988(float* box, u32 id) {
    int tex = -1;
    if ((int)(id & 0xFFFF) >= 0 && (int)(id & 0xFFFF) < lbl_804D4350) {
        ModelEntry* e = &lbl_804D4340[id & 0xFFFF];
        ModelMesh* mesh;
        if (e->hasData != 0) {
            mesh = (ModelMesh*)e->data;
        } else {
            mesh = 0;
        }
        if (mesh != 0) {
            int found = 0;
            float small = lbl_804D6224;
            float big = lbl_804D6220;
            box[0] = big;
            box[1] = big;
            box[2] = big;
            box[3] = small;
            box[4] = small;
            box[5] = small;
            for (int m = 0; m < ((ModelEntryMesh*)e)->meshCount; m++) {
                for (int p = 0; p < mesh->nPrims; p++) {
                    if ((fn_80010000(mesh->prims[p].tex) & 0x20000) != 0) {
                        ModelPrim* prim = &mesh->prims[p];
                        if (tex == -1) {
                            tex = prim->tex;
                        } else if (tex != prim->tex) {
                            fn_80008C00("Model uses more than one mirror texture");
                            return -2;
                        }
                        found = 1;
                        int length = prim->count * 13;
                        for (int off = 0; off < length; off += 13) {
                            u8* rec = prim->recs + off;
                            float* pt = prim->verts + ((rec[12] << 8) | rec[13]) * 3;
                            box[0] = BoxMin(pt[0], box[0]);
                            box[1] = BoxMin(pt[1], box[1]);
                            box[2] = BoxMin(pt[2], box[2]);
                            box[3] = BoxMax(pt[0], box[3]);
                            box[4] = BoxMax(pt[1], box[4]);
                            box[5] = BoxMax(pt[2], box[5]);
                        }
                    }
                }
                mesh++;
            }
            if (!found) {
                return -2;
            }
            return tex;
        }
    }
    return -1;
}


void ModelSaveBlockA(int* src) {
    lbl_8040E018 = *(ModelParams*)src;
}

void ModelLoadBlockA(int* dst) {
    *(ModelParams*)dst = lbl_8040E018;
}

// Inline (evidence: ModelFrameBegin stores lbl_804D435C back with the value it was just read from, between
// the loads and the stores of the block copy: a setter taking the set number; also used by ModelTableInit,
// which stores 0x804D4360 then 0x804D435C in the same order).
static inline void ModelSelectParams(int set) {
    lbl_804D4360 = set;
    lbl_804D435C = set;
    ModelParams* p = &lbl_80393E08[set];
    lbl_8040E018 = *p;
}

// While `on`, renders with parameter set 5; turning it off restores the set that was selected before.
extern "C" void fn_8003DCBC(int on) {
    static int saved = -1;

    if (on != 0) {
        if (saved == -1) {
            saved = lbl_804D4360;
        }
        ModelSelectParams(5);
    } else {
        if (saved != -1) {
            ModelSelectParams(saved);
        } else {
            ModelSelectParams(0);
        }
        saved = -1;
    }
}

void* fn_8003DEFC(ModelEntry* e) {
    if (e->hasData != 0) {
        return (void*)e->data;
    }
    return 0;
}

void ModelSaveBlockB(int* src) {
    lbl_80410154 = *(ModelBlockB*)src;
}

// Collects the distinct texture ids used by mesh `mesh` of model `id` into `out` (at most `max`).
extern "C" int fn_80037C20(u32 id);
int ModelCollectTextures(u32 id, int mesh, u32* out, int max) {
    int idx = id & 0xFFFF;
    ModelMesh* meshes;
    ModelMesh* m;
    int count;
    int p;
    int k;
    int n;
    if (idx < 0 || !(idx < lbl_804D4350)) {
        return 0;
    }
    if (mesh < 0 || mesh > fn_80037C20(idx)) {
        return 0;
    }
    meshes = (ModelMesh*)fn_8003DEFC(&lbl_804D4340[idx]);
    if (meshes == 0) {
        return 0;
    }
    m = &meshes[mesh];
    if (m->bone != -1) {
        out[0] = m->bone;
        return 1;
    }
    count = 0;
    for (p = 0; p < m->nPrims; p++) {
        ModelPrim* prim = &m->prims[p];
        for (k = 0; k < prim->nIds; k++) {
            for (n = 0; n < count; n++) {
                if (out[n] == (u16)prim->ids[k]) {
                    break;
                }
            }
            if (n == count) {
                out[count] = (u16)prim->ids[k];
                count++;
                if (count >= max) {
                    return count;
                }
            }
        }
    }
    return count;
}

// Skins the vertices of one primitive with the bone matrix of its mesh and offsets them by the
// matrix translation; writes `stride` floats apart into `out`.
void fn_8003E0FC(ModelMesh* mesh, ModelPrim* prim, void* mats, float* out, int stride) {
    float* v;
    int i;
    float* m = (float*)((char*)mats + mesh->bone * 0x30);
    fn_800A0100(m);
    for (i = 0; i < prim->count; i++) {
        v = out + i * stride;
        u8* rec = prim->recs + i * 13;
        fn_800A0094(v, prim->verts + ((rec[12] << 8) | rec[13]) * 3);
        v[0] += m[9];
        v[1] += m[10];
        v[2] += m[11];
    }
}

extern ModelBlockB lbl_80449068;

// Skins the vertices of one primitive: each vertex uses the bone given by the matrix index in its record;
// the bone's matrix is loaded as the current matrix of fn_800A0094 and its position is added.
void fn_8003E1C8(ModelPrim* prim, void* mats, float* out, int stride) {
    int bone[0x800];
    int i;
    int b;
    for (i = 0; i < prim->count; i++) {
        bone[i] = prim->recs[i * 13 + 11] / 3;
    }
    for (b = 0; b < prim->nIds; b++) {
        ModelBlockB* m = &((ModelBlockB*)mats)[prim->ids[b]];
        lbl_80449068 = *m;
        for (i = 0; i < prim->count; i++) {
            if (b == bone[i]) {
                float* v = out + i * stride;
                u8* rec = prim->recs + i * 13;
                fn_800A0094(v, prim->verts + ((rec[12] << 8) | rec[13]) * 3);
                v[0] += m->pos.x;
                v[1] += m->pos.y;
                v[2] += m->pos.z;
            }
        }
    }
}
// Per-frame bookkeeping: clears the frame counters, advances the clock and reloads the render
// parameter block when the selected set changed.

void ModelFrameBegin(float dt) {
    lbl_804D4378 += (int)dt;
    lbl_804D4334 = 0;
    lbl_804D4338 = 0;
    if (lbl_804D435C != lbl_804D4360) {
        ModelSelectParams(lbl_804D435C);
    }
    lbl_804D269C = fn_80049940() == 0 ? 1 : 0;
}

void fn_8003E5AC(void) {}

void fn_8003E5B0() {
    if (lbl_804D26C4 != 0) {
        int i;
        for (i = 0; i < lbl_804D4330; i++) {
            fn_8004256C(lbl_8040E054[i], 1);
        }
        lbl_804D4330 = 0;
    }
}

// The body of fn_8004320C (defined at the end of the file), transposing the rotation; retail inlines it here.
static inline void PlaceToMtxTranspose(Mtx34* dst, const PlaceF* src) {
    float tz, ty, tx, h, g, f, e, d, c, b, a;

    a = src->rot.m[1][0];
    b = src->rot.m[2][0];
    c = src->rot.m[0][1];
    d = src->rot.m[1][1];
    e = src->rot.m[2][1];
    f = src->rot.m[0][2];
    g = src->rot.m[1][2];
    h = src->rot.m[2][2];
    tx = src->pos.x;
    ty = src->pos.y;
    tz = src->pos.z;
    dst->m[0][0] = src->rot.m[0][0];
    dst->m[0][1] = a;
    dst->m[0][2] = b;
    dst->m[0][3] = tx;
    dst->m[1][0] = c;
    dst->m[1][1] = d;
    dst->m[1][2] = e;
    dst->m[1][3] = ty;
    dst->m[2][0] = f;
    dst->m[2][1] = g;
    dst->m[2][2] = h;
    dst->m[2][3] = tz;
}

// Queues an instance of a model for drawing with the bone placements `places`: converts them to matrices in
// scratch B and records the instance.
extern "C" void fn_8003E620(u32 model, PlaceF* places, int count, int anim, IVec3* color0, IVec3* color1) {
    PlaceF* src;
    u32 size;
    u32 nsize;
    Mtx34* mtx;
    Mtx33* nrm;
    Mtx34* work;
    int i;

    if (lbl_804D26C4 != 0) {
        size = count * sizeof(Mtx34);
        mtx = (Mtx34*)ScratchBAlloc(size);
        nsize = count * sizeof(Mtx33);
        nrm = (Mtx33*)ScratchBAlloc(nsize);
        work = (Mtx34*)ScratchAAlloc(0x20000);
        src = places;
        for (i = 0; i < count; i++) {
            PlaceToMtxTranspose(&work[i], src);
            src++;
        }
        fn_800091D4(work, mtx, nrm, count);
        lbl_804D4338 += count;
        DCStoreRange(mtx, size);
        DCStoreRange(nrm, nsize);
        GXInvalidateVtxCache();
        if (lbl_804D4330 < 0x40) {
            ModelInstance* inst = (ModelInstance*)ScratchBAlloc(sizeof(ModelInstance));
            float box[6];

            lbl_8040E054[lbl_804D4330++] = inst;
            inst->model = model;
            inst->slot = -1;
            inst->mtx = mtx;
            inst->nrm = nrm;
            inst->anim = anim;
            inst->color0 = *color0;
            inst->color1 = *color1;
            fn_8016D864(box, fn_8003A1C0(model));
            inst->rect[0] = 0;
            inst->rect[1] = lbl_804D2568;
            inst->rect[2] = 0;
            inst->rect[3] = lbl_804D256C;
        }
    }
}

extern int lbl_804D3FFC;    // triangle counter
extern int lbl_804D4374;    // draw through fn_8004393C instead of the display list
extern "C" void fn_8004393C(ModelPrim* prim);

// Counts the triangles of a primitive and submits it (retail repeats this block in fn_80041D90,
// fn_80042BB4 (twice), fn_80042F18 and fn_8003E8DC (four times)).
static inline void ModelPrimDraw(ModelPrim* prim) {
    if (prim->flags & 1) {
        lbl_804D3FFC += prim->count / 3;
    } else {
        lbl_804D3FFC += prim->count - 2;
    }
    if (lbl_804D4374 == 0) {
        GXSetArray(GX_VA_POS, prim->verts, 12);
        GXSetArray(GX_VA_NBT, prim->normals, 12);
        GXSetArray(GX_VA_CLR0, prim->colors, 4);
        GXSetArray(GX_VA_TEX0, prim->uvs, 4);
        GXCallDisplayList(prim->recs, prim->listSize);
    } else {
        fn_8004393C(prim);
    }
}

// Draws every primitive of a mesh without setting matrices (retail repeats this block, with its null check, four
// times in fn_8003E8DC, where the caller has already returned for a null mesh).
static inline void ModelMeshPrimsDraw(ModelMesh* mesh) {
    if (mesh != 0) {
        for (int i = 0; i < mesh->nPrims; i++) {
            ModelPrimDraw(&mesh->prims[i]);
        }
    }
}

struct IBox {
    IVec3 min;
    IVec3 max;
};

extern "C" {
void PSVECSubtract(const Vec3* a, const Vec3* b, Vec3* out);
float PSVECMag(const Vec3* v);
void PSMTXConcat(Mtx34* a, Mtx34* b, Mtx34* out);
void PSMTXRotRad(Mtx34* m, char axis, float rad);
void PSMTXScale(Mtx34* m, float x, float y, float z);
void fn_80009324(Mtx34* view, int mode);
}
int GfxSetMaterial(void* material);
extern float lbl_804D2688;      // distance where the layers start to fade
extern float lbl_804D268C;      // distance where they are gone
extern float lbl_804D2690;      // scale from one layer to the next
extern int lbl_804D2694;        // number of layers
extern int lbl_804D26C8;        // the layers are drawn
extern GXColor lbl_804D620C;

// Draws the first mesh of model `model` as a dark volume of nested, shrinking layers around the place `place`,
// sized and tilted to cover `box`; it fades out with the distance from the camera. Each layer is counted into the
// destination alpha (front faces, back faces, front faces) and then blended onto the picture through it.
extern "C" void fn_8003E8DC(int model, IBox* box, PlaceF* place, ModelLights* lights) {
    ModelMesh* mesh;
    int alpha;
    int i;
    int bottom;
    int top;
    int left;
    int right;
    Vec3 delta;
    Mtx34 mtx;
    Mtx34 scale;
    Mtx34 rotX;
    Mtx34 rotY;
    Mtx34 rot;
    Mtx34 shrink;
    float dist;
    float fade;
    float width;
    float height;
    float size;

    if (lbl_804D26C8 == 0 || box == 0 || place == 0) {
        return;
    }
    if (model < 0 || model >= lbl_804D4350) {
        return;
    }
    mesh = (ModelMesh*)fn_8003DEFC(&lbl_804D4340[model]);
    if (mesh == 0) {
        return;
    }
    PSVECSubtract(&lbl_80410154.pos, &place->pos, &delta);
    dist = PSVECMag(&delta);
    if (dist > lbl_804D268C) {
        return;
    }
    fade = 1.0f - (dist - lbl_804D2688) / (lbl_804D268C - lbl_804D2688);
    if (fade < 0.0f) {
        fade = 0.0f;
    } else if (fade > 1.0f) {
        fade = 1.0f;
    }
    alpha = (int)(64.0f * fade / lbl_804D2694);
    right = box->max.x;
    left = box->min.x;
    top = box->max.y;
    bottom = box->min.y;
    width = 0.5f * (__fabsf(right) + __fabsf(left));
    height = 0.5f * (__fabsf(top) + __fabsf(bottom));
    size = width > height ? width : height;
    PlaceToMtxTranspose(&mtx, place);
    PSMTXRotRad(&rotX, 'X', 0.017453292f * (-90.0f * (0.5f * (top + bottom) / height)));
    PSMTXRotRad(&rotY, 'Y', 0.017453292f * (90.0f * (0.5f * (right + left) / width)));
    PSMTXConcat(&rotY, &rotX, &rot);
    PSMTXScale(&scale, 0.14375f * (0.65f * width + 0.35f * height), 0.14375f * (0.35f * width + 0.65f * height),
               0.14375f * (0.5f * size));
    PSMTXConcat(&mtx, &rot, &mtx);
    PSMTXConcat(&mtx, &scale, &mtx);
    PSMTXScale(&shrink, lbl_804D2690, lbl_804D2690, lbl_804D2690);
    GfxSetVtxDesc(7);
    GfxSetMaterial(0);
    fn_8010CF00();
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetAlphaUpdate(1);
    GXSetTevKColor(GX_KCOLOR0, lbl_804D620C);
    for (i = 0; i < lbl_804D2694; i++) {
        fn_80009324(&mtx, 0);
        GXSetColorUpdate(0);
        GXSetZMode(0, GX_LEQUAL, 0);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(2, 1, 1, 3);
        GXSetDstAlpha(1, 0);
        ModelMeshPrimsDraw(mesh);
        GXSetZMode(1, GX_GREATER, 0);
        GfxSetCullMode(GX_CULL_BACK);
        GXSetDstAlpha(1, alpha);
        ModelMeshPrimsDraw(mesh);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetDstAlpha(1, 0);
        ModelMeshPrimsDraw(mesh);
        GXSetColorUpdate(1);
        GXSetZMode(0, GX_LEQUAL, 0);
        GfxSetBlendMode(1, 6, 7, 3);
        GXSetDstAlpha(1, 0);
        ModelMeshPrimsDraw(mesh);
        PSMTXConcat(&mtx, &shrink, &mtx);
    }
    GXSetDstAlpha(0, 0);
}

void fn_8003F0D4(u32 id) {
    int idx;
    ModelEntry* e;
    if (fn_80049940() != 0) {
        return;
    }
    idx = id & 0xFFFF;
    if (lbl_804D4340 == 0 || idx < 0 || !(idx < lbl_804D4350)) {
        return;
    }
    e = &lbl_804D4340[idx];
    if (fn_8003DEFC(e) != 0) {
        ShadowAdd(idx, (ShadowModelData*)e);
    }
}

// fn_8003F15C: draws model `model` (index in the low half, sub-model in the high half) with `count` bones,
// an optional light set and render parameters (default: the active set), at alpha in [0, 1]. Opaque draws go
// out at once, the rest (and every draw with alpha lights) are deferred; render flag 4 adds an outline pass
// with every bone pushed away from the camera by params->f8.
static inline void ModelDrawDefer(int model, int flags, int count, ModelParams* params, Mtx34* mtx, Mtx33* nrm,
                                  Vec3* pos, ModelLights* lights, int mode, int alpha) {
    ModelDraw* d = (ModelDraw*)ScratchBAlloc(sizeof(ModelDraw));

    d->model = model;
    d->anim = flags;
    d->flag = count;
    d->params = *params;
    d->mtx = mtx;
    d->nrm = nrm;
    d->pos = *pos;
    d->flags = mode;
    d->extra = alpha;
    if (lights != 0) {
        d->lights = *lights;
        d->hasSkin = 1;
    } else {
        d->hasSkin = 0;
    }
    DeferAdd((flags & 0x9000) ? 4 : 2, pos, (void (*)(void*))ModelDrawQueue, d);
}

// Stand-in for the shared VecNormalize asm helper (game/vecnorm.h, frsp-fwd form): that helper may only be used
// once the unit fully matches.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    float inv = 0.0f;

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        inv = 1.0f / (float)sqrt(src->x * src->x + src->y * src->y + src->z * src->z);
        dst->x = src->x * inv;
        dst->y = src->y * inv;
        dst->z = src->z * inv;
    }
    return inv;
}

extern "C" void fn_8003F15C(u32 model, PlaceF* bones, int count, ModelLights* lights, ModelParams* params,
                            float alpha) {
    PlaceF local[254];
    PlaceF out[254];
    Vec3 delta;
    Vec3 dir;
    Mtx34* mtx;
    Mtx33* nrm;
    ModelEntry* entry;
    int hasAlpha;
    int a;
    PlaceF* dst;
    int lit;
    ModelMesh* data;
    PlaceF* src;
    int i;
    int idx;
    int sub;
    int x;
    int mode;
    int flags;

    hasAlpha = 0;
    if (lbl_804D26C0 == 0) {
        return;
    }
    if (lbl_804D436C != 0) {
        ScreenPrintf("Model 0x%08x Lights:\n", model);
        if (lights != 0) {
            ScreenPrintf("    Count:            %d\n", lights->count);
            ScreenPrintf("    Apply Ambient:     %d\n", lights->applyAmbient);
            ScreenPrintf("    Ambient Color:     %d %d %d %d\n", lights->ambient.r, lights->ambient.g,
                         lights->ambient.b, lights->ambient.a);
            ScreenPrintf("    ApplySpecular:    %d\n", lights->applySpecular);
            ScreenPrintf("    Specular Color:   %d %d %d %d\n", lights->specular.r, lights->specular.g,
                         lights->specular.b, lights->specular.a);
            ScreenPrintf("    Specular Dir:     %f %f %f\n", lights->specDir.x, lights->specDir.y,
                         lights->specDir.z);
            for (i = 0; i < lights->count; i++) {
                ModelLight* l = &lights->light[i];
                float dist;

                delta.x = l->origin.x - bones->pos.x;
                delta.y = l->origin.y - bones->pos.y;
                delta.z = l->origin.z - bones->pos.z;
                dist = fn_800E1020(&delta);
                ScreenPrintf("    Light[%d]:\n", i);
                ScreenPrintf("        Type:         ");
                switch (l->type) {
                case 0:
                    ScreenPrintf("Parallel\n");
                    break;
                case 1:
                    ScreenPrintf("Point\n");
                    break;
                case 2:
                    ScreenPrintf("Spot\n");
                    break;
                }
                ScreenPrintf("        Range:        %f\n", l->range);
                ScreenPrintf("        Angle:        %f\n", l->angle);
                ScreenPrintf("        Apply Alpha:  %d\n", l->applyAlpha);
                ScreenPrintf("        Color:        %f %f %f %f\n", l->color[0], l->color[1], l->color[2],
                             l->color[3]);
                ScreenPrintf("        Origin:       %f %f %f (%f)\n", l->origin.x, l->origin.y, l->origin.z, dist);
                ScreenPrintf("        Dir:          %f %f %f\n", l->dir.x, l->dir.y, l->dir.z);
            }
        } else {
            ScreenPrintf("    <none>\n");
        }
    }
    lbl_804D4334++;
    if (lights != 0) {
        for (i = 0; i < lights->count; i++) {
            if (lights->light[i].applyAlpha != 0) {
                hasAlpha = 1;
            }
        }
    }
    if (lbl_804D4364 != 0 || params == 0) {
        params = &lbl_8040E018;
    }
    idx = model & 0xFFFF;
    sub = model >> 16;
    lit = params->w0 & 0x86;
    if (count < 1 || alpha < 0.032f || idx < 0 || idx >= lbl_804D4350 || sub < 0 || sub >= 0x300) {
        return;
    }
    entry = &lbl_804D4340[idx];
    data = (ModelMesh*)fn_8003DEFC(entry);
    if (data == 0) {
        return;
    }
    fn_8003FB58(model, entry, data, bones);
    x = (int)(255.0f * alpha);
    a = x < 0 ? 0 : (x > 0xFF ? 0xFF : x);
    src = local;
    dst = local;
    for (i = 0; i < count; i++) {
        fn_800A0168(dst, bones);
        dst->pos.x = bones->pos.x;
        dst->pos.y = bones->pos.y;
        dst->pos.z = bones->pos.z;
        bones++;
        dst++;
    }
    if (fn_8003FF6C(entry, data, local, count, &mtx, &nrm) == 0) {
        return;
    }
    if (!(params->w0 & 0x20)) {
        mode = (params->w0 & 0x4000) ? 4 : (lit != 0);
        flags = params->w0 & 0xAFEB;
        if (a == 0xFF && !(params->w0 & 0x8740) && hasAlpha == 0) {
            fn_80040AE0(model, flags, params, mtx, nrm, count, &local[0].pos, lights, a, mode);
        } else {
            ModelDrawDefer(model, flags, count, params, mtx, nrm, &local[0].pos, lights, mode | 8, a);
        }
    }
    if (!(params->w0 & 4)) {
        return;
    }
    dst = out;
    for (i = 0; i < count; i++) {
        float scale;
        float dx;
        float dy;
        float dz;

        dir.x = src->pos.x - lbl_80410154.pos.x;
        dir.y = src->pos.y - lbl_80410154.pos.y;
        dir.z = src->pos.z - lbl_80410154.pos.z;
        VecNormalize(&dir, &dir);
        scale = params->f8;
        *dst = *src;
        dx = dir.x * scale;
        dy = dir.y * scale;
        dz = dir.z * scale;
        dst->pos.x = dx + src->pos.x;
        dst->pos.y = dy + src->pos.y;
        dst->pos.z = dz + src->pos.z;
        src++;
        dst++;
    }
    if (fn_8003FF6C(entry, data, out, count, &mtx, &nrm) == 0) {
        return;
    }
    flags = params->w0 & 0x3014;
    if (a != 0xFF || (params->w0 & 0x10) || params->w1C != 0xFF || hasAlpha != 0) {
        ModelDrawDefer(model, flags, count, params, mtx, nrm, &local[0].pos, lights, 2, a);
    } else {
        fn_80040AE0(model, flags, params, mtx, nrm, count, &local[0].pos, lights, a, 2);
    }
}
extern "C" void fn_800A025C(Vec3* out, void* mtx, int column);
extern "C" void fn_800A02C0(void* mtx, Vec3* v, int column);
extern "C" void fn_80234BE0(float* pos, int texture);
extern "C" int fn_800388A4(int model, int node);

// Inline (the same cross-product block appears four times in fn_8003FB58).
static inline void Vec3Cross(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

// Special meshes of a placed model: corona emitters (flag 0x40000), billboards facing the camera (0x20) and
// billboards that only turn about the vertical axis (0x800).
extern "C" void fn_8003FB58(u32 model, ModelEntry* e, ModelMesh* meshes, PlaceF* bones) {
    u16* node = fn_80037BAC(model);
    ModelMesh* mesh = meshes;
    int i;

    for (i = 0; i < ((ModelEntryMesh*)e)->meshCount; i++, mesh++, node++) {
        if (mesh->bone >= 0) {
            if (mesh->word20 & 0x40000) {
                if (mesh->nPrims > 0 && fn_800388A4(model, *node) != 0) {
                    fn_80234BE0(&bones[mesh->bone].pos.x, mesh->prims->tex);
                }
            } else if (mesh->word20 & 0x20) {
                PlaceF* bone = &bones[mesh->bone];
                Vec3 up;
                Vec3 side;
                Vec3 dir;

                fn_800A025C(&up, &lbl_80410154, 2);
                dir.x = bone->pos.x - lbl_80410154.pos.x;
                dir.y = bone->pos.y - lbl_80410154.pos.y;
                dir.z = bone->pos.z - lbl_80410154.pos.z;
                VecNormalize(&dir, &dir);
                Vec3Cross(&side, &dir, &up);
                Vec3Cross(&up, &side, &dir);
                fn_800A02C0(bone, &side, 0);
                fn_800A02C0(bone, &dir, 1);
                fn_800A02C0(bone, &up, 2);
            } else if (mesh->word20 & 0x800) {
                PlaceF* bone = &bones[mesh->bone];
                Vec3 up;
                Vec3 side;
                Vec3 dir;

                fn_800A025C(&up, bone, 2);
                dir.x = bone->pos.x - lbl_80410154.pos.x;
                dir.y = bone->pos.y - lbl_80410154.pos.y;
                dir.z = bone->pos.z - lbl_80410154.pos.z;
                dir.z = 0.0f;
                VecNormalize(&dir, &dir);
                Vec3Cross(&side, &dir, &up);
                Vec3Cross(&dir, &up, &side);
                fn_800A02C0(bone, &side, 0);
                fn_800A02C0(bone, &dir, 1);
                fn_800A02C0(bone, &up, 2);
            }
        }
    }
}

// The body of MtxExpandPacked (defined at the end of the file): retail inlines this copy in fn_8003FF6C's two
// loops, which only an inline defined before them gives.
static inline void PlaceToMtx(const PlaceF* src, Mtx34* dst) {
    float a = src->rot.m[0][1], b = src->rot.m[0][2], c = src->rot.m[1][0], d = src->rot.m[1][1];
    float e = src->rot.m[1][2], f = src->rot.m[2][0], g = src->rot.m[2][1], h = src->rot.m[2][2];
    float tx = src->pos.x, ty = src->pos.y, tz = src->pos.z;
    dst->m[0][0] = src->rot.m[0][0];
    dst->m[0][1] = a;
    dst->m[0][2] = b;
    dst->m[0][3] = tx;
    dst->m[1][0] = c;
    dst->m[1][1] = d;
    dst->m[1][2] = e;
    dst->m[1][3] = ty;
    dst->m[2][0] = f;
    dst->m[2][1] = g;
    dst->m[2][2] = h;
    dst->m[2][3] = tz;
}

// fn_8003FF6C: builds the skinning matrices of a model for the bone placements: one per bone, plus (models with
// skinned meshes) each such mesh's virtual bones blended from up to four bones. The matrices and their normal
// matrices go to scratch memory B (*mtx, *nrm); 0 if they would not fit.
extern "C" int fn_8003FF6C(ModelEntry* entry, ModelMesh* meshes, PlaceF* bones, int count, Mtx34** mtx,
                           Mtx33** nrm) {
    int total = count;
    u32 size;
    u32 nsize;
    Mtx34* m;
    Mtx33* n;
    Mtx34* work;
    Mtx34* dst;
    PlaceF* src;
    PlaceF* mats;
    ModelMesh* mesh;
    int base;
    int i;
    int j;
    int k;
    int l;
    int num;
    Mtx34 bm;

    if (((ModelEntryMesh*)entry)->vbones != 0) {
        mesh = meshes;
        for (i = 0; i < ((ModelEntryMesh*)entry)->meshCount; i++) {
            if (mesh->bone < 0) {
                total = count + (mesh->nWeights + ((total + 15) & ~15));
            }
            mesh++;
        }
    }
    size = total * sizeof(Mtx34);
    if (size > 0x20000) {
        return 0;
    }
    m = (Mtx34*)ScratchBAlloc(size);
    nsize = total * sizeof(Mtx33);
    n = (Mtx33*)ScratchBAlloc(nsize);
    work = (Mtx34*)ScratchAAlloc(0x20000);
    src = bones;
    dst = work;
    for (i = 0; i < count; i++) {
        PlaceToMtx(src, dst);
        src++;
        dst++;
    }
    fn_800091D4(work, m, n, count);
    base = (count + 15) & ~15;
    lbl_804D4338 += count;
    if (((ModelEntryMesh*)entry)->vbones != 0) {
        ScratchAReset();
        mesh = meshes;
        mats = (PlaceF*)ScratchAAlloc(0x20000);
        for (i = 0; i < ((ModelEntryMesh*)entry)->meshCount; i++) {
            if (mesh->bone < 0) {
                Mtx34* vm = &m[base];
                Mtx33* vn = &n[base];

                base = (count + (mesh->nWeights + base) + 15) & ~15;
                for (j = 0; j < mesh->nBones; j++) {
                    BoneWorldMatrix(&bm, &mesh->bones[j], mesh->bones[j].pos);
                    fn_8009FE18(&mats[mesh->bones[j].index], &bones[mesh->bones[j].index], &bm);
                }
                if (lbl_804D269C != 0) {
                    // Retail blends with a paired-single asm block (psq_l / ps_madd over the twelve floats, sums
                    // started from 0.0f): written as C until that asm form is settled.
                    for (j = 0; j < mesh->nWeights; j++) {
                        ModelWeight* w = &mesh->weights[j];
                        float* d = &mats[mesh->weightBase + j].rot.m[0][0];
                        float sum[12];

                        for (k = 0; k < 12; k++) {
                            sum[k] = 0.0f;
                        }
                        for (l = 0; l < w->count; l++) {
                            float* s = &mats[w->bones[l]].rot.m[0][0];

                            for (k = 0; k < 12; k++) {
                                sum[k] += s[k] * w->weights[l];
                            }
                        }
                        for (k = 0; k < 12; k++) {
                            d[k] = sum[k];
                        }
                    }
                } else {
                    for (j = 0; j < mesh->nWeights; j++) {
                        mats[mesh->weightBase + j] = mats[mesh->weights[j].bones[0]];
                    }
                }
                if (lbl_804D4370 != 0 && mesh->nWeights != 0) {
                    ScreenPrintf("VBones %d (%d original)\n", mesh->nWeights, count);
                }
                num = count + mesh->nWeights;
                src = mats;
                work = (Mtx34*)ScratchAAlloc(0x20000);
                dst = work;
                for (j = 0; j < num; j++) {
                    PlaceToMtx(src, dst);
                    src++;
                    dst++;
                }
                fn_800091D4(work, vm, vn, num);
                lbl_804D4338 += num;
            }
            mesh++;
        }
    }
    DCFlushRangeNoSync(m, size);
    DCFlushRangeNoSync(n, nsize);
    GXInvalidateVtxCache();
    *mtx = m;
    *nrm = n;
    return 1;
}
// 0x80040600: empty (called from Cube).
void fn_80040600(void) {}

// Returns word 8 of mesh `mesh` of model `id`, or 0 when out of range.
u32 ModelMeshWord(u32 id, int mesh) {
    int idx = id & 0xFFFF;
    ModelEntryMesh* e;
    if (idx < 0 || !(idx < lbl_804D4350)) {
        return 0;
    }
    e = (ModelEntryMesh*)&lbl_804D4340[idx];
    if (mesh < 0 || mesh >= e->meshCount) {
        return 0;
    }
    return e->meshes[mesh].word20;
}

void GunStateFinish8017BC5C(void* p);
void ShadowResetAll();
void* VAlloc(int size);
void VFree(void* p);
extern u32* lbl_804D434C;     // per model: the flags of its textures, -1 until collected

// Releases every model: ends the stream slots, runs the release pass and drops the shadows.
// Inline: retail starts this loop with "li r29,0; mr r30,r29", the zero copy of an inlined body.
static inline void ModelGunsFinish() {
    for (int i = 0; i < lbl_804D4350; i++) {
        GunStateFinish8017BC5C(&lbl_804D4340[i].state);
    }
}

extern "C" void fn_8004065C(void) {
    lbl_804D4358 = 1;
    ModelGunsFinish();
    fn_8003CF98();
    ShadowResetAll();
    if (lbl_804D434C != 0) {
        VFree(lbl_804D434C);
        lbl_804D434C = 0;
    }
}

// Clears the per-frame model statistics counters.
void ModelStatsReset() {
    lbl_804D4380 = 0;
    lbl_804D437C = 0;
    lbl_804D4384 = 0;
    lbl_804D4388 = 0;
    lbl_804D438C = 0;
    lbl_804D4390 = 0;
}


extern GXColor lbl_8040E154[0x800];
struct ModelFileHeader;
extern ModelFileHeader* lbl_804D433C;
extern ModelMesh* lbl_804D4344;     // every model's meshes
extern int* lbl_804D4348;           // every model's texture ids
extern int lbl_804D2698;
int FileAddHandler(int type, int (*fn)(void*, int, void*), void* arg);
struct ModelFileHeader;
extern "C" int fn_80043270(void* data, int size, void* arg);
void ShadowResetAll();
extern "C" void fn_80234AD8();
int FxLookupScrollType(const u8* name);

// Resets the model table and its colour/parameter caches and registers the stream handler.
void ModelTableInit() {
    int i;
    ModelSelectParams(0);
    for (i = 0; i < 0x800; i++) {
        lbl_8040E154[i].r = lbl_8040E154[i].g = lbl_8040E154[i].b = 0;
        lbl_8040E154[i].a = 0xFF;
    }
    lbl_804D433C = 0;
    lbl_804D4340 = 0;
    lbl_804D4344 = 0;
    lbl_804D4348 = 0;
    lbl_804D4350 = 0;
    FileAddHandler(0x2B, fn_80043270, 0);
    ShadowResetAll();
    fn_80234AD8();
    lbl_804D2698 = FxLookupScrollType((const u8*)"EXPAND");
}

// Queues the model draw described by the request, adding the "queued" flag.
void ModelDrawQueue(ModelDraw* d) {
    fn_80040AE0(d->model, d->anim, &d->params, d->mtx, d->nrm, d->flag, &d->pos, d->hasSkin != 0 ? &d->lights : 0,
                d->extra, d->flags | 4);
}

// Sources of a material's colours, as GfxSetSrcsAndColor takes them: colour and alpha source (0: the colour here)
// and the colour.
struct ModelSrcs {
    int colorSrc;           // 0x00
    int alphaSrc;           // 0x04
    GXColor color;          // 0x08
};

// The material a model is drawn with (0x280 bytes; the layout of u_80112308.cpp, which fills it;
// `amb` and `mat` are three fields each there, but fn_80040AE0 copies `mat` as one block).
struct GfxMaterial {
    int enable;             // 0x00
    int useAmb;             // 0x04
    int useSpec;            // 0x08
    u32 lightMask;          // 0x0C
    int unk10;              // 0x10
    int specular;           // 0x14
    ModelSrcs amb;          // 0x18
    ModelSrcs mat;          // 0x24
    GXColor matDefault;     // 0x30
    int unk34;              // 0x34
    int unk38;              // 0x38
    GXColor ambient;        // 0x3C
    struct {
        GXLightID id;       // 0x00: GX_LIGHT_NULL when unused
        GXLightObj obj;     // 0x04
        int index;          // 0x44: indexed load when >= 0
    } lights[8];            // 0x40
};

// The light set fn_80041B64 builds and the material made from it (the object is 0x49C bytes in symbols.txt; the
// end is unknown).
struct ModelGlow {
    ModelLights lights;     // 0x000
    GfxMaterial material;   // 0x200
};

extern ModelGlow lbl_80410184;
extern int lbl_804D26A0;    // light fade: start and end distance
extern int lbl_804D26A4;
extern int lbl_804D26A8;    // fog fade
extern int lbl_804D26AC;
extern int lbl_804D26B0;    // parameter colour fade with render flag 0x1000
extern int lbl_804D26B4;
extern int lbl_804D26B8;    // parameter colour fade with render flag 0x8000
extern int lbl_804D26BC;
extern int lbl_804D4368;    // skip the queued instances
extern float lbl_804D26CC;
extern "C" {
void fn_80042F18(void* p);
u32 fn_80010000(int id);
u32 fn_800102F8(int id);
int fn_80010448(int id, int mode);
int fn_80010330(int id, int mode);
void fn_80105D84(int clock);
void fn_80008AD8(void* state);
void fn_8000895C(void* state);
int fn_800388A4(int model, int node);
GXTexObj* fn_8011566C(GXBool clear, u8 sync, short* rect);
GXTexObj* fn_80115A34(GXBool clear, u8 sync, short* rect);
void fn_800961A0(u8 ref, u8 r, u8 g, u8 b, GXTexObj* tex, short* rect);
void fn_80096298(u8 ref, u8 r, u8 g, u8 b, GXTexObj* tex, short* rect);
void fn_80095E28(u8 r, u8 g, u8 b, GXTexObj* tex, short* rect);
void fn_80095D60(GXTexObj* tex, short* rect, float level);
void fn_80095AD8(int level, GXTexObj* tex, short* rect);
void fn_800959C8(GXTexObj* tex, short* rect, float phase, float step);
}
void GfxSetCopyFilter(int mode);
void GfxSetLightingEnable(int on, int* out);
int GfxSetSrcsAndColor(int* srcs, GfxMaterial* out);
void TevSetBaseMtx(float mtx[][4]);
void TevSetKColor2(GXColor* color);
void TevSetKColor1Grey(float level);
void GfxSetFogB(int on);
void FxUpdateProximityFade(float* pos);
void FxSetScrollType(unsigned int type);
unsigned int* FxResolveScrollEntry(unsigned int* key);
unsigned int FxApplyEntryFlags(unsigned int key, int value);
int IsEntryFlagSet(unsigned int param);
extern "C" int fn_8000FECC(int tex);

extern "C" {
void fn_80112D84(void* record, int mode, void* out, float scale);
void fn_800887A0(void);
void fn_800887B4(int scroll, int scale, int p08, int p0C, int p10, int p14, int p18);
int fn_80037C54(u32 id, int node, u8* color);
int fn_8003819C(u32 id, u8* color);
void fn_8000FF7C(void);
void fn_8004189C(ModelLights* lights, Vec3* pos, u8 r, u8 g, u8 b, u8 a, GfxMaterial* out, int flip, int alpha);
void fn_80041B64(ModelLights* lights, Vec3* pos, u8 r, u8 g, u8 b, u8 a, GfxMaterial* out, int flip, int alpha);
void fn_80041D90(int model, ModelMesh* mesh, ModelPrim* prim, int srcResult, ModelLights* lights,
                 GfxMaterial* material, int* srcs, Vec3* pos, float fade, float fog, Mtx34* mtx, Mtx33* nrm,
                 int mode, int flags, int cull);
void fn_80042294(int effect, ModelMesh* mesh, int model, int slot, Mtx34* mtx, Mtx33* nrm);
}
void GfxSetTint(int slot, u8* color);
void GfxSetBlendColor(u8 r, u8 g, u8 b, u8 a, int mode);
void GfxSetFlag1(int on);
void GfxSetFlag2(int on);
void GfxSetFlag10B(int on);
int GfxFlag1Set();
void GfxCaptureFrame(float level, int on, u8 r, u8 g, u8 b, u8 a);
void TevSetKColor3(int key, u8 r, u8 g, u8 b, u8 a);
void FxSetProximityScale(float value);
int ClearEntryFlags(unsigned int param);

// Draws model `model` (sub-model in the high half) with the skinning matrices `mtx` / `nrm`: sets up the material
// for the render flags (4: outline pass, 1: unlit, 0x100, 2 and 0x8000: light sets of their own, 0x40: from a
// captured frame), then draws each shown mesh, primitive by primitive, or queues its screen effect. `mode` is 0 for
// the opaque pass.
extern "C" void fn_80040AE0(u32 model, int flags, ModelParams* params, Mtx34* mtx, Mtx33* nrm, int count, Vec3* pos,
                            ModelLights* lights, int alpha, int mode) {
    int idx = model & 0xFFFF;
    int cull = 1;
    GfxMaterial material;
    ModelSrcs srcs;
    ModelSrcs meshSrcs;
    Vec3 delta;
    u8 color[4];
    ModelEntry* entry;
    ModelMesh* mesh;
    u16* nodes;
    u16* node;
    float dist;
    float lightFade;
    float fogFade;
    float fade;
    int srcResult;
    int base;
    int meshBase;
    int glow;
    int i;
    int p;

    PSVECSubtract(&lbl_80410154.pos, pos, &delta);
    dist = PSVECMag(&delta);
    if (!(lbl_804D434C[idx] & 0x80000)) {
        if (lbl_804D26A4 <= lbl_804D26A0) {
            lbl_804D26A4 = lbl_804D26A0 + 100;
        }
        lightFade = 1.0f - (dist - lbl_804D26A0) / (lbl_804D26A4 - lbl_804D26A0);
        if (lightFade < 0.004f) {
            lightFade = 0.0f;
        } else if (lightFade > 1.0f) {
            lightFade = 1.0f;
        }
        if (lbl_804D26AC <= lbl_804D26A8) {
            lbl_804D26AC = lbl_804D26A8 + 100;
        }
        fogFade = 1.0f - (dist - lbl_804D26A8) / (lbl_804D26AC - lbl_804D26A8);
        if (fogFade < 0.004f) {
            fogFade = 0.0f;
            GfxSetFogB(0);
        } else if (fogFade > 1.0f) {
            fogFade = 1.0f;
        }
    } else {
        lightFade = fogFade = 1.0f;
    }
    TevSetKColor1Grey(fogFade * lbl_804D26CC);
    if (params->w0 & 0x1000) {
        if (lbl_804D26B4 <= lbl_804D26B0) {
            lbl_804D26B4 = lbl_804D26B0 + 100;
        }
        fade = 1.0f - (dist - lbl_804D26B0) / (lbl_804D26B4 - lbl_804D26B0);

        if (fade < 0.004f) {
            return;
        }
        if (fade > 1.0f) {
            fade = 1.0f;
        }
        params->w10 = (int)(params->w10 * fade);
        params->w14 = (int)(params->w14 * fade);
        params->w18 = (int)(params->w18 * fade);
    }
    if (params->w0 & 0x8000) {
        if (lbl_804D26BC <= lbl_804D26B8) {
            lbl_804D26BC = lbl_804D26B8 + 100;
        }
        fade = 1.0f - (dist - lbl_804D26B8) / (lbl_804D26BC - lbl_804D26B8);

        if (fade < 0.004f) {
            return;
        }
        if (fade > 1.0f) {
            fade = 1.0f;
        }
        params->w10 = (int)(params->w10 * fade);
        params->w14 = (int)(params->w14 * fade);
        params->w18 = (int)(params->w18 * fade);
    }
    GXSetArray(GX_POS_MTX_ARRAY, mtx, 0x30);
    GXSetArray(GX_TEX_MTX_ARRAY, mtx, 0x30);
    GXSetArray(GX_NRM_MTX_ARRAY, nrm, 0x24);
    entry = &lbl_804D4340[idx];
    mesh = (ModelMesh*)fn_8003DEFC(entry);
    nodes = fn_80037BAC(idx);
    GXColor tint0 = params->col[0];
    GfxSetTint(0, &tint0.r);
    GXColor tint1 = params->col[1];
    GfxSetTint(1, &tint1.r);
    if (!(flags & 4)) {
        if (flags & 1) {
            fn_80112D84(0, 0x2F, &material, 1.0f);
            if (flags & 0x80) {
                if (flags & 0x200) {
                    GfxSetBlendColor(params->w20, params->w24, params->w28, params->w2C, -4);
                } else if (flags & 0x400) {
                    GfxSetBlendColor(params->w20, params->w24, params->w28, params->w2C, -5);
                } else {
                    GfxSetBlendColor(params->w20, params->w24, params->w28, params->w2C, -3);
                }
                GfxSetFlag1(1);
            }
        } else if (flags & 0x100) {
            fn_8004189C(lights, pos, params->w10, params->w14, params->w18, params->w1C, &material,
                        params->w0 & 0x1800, 0);
            GfxSetFlag2(1);
            if (0.0f != params->f4) {
                fn_800887B4(lbl_804D2698, (int)(4096.0f * params->f4), 0x7F, 0xFF, 0, 0, 0);
            }
        } else if (flags & 2) {
            fn_80112D84(lights, 0x3F, &material, lightFade);
        } else if (flags & 0x40) {
            fn_80112D84(0, 0, &material, 1.0f);
            GfxCaptureFrame(params->fC, 1, params->w10, params->w14, params->w18, params->w1C);
        } else if (flags & 0x8000) {
            // The opacity swings up and down between 64/255 and 159/255.
            int pulse = lbl_804D4378 / 8 % 190;

            if (pulse > 95) {
                pulse = 95 - (pulse - 95);
            }
            params->w1C = (int)(params->w1C * ((pulse + 64) / 255.0f));
            alpha = params->w1C;
            fn_80041B64(lights, pos, params->w10, params->w14, params->w18, params->w1C, &material, 0, 0);
            fn_80112D84(lights, 0x2F, &material, lightFade);
        } else {
            fn_80112D84(lights, 0x2F, &material, lightFade);
            if (flags & 0x80) {
                GfxSetBlendColor(params->w20, params->w24, params->w28, params->w2C, -3);
                GfxSetFlag1(1);
            }
        }
        GfxSetCullMode(GX_CULL_FRONT);
    } else {
        if (!(flags & 0x10)) {
            fn_80112D84(0, 0, &material, 1.0f);
            GfxSetBlendColor(params->w10, params->w14, params->w18, params->w1C, -3);
            GfxSetFlag1(1);
        } else {
            fn_8004189C(lights, pos, params->w10, params->w14, params->w18, params->w1C, &material,
                        params->w0 & 0x1800, params->w0 & 0x1000);
            if (!(flags & 0x1000)) {
                GfxSetFlag2(1);
            }
        }
        if (0.0f != params->f4) {
            fn_800887B4(lbl_804D2698, (int)(4096.0f * params->f4), 0x7F, 0xFF, 0, 0, 0);
        }
        GfxSetCullMode(GX_CULL_BACK);
        cull = 2;
    }
    srcResult = GfxSetMaterial(&material);
    GXColor konst = material.matDefault;
    TevSetKColor2(&konst);
    TevSetKColor3(alpha != 0xFF, 0xFF, 0xFF, 0xFF, alpha);
    meshSrcs.colorSrc = 0;
    meshSrcs.alphaSrc = 0;
    if (GfxFlag1Set() != 0) {
        srcs = material.mat;
    } else if (fn_8003819C(model, color) != 0) {
        srcs.colorSrc = 0;
        srcs.alphaSrc = 0;
        srcs.color.r = color[0];
        srcs.color.g = color[1];
        srcs.color.b = color[2];
        srcs.color.a = color[3];
    } else {
        srcs.colorSrc = 1;
        srcs.alphaSrc = 1;
    }
    if (flags & 8) {
        GXSetColorUpdate(0);
    } else {
        GXSetColorUpdate(1);
    }
    GfxSetVtxDesc(7);
    GXSetAlphaUpdate(1);
    FxUpdateProximityFade(&pos->x);
    FxSetScrollType((unsigned int)lights);
    FxSetProximityScale(alpha);
    base = (count + 15) & ~15;
    glow = flags & 0x8000;
    if (glow != 0) {
        int kind = fn_80010448(mesh->prims->tex, mode);

        if (mode != 0 && kind == 2) {
            fn_80010330(mesh->prims->tex, mode);
        }
        fn_80105D84(lbl_804D4378);
        fn_80112D84(&lbl_80410184.lights, 0x105, &lbl_80410184.material, 1.0f);
        GfxSetMaterial(&lbl_80410184.material);
        GfxSetFlag10B(1);
    }
    node = nodes;
    for (i = 0; i < ((ModelEntryMesh*)entry)->meshCount; node++, mesh++, i++) {
        if (!(mesh->word20 & 0x40000)) {
            if (mesh->bone < 0) {
                meshBase = base;
                base = mesh->nWeights + base;
                base = count + base;
                base = (base + 15) & ~15;
            }
            if (fn_800388A4(model, *node) != 0 && !(mesh->word20 & 0x1000)) {
                int effect = mesh->word20 & 0xF;

                if (effect != 0) {
                    if (mode == 0) {
                        fn_80042294(effect, mesh, model, i, mtx, nrm);
                    }
                } else {
                    ModelSrcs* src;
                    Mtx34* meshMtx;
                    Mtx33* meshNrm;

                    if (flags & 0x2000) {
                        if (flags & 0x200) {
                            GfxSetBlendColor(params->meshColors[i].r, params->meshColors[i].g,
                                             params->meshColors[i].b, params->meshColors[i].a, -4);
                        } else if (flags & 0x400) {
                            GfxSetBlendColor(params->meshColors[i].r, params->meshColors[i].g,
                                             params->meshColors[i].b, params->meshColors[i].a, -5);
                        } else {
                            GfxSetBlendColor(params->meshColors[i].r, params->meshColors[i].g,
                                             params->meshColors[i].b, params->meshColors[i].a, -3);
                        }
                        fn_8000FF7C();
                        GfxSetFlag1(1);
                    }
                    if (GfxFlag1Set() == 0 && fn_80037C54(model, *node, color) != 0) {
                        meshSrcs.color.r = color[0];
                        meshSrcs.color.g = color[1];
                        meshSrcs.color.b = color[2];
                        meshSrcs.color.a = color[3];
                        src = &meshSrcs;
                    } else {
                        src = &srcs;
                    }
                    if (mesh->bone >= 0) {
                        meshMtx = mtx;
                        meshNrm = nrm;
                        GXLoadPosMtxIndx((u16)mesh->bone, 0);
                        GXLoadNrmMtxIndx3x3((u16)mesh->bone, 0);
                        TevSetBaseMtx(mtx[mesh->bone].m);
                    } else {
                        meshMtx = &mtx[meshBase];
                        meshNrm = &nrm[meshBase];
                        GXSetArray(GX_POS_MTX_ARRAY, meshMtx, 0x30);
                        GXSetArray(GX_TEX_MTX_ARRAY, meshMtx, 0x30);
                        GXSetArray(GX_NRM_MTX_ARRAY, meshNrm, 0x24);
                    }
                    for (p = 0; p < mesh->nPrims; p++) {
                        GfxMaterial* mat = &material;

                        if (glow != 0) {
                            mat = &lbl_80410184.material;
                        }
                        fn_80041D90(model, mesh, &mesh->prims[p], srcResult, lights, mat, &src->colorSrc, pos,
                                    lightFade, fogFade, meshMtx, meshNrm, mode, flags, cull);
                    }
                    if (mesh->bone < 0) {
                        GXSetArray(GX_POS_MTX_ARRAY, mtx, 0x30);
                        GXSetArray(GX_TEX_MTX_ARRAY, mtx, 0x30);
                        GXSetArray(GX_NRM_MTX_ARRAY, nrm, 0x24);
                    }
                }
            }
        }
    }
    GfxSetFogB(1);
    GXSetColorUpdate(1);
    GfxSetCullMode(GX_CULL_FRONT);
    fn_800887A0();
    GfxSetFlag1(0);
    GfxSetFlag2(0);
    GfxCaptureFrame(0.0f, 0, 0, 0, 0, 0);
    GfxSetFlag10B(0);
    ClearEntryFlags(model);
    GfxSetMaterial(0);
    TevSetKColor3(0, 0xFF, 0xFF, 0xFF, 0xFF);
}

// Second C stand-in for the VecNormalize block, used by the two light set-ups below: retail has no call here,
// so it takes the reciprocal square root instruction rather than sqrt().
static inline void VecNormalizeLight(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
    }
}

// Builds the shading record of a model from the alpha-applying lights of `lights`; without any, from one parallel
// light pointing from the camera towards `pos` (horizontally), reversed by `flip`.
extern "C" void fn_8004189C(ModelLights* lights, Vec3* pos, u8 r, u8 g, u8 b, u8 a, GfxMaterial* out, int flip,
                            int alpha) {
    ModelLights set;
    int i;

    set.applyAmbient = 1;
    set.count = 0;
    set.ambient.r = 0;
    set.ambient.g = 0;
    set.ambient.b = 0;
    set.ambient.a = alpha != 0 ? 0xFF : 0;
    set.applySpecular = 0;
    if (lights != 0) {
        for (i = 0; i < lights->count; i++) {
            if (lights->light[i].applyAlpha == 1) {
                set.light[set.count] = lights->light[i];
                set.count++;
            }
        }
    }
    if (set.count == 0) {
        ModelLight* light = &set.light[0];
        Vec3 dir;

        set.count = 1;
        light->type = 0;
        light->applyAlpha = alpha == 0;
        light->color[0] = 1.0f;
        light->color[1] = 1.0f;
        light->color[2] = 1.0f;
        light->color[3] = 1.0f;
        dir.x = pos->x - lbl_80410154.pos.x;
        dir.y = pos->y - lbl_80410154.pos.y;
        dir.z = pos->z - lbl_80410154.pos.z;
        dir.z = 0.0f;
        VecNormalizeLight(&light->dir, &dir);
        if (flip != 0) {
            light->dir.x *= -1.0f;
            light->dir.y *= -1.0f;
            light->dir.z *= -1.0f;
        }
        light->unk38 = -0x20;
    }
    fn_80112D84(&set, 0x105, out, 1.0f);
    out->mat.colorSrc = 0;
    out->mat.alphaSrc = 0;
    out->mat.color.r = r;
    out->mat.color.g = g;
    out->mat.color.b = b;
    out->mat.color.a = a;
}

// Sets up the light set for a model at `pos`: three parallel lights of the given colour, one from the camera
// (horizontally), one from above and one from below.
extern "C" void fn_80041B64(ModelLights* lights, Vec3* pos, u8 r, u8 g, u8 b, u8 a, GfxMaterial* out, int flip,
                            int alpha) {
    float red = r / 255.0f;
    float green = g / 255.0f;
    float blue = b / 255.0f;
    float opacity = a / 255.0f;
    Vec3 dir;

    lbl_80410184.lights.count = 0;
    lbl_80410184.lights.applyAmbient = 1;
    lbl_80410184.lights.ambient.r = 0;
    lbl_80410184.lights.ambient.g = 0;
    lbl_80410184.lights.ambient.b = 0;
    lbl_80410184.lights.ambient.a = 0;
    lbl_80410184.lights.applySpecular = 0;
    lbl_80410184.lights.count = 3;

    lbl_80410184.lights.light[0].type = 0;
    lbl_80410184.lights.light[0].applyAlpha = 1;
    lbl_80410184.lights.light[0].color[0] = red;
    lbl_80410184.lights.light[0].color[1] = green;
    lbl_80410184.lights.light[0].color[2] = blue;
    lbl_80410184.lights.light[0].color[3] = opacity;
    dir.x = pos->x - lbl_80410154.pos.x;
    dir.y = pos->y - lbl_80410154.pos.y;
    dir.z = pos->z - lbl_80410154.pos.z;
    dir.z = 0.0f;
    VecNormalizeLight(&lbl_80410184.lights.light[0].dir, &dir);
    lbl_80410184.lights.light[0].unk38 = -0x20;

    lbl_80410184.lights.light[1].type = 0;
    lbl_80410184.lights.light[1].applyAlpha = 1;
    lbl_80410184.lights.light[1].color[0] = red;
    lbl_80410184.lights.light[1].color[1] = green;
    lbl_80410184.lights.light[1].color[2] = blue;
    lbl_80410184.lights.light[1].color[3] = opacity;
    lbl_80410184.lights.light[1].dir.x = 0.0f;
    lbl_80410184.lights.light[1].dir.y = 0.0f;
    lbl_80410184.lights.light[1].dir.z = 1.0f;
    lbl_80410184.lights.light[1].unk38 = -0x20;

    lbl_80410184.lights.light[2].type = 0;
    lbl_80410184.lights.light[2].applyAlpha = 1;
    lbl_80410184.lights.light[2].color[0] = red;
    lbl_80410184.lights.light[2].color[1] = green;
    lbl_80410184.lights.light[2].color[2] = blue;
    lbl_80410184.lights.light[2].color[3] = opacity;
    lbl_80410184.lights.light[2].dir.x = 0.0f;
    lbl_80410184.lights.light[2].dir.y = 0.0f;
    lbl_80410184.lights.light[2].dir.z = -1.0f;
    lbl_80410184.lights.light[2].unk38 = -0x20;
}

// A translucent mesh primitive kept until the deferred pass (0x2C4 bytes).
struct ModelDeferred {
    int model;          // 0x000
    ModelMesh* mesh;    // 0x004
    ModelPrim* prim;    // 0x008
    ModelLights* lights;    // 0x00C: copy, or 0
    GfxMaterial material;   // 0x010
    float fade;         // 0x290: unused by the draw callback
    float fog;          // 0x294
    u8 state[0x14];     // 0x298: render state saved with fn_80008AD8
    Mtx34* mtx;         // 0x2AC
    Mtx33* nrm;         // 0x2B0
    Vec3 pos;           // 0x2B4
    int cull;           // 0x2C0
};

// Loads the position and normal matrices a skinned primitive refers to (retail repeats this block in
// fn_80041D90, fn_80042BB4 (twice) and fn_80042F18).
static inline void ModelLoadPrimMtx(ModelPrim* prim) {
    int i;
    int slot = 0;

    for (i = 0; i < prim->nIds; i++) {
        GXLoadPosMtxIndx((u16)prim->ids[i], slot);
        GXLoadNrmMtxIndx3x3((u16)prim->ids[i], slot);
        slot += 3;
    }
}

// A material as fn_80041D90 copies it: whole doubles.
struct GfxMaterialData {
    double data[0x50];
};

// Saves a primitive for the deferred pass (the block is repeated twice in fn_80041D90).
static inline void ModelPrimDefer(int model, ModelMesh* mesh, ModelPrim* prim, ModelLights* lights,
                                  GfxMaterial* material, Vec3* pos, float fade, float fog, Mtx34* mtx, Mtx33* nrm,
                                  int cull) {
    int layer = fn_8000FECC(prim->tex);
    ModelDeferred* d = (ModelDeferred*)ScratchBAlloc(sizeof(ModelDeferred));

    d->model = model;
    d->mesh = mesh;
    d->prim = prim;
    d->mtx = mtx;
    d->nrm = nrm;
    d->pos.x = pos->x;
    d->pos.y = pos->y;
    d->pos.z = pos->z;
    d->cull = cull;
    if (lights != 0) {
        ModelLights* copy = (ModelLights*)ScratchBAlloc(sizeof(ModelLights));

        memcpy(copy, lights, sizeof(ModelLights));
        d->lights = copy;
    } else {
        d->lights = 0;
    }
    fn_80008AD8(d->state);
    *(GfxMaterialData*)&d->material = *(GfxMaterialData*)material;
    d->fade = fade;
    d->fog = fog;
    DeferAdd(layer, pos, fn_80042F18, d);
}

// Draws one primitive of a model's mesh: at once when opaque, otherwise (translucent texture or material,
// texture kind 2) through the deferred pass.
extern "C" void fn_80041D90(int model, ModelMesh* mesh, ModelPrim* prim, int srcResult, ModelLights* lights,
                            GfxMaterial* material, int* srcs, Vec3* pos, float fade, float fog, Mtx34* mtx,
                            Mtx33* nrm, int mode, int flags, int cull) {
    int tex = prim->tex;
    int kind;

    if (mode != 0 && (fn_80010000(tex) & 0x8000)) {
        if (mode & 2) {
            return;
        }
        mode &= ~1;
    }
    if (fn_800102F8(prim->tex) & 0x4000) {
        return;
    }
    if (!(mode & 2)) {
        u8 unlit = 0;

        if ((mesh->word20 & 0x10) || (prim->flags & 0x20) || (fn_80010000(prim->tex) & 0x10000)) {
            unlit = 1;
        }
        int off = unlit;
        if (flags & 0x8000) {
            off = 0;
        }
        GfxSetLightingEnable(!off, (int*)material);
        srcResult = GfxSetSrcsAndColor(srcs, material);
    }
    if (mode != 0 || (!(prim->flags & 0x10000) && srcResult != 1)) {
        if (!(flags & 0x8000)) {
            kind = fn_80010448(tex, mode);
            if (mode != 0 && kind == 2) {
                kind = fn_80010330(tex, mode);
            }
        }
        if (kind != 2) {
            if (kind != 0) {
                if (flags & 0x1000) {
                    fn_80105D84(lbl_804D4378);
                }
                if (mesh->bone < 0) {
                    ModelLoadPrimMtx(prim);
                    TevSetBaseMtx(mtx[prim->ids[0]].m);
                }
                FxApplyEntryFlags(model, prim->tex);
                if (kind == 8 || IsEntryFlagSet(model)) {
                    prim = (ModelPrim*)FxResolveScrollEntry((unsigned int*)prim);
                }
                if (prim != 0) {
                    ModelPrimDraw(prim);
                }
            }
        } else {
            ModelPrimDefer(model, mesh, prim, lights, material, pos, fade, fog, mtx, nrm, cull);
        }
    } else {
        ModelPrimDefer(model, mesh, prim, lights, material, pos, fade, fog, mtx, nrm, cull);
    }
}

// Queues a model instance to be redrawn with a screen effect (retail expands this four times in fn_80042294,
// each copy with its own box on the stack).
static inline void ModelQueueInstance(int anim, int model, int slot, Mtx34* mtx, Mtx33* nrm, int r0, int g0,
                                      int b0, int r1, int g1, int b1) {
    if (lbl_804D4330 < 0x40) {
        ModelInstance* inst = (ModelInstance*)ScratchBAlloc(sizeof(ModelInstance));
        float box[6];

        lbl_8040E054[lbl_804D4330++] = inst;
        inst->model = model;
        inst->slot = slot;
        inst->mtx = mtx;
        inst->nrm = nrm;
        inst->anim = anim;
        inst->color0.x = r0;
        inst->color0.y = g0;
        inst->color0.z = b0;
        inst->color1.x = r1;
        inst->color1.y = g1;
        inst->color1.z = b1;
        fn_8016D864(box, fn_8003A1C0(model));
        inst->rect[0] = 0;
        inst->rect[1] = lbl_804D2568;
        inst->rect[2] = 0;
        inst->rect[3] = lbl_804D256C;
    }
}

// Queues the effect named by the low bits of a mesh's word 8.
extern "C" void fn_80042294(int effect, ModelMesh* mesh, int model, int slot, Mtx34* mtx, Mtx33* nrm) {
    int r0 = mesh->color0.r;
    int g0 = mesh->color0.g;
    int b0 = mesh->color0.b;
    int r1 = mesh->color1.r;
    int g1 = mesh->color1.g;
    int b1 = mesh->color1.b;

    switch (effect) {
    case 1:
        ModelQueueInstance(0, model, slot, mtx, nrm, r0, g0, b0, r1, g1, b1);
        break;
    case 2:
        ModelQueueInstance(1, model, slot, mtx, nrm, r0, g0, b0, r1, g1, b1);
        break;
    case 4:
        ModelQueueInstance(2, model, slot, mtx, nrm, r0, g0, b0, r1, g1, b1);
        break;
    case 8:
        ModelQueueInstance(3, model, slot, mtx, nrm, r0, g0, b0, r1, g1, b1);
        break;
    }
}

void ModelDrawOpaque(void* m);
void ModelDrawBackFront(void* m);
void ModelDrawFrontBack(void* m);
void ModelDrawKonst(void* m);

// Draws one queued instance with its screen effect.
extern "C" void fn_8004256C(ModelInstance* inst, int flag) {
    GXTexObj* tex;
    int anim;

    if (lbl_804D4368 != 0) {
        return;
    }
    GfxSetMaterial(0);
    anim = inst->anim;
    GXSetArray(GX_POS_MTX_ARRAY, inst->mtx, 0x30);
    GXSetArray(GX_NRM_MTX_ARRAY, inst->nrm, 0x24);
    switch (anim & ~0x80) {
    case 0:
        ModelDrawKonst(inst);
        GfxSetCopyFilter(0);
        tex = fn_8011566C(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            fn_80096298(0x7F, inst->color0.x, inst->color0.y, inst->color0.z, tex, inst->rect);
        }
        break;
    case 1:
        ModelDrawKonst(inst);
        GfxSetCopyFilter(0);
        tex = fn_8011566C(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            fn_800961A0(0x7F, inst->color0.x, inst->color0.y, inst->color0.z, tex, inst->rect);
        }
        break;
    case 2:
        GfxSetCopyFilter(0);
        ModelDrawFrontBack(inst);
        tex = fn_8011566C(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            fn_80096298(0, inst->color0.x, inst->color0.y, inst->color0.z, tex, inst->rect);
        }
        break;
    case 3:
        GfxSetCopyFilter(0);
        ModelDrawFrontBack(inst);
        tex = fn_8011566C(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            fn_800961A0(0, inst->color0.x, inst->color0.y, inst->color0.z, tex, inst->rect);
        }
        break;
    case 4:
        GfxSetCopyFilter(0);
        tex = fn_80115A34(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            ModelDrawBackFront(inst);
            fn_80095E28(inst->color0.x, inst->color0.y, inst->color0.z, tex, inst->rect);
        }
        break;
    case 0x45:
        GfxSetCopyFilter(0);
        tex = fn_80115A34(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            ModelDrawFrontBack(inst);
            fn_80095D60(tex, inst->rect, inst->color0.x / 127.0f);
        }
        break;
    case 0x46:
        GfxSetCopyFilter(0);
        tex = fn_80115A34(GX_FALSE, 1, 0);
        if (tex != 0) {
            ModelDrawOpaque(inst);
            fn_80095AD8(inst->color0.x, tex, 0);
        }
        break;
    case 0x47:
        GfxSetCopyFilter(0);
        tex = fn_80115A34(GX_FALSE, 1, inst->rect);
        if (tex != 0) {
            ModelDrawBackFront(inst);
            fn_80095AD8(inst->color0.x, tex, inst->rect);
        }
        break;
    case 0x48:
        GfxSetCopyFilter(0);
        tex = fn_80115A34(GX_FALSE, 1, 0);
        if (tex != 0) {
            ModelDrawOpaque(inst);
            fn_800959C8(tex, 0, lbl_804D4378 * 3, 0.005f);
        }
        break;
    }
}
// Draws the model in the plain opaque pass.
void ModelDrawOpaque(void* m) {
    fn_80096390(0xFF, 0);
    GfxSetVtxDesc(7);
    fn_8010D024();
    GfxSetBlendMode(0, 1, 1, 3);
    GXSetZMode(1, GX_LEQUAL, 0);
    GfxSetCullMode(GX_CULL_NONE);
    GXSetDstAlpha(1, 0);
    fn_80042BB4(m);
    GXSetDstAlpha(0, 0);
}

// Two-sided draw, back faces first (colour from the model at +0x2C).
void ModelDrawBackFront(void* m) {
    fn_80096390(0xFF, (char*)m + 0x2C);
    GfxSetVtxDesc(7);
    fn_8010D024();
    GfxSetBlendMode(1, 1, 1, 3);
    GXSetZMode(1, GX_ALWAYS, 0);
    GfxSetCullMode(GX_CULL_BACK);
    GXSetDstAlpha(1, 0);
    fn_80042BB4(m);
    GXSetZMode(1, GX_GREATER, 0);
    GfxSetCullMode(GX_CULL_FRONT);
    GXSetDstAlpha(1, 0xFF);
    fn_80042BB4(m);
    GXSetDstAlpha(0, 0);
}

// Two-sided draw, front faces first.
void ModelDrawFrontBack(void* m) {
    fn_80096390(0, (char*)m + 0x2C);
    GfxSetVtxDesc(7);
    fn_8010D024();
    GfxSetBlendMode(1, 1, 1, 3);
    GXSetZMode(1, GX_ALWAYS, 0);
    GfxSetCullMode(GX_CULL_BACK);
    GXSetDstAlpha(1, 0xFF);
    fn_80042BB4(m);
    GXSetZMode(1, GX_GREATER, 0);
    GfxSetCullMode(GX_CULL_FRONT);
    GXSetDstAlpha(1, 0);
    fn_80042BB4(m);
    GXSetDstAlpha(0, 0);
}

// Two-pass draw with a constant TEV konst colour.
void ModelDrawKonst(void* m) {
    GXColor konst = lbl_804D6208;
    fn_80096390(0x7F, (char*)m + 0x2C);
    GXSetZMode(1, GX_GREATER, 0);
    GfxSetVtxDesc(7);
    GXColor kc = konst;
    GXSetTevKColor(GX_KCOLOR0, kc);
    fn_8010CF00();
    GfxSetBlendMode(1, 1, 1, 3);
    GfxSetCullMode(GX_CULL_BACK);
    fn_80042BB4(m);
    GfxSetBlendMode(3, 1, 1, 3);
    GfxSetCullMode(GX_CULL_FRONT);
    fn_80042BB4(m);
}

// Draws every primitive of one mesh (retail expands this twice in fn_80042BB4).
static inline void ModelMeshDraw(ModelMesh* mesh) {
    int i;

    if (mesh->bone >= 0) {
        GXLoadPosMtxIndx((u16)mesh->bone, 0);
        GXLoadNrmMtxIndx3x3((u16)mesh->bone, 0);
    }
    for (i = 0; i < mesh->nPrims; i++) {
        ModelPrim* prim = &mesh->prims[i];

        if (mesh->bone < 0) {
            ModelLoadPrimMtx(prim);
        }
        ModelPrimDraw(prim);
    }
}

// Draws a queued model instance: its one mesh, or every mesh whose node is shown.
extern "C" void fn_80042BB4(void* m) {
    ModelInstance* inst = (ModelInstance*)m;
    int idx = inst->model & 0xFFFF;
    ModelEntry* e = &lbl_804D4340[idx];
    ModelMesh* meshes;

    if (e->hasData != 0) {
        meshes = (ModelMesh*)e->data;
    } else {
        meshes = 0;
    }

    if (meshes == 0) {
        return;
    }
    if (inst->slot >= 0) {
        if (inst->slot < ((ModelEntryMesh*)e)->meshCount) {
            ModelMeshDraw(&meshes[inst->slot]);
        }
    } else {
        u16* nodes = fn_80037BAC(idx);
        int i;

        for (i = 0; i < ((ModelEntryMesh*)e)->meshCount; i++) {
            if (fn_800388A4(inst->model, *nodes) != 0) {
                ModelMeshDraw(meshes);
            }
            meshes++;
            nodes++;
        }
    }
}

// Deferred pass callback: draws one saved primitive with its material and matrices.
extern "C" void fn_80042F18(void* p) {
    ModelDeferred* d = (ModelDeferred*)p;
    ModelMesh* mesh;
    ModelPrim* prim;
    int kind;

    GfxSetVtxDesc(7);
    mesh = d->mesh;
    prim = d->prim;
    if (mesh == 0 || prim == 0) {
        return;
    }
    GXSetArray(GX_POS_MTX_ARRAY, d->mtx, 0x30);
    GXSetArray(GX_TEX_MTX_ARRAY, d->mtx, 0x30);
    GXSetArray(GX_NRM_MTX_ARRAY, d->nrm, 0x24);
    FxUpdateProximityFade(&d->pos.x);
    GfxSetMaterial(&d->material);
    FxSetScrollType((unsigned int)d->lights);
    if (0.0f == d->fog) {
        GfxSetFogB(0);
    } else {
        TevSetKColor1Grey(d->fog * lbl_804D26CC);
    }
    GXColor color = d->material.matDefault;
    TevSetKColor2(&color);
    fn_8000895C(d->state);
    GfxSetCullMode((GXCullMode)(d->cull));
    if (mesh->bone >= 0) {
        GXLoadPosMtxIndx((u16)mesh->bone, 0);
        GXLoadNrmMtxIndx3x3((u16)mesh->bone, 0);
        TevSetBaseMtx(d->mtx[mesh->bone].m);
    } else {
        ModelLoadPrimMtx(prim);
        TevSetBaseMtx(d->mtx[prim->ids[0]].m);
    }
    kind = fn_80010448(prim->tex, 1);
    if (kind == 2) {
        kind = fn_80010330(prim->tex, 1);
    }
    FxApplyEntryFlags(d->model, prim->tex);
    if (IsEntryFlagSet(d->model) || kind == 8) {
        prim = (ModelPrim*)FxResolveScrollEntry((unsigned int*)prim);
        if (prim == 0) {
            return;
        }
    }
    ModelPrimDraw(prim);
    GfxSetFogB(1);
}
// Expands a packed 3x3 rotation + translation (12 floats) into a 3x4 matrix.
void MtxExpandPacked(float* src, float* dst) {
    float a = src[1], b = src[2], c = src[3], d = src[4], e = src[5], f = src[6], g = src[7], h = src[8];
    float tx = src[9], ty = src[10], tz = src[11];
    dst[0] = src[0];
    dst[1] = a;
    dst[2] = b;
    dst[3] = tx;
    dst[4] = c;
    dst[5] = d;
    dst[6] = e;
    dst[7] = ty;
    dst[8] = f;
    dst[9] = g;
    dst[10] = h;
    dst[11] = tz;
}

// Same, transposing the rotation.
void fn_8004320C(float* src, float* dst) {
    float a = src[3], b = src[6], c = src[1], d = src[4], e = src[7], f = src[2], g = src[5], h = src[8];
    float tx = src[9], ty = src[10], tz = src[11];
    dst[0] = src[0];
    dst[1] = a;
    dst[2] = b;
    dst[3] = tx;
    dst[4] = c;
    dst[5] = d;
    dst[6] = e;
    dst[7] = ty;
    dst[8] = f;
    dst[9] = g;
    dst[10] = h;
    dst[11] = tz;
}

// Header of a level's model file ("MRC", 0x20 bytes).
struct ModelFileHeader {
    int version;        // 0x00
    int modelCount;     // 0x04
    int meshCount;      // 0x08
    int texIdCount;     // 0x0C
    int streamed;       // 0x10: 0 when the model data follows in the same file
};

// Takes the next `size` bytes of a block, then skips to the next 32-byte boundary; 0 when there are none. The
// same steps repeat for every array in fn_80043270 and fn_800434FC, so it was an inline.
static inline u8* ModelTakeBlock(u8*& p, int& left, int size) {
    bool valid = left > 0 && size > 0;
    u8* ret = valid ? p : 0;
    int pad = ((size + 0x1F) & ~0x1F) - size;

    p += size;
    left -= size;
    p += pad;
    left -= pad;
    return ret;
}

// Stream handler of a level's model file: builds the model table and fixes up the models that came with it.
extern "C" int fn_80043270(void* data, int size, void* arg) {
    ModelFileHeader* header;
    u8* p;
    int left;
    int i;

    p = (u8*)data;
    lbl_804D433C = size > 0 ? (ModelFileHeader*)p : 0;
    p += 0x20;
    left = size - 0x20;
    if (lbl_804D433C->version < 6) {
        fn_80008C00("MRC version mismatch: Rebuild the level");
        return 0;
    }
    if (lbl_804D433C->version > 6) {
        fn_80008C00("MRC version mismatch: Get new code");
        return 0;
    }
    lbl_804D4350 = lbl_804D433C->modelCount;
    lbl_804D4340 = (ModelEntry*)ModelTakeBlock(p, left, lbl_804D4350 * sizeof(ModelEntry));
    lbl_804D4344 = (ModelMesh*)ModelTakeBlock(p, left, lbl_804D433C->meshCount * sizeof(ModelMesh));
    lbl_804D4348 = (int*)ModelTakeBlock(p, left, lbl_804D433C->texIdCount * sizeof(int));
    for (i = 0; i < lbl_804D4350; i++) {
        lbl_804D4340[i].data = (int)(lbl_804D4344 + lbl_804D4340[i].data);
        ((ModelEntryView*)&lbl_804D4340[i])->texIds = lbl_804D4348 + (int)((ModelEntryView*)&lbl_804D4340[i])->texIds;
    }
    if (lbl_804D433C->streamed == 0) {
        for (i = 0; i < lbl_804D433C->modelCount; i++) {
            lbl_804D4340[i].state = 4;
            fn_800434FC(&lbl_804D4340[i], p);
            p += lbl_804D4340[i].size;
        }
    }
    lbl_804D434C = (u32*)VAlloc(lbl_804D4350 * sizeof(u32));
    for (i = 0; i < lbl_804D4350; i++) {
        lbl_804D434C[i] = 0xFFFFFFFF;
    }
    return 1;
}

extern Vec3 lbl_803ADFA0[];     // normal table shared by every model (also Turf, u_801E241C)

// Turns the offsets in a loaded model's data into pointers (sizes come from the table entry) and, the first
// time, collects the flags of every texture the model uses.
extern "C" void fn_800434FC(ModelEntry* entry, void* data) {
    ModelEntryReloc* e = (ModelEntryReloc*)entry;
    u8* p = (u8*)data;
    int left = e->size;
    int id = entry - lbl_804D4340;
    int i;
    int j;

    e->prims = (ModelPrim*)ModelTakeBlock(p, left, e->nPrims * sizeof(ModelPrim));
    e->lists = ModelTakeBlock(p, left, e->listBytes);
    e->verts = (Vec3*)ModelTakeBlock(p, left, e->nVerts * sizeof(Vec3));
    e->nNormals = 0x798;
    e->colors = (GXColor*)ModelTakeBlock(p, left, e->nColors * sizeof(GXColor));
    e->uvs = (short*)ModelTakeBlock(p, left, e->nUvs * 4);
    e->bones = (Bone*)ModelTakeBlock(p, left, e->nBones * sizeof(Bone));
    e->weights = (ModelWeight*)ModelTakeBlock(p, left, e->nWeights * sizeof(ModelWeight));
    e->ids = (short*)ModelTakeBlock(p, left, e->nIds * sizeof(short));
    for (i = 0; i < e->meshCount; i++) {
        ModelMesh* mesh = &e->meshes[i];

        mesh->prims = e->prims + (int)mesh->prims;
        mesh->bones = e->bones + (int)mesh->bones;
        mesh->weights = e->weights + (int)mesh->weights;
        for (j = 0; j < mesh->nPrims; j++) {
            ModelPrim* prim = &mesh->prims[j];

            prim->recs = e->lists + (int)prim->recs;
            prim->verts = (float*)(e->verts + (int)prim->verts);
            prim->normals = lbl_803ADFA0;
            prim->colors = e->colors + (int)prim->colors;
            prim->uvs = e->uvs + (int)prim->uvs * 2;
            prim->ids = e->ids + (int)prim->ids;
        }
    }
    if (id >= 0 && id < lbl_804D4350 && lbl_804D434C[id] == 0xFFFFFFFF) {
        lbl_804D434C[id] = 0;
        for (i = 0; i < e->meshCount; i++) {
            ModelMesh* mesh = &e->meshes[i];

            for (j = 0; j < mesh->nPrims; j++) {
                lbl_804D434C[id] |= fn_80010000(mesh->prims[j].tex);
            }
        }
    }
}

// Position index of the display list vertex at byte offset `offset` (the 13-byte vertices start at +11: matrix
// index, then 16-bit position, normal, binormal, tangent, colour and texture indices). Inline (the same bytes are
// combined three times in each of fn_8004393C's two strip loops).
static inline u16 ModelVertexIndex(ModelPrim* prim, int offset) {
    u8* v = prim->recs + offset + 11;

    return (v[1] << 8) | v[2];
}

// Sends one display list vertex as direct data, half transparent. Inline (retail repeats this block, with every
// pointer of the primitive read again, twelve times in fn_8004393C).
static inline void ModelVertexSend(ModelPrim* prim, int offset) {
    short* uv;
    GXColor* color;
    Vec3* tangent;
    Vec3* binormal;
    Vec3* normal;
    Vec3* pos;
    u8* v = prim->recs + offset + 11;

    pos = (Vec3*)prim->verts + ((v[1] << 8) | v[2]);
    normal = &prim->normals[(v[3] << 8) | v[4]];
    binormal = &prim->normals[(v[5] << 8) | v[6]];
    tangent = &prim->normals[(v[7] << 8) | v[8]];
    color = &prim->colors[(v[9] << 8) | v[10]];
    uv = &prim->uvs[((v[11] << 8) | v[12]) * 2];

    GXMatrixIndex1u8(v[0]);
    GXPosition3f32(pos->x, pos->y, pos->z);
    GXNormal3f32(normal->x, normal->y, normal->z);
    GXNormal3f32(binormal->x, binormal->y, binormal->z);
    GXNormal3f32(tangent->x, tangent->y, tangent->z);
    GXColor4u8(color->r, color->g, color->b, 0x7F);
    GXTexCoord2s16(uv[0], uv[1]);
}

// Draws the edges of a primitive's triangles as lines (the wireframe mode of ModelPrimDraw): a strip (flag 2)
// without its degenerate triangles, or a triangle list.
extern "C" void fn_8004393C(ModelPrim* prim) {
    int triangles = 0;
    int size;
    int i;

    if (prim->flags & 2) {
        size = (prim->count - 2) * 13;
        for (i = 0; i < size; i += 13) {
            u16 a = ModelVertexIndex(prim, i);
            u16 b = ModelVertexIndex(prim, i + 13);
            u16 c = ModelVertexIndex(prim, i + 26);

            if (a != b && b != c && c != a) {
                triangles++;
            }
        }
    } else {
        triangles = prim->count / 3;
    }
    GfxSetVtxDesc(1);
    GXSetLineWidth(12, GX_TO_ONE);
    GXBegin(GX_LINES, GX_VTXFMT1, triangles * 6);
    if (prim->flags & 2) {
        size = (prim->count - 2) * 13;
        for (i = 0; i < size; i += 13) {
            u16 a = ModelVertexIndex(prim, i);
            u16 b = ModelVertexIndex(prim, i + 13);
            u16 c = ModelVertexIndex(prim, i + 26);

            if (a != b && b != c && c != a) {
                ModelVertexSend(prim, i);
                ModelVertexSend(prim, i + 13);
                ModelVertexSend(prim, i + 13);
                ModelVertexSend(prim, i + 26);
                ModelVertexSend(prim, i + 26);
                ModelVertexSend(prim, i);
            }
        }
    } else {
        size = prim->count * 13;
        for (i = 0; i < size; i += 39) {
            ModelVertexSend(prim, i);
            ModelVertexSend(prim, i + 13);
            ModelVertexSend(prim, i + 13);
            ModelVertexSend(prim, i + 26);
            ModelVertexSend(prim, i + 26);
            ModelVertexSend(prim, i);
        }
    }
    GfxSetVtxDesc(7);
}
