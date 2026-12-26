// u_801D9A70.cpp: a generic creature AI, the "[FSGSVE]" actor (state table 0x803ADBF8), 0x801D9A70-0x801DE4B0.
// Per-state enter / can-leave / update callbacks, message handling, attack and approach logic. Sister of the
// "[FSHSVE]" actor in u_801AADA8.cpp.
// Boundary evidence (the old range 0x801D9A70-0x801E0EDC held four files; cuts at 0x801DE4B0, 0x801DE7A0,
// 0x801E092C):
// - .rodata 0x80348D00-0x80348D78: own ghost-action name table + "QUERY", "[FSGSVE]", "Stand Attack\n",
//   "onLostTarget"; the next file has its own table at 0x80348D78.
// - .sdata2 0x804D8CA8-0x804D8D18 (int-to-float double 0x804D8CC8); the next file's pool starts at 0x804D8D18
//   with its own int-to-float double at 0x804D8D20. .data 0x803ADBF8-0x803ADCF8 (state table), .sdata
//   0x804D3240.
// Names are descriptive guesses; unmatched against retail unless noted.

#include "game/types.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

struct Creature;
struct TrailDesc;

// AI state record (0x1C bytes) at Creature::ai.
struct CreatureAi {
    int state;              // 0x00
    int pending;            // 0x04
    float time;             // 0x08
    u32 flags;              // 0x0C
    float t10;              // 0x10
    float t14;              // 0x14
    float health18;         // 0x18
};

typedef int (*CreatureFn)(Creature* c);

// One row of the state table (16 bytes).
struct CreatureOps {
    CreatureFn enter;              // 0x00
    CreatureFn canLeave;           // 0x04
    CreatureFn update;             // 0x08
    const char* name;                       // 0x0C: empty for every state
};

// Per-type data at Creature::def (only the field read here).
struct CreatureDef {
    u8 pad00[0xC8];
    int attackRange;        // 0xC8
};

struct Creature {
    u8 pad000[0x24];
    IVec3 fixedPos;         // 0x024
    int (*msgFn)(int msg, void* data);  // 0x030
    u8 pad034[4];
    int id;                 // 0x038
    u8 pad03C[0x48];
    Vec3 pos;               // 0x084
    u8 pad090[0x34];
    struct CreatureDef* def; // 0x0C4
    u8 pad0C8[0xC];
    int unkD4;              // 0x0D4
    u8 pad0D8[0x24];
    void* fnFC;             // 0x0FC
    u8 pad100[4];
    void* update104;        // 0x104
    u8 pad108[4];
    void* fn10C;            // 0x10C
    u8 pad110[0x20];
    CreatureAi* ai;         // 0x130
    u8 pad134[4];
    float dt;               // 0x138
    u8 pad13C[0xE0];
    int unk21C;             // 0x21C
    int unk220;             // 0x220
    u8 pad224[8];
    int unk22C;             // 0x22C
    u8 pad230[0x38];
    int hp;                 // 0x268
    int unk26C;             // 0x26C
    u8 flags270[0x18];      // 0x270
    int unk288;             // 0x288
    u8 pad28C[0x38];
    int maxHp;              // 0x2C4
    u8 pad2C8[0x2F0];
    float unk5B8;           // 0x5B8
    u8 pad5BC[0x40];
    void* fn5FC;            // 0x5FC
    void* fn600;            // 0x600
    void* fn604;            // 0x604
    u8 pad608[0x28C];
    u8 sub894[0x1E];        // 0x894
    u16 minRange;           // 0x8B2
    u16 maxRange;           // 0x8B4
    u8 pad8B6[0x4A];
    float unk900;           // 0x900
    float health;           // 0x904
};

// Reply to message 0x400 (layout as game/msg.h's Msg400, which this file cannot include: its QueryMsg differs).
struct Msg400 {
    void* actor;    // 0x00
    int ownerId;    // 0x04
    int unk08;      // 0x08
    int state;      // 0x0C
    float f10;      // 0x10
    float f14;      // 0x14
    int flags;      // 0x18
    int unk1C;      // 0x1C
};

// The actor a target slot points at (only its position and id are read here).
struct CreatureTarget {
    u8 pad00[0x24];
    IVec3 fixedPos;  // 0x24
    u8 pad30[8];
    int id;          // 0x38
};

// The player: its host-entry array (each entry starts with a kind word) and the actor it is bound to.
struct HostEntry {
    u32 kind;                // 0x00
};

struct Actor {
    u8 pad0000[0x26C4];
    HostEntry* hosts[8];     // 0x26C4
    CreatureTarget* unk26E4; // 0x26E4
};

// Message 0x407: an anim event with the point it happened at.
struct Msg407 {
    Creature* actor;         // 0x00
    CreatureTarget* unk04;   // 0x04
    int unk08;               // 0x08
    u8 pad0C[8];
    u32 type;                // 0x14
    IVec3 at;                // 0x18
};

// Message 0x409: play an animation.
struct Msg409 {
    Creature* actor;         // 0x00
    void* target;            // 0x04
    int anim;                // 0x08
    int arg;                 // 0x0C
};

// Message 0x40A: animation query.
struct Msg40A {
    Creature* actor;         // 0x00
    int from;                // 0x04
    u32 anim;                // 0x08
    int result;              // 0x0C
};

struct Msg40B {
    int unk0;                // 0x00
    int unk4;                // 0x04
    int unk8;                // 0x08
    int unk0C;               // 0x0C
    int unk10;               // 0x10
};

// Message 0x41D: keyed command with an integer argument.
struct Msg41D {
    Creature* actor;         // 0x00
    int cmd;                 // 0x04
    int unk08;               // 0x08
    int arg;                 // 0x0C
};

// Message 0x41E: keyed query with an integer or text reply.
struct Msg41E {
    Creature* actor;         // 0x00
    int cmd;                 // 0x04
    int unk08;               // 0x08
    Buffer result;           // 0x0C
};

// Save/load request (0x7102 save, 0x7103 load).
struct MsgSave {
    Creature* actor;         // 0x00
    int size;                // 0x04: room left
    u8* buf;                 // 0x08
    int used;                // 0x0C
    int ok;                  // 0x10
};

extern "C" {
int fn_800BEF9C(int v);
int fn_800BAF40(void* c);
void fn_80162658(Creature* c, void* p);
int fn_801DDEF0(void* p);
void VFree(void* p);
void* VAlloc(int size);
void fn_800CE96C(void);
void fn_800CF064(void);
void fn_800CC984(void);
int fn_800B26B8(void* c);
int fn_800B1EF4(Creature* c, int a);
int fn_800B261C(void* c, int a, void** out);
int fn_800B22F8(Creature* c, int a);
}
void ConditionUpdateBit(void* set, int i, int v);
int HasCondition(void* set, int i);
int ConditionSetBit(void* set, int i, int v);
void* FollowGetTargetObj(void* set);
void RangeResetPending(void* set);
int FollowLineCheckActorDist(void* self, void* target, float dist);
extern "C" {
void fn_800C9FC0(void* self, int id, float value);
int fn_800B2454(Creature* c, int slot);
}
extern "C" int fn_8008DCDC(int anim, int a, int b, int c);
int FollowOffsetUpdate(void* self);
int AssetFind(u32 a, u32 b);

void OwnerSlotAdd(void* owner, int slot, u32 callback, u32 target, u32 time);
extern "C" {
void fn_800B1F20(void* c, int slot);
void fn_800B1AB8(float a, void* c, int slot, int n);
int SendMsg(int to, int msg, void* data);
}
int ActorPlayAnim(int to, u32 msg, int from);
void TalkPlay(void* who, int line);
void FollowSetTargetObj(void* set, void* target);
void CreatureChargeCallback(void* owner, void* target);

struct QueryValue {
    String text;
};

struct QueryMsg {
    int a;
    u32 hash;
    int c;
    QueryValue result;
};

struct Owner;
int FollowLineCheck(Actor* self, Actor* target);
float OwnerValue(Owner* owner, void* target);
extern "C" {
u32 fn_800B1ED4(Creature* c, int slot);
void fn_800BBCA8(Creature* c);
void fn_800BC56C(Creature* c, void* target);
}
int MemFlagIsSet(void* set, int i);
void CreatureShootCallback(void* owner, void* target);


extern "C" {
void fn_800B2418(float a, Creature* c, int slot);
void fn_800BC5A8(Creature* c, Vec3* at);
}
void CreatureSeekCallback(Creature* c, void* target);

struct Actor;
struct Owner;
int OwnerId(Owner* o);
int PlayerInHost(Actor* player);
int ActorAnimState(int owner, u32 anim);
float OwnerValue(Owner* o, void* arg);
int ActorAim(int* out, const Actor* actor, int arg);
float ActorAimAngleToPos(void* actor, Vec3* pos);
float ActorAngleToPos(void* actor, Vec3* pos);
void ActorAimOffset3D(void* owner, float* pos, float* yaw, float* dist);
Owner* GetPlayer();
float __fabsf(float x);
extern "C" {
void fn_800E1098(Vec3* io, Vec3* in, float scale);
int fn_8020B97C(void* obj);
int fn_80162940(void* set, int i);
void fn_80162610(Creature* c, void* set, int i);
void fn_800C748C(void* self);
int fn_8016325C(void* set);
void fn_800C9ED0(Creature* c);
void fn_800CCA88(Creature* c, int* out);
int fn_800BB218(Creature* a, int b, void* from, void* to, Creature* c, float* t, int* hitA, int* hitB, float f);
void fn_800BAFF8(Creature* c, Vec3* dir, int a, int b, Vec3* to, float f1, float f2);
int fn_800BF2D0(void* pos);
float fn_800E1020(Vec3* v);
int rand(void);
void* memcpy(void* dst, const void* src, u32 n);
int fn_80019F88(Msg41D* m, Creature* c);
int fn_80049940();
void fn_800B4C50(Vec3* pos, int actor, int priority, u32 flags, float value, float radius);
void fn_8028C188(Buffer* b, char* data, int len);
void fn_8028C258(Buffer* b, const char* s);
}
static inline float RandUnit() { return (float)rand() / 32767.0f; }

// Name hash (the same inline as in the other state machine units).
extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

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

// Message 0xC14: reports the outcome of a follow to the player or the followed actor.
struct SveTargetMsg {
    int unk00;
    int anim;
    int owner;
    u32 tag;
};

int CreatureStartWatch(void* p);
int CreatureSeekUpdate(void* p);
int CreatureStartHold(Creature* c);
int CreatureEndGuard(Creature* c);
int CreatureStartShoot(void* p);
int CreatureClearFlags3(Creature* c);
bool CreatureCanChase(void* owner);
int CreatureStartCharge(void* owner);
int CreatureClearFlags2(Creature* c);
bool CreatureShouldLeave(void* owner);
int CreatureStartGuard(Creature* c);
int CreatureStopShoot(Creature* c);
int CreatureStartSeek(void* p);
int CreatureStopHold(Creature* c);
int CreatureHoldUpdate(void* owner);
int CreatureStartApproach(void* cArg);
int CreatureStopChase(Creature* c);
int CreatureShootUpdate(void* owner);
int CreatureStartRetreat(Creature* c);
int CreatureClearFlags(Creature* c);
int CreatureWantsAttack(void* owner);
extern "C" {
int fn_801DDE08(void* p);
int fn_801DDDB0(Creature* c);
int fn_801DDBC0(void* p);
int fn_801DDB74(Creature* c);
int fn_801DDACC(Creature* c);
int fn_801DD61C(void* p);
int fn_801DD528(Creature* c);
int fn_801DD4E4(Creature* c);
int fn_801DD3AC(void* p);
int fn_801DD2B0(Creature* c);
int fn_801DD1B4(Creature* c);
int fn_801DD05C(void* p);
int fn_801DCFFC(Creature* c);
int fn_801DCA38(void* p);
int fn_801DC930(void* p);
int fn_801DC8C4(Creature* c);
int fn_801DC498(Creature* c);
int fn_801DC388(void* p);
int fn_801DC354(Creature* c);
int fn_801DC1C4(void* p);
int fn_801DB8FC(void* p);
int fn_801DB48C(void* p);
}

// The state table (enter, may the state be left, update, name); row order and contents as in retail.
CreatureOps lbl_803ADBF8[16] = {
    { (CreatureFn)fn_801DDE08, fn_801DDDB0, (CreatureFn)fn_801DDBC0, "" },
    { fn_801DDB74, fn_801DDACC, (CreatureFn)fn_801DD61C, "" },
    { fn_801DD528, fn_801DD4E4, (CreatureFn)fn_801DD3AC, "" },
    { fn_801DD2B0, fn_801DD4E4, (CreatureFn)fn_801DD3AC, "" },
    { fn_801DD1B4, fn_801DD4E4, (CreatureFn)fn_801DD3AC, "" },
    { (CreatureFn)fn_801DD05C, fn_801DCFFC, (CreatureFn)fn_801DCA38, "" },
    { (CreatureFn)fn_801DC930, fn_801DC8C4, fn_801DC498, "" },
    { (CreatureFn)fn_801DC388, fn_801DC354, (CreatureFn)fn_801DC1C4, "" },
    { (CreatureFn)CreatureStartWatch, fn_801DC354, (CreatureFn)CreatureSeekUpdate, "" },
    { CreatureStartHold, CreatureEndGuard, (CreatureFn)fn_801DB8FC, "" },
    { (CreatureFn)CreatureStartShoot, CreatureClearFlags3, (CreatureFn)CreatureCanChase, "" },
    { (CreatureFn)CreatureStartCharge, CreatureClearFlags2, (CreatureFn)CreatureShouldLeave, "" },
    { CreatureStartGuard, CreatureStopShoot, (CreatureFn)fn_801DB48C, "" },
    { (CreatureFn)CreatureStartSeek, CreatureStopHold, (CreatureFn)CreatureHoldUpdate, "" },
    { (CreatureFn)CreatureStartApproach, CreatureStopChase, (CreatureFn)CreatureShootUpdate, "" },
    { CreatureStartRetreat, CreatureClearFlags, (CreatureFn)CreatureWantsAttack, "" },
};

// The asset found by AssetFind for the 0x832DF50A query, looked up on first use (two words, like the same variable in
// u_801CA16C).
int lbl_804D3240[2] = { -1, 0 };

// Reads a saved block's tag word and checks it against the hash of the block's name (the same inline as in
// u_801CA16C; retail tests the 0/1 result again after the inlined body).
inline int SaveCheckTag(MsgSave* m, const char* name) {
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

// Message handler of the creature: state and animation queries, hits, save/load of the AI record, keyed commands.
extern "C" int fn_801D9A70(int msg, void* data) {
    Creature* c = *(Creature**)data;
    CreatureAi* ai = c->ai;
    Msg400 q;
    Msg40B r;
    Vec3 pos;
    IVec3 aim;

    switch (msg) {
    case 0x400: {
        Msg400* m = (Msg400*)data;

        m->ownerId = OwnerId((Owner*)c);
        m->state = (c->health > 0.0f) ? 1 : 0;
        m->f10 = 1.0f;
        m->f14 = 1.0f;
        m->flags = 2;
        m->unk1C = 0;
        return 1;
    }
    case 0x40A: {
        Msg40A* m = (Msg40A*)data;
        u32 h;
        Actor* player;

        q.actor = c;
        q.ownerId = OwnerId((Owner*)c);
        m->actor->msgFn(0x400, &q);
        h = StrHash("QUERY", m->anim);
        if (ActorPlayAnim(OwnerId((Owner*)c), h, m->from) != 0) {
            m->result = 0;
            return 1;
        }
        if (HasCondition(&c->flags270, 0xA) || HasCondition(&c->flags270, 9) || HasCondition(&c->flags270, 0xB)) {
            return 0;
        }
        if (fn_80049940()) {
            if (m->anim == 0x7C44EC3D) {
                m->result = 0xA53F7E23;
                return 1;
            }
            return 0;
        }
        if (MemFlagIsSet(&c->flags270, 0xB)) {
            return 1;
        }
        if (m->anim == 0x3CA34BD6 && MemFlagIsSet(&c->flags270, 0x20) == 0) {
            m->result = 0x1379C466;
            return 1;
        }
        if (ActorAnimState(c->id, 0xDC35206A) == 0) {
            return 0;
        }
        player = (Actor*)GetPlayer();
        if (player == 0) {
            return 0;
        }
        if (player->unk26E4 != 0 && (int)((u32)player->unk26E4->id >> 24) == 1) {
            return 0;
        }
        if (player->hosts[PlayerInHost(player)]->kind == 0x04624485 ||
            player->hosts[PlayerInHost(player)]->kind == 0x13C05 ||
            player->hosts[PlayerInHost(player)]->kind == 0xE0AB9B4F ||
            player->hosts[PlayerInHost(player)]->kind == 0xFFF5) {
            return 0;
        }
        if (MemFlagIsSet(&c->flags270, 0x1E)) {
            return 0;
        }
        if (m->anim == 0x7C44EC3D) {
            int slot = fn_800B26B8(c);

            if (slot != 4 && fn_800B22F8(c, slot) <= 1) {
                void* who[1];

                who[0] = 0;
                if (fn_800B261C(c, slot, who) != 0 && who[0] != 0 && ((CreatureTarget*)who[0])->id == m->from) {
                    return 0;
                }
            }
        }
        r.unk4 = 0;
        r.unk0C = -1;
        m->result = 0x272CAC;
        r.unk8 = m->result;
        SendMsg(m->from, 0x40B, &r);
        return 1;
    }
    case 0x409: {
        Msg409* m = (Msg409*)data;

        if (ActorPlayAnim(OwnerId((Owner*)c), m->arg, m->anim) != 0) {
            return 1;
        }
        switch (m->arg) {
        case 0x272CAC:
            if (MemFlagIsSet(&c->flags270, 0x1F) == 0 && lbl_803ADBF8[ai->state].canLeave(c) != 0) {
                FollowSetTargetObj(&c->flags270, m->target);
                if (lbl_803ADBF8[9].enter(c) == 0) {
                    lbl_803ADBF8[ai->state].enter(c);
                }
            } else {
                SveTargetMsg reply;
                int anim;
                int id;

                anim = ActorPlayAnim(c->id, 0xDC35206A, m->anim);
                id = c->id;
                if (m->anim != -1) {
                    reply.anim = anim;
                    reply.owner = id;
                    reply.tag = 0xAF699ED0;
                    SendMsg(m->anim, 0xC14, &reply);
                }
            }
            return 1;
        }
        return 0;
    }
    case 0x407: {
        Msg407* m = (Msg407*)data;

        if (m->type == 0x11A6B && m->unk04 != 0) {
            if (ai->state == 9) {
                return 1;
            }
            pos.x = m->unk04->fixedPos.x;
            pos.y = m->unk04->fixedPos.y;
            pos.z = m->unk04->fixedPos.z;
            fn_800B4C50(&pos, m->unk08, 3, 2, 1001.0f, 8000.0f);
            if (ai->state == 13 && ai->time < 5000.0f) {
                ai->time = 5000.0f;
            }
            ActorPlayAnim(c->id, m->type, m->unk08);
            return 1;
        }
        if (m->type != 0x6CA5F172) {
            fn_800C9FC0(c, m->unk08, 5000.0f);
        }
        if (ai->state == 5 && (ai->flags & 8) == 0) {
            ActorAim((int*)&aim, (Actor*)c, 0);
            // 1 or 2 by the side the event came from.
            ai->pending = (aim.x * (m->at.x - c->fixedPos.x) + aim.y * (m->at.y - c->fixedPos.y) +
                           aim.z * (m->at.z - c->fixedPos.z) < 0) + 1;
            fn_800CCA88(c, &ai->pending);
            ai->t14 = 500.0f * RandUnit() + 300.0f;
        }
        return 0;
    }
    case 0x7102: {
        MsgSave* m = (MsgSave*)data;

        if (ai != 0) {
            u32 tag;

            if (m->size < 0x20) {
                m->ok = 0;
                return 1;
            }
            tag = StrHash("[FSGSVE]");
            memcpy(m->buf, &tag, 4);
            m->used += 4;
            m->size -= 4;
            m->buf += 4;
            memcpy(m->buf, ai, sizeof(CreatureAi));
            m->used += sizeof(CreatureAi);
            m->size -= sizeof(CreatureAi);
            m->buf += sizeof(CreatureAi);
            return 1;
        }
        return 1;
    }
    case 0x7103: {
        MsgSave* m = (MsgSave*)data;

        if (ai != 0) {
            if (m->used < 0x20) {
                m->ok = 0;
                return 1;
            }
            if (!SaveCheckTag(m, "[FSGSVE]")) {
                return 1;
            }
            memcpy(ai, m->buf, sizeof(CreatureAi));
            m->used -= sizeof(CreatureAi);
            m->buf += sizeof(CreatureAi);
            return 1;
        }
        return 1;
    }
    case 0x41D: {
        Msg41D* m = (Msg41D*)data;

        if (fn_80019F88(m, c) != 0) {
            return 1;
        }
        switch (m->cmd) {
        case 0x356C05F2:
            if (m->arg != 0) {
                ai->flags |= 8;
            } else {
                ai->flags &= ~8;
            }
            return 1;
        case 0x50B4D123:
            return ConditionSetBit(&c->flags270, 0x45, m->arg);
        }
        return 0;
    }
    case 0x41E: {
        Msg41E* m = (Msg41E*)data;

        switch (m->cmd) {
        case 0x63F94A69: {
            CreatureTarget* target = (CreatureTarget*)FollowGetTargetObj(&c->flags270);

            if (target != 0) {
                *(int*)&m->result = target->id;
            } else {
                *(int*)&m->result = -1;
            }
            return 1;
        }
        case 0x356C05F2:
            if (ai->flags & 8) {
                *(int*)&m->result = 1;
            } else {
                *(int*)&m->result = 0;
            }
            return 1;
        case (int)0x832DF50A:
            if (lbl_804D3240[0] == -1) {
                lbl_804D3240[0] = AssetFind(0xF1754BF2, 0x21C5E0);
            }
            *(int*)&m->result = lbl_804D3240[0];
            return 1;
        case (int)0xAD8576FA:
            {
                String name(lbl_803ADBF8[ai->state].name);
                String newline("\n");
                const String& text = name + newline;

                fn_8028C188(&m->result, text.mData, text.mLength);
            }
            if (ai->flags & 8) {
                fn_8028C258(&m->result, "Stand Attack\n");
            }
            return 0;
        }
        return 0;
    }
    }
    return 0;
}

// Per-frame update: runs the current state's update, switches state when allowed.
int CreatureUpdate(void* owner) {
    Creature* c;
    CreatureAi* ai;
    int changed;
    if (owner == NULL)
        return 0;
    c = (Creature*)owner;
    ai = c->ai;
    if (HasCondition(&c->flags270, 9) != 0 || HasCondition(&c->flags270, 10) != 0 || HasCondition(&c->flags270, 0xB) != 0) {
        fn_80162658(c, c->sub894);
        return 1;
    }
    if (c->hp > fn_800BEF9C(c->maxHp))
        c->hp = fn_800BEF9C(c->maxHp);
    changed = lbl_803ADBF8[ai->state].update(c);
    if (fn_800BAF40(owner) == -1) {
        c->unk288 = 0;
        c->unk26C = 0;
    }
    ai->time += c->dt;
    fn_80162658(c, c->sub894);
    if (changed != 0 || (ai->flags & 1) != 0) {
        int next;
        ai->flags &= ~1;
        next = fn_801DDEF0(c);
        if (next != ai->state && lbl_803ADBF8[ai->state].canLeave(c) != 0) {
            if (lbl_803ADBF8[next].enter(c) == 0)
                lbl_803ADBF8[ai->state].enter(c);
            ai->time = 0.0f;
            ConditionSetBit(&c->flags270, 0x40, 0);
            ConditionSetBit(&c->flags270, 0x41, 0);
            ConditionSetBit(&c->flags270, 0x43, 0);
            ConditionSetBit(&c->flags270, 0x42, 0);
        }
    }
    return 1;
}

void CreatureFree(Creature* c) {
    c->update104 = NULL;
    VFree(c->ai);
    c->ai = NULL;
}

void CreatureInit(Creature* c) {
    CreatureAi* ai;
    c->update104 = (void*)CreatureUpdate;
    ai = (CreatureAi*)VAlloc(sizeof(CreatureAi));
    if (ai == NULL) {
        c->ai = NULL;
    } else {
        c->ai = ai;
        c->fnFC = (void*)fn_800CE96C;
        c->fn604 = (void*)fn_800CF064;
        c->fn5FC = (void*)fn_800CC984;
        c->fn600 = (void*)fn_800CC984;
        ai = c->ai;
        ai->state = 0;
        ai->pending = 0;
        ai->flags = 0;
        ai->t10 = 0.0f;
        ai->t14 = 0.0f;
        ai->time = 0.0f;
        ai->health18 = c->health;
        ConditionUpdateBit(&c->flags270, 6, 1);
        lbl_803ADBF8[ai->state].enter(c);
        lbl_804D3240[0] = AssetFind(0xF1754BF2, 0x21C5E0);
    }
}

// Decides whether the creature may leave its idle state to attack.
int CreatureWantsAttack(void* owner) {
    Creature* c = (Creature*)owner;
    int slot;
    CreatureAi* ai;
    void* pick[1];
    pick[0] = 0;
    if (c == NULL)
        return 0;
    ai = c->ai;
    if (c->unk220 != 0 && ai->time > 2000.0f)
        return 1;
    slot = fn_800B26B8(c);
    if (slot != 4 && fn_800B1EF4(c, slot) == 0) {
        fn_800B261C(c, slot, pick);
        if (pick[0] != FollowGetTargetObj(&c->flags270) && pick[0] != 0)
            return 1;
        if (fn_800B22F8(c, slot) <= 1)
            return 1;
        if (ai->time > 3000.0f)
            return 1;
    }
    if (slot > 2) {
        RangeResetPending(&c->flags270);
        if (ai->time > 3000.0f)
            return 1;
    }
    return 0;
}

int CreatureClearFlags(Creature* c) {
    if (c == NULL)
        return 0;
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 9, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    return 1;
}

// Starts the retreat state when the target slot has someone to flee from.
int CreatureStartRetreat(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    fn_800B1F20(c, slot);
    FollowSetTargetObj(&c->flags270, who[0]);
    c->unk288 = 0;
    c->hp = 3;
    ai->state = 15;
    ai->t10 = 0.0f;
    ai->time = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 9, 1);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    return 1;
}

bool CreatureShouldLeave(void* owner) {
    Creature* c = (Creature*)owner;
    int slot;
    CreatureAi* ai;
    void* who[1];
    if (c == NULL)
        return false;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        if (who[0] != FollowGetTargetObj(&c->flags270))
            return true;
        if (fn_800B22F8(c, slot) <= 2)
            return true;
    }
    if (ai->time > 3000.0f)
        return true;
    return false;
}

int CreatureClearFlags2(Creature* c) {
    if (c == NULL)
        return 0;
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 9, 0);
    return 1;
}

// Sends a command with an int argument. Inline: retail loads the id before it builds the message.
static inline void CreatureCommand(int id, u32 hash, int value) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.c = 0;
    SendMsg(id, 0x41D, &q);
}

// Starts the charge attack against the nearest target in range.
int CreatureStartCharge(void* owner) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (owner == NULL)
        return 0;
    c = (Creature*)owner;
    ai = c->ai;
    slot = fn_800B26B8(owner);
    if (slot == 4)
        return 0;
    fn_800B261C(owner, slot, who);
    if (who[0] == NULL)
        return 0;
    fn_800B1F20(owner, slot);
    if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0xB1C7633C, ((CreatureTarget*)who[0])->id) != 0)
        return 0;
    fn_800B1AB8(-1.0f, owner, slot, 3);
    FollowSetTargetObj(&c->flags270, who[0]);
    c->unk288 = 0;
    c->hp = 3;
    ai->state = 11;
    ai->t10 = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 9, 1);
    CreatureCommand(*(int*)((u8*)c + 0x38), 0xF9D0235B, 1);
    OwnerSlotAdd(c, slot, (u32)CreatureChargeCallback, (u32)who[0], 0x28);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

bool CreatureCanChase(void* owner) {
    Creature* c = (Creature*)owner;
    int slot;
    CreatureAi* ai;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        if (who[0] != FollowGetTargetObj(&c->flags270))
            return 1;
        if (fn_800B22F8(c, slot) <= 2)
            return 1;
    } else {
        return 1;
    }
    if (ai->time > 3000.0f)
        return true;
    return false;
}

int CreatureClearFlags3(Creature* c) {
    if (c == NULL)
        return 0;
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 9, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    return 1;
}

// Starts the ranged attack state.
int CreatureStartShoot(void* p) {
    Creature* c = (Creature*)p;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    if (FollowLineCheck((Actor*)c, (Actor*)who[0]) == 0)
        return 0;
    fn_800B1F20(c, slot);
    if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0x7C794AB6, *(int*)((u8*)who[0] + 0x38)) != 0)
        return 0;
    fn_800B1AB8(-1.0f, c, slot, 3);
    FollowSetTargetObj(&c->flags270, who[0]);
    c->unk288 = 0;
    c->hp = 3;
    ai->state = 10;
    ai->t10 = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    ConditionUpdateBit(&c->flags270, 9, 1);
    OwnerSlotAdd(c, slot, (u32)CreatureShootCallback, (u32)who[0], 0x3C);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Per-frame shooting update; returns nonzero when the state should end.
int CreatureShootUpdate(void* owner) {
    Creature* c = (Creature*)owner;
    int slot;
    CreatureAi* ai;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        FollowGetTargetObj(&c->flags270);
        fn_800B261C(c, slot, who);
        if (who[0] != 0 && who[0] != FollowGetTargetObj(&c->flags270))
            return 1;
        if (fn_800B22F8(c, slot) <= 2 && (fn_800B1ED4(c, slot) & 8) == 0)
            return 1;
    }
    who[0] = FollowGetTargetObj(&c->flags270);
    if (who[0] == 0)
        return 1;
    fn_800B1F20(c, slot);
    {
        float d = OwnerValue((Owner*)c, who[0]);
        if (d < 600.0f || (ai->flags & 4) != 0) {
            if (c->unk288 != 0) {
                fn_800BBCA8(c);
                c->unk288 = 0;
            } else if ((ai->flags & 4) == 0) {
                ConditionUpdateBit(&c->flags270, 4, 0);
                if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0xFA658DD0, *(int*)((u8*)who[0] + 0x38)) != 0)
                    return 1;
                ConditionUpdateBit(&c->flags270, 0x14, 1);
                ai->flags |= 4;
            } else if (MemFlagIsSet(&c->flags270, 0x14) == 0) {
                return 1;
            }
        } else if (fn_800BAF40(c) == -1) {
            c->unk288 = 0;
        } else {
            c->unk288 = 2;
        }
    }
    return 0;
}

int CreatureStopChase(Creature* c) {
    if (c == NULL)
        return 0;
    CreatureAi* ai = c->ai;
    fn_800BBCA8(c);
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    c->unk288 = 0;
    ai->flags &= ~4;
    return 1;
}

int CreatureStartApproach(void* cArg) {
    Creature* c;
    CreatureAi* ai;
    void* target;
    if (cArg == NULL)
        return 0;
    c = (Creature*)cArg;
    ai = c->ai;
    target = FollowGetTargetObj(&c->flags270);
    if (target == 0)
        return 0;
    c->unk288 = 0;
    ai->state = 14;
    ai->flags &= ~4;
    ConditionUpdateBit(&c->flags270, 4, 1);
    fn_800BC56C(c, target);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Shooting-follow update: ends when the target is lost or unusable; otherwise aims and fires once close and
// facing it, or moves towards a point ahead of the target.
extern "C" int fn_801DB48C(void* p) {
    Creature* c = (Creature*)p;
    CreatureAi* ai;
    int slot;
    void* who[1];
    Msg400 q;

    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        FollowGetTargetObj(&c->flags270);
        fn_800B261C(c, slot, who);
        if (who[0] != 0 && who[0] != FollowGetTargetObj(&c->flags270))
            return 1;
        if (fn_800B22F8(c, slot) <= 2)
            return 1;
        if ((fn_800B1ED4(c, slot) & 8) != 0)
            return 1;
    }
    who[0] = FollowGetTargetObj(&c->flags270);
    if (who[0] == 0 || SendMsg(((CreatureTarget*)who[0])->id, 0x400, &q) == 0 || (q.flags & 2) == 0)
        return 1;
    if ((OwnerValue((Owner*)c, who[0]) < 1500.0f && __fabsf(ActorAimAngleToPos(who[0], &c->pos)) < 10.0f) ||
        (ai->flags & 4) != 0) {
        if (c->unk288 != 0) {
            fn_800BBCA8(c);
            c->unk288 = 0;
        } else if ((ai->flags & 4) == 0) {
            ConditionUpdateBit(&c->flags270, 4, 0);
            if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0x1CE948A2, ((CreatureTarget*)who[0])->id) != 0)
                return 1;
            ConditionUpdateBit(&c->flags270, 0x12, 1);
            ai->flags |= 4;
        } else if (MemFlagIsSet(&c->flags270, 0x12) == 0) {
            return 1;
        }
    } else {
        int aim[3];
        Vec3 to;
        Vec3 d;

        to.x = ((CreatureTarget*)who[0])->fixedPos.x;
        to.y = ((CreatureTarget*)who[0])->fixedPos.y;
        to.z = ((CreatureTarget*)who[0])->fixedPos.z;
        ActorAim(aim, (Actor*)who[0], 1);
        aim[2] = 0;
        d.x = aim[0];
        d.y = aim[1];
        d.z = aim[2];
        fn_800E1098(&d, &d, 1350.0f);
        to.x += d.x;
        to.y += d.y;
        to.z += d.z;
        fn_800BC5A8(c, &to);
        if (fn_800BAF40(c) == -1)
            c->unk288 = 0;
        else
            c->unk288 = 2;
    }
    return 0;
}

int CreatureStopShoot(Creature* c) {
    if (c == NULL)
        return 0;
    CreatureAi* ai = c->ai;
    fn_800BBCA8(c);
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    c->unk288 = 0;
    ai->flags &= ~4;
    return 1;
}

int CreatureStartGuard(Creature* c) {
    CreatureAi* ai;
    void* target;
    if (c == NULL)
        return 0;
    ai = c->ai;
    target = FollowGetTargetObj(&c->flags270);
    if (target == 0)
        return 0;
    c->unk288 = 0;
    ai->state = 12;
    ai->flags &= ~4;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 3, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Guard update: once facing the followed character (or after 5 s) it plays the follow-up animation and tells
// the target; without a character target it tells the player.
extern "C" int fn_801DB8FC(void* p) {
    Creature* c;
    CreatureAi* ai;
    CreatureTarget* target;
    Vec3 pos;

    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    target = (CreatureTarget*)FollowGetTargetObj(&c->flags270);
    if (target == NULL || (int)((u32)target->id >> 24) != 2) {
        if ((ai->flags & 0x20) == 0) {
            SveTargetMsg msg;
            int ownId = *(int*)((u8*)c + 0x38);
            Creature* player = (Creature*)GetPlayer();

            if (*(int*)((u8*)player + 0x38) != -1) {
                msg.owner = ownId;
                msg.tag = 0xAF699ED0;
                msg.anim = 0;
                SendMsg(*(int*)((u8*)player + 0x38), 0xC14, &msg);
            }
            ai->flags |= 0x20;
        }
        return 1;
    }
    if ((ai->flags & 0x20) == 0 && HasCondition(&c->flags270, 0xD) == 0 && HasCondition(&c->flags270, 0xC) == 0) {
        pos.x = target->fixedPos.x;
        pos.y = target->fixedPos.y;
        pos.z = target->fixedPos.z;
        if (__fabsf(ActorAngleToPos(c, &pos)) < 8.0f || ai->time > 5000.0f) {
            SveTargetMsg msg;
            int anim;
            int id;

            ai->flags |= 0x20;
            anim = ActorPlayAnim(*(int*)((u8*)c + 0x38), 0xDC35206A, target->id);
            id = *(int*)((u8*)c + 0x38);
            if (target->id != -1) {
                msg.anim = anim;
                msg.owner = id;
                msg.tag = 0xAF699ED0;
                SendMsg(target->id, 0xC14, &msg);
            }
            if (HasCondition(&c->flags270, 0xD) == 0)
                ConditionSetBit(&c->flags270, 0x12, 1);
            ai->time = 0.0f;
        }
    }
    return fn_8020B97C(target) == 0 ? 1 : 0;
}

int CreatureEndGuard(Creature* c) {
    if (c == NULL)
        return 0;
    {
        u32 f = c->ai->flags;
        if ((f & 0x20) == 0)
            return 0;
        c->ai->flags = f & ~0x20;
        RangeResetPending(&c->flags270);
        ConditionUpdateBit(&c->flags270, 4, 0);
        ConditionUpdateBit(&c->flags270, 0x16, 0);
        return 1;
    }
}

int CreatureStartHold(Creature* c) {
    CreatureAi* ai;
    if (c == NULL)
        return 0;
    ai = c->ai;
    if (FollowGetTargetObj(&c->flags270) == 0)
        return 0;
    c->unk288 = 0;
    ai->state = 9;
    ai->flags &= ~0x20;
    ai->time = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    ConditionUpdateBit(&c->flags270, 3, 0);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

int CreatureHoldUpdate(void* owner) {
    Creature* c = (Creature*)owner;
    int slot;
    CreatureAi* ai;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        if (who[0] != FollowGetTargetObj(&c->flags270) || fn_800B22F8(c, slot) <= 2 ||
            (fn_800B1ED4(c, slot) & 0x10) != 0 || (ai->flags & 0x10) != 0)
            return 1;
        if (ai->time > 8000.0f) {
            fn_800B1AB8(-1.0f, c, slot, 1);
            return 1;
        }
    } else {
        return 1;
    }
    return 0;
}

int CreatureStopHold(Creature* c) {
    if (c == NULL)
        return 0;
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 3, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    RangeResetPending(&c->flags270);
    return 1;
}

int CreatureStartSeek(void* p) {
    Creature* c = (Creature*)p;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0x88A615F1, *(int*)((u8*)who[0] + 0x38)) != 0) {
        ai->flags |= 0x10;
        return 0;
    }
    c->unk288 = 0;
    c->hp = 3;
    ai->state = 13;
    ai->t10 = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 3, 1);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    FollowSetTargetObj(&c->flags270, who[0]);
    OwnerSlotAdd(c, slot, (u32)CreatureSeekCallback, (u32)who[0], 0x50);
    fn_800B1AB8(-1.0f, c, slot, 3);
    TalkPlay((void*)*(int*)((u8*)c + 0x38), 4);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

int CreatureSeekUpdate(void* p) {
    Creature* c = (Creature*)p;
    int slot;
    CreatureAi* ai;
    void* target;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    target = FollowGetTargetObj(&c->flags270);
    slot = fn_800B26B8(c);
    if (target == 0) {
        RangeResetPending(&c->flags270);
        ConditionUpdateBit(&c->flags270, 4, 0);
        return 1;
    }
    if (slot <= 1) {
        fn_800B22F8(c, slot);
        if (fn_800B1EF4(c, slot) == 0) {
            fn_800B261C(c, slot, who);
            if (who[0] != 0 && who[0] != target) {
                fn_800B1F20(c, slot);
                fn_800B2418(5000.0f, c, slot);
                fn_800B1AB8(-1.0f, c, slot, 1);
            }
        }
    } else if (fn_800B1EF4(c, slot) == 0) {
        return 1;
    }
    if (FollowLineCheckActorDist(c, target, 1.0f) != 0)
        return 1;
    if (fn_800BAF40(c) == -1) {
        fn_800BC56C(c, target);
        c->unk288 = 3;
        ai->time = 0.0f;
    } else if (ai->time > 5000.0f) {
        fn_800BC56C(c, target);
        c->unk288 = 3;
        ai->time = 0.0f;
    }
    return 0;
}

int CreatureStartWatch(void* p) {
    Creature* c;
    int slot;
    void* who[1];
    if (p == NULL)
        return 0;
    c = (Creature*)p;
    c->ai->state = 8;
    ConditionUpdateBit(&c->flags270, 3, 1);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B1F20(p, slot);
    fn_800B1AB8(-1.0f, c, slot, 1);
    fn_800B261C(c, slot, who);
    if (who[0] != 0) {
        FollowSetTargetObj(&c->flags270, who[0]);
        fn_800BC56C(c, who[0]);
        c->unk288 = 3;
    } else {
        RangeResetPending(&c->flags270);
        fn_800BBCA8(c);
        c->unk288 = 0;
    }
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Follow update: keeps the weapon slot on the followed actor until it is in line and reach.
extern "C" int fn_801DC1C4(void* p) {
    Creature* c = (Creature*)p;
    int slot;
    CreatureAi* ai;
    void* target;
    void* who[1];

    if (c == NULL)
        return 0;
    ai = c->ai;
    target = FollowGetTargetObj(&c->flags270);
    slot = fn_800B26B8(c);
    if (target == 0) {
        RangeResetPending(&c->flags270);
        ConditionUpdateBit(&c->flags270, 4, 0);
        return 1;
    }
    if (slot <= 1) {
        fn_800B22F8(c, slot);
        if (fn_800B1EF4(c, slot) == 0) {
            fn_800B261C(c, slot, who);
            if (who[0] != 0 && who[0] != target) {
                fn_800B1F20(c, slot);
                fn_800B2418(5000.0f, c, slot);
                fn_800B1AB8(-1.0f, c, slot, 1);
            }
        }
    }
    if (FollowLineCheckActorDist(c, target, 1.0f) != 0)
        return 1;
    if (fn_800BAF40(c) == -1) {
        fn_800BC56C(c, target);
        c->unk288 = 1;
        ai->time = 0.0f;
    } else if (ai->time > 5000.0f) {
        fn_800BC56C(c, target);
        c->unk288 = 1;
        ai->time = 0.0f;
    }
    return 0;
}

extern "C" int fn_801DC354(Creature* c) {
    if (c == NULL)
        return 0;
    fn_800BBCA8(c);
    return 1;
}

extern "C" int fn_801DC388(void* p) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    ai->state = 7;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 3, 1);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B1F20(p, slot);
    fn_800B1AB8(-1.0f, c, slot, 1);
    fn_800B261C(c, slot, who);
    if (who[0] != 0) {
        FollowSetTargetObj(&c->flags270, who[0]);
        fn_800BC56C(c, who[0]);
        c->unk288 = 1;
    } else {
        RangeResetPending(&c->flags270);
        fn_800BBCA8(c);
        c->unk288 = 0;
    }
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Attack update: keeps the target of the best weapon slot, picks the weapon by range, and reports the lost
// target with the "onLostTarget" animation.
extern "C" int fn_801DC498(Creature* c) {
    int slot;
    void* who[1];
    Msg400 q;

    if (c == NULL)
        return 0;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        if (fn_800B1EF4(c, slot) == 0) {
            fn_800B261C(c, slot, who);
            fn_800B22F8(c, slot);
            if (who[0] == 0 || fn_800B22F8(c, slot) > 1) {
                ConditionUpdateBit(&c->flags270, 0x15, 0);
                RangeResetPending(&c->flags270);
            } else {
                fn_800B2418(5000.0f, c, slot);
                fn_800B1F20(c, slot);
                fn_800B1AB8(-1.0f, c, slot, 1);
            }
        } else if (fn_800B2454(c, slot) == 0) {
            fn_800B2418(5000.0f, c, slot);
        }
        fn_800B261C(c, slot, who);
        if (who[0] != FollowGetTargetObj(&c->flags270)) {
            ConditionUpdateBit(&c->flags270, 0x15, 0);
            FollowSetTargetObj(&c->flags270, who[0]);
            ConditionUpdateBit(&c->flags270, 0x15, 1);
        }
    } else {
        ConditionUpdateBit(&c->flags270, 0x15, 0);
        RangeResetPending(&c->flags270);
        if (c->unk220 != 0)
            return 1;
    }
    who[0] = FollowGetTargetObj(&c->flags270);
    if (who[0] == 0 || SendMsg(((CreatureTarget*)who[0])->id, 0x400, &q) == 0 || q.state == 0 ||
        (q.flags & 2) == 0) {
        ConditionUpdateBit(&c->flags270, 0x15, 0);
        RangeResetPending(&c->flags270);
        ActorPlayAnim(*(int*)((u8*)c + 0x38), StrHash("onLostTarget"), *(int*)((u8*)c + 0x38));
    } else if (FollowLineCheckActorDist(c, FollowGetTargetObj(&c->flags270), 0.8f) != 0) {
        ConditionUpdateBit(&c->flags270, 0, 1);
        ConditionUpdateBit(&c->flags270, 3, 1);
        ConditionUpdateBit(&c->flags270, 4, 1);
        if (fn_80162940(c->sub894, 2) != 0 && fn_80162940(c->sub894, 8) != 0 && c->unk5B8 > RandUnit()) {
            fn_80162610(c, c->sub894, 2);
        } else if (fn_80162940(c->sub894, 1) != 0 && fn_80162940(c->sub894, 4) != 0) {
            fn_80162610(c, c->sub894, 1);
        }
    } else {
        fn_80162610(c, c->sub894, 0);
        ConditionUpdateBit(&c->flags270, 0, 0);
    }
    if (c->unk220 == 2) {
        c->fn10C = (void*)fn_800C748C;
        if (FollowGetTargetObj(&c->flags270) != (void*)c->unk22C || c->unk288 != c->unk21C) {
            if (c->unk21C != 0) {
                c->unk288 = c->unk21C;
                fn_800BC56C(c, (void*)c->unk22C);
            }
        }
        if (fn_800BAF40(c) == -1 && c->unk21C != 0)
            c->unk288 = 0;
    } else if (c->unk220 == 0) {
        return 1;
    }
    return 0;
}

extern "C" int fn_801DC8C4(Creature* c) {
    if (c == NULL)
        return 0;
    c->fn10C = (void*)FollowOffsetUpdate;
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    ConditionUpdateBit(&c->flags270, 0x15, 0);
    RangeResetPending(&c->flags270);
    return 1;
}

extern "C" int fn_801DC930(void* p) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    ai->state = 6;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    if (c->unk220 == 4)
        c->unk220 = 0;
    if (fn_800B1EF4(c, slot) == 0) {
        fn_800B1F20(p, slot);
        fn_800B1AB8(-1.0f, c, slot, 1);
        fn_800C9FC0(c, ((CreatureTarget*)who[0])->id, 10000.0f);
    }
    return 1;
}

// Combat update: keeps the target of the best weapon slot and picks the weapon by range, then moves, backs off
// or turns on the target depending on what the weapon state allows.
extern "C" int fn_801DCA38(void* p) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    void* who[1];

    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    if (MemFlagIsSet(&c->flags270, 0x15) != 0 && c->unk220 != 0)
        return 1;
    if ((ai->flags & 2) == 0) {
        slot = fn_800B26B8(c);
        if (slot != 4) {
            if (fn_800B1EF4(c, slot) == 0) {
                fn_800B261C(c, slot, who);
                fn_800B22F8(c, slot);
                if (who[0] == 0 || fn_800B22F8(c, slot) > 1) {
                    RangeResetPending(&c->flags270);
                    return 1;
                }
                fn_800B2418(5000.0f, c, slot);
                fn_800B1F20(p, slot);
                fn_800B1AB8(-1.0f, c, slot, 1);
            } else {
                if (fn_800B2454(c, slot) != 0)
                    return 1;
                fn_800B2418(5000.0f, c, slot);
            }
        } else {
            RangeResetPending(&c->flags270);
            return 1;
        }
        fn_800B261C(c, slot, who);
        if (who[0] != FollowGetTargetObj(&c->flags270))
            FollowSetTargetObj(&c->flags270, who[0]);
    }
    who[0] = FollowGetTargetObj(&c->flags270);
    if (who[0] == 0) {
        ai->flags &= ~2;
        RangeResetPending(&c->flags270);
        return 1;
    }
    fn_800C9ED0(c);
    if (FollowLineCheckActorDist(c, who[0], 0.8f) == 0 && fn_8016325C(c->sub894) != 6 &&
        fn_8016325C(c->sub894) != 7) {
        fn_80162610(c, c->sub894, 0);
        ConditionUpdateBit(&c->flags270, 0, 0);
        return 1;
    }
    if (fn_80162940(c->sub894, 2) != 0 && fn_80162940(c->sub894, 8) != 0 && c->unk5B8 > RandUnit()) {
        fn_80162610(c, c->sub894, 2);
    } else if (fn_80162940(c->sub894, 1) != 0 && fn_80162940(c->sub894, 4) != 0) {
        fn_80162610(c, c->sub894, 1);
    }
    if ((ai->flags & 8) == 0) {
        if (fn_80162940(c->sub894, 0x800) != 0) {
            ConditionUpdateBit(&c->flags270, 0x1D, 1);
            fn_800BC56C(c, who[0]);
            c->unk288 = 3;
        } else if (fn_80162940(c->sub894, 0x400) != 0) {
            Vec3 to;
            Vec3 dir;
            int hitA;
            int hitB;
            float t;

            dir.x = ((CreatureTarget*)who[0])->fixedPos.x;
            dir.y = ((CreatureTarget*)who[0])->fixedPos.y;
            dir.z = ((CreatureTarget*)who[0])->fixedPos.z;
            dir.x = c->pos.x - dir.x;
            dir.y = c->pos.y - dir.y;
            dir.z = c->pos.z - dir.z;
            fn_800E1098(&dir, &dir, 2000.0f);
            to.x = dir.x + c->pos.x;
            to.y = dir.y + c->pos.y;
            to.z = dir.z + c->pos.z;
            if (fn_800BB218(c, c->maxHp, &c->pos, &to, c, &t, &hitA, &hitB, c->unk900) != 0) {
                float len = fn_800E1020(&dir);
                len *= 1.0f - t;
                fn_800BAFF8(c, &dir, hitA, hitB, &to, t, len);
            }
            if (fn_800BF2D0(&to) == fn_800BF2D0(&c->pos)) {
                ConditionUpdateBit(&c->flags270, 0x1D, 1);
                fn_800BC5A8(c, &to);
                c->unk288 = 3;
            }
        } else if (fn_800BAF40(c) != -1) {
            float range = OwnerValue((Owner*)c, who[0]);
            if (MemFlagIsSet(&c->flags270, 0x1D) != 0 && range > c->minRange && range < c->maxRange) {
                ConditionUpdateBit(&c->flags270, 0x1D, 0);
                fn_800BBCA8(c);
            }
        } else if (__fabsf(ActorAimAngleToPos(who[0], &c->pos)) < 4.0f) {
            ai->t14 -= c->dt;
            if (ai->t14 < 0.0f) {
                ai->pending = 0;
                fn_800CCA88(c, &ai->pending);
                ai->t14 = 500.0f * RandUnit() + 300.0f;
            }
        }
    }
    return 0;
}

extern "C" int fn_801DCFFC(Creature* c) {
    if (c == NULL)
        return 0;
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 0x17, 0);
    return 1;
}

// Enters state 5: picks the first turn delay and takes up the current weapon slot's target.
extern "C" int fn_801DD05C(void* p) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    void* who[1];

    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    c->unk288 = 3;
    ai->state = 5;
    ai->t10 = 0.0f;
    ai->pending = 0;
    ai->t14 = 500.0f * RandUnit() + 300.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 3, 1);
    slot = fn_800B26B8(p);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    if (c->unk220 == 4)
        c->unk220 = 0;
    if (fn_800B1EF4(c, slot) == 0) {
        fn_800B1F20(c, slot);
        fn_800B1AB8(-1.0f, c, slot, 1);
        fn_800C9FC0(c, ((CreatureTarget*)who[0])->id, 10000.0f);
    }
    return 1;
}

extern "C" int fn_801DD1B4(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    c->unk288 = 3;
    ai->state = 4;
    ConditionUpdateBit(&c->flags270, 3, 1);
    RangeResetPending(&c->flags270);
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        if (who[0] == 0)
            return 0;
        fn_800B1F20(c, slot);
        fn_800B1AB8(-1.0f, c, slot, 1);
        FollowSetTargetObj(&c->flags270, who[0]);
        fn_800BC56C(c, who[0]);
    } else {
        return 0;
    }
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

extern "C" int fn_801DD2B0(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    c->unk288 = 1;
    ai->state = 3;
    ConditionUpdateBit(&c->flags270, 3, 1);
    RangeResetPending(&c->flags270);
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        if (who[0] == 0)
            return 0;
        fn_800B1F20(c, slot);
        fn_800B1AB8(-1.0f, c, slot, 3);
        FollowSetTargetObj(&c->flags270, who[0]);
        fn_800BC56C(c, who[0]);
    } else {
        return 0;
    }
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

extern "C" int fn_801DD3AC(void* p) {
    Creature* c = (Creature*)p;
    int slot;
    void* target;
    if (c == NULL)
        return 0;
    slot = fn_800B26B8(c);
    fn_800B22F8(c, slot);
    if (slot != 4) {
        if ((fn_800B1EF4(c, slot) == 0 || fn_800B2454(c, slot) == 0) && fn_800B1EF4(c, slot) == 0) {
            RangeResetPending(&c->flags270);
            return 1;
        }
    } else {
        c->hp = 4;
        return 1;
    }
    if (fn_800BAF40(c) == -1) {
        c->unk288 = 0;
    } else if ((target = FollowGetTargetObj(&c->flags270)) != 0 && FollowLineCheckActorDist(c, target, 1.0f) == 0) {
        fn_800B2418(10000.0f, c, slot);
    } else {
        c->hp = 4;
        fn_800B2418(1.0f, c, slot);
        RangeResetPending(&c->flags270);
        return 1;
    }
    return 0;
}

extern "C" int fn_801DD4E4(Creature* c) {
    if (c == NULL)
        return 0;
    fn_800BBCA8(c);
    RangeResetPending(&c->flags270);
    return 1;
}

extern "C" int fn_801DD528(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    c->unk288 = 2;
    ai->state = 2;
    ConditionUpdateBit(&c->flags270, 3, 1);
    RangeResetPending(&c->flags270);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B261C(c, slot, who);
    if (who[0] == 0)
        return 0;
    if (c->unk220 == 4)
        c->unk220 = 0;
    fn_800B1F20(c, slot);
    fn_800B1AB8(-1.0f, c, slot, 3);
    FollowSetTargetObj(&c->flags270, who[0]);
    fn_800BC56C(c, who[0]);
    return 1;
}

// Path update: while no weapon is selected it follows the path target; with one it attacks the target.
extern "C" int fn_801DD61C(void* p) {
    Creature* c;
    CreatureAi* ai;
    int slot;
    int slotFlags;
    void* who[1];
    Msg400 q;

    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    if (MemFlagIsSet(&c->flags270, 0x15) == 0) {
        slot = fn_800B26B8(c);
        if (slot != 4) {
            fn_800B261C(c, slot, who);
            if (fn_800B1EF4(c, slot) == 0) {
                slotFlags = fn_800B1ED4(c, slot);
                if (fn_800B22F8(c, slot) <= 2)
                    return 1;
                if ((slotFlags & 0x10) == 0 && (slotFlags & 0x40) == 0 && (slotFlags & 0x20) == 0 &&
                    (ai->flags & 0x10) == 0 && __fabsf(ActorAimAngleToPos(who[0], &c->pos)) < 20.0f &&
                    OwnerValue((Owner*)c, who[0]) < 5000.0f) {
                    fn_800B1AB8(-1.0f, c, slot, 3);
                    return 1;
                }
                fn_800B1F20(p, slot);
            }
        }
        if (c->unk220 == 0 && MemFlagIsSet(&c->flags270, 5) == 0)
            return 1;
        if (c->unk220 == 2) {
            c->fn10C = (void*)fn_800C748C;
            if (FollowGetTargetObj(&c->flags270) != (void*)c->unk22C || c->unk288 != c->unk21C) {
                FollowSetTargetObj(&c->flags270, (void*)c->unk22C);
                if (c->unk21C != 0) {
                    c->unk288 = c->unk21C;
                    fn_800BC56C(c, (void*)c->unk22C);
                }
            }
            if (fn_800BAF40(c) == -1 && c->unk21C != 0) {
                FollowSetTargetObj(&c->flags270, 0);
                c->unk288 = 0;
            }
        }
    } else {
        CreatureTarget* target = (CreatureTarget*)FollowGetTargetObj(&c->flags270);
        if (target == 0 || SendMsg(target->id, 0x400, &q) == 0 || q.state == 0 ||
            (q.flags & 2) == 0) {
            ConditionUpdateBit(&c->flags270, 0x15, 0);
            RangeResetPending(&c->flags270);
            ActorPlayAnim(*(int*)((u8*)c + 0x38), StrHash("onLostTarget"), *(int*)((u8*)c + 0x38));
        } else if (FollowLineCheckActorDist(c, FollowGetTargetObj(&c->flags270), 0.8f) != 0) {
            ConditionUpdateBit(&c->flags270, 0, 1);
            ConditionUpdateBit(&c->flags270, 3, 1);
            ConditionUpdateBit(&c->flags270, 4, 1);
            if (fn_80162940(c->sub894, 2) != 0 && fn_80162940(c->sub894, 8) != 0 && c->unk5B8 > RandUnit()) {
                fn_80162610(c, c->sub894, 2);
            } else if (fn_80162940(c->sub894, 1) != 0 && fn_80162940(c->sub894, 4) != 0) {
                fn_80162610(c, c->sub894, 1);
            }
        } else {
            fn_80162610(c, c->sub894, 0);
            ConditionUpdateBit(&c->flags270, 0, 0);
        }
        if (c->unk220 == 2) {
            c->fn10C = (void*)fn_800C748C;
            if (FollowGetTargetObj(&c->flags270) != (void*)c->unk22C || c->unk288 != c->unk21C) {
                if (c->unk21C != 0) {
                    c->unk288 = c->unk21C;
                    fn_800BC56C(c, (void*)c->unk22C);
                }
            }
            if (fn_800BAF40(c) == -1 && c->unk21C != 0)
                c->unk288 = 0;
        } else if (c->unk220 == 0 && MemFlagIsSet(&c->flags270, 5) == 0) {
            return 1;
        }
    }
    return 0;
}

extern "C" int fn_801DDACC(Creature* c) {
    if (c == NULL)
        return 0;
    c->fn10C = (void*)FollowOffsetUpdate;
    if (c->unk220 == 4 && (fn_8008DCDC(c->unkD4, 0, 0, 0) & 0x10))
        c->unk220 = 0;
    if (HasCondition(&c->flags270, 0xD) != 0)
        ConditionSetBit(&c->flags270, 0xD, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    return 1;
}

extern "C" int fn_801DDB74(Creature* c) {
    if (c == NULL)
        return 0;
    c->ai->state = 1;
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    return 1;
}

// Idle watch update: turns the follow on and off from the angle and distance to the weapon slot's target.
extern "C" int fn_801DDBC0(void* p) {
    Creature* c = (Creature*)p;
    int slot;
    Vec3 pos;
    void* who[1];
    float yaw;
    float dist;

    if (c == NULL)
        return 0;
    if (c->unk220 != 0)
        return 1;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        if (fn_800B1EF4(c, slot) == 0)
            return 1;
        yaw = 3.4028235e38f;
        dist = 3.4028235e38f;
        fn_800B261C(c, slot, who);
        if (who[0] != 0 && (fn_800B1ED4(c, slot) & 0x40) == 0) {
            pos.x = ((CreatureTarget*)who[0])->fixedPos.x;
            pos.y = ((CreatureTarget*)who[0])->fixedPos.y;
            pos.z = ((CreatureTarget*)who[0])->fixedPos.z;
            ActorAimOffset3D(c, &pos.x, &yaw, &dist);
            yaw = __fabsf(yaw);
        }
        if (dist < 3000.0f) {
            FollowSetTargetObj(&c->flags270, who[0]);
            if (MemFlagIsSet(&c->flags270, 4) != 0) {
                if (yaw < 10.0f)
                    ConditionUpdateBit(&c->flags270, 4, 0);
            } else if (yaw > 50.0f) {
                ConditionUpdateBit(&c->flags270, 4, 1);
            }
        } else {
            ConditionUpdateBit(&c->flags270, 4, 0);
            RangeResetPending(&c->flags270);
        }
    } else {
        ConditionUpdateBit(&c->flags270, 4, 0);
        RangeResetPending(&c->flags270);
    }
    fn_800BBCA8(c);
    return 0;
}

extern "C" int fn_801DDDB0(Creature* c) {
    if (c == NULL)
        return 0;
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 0);
    return 1;
}

extern "C" int fn_801DDE08(void* p) {
    Creature* c;
    CreatureAi* ai;
    Msg400 q;
    void* target;
    int slot;

    if (p == NULL)
        return 0;
    c = (Creature*)p;
    ai = c->ai;
    c->unk288 = 0;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        fn_800B261C(c, slot, &target);
        if (target != 0 && SendMsg(((CreatureTarget*)target)->id, 0x400, &q) && (q.flags & 2)) {
            FollowSetTargetObj(&c->flags270, target);
        } else {
            RangeResetPending(&c->flags270);
        }
    } else {
        RangeResetPending(&c->flags270);
    }
    ConditionUpdateBit(&c->flags270, 3, 0);
    ConditionUpdateBit(&c->flags270, 0x16, 1);
    ai->state = 0;
    return 1;
}

// Picks the next state from the weapon slot, its target and the creature's conditions.
extern "C" int fn_801DDEF0(void* p) {
    Creature* c = (Creature*)p;
    int slot;
    int slotFlags;
    CreatureAi* ai;
    int lowest;
    int state;
    void* who[1];

    who[0] = 0;
    if (c == NULL)
        return 0;
    ai = c->ai;
    state = ai->state;
    slot = fn_800B26B8(c);
    if (slot != 4) {
        lowest = fn_800B22F8(c, slot);
        fn_800B1ED4(c, slot);
    }
    if (MemFlagIsSet(&c->flags270, 5) != 0 && (slot == 4 || c->unk220 != 0))
        return 1;
    if (lowest <= 1 && (MemFlagIsSet(&c->flags270, 0x21) != 0 || (ai->flags & 0x40) != 0))
        return 6;
    if (MemFlagIsSet(&c->flags270, 0x15) != 0 && c->unk220 != 0)
        return 1;
    if (slot != 4) {
        fn_800B261C(c, slot, who);
        slotFlags = fn_800B1ED4(c, slot);
        if (who[0] == 0)
            return 0;
        if ((slotFlags & 8) != 0 && fn_800B1EF4(c, slot) == 0) {
            if (ai->state == 0xE)
                return 0xE;
            return 0xB;
        }
        if (lowest <= 1) {
            if ((ai->flags & 8) != 0)
                return 5;
            if (slot == 3 && FollowLineCheckActorDist(c, who[0], 1.0f) == 0) {
                c->hp = 2;
                return 4;
            }
            if (FollowLineCheckActorDist(c, who[0], 1.0f) == 0 || fn_800B2454(c, slot) != 0 ||
                OwnerValue((Owner*)c, who[0]) > c->def->attackRange || fn_80162940(c->sub894, 0x80) != 0) {
                if (OwnerValue((Owner*)c, who[0]) > 1.0f)
                    return 8;
                return 7;
            }
            return 5;
        }
        if ((slotFlags & 4) != 0 && MemFlagIsSet(&c->flags270, 0x27) == 0)
            return 0xA;
        if (slot == 2 && (slotFlags & 0x10) == 0 && (slotFlags & 0x40) == 0 && (slotFlags & 0x20) == 0 &&
            (ai->flags & 0x10) == 0 && __fabsf(ActorAimAngleToPos(who[0], &c->pos)) < 20.0f &&
            OwnerValue((Owner*)c, who[0]) < 5000.0f)
            return 0xD;
        if (lowest == 2 && fn_800B1EF4(c, slot) == 0) {
            if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0x0CA69548,
                              who[0] != 0 ? ((CreatureTarget*)who[0])->id : -1) != 0) {
                fn_800B1F20(c, slot);
                return 0;
            }
            return 0xF;
        }
        if (lowest == 3 && fn_800B1EF4(c, slot) == 0) {
            fn_800B1F20(c, slot);
            return state != ai->state ? ai->state : 0;
        }
        fn_800B1F20(c, slot);
    }
    if (state != ai->state)
        return ai->state;
    return c->unk220 != 0;
}

// Slot callbacks (fn_800B1DCC): called with the creature and the slot's target (r4 is passed on to
// FollowSetTargetObj).
void CreatureSeekCallback(Creature* c, void* target) {
    CreatureAi* ai;
    if (c == NULL)
        return;
    ai = c->ai;
    if (ai == NULL)
        return;
    FollowSetTargetObj(&c->flags270, target);
    if (ai->state == 13)
        ConditionUpdateBit(&c->flags270, 0x13, 1);
}

void CreatureChargeCallback(void* owner, void* target) {
    CreatureAi* ai;
    Creature* c = (Creature*)owner;
    if (c == NULL || (ai = c->ai) == NULL)
        return;
    if (ai->state != 14 && lbl_803ADBF8[ai->state].canLeave(c) != 0) {
        FollowSetTargetObj(&c->flags270, target);
        if (lbl_803ADBF8[14].enter(c) != 0)
            lbl_803ADBF8[ai->state].enter(c);
    }
}

void CreatureShootCallback(void* owner, void* target) {
    CreatureAi* ai;
    Creature* c = (Creature*)owner;
    if (c == NULL || (ai = c->ai) == NULL)
        return;
    if (ai->state != 12 && lbl_803ADBF8[ai->state].canLeave(c) != 0) {
        FollowSetTargetObj(&c->flags270, target);
        if (lbl_803ADBF8[12].enter(c) == 0)
            lbl_803ADBF8[ai->state].enter(c);
    }
}
