// u_802D221C.cpp (0x802D221C-0x802D2448): the "Damage Area" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .rodata pool 0x8034C178 (sActionNames header strings +
// "Damage Area"), own .sdata2 50.0f at 0x804DB0A0 (padded: the pool ends there), descriptor gDamageAreaType (0x803C5350)
// whose callbacks are exactly 0x802D221C/0x802D2220/0x802D222C (reverse descriptor order, as in every effect file).

#include <dolphin/types.h>
#include "game/types.h"
#include "game/effect.h"

extern "C" {
void fn_80122108(void* info, int owner, Vec3* pos, u32 type, float f1, float f2, float f3, float f4, float f5,
                 float f6, float f7, int handle);
}

unsigned long Fn80175D60(unsigned long arg);
float VarFindFloat(u32 set, u32 id, u32 key);
void* OwnerGetInfo(u32 handle);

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

// The shot that hit (message 0x14967 payload points at it).
struct DamageAreaShot {
    u8 pad00[0x30];
    Vec3 pos;      // 0x30
    u8 pad3C[0x58 - 0x3C];
    int handle;    // 0x58
};

struct DamageAreaFire {
    DamageAreaShot* shot;
};

void DamageAreaUpdate(EffectObj* obj, float dt);
u32 DamageAreaQuery(EffectObj* obj, int msg);
int DamageAreaMsg(EffectObj* obj, int msg, int arg, void* data, float dt);

EffectType gDamageAreaType = {
    "Damage Area", 0, {0, 0, 0}, 0, 0, DamageAreaMsg, DamageAreaQuery, DamageAreaUpdate, 0, 0,
};

void DamageAreaUpdate(EffectObj* obj, float dt) {}

u32 DamageAreaQuery(EffectObj* obj, int msg) { return 0x3DA260F7; }

int DamageAreaMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    EffectType* type = &gDamageAreaType;

    EffectTypeHash(type);
    Fn80175D60(arg);
    switch (msg) {
    case 0x14967: {
        float radius = VarFindFloat(0x866F7EAB, 0xB76A870F, 0x88FF8A1A);
        float inner = VarFindFloat(0x866F7EAB, 0xB76A870F, 0x1727C1BF);
        float damage = VarFindFloat(0x866F7EAB, 0xB76A870F, 0xA236FD15);
        float force = VarFindFloat(0x866F7EAB, 0xB76A870F, 0xCF962098);
        float lift = VarFindFloat(0x866F7EAB, 0xB76A870F, 0xA7355386);
        DamageAreaShot* shot = ((DamageAreaFire*)data)->shot;
        fn_80122108(OwnerGetInfo(arg), arg, &shot->pos, 0xB9FC42F5, radius, inner, damage, damage, force, lift, 50.0f,
                    shot->handle);
        return 1;
    }
    }
    return 0;
}
