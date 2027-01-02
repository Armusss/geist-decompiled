// u_802C30A4.cpp: the final boss actor (0x802C30A4-0x802C8900).
// Message handler, damage handling ("finalboss_hearthit" / "parthit" / "stunhit"), attack states and
// part animation of the final boss.  Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"
#include "game/string.h"
#include "game/bufarray.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef short s16;

#define NULL 0

// From a shared header: names of the ghost actions (the table itself is unused here). It opens this
// file's string pool at 0x8034BE98; "\n" (0x8034BEE0) and "Blur Hit" follow.
struct BossActionEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

static BossActionEntry sActions[9] = {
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

struct Boss;

// The pointer list of a shared header (vtable 0x803BA0E0, destructor 0x80201FC0, both emitted by FearMap2.c);
// its base is BufferArray<void*> (vtable 0x8039B708).
class ObjList : public BufferArray<void*> {
public:
    ObjList() {}
    virtual ~ObjList();
};


// Per-boss behaviour state (reached through Boss::state).
struct BossState {
    int type;               // 0x00
    int next;               // 0x04
    int anim;               // 0x08
    float partHp[4];        // 0x0C: arm / leg part health
    float heartHp;          // 0x1C
    float partFlash[4];     // 0x20
    float heartFlash;       // 0x30
    int hitPart;            // 0x34
    float hitTimer;         // 0x38
    float fade;             // 0x3C
    float fade2;            // 0x40

    int mode;               // 0x44
    int slots[4];           // 0x48
    int phaseAngle;         // 0x58
    ObjList list;           // 0x5C
    float maxFloat70;       // 0x70
    float shotDelay;        // 0x74
    int shotState;          // 0x78
    float stunHp;           // 0x7C
    int attackA;            // 0x80
    float attackB;          // 0x84: delay between ring attacks
    float attackC;          // 0x88
    int hitIds[4];          // 0x8C
    float hitTimers[4];     // 0x9C
};

// One row of the boss state table (24 bytes).
struct BossStateOps {
    u32 hash;                               // 0x00
    int (*enter)(Boss* b);                  // 0x04
    int (*canLeave)(Boss* b, int next);     // 0x08
    int (*update)(Boss* b);                 // 0x0C
    void* unk10;                            // 0x10
    const char* name;                       // 0x14
};

struct BossCfg {
    u8 pad00[8];
    float unk08;            // 0x08: turn angle limit
    u8 pad0C[0x30 - 0x0C];
    int maxHealth;          // 0x30
    u8 pad34[0xC4 - 0x34];
    float unkC4;            // 0xC4
};

// The boss actor.
struct Boss {
    u8 pad00[0x24];
    int ipos[3];            // 0x024: position in whole units
    u8 pad30[8];
    int handle;             // 0x038
    u8 pad3C[0x48];
    Vec3 pos;               // 0x084
    u8 pad90[0x34];
    BossCfg* cfg;           // 0x0C4
    u8 pad0C8[4];
    int model;              // 0x0CC
    int skin;               // 0x0D0
    int anim;               // 0x0D4
    u8 pad0D8[0x18];
    int bone;               // 0x0F0
    u8 pad0F4[0x40];
    BossState* state;       // 0x134
    float dt;               // 0x138
    float lastDamage;       // 0x13C
    u8 pad140[0x100];
    Vec3 velocity;          // 0x240
    Vec3 turn;              // 0x24C: x yaw, z pitch (y unused here)
    float unk258;           // 0x258
    u8 pad25C[0x14];
    u8 flags270[0xC];       // 0x270: condition bits
    float unk27C;           // 0x27C
    u8 pad280[4];
    float unk284;           // 0x284
    u8 pad288[0x2B0 - 0x288];
    float unk2B0;           // 0x2B0
    u8 pad2B4[0x8F8 - 0x2B4];
    int phase;              // 0x8F8
    float phaseTimer;       // 0x8FC
    u8 pad900[4];
    float health;           // 0x904
};

struct BossMsg {
    Boss* boss;             // 0x00
    int* arg1;              // 0x04
    int flags;              // 0x08
    int dmg;                // 0x0C
    int hitIndex;           // 0x10
    int p14;                // 0x14
    int p18;                // 0x18
    int model1C;            // 0x1C
    int other20;            // 0x20
    u8 pad24[0x1C];
    int hitNode;            // 0x40
};

// Model node and animation ids of the boss parts (0x803C4DF0), filled by BossInit.
static int sPartNodesA[4] = {-1};
static int sPartNodesB[4] = {-1};
static int sPartNodesC[4] = {-1};     // the second part set
static int sPartNodesD[16] = {-1};
extern int lbl_804D3AB4;
extern int lbl_804D3AC0;
extern int lbl_804D3ACC;
extern int lbl_804D57B4;
extern int lbl_804D3A10;
extern float lbl_804D3A14;
extern float lbl_804D3A08;
extern float lbl_804D39F4;
extern float lbl_804D39F8;
extern float lbl_804D39FC;

int ModelAnimate(int model, char* bone, int b);
int ModelBoneHitSweep(int from, int to, int model, int c, int* d, int* e, Vec3* point, Vec3* normal, unsigned int* flags, int* hit);
struct Skin;
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
void TextureLoad(s16* ids, int n);
void ModelLoadIds(s16* ids, int n);
int fn_8007EF48(int a, int b, const char* c, int d, int e, int f, int g, int h, int i, int j);
void SetGlobalFloat8006DB74(float v);
extern "C" {
Mtx34* fn_8003A1F0(int model, int pose, int map);
int fn_800AFD20(Boss* b);
int fn_800BA84C(int i);
void fn_8003F15C(int model, Mtx34* bones, int count, void* lights, int params, float alpha);
void fn_8000F550(void* ids, int n);
extern "C" void fn_8028C188(Buffer* self, char* text, int size);
int FxStart(int a, int b, int c);
int SendMsg(int to, int msg, void* data);
void* memset(void* p, int c, u32 n);
}
int FxFind(const char* name);
int MemFlagIsSet(void* set, int i);
int HasCondition(void* set, int i);
int ConditionSetBit(void* set, int i, int v);
int AssetFind(u32 a, u32 b);
int GetPlayer(void);
void ModelNodeSetup(int model, int id, int a, int b);
int ModelNodeLookup(int model, int node);
extern "C" double __fabs(double);
extern "C" float sqrtf(float);
float __fabsf(float x);
int BossSetupHit(BossMsg* m);
void BossPartInit(Boss* b);
void BossHitFeedback(BossMsg* m);

extern "C" {
void fn_8009F7A8(Mtx34* out, const Vec3* dir);
void fn_800E1098(Vec3* out, const Vec3* in, float length);
Boss* fn_800C7E80(struct SpawnDesc* desc);
}
void MtxGetEuler(Vec3* out, const Mtx34* m);

void VFree(void* p);
extern "C" {
int fn_8016EEF4(int fx);
}
void ConditionUpdateBit(void* set, int i, int v);
int BossEnterIdleBase(Boss* b);
int BossEnterRun(Boss* b);
int BossEnterWalk(Boss* b);
int BossEnterMove(Boss* b);
int BossEnterPhaseOut(Boss* b);
int BossEnterIdle(Boss* b);
int BossEnterStun(Boss* b);
int BossEnterAttackA(Boss* b);
int BossEnterAttackB(Boss* b);
int BossEnterHurt(Boss* b);
int BossEnterDie(Boss* b);
int BossEnterDeath(Boss* b);
int BossPickMove(Boss* b);
int BossUpdateWalk(Boss* b);
int BossUpdateAndReturn(Boss* b);
int BossUpdateIdle(Boss* b);
int BossHitTick(Boss* b);
int BossIdleNext(Boss* b);
int BossStunTick(Boss* b);
int BossFadeTick(Boss* b);
int BossSetNext(Boss* b, int next);
int BossEnterState(Boss* b, int next);
int BossReturnZero(void);
int BossOnHurt(int msg, Boss* b);

// Boss state table: hash, enter, leave check, update, hurt handler, name (all empty).
BossStateOps lbl_803C4E60[16] = {
    { 0x3333CFE5, BossEnterIdleBase, BossSetNext, BossPickMove, (void*)BossOnHurt, "" },
    { 0x27787D, BossEnterRun, BossSetNext, BossUpdateWalk, (void*)BossOnHurt, "" },
    { 0x20EE36, BossEnterWalk, BossEnterState, BossUpdateAndReturn, (void*)BossOnHurt, "" },
    { 0x132F047B, BossEnterMove, BossEnterState, BossUpdateIdle, (void*)BossOnHurt, "" },
    { 0x703BA8FD, BossEnterPhaseOut, BossEnterState, BossHitTick, (void*)BossOnHurt, "" },
    { 0xBAC4B348, BossEnterIdle, BossSetNext, BossIdleNext, (void*)BossOnHurt, "" },
    { 0x97398E56, BossEnterStun, BossEnterState, BossStunTick, (void*)BossOnHurt, "" },
    { 0x756FCDC6, BossEnterAttackA, BossEnterState, BossUpdateAndReturn, (void*)BossOnHurt, "" },
    { 0x756FCDC6, BossEnterAttackB, BossEnterState, BossUpdateAndReturn, (void*)BossOnHurt, "" },
    { 0xB2021879, BossEnterHurt, BossEnterState, BossUpdateAndReturn, (void*)BossOnHurt, "" },
    { 0x3E7CF0D, BossEnterDie, BossEnterState, BossFadeTick, (void*)BossOnHurt, "" },
    { 0x1FF464, BossEnterDeath, BossEnterState, (int (*)(Boss*))BossReturnZero, 0, "" },
};
extern float lbl_804D3A48;
extern int lbl_804D3A54;
extern int lbl_804D3A58;
extern int lbl_804D3A5C;
extern float lbl_804D3A60;
extern float lbl_804D57A8, lbl_804D57AC;

extern int lbl_804D3A9C, lbl_804D3AA0, lbl_804D3AA4, lbl_804D3AA8, lbl_804D3AAC, lbl_804D3AB0;
extern int lbl_804D3AB8, lbl_804D3ABC, lbl_804D3AC4, lbl_804D3AC8;
extern int lbl_804D57B0, lbl_804D57B8, lbl_804D57BC, lbl_804D57C0;
extern float lbl_804D3A64, lbl_804D3A68;
extern "C" {
void* VAlloc(int size);
void fn_80090634(int anim, int a, int b, int c);
int rand(void);
float fn_8008E5CC(int anim, int slot);
void fn_80037EC0(u32 handle, int texture, int set, u8 r, u8 g, u8 b, u8 a);
void fn_800381F8(int model, int a, int r, int g, int b, int al);
void fn_800CDD10(void);
}
extern int lbl_804D39F0;
void BossRefreshStates(Boss* b);
void BossUpdateParts(Boss* b, BossState* s);
void BossPartInit(Boss* b);

extern "C" {
float fn_800A127C(float a);
float fn_800A1418(float a);
}
int ModelFindBone(int model, int node);
extern float lbl_804D3A04;
extern float lbl_804D3A18;

static inline int MinByte(int v) {
    return (v > 0xFF) ? 0xFF : v;
}

static inline int ClampByte(int v) {
    return (v < 0) ? 0 : MinByte(v);
}

// Retail repeats this clamp in both fade branches of BossFadeTick.
static inline float Clamp01(float v) {
    return (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
}

// Flash fraction for a hit-flash timer (0 = no flash, 1 = full).
static inline float FlashFrac(float t) {
    return t < lbl_804D3A18 ? t / lbl_804D3A18
                            : (t > lbl_804D3A14 - lbl_804D3A18 ? (lbl_804D3A14 - t) / lbl_804D3A18 : 1.0f);
}

extern "C" {
void fn_80090974(int anim, int b, int c, float a, int d, int e, int f);
int fn_8016325C(void* p);
int fn_8008DE4C(int anim, int a, int b, int c);
void fn_8008F230(int anim, int a, int b, float f);
int fn_800A1BC8(int a, int b, int c, int d, int e);
void fn_800913EC(int anim, void* b, float a);
void fn_80211A84(void);
}
int ActorPlayAnim(int to, u32 msg, int from);
void RangeResetFields(void* p);
void RangeResetPending(void* set);
extern float lbl_804DAEA4;
extern const float lbl_804DAEA8;

extern "C" {
void fn_8008F4E8(int anim, int a);
void fn_8008F4EC(int anim, int a);
void fn_8008F378(int anim);
int fn_8008E7D0(int anim);
}
int AnimBankGetSetCount(int a, int b, int c);
int Rand(void);
extern float lbl_804DAE6C;
extern const float lbl_804DAE2C;
extern float lbl_804D3A00;

// Starts the current state's animation, picking variant `pick` (or a random one if out of range).
static inline void BossPlayStateAnim(Boss* b, int pick, bool randomize) {
    if (b != NULL) {
        BossState* s = b->state;
        int count;
        if (HasCondition(&b->flags270, 0xC) != 0) {
            ConditionSetBit(&b->flags270, 0xC, 0);
            ConditionSetBit(&b->flags270, 0xE, 1);
            fn_8008F4E8(*(int*)((u8*)b + 0xD4), 0);
            fn_8008F378(*(int*)((u8*)b + 0xD4));
            fn_8008F4EC(*(int*)((u8*)b + 0xD4), 0);
        }
        count = AnimBankGetSetCount(*(int*)((u8*)b->cfg + 0x14), *(int*)((u8*)b->cfg + 0x1C), lbl_803C4E60[s->type].hash);
        if (count != 0) {
            int idx;
            if (randomize || pick < 0 || pick >= count) {
                pick = Rand() % count;
            }
            idx = fn_800A1BC8(*(int*)((u8*)b->cfg + 0x14), *(int*)((u8*)b->cfg + 0x1C), lbl_803C4E60[s->type].hash, pick, 0);
            if (fn_8008E7D0(idx) != 0) {
                ConditionSetBit(&b->flags270, 0x1C, 0);
                if (HasCondition(&b->flags270, 0xE) != 0) {
                    ConditionSetBit(&b->flags270, 0xE, 0);
                    fn_8008F230(*(int*)((u8*)b + 0xD4), 0, 0, 0.0f);
                } else {
                    fn_8008F230(*(int*)((u8*)b + 0xD4), 0, 1, lbl_804DAE6C);
                }
                fn_80090974(*(int*)((u8*)b + 0xD4), 0, idx, lbl_804DAE2C, 9, (int)lbl_803C4E60[s->type].unk10,
                            (int)b);
                s->anim = idx;
            }
        }
    }
}

extern float lbl_804D3A0C;
extern float lbl_804D3A44;
extern float lbl_804DAEAC;
extern const float lbl_804DAEB0;
extern const float lbl_804DAEB4;

extern "C" {
int fn_802D1640(Boss* owner, Vec3* pos, float rStart, float rEnd, u32 hash, float f84, u32 mask, float growTime,
                float delay, float width, float spin, float rise, int flag, float low, float high, float fB4);
}
extern int lbl_804D3A3C;
extern int lbl_804D3A40;
extern float lbl_804D3A1C, lbl_804D3A20, lbl_804D3A24, lbl_804D3A28, lbl_804D3A2C, lbl_804D3A30, lbl_804D3A34;
extern float lbl_804D3A4C, lbl_804D3A50;

extern "C" {
void fn_801BE4B8(Boss* b);
int fn_8008E964(int anim);
int fn_8008EA9C(int anim, int a);
float fn_800CC2D0(Boss* b, int a, int c, int d);
void fn_800A0168(void* a, void* b);
void fn_800A0030(void* out, void* a, void* b);
}
struct Actor;
void ActorGetMatrix(Mtx34* m, const Actor* a);
void Vec3Set(Vec3* v, float x, float y, float z);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void MtxGetEuler(Vec3* out, const Mtx34* m);
void ModelSetMatrix(int model, Mtx34* m, char* bone);
void EulerNormalize(Vec3* a, Vec3* b);
void BoneGetMatrix(Mtx34* m, void* b);
int AnimApply(int anim, char* bone, int a, int b);
extern float lbl_804DAEC0;

// Message handler of the final boss actor.
static inline void CopyLine(Buffer* out, const char* text)
{
    String name(text);
    String separator("\n");
    const String& line = name + separator;

    fn_8028C188(out, line.mData, line.mLength);
}

// Message 0x41D: 0x042E653B puts a node into the first free slot, or clears the slots (-1).
static inline int BossCommand(BossMsg* m) {
    BossState* s = m->boss->state;
    switch ((int)m->arg1) {
    case 0x42E653B:
        if (m->dmg == -1) {
            memset(s->slots, -1, 0x10);
        } else {
            for (int i = 0; i < 4; i++) {
                if (s->slots[i] == -1) {
                    s->slots[i] = m->dmg;
                    s->phaseAngle = 0;
                    break;
                }
            }
        }
        return 1;
    default:
        return 0;
    }
}

static inline int BossDraw(BossMsg* m) {
    int* draw;       // the message's colour block
    Skin* skin;
    Boss* b = m->boss;
    BossState* s = b->state;
    float v = 1.0f;
    b->lastDamage = 0.0f;
    int model = fn_800AFD20(b);
    Mtx34* a = fn_8003A1F0(model, b->bone, ModelAnimate(b->model, 0, 0));
    draw = &m->hitIndex;
    skin = (Skin*)draw;
    if (s->mode % 2 != 0) {
        skin = SkinBlendTint((Skin*)draw, 0, 0, 0, 1.0f);
    }
    if (b->phase == 6) {
        float total = (float)fn_800BA84C(9);
        v = (total - b->phaseTimer) / total;
        v = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
        if (v == 0.0f)
            return 1;
    }
    fn_8003F15C(model, a, b->skin, skin, 0, v);
    return 1;
}

int BossMsgHandler(int msg, BossMsg* m) {
    switch (msg) {
    case 0x41E: {
        BossState* s = m->boss->state;
        switch ((int)m->arg1) {
        case (int)0xAD8576FA: {
            CopyLine((Buffer*)((int*)m + 3), lbl_803C4E60[s->type].name);
            return 0;
        }
        default:
            return 0;
        }
    }
    case 0x41D:
        return BossCommand(m);
    case 1: {
        Boss* b = m->boss;
        if (b->state->type != 5)
            return 0;
        if ((m->flags & 0x8000000) != 0)
            return 0xFFF0BDC1;
        if (HasCondition(&b->flags270, 2) != 0)
            return 0xFFF0BDC1;
        if (HasCondition(&b->flags270, 3) != 0 && (u8*)m->other20 != NULL &&
            (int)(*(u32*)((u8*)m->other20 + 0x38) >> 24) == 0x13)
            return 0xFFF0BDC1;
        m->model1C = b->model;
        if ((m->flags & 0x20000000) != 0)
            return 1;
        {
            Mtx34* c = fn_8003A1F0(b->model, b->bone, ModelAnimate(b->model, 0, 0));
            int* box = m->arg1;
            unsigned int tmp;
            Vec3 normal;
            Vec3 out;
            Vec3 hi;
            Vec3 lo;
            lo.x = (float)box[0];
            lo.y = (float)box[1];
            lo.z = (float)box[2];
            hi.x = (float)box[3];
            hi.y = (float)box[4];
            hi.z = (float)box[5];
            if (ModelBoneHitSweep((int)&lo, (int)&hi, b->model, (int)c, &m->p14, &m->p18, &out, &normal, &tmp,
                                  &m->hitIndex) != 0) {
                ((int*)m)[12] = (int)out.x;
                ((int*)m)[13] = (int)out.y;
                ((int*)m)[14] = (int)out.z;
                ((int*)m)[15] = (int)(4096.0f * normal.x);
                ((int*)m)[16] = (int)(4096.0f * normal.y);
                ((int*)m)[17] = (int)(4096.0f * normal.z);
                return 1;
            }
            return 0xFFF0BDC1;
        }
    }
    case 4:
        return 0xFFF0BDC1;
    case 0x407:
        return BossSetupHit(m);
    case 0:
        return BossDraw(m);
    case 0xC14:
        switch (m->dmg) {
        case 0x7BDA2B92:
            fn_8007EF48(-1, 0, "Blur Hit", 0, 0, 0, 0, 0, 0, 0);
            return 1;
        default:
            return 0;
        }
    case 0xC00:
        if ((int)m->arg1 != 0)
            BossPartInit(m->boss);
        return 0;
    case 6: {
        s16 ids[2];
        s16 one[1];
        ids[0] = AssetFind(0xF2E2BEB8, 0x415E24EA);
        ids[1] = AssetFind(0xF2E2BEB8, 0x929869B8);
        one[0] = (s16)lbl_804D3AC0;
        if ((int)m->arg1 != 0) {
            TextureLoad(ids, 2);
            ModelLoadIds(one, 1);
        } else {
            fn_8000F550(ids, 2);
            ModelLoadIds(one, 1);
        }
        return 0;
    }
    }
    return 0;
}

// Applies a hit message to the boss: heart, parts and stun damage; plays hit sounds.
// Sends one setting, named by its hash, to `target` (message 0x41D; same helper as in u_8013CA38). Retail repeats
// this block 19 times in BossUpdate, with the value worked out before the message's String is built.
static inline void BossSendSetting(int target, u32 hash, int value) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(target, 0x41D, &q);
}

int BossSetupHit(BossMsg* m) {
    Boss* b = m->boss;
    BossState* s = b->state;
    int node = ModelNodeLookup(b->model, m->hitNode);
    switch (m->p14) {
    case 0x403548D0:
        if (MemFlagIsSet(&b->flags270, 10) == 0) {
            int i;
            if (node == lbl_804D3AB4) {
                for (i = 0; i < 4; i++) {
                    if (s->partHp[i] > 0.0f)
                        return 1;
                }
                if (s->heartHp <= 0.0f)
                    return 1;
                {
                    s->heartHp -= 1.0f;
                    *(float*)&m->dmg = (0.34f * (float)b->cfg->maxHealth) / (float)lbl_804D3A10;
                    *(float*)&m->dmg *= 0.01f * (float)fn_800BA84C(6);
                    b->health -= *(float*)&m->dmg;
                    s->heartFlash = lbl_804D3A14;
                    FxStart(FxFind("finalboss_hearthit"), 0, 0);
                    if (s->heartHp <= 0.0f || b->health <= 0.0f) {
                        ConditionSetBit(&b->flags270, 4, 1);
                        if (b->health <= 0.0f) {
                            if (b->phase != 4 && b->phase != 6 && HasCondition(&b->flags270, 9) == 0 &&
                                HasCondition(&b->flags270, 10) == 0)
                                ConditionSetBit(&b->flags270, 9, 1);
                            BossSendSetting(*(int*)(GetPlayer() + 0x38), 0xAA24D309, 0);
                        }
                    }
                    BossHitFeedback(m);
                    return 1;
                }
            } else {
                for (i = 0; i < 4; i++) {
                    if (node == sPartNodesC[i]) {
                        if (s->partHp[i] <= 0.0f)
                            return 1;
                        FxStart(FxFind("finalboss_parthit"), 0, 0);
                        *(float*)&m->dmg *= 0.01f * (float)fn_800BA84C(6);
                        s->partHp[i] -= *(float*)&m->dmg;
                        s->partFlash[i] = lbl_804D3A14;
                        s->hitPart = i;
                        if (b->health < 0.4f * (float)b->cfg->maxHealth)
                            s->hitTimer = lbl_804D39FC;
                        else if (b->health < 0.7f * (float)b->cfg->maxHealth)
                            s->hitTimer = lbl_804D39F8;
                        else
                            s->hitTimer = lbl_804D39F4;
                        if (s->partHp[i] <= 0.0f) {
                            int any = 0;
                            ConditionSetBit(&b->flags270, 4, 1);
                            for (int k = 0; k < 4; k++) {
                                if (s->partHp[k] > 0.0f) {
                                    any = 1;
                                    break;
                                }
                            }
                            if (!any) {
                                ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0xFE64CE60), 0, 1);
                                ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0xFE64CF1A), 0, 1);
                                ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0x20FA84FF), 0, 1);
                                ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0x20FA85B9), 0, 1);
                                if (lbl_804D3ACC == -1)
                                    lbl_804D3ACC = FxStart(lbl_804D57B4, 0, 0);
                            }
                        }
                        BossHitFeedback(m);
                        return 1;
                    }
                }
                return 1;
            }
        } else {
            s->stunHp -= *(float*)&m->dmg;
            s->mode = 6;
            FxStart(FxFind("finalboss_stunhit"), 0, 0);
            BossHitFeedback(m);
            if (s->stunHp <= 0.0f) {
                s->stunHp = lbl_804D3A08;
                ConditionSetBit(&b->flags270, 5, 1);
                BossSendSetting(*(int*)(GetPlayer() + 0x38), 0xAA24D309, 0);
                s->attackA = 0;
            }
        }
        break;
    }
    return 1;
}

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the whole
// unit matches.
static inline void BossVecNormalize(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        float inv = 1.0f / sqrtf(src->x * src->x + src->y * src->y + src->z * src->z);
        dst->x = src->x * inv;
        dst->y = src->y * inv;
        dst->z = src->z * inv;
    }
}

// Description of an actor to spawn (0x38 bytes).
struct SpawnDesc {
    Vec3 pos;       // 0x00
    Vec3 rot;       // 0x0C
    int unk18;      // 0x18
    int unk1C;      // 0x1C
    int unk20;      // 0x20
    int unk24;      // 0x24
    int unk28;      // 0x28
    u8 pad2C[0xC];
};

// Spawns the hit spark for the hit in `m`, and records it in the boss's hit-effect slots.
void BossHitFeedback(BossMsg* m) {
    BossState* s = m->boss->state;
    Boss* other = (Boss*)m->arg1;
    int slot = -1;
    float best = 999989.0f;
    SpawnDesc desc;
    Mtx34 look;
    Vec3 dir;

    int dx = other->ipos[0] - m->p18;
    int dy = other->ipos[1] - m->model1C;
    int dz = other->ipos[2] - m->other20;
    dir.x = (float)dx;
    dir.y = (float)dy;
    dir.z = (float)dz;
    BossVecNormalize(&dir, &dir);
    fn_8009F7A8(&look, &dir);
    desc.unk28 = -1;
    desc.unk1C = lbl_804D3AC0;
    desc.unk18 = 0;
    MtxGetEuler(&desc.rot, &look);
    desc.pos.x = (float)m->p18;
    desc.pos.y = (float)m->model1C;
    desc.pos.z = (float)m->other20;
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    fn_800E1098(&dir, &dir, 2000.0f);
    desc.pos.x += dir.x;
    desc.pos.y += dir.y;
    desc.pos.z += dir.z;
    Boss* spawned = fn_800C7E80(&desc);
    if (spawned != NULL) {
        BossSendSetting(spawned->handle, 0x6220F224, 1);
        for (int i = 0; i < 4; i++) {
            if (s->hitTimers[i] < best) {
                best = s->hitTimers[i];
                slot = i;
            }
        }
        if (slot != -1) {
            s->hitIds[slot] = spawned->handle;
            s->hitTimers[slot] = 800.0f;
        }
    }
}

struct BossTarget {
    u8 pad00[0x90];
    int model;              // 0x90
};
BossTarget* OwnerGetInfo(u32 id);
void ActorRender(Actor* a);
extern int lbl_803C4E20[16];    // node ids of the 16 burn steps
extern float lbl_804D3A38;
extern float lbl_804D3A6C, lbl_804D3A70, lbl_804D3A74, lbl_804D3A78, lbl_804D3A7C, lbl_804D3A80;
extern float lbl_804D3A84, lbl_804D3A88, lbl_804D3A8C, lbl_804D3A90, lbl_804D3A94, lbl_804D3A98;

// 0..1 (same helper as in u_80064FD4). Retail repeats it in every random pick of BossUpdate, each time loading the
// divisor after the rand call.
static inline float RandUnit() { return (float)rand() / 32767.0f; }

// Per-frame boss update: runs the state table callbacks, the burn marks, the quake cycle, the falling rings and the
// ring attacks, and counts the hit flash timers down.
int BossUpdate(void* owner) {
    if (owner == NULL) {
        return 0;
    }

    Boss* b = (Boss*)owner;
    BossState* s = b->state;
    int next;
    int i;

    if (HasCondition(&b->flags270, 0x1C) || fn_8008EA9C(b->anim, 0) == 0 || fn_8008EA9C(b->anim, 0) == 2) {
        if (!HasCondition(&b->flags270, 0xD) && !HasCondition(&b->flags270, 9) && !HasCondition(&b->flags270, 0xA) &&
            !HasCondition(&b->flags270, 0xB)) {
            lbl_803C4E60[s->type].enter(b);
        }
        if (HasCondition(&b->flags270, 0x1C) && fn_8008E964(b->anim)) {
            ActorPlayAnim(b->handle, 0xB2CB0AA4, b->handle);
        }
        if (HasCondition(&b->flags270, 0x1C) && HasCondition(&b->flags270, 0xD) && fn_8008E964(b->anim)) {
            ActorPlayAnim(b->handle, 0xB2CB0AA4, b->handle);
            ConditionSetBit(&b->flags270, 0x1C, 0);
            ConditionSetBit(&b->flags270, 0x1D, 1);
        }
    }
    next = lbl_803C4E60[s->type].update(b);
    if (next != s->type && lbl_803C4E60[s->type].canLeave(b, next)) {
        lbl_803C4E60[next].enter(b);
    }

    // Burn marks on the actors hit last: one of 16 nodes is shown, then the actor is released.
    for (i = 0; i < 4; i++) {
        if (s->hitTimers[i] > 0.0f) {
            BossTarget* target = OwnerGetInfo(s->hitIds[i]);
            float t;

            s->hitTimers[i] -= b->dt;
            t = s->hitTimers[i];
            if (t <= 0.0f) {
                ActorRender((Actor*)target);
                s->hitIds[i] = -1;
                s->hitTimers[i] = -1.0f;
            } else {
                ModelNodeSetup(target->model, lbl_804D3AC4, 0, 1);
                ModelNodeSetup(target->model, lbl_803C4E20[(int)(16.0f - 16.0f * (t / 800.0f))], 1, 0);
            }
        }
    }

    // Quake cycle (off, building up, shaking), stopped in the phase-out, death and hurt states.
    if (s->type != 4 && s->type != 5 && s->type != 6 && s->type != 7 && s->type != 8 && s->type != 9 && s->type != 10 &&
        s->type != 11) {
        Boss* player = (Boss*)GetPlayer();

        if (s->shotState == 2) {
            if ((s->shotDelay -= b->dt) < 0.0f) {
                BossSendSetting(player->handle, 0xAA24D309, 0);
                s->shotDelay = lbl_804D3A64 + (lbl_804D3A68 - lbl_804D3A64) * RandUnit();
                s->shotState = 0;
                if (lbl_804D3AC8 != -1) {
                    fn_8016EEF4(lbl_804D3AC8);
                    lbl_804D3AC8 = -1;
                }
            }
        } else if (s->shotState == 1) {
            if ((s->shotDelay -= b->dt) < 0.0f) {
                s->shotState++;
                s->shotDelay = lbl_804D3A84 + (lbl_804D3A88 - lbl_804D3A84) * RandUnit();
                BossSendSetting(player->handle, 0x3B99A50D, (int)s->shotDelay);
                BossSendSetting(player->handle, 0xAD6DA4DD, 0);
                BossSendSetting(player->handle, 0x7386CDEA, (int)lbl_804D3A8C);
                BossSendSetting(player->handle, 0x7386CCFC, (int)lbl_804D3A90);
                BossSendSetting(player->handle, 0xAD6DA4DD, (int)s->shotDelay);
                BossSendSetting(player->handle, 0x7386CDEA, (int)lbl_804D3A94);
                BossSendSetting(player->handle, 0x7386CCFC, (int)lbl_804D3A98);
            }
        } else {
            if ((s->shotDelay -= b->dt) < 0.0f) {
                s->shotState++;
                s->shotDelay = lbl_804D3A6C + (lbl_804D3A70 - lbl_804D3A6C) * RandUnit();
                BossSendSetting(player->handle, 0xAA24D309, 1);
                BossSendSetting(player->handle, 0x3B99A50D, (int)(100.0f + s->shotDelay));
                BossSendSetting(player->handle, 0xAD6DA4DD, 0);
                BossSendSetting(player->handle, 0x7386CDEA, (int)lbl_804D3A74);
                BossSendSetting(player->handle, 0x7386CCFC, (int)lbl_804D3A78);
                BossSendSetting(player->handle, 0xAD6DA4DD, (int)s->shotDelay);
                BossSendSetting(player->handle, 0x7386CDEA, (int)lbl_804D3A7C);
                BossSendSetting(player->handle, 0x7386CCFC, (int)lbl_804D3A80);
                if (lbl_804D3AC8 == -1) {
                    lbl_804D3AC8 = FxStart(lbl_804D57B0, 0, 0);
                }
            }
        }
    } else {
        Boss* player = (Boss*)GetPlayer();

        if (s->shotState != 0) {
            BossSendSetting(player->handle, 0xAA24D309, 0);
            s->shotDelay = lbl_804D3A64 + (lbl_804D3A68 - lbl_804D3A64) * RandUnit();
            s->shotState = 0;
        }
        if (lbl_804D3AC8 != -1) {
            fn_8016EEF4(lbl_804D3AC8);
            lbl_804D3AC8 = -1;
        }
    }

    // Drop the rings that are gone from the front of the list.
    Msg400 ring0;
    while (s->list.Count() != 0 && !SendMsg(*(int*)s->list.mUnk0C, 0x400, &ring0)) {
        s->list.Erase(s->list.mUnk0C, 4);
    }

    // Send the next ring down.
    s->maxFloat70 -= b->dt;
    if (s->maxFloat70 < 0.0f) {
        Vec3 pos;
        int mask[1];
        float speed;
        int first;
        int k;
        int ring;

        pos = b->pos;
        pos.z += lbl_804D3A1C;
        s->maxFloat70 = 1000.0f * (lbl_804D3A2C / lbl_804D3A30);
        mask[0] = 0;
        first = Rand() % 24;
        for (k = 0; k < lbl_804D3A3C; k++) {
            int bit = first + k;
    
            while (bit < 0) {
                bit += 24;
            }
            while (bit >= 24) {
                bit -= 24;
            }
            mask[bit / 32] |= 1 << (bit & 31);
        }
        speed = lbl_804D3A4C + (lbl_804D3A50 - lbl_804D3A4C) * RandUnit();
        if (Rand() % 2) {
            speed *= -1.0f;
        }
        ring = fn_802D1640(b, &pos, lbl_804D3A20, lbl_804D3A24, 0xF62EAC61, 3400.0f, mask[0], lbl_804D3A34, 0.0f,
                           lbl_804D3A28, speed, lbl_804D3A30, 1, b->pos.z + lbl_804D3A1C,
                           b->pos.z + lbl_804D3A1C + lbl_804D3A2C * (float)lbl_804D3A40, lbl_804D3A38);
        *(int*)s->list.Insert((char*)s->list.End(), 4) = ring;
        BossSendSetting((int)s->list.End()[-1], 0xCD52CF56, 1);
    }

    // Pending ring attacks: each sets off the ring closest to the player's height.
    if (s->attackA > 0) {
        s->attackC -= b->dt;
        if (s->attackC <= 0.0f) {
            Boss* player = (Boss*)GetPlayer();
            u32 n;
            int nearest = -1;
            int best = 0x7FFFFFFF;

            for (n = 0; n < s->list.Count(); n++) {
                Msg400 info;

                if (SendMsg((int)s->list[n], 0x400, &info) && info.state != 0) {
                    int dist = ((Boss*)info.actor)->ipos[2] - player->ipos[2];

                    if (__abs(dist) < best) {
                        nearest = n;
                        best = dist;
                    }
                }
            }
            if (nearest != -1) {
                BossSendSetting((int)s->list[nearest], 0x170B68B4, 0);
                ConditionSetBit(&b->flags270, 0x31, 0);
                FxStart(lbl_804D3AB8, 0, 0);
            }
            s->attackA--;
            s->attackC = s->attackB;
        }
    }

    if (s->mode > 0) {
        s->mode--;
    }
    if (s->heartFlash >= 0.0f) {
        s->heartFlash -= b->dt;
    }
    for (i = 0; i < 4; i++) {
        if (s->partFlash[i] >= 0.0f) {
            s->partFlash[i] -= b->dt;
        }
    }
    return 1;
}

// Frees the boss's behaviour state.
void BossFreeState(Boss* b) {
    *(int*)((u8*)b + 0x110) = 0;
    VFree(b->state);
    b->state = NULL;
}

// Installs the boss behaviour on actor `b` and resolves all the model node / effect ids it uses.
void BossInit(int unused, void* bArg) {
    BossState* s;
    if (bArg == NULL)
        return;
    Boss* b = (Boss*)bArg;
    *(void**)((u8*)b + 0x110) = (void*)BossUpdate;
    *(void**)((u8*)b + 0x118) = (void*)fn_800CDD10;
    s = new (VAlloc(sizeof(BossState))) BossState;
    if (s == NULL) {
        b->state = NULL;
    } else {
        s->type = 0;
        s->next = 0;
        s->shotDelay = lbl_804D3A64 + (lbl_804D3A68 - lbl_804D3A64) * RandUnit();
        s->stunHp = lbl_804D3A08;
        s->attackA = 0;
        s->attackC = 0.0f;
        s->attackB = 0.0f;
        s->mode = 0;
        s->hitIds[0] = -1;
        s->hitTimers[0] = -1.0f;
        s->hitIds[1] = -1;
        s->hitTimers[1] = -1.0f;
        s->hitIds[2] = -1;
        s->hitTimers[2] = -1.0f;
        s->hitIds[3] = -1;
        s->hitTimers[3] = -1.0f;
        memset(s->slots, -1, 0x10);
        lbl_804D3A9C = AssetFind(0xF1754BF2, 0x450B2BB);
        lbl_804D3AA0 = AssetFind(0xF1754BF2, 0x4A53FC1);
        lbl_804D3AA4 = AssetFind(0xF1754BF2, 0x930D5E58);
        lbl_804D3AA8 = AssetFind(0xF1754BF2, 0x8C73DFA9);
        lbl_804D3AAC = AssetFind(0xD9044CBB, 0xBF47ABB4);
        sPartNodesA[0] = AssetFind(0xD9044CBB, 0x25357BEE);
        sPartNodesA[1] = AssetFind(0xD9044CBB, 0x7E9E82);
        sPartNodesA[2] = AssetFind(0xD9044CBB, 0xB49CC4C1);
        sPartNodesA[3] = AssetFind(0xD9044CBB, 0x824BB112);
        sPartNodesB[0] = AssetFind(0xF1754BF2, 0x25357BEE);
        sPartNodesB[1] = AssetFind(0xF1754BF2, 0x7E9E82);
        sPartNodesB[2] = AssetFind(0xF1754BF2, 0xB49CC4C1);
        sPartNodesB[3] = AssetFind(0xF1754BF2, 0x824BB112);
        sPartNodesC[0] = AssetFind(0xD9044CBB, 0x25357BEE);
        sPartNodesC[1] = AssetFind(0xD9044CBB, 0x7E9E82);
        sPartNodesC[2] = AssetFind(0xD9044CBB, 0xB49CC4C1);
        sPartNodesC[3] = AssetFind(0xD9044CBB, 0xB6135425);
        lbl_804D3AB0 = AssetFind(0xD9044CBB, 0x8FAF0157);
        lbl_804D3AB4 = AssetFind(0xD9044CBB, 0x3D36D22A);
        sPartNodesD[0] = AssetFind(0xD9044CBB, 0x81F567);
        sPartNodesD[1] = AssetFind(0xD9044CBB, 0x81F568);
        sPartNodesD[2] = AssetFind(0xD9044CBB, 0x81F569);
        sPartNodesD[3] = AssetFind(0xD9044CBB, 0x81F56A);
        sPartNodesD[4] = AssetFind(0xD9044CBB, 0x81F56B);
        sPartNodesD[5] = AssetFind(0xD9044CBB, 0x81F56C);
        sPartNodesD[6] = AssetFind(0xD9044CBB, 0x81F56D);
        sPartNodesD[7] = AssetFind(0xD9044CBB, 0x81F56E);
        sPartNodesD[8] = AssetFind(0xD9044CBB, 0x81F56F);
        sPartNodesD[9] = AssetFind(0xD9044CBB, 0x81F585);
        sPartNodesD[10] = AssetFind(0xD9044CBB, 0x81F586);
        sPartNodesD[11] = AssetFind(0xD9044CBB, 0x81F587);
        sPartNodesD[12] = AssetFind(0xD9044CBB, 0x81F588);
        sPartNodesD[13] = AssetFind(0xD9044CBB, 0x81F589);
        sPartNodesD[14] = AssetFind(0xD9044CBB, 0x81F58A);
        sPartNodesD[15] = AssetFind(0xD9044CBB, 0x81F58B);
        lbl_804D3AC4 = AssetFind(0xD9044CBB, 0x2DF40732);
        lbl_804D3AC0 = AssetFind(0x87DE5E6A, 0x1159B855);
        lbl_804D3AB8 = FxFind("demon_fire");
        lbl_804D3ABC = FxFind("demon_death");
        lbl_804D57B0 = FxFind("finalboss_wind");
        lbl_804D57B4 = FxFind("finalboss_heart");
        lbl_804D57B8 = FxFind("finalboss_phaseout");
        lbl_804D57BC = FxFind("finalboss_phasein");
        lbl_804D57C0 = FxFind("finalboss_pain");
        lbl_804D3AC8 = -1;
        lbl_804D3ACC = -1;
        b->state = s;
        BossPartInit(b);
        ConditionUpdateBit(&b->flags270, 10, 1);
        fn_80090634(*(int*)((u8*)b + 0xD4), 0, 0, 0);
        lbl_803C4E60[s->type].enter(b);
    }
}

// Hurt-type messages: picks the attack set from the remaining health.
int BossOnHurt(int msg, Boss* b) {
    if (b == NULL)
        return 0;
    BossState* s = b->state;
    switch (msg) {
    case 0x1B83833F:
        lbl_803C4E60[s->type].canLeave(b, s->next);
        lbl_803C4E60[s->next].enter(b);
        break;
    case -0xD44A5E9:
    case 0x20EE36:
    case 0x26E045:
    case 0x395E188C:
    case 0x3961ACD5:
        if (s->attackA == -1) {
            if (b->health > 0.8f * (float)b->cfg->maxHealth) {
                s->attackA = lbl_804D3A54;
                s->attackB = lbl_804D57A8;
                s->attackC = 0.0f;
            } else if (b->health > 0.5f * (float)b->cfg->maxHealth) {
                s->attackA = lbl_804D3A58;
                s->attackB = lbl_804D57AC;
                s->attackC = 0.0f;
            } else {
                s->attackA = lbl_804D3A5C;
                s->attackB = lbl_804D3A60;
                s->attackC = 0.0f;
            }
        }
        break;
    }
    return 1;
}

int BossEnterState(Boss* b, int next) {
    BossState* s = b->state;
    s->next = next;
    if (s->type == 6) {
        ConditionUpdateBit(&b->flags270, 10, 1);
        GetPlayer();
        SetGlobalFloat8006DB74(lbl_804D3A48);
        s->stunHp = lbl_804D3A08;
    }
    return 0;
}

int BossSetNext(Boss* b, int next) {
    b->state->next = next;
    ConditionSetBit(&b->flags270, 0, 0);
    return 1;
}

int BossReturnZero(void) {
    return 0;
}

// Per-frame update for the "dying" state: fades the body parts out.
int BossFadeTick(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (s->type == 10) {
        float t = fn_8008E5CC(*(int*)((u8*)b + 0xD4), 0);
        if (t < 0.1f) {
            s->fade = Clamp01(10.0f * t);
            int a = ClampByte((int)(s->fade * (float)(0xFF - lbl_804D39F0)));
            fn_80037EC0(b->model, lbl_804D3AAC, 1, 0xFF, 0xFF, 0xFF, a);
            BossUpdateParts(b, s);
        } else if (t > 0.8f) {
            s->fade = 1.0f - Clamp01(5.0f * (t - 0.8f));
            int a = ClampByte((int)(255.0f * s->fade));
            for (int i = 0; i < 4; i++)
                fn_80037EC0(b->model, sPartNodesA[i], 0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_80037EC0(b->model, lbl_804D3AB0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_80037EC0(b->model, lbl_804D3AAC, 0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_800381F8(b->model, 1, 0xFF, 0xFF, 0xFF, a & 0xFF);
        } else {
            s->fade = 1.0f;
            fn_80037EC0(b->model, lbl_804D3AAC, 1, 0xFF, 0xFF, 0xFF, 0xFF);
        }
    }
    b->phaseTimer = 0.0f;
    return s->type;
}

int BossUpdateAndReturn(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    BossUpdateParts(b, s);
    return s->type;
}

// Fade-out tick (state 6): hides the body as the animation advances.
int BossStunTick(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (s->type == 6) {
        float t = fn_8008E5CC(*(int*)((u8*)b + 0xD4), 0);
        s->fade = 1.0f - t;
        int a = ClampByte((int)(255.0f - s->fade * (float)(0xFF - lbl_804D39F0)));
        fn_80037EC0(b->model, lbl_804D3AAC, 1, 0xFF, 0xFF, 0xFF, a);
    }
    BossUpdateParts(b, s);
    return s->type;
}

// True while any of the four parts still has health.
static inline int BossAnyPartAlive(BossState* s) {
    for (int i = 0; i < 4; i++) {
        if (s->partHp[i] > 0.0f) {
            return 1;
        }
    }
    return 0;
}

// Chooses the next state while the boss is idle between attacks.
int BossIdleNext(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (HasCondition(&b->flags270, 4) != 0) {
        ConditionSetBit(&b->flags270, 4, 0);
        if (b->health <= 0.0f) {
            return 10;
        }
        if (s->heartHp <= 0.0f) {
            return 9;
        }
        if (BossAnyPartAlive(s)) {
            return 7;
        }
        return 8;
    }
    if (s->heartHp <= 0.0f) {
        return 6;
    }
    if (MemFlagIsSet(&b->flags270, 10) == 0) {
        s->hitTimer -= b->dt;
    }
    if (s->hitTimer <= 0.0f) {
        return 6;
    }
    BossUpdateParts(b, s);
    return s->type;
}

int BossHitTick(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (s->type == 4) {
        s->fade = fn_8008E5CC(*(int*)((u8*)b + 0xD4), 0);
        int a = ClampByte((int)(255.0f - s->fade * (float)(0xFF - lbl_804D39F0)));
        fn_80037EC0(b->model, lbl_804D3AAC, 1, 0xFF, 0xFF, 0xFF, a);
    }
    BossUpdateParts(b, s);
    if (b->health < 0.4f * (float)b->cfg->maxHealth) {
        s->hitTimer = lbl_804D39FC;
    } else {
        if (b->health < 0.7f * (float)b->cfg->maxHealth)
            s->hitTimer = lbl_804D39F8;
        else
            s->hitTimer = lbl_804D39F4;
    }
    return s->type;
}

// Tints the four parts and the heart: pulsing while armoured, red flash when hit.
void BossUpdateParts(Boss* b, BossState* s) {
    int i;
    int anyPart = 0;
    float pulseScale = s->hitTimer < lbl_804D3A04
        ? 14.0f * fn_800A127C(45.0f * ((lbl_804D3A04 - s->hitTimer) / lbl_804D3A04)) + 1.0f
        : 1.0f;
    s->fade2 = 360.0f * (0.001f * b->dt) * pulseScale + s->fade2;
    int pulse = ClampByte((int)(127.0f * (1.0f + fn_800A1418(s->fade2))));
    s->phaseAngle = (int)(10.0f * (360.0f * (0.001f * b->dt)) + (float)s->phaseAngle);
    for (i = 0; i < 4; i++) {
        int node = ModelFindBone(b->model, sPartNodesB[i]);
        int r;
        int g;
        int bl;
        int active = 0;
        if (s->slots[0] == node)
            active = 1;
        else if (s->slots[1] == node)
            active = 1;
        else if (s->slots[2] == node)
            active = 1;
        else if (s->slots[3] == node)
            active = 1;
        if (active) {
            r = ClampByte((int)(127.0f * (1.0f + fn_800A1418((float)s->phaseAngle))));
            g = 0;
            bl = 0;
        } else {
            if (s->partHp[i] > 0.0f) {
                r = g = bl = pulse;
                anyPart = 1;
            } else {
                r = g = bl = 0;
            }
            if (s->partFlash[i] >= 0.0f) {
                float f = FlashFrac(s->partFlash[i]);
                    int v = (int)(255.0f * f + (float)r * (1.0f - f));
                r = ClampByte(v);
                v = (int)((float)g * (1.0f - f));
                g = ClampByte(v);
                v = (int)((float)bl * (1.0f - f));
                bl = ClampByte(v);
            }
        }
        fn_80037EC0(b->model, sPartNodesA[i], 1, r, g, bl, 0xFF);
    }
    if (anyPart) {
        fn_80037EC0(b->model, lbl_804D3AB0, 1, 200, 200, 200, 0xFF);
    } else {
        int r;
        int g;
        int bl;
        if (s->heartHp > 0.0f) {
            r = g = bl = pulse;
        } else {
            r = g = bl = 0;
        }
        if (s->heartFlash >= 0.0f) {
            float f = FlashFrac(s->heartFlash);
            int v = (int)(255.0f * f + (float)r * (1.0f - f));
            r = ClampByte(v);
            v = (int)((float)g * (1.0f - f));
            g = ClampByte(v);
            v = (int)((float)bl * (1.0f - f));
            bl = ClampByte(v);
        }
        fn_80037EC0(b->model, lbl_804D3AB0, 1, r, g, bl, 0xFF);
    }
}

int BossUpdateIdle(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    return s->type;
}

int BossUpdateWalk(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (__fabsf(b->unk284) < 5.0f)
        return 0;
    return s->type;
}

// Picks the locomotion state from the input flags.
int BossPickMove(Boss* b) {
    BossState* s = b->state;
    BossRefreshStates(b);
    if (HasCondition(&b->flags270, 0x31) != 0) {
        return 3;
    }
    if (__fabsf(b->unk284) > lbl_804DAEA4) {
        return 1;
    }
    if (HasCondition(&b->flags270, 0x2E) != 0) {
        return 4;
    }
    if (fn_8016325C((u8*)b + 0x894) == 4) {
        return 2;
    }
    return s->type;
}

int BossEnterDeath(Boss* b) {
    BossState* s = b->state;
    s->type = 11;
    s->next = 11;
    b->phaseTimer = lbl_804DAEA8;
    fn_8008DE4C(*(int*)((u8*)b + 0xD4), 0, s->anim, 0x18);
    *(void**)((u8*)b + 0x10C) = (void*)RangeResetFields;
    b->phase = 6;
    if (HasCondition(&b->flags270, 10) == 0) {
        ConditionSetBit(&b->flags270, 10, 1);
        ActorPlayAnim(*(int*)((u8*)b + 0x38), 0xDC04E3D5, *(int*)((u8*)b + 0x38));
    }
    return 1;
}

int BossEnterDie(Boss* b) {
    BossState* s = b->state;
    int anim;
    s->type = 10;
    s->next = 11;
    ConditionSetBit(&b->flags270, 0xE, 1);
    fn_8008F230(*(int*)((u8*)b + 0xD4), 0, 1, 0.0f);
    *(int*)((u8*)b + 0x220) = 4;
    ConditionSetBit(&b->flags270, 0xD, 1);
    anim = fn_800A1BC8(*(int*)((u8*)b->cfg + 0x14), *(int*)((u8*)b->cfg + 0x1C), lbl_803C4E60[s->type].hash, 0, 0);
    fn_80090974(*(int*)((u8*)b + 0xD4), 0, anim, 1.0f, 0x58, (int)lbl_803C4E60[s->type].unk10, (int)b);
    s->anim = anim;
    RangeResetPending(&b->flags270);
    ConditionSetBit(&b->flags270, 0xC, 1);
    ConditionSetBit(&b->flags270, 0xD, 1);
    fn_800913EC(*(int*)((u8*)b + 0xD4), 0, 0.0f);
    if (lbl_804D3AC8 != -1) {
        fn_8016EEF4(lbl_804D3AC8);
        lbl_804D3AC8 = -1;
    }
    if (lbl_804D3ACC != -1) {
        fn_8016EEF4(lbl_804D3ACC);
        lbl_804D3ACC = -1;
    }
    FxStart(lbl_804D3ABC, 0, 0);
    return 1;
}

int BossEnterHurt(Boss* b) {
    BossState* s = b->state;
    s->type = 9;
    if (b->health > 0.0f)
        s->next = 5;
    else
        s->next = 10;
    BossPlayStateAnim(b, 0, true);
    if (lbl_804D3ACC != -1) {
        fn_8016EEF4(lbl_804D3ACC);
        lbl_804D3ACC = -1;
    }
    FxStart(lbl_804D57C0, 0, 0);
    return 1;
}

int BossEnterAttackB(Boss* b) {
    BossState* s = b->state;
    int pick;
    s->type = 8;
    s->next = 5;
    pick = s->hitPart;
    BossPlayStateAnim(b, pick, false);
    s->hitTimer = lbl_804D3A00;
    return 1;
}

int BossEnterAttackA(Boss* b) {
    BossState* s = b->state;
    int pick;
    s->type = 7;
    s->next = 5;
    pick = s->hitPart;
    BossPlayStateAnim(b, pick, false);
    if (b->health < 0.4f * (float)b->cfg->maxHealth) {
        s->hitTimer = lbl_804D39FC;
    } else {
        if (b->health < 0.7f * (float)b->cfg->maxHealth)
            s->hitTimer = lbl_804D39F8;
        else
            s->hitTimer = lbl_804D39F4;
    }
    return 1;
}

int BossEnterStun(Boss* b) {
    BossState* s = b->state;
    s->type = 6;
    s->next = 0;
    BossPlayStateAnim(b, 0, true);
    ConditionSetBit(&b->flags270, 0x2F, 0);
    BossPartInit(b);
    FxStart(lbl_804D57BC, 0, 0);
    if (lbl_804D3ACC != -1) {
        fn_8016EEF4(lbl_804D3ACC);
        lbl_804D3ACC = -1;
    }
    return 1;
}

int BossEnterIdle(Boss* b) {
    BossState* s = b->state;
    if (s->type != 5)
        ActorPlayAnim(*(int*)((u8*)b + 0x38), 0xBAC4B348, *(int*)((u8*)b + 0x38));
    s->type = 5;
    s->next = 5;
    BossPlayStateAnim(b, 0, true);
    s->fade = 1.0f;
    fn_80037EC0(b->model, lbl_804D3AAC, 1, 0xFF, 0xFF, 0xFF, lbl_804D39F0);
    return 1;
}

int BossEnterPhaseOut(Boss* b) {
    BossState* s = b->state;
    int i;
    s->type = 4;
    s->next = 5;
    BossPlayStateAnim(b, 0, true);
    ConditionSetBit(&b->flags270, 0x2F, 1);
    ConditionSetBit(&b->flags270, 0x2E, 0);
    ConditionSetBit(&b->flags270, 4, 0);
    ConditionUpdateBit(&b->flags270, 10, 0);
    s->partHp[0] = lbl_804D3A0C;
    s->partFlash[0] = -1.0f;
    s->partHp[1] = lbl_804D3A0C;
    s->partFlash[1] = -1.0f;
    s->partHp[2] = lbl_804D3A0C;
    s->partFlash[2] = -1.0f;
    s->partHp[3] = lbl_804D3A0C;
    s->partFlash[3] = -1.0f;
    s->heartHp = (float)lbl_804D3A10;
    s->heartFlash = -1.0f;
    s->fade2 = 0.0f;
    while ((u32)s->list.mLength >> 2 != 0) {
        BossSendSetting(*(int*)s->list.mUnk0C, 0x1FF464, 1);
        s->list.Erase(s->list.mUnk0C, 4);
    }
    GetPlayer();
    SetGlobalFloat8006DB74(lbl_804D3A44);
    s->maxFloat70 = lbl_804DAEAC;
    ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0xFE64CE60), 1, 1);
    ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0xFE64CF1A), 1, 1);
    ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0x20FA84FF), 1, 1);
    ModelNodeSetup(b->model, AssetFind(0xD9044CBB, 0x20FA85B9), 1, 1);
    FxStart(lbl_804D57B8, 0, 0);
    return 1;
}

int BossEnterMove(Boss* b) {
    BossState* s = b->state;
    int pick;
    s->type = 3;
    s->next = 0;
    if (b->health < lbl_804DAEB0 * (float)b->cfg->maxHealth) {
        pick = 2;
    } else {
        if (b->health < lbl_804DAEB4 * (float)b->cfg->maxHealth)
            pick = 1;
        else
            pick = 0;
    }
    s->attackA = -1;
    BossPlayStateAnim(b, pick, false);
    return 1;
}

int BossEnterWalk(Boss* b) {
    BossState* s = b->state;
    s->type = 2;
    s->next = 0;
    BossPlayStateAnim(b, 0, true);
    return 1;
}

int BossEnterRun(Boss* b) {
    BossState* s;
    if (b == NULL)
        return 0;
    s = b->state;
    s->type = 1;
    s->next = 1;
    BossPlayStateAnim(b, 0, true);
    return 1;
}

int BossEnterIdleBase(Boss* b) {
    BossState* s;
    if (b == NULL)
        return 0;
    s = b->state;
    s->type = 0;
    s->next = 0;
    BossPlayStateAnim(b, 0, true);
    s->fade = 0.0f;
    fn_80037EC0(b->model, lbl_804D3AAC, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    return 1;
}

// Rebuilds the boss's ring of orbiting effects (one set per heart segment).
void BossPartInit(Boss* b) {
    int i;
    BossState* s = b->state;
    while (s->list.Count() != 0) {
        BossSendSetting(*(int*)s->list.mUnk0C, 0x1FF464, 1);
        s->list.Erase(s->list.mUnk0C, 4);
    }
    for (i = 0; i < lbl_804D3A40; i++) {
        Vec3 pos;
        int mask[1];
        float speed;
        int first;
        int k;
        int fx;

        pos = b->pos;
        pos.z += lbl_804D3A2C * (float)i + lbl_804D3A1C;
        mask[0] = 0;
        first = Rand() % 24;
        for (k = 0; k < lbl_804D3A3C; k++) {
            int bit = first + k;
    
            while (bit < 0) {
                bit += 24;
            }
            while (bit >= 24) {
                bit -= 24;
            }
            mask[bit / 32] |= 1 << (bit & 31);
        }
        speed = lbl_804D3A4C + (lbl_804D3A50 - lbl_804D3A4C) * RandUnit();
        if (Rand() % 2) {
            speed *= -1.0f;
        }
        fx = fn_802D1640(b, &pos, lbl_804D3A20, lbl_804D3A24, 0xF62EAC61, 3400.0f, mask[0], lbl_804D3A34, 0.0f,
                           lbl_804D3A28, speed, lbl_804D3A30, 1, b->pos.z + lbl_804D3A1C,
                           b->pos.z + lbl_804D3A1C + lbl_804D3A2C * (float)lbl_804D3A40, lbl_804D3A38);
        *(int*)s->list.Insert((char*)s->list.End(), 4) = fx;
        BossSendSetting((int)s->list[i], 0xCD52CF56, 1);
    }
    s->maxFloat70 = 1000.0f * (lbl_804D3A2C / lbl_804D3A30);
}

// Moves the boss from the root-motion of its current animation and its pad input, and refreshes
// the model matrix.
// Bone transform record used by the boss model (position at +0x10).
struct BossBone {
    u8 pad00[0x10];
    Vec3 pos;
};

// Velocity from a frame's movement; retail repeats this block in two branches of BossRefreshStates.
static inline void BossSetVelocity(Boss* b, const Vec3* delta) {
    if (b->dt > 0.0f) {
        b->velocity = *delta;
        b->velocity.z = 0.0f;
        float inv = 1000.0f / b->dt;
        b->velocity.x *= inv;
        b->velocity.y *= inv;
        b->velocity.z *= inv;
    } else {
        b->velocity.x = 0.0f;
        b->velocity.y = 0.0f;
        b->velocity.z = 0.0f;
    }
}

static inline float MinF(float a, float b) {
    return a < b ? a : b;
}

static inline float MaxF(float a, float b) {
    return a > b ? a : b;
}

// The same helper as in u_801BF578 and u_80248FC8: retail keeps -limit in the register of the result.
static inline float ClampMotion(float value, float limit) {
    float lo = -limit;
    return value < lo ? lo : (value > limit ? limit : value);
}

void BossRefreshStates(Boss* b) {
    Mtx34 place;
    Mtx34 rot;
    Mtx34 rot2;
    Vec3 e;
    Vec3 delta;

    if ((BossBone*)b->bone == NULL)
        return;
    if (fn_8008E964(b->anim) == 0 && HasCondition(&b->flags270, 0xC) != 0)
        return;
    fn_801BE4B8(b);
    fn_800913EC(b->anim, &delta, b->dt);
    {
        int pose = ModelAnimate(b->model, (char*)b->bone, 1);
        AnimApply(b->anim, (char*)b->bone, pose, b->skin);
    }
    if (HasCondition(&b->flags270, 0xD) == 0 && HasCondition(&b->flags270, 0xC) == 0) {
        float ground = fn_800CC2D0(b, 0, 0, 0);
        if (-999999.0f != ground)
            b->pos.z = ground + ((BossBone*)b->bone)->pos.z;
        b->ipos[2] = (int)b->pos.z;
        Vec3& offset = ((BossBone*)b->bone)->pos;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        float in1 = b->unk284;
        float in2 = b->unk27C;
        float turn = b->cfg->unkC4;
        float turnYaw = 0.4f * turn;
        if (in1 > 1.1920929e-07f) {
            b->turn.z += MinF(turn * b->dt / 1000.0f, in1);
        } else if (in1 < -1.1920929e-07f) {
            b->turn.z += MaxF(-(turn * b->dt / 1000.0f), in1);
        }
        if (in2 > 1.1920929e-07f) {
            b->turn.x += MinF(turnYaw * b->dt / 1000.0f, in2);
        } else if (in2 < -1.1920929e-07f) {
            b->turn.x += MaxF(-(turnYaw * b->dt / 1000.0f), in2);
        }
        b->turn.x = ClampMotion(b->turn.x, b->cfg->unk08);
        if (__fabsf(in1) > 1.1920929e-07f)
            b->unk258 = b->unk2B0;
        if (HasCondition(&b->flags270, 0) != 0) {
            ActorGetMatrix(&rot, (Actor*)b);
            fn_800A0168(&rot, &rot);
            fn_800A0030(&delta, &rot, &delta);
            BossSetVelocity(b, &delta);
        }
        EulerNormalize(&b->turn, &b->turn);
        Vec3Set(&e, b->turn.z, 0.0f, 0.0f);
        EulerNormalize(&e, &e);
        MtxSetEuler(&place, &e);
        place.m[2][1] = (float)b->ipos[0];
        place.m[2][2] = (float)b->ipos[1];
        place.m[2][3] = (float)b->ipos[2];
        PlacementToMatrix((Mtx34*)b, (PlaceF*)&place);
        ActorGetMatrix(&rot, (Actor*)b);
        fn_800A0168(&rot, &rot);
        delta.y = 0.0f;
        delta.z = 0.0f;
        fn_800A0030(&delta, &rot, &delta);
        place.m[2][1] = delta.x + place.m[2][1];
        place.m[2][2] = delta.y + place.m[2][2];
        place.m[2][3] = delta.z + place.m[2][3];
        ModelSetMatrix(b->model, &place, (char*)b->bone);
    } else if (HasCondition(&b->flags270, 0xC) != 0) {
        fn_800CC2D0(b, 0, 0, 0);
        if (fn_8008EA9C(b->anim, 0) != 0) {
            if (HasCondition(&b->flags270, 0xC) != 0) {
                BoneGetMatrix(&place, (void*)b->bone);
                MtxGetEuler(&b->turn, &place);
                b->turn.z -= 90.0f;
                EulerNormalize(&b->turn, &b->turn);
                b->unk258 = 0.0f;
                PlacementToMatrix((Mtx34*)b, (PlaceF*)&place);
                b->pos = ((BossBone*)b->bone)->pos;
                Vec3& root = ((BossBone*)b->bone)->pos;
                b->ipos[0] = (int)root.x;
                b->ipos[1] = (int)root.y;
                b->ipos[2] = (int)root.z;
            } else {
                Vec3Set(&e, b->turn.z, 0.0f, 0.0f);
                EulerNormalize(&e, &e);
                MtxSetEuler(&place, &e);
                place.m[2][1] = (float)b->ipos[0];
                place.m[2][2] = (float)b->ipos[1];
                place.m[2][3] = (float)b->ipos[2];
                PlacementToMatrix((Mtx34*)b, (PlaceF*)&place);
            }
        }
        ModelSetMatrix(b->model, 0, (char*)b->bone);
    } else {
        b->turn.x = 0.0f;
        float ground = fn_800CC2D0(b, 0, 0, 0);
        if (-999999.0f != ground) {
            b->pos.z = ground + ((BossBone*)b->bone)->pos.z;
            ((BossBone*)b->bone)->pos.z = 0.0f;
        }
        b->ipos[2] = (int)b->pos.z;
        ActorGetMatrix(&rot2, (Actor*)b);
        fn_800A0168(&rot2, &rot2);
        fn_800A0030(&delta, &rot2, &delta);
        BossSetVelocity(b, &delta);
        Vec3Set(&e, b->turn.z, 0.0f, 0.0f);
        EulerNormalize(&e, &e);
        MtxSetEuler(&place, &e);
        place.m[2][1] = (float)b->ipos[0];
        place.m[2][2] = (float)b->ipos[1];
        place.m[2][3] = (float)b->ipos[2];
        PlacementToMatrix((Mtx34*)b, (PlaceF*)&place);
        ModelSetMatrix(b->model, &place, (char*)b->bone);
    }
}

void BossForward88E0(void) {
    fn_80211A84();
}
