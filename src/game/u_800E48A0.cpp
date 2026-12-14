// u_800E48A0.cpp (0x800E48A0-0x800E7E20), split from the old u_800E1B5C range: ActorUpdate, ActorDefaultMsg,
// ActorInitBase, ActorSetPlacement and their helpers.
// Boundary evidence: .rodata 0x80344F48-0x80345068 (a 0x80-byte zero initialiser, then the ghost-action table,
// "QUERY", the play-state names, "Steel", "MISSING (%d)"); .sdata2 0x804D71F0-0x804D7230 (own 0.0f/1.0f and
// double, last constant 0x804D7228 read by fn_800E7D38); .data 0x8039C458-0x8039C498 (switch table).
// The next file starts at fn_800E7E20, the first reader of the second string pool (via 0x8039C498).
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/actor.h"

int ActorPlayAnim(int handle, unsigned long hash, int arg);   // 0x800C6E8C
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

// Model draw parameters (ModelLoadBlockA copies the current set; u_80132EFC uses the same block).
struct ModelBlock {
    int pad[12];
    unsigned char col[8];  // 0x30
    int tail;
};

// TODO (not drafted yet, 0x3C4 bytes at 0x800E48A0)
// ActorUpdate__FP5Actorf
// TODO (not drafted yet, 0x17E0 bytes at 0x800E4C64)
// ActorDefaultMsg__FP5ActoriPvi
// TODO (not drafted yet, 0x57C bytes at 0x800E6444)
// ActorInitBase__FP5Actor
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

// 0x800E69C0 swaps the actor's model: releases the old one, loads `model`, and copies the new model's two
// bounding boxes into the actor (zero when the model has none).
extern "C" void fn_800E69C0(Actor* a, int model) {
    ModelBounds* b;

    fn_800390F4(a->model);
    a->model = fn_800391DC(model);
    a->unk98 = fn_80037C20(a->model);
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
// TODO (not drafted yet, 0x284 bytes at 0x800E6AD4)
// fn_800E6AD4
// 0x800E6D58 plays the actor's 0xF7165AAE animation event on itself.
extern "C" void fn_800E6D58(Actor* a) {
    ActorPlayAnim(a->id, 0xF7165AAE, a->id);
}
// TODO (not drafted yet, 0x304 bytes at 0x800E6D88)
// fn_800E6D88
// TODO (not drafted yet, 0x188 bytes at 0x800E708C)
// fn_800E708C
// TODO (not drafted yet, 0x3AC bytes at 0x800E7214)
// fn_800E7214
// TODO (not drafted yet, 0x1FC bytes at 0x800E75C0)
// fn_800E75C0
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
