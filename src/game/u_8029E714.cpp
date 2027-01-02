// u_8029E714.cpp: game-wide world / actor-table services (0x8029E714-0x802A770C).
// A large unit of loosely related code; only the small accessors (frame counters, level-state
// flags, the actor-table lookup and the time-scale values) are drafted so far.  Every larger
// function is declared with a TODO comment.
// Names are descriptive guesses; unmatched against retail so far.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;
struct Actor;

void* VAlloc(int size);                                         // 0x8009DA68
void VFree(void* p);                                            // 0x8009DA3C
u32 AssetFind(u32 table, u32 key);                              // 0x8007EB34
void TextureLoad(short* ids, int n);                            // 0x8000F738
int HasCondition(void* conditions, int which);                  // 0x800A7AC4
int ConditionSetBit(void* cond, int bit, int set);              // 0x800A7A54
int ActorPlayAnim(int actor, u32 anim, int arg);                // 0x800C5654
struct HostObj;
extern "C" int fn_800498D0(HostObj* actor);
extern "C" void fn_800BBCA8(void* o);
extern "C" void fn_8029B070(void* o, int v);
extern "C" void fn_800C9ED0(void* o);
extern "C" void fn_8016EDD4(int v);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strncpy(char* dst, const char* src, u32 n);

// From a shared header: names of the ghost actions (the table itself is unused here); they head this file's string
// pool in retail (0x8034B878).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// The float position of a host (HostObj keeps callbacks over the same bytes for the player states).
struct HostMotion {
    u8 pad00[0x84];
    Vec3 pos;           // 0x84
    u8 pad90[0x900 - 0x90];
    float f900;         // 0x900
};

// Condition-carrying object (the condition block sits at +0x270).
struct CondObj {
    char pad00[0x270];
    char conditions[0xC];   // 0x270
};

struct TargetRef {
    u8  unk00[0x38];    // 0x00
    int unk38;          // 0x38
};

// Host-like game object: the offsets the state helpers below touch.
struct FxData {
    char pad00[0x14];
    int i14;            // 0x14
    int i18;            // 0x18
    int i1C;            // 0x1C
};

struct StateData {
    int unk00;          // 0x00 current state id
    int unk04;          // 0x04
    int unk08;          // 0x08
    float unk0c;          // 0x0c state timer
    float unk10;          // 0x10
    float unk14;          // 0x14
    float unk18;          // 0x18
    float unk1c;          // 0x1c
    float unk20;          // 0x20: limit for unk1c
};

// Type description of a host (only the field used here).
struct HostDesc {
    char pad00[0x14];
    int i14;            // 0x14: animation set
    char pad18[0x4];
    int i1C;            // 0x1C
    char pad20[0xC8 - 0x20];
    int unkC8;          // 0xC8: distance limit
    u8 padCC[0xF0 - 0xCC];
    float speed;        // 0xF0
};

struct HostObj {
    char pad0[0x24];
    int pos24; // 0x24
    int pos28; // 0x28
    int pos2C; // 0x2C
    void (*cb30)(int, void*); // 0x30
    char pad34[0x4];
    int handle38; // 0x38
    char pad3C[0x14];
    u32 flags50; // 0x50
    char pad54[0x24];
    int i78; // 0x78
    int i7C; // 0x7C
    char pad80[0xC];
    void* cb8C; // 0x8C
    char pad90[0x8];
    int i98; // 0x98
    char pad9C[0x8];
    int iA4; // 0xA4
    char padA8[0x1C];
    int iC4; // 0xC4: an animation id in the player states, the type description (HostDesc*) in the host states
    char padC8[0x1C];
    void* cbE4; // 0xE4
    char padE8[0x8];
    int iF0; // 0xF0
    char padF4[0x8];
    int iFC; // 0xFC
    char pad100[0x4];
    int i104; // 0x104
    char pad108[0x4];
    void (*cb10C)(void*); // 0x10C
    char pad110[0x20];
    StateData* ptr130; // 0x130
    char pad134[0x4];
    float f138; // 0x138: frame time
    char pad13C[0x4];
    float f140; // 0x140
    char pad144[0xD8];
    int i21C; // 0x21C
    int i220; // 0x220
    char pad224[0x8];
    u32 i22C; // 0x22C
    char pad230[0x10];
    float f240; // 0x240
    float f244; // 0x244
    float f248; // 0x248
    char pad24C[0x1C];
    int i268; // 0x268
    int i26C; // 0x26C
    char conditions[0x10]; // 0x270
    char pad280[0x8];
    int i288; // 0x288
    char pad28C[0x38];
    int i2C4; // 0x2C4
    char pad2C8[0x2C];
    char sub2F4[4]; // 0x2F4
    char pad2F8[0x1C];
    int i314; // 0x314
    int i318; // 0x318
    char pad31C[0x4];
    int i320; // 0x320
    int i324; // 0x324
    int i328; // 0x328
    char pad32C[0x60];
    float f38C; // 0x38C
    float f390; // 0x390
    float f394; // 0x394
    float f398; // 0x398
    char pad39C[0x1EC];
    int i588; // 0x588
    char pad58C[0x28];
    float f5B4; // 0x5B4
    float f5B8; // 0x5B8
    char pad5BC[0x18];
    float f5D4; // 0x5D4
    char pad5D8[0x10];
    union {
        float f5E8; // 0x5E8
        int i5E8;   // 0x5E8: the same word in the host states, -1 when unused
    };
    char pad5EC[0x10];
    void* cb5FC; // 0x5FC
    void* cb600; // 0x600
    void (*cb604)(void*); // 0x604
    char pad608[0x30];
    int i638; // 0x638
    char pad63C[0x3C];
    int i678; // 0x678
    char pad67C[0xC0];
    int i73C; // 0x73C
    char pad740[0x64];
    char sub7A4[0x10]; // 0x7A4
    u32 flags7B4; // 0x7B4
    char pad7B8[0x18];
    int i7D0; // 0x7D0
    int i7D4; // 0x7D4
    float f7D8; // 0x7D8
    char pad7DC[0xB8];
    char anim894[0x58]; // 0x894
    u32 i8EC; // 0x8EC
    u32 i8F0; // 0x8F0
    char pad8F4[0x10];
    float f904; // 0x904: health
    char pad908[0xBF4];
    float f14FC; // 0x14FC
    char pad1500[0x804];
    char info1D04[0x9C0]; // 0x1D04
    FxData* fxData[7]; // 0x26C4
    char sub26E0[8]; // 0x26E0
    int i26E8; // 0x26E8
    char pad26EC[0xB0];
    int i279C; // 0x279C
};

extern "C" {
void fn_80162610(void* obj, void* anim, u32 id);
int fn_80175EFC(int v);
void fn_80155A84(void* a, int b, int c);
void fn_800769A0(void* o, float dt);
void fn_8003F15C(int model, void* mtx, int a, int b, int c, float scale);
}
void PlayerSetHeldSlotMode(void* owner, int mode);
extern "C" void fn_800699A8(void* p);
extern "C" float fn_800699B8(HostObj* a);
void PlayerSelectCollisionUpdate(void* o, float dt);   // 0x80072058
void PlayerSetValue4(void* sub, int v);                 // 0x8006D17C
void PlayerResetGunTimer(void* p);                      // 0x8006D76C
int DashUpdate(Actor* a);                               // 0x80243DC8
void ActorGetMatrix(Mtx34* m, const Actor* a);                 // 0x8009ED70
int ConditionUpdateBit(void* cond, int bit, int set);   // 0x800A7B08
extern float lbl_804DA8C4;
extern float lbl_804DA8E8;
extern float lbl_804DA7C0;
void* FollowGetTargetObj(void* f);                      // 0x800A7A18
void FollowSetTargetObj(void* f, void* t);              // 0x800A78A0
void FollowOffsetUpdate(void* f);                       // 0x800A70D0
int PlayerGetHeldSlotIndex(void* p);                    // 0x8006CAB8
int PlayerInHost(Actor* a);                            // 0x80049750
extern "C" int fn_80049940(void);
extern "C" int fn_8016325C(void* anim);
extern "C" int fn_8029B3B0(void* o, int v);
extern "C" int fn_800B26B8(void* o);
extern "C" void fn_80162658(void* owner, void* mem);
extern "C" void fn_800BC56C(void* o, int t);

extern "C" int fn_800A1BC8(int a, int b, u32 type, int c, int d);
// Host type table (0x803C3980, 25 * 0x48 bytes; same layout as gMcgHostTypes in u_8022CE78).
struct HostType {
    void* enter;            // 0x00
    void* update;           // 0x04
    void* msg;              // 0x08
    u32 anims[14];          // 0x0C
    void* name;             // 0x44
};
extern HostType gHostTypes[25];
extern int gHostSounds[16];
extern "C" void fn_802A770C(void);
extern "C" int fn_800B7CBC(int a, int b);
extern "C" int fn_800B7CE0(int a);
extern "C" void* memset(void* p, int c, u32 n);
extern "C" int SendMsg(int to, int msg, void* data);

struct RideMsg {
    int unk0;
    int id;             // 0x04
    int tag;            // 0x08
    char pad0C[0x14];
};

struct HostObjFx {
    char pad00[0xC8];
    int model;          // 0xC8
};

// Two stacked list classes, each with its own vtable (0x803C38F0 / 0x803C3910).
class EffectListBase : public Buffer {
public:
    EffectListBase() {}
    virtual ~EffectListBase() { Free(); }
    static void* operator new(unsigned long n) { return VAlloc(n); }
    static void operator delete(void* p) { VFree(p); }
};

class EffectList : public EffectListBase {
public:
    EffectList() {}
    virtual ~EffectList() {}
};
extern EffectList* lbl_804D5750;

extern int lbl_804D5728;
extern float lbl_804D5720;
extern int lbl_804D5724;
extern int lbl_804D572C;
extern int lbl_804D5730;
extern int gLevelFlagDepth;
extern int gLevelFlagStack[6];  // level-flag stack
extern int lbl_804D5738;
extern int lbl_804D573C;
extern float lbl_804D3860;
extern float lbl_804D3864;
extern int lbl_804D3868;
extern char lbl_804A4598[];

// Functions called from other units under their placeholder names (C linkage).
extern "C" int fn_802A1D04(void);
extern "C" void fn_802A1D0C(int v);
extern "C" int fn_802A1D9C(void);
extern "C" float fn_802A1DA4(void);
extern "C" int fn_802A1DAC(void);
extern "C" int fn_802A1DB4(void);
extern "C" void fn_802A1D80(void);
extern "C" char* fn_802A1FA0(void);
extern "C" void fn_802A2048(int base, int valid);
extern "C" void fn_802A2054(float v);
extern "C" void fn_802A2078(float v);
extern "C" float fn_802A2080(void);
extern "C" void fn_802A209C(int v);
extern "C" void fn_802A3BEC();

int fn_802A1D04() {
    return lbl_804D5728;
}

void fn_802A1D0C(int v) {
    lbl_804D5728 = v;
}

void FrameCounterAdd(float dt) {
    lbl_804D5724++;
    lbl_804D5720 += dt;
}

void FrameCounterReset() {
    lbl_804D5724 = 0;
    lbl_804D5720 = 0.0f;
}

void LevelFlagRestore() {
    lbl_804D572C = lbl_804D5730;
}

void LevelFlagsInit() {
    lbl_804D5730 = 1;
    gLevelFlagStack[0] = 1;
    lbl_804D572C = 1;
    gLevelFlagDepth = 1;
}

int FrameCountGet() {
    return lbl_804D5724;
}

float fn_802A1DA4() {
    return lbl_804D5720;
}

int fn_802A1DAC() {
    return lbl_804D5730;
}

int LevelFlagCurrent() {
    return lbl_804D572C;
}

void LevelFlagPop() {
    lbl_804D5730 = gLevelFlagStack[gLevelFlagDepth - 1];
    if (gLevelFlagDepth <= 1) {
        return;
    }
    gLevelFlagDepth--;
}

char* fn_802A1FA0() {
    return lbl_804A4598;
}

struct Actor;
Actor* ActorGet(int index) {
    if (lbl_804D573C == 0) {
        return 0;
    }
    return (Actor*)(lbl_804D5738 + index * 0x2800);
}

void ActorTableSet(int base, int valid) {
    lbl_804D5738 = base;
    lbl_804D573C = valid;
}

void fn_802A2054(float v) {
    lbl_804D3864 = v;
}

void fn_802A2078(float v) {
    lbl_804D3860 = v;
}

float fn_802A2080() {
    if (lbl_804D3868 != 0) {
        return lbl_804D3860;
    }
    return 1.0f;
}

void fn_802A209C(int on) {
    lbl_804D3868 = on;
}

// Empty in retail.
void fn_802A3BEC() {}

struct Actor;

struct StateHostModel {
    u8 pad00[0x14];
    int model;            // 0x14
    int animSet;          // 0x18
    int animSet2;         // 0x1C
};

// A world object the player is attached to (only the fields used here).
struct StateLinkObj {
    u8 pad00[0x38];
    u32 handle;           // 0x38
    u8 pad3C[0x48];
    struct { u8 pad[0x9C]; int anim; }* info;  // 0x84
    u8 pad88[0x1E8];
    u8 conds[4];          // 0x270
};

// The player object (only the fields used here).
struct StatePlayer {
    u8 pad00[0x38];
    int handle;           // 0x38
    u8 pad3C[0x14];
    u32 flags50;          // 0x50
    u8 pad54[0x4];
    int model;            // 0x58
    u8 pad5C[0x1C];
    int unk78;            // 0x78
    u8 pad7C[0x10];
    void* animDone;       // 0x8C
    u8 pad90[0x8];
    int anim;             // 0x98
    u8 pad9C[0x8];
    int animLoop;         // 0xA4
    u8 padA8[0x1C];
    int animC4;           // 0xC4
    u8 padC8[0x1C];
    void* animDone2;      // 0xE4
    u8 padE8[0x8];
    int anim2;            // 0xF0
    u8 padF4[0x8];
    int animLoop2;        // 0xFC
    u8 pad100[0x1C];
    int anim11C;          // 0x11C
    u8 pad120[0x128];
    int unk248;           // 0x248
    u8 pad24C[0xC8];
    int unk314;           // 0x314
    int unk318;           // 0x318
    u8 pad31C[0xC];
    int unk328;           // 0x328
    u8 pad32C[0x60];
    float unk38C;         // 0x38C
    float unk390;         // 0x390
    float unk394;         // 0x394
    float unk398;         // 0x398
    u8 pad39C[0x254];
    int unk5F0;           // 0x5F0: actor told about action 8 (-1 = none)
    u8 pad5F4[0x44];
    int unk638;           // 0x638
    u8 pad63C[0x3C];
    int unk678;           // 0x678
    u8 pad67C[0x8];
    float unk684;         // 0x684
    u8 pad688[0xB4];
    int animVariant;      // 0x73C
    u8 pad740[0xC];
    int unk74C;           // 0x74C
    int unk750;           // 0x750
    u8 pad754[0x50];
    int state;            // 0x7A4
    int unk7A8;           // 0x7A8
    u8 pad7AC[0x8];
    u32 flags7B4;         // 0x7B4
    u8 pad7B8[0x18];
    int unk7D0;           // 0x7D0
    int unk7D4;           // 0x7D4
    float unk7D8;         // 0x7D8
    int unk7DC;           // 0x7DC
    u8 pad7E0[0x10];
    int unk7F0;           // 0x7F0
    u8 pad7F4[0x14];
    int unk808;           // 0x808
    u8 pad80C[0x1D0];
    int unk9DC;           // 0x9DC
    u8 pad9E0[0xB1C];
    float unk14FC;        // 0x14FC
    u8 pad1500[0x7D4];
    float unk1CD4;        // 0x1CD4
    u8 pad1CD8[0x2C];
    u8 unk1D04[4];        // 0x1D04
    u8 pad1D08[0x964];
    float unk266C;        // 0x266C
    u8 pad2670[0x40];
    int bone;             // 0x26B0
    u8 pad26B4[0x10];
    StateHostModel* hosts[2];  // 0x26C4
    u8 pad26CC[0x14];
    u8 unk26E0[4];        // 0x26E0
    StateLinkObj* unk26E4;     // 0x26E4
    StateLinkObj* link;        // 0x26E8
    u8 pad26EC[0xB0];
    int unk279C;          // 0x279C
};

void PlayerResetGunTimer(void* p);
void PlayerSelectCollisionUpdate(void* p, float dt);
void PlayerSetValue4(void* p, int v);
int PlayerInHost(Actor* a);
void HostAction(int msg, void* data);                   // 0x802A770C
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* out, int max);
int HasCondition(void* conds, int id);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int i);
int PlayerGetHeldSlotIndex(void* p);
int Fn800F7DEC(int a, int b, int msg, int who, void* data);

extern "C" {
void fn_80155A84(void* a, int b, int c);
int fn_800A1BC8(int model, int set, u32 anim, int a, int b);
StateHostModel* fn_800A384C(StateLinkObj* obj);
int SendMsg(int to, int msg, void* data);
int fn_802A1D04();
int fn_80049940();
void fn_80050EB0(StatePlayer* p);
int rand();
int fn_800F7994(int a, u32 b);
void FxStart(int fx, int a, int b);

extern int lbl_804D3884;
extern int lbl_804D3888;

// Asks the target's 0x41E handler for the value stored under a name hash.
inline void QueryNameOut(int* out, int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(u32* anims, int variant) {
    return &anims[variant];
}

// The linked host's animation set and whether it is in condition 11 (only for a host of kind 0x13).
inline void LinkHostSet(StateLinkObj* link, StateHostModel** m, int* blend) {
    if ((int)(link->handle >> 24) == 0x13) {
        *m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            *blend = 1;
        }
    }
}

}

extern "C" {
void fn_800B1AB8(float delay, void* self, int a, int b);
int fn_800B1EF4(void* self, int index);
void fn_800B1F20(void* self, int index);
int fn_800B22F8(void* self, int index);
void fn_800B2418(float delay, void* self, int index);
int fn_800B2454(void* self, int index);
int fn_800B261C(void* self, int value, int* out);
int fn_800BAF40(void* self);
int fn_80162940(void* mem, int value);
void fn_800CC984(void);
void fn_800CE96C(void);
void fn_800CF064(void);
int fn_8029EDCC(void* oArg);
int fn_800BEF9C(int obj);
void fn_801BD7D4(void* owner);
int fn_802A163C(void* oArg);
int fn_800B1ED4(void* o, int slot);
int fn_800B84E4(int a, int b, float* outDist);
float fn_8008F090(int anim);
int fn_8029B218(void* o, u32 key);
int fn_8029B140(void* self, u32 id);
void fn_800C9ED0(void* o);
void fn_800BC5A8(void* o, Vec3* pos);
int fn_800BB218(void* o, int a, Vec3* from, Vec3* to, void* self, float* frac, int* hit, int* part, float radius);
void fn_800BAFF8(float frac, float rest, void* o, Vec3* dir, int hit, int part, Vec3* to);
float fn_800E1020(Vec3* v);
void fn_800E1098(Vec3* out, Vec3* in, float length);
int fn_800BF2D0(Vec3* pos);
int Fn800F7DEC(int a, int b, int msg, int who, void* data);
void fn_800C9FC0(void* self, void* arg, float value);
int fn_80049940(void);
void* memcpy(void* dst, const void* src, u32 n);
int fn_800B7098(int a, int b, int c, int d);
void fn_800C748C(void* self);
}
int FollowLineCheckActorDist(void* self, void* target, float dist);
void ActorAimOffset3D(void* self, float* pos, float* yaw, float* pitch);
float ActorAimAngleToPos(void* self, Vec3* pos);
void RangeResetPending(void* mem);
int MemFlagIsSet(void* bits, int index);
struct Owner;
int OwnerId(Owner* owner);
float OwnerValue(Owner* owner, void* target);

// One row per host state (the table at 0x803C3208, rows 0-9 and an empty one).
typedef int (*HostStateFn)(HostObj*);
struct HostStateEntry {
    HostStateFn enter;        // 0x00
    HostStateFn leave;        // 0x04
    HostStateFn update;       // 0x08
    const char* name;         // 0x0C: the empty string in every row
};

extern "C" int fn_802A1568(void* oArg);
bool HostClearBits(HostObj* o);
extern "C" int fn_802A1418(void* oArg);
extern "C" int fn_802A12BC(void* oArg);
bool HostReset(void* owner);
extern "C" int fn_802A0D2C(void* oArg);
int HostEnterRide(void* oArg);
bool CondObjActivate(CondObj* o);
extern "C" int fn_802A0378(void* oArg);
bool HostEnterGrab(HostObj* o);
bool HostResetFollowC(HostObj* owner);
extern "C" int fn_8029FE54(void* oArg);
extern "C" int fn_8029FD70(void* p);
bool HostResetFollow(HostObj* owner);
extern "C" int fn_8029FB70(HostObj* self);
bool HostEnterB(HostObj* o);
bool CondObjClearFlag2A(CondObj* o);
bool HostRideDone(HostObj* o);
extern "C" int fn_8029F8F8(HostObj* self);
bool HostResetFollowD(HostObj* owner);
extern "C" int fn_8029F4B8(void* oArg);
bool HostEnterCarry(HostObj* o);
bool HostResetFollowB(HostObj* owner);
extern "C" int fn_8029F220(HostObj* self);
extern "C" u32 fn_802A0BF4(HostObj* owner);
bool HostResetFloatB(HostObj* o);
extern "C" u32 fn_802A0870(HostObj* owner);
extern "C" int fn_802A0700(HostObj* owner);
bool HostResetFloat(HostObj* o);
bool CondObjNotBusy(CondObj* o);

HostStateEntry lbl_803C3208[11] = {
    { (HostStateFn)fn_802A1568, (HostStateFn)HostClearBits, (HostStateFn)fn_802A1418, "" },
    { (HostStateFn)fn_802A12BC, (HostStateFn)HostReset, (HostStateFn)fn_802A0D2C, "" },
    { (HostStateFn)HostEnterRide, (HostStateFn)CondObjActivate, (HostStateFn)fn_802A0378, "" },
    { (HostStateFn)HostEnterGrab, (HostStateFn)HostResetFollowC, (HostStateFn)fn_8029FE54, "" },
    { (HostStateFn)fn_8029FD70, (HostStateFn)HostResetFollow, fn_8029FB70, "" },
    { (HostStateFn)HostEnterB, (HostStateFn)CondObjClearFlag2A, (HostStateFn)HostRideDone, "" },
    { fn_8029F8F8, (HostStateFn)HostResetFollowD, (HostStateFn)fn_8029F4B8, "" },
    { (HostStateFn)HostEnterCarry, (HostStateFn)HostResetFollowB, fn_8029F220, "" },
    { (HostStateFn)fn_802A0BF4, (HostStateFn)HostResetFloatB, (HostStateFn)fn_802A0870, "" },
    { fn_802A0700, (HostStateFn)HostResetFloat, (HostStateFn)CondObjNotBusy, "" },
    { 0, 0, 0, "" },
};
extern int lbl_804D3850;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// The name hash continued from h (the same two inlines as in u_802D8C7C).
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

inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Message data of the host handler; which fields mean what depends on the message.
struct HostMsg400 {
    HostObj* owner;     // 0x00
    int ownerId;        // 0x04
    int pad08;          // 0x08
    int alive;          // 0x0C
    float f10;          // 0x10
    float f14;          // 0x14
    int flags;          // 0x18
    int unk1C;          // 0x1C
};

struct HostMsg40A {
    HostObj* owner;     // 0x00
    int unk04;          // 0x04
    u32 anim;           // 0x08: name hash
    int result;         // 0x0C
};

struct HostMsg407 {
    HostObj* owner;     // 0x00
    int unk04;          // 0x04
    void* arg;          // 0x08
    u8 pad0C[8];        // 0x0C
    u32 key;            // 0x14
};

// Save-game messages 0x7102 (write) and 0x7103 (read).
struct HostMsgSave {
    HostObj* owner;     // 0x00
    int size;           // 0x04: room left
    u8* buf;            // 0x08
    int used;           // 0x0C
    int ok;             // 0x10
};

struct HostMsgQuery {
    HostObj* owner;     // 0x00
    int what;           // 0x04: name hash of the value
    int unk08;          // 0x08
    int result;         // 0x0C
};

// The 0x400 request passed to the callback at +0x30.
struct HostInfoMsg {
    HostObj* owner;     // 0x00
    int ownerId;        // 0x04
    u8 pad08[0x18];
};

// Reads a saved block's tag word and checks it against the hash of the block's name (as in u_802D8C7C).
inline int SaveCheckTag(HostMsgSave* m, const char* name) {
    if (m->used < 4) {
        return 0;
    } else {
        u32* p = (u32*)m->buf;

        m->used += 4;
        m->size -= 4;
        m->buf += 4;
        if (*p == StrHash(name)) {
            return 1;
        } else {
            return 0;
        }
    }
}

extern "C" void fn_8028C188(void* out, char* data, int len);

// Writes a state's name followed by a newline (the inline of u_802D8C7C: retail builds three Strings here).
static inline void HostStateNameOut(void* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

static inline int HostQuery(HostMsgQuery* m) {
    HostObj* o = m->owner;
    StateData* st = o->ptr130;

    switch (m->what) {
    case 0x63F94A69: {
        TargetRef* target = (TargetRef*)FollowGetTargetObj(o->conditions);
        if (target != 0) {
            m->result = target->unk38;
        } else {
            m->result = -1;
        }
        return 1;
    }
    case 0xBDC9494E:
        m->result = 0;
        return 1;
    case 0x832DF50A:
        if (lbl_804D3850 == -1) {
            lbl_804D3850 = AssetFind(0xF1754BF2, 0x21C5E0);
        }
        m->result = lbl_804D3850;
        return 1;
    case 0xAD8576FA:
        HostStateNameOut(&m->result, lbl_803C3208[st->unk00].name);
        return 0;
    }
    return 0;
}

// Message handler of the host behaviour: info, animation requests, damage, save data and value queries.
extern "C" int fn_8029E714(int msg, HostMsgQuery* data) {
    HostObj* o = data->owner;

    switch (msg) {
    case 0x400: {
        HostMsg400* m = (HostMsg400*)data;
        m->ownerId = OwnerId((Owner*)data->owner);
        m->alive = (o->f904 > 0.0f) ? 1 : 0;
        m->f10 = 1.0f;
        m->f14 = 1.0f;
        m->flags = 2;
        m->unk1C = 0;
        return 1;
    }
    case 0x40A: {
        HostMsg40A* m = (HostMsg40A*)data;
        HostInfoMsg info;
        info.owner = data->owner;
        info.ownerId = OwnerId((Owner*)data->owner);
        m->owner->cb30(0x400, &info);
        u32 hash = StrHash("QUERY", m->anim);
        if (ActorPlayAnim(OwnerId((Owner*)o), hash, m->unk04) != 0) {
            m->result = 0;
            return 1;
        }
        if (HasCondition(o->conditions, 0xA) || HasCondition(o->conditions, 9)) {
            return 0;
        }
        if (fn_80049940()) {
            if (m->anim == 0x7C44EC3D) {
                m->result = 0xA53F7E23;
                return 1;
            }
            return 0;
        }
        if (MemFlagIsSet(o->conditions, 0xB)) {
            return 1;
        }
        if (m->anim == 0x3CA34BD6 && MemFlagIsSet(o->conditions, 0x20) == 0) {
            m->result = 0x1379C466;
            return 1;
        }
        return 0;
    }
    case 0x407: {
        HostMsg407* m = (HostMsg407*)data;
        if (m->key != 0x6CA5F172) {
            fn_800C9FC0(data->owner, m->arg, 5000.0f);
        }
        return 0;
    }
    case 0x7102: {
        HostMsgSave* m = (HostMsgSave*)data;
        StateData* st = data->owner->ptr130;
        if (st != 0) {
            if (m->size < 0x28) {
                m->ok = 0;
                return 1;
            }
            u32 tag = StrHash("[FSGSVE]");
            memcpy(m->buf, &tag, 4);
            m->used += 4;
            m->size -= 4;
            m->buf += 4;
            memcpy(m->buf, st, sizeof(StateData));
            m->used += sizeof(StateData);
            m->size -= sizeof(StateData);
            m->buf += sizeof(StateData);
        }
        return 1;
    }
    case 0x7103: {
        HostMsgSave* m = (HostMsgSave*)data;
        StateData* st = data->owner->ptr130;
        if (st != 0) {
            if (m->used < 0x28) {
                m->ok = 0;
                return 1;
            }
            if (!SaveCheckTag(m, "[FSGSVE]")) {
                return 1;
            }
            memcpy(st, m->buf, sizeof(StateData));
            m->used -= sizeof(StateData);
            m->buf += sizeof(StateData);
        }
        return 1;
    }
    case 0x41E:
        return HostQuery(data);
    case 0x41D: {
        StateData* st = data->owner->ptr130;
        switch (data->what) {
        case 0xACBD063F:
            st->unk20 = data->result;
            return 1;
        }
        return 0;
    }
    }
    return 0;
}

// Per-frame update of the host behaviour: advances the state timers, runs the current state and, when it is done,
// asks fn_802A163C for the next one.
extern "C" int fn_8029EDCC(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    StateData* st = o->ptr130;
    st->unk10 += o->f138;
    st->unk14 += o->f138;
    st->unk18 += o->f138;
    if (FollowGetTargetObj(o->conditions) != 0) {
        st->unk1c = 0.0f;
    } else {
        st->unk1c += o->f138;
    }
    if (HasCondition(o->conditions, 9) || HasCondition(o->conditions, 0xA) || HasCondition(o->conditions, 0xB)) {
        fn_80162658(o, o->anim894);
        return 1;
    }
    if (o->i268 > fn_800BEF9C(o->i2C4)) {
        o->i268 = fn_800BEF9C(o->i2C4);
    }
    int done = lbl_803C3208[st->unk00].update(o);
    if (fn_800BAF40(o) == -1) {
        o->i288 = 0;
        o->i26C = 0;
    }
    fn_80162658(o, o->anim894);
    if (done != 0) {
        int next = fn_802A163C(o);
        if (next == 10) {
            fn_801BD7D4(o);
            return 1;
        }
        if (next != st->unk00 || next == 6 || next == 7 || next == 3) {
            if (lbl_803C3208[st->unk00].leave(o) != 0) {
                if (lbl_803C3208[next].enter(o) == 0) {
                    lbl_803C3208[st->unk00].enter(o);
                }
                ConditionSetBit(o->conditions, 0x40, 0);
                ConditionSetBit(o->conditions, 0x41, 0);
                ConditionSetBit(o->conditions, 0x43, 0);
                ConditionSetBit(o->conditions, 0x42, 0);
            }
        }
    }
    return 1;
}

void HostLeaveRide(HostObj* o) {
    o->i104 = 0;
    ConditionUpdateBit(o->conditions, 4, 0);
    ConditionUpdateBit(o->conditions, 3, 0);
    ConditionUpdateBit(o->conditions, 0x17, 0);
    ConditionSetBit(o->conditions, 0x2A, 0);
    ConditionSetBit(o->conditions, 0x2B, 0);
    VFree(o->ptr130);
    o->ptr130 = 0;
}

// Sets up the host behaviour: installs its callbacks, allocates the state data, takes the current target and
// enters the first state (fn_802A163C).
extern "C" void fn_8029F0BC(HostObj* o) {
    o->i104 = (int)fn_8029EDCC;
    StateData* st = (StateData*)VAlloc(sizeof(StateData));
    if (st == 0) {
        o->ptr130 = 0;
        return;
    }
    o->ptr130 = st;
    o->iFC = (int)fn_800CE96C;
    o->cb604 = (void (*)(void*))fn_800CF064;
    o->cb5FC = (void*)fn_800CC984;
    o->cb600 = (void*)fn_800CC984;

    st = o->ptr130;
    st->unk00 = fn_802A163C(o);
    st->unk04 = 0;
    st->unk10 = 0.0f;
    st->unk14 = 0.0f;
    st->unk18 = 0.0f;
    st->unk20 = 60000.0f;
    if (st->unk00 == 10) {
        st->unk00 = 0;
    }

    ConditionUpdateBit(o->conditions, 6, 1);
    ConditionUpdateBit(o->conditions, 0x17, 1);

    int slot = fn_800B26B8(o);
    if (slot != 4) {
        void* target;
        if (fn_800B261C(o, slot, (int*)&target) != 0 && target != 0) {
            FollowSetTargetObj(o->conditions, target);
        } else {
            RangeResetPending(o->conditions);
        }
    }

    lbl_803C3208[st->unk00].enter(o);
    lbl_804D3850 = AssetFind(0xF1754BF2, 0x21C5E0);
}

// twin of u_802D8C7C ActorStateCanContinue__FP5Owner
extern "C" int fn_8029F220(HostObj* self)
{
    void* target;
    int index;

    if (self == 0)
        return 0;

    index = fn_800B26B8(self);
    if (index != 4 && fn_800B1EF4(self, index) == 0)
        return 1;

    if (self->i220 == 2) {
        self->cb10C = fn_800C748C;
        target = FollowGetTargetObj(self->conditions);
        if ((target != (void*)self->i22C || self->i288 != self->i21C) &&
            self->i21C != 0) {
            self->i288 = self->i21C;
            fn_800BC56C(self, self->i22C);
            ConditionUpdateBit(self->conditions, 0x17, 1);
        }
        if (fn_800BAF40(self) == -1 && self->i21C != 0)
            self->i288 = 0;
        if (self->f140 >= 500.0f) {
            fn_800BBCA8(self);
            self->i220 = 0;
            return 1;
        }
    } else if (self->i220 == 0) {
        return 1;
    }
    return 0;
}
// twin of u_802D8C7C ActorFollowBegin__FPv
bool HostResetFollowB(HostObj* owner) {
    if (owner == 0)
        return 0;
    HostObj* self = (HostObj*)owner;
    StateData* st = self->ptr130;
    self->cb10C = FollowOffsetUpdate;
    st->unk14 = 0.0f;
    self->i288 = 0;
    self->i21C = 0;
    self->i220 = 0;
    fn_800BBCA8(self);
    self->cb10C = FollowOffsetUpdate;
    ConditionUpdateBit(self->conditions, 0x16, 0);
    fn_8029B070(self, 0x73b1e248);
    fn_8029B070(self, 0x13e6b);
    return 1;
}

bool HostEnterCarry(HostObj* o) {
    if (o == 0) {
        return false;
    }
    o->ptr130->unk00 = 7;
    fn_8029B3B0(o, 0x13E6B);
    ConditionUpdateBit(o->conditions, 4, 1);
    ConditionUpdateBit(o->conditions, 0x16, 1);
    ConditionUpdateBit(o->conditions, 0x17, 1);
    int id = fn_800B7CE0(o->handle38);
    if (id != -1) {
        RideMsg m;
        memset(&m, 0, 0x20);
        m.id = id;
        m.tag = 0x13E6B;
        SendMsg(o->handle38, 0x1800, &m);
    }
    return true;
}

// Update of state 6: keeps the target of the slot, performs the action when the target is close and follows it.
extern "C" int fn_8029F4B8(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    HostObj* target;
    int slot = fn_800B26B8(o);
    if (slot != 4) {
        if (fn_800B1EF4(o, slot) == 0) {
            fn_800B261C(o, slot, (int*)&target);
            fn_800B22F8(o, slot);
            if (target != 0 && fn_800B22F8(o, slot) <= 1) {
                fn_800B2418(5000.0f, o, slot);
                fn_800B1F20(o, slot);
                fn_800B1AB8(-1.0f, o, slot, 1);
            }
        } else if (fn_800B2454(o, slot) == 0) {
            fn_800B2418(5000.0f, o, slot);
        }
        fn_800B261C(o, slot, (int*)&target);
        if (target != FollowGetTargetObj(o->conditions)) {
            FollowSetTargetObj(o->conditions, target);
        }
    }

    target = (HostObj*)FollowGetTargetObj(o->conditions);
    if (target == 0 ||
        (o->cb604 != 0 && ((int (*)(HostObj*, int))o->cb604)(o, target->handle38) == 0)) {
        RangeResetPending(o->conditions);
        return 1;
    }

    if (o->i22C == 0 || fn_800B7098(((HostObj*)o->i22C)->handle38, o->handle38, target->handle38, 0) == 0) {
        return 1;
    }

    if (FollowLineCheckActorDist(o, FollowGetTargetObj(o->conditions), 0.8f) != 0 &&
        fn_8029B3B0(o, 0x73B1E248) != 0) {
        ConditionUpdateBit(o->conditions, 0, 1);
        ConditionUpdateBit(o->conditions, 3, 1);
        ConditionUpdateBit(o->conditions, 4, 1);
        if (fn_80162940(o->anim894, 2) != 0 && fn_80162940(o->anim894, 8) != 0 &&
            o->f5B8 > (float)rand() / 32767.0f) {
            fn_80162610(o, o->anim894, 2);
        } else if (fn_80162940(o->anim894, 1) != 0 && fn_80162940(o->anim894, 4) != 0) {
            fn_80162610(o, o->anim894, 1);
        }
    } else {
        fn_80162610(o, o->anim894, 0);
        ConditionUpdateBit(o->conditions, 0, 0);
    }

    if (o->i220 == 2) {
        o->cb10C = fn_800C748C;
        if ((FollowGetTargetObj(o->conditions) != (void*)o->i22C || o->i288 != o->i21C) && o->i21C != 0) {
            o->i288 = o->i21C;
            fn_800BC56C(o, o->i22C);
            ConditionUpdateBit(o->conditions, 0x17, 1);
        }
        if (fn_800BAF40(o) == -1 && o->i21C != 0) {
            o->i288 = 0;
        }
        if (o->f140 >= 500.0f) {
            fn_800BBCA8(o);
            o->i220 = 0;
            return 1;
        }
    } else if (o->i220 == 0) {
        return 1;
    }
    return 0;
}

// twin of u_802D8C7C ActorFollowBegin__FPv
bool HostResetFollowD(HostObj* owner) {
    if (owner == 0)
        return 0;
    HostObj* self = (HostObj*)owner;
    StateData* st = self->ptr130;
    self->cb10C = FollowOffsetUpdate;
    st->unk14 = 0.0f;
    self->i288 = 0;
    self->i21C = 0;
    self->i220 = 0;
    fn_800BBCA8(self);
    self->cb10C = FollowOffsetUpdate;
    ConditionUpdateBit(self->conditions, 0x16, 0);
    fn_8029B070(self, 0x73b1e248);
    fn_8029B070(self, 0x13e6b);
    return 1;
}


// twin of u_802D8C7C ActorFollowTargetDetach__FP5Owner
extern "C" int fn_8029F8F8(HostObj* self)
{
    struct DetachMsg {
        u8  unk00[4];               // 0x00
        int unk04;                  // 0x04 follow target handle
        int unk08;                  // 0x08 message id
        u8  unk0c[0x20 - 0x0c];     // 0x0c
    };

    if (self == 0)
        return 0;

    self->ptr130->unk00 = 6;
    fn_8029B3B0(self, 0x13e6b);
    ConditionUpdateBit(self->conditions, 4, 1);
    ConditionUpdateBit(self->conditions, 0x16, 1);
    ConditionUpdateBit(self->conditions, 0x17, 1);

    TargetRef* target = (TargetRef*)FollowGetTargetObj(self->conditions);
    if (target != 0) {
        int handle = fn_800B7CBC(self->handle38, target->unk38);
        if (handle != -1) {
            DetachMsg msg;
            memset(&msg, 0, sizeof(msg));
            msg.unk04 = handle;
            msg.unk08 = 0x13e6b;
            SendMsg(self->handle38, 0x1800, &msg);
        }
    }
    return 1;
}
bool HostRideDone(HostObj* o) {
    if (o == 0) {
        return false;
    }
    void* t = FollowGetTargetObj(o->conditions);
    fn_800B26B8(o);
    if (t == 0) {
        ConditionUpdateBit(o->conditions, 4, 0);
        return true;
    }
    return fn_8016325C(o->anim894) != 6;
}

bool CondObjClearFlag2A(CondObj* o) {
    if (o == 0) {
        return false;
    }
    ConditionSetBit(o->conditions, 0x2A, 0);
    fn_800BBCA8(o);
    return true;
}

bool HostEnterB(HostObj* o) {
    if (o == 0) {
        return false;
    }
    StateData* st = o->ptr130;
    if (st->unk00 == 8) {
        ConditionSetBit(o->conditions, 0x2A, 1);
    }
    st->unk00 = 5;
    ConditionUpdateBit(o->conditions, 4, 0);
    void* t = FollowGetTargetObj(o->conditions);
    if (t != 0) {
        FollowSetTargetObj(o->conditions, t);
        o->i288 = 0;
    }
    if (o->i220 == 4) {
        o->i220 = 0;
    }
    fn_80162610(o, o->anim894, 3);
    return true;
}

// twin of u_802D8C7C FollowStateUpdate__FP5Owner
extern "C" int fn_8029FB70(HostObj* self)
{
    HostObj* target;

    if (self == 0)
        return 0;

    target = (HostObj*)FollowGetTargetObj(self->conditions);
    if (target == 0 ||
        (self->cb604 != 0 &&
         ((int (*)(HostObj*, int))self->cb604)(self, target->handle38) == 0)) {
        RangeResetPending(self->conditions);
        return 1;
    }

    if (self->i22C == 0 ||
        fn_800B7098(((HostObj*)self->i22C)->handle38, self->handle38, target->handle38, 0) == 0)
        return 1;

    if (self->i220 == 2) {
        self->cb10C = fn_800C748C;
        if ((FollowGetTargetObj(self->conditions) != (void*)self->i22C ||
             self->i288 != self->i21C) &&
            self->i21C != 0) {
            self->i288 = self->i21C;
            fn_800BC56C(self, self->i22C);
        }
        if (fn_800BAF40(self) == -1 && self->i21C != 0)
            self->i288 = 0;
        if (self->f140 >= 500.0f) {
            fn_800BBCA8(self);
            self->i220 = 0;
            return 1;
        }
    } else if (self->i220 == 0) {
        return 1;
    }
    return 0;
}
// twin of u_802D8C7C ActorFollowOffsetReset__FPv
bool HostResetFollow(HostObj* owner) {
    if (owner == 0)
        return 0;
    HostObj* self = (HostObj*)owner;
    StateData* st = self->ptr130;
    self->cb10C = FollowOffsetUpdate;
    st->unk14 = 0.0f;
    self->i288 = 0;
    self->i21C = 0;
    self->i220 = 0;
    fn_800BBCA8(self);
    self->cb10C = FollowOffsetUpdate;
    fn_8029B070(self, 0x73b1e248);
    fn_8029B070(self, 0x13e6b);
    return 1;
}

// twin of u_802D8C7C ActorFollowDetachTarget__FPv
extern "C" int fn_8029FD70(void* p)
{
    struct DetachMsg {
        u8  unk00[4];               // 0x00
        int unk04;                  // 0x04 follow target handle
        int unk08;                  // 0x08 message id
        u8  unk0c[0x20 - 0x0c];     // 0x0c
    };

    HostObj* self = (HostObj*)p;

    if (self == 0)
        return 0;

    self->ptr130->unk00 = 4;
    fn_8029B3B0(self, 0x13e6b);
    ConditionUpdateBit(self->conditions, 4, 0);
    ConditionUpdateBit(self->conditions, 0x16, 0);
    ConditionUpdateBit(self->conditions, 0x17, 0);

    TargetRef* target = (TargetRef*)FollowGetTargetObj(self->conditions);
    if (target != 0) {
        int handle = fn_800B84E4(self->handle38, target->unk38, 0);
        if (handle != -1) {
            DetachMsg msg;
            memset(&msg, 0, sizeof(msg));
            msg.unk04 = handle;
            msg.unk08 = 0x13e6b;
            SendMsg(self->handle38, 0x1800, &msg);
        }
    }
    return 1;
}
// Update of state 3: keeps the target of the slot, performs the action when the target is close and follows it.
extern "C" int fn_8029FE54(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    HostObj* target;
    int slot = fn_800B26B8(o);
    if (slot != 4) {
        if (fn_800B1EF4(o, slot) == 0) {
            fn_800B261C(o, slot, (int*)&target);
            fn_800B22F8(o, slot);
            if (target != 0 && fn_800B22F8(o, slot) <= 1) {
                fn_800B2418(5000.0f, o, slot);
                fn_800B1F20(o, slot);
                fn_800B1AB8(-1.0f, o, slot, 1);
            }
        } else if (fn_800B2454(o, slot) == 0) {
            fn_800B2418(5000.0f, o, slot);
        }
        fn_800B261C(o, slot, (int*)&target);
        if (target != FollowGetTargetObj(o->conditions)) {
            FollowSetTargetObj(o->conditions, target);
        }
    }

    target = (HostObj*)FollowGetTargetObj(o->conditions);
    if (target == 0 ||
        (o->cb604 != 0 && ((int (*)(HostObj*, int))o->cb604)(o, target->handle38) == 0)) {
        RangeResetPending(o->conditions);
        return 1;
    }

    if (o->i22C == 0 || fn_800B7098(((HostObj*)o->i22C)->handle38, o->handle38, target->handle38, 0) == 0) {
        return 1;
    }

    if (FollowLineCheckActorDist(o, FollowGetTargetObj(o->conditions), 0.8f) != 0 &&
        fn_8029B3B0(o, 0x73B1E248) != 0) {
        ConditionUpdateBit(o->conditions, 0, 1);
        ConditionUpdateBit(o->conditions, 3, 1);
        ConditionUpdateBit(o->conditions, 4, 1);
        if (fn_80162940(o->anim894, 2) != 0 && fn_80162940(o->anim894, 8) != 0 &&
            o->f5B8 > (float)rand() / 32767.0f) {
            fn_80162610(o, o->anim894, 2);
        } else if (fn_80162940(o->anim894, 1) != 0 && fn_80162940(o->anim894, 4) != 0) {
            fn_80162610(o, o->anim894, 1);
        }
    } else {
        fn_80162610(o, o->anim894, 0);
        ConditionUpdateBit(o->conditions, 0, 0);
    }

    if (o->i220 == 2) {
        o->cb10C = fn_800C748C;
        if ((FollowGetTargetObj(o->conditions) != (void*)o->i22C || o->i288 != o->i21C) && o->i21C != 0) {
            o->i288 = o->i21C;
            fn_800BC56C(o, o->i22C);
            ConditionUpdateBit(o->conditions, 0x17, 1);
        }
        if (fn_800BAF40(o) == -1 && o->i21C != 0) {
            o->i288 = 0;
        }
        if (o->f140 >= 500.0f) {
            fn_800BBCA8(o);
            o->i220 = 0;
            return 1;
        }
    } else if (o->i220 == 0) {
        return 1;
    }
    return 0;
}

// twin of u_802D8C7C ActorFollowBegin__FPv
bool HostResetFollowC(HostObj* owner) {
    if (owner == 0)
        return 0;
    HostObj* self = (HostObj*)owner;
    StateData* st = self->ptr130;
    self->cb10C = FollowOffsetUpdate;
    st->unk14 = 0.0f;
    self->i288 = 0;
    self->i21C = 0;
    self->i220 = 0;
    fn_800BBCA8(self);
    self->cb10C = FollowOffsetUpdate;
    ConditionUpdateBit(self->conditions, 0x16, 0);
    fn_8029B070(self, 0x73b1e248);
    fn_8029B070(self, 0x13e6b);
    return 1;
}

bool HostEnterGrab(HostObj* o) {
    if (o == 0) {
        return false;
    }
    o->ptr130->unk00 = 3;
    fn_8029B3B0(o, 0x13E6B);
    ConditionUpdateBit(o->conditions, 4, 1);
    ConditionUpdateBit(o->conditions, 0x16, 1);
    ConditionUpdateBit(o->conditions, 0x17, 1);
    HostObj* t = (HostObj*)FollowGetTargetObj(o->conditions);
    if (t != 0) {
        int id = fn_800B84E4(o->handle38, t->handle38, 0);
        if (id != -1) {
            RideMsg m;
            memset(&m, 0, 0x20);
            m.id = id;
            m.tag = 0x13E6B;
            SendMsg(o->handle38, 0x1800, &m);
        }
    }
    return true;
}

// Update of state 2: switches to the slot holding the target when it changed, then checks the distance to it.
extern "C" int fn_802A0378(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    int slot;
    void* target = FollowGetTargetObj(o->conditions);
    slot = fn_800B26B8(o);
    if (target == 0) {
        ConditionUpdateBit(o->conditions, 4, 0);
        return 1;
    }
    if (slot <= 1) {
        fn_800B22F8(o, slot);
        if (fn_800B1EF4(o, slot) == 0) {
            int held;
            fn_800B261C(o, slot, &held);
            if (target != 0 && target != (void*)held) {
                fn_800B1F20(o, slot);
                fn_800B2418(5000.0f, o, slot);
                fn_800B1AB8(-1.0f, o, slot, 1);
            }
        }
    } else if (fn_800B1EF4(o, slot) == 0) {
        return 1;
    }
    if (FollowLineCheckActorDist(o, target, 1.0f) != 0 &&
        OwnerValue((Owner*)o, target) < (float)((HostDesc*)o->iC4)->unkC8 && fn_800B2454(o, slot) == 0 &&
        fn_80162940(o->anim894, 0x80) == 0) {
        return 1;
    }
    if (fn_800BAF40(o) == -1) {
        return 1;
    }
    o->i288 = 3;
    return 0;
}

bool CondObjActivate(CondObj* o) {
    if (o == 0) {
        return false;
    }
    fn_8029B070(o, 0x13E6B);
    fn_800BBCA8(o);
    return true;
}

int HostEnterRide(void* oArg) {
    if (oArg == 0) {
        return 0;
    }
    HostObj* o = (HostObj*)oArg;
    o->ptr130->unk00 = 2;
    ConditionUpdateBit(o->conditions, 3, 1);
    ConditionUpdateBit(o->conditions, 0x17, 0);
    fn_8029B3B0(o, 0x13E6B);
    void* t = FollowGetTargetObj(o->conditions);
    if (t != 0) {
        FollowSetTargetObj(o->conditions, t);
        fn_800BC56C(o, (int)t);
    }
    if (o->i220 == 4) {
        o->i220 = 0;
    }
    return 1;
}

bool CondObjNotBusy(CondObj* o) {
    if (o == 0) {
        return false;
    }
    fn_800C9ED0(o);
    return HasCondition(o->conditions, 0x2C) == 0;
}

bool HostResetFloat(HostObj* o) {
    if (o == 0) {
        return false;
    }
    o->ptr130->unk10 = lbl_804DA7C0;
    ConditionUpdateBit(o->conditions, 4, 1);
    fn_80162610(o, o->anim894, 0);
    fn_8029B070(o, 0x73B1E248);
    return true;
}

// twin of u_802D8C7C FollowWaitStateEnter__FP5Owner
extern "C" int fn_802A0700(HostObj* owner)
{
    HostObj* self = (HostObj*)owner;
    StateData* st;
    int index;
    HostObj* t;

    if (self == 0)
        return 0;

    st = self->ptr130;
    self->i288 = 0;
    if (FollowGetTargetObj(self->conditions) != 0) {
        self->f240 = 0.0f;
        self->f244 = 0.0f;
        self->f248 = 0.0f;
        fn_800BBCA8(self);
    }

    st->unk00 = 8;
    st->unk00 = 9;
    st->unk08 = 0;
    st->unk10 = 0.0f;
    st->unk18 = 0.0f;

    ConditionUpdateBit(self->conditions, 4, 0);
    ConditionUpdateBit(self->conditions, 0x17, 1);
    ConditionSetBit(self->conditions, 0x2b, 1);
    ConditionSetBit(self->conditions, 0x2c, 1);
    fn_80162610(self, self->anim894, 0);
    if (self->i220 == 4)
        self->i220 = 0;

    index = fn_800B26B8(self);
    if (index < 4 && fn_800B1EF4(self, index) == 0) {
        fn_800B1F20(self, index);
        fn_800B1AB8(-1.0f, self, index, 1);
        fn_800B261C(self, index, (int*)&t);
        if (t != 0)
            fn_800C9FC0(self, (void*)t->handle38, 10000.0f);
    }
    return 1;
}
// twin of u_802D8C7C FollowSearchStateUpdate__FP5Owner
extern "C" u32 fn_802A0870(HostObj* owner)
{
    HostObj* self = (HostObj*)owner;
    StateData* st;
    HostObj* target;
    int index;

    if (self == 0)
        return 0;

    st = self->ptr130;
    if (fn_8029B140(self, 0x73b1e248u) == 0)
        return 1;

    target = (HostObj*)FollowGetTargetObj(self->conditions);
    if (target == 0 ||
        (self->cb604 != 0 &&
         ((int (*)(HostObj*, int))self->cb604)(self, target->handle38) == 0)) {
        RangeResetPending(self->conditions);
        return 1;
    }

    index = fn_800B26B8(self);
    if (index != 4) {
        if (fn_800B1EF4(self, index) == 0) {
            fn_800B261C(self, index, (int*)&target);
            fn_800B22F8(self, index);
            if (target != 0 && fn_800B22F8(self, index) <= 1) {
                fn_800B2418(5000.0f, self, index);
                fn_800B1F20(self, index);
                fn_800B1AB8(-1.0f, self, index, 1);
                FollowSetTargetObj(self->conditions, target);
                if (st->unk10 > 3000.0f)
                    return 1;
            }
        } else {
            if (fn_800B2454(self, index) != 0 && st->unk10 > 3000.0f)
                return 1;
            fn_800B2418(5000.0f, self, index);
        }
    }

    fn_800C9ED0(self);
    if (FollowLineCheckActorDist(self, target, 0.8f) == 0)
        return st->unk10 > 3000.0f;

    if (fn_80162940(self->anim894, 2) != 0 &&
        fn_80162940(self->anim894, 8) != 0) {
        if (self->f5B8 > (float)rand() / 32767.0f) {
            fn_80162610(self, self->anim894, 2);
            goto CheckConditionBits;
        }
    }

    if (fn_80162940(self->anim894, 1) != 0 &&
        fn_80162940(self->anim894, 4) != 0) {
        fn_80162610(self, self->anim894, 1);
    } else {
        if (Fn800F7DEC(self->i8EC, self->i8F0, 0x20ee36, OwnerId((Owner*)self), 0) ==
            0xc0becf7eu)
            return 1;
    }

CheckConditionBits:
    if ((fn_80162940(self->anim894, 0x800) != 0 ||
         fn_80162940(self->anim894, 0x400) != 0) &&
        st->unk10 > 3000.0f)
        return 1;
    return 0;
}
bool HostResetFloatB(HostObj* o) {
    if (o == 0) {
        return false;
    }
    o->ptr130->unk10 = lbl_804DA7C0;
    ConditionUpdateBit(o->conditions, 4, 0);
    ConditionSetBit(o->conditions, 0x2A, 0);
    fn_80162610(o, o->anim894, 0);
    fn_8029B070(o, 0x73B1E248);
    return true;
}

// twin of u_802D8C7C FollowSearchTimerArm__FP5Owner
extern "C" u32 fn_802A0BF4(HostObj* owner)
{
    HostObj* self = (HostObj*)owner;
    StateData* st;
    int index;
    TargetRef* target;

    if (self == 0)
        return 0;

    st = self->ptr130;
    self->i288 = 0;
    st->unk00 = 8;
    st->unk08 = 0;
    st->unk10 = 0.0f;
    ConditionUpdateBit(self->conditions, 4, 1);
    ConditionUpdateBit(self->conditions, 3, 1);
    ConditionUpdateBit(self->conditions, 0x17, 1);
    ConditionSetBit(self->conditions, 0x2a, 1);
    fn_8029B3B0(self, 0x73b1e248u);
    if (self->i220 == 4)
        self->i220 = 0;

    index = fn_800B26B8(self);
    if (index < 4 && fn_800B1EF4(self, index) == 0) {
        fn_800B1F20(self, index);
        fn_800B1AB8(-1.0f, self, index, 1);
        fn_800B261C(self, index, (int*)&target);
        if (target != 0)
            fn_800C9FC0(self, (void*)target->unk38, 10000.0f);
    }
    return 1;
}
// The part of the action state at +0x894 read here.
struct HostActionState {
    u8 pad00[0x1E];
    u16 minRange;       // 0x1E
    u16 maxRange;       // 0x20
};

// Update of state 1: acts on the target once it is in line, with the chosen action deciding how it is approached.
extern "C" int fn_802A0D2C(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    if (fn_8029B140(o, 0x73B1E248) == 0) {
        return 1;
    }
    HostObj* target = (HostObj*)FollowGetTargetObj(o->conditions);
    if (target == 0 ||
        (o->cb604 != 0 && ((int (*)(HostObj*, int))o->cb604)(o, target->handle38) == 0)) {
        RangeResetPending(o->conditions);
        return 1;
    }

    int slot = fn_800B26B8(o);
    if (slot != 4) {
        if (fn_800B1EF4(o, slot) == 0) {
            fn_800B261C(o, slot, (int*)&target);
            fn_800B22F8(o, slot);
            if (target != 0 && fn_800B22F8(o, slot) <= 1) {
                fn_800B2418(5000.0f, o, slot);
                fn_800B1F20(o, slot);
                fn_800B1AB8(-1.0f, o, slot, 1);
                FollowSetTargetObj(o->conditions, target);
                return 1;
            }
        } else {
            if (fn_800B2454(o, slot) != 0) {
                return 1;
            }
            fn_800B2418(5000.0f, o, slot);
        }
    }

    fn_800C9ED0(o);
    if (FollowLineCheckActorDist(o, target, 0.8f) == 0) {
        return 1;
    }

    if (fn_80162940(o->anim894, 2) != 0 && fn_80162940(o->anim894, 8) != 0 &&
        o->f5B8 > (float)rand() / 32767.0f) {
        fn_80162610(o, o->anim894, 2);
    } else if (fn_80162940(o->anim894, 1) != 0 && fn_80162940(o->anim894, 4) != 0) {
        fn_80162610(o, o->anim894, 1);
    } else if (Fn800F7DEC(o->i8EC, o->i8F0, 0x20EE36, OwnerId((Owner*)o), 0) == 0xC0BECF7E) {
        return 1;
    }

    if (fn_80162940(o->anim894, 0x800) != 0) {
        ConditionUpdateBit(o->conditions, 0x1D, 1);
        fn_800BC56C(o, (int)target);
        ConditionUpdateBit(o->conditions, 0x17, 1);
        o->i288 = 3;
    } else if (fn_80162940(o->anim894, 0x400) != 0) {
        HostMotion* m = (HostMotion*)o;
        Vec3 aim;
        Vec3 dir;
        int hit;
        int part;
        float frac;
        dir.x = target->pos24;
        dir.y = target->pos28;
        dir.z = target->pos2C;
        dir.x = m->pos.x - dir.x;
        dir.y = m->pos.y - dir.y;
        dir.z = m->pos.z - dir.z;
        fn_800E1098(&dir, &dir, 2000.0f);
        aim.x = dir.x + m->pos.x;
        aim.y = dir.y + m->pos.y;
        aim.z = dir.z + m->pos.z;
        if (fn_800BB218(o, o->i2C4, &m->pos, &aim, o, &frac, &hit, &part, m->f900) != 0) {
            float rest = fn_800E1020(&dir);
            rest *= 1.0f - frac;
            fn_800BAFF8(frac, rest, o, &dir, hit, part, &aim);
        }
        if (fn_800BF2D0(&aim) == fn_800BF2D0(&m->pos)) {
            ConditionUpdateBit(o->conditions, 0x1D, 1);
            fn_800BC5A8(o, &aim);
            ConditionUpdateBit(o->conditions, 0x17, 1);
            o->i288 = 3;
        }
    } else if (fn_800BAF40(o) != -1) {
        float value = OwnerValue((Owner*)o, target);
        if (o->f140 >= 500.0f) {
            ConditionUpdateBit(o->conditions, 0x1D, 0);
            fn_800BBCA8(o);
        }
        HostActionState* action = (HostActionState*)o->anim894;
        if (MemFlagIsSet(o->conditions, 0x1D) != 0 && value > action->minRange && value < action->maxRange) {
            ConditionUpdateBit(o->conditions, 0x1D, 0);
            fn_800BBCA8(o);
        }
    }
    return 0;
}

bool HostReset(void* owner) {
    if (owner == 0) {
        return false;
    }
    HostObj* o = (HostObj*)owner;
    ConditionUpdateBit(o->conditions, 4, 0);
    fn_80162610(owner, o->anim894, 0);
    fn_8029B070(o, 0x73B1E248);
    return true;
}

// Entry of state 1: starts a random 300-800 ms timer and aims at the target of the slot in use.
extern "C" int fn_802A12BC(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    StateData* st = o->ptr130;
    o->i288 = 3;
    st->unk00 = 1;
    st->unk08 = 0;
    st->unk0c = 500.0f * ((float)rand() / 32767.0f) + 300.0f;

    ConditionUpdateBit(o->conditions, 4, 1);
    ConditionUpdateBit(o->conditions, 3, 1);
    ConditionUpdateBit(o->conditions, 0x17, 1);

    fn_8029B3B0(o, 0x73B1E248);
    if (o->i220 == 4) {
        o->i220 = 0;
    }

    int slot = fn_800B26B8(o);
    if (slot < 4 && fn_800B1EF4(o, slot) == 0) {
        fn_800B1F20(o, slot);
        fn_800B1AB8(-1.0f, o, slot, 1);
        TargetRef* target;
        fn_800B261C(o, slot, (int*)&target);
        if (target != 0) {
            fn_800C9FC0(o, (void*)target->unk38, 10000.0f);
        }
    }
    return 1;
}
// Update of state 0: with no slot in use, drops a lost or refused target and checks the state's range limit.
extern "C" int fn_802A1418(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    StateData* st = o->ptr130;
    if (o->i220 != 0) {
        return 1;
    }
    int slot = fn_800B26B8(o);
    if (slot != 4) {
        if (fn_800B1EF4(o, slot) == 0) {
            return 1;
        }
    } else {
        TargetRef* target = (TargetRef*)FollowGetTargetObj(o->conditions);
        if (target == 0 ||
            (o->cb604 != 0 && ((int (*)(HostObj*, int))o->cb604)(o, target->unk38) == 0)) {
            RangeResetPending(o->conditions);
            if (st->unk1c > st->unk20) {
                return 1;
            }
            if (MemFlagIsSet(o->conditions, 5) != 0) {
                return 1;
            }
        }
    }
    fn_800BBCA8(o);
    return 1;
}

bool HostClearBits(HostObj* o) {
    if (o == 0) {
        return false;
    }
    ConditionUpdateBit(o->conditions, 4, 0);
    ConditionUpdateBit(o->conditions, 0x16, 0);
    return true;
}

// Entry of state 0: stops the path, takes the slot's target over if it answers with flag 2, and faces it.
extern "C" int fn_802A1568(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    if (o == 0) {
        return 0;
    }
    StateData* st = o->ptr130;
    o->i288 = 0;
    fn_800BBCA8(o);

    int slot = fn_800B26B8(o);
    if (slot != 4) {
        HostObj* target;
        fn_800B261C(o, slot, (int*)&target);
        if (target != 0) {
            Msg400 q;
            if (SendMsg(target->handle38, 0x400, &q) != 0 && (q.flags & 2)) {
                FollowSetTargetObj(o->conditions, target);
            }
        }
    }

    ConditionUpdateBit(o->conditions, 3, 1);
    ConditionUpdateBit(o->conditions, 0x16, 1);
    st->unk00 = 0;
    return 1;
}

// Square root through the paired-single estimates (stand-in for the FastSqrt asm block, which may only be
// used once the whole unit matches).
static inline float HostSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres((float)__frsqrte(x));
    }
    return r;
}

// How the target stands: 3 none or refused, 1 too near, 2 not reachable from here, 0 in reach.  Takes over the
// target of the slot first.  Inline evidence: its own copy of the object pointer (r26) and one shared exit.
static inline int HostClassifyTarget(void* self) {
    HostObj* o = (HostObj*)self;
    int slot;
    HostObj* target = (HostObj*)FollowGetTargetObj(o->conditions);
    slot = fn_800B26B8(o);
    if (slot != 4 && fn_800B1EF4(o, slot) == 0) {
        fn_800B1F20(o, slot);
        HostObj* held;
        fn_800B261C(o, slot, (int*)&held);
        int state = fn_800B22F8(o, slot);
        fn_800B1ED4(o, slot);
        if (held != 0 && state <= 1) {
            FollowSetTargetObj(o->conditions, held);
            target = held;
        }
    }
    if (target == 0 ||
        (o->cb604 != 0 && ((int (*)(HostObj*, int))o->cb604)(o, target->handle38) == 0)) {
        RangeResetPending(o->conditions);
        return 3;
    }
    float dist = OwnerValue((Owner*)o, target);
    if (dist < o->f5D4) {
        return 1;
    }
    if (dist > (float)((HostDesc*)o->iC4)->unkC8 || fn_800B2454(o, slot) != 0 ||
        fn_80162940(o->anim894, 0x80) != 0 || FollowLineCheckActorDist(o, target, 1.0f) == 0) {
        return 2;
    }
    return 0;
}

// Chooses the next host state from how the target stands, the current state and its timers.
extern "C" int fn_802A163C(void* oArg) {
    HostObj* o = (HostObj*)oArg;
    StateData* st = o->ptr130;
    int kind = HostClassifyTarget(oArg);
    fn_800B26B8(o);
    HostObj* target = (HostObj*)FollowGetTargetObj(o->conditions);
    Vec3 pos;
    float pitch;
    float yaw;
    if (target != 0) {
        pos.x = target->pos24;
        pos.y = target->pos28;
        pos.z = target->pos2C;
        ActorAimOffset3D(o, &pos.x, &yaw, &pitch);
    } else {
        pitch = 3.4028235e38f;
        yaw = -1.0f;
    }

    switch (kind) {
    case 0:
        if (Fn800F7DEC(o->i8EC, o->i8F0, 0x20EE36, OwnerId((Owner*)o), 0) == 0xC0BECF7E) {
            if (st->unk00 == 4) {
                return 5;
            }
            if (fn_8029B3B0(o, 0x13E6B) != 0 && o->f140 < 500.0f && target != 0) {
                float dist;
                int id = fn_800B84E4(o->handle38, target->handle38, &dist);
                HostDesc* desc = (HostDesc*)o->iC4;
                float speed = fn_8008F090(fn_800A1BC8(desc->i14, desc->i1C, 0x51979943, 0, 0));
                dist = HostSqrt(dist);
                if (id != -1 && speed > 1000.0f * (dist / ((HostDesc*)o->iC4)->speed)) {
                    return 4;
                }
            }
            return 5;
        }
        if (MemFlagIsSet(o->conditions, 0x24) != 0) {
            ConditionUpdateBit(o->conditions, 0x24, 0);
            if ((float)rand() / 32767.0f < o->f5B4 || st->unk14 < 1000.0f || fn_8029B3B0(o, 0x13E6B) == 0 ||
                o->f140 >= 500.0f) {
                if ((float)rand() / 32767.0f < 0.142857f && st->unk10 > 3000.0f &&
                    fn_8029B3B0(o, 0x73B1E248) != 0) {
                    return 8;
                }
                if (st->unk18 > 6000.0f && __fabsf(yaw) < 40.0f) {
                    return 9;
                }
            } else {
                return 3;
            }
        }
        if (fn_8029B3B0(o, 0x73B1E248) != 0) {
            return 1;
        }
        if (st->unk14 > 1000.0f && fn_8029B3B0(o, 0x13E6B) != 0 && o->f140 < 500.0f) {
            if (__fabsf(ActorAimAngleToPos(target, &((HostMotion*)o)->pos)) > 40.0f) {
                return 6;
            }
            if (fn_800B84E4(o->handle38, target->handle38, 0) != -1) {
                return 3;
            }
        }
        return 0;
    case 1:
        if (Fn800F7DEC(o->i8EC, o->i8F0, 0x20EE36, OwnerId((Owner*)o), 0) == 0xC0BECF7E) {
            if (st->unk18 > 6000.0f && __fabsf(yaw) < 40.0f) {
                return 9;
            }
            return 5;
        }
        if (MemFlagIsSet(o->conditions, 0x24) != 0) {
            ConditionUpdateBit(o->conditions, 0x24, 0);
            if (st->unk18 > 6000.0f && __fabsf(yaw) < 40.0f) {
                return 9;
            }
        }
        fn_8029B218(o, 0x73B1E248);
        return 1;
    case 2:
        if (fn_8029B3B0(o, 0x13E6B) != 0 && o->f140 < 500.0f) {
            if ((MemFlagIsSet(o->conditions, 0x2A) != 0 && o->i2C4 != fn_800BF2D0(&pos)) || st->unk00 == 2) {
                if (st->unk00 != 6) {
                    return 6;
                }
            } else {
                return 2;
            }
        } else {
            return 0;
        }
    case 3: {
        if (st->unk1c > st->unk20 || MemFlagIsSet(o->conditions, 5) != 0) {
            return 10;
        }
        int next = 0;
        if (o->i5E8 != -1) {
            next = 7;
        }
        return next;
    }
    default:
        return 1;
    }
}
extern "C" void MusicPause();
extern "C" void fn_8016F6A0(int v);
extern "C" void fn_80170E60(int v);
void AudioPauseAll() {
    MusicPause();
    fn_8016F6A0(0);
    fn_80170E60(0);
}

extern "C" void MusicResume();

// Pushes a new level-state value (1..8) on the 5-deep stack and returns the previous top.
static inline int LevelFlagNextDepth() {
    return gLevelFlagDepth + 1;
}

int LevelFlagPush(int v) {
    if (v <= 0 || v >= 9) {
        return 0;
    }
    int n = LevelFlagNextDepth();
    gLevelFlagStack[gLevelFlagDepth] = lbl_804D572C;
    lbl_804D5730 = v;
    gLevelFlagDepth = n < 5 ? n : 5;
    if (v == 3) {
        MusicResume();
        fn_8016F6A0(1);
        fn_80170E60(1);
    }
    return gLevelFlagStack[gLevelFlagDepth - 1];
}

extern void* lbl_804D3858;
void* LevelSlotCurrent() {
    return lbl_804D3858;
}

extern "C" char lbl_803C32B8[];

// Index of the current level slot (0x60-byte entries).
extern "C" int fn_802A1E90(void) {
    return ((char*)lbl_804D3858 - lbl_803C32B8) / 0x60;
}

extern "C" void* fn_802A1EBC(u32 index);
void* fn_802A1EBC(u32 index) {
    if ((int)index >= 0 && index < 10) {
        lbl_804D3858 = lbl_803C32B8 + index * 0x60;
        fn_8016EDD4(*(int*)lbl_804D3858);
    }
    return lbl_804D3858;
}

extern "C" char* strchr(const char* s, int c);
extern "C" char* strrchr(const char* s, int c);
extern char lbl_804A46B8[];

// Returns the file-name part of the current level path, without extension.
char* LevelFileName() {
    strcpy(lbl_804A46B8, lbl_804A4598);
    char* dot = strchr(lbl_804A46B8, '.');
    if (dot != 0) {
        *dot = 0;
    }
    char* slash = strrchr(lbl_804A46B8, '/');
    if (slash != 0) {
        return slash + 1;
    }
    slash = strrchr(lbl_804A46B8, '\\');
    if (slash != 0) {
        return slash + 1;
    }
    return lbl_804A46B8;
}

void LevelNameSet(const char* name) {
    strcpy(lbl_804A4598, name);
}

extern char lbl_804A4698[];
char* LevelNameBuffer2() {
    return lbl_804A4698;
}

void LevelName2Set(const char* name) {
    strncpy(lbl_804A4698, name, 0x1F);
    lbl_804A4698[0x1F] = 0;
}

extern float lbl_804DA820;
float TimeScaleValue() {
    if (lbl_804D3868 != 0) {
        return lbl_804D3864;
    }
    return lbl_804DA820;
}

// The 0x30-byte block at the start of a node; message 0x411 copies it out.
struct NodeHdr {
    int a[8];
    int b;
    int c[2];
    int d;
};

// One spark of a type-0x61 node (158 of them fill +0xC8..+0xF98).
struct ListSpark {
    Vec3 pos;       // 0x00
    float life;     // 0x0C: distance left to travel, 0 when unused
    float angle;    // 0x10: degrees
    float scale;    // 0x14
};

// A node of the type-0x61 list (the twin of the type-0x62 actors of u_802A815C).
struct ListNode {
    NodeHdr hdr;                  // 0x00
    void (*handler)(int, int*);   // 0x30
    char pad34[4];
    int id;                       // 0x38
    IVec3* posPtr;                // 0x3C: points at pos
    char pad40[4];
    int i44;                      // 0x44
    char pad48[4];
    int i4C;                      // 0x4C
    IVec3 pos;                    // 0x50
    IVec3 size;                   // 0x5C
    int state;                    // 0x68
    int i6C;                      // 0x6C
    void* ptr70;                  // 0x70: points at v80
    int i74;                      // 0x74
    char pad78[0x80 - 0x78];
    Vec3 v80;                     // 0x80
    Vec3 v8C;                     // 0x8C
    Vec3 v98;                     // 0x98
    Vec3 vA4;                     // 0xA4
    Vec3 vB0;                     // 0xB0
    Vec3 vBC;                     // 0xBC
    ListSpark path[158];          // 0xC8
    float fF98;                   // 0xF98
    float fF9C;                   // 0xF9C
    float fFA0;                   // 0xFA0
    float fFA4;                   // 0xFA4
    float fFA8;                   // 0xFA8: height of the box
    int iFAC;                     // 0xFAC
    ListNode* next;     // 0xFB0
    ListNode* prev;     // 0xFB4
};
extern ListNode* lbl_804D5740;
extern int lbl_804D5744;
extern "C" void fn_8000F60C(int id);
extern "C" int fn_8021284C(int id);
extern "C" int fn_802A2210(int id, int msg, int* data, int param);
extern "C" void fn_80026660(int a, int (*fn)(int, int, int*, int), int b);
extern "C" int fn_802A2638(int id, int* data);
extern "C" int fn_802A2A7C(int id, int* data);
extern "C" int fn_802A2C94(int id, int* data, int owner);
extern "C" void fn_802A3688(void* node);
extern "C" int fn_80212730(int id);
extern "C" int fn_802127A0(int id, int anim, int arg, int* out, int a, int b, int c);
extern "C" int fn_80212814(int id, int anim, int arg, int a, int b, int c);
extern "C" void fn_8000F874();
void DeferAdd(int kind, Vec3* pos, void (*fn)(void*), void* obj);
extern "C" void fn_800A025C(Vec3* out, PlaceF* mtx, int column);
extern "C" void* memcpy(void* dst, const void* src, u32 n);
void ActorFn800231A8(Actor* a);
extern float lbl_804D5748;      // last update's time step
void ActorMsgForward(int a, int* b);
void ActorUnlinkOwnerObjects(Actor* a);                 // 0x80022FF0

// Frees every node of the global list.
static inline void ListFreeAll() {
    ListNode* n;
    while ((n = lbl_804D5740) != 0) {
        if (lbl_804D5740 != 0) {
            fn_8000F60C(AssetFind(0xF2E2BEB8, 0xFAC4DCB6));
            fn_8021284C(n->id);
            ActorUnlinkOwnerObjects((Actor*)n);
            if (n->next != 0) {
                n->next->prev = n->prev;
            }
            if (n->prev != 0) {
                n->prev->next = n->next;
            }
            if (lbl_804D5740 == n) {
                lbl_804D5740 = n->next;
            }
            VFree(n);
        }
    }
}

extern "C" void fn_802A20A4(void);
void fn_802A20A4(void) {
    ListFreeAll();
}

extern "C" void fn_802A214C(void);
void fn_802A214C(void) {
    ListFreeAll();
    lbl_804D5744 = 0;
    fn_80026660(0x61, fn_802A2210, 0);
}

// Look up a node by its low 24-bit id.
static inline ListNode* ListFind(int id) {
    for (ListNode* n = lbl_804D5740; n != 0; n = n->next) {
        if ((n->id & 0xFFFFFF) == id) {
            return n;
        }
    }
    return 0;
}

static inline void IVec3Set(IVec3* v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Allocate and link a fresh node.  Returns its id, or 0 on failure.
static inline int ListCreate() {
    ListNode* n = (ListNode*)VAlloc(0xFB8);
    if (n != 0) {
        lbl_804D5744++;
        memset(n, 0, 0xFB8);
        n->id = (lbl_804D5744 & 0xFFFFFF) | 0x61000000;
        n->handler = ActorMsgForward;
        n->i44 = -1;
        n->posPtr = &n->pos;
        n->i4C = 0x44;
        n->state = 0;
        n->i6C = 1;
        n->fF9C = 40.0f;
        n->fFA0 = 600.0f;
        n->fFA4 = 1000.0f;
        n->fFA8 = 2000.0f;
        n->iFAC = 0;
        IVec3Set(&n->pos, -100, 0, -100);
        IVec3Set(&n->size, 100, (int)n->fFA8, 100);
        n->ptr70 = &n->v80;
        n->i74 = 3;
        AssetFind(0xF2E2BEB8, 0xFAC4DCB6);
        fn_8000F874();
        n->next = lbl_804D5740;
        if (lbl_804D5740 != 0) {
            lbl_804D5740->prev = n;
        }
        lbl_804D5740 = n;
        return n->id;
    }
    return 0;
}

// msg 0x400: hand back the node itself.
static inline int ListGetMsg(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* n = ListFind(id);
    if (n != 0) {
        data[0] = (int)n;
        return 1;
    }
    return 0;
}

// msg 0: queue the node's renderer.
static inline int ListDrawMsg(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* n = ListFind(id);
    if (n != 0) {
        DeferAdd(1, &n->v80, fn_802A3688, n);
    }
    return 0;
}

// msg 0x411: copy the node's header block out.
static inline int ListGetHdrMsg(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* n = ListFind(id);
    if (n != 0) {
        *(NodeHdr*)(data + 4) = n->hdr;
        return 1;
    }
    return 0;
}

// msg 0x415: attach, detach or stop the node's owner link.
static inline int ListOwnerMsg(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* n = ListFind(id);
    if (n != 0) {
        int arg = data[1];
        if (arg != -1) {
            if (data[3] != 0) {
                return fn_802127A0(n->id, arg, data[2], data + 4, 1, 0, 0);
            }
            return fn_80212814(n->id, arg, data[2], 1, 0, 0);
        }
        return fn_8021284C(n->id);
    }
    return 0;
}

// msg 0x41E: create a new node.
static inline int ListCreateMsg(int id, int* data) {
    switch (data[1]) {
    case 0x12D80:
        data[3] = ListCreate();
        break;
    default:
        return 0;
    }
    return 1;
}

// Message handler for the type-0x61 nodes: find, query, create and dispatch.
extern "C" int fn_802A2210(int id, int msg, int* data, int param) {
    id &= 0xFFFFFF;
    data[0] = (int)ListFind(id);
    int agent = id | 0x61000000;

    switch (msg) {
    case 0x400:
        return ListGetMsg(agent, data);
    case 0:
        return ListDrawMsg(agent, data);
    case 0x414:
        return fn_802A2C94(agent, data, fn_80212730(agent));
    case 0x415:
        return ListOwnerMsg(agent, data);
    case 0x411:
        return ListGetHdrMsg(agent, data);
    case 0x413:
        return fn_802A2A7C(agent, data);
    case 0x41D:
        return fn_802A2638(agent, data);
    case 0x41E:
        return ListCreateMsg(agent, data);
    }
    return 0;
}
// msg 0x41D: destroy the node, start or finish a copy of it, or switch its box sizes.
extern "C" int fn_802A2638(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* obj = ListFind(id);

    switch (data[1]) {
    case 0x210E6C:
        if (obj != 0) {
            fn_8000F60C(AssetFind(0xF2E2BEB8, 0xFAC4DCB6));
            fn_8021284C(obj->id);
            ActorUnlinkOwnerObjects((Actor*)obj);
            if (obj->next != 0) {
                obj->next->prev = obj->prev;
            }
            if (obj->prev != 0) {
                obj->prev->next = obj->next;
            }
            if (lbl_804D5740 == obj) {
                lbl_804D5740 = obj->next;
            }
            VFree(obj);
        }
        break;
    case 0x7A281983:
        if (data[3] != 0 && obj->state == 0) {
            obj->state = 1;
            obj->fF98 = 0.0f;
            obj->i6C = 1;
            break;
        }
        if (data[3] == 0 && obj->state == 1) {
            int out[4];
            int newId = ListCreate();
            ListNode* n = ListFind(newId & 0xFFFFFF);

            if (n != 0) {
                *(float*)(out + 1) = lbl_804D5748;
                n->state = 2;
                memcpy(&n->v80, &obj->v80, 0x24);
                memcpy(&n->vA4, &obj->vA4, 0x24);
                memcpy(n->path, obj->path, 0xED0);
                n->hdr = obj->hdr;
                fn_80212814(n->id, fn_80212730(obj->id), -1, 1, 0, 0);
                ActorFn800231A8((Actor*)n);
                fn_802A2C94(n->id, out, fn_80212730(obj->id));
            }
            obj->state = 0;
            memset(obj->path, 0, 0xED0);
        }
        break;
    case 0x3F08D2D:
        if (data[3] != 0) {
            obj->fF9C = 5.0f;
            obj->fFA0 = 40.0f;
            obj->fFA4 = 150.0f;
            obj->fFA8 = 35.0f;
            obj->iFAC = 1;
        } else {
            obj->fF9C = 40.0f;
            obj->fFA0 = 600.0f;
            obj->fFA4 = 1000.0f;
            obj->fFA8 = 2000.0f;
            obj->iFAC = 0;
        }
        break;
    default:
        return 0;
    }
    return 1;
}

void ActorMsgForward(int a, int* b) {
    fn_802A2210(*(int*)(*b + 0x38), a, b, 0);
}

// msg 0x413: copy the caller's transform into the node and rebuild its two world-space box points.
extern "C" int fn_802A2A7C(int id, int* data) {
    id &= 0xFFFFFF;
    ListNode* a = ListFind(id);
    if (a != 0) {
        if (a->state == 1) {
            a->hdr = *(NodeHdr*)data[1];

            PlaceF mtx;
            ActorGetMatrix((Mtx34*)&mtx, (Actor*)a);

            a->v80 = mtx.pos;
            fn_800A025C(&a->vB0, &mtx, 1);
            float scale = a->fFA8 / 2.0f;
            a->vB0.x *= scale;
            a->vB0.y *= scale;
            a->vB0.z *= scale;
            a->vB0.x += a->v80.x;
            a->vB0.y += a->v80.y;
            a->vB0.z += a->v80.z;

            fn_800A025C(&a->vBC, &mtx, 1);
            float base = a->fFA8;
            a->vBC.x *= base;
            a->vBC.y *= base;
            a->vBC.z *= base;
            a->vBC.x += a->v80.x;
            a->vBC.y += a->v80.y;
            a->vBC.z += a->v80.z;

            if (a->i6C != 0) {
                a->v8C = a->vB0;
                a->v98 = a->vBC;
                a->i6C = 0;
            }
        }
        return 1;
    }
    return 0;
}

// What the sweep of fn_8001F928 hit; the actor comes first.
struct SweepActor {
    char pad00[0x38];
    int id;             // 0x38
};

struct SweepHit {
    SweepActor* actor;  // 0x00
    char pad04[0x2C];
    IVec3 point;        // 0x30: where it was hit
    IVec3 normal;       // 0x3C
};

extern "C" void fn_80122108(float a, float b, float c, float d, float e, float f, int h, int id, Vec3* pos, int k,
                            float g, int id2);
extern float lbl_804D3870;
extern float lbl_804D3874;
int StructCopy18(u32* src, u32* dst);
extern "C" int fn_800201E4(void* actor, Vec3* seg, u32 mask, int (*callback)(u32*, u32*), void* context);
void ViewBezierPoint(double t, int* path, Vec3* out);
extern "C" void fn_8009F7A8(Mtx34* m, Vec3* dir);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);
extern "C" int rand(void);
void ActorRelinkOwners(Actor* a);
// Number of components of v that are not zero.
static inline int VecNonZero(const Vec3* v) {
    return (__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) + (__fabsf(v->z) > 1.1920929e-7f);
}

// Approximate normalize (the form used by u_801CC6D0 and others).
static inline float VecNormalize(Vec3* dst, const Vec3* src) {
    double x, y, z, len;
    float inv;

    if (VecNonZero(src) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        return 0.0f;
    }
    x = (double)src->x;
    y = (double)src->y;
    z = (double)src->z;
    {
        double xx = x * x;
        double yy = y * y;
        double zz = z * z;

        len = xx + yy + zz;
    }
    inv = __frsqrte((float)len);
    dst->x = (float)(x * inv);
    dst->y = (float)(y * inv);
    dst->z = (float)(z * inv);
    return __fres(inv);
}

// A point of the node's Bezier path with its distance from the start.
struct PathSample {
    Vec3 pos;       // 0x00
    float dist;     // 0x0C
};

// The helpers of this update are copies of those of its twin Actor62UpdatePath (u_802A815C.cpp).
// v = v * keep + target * take, per axis.
static inline void Vec3Blend(Vec3* v, const Vec3* target, float keep, float take) {
    v->x = v->x * keep + target->x * take;
    v->y = v->y * keep + target->y * take;
    v->z = v->z * keep + target->z * take;
}

// x if it is positive, else 0.
static inline float PosOrZero(float x) {
    return x > 0.0f ? x : 0.0f;
}

// Unlinks and frees a node. Retail tests the node for null again here, after the caller already has.
static inline void ListRemove(ListNode* n) {
    if (n != 0) {
        fn_8000F60C(AssetFind(0xF2E2BEB8, 0xFAC4DCB6));
        ActorUnlinkOwnerObjects((Actor*)n);
        if (n->next != 0) {
            n->next->prev = n->prev;
        }
        if (n->prev != 0) {
            n->prev->next = n->next;
        }
        if (lbl_804D5740 == n) {
            lbl_804D5740 = n->next;
        }
        VFree(n);
    }
}

// msg 0x414: per-frame update of a node's sparks along its path; frees a finished node.
extern "C" int fn_802A2C94(int id, int* data, int owner) {
    id &= 0xFFFFFF;
    ListNode* n = ListFind(id);
    if (n != 0) {
        PathSample samples[32];
        SweepHit hit;
        Mtx34 basis;
        MsgResult reply;
        Vec3 seg[2];

        reply.p = 0;
        SendMsg(owner, 0x400, &reply);

        float dt = *(float*)(data + 1);
        lbl_804D5748 = dt;
        Vec3Blend(&n->v8C, &n->vB0, 0.8f, 0.2f);
        Vec3Blend(&n->v98, &n->vBC, 0.9f, 0.1f);

        int i;
        if (n->state == 1) {
            n->fF98 += dt;
            float rate = 158.0f / n->fFA4;
            float step = n->fFA8 / n->fFA4;
            int count = (int)(n->fF98 * rate);
            float span = (float)count / rate;
            n->fF98 -= span;
            for (i = 0; i < 158 && count != 0; i++) {
                if (0.0f == n->path[i].life) {
                    count--;
                    n->path[i].life = n->fFA8 - step * (span / (float)count);
                    n->path[i].angle = rand() % 360;
                    n->path[i].scale = 1.0f - (float)(rand() % 50 - 25) / 100.0f;
                }
            }
        }

        int alive = 0;
        for (i = 0; i < 158; i++) {
            float life = n->path[i].life - dt * (n->fFA8 / n->fFA4);
            n->path[i].life = life > 0.0f ? life : 0.0f;
            if (n->path[i].life > 0.0f) {
                alive = 1;
            }
        }

        samples[0].pos.x = n->v80.x;
        samples[0].pos.y = n->v80.y;
        samples[0].pos.z = n->v80.z;
        samples[0].dist = 0.0f;
        float tStep = 0.03125f;
        float t = tStep;
        for (i = 1; i < 32; i++) {
            ViewBezierPoint(t, (int*)&n->ptr70, &samples[i].pos);
            Vec3 d;
            d.x = samples[i].pos.x - samples[i - 1].pos.x;
            d.y = samples[i].pos.y - samples[i - 1].pos.y;
            d.z = samples[i].pos.z - samples[i - 1].pos.z;
            samples[i].dist = samples[i - 1].dist + fn_800E1020(&d);
            t += tStep;
        }

        seg[0].x = samples[0].pos.x;
        seg[0].y = samples[0].pos.y;
        seg[0].z = samples[0].pos.z;
        seg[1].x = samples[31].pos.x;
        seg[1].y = samples[31].pos.y;
        seg[1].z = samples[31].pos.z;
        if (fn_800201E4(reply.p, seg, 0x10000000, StructCopy18, &hit) != 0) {
            Vec3 normal;
            Vec3 toHit;

            normal.x = hit.normal.x;
            normal.y = hit.normal.y;
            normal.z = hit.normal.z;
            VecNormalize(&normal, &normal);
            fn_8009F7A8(&basis, &normal);
            toHit.x = (float)hit.point.x - seg[0].x;
            toHit.y = (float)hit.point.y - seg[0].y;
            toHit.z = (float)hit.point.z - seg[0].z;
            float start = 0.0f;
            float reach = PosOrZero(fn_800E1020(&toHit) - 32.0f);
            if (start == reach) {
                for (i = 1; i < 32; i++) {
                    samples[i].pos.x = samples[0].pos.x;
                    samples[i].pos.y = samples[0].pos.y;
                    samples[i].pos.z = samples[0].pos.z;
                }
            } else {
                for (i = 1; i < 32; i++) {
                    if (samples[i].dist >= start + reach) {
                        samples[i].dist = 0.0f;
                    }
                }
            }
        }

        for (i = 0; i < 158; i++) {
            if (n->path[i].life > 0.0f) {
                float travelled = n->fFA8 - n->path[i].life;
                for (int j = 1; j < 32; j++) {
                    if (samples[j].dist >= travelled) {
                        Vec3 d;
                        d.x = samples[j].pos.x - samples[j - 1].pos.x;
                        d.y = samples[j].pos.y - samples[j - 1].pos.y;
                        d.z = samples[j].pos.z - samples[j - 1].pos.z;
                        fn_800E1098(&d, &d, travelled - samples[j - 1].dist);
                        n->path[i].pos.x = d.x + samples[j - 1].pos.x;
                        n->path[i].pos.y = d.y + samples[j - 1].pos.y;
                        n->path[i].pos.z = d.z + samples[j - 1].pos.z;
                        break;
                    }
                }
            }
        }

        for (i = 0; i < 158; i++) {
            Vec3* pos = &n->path[i].pos;
            if (n->path[i].life > 0.0f && n->iFAC == 0 && i % 40 == 0) {
                float size = (1.0f - n->path[i].life / n->fFA8) * (n->fFA0 - n->fF9C) + n->fF9C;
                fn_80122108(1.0f, 0.75f * size, lbl_804D3870 * 0.125f, lbl_804D3874 * 0.125f, 0.75f, 0.4f,
                            (int)reply.p, owner, pos, 0x11A6B, 1.0f, 0);
            }
        }

        ActorRelinkOwners((Actor*)n);
        if (alive == 0 && n->state == 2) {
            ListRemove(n);
            return 0;
        }
        return 1;
    }
    return 0;
}

// A 0x48-byte state block, copied out whole.
struct Block48 {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;  // 0x00
    int p0[2];   // 0x28
    int p1[2];   // 0x30
    int f10;     // 0x38
    int p2[2];   // 0x3C
    int f11;     // 0x44
};

int StructCopy18(u32* src, u32* dst) {
    *(Block48*)dst = *(Block48*)src;
    return 1;
}

void Draw3DBegin(int texture, void* arg);
void Draw3DEnd(void);
void DrawWorldQuadFlipped(float size, float angle, float* pos, u8 r, u8 g, u8 b, u8 a);

// Draws the sparks of a type-0x61 node: each one grows from fF9C to fFA0 and fades out as its distance runs out.
extern "C" void fn_802A3688(void* node) {
    ListNode* n = (ListNode*)node;
    int i;

    if (n != 0) {
        Draw3DBegin(AssetFind(0xF2E2BEB8, 0xFAC4DCB6), 0);
        for (i = 0; i < 158; i++) {
            ListSpark* spark = &n->path[i];

            if (spark->life > 0.0f) {
                float t = 1.0f - spark->life / n->fFA8;
                float size = n->fF9C + t * (n->fFA0 - n->fF9C);

                size *= spark->scale;
                DrawWorldQuadFlipped(size, spark->angle, &spark->pos.x, 255, 255, 255,
                                     (int)(255.0f * (1.0f - t)));
            }
        }
        Draw3DEnd();
    }
}

struct FxRec;
extern "C" int fn_800C5B6C(float* pos, float radius);
extern "C" int fn_802A3864(void* rec, int kind, float* pos, float* color);
extern int lbl_804D3878;
extern char lbl_804D5758;                      // set once lbl_804D5754 has its value
extern float lbl_804D5754;

// Adds an effect record when fn_800C5B6C accepts it for the range lbl_804D5754.
// Out of line in retail: fn_802A3EFC calls it.
#pragma auto_inline off
extern "C" int fn_802A3778(float* pos, int kind) {
    void* rec;
    float color[4];

    if (lbl_804D5758 == 0) {
        lbl_804D5758 = 1;
        lbl_804D5754 = 256.0f;
    }
    if (fn_800C5B6C(pos, lbl_804D5754) == 0) {
        return 0;
    }
    rec = VAlloc(0x68);
    *(void**)lbl_804D5750->Insert(lbl_804D5750->mUnk0C, 4) = rec;
    if (lbl_804D3878 == 0) {
        return 0;
    }
    if (rec == 0) {
        return 0;
    }
    color[0] = 0.0f;
    color[1] = 0.0f;
    color[2] = 0.0f;
    color[3] = 1.0f;
    fn_802A3864(rec, kind, pos, color);
    return 1;
}
#pragma auto_inline on

struct TexKey {
    u32 key;
    short id;
    short pad;
};
extern "C" TexKey lbl_803C3678[4];

// The values an effect record item takes from its template.
struct FxItemData {
    float pos[3];       // 0x00
    float f0C;          // 0x0C
    float f10;          // 0x10
    float f14;          // 0x14
    float f18;          // 0x18
    int i1C;            // 0x1C
    float f20;          // 0x20
    float f24;          // 0x24
    int i28;            // 0x28
};

struct FxRecItem {
    FxItemData data;    // 0x00
    int handle;         // 0x2C: emitter
};

// Effect record: time left, item count, then the 0x30-byte items.
struct FxRec {
    float time;         // 0x00
    int count;          // 0x04
    FxRecItem items[2]; // 0x08
};

// Emitter description (the view EmitterCreate is given).
struct EmitterDesc {
    Vec3 pos;           // 0x00
    float color[4];     // 0x0C
    char pad1C[0x28 - 0x1C];
    int groupCount;     // 0x28
    struct {
        int texture;    // 0x00
        int pad;
    } groups[8];        // 0x2C
    char pad6C[0xA0 - 0x6C];
    void* owner;        // 0xA0
    char padA4[0xEC - 0xA4];
};
int EmitterCreate(EmitterDesc* desc);

// One emitter of an effect template.
struct FxEmitter {
    FxItemData data;    // 0x00
    int texture[4];     // 0x2C: index into lbl_803C3678
    EmitterDesc desc;   // 0x3C
};

// Effect template, one for each kind.
struct FxTemplate {
    float time;         // 0x00
    int count;          // 0x04
    FxEmitter emitters[2];  // 0x08
};
extern "C" FxTemplate lbl_803C3698[];

// Fills an effect record from the template of its kind and starts the emitters.
extern "C" int fn_802A3864(void* recArg, int kind, float* pos, float* color) {
    FxRec* rec = (FxRec*)recArg;
    FxTemplate* tmpl = &lbl_803C3698[kind];
    EmitterDesc desc;

    if (lbl_804D3878 == 0) {
        return 0;
    }
    memset(rec, 0, 0x68);
    rec->time = tmpl->time;

    for (int i = 0; i != tmpl->count; i++) {
        FxEmitter* e = &tmpl->emitters[i];
        FxRecItem* item = &rec->items[rec->count];
        item->data = e->data;
        item->data.pos[0] = pos[0];
        item->data.pos[1] = pos[1];
        item->data.pos[2] = pos[2];
        item->data.f0C = -1.0f;
        item->data.f10 = 0.0f;
        item->data.f14 = 0.0f;
        item->data.f18 = 0.0f;

        desc = e->desc;
        desc.pos.x = pos[0];
        desc.pos.y = pos[1];
        desc.pos.z = pos[2];
        desc.color[0] = color[0];
        desc.color[1] = color[1];
        desc.color[2] = color[2];
        desc.color[3] = color[3];

        for (int j = 0; j != e->desc.groupCount; j++) {
            short id = e->texture[j];
            int texture = -1;
            if (id >= 0 && (u32)id < 4) {
                texture = lbl_803C3678[id].id;
            }
            desc.groups[j].texture = texture;
        }

        if (e->desc.owner != 0) {
            desc.owner = item;
        }
        item->handle = EmitterCreate(&desc);
        if (item->handle != -1) {
            rec->count++;
        }
    }
    return 1;
}

void EmitterDestroy(int handle);                        // 0x800D3694

// Destroys every effect record in the list, then the list itself.
static inline void FxRecDestroyEmitters(FxRec* rec) {
    int i;
    for (i = 0; i != rec->count; i++) {
        if (rec->items[i].handle != -1) {
            EmitterDestroy(rec->items[i].handle);
        }
    }
}

void EffectListFreeAll() {
    while (((u32)lbl_804D5750->mLength >> 2) != 0) {
        FxRecDestroyEmitters(*(FxRec**)lbl_804D5750->mUnk0C);
        VFree(*(FxRec**)lbl_804D5750->mUnk0C);
        ((Buffer*)lbl_804D5750)->Erase((char*)lbl_804D5750->mUnk0C, 4);
    }
    delete lbl_804D5750;
}

// Ticks every effect record by dt and frees the expired ones.
void EffectListUpdate(float dt) {
    int* p = (int*)lbl_804D5750->mUnk0C;
    while (p != (int*)(lbl_804D5750->mUnk0C + lbl_804D5750->mLength)) {
        FxRec* rec = (FxRec*)*p;
        int r;
        if (rec->time < dt) {
            r = -1;
        } else {
            r = 0;
            rec->time = rec->time - dt;
        }
        if (r == -1) {
            FxRecDestroyEmitters(rec);
            VFree(rec);
            ((Buffer*)lbl_804D5750)->Erase((char*)((int)p), 4);
        } else {
            p++;
        }
    }
}

extern "C" void fn_802A3CE0(void);

// Resolves and loads the four effect textures.
void fn_802A3CE0(void) {
    u32 i = 0;
    do {
        lbl_803C3678[i].id = AssetFind(0xF2E2BEB8, lbl_803C3678[i].key);
        TextureLoad(&lbl_803C3678[i].id, 1);
        i++;
    } while (i != 4);
}

extern "C" void fn_802A3D50(void);
void fn_802A3D50(void) {
    lbl_804D5750 = new EffectList();
}

void EmptyRangeLoopA(void* begin, void* end);
void EmptyRangeLoopB(void* begin, void* end);

void EffectListArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    EmptyRangeLoopA(begin, (char*)begin + (size & ~3));
}

void EffectListArrayDestruct(void* self, void* begin, u32 size) {
    u32 start = (u32)begin;
    EmptyRangeLoopB((void*)start, (void*)(start + (size & ~3u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)begin, size);
}

int ReturnFour() {
    return 4;
}

void EmptyRangeLoopA(void* begin, void* end) {
    for (char* p = (char*)begin; p < (char*)end; p += 4) {
    }
}

void EmptyRangeLoopB(void* begin, void* end) {
    for (char* p = (char*)begin; p < (char*)end; p += 4) {
    }
}

// Adds an effect record of kind 0 at the object's position (the first argument is not used).
extern "C" int fn_802A3EFC(void* unused, HostObj* o) {
    Vec3 pos;

    pos.x = o->pos24;
    pos.y = o->pos28;
    pos.z = o->pos2C;
    return fn_802A3778(&pos.x, 0);
}

struct SweepContext {
    SweepHit* hit;      // 0x00
    int id;             // 0x04: actor left out of the sweep
};

struct ShotBeh;
struct ShotHooks {
    char pad00[0xC];
    int (*blocked)(ShotBeh* beh, struct ShotHost* host, SweepHit* hit);  // 0x0C
};

// Projectile behaviour description.
struct ShotBeh {
    char pad00[4];
    int damage;         // 0x04
    int altDamage;      // 0x08: used when fn_80049940 says so
    char pad0C[0x1C - 0x0C];
    int i1C;            // 0x1C
    char pad20[0x2C - 0x20];
    int sound;          // 0x2C
    char pad30[4];
    float f34;          // 0x34
    float f38;          // 0x38
    char pad3C[0x44 - 0x3C];
    ShotHooks* hooks;   // 0x44
};

// The flying projectile.
struct ShotHost {
    char pad00[0x24];
    IVec3 cell;         // 0x24
    char pad30[0x38 - 0x30];
    int handle;         // 0x38
    char pad3C[0x68 - 0x3C];
    Vec3 pos;           // 0x68
    Vec3 rot;           // 0x74
    Vec3 vel;           // 0x80
    Vec3 spin;          // 0x8C
    char pad98[0xB4 - 0x98];
    Vec3 target;        // 0xB4
    char padC0[0xCC - 0xC0];
    int id;             // 0xCC
    char padD0[0xE8 - 0xD0];
    float power;        // 0xE8
};

extern "C" int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
extern "C" int fn_80183DD0();
extern "C" int fn_80049940();
extern "C" void fn_8016F120(int sound, IVec3* pos);

// Moves a projectile to its target point: a hook or the impact effect when something is in the way.
extern "C" bool fn_802A3F80(const void* behp, void* hostp) {
    ShotBeh* beh = (ShotBeh*)behp;
    ShotHost* host = (ShotHost*)hostp;
    SweepContext ctx;
    int box[6];
    SweepHit hit;

    ctx.hit = &hit;
    ctx.id = host->id;
    box[0] = host->target.x;
    box[1] = host->target.y;
    box[2] = host->target.z;
    box[3] = host->pos.x;
    box[4] = host->pos.y;
    box[5] = host->pos.z;
    if (fn_8001F928(host, box, 0x12002000, fn_80183DD0, &ctx) != 0) {
        if (beh->hooks != 0 && beh->hooks->blocked != 0) {
            return beh->hooks->blocked(beh, host, &hit) == 0;
        }
        host->pos = host->target;
        host->cell.x = host->target.x;
        host->cell.y = host->target.y;
        host->cell.z = host->target.z;
        float power;
        if (fn_80049940() != 0) {
            power = (float)beh->altDamage * host->power;
        } else {
            power = (float)beh->damage * host->power;
        }
        if (ctx.hit->actor != 0) {
            ActorPlayAnim(ctx.hit->actor->id, 0x9E62C8BD, host->id);
        }
        fn_8016F120(beh->sound, &hit.point);
        fn_80122108(beh->f34, beh->f38, power, 0.0f, 0.75f, 0.4f, 0, host->id, &host->pos, beh->i1C, 500.0f,
                    host->id);
        return 0;
    }
    return 1;
}

extern "C" int fn_800B42E0(float* pos, int actor, int priority, u32 flags, float value);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_80184A70(Vec3* dir, Vec3* normal, Vec3* out);

static inline int VecDiffers(const Vec3* a, const Vec3* b) {
    return (__fabsf(a->x - b->x) > 1.1920929e-7f) + (__fabsf(a->y - b->y) > 1.1920929e-7f) +
           (__fabsf(a->z - b->z) > 1.1920929e-7f);
}

// Stops the projectile where it is, turned to the surface.
static inline void ShotStop(ShotHost* host, Vec3* normal) {
    host->vel.x = 0.0f;
    host->vel.y = 0.0f;
    host->vel.z = 0.0f;
    host->spin.x = 0.0f;
    host->spin.y = 0.0f;
    host->spin.z = 0.0f;
    fn_8016D440(&host->rot, normal);
}

// Flight step of a bouncing projectile: on a hit it settles on a floor-like surface or is reflected.
extern "C" bool fn_802A42C4(const void* behp, void* hostp) {
    ShotBeh* beh = (ShotBeh*)behp;
    ShotHost* host = (ShotHost*)hostp;
    SweepContext ctx;
    int box[6];
    SweepHit hit;
    Vec3 light;

    ctx.hit = &hit;
    ctx.id = host->id;
    box[0] = host->target.x;
    box[1] = host->target.y;
    box[2] = host->target.z;
    box[3] = host->pos.x;
    box[4] = host->pos.y;
    box[5] = host->pos.z;
    light.x = host->pos.x;
    light.y = host->pos.y;
    light.z = host->pos.z;
    light.z += 200.0f;
    fn_800B42E0(&light.x, host->handle, 2, 0x140, 101.0f);
    if (fn_8001F928(host, box, 0x12002000, fn_80183DD0, &ctx) != 0) {
        if (beh->hooks != 0 && beh->hooks->blocked != 0) {
            return beh->hooks->blocked(beh, host, &hit) == 0;
        }
        host->pos.x = host->target.x;
        host->pos.y = host->target.y;
        host->pos.z = host->target.z;
        host->cell.x = host->target.x;
        host->cell.y = host->target.y;
        host->cell.z = host->target.z;

        Vec3 normal;
        normal.x = hit.normal.x;
        normal.y = hit.normal.y;
        normal.z = hit.normal.z;
        Vec3 up = { 0.0f, 0.0f, 1.0f };
        VecNormalize(&normal, &normal);
        if (normal.x * up.x + normal.y * up.y + normal.z * up.z > 0.866f) {
            ShotStop(host, &normal);
        } else {
            float speed = fn_800E1020(&host->vel);
            Vec3 dir;
            VecNormalize(&dir, &host->vel);
            fn_80184A70(&host->vel, &normal, &host->vel);
            if (VecDiffers(&dir, &host->vel) == 0) {
                ShotStop(host, &normal);
            } else {
                fn_800E1098(&host->vel, &host->vel, 0.1f * speed);
            }
        }
        return 1;
    }
    return 1;
}
extern "C" int rand(void);
extern float lbl_804DA8B8;
extern float lbl_804DA8BC;
extern float lbl_804DA8C0;

struct JitterObj {
    char pad00[0x8C];
    float f8C;          // 0x8C
    float f90;          // 0x90
};

// Randomises two offsets of the object.
int JitterObjRandomize(int unused, JitterObj* o) {
    o->f8C = lbl_804DA8BC * ((float)rand() / lbl_804DA8B8) - lbl_804DA8C0;
    o->f90 = lbl_804DA8BC * ((float)rand() / lbl_804DA8B8) - lbl_804DA8C0;
    return 1;
}

void HostFxA(int unused, HostObjFx* o) {
    if (o->model != -1) {
        char m[0x30];
        ActorGetMatrix((Mtx34*)m, (Actor*)o);
        fn_8003F15C(o->model, m, 1, 0, 0, lbl_804DA8C4);
    }
}

// TODO (not drafted yet, 0x4DC bytes at 0x802A42C4): not analysed
void HostFxB(int unused, HostObjFx* o) {
    if (o->model != -1) {
        char m[0x30];
        ActorGetMatrix((Mtx34*)m, (Actor*)o);
        fn_8003F15C(o->model, m, 1, 0, 0, lbl_804DA8E8);
    }
}

void HostStateEnterE(HostObj* o, float dt) {
    o->i638 = 0;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    if (o->iC4 == -1) {
        if (o->i7D0 != 0) {
            PlayerSetValue4(o->sub7A4, 3);
        } else {
            PlayerSetValue4(o->sub7A4, 1);
        }
    } else {
        PlayerSetValue4(o->sub7A4, 0x16);
    }
}

struct ResetObj {
    char pad00[0x8C];
    int i8C;            // 0x8C
    char pad90[8];
    int i98;            // 0x98
    char pad9C[0x28];
    int iC4;            // 0xC4
    char padC8[0x28];
    int iF0;            // 0xF0
    char padF4[0x28];
    int i11C;           // 0x11C
};

void ObjRestoreSaved(ResetObj* o) {
    o->i8C = 0;
    if (o->iC4 != -1) {
        o->i98 = o->iC4;
    }
    if (o->i11C != -1) {
        o->iF0 = o->i11C;
    }
}

void HostStateEnterD(HostObj* o) {
    PlayerResetGunTimer(o);
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    PlayerSetValue4(o->sub7A4, 0x15);
    if (o->i279C == -1 || fn_80175EFC(o->i279C) != 0) {
        PlayerSetValue4(o->sub7A4, 3);
        fn_80155A84(o->sub26E0, o->i26E8, 1);
    }
}

// twin of u_80192AC4 fn_80192C0C
extern "C" void fn_802A4940(StatePlayer* p) {
    StateLinkObj* link = p->link;
    StateHostModel* m;
    int blend = 0;
    u32* anim;

    if ((int)(link->handle >> 24) == 0x13) {
        m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            blend = 1;
        }
    }
    PlayerInHost((Actor*)p);
    anim = StateAnimEntry(gHostTypes[21].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(m->model, m->animSet2, *anim, blend, 0);
    p->animLoop2 = 0x19;
    PlayerSetValue4(&p->state, 21);
}
void HostStateEnterF(HostObj* o, float dt) {
    PlayerResetGunTimer(o);
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    if (fn_80049940() != 0) {
        PlayerSetValue4(o->sub7A4, 2);
    } else if (PlayerGetHeldSlotIndex(o) != 0) {
        PlayerSetValue4(o->sub7A4, 2);
    } else {
        PlayerSetValue4(o->sub7A4, 1);
    }
    PlayerInHost((Actor*)o);
    DashUpdate((Actor*)o);
}

// twin of u_80192AC4 fn_80192DD8
extern "C" void fn_802A4AF8(StatePlayer* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->unk78 = 0;
    p->flags50 &= ~0x20000;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, gHostTypes[20].anims[v], 0, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, gHostTypes[20].anims[v], 0, 0);
    p->animLoop2 = 1;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->unk26E4->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
        if (p->anim == -1) {
            PlayerSetActionMode(p, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(p, 1);
        if (p->anim == -1) {
            PlayerSetActionMode(p, 3);
        }
    }
}
void HostStateEnterB(HostObj* o) {
    PlayerResetGunTimer(o);
    o->i638 = 1;
    if ((o->flags7B4 & 1) != 0) {
        o->flags7B4 &= 0xFFFFFFFE;
    } else {
        o->flags50 |= 0x20000;
        o->i78 = 1;
    }
}

// twin of u_80192AC4 fn_80192FA4
extern "C" void fn_802A4CC4(void* raw) {
    u32* anim;
    StateHostModel* m;
    int blend = 0;
    int host;
    LinkHostSet(((StatePlayer*)raw)->link, &m, &blend);
    StatePlayer* p = (StatePlayer*)raw;
    host = PlayerInHost((Actor*)p);
    anim = StateAnimEntry(gHostTypes[19].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, *anim, 0, 0);
    p->animLoop2 = 0x19;
    QueryMsg q;
    q.hash = 0x08783452;
    SendMsg(p->link->handle, 0x41E, &q);
    if (*(int*)&q.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
extern "C" void fn_80155A84(void* a, int b, int c);
struct BigObj {
    char pad00[0x26E0];
    char sub[8];        // 0x26E0
    int i26E8;          // 0x26E8
};

void BigObjSubInit(BigObj* o) {
    fn_80155A84(o->sub, o->i26E8, 1);
}

void HostStateEnterC(HostObj* o) {
    PlayerResetGunTimer(o);
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    o->flags50 |= 0x20000;
    o->i78 = 1;
    PlayerSetValue4(o->sub7A4, 0x13);
}

// twin of u_80192AC4 fn_8019318C
extern "C" void fn_802A4EAC(void* raw) {
    StatePlayer* p = (StatePlayer*)raw;
    StateLinkObj* link;
    StateHostModel* m;
    int host;
    int variant;
    int blend;
    u32* anim;
    host = PlayerInHost((Actor*)p);
    link = p->link;
    variant = p->animVariant;
    blend = 0;
    if ((int)(link->handle >> 24) == 0x13) {
        m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            blend = 1;
        }
    }
    anim = StateAnimEntry(gHostTypes[18].anims, variant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 0x59;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, *anim, 0, 0);
    p->animLoop2 = 0x59;
    QueryMsg q;
    q.hash = 0x08783452;
    SendMsg(p->link->handle, 0x41E, &q);
    if (*(int*)&q.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
struct FlagObj {
    char pad00[0x50];
    u32 flags;          // 0x50
};

void ObjFlagsClear40000(FlagObj* o) {
    o->flags &= 0xFFFBFFFF;
}

void HostStateEnterA(HostObj* o, float dt) {
    PlayerResetGunTimer(o);
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    PlayerSelectCollisionUpdate(o, dt);
}

// twin of u_80235388 fn_80235C38
extern "C" void fn_802A5070(StatePlayer* p) {
    int slot;
    int index;
    int bone;

    PlayerResetGunTimer(p);
    p->flags50 |= 0x40000;
    fn_80050EB0(p);

    slot = PlayerInHost((Actor*)p);
    index = p->animVariant;

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, gHostTypes[13].anims[index], 0, 0);
    p->animLoop = 0x50;

    if (p->bone == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone), gHostSounds, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, gHostTypes[13].anims[index], bone << 1, 0);
    p->animDone2 = (void*)HostAction;
    p->animLoop2 = 0x50;
}
void HostStateEnter180(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    DashUpdate((Actor*)o);
    PlayerSetValue4(o->sub7A4, 3);
}

extern "C" void fn_80048BA8(HostObj* o, void* info, int a);
void Fn800F7F5C(int emitter, int id, int msg, int arg, void* info, float dt);

// Player action start: reads the two named values of the host, reports the action and starts its animations.
extern "C" void fn_802A51EC(HostObj* o) {
    int first;
    int second;

    QueryNameOut(&first, o->handle38, 0x2da8293c);
    QueryNameOut(&second, o->handle38, 0xdff3097a);
    fn_80048BA8(o, o->info1D04, 1);
    Fn800F7F5C(first, second, 0xBC78F550, fn_800498D0(o), o->info1D04, o->f14FC);

    int slot = PlayerInHost((Actor*)o);
    int v = o->i73C;
    o->i98 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i18, gHostTypes[11].anims[v], 0, 0);
    o->cb8C = (void*)HostAction;
    o->iA4 = 0x11;
    o->iF0 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i1C, gHostTypes[11].anims[v], 0, 0);
    o->iFC = 0x11;
}
void HostStateEnter3A4(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    DashUpdate((Actor*)o);
    PlayerSetValue4(o->sub7A4, 3);
}

// Player action start: reads the two named values of the host, reports the action and starts its animations.
extern "C" void fn_802A5410(HostObj* o) {
    int first;
    int second;

    QueryNameOut(&first, o->handle38, 0x2da8293c);
    QueryNameOut(&second, o->handle38, 0xdff3097a);
    fn_80048BA8(o, o->info1D04, 1);
    Fn800F7F5C(first, second, 0x8FDD7599, fn_800498D0(o), o->info1D04, o->f14FC);

    int slot = PlayerInHost((Actor*)o);
    int v = o->i73C;
    o->i98 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i18, gHostTypes[10].anims[v], 0, 0);
    o->cb8C = (void*)HostAction;
    o->iA4 = 0x11;
    o->iF0 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i1C, gHostTypes[10].anims[v], 0, 0);
    o->iFC = 0x11;
}
void ActorPlayAnimD39F(HostObj* o) {
    int h = fn_800498D0(o);
    ActorPlayAnim(0x2000000, 0xD39F69B4, h);
}

void HostStateEnter5FC(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    DashUpdate((Actor*)o);
    PlayerSetValue4(o->sub7A4, 1);
}

// twin of u_80192AC4 fn_80193AB4
extern "C" void fn_802A5668(StatePlayer* p) {
    int id;
    QueryNameOut(&id, p->handle, 0xDFF3097A);
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, gHostTypes[9].anims[v], 0, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 0x10;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, gHostTypes[9].anims[v], 0, 0);
    p->animLoop2 = 0x10;
    lbl_804D3888 = fn_800F7994(id, 0x9D1C245C);
    FxStart(lbl_804D3888, 0, 0);
}
void HostStateEnter7A8(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    PlayerSetValue4(o->sub7A4, 3);
    DashUpdate((Actor*)o);
}

extern int lbl_804D3880;

// Message 0xC14: an event with its sender.
struct HostEventMsg {
    int unk00;            // 0x00
    int unk04;            // 0x04
    int sender;           // 0x08
    u32 event;            // 0x0C
};

// Starts the animations of state 8 and tells the actor in unk5F0 about it.
extern "C" void fn_802A5814(StatePlayer* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    int target;
    int self;

    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, gHostTypes[8].anims[v], 0, 0);
    p->animDone = (void*)HostAction;
    p->animLoop = 0x11;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, gHostTypes[8].anims[v], 0, 0);
    p->animLoop2 = 0x11;
    if (lbl_804D3880 != 0 && p->unk5F0 != -1) {
        p->flags50 |= 2;
    }
    target = p->unk5F0;
    self = p->handle;
    if (target != -1) {
        HostEventMsg msg;

        msg.sender = self;
        msg.event = 0x0021C664;
        msg.unk04 = 0;
        SendMsg(target, 0xC14, &msg);
    }
}

// Held-slot reaction for one hand: true when the action named by the two host values takes the player over.  Inline
// evidence: retail holds the result in r0 and tests it after the block (fn_802A5C5C); fn_802A5920 repeats the second
// one's code.
static inline int HostReactMain(HostObj* o) {
    int first;
    int second;

    QueryNameOut(&first, o->handle38, 0x2da8293c);
    QueryNameOut(&second, o->handle38, 0xdff3097a);

    if (o->i314 >= 1) {
        if (*(int*)o->sub7A4 == 1) {
            PlayerSetHeldSlotMode(o, 2);
            return 1;
        }
        PlayerResetGunTimer(o);
        switch (Fn800F7DEC(first, second, 0x20EE36, fn_800498D0(o), 0)) {
        case 0x04A3E183:
            PlayerSetHeldSlotMode(o, 5);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(first, second, 0xE6B71BCC, fn_800498D0(o), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(o, 0xA);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (*(int*)o->sub7A4 == 5) {
                PlayerSetHeldSlotMode(o, 3);
            }
            break;
        case 0x3DA260F7:
            if (*(int*)o->sub7A4 == 5) {
                PlayerSetHeldSlotMode(o, 3);
            }
            break;
        }
    } else if (*(int*)o->sub7A4 == 5) {
        PlayerSetHeldSlotMode(o, 3);
    }
    return 0;
}

static inline int HostReactAlt(HostObj* o) {
    int first;
    int second;

    QueryNameOut(&first, o->handle38, 0x2da8293c);
    QueryNameOut(&second, o->handle38, 0xdff3097a);

    if (o->i318 >= 1) {
        if (*(int*)o->sub7A4 == 1) {
            PlayerSetHeldSlotMode(o, 2);
            return 1;
        }
        PlayerResetGunTimer(o);
        switch (Fn800F7DEC(first, second, 0xF829DB93, fn_800498D0(o), 0)) {
        case 0x04A3E183:
            PlayerSetHeldSlotMode(o, 8);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(first, second, 0x968CBE3D, fn_800498D0(o), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(o, 0xB);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (*(int*)o->sub7A4 == 8) {
                PlayerSetHeldSlotMode(o, 3);
            }
            break;
        case 0x3DA260F7:
            if (*(int*)o->sub7A4 == 8) {
                PlayerSetHeldSlotMode(o, 3);
            }
            break;
        }
    } else if (*(int*)o->sub7A4 == 8) {
        PlayerSetHeldSlotMode(o, 3);
    }
    return 0;
}

// Player state entry that also reacts to the action of the second hand.
extern "C" void fn_802A5920(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    PlayerSetValue4(o->sub7A4, 3);
    DashUpdate((Actor*)o);
    HostReactAlt(o);
}
void HostSetAnimsB(HostObj* o) {
    int slot = PlayerInHost((Actor*)o);
    int v = o->i73C;
    o->i98 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i18, gHostTypes[5].anims[v], 0, 0);
    o->cb8C = (void*)fn_802A770C;
    o->iA4 = 0x11;
    o->iF0 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i1C, gHostTypes[5].anims[v], 0, 0);
    o->iFC = 0x11;
}

extern "C" void fn_8008E824(int a, int b);
extern "C" int fn_802A73D4(HostObj* a, float dt);

// Early-return form: retail branches `ble; b; fmr` in fn_802A5C5C.
static inline float FMax(float a, float b) {
    if (a > b) {
        return a;
    }
    return b;
}

// Per-frame update of the player state: held-slot reactions first, then dashing and movement.
extern "C" void fn_802A5C5C(HostObj* o, float dt) {
    int first;
    int second;

    QueryNameOut(&first, o->handle38, 0x2da8293c);
    QueryNameOut(&second, o->handle38, 0xdff3097a);

    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    o->i7D0 = 1;

    if (FMax(__fabsf(o->f38C), __fabsf(o->f394))) {
        fn_8008E824(o->i7C, 0);
    }
    if (0.0f == o->f7D8) {
        PlayerSetHeldSlotMode(o, 0);
        return;
    }
    if (o->i678 & 0x80) {
        o->i678 &= ~0x80;
        PlayerSetActionMode(o, 3);
        return;
    }
    PlayerSetValue4(o->sub7A4, 3);
    if (!HostReactMain(o) && !HostReactAlt(o) && !DashUpdate((Actor*)o)) {
        fn_802A73D4(o, dt);
    }
}
// twin of u_80235388 fn_80236180
extern "C" void fn_802A6278(HostObj* p) {
    int index;
    int first;
    int second;

    QueryNameOut(&first, p->handle38, 0x2da8293c);
    QueryNameOut(&second, p->handle38, 0xdff3097a);

    int host = PlayerInHost((Actor*)p);
    index = p->i73C;
    int found = Fn800F7DEC(first, second, 0x20ee36, fn_800498D0(p), 0);
    int used = 0;

    if (found == -0x3F413082 || found == 0x11D2C025)
        used = 1;

    p->i98 = -1;
    while (p->i98 == -1)
    {
        p->i98 = fn_800A1BC8(p->fxData[host]->i14, p->fxData[host]->i18,
                                       gHostTypes[3].anims[index], used, 0);
        p->cb8C = (void*)HostAction;
        p->iA4 = 1;
        if (p->i98 == -1 && used)
            used = 0;
    }

    FxData* slot = p->fxData[host];
    p->iF0 = fn_800A1BC8(slot->i14, slot->i1C, gHostTypes[3].anims[index], 0, 0);
    p->iFC = 1;
}
void ActorPlayAnim8B3A(HostObj* o) {
    int h = fn_800498D0(o);
    ActorPlayAnim(0x2000000, 0x8B3A27A3, h);
}

void HostStateEnter4A0(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    DashUpdate((Actor*)o);
    PlayerSetValue4(o->sub7A4, 3);
}

// twin of u_80192AC4 fn_80195048
extern "C" void fn_802A650C(StatePlayer* p) {
    int id;
    QueryNameOut(&id, p->handle, 0xDFF3097A);
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, gHostTypes[2].anims[v], 0, 0);
    p->animLoop = 0x10;
    p->animDone = (void*)HostAction;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, gHostTypes[2].anims[v], 0, 0);
    p->animLoop2 = 0x10;
    lbl_804D3884 = fn_800F7994(id, 0xAFEF562B);
    FxStart(lbl_804D3884, 0, 0);
}
// Per-frame update of the standing player state.
extern "C" void fn_802A664C(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    fn_800769A0(o, dt);
    PlayerSelectCollisionUpdate(o, dt);
    if (o->i678 & 0x80) {
        o->i678 &= ~0x80;
        PlayerSetActionMode(o, 1);
    }
    PlayerSetValue4(o->sub7A4, 1);
    o->i7D0 = 0;
    if (!HostReactMain(o) && !HostReactAlt(o) && !DashUpdate((Actor*)o)) {
        if (o->i320 & 1) {
            if (o->i7D0 == 0) {
                PlayerSetHeldSlotMode(o, 2);
            } else {
                PlayerSetHeldSlotMode(o, 9);
            }
        }
    }
}
void HostSetAnimsA(HostObj* o) {
    int slot = PlayerInHost((Actor*)o);
    int v = o->i73C;
    o->i98 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i18, gHostTypes[1].anims[v], 0, 0);
    o->iA4 = 1;
    o->iF0 = fn_800A1BC8(o->fxData[slot]->i14, o->fxData[slot]->i1C, gHostTypes[1].anims[v], 0, 0);
    o->cbE4 = (void*)fn_802A770C;
    o->iFC = 1;
    o->i7D0 = 0;
}

void PlayerResetGunTimer(void* p);
void GunTimerResetForward(void* p) {
    PlayerResetGunTimer(p);
}

// Per-frame update of the player state that leaves for walking as soon as any input arrives.
extern "C" void fn_802A6C48(HostObj* o, float dt) {
    o->i638 = 1;
    o->flags7B4 &= 0xFFFFFFFE;
    o->i7D0 = 1;
    PlayerSetValue4(o->sub7A4, 3);
    DashUpdate((Actor*)o);
    if (!HostReactMain(o) && !HostReactAlt(o)) {
        fn_802A73D4(o, dt);
    }
    if (0.0f != o->f394 || 0.0f != o->f38C || 0.0f != o->f390 || 0.0f != o->f398 || o->i328 != 0) {
        PlayerSetActionMode(o, 3);
    }
}
// twin of u_80235388 fn_80236A94
extern "C" void fn_802A7158(HostObj* p) {
    int first;
    int second;

    QueryNameOut(&first, p->handle38, 0x2da8293c);
    QueryNameOut(&second, p->handle38, 0xdff3097a);

    int found = Fn800F7DEC(first, second, 0x20ee36, fn_800498D0(p), 0);

    if (found == -0x3F413082 || found == 0x11D2C025)
        p->i7D4 = 2;
    else if ((float)rand() / 32767.0f >= 0.5f)
        p->i7D4 = 0;
    else
        p->i7D4 = 1;

    int slot = PlayerInHost((Actor*)p);

    p->i98 = fn_800A1BC8(p->fxData[slot]->i14, p->fxData[slot]->i18, gHostTypes[0].anims[0], p->i7D4, 0);
    if (p->i98 == -1) {
        p->i7D4 = 0;
        p->i98 = fn_800A1BC8(p->fxData[slot]->i14, p->fxData[slot]->i18, gHostTypes[0].anims[0], p->i7D4, 0);
    }
    p->cb8C = (void*)HostAction;
    p->iA4 = 1;

    p->iF0 = fn_800A1BC8(p->fxData[slot]->i14, p->fxData[slot]->i1C, gHostTypes[0].anims[0], p->i7D4, 0);
    if (p->iF0 == -1) {
        p->i7D4 = 0;
        p->iF0 = fn_800A1BC8(p->fxData[slot]->i14, p->fxData[slot]->i1C, gHostTypes[0].anims[0], p->i7D4, 0);
    }
    p->cbE4 = (void*)HostAction;
    p->iFC = 1;
}
// twin of u_800E9418 GunCheckCommon
extern "C" int fn_802A73D4(HostObj* a, float dt) {
    int q1;
    int q2;

    QueryNameOut(&q1, a->handle38, 0x2DA8293C);
    QueryNameOut(&q2, a->handle38, 0xDFF3097A);

    if (a->i588 == 5 || a->i588 == 4) {
        if (a->i320 & 1) {
            PlayerResetGunTimer(a);
            if (a->i7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            return 1;
        }
        if (a->i324 & 1) {
            PlayerResetGunTimer(a);
            if (Fn800F7DEC(q1, q2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 10);
                return 1;
            }
            if (Fn800F7DEC(q1, q2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xB);
                return 1;
            }
        }
    } else if (a->i320 != 0) {
        PlayerResetGunTimer(a);
        a->f5E8 += dt;
        if (fn_800699B8(a) == 1.0f) {
            if (a->i7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            fn_800699A8(&a->sub2F4);
            return 1;
        }
    } else {
        float d = fn_800699B8(a);

        if (d > -1.0f && d < 0.0f) {
            if (Fn800F7DEC(q1, q2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 10);
                fn_800699A8(&a->sub2F4);
                return 1;
            }
            if (Fn800F7DEC(q1, q2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 0xB);
                fn_800699A8(&a->sub2F4);
                return 1;
            }
        }
        fn_800699A8(&a->sub2F4);
    }
    return 0;
}
