// u_802D2448.cpp (0x802D2448-0x802D2DD0): the "STATUE BEAM" effect type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .rodata pool 0x8034C1D0 (sActionNames header strings +
// "STATUE BEAM"); no .sdata2; descriptor gStatueBeamType (0x803C5380) whose callbacks are exactly 0x802D2448-0x802D2C78
// (reverse descriptor order, ending with StatueBeamCreate).

#include <dolphin/types.h>
#include <string.h>
#include "game/string.h"
#include "game/msg.h"
#include "game/effect.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_800F8AF4(int id);
int fn_800F7D28(int emitter, int id);
void fn_800F86A0(int emitter);
void fn_800F825C(int emitter, int id, int count);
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

struct StatueBeamDef {
    u8 pad00[0x4];
    int unk04;      // 0x04: ammo id
    int unk08;      // 0x08: ammo maximum
    u8 pad0C[0x58];
    int unk64;      // 0x64: second ammo id
    int unk68;      // 0x68
    float speed;    // 0x6C
    float unk70;    // 0x70
    u8 pad74[0x1C];
    void* fx;       // 0x90
    u8 pad94[0x4];
    int model;      // 0x98
    u8 pad9C[0x20];
    int hud;        // 0xBC
};

struct StatueBeam {
    int unk00;              // 0x00: 1 while the beam is held
    int emitter;            // 0x04
    int unk08;              // 0x08
    StatueBeamDef* def;     // 0x0C
    int unk10;              // 0x10
    int arg;                // 0x14
    u8 pad18[0x4];
    u8 shot[0x60];          // 0x1C: copy of the last shot payload
    int unk7C;              // 0x7C
};

struct StatueBeamHit {
    u8 pad00[0x30];
    float x, y, z;          // 0x30
};

struct StatueBeamShotInfo {
    StatueBeamHit* hit;     // 0x00
    float speed;            // 0x04
    float unk8;             // 0x08
    int unkC;               // 0x0C
    int charge;             // 0x10
    int unk14;              // 0x14
    int unk18;              // 0x18
    int unk1C;              // 0x1C
    int unk20;              // 0x20
};

void StatueBeamReset(EffectObj* obj);
void StatueBeamUpdate(EffectObj* obj, float dt);
u32 StatueBeamQuery(EffectObj* obj, int msg);
int StatueBeamMsg(EffectObj* obj, int msg, int arg, void* data, float dt);
void StatueBeamDestroy(EffectObj* obj);
void* StatueBeamCreate(int a, int id);

EffectType gStatueBeamType = {
    "STATUE BEAM", 0, {0, 0, 0}, StatueBeamCreate, StatueBeamDestroy, StatueBeamMsg, StatueBeamQuery,
    StatueBeamUpdate, StatueBeamReset, 0,
};

void StatueBeamReset(EffectObj* obj) { ((StatueBeam*)obj->data)->unk00 = 0; }

void StatueBeamUpdate(EffectObj* obj, float dt) {}

u32 StatueBeamQuery(EffectObj* obj, int msg) {
    StatueBeam* g = (StatueBeam*)obj->data;
    StatueBeamDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, g->unk08) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->unk04) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0xF829DB93:
    case 0x42E50A3D:
        if (fn_800F7D28(g->emitter, def->unk64) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->unk64) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0x9791AF51:
    case 0x0D19E338:
        if (g->unk00 == 1)
            return 0x04A3E183;
        return 0x3DA260F7;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        if (def->unk08 == fn_800F7D28(g->emitter, g->unk08))
            return 0x4848CA1E;
        if (fn_800F7D28(obj->emitter, def->unk04) != 0)
            return 0x04A3E183;
        return 0x11D2C025;
    }
    return 0x3DA260F7;
}

int StatueBeamMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    StatueBeam* g = (StatueBeam*)obj->data;
    StatueBeamDef* def = g->def;
    int busy = Fn80175D60(arg);

    g->arg = arg;
    switch (msg) {
    case 0x0020EE36:
        if (g->unk00 == 1) {
            memcpy(g->shot, data, sizeof(g->shot));
        } else {
            int pos[3];
            StatueBeamShotInfo info;
            float* p;
            void* fx;

            if (!fn_800F7D28(g->emitter, def->unk04)) {
                return 0;
            }
            info.hit = (StatueBeamHit*)data;
            info.speed = def->speed;
            info.unk8 = def->unk70;
            info.unkC = 0;
            info.charge = 0;
            Fn800F7F5C(g->emitter, def->unk04, 0x14967, arg, &info, dt);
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
        return 1;
    case 0x96224FCC:
        if (g->unk00 != 1) {
            g->unk00 = 1;
        }
        memcpy(g->shot, data, sizeof(g->shot));
        return 1;
    case 0x0D19E338:
        g->unk00 = 0;
        return 1;
    case 0xF829DB93:
        if (g->unk00 == 1) {
            memcpy(g->shot, data, sizeof(g->shot));
            g->arg = arg;
        } else {
            int pos[3];
            StatueBeamShotInfo info;
            float* p;
            void* fx;

            if (!fn_800F7D28(g->emitter, def->unk64)) {
                return 0;
            }
            info.hit = (StatueBeamHit*)data;
            info.speed = def->speed;
            info.unk8 = def->unk70;
            info.unkC = 0;
            info.charge = 0;
            Fn800F7F5C(g->emitter, def->unk64, 0x14967, arg, &info, dt);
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
        return 1;
    case 0x42E50A3D:
        if (g->unk00 != 1) {
            g->unk00 = 1;
        }
        memcpy(g->shot, data, sizeof(g->shot));
        g->arg = arg;
        return 1;
    case 0x24725EAA:
        memcpy(g->shot, data, sizeof(g->shot));
        g->arg = arg;
        return 1;
    case 0x9791AF51:
        g->unk00 = 0;
        return 1;
    case 0xE6B71BCC: {
        int n;
        int m;
        int r;

        n = fn_800F7D28(g->emitter, def->unk04);
        if (n == def->unk08) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->unk04);
        if (m == 0) {
            return 0;
        }
        n = (m < def->unk08 - n) ? m : def->unk08 - n;
        {
            QueryMsg q;
            q.hash = 0x5A32795A;
            *(int*)&q.result = 0;
            q.unk8 = 0;
            SendMsg(arg, 0x41E, &q);
            r = *(int*)&q.result;
        }
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk04, n);
        }
        Fn800F840C(g->emitter, def->unk04, n);
        return 1;
    }
    case 0x315A1A7F:
        memcpy(g->shot, data, sizeof(g->shot));
        return 1;
    case 0xE452286F:
    case 0x141109BD: {
        short tex;
        short model;

        tex = AssetFind(0xF2E2BEB8, 0x2184AD04);
        if ((int)data == 1) {
            TextureLoad(&tex, 1);
        } else {
            fn_8000F550(&tex, 1);
        }
        model = def->model;
        tex = AssetFind(0xF2E2BEB8, 0x5F678088);
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
            TextureLoad(&tex, 1);
        } else {
            ModelFreeIds(&model, 1);
            fn_8000F550(&tex, 1);
        }
        return 1;
    }
    case 0x0B59E861:
        if (busy == 0) {
            int player = PlayerGetPossessor(arg);
            int a = fn_800F7D28(obj->emitter, def->unk04);
            int b = fn_800F7D28(g->emitter, def->unk04);

            fn_80163824(player, 0x878DC2AD, a, b, def->unk08);
            fn_80163854(player, player + 0x1508, def->hud);
        }
        return 1;
    case 0x7FAB1247:
        g->unk10 = 1;
        return 1;
    }
    return 0;
}

void StatueBeamDestroy(EffectObj* obj) {
    StatueBeam* g = (StatueBeam*)obj->data;
    fn_800F86A0(g->emitter);
    VFree(g);
}

void* StatueBeamCreate(int a, int id) {
    EffectType* type = &gStatueBeamType;
    StatueBeam* g;

    EffectTypeHash(type);
    g = (StatueBeam*)VAlloc(sizeof(StatueBeam));
    memset(g, 0, sizeof(StatueBeam));
    if (g == 0) {
        return 0;
    }
    g->def = (StatueBeamDef*)fn_800EB21C(id);
    g->unk00 = 0;
    g->unk7C = fn_800F8AF4(id);
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    Fn800F840C(g->emitter, g->unk08, g->def->unk08);
    Fn800F840C(g->emitter, g->def->unk04, g->def->unk08);
    Fn800F840C(g->emitter, g->def->unk64, g->def->unk68);
    return g;
}
