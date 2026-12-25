// u_802BB1F4.cpp: "FshSve" actor states: queries, follow, zone checks and frame update (0x802BB1F4-0x802BF114).
// Names are descriptive guesses; the code is matched against the retail DOL.
// FSHSVE actor: behaviour state machine, scale/gravity handling and the
// possession message protocol. Names are descriptive guesses.

#include "game/string.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef signed char s8;
typedef short s16;
typedef int s32;
typedef float f32;
typedef double f64;

// From a shared header: the ghost actions (as in u_802541D4; its strings open the unit's .rodata pool).
struct GhostAction {
    const char* name;
    int unk4;
    int time;
    float range;
    float range2;
    int hostOnly;
};

static GhostAction sGhostActions[] = {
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
class Owner;

struct Vec3 {
    f32 x; // 0x00
    f32 y; // 0x04
    f32 z; // 0x08
};

// per-instance behaviour data, hung off Actor::beh (0x130)
struct BehData {
    s32 state;   // 0x00
    f32 unk04;   // 0x04
    s32 unk08;   // 0x08
    f32 unk0C;   // 0x0c
    f32 unk10;   // 0x10
    f32 unk14;   // 0x14
    s32 unk18;   // 0x18
    f32 unk1C;   // 0x1c
    f32 unk20;   // 0x20
    f32 unk24;   // 0x24
    s32 unk28;   // 0x28
    f32 unk2C;   // 0x2c
    s32 unk30;   // 0x30
    f32 unk34;   // 0x34
    s32 unk38;   // 0x38
    u32 flags3C; // 0x3c
    f32 unk40;   // 0x40
    u32 unk44;   // 0x44
    s32 unk48;   // 0x48
    s32 unk4C;   // 0x4c
    s32 unk50;   // 0x50
};

struct C4Data {
    u8  unk00[0x30];         // 0x00
    s32 unk30;               // 0x30
    u8  unk34[0xC8 - 0x34];  // 0x34
    s32 unkC8;               // 0xc8
};

struct Actor {
    u8      unk00[0x24];           // 0x00
    u8      unk24[0x14];           // 0x24
    void*   unk38;                 // 0x38
    u8      unk3C[0x4C - 0x3C];    // 0x3c
    u32     flags4C;               // 0x4c
    u8      unk50[0x84 - 0x50];    // 0x50
    Vec3    unk84;                 // 0x84
    u8      unk90[0xC4 - 0x90];    // 0x90
    C4Data* unkC4;                 // 0xc4
    u8      unkC8[0xFC - 0xC8];    // 0xc8
    void*   unkFC;                 // 0xfc
    u8      unk100[0x104 - 0x100]; // 0x100
    void*   unk104;                // 0x104
    void*   unk108;                // 0x108
    void*   unk10C;                // 0x10c
    u8      unk110[0x130 - 0x110]; // 0x110
    BehData* beh;                  // 0x130
    u8      unk134[4];             // 0x134
    f32     unk138;                // 0x138
    u8      unk13C[0x21C - 0x13C]; // 0x13c
    s32     unk21C;                // 0x21c
    s32     unk220;                // 0x220
    u8      unk224[0x22C - 0x224]; // 0x224
    s32     unk22C;                // 0x22c
    u8      unk230[0x268 - 0x230]; // 0x230
    s32     unk268;                // 0x268
    s32     unk26C;                // 0x26c
    u8      unk270[0x288 - 0x270]; // 0x270
    s32     unk288;                // 0x288
    u8      unk28C[0x2B4 - 0x28C]; // 0x28c
    Vec3    unk2B4;                // 0x2b4
    void*   unk2C0;                // 0x2c0
    void*   unk2C4;                // 0x2c4
    u8      unk2C8[0x5B8 - 0x2C8]; // 0x2c8
    f32     unk5B8;                // 0x5b8
    u8      unk5BC[0x604 - 0x5BC]; // 0x5bc
    void*   unk604;                // 0x604
    u8      unk608[0x894 - 0x608]; // 0x608
    u8      unk894[0x904 - 0x894]; // 0x894
    f32     unk904;                // 0x904
    u8      unk908[0x91C - 0x908]; // 0x908
    f32     unk91C;                // 0x91c
};

// generic message argument: the same slot is read as int, float or pointer
union MsgArg {
    s32 i;
    u32 u;
    f32 f;
    void* p;
};

// The receiver of message 0x41E overwrites the first word of the string with
// its answer.
struct FshStrResult {
    String str;
};

struct Msg41E {
    u32 unk00;         // 0x00
    u32 hash;          // 0x04
    u32 unk08;         // 0x08
    FshStrResult str;  // 0x0c
};

// Reads one variable of target (message 0x41E); the String is released before the answer word is used.
// The same helper as QuerySend in NoBot.
extern "C" int SendMsg(int to, int msg, void* data);

static inline int FshQueryVar(int target, u32 hash, int* out)
{
    Msg41E msg;
    int sent;

    msg.hash = hash;
    *(int*)&msg.str = 0;
    msg.unk08 = 0;
    sent = SendMsg(target, 0x41E, &msg);
    *out = *(int*)&msg.str;
    return sent;
}

// Tunables of this file: animation and sound handles, scales, times and distances.
s32 lbl_804D3970 = -1;
u32 lbl_804D3974 = -1;
u32 lbl_804D3978 = -1;
f32 lbl_804D397C = 15.0f;
f32 lbl_804D3980 = 10.1f;
f32 lbl_804D3984 = 8000.0f;
s32 lbl_804D3988 = 3500;
s32 lbl_804D398C = 4500;
s32 lbl_804D3990 = 2500;
s32 lbl_804D3994 = 1000;
s32 lbl_804D3998 = 500;
f32 lbl_804D399C = 110.0f;
f32 lbl_804D39A0 = 75.0f;
f32 lbl_804D39A4 = 90.0f;
f32 lbl_804D39A8 = 1400.0f;
f32 lbl_804D39AC = 2000.0f;
f32 lbl_804D39B0 = 2000.0f;
int lbl_804D39B4 = 64;
u32 lbl_804D39B8 = 24;
s32 lbl_804D39BC = 1;
f32 lbl_804D39C0 = 0.05f;
f32 lbl_804D39C4 = 0.3f;
f32 lbl_804D39C8 = 4000.0f;
f32 lbl_804D39CC = 8000.0f;

s32 lbl_804D5798;            // fade-out time (0: none)
s32 lbl_804D579C;            // draws the fade skins instead of the plain model

// One 16-byte row of the behaviour-state table at 0x803C4B48.
typedef int (*FshSveFn)(Actor*);
struct FshSveState {
    FshSveFn enter;           // 0x0
    FshSveFn leave;           // 0x4
    FshSveFn update;          // 0x8
    const char* name;         // 0xC
};

int FshSveFollowStateUpdate(void* owner);
int FshSveFollowBegin(void* selfArg);
int FshSvePossessionBegin(void* selfArg);
int FshSveFollowAimUpdate(void* owner);
int FshSveCheckEnter(void);
int FshSvePrepareFollow(void* selfArg);
int FshSveFollowTargetUpdate(void* owner);
int FshSveFollowCancel(void* self);
int FshSveRetargetState(void* owner);
int FshSveMainUpdate(void* owner);
bool FshSveClearHeld(void* owner);
int FshSveThrowBegin(void* owner);
int FshSveReleaseSignal(Actor* self);
int FshSveEnterRangedState(Actor* self);
bool FshSveCheckLeave(void* self);
bool FshSveEnterIdleState(void* p);
int FshSveFollowUpdate(void* owner);
int FshSveFollowExit(void* self);
bool FshSveEnterGrabState(void* p);
int FshSveFollowStateProcess(Actor* self);
int FshSveFollowOffsetResume(Actor* self);
int FshSveEnterReturnState(Actor* self);
int FshSveBehCheckDetach(void* owner);
int FshSveAlwaysTrue(void);
bool FshSveFollowTargetReset(Actor* self);

FshSveState gFshSveStates[] = {
    { (FshSveFn)FshSveFollowTargetReset, (FshSveFn)FshSveAlwaysTrue, (FshSveFn)FshSveBehCheckDetach, "" },
    { FshSveEnterReturnState, FshSveFollowOffsetResume, FshSveFollowStateProcess, "" },
    { (FshSveFn)FshSveEnterGrabState, (FshSveFn)FshSveFollowExit, (FshSveFn)FshSveFollowUpdate, "" },
    { (FshSveFn)FshSveEnterIdleState, (FshSveFn)FshSveCheckLeave, (FshSveFn)FshSveFollowUpdate, "" },
    { FshSveEnterRangedState, FshSveReleaseSignal, (FshSveFn)FshSveFollowUpdate, "" },
    { (FshSveFn)FshSveThrowBegin, (FshSveFn)FshSveClearHeld, (FshSveFn)FshSveMainUpdate, "" },
    { (FshSveFn)FshSveRetargetState, (FshSveFn)FshSveFollowCancel, (FshSveFn)FshSveFollowTargetUpdate, "" },
    { (FshSveFn)FshSvePrepareFollow, (FshSveFn)FshSveCheckEnter, (FshSveFn)FshSveFollowAimUpdate, "" },
    { (FshSveFn)FshSvePossessionBegin, (FshSveFn)FshSveFollowBegin, (FshSveFn)FshSveFollowStateUpdate, "" },
};

// Skin overlays of the frame update (the Skin of u_802C8900).
struct FshSkin {
    int flags;    // 0x00
    float unk04;  // 0x04
    float unk08;  // 0x08
    float unk0C;  // 0x0C
    int color[4]; // 0x10
    int unk20[4]; // 0x20
    int unk30;    // 0x30
    int unk34;    // 0x34
    int unk38;    // 0x38
};

static FshSkin sFadeSkin = { 0x114, 50.0f, -1.0f, 0.0f, { 200, 255, 200, 45 }, { 255, 255, 255, 255 }, -1, -1, 0 };
static FshSkin sFadeSkin2 = { 0x40, 0.0f, 0.0f, 5.0f, { 255, 255, 255, 255 }, { 255, 255, 255, 255 }, -1, -1, 0 };
static FshSkin sOutlineSkin = { 0x1034, 0.0f, -10.5f, 0.0f, { 255, 0, 0, 255 }, { 255, 255, 255, 255 }, -1, -1, 0 };
// 0x24 zero bytes follow in .data up to the next file (0x803C4C8C); see the note in u_802C9818.cpp.

extern "C" {
extern u8    __upper_map[];

extern int fn_80049940(void);
extern s32 fn_801625C8(void* self, void* list, int msg, void* args);
extern u32 fn_80019F88(MsgArg* args, Actor* self);
extern void fn_8028C188(void* out, char* data, int length);
void* memcpy(void* dst, const void* src, unsigned long n);
String operator+(const String& a, const String& b);
extern void fn_800C99E8(Actor* self, u8 frameA, u8 frameB, int lo, int hi, float span);
extern f32 fn_802A2080(void);
extern u32 fn_8016F120(u32 a, void* b);
extern s32 fn_800BEF9C(void* p);
extern s32 fn_800BAF40(void* self);
extern void fn_80162658(Actor* self, void* p);
}

extern int OwnerId(Owner* owner);
void ConditionSetBit(void* obj, int bit, int value);
int ActorPlayAnim(int owner, u32 anim, int arg);
void OwnerUpdateSlots(Owner* owner);

// follow helpers, already named in symbols.txt
void* FollowGetTargetObj(void* obj);                               // FollowGetTargetObj__FPv
int   HasCondition(void* obj, int cond);                           // HasCondition__FPvi
int   FollowLineCheckActorDist(void* obj, void* target, f32 dist); // FollowLineCheckActorDist__FPvPvf
void  FollowOffsetUpdate(void* obj);                               // FollowOffsetUpdate__FPv
void  RangeResetPending(void* obj);                                // RangeResetPending__FPv
int   MemFlagIsSet(void* obj, int flag);                           // MemFlagIsSet__FPvi

// callback stored at Actor::0x604: (self, target id)
typedef int (*ActorCheckFn)(void* self, void* target);

// game helpers still under placeholder names in symbols.txt (C linkage)
extern "C" {
s32   fn_8029B3B0(Actor* self, u32 id);
void  fn_80162610(void* self, void* list, s32 mode);
s32   fn_80162940(void* list, s32 index);
s32   fn_800B9104(u32 hash, s32 a, void* b, s32 c);
// some call sites pass only the actor; the retail code leaves r4 untouched there,
// so the optional parameter keeps those calls one-argument.
void  fn_800BC56C(Actor* self, void* target = 0);
void  fn_800BBCA8(void* actor);
void  fn_8029B070(Actor* self, u32 id);
void  fn_800B2E34(Actor* self, s32 a, s32 b);
void  fn_800B3164(Actor* self, s32 a, s32 b);
void  fn_800CECCC(Actor* self);
int   rand(void);
void* memset(void* dst, int value, unsigned long size);
int   SendMsg(int to, int msg, void* data);
}

// C++-linkage SDK helpers (mangled names in symbols.txt)
void  VFree(void* p);
void* VAlloc(int size);
int   ConditionUpdateBit(void* obj, int bit, int value);
int   AssetFind(u32 id, u32 flags);
int   FxFind(const char* name);

extern "C" void fn_800C9B68(void);
extern "C" void fn_800C9C68(Actor* self);
extern "C" void fn_800C748C(void);

// defined later in this file
u32 FshSveQueryResponse(MsgArg* args);
u32 FshSveFrameUpdate(MsgArg* args);
u32 FshSveNextState(void* owner);
u32 FshSveUpdatePossession(void* p);
u32 FshSveCheckTargetId(void* self, u32 targetId);

// Upper-cased name hash (the save data tag).
// Random value 0..1 (the same helper as in u_80064FD4, u_800D32E8 and u_802317E4).
static inline f32 RandUnit() { return (f32)rand() / 32767.0f; }

inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

static inline u32 FshNameHash(const char* name, u32 hash) {
    int i;

    if (name == 0) {
        return 0;
    }
    for (i = 0; name[i] != 0; i++) {
        hash *= 0x1F;
        hash += (u8)toupper(name[i]);
    }
    hash %= 0xFFFFFFFF;
    return hash;
}

// The same without a seed: each branch has its own zero.
static inline u32 FshTagHash(const char* name) {
    u32 hash;
    int i;

    if (name == 0) {
        return 0;
    }
    hash = 0;
    for (i = 0; name[i] != 0; i++) {
        hash *= 0x1F;
        hash += (u8)toupper(name[i]);
    }
    hash %= 0xFFFFFFFF;
    return hash;
}

// The message handler's cases. Each reads the actor from the message again (retail keeps it in r31 for them and has the
// handler's own copy in r3 for the default case): inlines, like the cases of HandleFSHSVEMessages (u_801AADA8).
static inline int FshSveQuery(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;

    args[1].i = OwnerId((Owner*)self);
    args[3].i = self->unk904 > 0.0f ? 1 : 0;
    args[4].f = 1.0f;
    args[5].f = 1.0f;
    args[6].i = fn_80049940() == 0 ? 2 : 3;
    args[7].i = 0;
    return 1;
}

static inline int FshSveSave(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;
    BehData* bd = self->beh;

    if (bd != 0) {
        if (args[1].i < 0x58) {
            args[4].i = 0;
            return 1;
        }
        u32 tag = FshTagHash("[FSHSVE]");
        memcpy(args[2].p, &tag, 4);
        args[3].i += 4;
        args[1].i -= 4;
        args[2].p = (u8*)args[2].p + 4;
        memcpy(args[2].p, bd, 0x54);
        args[3].i += 0x54;
        args[1].i -= 0x54;
        args[2].p = (u8*)args[2].p + 0x54;
        return 1;
    }
    return 1;
}

// Consumes the save tag from the message's byte buffer and checks it. Retail sets a 1/0 result and tests it again
// after the branch: an inline (the same helper as in u_801AADA8).
static inline int FshSveReadTag(MsgArg* args)
{
    if (args[3].i < 4) {
        return 0;
    }
    u32* p = (u32*)args[2].p;
    args[3].i += 4;
    args[1].i -= 4;
    args[2].p = (u8*)args[2].p + 4;
    if (*p == FshTagHash("[FSHSVE]")) {
        return 1;
    }
    return 0;
}

static inline int FshSveLoad(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;
    BehData* bd = self->beh;

    if (bd != 0) {
        if (args[3].i < 0x58) {
            args[4].i = 0;
            return 1;
        }
        if (!FshSveReadTag(args)) {
            return 1;
        }
        memcpy(bd, args[2].p, 0x54);
        args[3].i -= 0x54;
        args[2].p = (u8*)args[2].p + 0x54;
    }
    return 1;
}

static inline int FshSveCommand(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;

    return fn_80019F88(args, self) != 0;
}

static inline int FshSveInfo(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;
    BehData* bd = self->beh;

    switch (args[1].i) {
    case 0x832DF50A:
        args[3].i = lbl_804D3970;
        return 1;
    case 0xAD8576FA: {
        String name(gFshSveStates[bd->state].name);
        String newline("\n");
        const String& text = name + newline;
        fn_8028C188(&args[3], text.mData, text.mLength);
        return 0;
    }
    case 0x2EAA5F62:
        args[3].i = self->unk91C > 1.0f ? 1 : 0;
        return 1;
    }
    return 0;
}

// Reports the played animation to the object that asked for it. Inline: retail loads both ids before the test.
static inline void FshSveReply(int to, void* id, int anim)
{
    if (to != -1) {
        struct {
            s32 unk00;
            s32 who;
            void* what;
            u32 type;
        } ack;
        ack.who = anim;
        ack.what = id;
        ack.type = 0xAF699ED0;
        SendMsg(to, 0xC14, &ack);
    }
}

static inline int FshSveAnim(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;

    if (ActorPlayAnim(OwnerId((Owner*)self), args[3].i, args[2].i) != 0) {
        return 1;
    }
    switch (args[3].i) {
    case 0x272CAC: {
        int anim = ActorPlayAnim((int)self->unk38, 0xDC35206A, args[2].i);
        FshSveReply(args[2].i, self->unk38, anim);
        return 1;
    }
    }
    return 0;
}

static inline int FshSveNotify(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;
    BehData* bd = self->beh;

    switch (args[3].i) {
    case 0x2EFC66CA:
        bd->unk14 = 0.0f;
        self->unk91C = 1.0f;
        bd->unk18 = 1;
        return 0;
    case 0x39CB0CB0:
        if ((int)(args[2].u >> 24) == 0x13)
            bd->unk50 = 1;
        return 0;
    }
    return 0;
}

static inline int FshSveHit(MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;
    BehData* bd = self->beh;

    if ((int)(args[2].u >> 24) != 2)
        return 1;
    switch (args[5].i) {
    case 0x2EFC66CA:
        bd->unk40 = 0.0f;
        self->unk91C = 1.0f;
        break;
    case 0xB9FC42F5:
        if (bd->unk50 == 0)
            args[3].f = lbl_804D39C0 * (f32)self->unkC4->unk30;
        break;
    }
    if (args[5].u != 0x403548D0)
        bd->unk2C += args[3].f;
    {
        f32 limit = lbl_804D39C4 * (f32)self->unkC4->unk30;
        f32 total = bd->unk2C;
        if (total > limit) {
            bd->unk2C = total - limit;
            bd->unk30 = 1;
        }
    }
    bd->unk50 = 0;
    return 0;
}

// message handler / query entry point
u32 fn_802BB1F4(int msg, MsgArg* args)
{
    Actor* self = (Actor*)args[0].p;

    switch (msg) {
    case 0x400:
        return FshSveQuery(args);
    case 0:
        return FshSveFrameUpdate(args);
    case 0x7102:
        return FshSveSave(args);
    case 0x7103:
        return FshSveLoad(args);
    case 0x41D:
        return FshSveCommand(args);
    case 0x41E:
        return FshSveInfo(args);
    case 0x40A:
        return FshSveQueryResponse(args);
    case 0x408:
        break;
    case 0x409:
        return FshSveAnim(args);
    case 0xC14:
        return FshSveNotify(args);
    case 0x407:
        return FshSveHit(args);
    }
    return fn_801625C8(self, self->unk894, msg, args) != 0;
}

// Releases the possession slot, if it is held.
static inline void FshSveDetachSlot(Actor* self)
{
    BehData* b = self->beh;

    if ((b->flags3C & 2) != 0) {
        b->flags3C &= ~2u;
        if (lbl_804D39BC != 0)
            self->flags4C |= 0x1000;
        b->unk44 = fn_8016F120(lbl_804D3978, self->unk24);
    }
}

// per-frame behaviour update
u32 fn_802BB8E0(void* owner)
{
    f32 delta;
    f32 value;
    f32 blend;
    s32 r;
    s32 next;

    if (owner == 0)
        return 0;

    Actor* self = (Actor*)owner;
    BehData* bd = self->beh;
    lbl_804D3988 = (s32)((f32)(lbl_804D398C - lbl_804D3990) *
                             (self->unk904 / (f32)self->unkC4->unk30) +
                         (f32)lbl_804D3990);
    fn_800C99E8(self, lbl_804D39B8, lbl_804D39B4, 1, (s32)(1.5f * lbl_804D397C), lbl_804D397C);

    // growth per frame, relative to the current scale
    delta = self->unk138 / self->unk91C;
    delta = delta / fn_802A2080();

    if (bd->unk14 < lbl_804D3984) {
        bd->unk40 = 0.0f;
        bd->unk14 += delta;
    }

    // normalise the current scale against the shrink/grow limits
    if (fn_802A2080() < 1.0f)
        value = (self->unk91C - 1.0f) / (lbl_804D397C - 1.0f);
    else
        value = (self->unk91C - 1.0f) / (lbl_804D3980 - 1.0f);

    if ((bd->flags3C & 2) != 0) {
        if (lbl_804D5798 > 0.0f) {
            bd->unk40 -= self->unk138 / (f32)lbl_804D5798;
            if (bd->unk40 <= 0.0f && bd->unk48 == 0)
                FshSveDetachSlot(self);
        }
    } else {
        if (bd->unk40 < 1.0f) {
            bd->unk40 += self->unk138 / (f32)lbl_804D3988;
            bd->unk40 = bd->unk40 < 1.0f ? bd->unk40 : 1.0f;
        }
    }

    if ((bd->flags3C & 2) != 0) {
        if (value < 1.0f) {
            value += delta / (f32)lbl_804D3994;
            value = value < 1.0f ? value : 1.0f;
        }
    } else {
        if (value > 0.0f) {
            value -= delta / (f32)lbl_804D3998;
            value = value > 0.0f ? value : 0.0f;
        }
    }
    blend = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);

    if (fn_802A2080() < 1.0f)
        self->unk91C = blend * (lbl_804D397C - 1.0f) + 1.0f;
    else
        self->unk91C = blend * (lbl_804D3980 - 1.0f) + 1.0f;

    if (HasCondition(self->unk270, 9) || HasCondition(self->unk270, 10) ||
        HasCondition(self->unk270, 11)) {
        fn_80162658(self, self->unk894);
        return 1;
    }

    if (self->unk268 > fn_800BEF9C(self->unk2C4))
        self->unk268 = fn_800BEF9C(self->unk2C4);
    if (fn_800BAF40(owner) == -1) {
        self->unk288 = 0;
        self->unk26C = 0;
    }
    r = gFshSveStates[bd->state].update(self);
    fn_80162658(self, self->unk894);
    if (r != 0) {
        next = FshSveNextState(self);
        if (next != bd->state) {
            if (gFshSveStates[bd->state].leave(self) != 0) {
                gFshSveStates[next].enter(self);
                ConditionSetBit(self->unk270, 0x40, 0);
                ConditionSetBit(self->unk270, 0x41, 0);
                ConditionSetBit(self->unk270, 0x43, 0);
                ConditionSetBit(self->unk270, 0x42, 0);
            }
        }
    }
    return 1;
}

// Releases the per-instance behaviour data; the actor drops back to its
// "no behaviour" state.
void FshSveReleaseBehaviour(Actor* self)
{
    fn_800C9B68();
    VFree(self->beh);
    self->beh = 0;
    self->unk104 = 0;
}

// Installs the behaviour update callback and allocates/fills the 0x54-byte
// per-instance behaviour data. Fx handles and the shared asset are looked up
// once, on the first creation.
void FshSveCreateBehaviour(Actor* self)
{
    BehData* b;

    self->unk104 = (void*)fn_802BB8E0;
    b = (BehData*)VAlloc(0x54);
    if (b == 0) {
        self->beh = 0;
    } else {
        self->beh = b;
        self->unkFC = (void*)FshSveUpdatePossession;
        self->unk604 = (void*)FshSveCheckTargetId;
        self->unk91C = 1.0f;
        b->state = 0;
        b->unk04 = 0.0f;
        b->unk08 = 0;
        b->unk0C = 0.0f;
        b->unk10 = 0.0f;
        b->flags3C = 0;
        b->unk40 = 0.0f;
        b->unk44 = 0xFFFFFFFF;
        b->unk14 = 3.4028235e+38f;
        b->unk24 = (f32)lbl_804D3988;
        b->unk48 = 0;
        b->unk4C = 0;
        b->unk18 = 0;
        b->unk28 = -1;
        b->unk50 = 0;
        b->unk2C = 0.0f;
        b->unk30 = 0;
        b->unk34 = 0.0f;
        b->unk38 = -1;
        ConditionUpdateBit(self->unk270, 6, 1);
        ConditionUpdateBit(self->unk270, 0x22, 1);
        lbl_804D3970 = AssetFind(0xF1754BF2, 0x21C5E0);
        lbl_804D3974 = FxFind("dashin");
        lbl_804D3978 = FxFind("dashout");
        fn_800C9C68(self);
    }
}

// As FshSvePossessOn, for the states that attach while following.
// Raises the attached bit, drops the owner flag and re-registers the owner id against the first slot.
static inline void FshSveMarkOn(Actor* self)
{
    BehData* b = self->beh;

    if ((b->flags3C & 2) == 0) {
        b->flags3C |= 2;
        if (lbl_804D39BC != 0)
            self->flags4C &= ~0x1000u;
        b->unk44 = fn_8016F120(lbl_804D3974, (u8*)self + 0x24);
    }
}

static inline int FshSveWantsMark(Actor* self)
{
    if ((self->beh->flags3C & 2) == 0 &&
        HasCondition(self->unk270, 9) == 0 &&
        HasCondition(self->unk270, 10) == 0)
        return 1;
    return 0;
}

// Per-frame follow-state update. Applies the per-frame shrink to the follow
// offset, verifies the possessed target, maintains the follow condition bits
// and runs the 0x400 "acquire target" handshake.
int FshSveFollowStateUpdate(void* owner)
{
    Actor* target;
    s32 id;
    u32 buf[8];

    if (owner == 0)
        return 0;

    Actor* self = (Actor*)owner;
    BehData* bd = self->beh;
    bd->unk34 -= self->unk138 / self->unk91C;
    if (bd->unk34 <= 0.0f)
        return 1;

    target = (Actor*)FollowGetTargetObj(self->unk270);
    if (target == 0 ||
        (self->unk604 != 0 &&
         ((ActorCheckFn)self->unk604)(self, target->unk38) == 0))
        return 1;

    if (FshSveWantsMark(self)) {
        bd->unk48 = 1;
        FshSveMarkOn(self);
    }

    if (FollowLineCheckActorDist(self, (Actor*)FollowGetTargetObj(self->unk270), 0.8f) != 0 &&
        fn_8029B3B0(self, 0x73B1E248) != 0) {
        ConditionUpdateBit(self->unk270, 0, 1);
        ConditionUpdateBit(self->unk270, 3, 1);
        ConditionUpdateBit(self->unk270, 4, 1);
        if (fn_80162940(self->unk894, 2) != 0 &&
            fn_80162940(self->unk894, 8) != 0 &&
            self->unk5B8 > RandUnit()) {
            fn_80162610(self, self->unk894, 2);
        } else if (fn_80162940(self->unk894, 1) != 0 &&
                   fn_80162940(self->unk894, 4) != 0) {
            fn_80162610(self, self->unk894, 1);
        }
    } else {
        fn_80162610(owner, self->unk894, 0);
        ConditionUpdateBit(self->unk270, 0, 0);
    }

    if (fn_800BAF40(self) == -1) {
        if (target != 0) {
            if (self == 0 || target == 0)
                id = -1;
            else
                id = fn_800B9104(0x4CCF05A5, 0, target->unk38, 0);
            if (id != -1) {
                memset(buf, 0, 0x20);
                if (SendMsg(id, 0x400, buf) == 0 || buf[0] == 0)
                    return 1;
                if (id != bd->unk38) {
                    fn_800BC56C(self, (void*)buf[0]);
                    self->unk288 = 3;
                    bd->unk38 = id;
                    if (fn_800BAF40(self) == -1)
                        return 1;
                }
            } else {
                return 1;
            }
        } else {
            return 1;
        }
    }
    return 0;
}

// Starts a follow: installs the offset-update callback, resets the follow
// state fields and clears the follow condition bit.
int FshSveFollowBegin(void* selfArg)
{
    BehData* bd;

    if (selfArg == 0)
        return 0;
    Actor* self = (Actor*)selfArg;

    bd = self->beh;
    if (bd == 0)
        return 0;

    self->unk10C = (void*)FollowOffsetUpdate;
    self->unk288 = 0;
    self->unk21C = 0;
    self->unk220 = 0;
    fn_800BBCA8(self);
    bd->unk38 = -1;
    ConditionUpdateBit(self->unk270, 0x16, 0);
    fn_8029B070(self, 0x73B1E248);
    return 1;
}

// ---- possession/follow helpers -------------------------------------------


// The same three words, for whole-vector copies.
struct IVec3 {
    int x, y, z;
};

// 4x3 transform written by ActorGetMatrix; the translation occupies the last
// three floats (0x24).
struct Mtx34 {
    f32 m[9]; // 0x00
    f32 tx;   // 0x24
    f32 ty;   // 0x28
    f32 tz;   // 0x2c
};

extern "C" {
extern s32  fn_800B26B8(void* self);
extern s32  fn_800B1EF4(Actor* self, s32 mode);
extern u32  fn_800B1ED4(Actor* self, s32 mode);
extern void fn_800B261C(Actor* self, s32 mode, void* target);
extern s32  fn_800B22F8(Actor* self, s32 mode);
extern void fn_800B2418(f32 value, Actor* self, s32 mode);
extern void fn_800B1F20(Actor* self, s32 mode);
extern void fn_800B1AB8(f32 value, Actor* self, s32 mode, s32 flag);
extern s32  fn_800B2454(Actor* self, s32 mode);
extern void fn_800BB8B8(Actor* self, void* out);
extern void fn_800A025C(void* out, void* mtx, s32 flag);
extern void fn_8016D440(void* out, void* vec);
extern void fn_8016D4EC(void* out, void* euler);
extern void fn_800E1098(void* out, void* in, f32 angle);
extern s32  fn_800BF2D0(void* vec);
extern void fn_800BC5A8(Actor* self, void* vec);
}

extern void FollowSetTargetObj(void* obj, void* target);
extern "C" f32 __fabsf(f32);
extern f32  ActorAimAngleToPos(void* target, Vec3* pos);
extern void ActorGetMatrix(Mtx34* mtx, const Actor* actor);
extern void EulerNormalize(Vec3* out, Vec3* in);
extern "C" double fabs(double x);

// Starts the possession state. The state is switched to 8, the follow-distance
// scale is derived from the actor's current scale, the follow condition bits
// are raised, and the follow target's owner is asked to acknowledge the
// possession with message 0x400.
static inline s32 FshSveTargetId(Actor* self, void* target)
{
    if (self == 0 || target == 0)
        return -1;
    return fn_800B9104(0x4CCF05A5, 0, ((Actor*)target)->unk38, 0);
}

int FshSvePossessionBegin(void* selfArg)
{
    void* target;
    s32 id;
    s32 r;
    u32 buf[8];

    if (selfArg == 0)
        return 0;
    Actor* self = (Actor*)selfArg;
    BehData* bd;

    bd = self->beh;
    bd->state = 8;
    bd->unk30 = 0;
    bd->unk34 = (lbl_804D39CC - lbl_804D39C8) *
                    (1.0f - self->unk904 / (f32)self->unkC4->unk30) +
                lbl_804D39C8;
    ConditionUpdateBit(self->unk270, 4, 1);
    ConditionUpdateBit(self->unk270, 0x16, 1);
    ConditionUpdateBit(self->unk270, 0x17, 1);

    target = FollowGetTargetObj(self->unk270);
    if (target != 0) {
        id = FshSveTargetId(self, target);
        if (id != -1) {
            memset(buf, 0, 0x20);
            r = SendMsg(id, 0x400, buf);
            if (r == 0 || buf[0] == 0)
                return 1;
            fn_800BC56C(self, (void*)buf[0]);
            self->unk288 = 3;
            bd->unk38 = id;
        }
    }
    return 1;
}

// Per-frame target/aim update. Keeps the follow target handshake in sync,
// drops the aim when the target leaves the allowed angle, and otherwise picks
// a random yaw offset, validates it against the world and commits the
// resulting position with fn_800BC5A8.
int FshSveFollowAimUpdate(void* owner)
{
    Actor* self = (Actor*)owner;
    void* target;
    s32 mode;
    f32 angle;
    f32 spread;
    f32 turn;
    Vec3 aim;
    Vec3 euler;
    Mtx34 mtx;

    if (self == 0)
        return 1;

    BehData* bd = self->beh;
    if (self->unk220 != 0)
        return 1;

    target = FollowGetTargetObj(self->unk270);
    mode = fn_800B26B8(self);
    if (mode != 4) {
        if (fn_800B1EF4(self, mode) == 0) {
            if (fn_800B1ED4(self, mode) & 0x200) {
                bd->unk40 = 1.0f;
                bd->unk48 = 1;
                FshSveMarkOn(self);
            }
            fn_800B261C(self, mode, &target);
            fn_800B22F8(self, mode);
            if (target != 0) {
                fn_800B2418(1500000.0f, self, mode);
                fn_800B1F20(self, mode);
                fn_800B1AB8(-1.0f, self, mode, 1);
                FollowSetTargetObj(self->unk270, target);
            } else {
                return 1;
            }
        } else {
            if (fn_800B2454(self, mode) != 0)
                return 1;
            fn_800B2418(1500000.0f, self, mode);
        }
    }

    if (fn_800BAF40(self) == -1) {
        angle = ActorAimAngleToPos(target, &self->unk84);
        if (__fabs(angle) > lbl_804D399C) {
            bd->unk40 = 0.0f;
            FshSveDetachSlot(self);
            return 1;
        }
        bd->unk20 = 0.0f;
    }

    // Ask who currently possesses the follow target; the reply is a single
    // flag in the argument slot following the message hash.
    int linked;

    FshQueryVar((int)((Actor*)target)->unk38, 0x2EAA5F62, &linked);
    if (linked != 0)
        return 1;

    bd->unk20 -= self->unk138;
    if (bd->unk20 <= 0.0f) {
        bd->unk20 = lbl_804D39B0;
        fn_800BB8B8(self, &aim);
        angle = ActorAimAngleToPos(target, &aim);
        if (__fabs(angle) < lbl_804D399C) {
            Vec3 dir = { 0.0f, 0.0f, 0.0f };
            dir.z = angle;
            ActorGetMatrix(&mtx, (Actor*)target);
            fn_800A025C(&aim, &mtx, 1);
            fn_8016D440(&euler, &aim);
            EulerNormalize(&dir, &dir);

            spread = (lbl_804D39A4 - lbl_804D39A0) *
                         RandUnit() + lbl_804D39A0;
            if (bd->unk4C == 0) {
                if (dir.z < 0.0f)
                    spread *= -1.0f;
            } else {
                spread *= bd->unk4C;
            }
            turn = (lbl_804D39AC - lbl_804D39A8) *
                       RandUnit() + lbl_804D39A8;
            euler.z += spread + dir.z;
            fn_8016D4EC(&aim, &euler);
            fn_800E1098(&aim, &aim, turn);
            aim.x += mtx.tx;
            aim.y += mtx.ty;
            aim.z += mtx.tz;
            if (fn_800BF2D0(&aim) == -1) {
                if (bd->unk4C == 0) {
                    spread *= -2.0f;
                    euler.z += spread;
                    fn_8016D4EC(&aim, &euler);
                    fn_800E1098(&aim, &aim, turn);
                    aim.x += mtx.tx;
                    aim.y += mtx.ty;
                    aim.z += mtx.tz;
                    if (fn_800BF2D0(&aim) == -1) {
                        FshSveDetachSlot(self);
                        bd->unk40 = 0.0f;
                        return 1;
                    }
                } else {
                    FshSveDetachSlot(self);
                    bd->unk40 = 0.0f;
                    return 1;
                }
            }
            if (spread < 0.0f)
                bd->unk4C = -1;
            else
                bd->unk4C = 1;
            fn_800BC5A8(self, &aim);
            self->unk288 = 3;
        }
    }
    return 0;
}

// State-entry check callback: this behaviour accepts entry unconditionally.
int FshSveCheckEnter(void)
{
    return 1;
}

// Prepares the follow state: switches to state 7, clears the force counter and
// the follow condition bits, re-acquires the follow target and resets the aim
// timer that drives the next attack.
int FshSvePrepareFollow(void* selfArg)
{
    Actor* self;
    BehData* bd;
    void* target;
    s32 mode;

    if (selfArg == 0)
        return 0;
    self = (Actor*)selfArg;

    bd = self->beh;
    bd->state = 7;
    self->unk288 = 0;
    bd->unk4C = 0;
    fn_800BBCA8(self);
    ConditionUpdateBit(self->unk270, 4, 1);
    ConditionUpdateBit(self->unk270, 3, 0);
    mode = fn_800B26B8(self);
    if (mode == 4)
        return 0;
    fn_800B261C(self, mode, &target);
    if (target == 0)
        return 0;
    FollowSetTargetObj(self->unk270, target);
    bd->unk20 = 0.0f;
    return 1;
}

// Follow-state update while the follow target is being validated: keeps the
// follow conditions in sync, republishes the follow FX when the target is
// grabbed and drops the follow when the target is out of range.
int FshSveFollowTargetUpdate(void* owner)
{
    Actor* self = (Actor*)owner;
    BehData* bd;
    void* target;
    void* cur;
    s32 mode;

    if (self == 0)
        return 0;

    bd = self->beh;
    target = FollowGetTargetObj(self->unk270);
    mode = fn_800B26B8(self);
    if (target == 0) {
        ConditionUpdateBit(self->unk270, 4, 0);
        return 1;
    }

    if (mode <= 1) {
        fn_800B22F8(self, mode);
        if (fn_800B1EF4(self, mode) == 0) {
            fn_800B261C(self, mode, &cur);
            if (fn_800B1ED4(self, mode) & 0x200) {
                bd->unk40 = 1.0f;
                bd->unk48 = 1;
                FshSveMarkOn(self);
            }
            if (target != 0 && target != cur) {
                fn_800B1F20(self, mode);
                fn_800B2418(1500000.0f, self, mode);
                fn_800B1AB8(-1.0f, self, mode, 1);
            }
        }
    } else {
        if (fn_800B1EF4(self, mode) == 0)
            return 1;
    }

    if (FshSveWantsMark(self)) {
        bd->unk48 = 0;
        FshSveMarkOn(self);
    }

    if (FollowLineCheckActorDist(self, target, 1.0f) != 0)
        return 1;

    if (fn_800BAF40(self) == -1) {
        fn_800BC56C(self, target);
        self->unk288 = 3;
    }
    return 0;
}

// Cancels the follow: clears the follow state and reports success.
int FshSveFollowCancel(void* self)
{
    fn_800BBCA8(self);
    return 1;
}

// Switches the behaviour to state 6 and re-targets the current follow target:
// the follow condition bits are raised, the possession target is committed
// with fn_800BC56C and the possession state is set to 3. Returns 0 when the
// actor follows nothing or the mode is 4.
int FshSveRetargetState(void* owner)
{
    BehData* bd;
    void* target;
    s32 mode;

    if (owner == 0)
        return 0;

    Actor* self = (Actor*)owner;
    bd = self->beh;
    bd->state = 6;
    ConditionUpdateBit(self->unk270, 3, 1);
    mode = fn_800B26B8(owner);
    if (mode == 4)
        return 0;
    fn_800B261C(self, mode, &target);
    if (target == 0)
        return 0;
    FollowSetTargetObj(self->unk270, target);
    fn_800BC56C(self, target);
    self->unk288 = 3;
    return 1;
}

// ---- main per-frame update -----------------------------------------------

struct ZoneList;
typedef int (*ZoneWalkFn)(u32, u32, f32, int);

void TalkPlay(void* owner, int id);
f32  OwnerValue(Owner* owner, void* target);
void ZoneWalkNodes(ZoneList* list, ZoneWalkFn cb, int arg);

extern "C" {

s32  fn_800BB218(Actor* self, void* unk2c4, Vec3* pos, Vec3* target,
                 Actor* owner, f32* angle, s32* out1, s32* out2, f32 scale);
f32  fn_800E1020(Vec3* vec);
void fn_800BAFF8(f32 a, f32 b, Actor* self, Vec3* dir, s32 c, s32 d, Vec3* out);
void fn_800CCA88(Actor* self, void* data);
}

u32 FshSveZoneCheckOwner(void* node, Owner* owner, s32* out);

// Counts the talk timer down and plays line 5 or 6 when it runs out, depending on what the zone walk found.
// Inline: retail tests the actor for null again here although FshSveMainUpdate already did.
static inline void FshSveTalkUpdate(Actor* self)
{
    if (self == 0)
        return;

    BehData* b = self->beh;

    b->unk04 -= self->unk138;
    if (b->unk04 <= 0.0f) {
        s32 died = 0;

        ZoneWalkNodes((ZoneList*)((u8*)self + 0x658),
                      (ZoneWalkFn)FshSveZoneCheckOwner, (int)&died);
        if (died != 0)
            TalkPlay((void*)OwnerId((Owner*)self), 6);
        else
            TalkPlay((void*)OwnerId((Owner*)self), 5);
        b->unk04 = 0.0f;
    }
}

// Main per-frame update of the possessed actor: keeps the follow handshake in
// sync, runs the 0x400/0x41E possession handshake, starts and stops the
// "being possessed" behaviour bit, drives the in/out movement towards the
// target and feeds the idle/approach timers with random values. Returns 1
// when the state machine must not fall through this frame, 0 otherwise.
int FshSveMainUpdate(void* owner)
{
    Actor* self = (Actor*)owner;
    s32 mode;
    f32 f31;
    f32 f30;
    f32 dist;
    f32 angle;
    u32 buf[8];
    Vec3 pos;
    Vec3 dir;
    void* target;
    s32 out1;
    s32 out2;
    f32 scale;

    if (self == 0)
        return 0;

    BehData* bd = self->beh;
    mode = fn_800B26B8(self);
    if (mode != 4) {
        fn_800B261C(self, mode, &target);
        fn_800B22F8(self, mode);
        if (fn_800B1EF4(self, mode) == 0) {
            if (fn_800B1ED4(self, mode) & 0x200) {
                bd->unk40 = 1.0f;
                bd->unk48 = 1;
                FshSveMarkOn(self);
            }
            if (target != 0 && fn_800B22F8(self, mode) <= 1) {
                fn_800B2418(1500000.0f, self, mode);
                fn_800B1F20(self, mode);
                fn_800B1AB8(-1.0f, self, mode, 1);
                FollowSetTargetObj(self->unk270, target);
            }
        } else {
            if (fn_800B2454(self, mode) != 0)
                return 1;
            fn_800B2418(1500000.0f, self, mode);
        }
        if (target != FollowGetTargetObj(self->unk270))
            FollowSetTargetObj(self->unk270, target);
    }

    target = FollowGetTargetObj(self->unk270);
    if (target == 0 ||
        (self->unk604 != 0 &&
         ((ActorCheckFn)self->unk604)(self, ((Actor*)target)->unk38) == 0)) {
        RangeResetPending(self->unk270);
        return 1;
    }

    SendMsg((int)((Actor*)target)->unk38, 0x400, buf);
    if (buf[6] & 2)
        FshSveTalkUpdate(self);

    if (OwnerValue((Owner*)self, target) > (f32)self->unkC4->unkC8 ||
        FollowLineCheckActorDist(self, target, 0.8f) == 0)
        return 1;

    if ((buf[6] & 2) == 0) {
        f31 = 1.0f;
        f30 = -1.0f;
        if (FshSveWantsMark(self)) {
            bd->unk48 = 1;
            FshSveMarkOn(self);
        }
    } else {
        // message 0x41E: ask the possession target whether it accepts the link
        int linked;

        FshQueryVar((int)((Actor*)target)->unk38, 0x2EAA5F62, &linked);
        if (linked != 0) {
            if ((bd->flags3C & 2) == 0) {
                if (FshSveWantsMark(self)) {
                    bd->unk48 = 1;
                    FshSveMarkOn(self);
                }
            } else {
                f31 = 1.0f;
                f30 = -1.0f;
            }
        } else {
            s32 possessed = bd->flags3C & 2;

            if (possessed != 0 && bd->unk48 != 0) {
                bd->unk40 = 0.0f;
                FshSveDetachSlot(self);
            } else if (possessed != 0 || bd->unk30 != 0) {
                return 1;
            }
            f31 = 1.0f;
            f30 = -1.0f;
        }
    }

    if (1.0f == bd->unk40) {
        if (FshSveWantsMark(self)) {
            bd->unk48 = 0;
            FshSveMarkOn(self);
        }
    }

    if (f31 <= 0.0f)
        fn_8029B070(self, 0x73B1E248);
    if (f30 <= 0.0f)
        fn_8029B070(self, 0x86A69297);

    bd->unk1C = bd->unk1C - self->unk138;

    if (fn_80162940(self->unk894, 2) != 0 &&
        fn_80162940(self->unk894, 8) != 0 &&
        f30 >= RandUnit() &&
        fn_8029B3B0(self, 0x86A69297) != 0) {
        angle = ActorAimAngleToPos(target, &self->unk84);
        if (__fabsf(angle) < 90.0f ||
            (bd->unk1C = bd->unk1C - self->unk138) <= 0.0f) {
            if (fn_8029B3B0(self, 0x86A69297) != 0) {
                bd->unk1C = 6000.0f;
                fn_80162610(self, self->unk894, 2);
            }
        }
    } else if (fn_80162940(self->unk894, 1) != 0 &&
               fn_80162940(self->unk894, 4) != 0 &&
               f31 >= RandUnit() &&
               fn_8029B3B0(self, 0x73B1E248) != 0) {
        fn_80162610(self, self->unk894, 1);
    }

    if (fn_80162940(self->unk894, 0x800) != 0) {
        ConditionUpdateBit(self->unk270, 0x1D, 1);
        fn_800BC56C(self, target);
        self->unk288 = 3;
    } else if (fn_80162940(self->unk894, 0x400) != 0) {
        // move to the possession point in front of the target
        dir.x = (f32)*(s32*)((u8*)target + 0x24);
        dir.y = (f32)*(s32*)((u8*)target + 0x28);
        dir.z = (f32)*(s32*)((u8*)target + 0x2C);
        dir.x = self->unk84.x - dir.x;
        dir.y = self->unk84.y - dir.y;
        dir.z = self->unk84.z - dir.z;
        fn_800E1098(&dir, &dir, 2000.0f);
        pos.x = dir.x + self->unk84.x;
        pos.y = dir.y + self->unk84.y;
        pos.z = dir.z + self->unk84.z;
        if (fn_800BB218(self, self->unk2C4, &self->unk84, &pos, self, &scale, &out1, &out2,
                        *(f32*)((u8*)self + 0x900)) != 0) {
            f32 t = fn_800E1020(&dir);

            t *= 1.0f - scale;
            fn_800BAFF8(scale, t, self, &dir, out1, out2, &pos);
        }
        if (fn_800BF2D0(&pos) == fn_800BF2D0(&self->unk84)) {
            ConditionUpdateBit(self->unk270, 0x1D, 1);
            fn_800BC5A8(self, &pos);
            self->unk288 = 3;
        }
    } else if (fn_800BAF40(self) != -1) {
        dist = OwnerValue((Owner*)self, target);
        if (MemFlagIsSet(self->unk270, 0x1D) != 0 &&
            dist > (f32)*(u16*)((u8*)self + 0x8B2) &&
            dist < (f32)*(u16*)((u8*)self + 0x8B4)) {
            ConditionUpdateBit(self->unk270, 0x1D, 0);
            fn_800BBCA8(self);
        }
    } else {
        angle = ActorAimAngleToPos(target, &self->unk84);
        if (__fabsf(angle) < 4.0f) {
            bd->unk10 = bd->unk10 - self->unk138;
            if (bd->unk10 < 0.0f) {
                bd->unk08 = 0;
                fn_800CCA88(self, &bd->unk08);
                bd->unk10 = 500.0f * RandUnit() +
                            300.0f;
            }
        }
    }
    return 0;
}

// Drop whatever this actor is holding: clear the carry conditions, empty the
// attached object list and unregister the two status behaviours.
bool FshSveClearHeld(void* owner)
{
    if (owner == 0)
        return false;
    Actor* self = (Actor*)owner;
    ConditionUpdateBit(self->unk270, 0, 0);
    ConditionUpdateBit(self->unk270, 4, 0);
    fn_80162610(owner, self->unk894, 0);
    fn_8029B070(self, 0x73b1e248);
    fn_8029B070(self, 0x86a69297);
    return true;
}

// Begin the throw/drop state: fix the behaviour state at 5, seed the two
// timers, and hand the current follow target to the slot's physics mode.
int FshSveThrowBegin(void* owner)
{
    Actor* self = (Actor*)owner;
    void* target;
    s32 mode;

    if (self == 0)
        return 0;

    BehData* bd = self->beh;
    bd->state = 5;
    bd->unk04 = 0.0f;
    bd->unk10 = 500.0f * RandUnit() + 300.0f;
    bd->unk1C = 6000.0f;
    ConditionUpdateBit(self->unk270, 4, 1);
    ConditionUpdateBit(self->unk270, 3, 1);
    self->unk288 = 0;

    mode = fn_800B26B8(self);
    if (mode < 4 && fn_800B1EF4(self, mode) == 0) {
        if (fn_800B1ED4(self, mode) & 0x200) {
            bd->unk40 = 1.0f;
            bd->unk48 = 1;
            FshSveMarkOn(self);
        }
        fn_800B1F20(self, mode);
        fn_800B1AB8(-1.0f, self, mode, 1);
        fn_800B261C(self, mode, &target);
        if (target != 0)
            FollowSetTargetObj(self->unk270, target);
        else
            return 0;
    }
    return 1;
}

// Releases whatever the actor currently holds through the shared follow
// helper and reports that the transition succeeded.
int FshSveReleaseSignal(Actor* self)
{
    fn_800BBCA8(self);
    return 1;
}

// Puts the actor into its ranged state: state 3 on the actor, state 4 on the
// behaviour record, condition bit 3 set and the range tracker reset.
int FshSveEnterRangedState(Actor* self)
{
    BehData* bd;

    if (self == 0)
        return 0;

    bd = self->beh;
    self->unk288 = 3;
    bd->state = 4;
    ConditionUpdateBit(self->unk270, 3, 1);
    RangeResetPending(self->unk270);
    return 1;
}

// State-leave check: releases the follow helpers and reports success.
bool FshSveCheckLeave(void* self)
{
    fn_800BBCA8(self);
    return true;
}

// Puts the actor into its quiet range state: actor status 3, behaviour state 3,
// condition bit 3 raised and the range tracker reset.
bool FshSveEnterIdleState(void* p)
{
    Actor* self = (Actor*)p;
    BehData* bd;

    if (self == 0)
        return false;
    bd = self->beh;
    self->unk288 = 3;
    bd->state = 3;
    ConditionUpdateBit(self->unk270, 3, 1);
    RangeResetPending(self->unk270);
    return true;
}

// Follow/range helpers used by the update below (C++ linkage, mangled in
// symbols.txt).
int  RangeIsIdle(void* obj);
void FollowSetTargetVec(void* obj, Vec3* vec);
void OwnerSlotGetPosition(s32 self, s32 mode, f32* out);
int  FollowLineCheckSweep(void* obj, f32* out);
f32  OwnerValue(Owner* owner, Vec3* target);

// The follow range: the type's limit, at most 8000.
static inline s32 FshSveFollowBound(Actor* self)
{
    s32 range = 8000;
    if (self->unkC4->unkC8 < range)
        range = self->unkC4->unkC8;
    return range;
}

// Per-frame follow update of the possessed actor. Keeps the possession handshake
// in sync, steers the follow range towards the owner slot position, and pushes
// the actor towards state 4 when it gets close enough. Returns 1 when the state
// machine must not fall through this frame, 0 otherwise.
int FshSveFollowUpdate(void* owner)
{
    Actor* self = (Actor*)owner;
    BehData* bd;
    s32 mode;
    s32 r;
    Vec3 pos;

    if (self == 0)
        return 0;

    bd = self->beh;
    mode = fn_800B26B8(self);
    if (mode != 4) {
        if (fn_800B1EF4(self, mode) == 0 || fn_800B2454(self, mode) == 0) {
            if (fn_800B1ED4(self, mode) & 0x200) {
                bd->unk40 = 1.0f;
                bd->unk48 = 1;
                FshSveMarkOn(self);
            }

            if (RangeIsIdle(self->unk270) != 0) {
                fn_800B1F20(self, mode);
                OwnerSlotGetPosition((s32)self, mode, &pos.x);
                FollowSetTargetVec(self->unk270, &pos);
                fn_800BC5A8(self, &pos);
            } else {
                if (fn_800B1EF4(self, mode) == 0) {
                    RangeResetPending(self->unk270);
                    self->unk268 = fn_800B22F8(self, mode);
                    return 1;
                }
                r = fn_800B22F8(self, mode);
                if (r < 2) {
                    self->unk268 = r;
                    return 1;
                }
            }
        }
    } else {
        self->unk268 = 4;
        return 1;
    }

    r = fn_800BAF40(self);
    if (r == -1) {
        self->unk288 = 0;
    } else {
        if (bd->state == 2) {
            self->unk288 = 2;
        } else {
            self->unk288 = 3;
        }
        if (FollowLineCheckSweep(self, &self->unk2B4.x) == 0 ||
            OwnerValue((Owner*)self, &self->unk2B4) > (f32)FshSveFollowBound(self)) {
            fn_800B2418(1500000.0f, self, mode);
        } else {
            self->unk268 = 4;
            fn_800B2418(1.0f, self, mode);
            return 1;
        }
    }
    return 0;
}

// Clears the follow registration and reports success; used as a small state
// handler.
int FshSveFollowExit(void* self)
{
    fn_800BBCA8(self);
    return 1;
}

// State-entry handler for the grab state: actor status 2, behaviour state 2,
// condition bit 3 raised and the range tracker reset.
bool FshSveEnterGrabState(void* p)
{
    Actor* self = (Actor*)p;
    BehData* bd;

    if (self == 0)
        return false;
    bd = self->beh;
    self->unk288 = 2;
    bd->state = 2;
    ConditionUpdateBit(self->unk270, 3, 1);
    RangeResetPending(self->unk270);
    return true;
}

// Per-frame possession follow process: refreshes the target slot from the
// current physics mode, raises the "being held" bit when the mode reports it,
// keeps the follow target and the possession state consistent and drops the
// possession when the target object goes away. Returns 1 when the state
// machine must not fall through this frame.
int FshSveFollowStateProcess(Actor* self)
{
    BehData* bd;
    s32 mode;

    if (self == 0)
        return 0;

    bd = self->beh;
    mode = fn_800B26B8(self);
    if (mode != 4) {
        self->unk268 = fn_800B22F8(self, mode);
        if (fn_800B1ED4(self, mode) & 0x200) {
            bd->unk40 = 1.0f;
            bd->unk48 = 1;
            bd = self->beh;
            if ((bd->flags3C & 2) == 0) {
                bd->flags3C |= 2;
                if (lbl_804D39BC != 0)
                    self->flags4C &= ~0x1000u;
                bd->unk44 = fn_8016F120(lbl_804D3974, (u8*)self + 0x24);
            }
        }
        if (MemFlagIsSet(self->unk270, 5) == 0)
            return 1;
    }

    if (self->unk220 == 0 && MemFlagIsSet(self->unk270, 5) == 0)
        return 1;

    if (self->unk220 == 2) {
        self->unk10C = (void*)fn_800C748C;
        if (FollowGetTargetObj(self->unk270) != (void*)self->unk22C) {
            FollowSetTargetObj(self->unk270, (void*)self->unk22C);
            if (self->unk21C != 0) {
                self->unk288 = self->unk21C;
                fn_800BC56C(self, (void*)self->unk22C);
            }
        }
        if (fn_800BAF40(self) == -1 && self->unk21C != 0) {
            FollowSetTargetObj(self->unk270, 0);
            self->unk288 = 0;
        }
    } else {
        self->unk288 = 0;
    }
    return 0;
}


// Reinstalls the follow offset-update callback and clears the follow-block
// condition bit; the "held" state (4) falls back to idle.
int FshSveFollowOffsetResume(Actor* self)
{
    if (self == 0)
        return 0;

    self->unk10C = (void*)FollowOffsetUpdate;
    if (self->unk220 == 4)
        self->unk220 = 0;
    if (HasCondition(self->unk270, 0xd) != 0)
        ConditionSetBit(self->unk270, 0xd, 0);
    return 1;
}

// State callback: marks the behaviour as entered (state 1).
int FshSveEnterReturnState(Actor* self)
{
    if (self == 0)
        return 0;

    self->beh->state = 1;
    return 1;
}

// Checks the current behaviour state: on the "detach" flag it clears the
// attach state and caches the follow target, then reports whether the
// actor is still busy (state 4 or a pending possession request).
int FshSveBehCheckDetach(void* owner)
{
    Actor* self = (Actor*)owner;
    BehData* beh;
    int state;
    void* target;

    if (self == 0) {
        return 0;
    }
    beh = self->beh;
    state = fn_800B26B8(self);
    if (state != 4) {
        fn_800B261C(self, state, &target);
        if (fn_800B1ED4(self, state) & 0x200) {
            beh->unk40 = 1.0f;
            beh->unk48 = 1;
            FshSveMarkOn(self);
        }
        if (target != 0) {
            self->unk268 = fn_800B22F8(self, state);
            return 1;
        }
    }
    if (self->unk220 != 0) {
        return 1;
    }
    return 0;
}

// Query callback that always reports "yes".
int FshSveAlwaysTrue(void)
{
    return 1;
}

// Clears the follow target slot and the possession status of a valid actor;
// reports whether the pointer was non-null.
bool FshSveFollowTargetReset(Actor* self)
{
    if (self == 0)
        return false;
    self->beh->state = 0;
    self->unk288 = 0;
    fn_800BBCA8(self);
    return true;
}

// Picks the state that follows the current one. The follow-line flag at
// BehData::0x3c and the current follow mode decide whether the actor keeps
// following, asks the target with message 0x41E, or drops back to an idle
// state.
// Range state towards a follow target (2 = in range, 3 = too far or out of
// sight); retail expands it twice in FshSveNextState.
static inline int FshRangeLimit(Actor* self)
{
    return self->unkC4->unkC8 < 8000 ? self->unkC4->unkC8 : 8000;
}

static inline int FshTargetRange(Actor* self, void*& target)
{
    if (FollowLineCheckActorDist(self, target, 1.0f) == 0
        || OwnerValue((Owner*)self, target) > (f32)FshRangeLimit(self))
        return 3;
    return 2;
}

u32 FshSveNextState(void* owner)
{
    Actor* self = (Actor*)owner;
    s32 count;
    BehData* bd;
    void* target;
    u32 state;
    s32 mode;

    if (self == 0)
        return 0;

    bd = self->beh;
    count = self->unk268;
    mode = fn_800B26B8(self);
    target = FollowGetTargetObj(self->unk270);

    if ((bd->flags3C & 1) != 0 && target != 0) {
        state = FshTargetRange(self, target);
    } else if (MemFlagIsSet(self->unk270, 5) != 0) {
        state = 4;
    } else if (count <= 1 || (bd->flags3C & 1) != 0) {
        if (mode == 4) {
            state = 0;
        } else {
            fn_800B261C(self, mode, &target);
            if (target == 0)
                state = 1;
            else
                state = FshTargetRange(self, target);
        }
    } else {
        if (count <= 3)
            state = 1;
        else
            state = 0;
    }

    switch (state) {
    case 4:
        return 1;
    case 1:
        if (count == 1)
            return 4;
        return (count == 2) ? 3 : 0;
    case 2: {
        int reply;

        FshQueryVar(*(int*)((u8*)target + 0x38), 0x2EAA5F62, &reply);
        if (bd->unk30 == 0) {
            if (reply != 0)
                return 5;
            return (bd->flags3C & 2) ? 7 : 5;
        }
        return 8;
    }
    case 3:
        return 6;
    case 0:
        return self->unk220 != 0;
    default:
        return 0;
    }
}

// argument block for the 0x401 owner query: the callee fills in the float
struct FshPossessQuery {
    s32 owner;  // 0x00
    u32 unk04;  // 0x04
    u32 unk08;  // 0x08
    u32 unk0C;  // 0x0c
    f32 result; // 0x10
};

// object receiving the query, with its message entry at 0x30
struct FshOwnerObj {
    u8   unk00[0x30];                // 0x00
    void (*msg)(s32 id, void* args); // 0x30
};

// Zone-walk callback (0x802BE5C8): ask one candidate owner whether possession
// succeeded and report it through the walker's user word. Return 1 to continue.
u32 FshSveZoneCheckOwner(void* node, Owner* owner, s32* out)
{
    FshPossessQuery q;

    if (OwnerId(owner) != -1) {
        q.owner = (s32)owner;
        ((FshOwnerObj*)owner)->msg(0x401, &q);
        if (q.result > 0.0f)
            *out = 1;
    }
    return 1;
}

// Marks the behaviour as taken over by a possession slot (once).
static inline void FshSveMarkSlot(Actor* self)
{
    BehData* b = self->beh;

    if ((b->flags3C & 2) == 0) {
        b->flags3C |= 2;
        if (lbl_804D39BC != 0)
            self->flags4C &= ~0x1000u;
        b->unk44 = fn_8016F120(lbl_804D3974, self->unk24);
    }
}

// Per-frame possession update (0x802BE640): refresh the owner slots, then let
// the first slot that requests possession take the behaviour over.
u32 FshSveUpdatePossession(void* p)
{
    u8* slot;
    Actor* self = (Actor*)p;
    BehData* bd = self->beh;
    s32 i;

    if (MemFlagIsSet(self->unk270, 5) == 0) {
        fn_800B2E34(self, 0, 1);
        fn_800B3164(self, 0, 1);
        fn_800CECCC(self);
    } else {
        OwnerUpdateSlots((Owner*)self);
    }

    for (i = 0, slot = (u8*)self; i < 4; i++, slot += 0x28) {
        u32 flags = *(u32*)(slot + 0x144);

        if ((flags & 1) != 0) {
            if ((flags & 4) == 0) {
                if ((*(u32*)(slot + 0x158) & 0x200) != 0) {
                    bd->unk40 = 1.0f;
                    bd->unk48 = 1;
                    FshSveMarkSlot(self);
                }
            }
        }
    }
    return 1;
}

// Argument block for the 0x400 target query, filled by the queried actor.
struct FshTargetQuery {
    void* obj;                // 0x00
    u8    unk04[0x0C - 0x04]; // 0x04
    s32   alive;              // 0x0c
    u8    unk10[0x18 - 0x10]; // 0x10
    u32   flags;              // 0x18
    u32   unk1C;              // 0x1c
};

// Target-check callback stored at Actor::0x604 (0x802BE740): asks the target
// actor's 0x400 query for its state and decides whether the possession link is
// still valid for this target type (target id high byte).
u32 FshSveCheckTargetId(void*, u32 targetId)
{
    FshTargetQuery q;
    u32 type;

    memset(&q, 0, sizeof(q));
    if (SendMsg((int)targetId, 0x400, &q) == 0 || q.obj == 0)
        return 0;
    type = targetId >> 24;
    switch (type) {
    case 0x13:
        if (HasCondition((u8*)q.obj + 0x270, 0xb) != 0 || q.alive == 0 || (q.flags & 1) != 0)
            return 0;
        return (q.flags >> 1) & 1;
    case 2:
        if (q.alive == 0 || (q.flags & 2) == 0)
            return 0;
        return 1;
    default:
        return 1;
    }
}

extern "C" {
}

// Prefix of the player object used by the 0x40A query: the host table at
// 0x26c4 holds, per player index, the object the player currently possesses.
struct FshPlayerObj {
    u8    unk00[0x26C4]; // 0x00
    void* hosts[8];      // 0x26c4
    void* unk26E4;       // 0x26e4
};

// Argument block for the 0x400 actor query: the actor and its owner id.
struct FshActorQuery {
    Actor* actor; // 0x00
    s32    owner; // 0x04
    u32    unk08[6]; // 0x08 (the 0x400 query is 0x20 bytes)
};

// Argument block for the 0x40B scene query. The first word is left for the
// receiver.
struct FshSceneQuery {
    u32 unk00; // 0x00
    u32 unk04; // 0x04
    u32 hash;  // 0x08
    s32 unk0C; // 0x0c
    u32 unk10; // 0x10
};

int           PlayerInHost(Actor* self);
FshPlayerObj* GetPlayer(void);
int           ActorAnimState(int handle, u32 id);
int           ActorPlayAnim(int owner, u32 anim, int arg);

// Id of the object the player currently hosts.
static inline u32 FshSveHostId(FshPlayerObj* player)
{
    return *(u32*)player->hosts[PlayerInHost((Actor*)player)];
}

// Message 0x40A handler (0x802BE828): validates an animation query against the
// actor, its owner, the current player host and the follow conditions, then
// asks the actor to play the animation named "QUERY".
u32 FshSveQueryResponse(MsgArg* args)
{
    FshActorQuery q;
    FshSceneQuery r;
    Actor* actor = (Actor*)args[0].p;
    BehData* beh = actor->beh;
    FshPlayerObj* player;
    s32 mode;

    q.actor = (Actor*)args[0].p;
    q.owner = OwnerId((Owner*)args[0].p);
    ((FshOwnerObj*)args[0].p)->msg(0x400, &q);

    if (ActorPlayAnim(OwnerId((Owner*)actor), FshNameHash("QUERY", args[2].u), args[1].i) != 0) {
        args[3].u = 0;
        return 1;
    }
    if (fn_80049940() != 0) {
        if (args[2].u == 0x7C44EC3D) {
            args[3].u = 0xA53F7E23;
            return 1;
        }
        return 0;
    }
    if (MemFlagIsSet(actor->unk270, 0xb) != 0)
        return 1;
    if (beh->unk14 < lbl_804D3984)
        return 1;
    if (HasCondition(actor->unk270, 10) != 0 ||
        HasCondition(actor->unk270, 9) != 0)
        return 0;
    if (args[2].u == 0x3CA34BD6 &&
        MemFlagIsSet(actor->unk270, 0x20) == 0) {
        args[3].u = 0x1379C466;
        return 1;
    }
    if (ActorAnimState((int)actor->unk38, 0xDC35206A) == 0)
        return 0;
    if (HasCondition(actor->unk270, 0xb) != 0)
        return 0;
    player = GetPlayer();
    if (player == 0)
        return 0;
    if (player->unk26E4 != 0 &&
        (int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 1)
        return 0;
    if (FshSveHostId(player) == 0x04624485 ||
        FshSveHostId(player) == 0x00013C05 ||
        FshSveHostId(player) == 0xE0AB9B4F ||
        FshSveHostId(player) == 0x0000FFF5)
        return 0;
    if (MemFlagIsSet(actor->unk270, 0x1e) != 0)
        return 0;
    if (args[2].u == 0x7C44EC3D) {
        mode = fn_800B26B8(actor);
        if (mode != 4 && fn_800B22F8(actor, mode) <= 1)
            return 0;
    }
    r.unk04 = 0;
    r.unk0C = -1;
    args[3].u = 0x272CAC;
    r.hash = args[3].u;
    SendMsg(args[1].i, 0x40B, &r);
    return 1;
}



extern "C" {
void* fn_800AFD48(void* actor, s32* out, s32 mode);
void* fn_8003A1F0(void* handle, u32 id, int shape);
void  fn_8003F15C(void* a, void* b, u32 c, void* d, void* e, f32 f);
void  fn_800C9970(Actor* actor);
void  fn_80158C3C(void* obj, u32 hash, s32 a, s32 b, s32 c, s32 d, s32 e);
int   fn_800BA84C(int a);
int   fn_800BA7FC(int a);
s32   fn_80049660(void* player);
s32   fn_800CC21C(void);
}
f32   GfxOwnerBrightness(u32 id);
struct Skin;
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, f32 t);
int   HazardCreate(Actor* owner, int id, Vec3* pos, int type, int sound, f32 w, f32 h, f32 d, f32 s);
int   ModelAnimate(int a, char* b, int c);
void  HazardDestroy(int id);
s32   Fn80080FA8(void);

static inline f32 Min(f32 a, f32 b) { return a < b ? a : b; }

static inline f32 Clamp01(f32 x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

// Per-frame update (message 0). Asks the follow target whether it is still
// linked, plays the release animation, blends the skin tint from the fade
// timer, keeps the possession hazard in sync and finally tests the actor's
// conditions before refreshing the possession host outline.
u32 FshSveFrameUpdate(MsgArg* args)
{
    Actor* actor = (Actor*)args[0].p;
    BehData* beh = actor->beh;
    void* shape;
    void* handle;
    int reply = 0;
    void* target = FollowGetTargetObj(actor->unk270);

    if (target != 0) {
        // message 0x41E: ask the follow target for its link state
        FshQueryVar((int)*(u32*)((u8*)target + 0x38), 0x2EAA5F62, &reply);
    }

    if (*(f32*)((u8*)actor + 0x13C) > 20000.0f)
        ActorPlayAnim((int)(u32)actor->unk38, 0xDBE2CAE6,
                      (int)(u32)actor->unk38);
    *(f32*)((u8*)actor + 0x13C) = 0.0f;

    s32 animState;
    handle = fn_800AFD48(actor, &animState, 0);
    int anim = ModelAnimate((int)*(u32*)((u8*)actor + 0xCC), 0, 0);
    shape = fn_8003A1F0(handle, *(u32*)((u8*)actor + 0xF0), anim);
    void* skin = args + 4;
    fn_800C9970(actor);

    if (beh->unk14 < lbl_804D3984) {
        f32 t;
        if (beh->unk14 < 200.0f)
            t = beh->unk14 / 200.0f;
        else if (beh->unk14 > lbl_804D3984 - 200.0f)
            t = (lbl_804D3984 - beh->unk14) / 200.0f;
        else
            t = 1.0f;

        if (beh->unk18 != 0) {
            fn_80158C3C(&actor->unk84, 0x39FD698D, -1, -1, -1, -1, -1);
            if (beh->unk28 != -1) {
                HazardDestroy(beh->unk28);
                beh->unk28 = -1;
            }
            beh->unk28 = HazardCreate(0, (int)(u32)actor->unk38,
                                      &actor->unk84, 0x403548D0,
                                      (int)(u32)actor->unk38, 0.0f,
                                      512.0f, 1000.0f, 1000.0f);
            beh->unk18 = 0;
        }
        skin = (void*)SkinBlendTint((Skin*)(args + 4), 0, 0xFF, 0, t);
    } else if ((beh->flags3C & 2) != 0 && reply == 0) {
        // Retail works the tint out as in FSHSVEVisualUpdate (u_801AADA8) but leaves the skin as it is: only the
        // compares of the unused result are left.
        f32 ratio = (*(f32*)((u8*)actor + 0x91C) - 1.0f) / Min(lbl_804D3980, lbl_804D397C);
        f32 level = Clamp01(ratio);
        f32 blend = Clamp01(level);
    } else {
        skin = args + 4;
    }

    if (beh->unk28 != -1 && beh->unk14 >= lbl_804D3984) {
        HazardDestroy(beh->unk28);
        beh->unk28 = -1;
    }

    if (*(s32*)((u8*)actor + 0x8F8) == 6) {
        f32 total = (f32)fn_800BA84C(9);
        f32 level = Clamp01((total - *(f32*)((u8*)actor + 0x8FC)) / total);
        if (level > 0.0f)
            fn_8003F15C(handle, shape, *(u32*)((u8*)actor + 0xD0), args + 4, 0, level);
        return 1;
    } else {
        if ((beh->flags3C & 2) != 0 && reply == 0) {
            if (lbl_804D579C != 0) {
                fn_8003F15C(handle, shape, *(u32*)((u8*)actor + 0xD0), args + 4,
                            &sFadeSkin, 1.0f);
                fn_8003F15C(handle, shape, *(u32*)((u8*)actor + 0xD0), args + 4,
                            &sFadeSkin2, 1.0f);
            } else {
                f32 v = (f32)lbl_804D39B4;
                fn_8003F15C(handle, shape, *(u32*)((u8*)actor + 0xD0), args + 4, 0, v);
            }
        } else {
            fn_8003F15C(handle, shape, *(u32*)((u8*)actor + 0xD0), skin, 0,
                        1.0f);
        }
    }

    if (HasCondition(actor->unk270, 0x22) != 0)
        return 1;
    if (HasCondition(actor->unk270, 0x21) == 0) {
        if (animState >= 6 || Fn80080FA8() != 0 || HasCondition(actor->unk270, 9) != 0 ||
            HasCondition(actor->unk270, 10) != 0)
            return 1;
        if (fn_80049660(GetPlayer()) != 0 && fn_800BA7FC(0x35) == 0)
            return 1;
    }

    if (GfxOwnerBrightness(*(u32*)((u8*)actor + 0x38)) <= 0.0f) {
        sOutlineSkin.color[0] = 0xFF;
        sOutlineSkin.color[1] = 0;
        sOutlineSkin.color[2] = 0;
    } else {
        return 1;
    }

    s32 id = *(s32*)(*(u8**)((u8*)actor + 0xE8) + 0x18);
    if (id >= 0) {
        FshPlayerObj* player = GetPlayer();
        if (PlayerInHost((Actor*)player) == 0 ||
            (player->unk26E4 != 0 &&
             ((int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 1 ||
              ((int)(*(u32*)((u8*)player->unk26E4 + 0x38) >> 24) == 0x13 && fn_800CC21C() != 0)))) {
            int anim2 = ModelAnimate((int)*(u32*)((u8*)actor + 0xCC), 0, 0);
            void* outline = fn_8003A1F0((void*)id, *(u32*)((u8*)actor + 0xF0), anim2);
            fn_8003F15C((void*)id, outline, *(u32*)((u8*)actor + 0xD0), 0, &sOutlineSkin, 1.0f);
        }
    }
    return 1;
}
