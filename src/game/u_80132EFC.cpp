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
#include <string.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" {
int fn_800F825C(int emitter, int id, int count);
void fn_800FC764(int id, int arg);
int SendMsg(int to, int msg, void* data);
float fn_800F7920(unsigned long row, unsigned long key);
int fn_800F7994(unsigned long row, unsigned long key);
int fn_800F7C64(unsigned long emitter, int row);
void* fn_800C6448();
float fn_800E1020(struct Vec3* v);
int fn_800390D8(int model, int part);
int fn_8003A1F0(int model, void* bones, char* anim);
void fn_8003F15C(int model, int skin, int count, void* a, int* block, float f);
}

int ActorIsActive(Actor* actor);
void ActorUpdate(Actor* a, float dt);
int ActorInitBase(Actor* a);
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg);
Actor* GetPlayer();
int PlayerInHost(Actor* player);
int OwnerIsFollowing(void* owner);
int Fn800F8A98(unsigned long hash);
int HandleToPlayer(int handle);
const char* StrGetIndexSkip(int index);
void HudMessagePush(int player, const char* text, float a, float b, float c, float d);
void ModelLoadBlockA(int* dst);
char* ModelAnimate(int model, char* name, int flag);

// One level of detail: the model part to use (-1: unchanged) while the camera is closer than range.
struct ActorLod {
    int part;
    int range;
};

struct ActorInfo {
    int unk0;
    int unk4;
    ActorLod lod[2];  // 0x08: model part by camera distance, nearest first
    int emitter;  // 0x18: emitter hash of the powerup
    int kind;  // 0x1C
    int unk20;
    unsigned long mode;  // 0x24
    char pad28[0x14];
    float duration;  // 0x3C: seconds
    char pad40[0x54];
    int unlockId;  // 0x94
};

struct PowerupMsg {
    Actor* actor;
    Actor* other;
    int unk8;
    int unkC;
    int fail;  // 0x10
};

struct GrabMsg {
    Actor* other;  // 0x00
    int unk4;
    int emitter;  // 0x08
    int unkC[2];
    int amount;  // 0x14
    int unk18[2];
    float x, y, z;  // 0x20
};

struct ModelBlock {
    int pad[12];
    unsigned char col[8];  // 0x30
    int tail;
};

struct CamInfo {
    char pad[0x24];
    Vec3 pos;
};

struct SpawnGlobals {
    char pad[0x18];
    int owner;
};

extern SpawnGlobals lbl_8039B780;

struct InitMsg {
    int unk0;
    int id;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
};

struct GiveMsg {
    Actor* actor;
    int one;  // 0x04 (also the 0x6705 query result)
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
            GiveMsg m;

            fn_800FC764(a->id, 0);
            m.actor = a;
            m.one = 1;
            a->handler(0xC00, &m);
        }
        a->data = (void*)(int)t;
    }
    ActorUpdate(a, dt);
}


// Message 0x405 (touched): give the toucher as many units as it has room for and start the timer.
inline void PowerupGive(PowerupMsg* m, Actor* self) {
    Actor* other = m->other;
    GiveMsg q;
    GiveMsg give;

    q.actor = other;
    if (other != 0 && other->handler(0x6705, &q)) {
        ActorInfo* info = (ActorInfo*)self->info;
        int emitter = info->emitter;
        int have = fn_800F7C64(q.one, emitter);
        GrabMsg g;
        int room;

        memset(&g, 0, 0x2C);
        g.other = other;
        g.emitter = emitter;
        room = (int)fn_800F7920(Fn800F8A98(emitter), 0xB7EA3D94) - have;
        g.amount = room;
        g.x = self->place.pos.x;
        g.y = self->place.pos.y;
        g.z = self->place.pos.z;
        if (room > 0) {
            if (other->handler(0x1501, &g)) {
                give.actor = self;
                give.one = 0;
                self->handler(0xC00, &give);
                if (!OwnerIsFollowing(other)) {
                    int idx = fn_800F7994(Fn800F8A98(emitter), 0xD46B48CB);

                    if (idx >= 0) {
                        HudMessagePush(HandleToPlayer(other->handle), StrGetIndexSkip(idx), 1.0f, 1.0f, 1.0f, 24.0f);
                    }
                }
                info = (ActorInfo*)self->info;
                if (info->mode == 0x6C345908) {
                    self->data = (void*)(int)(1000.0f * info->duration);
                }
            } else {
                m->fail = 0;
            }
        }
    }
}

// Message 0 (scan): outline the powerup with the model part picked by camera distance.
inline void PowerupScan(PowerupMsg* m) {
    Actor* other = m->actor;

    if ((lbl_8039B780.owner == -1 || lbl_8039B780.owner == (int)(other->handle & 0xFFFFFF)) && !(other->flags & 0x02000000)) {
        ActorInfo* info = (ActorInfo*)other->info;
        int skin;
        int part = ((ActorInfo*)other->def)->kind;
        int model;
        ModelBlock blk;

        if (info != 0) {
            CamInfo* cam = (CamInfo*)fn_800C6448();
            Vec3 v;
            Vec3 p;
            float dist;
            int i;

            v.x = cam->pos.x;
            v.y = cam->pos.y;
            v.z = cam->pos.z;
            p.x = other->place.pos.x;
            p.y = other->place.pos.y;
            p.z = other->place.pos.z;
            v.x -= p.x;
            v.y -= p.y;
            v.z -= p.z;
            dist = fn_800E1020(&v);
            for (i = 0; i < 2; i++) {
                ActorLod* lod = &((ActorInfo*)other->info)->lod[i];

                if (lod->part != -1) {
                    part = lod->part;
                }
                if (dist < (float)lod->range) {
                    break;
                }
            }
        }
        model = fn_800390D8(other->model, part);
        skin = fn_8003A1F0(model, other->bones, ModelAnimate(other->model, 0, 0));
        ModelLoadBlockA((int*)&blk);
        blk.col[0] = 0xFF;
        blk.col[1] = 0;
        blk.col[2] = 0;
        blk.col[3] = 0xFF;
        blk.col[4] = 0;
        blk.col[5] = 0;
        blk.col[6] = 0xFF;
        blk.col[7] = 0xFF;
        fn_8003F15C(model, skin, other->boneCount, &m->fail, (int*)&blk, other->scanRange);
        other->flags &= ~0x08000000;
    }
}

int TimedPowerupMsg(Actor* a, int msg, void* data, int arg) {
    PowerupMsg* m = (PowerupMsg*)data;
    Actor* self = m->actor;

    switch (msg) {
    case 0x405:
        PowerupGive(m, self);
        return 0;
    case 0: {
        Actor* player = GetPlayer();

        if (((ActorInfo*)self->info)->kind == 0x21EDA8 && !PlayerInHost(player)) {
            return 1;
        }
        if (((ActorInfo*)self->info)->kind == 0x40A726F && PlayerInHost(player)) {
            return 1;
        }
        PowerupScan(m);
    }
    default:
        return ActorDefaultMsg(a, msg, data, arg);
    }
}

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

ActorType gTimedPowerupType = {0, "Timed Powerup", TimedPowerupMsg, TimedPowerupUpdate, TimedPowerupInit};

EffectType gTimedPowerupEffectType = {
    "Timed Powerup", 0, {0, 0, 0}, (void* (*)(int, int))GunMaxRange, 0, 0, 0, TimedPowerupEffectUpdate, 0, 0,
};
