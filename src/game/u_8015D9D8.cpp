// u_8015D9D8.cpp: the "Rocket" effect type (0x8015D9D8-0x8015DCAC), split from u_8015C79C.
// Boundary evidence: its own string pool 0x803466A8-0x803466F6 (a second copy of the ghost-action table followed by
// "Rocket"), its own type descriptor 0x803A70F8 (query 0x8015D9D8, msg 0x8015D9E4; RocketLaunch hashes its name),
// its own .sdata2 0x804D7E00-0x804D7E10 (a second 0.0f after the RPG file's 0x804D7DE8) and the rumble tuning words
// in .sdata 0x804D2F58-0x804D2F6C. The node states that follow (0x8015DCAC) are reached only through the weapon node
// table at 0x803A7128 and have no pool of their own.
// The query and message functions are the "Bullet" ones (u_800E39F4.cpp); RocketLaunch launches one rocket.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/msg.h"
#include "game/effect.h"

int Fn80175D60(unsigned long arg);

extern "C" {
void fn_800E1098(void* out, void* in, float length);
void fn_8016D440(Vec3* out, Vec3* in);
void fn_800C5E00(int a, int b, int c, int d, int e);
int fn_800E1C04(int chan, int mode, int time, int a, int b, int c, int d);
void fn_800B4C50(float* pos, int id, int a, int b, float f1, float f2);
void fn_80186A88(int owner, void* desc, int arg, int a, int b, float f);
int SendMsg(int to, int msg, void* data);
}
void* PlayerGetGunVec(void* owner);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    u32 h;
    if (s == 0) {
        h = 0;
    } else {
        int i;
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;
        type->hash = StrHash(name);
    }
    return type->hash;
}

// The shooter's placement (only the fields read here).
struct RocketShot {
    u8 pad[0x30];
    Vec3 pos;      // 0x30
    Vec3 dir;      // 0x3C
    int unk48;     // 0x48
    float unk4C;   // 0x4C
};

struct RocketFireArgs {
    RocketShot* shot;  // 0x00
    float speed;       // 0x04
    float lift;        // 0x08
    int animA;         // 0x0C
    int animB;         // 0x10
};

struct RocketDesc {
    Vec3 pos;          // 0x00
    Vec3 up;           // 0x0C
    Vec3 vel;          // 0x18
    Vec3 unk24;        // 0x24
    Vec3 accel;        // 0x30
    u8 pad3C[0x10];    // 0x3C
};

// The shooting player (only the fields read here).
struct RocketTarget {
    u8 pad[0x248];
    int model;                     // 0x248
    u8 pad24C[0x58C - 0x24C];
    int rumble;                    // 0x58C
    u8 pad590[0x1C6C - 0x590];
    int hasAnim;                   // 0x1C6C
    int animA;                     // 0x1C70
    int animB;                     // 0x1C74
};

inline void Vec3Set(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Rumble pattern of one rocket shot (0x804D2F58).
int sRocketRumbleTime = 500;
int sRocketRumbleA = 120;
int sRocketRumbleB = 20;
int sRocketRumbleC = 1;
int sRocketRumbleD = 1;

u32 RocketQuery(EffectObj* obj, int msg);
int RocketMsg(EffectObj* obj, int msg, int arg, void* data, float dt);

EffectType gRocketType = {
    "Rocket", 0, {0, 0, 0}, 0, 0, RocketMsg, RocketQuery, 0, 0, 0,
};

u32 RocketQuery(EffectObj* obj, int msg) {
    return 0x3DA260F7;
}

void RocketLaunch(int arg, int busy, void* data, int owner);
int RocketMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        RocketLaunch(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

// Launches one rocket along the shot direction; when the shooter is free it adds the gun's velocity, plays the
// recoil animation and the rocket rumble.
void RocketLaunch(int arg, int busy, void* data, int owner) {
    RocketShot* shot;
    EffectType* type = &gRocketType;
    RocketDesc desc;
    Msg400 q;
    Vec3 up;

    EffectTypeHash(type);
    shot = ((RocketFireArgs*)data)->shot;
    memset(&desc, 0, sizeof(desc));
    fn_800E1098(&desc.vel, &shot->dir, ((RocketFireArgs*)data)->speed);
    desc.pos = shot->pos;
    fn_8016D440(&up, &shot->dir);
    desc.up = up;
    Vec3Set(&desc.unk24, 0.0f, 0.0f, 0.0f);
    Vec3Set(&desc.accel, 0.0f, 0.0f, -((RocketFireArgs*)data)->lift);
    if (busy == 0) {
        RocketTarget* t;
        Vec3* g;
        SendMsg(arg, 0x400, &q);
        t = (RocketTarget*)q.actor;
        g = (Vec3*)PlayerGetGunVec(t);
        {
            float x = g->x;
            float y = g->y;
            float z = 0.0f;
            x *= 1000.0f;
            y *= 1000.0f;
            desc.vel.x += x;
            desc.vel.y += y;
            desc.vel.z += z;
        }
        if (t->hasAnim == 0) {
            fn_800C5E00(t->model, 1, ((RocketFireArgs*)data)->animA, ((RocketFireArgs*)data)->animB, 0);
        } else {
            fn_800C5E00(t->model, 1, t->animA, t->animB, 0);
        }
        fn_800E1C04(t->rumble, 3, sRocketRumbleTime, sRocketRumbleA, sRocketRumbleB, sRocketRumbleC, sRocketRumbleD);
        if (q.flags & 2) {
            fn_800B4C50(&shot->pos.x, arg, 1, 0, 1000.0f, 32000.0f);
        }
    }
    fn_80186A88(owner, &desc, arg, shot->unk48, 0, shot->unk4C);
}
