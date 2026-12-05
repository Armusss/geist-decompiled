// u_80132EFC.cpp (0x80132EFC-0x80133574): the "Timed Powerup" types.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345CB8 (ghost action header +
// "Timed Powerup"); descriptors lbl_803A0030 and lbl_803A0060 whose callbacks are exactly 0x80132EFC-0x801334E4;
// .sdata2 0x804D7A08-0x804D7A20.

#include "game/string.h"
#include "game/msg.h"
#include "game/actor.h"
#include "game/effect.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" {
int fn_800F825C(int emitter, int id, int count);
void fn_800FC764(int id, int arg);
int SendMsg(int to, int msg, void* data);
}

int ActorIsActive(Actor* actor);
void ActorUpdate(Actor* a, float dt);
int ActorInitBase(Actor* a);

struct ActorInfo {
    char pad0[0x94];
    int unlockId;
};

struct InitMsg {
    int unk0;
    int id;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
};

struct TimedPowerupMsg {
    Actor* actor;
    int one;
    int unk8;
    int unkC;
};

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// The effect's timer (milliseconds) lives in the data slot; it grants one unit of the powerup per elapsed second.
void TimedPowerupEffectUpdate(EffectObj* obj, float dt) {
    float t = (int)obj->data;

    t -= dt;
    while (t <= 0.0f) {
        t += 1000.0f;
        if (!fn_800F825C(obj->emitter, obj->unk0, 1)) {
            return;
        }
    }
    obj->data = (void*)(int)t;
}

int GunMaxRange() {
    return 1000;
}

void TimedPowerupUpdate(Actor* a, float dt) {
    float t = (int)a->data;

    if (!ActorIsActive(a) && t > 0.0f) {
        t -= dt;
        if (t <= 0.0f) {
            TimedPowerupMsg m;

            fn_800FC764(a->id, 0);
            m.actor = a;
            m.one = 1;
            a->handler(0xC00, &m);
        }
        a->data = (void*)(int)t;
    }
    ActorUpdate(a, dt);
}

// TODO (not drafted yet, 0x444 bytes at 0x801330A0): game logic
extern "C" void fn_801330A0();

int TimedPowerupInit(Actor* a) {
    int id;

    if (!ActorInitBase(a)) {
        return 0;
    }

    a->flags |= 0x20000000;
    a->data = (void*)0;
    id = ((ActorInfo*)a->info)->unlockId;
    if (id != -1) {
        InitMsg m;
        m.id = id;
        m.unk8 = 0;
        m.unkC = 0;
        m.unk10 = 0x1000;
        m.unk14 = 0;
        m.unk18 = 0;
        SendMsg(a->id, 0xC04, &m);
    }
    return 1;
}
