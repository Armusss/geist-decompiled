// u_800EEA48.cpp: the "Grenade" effect type (0x800EEA48-0x800EEFAC), split from u_800EB1B8.
// Boundary evidence: its own string pool 0x80345168-0x803451B8 (the ghost-action table followed by "Grenade"), its
// own type descriptor 0x8039CCF8 (query 0x800EEA48, msg 0x800EEA54; the launch function hashes its name) and its
// own .sdata2 0x804D72C8-0x804D72F0 (0.0f again after OVERUNDER's 0x804D72B0). The next function (0x800EEFAC) is the
// init callback of the "Slippable Foo" actor type, whose .sdata it shares with the rest of that file.
// The query and message functions are the "Rocket" ones (u_8015D9D8.cpp); the launch either throws along the aim
// (with a random spin) or, in mode 1, lobs the grenade onto the target the thrower follows.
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
float fn_800F7920(u32 row, u32 key);
int fn_800F8AF4(int id);
float fn_800CC2D0(void* a, int b, int c, int d);
float fn_800E1020(Vec3* v);
int rand(void);
int SendMsg(int to, int msg, void* data);
}
void* PlayerGetGunVec(void* owner);
void* FollowGetTargetObj(void* range);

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

// The thrower's placement (only the fields read here).
struct GrenadeShot {
    u8 pad[0x30];
    Vec3 pos;      // 0x30
    Vec3 dir;      // 0x3C
    int unk48;     // 0x48
    float unk4C;   // 0x4C
};

struct GrenadeFireArgs {
    GrenadeShot* shot;  // 0x00
    float speed;        // 0x04
    float gravity;      // 0x08
    int animA;          // 0x0C
    int animB;          // 0x10
};

struct GrenadeDesc {
    Vec3 pos;          // 0x00
    Vec3 up;           // 0x0C
    Vec3 vel;          // 0x18
    Vec3 spin;         // 0x24
    Vec3 accel;        // 0x30
    u8 pad3C[0x10];    // 0x3C
};

// The thrower (only the fields read here).
struct GrenadeThrower {
    u8 pad[0x248];
    int model;                     // 0x248
    u8 pad24C[0x270 - 0x24C];
    u8 follow[0x1C6C - 0x270];     // 0x270
    int hasAnim;                   // 0x1C6C
    int animA;                     // 0x1C70
    int animB;                     // 0x1C74
};

struct GrenadeTarget {
    u8 pad[0x24];
    int x, y, z;  // 0x24
};

inline void Vec3Set(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// A random value in [-range, range].
inline float RandSpread(float range) {
    float r = (float)rand() / 32767.0f;
    return 2.0f * (range * r) - range;
}

// Square root through the paired-single estimate instructions (the approved FastSqrt block).
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        float y;
        register float t;
        asm {
            lfs t, x
            ps_rsqrte t, t
            ps_res t, t
            stfs t, y
        }
        r = y;
    }
    return r;
}

u32 GrenadeEffectQuery(EffectObj* obj, int msg);
int GrenadeEffectMsg(EffectObj* obj, int msg, int arg, void* data, float dt);

EffectType gGrenadeEffectType = {
    "Grenade", 0, {0, 0, 0}, 0, 0, GrenadeEffectMsg, GrenadeEffectQuery, 0, 0, 0,
};

u32 GrenadeEffectQuery(EffectObj* obj, int msg) {
    return 0x3DA260F7;
}

void GrenadeEffectLaunch(int arg, int busy, void* data, int owner);
int GrenadeEffectMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        GrenadeEffectLaunch(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

void GrenadeEffectLaunch(int arg, int mode, void* data, int owner) {
    GrenadeShot* shot;
    EffectType* type = &gGrenadeEffectType;
    GrenadeDesc desc;
    Vec3 up;
    float spin;

    EffectTypeHash(type);
    shot = ((GrenadeFireArgs*)data)->shot;
    memset(&desc, 0, sizeof(desc));
    fn_800E1098(&desc.vel, &shot->dir, ((GrenadeFireArgs*)data)->speed);
    desc.pos = shot->pos;
    fn_8016D440(&up, &shot->dir);
    desc.up = up;
    spin = fn_800F7920(owner, 0x53BF9B3F);
    if (spin != 0.0f) {
        desc.spin.x = RandSpread(spin);
        desc.spin.y = RandSpread(spin);
        desc.spin.z = RandSpread(spin);
    }
    Vec3Set(&desc.accel, 0.0f, 0.0f, -((GrenadeFireArgs*)data)->gravity);
    if (mode == 0) {
        Msg400 q;
        GrenadeThrower* t;
        Vec3* g;
        SendMsg(arg, 0x400, &q);
        t = (GrenadeThrower*)q.actor;
        g = (Vec3*)PlayerGetGunVec(t);
        {
            float x = g->x;
            float y = g->y;
            float z = g->z;
            x *= 1000.0f;
            y *= 1000.0f;
            z *= 1000.0f;
            desc.vel.x += x;
            desc.vel.y += y;
            desc.vel.z += z;
        }
        if (t->hasAnim == 0) {
            fn_800C5E00(t->model, 1, ((GrenadeFireArgs*)data)->animA, ((GrenadeFireArgs*)data)->animB, 0);
        } else {
            fn_800C5E00(t->model, 1, t->animA, t->animB, 0);
        }
        if ((q.flags & 2) && fn_800F8AF4(owner) != 0xB1B85109) {
            fn_800B4C50(&shot->pos.x, arg, 1, 0, 1000.0f, 32000.0f);
        }
    } else if (mode == 1) {
        Msg400 q;
        GrenadeThrower* t;
        GrenadeTarget* target;
        SendMsg(arg, 0x400, &q);
        t = (GrenadeThrower*)q.actor;
        target = (GrenadeTarget*)FollowGetTargetObj(t->follow);
        if (target != 0) {
            Vec3 d;
            float len;
            float rise;
            float fall;
            float height;

            Vec3Set(&desc.vel, 0.0f, 0.0f, 2000.0f);
            d.x = target->x;
            d.y = target->y;
            d.z = target->z;
            d.x -= desc.pos.x;
            d.y -= desc.pos.y;
            d.z -= desc.pos.z;
            d.z = 0.0f;
            height = fn_800CC2D0(t, 0, 0, 0) - desc.pos.z;
            rise = -(desc.vel.z / desc.accel.z);
            height -= 0.5f * desc.vel.z * rise;
            fall = FastSqrt(height / (0.5f * desc.accel.z));
            len = fn_800E1020(&d);
            if (len < 2500.0f && fn_800F8AF4(owner) == 0x58533DFD) {
                len = 2500.0f;
            }
            d.z = 0.0f;
            fn_800E1098(&d, &d, len / (rise + fall));
            desc.vel.x += d.x;
            desc.vel.y += d.y;
            desc.vel.z += d.z;
        }
    }
    fn_80186A88(owner, &desc, arg, shot->unk48, 0, shot->unk4C);
}
