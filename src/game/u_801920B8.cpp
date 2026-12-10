// u_801920B8.cpp: the "IMP MELEE" effect type. Only the create function is written so far; names are
// descriptive guesses and the code is matched against the retail DOL.

#include <dolphin/types.h>
#include "game/effect.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_800F7D28(int emitter, int id);
void fn_800F86A0(int emitter);
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
int FxStart(void* fx, int a, int b);
int SendMsg(int target, int msg, void* data);
int rand(void);
}

void VFree(void* p);
struct Vec3 {
    float x, y, z;
};
struct Mtx34 {
    float m[3][4];
};
void ActorGetMatrix(Mtx34* mtx, int actor);
void MtxGetEuler(Vec3* out, Mtx34* mtx);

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
struct ImpMeleeDef {
    u8 pad00[0x30];
    void* fx;                   // 0x30
    u8 pad34[0x64 - 0x34];
    int id;                     // 0x64
    int unk68;
};

struct MsgResult {
    void* p;
    int unk4;
    u8 pad8[0x18];
};

// Sent to the target of a slash (0x407): where it comes from and how it points.
struct ImpHitMsg {
    int unk00;
    int unk04;
    int src;
    float force;
    int unk10;
    u32 hash;
    int pos[3];                 // 0x18
    int pad24[3];
    int delta[3];               // 0x30
    int pad3C[2];
    int unk44;
    int unk48;
    float unk4C;
    u8 pad50[8];
};

struct ImpMelee {
    int state;                  // 0x00
    float timer;                // 0x04
    signed char count;          // 0x08
    u8 pad09[0x3];
    int emitter;                // 0x0C
    ImpMeleeDef* def;           // 0x10
    int actor;                  // 0x14
    u8 pad18[0x30];
    float px;                   // 0x48
    float py;                   // 0x4C
    float pz;                   // 0x50
    u8 pad54[0x24];
    int target;                 // 0x78
};

extern EffectType lbl_803A8FA8;  // the "IMP MELEE" type descriptor

extern "C" void fn_801920B8(EffectObj* obj);
extern "C" void fn_801920D4(EffectObj* obj, float dt);
extern "C" unsigned long fn_801923EC(EffectObj* obj, int msg);
extern "C" void fn_8019295C(EffectObj* obj);

// The "IMP MELEE" effect's reset callback.
extern "C" void fn_801920B8(EffectObj* obj) {
    ImpMelee* m = (ImpMelee*)obj->data;

    m->state = 0;
    m->timer = 0.0f;
    m->count = 0;
}

// The "IMP MELEE" update callback: state 1 and 2 count down, state 2 slashes the target every
// timer expiry, state 4 spawns fx while the timer runs out.
extern "C" void fn_801920D4(EffectObj* obj, float dt) {
    ImpMelee* m = (ImpMelee*)obj->data;
    ImpMeleeDef* def = m->def;

    if (m != 0) {
        switch (m->state) {
        case 1:
            m->timer = m->timer - dt;
            if (m->timer < 0.0f) {
                m->timer = 0.0f;
                m->state = 2;
            }
            break;
        case 2:
            m->timer = m->timer - dt;
            if (m->timer < 0.0f) {
                MsgResult t;
                ImpHitMsg msg;
                int* src;
                int* dst;

                SendMsg(m->actor, 0x400, &t);
                src = (int*)t.p;
                SendMsg(m->target, 0x400, &t);
                dst = (int*)t.p;
                msg.src = m->actor;
                msg.force = 1.0f;
                msg.hash = 0xB3082735;
                msg.unk4C = 0.0f;
                msg.unk44 = -1;
                msg.pos[0] = src[9];
                msg.pos[1] = src[10];
                msg.pos[2] = src[11];
                msg.delta[0] = dst[9] - msg.pos[0];
                msg.delta[1] = dst[10] - msg.pos[1];
                msg.delta[2] = dst[11] - msg.pos[2];
                SendMsg(m->target, 0x407, &msg);
                m->count++;
                if (m->count < 6) {
                    m->timer = 0.0f;
                } else {
                    m->state = 3;
                }
            }
            break;
        case 4:
            m->timer = m->timer - dt;
            while (m->timer <= 0.0f) {
                if (fn_800F7D28(m->emitter, def->id) > 0) {
                    MsgResult t;
                    Mtx34 mtx;
                    Vec3 rot;
                    void* fx;
                    float* p;

                    t.unk4 = m->actor;
                    SendMsg(m->actor, 0x400, &t);
                    ActorGetMatrix(&mtx, (int)t.p);
                    MtxGetEuler(&rot, &mtx);
                    rot.z += 0.0f;
                    rot.z += (float)(rand() % 15 - 8);
                    rot.x = (float)(rand() % 30 + 20);
                    fx = def->fx;
                    p = &m->px;
                    if (p) {
                        int pos[3];

                        pos[0] = (int)p[0];
                        pos[1] = (int)p[1];
                        pos[2] = (int)p[2];
                        fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
                    } else {
                        FxStart(fx, 0, 0);
                    }
                }
            }
            break;
        }
    }
}

// The "IMP MELEE" query callback.
extern "C" unsigned long fn_801923EC(EffectObj* obj, int msg) {
    ImpMelee* m = (ImpMelee*)obj->data;
    ImpMeleeDef* def = m->def;

    switch (msg) {
    case 0x0020EE36:
        return m->state != 0 ? 0x3DA260F7 : 0x04A3E183;
    case 0xF829DB93:
        if (m->state != 0) {
            return 0x3DA260F7;
        }
        if (fn_800F7D28(m->emitter, def->id)) {
            return 0x04A3E183;
        }
        return fn_800F7D28(obj->emitter, def->id) ? 0xC0BECF7E : 0x11D2C025;
    case 0x9791AF51:
    case 0x968CBE3D:
    case 0x96224FCC:
    case 0xE6B71BCC:
    case 0x0D19E338:
    case 0x42E50A3D:
        return 0x3DA260F7;
    default:
        return 0x3DA260F7;
    }
}

// The "IMP MELEE" destroy callback.
extern "C" void fn_8019295C(EffectObj* obj) {
    ImpMelee* m = (ImpMelee*)obj->data;

    fn_800F86A0(m->emitter);
    VFree(m);
}

void* ImpMeleeCreate(int a, int id) {
    EffectType* type = &lbl_803A8FA8;
    ImpMelee* g;

    EffectTypeHash(type);
    g = (ImpMelee*)VAlloc(sizeof(ImpMelee));
    memset(g, 0, sizeof(ImpMelee));
    if (g == 0) {
        return 0;
    }
    g->def = (ImpMeleeDef*)fn_800EB21C(id);
    g->state = 0;
    g->timer = 0.0f;
    g->count = 0;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    Fn800F840C(g->emitter, g->def->id, g->def->unk68);
    return g;
}

