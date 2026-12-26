// u_8012318C.cpp: hazard target tracking (0x8012318C-0x80125B38), split from u_80120D98.cpp: .sdata2 repeats 0.0f, 1.0f,
// 3000.0f and 5000.0f in a group of its own. Names are descriptive guesses.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

// Types shared with u_80120D98.cpp (names/types are descriptive guesses).
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef int s32;
typedef float f32;

struct ZoneList;
// A named asset: looked up by name hash and cached.
struct SplineNameEntry {
    const char* name; // 0x00
    u32 group;        // 0x04
    u32 hash;         // 0x08
    s32 asset;        // 0x0C
};

// Zone record filled in by ZoneInit (u_800D14A8.cpp).
struct ZoneObject {
    u8 pad00[0x10];
    s32 unk10;      // 0x10
    u32 slot14;     // 0x14
    f32 radius;     // 0x18
    u8 pad1C[0x20];
};

// One 0x14C-byte spline slot as handed out by SplineSlotAlloc.
struct HazardSpline {
    s32 color;          // 0x00
    s32 unk04;          // 0x04
    ZoneObject zoneObj; // 0x08
    u8 zoneCtx[0x108];  // 0x44
};

struct Actor {
    u8 pad00[0x24];
    IVec3 pos;        // 0x24
    u8 pad30[0x54];   // 0x30
    s32* typeId;      // 0x84
    u8 pad88[0x4];    // 0x88
    s32 handle;       // 0x8C
    s32 model;        // 0x90
    u8 pad94[0x10];   // 0x94
    HazardSpline* zone; // 0xA4
    u8 padA8[0x4];    // 0xA8
    u32 flags;        // 0xAC
};

// --- hazard target selection (descriptive names; the retail names are unknown) ---

extern "C" s32 SendMsg(s32, s32, void*);

// Asks the target's 0x41E handler for the value stored under a name hash (the same helper as in u_8012E648).
static inline void QueryNameOut(int* out, int target, u32 hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// The approved FastSqrt asm block (as in u_800E0CB8): square root from the paired-single estimates, which C
// cannot produce.
inline float FastSqrt(float x) {
    register float r;
    float y;

    if (x <= 0.0f) {
        return 0.0f;
    } else {
        asm {
            lfs r, x
            ps_rsqrte r, r
            ps_res r, r
            stfs r, y
        }
        return y;
    }
}

// Payload of the messages an actor receives; word 0 is the owning actor.
struct HazardMsgData {
    Actor* owner;  // 0x00
    s32 hash;      // 0x04
    s32 unk08;     // 0x08
    s32 value;     // 0x0C
    s32 unk10;     // 0x10
    s32 unk14;     // 0x14
    s32 state;     // 0x18
};

// Type data of a character; only the kind word is named.
struct OwnerInfo {
    u8 pad00[0x174];
    u32 kind;  // 0x174
};

struct Owner {
    u8 pad00[0xC4];
    OwnerInfo* info;  // 0xC4
};

s32 OwnerId(Owner*);
s32 HandleToPlayer(s32);
s32 PlayerTeam(s32);
int FollowLineCheck(Actor* self, Actor* target);

// Returns 1 when `handle` is a live, hostile target of `self`. Twin of fn_8012E648 and IsValidAttackTarget.
s32 HazardCheckTarget(Owner* self, s32 handle) {
    if (handle == OwnerId(self)) {
        return 0;
    }
    Msg400 q;
    if (SendMsg(handle, 0x400, &q) != 0 && q.actor != 0 && q.state == 1) {
        if (PlayerTeam(HandleToPlayer(OwnerId(self))) == PlayerTeam(HandleToPlayer(handle))) {
            return 0;
        }
        if (PlayerTeam(HandleToPlayer(handle)) == -1) {
            int value;
            QueryNameOut(&value, handle, 0xDC13F8AB);
            if (value != 0) {
                return 0;
            }
            int other;
            QueryNameOut(&other, handle, 0x6C47D293);
            if (other == -1) {
                QueryNameOut(&other, handle, 0x01E4326A);
            }
            if (other == -1) {
                return 0;
            }
            if (PlayerTeam(HandleToPlayer(OwnerId(self))) == PlayerTeam(HandleToPlayer(other))) {
                return 0;
            }
        }
        if (self->info->kind == 0xA5AB0748) {
            return 1;
        }
        if (q.flags & 2) {
            return 1;
        }
    }
    return 0;
}

// Message port of the tracked object: a callback at 0x30 takes the payload.
struct HazardMsgPort {
    u8 pad00[0x30];
    s32 (*send)(s32, void*);  // 0x30
};

struct HazardTargetMsg {
    void* port;  // 0x00
    s32 handle;  // 0x04
};

// What the tracker keeps at +0xE0. The leading words are the state and the goal it was given: a position
// (goalKind 1) or an object handle (goalKind 2).
struct HazardTargetList {
    s32 unk00;     // 0x00
    s32 goalKind;  // 0x04
    f32 limit;     // 0x08, distance at which the goal counts as reached
    union {
        Vec3 pos;   // 0x0C, goalKind 1
        s32 target; // 0x0C, goalKind 2
    };
    s32 state;     // 0x18
    s32 handle;    // 0x1C
    s32 count;     // 0x20
    f32 timer;     // 0x24
    u32 flags;     // 0x28
    s32 items[4];  // 0x2C
};

// A tracked actor: the message port that reaches it plus its entry list.
struct HazardTrackOwner {
    void (*send)(u32 msg, void* self);  // 0x00
    u8 pad04[0xDC];
    HazardTargetList* list;  // 0xE0
};

// Target actor as handed back by SendMsg(handle, 0x400, &actor).
struct HazardTargetActor {
    u8 pad00[0x24];
    s32 posFixed[3];  // 0x24, positions kept as integers
    u8 pad30[0x08];
    s32 handle;  // 0x38
};

struct HazardTrackActor {
    u8 pad00[0x24];
    s32 posFixed[3];  // 0x24, positions kept as integers
    u8 pad30[0x108];
    f32 timerCut;  // 0x138
    u8 pad13C[0x104];
    f32 moveDir[3];  // 0x240
    u8 pad24C[0x1C];
    s32 unk268;       // 0x268
    u8 pad26C[0x4];
    u8 pad270[0x18];
    s32 unk288;      // 0x288
    u8 pad28C[0x20];
    f32 scale2AC;  // 0x2AC
    u8 pad2B0[0x308];
    f32 reach5B8;  // 0x5B8
    u8 pad5BC[0x30];
    HazardTrackOwner* owner;  // 0x5EC
    u8 pad5F0[0x2A4];
    u8 pad894[0x6C];
    f32 field900;  // 0x900
};

extern "C" f32 sqrtf(f32);

// Engine helpers used by the hazard aim/pad code below.
float SegmentClosestSquaredDist(float* p1, float* p2, float* p3, float* p4, float* p5);
extern "C" void fn_800A0030(Vec3*, Mtx34*, Vec3*);
extern "C" void fn_800A0168(Mtx34*, Mtx34*);
extern "C" void fn_800E1098(Vec3*, Vec3*, f32);
void FollowSetTargetObj(void* range, void* obj);
void RangeResetPending(void* range);
void ActorGetMatrix(Mtx34*, const Actor*);

// Controller helpers.
extern "C" s32 fn_800B26B8(void*);
extern "C" void fn_800B261C(void*, s32, HazardTargetActor**);
extern "C" s32 fn_800B1EF4(void*, s32);
extern "C" void fn_800B1F20(void*, s32);
extern "C" u32 fn_800B1ED4(void*, s32);
extern "C" void fn_800B1AB8(f32, void*, s32, s32);
extern "C" s32 fn_80162940(void*, s32);
extern "C" void fn_80162610(void*, void*, s32);
extern "C" s32 rand();

f32 HazardTargetAimDir(void* actor, Vec3* out);

// Reply of the 0x400 message: word 0 is the object the target belongs to.
struct HazardTargetProbe {
    void* object;  // 0x00
    u8 pad04[0x1C];
};

// Engine/actor helpers used by the target tracking code below.
extern "C" s32 fn_800A1F94(u32 handle);
void* FollowGetTargetObj(void* range);
f32 OwnerValue(Owner* owner, Vec3* pos);
f32 OwnerValue(Owner* owner, void* actor);
int FollowLineCheckPos(void* self, float* pos);
typedef void (*HazardCallback)(void*, void*);
extern "C" void fn_800B6CAC(void*, HazardCallback);
extern "C" s32 fn_800BAF40(void*);
extern "C" void fn_800BC5A8(void*, void*);
extern "C" void fn_800BC56C(void*, void*);
extern "C" void* memset(void*, int, unsigned long);

// Whether a handle is in the target list.
static inline s32 HazardTargetFind(HazardTargetList* list, s32 handle) {
    for (s32 i = 0; i < list->count; i++) {
        if (handle == list->items[i]) {
            return 1;
        }
    }
    return 0;
}

// Adds a handle to the target list (up to four).
static inline void HazardTargetAdd(HazardTargetList* list, s32 handle) {
    if (list->count != 4) {
        list->items[list->count] = handle;
        list->count++;
    }
}

// Removes a handle from the target list; false when it is not in it. Retail expands this block where a
// target stops answering.
static inline s32 HazardTargetRemove(HazardTargetList* list, s32 handle) {
    s32 i;
    s32 index = -1;

    for (i = 0; i < list->count; i++) {
        if (handle == list->items[i]) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        // The original copies the same entry every time around (index, not i), as compiled.
        for (i = index; i < list->count - 1; i++) {
            list->items[index] = list->items[index + 1];
        }
        list->count--;
        list->items[list->count] = -1;
        return 1;
    }
    return 0;
}

// Keeps the owner's list of up to four tracked targets up to date. Twin of fn_8012E9C0 (u_8012E648).
// Zone walk callback (ZoneWalkFn): `node` is the message port of the object found, `arg` the tracking actor.
s32 HazardTrackTarget(u32 type, u32 node, f32 distSq, s32 arg) {
    HazardTrackActor* actor = (HazardTrackActor*)arg;
    HazardTrackOwner* owner = actor->owner;
    Msg400 q;

    q.actor = (Actor*)node;
    ((HazardMsgPort*)node)->send(0x400, &q);
    switch (type) {
    case 0:
    case 1: {
        int name;
        QueryNameOut(&name, q.ownerId, 0x5C8F66F9);
        if (q.actor != 0 && name == 0xBE8E7AFD) {
            if (!HazardTargetFind(owner->list, q.ownerId)) {
                if (FastSqrt(distSq) < 5500.0f && FollowLineCheck((Actor*)actor, (Actor*)q.actor) != 0) {
                    HazardTargetAdd(owner->list, q.ownerId);
                }
            } else if (FastSqrt(distSq) > 5500.0f) {
                HazardTargetRemove(owner->list, q.ownerId);
            }
        }
        break;
    }
    case 2:
        break;
    }
    return 1;
}

// The swept segment ahead of the hazard and the closest target capsule found along it.
struct HazardAimSweep {
    Vec3 start;    // 0x00
    Vec3 end;      // 0x0C
    Vec3 bottom;   // 0x18, capsule of the closest target
    Vec3 top;      // 0x24
    f32 radius;    // 0x30
    f32 t;         // 0x34, position of the closest point along the segment
    f32 dist;      // 0x38, its squared distance
};

// The point at `t` along a segment. The same block is expanded for the path and for the capsule, here and in
// fn_8012EC3C (u_8012E648).
static inline void SegmentPoint(Vec3* out, const Vec3* from, const Vec3* to, f32 t) {
    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
    out->x *= t;
    out->y *= t;
    out->z *= t;
    out->x += from->x;
    out->y += from->y;
    out->z += from->z;
}

// Sums a steering direction away from the tracked targets ahead of the hazard and returns the accumulated
// weight. Writes the direction into out (0 when none).
f32 HazardTargetAimDir(void* actor, Vec3* out) {
    s32 i;
    HazardTrackActor* self = (HazardTrackActor*)actor;
    HazardTrackOwner* owner = self->owner;
    HazardTargetList* list = owner->list;

    if (actor == 0) {
        return 0.0f;
    }
    if (list == 0) {
        return 0.0f;
    }
    if (list->count <= 0) {
        return 0.0f;
    }

    f32 weight = 0.0f;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;

    for (i = 0; i < list->count; i++) {
        HazardAimSweep sweep;
        Mtx34 matrix;
        HazardTargetProbe probe;
        Vec3 push;
        Vec3 bottom;
        Vec3 top;
        Vec3 near;
        Vec3 side;
        f32 t;

        sweep.dist = 999999.0f;
        sweep.t = 1.1f;
        sweep.radius = self->field900;
        sweep.start.x = (f32)self->posFixed[0];
        sweep.start.y = (f32)self->posFixed[1];
        sweep.start.z = (f32)self->posFixed[2];
        sweep.end.x = self->moveDir[0];
        sweep.end.y = self->moveDir[1];
        sweep.end.z = self->moveDir[2];
        sweep.end.x *= 5.0f;
        sweep.end.y *= 5.0f;
        sweep.end.z *= 5.0f;
        sweep.end.x = sweep.start.x + sweep.end.x;
        sweep.end.y = sweep.start.y + sweep.end.y;
        sweep.end.z = sweep.start.z + sweep.end.z;

        if (SendMsg(list->items[i], 0x400, &probe) == 0) {
            if (HazardTargetRemove(owner->list, list->items[i])) {
                i--;
                list->timer = 5000.0f;
            }
            continue;
        }

        HazardTargetActor* target = (HazardTargetActor*)probe.object;
        bottom.x = (f32)target->posFixed[0];
        bottom.y = (f32)target->posFixed[1];
        bottom.z = (f32)target->posFixed[2];
        top.x = 0.0f;
        top.y = 0.0f;
        top.z = 0.0f;
        top.x = bottom.x + top.x;
        top.y = bottom.y + top.y;
        top.z = bottom.z + top.z;

        f32 dist = SegmentClosestSquaredDist(&sweep.start.x, &sweep.end.x, &bottom.x, &top.x, &t);
        f32 reach = 4500.0f + sweep.radius;
        reach *= reach;
        reach *= 1.5f;
        if (dist < reach && t < sweep.t && t > 0.0f) {
            sweep.t = t;
            sweep.dist = dist;
            sweep.bottom = bottom;
            sweep.top = top;
        }

        SegmentPoint(&near, &sweep.start, &sweep.end, sweep.t);
        SegmentPoint(&side, &sweep.bottom, &sweep.top, sweep.t);

        ActorGetMatrix(&matrix, (Actor*)self);
        fn_800A0030(&near, &matrix, &near);
        fn_800A0030(&side, &matrix, &side);

        push.x = 0.0f;
        push.y = 0.0f;
        push.z = 0.0f;
        f32 dy = side.y - near.y;
        if (dy > 5.0f) {
            push.y = -512.0f;
        } else if (dy < -5.0f) {
            push.y = 512.0f;
        }
        f32 dx = side.x - near.x;
        if (dx > 5.0f) {
            push.x = -512.0f;
        } else if (dx < -5.0f) {
            push.x = 512.0f;
        } else if (side.x < 0.0f) {
            push.x = 512.0f;
        } else {
            push.x = -512.0f;
        }
        fn_800A0168(&matrix, &matrix);
        fn_800A0030(&push, &matrix, &push);
        out->x += push.x;
        out->y += push.y;
        out->z += push.z;
        fn_800E1098(out, out, self->scale2AC * self->timerCut / 1000.0f);

        if (sweep.t <= 0.2f) {
            weight += 1.0f;
        } else {
            weight += 0.2f + (0.8f - 0.8f * (sweep.t - 0.2f) / 0.8f);
        }
    }

    if (list->count > 0) {
        return weight;
    }
    return 0.0f;
}

// Distance to the goal, -1 when there is none or it does not answer. The three goal helpers below are each
// repeated in HazardTrackListUpdateMain, HazardTrackListUpdateAlt and HazardTrackListRefresh.
static inline f32 HazardGoalDistance(HazardTrackActor* self, HazardTargetList* list) {
    switch (list->goalKind) {
    case 2: {
        Msg400 q;

        if (list->target != -1 && SendMsg(list->target, 0x400, &q) != 0 && q.actor != 0) {
            return OwnerValue((Owner*)self, q.actor);
        }
        return -1.0f;
    }
    case 1:
        return OwnerValue((Owner*)self, &list->pos);
    case 0:
    default:
        return -1.0f;
    }
}

// Whether the goal is in a clear line.
static inline s32 HazardGoalVisible(HazardTrackActor* self, HazardTargetList* list) {
    switch (list->goalKind) {
    case 2: {
        Msg400 q;

        memset(&q, 0, sizeof(q));
        if (SendMsg(list->target, 0x400, &q) != 0) {
            return FollowLineCheck((Actor*)self, (Actor*)q.actor);
        }
        return 0;
    }
    case 1:
        return FollowLineCheckPos(self, &list->pos.x);
    case 0:
    default:
        return 0;
    }
}

// Sends the tracker towards the goal.
static inline void HazardGoalMoveTo(HazardTrackActor* self, HazardTargetList* list) {
    switch (list->goalKind) {
    case 2: {
        Msg400 q;

        memset(&q, 0, sizeof(q));
        if (SendMsg(list->target, 0x400, &q) != 0) {
            fn_800BC56C(self, q.actor);
        }
        break;
    }
    case 1:
        fn_800BC5A8(self, &list->pos);
        break;
    case 0:
    default:
        break;
    }
}

// Name query that also reports whether the target handled it (as in u_8011818C).
static inline int QueryNameSent(int target, u32 hash, int* out) {
    QueryMsg q;
    int sent;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    sent = SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
    return sent;
}

// Keeps the hazard's list of tracked targets current: adopts the target the
// controller points at and drops entries that no longer answer the 0x400 query.
// With a target in the list the hazard also ages the list timer and checks the
// controller buttons that make it call out to the target.
s32 HazardTrackListUpdate(HazardTrackActor* self, HazardTrackOwner* owner) {
    if (self == 0) {
        return 0;
    }

    HazardTargetList* list = owner->list;
    s32 slot = fn_800B26B8(self);
    HazardTargetActor* target;

    fn_800B261C(self, slot, &target);
    if (slot < 4 && fn_800B1EF4(self, slot) == 0 && target != 0 &&
        HazardCheckTarget((Owner*)self, target->handle) != 0) {
        fn_800B1F20(self, slot);
        if ((fn_800B1ED4(self, slot) & 0x80) == 0) {
            fn_800B1AB8(-1.0f, self, slot, 1);
        }
        if (fn_800B1ED4(self, slot) & 0x80) {
            owner->send(0x7a16c04f, self);
        } else {
            s32 team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)self)));
            s32 other = PlayerTeam(HandleToPlayer(target->handle));

            if (other != team) {
                list->handle = target->handle;
                if (slot == 1) {
                    owner->send(0x64f367a2, self);
                } else if (slot == 2) {
                    owner->send(0x5a19e256, self);
                }
            } else {
                if (slot == 1) {
                    owner->send(0xbedce15e, self);
                } else if (slot == 2) {
                    owner->send(0xcd30830a, self);
                }
            }
        }
    }

    while (list->count > 0) {
        Msg400 q;

        if (SendMsg(list->items[0], 0x400, &q) == 1) {
            FollowSetTargetObj(self->pad270, q.actor);
            break;
        }
        if (!HazardTargetRemove(owner->list, list->items[0])) {
            RangeResetPending(self->pad270);
            return 1;
        }
    }

    if (list->goalKind == 0) {
        return 1;
    }
    if (list->count <= 0) {
        return 1;
    }
    if (fn_80162940(self->pad894, 0x1000) != 0) {
        owner->send(0xe929adb6, self);
        return 1;
    }
    if (fn_80162940(self->pad894, 2) != 0 && fn_80162940(self->pad894, 8) != 0 &&
        self->reach5B8 > (f32)rand() / 32767.0f) {
        fn_80162610(self, self->pad894, 2);
    } else if (fn_80162940(self->pad894, 1) != 0 && fn_80162940(self->pad894, 4) != 0) {
        fn_80162610(self, self->pad894, 1);
    }

    f32 t = list->timer - self->timerCut;

    list->timer = t;
    if (t < 0.0f) {
        list->timer = 5000.0f;
        return 1;
    }
    return 0;
}

// --- hazard target tracking (continued) ---

// Per-frame update of the hazard's target tracking state: adopts the target the
// controller points at, ages the target distance limit, drops targets that stop
// answering the 0x400 query and drives the target call-out messages. Returns 1
// while the hazard should keep tracking.
s32 HazardTrackListUpdateMain(HazardTrackActor* self, HazardTrackOwner* owner) {
    if (self == 0) {
        return 0;
    }

    HazardTargetList* list = owner->list;

    if ((s32)((u32)list->state >> 24) == 0x13 && fn_800A1F94(list->state) == 0) {
        list->state = -1;
        RangeResetPending(self->pad270);
        return 1;
    }

    FollowGetTargetObj(self->pad270);
    s32 slot = fn_800B26B8(self);
    HazardTargetActor* target;

    fn_800B261C(self, slot, &target);
    if (slot < 4 && fn_800B1EF4(self, slot) == 0 && target != 0 &&
        HazardCheckTarget((Owner*)self, target->handle) != 0) {
        fn_800B1F20(self, slot);
        if ((fn_800B1ED4(self, slot) & 0x80) == 0) {
            fn_800B1AB8(-1.0f, self, slot, 1);
        }
        if (fn_800B1ED4(self, slot) & 0x80) {
            owner->send(0x7a16c04f, self);
        } else {
            s32 team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)self)));
            s32 other = PlayerTeam(HandleToPlayer(target->handle));

            if (other != team) {
                list->handle = target->handle;
                if (slot == 1) {
                    owner->send(0x64f367a2, self);
                } else if (slot == 2) {
                    owner->send(0x5a19e256, self);
                }
            } else {
                if (slot == 1) {
                    owner->send(0xbedce15e, self);
                } else if (slot == 2) {
                    owner->send(0xcd30830a, self);
                }
            }
        }
    }

    if (list->goalKind == 0) {
        return 1;
    }
    if (list->count <= 0) {
        fn_800B6CAC(self, (HazardCallback)HazardTargetAimDir);
        return 1;
    }

    if (HazardGoalDistance(self, list) < list->limit) {
        owner->send(0x3147a953, self);
        list->goalKind = 0;
        RangeResetPending(self->pad270);
        return 1;
    }

    if (HazardGoalVisible(self, list)) {
        if (list->goalKind == 2) {
            int open;

            if (QueryNameSent(list->target, 0x33032FA9, &open)) {
                if (open != 0) {
                    owner->send(0x6d5846fd, self);
                } else {
                    owner->send(0x30a0d567, self);
                }
            }
        } else {
            owner->send(0x6d5846fd, self);
        }
    }

    f32 timer = list->timer - self->timerCut;

    list->timer = timer;
    if (timer < 0.0f) {
        return 1;
    }

    if (fn_800BAF40(self) == -1) {
        HazardGoalMoveTo(self, list);
        if (fn_800BAF40(self) == -1) {
            owner->send(0xacbec0a8, self);
        }
    }
    return 0;
}

// Variant of the target-list update: also validates the target it is already
// tracking through the 0x400 query and reacts to the controller buttons that
// make the hazard call out to the target. Returns 1 while tracking continues.
s32 HazardTrackListUpdateAlt(HazardTrackActor* self, HazardTrackOwner* owner) {
    if (self == 0) {
        return 0;
    }

    HazardTargetActor* current;
    s32 slot;
    HazardTargetList* list;
    HazardTargetActor* target;

    list = owner->list;

    if ((s32)((u32)list->state >> 24) == 0x13 && fn_800A1F94(list->state) == 0) {
        list->state = -1;
        RangeResetPending(self->pad270);
        return 1;
    }

    current = (HazardTargetActor*)FollowGetTargetObj(self->pad270);
    slot = fn_800B26B8(self);
    fn_800B261C(self, slot, &target);
    if (slot < 4 && fn_800B1EF4(self, slot) == 0 && target != 0 && target != current &&
        HazardCheckTarget((Owner*)self, target->handle) != 0) {
        int found;
        QueryNameOut(&found, target->handle, 0x6C47D293);

        fn_800B1F20(self, slot);
        if ((fn_800B1ED4(self, slot) & 0x80) == 0 &&
            (found == -1 || (s32)((u32)found >> 24) != 1)) {
            fn_800B1AB8(-1.0f, self, slot, 1);
        }
        if (fn_800B1ED4(self, slot) & 0x80) {
            owner->send(0x7a16c04f, self);
        } else {
            s32 team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)self)));
            s32 other = PlayerTeam(HandleToPlayer(target->handle));

            if (other != team) {
                list->handle = target->handle;
                if (slot == 1) {
                    owner->send(0x64f367a2, self);
                } else if (slot == 2) {
                    owner->send(0x5a19e256, self);
                }
            } else {
                if (slot == 1) {
                    owner->send(0xbedce15e, self);
                } else if (slot == 2) {
                    owner->send(0xcd30830a, self);
                }
            }
        }
    }

    if (list->goalKind == 0) {
        return 1;
    }
    if (list->state == -1) {
        return 1;
    }
    if (current == 0 || HazardCheckTarget((Owner*)self, current->handle) == 0) {
        list->state = -1;
        return 1;
    }

    if (HazardGoalDistance(self, list) < list->limit) {
        owner->send(0x3147a953, self);
        list->goalKind = 0;
        return 1;
    }

    if (OwnerValue((Owner*)self, current) > 10000.0f) {
        self->unk268 = 4;
        list->state = -1;
        return 1;
    }

    if (fn_80162940(self->pad894, 0x1000) != 0) {
        owner->send(0xe929adb6, self);
    } else {
        if (fn_80162940(self->pad894, 2) != 0 && fn_80162940(self->pad894, 8) != 0 &&
            self->reach5B8 > (f32)rand() / 32767.0f) {
            fn_80162610(self, self->pad894, 2);
        } else if (fn_80162940(self->pad894, 1) != 0 &&
                   fn_80162940(self->pad894, 4) != 0) {
            fn_80162610(self, self->pad894, 1);
        }
    }

    if (HazardGoalVisible(self, list)) {
        if (list->goalKind == 2) {
            int open;

            if (QueryNameSent(list->target, 0x33032FA9, &open)) {
                if (open != 0) {
                    owner->send(0x6d5846fd, self);
                } else {
                    owner->send(0x30a0d567, self);
                }
            }
        } else {
            owner->send(0x6d5846fd, self);
        }
    }

    if (fn_800BAF40(self) == -1) {
        HazardGoalMoveTo(self, list);
        if (fn_800BAF40(self) == -1) {
            owner->send(0xacbec0a8, self);
        }
    }
    return 0;
}

// The tracked actor's message port plus the target list it keeps alive.
struct HazardAutoTargetOwner {
    void (*send)(u32 msg, void* self);  // 0x00
    u8 pad04[0xDC];
    HazardTargetList* list;  // 0xE0
};

extern "C" void fn_800B2418(f32, void*, s32);
extern "C" s32 fn_800B22F8(void*, s32);
extern "C" void fn_800B2454(void*, s32);

// Refreshes the list of targets the hazard tracks: adopts the target the
// controller points at, asks it for its type hash and drops entries that no
// longer answer the 0x400 query. Returns 1 while a target is being tracked.
s32 HazardTrackListRefresh(HazardTrackActor* self, HazardAutoTargetOwner* owner) {
    if (self == 0) {
        return 0;
    }

    s32 slot;
    HazardTargetList* list;
    HazardTargetActor* target;

    list = owner->list;
    slot = fn_800B26B8(self);
    fn_800B261C(self, slot, &target);
    if (slot < 4 && (list->flags & 4) == 0 && fn_800B1EF4(self, slot) == 0) {
        if (target != 0 && HazardCheckTarget((Owner*)self, target->handle) != 0) {
            int found;
            QueryNameOut(&found, target->handle, 0x6C47D293);

            fn_800B1F20(self, slot);
            if ((fn_800B1ED4(self, slot) & 0x80) == 0 &&
                (found == -1 || (s32)((u32)found >> 24) != 1)) {
                fn_800B1AB8(-1.0f, self, slot, 1);
            }
            if (fn_800B1ED4(self, slot) & 0x80) {
                owner->send(0x7a16c04f, self);
            } else {
                s32 team = PlayerTeam(HandleToPlayer(OwnerId((Owner*)self)));
                s32 other = PlayerTeam(HandleToPlayer(target->handle));

                if (other != team) {
                    list->state = target->handle;
                    list->handle = target->handle;
                    if (slot == 1) {
                        owner->send(0x64f367a2, self);
                    } else if (slot == 2) {
                        owner->send(0x5a19e256, self);
                    }
                    return 1;
                }
                if (slot == 1) {
                    owner->send(0xbedce15e, self);
                } else if (slot == 2) {
                    owner->send(0xcd30830a, self);
                }
            }
        } else if (slot == 3) {
            owner->send(0x3529a482, self);
            fn_800B1F20(self, slot);
        }
    }

    if (list->goalKind == 0) {
        return 1;
    }
    if (list->count > 0) {
        return 1;
    }

    if (HazardGoalDistance(self, list) < list->limit) {
        owner->send(0x3147a953, self);
        list->goalKind = 0;
        RangeResetPending(self->pad270);
        return 1;
    }

    if (HazardGoalVisible(self, list)) {
        if (list->goalKind == 2) {
            int open;

            if (QueryNameSent(list->target, 0x33032FA9, &open)) {
                if (open != 0) {
                    owner->send(0x6d5846fd, self);
                } else {
                    owner->send(0x30a0d567, self);
                }
            }
        } else {
            owner->send(0x6d5846fd, self);
        }
    }

    if (fn_800BAF40(self) == -1) {
        HazardGoalMoveTo(self, list);
        if (fn_800BAF40(self) == -1) {
            owner->send(0xacbec0a8, self);
        }
    }
    return 0;
}

// Controller-slot hook of the tracked actor: when the first slot becomes
// active it starts the actor's move and remembers where it is heading.
s32 HazardTrackSlotStart(HazardTrackActor* self, HazardAutoTargetOwner* owner) {
    if (self == 0) {
        return 0;
    }

    s32 slot;
    HazardTargetList* list;
    HazardTargetActor* target;

    list = owner->list;
    slot = fn_800B26B8(self);
    fn_800B261C(self, slot, &target);
    if (slot == 1) {
        if (fn_800B1EF4(self, slot) == 0) {
            fn_800B1F20(self, slot);
            fn_800B2418(15000.0f, self, slot);
            self->unk268 = fn_800B22F8(self, slot);
            return 1;
        }
        fn_800B2454(self, slot);
    }
    if (list->goalKind != 0) {
        return 1;
    }
    return 0;
}

// Resets the hazard's tracking helper and installs its per-frame callback.
s32 HazardTrackReset(HazardTrackActor* self) {
    RangeResetPending(self->pad270);
    fn_800B6CAC(self, (HazardCallback)HazardTargetAimDir);
    return 1;
}

int ConditionUpdateBit(void* cond, int bit, int set);

// Restarts the hazard's target tracking: resets the list entry and its timer,
// re-enables the tracking helper and resolves the current target's object.
s32 HazardTrackRestart(HazardTrackActor* self, HazardTrackOwner* owner) {
    HazardTargetList* list;

    if (self == 0) {
        return 0;
    }
    list = owner->list;
    list->unk00 = 4;
    list->handle = -1;
    list->timer = 3000.0f;
    ConditionUpdateBit(self->pad270, 3, 1);
    ConditionUpdateBit(self->pad270, 4, 1);
    self->unk288 = 0;
    RangeResetPending(self->pad270);

    HazardTargetProbe probe;

    if (SendMsg(list->items[0], 0x400, &probe) != 0) {
        FollowSetTargetObj(self->pad270, probe.object);
    }
    return 1;
}

extern "C" void fn_800B6D04(void*, void (*)(void*, void*));

// Restarts the hazard's target tracking in mode 3: resets the list entry and
// timer, re-enables the tracking helper and installs the per-frame callback.
s32 HazardTargetStartMode(HazardTrackActor* self, HazardTrackOwner* owner) {
    if (self == 0) {
        return 0;
    }

    HazardTargetList* list = owner->list;
    list->unk00 = 3;
    list->handle = -1;
    list->timer = 5000.0f;
    ConditionUpdateBit(self->pad270, 3, 1);
    ConditionUpdateBit(self->pad270, 4, 1);
    self->unk288 = 3;
    RangeResetPending(self->pad270);

    HazardTargetProbe probe;

    if (SendMsg(list->items[0], 0x400, &probe) != 0) {
        FollowSetTargetObj(self->pad270, probe.object);
        fn_800B6D04(self, (HazardCallback)HazardTargetAimDir);
    }
    return 1;
}

// Restarts the hazard's target tracking in mode 2: resets the list entry,
// re-enables the tracking helper and queries the current target's object.
s32 HazardTargetStartQuery(HazardTrackActor* self, HazardTrackOwner* owner) {
    if (self == 0) {
        return 0;
    }

    HazardTargetList* list = owner->list;
    list->unk00 = 2;
    list->handle = -1;
    ConditionUpdateBit(self->pad270, 3, 1);
    ConditionUpdateBit(self->pad270, 4, 1);
    self->unk288 = 3;

    HazardTargetProbe probe;

    memset(&probe, 0, 0x20);
    if (SendMsg(list->state, 0x400, &probe) != 0) {
        FollowSetTargetObj(self->pad270, probe.object);
    }
    return 1;
}

void FollowSetTargetVec(void* range, Vec3* vec);

// Restarts the hazard's target tracking in mode 1: resets the target list,
// re-enables the tracking helper and resolves the current target's object.
s32 HazardTargetStartTrack(HazardTrackActor* self, HazardAutoTargetOwner* owner) {
    HazardTargetList* list;

    if (self == 0) {
        return 0;
    }
    list = owner->list;
    list->unk00 = 1;
    list->handle = -1;
    ConditionUpdateBit(self->pad270, 3, 1);
    ConditionUpdateBit(self->pad270, 4, 0);
    self->unk288 = 3;
    switch (list->goalKind) {
    case 2: {
        Msg400 q;

        memset(&q, 0, sizeof(q));
        if (SendMsg(list->target, 0x400, &q) != 0) {
            FollowSetTargetObj(self->pad270, q.actor);
        }
        break;
    }
    case 1:
        FollowSetTargetVec(self->pad270, &list->pos);
        break;
    case 0:
    default:
        break;
    }
    return 1;
}

// Puts the hazard's target tracking on hold: clears the target list entry and
// re-enables the tracking helper in its default state.
s32 HazardTargetStopTrack(HazardTrackActor* self, HazardAutoTargetOwner* owner) {
    if (self == 0) {
        return 0;
    }
    owner->list->unk00 = 0;
    ConditionUpdateBit(self->pad270, 3, 1);
    ConditionUpdateBit(self->pad270, 4, 0);
    self->unk288 = 3;
    return 1;
}

// Payload of the "release tracked entry" message (0xC14).
struct HazardTrackDetachMsg {
    void* unk00;  // 0x00, not filled in by the sender
    s32 item;     // 0x04, entry index
    s32 owner;    // 0x08, owner handle
    u32 hash;     // 0x0C
};

// Handler of the release message (0xC14): passes the release on to the tracked
// object and drops the entry from the owner's list.
s32 HazardTrackReleaseMsg(s32 msg, void* p) {
    HazardMsgData* data = (HazardMsgData*)p;
    HazardTargetList* list;
    s32 item;
    HazardTrackActor* actor = (HazardTrackActor*)data->owner;

    switch (msg) {
    case 0xc14: {
        list = actor->owner->list;
        switch (data->value) {
        case 0x1ff464: {
            item = data->unk08;
            s32 ownerId = OwnerId((Owner*)actor);
            s32 handle = OwnerId((Owner*)actor);

            if (handle != -1) {
                HazardTrackDetachMsg out;

                out.owner = ownerId;
                out.hash = 0x8140bb1f;
                out.item = item;
                SendMsg(handle, 0xc14, &out);
            }
            if (data->unk08 == list->state) {
                list->state = -1;
            } else if (data->unk08 == list->handle) {
                list->handle = -1;
            }
            return 1;
        }
        }
        return 0;
    }
    }
    return 0;
}

// Handler of the track-state messages: reads (set != 0) or writes the fields of
// the owner's target list that the message names.
s32 HazardTrackStateMsg(void* self, s32 msg, void* data, s32 set) {
    HazardTargetList* list = ((HazardTrackOwner*)self)->list;

    if (set == 0) {
        switch (msg) {
        case 0x315c41d: {
            Msg400 q;

            list->target = *(s32*)data;
            list->goalKind = 2;
            SendMsg(list->target, 0x400, &q);
            break;
        }
        case 0x329c15b:
            list->pos.x = ((f32*)data)[0];
            list->pos.y = ((f32*)data)[1];
            list->pos.z = ((f32*)data)[2];
            list->goalKind = 1;
            break;
        case 0x33fa508:
            list->limit = *(f32*)data;
            break;
        case 0xfba23962:
            list->state = *(s32*)data;
            break;
        case 0x4d4915e6:
            list->handle = *(s32*)data;
            break;
        case 0x7b88da40:
            if (*(s32*)data == 1) {
                list->flags |= 4;
            } else {
                list->flags &= ~4;
            }
            break;
        case 0x4a6c281e:
            if ((s32)data == 1) {
                list->flags |= 1;
            } else {
                list->flags &= ~1;
            }
            // Falls into the next case, as compiled.
        case 0x99a725c:
            if ((s32)data == 1) {
                list->flags |= 2;
            } else {
                list->flags &= ~2;
            }
        default:
            return 0;
        }
    } else {
        switch (msg) {
        case 0x315c41d:
            *(s32*)data = list->target;
            break;
        case 0x329c15b:
            ((f32*)data)[0] = list->pos.x;
            ((f32*)data)[1] = list->pos.y;
            ((f32*)data)[2] = list->pos.z;
            break;
        case 0x33fa508:
            *(f32*)data = list->limit;
            break;
        case 0xfba23962:
            *(s32*)data = list->state;
            break;
        case 0x4d4915e6:
            *(s32*)data = list->handle;
            break;
        default:
            return 0;
        }
    }
    return 1;
}

// One entry of the per-state callback table at lbl_8039F528 (5 states).
typedef void (*HazardStateEnter)(void*, void*);
typedef s32 (*HazardStateFn)(void*, void*);
struct HazardStateFns {
    void (*enter)(void*, void*);  // 0x00, run when the state is entered
    s32 (*leave)(void*, void*);   // 0x04, 0 = the transition is refused
    s32 (*update)(void*, void*);  // 0x08, 0 = nothing to do this frame
};

// Tracking list of the state callbacks: the leading word is the index of the
// current state, 0x18/0x1C hold a requested transition.
struct HazardTrackStateList {
    s32 index;    // 0x00, index into lbl_8039F528
    s32 goalKind; // 0x04
    f32 speed;    // 0x08
    s32 target;   // 0x0C, -1 while there is no target
    u8 pad10[0x08];
    s32 state;    // 0x18
    s32 queued;   // 0x1C
    s32 count;    // 0x20
    f32 timer;    // 0x24
    s32 unk28;    // 0x28
    s32 unk2C;    // 0x2C
    s32 unk30;    // 0x30
    s32 unk34;    // 0x34
    s32 unk38;    // 0x38
};

// Actor the state callbacks run on: it embeds its zone list and keeps its
// tracking list at 0xE0.
struct HazardTrackStateActor {
    u8 pad00[0xBC];
    s32 unkBC;                   // 0xBC, -1 while the actor is not attached
    u8 padC0[0x18];
    s32 (*update)(void*, void*);  // 0xD8, per-frame callback
    u8 padDC[0x4];
    HazardTrackStateList* list;  // 0xE0
    u8 padE4[0x104];
    u8 zoneList;  // 0x1E8, first byte of the embedded ZoneList
};

s32 HazardTargetStopTrack(HazardTrackActor*, HazardAutoTargetOwner*);
s32 HazardTargetStartTrack(HazardTrackActor*, HazardAutoTargetOwner*);

// 0x8039F528: the five tracking states.
HazardStateFns lbl_8039F528[5] = {
    { (HazardStateEnter)HazardTargetStopTrack, (HazardStateFn)HazardTrackReset, (HazardStateFn)HazardTrackSlotStart },
    { (HazardStateEnter)HazardTargetStartTrack, (HazardStateFn)HazardTrackReset, (HazardStateFn)HazardTrackListRefresh },
    { (HazardStateEnter)HazardTargetStartQuery, (HazardStateFn)HazardTrackReset, (HazardStateFn)HazardTrackListUpdateAlt },
    { (HazardStateEnter)HazardTargetStartMode, (HazardStateFn)HazardTrackReset, (HazardStateFn)HazardTrackListUpdateMain },
    { (HazardStateEnter)HazardTrackRestart, (HazardStateFn)HazardTrackReset, (HazardStateFn)HazardTrackListUpdate },
};

// The zone walk takes the walker as an int (see the retail mangled name).
typedef s32 (*ZoneWalkFn)(u32, u32, f32, s32);
void ZoneWalkNodes(ZoneList*, ZoneWalkFn, s32);
s32 HazardTrackTarget(u32 type, u32 node, f32 distSq, s32 arg);

// State the list asks for: idle until it has a target, then a transition
// through the queued state, then the distance/time based decisions. Several
// callbacks carry a copy of this, so the owner null check is repeated.
static inline s32 HazardTrackStatePick(void* owner, HazardTrackStateActor* self) {
    if (owner == 0) {
        return 0;
    }

    HazardTrackStateList* list = self->list;
    if (list->goalKind != 0) {
        if (list->state != -1 || list->queued != -1) {
            if (list->queued != -1) {
                list->state = list->queued;
            }
            return 2;
        }
        if (list->count > 0) {
            if (list->timer < 0.0f) {
                return 4;
            }
            return 3;
        }
        return 1;
    }
    return 0;
}

// Runs the state callback of the frame, then moves the list to the state it
// asks for. Returns 0 when the actor is not attached to a zone.
s32 HazardTrackStateUpdate(void* owner, void* p) {
    if (owner == 0) {
        return 0;
    }
    HazardTrackStateActor* self = (HazardTrackStateActor*)p;

    HazardTrackStateList* list = self->list;
    if (self->unkBC == -1) {
        return 0;
    }

    ZoneWalkNodes((ZoneList*)&self->zoneList, HazardTrackTarget, (s32)owner);

    if (lbl_8039F528[list->index].update(owner, self) != 0) {
        s32 next = HazardTrackStatePick(owner, self);
        if (next != list->index || next == 2) {
            if (lbl_8039F528[list->index].leave(owner, self) != 0) {
                lbl_8039F528[next].enter(owner, self);
            }
        }
    }
    return 1;
}

// Drops the tracking list and unhooks the per-actor update callback.
void HazardTrackStateShutdown(void* owner, HazardTrackStateActor* self) {
    if (owner != 0) {
        VFree(self->list);
        fn_800B6CAC(owner, (HazardCallback)HazardTargetAimDir);
    }
}

extern "C" void fn_800BBCA8(void*);

// Installs the tracking state callbacks on a hazard track actor: allocates the
// state list, fills in its defaults and runs the entry callback of state 0.
void HazardTrackStateInit(void* owner, void* p) {
    if (owner == 0) {
        return;
    }
    HazardTrackStateActor* self = (HazardTrackStateActor*)p;

    HazardTrackStateList* list = (HazardTrackStateList*)VAlloc(0x3c);
    if (list == 0) {
        self->list = 0;
        return;
    }

    self->update = HazardTrackStateUpdate;
    self->list = list;
    float speed = 1000.0f;
    list->index = 0;
    list->target = -1;
    list->goalKind = 0;
    list->speed = speed;
    list->state = -1;
    list->queued = -1;
    list->timer = 5000.0f;
    list->count = 0;
    list->unk28 = 0;
    list->unk2C = -1;
    list->unk30 = -1;
    list->unk34 = -1;
    list->unk38 = -1;

    fn_800BBCA8(owner);
    RangeResetPending(((HazardTrackActor*)owner)->pad270);
    lbl_8039F528[list->index].enter(owner, self);
}
