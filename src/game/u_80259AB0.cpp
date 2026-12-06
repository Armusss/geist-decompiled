// u_80259AB0.cpp: the "hyd_rico" character AI (0x80259AB0-0x8025ECF8): a state machine whose states are
// enter / update callbacks taking the actor, plus the actor's message handler and init/destroy.
// Only the smaller state callbacks are drafted so far; every larger function is declared with a TODO.
// Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"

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
    u8 pad34[0x124 - 0x34];  // 0x34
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
struct MsgResult {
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
    u8 padD0[0xFC - 0xD0];     // 0xD0
    ActorFn unkFC;             // 0xFC
    u8 pad100[0x104 - 0x100];  // 0x100
    ActorFn update;            // 0x104
    u8 pad108[0x10C - 0x108];  // 0x108
    ActorFn msgHandler;        // 0x10C
    u8 pad110[0x130 - 0x110];  // 0x110
    RicoData* data;            // 0x130
    u8 pad134[0x138 - 0x134];  // 0x134
    float dt;                  // 0x138
    u8 pad13C[0x24C - 0x13C];  // 0x13C
    Vec3 euler;                // 0x24C
    float unk258;              // 0x258
    u8 pad25C[0x26C - 0x25C];  // 0x25C
    int unk26C;                // 0x26C
    u8 cond[0x288 - 0x270];    // 0x270 condition bits
    int unk288;                // 0x288
    u8 pad28C[0x2B0 - 0x28C];  // 0x28C
    float aimAngle;            // 0x2B0
    u8 pad2B4[0x5FC - 0x2B4];  // 0x2B4
    ActorFn unk5FC;            // 0x5FC
    ActorFn unk600;            // 0x600
    ActorFn unk604;            // 0x604
    u8 pad608[0x894 - 0x608];  // 0x608
    u8 beh[0x904 - 0x894];     // 0x894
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
extern "C" int fn_800B26B8(void);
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

void ActorGetMatrix(Mtx34* m, Actor* a);                        // 0x8009ED70
void MtxGetEuler(Vec3* rot, Mtx34* m);                          // 0x8009FB94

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

struct StateEntry {
    int (*enter)(Rico* a);
    int (*exit)(Rico* a);
    int (*update)(Rico* a);
    int (*check)(Rico* a);
};

// Retail .data/.rodata of this unit (not split yet): asset key tables and the state table. Retail reaches
// them from the unit data base lbl_803BF800 (+0xD8, +0x120, +0x218); symbols.txt lists each object.
extern u32 lbl_803BF8D8[18];
extern u32 lbl_803BF920[18];
extern StateEntry lbl_803BF968[];
extern u8 lbl_803BFA18[];
extern int lbl_804A2970[6][3];
extern int lbl_804A29B8[18];
extern int lbl_804D3634;
extern int lbl_804D3638;
extern int lbl_804D363C;
extern int lbl_804D54D8;
extern int lbl_804D54E4;
extern int lbl_804D54E8;
extern int lbl_804D54EC;
extern int lbl_804D54F0;
extern int lbl_804D54F4;
extern float lbl_804D366C;   // 20000
extern int lbl_804D3694;
extern float lbl_804D3640;   // sdata float globals
extern int lbl_804D3698;

// TODO (not drafted yet, 0x688 bytes at 0x80259AB0): actor message handler (cases 0, 0x400, 0x407, 0x41D, 0x7102)
extern "C" int fn_80259AB0(int msg, void* data);
// TODO (not drafted yet, 0x284 bytes at 0x8025A138): helper of the message handler
extern "C" void fn_8025A138();
// TODO (not drafted yet, 0x9D4 bytes at 0x8025A3BC): per-frame state selection
extern "C" void fn_8025A3BC();
// TODO (not drafted yet, 0x44C bytes at 0x8025AD90): per-frame update
extern "C" void fn_8025AD90();
// TODO (not drafted yet, 0xB00 bytes at 0x8025CCAC): state update with several sub-states
extern "C" int fn_8025CCAC(Rico* a);
// TODO (not drafted yet, 0x80C bytes at 0x8025D9E8): state update
extern "C" int fn_8025D9E8(Rico* a);
// TODO (not drafted yet, 0x2B8 bytes at 0x8025E7F4): per-frame helper
extern "C" int fn_8025E7F4(Rico* a);
// TODO (not drafted yet, 0x24C bytes at 0x8025EAAC): actor callback installed at +0x10C
extern "C" void fn_8025EAAC();

// Init: allocates the AI data block, resets every field, caches asset ids and spawns the helper object.
void RicoInit(Rico* a) {
    a->update = fn_8025AD90;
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
    a->msgHandler = fn_8025EAAC;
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
        obj->unk88 = lbl_803BFA18;
        obj->unkA8 = a->id;
    }
    for (int i = 0; i < 18; i++) {
        lbl_804A2970[i / 3][i % 3] = AssetFind(0xF1754BF2, lbl_803BF920[i]);
    }
    lbl_804D54E8 = AssetFind(0xF1754BF2, 0x751D97E5);
    lbl_804D54EC = AssetFind(0xF1754BF2, 0x751D97CB);
    lbl_804D54E4 = AssetFind(0xF1754BF2, 0x751D97C9);
    lbl_804D54F0 = AssetFind(0xF1754BF2, 0x751D97C8);
    lbl_804D54F4 = AssetFind(0xF1754BF2, 0x751D97CA);
    lbl_804D54D8 = AssetFind(0xF1754BF2, lbl_804D363C);
    for (int j = 0; j < 18; j++) {
        lbl_804A29B8[j] = AssetFind(0xF1754BF2, lbl_803BF8D8[j]);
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

int RicoEnterState2(Rico* a) {
    RicoData* d = a->data;
    ConditionUpdateBit(a->cond, 4, 1);
    ConditionUpdateBit(a->cond, 3, 0);
    ConditionSetBit(a->cond, 6, 0);
    ConditionUpdateBit(a->cond, 0x25, 0);
    d->unk84 = 0.0f;
    d->unk50 = 0;
    if (d->unk58 != 0) {
        a->aimAngle = 0.0f;
        a->unk258 = 0.0f;
    }
    if (d->unk58 == 0) {
        if (a->unk904 < 0.5f * (float)a->info->unk30) {
            d->unk70 = Lerp(lbl_804D36B4, lbl_804D36B8, (float)rand() / 32767.0f);
        } else {
            d->unk70 = Lerp(lbl_804D36AC, lbl_804D36B0, (float)rand() / 32767.0f);
        }
        if (d->state != 3) {
            d->unk74 = 0.0f;
        }
    }
    d->state = 2;
    d->unk6C = 5000.0f;
    lbl_804D3674 = 0.5f;
    if (0.7f * (float)a->info->unk30 < a->unk904) {
        lbl_804D3674 = 0.0f;
    }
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
    int r;
    if (a == 0) {
        r = 0;
    } else if (a->data->unk08 <= 0.0f) {
        r = 1;
    } else if (fn_800B26B8() == 4) {
        fn_800BBCA8(a);
        r = 0;
    } else {
        r = 1;
    }
    return r;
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
        float top = 0.7f * (float)a->info->unk30;
        float scale;
        if (a->unk904 > top) {
            scale = 0.2f;
        } else {
            scale = 0.1f;
        }
        if (a->unk904 >= (float)a->info->unk30 * scale + d->unk7C) {
            if (a->unk904 > top) {
                scale = 0.2f;
            } else {
                scale = 0.1f;
            }
            a->unk904 = (float)a->info->unk30 * scale + d->unk7C;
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
    int result;
    if (d->unk08 <= 0.0f) {
        result = 1;
    } else {
        int kind = fn_800B26B8();
        if (kind != 4) {
            fn_800B261C(a, kind, &target);
        }
        MsgResult r;
        if (target != 0 && SendMsg(target->id, 0x400, &r) != 0 && r.unk0C != 0 && (r.flags & 2) != 0) {
            float dy = (float)target->y - d->unkA4;
            float dx = (float)target->x - d->unkA0;
            float dz = (float)target->z - d->unkA8;
            if (dy * dy + dx * dx + dz * dz < 4000000.0f) {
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
                    if (d->unk84 <= 0.0f) {
                        fn_80162610(a, a->beh, 0);
                        ConditionUpdateBit(a->cond, 3, 0);
                        d->unk84 = lbl_804D3654;
                    } else {
                        fn_80162610(a, a->beh, 1);
                    }
                }
            } else if (d->unk88 > 12000.0f) {
                return 1;
            }
            result = 0;
        } else {
            result = 1;
        }
    }
    return result;
}

// Update of the idle-wander states: counts down a random delay and flips the move conditions.
int RicoUpdateWander(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* target = 0;
    int result;
    if (d->unk08 > 0.0f) {
        int kind = fn_800B26B8();
        if (kind != 4) {
            fn_800B261C(a, kind, &target);
        }
        if (HasCondition(a->cond, 0x24) == 0 && HasCondition(a->cond, 0x25) == 0) {
            d->unk8C = d->unk8C - a->dt;
            if (d->unk8C <= 0.0f) {
                d->unk8C = 2000.0f * ((float)rand() / 32767.0f) + 10000.0f;
                d->flags &= ~4;
                if ((float)rand() / 32767.0f <= 0.5f) {
                    ConditionSetBit(a->cond, 0x25, 1);
                } else {
                    ConditionSetBit(a->cond, 0x24, 1);
                }
            }
        } else {
            d->unk28 = 0;
            d->unk34 = 0;
            d->unk8C = d->unk8C - a->dt;
            if (d->unk8C <= 0.0f) {
                if (d->unk5C == 1 && d->unk60 < lbl_804D3688) {
                    ConditionSetBit(a->cond, 0x33, 1);
                    return 1;
                }
                d->unk5C = d->unk5C + 1;
                if (d->unk60 < lbl_804D3688) {
                    d->unk8C = 2000.0f * ((float)rand() / 32767.0f) + 10000.0f;
                } else {
                    d->unk8C = 2000.0f * ((float)rand() / 32767.0f) + 8000.0f;
                    d->flags |= 4;
                    ConditionSetBit(a->cond, 0x24, 0);
                    ConditionSetBit(a->cond, 0x25, 0);
                }
            }
        }
        result = 0;
    } else {
        result = 1;
    }
    return result;
}

// Check of state 3: stays while the player is close, in front and the beh is idle long enough.
int RicoCheckState3(void* p) {
    Rico* a = (Rico*)p;
    RicoData* d = a->data;
    Actor* pl = GetPlayer();
    Vec3 v;
    v.x = (float)pl->x;
    v.y = (float)pl->y;
    v.z = (float)pl->z;
    int dx = a->x - pl->x;
    int dz = a->y - pl->y;
    double dist2 = (float)(dx * dx + dz * dz);
    float ang = ActorAngleToPos(a, &v);
    if (dist2 <= 16000000.0f && 0.0f < d->unk08 && __fabs(ang) <= 10.0f) {
        if (d->unk74 < lbl_804D36C4 * (float)a->info->unk30) {
            return 0;
        }
    }
    ConditionSetBit(a->cond, 0x30, 0);
    return 1;
}

// State selector: picks the next AI state from the flags, health and target.
int RicoSelectState(void* p) {
    Actor* target = 0;
    Rico* a;
    RicoData* d;
    int result;
    if (p == 0) {
        return 0;
    }
    a = (Rico*)p;
    d = a->data;
    int kind = fn_800B26B8();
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
                result = 8;
                d->unk78 = 0.0f;
                d->unk60 = d->unk60 + 1;
            } else {
                result = 6;
            }
        } else if (HasCondition(a->cond, 0x30) != 0 || d->state == 6) {
            ConditionSetBit(a->cond, 0x30, 1);
            if (d->state != 2) {
                d->unk74 = 0.0f;
            }
            result = 3;
        } else {
            if ((d->flags & 0x1000) != 0) {
                result = 7;
            } else if (d->state == 7) {
                if ((d->flags & 0x800) != 0) {
                    result = 5;
                    d->flags &= ~0x800;
                } else if ((float)rand() / 32767.0f < lbl_804D3674) {
                    result = 1;
                } else {
                    d->unk58 = 1;
                    d->unk74 = 0.0f;
                    NotifyState(a, 3, 0x665BF55F);
                    d->unk70 = 8000.0f;
                    d->flags |= 0x2000;
                    ConditionSetBit(a->cond, 0x3A, 1);
                    ConditionUpdateBit(a->cond, 0x25, 1);
                    int r = (int)((float)(gRandCountMax - gRandCountMin + 1) * ((float)rand() / 32767.0f) +
                                  (float)gRandCountMin);
                    lbl_804D3694 = gRandCountMin;
                    if (gRandCountMin <= r) {
                        lbl_804D3694 = r;
                        if (gRandCountMax < r) {
                            lbl_804D3694 = gRandCountMax;
                        }
                    }
                    result = 2;
                }
            } else if ((d->flags & 0x2000) != 0) {
                result = 5;
                d->flags &= ~0x2000;
            } else if (kind == 4) {
                result = 0;
            } else {
                fn_800B1F20(a, kind);
                fn_800B2418(100000.0f, a, kind);
                FollowSetTargetObj(a->cond, target);
                result = 2;
            }
        }
    } else if (HasCondition(a->cond, 0x33) == 0) {
        if (0.0f < d->unk08) {
            result = 8;
        } else {
            result = 6;
        }
    } else {
        result = 10;
    }
    return result;
}
