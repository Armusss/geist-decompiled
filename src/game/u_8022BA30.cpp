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
#include "game/msg.h"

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

struct McgDef {
    u8 pad00[0x4];
    int unk04;          // gun ammo id
    int unk08;          // gun ammo max
    float speed;        // 0x0C
    u8 pad10[4];
    int unk14;
    int charge;         // 0x18
    int drain;          // 0x1C
    int maxCharge;      // 0x20
    u8 pad24[4];
    int unk28;
    int unk2C;
    void* fx;           // 0x30
    u8 pad34[0x8];
    void* hitFx;        // 0x3C
    u8 pad40[0x8];
    int model;          // 0x48
    float recoil;       // 0x4C
    float recoilRate;   // 0x50
    u8 pad54[0x10];
    int unk64;          // grenade ammo id
    int unk68;          // grenade ammo max
    u8 pad6C[4];
    float unk70;
    u8 pad74[0x1C];
    void* fx2;          // 0x90
    void* hitFx2;       // 0x94
    u8 pad98[4];
    float recoil2;      // 0x9C
    u8 padA0[0x1C];
    int hud;            // 0xBC
};

struct GunShot {
    u8 pad00[0x30];
    float x, y, z;
    u8 pad3C[0x60 - 0x3C];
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
    int unk40;
    GunShot shot;       // 0x44
};

extern EffectType gMcgType;  // the "MCG" type descriptor

extern "C" {
int fn_800F7D28(int emitter, int id);
void fn_800F825C(int emitter, int id, int count);
void fn_8015A10C(void* p);
void fn_8016EEF4(int handle);
void fn_800F86A0(int emitter);
int SendMsg(int to, int msg, void* data);
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
void fn_8016EDD8(int handle, int* pos);
int FxStart(void* fx, int a, int b);
int fn_8015A570(float a, float b, u8 p3, u8 p4, u8 p5, u8 p6, u8 p7, u8 p8, u8 p9, u8 p10, int p11, int p12);
int fn_8015A78C(u8 p1, u8 p2, u8 p3, u8 p4, u8 p5, u8 p6, u8 p7, u8 p8);
void fn_8015A4AC(float a, float b, void* dst, void* src, int active, int arg, void* vec);
int fn_800B4C50(float value, float radius, float* pos, int actor, int p5, int p6);
void fn_8013EB40(u32 key, void* out);
int fn_800F8AF4(int id);
void fn_8000F550(short* ids, int count);
}
int Fn80175D60(unsigned long arg);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
int AssetFind(u32 table, u32 key);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void TextureLoad(short* ids, int count);
void GhostShotDrawSprite(int tex, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a, float u0, float v0, float u1,
                         float v1);
extern u8 lbl_804D3470[2][4];  // bar colours (the second set when the bar is full)
struct Player;
void PlayerAnimOffUpdate(Player* p, float dt);
void VFree(void* p);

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

inline float Min(float a, float b) { return a < b ? a : b; }

struct McgShotInfo {
    GunShot* hit;
    float speed;
    float unk8;
    int unkC;
    int charge;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
};

struct McgHudRect {
    int x, y, w, h;
    u8 r, g, b, a;
};

struct McgHudMsg {
    u8 pad00[0x84];
    int hud;            // 0x84
};

inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

inline int FxStartAt(void* fx, float* p, int* pos) {
    int h;
    if (p) {
        pos[0] = p[0];
        pos[1] = p[1];
        pos[2] = p[2];
        h = fn_8016F120(fx, pos);
        fn_8016F118(h, 0, 100000);
    } else {
        h = FxStart(fx, 0, 0);
    }
    return h;
}

int McgMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Mcg* g = (Mcg*)obj->data;
    McgDef* def = g->def;
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x0020EE36:
        if (g->unk00 == 1) {
            memcpy(&g->shot, *(GunShot**)data, 0x60);
            g->arg = arg;
        } else {
            McgShotInfo info;
            MsgResult q;

            g->unk20 = 1;
            g->unk0C += def->charge;
            g->unk0C = Min(g->unk0C, def->maxCharge);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.p, def->recoil);
                g->unk10 += def->recoil;
                g->unk14 = 300.0f;
            }
            info.hit = *(GunShot**)data;
            info.speed = def->speed;
            info.unkC = def->unk14;
            info.charge = g->unk0C;
            info.unk18 = def->unk28;
            info.unk1C = def->unk2C;
            Fn800F7F5C(g->emitter, def->unk04, 0x14967, arg, &info, dt);
            g->unk04 = 0.0f;
        }
        return 1;
    case 0x96224FCC: {
        int pos[3];

        if (g->unk00 != 1) {
            g->unk00 = 1;
            g->unk28 = 0.0f;
        }
        memcpy(&g->shot, *(GunShot**)data, 0x60);
        g->arg = arg;
        if (g->unk34 == 0) {
            g->unk34 = (void*)fn_8015A570(2.22f, 1.0f, 0x77, 0x39, 0xF0, 0xFF, 0x77, 0x39, 0xF0, 0, 1, def->model);
            fn_8015A4AC(0.001f * g->unk28, 0.0f, g->unk34, &g->shot, 0, 0, 0);
        }
        if (g->unk30 != -1) {
            fn_8016EEF4(g->unk30);
            g->unk30 = -1;
        }
        pos[0] = g->shot.x;
        pos[1] = g->shot.y;
        pos[2] = g->shot.z;
        g->unk30 = fn_8016F120(def->fx, pos);
        return 1;
    }
    case 0x315A1A7F: {
        int pos[3];

        memcpy(&g->shot, *(GunShot**)data, 0x60);
        g->arg = arg;
        if (g->unk34 != 0) {
            g->unk20 = 1;
            fn_8015A4AC(0.001f * g->unk28, 0.0f, g->unk34, &g->shot, 0, 0, 0);
            if (((arg >> 24) & 0xFF) == 2) {
                fn_800B4C50(101.0f, 32000.0f, &g->shot.x, arg, 1, 0);
            }
        }
        if (g->unk30 != -1) {
            pos[0] = g->shot.x;
            pos[1] = g->shot.y;
            pos[2] = g->shot.z;
            fn_8016EDD8(g->unk30, pos);
        }
        return 1;
    }
    case 0x0D19E338:
        g->unk00 = 0;
        if (g->unk34 != 0) {
            fn_8015A10C(g->unk34);
            g->unk34 = 0;
        }
        fn_8016EEF4(g->unk30);
        g->unk30 = -1;
        return 1;
    case 0xE6B71BCC: {
        int n;
        int m;
        int r;

        g->unk20 = 1;
        n = fn_800F7D28(g->emitter, def->unk04);
        if (n == def->unk08) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->unk04);
        if (m == 0) {
            return 0;
        }
        int take = m < 1 ? m : 1;
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk04, take);
        }
        Fn800F840C(g->emitter, g->unk24, def->unk08 - n);
        return 1;
    }
    case 0xF829DB93: {
        int ret = 1;

        if (g->unk00 == 2) {
            memcpy(&g->shot, *(GunShot**)data, 0x60);
            g->arg = arg;
        } else {
            McgShotInfo info;
            MsgResult q;
            int pos[3];
            void* fx;

            g->unk20 = 1;
            if (!fn_800F7D28(g->emitter, def->unk64)) {
                return 0;
            }
            g->unk0C += def->charge;
            g->unk0C = Min(g->unk0C, def->maxCharge);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.p, def->recoil2);
                g->unk10 += def->recoil2;
                g->unk14 = 300.0f;
            }
            info.hit = *(GunShot**)data;
            info.speed = ((float*)data)[1];
            info.unk8 = def->unk70;
            info.unkC = def->unk14;
            info.charge = g->unk0C;
            ret = Fn800F7F5C(g->emitter, def->unk64, 0x14967, arg, &info, dt);
            if (g->unk30 == -1) {
                fn_8016EEF4(g->unk30);
                g->unk30 = -1;
            }
            fx = def->fx2;
            g->unk30 = FxStartAt(fx, &info.hit->x, pos);
        }
        return ret;
    }
    case 0x42E50A3D: {
        int pos[3];

        if (g->unk00 != 2) {
            g->unk00 = 2;
            g->unk2C = 0.0f;
        }
        memcpy(&g->shot, *(GunShot**)data, 0x60);
        g->arg = arg;
        if (g->unk38 == 0) {
            g->unk38 = (void*)fn_8015A78C(0xFC, 0x7F, 4, 0xFF, 0xFC, 0x7F, 4, 0);
            fn_8015A4AC(g->unk2C, 0.0f, g->unk38, &g->shot, 0, 0, 0);
        }
        if (g->unk30 != -1) {
            fn_8016EEF4(g->unk30);
            g->unk30 = -1;
        }
        pos[0] = g->shot.x;
        pos[1] = g->shot.y;
        pos[2] = g->shot.z;
        g->unk30 = fn_8016F120(def->fx2, pos);
        return 1;
    }
    case 0x24725EAA: {
        int pos[3];

        memcpy(&g->shot, *(GunShot**)data, 0x60);
        g->arg = arg;
        if (g->unk38 != 0) {
            g->unk20 = 1;
            fn_8015A4AC(g->unk2C, 0.0f, g->unk38, &g->shot, 0, 0, 0);
            if (((arg >> 24) & 0xFF) == 2) {
                fn_800B4C50(101.0f, 32000.0f, &g->shot.x, arg, 1, 0);
            }
        }
        if (g->unk30 != -1) {
            pos[0] = g->shot.x;
            pos[1] = g->shot.y;
            pos[2] = g->shot.z;
            fn_8016EDD8(g->unk30, pos);
        }
        return 1;
    }
    case 0x9791AF51:
        g->unk00 = 0;
        if (g->unk38 != 0) {
            fn_8015A10C(g->unk38);
            g->unk38 = 0;
        }
        if (g->unk30 != -1) {
            fn_8016EEF4(g->unk30);
            g->unk30 = -1;
        }
        return 1;
    case 0x968CBE3D: {
        int n;
        int m;
        int r;

        g->unk20 = 1;
        n = fn_800F7D28(g->emitter, def->unk64);
        if (n == def->unk68) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->unk64);
        if (m == 0) {
            return 0;
        }
        n = (m < def->unk68 - n) ? m : def->unk68 - n;
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk64, n);
        }
        Fn800F840C(g->emitter, def->unk64, n);
        return 1;
    }
    case 0x8FDD7599: {
        GunShot* hit;
        void* fx;
        int pos[3];

        hit = *(GunShot**)data;
        g->unk20 = 1;
        fx = def->hitFx;
        FxStartAt(fx, &hit->x, pos);
        return 1;
    }
    case 0xBC78F550: {
        GunShot* hit;
        void* fx;
        int pos[3];

        hit = *(GunShot**)data;
        g->unk20 = 1;
        fx = def->hitFx2;
        FxStartAt(fx, &hit->x, pos);
        return 1;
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
        return 1;
    }
    case 0x0B59E861: {
        int full = 0;
        McgHudRect rect;
        int n;

        if (busy != 0) {
            return 1;
        }
        ((McgHudMsg*)data)->hud = def->hud;
        fn_8013EB40(fn_800F8AF4(def->unk04), &rect);
        if (g->unk04 > 150.0f) {
            g->unk04 = 1.0f;
            full = 1;
        }
        if (0.0f == g->unk04) {
            full = 0;
        }
        n = fn_800F7D28(g->emitter, g->unk24) - 1;
        if (n < 0) {
            n = 0;
        }
        GhostShotDrawSprite(-3, rect.x, rect.y, rect.w, rect.h, lbl_804D3470[full][0], lbl_804D3470[full][1],
                            lbl_804D3470[full][2], rect.a, 1.0f, 0.125f, 1.0f, (float)n / (float)def->unk08);
        return 1;
    }
    }
    return 0;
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

