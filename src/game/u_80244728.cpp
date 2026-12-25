// u_80244728.cpp: foe (guard) AI behaviour of an enemy actor (0x80244728-0x80247EB0).
// A six-state machine (idle, alert, chase, attack, stun, ...) driven from a state table of
// {enter, canLeave, update, name} records.  The actor message handler answers the state-name,
// owner and target queries, applies hit damage (with bone based multipliers) and saves/restores
// the 0x5C byte behaviour block.  Names are descriptive guesses.

#include "game/types.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the actor actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void* memset(void* dst, int c, unsigned long n);
int rand(void);
int SendMsg(int to, int msg, void* data);
}

struct FoeBeh;
struct Actor;
struct ExtraHolder;
struct ExtraMsg;

struct ActorInfo {
    char pad0[0x30];
    int maxHealth;          // 0x30
};

// Target as seen through the 0x400 query (position, flags).
struct Target {
    char pad0[0x24];
    int pos[3];             // 0x24
    char pad30[8];
    u32 id;                 // 0x38
};

// Actor (only the fields used here).
struct Actor {
    char pad0[0x24];
    int pos[3];             // 0x24
    int (*msgFn)(int msg, void* data); // 0x30
    char pad34[4];
    int handle;             // 0x38
    char pad3C[0x4C - 0x3C];
    u32 flags4C;            // 0x4C
    char pad50[0x84 - 0x50];
    float p84[3];           // 0x84
    char pad90[0xC4 - 0x90];
    ActorInfo* info;        // 0xC4
    char padC8[4];          // 0xC8
    int model;              // 0xCC
    int unkD0;              // 0xD0
    int unkD4;              // 0xD4
    char padD8[0xF0 - 0xD8];
    float* pose;            // 0xF0
    char padF4[0xFC - 0xF4];
    void* unkFC;            // 0xFC
    char pad100[4];
    int (*update)(void*);   // 0x104
    char pad108[4];
    void* unk10C;           // 0x10C
    char pad110[0x130 - 0x110];
    FoeBeh* beh;            // 0x130
    char pad134[4];
    float dt;               // 0x138
    float unk13C;           // 0x13C
    char pad140[0x214 - 0x140];
    int unk214;             // 0x214
    char pad218[4];
    int unk21C;             // 0x21C
    int unk220;             // 0x220
    char pad224[4];
    int unk228;             // 0x228
    void* unk22C;           // 0x22C
    char pad230[0x268 - 0x230];
    int unk268;             // 0x268
    int unk26C;             // 0x26C
    char flags[0x288 - 0x270]; // 0x270 condition bits
    int unk288;             // 0x288
    char pad28C[0x2C4 - 0x28C];
    int unk2C4;             // 0x2C4
    char pad2C8[0x5F0 - 0x2C8];
    ExtraHolder* extra;     // 0x5F0
    char pad5F4[4];
    void* unk5F8;           // 0x5F8
    void* unk5FC;           // 0x5FC
    void* unk600;           // 0x600
    void* unk604;           // 0x604
    char pad608[0x894 - 0x608];
    char sm[0x8F8 - 0x894]; // 0x894 sub state machine
    int unk8F8;             // 0x8F8
    char pad8FC[0x904 - 0x8FC];
    float health;           // 0x904
};

// Behaviour block (VAlloc'd, 0x5C bytes).
struct FoeBeh {
    int state;              // 0x00
    float maxHp;            // 0x04
    float hp;               // 0x08
    float timerA;           // 0x0C
    float timerB;           // 0x10
    u32 flags;              // 0x14
    int unk18;              // 0x18
    int targetId;           // 0x1C
    float unk20;            // 0x20
    float stunTimer;        // 0x24
    int link;               // 0x28
    int fire;               // 0x2C
    int unk30;              // 0x30
    int bones[10];          // 0x34
};

typedef int (*StateFn)(Actor*);

struct StateDef {
    StateFn enter;          // 0x00
    StateFn canLeave;       // 0x04
    StateFn update;        // 0x08
    const char* name;       // 0x0C
};

bool FoeUpdateStunCheck(Actor* a);
int FoeLeaveStun(Actor* a);
int FoeEnterStun(Actor* a);
int FoeUpdateAttack(void* owner);
int FoeLeaveAttack(Actor* a);
int FoeEnterFire(Actor* a);
int FoeLeaveFire(Actor* a);
int FoeLeaveOk(void);
int FoeEnterGuard(Actor* a);
int FoeUpdateChase(void* owner);
int FoeEnterLook(Actor* a);
int FoeEnterState2(Actor* a);
int FoeUpdateState1(void* owner);
int FoeEnterState1(Actor* a);
int FoeEnterPlain(Actor* a);
int FoeUpdateState0(Actor* a);
int FoeLeaveAlways(void);
int FoeEnterState0(void* p);

StateDef gFoeStates[6] = {
    { (StateFn)FoeEnterState0, (StateFn)FoeLeaveAlways, FoeUpdateState0, "" },
    { FoeEnterPlain, FoeEnterState1, (StateFn)FoeUpdateState1, "" },
    { FoeEnterState2, FoeEnterLook, (StateFn)FoeUpdateChase, "" },
    { FoeEnterGuard, (StateFn)FoeLeaveOk, FoeLeaveFire, "" },
    { FoeEnterFire, FoeLeaveAttack, (StateFn)FoeUpdateAttack, "" },
    { FoeEnterStun, FoeLeaveStun, (StateFn)FoeUpdateStunCheck, "" },
};

// Message block seen by the actor message handler.
struct Msg {
    Actor* actor;           // 0x00
    int key;                // 0x04
    int arg08;              // 0x08
    union {
        int arg0C;          // 0x0C
        float damage;       // of a hit
    };
    int arg10;              // 0x10
    int arg14;              // 0x14
    int arg18;              // 0x18
    int arg1C;              // 0x1C
    char pad20[0x44 - 0x20];
    int arg44;              // 0x44
    char pad48[0x58 - 0x48];
    int arg58;              // 0x58
};

// The 0x41D command (value in the reply slot).
struct CommandValue {
    String text;
};

struct CommandMsg {
    int unk0;               // 0x00
    u32 key;                // 0x04
    int unk8;               // 0x08
    CommandValue value;     // 0x0C
};

struct EventMsg {
    int unk0;
    int value;              // 0x04
    int target;             // 0x08
    u32 key;                // 0x0C
};

extern "C" {
void fn_800BBCA8(Actor* a);
int fn_80162610(Actor* a, void* sm, u32 msg);
int fn_8016325C(void* sm);
void fn_80162658(Actor* a, void* sm);
int fn_80162940(void* sm, int n);
void fn_800CE96C(void);
void fn_800CF064(void);
void fn_800CC984(void);
int fn_8008EA9C(int a, int b);
int fn_800BA84C(int n);
void fn_800B20B8(Actor* a, int id);
int fn_800B26B8(void* a);
void fn_800B261C(Actor* a, int i, int* out);
int fn_800B22F8(Actor* a, int i);
int fn_800B1EF4(Actor* a, int i);
void fn_800B2418(float f, Actor* a, int i);
void fn_800B1F20(void* a, int i);
void fn_800B1AB8(float f, Actor* a, int i, int n);
int fn_800B2454(Actor* a, int i);
int fn_800B1ED4(Actor* a, int i);
int fn_800B8D68(int a, int b, int c);
u32 fn_800B7020(int a);
int fn_800BEF9C(int a);
int fn_800BAF40(void* a);
void fn_800BC56C(Actor* a, int n);
int fn_800C725C(Actor* a, void* msg);
void fn_800C748C(void);
int fn_800AFD20(Actor* a);
int fn_80019F88(Msg* m, Actor* a);
void fn_8003F15C(int model, int bone, int d, void* c, int e, float f);
void fn_8028C188(void* dst, char* data, int length);
int fn_8003A1F0(int model, float* pose, int anim);
int fn_80049940(void);
float __fabsf(float x);
int fn_8020B97C(void* p);
int fn_8001F928(Actor* a, void* seg, u32 mask, int (*cb)(void), int n);
void fn_8016D440(float* dst, float* src);
void fn_80090390(int h, int n);
}
void TextSetSize(int a);
void TextSetColor(int a, int b, int c, int d);
void TextSetAlign(int a);
void TextBegin(void);
void Fn800901AC(int h, int n);
int ExtraGetId(ExtraHolder* h);
void ExtraTrailAttach(ExtraHolder* h);
void ExtraTrailApply(ExtraHolder* h, ExtraMsg* m);
void DebugTextPos(int a, int b, int c);
void ActorGetMatrix(Mtx34* m, const Actor* a);
struct Player;
Player* GetPlayer(void);
int PlayerInHost(Actor* a);
void GhostShotDrawSprite(int a, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 alpha, float f1, float f2, float f3,
                         float t);                  // 0x8018F880
void DebugText(const char* format, ...);            // 0x801EB188
struct Skin;
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
float ActorAngleToPos(void* a, Vec3* pos);          // 0x800AA9FC

// The player, as far as it is read here.
struct Player {
    char pad0[0x38];
    int handle;             // 0x38
    char pad3C[0x26C4 - 0x3C];
    u32* slots[8];          // 0x26C4: the two host slots first
    Actor* held;            // 0x26E4
};
extern int ModelAnimate(int model, char* anim, int n);
extern int OwnerId(Actor* a);
extern int ActorPlayAnim(int h, u32 hash, int arg);
extern int ActorAnimState(int h, u32 hash);
extern int ModelBoneName(int model, int bone);
extern void* FollowGetTargetObj(void* flags);
extern void FollowSetTargetObj(void* flags, void* t);
extern void RangeResetPending(void* flags);
extern int HasCondition(void* flags, int bit);
extern void ConditionSetBit(void* flags, int bit, int on);
extern void ConditionUpdateBit(void* flags, int bit, int on);
extern int MemFlagIsSet(void* flags, int bit);
extern void VFree(void* p);
extern void* VAlloc(int size);
extern int AssetFind(u32 a, u32 b);
extern void FollowOffsetUpdate(void* p);
extern int GrenadeSpawn(float f, int owner, Vec3* pos, Vec3* vel, int n);
extern int FollowLineCheckActorDist(void* from, void* to, float t);
extern int GrenadeTrue(void);
extern "C" int fn_80247EB0(void* p);

extern int lbl_804D3568;        // sFoeBone
extern int lbl_804D356C;    // sFoeHeadBone
extern float lbl_804D54B8; // gFoeStunTimer
extern float lbl_804D3570;         // gFoeA
extern float lbl_804D3574;         // gFoeB
extern float lbl_804D3578;         // gFoeC
extern float lbl_804D357C;         // gFoeD
extern float lbl_804D3580;         // gFoeE

int FoeSaveHit(Actor* a, Msg* m);
u32 FoeNextState(void* a);
int FoeQuery(Actor* a, Msg* m);
int FoeStunDraw(Actor* a, Msg* m);

// Hash of a name, upper-cased. Inline: same helper as in Extinguisher and other units; retail tests even the
// address of a literal for null.
inline u32 StrHash(const char* s) {
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

// The same with a seed (HostRideABehavior in u_801F676C).
inline u32 StrHashSeed(const char* s, u32 h) {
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

inline float Min(float a, float b) { return a < b ? a : b; }

inline int Min(int a, int b) { return a < b ? a : b; }

inline float Max(float a, float b) { return a > b ? a : b; }

inline float Clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

// 0x80244728: actor message handler.
static inline void FoeStateName(void* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Sends a command with an int argument. Inline: retail loads the id before it builds the message.
static inline void FoeCommand(int id, u32 key, int value) {
    CommandMsg q;
    q.key = key;
    *(int*)&q.value = value;
    q.unk8 = 0;
    SendMsg(id, 0x41D, &q);
}

// Consumes the save tag from the message's byte buffer and checks it. Retail sets a 1/0 result and tests it again
// after the branch: an inline.
static inline int FoeReadTag(Msg* m) {
    if (m->arg0C < 4) {
        return 0;
    }
    u32* tag = (u32*)m->arg08;
    m->arg0C += 4;
    m->key -= 4;
    m->arg08 += 4;
    if (*tag == StrHash("[CRDSAVE]")) {
        return 1;
    }
    return 0;
}

// Draws the foe, red while the stun fades. Inline: the case has its own locals below the ones of the message handler.
static inline int FoeDraw(FoeBeh* b, Msg* m) {
    Actor* a = m->actor;
    a->unk13C = 0.0f;
    int model = fn_800AFD20(a);
    int bone = fn_8003A1F0(model, a->pose, ModelAnimate(a->model, 0, 0));
    int* draw = &m->arg10;          // the message's colour block
    Skin* tint = (Skin*)draw;
    if (b->stunTimer < 1000.0f) {
        tint = SkinBlendTint((Skin*)draw, 0xFF, 0, 0, Clamp01((1000.0f - b->stunTimer) / 1000.0f));
    }
    fn_8003F15C(model, bone, a->unkD0, tint, 0, 1.0f);
    return 1;
}

// The 0x41D command. Inline: its message lies below the names of case 0x41E on the stack.
static inline int FoeSetOption(Actor* a, FoeBeh* b, Msg* m) {
    if (fn_80019F88(m, a) != 0) {
        return 1;
    }
    switch (m->key) {
    case 0x6B22F882:
    case (int)0xB81E9CA6:
        b->maxHp = (float)m->arg0C;
        b->hp = b->maxHp;
        return 1;
    case 0x6CDD4580:
        b->unk18 = m->arg0C;
        return 1;
    case (int)0xE7D45EFF:
        if (b->link != -1 && m->arg0C == 0) {
            FoeCommand(b->link, 0x3ECC2A7C, 1);
            b->link = -1;
        }
        break;
    }
    return 0;
}

int FoeMsg(int msg, void* p) {
    FoeBeh* b;
    Msg* m = (Msg*)p;
    Actor* a = m->actor;

    b = a->beh;
    switch (msg) {
    case 0:
        return FoeDraw(b, m);
    case 0x400:
        m->key = OwnerId(a);
        m->arg0C = a->health > 0.0f ? 1 : 0;
        *(float*)&m->arg10 = 1.0f;
        *(float*)&m->arg14 = 1.0f;
        m->arg18 = 2;
        m->arg1C = 0;
        return 1;
    case 0x7102:
        if (b != 0) {
            if (m->key < 0x60) {
                m->arg10 = 0;
                return 1;
            }
            u32 tag = StrHash("[CRDSAVE]");
            memcpy((void*)m->arg08, &tag, 4);
            m->arg0C += 4;
            m->key -= 4;
            m->arg08 += 4;
            memcpy((void*)m->arg08, b, 0x5C);
            m->arg0C += 0x5C;
            m->key -= 0x5C;
            m->arg08 += 0x5C;
            return 1;
        }
        return 1;
    case 0x7103:
        if (b != 0) {
            if (m->arg0C < 0x60) {
                m->arg10 = 0;
                return 1;
            }
            if (!FoeReadTag(m)) {
                return 1;
            }
            memcpy(b, (void*)m->arg08, 0x5C);
            m->arg0C -= 0x5C;
            m->arg08 += 0x5C;
            return 1;
        }
        return 1;
    case 0x41D:
        return FoeSetOption(a, b, m);
    case 0x41E:
        switch (m->key) {
        case 0x63F94A69: {
            Target* t = (Target*)FollowGetTargetObj(a->flags);
            if (t != 0) {
                m->arg0C = t->id;
            } else {
                m->arg0C = -1;
            }
            return 1;
        }
        case (int)0x832DF50A:
            if (lbl_804D3568 == -1) {
                lbl_804D3568 = AssetFind(0xF1754BF2, 0x21C5E0);
            }
            m->arg0C = lbl_804D3568;
            return 1;
        case (int)0xAD8576FA:
            FoeStateName(&m->arg0C, gFoeStates[b->state].name);
            return 0;
        case 0x17A802E8:
            m->arg0C = b->targetId;
            return 1;
        }
        return 0;
    case 0x407:
        return FoeSaveHit(a, m);
    case 0xC14:
        return FoeStunDraw(a, m);
    case 0x1800:
        fn_800C725C(a, m);
        ConditionUpdateBit(a->flags, 4, 1);
        b->targetId = m->key;
        return 1;
    case 0x40A:
        return FoeQuery(a, m);
    case 0x409:
        if (ActorPlayAnim(OwnerId(a), m->arg0C, m->arg08) != 0) {
            return 1;
        }
        switch (m->arg0C) {
        case 0x272CAC:
            if (gFoeStates[b->state].canLeave(a) != 0) {
                FollowSetTargetObj(a->flags, (void*)m->key);
                if (gFoeStates[5].enter(a) == 0) {
                    gFoeStates[b->state].enter(a);
                }
            }
            return 1;
        }
        return 0;
    case 0x3000:
        b->stunTimer = 1100.0f;
        return 0;
    }
    return 0;
}

// 0x80244F24: "QUERY" message: decides whether the actor wants to talk to the player.
// The id of the object the player is in.
static inline u32 PlayerSlotTag(Player* player) {
    return *player->slots[PlayerInHost((Actor*)player)];
}

int FoeQuery(Actor* a, Msg* m) {
    struct {
        Actor* from;
        int owner;
        int pad8[6];
    } req;
    Player* player;

    req.from = m->actor;
    req.owner = OwnerId(a);
    m->actor->msgFn(0x400, &req);
    if (ActorPlayAnim(OwnerId(a), StrHashSeed("QUERY", m->arg08), m->key) != 0) {
        m->arg0C = 0;
        return 1;
    }
    if (fn_80049940() != 0) {
        if ((u32)m->arg08 == 0x7C44EC3D) {
            m->arg0C = (int)0xA53F7E23;
            return 1;
        }
        return 0;
    }
    if (MemFlagIsSet(a->flags, 0xB) != 0) {
        return 1;
    }
    if (HasCondition(a->flags, 10) != 0 || HasCondition(a->flags, 9) != 0) {
        return 0;
    }
    if ((u32)m->arg08 == 0x3CA34BD6 && MemFlagIsSet(a->flags, 0x20) == 0) {
        m->arg0C = 0x1379C466;
        return 1;
    }
    if (ActorAnimState(a->handle, 0xDC35206A) == 0) {
        return 0;
    }
    if (HasCondition(a->flags, 0xB) != 0) {
        return 0;
    }
    player = GetPlayer();
    if (player == 0) {
        return 0;
    }
    if (player->held != 0 && (int)((u32)player->held->handle >> 24) == 1) {
        return 0;
    }
    if (PlayerSlotTag(player) == 0x04624485 || PlayerSlotTag(player) == 0x13C05 ||
        PlayerSlotTag(player) == 0xE0AB9B4F || PlayerSlotTag(player) == 0xFFF5) {
        return 0;
    }
    if (MemFlagIsSet(a->flags, 0x1E) != 0) {
        return 0;
    }
    if ((u32)m->arg08 == 0x7C44EC3D) {
        int slot = fn_800B26B8(a);
        if (slot != 4 && fn_800B22F8(a, slot) <= 1) {
            return 0;
        }
    }
    {
        int block[5];
        block[1] = 0;
        block[3] = -1;
        m->arg0C = 0x272CAC;
        block[2] = m->arg0C;
        SendMsg(m->key, 0x40B, block);
    }
    return 1;
}

// 0x80245288: 0xC14 event (stun overlay and flag messages).
int FoeStunDraw(Actor* a, Msg* m) {
    FoeBeh* b = a->beh;

    switch (m->arg0C) {
    case (int)0xB273F193: {
        u8 red;
        u8 green;
        u8 blue;
        float full = b->hp / b->maxHp;
        float t = Max(Min(full, 1.0f), 0.0f);
        if (b->state == 4) {
            if (b->flags & 1) {
                red = 0xFF;
                green = 0x80;
                blue = 0;
            } else {
                red = 0xFF;
                green = 0;
                blue = 0;
            }
            b->flags ^= 1;
        } else {
            red = 0xFF;
            green = 0x80;
            blue = 0;
        }
        GhostShotDrawSprite(-3, 0x140, 0x1A6, 0x140, 7, red, green, blue, 0xFF, 1.0f, 1.0f, 1.0f, t);
        TextBegin();
        TextSetSize(10);
        DebugTextPos(0xA0, 0x1AE, 1);
        TextSetColor(0xFF, 0xFF, 0, 0xFF);
        TextSetAlign(1);
        DebugText("Stun  ");
        return 1;
    }
    case 0x7603EBEB:
        b->link = m->key;
        return 1;
    case (int)0xE18980E3:
        b->unk30 = 1;
        return 1;
    case 0x7BDA2B92:
        a->flags4C &= ~8;
        lbl_804D54B8 = 50.0f;
        return 1;
    }
    return 0;
}

// Order to walk to a path point (fn_800C725C).
struct FoePathOrder {
    int unk0;               // 0x00
    int target;             // 0x04
    int flags;              // 0x08
    char pad0C[0x20 - 0x0C];
};

// Picks the next path point of the foe's group: another one than the last, or -1 without a group. Inline: retail
// repeats the block in both branches of the chase update that start a new path.
inline int FoeFindTarget(Actor* a) {
    FoeBeh* b = a->beh;
    int found = -1;
    if (b->unk18 == -1) {
        return found;
    }
    if (b->targetId == -1 || (float)rand() / 32767.0f < 0.33f) {
        found = fn_800B8D68(b->unk18, 0, 0);
    }
    if (found == -1 || found == b->targetId) {
        struct {
            int unk0;
            int id;
        } q;
        SendMsg(b->targetId, 0x41A, &q);
        found = q.id;
        if (found == -1 || (u32)b->unk18 != fn_800B7020(found)) {
            found = fn_800B8D68(b->unk18, 0, 0);
        }
    }
    return found;
}

// 0x8024543C: hit handler (damage, stagger and retargeting).
int FoeSaveHit(Actor* a, Msg* m) {
    FoeBeh* b = a->beh;
    if (a->unk8F8 == 6) {
        return 1;
    }
    if (m->arg14 == (int)0xA349664A || m->arg14 == 0x11A6B || (int)((u32)m->arg08 >> 24) != 2) {
        return 1;
    }
    m->damage *= 0.01f * (float)fn_800BA84C(6);
    a->unk214 = m->arg44;
    if (b->state != 4 && m->arg14 != (int)0xB9FC42F5) {
        if (b->hp > 0.0f && lbl_804D356C != ModelBoneName(a->model, m->arg44)) {
            int i;
            if (HasCondition(a->flags, 0x3B) != 0 && b->link == -1) {
                for (i = 0; i < 10; i++) {
                    if (b->bones[i] == ModelBoneName(a->model, m->arg44)) {
                        break;
                    }
                }
                if (i < 10) {
                    b->hp -= 0.34f * b->maxHp;
                    a->health -= m->damage * lbl_804D3578;
                    ConditionSetBit(a->flags, 4, 1);
                    ActorPlayAnim(a->handle, 0x47DCD34, m->arg08);
                } else {
                    a->health -= m->damage * lbl_804D3574;
                    ActorPlayAnim(a->handle, 0x47DCD34, m->arg08);
                }
                if (b->hp <= 0.0f) {
                    b->stunTimer = 0.0f;
                    ActorPlayAnim(a->handle, 0x2288A7B4, m->arg08);
                }
            } else {
                if (b->link == -1 && b->unk30 == 1) {
                    b->unk20 += lbl_804D357C;
                }
                for (i = 0; i < 10; i++) {
                    if (b->bones[i] == ModelBoneName(a->model, m->arg44)) {
                        break;
                    }
                }
                if (i < 10) {
                    a->health -= m->damage * lbl_804D3578;
                    ConditionSetBit(a->flags, 4, 1);
                    ActorPlayAnim(a->handle, 0x47DCD34, m->arg08);
                } else {
                    a->health -= m->damage * lbl_804D3574;
                    ActorPlayAnim(a->handle, 0x47DCD34, m->arg08);
                }
                if (b->hp <= 0.0f) {
                    ActorPlayAnim(a->handle, 0x2288A7B4, m->arg08);
                } else {
                    void* target = FollowGetTargetObj(a->flags);
                    if (a->unk220 == 0 && b->unk20 < 1.0f - lbl_804D3570 && b->link == -1) {
                        FoePathOrder order;
                        memset(&order, 0, 0x20);
                        order.target = FoeFindTarget(a);
                        if (a->health < 0.6f * (float)a->info->maxHealth) {
                            order.flags = 0x13E6B;
                        } else {
                            order.flags = 0x2889C9;
                        }
                        fn_800C725C(a, &order);
                        FollowSetTargetObj(a->flags, target);
                        b->targetId = order.target;
                        if ((float)rand() / 32767.0f < 0.33f && fn_8008EA9C(a->unkD4, 1) == 0) {
                            RangeResetPending(a->flags);
                        }
                    }
                }
            }
        } else {
            m->arg58 = 1;
        }
        return 1;
    }
    if (m->arg14 != (int)0xB9FC42F5) {
        return 1;
    }
    if (MemFlagIsSet(a->flags, 10) != 0) {
        m->damage = Min(m->damage, a->health - 1.0f);
    }
    a->health -= m->damage * lbl_804D3580;
    a->health = (float)Min((int)a->health, a->info->maxHealth);
    b->hp = b->maxHp;
    ConditionSetBit(a->flags, 4, 1);
    ConditionSetBit(a->flags, 5, 0);
    ActorPlayAnim(a->handle, 0xA464660E, m->arg08);
    if (a->health <= 0.0f) {
        if (a->extra != 0 && ExtraGetId(a->extra) == 0) {
            ExtraTrailAttach(a->extra);
        }
        if (a->unk8F8 != 4 && a->unk8F8 != 6 && HasCondition(a->flags, 9) == 0 && HasCondition(a->flags, 10) == 0) {
            if (HasCondition(a->flags, 0xC) != 0) {
                ConditionSetBit(a->flags, 0xC, 0);
                fn_80090390(a->unkD4, 0);
            }
            ConditionSetBit(a->flags, 9, 1);
            if (m->arg14 == 0x6CA5F172) {
                ConditionSetBit(a->flags, 0xF, 1);
            }
        }
    }
    if (m->arg14 != 0x6CA5F172) {
        fn_800B20B8(a, m->arg08);
        if (a->extra != 0) {
            ExtraTrailApply(a->extra, (ExtraMsg*)m);
        }
    }
    return 1;
}

// 0x80245AFC: per-frame update.
int FoeUpdate(void* owner) {
    Actor* a;
    FoeBeh* b;
    int changed;

    a = (Actor*)owner;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (b->stunTimer < 1000.0f) {
        b->stunTimer += a->dt;
    }
    if (HasCondition(a->flags, 9) != 0 || HasCondition(a->flags, 10) != 0 || HasCondition(a->flags, 0xB) != 0) {
        fn_80162658(a, a->sm);
        return 1;
    }
    if (0.0f != lbl_804D54B8) {
        lbl_804D54B8 -= a->dt;
        if (lbl_804D54B8 < 0.0f) {
            lbl_804D54B8 = 0.0f;
            a->flags4C |= 8;
        }
    }
    if (a->unk268 > fn_800BEF9C(a->unk2C4)) {
        a->unk268 = fn_800BEF9C(a->unk2C4);
    }
    changed = gFoeStates[b->state].update(a);
    if (fn_800BAF40(a) == -1) {
        a->unk288 = 0;
        a->unk26C = 0;
    }
    fn_80162658(a, a->sm);
    if (changed != 0) {
        int next = FoeNextState(a);
        if (next != b->state && gFoeStates[b->state].canLeave(a) != 0) {
            if (gFoeStates[next].enter(a) == 0) {
                gFoeStates[b->state].enter(a);
            }
        }
    }
    return 1;
}

// 0x80245CE4: destroy.
void FoeDestroy(Actor* a) {
    a->update = 0;
    VFree(a->beh);
    a->beh = 0;
}

// 0x80245D24: create.
void FoeCreate(Actor* a) {
    FoeBeh* b;
    a->update = FoeUpdate;
    b = (FoeBeh*)VAlloc(0x5C);
    if (b == 0) {
        a->beh = 0;
    } else {
        a->beh = b;
        a->unkFC = (void*)fn_800CE96C;
        a->unk604 = (void*)fn_800CF064;
        a->unk5FC = (void*)fn_800CC984;
        a->unk600 = (void*)fn_80247EB0;
        b = a->beh;
        b->state = 0;
        b->maxHp = 8000.0f;
        b->hp = b->maxHp;
        b->flags = 0;
        b->timerA = 100.0f;
        b->timerB = 12000.0f;
        b->targetId = -1;
        b->unk18 = -1;
        b->unk20 = 1.0f;
        b->stunTimer = 1100.0f;
        b->link = -1;
        b->fire = -1;
        b->unk30 = 1;
        b->bones[0] = AssetFind(0xF1754BF2, 0x922BF04E);
        b->bones[1] = AssetFind(0xF1754BF2, 0x922BF04F);
        b->bones[2] = AssetFind(0xF1754BF2, 0x21C5E0);
        b->bones[3] = AssetFind(0xF1754BF2, 0x24805F);
        b->bones[4] = AssetFind(0xF1754BF2, 0x11520);
        b->bones[5] = AssetFind(0xF1754BF2, 0xB87B120F);
        b->bones[6] = AssetFind(0xF1754BF2, 0xD5FCFDC3);
        b->bones[7] = AssetFind(0xF1754BF2, 0x101844CC);
        b->bones[8] = AssetFind(0xF1754BF2, 0x48874F6E);
        b->bones[9] = AssetFind(0xF1754BF2, 0x4A53FC1);
        lbl_804D356C = AssetFind(0xF1754BF2, 0x645E8EAC);
        ConditionUpdateBit(a->flags, 6, 1);
        ConditionUpdateBit(a->flags, 0x1C, 1);
        gFoeStates[b->state].enter(a);
        lbl_804D3568 = AssetFind(0xF1754BF2, 0x21C5E0);
    }
}

// 0x80245F6C: enter-state check for the stun state (is the player allowed to interrupt?).
// Reports an animation result to an object. Inline: retail loads both ids before the test.
static inline void FoeReply(int to, int id, int result) {
    if (to != -1) {
        EventMsg e;
        e.target = id;
        e.key = 0xAF699ED0;
        e.value = result;
        SendMsg(to, 0xC14, &e);
    }
}

bool FoeUpdateStunCheck(Actor* a) {
    Target* t;
    FoeBeh* b;

    if (a == 0) {
        return 0;
    }
    b = a->beh;
    t = (Target*)FollowGetTargetObj(a->flags);
    if (t == 0 || (int)(t->id >> 24) != 2) {
        int id = a->handle;
        FoeReply(GetPlayer()->handle, id, 0);
        b->flags |= 2;
        return 1;
    }
    if ((b->flags & 2) == 0) {
        b->flags |= 2;
        int result = ActorPlayAnim(a->handle, 0xDC35206A, t->id);
        FoeReply(t->id, a->handle, result);
    }
    return fn_8020B97C(t) == 0;
}

// 0x8024608C: leave-state check for the stun state.
int FoeLeaveStun(Actor* a) {
    u32 f;
    if (a == 0) {
        return 0;
    }
    f = a->beh->flags;
    if ((f & 2) == 0) {
        return 0;
    }
    a->beh->flags = f & ~2;
    RangeResetPending(a->flags);
    if (MemFlagIsSet(a->flags, 0x1F) == 0) {
        ConditionUpdateBit(a->flags, 0x16, 0);
    }
    return 1;
}

// 0x80246110: enter the stun state.
int FoeEnterStun(Actor* a) {
    FoeBeh* b;
    if (a == 0) {
        return 0;
    }
    b = a->beh;
    if (FollowGetTargetObj(a->flags) == 0) {
        return 0;
    }
    a->unk288 = 0;
    b->state = 5;
    b->flags &= ~2;
    if (MemFlagIsSet(a->flags, 0x1F) == 0) {
        ConditionUpdateBit(a->flags, 4, 1);
    }
    return 1;
}

// 0x802461AC: update for the attack state (retarget, aim, recharge).
int FoeUpdateAttack(void* owner) {
    Actor* a = (Actor*)owner;
    FoeBeh* b = a->beh;
    Target* target = 0;
    int idx;

    if (MemFlagIsSet(a->flags, 5) != 0) {
        return 1;
    }
    idx = fn_800B26B8(a);
    if (idx != 4) {
        if (fn_800B1EF4(a, idx) == 0) {
            fn_800B261C(a, idx, (int*)&target);
            fn_800B22F8(a, idx);
            if (target == 0 || fn_800B22F8(a, idx) > 1) {
                RangeResetPending(a->flags);
            } else {
                fn_800B2418(1000000.0f, a, idx);
                fn_800B1F20(a, idx);
                fn_800B1AB8(-1.0f, a, idx, 1);
            }
        } else if (fn_800B2454(a, idx) == 0) {
            fn_800B2418(1000000.0f, a, idx);
        }
        fn_800B261C(a, idx, (int*)&target);
        if (target != FollowGetTargetObj(a->flags)) {
            FollowSetTargetObj(a->flags, target);
        }
    } else {
        RangeResetPending(a->flags);
    }
    if (target != 0 && (int)(target->id >> 24) == 2 && PlayerInHost((Actor*)target) == 0) {
        RangeResetPending(a->flags);
    }
    target = (Target*)FollowGetTargetObj(a->flags);
    if (target != 0) {
        Vec3 pos;
        float angle;
        pos.x = (float)target->pos[0];
        pos.y = (float)target->pos[1];
        pos.z = (float)target->pos[2];
        angle = ActorAngleToPos(a, &pos);
        if (MemFlagIsSet(a->flags, 4) == 0) {
            static float sTurnAngle = 45.0f;
            if (__fabsf(angle) > sTurnAngle) {
                ConditionUpdateBit(a->flags, 4, 1);
            }
        } else if (__fabsf(angle) < 5.0f) {
            ConditionUpdateBit(a->flags, 4, 0);
        }
    } else {
        ConditionUpdateBit(a->flags, 4, 0);
    }
    b->hp += 0.001f * (800.0f * a->dt);
    if (b->hp >= b->maxHp) {
        b->hp = b->maxHp;
        return 1;
    }
    return 0;
}

// 0x80246494: leave the stun state (reset timers by remaining health).
int FoeLeaveAttack(Actor* a) {
    FoeBeh* b = a->beh;
    ConditionSetBit(a->flags, 5, 0);
    ConditionUpdateBit(a->flags, 4, 1);
    b->unk20 = 0.0f;
    b->unk30 = 0;
    if (a->health > 0.667f * (float)a->info->maxHealth) {
        b->timerA = 1600.0f;
        b->timerB = 9000.0f;
    } else if (a->health > 0.333f * (float)a->info->maxHealth) {
        b->timerA = 800.0f;
        b->timerB = 8000.0f;
    } else {
        b->timerA = 250.0f;
        b->timerB = 12000.0f;
    }
    return 1;
}

// 0x8024658C: enter the fire state (spawns the grenade/projectile).
// Reply to message 0x411: the placement of a bone.
struct BoneReply {
    int unk0;               // 0x00
    u32 key;                // 0x04
    char pad08[0x10 - 0x08];
    Placement bone;         // 0x10
};

int FoeEnterFire(Actor* a) {
    FoeBeh* b = a->beh;

    b->state = 4;
    fn_800BBCA8(a);
    a->unk288 = 0;
    fn_80162610(a, a->sm, 0);
    ConditionSetBit(a->flags, 5, 1);
    if (b->link == -1) {
        float speed;
        PlaceF place;
        BoneReply reply;
        Vec3 delta;
        Vec3 dir;

        if (a->health > 0.667f * (float)a->info->maxHealth) {
            speed = 555.0f;
        } else if (a->health > 0.333f * (float)a->info->maxHealth) {
            speed = 1666.0f;
        } else {
            speed = 3333.0f;
        }
        reply.key = AssetFind(0xF1754BF2, StrHash("WP_FIRE2"));
        SendMsg(a->handle, 0x411, &reply);
        ActorGetMatrix((Mtx34*)&place, (Actor*)&reply.bone);
        delta.x = place.pos.x - a->p84[0];
        delta.y = place.pos.y - a->p84[1];
        delta.z = place.pos.z - a->p84[2];
        fn_8016D440(&dir.x, &delta.x);
        dir.x = -20.0f;
        if (b->fire != -1) {
            Player* player = GetPlayer();
            if (player->held == 0 || player->held->handle != b->fire) {
                FoeCommand(b->fire, 0x3ECC2A7C, 1);
                b->fire = -1;
            }
        }
        b->fire = GrenadeSpawn(speed, a->handle, &place.pos, &dir, 0);
        ActorPlayAnim(a->handle, 0x1F52224C, b->fire);
    }
    return 1;
}

// 0x80246830: leave check for the fire state.
int FoeLeaveFire(Actor* a) {
    if (MemFlagIsSet(a->flags, 5) != 0) {
        return 1;
    }
    if (HasCondition(a->flags, 0x30) != 0) {
        return 0;
    }
    return 1;
}

// 0x80246888: states with nothing to check.
int FoeLeaveOk(void) { return 1; }

// 0x80246890: enter the guard state.
int FoeEnterGuard(Actor* a) {
    a->beh->state = 3;
    fn_800BBCA8(a);
    a->unk288 = 0;
    fn_80162610(a, a->sm, 0);
    return 1;
}

// Reply to message 0x400.
struct TargetReply {
    Target* actor;          // 0x00
    int unk4;               // 0x04
    int unk8;               // 0x08
    int valid;              // 0x0C
    int unk10;              // 0x10
    int unk14;              // 0x14
    int mask;               // 0x18
    int unk1C;              // 0x1C
};

// Normalizes src into dst and returns the old length (0 for a near-zero vector). C stand-in for the shared asm
// VecNormalize: with `#include "game/vecnorm.h"` instead, FoeUpdateChase and the whole unit match. The asm helper may
// only be used once the unit is Matching; swap it in when flipping.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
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

// Squared length. Inline: retail gives the result the rank of an inline's local (f31, before VecNormalize's own).
static inline float LengthSq(float x, float y, float z) {
    float sum = x * x + y * y + z * z;
    return sum;
}

// Start and end of a visibility test, in world units.
struct FoeSegment {
    IVec3 from;             // 0x00
    IVec3 to;               // 0x0C
};

// 0x802468E4: update for the chase state (target tracking, shooting decisions).
int FoeUpdateChase(void* owner) {
    Actor* a;
    FoeBeh* b;
    int idx;
    Target* target;
    TargetReply reply;
    FoeSegment seg;
    TargetReply link;
    float dx;
    float dy;
    float dz;
    float distSq;
    int canShoot = 1;
    int retarget = 0;
    if (owner == 0) {
        return 0;
    }
    a = (Actor*)owner;
    b = a->beh;
    if (MemFlagIsSet(a->flags, 5) != 0) {
        return 1;
    }
    if (b->hp <= 0.0f) {
        return 1;
    }
    idx = fn_800B26B8(a);
    if (a->unk21C == 0 && FollowGetTargetObj(a->flags) == 0) {
        fn_800B261C(a, idx, (int*)&target);
        if (target != 0) {
            FollowSetTargetObj(a->flags, target);
        }
    }
    if (idx != 4) {
        if (fn_800B1EF4(a, idx) == 0) {
            fn_800B261C(a, idx, (int*)&target);
            fn_800B22F8(a, idx);
            fn_800B2418(1000000.0f, a, idx);
            fn_800B1F20(a, idx);
            fn_800B1AB8(-1.0f, a, idx, 1);
        } else if (fn_800B2454(a, idx) == 0) {
            fn_800B2418(1000000.0f, a, idx);
        }
        fn_800B261C(a, idx, (int*)&target);
        if (target != FollowGetTargetObj(a->flags) && a->unk21C == 0) {
            FollowSetTargetObj(a->flags, target);
        }
    } else {
        RangeResetPending(a->flags);
    }
    target = (Target*)FollowGetTargetObj(a->flags);

    if (b->link != -1) {
        Target* old;
        link.actor = 0;
        SendMsg(b->link, 0x400, &link);
        old = link.actor;
        if (old == 0) {
            b->link = -1;
        } else if (a->unk220 == 0) {
            dx = (float)old->pos[0];
            dy = (float)old->pos[1];
            dz = (float)old->pos[2];
            float gapSq;
            float along;
            dx -= a->p84[0];
            dy -= a->p84[1];
            dz -= a->p84[2];
            distSq = LengthSq(dx, dy, dz);
            int next = FoeFindTarget(a);
            SendMsg(next, 0x400, &link);
            Target* point = link.actor;
            if (point == 0) {
                gapSq = 0.0f;
                along = 10000.0f;
            } else {
                Vec3 dir;
                int gx = point->pos[0] - old->pos[0];
                int gy = point->pos[1] - old->pos[1];
                int gz = point->pos[2] - old->pos[2];
                gapSq = (float)(gx * gx + gy * gy + gz * gz);
                dir.x = (float)point->pos[0];
                dir.y = (float)point->pos[1];
                dir.z = (float)point->pos[2];
                dir.x -= a->p84[0];
                dir.y -= a->p84[1];
                dir.z -= a->p84[2];
                dir.z = 0.0f;
                VecNormalize(&dir, &dir);
                dx = (float)old->pos[0];
                dy = (float)old->pos[1];
                dz = (float)old->pos[2];
                dx -= a->p84[0];
                dy -= a->p84[1];
                dz -= a->p84[2];
                dir.z = 0.0f;
                along = dx * dir.x + dy * dir.y + dz * dir.z;
            }
            // near the linked point, and the next one is far from it and not behind it: walk on
            if (distSq < 2890000.0f && gapSq > 2890000.0f && along < 384.0f && old->pos[2] < a->pos[2] + 0x80) {
                FoePathOrder order;
                memset(&order, 0, 0x20);
                order.target = next;
                if (a->health < 0.6f * (float)a->info->maxHealth) {
                    order.flags = 0x13E6B;
                } else {
                    order.flags = 0x2889C9;
                }
                fn_800C725C(a, &order);
                FollowSetTargetObj(a->flags, target);
                retarget = 1;
                a->unk288 = a->unk21C;
                b->targetId = order.target;
                fn_80162610(a, a->sm, 0);
                b->link = -1;
            }
        }
    }

    if (target != 0) {
        seg.from.x = a->pos[0];
        seg.from.y = a->pos[1];
        seg.from.z = a->pos[2];
        seg.to.x = target->pos[0];
        seg.to.y = target->pos[1];
        seg.to.z = target->pos[2];
    }
    if (target != 0 && fn_8001F928(a, &seg, 0x9000A200, GrenadeTrue, 0) != 0) {
        canShoot = 0;
    }

    if (target == 0 || SendMsg(target->id, 0x400, &reply) == 0 || reply.valid == 0 || (reply.mask & 2) == 0) {
        ConditionUpdateBit(a->flags, 0x15, 0);
        RangeResetPending(a->flags);
        ActorPlayAnim(a->handle, StrHash("onLostTarget"), a->handle);
    } else {
        int wantMelee = 0;
        int wantBurst = 0;
        b->timerA -= a->dt;
        b->timerB -= a->dt;
        dx = (float)target->pos[0];
        dy = (float)target->pos[1];
        dz = (float)target->pos[2];
        dx -= a->p84[0];
        dy -= a->p84[1];
        dz -= a->p84[2];
        distSq = LengthSq(dx, dy, dz);
        if (HasCondition(a->flags, 0x10) == 0) {
            if (fn_80162940(a->sm, 2) != 0 && fn_80162940(a->sm, 8) != 0 && a->unk288 == 0 && canShoot != 0 &&
                fn_8008EA9C(a->unkD4, 1) == 0) {
                wantBurst = 1;
            }
            if (fn_80162940(a->sm, 1) != 0 && fn_80162940(a->sm, 4) != 0 && b->unk20 < 1.0f - lbl_804D3570 &&
                fn_8008EA9C(a->unkD4, 1) == 0) {
                wantMelee = 1;
            }
        }
        if (distSq < 409600.0f && a->unk21C == 0) {
            Fn800901AC(a->unkD4, 1);
            ConditionSetBit(a->flags, 0x30, 1);
            return 1;
        }
        if (a->health > 0.667f * (float)a->info->maxHealth) {
            if (FollowLineCheckActorDist(a, FollowGetTargetObj(a->flags), 0.8f) != 0) {
                if (b->timerA <= 0.0f) {
                    if (wantBurst != 0 && b->timerA < 0.0f &&
                        (float)rand() / 32767.0f < lbl_804D3570 + b->unk20) {
                        fn_80162610(a, a->sm, 2);
                        b->timerA = 1000.0f * ((float)rand() / 32767.0f) + 3000.0f;
                        b->unk20 = 0.0f;
                    } else if (wantMelee != 0) {
                        ConditionSetBit(a->flags, 0x2F, 1);
                        fn_80162610(a, a->sm, 1);
                        b->timerA = 1400.0f * ((float)rand() / 32767.0f) + 1600.0f;
                    }
                }
            } else {
                canShoot = 0;
            }
        } else if (a->health > 0.333f * (float)a->info->maxHealth) {
            if (FollowLineCheckActorDist(a, FollowGetTargetObj(a->flags), 0.8f) != 0) {
                if (b->timerA <= 0.0f) {
                    if (wantBurst != 0 && (float)rand() / 32767.0f < lbl_804D3570 + b->unk20) {
                        fn_80162610(a, a->sm, 2);
                        b->timerA = 1500.0f * ((float)rand() / 32767.0f) + 1500.0f;
                        b->unk20 = 0.0f;
                    } else if (wantMelee != 0) {
                        ConditionSetBit(a->flags, 0x2F, 1);
                        fn_80162610(a, a->sm, 1);
                        b->timerA = 800.0f * ((float)rand() / 32767.0f) + 800.0f;
                    }
                }
            } else {
                canShoot = 0;
            }
        } else if (FollowLineCheckActorDist(a, FollowGetTargetObj(a->flags), 0.8f) != 0) {
            if (b->timerA <= 0.0f) {
                if (wantBurst != 0 && (float)rand() / 32767.0f < lbl_804D3570 + b->unk20) {
                    fn_80162610(a, a->sm, 2);
                    b->timerA = 500.0f * ((float)rand() / 32767.0f) + 1000.0f;
                    b->unk20 = 0.0f;
                } else if (wantMelee != 0) {
                    ConditionSetBit(a->flags, 0x2F, 1);
                    fn_80162610(a, a->sm, 1);
                    b->timerA = 350.0f * ((float)rand() / 32767.0f) + 250.0f;
                }
            }
        } else if (wantBurst != 0) {
            fn_80162610(a, a->sm, 2);
            b->timerA = 500.0f * ((float)rand() / 32767.0f) + 1000.0f;
        } else {
            canShoot = 0;
        }
    }

    if ((fn_8016325C(a->sm) == 5 && retarget == 0) || HasCondition(a->flags, 0x10) != 0) {
        return 0;
    }
    if (a->unk220 == 2) {
        a->unk10C = (void*)fn_800C748C;
        if (FollowGetTargetObj(a->flags) != a->unk22C || a->unk288 != a->unk21C) {
            if (a->unk21C != 0) {
                a->unk288 = a->unk21C;
                fn_800BC56C(a, (int)a->unk22C);
            }
        }
        if (fn_800BAF40(owner) == -1 && a->unk21C != 0) {
            a->unk288 = 0;
        }
    } else if (a->unk220 == 0) {
        a->unk21C = 0;
        a->unk288 = 0;
        if (canShoot == 0 && b->link == -1) {
            FoePathOrder order;
            memset(&order, 0, 0x20);
            order.target = FoeFindTarget(a);
            if (a->health < 0.6f * (float)a->info->maxHealth) {
                order.flags = 0x13E6B;
            } else {
                order.flags = 0x2889C9;
            }
            fn_800C725C(a, &order);
            FollowSetTargetObj(a->flags, target);
            a->unk288 = a->unk21C;
            fn_800BC56C(a, (int)a->unk22C);
            b->targetId = order.target;
            if ((float)rand() / 32767.0f < 0.33f) {
                RangeResetPending(a->flags);
            }
        }
    }
    return 0;
}

// 0x802478E4: enter the idle-look state.
int FoeEnterLook(Actor* a) {
    a->unk10C = (void*)FollowOffsetUpdate;
    fn_80162610(a, a->sm, 0);
    return 1;
}

// 0x8024791C: enter state 2.
int FoeEnterState2(Actor* a) {
    a->beh->state = 2;
    ConditionUpdateBit(a->flags, 4, 1);
    ConditionUpdateBit(a->flags, 3, 1);
    return 1;
}

// 0x80247974: update for state 1.
int FoeUpdateState1(void* owner) {
    Actor* a = (Actor*)owner;
    int idx;
    if (a == 0) {
        return 0;
    }
    idx = fn_800B26B8(a);
    if (idx != 4) {
        int target;
        fn_800B261C(a, idx, &target);
        if (fn_800B1EF4(a, idx) == 0) {
            if (fn_800B22F8(a, idx) <= 2) {
                return 1;
            }
            fn_800B1F20(a, idx);
        }
    }
    if (a->unk220 == 0 && MemFlagIsSet(a->flags, 5) == 0) {
        return 1;
    }
    if (a->unk220 == 2) {
        a->unk10C = (void*)fn_800C748C;
        if (FollowGetTargetObj(a->flags) != a->unk22C || a->unk288 != a->unk21C) {
            FollowSetTargetObj(a->flags, a->unk22C);
            if (a->unk21C != 0) {
                a->unk288 = a->unk21C;
                fn_800BC56C(a, (int)a->unk22C);
            }
        }
        if (fn_800BAF40(a) == -1 && a->unk21C != 0) {
            FollowSetTargetObj(a->flags, 0);
            a->unk288 = 0;
        }
    }
    return 0;
}

// 0x80247AC8: enter state 1.
int FoeEnterState1(Actor* a) {
    a->unk10C = (void*)FollowOffsetUpdate;
    if (a->unk220 == 4) {
        a->unk220 = 0;
    }
    if (HasCondition(a->flags, 0xD) != 0) {
        ConditionSetBit(a->flags, 0xD, 0);
    }
    ConditionUpdateBit(a->flags, 0x16, 0);
    return 1;
}

// 0x80247B48: enter the plain state 1 (no side effects).
int FoeEnterPlain(Actor* a) {
    a->beh->state = 1;
    return 1;
}

// 0x80247B5C: update for state 0.
int FoeUpdateState0(Actor* a) {
    int idx;
    if (a == 0) {
        return 0;
    }
    if (a->beh->hp <= 0.0f) {
        return 1;
    }
    if (a->unk220 != 0) {
        return 1;
    }
    idx = fn_800B26B8(a);
    if (idx != 4) {
        if (fn_800B1EF4(a, idx) == 0) {
            return 1;
        }
    } else {
        ConditionUpdateBit(a->flags, 4, 0);
        RangeResetPending(a->flags);
    }
    fn_800BBCA8(a);
    return 0;
}

// 0x80247C10: leave check that always succeeds.
int FoeLeaveAlways(void) { return 1; }

// 0x80247C18: enter state 0.
int FoeEnterState0(void* p) {
    Actor* a;
    FoeBeh* b;
    int idx;
    Target* target;
    if (p == 0) {
        return 0;
    }
    a = (Actor*)p;
    b = a->beh;
    a->unk288 = 0;
    idx = fn_800B26B8(a);
    if (idx != 4) {
        char tmp[0x28];
        fn_800B261C(a, idx, (int*)&target);
        if (target != 0 && SendMsg(target->id, 0x400, tmp) != 0 && (*(u32*)(tmp + 0x18) & 2) != 0) {
            FollowSetTargetObj(a->flags, target);
        } else {
            RangeResetPending(a->flags);
        }
    } else {
        RangeResetPending(a->flags);
    }
    ConditionUpdateBit(a->flags, 3, 0);
    b->state = 0;
    return 1;
}

// 0x80247CF0: choose the next state.
u32 FoeNextState(void* owner) {
    Actor* a;
    int idx;
    FoeBeh* b;
    int cnt;
    int cur;
    Target* target = 0;

    if (owner == 0) {
        return 0;
    }
    a = (Actor*)owner;
    b = a->beh;
    cur = b->state;
    idx = fn_800B26B8(a);
    if (idx != 4) {
        cnt = fn_800B22F8(a, idx);
        fn_800B1ED4(a, idx);
    }
    if (MemFlagIsSet(a->flags, 5) != 0 && (idx == 4 || a->unk220 != 0)) {
        return 1;
    }
    if (b->hp <= 0.0f) {
        return 4;
    }
    if (HasCondition(a->flags, 0x30) != 0) {
        return 3;
    }
    if (MemFlagIsSet(a->flags, 0x15) != 0 && a->unk220 != 0) {
        return 2;
    }
    if (idx != 4) {
        fn_800B261C(a, idx, (int*)&target);
        fn_800B1ED4(a, idx);
        if (target == 0) {
            return 0;
        }
        if (cnt <= 1) {
            return 2;
        }
        if (cnt == 3 && fn_800B1EF4(a, idx) == 0) {
            fn_800B1F20(a, idx);
            return cur != b->state ? b->state : 0;
        }
        fn_800B1F20(a, idx);
    }
    if (cur != b->state) {
        return b->state;
    }
    return a->unk220 != 0;
}
