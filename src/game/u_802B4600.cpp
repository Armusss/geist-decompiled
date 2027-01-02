// u_802B4600.cpp: crab boss behaviour (0x802B4600-0x802B7120).
// A boss with a five-state machine (idle, charge, strafe, hurt ...) that kicks up sparks and
// debris particles from its legs and hurls rocks.  The state block (VAlloc'd, 0x1AD0 bytes)
// holds the current/next state, two particle pools (0x20 sparks, 0x40 debris with hazard
// handles) and the strafe/lean values.  The message handler answers the state-name query
// and registers the boss with the defer list.  Names are descriptive guesses; unmatched
// against retail so far.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
struct CrabActionEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

static CrabActionEntry sActions[9] = {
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

extern "C" {
void* memset(void* dst, int c, unsigned long n);
int rand(void);
}

// One particle of the spark/debris pools (0x44 bytes).
struct Particle {
    float life;             // 0x00
    float size;             // 0x04
    float x;                // 0x08
    float y;                // 0x0C
    float z;                // 0x10
    char pad14[0x44 - 0x14];
};

// Boss state block (VAlloc'd, 0x1AD0 bytes).
struct CrabBeh {
    int owner;              // 0x00
    int anim;               // 0x04
    int flag;               // 0x08
    int state;              // 0x0C
    int next;               // 0x10
    float f14;              // 0x14
    float f18;              // 0x18
    u32 flags;              // 0x1C
    int fx;                 // 0x20
    Particle sparks[0x20];  // 0x24
    int sparkIdx;           // 0x8A4
    float sparkTimer;       // 0x8A8
    Particle debris[0x40];  // 0x8AC
    int hazard[0x40];       // 0x19AC
    int debrisIdx;          // 0x1AAC
    float debrisTimer;      // 0x1AB0
    float hurtTimer;        // 0x1AB4
    float f1AB8;            // 0x1AB8
    float strafeGoal;       // 0x1ABC
    float strafe;           // 0x1AC0
    float lean;             // 0x1AC4
    float rage;             // 0x1AC8
    float hitDelay;         // 0x1ACC
};

struct Node {
    char pad00[0x10];
    float x;                // 0x10
    float y;                // 0x14
    float z;                // 0x18
};

struct ActorType {
    char pad00[0x30];
    int f30;                // 0x30
    char pad34[0x8C];
    float f_C0;             // 0xC0
};

struct Actor {
    char pad00[0x24];
    int x;                          // 0x24
    int y;                          // 0x28
    int z;                          // 0x2C
    char pad30[8];
    int id;                         // 0x38
    char pad3C[4];
    void* ptr40;                    // 0x40
    char pad44[0x84 - 0x44];
    float fx;                       // 0x84
    float fy;                       // 0x88
    float fz;                       // 0x8C
    char pad90[0xC4 - 0x90];
    ActorType* type;                // 0xC4
    char padC8[4];
    int model;                      // 0xCC
    int unkD0;                      // 0xD0
    int anim;                       // 0xD4
    char padD8[0xF0 - 0xD8];
    Node* node;                     // 0xF0
    char padF4[0x110 - 0xF4];
    void* f110;                     // 0x110
    char pad114[4];
    void* f118;                     // 0x118
    char pad11C[0x134 - 0x11C];
    CrabBeh* beh;                   // 0x134
    float dt;                       // 0x138
    char pad13C[0x240 - 0x13C];
    float vx;                       // 0x240
    float vy;                       // 0x244
    float vz;                       // 0x248
    float lean;                     // 0x24C
    char pad250[4];
    float spin;                     // 0x254
    char pad258[0x26C - 0x258];
    int i26C;                       // 0x26C
    char st[0x284 - 0x270];         // 0x270
    float steer;                    // 0x284
    int i288;                       // 0x288
    float f28C;                     // 0x28C
    char pad290[0x5F4 - 0x290];
    u32 i5F4;                       // 0x5F4
    char pad5F8[0x658 - 0x5F8];
    char zones[0x894 - 0x658];      // 0x658
    char animState[0x900 - 0x894];  // 0x894
    float f900;                     // 0x900
    float f904;                     // 0x904
};

// One entry of the state table (0x18 bytes).
typedef int (*StateFn)(Actor* a);
typedef int (*StateLeaveFn)(Actor* a, int next);
struct StateRec {
    u32 key;                // 0x00 animation key
    StateFn enter;          // 0x04
    StateLeaveFn leave;     // 0x08
    StateFn update;         // 0x0C
    StateLeaveFn onAnim;    // 0x10
    const char* name;       // 0x14
};

struct Msg {
    Actor* actor;           // 0x00
    u32 key;                // 0x04
    int unk08;              // 0x08
    int arg;                // 0x0C
};

// Hit message (0x407).
struct HitMsg {
    int unk00;              // 0x00
    int from;               // 0x08 (aliased below)
};

struct HitInfo {
    int unk00[2];
    int source;             // 0x08
    float force;            // 0x0C
    char pad10[0x14 - 0x10];
    u32 key;                // 0x14
    int pos[3];             // 0x18
    int dir[3];             // 0x24
    int back[3];            // 0x30
    char pad3C[0x4C - 0x3C];
    float unk4C;            // 0x4C
    float unk50;            // 0x50
    char pad54[0x5C - 0x54];
};

void ActorUpdateBoneBounds(void* p);

struct Box;
struct ZoneList;
void AnimApply(int anim, char* node, int a, int b);
void BoneGetMatrix(Mtx34* out, void* bone);
int HazardSplineZoneCreate(Actor* o, int id, float* pos, int key, float a, float b, float c, float d);
float ActorAngleToPos(void* actor, Vec3* pos);
void ActorAimOffset2D(void* actor, float* pos, float* yaw, float* pitch);
int ModelBoneHitBox(Box* a, Mtx34* ma, Box* b, Mtx34* mb);
void ZoneFlagSet(ZoneList* zones, int a, int b);
int ZoneWalkNodes(ZoneList* list, int (*cb)(u32, u32, float, int), int data);
void EulerNormalize(Vec3* in, Vec3* out);
void Vec3Set(Vec3* out, float x, float y, float z);
void MtxSetEuler(Mtx34* m, const Vec3* e);
void MtxGetEuler(Vec3* out, const Mtx34* m);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void ModelSetMatrix(int model, Mtx34* m, char* bone);
extern "C" {
int SendMsg(int to, int msg, void* data);
void fn_800CDD10(void);
void fn_8000F550(short* id, int n);
void fn_80162610(Actor* a, void* anim, u32 key);
String operator+(const String& a, const String& b);
void fn_8028C188(Buffer* b, char* data, int len);
void fn_8016EEF4(int handle);
void fn_80211470(float dt, void* arr, int stride, int n);
void fn_8009F44C(int* v, Actor* a, int* out);
void fn_8016E13C(void* st, int* v, int a);
void fn_801D55CC(u32 handle);
void fn_80210D80(void* arr, int stride, int n, int tex, int a, void* tabA, void* tabB);
void fn_800A025C(float* out, Mtx34* m, int axis);
void fn_8008F4F0(int anim, int a, float f);
void fn_80037EC0(int model, int a, int b, int c, int d, int e, int f);
void fn_8008E824(int anim, int a, float f);
void fn_800E1098(void* in, void* out, float f);
float fn_800E1020(void* v);
void fn_8016D4EC(float* a, float* b);
void fn_8016EDD8(int handle, int* pos);
void fn_800A0094(float* in, float* out);
void fn_80211638(float a, float b, float c, float d, Particle* p, float* pos, float* vel, int e, int f);
void fn_800C5E00(int a, int b, int c, int d, int e);
void fn_800E1C04(int a, int b, int c, int d, int e, int f, int g);
int fn_800BAB34(Actor* a, float* out);
float fn_800CC2D0(Actor* a, int b, int c, int d);
int fn_8016F120(int fx, int* pos);
void FxStart(int fx, int a, int b);
void fn_8016D864(void* out, void* in);
void fn_800E0CB8(int* in, int* out);
void fn_80090390(int anim, int a);
void fn_8008F4E8(int anim, int a);
void fn_8008F378(int anim);
void fn_8008F4EC(int anim, int a);
void fn_8008F230(int anim, int a, int b, float f);
void fn_80090974(int anim, int a, int b, float f, int c, void* fn, void* arg);
int fn_800A1BC8(int a, int b, u32 key, int c, int d);
int fn_8008E7D0(int a);
int fn_8008EA9C(int anim, int a);
int fn_8008E964(int anim);
void fn_800913EC(int anim, float* out, float dt);
void fn_800A0168(Mtx34* in, Mtx34* out);
void fn_800A0030(float* v, Mtx34* m, float* out);
void fn_8016D440(float* out, void* st);
void fn_8016D614(float* a, float* b, float* c);
void fn_80022E8C(Actor* a);
int fn_8016325C(void* anim);
}
void ActorPlayAnim(int id, u32 key, int arg);
void TextureLoad(short* id, int n);

int ConditionSetBit(void* cond, int bit, int set);
int ConditionUpdateBit(void* cond, int bit, int set);
int HasCondition(void* cond, int bit);
void* VAlloc(int size);
void VFree(void* p);
u32 AssetFind(u32 table, u32 key);
void ActorGetMatrix(Mtx34* out, const Actor* a);
int ModelAnimate(int model, char* name, int a);
void HazardDestroy(int handle);
void DeferAdd(int a, Vec3* pos, void (*fn)(void*), void* arg);
int FxFind(const char* name);
int Rand();
int ActorCount();
Actor* ActorGet(int i);
Actor* GetPlayer();

int CrabEnter0(Actor* a);
int CrabEnter1(Actor* a);
int CrabEnter2(Actor* a);
int CrabEnter3(Actor* a);
int CrabEnter4(Actor* a);
int CrabEnter5(Actor* a);
int CrabLeaveA(Actor* a, int next);
int CrabLeaveB(Actor* a, int next);
int CrabUpdateIdle(Actor* a);
int CrabUpdateStrafe(Actor* a);
int CrabUpdateHold(Actor* a);
int CrabAnimEventA(int key, void* p);
int CrabAnimEventB(int key, void* p);

// Behaviour states (0x803C43A8): animation key, enter, leave check, update, animation event, name.
static StateRec sStates[6] = {
    { 0x3333CFE5, CrabEnter0, CrabLeaveB, CrabUpdateIdle, (StateLeaveFn)CrabAnimEventB, "" },
    { 0x7CDFDBA8, CrabEnter1, CrabLeaveA, CrabUpdateStrafe, (StateLeaveFn)CrabAnimEventB, "" },
    { 0x0026787D, CrabEnter2, CrabLeaveA, CrabUpdateStrafe, (StateLeaveFn)CrabAnimEventB, "" },
    { 0x1F1BB10B, CrabEnter3, CrabLeaveA, CrabUpdateStrafe, (StateLeaveFn)CrabAnimEventB, "" },
    { 0x73B1E248, CrabEnter4, CrabLeaveA, CrabUpdateHold, (StateLeaveFn)CrabAnimEventA, "" },
    { 0x045D9554, CrabEnter5, CrabLeaveA, CrabUpdateHold, (StateLeaveFn)CrabAnimEventA, "" },
};

// Spark and debris particle parameter tables.
static float sSparkRange[5] = { 0.0f, 500.0f, 1500.0f, 1500.0f, 4000.0f };
static float sSparkParams[14] = { 500.0f, 5000.0f, 0.8f, 0.8f, 0.8f, 0.0f, 0.8f, 0.8f, 0.8f, 1.0f, 0.3f, 0.3f, 0.3f, 0.2f };
static float sDebrisRange[5] = { 0.0f, 4000.0f, 1000.0f, 1000.0f, 5000.0f };
static float sDebrisParams[14] = { 3500.0f, 2500.0f, 0.2f, 0.9f, 0.8f, 0.9f, 0.2f, 0.9f, 0.8f, 0.8f, 0.0f, 0.4f, 0.2f, 0.2f };
extern int lbl_804D3910;
extern int lbl_804D3914;
extern int lbl_804D3918;
extern int lbl_804D391C;
extern int lbl_804D395C;

int CrabMsg(int msg, int* data);
int CrabUpdate(void* owner);
void CrabFree(Actor* a);
void CrabInit(int owner, Actor* a);
void CrabRender(Actor* a);
int CrabHitCb(u32 unused, Actor* other, Actor* self);
void CrabSetAnim(Actor* a, int blend);
void CrabAnimate(Actor* a);

// A pseudo-random offset in [-range/2, range/2).
static inline float Scatter(float range) {
    int r = (int)__fabsf(range);

    return r != 0 ? (float)(Rand() % r - r / 2) : 0.0f;
}

static inline float ClampF(float v, float lo, float hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

// Drop the debris effects and the voice effect (message 0xC00 / 0x3000).
static inline void CrabClearEffects(CrabBeh* b) {
    int i;

    for (i = 0; i < 0x40; i++) {
        b->debris[i].life = 0.0f;
        b->debris[i].size = 0.0f;
        if (b->hazard[i] != -1) {
            HazardDestroy(b->hazard[i]);
            b->hazard[i] = -1;
        }
    }
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
}

static inline void CrabStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// 0x802B4600: message handler.
int CrabMsg(int msg, int* data) {
    Actor* a = (Actor*)data[0];

    switch (msg) {
    case 0x41E: {
        CrabBeh* b = a->beh;

        switch (data[1]) {
        case 0xAD8576FA: {
            Msg41E* m = (Msg41E*)data;

            CrabStateName(&m->result, sStates[b->state].name);
            return 0;
        }
        }
        return 0;
    }
    case 0x41D: {
        CrabBeh* b = a->beh;

        switch (data[1]) {
        case 0x20A5E84A:
            if (data[3] != 0) {
                b->flags |= 1;
            } else {
                b->flags &= ~1;
            }
            return 1;
        }
        return 0;
    }
    case 0xC14: {
        CrabBeh* b = a->beh;

        switch (data[3]) {
        case 0x90F4B327:
            if ((float)rand() / 32767.0f < 0.5f) {
                b->hurtTimer = 1500.0f;
            }
            return 1;
        }
        return 0;
    }
    case 6: {
        short ids[2];

        ids[0] = (short)lbl_804D3918;
        ids[1] = (short)lbl_804D391C;
        if (data[1] != 0) {
            TextureLoad(ids, 2);
        } else {
            fn_8000F550(ids, 2);
        }
        return 0;
    }
    case 0x3000:
        CrabClearEffects(a->beh);
        return 0;
    case 0xC00: {
        CrabBeh* b = a->beh;

        if (data[1] == 0) {
            CrabClearEffects(b);
        }
        return 0;
    }
    case 0:
        DeferAdd(1, (Vec3*)&a->fx, (void (*)(void*))CrabRender, a);
        return 1;
    }
    return 0;
}

// 0x802B4950: per-frame update.
int CrabUpdate(void* owner) {
    Actor* a = (Actor*)owner;
    CrabBeh* b = a->beh;
    int next = -1;
    int i;

    if (HasCondition(a->st, 4) != 0 && HasCondition(a->st, 9) == 0 && HasCondition(a->st, 10) == 0) {
        ConditionSetBit(a->st, 4, 0);
    } else if (HasCondition(a->st, 0xD) != 0) {
        CrabAnimate(a);
        next = b->state;
    }
    if (next < 0 || next == b->state) {
        next = sStates[b->state].update(a);
    }
    if (next >= 0 && next != b->state && sStates[b->state].leave(a, next) != 0) {
        sStates[next].enter(a);
    }
    fn_80211470(a->dt, b->sparks, 0x44, 0x20);
    ActorUpdateBoneBounds(a);
    for (i = 0; i < 0x20; i++) {
        if (b->sparks[i].life > 0.0f && b->sparks[i].size > 0.0f) {
            int v[3];

            v[0] = (int)b->sparks[i].x;
            v[1] = (int)b->sparks[i].y;
            v[2] = (int)b->sparks[i].z;
            v[0] -= a->x;
            v[1] -= a->y;
            v[2] -= a->z;
            fn_8009F44C(v, a, v);
            fn_8016E13C(a->pad90, v, 1);
        }
    }
    fn_80211470(a->dt, b->debris, 0x44, 0x40);
    for (i = 0; i < 0x40; i++) {
        if (b->debris[i].life > 0.0f && b->debris[i].size > 0.0f) {
            int v[3];

            v[0] = (int)b->debris[i].x;
            v[1] = (int)b->debris[i].y;
            v[2] = (int)b->debris[i].z;
            v[0] -= a->x;
            v[1] -= a->y;
            v[2] -= a->z;
            fn_8009F44C(v, a, v);
            fn_8016E13C(a->pad90, v, 1);
        }
        if (b->hazard[i] != -1 && b->debris[i].size <= 0.0f) {
            HazardDestroy(b->hazard[i]);
            b->hazard[i] = -1;
        }
    }
    return 1;
}

// 0x802B4C80: destroy callback.
void CrabFree(Actor* a) {
    VFree(a->beh);
    a->f110 = 0;
    a->beh = 0;
}

// 0x802B4CBC: init callback.
void CrabInit(int owner, Actor* a) {
    CrabBeh* b;

    if (a != 0) {
        b = (CrabBeh*)VAlloc(0x1AD0);
        if (b == 0) {
            a->beh = 0;
        } else {
            a->beh = b;
            a->f110 = (void*)CrabUpdate;
            a->f118 = (void*)fn_800CDD10;
            b->owner = owner;
            b->f14 = 0.0f;
            b->f18 = 0.0f;
            b->flags = 0;
            b->anim = -1;
            b->strafe = 0.0f;
            b->strafeGoal = 0.0f;
            b->fx = -1;
            b->state = 0;
            b->next = 0;
            b->flag = -1;
            b->hitDelay = -1.0f;
            if (a->i5F4 != 0) {
                fn_801D55CC(a->i5F4);
                a->i5F4 = 0;
            }
            ConditionSetBit(a->st, 0x2D, 1);
            ConditionSetBit(a->st, 0x1B, 1);
            ZoneFlagSet((ZoneList*)a->zones, 1, 0);
            lbl_804D3910 = FxFind("crab_roll2");
            lbl_804D3914 = FxFind("SCI_BOSSHIT");
            lbl_804D3918 = AssetFind(0xF2E2BEB8, 0x2E20AEE7);
            lbl_804D391C = AssetFind(0xF2E2BEB8, 0x6E2251B7);
            b->sparkIdx = -1;
            b->sparkTimer = 0.0f;
            memset(b->sparks, 0, 0x880);
            b->debrisIdx = -1;
            b->debrisTimer = 150.0f;
            memset(b->debris, 0, 0x1100);
            memset(b->hazard, -1, 0x100);
        }
    }
}

// 0x802B4E64: draw callback for the particle pools.
void CrabRender(Actor* a) {
    CrabBeh* b = a->beh;

    fn_80210D80(b->sparks, 0x44, 0x20, lbl_804D3918, 0, sSparkRange, sSparkParams);
    fn_80210D80(b->debris, 0x44, 0x40, lbl_804D391C, 0, sDebrisRange, sDebrisParams);
}

// 0x802B4EDC: animation-event callback for the charge states.
int CrabAnimEventA(int key, void* p) {
    Actor* a = (Actor*)p;
    CrabBeh* b = a->beh;

    switch (key) {
    case 0x1B83833F:
        if (b->state == 5) {
            ConditionSetBit(a->st, 0x30, 0);
        }
        sStates[b->state].leave(a, b->next);
        sStates[b->next].enter(a);
        fn_80162610(a, a->animState, key);
        break;
    }
    return 1;
}

// 0x802B4FAC: animation-event callback for the other states.
int CrabAnimEventB(int key, void* p) {
    Actor* a = (Actor*)p;
    CrabBeh* b = a->beh;

    switch (key) {
    case 0x1B83833F:
        fn_80162610(a, a->animState, 0x1B83833F);
        sStates[b->state].leave(a, b->next);
        sStates[b->next].enter(a);
        break;
    }
    return 1;
}

// 0x802B5050: leave a state, keep running.
int CrabLeaveA(Actor* a, int next) {
    a->beh->next = next;
    return 0;
}

// 0x802B5060: leave a state, allow the switch.
int CrabLeaveB(Actor* a, int next) {
    a->beh->next = next;
    return 1;
}

// Ease the strafe amount toward its goal and blend the two strafe animations.
static inline float MinF(float a, float b) {
    return a < b ? a : b;
}

static inline float MaxF(float a, float b) {
    return a > b ? a : b;
}

static inline void CrabStrafeBlend(Actor* a) {
    CrabBeh* b = a->beh;

    if (b->state == 2) {
        if (b->strafeGoal > b->strafe) {
            b->strafe = 100.0f * (0.001f * a->dt) + b->strafe;
            b->strafe = MinF(b->strafe, b->strafeGoal);
        } else if (b->strafeGoal < b->strafe) {
            b->strafe = -(100.0f * (0.001f * a->dt) - b->strafe);
            b->strafe = MaxF(b->strafe, b->strafeGoal);
        }
        {
            float k = ClampF(b->strafe / 40.0f + b->lean / 20.0f, -1.0f, 1.0f);

            fn_8008F4F0(a->anim, 1, k < 0.0f ? 0.0f : (k > 1.0f ? 1.0f : k));
            float n = -k;
            fn_8008F4F0(a->anim, 2, n < 0.0f ? 0.0f : (n > 1.0f ? 1.0f : n));
        }
    }
}

// right . (b x a): negative when the crab turned the other way during this frame.
static inline float CrabTriple(const float* b, const float* a, const float* right) {
    float x = b[1] * a[2] - b[2] * a[1];
    float y = b[2] * a[0] - b[0] * a[2];
    float z = b[0] * a[1] - b[1] * a[0];

    return right[0] * x + right[1] * y + right[2] * z;
}

// 0x802B5070: update of the strafing state (movement, sparks, debris, rocks).
int CrabUpdateStrafe(Actor* a) {
    CrabBeh* b = a->beh;
    Mtx34 mtx;
    float axisB[3];
    float axisA[3];
    float delta[3];
    float dirA[3];
    float dirB[3];
    float right[3];
    int flip = 0;
    int i;

    BoneGetMatrix(&mtx, a->node);
    fn_800A025C(axisA, &mtx, 1);
    CrabAnimate(a);
    CrabStrafeBlend(a);
    BoneGetMatrix(&mtx, a->node);
    fn_800A025C(axisB, &mtx, 1);
    if (b->rage < 1.0f) {
        if ((b->flags & 1) == 0) {
            b->rage += a->dt / 3500.0f;
        }
        if (b->rage >= 1.0f) {
            b->rage = 1.0f;
            ConditionUpdateBit(a->st, 10, 0);
        }
        fn_80037EC0(a->model, lbl_804D395C, 1, 0xFF, 0xFF, (int)(255.0f * b->rage), 0xFF);
    }
    if (a->f28C > 0.0f) {
        float k = 1.2000000476837158f * (a->f28C / 7539.82275390625f);

        if (b->rage < 1.0f) {
            k = k * (-0.7999999523162842f * b->rage + 2.0f);
        }
        fn_8008E824(a->anim, 0, k);
        fn_8008E824(a->anim, 1, k);
        fn_8008E824(a->anim, 2, k);
    }
    fn_800E1098(dirA, axisA, 1200.0f);
    fn_800E1098(dirB, axisB, 1200.0f);
    fn_800A025C(right, &mtx, 0);
    if (CrabTriple(axisB, axisA, right) < 0.0f) {
        flip = 1;
    }
    delta[0] = dirB[0] - dirA[0];
    delta[1] = dirB[1] - dirA[1];
    delta[2] = dirB[2] - dirA[2];
    {
        float len = fn_800E1020(delta);
        float speed = len / (0.0010000000474974513f * a->dt) / 1.2000000476837158f;

        if (b->rage < 1.0f) {
            speed *= 1.2000000476837158f * b->rage;
        }
        fn_8016D4EC(&a->vx, &a->lean);
        if (flip) {
            a->vx = -a->vx;
            a->vy = -a->vy;
            a->vz = -a->vz;
        }
        if (b->strafe != 0.0f) {
            float side[3];

            fn_800A025C(side, &mtx, 0);
            fn_800E1098(side, side, 0.0010000000474974513f * -b->strafe * a->dt);
            a->vx += side[0];
            a->vy += side[1];
            a->vz += side[2];
        }
        fn_800E1098(&a->vx, &a->vx, speed);
    }
    if (b->fx != -1) {
        fn_8016EDD8(b->fx, &a->x);
    }
    if (b->hitDelay > 0.0f) {
        b->hitDelay -= a->dt;
    }
    if (b->hitDelay <= 0.0f) {
        ZoneWalkNodes((ZoneList*)a->zones, (int (*)(u32, u32, float, int))CrabHitCb, (int)a);
    }
    if (b->state == 2 && HasCondition(a->st, 0x24) == 0 && HasCondition(a->st, 0x25) == 0) {
        b->next = 3;
    }
    if (b->state == 2) {
        b->sparkTimer -= a->dt;
        if (b->sparkTimer <= 0.0f) {

            b->sparkIdx++;
            if (b->sparkIdx >= 0x20) {
                b->sparkIdx = 0;
            }
            float seed = 4095.0f * ((float)rand() / 32767.0f);
            float pos[3];
            float vel[3];
            float x = Scatter(50.0f);
            float y = Scatter(50.0f);
            float z = 0.0f + Scatter(0.0f);

            pos[0] = x;
            pos[1] = y;
            pos[2] = z;
            fn_800A0094(pos, pos);
            pos[0] += a->fx;
            pos[1] += a->fy;
            pos[2] += a->fz;
            x = Scatter(100.0f);
            y = Scatter(100.0f);
            z = -50.0f + Scatter(100.0f);
            vel[0] = x;
            vel[1] = y;
            vel[2] = z;
            fn_800A0094(vel, vel);
            vel[0] *= 0.0010000000474974513f;
            vel[1] *= 0.0010000000474974513f;
            vel[2] *= 0.0010000000474974513f;
            fn_80211638(0.0f, 6000.0f, seed, 0.0f, &b->sparks[b->sparkIdx], pos, vel, 0, 0);
            b->sparkTimer = 400.0f;
        }
        if ((a->f904 < 0.5f * (float)a->type->f30 && a->i288 == 3) || 0.0f < b->hurtTimer) {
            if (0.0f < b->hurtTimer) {
                b->hurtTimer -= a->dt;
            }
            b->debrisTimer -= a->dt;
            if (b->debrisTimer <= 0.0f) {

                b->debrisIdx++;
                if (b->debrisIdx >= 0x40) {
                    b->debrisIdx = 0;
                }
                float seed = 4095.0f * ((float)rand() / 32767.0f);
                float pos[3];
                float vel[3];
                float x = Scatter(50.0f);
                float y = Scatter(50.0f);
                float z = 0.0f + Scatter(0.0f);

                pos[0] = x;
                pos[1] = y;
                pos[2] = z;
                fn_800A0094(pos, pos);
                pos[0] += a->fx;
                pos[1] += a->fy;
                pos[2] += a->fz + -600.0f;
                x = Scatter(100.0f);
                y = Scatter(100.0f);
                z = -50.0f + Scatter(100.0f);
                vel[0] = x;
                vel[1] = y;
                vel[2] = z;
                fn_800A0094(vel, vel);
                vel[0] *= 0.0010000000474974513f;
                vel[1] *= 0.0010000000474974513f;
                vel[2] *= 0.0010000000474974513f;
                fn_80211638(0.0f, 6000.0f, seed, 0.0f, &b->debris[b->debrisIdx], pos, vel, 0, 0);
                b->hazard[b->debrisIdx] = HazardSplineZoneCreate(a, a->id, pos, 0x20EE36, 1500.0f, 1500.0f, 150.0f, 150.0f);
                b->debrisTimer = 150.0f;
            }
        }
        for (i = 0; i < ActorCount(); i++) {
            Actor* p = ActorGet(i);
            float to[3];
            float d;
            float k;

            to[0] = *(float*)((char*)p + 0x67C) - a->fx;
            to[1] = *(float*)((char*)p + 0x680) - a->fy;
            to[2] = *(float*)((char*)p + 0x684) - a->fz;
            d = fn_800E1020(to);
            k = ClampF(1.0f - (d - 2000.0f) / 5000.0f, 0.0f, 1.0f);
            if (k > 0.0f) {
                int strength = (int)(190.0f * k + 10.0f);

                switch (a->i288) {
                case 1:
                    strength = (int)((float)strength * 0.8999999761581421f);
                    break;
                case 2:
                    break;
                case 3:
                    strength = (int)((float)strength * 1.5f);
                    break;
                }
                fn_800C5E00(*(int*)((char*)p + 0x248), 1, 100, strength, 0);
                fn_800E1C04(*(int*)((char*)p + 0x58C), 3, 300, (int)(4.0f * k + 1.0f), (int)(4.0f * k + 1.0f),
                            (int)(-70.0f * k + 100.0f), (int)(-70.0f * k + 100.0f));
            }
        }
        GetPlayer();
        {
            float player[3];
            float side = 0.0f;
            float dist = 0.0f;
            Actor* pl;

            if (fn_800BAB34(a, player) != 0) {
                side = ActorAngleToPos(a, (Vec3*)player);
                player[0] -= a->fx;
                player[1] -= a->fy;
                player[2] -= a->fz;
                player[2] = 0.0f;
                dist = fn_800E1020(player);
            }
            pl = GetPlayer();
            if (pl == 0) {
                b->strafeGoal = 0.0f;
            } else {
                float pp[3];
                float off;
                float dummy[2];

                pp[0] = (float)pl->x;
                pp[1] = (float)pl->y;
                pp[2] = (float)pl->z;
                ActorAimOffset2D(a, pp, &off, dummy);
                if (__fabsf(off) < 60.0f) {
                    float sa = (off < 0.0f) ? -1.0f : 1.0f;
                    float sb = (side < 0.0f) ? -1.0f : 1.0f;
                    float m;

                    if (sa == sb) {
                        m = ClampF(1.0f - dist / 500.0f, 0.0f, 1.0f);
                    } else {
                        m = 1.0f;
                    }
                    b->strafeGoal = m * 40.0f * -((off < 0.0f) ? -1.0f : 1.0f);
                } else {
                    b->strafeGoal = 0.0f;
                }
            }
        }
    }
    return b->state;
}

// 0x802B60EC: update that only advances the animation.
int CrabUpdateHold(Actor* a) {
    CrabBeh* b;

    if (a == 0) {
        return 0;
    }
    b = a->beh;
    CrabAnimate(a);
    return b->state;
}

// 0x802B612C: update of the idle state.
int CrabUpdateIdle(Actor* a) {
    CrabBeh* b = a->beh;

    CrabAnimate(a);
    if (fn_8016325C(a->animState) == 4 || fn_8016325C(a->animState) == 5) {
        return 4;
    }
    if (HasCondition(a->st, 0x30) != 0) {
        return 5;
    }
    if (HasCondition(a->st, 0x24) != 0 || HasCondition(a->st, 0x25) != 0) {
        return 1;
    }
    return b->state;
}

// 0x802B61DC: enter state 5.
int CrabEnter5(Actor* a) {
    CrabBeh* b = a->beh;

    b->state = 5;
    b->next = 0;
    b->flag = 0;
    ConditionSetBit(a->st, 0xE, 1);
    CrabSetAnim(a, 0x18);
    return 1;
}

// 0x802B623C: enter state 4.
int CrabEnter4(Actor* a) {
    CrabBeh* b = a->beh;

    b->state = 4;
    b->next = 0;
    b->flag = 0;
    ConditionSetBit(a->st, 0xE, 1);
    CrabSetAnim(a, 0x18);
    return 1;
}

// 0x802B629C: enter state 3.
int CrabEnter3(Actor* a) {
    CrabBeh* b = a->beh;

    b->state = 3;
    b->next = 0;
    ConditionSetBit(a->st, 0xE, 1);
    CrabSetAnim(a, 0x18);
    return 1;
}

// 0x802B62F8: enter state 2 (strafing).
int CrabEnter2(Actor* a) {
    CrabBeh* b = a->beh;

    if (b->state != 2) {
        b->strafeGoal = 0.0f;
        b->strafe = 0.0f;
        b->f1AB8 = 2000.0f * ((float)rand() / 32767.0f) + 1000.0f;
        b->rage = 0.0f;
        ConditionUpdateBit(a->st, 10, 1);
    }
    b->state = 2;
    b->next = 2;
    ConditionSetBit(a->st, 0xE, 1);
    CrabSetAnim(a, 0);
    return 1;
}

// 0x802B63C0: enter state 1.
int CrabEnter1(Actor* a) {
    CrabBeh* b = a->beh;

    b->state = 1;
    b->next = 2;
    a->i288 = 3;
    a->i26C = 3;
    if (HasCondition(a->st, 0x24) != 0) {
        b->flag = 0;
    } else {
        b->flag = 1;
    }
    ConditionSetBit(a->st, 0xE, 1);
    CrabSetAnim(a, 0x18);
    if (b->fx == -1) {
        b->fx = fn_8016F120(lbl_804D3910, &a->x);
    }
    return 1;
}

// 0x802B6474: enter state 0.
int CrabEnter0(Actor* a) {
    CrabBeh* b = a->beh;

    b->next = 0;
    b->state = 0;
    b->flag = 0;
    a->i288 = 0;
    a->i26C = 0;
    CrabSetAnim(a, 8);
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
    return 1;
}

static inline void CrabSetFloatPos(Actor* a, const Node* n) {
    a->fx = n->x;
    a->fy = n->y;
    a->fz = n->z;
}

static inline void CrabSetPos(Actor* a, const Node* n) {
    a->x = (int)n->x;
    a->y = (int)n->y;
    a->z = (int)n->z;
}

static inline void CrabClearNode(Node* n) {
    n->x = 0.0f;
    n->y = 0.0f;
    n->z = 0.0f;
}

// Velocity from a frame's root movement; retail repeats this block in two branches of CrabAnimate.
static inline void CrabSetVelocity(Actor* a, const float* root) {
    if (a->dt > 0.0f) {
        float inv;

        a->vx = root[0];
        a->vy = root[1];
        a->vz = root[2];
        a->vz = 0.0f;
        inv = 1000.0f / a->dt;
        a->vx *= inv;
        a->vy *= inv;
        a->vz *= inv;
    } else {
        a->vx = 0.0f;
        a->vy = 0.0f;
        a->vz = 0.0f;
    }
}

// 0x802B64D8: advance the animation and apply root motion.
void CrabAnimate(Actor* a) {
    CrabBeh* b = a->beh;
    float root[3];
    Mtx34 rot;

    if (HasCondition(a->st, 0x1C) != 0 || fn_8008EA9C(a->anim, 0) == 0 || fn_8008EA9C(a->anim, 0) == 2) {
        if (HasCondition(a->st, 0xD) == 0) {
            sStates[b->state].enter(a);
        }
        if (HasCondition(a->st, 0x1C) != 0 && HasCondition(a->st, 0xD) != 0 && fn_8008E964(a->anim) != 0) {
            ActorPlayAnim(a->id, 0xB2CB0AA4, a->id);
            ConditionSetBit(a->st, 0x1C, 0);
            ConditionSetBit(a->st, 0x1D, 1);
        }
        if (fn_8008E964(a->anim) == 0) {
            return;
        }
    }
    fn_800913EC(a->anim, root, a->dt);
    {
        int pose = ModelAnimate(a->model, (char*)a->node, 1);

        AnimApply(a->anim, (char*)a->node, pose, a->unkD0);
    }
    if (HasCondition(a->st, 0xC) != 0) {
        if (fn_8008EA9C(a->anim, 0) != 0 && HasCondition(a->st, 0xC) != 0) {
            BoneGetMatrix(&rot, a->node);
            MtxGetEuler((Vec3*)&a->lean, &rot);
            PlacementToMatrix((Mtx34*)a, (const PlaceF*)&rot);
            CrabSetFloatPos(a, a->node);
            CrabSetPos(a, a->node);
        }
        ModelSetMatrix(a->model, 0, (char*)a->node);
    } else if (HasCondition(a->st, 0xD) != 0) {
        float h = fn_800CC2D0(a, 0, 0, 0);

        if (h != -999999.0f) {
            a->fz = h + a->node->z;
            a->node->z = 0.0f;
        }
        {
            Mtx34 mtx;

            ActorGetMatrix(&mtx, a);
            fn_800A0168(&mtx, &mtx);
            fn_800A0030(root, &mtx, root);
        }
        CrabSetVelocity(a, root);
        MtxSetEuler(&rot, (Vec3*)&a->lean);
        rot.m[2][1] = (float)a->x;
        rot.m[2][2] = (float)a->y;
        rot.m[2][3] = (float)a->z;
        PlacementToMatrix((Mtx34*)a, (const PlaceF*)&rot);
        CrabClearNode(a->node);
        ModelSetMatrix(a->model, &rot, (char*)a->node);
    } else {
        float h = fn_800CC2D0(a, 0, 0, 0);
        float rate;

        if (h != -999999.0f) {
            a->fz = h + a->node->z;
        }
        a->z = (int)a->fz;
        CrabClearNode(a->node);
        rate = 3.0f * a->type->f_C0;
        if (b->state == 2) {
            if (a->steer > 1.1920928955078125e-07f) {
                a->spin += MinF(0.0010000000474974513f * (rate * a->dt), a->steer);
            } else if (a->steer < -1.1920928955078125e-07f) {
                a->spin += MaxF(-(0.0010000000474974513f * (rate * a->dt)), a->steer);
            }
        }
        if (HasCondition(a->st, 0) != 0) {
            Mtx34 mtx;

            ActorGetMatrix(&mtx, a);
            fn_800A0168(&mtx, &mtx);
            fn_800A0030(root, &mtx, root);
            CrabSetVelocity(a, root);
        }
        {
            float euler[3];
            float lean[3];

            EulerNormalize((Vec3*)&a->lean, (Vec3*)&a->lean);
            Vec3Set((Vec3*)euler, a->spin, 0.0f, 0.0f);
            EulerNormalize((Vec3*)euler, (Vec3*)euler);
            fn_8016D440(lean, a->st);
            fn_8016D614(lean, lean, &a->lean);
            EulerNormalize((Vec3*)lean, (Vec3*)lean);
            if (b->lean != lean[2]) {
                float step;
                float d = lean[2] - b->lean;
                float from = __fabsf(b->lean);
                float to = __fabsf(lean[2]);

                if (from > to) {
                    step = 0.0010000000474974513f * (80.0f * a->dt);
                } else {
                    step = 0.0010000000474974513f * (60.0f * a->dt);
                }
                step = MinF(step, __fabsf(d));
                step *= (d < 0.0f) ? -1.0f : 1.0f;
                b->lean += step;
            }
            MtxSetEuler(&rot, (Vec3*)euler);
        }
        rot.m[2][1] = (float)a->x;
        rot.m[2][2] = (float)a->y;
        rot.m[2][3] = (float)a->z;
        PlacementToMatrix((Mtx34*)a, (const PlaceF*)&rot);
        ModelSetMatrix(a->model, &rot, (char*)a->node);
    }
}

// 0x802B6B7C: start the current state's animation with the given blend flags.
void CrabSetAnim(Actor* a, int flags) {
    CrabBeh* b = a->beh;
    float speed;
    int anim;

    if (HasCondition(a->st, 0xC) != 0) {
        ConditionSetBit(a->st, 0xC, 0);
        ConditionSetBit(a->st, 0xE, 1);
        fn_8008F4E8(a->anim, 0);
        fn_8008F378(a->anim);
        fn_8008F4EC(a->anim, 0);
    }
    speed = 1.0f;
    if ((b->state == 2 || b->state == 3) && a->f28C > 0.0f) {
        speed = a->f28C / 7539.82275390625f;
    }
    anim = fn_800A1BC8(*(int*)((char*)a->type + 0x14), *(int*)((char*)a->type + 0x1C), sStates[b->state].key,
                       b->flag, 0);
    if (fn_8008E7D0(anim) != 0) {
        ConditionSetBit(a->st, 0x1C, 0);
        ConditionSetBit(a->st, 0x1D, 1);
    }
    ConditionSetBit(a->st, 0, (flags >> 3) & 1);
    if (HasCondition(a->st, 0xE) != 0) {
        fn_8008F230(a->anim, 0, 0, 0.0f);
        ConditionSetBit(a->st, 0xE, 0);
    } else {
        fn_8008F230(a->anim, 0, 1, 150.0f);
    }
    b->anim = anim;
    fn_80090974(a->anim, 0, anim, speed, flags, (void*)sStates[b->state].onAnim, a);
    if (b->state == 2) {
        int a1 = fn_800A1BC8(*(int*)((char*)a->type + 0x14), *(int*)((char*)a->type + 0x1C), sStates[b->state].key, 2, 0);
        int a2;

        fn_80090974(a->anim, 1, a1, speed, flags, 0, 0);
        a2 = fn_800A1BC8(*(int*)((char*)a->type + 0x14), *(int*)((char*)a->type + 0x1C), sStates[b->state].key,
                         3, 0);
        fn_80090974(a->anim, 2, a2, speed, flags, 0, 0);
        CrabStrafeBlend(a);
    } else {
        fn_80090390(a->anim, 1);
        fn_80090390(a->anim, 2);
    }
}

// 0x802B6F38: zone-walk callback; knocks back actors touched by the boss's legs.
int CrabHitCb(u32 unused, Actor* other, Actor* self) {
    int kind;

    if (other == 0 || self == 0) {
        return 0;
    }
    kind = (u32)other->id >> 24;
    if (kind != 2 && kind != 1) {
        return 1;
    }
    {
        if (kind == 1 && (*(int**)((char*)other + 0x88) == 0 || **(int**)((char*)other + 0x88) != (int)0xDCC384C1)) {
            return 1;
        } else {
            CrabBeh* b = self->beh;
            char boxA[24];
            char boxB[24];
            Mtx34 mA;
            Mtx34 mB;

            fn_8016D864(boxA, self->ptr40);
            fn_8016D864(boxB, other->ptr40);
            ActorGetMatrix(&mA, self);
            ActorGetMatrix(&mB, other);
            if (ModelBoneHitBox((Box*)boxA, &mA, (Box*)boxB, &mB) != 0) {
                HitInfo hit;

                memset(&hit, 0, 0x5C);
                hit.source = self->id;
                hit.key = 0x1BA3EE4A;
                hit.unk4C = 10.0f;
                hit.unk50 = 1.5f;
                if (self->i26C == 3) {
                    hit.force = 2000.0f;
                } else {
                    hit.force = 1400.0f;
                }
                hit.pos[0] = self->x;
                hit.pos[1] = self->y;
                hit.pos[2] = self->z;
                hit.dir[0] = hit.pos[0] - other->x;
                hit.dir[1] = hit.pos[1] - other->y;
                hit.dir[2] = hit.pos[2] - other->z;
                fn_800E0CB8(hit.dir, hit.dir);
                hit.back[0] = -hit.dir[0];
                hit.back[1] = -hit.dir[1];
                hit.back[2] = -hit.dir[2];
                SendMsg(other->id, 0x407, &hit);
                kind = (u32)other->id >> 24;
                if (kind == 2) {
                    FxStart(lbl_804D3914, 0, 0);
                    b->hitDelay = 2000.0f;
                }
            }
            return 1;
        }
    }
    return 1;
}
