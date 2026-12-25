// u_8027C650.cpp: game code after the ODE files (0x8027C650-0x8027D3EC): player/possession state handlers
// (they work on a large actor through PlayerSetValue4 / PlayerSelectCollisionUpdate and the 25-entry state
// table at 0x803C0570). Names are descriptive guesses.
// Split from u_80277600: fn_8027C650 is the first non-ODE function (game calls only; ODE util.cpp ends with
// fn_8027C240); this part reads game .data (0x803C0570, 0x80393D7C) and .sdata2 0x804DA3B8 only.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

struct ActorBig {
    u8 pad00[0x50];
    u32 flags50;            // 0x050
    u8 pad54[0x44];
    int target;             // 0x098
    u8 pad9C[0x5DC];
    u32 flags678;           // 0x678
    u8 pad67C[0x128];
    int stateIndex;         // 0x7A4
    u8 pad7A8[0x28];
    int timer;              // 0x7D0
};

extern float lbl_804D3780;
extern "C" int lbl_804A31C8[16];

// Functions called from other units under their placeholder names.
extern "C" void fn_8027D3E4(float v);

struct Actor;

struct HostModel {
    u8 pad00[0x14];
    int model;            // 0x14
    int animSet;          // 0x18
    int animSet2;         // 0x1C
};

// A world object the player is attached to (only the fields used here).
struct LinkObj {
    u8 pad00[0x38];
    u32 handle;           // 0x38
    u8 pad3C[0x48];
    struct { u8 pad[0x9C]; int anim; }* info;  // 0x84
    u8 pad88[0x1E8];
    u8 conds[4];          // 0x270
};

// The player object (only the fields used here).
struct Player {
    u8 pad00[0x38];
    int handle;           // 0x38
    u8 pad3C[0x14];
    u32 flags50;          // 0x50
    u8 pad54[0x4];
    int model;            // 0x58
    u8 pad5C[0x1C];
    int unk78;            // 0x78
    int unk7C;            // 0x7C
    u8 pad80[0xC];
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
    HostModel* hosts[2];  // 0x26C4
    u8 pad26CC[0x14];
    u8 unk26E0[4];        // 0x26E0
    LinkObj* unk26E4;     // 0x26E4
    LinkObj* link;        // 0x26E8
    u8 pad26EC[0xB0];
    int unk279C;          // 0x279C
};

struct PlayerState {
    void (*enter)(Player* p);                 // 0x00
    void (*update)(Player* p, int arg);       // 0x04 (the hook slot type of 0x80394168: (object, int))
    void (*exit)(Player* p);                  // 0x08
    u32 anims[14];                            // 0x0C
    u32 unk44;                                // 0x44
};

void PlayerResetGunTimer(void* p);
void PlayerSelectCollisionUpdate(void* p, float dt);
void PlayerSetValue4(void* p, int v);
int PlayerInHost(Actor* a);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* out, int max);
int HasCondition(void* conds, int id);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int i);
void PlayerUpdateMotionSeek(float dt, Player* p);
int GhostNotify(void* p, int mode, int unused);

extern "C" {
void fn_80155A84(void* a, int b, int c);
void fn_800769A0(Player* p, float dt);
int fn_800A1BC8(int model, int set, u32 anim, int a, int b);
int fn_8027D1E8(int msg, void* data);  // the imp action-message handler (defined below)
HostModel* fn_800A384C(LinkObj* obj);
int SendMsg(int to, int msg, void* data);
void fn_80050EB0(Player* p);
int fn_80175EFC(int slot);
void fn_8008E824(int a, int b);

extern PlayerState lbl_803C0570[25];

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(u32* anims, int variant) {
    return &anims[variant];
}

// Asks the target for a value; the reply is the first word of the answer string.
inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg query;
    query.hash = hash;
    *(int*)&query.result = 0;
    query.unk8 = 0;
    SendMsg(target, 0x41E, &query);
    *out = *(int*)&query.result;
}

// The linked host's animation set and whether it is in condition 11 (only for a host of kind 0x13).
inline void LinkHostSet(LinkObj* link, HostModel** m, int* blend) {
    if ((int)(link->handle >> 24) == 0x13) {
        *m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            *blend = 1;
        }
    }
}

}

// The state functions sit in an extern "C" { } block: defined as `extern "C" void f() {}`, the ones with a
// QueryMsg local are held back by CW and emitted out of order (docs/matching-tricks.md, template block order).
extern "C" {

// twin of u_80192AC4 fn_80192AC4
void fn_8027C650(Player* p, float dt) {
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->animC4 == -1) {
        if (p->unk7D0 != 0) {
            PlayerSetValue4(&p->state, 3);
        } else {
            PlayerSetValue4(&p->state, 1);
        }
    } else {
        PlayerSetValue4(&p->state, 22);
    }
}

// twin of u_80192AC4 fn_80192B60
void fn_8027C6EC(Player* p) {
    p->animDone = 0;
    if (p->animC4 != -1) {
        p->anim = p->animC4;
    }
    if (p->anim11C != -1) {
        p->anim2 = p->anim11C;
    }
}

// twin of u_80192AC4 fn_80192B8C
void fn_8027C718(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->state, 21);
    if (p->unk279C == -1 || fn_80175EFC(p->unk279C) != 0) {
        PlayerSetValue4(&p->state, 3);
        fn_80155A84(p->unk26E0, (int)p->link, 1);
    }
}

// twin of u_80192AC4 fn_80192C0C
void fn_8027C798(Player* p) {
    LinkObj* link = p->link;
    HostModel* m;
    int blend = 0;
    u32* anim;

    if ((int)(link->handle >> 24) == 0x13) {
        m = fn_800A384C(link);
        if (HasCondition(link->conds, 11)) {
            blend = 1;
        }
    }
    PlayerInHost((Actor*)p);
    anim = StateAnimEntry(lbl_803C0570[21].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_8027D1E8;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(m->model, m->animSet2, *anim, blend, 0);
    p->animLoop2 = 0x19;
    PlayerSetValue4(&p->state, 21);
}

void fn_8027C894(Player* p, float dt) {
    PlayerResetGunTimer(p);
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerUpdateMotionSeek(dt, p);
    PlayerSetValue4(&p->state, 2);
    PlayerInHost((Actor*)p);
}

// twin of u_80192AC4 fn_80192DD8
void fn_8027C90C(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->unk78 = 0;
    p->flags50 &= ~0x20000;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803C0570[20].anims[v], 0, 0);
    p->animDone = (void*)fn_8027D1E8;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803C0570[20].anims[v], 0, 0);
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

// twin of u_80192AC4 fn_80192F48
void fn_8027CA7C(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 0;
    if (p->flags7B4 & 1) {
        p->flags7B4 &= ~1;
    } else {
        p->flags50 |= 0x20000;
        p->unk78 = 1;
    }
}

// twin of u_80192AC4 fn_80192FA4
void fn_8027CADC(void* raw) {
    u32* anim;
    HostModel* m;
    int blend = 0;
    int host;
    LinkHostSet(((Player*)raw)->link, &m, &blend);
    Player* p = (Player*)raw;
    host = PlayerInHost((Actor*)p);
    anim = StateAnimEntry(lbl_803C0570[19].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_8027D1E8;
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

// twin of u_80192AC4 fn_80193104
void fn_8027CC3C(Player* p) {
    fn_80155A84(p->unk26E0, (int)p->link, 1);
}

// twin of u_80192AC4 fn_80193130
void fn_8027CC68(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    p->flags50 |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->state, 0x13);
}

// twin of u_80192AC4 fn_8019318C
void fn_8027CCC8(void* raw) {
    Player* p = (Player*)raw;
    LinkObj* link;
    HostModel* m;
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
    anim = StateAnimEntry(lbl_803C0570[18].anims, variant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_8027D1E8;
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

}

void ActorClearFlag50(ActorBig* a) {
    a->flags50 &= ~0x40000;
}

extern "C" void fn_8027CE34(Player* p, float dt) {
    PlayerResetGunTimer(p);
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    PlayerUpdateMotionSeek(dt, p);
}

// twin of u_80208238 PlayerBatsqueekWeaponMotionSetup
extern "C" void fn_8027CE8C(Player* p) {
    int slot;
    int index;
    int bone;

    PlayerResetGunTimer(p);
    p->flags50 |= 0x40000;
    fn_80050EB0(p);

    slot = PlayerInHost((Actor*)p);
    index = p->animVariant;

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, lbl_803C0570[13].anims[index], 0, 0);
    p->animLoop = 0x50;

    if (p->bone == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone), lbl_804A31C8, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, lbl_803C0570[13].anims[index], bone << 1, 0);
    p->animDone2 = (void*)fn_8027D1E8;
    p->animLoop2 = 0x50;
}

// twin of u_8022CE78 fn_8022E244
extern "C" void fn_8027CF9C(Player* p, float dt) {
    int first;
    int second;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);

    p->unk638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerUpdateMotionSeek(dt, p);
    p->unk7D0 = 1;

    float speed;
    {
        float x = p->unk394;
        float z = p->unk38C;
        speed = __fabsf(z) > __fabsf(x) ? __fabsf(z) : __fabsf(x);
    }

    if (0.0f != speed)
        fn_8008E824(p->unk7C, 0);

    if ((p->unk678 & 0x80) != 0) {
        p->unk678 &= ~0x80;
        PlayerSetActionMode(p, 3);
    } else {
        PlayerSetValue4(&p->state, 3);
    }
}

void ActorResetTarget(ActorBig* a) {
    a->target = -1;
}

// twin of u_8022CE78 fn_8022E418
extern "C" void fn_8027D148(Player* p, float dt) {
    p->unk638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerUpdateMotionSeek(dt, p);
    if (p->unk678 & 0x80) {
        p->unk678 &= ~0x80;
        PlayerSetActionMode(p, 1);
    }
    PlayerSetValue4(&p->state, 1);
    p->unk7D0 = 0;
}

void ActorResetTargetAndTimer(ActorBig* a) {
    a->target = -1;
    a->timer = 0;
}

// The action-message handler of the states above.
int fn_8027D1E8(int msg, void* data) {
    Player* p = (Player*)data;
    switch (msg) {
    case 0x1B83833F:
        if (p->state == 13) {
            p->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(p, p->unk7A8);
        }
        break;
    }
    return 0;
}

extern "C" void fn_8027D244(Player* p) {
    QueryMsg q;
    q.hash = 0xDCC384C1;
    SendMsg(p->unk26E4->handle, 0x41D, &q);
    if (p->unk26E4 != 0) {
        GhostNotify(p->unk26E0, 1, 0);
    }
}

void ActorClearFlag678(ActorBig* a) {
    a->flags678 &= ~0x200;
}

void ActorSetFlag678(ActorBig* a) {
    a->flags678 |= 0x200;
}

int ActorGetStateValue(ActorBig* a) {
    return lbl_803C0570[a->stateIndex].unk44;
}

// twin of u_80192AC4 fn_80196318
extern "C" void fn_8027D31C(Player* p) {
    if (lbl_803C0570[p->state].exit != 0) {
        lbl_803C0570[p->state].exit(p);
    }
}

// twin of u_80192AC4 fn_8019635C
extern "C" void fn_8027D360(Player* p, int arg) {
    if (lbl_803C0570[p->state].update) {
        lbl_803C0570[p->state].update(p, arg);
    }
}

// twin of u_80192AC4 fn_801963A0
extern "C" void fn_8027D3A4(Player* p) {
    if (lbl_803C0570[p->state].enter != 0) {
        lbl_803C0570[p->state].enter(p);
    }
}

void fn_8027D3E4(float v) {
    lbl_804D3780 = v;
}
