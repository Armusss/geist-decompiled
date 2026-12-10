// u_80235388.cpp (0x80235388-0x80237268): player state functions (enter/update/exit per mode) and their
// type callbacks and asset loads. Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from Corona): every function reads the state table gHostStateTable or the
// player-state API, none reads the Corona pools; own .sdata2 pool 0x804D9920-0x804D9938 (its 0.0f duplicates
// the Corona copy at 0x804D98F0 and the SELF EXPLODE copy at 0x804D9944); .bss lbl_804A24A0.

#include <dolphin/types.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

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
    void* unk7C;          // 0x7C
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
    int unk31C;           // 0x31C
    u8 pad320[0x8];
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

extern PlayerState gHostStateTable[25];
extern int lbl_804A24A0[16];

void PlayerResetGunTimer(void* p);
void PlayerSelectCollisionUpdate(void* p, float dt);
void PlayerSetValue4(void* p, int v);
int PlayerInHost(Actor* a);
int PlayerGetHeldSlotIndex(void* p);
int HasCondition(void* conds, int id);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* out, int max);
int AssetFind(unsigned long bank, unsigned long name);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int i);
int Fn800F7DEC(int a, int b, int msg, int who, void* data);
void Fn800F7F5C(int a, int b, int msg, int who, void* data, float f);
void PlayerSetHeldSlotMode(void* p, int mode);

extern "C" {
void fn_80050EB0(Player* p);
int fn_802A1D04();
void fn_8004C9C8(Player* p);
void fn_80073E80(Player* p);
void fn_8008E824(void* p, int arg);
int rand();
void fn_80155A84(void* a, int b, int c);
int fn_800498D0(Player* p);
void fn_800769A0(Player* p, float dt);
int fn_800A1BC8(int model, int set, u32 anim, int a, int b);
int fn_80175EFC(int slot);
int fn_80236D10(int msg, void* data);
int fn_800C5210(int host, int msg, void* data);
void fn_80048BA8(void* p, void* stream, int flag);
HostModel* fn_800A384C(LinkObj* obj);
int SendMsg(int to, int msg, void* data);


// Asks the target's 0x41E handler for the value stored under a name hash.
inline void QueryNameOut(int* out, int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// The same query when only the call matters.
inline int QueryName(int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    return *(int*)&q.result;
}

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(u32* anims, int variant) {
    return &anims[variant];
}

// The "leave to the weapon-select state" check of the host states: the zoom update while the zoom flag is set,
// otherwise a re-entry of the weapon-select state once the host asks for it and the player is free.
inline void PlayerHostLeaveCheck(Player* p) {
    if ((p->unk31C & 1) && fn_802A1D04()) {
        fn_8004C9C8(p);
    } else if ((p->unk328 & 1) && PlayerInHost((Actor*)p)) {
        if (!(p->flags7B4 & 0x40000) && !(p->flags7B4 & 0x80000)) {
            fn_80073E80(p);
        }
    }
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

// twin of u_80192AC4 fn_80192AC4
void fn_80235388(Player* p, float dt) {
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
void fn_80235424(Player* p) {
    p->animDone = 0;
    if (p->animC4 != -1) {
        p->anim = p->animC4;
    }
    if (p->anim11C != -1) {
        p->anim2 = p->anim11C;
    }
}

// twin of u_80192AC4 fn_80192B8C
void fn_80235450(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->state, 21);
    if (p->unk279C == -1 || fn_80175EFC(p->unk279C) != 0) {
        PlayerSetValue4(&p->state, 3);
        fn_80155A84(p->unk26E0, (int)p->link, 1);
    }
}

// twin of u_80192AC4 fn_80192C0C
void fn_802354D0(Player* p) {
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
    anim = StateAnimEntry(gHostStateTable[21].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80236D10;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(m->model, m->animSet2, *anim, blend, 0);
    p->animLoop2 = 0x19;
    PlayerSetValue4(&p->state, 21);
}

// Per-frame update of the weapon-ready state (host in the weapon-select pose): leaves through the zoom update or
// the weapon re-entry once the host asks for it.
void fn_802355CC(Player* p, float dt) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (PlayerGetHeldSlotIndex(p) != 0) {
        PlayerSetValue4(&p->state, 2);
    } else {
        PlayerSetValue4(&p->state, 1);
    }
    PlayerInHost((Actor*)p);
    PlayerHostLeaveCheck(p);
}

// twin of u_80192AC4 fn_80192DD8
void fn_802356C0(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->unk78 = 0;
    p->flags50 &= ~0x20000;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, gHostStateTable[20].anims[v], 0, 0);
    p->animDone = (void*)fn_80236D10;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, gHostStateTable[20].anims[v], 0, 0);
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
void fn_80235830(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    if (p->flags7B4 & 1) {
        p->flags7B4 &= ~1;
    } else {
        p->flags50 |= 0x20000;
        p->unk78 = 1;
    }
}

// twin of u_80192AC4 fn_80192FA4
void fn_8023588C(void* raw) {
    u32* anim;
    HostModel* m;
    int blend = 0;
    int host;
    LinkHostSet(((Player*)raw)->link, &m, &blend);
    Player* p = (Player*)raw;
    host = PlayerInHost((Actor*)p);
    anim = StateAnimEntry(gHostStateTable[19].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80236D10;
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
void fn_802359EC(Player* p) {
    fn_80155A84(p->unk26E0, (int)p->link, 1);
}

// twin of u_80192AC4 fn_80193130
void fn_80235A18(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    p->flags50 |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->state, 0x13);
}

// twin of u_80192AC4 fn_8019318C
void fn_80235A74(void* raw) {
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
    anim = StateAnimEntry(gHostStateTable[18].anims, variant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80236D10;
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

// twin of u_80192AC4 fn_801932E8
void fn_80235BD0(Player* p) {
    p->flags50 &= ~0x40000;
}

// twin of u_80192AC4 fn_801932F8
void fn_80235BE0(Player* p, float dt) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}

// twin of u_80208238 PlayerBatsqueekWeaponMotionSetup
void fn_80235C38(Player* p) {
    int slot;
    int index;
    int bone;

    PlayerResetGunTimer(p);
    p->flags50 |= 0x40000;
    fn_80050EB0(p);

    slot = PlayerInHost((Actor*)p);
    index = p->animVariant;

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, gHostStateTable[13].anims[index], 0, 0);
    p->animLoop = 0x50;

    if (p->bone == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone), lbl_804A24A0, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, gHostStateTable[13].anims[index], bone << 1, 0);
    p->animDone2 = (void*)fn_80236D10;
    p->animLoop2 = 0x50;
}

// What the weapon-held states do after their own update: the leave check, then the host's reaction to the two
// weapon names (an action lookup that plays the held-weapon effect or switches the held slot mode).
inline void PlayerWeaponActionCheck(Player* p) {
    int nameA;
    int nameB;

    PlayerHostLeaveCheck(p);
    QueryNameOut(&nameA, p->handle, 0x2da8293c);
    QueryNameOut(&nameB, p->handle, 0xdff3097a);
    if (p->unk31C >= 1) {
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(nameA, nameB, 0x20ee36, fn_800498D0(p), 0)) {
        case 0x4a3e183:
            fn_80048BA8(p, p->unk1D04, 1);
            Fn800F7F5C(nameA, nameB, 0x20ee36, fn_800498D0(p), p->unk1D04, p->unk14FC);
            break;
        case -0x3f413082:
            if (Fn800F7DEC(nameA, nameB, 0xe6b71bcc, fn_800498D0(p), 0) == 0x4a3e183) {
                PlayerSetHeldSlotMode(p, 10);
            }
            break;
        case 0x11d2c025:
            if (p->state == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0x3da260f7:
            if (p->state == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else if (p->state == 5) {
        PlayerSetHeldSlotMode(p, 3);
    }
}

// Per-frame update of the weapon-held idle state: keeps the view in sync with the larger view angle, drops back to
// the weapon-select state on request and, while the host reports a weapon, reacts to the result of the action
// lookup for the two weapon names.
void fn_80235D48(Player* p, float dt) {
    QueryName(p->handle, 0x2da8293c);
    QueryName(p->handle, 0xdff3097a);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    p->unk7D0 = 1;
    {
        float fovAbs;
        float z = p->unk394;
        float x = p->unk38C;

        fovAbs = __fabsf(x) > __fabsf(z) ? __fabsf(x) : __fabsf(z);
        if (0.0f != fovAbs) {
            fn_8008E824(p->unk7C, 0);
        }
    }
    if (0.0f == p->unk7D8) {
        PlayerSetHeldSlotMode(p, 0);
    } else if (p->unk678 & 0x80) {
        p->unk678 &= ~0x80;
        PlayerSetActionMode(p, 3);
    } else {
        PlayerSetValue4(&p->state, 3);
        PlayerWeaponActionCheck(p);
    }
}

// twin of u_80192AC4 fn_80194D84
void fn_80236180(Player* p) {
    int index;
    int first;
    int second;

    QueryNameOut(&first, p->handle, 0x2da8293c);
    QueryNameOut(&second, p->handle, 0xdff3097a);

    int host = PlayerInHost((Actor*)p);
    index = p->animVariant;
    int found = Fn800F7DEC(first, second, 0x20ee36, fn_800498D0(p), 0);
    int used = 0;

    if (found == -0x3F413082 || found == 0x11D2C025)
        used = 1;

    p->anim = -1;
    while (p->anim == -1)
    {
        p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet,
                                       gHostStateTable[3].anims[index], used, 0);
        p->animDone = (void*)fn_80236D10;
        p->animLoop = 1;
        if (p->anim == -1 && used)
            used = 0;
    }

    HostModel* slot = p->hosts[host];
    p->anim2 = fn_800A1BC8(slot->model, slot->animSet2, gHostStateTable[3].anims[index], 0, 0);
    p->animLoop2 = 1;
}

// Per-frame update of the weapon-ready state of the host: puts the host back to state 1.
void fn_80236374(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->unk678 & 0x80) {
        p->unk678 &= ~0x80;
        PlayerSetActionMode(p, 1);
    }
    PlayerSetValue4(&p->state, 1);
    p->unk7D0 = 0;
    PlayerWeaponActionCheck(p);
}

// Sets up the idle animation of the host state 1 on both animation slots.
void fn_80236690(Player* p) {
    int slot = PlayerInHost((Actor*)p);
    int kind = p->animVariant;

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, gHostStateTable[1].anims[kind], 0, 0);
    p->animLoop = 1;
    p->animDone = 0;
    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, gHostStateTable[1].anims[kind], 0, 0);
    p->animDone2 = (void*)fn_80236D10;
    p->animLoop2 = 1;
    p->unk7D0 = 0;
}

// twin of u_80192AC4 fn_80195590
void fn_80236754(Player* p) {
    PlayerResetGunTimer(p);
}

// Enter state of the weapon-ready host: asks for the weapon-select state when the view or the host is moving.
void fn_80236774(Player* p) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    p->unk7D0 = 1;
    PlayerSetValue4(&p->state, 3);
    PlayerWeaponActionCheck(p);
    if (p->unk394 != 0.0f || p->unk38C != 0.0f || p->unk390 != 0.0f || p->unk398 != 0.0f || p->unk328 != 0) {
        PlayerSetActionMode(p, 3);
    }
}

// twin of u_80208238 PlayerBatsqueekSlotModeSetup
void fn_80236A94(Player* p) {
    int first;
    int second;

    QueryNameOut(&first, p->handle, 0x2da8293c);
    QueryNameOut(&second, p->handle, 0xdff3097a);

    int found = Fn800F7DEC(first, second, 0x20ee36, fn_800498D0(p), 0);

    if (found == -0x3F413082 || found == 0x11D2C025)
        p->unk7D4 = 2;
    else if ((float)rand() / 32767.0f >= 0.5f)
        p->unk7D4 = 0;
    else
        p->unk7D4 = 1;

    int slot = PlayerInHost((Actor*)p);

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, gHostStateTable[0].anims[0], p->unk7D4, 0);
    if (p->anim == -1) {
        p->unk7D4 = 0;
        p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, gHostStateTable[0].anims[0], p->unk7D4, 0);
    }
    p->animDone = (void*)fn_80236D10;
    p->animLoop = 1;

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, gHostStateTable[0].anims[0], p->unk7D4, 0);
    if (p->anim2 == -1) {
        p->unk7D4 = 0;
        p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, gHostStateTable[0].anims[0], p->unk7D4, 0);
    }
    p->animDone2 = (void*)fn_80236D10;
    p->animLoop2 = 1;
}

// Plain 0x20-byte query block handed to fn_800C5210 (no String member).
struct ActionQuery {
    int unk00;      // 0x00
    u32 hash;       // 0x04
    int unk08;      // 0x08
    int result;     // 0x0C
    int unk10[4];   // 0x10
};

// The animation-done / action message handler of the host states (a shorter twin of PlayerGunActionMessage in
// u_801E7534.cpp). The player arrives as void* and is copied to a local.
int fn_80236D10(int msg, void* data) {
    Player* p = (Player*)data;
    ActionQuery q;
    int nameA;
    int nameB;

    q.result = p->handle;
    q.hash = msg;
    if (fn_800C5210(p->handle, 0xc06, &q) == 1) {
        return 0;
    }
    QueryNameOut(&nameA, p->handle, 0x2da8293c);
    QueryNameOut(&nameB, p->handle, 0xdff3097a);

    switch (msg) {
    case 0x1b83833f:
        if (p->state == 5) {
            int result = Fn800F7DEC(nameA, nameB, 0x20ee36, fn_800498D0(p), 0);
            if (result != 0x4a3e183) {
                PlayerSetHeldSlotMode(p, 3);
            } else {
                PlayerSetActionMode(p, p->unk7A8);
            }
        } else if (p->state == 0xd) {
            p->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(p, p->unk7A8);
        }
        break;
    case 0x20ee36:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(nameA, nameB, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0x96224fcc:
    case 0xd19e338:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(nameA, nameB, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    }
    return 0;
}

// twin of u_80192AC4 fn_801962FC
u32 fn_80236F68(Player* p) {
    return gHostStateTable[p->state].unk44;
}

// twin of u_80192AC4 fn_80196318
void fn_80236F84(Player* p) {
    if (gHostStateTable[p->state].exit != 0) {
        gHostStateTable[p->state].exit(p);
    }
}

// twin of u_80192AC4 fn_8019635C
void fn_80236FC8(Player* p, int arg) {
    if (gHostStateTable[p->state].update) {
        gHostStateTable[p->state].update(p, arg);
    }
}

// twin of u_80192AC4 fn_801963A0
void fn_8023700C(Player* p) {
    if (gHostStateTable[p->state].enter != 0) {
        gHostStateTable[p->state].enter(p);
    }
}

// twin of u_80192AC4 fn_801963E0
void fn_8023704C() {
    lbl_804A24A0[0] = AssetFind(0xF1754BF2, 0x0021C5E0);
    lbl_804A24A0[1] = AssetFind(0xF1754BF2, 0x0024805F);
    lbl_804A24A0[2] = AssetFind(0xF1754BF2, 0x101844CC);
    lbl_804A24A0[3] = AssetFind(0xF1754BF2, 0x48874F6E);
    lbl_804A24A0[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
    lbl_804A24A0[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
    lbl_804A24A0[6] = AssetFind(0xF1754BF2, 0xD9404234);
    lbl_804A24A0[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
    lbl_804A24A0[8] = AssetFind(0xF1754BF2, 0x922BF04E);
    lbl_804A24A0[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
    lbl_804A24A0[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
    lbl_804A24A0[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
    lbl_804A24A0[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
    lbl_804A24A0[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
    lbl_804A24A0[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
    lbl_804A24A0[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
}

} // extern "C"

// The host state table (.data 0x803BDAA0): per state an enter, a per-frame update and an exit callback, one
// animation hash per host index, and a weapon id. Entry 12 is the shared dash state.
class LargeActor;
void PlayerDashStart(Actor* actor);
void PlayerDashCheck(Actor* actor);
void LargeActorResetFlags(LargeActor* actor);

PlayerState gHostStateTable[25] = {
    { fn_80236A94, (void (*)(Player*, int))fn_80236774, fn_80236754,
      { 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051, 0x3D10C051 }, 0 },
    { fn_80236690, (void (*)(Player*, int))fn_80236374, 0,
      { 0xA8BE217B, 0x002889C9, 0x002889C9, 0x00013E6B, 0xE5911A48, 0x002889C9, 0x002889C9, 0x002889C9, 0x002889C9, 0x00013E6B, 0x00013E6B, 0x002889C9, 0x002889C9, 0x00013E6B }, 0 },
    { 0, 0, 0,
      { 0x34CD59AA, 0xD84584AC, 0x23823037, 0x30B56155, 0x454C4232, 0x58FCAF54, 0x83AE54E9, 0xB0B5625F, 0x230C033E, 0x9101D67D, 0x4C4E12E0, 0xFFE79C2D, 0x140F6F82, 0x1F644124 }, 0 },
    { fn_80236180, (void (*)(Player*, int))fn_80235D48, 0,
      { 0xA8BE217B, 0x002889C9, 0x002889C9, 0x00013E6B, 0xE5911A48, 0x002889C9, 0x002889C9, 0x002889C9, 0x002889C9, 0x00013E6B, 0x00013E6B, 0x002889C9, 0x002889C9, 0x00013E6B }, 0 },
    { 0, 0, 0,
      { 0x6DB3B0E5, 0x3940E623, 0x5599ABF8, 0xEECC9E9A, 0x6D11D95D, 0xCF6F107B, 0xFAF21D86, 0x6ECCBED0, 0x474A39D1, 0x980ECE72, 0x464A1E6F, 0x05E1BEC2, 0x76B4560D, 0xD5F9B8AB }, 0 },
    { 0, 0, 0,
      { 0xCE83F460, 0x50AEF7E2, 0xF9A70A2D, 0x5D8FEACB, 0xCD335EE8, 0x1F00AC8A, 0x0F98B35F, 0x2AD0A655, 0x7DC7F2F4, 0xCD4789F3, 0x2A2D8316, 0x4D42FBA3, 0xB681A038, 0xCEC2725A }, 0 },
    { 0, 0, 0,
      { 0x48C2836E, 0xEEDBF5F0, 0x5D9BEABB, 0xEAC74C59, 0x352969F6, 0x1E731698, 0x6351AAED, 0x6ACB32E3, 0xA1FD1802, 0x69CB1781, 0x82F9C724, 0xB6563131, 0x5FD68346, 0xE93D7468 }, 0 },
    { 0, 0, 0,
      { 0x21820DA8, 0xA708E7AA, 0x659ED5B5, 0x557847D3, 0x8FC97230, 0x4D5A7E52, 0xD4E55167, 0xE41CB3DD, 0x1669CD3C, 0x22B5E8FB, 0xAAF73BDE, 0x78E156AB, 0xC3957780, 0x8F04A822 }, 0 },
    { 0, 0, 0,
      { 0x48C24DC9, 0xEEDBC04B, 0x5D9BB516, 0xEAC716B4, 0x35293451, 0x1E72E0F3, 0x63517548, 0x6ACAFD3E, 0xA1FCE25D, 0x69CAE1DC, 0x82F9917F, 0x5FD64DA1, 0xE93D3EC3, 0 }, 0 },
    { 0, 0, 0,
      { 0x64DDF349, 0x306B2887, 0x4CC3EE5C, 0xE5F6E0FE, 0x643C1BC1, 0xC69952DF, 0xF21C5FEA, 0x65F70134, 0x3E747C35, 0x8F3910D6, 0x3D7460D3, 0xFD0C0126, 0x6DDE9871, 0xCD23FB0F }, 0 },
    { 0, 0, 0,
      { 0x51979943, 0xF50FC445, 0x404C6FD0, 0x4D7FA0EE, 0x621681CB, 0x75C6EEED, 0xA0789482, 0xCD7FA1F8, 0x3FD642D7, 0xADCC1616, 0x69185279, 0x1CB1DBC6, 0x30D9AF1B, 0x3C2E80BD }, 0 },
    { 0, 0, 0,
      { 0x1DE2C92C, 0xA369A32E, 0x61FF9139, 0x51D90357, 0x8C2A2DB4, 0x49BB39D6, 0xD1460CEB, 0xE07D6F61, 0x12CA88C0, 0x1F16A47F, 0xA757F762, 0x7542122F, 0xBFF63304, 0x8B6563A6 }, 0 },
    { (void (*)(Player*))PlayerDashStart, (void (*)(Player*, int))PlayerDashCheck, (void (*)(Player*))LargeActorResetFlags,
      { 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236 }, 0 },
    { fn_80235C38, (void (*)(Player*, int))fn_80235BE0, fn_80235BD0,
      { 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6 }, 0 },
    { 0, 0, 0,
      { 0xF8B4BD22, 0x15C99AE0, 0x7F083F75, 0x97491197, 0x992AA79A, 0xD9168F38, 0x300A8583, 0x17C1FC4D, 0xC6CCBB0E, 0xF8BEAB6F, 0x0565F02C, 0x3D96C7BF, 0xC420B84A, 0x6797EB68 }, 0 },
    { 0, 0, 0,
      { 0x1DE2FED1, 0xA369D8D3, 0x61FFC6DE, 0x51D938FC, 0x8C2A6359, 0x49BB6F7B, 0xD1464290, 0xE07DA506, 0x12CABE65, 0x1F16DA24, 0xA7582D07, 0x754247D4, 0xBFF668A9, 0x8B65994B }, 0 },
    { 0, 0, 0,
      { 0x3FE4C227, 0x5CF99FE5, 0xC638447A, 0xDE79169C, 0xE05AAC9F, 0x2046943D, 0x773A8A88, 0x5EF20152, 0x0DFCC013, 0x3FEEB074, 0x4C95F531, 0x84C6CCC4, 0x0B50BD4F, 0xAEC7F06D }, 0 },
    { 0, 0, 0,
      { 0x38243A5E, 0xDB9C6560, 0x26D910EB, 0x340C4209, 0x48A322E6, 0x5C539008, 0x8705359D, 0xB40C4313, 0x2662E3F2, 0x9458B731, 0x4FA4F394, 0x033E7CE1, 0x17665036, 0x22BB21D8 }, 0 },
    { (void (*)(Player*))fn_80235A74, (void (*)(Player*, int))fn_80235A18, fn_802359EC,
      { 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C }, 0 },
    { (void (*)(Player*))fn_8023588C, (void (*)(Player*, int))fn_80235830, 0,
      { 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466 }, 0 },
    { fn_802356C0, (void (*)(Player*, int))fn_802355CC, 0,
      { 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85 }, 0 },
    { fn_802354D0, (void (*)(Player*, int))fn_80235450, 0,
      { 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89 }, 0 },
    { fn_80235424, (void (*)(Player*, int))fn_80235388, 0,
      { 0x02A1A099, 0xC5D70D57, 0x3BE1446C, 0x5514778E, 0xD9DF8711, 0xC1BBEDAF, 0xE424C17A, 0x2FEB2D44, 0x3BDD7485, 0xDC50BD66, 0x1C29E8A3, 0x5BC381B6, 0x1A596FC1, 0x0A32E1DF }, 0 },
    { 0, 0, 0,
      { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0 },
    { 0, 0, 0,
      { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, 0 },
};

int lbl_804A24A0[16];

