// u_80161FF4.cpp: the character behaviour framework and HUD helpers (0x80161FF4-0x8016A774): attaching
// and detaching behaviours from the behaviour type table at 0x803A78C0, behaviour accessors, HUD quads and
// text. Several large functions are still only declared, each with a TODO.
// Names are descriptive guesses; unmatched against retail so far.

#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXVert.h>
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

struct Owner;
struct Beh;

struct Actor {
    u8 pad00[0x38];  // 0x00
    int id;          // 0x38
};

typedef int (*BehFunc)(Owner* owner, Beh* beh, int arg);

// Behaviour slot, embedded in the owner (Owner + 0x894).
struct Beh {
    float unk00[4];        // 0x00
    int state;             // 0x10
    unsigned short range14;  // 0x14 (0x14-0x2A: per-type tuning read by fn_80162EDC)
    unsigned short range16;  // 0x16
    unsigned short range18;  // 0x18
    unsigned short range1A;  // 0x1A
    unsigned short unk1C;    // 0x1C
    unsigned short unk1E;    // 0x1E
    unsigned short unk20;    // 0x20
    unsigned short unk22;    // 0x22
    unsigned short unk24;    // 0x24
    unsigned short unk26;    // 0x26
    unsigned short unk28;    // 0x28
    unsigned short unk2A;    // 0x2A
    u32 flags;             // 0x2C
    int targetKind;        // 0x30 (1 = position, 2 = actor id)
    union {
        int id;
        float pos[3];
    } target;              // 0x34
    u32 type;              // 0x40 (behaviour type id, -1 = none; compared unsigned)
    BehFunc fnA;           // 0x44
    BehFunc fnB;           // 0x48
    int argC;              // 0x4C
    BehFunc fnC;           // 0x50
    int unk54;             // 0x54
};

struct Owner {
    Placement place;       // 0x000
    u8 pad30[0x38 - 0x30]; // 0x030
    int id;                // 0x038
    u8 pad3C[0xCC - 0x3C]; // 0x03C
    int model;             // 0x0CC
    u8 padD0[0xD8 - 0xD0]; // 0x0D0
    int boneId1;           // 0x0D8
    int boneId2;           // 0x0DC
    u8 padE0[0xF0 - 0xE0]; // 0x0E0
    int nodeF0;            // 0x0F0
    u8 padF4[0x26C - 0xF4]; // 0x0F4
    int unk26C;            // 0x26C (picks the spread, 0..3)
    u8 cond[0x5C8 - 0x270];  // 0x270 condition bits
    float unk5C8;          // 0x5C8
    float unk5CC;          // 0x5CC (chance of the first aim bone)
    int unk5D0;            // 0x5D0 (picks the scale, 0..3)
    u8 pad5D4[0x894 - 0x5D4]; // 0x5D4
    Beh beh;               // 0x894 (ends at 0x8EC)
    int unk8EC;            // 0x8EC
    int unk8F0;            // 0x8F0
};

// Reply of message 0x400 (0x20 bytes): the target object.
struct TargetReply {
    Owner* target;         // 0x00
    u8 pad04[0x20 - 0x04];
};


// Data block of an actor (its +0x84; only the fields used here).
struct HudTargetInfo {
    int unk00;                // 0x00
    u8 pad04[0xE4 - 0x04];    // 0x04
    int unkE4;                // 0xE4 (-1 = none)
    int unkE8;                // 0xE8 (weapon model)
};

// The actor the host action points at (only the fields used here).
struct HudTarget {
    u8 pad00[0x38];           // 0x00
    u32 id;                   // 0x38 (type in the top byte)
    u8 pad3C[0x84 - 0x3C];    // 0x3C
    HudTargetInfo* unk84;     // 0x84
};

// A value the HUD eases towards its target.
struct HudEase {
    float target;             // 0x00
    float value;              // 0x04
};

// A button prompt of the element: a text key and an optional count.
struct HudPrompt {
    int key;                  // 0x00 (string key hash, 0 = no prompt)
    int unk4;                 // 0x04
    int count;                // 0x08
    int total;                // 0x0C
};

// HUD element (only the fields used here).
struct HudElem {
    int ready[2];             // 0x00 (read by HudBlockReady)
    int unk08;                // 0x08
    u32 flags;                // 0x0C (0x20000000: always drawn, 0x40000000: no screen tint)
    float unk10;              // 0x10
    float unk14[4];           // 0x14
    float unk24;              // 0x24
    float unk28;              // 0x28
    float unk2C;              // 0x2C
    float unk30;              // 0x30
    float unk34;              // 0x34
    float unk38;              // 0x38
    unsigned long unk3C;      // 0x3C (host action id shown, 0 = none)
    float unk40;              // 0x40 (its grow timer)
    unsigned long unk44;      // 0x44 (the previous action id)
    float unk48;              // 0x48 (its shrink timer)
    float unk4C;              // 0x4C (pulse phase)
    float unk50;              // 0x50
    float unk54;              // 0x54
    float unk58;              // 0x58
    float unk5C;              // 0x5C
    int unk60[6];             // 0x60 (1 = the ammo row is shown)
    float yaw;                // 0x78 (smoothed yaw of the weapon view)
    u8 pad7C[0x80 - 0x7C];    // 0x7C
    int unk80;                // 0x80
    int unk84;                // 0x84
    HudPrompt prompt0;        // 0x88
    HudPrompt prompt1;        // 0x98
    int unkA8;                // 0xA8
    int unkAC;                // 0xAC (draws the full screen texture first)
    float unkB0;              // 0xB0
    float unkB4;              // 0xB4 (angle, degrees)
    HudEase unkB8;            // 0xB8
    HudEase unkC0;            // 0xC0
    HudEase unkC8;            // 0xC8
    HudEase unkD0;            // 0xD0
    float unkD8;              // 0xD8 (countdown of the fade state)
    float unkDC;              // 0xDC
    int unkE0;                // 0xE0 (fade state 0..3)
};                            // size 0xE4

// The animation set the player uses (only the fields used here).
struct HudAnimSet {
    unsigned long unk00;      // 0x00 (id)
    u8 pad04[0x0C - 0x04];    // 0x04
    unsigned long unk0C;      // 0x0C (id)
    u8 pad10[0x84 - 0x10];    // 0x10
    int unk84;                // 0x84 (model index)
    u8 pad88[0x12C - 0x88];   // 0x88
    unsigned long unk12C;     // 0x12C (key of its name)
};

// HUD owner block (only the fields used here).
struct Hud {
    u8 pad0000[0x38];         // 0x0000
    int id;                   // 0x0038 (actor handle)
    u8 pad003C[0x50 - 0x3C];  // 0x003C
    u32 flags;                // 0x0050
    int unk54;                // 0x0054 (body model)
    int unk58;                // 0x0058 (weapon model)
    u8 pad005C[0x60 - 0x5C];  // 0x005C
    int unk60;                // 0x0060 (model)
    int unk64;                // 0x0064 (model)
    int unk68;                // 0x0068 (model, -1 = none)
    u8 pad006C[0x78 - 0x6C];  // 0x006C
    int unk78;                // 0x0078 (0: at the player, 1: at the actor in unk1BA0)
    u8 pad007C[0x84 - 0x7C];  // 0x007C
    HudTargetInfo* unk84;     // 0x0084
    u8 pad0088[0xD4 - 0x88];  // 0x0088
    int unkD4;                // 0x00D4 (animation)
    u8 pad00D8[0x120 - 0xD8];  // 0x00D8
    int unk120;               // 0x0120 (bone count)
    u8 pad0124[0x12C - 0x124];  // 0x0124
    int unk12C;               // 0x012C (animation)
    u8 pad0130[0x184 - 0x130];  // 0x0130
    int camera;               // 0x0184 (actor handle)
    u8 pad0188[0x248 - 0x188];  // 0x0188
    int unk248;               // 0x0248 (passed to the message printer)
    u8 pad024C[0x33C - 0x24C];  // 0x024C
    int unk33C;               // 0x033C
    u8 pad0340[0x508 - 0x340];  // 0x0340
    int unk508;               // 0x0508
    u8 pad050C[0x5E4 - 0x50C];  // 0x050C
    int unk5E4;               // 0x05E4
    u8 pad05E8[0x688 - 0x5E8];  // 0x05E8
    Vec3 unk688;              // 0x0688 (angles)
    u8 pad0694[0x7A4 - 0x694];  // 0x0694
    int unk7A4;               // 0x07A4
    u8 pad07A8[0x7B4 - 0x7A8];  // 0x07A8
    u32 unk7B4;               // 0x07B4 (state flags)
    u8 pad07B8[0x7D0 - 0x7B8];  // 0x07B8
    int unk7D0;               // 0x07D0
    u8 pad07D4[0x12B4 - 0x7D4];  // 0x07D4
    int unk12B4;              // 0x12B4 (bone index of the body model)
    u8 pad12B8[0x140C - 0x12B8];  // 0x12B8
    char* unk140C;            // 0x140C (bones of the weapon model)
    u8 pad1410[0x1418 - 0x1410];  // 0x1410
    char* unk1418;            // 0x1418 (bones of the model at 0x64)
    u8 pad141C[0x14FC - 0x141C];  // 0x141C
    float unk14FC;            // 0x14FC
    float unk1500;            // 0x1500 (health)
    u8 pad1504[0x1508 - 0x1504];  // 0x1504
    HudElem elem;             // 0x1508 (fn_80164138 passes &elem to the element functions)
    u8 pad15EC[0x1BA0 - 0x15EC];  // 0x15EC
    Hud* unk1BA0;             // 0x1BA0
    u8 pad1BA4[0x1CE4 - 0x1BA4];  // 0x1BA4
    u8 unk1CE4[4];            // 0x1CE4 (colour of the sight)
    u8 pad1CE8[0x1D68 - 0x1CE8];  // 0x1CE8
    HudTarget* unk1D68;       // 0x1D68 (actor of the host action)
    u8 pad1D6C[0x1D94 - 0x1D6C];  // 0x1D6C
    int unk1D94;              // 0x1D94
    u8 pad1D98[0x1D9C - 0x1D98];  // 0x1D98
    unsigned long unk1D9C;    // 0x1D9C (current host action id)
    u8 pad1DA0[0x1DB4 - 0x1DA0];  // 0x1DA0
    int unk1DB4;              // 0x1DB4
    int unk1DB8;              // 0x1DB8
    u8 pad1DBC[0x2620 - 0x1DBC];  // 0x1DBC
    int unk2620;              // 0x2620
    u8 pad2624[0x2680 - 0x2624];  // 0x2624
    float unk2680;            // 0x2680 (gauge, 0..1)
    u8 pad2684[0x2694 - 0x2684];  // 0x2684
    float unk2694;            // 0x2694 (struggle meter, 0..1)
    u8 pad2698[0x26C4 - 0x2698];  // 0x2698
    HudAnimSet* unk26C4;      // 0x26C4 (the player's own animation set)
    HudAnimSet* unk26C8;      // 0x26C8 (the host's animation set)
    u8 pad26CC[0x26D8 - 0x26CC];  // 0x26CC
    int unk26D8;              // 0x26D8
    u8 pad26DC[0x26E0 - 0x26DC];  // 0x26DC
    Hud* unk26E0;             // 0x26E0
    Hud* unk26E4;             // 0x26E4
    u8 pad26E8[0x2730 - 0x26E8];  // 0x26E8
    float unk2730;            // 0x2730
    float unk2734;            // 0x2734
    u8 pad2738[0x2794 - 0x2738];  // 0x2738
    Hud* unk2794;             // 0x2794
    int unk2798;              // 0x2798
    u8 pad279C[0x27A0 - 0x279C];  // 0x279C
    float unk27A0;            // 0x27A0
};

// An entry of the asset name tables resolved by SplineAssetResolve.
struct SplineNameEntry {
    const char* name;         // 0x00
    unsigned long type;       // 0x04
    int unk08;                // 0x08
    int unk0C;                // 0x0C
};

// The host and ghost actions by name.
struct HudAction {
    const char* name;         // 0x00
    int unk04;                // 0x04
    int unk08;                // 0x08
    float unk0C;              // 0x0C
    float unk10;              // 0x10
    int unk14;                // 0x14
};

// HUD texture table (.data 0x803A7B78): the third word of each row is the texture.
struct HudTexture {
    unsigned long type;       // 0x00
    int row;                  // 0x04 (variable row of type, filled by fn_8016523C)
    int tex;                  // 0x08
};
// The unit's .data (0x803A7A80-0x803A7C38). fn_80168BB8 addresses all of it from one pooled base, with a separate
// address for each object below.
HudAction lbl_803A7A80[9] = {
    { "POSSESS", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "GHOSTACTION", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "SLIP", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HIJACK", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HOSTACTION", 0, 1000, 1600.0f, 4033.0f, 1 },
    { "EXCHANGE", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "H_HIJACK", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "TALK", 0, 1000, 1120.0f, 3600.0f, 1 },
    { "SCAN", 0, 1000, 1120.0f, 3600.0f, 1 },
};
SplineNameEntry lbl_803A7B58[2] = {
    { "P:\\Fear\\Data\\HUD\\ShotArrow01.tga", 0xF2E2BEB8, 0, 0 },
    { "P:\\Fear\\Data\\HUD\\SIGHTGHOST.tga", 0xF2E2BEB8, 0, 0 },
};
HudTexture lbl_803A7B78[6] = {
    { 0x1F5A5ED3, 0, 0 }, { 0x8B267329, 0, 0 }, { 0x3BFF94C2, 0, 0 },
    { 0x20A5AA68, 0, 0 }, { 0x32819B90, 0, 0 }, { 0xDC95C315, 0, 0 },
};
Vec3 lbl_803A7BC0 = { 0.0f, 0.0f, 0.0f };                                       // centre of the HUD views
const char* lbl_803A7BCC[3] = { "Damped", "Rigid", "Compass" };                 // names of lbl_804D4ED8
const char* lbl_803A7BD8[3] = { "All", "Model only", "Fireflies only" };        // names of lbl_804D4EDC
IVec3 lbl_803A7BE4 = { 0, 0, 500 };                                             // centre of the weapon view
IVec3 lbl_803A7BF0 = { 0, 0, 500 };                                             // the same when lbl_804D4F04 is set
int lbl_803A7BFC[3] = { 0, 0, 0 };                                              // angles of the weapon view
Vec3 lbl_803A7C08[4] = { { 0.0f, 0.0f, 0.0f } };                                // only the first is used

int HasCondition(void* cond, int bit);                          // 0x800A7AC4
Actor* FollowGetTargetObj(void* cond);                          // 0x800A7A18
int PlayerInHost(Actor* a);                                     // 0x80049750
int SplineAssetResolve(SplineNameEntry* names, int a, int b);   // 0x80101FC8
extern "C" void fn_8000F60C(int id);
extern "C" void fn_8000F874(int id);
extern int lbl_804D2F90;
extern "C" void fn_8016A3D0(int index, int alpha, int anim, int view, int split);
int Fn800F8A98(unsigned long hash);                              // 0x800F8A98
extern "C" float fn_800F7920(int row, unsigned long key);
void GhostShotDrawSprite(int tex, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a, float u0, float v0, float u1,
                         float v1);
int VarFindInt(unsigned long group, unsigned long def, unsigned long name);
unsigned long AssetFind(unsigned long type, unsigned long name);
void SplineClearNameHashes(SplineNameEntry* names, int count);
void ModelFreeIds(short* ids, int count);
void AnimUnref(int anim);
void VFree(void* p);
extern "C" void fn_800390F4(int inst);
extern "C" void fn_80090D6C(int id);

extern "C" int SendMsg(int to, int msg, void* data);
int Fn800F7DEC(int a, int b, int c, int d, void* e);               // 0x800F7DEC
float OwnerValue(Owner* owner, void* target);                     // 0x800AA050
void ActorGetMatrix(Mtx34* m, const Actor* a);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
float __fabsf(float x);
int BehTarget(Beh* beh);

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches: retail does the length math with ps_rsqrte/ps_res here.
static inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// Message 0x412 (0x40 bytes): asks the target for a bone's position.
struct BonePosQuery {
    Owner* target;         // 0x00
    int bone;              // 0x04
    u8 pad08[0x34 - 0x08];
    IVec3 pos;             // 0x34
};

// Filled by Fn80161FF4 (0x60 bytes): where and how a behaviour aims.
struct AimData {
    PlaceF place;          // 0x00
    Vec3 origin;           // 0x30
    Vec3 dir;              // 0x3C
    Owner* target;         // 0x48
    float unk4C;           // 0x4C
    float spread;          // 0x50
    float unk54;           // 0x54
    int unk58;             // 0x58
    int bone;              // 0x5C
};

int ModelFindBone(int model, int name);
char* ModelAnimate(int model, char* bones, int a);
extern "C" int fn_8003A3F0(int model, int node, char* anim);
extern "C" int fn_80049940();
extern "C" int fn_800F7C64(int channel, unsigned long id);
extern "C" int fn_800FC3B8(int id);
extern "C" int rand();
extern "C" void fn_800A025C(Vec3* out, Mtx34* m, int column);
void Mtx34StoreColumn(Mtx34* m, const Vec3* v, int column);
extern int lbl_804D4EC0;   // the two aim bone ids
extern int lbl_804D4EC4;

// C stand-in for the approved FastSqrt asm block (retail: ps_rsqrte/ps_res), same condition as VecNormalize.
static inline float FastSqrtC(float x) {
    return x <= 0.0f ? 0.0f : __fres(__frsqrte(x));
}

static inline void VecCross(Vec3* dst, const Vec3* a, const Vec3* b) {
    dst->x = a->y * b->z - a->z * b->y;
    dst->y = a->z * b->x - a->x * b->z;
    dst->z = a->x * b->y - a->y * b->x;
}

// The clamp is inlined in fn_801635F4 (twice) and Fn80161FF4 (the bounds are loaded into the result register first).
static inline float ClampF(float v, float lo, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

// The repeated clamp of fn_80162EDC (twelve identical blocks in retail).
static inline int ClampU16(int value) {
    if (value < 0) {
        return 0;
    }
    return value > 0xFFFF ? 0xFFFF : value;
}

// Aims the owner's bone at the behaviour target: fills the matrix, the direction and the spread. zOffset raises
// the aim point. Returns 0 without a target or bone.
int Fn80161FF4(Owner* owner, void* data, float zOffset) {
    AimData* aim = (AimData*)data;
    TargetReply res;

    if (SendMsg(BehTarget(&owner->beh), 0x400, &res) == 0) {
        return 0;
    }
    Owner* target = res.target;
    aim->bone = ModelFindBone(owner->model, owner->boneId1);
    if (aim->bone == -1) {
        aim->bone = ModelFindBone(owner->model, owner->boneId2);
    }
    if (target != 0 && aim->bone != -1) {
        BonePosQuery query;
        Mtx34 mtx;
        Vec3 side;
        Vec3 dir;
        Vec3 up;
        int x, y, z;

        aim->target = target;
        aim->unk4C = owner->unk5C8;
        if (fn_800F7C64(owner->unk8EC, 0x20A5AA68) > 0 || fn_800FC3B8(0x12) != 0) {
            aim->unk4C *= 1.5f;
        }
        query.target = target;
        if (owner->unk5CC > rand() / 32767.0f) {
            query.bone = lbl_804D4EC0;
        } else {
            query.bone = lbl_804D4EC4;
        }
        if (query.bone != -1) {
            if (SendMsg(target->id, 0x412, &query)) {
                x = query.pos.x;
                y = query.pos.y;
                z = query.pos.z;
            }
        } else {
            x = target->place.pos.x;
            y = target->place.pos.y;
            z = target->place.pos.z;
        }
        z += (int)zOffset;
        Placement* bones = (Placement*)fn_8003A3F0(owner->model, owner->nodeF0, ModelAnimate(owner->model, 0, 0));
        ActorGetMatrix(&mtx, (Actor*)&bones[aim->bone]);
        aim->origin = ((PlaceF*)&mtx)->pos;
        aim->place.pos = ((PlaceF*)&mtx)->pos;
        dir.x = (float)(x - bones[aim->bone].pos.x);
        dir.y = (float)(y - bones[aim->bone].pos.y);
        dir.z = (float)(z - bones[aim->bone].pos.z);
        float dist = FastSqrtC(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        VecNormalizeC(&dir, &dir);
        ActorGetMatrix(&mtx, (Actor*)bones);
        fn_800A025C(&side, &mtx, 0);
        fn_800A025C(&up, &mtx, 2);
        VecCross(&up, &side, &dir);
        VecCross(&side, &dir, &up);
        Mtx34StoreColumn(&mtx, &side, 0);
        Mtx34StoreColumn(&mtx, &dir, 1);
        Mtx34StoreColumn(&mtx, &up, 2);
        aim->unk54 = 1.0f;
        switch (owner->unk26C) {
        case 0:
            aim->spread = 0.0f;
            break;
        case 1:
            aim->spread = 0.33f;
            break;
        case 2:
            aim->spread = 0.67f;
            break;
        case 3:
            aim->spread = 1.0f;
            break;
        }
        float t;
        if (owner->beh.unk26 != 0) {
            t = ClampF((dist - owner->beh.unk24) / (owner->beh.unk26 - owner->beh.unk24), 0.0f, 1.0f);
        } else {
            t = 0.0f;
        }
        aim->spread = (1.0f - aim->spread) * t + aim->spread;
        if (fn_80049940()) {
            float scale = 10.0f;
            switch (owner->unk5D0) {
            case 0:
                break;
            case 1:
                scale = 8.0f;
                break;
            case 2:
                scale = 5.0f;
                break;
            case 3:
                scale = 2.0f;
                break;
            }
            aim->spread *= scale;
            aim->unk54 = aim->spread / 10.0f;
        }
        aim->dir = dir;
        fn_800A0168((Mtx34*)aim, &mtx);
        return 1;
    }
    return 0;
}

// Sets the argument slot of a behaviour.
extern "C" int fn_801625AC(Owner* owner, Beh* beh, int value);
int fn_801625AC(Owner* owner, Beh* beh, int value) {
    if (beh == 0) {
        return 0;
    }
    beh->argC = value;
    return 1;
}

// Calls the behaviour's C hook.
extern "C" int fn_801625C8(Owner* owner, Beh* beh, int arg);
int fn_801625C8(Owner* owner, Beh* beh, int arg) {
    int r;
    if (beh == 0) {
        r = 0;
    } else if (beh->fnC != 0) {
        r = beh->fnC(owner, beh, arg);
    } else {
        r = 0;
    }
    return r;
}

// Calls the behaviour's B hook (used all over the game, the state change callback).
extern "C" int fn_80162610(Owner* owner, Beh* beh, int arg);
int fn_80162610(Owner* owner, Beh* beh, int arg) {
    int r;
    if (beh == 0) {
        r = 0;
    } else if (beh->fnB != 0) {
        r = beh->fnB(owner, beh, arg);
    } else {
        r = 0;
    }
    return r;
}

// Calls the behaviour's A hook.
extern "C" int fn_80162658(Owner* owner, Beh* beh, int arg);
int fn_80162658(Owner* owner, Beh* beh, int arg) {
    int r;
    if (beh == 0) {
        r = 0;
    } else if (beh->fnA != 0) {
        r = beh->fnA(owner, beh, arg);
    } else {
        r = 0;
    }
    return r;
}

// A behaviour type of the table at 0x803A78C0 (u_80161F40.cpp).
struct BehType {
    u32 hash;                              // 0x00
    int (*init)(Owner* owner, Beh* beh);   // 0x04
    int (*free)(Owner* owner, Beh* beh);   // 0x08
    BehFunc update;                        // 0x0C
    BehFunc msg;                           // 0x10
    BehFunc query;                         // 0x14
    const char* name;                      // 0x18
};
extern BehType gBehTypes[];
extern int gBehTypeCount;
u32 HashMix(u32 h, u32 key);  // 0x800F78AC

// Index of a behaviour type, -1 when it is not in the table (same helper as in u_80161F40.cpp).
inline int BehFind(u32 hash) {
    int i;

    for (i = 0; i < gBehTypeCount; i++) {
        if (gBehTypes[i].hash == hash) {
            return i;
        }
    }
    return -1;
}

// Detaches the behaviour: calls the free callback of its type, then clears the type and the hooks. Returns the
// callback's result.
extern "C" int fn_801626A0(Owner* owner, Beh* beh) {
    int i;
    int result;

    if (beh == 0) {
        return 0;
    }
    if (beh->type == -1) {
        return 0;
    }
    i = BehFind(HashMix(Fn800F8A98(beh->type), 0xCC330C14));
    if (i == -1) {
        return 0;
    }
    result = 0;
    if (gBehTypes[i].free != 0) {
        result = gBehTypes[i].free(owner, beh);
    }
    beh->type = -1;
    beh->fnA = 0;
    beh->fnC = 0;
    beh->fnB = 0;
    beh->argC = 0;
    beh->unk54 = 0;
    return result;
}

int BehClearHead(Beh* beh);
int BehReset(Beh* beh);
extern "C" int fn_80162EDC(Beh* beh);

// Attaches a behaviour type: looks the type up, installs its hooks, resets the slot and calls the init callback.
extern "C" int fn_801627A4(Owner* owner, Beh* beh, int type) {
    int i;

    if (beh == 0) {
        return 0;
    }
    lbl_804D4EC0 = AssetFind(0xF1754BF2, 0x0021C5E0);
    lbl_804D4EC4 = AssetFind(0xF1754BF2, 0x922BF04E);
    i = BehFind(HashMix(Fn800F8A98(type), 0xCC330C14));
    if (i == -1) {
        return 0;
    }
    beh->type = type;
    beh->fnA = gBehTypes[i].update;
    beh->fnC = gBehTypes[i].query;
    beh->fnB = gBehTypes[i].msg;
    beh->argC = 0;
    beh->unk54 = 0;
    BehClearHead(beh);
    BehReset(beh);
    fn_80162EDC(beh);
    if (gBehTypes[i].init != 0) {
        return gBehTypes[i].init(owner, beh);
    }
    return 0;
}

extern "C" int fn_80162908(Owner* owner, Beh* beh);
// Clears the behaviour type and hooks.
int fn_80162908(Owner* owner, Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    beh->type = -1;
    beh->fnA = 0;
    beh->fnC = 0;
    beh->fnB = 0;
    beh->argC = 0;
    beh->unk54 = 0;
    return 1;
}

// Tests behaviour flags.
extern "C" u32 fn_80162940(Beh* beh, u32 mask);
u32 fn_80162940(Beh* beh, u32 mask) {
    if (beh == 0) {
        return 0;
    }
    return beh->flags & mask;
}

// Sets the behaviour's sense flags: what the target is doing, and whether it is in front and in range.
void Fn8016295C(Owner* owner, Beh* beh) {
    TargetReply res;

    beh->flags = 0;
    if (HasCondition(owner->cond, 9) && HasCondition(owner->cond, 10) && HasCondition(owner->cond, 11)) {
        return;
    }
    if (Fn800F7DEC(owner->unk8EC, owner->unk8F0, 0x0020EE36, owner->id, 0) == 0x11D2C025) {
        beh->flags |= 0x1000;
    }
    if (Fn800F7DEC(owner->unk8EC, owner->unk8F0, 0xF829DB93, owner->id, 0) == 0x11D2C025) {
        beh->flags |= 0x2000;
    }
    if (beh->state == 0) {
        if ((beh->flags & 0x1000) == 0) {
            beh->flags |= 1;
        }
        if ((beh->flags & 0x2000) == 0) {
            beh->flags |= 2;
        }
    }
    if (BehTarget(beh) != -1 && SendMsg(BehTarget(beh), 0x400, &res) && res.target != 0) {
        Owner* target = res.target;
        Vec3 facing;
        Vec3 dir;
        Mtx34 mtx;

        facing.x = 0.0f;
        facing.y = 1.0f;
        facing.z = 0.0f;
        dir.x = (float)target->place.pos.x - (float)owner->place.pos.x;
        dir.y = (float)target->place.pos.y - (float)owner->place.pos.y;
        dir.z = (float)owner->place.pos.z - (float)owner->place.pos.z;  // height ignored (as retail)
        ActorGetMatrix(&mtx, (Actor*)owner);
        fn_800A0168(&mtx, &mtx);
        fn_800A0030(&facing, &mtx, &facing);
        VecNormalizeC(&facing, &facing);
        VecNormalizeC(&dir, &dir);
        if (facing.x * dir.x + facing.y * dir.y + facing.z * dir.z > 0.5f) {
            float value = OwnerValue(owner, res.target);
            if (value >= beh->range14 && value <= beh->range16) {
                beh->flags |= 4;
            }
            if (value >= beh->range18 && value <= beh->range1A) {
                beh->flags |= 8;
            }
            if (beh->flags == 0) {
                if (value < beh->range14) {
                    beh->flags |= 0x40;
                } else {
                    beh->flags |= 0x80;
                }
            }
            if (value < beh->unk1C) {
                beh->flags |= 0x400;
            } else if (value > beh->unk22) {
                beh->flags |= 0x800;
            }
        } else {
            beh->flags |= 0x100;
        }
    }
}

// Reads the tuning words of the behaviour's type row, clamped to 0..0xFFFF.
extern "C" int fn_80162EDC(Beh* beh);
int fn_80162EDC(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    beh->flags = 0;
    int row = Fn800F8A98(beh->type);
    beh->range14 = ClampU16((int)fn_800F7920(row, 0x045D6FF1));
    beh->range16 = ClampU16((int)fn_800F7920(row, 0xF409F01F));
    beh->range18 = ClampU16((int)fn_800F7920(row, 0xB2843AAA));
    beh->range1A = ClampU16((int)fn_800F7920(row, 0xF2E401D8));
    beh->unk1C = ClampU16((int)fn_800F7920(row, 0x428CB9EA));
    beh->unk1E = ClampU16((int)fn_800F7920(row, 0x96C88AE4));
    beh->unk20 = ClampU16((int)fn_800F7920(row, 0x6FA0CC92));
    beh->unk22 = ClampU16((int)fn_800F7920(row, 0x84BCADFC));
    beh->unk24 = ClampU16((int)fn_800F7920(row, 0x295F9EFF));
    beh->unk26 = ClampU16((int)fn_800F7920(row, 0x9F62D691));
    beh->unk28 = ClampU16((int)fn_800F7920(row, 0x5ED0DE6B));
    beh->unk2A = ClampU16((int)fn_800F7920(row, 0x64A89062));
    return 1;
}

// Clears the flags word; named in symbols.txt.
int BehDone(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    beh->flags = 0;
    return 1;
}

// Returns the state word.
extern "C" int fn_8016325C(Beh* beh);
int fn_8016325C(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    return beh->state;
}

// Clears the leading vector and state.
int BehClearHead(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    beh->unk00[0] = 0.0f;
    beh->unk00[1] = 0.0f;
    beh->unk00[2] = 0.0f;
    beh->unk00[3] = 0.0f;
    beh->state = 0;
    return 1;
}

// Picks up the owner's follow target as the behaviour target.
void BehUpdate(Owner* owner, Beh* beh) {
    if (beh != 0) {
        beh->targetKind = 0;
        beh->target.id = -1;
    }
    if (HasCondition(owner->cond, 9) == 0 && HasCondition(owner->cond, 10) == 0 &&
        HasCondition(owner->cond, 11) == 0) {
        Actor* t = FollowGetTargetObj(owner->cond);
        if (t != 0) {
            beh->targetKind = 2;
            beh->target.id = t->id;
        }
    }
}

// Returns the target actor id (or -1 when the target is not an actor).
int BehTarget(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    if (beh->targetKind != 2) {
        return -1;
    }
    return beh->target.id;
}

// Copies the target position out when the target is a position.
extern "C" int fn_80163378(Beh* beh, float* out);
int fn_80163378(Beh* beh, float* out) {
    if (beh == 0) {
        return 0;
    }
    if (beh->targetKind != 1) {
        return 0;
    }
    out[0] = beh->target.pos[0];
    out[1] = beh->target.pos[1];
    out[2] = beh->target.pos[2];
    return 1;
}

// Returns the target kind.
extern "C" int fn_801633BC(Beh* beh);
int fn_801633BC(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    return beh->targetKind;
}

// Clears the target.
int BehReset(Beh* beh) {
    if (beh == 0) {
        return 0;
    }
    beh->targetKind = 0;
    beh->target.id = -1;
    return 1;
}

struct HudLayout {
    int x, y, w, h;           // 0x00
    u8 r, g, b, a;            // 0x10
};
extern "C" int fn_8013E998(unsigned long key, HudLayout* out);
int PlayerHud(Actor* a);                                        // 0x80049928

// Draws a square sprite in a colour at the place of the given player's HUD (nothing for other actors).
extern "C" void fn_801633FC(u32 id, float* color, int tex) {
    HudLayout layout;
    MsgResult reply;

    if ((int)(id >> 24) != 2) {
        return;
    }
    SendMsg(id, 0x400, &reply);
    switch (PlayerHud((Actor*)reply.p)) {
    case 0:
        fn_8013E998(0x03CF4DFB, &layout);
        break;
    case 1:
        fn_8013E998(0x0584269A, &layout);
        break;
    case 2:
        fn_8013E998(0x0738FF39, &layout);
        break;
    case 3:
        fn_8013E998(0x08EDD7D8, &layout);
        break;
    }
    GhostShotDrawSprite(tex, layout.x, layout.y, layout.h, layout.h, (int)(255.0f * color[0]), (int)(255.0f * color[1]),
                        (int)(255.0f * color[2]), (int)(255.0f * color[3]), 1.0f, 1.0f, 1.0f, 1.0f);
}

// Reads the HUD word at +0x1510.
int HudGetUnk1510(Hud* hud) {
    return hud->elem.unk08;
}

// Writes the HUD word at +0x1510.
void HudSetUnk1510(Hud* hud, int value) {
    hud->elem.unk08 = value;
}

// HUD sprite slots (.bss 0x8046DFA8, 0x15 of them).
struct HudSlot {
    short id;                 // 0x00
    short pad02;              // 0x02
    int instance;             // 0x04
    void* data;               // 0x08
    int anim;                 // 0x0C
    int unk10;                // 0x10
};

// Camera of a HUD 3D view (the same layout as the map camera).
struct HudCamera {
    PlaceF place;             // 0x00
    u8 pad30[4];              // 0x30
    float unk34;              // 0x34
    u8 pad38[0x40 - 0x38];    // 0x38
    float unk40;              // 0x40
    float unk44;              // 0x44
    float unk48;              // 0x48
    int unk4C;                // 0x4C
    int unk50;                // 0x50
    int unk54;                // 0x54
    u8 pad58[0x60 - 0x58];    // 0x58
};

// The HUD's .bss (0x8046DFA8 on): the sprite slots, four views and two more views. fn_801656E4 walks the three
// arrays of the four views with separate pointers from the unit's pooled .bss base, so they are separate objects.
HudSlot lbl_8046DFA8[0x15];
HudCamera lbl_8046E14C[4];
int lbl_8046E2CC[4];
Vec3 lbl_8046E2DC[4];
HudCamera lbl_8046E30C;
int lbl_8046E36C[4];
HudCamera lbl_8046E37C;
Vec3 lbl_8046E3DC;

extern int lbl_804D4EC8;      // HUD animation
extern int lbl_804D4ECC;
extern int lbl_804D4ED4;
void Fn8008E33C(int anim, int a, float f);   // 0x8008E33C

//@@80163554
// Sets the HUD animation's time when it has one (the FearActor caller passes the float).
extern "C" void fn_80163554(Hud* hud, float t) {
    if (lbl_8046DFA8[1].anim != -1) {
        Fn8008E33C(lbl_8046DFA8[1].anim, 0, t);
    }
}
//@@end

// Shows one of two HUD prompts.
extern "C" void fn_8016359C(int on);
void fn_8016359C(int on) {
    if (on != 0) {
        fn_8016A3D0(0x12, 0xFF, -1, 0, 0);
    } else {
        fn_8016A3D0(0x11, 0xFF, -1, 0, 0);
    }
}

// Draws a HUD bar with two fills: a shadow, then each colour up to its value's share of max.
extern "C" void fn_801635F4(float value, float value2, float max, int x, int y, int w, int h, u8 r1, u8 g1, u8 b1,
                            u8 r2, u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, u8 a);
void fn_801635F4(float value, float value2, float max, int x, int y, int w, int h, u8 r1, u8 g1, u8 b1, u8 r2,
                 u8 g2, u8 b2, u8 r3, u8 g3, u8 b3, u8 a) {
    float t2 = ClampF(value2 / max, 0.0f, 1.0f);
    float t = ClampF(value / max, 0.0f, 1.0f);
    GhostShotDrawSprite(-3, x, y, w + 4, h + 4, 0, 0, 0, a, 1.0f, 1.0f, 1.0f, 1.0f);
    GhostShotDrawSprite(-3, x, y, w, h, r3, g3, b3, a, 1.0f, 1.0f, 1.0f - t2, 1.0f);
    GhostShotDrawSprite(-3, x + 2, y, w, h, 0, 0, 0, a, 1.0f, 1.0f, 1.0f, t2);
    GhostShotDrawSprite(-3, x, y, w, h, r2, g2, b2, a, 1.0f, 1.0f, 1.0f - t, t2);
    GhostShotDrawSprite(-3, x + 2, y, w, h, 0, 0, 0, a, 1.0f, 1.0f, 1.0f, t);
    GhostShotDrawSprite(-3, x, y, w, h, r1, g1, b1, a, 1.0f, 1.0f, 1.0f, t);
}

// Sets four HUD words at +0x15A0.
extern "C" void fn_80163810(Hud* hud, int a, int b, int c, int d);
void fn_80163810(Hud* hud, int a, int b, int c, int d) {
    hud->elem.prompt1.key = a;
    hud->elem.prompt1.unk4 = b;
    hud->elem.prompt1.count = c;
    hud->elem.prompt1.total = d;
}

// Sets four HUD words at +0x1590.
extern "C" void fn_80163824(Hud* hud, int a, int b, int c, int d);
void fn_80163824(Hud* hud, int a, int b, int c, int d) {
    hud->elem.prompt0.key = a;
    hud->elem.prompt0.unk4 = b;
    hud->elem.prompt0.count = c;
    hud->elem.prompt0.total = d;
}

// Resets the element's timer value.
void HudElemSetTimer(Hud* hud, HudElem* e) {
    if (hud == 0) {
        return;
    }
    if (e == 0) {
        return;
    }
    e->unk50 = 1500.0f;
}

// Switches the element's texture; -2 picks the default arrow texture.
extern "C" void fn_80163854(Hud* hud, HudElem* e, int tex);
void fn_80163854(Hud* hud, HudElem* e, int tex) {
    if (hud != 0 && e != 0) {
        if (tex == -2) {
            tex = SplineAssetResolve(lbl_803A7B58, 2, 1);
        }
        if (e->unk84 != tex) {
            if (e->unk84 != -1) {
                fn_8000F60C(e->unk84);
                e->unk84 = -1;
            }
            e->unk84 = tex;
            fn_8000F874(e->unk84);
        }
    }
}

// Sets the element's position and default scale/alpha.
void HudElemSetPos(float x, float y, float z, Hud* hud, HudElem* e) {
    if (hud == 0) {
        return;
    }
    if (e == 0) {
        return;
    }
    e->unk24 = x;
    e->unk28 = y;
    e->unk2C = z;
    e->unk30 = 0.2f;
    e->unk34 = 0.2f;
    e->unk38 = 500.0f;
}

// Sets the element's position and size from five values.
extern "C" void fn_80163918(float a, float b, float c, float d, float e, Hud* hud, HudElem* el);
void fn_80163918(float a, float b, float c, float d, float e, Hud* hud, HudElem* el) {
    if (hud == 0) {
        return;
    }
    if (el == 0) {
        return;
    }
    el->unk24 = a;
    el->unk28 = b;
    el->unk2C = c;
    el->unk30 = d;
    el->unk34 = d;
    el->unk38 = e;
}

// Sets one of the element's array slots to the default value.
void HudElemSetSlot(Hud* hud, HudElem* e, int index) {
    if (hud == 0) {
        return;
    }
    if (e == 0) {
        return;
    }
    e->unk14[index] = 1000.0f;
}

// Picks the element's base value from the HUD owner state.
void HudElemInit(Hud* hud, HudElem* e) {
    if (hud != 0 && e != 0) {
        if (lbl_804D2F90 != 0) {
            if (PlayerInHost((Actor*)hud) != 0) {
                if (hud->unk2734 > 0.0f) {
                    e->unk10 = hud->unk2730;
                } else {
                    e->unk10 = 100.0f;
                }
            } else {
                e->unk10 = hud->unk1500;
            }
        } else if (PlayerInHost((Actor*)hud) != 0 && (int)((u32)hud->unk26E4->id >> 24) != 1) {
            e->unk10 = hud->unk2730;
        } else {
            e->unk10 = hud->unk1500;
        }
        e->unk5C = e->unk10;
        e->unk58 = 0.0f;
    }
}

// Returns -1 without a block, 1 when both words are set, else 0.
int HudBlockReady(void* unused, int* block) {
    if (block == 0) {
        return -1;
    }
    u8 r = 0;
    if (block[0] != 0 && block[1] != 0) {
        r = 1;
    }
    return r;
}

// Stores a word into the block.
void HudBlockSet(void* unused, int* block, int value) {
    if (block == 0) {
        return;
    }
    block[0] = value;
}

extern "C" void fn_80111404(void);

// Loads the HUD textures and sprite slots and reads the HUD variables.
extern "C" void fn_80163A80();
void fn_80163A80() {
    lbl_804D4ED4 = 0;
    lbl_804D4ECC = 0;
    int i;
    for (i = 0; i < sizeof(lbl_803A7B78) / sizeof(lbl_803A7B78[0]); i++) {
        fn_8000F60C(lbl_803A7B78[i].tex);
    }
    fn_8000F60C(SplineAssetResolve(lbl_803A7B58, 2, 0));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x261DF8CE));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xB950C8E4));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x0375BA01));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x977D5355));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x390B6CC0));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xC495499E));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x9C6D8387));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x4D3B6664));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x190EFB6D));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x7F7D0D72));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xECDD2B1D));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xFA83F015));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x002D1A3E));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x003B31BF));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x00494940));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x5F755FD2));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x26107976));
    for (i = 0; i < 0x15; i++) {
        HudSlot* slot = &lbl_8046DFA8[i];
        if (slot->data != 0) {
            VFree(slot->data);
            slot->data = 0;
            fn_800390F4(slot->instance);
            slot->instance = -1;
        }
        fn_80090D6C(slot->anim);
        slot->anim = -1;
        ModelFreeIds(&slot->id, 1);
    }
    fn_8000F60C(VarFindInt(0x64D83F52, 0x1379C466, 0xAE54347A));
    fn_8000F60C(VarFindInt(0x64D83F52, 0x1379C466, 0x8B75A854));
    fn_8000F60C(VarFindInt(0x64D83F52, 0x26E140, 0xAE54347A));
    fn_8000F60C(VarFindInt(0x64D83F52, 0x26E140, 0x8B75A854));
    fn_8000F60C(VarFindInt(0x64D83F52, 0x272CAC, 0xAE54347A));
    fn_8000F60C(VarFindInt(0x64D83F52, 0x272CAC, 0x8B75A854));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x03C599D8, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x9428E3CF, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x04B356E6, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x25A645, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x25A71A, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x23A70B, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x809EDB8A, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0xE5428A40, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0xB862413C, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x03E481D8, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x7EC7F65C, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x7C172E97, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x251E4A, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x8629270A, 0x22CCEBFF));
    fn_8000F60C(VarFindInt(0x47EC8EBD, 0x8CA7FE7C, 0x22CCEBFF));
    SplineClearNameHashes(lbl_803A7B58, 2);
    AnimUnref(lbl_804D4EC8);
}

//@@80163FB0
// Clears six HUD words, calls fn_80111404 and resets two fields.
extern "C" void fn_80163FB0(Hud* hud) {
    if (hud != 0) {
        hud->elem.unk60[0] = 0;
        hud->elem.unk60[1] = 0;
        hud->elem.unk60[2] = 0;
        hud->elem.unk60[3] = 0;
        hud->elem.unk60[4] = 0;
        hud->elem.unk60[5] = 0;
        fn_80111404();
        hud->elem.ready[0] = 0;
        hud->elem.ready[1] = 1;
    }
}
//@@end

extern "C" int fn_802A1D04();
int ActorCount();
extern int gWideScreen;

// Starts the layout (fn_8016A3D0 index) for the number of actors, the wide screen setting and fn_800FC3B8(4).
extern "C" void fn_8016400C() {
    int kind = fn_802A1D04();
    if (kind == 1 || kind == 2 || kind == 3) {
        switch (ActorCount()) {
        case 1:
            fn_8016A3D0(0xB, 0xFF, -1, 0, 1);
            break;
        case 2:
            if (gWideScreen == 0) {
                fn_8016A3D0(0xC, 0xFF, -1, 0, 1);
            } else {
                fn_8016A3D0(0xF, 0xFF, -1, 0, 1);
            }
            break;
        case 3:
            if (gWideScreen != 0 && fn_800FC3B8(4) != 0) {
                fn_8016A3D0(0x10, 0xFF, -1, 0, 1);
            } else {
                fn_8016A3D0(0xD, 0xFF, -1, 0, 1);
            }
            break;
        case 4:
            fn_8016A3D0(0xE, 0xFF, -1, 0, 1);
            break;
        }
    }
}

// Screen rectangle and colour of a HUD element (as in u_8013CA38).
extern "C" int fn_8013EB40(unsigned long key, HudLayout* out);
extern "C" int fn_800F8AF4(int handle);
void TextBegin();
void TextSetAlign(int align);
void TextSetColor(int r, int g, int b, int a);
void TextSetFlags(int a, int b);
void TextSizeScaled(int size);
void TextDraw(const char* text, u32 len);
void DebugTextPos(int x, int y, int mode);
void DebugText(const char* format, ...);
const char* StrFindKey(u32 key, u32* len);

// The same query helper as in u_80134164.
inline void QueryGet(int* out, int target, unsigned long hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
}

extern "C" void fn_800071CC(int x, int y);
extern "C" void fn_8004320C(HudCamera* camera, Mtx34* view);
extern "C" void fn_80009324(Mtx34* view, int mode);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
extern "C" void fn_8010CF00();
extern "C" void fn_801D8A68(int a);
extern "C" void fn_8000FF7C();
extern "C" void fn_801D8FC8();
extern "C" void fn_8010F7EC();
extern "C" void fn_800097F0();

// Clears the alpha and depth behind a HUD model with a quad far away. Inline in retail: fn_80164138 and fn_8016A3D0
// have this block with the same two colour constants (0x804D7EE8, 0x804D7EEC) and different sizes, and their colour
// slots ascend (an inline's locals; docs/matching-tricks.md).
static inline void HudClearView(HudCamera* camera, float size) {
    GXColor maskColor = { 0xFF, 0xFF, 0xFF, 0x00 };
    GXColor restoreColor = { 0xFF, 0xFF, 0xFF, 0xFF };
    Mtx34 viewMtx;
    fn_8004320C(camera, &viewMtx);
    fn_80009324(&viewMtx, 0);
    GfxSetVtxDesc(5);
    GfxSetMaterial(0);
    GXSetTevKColor(GX_KCOLOR0, maskColor);
    fn_8010CF00();
    fn_801D8A68(1);
    GXSetAlphaUpdate(1);
    GXSetColorUpdate(0);
    GfxSetCullMode(GX_CULL_NONE);
    GXSetZMode(1, GX_ALWAYS, 1);
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    GXPosition3f32(-size, 65535.0f, -size);
    GXPosition3f32(-size, 65535.0f, size);
    GXPosition3f32(size, 65535.0f, size);
    GXPosition3f32(size, 65535.0f, -size);
    GXSetTevKColor(GX_KCOLOR0, restoreColor);
    GXSetAlphaUpdate(1);
    GXSetColorUpdate(1);
    fn_8000FF7C();
    fn_801D8FC8();
    fn_8010F7EC();
    fn_800097F0();
}

// Camera message 0x1C01 (0x30 bytes): `mask` selects the fields to fill (0x40: the view). As in FearActor.
struct CameraQuery {
    int unk00;                // 0x00
    u32 mask;                 // 0x04
    int unk08[8];             // 0x08
    int view;                 // 0x28
    int unk2C;                // 0x2C
};

void GhostShotDrawBeam(int tex, float t, float v0, float v1, float u0, float u1, int x, int y, int w, int h, u8 r,
                       u8 g, u8 b, u8 a);
void DrawTexQuad(int tex, float x0, float y0, float x1, float y1, u8 r, u8 g, u8 b, u8 a);
void DrawWhiteTexQuad(int tex, float x0, float y0, float x1, float y1);
void Draw2DBegin();
void Draw2DEnd();
void TextSetSize(int size);
int HandleToPlayer(int handle);
extern "C" int fn_800C64E4();
extern "C" void fn_8010FE6C(Hud* hud);
extern "C" int fn_800F7D28(int emitter, int row);
extern "C" int fn_801E65E8();
extern "C" float fn_8013E988();
extern "C" void fn_8013F8E8(int slot, float t);
extern "C" int fn_8020B97C(Hud* hud);
extern "C" void fn_80168988(int model, int alpha, char* bones, int anim);
extern "C" void fn_80165DB4(Hud* hud, HudElem* e, int view);
extern "C" void fn_80166A70(void* owner, HudElem* e);
extern "C" void fn_801677B4(Hud* hud, HudElem* e);
extern "C" void fn_80167E9C(Hud* hud);
extern "C" int fn_80168BB8(Hud* hud, HudElem* e, int arg, int view);

// Draws the HUD of a player, or of the player's host when the host is another player: the host model, the hit
// direction arrows, the ammo rows, the action icon, the sight, the release gauges and the screen tint.
extern "C" void fn_80164138(Hud* hud, int arg) {
    Hud* owner = hud;
    if (hud == 0) {
        return;
    }
    HudElem* e = &hud->elem;
    if (e == 0) {
        return;
    }
    CameraQuery query;
    query.mask = 0x40;
    SendMsg(hud->camera, 0x1C01, &query);
    int own = query.view;
    int view = fn_800C64E4();
    int inPlayer = 0;
    if (hud->unk2794 != 0 && (int)((u32)hud->unk2794->id >> 24) == 2) {
        owner = hud->unk2794;
        e = &owner->elem;
        inPlayer = 1;
    }
    if (own != view && !(e->flags & 0x20000000) && !inPlayer) {
        return;
    }
    if (e->unkAC != 0) {
        Draw2DBegin();
        DrawWhiteTexQuad(AssetFind(0xF2E2BEB8, 0xDEFD6FA5), 0.0f, 0.0f, 640.0f, 480.0f);
        Draw2DEnd();
    }
    if (!HudBlockReady(owner, e->ready) && !(e->flags & 0x20000000)) {
        return;
    }
    if (arg != 0) {
        fn_8010FE6C(owner);
    }
    if (owner->unk26E4 != 0 && (int)((u32)owner->unk26E4->id >> 24) == 1 && owner->unk26E4->unk84->unkE4 != -1) {
        HudClearView(&lbl_8046E37C, 10000.0f);
        fn_80168988(owner->unk64, 0xFF, owner->unk1418, owner->unk12C);
    }
    int tex;
    int gun;
    QueryGet(&gun, owner->id, 0xDFF3097A);
    unsigned long kind = fn_800F8AF4(gun);
    if (!(owner->unk7B4 & 0x01000000) || (kind != 0x920FC8EF && kind != 0x42732F0B)) {
        float angles[4] = { 0.0f, 0.5f, 0.75f, 0.25f };
        tex = SplineAssetResolve(lbl_803A7B58, 2, 0);
        HudLayout l;
        fn_8013EB40(0xE85604FC, &l);
        int y[4];
        int x[4];
        x[0] = l.x;
        y[0] = 240;
        x[1] = 640 - l.x;
        y[1] = 240;
        x[3] = 320;
        y[3] = 480 - l.y;
        x[2] = 320;
        y[2] = l.y;
        for (int i = 0; i < 4; i++) {
            if (e->unk14[i] > 0.0f) {
                GhostShotDrawBeam(tex, angles[i], 1.0f, 1.0f, 1.0f, 1.0f, x[i], y[i], l.w, l.h, l.r, l.g, l.b,
                                  (u8)(int)(l.a * (e->unk14[i] / 1000.0f)));
            }
        }
    }
    int emitter;
    QueryGet(&emitter, owner->id, 0x2DA8293C);
    HudLayout row;
    fn_8013EB40(0xB6791659, &row);
    for (int i = 0; i < 6; i++) {
        int count = fn_800F7D28(emitter, lbl_803A7B78[i].row);
        if (e->unk60[i] == 0 && count != 0) {
            e->unk60[i] = 1;
        } else if (e->unk60[i] != 0 && count == 0) {
            e->unk60[i] = 0;
        }
    }
    float offset = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (e->unk60[i] != 0) {
            int count = fn_800F7D28(emitter, lbl_803A7B78[i].row);
            float max = fn_800F7920(lbl_803A7B78[i].row, 0xB7EA3D94);
            GhostShotDrawSprite(lbl_803A7B78[i].tex, row.x, row.y + (int)offset, row.w, row.w, row.r, row.g, row.b,
                                (u8)(int)(row.a * (count / max)), 1.0f, 1.0f, 1.0f, 1.0f);
            offset += 1.4f * row.w;
        }
    }
    fn_801677B4(owner, e);
    if (e->unk84 != -1 && !(owner->flags & 0x20) && e->unk3C == 0 &&
        (owner->unk7D0 == 1 || !PlayerInHost((Actor*)owner)) && HudBlockReady(owner, owner->elem.ready) &&
        !fn_8020B97C(owner) && (!fn_801E65E8() || fn_802A1D04() != 0)) {
        GhostShotDrawSprite(e->unk84, 320, 240, 64, 64, owner->unk1CE4[0], owner->unk1CE4[1], owner->unk1CE4[2],
                            (u8)(int)(255.0f * fn_8013E988()), 1.0f, 1.0f, 1.0f, 1.0f);
    }
    switch (fn_802A1D04()) {
    case 1:
    case 2:
    case 3:
        if (e->unk50 > 0.0f) {
            float t = e->unk50 / 1000.0f;
            if (t > 1.0f) {
                t = 1.0f;
            }
            fn_8013F8E8(HandleToPlayer(owner->id), t);
        }
        break;
    }
    if (PlayerInHost((Actor*)owner) && owner->unk26C8->unk12C == 0xB1F00260) {
        HudLayout l;
        fn_8013EB40(0xE4456B0D, &l);
        tex = AssetFind(0xF2E2BEB8, 0x5F755FD2);
        fn_8016A3D0(0x13, 0xFF, -1, 0, 0);
        GhostShotDrawSprite(tex, l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f, 1.0f, 1.0f, owner->unk2680);
    }
    int locked = 0;
    if (owner->unk2794 != 0) {
        QueryGet(&locked, owner->unk2794->id, 0x015FE7E1);
    }
    if (owner->unk2794 != 0 && fn_802A1D04() == 0 && locked == 0) {
        HudLayout l;
        fn_8013EB40(0x1CA56C29, &l);
        tex = AssetFind(0xF2E2BEB8, 0x26107976);
        fn_8016A3D0(0x14, 0xFF, -1, 0, 0);
        GhostShotDrawSprite(tex, l.x, l.y, l.w, l.h, l.r, l.g, l.b, (int)(220.0f * owner->unk27A0) + 0x20, 1.0f, 1.0f,
                            1.0f, owner->unk27A0);
        fn_8013EB40(0x6E565A9C, &l);
        TextBegin();
        TextSetSize(10);
        DebugTextPos(l.x - l.w / 2, l.y + (l.h / 2 + 5), 2);
        TextSetColor(0xFF, 0xFF, 0, 0xFF);
        TextSetAlign(1);
        DebugText("Release:");
    }
    if (owner->flags & 0x08000000) {
        GhostShotDrawSprite(-3, 320, 412, 320, 7, 0xFF, 0, 0, (int)(220.0f * owner->unk2694) + 0x20, 1.0f, 1.0f, 1.0f,
                            owner->unk2694);
        TextBegin();
        TextSetSize(10);
        DebugTextPos(160, 420, 2);
        TextSetColor(0xFF, 0xFF, 0, 0xFF);
        TextSetAlign(1);
        DebugText("Release:");
    }
    fn_80167E9C(hud);
    if (!(e->flags & 0x40000000) && !(e->unk30 <= 0.0f)) {
        Draw2DBegin();
        DrawTexQuad(-3, 0.0f, 0.0f, 640.0f, 480.0f, 255.0f * e->unk24, 255.0f * e->unk28, 255.0f * e->unk2C,
                    255.0f * e->unk30);
        Draw2DEnd();
    }
    if (arg == 0) {
        fn_80165DB4(owner, e, owner->unk248);
    }
    fn_80168BB8(owner, e, arg, hud->unk248);
    fn_80166A70(owner, e);
}

extern "C" void fn_801113DC(Hud* hud, float dt);
extern "C" void fn_80167D04(Hud* hud, HudElem* e, float dt);
extern "C" void fn_80168488(Hud* hud, HudElem* e, float dt);
extern "C" void fn_8013FCEC(void* player);
extern "C" int fn_801E47D8();
extern "C" float fn_800A1394(float degrees);
extern "C" void fn_800913EC(int anim, Vec3* out, float time);
int HandleToPlayer(int handle);
int PlayerGunVecNonZero(void* owner);

static inline float MaxF(float a, float b) {
    return a > b ? a : b;
}

static inline float MinF(float a, float b) {
    return a < b ? a : b;
}

// Moves the eased value towards its target at 0.003 per millisecond. Inline in retail: fn_80164CB8 has this block
// four times, and reloads the target after storing the value.
static inline void HudApproach(HudEase* ease, float dt) {
    if (ease->target < ease->value) {
        ease->value -= 0.003f * dt;
        ease->value = MaxF(ease->value, ease->target);
    } else if (ease->target > ease->value) {
        ease->value += 0.003f * dt;
        ease->value = MinF(ease->value, ease->target);
    }
}

// Per-frame update of the HUD element: timers, the pulse, the eased values and the fade state.
extern "C" void fn_80164CB8(Hud* hud, HudElem* e, float dt) {
    if (hud != 0 && e != 0) {
        if (HudBlockReady(hud, e->ready)) {
            fn_801113DC(hud, dt);
            fn_80168488(hud, e, dt);
            for (int i = 0; i < 4; i++) {
                if (e->unk14[i] > 0.0f) {
                    e->unk14[i] -= dt;
                    if (e->unk14[i] < 0.0f) {
                        e->unk14[i] = 0.0f;
                    }
                }
            }
            fn_80167D04(hud, e, dt);
            switch (fn_802A1D04()) {
            case 1:
            case 2:
            case 3:
                if (hud->unk33C != 0) {
                    e->unk50 = 1500.0f;
                }
                if (e->unk50 > 0.0f) {
                    e->unk50 -= dt;
                    if (e->unk50 <= 0.0f) {
                        e->unk50 = 0.0f;
                        fn_8013FCEC((void*)HandleToPlayer(hud->id));
                    }
                }
                break;
            }
            if (e->unk30 > 0.0f && !(__fabsf(dt) < 1.1920929e-7f)) {
                e->unk30 -= e->unk34 * (dt / e->unk38);
                if (e->unk30 < 0.0f) {
                    e->unk30 = 0.0f;
                }
            }
        }
        if (hud->unk7A4 == 0xC) {
            e->unk3C = 0;
            e->unk40 = e->unk48 = 0.0f;
        }
        if (e->unkB0) {
            e->unkB4 += 0.5f * dt;
            if (e->unkB4 > 360.0f) {
                e->unkB4 -= 360.0f;
            }
            e->unkB8.value = 0.5f * fn_800A1394(e->unkB4) + 0.5f;
        } else {
            HudApproach(&e->unkB8, dt);
        }
        HudApproach(&e->unkC0, dt);
        HudApproach(&e->unkC8, dt);
        HudApproach(&e->unkD0, dt);
        switch (e->unkE0) {
        case 2:
            if (fn_801E47D8()) {
                e->unkD8 = 3000.0f;
                e->unkE0 = 3;
            } else if (PlayerGunVecNonZero(hud)) {
                e->unkD8 -= dt;
                if (e->unkD8 <= 0.0f) {
                    e->unkD8 = 3000.0f;
                    e->unkE0 = 3;
                }
            } else {
                e->unkD8 = 3000.0f;
            }
            break;
        case 3:
            e->unkDC -= 0.003f * dt;
            if (e->unkDC <= 0.0f) {
                e->unkDC = 0.0f;
                e->unkE0 = 0;
            }
            break;
        case 0:
            if (!PlayerGunVecNonZero(hud) && !fn_801E47D8()) {
                e->unkD8 -= dt;
                if (e->unkD8 <= 0.0f) {
                    e->unkD8 = 3000.0f;
                    e->unkE0 = 1;
                }
            } else {
                e->unkD8 = 3000.0f;
            }
            break;
        case 1:
            e->unkDC += 0.003f * dt;
            if (e->unkDC >= 1.0f) {
                e->unkDC = 1.0f;
                e->unkE0 = 2;
            }
            break;
        }
        if (lbl_8046DFA8[1].anim != -1) {
            Vec3 out;
            fn_800913EC(lbl_8046DFA8[1].anim, &out, dt);
        }
    }
}

extern int lbl_804D4F00;
extern "C" int fn_800F7994(int row, unsigned long key);
extern "C" void fn_80090B74(int anim, int a, int b, int c, float f);
int VarGroupObjCount(unsigned long group);
int Fn800DF3B8(unsigned long group, int index, unsigned long name);
void AnimRef(int anim);

// Acquires the HUD textures and animation and initialises the element.
extern "C" void fn_8016523C(Hud* hud, HudElem* e) {
    if (hud != 0 && e != 0) {
        int i;
        for (i = 0; i < sizeof(lbl_803A7B78) / sizeof(lbl_803A7B78[0]); i++) {
            lbl_803A7B78[i].row = Fn800F8A98(lbl_803A7B78[i].type);
            lbl_803A7B78[i].tex = fn_800F7994(lbl_803A7B78[i].row, 0x75AD09D0);
            if (fn_80049940()) {
                fn_8000F874(lbl_803A7B78[i].tex);
            }
        }
        lbl_804D4F00 = AssetFind(0xF2E2BEB8, 0x9D08A3D7);
        if (lbl_804D4F00 > -1) {
            fn_8000F874(lbl_804D4F00);
        }
        HudElemInit(hud, e);
        fn_80163854(hud, e, -1);
        hud->elem.unkAC = 0;
        fn_8000F874(SplineAssetResolve(lbl_803A7B58, 2, 0));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x76C7D6CF));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0xB950C8E4));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x0375BA01));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x977D5355));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x390B6CC0));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0xC495499E));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x9C6D8387));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x4D3B6664));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x190EFB6D));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x7F7D0D72));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0xECDD2B1D));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0xFA83F015));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x002D1A3E));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x003B31BF));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x00494940));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x5F755FD2));
        fn_8000F874(AssetFind(0xF2E2BEB8, 0x26107976));
        fn_8000F874(VarFindInt(0x64D83F52, 0x1379C466, 0xAE54347A));
        fn_8000F874(VarFindInt(0x64D83F52, 0x1379C466, 0x8B75A854));
        fn_8000F874(VarFindInt(0x64D83F52, 0x26E140, 0xAE54347A));
        fn_8000F874(VarFindInt(0x64D83F52, 0x26E140, 0x8B75A854));
        fn_8000F874(VarFindInt(0x64D83F52, 0x272CAC, 0xAE54347A));
        fn_8000F874(VarFindInt(0x64D83F52, 0x272CAC, 0x8B75A854));
        fn_8000F874(VarFindInt(0x64D83F52, 0x26BE7D, 0xAE54347A));
        fn_8000F874(VarFindInt(0x64D83F52, 0x26BE7D, 0x8B75A854));
        for (i = 0; i < VarGroupObjCount(0x47EC8EBD); i++) {
            fn_8000F874(Fn800DF3B8(0x47EC8EBD, i, 0x22CCEBFF));
        }
        AnimRef(lbl_804D4EC8);
        fn_80090B74(lbl_8046DFA8[1].anim, 0, lbl_804D4EC8, 0, 1.0f);
    }
}

extern "C" void fn_80169FF0();
extern "C" int fn_800C6AE8(void* cam, int a, int b, int c);
extern "C" void fn_8016D6A8(Vec3* v);
extern "C" void fn_8009F7A8(Mtx34* m, Vec3* dir);
extern "C" void fn_8013E990(float v);
extern "C" int fn_800391DC(int model);
extern "C" int fn_80090EA4(int a, int b);
void* VAlloc(int size);
void ModelLoadIds(short* ids, int count);
int ModelBoneCount(int model);
void ModelSetMatrix(int model, Mtx34* m, char* bones);
extern int lbl_804D4F14;
extern int lbl_804D4F18;
extern float lbl_804D2F94;    // 4500.0f
extern float lbl_804D2FA8;    // 750.0f
// One 0x1C-byte pose entry of a HUD model (only the fields cleared here).
struct HudPose {
    u8 pad00[0x10];           // 0x00
    float unk10;              // 0x10
    float unk14;              // 0x14
    float unk18;              // 0x18
};

// Creates the HUD views and models once and resets the element.
// Puts a HUD view above the centre of the views, looking down. Retail has this block, with the same stack vector,
// in both fn_801656E4 and fn_80168BB8 (where its vector lies below the locals of the caller).
static inline void HudPlaceView(int view) {
    Vec3 dir = { 0.0f, 1.0f, 0.0f };
    lbl_8046E14C[view].place.pos.x = dir.x * lbl_804D2F94 + lbl_803A7BC0.x;
    lbl_8046E14C[view].place.pos.y = dir.y * lbl_804D2F94 + lbl_803A7BC0.y;
    lbl_8046E14C[view].place.pos.z = dir.z * lbl_804D2F94 + lbl_803A7BC0.z;
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    fn_8009F7A8((Mtx34*)&lbl_8046E14C[view], &dir);
}

extern "C" void fn_801656E4(Hud* hud, HudElem* e) {
    if (lbl_804D4ED4 == 0) {
        fn_80169FF0();
        lbl_804D4ED4 = 1;
    }
    if (lbl_804D4F14 == 0) {
        lbl_804D4F18 = fn_800C6AE8(&lbl_8046E37C, 0, 0, 0);
        lbl_8046E37C.unk34 = 50.0f;
        lbl_8046E37C.unk40 = 40000.0f;
        lbl_8046E37C.unk44 = 39500.0f;
        lbl_8046E37C.unk48 = 40000.0f;
        lbl_8046E37C.unk4C = 0;
        lbl_8046E37C.unk50 = 8;
        lbl_8046E37C.unk54 = 0x10;
        fn_8016D6A8(&lbl_8046E3DC);
        Vec3 dir = { 0.0f, 1.0f, 0.0f };
        lbl_8046E37C.place.pos.x = dir.x * lbl_804D2FA8 + lbl_803A7C08[0].x;
        lbl_8046E37C.place.pos.y = dir.y * lbl_804D2FA8 + lbl_803A7C08[0].y;
        lbl_8046E37C.place.pos.z = dir.z * lbl_804D2FA8 + lbl_803A7C08[0].z;
        dir.x = -dir.x;
        dir.y = -dir.y;
        dir.z = -dir.z;
        fn_8009F7A8((Mtx34*)&lbl_8046E37C, &dir);
        lbl_804D4F14 = 1;
    }
    if (lbl_804D4ECC == 0) {
        for (int i = 0; i < 4; i++) {
            lbl_8046E2CC[i] = fn_800C6AE8(&lbl_8046E14C[i], 0, 0, i);
            lbl_8046E14C[i].unk34 = 50.0f;
            lbl_8046E14C[i].unk40 = 40000.0f;
            lbl_8046E14C[i].unk44 = 39500.0f;
            lbl_8046E14C[i].unk48 = 40000.0f;
            lbl_8046E14C[i].unk4C = 0;
            lbl_8046E14C[i].unk50 = 8;
            lbl_8046E14C[i].unk54 = 0x10;
            fn_8016D6A8(&lbl_8046E2DC[i]);
            lbl_8046E2DC[i].z = -180.0f;
            HudPlaceView(i);
        }
        lbl_804D4ECC = 1;
    }
    fn_8013E990(1.0f);
    if (hud != 0 && e != 0) {
        memset(e, 0, sizeof(HudElem));
        e->unk54 = 0.0f;
        e->unkA8 = -1;
        e->unk80 = -1;
        e->unk84 = -1;
        e->ready[0] = 0;
        e->ready[1] = 1;
        e->unkB4 = 0.0f;
        e->unkB8.target = 0.0f;
        e->unkC0.target = 0.0f;
        e->unkC8.target = 0.0f;
        e->unkD0.target = 0.0f;
        e->unkD8 = 3000.0f;
        e->unkDC = 1.0f;
        e->unkE0 = 2;
        lbl_8046DFA8[0].id = AssetFind(0x87DE5E6A, 0x7BD1371A);
        lbl_8046DFA8[1].id = AssetFind(0x87DE5E6A, 0x8F62FF62);
        lbl_8046DFA8[2].id = AssetFind(0x87DE5E6A, 0x4FEBE9AF);
        lbl_8046DFA8[3].id = AssetFind(0x87DE5E6A, 0xB5BF97FA);
        lbl_8046DFA8[4].id = AssetFind(0x87DE5E6A, 0x0B89889D);
        lbl_8046DFA8[5].id = AssetFind(0x87DE5E6A, 0xE76DBBC3);
        lbl_8046DFA8[6].id = AssetFind(0x87DE5E6A, 0x6F30FE5C);
        lbl_8046DFA8[7].id = AssetFind(0x87DE5E6A, 0xFCE33457);
        lbl_8046DFA8[8].id = AssetFind(0x87DE5E6A, 0x825D91B8);
        lbl_8046DFA8[9].id = AssetFind(0x87DE5E6A, 0xC1A8E646);
        lbl_8046DFA8[10].id = AssetFind(0x87DE5E6A, 0x8CD5F4FE);
        lbl_8046DFA8[11].id = AssetFind(0x87DE5E6A, 0xC379E1DB);
        lbl_8046DFA8[12].id = AssetFind(0x87DE5E6A, 0x880BC3FA);
        lbl_8046DFA8[13].id = AssetFind(0x87DE5E6A, 0x4C9DA619);
        lbl_8046DFA8[14].id = AssetFind(0x87DE5E6A, 0x112F8838);
        lbl_8046DFA8[15].id = AssetFind(0x87DE5E6A, 0x17119899);
        lbl_8046DFA8[16].id = AssetFind(0x87DE5E6A, 0x23AA8E1A);
        lbl_8046DFA8[17].id = AssetFind(0x87DE5E6A, 0x72076DC9);
        lbl_8046DFA8[18].id = AssetFind(0x87DE5E6A, 0xCE822DF6);
        lbl_8046DFA8[19].id = AssetFind(0x87DE5E6A, 0x67DD030A);
        lbl_8046DFA8[20].id = AssetFind(0x87DE5E6A, 0x33455638);
        for (int i = 0; i < 0x15; i++) {
            HudSlot* slot = &lbl_8046DFA8[i];
            ModelLoadIds(&slot->id, 1);
            if (slot->id != -1 && slot->data == 0) {
                slot->instance = fn_800391DC(slot->id);
                slot->data = VAlloc(ModelBoneCount(slot->instance) * sizeof(HudPose));
                Mtx34 m;
                ActorGetMatrix(&m, (Actor*)hud);
                ModelAnimate(slot->instance, (char*)slot->data, 1);
                HudPose* pose = (HudPose*)slot->data;
                pose->unk10 = 0.0f;
                pose->unk14 = 0.0f;
                pose->unk18 = 0.0f;
                ModelSetMatrix(slot->instance, &m, (char*)slot->data);
                slot->anim = -1;
            }
        }
        if (lbl_8046DFA8[1].anim == -1) {
            lbl_804D4EC8 = AssetFind(0x2FA2416F, 0x8F63004D);
            lbl_8046DFA8[1].anim = fn_80090EA4(hud->id, lbl_8046DFA8[1].id);
        }
        lbl_8046DFA8[0].unk10 = 0x67BBE256;
        lbl_8046DFA8[1].unk10 = 0x391ACA5E;
        lbl_8046DFA8[2].unk10 = 0xC2BC51B9;
        lbl_8046DFA8[3].unk10 = 0x08A0DD84;
        lbl_8046DFA8[4].unk10 = 0xE24A0FBD;
        lbl_8046DFA8[5].unk10 = 0x85871AA9;
        lbl_8046DFA8[6].unk10 = 0xA9FD91C2;
        lbl_8046DFA8[7].unk10 = 0xE3462BBD;
        lbl_8046DFA8[8].unk10 = 0x666E7680;
        lbl_8046DFA8[9].unk10 = 0x63B3EC32;
        lbl_8046DFA8[10].unk10 = 0x291835A1;
        lbl_8046DFA8[11].unk10 = 0x9802295A;
        lbl_8046DFA8[12].unk10 = 0x9802295A;
        lbl_8046DFA8[13].unk10 = 0x9802295A;
        lbl_8046DFA8[14].unk10 = 0x9802295A;
        lbl_8046DFA8[15].unk10 = 0x9802295A;
        lbl_8046DFA8[16].unk10 = 0x9802295A;
        lbl_8046DFA8[17].unk10 = 0x919BC6A7;
        lbl_8046DFA8[18].unk10 = 0xFDDA45A0;
        lbl_8046DFA8[19].unk10 = 0x6B1FB1B4;
        lbl_8046DFA8[20].unk10 = 0x5C6D1D18;
    }
}

// Clears the HUD flag at +0x15B4 (called from another unit).
extern "C" void fn_80165D9C(Hud* hud);
void fn_80165D9C(Hud* hud) {
    hud->elem.unkAC = 0;
}

// Sets the HUD flag at +0x15B4 (called from another unit).
extern "C" void fn_80165DA8(Hud* hud);
void fn_80165DA8(Hud* hud) {
    hud->elem.unkAC = 1;
}

// Lowers two HUD gauges by the given amount.
void HudGaugesSubtract(Hud* hud, float amount) {
    if (hud == 0) {
        return;
    }
    hud->elem.unk5C = hud->elem.unk5C - amount;
    hud->elem.unk10 = hud->elem.unk10 - amount;
}

void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);   // 0x800F7F5C
extern "C" int fn_800498D0(Hud* player);
extern "C" void fn_80037EC0(unsigned long handle, int texture, int set, u8 r, u8 g, u8 b, u8 a);
extern "C" void fn_80167278(Hud* hud, HudPrompt* prompt, int arg);
extern "C" void fn_80166EE0(Hud* hud, HudPrompt* prompt);

int GameEvent(int event, int arg);
struct GhostSlot;
struct GhostActor;
int GhostSlotCanPossess(GhostSlot* slot, GhostActor* actor);
const char* StrGetIndex(int index, u32* len);

// Draws the names around the sight: the player's or host's name, and the name of the current action (its panel
// fades in while there is one).
extern "C" void fn_80165DB4(Hud* hud, HudElem* e, int view) {
    if (fn_8020B97C(hud)) {
        return;
    }
    u32 len = 0;
    int shown = 0;
    int key = 0;
    int hostAction = 0;
    int fixedName = 0;
    int special = 0;
    int text = -1;
    HudLayout l;
    int inHost = PlayerInHost((Actor*)hud);
    TextBegin();
    if (hud->unk26E4 != 0 && hud->unk26C8 != 0) {
        if (hud->unk26C8->unk00 == 0xFFF5) {
            fixedName = 1;
        } else if (hud->unk26C8->unk0C == 0x2DF51005) {
            special = 1;
        } else if (hud->unk26C8->unk0C == 0x6A8F6F1F) {
            special = 1;
        }
    }
    if (inHost) {
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0x54EF8F2D), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * (3.0f * e->unkB8.value / 4.0f + 0.25f)));
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0x490256A5), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * (3.0f * e->unkB8.value / 4.0f + 0.25f)));
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0xBCD0BC0C), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * (3.0f * e->unkC0.value / 4.0f + 0.25f)));
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0xDD46C5A6), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * (3.0f * e->unkC0.value / 4.0f + 0.25f)));
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0xC25C3FA9), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * e->unkB8.value));
        fn_80037EC0(lbl_8046DFA8[6].instance, AssetFind(0xD9044CBB, 0xCA0DE508), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(180.0f * e->unkC0.value));
        fn_8016A3D0(6, 0xFF, -1, view, 0);
    }
    if (!fn_80049940()) {
        if (inHost) {
            if (hud->unk5E4 != 0) {
                if (hud->unk7B4 & 0x80000) {
                    key = 0xB2E1A293;
                } else {
                    key = hud->unk26C8->unk12C;
                }
            }
        } else {
            key = hud->unk26C4->unk12C;
        }
        if (key != 0 && key != -1) {
            if (fixedName == 1 || (hud->unk26E4 != 0 && (int)((u32)hud->unk26E4->id >> 24) == 1)) {
                if (fixedName == 1) {
                    int alpha;
                    if (inHost) {
                        fn_8013EB40(0xF3F255FB, &l);
                        alpha = l.a * e->unkDC;
                    } else {
                        fn_8013EB40(0xDFE4446A, &l);
                        alpha = l.a * e->unkDC;
                    }
                    TextSetAlign(8);
                    TextSetColor(l.r, l.g, l.b, (u8)alpha);
                    DebugTextPos(l.x, l.y, 2);
                    TextSetSize(l.h);
                    TextSetFlags(1, 0);
                    const char* name = StrFindKey(0xA9315EDB, &len);
                    TextDraw(name, len);
                } else if (special) {
                    fn_8013EB40(0xF3F255FB, &l);
                    TextSetFlags(1, 0);
                    TextSetAlign(8);
                    TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkDC));
                    DebugTextPos(l.x, l.y, 2);
                    TextSetSize(l.h);
                    const char* name = StrFindKey(key, &len);
                    TextDraw(name, len);
                } else {
                    fn_8013EB40(0x78AB7B24, &l);
                    TextSetFlags(1, 0);
                    TextSetAlign(8);
                    TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkB8.value));
                    DebugTextPos(l.x, l.y, 2);
                    TextSetSize(l.h);
                    const char* name = StrFindKey(key, &len);
                    TextDraw(name, len);
                }
                shown = 1;
            } else if (inHost) {
                fn_8013EB40(0xF3F255FB, &l);
                TextSetFlags(1, 0);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkDC));
                DebugTextPos(l.x, l.y, 2);
                TextSetSize(l.h);
                const char* name = StrFindKey(key, &len);
                TextDraw(name, len);
            } else if (hud->unk508 != 0) {
                fn_8013EB40(0xDFE4446A, &l);
                TextSetFlags(1, 0);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkDC));
                DebugTextPos(l.x, l.y, 2);
                TextSetSize(l.h);
                const char* name = StrFindKey(key, &len);
                TextDraw(name, len);
            }
        }
        if (inHost) {
            fn_8016A3D0(4, 255.0f * e->unkDC, -1, view, 0);
        } else if (hud->unk508 != 0) {
            fn_8016A3D0(3, 255.0f * e->unkDC, -1, view, 0);
        }
    }
    fn_8013EB40(0x08F12AC2, &l);
    GhostShotDrawBeam(AssetFind(0xF2E2BEB8, 0xB598594C), 0.75f, 0.5f, 1.0f, 1.0f, 1.0f, l.x, l.y, l.w, l.h, l.r, l.g,
                      l.b, (u8)(int)(l.a * 0.5f));
    if (hud->unk26E4 != 0 && hud->unk26C8 != 0 &&
        (hud->unk26C8->unk00 == 0x1091C || hud->unk26C8->unk00 == 0xA7F71344)) {
        hostAction = 1;
    }
    if ((e->unk3C != 0 || hostAction || hud->unk2620 != 0) && !fn_8020B97C(hud) && !shown) {
        if (hud->unk2620 != 0) {
            text = VarFindInt(0x47EC8EBD, hud->unk2620, 0x5182DC74);
        } else if (e->unk3C != 0x3D831565 && e->unk3C != 0xF21581DE && e->unk3C != 0) {
            text = VarFindInt(0x64D83F52, e->unk3C, 0x5182DC74);
        } else if (hostAction && e->unk3C == 0) {
            text = AssetFind(0xBAA22E62, 0x1641583B);
        } else {
            text = VarFindInt(0x47EC8EBD, GameEvent(0xC0A77187, hud->unk1DB4), 0x5182DC74);
        }
        if (text >= 0) {
            unsigned long action = e->unk3C;
            HudTarget* target = hud->unk1D68;
            if (action != 0x1379C466 && action != 0x7F044060 && action != 0xA53F7E23 && action != 0x57C8DC37) {
                e->unkB8.target = 1.0f;
            } else if (target != 0 && GhostSlotCanPossess((GhostSlot*)&hud->unk26E0, (GhostActor*)target)) {
                e->unkB8.target = 1.0f;
            } else {
                e->unkB8.target = 0.0f;
            }
        } else {
            e->unkB8.target = 0.0f;
        }
    } else if (shown) {
        e->unkB8.target = 1.0f;
    } else {
        e->unkB8.target = 0.0f;
    }
    if (inHost) {
        if (text >= 0) {
            fn_8013EB40(0x78AB7B24, &l);
            TextSetFlags(1, 0);
            TextSetAlign(8);
            DebugTextPos(l.x, l.y, 2);
            TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkB8.value));
            TextSetSize(l.h);
            const char* name = StrGetIndex(text, &len);
            TextDraw(name, len);
        }
    } else {
        fn_80037EC0(lbl_8046DFA8[2].instance, AssetFind(0xD9044CBB, 0xE855A40A), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(255.0f * e->unkB8.value));
        fn_80037EC0(lbl_8046DFA8[2].instance, AssetFind(0xD9044CBB, 0x15473FD1), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(255.0f * e->unkB8.value));
        fn_80037EC0(lbl_8046DFA8[2].instance, AssetFind(0xD9044CBB, 0x77117CF0), 1, 0xFF, 0xFF, 0xFF,
                    (u8)(int)(255.0f * (e->unkB8.value / 2.0f + 0.5f)));
        fn_8016A3D0(2, 0xFF, -1, view, 0);
        if (text >= 0) {
            fn_8013EB40(0xB6EFF582, &l);
            TextSetFlags(1, 0);
            TextSetAlign(8);
            DebugTextPos(l.x, l.y, 2);
            TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkB8.value));
            TextSetSize(l.h);
            const char* name = StrGetIndex(text, &len);
            TextDraw(name, len);
        }
    }
    if (inHost) {
        if (hud->unk26D8 != 0) {
            e->unkC0.target = 1.0f;
        } else {
            e->unkC0.target = 0.0f;
        }
        fn_8013EB40(0xB8A4CE21, &l);
        TextSetFlags(1, 0);
        TextSetAlign(8);
        TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * e->unkC0.value));
        DebugTextPos(l.x, l.y, 2);
        TextSetSize(l.h);
        const char* name = StrFindKey(0x7D8CEF7B, &len);
        TextDraw(name, len);
    }
}

// Per-frame update of the element's host view: asks the player for two values, updates the four host indicators of
// the model in slot 5 and draws the two prompts.
extern "C" void fn_80166A70(void* owner, HudElem* e) {
    Hud* hud = (Hud*)owner;
    if (hud != 0 && e != 0) {
        int a;
        int b;
        QueryGet(&a, hud->id, 0x2DA8293C);
        QueryGet(&b, hud->id, 0xDFF3097A);
        if (e->unk80 != b || b == -1) {
            e->unk80 = b;
            e->unk84 = -1;
        }
        Fn800F7F5C(a, b, 0x0B59E861, fn_800498D0(hud), e, hud->unk14FC);
        if (e->unk84 == -2) {
            e->unk84 = SplineAssetResolve(lbl_803A7B58, 2, 1);
        }
        if (PlayerInHost((Actor*)hud)) {
            if (!fn_80049940()) {
                if (e->prompt0.key != 0) {
                    e->unkC8.target = 1.0f;
                } else {
                    e->unkC8.target = 0.0f;
                }
                if (e->prompt1.key != 0) {
                    e->unkD0.target = 1.0f;
                } else {
                    e->unkD0.target = 0.0f;
                }
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x3AE389FC), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkC8.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x218DB5B6), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkC8.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x9EC927D5), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkC8.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x45283AF8), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkC8.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x45FB01DD), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkD0.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0x82B565F0), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkD0.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0xB27489F5), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkD0.value));
                fn_80037EC0(lbl_8046DFA8[5].instance, AssetFind(0xD9044CBB, 0xB27489F6), 1, 0xFF, 0xFF, 0xFF,
                            (u8)(int)(180.0f * e->unkD0.value));
                fn_8016A3D0(5, 255.0f * hud->elem.unkDC, -1, hud->unk248, 0);
            }
            fn_80167278(hud, &e->prompt0, hud->unk248);
            fn_80166EE0(hud, &e->prompt1);
        }
    }
}

// Draws the second prompt (the possession gauge or a plain text) and consumes it.
extern "C" void fn_80166EE0(Hud* hud, HudPrompt* prompt) {
    if (prompt->key != 0) {
        u32 len = 0;
        int plain = 0;
        if (prompt->key == 0xBA915556) {
            plain = 1;
        }
        TextBegin();
        int split = fn_80049940();
        if (plain || (prompt->count >= 0 && prompt->total >= 0)) {
            HudLayout l;
            if (!plain) {
                float ratio = (float)prompt->count / (float)prompt->total;
                int r, g, b;
                if (ratio >= 0.5f) {
                    r = 0x4C;
                    g = 0x5E;
                    b = 0x47;
                } else if (ratio >= 0.2f) {
                    r = 0x47;
                    g = 0x6A;
                    b = 0x6A;
                } else {
                    r = 0x6A;
                    g = 0x5D;
                    b = 0x6F;
                }
                if (!split) {
                    fn_8013EB40(0xE5C0DCB9, &l);
                    GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x390B6CC0), l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a,
                                        1.0f, 1.0f, 1.0f, 1.0f);
                    fn_8013EB40(0xD6DB69A2, &l);
                    GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f, 1.0f, 1.0f, ratio);
                }
                if (!split) {
                    fn_8013EB40(0x60B82EB3, &l);
                } else {
                    fn_8013EB40(0x9B5C7B46, &l);
                }
                if (!split) {
                    GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, r, g, b, l.a, 1.0f, 1.0f, 1.0f, ratio);
                } else {
                    GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, r, g, b, l.a, 1.0f, 1.0f, ratio, 1.0f);
                }
            }
            if (!split) {
                fn_8013EB40(0xE06C37A6, &l);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * hud->elem.unkDC));
                TextSizeScaled(l.h);
                DebugTextPos(l.x, l.y, 2);
                TextSetFlags(1, 0);
                const char* text = StrFindKey(prompt->key, &len);
                TextDraw(text, len);
            }
            if (prompt->unk4 >= 0 && !split) {
                fn_8013EB40(0xE06F0248, &l);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, l.a);
                TextSizeScaled(l.h);
                DebugTextPos(l.x, l.y, 1);
                DebugText("%d", prompt->count);
            }
        }
    }
    prompt->key = 0;
}

// Draws the first prompt: a gauge with its text and count, or an icon and text when there is no count.
extern "C" void fn_80167278(Hud* hud, HudPrompt* prompt, int arg) {
    if (prompt->key != 0) {
        u32 len = 0;
        TextBegin();
        int split = fn_80049940();
        HudLayout l;
        if (prompt->count >= 0 && prompt->total >= 0) {
            float ratio = (float)prompt->count / (float)prompt->total;
            int r, g, b;
            if (ratio >= 0.5f) {
                r = 0x4C;
                g = 0x5E;
                b = 0x47;
            } else if (ratio >= 0.2f) {
                r = 0x47;
                g = 0x6A;
                b = 0x6A;
            } else {
                r = 0x6A;
                g = 0x5D;
                b = 0x6F;
            }
            if (!split) {
                fn_8013EB40(0x6B3B5C82, &l);
                GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x390B6CC0), l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f,
                                    1.0f, 1.0f, 1.0f);
                fn_8013EB40(0xB0E2F9, &l);
                GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f, 1.0f, 1.0f, ratio);
            }
            if (!split) {
                fn_8013EB40(0x0BF5EB8A, &l);
            } else {
                fn_8013EB40(0xFE38804F, &l);
            }
            if (!split) {
                GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, r, g, b, l.a, 1.0f, 1.0f, 1.0f, ratio);
            } else {
                GhostShotDrawSprite(-3, l.x, l.y, l.w, l.h, r, g, b, l.a, 1.0f, 1.0f, ratio, 1.0f);
            }
            if (prompt->unk4 >= 0) {
                int kind;
                QueryGet(&kind, hud->id, 0xDFF3097A);
                // Neither asset id is used afterwards in retail.
                if (fn_800F8AF4(kind) == 0x13DC9) {
                    AssetFind(0xF2E2BEB8, 0xFFE583FD);
                } else {
                    AssetFind(0xF2E2BEB8, 0xA3A10C00);
                }
            }
            if (!split) {
                fn_8013EB40(0x10D13E3D, &l);
                TextSetFlags(1, 0);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, (u8)(int)(l.a * hud->elem.unkDC));
                TextSizeScaled(l.h);
                DebugTextPos(l.x, l.y, 2);
                TextSetFlags(1, 0);
                const char* text = StrFindKey(prompt->key, &len);
                TextDraw(text, len);
            }
            if (prompt->unk4 >= 0 && !split && prompt->total != 1) {
                fn_8013EB40(0x10D408DF, &l);
                TextSetAlign(8);
                TextSetColor(l.r, l.g, l.b, l.a);
                TextSizeScaled(l.h);
                DebugTextPos(l.x, l.y, 1);
                DebugText("%2d", prompt->count);
            }
        } else {
            fn_8013EB40(0x08AF82A3, &l);
            GhostShotDrawSprite(lbl_804D4F00, l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f, 0.69f, 0.27f, 1.0f);
            fn_8013EB40(0xB920F596, &l);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0xEEAE3D6D), l.x, l.y, l.w, l.h, l.r, l.g, l.b, l.a, 1.0f,
                                0.5f, 1.0f, 0.5f);
            fn_8013EB40(0x0DDA3F1D, &l);
            TextSetAlign(8);
            TextSetColor(l.r, l.g, l.b, l.a);
            TextSizeScaled(l.h);
            DebugTextPos(l.x, l.y, 2);
            TextSetFlags(1, 0);
            const char* text = StrFindKey(prompt->key, &len);
            TextDraw(text, len);
        }
    }
    prompt->key = 0;
}

extern "C" int fn_800E7A64(Hud* hud, unsigned long action);
extern "C" int fn_800E7C44(Hud* hud, unsigned long action);
extern "C" int fn_8020B97C(Hud* hud);
extern "C" int fn_802837C4(int id);

// Draws the host action icon: the previous one shrinking and the current one growing (and pulsing).
extern "C" void fn_801677B4(Hud* hud, HudElem* e) {
    HudLayout l;
    fn_8013EB40(0x35785AD4, &l);
    if (e->unk3C == 0x1379C466) {
        HudTarget* t = hud->unk1D68;
        if (t != 0 && (int)(t->id >> 24) == 1 && fn_802837C4(t->unk84->unk00) == 0) {
            e->unk3C = 0x26BE7D;
        }
    }
    if (e->unk44 != 0) {
        int max = fn_800E7A64(hud, e->unk44);
        int have = fn_800E7C44(hud, e->unk44);
        if (max != 0) {
            float frac = (float)have / (float)max;
            float time = 300.0f;
            if (!(__fabsf(time) < 1.1920929e-7f)) {
                float scale = ClampF(e->unk48 / time, 0.0f, 1.0f);
                if (e->unk44 != 0x3D831565 && e->unk44 != 0xF21581DE) {
                    int tex = VarFindInt(0x64D83F52, e->unk44, 0xAE54347A);
                    int size = l.w * scale;
                    GhostShotDrawSprite(tex, l.x, l.y, size, size, 0xFF, 0xFF, 0xFF, l.a, 1.0f, 1.0f, 1.0f, 1.0f);
                }
                int tex;
                if (e->unk44 != 0x3D831565 && e->unk44 != 0xF21581DE) {
                    tex = VarFindInt(0x64D83F52, e->unk44, 0x8B75A854);
                } else {
                    tex = VarFindInt(0x47EC8EBD, GameEvent(0xC0A77187, hud->unk1DB8), 0x22CCEBFF);
                }
                if (tex != -1 && 0.0f != frac) {
                    int size = l.w * scale;
                    GhostShotDrawSprite(tex, l.x, l.y, size, size, 0xFF, 0xFF, 0xFF, l.a, 1.0f, 1.0f, 1.0f, 1.0f);
                }
            }
        }
    }
    if (e->unk3C != 0 && !fn_8020B97C(hud)) {
        int max = fn_800E7A64(hud, e->unk3C);
        int have = fn_800E7C44(hud, e->unk3C);
        if (max != 0) {
            float frac = (float)have / (float)max;
            float time = 300.0f;
            if (!(__fabsf(time) < 1.1920929e-7f)) {
                float scale = ClampF(e->unk40 / time, 0.0f, 1.0f);
                if (hud->unk1D9C == 0x1379C466 || hud->unk1D9C == 0xA53F7E23 || hud->unk1D9C == 0x7F044060) {
                    if (e->unk4C < 250.0f) {
                        scale += 0.5f * (e->unk4C / 500.0f);
                    } else {
                        scale += 0.5f * (1.0f - e->unk4C / 500.0f);
                    }
                    scale -= 0.15f;
                }
                if (e->unk3C != 0x3D831565 && e->unk3C != 0xF21581DE) {
                    int tex = VarFindInt(0x64D83F52, e->unk3C, 0xAE54347A);
                    int size = l.w * (1.0f - scale);
                    GhostShotDrawSprite(tex, l.x, l.y, size, size, 0xFF, 0xFF, 0xFF, l.a, 1.0f, 1.0f, 1.0f, 1.0f);
                }
                int tex;
                if (e->unk3C != 0x3D831565 && e->unk3C != 0xF21581DE) {
                    tex = VarFindInt(0x64D83F52, e->unk3C, 0x8B75A854);
                } else {
                    tex = VarFindInt(0x47EC8EBD, GameEvent(0xC0A77187, hud->unk1DB4), 0x22CCEBFF);
                }
                if (tex != -1 && 0.0f != frac) {
                    int size = l.w * (1.0f - scale);
                    GhostShotDrawSprite(tex, l.x, l.y, size, size, 0xFF, 0xFF, 0xFF, l.a, 1.0f, 1.0f, 1.0f, 1.0f);
                }
            }
        }
    }
}

void* FxFind(const char* name);
extern "C" int FxStart(void* fx, int a, int b);

// Tracks the host action icon: restarts its timers and plays a sound when the action changes.
extern "C" void fn_80167D04(Hud* hud, HudElem* e, float dt) {
    unsigned long action = 0;
    if (hud->unk1D94 != 0) {
        action = hud->unk1D9C;
    }
    if (e->unk3C == action) {
        if (e->unk40 > 0.0f) {
            e->unk40 -= dt;
            if (e->unk40 <= 0.0f) {
                e->unk40 = 0.0f;
                e->unk44 = 0;
            }
            e->unk4C = 0.0f;
        } else {
            e->unk4C -= dt;
            if (e->unk4C <= 0.0f) {
                e->unk4C += 500.0f;
            }
        }
        if (e->unk48 > 0.0f) {
            e->unk48 -= dt;
            if (e->unk48 <= 0.0f) {
                e->unk48 = 0.0f;
                e->unk44 = 0;
            }
        }
    } else {
        if (action != 0 && action != 0x1379C466 && action != 0xA53F7E23 && action != 0x7F044060) {
            if (PlayerInHost((Actor*)hud)) {
                FxStart(FxFind("host_action"), 0, 0);
            } else {
                FxStart(FxFind("host_action"), 0, 0);
            }
        }
        if (e->unk40 > 0.0f) {
            e->unk48 = e->unk40;
        } else {
            e->unk48 = 300.0f;
        }
        e->unk40 = 300.0f;
        e->unk44 = e->unk3C;
        e->unk3C = action;
    }
}

void DrawTexQuadUV(int tex, u8 r, u8 g, u8 b, u8 a, float x0, float y0, float x1, float y1, float s0, float t0,
                   float s1, float t1);
void Draw2DBegin();
void Draw2DEnd();
extern float gAspectScale;

// The query helper that also reports delivery, as in NoBot.
inline int QuerySend(int* out, int target, unsigned long hash) {
    QueryMsg m;
    int sent;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    sent = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return sent;
}

// Draws the sliding frame around the screen while a possessed or aimed-at host is shown.
extern "C" void fn_80167E9C(Hud* hud) {
    float inner[4] = { 100.0f, 100.0f, 380.0f, 380.0f };
    float outerX[4] = { 0.0f, 640.0f, 640.0f, 0.0f };
    float outerY[4] = { 0.0f, 0.0f, 480.0f, 480.0f };
    int show = 0;
    float t = 1.0f;

    hud->elem.unkB0 = 0.0f;
    if (hud->unk26E0 != 0 || hud->unk26E4 != 0) {
        if (hud->unk2794 != 0) {
            int locked;
            if (QuerySend(&locked, hud->unk2794->id, 0x015FE7E1) && locked != 0) {
                return;
            }
        }
        if (hud->unk2794 != 0 && (int)((u32)hud->unk2794->id >> 24) == 0x13) {
            show = 1;
            t = 1.0f - hud->unk27A0;
        } else if (hud->unk2794 != 0 && (int)((u32)hud->unk2794->id >> 24) == 2) {
            show = 1;
            t = 1.0f - hud->unk27A0;
        } else if (hud->unk26E0 != 0 && hud->unk26E4 != 0 && hud->unk2798 == -1) {
            int kind = (u32)hud->unk26E4->id >> 24;
            if (kind == 2) {
                show = 1;
                t = 1.0f - hud->unk26E4->unk27A0;
            } else if (kind == 0x13 && fn_802A1D04() == 3) {
                QueryMsg m;
                m.hash = 0xFCA3F0E8;
                SendMsg(hud->unk26E4->id, 0x41E, &m);
                show = 1;
                t = 1.0f - *(float*)&m.result;
            }
        }
        if (show) {
            float side = 133.0f / gAspectScale;
            float innerX[4] = { side, 640.0f - side, 640.0f - side, side };
            int alpha = 255.0f * t;
            float x[4];
            float y[4];
            for (int i = 0; i < 4; i++) {
                x[i] = t * (innerX[i] - outerX[i]) + outerX[i];
                y[i] = t * (inner[i] - outerY[i]) + outerY[i];
            }
            int tex0 = AssetFind(0xF2E2BEB8, 0x002D1A3E);
            int tex1 = AssetFind(0xF2E2BEB8, 0x003B31BF);
            int tex2 = AssetFind(0xF2E2BEB8, 0x00494940);
            int tex3 = AssetFind(0xF2E2BEB8, 0xECDD2B1D);
            int tex4 = AssetFind(0xF2E2BEB8, 0xFA83F015);
            Draw2DBegin();
            DrawTexQuadUV(tex1, 0xFF, 0xFF, 0xFF, alpha, 0.0f, y[0], x[0], 0.0f, 0.01f, 0.99f, 0.99f, 0.01f);
            DrawTexQuadUV(tex2, 0xFF, 0xFF, 0xFF, alpha, x[1], y[1], 640.0f, 0.0f, 0.01f, 0.99f, 0.99f, 0.01f);
            DrawTexQuadUV(tex0, 0xFF, 0xFF, 0xFF, alpha, x[2], 480.0f, 640.0f, y[2], 0.99f, 0.99f, 0.01f, 0.01f);
            DrawTexQuadUV(tex0, 0xFF, 0xFF, 0xFF, alpha, 0.0f, 480.0f, x[3], y[3], 0.01f, 0.99f, 0.99f, 0.01f);
            DrawTexQuadUV(tex4, 0xFF, 0xFF, 0xFF, alpha, x[0], y[0], x[1], 0.0f, 0.01f, 0.01f, 5.99f, 0.99f);
            DrawTexQuadUV(tex3, 0xFF, 0xFF, 0xFF, alpha, x[2], y[2], 640.0f, y[1], 0.99f, 3.99f, 0.01f, 0.01f);
            DrawTexQuadUV(tex4, 0xFF, 0xFF, 0xFF, alpha, x[3], 480.0f, x[2], y[2], 0.01f, 0.99f, 5.99f, 0.01f);
            DrawTexQuadUV(tex3, 0xFF, 0xFF, 0xFF, alpha, 0.0f, y[3], x[0], y[0], 0.01f, 3.99f, 0.99f, 0.01f);
            Draw2DEnd();
            hud->elem.unkB0 = 1.0f;
        }
    }
}

extern const float lbl_80342860[];   // health limit per type: 4080, 5440, 6800, 8160, 9520
extern int lbl_804D2FA0;             // non-zero: the bar moves over a fixed time
extern int lbl_804D2FA4;             // that time (1000 ms)
int HudMsgDispatch(void* owner, int msg, void* data, int arg);
float MusicProgress();

// Asks the game for the health limit of the player's host. Inline in retail: fn_80168488 has this block and the
// music fallback several times.
static inline float HudQueryLimit(Hud* hud) {
    QueryMsg m;
    *(int*)&m.result = hud->id;
    m.hash = 0x0E4043D9;
    HudMsgDispatch(0, 0x41E, &m, 0);
    return lbl_80342860[*(int*)&m.result];
}

static inline float HudMusicLimit() {
    return 6800.0f * (1.0003f * MusicProgress());
}

static inline float HudHostLimit(Hud* hud) {
    if (fn_802A1D04() == 3) {
        if (hud->unk2798 != -1) {
            return HudQueryLimit(hud);
        }
        return HudMusicLimit();
    }
    if (fn_802A1D04() != 0) {
        return HudQueryLimit(hud);
    }
    return HudMusicLimit();
}

// Moves the element's health bar towards the player's (or host's) health and times low health.
extern "C" void fn_80168488(Hud* hud, HudElem* e, float dt) {
    float max;
    float health;
    if (lbl_804D2F90 != 0) {
        if (PlayerInHost((Actor*)hud)) {
            if (hud->unk2734 > 0.0f) {
                max = hud->unk2734;
                health = hud->unk2730;
            } else {
                max = 100.0f;
                health = max;
            }
        } else {
            max = HudHostLimit(hud);
            health = hud->unk1500;
            if (health > max) {
                health = max;
                hud->unk1500 = max;
            }
        }
    } else if (PlayerInHost((Actor*)hud) && (int)((u32)hud->unk26E4->id >> 24) != 1) {
        max = hud->unk2734;
        health = hud->unk2730;
    } else {
        max = HudHostLimit(hud);
        health = hud->unk1500;
    }
    if (lbl_804D2FA4 != 0) {
        if (lbl_804D2FA0 != 0) {
            if (e->unk5C != health) {
                e->unk58 += dt;
                float t = e->unk58 / (float)lbl_804D2FA4;
                t = t < 1.0f ? t : 1.0f;
                if (1.0f == t) {
                    e->unk5C = health;
                    e->unk58 = 0.0f;
                    e->unk10 = health;
                } else {
                    e->unk10 = e->unk5C - t * (e->unk5C - health);
                }
            }
        } else {
            float dist;
            float d = health - e->unk10;
            if (0.0f != d) {
                dist = __fabsf(d);
                float rate = max / (float)lbl_804D2FA4;
                int step = (int)(rate * dt);
                if ((float)step > dist) {
                    step = (int)dist;
                }
                if (0.0f == dist) {
                    return;
                }
                step *= (int)(d / dist);
                e->unk10 += (float)step;
            }
        }
        if (PlayerInHost((Actor*)hud)) {
            if (e->unk10 / max <= 0.3f) {
                hud->elem.unk54 += dt;
            } else {
                hud->elem.unk54 = 0.0f;
            }
        }
    }
}

extern int lbl_804D4EF8;
extern int lbl_804D4EFC;
extern float lbl_804D4EE0;

// One light of a model draw, and the light set (the blocks of u_8003CC90, as in FearActor).
struct ModelLight {
    int type;                 // 0x00
    float range;              // 0x04
    float angle;              // 0x08
    int applyAlpha;           // 0x0C
    float color[4];           // 0x10
    Vec3 origin;              // 0x20
    Vec3 dir;                 // 0x2C
    int unk38;                // 0x38
};
struct ModelLights {
    int applyAmbient;         // 0x000
    u8 ambient[4];            // 0x004
    int count;                // 0x008
    int applySpecular;        // 0x00C
    u8 specular[4];           // 0x010
    Vec3 specDir;             // 0x014
    ModelLight light[8];      // 0x020
};                            // size 0x200

// The message of a player draw (as in FearActor; the drawing functions below only use its lights).
struct ModelDrawMsg {
    Hud* player;              // 0x00
    int unk04[3];             // 0x04
    ModelLights lights;       // 0x10
};                            // size 0x210

// Message 0x402 (0x40 bytes): where an object is (as in u_800E48A0).
struct PlaceQuery {
    int unk00;                // 0x00
    short unk04;              // 0x04
    short unk06;              // 0x06
    int unk08[2];             // 0x08
    Placement place;          // 0x10
};

void MtxSetEuler(Mtx34* m, const Vec3* angles);
void AnimApply(int anim, char* bones, int pose, int count);
void DeferFlush3();
extern "C" Mtx34* fn_8003A1F0(int model, char* bones, char* pose);
extern "C" void fn_8003F15C(int model, Mtx34* mtx, int count, ModelLights* lights, int flag, float alpha);
extern "C" void fn_800C6834(int camera);
extern "C" void fn_800C5E9C(int a);
extern "C" void fn_800C6664(int camera);
extern "C" void fn_80009E10();
extern "C" void fn_80008F64();
extern int lbl_804D4F1C;     // bone count of the model last drawn

// The fixed light setup of the HUD model views. Inline in retail: fn_80168988 and fn_8016A3D0 have the same block.
static inline void HudLightsInit(ModelLights* lights, const Vec3* dir) {
    lights->applyAmbient = 1;
    lights->ambient[0] = 0x20;
    lights->ambient[1] = 0x20;
    lights->ambient[2] = 0x20;
    lights->ambient[3] = 0xFF;
    lights->applySpecular = 1;
    lights->specular[0] = 0xFF;
    lights->specular[1] = 0xFF;
    lights->specular[2] = 0xFF;
    lights->specular[3] = 0xFF;
    lights->count = 1;
    lights->light[0].type = 0;
    lights->light[0].applyAlpha = 0;
    lights->light[0].color[0] = 1.0f;
    lights->light[0].color[1] = 1.0f;
    lights->light[0].color[2] = 1.0f;
    lights->light[0].color[3] = 1.0f;
    lights->light[0].unk38 = -0x20;
    lights->specDir.x = lights->light[0].dir.x = dir->x;
    lights->specDir.y = lights->light[0].dir.y = dir->y;
    lights->specDir.z = lights->light[0].dir.z = dir->z;
    lights->light[0].origin.x = 0.0f;
    lights->light[0].origin.y = 0.0f;
    lights->light[0].origin.z = 0.0f;
    lights->light[0].range = 16384.0f;
}

// Animates a HUD model and draws it in the HUD's own view.
extern "C" void fn_80168988(int model, int alpha, char* bones, int anim) {
    Vec3 dir = { 0.1f, -0.5f, -0.4f };
    char* pose;

    lbl_804D4F1C = ModelBoneCount(model);
    if (lbl_804D4F1C > -1) {
        Mtx34 m;
        MtxSetEuler(&m, &lbl_8046E3DC);
        ((PlaceF*)&m)->pos.x = 0.0f;
        ((PlaceF*)&m)->pos.y = 0.0f;
        ((PlaceF*)&m)->pos.z = 0.0f;
        pose = ModelAnimate(model, bones, 1);
        AnimApply(anim, bones, (int)pose, ModelBoneCount(model));
        ModelSetMatrix(model, &m, bones);
        pose = (char*)fn_8003A1F0(model, bones, pose);
    } else {
        pose = 0;
    }
    if (pose != 0) {
        ModelDrawMsg msg;
        HudLightsInit(&msg.lights, &dir);
        fn_800C6834(lbl_804D4F18);
        fn_800C5E9C(0);
        fn_8003F15C(model, (Mtx34*)pose, lbl_804D4F1C, &msg.lights, 0, alpha / 255.0f);
        DeferFlush3();
        fn_80009E10();
        fn_80008F64();
        fn_800C6664(lbl_804D4F18);
    }
}

//@@80168B70
// Stores the values into the globals and the table at 0x803A7BFC.
extern "C" void fn_80168B70(int a, int b, int c, int d, int e, int f) {
    lbl_804D4EF8 = a;
    lbl_804D4EFC = b;
    lbl_804D4EE0 = c;
    lbl_803A7BFC[2] = d;
    lbl_803A7BFC[0] = e;
    lbl_803A7BFC[1] = f;
}
//@@end

extern int lbl_804D4F04;            // non-zero: the weapon view is centred on a bone and pulses
extern "C" void fn_8016A158(Vec3* rotation, HudElem* e);
extern int lbl_804D2F98;             // non-zero: the weapon view is drawn
extern int lbl_804D4EDC;             // what the weapon view draws: 0 all, 1 model only, 2 fireflies only
extern int lbl_804D4EE8;             // alpha of the weapon view (0..255)
extern int lbl_804D4EEC;             // ambient alpha of the weapon view
extern int lbl_804D4EF0;             // screen offset of the weapon view outside a host
extern int lbl_804D4EF4;
extern int lbl_804D4F08;             // phase of the green and blue pulse
void ActorAim(int* out, const Actor* actor, int row);
void ModelNodeSetup(int model, int node, int value, int children);
extern "C" void fn_8006228C(Hud* player, int model, int count, PlaceF* bones, ModelDrawMsg* msg, int kind, float alpha);
extern "C" PlaceF* fn_800644B4(Hud* player, int which, int model, int alt);
extern "C" int fn_80064608(Hud* player, int level);
extern "C" int fn_800388A4(int model, int node);
extern "C" int fn_800390D8(int model, int index);
extern "C" void fn_8009FC6C(Mtx34* dst, Mtx34* a, Mtx34* b);
extern "C" void fn_800A0094(Vec3* out, const Vec3* v);
extern "C" void fn_800A0100(const Mtx34* m);

// Draws the health gauge, and (when `arg` is 0) the weapon of the player or its host in its own small view.
extern "C" int fn_80168BB8(Hud* hud, HudElem* e, int arg, int view) {
    float shown;
    float health;
    int inHost = PlayerInHost((Actor*)hud);
    if (lbl_804D2F90 != 0) {
        if (inHost) {
            if (hud->unk2734 > 0.0f) {
                shown = e->unk10 / hud->unk2734;
                health = hud->unk2730 / hud->unk2734;
            } else {
                shown = 1.0f;
                health = shown;
            }
        } else {
            float max = HudHostLimit(hud);
            shown = e->unk10 / max;
            health = hud->unk1500 / max;
        }
    } else if (inHost && (int)((u32)hud->unk26E4->id >> 24) != 1) {
        shown = e->unk10 / hud->unk2734;
        health = hud->unk2730 / hud->unk2734;
    } else {
        shown = e->unk10 / HudMusicLimit();
        health = hud->unk1500 / HudMusicLimit();
    }

    HudPlaceView(view);

    if (inHost) {
        float pulse = 1.0f;
        if (e->unk54 > 0.0f) {
            pulse = 1.0f - 0.25f * (1.0f + fn_800A1394(0.72f * e->unk54));
        }
        if (!fn_80049940()) {
            fn_8016A3D0(7, 0xFF, -1, view, 0);
        } else {
            fn_8016A3D0(8, 0xFF, -1, view, 0);
            fn_8016A3D0(9, 0xFF, -1, view, 0);
        }
        HudLayout l;
        if (!fn_80049940()) {
            fn_8013EB40(0x33856910, &l);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x9C6D8387), l.x, l.y, l.w, l.h, 0xFF, 0xFF, 0xFF,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f, 1.0f);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0xC495499E), l.x, l.y, l.w, l.h, 0xFF, 0xFF, 0xFF,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f - health, shown);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x977D5355), l.x, l.y, l.w, l.h, l.r, l.g, l.b,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f, health);
        } else {
            fn_8013EB40(0x52CF3FC1, &l);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x7F7D0D72), l.x, l.y, l.w, l.h, 0xFF, 0xFF, 0xFF,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f, 1.0f);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x190EFB6D), l.x, l.y, l.w, l.h, 0xFF, 0xFF, 0xFF,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f - health, shown);
            GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x4D3B6664), l.x, l.y, l.w, l.h, l.r, l.g, l.b,
                                (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f, health);
        }
    } else {
        float pulse = 1.0f;
        if (e->unk54 > 0.0f) {
            pulse = 1.0f - 0.25f * (1.0f + fn_800A1394(0.072f * e->unk54));
        }
        HudLayout l;
        if (!fn_80049940()) {
            fn_8013EB40(0xEA379198, &l);
        } else {
            fn_8013EB40(0xD56FF4AE, &l);
        }
        GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x76C7D6CF), l.x, l.y, l.w, l.h, l.r, l.g, l.b,
                            (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f, health);
        GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x0375BA01), l.x, l.y, l.w, l.h, l.r, l.g, l.b,
                            (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f - shown, 1.0f);
        GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0xB950C8E4), l.x, l.y, l.w, l.h, l.r, l.g, l.b,
                            (u8)(int)(l.a * pulse), 1.0f, 1.0f, 1.0f - health, shown);
        if (!fn_80049940()) {
            fn_8016A3D0(0, 0xFF, -1, view, 0);
            fn_8016A3D0(1, 0xFF, lbl_8046DFA8[1].anim, view, 0);
        }
    }

    if (arg == 0 && lbl_804D2F98 != 0) {
        Vec3 lightDir = { 0.0f, 0.8f, 0.2f };
        short model;
        char* frames;
        int weapon;
        if (hud->unk68 != -1) {
            weapon = hud->unk68;
            model = hud->unk26E4->unk84->unkE8;
            frames = ModelAnimate(model, hud->unk140C, 1);
            AnimApply(hud->unkD4, hud->unk140C, (int)frames, ModelBoneCount(model));
        } else {
            model = hud->unk58;
            weapon = fn_80064608(hud, 6);
            frames = ModelAnimate(model, hud->unk140C, 1);
            AnimApply(hud->unkD4, hud->unk140C, (int)frames, ModelBoneCount(model));
        }
        switch (hud->unk78) {
        case 0: {
            HudPose* pose = (HudPose*)hud->unk140C;
            Mtx34 m;
            pose->unk10 = 0.0f;
            pose->unk14 = 0.0f;
            pose->unk18 = 0.0f;
            ActorGetMatrix(&m, (Actor*)hud);
            ModelSetMatrix(model, &m, hud->unk140C);
            break;
        }
        case 1: {
            PlaceQuery query;
            Mtx34 m;
            Vec3 ownDir;
            Vec3 otherDir;
            int own[3];
            int other[3];
            query.unk04 = 0;
            SendMsg(hud->unk1BA0->id, 0x402, &query);
            ActorGetMatrix(&m, (Actor*)&query.place);
            ActorAim(own, (Actor*)hud, 1);
            ActorAim(other, (Actor*)hud->unk1BA0, 1);
            ownDir.x = own[0];
            ownDir.y = own[1];
            ownDir.z = own[2];
            otherDir.x = other[0];
            otherDir.y = other[1];
            otherDir.z = other[2];
            VecNormalizeC(&ownDir, &ownDir);
            VecNormalizeC(&otherDir, &otherDir);
            if (ownDir.x * otherDir.x + ownDir.y * otherDir.y + ownDir.z * otherDir.z < -0.707f) {
                // The two face each other: turn the model around.
                Mtx34 turn;
                Vec3 angles;
                angles.y = 0.0f;
                angles.x = 0.0f;
                angles.z = 180.0f;
                MtxSetEuler(&turn, &angles);
                fn_8009FC6C(&m, &m, &turn);
            }
            ModelSetMatrix(model, &m, hud->unk140C);
            break;
        }
        }
        PlaceF* bones = fn_800644B4(hud, 1, weapon, PlayerInHost((Actor*)hud));
        if (lbl_804D4F04 != 0) {
            char* map = ModelAnimate(hud->unk54, 0, 0);
            Vec3* pos = &bones[(u8)map[hud->unk12B4]].pos;
            lbl_803A7BF0.x = (int)pos->x;
            lbl_803A7BF0.y = (int)pos->y;
            lbl_803A7BF0.z = (int)pos->z;
        } else {
            lbl_803A7BE4.x = (int)bones[0].pos.x;
            lbl_803A7BE4.y = (int)bones[0].pos.y;
            lbl_803A7BE4.z = (int)bones[0].pos.z;
        }
        fn_8016A158(&hud->unk688, e);
        fn_800A0100((Mtx34*)&lbl_8046E30C);
        fn_800A0094(&lightDir, &lightDir);

        ModelDrawMsg msg;
        msg.lights.applyAmbient = 1;
        msg.lights.ambient[0] = 8;
        msg.lights.ambient[1] = 8;
        msg.lights.ambient[2] = 8;
        msg.lights.ambient[3] = lbl_804D4EEC;
        msg.lights.applySpecular = 1;
        msg.lights.specular[0] = 0xFF;
        msg.lights.specular[1] = 0xFF;
        msg.lights.specular[2] = 0xFF;
        msg.lights.specular[3] = 0xFF;
        msg.lights.count = 1;
        msg.lights.light[0].type = 0;
        msg.lights.light[0].applyAlpha = 1;
        msg.lights.light[0].color[0] = 1.0f;
        if (lbl_804D4F04 != 0) {
            float pulse = 0.25f * fn_800A1394(0.35f * lbl_804D4F08) + 0.5f;
            lbl_804D4F08 += 0x10;
            msg.lights.light[0].color[1] = msg.lights.light[0].color[2] = pulse;
        } else {
            msg.lights.light[0].color[1] = 1.0f;
            msg.lights.light[0].color[2] = 1.0f;
        }
        msg.lights.light[0].color[3] = lbl_804D4EE8 / 255.0f;
        msg.lights.light[0].unk38 = -0x20;
        msg.lights.specDir.x = msg.lights.light[0].dir.x = lightDir.x;
        msg.lights.specDir.y = msg.lights.light[0].dir.y = lightDir.y;
        msg.lights.specDir.z = msg.lights.light[0].dir.z = lightDir.z;

        if (inHost) {
            fn_800071CC(lbl_804D4EF8, lbl_804D4EFC);
        } else {
            fn_800071CC(lbl_804D4EF0, lbl_804D4EF4);
        }
        fn_800C6834(lbl_8046E36C[hud->unk248]);
        fn_800C5E9C(0);
        HudClearView(&lbl_8046E30C, 6000.0f);
        if (inHost) {
            fn_8006228C(hud, weapon, hud->unk120, bones, &msg, 1, 1.0f);
        }
        if (!inHost) {
            // Never true here (retail has the dead test too).
            if (inHost && shown < 0.2f) {
                static float lbl_804D4F0C = 1.0f;
                fn_80009E10();
                HudClearView(&lbl_8046E30C, 6000.0f);
                weapon = fn_800390D8(hud->unk60, hud->unk26C4->unk84);
                bones = fn_800644B4(hud, 1, weapon, 0);
                msg.lights.ambient[3] = 1;
                msg.lights.light[0].color[3] = 0.01f;
            }
            int node;
            int old;
            if (lbl_804D4EDC == 0) {
                node = AssetFind(0xD9044CBB, 0x50EC64DA);
                old = fn_800388A4(weapon, node);
                ModelNodeSetup(weapon, node, 1, 1);
                fn_8006228C(hud, weapon, hud->unk120, bones, &msg, 0, 1.0f);
                ModelNodeSetup(weapon, node, old, 1);
                node = AssetFind(0xD9044CBB, 0x098E3BF0);
                old = fn_800388A4(weapon, node);
                ModelNodeSetup(weapon, node, 1, 1);
                ModelNodeSetup(weapon, node, old, 1);
            } else if (lbl_804D4EDC == 1) {
                node = AssetFind(0xD9044CBB, 0x50EC64DA);
                old = fn_800388A4(weapon, node);
                ModelNodeSetup(weapon, node, 1, 1);
                int flies = AssetFind(0xD9044CBB, 0x098E3BF0);
                int oldFlies = fn_800388A4(weapon, node);  // retail asks for the first node again
                ModelNodeSetup(weapon, flies, 0, 1);
                fn_8006228C(hud, weapon, hud->unk120, bones, &msg, 0, 1.0f);
                ModelNodeSetup(weapon, node, old, 1);
                ModelNodeSetup(weapon, flies, oldFlies, 1);
            } else {
                node = AssetFind(0xD9044CBB, 0x098E3BF0);
                old = fn_800388A4(weapon, node);
                ModelNodeSetup(weapon, node, 1, 1);
                fn_8006228C(hud, weapon, hud->unk120, bones, &msg, 1, 1.0f);
                ModelNodeSetup(weapon, node, old, 1);
            }
        }
        DeferFlush3();
        fn_80009E10();
        fn_800C6664(lbl_8046E36C[hud->unk248]);
        fn_800C5E9C(0);
        fn_800071CC(0, 0);
    }
    return 1;
}

extern int lbl_804D4ED8;     // view mode: 1 rigid, 2 off (see modeNames)
extern float lbl_804D4EE4;   // damping factor
extern float lbl_804D2F9C;   // 500.0f

// Sets the weapon view and its four cameras to their defaults.
extern "C" void fn_80169FF0(void) {
    lbl_804D4ED8 = 0;
    lbl_804D2F9C = 500.0f;
    lbl_804D4EE4 = 0.15f;
    lbl_803A7BFC[2] = -446;
    lbl_803A7BFC[0] = 0;
    lbl_803A7BFC[1] = -2048;
    lbl_804D4EE8 = 200;
    lbl_804D4EEC = 92;
    lbl_804D4EF0 = 256;
    lbl_804D4EF4 = -140;
    lbl_804D4EE0 = 2968.0f;
    lbl_804D4EF8 = 286;
    lbl_804D4EFC = -124;
    fn_8016A158(0, 0);
    lbl_8046E36C[0] = fn_800C6AE8(&lbl_8046E30C, 0, 0, 0);
    lbl_8046E36C[1] = fn_800C6AE8(&lbl_8046E30C, 0, 0, 1);
    lbl_8046E36C[2] = fn_800C6AE8(&lbl_8046E30C, 0, 0, 2);
    lbl_8046E36C[3] = fn_800C6AE8(&lbl_8046E30C, 0, 0, 3);
    lbl_8046E30C.unk34 = 50.0f;
    lbl_8046E30C.unk40 = 40000.0f;
    lbl_8046E30C.unk44 = 39500.0f;
    lbl_8046E30C.unk48 = 40000.0f;
    lbl_8046E30C.unk4C = 0;
    lbl_8046E30C.unk50 = 8;
    lbl_8046E30C.unk54 = 16;
}

// Places the sixth HUD view from the stored angles, following the owner's yaw.
extern "C" void fn_8016A158(Vec3* rotation, HudElem* e) {
    Vec3 angles;
    Vec3 dir = { 0.0f, 1.0f, 0.0f };
    angles.z = 359.0f * (float)(lbl_803A7BFC[2] + 0x800) / 4096.0f;
    angles.x = -359.0f * (float)(lbl_803A7BFC[0] + 0x800) / 4096.0f;
    angles.y = -359.0f * (float)(lbl_803A7BFC[1] + 0x800) / 4096.0f;
    if (lbl_804D4ED8 != 2 && rotation != 0) {
        if (lbl_804D4ED8 != 1) {
            float d = rotation->z - e->yaw;
            if (d > 179.0f) {
                d -= 360.0f;
            } else if (d < -179.0f) {
                d += 360.0f;
            }
            d *= lbl_804D4EE4;
            e->yaw += d;
            angles.z += e->yaw;
            if (e->yaw > 179.0f) {
                e->yaw -= 360.0f;
            } else if (e->yaw < -179.0f) {
                e->yaw += 360.0f;
            }
        } else {
            angles.z += rotation->z;
        }
    }
    Mtx34 m;
    MtxSetEuler(&m, &angles);
    fn_800A0168(&m, &m);
    Vec3 out;
    fn_800A0030(&out, &m, &dir);
    float dist;
    IVec3* offset;
    if (lbl_804D4F04 != 0) {
        dist = lbl_804D2F9C;
        offset = &lbl_803A7BF0;
    } else {
        dist = lbl_804D4EE0;
        offset = &lbl_803A7BE4;
    }
    lbl_8046E30C.place.pos.x = out.x * dist + offset->x;
    lbl_8046E30C.place.pos.y = out.y * dist + offset->y;
    lbl_8046E30C.place.pos.z = out.z * dist + offset->z;
    out.x = -out.x;
    out.y = -out.y;
    out.z = -out.z;
    fn_8009F7A8((Mtx34*)&lbl_8046E30C, &out);
}
extern int lbl_804D4ED0;     // bone count of the model last drawn

// Draws a HUD model in one of the four views, placed by the screen rectangle of the sprite slot's layout entry.
extern "C" void fn_8016A3D0(int index, int alpha, int anim, int view, int split) {
    Vec3 dir = { 0.1f, -0.5f, -0.4f };
    char* bones = (char*)lbl_8046DFA8[index].data;
    short model = lbl_8046DFA8[index].id;

    if (model != -1) {
        HudLayout l;
        if (split == 0) {
            fn_8013EB40(lbl_8046DFA8[index].unk10, &l);
        } else {
            fn_8013E998(lbl_8046DFA8[index].unk10, &l);
        }
        fn_800071CC(l.x, l.y);
        fn_800C6834(lbl_8046E2CC[view]);
        fn_800C5E9C(0);
        HudClearView(&lbl_8046E14C[view], 32767.0f);

        char* pose;
        lbl_804D4ED0 = ModelBoneCount(model);
        if (lbl_804D4ED0 > -1) {
            Mtx34 m;
            MtxSetEuler(&m, &lbl_8046E2DC[view]);
            ((PlaceF*)&m)->pos.x = 0.0f;
            ((PlaceF*)&m)->pos.y = 0.0f;
            ((PlaceF*)&m)->pos.z = 0.0f;
            pose = ModelAnimate(model, bones, 1);
            if (anim != -1) {
                AnimApply(anim, bones, (int)pose, ModelBoneCount(model));
            }
            ModelSetMatrix(model, &m, bones);
            pose = (char*)fn_8003A1F0(model, bones, pose);
        } else {
            pose = 0;
        }
        if (pose == 0) {
            fn_800071CC(0, 0);
            return;
        }
        ModelDrawMsg msg;
        HudLightsInit(&msg.lights, &dir);
        fn_8003F15C(lbl_8046DFA8[index].instance, (Mtx34*)pose, lbl_804D4ED0, &msg.lights, 0, alpha / 255.0f);
        DeferFlush3();
        fn_80009E10();
        fn_80008F64();
        fn_800C6664(lbl_8046E2CC[view]);
        fn_800C5E9C(0);
        fn_800071CC(0, 0);
    }
}
