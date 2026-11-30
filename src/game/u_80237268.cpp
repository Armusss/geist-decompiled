// u_80237268.cpp (0x80237268-0x80237690): the "SELF EXPLODE" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from Corona): own .rodata pool 0x8034A050 (sActionNames header strings +
// "SELF EXPLODE"), own .sdata2 pool 0x804D9938-0x804D9968, descriptor gSelfExplodeType (0x803BE1A8) whose callbacks are exactly
// 0x80237268-0x80237594 (reverse descriptor order, ending with SelfExplodeCreate).

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/effect.h"

extern "C" {
int fn_800F7994(int, u32);
void fn_80122108(int a, int owner, Vec3* pos, u32 type, float f1, float f2, float f3, float f4, float f5,
                 float f6, float f7, int handle);
int fn_80153B28(int handle);
int SendMsg(int to, int msg, void* data);
}

void* VAlloc(int size);
void VFree(void* p);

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

struct SelfExplode {
    int exploded;  // 0x00
    int unk04;     // 0x04
};

// The owner returned by message 0x400 (only its integer position is read).
struct SelfExplodeOwner {
    u8 pad00[0x24];
    int x, y, z;  // 0x24
};

struct SelfExplodeOwnerMsg {
    SelfExplodeOwner* owner;
    u8 pad04[0x1C];
};

struct SelfExplodeHitMsg {
    void* hit;
    void* target;
    int unk8;
    float force;
    int unk10;
    u32 hash;
    u8 pad18[0x58 - 0x18];
};

void SelfExplodeReset(EffectObj* obj);
u32 SelfExplodeQuery(EffectObj* obj, int msg);
int SelfExplodeMsg(EffectObj* obj, int msg, int arg, void* data, float dt);
void SelfExplodeDestroy(EffectObj* obj);
void* SelfExplodeCreate(int a, int id);

EffectType gSelfExplodeType = {
    "SELF EXPLODE", 0, {0, 0, 0}, SelfExplodeCreate, SelfExplodeDestroy, SelfExplodeMsg, SelfExplodeQuery, 0,
    SelfExplodeReset, 0,
};

void SelfExplodeReset(EffectObj* obj) { ((SelfExplode*)obj->data)->exploded = 0; }

u32 SelfExplodeQuery(EffectObj* obj, int msg) {
    SelfExplode* g = (SelfExplode*)obj->data;

    switch (msg) {
    case 0x0020EE36:
        if (g->exploded != 0) {
            return 0x3DA260F7;
        }
        return 0x04A3E183;
    case 0xF829DB93:
    case 0x9791AF51:
    case 0x968CBE3D:
    case 0x96224FCC:
    case 0xE6B71BCC:
    case 0x0D19E338:
    case 0x42E50A3D:
        return 0x3DA260F7;
    }
    return 0x3DA260F7;
}

int SelfExplodeMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    SelfExplode* g = (SelfExplode*)obj->data;

    switch (msg) {
    case 0x0020EE36: {
        int other;
        Vec3 pos;
        SelfExplodeHitMsg hit;
        SelfExplodeOwnerMsg info;
        SelfExplodeOwner* owner;

        g->exploded = 1;
        SendMsg(arg, 0x400, &info);
        owner = info.owner;
        pos.x = owner->x;
        pos.y = owner->y;
        pos.z = owner->z;
        fn_80122108(0, arg, &pos, 0xB9FC42F5, 200.0f, 1200.0f, 6800.0f, 0.0f, 0.75f, 0.4f, 500.0f, arg);
        other = fn_80153B28(arg);
        if (((arg >> 24) & 0xFF) == 2) {
            hit.hash = 0x013F97BA;
            hit.force = 1.0f;
            SendMsg(arg, 0x407, &hit);
        }
        hit.hash = 0x6CA5F172;
        hit.force = 100000.0f;
        SendMsg(other, 0x407, &hit);
        return 1;
    }
    case 0xBC78F550:
    case 0x968CBE3D:
    case 0x8FDD7599:
    case 0x0B59E861:
    case 0xF829DB93:
    case 0xE6B71BCC:
        return 1;
    case 0xE452286F:
        return 1;
    case 0x141109BD:
        return 1;
    }
    return 0;
}

void SelfExplodeDestroy(EffectObj* obj) { VFree(obj->data); }

void* SelfExplodeCreate(int a, int id) {
    EffectType* type = &gSelfExplodeType;
    SelfExplode* g;

    EffectTypeHash(type);
    g = (SelfExplode*)VAlloc(sizeof(SelfExplode));
    memset(g, 0, sizeof(SelfExplode));
    if (g == 0) {
        return 0;
    }
    g->unk04 = fn_800F7994(id, 0x96205479);
    g->exploded = 0;
    return g;
}
