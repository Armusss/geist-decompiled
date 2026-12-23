// u_800E48A0.cpp (0x800E48A0-0x800E7E20), split from the old u_800E1B5C range: ActorUpdate, ActorDefaultMsg,
// ActorInitBase, ActorSetPlacement and their helpers.
// Boundary evidence: .rodata 0x80344F48-0x80345068 (a 0x80-byte zero initialiser, then the ghost-action table,
// "QUERY", the play-state names, "Steel", "MISSING (%d)"); .sdata2 0x804D71F0-0x804D7230 (own 0.0f/1.0f and
// double, last constant 0x804D7228 read by fn_800E7D38); .data 0x8039C458-0x8039C498 (switch table).
// The next file starts at fn_800E7E20, the first reader of the second string pool (via 0x8039C498).
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/actor.h"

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
extern char lbl_80455810[];
}
extern "C" {
int fn_80019F88(void* data, Actor* actor);
int SendMsg(int to, int msg, void* data);
void fn_8009F028(Actor* a, IVec3* angles);
int fn_801D54DC(void* effect);
void fn_801D52E0(void* effect, PlaceF* m);
int fn_80090EA4(int owner, int model);
void fn_8008F378(int anim);
void fn_80090974(int anim, int layer, int a, int b, int c, int d, float speed);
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
void fn_8009F190(IVec3* out, void* place);
void VecSwapXY2(IVec3* out, IVec3* in);
void VecSwapXY(IVec3* out, IVec3* in);
void ActorGetMatrix(Mtx34* m, Actor* a);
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
void BoneWorldMatrix(Mtx34* out, Bone* bone, float* pos);
void ShotFire(Actor* a, int model, int node, float f, float g, Vec3* pos, Mtx34* m, Vec3* hit, Vec3* vel);
void LinkInfoInit(void* p);
void PlacementToMatrix(Mtx34* m, PlaceF* place);
void SoundSetMove(void* sound, Vec3* pos, float dt);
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
void MtxSetEuler(Mtx34* m, Vec3* angles);
void ActorFn8002378C(Actor* a, int id, int placement, int cb, int p1, int p2, int p3);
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
                PlaceF bone = mtx[(unsigned char)anim[a->links[i].bone]];

                fn_800A0168((Mtx34*)&bone, (Mtx34*)&bone);
                fn_801D52E0(a->links[i].effect, &bone);
            }
        }
    }
}

// 0x800E48A0: animates the actor's model and moves what is attached to it.
void ActorUpdate(Actor* a, float dt) {
    char* anim = 0;
    PlaceF* mtx = 0;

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
// TODO (not drafted yet, 0x17E0 bytes at 0x800E4C64)
// ActorDefaultMsg__FP5ActoriPvi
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
    ActorFn8002378C(a, a->id, (int)&m, (int)ActorCollide, (int)a->unk68, (int)a->unk50,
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
        if (fn_80037230(a->model, ModelBoneName(a->model, i)) & 0x200) {
            a->flags |= 0x100000;
            break;
        }
    }
    return 1;
}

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

        if (((ActorAssetInfo*)a->info)->models[0].model >= 0) {
            *next++ = ((ActorAssetInfo*)a->info)->models[0].model;
            count++;
        }
        if (((ActorAssetInfo*)a->info)->models[1].model >= 0) {
            *next++ = ((ActorAssetInfo*)a->info)->models[1].model;
            count++;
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
            int node = ModelNodeFind(a->model, ModelBoneName(a->model, bone));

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
        fn_80090974(a->anim, 0, args->anim, args->unkC, args->unk14, args->unk18, speed);
        break;
    case 0xC04:
    case 0xC0D:
        a->flags |= 0x40000000;
        fn_80090778(a->anim, 0, args->anim, args->unkC, args->unk14, args->unk18, speed);
        break;
    case 0xC11:
        a->flags |= 0x80000000;
        fn_80090974(a->anim, 0, args->anim, args->unkC, args->unk14, args->unk18, speed);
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
    fn_8003F15C(model, skin, a->boneCount, lbl_80455810, (int*)&blk, a->scanRange);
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
