// u_8015DCAC.cpp: the weapon node states of the RPG host (0x8015DCAC-0x80160188), split from u_8015C79C.
// Every function here is a callback of the weapon node table at 0x803A7128 (25 entries of enter, update and message
// callbacks, defined in reverse order); the table has exactly the shape and the empty slots of the gun-with-grenade
// host table (0x803BF068) and these states are the gun-host states of u_80254F54.cpp node by node, followed by the
// same three fire/grenade/reload checks. In u_80254F54.cpp the message handler and the four type callbacks follow
// in the same file; here they are u_80160188.cpp (WeaponMsg, WeaponNode*), which has the only string pool and no
// pool before it, so u_8015DCAC and u_80160188 are most likely one source file (boundary move left to the Lead).
// Own data: .sdata 0x804D2F70-0x804D2F80 and .sdata2 0x804D7E10-0x804D7E30 (a third 0.0f after RPG's and Rocket's).
// Names are descriptive guesses (parallel to the GunHost names of u_80254F54.cpp); the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_80019A04();
int fn_800F8AF4(int id);
void fn_80175D90(void* p);
void fn_80175EE4(void* p);
}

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

// ---------------------------------------------------------------------------------------------------
// 0x8025643C-0x8025808C: the gun-with-grenade host states (aim, fire, reload, grenade throw) and the
// per-host-type table callbacks. Its own string pool ("gun_empty"), host table (0x803BF068) and
// .sdata2 constants (0x804D9E98-0x804D9EBC) suggest it is a file of its own.

struct Actor;

// Per-host-type behaviour table (25 entries at 0x803BF068).
struct HostType {
    void (*enter)(Actor* actor);
    void (*update)(Actor* actor, int arg, float dt);
    void (*msg)(Actor* actor);
    u32 actions[14];
    void* name;
};

extern HostType sWeaponNodes[];

// The host's per-instance animation block, reached through the actor's host array.
struct HostData {
    char pad00[0x14];
    int set;              // 0x14
    int aim;              // 0x18
    int walk;             // 0x1C
    int unk20;
    int run;              // 0x24
};

typedef int (*HostMsgFunc)(int msg, void* data);

struct Actor {
    char pad0[0x24];
    int pos[3];           // 0x24
    char pad30[0x38 - 0x30];
    int handle;           // 0x38
    char pad3C[0x50 - 0x3C];
    u32 flags50;          // 0x50
    char pad54[0x58 - 0x54];
    int model58;          // 0x58
    char pad5C[0x78 - 0x5C];
    int unk78;            // 0x78
    int model;            // 0x7C
    char pad80[0x8C - 0x80];
    HostMsgFunc msgHandler;  // 0x8C
    char pad90[0x98 - 0x90];
    int anim;             // 0x98
    char pad9C[0xA4 - 0x9C];
    int animMode;         // 0xA4
    char padA8[0xC4 - 0xA8];
    int prevAnim;         // 0xC4
    char padC8[0xE4 - 0xC8];
    HostMsgFunc msgHandler2;  // 0xE4
    char padE8[0xF0 - 0xE8];
    int anim2;            // 0xF0
    char padF4[0xFC - 0xF4];
    int animMode2;        // 0xFC
    char pad100[0x11C - 0x100];
    int prevAnim2;        // 0x11C
    char pad120[0x270 - 0x120];
    char conditions[0x2F4 - 0x270];  // 0x270
    char timer[0x314 - 0x2F4];  // 0x2F4
    int ammo;             // 0x314
    int grenades;         // 0x318
    char pad31C[4];
    int pressed;          // 0x320
    u32 pressed2;         // 0x324
    int unk328;           // 0x328
    char pad32C[0x38C - 0x32C];
    float move[4];        // 0x38C
    char pad39C[0x588 - 0x39C];
    int mode;             // 0x588
    char pad58C[0x5E8 - 0x58C];
    float hold;           // 0x5E8
    char pad5EC[0x638 - 0x5EC];
    int unk638;           // 0x638
    char pad63C[0x678 - 0x63C];
    u32 flags678;         // 0x678
    char pad67C[0x73C - 0x67C];
    int weapon;           // 0x73C
    char pad740[0x7A4 - 0x740];
    int type;             // 0x7A4
    int nextType;         // 0x7A8
    char pad7AC[8];
    u32 flags;            // 0x7B4
    char pad7B8[0x7D0 - 0x7B8];
    int unk7D0;           // 0x7D0
    int variant;          // 0x7D4
    float unk7D8;         // 0x7D8
    char pad7DC[0x800 - 0x7DC];
    float aim;            // 0x800
    char pad804[0x14FC - 0x804];
    float speed;          // 0x14FC
    char pad1500[0x1D04 - 0x1500];
    char buf[0x50];       // 0x1D04
    float bufAim;         // 0x1D54
    char pad1D58[0x26B0 - 0x1D58];
    int bone;             // 0x26B0
    char pad26B4[0x26C4 - 0x26B4];
    HostData* hosts[7];   // 0x26C4
    char grab[4];         // 0x26E0
    Actor* holder;        // 0x26E4
    Actor* host;          // 0x26E8
    char pad26EC[0x279C - 0x26EC];
    int unk279C;          // 0x279C
};

extern "C" {
int fn_800498D0(Actor* a);
int fn_800A1BC8(int set, int anim, u32 action, int a, int b);
int fn_802A1D04(void);
float fn_800699B8(Actor* a);
void fn_800699A8(void* timer);
void fn_8008E824(int model, int a);
int fn_800F7994(int a, u32 b);
int fn_800C5210(int to, int msg, void* data);
void fn_80048BA8(Actor* a, void* buf, int mode);
int rand(void);
void fn_800769A0(Actor* a, float dt);
HostData* fn_800A384C(Actor* a);
void fn_80155A84(void* grab, Actor* host, int a);
int fn_80175EFC(int a);
void fn_80050EB0(Actor* a);
}
void PlayerSelectCollisionUpdate(void* owner, float dt);
void PlayerResetGunTimer(void* owner);
void PlayerSetValue4(void* owner, int value);
void PlayerSetHeldSlotIndex(void* owner, int index);
int PlayerGetHeldSlotIndex(void* owner);
void PlayerSetActionMode(void* owner, int mode);
void PlayerSetHeldSlotMode(void* owner, int mode);

int HasCondition(void* conditions, int which);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* chain, int count);
extern int lbl_804D2F74;
extern int lbl_804D2F78;

int ActorPlayAnim(int actor, u32 anim, int arg);
void DashUpdate(Actor* a);
int PlayerInHost(Actor* a);
extern "C" int SendMsg(int to, int msg, void* data);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
void* FxFind(const char* name);
extern "C" int FxStart(void* fx, int a, int b);
extern int lbl_804D2F70;

struct MsgQuery {
    int unk0;
    u32 hash;
    int unk8;
    int result;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
};

inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

inline void QueryValue(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

int WeaponStateCheckGrenade(Actor* a);
int WeaponStateCheckGun(Actor* a);
int WeaponStateCheckReload(Actor* a, float dt);
int WeaponMsg(int msg, void* data);

int AssetFind(u32 table, u32 key);

extern "C" {
void fn_8016D440(Vec3* out, Vec3* in);
int fn_8016F120(void* fx, int* pos);
void fn_8016EEF4(int handle);
void fn_800E0E9C(int* out, int* in, int scale);
}

// The kind of object a handle refers to (its top byte).
inline int HandleKind(int handle) {
    return (u32)handle >> 24;
}

extern int gGrenadeSounds[16];  // the host's sounds (GrenadeFx.cpp)

void WeaponState22Update(Actor* a, float dt) {
    a->unk638 = 0;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (a->prevAnim == -1) {
        if (a->unk7D0 != 0) {
            PlayerSetValue4(&a->type, 3);
        } else {
            PlayerSetValue4(&a->type, 1);
        }
    } else {
        PlayerSetValue4(&a->type, 22);
    }
}

void WeaponState22Enter(Actor* a) {
    a->msgHandler = 0;
    if (a->prevAnim != -1) {
        a->anim = a->prevAnim;
    }
    if (a->prevAnim2 != -1) {
        a->anim2 = a->prevAnim2;
    }
}

void WeaponState21Update(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags &= ~1;
    PlayerSetValue4(&a->type, 21);
    if (a->unk279C == -1 || fn_80175EFC(a->unk279C) != 0) {
        PlayerSetValue4(&a->type, 3);
        fn_80155A84(a->grab, a->host, 1);
    }
}

void WeaponState21Enter(Actor* a) {
    Actor* h = a->host;
    HostData* hd;
    int cond = 0;
    int weapon;

    if (HandleKind(h->handle) == 0x13) {
        hd = fn_800A384C(h);
        if (HasCondition(h->conditions, 11)) {
            cond = 1;
        }
    }
    PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(hd->set, hd->aim, sWeaponNodes[21].actions[weapon], cond, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 25;
    a->anim2 = fn_800A1BC8(hd->set, hd->walk, sWeaponNodes[21].actions[weapon], cond, 0);
    a->animMode2 = 25;
    PlayerSetValue4(&a->type, 21);
}

void WeaponState20Update(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (PlayerGetHeldSlotIndex(a)) {
        PlayerSetValue4(&a->type, 2);
    } else {
        PlayerSetValue4(&a->type, 1);
    }
    PlayerInHost(a);
    DashUpdate(a);
}

void WeaponState20Enter(Actor* a) {
    int host = PlayerInHost(a);
    int weapon = a->weapon;

    a->unk78 = 0;
    a->flags50 &= ~0x20000;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[20].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 1;
    a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[20].actions[weapon], 0, 0);
    a->animMode2 = 1;
    {
        QueryMsg m;

        m.hash = 0x08783452;
        SendMsg(a->holder->handle, 0x41E, &m);
        if (*(int*)&m.result != 0) {
            PlayerSetHeldSlotIndex(a, 0);
            if (a->anim == -1) {
                PlayerSetActionMode(a, 1);
            }
        } else {
            PlayerSetHeldSlotIndex(a, 1);
            if (a->anim == -1) {
                PlayerSetActionMode(a, 3);
            }
        }
    }
}

void WeaponState19Update(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    if (a->flags & 1) {
        a->flags &= ~1;
    } else {
        a->flags50 |= 0x20000;
        a->unk78 = 1;
    }
}

static inline void WeaponDataOf(Actor* h, HostData** hd, int* cond) {
    if (HandleKind(h->handle) == 0x13) {
        *hd = fn_800A384C(h);
        if (HasCondition(h->conditions, 11)) {
            *cond = 1;
        }
    }
}

void WeaponState19Enter(Actor* a) {
    HostData* hd;
    int host;
    int weapon;
    int cond = 0;

    WeaponDataOf(a->host, &hd, &cond);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(hd->set, hd->aim, sWeaponNodes[19].actions[weapon], cond, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 25;
    a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[19].actions[weapon], 0, 0);
    a->animMode2 = 25;
    {
        QueryMsg m;

        m.hash = 0x08783452;
        SendMsg(a->host->handle, 0x41E, &m);
        if (*(int*)&m.result != 0) {
            PlayerSetHeldSlotIndex(a, 0);
        } else {
            PlayerSetHeldSlotIndex(a, 1);
        }
    }
}

void WeaponState18Msg(Actor* a) {
    fn_80155A84(a->grab, a->host, 1);
}

void WeaponState18Update(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags &= ~1;
    a->flags50 |= 0x20000;
    a->unk78 = 1;
    PlayerSetValue4(&a->type, 19);
}

void WeaponState18Enter(Actor* a) {
    int host = PlayerInHost(a);
    Actor* h = a->host;
    HostData* hd;
    int weapon = a->weapon;
    int cond = 0;

    if (HandleKind(h->handle) == 0x13) {
        hd = fn_800A384C(h);
        if (HasCondition(h->conditions, 11)) {
            cond = 1;
        }
    }
    a->anim = fn_800A1BC8(hd->set, hd->aim, sWeaponNodes[18].actions[weapon], cond, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 89;
    a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[18].actions[weapon], 0, 0);
    a->animMode2 = 89;
    {
        QueryMsg m;

        m.hash = 0x08783452;
        SendMsg(a->host->handle, 0x41E, &m);
        if (*(int*)&m.result != 0) {
            PlayerSetHeldSlotIndex(a, 0);
        } else {
            PlayerSetHeldSlotIndex(a, 1);
        }
    }
}

void WeaponState13Msg(Actor* a) {
    a->flags50 &= ~0x40000;
}

void WeaponState13Update(Actor* a, float dt) {
    PlayerResetGunTimer(a);
    a->unk638 = 1;
    a->flags &= ~1;
    PlayerSelectCollisionUpdate(a, dt);
}

void WeaponState13Enter(Actor* a) {
    HostData* hd;
    int host;
    int weapon;
    int chain;

    PlayerResetGunTimer(a);
    a->flags50 |= 0x40000;
    fn_80050EB0(a);
    host = PlayerInHost(a);
    weapon = a->weapon;
    hd = a->hosts[host];
    a->anim = fn_800A1BC8(hd->set, hd->aim, sWeaponNodes[13].actions[weapon], 0, 0);
    a->animMode = 80;
    if (a->bone == -1) {
        chain = 8;
    } else {
        chain = ModelBoneNodeChain(a->model58, ModelBoneName(a->model58, a->bone), gGrenadeSounds, 16);
        if (chain == -1) {
            chain = 8;
        }
    }
    if (a->flags & 0x80000) {
        hd = a->hosts[host];
        a->anim2 = fn_800A1BC8(hd->set, hd->run, sWeaponNodes[13].actions[weapon], chain * 2, 0);
    } else {
        hd = a->hosts[host];
        a->anim2 = fn_800A1BC8(hd->set, hd->walk, sWeaponNodes[13].actions[weapon], chain * 2, 0);
    }
    a->msgHandler2 = WeaponMsg;
    a->animMode2 = 80;
}

void WeaponState11Update(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->type, 3);
}

void WeaponState11Enter(Actor* a) {
    int r1;
    int r2;
    int host;
    int weapon;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    fn_80048BA8(a, a->buf, 1);
    Fn800F7F5C(r1, r2, 0xBC78F550, fn_800498D0(a), a->buf, a->speed);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[11].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 17;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[11].actions[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[3].actions[weapon], 0, 0)) {
            a->animMode2 = 1;
        } else {
            a->animMode2 = 17;
        }
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[11].actions[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[3].actions[weapon], 0, 0)) {
            a->animMode2 = 1;
        } else {
            a->animMode2 = 17;
        }
    }
}

void WeaponState10Update(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->type, 3);
}

void WeaponState10Enter(Actor* a) {
    int r1;
    int r2;
    int host;
    int weapon;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    fn_80048BA8(a, a->buf, 1);
    Fn800F7F5C(r1, r2, 0x8FDD7599, fn_800498D0(a), a->buf, a->speed);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[10].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 17;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[10].actions[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[3].actions[weapon], 0, 0)) {
            a->animMode2 = 1;
        } else {
            a->animMode2 = 17;
        }
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[10].actions[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[3].actions[weapon], 0, 0)) {
            a->animMode2 = 1;
        } else {
            a->animMode2 = 17;
        }
    }
}

void WeaponState9Msg(Actor* a) {
    ActorPlayAnim(0x2000000, 0xD39F69B4, fn_800498D0(a));
}

void WeaponState9Update(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->type, 1);
}

void WeaponState9Enter(Actor* a) {
    int r2;
    int host;
    int weapon;

    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[9].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 16;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[9].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[9].actions[weapon], 0, 0);
    }
    a->animMode2 = 16;
    lbl_804D2F74 = fn_800F7994(r2, 0x9D1C245C);
    FxStart((void*)lbl_804D2F74, 0, 0);
}

void WeaponState8Update(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->type, 8);
    DashUpdate(a);
    if (a->grenades == 0) {
        PlayerSetValue4(&a->type, 3);
    } else {
        PlayerResetGunTimer(a);
    }
}

void WeaponState8Enter(Actor* a) {
    int r2;
    int host;
    int weapon;

    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[8].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 1;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[8].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[8].actions[weapon], 0, 0);
    }
    a->msgHandler2 = 0;
    a->animMode2 = 1;
    lbl_804D2F78 = fn_800F7994(r2, 0x6E56393C);
    fn_8016F120((void*)lbl_804D2F78, a->pos);
}

void WeaponState5Update(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    PlayerSetValue4(&a->type, 5);
    DashUpdate(a);
    if (a->ammo == 0 || a->grenades != 0) {
        PlayerSetValue4(&a->type, 3);
    } else {
        PlayerResetGunTimer(a);
    }
}

void WeaponState5Enter(Actor* a) {
    int host = PlayerInHost(a);
    int weapon = a->weapon;

    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[5].actions[weapon], 0, 0);
    a->msgHandler = WeaponMsg;
    a->animMode = 1;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[5].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[5].actions[weapon], 0, 0);
    }
    a->animMode2 = 1;
}

void WeaponAimUpdate(Actor* a, float dt) {
    int r1;
    int r2;
    float m;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    a->unk7D0 = 1;
    {
        float z = a->move[2];
        float x = a->move[0];

        m = __fabsf(x) > __fabsf(z) ? __fabsf(x) : __fabsf(z);
    }
    if (m != 0.0f) {
        fn_8008E824(a->model, 0);
    }
    if (a->unk7D8 == 0.0f) {
        PlayerSetHeldSlotMode(a, 0);
    } else if (a->flags678 & 0x80) {
        a->flags678 &= ~0x80;
        PlayerSetActionMode(a, 3);
    } else {
        PlayerSetValue4(&a->type, 3);
        DashUpdate(a);
        if (!WeaponStateCheckGrenade(a) && !WeaponStateCheckGun(a)) {
            WeaponStateCheckReload(a, dt);
        }
    }
}

void WeaponAimEnter(Actor* a) {
    int weapon;
    int r1;
    int r2;
    int host;
    int empty;
    int r;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    host = PlayerInHost(a);
    weapon = a->weapon;
    r = Fn800F7DEC(r1, r2, 0x0020EE36, fn_800498D0(a), 0);
    empty = 0;
    if (r == 0xC0BECF7E || r == 0x11D2C025) {
        empty = 1;
    }
    a->anim = -1;
    while (a->anim == -1) {
        a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[3].actions[weapon], empty, 0);
        a->msgHandler = WeaponMsg;
        a->animMode = 1;
        if (a->anim == -1 && empty) {
            empty = 0;
        }
    }
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[3].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[3].actions[weapon], 0, 0);
    }
    a->animMode2 = 1;
}

void WeaponSignal(Actor* a) {
    ActorPlayAnim(0x2000000, 0x8B3A27A3, fn_800498D0(a));
}

void WeaponIdleUpdate(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    DashUpdate(a);
    PlayerSetValue4(&a->type, 3);
}

void WeaponFireEnter(Actor* a) {
    int r2;
    int host;
    int weapon;

    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    host = PlayerInHost(a);
    weapon = a->weapon;
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[2].actions[weapon], 0, 0);
    a->animMode = 16;
    a->msgHandler = WeaponMsg;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[2].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[2].actions[weapon], 0, 0);
    }
    a->animMode2 = 16;
    lbl_804D2F70 = fn_800F7994(r2, 0xAFEF562B);
    FxStart((void*)lbl_804D2F70, 0, 0);
}

void WeaponFireUpdate(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    fn_800769A0(a, dt);
    PlayerSelectCollisionUpdate(a, dt);
    if (a->flags678 & 0x80) {
        a->flags678 &= ~0x80;
        PlayerSetActionMode(a, 1);
    }
    PlayerSetValue4(&a->type, 1);
    a->unk7D0 = 0;
    DashUpdate(a);
    if (!WeaponStateCheckGun(a) && !WeaponStateCheckGrenade(a) && (a->pressed & 1)) {
        if (a->unk7D0 == 0) {
            PlayerSetHeldSlotMode(a, 2);
        } else {
            PlayerSetHeldSlotMode(a, 9);
        }
    }
}

void WeaponIdleEnter(Actor* a) {
    int host = PlayerInHost(a);
    int weapon = a->weapon;

    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[1].actions[weapon], 0, 0);
    a->animMode = 1;
    a->msgHandler = 0;
    if (a->flags & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->run, sWeaponNodes[1].actions[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->walk, sWeaponNodes[1].actions[weapon], 0, 0);
    }
    a->msgHandler2 = WeaponMsg;
    a->animMode2 = 1;
    a->unk7D0 = 0;
}

void WeaponStop(Actor* a) {
    PlayerResetGunTimer(a);
}

void WeaponWalkUpdate(Actor* a, float dt) {
    a->unk638 = 1;
    a->flags &= ~1;
    a->unk7D0 = 1;
    PlayerSetValue4(&a->type, 3);
    DashUpdate(a);
    if (!WeaponStateCheckGun(a) && !WeaponStateCheckGrenade(a)) {
        WeaponStateCheckReload(a, dt);
    }
    if (a->move[2] != 0.0f || a->move[0] != 0.0f || a->move[1] != 0.0f || a->move[3] != 0.0f || a->unk328 != 0) {
        PlayerSetActionMode(a, 3);
    }
}

void WeaponThrowEnter(Actor* a) {
    int r1;
    int r2;
    int host;
    int r;
    int walk;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    r = Fn800F7DEC(r1, r2, 0x0020EE36, fn_800498D0(a), 0);
    if (r == 0xC0BECF7E || r == 0x11D2C025) {
        a->variant = 2;
    } else if (rand() / 32767.0f >= 0.5f) {
        a->variant = 0;
    } else {
        a->variant = 1;
    }
    host = PlayerInHost(a);
    a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[0].actions[0], a->variant, 0);
    if (a->anim == -1) {
        a->variant = 0;
        a->anim = fn_800A1BC8(a->hosts[host]->set, a->hosts[host]->aim, sWeaponNodes[0].actions[0], a->variant, 0);
    }
    a->msgHandler = WeaponMsg;
    a->animMode = 1;
    {
        HostData* h = a->hosts[host];
        int set = h->set;

        if (a->flags & 0x80000) {
            walk = h->run;
        } else {
            walk = h->walk;
        }
        a->anim2 = fn_800A1BC8(set, walk, sWeaponNodes[0].actions[0], a->variant, 0);
    }
    if (a->anim2 == -1) {
        a->variant = 0;
        a->anim2 = fn_800A1BC8(a->hosts[host]->set, walk, sWeaponNodes[0].actions[0], a->variant, 0);
    }
    a->msgHandler2 = WeaponMsg;
    a->animMode2 = 1;
}

int WeaponStateCheckReload(Actor* a, float dt) {
    int r1;
    int r2;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    if (a->mode == 5 || a->mode == 4) {
        if (a->pressed & 1) {
            PlayerResetGunTimer(a);
            if (a->unk7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            return 1;
        }
        if (a->pressed2 & 1) {
            PlayerResetGunTimer(a);
            if (Fn800F7DEC(r1, r2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 10);
                return 1;
            }
            if (Fn800F7DEC(r1, r2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 11);
                return 1;
            }
        }
    } else if (a->pressed != 0) {
        PlayerResetGunTimer(a);
        a->hold += dt;
        if (fn_800699B8(a) == 1.0f) {
            if (a->unk7D0 == 0) {
                PlayerSetHeldSlotMode(a, 2);
            } else {
                PlayerSetHeldSlotMode(a, 9);
            }
            fn_800699A8(a->timer);
            return 1;
        }
    } else {
        float t = fn_800699B8(a);
        if (t > -1.0f && t < 0.0f) {
            if (Fn800F7DEC(r1, r2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 10);
                fn_800699A8(a->timer);
                return 1;
            }
            if (Fn800F7DEC(r1, r2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 11);
                fn_800699A8(a->timer);
                return 1;
            }
        }
        fn_800699A8(a->timer);
    }
    return 0;
}

int WeaponStateCheckGrenade(Actor* a) {
    int r1;
    int r2;
    int r;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    if (a->grenades >= 1) {
        if (a->type == 1) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        PlayerResetGunTimer(a);
        r = Fn800F7DEC(r1, r2, 0xF829DB93, fn_800498D0(a), 0);
        switch (r) {
        case 0x04A3E183:
            if (a->type != 8) {
                PlayerSetHeldSlotMode(a, 8);
                return 1;
            }
            break;
        case 0xC0BECF7E:
            if (Fn800F7DEC(r1, r2, 0x968CBE3D, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 11);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                QueryValue(a->handle, 0x7FFCFD4F, 0x91A0CEF7);
            }
            if (a->type == 8) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        case 0x3DA260F7:
            if (a->type == 8) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        }
    } else if (a->type == 8) {
        PlayerSetHeldSlotMode(a, 3);
    }
    return 0;
}

int WeaponStateCheckGun(Actor* a) {
    int r1;
    int r2;
    int r;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    if (a->ammo >= 1) {
        if (a->type == 1) {
            PlayerSetHeldSlotMode(a, 2);
            return 1;
        }
        PlayerResetGunTimer(a);
        r = Fn800F7DEC(r1, r2, 0x0020EE36, fn_800498D0(a), 0);
        switch (r) {
        case 0x04A3E183:
            PlayerSetHeldSlotMode(a, 5);
            PlayerSetValue4(&a->type, 5);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(r1, r2, 0xE6B71BCC, fn_800498D0(a), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 10);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                QueryValue(a->handle, 0x7FFCFD4F, 0x91A0CEF7);
            }
            if (a->type == 5) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        case 0x3DA260F7:
            if (a->type == 5) {
                PlayerSetHeldSlotMode(a, 3);
            }
            break;
        }
    } else if (a->type == 5) {
        PlayerSetHeldSlotMode(a, 3);
    }
    return 0;
}
