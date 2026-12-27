// u_80202AB8.cpp: "host" actor possession state machine (0x80202AB8-0x802052B4).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// HostActorBehaviourUpdate is the actor behaviour callback: it runs a small state
// machine that starts/restarts an aim timer, detaches attached actors, and finally
// plays the "grab"/"release" animations. HostActorAimTimerCheck is the delayed
// timer callback that checks whether the aim target is still in front, in range
// and of the expected type, then sets one of the behaviour flag bits.

#include "dolphin/types.h"
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

struct Vec3i {
    s32 x;                          // 0x00
    s32 y;                          // 0x04
    s32 z;                          // 0x08
};

struct ActorModel {
    u8 unk00[0x34];
    f32 unk34;                      // 0x34
    f32 unk38;                      // 0x38
    f32 unk3c;                      // 0x3c
    f32 unk40;                      // 0x40
    u8 unk44[0x94 - 0x44];
    s32 unk94;                      // 0x94
    s32 unk98;                      // 0x98
    s32 unk9c;                      // 0x9c
    s32 unkA0;                      // 0xa0
    u8 unkA4[0xac - 0xa4];
    u32 unkAC;                      // 0xac
    u8 unkB0[0xb8 - 0xb0];
    u32 unkB8;                      // 0xb8
    u8 unkBC[0xc4 - 0xbc];
    s32 unkC4;                      // 0xc4
    s32 unkC8;                      // 0xc8
    u8 unkCC[0xd4 - 0xcc];
    u32 unkD4;                      // 0xd4
    u32 unkD8;                      // 0xd8
};

struct HostBehaviour {
    s32 state;                      // 0x00
    u32 flags;                      // 0x04
    f32 unk08;                      // 0x08
    s32 unk0c;                      // 0x0c
    s32 unk10;                      // 0x10
    void* unk14;                    // 0x14
};

struct AttachSlot {
    s32 unk0;                       // 0x00
    void* unk4;                     // 0x04
};

struct Actor {
    u8 unk00[0x24];
    Vec3i unk24;                    // 0x24
    u8 unk30[0x38 - 0x30];
    u32 unk38;                      // 0x38
    u8 unk3c[0x40 - 0x3c];
    int* unk40;                     // 0x40  bounds: min x, y, z then max x, y, z
    u8 unk44[0x50 - 0x44];
    u8 unk50[0x5c - 0x50];          // 0x50
    u8 unk5c[0x84 - 0x5c];
    ActorModel* model;              // 0x84
    u8 unk88[0x8c - 0x88];
    u32 unk8c;                      // 0x8c
    u32 unk90;                      // 0x90
    u8 unk94[0x9c - 0x94];
    u32 unk9c;                      // 0x9c
    u8 unkA0[0xa4 - 0xa0];
    HostBehaviour* behaviour;       // 0xa4
    u8 unkA8[0xac - 0xa8];
    u32 unkAC;                      // 0xac
    u8 unkB0[0xc4 - 0xb0];
    void* unkC4;                    // 0xc4
    u8 unkC8[0x110 - 0xc8];
    s32 unk110;                     // 0x110
    u8 unk114[0x124 - 0x114];
    s32 unk124;                     // 0x124
    AttachSlot* unk128;             // 0x128
    u8 unk12c[0x14f8 - 0x12c];
    s32 unk14f8;
    u8 unk14fc[0x26c8 - 0x14fc];
    void* unk26c8;                  // 0x26c8
    u8 unk26cc[0x2740 - 0x26cc];
    s32 unk2740;
};

void ActorGetMatrix(Mtx34* out, const Actor* actor);
struct Box;
int ModelBoneHitBox(Box* boxA, Mtx34* mtxA, Box* boxB, Mtx34* mtxB);
int ModelBoneHitNearest(int a, int b, int handle, int asset, int* out, Vec3* v0, Vec3* v1,
                        unsigned int* flags);
int ModelAnimate(int handle, char* name, int flag);
int ActorInitBase(Actor* actor);
void* VAlloc(int size);
void FearObjAdd(void* obj);
extern "C" int fn_80019BA8(void* link, Actor* actor);
void* memset(void* dst, int value, unsigned int size);

// reply buffer of the 0x400 "where is actor X" message
struct HostMsg400 {
    Actor* obj;                     // 0x00
    s32 unk04;                      // 0x04
    s32 unk08;                      // 0x08
    s32 flag;                       // 0x0c
    u8 unk10[0x20 - 0x10];          // 0x10  not read here; the size gives retail's stack frames
};

// request/reply buffer of the 0x41e "current type-name actor" message
// payload of the 0x40b "play this grabbed-animation" message
struct HostQueryAnimMsg {
    s32 unk00;                      // 0x00
    s32 unk04;                      // 0x04
    s32 unk08;                      // 0x08
    s32 asset;                      // 0x0c
};

// Request/reply of the 0x41e query: the answer String follows the header.
struct TypeNameMsg {
    s32 id;                         // 0x00
    u32 hash;                       // 0x04
    s32 unk08;                      // 0x08
    String name;                    // 0x0C
};

extern "C" int SendMsg(int to, int msg, void* data);

// Sends the 0x41e type-name query; the receiver writes its answer over the first
// word of the trailing String. Returns the SendMsg result.
static inline int HostNameQuery(int to, u32 hash, int init, int* answer)
{
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = init;
    q.unk8 = 0;
    int sent = SendMsg(to, 0x41e, &q);
    *answer = *(int*)&q.result;
    return sent;
}
extern "C" int fn_8001ED98(void* seq, int frames, int (*cb)(Actor*, Actor*), Actor* owner,
                           int mode);
extern "C" int fn_8001EAF8(void* seq, int frames, int (*cb)(Actor*, Actor*, float), Actor* owner,
                           int mode);
extern "C" void fn_8001BA6C(void* seq);
extern "C" void fn_8001BA30(void* handle, int value);
extern "C" void fn_801D556C(void* link);
extern "C" int fn_802A1D04();
extern "C" int fn_80007138();
extern "C" void fn_80090974(int a, int b, int d, f32 c, int e, int f, int g);
extern "C" void fn_80090390(int handle, int value);
extern "C" u8* fn_80049948();
extern "C" u32 fn_8003A1F0(u32 handle, u32 unk, u32 asset);
extern "C" void fn_8016D864(void* out, void* src);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* v);
extern "C" void fn_8009ed70(void* out, void* actor);
extern "C" u32 fn_8002D4E0(u32 handle, void* mat, void* info, u32 asset, int a, int b, int c,
                           int d, int e, u32 flags, int f, int g);
s32 AssetFind(u32 id, u32 kind);
extern "C" u8 __upper_map[];
String operator+(const String& a, const String& b);
extern "C" void fn_8028C188(int* out, const char* text, s32 length);
// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Names of the behaviour states.
extern "C" const char* lbl_803BA130[13];
const char* lbl_803BA130[13] = {
    "Closed",           "Unlocking",      "Opening",         "Open",
    "Closing",          "Locking",        "Stream Unlocking", "Stream Waiting",
    "Stream Unlocked",  "Stream Loading", "Stream Opening",  "Stream Open",
    "Stream Closing",
};

// The "Door" actor type registered by u_800C6E8C.
struct DoorActorType {
    int unk0;
    const char* name;
    u32 (*msg)(int from, int msg, int* data, int arg);
    void (*update)(Actor* actor, float dt);
    int (*init)(Actor* actor);
    void* unk14;
    void (*destroy)(Actor* actor);
    void* unk1C[5];
};

u32 HostActorMessage(int from, int msg, int* data, int arg);
void HostActorBehaviourUpdate(Actor* actor, float dt);
int HostActorInit(Actor* actor);
extern "C" void ObjActorFreeData(Actor* actor);

DoorActorType lbl_803BA164 = {
    0, "Door", HostActorMessage, HostActorBehaviourUpdate, HostActorInit, 0, ObjActorFreeData,
};
extern "C" int fn_80019F88(int* data, Actor* actor);
extern "C" void fn_800E48A0(f32 value, Actor* actor);

extern void ActorUpdate(Actor* actor, float dt);
extern int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg);
extern int ActorPlayAnim(int id, u32 anim, int flag);
extern void ActorAim(int* out, const Actor* actor, int angle);
extern Actor* GetPlayer();
extern int PlayerInHost(Actor* actor);
extern void Fn8008E33C(int a, int b, float c);

// other functions of this unit
void HostActorReset(Actor* actor);          // 0x80204804
void HostActorBegin(Actor* actor);          // 0x80204e1c
int HostActorTimerDone(Actor* host, Actor* actor);  // 0x80203910
int HostActorAimTimerCheck(Actor* host, Actor* actor, float dist);

// still under their placeholder names (drafted below)
u32 HostActorStateQueryMsg(int* data);      // 0x80203f00
u32 HostActorStateSetMsg(int* data);        // 0x80204118
u32 HostActorHitTest(int* data);            // 0x80204448
extern "C" void fn_80204A6C(Actor* actor, u32 id);  // 0x80204a6c

extern s32 lbl_804D3398;
extern s32 lbl_804D5390;
extern s32 lbl_804D5394;
extern s32 lbl_804D5398;

extern "C" float fabsf(float x);
extern "C" float sqrtf(float x);

// Releases every actor attached to this one and clears the "linked" bit.
static inline void DetachHostLinks(Actor* actor)
{
    if ((actor->behaviour->flags & 0x400) == 0 && actor != 0 && actor->unk128 != 0) {
        HostBehaviour* beh = actor->behaviour;
        int ofs = 0;

        for (int i = 0; i < actor->unk124; i++) {
            fn_801D556C(*(void**)((u8*)actor->unk128 + ofs + 4));
            ofs += 8;
            beh->flags &= ~2;
        }
    }
}

// (Re)starts the aim/range timer for the current hold duration.
static inline void StartHostAimTimer(Actor* actor, HostBehaviour* beh)
{
    f32 delay = (f32)beh->unk10;

    if (delay <= actor->model->unk34)
        delay = actor->model->unk34;
    beh->flags &= ~0x700;
    fn_8001EAF8(&actor->unk24, (int)delay, HostActorAimTimerCheck, actor, 0);
}

// Normalizes a movement direction; the direction helpers of this game work on the
// horizontal (x/y) plane only, so z is pinned to zero first.
static inline void NormalizePlaneDir(Vec3* v)
{
    if ((__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) +
            (__fabsf(v->z) > 1.1920929e-7f) ==
        0) {
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
    } else {
        float x = v->x;
        float y = v->y;
        float z = v->z;
        float r = __frsqrte(x * x + y * y + z * z);
        v->x = x * r;
        v->y = y * r;
        v->z = z * r;
    }
}

static inline f32 PlaneDot(const Vec3* a, const Vec3* b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

void HostActorBehaviourUpdate(Actor* actor, float dt)
{
    HostBehaviour* beh = actor->behaviour;
    bool done = false;

    switch (beh->state) {
    case 0:
        if ((beh->flags & 4) == 0 && beh->unk10 > 0)
            fn_8001ED98(&actor->unk24, beh->unk10, HostActorTimerDone, actor, 0);
        if (beh->flags & 2) {
            StartHostAimTimer(actor, beh);
            DetachHostLinks(actor);
        }
        if (lbl_804D3398 == (s32)actor->unk38) {
            lbl_804D3398 = -1;
            lbl_804D5394 = 0;
        }
        break;

    case 3:
        if ((beh->flags & 8) == 0) {
            StartHostAimTimer(actor, beh);
            if ((beh->flags & 0x100) == 0 && (beh->flags & 0x200) == 0) {
                HostActorReset(actor);
            } else if ((beh->flags & 4) == 0 && (beh->flags & 0x200) == 0 &&
                       lbl_804D5398 == 1) {
                HostActorReset(actor);
            } else if (beh->flags & 2) {
                DetachHostLinks(actor);
            }
        } else if (beh->flags & 2) {
            StartHostAimTimer(actor, beh);
            DetachHostLinks(actor);
        }
        break;

    case 6:
        if (lbl_804D5390 == (s32)actor->unk38 && lbl_804D5394 == 0) {
            beh->state = 7;
            fn_8001BA6C(&actor->unk24);
        }
        break;

    case 8:
        if (lbl_804D5390 == (s32)actor->unk38) {
            if (lbl_804D5394 == 0 || fn_802A1D04() != 0) {
                beh->state = 9;
                fn_8001BA6C(&actor->unk24);
            }
        } else {
            HostActorReset(actor);
        }
        break;

    case 9:
        if (lbl_804D5390 == (s32)actor->unk38) {
            if (fn_80007138() == 0 || fn_802A1D04() != 0) {
                beh->state = 10;
                HostActorBegin(actor);
                lbl_804D5394 = 1;
                lbl_804D3398 = (s32)actor->unk38;
            }
        } else {
            HostActorReset(actor);
            lbl_804D5394 = 0;
            lbl_804D3398 = (s32)actor->unk38;
        }
        break;

    case 11:
        if (lbl_804D5390 == (s32)actor->unk38 || fn_802A1D04() != 0) {
            if ((beh->flags & 8) == 0) {
                StartHostAimTimer(actor, beh);
                if ((beh->flags & 0x100) == 0 && (beh->flags & 0x200) == 0) {
                    HostActorReset(actor);
                } else if ((beh->flags & 4) == 0 && (beh->flags & 0x200) == 0 &&
                           lbl_804D5398 == 1) {
                    HostActorReset(actor);
                } else if (beh->flags & 2) {
                    DetachHostLinks(actor);
                }
            } else if (beh->flags & 2) {
                StartHostAimTimer(actor, beh);
                DetachHostLinks(actor);
            }
        } else {
            HostActorReset(actor);
        }
        break;

    default:
        break;
    }

    if (beh->state != 0 && (beh->flags & 8) == 0 && fn_802A1D04() == 0) {
        if (PlayerInHost(GetPlayer()) == 0 || GetPlayer()->unk2740 != 0)
            done = true;
    }
    if (beh->state != 0 && (beh->flags & 8) == 0 && fn_802A1D04() == 0) {
        if (GetPlayer()->unk14f8 > 0)
            done = true;
    }

    if (done) {
        int anim;

        beh->state = 0;
        anim = actor->model->unkC8;
        if (anim != -1)
            fn_80090974(actor->unk110, 0, anim, 1.0f, 0x50, 0, 0);
        else
            fn_80090974(actor->unk110, 0, actor->model->unk98, 1.0f, 0x50, 0, 0);
        Fn8008E33C(actor->unk110, 0, 1.0f);
        ActorUpdate(actor, dt);
        fn_80090390(actor->unk110, 0);
        actor->unkAC |= 0x80000000;
        ActorPlayAnim((int)actor->unk38, 0xC62BD5D6, beh->unk0c);
        ActorPlayAnim((int)actor->unk38, 0xA34BBC0B, beh->unk0c);
        fn_8001BA30(beh->unk14, 0);
        if (lbl_804D5390 == (s32)actor->unk38) {
            fn_8001BA6C(0);
            lbl_804D5390 = 0;
            lbl_804D5394 = 0;
            lbl_804D3398 = (s32)actor->unk38;
        }
    }

    ActorUpdate(actor, dt);
}

// Delayed aim/range timer callback. `host` is the actor that started the timer,
// `actor` is the owner of the behaviour being ticked.
int HostActorAimTimerCheck(Actor* host, Actor* actor, float dist)
{
    HostBehaviour* beh;
    HostMsg400 pos1;
    HostMsg400 pos2;
    Vec3 dir;
    Vec3 v1;
    Vec3 v2;
    int aim[3];
    f32 maxd;
    bool visible = true;

    if (host == 0)
        return 0;

    beh = actor->behaviour;
    if (SendMsg((int)host->unk38, 0x400, &pos1) == 0)
        return 0;
    if (pos1.obj == 0)
        return 0;

    if ((host->unk38 >> 24) == 0x13) {
        maxd = (f32)beh->unk10;
    } else if ((host->unk38 >> 24) == 2) {
        int angle = (int)actor->model->unk40;

        ActorAim(aim, actor, angle);
        dir.x = (f32)aim[0];
        dir.y = (f32)aim[1];
        dir.z = (f32)aim[2];
        dir.z = 0.0f;
        NormalizePlaneDir(&dir);

        aim[0] = pos1.obj->unk24.x - actor->unk24.x;
        aim[1] = pos1.obj->unk24.y - actor->unk24.y;
        aim[2] = pos1.obj->unk24.z - actor->unk24.z;
        v1.x = (f32)aim[0];
        v1.y = (f32)aim[1];
        v1.z = (f32)aim[2];
        v1.z = 0.0f;
        NormalizePlaneDir(&v1);

        {
            int id;

            if (HostNameQuery((int)host->unk38, 0x497F770D, 0, &id) != 0 && id != -1) {
                if (SendMsg(id, 0x400, &pos2) != 0 && pos2.flag == 1 && pos2.obj != 0) {
                    aim[0] = pos2.obj->unk24.x - actor->unk24.x;
                    aim[1] = pos2.obj->unk24.y - actor->unk24.y;
                    aim[2] = pos2.obj->unk24.z - actor->unk24.z;
                    v2.x = (f32)aim[0];
                    v2.y = (f32)aim[1];
                    v2.z = (f32)aim[2];
                    v2.z = 0.0f;
                    NormalizePlaneDir(&v2);
                    if (PlaneDot(&dir, &v1) * PlaneDot(&dir, &v2) < 0.0f)
                        visible = false;
                }
            }
        }

        f32 side = PlaneDot(&dir, &v1);
        if ((side < 0.0f && (beh->flags & 1)) || (side >= 0.0f && !(beh->flags & 1)))
            maxd = actor->model->unk34;
        else
            maxd = actor->model->unk38;
    } else {
        return 0;
    }

    maxd *= maxd;
    if (dist > maxd) {
        if (visible)
            return 0;
    }

    if ((host->unk38 >> 24) == 2) {
        beh->flags |= 0x100;
    } else if ((host->unk38 >> 24) == 0x13) {
        if (pos1.flag != 0)
            beh->flags |= 0x200;
        else
            beh->flags |= 0x400;
    }
    return 0;
}

// Delayed "grab" timer callback: re-queries the host's aim target and aborts the
// hold when the 0x41e type-name query says the target is no longer the one grabbed.
int HostActorTimerDone(Actor* host, Actor* actor)
{
    HostBehaviour* beh = actor->behaviour;

    if (host != 0 && ((int)(host->unk38 >> 24)) == 0x13) {
        HostMsg400 pos;

        if (SendMsg((int)host->unk38, 0x400, &pos) != 0 && pos.flag == 1 && pos.obj != 0) {
            if ((beh->flags & 0x80) == 0) {
                int answer;

                if (HostNameQuery((int)host->unk38, 0x88B4A252, 0, &answer) != 0 &&
                    answer == 0xD028AC2)
                    return 1;
            }
            fn_80204A6C(actor, host->unk38);
        }
    }
    return 1;
}

static inline int HostToUpper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Folds the upper-cased name into the running hash used by the message system (the StrHash of CollectionGhost).
static inline u32 HostNameHash(const char* s, u32 hash)
{
    if (s == 0)
        return 0;

    for (int i = 0; s[i] != 0; i++) {
        hash *= 31;
        hash += HostToUpper(s[i]) & 0xff;
    }
    return hash % 0xffffffff;
}

// Shows the host's link effect only while it is past state 0. Retail repeats this in messages 0xC00 and 0x3001.
static inline void HostShowLinkByState(HostBehaviour* beh)
{
    if (beh->state == 0)
        fn_8001BA30(beh->unk14, 0);
    else
        fn_8001BA30(beh->unk14, 1);
}

// The helpers below are inline in retail: each leaves its result in a scratch register that is then copied into
// the handler's result.

// Message 0x40A.
static inline int HostActorPlayQuery(int* data)
{
    Actor* actor = (Actor*)data[0];
    int target = data[1];
    HostBehaviour* beh = actor->behaviour;
    int answer;

    HostNameQuery(target, 0x947E97, 0, &answer);

    if (ActorPlayAnim((int)actor->unk38, HostNameHash("QUERY", (u32)data[2]), data[1]) != 0)
        return 1;

    if (beh->state == 0 && (beh->flags & 0x20) == 0 && data[2] == 0x7C44EC3D && answer == 1) {
        HostQueryAnimMsg animMsg;

        animMsg.unk04 = 0;
        animMsg.asset = -1;
        data[3] = (s32)0xF21581DE;
        animMsg.unk08 = data[3];
        if (beh->flags & 4)
            animMsg.asset = AssetFind(0xC0A77187, 0x8629270A);
        else
            animMsg.asset = AssetFind(0xC0A77187, 0x251E4A);
        SendMsg(data[1], 0x40b, &animMsg);
    }
    return 1;
}

// Message 0x409.
static inline int HostActorGrabAnim(int* data)
{
    Actor* actor = (Actor*)data[0];
    HostBehaviour* beh = actor->behaviour;

    if ((int)((u32)data[2] >> 24) == 2 && (beh->flags & 4) != 0) {
        ActorPlayAnim((int)actor->unk38, 0xB2CC0DA9, data[2]);
        return 1;
    }
    fn_80204A6C(actor, (u32)data[2]);
    beh->flags |= 0x10;
    return 1;
}

// Message 0xC14.
static inline int HostActorNamedGrab(int* data)
{
    Actor* actor = (Actor*)data[0];
    HostBehaviour* beh = actor->behaviour;

    switch (data[3]) {
    case 0x2072074C:
        fn_80204A6C(actor, (u32)data[2]);
        beh->flags |= 0x10;
        return 1;
    }
    return 0;
}

// Actor message handler of the host behaviour: dispatches the ids the host owns and
// hands everything else to the shared actor message handler.
u32 HostActorMessage(int from, int msg, int* data, int arg)
{
    int result = 0;

    switch (msg) {
    case 0xc00: {
        HostBehaviour* beh = ((Actor*)data[0])->behaviour;

        if (data[1] != 0)
            HostShowLinkByState(beh);
        else
            fn_8001BA30(beh->unk14, 1);
        result = 0;
        break;
    }
    case 0x40a:
        result = HostActorPlayQuery(data);
        break;
    case 0x409:
        result = HostActorGrabAnim(data);
        break;
    case 1:
        result = HostActorHitTest(data);
        break;
    case 0x41d:
        result = HostActorStateSetMsg(data);
        break;
    case 0x41e:
        result = HostActorStateQueryMsg(data);
        break;
    case 0xc14:
        result = HostActorNamedGrab(data);
        break;
    case 0x3000:
        fn_8001BA30(((Actor*)data[0])->behaviour->unk14, 1);
        result = 0;
        break;
    case 0x3001:
    case 0x300b:
        HostShowLinkByState(((Actor*)data[0])->behaviour);
        result = 0;
        break;
    case 4:
        if (fn_802A1D04() == 0 && *(s32*)((u8*)GetPlayer() + 0x2740) != 0) {
            Actor* actor = (Actor*)data[0];
            u32 flags = (u32)data[6] | 0x20000000;

            if ((actor->unkAC & 0x20000000) == 0) {
                u8 mat[24];
                Mtx34 info;
                u32 asset = fn_8003A1F0(actor->unk90, actor->unk9c, ModelAnimate(actor->unk90, 0, 0));

                fn_8016D864(mat, actor->unk50);
                ActorGetMatrix(&info, actor);
                return fn_8002D4E0(actor->unk90, mat, &info, asset, data[1], data[2], data[3], data[4], data[5],
                                   flags & 0xEFFFFFFF, data[0xb], data[0xc]);
            }
            return 0;
        }
        break;
    }

    if (result == 0)
        return ActorDefaultMsg((Actor*)from, msg, data, arg);
    return (result == (int)0xFFF0BDC1) ? 0 : result;
}

// 0x80203f00: the 0x41e "state query" handler of the host behaviour. The caller
// passes an actor in data[0], a query hash in data[1] and reads the answer from
// data[3]. The 0xAD8576FA query answers the hash of the current state name.
u32 HostActorStateQueryMsg(int* data)
{
    Actor* actor = (Actor*)data[0];
    HostBehaviour* beh = actor->behaviour;
    s32 query = data[1];

    switch (query) {
    case 0x4707BB10:
        data[3] = beh->unk10;
        return 1;
    case 0x8629270A:
        if (beh->flags & 4)
            data[3] = 1;
        else
            data[3] = 0;
        return 1;
    case 0x251E4A: {
        s32 state = beh->state;

        if (state == 2 || (u32)(state - 3) <= 1 || (u32)(state - 10) <= 1 || state == 12)
            data[3] = 1;
        else
            data[3] = 0;
        return 1;
    }
    case 0x8AB5B526:
        if (beh->flags & 0x20)
            data[3] = 1;
        else
            data[3] = 0;
        return 1;
    case 0x914B98A8:
        data[3] = (s32)actor->model->unk40;
        return 1;
    case 0xAD8576FA: {
        String stateName(lbl_803BA130[beh->state]);
        String separator("\n");
        const String& joined = stateName + separator;

        fn_8028C188(&data[3], joined.mData, joined.mLength);
        return 1;
    }
    default:
        return 0;
    }
}

// 0x80204118: the setter counterpart of the 0x41e handler: data[0] is the actor,
// data[1] the request hash and data[3] the new value. It toggles the behaviour
// flag bits, stores the hold duration and runs the full release sequence for the
// 0x438A0843 request.
u32 HostActorStateSetMsg(int* data)
{
    Actor* actor = (Actor*)data[0];
    HostBehaviour* beh = actor->behaviour;
    s32 query;

    if (fn_80019F88(data, actor) != 0)
        return 1;

    query = data[1];
    switch (query) {
    case 0x4707BB10:
        beh->unk10 = data[3];
        return 1;
    case 0x8629270A:
        if (data[3] != 0)
            beh->flags |= 4;
        else
            beh->flags &= ~4;
        return 1;
    case 0x251E4A:
        if (data[3] != 0) {
            beh->flags |= 8;
            beh->flags |= 0x10;
            fn_80204A6C(actor, 0xffffffff);
        } else {
            beh->flags &= ~8;
            HostActorReset(actor);
        }
        break;
    case 0x4F7F0EE6:
        if (data[3] != 0) {
            beh->flags |= 0x40;
            beh->flags |= 8;
            beh->flags |= 0x10;
            fn_80204A6C(actor, 0xffffffff);
        } else {
            beh->flags |= 0x40;
            beh->flags &= ~8;
            HostActorReset(actor);
        }
        break;
    case 0x8AB5B526:
        if (data[3] != 0)
            beh->flags |= 0x20;
        else
            beh->flags &= ~0x20;
        return 1;
    case 0x438A0843: {
        s32 anim;

        beh->state = 0;
        anim = actor->model->unkC8;
        if (anim != -1)
            fn_80090974(actor->unk110, 0, anim, 1.0f, 0x50, 0, 0);
        else
            fn_80090974(actor->unk110, 0, actor->model->unk98, 1.0f, 0x50, 0, 0);
        Fn8008E33C(actor->unk110, 0, 1.0f);
        ActorUpdate(actor, 100.0f);
        fn_80090390(actor->unk110, 0);
        actor->unkAC |= 0x800000;
        ActorPlayAnim((int)actor->unk38, 0xC62BD5D6, beh->unk0c);
        ActorPlayAnim((int)actor->unk38, 0xA34BBC0B, beh->unk0c);
        fn_8001BA30(beh->unk14, 0);
        if (lbl_804D5390 == (s32)actor->unk38) {
            fn_8001BA6C(0);
            lbl_804D5390 = 0;
            lbl_804D5394 = 0;
            lbl_804D3398 = (s32)actor->unk38;
        }
        return 1;
    }
    case 0xEA8A9C98:
        if (data[3] != 0)
            beh->flags |= 0x80;
        else
            beh->flags &= ~0x80;
        return 1;
    default:
        break;
    }
    return 0;
}

// 0x80204448: "grabbed actor hit" message handler (message 0x1). Rejects the
// message when the owner is in the released state, optionally separates the two
// actors when their bone hit boxes overlap, then queries the nearest bone hit
// point of the grabbed actor and stores the result in the message buffer.
u32 HostActorHitTest(int* data)
{
    Actor* actor = (Actor*)data[0];
    HostBehaviour* beh = actor->behaviour;

    if ((actor->unkAC & 0x20000000) != 0)
        return 0xFFF0BDC1;

    if (actor->model->unk3c && (beh->flags & 4) == 0) {
        if ((Actor*)data[8] != 0 && (data[2] & 0x4000000) != 0) {
            void* type = 0;
            int kind = ((Actor*)data[8])->unk38 >> 24;

            if (kind == 2)
                type = ((Actor*)data[8])->unk26c8;
            else if (kind == 0x13)
                type = ((Actor*)data[8])->unkC4;

            if (type != 0) {
                u32 id = *(u32*)type;

                if (id != 0x04624485 && id != 0x00013C05 && id != 0xE0AB9B4F &&
                    id != 0x0000FFF5) {
                    u8 hitSelf[0x18];
                    u8 hitTarget[0x18];
                    Mtx34 mtxSelf;
                    Mtx34 mtxTarget;

                    fn_8016D864(hitSelf, actor->unk40);
                    fn_8016D864(hitTarget, ((Actor*)data[8])->unk40);
                    ActorGetMatrix(&mtxSelf, actor);
                    ActorGetMatrix(&mtxTarget, (Actor*)data[8]);
                    if (ModelBoneHitBox((Box*)hitSelf, (Mtx34*)&mtxSelf, (Box*)hitTarget,
                                        (Mtx34*)&mtxTarget) != 0)
                        fn_80204A6C(actor, ((Actor*)data[8])->unk38);
                }
            }
        }
    }

    data[7] = (int)actor->unk90;
    {
        Vec3 pos;
        Vec3 dir;
        Vec3 point;
        Vec3 range;
        s32 asset = fn_8003A1F0(actor->unk90, actor->unk9c, ModelAnimate((int)actor->unk90, 0, 0));

        s32* src = (s32*)data[1];

        pos.x = (f32)src[0];
        pos.y = (f32)src[1];
        pos.z = (f32)src[2];
        dir.x = (f32)src[3];
        dir.y = (f32)src[4];
        dir.z = (f32)src[5];

        if (ModelBoneHitNearest((int)&pos, (int)&dir, (int)actor->unk90, asset, &data[5],
                                &point, &range, (unsigned int*)&data[3]) != 0) {
            data[0xc] = (int)point.x;
            data[0xd] = (int)point.y;
            data[0xe] = (int)point.z;
            data[0xf] = (int)(4096.0f * range.x);
            data[0x10] = (int)(4096.0f * range.y);
            data[0x11] = (int)(4096.0f * range.z);
            return 1;
        }
    }
    return 0xFFF0BDC1;
}

// 0x80204730: registers the host actor: allocates its behaviour block, attaches
// it to the actor and adds the actor to the fear system.
int HostActorInit(Actor* actor)
{
    HostBehaviour* beh;

    lbl_804D5390 = 0;
    lbl_804D5394 = 0;
    lbl_804D3398 = (s32)actor->unk38;

    if (ActorInitBase(actor) == 0) {
        actor->unkAC |= 0x1000000;
        return 0;
    }

    beh = (HostBehaviour*)VAlloc(0x30);
    memset(beh, 0, 0x30);
    beh->state = 0;
    beh->flags = 0;
    beh->unk08 = 0.0f;
    beh->unk0c = -1;
    beh->unk10 = 0;
    actor->behaviour = beh;
    actor->unkAC |= 0x100000;

    beh->unk14 = (void*)fn_80019BA8(actor->unk50, actor);
    fn_8001BA30(beh->unk14, 0);
    FearObjAdd(actor);
    return 1;
}

extern "C" void fn_8016F120(u32 sound, Vec3i* pos);
extern "C" void fn_801D550C(void* link);
extern "C" void fn_800E0CB8(int* v, int* out);
void HostActorHoldTimerDone(int from, void* p);
void HostActorBeginTimerDone(int from, void* p);
int RoomsFindAtInt(IVec3* pos, int* rooms, int max);
void* OwnerGetInfo(unsigned long handle);

// The 0xc12 message: play `anim` and call `done` when it ends.
struct HostTimerMsg {
    s32 unk00;                      // 0x00  not set
    s32 anim;                       // 0x04
    s32 unk08;                      // 0x08
    s32 unk0c;                      // 0x0c
    s32 unk10;                      // 0x10
    void (*done)(int, void*);       // 0x14
    void* arg;                      // 0x18
};

// Re-attaches every attached actor. Retail repeats this block in HostActorReset and HostActorBegin.
static inline void AttachHostLinks(Actor* actor)
{
    int i;
    HostBehaviour* beh = actor->behaviour;

    if (actor != 0 && actor->unk128 != 0) {
        for (i = 0; i < actor->unk124; i++) {
            fn_801D550C(actor->unk128[i].unk4);
            beh->flags |= 2;
        }
    }
}

// What the end of a hold animation does. HostActorReset repeats the body of HostActorHoldTimerDone when
// there is no animation to wait for.
static inline void HostHoldExpired(Actor* actor)
{
    HostBehaviour* beh = actor->behaviour;

    switch (beh->state) {
    case 5:
        beh->state = 0;
        ActorPlayAnim((int)actor->unk38, 0xA34BBC0B, beh->unk0c);
        break;
    case 4:
        beh->state = 5;
        HostActorReset(actor);
        break;
    case 0xc:
        fn_8001BA6C(0);
        lbl_804D5394 = 0;
        lbl_804D3398 = (s32)actor->unk38;
        beh->state = 5;
        HostActorReset(actor);
        break;
    }
}

// Likewise for HostActorBegin and the body of HostActorBeginTimerDone.
static inline void HostBeginExpired(Actor* actor)
{
    HostBehaviour* beh = actor->behaviour;

    switch (beh->state) {
    case 6:
        beh->state = 8;
        break;
    case 7:
        beh->state = 9;
        break;
    case 10:
        beh->state = 0xb;
        ActorPlayAnim((int)actor->unk38, 0xB7F9A308, beh->unk0c);
        break;
    case 1:
        beh->state = 2;
        HostActorBegin(actor);
        break;
    case 2:
        beh->state = 3;
        ActorPlayAnim((int)actor->unk38, 0xB7F9A308, beh->unk0c);
        break;
    }
}

// 0x80204804: releases the held target (or finishes the release when already releasing).
void HostActorReset(Actor* actor)
{
    HostBehaviour* beh = actor->behaviour;
    HostTimerMsg msg;
    u32 sound;

    if (beh->state == 0 || (beh->flags & 8) != 0)
        return;

    if (beh->state == 0xb || beh->state == 2 || beh->state == 3 || beh->state == 0xa) {
        bool early = (beh->state == 2 || beh->state == 3);

        beh->state = early ? 4 : 0xc;
        if ((beh->flags & 1) && actor->model->unkA0 != -1)
            msg.anim = actor->model->unkA0;
        else
            msg.anim = actor->model->unk98;
        ActorPlayAnim((int)actor->unk38, 0xC62BD5D6, beh->unk0c);
        sound = actor->model->unkB8;
    } else {
        beh->state = 5;
        msg.anim = actor->model->unkC8;
        sound = actor->model->unkD8;
        fn_8001BA30(beh->unk14, 0);
    }

    if (msg.anim >= 0) {
        msg.unk08 = 0;
        msg.unk0c = 0x10;
        msg.unk10 = 0x1000;
        msg.done = HostActorHoldTimerDone;
        msg.arg = actor;
        AttachHostLinks(actor);
        SendMsg((int)actor->unk8c, 0xc12, &msg);
        if (beh->state == 4 || beh->state == 0xc) {
            if ((beh->flags & 0x40) == 0)
                fn_8016F120(sound, &actor->unk24);
            beh->flags &= ~0x40;
        }
    } else {
        HostHoldExpired(actor);
    }
}

// 0x80204a6c: starts holding `id`, if this actor is free and the target stands in the same room.
void fn_80204A6C(Actor* actor, u32 id)
{
    Actor* target = (Actor*)OwnerGetInfo(id);
    HostBehaviour* beh = actor->behaviour;

    if (((beh->flags & 8) || PlayerInHost(GetPlayer()) != 0) && beh->state == 0) {
        if ((int)((u32)beh->unk0c >> 24) == 2)
            lbl_804D5398 = 1;
        if ((int)((u32)beh->unk0c >> 24) == 2 && lbl_804D5394 == 1 && fn_802A1D04() == 0)
            return;

        if (target != 0 && (int)(target->unk38 >> 24) == 2) {
            Vec3 local;
            IVec3 pos;
            int rooms[8];
            Mtx34 m;
            int room;
            int other;

            {
                f32 x, y, z;

                ActorGetMatrix(&m, target);
                fn_800A0168(&m, &m);
                x = (f32)target->unk24.x;
                y = (f32)target->unk24.y;
                z = (f32)target->unk24.z;
                fn_800A0030(&local, &m, &local);
                local.x = (f32)target->unk40[3];
                x += local.x;
                pos.x = (int)x;
                local.y = (f32)target->unk40[4];
                y += local.y;
                pos.y = (int)y;
                local.z = (f32)target->unk40[5];
                z += local.z;
                pos.z = (int)z;
            }
            if (RoomsFindAtInt(&pos, rooms, 8) > 0)
                room = rooms[0];
            else
                return;
            {
                f32 x, y, z;

                ActorGetMatrix(&m, target);
                fn_800A0168(&m, &m);
                x = (f32)target->unk24.x;
                y = (f32)target->unk24.y;
                z = (f32)target->unk24.z;
                fn_800A0030(&local, &m, &local);
                local.x = (f32)target->unk40[0];
                x += local.x;
                pos.x = (int)x;
                local.y = (f32)target->unk40[1];
                y += local.y;
                pos.y = (int)y;
                local.z = (f32)target->unk40[2];
                z += local.z;
                pos.z = (int)(z + 130.0f);
            }
            if (RoomsFindAtInt(&pos, rooms, 8) > 0)
                other = rooms[0];
            else
                return;
            if (room != other)
                return;
        }

        beh->unk0c = id;
        if ((int)((u32)beh->unk0c >> 24) == 2)
            beh->state = 6;
        else
            beh->state = 1;
        HostActorBegin(actor);
        ActorPlayAnim((int)actor->unk38, 0x473ACE79, beh->unk0c);
    }
}

// 0x80204e1c: starts the grab animation for the target in beh->unk0c.
void HostActorBegin(Actor* actor)
{
    HostBehaviour* beh = actor->behaviour;
    HostTimerMsg msg;
    u32 sound;

    if (beh->state == 6 || beh->state == 1) {
        msg.anim = actor->model->unkC4;
        sound = actor->model->unkD4;
        if ((int)((u32)beh->unk0c >> 24) == 2) {
            lbl_804D5390 = (s32)actor->unk38;
            lbl_804D5398 = 0;
        }
    } else {
        beh->flags &= ~1;
        if (beh->unk0c != -1) {
            HostMsg400 pos;

            if (SendMsg(beh->unk0c, 0x400, &pos) != 0 && pos.obj != 0) {
                int aim[3];
                int delta[3];

                ActorAim(aim, actor, (int)actor->model->unk40);
                aim[2] = 0;
                fn_800E0CB8(aim, aim);
                delta[0] = pos.obj->unk24.x - actor->unk24.x;
                delta[1] = pos.obj->unk24.y - actor->unk24.y;
                delta[2] = pos.obj->unk24.z - actor->unk24.z;
                fn_800E0CB8(delta, delta);
                if (aim[0] * delta[0] + aim[1] * delta[1] + aim[2] * delta[2] < 0)
                    beh->flags |= 1;
            }
        }
        if ((beh->flags & 1) && actor->model->unk9c != -1)
            msg.anim = actor->model->unk9c;
        else
            msg.anim = actor->model->unk94;
        sound = actor->model->unkAC;
        AttachHostLinks(actor);
        fn_8001BA30(beh->unk14, 1);
    }

    if (msg.anim >= 0) {
        msg.unk08 = 0;
        msg.unk0c = 0x10;
        msg.unk10 = 0x1000;
        msg.done = HostActorBeginTimerDone;
        msg.arg = actor;
        SendMsg((int)actor->unk8c, 0xc12, &msg);
        if ((beh->flags & 0x40) == 0)
            fn_8016F120(sound, &actor->unk24);
        else if (beh->state == 2 || beh->state == 0xa)
            beh->flags &= ~0x40;
    } else {
        HostBeginExpired(actor);
    }
}

extern "C" void fn_800265d4(u32 handle, int msg, void* data);
extern "C" void fn_800E0CB8(int* v, int* out);
void HostActorHoldTimerDone(int from, void* p)
{
    Actor* actor = (Actor*)p;
    HostBehaviour* beh = actor->behaviour;

    switch (from) {
    case 0x1B83833F:
        switch (beh->state) {
        case 5:
            beh->state = 0;
            ActorPlayAnim((int)actor->unk38, 0xA34BBC0B, beh->unk0c);
            break;
        case 4:
            beh->state = 5;
            HostActorReset(actor);
            break;
        case 0xc:
            fn_8001BA6C(0);
            lbl_804D5394 = 0;
            lbl_804D3398 = (s32)actor->unk38;
            beh->state = 5;
            HostActorReset(actor);
            break;
        }
        break;
    }
}

// 0x802051f0: callback of the 0xc12 "restart hold timer" message that
// HostActorBegin starts for a held target. On expiry it advances the hold state
// machine by one step and plays the grab animation in the states that need it.
void HostActorBeginTimerDone(int from, void* p)
{
    Actor* actor = (Actor*)p;
    HostBehaviour* beh = actor->behaviour;

    switch (from) {
    case 0x1B83833F:
        switch (beh->state) {
        case 6:
            beh->state = 8;
            break;
        case 7:
            beh->state = 9;
            break;
        case 10:
            beh->state = 0xb;
            ActorPlayAnim((int)actor->unk38, 0xB7F9A308, beh->unk0c);
            break;
        case 1:
            beh->state = 2;
            HostActorBegin(actor);
            break;
        case 2:
            beh->state = 3;
            ActorPlayAnim((int)actor->unk38, 0xB7F9A308, beh->unk0c);
            break;
        }
        break;
    }
}
