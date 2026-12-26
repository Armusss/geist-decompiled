// u_800E48A0.cpp (0x800E48A0-0x800E7E20), split from the old u_800E1B5C range: ActorUpdate, ActorDefaultMsg,
// ActorInitBase, ActorSetPlacement and their helpers.
// Boundary evidence: .rodata 0x80344F48-0x80345068 (a 0x80-byte zero initialiser, then the ghost-action table,
// "QUERY", the play-state names, "Steel", "MISSING (%d)"); .sdata2 0x804D71F0-0x804D7230 (own 0.0f/1.0f and
// double, last constant 0x804D7228 read by fn_800E7D38); .data 0x8039C458-0x8039C498 (switch table).
// The next file starts at fn_800E7E20, the first reader of the second string pool (via 0x8039C498).
// Names are descriptive guesses; unmatched against retail unless noted.

// Before the SDK headers: libc/stdio.h declares sprintf without C linkage.
extern "C" int sprintf(char* out, const char* format, ...);
#include <dolphin/types.h>
#include "game/actor.h"

// The first strings of the file's literal pool; nothing in the DOL references this table (its user was dead-stripped).
static const char* sGhostActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

int ActorPlayAnim(int handle, unsigned long hash, int arg);   // 0x800C5654
void ModelBoneTranslations(int model, float* out);            // 0x8003A..
void ModelBoneRotations(int model, float* out);
void BoneGetMatrix(Mtx34* m, void* bone);                      // 0x800A0EF0
extern "C" void fn_800A0168(Mtx34* m, Mtx34* src);            // transpose (inverse rotation)
extern "C" void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);  // rotate a vector by the 3x3 part
char* ModelAnimate(int model, char* name, int flag);           // 0x8003AA9C
void ModelLoadBlockA(int* dst);
extern "C" {
int fn_800390D8(int model, int part);
int fn_8003A1F0(int model, void* bones, char* anim);
void fn_8003F15C(int model, int skin, int count, void* a, int* block, float f);
void fn_800C60C4(int time, int arg);
}
extern "C" {
int fn_80019F88(void* data, Actor* actor);
int SendMsg(int to, int msg, void* data);
void fn_8009F028(Actor* a, IVec3* angles);
int fn_801D54DC(void* effect);
void fn_801D52E0(void* effect, PlaceF* m);
int fn_80090EA4(int owner, int model);
void fn_8008F378(int anim);
void fn_80090974(int anim, int layer, int a, float speed, int b, int c, int d);
void fn_80090778(int anim, int layer, int a, int b, int c, int d, float speed);
int fn_80037230(int model, int name);
int fn_800388A4(int model, int node);
}
struct Bone {
    float rot[4];
    float pos[3];           // 0x10
};
void ActorSetPlacement(Actor* a, PlaceF* place);
void ReflectActorNotify(Actor* a, int value);
extern "C" void fn_8009F190(IVec3* out, void* place);
void VecSwapXY2(IVec3* out, IVec3* in);
void VecSwapXY(IVec3* out, IVec3* in);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void ActorFn800C7B5C(Actor* a, void* out);
int ActorIsActive(Actor* a);
void ActorRelinkOwners(Actor* a);
void ModelSetMatrix(int model, Mtx34* m, char* bones);
void AnimApply(int anim, char* bones, int a, int count);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void AnimRef(int anim);
void AnimUnref(int anim);
int ModelBoneCount(int model);
int ModelBoneName(int model, int bone);
int ModelNodeFind(int model, int name);
void ModelNodeSetup(int model, int node, int a, int b);
struct Box;
SBox* ModelBoneBoxes(int model);
void ShortBoxToBox(Box* out, const SBox* in);
void BoneWorldMatrix(Mtx34* out, const Bone* bone, const float* pos);
void ShotFire(Actor* a, int model, int node, float f, float g, Vec3* pos, Mtx34* m, Vec3* hit, Vec3* vel);
void LinkInfoInit(void* p);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
extern "C" void SoundSetMove(void* sound, Vec3* pos, float dt);
int AnimTrackAnimate(int actor, int model, int count, void* out);
extern "C" {
int fn_8008E964(int anim);
int fn_8008EA9C(int anim, int layer);
void fn_800913EC(int anim, int layer, float dt);
void fn_801D513C(void* effect, PlaceF* m);
void fn_80039958(int model, PlaceF* a, PlaceF* b, int c, int d);
void Fn8007CEA4(void* p);
unsigned short* fn_80037B6C(int model);
void* fn_801D54E8(void);
void fn_801D556C(void* effect);
void* fn_801D5810(u32 handle, int bone, u32 material, void* owner, Vec3* offset, int flag, float x, float y, float z);
void* fn_801D93F4(Actor* a, u32 kind);
void fn_8016D6BC(Vec3* out, Vec3* in);
}
void MtxSetEuler(Mtx34* m, const Vec3* angles);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
int ActorFn80022FD8(Actor* a);
void ActorFn800231A8(Actor* a);
int ActorCollide(int msg, void** data);
void* VAlloc(int size);
void* AssetFind(unsigned long type, unsigned long id);
extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Forced copy of the string hash used by u_800C6E8C and others (no shared header has it).
inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}
static inline u32 StrHashName(const char* s) { return StrHash(s); }

// Model draw parameters (ModelLoadBlockA copies the current set; u_80132EFC uses the same block).
struct ModelBlock {
    int pad[12];
    unsigned char col[8];  // 0x30
    int tail;
};

// The per-placement and per-type records an actor's assets are listed in.
struct ActorAssetDef {
    Vec3 pos;               // 0x00
    Vec3 rot;               // 0x0c
    u32 flags;              // 0x18
    int model;              // 0x1c
    char pad20[4];
    unsigned long asset;    // 0x24
    int anim;               // 0x28
};
struct ActorModelRef {
    int model;
    int unk4;
};
struct ActorAssetInfo {
    char pad0[8];
    ActorModelRef models[2];    // 0x08
    char pad18[0x10];
    u32 hasEffect;              // 0x28
    char pad2C[0x68];
    int anims[4];               // 0x94
    char padA4[0x20];
    int anims2[3];              // 0xc4
};

// Places the effects bound to the model's bones.
// Evidence for the helper: the same block, with a null test of the actor the caller has already used, is in
// ActorUpdate and fn_800E6D88.
static inline void ActorLinksUpdate(Actor* a, char* anim, PlaceF* mtx) {
    if (a != 0 && anim != 0 && mtx != 0 && a->linkCount > 0) {
        int i;

        for (i = 0; i != a->linkCount; i++) {
            if (a->links[i].effect != 0 && fn_801D54DC(a->links[i].effect) != 0) {
                PlaceF bone;

                bone = mtx[(unsigned char)anim[a->links[i].bone]];

                fn_800A0168((Mtx34*)&bone, (Mtx34*)&bone);
                fn_801D52E0(a->links[i].effect, &bone);
            }
        }
    }
}

// 0x800E48A0: animates the actor's model and moves what is attached to it.
void ActorUpdate(Actor* a, float dt) {
    PlaceF* mtx = 0;
    char* anim = 0;

    if (ActorIsActive(a) != 0 && a->model != -1) {
        if (a->effect != 0 && fn_801D54DC(a->effect) != 0) {
            PlaceF place;

            fn_801D513C(a->effect, &place);
            fn_800A0168((Mtx34*)&place, (Mtx34*)&place);
            anim = ModelAnimate(a->model, (char*)a->bones, 1);
            ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->bones);
            mtx = (PlaceF*)fn_8003A1F0(a->model, a->bones, anim);
        } else if (a->flags4C & 1) {
            if (AnimTrackAnimate(a->id, a->model, a->boneCount, a->bones) == 0) {
                return;
            }
            anim = ModelAnimate(a->model, 0, 0);
            mtx = (PlaceF*)fn_8003A1F0(a->model, a->bones, anim);
        } else {
            if (fn_8008E964(a->anim) != 0) {
                int was = fn_8008EA9C(a->anim, 0);

                fn_800913EC(a->anim, 0, dt);
                if (fn_8008EA9C(a->anim, 0) != 0 || was != 0) {
                    anim = ModelAnimate(a->model, (char*)a->bones, 1);
                    AnimApply(a->anim, (char*)a->bones, (int)anim, a->boneCount);
                    ModelSetMatrix(a->model, &a->matrix, (char*)a->bones);
                }
            }
            if (a->flags & 0x800000) {
                a->flags &= ~0x800000;
                if (anim == 0) {
                    anim = ModelAnimate(a->model, (char*)a->bones, 1);
                    AnimApply(a->anim, (char*)a->bones, (int)anim, a->boneCount);
                    ModelSetMatrix(a->model, &a->matrix, (char*)a->bones);
                }
            }
            if (anim != 0) {
                mtx = (PlaceF*)fn_8003A1F0(a->model, a->bones, anim);
            }
        }
        if (mtx != 0) {
            PlacementToMatrix((Mtx34*)a, mtx);
            SoundSetMove(a->unkB0, &mtx->pos, dt);
            ActorFn800C7B5C(a, a->unkA0);
            fn_80039958(a->model, mtx, mtx, *(int*)a->pad3C, *(int*)(a->pad3C + 4));
            if (ActorIsActive(a) != 0) {
                ActorRelinkOwners(a);
            }
        }
        if (a->linkCount > 0) {
            if (anim == 0) {
                anim = ModelAnimate(a->model, (char*)a->bones, 1);
            }
            if (mtx == 0) {
                ModelSetMatrix(a->model, &a->matrix, (char*)a->bones);
                mtx = (PlaceF*)fn_8003A1F0(a->model, a->bones, anim);
            }
            ActorLinksUpdate(a, anim, mtx);
        }
    }
}
// A model light, and the light set a model is drawn with (as in u_8003CC90 and FearActor).
struct ModelLight {
    int type;                   // 0x00
    float range;                // 0x04
    float angle;                // 0x08
    int applyAlpha;             // 0x0C
    float color[4];             // 0x10
    Vec3 origin;                // 0x20
    Vec3 dir;                   // 0x2C
    int unk38;                  // 0x38
};
struct ModelLights {
    int applyAmbient;           // 0x000
    unsigned char ambient[4];   // 0x004
    int count;                  // 0x008
    int applySpecular;          // 0x00C
    unsigned char specular[4];  // 0x010
    Vec3 specDir;               // 0x014
    ModelLight light[8];        // 0x020
};

// Which debug shapes message 9 draws, and for which object.
struct ActorDebug {
    int box40;                  // 0x00: the box at actor +0x40
    int box3C;                  // 0x04: the box at actor +0x3C
    int bones;                  // 0x08
    int axes;                   // 0x0C
    int bone;                   // 0x10: only this bone, -1 for all
    int unk14;                  // 0x14
    int handle;                 // 0x18: only this object, -1 for all
};
extern ActorDebug lbl_8039B780;
ModelLights lbl_80455810;            // the lights fn_800E77BC draws with

// The messages ActorDefaultMsg answers; every payload starts with the actor. Most layouts are the ones of the
// character's handler in u_800A6F18.
// 0: draw the model.
struct ActorDrawMsg {
    Actor* actor;               // 0x00
    int unk04[3];               // 0x04
    ModelLights lights;         // 0x10
};
// 1: a segment against the model's bones.
struct ActorRayHitMsg {
    Actor* actor;               // 0x00
    int* segment;               // 0x04: start and end point as integers
    u32 flags;                  // 0x08
    unsigned int unk0C;         // 0x0C
    int unk10;                  // 0x10
    int bone;                   // 0x14
    int unk18;                  // 0x18
    int model;                  // 0x1C
    int unk20[4];               // 0x20
    IVec3 pos;                  // 0x30
    IVec3 normal;               // 0x3C: 4.12 fixed point
};
// 2: a box against the model's bones.
struct ActorBoxHitMsg {
    Actor* actor;               // 0x00
    int* box;                   // 0x04
    Actor* place;               // 0x08: placement of the box
};
// 3: a moving sphere.
struct ActorSphereHitMsg {
    Actor* actor;               // 0x00
    Vec4* start;                // 0x04: w is the radius
    Vec3* delta;                // 0x08
    int flags;                  // 0x0C
    Actor* source;              // 0x10
    void* hits;                 // 0x14
    int max;                    // 0x18
};
// 4: a moving ellipsoid.
struct ActorEllipsoidHitMsg {
    Actor* actor;               // 0x00
    Vec3* start;                // 0x04
    Vec3* axisX;                // 0x08
    Vec3* axisY;                // 0x0C
    Vec3* axisZ;                // 0x10
    Vec3* delta;                // 0x14
    int flags;                  // 0x18
    int unk1C[4];               // 0x1C
    void* hits;                 // 0x2C
    int max;                    // 0x30
};
// 0x400: general information.
struct ActorInfoMsg {
    Actor* actor;               // 0x00
    int id;                     // 0x04
    int unk08;                  // 0x08
    int unk0C;                  // 0x0C
    float unk10;                // 0x10: 1 while active
    float unk14;                // 0x14
    int unk18;                  // 0x18
    Actor* unk1C;               // 0x1C
};
// 0x402 and 0x403: placement of a bone given by index.
struct ActorBoneMsg {
    Actor* actor;               // 0x00
    short bone;                 // 0x04
    Placement* places;          // 0x08: filled in: placements of all bones
    int unk0C;                  // 0x0C
    Placement place;            // 0x10: filled in
};
// 0x411 and 0x412: placement of a bone given by its place in the model's bone table.
struct ActorNodeMsg {
    Actor* actor;               // 0x00
    int node;                   // 0x04: -1 for none
    Placement* places;          // 0x08: filled in: placements of all bones
    unsigned char* bones;       // 0x0C: filled in: bone of each node, 0xFF for none
    Placement place;            // 0x10: filled in
};
// 0x413: a new placement.
struct ActorPlaceMsg {
    Actor* actor;               // 0x00
    Placement* place;           // 0x04
};
// 0xC15: a color of one node, or of the whole model.
struct ActorColorMsg {
    Actor* actor;               // 0x00
    int node;                   // 0x04
    int mode;                   // 0x08
    u8 r, g, b, a;              // 0x0C
};
// 0xC0C: a value set on one of the animation's layers.
struct ActorAnimValueMsg {
    Actor* actor;               // 0x00
    float value;                // 0x04
    int unk08;                  // 0x08
    int unk0C;                  // 0x0C
};
// 0x7403: the blast as received by one actor.
struct ActorBlastMsg {
    Actor* actor;               // 0x00
    int unk04[3];               // 0x04
    Vec3 pos;                   // 0x10
    Vec3 force;                 // 0x1C
    Vec3 spin;                  // 0x28
};
// 0x7405: a new velocity as direction and length.
struct ActorPushMsg {
    Actor* actor;               // 0x00
    Vec3 dir;                   // 0x04
    float speed;                // 0x10
};
// The messages that only carry a few words.
struct ActorWordsMsg {
    Actor* actor;               // 0x00
    int a;                      // 0x04
    int b;                      // 0x08
    int c;                      // 0x0C
    int d;                      // 0x10
};

struct ActorCommand;
struct ActorMove;
struct ActorPreload;
struct ActorShot;
struct ActorAnimArgs;
extern "C" {
int fn_800E6AD4(ActorCommand* c);
void fn_800E6D58(Actor* a);
int fn_800E6D88(ActorMove* m);
int fn_800E708C(ActorPreload* p);
int fn_800E7214(ActorShot* s);
int fn_800E75C0(int msg, ActorAnimArgs* args);
void fn_800E77BC(Actor* a);
int fn_8002B11C(int model, Box* box, void* places, Vec4* start, Vec3* delta, int flags, void* hits,
                int max, float radius);
int fn_8002D4E0(int model, Box* box, Mtx34* place, void* places, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ,
                Vec3* delta, int flags, void* hits, int max);
void fn_8016D864(Box* out, void* box);
Placement* fn_8003A3F0(int model, void* bones, char* anim);
void fn_80037EC0(int model, int node, int mode, u8 r, u8 g, u8 b, u8 a);
void fn_800381F8(int model, int mode, u8 r, u8 g, u8 b, u8 a);
void fn_8008DE28(int anim, int a, int b);
void fn_8008F230(int anim, int a, int b, float value);
void fn_800902F0(int anim);
void fn_80090390(int anim, int layer);
int fn_800C7B78(Actor* a);
void fn_800E1098(Vec3* out, Vec3* in, float length);
void fn_801D4DC4(void* effect, const Vec3* v);
void fn_801D4EC4(void* effect, const Vec3* v, const Vec3* at);
void fn_801D5298(void* effect, Vec3* v);
void fn_801D550C(void* effect);
int fn_801D902C(PlaceF* place, Actor* exclude, Actor* source, void* blast);
int fn_801D9114(PlaceF* place, Actor* exclude, Actor* source, u32 id);
int fn_802127A0(int handle, int a, int b, void* data, int c, int d, int e);
int fn_80212814(int handle, int a, int b, int c, int d, int e);
int fn_8021284C(int handle);
void SoundSetPlay(void* set, int slot, int id, Vec3* pos);
void SoundSetStop(void* set, int slot);
void SoundSetVolume(void* set, int slot, int volume);
unsigned int strlen(const char* s);
}
int ModelBoneHitNearest(int start, int end, int model, int places, int* bone, Vec3* pos, Vec3* normal,
                        unsigned int* unk);
int ModelBoneHitTest(int model, char* places, int box, int place);
int ModelNodeIndex(int model, int node);
void DebugDrawAxes(Vec3* pos, void* mtx, float size);
void DebugDrawModelBones(int model, int count, unsigned char* places, int bone);
void DebugDrawBoneBox(Vec3* box, void* mtx, int r, int g, int b);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
void WeatherSetClear(int done, int arg);
void WeatherSetFast(void);
void WeatherSetDefault(void);
Actor* OwnerGetInfo(u32 handle);
void ActorRefreshHostState(Actor* a, int host);
void ActorFn80022D98(Actor* a, int on);

struct Box {
    Vec3 min;
    Vec3 max;
};

// Hash of `s` continuing from `h` (the seeded form of the upper-case name hash, as in FearActor).
static inline u32 StrHashFrom(const char* s, u32 h) {
    int i;

    if (s == 0) {
        return 0;
    }
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// The message handlers, inlined into ActorDefaultMsg. Evidence for the inlines: in 0xC00, 0xC02, 0x7207 and 0x7208
// retail copies the zero of the loop counter to the loop offset (`li r27, 0; mr r25, r27`). The others have no such
// copy; for them the evidence is the whole function (each handler has its own ascending run of stack slots, and call
// results go straight to their register), which matches with every handler inline.
// 0xC02 (a: node, b: on)
static inline int ActorNodeShow(ActorWordsMsg* m) {
    Actor* a = m->actor;
    int model = a->model;
    int i;
    int node = ModelNodeIndex(model, m->a);

    if (node >= 0 && node < a->unk98) {
        int count = ModelBoneCount(model);
        unsigned short* names = fn_80037B6C(model);
        int link = 0;

        for (i = 0; i != count; i++) {
            if (fn_80037230(model, names[i]) & 0x10000) {
                if (m->a == ModelBoneName(model, i)) {
                    if (m->b != 0) {
                        fn_801D556C(a->links[link].effect);
                    } else {
                        fn_801D550C(a->links[link].effect);
                    }
                }
                link++;
            }
        }
    }
    ModelNodeSetup(a->model, m->a, m->b, m->c);
    return 1;
}

// 0xC00 (a: on)
static inline int ActorLinksShow(ActorWordsMsg* m) {
    Actor* a = m->actor;
    int i;

    for (i = 0; i != a->linkCount; i++) {
        if (a->links[i].effect != 0) {
            if (m->a != 0) {
                fn_801D556C(a->links[i].effect);
            } else {
                fn_801D550C(a->links[i].effect);
            }
        }
    }
    ActorFn80022D98(m->actor, m->a);
    return 1;
}

// 0x7207
static inline int ActorEffectsStart(Actor* a) {
    int i;

    if (a->effect != 0) {
        fn_801D556C(a->effect);
    }
    for (i = 0; i != a->linkCount; i++) {
        if (a->links != 0 && a->links[i].effect != 0) {
            fn_801D556C(a->links[i].effect);
        }
    }
    return 1;
}

// 0x7208
static inline int ActorEffectsStop(Actor* a) {
    int i;

    if (a->effect != 0) {
        fn_801D550C(a->effect);
    }
    for (i = 0; i != a->linkCount; i++) {
        if (a->links != 0 && a->links[i].effect != 0) {
            fn_801D550C(a->links[i].effect);
        }
    }
    return 1;
}

// 0
static inline int ActorDraw(ActorDrawMsg* m) {
    Actor* a = m->actor;

    if (lbl_8039B780.handle != -1 && lbl_8039B780.handle != (int)(a->handle & 0xFFFFFF)) {
        return 1;
    }
    if (a->flags & 0x2000000) {
        return 1;
    }
    if (a->flags & 0x80000) {
        Vec3 pos;

        pos.x = a->place.pos.x;
        pos.y = a->place.pos.y;
        pos.z = a->place.pos.z;
        lbl_80455810 = m->lights;
        DeferAdd(3, &pos, (void (*)(void*))fn_800E77BC, a);
    } else {
        ModelBlock blk;
        int skin;
        int model;

        model = fn_800390D8(a->model, a->model);
        skin = fn_8003A1F0(model, a->bones, ModelAnimate(a->model, 0, 0));
        ModelLoadBlockA((int*)&blk);
        blk.col[0] = 0xFF;
        blk.col[1] = 0;
        blk.col[2] = 0;
        blk.col[3] = 0xFF;
        blk.col[4] = 0;
        blk.col[5] = 0;
        blk.col[6] = 0xFF;
        blk.col[7] = 0xFF;
        fn_8003F15C(model, skin, a->boneCount, &m->lights, (int*)&blk, a->scanRange);
    }
    a->flags &= ~0x8000000;
    return 1;
}

// 9
static inline int ActorDrawDebug(ActorWordsMsg* m) {
    Actor* a = m->actor;
    PlaceF* places;
    int model;
    int i;

    if (lbl_8039B780.handle != -1 && lbl_8039B780.handle != (int)(a->handle & 0xFFFFFF)) {
        return 1;
    }
    model = fn_800390D8(a->model, a->model);
    places = (PlaceF*)fn_8003A1F0(model, a->bones, ModelAnimate(a->model, 0, 0));
    if (lbl_8039B780.axes != 0) {
        for (i = 0; i < a->boneCount; i++) {
            if (lbl_8039B780.bone == -1 || lbl_8039B780.bone == i) {
                DebugDrawAxes(&places[i].pos, &places[i], 128.0f);
            }
        }
    }
    if (lbl_8039B780.bones != 0) {
        DebugDrawModelBones(a->model, a->boneCount, (unsigned char*)places, lbl_8039B780.bone);
    }
    if (lbl_8039B780.box40 != 0) {
        Mtx34 mtx;
        Box box;

        fn_8016D864(&box, *(void**)&a->pad3C[4]);
        ActorGetMatrix(&mtx, a);
        DebugDrawBoneBox(&box.min, &mtx, 0, 0xFF, 0);
    }
    if (lbl_8039B780.box3C != 0) {
        Mtx34 mtx;
        Box box;

        fn_8016D864(&box, *(void**)&a->pad3C[0]);
        ActorGetMatrix(&mtx, a);
        DebugDrawBoneBox(&box.min, &mtx, 0, 0, 0xFF);
    }
    return 1;
}

// 0x3000
static inline int ActorTrackStart(ActorWordsMsg* m) {
    Actor* a = m->actor;

    a->flags4C |= 1;
    if (a->flags & 0x200000) {
        a->flags4C |= 0x1000;
    }
    a->flags &= ~0xC0000000;
    a->flags |= 0x80000000;
    if (a->anim == -1) {
        a->anim = fn_80090EA4(a->id, a->model);
        if (a->anim == -1) {
            return 0;
        }
    } else {
        fn_800902F0(a->anim);
    }
    return 1;
}

// 0x3001
static inline int ActorTrackStop(ActorWordsMsg* m) {
    Actor* a = m->actor;

    if (a->flags4C & 1) {
        PlaceF* places;

        a->flags4C &= ~1;
        a->flags4C &= ~0x1000;
        a->flags &= ~0x80000000;
        AnimTrackAnimate(a->id, a->model, a->boneCount, a->bones);
        places = (PlaceF*)fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
        PlacementToMatrix((Mtx34*)a, places);
        ActorSetPlacement(a, places);
    }
    return 1;
}

// 0xC13
static inline int ActorAnimSet(ActorWordsMsg* m) {
    Actor* a = m->actor;

    if (a->anim == -1) {
        a->anim = fn_80090EA4(a->id, a->model);
        if (a->anim == -1) {
            return 0;
        }
    }
    fn_8008DE28(a->anim, m->b, m->a);
    a->flags |= 0x800000;
    return 1;
}

// 0x400
static inline int ActorInfo(ActorInfoMsg* m) {
    Actor* a = m->actor;

    m->id = a->id;
    m->unk0C = 1;
    m->unk10 = ActorIsActive(a) != 0 ? 1.0f : 0.0f;
    m->unk14 = 0.0f;
    m->unk1C = a;
    m->unk08 = 0;
    m->unk18 = -1;
    return 1;
}

// 1
static inline int ActorRayHit(ActorRayHitMsg* m) {
    Actor* a = m->actor;

    if (!(a->flags & 0x20000000)) {
        int places;
        Vec3 start;
        Vec3 end;
        Vec3 pos;
        Vec3 normal;

        m->model = a->model;
        if ((m->flags & 0x20000000) && !(a->flags & 0x100000)) {
            return 1;
        }
        places = fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
        start.x = m->segment[0];
        start.y = m->segment[1];
        start.z = m->segment[2];
        end.x = m->segment[3];
        end.y = m->segment[4];
        end.z = m->segment[5];
        if (ModelBoneHitNearest((int)&start, (int)&end, a->model, places, &m->bone, &pos, &normal,
                                &m->unk0C) != 0) {
            m->pos.x = pos.x;
            m->pos.y = pos.y;
            m->pos.z = pos.z;
            m->normal.x = 4096.0f * normal.x;
            m->normal.y = 4096.0f * normal.y;
            m->normal.z = 4096.0f * normal.z;
            return 1;
        }
    }
    return 0;
}

// 2
static inline int ActorBoxHit(ActorBoxHitMsg* m) {
    Actor* a = m->actor;

    if (!(a->flags & 0x20000000)) {
        Mtx34 mtx;
        Box box;
        int places = fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));

        ActorGetMatrix(&mtx, m->place);
        fn_8016D864(&box, m->box);
        return ModelBoneHitTest(a->model, (char*)places, (int)&box, (int)&mtx);
    }
    return 0;
}

// 3
static inline int ActorSphereHit(ActorSphereHitMsg* m) {
    Actor* a = m->actor;
    void* places;
    int flags;

    flags = m->flags & ~0x20000000;
    if ((int)(m->source->handle >> 24) == 0x13) {
        return 0;
    }
    if (!(a->flags & 0x20000000)) {
        Box box;

        places = (void*)fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
        fn_8016D864(&box, a->unk50);
        return fn_8002B11C(a->model, &box, places, m->start, m->delta, flags, m->hits, m->max, m->start->w);
    }
    return 0;
}

// 4
static inline int ActorEllipsoidHit(ActorEllipsoidHitMsg* m) {
    Actor* a = m->actor;
    void* places;
    int flags;

    flags = m->flags & ~0x20000000;
    if (!(a->flags & 0x20000000)) {
        Mtx34 mtx;
        Box box;

        places = (void*)fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
        fn_8016D864(&box, a->unk50);
        ActorGetMatrix(&mtx, a);
        return fn_8002D4E0(a->model, &box, &mtx, places, m->start, m->axisX, m->axisY, m->axisZ, m->delta, flags,
                           m->hits, m->max);
    }
    return 0;
}

// 0x402 and 0x403
static inline int ActorBonePlace(ActorBoneMsg* m) {
    Actor* a = m->actor;
    Placement* places;

    if (a == 0) {
        return 0;
    }
    places = fn_8003A3F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
    m->places = places;
    if (m->bone >= 0 && m->bone < a->boneCount) {
        m->place = places[m->bone];
    } else {
        m->place = a->place;
    }
    return 1;
}

// 0x411 and 0x412
static inline int ActorNodePlace(ActorNodeMsg* m) {
    Actor* a = m->actor;

    if (a == 0) {
        return 0;
    }
    if (m->node == -1 || a->model == -1) {
        m->place = a->place;
        m->places = 0;
        m->bones = 0;
    } else {
        unsigned char* bones = (unsigned char*)ModelAnimate(a->model, 0, 0);
        Placement* places = fn_8003A3F0(a->model, a->bones, (char*)bones);

        if (bones[m->node] != 0xFF) {
            m->place = places[bones[m->node]];
            m->places = places;
            m->bones = bones;
        } else {
            m->place = a->place;
            m->places = 0;
            m->bones = 0;
        }
    }
    return 1;
}

// 0x41E: a: query, c: answer
static inline int ActorQuery(ActorWordsMsg* m) {
    Actor* a = m->actor;

    if (a == 0) {
        return 0;
    }
    switch (m->a) {
    case 0x7C18FE9E:
        m->c = a->unkA8;
        return 1;
    case 0x03D3B158:
        if (a->type != 0) {
            m->c = StrHashName(a->type->name);
        } else {
            m->c = -1;
        }
        return 1;
    case 0xBBF856E1:
        m->c = (unsigned char)!(a->flags & 0x20000000);
        return 1;
    case 0xCD52CF56:
        m->c = a->flags4C & 0x20000;
        return 1;
    case 0x7BFEA567:
        m->c = 255.0f * a->scanRange;
        return 1;
    case 0xAD8576FA: {
        char text[0x80] = "";
        int state = fn_8008EA9C(a->anim, 0);
        const char* name = state == 0   ? "Stopped"
                           : state == 1 ? "Playing"
                           : state == 2 ? "Paused"
                           : state == 3 ? "Loading"
                                        : "ERROR";

        sprintf(text + strlen(text), "\nAnim:%i, Handle:%i, %s\n", *(int*)a->pad114, a->anim, name);
        if (text[0] != 0) {
            return 1;
        }
        return 0;
    }
    default:
        return 0;
    }
}

// 0x413
static inline int ActorPlace(ActorPlaceMsg* m) {
    Actor* a = m->actor;

    if (a != 0) {
        PlaceF place;

        a->place = *m->place;
        ActorGetMatrix((Mtx34*)&place, (Actor*)m->place);
        ActorSetPlacement(a, &place);
        if (a->effect != 0) {
            fn_800A0168((Mtx34*)&place, (Mtx34*)&place);
            fn_801D52E0(a->effect, &place);
        }
        a->flags |= 0x800000;
        return 1;
    }
    return 0;
}

// 0x7400
static inline int ActorEffectCreate(ActorWordsMsg* m) {
    Actor* a = m->actor;

    if (a->effect == 0) {
        a->effect = fn_801D93F4(a, m->b);
    }
    return 1;
}

// 0x7401: a: source handle, b: blast kind
static inline int ActorBlastKind(ActorWordsMsg* m) {
    Actor* a = m->actor;
    PlaceF place;

    ActorGetMatrix((Mtx34*)&place, a);
    fn_801D9114(&place, a, OwnerGetInfo(m->a), m->b);
    return 1;
}

// 0x7402: the blast parameters follow the source handle
static inline int ActorBlastParams(ActorWordsMsg* m) {
    Actor* a = m->actor;
    PlaceF place;

    ActorGetMatrix((Mtx34*)&place, a);
    fn_801D902C(&place, a, OwnerGetInfo(m->a), m);
    return 1;
}

// 0x7403
static inline int ActorBlast(ActorBlastMsg* m) {
    Actor* a = m->actor;

    if (a->effect != 0) {
        fn_801D4EC4(a->effect, &m->force, &m->pos);
        fn_801D4DC4(a->effect, &m->spin);
    }
    return 1;
}

// 0x7405
static inline int ActorPush(ActorPushMsg* m) {
    Actor* a = m->actor;
    Vec3 velocity;

    fn_800E1098(&velocity, &m->dir, m->speed);
    if (a->effect != 0) {
        fn_801D5298(a->effect, &velocity);
    }
    return 1;
}

// 0x2400
static inline int ActorSoundPlay(ActorWordsMsg* m) {
    Actor* a = m->actor;
    Vec3 pos;

    pos.x = a->place.pos.x;
    pos.y = a->place.pos.y;
    pos.z = a->place.pos.z;
    SoundSetPlay(a->unkB0, m->b, m->a, &pos);
    return 1;
}

// 0x800E4C64: what every actor does with a message its own handler does not answer.
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg) {
    switch (msg) {
    case 0:
        return ActorDraw((ActorDrawMsg*)data);
    case 9:
        return ActorDrawDebug((ActorWordsMsg*)data);
    case 0x3300: {
        Actor* a = ((ActorWordsMsg*)data)->actor;

        if (lbl_8039B780.handle != -1 && lbl_8039B780.handle != (int)(a->handle & 0xFFFFFF)) {
            return 1;
        }
        if (a->flags & 0x2000000) {
            return 1;
        }
        a->flags &= ~0x8000000;
        return 1;
    }
    case 0x407:
        return fn_800E7214((ActorShot*)data);
    case 0x3000:
        return ActorTrackStart((ActorWordsMsg*)data);
    case 0x3001:
        return ActorTrackStop((ActorWordsMsg*)data);
    case 0x300B: {
        Actor* a = ((ActorWordsMsg*)data)->actor;

        a->flags4C &= ~1;
        a->flags4C &= ~0x1000;
        return 1;
    }
    case 0xC02:
        return ActorNodeShow((ActorWordsMsg*)data);
    case 0xC15: {
        ActorColorMsg* m = (ActorColorMsg*)data;
        Actor* a = m->actor;

        if (m->node != -1) {
            fn_80037EC0(a->model, m->node, m->mode, m->r, m->g, m->b, m->a);
        } else {
            fn_800381F8(a->model, m->mode, m->r, m->g, m->b, m->a);
        }
        return 1;
    }
    case 0xC04:
    case 0xC09:
    case 0xC0D:
    case 0xC10:
    case 0xC11:
    case 0xC12:
        return fn_800E75C0(msg, (ActorAnimArgs*)data);
    case 0xC13:
        return ActorAnimSet((ActorWordsMsg*)data);
    case 0xC05:
        fn_80090390(((ActorWordsMsg*)data)->actor->anim, 0);
        return 1;
    case 0xC0C: {
        ActorAnimValueMsg* m = (ActorAnimValueMsg*)data;

        fn_8008F230(m->actor->anim, m->unk08, m->unk0C, m->value);
        return 1;
    }
    case 0xC00:
        return ActorLinksShow((ActorWordsMsg*)data);
    case 0x400:
        return ActorInfo((ActorInfoMsg*)data);
    case 1:
        return ActorRayHit((ActorRayHitMsg*)data);
    case 2:
        return ActorBoxHit((ActorBoxHitMsg*)data);
    case 3:
        return ActorSphereHit((ActorSphereHitMsg*)data);
    case 4:
        return ActorEllipsoidHit((ActorEllipsoidHitMsg*)data);
    case 0x402:
    case 0x403:
        return ActorBonePlace((ActorBoneMsg*)data);
    case 0x411:
    case 0x412:
        return ActorNodePlace((ActorNodeMsg*)data);
    case 0x410: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;
        Actor* a = m->actor;

        m->a = a->model;
        m->b = (int)a->bones;
        return 1;
    }
    case 0x40A: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        return ActorPlayAnim((int)actor, StrHashFrom("QUERY", m->b), m->a);
    }
    case 0x409: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        return ActorPlayAnim((int)actor, m->c, m->b);
    }
    case 0x41A: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        m->a = (int)AssetFind(-1, ((ActorAssetDef*)m->actor->def)->asset);
        return 1;
    }
    case 0x2400:
        return ActorSoundPlay((ActorWordsMsg*)data);
    case 0x2401: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        SoundSetStop(m->actor->unkB0, m->b);
        return 1;
    }
    case 0x241B: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        SoundSetVolume(m->actor->unkB0, m->b, m->c);
        return 1;
    }
    case 0x7000: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;
        Actor* a = m->actor;

        switch (m->a) {
        case 0xC31D4FBA:
            a->flags |= 0x20000000;
            return 1;
        case 0x0E6DCCB5:
            a->flags &= ~0x20000000;
            return 1;
        case 0x7319B1FA:
            WeatherSetDefault();
            return 1;
        case 0xAE7F414F:
            WeatherSetFast();
            return 1;
        case 0x8168323F:
            WeatherSetClear((int)fn_800E6D58, (int)a);
            return 1;
        default:
            return 0;
        }
    }
    case 0x41E:
        return ActorQuery((ActorWordsMsg*)data);
    case 0x41D:
        return fn_800E6AD4((ActorCommand*)data);
    case 0xC14: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;
        Actor* a = m->actor;

        switch (m->c) {
        case 0x6C345908:
            return fn_800C7B78(a);
        }
        return 0;
    }
    case 0xC07:
        return fn_800E6D88((ActorMove*)data);
    case 0x413:
        return ActorPlace((ActorPlaceMsg*)data);
    case 0xC01:
        return ActorIsActive(((ActorWordsMsg*)data)->actor);
    case 5:
        return 1;
    case 6:
        return fn_800E708C((ActorPreload*)data);
    case 0x415: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;
        Actor* a = m->actor;

        if (m->a != -1) {
            if (m->c != 0) {
                return fn_802127A0(a->handle, m->a, m->b, &m->d, 1, 0, 0);
            }
            return fn_80212814(a->handle, m->a, m->b, 1, 0, 0);
        }
        return fn_8021284C(a->handle);
    }
    case 0x7203: {
        ActorWordsMsg* m = (ActorWordsMsg*)data;

        ActorRefreshHostState(m->actor, m->a);
        return 1;
    }
    case 0x7400:
        return ActorEffectCreate((ActorWordsMsg*)data);
    case 0x7401:
        return ActorBlastKind((ActorWordsMsg*)data);
    case 0x7402:
        return ActorBlastParams((ActorWordsMsg*)data);
    case 0x7403:
        return ActorBlast((ActorBlastMsg*)data);
    case 0x7405:
        return ActorPush((ActorPushMsg*)data);
    case 0x7207:
        return ActorEffectsStart(((ActorWordsMsg*)data)->actor);
    case 0x7208:
        return ActorEffectsStop(((ActorWordsMsg*)data)->actor);
    case 0x401:
    case 0x408:
    case 0x414:
    default:
        return 0;
    }
}
// Two corners of a model's integer bounding box (the first 0x18 bytes of a model node; actor +0x50/+0x68).
struct BoundsCorner {
    int x, y, z;
};

struct ModelBounds {
    BoundsCorner lo;
    BoundsCorner hi;
};

extern "C" {
void fn_800390F4(int model);
int fn_800391DC(int model);
int fn_80037C20(int model);
ModelBounds* fn_8003A1C0(int model);   // model node (starts with the bounds)
ModelBounds* fn_8003A18C(int model);
}

// Copies the model's two bounding boxes into the actor (zero when the model has none).
// Evidence for the helper: the same two blocks are in ActorInitBase and fn_800E69C0.
static inline void ActorCopyBounds(Actor* a) {
    ModelBounds* b;

    b = fn_8003A1C0(a->model);
    if (b != 0) {
        *(ModelBounds*)a->unk68 = *b;
    } else {
        ((ModelBounds*)a->unk68)->lo.x = 0;
        ((ModelBounds*)a->unk68)->lo.y = 0;
        ((ModelBounds*)a->unk68)->lo.z = 0;
        ((ModelBounds*)a->unk68)->hi.x = 0;
        ((ModelBounds*)a->unk68)->hi.y = 0;
        ((ModelBounds*)a->unk68)->hi.z = 0;
    }
    b = fn_8003A18C(a->model);
    if (b != 0) {
        *(ModelBounds*)a->unk50 = *b;
    } else {
        ((ModelBounds*)a->unk50)->lo.x = 0;
        ((ModelBounds*)a->unk50)->lo.y = 0;
        ((ModelBounds*)a->unk50)->lo.z = 0;
        ((ModelBounds*)a->unk50)->hi.x = 0;
        ((ModelBounds*)a->unk50)->hi.y = 0;
        ((ModelBounds*)a->unk50)->hi.z = 0;
    }
}

// 0x800E6444: sets up the model, collision shape, sound and bone effects of a placed actor.
int ActorInitBase(Actor* a) {
    ActorAssetDef* def = (ActorAssetDef*)a->def;
    PlaceF place;
    Mtx34 m;
    char* anim;
    unsigned short* names;
    int i;

    if (def->model >= 0) {
        a->model = def->model;
        a->boneCount = ModelBoneCount(((ActorAssetDef*)a->def)->model);
    } else {
        a->model = -1;
        a->boneCount = 0;
    }
    if (a->info != 0) {
        if (((ActorAssetInfo*)a->info)->models[0].model >= 0) {
            a->model = ((ActorAssetInfo*)a->info)->models[0].model;
            a->boneCount = ModelBoneCount(((ActorAssetInfo*)a->info)->models[0].model);
        }
        for (i = 0; i < 2; i++) {
            if (((ActorAssetInfo*)a->info)->models[i].model >= 0) {
                int count = ModelBoneCount(((ActorAssetInfo*)a->info)->models[i].model);

                if (count > a->boneCount) {
                    a->boneCount = count;
                }
            }
        }
    }
    if (a->model == -1 || a->boneCount <= 0) {
        ActorFn8002378C(a, a->id, 0, 0, 0, 0, 0);
        a->model = -1;
        a->boneCount = 0;
        a->unk98 = 0;
        a->bones = 0;
        return 0;
    }
    a->model = fn_800391DC(a->model);
    a->unk98 = fn_80037C20(a->model);
    ActorCopyBounds(a);
    MtxSetEuler((Mtx34*)&place.rot, &((ActorAssetDef*)a->def)->rot);
    place.pos.x = ((ActorAssetDef*)a->def)->pos.x;
    place.pos.y = ((ActorAssetDef*)a->def)->pos.y;
    place.pos.z = ((ActorAssetDef*)a->def)->pos.z;
    PlacementToMatrix(&m, &place);
    ActorFn8002378C(a, a->id, &m, (ActorHandler)ActorCollide, a->unk68, a->unk50,
                    ((ActorAssetDef*)a->def)->flags);
    ActorFn800C7B5C(a, a->unkA0);
    if (ActorFn80022FD8(a) == 0) {
        ActorFn800231A8(a);
    }
    a->bones = VAlloc(a->boneCount * sizeof(Bone));
    anim = ModelAnimate(a->model, (char*)a->bones, 1);
    ActorSetPlacement(a, &place);
    ModelSetMatrix(a->model, &a->matrix, (char*)a->bones);
    a->anim = -1;
    a->flags |= 0x40000000;
    a->unkA8 = (int)AssetFind(-1, ((ActorAssetDef*)a->def)->asset);
    Fn8007CEA4(a->unkB0);
    a->scanRange = 1.0f;
    a->effect = 0;
    if (a->info != 0 && ((ActorAssetInfo*)a->info)->hasEffect != 0) {
        a->effect = fn_801D93F4(a, ((ActorAssetInfo*)a->info)->hasEffect);
    }
    names = fn_80037B6C(a->model);
    a->linkCount = 0;
    for (i = 0; i != a->boneCount; i++) {
        if (fn_80037230(a->model, names[i]) & 0x10000) {
            a->linkCount++;
        }
    }
    if (a->linkCount > 0) {
        SBox* bonePos = ModelBoneBoxes(a->model);
        void* owner;
        int count;

        a->links = (ActorEffectLink*)VAlloc(a->linkCount * sizeof(ActorEffectLink));
        owner = fn_801D54E8();
        fn_8003A1F0(a->model, a->bones, anim);
        count = 0;
        for (i = 0; i != a->boneCount && count < a->linkCount; i++) {
            if (fn_80037230(a->model, names[i]) & 0x10000) {
                Vec3 v[2];      // v[1] is never set in retail: it goes to fn_801D5810 as it is

                ShortBoxToBox((Box*)v, &bonePos[i]);
                fn_8016D6BC(&v[0], &v[0]);
                a->links[count].effect = fn_801D5810(a->handle, names[i], StrHashName("Steel"), owner, &v[0], 1,
                                                     2.0f * v[1].x, 2.0f * v[1].y, 2.0f * v[1].z);
                if (a->links[count].effect != 0) {
                    a->links[count].bone = names[i];
                    fn_801D556C(a->links[count].effect);
                }
                count++;
            }
        }
    }
    if (((ActorAssetDef*)a->def)->flags & 0x40000) {
        a->flags |= 0x200000;
    }
    for (i = 0; i < a->boneCount; i++) {
        int name = ModelBoneName(a->model, i);

        if (fn_80037230(a->model, name) & 0x200) {
            a->flags |= 0x100000;
            break;
        }
    }
    return 1;
}

// Unreferenced in the DOL (the code that printed it was dead-stripped); it holds the last slot of the file's string
// pool, after "Steel".
static const char* sMissingFormat = "MISSING (%d)";

// 0x800E69C0 swaps the actor's model: releases the old one, loads `model`, and copies the new model's two
// bounding boxes into the actor (zero when the model has none).
extern "C" void fn_800E69C0(Actor* a, int model) {
    fn_800390F4(a->model);
    a->model = fn_800391DC(model);
    a->unk98 = fn_80037C20(a->model);
    ActorCopyBounds(a);
}

// The script commands ActorDefaultMsg forwards: the target actor, the command's name hash and its argument.
struct ActorCommand {
    Actor* actor;           // 0x00
    int command;            // 0x04
    int unk8;               // 0x08
    int value;              // 0x0c
};

// 0x800E6AD4: the script commands every actor understands.
extern "C" int fn_800E6AD4(ActorCommand* c) {
    Actor* a = c->actor;

    if (fn_80019F88(c, a) != 0) {
        return 1;
    }
    switch (c->command) {
    case 0x24FB579E:
        ReflectActorNotify(a, c->value);
        return 1;
    case 0x74A5E221:
        if (c->value != 0) {
            a->flags |= 0x200000;
            if (a->flags4C & 1) {
                a->flags4C |= 0x1000;
            }
        } else {
            a->flags &= ~0x200000;
            if (a->flags4C & 1) {
                a->flags4C &= ~0x1000;
            }
        }
        return 1;
    case 0x7C18FE9E:
        a->unkA8 = c->value;
        return 1;
    case 0x7BFEA567: {
        float range = (float)(unsigned long)c->value / 255.0f;

        a->scanRange = (range < 0.0f) ? 0.0f : (range > 1.0f) ? 1.0f : range;
        return 1;
    }
    case 0xBBF856E1:
        if (c->value != 0) {
            a->flags &= ~0x20000000;
        } else {
            a->flags |= 0x20000000;
        }
        return 1;
    case 0xCD52CF56:
        if ((unsigned long)c->value != 0) {
            a->flags4C |= 0x20000;
        } else {
            a->flags4C &= ~0x20000;
        }
        return 1;
    case 0xC6C10F19:
        if (c->value != 0) {
            a->flags |= 0x100000;
        } else {
            a->flags &= ~0x100000;
        }
        return 1;
    case 0x6220F224:
        if (c->value != 0) {
            a->flags |= 0x80000;
        } else {
            a->flags &= ~0x80000;
        }
        return 1;
    default:
        return 0;
    }
}
// 0x800E6D58 plays the actor's 0xF7165AAE animation event on itself.
extern "C" void fn_800E6D58(Actor* a) {
    ActorPlayAnim(a->id, 0xF7165AAE, a->id);
}
// Arguments of the move command.
struct ActorMove {
    Actor* actor;           // 0x00
    int flags;              // 0x04: 1 position, 2 angles, 4 take both from the target
    int target;             // 0x08
    int unkC;               // 0x0c
    IVec3 pos;              // 0x10
    IVec3 angles;           // 0x1c
};

// Message 0x402 payload: where an object is.
struct PlaceQuery {
    int unk0;
    short unk4;
    short unk6;
    int unk8[2];
    Placement place;        // 0x10
};

// 0x800E6D88: moves an actor and everything attached to its model.
extern "C" int fn_800E6D88(ActorMove* m) {
    Actor* a = m->actor;

    if (m->flags & 4) {
        PlaceQuery query;
        IVec3 angles;

        query.unk4 = 0;
        if (SendMsg(m->target, 0x402, &query) == 0) {
            return 0;
        }
        fn_8009F190(&angles, &query.place);
        VecSwapXY2(&m->angles, &angles);
        m->pos = query.place.pos;
    }
    if (m->flags & 1) {
        a->place.pos = m->pos;
        a->unk118 = (float)m->pos.z;
    }
    if (m->flags & 2) {
        IVec3 swapped;

        VecSwapXY(&swapped, &m->angles);
        fn_8009F028(a, &swapped);
    }
    if (!(a->flags4C & 1)) {
        PlaceF place;
        char* anim;
        PlaceF* mtx;

        ActorGetMatrix((Mtx34*)&place, a);
        ActorSetPlacement(a, &place);
        if (a->effect != 0 && fn_801D54DC(a->effect) != 0) {
            PlaceF inverse;

            fn_800A0168((Mtx34*)&inverse, (Mtx34*)&place);
            inverse.pos.x = place.pos.x;
            inverse.pos.y = place.pos.y;
            inverse.pos.z = place.pos.z;
            fn_801D52E0(a->effect, &inverse);
            anim = ModelAnimate(a->model, (char*)a->bones, 1);
            ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->bones);
        } else {
            anim = ModelAnimate(a->model, (char*)a->bones, 1);
            AnimApply(a->anim, (char*)a->bones, (int)anim, a->boneCount);
            ModelSetMatrix(a->model, &a->matrix, (char*)a->bones);
        }
        mtx = (PlaceF*)fn_8003A1F0(a->model, a->bones, anim);
        ActorLinksUpdate(a, anim, mtx);
        ActorFn800C7B5C(a, a->unkA0);
        if (ActorIsActive(a) != 0) {
            ActorRelinkOwners(a);
        }
    }
    return 1;
}
struct ActorPreload {
    Actor* actor;           // 0x00
    int load;               // 0x04
};

// 0x800E708C: loads or releases the models and animations of an actor.
extern "C" int fn_800E708C(ActorPreload* p) {
    Actor* a = p->actor;
    short ids[4];
    int count = 0;

    if (a->def != 0 && ((ActorAssetDef*)a->def)->model >= 0) {
        ids[0] = ((ActorAssetDef*)a->def)->model;
        count = 1;
    }
    if (a->info != 0) {
        short* next = &ids[count];
        int k;

        for (k = 0; k < 2; k++) {
            int id = ((ActorAssetInfo*)a->info)->models[k].model;

            if (id >= 0) {
                *next++ = id;
                count++;
            }
        }
    }
    if (p->load != 0) {
        ModelLoadIds(ids, count);
        AnimRef(((ActorAssetDef*)a->def)->anim);
        if (a->info != 0) {
            AnimRef(((ActorAssetInfo*)a->info)->anims[0]);
            AnimRef(((ActorAssetInfo*)a->info)->anims[1]);
            AnimRef(((ActorAssetInfo*)a->info)->anims[2]);
            AnimRef(((ActorAssetInfo*)a->info)->anims[3]);
            AnimRef(((ActorAssetInfo*)a->info)->anims2[0]);
            AnimRef(((ActorAssetInfo*)a->info)->anims2[1]);
            AnimRef(((ActorAssetInfo*)a->info)->anims2[2]);
        }
    } else {
        ModelFreeIds(ids, count);
        AnimUnref(((ActorAssetDef*)a->def)->anim);
        if (a->info != 0) {
            AnimUnref(((ActorAssetInfo*)a->info)->anims[0]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims[1]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims[2]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims[3]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims2[0]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims2[1]);
            AnimUnref(((ActorAssetInfo*)a->info)->anims2[2]);
        }
    }
    return 1;
}
// Arguments of the hit message.
struct ActorShot {
    Actor* actor;           // 0x00
    int unk4[4];
    unsigned long weapon;   // 0x14: name hash
    IVec3 pos;              // 0x18
    int unk24[3];
    IVec3 vel;              // 0x30: 20.12
    int unk3C[2];
    int bone;               // 0x44
};

// Spawns the hit effect on one bone's model node.
// Evidence for the helper: fn_800E7214 has the block twice, each copy with its own stack locals.
static inline void ShotBoneHit(Actor* a, ActorShot* s, int node, int bone) {
    Vec3 pos[2];
    Mtx34 mtx;
    Vec3 vel;
    Vec3 hit;

    ShortBoxToBox((Box*)pos, &ModelBoneBoxes(a->model)[bone]);
    BoneWorldMatrix(&mtx, &((Bone*)a->bones)[bone], ((Bone*)a->bones)[bone].pos);
    hit.x = (float)s->pos.x;
    hit.y = (float)s->pos.y;
    hit.z = (float)s->pos.z;
    vel.x = (1.0f / 4096.0f) * (float)s->vel.x;
    vel.y = (1.0f / 4096.0f) * (float)s->vel.y;
    vel.z = (1.0f / 4096.0f) * (float)s->vel.z;
    ModelNodeSetup(a->model, node, 0, 1);
    ShotFire(a, a->model, node, 8.0f, 128.0f, &pos[0], &mtx, &hit, &vel);
}

// 0x800E7214: shows a hit on the actor's model: on every breakable bone for one weapon, else on the hit bone.
extern "C" int fn_800E7214(ActorShot* s) {
    Actor* a = s->actor;

    if (s->weapon == 0x11A6B || s->weapon == 0x253F063) {
        return 1;
    }
    if (s->weapon == 0xB9FC42F5) {
        int i;

        for (i = 0; i < ModelBoneCount(a->model); i++) {
            int name = ModelBoneName(a->model, i);

            if (fn_80037230(a->model, name) & 0x200) {
                int node = ModelNodeFind(a->model, name);

                if (fn_800388A4(a->model, node) != 0) {
                    ShotBoneHit(a, s, node, i);
                }
            }
        }
    } else {
        int bone = s->bone;

        if ((fn_80037230(a->model, ModelBoneName(a->model, bone)) & 0x200) && bone >= 0 &&
            bone < ModelBoneCount(a->model)) {
            int name = ModelBoneName(a->model, bone);
            int node = ModelNodeFind(a->model, name);

            if (fn_800388A4(a->model, node) != 0) {
                ShotBoneHit(a, s, node, bone);
            }
        }
    }
    return 1;
}
// Arguments of the animation messages.
struct ActorAnimArgs {
    Actor* actor;           // 0x00
    int anim;               // 0x04
    int unk8;
    int unkC;               // 0x0c
    int speed;              // 0x10: 0 for the normal speed
    int unk14;              // 0x14
    int unk18;              // 0x18
};

// 0x800E75C0: starts an animation on the actor's model; 0x40000000 (the model follows the animation) and
// 0x80000000 (it does not) record which way.
extern "C" int fn_800E75C0(int msg, ActorAnimArgs* args) {
    Actor* a = args->actor;
    float speed;
    unsigned long old;

    if (a->anim == -1) {
        a->anim = fn_80090EA4(a->id, a->model);
        if (a->anim == -1) {
            return 0;
        }
    }
    *(int*)a->pad114 = args->anim;
    fn_8008F378(a->anim);
    speed = args->speed != 0 ? (float)args->speed / 4096.0f : 1.0f;
    old = a->flags;
    a->flags = old & 0x3FFFFFFF;
    switch (msg) {
    case 0xC10:
    case 0xC12:
        a->flags |= 0x40000000;
        fn_80090974(a->anim, 0, args->anim, speed, args->unkC, args->unk14, args->unk18);
        break;
    case 0xC04:
    case 0xC0D:
        a->flags |= 0x40000000;
        fn_80090778(a->anim, 0, args->anim, args->unkC, args->unk14, args->unk18, speed);
        break;
    case 0xC11:
        a->flags |= 0x80000000;
        fn_80090974(a->anim, 0, args->anim, speed, args->unkC, args->unk14, args->unk18);
        break;
    case 0xC09:
        a->flags |= 0x80000000;
        fn_80090778(a->anim, 0, args->anim, args->unkC, args->unk14, args->unk18, speed);
        break;
    }
    if ((a->flags & 0x40000000) && (old & 0x80000000)) {
        ActorSetPlacement(a, (PlaceF*)fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0)));
    } else if ((a->flags & 0x80000000) && (old & 0x40000000)) {
        LinkInfoInit(&a->matrix);
    }
    return 1;
}
// 0x800E77BC draws the actor's model with a red/blue highlight (same sequence as u_80132EFC's powerup draw).
extern "C" void fn_800E77BC(Actor* a) {
    ModelBlock blk;
    int skin;
    int model;

    model = fn_800390D8(a->model, a->model);
    skin = fn_8003A1F0(model, a->bones, ModelAnimate(a->model, 0, 0));
    ModelLoadBlockA((int*)&blk);
    blk.col[0] = 0xFF;
    blk.col[1] = 0;
    blk.col[2] = 0;
    blk.col[3] = 0xFF;
    blk.col[4] = 0;
    blk.col[5] = 0;
    blk.col[6] = 0xFF;
    blk.col[7] = 0xFF;
    fn_800C60C4(500000, 1);
    fn_8003F15C(model, skin, a->boneCount, &lbl_80455810, (int*)&blk, a->scanRange);
}
// 0x800E7890 returns the actor's model (the second argument is unused).
extern "C" int fn_800E7890(Actor* a, int* out) {
    return a->model;
}
// Places the actor so that its root bone ends up at `place`: the actor matrix is `place` times the inverse
// of the root bone's rest rotation, offset by the rotated rest translation.
void ActorSetPlacement(Actor* a, PlaceF* place) {
    Vec3 off;
    Mtx34 bone;
    Mtx34 rot;
    float translations[0x2FD];
    float rotations[0x3F8];

    ModelBoneTranslations(a->model, translations);
    ModelBoneRotations(a->model, rotations);
    BoneGetMatrix(&bone, rotations);
    fn_800A0168(&bone, &bone);
    fn_8009FC6C(&a->matrix, &bone, (Mtx34*)place);
    off.x = -translations[0];
    off.y = -translations[1];
    off.z = -translations[2];
    fn_800A0168(&rot, (Mtx34*)place);
    fn_800A0030(&off, &rot, &off);
    a->matrix.m[2][1] = place->pos.x + off.x;
    a->matrix.m[2][2] = place->pos.y + off.y;
    a->matrix.m[2][3] = place->pos.z + off.z;
}
// The ghost actions (as in u_800E7E20: the player's table at 0x1288, one timer per action after it).
struct GhostAction {
    const char* name;
    u32 hash;
    int time;
    float range;
    float range2;
    int hostOnly;
};

struct ActionOwner {
    u8 pad0[0x1288];
    GhostAction* actions;   // 0x1288
    int actionTimes[9];     // 0x128C
};

// Index of the ghost action with this hash, -1 if none.  Evidence for an inline: every accessor below range-checks
// the result (`i < 0 || i >= 9`) right after the search already produced only 0-8 or -1.
static inline int GhostActionIndex(ActionOwner* p, u32 hash) {
    int i;

    for (i = 0; i < 9; i++) {
        if (hash == p->actions[i].hash) {
            return i;
        }
    }
    return -1;
}

// 0x800E797C: the action's second range, -1.0f for an unknown action.
extern "C" float fn_800E797C(ActionOwner* p, u32 hash) {
    int i = GhostActionIndex(p, hash);

    if (i < 0 || i >= 9) {
        return -1.0f;
    }
    return p->actions[i].range2;
}

// 0x800E7A64: the action's default time, 0 for no or an unknown action.
extern "C" int fn_800E7A64(ActionOwner* p, u32 hash) {
    if (hash != 0) {
        int i = GhostActionIndex(p, hash);

        if (i < 0 || i >= 9) {
            return 0;
        }
        return p->actions[i].time;
    }
    return 0;
}

// 0x800E7B5C: sets the action's current time.
extern "C" void fn_800E7B5C(ActionOwner* p, u32 hash, int time) {
    int i;

    if (hash == 0) {
        return;
    }
    i = GhostActionIndex(p, hash);
    if (i < 0 || i >= 9) {
        return;
    }
    p->actionTimes[i] = time;
}

// 0x800E7C44: the action's current time, 0 for no or an unknown action.
extern "C" int fn_800E7C44(ActionOwner* p, u32 hash) {
    if (hash != 0) {
        int i = GhostActionIndex(p, hash);

        if (i < 0 || i >= 9) {
            return 0;
        }
        return p->actionTimes[i];
    }
    return 0;
}

// 0x800E7D38: the action's range, -1.0f for an unknown action.
extern "C" float fn_800E7D38(ActionOwner* p, u32 hash) {
    int i = GhostActionIndex(p, hash);

    if (i < 0 || i >= 9) {
        return -1.0f;
    }
    return p->actions[i].range;
}
