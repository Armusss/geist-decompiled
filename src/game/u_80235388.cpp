// u_80235388.cpp (0x80235388-0x80237268): player state functions (enter/update/exit per mode) and their
// type callbacks and asset loads. Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from Corona): every function reads the state table lbl_803BDAA0 or the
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

extern PlayerState lbl_803BDAA0[25];  
extern int lbl_804A24A0[16];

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
    anim = StateAnimEntry(lbl_803BDAA0[21].anims, p->animVariant);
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
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803BDAA0[20].anims[v], 0, 0);
    p->animDone = (void*)fn_80236D10;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803BDAA0[20].anims[v], 0, 0);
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
    anim = StateAnimEntry(lbl_803BDAA0[19].anims, p->animVariant);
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
    anim = StateAnimEntry(lbl_803BDAA0[18].anims, variant);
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

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, lbl_803BDAA0[13].anims[index], 0, 0);
    p->animLoop = 0x50;

    if (p->bone == -1) {
        bone = 8;
    } else {
        bone = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone), lbl_804A24A0, 0x10);
        if (bone == -1)
            bone = 8;
    }

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, lbl_803BDAA0[13].anims[index], bone << 1, 0);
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
                                       lbl_803BDAA0[3].anims[index], used, 0);
        p->animDone = (void*)fn_80236D10;
        p->animLoop = 1;
        if (p->anim == -1 && used)
            used = 0;
    }

    HostModel* slot = p->hosts[host];
    p->anim2 = fn_800A1BC8(slot->model, slot->animSet2, lbl_803BDAA0[3].anims[index], 0, 0);
    p->animLoop2 = 1;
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

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, lbl_803BDAA0[0].anims[0], p->unk7D4, 0);
    if (p->anim == -1) {
        p->unk7D4 = 0;
        p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, lbl_803BDAA0[0].anims[0], p->unk7D4, 0);
    }
    p->animDone = (void*)fn_80236D10;
    p->animLoop = 1;

    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, lbl_803BDAA0[0].anims[0], p->unk7D4, 0);
    if (p->anim2 == -1) {
        p->unk7D4 = 0;
        p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, lbl_803BDAA0[0].anims[0], p->unk7D4, 0);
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

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet, lbl_803BDAA0[1].anims[kind], 0, 0);
    p->animLoop = 1;
    p->animDone = 0;
    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2, lbl_803BDAA0[1].anims[kind], 0, 0);
    p->animDone2 = (void*)fn_80236D10;
    p->animLoop2 = 1;
    p->unk7D0 = 0;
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

// twin of u_80192AC4 fn_80195590
void fn_80236754(Player* p) {
    PlayerResetGunTimer(p);
}

// twin of u_80192AC4 fn_801962FC
u32 fn_80236F68(Player* p) {
    return lbl_803BDAA0[p->state].unk44;
}

// twin of u_80192AC4 fn_80196318
void fn_80236F84(Player* p) {
    if (lbl_803BDAA0[p->state].exit != 0) {
        lbl_803BDAA0[p->state].exit(p);
    }
}

// twin of u_80192AC4 fn_8019635C
void fn_80236FC8(Player* p, int arg) {
    if (lbl_803BDAA0[p->state].update) {
        lbl_803BDAA0[p->state].update(p, arg);
    }
}

// twin of u_80192AC4 fn_801963A0
void fn_8023700C(Player* p) {
    if (lbl_803BDAA0[p->state].enter != 0) {
        lbl_803BDAA0[p->state].enter(p);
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
