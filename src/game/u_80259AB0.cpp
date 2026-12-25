// u_80259AB0.cpp: the "hyd_rico" character AI (0x80259AB0-0x8025ECF8): a state machine whose states are
// enter / update callbacks taking the actor, plus the actor's message handler and init/destroy.
// Only the smaller state callbacks are drafted so far; every larger function is declared with a TODO.
// Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned char u8;

// Reply written by SendMsg 0xC14 (state change notification).
struct StateMsg {
    int unk0;
    int flag;     // +4
    int target;   // +8
    u32 hash;     // +0xC
};

// AI data block, allocated by RicoInit (0xAC bytes), at actor + 0x130.
struct RicoData {
    int state;         // 0x00
    float unk04;       // 0x04
    float unk08;       // 0x08
    float unk0C;       // 0x0C
    float unk10;       // 0x10
    float unk14;       // 0x14
    float unk18;       // 0x18
    float unk1C;       // 0x1C
    float unk20;       // 0x20
    int unk24;         // 0x24
    int unk28;         // 0x28
    int unk2C;         // 0x2C
    int unk30;         // 0x30
    int unk34;         // 0x34
    int unk38;         // 0x38
    int unk3C;         // 0x3C
    int unk40;         // 0x40
    int unk44;         // 0x44
    int unk48;         // 0x48
    int unk4C;         // 0x4C
    int unk50;         // 0x50
    int unk54;         // 0x54
    int unk58;         // 0x58
    int unk5C;         // 0x5C
    int unk60;         // 0x60
    float unk64;       // 0x64
    float unk68;       // 0x68
    float unk6C;       // 0x6C
    float unk70;       // 0x70
    float unk74;       // 0x74
    float unk78;       // 0x78
    float unk7C;       // 0x7C
    int unk80;         // 0x80
    float unk84;       // 0x84
    float unk88;       // 0x88
    float unk8C;       // 0x8C
    float unk90;       // 0x90
    float unk94;       // 0x94
    float unk98;       // 0x98
    u32 flags;         // 0x9C
    float unkA0;       // 0xA0
    float unkA4;       // 0xA4
    float unkA8;       // 0xA8
};

typedef void (*ActorFn)();

// Character definition block (actor + 0xC4); only the field used here.
struct RicoInfo {
    u8 pad00[0x30];  // 0x00
    int unk30;       // 0x30
    u8 pad34[0xE4 - 0x34];  // 0x34
    float unkE4[3];  // 0xE4: per difficulty (indexed by actor + 0x288)
    float unkF0;     // 0xF0
    float unkF4[3];  // 0xF4: per difficulty
    u8 pad100[0x124 - 0x100];  // 0x100
    int unk124;      // 0x124
};

// Any actor (only the integer world position and the id).
struct Actor {
    u8 pad00[0x24];  // 0x00
    int x;           // 0x24
    int y;           // 0x28
    int z;           // 0x2C
    u8 pad30[0x38 - 0x30];  // 0x30
    int id;          // 0x38
};

// Reply of SendMsg 0x400 (target info).
struct TargetReply {
    void* p;         // 0x00
    int unk04;       // 0x04
    int unk08;       // 0x08
    int unk0C;       // 0x0C
    int unk10;       // 0x10
    int unk14;       // 0x14
    u32 flags;       // 0x18
    int unk1C;       // 0x1C
};

// The actor (only the fields this file touches).
struct Rico {
    u8 pad00[0x24];            // 0x00
    int x;                     // 0x24
    int y;                     // 0x28
    int z;                     // 0x2C
    u8 pad30[0x38 - 0x30];     // 0x30
    int id;                    // 0x38
    u8 pad3C[0x84 - 0x3C];     // 0x3C
    float pos[3];              // 0x84
    u8 pad90[0xC4 - 0x90];     // 0x90
    RicoInfo* info;            // 0xC4
    u8 padC8[0xCC - 0xC8];     // 0xC8
    int unkCC;                 // 0xCC
    int unkD0;                 // 0xD0: model animation handle
    int unkD4;                 // 0xD4
    u8 padD8[0xF0 - 0xD8];     // 0xD8
    int unkF0;                 // 0xF0
    u8 padF4[0xFC - 0xF4];     // 0xF4
    ActorFn unkFC;             // 0xFC
    u8 pad100[0x104 - 0x100];  // 0x100
    ActorFn update;            // 0x104
    u8 pad108[0x10C - 0x108];  // 0x108
    ActorFn msgHandler;        // 0x10C
    u8 pad110[0x130 - 0x110];  // 0x110
    RicoData* data;            // 0x130
    u8 pad134[0x138 - 0x134];  // 0x134
    float dt;                  // 0x138
    float unk13C;              // 0x13C
    u8 pad140[0x214 - 0x140];  // 0x140
    int unk214;                // 0x214: bone of the last hit
    u8 pad218[0x24C - 0x218];  // 0x218
    Vec3 euler;                // 0x24C
    float unk258;              // 0x258
    u8 pad25C[0x268 - 0x25C];  // 0x25C
    int unk268;                // 0x268
    int unk26C;                // 0x26C
    u8 cond[0x288 - 0x270];    // 0x270 condition bits
    int unk288;                // 0x288
    u8 pad28C[0x2B0 - 0x28C];  // 0x28C
    float aimAngle;            // 0x2B0
    u8 pad2B4[0x2C4 - 0x2B4];  // 0x2B4
    int unk2C4;                // 0x2C4
    u8 pad2C8[0x5FC - 0x2C8];  // 0x2C8
    ActorFn unk5FC;            // 0x5FC
    ActorFn unk600;            // 0x600
    ActorFn unk604;            // 0x604
    u8 pad608[0x894 - 0x608];  // 0x608
    u8 beh[0x8F8 - 0x894];     // 0x894
    int unk8F8;                // 0x8F8
    u8 pad8FC[0x904 - 0x8FC];  // 0x8FC
    float unk904;              // 0x904
};

int HasCondition(void* cond, int bit);                          // 0x800A7AC4
void ConditionSetBit(void* cond, int bit, int on);              // 0x800A7A54
void ConditionUpdateBit(void* cond, int bit, int on);           // 0x800A7B08
void* VAlloc(int size);                                         // 0x8009DA68
void VFree(void* p);                                            // 0x8009DA3C

Actor* GetPlayer();                                           // 0x80049948
float ActorAngleToPos(void* actor, Vec3* pos);                 // 0x800AA9FC
void EulerNormalize(Vec3* out, Vec3* in);                      // 0x8016D55C
double __fabs(double);
extern "C" int SendMsg(int to, int msg, void* data);   // 0x800265D4
extern int lbl_804D54E0;
extern float lbl_804D3674;
extern float lbl_804D36C4;   // 0.035
extern int lbl_804D3688;     // 3
extern float lbl_804D3670;   // 500
extern float lbl_804D3644;   // 66
extern float lbl_804D3648;   // 6.6
extern float lbl_804D365C;   // 5
extern float lbl_804D36AC;   // 8000
extern float lbl_804D36B0;   // 18000
extern float lbl_804D36B4;   // 5000
extern float lbl_804D36B8;   // 12000
extern "C" int rand(void);   // 0x802F2CFC
void FollowSetTargetObj(void* cond, void* target);              // 0x800A78A0
int MemFlagIsSet(void* cond, int bit);                          // 0x800A7B78
extern float lbl_804D364C;   // 6000
extern float lbl_804D3654;   // 500
extern "C" void fn_800B261C(void* actor, int kind, Actor** out);
extern "C" int fn_800BBCA8(void* actor);
extern "C" int fn_800B26B8(void* a);
extern "C" void fn_800B1F20(void* actor, int kind);
extern "C" void fn_800B2418(float dist, void* actor, int kind);
extern int lbl_804D3680;     // 1
extern int lbl_804D3684;     // 3
extern int gRandCountMax;     // 5
extern int gRandCountMin;     // 3
int AssetFind(u32 bank, u32 key);                    // 0x8007EB34
int GameEvent(int type, int id);                                // 0x8007EA84
void* FxFind(const char* name);                     // 0x80170834
extern "C" void* memset(void* p, int c, unsigned long n);       // 0x800050B4
extern "C" void fn_800CE96C();
extern "C" void fn_800CF064();
extern "C" void fn_800CC984();
extern "C" void fn_80037EC0(int model, int anim, int a, int r, int g, int b, int c);
extern "C" void* fn_800C7E80(void* info);

void ActorGetMatrix(Mtx34* m, const Actor* a);                        // 0x8009ED70

struct Owner;
struct Skin;
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
int OwnerId(Owner* o);
char* ModelAnimate(int model, char* bones, int a);
void ModelNodeSetup(int model, int node, int a, int b);
int ModelFindBone(int model, int name);
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
Actor* FollowGetTargetObj(void* follow);
void FollowGetTargetPos(void* follow, Vec3* out);
void Vec3Set(Vec3* v, float x, float y, float z);
int ActorDefaultMsg(Actor* a, int msg, void* data, int arg);
void TextBegin();
void TextSetSize(int size);
void TextSetAlign(int align);
void TextSetColor(int r, int g, int b, int a);
void DebugTextPos(int x, int y, int flags);
void DebugText(const char* format, ...);
void GhostShotDrawSprite(int tex, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b,
                         unsigned char a, float u0, float v0, float u1, float v1);
extern "C" {
int fn_800AFD20(void* actor);
Placement* fn_8003A1F0(int model, int node, char* bones);
void fn_8003F15C(int model, Placement* mtx, int anim, Skin* skin, int flags, float t);
int fn_80019F88(void* data, void* actor);
void fn_8028C188(Buffer* b, char* data, int len);
int fn_8028BF80(Buffer* self, const char* format, ...);
void fn_80162658(void* actor, void* beh);
int fn_800BEF9C(int handle);
void fn_800BB8B8(void* actor, Vec3* out);
void fn_8016D440(Vec3* angles, Vec3* dir);
void fn_80158C3C(IVec3* pos, u32 hash, int a, int b, int c, int d, int e);
}
extern "C" float __fabsf(float);
extern int lbl_804D3630;
void MtxGetEuler(Vec3* rot, const Mtx34* m);                          // 0x8009FB94

// Spawn request passed to fn_800C7E80 (0x38 bytes).
struct SpawnInfo {
    Vec3 pos;        // 0x00
    Vec3 rot;        // 0x0C
    int unk18;       // 0x18
    int unk1C;       // 0x1C
    int unk20;       // 0x20
    int unk24;       // 0x24
    int unk28;       // 0x28
    int unk2C;       // 0x2C
    int unk30;       // 0x30
    int unk34;       // 0x34
};

// Spawned object (only the fields set here).
struct SpawnedObj {
    u8 pad00[0x88];  // 0x00
    void* unk88;     // 0x88
    u8 pad8C[0xA8 - 0x8C];  // 0x8C
    int unkA8;       // 0xA8
};

typedef int (*RicoStateFn)(Rico* a);

struct StateEntry {
    RicoStateFn enter;
    RicoStateFn exit;
    RicoStateFn update;
    const char* name;    // shown by the debug highlight query (message 0x41E)
};

// The type of the hidden object the Rico spawns to receive hits on its shell.
struct SpawnedType {
    u32 hash;
    const char* name;
    int (*msg)(SpawnedObj* obj, int msg, void* data, int arg);
    int unk0C[17];
};

bool RicoResetState(Rico* a);
int RicoClearAim(Rico* a);
int RicoCheckBehavior(Rico* a);
int RicoEnterState1(Rico* a);
int RicoExitState1(Rico* a);
int RicoEnterState2(Rico* a);
int RicoEnterIdle(Rico* a);
int RicoEnterState3(Rico* a);
int RicoExitState3(Rico* a);
int RicoCheckState3(void* p);
int RicoEnterState4(void* p);
int RicoExitState4(Rico* a);
int RicoUpdateState4(void* p);
int RicoEnterState5(void* p);
int RicoExitCond37(Rico* a);
bool RicoNotCond37(Rico* a);
int RicoEnterState6(Rico* a);
int RicoExitState5(Rico* a);
int RicoUpdateState6(Rico* a);
int RicoEnterState7(Rico* a);
int RicoClearRecover(Rico* a);
int RicoCheckRecover(Rico* a);
int RicoEnterState8(Rico* a);
int RicoClearMoveConds(Rico* a);
int RicoUpdateWander(void* p);
int RicoEnterState9(Rico* a);
int RicoExitState9(Rico* a);
int RicoUpdateWatch(void* p);
int RicoEnterStateA(Rico* a);
int RicoExitAttack(Rico* a);
int RicoCheckStun(Rico* a);
extern "C" int fn_8025CCAC(Rico* a);
extern "C" int fn_8025D9E8(Rico* a);
extern "C" int fn_8025E7F4(SpawnedObj* obj, int msg, void* data, int arg);

struct HuntEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

// From a shared header; nothing in this file uses the table (0x803BF800).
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

// Bone keys (0x803BF8D8, 0x803BF920), looked up by RicoInit.
u32 lbl_803BF8D8[18] = {
    0xE29E8350, 0xE29E8351, 0xE29E8352, 0xE29E8353, 0xE29E8354, 0xE29E8355,
    0xE29E8356, 0xE29E8357, 0xE29E8358, 0x7131E6E0, 0x7131E6E1, 0x7131E6E2,
    0x7131E6E3, 0x7131E6E4, 0x7131E6E5, 0x7131E6E6, 0x72534D7E, 0x72534D7F,
};
u32 lbl_803BF920[18] = {
    0x751D9841, 0x751D9842, 0x751D9843, 0x751D98E1, 0x751D98E2, 0x751D98E3,
    0x751D9847, 0x751D9848, 0x751D9849, 0x751D989F, 0x751D98A0, 0x751D98A1,
    0x751D9861, 0x751D9862, 0x751D9863, 0x751D98A5, 0x751D98A6, 0x751D98BC,
};

// The states (0x803BF968).
StateEntry lbl_803BF968[11] = {
    { (RicoStateFn)RicoResetState, RicoClearAim, RicoCheckBehavior, "" }, // 0x0
    { RicoEnterState1, RicoExitState1, fn_8025D9E8, "" }, // 0x1
    { RicoEnterState2, RicoEnterIdle, fn_8025CCAC, "" }, // 0x2
    { RicoEnterState3, RicoExitState3, (RicoStateFn)RicoCheckState3, "" }, // 0x3
    { (RicoStateFn)RicoEnterState4, RicoExitState4, (RicoStateFn)RicoUpdateState4, "" }, // 0x4
    { (RicoStateFn)RicoEnterState5, RicoExitCond37, (RicoStateFn)RicoNotCond37, "" }, // 0x5
    { RicoEnterState6, RicoExitState5, RicoUpdateState6, "" }, // 0x6
    { RicoEnterState7, RicoClearRecover, RicoCheckRecover, "" }, // 0x7
    { RicoEnterState8, RicoClearMoveConds, (RicoStateFn)RicoUpdateWander, "" }, // 0x8
    { RicoEnterState9, RicoExitState9, (RicoStateFn)RicoUpdateWatch, "" }, // 0x9
    { RicoEnterStateA, RicoExitAttack, RicoCheckStun, "" }, // 0xA
};

SpawnedType lbl_803BFA18 = { 0x59C606D3, "Hermit Shell", fn_8025E7F4 };

extern int lbl_804A2970[6][3];
extern int lbl_804A29B8[18];
extern int lbl_804D3634;
extern int lbl_804D3638;
extern u32 lbl_804D363C[1];
extern int lbl_804D54D8[1];
extern int lbl_804D54E4;
extern int lbl_804D54E8;
extern int lbl_804D54EC;
extern int lbl_804D54F0;
extern int lbl_804D54F4;
extern float lbl_804D366C;   // 20000
extern int lbl_804D3694;
extern float lbl_804D3640;   // sdata float globals
extern int lbl_804D3698;

extern "C" int fn_8025A138(Rico* a, void* data);
extern "C" int fn_8025A3BC(Rico* a, void* data);
extern "C" int fn_8025AD90(void* p);
extern "C" int fn_8025CCAC(Rico* a);
extern "C" int fn_8025D9E8(Rico* a);
extern "C" int fn_8025EAAC(Rico* a);
int RicoSelectState(void* p);

extern const unsigned char __upper_map[];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Type-name hash (the same helpers as u_802D77AC's toupper / StrHash).
inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h = h * 31 + (u8)toupper((signed char)s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Block of the save (0x7102) and load (0x7103) messages.
struct SaveBlock {
    int unk0;            // 0x00
    int remaining;       // 0x04: bytes left to write
    u8* ptr;             // 0x08
    int used;            // 0x0C
    int size;            // 0x10: cleared when the block is too small
};

// Appends a String to a text reply (the same helper as u_8011818C's).
static inline void AppendText(Buffer* b, const String& s) {
    fn_8028C188(b, s.mData, s.mLength);
}

// Debug text of the highlight query. Inline: retail's four String slots ascend in construction order
// (`highlight` at 0xC, the sum at 0x48), the layout of an inlined function's locals.
static inline void RicoDescribeState(Buffer* out, RicoData* d) {
    String highlight;

    AppendText(out, String(lbl_803BF968[d->state].name) + String("\n"));
    fn_8028BF80(&highlight, "highlight: %d\n", d->unk2C);
    AppendText(out, highlight);
}

// Reads a saved name tag and checks it (the same helper as u_801CA16C's).
inline int SaveCheckTag(SaveBlock* s, const char* name) {
    if (s->used < 4) {
        return 0;
    }
    u32* tag = (u32*)s->ptr;
    s->used += 4;
    s->remaining -= 4;
    s->ptr += 4;
    if (*tag == StrHash(name)) {
        return 1;
    }
    return 0;
}

// Answers a query about the Rico: its target, or the debug text of its state.
static inline int RicoQuery(Rico* a, void* data) {
    Msg41E* q = (Msg41E*)data;
    RicoData* d = a->data;

    switch (q->cmd) {
    case 0x63F94A69: {
        Actor* target = FollowGetTargetObj(a->cond);
        if (target != 0) {
            *(int*)&q->result = target->id;
        } else {
            *(int*)&q->result = -1;
        }
        return 1;
    }
    case 0xAD8576FA: {
        RicoDescribeState(&q->result, d);
        return 0;
    }
    default:
        return 0;
    }
}

// The draw message: poses the skin and tints it while the Rico is hit or charged. Inline: retail keeps the
// skin in one register straight from the call, as in the inlined draw helpers of u_8016C244 and u_801BF578.
static inline int RicoDraw(Rico* a, void* data) {
    RicoData* d = a->data;
    a->unk13C = 0.0f;
    int skin = fn_800AFD20(a);
    Placement* mtx = fn_8003A1F0(skin, a->unkF0, ModelAnimate(a->unkCC, 0, 0));
    u8* draw = (u8*)data + 0x10;    // the message's colour block
    Skin* tint = (Skin*)draw;
    if (d->unk90 < 700.0f) {
        if (d->flags & 0x10) {
            float t = (700.0f - d->unk90) / 700.0f;
            tint = SkinBlendTint((Skin*)draw, 0xF2, 0x89, 0,
                                 t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t));
        }
    } else {
        d->flags &= ~0x10;
    }
    if (d->flags & 0x40) {
        float t = d->unk98 * d->unk98;
        tint = SkinBlendTint((Skin*)draw, 0, 0, 0xFF, t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t));
    }
    fn_8003F15C(skin, mtx, a->unkD0, tint, 0, 1.0f);
    return 1;
}

// The character's message handler (data starts with the actor).
extern "C" int fn_80259AB0(int msg, void* data) {
    Rico* a = *(Rico**)data;

    switch (msg) {
    case 0:
        return RicoDraw(a, data);
    case 0x400: {
        Msg400* q = (Msg400*)data;

        q->ownerId = OwnerId((Owner*)a);
        q->state = a->unk904 > 0.0f ? 1 : 0;
        q->f10 = 1.0f;
        q->f14 = 1.0f;
        q->flags = 2;
        q->unk1C = 0;
        return 1;
    }
    case 0x7102: {
        SaveBlock* s = (SaveBlock*)data;
        RicoData* d = a->data;

        if (d != 0) {
            u32 hash;

            if (s->remaining < 0xB0) {
                s->size = 0;
                return 1;
            }
            hash = StrHash("[HRMSAVE]");
            memcpy(s->ptr, &hash, 4);
            s->used += 4;
            s->remaining -= 4;
            s->ptr += 4;
            memcpy(s->ptr, d, 0xAC);
            s->used += 0xAC;
            s->remaining -= 0xAC;
            s->ptr += 0xAC;
            return 1;
        }
        return 1;
    }
    case 0x7103: {
        SaveBlock* s = (SaveBlock*)data;
        RicoData* d = a->data;

        if (d != 0) {
            if (s->used < 0xB0) {
                s->size = 0;
                return 1;
            }
            if (!SaveCheckTag(s, "[HRMSAVE]")) {
                return 1;
            }
            memcpy(d, s->ptr, 0xAC);
            s->used -= 0xAC;
            s->ptr += 0xAC;
            return 1;
        }
        return 1;
    }
    case 0x41D: {
        RicoData* d = a->data;
        Msg41D* q;

        if (fn_80019F88(data, a) != 0) {
            return 1;
        }
        q = (Msg41D*)data;
        switch (q->cmd) {
        case 0xB81E9CA6:
        case 0x6B22F882:
            d->unk04 = q->arg;
            d->unk08 = d->unk04;
            return 1;
        case 0x92113106:
            ModelNodeSetup(a->unkCC, d->unk30, 1, 1);
            return 0;
        default:
            return 0;
        }
    }
    case 0x41E:
        return RicoQuery(a, data);
    case 0x407:
        return fn_8025A3BC(a, data);
    case 0xC14:
        return fn_8025A138(a, data);
    default:
        return 0;
    }
}

// Script events (message 0xC14): the possession meter and the state's one-shot flags.
extern "C" int fn_8025A138(Rico* a, void* data) {
    RicoData* d = a->data;

    switch (((StateMsg*)data)->hash) {
    case 0xB273F193: {
        float t = d->unk08 / d->unk04;
        float m = t < 1.0f ? t : 1.0f;
        float fill = m > 0.0f ? m : 0.0f;
        u8 r;
        u8 g;
        u8 b;

        if (d->state == 6) {
            if (d->flags & 1) {
                r = 0xFF;
                g = 0x80;
                b = 0;
            } else {
                r = 0xFF;
                g = 0;
                b = 0;
            }
            d->flags ^= 1;
        } else {
            r = 0xFF;
            g = 0x80;
            b = 0;
        }
        GhostShotDrawSprite(-3, 0x140, 0x1A6, 0x140, 7, r, g, b, 0xFF, 1.0f, 1.0f, 1.0f, fill);
        TextBegin();
        TextSetSize(10);
        DebugTextPos(0xA0, 0x1AE, 1);
        TextSetColor(0xFF, 0xFF, 0, 0xFF);
        TextSetAlign(1);
        DebugText("Stun  ");
        return 1;
    }
    case 0xEC1B94EE:
        d->flags |= 0x20;
        d->unk28 = 0;
        return 1;
    case 0x5A326F65:
        d->flags &= ~0x20;
        d->unk28 = 200;
        return 1;
    case 0x5A36ACDA:
        if (d->state == 6) {
            d->unk34 = 0xFF;
            d->flags |= 0x4000;
        }
        return 1;
    case 0x843F5271:
        if (d->state == 7) {
            d->flags |= 0x8000;
            d->unk74 = 0.0f;
        }
        return 1;
    case 0x7BDA2B92:
        d->flags &= ~0x2000;
        return 0;
    case 0x0563C6EA:
        if (d->unk60 >= lbl_804D3688) {
            d->unk40 = 0xFF;
            ModelNodeSetup(a->unkCC, d->unk3C, 1, 1);
        }
        return 1;
    default:
        return 0;
    }
}

// rand() scaled to 0..1.
static inline float RandUnit() {
    return (float)rand() / 32767.0f;
}

// Payload of the hit message (0x407).
struct RicoHitMsg {
    u32 unk00;              // 0x00
    u32 unk04;              // 0x04
    int attacker;           // 0x08: passed on to the flinch animation
    float damage;           // 0x0C
    u8 pad10[4];            // 0x10
    u32 type;               // 0x14
    u8 pad18[0x44 - 0x18];  // 0x18
    int bone;               // 0x44
    u8 pad48[0x58 - 0x48];  // 0x48
    int handled;            // 0x58
};

int fn_800BA84C(int stat);
int ModelBoneName(int model, int bone);
extern "C" void fn_80090390(int anim, int value);
void ActorPlayAnim(int id, u32 hash, int arg);   // 0x800C5654
extern float lbl_804D36BC;
extern float lbl_804D36C0;
extern float lbl_804D3678;
extern float lbl_804D367C;
extern int lbl_804D368C;
extern int lbl_804D3690;

// Damage handling of the message handler: shields and states first (flags 4 and 2), then the normal hit on the
// armoured bones; knocks the character out when its health is gone.
static inline int IMin(int a, int b) {
    return a < b ? a : b;
}

// The part of its health the rico loses in one go: a fifth while above 70 percent, a tenth below.
static inline float RicoHealthStep(Rico* a) {
    return a->unk904 > 0.7f * (float)a->info->unk30 ? 0.2f : 0.1f;
}

extern "C" int fn_8025A3BC(Rico* a, void* data) {
    RicoData* d = a->data;
    RicoHitMsg* hit = (RicoHitMsg*)data;

    if (a->unk8F8 == 6) {
        return 1;
    }
    if (hit->type == 0xA349664A || hit->type == 0x12DD2E2A || hit->type == 0x20EE36 || hit->type == 0x11A6B) {
        return 1;
    }
    hit->damage *= 0.01f * fn_800BA84C(6);
    if (MemFlagIsSet(a->cond, 0xA)) {
        float limit = a->unk904 - 1.0f;
        hit->damage = hit->damage < limit ? hit->damage : limit;
    }
    a->unk214 = hit->bone;

    if (d->flags & 4) {
        int killed = 0;
        if ((hit->type != 0x6CA5F172 || (d->flags & 0x20)) && d->state != 8) {
            hit->handled = 1;
            return 1;
        }
        if (hit->type == 0x6CA5F172) {
            fn_80158C3C((IVec3*)a->pos, 0x3BB8992E, -1, -1, -1, -1, -1);
        }
        if (d->state == 8 || d->unk60 >= lbl_804D3688) {
            if (hit->type == 0xB9FC42F5) {
                a->unk904 -= 0.05f * a->info->unk30;
                d->flags |= 0x10;
                d->unk90 = 0.0f;
            } else if (hit->type == 0x6CA5F172) {
                killed = 1;
                a->unk904 -= 0.1f * a->info->unk30;
            } else {
                a->unk904 -= a->info->unk30 * lbl_804D36C0;
                d->flags |= 0x10;
                d->unk90 = 0.0f;
            }
        } else {
            a->unk904 = d->unk7C - (float)a->info->unk30 * RicoHealthStep(a);
            d->unk60++;
        }
        a->unk904 = IMin((int)a->unk904, a->info->unk30);
        d->unk48++;
        if (d->state == 6) {
            d->unk0C = d->unk04 / 6.0f;
            d->unk10 = d->unk04 / 6.0f;
            d->unk14 = d->unk04 / 6.0f;
            d->unk18 = d->unk04 / 6.0f;
            d->unk1C = d->unk04 / 6.0f;
            d->unk20 = d->unk04 / 6.0f;
            ConditionSetBit(a->cond, 4, 1);
            ConditionSetBit(a->cond, 5, 0);
            d->flags &= ~4;
        } else if (d->state == 8 && killed == 1) {
            ConditionSetBit(a->cond, 4, 1);
            ConditionSetBit(a->cond, 5, 0);
            d->flags &= ~4;
            ConditionSetBit(a->cond, 0x25, 1);
            d->unk8C = 2000.0f * RandUnit() + 10000.0f;
        }
        if (a->unk904 <= 0.0f && a->unk8F8 != 4 && a->unk8F8 != 6 && !HasCondition(a->cond, 9)
            && !HasCondition(a->cond, 0xA)) {
            d->unk08 = 0.0f;
            if (HasCondition(a->cond, 0xC)) {
                ConditionSetBit(a->cond, 0xC, 0);
                fn_80090390(a->unkD4, 0);
            }
            d->unk28 = 0;
            d->unk34 = 0;
            d->unk40 = 0;
            ConditionSetBit(a->cond, 9, 1);
            if (hit->type == 0x6CA5F172) {
                ConditionSetBit(a->cond, 0xF, 1);
            }
        }
    } else if (d->flags & 2) {
        if (d->unk60 >= lbl_804D3688) {
            if (hit->type == 0xB9FC42F5 && d->state == 8
                && (HasCondition(a->cond, 0x24) || HasCondition(a->cond, 0x25))) {
                hit->damage = 0.05f * a->info->unk30;
            } else {
                hit->damage = a->info->unk30 * lbl_804D36C0;
            }
            d->flags |= 0x10;
            d->unk90 = 0.0f;
            if (d->state != 0xA) {
                a->unk904 -= hit->damage;
            } else {
                hit->handled = 1;
            }
            if (a->unk904 <= 0.0f && a->unk8F8 != 4 && a->unk8F8 != 6 && !HasCondition(a->cond, 9)
                && !HasCondition(a->cond, 0xA)) {
                d->unk08 = 0.0f;
                if (HasCondition(a->cond, 0xC)) {
                    ConditionSetBit(a->cond, 0xC, 0);
                    fn_80090390(a->unkD4, 0);
                }
                d->unk28 = 0;
                ConditionSetBit(a->cond, 9, 1);
                if (hit->type == 0x6CA5F172) {
                    ConditionSetBit(a->cond, 0xF, 1);
                }
            }
            if (d->unk08 <= 0.0f) {
                d->unk84 = 2000.0f * RandUnit() + 8000.0f;
                d->flags |= 4;
                ConditionSetBit(a->cond, 0x24, 0);
                ConditionSetBit(a->cond, 0x25, 0);
                ConditionSetBit(a->cond, 4, 1);
                ActorPlayAnim(a->id, 0x2288A7B4, hit->attacker);
            } else {
                ActorPlayAnim(a->id, 0x047DCD34, hit->attacker);
            }
        } else {
            hit->handled = 1;
        }
    } else if (d->flags & 0x40) {
        hit->handled = 1;
        return 1;
    } else {
        int bone = ModelBoneName(a->unkCC, hit->bone);
        if (bone == lbl_804D54E4 || bone == lbl_804D54EC || bone == lbl_804D54E8 || bone == lbl_804D54F0
            || bone == lbl_804D54F4) {
            d->flags |= 0x10;
            d->unk90 = 0.0f;
            if (d->unk78 < (float)a->info->unk30 * RicoHealthStep(a)) {
                float left = (float)a->info->unk30 * RicoHealthStep(a) - d->unk78;
                float cap = (float)a->info->unk30 * lbl_804D36BC;
                hit->damage = cap < left ? cap : left;
                a->unk904 -= hit->damage;
                d->unk74 += hit->damage;
                d->unk78 += hit->damage;
            }
            if (d->unk08 > d->unk04 * lbl_804D3678) {
                lbl_804D54E0 = 0;
            } else if (d->unk08 > d->unk04 * lbl_804D367C) {
                lbl_804D54E0 = lbl_804D368C;
            } else {
                lbl_804D54E0 = lbl_804D3690;
            }
            if (d->unk08 <= 0.0f) {
                ActorPlayAnim(a->id, 0x2288A7B4, hit->attacker);
            } else {
                ActorPlayAnim(a->id, 0x047DCD34, hit->attacker);
            }
            ConditionSetBit(a->cond, 4, 1);
        } else {
            hit->handled = 1;
        }
        return 1;
    }
    return 1;
}

// Per-frame update: fades the three tint values, runs the current state and switches states.
extern "C" int fn_8025AD90(void* p) {
    Rico* a = (Rico*)p;
    if (a == 0) {
        return 0;
    }
    RicoData* d = a->data;

    d->unk90 += a->dt;
    if (a->unk26C != 3 || a->unk288 != 0) {
        a->unk288 = 3;
        a->unk26C = 3;
    }
    if (d->unk2C < d->unk28) {
        d->unk2C += 0.5f * a->dt;
        if (d->unk2C > d->unk28) {
            d->unk2C = d->unk28;
        }
    } else if (d->unk2C > d->unk28) {
        d->unk2C -= 0.5f * a->dt;
        if (d->unk2C < d->unk28) {
            d->unk2C = d->unk28;
        }
    }
    if (d->unk38 < d->unk34) {
        d->unk38 += 0.2f * a->dt;
        if (d->unk38 > d->unk34) {
            d->unk38 = d->unk34;
        }
    } else if (d->unk38 > d->unk34) {
        d->unk38 -= 0.2f * a->dt;
        if (d->unk38 < d->unk34) {
            d->unk38 = d->unk34;
        }
    }
    if (d->unk44 < d->unk40) {
        d->unk44 += 0.1f * a->dt;
        if (d->unk44 > d->unk40) {
            d->unk44 = d->unk40;
        }
    } else if (d->unk44 > d->unk40) {
        d->unk44 -= 0.1f * a->dt;
        if (d->unk44 < d->unk40) {
            d->unk44 = d->unk40;
        }
    }
    fn_80037EC0(a->unkCC, d->unk24, 1, 0xFF, 0xFF, 0xFF, (u8)d->unk2C);
    fn_80037EC0(a->unkCC, d->unk30, 1, (u8)d->unk38, (u8)d->unk38, (u8)d->unk38, (u8)d->unk38);
    fn_80037EC0(a->unkCC, d->unk3C, 1, (u8)d->unk44, (u8)d->unk44, (u8)d->unk44, (u8)d->unk44);
    if (HasCondition(a->cond, 9) != 0 || HasCondition(a->cond, 10) != 0 || HasCondition(a->cond, 11) != 0) {
        fn_80162658(a, a->beh);
        return 1;
    }
    if (a->unk268 > fn_800BEF9C(a->unk2C4)) {
        a->unk268 = fn_800BEF9C(a->unk2C4);
    }
    d->unk88 += a->dt;
    int done = lbl_803BF968[d->state].update(a);
    fn_80162658(a, a->beh);
    if (done != 0) {
        int next = RicoSelectState(a);
        if (next != d->state || next == 2) {
            if (lbl_803BF968[d->state].exit(a) != 0) {
                d->unk88 = 0.0f;
                if (lbl_803BF968[next].enter(a) == 0) {
                    lbl_803BF968[d->state].enter(a);
                }
            }
        }
    }
    return 1;
}

// Init: allocates the AI data block, resets every field, caches asset ids and spawns the helper object.
void RicoInit(Rico* a) {
    int i;
    a->update = (ActorFn)fn_8025AD90;
    RicoData* d = (RicoData*)VAlloc(0xAC);
    if (d == 0) {
        a->data = 0;
        return;
    }
    a->data = d;
    a->unkFC = fn_800CE96C;
    a->unk604 = fn_800CF064;
    a->unk5FC = fn_800CC984;
    a->unk600 = fn_800CC984;
    a->msgHandler = (ActorFn)fn_8025EAAC;
    d = a->data;
    d->state = 0;
    d->unk04 = lbl_804D366C;
    d->unk24 = AssetFind(0xD9044CBB, 0x7306227B);
    d->unk30 = AssetFind(0xD9044CBB, 0xA86F395A);
    d->unk3C = AssetFind(0xD9044CBB, 0xC4E52CDA);
    d->unk34 = 0;
    d->unk38 = 0;
    d->unk28 = 0;
    d->unk2C = 0;
    d->unk40 = 0;
    d->unk44 = 0;
    d->unk08 = d->unk04;
    d->flags = 0;
    d->unk84 = 0.0f;
    d->unk8C = 0.0f;
    d->unk88 = 0.0f;
    d->unk70 = 0.0f;
    d->unk6C = 0.0f;
    d->unk90 = 3.4028235e38f;
    d->unk48 = 0;
    d->unk4C = 0;
    d->unk50 = 0;
    d->unk98 = 0.0f;
    d->unk80 = 0;
    d->unk68 = 0.0f;
    d->unk54 = 0;
    d->unk58 = 0;
    d->unk5C = 0;
    d->unk74 = 0.0f;
    d->unk78 = 0.0f;
    d->unk60 = 0;
    a->unk288 = 3;
    a->unk26C = 3;
    lbl_804D54E0 = 0;
    d->unk0C = lbl_804D366C / 6.0f;
    d->unk10 = lbl_804D366C / 6.0f;
    d->unk14 = lbl_804D366C / 6.0f;
    d->unk18 = lbl_804D366C / 6.0f;
    d->unk1C = lbl_804D366C / 6.0f;
    d->unk20 = lbl_804D366C / 6.0f;
    ConditionUpdateBit(a->cond, 6, 1);
    lbl_803BF968[d->state].enter(a);
    lbl_804D3634 = AssetFind(0xF1754BF2, 0xA5722811);
    lbl_804D3638 = (int)FxFind("hyd_rico");
    SpawnInfo info;
    Mtx34 m;
    memset(&info, 0, sizeof(SpawnInfo));
    info.pos.x = a->pos[0];
    info.pos.y = a->pos[1];
    info.pos.z = a->pos[2];
    ActorGetMatrix(&m, (Actor*)a);
    MtxGetEuler(&info.rot, &m);
    info.unk18 = 0;
    info.unk1C = AssetFind(0x87DE5E6A, a->info->unk124);
    info.unk20 = 0;
    info.unk24 = 0;
    info.unk28 = -1;
    info.unk2C = GameEvent(0xAC67AC45, a->id);
    info.unk30 = 0;
    SpawnedObj* obj = (SpawnedObj*)fn_800C7E80(&info);
    if (obj != 0) {
        obj->unk88 = &lbl_803BFA18;
        obj->unkA8 = a->id;
    }
    for (i = 0; i < 18; i++) {
        lbl_804A2970[i / 3][i % 3] = AssetFind(0xF1754BF2, lbl_803BF920[i]);
    }
    lbl_804D54E8 = AssetFind(0xF1754BF2, 0x751D97E5);
    lbl_804D54EC = AssetFind(0xF1754BF2, 0x751D97CB);
    lbl_804D54E4 = AssetFind(0xF1754BF2, 0x751D97C9);
    lbl_804D54F0 = AssetFind(0xF1754BF2, 0x751D97C8);
    lbl_804D54F4 = AssetFind(0xF1754BF2, 0x751D97CA);
    for (i = 0; i < 1; i++) {
        lbl_804D54D8[i] = AssetFind(0xF1754BF2, lbl_804D363C[i]);
    }
    for (i = 0; i < 18; i++) {
        lbl_804A29B8[i] = AssetFind(0xF1754BF2, lbl_803BF8D8[i]);
    }
    fn_80037EC0(a->unkCC, d->unk24, 1, 0xFF, 0xFF, 0xFF, 0);
}

// Destroy: frees the AI data block.
void RicoDestroy(Rico* a) {
    a->update = 0;
    VFree(a->data);
    a->data = 0;
}

void ActorPlayAnim(int id, u32 hash, int arg);   // 0x800C5654
extern "C" void fn_80162610(void* actor, void* beh, int on);

// Condition bits (guessed meanings).
enum {
    COND_3 = 3,
    COND_5 = 5,
    COND_6 = 6
};

// Notifies the owner that the AI changed state.
static inline void NotifyState(Rico* a, int flag, u32 hash) {
    if (a->id != -1) {
        StateMsg m;
        m.target = a->id;
        m.hash = hash;
        m.flag = flag;
        SendMsg(a->id, 0xC14, &m);
    }
}

// State 0x33 check: leaves the stun once the condition clears.
int RicoCheckStun(Rico* a) {
    RicoData* d = a->data;
    if (HasCondition(a->cond, 0x33) == 0) {
        d->flags &= ~2;
        ConditionSetBit(a->cond, 0x24, 0);
        ConditionSetBit(a->cond, 0x25, 0);
        return 1;
    }
    return 0;
}

// Leaves the attack state: clears the beh, stops notifying the owner.
int RicoExitAttack(Rico* a) {
    RicoData* d = a->data;
    fn_80162610(a, a->beh, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    d->unk5C = 0;
    d->unk28 = 0;
    d->flags &= ~4;
    d->unk4C = 0;
    NotifyState(a, 1, 0x665BF55F);
    d->unk58 = 0;
    ConditionSetBit(a->cond, 0x3A, 0);
    lbl_804D3694 = lbl_804D3698;
    lbl_804D54E0 = 0;
    return 1;
}

int RicoEnterStateA(Rico* a) {
    RicoData* d = a->data;
    d->state = 10;
    a->unk288 = 0;
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 6, 1);
    if (HasCondition(a->cond, 0x24) == 0 && HasCondition(a->cond, 0x25) == 0) {
        d->unk8C = 0.0f;
    }
    return 1;
}

int RicoExitState9(Rico* a) {
    fn_80162610(a, a->beh, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    return 1;
}

int RicoEnterState9(Rico* a) {
    a->data->state = 9;
    a->unk288 = 0;
    ConditionUpdateBit(a->cond, 3, 1);
    ConditionSetBit(a->cond, 6, 0);
    return 1;
}

int RicoClearMoveConds(Rico* a) {
    ConditionSetBit(a->cond, 0x24, 0);
    ConditionSetBit(a->cond, 0x25, 0);
    ConditionSetBit(a->cond, 6, 0);
    return 1;
}

int RicoEnterState8(Rico* a) {
    RicoData* d = a->data;
    d->state = 8;
    a->unk288 = 0;
    ConditionUpdateBit(a->cond, 4, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 6, 1);
    ConditionUpdateBit(a->cond, 0x25, 0);
    d->unk34 = 0;
    d->flags &= ~0x2000;
    if ((d->flags & 2) == 0) {
        d->flags |= 2;
        d->unkA0 = a->pos[0];
        d->unkA4 = a->pos[1];
        d->unkA8 = a->pos[2];
        NotifyState(a, 0, 0x1F1BB10B);
        ActorPlayAnim(a->id, 0xE49A6366, a->id);
    }
    if (HasCondition(a->cond, 0x24) == 0 && HasCondition(a->cond, 0x25) == 0) {
        d->unk8C = 0.0f;
    }
    return 1;
}

int RicoCheckRecover(Rico* a) {
    RicoData* d = a->data;
    if ((d->flags & 0x8000) == 0) {
        return 0;
    }
    if (HasCondition(a->cond, 0x2F) == 0) {
        d->flags &= ~0x800;
        d->flags &= ~0x8000;
        return 1;
    }
    d->unk74 = 0.0f;
    float scale;
    if (a->unk904 > 0.7f * (float)a->info->unk30) {
        scale = 0.2f;
    } else {
        scale = 0.1f;
    }
    if (d->unk78 >= (float)a->info->unk30 * scale) {
        d->flags |= 0x800;
        d->flags &= ~0x8000;
        ConditionSetBit(a->cond, 0x2F, 0);
        return 1;
    }
    return 0;
}

int RicoClearRecover(Rico* a) {
    RicoData* d = a->data;
    ConditionSetBit(a->cond, 0x2F, 0);
    d->unk28 = 0;
    return 1;
}

int RicoEnterState7(Rico* a) {
    RicoData* d = a->data;
    d->state = 7;
    d->flags &= ~0x1000;
    d->unk74 = 0.0f;
    a->unk288 = 0;
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 0x2F, 1);
    d->unk58 = 0;
    ConditionSetBit(a->cond, 0x3A, 0);
    NotifyState(a, 1, 0x665BF55F);
    lbl_804D3694 = lbl_804D3698;
    return 1;
}

int RicoExitState5(Rico* a) {
    RicoData* d = a->data;
    ConditionSetBit(a->cond, 5, 0);
    ConditionSetBit(a->cond, 6, 0);
    d->unk28 = 0;
    d->flags &= ~4;
    d->unk4C = 0;
    NotifyState(a, 1, 0x665BF55F);
    d->unk58 = 0;
    ConditionSetBit(a->cond, 0x3A, 0);
    lbl_804D3694 = lbl_804D3698;
    lbl_804D54E0 = 0;
    d->unk78 = 0.0f;
    return 1;
}

int RicoEnterState6(Rico* a) {
    RicoData* d = a->data;
    d->state = 6;
    d->flags |= 4;
    d->unk7C = a->unk904;
    a->unk288 = 0;
    NotifyState(a, 0, 0xA4FC335D);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 5, 1);
    ConditionSetBit(a->cond, 6, 1);
    ConditionUpdateBit(a->cond, 0x25, 0);
    d->flags &= ~0x4000;
    d->flags &= ~0x2000;
    return 1;
}

bool RicoNotCond37(Rico* a) {
    return HasCondition(a->cond, 0x37) == 0;
}

int RicoExitCond37(Rico* a) {
    RicoData* d = a->data;
    ConditionSetBit(a->cond, 0x37, 0);
    d->unk28 = 0;
    d->unk4C = 0;
    d->unk58 = 0;
    ConditionSetBit(a->cond, 0x3A, 0);
    lbl_804D3694 = lbl_804D3698;
    NotifyState(a, 1, 0x665BF55F);
    return 1;
}

// Enter state 5: turn toward the player.
int RicoEnterState5(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* pl = GetPlayer();
    Vec3 v;
    v.x = (float)pl->x;
    v.y = (float)pl->y;
    v.z = (float)pl->z;
    ActorAngleToPos(a, &v);
    d->state = 5;
    a->unk288 = 0;
    ConditionSetBit(a->cond, 0x37, 1);
    ConditionUpdateBit(a->cond, 4, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    return 1;
}

int RicoExitState4(Rico* a) {
    RicoData* d = a->data;
    ConditionSetBit(a->cond, 6, 0);
    d->unk28 = 0;
    d->unk4C = 0;
    d->unk58 = 0;
    ConditionSetBit(a->cond, 0x3A, 0);
    lbl_804D3694 = lbl_804D3698;
    NotifyState(a, 1, 0x665BF55F);
    return 1;
}

int RicoEnterState4(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* pl = GetPlayer();
    Vec3 v;
    v.x = (float)pl->x;
    v.y = (float)pl->y;
    v.z = (float)pl->z;
    float ang = ActorAngleToPos(a, &v);
    d->state = 4;
    a->unk288 = 0;
    d->unk64 = lbl_804D3640;
    if (ang < 0.0f) {
        ConditionSetBit(a->cond, 0x35, 1);
        ConditionSetBit(a->cond, 0x34, 0);
    } else {
        ConditionSetBit(a->cond, 0x35, 0);
        ConditionSetBit(a->cond, 0x34, 1);
    }
    ConditionUpdateBit(a->cond, 4, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    return 1;
}

int RicoExitState3(Rico* a) {
    RicoData* d = a->data;
    ConditionSetBit(a->cond, 6, 0);
    ConditionSetBit(a->cond, 0x30, 0);
    d->unk28 = 0;
    return 1;
}

int RicoEnterState3(Rico* a) {
    a->data->state = 3;
    a->unk288 = 0;
    NotifyState(a, 0, 0xA4FC335D);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 0x30, 1);
    return 1;
}

static inline float Lerp(float lo, float hi, float t) {
    float d = hi - lo;
    return lo + d * t;
}

int RicoEnterIdle(Rico* a) {
    ConditionUpdateBit(a->cond, 4, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionUpdateBit(a->cond, 0x25, 1);
    fn_80162610(a, a->beh, 0);
    return 1;
}

extern "C" void fn_800A025C(Vec3* out, Mtx34* m, int column);    // one column of the rotation
extern "C" float __fres(float);
extern "C" double __frsqrte(double);
void FollowBoneMatrix(void* actor, Mtx34* m, int a);
extern float lbl_804D3650;   // 3650
extern float lbl_804D3658;   // 10
extern float lbl_804D3668;
extern float lbl_804D54DC;

// C stand-in for the shared VecNormalize asm block (include/game/vecnorm.h; same copy as in u_801DE7A0 and
// u_800BAA14), which may only be used once the whole unit matches.
static inline float VecNormalize(Vec3* dst, const Vec3* src) {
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

extern "C" int fn_8016325C(void* beh);
extern float lbl_804D3660;
extern float lbl_804D3664;
extern int lbl_804D36A4;     // most hits in one volley
extern int lbl_804D36A8;     // fewest hits in one volley

// State update of the shooting state: keeps the aim on the player and fires volleys; leaves the state when the
// armour is broken or the volley timer has run out. The reading of the individual branches is a guess.
extern "C" int fn_8025CCAC(Rico* a) {
    if (a == 0) {
        return 0;
    }
    RicoData* d = a->data;
    d->unk70 -= a->dt;
    d->unk6C -= a->dt;
    float rate = a->unk904 > 0.7f * a->info->unk30 ? 0.2f : 0.1f;

    if (d->unk78 >= a->info->unk30 * rate || (d->unk70 <= 0.0f && d->unk58 != 0)) {
        d->unk4C = 0;
        NotifyState(a, 1, 0x665BF55F);
        d->unk58 = 0;
        ConditionSetBit(a->cond, 0x3A, 0);
        lbl_804D54E0 = 0;
        lbl_804D3694 = lbl_804D3698;
        int brokenMax = a->info->unk30;
        float brokenRate = a->unk904 > 0.7f * brokenMax ? 0.2f : 0.1f;
        if (d->unk78 < brokenMax * brokenRate && RandUnit() < 0.3333f) {
            d->flags |= 0x2000;
        }
        return 1;
    }
    if (d->unk74 >= lbl_804D36C4 * a->info->unk30 && d->unk58 == 0) {
        d->flags |= 0x1000;
        return 1;
    }

    Actor* player = GetPlayer();
    if (d->unk6C <= 0.0f) {
        int armed = MemFlagIsSet(a->cond, 0x25);
        ConditionUpdateBit(a->cond, 0x25, armed == 0);
        if (armed == 1) {
            d->unk6C = 7000.0f;
        } else {
            d->unk6C = 7000.0f;
        }
    }

    TargetReply reply;
    if (player != 0 && SendMsg(player->id, 0x400, &reply) != 0 && reply.unk0C != 0 && (reply.flags & 2)) {
        Vec3 pos;
        pos.x = player->x;
        pos.y = player->y;
        pos.z = player->z;
        float angle = ActorAngleToPos(a, &pos);

        FollowSetTargetObj(a->cond, player);
        if (d->unk50 == 1 && fn_8016325C(a->beh) != 5) {
            d->unk50 = 0;
            d->unk4C++;
            ConditionUpdateBit(a->cond, 3, 0);
            d->unk84 = d->unk58 == 1 ? lbl_804D3664 : lbl_804D3660;
        }
        if (MemFlagIsSet(a->cond, 3) == 1) {
            Mtx34 mtx;
            FollowBoneMatrix(a, &mtx, 0);
            Vec3 fwd;
            fn_800A025C(&fwd, &mtx, 0);

            Vec3 to;
            to.x = player->x;
            to.y = player->y;
            to.z = player->z;
            const Vec3& from = ((PlaceF*)&mtx)->pos;
            to.x -= from.x;
            to.y -= from.y;
            to.z -= from.z;
            VecNormalize(&to, &to);
            VecNormalize(&fwd, &fwd);
            float dot = to.x * fwd.x + to.y * fwd.y + to.z * fwd.z;

            d->unk84 -= a->dt;
            if (dot < 0.0f) {
                d->flags &= ~8;
            } else {
                d->flags |= 8;
            }
            float speed = __fabsf(dot);
            if (speed < 0.3f) {
                speed = 0.3f;
            }
            float turn = 0.001f * (a->dt * (lbl_804D3650 * speed));
            if (d->flags & 8) {
                turn = -turn;
            }
            a->aimAngle = a->unk258 + turn;
            if (d->unk84 <= 0.0f && d->unk50 == 0) {
                float chance = 0.0f;
                float health = a->unk904 / a->info->unk30;
                if (health <= 0.6f) {
                    chance = 0.15f + 0.35f * ((0.6f - health) / 0.4f);
                }
                if (d->unk58 != 0) {
                    int amount = lbl_804D36A8;
                    int r = (int)((float)(lbl_804D36A4 - lbl_804D36A8 + 1) * RandUnit() +
                                  (float)lbl_804D36A8);
                    if (lbl_804D36A8 <= r) {
                        amount = r;
                        if (lbl_804D36A4 < r) {
                            amount = lbl_804D36A4;
                        }
                    }
                    NotifyState(a, (float)amount + (float)lbl_804D54E0, 0x665BF55F);
                } else if (RandUnit() < chance) {
                    if (RandUnit() < 0.5f) {
                        NotifyState(a, 2, 0x665BF55F);
                    } else {
                        NotifyState(a, 3, 0x665BF55F);
                    }
                } else {
                    NotifyState(a, 1, 0x665BF55F);
                }
                fn_80162610(a, a->beh, 2);
                d->unk50 = 1;
            }
        } else {
            ConditionUpdateBit(a->cond, 4, 1);
            a->aimAngle = angle;
            int dx = a->x - player->x;
            int dy = a->y - player->y;
            if ((float)(dx * dx + dy * dy) < 16000000.0f && __fabsf(angle) < 10.0f && d->unk58 == 0) {
                ConditionSetBit(a->cond, 0x30, 1);
                return 1;
            }
            d->unk84 -= a->dt;
            if (d->unk84 < 0.0f && __fabsf(angle) < lbl_804D3658) {
                ConditionUpdateBit(a->cond, 3, 1);
                d->unk84 = lbl_804D54DC;
                a->aimAngle = angle;
                if (__fabsf(angle) < 2.0f) {
                    if (RandUnit() < 0.5f) {
                        d->flags &= ~8;
                    } else {
                        d->flags |= 8;
                    }
                } else if (angle > 0.0f) {
                    d->flags &= ~8;
                } else {
                    d->flags |= 8;
                }
            }
        }
    } else {
        fn_80162610(a, a->beh, 0);
        ConditionUpdateBit(a->cond, 3, 0);
    }
    return 0;
}

int RicoEnterState2(Rico* a) {
    RicoData* d = a->data;
    ConditionUpdateBit(a->cond, 4, 1);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 6, 0);
    ConditionUpdateBit(a->cond, 0x25, 0);
    d->unk84 = lbl_804D54DC;
    d->unk50 = 0;
    if (d->unk58 != 0) {
        a->aimAngle = 0.0f;
        a->unk258 = 0.0f;
    }
    if (d->unk58 == 0) {
        if (a->unk904 >= 0.5f * (float)a->info->unk30) {
            d->unk70 = Lerp(lbl_804D36AC, lbl_804D36B0, RandUnit());
        } else {
            d->unk70 = Lerp(lbl_804D36B4, lbl_804D36B8, RandUnit());
        }
        if (d->state != 3) {
            d->unk74 = 0.0f;
        }
    }
    d->state = 2;
    d->unk6C = 5000.0f;
    lbl_804D3674 = a->unk904 > 0.7f * (float)a->info->unk30 ? 0.0f : 0.5f;
    return 1;
}

int RicoExitState1(Rico* a) {
    RicoData* d = a->data;
    ConditionUpdateBit(a->cond, 4, 0);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 0x39, 0);
    fn_80162610(a, a->beh, 0);
    d->flags &= ~0x40;
    d->flags &= ~0x80;
    d->unk54++;
    d->unk80 = 0;
    return 1;
}

// State update while the player is nearby: once the rico notices the player it keeps turning its aim towards
// them (or away, in a quick dodge) and drops back to the idle behaviour when it loses interest. The reading of
// the individual branches is a guess.
extern "C" int fn_8025D9E8(Rico* a) {
    if (a == 0) {
        return 0;
    }
    RicoData* d = a->data;
    float rate = a->unk904 > 0.7f * a->info->unk30 ? 0.2f : 0.1f;

    if (d->unk78 >= a->info->unk30 * rate) {
        d->flags &= ~0x40;
        return 1;
    }

    Actor* player = GetPlayer();
    TargetReply reply;
    if (player != 0 && SendMsg(player->id, 0x400, &reply) != 0 && reply.unk0C != 0 && (reply.flags & 2)) {
        Vec3 pos;
        pos.x = player->x;
        pos.y = player->y;
        pos.z = player->z;
        float angle = ActorAngleToPos(a, &pos);

        FollowSetTargetObj(a->cond, player);
        if (MemFlagIsSet(a->cond, 3) == 1) {
            Mtx34 mtx;
            FollowBoneMatrix(a, &mtx, 0);
            Vec3 fwd;
            fn_800A025C(&fwd, &mtx, 0);

            Vec3 to;
            to.x = player->x;
            to.y = player->y;
            to.z = player->z;
            const Vec3& from = ((PlaceF*)&mtx)->pos;
            to.x -= from.x;
            to.y -= from.y;
            to.z -= from.z;
            VecNormalize(&to, &to);
            VecNormalize(&fwd, &fwd);
            float dot = to.x * fwd.x + to.y * fwd.y + to.z * fwd.z;

            d->unk68 += a->dt;
            ConditionUpdateBit(a->cond, 4, 0);
            d->unk84 -= a->dt;
            if (__fabsf(angle) > 97.0f) {
                d->unk84 = -1.0f;
            }
            if (dot < 0.0f) {
                d->flags &= ~8;
            } else {
                d->flags |= 8;
            }
            if (d->unk84 > 0.0f) {
                if (d->unk84 < lbl_804D364C && !(d->flags & 0x80)) {
                    fn_80162610(a, a->beh, 1);
                    float speed = __fabsf(dot);
                    if (speed < 0.24f) {
                        speed = 0.24f;
                    }
                    float turn = 0.001f * (a->dt * (lbl_804D3650 * speed));
                    if (d->flags & 8) {
                        turn = -turn;
                    }
                    a->aimAngle = a->unk258 + turn;
                    if (__fabsf(angle) > 35.0f && angle * dot < 0.0f && d->unk80 != 0 && d->unk68 >= 500.0f &&
                        __fabsf(dot) > 0.043619f) {
                        d->flags |= 0x80;
                        if (d->unk80 == 1 || (d->unk80 == 2 && rand() / 32767.0f > lbl_804D3668)) {
                            if (angle > 0.0f) {
                                a->aimAngle = 107.0f < 30.0f + angle ? 107.0f : 30.0f + angle;
                            } else {
                                a->aimAngle = -107.0f > angle - 30.0f ? -107.0f : angle - 30.0f;
                            }
                        } else {
                            if (angle > 0.0f) {
                                a->aimAngle = 107.0f < angle - 20.0f ? 107.0f : angle - 20.0f;
                            } else {
                                a->aimAngle = -107.0f > 20.0f + angle ? -107.0f : 20.0f + angle;
                            }
                        }
                        ConditionSetBit(a->cond, 0x39, 1);
                    }
                } else if (d->unk84 < lbl_804D364C && (d->flags & 0x80) &&
                           __fabsf(a->aimAngle - a->unk258) < 1.1920929e-7f) {
                    d->flags &= ~0x80;
                    d->unk68 = 0.0f;
                    ConditionSetBit(a->cond, 0x39, 0);
                }
            } else {
                fn_80162610(a, a->beh, 0);
                ConditionUpdateBit(a->cond, 3, 0);
                d->flags &= ~0x40;
                return 1;
            }
        } else {
            ConditionUpdateBit(a->cond, 4, 1);
            a->aimAngle = angle;
            d->unk84 -= a->dt;
            d->unk98 = (lbl_804D3654 - d->unk84) / lbl_804D3654;
            if (d->unk84 < 0.0f && __fabsf(angle) < lbl_804D3658) {
                ConditionUpdateBit(a->cond, 4, 0);
                ConditionUpdateBit(a->cond, 3, 1);
                d->unk84 = lbl_804D54DC + lbl_804D364C;
                a->aimAngle = angle;
                if (__fabsf(angle) < 2.0f) {
                    if (rand() / 32767.0f < 0.5f) {
                        d->flags &= ~8;
                    } else {
                        d->flags |= 8;
                    }
                } else if (angle > 0.0f) {
                    d->flags &= ~8;
                } else {
                    d->flags |= 8;
                }
            }
        }
    } else {
        fn_80162610(a, a->beh, 0);
        ConditionUpdateBit(a->cond, 3, 0);
    }
    return 0;
}

int RicoEnterState1(Rico* a) {
    RicoData* d = a->data;
    d->state = 1;
    ConditionUpdateBit(a->cond, 4, 1);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 6, 0);
    d->unk68 = 0.0f;
    d->unk84 = 0.0f;
    d->unk74 = 0.0f;
    a->aimAngle = 0.0f;
    a->unk258 = 0.0f;
    return 1;
}

int RicoCheckBehavior(Rico* a) {
    if (a == 0) {
        return 0;
    }
    if (a->data->unk08 <= 0.0f) {
        return 1;
    }
    if (fn_800B26B8(a) != 4) {
        return 1;
    }
    fn_800BBCA8(a);
    return 0;
}

int RicoClearAim(Rico* a) {
    ConditionUpdateBit(a->cond, 4, 0);
    return 1;
}

bool RicoResetState(Rico* a) {
    if (a == 0) {
        return false;
    }
    RicoData* d = a->data;
    a->unk288 = 0;
    ConditionUpdateBit(a->cond, 3, 0);
    d->state = 0;
    return true;
}

// Update of state 6: climbs a.unk904 (health-like value) back toward the recovery target.
int RicoUpdateState6(Rico* a) {
    RicoData* d = a->data;
    if (HasCondition(a->cond, 5) == 0) {
        d->unk78 = 0.0f;
        d->unk34 = 0;
        return 1;
    }
    if (d->flags & 0x4000) {
        a->unk904 = 0.001f * (lbl_804D3670 * a->dt) + a->unk904;
        if (a->unk904 >= (float)a->info->unk30 * RicoHealthStep(a) + d->unk7C) {
            a->unk904 = (float)a->info->unk30 * RicoHealthStep(a) + d->unk7C;
            d->unk0C = d->unk04 / 6.0f;
            d->unk10 = d->unk04 / 6.0f;
            d->unk14 = d->unk04 / 6.0f;
            d->unk18 = d->unk04 / 6.0f;
            d->unk1C = d->unk04 / 6.0f;
            d->unk20 = d->unk04 / 6.0f;
            d->unk78 = 0.0f;
            d->unk34 = 0;
            return 1;
        }
    }
    return 0;
}

// Update of state 4: turns toward the player at a ramping speed.
int RicoUpdateState4(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* pl = GetPlayer();
    Vec3 v;
    v.x = (float)pl->x;
    v.y = (float)pl->y;
    v.z = (float)pl->z;
    float ang = ActorAngleToPos(a, &v);
    if (d->unk64 < lbl_804D3644) {
        d->unk64 = 0.001f * a->dt * lbl_804D3648 + d->unk64;
        if (d->unk64 > lbl_804D3644) {
            d->unk64 = lbl_804D3644;
        }
    }
    if (d->unk08 <= 0.0f) {
        ConditionSetBit(a->cond, 0x34, 0);
        ConditionSetBit(a->cond, 0x35, 0);
        return 1;
    } else {
        if (HasCondition(a->cond, 0x36) == 0) {
            return 0;
        }
        if (((HasCondition(a->cond, 0x35) != 0 && ang < 0.0f) ||
             (HasCondition(a->cond, 0x34) != 0 && ang > 0.0f)) &&
            __fabs(ang) > lbl_804D365C) {
            float step = 0.001f * (d->unk64 * a->dt);
            if (ang < 0.0f) {
                step = -step;
            }
            if (__fabs(step) > __fabs(ang)) {
                step = ang;
            }
            a->euler.z = a->euler.z + step;
            EulerNormalize(&a->euler, &a->euler);
        } else {
            ConditionSetBit(a->cond, 0x34, 0);
            ConditionSetBit(a->cond, 0x35, 0);
            return 1;
        }
    }
    return 0;
}

// Update of the watching state: aims at the nearest target and pulses the beh on and off.
int RicoUpdateWatch(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* target = 0;
    if (d->unk08 <= 0.0f) {
        return 1;
    }
    int kind = fn_800B26B8(a);
    if (kind != 4) {
        fn_800B261C(a, kind, &target);
    }
    TargetReply r;
    if (target != 0 && SendMsg(target->id, 0x400, &r) != 0 && r.unk0C != 0 && (r.flags & 2) != 0) {
        Vec3 delta;
        delta.x = (float)target->x;
        delta.y = (float)target->y;
        delta.z = (float)target->z;
        delta.x -= d->unkA0;
        delta.y -= d->unkA4;
        delta.z -= d->unkA8;
        if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < 4000000.0f) {
            Vec3 v;
            v.x = (float)target->x;
            v.y = (float)target->y;
            v.z = (float)target->z;
            float ang = ActorAngleToPos(a, &v);
            FollowSetTargetObj(a->cond, target);
            a->aimAngle = ang;
            if (MemFlagIsSet(a->cond, 3) == 0) {
                d->unk84 = d->unk84 - a->dt;
                if (d->unk84 <= 0.0f) {
                    ConditionUpdateBit(a->cond, 3, 1);
                    d->unk84 = lbl_804D364C;
                }
            } else {
                d->unk84 = d->unk84 - a->dt;
                if (d->unk84 > 0.0f) {
                    fn_80162610(a, a->beh, 1);
                } else {
                    fn_80162610(a, a->beh, 0);
                    ConditionUpdateBit(a->cond, 3, 0);
                    d->unk84 = lbl_804D3654;
                }
            }
        } else if (d->unk88 > 12000.0f) {
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

// Update of the idle-wander states: counts down a random delay and flips the move conditions.
int RicoUpdateWander(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* target = 0;
    if (d->unk08 <= 0.0f) {
        return 1;
    }
    int kind = fn_800B26B8(a);
    if (kind != 4) {
        fn_800B261C(a, kind, &target);
    }
    if (HasCondition(a->cond, 0x24) != 0 || HasCondition(a->cond, 0x25) != 0) {
        d->unk28 = 0;
        d->unk34 = 0;
        d->unk8C -= a->dt;
        if (d->unk8C <= 0.0f) {
            if (d->unk5C == 1 && d->unk60 < lbl_804D3688) {
                ConditionSetBit(a->cond, 0x33, 1);
                return 1;
            }
            d->unk5C++;
            if (d->unk60 >= lbl_804D3688) {
                d->unk8C = 2000.0f * RandUnit() + 8000.0f;
                d->flags |= 4;
                ConditionSetBit(a->cond, 0x24, 0);
                ConditionSetBit(a->cond, 0x25, 0);
            } else {
                d->unk8C = 2000.0f * RandUnit() + 10000.0f;
            }
        }
    } else {
        d->unk8C -= a->dt;
        if (d->unk8C <= 0.0f) {
            d->unk8C = 2000.0f * RandUnit() + 10000.0f;
            d->flags &= ~4;
            if (RandUnit() > 0.5f) {
                ConditionSetBit(a->cond, 0x24, 1);
            } else {
                ConditionSetBit(a->cond, 0x25, 1);
            }
        }
    }
    return 0;
}

// Check of state 3: stays while the player is close, in front and the beh is idle long enough.
int RicoCheckState3(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* pl = GetPlayer();
    int dx = a->x - pl->x;
    int dy = a->y - pl->y;
    float dist2 = (float)(dx * dx + dy * dy);
    Vec3 v;
    v.x = (float)pl->x;
    v.y = (float)pl->y;
    v.z = (float)pl->z;
    float ang = ActorAngleToPos(a, &v);
    if (dist2 > 16000000.0f || d->unk08 <= 0.0f || __fabs(ang) > 10.0f ||
        d->unk74 >= lbl_804D36C4 * (float)a->info->unk30) {
        ConditionSetBit(a->cond, 0x30, 0);
        return 1;
    }
    return 0;
}

// State selector: picks the next AI state from the flags, health and target.
static inline int IClamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

int RicoSelectState(void* p) {
    Actor* target = 0;
    if (p == 0) {
        return 0;
    }
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    int kind = fn_800B26B8(a);
    if (kind != 4) {
        fn_800B261C(a, kind, &target);
    }
    if ((d->flags & 2) == 0) {
        float scale;
        if (a->unk904 > 0.7f * (float)a->info->unk30) {
            scale = 0.2f;
        } else {
            scale = 0.1f;
        }
        if (d->unk78 >= (float)a->info->unk30 * scale) {
            int n = d->unk60;
            if ((n == lbl_804D3680 && (d->flags & 0x200) == 0) || (n == lbl_804D3684 && (d->flags & 0x400) == 0) ||
                n == lbl_804D3688) {
                if ((d->flags & 0x200) == 0) {
                    d->flags |= 0x200;
                } else {
                    d->flags |= 0x400;
                }
                d->unk78 = 0.0f;
                d->unk60 = d->unk60 + 1;
                return 8;
            }
            return 6;
        }
        if (HasCondition(a->cond, 0x30) != 0 || d->state == 6) {
            ConditionSetBit(a->cond, 0x30, 1);
            if (d->state != 2) {
                d->unk74 = 0.0f;
            }
            return 3;
        }
        if ((d->flags & 0x1000) != 0) {
            return 7;
        }
        if (d->state == 7) {
            if ((d->flags & 0x800) != 0) {
                d->flags &= ~0x800;
                return 5;
            }
            if (RandUnit() < lbl_804D3674) {
                return 1;
            }
            d->unk58 = 1;
            d->unk74 = 0.0f;
            NotifyState(a, 3, 0x665BF55F);
            d->unk70 = 8000.0f;
            d->flags |= 0x2000;
            ConditionSetBit(a->cond, 0x3A, 1);
            ConditionUpdateBit(a->cond, 0x25, 1);
            lbl_804D3694 = (int)((float)(gRandCountMax - gRandCountMin + 1) * RandUnit() + (float)gRandCountMin);
            lbl_804D3694 = IClamp(lbl_804D3694, gRandCountMin, gRandCountMax);
            return 2;
        }
        if ((d->flags & 0x2000) != 0) {
            d->flags &= ~0x2000;
            return 5;
        }
        if (kind != 4) {
            fn_800B1F20(a, kind);
            fn_800B2418(100000.0f, a, kind);
            FollowSetTargetObj(a->cond, target);
            return 2;
        }
        return 0;
    }
    if (HasCondition(a->cond, 0x33) != 0) {
        return 10;
    }
    if (d->unk08 <= 0.0f) {
        return 6;
    }
    return 8;
}

// Payload of the messages the spawned object forwards.
struct RicoEventMsg {
    int unk0;                  // 0x00
    int sender;                // 0x04
    u8 pad08[0x18];            // 0x08
    int key;                   // 0x20: the animation event
};

// Payload of the 0x407 (damage) message as far as it is filled in here.
struct DamageMsg {
    int unk0;                  // 0x00
    int unk4;                  // 0x04
    int sender;                // 0x08
    float amount;              // 0x0C
    int unk10;                 // 0x10
    u32 type;                  // 0x14
    u8 pad18[0x44 - 0x18];     // 0x18
    int bone;                  // 0x44: model bone that was hit
    u8 pad48[0x5C - 0x48];     // 0x48
};

// Sends the keyed command 0x3ECC2A7C to `to`. Inline: retail has the block twice, each copy with its own
// message slot on the stack.
static inline void SendAttachCommand(int to) {
    QueryMsg q;

    q.hash = 0x3ECC2A7C;
    *(int*)&q.result = 1;
    q.unk8 = 0;
    SendMsg(to, 0x41D, &q);
}

// Message handler of the helper object spawned by RicoInit: forwards hits and animation events to its owner.
extern "C" int fn_8025E7F4(SpawnedObj* obj, int msg, void* data, int arg) {
    SpawnedObj* self = *(SpawnedObj**)data;

    if (self == 0) {
        return 1;
    }
    switch (msg) {
    case 0x407: {
        void* payload = data;
        MsgResult r;
        Rico* host;

        if (SendMsg(self->unkA8, 0x400, &r) == 0 || (host = (Rico*)r.p) == 0) {
            return 1;
        }
        ((DamageMsg*)payload)->bone = ModelFindBone(host->unkCC, lbl_804D3634);
        return SendMsg(host->id, 0x407, &payload);
    }
    case 0x7404: {
        RicoEventMsg* e = (RicoEventMsg*)data;
        MsgResult r;
        Rico* host;

        if (SendMsg(self->unkA8, 0x400, &r) == 0 || (host = (Rico*)r.p) == 0) {
            return 1;
        }
        RicoData* d = host->data;

        if (e->key == lbl_804D54D8[0] && (d->flags & 4)) {
            DamageMsg hit;

            if (!(d->flags & 0x20)) {
                ActorPlayAnim(host->id, 0xA372866F, e->sender);
            }
            SendAttachCommand(e->sender);
            memset(&hit, 0, sizeof(hit));
            hit.sender = e->sender;
            hit.amount = 5000.0f;
            hit.type = 0x6CA5F172;
            SendMsg(host->id, 0x407, &hit);
        }
        if (lbl_804D3630 != 0) {
            for (int i = 0; i < 18; i++) {
                if (e->key == lbl_804A29B8[i]) {
                    SendAttachCommand(e->sender);
                    int bone = ModelFindBone(host->unkCC, e->key);
                    Placement* mtx = fn_8003A1F0(host->unkCC, host->unkF0, ModelAnimate(host->unkCC, 0, 0));
                    fn_80158C3C(&mtx[bone].pos, 0x3BB8992E, -1, -1, -1, -1, -1);
                }
            }
        }
        return 1;
    }
    default:
        return ActorDefaultMsg((Actor*)obj, msg, data, arg);
    }
}

// The follow part of the condition block (actor + 0x270).
struct Follow {
    Vec3 dir;                  // 0x00: to the target
    Vec3 rot;                  // 0x0C: turn needed to face it
    u8 pad18[4];               // 0x18
    float unk1C;               // 0x1C
    u8 pad20[0x38 - 0x20];     // 0x20
    float unk38;               // 0x38
    float unk3C;               // 0x3C
    float yaw;                 // 0x40
};

// Refreshes the follow block: direction and turn angles to the target, and the current turn limits.
extern "C" int fn_8025EAAC(Rico* a) {
    if (a == 0) {
        return 0;
    }
    float x = a->pos[0];
    float y = a->pos[1];
    float z = a->pos[2];
    Follow* f = (Follow*)a->cond;
    Vec3 angles;
    Vec3 target;

    fn_800BB8B8(a, &target);
    f->dir.x = target.x - x;
    f->dir.y = target.y - y;
    f->dir.z = target.z - z;
    if (f->yaw > 180.0f) {
        f->yaw -= 360.0f;
    }
    if (f->yaw <= -180.0f) {
        f->yaw += 360.0f;
    }
    f->yaw = f->yaw < -108.0f ? -108.0f : (f->yaw > 108.0f ? 108.0f : f->yaw);
    if (MemFlagIsSet(f, 4) != 0) {
        FollowGetTargetPos(f, &target);
    }
    target.x -= x;
    target.y -= y;
    target.z -= z;
    float ax = __fabsf(target.x);
    float ay = __fabsf(target.y);
    float az = __fabsf(target.z);

    // The zero test of the shared vector helpers (game/vecnorm.h).
    if ((ax > 1.1920929e-07f) + (ay > 1.1920929e-07f) + (az > 1.1920929e-07f)) {
        fn_8016D440(&angles, &target);
        Vec3Set(&f->rot, angles.z - a->euler.z, angles.x - a->euler.x, 0.0f);
        EulerNormalize(&f->rot, &f->rot);
    } else {
        Vec3Set(&f->rot, 0.0f, -a->euler.x, 0.0f);
    }
    if (MemFlagIsSet(f, 4) == 0) {
        f->rot.x = -a->euler.x;
    }
    f->unk3C = a->info->unkF4[a->unk288];
    f->unk38 = a->info->unkF0;
    f->unk1C = a->info->unkE4[a->unk288];
    return 1;
}
