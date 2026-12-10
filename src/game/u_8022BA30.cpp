// u_8022BA30.cpp (0x8022BA30-0x8022CE78): the "MCG" effect type, split from the old u_80226DE8 range
// (0x80226DE8-0x8022EC64, five files). Boundary evidence:
// - .data: the type descriptor 0x803BD1C8 lists reset 0x8022BA30, update 0x8022BAA8, query 0x8022BCB8,
//   msg 0x8022BF94, destroy 0x8022CC64 and create 0x8022CCE4: exactly this range.
// - .sdata2: own pool 0x804D9720-0x804D9758 (0.0f at 0x804D9728 and the int-to-float double 0x804D9730 duplicate
//   the previous file's 0x804D96F0 / 0x804D9710 and the next file's 0x804D9760).
// - .rodata: pool 0x80349CC8-0x80349D18, the ghost-action name table (POSSESS..SCAN) followed by "MCG".
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/effect.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
}
int Fn800F8A98(u32);

void* VAlloc(int size);
void Fn800F840C(int emitter, int a, int b);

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
// TODO (not drafted yet, 0xCD0 bytes at 0x8022BF94)
// fn_8022BF94

struct McgDef {
    u8 pad00[0x4];
    int unk04;
    int unk08;
    u8 pad0C[0x10];
    int drain;          // 0x1C
    u8 pad20[0x30];
    float recoilRate;   // 0x50
    u8 pad54[0x10];
    int unk64;
    int unk68;
};

struct Mcg {
    int unk00;
    float unk04;
    float unk08;
    float unk0C;
    float unk10;
    float unk14;
    int emitter;
    McgDef* def;
    int unk20;
    int unk24;
    float unk28;
    float unk2C;
    int unk30;
    void* unk34;
    void* unk38;
    int arg;            // 0x3C
    u8 pad40[0x64];
};

extern EffectType gMcgType;  // the "MCG" type descriptor

extern "C" {
int fn_800F7D28(int emitter, int id);
void fn_800F825C(int emitter, int id, int count);
void fn_8015A10C(void* p);
void fn_8016EEF4(int handle);
void fn_800F86A0(int emitter);
}
struct Player;
void PlayerAnimOffUpdate(Player* p, float dt);
int SendMsg(int to, int msg, void* data);
void VFree(void* p);

struct MsgResult {
    void* p;
    char pad[0x1C];
};

void McgReset(EffectObj* obj) {
    Mcg* g = (Mcg*)obj->data;

    g->unk00 = 0;
    if (g->unk34 != 0) {
        fn_8015A10C(g->unk34);
        g->unk34 = 0;
    }
    if (g->unk38 != 0) {
        fn_8015A10C(g->unk38);
        g->unk38 = 0;
    }
    if (g->unk30 != -1) {
        fn_8016EEF4(g->unk30);
        g->unk30 = -1;
    }
}

void McgUpdate(EffectObj* obj, float dt) {
    Mcg* g = (Mcg*)obj->data;
    McgDef* def = g->def;
    int ammo = fn_800F7D28(g->emitter, g->unk24);

    if (g->unk00 == 1) {
        if (g->unk28 < 3000.0f && ammo > 0) {
            g->unk28 += dt;
            fn_800F825C(g->emitter, g->unk24, (int)(0.1f * dt));
            if (fn_800F7D28(g->emitter, g->unk24) < 1) {
                Fn800F840C(g->emitter, g->unk24, 1);
            }
            g->unk04 = 0.0f;
            g->unk20 = 0;
        } else {
            g->unk04 += dt;
        }
    }
    if (g->unk0C > 0.0f) {
        g->unk0C -= 0.001f * dt * def->drain;
        g->unk0C = g->unk0C > 0.0f ? g->unk0C : 0.0f;
    }
    g->unk14 -= dt;
    g->unk14 = g->unk14 > 0.0f ? g->unk14 : 0.0f;
    if (g->unk10 > 0.0f && 0.0f == g->unk14) {
        float step = def->recoilRate * dt;
        if (step <= 0.0f) {
            g->unk10 = 0.0f;
        }
        if (g->unk10 > step) {
            if (((g->arg >> 24) & 0xFF) == 2) {
                MsgResult q;
                SendMsg(g->arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.p, -step);
            }
            g->unk10 -= step;
        } else {
            if (((g->arg >> 24) & 0xFF) == 2) {
                MsgResult q;
                SendMsg(g->arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.p, -g->unk10);
            }
            g->unk10 = 0.0f;
        }
    }
}

u32 McgQuery(EffectObj* obj, int msg) {
    Mcg* g = (Mcg*)obj->data;
    McgDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, g->unk24)) {
            return 0x04A3E183;
        }
        if (fn_800F7D28(obj->emitter, def->unk04)) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x0D19E338:
        if (g->unk00 == 1) {
            return 0x04A3E183;
        }
        return 0x3DA260F7;
    case 0xE6B71BCC:
        if (def->unk08 == fn_800F7D28(g->emitter, g->unk24)) {
            return 0x4848CA1E;
        }
        if (fn_800F7D28(obj->emitter, def->unk04)) {
            return 0x04A3E183;
        }
        return 0x11D2C025;
    case 0xF829DB93:
    case 0x42E50A3D:
        if (fn_800F7D28(g->emitter, def->unk64)) {
            return 0x04A3E183;
        }
        if (fn_800F7D28(obj->emitter, def->unk64)) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x9791AF51:
        if (g->unk00 == 2) {
            return 0x04A3E183;
        }
        return 0x3DA260F7;
    case 0x968CBE3D:
        if (def->unk68 == fn_800F7D28(g->emitter, def->unk64)) {
            return 0x4848CA1E;
        }
        if (fn_800F7D28(obj->emitter, def->unk64)) {
            return 0x04A3E183;
        }
        return 0x11D2C025;
    case 0x6FAB23FE: {
        float t;

        if (g->unk00 != 1 && g->unk00 != 2) {
            return 0x3DA260F7;
        }
        if (g->unk00 == 1) {
            t = g->unk28 / 3000.0f;
        } else {
            t = g->unk2C / 3000.0f;
        }
        if (t < 0.5f) {
            return 0x7183F329;
        }
        if (t < 1.0f) {
            return 0x7183F5A1;
        }
        return 0xBEF8884D;
    }
    }
    return 0x3DA260F7;
}

void McgDestroy(EffectObj* obj) {
    Mcg* g = (Mcg*)obj->data;

    if (g->unk34 != 0) {
        fn_8015A10C(g->unk34);
        g->unk34 = 0;
    }
    if (g->unk38 != 0) {
        fn_8015A10C(g->unk38);
        g->unk38 = 0;
    }
    if (g->unk30 != -1) {
        fn_8016EEF4(g->unk30);
        g->unk30 = -1;
    }
    fn_800F86A0(g->emitter);
    VFree(g);
}

void* McgCreate(int a, int id) {
    EffectType* type = &gMcgType;
    Mcg* g;

    EffectTypeHash(type);
    g = (Mcg*)VAlloc(sizeof(Mcg));
    memset(g, 0, sizeof(Mcg));
    if (g == 0) {
        return 0;
    }
    g->def = (McgDef*)fn_800EB21C(id);
    g->unk24 = Fn800F8A98(0xB1F8B047);
    g->unk28 = 0.0f;
    g->unk2C = 0.0f;
    g->unk34 = 0;
    g->unk38 = 0;
    g->unk04 = 0.0f;
    g->unk08 = 0.0f;
    g->unk30 = -1;
    g->unk0C = 0.0f;
    g->unk10 = 0.0f;
    g->unk14 = 0.0f;
    g->unk20 = 1;
    g->unk00 = 0;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    Fn800F840C(g->emitter, g->unk24, g->def->unk08);
    Fn800F840C(g->emitter, g->def->unk04, 1);
    Fn800F840C(g->emitter, g->def->unk64, 1);
    return g;
}

