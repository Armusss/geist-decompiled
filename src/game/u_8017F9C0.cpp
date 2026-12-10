// u_8017F9C0.cpp (0x8017F9C0-0x80180868): the "Hydragun" effect type (two beam modes; state 1 uses ammo id 1, state 2 id 2).
// Descriptor gHydragunType (0x803A8538) lists HydragunReset..HydragunCreate (callbacks in reverse descriptor order);
// fn_80180868 after it belongs to behaviour 0x803A8568. Own .rodata 0x80346F98 (action-name table + "Hydragun"),
// own .sdata2 0x804D8298-0x804D82B0. Names are descriptive guesses.

#include <dolphin/types.h>
#include <string.h>
#include "game/string.h"
#include "game/msg.h"
#include "game/effect.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_800F7994(int, u32);
int fn_800F7D28(int emitter, int id);
void fn_800F86A0(int emitter);
int SendMsg(int to, int msg, void* data);
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
int FxStart(void* fx, int a, int b);
void fn_8000F550(short* ids, int count);
void fn_80163824(int player, u32 id, int a, int b, int c);
void fn_80163854(int player, int a, int b);
}

void* VAlloc(int size);
void VFree(void* p);
void Fn800F840C(int emitter, int a, int b);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
unsigned long Fn80175D60(unsigned long arg);
int PlayerGetPossessor(int arg);
int AssetFind(u32 table, u32 key);
void TextureLoad(short* ids, int count);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
struct Player;
void PlayerAnimOffUpdate(Player* p, float dt);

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
struct HydragunDef {
    u8 pad00[0x4];
    int id;             // 0x04: ammo id
    int max;            // 0x08: ammo maximum
    float speed;        // 0x0C
    u8 pad10[0x4];
    int unk14;          // 0x14
    int chargeAdd;      // 0x18
    int decay;          // 0x1C
    int chargeMax;      // 0x20
    u8 pad24[0xC];
    void* fx;           // 0x30
    u8 pad34[0x14];
    int model;          // 0x48
    float animA;        // 0x4C
    float rate;         // 0x50
    u8 pad54[0x10];
    int id2;            // 0x64: second ammo id
    int max2;           // 0x68
    float speed2;       // 0x6C
    float unk70;        // 0x70
    int unk74;          // 0x74
    int chargeAdd2;     // 0x78
    u8 pad7C[0x4];
    int chargeMax2;     // 0x80
    u8 pad84[0xC];
    void* fx2;          // 0x90
    u8 pad94[0x8];
    float animB;        // 0x9C
    u8 padA0[0x1C];
    int hud;            // 0xBC
};

struct Hydragun {
    int state;          // 0x00: 0 idle, 1 first beam, 2 second beam
    float timer;        // 0x04
    float duration;     // 0x08
    float charge;       // 0x0C
    float unk10;        // 0x10
    float unk14;        // 0x14
    int emitter;        // 0x18
    HydragunDef* def;   // 0x1C
    int arg;            // 0x20
    u8 pad24[0x4];
    u8 shot[0x60];      // 0x28: copy of the last shot payload
    int unk88;          // 0x88
    int unk8C;          // 0x8C
    int hud;            // 0x90
    int busy;           // 0x94
};

struct HydragunHit {
    u8 pad00[0x30];
    float x, y, z;      // 0x30
};

struct HydragunShotInfo {
    HydragunHit* hit;   // 0x00
    float speed;        // 0x04
    float unk8;         // 0x08
    int unkC;           // 0x0C
    int charge;         // 0x10
    int pad14[4];
};

inline float Max(float a, float b) { return a > b ? a : b; }
inline float Min(float a, float b) { return a < b ? a : b; }

void HydragunReset(EffectObj* obj);
void HydragunUpdate(EffectObj* obj, float dt);
u32 HydragunQuery(EffectObj* obj, int msg);
int HydragunMsg(EffectObj* obj, int msg, int arg, void* data, float dt);
void HydragunDestroy(EffectObj* obj);
void* HydragunCreate(int a, int id);

EffectType gHydragunType = {
    "Hydragun", 0, {0, 0, 0}, HydragunCreate, HydragunDestroy, HydragunMsg, HydragunQuery,
    HydragunUpdate, HydragunReset, 0,
};

void HydragunReset(EffectObj* obj) {
    Hydragun* g = (Hydragun*)obj->data;

    g->state = 0;
    g->timer = 0.0f;
}

void HydragunUpdate(EffectObj* obj, float dt) {
    Hydragun* g = (Hydragun*)obj->data;
    HydragunDef* def = g->def;
    MsgResult m1;
    MsgResult m2;

    g->busy = 0;
    if (g->state == 1) {
        g->timer -= dt;
        while (g->timer <= 0.0f) {
            int pos[3];
            HydragunShotInfo info;
            float* p;
            void* fx;

            g->timer += g->duration;
            if (!fn_800F7D28(g->emitter, def->id)) {
                return;
            }
            info.hit = (HydragunHit*)g->shot;
            info.speed = def->speed;
            info.unkC = def->unk14;
            info.charge = g->charge;
            Fn800F7F5C(g->emitter, def->id, 0x14967, g->arg, &info, dt);
            fx = def->fx;
            p = &info.hit->x;
            if (p) {
                pos[0] = p[0];
                pos[1] = p[1];
                pos[2] = p[2];
                fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
            } else {
                FxStart(fx, 0, 0);
            }
        }
    } else if (g->state == 2) {
        g->timer -= dt;
        while (g->timer <= 0.0f) {
            int pos[3];
            HydragunShotInfo info;
            float* p;
            void* fx;

            g->timer += g->duration;
            if (!fn_800F7D28(g->emitter, def->id2)) {
                return;
            }
            info.hit = (HydragunHit*)g->shot;
            info.speed = def->speed2;
            info.unkC = def->unk14;
            info.charge = g->charge;
            Fn800F7F5C(g->emitter, def->id2, 0x14967, g->arg, &info, dt);
            fx = def->fx2;
            p = &info.hit->x;
            if (p) {
                pos[0] = p[0];
                pos[1] = p[1];
                pos[2] = p[2];
                fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
            } else {
                FxStart(fx, 0, 0);
            }
        }
    }
    if (g->charge > 0.0f) {
        g->charge -= 0.001f * dt * (float)def->decay;
        g->charge = Max(g->charge, 0.0f);
    }
    g->unk14 -= dt;
    g->unk14 = Max(g->unk14, 0.0f);
    if (g->unk10 > 0.0f && g->unk14 == 0.0f) {
        float step = def->rate * dt;

        if (step <= 0.0f) {
            g->unk10 = 0.0f;
        }
        if (g->unk10 > step) {
            if (((g->arg >> 24) & 0xFF) == 2) {
                SendMsg(g->arg, 0x400, &m1);
                PlayerAnimOffUpdate((Player*)m1.p, -step);
            }
            g->unk10 -= step;
        } else {
            if (((g->arg >> 24) & 0xFF) == 2) {
                SendMsg(g->arg, 0x400, &m2);
                PlayerAnimOffUpdate((Player*)m2.p, -g->unk10);
            }
            g->unk10 = 0.0f;
        }
    }
}

u32 HydragunQuery(EffectObj* obj, int msg) {
    Hydragun* g = (Hydragun*)obj->data;
    HydragunDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, def->id) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->id) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0xF829DB93:
    case 0x42E50A3D:
        if (fn_800F7D28(g->emitter, def->id2) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->id2) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0x0D19E338:
        if (g->state == 1)
            return 0x04A3E183;
        return 0x3DA260F7;
    case 0x9791AF51:
        if (g->state == 2)
            return 0x04A3E183;
        return 0x3DA260F7;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        return 0x3DA260F7;
    }
    return 0x3DA260F7;
}

int HydragunMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Hydragun* g = (Hydragun*)obj->data;
    HydragunDef* def = g->def;
    int busy = Fn80175D60(arg);
    MsgResult q1;
    MsgResult q2;

    switch (msg) {
    case 0x0020EE36:
        if (g->state == 1) {
            memcpy(g->shot, data, sizeof(g->shot));
            g->arg = arg;
        } else {
            HydragunShotInfo info;
            int pos[3];
            float* p;
            void* fx;

            if (!fn_800F7D28(g->emitter, def->id)) {
                return 0;
            }
            g->charge += def->chargeAdd;
            g->charge = Min(g->charge, def->chargeMax);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q1);
                PlayerAnimOffUpdate((Player*)q1.p, def->animA);
                g->unk10 += def->animA;
                g->unk14 = 300.0f;
            }
            info.hit = (HydragunHit*)data;
            info.speed = def->speed;
            info.unkC = def->unk14;
            info.charge = g->charge;
            Fn800F7F5C(g->emitter, def->id, 0x14967, arg, &info, dt);
            g->busy = 1;
            fx = def->fx;
            p = &info.hit->x;
            if (p) {
                pos[0] = p[0];
                pos[1] = p[1];
                pos[2] = p[2];
                fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
            } else {
                FxStart(fx, 0, 0);
            }
            {
                QueryMsg r;
                r.hash = 0x5A32795A;
                *(int*)&r.result = 0;
                r.unk8 = 0;
                SendMsg(arg, 0x41E, &r);
            }
        }
        return 1;
    case 0x96224FCC:
        if (g->state != 1) {
            g->state = 1;
            g->timer = g->duration;
        }
        memcpy(g->shot, data, sizeof(g->shot));
        g->arg = arg;
        return 1;
    case 0x315A1A7F:
        memcpy(g->shot, data, sizeof(g->shot));
        g->arg = arg;
        return 1;
    case 0x0D19E338:
        g->state = 0;
        return 1;
    case 0xF829DB93:
        if (g->state == 2) {
            memcpy(g->shot, data, sizeof(g->shot));
            g->arg = arg;
        } else {
            HydragunShotInfo info;
            int pos[3];
            float* p;
            void* fx;

            if (!fn_800F7D28(g->emitter, def->id2)) {
                return 0;
            }
            g->charge += def->chargeAdd2;
            g->charge = Min(g->charge, def->chargeMax2);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q2);
                PlayerAnimOffUpdate((Player*)q2.p, def->animB);
                g->unk10 += def->animB;
                g->unk14 = 300.0f;
            }
            info.hit = (HydragunHit*)data;
            info.speed = def->speed2;
            info.unkC = def->unk74;
            info.charge = g->charge;
            info.unk8 = def->unk70;
            Fn800F7F5C(g->emitter, def->id2, 0x14967, arg, &info, dt);
            fx = def->fx2;
            p = &info.hit->x;
            if (p) {
                pos[0] = p[0];
                pos[1] = p[1];
                pos[2] = p[2];
                fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
            } else {
                FxStart(fx, 0, 0);
            }
            {
                QueryMsg r;
                r.hash = 0x5A32795A;
                *(int*)&r.result = 0;
                r.unk8 = 0;
                SendMsg(arg, 0x41E, &r);
            }
        }
        return 1;
    case 0x42E50A3D:
        if (g->state != 2) {
            g->state = 2;
            g->timer = g->duration;
        }
        memcpy(g->shot, data, sizeof(g->shot));
        g->arg = arg;
        return 1;
    case 0x9791AF51:
        g->state = 0;
        return 1;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        g->busy = 1;
        return 1;
    case 0x8FDD7599:
    case 0xBC78F550:
        g->busy = 1;
        return 1;
    case 0x0B59E861:
        if (busy == 0) {
            int player = PlayerGetPossessor(arg);
            int a = fn_800F7D28(obj->emitter, def->id);
            int b = fn_800F7D28(g->emitter, def->id);

            fn_80163824(player, 0x878DC2AD, a, b, def->max);
            fn_80163854(player, player + 0x1508, g->hud);
        }
        return 1;
    case 0x7FAB1247:
        g->busy = 1;
        return 1;
    case 0xE452286F: {
        int player = PlayerGetPossessor(arg);

        fn_80163854(player, player + 0x1508, def->hud);
    }
    case 0x141109BD: {
        short model;
        short tex;

        model = def->model;
        tex = AssetFind(0xF2E2BEB8, 0x5F678088);
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
            TextureLoad(&tex, 1);
        } else {
            ModelFreeIds(&model, 1);
            fn_8000F550(&tex, 1);
        }
    }
    }
    return 0;
}

void HydragunDestroy(EffectObj* obj) {
    Hydragun* g = (Hydragun*)obj->data;

    fn_800F86A0(g->emitter);
    VFree(g);
}

void* HydragunCreate(int a, int id) {
    EffectType* type = &gHydragunType;
    Hydragun* g;

    EffectTypeHash(type);
    g = (Hydragun*)VAlloc(sizeof(Hydragun));
    memset(g, 0, sizeof(Hydragun));
    if (g == 0) {
        return 0;
    }
    g->def = (HydragunDef*)fn_800EB21C(id);
    g->hud = fn_800F7994(id, 0x643EF0EF);
    g->unk88 = fn_800F7994(id, 0xAB2B652C);
    g->unk8C = fn_800F7994(id, 0x353C185E);
    g->state = 0;
    g->timer = 0.0f;
    g->duration = 200.0f;
    g->busy = 1;
    g->charge = 0.0f;
    g->unk10 = 0.0f;
    g->unk14 = 0.0f;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    Fn800F840C(g->emitter, g->def->id, g->def->max);
    Fn800F840C(g->emitter, g->def->id2, g->def->max2);
    return g;
}
