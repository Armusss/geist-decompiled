// u_801C8B6C.cpp (0x801C8B6C-0x801C9CE0): the "ASHEAVY" effect type (two beam modes, ammo ids 1 and 2).
// Split from u_801BF578. Descriptor gAsHeavyType (0x803ACAD8) lists AsHeavyReset..AsHeavyCreate (reverse order);
// the previous file's last function reads that file's 0.0 at 0x804D8A64. Own .rodata 0x80348770 (action-name
// table + "ASHEAVY"), .sdata2 0x804D8AD8-0x804D8AF0, .sbss 0x804D5190 (+4 pad). Names are descriptive guesses.

#include <dolphin/types.h>
#include <string.h>
#include "game/string.h"
#include "game/msg.h"
#include "game/effect.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_80019A04();
int fn_800F7D28(int emitter, int id);
void fn_800F86A0(int emitter);
void fn_800F825C(int emitter, int id, int count);
int SendMsg(int to, int msg, void* data);
int fn_8016F120(void* fx, int* pos);
void fn_8016F118(int handle, int a, int b);
void fn_8016EDD8(int handle, int* pos);
void fn_8016EEF4(int handle);
int FxStart(void* fx, int a, int b);
void fn_80163810(int player, u32 id, int a, int b, int c);
void fn_80163824(int player, u32 id, int a, int b, int c);
void fn_80163854(int player, int a, int b);
}

void* VAlloc(int size);
void VFree(void* p);
void Fn800F840C(int emitter, int a, int b);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
unsigned long Fn80175D60(unsigned long arg);
int PlayerGetPossessor(int arg);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
struct Player;
void PlayerAnimOffUpdate(Player* p, float dt);
static int sAsHeavyLastFxTick;  // tick of the last extra impact effect (shot throttle)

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
struct AsHeavyDef {
    u8 pad00[0x4];
    int id;             // 0x04: first ammo id
    int max;            // 0x08
    float speed;        // 0x0C
    float unk10;        // 0x10
    int unk14;          // 0x14
    int chargeAdd;      // 0x18
    int decay;          // 0x1C
    int chargeMax;      // 0x20
    u8 pad24[0x4];
    int model2;         // 0x28
    void* fx0;          // 0x2C
    void* fx;           // 0x30
    u8 pad34[0x8];
    void* fxA;          // 0x3C
    u8 pad40[0xC];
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
    u8 pad84[0x4];
    int unk88;          // 0x88
    int unk8C;          // 0x8C
    void* fx2;          // 0x90
    void* fxB;          // 0x94
    int model;          // 0x98
    float animB;        // 0x9C
    u8 padA0[0x1C];
    int hud;            // 0xBC
};

struct AsHeavyHit {
    u8 pad00[0x30];
    float x, y, z;      // 0x30
    u8 pad3C[0x24];
};

struct AsHeavyShotInfo {
    AsHeavyHit* hit;    // 0x00
    float speed;        // 0x04
    float unk8;         // 0x08
    int unkC;           // 0x0C
    int charge;         // 0x10
    int unk14;          // 0x14
    int unk18;          // 0x18
    int unk1C;          // 0x1C
    int unk20;          // 0x20
};

struct AsHeavy {
    int state;          // 0x00: 0 idle, 1 first beam, 2 second beam
    float timer1;       // 0x04
    float timer2;       // 0x08
    int emitter;        // 0x0C
    AsHeavyDef* def;    // 0x10
    int busy;           // 0x14
    int fx;             // 0x18
    float charge;       // 0x1C
    float unk20;        // 0x20
    float unk24;        // 0x24
    int arg;            // 0x28
    u8 pad2C[0x4];
    AsHeavyHit shot;    // 0x30: copy of the last shot payload
};

inline float Max(float a, float b) { return a > b ? a : b; }
inline float Min(float a, float b) { return a < b ? a : b; }

void AsHeavyReset(EffectObj* obj);
void AsHeavyUpdate(EffectObj* obj, float dt);
u32 AsHeavyQuery(EffectObj* obj, int msg);
int AsHeavyMsg(EffectObj* obj, int msg, int arg, void* data, float dt);
void AsHeavyDestroy(EffectObj* obj);
void* AsHeavyCreate(int a, int id);

EffectType gAsHeavyType = {
    "ASHEAVY", 0, {0, 0, 0}, AsHeavyCreate, AsHeavyDestroy, AsHeavyMsg, AsHeavyQuery,
    AsHeavyUpdate, AsHeavyReset, 0,
};

void AsHeavyReset(EffectObj* obj) {
    AsHeavy* g = (AsHeavy*)obj->data;

    g->state = 0;
    if (g->fx != -1) {
        fn_8016EEF4(g->fx);
    }
}

void AsHeavyUpdate(EffectObj* obj, float dt) {
    AsHeavy* g = (AsHeavy*)obj->data;
    AsHeavyDef* def = g->def;
    MsgResult m1;
    MsgResult m2;

    fn_800F7D28(g->emitter, def->id2);
    if (g->charge > 0.0f) {
        g->charge -= 0.001f * dt * (float)def->decay;
        g->charge = Max(g->charge, 0.0f);
    }
    g->unk24 -= dt;
    g->unk24 = Max(g->unk24, 0.0f);
    if (g->unk20 > 0.0f && g->unk24 == 0.0f) {
        float step = def->rate * dt;

        if (step <= 0.0f) {
            g->unk20 = 0.0f;
        }
        if (g->unk20 > step) {
            if (((g->arg >> 24) & 0xFF) == 2) {
                SendMsg(g->arg, 0x400, &m1);
                PlayerAnimOffUpdate((Player*)m1.p, -step);
            }
            g->unk20 -= step;
        } else {
            if (((g->arg >> 24) & 0xFF) == 2) {
                SendMsg(g->arg, 0x400, &m2);
                PlayerAnimOffUpdate((Player*)m2.p, -g->unk20);
            }
            g->unk20 = 0.0f;
        }
    }
}

u32 AsHeavyQuery(EffectObj* obj, int msg) {
    AsHeavy* g = (AsHeavy*)obj->data;
    AsHeavyDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, def->id) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->id) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0x0D19E338:
        if (g->state == 1)
            return 0x04A3E183;
        return 0x3DA260F7;
    case 0xE6B71BCC:
        if (def->max == fn_800F7D28(g->emitter, def->id))
            return 0x4848CA1E;
        if (fn_800F7D28(obj->emitter, def->id) != 0)
            return 0x04A3E183;
        return 0x11D2C025;
    case 0xF829DB93:
    case 0x42E50A3D:
        if (fn_800F7D28(g->emitter, def->id2) != 0)
            return 0x04A3E183;
        if (fn_800F7D28(obj->emitter, def->id2) != 0)
            return 0xC0BECF7E;
        return 0x11D2C025;
    case 0x9791AF51:
        if (g->state == 2)
            return 0x04A3E183;
        return 0x3DA260F7;
    case 0x968CBE3D:
        if (def->max2 == fn_800F7D28(g->emitter, def->id2))
            return 0x4848CA1E;
        if (fn_800F7D28(obj->emitter, def->id2) != 0)
            return 0x04A3E183;
        return 0x11D2C025;
    case 0x6FAB23FE:
        if (g->state == 1 || g->state == 2)
            break;
        return 0x3DA260F7;
    }
    return 0x3DA260F7;
}

int AsHeavyMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    AsHeavy* g = (AsHeavy*)obj->data;
    AsHeavyDef* def = g->def;
    int busy = Fn80175D60(arg);
    MsgResult q1;
    MsgResult q2;
    int posA[3];
    int posB[3];
    int posC[3];
    int posD[3];

    switch (msg) {
    case 0x0020EE36:
        if (g->state == 1) {
            memcpy(&g->shot, data, sizeof(g->shot));
            g->arg = arg;
        } else {
            AsHeavyShotInfo info;
            int pos1[3];
            int pos2[3];
            float* p;
            void* fx;

            g->busy = 1;
            g->charge += def->chargeAdd;
            g->charge = Min(g->charge, def->chargeMax);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q1);
                PlayerAnimOffUpdate((Player*)q1.p, def->animA);
                g->unk20 += def->animA;
                g->unk24 = 300.0f;
            }
            info.hit = (AsHeavyHit*)data;
            info.speed = def->speed;
            info.unk8 = def->unk10;
            info.unkC = def->unk14;
            info.charge = g->charge;
            Fn800F7F5C(g->emitter, def->id, 0x14967, arg, &info, dt);
            fn_800F825C(g->emitter, def->id, 1);
            if (fn_80019A04() - sAsHeavyLastFxTick >= 3 && ((arg >> 24) & 0xFF) == 2) {
                fx = def->fx0;
                p = &info.hit->x;
                if (p) {
                    pos1[0] = p[0];
                    pos1[1] = p[1];
                    pos1[2] = p[2];
                    fn_8016F118(fn_8016F120(fx, pos1), 0, 100000);
                } else {
                    FxStart(fx, 0, 0);
                }
                sAsHeavyLastFxTick = fn_80019A04();
            }
            fx = def->fx;
            p = &info.hit->x;
            if (p) {
                pos2[0] = p[0];
                pos2[1] = p[1];
                pos2[2] = p[2];
                fn_8016F118(fn_8016F120(fx, pos2), 0, 100000);
            } else {
                FxStart(fx, 0, 0);
            }
            g->timer1 = 0.0f;
        }
        return 1;
    case 0x96224FCC:
        if (g->state != 1) {
            g->state = 1;
        }
        memcpy(&g->shot, data, sizeof(g->shot));
        g->arg = arg;
        posA[0] = g->shot.x;
        posA[1] = g->shot.y;
        posA[2] = g->shot.z;
        g->fx = fn_8016F120(def->fx, posA);
        return 1;
    case 0x315A1A7F:
        memcpy(&g->shot, data, sizeof(g->shot));
        g->arg = arg;
        if (g->fx != -1) {
            posB[0] = g->shot.x;
            posB[1] = g->shot.y;
            posB[2] = g->shot.z;
            fn_8016EDD8(g->fx, posB);
        }
        return 1;
    case 0x0D19E338:
        g->state = 0;
        fn_8016EEF4(g->fx);
        return 1;
    case 0xE6B71BCC: {
        int n;
        int m;
        int cnt;
        int r;

        g->busy = 1;
        n = fn_800F7D28(g->emitter, def->id);
        if (n == def->max) {
            return 1;
        }
        m = fn_800F7D28(obj->emitter, def->id);
        if (m == 0) {
            return 0;
        }
        cnt = (m < 1) ? m : 1;
        {
            QueryMsg q;
            q.hash = 0x5A32795A;
            *(int*)&q.result = 0;
            q.unk8 = 0;
            SendMsg(arg, 0x41E, &q);
            r = *(int*)&q.result;
        }
        if (r == 0) {
            fn_800F825C(obj->emitter, def->id, cnt);
        }
        Fn800F840C(g->emitter, def->id, def->max - n);
        return 1;
    }
    case 0xF829DB93:
        if (g->state == 2) {
            memcpy(&g->shot, data, sizeof(g->shot));
            g->arg = arg;
        } else {
            AsHeavyShotInfo info;
            int pos[3];
            float* p;
            void* fx;

            g->busy = 1;
            g->charge += def->chargeAdd2;
            g->charge = Min(g->charge, def->chargeMax2);
            if (((arg >> 24) & 0xFF) == 2) {
                SendMsg(arg, 0x400, &q2);
                PlayerAnimOffUpdate((Player*)q2.p, def->animB);
                g->unk20 += def->animB;
                g->unk24 = 300.0f;
            }
            info.hit = (AsHeavyHit*)data;
            info.speed = def->speed2;
            info.unk8 = def->unk70;
            info.unkC = def->unk74;
            info.charge = g->charge;
            info.unk18 = def->unk88;
            info.unk1C = def->unk8C;
            info.unk20 = 0x75715902;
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
            g->timer2 = 0.0f;
        }
        return 1;
    case 0x42E50A3D:
        if (g->state != 2) {
            g->state = 2;
        }
        memcpy(&g->shot, data, sizeof(g->shot));
        g->arg = arg;
        posC[0] = g->shot.x;
        posC[1] = g->shot.y;
        posC[2] = g->shot.z;
        g->fx = fn_8016F120(def->fx2, posC);
        return 1;
    case 0x24725EAA:
        memcpy(&g->shot, data, sizeof(g->shot));
        g->arg = arg;
        if (g->fx != -1) {
            posD[0] = g->shot.x;
            posD[1] = g->shot.y;
            posD[2] = g->shot.z;
            fn_8016EDD8(g->fx, posD);
        }
        return 1;
    case 0x9791AF51:
        g->state = 0;
        fn_8016EEF4(g->fx);
        return 1;
    case 0x968CBE3D: {
        int n;
        int m;
        int cnt;
        int r;

        g->busy = 1;
        n = fn_800F7D28(g->emitter, def->id2);
        if (n == def->max2) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, def->id2);
        if (m == 0) {
            return 0;
        }
        cnt = (m < 1) ? m : 1;
        {
            QueryMsg q;
            q.hash = 0x5A32795A;
            *(int*)&q.result = 0;
            q.unk8 = 0;
            SendMsg(arg, 0x41E, &q);
            r = *(int*)&q.result;
        }
        if (r == 0) {
            fn_800F825C(obj->emitter, def->id2, cnt);
        }
        Fn800F840C(g->emitter, def->id, def->max2 - n);
        return 1;
    }
    case 0x8FDD7599: {
        int pos[3];
        AsHeavyHit* hit = (AsHeavyHit*)data;
        void* fx;

        g->busy = 1;
        fx = def->fxA;
        if (&hit->x) {
            pos[0] = hit->x;
            pos[1] = hit->y;
            pos[2] = hit->z;
            fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
        } else {
            FxStart(fx, 0, 0);
        }
        return 1;
    }
    case 0xBC78F550: {
        int pos[3];
        AsHeavyHit* hit = (AsHeavyHit*)data;
        void* fx;

        g->busy = 1;
        fx = def->fxB;
        if (&hit->x) {
            pos[0] = hit->x;
            pos[1] = hit->y;
            pos[2] = hit->z;
            fn_8016F118(fn_8016F120(fx, pos), 0, 100000);
        } else {
            FxStart(fx, 0, 0);
        }
        return 1;
    }
    case 0x0B59E861:
        if (busy == 0) {
            int player = PlayerGetPossessor(arg);
            int a = fn_800F7D28(obj->emitter, def->id);
            int b = fn_800F7D28(g->emitter, def->id);
            int a2;
            int b2;

            fn_80163824(player, 0x878DC2AD, a, b, def->max);
            a2 = fn_800F7D28(obj->emitter, def->id2);
            b2 = fn_800F7D28(g->emitter, def->id2);
            fn_80163810(player, 0xAB3DC1F9, a2, b2, def->max2);
            fn_80163854(player, player + 0x1508, def->hud);
        }
        return 1;
    case 0xE452286F: {
        int player = PlayerGetPossessor(arg);
        short ids[2];

        ids[0] = def->model;
        ids[1] = def->model2;
        if ((int)data == 1) {
            ModelLoadIds(ids, 2);
        } else {
            ModelFreeIds(ids, 2);
        }
        fn_80163854(player, player + 0x1508, def->hud);
        return 1;
    }
    case 0x141109BD: {
        short ids[2];

        ids[0] = def->model;
        ids[1] = def->model2;
        if ((int)data == 1) {
            ModelLoadIds(ids, 2);
        } else {
            ModelFreeIds(ids, 2);
        }
        return 1;
    }
    }
    return 0;
}

void AsHeavyDestroy(EffectObj* obj) {
    AsHeavy* g = (AsHeavy*)obj->data;

    if (g->fx != -1) {
        fn_8016EEF4(g->fx);
    }
    fn_800F86A0(g->emitter);
    VFree(g);
}

void* AsHeavyCreate(int a, int id) {
    EffectType* type = &gAsHeavyType;
    AsHeavy* g;

    EffectTypeHash(type);
    g = (AsHeavy*)VAlloc(sizeof(AsHeavy));
    memset(g, 0, sizeof(AsHeavy));
    if (g == 0) {
        return 0;
    }
    g->def = (AsHeavyDef*)fn_800EB21C(id);
    g->timer1 = 0.0f;
    g->timer2 = 0.0f;
    g->fx = -1;
    g->charge = 0.0f;
    g->unk20 = 0.0f;
    g->unk24 = 0.0f;
    g->busy = 1;
    g->state = 0;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    sAsHeavyLastFxTick = fn_80019A04();
    Fn800F840C(g->emitter, g->def->id, g->def->max);
    Fn800F840C(g->emitter, g->def->id2, 1);
    return g;
}
