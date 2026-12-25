// u_80192AC4.cpp (0x80192AC4-0x801965FC): the imp actor's state machine. Split from u_801920B8.
// Evidence: u_801920B8's own .sdata2 pool (0.0f at 0x804D8638, int->float double at 0x804D8648) is used only
// up to the IMP MELEE effect type (descriptor gImpMeleeType -> 0x801920B8..0x80192994); this file has its own
// copies (0.0f at 0x804D8658, double at 0x804D8668). Its 0x708-byte state table lbl_803A8FD8 (25 states of
// 0x48 bytes, the layout of u_80187370's gPlayerStates) points only into 0x80192AC4-0x80195A5C, and the
// behaviour-node hooks fn_801962FC..fn_801963A0 read it too. fn_801963E0 fills .bss lbl_80495CA8.
// Most functions are byte-for-byte twins of u_80187370's player-state functions; shared types come from there.
// Names are descriptive guesses; the code is matched against the retail DOL.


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
    u8 pad24C[0xA8];
    u8 unk2F4[0x20];      // 0x2F4: timer
    int unk314;           // 0x314
    int unk318;           // 0x318
    u8 pad31C[0x4];
    int unk320;           // 0x320
    u8 pad324[0x4];
    int unk328;           // 0x328
    u8 pad32C[0x60];
    float unk38C;         // 0x38C
    float unk390;         // 0x390
    float unk394;         // 0x394
    float unk398;         // 0x398
    u8 pad39C[0x1EC];
    int unk588;           // 0x588
    u8 pad58C[0x5C];
    float unk5E8;         // 0x5E8
    u8 pad5EC[0x4C];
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
void PlayerUpdateMotionInput(float dt, Player* p);
int PlayerInHost(Actor* a);
void HostAction(Actor* a);
int ModelBoneName(int model, int bone);
int ModelBoneNodeChain(int model, int name, int* out, int max);
int HasCondition(void* conds, int id);
void ActorPlayAnim(int handle, unsigned long anim, int a);
int AssetFind(unsigned long bank, unsigned long name);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int i);
void WeatherSetRainB(float rain);
void HostTimerReset();
void HostCreateEmitters(Actor* a);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSetHeldSlotMode(void* p, int mode);
int Fn800F7DEC(int a, int b, int msg, int who, void* data);
void WeatherSetByTypeId(int id, int a, int type);
void PlayerApplyFrameOffset(Player* p);
void PlayerStartGunCharge(void* p);
void Fn800F7F5C(int a, int b, int msg, int who, void* data, float f);
int Fn800F8A98(unsigned long hash);

extern "C" {
void fn_80155A84(void* a, int b, int c);
int fn_800498D0(Player* p);
void fn_800769A0(Player* p, float dt);
void fn_80074D68(Player* p, float dt);
int fn_800A1BC8(int model, int set, u32 anim, int a, int b);
int fn_80175EFC(int slot);
int fn_80195CE0(Player* p);
void fn_8008E824(int model, int a, float speed);
float fn_800699B8(Player* p);
void fn_800699A8(void* timer);
int fn_80195F5C(int msg, void* data);  // the imp action-message handler (defined below)
int fn_800C5210(int handle, int msg, void* data);
HostModel* fn_800A384C(LinkObj* obj);
int SendMsg(int to, int msg, void* data);
int fn_802A1D04();
int fn_80049940();
void fn_80050EB0(Player* p);
void fn_800F7AF0(int a, int b);
int rand();
int fn_800F7994(int a, u32 b);
void FxStart(int fx, int a, int b);
extern int lbl_804D3050;
extern int lbl_804D3054;
extern float lbl_804D50E4;
int fn_80212730(int handle);
void fn_80048BA8(Player* p, void* buf, int a);

extern PlayerState lbl_803A8FD8[25];  // the imp state table (25 states of 0x48 bytes)
extern int lbl_804D3070;
extern int lbl_804D3078;
extern int lbl_80495CA8[16];
extern int lbl_804D3074;

// Asks the target for a value; the reply is the first word of the answer string (as in u_8022CE78).
static inline void QueryGet(int* out, int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Sends a 0x41E name query to the target (the reply is not used).
inline void QuerySend(int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
}

// Movement step shared by the state updates.
inline void PlayerMove(Player* p, float dt) {
    fn_800769A0(p, dt);
    if (p->unk750 == 1) {
        fn_80074D68(p, dt);
    } else if (p->unk74C == 1) {
        PlayerUpdateMotionInput(dt, p);
    } else {
        PlayerSelectCollisionUpdate(p, dt);
    }
}

// Fire / charge input shared by the state updates.
inline void PlayerGunInput(Player* p) {
    if (fn_802A1D04() == 0) {
        if (p->unk750 != 1) {
            if (p->unk74C == 1) {
                if (p->unk328 & 1) {
                    PlayerApplyFrameOffset(p);
                }
            } else if ((p->unk328 & 1) && !(p->flags7B4 & 0x08000000) && !(p->flags7B4 & 0x40000) &&
                       !(p->flags7B4 & 0x80000) && fn_80212730(p->handle) == -1) {
                PlayerStartGunCharge(p);
            }
        }
    } else if (p->unk328 != 0 && !(p->flags7B4 & 0x100000) && p->unk266C > 1250.0f) {
        if (p->flags7B4 & 0x800000) {
            p->flags7B4 &= ~0x100000;
        } else {
            p->flags7B4 |= 0x100000;
            PlayerSetActionMode(p, 0x10);
        }
    } else if (p->unk266C <= 0.0f || p->unk328 == 0) {
        p->flags7B4 &= ~0x100000;
    }
}

// Asks the target's 0x41E handler for the value stored under a name hash.
inline void QueryNameOut(int* out, int target, unsigned long hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Leaves for state 6 when unk314 has run out, else keeps the gun timer reset (retail materialises the result).
inline int PlayerKeepFiring(Player* p) {
    if (p->unk314 == 0) {
        PlayerSetValue4(&p->state, 6);
        return 0;
    }
    PlayerResetGunTimer(p);
    return 1;
}

// Holds the slot for the reload (2) or the alternate (9) state, depending on unk7D0.
inline void PlayerImpHoldNext(Player* p) {
    if (p->unk7D0 == 0) {
        PlayerSetHeldSlotMode(p, 2);
    } else {
        PlayerSetHeldSlotMode(p, 9);
    }
}

// What the gun event says to do with the held slot; 1 when it changed state (retail materialises the result,
// and the block repeats in fn_80194780 and fn_80195188).
inline int PlayerImpFire(Player* p) {
    int first;
    int second;
    QueryNameOut(&first, p->handle, 0x2DA8293C);
    QueryNameOut(&second, p->handle, 0xDFF3097A);
    if (p->unk314 >= 1) {
        if (p->state == 1) {
            PlayerSetHeldSlotMode(p, 2);
            return 1;
        }
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(first, second, 0x0020EE36, fn_800498D0(p), 0)) {
        case 0x04A3E183:
            PlayerSetHeldSlotMode(p, 4);
            return 1;
        case 0xC0BECF7E:
            if (Fn800F7DEC(first, second, 0xE6B71BCC, fn_800498D0(p), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(p, 0xA);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (p->state == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0x3DA260F7:
            if (p->state == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else if (p->state == 5) {
        PlayerSetHeldSlotMode(p, 3);
    }
    return 0;
}

// The charge flag (0x200000) follows the trigger; 1 when it has just been set.
inline int PlayerImpCharge(Player* p) {
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
        return 1;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    return 0;
}

// Release handling of the fire button for the two weapon classes of unk588; 1 when the slot changed.
inline int PlayerImpRelease(Player* p, float dt) {
    QuerySend(p->handle, 0x2DA8293C);
    QuerySend(p->handle, 0xDFF3097A);
    if (p->unk588 == 5 || p->unk588 == 4) {
        if (p->unk320 & 1) {
            PlayerResetGunTimer(p);
            PlayerImpHoldNext(p);
            return 1;
        }
    } else if (p->unk320 != 0) {
        PlayerResetGunTimer(p);
        p->unk5E8 += dt;
        if (fn_800699B8(p) == 1.0f) {
            PlayerImpHoldNext(p);
            fn_800699A8(p->unk2F4);
            return 1;
        }
    } else {
        fn_800699B8(p);
        fn_800699A8(p->unk2F4);
    }
    return 0;
}

// Address of one entry of a state's animation-hash row.
inline u32* StateAnimEntry(u32* anims, int variant) {
    return &anims[variant];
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

inline u32* PlayerStateAnim(Player* p, int state) {
    return &lbl_803A8FD8[state].anims[p->animVariant];
}




// Twin of linkObjSys HostRideStateA (Player fields).
void fn_80192AC4(Player* p, float dt) {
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

// ported from u_80187370 fn_8018766C; renamed: 
void fn_80192B60(Player* p) {
    p->animDone = 0;
    if (p->animC4 != -1) {
        p->anim = p->animC4;
    }
    if (p->anim11C != -1) {
        p->anim2 = p->anim11C;
    }
}





// Twin of linkObjSys HostRideStateB (Player fields).
void fn_80192B8C(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->state, 21);
    if (p->unk279C == -1 || fn_80175EFC(p->unk279C) != 0) {
        PlayerSetValue4(&p->state, 3);
        fn_80155A84(p->unk26E0, (int)p->link, 1);
    }
}

// Twin of linkObjSys HostRideEnterA (Player fields).
void fn_80192C0C(Player* p) {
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
    anim = StateAnimEntry(lbl_803A8FD8[21].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 0x19;
    p->anim2 = fn_800A1BC8(m->model, m->animSet2, *anim, blend, 0);
    p->animLoop2 = 0x19;
    PlayerSetValue4(&p->state, 21);
}

void fn_80192D08(Player* p, float dt) {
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
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
}

// ported from u_80127D80 AiState8012928C__FP5Actor; renamed: lbl_8039F7C8->lbl_803A8FD8, fn_8012B4C8->fn_80195F5C
void fn_80192DD8(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->unk78 = 0;
    p->flags50 &= ~0x20000;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803A8FD8[20].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803A8FD8[20].anims[v], 0, 0);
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

// ported from u_80187370 fn_80187E24; renamed: 
void fn_80192F48(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    if (p->flags7B4 & 1) {
        p->flags7B4 &= ~1;
    } else {
        p->flags50 |= 0x20000;
        p->unk78 = 1;
    }
}



// ported from u_80187370 fn_80187E80; renamed: gPlayerStates->lbl_803A8FD8, fn_8018ABFC->fn_80195F5C
void fn_80192FA4(void* raw) {
    u32* anim;
    HostModel* m;
    int blend = 0;
    int host;
    LinkHostSet(((Player*)raw)->link, &m, &blend);
    Player* p = (Player*)raw;
    host = PlayerInHost((Actor*)p);
    anim = StateAnimEntry(lbl_803A8FD8[19].anims, p->animVariant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80195F5C;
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

// ported from u_80187370 fn_80187FE0; renamed: 
void fn_80193104(Player* p) {
    fn_80155A84(p->unk26E0, (int)p->link, 1);
}

// ported from u_80187370 fn_8018800C; renamed: 
void fn_80193130(Player* p) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    p->flags50 |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->state, 0x13);
}



// ported from u_80187370 fn_80188068; renamed: gPlayerStates->lbl_803A8FD8, fn_8018ABFC->fn_80195F5C
void fn_8019318C(void* raw) {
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
    anim = StateAnimEntry(lbl_803A8FD8[18].anims, variant);
    p->anim = fn_800A1BC8(m->model, m->animSet, *anim, blend, 0);
    p->animDone = (void*)fn_80195F5C;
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

// ported from u_80187370 fn_80187370; renamed: 
void fn_801932E8(Player* p) {
    p->flags50 &= ~0x40000;
}

// ported from u_80187370 fn_80187380; renamed: 
void fn_801932F8(Player* p, float dt) {
    PlayerResetGunTimer(p);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}

// Starts state 13: two queried values, both animation sets (the second blended from the held bone), then event
// 0x0D19E338. Its frame is that of u_8022CE78's fn_8022DD5C.
void fn_80193350(Player* p) {
    int first;
    int second;
    char buf[0x60];
    HostModel* hd;
    int idx;
    int weapon;
    int node;

    QueryGet(&first, p->handle, 0x2DA8293C);
    QueryGet(&second, p->handle, 0xDFF3097A);
    PlayerResetGunTimer(p);
    p->flags50 |= 0x40000;
    fn_80050EB0(p);
    idx = PlayerInHost((Actor*)p);
    weapon = p->animVariant;
    hd = p->hosts[idx];
    p->anim = fn_800A1BC8(hd->model, hd->animSet, lbl_803A8FD8[13].anims[weapon], 0, 0);
    p->animLoop = 0x50;
    if (p->bone == -1) {
        node = 8;
    } else {
        node = ModelBoneNodeChain(p->model, ModelBoneName(p->model, p->bone), lbl_80495CA8, 0x10);
        if (node == -1) {
            node = 8;
        }
    }
    hd = p->hosts[idx];
    p->anim2 = fn_800A1BC8(hd->model, hd->animSet2, lbl_803A8FD8[13].anims[weapon], node * 2, 0);
    p->animDone2 = (void*)fn_80195F5C;
    p->animLoop2 = 0x50;
    Fn800F7F5C(first, second, 0x0D19E338, fn_800498D0(p), buf, p->unk14FC);
}

void fn_8019353C(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    PlayerSetValue4(&p->state, 3);
}

// Twin of u_80187370 fn_80188BE0.
void fn_801935D8(Player* p) {
    int a;
    int b;
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    fn_80048BA8(p, p->unk1D04, 1);
    Fn800F7F5C(a, b, 0xBC78F550, fn_800498D0(p), p->unk1D04, p->unk14FC);
    int host = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[11].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 0x11;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[11].anims[v], 0, 0);
    p->animLoop2 = 0x11;
}

void fn_80193790(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    PlayerSetValue4(&p->state, 3);
}

// Twin of u_80187370 fn_80188F38.
void fn_8019382C(Player* p) {
    int a;
    int b;
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    fn_80048BA8(p, p->unk1D04, 1);
    Fn800F7F5C(a, b, 0x8FDD7599, fn_800498D0(p), p->unk1D04, p->unk14FC);
    int host = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[10].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 0x11;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[10].anims[v], 0, 0);
    p->animLoop2 = 0x11;
}

// ported from u_80187370 fn_801890F0; renamed: 
void fn_801939E4(Player* p) {
    ActorPlayAnim(0x02000000, 0xD39F69B4, fn_800498D0(p));
}

void fn_80193A18(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    PlayerSetValue4(&p->state, 1);
}

// ported from u_80127D80 AiState80129F88__FP5Actor; renamed: lbl_8039F7C8->lbl_803A8FD8, fn_8012B4C8->fn_80195F5C, lbl_804D2E44->lbl_804D3074
void fn_80193AB4(Player* p) {
    int id;
    QueryNameOut(&id, p->handle, 0xDFF3097A);
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803A8FD8[9].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 0x10;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803A8FD8[9].anims[v], 0, 0);
    p->animLoop2 = 0x10;
    lbl_804D3074 = fn_800F7994(id, 0x9D1C245C);
    FxStart(lbl_804D3074, 0, 0);
}

// Plays effect 0x9791AF51 between the two names the player's handle answers. Retail passes the buffer without
// filling it.
void fn_80193BF4(Player* p) {
    int first;
    int second;
    char buf[0x60];

    QueryNameOut(&first, p->handle, 0x2DA8293C);
    QueryNameOut(&second, p->handle, 0xDFF3097A);
    Fn800F7F5C(first, second, 0x9791AF51, fn_800498D0(p), buf, p->unk14FC);
}

// Update while charging: moves, starts action 8, tracks the charge bit, and when the imp's second name is no longer
// 0x98C957B7 settles the state (or re-arms the gun timer while unk318 is set).
void fn_80193D1C(Player* p, float dt) {
    int second;

    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->state, 8);
    PlayerImpCharge(p);
    QueryNameOut(&second, p->handle, 0xDFF3097A);
    if (second != Fn800F8A98(0x98C957B7)) {
        if (p->unk318 == 0) {
            PlayerSetValue4(&p->state, 3);
        } else {
            PlayerResetGunTimer(p);
        }
    }
}

// Starts state 8: like fn_801935D8, but the event data goes to a local buffer.
void fn_80193E60(Player* p) {
    int a;
    int b;
    char buf[0x60];
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    Fn800F7F5C(a, b, 0x42E50A3D, fn_800498D0(p), buf, p->unk14FC);
    int host = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[8].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[8].anims[v], 0, 0);
    p->animLoop2 = 1;
}

void fn_80194008(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->state, 3);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
}

// Starts state 6 with event 0x0D19E338.
void fn_801940A4(Player* p) {
    int a;
    int b;
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    int host = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    fn_80048BA8(p, p->unk1D04, 1);
    Fn800F7F5C(a, b, 0x0D19E338, fn_800498D0(p), p->unk1D04, p->unk14FC);
    p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[6].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[6].anims[v], 0, 0);
    p->animLoop2 = 1;
}

// Update of state 5: once the gun is empty (unk314 == 0) the state ends.
void fn_80194248(Player* p, float dt) {
    int a;
    int b;

    p->unk638 = 1;
    p->flags7B4 &= ~1;
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->state, 5);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    if (PlayerKeepFiring(p)) {
        if (Fn800F7DEC(a, b, 0x0020EE36, fn_800498D0(p), 0) != 0x04A3E183) {
            PlayerSetHeldSlotMode(p, 6);
        }
    } else {
        PlayerSetHeldSlotMode(p, 6);
    }
}

// ported from u_80127D80 AiState801356E8__FP5Actor; renamed: lbl_803A00D0->lbl_803A8FD8, PlayerGunAction->fn_80195F5C
void fn_80194444(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803A8FD8[5].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803A8FD8[5].anims[v], 0, 0);
    p->animLoop2 = 1;
}

// Like fn_80193BF4 for effect 0x96224FCC, with the player's own buffer filled first.
void fn_801944F8(Player* p) {
    int first;
    int second;

    QueryNameOut(&first, p->handle, 0x2DA8293C);
    QueryNameOut(&second, p->handle, 0xDFF3097A);
    fn_80048BA8(p, p->unk1D04, 1);
    Fn800F7F5C(first, second, 0x96224FCC, fn_800498D0(p), p->unk1D04, p->unk14FC);
}


void fn_80194630(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    PlayerSetValue4(&p->state, 5);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
}

// Starts state 4's animation on both models of the current host.
void fn_801946CC(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803A8FD8[4].anims[v], 0, 0);
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803A8FD8[4].anims[v], 0, 0);
    p->animLoop2 = 1;
}

// Update of state 3: walking with the gun held.
void fn_80194780(Player* p, float dt) {
    int a;
    int b;

    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    p->unk7D0 = 1;

    float m;
    {
        float z = p->unk394;
        float x = p->unk38C;

        m = __fabsf(x) > __fabsf(z) ? __fabsf(x) : __fabsf(z);
    }
    if (m != 0.0f) {
        fn_8008E824(p->unk7C, 0, m);
    }
    if (0.0f == p->unk7D8) {
        PlayerSetHeldSlotMode(p, 0);
        return;
    }
    if (p->unk678 & 0x80) {
        p->unk678 &= ~0x80;
        PlayerSetActionMode(p, 3);
        return;
    }
    PlayerSetValue4(&p->state, 3);
    PlayerImpCharge(p);
    if (!PlayerImpFire(p) && !fn_80195CE0(p)) {
        if (!PlayerImpRelease(p, dt)) {
            if (Fn800F7DEC(a, b, 0xF829DB93, fn_800498D0(p), 0) == 0xC0BECF7E) {
                if (b == Fn800F8A98(0x7990FA64)) {
                    PlayerSetHeldSlotMode(p, 0xB);
                }
            }
        }
    }
}

// ported from u_801CDFBC PlayerRatSlotHandleSetup__FP6Player; renamed: lbl_803ACC68->lbl_803A8FD8, PlayerRatModeCallback->fn_80195F5C
void fn_80194D84(Player* p) {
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
                                       lbl_803A8FD8[3].anims[index], used, 0);
        p->animDone = (void*)fn_80195F5C;
        p->animLoop = 1;
        if (p->anim == -1 && used)
            used = 0;
    }

    HostModel* slot = p->hosts[host];
    p->anim2 = fn_800A1BC8(slot->model, slot->animSet2, lbl_803A8FD8[3].anims[index], 0, 0);
    p->animLoop2 = 1;
}

// ported from u_80187370 fn_80189F0C; renamed: 
void fn_80194F78(Player* p) {
    ActorPlayAnim(0x02000000, 0x8B3A27A3, fn_800498D0(p));
}

void fn_80194FAC(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(p, dt);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->unk328 != 0 && (p->flags7B4 & 0x100000) == 0) {
        p->flags7B4 |= 0x200000;
    } else if (p->unk328 == 0) {
        p->flags7B4 &= ~0x200000;
    }
    PlayerSetValue4(&p->state, 3);
}

// ported from u_80127D80 AiState8012A6E4__FP5Actor; renamed: lbl_8039F7C8->lbl_803A8FD8, fn_8012B4C8->fn_80195F5C, lbl_804D2E40->lbl_804D3070
void fn_80195048(Player* p) {
    int id;
    QueryNameOut(&id, p->handle, 0xDFF3097A);
    int idx = PlayerInHost((Actor*)p);
    int v = p->animVariant;
    p->anim = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet, lbl_803A8FD8[2].anims[v], 0, 0);
    p->animLoop = 0x10;
    p->animDone = (void*)fn_80195F5C;
    p->anim2 = fn_800A1BC8(p->hosts[idx]->model, p->hosts[idx]->animSet2, lbl_803A8FD8[2].anims[v], 0, 0);
    p->animLoop2 = 0x10;
    lbl_804D3070 = fn_800F7994(id, 0xAFEF562B);
    FxStart(lbl_804D3070, 0, 0);
}

// Update of state 1: standing with the gun held.
void fn_80195188(Player* p, float dt) {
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
    if (!PlayerImpFire(p) && !fn_80195CE0(p) && !PlayerImpCharge(p)) {
        if (p->unk320 & 1) {
            PlayerImpHoldNext(p);
        }
    }
}

// ported from u_80136884 PlayerGunStartSlotState__FPv; renamed: lbl_803A07D8->lbl_803A8FD8, PlayerGunActionMsg->fn_80195F5C
void fn_801954D4(Player* p) {
    int slot = PlayerInHost((Actor*)p);
    int kind = p->animVariant;

    p->anim = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet,
                             lbl_803A8FD8[1].anims[kind], 0, 0);
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[slot]->model, p->hosts[slot]->animSet2,
                             lbl_803A8FD8[1].anims[kind], 0, 0);
    p->animDone2 = (void*)fn_80195F5C;
    p->animLoop2 = 1;
    p->unk7D0 = 0;
}

// ported from u_80187370 fn_8018A6C0; renamed: 
void fn_80195590(Player* p) {
    PlayerResetGunTimer(p);
}

// Update of state 3 while the trigger is held; movement or the trigger keeps the action mode.
void fn_801955B0(Player* p, float dt) {
    p->unk638 = 1;
    p->flags7B4 &= ~1;
    p->unk7D0 = 1;
    PlayerSetValue4(&p->state, 3);
    PlayerImpCharge(p);
    if (!PlayerImpFire(p) && !fn_80195CE0(p)) {
        PlayerImpRelease(p, dt);
    }
    if (0.0f != p->unk394 || 0.0f != p->unk38C || 0.0f != p->unk390 || 0.0f != p->unk398 || p->unk328 != 0) {
        PlayerSetActionMode(p, 3);
    }
}

// Starts state 0 (idle), choosing one of the two animation variants.
void fn_80195A5C(Player* p) {
    int a;
    int b;
    int r;
    int host;

    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    r = Fn800F7DEC(a, b, 0x0020EE36, fn_800498D0(p), 0);
    if (r == 0xC0BECF7E || r == 0x11D2C025) {
        p->unk7D4 = 2;
    } else if ((float)rand() / 32767.0f >= 0.5f) {
        p->unk7D4 = 0;
    } else {
        p->unk7D4 = 1;
    }
    host = PlayerInHost((Actor*)p);
    p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[0].anims[0], p->unk7D4, 0);
    if (p->anim == -1) {
        p->unk7D4 = 0;
        p->anim = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet, lbl_803A8FD8[0].anims[0], p->unk7D4, 0);
    }
    p->animDone = (void*)fn_80195F5C;
    p->animLoop = 1;
    p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[0].anims[0], p->unk7D4, 0);
    if (p->anim2 == -1) {
        p->unk7D4 = 0;
        p->anim2 = fn_800A1BC8(p->hosts[host]->model, p->hosts[host]->animSet2, lbl_803A8FD8[0].anims[0],
                               p->unk7D4, 0);
    }
    p->animDone2 = (void*)fn_80195F5C;
    p->animLoop2 = 1;
    lbl_804D3078 = fn_800F7994(b, 0x0E225D9B);
    FxStart(lbl_804D3078, 0, 0);
}

// Gun event handling of the charged attack (state 8); 1 when it changed state.
int fn_80195CE0(Player* p) {
    int a;
    int b;

    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    if (b == Fn800F8A98(0x98C957B7)) {
        return 0;
    }
    if (p->unk318 >= 1) {
        if (p->state == 1) {
            PlayerSetHeldSlotMode(p, 2);
            return 1;
        }
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(a, b, 0xF829DB93, fn_800498D0(p), 0)) {
        case 0x04A3E183:
            if (p->state != 8) {
                PlayerSetHeldSlotMode(p, 8);
                return 1;
            }
            break;
        case 0xC0BECF7E:
            if (Fn800F7DEC(a, b, 0x968CBE3D, fn_800498D0(p), 0) == 0x04A3E183) {
                PlayerSetHeldSlotMode(p, 0xB);
                return 1;
            }
            break;
        case 0x11D2C025:
            if (p->state == 8) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0x3DA260F7:
            if (p->state == 8) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else if (p->state == 8) {
        PlayerSetHeldSlotMode(p, 3);
    }
    return 0;
}

// Animation event callback of the imp states (the twin of u_80187370's fn_8018ABFC).
int fn_80195F5C(int msg, void* data) {
    Player* p = (Player*)data;
    int info[8];
    int a;
    int b;

    info[3] = p->handle;
    info[1] = msg;
    if (fn_800C5210(p->handle, 0xC06, info) == 1) {
        return 0;
    }
    QueryNameOut(&a, p->handle, 0x2DA8293C);
    QueryNameOut(&b, p->handle, 0xDFF3097A);
    switch (msg) {
    case 0x1B83833F: {
        int state = p->state;
        if (state == 5) {
            PlayerSetActionMode(p, p->unk7A8);
        } else if (state == 8) {
            if (Fn800F7DEC(a, b, 0xF829DB93, fn_800498D0(p), 0) != 0x04A3E183) {
                PlayerSetHeldSlotMode(p, 3);
            } else {
                PlayerSetActionMode(p, p->unk7A8);
            }
        } else if (state == 0xD) {
            p->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(p, p->unk7A8);
        }
        break;
    }
    case 0x0020EE36:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(a, b, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0xF829DB93:
        fn_80048BA8(p, p->unk1D04, 0);
        Fn800F7F5C(a, b, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0x9791AF51:
    case 0x96224FCC:
    case 0x0D19E338:
    case 0x42E50A3D:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(a, b, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0xE6B71BCC:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(a, b, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0x968CBE3D:
        fn_80048BA8(p, p->unk1D04, 1);
        Fn800F7F5C(a, b, msg, fn_800498D0(p), p->unk1D04, p->unk14FC);
        break;
    case 0x0021D542:
        ActorPlayAnim(p->handle, 0x0021D542, p->handle);
        break;
    }
    return 0;
}

// ported from u_80187370 fn_8018B000; renamed: gPlayerStates->lbl_803A8FD8
u32 fn_801962FC(Player* p) {
    return lbl_803A8FD8[p->state].unk44;
}

// ported from u_80187370 fn_8018B01C; renamed: gPlayerStates->lbl_803A8FD8
void fn_80196318(Player* p) {
    if (lbl_803A8FD8[p->state].exit != 0) {
        lbl_803A8FD8[p->state].exit(p);
    }
}

// ported from u_80160188 WeaponNodeFn1__FP6Weaponi; renamed: sWeaponNodes->lbl_803A8FD8
void fn_8019635C(Player* p, int arg) {
    if (lbl_803A8FD8[p->state].update) {
        lbl_803A8FD8[p->state].update(p, arg);
    }
}

// ported from u_80187370 fn_8018B0C0; renamed: gPlayerStates->lbl_803A8FD8
void fn_801963A0(Player* p) {
    if (lbl_803A8FD8[p->state].enter != 0) {
        lbl_803A8FD8[p->state].enter(p);
    }
}

// ported from u_80187370 fn_8018B100; renamed: lbl_80495890->lbl_80495CA8
void fn_801963E0() {
    lbl_80495CA8[0] = AssetFind(0xF1754BF2, 0x0021C5E0);
    lbl_80495CA8[1] = AssetFind(0xF1754BF2, 0x0024805F);
    lbl_80495CA8[2] = AssetFind(0xF1754BF2, 0x101844CC);
    lbl_80495CA8[3] = AssetFind(0xF1754BF2, 0x48874F6E);
    lbl_80495CA8[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
    lbl_80495CA8[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
    lbl_80495CA8[6] = AssetFind(0xF1754BF2, 0xD9404234);
    lbl_80495CA8[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
    lbl_80495CA8[8] = AssetFind(0xF1754BF2, 0x922BF04E);
    lbl_80495CA8[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
    lbl_80495CA8[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
    lbl_80495CA8[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
    lbl_80495CA8[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
    lbl_80495CA8[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
    lbl_80495CA8[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
    lbl_80495CA8[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
}

} // extern "C"
