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

// One row of the state table (16 bytes).
struct CreatureOps {
    int (*enter)(Creature* c);              // 0x00
    int (*canLeave)(Creature* c);           // 0x04
    int (*update)(Creature* c);             // 0x08
    void* unk0C;                            // 0x0C
};

struct Creature {
    u8 pad000[0xD4];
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
    u8 pad13C[0xE4];
    int unk220;             // 0x220
    u8 pad224[0x44];
    int hp;                 // 0x268
    int unk26C;             // 0x26C
    u8 flags270[0x18];      // 0x270
    int unk288;             // 0x288
    u8 pad28C[0x38];
    int maxHp;              // 0x2C4
    u8 pad2C8[0x334];
    void* fn5FC;            // 0x5FC
    void* fn600;            // 0x600
    void* fn604;            // 0x604
    u8 pad608[0x28C];
    u8 sub894[0x70];        // 0x894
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

// The actor a target slot points at (only its id is read here).
struct CreatureTarget {
    u8 pad00[0x38];
    int id;  // 0x38
};

extern CreatureOps lbl_803ADBF8[];
extern int lbl_804D3240;

extern "C" {
int fn_800BEF9C(int v);
int fn_800BAF40(Creature* c);
void fn_80162658(Creature* c, void* p);
int fn_801DDEF0(Creature* c);
void VFree(void* p);
void* VAlloc(int size);
void fn_800CE96C(void);
void fn_800CF064(void);
void fn_800CC984(void);
int fn_800B26B8(Creature* c);
int fn_800B1EF4(Creature* c, int a);
void fn_800B261C(Creature* c, int a, void** out);
int fn_800B22F8(Creature* c, int a);
}
void ConditionUpdateBit(void* set, int i, int v);
int HasCondition(void* set, int i);
void ConditionSetBit(void* set, int i, int v);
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

extern "C" {
void fn_800B1F20(Creature* c, int slot);
void fn_800B1AB8(float a, Creature* c, int slot, int n);
void fn_800B1DCC(Creature* c, int slot, void* cb, void* target, int n);
int SendMsg(int to, int msg, void* data);
}
int ActorPlayAnim(int to, u32 msg, int from);
void FollowSetTargetObj(void* set, void* target);
void CreatureChargeCallback(Creature* c, void* target);

struct QueryMsg {
    int a;
    u32 hash;
    int c;
    String text;
};

extern "C" {
int fn_800A87A0(Creature* c);
u32 fn_800B1ED4(Creature* c, int slot);
float fn_800AA050(Creature* c, void* target);
void fn_800BBCA8(Creature* c);
void fn_800BC56C(Creature* c, void* target);
}
int MemFlagIsSet(void* set, int i);
void CreatureShootCallback(Creature* c, void* target);


extern "C" {
void fn_800B2418(float a, Creature* c, int slot);
int fn_800A8CDC(float a, Creature* c, void* target);
void fn_800DDA24(int actor, int v);
void fn_800BC5A8(Creature* c, Vec3* at);
}
void CreatureSeekCallback(Creature* c, void* target);

// TODO (not drafted yet, 0xBD0 bytes at 0x801D9A70)
extern "C" void fn_801D9A70(void);

// Per-frame update: runs the current state's update, switches state when allowed.
int CreatureUpdate(Creature* c) {
    CreatureAi* ai;
    int changed;
    if (c == NULL)
        return 0;
    ai = c->ai;
    if (HasCondition(&c->flags270, 9) == 0 && HasCondition(&c->flags270, 10) == 0 && HasCondition(&c->flags270, 0xB) == 0) {
        if (fn_800BEF9C(c->maxHp) < c->hp)
            c->hp = fn_800BEF9C(c->maxHp);
        changed = lbl_803ADBF8[ai->state].update(c);
        if (fn_800BAF40(c) == -1) {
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
    fn_80162658(c, c->sub894);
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
        lbl_804D3240 = AssetFind(0xF1754BF2, 0x21C5E0);
    }
}

// Decides whether the creature may leave its idle state to attack.
int CreatureWantsAttack(Creature* c) {
    void* pick[1];
    pick[0] = 0;
    if (c == NULL)
        return 0;
    {
        CreatureAi* ai = c->ai;
        if (c->unk220 == 0 || ai->time <= 2000.0f) {
            int slot = fn_800B26B8(c);
            if (slot != 4 && fn_800B1EF4(c, slot) == 0) {
                fn_800B261C(c, slot, pick);
                if (pick[0] != FollowGetTargetObj(&c->flags270) && pick[0] != 0)
                    return 1;
                if (fn_800B22F8(c, slot) < 2)
                    return 1;
                if (3000.0f < ai->time)
                    return 1;
            }
            if (slot < 3 || (RangeResetPending(&c->flags270), ai->time <= 3000.0f))
                return 0;
            return 1;
        }
        return 1;
    }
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

bool CreatureShouldLeave(Creature* c) {
    CreatureAi* ai;
    int slot;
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

// Starts the charge attack against the nearest target in range.
int CreatureStartCharge(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* target;
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    {
        void* who[1];
        fn_800B261C(c, slot, who);
        target = (int*)who[0];
    }
    if (target == NULL)
        return 0;
    fn_800B1F20(c, slot);
    if (ActorPlayAnim(*(int*)((u8*)c + 0x38), 0xB1C7633C, *(int*)((u8*)target + 0x38)) != 0)
        return 0;
    fn_800B1AB8(-1.0f, c, slot, 3);
    FollowSetTargetObj(&c->flags270, target);
    c->unk288 = 0;
    c->hp = 3;
    ai->state = 11;
    ai->t10 = 0.0f;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 9, 1);
    {
        QueryMsg q;
        q.a = 0;
        q.hash = 0xF9D0235B;
        q.c = 0;
        SendMsg(*(int*)((u8*)c + 0x38), 0x41D, &q);
    }
    fn_800B1DCC(c, slot, (void*)CreatureChargeCallback, target, 0x28);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

u32 CreatureCanChase(Creature* c) {
    CreatureAi* ai;
    int slot;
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
        return ai->time > 3000.0f;
    }
    return 1;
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
    if (fn_800A87A0(c) == 0)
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
    fn_800B1DCC(c, slot, (void*)CreatureShootCallback, who[0], 0x3C);
    if (c->unk220 == 4)
        c->unk220 = 0;
    return 1;
}

// Per-frame shooting update; returns nonzero when the state should end.
int CreatureShootUpdate(Creature* c) {
    CreatureAi* ai;
    int slot;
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
        if (fn_800B22F8(c, slot) < 3 && (fn_800B1ED4(c, slot) & 8) == 0)
            return 1;
    }
    who[0] = FollowGetTargetObj(&c->flags270);
    if (who[0] == 0)
        return 1;
    fn_800B1F20(c, slot);
    {
        float d = fn_800AA050(c, who[0]);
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

// TODO (not drafted yet, 0x330 bytes at 0x801DB48C)
extern "C" void fn_801DB48C(void);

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

// TODO (not drafted yet, 0x210 bytes at 0x801DB8FC)
extern "C" void fn_801DB8FC(void);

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

int CreatureHoldUpdate(Creature* c) {
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 1;
    fn_800B261C(c, slot, who);
    if (who[0] == FollowGetTargetObj(&c->flags270) && fn_800B22F8(c, slot) > 2 && (fn_800B1ED4(c, slot) & 0x10) == 0 &&
        (ai->flags & 0x10) == 0) {
        if (8000.0f < ai->time) {
            fn_800B1AB8(-1.0f, c, slot, 1);
            return 1;
        }
        return 0;
    }
    return 1;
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
    fn_800B1DCC(c, slot, (void*)CreatureSeekCallback, who[0], 0x50);
    fn_800B1AB8(-1.0f, c, slot, 3);
    fn_800DDA24(*(int*)((u8*)c + 0x38), 4);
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
    if (fn_800A8CDC(1.0f, c, target) != 0)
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
    Creature* c = (Creature*)p;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    c->ai->state = 8;
    ConditionUpdateBit(&c->flags270, 3, 1);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B1F20(c, slot);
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

// TODO (not drafted yet, 0x190 bytes at 0x801DC1C4)
extern "C" void fn_801DC1C4(void);

extern "C" int fn_801DC354(Creature* c) {
    if (c == NULL)
        return 0;
    fn_800BBCA8(c);
    return 1;
}

extern "C" int fn_801DC388(void* p) {
    Creature* c = (Creature*)p;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
    ai = c->ai;
    ai->state = 7;
    ConditionUpdateBit(&c->flags270, 4, 1);
    ConditionUpdateBit(&c->flags270, 3, 1);
    slot = fn_800B26B8(c);
    if (slot == 4)
        return 0;
    fn_800B1F20(c, slot);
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

// TODO (not drafted yet, 0x42C bytes at 0x801DC498)
extern "C" void fn_801DC498(void);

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
    Creature* c = (Creature*)p;
    CreatureAi* ai;
    int slot;
    void* who[1];
    if (c == NULL)
        return 0;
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
        fn_800B1F20(c, slot);
        fn_800B1AB8(-1.0f, c, slot, 1);
        fn_800C9FC0(c, ((CreatureTarget*)who[0])->id, 10000.0f);
    }
    return 1;
}

// TODO (not drafted yet, 0x5C4 bytes at 0x801DCA38)
extern "C" void fn_801DCA38(void);

extern "C" int fn_801DCFFC(Creature* c) {
    if (c == NULL)
        return 0;
    RangeResetPending(&c->flags270);
    ConditionUpdateBit(&c->flags270, 4, 0);
    ConditionUpdateBit(&c->flags270, 0x17, 0);
    return 1;
}

// TODO (not drafted yet, 0x158 bytes at 0x801DD05C)
extern "C" void fn_801DD05C(void);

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

// TODO (not drafted yet, 0x4B0 bytes at 0x801DD61C)
extern "C" void fn_801DD61C(void);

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

// TODO (not drafted yet, 0x1F0 bytes at 0x801DDBC0)
extern "C" void fn_801DDBC0(void);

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

// TODO (not drafted yet, 0x3C4 bytes at 0x801DDEF0)
extern "C" int fn_801DDEF0(Creature* c);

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

void CreatureChargeCallback(Creature* c, void* target) {
    CreatureAi* ai;
    if (c != NULL) {
        ai = c->ai;
        if (ai == NULL)
            return;
        if (ai->state != 14) {
            if (lbl_803ADBF8[ai->state].canLeave(c) != 0) {
                FollowSetTargetObj(&c->flags270, target);
                if (lbl_803ADBF8[14].enter(c) != 0)
                    lbl_803ADBF8[ai->state].enter(c);
            }
        }
    }
}

void CreatureShootCallback(Creature* c, void* target) {
    CreatureAi* ai;
    if (c != NULL) {
        ai = c->ai;
        if (ai == NULL)
            return;
        if (ai->state != 12) {
            if (lbl_803ADBF8[ai->state].canLeave(c) != 0) {
                FollowSetTargetObj(&c->flags270, target);
                if (lbl_803ADBF8[12].enter(c) == 0)
                    lbl_803ADBF8[ai->state].enter(c);
            }
        }
    }
}
