// u_80131E58.cpp (0x80131E58-0x80132EFC): the "Shotgun" type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345C68 (ghost action header + "Shotgun");
// descriptor gShotgunType whose callbacks are exactly 0x80131E58-0x80132ED8 (reverse order, GunWeaponReset
// last); .sdata2 0x804D79F0-0x804D7A08, .sbss 0x804D4CF8.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"
#include "game/effect.h"

extern "C" {
int fn_80175EF8();
int fn_800F7D28(int emitter, int id);
void fn_800F86A0(int emitter);
void fn_800F825C(int emitter, int id, int count);
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
void fn_8016EDD8(int handle, int* pos);
void fn_800E0E9C(int* out, int* in, int scale);
int FxStart(void* fx, int a, int b);
int fn_80019A04();
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
void fn_80163824(int player, u32 id, int a, int b, int c);
void fn_80163854(int player, int a, int b);
int SendMsg(int to, int msg, void* data);
}

struct Actor;
struct Player;

void VFree(void* p);
void GunNoOp80175D94(void* trail);
void GunNoOp80175D98(void* trail, float dt);
void GunNoOp80175DA0(void* trail);
void GunNoOp80175D9C(void* trail, float* pos, void* hit, int arg);
void GunNoOp80175DA4(void* trail);
void* VAlloc(int size);
void Fn800F840C(int emitter, int a, int b);
int Fn80175D60(unsigned long arg);
int PlayerGetPossessor(int arg);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
void ActorAim(int* out, const Actor* a, int b);
void PlayerAnimOffUpdate(Player* p, float dt);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};


inline float Min(float a, float b) { return a < b ? a : b; }

struct ShotgunShot {
    u8 pad00[0x30];
    float x, y, z;  // 0x30
    u8 pad3C[0x60 - 0x3C];
};

struct ShotgunDef {
    int unk00;
    int ammo;  // 0x04
    int unk08;  // ammo max
    float speed;  // 0x0C
    int unk10;
    int unk14;
    int charge;  // 0x18
    int drain;  // 0x1C
    int maxCharge;  // 0x20
    int unk24;
    int model;  // 0x28 (also read as unk28 by the shot info)
    int unk2C;
    void* fx;  // 0x30
    u8 pad34[0x38 - 0x34];
    void* fx38;
    void* fx3C;
    void* fx40;
    void* fx44;
    u8 pad48[0x4C - 0x48];
    float recoil;  // 0x4C
    float recoilRate;  // 0x50
    u8 pad54[0xBC - 0x54];
    int hud;  // 0xBC
};

struct Shotgun {
    int unk00;
    float unk04;
    float unk08;
    float unk0C;
    float unk10;
    float unk14;
    int emitter;  // 0x18
    ShotgunDef* def;  // 0x1C
    int unk20;
    int arg;  // 0x24
    int pad28;
    ShotgunShot shot;  // 0x2C
    int unk8C;
    int trail[0x9C / 4];  // 0x90: the empty (no-op) trail
};

struct ShotgunShotInfo {
    ShotgunShot* hit;
    float speed;
    float unk8;
    int unkC;
    int charge;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
};

struct Target {
    u8 pad[0x24];
    int x, y, z;
};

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

inline void GunTrack(int fx, int target) {
    MsgResult q;
    int pos[3];

    if (fx != -1 && target != -1 && SendMsg(target, 0x400, &q) && q.p) {
        ActorAim(pos, (Actor*)q.p, 1);
        fn_800E0E9C(pos, pos, 1000);
        pos[0] = pos[0] + ((Target*)q.p)->x;
        pos[1] = pos[1] + ((Target*)q.p)->y;
        pos[2] = pos[2] + ((Target*)q.p)->z;
        fn_8016EDD8(fx, pos);
    }
}

int GunWeaponReset();
void ShotgunReset(EffectObj* obj);
void ShotgunUpdate(EffectObj* obj, float dt);
u32 ShotgunQuery(EffectObj* obj, int msg);
void ShotgunDestroy(EffectObj* obj);

int ShotgunMsg(EffectObj* obj, int msg, int arg, void* data, float dt);
void* ShotgunCreate(int a, int id);

inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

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

int sShotgunHitTime;  // 0x804D4CF8: frame of the last shot effect

// The "Shotgun" type descriptor (0x803A0000).
EffectType gShotgunType = {
    "Shotgun", 0, {0, (int)GunWeaponReset, 0}, ShotgunCreate, ShotgunDestroy,
    ShotgunMsg, ShotgunQuery, ShotgunUpdate, ShotgunReset, 0,
};

void ShotgunReset(EffectObj* obj) { GunNoOp80175D94(((Shotgun*)obj->data)->trail); }

void ShotgunUpdate(EffectObj* obj, float dt) {
    Shotgun* g = (Shotgun*)obj->data;
    ShotgunDef* def = g->def;

    g->unk20 = 0;
    if (g->unk04 > 0.0f) {
        g->unk04 -= dt;
        if (g->unk04 < 0.0f) {
            g->unk04 = 0.0f;
        }
    }
    if (g->unk00 == 1 && 0.0f == g->unk04) {
        ShotgunShotInfo info;
        int pos[3];
        void* fx;

        if (!fn_800F7D28(g->emitter, def->ammo)) {
            return;
        }
        info.hit = &g->shot;
        info.speed = def->speed;
        info.unkC = def->unk14;
        info.charge = g->unk0C;
        info.unk18 = def->model;
        info.unk1C = def->unk2C;
        Fn800F7F5C(g->emitter, def->ammo, 0x14967, g->arg, &info, dt);
        fx = def->fx;
        g->unk8C = FxStartAt(fx, &info.hit->x, pos);
        fn_800F825C(g->emitter, def->ammo, 1);
        g->unk04 = g->unk08;
    }
    if (g->unk8C != -1) {
        GunTrack(g->unk8C, g->arg);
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
    GunNoOp80175D98(g->trail, dt);
}

u32 ShotgunQuery(EffectObj* obj, int msg) {
    Shotgun* g = (Shotgun*)obj->data;
    ShotgunDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
    case 0xF829DB93:
    case 0x42E50A3D:
        if (g->unk04 > 0.0f) {
            return 0x3DA260F7;
        }
        if (fn_800F7D28(g->emitter, def->ammo)) {
            return 0x04A3E183;
        }
        if (fn_800F7D28(obj->emitter, def->ammo)) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        if (def->unk08 == fn_800F7D28(g->emitter, def->ammo)) {
            return 0x4848CA1E;
        }
        if (fn_800F7D28(obj->emitter, def->ammo)) {
            return 0x04A3E183;
        }
        return 0x11D2C025;
    }
    return 0x3DA260F7;
}

int ShotgunMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Shotgun* g = (Shotgun*)obj->data;
    int kind;
    ShotgunDef* def = g->def;
    int busy = Fn80175D60(arg);

    g->arg = arg;
    switch (msg) {
    case 0x0020EE36:
    case 0xF829DB93: {
        ShotgunShotInfo info;
        MsgResult q;
        int posA[3];
        int posB[3];
        void* fx;

        if (!fn_800F7D28(g->emitter, def->ammo)) {
            return 0;
        }
        g->unk20 = 1;
        g->unk0C += def->charge;
        g->unk0C = Min(g->unk0C, def->maxCharge);
        kind = (arg >> 24) & 0xFF;
        if (kind == 2) {
            SendMsg(arg, 0x400, &q);
            PlayerAnimOffUpdate((Player*)q.p, def->recoil);
            g->unk10 += def->recoil;
            g->unk14 = 300.0f;
        }
        info.hit = (ShotgunShot*)data;
        info.speed = def->speed;
        info.unkC = def->unk14;
        info.charge = g->unk0C;
        info.unk18 = def->model;
        info.unk1C = def->unk2C;
        Fn800F7F5C(g->emitter, def->ammo, 0x14967, arg, &info, dt);
        fx = def->fx;
        g->unk8C = FxStartAt(fx, &info.hit->x, posA);
        if (fn_80019A04() - sShotgunHitTime >= 3 && kind == 2) {
            FxStartAt((void*)def->unk2C, &info.hit->x, posB);
            sShotgunHitTime = fn_80019A04();
        }
        fn_800F825C(g->emitter, def->ammo, 1);
        GunNoOp80175D9C(g->trail, &info.hit->x, info.hit, arg);
        g->unk04 = g->unk08;
        return 1;
    }
    case 0x96224FCC:
        if (g->unk00 != 1) {
            g->unk00 = 1;
            g->unk04 = 0.0f;
        }
        memcpy(&g->shot, data, 0x60);
        return 1;
    case 0x315A1A7F:
        memcpy(&g->shot, data, 0x60);
        return 1;
    case 0x0D19E338:
        g->unk00 = 0;
        return 1;
    case 0xE6B71BCC: {
        int n;
        int m;
        int r;

        g->unk20 = 1;
        n = fn_800F7D28(g->emitter, def->ammo);
        if (n == def->unk08) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->ammo);
        if (m == 0) {
            return 0;
        }
        n = m < 1 ? m : 1;
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->ammo, n);
        }
        Fn800F840C(g->emitter, def->ammo, n);
        if (((arg >> 24) & 0xFF) == 2 && data != 0) {
            ShotgunShot* hit = (ShotgunShot*)data;
            int pos[3];
            void* fx = def->fx44;
            g->unk8C = FxStartAt(fx, &hit->x, pos);
        }
        return 1;
    }
    case 0x968CBE3D: {
        int n;
        int m;
        int r;

        g->unk20 = 1;
        n = fn_800F7D28(g->emitter, def->ammo);
        if (n == def->unk08) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->ammo);
        if (m == 0) {
            return 0;
        }
        n = def->unk08 - n;
        if (m < n) {
            n = m;
        }
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->ammo, n);
        }
        Fn800F840C(g->emitter, def->ammo, n);
        if (((arg >> 24) & 0xFF) == 2 && data != 0) {
            ShotgunShot* hit = (ShotgunShot*)data;
            int pos[3];
            void* fx = def->fx44;
            g->unk8C = FxStartAt(fx, &hit->x, pos);
        }
        return 1;
    }
    case 0x0E567C7E:
        g->unk20 = 1;
        if (((arg >> 24) & 0xFF) == 2 && data != 0) {
            ShotgunShot* hit = (ShotgunShot*)data;
            int pos[3];
            void* fx = def->fx38;
            g->unk8C = FxStartAt(fx, &hit->x, pos);
        }
        return 1;
    case 0x8FDD7599:
        if (((arg >> 24) & 0xFF) == 2 && data != 0) {
            ShotgunShot* hit = (ShotgunShot*)data;
            int pos[3];
            void* fx = def->fx3C;
            g->unk8C = FxStartAt(fx, &hit->x, pos);
        }
        return 1;
    case 0xBC792AF5:
        g->unk20 = 1;
        if (((arg >> 24) & 0xFF) == 2 && data != 0) {
            ShotgunShot* hit = (ShotgunShot*)data;
            int pos[3];
            void* fx = def->fx40;
            g->unk8C = FxStartAt(fx, &hit->x, pos);
        }
        return 1;
    case 0x0B59E861:
        if (busy == 0) {
            int player = PlayerGetPossessor(arg);
            int a = fn_800F7D28(obj->emitter, def->ammo);
            int b = fn_800F7D28(g->emitter, def->ammo);

            fn_80163824(player, 0x878DC2AD, a, b, def->unk08);
            fn_80163854(player, player + 0x1508, def->hud);
        }
        return 1;
    case 0xE452286F: {
        int player = PlayerGetPossessor(arg);
        short model;

        model = def->model;
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
        } else {
            ModelFreeIds(&model, 1);
        }
        fn_80163854(player, player + 0x1508, def->hud);
        return 1;
    }
    case 0x141109BD: {
        short model;

        model = def->model;
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
        } else {
            ModelFreeIds(&model, 1);
        }
        return 1;
    }
    }
    return 0;
}

void ShotgunDestroy(EffectObj* obj) {
    Shotgun* g = (Shotgun*)obj->data;

    fn_800F86A0(g->emitter);
    VFree(g);
    GunNoOp80175DA0(g->trail);
}

void* ShotgunCreate(int a, int id) {
    EffectType* type = &gShotgunType;
    Shotgun* g;

    EffectTypeHash(type);
    g = (Shotgun*)VAlloc(sizeof(Shotgun));
    memset(g, 0, sizeof(Shotgun));
    if (g == 0) {
        return 0;
    }
    g->def = (ShotgunDef*)fn_800EB21C(id);
    g->unk00 = 0;
    g->unk08 = 500.0f;
    g->unk04 = 0.0f;
    g->unk8C = -1;
    g->unk0C = 0.0f;
    g->unk10 = 0.0f;
    g->unk14 = 0.0f;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    sShotgunHitTime = fn_80019A04();
    GunNoOp80175DA4(g->trail);
    Fn800F840C(g->emitter, g->def->ammo, g->def->unk08);
    return g;
}

int GunWeaponReset() {
    fn_80175EF8();
    return 1;
}
