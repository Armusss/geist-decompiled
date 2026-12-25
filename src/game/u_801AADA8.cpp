// u_801AADA8.cpp: the "FSHSVE" actor: message handler, update, follow states and visuals (0x801AADA8-0x801AE50C).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
#include "game/string.h"

// From a shared header: names of the ghost actions (the table itself is unused here; its strings open the
// unit's .rodata pool).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN", "",
};

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef long s32;

struct ZoneList {
    u8 unk00[0x38];              // 0x00
};

// Follow target as seen by the aim code: three integer coordinates at 0x24.
struct FollowTarget {
    u8 unk00[0x24];              // 0x00
    s32 unk24;                   // 0x24
    s32 unk28;                   // 0x28
    s32 unk2C;                   // 0x2C
    u8 unk30[0x38 - 0x30];       // 0x30
    s32 unk38;                   // 0x38
};

class Owner {
public:
    u8 unk00[0x24];              // 0x00
};

// State block hung off Actor::unk130.  The lazily hashed type name is "[FSHSVE]".
struct FSHSVE {
    s32 unk00;                   // 0x00 state index
    float unk04;                 // 0x04
    s32 unk08;                   // 0x08
    float unk0C;                 // 0x0C
    float unk10;                 // 0x10
    float unk14;                 // 0x14
    float unk18;                 // 0x18
    float unk1C;                 // 0x1C
    s32 unk20;                   // 0x20
    u32 unk24;                   // 0x24 flags
    float unk28;                 // 0x28
    float unk2C;                 // 0x2C blend
    s32 unk30;                   // 0x30
    s32 unk34;                   // 0x34
    float unk38;                 // 0x38
    float unk3C;                 // 0x3C
};

// One of the actor's four follow slots (at +0x144, 0x28 bytes each).
struct FollowSlotState {
    u32 flags;
    u8 unk04[0x10];
    u32 condition;
    u8 unk18[0x10];
};

class Actor : public Owner {
public:
    u8 unk24[0x38 - 0x24];       // 0x24
    s32 unk38;                   // 0x38 object id
    u8 unk3C[0x84 - 0x3C];       // 0x3C
    Vec3 unk84;                  // 0x84 position
    u8 unk90[0xC4 - 0x90];       // 0x90
    void* unkC4;                 // 0xC4
    u8 unkC8[0xCC - 0xC8];       // 0xC8
    int unkCC;                   // 0xCC model handle
    int unkD0;                   // 0xD0
    u8 unkD4[0xE8 - 0xD4];       // 0xD4
    void* unkE8;                 // 0xE8
    u8 unkEC[0xF0 - 0xEC];       // 0xEC
    int unkF0;                   // 0xF0
    u8 unkF4[0xFC - 0xF4];       // 0xF4
    void (*unkFC)();             // 0xFC behaviour callback
    u8 unk100[0x104 - 0x100];    // 0x100
    void (*unk104)();            // 0x104 destroy callback
    u8 unk108[0x10C - 0x108];    // 0x108
    void (*unk10C)(void*);       // 0x10C update callback
    u8 unk110[0x130 - 0x110];    // 0x110
    FSHSVE* unk130;              // 0x130
    u8 unk134[4];                // 0x134
    float unk138;                // 0x138
    float unk13C;                // 0x13C
    u8 unk140[0x144 - 0x140];    // 0x140
    FollowSlotState slot[4];     // 0x144
    u8 unk1E4[0x21C - 0x1E4];    // 0x1E4
    s32 unk21C;                  // 0x21C queued state
    s32 unk220;                  // 0x220 follow mode
    u8 unk224[0x22C - 0x224];    // 0x224
    s32 unk22C;                  // 0x22C follow target id
    u8 unk230[0x268 - 0x230];    // 0x230
    s32 unk268;                  // 0x268
    s32 unk26C;                  // 0x26C
    u8 unk270[0x288 - 0x270];    // 0x270
    s32 unk288;                  // 0x288
    u8 unk28C[0x2B4 - 0x28C];    // 0x28C
    Vec3 unk2B4;                 // 0x2B4 follow probe point
    u8 unk2C0[0x2C4 - 0x2C0];    // 0x2C0
    s32 unk2C4;                  // 0x2C4
    u8 unk2C8[0x604 - 0x2C8];    // 0x2C8
    void (*unk604)();            // 0x604 message callback
    u8 unk608[0x658 - 0x608];    // 0x608
    ZoneList unk658;             // 0x658
    u8 unk690[0x894 - 0x690];    // 0x690
    u8 unk894[0x8B2 - 0x894];    // 0x894
    u16 unk8B2;                  // 0x8B2
    u16 unk8B4;                  // 0x8B4
    u8 unk8B6[0x8F8 - 0x8B6];    // 0x8B6
    int unk8F8;                  // 0x8F8
    float unk8FC;                // 0x8FC
    float unk900;                // 0x900
    float unk904;                // 0x904
    u8 unk908[0x91C - 0x908];    // 0x908
    float unk91C;                // 0x91C
};

typedef int (*StateFn)(Actor*);

// Per-state descriptor table at lbl_803AAD30, 16 bytes per entry.
struct StateEntry {
    StateFn unk00;               // 0x00
    StateFn unk04;               // 0x04
    StateFn unk08;               // 0x08
    const char* unk0C;           // 0x0C
};

int FSHSVEClearStateAndAbort(Actor* actor);
int FSHSVEFollowStateValid(void);
int FSHSVEFollowCheckTarget(void* owner);
int FollowStateStart(Actor* actor);
int FollowOffsetInit(Actor* actor);
int FSHSVEFollowRetargetUpdate(void* owner);
int FSHSVEStateTwoEnter(Actor* actor);
int FSHSVEStateAbortExit(Actor* actor);
int FSHSVEFollowTargetUpdate(void* owner);
int FSHSVEResetRangeState(Actor* actor);
int FSHSVEDetachExitState(Actor* actor);
int FSHSVEFollowAbortState(Actor* actor);
int FSHSVEFollowExitState(Actor* actor);
int FSHSVEFollowBegin(void* owner);
bool FSHSVEFollowReset(void* owner);
int FSHSVEFollowProcess(void* owner);
int FSHSVEFollowSelectTarget(void* owner);
int FSHSVEFollowAbort(Actor* actor);
int FSHSVEFollowUpdate(void* owner);

StateEntry lbl_803AAD30[] = {
    { FSHSVEClearStateAndAbort, (StateFn)FSHSVEFollowStateValid, (StateFn)FSHSVEFollowCheckTarget, "" },
    { FollowStateStart, FollowOffsetInit, (StateFn)FSHSVEFollowRetargetUpdate, "" },
    { FSHSVEStateTwoEnter, FSHSVEStateAbortExit, (StateFn)FSHSVEFollowTargetUpdate, "" },
    { FSHSVEResetRangeState, FSHSVEDetachExitState, (StateFn)FSHSVEFollowTargetUpdate, "" },
    { FSHSVEFollowAbortState, FSHSVEFollowExitState, (StateFn)FSHSVEFollowTargetUpdate, "" },
    { (StateFn)FSHSVEFollowBegin, (StateFn)FSHSVEFollowReset, (StateFn)FSHSVEFollowProcess, "" },
    { (StateFn)FSHSVEFollowSelectTarget, FSHSVEFollowAbort, (StateFn)FSHSVEFollowUpdate, "" },
};
extern unsigned char __upper_map[];

// Tunables of this file: sound handles, scale and fade times, then the tint colours that FSHSVEVisualUpdate
// blends between.
int lbl_804D30B8 = -1;
int lbl_804D30BC = -1;
int lbl_804D30C0 = -1;
int lbl_804D30C4 = -1;
float lbl_804D30C8 = 15.0f;
float lbl_804D30CC = 5.0f;
float lbl_804D30D0 = 6000.0f;
int lbl_804D30D4 = 3000;
int lbl_804D30D8 = 2000;
int lbl_804D30DC = 6000;
int lbl_804D30E0 = 4000;
int lbl_804D30E4 = 8000;
int lbl_804D30E8 = 2500;
int lbl_804D30EC = 1000;
int lbl_804D30F0 = 500;
float lbl_804D30F4 = 0.4f;
float lbl_804D30F8 = 400.0f;
int lbl_804D30FC = -800;
int lbl_804D3100 = 250;
int lbl_804D3104 = 20;
int lbl_804D3108 = 80;
int lbl_804D310C = 50;
int lbl_804D3110 = -100;
int lbl_804D3114 = 255;
int lbl_804D3118 = 255;
int lbl_804D311C = 255;
int lbl_804D3120 = 200;
float gPulseRateA = 0.01f;
float gPulseRateB = 0.1f;
int lbl_804D312C = -200;
int lbl_804D3130 = 200;
int lbl_804D3134 = 50;
int lbl_804D3138 = 150;
int lbl_804D313C = 10;
int lbl_804D3140 = -500;
int lbl_804D3144 = 255;
int lbl_804D3148 = 255;
int lbl_804D314C = 255;
int lbl_804D3150 = 50;
float lbl_804D3154 = 600.0f;
int lbl_804D3158 = -100;
int lbl_804D315C = 255;
int lbl_804D3160 = 255;
int lbl_804D3164 = 255;
int lbl_804D3168 = 200;
int lbl_804D316C = -600;
int lbl_804D3170 = 250;
int lbl_804D3174 = 20;
int lbl_804D3178 = 80;
int lbl_804D317C = 50;

extern int OwnerId(Owner* owner);
extern int ActorPlayAnim(int owner, u32 anim, int arg);
extern void* FollowGetTargetObj(void* follow);
extern void FollowSetTargetObj(void* follow, void* target);
extern int HasCondition(void* cond, int bit);
extern void ConditionSetBit(void* cond, int bit, int value);

extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void* memcpy(void* dst, const void* src, u32 size);
extern "C" int rand(void);
extern "C" int fn_80049940(void);
extern "C" int fn_80019F88(int* args, Actor* actor);
extern "C" int fn_801625C8(Actor* actor, void* data, int msg, int* args);
extern "C" void fn_80162658(Actor* actor, void* data);
extern "C" void fn_8029B070(Actor* actor, u32 msg);
extern "C" int fn_8016F120(int id, void* handle);
extern "C" void fn_8016EEF4(int handle);
extern "C" void fn_8016EDD8(int handle, void* handle2);
extern "C" int fn_800BEF9C(int id);
extern "C" int fn_800BAF40(void* actor);
extern "C" void fn_800C99E8(Actor* actor, unsigned char frameA, unsigned char frameB, int lo, int hi, float span);
extern "C" float fn_802A2080(void);
extern "C" void fn_8028C188(void* dst, char* data, int length);
extern "C" void fn_8028C258(void* dst, const char* str);
int FSHSVEVisualUpdate(int* args);
int FSHSVETargetFollowCheck(int* args);
int FSHSVEPickNextState(void* owner);
extern "C" void fn_800C9B68(void);
extern "C" void fn_800C9C68(Actor* actor);
int UpdateFSHSVE(void* owner);
int FSHSVEFrameUpdate(void* owner);
int FSHSVEZoneNodeProbe(int node, Owner* owner, int* out);
bool FSHSVETargetBlocksFollow(Actor* actor, u32 targetId);

// Shared runtime helpers (C++ mangled names in the retail binary).
void* VAlloc(int size);
void VFree(void* p);
void ConditionUpdateBit(void* cond, int bit, int value);
u32 AssetFind(u32 asset, u32 kind);
int FxFind(const char* name);

// Case folding and hashing of a type name; retail keeps the two-level shape of the other message handlers.
static inline int NameToUpper(int c)
{
    if (c == -1) {
        return -1;
    }
    return __upper_map[(u8)c];
}

static inline u32 NameHash(const char* name)
{
    u32 hash;
    int i;

    if (name == 0) {
        return 0;
    }
    hash = 0;
    for (i = 0; name[i] != 0; i++) {
        hash *= 31;
        hash += (u8)NameToUpper(name[i]);
    }
    hash %= 0xffffffff;
    return hash;
}

// Name is a descriptive guess: message handler for the "[FSHSVE]" actor state block.
// Consumes the save tag from the message's byte buffer and checks it. Retail sets a 1/0 result and tests it
// again after the branch: an inline.
static inline int ReadSaveTag(int* args)
{
    if (args[3] < 4) {
        return 0;
    }
    u32* p = (u32*)args[2];
    args[3] += 4;
    args[1] -= 4;
    args[2] += 4;
    if (*p == NameHash("[FSHSVE]")) {
        return 1;
    }
    return 0;
}

// The message handler's cases. Each reads the actor from the message again (retail keeps it in r30 for them and has the
// handler's own copy in r3 for the default case) and their locals lie on the stack case by case, the last case lowest:
// inlines, like the cases of fn_802C9818 (u_802C9818) and HostBehQuery (u_802DB9D0).
static inline int FshsveQuery(int* args)
{
    Actor* actor = (Actor*)args[0];
    args[1] = OwnerId(actor);
    args[3] = actor->unk904 > 0.0f ? 1 : 0;
    ((float*)args)[4] = 1.0f;
    ((float*)args)[5] = 1.0f;
    args[6] = fn_80049940() == 0 ? 2 : 3;
    args[7] = 0;
    return 1;
}

static inline int FshsveSave(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    if (st != 0) {
        if (args[1] < 0x44) {
            args[4] = 0;
            return 1;
        }
        u32 hash = NameHash("[FSHSVE]");
        memcpy((void*)args[2], &hash, 4);
        args[3] += 4;
        args[1] -= 4;
        args[2] += 4;
        memcpy((void*)args[2], st, 0x40);
        args[3] += 0x40;
        args[1] -= 0x40;
        args[2] += 0x40;
        return 1;
    }
    return 1;
}

static inline int FshsveLoad(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    if (st != 0) {
        if (args[3] < 0x44) {
            args[4] = 0;
            return 1;
        }
        if (!ReadSaveTag(args)) {
            return 1;
        }
        memcpy(st, (void*)args[2], 0x40);
        args[3] -= 0x40;
        args[2] += 0x40;
    }
    return 1;
}

static inline int FshsveCommand(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    if (fn_80019F88(args, actor) != 0) {
        return 1;
    }
    switch (args[1]) {
    case 0x356c05f2:
        if (args[3] != 0) {
            st->unk24 |= 4;
        } else {
            st->unk24 &= ~4;
        }
        return 1;
    case (int)0x8f9d80ce:
        if (args[3] != 0) {
            st->unk24 |= 8;
            st->unk38 = lbl_804D30F8;
        } else {
            st->unk24 &= ~8;
            st->unk38 = lbl_804D3154;
        }
        break;
    }
    return 0;
}

static inline int FshsveInfo(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    switch (args[1]) {
    case (int)0x832df50a:
        args[3] = lbl_804D30B8;
        return 1;
    case (int)0xad8576fa: {
        int* reply;
        {
            String name(lbl_803AAD30[st->unk00].unk0C);
            String newline("\n");
            const String& text = name + newline;
            reply = &args[3];
            fn_8028C188(reply, text.mData, text.mLength);
        }
        if (st->unk24 & 4) {
            fn_8028C258(reply, "Stand Attack\n");
        }
        return 0;
    }
    case 0x2eaa5f62:
        args[3] = actor->unk91C > 1.0f ? 1 : 0;
        return 1;
    case 0x356c05f2:
        if (st->unk24 & 4) {
            args[3] = 1;
        } else {
            args[3] = 0;
        }
        return 1;
    }
    return 0;
}

// Reports the played animation to the object that asked for it. Inline: retail loads both ids before the test.
static inline void FshsveReply(int to, int id, int anim)
{
    if (to != -1) {
        int info[4];
        info[1] = anim;
        info[2] = id;
        info[3] = 0xaf699ed0;
        SendMsg(to, 0xc14, info);
    }
}

static inline int FshsveAnim(int* args)
{
    Actor* actor = (Actor*)args[0];
    if (ActorPlayAnim(OwnerId(actor), (u32)args[3], args[2]) != 0) {
        return 1;
    }
    switch (args[3]) {
    case 0x272cac: {
        int anim = ActorPlayAnim(actor->unk38, 0xdc35206a, args[2]);
        FshsveReply(args[2], actor->unk38, anim);
        return 1;
    }
    }
    return 0;
}

static inline int FshsveNotify(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    switch (args[3]) {
    case 0x2efc66ca:
        st->unk14 = 0.0f;
        actor->unk91C = 1.0f;
        return 0;
    }
    return 0;
}

static inline int FshsveHit(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    switch (args[5]) {
    case 0x2efc66ca:
        st->unk2C = 0.0f;
        actor->unk91C = 1.0f;
        return 0;
    case (int)0xb9fc42f5:
        ((float*)args)[3] *= lbl_804D30F4;
        return 0;
    }
    return 0;
}

int HandleFSHSVEMessages(int msg, int* args)
{
    Actor* actor = (Actor*)args[0];

    switch (msg) {
    case 0x400:
        return FshsveQuery(args);
    case 0:
        return FSHSVEVisualUpdate(args);
    case 0x7102:
        return FshsveSave(args);
    case 0x7103:
        return FshsveLoad(args);
    case 0x41d:
        return FshsveCommand(args);
    case 0x41e:
        return FshsveInfo(args);
    case 0x40a:
        return FSHSVETargetFollowCheck(args);
    case 0x408:
        break;
    case 0x409:
        return FshsveAnim(args);
    case 0xc14:
        return FshsveNotify(args);
    case 0x407:
        return FshsveHit(args);
    }
    return fn_801625C8(actor, actor->unk894, msg, args) != 0;
}

// Random value 0..1 (the same helper as in u_80064FD4, u_800D32E8 and u_802317E4).
static inline float RandUnit() { return (float)rand() / 32767.0f; }

// Name is a descriptive guess: per-frame update of the "[FSHSVE]" actor state block.
int UpdateFSHSVE(void* owner)
{
    if (owner == 0) {
        return 0;
    }

    Actor* actor = (Actor*)owner;
    FSHSVE* st = actor->unk130;
    fn_800C99E8(actor, 0x4b, 0x96, 0, 2, 10.0f);

    int info[7];
    Actor* target = (Actor*)FollowGetTargetObj(actor->unk270);
    if (target != 0) {
        SendMsg(target->unk38, 0x400, info);
    } else {
        info[6] = 2;
    }

    float delta = actor->unk138 / actor->unk91C;
    delta = delta / fn_802A2080();

    if (st->unk14 < lbl_804D30D0) {
        st->unk2C = 0.0f;
        st->unk14 += delta;
    }

    if (st->unk1C > 0.0f) {
        st->unk1C -= delta;
        if (info[6] & 2) {
            if (st->unk1C <= 0.0f) {
                st->unk2C = 1.0f;
            } else {
                st->unk2C = 0.0f;
            }
        }
    }

    float ratio;
    float fadeTime;
    float riseTime;
    if (fn_802A2080() < 1.0f) {
        ratio = (actor->unk91C - 1.0f) / (lbl_804D30C8 - 1.0f);
        if (st->unk20 == 0) {
            st->unk28 = (float)(lbl_804D30E4 - lbl_804D30E0) *
                            RandUnit() +
                        (float)lbl_804D30E0;
        }
        fadeTime = st->unk28;
        riseTime = (float)lbl_804D30E8;
    } else {
        ratio = (actor->unk91C - 1.0f) / (lbl_804D30CC - 1.0f);
        fadeTime = (float)lbl_804D30D4;
        riseTime = (float)lbl_804D30D8;
    }

    if (st->unk24 & 2) {
        st->unk2C -= delta / fadeTime;
        if (st->unk2C <= 0.0f) {
            FSHSVE* other = actor->unk130;
            fn_8029B070(actor, 0x3c72b83);
            if (other->unk24 & 2) {
                other->unk24 &= ~2;
                other->unk30 = fn_8016F120(lbl_804D30C0, actor->unk24);
                if (other->unk34 != -1) {
                    fn_8016EEF4(other->unk34);
                    other->unk34 = -1;
                }
                other->unk38 = lbl_804D3154;
            }
        }
    } else {
        if (st->unk2C < 1.0f) {
            st->unk2C += delta / riseTime;
            st->unk2C = st->unk2C < 1.0f ? st->unk2C : 1.0f;
        }
    }

    if (st->unk24 & 2) {
        if (ratio < 1.0f) {
            ratio += delta / (float)lbl_804D30EC;
            ratio = ratio < 1.0f ? ratio : 1.0f;
        }
    } else {
        if (ratio > 0.0f) {
            ratio -= delta / (float)lbl_804D30F0;
            ratio = ratio > 0.0f ? ratio : 0.0f;
        }
    }

    float blend = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);

    if (fn_802A2080() < 1.0f) {
        actor->unk91C = blend * (lbl_804D30C8 - 1.0f) + 1.0f;
    } else {
        actor->unk91C = blend * (lbl_804D30CC - 1.0f) + 1.0f;
    }

    if (st->unk38 > 0.0f) {
        st->unk38 -= delta;
    }
    st->unk3C += actor->unk138;
    if (st->unk34 != -1) {
        fn_8016EDD8(st->unk34, actor->unk24);
    }

    if (HasCondition(actor->unk270, 10) || HasCondition(actor->unk270, 11)) {
        fn_80162658(actor, actor->unk894);
        FSHSVE* other = actor->unk130;
        fn_8029B070(actor, 0x3c72b83);
        if (other->unk24 & 2) {
            other->unk24 &= ~2;
            other->unk30 = fn_8016F120(lbl_804D30C0, actor->unk24);
            if (other->unk34 != -1) {
                fn_8016EEF4(other->unk34);
                other->unk34 = -1;
            }
            other->unk38 = lbl_804D3154;
        }
        return 1;
    }

    int count = fn_800BEF9C(actor->unk2C4);
    if (actor->unk268 > count) {
        actor->unk268 = fn_800BEF9C(actor->unk2C4);
    }
    if (fn_800BAF40(owner) == -1) {
        actor->unk288 = 0;
        actor->unk26C = 0;
    }

    int result = lbl_803AAD30[st->unk00].unk08(actor);
    fn_80162658(actor, actor->unk894);
    if (result != 0) {
        int newState = FSHSVEPickNextState(actor);
        if (newState != st->unk00 && lbl_803AAD30[st->unk00].unk04(actor) != 0) {
            lbl_803AAD30[newState].unk00(actor);
            ConditionSetBit(actor->unk270, 0x40, 0);
            ConditionSetBit(actor->unk270, 0x41, 0);
            ConditionSetBit(actor->unk270, 0x43, 0);
            ConditionSetBit(actor->unk270, 0x42, 0);
        }
    }

    if (info[6] & 2) {
        st->unk20 = 0;
    } else {
        st->unk20 = 1;
    }
    return 1;
}

// Name is a descriptive guess: tears down the "[FSHSVE]" actor state block.
void FSHSVEBlockFree(Actor* actor)
{
    fn_800C9B68();
    VFree(actor->unk130);
    actor->unk130 = 0;
    actor->unk104 = 0;
}

// Name is a descriptive guess: allocates and initialises the "[FSHSVE]"
// actor state block, its callbacks and the shared fx handles.
void FSHSVEBlockInit(Actor* actor)
{
    FSHSVE* st;
    u32 result;

    actor->unk104 = (void (*)())UpdateFSHSVE;
    st = (FSHSVE*)VAlloc(0x40);
    if (st == 0) {
        actor->unk130 = 0;
        return;
    }

    actor->unk130 = st;
    actor->unkFC = (void (*)())FSHSVEFrameUpdate;
    actor->unk604 = (void (*)())FSHSVETargetBlocksFollow;
    actor->unk91C = 1.0f;

    st->unk00 = 0;
    st->unk04 = 0.0f;
    st->unk08 = 0;
    st->unk0C = 0.0f;
    st->unk10 = 0.0f;
    st->unk24 = 0;
    st->unk2C = 0.0f;
    st->unk30 = -1;
    st->unk34 = -1;
    st->unk14 = 3.4028235e+38f;
    st->unk1C = -1.0f;
    st->unk20 = 0;
    st->unk28 = (float)lbl_804D30DC;

    ConditionUpdateBit(actor->unk270, 6, 1);
    ConditionUpdateBit(actor->unk270, 0x22, 1);

    result = AssetFind(0xF1754BF2, 0x21C5E0);
    lbl_804D30B8 = result;
    lbl_804D30BC = FxFind("dashin");
    lbl_804D30C0 = FxFind("dashout");
    lbl_804D30C4 = FxFind("SH_Move");

    fn_800C9C68(actor);
}

extern "C" int fn_800B26B8(void* actor);
extern "C" int fn_800B22F8(Actor* actor, int idx);
extern "C" int fn_800B1EF4(Actor* actor, int idx);
extern "C" int fn_800B261C(Actor* actor, int idx, int* out);
extern "C" u32 fn_800B1ED4(Actor* actor, int idx);
extern "C" void fn_800B1F20(Actor* actor, int idx);
extern "C" void fn_800B2418(float time, Actor* actor, int idx);
extern "C" void fn_800B1AB8(float time, Actor* actor, int idx, int flag);
extern "C" int fn_8029B3B0(Actor* actor, u32 msg);
extern "C" void fn_800BC56C(Actor* actor, void* target);
extern "C" void fn_800A7B08(void* cond, int bit, int value);
extern "C" void fn_800BBCA8(Actor* actor);
extern "C" void fn_800C748C(void* actor);

// Follow-state helpers used by the "[FSHSVE]" second follow update.
extern "C" int fn_800B2454(Actor* actor, int idx);
extern float OwnerValue(Owner* owner, Vec3* target);
extern int RangeIsIdle(void* follow);
extern void FollowSetTargetVec(void* follow, Vec3* target);
extern void OwnerSlotGetPosition(int owner, int slot, float* pos);
extern int FollowLineCheckSweep(void* owner, float* out);
extern int MemFlagIsSet(void* cond, int bit);
extern void RangeResetPending(void* follow);
extern float OwnerValue(Owner* owner, void* target);
extern int FollowLineCheckActorDist(void* actor, void* target, float dist);
extern float ActorAimAngleToPos(void* obj, Vec3* pos);
extern void TalkPlay(void* owner, int id);
typedef int (*ZoneWalkFn)(u32, u32, float, int);
extern void ZoneWalkNodes(ZoneList* list, ZoneWalkFn cb, int arg);
extern "C" int fn_80162940(void* handle, int flag);
extern "C" int fn_8016325C(void* handle);
extern "C" void fn_80162610(Actor* actor, void* handle, int value);
extern "C" void fn_800CCA88(Actor* actor, s32* out);
extern "C" int fn_800BF2D0(Vec3* pos);
extern "C" void fn_800E1098(Vec3* out, const Vec3* in, float length);
extern "C" float fn_800E1020(Vec3* vec);
extern "C" int fn_800BB218(Actor* actor, s32 id, Vec3* from, Vec3* to,
                           Actor* owner, float* outDist, int* outA, int* outB,
                           float scale);
extern "C" void fn_800BAFF8(Actor* actor, Vec3* vec, int a, int b, Vec3* other,
                            float f1, float f2);
extern "C" void fn_800BC5A8(Actor* actor, Vec3* vec);
extern "C" float fabsf(float);

// Whether the actor's state allows the sound loop to start: not yet running, the armed value `want`
// is set, and no blocking condition.
static inline int FshCanStartLoop(Actor* actor, float want)
{
    if ((actor->unk130->unk24 & 2) == 0 && want == actor->unk130->unk2C &&
        HasCondition(actor->unk270, 9) == 0 && HasCondition(actor->unk270, 10) == 0 &&
        fn_8029B3B0(actor, 0x3c72b83) != 0) {
        return 1;
    }
    return 0;
}

static inline void FshStartLoop(Actor* actor)
{
    FSHSVE* s = actor->unk130;

    if ((s->unk24 & 2) == 0 && s->unk2C == 1.0f && fn_8029B3B0(actor, 0x3c72b83) != 0) {
        s->unk24 |= 2;
        s->unk30 = fn_8016F120(lbl_804D30BC, actor->unk24);
        if (s->unk34 == -1) {
            s->unk34 = fn_8016F120(lbl_804D30C4, actor->unk24);
        }
        s->unk38 = lbl_804D30F8;
    }
}

// Name is a descriptive guess: follow-target update of the "[FSHSVE]" actor state.
int FSHSVEFollowUpdate(void* owner)
{
    Actor* actor = (Actor*)owner;
    if (actor == 0) {
        return 0;
    }

    FSHSVE* st = actor->unk130;
    void* target = FollowGetTargetObj(actor->unk270);
    int kind = fn_800B26B8(actor);

    if (target == 0) {
        ConditionUpdateBit(actor->unk270, 4, 0);
        return 1;
    }

    if (kind <= 1) {
        fn_800B22F8(actor, kind);
        if (fn_800B1EF4(actor, kind) == 0) {
            Actor* curTarget;
            fn_800B261C(actor, kind, (int*)&curTarget);
            u32 flags = fn_800B1ED4(actor, kind);
            if (flags & 0x200) {
                st->unk2C = 1.0f;
            }
            if (target != 0 && target != curTarget) {
                fn_800B1F20(actor, kind);
                fn_800B2418(15000.0f, actor, kind);
                fn_800B1AB8(-1.0f, actor, kind, 1);
            }
        }
    } else {
        Actor* curTarget;
        if (fn_800B261C(actor, kind, (int*)&curTarget) != 0 &&
            curTarget == target) {
            fn_800B1F20(actor, kind);
        } else if (fn_800B1EF4(actor, kind) == 0) {
            return 1;
        }
    }

    int msg[8];
    SendMsg(((Actor*)target)->unk38, 0x400, msg);

    if ((msg[6] & 2) == 0) {
        if (st->unk20 == 0 && (st->unk24 & 2) == 0) {
            st->unk2C = 1.0f;
        }

        if (FshCanStartLoop(actor, 1.0f)) {
            FshStartLoop(actor);
        }
    }

    if (FollowLineCheckActorDist(actor, target, 1.0f) != 0) {
        return 1;
    }
    if (fn_800BAF40(actor) == -1) {
        fn_800BC56C(actor, target);
        if (fn_800BAF40(actor) != -1) {
            actor->unk288 = 3;
        } else {
            actor->unk288 = 0;
            return 1;
        }
    }
    return 0;
}

// Name is a descriptive guess: aborts the "[FSHSVE]" follow state.
int FSHSVEFollowAbort(Actor* actor)
{
    fn_800BBCA8(actor);
    return 1;
}

// Name is a descriptive guess: selects and stores the follow target for the
// "[FSHSVE]" actor state.
int FSHSVEFollowSelectTarget(void* owner)
{
    if (owner == 0) {
        return 0;
    }

    Actor* actor = (Actor*)owner;
    FSHSVE* st = actor->unk130;
    st->unk00 = 6;
    ConditionUpdateBit(actor->unk270, 3, 1);

    int kind = fn_800B26B8(owner);
    if (kind == 4) {
        return 0;
    }

    void* target;
    fn_800B261C(actor, kind, (int*)&target);
    if (target == 0) {
        return 0;
    }

    FollowSetTargetObj(actor->unk270, target);
    fn_800BC56C(actor, target);
    actor->unk288 = 3;
    return 1;
}

// Counts the talk timer down and plays line 5 or 6 when it runs out, depending on what the zone walk found.
// Inline: retail tests the actor for null again here although FSHSVEFollowProcess already did.
static inline void FshTalkUpdate(Actor* actor)
{
    if (actor == 0) {
        return;
    }

    FSHSVE* st = actor->unk130;
    st->unk04 -= actor->unk138;
    if (st->unk04 <= 0.0f) {
        int found = 0;
        ZoneWalkNodes(&actor->unk658, (ZoneWalkFn)FSHSVEZoneNodeProbe, (int)&found);
        if (found != 0) {
            TalkPlay((void*)OwnerId(actor), 6);
        } else {
            TalkPlay((void*)OwnerId(actor), 5);
        }
        st->unk04 = 0.0f;
    }
}

// Name is a descriptive guess: second per-frame follow update of the "[FSHSVE]"
// actor state (target re-acquisition, approach start, aim and talk triggers).
int FSHSVEFollowProcess(void* owner)
{
    Actor* actor = (Actor*)owner;
    int msg[8];
    Vec3 aim;
    Vec3 delta;
    Actor* curTarget;
    int outA;
    int outB;
    float outDist;

    if (actor == 0) {
        return 0;
    }

    FSHSVE* st = actor->unk130;
    Actor* target = (Actor*)FollowGetTargetObj(actor->unk270);

    if (target == 0 ||
        (actor->unk604 != 0 &&
         ((int (*)(Actor*, int))actor->unk604)(actor, target->unk38) == 0)) {
        RangeResetPending(actor->unk270);
        return 1;
    }
    if (MemFlagIsSet(actor->unk270, 5) != 0) {
        return 1;
    }

    int kind = fn_800B26B8(actor);
    if (kind != 4) {
        if (fn_800B1EF4(actor, kind) == 0) {
            if (fn_800B1ED4(actor, kind) & 0x200) {
                st->unk2C = 1.0f;
            }
            fn_800B261C(actor, kind, (int*)&curTarget);
            fn_800B22F8(actor, kind);
            if (curTarget != 0 && fn_800B22F8(actor, kind) <= 1) {
                fn_800B2418(15000.0f, actor, kind);
                fn_800B1F20(actor, kind);
                fn_800B1AB8(-1.0f, actor, kind, 1);
                FollowSetTargetObj(actor->unk270, curTarget);
            }
        } else {
            if (fn_800B2454(actor, kind) != 0) {
                return 1;
            }
            fn_800B2418(15000.0f, actor, kind);
        }
    }

    SendMsg(target->unk38, 0x400, msg);

    if (msg[6] & 2) {
        FshTalkUpdate(actor);
    }

    if (OwnerValue(actor, target) > (float)*(int*)((u8*)actor->unkC4 + 0xC8) ||
        FollowLineCheckActorDist(actor, target, 0.8f) == 0) {
        return 1;
    }

    float thrA;
    float thrB;

    if ((msg[6] & 2) == 0) {
        if (st->unk20 == 0 && (st->unk24 & 2) == 0) {
            st->unk2C = 1.0f;
            if (FshCanStartLoop(actor, 1.0f)) {
                FshStartLoop(actor);
            }
        }

        thrA = 1.0f;
        thrB = -1.0f;
        if (FshCanStartLoop(actor, thrA)) {
            FshStartLoop(actor);
        }
    } else {
        st->unk1C = 5000.0f;
        thrA = -1.0f;
        thrB = 1.0f;
        if (FshCanStartLoop(actor, thrB)) {
            FshStartLoop(actor);
        }
    }

    if (thrA <= 0.0f) {
        fn_8029B070(actor, 0x73B1E248);
    }
    if (thrB <= 0.0f) {
        fn_8029B070(actor, 0x86A69297);
    }

    st->unk18 -= actor->unk138;

    if (fn_80162940(actor->unk894, 2) != 0 &&
        fn_80162940(actor->unk894, 8) != 0 &&
        thrB >= RandUnit() &&
        fn_8029B3B0(actor, 0x86A69297) != 0 && actor->unk288 == 0) {
        float angle = ActorAimAngleToPos(target, &actor->unk84);
        if (__fabsf(angle) < 90.0f || (st->unk18 -= actor->unk138) <= 0.0f) {
            if (fn_8029B3B0(actor, 0x86A69297) != 0) {
                st->unk18 = 3750.0f;
                fn_80162610(actor, actor->unk894, 2);
            }
        }
    } else if (fn_80162940(actor->unk894, 1) != 0 &&
               fn_80162940(actor->unk894, 4) != 0 &&
               thrA >= RandUnit() &&
               fn_8029B3B0(actor, 0x73B1E248) != 0) {
        fn_80162610(actor, actor->unk894, 1);
    }

    if ((st->unk24 & 4) == 0 && fn_8016325C(actor->unk894) != 5) {
        if (fn_80162940(actor->unk894, 0x800) != 0) {
            ConditionUpdateBit(actor->unk270, 0x1d, 1);
            fn_800BC56C(actor, target);
            actor->unk288 = 3;
        } else if (fn_80162940(actor->unk894, 0x400) != 0) {
            FollowTarget* tgt = (FollowTarget*)target;

            delta.x = (float)tgt->unk24;
            delta.y = (float)tgt->unk28;
            delta.z = (float)tgt->unk2C;
            delta.x = actor->unk84.x - delta.x;
            delta.y = actor->unk84.y - delta.y;
            delta.z = actor->unk84.z - delta.z;
            fn_800E1098(&delta, &delta, 2000.0f);

            aim.x = delta.x + actor->unk84.x;
            aim.y = delta.y + actor->unk84.y;
            aim.z = delta.z + actor->unk84.z;

            if (fn_800BB218(actor, actor->unk2C4, &actor->unk84, &aim, actor,
                            &outDist, &outA, &outB, actor->unk900) != 0) {
                float scale = fn_800E1020(&delta);
                scale *= 1.0f - outDist;
                fn_800BAFF8(actor, &delta, outA, outB, &aim, outDist, scale);
            }
            if (fn_800BF2D0(&aim) == fn_800BF2D0(&actor->unk84)) {
                ConditionUpdateBit(actor->unk270, 0x1d, 1);
                fn_800BC5A8(actor, &aim);
                actor->unk288 = 3;
            }
        } else if (fn_800BAF40(actor) != -1) {
            float value = OwnerValue(actor, target);
            if (MemFlagIsSet(actor->unk270, 0x1d) != 0 &&
                value > (float)actor->unk8B2 && value < (float)actor->unk8B4) {
                ConditionUpdateBit(actor->unk270, 0x1d, 0);
                fn_800BBCA8(actor);
            }
        } else {
            if (st->unk10 > 600.0f) {
                if (__fabsf(ActorAimAngleToPos(target, &actor->unk84)) <
                    4.0f) {
                    st->unk10 = 600.0f;
                }
            }
            st->unk10 -= actor->unk138;
            if (st->unk10 < 0.0f) {
                st->unk08 = 0;
                fn_800CCA88(actor, &st->unk08);
                st->unk10 =
                    1000.0f * RandUnit() +
                    1500.0f;
            }
        }
    }
    return 0;
}

// Name is a descriptive guess: resets the "[FSHSVE]" follow range and clears
// the two follow condition bits.
bool FSHSVEFollowReset(void* actorArg)
{
    if (actorArg == 0) {
        return false;
    }
    Actor* actor = (Actor*)actorArg;
    RangeResetPending(actor->unk270);
    ConditionUpdateBit(actor->unk270, 0, 0);
    ConditionUpdateBit(actor->unk270, 4, 0);
    fn_8029B070(actor, 0x73b1e248);
    fn_8029B070(actor, 0x86a69297);
    return true;
}

// Name is a descriptive guess: starts the "[FSHSVE]" follow state (state 5) and
// re-acquires the current follow target.
int FSHSVEFollowBegin(void* owner)
{
    Actor* actor = (Actor*)owner;
    if (actor == 0) {
        return 0;
    }

    FSHSVE* st = actor->unk130;
    st->unk00 = 5;
    st->unk04 = 0.0f;
    st->unk10 = 1000.0f * RandUnit() + 1500.0f;
    st->unk18 = 3750.0f;

    ConditionUpdateBit(actor->unk270, 4, 1);
    ConditionUpdateBit(actor->unk270, 3, 1);
    actor->unk288 = 0;

    int kind = fn_800B26B8(actor);
    if (kind < 4 && fn_800B1EF4(actor, kind) == 0) {
        if (fn_800B1ED4(actor, kind) & 0x200) {
            st->unk2C = 1.0f;
        }
        fn_800B1F20(actor, kind);
        fn_800B1AB8(-1.0f, actor, kind, 1);

        Actor* target;
        fn_800B261C(actor, kind, (int*)&target);
        if (target != 0) {
            FollowSetTargetObj(actor->unk270, target);
        } else {
            return 0;
        }
    }
    return 1;
}

// Name is a descriptive guess: exit callback of the "[FSHSVE]" follow state.
// The actor arrives in r3 and is passed straight on to fn_800BBCA8.
int FSHSVEFollowExitState(Actor* actor)
{
    fn_800BBCA8(actor);
    return 1;
}

// Name is a descriptive guess: aborts the "[FSHSVE]" follow state, flags the
// actor as state 3 and drops the pending range conditions.
int FSHSVEFollowAbortState(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }
    FSHSVE* st = actor->unk130;
    actor->unk288 = 3;
    st->unk00 = 4;
    ConditionUpdateBit(actor->unk270, 3, 1);
    RangeResetPending(actor->unk270);
    return 1;
}

// Name is a descriptive guess: second exit callback of the "[FSHSVE]" follow
// state; like the first, it passes the actor straight on to fn_800BBCA8.
int FSHSVEDetachExitState(Actor* actor)
{
    fn_800BBCA8(actor);
    return 1;
}

// Name is a descriptive guess: resets the "[FSHSVE]" follow state to its
// starting state and re-arms the range conditions.
int FSHSVEResetRangeState(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }
    FSHSVE* st = actor->unk130;
    actor->unk288 = 3;
    st->unk00 = 3;
    ConditionUpdateBit(actor->unk270, 3, 1);
    RangeResetPending(actor->unk270);
    return 1;
}

// The follow range used when picking a state: the type's limit, at most 8000.
static inline int FshPickBound(Actor* actor) {
    int bound = 0x1f40;
    int limit = *(int*)((u8*)actor->unkC4 + 0xC8);
    if (limit < bound) {
        bound = limit;
    }
    return bound;
}

// Name is a descriptive guess: re-validates the follow target of the "[FSHSVE]"
// follow state and picks the next follow sub-state.
int FSHSVEFollowTargetUpdate(void* owner)
{
    Actor* actor = (Actor*)owner;
    if (actor == 0) {
        return 0;
    }

    FSHSVE* st = actor->unk130;
    int kind = fn_800B26B8(actor);

    if (kind != 4) {
        if (fn_800B1EF4(actor, kind) == 0 || fn_800B2454(actor, kind) == 0) {
            if (fn_800B1ED4(actor, kind) & 0x200) {
                st->unk2C = 1.0f;
            }

            if (RangeIsIdle(actor->unk270) != 0) {
                fn_800B1F20(actor, kind);
                Vec3 pos;
                OwnerSlotGetPosition((int)actor, kind, (float*)&pos);
                FollowSetTargetVec(actor->unk270, &pos);
                fn_800BC5A8(actor, &pos);
            } else {
                if (fn_800B1EF4(actor, kind) == 0) {
                    RangeResetPending(actor->unk270);
                    actor->unk268 = fn_800B22F8(actor, kind);
                    return 1;
                }
                int count = fn_800B22F8(actor, kind);
                if (count < 2) {
                    actor->unk268 = count;
                    return 1;
                }
            }
        }
    } else {
        actor->unk268 = 4;
        return 1;
    }

    if (fn_800BAF40(actor) == -1) {
        actor->unk288 = 0;
    } else {
        if (st->unk00 == 2) {
            actor->unk288 = 2;
        } else {
            actor->unk288 = 3;
        }

        if (FollowLineCheckSweep(actor, (float*)&actor->unk2B4) == 0 ||
            OwnerValue(actor, &actor->unk2B4) > (float)FshPickBound(actor)) {
            fn_800B2418(15000.0f, actor, kind);
        } else {
            actor->unk268 = 4;
            fn_800B2418(1.0f, actor, kind);
            return 1;
        }
    }
    return 0;
}

// Name is a descriptive guess: exit callback of a "[FSHSVE]" state; it forwards
// the owner straight to the abort helper.
int FSHSVEStateAbortExit(Actor* actor)
{
    fn_800BBCA8(actor);
    return 1;
}

// Name is a descriptive guess: entry callback of the "[FSHSVE]" follow state
// that switches the actor to state 2 and re-arms the range conditions.
int FSHSVEStateTwoEnter(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }
    FSHSVE* st = actor->unk130;
    actor->unk288 = 2;
    st->unk00 = 2;
    ConditionUpdateBit(actor->unk270, 3, 1);
    RangeResetPending(actor->unk270);
    return 1;
}

// Name is a descriptive guess: per-frame refresh of the "[FSHSVE]" follow
// target; it re-validates the queued follow target and picks the state index.
int FSHSVEFollowRetargetUpdate(void* owner)
{
    Actor* actor = (Actor*)owner;
    if (actor == 0) {
        return 0;
    }

    FSHSVE* st = actor->unk130;
    int kind = fn_800B26B8(actor);

    if (kind != 4) {
        actor->unk268 = fn_800B22F8(actor, kind);
        if (fn_800B1ED4(actor, kind) & 0x200) {
            st->unk2C = 1.0f;
        }
        if (MemFlagIsSet(actor->unk270, 5) == 0) {
            return 1;
        }
    }

    if (actor->unk220 == 0 && MemFlagIsSet(actor->unk270, 5) == 0) {
        return 1;
    }

    if (actor->unk220 == 2) {
        actor->unk10C = fn_800C748C;
        if (FollowGetTargetObj(actor->unk270) != (void*)actor->unk22C) {
            FollowSetTargetObj(actor->unk270, (void*)actor->unk22C);
            if (actor->unk21C != 0) {
                actor->unk288 = actor->unk21C;
                fn_800BC56C(actor, (void*)actor->unk22C);
            }
        }
        if (fn_800BAF40(actor) == -1 && actor->unk21C != 0) {
            FollowSetTargetObj(actor->unk270, 0);
            actor->unk288 = 0;
        }
    } else {
        actor->unk288 = 0;
    }

    return 0;
}

extern void FollowOffsetUpdate(void* param);

// Begin following: install the per-frame follow-offset update and clear the
// follow condition left over from an earlier attempt.
int FollowOffsetInit(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }
    actor->unk10C = FollowOffsetUpdate;
    if (actor->unk220 == 4) {
        actor->unk220 = 0;
    }
    if (HasCondition(actor->unk270, 0xd)) {
        ConditionSetBit(actor->unk270, 0xd, 0);
    }
    return 1;
}

// Enter follow-offset state 1.
int FollowStateStart(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }
    actor->unk130->unk00 = 1;
    return 1;
}

// Decide whether the follow-offset behaviour may engage this frame: it is
// blocked while condition bit 5 is set, then the follow target info is
// refreshed and accepted when the target's kind tag is the engaged value.
int FSHSVEFollowCheckTarget(void* owner)
{
    Actor* actor = (Actor*)owner;
    FSHSVE* st;
    int kind;
    u32 r;
    int target;

    if (actor == 0) {
        return 0;
    }
    st = actor->unk130;
    kind = fn_800B26B8(actor);
    if (MemFlagIsSet(actor->unk270, 5) != 0) {
        return 1;
    }
    if (kind != 4) {
        fn_800B261C(actor, kind, &target);
        r = fn_800B1ED4(actor, kind);
        if ((r & 0x200) != 0) {
            st->unk2C = 1.0f;
        }
        if ((void*)target != 0) {
            int t = *(u32*)(target + 0x38) >> 24;
            if (t == 2) {
                actor->unk268 = fn_800B22F8(actor, kind);
                return 1;
            }
        }
    }
    return actor->unk220 != 0;
}

// State-validity callback for the follow-offset state: always allowed.
int FSHSVEFollowStateValid(void)
{
    return 1;
}

// Name is a descriptive guess: clears the "[FSHSVE]" state block and drops the
// follow probe before aborting the current follow search.
int FSHSVEClearStateAndAbort(Actor* actor)
{
    if (actor == 0) {
        return 0;
    }

    actor->unk130->unk00 = 0;
    actor->unk288 = 0;
    fn_800BBCA8(actor);
    return 1;
}

// Name is a descriptive guess: picks the next state index of the "[FSHSVE]"
// actor from the follow target, the follow mode and the state flags.
int FSHSVEPickNextState(void* owner)
{
    Actor* actor = (Actor*)owner;
    int mode;
    int kind;
    FSHSVE* st;

    if (actor == 0) {
        return 0;
    }

    st = actor->unk130;
    mode = actor->unk268;
    kind = fn_800B26B8(actor);
    int state;
    Actor* target;

    if ((st->unk24 & 1) != 0 && FollowGetTargetObj(actor->unk270) != 0) {
        target = (Actor*)FollowGetTargetObj(actor->unk270);
        if (FollowLineCheckActorDist(actor, target, 1.0f) == 0 ||
            OwnerValue(actor, target) > (float)FshPickBound(actor)) {
            state = 3;
        } else {
            state = 2;
        }
    } else if (MemFlagIsSet(actor->unk270, 5) != 0) {
        state = 4;
    } else if (mode <= 1 || (st->unk24 & 1) != 0) {
        if (kind == 4) {
            state = 0;
        } else {
            Actor* targetObj;
            fn_800B261C(actor, kind, (int*)&targetObj);
            if ((st->unk24 & 4) != 0) {
                return 5;
            }
            if (targetObj == 0) {
                state = 1;
            } else if ((int)((u32)targetObj->unk38 >> 24) != 2) {
                fn_800B1F20(actor, kind);
                state = 0;
            } else if (FollowLineCheckActorDist(actor, targetObj, 1.0f) == 0 ||
                OwnerValue(actor, targetObj) > (float)FshPickBound(actor)) {
                state = 3;
            } else {
                state = 2;
            }
        }
    } else if (mode <= 3) {
        state = 1;
    } else {
        state = 0;
    }

    if (state == 4) {
        return 1;
    }
    if (state == 1) {
        if (mode == 1) {
            return 4;
        }
        return (mode == 2) ? 3 : 0;
    }
    if (state == 2) {
        return 5;
    }
    if (state == 3) {
        return 6;
    }
    if (state == 0) {
        return actor->unk220 != 0;
    }
    return 0;
}

// An owner as seen by the zone probe: a message sink at 0x30.
struct ProbeOwner {
    u8 unk00[0x30];                          // 0x00
    void (*unk30)(int msg, void* data);      // 0x30
};

// Name is a descriptive guess: zone-walk probe that asks the owner for its
// "seen" report (message 0x401) and flags a positive reading through out.
int FSHSVEZoneNodeProbe(int node, Owner* owner, int* out)
{
    int info[8];

    if (OwnerId(owner) != -1) {
        info[0] = (int)owner;
        ((ProbeOwner*)owner)->unk30(0x401, info);
        if (((float*)info)[4] > 0.0f) {
            *out = 1;
        }
    }
    return 1;
}

extern "C" void fn_800B2E34(Actor* actor, int a, int b);
extern "C" void fn_800B3164(Actor* actor, int a, int b);
extern "C" void fn_800CECCC(Actor* actor);
extern void OwnerUpdateSlots(Owner* owner);

// Name is a descriptive guess: per-frame behaviour callback of the "[FSHSVE]"
// actor; it refreshes the owner slots and blends the state block out for each
// of the four follow slots that is in the flagged state.
int FSHSVEFrameUpdate(void* owner)
{
    Actor* actor = (Actor*)owner;
    FSHSVE* st = actor->unk130;

    if (MemFlagIsSet(actor->unk270, 5) == 0) {
        fn_800B2E34(actor, 0, 0);
        fn_800B3164(actor, 0, 0);
        fn_800CECCC(actor);
    } else {
        OwnerUpdateSlots(actor);
    }

    for (int i = 0; i < 4; i++) {
        if ((actor->slot[i].flags & 1) != 0 && (actor->slot[i].flags & 4) == 0 &&
            (actor->slot[i].condition & 0x200) != 0) {
            st->unk2C = 1.0f;
        }
    }
    return 1;
}

// Name is a descriptive guess: 0x400 reply block written by a target actor's
// message handler and read back by the "[FSHSVE]" target queries.
struct FollowTargetInfo {
    void* obj;                   // 0x00
    s32 unk04;                   // 0x04
    s32 unk08;                   // 0x08
    s32 unk0C;                   // 0x0C
    float unk10;                 // 0x10
    float unk14;                 // 0x14
    s32 unk18;                   // 0x18
    s32 unk1C;                   // 0x1C
};

extern "C" void* memset(void* dst, int c, u32 size);

// Name is a descriptive guess: queries the current follow target (packed owner
// id, kind in the high byte) and reports whether its state blocks the follow
// behaviour.
bool FSHSVETargetBlocksFollow(Actor* actor, u32 targetId)
{
    FollowTargetInfo info;

    memset(&info, 0, sizeof(info));
    if (SendMsg(targetId, 0x400, &info) == 0 || info.obj == 0) {
        return 0;
    }

    switch ((int)(targetId >> 24)) {
    case 0x13:
        if (HasCondition((u8*)info.obj + 0x270, 0xb) != 0 || info.unk0C == 0 ||
            (info.unk18 & 1) != 0) {
            return 0;
        }
        return !(info.unk18 & 2);

    case 2:
        return info.unk0C != 0;
    }
    return 1;
}

// Name is a descriptive guess: the player object as seen by the follow query;
// its slot table holds the asset tags of the actors the player is aiming at.
struct PlayerObject {
    u8 unk00[0x26C4];            // 0x00
    int* unk26C4[2];             // 0x26C4 host slot tag pointers
    u8 unk26D4[0x26E4 - 0x26CC]; // 0x26CC
    void* unk26E4;               // 0x26E4 current actor
};

PlayerObject* GetPlayer(void);
int PlayerInHost(Actor* actor);
int ActorAnimState(int actor, u32 anim);

// Seeded form of the lazy name hash: the message's own hash is folded in first (StrHash of u_801F676C).
static inline u32 NameHashSeed(const char* name, u32 hash)
{
    int i;

    if (name == 0) {
        return 0;
    }
    for (i = 0; name[i] != 0; i++) {
        hash *= 31;
        hash += (u8)NameToUpper(name[i]);
    }
    hash %= 0xffffffff;
    return hash;
}

// Asset tag of the actor in the player's current host slot.
static inline u32 PlayerSlotTag(PlayerObject* player)
{
    return *player->unk26C4[PlayerInHost((Actor*)player)];
}

// Name is a descriptive guess: decides whether the "[FSHSVE]" actor may play
// its follow anim this frame; on success it answers the query at args[1] and
// queues a fresh follow anim request in args[3].
int FSHSVETargetFollowCheck(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    FollowTargetInfo info;
    PlayerObject* player;

    info.obj = (Actor*)args[0];
    info.unk04 = OwnerId((Actor*)args[0]);
    ((ProbeOwner*)args[0])->unk30(0x400, &info);

    if (ActorPlayAnim(OwnerId(actor), NameHashSeed("QUERY", args[2]), args[1]) != 0) {
        args[3] = 0;
        return 1;
    }

    if (fn_80049940() != 0) {
        if (args[2] == 0x7C44EC3D) {
            args[3] = (int)0xA53F7E23;
            return 1;
        }
        return 0;
    }

    if (MemFlagIsSet(actor->unk270, 0xb) != 0) {
        return 1;
    }

    if (st->unk14 < lbl_804D30D0) {
        return 1;
    }

    if (HasCondition(actor->unk270, 10) != 0 ||
        HasCondition(actor->unk270, 9) != 0) {
        return 0;
    }

    if (args[2] == 0x3CA34BD6 && MemFlagIsSet(actor->unk270, 0x20) == 0) {
        args[3] = 0x1379C466;
        return 1;
    }

    if (ActorAnimState(actor->unk38, 0xDC35206A) == 0) {
        return 0;
    }

    if (HasCondition(actor->unk270, 0xb) != 0) {
        return 0;
    }

    player = GetPlayer();
    if (player == 0) {
        return 0;
    }

    if (player->unk26E4 != 0 &&
        (int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 1) {
        return 0;
    }

    if (PlayerSlotTag(player) == 0x4624485 ||
        PlayerSlotTag(player) == 0x13C05 ||
        PlayerSlotTag(player) == 0xE0AB9B4F ||
        PlayerSlotTag(player) == 0xFFF5) {
        return 0;
    }

    if (MemFlagIsSet(actor->unk270, 0x1e) != 0) {
        return 0;
    }

    if (args[2] == 0x7C44EC3D) {
        int kind = fn_800B26B8(actor);
        if (kind != 4 && fn_800B22F8(actor, kind) <= 1) {
            return 0;
        }
    }

    {
        int block[5];
        block[1] = 0;
        block[3] = -1;
        args[3] = 0x272CAC;
        block[2] = args[3];
        SendMsg(args[1], 0x40b, block);
    }
    return 1;
}

// Draw blocks of the two model passes (same layout as FshSkin in u_802BB1F4): flags, a float at 0x08 that
// FSHSVEVisualUpdate animates, and two integer colours.
struct Tint {
    int unk00;                   // 0x00
    float unk04;                 // 0x04
    float unk08;                 // 0x08
    float unk0C;                 // 0x0C
    int unk10;                   // 0x10
    int unk14;                   // 0x14
    int unk18;                   // 0x18
    int unk1C;                   // 0x1C
    int unk20[4];                // 0x20
    u32 unk30;                   // 0x30
    u32 unk34;                   // 0x34
    int unk38;                   // 0x38
};

Tint lbl_803AADA0 = { 4, 24.0f, -1.0f, 0.0f, 255, 0, 0, 255, { 0, 0, 0, 0 }, 0xFF0000FF, 0xFF0000FF, 0 };
Tint lbl_803AADDC = {
    0x1034, 0.0f, -10.5f, 0.0f, 255, 0, 0, 255, { 255, 255, 255, 255 }, 0xFFFFFFFF, 0xFFFFFFFF, 0,
};

class Skin;

extern "C" int fn_800AFD48(Actor* actor, int* out, int arg);
extern int ModelAnimate(int handle, char* name, int arg);
extern "C" int fn_8003A1F0(int model, int part, int anim);
extern "C" void fn_8003F15C(int model, int skin, int arg4,
                             int* out, Tint* tint, float blend);
extern "C" void fn_800C9970(Actor* actor);
extern "C" int fn_800BA84C(int id);
extern int Fn80080FA8(void);
extern "C" int fn_80049660(PlayerObject* player);
extern "C" int fn_800BA7FC(int id);
extern float GfxOwnerBrightness(u32 id);
extern "C" int fn_800CC21C(void);
extern float fn_80017084(float angle);
extern int SkinBlendTint(Skin* skin, int a, int b, int c, float blend);

// Name is a descriptive guess: per-update visual refresh of the "[FSHSVE]"
// actor state block.  It picks the model/skin to draw, blends the state tint
// block, chooses the follow-target fade skin and finally schedules the
// secondary "seen target" skin blend.
static inline float Min(float a, float b) { return a < b ? a : b; }

static inline float Clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

static inline float Lerp(float a, float b, float t) { return b * t + a * (1.0f - t); }

int FSHSVEVisualUpdate(int* args)
{
    Actor* actor = (Actor*)args[0];
    FSHSVE* st = actor->unk130;
    int local98[2];
    int anim;
    int skin;
    int model;
    int* out;
    float t;
    int flags;

    if (actor->unk13C > 20000.0f) {
        ActorPlayAnim(actor->unk38, 0xdbe2cae6, actor->unk38);
    }
    actor->unk13C = 0.0f;

    model = fn_800AFD48(actor, local98, 0);
    anim = ModelAnimate(actor->unkCC, 0, 0);
    skin = fn_8003A1F0(model, actor->unkF0, anim);

    if (st->unk38 > 0.0f || (st->unk24 & 0xA) != 0) {
        flags = st->unk24 & 0xA;
        if (flags != 0 && st->unk38 > 0.0f) {
            t = Clamp01(st->unk38 / lbl_804D30F8);
            lbl_803AADA0.unk08 = Lerp(lbl_804D3110, lbl_804D30FC, t);
            lbl_803AADA0.unk10 = Lerp(lbl_804D3114, lbl_804D3100, t);
            lbl_803AADA0.unk14 = Lerp(lbl_804D3118, lbl_804D3104, t);
            lbl_803AADA0.unk18 = Lerp(lbl_804D311C, lbl_804D3108, t);
            lbl_803AADA0.unk1C = Lerp(lbl_804D3120, lbl_804D310C, t);
        } else if (flags != 0) {
                float blend = 0.5f * (1.0f + fn_80017084(st->unk3C * gPulseRateA));
                lbl_803AADA0.unk08 = Lerp(lbl_804D3140, lbl_804D312C, blend);

                blend = 0.5f * (1.0f + fn_80017084(st->unk3C * gPulseRateB + 5000.0f));
                lbl_803AADA0.unk10 = Lerp(lbl_804D3144, lbl_804D3130, blend);
                lbl_803AADA0.unk14 = Lerp(lbl_804D3148, lbl_804D3134, blend);
                lbl_803AADA0.unk18 = Lerp(lbl_804D314C, lbl_804D3138, blend);
                lbl_803AADA0.unk1C = Lerp(lbl_804D3150, lbl_804D313C, blend);
        } else {
            t = Clamp01(st->unk38 / lbl_804D3154);
            lbl_803AADA0.unk08 = Lerp(lbl_804D316C, lbl_804D3158, t);
            lbl_803AADA0.unk10 = Lerp(lbl_804D3170, lbl_804D315C, t);
            lbl_803AADA0.unk14 = Lerp(lbl_804D3174, lbl_804D3160, t);
            lbl_803AADA0.unk18 = Lerp(lbl_804D3178, lbl_804D3164, t);
            lbl_803AADA0.unk1C = Lerp(lbl_804D317C, lbl_804D3168, t);
        }
        fn_8003F15C(model, skin, actor->unkD0, args + 4,
                    &lbl_803AADA0, 1.0f);
    }

    fn_800C9970(actor);

    if (st->unk14 < lbl_804D30D0) {
        float a;
        if (st->unk14 < 200.0f) {
            a = st->unk14 / 200.0f;
        } else if (st->unk14 > lbl_804D30D0 - 200.0f) {
            a = (lbl_804D30D0 - st->unk14) / 200.0f;
        } else {
            a = 1.0f;
        }
        out = (int*)SkinBlendTint((Skin*)(args + 4), 0, 0xff, 0, a);
    } else if (actor->unk91C > 1.0f) {
        float ratio = (actor->unk91C - 1.0f) / Min(lbl_804D30CC, lbl_804D30C8);
        float level = Clamp01(ratio);
        out = (int*)SkinBlendTint((Skin*)(args + 4), 0xff, 0, 0, Clamp01(level));
    } else {
        out = args + 4;
    }

    if (actor->unk8F8 == 6) {
        float v = (float)fn_800BA84C(9);
        t = Clamp01((v - actor->unk8FC) / v);
        if (t > 0.0f) {
            fn_8003F15C(model, skin, actor->unkD0, args + 4, 0, t);
        }
        return 1;
    }

    fn_8003F15C(model, skin, actor->unkD0, out, 0, 1.0f);

    if (HasCondition(actor->unk270, 0x22) != 0) {
        return 1;
    }
    if (HasCondition(actor->unk270, 0x21) == 0) {
        if (local98[0] >= 6 || *(u32*)actor->unkC4 != 0xC51E1645 ||
            Fn80080FA8() != 0 || HasCondition(actor->unk270, 9) != 0 ||
            HasCondition(actor->unk270, 10) != 0) {
            return 1;
        }
        if (fn_80049660(GetPlayer()) != 0 && fn_800BA7FC(0x35) == 0) {
            return 1;
        }
    }

    if (GfxOwnerBrightness(actor->unk38) <= 0.0f) {
        lbl_803AADDC.unk10 = 0xff;
        lbl_803AADDC.unk14 = 0;
        lbl_803AADDC.unk18 = 0;
    } else {
        return 1;
    }

    {
        int part = *(int*)((u8*)actor->unkE8 + 0x18);
        if (part >= 0) {
            PlayerObject* player = GetPlayer();
            int inHost = PlayerInHost((Actor*)player);
            if (inHost == 0 ||
                (player->unk26E4 != 0 &&
                 ((int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 1 ||
                  ((int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 0x13 &&
                   fn_800CC21C() != 0)))) {
                int partAnim = ModelAnimate(actor->unkCC, 0, 0);
                int partSkin = fn_8003A1F0(part, actor->unkF0, partAnim);
                fn_8003F15C(part, partSkin, actor->unkD0, 0,
                            &lbl_803AADDC, 1.0f);
            }
        }
    }
    return 1;
}
