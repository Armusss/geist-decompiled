// u_802C01E8.cpp: possession/status behaviour of a possessed actor: its message
// handler (0x400 status query, 0x407/0x409/0x40A anim control, 0x41D/0x41E name
// query, 0x1800 object lookup) and its per-frame state-machine update.
// Function and field names below are descriptive guesses; offsets are from retail.

#include "game/msg.h"
#include "game/string.h"

typedef unsigned char u8;
typedef signed char s8;
typedef signed short s16;
typedef unsigned long u32;

struct Owner;
struct Vec3 {
    float x;
    float y;
    float z;
};
struct BehaviorState;
struct BehaviorDesc;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Seeded name hash: retail accumulates in the caller's variable and walks two
// cursors (indexed access strength-reduced), hence the s[i] form.
static inline void StrHash(u32& h, const char* s)
{
    int i;

    if (s == 0) {
        h = 0;
        return;
    }
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
}

// State table entry (0x803C4CE0, 0x10 bytes each): callbacks plus the name
// fragment used to answer the 0x41E query.
struct BehaviorDesc {
    int (*onEnter)(Owner* owner);              // 0x00
    int (*onLeave)(Owner* owner);              // 0x04
    int (*onUpdate)(Owner* owner);             // 0x08
    const char* sep;                           // 0x0C
};

// Live state block pointed to by Owner::state.
struct BehaviorState {
    float timer;                               // 0x00
    float unk04;                               // 0x04
    u8 index;                                  // 0x08
    u8 unk09[3];                               // 0x09
    int unk0C;                                 // 0x0C
    int unk10;                                 // 0x10
    int unk14[2];                              // 0x14: objects that get the attack commands
    int unk1C[2];                              // 0x1C: the second object of each
    int unk24[2];                              // 0x24: their countdowns
    int unk2C[2];                              // 0x2C: 1 while the second object is in use
    int unk34[3];                              // 0x34: routes while a player possesses the owner
    int unk40[2];                              // 0x40: routes otherwise
    int unk48;                                 // 0x48
    int unk4C;                                 // 0x4C
    int unk50;                                 // 0x50
    int unk54;                                 // 0x54
};

// Message target reached through Owner::target (id at +0x38).
struct MsgTarget {
    u8 unk00[0x24];                            // 0x00
    int x;                                     // 0x24
    int y;                                     // 0x28
    int z;                                     // 0x2C
    u8 unk30[0x38 - 0x30];                     // 0x30
    u32 id;                                    // 0x38
};

struct Owner {
    u8 unk000[0x24];                                    // 0x000
    int x;                                              // 0x024: position in whole units
    int y;                                              // 0x028
    int z;                                              // 0x02C
    int (*msg)(int msg, void* data, Owner* owner);      // 0x030
    u8 unk034[0x038 - 0x034];                           // 0x034
    int id;                                             // 0x038
    u8 unk03C[0x084 - 0x03C];                           // 0x03C
    float f84;                                          // 0x084
    float f88;                                          // 0x088
    float f8C;                                          // 0x08C
    u8 unk090[0xC4 - 0x090];                            // 0x090
    u8* unkC4;                                          // 0xC4
    u8 unk0C8[0x0FC - 0x0C8];                           // 0x0C8
    void (*unkFC)(void);                                // 0x0FC
    u8 unk100[0x104 - 0x100];                           // 0x100
    int unk104;                                         // 0x104
    int unk108;                                         // 0x108
    int (*unk10C)(Owner*);                              // 0x10C
    u8 unk110[0x118 - 0x110];                           // 0x110
    int unk118;                                         // 0x118
    u8 unk11C[0x130 - 0x11C];                           // 0x11C
    BehaviorState* state;                               // 0x130
    float unk134;                                       // 0x134
    float unk138;                                       // 0x138
    u8 unk13C[0x218 - 0x13C];                           // 0x13C
    int unk218;                                         // 0x218
    int unk21C;                                         // 0x21C
    int mode;                                           // 0x220
    int animId;                                         // 0x224
    u32 animHash;                                       // 0x228
    union {
        MsgTarget* target;                              // 0x22C
        float f22C;                                     // 0x22C
    };
    u8 unk230[0x234 - 0x230];                           // 0x230
    float f234;                                         // 0x234
    u8 unk238[0x240 - 0x238];                           // 0x238
    float f240;                                         // 0x240
    float f244;                                         // 0x244
    float f248;                                         // 0x248
    float f24C;                                         // 0x24C
    float f250;                                         // 0x250
    float f254;                                         // 0x254
    float f258;                                         // 0x258
    u8 unk25C[0x270 - 0x25C];                           // 0x25C
    u8 conditions[0x288 - 0x270];                       // 0x270
    int unk288;                                         // 0x288
    float f28C;                                         // 0x28C
    int unk290;                                         // 0x290
    u8 unk294[0x2A8 - 0x294];                           // 0x294
    float f2A8;                                         // 0x2A8
    float f2AC;                                         // 0x2AC
    float f2B0;                                         // 0x2B0
    u8 unk2B4[0x5FC - 0x2B4];                           // 0x2B4
    void (*unk5FC)(void);                               // 0x5FC
    void (*unk600)(void);                               // 0x600
    void (*unk604)(void);                               // 0x604
    u8 unk608[0x894 - 0x608];                           // 0x608
    u8 follow[0x904 - 0x894];                           // 0x894
    float f904;                                         // 0x904
};

// Answer payload of the 0x400 status query: the receiver writes it over the
// first 0x14 bytes of the result String (see the Credits/Host query idiom).
struct QueryAnswer {
    Owner* owner;                              // 0x00
    int id;                                    // 0x04
    u32 hash;                                  // 0x08
    int valid;                                 // 0x0C
    float unk10;                               // 0x10
    float unk14;                               // 0x14
    int flags;                                 // 0x18
    int unk1C;                                 // 0x1C
};

extern float lbl_804D39E0;                     // range factor (other unit)
extern BehaviorDesc lbl_803C4CE0[];            // state table (other unit)

extern "C" int SendMsg(int to, int msg, void* data);
extern "C" int fn_800B9360(u32 hash, int a, int b, int c);
struct ActionMsg;
extern "C" int fn_800C725C(Owner* owner, ActionMsg* m);
String operator+(const String& a, const String& b);
extern "C" void fn_8028C188(Buffer* b, char* data, int len);
extern "C" void fn_80162658(Owner* owner, void* follow);
extern "C" int fn_80019F88(void* data, Owner* owner);
int PossessedApplyStateProperty(void* data);   // 0x802C1978
int PossessedApplyRangeProperty(void* data);   // 0x802C1C10

int OwnerId(Owner* owner);                     // 0x800A3A40
int ActorPlayAnim(int actor, u32 anim, int a); // 0x800C5654
int MemFlagIsSet(void* mem, int flag);         // 0x800A7B78
int HasCondition(void* mem, int cond);         // 0x800A7AC4
void RangeResetPending(void* mem);             // 0x800A7028
void* FollowGetTargetObj(void* follow);        // 0x800A7A18
void FollowSetTargetObj(void* follow, void* obj);    // 0x800A78A0
void ConditionSetBit(void* mem, int bit, int value); // 0x800A7A54

// Message 0x41E 0xAD8576FA: the state's name. Inline: retail lays the strings out in reverse order.
static inline void PossessedStateName(QueryMsg* m, BehaviorState* st)
{
    String nm(lbl_803C4CE0[st->index].sep);
    String sep("\n");
    const String& text = nm + sep;

    fn_8028C188((Buffer*)&m->result.name, text.mData, text.mLength);
}

// Message 0x40A. Inline: retail reads the owner through a second copy in this case only.
static inline int PossessedQueryAnim(Owner* owner, QueryAnswer* q)
{
    QueryAnswer a;

    a.owner = owner;
    a.id = OwnerId(owner);
    q->owner->msg(0x400, &a, q->owner);
    u32 hash = q->hash;
    StrHash(hash, "QUERY");
    if (ActorPlayAnim(OwnerId(owner), hash, q->id) != 0) {
        q->valid = 0;
        return 1;
    }
    if (MemFlagIsSet(owner->conditions, 0xB) != 0)
        return 1;
    if (owner->f904 > 0.0f && HasCondition(owner->conditions, 0xA) == 0 &&
        (a.flags & 2) != 0 && q->hash == 0x3CA34BD6) {
        q->valid = 0x1379C466;
        return 1;
    }
    return 0;
}

extern "C" int fn_802C01E8(int msg, void* data)
{
    QueryAnswer* q = (QueryAnswer*)data;
    Owner* owner = q->owner;

    switch (msg) {
    case 0x400:
        q->id = OwnerId(owner);
        q->valid = owner->f904 > 0.0f ? 1 : 0;
        q->unk10 = 1.0f;
        q->unk14 = 1.0f;
        q->flags = 2;
        q->unk1C = 0;
        return 1;
    case 0x41E: {
        BehaviorState* st = owner->state;

        switch (q->id) {
        case (int)0xAD8576FA:
            PossessedStateName((QueryMsg*)data, st);
            return 0;
        case 0x63CE7FBD:
            q->valid = fn_800B9360(0x71FE0BC0, 0, st->unk0C, 0);
            return 1;
        default:
            return 0;
        }
    }
    case 0x41D:
        return PossessedApplyStateProperty(data);
    case 0x407:
        return PossessedApplyRangeProperty(data);
    case 0x40A:
        return PossessedQueryAnim(owner, q);
    case 0x409:
        return ActorPlayAnim(OwnerId(owner), (u32)q->valid, q->hash) != 0;
    case 0x1800:
        return fn_800C725C(owner, (ActionMsg*)data);
    }
    return 0;
}

// The state index the actor should be in (inlined by both callers).
static inline int PossessedWantedState(Owner* owner)
{
    if (owner == 0 || owner->state == 0) {
        return 0;
    }
    FollowGetTargetObj(owner->conditions);
    if (owner->mode != 0) {
        return 1;
    }
    return 0;
}

// Per-frame behaviour: cycles the state machine and forwards the anim/step
// progress to the follow block.
extern "C" int fn_802C0564(void* ownerArg)
{
    Owner* owner = (Owner*)ownerArg;
    BehaviorState* st = owner->state;

    if (owner->f904 <= 0.0f) {
        return 1;
    }
    if (owner->mode == 2) {
        QueryAnswer q;
        int ok = SendMsg(owner->target->id, 0x400, &q);

        if (ok == 0 || q.valid == 0) {
            owner->mode = 0;
            RangeResetPending(owner->conditions);
        }
    }
    st->timer += owner->unk138;
    if (lbl_803C4CE0[st->index].onUpdate(owner) != 0) {
        int v = PossessedWantedState(owner);

        if (st->index != v && lbl_803C4CE0[st->index].onLeave(owner) != 0) {
            st->timer = 0.0f;
            lbl_803C4CE0[v].onEnter(owner);
            ConditionSetBit(owner->conditions, 0x40, 0);
            ConditionSetBit(owner->conditions, 0x41, 0);
            ConditionSetBit(owner->conditions, 0x43, 0);
            ConditionSetBit(owner->conditions, 0x42, 0);
        }
    }
    fn_80162658(owner, owner->follow);
    return 1;
}

void VFree(void* p);                                   // 0x8009DA3C
void* VAlloc(int size);                                // 0x8009DA68
void ConditionUpdateBit(void* mem, int bit, int value); // 0x800A7B08
extern "C" void fn_800CE96C(void);                     // 0x800CE96C
extern "C" void fn_800CF064(void);                     // 0x800CF064
extern "C" void fn_800CC984(void);                     // 0x800CC984
int PossessedFollowUpdate(Owner* owner);                // 0x802C1F08 (defined below)

// Frees the possession behaviour state block and clears the two related
// owner fields.
void PossessedStatusFreeState(Owner* owner)
{
    VFree(owner->state);
    owner->unk104 = 0;
    owner->state = 0;
}

// Allocates the 0x58-byte possession behaviour state, installs the callbacks
// and timers on it, resets its target slots and enters the initial state
// through the 0x803C4CE0 state table.
void PossessedStatusInitState(void* ownerArg)
{
    Owner* owner = (Owner*)ownerArg;
    BehaviorState* st = (BehaviorState*)VAlloc(0x58);

    if (st != 0) {
        owner->state = st;
        owner->unkFC = fn_800CE96C;
        owner->unk604 = fn_800CF064;
        owner->unk5FC = fn_800CC984;
        owner->unk600 = fn_800CC984;
        owner->unk10C = PossessedFollowUpdate;
        owner->unk118 = 0;
        owner->unk108 = 0;
        st->timer = 0.0f;
        st->index = PossessedWantedState(owner);
        st->unk09[0] = 0;
        st->unk0C = -1;
        st->unk10 = -1;
        st->unk14[0] = -1;
        st->unk14[1] = -1;
        st->unk1C[0] = -1;
        st->unk1C[1] = -1;
        st->unk34[0] = -1;
        st->unk34[1] = -1;
        st->unk34[2] = -1;
        st->unk40[0] = -1;
        st->unk40[1] = -1;
        st->unk24[0] = 0;
        st->unk24[1] = 0;
        st->unk2C[0] = 0;
        st->unk2C[1] = 0;
        st->unk4C = 0;
        st->unk48 = 0;
        st->unk50 = 0;
        ConditionUpdateBit(owner->conditions, 0x21, 1);
        lbl_803C4CE0[st->index].onEnter(owner);
        st->unk54 = 1;
    }
}

// Always-true predicate (retail returns 1 unconditionally); used as a
// behaviour gate callback.
int PossessedStatusAllowUpdate()
{
    return 1;
}

// Message body sent as 0xC07 with the actor's position (retail size 0x28).
struct AnimRequest {
    u8 unk00[4];                                       // 0x00
    int unk04;                                         // 0x04
    u8 unk08[0x10 - 0x08];                             // 0x08
    int x;                                             // 0x10
    int y;                                             // 0x14
    int z;                                             // 0x18
    u8 unk1C[0x28 - 0x1C];                             // 0x1C
};

extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" int fn_800B26B8(void* owner);
extern "C" int fn_800BF2D0(void* p);
extern "C" int fn_800B1EF4(void* owner, int kind);
extern "C" void fn_800B261C(void* owner, int kind, void* out);
extern "C" void fn_800B22F8(Owner* owner, int kind);
extern "C" void fn_800B1F20(void* owner, int kind);
extern "C" void fn_800B1AB8(float v, void* owner, int kind, int a);
extern "C" int fn_800B2418(float v, void* owner, int kind);
extern "C" int fn_800B2454(void* owner, int kind);

// Per-frame follow/anim tick: pushes the actor position to the anim target,
// advances the follow range and stores a newly found follow target.
int PossessedStatusFollowTick(void* p)
{
    Owner* owner = (Owner*)p;
    BehaviorState* st = owner->state;
    int kind = fn_800B26B8(owner);
    MsgTarget* target = (MsgTarget*)FollowGetTargetObj(owner->conditions);

    if (st->unk10 != -1 && fn_800BF2D0(&owner->f84) != -1) {
        AnimRequest req;

        memset(&req, 0, sizeof(req));
        req.unk04 = 1;
        req.x = (int)owner->f84;
        req.y = (int)owner->f88;
        req.z = (int)owner->f8C;
        SendMsg(st->unk10, 0xC07, &req);
    }
    if (kind != 4) {
        if (fn_800B1EF4(owner, kind) == 0) {
            fn_800B261C(owner, kind, &target);
            fn_800B22F8(owner, kind);
            if (target != 0 && (int)(target->id >> 24) == 2) {
                fn_800B1F20(owner, kind);
                fn_800B1AB8(-1.0f, owner, kind, 1);
                FollowSetTargetObj(owner->conditions, target);
                ConditionUpdateBit(owner->conditions, 4, 1);
                return 1;
            }
            target = 0;
        }
    } else {
        RangeResetPending(owner->conditions);
    }
    if (owner->mode == 0) {
        return 1;
    }
    return 0;
}

// Enters state 1 of the possession state machine and arms the three-frame
// transition counter. Always reports success.
int PossessedStatusEnterStateOne(Owner* owner)
{
    owner->state->index = 1;
    owner->unk288 = 3;
    return 1;
}

// Sends one 0x41D command. The same helper is inlined in many units (SendQuery in u_80140A30.cpp).
static inline void SendCommand(int to, u32 hash, int value)
{
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(to, 0x41D, &q);
}

// Sends command 0x93116591 with no target to the four possession objects.
int PossessedStatusQueryNames(Owner* owner)
{
    BehaviorState* st = owner->state;

    SendCommand(st->unk14[0], 0x93116591, 0);
    SendCommand(st->unk14[1], 0x93116591, 0);
    SendCommand(st->unk1C[0], 0x93116591, 0);
    SendCommand(st->unk1C[1], 0x93116591, 0);
    return 1;
}

// Player singleton returned by GetPlayer (0x80049948). Only the possessed
// behaviour pointer at +0x26E4 is read here.
struct PlayerActor {
    u8 unk0000[0x38];                          // 0x0000
    int id;                                    // 0x0038
    u8 unk003C[0x26E4 - 0x3C];                 // 0x003C
    MsgTarget* possessed;                           // 0x26E4
};

// Answer block written by the target of the 0x400 status query: the owner
// pointer at +0x00.
struct StatusAnswer {
    MsgTarget* owner;                          // 0x00
    u8 unk04[0x20 - 0x04];                     // 0x04
};

extern float lbl_804D39E4;                     // shared float constant (other unit)
extern float lbl_804D39E8;                     // shared float constant (other unit)
extern float lbl_804D39EC;                     // shared float constant (other unit)

extern float lbl_804D39D0;                     // shared float constant (other unit)
extern float lbl_804D39D4;                     // shared float constant (other unit)
extern float lbl_804D39D8;                     // shared float constant (other unit)
extern float lbl_804D39DC;                     // shared float constant (other unit)

extern "C" int rand();
// The usual random helper of the game (also in u_80068004.cpp and others).
static inline float RandUnit() { return (float)rand() / 32767.0f; }
PlayerActor* GetPlayer();                      // 0x80049948
struct Actor;
int PlayerInHost(Actor* player);               // 0x80049750
int IsEnabled();                               // 0x802C24DC (defined below)
extern "C" float fn_802A2080(void);
extern "C" float fn_800E1020(Vec3* v);         // length
extern "C" int fn_8001F928(void* obj, int* pos, int mask, int (*cb)(), int a);
extern "C" u32 fn_800B7020(int obj);
extern "C" int fn_800B912C(int route, int a, int id, int b, int (*cb)(int, void*, int, int), Owner* owner);
extern "C" int fn_800B8B64(int obj, int a, int b, int (*cb)(int, void*, int, int), Owner* owner);
extern "C" int fn_800B8D68(int obj, int a, int b);
int PossessedStatusCompareTarget(int target, void* candidate, int a, int b);

// Payload of message 0x41A: asks a route point for the next one.
struct RouteNextMsg {
    int unk00;                                 // 0x00
    int next;                                  // 0x04
};

// Action request given to fn_800C725C (0x20 bytes).
struct ActionMsg {
    int unk00;                                 // 0x00
    int target;                                // 0x04
    int action;                                // 0x08
    u8 unk0C[0x20 - 0x0C];                     // 0x0C
};

// Picks the next route point: usually the one after the current target, sometimes one near the player.
// Evidence for the helper: the same block is in PossessedStatusUpdate twice, instruction for instruction.
static inline int PossessedNextPoint(Owner* owner)
{
    int next;
    int route;
    int current;
    BehaviorState* st = owner->state;

    if (st->unk50 != 0)
        route = st->unk34[st->unk48];
    else
        route = st->unk40[st->unk4C];
    current = owner->target != 0 ? (int)owner->target->id : -1;
    if (current != -1) {
        PlayerActor* player = GetPlayer();

        if (RandUnit() < 0.2f) {
            next = fn_800B912C(route, 0, player->id, 0, PossessedStatusCompareTarget, owner);
        } else {
            RouteNextMsg m;

            SendMsg(current, 0x41A, &m);
            next = m.next;
        }
        if ((next == -1 || route != fn_800B7020(next) || next == current) && next == -1)
            next = fn_800B8B64(route, 0, 0, PossessedStatusCompareTarget, owner);
    } else {
        next = fn_800B8B64(route, 0, 0, PossessedStatusCompareTarget, owner);
    }
    if (next == -1)
        next = fn_800B8D68(route, 0, 0);
    return next;
}

// Per-frame possession update: notes whether a player possesses the owner, moves the anim object along, and
// while the owner stands still speeds it up or down towards the height of its route point. Then it handles
// the follow target, starts the walk or run to the next route point (which ends the state), and times the
// commands to its two attack objects.
int PossessedStatusUpdate(void* arg)
{
    Owner* owner = (Owner*)arg;
    BehaviorState* st = owner->state;
    int ready = 1;
    PlayerActor* player = GetPlayer();
    MsgTarget* target;
    Vec3 v;
    int line[6];
    int kind;
    int i;

    if (player != 0 && player->possessed != 0 && (int)(player->possessed->id >> 24) == 1) {
        st->unk50 = 1;
        st->unk04 = 0.0f;
    } else {
        st->unk50 = 0;
    }
    st->unk04 -= owner->unk138;

    if (st->unk10 != -1 && fn_800BF2D0(&owner->f84) != -1) {
        AnimRequest req;

        memset(&req, 0, sizeof(req));
        req.unk04 = 1;
        req.x = (int)owner->f84;
        req.y = (int)owner->f88;
        req.z = (int)owner->f8C;
        SendMsg(st->unk10, 0xC07, &req);
    }

    if (__fabsf(owner->f240) < 1.1920929e-7f && __fabsf(owner->f244) < 1.1920929e-7f) {
        StatusAnswer ans;

        owner->f2AC = 0.0f;
        if (owner->target != 0) {
            SendMsg(owner->target->id, 0x400, &ans);
        } else {
            SendMsg(PossessedNextPoint(owner), 0x400, &ans);
            if (ans.owner != 0)
                owner->target = ans.owner;
        }
        if (ans.owner != 0) {
            int z = ans.owner->z;

            if (owner->f8C <= (float)z) {
                if (((float)z - owner->f8C > lbl_804D39E8 || owner->f248 > -1.1920929e-7f) &&
                    owner->f248 < lbl_804D39E4) {
                    owner->f248 += 0.001f * owner->unk138 * lbl_804D39EC;
                    if (owner->f248 > lbl_804D39E4)
                        owner->f248 = lbl_804D39E4;
                } else if (owner->f248 <= -1.1920929e-7f && owner->f248 > -lbl_804D39E4) {
                    owner->f248 -= 0.001f * owner->unk138 * lbl_804D39EC;
                    if (owner->f248 < -lbl_804D39E4)
                        owner->f248 = -lbl_804D39E4;
                }
            } else {
                if ((owner->f8C - (float)z > lbl_804D39E8 || owner->f248 < 1.1920929e-7f) &&
                    owner->f248 > -lbl_804D39E4) {
                    owner->f248 -= 0.001f * owner->unk138 * lbl_804D39EC;
                    if (owner->f248 < -lbl_804D39E4)
                        owner->f248 = -lbl_804D39E4;
                } else if (owner->f248 >= 1.1920929e-7f && owner->f248 < lbl_804D39E4) {
                    owner->f248 += 0.001f * owner->unk138 * lbl_804D39EC;
                    if (owner->f248 > lbl_804D39E4)
                        owner->f248 = lbl_804D39E4;
                }
            }
        }
    }

    kind = fn_800B26B8(arg);
    target = (MsgTarget*)FollowGetTargetObj(owner->conditions);
    if (kind != 4) {
        if (fn_800B1EF4(arg, kind) == 0) {
            fn_800B261C(arg, kind, &target);
            fn_800B22F8(owner, kind);
            if (target != 0 && (int)(target->id >> 24) == 2) {
                fn_800B1F20(arg, kind);
                fn_800B2418(5000.0f, arg, kind);
                fn_800B1AB8(-1.0f, arg, kind, 1);
                FollowSetTargetObj(owner->conditions, target);
                ConditionUpdateBit(owner->conditions, 4, 1);
                return 1;
            }
            target = 0;
        } else if (fn_800B2454(arg, kind) != 0) {
            ready = 0;
        }
    } else {
        RangeResetPending(owner->conditions);
    }

    if (target != 0) {
        line[0] = owner->x;
        line[1] = owner->y;
        line[2] = owner->z;
        line[3] = target->x;
        line[4] = target->y;
        line[5] = target->z;
    }

    v.x = owner->f240;
    v.y = owner->f244;
    v.z = owner->f248;
    v.z = 0.0f;
    if (fn_800E1020(&v) < 1.1920929e-7f &&
        ((st->unk48 > 0 && st->unk04 < 0.0f) || st->unk50 != 0 ||
         (target != 0 && fn_8001F928(owner, line, 0x9000A200, IsEnabled, 0) != 0))) {
        ActionMsg m;

        memset(&m, 0, sizeof(m));
        m.target = PossessedNextPoint(owner);
        if (st->unk50 != 0)
            m.action = 0x2889C9;               // hash of "WALK"
        else
            m.action = 0x13E6B;                // hash of "RUN"
        fn_800C725C(owner, &m);
        FollowSetTargetObj(owner->conditions, target);
        st->unk04 = (lbl_804D39D0 - lbl_804D39D4) * RandUnit() + lbl_804D39D4;
        return 1;
    }

    for (i = 0; i < 2; i++) {
        int fire = 0;

        if (st->unk14[i] != -1 && target != 0) {
            st->unk24[i] = (int)((float)st->unk24[i] - owner->unk138);
            if ((float)st->unk24[i] > 0.0f &&
                ((float)st->unk24[(i + 1) & 1] > 0.0f || st->unk2C[(i + 1) & 1] == 1) &&
                fn_802A2080() < 1.0f && PlayerInHost((Actor*)player) != 0) {
                fire = 1;
                st->unk24[i] = (int)-(0.5f * owner->unk138);
            }
            if ((float)st->unk24[i] < -(st->unk2C[i] != 0 ? 3000.0f : 500.0f)) {
                SendCommand(st->unk14[i + st->unk2C[i] * 2], 0x93116591, 0);
                st->unk24[i] = (int)((lbl_804D39DC - lbl_804D39D8) * RandUnit() + lbl_804D39D8);
            } else if ((float)st->unk24[i] < 0.0f && (float)st->unk24[i] + owner->unk138 > 0.0f &&
                       PlayerInHost((Actor*)GetPlayer()) != 0 && ready != 0) {
                if (st->unk54 == 0 || fire != 0) {
                    SendCommand(st->unk14[i], 0x93116591, target->id);
                    st->unk2C[i] = 0;
                } else {
                    SendCommand(st->unk1C[i], 0x93116591, target->id);
                    st->unk2C[i] = 1;
                }
            }
        }
    }
    return owner->mode != 0;
}

static inline float Clamp01(float x)
{
    if (x < 0.0f)
        return 0.0f;
    if (x > 1.0f)
        return 1.0f;
    return x;
}

// Randomises the possession state on (re)entry: clears the state index and picks a new countdown and the two
// command countdowns. The +0x54 flag allows the second attack objects: the lower the health (+0x904, out of
// the value at +0x30 of the type data), the more likely it is 0.
int PossessedStatusRandomize(Owner* owner)
{
    BehaviorState* st = owner->state;
    int health;
    float lost;

    st->index = 0;
    st->unk04 = (lbl_804D39D0 - lbl_804D39D4) * RandUnit() + lbl_804D39D4;
    st->unk24[0] = (int)((lbl_804D39DC - lbl_804D39D8) * RandUnit() + lbl_804D39D8);
    st->unk24[1] = (int)((lbl_804D39DC - lbl_804D39D8) * RandUnit() + lbl_804D39D8);

    health = *(int*)(owner->unkC4 + 0x30);
    lost = Clamp01(1.0f - (owner->f904 - 0.2f * (float)health) / (float)health);
    st->unk54 = RandUnit() < 0.4f * lost + 0.1f ? 0 : 1;
    return 1;
}

// Payload of the 0x41D "set state property" message.
struct PropertySetMsg {
    Owner* owner;                              // 0x00
    int hash;                                  // 0x04
    int unk08;                                 // 0x08
    int value;                                 // 0x0C
};

// 0x41D handler: writes one property of the live state block, keyed by the
// property name hash. -1 in the payload means "leave it alone". The target
// property (0x63F94A69) instead re-targets the actor through the 0x400 query.
int PossessedApplyStateProperty(void* data)
{
    PropertySetMsg* q = (PropertySetMsg*)data;
    Owner* owner = q->owner;
    BehaviorState* state;
    int answer[8];

    if (fn_80019F88(data, owner) != 0)
        return 1;
    state = owner->state;
    switch (q->hash) {
    case 0x63F94A69:
        if (q->value != -1) {
            SendMsg(q->value, 0x400, answer);
            owner->mode = 2;
            owner->target = (MsgTarget*)answer[0];
            FollowSetTargetObj(owner->conditions, (void*)answer[0]);
        } else {
            owner->mode = 0;
            owner->target = 0;
            RangeResetPending(owner->conditions);
        }
        return 1;
    case 0x94D64981:
        if (q->value != -1)
            state->unk14[0] = q->value;
        return 1;
    case 0x94D65D67:
        if (q->value != -1)
            state->unk14[1] = q->value;
        return 1;
    case 0xA603ED5C:
        if (q->value != -1)
            state->unk1C[0] = q->value;
        return 1;
    case 0x4342FCC2:
        if (q->value != -1)
            state->unk1C[1] = q->value;
        return 1;
    case 0x476F629C:
        if (q->value != -1)
            state->unk40[0] = q->value;
        return 1;
    case 0x476F7682:
        if (q->value != -1)
            state->unk40[1] = q->value;
        return 1;
    case 0x84DE0B52:
        if (q->value != -1)
            state->unk34[0] = q->value;
        return 1;
    case 0x84DE1F38:
        if (q->value != -1)
            state->unk34[1] = q->value;
        return 1;
    case 0xC5CC738A:
        if (q->value != -1)
            state->unk34[2] = q->value;
        return 1;
    case 0x3585F265:
        if (q->value != -1)
            state->unk0C = q->value;
        return 1;
    case 0x7772B926:
        if (q->value != -1)
            state->unk10 = q->value;
        return 1;
    }
    return 0;
}

// Payload of the 0x407 "range/animation property" message.
struct PropertyAnimMsg {
    Owner* owner;                              // 0x00
    int unk04;                                 // 0x04
    u32 type;                                  // 0x08
    float value;                               // 0x0C
    int unk10;                                 // 0x10
    u32 name;                                  // 0x14
    u8 unk18[0x58 - 0x18];                     // 0x18
    int unk58;                                 // 0x58
};

// 0x407 handler: only answers for the "range" property class (type top byte 2).
// The name hash scales the requested range, then the actor's distance (0x904)
// picks which of the three range rings it is in and sets the matching state.
int PossessedApplyRangeProperty(void* data)
{
    PropertyAnimMsg* q = (PropertyAnimMsg*)data;
    Owner* owner = q->owner;
    BehaviorState* state = owner->state;
    int tick;
    float limit;

    if ((int)(q->type >> 24) != 2) {
        q->unk58 = 1;
        return 1;
    }
    if (q->name == 0x403548D0)
        q->value = (float)*(int*)(owner->unkC4 + 0x30) * 0.0125f;
    if (q->name == 0xB9FC42F5) {
        q->value = (float)*(int*)(owner->unkC4 + 0x30) * lbl_804D39E0;
        ActorPlayAnim(owner->id, 0xEC365A5E, q->type);
    }
    if (q->name == 0x75715902)
        q->value *= 0.1f;

    tick = *(int*)(owner->unkC4 + 0x30);
    limit = 0.75f * (float)tick;
    if (owner->f904 > limit && owner->f904 - q->value <= limit) {
        ActorPlayAnim(owner->id, 0x24AE8385, q->type);
        state->unk4C = 0;
        state->unk48 = 1;
    } else {
        limit = 0.5f * (float)tick;
        if (owner->f904 > limit && owner->f904 - q->value <= limit) {
            ActorPlayAnim(owner->id, 0xECC78791, q->type);
            state->unk4C = 1;
            state->unk48 = 2;
        } else {
            limit = 0.25f * (float)tick;
            if (owner->f904 > limit && owner->f904 - q->value <= limit) {
                ActorPlayAnim(owner->id, 0x96BCC25A, q->type);
                state->unk4C = 1;
                state->unk48 = 2;
            }
        }
    }
    return 0;
}

// View of the object answering the 0x400 status query: the answering object
// at +0x00 and its world position at +0x24.
struct StatusObject {
    void* owner;                               // 0x00
    u8 unk04[0x24 - 0x04];                     // 0x04
    int x;                                     // 0x24
    int y;                                     // 0x28
    int z;                                     // 0x2C
};


// 0x800B8B64 candidate callback: asks the candidate for its 0x400 status
// answer and compares its position with ours through the 0x9000A200 query.
// Returns 1 when the query found no match.
int PossessedStatusCompareTarget(int target, void* candidate, int unused0, int unused1)
{
    StatusObject* obj = (StatusObject*)candidate;
    StatusObject* other;
    int answer[8];
    int pos[6];

    SendMsg(target, 0x400, answer);
    other = (StatusObject*)answer[0];
    if (other == 0)
        return 0;
    pos[0] = obj->x;
    pos[1] = obj->y;
    pos[2] = obj->z;
    pos[3] = other->x;
    pos[4] = other->y;
    pos[5] = other->z;
    return fn_8001F928(candidate, pos, 0x9000A200, IsEnabled, 0) ? 0 : 1;
}

// Candidate target position (three ints at +0x24).
struct PossessedTargetPos {
    u8 unk00[0x24];                            // 0x00
    int x;                                     // 0x24
    int y;                                     // 0x28
    int z;                                     // 0x2C
};

void FollowGetTargetPos(void* follow, Vec3* pos);      // 0x800A794C
float ActorAngleToPos(void* owner, Vec3* pos);          // 0x800AA9FC
extern "C" void fn_8016D440(float* out, float* in);                // 0x8016D440
extern "C" void fn_800E1098(float* out, float* in, float angle);   // 0x800E1098
void Vec3Set(Vec3* dst, float x, float y, float z);    // 0x8016D67C
void EulerNormalize(Vec3* dst, Vec3* src);            // 0x8016D55C
int FollowOffsetUpdate(void* p);

// Per-frame follow/position update installed as owner->unk10C: tracks the
// follow target position, clamps the approach angle, turns the offset into a
// direction vector and plays the matching animation.
int PossessedFollowUpdate(Owner* owner)
{
    if (owner == 0)
        return 0;

    if (owner->unk290 != 0 && MemFlagIsSet(owner->conditions, 0x16) != 0 &&
        *(int*)owner->unkC4 != 0x8FA05C1A) {
        float target[3];
        float angle;

        FollowGetTargetPos(owner->conditions, (Vec3*)target);
        angle = ActorAngleToPos(owner, (Vec3*)target);
        owner->f2B0 = angle;
        if (owner->f2B0 < -60.0f)
            owner->f2B0 = -60.0f;
        else if (owner->f2B0 > 60.0f)
            owner->f2B0 = 60.0f;
    } else {
        owner->f2B0 = 0.0f;
    }

    if (owner->mode == 2 || owner->mode == 1) {
        float x = owner->f84;
        float y = owner->f88;
        float z = owner->f8C;
        float target[3];
        float av[3];
        float bv[3];
        float ra[3];
        float rb[3];
        float dot;
        float limit;

        if (owner->unk21C != 0) {
            PossessedTargetPos* t = (PossessedTargetPos*)owner->target;
            float fx = (float)t->x;
            float fy = (float)t->y;
            float fz = (float)t->z;

            owner->unk288 = owner->unk21C;
            target[0] = fx;
            target[1] = fy;
            target[2] = fz;
            *(float*)(owner->conditions + 0x00) = fx - x;
            *(float*)(owner->conditions + 0x04) = fy - y;
            *(float*)(owner->conditions + 0x08) = fz - z;
            owner->f2AC = *(float*)(owner->unkC4 + owner->unk288 * 4 + 0xF4);
            owner->f2A8 = *(float*)(owner->unkC4 + 0xF0);
            owner->f28C = *(float*)(owner->unkC4 + owner->unk288 * 4 + 0xE4);
        } else {
            owner->unk288 = owner->unk218;
            *(float*)(owner->conditions + 0x00) = 0.0f;
            *(float*)(owner->conditions + 0x04) = 0.0f;
            *(float*)(owner->conditions + 0x08) = 0.0f;
            owner->f2AC = *(float*)(owner->unkC4 + 0xF4);
            owner->f2A8 = *(float*)(owner->unkC4 + 0xE4);
            owner->f28C = *(float*)(owner->unkC4 + 0xE4);
            ConditionUpdateBit(owner->conditions, 4, 1);
        }

        if (MemFlagIsSet(owner->conditions, 4) != 0)
            FollowGetTargetPos(owner->conditions, (Vec3*)target);

        target[0] = target[0] - x;
        target[1] = target[1] - y;
        target[2] = target[2] - z;

        if (((__fabsf(target[0]) > 1.1920929e-7f) + (__fabsf(target[1]) > 1.1920929e-7f) +
             (__fabsf(target[2]) > 1.1920929e-7f)) == 0) {
            Vec3Set((Vec3*)(owner->conditions + 0x0C), 0.0f, 0.0f, 0.0f);
        } else {
            float res[3];

            fn_8016D440(res, target);
            Vec3Set((Vec3*)(owner->conditions + 0x0C),
                    res[2] - owner->f254, res[0] - owner->f24C, 0.0f);
            EulerNormalize((Vec3*)(owner->conditions + 0x0C),
                           (Vec3*)(owner->conditions + 0x0C));
        }

        av[0] = owner->f240;
        av[1] = owner->f244;
        av[2] = 0.0f;
        bv[0] = *(float*)(owner->conditions + 0x00);
        bv[1] = *(float*)(owner->conditions + 0x04);
        bv[2] = 0.0f;
        fn_800E1098(ra, av, 1.0f);
        fn_800E1098(rb, bv, 1.0f);
        dot = ra[0] * rb[0] + ra[1] * rb[1] + ra[2] * rb[2];

        limit = 16384.0f;
        if (0.95f < dot) {
            limit = (av[2] * av[2] + av[0] * av[0] + av[1] * av[1]) /
                    (2.0f * *(float*)(owner->unkC4 + 0xF8));
            limit = limit * limit;
        }

        if ((owner->unk21C == 0 && __fabsf(*(float*)(owner->conditions + 0x14)) < 1.1920929e-7f) ||
            (bv[0] * bv[0] + bv[1] * bv[1] + bv[2] * bv[2] < limit)) {
            if (owner->mode == 2 && owner->target != 0 &&
                (*(u32*)((u8*)owner->target + 0x38) >> 24) == 3) {
                owner->mode = 0;
                owner->unk288 = 1;
                owner->f2AC = *(float*)(owner->unkC4 + 0xF8);
                owner->f248 = 0.0f;
                ActorPlayAnim(owner->animId, owner->animHash, OwnerId(owner));
            } else {
                owner->mode = 0;
                ActorPlayAnim(owner->animId, owner->animHash, OwnerId(owner));
            }
        }
        return 1;
    }

    if (owner->mode == 3) {
        float dx = owner->f234 - owner->f254;
        float dy = owner->f22C - owner->f24C;

        if (__fabsf(dx) < 1.1920929e-7f && __fabsf(dy) < 1.1920929e-7f) {
            owner->mode = 0;
            ActorPlayAnim(owner->animId, owner->animHash, OwnerId(owner));
            return 1;
        }
        if (MemFlagIsSet(owner->conditions, 0x16) != 0 &&
            __fabsf(owner->f2B0 - owner->f258) < 10.0f)
            return 1;
        owner->unk288 = owner->unk218;
        Vec3Set((Vec3*)(owner->conditions + 0x0C), dx, dy, 0.0f);
        EulerNormalize((Vec3*)(owner->conditions + 0x0C),
                       (Vec3*)(owner->conditions + 0x0C));
        owner->f2AC = *(float*)(owner->unkC4 + 0xF4);
        owner->f2A8 = *(float*)(owner->unkC4 + 0xE4);
        owner->f28C = *(float*)(owner->unkC4 + 0xE4);
        return 1;
    }

    {
        int reset = owner->f2AC < 0.0f;
        int result = FollowOffsetUpdate(owner);

        if (reset != 0) {
            owner->f2AC = 0.0f;
            owner->f28C = owner->f248;
        }
        return result;
    }
}

// Always-on flag queried from the effects system (retail 0x802C24DC).
int IsEnabled() {
    return 1;
}

// ---- effect-particle ring buffer (retail 0x802C24E4) ----
// 32 entries of 0x2C bytes; entry addresses come from a pointer allocated
// elsewhere, so only the entry layout and the cursor live here.
struct EffectParticle {
    float x;          // 0x00
    float y;          // 0x04
    float z;          // 0x08
    u8 color[4];      // 0x0C RGBA
    float scale;      // 0x10
    float speed;      // 0x14
    u8 life;          // 0x18
    u8 alpha;         // 0x19
    s16 id;           // 0x1A
    float unk1C;      // 0x1C
    float unk20;      // 0x20
    float unk24;      // 0x24
    int unk28;        // 0x28
};

// Table at 0x803C4D00: three entries, each an asset id plus the texture handle
// loaded from it. The handle at +0x04 is stamped into each particle.
struct EffectTextureEntry {
    int asset;                      // 0x00
    s16 handle;                     // 0x04
    u8 pad06[0x08 - 0x06];          // 0x06
};

extern EffectParticle* lbl_804D57A0;
extern int lbl_804D57A4;
extern EffectTextureEntry lbl_803C4D00[3];
extern "C" void* memcpy(void* dest, const void* src, unsigned long n);
extern "C" int fn_800C5B6C(float* pos, float f);

// Emits one particle at `start` moving along `dir` (both converted from
// integer storage); returns 0 when the spawn check at the position fails.
// fn_802C24E4
extern "C" bool fn_802C24E4(int* start, int* dir) {
    float vec[3];
    float pos[3];
    u8 color[4];
    EffectParticle* p;
    int idx;
    s16 handle;

    color[0] = 0xFF;
    handle = lbl_803C4D00[1].handle;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = 0xFF;
    pos[0] = (float)start[0];
    pos[1] = (float)start[1];
    pos[2] = (float)start[2];
    vec[0] = (float)dir[0];
    vec[1] = (float)dir[1];
    vec[2] = (float)dir[2];
    if (fn_800C5B6C(pos, 128.0f) == 0) {
        return false;
    }
    idx = lbl_804D57A4;
    p = &lbl_804D57A0[idx];
    lbl_804D57A4 = (idx + 1) % 32;
    fn_800E1098(&p->x, vec, 8.0f);
    p->x += pos[0];
    p->y += pos[1];
    p->z += pos[2];
    memcpy(p->color, color, 4);
    p->unk24 = 360.0f * RandUnit();
    p->unk1C = 200.0f;
    p->unk20 = 200.0f;
    p->scale = 0.0f;
    p->speed = 128.0f;
    p->life = 0x32;
    p->alpha = 0xFF;
    p->id = handle;
    p->unk28 = 1;
    return true;
}

// Emits one tinted particle at `start` moving along `dir` (both converted from
// integer storage); returns false when the spawn check at the position fails.
bool SpawnEffectParticleTinted(int* start, int* dir) {
    u8 color[4];
    float vec[3];
    float pos[3];
    EffectParticle* p;
    int idx;
    s16 handle;

    color[0] = 0x32;
    color[1] = 0x64;
    color[2] = 0x64;
    handle = lbl_803C4D00[2].handle;
    color[3] = 0xFF;
    pos[0] = (float)start[0];
    pos[1] = (float)start[1];
    pos[2] = (float)start[2];
    vec[0] = (float)dir[0];
    vec[1] = (float)dir[1];
    vec[2] = (float)dir[2];
    if (fn_800C5B6C(pos, 800.0f) == 0) {
        return false;
    }
    idx = lbl_804D57A4;
    p = &lbl_804D57A0[idx];
    lbl_804D57A4 = (idx + 1) % 32;
    fn_800E1098(&p->x, vec, 15.0f);
    p->x += pos[0];
    p->y += pos[1];
    p->z += pos[2];
    memcpy(p->color, color, 4);
    p->unk24 = 360.0f * RandUnit();
    p->unk1C = 300.0f;
    p->unk20 = 300.0f;
    p->scale = 500.0f;
    p->speed = 800.0f;
    p->life = 0xFF;
    p->alpha = 0x32;
    p->id = handle;
    p->unk28 = 1;
    return true;
}

// Emits one white particle at `pos` moving along `vec` (retail 0x802C28EC).
// Other units still call this under its placeholder name, so the symbol is
// kept as fn_802C28EC with C linkage; descriptive name: SpawnEffectParticleWhite.
extern "C" bool fn_802C28EC(int* pos, int* dir) {
    u8 color[4];
    float posf[3];
    float vec[3];
    EffectParticle* p;
    int idx;
    s16 handle = lbl_803C4D00[0].handle;

    posf[0] = (float)pos[0];
    posf[1] = (float)pos[1];
    posf[2] = (float)pos[2];
    vec[0] = (float)dir[0];
    vec[1] = (float)dir[1];
    vec[2] = (float)dir[2];
    color[0] = 0xFF;
    color[1] = 0xFF;
    color[2] = 0xFF;
    color[3] = 0xFF;
    if (fn_800C5B6C(posf, 64.0f) == 0) {
        return false;
    }
    idx = lbl_804D57A4;
    p = &lbl_804D57A0[idx];
    lbl_804D57A4 = (idx + 1) % 32;
    fn_800E1098(&p->x, vec, 8.0f);
    p->x += posf[0];
    p->y += posf[1];
    p->z += posf[2];
    memcpy(p->color, color, 4);
    p->unk24 = 360.0f * RandUnit();
    p->unk1C = 200.0f;
    p->unk20 = 200.0f;
    p->scale = 0.0f;
    p->speed = 64.0f;
    p->life = 0;
    p->alpha = 0xFF;
    p->id = handle;
    p->unk28 = 0;
    return true;
}

// Generic effect-particle spawner the three wrappers above specialise (retail
// 0x802C2AEC). `start`/`dir` are integer positions/directions, `color` is a
// four-byte RGBA value, and scale/speed/size plus the rotation angle come from
// the caller. The spawn check uses the larger of scale and speed.
// Other units still call this under its placeholder name, so the symbol keeps C
// linkage; descriptive name: SpawnEffectParticleEx.
extern "C" bool fn_802C2AEC(int* start, int* dir, u8* color, s16 id, u8 life,
                            u8 alpha, int unk28, float scale, float speed, float size, float angle) {
    float pos[3];
    float vec[3];
    EffectParticle* p;
    int idx;

    pos[0] = (float)start[0];
    pos[1] = (float)start[1];
    pos[2] = (float)start[2];
    vec[0] = (float)dir[0];
    vec[1] = (float)dir[1];
    vec[2] = (float)dir[2];
    if (fn_800C5B6C(pos, scale > speed ? scale : speed) == 0) {
        return false;
    }
    idx = lbl_804D57A4;
    p = &lbl_804D57A0[idx];
    lbl_804D57A4 = (idx + 1) % 32;
    fn_800E1098(&p->x, vec, angle);
    p->x += pos[0];
    p->y += pos[1];
    p->z += pos[2];
    memcpy(p->color, color, 4);
    p->unk24 = 360.0f * RandUnit();
    p->unk1C = size;
    p->unk20 = size;
    p->scale = scale;
    p->speed = speed;
    p->life = life;
    p->alpha = alpha;
    p->id = id;
    p->unk28 = unk28;
    return true;
}

// Releases the effect-particle ring buffer and resets its cursor (retail
// 0x802C2D20). Other units still call this under its placeholder name, so the
// symbol keeps C linkage; descriptive name: EffectParticlePoolShutdown.
extern "C" void fn_802C2D20(void) {
    if (lbl_804D57A0 != 0) {
        VFree(lbl_804D57A0);
        lbl_804D57A0 = 0;
    }
    lbl_804D57A4 = 0;
}

// ---- effect-particle drawing passes (retail 0x802C2D5C, 0x802C2E5C) ----
// Each entry is a camera-facing quad whose near/far colour pair (life/alpha)
// and size pair (scale/speed) are blended by t = unk1C / unk20.
extern void Draw3DBegin(int id, void* data);
extern void DrawWorldQuadFlipped(float size, float angle, float* pos,
                                 u8 r, u8 g, u8 b, u8 a);
extern void Draw3DEnd(void);

// Draws the particles whose category field (unk28) is 0 (retail 0x802C2D5C).
// fn_802C2D5C
extern "C" void fn_802C2D5C(void) {
    int i;

    for (i = 0; i != 32; i++) {
        EffectParticle* p = &lbl_804D57A0[i];
        float t;

        if (p->unk28 != 0 && p->unk1C > 1.1920929e-07f) {
            Draw3DBegin(p->id, 0);
            t = p->unk1C / p->unk20;
            DrawWorldQuadFlipped(p->scale * t + p->speed * (1.0f - t),
                                 p->unk24, &p->x, p->color[0], p->color[1], p->color[2],
                                 ((float)p->life * t +
                                  (float)p->alpha * (1.0f - t)));
            Draw3DEnd();
        }
    }
}

// Draws every particle whose category field (unk28) is not 1 (retail 0x802C2E5C).
// fn_802C2E5C
extern "C" void fn_802C2E5C(void) {
    int i;

    for (i = 0; i != 32; i++) {
        EffectParticle* p = &lbl_804D57A0[i];
        float t;

        if (p->unk28 != 1 && p->unk1C > 1.1920929e-07f) {
            Draw3DBegin(p->id, 0);
            t = p->unk1C / p->unk20;
            DrawWorldQuadFlipped(p->scale * t + p->speed * (1.0f - t),
                                 p->unk24, &p->x, p->color[0], p->color[1], p->color[2],
                                 ((float)p->life * t +
                                  (float)p->alpha * (1.0f - t)));
            Draw3DEnd();
        }
    }
}

// Decrements the timer field (unk1C) of all 32 effect particles by one frame's
// delta, clamping expired timers to zero (retail 0x802C2F5C). Other units still
// call this under its placeholder name, so the symbol keeps C linkage;
// descriptive name: EffectParticlesTickTimers.
extern "C" void fn_802C2F5C(float dt)
{
    int i;

    for (i = 0; i < 32; i++) {
        EffectParticle* p = &lbl_804D57A0[i];
        if (p->unk1C > dt)
            p->unk1C -= dt;
        else
            p->unk1C = 0.0f;
    }
}

int AssetFind(u32 type, u32 id);                // 0x8007EB34
void TextureLoad(s16* handle, int flag);        // 0x8000F738

// Allocates the 32-entry effect-particle ring buffer, clears its cursor and
// resolves and loads the three effect textures (retail 0x802C301C). Other units
// still call this under its placeholder name, so the symbol keeps C linkage;
// descriptive name: EffectParticlePoolInit.
extern "C" void fn_802C301C(void)
{
    u32 i;

    lbl_804D57A0 = (EffectParticle*)VAlloc(0x580);
    lbl_804D57A4 = 0;
    for (i = 0; i != 3; i++) {
        lbl_803C4D00[i].handle = (s16)AssetFind(0xF2E2BEB8, lbl_803C4D00[i].asset);
        TextureLoad(&lbl_803C4D00[i].handle, 1);
    }
}

// No-op hook: still called as a placeholder from another unit, so it keeps
// its symbol name. Retail is a single `blr`.
extern "C" void fn_802C30A0(void) {
}
