// u_802D2DD0.cpp (0x802D2DD0-0x802D3090): the "Statue Ammo" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .rodata pool 0x8034C228 (sActionNames header strings +
// "Statue Ammo"), own .sdata2 pool 0x804DB0A8-0x804DB0C0, descriptor gStatueAmmoType (0x803C53B0) (query 0x802D2DD0, msg 0x802D2DDC).

#include <dolphin/types.h>
#include <string.h>
extern "C" int rand(void);
#include "game/types.h"
#include "game/effect.h"

extern "C" {
void fn_800E1098(void* out, void* in, float length);
void fn_8016D440(Vec3* out, Vec3* in);
void fn_8016D4EC(Vec3* out, Vec3* in);
void fn_80186A88(int owner, void* info, int arg, int a, int b, float f);
}

unsigned long Fn80175D60(unsigned long arg);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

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

inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;
        type->hash = StrHash(name);
    }
    return type->hash;
}

// The shot being fired (message 0x14967 payload); the same layout as the HydraSpit shot.
struct StatueAmmoShot {
    u8 pad[0x30];
    Vec3 pos;             // 0x30
    Vec3 dir;             // 0x3C
    int unk48;            // 0x48
    float unk4C;          // 0x4C
    float spread;         // 0x50
};

struct StatueAmmoFire {
    StatueAmmoShot* shot;
    float speed;
};

// Projectile spawn parameters for fn_80186A88 (0x4C bytes, as in Homing).
struct StatueAmmoInfo {
    Vec3 pos;             // 0x00
    Vec3 up;              // 0x0C
    Vec3 vel;             // 0x18
    u8 pad24[0x4];
    float range;          // 0x28
    u8 pad2C[0x20];
};

u32 StatueAmmoQuery(EffectObj* obj, int msg);
int StatueAmmoMsg(EffectObj* obj, int msg, int arg, void* data, float dt);

EffectType gStatueAmmoType = {
    "Statue Ammo", 0, {0, 0, 0}, 0, 0, StatueAmmoMsg, StatueAmmoQuery, 0, 0, 0,
};

u32 StatueAmmoQuery(EffectObj* obj, int msg) { return 0x3DA260F7; }

int StatueAmmoMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Fn80175D60(arg);
    switch (msg) {
    case 0x14967: {
        int range;
        StatueAmmoFire* fire = (StatueAmmoFire*)data;
        StatueAmmoShot* shot = fire->shot;
        EffectType* type = &gStatueAmmoType;
        int owner;
        float b;
        float a;
        StatueAmmoInfo info;
        Vec3 rot;
        Vec3 up;

        range = 10;
        range += shot->spread;
        owner = obj->unk0;
        EffectTypeHash(type);
        memset(&info, 0, sizeof(StatueAmmoInfo));
        info.pos = shot->pos;
        fn_8016D440(&up, &shot->dir);
        info.up = up;
        info.range = 5000.0f;
        fn_8016D440(&rot, &shot->dir);
        a = 360.0f * (float)(rand() % range) / 4096.0f;
        b = 360.0f * (float)(rand() % range) / 4096.0f;
        if (rand() % 2) {
            rot.z += a;
        } else {
            rot.z -= a;
        }
        if (rand() % 2) {
            rot.x += b;
        } else {
            rot.x -= b;
        }
        fn_8016D4EC(&info.vel, &rot);
        fn_800E1098(&info.vel, &info.vel, fire->speed);
        fn_80186A88(owner, &info, arg, shot->unk48, 0, shot->unk4C);
        return 1;
    }
    }
    return 0;
}
