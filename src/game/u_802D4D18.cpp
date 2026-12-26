// u_802D4D18.cpp: host-ride (rideable actor) behaviour helpers (0x802D4D18-0x802D77AC).
// Names are descriptive guesses; the code is matched against the retail DOL.
// Names are descriptive guesses; structure layouts come from retail offsets.

#include "game/types.h"
#include "game/string.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed int s32;
typedef float f32;
typedef double f64;

// From a shared header: the ghost actions (unused here). It opens this file's string pool at 0x8034C308 and its
// .data at 0x803C54D8; the file's own strings follow from +0x48.
struct RideActionEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

static RideActionEntry sActions[9] = {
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

extern "C" void* memcpy(void* dst, const void* src, u32 n);
extern "C" u8 __upper_map[];

// Engine/game helpers that are still placeholders in symbols.txt.
extern "C" int fn_800AFD20(void* obj);
extern "C" int fn_8003A1F0(int a, u32 b, int c);
extern "C" void fn_8003F15C(int b, int c, u32 d, void* e, int f, f32 a);
extern "C" void fn_8016F120(void* mgr, void* target);
extern "C" u32 fn_8008DCDC(u32 handle, int a, int b, int c);
extern "C" void fn_8008F4E8(u32 handle, int v);
extern "C" void fn_8008F378(u32 handle);
extern "C" void fn_8008F4EC(u32 handle, int v);
extern "C" void fn_800C5210(s32 id, s32 msg, void* arg);
extern "C" int fn_8016325C(void* stream);
extern "C" void fn_80162610(void* owner, void* stream, u32 msg);
extern "C" void fn_8028C188(void* dst, const void* src, u32 len);
extern "C" void fn_80037EC0(int model, int node, int on, int r, int g, int b, int a);
extern "C" int fn_8008EA9C(u32 handle, int a);
extern "C" int fn_8008E964(u32 handle);
extern "C" f32 fn_800A1394(f32 x);
void RideHostUpdate(void* argp);
extern "C" s32 lbl_804D3CF0;
extern "C" s32 lbl_804D3CF4;
extern "C" s32 lbl_804D3CF8;
extern "C" int fn_80212730(s32 entity);
extern "C" void fn_8008DE4C(s32 handle, int a, s32 b, int c);
extern "C" int fn_8008E7D0(void);
extern "C" void fn_8008F230(u32 handle, int a, int b, f32 v);
extern "C" void fn_80090974(u32 handle, int a, int b, f32 v, int c, u32 callback, void* owner);
extern "C" int fn_800A1BC8(u32 bank, u32 set, int anim, int frame, int a);
void VFree(void* p);
int Rand();
int AnimBankGetSetCount(int bank, int set, int anim);

// Named engine helpers (mangled names already exist in symbols.txt).
void ModelNodeSetup(int model, int node, int a, int b);
int ModelAnimate(int model, char* data, int i);
int ModelBoneName(int a, int b);
void ConditionSetBit(void* flags, int bit, int on);
int HasCondition(void* flags, int bit);
int MemFlagIsSet(void* flags, int bit);
void ActorPlayAnim(int id, u32 anim, int arg);
void RangeResetFields(void* argp);

struct PlaceF;
struct Actor;

void ActorGetMatrix(Mtx34* m, const Actor* a);
void BoneGetMatrix(Mtx34* m, void* bone);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void MtxGetEuler(Vec3* rot, const Mtx34* m);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void EulerNormalize(Vec3* out, Vec3* in);
void Vec3Set(Vec3* v, f32 x, f32 y, f32 z);
void ModelSetMatrix(int model, Mtx34* m, char* data);
int AnimApply(int handle, char* data, int anim, int arg);

// Placeholder engine helpers used by the per-frame pose update.
extern "C" void fn_800913EC(int handle, void* out, f32 v);
extern "C" f32 fn_800CC2D0(void* owner, int mode, void* a, void* b);
extern "C" void fn_800A0168(void* a, void* b);
extern "C" void fn_800A0030(void* out, void* mtx, void* in);
extern "C" void fn_8016D4EC(void* a, void* b);
extern "C" f32 fn_800E1020(void* v);
extern "C" void fn_800E1098(void* a, void* b, f32 f);

String operator+(const String& a, const String& b);

// 0x0C payload word: a float magnitude for damage events, a counter for the
// stream events (0x7102/0x7103).
union EventWord {
    s32 i;
    u32 u;
    f32 f;
};

// 0x08 payload word: a byte cursor for the stream events, an id otherwise.
union EventRef {
    u8* p;
    u32 u;
};

struct RideBehaviour;

// Animation delta block reached through RideActor::unk0F0 (only the translation is used here).
struct RideAnim {
    u8 unk00[0x10];
    float unk10;  // 0x10
    float unk14;  // 0x14
    float unk18;  // 0x18
};

// Entry of the per-behaviour-type table at 0x803C5664 (0x18 bytes each).
struct RideBehaviourType {
    u32 unk00;                                  // 0x00
    int  (*unk04)(void* owner);                 // 0x04
    int  (*unk08)(void* owner, int type);       // 0x08
    int  (*unk0C)(void* owner);                 // 0x0C
    u32 unk10;                                  // 0x10: message handler
    const char* name;                           // 0x14
};

// Per-actor behaviour data (RideActor::behaviour).
struct RideBehaviour {
    s32 type;              // 0x00  index into the 0x803C5664 table
    s32 unk04;             // 0x04  type-specific state (passed to the handlers)
    s32 unk08;             // 0x08  ride effect node/id
    s32 unk0C;             // 0x0C
    s32 unk10;             // 0x10
    f32 unk14;             // 0x14
    s32 lastPart;          // 0x18  part that broke most recently
    f32 value[19];         // 0x1C  part health [0..3], cooldowns [4..7],
                           //       respawn timers [8..18]
    u8  pad68[0x6C - 0x68];
    s32 unk6C;             // 0x6C
};

// Object at RideActor::state; it also holds the animation bank/set ids.
struct RideState {
    u8  pad00[0x8];
    f32 maxPitch;          // 0x08: limit of the pitch at owner +0x24C
    u8  pad0C[0x14 - 0xC];
    u32 unk14;             // 0x14  animation bank id
    u8  pad18[0x1C - 0x18];
    u32 unk1C;             // 0x1C  animation set id
    u8  pad20[0x30 - 0x20];
    s32 unk30;             // 0x30
    u8  pad34[0xC0 - 0x34];
    f32 turnRate;          // 0xC0: fastest turn, per second
};

// Host-ride actor. Every gap is padded to keep the retail offsets.
struct RideActor {
    u8  pad000[0x024];
    IVec3 cell;            // 0x024  fixed-point position (also passed to fn_8016F120)
    u8  pad030[0x38 - 0x30];
    s32 unk038;            // 0x038  entity id
    u8  pad03C[0x84 - 0x03C];
    Vec3 pos;              // 0x084  float world position
    u8  pad090[0xC4 - 0x090];
    RideState* state;      // 0x0C4
    u8  pad0C8[0xCC - 0x0C8];
    s32 model;             // 0x0CC  model instance
    s32 unk0D0;            // 0x0D0
    s32 unk0D4;            // 0x0D4
    u8  pad0D8[0x0F0 - 0x0D8];
    RideAnim* unk0F0;      // 0x0F0  model bone block
    u8  pad0F4[0x10C - 0x0F4];
    void (*unk10C)(void*); // 0x10C  per-type range field reset callback
    s32 unk110;            // 0x110
    u8  pad114[0x118 - 0x114];
    s32 unk118;            // 0x118
    u8  pad11C[0x134 - 0x11C];
    RideBehaviour* behaviour;  // 0x134
    f32 unk138;            // 0x138  per-frame fade step
    f32 unk13C;            // 0x13C
    u8  pad140[0x220 - 0x140];
    s32 unk220;            // 0x220
    u8  pad224[0x240 - 0x224];
    Vec3 moveDir;          // 0x240
    Vec3 rot;              // 0x24C  pitch, roll, yaw in radians
    u8  pad258[0x26C - 0x258];
    s32 unk26C;            // 0x26C
    u8  unk270[0x288 - 0x270];  // 0x270  condition/flag block
    s32 unk288;                 // 0x288  ride link word (0 = no ride target)
    u8  pad28C[0x5F0 - 0x28C];
    u32 unk5F0;                 // 0x5F0  ride stream state handle (0 = none)
    u8  unk5F4[0x894 - 0x5F4];  // 0x5F4  rest of the condition/flag block
    u8  stream[0x904 - 0x894];  // 0x894  ride state stream object
    f32 unk904;                 // 0x904
    u8  pad908[0x920 - 0x908];
    s16 unk920;                 // 0x920
    s16 unk922;                 // 0x922: the frame the model is moved on is unk920 - 1
};

// The condition block at +0x270 also holds the steering input.
struct RideInput {
    u8  pad00[0x14];
    f32 yaw;                    // 0x14
};

// Event structure handed to the actor's message handler.
struct RideEvent {
    RideActor* owner;      // 0x00
    s32 name;              // 0x04  event name hash
    EventRef ref;          // 0x08
    EventWord word;        // 0x0C
    s32 unk10;             // 0x10
    s32 unk14;             // 0x14
    u8  pad18[0x44 - 0x18];
    s32 bone;              // 0x44  model bone index
    u8  pad48[0x58 - 0x48];
    s32 unk58;             // 0x58
};

int RideEnterIdleType(void* argp);
int RideBehaviourSetIndex(void* argp, int value);
int RideStreamUpdateHandler(void* argp);
int RideHandleBehaviourMsg(int msg, void* argp);
int RideEnterIntactType(void* argp);
int RideStreamStateHandler(void* argp);
int RideEnterDamagedType(void* argp);
int RideUpdateAndGetType(void* argp);
int RideHostMsgHandler(int msg, void* argp);
int RideEnterBrokenType(void* argp);
int RideRefreshStreamState(void* argp);
int RideStartHandler(void* argp);
int RideBehaviourGetType(void* argp);

// Node and bone tables of the ride's parts (0x803C55B0), filled by RideInitBehaviour.
static s32 sNodeShow4[4] = {-1};      // node ids shown for the four primary parts
static s32 sNodeHide4[4] = {-1};      // node ids hidden when a primary part breaks
static s32 sBoneName[4] = {-1};       // primary part bone name hashes
static s32 sNodeName[11] = {-1};      // secondary part bone name hashes
static s32 sNodeShow[11] = {-1};      // node ids enabled when a part is intact
static s32 sNodeHide[11] = {-1};      // node ids enabled when a part breaks (-1: none)

// Behaviour types (0x803C5664).
static RideBehaviourType sTypes[6] = {
    { 0x3333CFE5, RideEnterIdleType, RideBehaviourSetIndex, RideStreamUpdateHandler, (u32)RideHandleBehaviourMsg, "" },
    { 0x002433D1, RideEnterIntactType, RideBehaviourSetIndex, RideStreamStateHandler, (u32)RideHandleBehaviourMsg, "" },
    { 0x806E6EB5, RideEnterDamagedType, RideBehaviourSetIndex, RideUpdateAndGetType, (u32)RideHostMsgHandler, "" },
    { 0x03E7CF0D, RideEnterBrokenType, RideBehaviourSetIndex, RideRefreshStreamState, (u32)RideHandleBehaviourMsg, "" },
    { 0x001FF464, RideStartHandler, RideBehaviourSetIndex, RideBehaviourGetType, (u32)RideHandleBehaviourMsg, "" },
};

extern "C" f32 lbl_804D3D04;
extern "C" f32 lbl_804D3D0C;
extern "C" f32 lbl_804D5808;
extern "C" void* lbl_804D3D10;
extern "C" void* lbl_804D3D14;
extern "C" void* lbl_804D3D18;

int RideApplyDamage(void* arg);

// 31-based hash of an upper-cased name string, as used by the name lookups.
static inline int RideToUpper(int c)
{
    if (c == -1) {
        return -1;
    }
    return __upper_map[(u8)c];
}

static inline u32 RideNameHash(const char* name)
{
    u32 hash;
    int i;

    if (name == 0) {
        return 0;
    }
    hash = 0;
    for (i = 0; name[i] != 0; i++) {
        hash *= 31;
        hash += (u8)RideToUpper(name[i]);
    }
    hash %= 0xFFFFFFFF;
    return hash;
}

// Consumes the block tag from the event's byte buffer and checks it. Retail sets a 1/0 result and tests it
// again after the branch: an inline.
static inline int RideReadTag(RideEvent* e)
{
    if (e->word.i < 4) {
        return 0;
    }
    u8* p = e->ref.p;
    e->word.i += 4;
    e->name -= 4;
    e->ref.p += 4;
    if (*(u32*)p == RideNameHash("[FCOSVE]")) {
        return 1;
    }
    return 0;
}

// Actor message handler. Message ids are engine event codes; the 0x71xx pair
// streams the behaviour block in and out of a byte buffer.
// Debug text of the state-name query. Inline: retail's three String slots ascend in construction order
// (name 0xC, suffix 0x20, sum 0x34), the layout of an inlined function's locals.
static inline void RideDescribeState(RideEvent* e, RideBehaviour* beh)
{
    String name(sTypes[beh->type].name);
    String suffix("\n");
    const String& text = name + suffix;

    fn_8028C188(&e->word, text.mData, text.mLength);
}

int RideEventHandler(int msg, void* argp)
{
    RideActor* a;
    RideEvent* e = (RideEvent*)argp;

    switch (msg) {
    case 0xC06: {
        a = e->owner;
        RideBehaviour* beh = a->behaviour;
        if (e->word.i != a->unk038) {
            return 1;
        }
        switch (e->name) {
        case -0x30FB04BF:
            if (beh->value[10] > 0.0f) {
                ModelNodeSetup(a->model, sNodeShow[2], 1, 1);
            }
            if (beh->value[11] > 0.0f) {
                ModelNodeSetup(a->model, sNodeShow[3], 1, 1);
            }
            fn_8016F120(lbl_804D3D18, &a->cell);
            break;
        case 0x119A6C2D:
            ModelNodeSetup(a->model, sNodeShow[2], 0, 1);
            ModelNodeSetup(a->model, sNodeShow[3], 0, 1);
            break;
        case 0x1B83833F:
            if ((fn_8008DCDC(a->unk0D4, 0, 0, 0) & 0x10) != 0) {
                if (a->unk220 == 4) {
                    a->unk220 = 0;
                }
                ConditionSetBit(a->unk270, 0xD, 0);
                if (HasCondition(a->unk270, 0xC) != 0) {
                    ConditionSetBit(a->unk270, 0xC, 0);
                    ConditionSetBit(a->unk270, 0xE, 1);
                    fn_8008F4E8(a->unk0D4, 0);
                    fn_8008F378(a->unk0D4);
                    fn_8008F4EC(a->unk0D4, 0);
                }
            }
            break;
        }
        fn_800C5210(a->unk038, 0xC06, e);
        return 1;
    }
    case 0x7102: {
        RideBehaviour* beh = e->owner->behaviour;
        if (beh != 0) {
            if (e->name < 0x74) {
                e->unk10 = 0;
                return 1;
            }
            u32 hash = RideNameHash("[FCOSVE]");
            memcpy(e->ref.p, &hash, 4);
            e->word.i += 4;
            e->name -= 4;
            e->ref.p += 4;
            memcpy(e->ref.p, beh, 0x70);
            e->word.i += 0x70;
            e->name -= 0x70;
            e->ref.p += 0x70;
            return 1;
        }
        return 1;
    }
    case 0x7103: {
        RideBehaviour* beh = e->owner->behaviour;
        if (beh != 0) {
            if (e->word.i < 0x74) {
                e->unk10 = 0;
                return 1;
            }
            if (!RideReadTag(e)) {
                return 1;
            }
            memcpy(beh, e->ref.p, 0x70);
            e->word.i -= 0x70;
            e->ref.p += 0x70;
            return 1;
        }
        return 1;
    }
    case 0x803: {
        RideBehaviour* beh = e->owner->behaviour;
        if (beh != 0) {
            sTypes[beh->type].unk04(e->owner);
        }
        return 0;
    }
    case 0x41D: {
        RideBehaviour* beh = e->owner->behaviour;
        switch (e->name) {
        case -0x5CF85AE8:
            beh->unk6C = e->word.i;
            break;
        }
        return 0;
    }
    case 0x41E: {
        RideBehaviour* beh = e->owner->behaviour;
        switch (e->name) {
        case -0x527A8906: {
            RideDescribeState(e, beh);
            return 0;
        }
        }
        return 0;
    }
    case 0x407:
        return RideApplyDamage(e);
    case 0: {
        a = e->owner;
        a->unk13C = 0.0f;
        int h = fn_800AFD20(a);
        int anim = ModelAnimate(a->model, 0, 0);
        int r = fn_8003A1F0(h, (u32)a->unk0F0, anim);
        fn_8003F15C(h, r, a->unk0D0, &e->unk10, 0, 1.0f);
        return 1;
    }
    }
    return 0;
}

// Part damage event (0x407): looks the hit bone up in the part name tables,
// drains that part's health and breaks the part when it reaches zero.
int RideApplyDamage(void* argp)
{
    RideEvent* e = (RideEvent*)argp;
    RideActor* a = e->owner;
    RideBehaviour* beh = a->behaviour;
    
    if (MemFlagIsSet(a->unk270, 10)) {
        return 1;
    }
    if (beh->type == 2) {
        return 1;
    }
    if (e->unk14 == 0x20EE36) {
        return 1;
    }

    int bone = ModelBoneName(a->model, e->bone);

    // Primary parts: health drains while the actor is still mobile.
    for (int i = 0; i < 4; i++) {
        if (bone != sBoneName[i]) {
            continue;
        }
        if (beh->value[i] <= 0.0f) {
            break;
        }
        if (i == 2 && (beh->value[0] > 0.0f || beh->value[1] > 0.0f)) {
            break;
        }
        if (i == 3 && beh->value[2] > 0.0f) {
            break;
        }
        if (beh->unk6C != 0) {
            f32 v = beh->value[i] - lbl_804D3D04;
            if (e->word.f > v) {
                e->word.f = v > 0.0f ? v : 0.0f;
            }
        }
        beh->value[i] -= e->word.f;
        if ((int)(e->ref.u >> 24) == 2 &&
            beh->value[4 + i] < lbl_804D3D0C - lbl_804D5808) {
            beh->value[4 + i] = lbl_804D3D0C;
        }
        if (beh->value[i] <= 0.0f) {
            ConditionSetBit(a->unk270, 4, 1);
            a->unk904 -= 0.334f * (f32)a->state->unk30;
            beh->lastPart = i;
            if (i == 0) {
                ActorPlayAnim(a->unk038, 0x452BE671, e->ref.u);
            } else if (i == 1) {
                ActorPlayAnim(a->unk038, 0xB6FDA8FA, e->ref.u);
            } else if (i == 2) {
                ActorPlayAnim(a->unk038, 0x93C25FA2, e->ref.u);
            } else if (i == 3) {
                ActorPlayAnim(a->unk038, 0xAE7A5E2B, e->ref.u);
            }
        }
        fn_8016F120(lbl_804D3D10, &a->cell);
        return 1;
    }

    // Secondary parts: timers count down to the part coming back.
    for (int i = 0; i < 11; i++) {
        if (bone != sNodeName[i]) {
            continue;
        }
        if (beh->value[8 + i] <= 0.0f) {
            break;
        }
        beh->value[8 + i] -= e->word.f;
        if (beh->value[8 + i] <= 0.0f) {
            ModelNodeSetup(a->model, sNodeShow[i], 0, 1);
            if (sNodeHide[i] != -1) {
                ModelNodeSetup(a->model, sNodeHide[i], 1, 1);
            }
        }
        return 1;
    }

    fn_8016F120(lbl_804D3D14, &a->cell);
    e->unk58 = 1;
    return 1;
}

// The step limiters of RideHostUpdate: retail uses the same branch shape for the blend factor and the pitch,
// in both halves of the function.
static inline f32 RideClamp(f32 v, f32 lo, f32 hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Per-frame update of the four primary part visuals: toggles each part's node,
// fades a part out while its respawn timer runs down and drives the behaviour
// type state machine (enter type 3, idle, then update/transition).
int RideUpdatePartVisuals(void* argp)
{
    if (argp == 0) {
        return 0;
    }
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;
    int next;

    for (int i = 0; i < 4; i++) {
        if (beh->value[i] <= 0.0f) {
            ModelNodeSetup(a->model, sNodeShow4[i], 0, 1);
        }
        if (i == 3) {
            if (beh->value[2] > 0.0f || beh->value[3] <= 0.0f) {
                ModelNodeSetup(a->model, sNodeShow4[i], 0, 1);
            } else {
                ModelNodeSetup(a->model, sNodeShow4[i], 1, 1);
            }
        }
        if (beh->value[i + 4] > 0.0f) {
            f32 t = RideClamp(3.0f * (beh->value[i + 4] / lbl_804D3D0C), 0.0f, 1.0f);
            u8 shade = (u8)(s32)(255.0f * (1.0f - fn_800A1394(9e+01f * t)));
            fn_80037EC0(a->model, sNodeShow4[i], 1, 0xFF, shade, shade, 0xFF);
            beh->value[i + 4] -= a->unk138;
            if (beh->value[i + 4] <= 0.0f) {
                fn_80037EC0(a->model, sNodeShow4[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
                ModelNodeSetup(a->model, sNodeHide4[i], 0, 1);
            }
        }
    }

    if (HasCondition(a->unk270, 9) != 0 && beh->type != 3 && beh->type != 4) {
        sTypes[beh->type].unk08(a, 3);
        sTypes[3].unk04(a);
    }

    if (HasCondition(a->unk270, 0x1C) != 0 ||
        fn_8008EA9C(a->unk0D4, 0) == 0 || fn_8008EA9C(a->unk0D4, 0) == 2) {
        if (HasCondition(a->unk270, 0xD) == 0 && HasCondition(a->unk270, 9) == 0 &&
            HasCondition(a->unk270, 0xA) == 0 && HasCondition(a->unk270, 0xB) == 0) {
            sTypes[beh->type].unk04(a);
        }
        if (HasCondition(a->unk270, 0x1C) != 0 && HasCondition(a->unk270, 0xD) != 0 &&
            fn_8008E964(a->unk0D4) != 0) {
            ConditionSetBit(a->unk270, 0x1C, 0);
            ConditionSetBit(a->unk270, 0x1D, 1);
        }
    }

    if (a->unk220 == 4) {
        RideHostUpdate(a);
        next = beh->type;
    } else {
        next = sTypes[beh->type].unk0C(a);
    }
    if (next != beh->type) {
        if (sTypes[beh->type].unk08(a, next) != 0) {
            sTypes[next].unk04(a);
        }
    }
    return 1;
}

// Releases the actor's behaviour block and clears the cached pointer.
void RideFreeBehaviour(void* argp)
{
    RideActor* a = (RideActor*)argp;
    a->unk110 = 0;
    VFree(a->behaviour);
    a->behaviour = 0;
}

// Helpers used by the behaviour setup below.
void* VAlloc(int size);
extern "C" void* memset(void* dst, int c, u32 n);
u32 AssetFind(u32 group, u32 id);
void* FxFind(const char* name);
extern "C" void fn_800CDD10(void* owner);
extern "C" void fn_80090634(int handle, int a, int b, int c);
extern "C" void fn_800CB8BC(void* owner, void* state, int arg, int param);
extern "C" f32 lbl_804D3D08;

// Allocates the actor's behaviour block, looks up the part/bone tables and
// seeds the part health, cooldown timers and node visibility.
void RideInitBehaviour(void* arg0, void* argp)
{
        RideActor* a = (RideActor*)argp;

    if (a == 0) {
        return;
    }
    a->unk110 = (s32)RideUpdatePartVisuals;
    a->unk118 = (s32)fn_800CDD10;

    RideBehaviour* beh = (RideBehaviour*)VAlloc(0x70);
    if (beh == 0) {
        a->behaviour = 0;
        return;
    }
    memset(beh, 0, 0x70);
    a->behaviour = beh;

    if (HasCondition(a->unk270, 10) != 0 || a->unk904 <= 0.0f) {
        beh->type = 3;
        beh->unk04 = 4;
    } else {
        beh->type = 0;
        beh->unk04 = 0;
    }

    // Primary part node ids (shown while intact, hidden once broken).
    sNodeShow4[0] = (s32)AssetFind(0xD9044CBB, 0xA05ECF4F);
    sNodeShow4[1] = (s32)AssetFind(0xD9044CBB, 0xA05ECF55);
    sNodeShow4[2] = (s32)AssetFind(0xD9044CBB, 0x9FAF456B);
    sNodeShow4[3] = (s32)AssetFind(0xD9044CBB, 0x40C493BD);
    sNodeHide4[0] = (s32)AssetFind(0xD9044CBB, 0x84EE32BE);
    sNodeHide4[1] = (s32)AssetFind(0xD9044CBB, 0xC2539644);
    sNodeHide4[2] = (s32)AssetFind(0xD9044CBB, 0xB0BCA3DA);
    sNodeHide4[3] = (s32)AssetFind(0xD9044CBB, 0xB0BCA3DA);

    // Part bone name hashes.
    sBoneName[0] = (s32)AssetFind(0xF1754BF2, 0xA05ECF4F);
    sBoneName[1] = (s32)AssetFind(0xF1754BF2, 0xA05ECF55);
    sBoneName[2] = (s32)AssetFind(0xF1754BF2, 0x9FAF456B);
    sBoneName[3] = (s32)AssetFind(0xF1754BF2, 0x40C493BD);

    // Secondary part bone name hashes.
    sNodeName[0] = (s32)AssetFind(0xF1754BF2, 0x43340A56);
    sNodeName[1] = (s32)AssetFind(0xF1754BF2, 0xBCCEA45C);
    sNodeName[2] = (s32)AssetFind(0xF1754BF2, 0xD5650569);
    sNodeName[3] = (s32)AssetFind(0xF1754BF2, 0xD565056F);
    sNodeName[4] = (s32)AssetFind(0xF1754BF2, 0x83ED00BC);
    sNodeName[5] = (s32)AssetFind(0xF1754BF2, 0x83ED00BD);
    sNodeName[6] = (s32)AssetFind(0xF1754BF2, 0x83ED00BE);
    sNodeName[7] = (s32)AssetFind(0xF1754BF2, 0x63E20FC6);
    sNodeName[8] = (s32)AssetFind(0xF1754BF2, 0x63E20FC7);
    sNodeName[9] = (s32)AssetFind(0xF1754BF2, 0x63E20FC8);
    sNodeName[10] = (s32)AssetFind(0xF1754BF2, 0x63E20FC9);

    // Secondary part node ids: shown while intact, hidden once broken.
    sNodeShow[0] = (s32)AssetFind(0xD9044CBB, 0x43340A56);
    sNodeShow[1] = (s32)AssetFind(0xD9044CBB, 0xBCCEA45C);
    sNodeShow[2] = (s32)AssetFind(0xD9044CBB, 0xD5650569);
    sNodeShow[3] = (s32)AssetFind(0xD9044CBB, 0xD565056F);
    sNodeShow[4] = (s32)AssetFind(0xD9044CBB, 0x83ED00BC);
    sNodeShow[5] = (s32)AssetFind(0xD9044CBB, 0x83ED00BD);
    sNodeShow[6] = (s32)AssetFind(0xD9044CBB, 0x83ED00BE);
    sNodeShow[7] = (s32)AssetFind(0xD9044CBB, 0x63E20FC6);
    sNodeShow[8] = (s32)AssetFind(0xD9044CBB, 0x63E20FC7);
    sNodeShow[9] = (s32)AssetFind(0xD9044CBB, 0x63E20FC8);
    sNodeShow[10] = (s32)AssetFind(0xD9044CBB, 0x63E20FC9);

    sNodeHide[0] = (s32)AssetFind(0xD9044CBB, 0x75C15C70);
    sNodeHide[1] = (s32)AssetFind(0xD9044CBB, 0x90E5D9F6);
    for (int i = 2; i < 11; i++) {
        sNodeHide[i] = -1;
    }

    lbl_804D3D10 = FxFind("Impact_Truck");
    lbl_804D3D14 = FxFind("Impact_NoDamage");
    lbl_804D3D18 = FxFind("Truck_Horn");

    f32 health = -1.0f;
    for (int i = 0; i < 4; i++) {
        beh->value[4 + i] = health;
        ModelNodeSetup(a->model, sNodeHide4[i], 0, 1);
    }

    beh->value[0] = 8e+02f;
    beh->value[1] = 8e+02f;
    beh->value[2] = 4e+02f;
    beh->value[3] = 8e+02f;

    for (int i = 0; i < 11; i++) {
        beh->value[8 + i] = lbl_804D3D08;
        if (sNodeHide[i] != -1) {
            ModelNodeSetup(a->model, sNodeHide[i], 0, 1);
        }
    }

    beh->unk14 = 0.0f;
    ConditionSetBit(a->unk270, 1, 1);
    fn_80090634(a->unk0D4, 0, 0, 0);
}

// Behaviour message handler: switch-type events run the per-type enter/exit
// handlers, the impact events forward to the shared collision routine.
int RideHandleBehaviourMsg(int msg, void* argp)
{
    if (argp == 0) {
        return 0;
    }

    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    switch (msg) {
    case 0x1B83833F:
        sTypes[beh->type].unk08((RideActor*)argp, beh->unk04);
        sTypes[beh->unk04].unk04((RideActor*)argp);
        break;
    case 0x04A5C9FC:
    case 0x00239807:
    case 0x46341C3A:
        fn_800CB8BC(a, a->state, beh->unk0C, a->unk26C);
        break;
    }
    return 1;
}

// Second behaviour message handler of the host-ride actor: runs the
// per-type switch handlers for the 0x1B83833F event, re-sends the switch event
// once the streaming ride state reports it is ready, and forwards the
// collision events to the shared impact routine.
int RideHostMsgHandler(int msg, void* argp)
{
    RideActor* a = (RideActor*)argp;

    if (a == 0) {
        return 0;
    }
    RideBehaviour* beh = a->behaviour;

    switch (msg) {
    case 0x1B83833F:
        sTypes[beh->type].unk08(a, beh->unk04);
        sTypes[beh->unk04].unk04(a);
        if (fn_8016325C(a->stream) != 0) {
            fn_80162610(a, a->stream, 0x1B83833F);
        }
        break;
    case 0x20EE36:
    case 0xF829DB93:
        if (fn_8016325C(a->stream) == 4) {
            fn_80162610(a, a->stream, 0x20EE36);
        } else if (fn_8016325C(a->stream) == 5) {
            fn_80162610(a, a->stream, 0xF829DB93);
        }
        break;
    case 0x04A5C9FC:
    case 0x00239807:
    case 0x46341C3A:
        fn_800CB8BC(a, a->state, beh->unk0C, a->unk26C);
        break;
    }
    return 1;
}

// Sets the behaviour's type-specific state word and clears the actor's
// "busy" condition bit; used as a per-type handler entry.
int RideBehaviourSetIndex(void* argp, int value)
{
    RideActor* a = (RideActor*)argp;
    a->behaviour->unk04 = value;
    ConditionSetBit(a->unk270, 0, 0);
    return 1;
}

// Returns the behaviour's type index (the first word of the behaviour block).
int RideBehaviourGetType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    return a->behaviour->type;
}

// Refreshes the ride behaviour: when no ride a->stream state exists yet, or the
// entity reports a valid ride target, the per-frame ride update runs; the
// behaviour's type index is returned either way.
int RideRefreshStreamState(void* argp)
{
    RideBehaviour* beh;
    RideActor* a = (RideActor*)argp;

    beh = a->behaviour;
    if (a->unk5F0 == 0 || fn_80212730(a->unk038) != -1) {
        RideHostUpdate(a);
    }
    return beh->type;
}

// Runs the per-frame ride update and returns the behaviour's type index.
int RideUpdateAndGetType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    RideHostUpdate(a);
    return beh->type;
}

// Per-frame ride a->stream handler: refreshes the ride update, re-sends the
// switch event while the a->stream reports it is still starting up, and reports
// 0 (no ride target), 2 (condition reached) or the behaviour type.
int RideStreamStateHandler(void* argp)
{
    RideBehaviour* beh = ((RideActor*)argp)->behaviour;
    RideActor* a = (RideActor*)argp;

    RideHostUpdate(a);
    if (fn_8016325C(a->stream) == 6) {
        fn_80162610(a, a->stream, 0xE6B71BCC);
        fn_80162610(a, a->stream, 0x1B83833F);
    } else if (fn_8016325C(a->stream) == 7) {
        fn_80162610(a, a->stream, 0x968CBE3D);
        fn_80162610(a, a->stream, 0x1B83833F);
    }
    if (a->unk288 == 0) {
        return 0;
    }
    if (HasCondition(a->unk270, 4) != 0) {
        ConditionSetBit(a->unk270, 4, 0);
        return 2;
    }
    return beh->type;
}

// Refreshes the ride a->stream, forwards its startup/end events, then reports 1
// while a ride target is linked and the behaviour type otherwise.
int RideStreamUpdateHandler(void* argp)
{
    RideBehaviour* beh = ((RideActor*)argp)->behaviour;
    RideActor* a = (RideActor*)argp;

    RideHostUpdate(a);
    if (fn_8016325C(a->stream) == 6) {
        fn_80162610(a, a->stream, 0xE6B71BCC);
        fn_80162610(a, a->stream, 0x1B83833F);
    } else if (fn_8016325C(a->stream) == 7) {
        fn_80162610(a, a->stream, 0x968CBE3D);
        fn_80162610(a, a->stream, 0x1B83833F);
    }
    if (a->unk288 != 0) {
        return 1;
    }
    return beh->type;
}

// Starts the ride: installs the range-field reset callback, sets the behaviour
// type, restarts the ride effect, and queues the ride animation once.
int RideStartHandler(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    a->unk10C = RangeResetFields;
    beh->type = 4;
    beh->unk04 = 4;
    if (a->unk5F0 == 0 || fn_80212730(a->unk038) != -1) {
        fn_8008DE4C(a->unk0D4, 0, beh->unk08, 0x18);
    }
    if (HasCondition(a->unk270, 10) == 0) {
        ConditionSetBit(a->unk270, 10, 1);
        ActorPlayAnim(a->unk038, 0xDC04E3D5, a->unk038);
    }
    return 1;
}

// Plays an animation set of the current behaviour type (a random one when idx is out of range). Retail repeats
// this block, with its own null test, in the four type enters below: an inline.
static inline void RidePlayTypeAnim(RideActor* a, int idx)
{
    if (a != 0) {
        RideBehaviour* b = a->behaviour;
        if (HasCondition(a->unk270, 0xC) != 0) {
            ConditionSetBit(a->unk270, 0xC, 0);
            ConditionSetBit(a->unk270, 0xE, 1);
            fn_8008F4E8(a->unk0D4, 0);
            fn_8008F378(a->unk0D4);
            fn_8008F4EC(a->unk0D4, 0);
        }
        int count = AnimBankGetSetCount(a->state->unk14, a->state->unk1C, sTypes[b->type].unk00);
        if (count != 0) {
            if (idx < 0 || idx >= count) {
                idx = Rand() % count;
            }
            int anim = fn_800A1BC8(a->state->unk14, a->state->unk1C, sTypes[b->type].unk00, idx, 0);
            if (fn_8008E7D0() != 0) {
                ConditionSetBit(a->unk270, 0x1C, 0);
                if (HasCondition(a->unk270, 0xE) != 0 || anim == b->unk08) {
                    fn_8008F230(a->unk0D4, 0, 0, 0.0f);
                    ConditionSetBit(a->unk270, 0xE, 0);
                } else {
                    fn_8008F230(a->unk0D4, 0, 1, 1.5e+02f);
                }
                fn_80090974(a->unk0D4, 0, anim, 1.0f, 9, sTypes[b->type].unk10, a);
                b->unk08 = anim;
            }
        }
    }
}

// Enters the "broken" behaviour type (3): flags the actor as destroyed, then
// picks and plays one of the animation sets of that behaviour type.
int RideEnterBrokenType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    beh->type = 3;
    beh->unk04 = 4;
    a->unk220 = 0;
    ConditionSetBit(a->unk270, 0, 1);
    ConditionSetBit(a->unk270, 9, 1);
    if (a->unk5F0 == 0 || fn_80212730(a->unk038) != -1) {
        RidePlayTypeAnim(a, -1);
    }
    return 1;
}

// Enters the "damaged" behaviour type (2): flags the actor as hurt, then
// re-plays the animation set it used last (a random one if that is stale).
int RideEnterDamagedType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    beh->type = 2;
    beh->unk04 = 1;
    RidePlayTypeAnim(a, beh->lastPart);
    return 1;
}

// Enters the "intact" behaviour type (1): picks the fade-in value once, selects
// the animation index from the actor's damage distance and plays the set.
extern "C" f32 lbl_804D3CFC;
extern "C" f32 lbl_804D3D00;
extern "C" int rand(void);

// Random value in 0..1 (the same inline as in the sibling units).
static inline float RandUnit() { return (float)rand() / 32767.0f; }

int RideEnterIntactType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    if (beh->type != 1) {
        beh->unk14 = (lbl_804D3D00 - lbl_804D3CFC) * RandUnit() + lbl_804D3CFC;
    }
    beh->type = 1;
    beh->unk04 = 1;

    int idx;
    if (a->unk904 < 0.34f * a->state->unk30) {
        idx = 2;
    } else if (a->unk904 < 0.67f * a->state->unk30) {
        idx = 1;
    } else {
        idx = 0;
    }

    RidePlayTypeAnim(a, idx);
    return 1;
}

// Enters the idle behaviour type (0): clears the actor's busy bit, then picks
// and plays a random animation set of the type.
int RideEnterIdleType(void* argp)
{
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    ConditionSetBit(a->unk270, 0, 1);
    beh->type = 0;
    beh->unk04 = 0;

    RidePlayTypeAnim(a, -1);
    return 1;
}

// Per-frame ride pose/physics update: turns by the steering input, follows the animation and writes the
// resulting matrix back to the model.
void RideHostUpdate(void* argp) {
    RideActor* a = (RideActor*)argp;
    RideBehaviour* beh = a->behaviour;

    if (a->unk0F0 != 0) {
        PlaceF place;
        Vec3 face;
        Vec3 vel;

        fn_800913EC(a->unk0D4, &vel, a->unk138);
        if (a->unk922 == a->unk920 - 1) {
            int frame = ModelAnimate(a->model, (char*)a->unk0F0, 1);

            AnimApply(a->unk0D4, (char*)a->unk0F0, frame, a->unk0D0);
        }
        if (!HasCondition(a->unk270, 0xD) && !HasCondition(a->unk270, 0xC)) {
            PlaceF turn;

            if (a->unk922 == a->unk920 - 1) {
                f32 height = fn_800CC2D0(a, 0, &beh->unk0C, &beh->unk10);

                if (height != -999999.0f) {
                    a->pos.z = height + (a->unk0F0)->unk18;
                }
            }
            a->cell.z = a->pos.z;
            RideAnim* anim = a->unk0F0;
            anim->unk10 = 0.0f;
            anim->unk14 = 0.0f;
            anim->unk18 = 0.0f;

            f32 yaw = ((RideInput*)a->unk270)->yaw;
            f32 blend = RideClamp((__fabsf(yaw) - lbl_804D3CF4) / (lbl_804D3CF8 - lbl_804D3CF4), 0.0f, 1.0f);
            f32 rate = blend * (a->state->turnRate - lbl_804D3CF0) + lbl_804D3CF0;

            if (yaw > 1.1920929e-7f) {
                f32 step = rate * a->unk138 / 1000.0f;
                step = step < yaw ? step : yaw;
                a->rot.z += step;
            } else if (yaw < -1.1920929e-7f) {
                f32 step = -(rate * a->unk138 / 1000.0f);
                step = step > yaw ? step : yaw;
                a->rot.z += step;
            }
            f32 limit = a->state->maxPitch;
            a->rot.x = RideClamp(a->rot.x, -limit, limit);
            if (HasCondition(a->unk270, 0)) {
                f32 perSecond;

                ActorGetMatrix((Mtx34*)&turn, (Actor*)a);
                fn_800A0168(&turn, &turn);
                fn_800A0030(&vel, &turn, &vel);
                a->moveDir.x = vel.x;
                a->moveDir.y = vel.y;
                a->moveDir.z = vel.z;
                a->moveDir.z = 0.0f;
                perSecond = 1000.0f / a->unk138;
                a->moveDir.x *= perSecond;
                a->moveDir.y *= perSecond;
                a->moveDir.z *= perSecond;
            }
            f32 speed = fn_800E1020(&a->moveDir);
            fn_8016D4EC(&a->moveDir, &a->rot);
            fn_800E1098(&a->moveDir, &a->moveDir, speed);
            EulerNormalize(&a->rot, &a->rot);
            Vec3Set(&face, a->rot.z, 0.0f, 0.0f);
            EulerNormalize(&face, &face);
            MtxSetEuler((Mtx34*)&place, &face);
            place.pos.x = a->cell.x;
            place.pos.y = a->cell.y;
            place.pos.z = a->cell.z;
            PlacementToMatrix((Mtx34*)a, &place);
            ActorGetMatrix((Mtx34*)&turn, (Actor*)a);
            fn_800A0168(&turn, &turn);
            vel.y = 0.0f;
            vel.z = 0.0f;
            fn_800A0030(&vel, &turn, &vel);
            place.pos.x += vel.x;
            place.pos.y += vel.y;
            place.pos.z += vel.z;
            if (a->unk922 == a->unk920 - 1) {
                ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->unk0F0);
            }
        } else if (HasCondition(a->unk270, 0xC)) {
            if (a->unk922 == a->unk920 - 1) {
                fn_800CC2D0(a, 1, &beh->unk0C, &beh->unk10);
            }
            if (fn_8008EA9C(a->unk0D4, 0)) {
                if (HasCondition(a->unk270, 0xC)) {
                    BoneGetMatrix((Mtx34*)&place, (void*)a->unk0F0);
                    MtxGetEuler(&a->rot, (Mtx34*)&place);
                    PlacementToMatrix((Mtx34*)a, &place);
                    RideAnim* anim = a->unk0F0;
                    a->pos.x = anim->unk10;
                    a->pos.y = anim->unk14;
                    a->pos.z = anim->unk18;
                    anim = a->unk0F0;
                    a->cell.x = anim->unk10;
                    a->cell.y = anim->unk14;
                    a->cell.z = anim->unk18;
                } else {
                    Vec3Set(&face, a->rot.z, 0.0f, 0.0f);
                    EulerNormalize(&face, &face);
                    MtxSetEuler((Mtx34*)&place, &face);
                    place.pos.x = a->cell.x;
                    place.pos.y = a->cell.y;
                    place.pos.z = a->cell.z;
                    PlacementToMatrix((Mtx34*)a, &place);
                }
            }
            if (a->unk922 == a->unk920 - 1) {
                ModelSetMatrix(a->model, 0, (char*)a->unk0F0);
            }
        } else {
            PlaceF turn2;

            a->rot.x = 0.0f;
            if (a->unk922 == a->unk920 - 1) {
                f32 height = fn_800CC2D0(a, 0, &beh->unk0C, &beh->unk10);

                if (height != -999999.0f) {
                    a->pos.z = height + (a->unk0F0)->unk18;
                    (a->unk0F0)->unk18 = 0.0f;
                }
            }
            a->cell.z = a->pos.z;

            f32 yaw = ((RideInput*)a->unk270)->yaw;
            f32 blend = RideClamp((__fabsf(yaw) - lbl_804D3CF4) / (lbl_804D3CF8 - lbl_804D3CF4), 0.0f, 1.0f);
            f32 rate = blend * (a->state->turnRate - lbl_804D3CF0) + lbl_804D3CF0;

            if (yaw > 1.1920929e-7f) {
                f32 step = rate * a->unk138 / 1000.0f;
                step = step < yaw ? step : yaw;
                a->rot.z += step;
            } else if (yaw < -1.1920929e-7f) {
                f32 step = -(rate * a->unk138 / 1000.0f);
                step = step > yaw ? step : yaw;
                a->rot.z += step;
            }
            f32 limit = a->state->maxPitch;
            a->rot.x = RideClamp(a->rot.x, -limit, limit);
            ActorGetMatrix((Mtx34*)&turn2, (Actor*)a);
            fn_800A0168(&turn2, &turn2);
            fn_800A0030(&vel, &turn2, &vel);
            a->pos.x += vel.x;
            a->pos.y += vel.y;
            a->pos.z += vel.z;
            a->cell.x = a->pos.x;
            a->cell.y = a->pos.y;
            a->cell.z = a->pos.z;
            RideAnim* anim = a->unk0F0;
            anim->unk10 = 0.0f;
            anim->unk14 = 0.0f;
            anim->unk18 = 0.0f;
            Vec3Set(&face, a->rot.z, 0.0f, 0.0f);
            EulerNormalize(&face, &face);
            MtxSetEuler((Mtx34*)&place, &face);
            place.pos.x = a->cell.x;
            place.pos.y = a->cell.y;
            place.pos.z = a->cell.z;
            PlacementToMatrix((Mtx34*)a, &place);
            ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->unk0F0);
        }
    }
}
