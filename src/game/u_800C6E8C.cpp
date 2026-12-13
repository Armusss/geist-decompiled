// u_800C6E8C.cpp (0x800C6E8C-0x800C99E8): actor aim point / aim state helpers and the per-actor animation
// callbacks (.data 0x8039B770, .sdata2 0x804D6F10-0x804D6F30), then actor rendering, collision hooks and the
// actor type registry (.data 0x8039B780, .bss 0x80451000-0x80451780, .sbss 0x804D48D0-0x804D48F8, .sdata
// 0x804D2BA8-0x804D2BB8). Split from the old u_800C5028 range.
// Boundary evidence: start: own .sdata2 pool from 0x804D6F10 (int-to-float double, a duplicate of
// 0x804D6EE8) and ActorPlayAnim called out of line (see u_800C5028.cpp). End: the next file's pool starts
// at 0x804D6F30 with its own 1.0f (this file's 1.0f is 0x804D6F28) and int-to-float double 0x804D6F38.
// Tentative: the render / registry part (0x800C78F0-0x800C99E8) reads no floats and may be its own file;
// no evidence found yet (no out-of-line call to a small earlier function across it).
// Names are descriptive guesses; unmatched against retail unless noted.

typedef unsigned long u32;
typedef signed long s32;
typedef unsigned char u8;

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void qsort(void* base, unsigned long n, unsigned long size, int (*cmp)(const void*, const void*));
void fn_80026660(int msg, void* handler, int arg);
void fn_800933D0(int anim);
void fn_8009337C(int anim);
int fn_80084540(int to, int msg, void* data, void* result);
}
void AnimUnref(int anim);
void AnimRef(int anim);


struct TargetPoint {
    char pad0[0x24];
    int x;  // 0x24
    int y;  // 0x28
    int z;  // 0x2c
};
struct Actor;
// Actor type descriptor (see include/game/actor.h; that header cannot be included here because this file
// also uses the character view of Actor, float position at +0x84).
struct ActorType {
    int unk0;                                  // 0x00
    const char* name;                          // 0x04
    void* msg;                                 // 0x08
    void (*update)(Actor* actor, float dt);    // 0x0C
    int (*init)(Actor* actor);                 // 0x10
    void* unk14;                               // 0x14
    void (*destroy)(Actor* actor);             // 0x18
    void* unk1C[5];                            // 0x1C
};
struct ActorDef {
    char pad0[0x28];
    int unk28;          // 0x28
    u32 asset;          // 0x2c
    u32 asset2;         // 0x30
};
// Two views share the name (include/game/actor.h): the world-object actor (def/info/type at +0x80..+0x88)
// and the character (float position at +0x84, conditions at +0x270).
struct WorldView {
    void* info;         // 0x84
    ActorType* type;    // 0x88
    int id;             // 0x8c
};
struct ActorEffect {
    int unk0;
    void* effect;       // 0x4
};
struct Actor {
    char pad0[0x30];
    int (*handler)(int msg, void* data);  // 0x30
    char pad34[0x38 - 0x34];
    int handle;         // 0x38
    int unk3C;          // 0x3c
    int unk40;          // 0x40
    char pad44[0x4C - 0x44];
    int unk4C;          // 0x4c
    char pad50[0x80 - 0x50];
    ActorDef* def;      // 0x80
    union {
        float pos[3];   // 0x84 (character)
        WorldView w;    // 0x84 (world object)
    };
    int model;          // 0x90
    char pad94[0x9C - 0x94];
    void* bones;        // 0x9c
    char padA0[0xAC - 0xA0];
    u32 flags;          // 0xac
    char sound[0x110 - 0xB0];  // 0xb0
    int anim;           // 0x110
    char pad114[0x11C - 0x114];
    void* effect;       // 0x11c
    char pad120[0x124 - 0x120];
    int effectCount;    // 0x124
    ActorEffect* effects;  // 0x128
    char pad12C[0x218 - 0x12C];
    int unk218;         // 0x218
    int unk21C;         // 0x21c
    int targetMode;     // 0x220
    int unk224;         // 0x224
    int unk228;         // 0x228
    union {
        float point[3]; // 0x22c  mode 1: a point
        TargetPoint* target;  // mode 2: a target object (the point is at +0x24)
    };
    int unk238;         // 0x238
    int unk23C;         // 0x23c
    char pad240[0x270 - 0x240];
    int memFlags;       // 0x270 (MemFlagIsSet bits)
    char pad274[0x5F8 - 0x274];
    u32* unk5F8;        // 0x5f8
};


// 0x800C6E8C: the point an actor is aiming at; true when it is a real target
int ActorAimPoint(Actor* a, float* out)
{
    TargetPoint* t;

    if (a->targetMode == 1) {
        out[0] = a->point[0];
        out[1] = a->point[1];
        out[2] = a->point[2];
        return 1;
    } else if (a->targetMode == 2 && (t = a->target) != 0) {
        out[0] = (float)t->x;
        out[1] = (float)t->y;
        out[2] = (float)t->z;
        return 1;
    } else {
        out[0] = a->pos[0];
        out[1] = a->pos[1];
        out[2] = a->pos[2];
        return 0;
    }
}

// 0x800C6F58: clears an actor's aim state
extern "C" int fn_800C6F58(Actor* a)
{
    if (a == 0) {
        return 0;
    }
    a->targetMode = 0;
    a->unk238 = -1;
    a->unk23C = -1;
    return 1;
}

struct Mtx34;
struct Vec3;
// Level object table (set by fn_800C9480 when a file of type 0xb is loaded).
struct LevelObj {
    u32 id;             // 0x0
    char pad4[0xEC - 0x4];
};
struct LevelFile {
    int type;           // 0x0
    char pad4[0x10 - 0x4];
    int objCount;       // 0x10
    int count14;        // 0x14
    LevelObj* objs;     // 0x18
    void* data1C;       // 0x1c
};
// Camera-follow slots: a matrix block with a handle and the followed actor.
struct CamSlot {
    char mtx[0x60];
    int handle;         // 0x60
    Actor* actor;       // 0x64
};
struct ActorState {
    int unk0[4];
    int unk10;          // 0x10
    int unk14;          // 0x14
    int unk18;          // 0x18
};
extern "C" {
void FileFlushBuffer(void* dst, u32 size);
void fn_80026680(int msg, void* handler, int arg);
void fn_800C6664(int handle);
void fn_800C6834(int handle);
int fn_800C6AE8(void* slot, void* fn, int a, int b);
int fn_800C94E4(int a, int b, void** c, int d);
void fn_800C9D3C(void* a);
void fn_800C7910(void);
void fn_800C9944(Mtx34* m);
void fn_800C9480(int msg, struct LevelFile* f, u32 size);
}
int BitsetCount(u32* bits, int a, int b);
int MemFlagIsSet(void* flags, int bit);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
extern ActorType* lbl_80451000[64];
extern CamSlot lbl_80451100[16];
extern ActorState lbl_8039B780;
extern LevelFile* lbl_804D48D0;
extern u8* lbl_804D48D4;
extern u32* lbl_804D48D8;
extern u8* lbl_804D48DC;
extern u32* lbl_804D48E0;
extern int lbl_804D48E4;
extern int lbl_804D48E8;
void MineSlotsFree();
void MineSlotsClear();
void ActorGetMatrix(Mtx34* m, Actor* a);
extern int lbl_804D48F0;
struct Owner;
extern u32 lbl_8039B770[4];
int ConditionUpdateBit(void* cond, int bit, int set);
void ConditionSetBit(void* cond, int bit, int value);
void FollowSetTargetObj(void* range, void* obj);
void RangeResetPending(void* cond);
int ActorPlayAnim(int actor, u32 anim, int arg);
int OwnerId(Owner* o);
void VFree(void* p);
void ActorRender(Actor* a);
int ActorFn80022FD8(Actor* a);
void ActorUnlinkOwnerObjects(Actor* a);
int ActorInitBase(Actor* a);
int AssetFind(u32 table, u32 key);
extern "C" {
void fn_80090D6C(int anim);
void fn_800390F4(int model);
void SoundSetStopAll(void* s);
int fn_80049940(void);
int fn_80212814(int handle, int a, int b, int c, int d, int e);
void fn_8021284C(int handle);
void fn_801D55CC(void* effect);
}
void PoolFree(void* p, void* base, int size, void* bits);
int ModelAnimate(int model, char* bones, int arg);
extern "C" {
int fn_8003A1F0(int model, void* bones, int frame);
void fn_80039958(int model, Mtx34* m, int frame, int a, int b);
}
// Collision query passed to fn_800C94E4.
struct CollideQuery {
    Actor* actor;
    int unk4;
    int unk8[2];
};
// Message 0xC0D payload.
struct ActorMsgC0D {
    Actor* actor;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
};
struct Mtx34 {
    float m[3][4];
};
extern "C" {
int SendMsg(int to, int msg, void* data);
void fn_800B20B8(Actor* a, int b);
void fn_8016D68C(void* dst, void* src);
}
// Aim/animation message payloads.
struct AimMsg {
    int unk0;
    int unk4;           // 0x4
    int unk8;           // 0x8
    int unkC;           // 0xc
    char point[0xC];    // 0x10
};
struct AnimMsg {
    int unk0;
    int target;         // 0x4
    int unk8;
    int anim;           // 0xc
    u32 animHash;       // 0x10
};

//@@800C6F84
// Aim mode 3: aims at a point from the message.
extern "C" int fn_800C6F84(Actor* a, AimMsg* m)
{
    if (a == 0) {
        return 0;
    }
    a->unk21C = 0;
    a->unk218 = m->unk4;
    a->unk224 = m->unk8;
    a->unk228 = m->unkC;
    a->targetMode = 3;
    ConditionUpdateBit(&a->memFlags, 4, 1);
    ConditionSetBit(&a->memFlags, 0, 0);
    ConditionSetBit(&a->memFlags, 0xD, 0);
    fn_8016D68C(a->point, m->point);
    return 1;
}
//@@end
//@@800C702C
// Aim mode 2: aims at the message target's object; the aim kind comes from the hash table.
extern "C" int fn_800C702C(Actor* a, AnimMsg* m)
{
    void* obj;
    int kind;
    int i;
    if (a == 0) {
        return 0;
    }
    obj = 0;
    SendMsg(m->target, 0x416, &obj);
    if (obj != 0) {
        a->unk21C = 0;
        if (m->unk8 == lbl_8039B770[0]) {
            kind = 0;
        } else if (m->unk8 == lbl_8039B770[1]) {
            kind = 1;
        } else if (m->unk8 == lbl_8039B770[2]) {
            kind = 2;
        } else if (m->unk8 == lbl_8039B770[3]) {
            kind = 3;
        } else {
            kind = 2;
        }
        a->unk218 = kind;
        a->unk224 = m->anim;
        a->unk228 = m->animHash;
        a->targetMode = 2;
        ConditionUpdateBit(&a->memFlags, 4, 1);
        ConditionSetBit(&a->memFlags, 0, 0);
        ConditionSetBit(&a->memFlags, 0xD, 0);
        a->target = (TargetPoint*)obj;
    } else {
        a->unk21C = 0;
        a->targetMode = 0;
        ActorPlayAnim(m->anim, m->animHash, OwnerId((Owner*)a));
    }
    return 1;
}
//@@end
//@@800C7178
// Follows the message target's object if it has one, else stops following and plays the animation.
extern "C" int fn_800C7178(Actor* a, AnimMsg* m)
{
    void* obj;
    if (a == 0) {
        return 0;
    }
    obj = 0;
    SendMsg(m->target, 0x416, &obj);
    if (obj != 0) {
        fn_800B20B8(a, m->target);
        FollowSetTargetObj(&a->memFlags, obj);
        ConditionUpdateBit(&a->memFlags, 0x15, 1);
        ConditionUpdateBit(&a->memFlags, 4, 1);
    } else {
        ConditionUpdateBit(&a->memFlags, 0x15, 0);
        RangeResetPending(&a->memFlags);
        a->unk21C = 0;
        a->targetMode = 0;
        ActorPlayAnim(m->anim, m->animHash, OwnerId((Owner*)a));
    }
    return 1;
}
//@@end
// TODO (not drafted yet, 0x230 bytes at 0x800C725C)
// fn_800C725C
// TODO (not drafted yet, 0x464 bytes at 0x800C748C)
// fn_800C748C
//@@800C78F0
extern "C" void fn_800C78F0(void) {
    MineSlotsFree();
}
//@@end
//@@800C7910
extern "C" void fn_800C7910(void) {
    MineSlotsClear();
}
//@@end
//@@800C7930
int ActorTypeRegister(ActorType* t);
extern ActorType gAmmoRefillType;
extern ActorType gClockType;
extern ActorType gCollectionGhostType;
extern ActorType gCollectionHostType;
extern ActorType gDestroyableType;
extern ActorType gEvacPointType;
extern ActorType gGaugeExplodeType;
extern ActorType gGhostBarrierType;
extern ActorType gGrenadeType;
extern ActorType gHazardType;
extern ActorType gLaserScopeType;
extern ActorType gLightningType;
extern ActorType gMirrorType;
extern ActorType gPickupType;
extern ActorType gPossessableClockType;
extern ActorType gRepelType;
extern ActorType gRetinalType;
extern ActorType gRobotArmType;
extern ActorType gScannableType;
extern ActorType gThermostatType;
extern ActorType gTimedPowerupType;
extern ActorType gWhiteOutCrateType;
extern ActorType gWhiteOutExplodeType;
extern ActorType lbl_8039CD28;
extern ActorType lbl_8039E6B8;
extern ActorType lbl_8039F498;
extern ActorType lbl_8039F634;
extern ActorType lbl_8039FF60;
extern ActorType lbl_803AD370;
extern ActorType lbl_803ADF68;
extern ActorType lbl_803BA100;
extern ActorType lbl_803BA164;
extern ActorType lbl_803BA280;
extern ActorType lbl_803BB938;
extern ActorType lbl_803BC9F8;
extern ActorType lbl_803BD988;
extern ActorType lbl_803BD9B8;
extern ActorType lbl_803C0C78;
// Registers every world-object actor type.
extern "C" void fn_800C7930(void)
{
    ActorTypeRegister(&lbl_8039CD28);
    ActorTypeRegister(&lbl_8039E6B8);
    ActorTypeRegister(&lbl_8039F498);
    ActorTypeRegister(&lbl_8039F634);
    ActorTypeRegister(&lbl_8039FF60);
    ActorTypeRegister(&gTimedPowerupType);
    ActorTypeRegister(&gHazardType);
    ActorTypeRegister(&gEvacPointType);
    ActorTypeRegister(&gRepelType);
    ActorTypeRegister(&gPickupType);
    ActorTypeRegister(&gLightningType);
    ActorTypeRegister(&gGhostBarrierType);
    ActorTypeRegister(&lbl_803ADF68);
    ActorTypeRegister(&lbl_803BA100);
    ActorTypeRegister(&lbl_803BA164);
    ActorTypeRegister(&lbl_803AD370);
    ActorTypeRegister(&lbl_803BA280);
    ActorTypeRegister(&lbl_803BB938);
    ActorTypeRegister(&gWhiteOutExplodeType);
    ActorTypeRegister(&gWhiteOutCrateType);
    ActorTypeRegister(&lbl_803BC9F8);
    ActorTypeRegister(&lbl_803BD988);
    ActorTypeRegister(&lbl_803BD9B8);
    ActorTypeRegister(&gGrenadeType);
    ActorTypeRegister(&gScannableType);
    ActorTypeRegister(&gLaserScopeType);
    ActorTypeRegister(&gRobotArmType);
    ActorTypeRegister(&gThermostatType);
    ActorTypeRegister(&gGaugeExplodeType);
    ActorTypeRegister(&gRetinalType);
    ActorTypeRegister(&gAmmoRefillType);
    ActorTypeRegister(&lbl_803C0C78);
    ActorTypeRegister(&gMirrorType);
    ActorTypeRegister(&gCollectionGhostType);
    ActorTypeRegister(&gCollectionHostType);
    ActorTypeRegister(&gClockType);
    ActorTypeRegister(&gPossessableClockType);
    ActorTypeRegister(&gDestroyableType);
}
//@@end
//@@800C7B14
// Actor record for a type-1 handle: the first lbl_804D48E4 records are 0x130 bytes, the rest 0x168.
extern "C" u8* fn_800C7B14(u32 h)
{
    int i = h & 0xFFFFFF;
    if ((int)(h >> 24) == 1) {
        if (i < lbl_804D48E4) {
            return lbl_804D48D4 + i * 0x130;
        }
        return lbl_804D48DC + (i - lbl_804D48E4) * 0x168;
    }
    return 0;
}
//@@end
//@@800C7B5C
// Default colour callback: opaque black.
void ActorFn800C7B5C(Actor* a, void* out) {
    u8* c = (u8*)out;
    c[0] = 0;
    c[1] = 0;
    c[2] = 0;
    c[3] = 0xFF;
}
//@@end
//@@800C7B78
// (Re)initialises an actor: releases its old model/bones/sounds, runs the type's destroy and init
// callbacks (ActorInitBase when there is no init), then plays the spawn animation and its asset effect.
extern "C" int fn_800C7B78(Actor* a)
{
    int ok;
    int asset;
    int effect;
    if (a->flags & 0x01000000) {
        return 0;
    }
    if (ActorFn80022FD8(a) != 0) {
        ActorUnlinkOwnerObjects(a);
    }
    fn_80090D6C(a->anim);
    if (a->model != -1) {
        fn_800390F4(a->model);
    }
    if (a->bones != 0) {
        VFree(a->bones);
        a->bones = 0;
    }
    SoundSetStopAll(a->sound);
    if (fn_80049940() != 0 && a->w.type != 0 && a->w.type->destroy != 0) {
        a->w.type->destroy(a);
    }
    if (a->w.type != 0 && a->w.type->init != 0) {
        ok = a->w.type->init(a);
    } else {
        ok = ActorInitBase(a);
    }
    if (ok == 0) {
        ActorRender(a);
        return 0;
    }
    ActorPlayAnim(a->handle, 0xD3EE4649, a->handle);
    if (a->def != 0) {
        asset = AssetFind(-1, a->def->asset);
        effect = AssetFind(0xF1754BF2, a->def->asset2);
        fn_80212814(a->handle, asset, effect, 1, 0, 0);
    }
    return 1;
}
//@@end
//@@800C7CE8
// Releases an actor (model, bones, effects, sounds, type destroy callback) and returns its record to the
// pool it came from.
void ActorRender(Actor* a)
{
    int i;
    if (a != 0) {
        fn_8021284C(a->handle);
        if (ActorFn80022FD8(a) != 0) {
            ActorUnlinkOwnerObjects(a);
        }
        if (a->model != -1) {
            fn_80090D6C(a->anim);
            fn_800390F4(a->model);
        }
        if (a->bones != 0) {
            VFree(a->bones);
            a->bones = 0;
        }
        if (a->effect != 0) {
            fn_801D55CC(a->effect);
            a->effect = 0;
        }
        if (a->effectCount != 0) {
            for (i = 0; i != a->effectCount; i++) {
                fn_801D55CC(a->effects[i].effect);
                a->effects[i].effect = 0;
            }
            VFree(a->effects);
            a->effects = 0;
            a->effectCount = 0;
        }
        SoundSetStopAll(a->sound);
        if (a->w.type != 0 && a->w.type->destroy != 0) {
            a->w.type->destroy(a);
        }
        if ((u8*)a >= lbl_804D48D4 && (u8*)a < lbl_804D48D4 + lbl_804D48E4 * 0x130) {
            PoolFree(a, lbl_804D48D4, 0x130, lbl_804D48D8);
        } else if ((u8*)a >= lbl_804D48DC && (u8*)a < lbl_804D48DC + 0x20 * 0x168) {
            PoolFree(a, lbl_804D48DC, 0x168, lbl_804D48E0);
        }
    }
}
//@@end
// TODO (not drafted yet, 0x318 bytes at 0x800C7E80)
// fn_800C7E80
//@@800C8198
// True while fewer than 32 bits of the set are on.
extern "C" int fn_800C8198(void)
{
    return BitsetCount(lbl_804D48E0, 0x20, 1) < 0x20;
}
//@@end
//@@800C81DC
// Per-frame pass: runs the collision query for every live actor record and animates/draws the models of
// the 0x130-byte records.
extern "C" void fn_800C81DC(void)
{
    Mtx34 m;
    ActorMsgC0D msg;
    CollideQuery q;
    int mode;
    int i;
    Actor* a;
    int anim;
    int frame;
    int v;

    mode = lbl_804D48E8 != 0 ? 0x803 : 0x800;
    for (i = 0; i < lbl_804D48E4; i++) {
        a = (Actor*)(lbl_804D48D4 + i * 0x130);
        if (((1 << (i & 0x1F)) & lbl_804D48D8[i / 32]) && !(a->flags & 0x01000000)) {
            q.unk4 = 0;
            fn_800C94E4(i, mode, (void**)&q, 0);
            if (a->model != -1) {
                ActorGetMatrix(&m, a);
                anim = ModelAnimate(a->model, (char*)a->bones, 0);
                frame = fn_8003A1F0(a->model, a->bones, anim);
                v = a->def->unk28;
                if (v != -1) {
                    msg.actor = a;
                    msg.unk4 = v;
                    msg.unk8 = 0;
                    msg.unkC = 8;
                    msg.unk10 = 0x1000;
                    msg.unk14 = 0;
                    msg.unk18 = 0;
                    if (a->handler != 0) {
                        a->handler(0xC0D, &msg);
                    }
                }
                fn_80039958(a->model, &m, frame, a->unk3C, a->unk40);
            }
        }
    }
    for (i = 0; i < 0x20; i++) {
        if ((1 << (i & 0x1F)) & lbl_804D48E0[i / 32]) {
            q.unk4 = 0;
            fn_800C94E4(i + lbl_804D48E4, mode, (void**)&q, 0);
        }
    }
}
//@@end
//@@800C8394
// Collision callback: runs the query against the queried actor's id unless that
// actor is missing or flagged 0x01000000.
int ActorCollide(int mode, void** q)
{
    Actor* a = (Actor*)*q;
    if (a == 0) {
        return 0;
    }
    if (a->flags & 0x01000000) {
        return 0;
    }
    return fn_800C94E4(a->w.id, mode, q, 0);
}
//@@end
//@@800C83F0
// Adds a type to the first free registry slot; false when all 64 are used.
int ActorTypeRegister(ActorType* t)
{
    int i;
    for (i = 0; i < 64; i++) {
        if (lbl_80451000[i] == 0) {
            lbl_80451000[i] = t;
            return 1;
        }
    }
    return 0;
}
//@@end
//@@800C843C
// Renders every live actor record, then frees the record pools.
extern "C" void fn_800C843C(void)
{
    int i;
    fn_800C78F0();
    if (lbl_804D48E0 != 0) {
        for (i = 0; i < lbl_804D48E4; i++) {
            if ((1 << (i & 0x1F)) & lbl_804D48D8[i / 32]) {
                ActorRender((Actor*)(lbl_804D48D4 + i * 0x130));
            }
        }
        for (i = 0; i < 0x20; i++) {
            if ((1 << (i & 0x1F)) & lbl_804D48E0[i / 32]) {
                ActorRender((Actor*)(lbl_804D48DC + i * 0x168));
            }
        }
        VFree(lbl_804D48E0);
        VFree(lbl_804D48DC);
        if (lbl_804D48D8 != 0) {
            VFree(lbl_804D48D8);
            VFree(lbl_804D48D4);
        }
        lbl_804D48D4 = 0;
        lbl_804D48D8 = 0;
        lbl_804D48DC = 0;
        lbl_804D48E0 = 0;
        lbl_804D48E4 = -1;
    }
}
//@@end
// TODO (not drafted yet, 0x3E0 bytes at 0x800C8564)
// fn_800C8564
// TODO (not drafted yet, 0x584 bytes at 0x800C8944)
// fn_800C8944
//@@800C8EC8
// Resets the actor system state and registers the message 1 handlers.
extern "C" void fn_800C8EC8(void)
{
    lbl_804D48D0 = 0;
    lbl_804D48D4 = 0;
    lbl_804D48D8 = 0;
    lbl_804D48DC = 0;
    lbl_804D48E0 = 0;
    lbl_804D48E8 = 0;
    memset(lbl_80451000, 0, sizeof(lbl_80451000));
    fn_80026680(1, (void*)fn_800C9480, 0);
    fn_80026660(1, (void*)fn_800C94E4, 0);
    memset(&lbl_8039B780, 0, 0x1C);
    lbl_8039B780.unk14 = -1;
    lbl_8039B780.unk18 = -1;
    lbl_8039B780.unk10 = -1;
    fn_800C7910();
}
//@@end
// TODO (not drafted yet, 0x4A8 bytes at 0x800C8F6C)
// fn_800C8F6C
//@@800C9414
// Finds the level object with the given id.
extern "C" LevelObj* fn_800C9414(u32 id)
{
    int i;
    if (lbl_804D48D0 == 0) {
        return 0;
    }
    if (id == 0) {
        return 0;
    }
    for (i = 0; i < lbl_804D48D0->objCount; i++) {
        if (id == lbl_804D48D0->objs[i].id) {
            return &lbl_804D48D0->objs[i];
        }
    }
    return 0;
}
//@@end
//@@800C9480
// File-loaded handler: keeps the file and, for a level file (type 0xb), sets its table pointers.
extern "C" void fn_800C9480(int msg, LevelFile* f, u32 size)
{
    FileFlushBuffer(f, size);
    lbl_804D48D0 = f;
    if (f->type == 0xB) {
        f->data1C = (u8*)f + 0x20;
        lbl_804D48D0->objs = (LevelObj*)((u8*)f + lbl_804D48D0->count14 * 0x38 + 0x20);
    }
}
//@@end
// TODO (not drafted yet, 0x308 bytes at 0x800C94E4)
// fn_800C94E4
//@@800C97EC
extern "C" void fn_800C97EC(int h)
{
    int i = h & 0xFFFFFF;
    if (i >= 0 && i < 16) {
        fn_800C6664(lbl_80451100[i].handle);
    }
}
//@@end
//@@800C9830
extern "C" void fn_800C9830(int h)
{
    int i = h & 0xFFFFFF;
    if (i >= 0 && i < 16) {
        fn_800C6834(lbl_80451100[i].handle);
    }
}
//@@end
//@@800C9874
// Takes the next camera-follow slot for an actor; returns a 0x15 handle or -1 when all 16 are used.
extern "C" int fn_800C9874(Actor* a, int arg)
{
    int i = lbl_804D48F0;
    CamSlot* s;
    if (i < 16) {
        s = &lbl_80451100[i];
        lbl_804D48F0 = i + 1;
        s->handle = fn_800C6AE8(s, (void*)fn_800C9944, 0, arg);
        s->actor = a;
        ActorGetMatrix((Mtx34*)s, s->actor);
        return (i & 0xFFFFFF) | 0x15000000;
    }
    return -1;
}
//@@end
//@@800C990C
extern "C" int fn_800C9968(int msg, int a, int* data);

// Registers the message 0x15 handler and clears the state word.
extern "C" void fn_800C990C(void) {
    fn_80026660(0x15, (void*)fn_800C9968, 0);
    lbl_804D48F0 = 0;
}
//@@end
//@@800C9944
// Fills the matrix with the world matrix of the actor stored at +0x64.
extern "C" void fn_800C9944(Mtx34* m) {
    ActorGetMatrix(m, *(Actor**)((u8*)m + 0x64));
}
//@@end
//@@800C9968
extern "C" int fn_800C9968(int msg, int a, int* data) {
    return 0;
}
//@@end
//@@800C9970
// Queues the actor's deferred draw unless flag 0x29 is clear and bit 0 of +0x4c is set.
extern "C" void fn_800C9970(Actor* a)
{
    if (MemFlagIsSet(&a->memFlags, 0x29) == 0 && (a->unk4C & 1)) {
        return;
    }
    if (a->unk5F8 != 0 && (a->unk5F8[2] >> 3) != 0) {
        DeferAdd(3, (Vec3*)a->pos, fn_800C9D3C, a);
    }
}
//@@end
