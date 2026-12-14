// u_800E7E20.cpp (0x800E7E20-0x800E9418), split from the old u_800E1B5C range: a host's states (the same code
// as u_8022CE78.cpp / u_801E72E0.cpp host states).
// Boundary evidence: .rodata pool 0x80345068-0x803450B0 is its own ghost-action table (pointed to by the 0xD8
// byte table 0x8039C498 that fn_800E7E20 reads); the previous file has its own at 0x80344FC8. No .sdata2.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

// The host/player object, as laid out in u_80222D60.cpp's player state callbacks.
struct HostInfo {
    int type;               // 0x00
    u8 pad04[0x14 - 0x04];
    int animA;              // 0x14
    int animB;              // 0x18
    int animC;              // 0x1C
};
// From a shared header: the ghost actions (this file's table is lbl_8039C498).
struct GhostAction {
    const char* name;
    u32 hash;
    int time;
    float range;
    float range2;
    int hostOnly;
};

struct Player {
    u8 pad00[0x24];
    int pos[3];             // 0x24
    int pad30[2];
    int handle;             // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;              // 0x50
    u8 pad54[0x78 - 0x54];
    int unk78;              // 0x78
    u8 pad7C[0x8C - 0x7C];
    void* fn8C;             // 0x8C
    u8 pad90[0x98 - 0x90];
    int v98;                // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int vA4;                // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int vC4;                // 0xC4
    u8 padC8[0xF0 - 0xC8];
    int vF0;                // 0xF0
    u8 padF4[0xFC - 0xF4];
    int vFC;                // 0xFC
    u8 pad100[0x11C - 0x100];
    int v11C;               // 0x11C
    u8 pad120[0x314 - 0x120];
    int v314;               // 0x314
    int v318;               // 0x318
    u8 pad31C[0x638 - 0x31C];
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
    u8 pad7A8[0x7B4 - 0x7A8];
    u32 flags7B4;           // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int v7D0;               // 0x7D0
    u8 pad7D4[0x1288 - 0x7D4];
    GhostAction* actions;   // 0x1288
    int actionTimes[9];     // 0x128C
    u8 pad12B0[0x26C4 - 0x12B0];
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

void PlayerResetGunTimer(void* p);
void DashUpdate(Actor* a);
void PlayerSetValue4(void* p, int v);
void PlayerSelectCollisionUpdate(void* p, float dt);
struct Actor;
extern "C" void fn_800769A0(float dt, void* p);
extern "C" void fn_80155A84(void* a, void* b, int c);
extern "C" int fn_80175EFC(int id);

struct Actor;

struct StateHostModel {
    u8 pad00[0x14];
    int model;            // 0x14
    int animSet;          // 0x18
    int animSet2;         // 0x1C
    int unk20;            // 0x20
    int animSetRun;       // 0x24
};

// A world object the player is attached to (only the fields used here).
struct StateLinkObj {
    u8 pad00[0x38];
    u32 handle;           // 0x38
    u8 pad3C[0x48];
    struct { u8 pad[0x9C]; int anim; }* info;  // 0x84
    u8 pad88[0x1E8];
    u8 conds[4];          // 0x270
};

// The player object (only the fields used here).
struct StatePlayer {
    u8 pad00[0x38];
    int handle;           // 0x38
    u8 pad3C[0x14];
    u32 flags50;          // 0x50
    u8 pad54[0x4];
    int model;            // 0x58
    u8 pad5C[0x1C];
    int unk78;            // 0x78
    u8 pad7C[0x10];
    void* animDone;       // 0x8C
    u8 pad90[0x8];
    int anim;             // 0x98
    u8 pad9C[0x8];
    int animLoop;         // 0xA4
    u8 padA8[0x1C];
    int animC4;           // 0xC4
    u8 padC8[0x1C];
    void* animDone2;      // 0xE4
    u8 padE8[0x8];
    int anim2;            // 0xF0
    u8 padF4[0x8];
    int animLoop2;        // 0xFC
    u8 pad100[0x1C];
    int anim11C;          // 0x11C
    u8 pad120[0x128];
    int unk248;           // 0x248
    u8 pad24C[0xC8];
    int unk314;           // 0x314
    int unk318;           // 0x318
    u8 pad31C[0xC];
    int unk328;           // 0x328
    u8 pad32C[0x60];
    float unk38C;         // 0x38C
    float unk390;         // 0x390
    float unk394;         // 0x394
    float unk398;         // 0x398
    u8 pad39C[0x29C];
    int unk638;           // 0x638
    u8 pad63C[0x3C];
    int unk678;           // 0x678
    u8 pad67C[0x8];
    float unk684;         // 0x684
    u8 pad688[0xB4];
    int animVariant;      // 0x73C
    u8 pad740[0xC];
    int unk74C;           // 0x74C
    int unk750;           // 0x750
    u8 pad754[0x50];
    int state;            // 0x7A4
    int unk7A8;           // 0x7A8
    u8 pad7AC[0x8];
    u32 flags7B4;         // 0x7B4
    u8 pad7B8[0x18];
    int unk7D0;           // 0x7D0
    int unk7D4;           // 0x7D4
    float unk7D8;         // 0x7D8
    int unk7DC;           // 0x7DC
    u8 pad7E0[0x10];
    int unk7F0;           // 0x7F0
    u8 pad7F4[0x14];
    int unk808;           // 0x808
    u8 pad80C[0x1D0];
    int unk9DC;           // 0x9DC
    u8 pad9E0[0xB1C];
    float unk14FC;        // 0x14FC
    u8 pad1500[0x7D4];
    float unk1CD4;        // 0x1CD4
    u8 pad1CD8[0x2C];
    u8 unk1D04[4];        // 0x1D04
    u8 pad1D08[0x964];
    float unk266C;        // 0x266C
    u8 pad2670[0x40];
    int bone;             // 0x26B0
    u8 pad26B4[0x10];
    StateHostModel* hosts[2];  // 0x26C4
    u8 pad26CC[0x14];
    u8 unk26E0[4];        // 0x26E0
    StateLinkObj* unk26E4;     // 0x26E4
    StateLinkObj* link;        // 0x26E8
    u8 pad26EC[0xB0];
    int unk279C;          // 0x279C
};

struct PlayerState {
    void (*enter)(StatePlayer* p);                 // 0x00
    void (*update)(StatePlayer* p, int arg);       // 0x04 (the hook slot type of 0x80394168: (object, int))
    void (*exit)(StatePlayer* p);                  // 0x08
    u32 anims[14];                            // 0x0C
    u32 unk44;                                // 0x44
};

int PlayerInHost(Actor* a);
int HasCondition(void* conds, int id);
void ActorPlayAnim(int handle, unsigned long anim, int a);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int i);
int PlayerGetHeldSlotIndex(void* p);
int GunMsg(int msg, void* data);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* chain, int count);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);

extern "C" {
int fn_800498D0(StatePlayer* p);
int fn_800A1BC8(int model, int set, u32 anim, int a, int b);
StateHostModel* fn_800A384C(StateLinkObj* obj);
int SendMsg(int to, int msg, void* data);

extern PlayerState sGunNodes[25];
extern GhostAction lbl_8039C498[9];
extern int sGunAssetIds[16];
extern int lbl_804D2C34;
int FxStart(void* fx, int a, int b);
int fn_800F7994(int a, u32 b);
void fn_80048BA8(StatePlayer* p, void* buf, int mode);
void fn_80050EB0(StatePlayer* p);

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(u32* anims, int variant) {
    return &anims[variant];
}

// Asks the target for a value; the reply is the first word of the answer string.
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
    int i;
    u32 h;
    if (s == 0) {
        h = 0;
    } else {
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// Rule (b) candidate, needs a Lead/user decision: retail keeps the string pointer below h/i, which GC/1.3.2 only
// produces when the block-form StrHash is inlined through another inline (docs/regalloc.md "StrHash pointer/index swap").
inline u32 ActionNameHash(const char* name) { return StrHash(name); }

// The linked host's animation set and whether it is in condition 11 (only for a host of kind 0x13).
inline void LinkHostSet(StateLinkObj* link, StateHostModel** m, int* blend) {
    if ((int)(link->handle >> 24) == 0x13) {
        *m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            *blend = 1;
        }
    }
}

}

// Hashes the ghost-action names and copies their times to the player.
extern "C" void fn_800E7E20(Player* p);
void fn_800E7E20(Player* p) {
    int i;

    p->actions = lbl_8039C498;
    for (i = 0; i < 9; i++) {
        p->actions[i].hash = ActionNameHash(p->actions[i].name);
        p->actionTimes[i] = p->actions[i].time;
    }
}
//@@800E7EDC
extern "C" void fn_800E7EDC(float dt, Player* p);
void fn_800E7EDC(float dt, Player* p) {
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
//@@800E7F78
extern "C" void fn_800E7F78(Player* p);
void fn_800E7F78(Player* p) {
    p->fn8C = 0;
    if (p->vC4 != -1) {
        p->v98 = p->vC4;
    }
    if (p->v11C != -1) {
        p->vF0 = p->v11C;
    }
}
//@@end
//@@800E7FA4
extern "C" void fn_800E7FA4(Player* p);
void fn_800E7FA4(Player* p) {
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
// twin of u_80192AC4 fn_80192C0C
//@@800E8024
extern "C" void fn_800E8024(StatePlayer* p) {
    StateLinkObj* link = p->link;
    StateHostModel* m;
    int blend = 0;
    u32* anim;

    if ((int)(link->handle >> 24) == 0x13) {
        m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            blend = 1;
        }
    }
    PlayerInHost((Actor*)p);
    anim = StateAnimEntry(sGunNodes[21].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)GunMsg;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(m->model, m->animSet2, *anim, blend, 0);
    p->animLoop2 = 0x19;
    PlayerSetValue4(&p->state, 21);
}
//@@end
extern "C" void fn_800E8120(float dt, Player* p);
void fn_800E8120(float dt, Player* p) {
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
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
}
// twin of u_80192AC4 fn_80192DD8
//@@800E81E8
extern "C" void fn_800E81E8(StatePlayer* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->unk78 = 0;
    p->flags50 &= ~0x20000;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, sGunNodes[20].anims[v], 0, 0);
    p->animDone = (void*)GunMsg;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, sGunNodes[20].anims[v], 0, 0);
    p->animLoop2 = 1;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->unk26E4->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
        if (p->anim == -1) {
            PlayerSetActionMode(p, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(p, 1);
        if (p->anim == -1) {
            PlayerSetActionMode(p, 3);
        }
    }
}
//@@end
//@@800E8358
extern "C" void fn_800E8358(Player* p);
void fn_800E8358(Player* p) {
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
// twin of u_80192AC4 fn_80192FA4
//@@800E83B4
extern "C" void fn_800E83B4(void* raw) {
    u32* anim;
    StateHostModel* m;
    int blend = 0;
    int host;
    LinkHostSet(((StatePlayer*)raw)->link, &m, &blend);
    StatePlayer* p = (StatePlayer*)raw;
    host = PlayerInHost((Actor*)p);
    anim = StateAnimEntry(sGunNodes[19].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)GunMsg;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, *anim, 0, 0);
    p->animLoop2 = 0x19;
    QueryMsg q;
    q.hash = 0x08783452;
    SendMsg(p->link->handle, 0x41E, &q);
    if (*(int*)&q.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@800E8514
extern "C" void fn_800E8514(Player* p);
void fn_800E8514(Player* p) {
    fn_80155A84(&p->obj26E0, p->held, 1);
}
//@@end
//@@800E8540
extern "C" void fn_800E8540(Player* p);
void fn_800E8540(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    p->flags |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->sub7A4, 0x13);
}
//@@end
// twin of u_80192AC4 fn_8019318C
//@@800E859C
extern "C" void fn_800E859C(void* raw) {
    StatePlayer* p = (StatePlayer*)raw;
    StateLinkObj* link;
    StateHostModel* m;
    int host;
    int variant;
    int blend;
    u32* anim;
    host = PlayerInHost((Actor*)p);
    link = p->link;
    variant = p->animVariant;
    blend = 0;
    if ((int)(link->handle >> 24) == 0x13) {
        m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            blend = 1;
        }
    }
    anim = StateAnimEntry(sGunNodes[18].anims, variant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)GunMsg;
    p->animLoop = 0x59;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, *anim, 0, 0);
    p->animLoop2 = 0x59;
    QueryMsg q;
    q.hash = 0x08783452;
    SendMsg(p->link->handle, 0x41E, &q);
    if (*(int*)&q.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end
//@@800E86F8
extern "C" void fn_800E86F8(Player* p);
void fn_800E86F8(Player* p) {
    p->flags &= ~0x40000;
}
//@@end
//@@800E8708
extern "C" void fn_800E8708(float dt, Player* p);
void fn_800E8708(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}
//@@end
// twin of u_80254F54 GunHostState13Enter
extern "C" void fn_800E8760(StatePlayer* a);
void fn_800E8760(StatePlayer* a) {
    StateHostModel* hd;
    int host;
    int weapon;
    int chain;

    PlayerResetGunTimer(a);
    a->flags50 |= 0x40000;
    fn_80050EB0(a);
    host = PlayerInHost((Actor*)a);
    weapon = a->animVariant;
    hd = a->hosts[host];
    a->anim = fn_800A1BC8(hd->model, hd->animSet, sGunNodes[13].anims[weapon], 0, 0);
    a->animLoop = 80;
    if (a->bone == -1) {
        chain = 8;
    } else {
        chain = ModelBoneNodeChain(a->model, ModelBoneName(a->model, a->bone), sGunAssetIds, 16);
        if (chain == -1) {
            chain = 8;
        }
    }
    if (a->flags7B4 & 0x80000) {
        hd = a->hosts[host];
        a->anim2 = fn_800A1BC8(hd->model, hd->animSetRun, sGunNodes[13].anims[weapon], chain * 2, 0);
    } else {
        hd = a->hosts[host];
        a->anim2 = fn_800A1BC8(hd->model, hd->animSet2, sGunNodes[13].anims[weapon], chain * 2, 0);
    }
    a->animDone2 = (void*)GunMsg;
    a->animLoop2 = 80;
}
//@@800E88A0
extern "C" void fn_800E88A0(float dt, Player* p);
void fn_800E88A0(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
    PlayerSetValue4(&p->sub7A4, 3);
}
//@@end
// twin of u_80254F54 GunHostState11Enter
extern "C" void fn_800E8934(StatePlayer* a);
void fn_800E8934(StatePlayer* a) {
    int r1;
    int r2;
    int host;
    int weapon;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 1);
    Fn800F7F5C(r1, r2, 0xBC78F550, fn_800498D0(a), a->unk1D04, a->unk14FC);
    host = PlayerInHost((Actor*)a);
    weapon = a->animVariant;
    a->anim = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet, sGunNodes[11].anims[weapon], 0, 0);
    a->animDone = (void*)GunMsg;
    a->animLoop = 17;
    if (a->flags7B4 & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[11].anims[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[3].anims[weapon], 0, 0)) {
            a->animLoop2 = 1;
        } else {
            a->animLoop2 = 17;
        }
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[11].anims[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[3].anims[weapon], 0, 0)) {
            a->animLoop2 = 1;
        } else {
            a->animLoop2 = 17;
        }
    }
}
//@@800E8BA4
extern "C" void fn_800E8BA4(float dt, Player* p);
void fn_800E8BA4(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
    PlayerSetValue4(&p->sub7A4, 3);
}
//@@end
// twin of u_80254F54 GunHostState10Enter
extern "C" void fn_800E8C38(StatePlayer* a);
void fn_800E8C38(StatePlayer* a) {
    int r1;
    int r2;
    int host;
    int weapon;

    Query(&r1, a->handle, 0x41E, 0x2DA8293C);
    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    fn_80048BA8(a, a->unk1D04, 1);
    Fn800F7F5C(r1, r2, 0x8FDD7599, fn_800498D0(a), a->unk1D04, a->unk14FC);
    host = PlayerInHost((Actor*)a);
    weapon = a->animVariant;
    a->anim = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet, sGunNodes[10].anims[weapon], 0, 0);
    a->animDone = (void*)GunMsg;
    a->animLoop = 17;
    if (a->flags7B4 & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[10].anims[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[3].anims[weapon], 0, 0)) {
            a->animLoop2 = 1;
        } else {
            a->animLoop2 = 17;
        }
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[10].anims[weapon], 0, 0);
        if (a->anim2 == fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[3].anims[weapon], 0, 0)) {
            a->animLoop2 = 1;
        } else {
            a->animLoop2 = 17;
        }
    }
}
// twin of u_80192AC4 fn_801939E4
//@@800E8EA8
extern "C" void fn_800E8EA8(StatePlayer* p) {
    ActorPlayAnim(0x02000000, 0xD39F69B4, fn_800498D0(p));
}
//@@end
// twin of u_800E9418 GunUpdateState2
extern "C" void fn_800E8EDC(float dt, Player* p);
void fn_800E8EDC(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
    PlayerSetValue4(&p->sub7A4, 1);
}
// twin of u_80254F54 GunHostState9Enter
extern "C" void fn_800E8F70(StatePlayer* a);
void fn_800E8F70(StatePlayer* a) {
    int r2;
    int host;
    int weapon;

    Query(&r2, a->handle, 0x41E, 0xDFF3097A);
    host = PlayerInHost((Actor*)a);
    weapon = a->animVariant;
    a->anim = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet, sGunNodes[9].anims[weapon], 0, 0);
    a->animDone = (void*)GunMsg;
    a->animLoop = 16;
    if (a->flags7B4 & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[9].anims[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[9].anims[weapon], 0, 0);
    }
    a->animLoop2 = 16;
    lbl_804D2C34 = fn_800F7994(r2, 0x9D1C245C);
    FxStart((void*)lbl_804D2C34, 0, 0);
}
extern "C" void fn_800E90E0(float dt, Player* p);
void fn_800E90E0(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->sub7A4, 8);
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
    if (p->v318 == 0) {
        PlayerSetValue4(&p->sub7A4, 3);
    } else {
        PlayerResetGunTimer(p);
    }
}
// twin of u_80254F54 GunHostState5Enter (state 8)
extern "C" void fn_800E9198(StatePlayer* a);
void fn_800E9198(StatePlayer* a) {
    int host = PlayerInHost((Actor*)a);
    int weapon = a->animVariant;

    a->anim = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet, sGunNodes[8].anims[weapon], 0, 0);
    a->animDone = (void*)GunMsg;
    a->animLoop = 1;
    if (a->flags7B4 & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[8].anims[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[8].anims[weapon], 0, 0);
    }
    a->animLoop2 = 1;
}
extern "C" void fn_800E927C(float dt, Player* p);
void fn_800E927C(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->sub7A4, 5);
    if (p->hosts[1] != 0 && *(int*)((char*)p->hosts[1] + 0x12C) != 0xA921FADD) {
        p->flags7B4 &= ~0x200000;
    }
    DashUpdate((Actor*)p);
    if (p->v314 == 0) {
        PlayerSetValue4(&p->sub7A4, 3);
    } else {
        PlayerResetGunTimer(p);
    }
}
// twin of u_80254F54 GunHostState5Enter
extern "C" void fn_800E9334(StatePlayer* a);
void fn_800E9334(StatePlayer* a) {
    int host = PlayerInHost((Actor*)a);
    int weapon = a->animVariant;

    a->anim = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet, sGunNodes[5].anims[weapon], 0, 0);
    a->animDone = (void*)GunMsg;
    a->animLoop = 1;
    if (a->flags7B4 & 0x80000) {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSetRun, sGunNodes[5].anims[weapon], 0, 0);
    } else {
        a->anim2 = fn_800A1BC8(a->hosts[host]->model, a->hosts[host]->animSet2, sGunNodes[5].anims[weapon], 0, 0);
    }
    a->animLoop2 = 1;
}

