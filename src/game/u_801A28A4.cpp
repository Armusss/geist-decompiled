// u_801A28A4.cpp: a Geist possession helper unit: state bits, follow slots and the dog-fetch message check
// (0x801A28A4-0x801A6094). Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned long u32;
typedef signed int s32;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN", "",
};

extern u8 __upper_map[];

inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s, u32 h) {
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

// Runtime state-machine table: 16-byte records.
struct GeistStateEntry {
    void (*enter)(int actor);   // 0x0
    int (*leave)(int actor);    // 0x4
    int (*update)(int actor);   // 0x8
    const char* name;           // 0xc
};
extern GeistStateEntry lbl_803AAA08[];

int HasCondition(void* mem, int cond);
int MemFlagIsSet(void* mem, int flag);
void ConditionSetBit(void* mem, int bit, int value);
void ConditionUpdateBit(void* mem, int bit, int value);
extern "C" void fn_800BBCA8(int actor);

extern "C" int fn_80019F88(int* p, void* actor);
extern "C" void* memset(void* dst, int value, u32 size);
extern "C" int SendMsg(int to, int msg, void* data);
class Owner;
int OwnerId(Owner* owner);
int ActorPlayAnim(int actor, u32 anim, int arg);
int MemFlagIsSet(void* flags, int bit);
extern "C" int fn_80049940(void);
void FollowSetTargetObj(void* follow, void* obj);
extern "C" void fn_800BC56C(int, int);
extern "C" void fn_8028C188(void*, char*, int);
extern "C" void fn_80162658(int, int);
int GeistA28A4SplineDebugMsg(int* p);
u32 GeistA28A4DogFetchPickState(int actor);

String operator+(const String& a, const String& b); // 0x800225C8

// The 0x24-byte state block hung at actor +0x130.
struct GeistA28A4State {
    float unk00;    // 0x00: time in the current state
    float unk04;    // 0x04
    float unk08;    // 0x08
    float unk0C;    // 0x0C
    int unk10;      // 0x10: fetch target (-1 none)
    u8 unk14;       // 0x14: state index
    u8 unk15;       // 0x15: flag bits
    u8 unk16;       // 0x16
    u8 unk17[0x24 - 0x17];
};

// The name reply of message 0x41E (the same helper shape as HostRideStateName).
static inline void GeistA28A4StateName(void* out, const char* s)
{
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Message handler for the actor this unit belongs to.
// Payload of the 0x400 state query the handler sends to its own actor.
struct GeistA28A4QueryMsg {
    int actor;
    int owner;
    int unk08[4];
    int flags; // 0x18
    int unk1C;
};

// The message cases are inline handlers: the retail stack puts the name strings of 0x41E above the locals of
// 0x40A and 0x1800, and those locals are in the reverse order of the cases.
static inline int GeistA28A4SetValue(int* p)
{
    GeistA28A4State* state = *(GeistA28A4State**)(p[0] + 0x130);
    if (fn_80019F88(p, (void*)p[0]) != 0)
        return 1;
    switch (p[1]) {
    case 0x1EFEB8:
        if (p[3] != 0)
            state->unk15 |= 2;
        else
            state->unk15 &= ~2;
        state->unk15 |= 1;
        return 0;
    case 0x2DD2C39C:
        state->unk10 = p[3];
        state->unk15 |= 1;
        return 1;
    }
    return 0;
}

static inline int GeistA28A4Query(int* p)
{
    int actor = p[0];
    GeistA28A4QueryMsg arg;
    u32 hash;
    arg.actor = actor;
    arg.owner = OwnerId((Owner*)actor);
    (*(void (**)(int, void*))(p[0] + 0x30))(0x400, &arg);
    hash = StrHash("QUERY", p[2]);
    if (ActorPlayAnim(OwnerId((Owner*)actor), hash, p[1]) != 0) {
        p[3] = 0;
        return 1;
    }
    if (MemFlagIsSet((void*)(actor + 0x270), 0xB) != 0)
        return 1;
    if (*(float*)(actor + 0x904) > 0.0f) {
        if (p[2] == 0x3CA34BD6 && (arg.flags & 1) == 0) {
            p[3] = 0x1379C466;
            return 1;
        }
        if (p[2] == 0x7C44EC3D && (arg.flags & 1) == 0 && fn_80049940() != 0) {
            p[3] = (int)0xA53F7E23;
            return 1;
        }
    }
    return 0;
}

static inline void GeistA28A4DebugTarget(int actor, int* p)
{
    u32 buf[8];
    memset(buf, 0, 0x20);
    if (SendMsg(p[1], 0x400, buf) != 0 && buf[0] != 0) {
        FollowSetTargetObj((void*)(actor + 0x270), (void*)buf[0]);
        fn_800BC56C(actor, buf[0]);
        *(int*)(actor + 0x224) = p[3];
        *(int*)(actor + 0x228) = p[4];
    }
}

int u801A28A4MsgHandler(int msg, int* p)
{
    switch (msg) {
    case 0x400: {
        int actor = p[0];
        p[1] = *(int*)(actor + 0x38);
        p[3] = *(float*)(actor + 0x904) > 0.0f ? 1 : 0;
        ((float*)p)[4] = 1.0f;
        ((float*)p)[5] = 1.0f;
        p[6] = 2;
        p[7] = 0;
        return 1;
    }
    case 0x41E: {
        GeistA28A4State* state = *(GeistA28A4State**)(p[0] + 0x130);
        switch (p[1]) {
        case (int)0xAD8576FA:
            GeistA28A4StateName(&p[3], lbl_803AAA08[state->unk14].name);
            return 0;
        }
        return 0;
    }
    case 0x41D:
        return GeistA28A4SetValue(p);
    case 0x407:
        (*(GeistA28A4State**)(p[0] + 0x130))->unk15 |= 1;
        return 0;
    case 0x40A:
        return GeistA28A4Query(p);
    case 0x409: {
        int actor = p[0];
        GeistA28A4State* state = *(GeistA28A4State**)(actor + 0x130);
        int target = p[1];
        if (state->unk0C < 0.0f) {
            ConditionSetBit((void*)(actor + 0x270), 0x12, 1);
            FollowSetTargetObj((void*)(actor + 0x270), (void*)target);
            ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
            state->unk0C = 60000.0f;
        } else {
            ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
        }
        return 0;
    }
    case 0xC14:
        return GeistA28A4SplineDebugMsg(p);
    case 0x1800: {
        int actor = p[0];
        if ((*(GeistA28A4State**)(actor + 0x130))->unk14 == 0x0A) {
            GeistA28A4DebugTarget(actor, p);
            return 1;
        }
        return 0;
    }
    }
    return 0;
}

// Per-frame update: advances the state timer and runs the current state's
// update callback, switching states when the callback or a flag asks for it.
int u801A2D90Update(void* owner)
{
    int actor = (int)owner;
    u8* state = (u8*)*(int*)(actor + 0x130);
    int next;

    if (*(float*)(actor + 0x904) <= 0.0f ||
        HasCondition((void*)(actor + 0x270), 10) != 0 ||
        HasCondition((void*)(actor + 0x270), 11) != 0)
        return 1;

    if (MemFlagIsSet((void*)(actor + 0x270), 5) != 0 && state[0x14] != 1)
        state[0x15] |= 1;
    *(float*)state = *(float*)state + *(float*)(actor + 0x138);
    if (lbl_803AAA08[state[0x14]].update(actor) != 0 || (state[0x15] & 1) != 0) {
        state[0x15] &= ~1;
        next = GeistA28A4DogFetchPickState(actor);
        if (state[0x14] != next && lbl_803AAA08[state[0x14]].leave(actor) != 0) {
            *(float*)state = 0.0f;
            lbl_803AAA08[next].enter(actor);
            ConditionSetBit((void*)(actor + 0x270), 0x40, 0);
            ConditionSetBit((void*)(actor + 0x270), 0x41, 0);
            ConditionSetBit((void*)(actor + 0x270), 0x43, 0);
            ConditionSetBit((void*)(actor + 0x270), 0x42, 0);
        }
    }
    fn_80162658(actor, actor + 0x894);
    return 1;
}

void VFree(void* p);
void* VAlloc(int size);
int AssetFind(u32 id, u32 index);
extern "C" void* memset(void* dst, int val, u32 n);
extern "C" void fn_800CC984();
bool GeistA28A4DogFetchMsgCheck(int self, u32 msg);
extern "C" void fn_800B2E34(int actor, int a, int b);
extern "C" void fn_800B3164(int actor, int a, int b);
extern "C" void fn_800CECCC(int actor);
extern "C" int SendMsg(int to, int msg, void* data);
class Owner;
void OwnerUpdateSlots(Owner* owner);
int FxFind(const char* name);
int GeistA28A4DogFetchCheck(int actor);
extern int lbl_804D3090;
extern int lbl_804D3094;
extern int lbl_804D3098;

// Releases the state buffer at +0x130 and clears the handler slot at +0x104.
void GeistA28A4StateDetach(int self)
{
    *(int*)(self + 0x104) = 0;
    VFree(*(void**)(self + 0x130));
    *(int*)(self + 0x130) = 0;
}

// Allocates the 0x24-byte state buffer, installs the handlers and enters the
// initial state chosen by the actor query at 0x801A5E00.
void GeistA28A4StateAttach(void* owner)
{
    int self = (int)owner;
    char* mem = (char*)VAlloc(0x24);

    if (mem == 0) {
        *(int*)(self + 0x130) = 0;
    } else {
        int filler = (int)&fn_800CC984;

        *(char**)(self + 0x130) = mem;
        *(int*)(self + 0xfc) = (int)&GeistA28A4DogFetchCheck;
        *(int*)(self + 0x5fc) = filler;
        *(int*)(self + 0x600) = filler;
        memset(mem, 0, 0x24);
        mem[0x16] = 1;
        *(float*)mem = 0.0f;

        mem[0x14] = GeistA28A4DogFetchPickState(self);
        lbl_803AAA08[((u8*)mem)[0x14]].enter(self);

        lbl_804D3090 = AssetFind(0xF1754BF2, 0x46B8BB2);
        lbl_804D3094 = AssetFind(0xF1754BF2, 0x68539EA1);
    }
}

// Allocates the 0x24-byte dog-fetch state buffer, installs the state
// callbacks and enters the initial state chosen by fn_801A5E00.
void GeistA28A4DogFetchInit(void* owner)
{
    int self = (int)owner;
    char* mem = (char*)VAlloc(0x24);

    if (mem == 0) {
        *(int*)(self + 0x130) = 0;
        return;
    }

    *(char**)(self + 0x130) = mem;
    *(int*)(self + 0xfc) = (int)&GeistA28A4DogFetchCheck;
    *(int*)(self + 0x604) = (int)&GeistA28A4DogFetchMsgCheck;
    *(int*)(self + 0x5fc) = (int)&fn_800CC984;
    *(int*)(self + 0x600) = (int)&fn_800CC984;

    *(float*)(mem + 0x0) = 0.0f;
    *(float*)(mem + 0x8) = 0.0f;
    *(float*)(mem + 0xc) = 0.0f;
    *(int*)(mem + 0x10) = -1;

    mem[0x14] = (u8)GeistA28A4DogFetchPickState(self);
    mem[0x15] = 0;
    mem[0x16] = 0;
    mem[0x14] = (u8)GeistA28A4DogFetchPickState(self);

    lbl_803AAA08[((u8*)mem)[0x14]].enter(self);

    lbl_804D3090 = AssetFind(0xF1754BF2, 0x46B8BB2);
    lbl_804D3094 = AssetFind(0xF1754BF2, 0x68539EA1);
    lbl_804D3098 = FxFind("dog_fetch");
}

static inline void GeistA28A4SetVarInt(int target, u32 hash, int value)
{
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

// Sends the 0x21C664 request of message 0xC14 (sender `from`) to `target`; retail loads both before the test.
static inline void GeistA28A4SendFetch(int target, int from)
{
    if (target != -1) {
        int msgData[4];
        msgData[2] = from;
        msgData[3] = 0x21C664;
        msgData[1] = 0;
        SendMsg(target, 0xc14, msgData);
    }
}

// Dog-fetch state check: while the actor's condition flag is clear it
// releases the actor's slots and broadcasts the fetch request for each of
// its four sub-objects; otherwise it updates the owner's slots normally.
int GeistA28A4DogFetchCheck(int actor)
{
    if ((char*)actor == 0)
        return 0;

    char* self = (char*)actor;
    char* state = *(char**)(self + 0x130);

    if (MemFlagIsSet((void*)((int)self + 0x270), 5) == 0) {
        fn_800B2E34((int)self, 0, 0);
        fn_800B3164((int)self, 0, 0);

        char* slot = self;
        for (int i = 0; i < 4; i++, slot += 0x28) {
            if ((*(int*)(state + 0x10) != -1 && (*(u32*)(slot + 0x158) & 0x40) == 0) ||
                ((*(u32*)(slot + 0x158) & 0x40) == 0 && (*(u32*)(slot + 0x158) & 1) != 0)) {
                *(int*)(slot + 0x150) = 4;
                GeistA28A4SetVarInt(*(int*)(self + 0x38), 0xF9D0235B, 1);
            }
        }

        fn_800CECCC((int)self);
    } else {
        OwnerUpdateSlots((Owner*)self);
    }
    return 1;
}

// Dog-fetch state message check: asks the target at +0x130's actor object
// whether the message can be accepted in the current state.
// 0x400 reply block written by the queried actor's message handler.
struct DogFetchTargetInfo {
    void* obj;          // 0x00
    int unk04;          // 0x04
    int unk08;          // 0x08
    int unk0C;          // 0x0C
    int unk10[4];       // 0x10
};

bool GeistA28A4DogFetchMsgCheck(int self, u32 msg)
{
    int obj = *(int*)(self + 0x130);
    DogFetchTargetInfo info;

    memset(&info, 0, sizeof(info));
    if (SendMsg(msg, 0x400, &info) == 0 || info.obj == 0)
        return 0;
    if (*(int*)(obj + 0x10) != -1)
        return (msg >> 24) == 0x4a;
    switch (msg >> 24) {
    case 0x13:
        if (HasCondition((u8*)info.obj + 0x270, 0xb) != 0 || info.unk0C == 0)
            return 0;
        return 1;
    case 2:
        return info.unk0C != 0;
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Dog-fetch state update (0x801A33B4).
extern int lbl_804D5168;

float __fabsf(float f);
inline float fabsf(float x) { return __fabsf(x); }

void FollowSetTargetObj(void* follow, void* obj);
void ConditionUpdateBit(void* mem, int bit, int value);
void ConditionSetBit(void* mem, int bit, int value);
extern "C" int fn_800B26B8(int actor);
extern "C" u32 fn_800B1ED4(int actor, int mode);
extern "C" int fn_800B1EF4(int actor, int mode);
extern "C" void fn_800B1F20(int actor, int mode);
extern "C" void fn_800B2418(float f, int actor, int mode);
extern "C" int fn_800B261C(int actor, int mode, void* out);
extern "C" int fn_800B912C(int a, u32 id, int b, int c, void* fn, void* actor);
extern "C" int fn_800B9360(int a, u32 id, int b, int c);
extern "C" int fn_800BAF40(int actor);
extern "C" void fn_800BBCA8(int actor);
int FollowGetTargetObj(void* follow);
int FollowGetTargetPos(void* follow, Vec3* pos);
void FollowSetTargetVec(void* follow, Vec3* pos);
void ActorAimOffset2D(void* actor, float* pos, float* yaw, float* pitch);
struct Mtx34;
struct Actor;
void ActorGetMatrix(Mtx34* mtx, const Actor* actor);
int ActorPlayAnim(int actor, u32 anim, int arg);
extern "C" void fn_800A025C(float* out, void* mtx, int idx);
extern "C" void fn_800E1098(float* dst, float* src, float scale);
void RangeResetPending(void* p);
int GeistA28A4FetchAimCheck(int targetId, int actor);
extern "C" void fn_8016F120(int a, int b);

// Dog-fetch state update: tracks the target, aims at it and runs the
// avoidance/approach state machine held in the +0x130 block.
u32 GeistA28A4DogFetchUpdate(int id)
{
    GeistA28A4State* obj;
    int mode;
    u32 flags = 0;
    char* actor = (char*)id;
    obj = *(GeistA28A4State**)(actor + 0x130);
    mode = fn_800B26B8((int)actor);
    float pos[3];
    float aimPitch;
    float aimYaw;
    float pos2[3];
    float aimPitch2;
    float aimYaw2;
    char* tgt;
    char* tgt2;

    if (mode != 4)
        flags = fn_800B1ED4((int)actor, mode);

    tgt = (char*)FollowGetTargetObj((void*)(actor + 0x270));
    if (tgt != 0) {
        pos[0] = (float)*(int*)(tgt + 0x24);
        pos[1] = (float)*(int*)(tgt + 0x28);
        pos[2] = (float)*(int*)(tgt + 0x2c);
        ActorAimOffset2D((void*)actor, pos, &aimYaw, &aimPitch);
    } else if (FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos) != 0) {
        ActorAimOffset2D((void*)actor, pos, &aimYaw, &aimPitch);
    } else {
        aimPitch = 3.4028235e+38f;
        aimYaw = 0.0f;
    }
    while (aimYaw < -180.0f)
        aimYaw += 360.0f;
    while (aimYaw > 180.0f)
        aimYaw -= 360.0f;

    char* buf[8];
    if (SendMsg(obj->unk10, 0x400, buf) != 0 && buf[0] != 0) {
        char* reply = buf[0];
        pos2[0] = (float)*(int*)(reply + 0x24);
        pos2[1] = (float)*(int*)(reply + 0x28);
        pos2[2] = (float)*(int*)(reply + 0x2c);
        ActorAimOffset2D((void*)actor, pos2, &aimYaw2, &aimPitch2);
        while (aimYaw2 < -180.0f)
            aimYaw2 += 360.0f;
        while (aimYaw2 > 180.0f)
            aimYaw2 -= 360.0f;
        tgt2 = buf[0];
    } else {
        return 1;
    }

    if (fn_800BAF40((int)actor) == -1 && *(int*)(actor + 0x224) != -1) {
        ActorPlayAnim(*(int*)(actor + 0x224), *(u32*)(actor + 0x228), *(int*)(actor + 0x38));
        *(int*)(actor + 0x224) = -1;
    }

    if (obj->unk15 & 0x10) {
        if (aimPitch2 < 650.0f) {
            obj->unk15 &= ~0x10;
            obj->unk15 |= 0x40;
            fn_800BBCA8((int)actor);
            *(int*)(actor + 0x288) = 0;
            float mtx[12];
            float v[3];
            ActorGetMatrix((Mtx34*)mtx, (const Actor*)tgt2);
            fn_800A025C(v, mtx, 1);
            v[2] = 0.0f;
            fn_800E1098(v, v, 100.0f);
            v[0] += *(float*)(actor + 0x84);
            v[1] += *(float*)(actor + 0x88);
            v[2] += *(float*)(actor + 0x8c);
            FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)v);
            ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
        } else if (fabsf(aimYaw2) > 5.0f) {
            ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
            FollowSetTargetObj((void*)(actor + 0x270), (void*)tgt2);
        } else {
            obj->unk15 &= ~0x10;
            obj->unk15 |= 0x20;
            fn_800BC56C((int)actor, (int)tgt2);
            *(int*)(actor + 0x288) = 2;
        }
    } else if (obj->unk15 & 0x20) {
        obj->unk08 += *(float*)(actor + 0x138);
        if (aimPitch2 < 650.0f || fn_800BAF40((int)actor) == -1 || obj->unk08 > 5000.0f) {
            obj->unk15 &= ~0x20;
            obj->unk15 |= 0x40;
            fn_800BBCA8((int)actor);
            *(int*)(actor + 0x288) = 0;
            float mtx[12];
            float v[3];
            ActorGetMatrix((Mtx34*)mtx, (const Actor*)tgt2);
            fn_800A025C(v, mtx, 1);
            v[2] = 0.0f;
            fn_800E1098(v, v, 100.0f);
            v[0] += *(float*)(actor + 0x84);
            v[1] += *(float*)(actor + 0x88);
            v[2] += *(float*)(actor + 0x8c);
            FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)v);
            ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
        }
    } else if (obj->unk15 & 0x40) {
        if (fabsf(aimYaw) < 5.0f) {
            obj->unk15 &= ~0x40;
            ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
            GeistA28A4SendFetch(obj->unk10, *(int*)(actor + 0x38));
        }
    } else if (obj->unk15 & 4) {
        *(int*)(actor + 0x288) = 0;
        if (HasCondition((void*)(actor + 0x270), 0x29) == 0)
            obj->unk15 &= ~4;
    } else if (obj->unk15 & 8) {
        if (fabsf(aimYaw) <= 5.0f || aimPitch < 1.1920929e-07f) {
            ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
            ConditionSetBit((void*)(actor + 0x270), 0x29, 1);
            obj->unk15 &= ~8;
            obj->unk15 |= 4;
        } else {
            ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
        }
    } else {
        if (tgt == 0 || (int)(*(u32*)(tgt + 0x38) >> 24) != 0x4a) {
            if (mode < 4 && (flags & 0x40) && (flags & 0x100) && fn_800B1EF4((int)actor, mode) == 0) {
                int picked;
                fn_800B1F20((int)actor, mode);
                fn_800B2418(2000.0f, (int)actor, mode);
                if (fn_800B261C((int)actor, mode, &picked) != 0) {
                    obj->unk04 = 10000.0f;
                    FollowSetTargetObj((void*)(actor + 0x270), (void*)picked);
                    fn_800BC56C((int)actor, picked);
                    *(int*)(actor + 0x288) = 3;
                    fn_8016F120(lbl_804D3098, (int)actor + 0x24);
                }
                goto done;
            }
        }

        if (tgt != 0) {
            if ((int)(*(u32*)(tgt + 0x38) >> 24) == 0x4a) {
                if (fn_800BAF40((int)actor) != -1) {
                    if (mode == 4) {
                        RangeResetPending((void*)(actor + 0x270));
                        *(int*)(actor + 0x288) = 0;
                    }
                    obj->unk04 = obj->unk04 - *(float*)(actor + 0x138);
                    if (obj->unk04 <= 0.0f) {
                        fn_800BBCA8((int)actor);
                        RangeResetPending((void*)(actor + 0x270));
                        *(int*)(actor + 0x288) = 0;
                    }
                    if (aimPitch < 350.0f) {
                        if (fabsf((210.0f + (float)*(int*)(tgt + 0x2c)) - *(float*)(actor + 0x8c)) < 30.0f) {
                            fn_800BBCA8((int)actor);
                            obj->unk15 |= 8;
                            *(int*)(actor + 0x288) = 0;
                        }
                    }
                } else {
                    *(int*)(actor + 0x288) = 0;
                    if (aimPitch < 350.0f)
                        obj->unk15 |= 8;
                    else
                        RangeResetPending((void*)(actor + 0x270));
                }
            } else if ((int)(*(u32*)(tgt + 0x38) >> 24) != 2) {
                if (fn_800BAF40((int)actor) != -1) {
                    *(int*)(actor + 0x288) = 3;
                } else {
                    *(int*)(actor + 0x288) = 0;
                    if (!(aimPitch < 100.0f))
                        RangeResetPending((void*)(actor + 0x270));
                }
            }
        } else {
            if (lbl_804D5168 != 0) {
                int found = fn_800B912C(0, 0xD1BE1DD, *(int*)(actor + 0x38), 1, (void*)&GeistA28A4FetchAimCheck, (void*)actor);
                if (found == -1)
                    found = fn_800B9360(0, 0xD1BE1DD, *(int*)(actor + 0x38), 1);
                if (found != -1) {
                    char* msgBuf[8];
                    memset(msgBuf, 0, 0x20);
                    if (SendMsg(found, 0x400, msgBuf) != 0 && msgBuf[0] != 0) {
                        FollowSetTargetObj((void*)(actor + 0x270), (void*)msgBuf[0]);
                        fn_800BC56C((int)actor, (int)msgBuf[0]);
                    }
                }
            }
            if (fn_800BAF40((int)actor) == -1) {
                if (aimPitch2 > 1000.0f)
                    ConditionSetBit((void*)(actor + 0x270), 0x3c, 1);
                else
                    ConditionSetBit((void*)(actor + 0x270), 0x3c, 0);
            }
        }
    }

done:
    if (HasCondition((void*)(actor + 0x270), 0x3c) != 0) {
        if ((obj->unk15 & 0x70) != 0 || (obj->unk15 & 0x0c) != 0 || fn_800BAF40((int)actor) != -1)
            ConditionSetBit((void*)(actor + 0x270), 0x3c, 0);
    }
    return 0;
}

extern "C" void fn_800B6CAC(int actor, void* fn);
extern "C" void fn_800B6D04(int actor, void* fn);
float GeistA28A4FetchAimProgress(int actor, float* dir);

// Dog-fetch state start (0x801A3C98): runs the actor wake-up, installs the
// state callback at +0xfc and clears the two fetch range bits.
int GeistA28A4DogFetchStart(int actor)
{
    fn_800BBCA8(actor);
    fn_800B6CAC(actor, (void*)&GeistA28A4FetchAimProgress);
    ConditionUpdateBit((void*)(actor + 0x270), 0x1c, 0);
    ConditionSetBit((void*)(actor + 0x270), 0x3c, 0);
    return 1;
}

// Dog-fetch state stop (0x801A3CF8): resets the fetch range, clears the state
// callback at +0xfc, drops the pending action and clears the two range bits.
int GeistA28A4DogFetchStop(int actor)
{
    u8* obj = *(u8**)(actor + 0x130);

    obj[0x14] = 10;
    obj[0x15] &= ~4;
    obj[0x15] &= ~8;
    RangeResetPending((void*)(actor + 0x270));
    fn_800BBCA8(actor);
    fn_800B6D04(actor, (void*)&GeistA28A4FetchAimProgress);
    *(int*)(actor + 0x288) = 0;
    ConditionUpdateBit((void*)(actor + 0x270), 0x1c, 1);
    return 1;
}

// Shared setup for the fetch behaviour's embedded helper, then success.
extern "C" int fn_80162610(int actor, int mem, int arg);

int GeistA28A4FetchCheckEnter(int actor)
{
    fn_80162610(actor, actor + 0x894, 0);
    return 1;
}

// Keeps the fetch condition bits in sync with the attached helper's state.
extern "C" int fn_80162940(int mem, int flag);
void ConditionUpdateBit(void* mem, int bit, int value);

int GeistA28A4FetchStateCheck(int actor)
{
    if (fn_80162940(actor + 0x894, 1) != 0) {
        ConditionUpdateBit((void*)(actor + 0x270), 0, 0);
        return 1;
    }
    if (HasCondition((void*)(actor + 0x270), 0x10) != 0) {
        if (HasCondition((void*)(actor + 0x270), 4) != 0 ||
            *(float*)(actor + 0x904) < 1000.0f) {
            ConditionSetBit((void*)(actor + 0x270), 0x10, 0);
            ConditionUpdateBit((void*)(actor + 0x270), 0, 0);
            return 1;
        }
    }
    return 0;
}

// Fetch state enter (0x801A3E64): switches to the fetch sub-state, resets the
// state timer, drops the pending action and re-arms the helper condition bit.
int GeistA28A4FetchStateEnter(int actor)
{
    u8* obj = *(u8**)(actor + 0x130);

    obj[0x14] = 9;
    *(float*)(obj + 0xc) = 60000.0f;
    fn_800BBCA8(actor);
    *(int*)(actor + 0x288) = 0;
    fn_80162610(actor, actor + 0x894, 1);
    ConditionUpdateBit((void*)(actor + 0x270), 0, 1);
    return 1;
}

// Always-true state predicate (0x801A3ED0).
int GeistA28A4StateAlwaysTrue(void)
{
    return 1;
}

// Dog-fetch target tracking update (0x801A3ED8): picks the current target
// object or slot position from the actor's mode list, keeps the follow
// condition in sync and decides the next fetch step from the target value.
void FollowSetTargetObj(void* follow, void* obj);
int ConditionGetOwner(void* cond);
void OwnerSlotGetPosition(int actor, int slot, float* pos);
class Owner;
float OwnerValue(Owner* owner, void* p);
float OwnerValue(Owner* owner, Vec3* v);

// Takes up the current follow slot; returns 1 when a fresh target was set.
static inline int FetchTakeSlot(int actor, int mode)
{
    if (mode < 4 && (fn_800B1ED4(actor, mode) & 0x40) == 0) {
        int pending = fn_800B1EF4(actor, mode);
        int obj;

        fn_800B1F20(actor, mode);
        if (fn_800B261C(actor, mode, &obj) != 0) {
            FollowSetTargetObj((void*)(actor + 0x270), (void*)obj);
        } else {
            float pos[3];

            OwnerSlotGetPosition(actor, mode, pos);
            FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)pos);
        }
        if (pending == 0) {
            ConditionUpdateBit((void*)(actor + 0x270), 3, 1);
            return 1;
        }
    }
    return 0;
}

int GeistA28A4FetchTrackUpdate(void* owner)
{
    int mode;
    int actor = (int)owner;
    void* target = (void*)FollowGetTargetObj((void*)(actor + 0x270));
    int updated;

    mode = fn_800B26B8(actor);

    updated = FetchTakeSlot(actor, mode);
    if (updated > 0) {
        if (ConditionGetOwner((void*)(actor + 0x270)) == 2) {
            target = (void*)FollowGetTargetObj((void*)(actor + 0x270));
            fn_800BC56C(actor, (int)target);
        } else {
            FollowSetTargetObj((void*)(actor + 0x270), target);
        }
    }
    if (target == 0)
        return 1;
    {
        float value = OwnerValue((Owner*)actor, (void*)target);

        if (value < (float)*(int*)(*(int*)(actor + 0xc4) + 0xc8))
            return 1;
        if (fn_800BAF40(actor) == -3) {
            if (value >= 1200.0f)
                *(int*)(actor + 0x288) = 3;
            else
                *(int*)(actor + 0x288) = 2;
        } else {
            fn_800BC56C(actor, (int)target);
            *(int*)(actor + 0x288) = 0;
        }
    }
    return 0;
}

// Fetch state start (0x801A40CC): switches the state block to fetch, resets
// the state timer, clears the fetch condition bit and clears the pending step.
int GeistA28A4FetchStateStart(int actor)
{
    u8* state = *(u8**)(actor + 0x130);

    state[0x14] = 8;
    *(float*)(state + 0xc) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
    fn_800BC56C(actor, FollowGetTargetObj((void*)(actor + 0x270)));
    *(int*)(actor + 0x288) = 3;
    return 1;
}

extern "C" int fn_800CDBE0(int actor);

// Follow behaviour enter (0x801A4138): installs the follow-state callback and
// clears the pending fetch step.
int GeistA28A4FollowStateEnter(int actor)
{
    fn_800B6CAC(actor, (void*)&fn_800CDBE0);
    *(int*)(actor + 0x288) = 0;
    return 1;
}

// Refreshes the follow target from the actor's active mode slot; true when the follow condition was raised.
// The slot and target checks inline it (li r0,1 / li r0,0 joining before the test).
static inline int GeistA28A4RefreshFollowSlot(int actor)
{
    int mode = fn_800B26B8(actor);

    if (mode < 4 && (fn_800B1ED4(actor, mode) & 0x40) == 0) {
        int pending = fn_800B1EF4(actor, mode);
        int obj;

        fn_800B1F20(actor, mode);
        if (fn_800B261C(actor, mode, &obj) != 0) {
            FollowSetTargetObj((void*)(actor + 0x270), (void*)obj);
        } else {
            float pos[3];

            OwnerSlotGetPosition(actor, mode, pos);
            FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)pos);
        }
        if (pending == 0) {
            ConditionUpdateBit((void*)(actor + 0x270), 3, 1);
            return 1;
        }
    }
    return 0;
}

// Fetch-range slot check (0x801A4B58): while the state timer is past the start
// threshold it refreshes the follow target from the actor's mode slot, then
// reports whether the target is still inside the configured range.
// Follow target range check (0x801A4178): refreshes the follow target from the
// actor's mode slot, then reports whether the target's value is still at least
// the actor's configured range.
int GeistA28A4FollowTargetRangeCheck(void* owner)
{
    int actor = (int)owner;
    int target = FollowGetTargetObj((void*)(actor + 0x270));

    if (GeistA28A4RefreshFollowSlot(actor) > 0) {
        if (ConditionGetOwner((void*)(actor + 0x270)) == 2) {
            target = FollowGetTargetObj((void*)(actor + 0x270));
            fn_800BC56C(actor, target);
        } else {
            FollowSetTargetObj((void*)(actor + 0x270), (void*)target);
        }
    }
    if ((void*)target == 0)
        return 1;
    {
        float value = OwnerValue((Owner*)actor, (void*)target);
        float range = (float)*(int*)(*(int*)(actor + 0xc4) + 0xcc);

        return value >= range;
    }
}

// Enter handler of behaviour state 7.
int GeistA28A4State7Enter(int actor)
{
    u8* state = *(u8**)(actor + 0x130);
    state[0x14] = 7;
    *(float*)(state + 0xC) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
    ConditionUpdateBit((void*)(actor + 0x270), 9, 1);
    fn_800BBCA8(actor);
    fn_800B6D04(actor, (void*)fn_800CDBE0);
    *(int*)(actor + 0x288) = 1;
    return 1;
}

// Leave handler of behaviour state 7.
int GeistA28A4State7Leave(int actor)
{
    ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
    ConditionUpdateBit((void*)(actor + 0x270), 9, 0);
    return 1;
}

// Fetch range update (0x801A43D4): once the state timer has passed the
// configured start threshold, refreshes the follow target from the actor's
// mode slot and reports whether the target's value exceeds the fetch range.
int GeistA28A4FetchRangeUpdate(int actor)
{
    u8* state = *(u8**)(actor + 0x130);
    int mode;
    float pos[3];
    float slotPos[3];

    if (*(float*)state < 400.0f)
        return 0;

    mode = fn_800B26B8(actor);
    if (mode < 4 && (fn_800B1ED4(actor, mode) & 0x40) == 0) {
        int pending = fn_800B1EF4(actor, mode);
        int obj;

        fn_800B1F20(actor, mode);
        if (fn_800B261C(actor, mode, &obj) != 0) {
            FollowSetTargetObj((void*)(actor + 0x270), (void*)obj);
        } else {
            OwnerSlotGetPosition(actor, mode, slotPos);
            FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)slotPos);
        }
        if (pending == 0)
            ConditionUpdateBit((void*)(actor + 0x270), 3, 1);
    }
    if (ConditionGetOwner((void*)(actor + 0x270)) != 0) {
        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        if (OwnerValue((Owner*)actor, (Vec3*)pos) > 750.0f)
            return 1;
    }
    return 0;
}

// Enter handler of behaviour state 6 (0x801A4504): marks the state, sets the
// timer and the fetch condition bits, and clears the pending fetch step.
int GeistA28A4State6Enter(int actor)
{
    u8* state = *(u8**)(actor + 0x130);

    state[0x14] = 6;
    *(float*)(state + 0xc) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
    ConditionUpdateBit((void*)(actor + 0x270), 9, 1);
    fn_800BBCA8(actor);
    *(int*)(actor + 0x288) = 0;
    return 1;
}

// Fetch-state leave (0x801A4574): clears the two fetch condition bits and
// reports success.
int GeistA28A4FetchResetBits(int actor)
{
    ConditionUpdateBit((void*)(actor + 0x270), 8, 0);
    ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
    return 1;
}

extern "C" void fn_800B4C50(int pos, int actor, int priority, int flags, float value, float radius);

// Fetch-slot check (0x801A45C0): while the state timer is past the start
// threshold it refreshes the follow target, then reports whether the target
// value is outside the configured window.
int GeistA28A4FetchSlotCheck(int actor)
{
    float* state = *(float**)(actor + 0x130);

    if (*state < 400.0f)
        return 0;

    if (GeistA28A4RefreshFollowSlot(actor) > 0)
        fn_800B4C50(actor + 0x84, *(int*)(actor + 0x38), 2, 0x12, 201.0f, 5000.0f);

    if (ConditionGetOwner((void*)(actor + 0x270)) != 0) {
        float pos[3];
        float value;

        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        value = OwnerValue((Owner*)actor, (Vec3*)pos);
        if (value < 750.0f || value > 1350.0f)
            return 1;
    } else {
        return 1;
    }
    return 0;
}

// Dog-fetch retreat enter (0x801A4734): plays the fetch animation at the
// current target, switches the state block to the retreat state, arms the
// fetch condition bits and clears the pending step.
int GeistA28A4DogFetchRetreat(void* p)
{
    int actor = (int)p;
    u8* state = *(u8**)(actor + 0x130);

    if (state[0x14] != 5) {
        int target = FollowGetTargetObj((void*)(actor + 0x270));

        if (target != 0)
            ActorPlayAnim(*(int*)(actor + 0x38), 0x5B99AFD1, *(int*)(target + 0x38));
    }
    state[0x14] = 5;
    *(float*)(state + 0xC) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
    ConditionUpdateBit((void*)(actor + 0x270), 8, 1);
    fn_800BBCA8(actor);
    *(int*)(actor + 0x288) = 0;
    return 1;
}

// Always-true predicate of the dog-fetch retreat state (0x801A47DC).
int GeistA28A4DogFetchRetreatCheck(void)
{
    return 1;
}

extern "C" void fn_800BC5A8(int actor, void* pos);
extern "C" int fn_800BB218(void* actor, int arg, float* origin,
                           float* target, void* owner, float* factor,
                           float* out1, float* out2, float f);

// Dog-fetch retreat state update (0x801A47E4): refreshes the follow target
// from the actor's mode slot, then ends the retreat once the target leaves
// the configured range and picks the follow-up state.
int GeistA28A4DogFetchRetreatUpdate(void* owner)
{
    int mode;
    int actor = (int)owner;
    float* state = *(float**)(actor + 0x130);
    int updated = 0;

    mode = fn_800B26B8(actor);

    updated = FetchTakeSlot(actor, mode);
    if (updated > 0) {
        float pos[3];

        if (ConditionGetOwner((void*)(actor + 0x270)) == 2)
            return 1;
        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        fn_800BC5A8(actor, pos);
        *(int*)(actor + 0x288) = 2;
    }
    {
        float pos[3];
        float value;

        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        value = OwnerValue((Owner*)actor, (Vec3*)pos);
        if (*state > 5000.0f || value > 2300.0f) {
            RangeResetPending((void*)(actor + 0x270));
            return 1;
        }
        if (value < (float)*(int*)(*(int*)(actor + 0xc4) + 0xc8))
            return 1;
    }
    if (fn_800BAF40(actor) == -3) {
        *(int*)(actor + 0x288) = 2;
    } else if (fn_800BAF40(actor) == -1) {
        *(int*)(actor + 0x288) = 0;
    }
    return 0;
}

// Dog-fetch approach state update (0x801A49C0): moves the follow target a
// fraction of the way from the actor's position to the target's position and
static inline void Lerp3(float* to, float* from, float t)
{
    float dz, dy, dx;
    dx = to[0] - from[0];
    dy = to[1] - from[1];
    dz = to[2] - from[2];
    dx *= t;
    dy *= t;
    dz *= t;
    to[0] = from[0] + dx;
    to[1] = from[1] + dy;
    to[2] = from[2] + dz;
}

// switches the pending action to state 2.
int GeistA28A4DogFetchApproachUpdate(void* p)
{
    int actor = (int)p;
    char* state = *(char**)(actor + 0x130);
    float tgtPos[3];
    float actorPos[3];
    float factor;
    float out1;
    float out2;

    FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)tgtPos);
    state[0x14] = 4;
    *(float*)(state + 0xc) = 60000.0f;
    actorPos[0] = (float)*(int*)(actor + 0x24);
    actorPos[1] = (float)*(int*)(actor + 0x28);
    actorPos[2] = (float)*(int*)(actor + 0x2c);
    if (fn_800BB218((void*)actor,
                    *(int*)(actor + 0x2c4), actorPos, tgtPos, (void*)actor,
                    &factor, &out1, &out2, *(float*)(actor + 0x900)) != 0) {
        factor *= 0.95f;
        Lerp3(tgtPos, actorPos, factor);
    }
    fn_800BC5A8(actor, tgtPos);
    *(int*)(actor + 0x288) = 2;
    return 1;
}

// Fetch-range slot leave (0x801A4B0C): clears the fetch condition bits and
// reports success.
int GeistA28A4FetchSlotClearBits(int actor)
{
    ConditionUpdateBit((void*)(actor + 0x270), 4, 0);
    ConditionUpdateBit((void*)(actor + 0x270), 0x10, 0);
    return 1;
}

int GeistA28A4FetchSlotRangeCheck(void* owner)
{
    int actor = (int)owner;
    float* state = *(float**)(actor + 0x130);

    if (*state < 400.0f)
        return 0;

    if (!GeistA28A4RefreshFollowSlot(actor) && *state > 7000.0f)
        return 1;

    if (ConditionGetOwner((void*)(actor + 0x270)) != 0) {
        float pos[3];
        float value;

        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        value = OwnerValue((Owner*)actor, (Vec3*)pos);
        if (value < 1350.0f || value > 2300.0f)
            return 1;
    }
    return 0;
}

// Activates the special-state block on the actor and enables the two
// condition bits that this state depends on.
int GeistA28A4EnableStateBits(int actor)
{
    u8* state = *(u8**)(actor + 0x130);
    state[0x14] = 3;
    *(float*)(state + 0xc) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 4, 1);
    ConditionUpdateBit((void*)(actor + 0x270), 0x10, 1);
    fn_800BBCA8(actor);
    *(u32*)(actor + 0x288) = 0;
    return 1;
}

// Deactivates the two condition bits that the previous state enabled.
int GeistA28A4DisableStateBits(int actor)
{
    ConditionUpdateBit((void*)(actor + 0x270), 0xe, 0);
    ConditionUpdateBit((void*)(actor + 0x270), 0xf, 0);
    return 1;
}

// Follow-slot range check (0x801A4D84): while the state timer is past the start
// threshold it refreshes the follow target from the actor's active mode slot,
// then toggles the follow condition bits according to the owner value.
int GeistA28A4FollowSlotRangeCheck(void* owner)
{
    int actor = (int)owner;
    float* state = *(float**)(actor + 0x130);

    if (*state < 400.0f)
        return 0;

    if (!GeistA28A4RefreshFollowSlot(actor) && *state > 7000.0f)
        return 1;

    if (ConditionGetOwner((void*)(actor + 0x270)) != 0) {
        float pos[3];
        float value;

        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        value = OwnerValue((Owner*)actor, (Vec3*)pos);
        if (value > 4000.0f || value < 2300.0f)
            return 1;
        if (value <= 4000.0f && value > 3300.0f) {
            ConditionUpdateBit((void*)(actor + 0x270), 0xe, 1);
            ConditionUpdateBit((void*)(actor + 0x270), 0xf, 0);
        } else {
            ConditionUpdateBit((void*)(actor + 0x270), 0xe, 0);
            ConditionUpdateBit((void*)(actor + 0x270), 0xf, 1);
        }
    }
    return 0;
}

// Follow-slot enter (0x801A4F50): parks the special block in mode 2, resets its
// timer, enables the follow condition bit and notifies the owner.
int GeistA28A4FollowSlotEnter(int actor)
{
    u8* state = *(u8**)(actor + 0x130);

    state[0x14] = 2;
    *(float*)(state + 0xc) = 60000.0f;
    ConditionUpdateBit((void*)(actor + 0x270), 0xe, 1);
    fn_800BBCA8(actor);
    *(u32*)(actor + 0x288) = 0;
    return 1;
}

// Follow-offset state update (0x801A4FB0): refreshes the follow target from the
// actor's active mode slot, then keeps the retire target and pending step in
// sync with the follow-offset state block.
void FollowOffsetUpdate(void* p);
extern "C" void fn_800C748C(int actor);

int GeistA28A4FollowOffsetStateUpdate(void* owner)
{
    if (owner == 0)
        return 0;

    int actor = (int)owner;

    if (GeistA28A4RefreshFollowSlot(actor))
        return 1;
    if (*(int*)(actor + 0x220) == 0 && MemFlagIsSet((void*)(actor + 0x270), 5) == 0)
        return 1;
    if (*(int*)(actor + 0x220) == 2) {
        *(int*)(actor + 0x10c) = (int)&fn_800C748C;
        if ((void*)FollowGetTargetObj((void*)(actor + 0x270)) != *(void**)(actor + 0x22c)) {
            FollowSetTargetObj((void*)(actor + 0x270), *(void**)(actor + 0x22c));
            if (*(int*)(actor + 0x21c) != 0) {
                *(int*)(actor + 0x288) = *(int*)(actor + 0x21c);
                fn_800BC56C(actor, *(int*)(actor + 0x22c));
            }
        }
        if (fn_800BAF40(actor) == -1 && *(int*)(actor + 0x21c) != 0) {
            FollowSetTargetObj((void*)(actor + 0x270), 0);
            *(int*)(actor + 0x288) = 0;
        }
    }
    return 0;
}

// Follow-offset state leave (0x801A515C): restores the follow-offset update
// callback and clears the state's pending retire mode and condition bit.
int GeistA28A4FollowOffsetStateLeave(int actor)
{
    if (actor == 0)
        return 0;

    *(int*)(actor + 0x10c) = (int)&FollowOffsetUpdate;
    if (*(int*)(actor + 0x220) == 4)
        *(int*)(actor + 0x220) = 0;
    if (HasCondition((void*)(actor + 0x270), 0xd) != 0)
        ConditionSetBit((void*)(actor + 0x270), 0xd, 0);
    return 1;
}

// Enter handler of behaviour state 1: marks the state block and reports
// success. A null owner is rejected.
int GeistA28A4State1Enter(void* p)
{
    if (p == 0)
        return 0;
    u8* state = *(u8**)((char*)p + 0x130);
    state[0x14] = 1;
    return 1;
}

// Update/query handler of behaviour state 1: always reports success.
int GeistA28A4State1Check(void)
{
    return 1;
}

// Slot-target state update (0x801A5204): while the state timer is past the
// start threshold it refreshes the follow target from the actor's active mode
// slot, then reports whether the follow owner or a pending retire mode is set.
int GeistA28A4SlotTargetCheck(int actor)
{
    float* state = *(float**)(actor + 0x130);

    if (state[0] < 400.0f)
        return 0;

    state[3] = state[3] - *(float*)(actor + 0x138);
    if (HasCondition((void*)(actor + 0x270), 0x10) != 0)
        return 0;

    {
        int mode = fn_800B26B8(actor);

        if (mode < 4 && (fn_800B1ED4(actor, mode) & 0x40) == 0) {
            int pending = fn_800B1EF4(actor, mode);
            int obj;

            fn_800B1F20(actor, mode);
            if (fn_800B261C(actor, mode, &obj) != 0) {
                FollowSetTargetObj((void*)(actor + 0x270), (void*)obj);
            } else {
                float pos[3];

                OwnerSlotGetPosition(actor, mode, pos);
                FollowSetTargetVec((void*)(actor + 0x270), (Vec3*)pos);
            }
            if (pending == 0)
                ConditionUpdateBit((void*)(actor + 0x270), 3, 1);
        }
    }

    if (ConditionGetOwner((void*)(actor + 0x270)) != 0)
        return 1;
    return *(u32*)(actor + 0x220) != 0;
}

// Enter handler of behaviour state 0 (0x801A534C): clears the state index,
// wakes the actor and clears the pending fetch step.
int GeistA28A4State0Enter(int actor)
{
    *(u8*)(*(int*)(actor + 0x130) + 0x14) = 0;
    fn_800BBCA8(actor);
    *(int*)(actor + 0x288) = 0;
    return 1;
}

// ---- Fetch aim helpers ----------------------------------------------------

struct Actor;

void ActorAim(int* out, const Actor* actor, int mode);

extern "C" float fn_800E1020(float* v);
extern "C" void fn_800E1BD8(int a, int b, int c, int d, int e);

// Reply block of the 0x411 "aim at target" query. The message system keeps
// the query token at +0x4 and writes the target direction at +0x34.
struct GeistA28A4AimReply {
    int unk0;                        // 0x0
    int token;                       // 0x4
    int unk8[11];                    // 0x8
    int x;                           // 0x34
    int y;                           // 0x38
    int z;                           // 0x3c
};

// Number of components farther from zero than the epsilon; used as the
// "is this vector usable" test before normalising.
static inline int GeistA28A4VecNonZero(float x, float y, float z)
{
    return (fabsf(x) > 0.0f) + (fabsf(y) > 0.0f) + (fabsf(z) > 0.0f);
}

// Normalise in place, or collapse to the zero vector when every component
// lies within the epsilon band.
static inline void GeistA28A4VecNormalize(float* v)
{
    if (GeistA28A4VecNonZero(v[0], v[1], v[2])) {
        float d = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
        float inv = __frsqrte(d);
        float len = __fres(inv);
        (void)len;
        v[0] *= inv;
        v[1] *= inv;
        v[2] *= inv;
    } else {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 0.0f;
    }
}

// Fetch behaviour +0xfc callback (0x801A5390): samples the target direction
// twice through the 0x411 query and returns the normalised progress towards
// it, writing the filtered aim vector to dir.
// Same helper as ClampF in u_80161FF4.cpp (the bounds are loaded into the result register first).
static inline float ClampF(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

float GeistA28A4FetchAimProgress(int actor, float* dir)
{
    int* state = (int*)*(int*)(actor + 0x130);
    int probe[8];
    char* target;
    if (SendMsg(state[4], 0x400, probe) == 0 || (target = (char*)probe[0]) == 0)
        return 0.0f;

    GeistA28A4AimReply reply;
    reply.token = lbl_804D3090;
    SendMsg(*(int*)(actor + 0x38), 0x411, &reply);
    float px = (float)reply.x;
    float py = (float)reply.y;
    float pz = (float)reply.z;

    reply.token = lbl_804D3094;
    SendMsg(state[4], 0x411, &reply);
    float delta[3];
    delta[0] = (float)reply.x - px;
    delta[1] = (float)reply.y - py;
    delta[2] = (float)reply.z - pz;

    float len = fn_800E1020(delta);
    if (len > 1200.0f) {
        float t = ClampF((len - 1200.0f) / 1300.0f, 0.0f, 1.0f);

        if (*(int*)(actor + 0x288) != 0 && *(float*)(actor + 0x2a8) > 0.0f) {
            float scale = 59.0f * t + 1.0f;
            scale *= fn_800E1020((float*)(actor + 0x240)) / *(float*)(actor + 0x2a8);
            fn_800E1BD8(*(int*)(target + 0x58c), 3, 200, (int)scale, 0x28);
        }

        dir[0] = delta[0];
        dir[1] = delta[1];
        dir[2] = delta[2];
        dir[2] = 0.0f;
        fn_800E1098(dir, dir, 0.001f * (*(float*)(actor + 0x2ac) * *(float*)(actor + 0x138)));
        return 0.39999998f * t + 0.05f;
    }
    return 0.0f;
}

// Fetch "aim check" callback (0x801A5610): true when the actor's aim vector
// points at the object reported by the 0x400 query.
int GeistA28A4FetchAimCheck(int targetId, int actor)
{
    int query[8];
    memset(query, 0, 0x20);
    if (SendMsg(targetId, 0x400, query) == 0 || query[0] == 0)
        return 0;

    int aim[3];
    ActorAim(aim, (Actor*)actor, 1);
    float aimDir[3];
    aimDir[0] = (float)aim[0];
    aimDir[1] = (float)aim[1];
    aimDir[2] = (float)aim[2];
    GeistA28A4VecNormalize(aimDir);

    int* obj = (int*)query[0];
    float toTarget[3];
    toTarget[0] = (float)obj[9] - *(float*)(actor + 0x84);
    toTarget[1] = (float)obj[10] - *(float*)(actor + 0x88);
    toTarget[2] = (float)obj[11] - *(float*)(actor + 0x8c);
    GeistA28A4VecNormalize(toTarget);

    return aimDir[0] * toTarget[0] + aimDir[1] * toTarget[1] + aimDir[2] * toTarget[2]
           >= 0.0f;
}

// ---- Debug spline message handler -----------------------------------------

void SplineHermiteEval(float t, Vec3* a, Vec3* b, Vec3* c, Vec3* d, Vec3* out);
void Draw3DBeginLine(int mode, void* arg, float v);
void DrawLine(float* from, float* to, u8, u8, u8, u8, u8, u8, u8, u8);
void DrawDisableTexOffsets(void);
extern "C" void fn_8016D440(float* out, Vec3* v);
extern "C" void fn_8016D4EC(Vec3* v, float* s);

// Debug/interaction sub-message handler (0x801A5934), dispatched by the unit's
// 0xC14 message handler. 0x21C664 re-queries the fetch target and drops the
// approach flag; 0xF6C28C61 draws the current fetch spline as 32 segments.
int GeistA28A4SplineDebugMsg(int* p)
{
    int actor = p[0];
    GeistA28A4State* state = *(GeistA28A4State**)(actor + 0x130);

    switch (p[3]) {
    case 0x21C664: {
        u32 buf[8];

        memset(buf, 0, 0x20);
        if (SendMsg(p[2], 0x400, buf) != 0 && buf[0] != 0) {
            state->unk08 = 0.0f;
            state->unk15 |= 0x10;
            state->unk15 &= ~0x60;
        }
        return 1;
    }
    case 0xF6C28C61:
        {
            GeistA28A4AimReply reply;
            Vec3 pb;
            Vec3 pa;
            Vec3 delta;
            Vec3 dir;
            Vec3 back;
            float len;
            float t;
            Vec3 angles;

            reply.token = lbl_804D3090;
            SendMsg(*(int*)(actor + 0x38), 0x411, &reply);
            pa.x = (float)reply.x;
            pa.y = (float)reply.y;
            pa.z = (float)reply.z;

            reply.token = lbl_804D3094;
            SendMsg(state->unk10, 0x411, &reply);
            pb.x = (float)reply.x;
            pb.y = (float)reply.y;
            pb.z = (float)reply.z;

            delta.x = pa.x - pb.x;
            delta.y = pa.y - pb.y;
            delta.z = pa.z - pb.z;

            len = fn_800E1020(&delta.x);
            t = (len - 400.0f) / 800.0f;
            t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);

            dir.x = delta.x;
            dir.y = delta.y;
            dir.z = delta.z;
            back.x = -dir.x;
            back.y = -dir.y;
            back.z = -dir.z;

            fn_8016D440(&angles.x, &dir);
            angles.x += 70.0f * t + -80.0f;
            angles.x = ClampF(angles.x, -80.0f, 80.0f);
            fn_8016D4EC(&dir, &angles.x);

            fn_8016D440(&angles.x, &back);
            angles.x -= 8.0f * t + -10.0f;
            angles.x = ClampF(angles.x, -80.0f, 80.0f);
            fn_8016D4EC(&back, &angles.x);

            fn_800E1098(&dir.x, &dir.x, -1000.0f * t + 1200.0f);
            fn_800E1098(&back.x, &back.x, -300.0f * t + 400.0f);

            {
                int i;

                for (i = 0; i < 0x20; i++) {
                    Vec3 p0;
                    Vec3 p1;
                    float v = -5.0f * ((float)i / 32.0f) + 8.0f;

                    SplineHermiteEval(((float)i - 0.001f) / 32.0f,
                                      &pb, &dir, &pa, &back, &p0);
                    SplineHermiteEval((float)(i + 1) / 32.0f,
                                      &pb, &dir, &pa, &back, &p1);
                    Draw3DBeginLine(-3, 0, v);
                    DrawLine(&p0.x, &p1.x, 0x64, 0x14, 0x14, 0xFF, 0x64, 0x14, 0x14, 0xFF);
                    DrawDisableTexOffsets();
                    Draw3DBeginLine(-3, 0, 0.7f * v);
                    DrawLine(&p0.x, &p1.x, 0x14, 0x14, 0x14, 0xFF, 0x14, 0x14, 0x14, 0xFF);
                    DrawDisableTexOffsets();
                }
            }
            return 1;
        }
    }
    return 0;
}

// Dog-fetch state picker (0x801A5E00): returns the next sub-state of the
// dog-fetch behaviour from the current condition-owner distance.
u32 GeistA28A4DogFetchPickState(int actor)
{
    GeistA28A4State* state;
    int owner;
    float value;

    if (actor == 0 || (state = *(GeistA28A4State**)(actor + 0x130)) == 0)
        return 0;

    if (state->unk15 & 2) {
        state->unk15 &= ~2;
        return 5;
    }
    if (state->unk10 != -1)
        return 10;
    if (MemFlagIsSet((void*)(actor + 0x270), 5) != 0)
        return 1;
    if (MemFlagIsSet((void*)(actor + 0x270), 0) != 0)
        return state->unk14;

    {
        int mode = fn_800B26B8(actor);

        if (mode != 4 && (fn_800B1ED4(actor, mode) & 0x40) != 0)
            mode = 4;
        if (*(int*)(actor + 0x220) != 0 && mode == 4)
            return 1;
    }

    owner = ConditionGetOwner((void*)(actor + 0x270));
    switch (owner) {
    case 2: {
        value = OwnerValue((Owner*)actor, (void*)FollowGetTargetObj((void*)(actor + 0x270)));
        if (state->unk16 == 1) {
            if (state->unk14 == 9)
                return 0;
            if (value < (float)*(int*)(*(int*)(actor + 0xc4) + 0xcc))
                return 7;
            if (value < (float)*(int*)(*(int*)(actor + 0xc4) + 0xc8))
                return 9;
            return 8;
        }
        if (value < 750.0f)
            return 6;
        if (value < 1350.0f)
            return 5;
        if (value < 2300.0f)
            return 3;
        if (value < 4000.0f)
            return 2;
        return 0;
    }
    case 1: {
        float pos[3];

        FollowGetTargetPos((void*)(actor + 0x270), (Vec3*)pos);
        value = OwnerValue((Owner*)actor, (Vec3*)pos);
        if (value < 750.0f)
            return 6;
        if (value < 1350.0f)
            return 5;
        if (value < 2300.0f)
            return state->unk16 == 0 ? 3 : 4;
        if (value < 4000.0f)
            return 2;
        return 0;
    }
    case 0:
    default:
        return 0;
    }
}
