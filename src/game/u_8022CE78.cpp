// u_8022CE78.cpp (0x8022CE78-0x8022EC64), split from the old u_80226DE8 range: the "MCG Ammo" and
// "MCG Grenade" effect types (descriptors 0x803BD1F8 / 0x803BD224) and the MCG host's states with its 25-entry
// host behaviour table 0x803BD250.
// Boundary evidence:
// - .rodata pool 0x80349D18-0x80349D78: its own copy of the ghost-action name table followed by "MCG Ammo" and
//   "MCG Grenade"; the MCG file before it has its own table at 0x80349CC8.
// - .sdata2: own pool 0x804D9758-0x804D9770 (int-to-float double 0x804D9760 duplicates the MCG file's
//   0x804D9730); .data 0x803BD1F8-0x803BD958 ends where Streamer.cpp's data starts.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/types.h"
#include "game/msg.h"
#include "game/effect.h"

// The host/player object, as laid out in u_80222D60.cpp's player state callbacks.
struct HostInfo {
    int type;               // 0x00
    u8 pad04[0x14 - 0x04];
    int animA;              // 0x14
    int animB;              // 0x18
    int animC;              // 0x1C
};
// A host's view/animation parameters (target +0x84).
struct HostView {
    u8 pad00[0x94];
    int anim94;             // 0x94
    int anim98;             // 0x98
};
struct Player {
    u8 pad00[0x24];
    int pos[3];             // 0x24
    int pad30[2];
    int handle;             // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;              // 0x50
    u8 pad54[0x58 - 0x54];
    int model;              // 0x58
    u8 pad5C[0x78 - 0x5C];
    int unk78;              // 0x78
    int unk7C;              // 0x7C
    u8 pad80[0x84 - 0x80];
    struct HostView* view;  // 0x84
    u8 pad88[0x8C - 0x88];
    void* fn8C;             // 0x8C
    u8 pad90[0x98 - 0x90];
    int v98;                // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int vA4;                // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int vC4;                // 0xC4
    u8 padC8[0xE4 - 0xC8];
    void* fnE4;             // 0xE4
    u8 padE8[0xF0 - 0xE8];
    int vF0;                // 0xF0
    u8 padF4[0xFC - 0xF4];
    int vFC;                // 0xFC
    u8 pad100[0x11C - 0x100];
    int v11C;               // 0x11C
    u8 pad120[0x314 - 0x120];
    int v314;               // 0x314
    u8 pad318[0x38C - 0x318];
    float move38C;          // 0x38C
    u8 pad390[0x394 - 0x390];
    float move394;          // 0x394
    u8 pad398[0x638 - 0x398];
    int v638;               // 0x638
    u8 pad63C[0x678 - 0x63C];
    u32 flags678;           // 0x678
    float x67C;             // 0x67C
    float y680;             // 0x680
    float z684;             // 0x684
    u8 pad688[0x73C - 0x688];
    int hostIndex;          // 0x73C
    u8 pad740[0x7A4 - 0x740];
    int sub7A4;             // 0x7A4: movement sub-state object
    int v7A8;               // 0x7A8: action mode to return to
    u8 pad7AC[0x7B4 - 0x7AC];
    u32 flags7B4;           // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int v7D0;               // 0x7D0
    u8 pad7D4[0x7D8 - 0x7D4];
    float f7D8;             // 0x7D8
    u8 pad7DC[0x14FC - 0x7DC];
    float f14FC;            // 0x14FC
    u8 pad1500[0x1D04 - 0x1500];
    char buf[0x60];         // 0x1D04: shot block filled by fn_80048BA8
    u8 pad1D64[0x26B0 - 0x1D64];
    int bone26B0;           // 0x26B0
    u8 pad26B4[0x26C4 - 0x26B4];
    HostInfo* hosts[2];     // 0x26C4 (indexed by PlayerInHost)
    u8 pad26CC[0x26E0 - 0x26CC];
    int obj26E0;            // 0x26E0
    Player* target;         // 0x26E4
    Player* held;           // 0x26E8
    u8 pad26EC[0x279C - 0x26EC];
    int v279C;              // 0x279C
};

// Per-host-type behaviour table (25 entries of 0x48 bytes), as in GunWithGrenade.cpp.
struct HostType {
    void (*enter)(Player* p);
    void (*update)(Player* p, int arg, float dt);
    void (*msg)(Player* p);
    u32 actions[14];
    void* name;
};

extern HostType gMcgHostTypes[25];

void PlayerResetGunTimer(void* p);
void PlayerSetValue4(void* p, int v);
void PlayerSelectCollisionUpdate(void* p, float dt);
extern "C" void fn_800769A0(float dt, void* p);
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_80175EFC(int id);
int Fn80175D60(unsigned long arg);
int GrenadeSpawn(int target, Vec3* pos, Vec3* rot, int duration, float power);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_8022CFB8(int arg, int busy, void* data, int owner);
struct Actor;
int PlayerInHost(Actor* a);
void PlayerSetHeldSlotIndex(void* p, int v);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSetActionMode(void* p, int mode);
int HasCondition(void* conds, int bit);
extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_800A384C(void* o);
int fn_800A1BC8(int a, int b, int c, int d, int e);
int fn_8022E7E0(int msg, void* data);
void fn_80050EB0(void* p);
int fn_800498D0(void* p);
void fn_8008E824(int obj, int flag);
int fn_8022E4C4(Player* p);
}
void PlayerSetHeldSlotMode(void* p, int v);
float __fabsf(float x);
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f); // 0x800F7F5C
int Fn800F7DEC(int a, int b, int c, int d, void* e);      // 0x800F7DEC
int ModelBoneName(int obj, int index);
int ModelBoneNodeChain(int obj, int name, int* chain, int count);
extern int lbl_8049F398[16];

// Asks the target for a value; the reply is the first word of the answer string.
static inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg query;
    query.hash = hash;
    *(int*)&query.result = 0;
    query.unk8 = 0;
    SendMsg(target, 0x41E, &query);
    *out = *(int*)&query.result;
}

static inline void HeldCheckA(Player* held, int* info, int* special) {
    if ((int)((u32)held->handle >> 24) == 0x13) {
        *info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            *special = 1;
        }
    }
}


//@@8022CE78
extern "C" unsigned long fn_8022CE78(void* obj, int msg);
unsigned long fn_8022CE78(void* obj, int msg) {
    return 0x3DA260F7;
}
//@@end
//@@8022CE84
extern "C" int fn_8022CE84(EffectObj* obj, int msg, int arg, void* data, float dt);
int fn_8022CE84(EffectObj* obj, int msg, int arg, void* data, float dt) {
    Fn80175D60(arg);

    switch (msg) {
    case 0x14967: {
        char* shot = *(char**)data;
        float power = ((float*)data)[1];
        Vec3 rot;

        fn_8016D440(&rot, (Vec3*)(shot + 0x3C));
        return GrenadeSpawn(arg, (Vec3*)(shot + 0x30), &rot, 0x646, power);
    }
    }
    return 0;
}
//@@end
//@@8022CF24
extern "C" unsigned long fn_8022CF24(void* obj, int msg);
unsigned long fn_8022CF24(void* obj, int msg) {
    return 0x3DA260F7;
}
//@@end
//@@8022CF30
extern "C" int fn_8022CF30(EffectObj* obj, int msg, int arg, void* data, float dt);
int fn_8022CF30(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8022CFB8(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}
//@@end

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

extern EffectType lbl_803BD1F8;  // "MCG Ammo"

struct Actor;
Vec3* PlayerGetGunVec(void* p);                                   // 0x800772E0
extern "C" void fn_800E1098(Vec3* out, Vec3* dir, float speed);  // 0x800E1098
extern "C" void fn_800E0E9C(IVec3* out, IVec3* in, int len);     // 0x800E0E9C
extern "C" void fn_800E1020(Vec3* v);                            // 0x800E1020
extern "C" void fn_800C5E00(int obj, int a, int b, int c, int d); // 0x800C5E00
extern "C" void fn_800B4C50(Vec3* pos, int target, int a, int b, float f1, float f2); // 0x800B4C50
extern "C" int fn_8001F928(void* from, void* seg, u32 mask, void* cb, void* hit); // 0x8001F928
extern "C" int fn_80049940(void);                                // 0x80049940
extern "C" float fn_800F7920(int row, u32 key);                  // 0x800F7920
extern "C" void fn_8015AF74(int target, int a, void* obj, int b, int c, int d, int e, int f, int g); // 0x8015AF74
extern "C" void fn_8015AC70(int target, int a, Vec3* pos, int b, int c, int d, int e, int f, int g); // 0x8015AC70
extern "C" u32 fn_8022D4F0(struct QueryBlock48* src, struct QueryBlock48* dst);

// The shot an MCG ammo fire request points at.
struct McgShot {
    u8 pad00[0x30];
    Vec3 pos;               // 0x30
    Vec3 dir;               // 0x3C
    u8 pad48[0x14];
    int unk5C;              // 0x5C
};

struct McgFire {
    McgShot* shot;          // 0x00
    float speed;            // 0x04
    int unk8;               // 0x08
    int unkC;               // 0x0C
    int unk10;              // 0x10
};

// The projectile launch block (0x4C bytes, cleared first).
struct McgLaunch {
    Vec3 pos;               // 0x00
    Vec3 rot;               // 0x0C
    Vec3 vel;               // 0x18
    u8 pad24[0x28];
};

// The shooter the fire request comes from (message 0x400 reply).
struct McgShooter {
    u8 pad000[0x248];
    int obj248;             // 0x248
    u8 pad24C[0x1C6C - 0x24C];
    int useOwn;             // 0x1C6C
    int own1C70;            // 0x1C70
    int own1C74;            // 0x1C74
};

// A hit-test segment and its result (fn_8001F928).
struct McgSegment {
    IVec3 start;
    IVec3 end;
};

struct McgHitObj {
    u8 pad00[0x30];
    int (*handler)(int msg, void* data);  // 0x30
    u8 pad34[4];
    u32 handle;             // 0x38
};

struct McgHit {
    McgHitObj* obj;         // 0x00
    u8 pad04[0x2C];
    IVec3 pos;              // 0x30
    u8 pad3C[0xC];
};

// Message 0x407: damage.
struct McgDamageMsg {
    McgHitObj* obj;         // 0x00
    void* from;             // 0x04
    int target;             // 0x08
    float damage;           // 0x0C
    int unk10;              // 0x10
    u32 type;               // 0x14
    IVec3 pos;              // 0x18
    u8 pad24[0x38];
};

inline void VecScale(Vec3* out, Vec3* v, float s) {
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

inline void VecAdd(Vec3* out, Vec3* a, Vec3* b) {
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

// Fires an MCG round: launches the tracer along the shot direction, hit-tests a 50000-unit ray from the shot
// position and damages what it hits.
void fn_8022CFB8(int target, int busy, void* data, int owner) {
    EffectType* type = &lbl_803BD1F8;
    McgFire* fire = (McgFire*)data;
    McgShot* shot;
    McgLaunch launch;
    McgHit hit;
    McgDamageMsg m;
    Msg400 info;
    MsgResult res;
    McgSegment seg;
    Vec3 rot;
    Vec3 d;
    Vec3 p;

    EffectTypeHash(type);
    shot = fire->shot;
    memset(&launch, 0, 0x4C);
    fn_800E1098(&launch.vel, &shot->dir, fire->speed);
    launch.pos = shot->pos;
    fn_8016D440(&rot, &shot->dir);
    launch.rot = rot;
    if (busy == 0) {
        McgShooter* s;
        Vec3* g;
        Vec3 t;

        SendMsg(target, 0x400, &info);
        s = (McgShooter*)info.actor;
        g = PlayerGetGunVec(s);
        VecScale(&t, g, 1000.0f);
        VecAdd(&launch.vel, &launch.vel, &t);
        if (s->useOwn == 0) {
            fn_800C5E00(s->obj248, 1, fire->unkC, fire->unk10, 0);
        } else {
            fn_800C5E00(s->obj248, 1, s->own1C70, s->own1C74, 0);
        }
        if (info.flags & 2) {
            fn_800B4C50(&shot->pos, target, 1, 0, 1000.0f, 32000.0f);
        }
    }
    SendMsg(target, 0x400, &res);
    seg.start.x = (int)shot->pos.x;
    seg.start.y = (int)shot->pos.y;
    seg.start.z = (int)shot->pos.z;
    seg.end.x = (int)shot->dir.x;
    seg.end.y = (int)shot->dir.y;
    seg.end.z = (int)shot->dir.z;
    fn_800E0E9C(&seg.end, &seg.end, 50000);
    seg.end.x = seg.start.x + seg.end.x;
    seg.end.y = seg.start.y + seg.end.y;
    seg.end.z = seg.start.z + seg.end.z;
    hit.obj = 0;
    if (fn_8001F928(res.p, &seg, 0x10002000, (void*)fn_8022D4F0, &hit)) {
        if (hit.obj != 0) {
            float damage;
            if (fn_80049940()) {
                damage = fn_800F7920(owner, 0xA236FD15);
                if ((int)(hit.obj->handle >> 24) == 2) {
                    damage *= fn_800F7920(owner, 0x36F335AC);
                }
            } else {
                damage = fn_800F7920(owner, 0x269718BC);
                if ((int)(hit.obj->handle >> 24) == 2) {
                    damage *= fn_800F7920(owner, 0x835DD393);
                }
            }
            m.obj = hit.obj;
            m.from = res.p;
            m.target = target;
            m.damage = damage;
            m.type = 0x1F336D;
            m.pos.x = hit.pos.x;
            m.pos.y = hit.pos.y;
            m.pos.z = hit.pos.z;
            hit.obj->handler(0x407, &m);
        }
        d.x = (float)hit.pos.x;
        d.y = (float)hit.pos.y;
        d.z = (float)hit.pos.z;
        d.x -= shot->pos.x;
        d.y -= shot->pos.y;
        d.z -= shot->pos.z;
        fn_800E1020(&d);
    } else {
        hit.pos.x = seg.end.x;
        hit.pos.y = seg.end.y;
        hit.pos.z = seg.end.z;
    }
    if (hit.obj != 0) {
        fn_8015AF74(target, shot->unk5C, hit.obj, 0xFC, 0x32, 4, 0xFC, 0x32, 4);
    } else {
        p.x = (float)hit.pos.x;
        p.y = (float)hit.pos.y;
        p.z = (float)hit.pos.z;
        fn_8015AC70(target, shot->unk5C, &p, 0xFC, 0x32, 4, 0xFC, 0x32, 4);
    }
}
// A 0x48-byte query result block, copied out whole (laid out like u_802A815C's Actor62State, whose
// copy has the same paired word moves).
struct QueryBlock48 {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;  // 0x00
    int p0[2];   // 0x28
    int p1[2];   // 0x30
    int f10;     // 0x38
    int p2[2];   // 0x3C
    int f11;     // 0x44
};

//@@8022D4F0
extern "C" u32 fn_8022D4F0(QueryBlock48* src, QueryBlock48* dst);
u32 fn_8022D4F0(QueryBlock48* src, QueryBlock48* dst) {
    *dst = *src;
    return 1;
}
//@@end
//@@8022D588
extern "C" void fn_8022D588(float dt, Player* p);
void fn_8022D588(float dt, Player* p) {
    p->v638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->vC4 == -1) {
        if (p->v7D0 != 0) {
            PlayerSetValue4(&p->sub7A4, 3);
        } else {
            PlayerSetValue4(&p->sub7A4, 1);
        }
    } else {
        PlayerSetValue4(&p->sub7A4, 0x16);
    }
}
//@@end
//@@8022D624
extern "C" void fn_8022D624(Player* p);
void fn_8022D624(Player* p) {
    p->fn8C = 0;
    if (p->vC4 != -1) {
        p->v98 = p->vC4;
    }
    if (p->v11C != -1) {
        p->vF0 = p->v11C;
    }
}
//@@end
//@@8022D650
extern "C" void fn_8022D650(Player* p);
void fn_8022D650(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->sub7A4, 0x15);
    if (p->v279C == -1 || fn_80175EFC(p->v279C) != 0) {
        PlayerSetValue4(&p->sub7A4, 3);
        fn_80155A84(&p->obj26E0, p->held, 1);
    }
}
//@@end
//@@8022D6D0
extern "C" void fn_8022D6D0(Player* p);
void fn_8022D6D0(Player* p) {
    Player* held = p->held;
    int info;
    int special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[21].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x19;
    p->vF0 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x1C), gMcgHostTypes[21].actions[tbl], special, 0);
    p->vFC = 0x19;
    PlayerSetValue4(&p->sub7A4, 0x15);
}
//@@end
//@@8022D7CC
extern "C" void fn_8022D7CC(float dt, Player* p);
void fn_8022D7CC(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (PlayerGetHeldSlotIndex(p) != 0) {
        PlayerSetValue4(&p->sub7A4, 2);
    } else {
        PlayerSetValue4(&p->sub7A4, 1);
    }
    PlayerInHost((Actor*)p);
}
//@@end
//@@8022D864
extern "C" void fn_8022D864(Player* p);
void fn_8022D864(Player* p) {
    PlayerInHost((Actor*)p);
    p->unk78 = 0;
    p->flags &= ~0x20000;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->target->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(p, 1);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 3);
        }
    }
}
//@@end
//@@8022D954
extern "C" void fn_8022D954(Player* p);
void fn_8022D954(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    if ((p->flags7B4 & 1) != 0) {
        p->flags7B4 &= ~1;
    } else {
        p->flags |= 0x20000;
        p->unk78 = 1;
    }
}
//@@end
//@@8022D9B0
extern "C" void fn_8022D9B0(Player* p);
void fn_8022D9B0(Player* p) {
    int info;
    int special = 0;
    HeldCheckA(p->held, &info, &special);
    int idx = PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[19].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x19;
    HostInfo* host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gMcgHostTypes[19].actions[tbl], 0, 0);
    p->vFC = 0x19;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@8022DB10
extern "C" void fn_8022DB10(Player* p);
void fn_8022DB10(Player* p) {
    fn_80155A84(&p->obj26E0, p->held, 1);
}
//@@end
//@@8022DB3C
extern "C" void fn_8022DB3C(Player* p);
void fn_8022DB3C(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    p->flags |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->sub7A4, 0x13);
}
//@@end
//@@8022DB98
extern "C" void fn_8022DB98(Player* p);
void fn_8022DB98(Player* p) {
    int info;
    int idx;
    Player* held;
    int tbl;
    int special;
    HostInfo* host;
    idx = PlayerInHost((Actor*)p);
    held = p->held;
    tbl = p->hostIndex;
    special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gMcgHostTypes[18].actions[tbl], special, 0);
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x59;
    host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gMcgHostTypes[18].actions[tbl], 0, 0);
    p->vFC = 0x59;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@8022DCF4
extern "C" void fn_8022DCF4(Player* p);
void fn_8022DCF4(Player* p) {
    p->flags &= ~0x40000;
}
//@@end
//@@8022DD04
extern "C" void fn_8022DD04(float dt, Player* p);
void fn_8022DD04(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}
//@@end
// Sets up the host-mode motions for the held weapon: one for the host, one per bone chain (as in
// u_80208238's PlayerBatsqueekWeaponMotionSetup).
static inline void McgWeaponMotionSetup(Player* p) {
    int slot;
    int index;
    int bone;

    PlayerResetGunTimer(p);
    p->flags |= 0x40000;
    fn_80050EB0(p);

    slot = PlayerInHost((Actor*)p);
    index = p->hostIndex;

    p->v98 = fn_800A1BC8(p->hosts[slot]->animA, p->hosts[slot]->animB, gMcgHostTypes[13].actions[index], 0, 0);
    p->vA4 = 0x50;

    if (p->bone26B0 == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone26B0), lbl_8049F398, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->vF0 = fn_800A1BC8(p->hosts[slot]->animA, p->hosts[slot]->animC, gMcgHostTypes[13].actions[index], bone << 1, 0);
    p->fnE4 = (void*)fn_8022E7E0;
    p->vFC = 0x50;
}

//@@8022DD5C
extern "C" void fn_8022DD5C(Player* p);
void fn_8022DD5C(Player* p) {
    int second;
    int first;
    char buf[0x60];

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    McgWeaponMotionSetup(p);
    Fn800F7F5C(first, second, 0x0D19E338, fn_800498D0(p), buf, p->f14FC);
}
//@@end
// With the magazine empty, starts the reload (0x0D19E338) and leaves the fire state; returns whether
// there is ammo left to fire.
static inline int McgCheckAmmo(Player* p) {
    if (p->v314 == 0) {
        int first;
        int second;
        char buf[0x60];

        QueryGet(&first, p->handle, 0x2DA8293C);
        QueryGet(&second, p->handle, 0xDFF3097A);
        Fn800F7F5C(first, second, 0x0D19E338, fn_800498D0(p), buf, p->f14FC);
        PlayerSetValue4(&p->sub7A4, 3);
        return 0;
    }
    PlayerResetGunTimer(p);
    return 1;
}

//@@8022DF48
extern "C" void fn_8022DF48(float dt, Player* p);
void fn_8022DF48(float dt, Player* p) {
    int first;
    int second;

    p->v638 = 1;
    p->flags7B4 &= ~1;
    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->sub7A4, 5);
    if (McgCheckAmmo(p)) {
        if (Fn800F7DEC(first, second, 0x20EE36, fn_800498D0(p), 0) != 0x04A3E183) {
            PlayerSetHeldSlotMode(p, 3);
        }
    } else {
        PlayerSetHeldSlotMode(p, 3);
    }
}
//@@end
//@@8022E1E4
extern "C" void fn_8022E1E4(Player* p);
void fn_8022E1E4(Player* p) {
    Player* t;

    PlayerInHost((Actor*)p);
    t = p->target;
    p->v98 = t->view->anim98;
    p->fn8C = (void*)fn_8022E7E0;
    p->vA4 = 0x11;
    p->vF0 = t->view->anim94;
    p->vFC = 0x11;
}
//@@end
//@@8022E244
extern "C" void fn_8022E244(float dt, Player* p);
void fn_8022E244(float dt, Player* p) {
    int first;
    int second;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);

    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    p->v7D0 = 1;

    float speed;
    {
        float x = p->move394;
        float z = p->move38C;
        speed = __fabsf(z) > __fabsf(x) ? __fabsf(z) : __fabsf(x);
    }

    if (0.0f != speed)
        fn_8008E824(p->unk7C, 0);

    if (0.0f == p->f7D8) {
        PlayerSetHeldSlotMode(p, 0);
        return;
    }

    if ((p->flags678 & 0x80) != 0) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 3);
        return;
    }

    PlayerSetValue4(&p->sub7A4, 3);
    fn_8022E4C4(p);
}
//@@end
//@@8022E40C
extern "C" void fn_8022E40C(Player* p);
void fn_8022E40C(Player* p) {
    p->v98 = -1;
}
//@@end
//@@8022E418
extern "C" void fn_8022E418(float dt, Player* p);
void fn_8022E418(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->flags678 & 0x80) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 1);
    }
    PlayerSetValue4(&p->sub7A4, 1);
    p->v7D0 = 0;
    PlayerSetActionMode(p, 3);
}
//@@end
//@@8022E4B0
extern "C" void fn_8022E4B0(Player* p);
void fn_8022E4B0(Player* p) {
    p->v98 = -1;
    p->v7D0 = 0;
}
//@@end
// Fires one shot (0x96224FCC) with the current query handles.
static inline void McgFire(Player* p) {
    int first;
    int second;
    char buf[0x60];

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    Fn800F7F5C(first, second, 0x96224FCC, fn_800498D0(p), buf, p->f14FC);
}

//@@8022E4C4
int fn_8022E4C4(Player* p) {
    int first;
    int second;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);

    if (p->v314 >= 1) {
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(first, second, 0x20EE36, fn_800498D0(p), 0)) {
        case 0x04A3E183:
            McgFire(p);
            PlayerSetHeldSlotMode(p, 5);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(first, second, 0xE6B71BCC, fn_800498D0(p), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(p, 10);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0x3DA260F7:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else {
        if (p->sub7A4 == 5) {
            PlayerSetHeldSlotMode(p, 3);
        }
    }
    return 0;
}
//@@end
// Message 0xC06: ask the target whether it knows the node for a given message.
struct NodeQuery {
    int unk0;
    int msg;
    int unk8;
    int target;
    int unk10[4];
};

int ActorPlayAnim(int anim, u32 name, int arg);             // 0x800C5654
extern "C" void fn_80048BA8(void* a, void* buf, int flag); // 0x80048BA8
extern "C" int fn_800C5210(int target, int msg, void* data); // 0x800C5210

// Anim-event handler of the MCG host states (Player::fn8C): the node messages of GunMsg (u_800E9418.cpp).
int fn_8022E7E0(int msg, void* data) {
    Player* a = (Player*)data;
    NodeQuery nq;

    nq.target = a->handle;
    nq.msg = msg;
    if (fn_800C5210(a->handle, 0xC06, &nq) == 1) {
        return 0;
    }

    int q1;
    int q2;
    QueryGet(&q1, a->handle, 0x2DA8293C);
    QueryGet(&q2, a->handle, 0xDFF3097A);

    switch (msg) {
    case 0x1B83833F:
        if (a->sub7A4 == 5) {
            PlayerSetActionMode(a, a->v7A8);
        } else if (a->sub7A4 == 8) {
            if (Fn800F7DEC(q1, q2, 0xF829DB93, fn_800498D0(a), 0) != 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 3);
            } else {
                PlayerSetActionMode(a, a->v7A8);
            }
        } else if (a->sub7A4 == 0xD) {
            a->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(a, a->v7A8);
        }
        break;
    case 0x20EE36:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0xF829DB93:
        fn_80048BA8(a, a->buf, 0);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0x9791AF51:
    case 0x96224FCC:
    case 0x42E50A3D:
    case 0x0D19E338:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0xE6B71BCC:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0x968CBE3D:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0x0021D542:
        ActorPlayAnim(a->handle, 0x0021D542, a->handle);
        break;
    }
    return 0;
}
//@@8022EB80
extern "C" void* fn_8022EB80(Player* p);
void* fn_8022EB80(Player* p) {
    return gMcgHostTypes[p->sub7A4].name;
}
//@@end
//@@8022EB9C
extern "C" void fn_8022EB9C(Player* p);
void fn_8022EB9C(Player* p) {
    if (gMcgHostTypes[p->sub7A4].msg) {
        gMcgHostTypes[p->sub7A4].msg(p);
    }
}
//@@end
//@@8022EBE0
extern "C" void fn_8022EBE0(Player* p, int arg, float dt);
void fn_8022EBE0(Player* p, int arg, float dt) {
    if (gMcgHostTypes[p->sub7A4].update) {
        gMcgHostTypes[p->sub7A4].update(p, arg, dt);
    }
}
//@@end
//@@8022EC24
extern "C" void fn_8022EC24(Player* p);
void fn_8022EC24(Player* p) {
    if (gMcgHostTypes[p->sub7A4].enter) {
        gMcgHostTypes[p->sub7A4].enter(p);
    }
}
//@@end
