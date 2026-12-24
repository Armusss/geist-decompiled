// u_802D36E4.cpp (0x802D36E4-0x802D439C): a character behaviour with a small state machine; the same layout
// as ThermoBeh.cpp (check function, three state updates/exits/enters, msg, update, destroy, init).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .sdata2 pool 0x804DB0E0-0x804DB0F8 (unsigned->float
// double + 0.0f, ThermoBeh's pool shape; the 0.0f duplicates 0x804DB0C4); state table gWatchStates (0x803C5408) (0x60 bytes,
// as ThermoBeh's) points only at 0x802D38AC-0x802D3A10 and is read only by functions in this range; the
// check function 0x802D36E4 is a twin of ThermoCheck and is called only by the three state updates here.

#include "game/msg.h"
#include "game/actor.h"
#include "game/owner.h"

#pragma auto_inline off

typedef unsigned short u16;

struct Owner;
struct Beh;

typedef void (*BehStateFunc)(void* owner, void* beh);

struct BehState {
    BehStateFunc enter;
    BehStateFunc exit;
    BehStateFunc update;
};

struct WatchState {
    int cur;
    int next;
    int arg;
    int unkC;
    int sound;
};

struct Actor;

struct GaugeData {
    char pad0[0x18];
    int unk18;
    char pad1C[0x20];
    int state;
    unsigned long anim;
    float level;
};

struct ActorInfo {
    char pad0[0x94];
    int sound;
};

struct Player {
    char pad0[0x31C];
    int mode;
};

struct ActorMsg {
    Actor* actor;
    int sound;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
};

struct Buf60 {
    char data[0x60];
};

extern "C" void* memset(void* dst, int val, unsigned long n);
void* VAlloc(int size);
void VFree(void* p);
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg); // 0x800E4C64
extern "C" int SendMsg(int target, int msg, void* data);            // 0x800265D4
int HasCondition(void* list, int id);                    // 0x800A7AC4
int BehTarget(Beh* b);                                   // 0x8016334C
float OwnerValue(Owner* o, void* target);                // 0x800AA050
void BehUpdate(Owner* o, Beh* b);                        // 0x801632A8
void BehDone(Beh* b);                                    // 0x80162EBC
void BehReset(Beh* b);                                   // 0x801633D4
int OwnerId(Owner* o);                                   // 0x800A3A40
int Fn800F7DEC(int a, int b, int c, int d, void* e);     // 0x800F7DEC
int Fn80161FF4(Owner* o, void* buf, float f);           // 0x80161FF4
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f); // 0x800F7F5C
int Fn800F8A98(unsigned long hash);                      // 0x800F8A98
int Fn800F840C(int a, int b, int c);                     // 0x800F840C
void Fn80211A84(Actor* a);                               // 0x80211A84
void ActorUpdate(Actor* a, float dt);                    // 0x800E48A0
int Fn80211F78(Actor* a);                                // 0x80211F78
int Fn802120A0(Actor* a, int msg, void* data, int arg);  // 0x802120A0
void Fn800910FC(int anim, int a, float f);               // 0x800910FC
void Fn800901AC(int anim, int a);                        // 0x800901AC
void Fn8008E33C(int anim, int a, float f);               // 0x8008E33C
Player* GetPlayer(void);                                 // 0x80049948
void Fn8006CE5C(Player* p, int sound, int a, int b, int c, int d, int e); // 0x8006CE5C
void Fn8006CDE8(Player* p, int a, int b);                // 0x8006CDE8
void Fn8006CD84(Player* p, int a, float f);              // 0x8006CD84
void ActorPlayAnim(int handle, unsigned long anim, int handle2); // 0x800C5654
void Fn80211AA4(Actor* a, float dt);                     // 0x80211AA4
int AssetFind(unsigned long table, unsigned long key);
int ModelFindBone(int model, int bone);                  // 0x80018AD4
int ModelAnimate(int model, char* name, int a);          // 0x8003AA9C
void ActorGetMatrix(Mtx34* out, const Actor* actor);           // 0x8009ED70
extern "C" int fn_8003A3F0(int model, int node, int anim); // 0x8003A3F0
extern "C" void fn_800A025C(Vec3* out, Mtx34* m, int index); // 0x800A025C
extern "C" void fn_800A0168(Mtx33* out, Mtx34* m);       // 0x800A0168

// The 0x60-byte shot block handed to the weapon with Fn800F7F5C (ThermoBeh fills it with Fn80161FF4).
struct WatchShot {
    Mtx33 rot;                                 // 0x00
    Vec3 pos;                                  // 0x24
    Vec3 origin;                               // 0x30
    Vec3 dir;                                  // 0x3C
    void* target;                              // 0x48
    float range;                               // 0x4C
    float unk50;                               // 0x50
    float unk54;                               // 0x54
    int unk58;                                 // 0x58
    int bone;                                  // 0x5C
};

int gWatchAsset;  // asset looked up by the init function

void WatchEnter0(void* owner, void* beh);
void WatchExit0(void* owner, void* beh);
void WatchUpdate0(void* owner, void* beh);
void WatchEnter1(void* owner, void* beh);
void WatchExit1(void* owner, void* beh);
void WatchUpdate1(void* owner, void* beh);
void WatchEnter2(void* owner, void* beh);
void WatchExit2(void* owner, void* beh);
void WatchUpdate2(void* owner, void* beh);

BehState gWatchStates[8] = {
    { WatchEnter0, WatchExit0, WatchUpdate0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { WatchEnter1, WatchExit1, WatchUpdate1 },
    { WatchEnter2, WatchExit2, WatchUpdate2 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};

void WatchCheck(Owner* o, Beh* b) {
    MsgResult res;

    b->flags = 0;
    if (HasCondition(o->conditions, 9) && HasCondition(o->conditions, 10) && HasCondition(o->conditions, 11)) {
        return;
    }

    if (b->state == 0) {
        b->flags |= 1;
        b->flags |= 2;
    }

    if (BehTarget(b) != -1 && SendMsg(BehTarget(b), 0x400, &res) && res.p != 0) {
        float v = OwnerValue(o, res.p);

        if (v >= b->lo1 && v <= b->hi1) b->flags |= 4;
        if (v >= b->lo2 && v <= b->hi2) b->flags |= 8;
        if (b->flags == 0) {
            if (v < b->lo1) {
                b->flags |= 0x40;
            } else {
                b->flags |= 0x80;
            }
        }
    }
}

void WatchUpdate2(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        BehUpdate(o, b);
        WatchCheck(o, b);
    }
}

void WatchUpdate1(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        BehUpdate(o, b);
        WatchCheck(o, b);
    }
}

void WatchUpdate0(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        BehUpdate(o, b);
        WatchCheck(o, b);
    }
}

void WatchExit2(void* owner, void* beh) {}

void WatchExit1(void* owner, void* beh) {}

void WatchExit0(void* owner, void* beh) {}

void WatchEnter2(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        WatchState* st = ((WatchState*)b->data);
        st->next = 0;
        st->unkC = 0;
        BehDone(b);
    }
}

void WatchEnter1(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        WatchState* st = ((WatchState*)b->data);
        st->unkC = 0;
        BehDone(b);
    }
}

void WatchEnter0(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        WatchState* st = ((WatchState*)b->data);
        st->unkC = 0;
        st->next = 0;
        st->arg = 0;
        BehDone(b);
    }
}

int WatchBehFn5(void* owner, void* beh) { return 0; }

inline void WatchChangeState(Owner* o, WatchState* st) {
    if (gWatchStates[st->cur].exit) gWatchStates[st->cur].exit(o, &o->beh);
    st->cur = st->next;
    o->beh.state = st->next;
    if (o->beh.callback) o->beh.callback(o, &o->beh, st->arg);
    if (gWatchStates[st->cur].enter) gWatchStates[st->cur].enter(o, &o->beh);
}

// Fill the shot block from a model bone aimed at the behaviour's target (the inline form of ThermoBeh's
// Fn80161FF4); 0 without a target or bone.
inline int WatchAim1(Owner* o, void* data, float f) {
    MsgResult res;
    Mtx34 m;
    void* target;
    int base;
    int bone;
    IVec3* p;
    WatchShot* shot = (WatchShot*)data;

    if (!SendMsg(BehTarget(&o->beh), 0x400, &res)) return 0;
    target = res.p;
    shot->bone = ModelFindBone(o->model, o->boneId1);
    if (target != 0 && shot->bone != -1) {
        shot->target = target;
        shot->range = *(float*)((char*)o + 0x5C8);
        bone = ModelFindBone(o->model, gWatchAsset);
        base = fn_8003A3F0(o->model, o->nodeF0, ModelAnimate(o->model, 0, 0));
        ActorGetMatrix(&m, (Actor*)(base + bone * 0x30));
        p = &((Placement*)base)[shot->bone].pos;
        m.m[2][1] = (float)p->x;
        m.m[2][2] = (float)p->y;
        m.m[2][3] = (float)p->z;
        shot->origin.x = m.m[2][1];
        shot->origin.y = m.m[2][2];
        shot->origin.z = m.m[2][3];
        shot->pos.x = m.m[2][1];
        shot->pos.y = m.m[2][2];
        shot->pos.z = m.m[2][3];
        fn_800A025C(&shot->dir, &m, 1);
        fn_800A0168(&shot->rot, &m);
        shot->unk50 = f;
        shot->unk54 = f;
        return 1;
    }
    return 0;
}

inline int WatchAim2(Owner* o, void* data, float f) {
    MsgResult res;
    Mtx34 m;
    void* target;
    int base;
    int bone;
    IVec3* p;
    WatchShot* shot = (WatchShot*)data;

    if (!SendMsg(BehTarget(&o->beh), 0x400, &res)) return 0;
    target = res.p;
    shot->bone = ModelFindBone(o->model, o->boneId2);
    if (target != 0 && shot->bone != -1) {
        shot->target = target;
        shot->range = *(float*)((char*)o + 0x5C8);
        bone = ModelFindBone(o->model, gWatchAsset);
        base = fn_8003A3F0(o->model, o->nodeF0, ModelAnimate(o->model, 0, 0));
        ActorGetMatrix(&m, (Actor*)(base + bone * 0x30));
        p = &((Placement*)base)[shot->bone].pos;
        m.m[2][1] = (float)p->x;
        m.m[2][2] = (float)p->y;
        m.m[2][3] = (float)p->z;
        shot->origin.x = m.m[2][1];
        shot->origin.y = m.m[2][2];
        shot->origin.z = m.m[2][3];
        shot->pos.x = m.m[2][1];
        shot->pos.y = m.m[2][2];
        shot->pos.z = m.m[2][3];
        fn_800A025C(&shot->dir, &m, 1);
        fn_800A0168(&shot->rot, &m);
        shot->unk50 = f;
        shot->unk54 = f;
        return 1;
    }
    return 0;
}

int WatchBehMsg(void* owner, void* beh, int msg) {
    Owner* o;
    Beh* b;
    WatchState* st;

    if (beh == 0) return 0;
    o = (Owner*)owner;
    b = (Beh*)beh;

    st = ((WatchState*)b->data);
    switch (msg) {
    case 0:
        st->next = 0;
        st->arg = 0;
        WatchChangeState(o, st);
        break;
    case 1:
        st->next = 4;
        st->arg = 1;
        if (st->cur == 0) WatchChangeState(o, st);
        break;
    case 2:
        st->next = 5;
        st->arg = 2;
        if (st->cur == 0) WatchChangeState(o, st);
        break;
    case 0x1B83833F:
        WatchChangeState(o, st);
        break;
    case 0x0020EE36:
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x0020EE36, OwnerId(o), 0) == 0x04A3E183) {
            WatchShot shot;
            if (!WatchAim1(o, &shot, 0.0f)) return 0;
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0020EE36, OwnerId(o), &shot, 0.0f);
            st->next = 0;
            WatchChangeState(o, st);
        }
        break;
    case 0xF829DB93:
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), 0) == 0x04A3E183) {
            WatchShot shot;
            if (!WatchAim2(o, &shot, 0.0f)) return 0;
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), &shot, 0.0f);
        }
        break;
    }
    return 1;
}

int WatchBehUpdate(void* owner, void* beh) {
    Owner* o;
    Beh* b;
    WatchState* st;

    if (beh == 0) return 0;
    o = (Owner*)owner;
    b = (Beh*)beh;

    st = ((WatchState*)b->data);
    if (HasCondition(o->conditions, 9) || HasCondition(o->conditions, 10) || HasCondition(o->conditions, 11)) {
        st->unkC = 0;
        BehReset(b);
        BehDone(b);
    } else if (gWatchStates[st->cur].update) {
        gWatchStates[st->cur].update(owner, beh);
    }
    return 1;
}

int WatchBehDestroy(void* owner, void* beh) {
    Owner* o;
    Beh* b;
    if (beh == 0) return 0;
    o = (Owner*)owner;
    b = (Beh*)beh;
    VFree(((WatchState*)b->data));
    return 1;
}


int WatchBehInit(void* owner, void* beh) {
    Owner* o;
    Beh* b;
    WatchState* st;

    if (beh == 0) return 0;
    o = (Owner*)owner;
    b = (Beh*)beh;
    if (o == 0) return 0;

    st = (WatchState*)VAlloc(sizeof(WatchState));
    if (st == 0) {
        b->data = 0;
        return 0;
    }

    b->data = st;
    b->state = 0;
    st->cur = 0;
    st->next = 0;
    st->arg = 0;
    st->unkC = 0;
    st->sound = Fn800F8A98(0x1970BECE);
    if (st->sound == -1 || !Fn800F840C(o->beh.unk58, st->sound, 1)) {
        st->sound = -1;
    }
    if (gWatchStates[st->cur].enter) gWatchStates[st->cur].enter(owner, beh);
    gWatchAsset = AssetFind(0xF1754BF2, 0x0021C5E0);
    return 1;
}
