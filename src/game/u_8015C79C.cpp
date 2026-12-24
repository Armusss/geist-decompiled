// u_8015C79C.cpp: the "RPG" effect type (0x8015C79C-0x8015D9D8), the rocket launcher an actor fires.
// Boundary evidence: its own string pool 0x80346658-0x803466A4 (the ghost-action table followed by "RPG"), its own
// type descriptor 0x803A70C8 (reset 0x8015C79C .. create 0x8015D888, defined in reverse slot order as in the other
// effect files) and its own .sdata2 0x804D7DE8-0x804D7E00 (0.0f, 0.001f, the int-to-float double, 300.0f, 200.0f).
// The "Rocket" type that follows (0x8015D9D8) has a second copy of the pool and of 0.0f, so it is a file of its own.
// The update/query/message functions are the gun-with-grenade ones (GunWithGrenade.cpp) without the trail
// helpers; firing launches a rocket actor instead of a bullet. Names are descriptive guesses; the code is matched
// against the retail DOL.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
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
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
void fn_8016EDD8(int handle, int* pos);
void fn_800E0E9C(int* out, int* in, int scale);
void fn_8016D440(Vec3* out, Vec3* in);
void fn_80163824(int player, u32 id, int a, int b, int c);
void fn_80163854(int player, int a, int b);
int fn_800F7994(int a, u32 b);
void fn_8003D7A0(short* ids, int count);
void fn_8000F550(short* ids, int count);
void* fn_800C7B14(void);
int FxStart(void* fx, int a, int b);
int SendMsg(int to, int msg, void* data);
}

struct Actor;
struct Player;

void* VAlloc(int size);
void VFree(void* p);
void Fn800F840C(int emitter, int a, int b);
int Fn80175D60(unsigned long arg);
int Fn800F8A98(unsigned long id);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
void ActorAim(int* out, const Actor* a, int b);
void PlayerAnimOffUpdate(Player* p, float dt);
int PlayerGetPossessor(int arg);
int PlayerInHost(Actor* a);
int AssetFind(u32 table, u32 key);
int VarFindInt(unsigned long, unsigned long, unsigned long);
int GameEvent(int event, int arg);
u32 ActorCreateEffects(u32 effectId, u32 ownerHandle, f32* pos, Vec3* rot, int persistent, float speed);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void TextureLoad(short* ids, int count);
void TexturePrefetchIds(short* ids, int count);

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

inline float Min(float a, float b) { return a < b ? a : b; }

// The shooter's aim (the 0x60-byte block the owner sends with every fire message).
struct RpgShot {
    u8 pad00[0x30];
    float x, y, z;  // 0x30
    Vec3 dir;       // 0x3C
    u8 pad48[0x60 - 0x48];
};

struct RpgDef {
    int unk00;
    int unk04;  // rocket ammo id
    int unk08;  // rocket ammo max
    float speed;
    int unk10;
    int unk14;
    int charge;
    int drain;
    int maxCharge;
    int unk24;
    int unk28;
    int unk2C;
    void* fx;
    u8 pad34[0x3C - 0x34];
    void* hitFx;
    u8 pad40[0x48 - 0x40];
    int model;
    float recoil;
    float recoilRate;
    u8 pad54[0x64 - 0x54];
    int unk64;  // second ammo id
    int unk68;  // second ammo max
    float speed2;
    float unk70;
    u8 pad74[0x90 - 0x74];
    void* fx2;
    void* hitFx2;
    u8 pad98[0xBC - 0x98];
    int hud;
};

struct Rpg {
    int unk00;    // state: 1 firing, 2 second mode
    float unk04;  // timer
    float unk08;  // rate
    float unk0C;  // charge
    float unk10;  // recoil
    float unk14;  // recoil timer
    int emitter;
    RpgDef* def;
    int unk20;
    int arg;
    int pad28;
    RpgShot shot;
    int unk8C;  // fx
};

struct RpgShotInfo {
    RpgShot* hit;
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

// The firing player's hosts (only the fields read here).
struct RpgHost {
    u8 pad[0xC];
    u32 type;  // 0x0C
};
struct RpgHostLink {
    u8 pad[0x38];
    u32 handle;  // 0x38
};
struct RpgPlayer {
    u8 pad[0x26C8];
    RpgHost* host;      // 0x26C8
    u8 pad26CC[0x26E4 - 0x26CC];
    RpgHostLink* link;  // 0x26E4
};

struct RpgEffectFlags {
    u8 pad[0x4C];
    u32 flags;  // 0x4C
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

void RpgReset(EffectObj* obj);
void RpgUpdate(EffectObj* obj, float dt);
u32 RpgQuery(EffectObj* obj, int msg);
int RpgMsg(EffectObj* obj, int msg, u32 arg, void* data, float dt);
void RpgDestroy(EffectObj* obj);
void* RpgCreate(int a, int id);

// The "RPG" type descriptor (0x803A70C8). The message callback takes the sender handle as unsigned (its
// prologue schedule needs it), so it is cast to the descriptor's slot type.
EffectType gRpgType = {
    "RPG", 0, {0, 0, 0}, RpgCreate, RpgDestroy, (int (*)(EffectObj*, int, int, void*, float))RpgMsg, RpgQuery,
    RpgUpdate, RpgReset, 0,
};

void RpgReset(EffectObj* obj) {
    Rpg* g = (Rpg*)obj->data;

    g->unk00 = 0;
    g->unk04 = 0.0f;
}

void RpgUpdate(EffectObj* obj, float dt) {
    Rpg* g = (Rpg*)obj->data;
    RpgDef* def = g->def;

    g->unk20 = 0;
    if (g->unk00 == 1) {
        g->unk04 -= dt;
        while (g->unk04 <= 0.0f) {
            RpgShotInfo info;
            int pos[3];
            void* fx;

            g->unk04 += g->unk08;
            if (!fn_800F7D28(g->emitter, def->unk04)) {
                return;
            }
            g->unk0C += def->charge;
            g->unk0C = Min(g->unk0C, def->maxCharge);
            info.hit = &g->shot;
            info.speed = def->speed;
            info.unkC = def->unk14;
            info.charge = g->unk0C;
            info.unk18 = def->unk28;
            info.unk1C = def->unk2C;
            Fn800F7F5C(g->emitter, def->unk04, 0x14967, g->arg, &info, dt);
            fx = def->fx;
            g->unk8C = FxStartAt(fx, &info.hit->x, pos);
        }
    } else if (g->unk00 == 2) {
        RpgShotInfo info;
        int pos[3];
        void* fx;

        if (!fn_800F7D28(g->emitter, def->unk64)) {
            return;
        }
        g->unk0C += def->charge;
        g->unk0C = Min(g->unk0C, def->maxCharge);
        info.hit = &g->shot;
        info.speed = def->speed2;
        info.unk8 = def->unk70;
        info.unkC = def->unk14;
        info.charge = g->unk0C;
        Fn800F7F5C(g->emitter, def->unk64, 0x14967, g->arg, &info, dt);
        fx = def->fx2;
        g->unk8C = FxStartAt(fx, &info.hit->x, pos);
        fn_800F825C(g->emitter, def->unk64, 1);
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
}

u32 RpgQuery(EffectObj* obj, int msg) {
    Rpg* g = (Rpg*)obj->data;
    RpgDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, def->unk04)) {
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
        if (def->unk08 == fn_800F7D28(g->emitter, def->unk04)) {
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
    }
    return 0x3DA260F7;
}

int RpgMsg(EffectObj* obj, int msg, u32 arg, void* data, float dt) {
    Rpg* g = (Rpg*)obj->data;
    RpgDef* def = g->def;
    int busy = Fn80175D60(arg);

    g->arg = arg;
    switch (msg) {
    case 0x0020EE36:
    case 0xF829DB93:
        if (g->unk00 == 1) {
            memcpy(&g->shot, data, 0x60);
        } else {
            MsgResult q;
            MsgResult q2;
            Vec3 rot;
            int pos[3];
            void* fx;
            float speed;
            int kind;
            int type;
            int keep = 0;

            g->unk20 = 1;
            if (!fn_800F7D28(g->emitter, def->unk04)) {
                return 0;
            }
            g->unk0C += def->charge;
            g->unk0C = Min(g->unk0C, def->maxCharge);
            kind = (arg >> 24) & 0xFF;
            if (kind == 2) {
                SendMsg(arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.p, def->recoil);
                g->unk10 += def->recoil;
                g->unk14 = 300.0f;
            }
            speed = def->speed;
            fn_8016D440(&rot, &((RpgShot*)data)->dir);
            type = GameEvent(0x2F9DF01F,
                             VarFindInt(0xE6405CBA,
                                        GameEvent(0xC0A77187, VarFindInt(0x47F42363, fn_800F8AF4(obj->unk0), 0x8DD0EEE7)),
                                        0xD83EE6B4));
            ActorCreateEffects(type, arg, &((RpgShot*)data)->x, &rot, 1, speed);
            if (type == 0x3F13E614) {
                RpgEffectFlags* e = (RpgEffectFlags*)fn_800C7B14();
                if (e != 0) {
                    e->flags &= ~4;
                }
            }
            {
                RpgShot* hit = (RpgShot*)data;
                fx = def->fx;
                g->unk8C = FxStartAt(fx, &hit->x, pos);
            }

            if (kind == 2) {
                RpgPlayer* p;
                SendMsg(arg, 0x400, &q2);
                p = (RpgPlayer*)q2.p;
                if (PlayerInHost((Actor*)p) &&
                    (p->host->type == 0x6E51CDF1 || p->host->type == 0x29ED29A8 || (int)(p->link->handle >> 24) == 1)) {
                    keep = 1;
                }
            }
            if (!keep) {
                fn_800F825C(g->emitter, def->unk04, 1);
            }
        }
        return 1;
    case 0x96224FCC:
        if (g->unk00 != 1) {
            g->unk00 = 1;
            g->unk04 = g->unk08;
        }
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
        if (data == 0) {
            return 0;
        }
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
    case 0x42E50A3D:
        if (g->unk00 != 2) {
            g->unk00 = 2;
            g->unk04 = g->unk08;
        }
        memcpy(&g->shot, data, 0x60);
        return 1;
    case 0x9791AF51:
        g->unk00 = 0;
        return 1;
    case 0x968CBE3D: {
        int n;
        int m;
        int r;

        g->unk20 = 1;
        if (data == 0) {
            return 0;
        }
        n = fn_800F7D28(g->emitter, def->unk64);
        if (n == def->unk68) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->unk64);
        if (m == 0) {
            return 0;
        }
        n = (m < def->unk68 - n) ? m : def->unk68 - n;
        {
            QueryMsg q;
            q.hash = 0x5A32795A;
            *(int*)&q.result = 0;
            q.unk8 = 0;
            SendMsg(arg, 0x41E, &q);
            r = *(int*)&q.result;
        }
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk64, n);
        }
        Fn800F840C(g->emitter, def->unk64, n);
        return 1;
    }
    case 0x8FDD7599: {
        RpgShot* hit;
        void* fx;
        int pos[3];

        g->unk20 = 1;
        fx = def->hitFx;
        hit = (RpgShot*)data;
        g->unk8C = FxStartAt(fx, &hit->x, pos);
        return 1;
    }
    case 0xBC78F550: {
        RpgShot* hit;
        void* fx;
        int pos[3];

        g->unk20 = 1;
        fx = def->hitFx2;
        hit = (RpgShot*)data;
        g->unk8C = FxStartAt(fx, &hit->x, pos);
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
    case 0xE452286F: {
        int player = PlayerGetPossessor(arg);
        short model;
        short texs[4];

        model = def->model;
        texs[0] = AssetFind(0xF2E2BEB8, 0x935CB503);
        texs[1] = fn_800F7994(Fn800F8A98(0x13DC9), 0x9FE04B6C);
        texs[2] = AssetFind(0xF2E2BEB8, 0xFFE583FD);
        texs[3] = def->hud;
        if ((int)data == 1) {
            fn_8003D7A0(&model, 1);
            TexturePrefetchIds(texs, 4);
        } else {
            ModelFreeIds(&model, 1);
            fn_8000F550(texs, 4);
        }
        fn_80163854(player, player + 0x1508, def->hud);
        return 1;
    }
    case 0x141109BD: {
        short model;
        short texs[3];

        model = def->model;
        texs[0] = fn_800F7994(Fn800F8A98(0x13DC9), 0x9FE04B6C);
        texs[1] = AssetFind(0xF2E2BEB8, 0x259FBA81);
        texs[2] = AssetFind(0xF2E2BEB8, 0xF9ECBD80);
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
            TextureLoad(texs, 3);
        } else {
            ModelFreeIds(&model, 1);
            fn_8000F550(texs, 3);
        }
        return 1;
    }
    }
    return 0;
}

void RpgDestroy(EffectObj* obj) {
    Rpg* g = (Rpg*)obj->data;

    fn_800F86A0(g->emitter);
    VFree(g);
}

void* RpgCreate(int a, int id) {
    EffectType* type = &gRpgType;
    Rpg* g;

    EffectTypeHash(type);
    g = (Rpg*)VAlloc(sizeof(Rpg));
    memset(g, 0, sizeof(Rpg));
    if (g == 0) {
        return 0;
    }
    g->def = (RpgDef*)fn_800EB21C(id);
    g->unk00 = 0;
    g->unk04 = 0.0f;
    g->unk08 = 200.0f;
    g->unk20 = 1;
    g->unk8C = -1;
    g->unk0C = 0.0f;
    g->unk10 = 0.0f;
    g->unk14 = 0.0f;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    Fn800F840C(g->emitter, g->def->unk04, g->def->unk08);
    return g;
}

