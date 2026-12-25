// u_802C9818.cpp: NPC state functions that follow a target, plus their message handling
// (0x802C9818-0x802CBB44).  The actor type this unit drives is not identified yet.
// Names are descriptive guesses; struct layouts are partial and derived from the retail asm.

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

struct Beh;
struct Actor;
struct ExtraHolder;
struct ExtraMsg;

#include "game/string.h"
#include "game/msg.h"

// From a shared header; nothing in this file uses the table (0x803C5050).
struct HuntEntry {
    const char* name;
    int unk4;
    int score;
    f32 unkC;
    f32 unk10;
    int flag;
};
static HuntEntry sEntries[9] = {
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

struct Vec3 {
    f32 x, y, z;
};
struct Mtx34 {
    f32 m[12];
};

// The part of the actor's definition data (actor + 0xC4) used here.
struct FollowData {
    u8 pad00[0x30];
    int hp;             // 0x30
};

// Per-actor state control block (actor + 0x130), 0x88 bytes.
struct StateBlock {
    /*0x00*/ int state;
    /*0x04*/ f32 timer;
    /*0x08*/ s16 field08;
    /*0x0A*/ s16 field0A;
    /*0x0C*/ f32 a[8];
    /*0x2C*/ f32 b[8];
    /*0x4C*/ f32 c[8];
    /*0x6C*/ f32 hitTimer;
    /*0x70*/ f32 field70;
    /*0x74*/ int field74;
    /*0x78*/ f32 field78;
    /*0x7C*/ int field7C;
    /*0x80*/ int field80;
    /*0x84*/ int field84;
};

// Partial layout of the actor class (only the offsets used here).
struct Actor {
    /*0x000*/ u8 unk000[0x38];
    /*0x038*/ int id;
    /*0x03C*/ u8 unk03C[0x84 - 0x3C];
    /*0x084*/ Vec3 pos;
    /*0x090*/ u8 unk090[0xC4 - 0x90];
    /*0x0C4*/ FollowData* data;
    /*0x0C8*/ u8 unk0C8[0xCC - 0xC8];
    /*0x0CC*/ int model;
    /*0x0D0*/ u8 unk0D0[0xD4 - 0xD0];
    /*0x0D4*/ int anim;
    /*0x0D8*/ u8 unk0D8[0xF0 - 0xD8];
    /*0x0F0*/ void* bones;
    /*0x0F4*/ u8 unk0F4[0xFC - 0xF4];
    /*0x0FC*/ void* field0FC;
    /*0x100*/ u8 unk100[0x104 - 0x100];
    /*0x104*/ void* field104;
    /*0x108*/ u8 unk108[0x130 - 0x108];
    /*0x130*/ StateBlock* block;
    /*0x134*/ u8 unk134[0x138 - 0x134];
    /*0x138*/ f32 dt;
    /*0x13C*/ u8 unk13C[0x214 - 0x13C];
    /*0x214*/ int hitBone;
    /*0x218*/ u8 unk218[0x268 - 0x218];
    /*0x268*/ int field268;
    /*0x26C*/ int field26C;
    /*0x270*/ u8 conditions[0x18];
    /*0x288*/ int field288;
    /*0x28C*/ u8 unk28C[0x2C4 - 0x28C];
    /*0x2C4*/ int field2C4;
    /*0x2C8*/ u8 unk2C8[0x5F0 - 0x2C8];
    /*0x5F0*/ ExtraHolder* extra;
    /*0x5F4*/ void* obj5F4;
    /*0x5F8*/ u8 unk5F8[0x604 - 0x5F8];
    /*0x604*/ void* field604;
    /*0x608*/ int targetId;
    /*0x60C*/ u8 unk60C[0x894 - 0x60C];
    /*0x894*/ u8 beh[0x8F8 - 0x894];
    /*0x8F8*/ int state8F8;
    /*0x8FC*/ u8 unk8FC[0x904 - 0x8FC];
    /*0x904*/ f32 health;
    /*0x908*/ u8 unk908[0x91C - 0x908];
    /*0x91C*/ f32 field91C;
    /*0x920*/ u8 unk920[0x994 - 0x920];
};

// Tuning values (.sdata).
static f32 sFollowScale = 0.85f;
static f32 sTimerMin = 3000.0f;
static f32 sTimerMax = 5000.0f;
f32 lbl_804D3AE4 = 200.0f;
f32 lbl_804D3AE8 = 200.0f;
f32 lbl_804D3AEC = 100.0f;
f32 lbl_804D3AF0 = 100.0f;
f32 lbl_804D3AF4 = 300.0f;
f32 lbl_804D3AF8 = 20000.0f;
f32 lbl_804D3AFC = 3000.0f;
f32 lbl_804D3B00 = 80.0f;
// Colours the hit nodes fade between, 0..255 (0..3 from, 4..7 to; then the outer nodes).
int lbl_804D3B04 = 255;
int lbl_804D3B08 = 255;
int lbl_804D3B0C = 255;
int lbl_804D3B10 = 255;
int lbl_804D3B14 = 255;
int lbl_804D3B18 = 255;
int lbl_804D3B1C = 255;
int lbl_804D3B20 = 80;
int lbl_804D3B24 = 255;
int lbl_804D3B28 = 255;
int lbl_804D3B2C = 255;
int lbl_804D3B30 = 255;
int lbl_804D3B34 = 255;
int lbl_804D3B38 = 255;
// Texture ids of the break effects.
int lbl_804D3B3C = -1;
int lbl_804D3B40 = -1;
int lbl_804D3B44 = -1;
int lbl_804D3B48 = -1;
int lbl_804D3B4C = -1;
int lbl_804D3B50 = 16;
int lbl_804D3B54 = -1;

// The outer nodes' first colour starts at red = green = 0.
int lbl_804D57D0;
int lbl_804D57D4;

// Reply to message 0x400 (sent to the followed actor and to the target).
struct Reply400 {
    /*0x00*/ Actor* actor;
    /*0x04*/ u8 unk04[0x0C - 0x04];
    /*0x0C*/ int hit;
    /*0x10*/ u8 unk10[0x20 - 0x10];
};

struct FollowStateDef {
    int (*enter)(Actor* a);
    int (*exit)(Actor* a);
    int (*update)(Actor* a);
    const char* name;
};

int FollowStateEnter0(Actor* a);
int FollowStateNone(Actor* a);
int FollowState0Update(void* owner);
int FollowStateEnter1(void* owner);
int FollowStateLeave(Actor* a);
int FollowState1Update(void* owner);
int FollowStateEnter2(Actor* a);
int FollowStateStop(Actor* a);
int FollowState2Update(void* owner);

typedef int (*FollowStateFn)(Actor* a);

// The states (0x803C5128); their names are empty in retail.
FollowStateDef lbl_803C5128[3] = {
    { FollowStateEnter0, FollowStateNone, (FollowStateFn)FollowState0Update, "" },
    { (FollowStateFn)FollowStateEnter1, FollowStateLeave, (FollowStateFn)FollowState1Update, "" },
    { FollowStateEnter2, FollowStateStop, (FollowStateFn)FollowState2Update, "" },
};

// Damage each of the eight nodes takes before it breaks (0x803C5158).
f32 lbl_803C5158[8] = {5000.0f, 10000.0f, 20000.0f, 8000.0f, 8000.0f, 12000.0f, 8000.0f, 5000.0f};

// Name hashes of the model nodes this actor animates (8 each), and the asset ids found for them.
static u32 sHashA[8] = {0x9CA18DD0, 0x9C9EC4D7, 0xF74B24F1, 0xEF40825B, 0xEF408315, 0x014BE569, 0x014BE623, 0x9FAFABBD};
static u32 sHashB[8] = {0x3D33E0B9, 0xF65F386F, 0x5C7672B5, 0x05E3C5C2, 0xBF9C6C7C, 0xC2A29D50, 0x7C5B440A, 0x4494EE74};
static u32 sHashC[8] = {0xD20F7090, 0xD20CA797, 0x6F999A31, 0x80C0B51B, 0x80C0B5D5, 0x92CC1829, 0x92CC18E3, 0x3E35D0FD};
// 0x20 zero bytes follow in .data (0x803C51D8, lbl_803C51D8): nothing refers to them and they are not part of this
// file's split. The other files with the ghost-action table end the same way (0x803C44D0, 0x803C4C8C).
static int sIdA[8];
static int sIdB[8];
static int sIdC[8];
static int sIdD[8];

extern "C" {
int rand();

int fn_80162940(void* beh, int id);
int fn_800B26B8(Actor* a);
int fn_800BAF40(Actor* a);
void fn_800B261C(Actor* a, int arg, void* out);
int fn_8029B3B0(Actor* a, u32 hash);
void fn_8029B070(Actor* a, u32 hash);
int fn_802C9818(int msg, void* data);
int fn_802C9D1C(void* owner);
void fn_800CE328();
void fn_800B2D00();
void fn_800BBCA8(Actor* actor);
void fn_800BC56C(Actor* actor, void* target);
void fn_80162610(void* actor, void* beh, int arg);
}
void VFree(void* p);
int MemFlagIsSet(void* flags, int id);
extern "C" int SendMsg(int to, int msg, void* data);
float ActorAimAngleToPos(void* actor, Vec3* pos);
struct Owner;
float OwnerValue(Owner* owner, void* actor);
extern "C" int fn_80037EC0(int model, int node, int a, u8 r, u8 g, u8 b, u8 al);
void BehReset(Beh* beh);
void* VAlloc(int size);
int AssetFind(u32 type, u32 name);
int ModelNodeSetup(int model, int node, int a, int b);
int FxFind(const char* name);
void ConditionUpdateBit(void* conditions, int id, int value);
void* FollowGetTargetObj(void* conditions);
int HasCondition(void* conditions, int id);
void RangeResetPending(void* conditions);
void FollowSetTargetObj(void* conditions, void* target);

// ---- Messages, hit handling and the part-break effects ----

extern "C" {
void* memset(void* dst, int value, unsigned long size);
int fn_801625C8(Actor* a, void* beh, int msg, void* data);
void fn_8028C188(Buffer* b, char* data, int len);
void fn_8000F550(short* ids, int count);
void fn_80090390(int anim, int a);
int fn_8003A1F0(int model, void* bones, int anim);
void fn_801D55CC(void* obj);
int fn_800BA84C(int which);
void fn_800A025C(Vec3* out, Mtx34* m, int axis);
void fn_8009F7A8(Mtx34* m, Vec3* v);
int FxStart(int fx, int a, int b);
struct FollowHitMsg;
int fn_802CAFF4(FollowHitMsg* msg);
void fn_802CB654(Actor* a, int part);
}

int ModelAnimate(int model, char* name, int a);
int ModelBoneHitSweep(int a, int b, int model, int shapes, int* outBone, int* outNode, Vec3* outPos,
                      Vec3* outNormal, unsigned int* shape, int* outModel);
int ModelNodeLookup(int model, int node);
int ActorAnimState(int owner, u32 anim);
int ActorPlayAnim(int owner, u32 anim, int arg);
int ConditionSetBit(void* cond, int bit, int set);
int ExtraGetId(ExtraHolder* h);
void ExtraTrailAttach(ExtraHolder* h);
void ExtraTrailApply(ExtraHolder* h, ExtraMsg* msg);
void TextureLoad(short* tex, int a);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void BoneSetMatrix(void* out, Mtx34* m);

struct EmitterForce {
    Vec3 pos;           // 0x00
    f32 f0c, f10, f14, f18;
    int f1c;
    f32 f20, f24;
    int f28;
};

struct EmitterDesc {
    Vec3 pos;           // 0x00
    f32 rot[4];         // 0x0c
    s32 f1c;            // 0x1c
    s32 f20;            // 0x20
    f32 f24;            // 0x24
    s32 count;          // 0x28: textures used
    s32 tex0;           // 0x2c
    u8 alpha0;          // 0x30
    s32 tex1;           // 0x34
    u8 alpha1;          // 0x38
    s32 tex2;           // 0x3c
    u8 alpha2;          // 0x40
    u8 pad41[0x2b];     // 0x41
    f32 f6c, f70, f74, f78;
    s32 f7c;            // 0x7c
    f32 f80, f84;
    s32 f88;            // 0x88
    f32 f8c, f90, f94;
    s32 f98, f9c;
    EmitterForce* force;  // 0xa0
    s32 fa4;
    f32 fa8, fac, fb0, fb4, fb8, fbc, fc0, fc4, fc8;
    u8 color[8];        // 0xcc
    s32 fd4, fd8, fdc, fe0, fe4;
    s32 fe8;            // never set here; the size gives retail's stack spacing
};

u32 EmitterCreate(EmitterDesc* desc);
void EmitterSetEnabled(unsigned long id, int enabled);

// Message 1: a swept hit test against the actor's model.
struct FollowHitTest {
    Actor* actor;       // 0x00
    int* segment;       // 0x04: start x/y/z, end x/y/z
    u32 flags;          // 0x08
    int pad0C;
    int outModel;       // 0x10
    int outBone;        // 0x14
    int outNode;        // 0x18
    int model;          // 0x1C
    Actor* source;      // 0x20
    int pad24[3];
    int hitPos[3];      // 0x30
    int hitNormal[3];   // 0x3C: 4.12 fixed
};

// Message 0x407: the actor was hit (also sent on to the followed target).
struct FollowHitMsg {
    Actor* actor;       // 0x00
    Actor* self;        // 0x04
    int source;         // 0x08
    f32 damage;         // 0x0C
    int pad10;
    int type;           // 0x14
    u8 pad18[0x28];
    int node;           // 0x40
    int bone;           // 0x44
    u8 pad48[0x10];
    int result;         // 0x58
};

// Message 0x411: asks where a model node is.
struct FollowNodeQuery {
    int unk0;           // 0x00
    int node;           // 0x04
    int pad08[2];
    u8 place[0x30];     // 0x10
};


// The state-name reply of message 0x41E. An inline so the String locals get ascending stack slots, as in
// retail (docs/matching-tricks.md, state-name String blocks).
static inline void FollowStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;
    fn_8028C188(out, text.mData, text.mLength);
}

// The actor gives up: drops its trail and the object it holds and enters condition 9.
// Retail repeats this block in fn_802C9818 (0xC14) and fn_802CAFF4.
static inline void FollowGiveUp(Actor* a) {
    if (a->extra != 0 && ExtraGetId(a->extra) == 0) {
        ExtraTrailAttach(a->extra);
        if (a->obj5F4 != 0) {
            fn_801D55CC(a->obj5F4);
            a->obj5F4 = 0;
        }
    }
    if (a->state8F8 != 4 && a->state8F8 != 6 && !HasCondition(a->conditions, 9) &&
        !HasCondition(a->conditions, 10)) {
        if (HasCondition(a->conditions, 0xC)) {
            ConditionSetBit(a->conditions, 0xC, 0);
            fn_80090390(a->anim, 0);
        }
        ConditionSetBit(a->conditions, 9, 1);
    }
}

// Message 0x41D (command 0xB273F193) to the handler 0x4B000000, naming `target`. An inline: retail builds
// the String reply and repeats the destructor's null check.
static inline void FollowNotify(int target) {
    QueryMsg q;
    *(int*)&q.result = target;
    q.hash = 0xB273F193;
    q.unk8 = 0;
    SendMsg(0x4B000000, 0x41D, &q);
}

// The message handler's cases each read the actor from the message again (retail keeps it in r31 for them and has
// the handler's own copy in r3 for the default case), like HostBehQuery in u_802DB9D0; their locals lie on the stack
// case by case, the last case lowest, as the locals of separate inlines do.
static inline int FollowQuery(void* data) {
    Actor* a = *(Actor**)data;
    Msg41E* m = (Msg41E*)data;
    StateBlock* b = a->block;
    switch ((int)m->cmd) {
    case (int)0xAD8576FA:
        FollowStateName(&m->result, lbl_803C5128[b->state].name);
        return 0;
    }
    return 0;
}

static inline int FollowCommand(void* data) {
    Actor* a = *(Actor**)data;
    Msg41D* m = (Msg41D*)data;
    switch (m->arg) {
    case (int)0x879F2BDA:
        a->health = 0.0f;
        FollowGiveUp(a);
        return 1;
    }
    return 0;
}

static inline int FollowHitTestMsg(void* data) {
    Actor* a = *(Actor**)data;
    FollowHitTest* m = (FollowHitTest*)data;
    int* seg;
    int shapes;
    unsigned int shape;
    Vec3 start;
    Vec3 end;
    Vec3 hit;
    Vec3 normal;

    if (m->flags & 0x08000000) {
        return 0xFFF0BDC1;
    }
    if (HasCondition(a->conditions, 2)) {
        return 0xFFF0BDC1;
    }
    if (HasCondition(a->conditions, 3) && m->source != 0 && (int)((u32)m->source->id >> 24) == 0x13) {
        return 0xFFF0BDC1;
    }
    m->model = a->model;
    if (m->flags & 0x20000000) {
        return 1;
    }
    shapes = fn_8003A1F0(a->model, a->bones, ModelAnimate(a->model, 0, 0));
    seg = m->segment;
    start.x = (f32)seg[0];
    start.y = (f32)seg[1];
    start.z = (f32)seg[2];
    end.x = (f32)seg[3];
    end.y = (f32)seg[4];
    end.z = (f32)seg[5];
    if (ModelBoneHitSweep((int)&start, (int)&end, a->model, shapes, &m->outBone, &m->outNode, &hit,
                          &normal, &shape, &m->outModel)) {
        m->hitPos[0] = (int)hit.x;
        m->hitPos[1] = (int)hit.y;
        m->hitPos[2] = (int)hit.z;
        m->hitNormal[0] = (int)(4096.0f * normal.x);
        m->hitNormal[1] = (int)(4096.0f * normal.y);
        m->hitNormal[2] = (int)(4096.0f * normal.z);
        return 1;
    }
    return 0xFFF0BDC1;
}

static inline int FollowLoadTextures(void* data) {
    short texs[5] = {0, 0, 0, 0, 0};
    texs[0] = lbl_804D3B3C;
    texs[1] = lbl_804D3B40;
    texs[2] = lbl_804D3B44;
    texs[3] = lbl_804D3B48;
    texs[4] = lbl_804D3B4C;
    if ((int)((Msg41D*)data)->cmd != 0) {
        TextureLoad(texs, 5);
    } else {
        fn_8000F550(texs, 5);
    }
    return 0;
}

// 0x802C9818: actor message handler.
int fn_802C9818(int msg, void* data) {
    Actor* a = *(Actor**)data;

    switch (msg) {
    case 0x41E:
        return FollowQuery(data);
    case 0xC14:
        return FollowCommand(data);
    case 1:
        return FollowHitTestMsg(data);
    case 0x407:
        return fn_802CAFF4((FollowHitMsg*)data);
    case 6:
        return FollowLoadTextures(data);
    default:
        return fn_801625C8(a, a->beh, msg, data) != 0;
    }
}

extern "C" {
void fn_80162658(Actor* a, void* beh);
int fn_800BEF9C(int handle);
float fn_800A127C(float deg);
float fn_800A1418(float deg);
}
void EmitterDestroy(int id);

// Fades out the node broken off last and stops its emitters. Inline: retail loads the state block again here
// although the caller still holds it.
static inline void FollowBreakUpdate(Actor* a) {
    StateBlock* b = a->block;
    if (b->field74 != -1) {
        f32 old = b->field78;
        b->field78 += a->dt;
        if (b->field78 < 300.0f) {
            int alpha = 0xFF - (int)(255.0f * b->field78 / 300.0f);
            fn_80037EC0(a->model, sIdA[b->field74], 1, 0xFF, 0xFF, 0xFF, alpha);
            fn_80037EC0(a->model, sIdC[b->field74], 1, 0xFF, 0xFF, 0xFF, alpha);
        } else if (old < 300.0f) {
            ModelNodeSetup(a->model, sIdA[b->field74], 0, 1);
        }
        if (b->field78 >= 350.0f && old < 350.0f) {
            EmitterSetEnabled(b->field7C, 0);
        }
        if (b->field78 >= 350.0f && old < 350.0f) {
            EmitterSetEnabled(b->field80, 0);
        }
        if (b->field78 >= 350.0f && old < 350.0f) {
            EmitterSetEnabled(b->field84, 0);
        }
        if (b->field78 >= 3000.0f) {
            EmitterDestroy(b->field7C);
            EmitterDestroy(b->field80);
            EmitterDestroy(b->field84);
            b->field74 = -1;
        }
    }
}

// 0x802C9D1C: the actor's per-frame update. Animates the node colours and the stun fade, then runs the current
// state and switches states.
int fn_802C9D1C(void* owner) {
    if (owner == 0) {
        return 0;
    }
    Actor* a = (Actor*)owner;
    StateBlock* b = a->block;
    int i;

    if (HasCondition(a->conditions, 9) || HasCondition(a->conditions, 10) || HasCondition(a->conditions, 11)) {
        return 1;
    }

    for (i = 0; i < 8; i++) {
        b->b[i] += a->dt;
        if (b->a[i] < lbl_803C5158[i]) {
            f32 t = (b->b[i] - (lbl_804D3AEC - lbl_804D3AF0)) / lbl_804D3AEC;
            t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
            fn_80037EC0(a->model, sIdC[i], 1, t * (lbl_804D3B14 - lbl_804D3B04) + lbl_804D3B04,
                        t * (lbl_804D3B18 - lbl_804D3B08) + lbl_804D3B08,
                        t * (lbl_804D3B1C - lbl_804D3B0C) + lbl_804D3B0C,
                        t * (lbl_804D3B20 - lbl_804D3B10) + lbl_804D3B10);
            f32 u = (b->b[i] - (lbl_804D3AE4 - lbl_804D3AE8)) / lbl_804D3AE4;
            u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
            fn_80037EC0(a->model, sIdA[i], 1, u * (lbl_804D3B2C - lbl_804D57D0) + lbl_804D57D0,
                        u * (lbl_804D3B30 - lbl_804D57D4) + lbl_804D57D4,
                        u * (lbl_804D3B34 - lbl_804D3B24) + lbl_804D3B24,
                        u * (lbl_804D3B38 - lbl_804D3B28) + lbl_804D3B28);
        }
    }

    if (HasCondition(a->conditions, 0x3B) != 0) {
        f32 speed;
        if (b->hitTimer < lbl_804D3AFC) {
            speed = 14.0f * fn_800A127C(45.0f * ((lbl_804D3AFC - b->hitTimer) / lbl_804D3AFC)) + 1.0f;
        } else {
            speed = 1.0f;
        }
        b->field70 += 360.0f * (0.001f * a->dt) * speed;

        int level = (int)(127.0f * (1.0f + fn_800A1418(b->field70)));
        int glow = level < 0 ? 0 : (level > 0xFF ? 0xFF : level);
        for (i = 0; i < 8; i++) {
            fn_80037EC0(a->model, sIdD[i], 1, 0xFF, glow, glow, 0xFF);
        }
        b->hitTimer -= a->dt;
        if (b->hitTimer <= 0.0f) {
            ConditionUpdateBit(a->conditions, 0x24, 0);
            for (i = 0; i < 8; i++) {
                b->a[i] = 0.0f;
                b->b[i] = 0.0f;
                ModelNodeSetup(a->model, sIdD[i], 0, 1);
                ModelNodeSetup(a->model, sIdA[i], 1, 1);
                fn_80037EC0(a->model, sIdA[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
                fn_80037EC0(a->model, sIdD[i], 1, 0x32, 0x32, 0xFF, 0xFF);
            }
        }
    }

    FollowBreakUpdate(a);
    if (a->field268 > fn_800BEF9C(a->field2C4)) {
        a->field268 = fn_800BEF9C(a->field2C4);
    }
    if (fn_800BAF40(a) == -1) {
        a->field288 = 0;
        a->field26C = 0;
    }

    int next = lbl_803C5128[b->state].update(a);
    fn_80162658(a, a->beh);
    if (next != b->state) {
        if (lbl_803C5128[b->state].exit(a) != 0) {
            lbl_803C5128[next].enter(a);
            ConditionSetBit(a->conditions, 0x40, 0);
            ConditionSetBit(a->conditions, 0x41, 0);
            ConditionSetBit(a->conditions, 0x43, 0);
            ConditionSetBit(a->conditions, 0x42, 0);
        }
    }
    return 1;
}

// 0x802CA508: release the state block
void StateBlockFree(Actor* a) {
    VFree(a->block);
    a->block = 0;
    a->field104 = 0;
}

// 0x802CA544: allocate and initialise the state block, look up the model nodes and effects
void FollowInit(Actor* a) {
    StateBlock* b;
    int i;
    a->field104 = (void*)fn_802C9D1C;
    b = (StateBlock*)VAlloc(0x88);
    if (b == 0) {
        a->block = 0;
    } else {
        a->block = b;
        a->field0FC = (void*)fn_800CE328;
        a->field604 = (void*)fn_800B2D00;
        a->field91C = 1.0f;
        b->state = 0;
        b->field08 = 0;
        b->field0A = 0;
        b->field74 = -1;
        b->field78 = 0.0f;
        b->field7C = -1;
        b->field80 = -1;
        b->field84 = -1;
        for (i = 0; i < 8; i++) {
            b->a[i] = 0.0f;
            b->b[i] = 999999.0f;
            b->c[i] = 0.0f;
            sIdD[i] = AssetFind(0xD9044CBB, sHashC[i]);
            sIdA[i] = AssetFind(0xD9044CBB, sHashA[i]);
            sIdB[i] = AssetFind(0xF1754BF2, sHashA[i]);
            sIdC[i] = AssetFind(0xD9044CBB, sHashB[i]);
            ModelNodeSetup(a->model, sIdD[i], 0, 1);
            fn_80037EC0(a->model, sIdD[i], 1, 0x32, 0x32, 0xFF, 0xFF);
            fn_80037EC0(a->model, sIdC[i], 1, 0xFF, 0xFF, 0xFF, 0x32);
        }
        lbl_804D3B3C = AssetFind(0xF2E2BEB8, 0xDE1813E0);
        lbl_804D3B40 = AssetFind(0xF2E2BEB8, 0x0A8B74B2);
        lbl_804D3B44 = AssetFind(0xF2E2BEB8, 0x0A36E7AC);
        lbl_804D3B48 = AssetFind(0xF2E2BEB8, 0x0A28D02B);
        lbl_804D3B4C = AssetFind(0xF2E2BEB8, 0x4A9BE9A9);
        lbl_804D3B54 = FxFind("stat_hit");
    }
}

// Random value 0..1 (the same helper as in u_80064FD4, u_800D32E8 and u_802317E4).
static inline f32 RandUnit() { return (f32)rand() / 32767.0f; }

// 0x802CA79C: update while in state 2 (waiting for the target to come within range)
int FollowState2Update(void* owner) {
    Actor* a = (Actor*)owner;
    StateBlock* b = a->block;
    void* target = FollowGetTargetObj(a->conditions);
    Reply400 reply;
    if (MemFlagIsSet(a->conditions, 0x24) != 0)
        return 0;
    if (target == 0 || SendMsg(*(int*)((u8*)target + 0x38), 0x400, &reply) == 0 || reply.hit == 0)
        return 0;
    if (fn_80162940(a->beh, 1) != 0 && fn_80162940(a->beh, 4) != 0 && b->timer <= 0.0f) {
        fn_80162610(owner, a->beh, 1);
        b->timer = (sTimerMax - sTimerMin) * RandUnit() + sTimerMin;
    }
    b->timer -= a->dt;
    if (SendMsg(a->targetId, 0x400, &reply) != 0 && reply.hit != 0) {
        Actor* other = reply.actor;
        f32 d1 = ActorAimAngleToPos(target, &a->pos);
        f32 d2 = ActorAimAngleToPos(target, &other->pos);
        if (OwnerValue((Owner*)a, target) < sFollowScale * OwnerValue((Owner*)other, target) && __fabsf(d1) < 40.0f)
            return 1;
        if (__fabsf(d2) > 50.0f)
            return 1;
    } else {
        return 1;
    }
    return b->state;
}

// 0x802CA9B8: stop following and reset the behaviour
int FollowStateStop(Actor* a) {
    BehReset((Beh*)a->beh);
    fn_80162610(a, a->beh, 0);
    ConditionUpdateBit(a->conditions, 4, 0);
    ConditionUpdateBit(a->conditions, 0x16, 0);
    return 1;
}

// 0x802CAA1C: enter state 2
int FollowStateEnter2(Actor* a) {
    a->block->state = 2;
    a->field288 = 0;
    ConditionUpdateBit(a->conditions, 4, 1);
    ConditionUpdateBit(a->conditions, 0x16, 1);
    fn_800BBCA8(a);
    return 1;
}

// 0x802CAA84: update while in state 1 (following the target)
int FollowState1Update(void* owner) {
    Actor* a = (Actor*)owner;
    StateBlock* b = a->block;
    void* target;
    Reply400 reply;
    fn_800B26B8(a);
    target = FollowGetTargetObj(a->conditions);
    if (target == 0) {
        ConditionUpdateBit(a->conditions, 4, 0);
        return 0;
    }
    if (MemFlagIsSet(a->conditions, 0x24) != 0) {
        ConditionUpdateBit(a->conditions, 4, 0);
        return 0;
    }
    if (SendMsg(a->targetId, 0x400, &reply) != 0 && reply.hit != 0) {
        Actor* other = reply.actor;
        f32 d1 = ActorAimAngleToPos(target, &a->pos);
        f32 d2 = ActorAimAngleToPos(target, &other->pos);
        f32 s = OwnerValue((Owner*)other, target);
        f32 t = OwnerValue((Owner*)a, target);
        if (sFollowScale * t > s && __fabsf(d2) < 40.0f)
            return 2;
        if (__fabsf(d1) > 50.0f)
            return 2;
    }
    if (fn_800BAF40(a) == -1)
        fn_800BC56C(a, target);
    if (fn_800BAF40(a) == -3)
        a->field288 = 3;
    else
        a->field288 = 0;
    return b->state;
}

// 0x802CAC38: leave following
int FollowStateLeave(Actor* a) {
    a->field288 = 0;
    fn_800BBCA8(a);
    ConditionUpdateBit(a->conditions, 4, 0);
    ConditionUpdateBit(a->conditions, 0x16, 0);
    return 1;
}

// 0x802CAC90: enter state 1 and pick up the current follow target
int FollowStateEnter1(void* owner) {
    Actor* a = (Actor*)owner;
    void* target;
    a->block->state = 1;
    a->field288 = 0;
    target = FollowGetTargetObj(a->conditions);
    if (target != 0) {
        FollowSetTargetObj(a->conditions, target);
        fn_800BC56C(a, target);
        a->field288 = 3;
        ConditionUpdateBit(a->conditions, 4, 1);
        ConditionUpdateBit(a->conditions, 0x16, 1);
    }
    return 1;
}

// 0x802CAD28: update while in state 0 (idle, looking for a target)
int FollowState0Update(void* owner) {
    Actor* a = (Actor*)owner;
    StateBlock* b = a->block;
    Actor* target = 0;
    Reply400 reply;
    int i;
    if (MemFlagIsSet(a->conditions, 0x24) != 0) {
        b->hitTimer -= a->dt;
        if (b->hitTimer <= 0.0f) {
            ConditionUpdateBit(a->conditions, 0x24, 0);
            for (i = 0; i < 8; i++) {
                b->a[i] = 0.0f;
                b->b[i] = 999999.0f;
                ModelNodeSetup(a->model, sIdD[i], 0, 1);
                ModelNodeSetup(a->model, sIdA[i], 1, 1);
                fn_80037EC0(a->model, sIdA[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
                fn_80037EC0(a->model, sIdD[i], 1, 0x32, 0x32, 0xFF, 0xFF);
            }
        }
    }
    if (HasCondition(a->conditions, 0x3B) == 0) {
        int k = fn_800B26B8(a);
        if (k != 4) {
            fn_800B261C(a, k, &target);
            if (target != 0) {
                SendMsg(*(int*)((u8*)target + 0x38), 0x400, &reply);
                if ((*(u32*)((u8*)&reply + 0x18) & 2) != 0)
                    FollowSetTargetObj(a->conditions, target);
            }
        } else {
            target = (Actor*)FollowGetTargetObj(a->conditions);
            if (target != 0) {
                SendMsg(*(int*)((u8*)target + 0x38), 0x400, &reply);
                if ((*(u32*)((u8*)&reply + 0x18) & 2) == 0)
                    RangeResetPending(a->conditions);
            }
        }
        target = (Actor*)FollowGetTargetObj(a->conditions);
        if (target != 0) {
            Actor* other;
            if (SendMsg(a->targetId, 0x400, &reply) != 0 && reply.hit != 0)
                other = reply.actor;
            else
                other = 0;
            if (other == 0 || OwnerValue((Owner*)a, target) < OwnerValue((Owner*)other, target)) {
                if (fn_8029B3B0(a, 0x31992E8D) != 0) {
                    fn_8029B070(a, 0x31992E8D);
                    return 1;
                }
            } else {
                return 2;
            }
        }
    }
    return b->state;
}

// 0x802CAFB8
int FollowStateNone(Actor* a) {
    return 1;
}

// 0x802CAFC0: state 0
int FollowStateEnter0(Actor* a) {
    a->block->state = 0;
    a->field288 = 0;
    fn_800BBCA8(a);
    return 1;
}

// 0x802CAFF4: message 0x407, the actor was hit.
int fn_802CAFF4(FollowHitMsg* m) {
    Actor* a = m->actor;
    StateBlock* b = a->block;
    int node;
    int i;
    int j;
    Reply400 reply;

    if (MemFlagIsSet(a->conditions, 0xA) != 0) {
        return 1;
    }
    node = ModelNodeLookup(a->model, m->node);
    switch (m->type) {
    case 0x76764749:
        if (!HasCondition(a->conditions, 0x3B)) {
            return 1;
        }
        for (i = 0; i < 8; i++) {
            if (node == sIdD[i]) {
                b->c[i] = lbl_804D3AF4;
                m->damage = (f32)(a->data->hp / lbl_804D3B50);
                m->damage = m->damage * (0.01f * (f32)fn_800BA84C(6));
                if (ActorAnimState(a->id, 0x51979712) == 1) {
                    int percent = ActorPlayAnim(a->id, 0x51979712, m->source);
                    m->damage *= 0.01f * percent;
                }
                if (a->extra != 0 && m->type != (int)0xC8759B80) {
                    ExtraTrailApply(a->extra, (ExtraMsg*)m);
                }
                a->health -= m->damage;
                a->hitBone = m->bone;
                {
                    int health = (int)a->health;
                    int max = a->data->hp;
                    if (health < max) {
                        max = health;
                    }
                    a->health = (f32)max;
                }
                if (a->health <= 0.0f ||
                    (a->health <= 0.3f * (f32)a->data->hp && SendMsg(a->targetId, 0x400, &reply) != 0 &&
                     reply.hit != 0)) {
                    FollowGiveUp(a);
                    for (j = 0; j < 8; j++) {
                        ModelNodeSetup(a->model, sIdA[j], 0, 1);
                        ModelNodeSetup(a->model, sIdD[j], 0, 1);
                    }
                    a->health = -1.0f;
                    if (SendMsg(a->targetId, 0x400, &reply) != 0 && reply.hit != 0) {
                        FollowNotify(a->targetId);
                    }
                } else if (SendMsg(a->targetId, 0x400, &reply) != 0 && reply.hit != 0) {
                    FollowHitMsg out;
                    memset(&out, 0, sizeof(out));
                    out.type = 0x6CA5F172;
                    out.damage = m->damage;
                    out.source = a->id;
                    out.self = a;
                    SendMsg(a->targetId, 0x407, &out);
                }
                return 1;
            }
        }
        break;
    case 0x6CA5F172:
        a->health -= m->damage;
        return 1;
    case 0x75715902:
        m->result = 1;
        for (i = 0; i < 8; i++) {
            if (node == sIdA[i]) {
                m->result = 0;
                if (b->a[i] < lbl_803C5158[i]) {
                    b->a[i] += m->damage;
                    if (b->field74 != -1) {
                        f32 limit = lbl_803C5158[i] - 1.0f;
                        b->a[i] = (b->a[i] < limit) ? b->a[i] : limit;
                    }
                    if (b->a[i] >= lbl_803C5158[i]) {
                        int all;
                        fn_802CB654(a, i);
                        all = 1;
                        for (j = 0; j < 8; j++) {
                            if (b->a[j] < lbl_803C5158[j]) {
                                all = 0;
                            }
                        }
                        if (all) {
                            ConditionUpdateBit(a->conditions, 0x24, 1);
                            b->hitTimer = lbl_804D3AF8;
                            b->field70 = 0.0f;
                        }
                    } else if (b->b[i] > lbl_804D3B00) {
                        b->b[i] = 0.0f;
                    }
                }
                break;
            }
        }
        break;
    }
    return 1;
}

// 0x802CB654: part `part` breaks off: swap its model node and start the three particle effects.
void fn_802CB654(Actor* a, int part) {
    static EmitterForce sForceA;
    static EmitterForce sForceB;
    StateBlock* b = a->block;
    FollowNodeQuery query;
    Mtx34 mtx;
    Vec3 dir;

    if (b->field74 != -1) {
        return;
    }
    b->field74 = part;
    b->field78 = 0.0f;
    ModelNodeSetup(a->model, sIdD[part], 1, 1);
    query.node = sIdB[part];
    SendMsg(a->id, 0x411, &query);
    ActorGetMatrix(&mtx, (Actor*)query.place);
    fn_800A025C(&dir, &mtx, 2);
    fn_8009F7A8(&mtx, &dir);
    FxStart(lbl_804D3B54, 0, 0);

    {
        EmitterDesc desc;
        desc.pos.x = mtx.m[9];
        desc.pos.y = mtx.m[10];
        desc.pos.z = mtx.m[11];
        BoneSetMatrix(desc.rot, &mtx);
        desc.f1c = 0;
        desc.f20 = 2;
        desc.f24 = 1.0f;
        desc.count = 1;
        desc.tex0 = lbl_804D3B3C;
        desc.alpha0 = 0xFF;
        desc.f6c = 20.0f;
        desc.f70 = 20.0f;
        desc.f74 = 14.615f;
        desc.f78 = 9.395f;
        desc.f7c = 0x1E;
        desc.f80 = 100.0f;
        desc.f84 = 1.0f;
        desc.f88 = 0x10;
        desc.f8c = 0.0f;
        desc.f90 = 1.0f;
        desc.f94 = 1428.0f;
        desc.f98 = 0;
        desc.f9c = 0;
        desc.fa4 = 0;
        desc.fac = 10.0f;
        desc.fb0 = 0.0f;
        desc.fb4 = 0.833f;
        desc.fb8 = 0.0f;
        desc.fbc = 0.0f;
        desc.fc0 = 0.0f;
        desc.fc4 = 0.167f;
        desc.fc8 = 0.833f;
        desc.color[0] = 0x73;
        desc.color[1] = 0x73;
        desc.color[2] = 0x73;
        desc.color[3] = 0xFF;
        desc.color[4] = 0x73;
        desc.color[5] = 0x73;
        desc.color[6] = 0x73;
        desc.color[7] = 0xFF;
        desc.fd4 = -1;
        desc.fd8 = -1;
        desc.fdc = 0;
        desc.fe0 = 0;
        desc.fe4 = 0;
        b->field7C = EmitterCreate(&desc);
        EmitterSetEnabled(b->field7C, 1);
    }
    {
        EmitterDesc desc;
        desc.pos.x = mtx.m[9];
        desc.pos.y = mtx.m[10];
        desc.pos.z = mtx.m[11];
        BoneSetMatrix(desc.rot, &mtx);
        desc.f1c = 0;
        desc.f20 = 2;
        desc.f24 = 1.0f;
        desc.count = 3;
        desc.tex0 = lbl_804D3B40;
        desc.alpha0 = 0xFF;
        desc.tex1 = lbl_804D3B44;
        desc.alpha1 = 0xFF;
        desc.tex2 = lbl_804D3B48;
        desc.alpha2 = 0xFF;
        desc.f6c = 20.0f;
        desc.f70 = 20.0f;
        desc.f74 = 25.175f;
        desc.f78 = 33.755f;
        desc.f7c = 0x3C;
        desc.f80 = 7.0f;
        desc.f84 = 1.0f;
        desc.f88 = 0x10;
        desc.f8c = 0.0f;
        desc.f90 = 1.0f;
        desc.f94 = 450.0f;
        desc.f98 = 0;
        desc.f9c = 1;
        desc.force = &sForceA;
        sForceA.pos.x = mtx.m[9];
        sForceA.pos.y = mtx.m[10];
        sForceA.pos.z = mtx.m[11];
        sForceA.f0c = -1.0f;
        sForceA.f10 = 0.0f;
        sForceA.f14 = 0.0f;
        sForceA.f18 = 0.0f;
        sForceA.f1c = 0;
        sForceA.f20 = 8.009f;
        sForceA.f24 = 0.0f;
        desc.fa4 = 0;
        desc.fac = 0.0f;
        desc.fb0 = 0.0f;
        desc.fb4 = 0.0f;
        desc.fb8 = 0.0f;
        desc.fbc = 0.0f;
        desc.fc0 = 0.0f;
        desc.fc4 = 0.0f;
        desc.fc8 = 0.0f;
        desc.color[0] = 0x96;
        desc.color[1] = 0xA0;
        desc.color[2] = 0x96;
        desc.color[3] = 0xFF;
        desc.color[4] = 0x96;
        desc.color[5] = 0xA0;
        desc.color[6] = 0x96;
        desc.color[7] = 0xFF;
        desc.fd4 = -1;
        desc.fd8 = -1;
        desc.fdc = 0;
        desc.fe0 = 0;
        desc.fe4 = 0;
        b->field80 = EmitterCreate(&desc);
        EmitterSetEnabled(b->field80, 1);
    }
    {
        EmitterDesc desc;
        desc.pos.x = mtx.m[9];
        desc.pos.y = mtx.m[10];
        desc.pos.z = mtx.m[11];
        BoneSetMatrix(desc.rot, &mtx);
        desc.f1c = 0;
        desc.f20 = 2;
        desc.f24 = 1.0f;
        desc.count = 3;
        desc.tex0 = lbl_804D3B40;
        desc.alpha0 = 0xFF;
        desc.tex1 = lbl_804D3B44;
        desc.alpha1 = 0xFF;
        desc.tex2 = lbl_804D3B48;
        desc.alpha2 = 0xFF;
        desc.f6c = 20.0f;
        desc.f70 = 20.0f;
        desc.f74 = 25.175f;
        desc.f78 = 33.755f;
        desc.f7c = 0x14;
        desc.f80 = 17.0f;
        desc.f84 = 1.0f;
        desc.f88 = 0x10;
        desc.f8c = 0.0f;
        desc.f90 = 1.0f;
        desc.f94 = 3984.0f;
        desc.f98 = 0;
        desc.f9c = 1;
        desc.force = &sForceB;
        sForceB.pos.x = mtx.m[9];
        sForceB.pos.y = mtx.m[10];
        sForceB.pos.z = mtx.m[11];
        sForceB.f0c = -1.0f;
        sForceB.f10 = 0.0f;
        sForceB.f14 = 0.0f;
        sForceB.f18 = 0.0f;
        sForceB.f1c = 0;
        sForceB.f20 = 12.253f;
        sForceB.f24 = 0.0f;
        desc.fa4 = 0;
        desc.fac = 0.0f;
        desc.fb0 = 0.0f;
        desc.fb4 = 0.0f;
        desc.fb8 = 0.0f;
        desc.fbc = 0.0f;
        desc.fc0 = 0.0f;
        desc.fc4 = 0.0f;
        desc.fc8 = 0.0f;
        desc.color[0] = 0x96;
        desc.color[1] = 0xA0;
        desc.color[2] = 0x96;
        desc.color[3] = 0xFF;
        desc.color[4] = 0x96;
        desc.color[5] = 0xA0;
        desc.color[6] = 0x96;
        desc.color[7] = 0xFF;
        desc.fd4 = -1;
        desc.fd8 = -1;
        desc.fdc = 0;
        desc.fe0 = 0;
        desc.fe4 = 0;
        b->field84 = EmitterCreate(&desc);
        EmitterSetEnabled(b->field84, 1);
    }
}
