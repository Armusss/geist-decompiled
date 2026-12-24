// u_800A6F18.cpp: range synchronisation helpers and related game code (0x800A6F18-0x800B1834).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <math.h>
#include <stddef.h>
#include <string.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"
#include "game/bufarray.h"

// From a shared header: names of the ghost actions (the table itself is unreferenced in the DOL; its strings open
// this file's string pool at 0x803445D8).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Range synchronisation helpers, defined later in this file.
void RangeSyncWords(void* start, void* end);    // fn_800A6FC8
void RangeTouchWords(void* start, void* end);   // fn_800A6FE8

// Engine hooks implemented in another unit (still fn_ placeholders).
extern "C" float lbl_804D6C34;
extern "C" float lbl_804D6C6C;

// Sync a whole range through the engine hook, then close it out word by word.
void MemFlushRange(void* self, void* addr, unsigned long size)
{
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)addr, size);
    RangeSyncWords(addr, (char*)addr + (size & ~3));
}

// Touch the range word by word, then report the whole span to the hook.
void MemStoreRange(void* self, void* addr, unsigned long size)
{
    char* start = (char*)addr;

    RangeTouchWords(start, start + (size & ~3));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)addr, size);
}

// Granularity, in bytes, of the ranges walked by the sync helpers below.
int RangeSyncUnit(void)
{
    return 4;
}

// Walk the word-aligned span [start, end) one word at a time, spending one
// sync slot per word.  An empty or inverted span costs nothing.
void RangeSyncWords(void* start, void* end)
{
    unsigned long* p = (unsigned long*)start;

    for (; p < (unsigned long*)end; p++) {
    }
}

// Walk the word-aligned span [start, end) one word at a time, spending one
// touch slot per word.  An empty or inverted span costs nothing.
void RangeTouchWords(void* start, void* end)
{
    unsigned long* p = (unsigned long*)start;

    for (; p < (unsigned long*)end; p++) {
    }
}

// A range is idle when there is nothing to touch: no object, or the pending
// count word at offset 0x20 has drained to zero.
int RangeIsIdle(void* range)
{
    if (range != 0) {
        return *(unsigned long*)((char*)range + 0x20) == 0;
    }
    return 1;
}

// True when the follow block's lock flag (bit 21 of the word at +0x24) is set.
static inline int FollowIsLocked(void* range)
{
    if (range == 0) {
        return 0;
    }
    if ((*(unsigned long*)((char*)range + 0x24) & 0x200000) != 0) {
        return 1;
    }
    return 0;
}

// Release the pending count word of a range, unless the range carries the
// busy flag at 0x24.  A null range is ignored.
void RangeResetPending(void* range)
{
    int busy;

    if (range == 0) {
        return;
    }
    busy = FollowIsLocked(range);
    if (busy) {
        return;
    }
    *(unsigned long*)((char*)range + 0x20) = 0;
}

void Vec3Set(Vec3* v, float x, float y, float z);

// Reset the vector/colour fields of a range object to the shared default
// constant.  Returns false for a null object.
int RangeResetFields(void* range)
{
    float value;

    if (range == 0) {
        return 0;
    }
    value = 0.0f;
    *(float*)((char*)range + 0x270) = value;
    *(float*)((char*)range + 0x274) = value;
    *(float*)((char*)range + 0x278) = value;
    Vec3Set((Vec3*)((char*)range + 0x27C), value, value, value);
    value = 0.0f;
    *(float*)((char*)range + 0x2AC) = value;
    *(float*)((char*)range + 0x2A8) = value;
    *(float*)((char*)range + 0x28C) = value;
    return 1;
}

// Follow-target block reached through the owner pointer at +0x270.  The mode
// word at +0x20 says what the target union at +0x44 holds: nothing, a fixed
// offset vector, or another object.
union FollowTarget {
    Vec3  vec;
    void* obj;
};

struct FollowState {
    Vec3          offset;   // 0x00
    Vec3          rot;      // 0x0c
    int           index;    // 0x18
    float         scale;    // 0x1c
    int           mode;     // 0x20
    unsigned long flags;    // 0x24
    int           unk28;    // 0x28
    int           unk2C;    // 0x2c
    unsigned long flags30;  // 0x30
    int           unk34;    // 0x34
    float         unk38;    // 0x38
    float         unk3C;    // 0x3c
    float         angle;    // 0x40
    FollowTarget  target;   // 0x44
};

// A mode-2 target keeps integer coordinates at +0x24.
struct FollowTargetObj {
    char pad[0x24];
    int  pos[3];
};

struct Actor;

void ActorGetMatrix(Mtx34* mtx, const Actor* actor);
void MtxGetEuler(Vec3* out, const Mtx34* mtx);
void EulerNormalize(Vec3* out, Vec3* in);
void* AssetFind(unsigned long, unsigned long);

extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void fn_800BB8B8(void* obj, Vec3* out);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_8016D68C(void* dst, void* src);
extern "C" float fn_800E1020(void* p);
float ActorAngleToPos(void* self, Vec3* pos);

// Query buffer shared by the asset/actor message round trips below.
struct AssetActorMsg {
    int   unk00;     // 0x00
    void* asset;     // 0x04
    int   unk08;     // 0x08
    int   unk0C;     // 0x0c
    void* actor;     // 0x10
    int   pad14[8];  // 0x14
    int   pos[3];    // 0x34
};

// Advance the follow target one frame; false for a null owner.
int FollowOffsetUpdate(void* self)
{
    FollowState* st;
    Vec3 base;
    Vec3 pos;
    Vec3 ang;
    Vec3 euler;
    Vec3 delta;
    Vec3 tmp;
    Mtx34 mtx;
    AssetActorMsg msg;
    void* desc;
    int mode;

    if (self == 0) {
        return 0;
    }

    base = *(Vec3*)((char*)self + 0x84);
    st = (FollowState*)((char*)self + 0x270);

    fn_800BB8B8(self, &pos);
    st->offset.x = pos.x - base.x;
    st->offset.y = pos.y - base.y;
    st->offset.z = pos.z - base.z;

    mode = st->mode;
    if (mode != 0 && (st->flags & 0x200000) != 0) {
        unsigned long type = *(unsigned long*)*(void**)((char*)self + 0xc4);

        if (type == 0x8FA05C1A || type == 0x00013C05 || type == 0xE0AB9B4F ||
            type == 0x0000FFF5 || type == 0x04624485 || type == 0x04A86D09) {
            st->angle = 0.0f;
        } else {
            if (mode == 1) {
                ang = st->target.vec;
            } else if (mode == 2 && st->target.obj != 0) {
                FollowTargetObj* t = (FollowTargetObj*)st->target.obj;
                ang.x = (float)t->pos[0];
                ang.y = (float)t->pos[1];
                ang.z = (float)t->pos[2];
            }

            st->angle = ActorAngleToPos(self, &ang);

            msg.asset = AssetFind(0xf1754bf2, 0x8c73dfa9);
            SendMsg(*(int*)((char*)self + 0x38), 0x411, &msg);

            ActorGetMatrix(&mtx, (Actor*)msg.actor);
            MtxGetEuler(&euler, &mtx);
            euler.y -= *(float*)((char*)self + 0x254);
            EulerNormalize(&euler, &euler);

            while (st->angle < -180.0f) {
                st->angle += 360.0f;
            }
            while (st->angle >= 180.0f) {
                st->angle -= 360.0f;
            }

            float lo = euler.y - 60.0f;
            float hi = euler.y + 60.0f;
            if (st->angle < lo) {
                st->angle = lo;
            } else if (st->angle > hi) {
                st->angle = hi;
            }

            void* target = 0;
            if (mode == 2) {
                target = st->target.obj;
            }
            if (target != 0) {
                int ax;
                int ay;
                int az;

                msg.asset = AssetFind(0xf1754bf2, 0x21c5e0);
                SendMsg(*(int*)((char*)self + 0x38), 0x411, &msg);

                ax = msg.pos[0];
                ay = msg.pos[1];
                az = msg.pos[2];
                SendMsg(*(int*)((char*)target + 0x38), 0x411, &msg);

                delta.x = (float)(msg.pos[0] - ax);
                delta.y = (float)(msg.pos[1] - ay);
                delta.z = (float)(msg.pos[2] - az);
                fn_8016D440(&euler, &delta);
                st->rot.x = euler.x;
            }
        }
    } else {
        st->angle = 0.0f;
    }

    if ((st->flags & 0x10) != 0) {
        if ((st->flags & 0x200000) == 0 ||
            fabs(st->angle - *(float*)((char*)self + 0x258)) < 20.0f) {
            switch (mode) {
            case 1:
                pos = st->target.vec;
                break;
            case 2:
                if (st->target.obj != NULL) {
                    FollowTargetObj* t = (FollowTargetObj*)st->target.obj;
                    pos.x = (float)t->pos[0];
                    pos.y = (float)t->pos[1];
                    pos.z = (float)t->pos[2];
                }
                break;
            }
        }
    } else if (fn_800E1020((char*)self + 0x240) < 1.1920929e-07f) {
        pos = base;
    }

    pos.x -= base.x;
    pos.y -= base.y;
    pos.z -= base.z;

    if (fabs(pos.z) > 1.1920929e-07f || fabs(pos.x) > 1.1920929e-07f ||
        fabs(pos.y) > 1.1920929e-07f) {
        fn_8016D440(&tmp, &pos);
        Vec3Set(&st->rot, tmp.z - *(float*)((char*)self + 0x254),
                          tmp.x - *(float*)((char*)self + 0x24c), 0.0f);
        if ((st->flags30 & 0x02000000) != 0) {
            st->rot.z += 180.0f;
        }
        EulerNormalize(&st->rot, &st->rot);
    } else {
        Vec3Set(&st->rot, 0.0f, -*(float*)((char*)self + 0x24c), 0.0f);
    }

    if ((st->flags & 0x10) == 0 && (st->flags & 0x200000) == 0) {
        st->rot.x = -*(float*)((char*)self + 0x24c);
    }

    desc = *(void**)((char*)self + 0xc4);
    st->unk3C = *(float*)((char*)desc + st->index * 4 + 0xf4);
    st->unk38 = *(float*)((char*)desc + 0xf0);
    st->scale = *(float*)((char*)desc + st->index * 4 + 0xe4);

    if (*(int*)((char*)desc + 0xc) == 0x00012EC1) {
        if (st->flags & 0x10) {
            st->scale *= 0.6666f;
        }
    }

    return 1;
}

// Reset the follow-target block: clear the target, copy the owner's integer
// position into the offset and keep the old offset as the fallback vector.
void FollowOffsetReset(void* self)
{
    FollowState* st;

    if (self == NULL) {
        return;
    }

    st = (FollowState*)((char*)self + 0x270);
    st->flags = 0;
    st->unk28 = 0;
    st->unk2C = 0;
    st->flags30 = 0;
    st->unk34 = 0;
    st->index = 0;
    st->unk38 = 0.0f;
    st->unk3C = 0.0f;
    st->target.obj = NULL;
    st->mode = 0;

    fn_8016D68C(&st->rot, (char*)self + 0x24c);

    st->target.vec = st->offset;
    st->offset.x = (float)*(int*)((char*)self + 0x24);
    st->offset.y = (float)*(int*)((char*)self + 0x28);
    st->offset.z = (float)*(int*)((char*)self + 0x2c);
}

// Point the follow target at another object (mode 2).  A null block, or one
// that carries the busy flag at +0x24, is left untouched.
void FollowSetTargetObj(void* range, void* obj)
{
    FollowState* st;
    int busy;

    if (range == 0) {
        return;
    }
    busy = FollowIsLocked(range);
    if (busy) {
        return;
    }
    st = (FollowState*)range;
    st->mode = 2;
    st->target.obj = obj;
}

// Point the follow target at a fixed offset vector (mode 1).  A null block, a
// null vector, or a block carrying the busy flag at +0x24 is left untouched.
void FollowSetTargetVec(void* range, Vec3* vec)
{
    FollowState* st;
    int busy;

    if (range == 0 || vec == 0) {
        return;
    }
    busy = FollowIsLocked(range);
    if (busy) {
        return;
    }
    st = (FollowState*)range;
    st->mode = 1;
    st->target.vec = *vec;
}

// Retail calls FollowGetTargetPos from fn_800AEEDC (not inlined).
#pragma auto_inline off
// Fetch the follow target position into `out`: the fixed offset vector for
// mode 1, or the integer position of the follow object for mode 2.  Returns 0
// when the block is null, its mode is unknown, or it has no target.
int FollowGetTargetPos(void* range, Vec3* out)
{
    FollowState* st;
    FollowTargetObj* obj;

    st = (FollowState*)range;
    if (range == 0 || st->mode == 0) {
        return 0;
    }
    if (st->mode == 1) {
        *out = st->target.vec;
        return 1;
    }
    if (st->mode == 2) {
        obj = (FollowTargetObj*)st->target.obj;
        if (obj != 0) {
            out->x = (float)obj->pos[0];
            out->y = (float)obj->pos[1];
            out->z = (float)obj->pos[2];
            return 1;
        }
    }
    return 0;
}
#pragma auto_inline on

// The object a mode-2 follow target points at; null for any other case.
void* FollowGetTargetObj(void* range)
{
    FollowState* st;

    if (range == 0 || ((FollowState*)range)->mode != 2) {
        return 0;
    }
    st = (FollowState*)range;
    return st->target.obj;
}

// Bit-clear helper from another unit: clears bit `bit` of the word at `p`.
void BitClear(unsigned long* p, int bit);

// Owner stored at +0x20 of a condition, or null for a null condition.
int ConditionGetOwner(void* cond)
{
    if (cond == 0) {
        return 0;
    }
    return *(int*)((char*)cond + 0x20);
}

// Retail calls ConditionSetBit at every site in this unit (31 `bl`s, none inlined).
#pragma auto_inline off
// Set or clear bit `bit` in the condition's flag block at +0x2c.
// Returns 0 for a null condition, 1 otherwise.
int ConditionSetBit(void* cond, int bit, int set)
{
    if (cond == 0) {
        return 0;
    }
    if (set == 0) {
        BitClear((unsigned long*)((char*)cond + 0x2c), bit);
        return 1;
    }
    ((unsigned long*)((char*)cond + 0x2c))[bit / 32] |= 1 << (bit & 0x1f);
    return 1;
}
#pragma auto_inline on

// Retail calls HasCondition at every site in this unit (more than 30 `bl`s, none inlined).
#pragma auto_inline off
// Test bit `bit` of the condition's flag block at +0x2c.  Returns 0 for a
// null condition, otherwise 1 when the bit is set.
int HasCondition(void* cond, int bit)
{
    unsigned long mask;

    if (cond == 0) {
        return 0;
    }
    mask = 1 << (bit & 0x1f) & ((unsigned long*)((char*)cond + 0x2c))[bit / 32];
    return (-mask | mask) >> 31;
}
#pragma auto_inline on

// Retail calls ConditionUpdateBit at every site in this unit (36 `bl`s, none inlined).
#pragma auto_inline off
// Clear or set bit `bit` in the condition's flag block at +0x24.
// Returns 0 for a null condition, 1 otherwise.
int ConditionUpdateBit(void* cond, int bit, int set)
{
    if (cond == 0) {
        return 0;
    }
    if (set == 0) {
        BitClear((unsigned long*)((char*)cond + 0x24), bit);
        return 1;
    }
    ((unsigned long*)((char*)cond + 0x24))[bit / 32] |= 1 << (bit & 0x1f);
    return 1;
}
#pragma auto_inline on

// Retail always calls MemFlagIsSet (more than 30 `bl`s, none inlined).
#pragma auto_inline off
// Test one bit of a 32-bit flag array: returns 1 when bit `index` is set,
// 0 when it is clear or the array is missing.
int MemFlagIsSet(void* bits, int index)
{
    unsigned int set;

    if (bits == 0) {
        return 0;
    }
    set = (unsigned int)(1 << (index & 31)) & ((unsigned int*)((char*)bits + 0x24))[index / 32];
    return (-set | set) >> 31;
}
#pragma auto_inline on

// Copy a three-float vector; returns the destination, or null when either
// pointer is missing.
float* MemCopyVec3(float* dst, float* src)
{
    if (dst == 0 || src == 0) {
        return 0;
    }
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    return dst;
}

// Model helpers from other units: bone lookup by index, animation stepping
// and the per-bone matrix base of the current animation.
int ModelFindBone(int model, int bone);
int ModelAnimate(int model, char* name, int mode);
extern "C" void* fn_8003A3F0(int model, int anim, int frame);

// Write the matrix of the bone named at +0xd8 of the owner's model into
// `mtx`; when the bone is missing, fall back to the actor's own matrix.
int FollowBoneMatrix(void* self, Mtx34* mtx, int flag)
{
    int bone;

    if (mtx == 0) {
        return 0;
    }
    if (flag != 0) {
        bone = ModelFindBone(*(int*)((char*)self + 0xcc), *(int*)((char*)self + 0xd8));
    } else {
        bone = ModelFindBone(*(int*)((char*)self + 0xcc), *(int*)((char*)self + 0xd8));
    }
    if (bone != -1) {
        void* base = fn_8003A3F0(*(int*)((char*)self + 0xcc), *(int*)((char*)self + 0xf0),
                                 ModelAnimate(*(int*)((char*)self + 0xcc), 0, 0));
        ActorGetMatrix(mtx, (Actor*)((char*)base + bone * 0x30));
    } else {
        ActorGetMatrix(mtx, (Actor*)self);
    }
    return 1;
}

// Parameters of the zone walk below, laid out as the callback expects them:
// the owner, the two reference points, the distance limit at +0x900 and the
// running best hit.
struct ZoneQuery {
    void* self;     // 0x00
    Vec3  a;        // 0x04
    Vec3  b;        // 0x10
    float limit;    // 0x1c
    int   arg;      // 0x20
    float best;     // 0x24
    int   flag;     // 0x28
    float value;    // 0x2c
};

struct ZoneList;

typedef int (*ZoneWalkFn)(void* self, void* node, void* ctx);

void ZoneWalkNodes(ZoneList* list, ZoneWalkFn fn, void* ctx);

// Per-zone visitor used by the walk above (defined below).
int ZoneFindNearestVisit(void* self, void* node, void* ctx);

int ActorIsActive(Actor* actor);
extern "C" int fn_802A1D04(void);
extern "C" void fn_800A0168(Mtx34* mtx, Mtx34* src);
extern "C" void fn_800A0030(Vec3* out, Mtx34* mtx, Vec3* in);
extern "C" void fn_800E1098(Vec3* out, Vec3* v, float scale);

// Unit forward/right basis vectors, three floats each.
extern Vec3 lbl_803445A0;
extern Vec3 lbl_803445AC;

// Walk the zone list under `self` looking for the nearest zone hit.  On a hit
// the distance/flag/value triple is copied to the out-parameters and 1 is
// returned; otherwise the defaults are written and 0 is returned.
int ZoneFindNearestHit(void* self, Vec3* a, Vec3* b, float* outBest,
                       int* outFlag, float* outValue, int arg)
{
    ZoneQuery q;

    q.self = self;
    q.limit = *(float*)((char*)self + 0x900);
    q.a = *a;
    q.b = *b;
    q.best = 1.1f;
    q.flag = 0;
    q.value = 0.0f;
    q.arg = arg;
    ZoneWalkNodes((ZoneList*)((char*)self + 0x658), ZoneFindNearestVisit, &q);

    if (q.best < 1.0f) {
        if (outBest != 0) {
            *outBest = q.best;
        }
        if (outFlag != 0) {
            *outFlag = q.flag;
        }
        if (outValue != 0) {
            *outValue = q.value;
        }
        return 1;
    }
    if (outBest != 0) {
        *outBest = 1.1f;
    }
    if (outFlag != 0) {
        *outFlag = 0;
    }
    if (outValue != 0) {
        *outValue = 0.0f;
    }
    return 0;
}

// Message 0x400 payload exchanged with an object's handler: the handler
// reports whether it takes part (word at +0x0c) and which collision layers
// the object belongs to (mask at +0x18).
struct Msg400Info {
    unsigned char pad_00[0x0c];
    int           present;   // 0x0c
    unsigned char pad_10[0x08];
    unsigned int  mask;      // 0x18
    unsigned char pad_1c[0x04];
};

// Visit one zone of the walk: ask both the query owner and the candidate for
// their message 0x400 payload, then test the segment between the query's two
// points against the candidate's reach.  The first hit inside the reach
// updates the running best triple (distance, object, radius).  Returns the
// walker's stop flag: 1 means the walk is over.
int ZoneFindNearestVisit(void* self, void* node, void* ctx)
{
    ZoneQuery* q;
    unsigned char* object;
    Msg400Info queryInfo;
    Msg400Info nodeInfo;
    Vec3 pos;
    Vec3 delta;
    Vec3 segment;
    Vec3 point;
    Vec3 toEnd;
    float reach;
    float radius;
    float length;
    float along;
    float gap;
    float root;
    float dist;
    float t;
    unsigned int type;
    int count;

    (void)self;
    q = (ZoneQuery*)ctx;
    object = (unsigned char*)node;

    SendMsg(*(int*)((char*)q->self + 0x38), 0x400, &queryInfo);
    if (SendMsg(*(int*)((char*)object + 0x38), 0x400, &nodeInfo) == 0) {
        return 1;
    }
    if (nodeInfo.present == 0) {
        return 1;
    }
    if ((nodeInfo.mask & queryInfo.mask) == 0) {
        return 1;
    }
    if (ActorIsActive((Actor*)object) == 0) {
        return 1;
    }
    if (*(int*)((char*)object + 0x38) == q->arg) {
        return 1;
    }

    // The high byte of the object id selects how the position and reach are
    // stored.
    type = *(unsigned int*)((char*)object + 0x38) >> 24;
    if (type == 2) {
        pos.x = (float)*(unsigned int*)((char*)object + 0x24);
        pos.y = (float)*(unsigned int*)((char*)object + 0x28);
        pos.z = (float)*(unsigned int*)((char*)object + 0x2c);
        reach = *(float*)(*(int*)((char*)object + 0x738) + 0x6c);
    } else if (type < 2) {
        if (type != 1) {
            return 1;
        }
        if (*(int*)((char*)object + 0x88) == 0 ||
            *(int*)*(int*)((char*)object + 0x88) != 0x4956805b ||
            (*(unsigned int*)((char*)object + 0xac) & 0x20000000) != 0) {
            return 1;
        }
        pos.x = (float)*(unsigned int*)((char*)object + 0x24);
        pos.y = (float)*(unsigned int*)((char*)object + 0x28);
        pos.z = (float)*(unsigned int*)((char*)object + 0x2c);
        reach = 1200.0f;
    } else {
        if (type != 0x13) {
            return 1;
        }
        if (HasCondition((char*)object + 0x270, 0x0b) != 0 ||
            HasCondition((char*)object + 0x270, 0x01) != 0 ||
            HasCondition((char*)object + 0x270, 0x03) != 0) {
            return 1;
        }
        if (fn_802A1D04() == 3) {
            return 1;
        }
        pos.x = *(float*)((char*)object + 0x84);
        pos.y = *(float*)((char*)object + 0x88);
        pos.z = *(float*)((char*)object + 0x8c);
        reach = *(float*)((char*)object + 0x900);
    }

    count = (fabsf(pos.x) > 1.1920929e-07f) + (fabsf(pos.y) > 1.1920929e-07f) +
            (fabsf(pos.z) > 1.1920929e-07f);
    if (count == 0) {
        return 0;
    }
    if (!(reach > 0.0f)) {
        return 0;
    }

    delta.x = pos.x - q->a.x;
    delta.y = pos.y - q->a.y;
    delta.z = pos.z - q->a.z;
    segment.x = q->b.x - q->a.x;
    segment.y = q->b.y - q->a.y;
    segment.z = q->b.z - q->a.z;
    radius = (reach + q->limit) * (reach + q->limit);

    length = fn_800E1020(&segment);
    if (length < 1.1920929e-07f) {
        // Degenerate segment: only the start point can be hit.
        if (delta.y * delta.y + delta.x * delta.x + delta.z * delta.z <= radius) {
            q->best = 0.0f;
            q->flag = (int)node;
            q->value = reach;
        }
        return 1;
    }

    along = (segment.y * delta.y + segment.x * delta.x + segment.z * delta.z) / length;
    if (along > length) {
        // The closest approach is past the end of the segment.
        toEnd.x = pos.x - q->b.x;
        toEnd.y = pos.y - q->b.y;
        toEnd.z = pos.z - q->b.z;
        if (toEnd.y * toEnd.y + toEnd.x * toEnd.x + toEnd.z * toEnd.z > radius) {
            return 1;
        }
    }
    if (along < 0.0f) {
        if (delta.y * delta.y + delta.x * delta.x + delta.z * delta.z > radius) {
            return 1;
        }
    }

    fn_800E1098(&point, &segment, along);
    point.x += q->a.x;
    point.y += q->a.y;
    point.z += q->a.z;
    {
        float dx = point.x - pos.x;
        float dy = point.y - pos.y;
        float dz = point.z - pos.z;
        dist = dy * dy + dx * dx + dz * dz;
    }
    if (dist >= radius) {
        return 1;
    }

    // Back the entry point off the sphere surface along the segment.
    gap = radius - dist;
    root = 0.0f;
    if (gap > 0.0f) {
        root = sqrtf(gap);
    }
    t = (along - root) / length;
    if (t < q->best) {
        q->best = t;
        q->flag = (int)node;
        q->value = reach;
        return 1;
    }
    return 0;
}

// True when every component of a vector is inside the zero tolerance.
static inline int Vec3IsZero(const Vec3* v)
{
    return ((fabsf(v->x) > 1.1920929e-07f) + (fabsf(v->y) > 1.1920929e-07f) +
            (fabsf(v->z) > 1.1920929e-07f)) == 0;
}

// Scale a vector to unit length; a near-zero vector stays zero.  Returns the
// length that was removed (callers below ignore it).
static inline float Vec3Normalize(Vec3* out, const Vec3* v)
{
    float len;

    if (Vec3IsZero(v)) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return 0.0f;
    }
    len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    out->x = v->x / len;
    out->y = v->y / len;
    out->z = v->z / len;
    return len;
}

// Classify a direction against the actor's facing frame: 0 when it points
// forward, 3 when it points backward and 1/2 for the two sides.
int ZoneClassifyDirection(void* self, Vec3* dir)
{
    Vec3 forward;
    Vec3 right;
    Vec3 normal;
    Mtx34 mtx;
    float dot;

    forward = lbl_803445A0;
    right = lbl_803445AC;
    ActorGetMatrix(&mtx, (Actor*)self);
    fn_800A0168(&mtx, &mtx);
    fn_800A0030(&forward, &mtx, &forward);
    if (Vec3IsZero(dir)) {
        return 0;
    }
    Vec3Normalize(&normal, dir);
    dot = forward.y * normal.y + forward.x * normal.x + forward.z * normal.z;
    if (fabsf(dot) < 0.807f) {
        // Nearly perpendicular: fall back to the sideways axis.
        fn_800A0030(&right, &mtx, &right);
        if (right.y * normal.y + right.x * normal.x + right.z * normal.z >
            0.0f) {
            return 2;
        }
        return 1;
    }
    if (dot < 0.0f) {
        return 3;
    }
    return 0;
}

// Bone helpers from another unit: the running animation's frame, the pose of
// that frame and the routine that folds a pose into a bounding box, plus the
// update of the secondary attach matrix.
extern "C" void* fn_8003A1F0(int model, int anim, int frame);
extern "C" void fn_80039958(int model, Mtx34* mtx, void* pose, void* boxA,
                            void* boxB);
extern "C" void fn_801D52E0(void* obj, Mtx34* mtx);

// Refresh the bone bounding box of an actor: while the animation is running
// (+0xf0) the box is derived from the pose matrix of the current frame,
// otherwise it collapses to the default -32..32 box held twice in a row.
// The attach object at +0x5f4, when present, gets the actor matrix as well.
void ActorUpdateBoneBounds(void* self)
{
    Mtx34 poseMtx;
    Mtx34 attachMtx;

    if (!(*(float*)((char*)self + 0x13c) > 100.0f) &&
        *(int*)((char*)self + 0xec) != 10) {
        if (*(unsigned int*)((char*)self + 0xf0) != 0) {
            void* pose = fn_8003A1F0(*(int*)((char*)self + 0xcc),
                                     *(unsigned int*)((char*)self + 0xf0),
                                     ModelAnimate(*(int*)((char*)self + 0xcc), 0, 0));

            ActorGetMatrix(&poseMtx, (Actor*)self);
            fn_80039958(*(int*)((char*)self + 0xcc), &poseMtx, pose,
                        (char*)self + 0x90, (char*)self + 0xa8);
        } else {
            *(int*)((char*)self + 0x90) = -0x20;
            *(int*)((char*)self + 0x94) = -0x20;
            *(int*)((char*)self + 0x98) = -0x20;
            *(int*)((char*)self + 0x9c) = 0x20;
            *(int*)((char*)self + 0xa0) = 0x20;
            *(int*)((char*)self + 0xa4) = 0x20;
            *(int*)((char*)self + 0xa8) = -0x20;
            *(int*)((char*)self + 0xac) = -0x20;
            *(int*)((char*)self + 0xb0) = -0x20;
            *(int*)((char*)self + 0xb4) = 0x20;
            *(int*)((char*)self + 0xb8) = 0x20;
            *(int*)((char*)self + 0xbc) = 0x20;
        }
        if (*(void**)((char*)self + 0x5f4) != 0) {
            ActorGetMatrix(&attachMtx, (Actor*)self);
            fn_801D52E0(*(void**)((char*)self + 0x5f4), &attachMtx);
        }
    }
}

// Closest approach of two segments p1->p2 and p3->p4.  The parameter of the
// closest point on the second segment is written to `outT` (0..1) and the
// squared distance between the two closest points is returned.  Parallel or
// degenerate segments pin the parameter to zero.
float SegmentClosestSquaredDist(float* p1, float* p2, float* p3, float* p4,
                                float* outT)
{
    float dz = p2[2] - p1[2];
    float duz = p4[2] - p3[2];
    float dx = p2[0] - p1[0];
    float dux = p4[0] - p3[0];
    float dy = p2[1] - p1[1];
    float duy = p4[1] - p3[1];
    float az = dz - duz;
    float ax = dx - dux;
    float ay = dy - duy;
    float t;
    float y;
    float x;
    float z;

    if (((fabsf(ax) > 1.1920929e-07f) + (fabsf(ay) > 1.1920929e-07f) +
         (fabsf(az) > 1.1920929e-07f)) == 0) {
        *outT = 0.0f;
    } else {
        *outT = -((p1[1] - p3[1]) * ay + (p1[0] - p3[0]) * ax +
                  (p1[2] - p3[2]) * az);
        *outT = *outT / (ay * ay + ax * ax + az * az);
    }
    if (*outT > 1.0f) {
        *outT = 1.0f;
    } else if (*outT < 0.0f) {
        *outT = 0.0f;
    }

    t = *outT;
    y = (p3[1] + duy * t) - (p1[1] + dy * t);
    x = (p3[0] + dux * t) - (p1[0] + dx * t);
    z = (p3[2] + duz * t) - (p1[2] + dz * t);
    return z * z + x * x + y * y;
}

// Engine hooks used by the line-of-sight probes below.
extern "C" int fn_800BA7FC(int type);
extern "C" int fn_8001F928(void* self, void* from, int mask, void* callback, void* out);
extern "C" void fn_80009170(void* from, void* to, int a, int b, int c);
extern "C" void fn_800090BC(void* a, void* b, int x, int y, int z);
int ZoneProbeHitFilter(int self, float* out);
int SlotOwnerMatches(void** slot, void* owner);

// Probe the line between this owner and another actor.  A set "already
// handled" flag at +0x2f short-circuits to true.  The probe runs through the
// object's query callback (or the default one) and, when the engine has a
// collision world, through the hit-recording callback; the hit point is then
// re-probed along each axis with a small tolerance.  The condition bit at
// +0x1a is updated with the result.
int FollowLineCheck(void* self, void* target)
{
    AssetActorMsg msg;
    int from[3];
    int to[3];
    void* callback;
    int result;

    if (MemFlagIsSet((int*)((char*)self + 0x270), 0x2f) != 0) {
        return 1;
    }

    msg.asset = AssetFind(0xf1754bf2, 0x21c5e0);
    if (SendMsg(*(int*)((char*)self + 0x38), 0x411, &msg) != 0) {
        from[0] = msg.pos[0];
        from[1] = msg.pos[1];
        from[2] = msg.pos[2];
    } else {
        from[0] = *(int*)((char*)self + 0x24);
        from[1] = *(int*)((char*)self + 0x28);
        from[2] = *(int*)((char*)self + 0x2c);
    }

    msg.asset = AssetFind(0xf1754bf2, 0x922bf04e);
    if (SendMsg(*(int*)((char*)target + 0x38), 0x411, &msg) != 0) {
        to[0] = msg.pos[0];
        to[1] = msg.pos[1];
        to[2] = msg.pos[2];
    } else {
        to[0] = *(int*)((char*)target + 0x24);
        to[1] = *(int*)((char*)target + 0x28);
        to[2] = *(int*)((char*)target + 0x2c);
    }

    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }

    if (fn_800BA7FC(0x20) == 0) {
        result = fn_8001F928(self, from, 0x2000a200, callback, target);
    } else {
        Vec3 hit;
        Vec3 a;
        Vec3 b;

        fn_80009170(from, to, 0, 0, 0xff);
        result = fn_8001F928(self, from, 0x2000a200, (void*)ZoneProbeHitFilter, &hit);
        if (result != 0) {
            a.x = hit.x + 100.0f;
            a.y = hit.y;
            a.z = hit.z;
            b.x = hit.x - 100.0f;
            b.y = hit.y;
            b.z = hit.z;
            fn_800090BC(&a, &b, 0xff, 0, 0);

            a.x = hit.x;
            a.y = hit.y + 100.0f;
            a.z = hit.z;
            b.x = hit.x;
            b.y = hit.y - 100.0f;
            b.z = hit.z;
            fn_800090BC(&a, &b, 0xff, 0, 0);

            a.x = hit.x;
            a.y = hit.y;
            a.z = hit.z + 100.0f;
            b.x = hit.x;
            b.y = hit.y;
            b.z = hit.z - 100.0f;
            fn_800090BC(&a, &b, 0xff, 0, 0);
        }
    }

    if (result == 0) {
        ConditionUpdateBit((char*)self + 0x270, 0x1a, 1);
        return 1;
    }
    ConditionUpdateBit((char*)self + 0x270, 0x1a, 0);
    return 0;
}

// Same probe as FollowLineCheck, but aimed at a world position instead of
// another actor.  The position is truncated to the engine's integer grid.
int FollowLineCheckPos(void* self, float* pos)
{
    int from[3];
    int to[3];
    void* callback;
    int result;

    if (MemFlagIsSet((int*)((char*)self + 0x270), 0x2f) != 0) {
        return 1;
    }

    from[0] = *(int*)((char*)self + 0x24);
    from[1] = *(int*)((char*)self + 0x28);
    from[2] = *(int*)((char*)self + 0x2c);
    to[0] = (int)pos[0];
    to[1] = (int)pos[1];
    to[2] = (int)pos[2];

    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }

    if (fn_800BA7FC(0x20) == 0) {
        result = fn_8001F928(self, from, 0x2000a200, callback, 0);
    } else {
        Vec3 hit;
        Vec3 a;
        Vec3 b;

        fn_80009170(from, to, 0, 0, 0xff);
        result = fn_8001F928(self, from, 0x2000a200, (void*)ZoneProbeHitFilter, &hit);
        if (result != 0) {
            a.x = hit.x + 100.0f;
            a.y = hit.y;
            a.z = hit.z;
            b.x = hit.x - 100.0f;
            b.y = hit.y;
            b.z = hit.z;
            fn_800090BC(&a, &b, 0xff, 0, 0);

            a.x = hit.x;
            a.y = hit.y + 100.0f;
            a.z = hit.z;
            b.x = hit.x;
            b.y = hit.y - 100.0f;
            b.z = hit.z;
            fn_800090BC(&a, &b, 0xff, 0, 0);

            a.x = hit.x;
            a.y = hit.y;
            a.z = hit.z + 100.0f;
            b.x = hit.x;
            b.y = hit.y;
            b.z = hit.z - 100.0f;
            fn_800090BC(&a, &b, 0xff, 0, 0);
        }
    }

    if (result == 0) {
        ConditionUpdateBit((char*)self + 0x270, 0x1a, 1);
        return 1;
    }
    ConditionUpdateBit((char*)self + 0x270, 0x1a, 0);
    return 0;
}

// Engine helpers used by the line-of-sight probes below.
extern "C" void fn_800E0CB8(void* dst, void* src);
extern "C" void fn_8009F724(void* dst, void* src, int index);
extern "C" void fn_8009F50C(void* dst, void* src);
extern unsigned long lbl_80449038[12];

void ActorAim(int* out, const Actor* actor, int mode);

// Round an accumulated 12-bit fixed-point value back to an integer.
static inline int RoundFixed12(unsigned int v)
{
    return ((int)v >> 12) + (int)((int)v < 0 && (v & 0xfff) != 0);
}

// Cross term of the fixed-point basis build: (a * b + 0x800) - c * d,
// rounded back to an integer.
static inline int CrossTerm(int a, int b, int c, int d)
{
    unsigned int v = (unsigned int)(a * b + 0x800) - (unsigned int)(c * d);

    return RoundFixed12(v);
}

// Re-probe the three axis-aligned spans through a recorded hit point.
static inline void ProbeHitSweep(Vec3* hit)
{
    Vec3 a;
    Vec3 b;

    a.x = hit->x + 100.0f;
    a.y = hit->y;
    a.z = hit->z;
    b.x = hit->x - 100.0f;
    b.y = hit->y;
    b.z = hit->z;
    fn_800090BC(&a, &b, 0xff, 0, 0);

    a.x = hit->x;
    a.y = hit->y + 100.0f;
    a.z = hit->z;
    b.x = hit->x;
    b.y = hit->y - 100.0f;
    b.z = hit->z;
    fn_800090BC(&a, &b, 0xff, 0, 0);

    a.x = hit->x;
    a.y = hit->y;
    a.z = hit->z + 100.0f;
    b.x = hit->x;
    b.y = hit->y;
    b.z = hit->z - 100.0f;
    fn_800090BC(&a, &b, 0xff, 0, 0);
}

// Cast the probe line from `from` to `to` through the object's query callback,
// or through the hit-recording callback when the collision world is live.
// Returns the engine probe result; a hit is also swept on the three axes.
static inline int ProbeLine(void* self, int* from, int* to, void* callback,
                            void* target, Vec3* hit)
{
    int result;

    if (fn_800BA7FC(0x20) == 0) {
        result = fn_8001F928(self, from, 0x2000a200, callback, target);
    } else {
        fn_80009170(from, to, 0, 0, 0xff);
        result = fn_8001F928(self, from, 0x2000a200, (void*)ZoneProbeHitFilter, hit);
        if (result != 0) {
            ProbeHitSweep(hit);
        }
    }
    return result;
}

// Line-of-sight probe from `self` towards `target`, with the time budget
// `budget` (seconds * speed) limiting how far ahead the owner may move.
// Returns 1 when the way is blocked or the target is behind the aim cone.
int FollowLineCheckActorDist(void* self, void* target, float budget)
{
    AssetActorMsg msg;
    int from[3];
    int to[3];
    void* callback;
    int result;
    Vec3 hit;
    int aim[3];
    float dx;
    float dy;
    float dz;
    float dot;
    unsigned long mat[12];
    int dir[3];
    int side[3];
    int up[3];
    int offset[3];
    int savedFromZ;

    if (MemFlagIsSet((int*)((char*)self + 0x270), 0x2f) != 0) {
        return 1;
    }

    msg.asset = *(void**)((char*)self + 0xd8);
    if (SendMsg(*(int*)((char*)self + 0x38), 0x411, &msg) != 0) {
        from[0] = msg.pos[0];
        from[1] = msg.pos[1];
        from[2] = msg.pos[2];
    } else {
        from[0] = *(int*)((char*)self + 0x24);
        from[1] = *(int*)((char*)self + 0x28);
        from[2] = *(int*)((char*)self + 0x2c);
    }
    savedFromZ = from[2];

    msg.asset = AssetFind(0xf1754bf2, 0x922bf04e);
    if (SendMsg(*(int*)((char*)target + 0x38), 0x411, &msg) != 0) {
        to[0] = msg.pos[0];
        to[1] = msg.pos[1];
        to[2] = msg.pos[2];
    } else {
        to[0] = *(int*)((char*)target + 0x24);
        to[1] = *(int*)((char*)target + 0x28);
        to[2] = *(int*)((char*)target + 0x2c);
    }

    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }
    result = ProbeLine(self, from, to, callback, target, &hit);

    if (result == 0) {
        if (MemFlagIsSet((int*)((char*)self + 0x270), 0x1a) != 0) {
            return 1;
        }
        if (budget < (double)1.1920929e-07f) {
            ConditionUpdateBit((char*)self + 0x270, 0x1a, 1);
            return 1;
        }

        ActorAim(aim, (Actor*)self, 1);
        dx = (float)to[0] - *(float*)((char*)self + 0x84);
        dy = (float)to[1] - *(float*)((char*)self + 0x88);
        dz = (float)to[2] - *(float*)((char*)self + 0x8c);
        if (((fabsf(dx) > 1.1920929e-07f) + (fabsf(dy) > 1.1920929e-07f) +
             (fabsf(dz) > 1.1920929e-07f)) == 0) {
            dx = 0.0f;
            dy = 0.0f;
            dz = 0.0f;
        } else {
            float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);

            dx *= inv;
            dy *= inv;
            dz *= inv;
        }
        dot = dz * 0.00024414062f * (float)aim[2] +
              dx * 0.00024414062f * (float)aim[0] +
              dy * 0.00024414062f * (float)aim[1];
        if (0.9962 < (double)dot) {
            ConditionUpdateBit((char*)self + 0x270, 0x1a, 1);
            return 1;
        }

        from[0] = *(int*)((char*)self + 0x24);
        from[1] = *(int*)((char*)self + 0x28);
        from[2] = savedFromZ;
        callback = *(void**)((char*)self + 0x600);
        if (callback == 0) {
            callback = (void*)SlotOwnerMatches;
        }
        result = ProbeLine(self, from, to, callback, target, &hit);

        if (result == 0) {
            dir[0] = to[0] - from[0];
            dir[1] = to[1] - from[1];
            dir[2] = to[2] - from[2];
            fn_800E0CB8(dir, dir);
            ActorAim(aim, (Actor*)self, 2);

            side[0] = CrossTerm(dir[1], aim[2], dir[2], aim[1]);
            side[1] = CrossTerm(dir[2], aim[0], dir[0], aim[2]);
            side[2] = CrossTerm(dir[0], aim[1], dir[1], aim[0]);
            up[0] = CrossTerm(side[1], dir[2], side[2], dir[1]);
            up[1] = CrossTerm(side[2], dir[0], side[0], dir[2]);
            up[2] = CrossTerm(side[0], dir[1], side[1], dir[0]);

            fn_8009F724(mat, side, 0);
            fn_8009F724(mat, dir, 1);
            fn_8009F724(mat, up, 2);

            offset[0] = (int)((double)*(float*)((char*)self + 0x900) * budget);
            offset[1] = 0;
            offset[2] = 0;

            lbl_80449038[0] = mat[0];
            lbl_80449038[1] = mat[1];
            lbl_80449038[2] = mat[2];
            lbl_80449038[3] = mat[3];
            lbl_80449038[4] = mat[4];
            lbl_80449038[5] = mat[5];
            lbl_80449038[6] = mat[6];
            lbl_80449038[7] = mat[7];
            lbl_80449038[8] = mat[8];
            lbl_80449038[9] = mat[9];
            lbl_80449038[10] = mat[10];
            lbl_80449038[11] = mat[11];
            fn_8009F50C(offset, offset);

            from[0] = *(int*)((char*)self + 0x24) + offset[0];
            from[1] = *(int*)((char*)self + 0x28) + offset[1];
            from[2] = savedFromZ;
            callback = *(void**)((char*)self + 0x600);
            if (callback == 0) {
                callback = (void*)SlotOwnerMatches;
            }
            result = ProbeLine(self, from, to, callback, target, &hit);

            if (result == 0) {
                from[0] = *(int*)((char*)self + 0x24) - offset[0];
                from[1] = *(int*)((char*)self + 0x28) - offset[1];
                from[2] = savedFromZ;
                callback = *(void**)((char*)self + 0x600);
                if (callback == 0) {
                    callback = (void*)SlotOwnerMatches;
                }
                result = ProbeLine(self, from, to, callback, target, &hit);

                if (result == 0) {
                    ConditionUpdateBit((char*)self + 0x270, 0x1a, 1);
                    return 1;
                }
            }
        }
    }

    ConditionUpdateBit((char*)self + 0x270, 0x1a, 0);
    return 0;
}

// Line-of-sight probe from `self` towards a world position, repeated at the
// positive and negative ends of the swept offset.  Returns 0 when the way is
// clear and 1 when one of the probes is obstructed.
int FollowLineCheckSweep(void* self, float* pos)
{
    int from[3];
    int to[3];
    void* callback;
    int result;
    Vec3 hit;
    int aim[3];
    int dir[3];
    int side[3];
    int up[3];
    unsigned long mat[12];
    int offset[3];

    from[0] = *(int*)((char*)self + 0x24);
    from[1] = *(int*)((char*)self + 0x28);
    from[2] = *(int*)((char*)self + 0x2c);
    to[0] = (int)pos[0];
    to[1] = (int)pos[1];
    to[2] = (int)pos[2];

    if (MemFlagIsSet((int*)((char*)self + 0x270), 0x2f) != 0) {
        return 1;
    }

    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }
    result = ProbeLine(self, from, to, callback, 0, &hit);
    if (result != 0) {
        return 0;
    }

    dir[0] = to[0] - from[0];
    dir[1] = to[1] - from[1];
    dir[2] = to[2] - from[2];
    fn_800E0CB8(dir, dir);
    ActorAim(aim, (Actor*)self, 2);

    side[0] = CrossTerm(dir[1], aim[2], dir[2], aim[1]);
    side[1] = CrossTerm(dir[2], aim[0], dir[0], aim[2]);
    side[2] = CrossTerm(dir[0], aim[1], dir[1], aim[0]);
    up[0] = CrossTerm(side[1], dir[2], side[2], dir[1]);
    up[1] = CrossTerm(side[2], dir[0], side[0], dir[2]);
    up[2] = CrossTerm(side[0], dir[1], side[1], dir[0]);

    fn_8009F724(mat, side, 0);
    fn_8009F724(mat, dir, 1);
    fn_8009F724(mat, up, 2);

    offset[0] = (int)(0.9f * *(float*)((char*)self + 0x900) * 0.5f);
    offset[1] = 0;
    offset[2] = 0;

    lbl_80449038[0] = mat[0];
    lbl_80449038[1] = mat[1];
    lbl_80449038[2] = mat[2];
    lbl_80449038[3] = mat[3];
    lbl_80449038[4] = mat[4];
    lbl_80449038[5] = mat[5];
    lbl_80449038[6] = mat[6];
    lbl_80449038[7] = mat[7];
    lbl_80449038[8] = mat[8];
    lbl_80449038[9] = mat[9];
    lbl_80449038[10] = mat[10];
    lbl_80449038[11] = mat[11];
    fn_8009F50C(offset, offset);

    from[0] = *(int*)((char*)self + 0x24) + offset[0];
    from[1] = *(int*)((char*)self + 0x28) + offset[1];
    from[2] = *(int*)((char*)self + 0x2c) + offset[2];
    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }
    result = ProbeLine(self, from, to, callback, 0, &hit);
    if (result != 0) {
        return 0;
    }

    from[0] = *(int*)((char*)self + 0x24) - offset[0];
    from[1] = *(int*)((char*)self + 0x28) - offset[1];
    from[2] = *(int*)((char*)self + 0x2c) - offset[2];
    callback = *(void**)((char*)self + 0x600);
    if (callback == 0) {
        callback = (void*)SlotOwnerMatches;
    }
    result = ProbeLine(self, from, to, callback, 0, &hit);
    if (result != 0) {
        return 0;
    }

    return 1;
}

// An owner's position is stored as three signed integers at +0x24..+0x2C.
struct Owner {
    char pad0[0x24];
    int x;      // 0x24
    int y;      // 0x28
    int z;      // 0x2C
};

// Distance between an owner's integer position and a float point.  Falls back
// to the shared zero constant when either side is null or the point sits on
// the owner.
static inline float OwnerValueDistance(Owner* owner, Vec3* vec)
{
    float dx;
    float dy;
    float dz;
    float dist;

    if (owner == 0 || vec == 0) {
        return 0.0f;
    }
    dx = vec->x - (float)owner->x;
    dy = vec->y - (float)owner->y;
    dz = vec->z - (float)owner->z;
    dist = dy * dy + dx * dx + dz * dz;
    if (dist > 0.0f) {
        return sqrtf(dist);
    }
    return 0.0f;
}

float OwnerValue(Owner* owner, Vec3* vec);

// Distance from an owner to a point whose position is three packed integers at
// +0x24, +0x28 and +0x2C.
float OwnerValue(Owner* owner, void* value)
{
    Vec3 vec;

    if (owner == 0 || value == 0) {
        return 0.0f;
    }
    vec.x = (float)*(int*)((char*)value + 0x24);
    vec.y = (float)*(int*)((char*)value + 0x28);
    vec.z = (float)*(int*)((char*)value + 0x2C);
    return OwnerValueDistance(owner, &vec);
}

// Distance from an owner's integer position to a float point.
float OwnerValue(Owner* owner, Vec3* vec)
{
    return OwnerValueDistance(owner, vec);
}

// Distance helper in another unit (still an fn_ placeholder).  It takes a
// three-component integer vector and returns an integer length.
extern "C" int fn_800E0DBC(int* delta);

// Distance between two integer positions held by the object at +0x40, with the
// vertical component flattened, scaled by the shared conversion constant.
float RangeValueDistance2D(void* self)
{
    int* pos = *(int**)((char*)self + 0x40);
    int delta[3];

    delta[0] = pos[3] - pos[0];
    delta[1] = pos[4] - pos[1];
    delta[2] = pos[5] - pos[2];
    delta[2] = 0;
    float d = fn_800E0DBC(delta);
    return d * lbl_804D6C6C;
}

// Engine RNG (mangled C++ name Rand__Fv), declared through its real prototype.
int Rand();

// Scatter a position by three random offsets in [-range/2, range/2).
void JitterPositionRange(float* pos, int range)
{
    if (range > 0) {
        int half = range / 2;

        pos[0] += (float)(Rand() % range - half);
        pos[1] += (float)(Rand() % range - half);
        pos[2] += (float)(Rand() % range - half);
    }
}

// Result block of the vertical probe (0x48 bytes, filled by fn_8001F928).
struct ProbeHit {
    int id;         // 0x00
    int pad04[2];   // 0x04
    int value;      // 0x0c
    int pad10[10];  // 0x10
    int height;     // 0x38
    int x;          // 0x3c
    int y;          // 0x40
    int z;          // 0x44
};

// Segment cast by the vertical probe: from 0x20 above the point down to
// 0x8000 below it.
struct ProbeSegment {
    int start[3];
    int end[3];
};

int ZoneProbeHitQuery(int* src, int* dst);

// Cast a vertical line through pos and return the height of the first hit; on
// a miss the bottom of the segment (pos[2] - 0x8000) is returned.  outPos,
// outValue and outId are optional; outColor receives 0, 0, 0, 0xff.
float ZoneCastVerticalColor(void* self, int* pos, int mask, Vec3* outPos,
                            int* outValue, int* outId, unsigned char* outColor)
{
    ProbeHit hit;
    ProbeSegment seg;
    float height;

    if (outColor != 0) {
        outColor[0] = 0;
        outColor[1] = 0;
        outColor[2] = 0;
        outColor[3] = 0xff;
    }
    memset(&hit, 0, sizeof(hit));
    int z = pos[2];
    int y = pos[1];
    int x = pos[0];
    seg.start[1] = y;
    seg.start[2] = z + 0x20;
    seg.start[0] = x;
    seg.end[0] = x;
    seg.end[1] = y;
    seg.end[2] = z - 0x8000;
    if (fn_8001F928(self, &seg, mask | 0x10000000, (void*)ZoneProbeHitQuery, &hit) != 0) {
        if (outPos != 0) {
            outPos->x = (float)hit.x;
            outPos->y = (float)hit.y;
            outPos->z = (float)hit.z;
        }
        if (outValue != 0) {
            *outValue = hit.value;
        }
        if (outId != 0) {
            *outId = hit.id;
        }
        height = (float)hit.height;
    } else {
        height = (float)(pos[2] - 0x8000);
    }
    return height;
}

// Same vertical cast as ZoneCastVerticalColor, without the colour output.
float ZoneCastVertical(void* self, int* pos, int mask, Vec3* outPos,
                       int* outValue, int* outId)
{
    ProbeHit hit;
    ProbeSegment seg;
    float height;

    memset(&hit, 0, sizeof(hit));
    int z = pos[2];
    int y = pos[1];
    int x = pos[0];
    seg.start[1] = y;
    seg.start[2] = z + 0x20;
    seg.start[0] = x;
    seg.end[0] = x;
    seg.end[1] = y;
    seg.end[2] = z - 0x8000;
    if (fn_8001F928(self, &seg, mask | 0x10000000, (void*)ZoneProbeHitQuery, &hit) != 0) {
        if (outPos != 0) {
            outPos->x = (float)hit.x;
            outPos->y = (float)hit.y;
            outPos->z = (float)hit.z;
        }
        if (outValue != 0) {
            *outValue = hit.value;
        }
        if (outId != 0) {
            *outId = hit.id;
        }
        height = (float)hit.height;
    } else {
        height = (float)(pos[2] - 0x8000);
    }
    return height;
}

// Angle range constants used to wrap a bearing into canonical form.

// Game math helper: angle of the vector (x, y), declared in another unit.
extern "C" float fn_800A1128(float y, float x);

// Bearing from an actor's aim direction to a world position.  The actor keeps
// integer coordinates at +0x24..+0x2c; the aim direction comes from the engine
// and is reduced to its Z euler term before being subtracted.  Returns zero for
// a null actor or a position already inside the tolerance.
float ActorAimAngleToPos(void* self, Vec3* pos)
{
    Vec3  dir;
    Vec3  aimVec;
    int   aim[3];
    Vec3  euler;
    float angle;
    float inv;

    if (self == 0) {
        return 0.0f;
    }

    dir.x = (float)*(int*)((char*)self + 0x24);
    dir.y = (float)*(int*)((char*)self + 0x28);
    dir.z = (float)*(int*)((char*)self + 0x2c);
    if (((fabsf(dir.x - pos->x) > 1.1920929e-07f) +
         (fabsf(dir.y - pos->y) > 1.1920929e-07f) +
         (fabsf(dir.z - pos->z) > 1.1920929e-07f)) == 0) {
        return 0.0f;
    }

    dir.x = pos->x - dir.x;
    dir.y = pos->y - dir.y;
    dir.z = pos->z - dir.z;
    if (((fabsf(dir.x) > 1.1920929e-07f) + (fabsf(dir.y) > 1.1920929e-07f) +
         (fabsf(dir.z) > 1.1920929e-07f)) == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        inv = 1.0f / sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    }

    angle = fn_800A1128(dir.y, dir.x) - 90.0f;

    ActorAim(aim, (Actor*)self, 1);
    aimVec.x = (float)aim[0];
    aimVec.y = (float)aim[1];
    aimVec.z = (float)aim[2];
    if (((fabsf(aimVec.x) > 1.1920929e-07f) +
         (fabsf(aimVec.y) > 1.1920929e-07f) +
         (fabsf(aimVec.z) > 1.1920929e-07f)) == 0) {
        aimVec.x = 0.0f;
        aimVec.y = 0.0f;
        aimVec.z = 0.0f;
    } else {
        inv = 1.0f / sqrtf(aimVec.x * aimVec.x + aimVec.y * aimVec.y +
                          aimVec.z * aimVec.z);
        aimVec.x *= inv;
        aimVec.y *= inv;
        aimVec.z *= inv;
    }

    fn_8016D440(&euler, &aimVec);
    angle -= euler.z;

    if (angle < -180.0f) {
        angle += 360.0f;
    } else if (angle >= 180.0f) {
        angle -= 360.0f;
    }
    return angle;
}

// Bearing from an actor to a world position, relative to the heading kept at
// +0x254.  The actor keeps integer coordinates at +0x24..+0x2c.  Returns zero
// when the position is already inside the tolerance.
float ActorAngleToPos(void* self, Vec3* pos)
{
    Vec3  dir;
    float angle;
    float inv;

    dir.x = (float)*(int*)((char*)self + 0x24);
    dir.y = (float)*(int*)((char*)self + 0x28);
    dir.z = (float)*(int*)((char*)self + 0x2c);
    if (((fabsf(dir.x - pos->x) > 1.1920929e-07f) +
         (fabsf(dir.y - pos->y) > 1.1920929e-07f) +
         (fabsf(dir.z - pos->z) > 1.1920929e-07f)) == 0) {
        return 0.0f;
    }

    dir.x = pos->x - dir.x;
    dir.y = pos->y - dir.y;
    dir.z = pos->z - dir.z;
    if (((fabsf(dir.x) > 1.1920929e-07f) + (fabsf(dir.y) > 1.1920929e-07f) +
         (fabsf(dir.z) > 1.1920929e-07f)) == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        inv = 1.0f / sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
    }

    angle = fn_800A1128(dir.y, dir.x) - 90.0f;
    angle -= *(float*)((char*)self + 0x254);

    if (angle < -180.0f) {
        angle += 360.0f;
    } else if (angle >= 180.0f) {
        angle -= 360.0f;
    }
    return angle;
}

// Distance between two 2D points; the squared difference sum is offset by the
// shared zero constant and square-rooted only when it is positive.  Names are
// descriptive guesses.
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

float Distance2D(float* a, float* b)
{
    float dx = a[0] - b[0];
    float dy = a[1] - b[1];
    float dist = 0.0f + (dx * dx + dy * dy);
    return FastSqrt(dist);
}

// Same as Distance2D, over all three components.
float Distance3D(float* a, float* b)
{
    float dx = a[0] - b[0];
    float dy = a[1] - b[1];
    float dz = a[2] - b[2];
    float dist = dx * dx + dy * dy + dz * dz;
    return FastSqrt(dist);
}

// Squared planar distance between two points, biased by a tuning constant.
// Name is a descriptive guess.
float Vec2DistSq(float* a, float* b)
{
    float dx = a[0] - b[0];
    float dy = a[1] - b[1];

    return lbl_804D6C34 + (dx * dx + dy * dy);
}

// Retail calls Vec3DistSq from fn_800AFD48 (not inlined).
#pragma auto_inline off
// Squared 3D distance between two points.  Name is a descriptive guess.
float Vec3DistSq(float* a, float* b)
{
    float dx = a[0] - b[0];
    float dy = a[1] - b[1];
    float dz = a[2] - b[2];

    return dx * dx + dy * dy + dz * dz;
}
#pragma auto_inline on

// 2D bearing and "corner" distance from an actor's integer position to `pos`.
// The bearing is taken relative to the heading kept at +0x254 and wrapped into
// [-pi, pi); the returned distance is the sum of the axis deltas less the
// smaller delta scaled by a shared factor.  Names are descriptive guesses.
void ActorAimOffset2D(void* self, float* pos, float* outAngle, float* outDist)
{
    float dx = (float)*(int*)((char*)self + 0x24) - pos[0];
    float dy = (float)*(int*)((char*)self + 0x28) - pos[1];
    float adx;
    float ady;
    float mn;

    if (outAngle != 0) {
        *outAngle = *(float*)((char*)self + 0x254) - fn_800A1128(dy, dx) -
                    90.0f;
        while (*outAngle < -180.0f) {
            *outAngle += 360.0f;
        }
        while (*outAngle > 180.0f) {
            *outAngle -= 360.0f;
        }
    }

    float half = 0.5f;
    adx = (dx < 0.0f) ? -dx : dx;
    ady = (dy < 0.0f) ? -dy : dy;
    mn = (adx < ady) ? adx : ady;
    *outDist = (adx + ady) - mn * half;
}

// 3D version of ActorAimOffset2D: the bearing is computed from the XY deltas,
// wrapped into [0, 2*pi] and then offset, while the distance combines all three
// axis deltas with the largest of the three scaled by a shared factor.  Names
// are descriptive guesses.
void ActorAimOffset3D(void* self, float* pos, float* outAngle, float* outDist)
{
    float dx = pos[0] - (float)*(int*)((char*)self + 0x24);
    float dy = pos[1] - (float)*(int*)((char*)self + 0x28);
    float dz = pos[2] - (float)*(int*)((char*)self + 0x2c);
    float angle;
    float adx;
    float ady;
    float adz;
    float mn;

    angle = *(float*)((char*)self + 0x254) -
            (fn_800A1128(dy, dx) + 90.0f);
    while (angle < 0.0f) {
        angle += 360.0f;
    }
    while (angle >= 360.0f) {
        angle -= 360.0f;
    }
    *outAngle = angle - 180.0f;

    if (dx < 0.0f) {
        dx = -dx;
    }
    if (dy < 0.0f) {
        dy = -dy;
    }
    if (dz < 0.0f) {
        dz = -dz;
    }
    adx = dx;
    ady = dy;
    adz = dz;
    mn = (adx < ady) ? adx : ady;
    if (mn >= adz) {
        adz = mn;
    }
    *outDist = (adx + ady + adz) - adz / 32.0;
}

// Probe callback for the vertical cast: let the hit object's query method
// (at +0x30, message 0x400) fill in its status, drop it when it reports state 2
// or 4, and copy the 0x48-byte hit record to the destination block.
struct ProbeQuery {
    int value;          // 0x00
    unsigned int status; // 0x04
    int pad[6];         // 0x08
};

typedef void (*ProbeQueryMethod)(int, ProbeQuery*);

// The 0x48-byte hit record as retail copies it: the pairs move as 8-byte units (same shape as
// StructCopy18 in u_8029E714).
struct ProbeHitBlock {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;
    int p0[2];
    int p1[2];
    int f10;
    int p2[2];
    int f11;
};

int ZoneProbeHitQuery(int* src, int* dst)
{
    ProbeQuery q;
    void* object = (void*)src[0];
    int state;

    if (object != 0) {
        q.value = (int)object;
        (*(ProbeQueryMethod*)((char*)object + 0x30))(0x400, &q);
        state = (int)(q.status >> 24);
        if (state == 2 || state == 4) {
            return 0;
        }
    }
    *(ProbeHitBlock*)dst = *(ProbeHitBlock*)src;
    return 1;
}

// Filter/transform callback: when the context block carries an optional test
// function at +0x0c, run it with the context value at +0x10 and reject the hit
// if it fails.  Otherwise convert the three fixed-point position words of the
// object at +0x30..+0x38 to floats.
int ZoneProbeHitFilter(int self, float* out)
{
    int (*test)(int, int);

    test = (int (*)(int, int))*(void**)((char*)out + 0xc);
    if (test == 0 || test(self, *(int*)((char*)out + 0x10)) != 0) {
        out[0] = (float)*(int*)(self + 0x30);
        out[1] = (float)*(int*)(self + 0x34);
        out[2] = (float)*(int*)(self + 0x38);
        return 1;
    }
    return 0;
}

// Answer buffer for the owner query below.  The queried object reports the
// hash it resolved and the handle of the owner it belongs to.
struct OwnerQuery {
    int unk00;   // 0x00
    int hash;    // 0x04
    int unk08;   // 0x08
    int result;  // 0x0c
};

// Asks a character for the value stored under a name hash; returns whether it answered.  Same helper as QueryGet in
// u_801AE50C: retail constructs and destroys the reply String around every one of these sends.
static inline int QueryGet(int* out, int target, unsigned long hash)
{
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    int ret = SendMsg(target, 0x41e, &m);
    *out = *(int*)&m.result;
    return ret;
}

// False when the slot's object is the given owner, or when the owner query
// says both objects belong to the same owner.  True otherwise.
int SlotOwnerMatches(void** slot, void* owner)
{
    void* cur = *slot;

    if (cur == 0 || cur != owner) {
        if (owner != 0 && cur != 0) {
            int holder;
            int ok = QueryGet(&holder, *(int*)((char*)cur + 0x38), 0x717E6E02);

            if (ok != 0 && holder == *(int*)((char*)owner + 0x38)) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

// Handle table lookups implemented in another unit (still fn_ placeholders).
extern "C" int fn_800A1F94(unsigned int key);
extern "C" int fn_800A3990(unsigned int key);

typedef int (*HandleQueryMethod)(void* arg, int* out);

// Resolve a handle through the global tables, then dispatch its query method.
int HandleFindAndCall(unsigned int id, void* arg, int* out)
{
    unsigned int key = (id & 0xFFFFFF) | 0x13000000;
    HandleQueryMethod method;
    void* object;

    if (fn_800A1F94(key) == 0) {
        return 0;
    }
    *out = fn_800A3990(key);
    object = (void*)*out;
    if (object != 0) {
        method = *(HandleQueryMethod*)((char*)object + 0x30);
        return method(arg, out);
    }
    return 0;
}

// Dispatch a message to a game object: the tag checks come first, then the
// object's two scripted callback slots, then the generic message handler.
// Callbacks return -999999 to mean "handled, stop".
extern "C" int fn_800AB604(int msg, int* data);
extern "C" int fn_800AD314(Actor* actor, Msg41E* msg);
extern "C" int fn_800BA84C(int type);

int ActorMessageDispatch(int msg, int* data)
{
    int object = *data;
    int result;

    if ((msg == 0 || msg == 9 || msg == 0x3300) &&
        fn_800BA7FC(0x36) != 0 &&
        (*(int*)((char*)object + 0x38) & 0xFFFFFF) != fn_800BA84C(4)) {
        return 1;
    }
    if (msg == 0x41e && data[1] == (int)0xAD8576FA) {
        return fn_800AD314((Actor*)object, (Msg41E*)data);
    }
    result = 0;
    if (*(int (**)(int, int*))((char*)object + 0x120) != 0) {
        result = (*(int (**)(int, int*))((char*)object + 0x120))(msg, data);
        if (result == -999999) {
            return 0;
        }
    }
    if (result == 0 && *(int (**)(int, int*))((char*)object + 0x124) != 0) {
        result = (*(int (**)(int, int*))((char*)object + 0x124))(msg, data);
        if (result == -999999) {
            return 0;
        }
    }
    if (result == 0) {
        result = fn_800AB604(msg, data);
        if (result == -999999) {
            result = 0;
        }
    }
    return result;
}

// Resolve which object a message refers to: pick the handle from the kind hash
// in the payload, ask that object for its owner, and write the result back
// into the payload (handle at +4, owner at +0).  Other kinds are unanswered.
extern "C" int fn_800B9360(int, int, int, int);
extern "C" int fn_800B9104(int, int, int, int);
extern "C" int fn_800B8D68(int, int, int);
extern "C" int fn_8029B560(unsigned int, int);

int MsgObjectResolve(int, int msg, int* data)
{
    unsigned int info[8];

    switch (msg) {
    case 0x180D: {
        int handle = -1;

        switch (data[3]) {
        case 0x5E71DA39:
            handle = fn_800B9360(data[2], 0, data[4], data[5]);
            break;
        case 0x66B631DB:
            handle = fn_800B9104(data[2], 0, data[4], data[5]);
            break;
        case -0x705A273D:
            handle = fn_800B8D68(data[2], 0, data[5]);
            break;
        }
        if (SendMsg(handle, 0x400, info) != 0 && info[0] != 0) {
            data[1] = handle;
            *data = info[0];
            return 1;
        }
        data[1] = -1;
        return 0;
    }
    case 0x41D:
        switch (data[1]) {
        case 0x64BB5E72:
            fn_8029B560(0x73B1E248, data[3]);
            return 1;
        case -0x142BF57:
            fn_8029B560(0x86A69297, data[3]);
            return 1;
        }
        return 0;
    }
    return 0;
}

// The character object these handlers work on (game/owner.h describes the same object as Owner; this unit
// already has another `Owner` type, so it is the unit's `Actor` here). Only the fields used below are named.
struct ActorSlot {
    unsigned long flags;      // 0x00: bit 0: in use (its position is drawn by the debug view)
    int unk04;                // 0x04
    float timer;              // 0x08
    int alert;                // 0x0C: 0 panic, 1 threatened, 2 alarmed, 3 suspicious, 4 normal
    int state;                // 0x10
    int unk14;                // 0x14
    int target;               // 0x18: handle of the character the slot follows
    Vec3 pos;                 // 0x1C
};

// What a character thinks of another one.
struct ActorOpinion {
    int target;               // 0x00: handle, -1 for none
    int state;                // 0x04: same values as ActorSlot::alert
    int unk08;                // 0x08
};

// The running behaviour (Beh in game/owner.h); only its state is read here.
struct ActorBeh {
    char pad0[0x10];          // 0x00
    int state;                // 0x10
    char pad14[0x44];         // 0x14
};

// One level of detail of a character: the model and the distance from which it is used.
struct ActorLod {
    int model;
    float distance;
    int unk8;
};

// The object a character holds (Actor::hold).
struct ActorHold {
    char pad0[0x14];
    Actor* actor;             // 0x14
    char pad18[0xA4];
    int unkBC;                // 0xBC: -1 for none
};

struct Actor {
    char pad0[0x24];          // 0x000
    IVec3 pos;                // 0x024
    int (*handler)(int msg, void* data);  // 0x030
    char pad34[4];            // 0x034
    int id;                   // 0x038
    int box3C;                // 0x03C
    int* box40;               // 0x040: box min xyz then max xyz
    char pad44[8];            // 0x044
    int flags4C;              // 0x04C
    char pad50[0x34];         // 0x050
    Vec3 fpos;                // 0x084
    char pad90[0x30];         // 0x090
    SBox* boneBoxes;          // 0x0C0: one box per bone
    void* info;               // 0x0C4: OwnerInfo
    int* unkC8;               // 0x0C8
    int model;                // 0x0CC
    int boneCount;            // 0x0D0
    int unkD4;                // 0x0D4
    char padD8[8];            // 0x0D8
    int boneE0;               // 0x0E0: name of the bone that shakes
    int nodeE4;               // 0x0E4: name of the node switched on with it
    struct ActorLod* lods;    // 0x0E8
    int lod;                  // 0x0EC: lowest level used so far
    int nodeF0;               // 0x0F0
    char padF4[0x2C];         // 0x0F4
    int (*typeHandler)(int msg, void* data);  // 0x120: asked first by ActorMessageDispatch
    int (*behHandler)(int msg, void* data);   // 0x124: asked second
    unsigned long type;       // 0x128
    unsigned long behType;    // 0x12C: name hash
    char pad130[0xC];         // 0x130
    float unk13C;             // 0x13C: grows while the character is not drawn
    char pad140[4];           // 0x140
    ActorSlot slots[4];       // 0x144
    ActorOpinion opinions[4]; // 0x1E4
    int hitBone;              // 0x214: bone of the last damage message
    char pad218[8];           // 0x218
    int unk220;               // 0x220: 2: follows `script`, 4: plays an animation on request
    char pad224[8];           // 0x224
    Actor* script;            // 0x22C
    char pad230[0xC];         // 0x230
    int unk23C;               // 0x23C: handle
    char pad240[0xC];         // 0x240
    Vec3 angles;              // 0x24C
    char pad258[0x18];        // 0x258
    char conditions[0x18];    // 0x270
    int unk288;               // 0x288
    char pad28C[0x328];       // 0x28C
    float aggression;         // 0x5B4: these eight are named by the debug text of fn_800AD314
    float intelligence;       // 0x5B8
    float focus;              // 0x5BC
    float assholeLevel;       // 0x5C0
    float aimDeviation;       // 0x5C4
    float damageMultiplier;   // 0x5C8
    float headshotPercent;    // 0x5CC
    int aimDeviationInt;      // 0x5D0
    char pad5D4[0x14];        // 0x5D4
    int unk5E8;               // 0x5E8
    struct ActorHold* hold;   // 0x5EC
    void* trail;              // 0x5F0: ExtraHolder
    void* unk5F4;             // 0x5F4
    char pad5F8[0x10];        // 0x5F8
    int unk608;               // 0x608
    char pad60C[0x10];        // 0x60C
    int speech;               // 0x61C: handle of the line being spoken
    int speechSet;            // 0x620
    short talkKind;           // 0x624
    short unk626;             // 0x626: -1 when nothing is being said
    char sounds[0x30];        // 0x628: SoundSet
    char pad658[0x23C];       // 0x658
    ActorBeh beh;             // 0x894
    int unk8EC;               // 0x8EC
    int unk8F0;               // 0x8F0
    char pad8F4[4];           // 0x8F4
    int unk8F8;               // 0x8F8
    float unk8FC;             // 0x8FC
    float unk900;             // 0x900
    float health;             // 0x904
    unsigned long team;       // 0x908
    BufferArray<unsigned long>* known;  // 0x90C: list of team hashes
    int variant;              // 0x910
    unsigned long tint;       // 0x914: red, green, blue and strength (percent), one byte each; 0 for none
    float unk918;             // 0x918: set to -999999 when the character is moved by a message
};

// The type data a character points to (Actor::info), as far as these handlers read it. Names are guesses.
struct OwnerPartModel {
    int model;     // -1 when the part has no model
    int unk4;
    int unk8;
};

struct OwnerInfo {
    int type;                    // 0x00: name hash
    char pad4[8];                // 0x04
    int unkC;                    // 0x0C
    char pad10[4];               // 0x10
    unsigned long bank;          // 0x14
    unsigned long animAlt;       // 0x18
    unsigned long anim;          // 0x1C
    char pad20[0x10];            // 0x20
    int maxHealth;               // 0x30
    char pad34[4];               // 0x34
    float fov;                   // 0x38: half angle of the view cone, degrees
    OwnerPartModel parts[11];    // 0x3C
    char padC0[0x20];            // 0xC0
    float radius;                // 0xE0
    float unkE4;                 // 0xE4
    float unkE8;                 // 0xE8
    float unkEC;                 // 0xEC
    float unkF0;                 // 0xF0
    float unkF4;                 // 0xF4
    float unkF8;                 // 0xF8
    float unkFC;                 // 0xFC
    float unk100;                // 0x100
    char pad104[0x20];           // 0x104
    int extraModel;              // 0x124
    char pad128[0x28];           // 0x128
    int anim150;                 // 0x150
    char pad154[0x20];           // 0x154
    unsigned long behName;       // 0x174: name hash for BehName
};

struct ExtraHolder;
struct AgentSlot;

extern unsigned char __upper_map[];

// Name hash of the engine (the same inline helpers as in u_8018B31C).
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline unsigned int StrHash(const char* s) {
    unsigned int h;
    if (s == 0) {
        h = 0;
    } else {
        int i;
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// Names of the weapon states, for the debug text (0x803445B8). They are defined up here because their strings come
// before those of fn_800AB604 in the string pool, although only fn_800AD314 uses them.
struct WeaponStateNames {
    const char* names[8];
};
static const WeaponStateNames sWeaponStateNames = {{
    "IDLE", "CHARGE1", "CHARGE2", "CHARGE3", "FIRE_PRI", "FIRE_ALT", "RELOAD_PRI", "RELOAD_ALT",
}};

// The same hash carried on from an earlier one.
inline unsigned int StrHash(const char* s, unsigned int h) {
    if (s == 0) {
        h = 0;
    } else {
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// The engine's inline Min/Max, as in GunWithGrenade.
inline float Min(float a, float b) { return a < b ? a : b; }
inline float Max(float a, float b) { return a > b ? a : b; }
inline int Min(int a, int b) { return a < b ? a : b; }

struct Box {
    Vec3 min;
    Vec3 max;
};

struct IBox {
    IVec3 min;
    IVec3 max;
};

// --- payloads of the messages fn_800AB604 handles; the first word is always the character ---

// 0x404 and 0x413: a new placement.
struct ActorPlaceMsg {
    Actor* actor;             // 0x00
    Placement* place;         // 0x04
};

// 0x402: placement of a bone given by index.
struct ActorBoneMsg {
    Actor* actor;             // 0x00
    short bone;               // 0x04
    Placement* places;        // 0x08: filled in: placements of all bones
    int unk0C;                // 0x0C
    Placement place;          // 0x10: filled in
};

// 0x411 and 0x412: placement of a bone given by its place in the model's bone table.
struct ActorNodeMsg {
    Actor* actor;             // 0x00
    int node;                 // 0x04: -1 for none
    Placement* places;        // 0x08: filled in: placements of all bones
    unsigned char* bones;     // 0x0C: filled in: bone of each node, 0xFF for none
    Placement place;          // 0x10: filled in
};

// 2: does a box touch the character?
struct ActorBoxHitMsg {
    Actor* actor;             // 0x00
    IBox* box;                // 0x04
    Actor* place;             // 0x08: placement of the box
    Actor* source;            // 0x0C
};

// 3: a moving sphere against the character.
struct ActorSphereHitMsg {
    Actor* actor;             // 0x00
    Vec4* start;              // 0x04: w is the radius
    Vec3* delta;              // 0x08
    int flags;                // 0x0C
    Actor* source;            // 0x10
    void* hits;               // 0x14
    int max;                  // 0x18
};

// 4: a moving ellipsoid against the character.
struct ActorEllipsoidHitMsg {
    Actor* actor;             // 0x00
    Vec3* start;              // 0x04
    Vec3* axisX;              // 0x08
    Vec3* axisY;              // 0x0C
    Vec3* axisZ;              // 0x10
    Vec3* delta;              // 0x14
    int flags;                // 0x18
    Actor* source;            // 0x1C
    char pad20[0xC];          // 0x20
    void* hits;               // 0x2C
    int max;                  // 0x30
};

// 0x414: one frame.
struct ActorUpdateMsg {
    Actor* actor;             // 0x00
    float dt;                 // 0x04
};

// 0x421: the boxes around the character.
struct ActorBoundsMsg {
    Actor* actor;             // 0x00
    int boxA[6];              // 0x04: min xyz then max xyz
    int boxB[6];              // 0x1C
};

// 0xC00: switch the character on or off.
struct ActorActiveMsg {
    Actor* actor;             // 0x00
    int active;               // 0x04
    int unk08;                // 0x08
    int unk0C;                // 0x0C
};

// 0xC04, 0xC09 and 0xC0D: play an animation.
struct ActorAnimMsg {
    Actor* actor;             // 0x00
    int anim;                 // 0x04
    int unk08;                // 0x08
    int unk0C;                // 0x0C
    int speed;                // 0x10: 4096 = normal; 0 stands for that too
    int unk14;                // 0x14
    int unk18;                // 0x18
};

// 0xC07: move the character.
struct ActorMoveMsg {
    Actor* actor;             // 0x00
    unsigned long mode;       // 0x04: 1: set the position, 2: set the angles, 4: take both from `from`
    int from;                 // 0x08
    int unk0C;                // 0x0C
    IVec3 pos;                // 0x10
    IVec3 angles;             // 0x1C
};

// 0xC0C
struct ActorBlendMsg {
    Actor* actor;             // 0x00
    float time;               // 0x04
    int unk08;                // 0x08
    int unk0C;                // 0x0C
};

// 0xC15: colour of a node of the model (-1: of the whole model).
struct ActorColorMsg {
    Actor* actor;             // 0x00
    int node;                 // 0x04
    int mode;                 // 0x08
    unsigned char r, g, b, a; // 0x0C
};

// Pose data of a model (Actor::nodeF0): the root's own offset.
struct ActorPose {
    char pad0[0x10];
    Vec3 offset;              // 0x10
};

struct NeoAgentStream;
struct SoundSet;
struct ExtraMsg;
struct OwnerHitMsg;
struct ActorDamageMsg;
struct ActorDrawMsg;

int OwnerId(Owner* owner);
int NeoAgentUpdate(AgentSlot* agent, float dt);
int ModelBoneHitBox(Box* boxA, Mtx34* mtxA, Box* boxB, Mtx34* mtxB);
void ShortBoxToBox(Box* dst, const SBox* src);
void GfxMarkPlayerLit(unsigned long handle, int arg1, int arg2, float v, float v2);
int GameEvent(int event, int arg);
int ActorPlayAnim(int id, unsigned long anim, int flags);
void VecSwapXY(IVec3* out, IVec3* in);
void VecSwapXY2(IVec3* out, IVec3* in);
void FixedToRad(Vec3* out, const IVec3* in);
void AnimApply(int anim, char* pose, int frame, int count);
void ModelSetMatrix(int model, Mtx34* m, char* pose);
void ActorRelinkOwners(Actor* actor);
void ModelNodeSetup(int model, int node, int a, int b);
int AnimTrackAnimate(int actor, int model, int count, void* out);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void Mtx3SetRow(int* m, const int* v, int row);
int ActorFn80022FD8(Actor* actor);
void ActorFn800231A8(Actor* actor);
void ActorRefreshHostState(Actor* actor, int state);
int AINeoAgentSaveWrite(NeoAgentStream* s);
int AINeoAgentSaveLoad(NeoAgentStream* s);
int Fn800F8A98(unsigned long hash);
int Fn800F840C(int items, int item, int count);
int ExtraGetId(ExtraHolder* holder);
void ExtraTrailRelease(ExtraHolder* holder);
extern "C" void SoundSetPlay(SoundSet* set, int slot, int id, Vec3* pos);
extern "C" void SoundSetStop(SoundSet* set, int slot);
extern "C" void fn_8001ED98(IVec3* pos, int radius, int (*callback)(void*, Actor*), void* arg, int flag);
extern "C" int fn_8002B11C(int model, Box* box, void* places, Vec4* start, float radius, Vec3* delta, int flags,
                           void* hits, int max);
extern "C" int fn_8002D4E0(int model, Box* box, Mtx34* place, void* places, Vec3* start, Vec3* axisX, Vec3* axisY,
                           Vec3* axisZ, Vec3* delta, int flags, void* hits, int max);
extern "C" void fn_80037EC0(int model, int node, int mode, unsigned char r, unsigned char g, unsigned char b,
                            unsigned char a);
extern "C" void fn_800381F8(int model, int mode, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
extern "C" void fn_8003E8DC(int model, int* box, Mtx34* m, void* lights);
extern "C" int fn_80084540(int to, int msg, void* data, int* result);
extern "C" int fn_8008DCDC(int anim, int slot, int a, int b);
extern "C" void fn_8008F230(int anim, int a, int b, float time);
extern "C" void fn_8008F378(int anim);
extern "C" void fn_8008F4E8(int anim, int a);
extern "C" void fn_8008F4EC(int anim, int a);
extern "C" void fn_800902F0(int anim);
extern "C" void fn_80090390(int anim, int value);
extern "C" void fn_80090778(int anim, int slot, int a, int b, int c, int d, float speed);
extern "C" int fn_80090EA4(int id, int model);
extern "C" void fn_800913EC(int anim, float time, Vec3* out);
extern "C" void fn_8009F028(Actor* actor, IVec3* angles);
extern "C" void fn_8009F190(IVec3* out, Placement* place);
extern "C" int fn_800A3210(Actor* actor);
extern "C" void fn_800B35D0(Actor* owner);
extern "C" void fn_800BA878(int index, unsigned long value);
extern "C" void fn_800BBCA8(Actor* actor);
extern "C" int fn_800C5210(int to, int msg, void* data);
extern "C" int fn_800C6F84(Actor* actor, void* msg);
extern "C" int fn_800C702C(Actor* actor, void* msg);
extern "C" int fn_800C7178(Actor* actor, void* msg);
extern "C" int fn_800C725C(Actor* actor, void* msg);
extern "C" void fn_800F825C(int items, int item, int count);
extern "C" void fn_80162610(void* owner, void* beh, int state);
extern "C" void fn_8016D864(void* out, const void* in);
extern "C" int fn_80212730(int id);
extern "C" int fn_802127A0(int child, int parent, int bone, void* place, unsigned char allowReverse,
                           unsigned char keepRot, unsigned char keepPos);
extern "C" int fn_80212814(int child, int parent, int bone, unsigned char allowReverse, unsigned char keepRot,
                           unsigned char keepPos);
extern "C" int fn_8021284C(int id);
extern "C" int fn_800ADEA4(Actor* owner, int* data);
extern "C" int fn_800AE0A8(Actor* owner, ActorDamageMsg* msg);
extern "C" int fn_800AE994(Actor* owner, int* data);
extern "C" int fn_800AEB68(Actor* owner, OwnerHitMsg* msg);
extern "C" int fn_800AEEDC(Actor* actor, int* data);
extern "C" int fn_800AF5D0(Actor* actor, ActorDrawMsg* msg);
extern "C" int fn_800B0190(OwnerQuery* q);
extern "C" int fn_800B0E68(OwnerQuery* q);
extern "C" int fn_800B14F8(void* object, Actor* other);

// Integer cross product a x b. Retail multiplies b's component first, unlike ICross in FearActor.
static inline void ICross(IVec3* out, const IVec3* a, const IVec3* b) {
    out->x = b->z * a->y - b->y * a->z;
    out->y = b->x * a->z - b->z * a->x;
    out->z = b->y * a->x - b->x * a->y;
}

// The value of a query, 0 when nobody answers (HudQueryResult in u_800FDDE4 is the same helper).
static inline int QueryValue(int target, unsigned long hash) {
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41e, &m);
    return *(int*)&m.result;
}

// The message handler of characters. Messages nobody answers here give 0.
extern "C" int fn_800AB604(int msg, int* data) {
    Actor* actor = (Actor*)data[0];
    int id = OwnerId((Owner*)actor);
    int result;

    switch (msg) {
    case 0x414: {
        ActorUpdateMsg* m = (ActorUpdateMsg*)data;
        float dt = m->dt;

        dt *= 0.01f * fn_800BA84C(0xb);
        NeoAgentUpdate((AgentSlot*)m->actor, dt);
        m->actor->flags4C |= 0x400;
        return 1;
    }
    case 0xC06:
        if (data[3] == actor->id) {
            if (data[1] == 0x1B83833F) {
                fn_800BBCA8(actor);
                if (fn_8008DCDC(actor->unkD4, 0, 0, 0) & 0x10) {
                    if (actor->unk220 == 4) {
                        actor->unk220 = 0;
                    }
                    ConditionSetBit(actor->conditions, 0xd, 0);
                    if (HasCondition(actor->conditions, 0xc) != 0) {
                        ConditionSetBit(actor->conditions, 0xc, 0);
                        ConditionSetBit(actor->conditions, 0xe, 1);
                        fn_8008F4E8(actor->unkD4, 0);
                        fn_8008F378(actor->unkD4);
                        fn_8008F4EC(actor->unkD4, 0);
                    }
                }
            }
            if (data[1] == (int)0xEAC45581) {
                fn_80162610(actor, &actor->beh, 0xEAC45581);
            }
        }
        break;
    }

    int answer = fn_800C5210(id, msg, data);
    if (answer != 0) {
        return answer;
    }
    answer = fn_80084540(id, msg, data, &result);
    if (answer != 0) {
        return answer;
    }

    switch (msg) {
    case 0:
        return fn_800AF5D0(actor, (ActorDrawMsg*)data);
    case 0x3300: {
        Mtx34 mtx;

        ActorGetMatrix(&mtx, actor);
        mtx.m[2][3] += 0.9090909f * actor->box40[2];
        fn_8003E8DC(actor->lods[1].model, actor->box40, &mtx, data + 4);
        return 1;
    }
    case 9:
        return fn_800AEEDC(actor, data);
    case 1:
        return fn_800AEB68(actor, (OwnerHitMsg*)data);
    case 2: {
        ActorBoxHitMsg* m = (ActorBoxHitMsg*)data;

        if (HasCondition(actor->conditions, 2) != 0) {
            return 0;
        }
        if (HasCondition(actor->conditions, 3) != 0 && m->source != 0 &&
            (int)((unsigned long)m->source->id >> 24) == 0x13) {
            return 0;
        }
        if (HasCondition(actor->conditions, 0xa) == 0 && HasCondition(actor->conditions, 9) == 0) {
            Mtx34 mtx;
            Box bone;
            Box box;
            Mtx34* places = (Mtx34*)fn_8003A1F0(actor->model, actor->nodeF0, ModelAnimate(actor->model, 0, 0));

            ActorGetMatrix(&mtx, m->place);
            fn_8016D864(&box, m->box);
            for (int i = 0; i < actor->boneCount; i++) {
                ShortBoxToBox(&bone, &actor->boneBoxes[i]);
                if (ModelBoneHitBox(&box, &mtx, &bone, places) != 0) {
                    return 1;
                }
                places++;
            }
        }
        return 0;
    }
    case 3: {
        ActorSphereHitMsg* m = (ActorSphereHitMsg*)data;
        int hits;

        if (HasCondition(actor->conditions, 2) != 0) {
            hits = 0;
        } else if (HasCondition(actor->conditions, 3) != 0 && m->source != 0 &&
                   (int)((unsigned long)m->source->id >> 24) == 0x13) {
            hits = 0;
        } else if (HasCondition(actor->conditions, 2) != 0) {
            hits = 0;
        } else if (HasCondition(actor->conditions, 0xa) == 0 && HasCondition(actor->conditions, 9) == 0) {
            Box box;
            void* places = fn_8003A1F0(actor->model, actor->nodeF0, ModelAnimate(actor->model, 0, 0));

            fn_8016D864(&box, actor->box40);
            hits = fn_8002B11C(actor->model, &box, places, m->start, m->start->w, m->delta, m->flags, m->hits, m->max);
            if (hits != 0 && m->source != 0 && (int)((unsigned long)m->source->id >> 24) == 2) {
                ActorPlayAnim(actor->id, 0x778EF813, m->source->id);
            }
        } else {
            hits = 0;
        }
        return hits;
    }
    case 4: {
        ActorEllipsoidHitMsg* m = (ActorEllipsoidHitMsg*)data;
        int hits;

        if (HasCondition(actor->conditions, 0xa) == 0 && HasCondition(actor->conditions, 9) == 0) {
            Mtx34 mtx;
            Box box;
            void* places = fn_8003A1F0(actor->model, actor->nodeF0, ModelAnimate(actor->model, 0, 0));

            fn_8016D864(&box, actor->box40);
            ActorGetMatrix(&mtx, actor);
            hits = fn_8002D4E0(actor->model, &box, &mtx, places, m->start, m->axisX, m->axisY, m->axisZ, m->delta,
                               (m->flags | 0x20000000) & ~0x10000000, m->hits, m->max);
            if (hits != 0 && m->source != 0 && (int)((unsigned long)m->source->id >> 24) == 2) {
                ActorPlayAnim(actor->id, 0x778EF813, m->source->id);
            }
        } else {
            hits = 0;
        }
        return hits;
    }
    case 0x407:
        return fn_800AE0A8(actor, (ActorDamageMsg*)data);
    case 0x417: {
        float brightest = Max((float)data[7], (float)data[6]);

        GfxMarkPlayerLit(OwnerId((Owner*)actor), data[5], data[4] == (int)0xCDF0648E, brightest / 100.0f, 1.0f);
        return 1;
    }
    case 0x400: {
        Msg400* m = (Msg400*)data;

        m->ownerId = OwnerId((Owner*)actor);
        m->state = actor->health > 0.0f ? 1 : 0;
        m->f10 = 1.0f;
        m->f14 = 1.0f;
        m->flags = -1;
        m->unk1C = 0;
        return 1;
    }
    case 0x6705:
        data[1] = actor->unk8EC;
        return 1;
    case 0xC00:
        return fn_800AE994(actor, data);
    case 0xC01:
        return actor->unk8F8 != 0;
    case 0x404:
        *(Placement*)actor = *((ActorPlaceMsg*)data)->place;
        return 1;
    case 0x401: {
        float* f = (float*)data;

        f[5] = ((OwnerInfo*)actor->info)->maxHealth;
        f[4] = actor->health;
        f[7] = 0.0f;
        f[6] = 0.0f;
        return 1;
    }
    case 0x402:
    case 0x403: {
        ActorBoneMsg* m = (ActorBoneMsg*)data;

        Placement* places = (Placement*)fn_8003A3F0(actor->model, actor->nodeF0, ModelAnimate(actor->model, 0, 0));

        m->places = places;
        if (m->bone >= 0 && m->bone < actor->boneCount) {
            m->place = places[m->bone];
        } else {
            m->place = *(Placement*)actor;
        }
        return 1;
    }
    case 0x411:
    case 0x412: {
        ActorNodeMsg* m = (ActorNodeMsg*)data;
        int bones = ModelAnimate(actor->model, 0, 0);
        Placement* places = (Placement*)fn_8003A3F0(actor->model, actor->nodeF0, bones);
        int bone = *(unsigned char*)(bones + (m->node > 0 ? m->node : 0));

        m->places = places;
        m->bones = (unsigned char*)bones;
        if (bone != 0xFF && m->node != -1) {
            m->place = places[bone];
        } else {
            unsigned int boss = StrHash("VolksBoss");

            if (boss == (unsigned int)GameEvent(-1, actor->id)) {
                m->place = places[0];
            } else {
                m->place = *(Placement*)actor;
            }
        }
        return 1;
    }
    case 0x410:
        data[1] = actor->model;
        data[2] = actor->nodeF0;
        return 1;
    case 0x40A: {
        Msg40A* m = (Msg40A*)data;
        Msg400 info;

        info.actor = m->actor;
        info.ownerId = id;
        info.actor->handler(0x400, &info);
        if (ActorPlayAnim(id, StrHash("QUERY", m->anim), m->unk04) != 0) {
            return 1;
        }
        return 0;
    }
    case 0x409:
        return ActorPlayAnim(id, data[3], data[2]);
    case 0xC07: {
        ActorMoveMsg* m = (ActorMoveMsg*)data;
        ActorBoneMsg from;
        Mtx34 mtx;
        ActorActiveMsg off;
        IVec3 turned;
        IVec3 angles;

        if (fn_80212730(actor->id) != -1) {
            fn_8021284C(actor->id);
        }
        if (m->mode & 4) {
            from.bone = 0;
            if (SendMsg(m->from, 0x402, &from) == 0) {
                return 0;
            }
            fn_8009F190(&angles, &from.place);
            VecSwapXY2(&m->angles, &angles);
            m->pos.x = from.place.pos.x;
            m->pos.y = from.place.pos.y;
            m->pos.z = from.place.pos.z;
        }
        if (m->mode & 1) {
            actor->fpos.x = m->pos.x;
            actor->fpos.y = m->pos.y;
            actor->fpos.z = m->pos.z;
            actor->pos.x = m->pos.x;
            actor->pos.y = m->pos.y;
            actor->pos.z = m->pos.z;
        }
        if (m->mode & 2) {
            VecSwapXY(&turned, &m->angles);
            FixedToRad(&actor->angles, &turned);
            fn_8009F028(actor, &turned);
        }
        fn_800913EC(actor->unkD4, 1.0f, 0);
        ActorGetMatrix(&mtx, actor);
        AnimApply(actor->unkD4, (char*)actor->nodeF0, ModelAnimate(actor->model, (char*)actor->nodeF0, 1),
                  actor->boneCount);
        ActorPose* pose = (ActorPose*)actor->nodeF0;
        pose->offset.x = 0.0f;
        pose->offset.y = 0.0f;
        pose->offset.z = 0.0f;
        ModelSetMatrix(actor->model, &mtx, (char*)actor->nodeF0);
        actor->unk918 = -999999.0f;

        int active = ActorIsActive(actor);
        ActorRelinkOwners(actor);
        if (active == 0) {
            off.active = 0;
            SendMsg(actor->id, 0xC00, &off);
        }
        return 1;
    }
    case 0xC02:
        ModelNodeSetup(actor->model, data[1], data[2], data[3]);
        return 1;
    case 0xC04:
    case 0xC0D: {
        ActorAnimMsg* m = (ActorAnimMsg*)data;

        if (actor->unkD4 == -1) {
            actor->unkD4 = fn_80090EA4(OwnerId((Owner*)actor), actor->model);
            if (actor->unkD4 == -1) {
                return 0;
            }
        }
        if (HasCondition(actor->conditions, 0xc) != 0) {
            ConditionSetBit(actor->conditions, 0xc, 0);
            ConditionSetBit(actor->conditions, 0xe, 1);
            fn_8008F4E8(actor->unkD4, 0);
            fn_8008F378(actor->unkD4);
            fn_8008F4EC(actor->unkD4, 0);
            fn_8008F230(actor->unkD4, 0, 1, fn_800BA84C(0xa));
        } else {
            fn_8008F230(actor->unkD4, 0, 1, fn_800BA84C(0xa));
        }
        actor->unk220 = 4;
        ConditionSetBit(actor->conditions, 0xc, 0);
        ConditionSetBit(actor->conditions, 0xd, 1);
        int speed = m->speed != 0 ? m->speed : 0x1000;
        fn_80090778(actor->unkD4, 0, m->anim, m->unk0C, m->unk14, m->unk18, speed / 4096.0f);
        actor->unk13C = 0.0f;
        return 1;
    }
    case 0xC09: {
        ActorAnimMsg* m = (ActorAnimMsg*)data;

        if (HasCondition(actor->conditions, 0xc) == 0) {
            ConditionSetBit(actor->conditions, 0xe, 1);
            fn_8008F230(actor->unkD4, 0, 1, 0.0f);
        } else {
            fn_8008F230(actor->unkD4, 0, 1, fn_800BA84C(0xa));
        }
        actor->unk220 = 4;
        ConditionSetBit(actor->conditions, 0xd, 1);
        int speed = m->speed != 0 ? m->speed : 0x1000;
        fn_80090778(actor->unkD4, 0, m->anim, m->unk0C, m->unk14, m->unk18, speed / 4096.0f);
        RangeResetPending(actor->conditions);
        ConditionSetBit(actor->conditions, 0xc, 1);
        ConditionSetBit(actor->conditions, 0xd, 1);
        actor->unk13C = 0.0f;
        fn_800913EC(actor->unkD4, 0.0f, 0);
        return 1;
    }
    case 0xC05:
        if (actor->unk220 == 4) {
            actor->unk220 = 0;
        }
        fn_800902F0(actor->unkD4);
        ConditionSetBit(actor->conditions, 0xc, 0);
        ConditionSetBit(actor->conditions, 0xd, 0);
        return 1;
    case 0xC0C: {
        ActorBlendMsg* m = (ActorBlendMsg*)data;

        fn_8008F230(actor->unkD4, m->unk08, m->unk0C, m->time);
        fn_800BA878(0xa, (int)m->time);
        return 1;
    }
    case 0x3001:
        if (actor->flags4C & 1) {
            IVec3 up;
            IVec3 forward;
            IVec3 side;

            AnimTrackAnimate(OwnerId((Owner*)actor), actor->model, actor->boneCount, (void*)actor->nodeF0);
            PlacementToMatrix((Mtx34*)actor, (PlaceF*)fn_8003A1F0(actor->model, actor->nodeF0,
                                                                 ModelAnimate(actor->model, 0, 0)));
            actor->flags4C &= ~1;
            up.x = 0;
            up.y = 0;
            up.z = 0x1000;
            forward.x = ((int*)actor)[3];
            forward.y = ((int*)actor)[4];
            forward.z = ((int*)actor)[5];
            ICross(&side, &forward, &up);
            fn_800E0CB8(&side, &side);
            ICross(&forward, &up, &side);
            fn_800E0CB8(&forward, &forward);
            Mtx3SetRow((int*)actor, &side.x, 0);
            Mtx3SetRow((int*)actor, &forward.x, 1);
            Mtx3SetRow((int*)actor, &up.x, 2);
        }
        fn_80084540(id, msg, data, &result);
        return 1;
    case 0x300B:
        actor->flags4C &= ~1;
        fn_80084540(id, msg, data, &result);
        return 1;
    case 0x3000:
        fn_80084540(id, msg, data, &result);
        actor->flags4C |= 1;
        if (actor->unkD4 == -1) {
            actor->unkD4 = fn_80090EA4(OwnerId((Owner*)actor), actor->model);
            if (actor->unkD4 == -1) {
                return 0;
            }
        } else {
            fn_80090390(actor->unkD4, 0);
        }
        if (ActorFn80022FD8(actor) == 0) {
            ActorFn800231A8(actor);
        }
        return 1;
    case 0x1800:
        return fn_800C725C(actor, data);
    case 0x1804:
        return fn_800C7178(actor, data);
    case 0x1801:
        return fn_800C702C(actor, data);
    case 0x1805:
        return fn_800C6F84(actor, data);
    case 0x180A:
        return MemFlagIsSet(actor->conditions, 5) != 0 ? 0x9178C4CB : 0x0026C74C;
    case 0x180B:
        if (data[1] == (int)0x9178C4CB) {
            ConditionUpdateBit(actor->conditions, 5, 1);
            fn_800B35D0(actor);
        } else {
            ConditionUpdateBit(actor->conditions, 5, 0);
        }
        return 1;
    case 0x2400:
        SoundSetPlay((SoundSet*)actor->sounds, data[2], data[1], &actor->fpos);
        return 1;
    case 0x2401:
        SoundSetStop((SoundSet*)actor->sounds, data[2]);
        return 1;
    case 0xC17:
        data[1] = MemFlagIsSet(actor->conditions, 0xa) != 0;
        return 1;
    case 0xC16:
        ConditionUpdateBit(actor->conditions, 0xa, data[1]);
        return 1;
    case 0x7100:
        return AINeoAgentSaveWrite((NeoAgentStream*)data);
    case 0x7101:
        return AINeoAgentSaveLoad((NeoAgentStream*)data);
    case 0xC14: {
        Actor* target = (Actor*)data[0];

        switch (data[3]) {
        case 0x6C345908:
            fn_800A3210(target);
            return 1;
        case 0x672F35C2:
            if (target->trail != 0 && ExtraGetId((ExtraHolder*)target->trail) != 0) {
                ExtraTrailRelease((ExtraHolder*)target->trail);
            }
            target->flags4C |= 0x20000;
            break;
        case 0x39CB0CB0:
            target->flags4C &= ~0x20000;
            target->unk918 = -999999.0f;
            fn_8001ED98(&target->pos, (int)target->unk900, fn_800B14F8, target, 0);
            break;
        }
        return 0;
    }
    case 0x41E:
        return fn_800B0E68((OwnerQuery*)data);
    case 0x41D:
        return fn_800B0190((OwnerQuery*)data);
    case 0x421: {
        ActorBoundsMsg* m = (ActorBoundsMsg*)data;
        Actor* target = m->actor;
        Mtx34 mtx;
        void* pose = fn_8003A1F0(target->model, target->nodeF0, ModelAnimate(target->model, 0, 0));

        ActorGetMatrix(&mtx, target);
        int* boxA = m->boxA;
        int* boxB = m->boxB;
        fn_80039958(target->model, &mtx, pose, boxA, boxB);
        if ((unsigned int)target->nodeF0 == 0) {
            m->boxA[0] = -0x20;
            m->boxA[1] = -0x20;
            m->boxA[2] = -0x20;
            m->boxA[3] = 0x20;
            m->boxA[4] = 0x20;
            m->boxA[5] = 0x20;
            m->boxB[0] = -0x20;
            m->boxB[1] = -0x20;
            m->boxB[2] = -0x20;
            m->boxB[3] = 0x20;
            m->boxB[4] = 0x20;
            m->boxB[5] = 0x20;
        }
        return 1;
    }
    case 0xC03:
        return ConditionUpdateBit(actor->conditions, 0x11, data[1] == 0);
    case 5:
        return 1;
    case 6:
        return fn_800ADEA4(actor, data);
    case 0x40D:
        switch (data[1]) {
        case 1:
            actor->unk8F8 = 3;
            actor->unk288 = 0;
            break;
        case 0:
            actor->unk8F8 = 1;
            break;
        default:
            return 0;
        }
        return 1;
    case 0x415: {
        Actor* child = (Actor*)data[0];

        if (data[1] != -1) {
            if (data[3] != 0) {
                return fn_802127A0(child->id, data[1], data[2], data + 4, 1, 0, 0);
            }
            return fn_80212814(child->id, data[1], data[2], 1, 0, 0);
        }
        return fn_8021284C(child->id);
    }
    case 0xC15: {
        ActorColorMsg* m = (ActorColorMsg*)data;

        if (m->node != -1) {
            fn_80037EC0(actor->model, m->node, m->mode, m->r, m->g, m->b, m->a);
        } else {
            fn_800381F8(actor->model, m->mode, m->r, m->g, m->b, m->a);
        }
        return 1;
    }
    case 0x7203:
        ActorRefreshHostState(actor, data[1]);
        return 1;
    case 0x41A:
        data[1] = actor->unk608;
        return 1;
    case 0x6706: {
        int items = QueryValue(actor->id, 0x2DA8293C);

        Fn800F840C(items, Fn800F8A98(data[1]), data[2]);
        return 1;
    }
    case 0x6707: {
        int items = QueryValue(actor->id, 0x2DA8293C);

        fn_800F825C(items, Fn800F8A98(data[1]), data[2]);
        return 1;
    }
    case 0x180E: {
        Msg400 info;

        if (SendMsg(data[2], 0x400, &info) != 0 && info.actor != 0) {
            float fov;
            float range;
            Vec3 pos;

            if (MemFlagIsSet(actor->conditions, 0x1b) != 0) {
                range = 3500.0f;
                fov = 60.0f;
            } else {
                range = 350000.0f;
                fov = ((OwnerInfo*)actor->info)->fov;
            }
            pos.x = info.actor->pos.x;
            pos.y = info.actor->pos.y;
            pos.z = info.actor->pos.z;
            if (FollowLineCheck(actor, info.actor) != 0 && fabsf(ActorAngleToPos(actor, &pos)) < fov &&
                OwnerValue((Owner*)actor, (void*)info.actor) < range) {
                data[3] = 1;
            } else {
                data[3] = 0;
            }
            return 1;
        }
        return 0;
    }
    case 0x413: {
        Mtx34 mtx;

        *(Placement*)actor = *((ActorPlaceMsg*)data)->place;
        actor->fpos.x = actor->pos.x;
        actor->fpos.y = actor->pos.y;
        actor->fpos.z = actor->pos.z;
        ActorGetMatrix(&mtx, actor);
        MtxGetEuler(&actor->angles, &mtx);
        fn_800913EC(actor->unkD4, 1.0f, 0);
        ActorGetMatrix(&mtx, actor);
        AnimApply(actor->unkD4, (char*)actor->nodeF0, ModelAnimate(actor->model, (char*)actor->nodeF0, 1),
                  actor->boneCount);
        ActorPose* pose = (ActorPose*)actor->nodeF0;
        pose->offset.x = 0.0f;
        pose->offset.y = 0.0f;
        pose->offset.z = 0.0f;
        ModelSetMatrix(actor->model, &mtx, (char*)actor->nodeF0);

        int active = ActorIsActive(actor);
        ActorRelinkOwners(actor);
        if (active == 0) {
            ActorActiveMsg off;

            off.active = 0;
            SendMsg(actor->id, 0xC00, &off);
        }
        return 1;
    }
    case 0x419:
        data[1] = (int)actor->info;
        return 1;
    case 0x180C:
        if (actor->hold != 0 && actor->hold->unkBC != -1) {
            data[1] = actor->hold->unkBC;
            return 1;
        }
        return 0;
    case 0x418:
    case 0xC08:
    case 0x180D:
        break;
    }
    return 0;
}

extern "C" int fn_8008EBE0(int anim, int index);
extern "C" void fn_8028BF80(String* s, const char* format, ...);
extern "C" void fn_8028C188(Buffer* b, char* data, int len);
extern "C" void fn_8028C258(Buffer* b, const char* text);
extern "C" String fn_801BD74C(unsigned long type);
extern "C" String fn_801BE974(unsigned long hash);
extern "C" void* fn_800EB21C(int id);
extern "C" int fn_800F7D28(int items, int item);
extern "C" int fn_800AFD48(Actor* actor, int* out, int coarser);
extern "C" int fn_800B26B8(Actor* actor);
extern "C" int fn_8016F47C(int handle);
String BehName(unsigned long id);
const char* TalkName(int kind);
void* OLTFindValueByKey(unsigned long table, unsigned long key);

// Appends a text to a buffer. Retail destroys the temporaries of `a + "\n"` only after the fn_8028C188 call in
// fn_800AD314, so the call takes the sum inside one full expression: an inline with a String reference.
static inline void BufferAppend(Buffer* b, const String& s) {
    fn_8028C188(b, s.mData, s.mLength);
}

// The weapon data fn_800EB21C returns, as far as it is read here.
struct ActorWeaponDef {
    int unk00;       // 0x00
    int ammo;        // 0x04: item that counts the shots left
};

// Debug text of a character (query 0xAD8576FA): appends one block per debug switch that is on.
extern "C" int fn_800AD314(Actor* actor, Msg41E* msg) {
    Buffer* out = &msg->result;
    int i;
    String text;

    if (fn_800BA7FC(0) != 0) {
        fn_8028BF80(&text, "%d / %d\n", (int)actor->health, ((OwnerInfo*)actor->info)->maxHealth);
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(1) != 0) {
        BufferAppend(out, fn_801BD74C(actor->type) + "\n");
    }
    if (fn_800BA7FC(2) != 0) {
        if (actor->typeHandler != 0) {
            actor->typeHandler(0x41e, msg);
        }
    }
    if (fn_800BA7FC(3) != 0) {
        BufferAppend(out, fn_801BE974(actor->behType) + "\n");
    }
    if (fn_800BA7FC(4) != 0) {
        fn_8028BF80(&text, "Anim: %i, %i, %i\n", fn_8008EBE0(actor->unkD4, 0), fn_8008EBE0(actor->unkD4, 1),
                    fn_8008EBE0(actor->unkD4, 2));
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(5) != 0) {
        if (actor->behHandler != 0) {
            actor->behHandler(0x41e, msg);
        }
    }
    if (fn_800BA7FC(6) != 0) {
        BufferAppend(out, BehName(((OwnerInfo*)actor->info)->behName) + "\n");
    }
    if (fn_800BA7FC(7) != 0) {
        WeaponStateNames states = sWeaponStateNames;

        fn_8028C258(out, "Weapon: ");
        fn_8028C258(out, states.names[actor->beh.state]);
        fn_8028C258(out, "\n");
    }
    if (fn_800BA7FC(8) != 0) {
        ActorWeaponDef* weapon = (ActorWeaponDef*)fn_800EB21C(actor->unk8F0);

        fn_8028BF80(&text, "Ammo Count: %d\n", fn_800F7D28(actor->unk8EC, weapon->ammo));
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(0xa) != 0) {
        fn_8028C258(out, "Script Controlled: ");
        fn_8028C258(out, MemFlagIsSet(actor->conditions, 5) != 0 ? "Yes" : "No");
        fn_8028C258(out, "\n");
    }
    if (fn_800BA7FC(0xb) != 0) {
        if ((actor->slots[1].flags & 1) && (actor->slots[1].flags & 0x10)) {
            fn_8028BF80(&text, "Attack: %08x\n", actor->slots[1].target);
            BufferAppend(out, text);
        }
        if (actor->unk220 == 2 && actor->script != 0) {
            fn_8028BF80(&text, "Script: %08x\n", actor->script->id);
            BufferAppend(out, text);
        }
    }
    if (fn_800BA7FC(0xc) != 0) {
        fn_8028C258(out, "Team: ");
        if (actor->team == 0x8CD18EE1) {
            fn_8028C258(out, "Player\n");
        } else if (actor->team == 0x03F0D768) {
            fn_8028C258(out, "Enemy\n");
        } else {
            fn_8028BF80(&text, "0x%08x\n", actor->team);
            BufferAppend(out, text);
        }
    }
    if (fn_800BA7FC(0x14) != 0) {
        int lod;

        fn_8028BF80(&text, "LOD: %d (%d)\n", lod, (unsigned short)fn_800AFD48(actor, &lod, 0));
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(0xd) != 0) {
        for (i = 0; i < 4; i++) {
            int state = actor->slots[i].alert;

            if (actor->slots[i].flags & 1) {
                if (i == fn_800B26B8(actor)) {
                    fn_8028C258(out, "* ");
                }
                fn_8028C258(out, i == 0   ? "Script: "
                                 : i == 1 ? "Damage: "
                                 : i == 2 ? "Vision: "
                                 : i == 3 ? "Sound: "
                                          : "ERROR: ");
                fn_8028BF80(&text, "%02X.%03X ", (unsigned long)actor->slots[i].target >> 24,
                            actor->slots[i].target & 0xFFFFFF);
                BufferAppend(out, text);
                fn_8028C258(out, state == 0   ? "Panic"
                                 : state == 1 ? "Threatened"
                                 : state == 2 ? "Alarmed"
                                 : state == 3 ? "Suspicious"
                                 : state == 4 ? "Normal"
                                          : "ERROR ");
                if (actor->slots[i].flags & 2) {
                    fn_8028C258(out, "New ");
                }
                if (actor->slots[i].flags & 4) {
                    fn_8028C258(out, "Ghosted ");
                }
                if (actor->slots[i].flags & 8) {
                    fn_8028C258(out, "Spirit ");
                }
                fn_8028C258(out, "\n");
            }
        }
    }
    if (fn_800BA7FC(0xe) != 0) {
        for (i = 0; i < 4; i++) {
            if (actor->opinions[i].target != -1) {
                int state = actor->opinions[i].state;

                fn_8028BF80(&text, "0x%08x\t%s\n", actor->opinions[i].target,
                            state == 0   ? "Panic"
                            : state == 1 ? "Threatened"
                            : state == 2 ? "Alarmed"
                            : state == 3 ? "Suspicious"
                            : state == 4 ? "Normal"
                                     : "ERROR ");
                BufferAppend(out, text);
            }
        }
    }
    if (fn_800BA7FC(0xf) != 0) {
        if (actor->unk626 > 0 && fn_8016F47C(actor->speech) == 1) {
            fn_8028BF80(&text, "%s %i\n", TalkName(actor->talkKind), actor->unk626);
            BufferAppend(out, text);
        } else {
            actor->unk626 = -1;
        }
    }
    if (fn_800BA7FC(0x10) != 0) {
        fn_8028BF80(&text, "Speech Set: %i\n", actor->speechSet);
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(0x11) != 0) {
        fn_8028BF80(&text,
                    "Aggression: %0.2f\nIntelligence: %0.2f\nFocus: %0.2f\nAsshole Level: %0.2f\n"
                    "Aim Deviation: %0.2f\nDamage Multiplier: %0.2f\nHeadshot Percent: %0.2f\nAim Deviation: %d\n",
                    actor->aggression, actor->intelligence, actor->focus, actor->assholeLevel, actor->aimDeviation,
                    actor->damageMultiplier, actor->headshotPercent, actor->aimDeviationInt);
        BufferAppend(out, text);
    }
    if (fn_800BA7FC(0x12) != 0) {
        if (HasCondition(actor->conditions, 0x28) != 0) {
            fn_8028C258(&msg->result, "Fixing Small Circle\n");
        } else if (HasCondition(actor->conditions, 0x27) != 0) {
            fn_8028C258(&msg->result, "Fixing Big Circle\n");
        } else {
            fn_8028C258(&msg->result, "Not Fixing\n");
        }
        if (MemFlagIsSet(actor->conditions, 0x17) != 0) {
            fn_8028C258(&msg->result, "Strafe: On\n");
        } else {
            fn_8028C258(&msg->result, "Strafe: Off\n");
        }
        if (HasCondition(actor->conditions, 0) != 0) {
            fn_8028C258(&msg->result, "Anim Motion: On\n");
        } else {
            fn_8028C258(&msg->result, "Anim Motion: Off\n");
        }
        if (MemFlagIsSet(actor->conditions, 4) != 0) {
            fn_8028C258(&msg->result, "Face Target: On\n");
        } else {
            fn_8028C258(&msg->result, "Face Target: Off\n");
        }
    }
    if (fn_800BA7FC(0x13) != 0) {
        BufferAppend(&msg->result, String((const char*)OLTFindValueByKey(0xC0A77187, ((OwnerInfo*)actor->info)->type)) + "\n");
    }
    return 1;
}


extern "C" int fn_802A1D04(void);
extern "C" void fn_800A1860(unsigned long bank, unsigned long anim);
extern "C" int fn_8008E964(int anim);
extern "C" void fn_80162610(void* owner, void* beh, int state);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void AnimBankUnref(unsigned long bank, unsigned long anim);
void ExtraTrailHide(ExtraHolder* holder, int hide);

// Loads (or releases) the models and animations of a character's type.
extern "C" int fn_800ADEA4(Actor* owner, int* data) {
    int alt = fn_802A1D04() != 0;

    if (owner->info != 0) {
        short ids[11];
        short* id = ids;
        int count = 0;
        int i;

        for (i = 0; i < 11; i++) {
            if ((i != 3 || alt) && (i != 0 || HasCondition(owner->conditions, 0x1f) != 0)) {
                int model = ((OwnerInfo*)owner->info)->parts[i].model;

                if (model >= 0) {
                    *id++ = model;
                    count++;
                }
            }
        }

        if (data[1] != 0) {
            ModelLoadIds(ids, count);
            fn_800A1860(((OwnerInfo*)owner->info)->bank, ((OwnerInfo*)owner->info)->anim);
            if (alt) {
                fn_800A1860(((OwnerInfo*)owner->info)->bank, ((OwnerInfo*)owner->info)->animAlt);
            }
            if (((OwnerInfo*)owner->info)->extraModel != 0) {
                short extra = (int)AssetFind(0x87de5e6a, ((OwnerInfo*)owner->info)->extraModel);
                ModelLoadIds(&extra, 1);
            }
            if (fn_8008E964(owner->unkD4) == 0) {
                ConditionSetBit(owner->conditions, 0x1c, 1);
            }
            fn_80162610(owner, &owner->beh, 0xF26951B8);
        } else {
            ModelFreeIds(ids, count);
            AnimBankUnref(((OwnerInfo*)owner->info)->bank, ((OwnerInfo*)owner->info)->anim);
            if (alt) {
                AnimBankUnref(((OwnerInfo*)owner->info)->bank, ((OwnerInfo*)owner->info)->animAlt);
            }
            if (((OwnerInfo*)owner->info)->extraModel != 0) {
                short extra = (int)AssetFind(0x87de5e6a, ((OwnerInfo*)owner->info)->extraModel);
                ModelFreeIds(&extra, 1);
            }
            ConditionSetBit(owner->conditions, 0x1c, 0);
            ConditionSetBit(owner->conditions, 0x1d, 0);
            fn_80162610(owner, &owner->beh, 0x0CAE7B51);
        }
    }
    if (owner->trail != 0) {
        ExtraTrailHide((ExtraHolder*)owner->trail, data[1]);
    }
    return 1;
}

// Message 0x407 (damage); same layout as u_80181644's DamageMsg.
struct ActorDamageMsg {
    int unk00;       // 0x00
    int unk04;       // 0x04
    int owner;       // 0x08: handle of the attacker
    float amount;    // 0x0C
    float share;     // 0x10: replaces the amount, as a part of the health, for one damage type
    int hash;        // 0x14: name hash of the damage type
    IVec3 pos;       // 0x18
    IVec3 normal;    // 0x24
    IVec3 dir;       // 0x30
    int material;    // 0x3C
    int unk40;       // 0x40
    int bone;        // 0x44
    int surface;     // 0x48
    float force;     // 0x4C
    float unk50;     // 0x50
    int unk54;       // 0x54
    int result;      // 0x58
};

// Payload of the global message 0x1502 (drops a pickup).
struct PickupDropMsg {
    int unk00;       // 0x00
    int model;       // 0x04
    IVec3 unk08;     // 0x08
    IVec3 unk14;     // 0x14
    Vec3 pos;        // 0x20
};

// Payload of message 0xC14: who did it, to whom, and the name hash of the event.
struct ActorEventMsg {
    int unk00;       // 0x00
    int from;        // 0x04
    int to;          // 0x08
    int hash;        // 0x0C
};

struct ExtraMsg;

Actor* GetPlayer(void);
int ActorAnimState(int id, unsigned long anim);
int ActorPlayAnim(int id, unsigned long anim, int flags);
int ExtraGetId(ExtraHolder* holder);
void ExtraTrailAttach(ExtraHolder* holder);
void ExtraTrailApply(ExtraHolder* holder, ExtraMsg* msg);
void TalkPlay(void* owner, int kind);
extern "C" int fn_8020B97C(Actor* actor);
extern "C" void fn_800B1AB8(float time, Actor* owner, int slotIndex, int anim);
extern "C" void fn_800B20B8(Actor* owner, int handle);
extern "C" void fn_800B35D0(Actor* owner);
extern "C" void fn_80090390(int anim, int value);
extern "C" void fn_80116E30(Actor* owner);
extern "C" int fn_80212730(int id);
extern "C" void fn_801D55CC(void* effect);
extern "C" int fn_800F81EC(int items);
extern "C" int fn_800F8130(int items, int index);
extern "C" int fn_800F7A90(int item);
extern "C" int fn_800F8AF4(int item);
extern "C" int fn_800F7D28(int items, int item);
extern "C" void fn_800F825C(int items, int item, int count);

// Damage (message 0x407): works out the amount, takes it from the character's health and starts the death or
// the reaction to the attacker.
extern "C" int fn_800AE0A8(Actor* owner, ActorDamageMsg* msg) {
    int item;
    int items;
    int i;

    if (msg->hash == (int)0xA349664A || msg->hash == 0x11A6B) {
        return 1;
    }
    if (msg->hash == 0x672F35C2) {
        fn_800B35D0(owner);
        ConditionUpdateBit(owner->conditions, 5, 0);
        ConditionUpdateBit(owner->conditions, 0xb, 0);
        return 1;
    }
    if (owner->team != 0 && MemFlagIsSet(owner->conditions, 0x2b) == 0 && msg->owner != owner->id) {
        int team;
        int ok = QueryGet(&team, msg->owner, 0x00273A5D);

        if (ok != 0 && team == owner->team) {
            return 1;
        }
    }
    if (msg->hash == 0x0253F063) {
        int target;

        QueryGet(&target, msg->owner, 0x7C18FE9E);
        if (target == owner->id) {
            return 1;
        }
        if (owner->team != 0) {
            int team;
            int ok = QueryGet(&team, target, 0x00273A5D);

            if (ok != 0 && team == owner->team) {
                return 1;
            }
        }
        if ((owner->slots[1].flags & 1) && !(owner->slots[1].flags & 4) &&
            (int)((unsigned long)owner->slots[1].target >> 24) == 2 && (int)((unsigned long)target >> 24) != 2) {
            return 1;
        }
        owner->slots[1].state = 2;
        owner->slots[1].target = target;
        owner->slots[1].timer = 1001.0f;
        owner->slots[1].flags = 0;
        owner->slots[1].flags |= 2;
        owner->slots[1].flags |= 1;
        owner->slots[1].alert = 1;
        fn_800B1AB8(-1.0f, owner, 1, 1);
        return 1;
    }
    if (fn_802A1D04() == 0 && fn_8020B97C(GetPlayer()) != 0) {
        return 1;
    }
    if (msg->hash == (int)0xB9FC42F5 && MemFlagIsSet(owner->conditions, 0x2c) != 0) {
        if ((MemFlagIsSet(owner->conditions, 0x2d) != 0 && (int)((unsigned long)msg->owner >> 24) == 2) ||
            (MemFlagIsSet(owner->conditions, 0x2e) != 0 && (int)((unsigned long)msg->owner >> 24) != 2)) {
            msg->amount = Max(msg->share * owner->health, 0.1f * ((OwnerInfo*)owner->info)->maxHealth);
        } else {
            msg->amount = Max(msg->share * owner->health, 0.4f * ((OwnerInfo*)owner->info)->maxHealth);
        }
    }
    msg->amount *= 0.01f * fn_800BA84C(6);
    if (ActorAnimState(owner->id, 0x51979712) == 1) {
        int percent = ActorPlayAnim(owner->id, 0x51979712, msg->owner);

        msg->amount *= 0.01f * percent;
    }
    if (MemFlagIsSet(owner->conditions, 0xa) != 0) {
        msg->amount = Min(msg->amount, owner->health - 1.0f);
    }

    float before = owner->health;

    owner->health = before - msg->amount;
    owner->hitBone = msg->bone;

    owner->health = Min((int)owner->health, ((OwnerInfo*)owner->info)->maxHealth);

    if (owner->health <= 0.0f) {
        if (fn_802A1D04() == 0 && owner->hold != 0 && owner->hold->unkBC != -1) {
            Msg400 info;

            if (SendMsg(owner->hold->unkBC, 0x401, &info) != 0 && info.actor != 0) {
                ActorDamageMsg copy;
                int target = owner->hold->unkBC;

                fn_80116E30(owner);
                memcpy(&copy, msg, sizeof(copy));
                copy.amount = 1.0f + info.f10;
                SendMsg(target, 0x407, &copy);
            }
        } else {
            if (owner->trail != 0 && fn_80212730(owner->id) == -1 && ExtraGetId((ExtraHolder*)owner->trail) == 0) {
                ExtraTrailAttach((ExtraHolder*)owner->trail);
                if (owner->unk5F4 != 0) {
                    fn_801D55CC(owner->unk5F4);
                    owner->unk5F4 = 0;
                }
            }
            if (owner->unk8F8 != 4 && owner->unk8F8 != 6 && HasCondition(owner->conditions, 9) == 0 &&
                HasCondition(owner->conditions, 0xa) == 0) {
                PickupDropMsg drop;

                if (HasCondition(owner->conditions, 0xc) != 0) {
                    ConditionSetBit(owner->conditions, 0xc, 0);
                    fn_80090390(owner->unkD4, 0);
                }
                ConditionSetBit(owner->conditions, 9, 1);
                if (msg->hash == 0x6CA5F172) {
                    ConditionSetBit(owner->conditions, 0xf, 1);
                }
                QueryGet(&items, owner->id, 0x2DA8293C);
                i = fn_800F81EC(items) - 1;
                drop.pos.x = owner->pos.x;
                drop.pos.y = owner->pos.y;
                drop.pos.z = owner->pos.z;
                for (; i >= 0; i--) {
                    item = fn_800F8130(items, i);
                    int type = fn_800F7A90(item);

                    if (type == (int)0x8CA7FE7C || type == 0x1EB6CE) {
                        drop.unk00 = 0;
                        drop.model = fn_800F8AF4(item);
                        drop.unk08.x = 0;
                        drop.unk14.x = 0;
                        drop.unk08.y = 0;
                        drop.unk14.y = 0;
                        drop.unk08.z = 0;
                        drop.unk14.z = 0;
                        SendMsg(0x55000000, 0x1502, &drop);
                        fn_800F825C(items, item, fn_800F7D28(items, item));
                    }
                }
            }
        }
    }
    if (msg->hash != 0x6CA5F172) {
        if (owner->health > 0.0f && HasCondition(owner->conditions, 0x20) == 0) {
            ConditionSetBit(owner->conditions, 4, 1);
            ConditionUpdateBit(owner->conditions, 0x24, 1);
        } else if (before > 0.0f) {
            int id = owner->id;
            int from = msg->owner;

            if (id != -1) {
                ActorEventMsg event;

                event.to = id;
                event.hash = 0x001FF464;
                event.from = from;
                SendMsg(id, 0xc14, &event);
            }
        }
        fn_800B20B8(owner, msg->owner);
        TalkPlay((void*)owner->id, 7);
        if (owner->trail != 0 && msg->hash != (int)0xC8759B80) {
            ExtraTrailApply((ExtraHolder*)owner->trail, (ExtraMsg*)msg);
        }
    }
    return 1;
}

Actor* ActorGet(int index);
int ActorCount();
void ActorFn80022D98(Actor* actor, int a);
int ExtraGetId(ExtraHolder* holder);
void ExtraTrailRelease(ExtraHolder* holder);
int NeoAgentUpdate(AgentSlot* agent, float dt);
extern "C" void fn_801D550C(void* effect);
extern "C" void fn_801D556C(void* effect);

// Switches the character's state (data[1]); switching to state 1 is refused while another actor owns it.
extern "C" int fn_800AE994(Actor* owner, int* data) {
    if (data[1] != 0 && fn_802A1D04() != 3) {
        for (int i = 0; i < ActorCount(); i++) {
            int handle = ActorGet(i)->id;
            int host;
            int ok = QueryGet(&host, handle, 0x6C47D293);

            if (ok != 0 && host == owner->id) {
                return 1;
            }
        }
    }
    if (owner->unk8F8 == 4 || owner->unk8F8 == 6) {
        if (data[1] == 0) {
            owner->unk8F8 = 6;
            owner->unk8FC = 999999.0f;
            ActorFn80022D98(owner, 0);
            if (owner->trail != 0 && ExtraGetId((ExtraHolder*)owner->trail) != 0) {
                ExtraTrailRelease((ExtraHolder*)owner->trail);
            }
        }
        return 1;
    }
    if (owner->unk5F4 != 0) {
        if (data[1] != 0) {
            fn_801D556C(owner->unk5F4);
        } else {
            fn_801D550C(owner->unk5F4);
        }
    }
    ActorFn80022D98(owner, data[1]);
    owner->unk8F8 = data[1];
    if (data[1] == 1) {
        int type = ((OwnerInfo*)owner->info)->type;

        if (type == 0x17C92EB2 || type == 0xD06B7DCC || type == 0x23D7F0F0 || type == 0x956698C2) {
            NeoAgentUpdate((AgentSlot*)owner, 1.0f);
        }
    }
    return 1;
}

// The "something was hit" message: the segment that hit and, filled in here, where it hit.
struct OwnerHitMsg {
    int unk00;              // 0x00
    int* segment;           // 0x04: start and end point as integers
    unsigned long flags;    // 0x08
    unsigned int unk0C;     // 0x0C
    int unk10;              // 0x10
    int bone;               // 0x14
    int unk18;              // 0x18
    int model;              // 0x1C
    Actor* source;          // 0x20
    char pad24[0xC];        // 0x24
    IVec3 pos;              // 0x30
    IVec3 normal;           // 0x3C: 4.12 fixed point
};

SBox* ModelBoneBoxes(int model);
int fn_8003A1F0(int model, char* name, int anim);
extern "C" int fn_800331F8(Vec3* start, Vec3* end, Box* bonePos, void* mtx, Vec3* pos, Vec3* nrm, float* t);
int ModelBoneHitNearest(int start, int end, int model, int place, int* bone, Vec3* pos, Vec3* nrm,
                        unsigned int* unk);

extern "C" int fn_800AEB68(Actor* owner, OwnerHitMsg* msg) {
    if ((msg->flags & 0x08000000) && owner->type != 0x276198) {
        return 0;
    }
    if (HasCondition(owner->conditions, 2) != 0) {
        return 0;
    }
    if (HasCondition(owner->conditions, 3) != 0) {
        Actor* source = msg->source;

        if (source != 0 && (int)((unsigned long)source->id >> 24) == 0x13) {
            return 0;
        }
    }
    msg->model = owner->model;
    if (msg->flags & 0x20000000) {
        return 1;
    }

    int place;
    unsigned char* bones = (unsigned char*)ModelAnimate(owner->model, 0, 0);

    place = fn_8003A1F0(owner->model, (char*)owner->nodeF0, (int)bones);
    Box bonePos;
    Vec3 start;
    Vec3 end;
    Vec3 hitPos;
    Vec3 hitNrm;
    Vec3 pos;
    Vec3 nrm;
    unsigned int unk;
    float t;

    start.x = msg->segment[0];
    start.y = msg->segment[1];
    start.z = msg->segment[2];
    end.x = msg->segment[3];
    end.y = msg->segment[4];
    end.z = msg->segment[5];
    unk = msg->unk0C;

    int root = (int)AssetFind(0xf1754bf2, 0x21c5e0);
    if (bones[root] != 0xFF) {
        ShortBoxToBox(&bonePos, ModelBoneBoxes(owner->model) + bones[root]);
        if (fn_800331F8(&start, &end, &bonePos, (void*)(place + bones[root] * 0x30), &pos, &nrm, &t) != 0) {
            msg->pos.x = pos.x;
            msg->pos.y = pos.y;
            msg->pos.z = pos.z;
            msg->normal.x = 4096.0f * nrm.x;
            msg->normal.y = 4096.0f * nrm.y;
            msg->normal.z = 4096.0f * nrm.z;
            msg->bone = bones[root];
            return 1;
        }
    }

    if (ModelBoneHitNearest((int)&start, (int)&end, owner->model, place, &msg->bone, &hitPos, &hitNrm, &unk) != 0) {
        msg->pos.x = hitPos.x;
        msg->pos.y = hitPos.y;
        msg->pos.z = hitPos.z;
        msg->normal.x = 4096.0f * hitNrm.x;
        msg->normal.y = 4096.0f * hitNrm.y;
        msg->normal.z = 4096.0f * hitNrm.z;
        return 1;
    }
    return 0;
}

extern "C" void fn_800AF198(Actor* owner);
void fn_8016D864(void* out, int src);
extern "C" int fn_800AFD48(Actor* actor, int* out, int arg);
extern "C" int fn_800BA84C(int type);
extern "C" void fn_800BB8B8(void* obj, Vec3* out);
int FollowGetTargetPos(void* range, Vec3* out);
int ActorAimPoint(Actor* actor, float* out);
void DebugDrawModelBones(int model, int count, unsigned char* place, int bone);
void DebugDrawAxes(Vec3* pos, void* mtx, float size);
void DebugDrawBoneBox(Vec3* box, void* mtx, int r, int g, int b);
void DebugDrawSphere(int r, int g, int b, int a, float x, float y, float z, float radius);

// Debug drawing for one character, each part switched on by its own debug flag.
extern "C" int fn_800AEEDC(Actor* actor, int* data) {
    int model = fn_800AFD48(actor, 0, 0);
    unsigned char* place = (unsigned char*)fn_8003A1F0(model, (char*)actor->nodeF0, ModelAnimate(model, 0, 0));
    int bone = fn_800BA84C(0);

    if (fn_800BA7FC(0x1a) != 0) {
        DebugDrawModelBones(actor->model, actor->boneCount, place, fn_800BA84C(0));
    }
    if (fn_800BA7FC(0x1b) != 0) {
        for (int i = 0; i < actor->boneCount; place += 0x30, i++) {
            if (bone == -1 || bone == i) {
                DebugDrawAxes((Vec3*)(place + 0x24), place, 256.0f);
            }
        }
    }
    if (fn_800BA7FC(0x18) != 0) {
        Vec3 box[2];
        Mtx34 mtx;

        fn_8016D864(box, (int)actor->box40);
        ActorGetMatrix(&mtx, actor);
        DebugDrawBoneBox(box, &mtx, 0xff, 0, 0);
    }
    if (fn_800BA7FC(0x19) != 0) {
        Vec3 box[2];
        Mtx34 mtx;

        fn_8016D864(box, actor->box3C);
        ActorGetMatrix(&mtx, actor);
        DebugDrawBoneBox(box, &mtx, 0, 0xff, 0);
    }
    if (fn_800BA7FC(0x1c) != 0) {
        DebugDrawSphere(0xff, 0, 0, 40, actor->pos.x, actor->pos.y, actor->pos.z, ((OwnerInfo*)actor->info)->radius);
    }
    if (fn_800BA7FC(0x32) != 0) {
        fn_800AF198(actor);
    }
    if (fn_800BA7FC(0x1d) != 0) {
        Vec3 target;

        if (FollowGetTargetPos(actor->conditions, &target) != 0) {
            fn_800090BC(&actor->fpos, &target, 0, 0, 0xff);
        }
    }
    if (fn_800BA7FC(0x1e) != 0) {
        Vec3 aim;

        if (ActorAimPoint(actor, &aim.x) != 0) {
            fn_800090BC(&actor->fpos, &aim, 0xff, 0, 0);
        }
    }
    if (fn_800BA7FC(0x1f) != 0) {
        Vec3 eye;

        fn_800BB8B8(actor, &eye);
        fn_800090BC(&actor->fpos, &eye, 0xff, 0xff, 0);
    }
    return 1;
}

// QueryGet for a value stored as a float (unk8 = 1), as QueryGetFloat in u_801B8FC0.
static inline int QueryGetFloat(float* out, int target, unsigned long hash) {
    QueryMsg m;

    m.hash = hash;
    *(float*)&m.result = 0.0f;
    m.unk8 = 1;
    int ret = SendMsg(target, 0x41e, &m);
    *out = *(float*)&m.result;
    return ret;
}

void ActorAim(int* out, const Actor* actor, int mode);
int ModelFindBone(int model, int bone);
int fn_8003A3F0(int model, char* name, int anim);
void VecToAngles(IVec3* out, const IVec3* in);
void RotateVec(IVec3* out, IVec3* angles);
void OwnerSlotGetPosition(int owner, int slot, float* out);
extern "C" void fn_800E0E9C(IVec3* out, IVec3* in, int length);
extern "C" int fn_800B26B8(Actor* actor);

// Debug drawing of a character's view cone and slot positions.
extern "C" void fn_800AF198(Actor* actor) {
    char* place = (char*)fn_8003A3F0(actor->model, (char*)actor->nodeF0, ModelAnimate(actor->model, 0, 0));
    int eyeBone;
    int ok;
    float height;
    IVec3 center;
    IVec3 aim;
    IVec3 angles;
    IVec3 ring[8];

    ok = QueryGet(&eyeBone, actor->id, 0x832DF50A);
    if (ok != 0 && eyeBone != -1) {
        char* bone = place + ModelFindBone(actor->model, eyeBone) * 0x30;

        center = *(IVec3*)(bone + 0x24);
        ActorAim(&aim.x, (Actor*)bone, 1);
    } else {
        center = actor->pos;
        ActorAim(&aim.x, actor, 1);
    }

    ok = QueryGetFloat(&height, actor->id, 0x52AB9E79);
    if (ok != 0) {
        center.z = height;
    }

    aim.z = -200;
    VecToAngles(&angles, &aim);
    angles.z -= (int)(11.377778f * ((OwnerInfo*)actor->info)->fov);

    int length = MemFlagIsSet(actor->conditions, 0x1b) != 0 ? 0xdac : 0x55730;

    for (int i = 0; i < 8; i++) {
        RotateVec(&ring[i], &angles);
        fn_800E0E9C(&ring[i], &ring[i], length);
        ring[i].x += center.x;
        ring[i].y += center.y;
        ring[i].z += center.z;
        angles.z += (int)(11.377778f * (2.0f * ((OwnerInfo*)actor->info)->fov * 0.125f));
    }
    fn_80009170(&center, &ring[0], 0xff, 0xff, 0);
    fn_80009170(&center, &ring[7], 0xff, 0xff, 0);
    for (int i = 0; i < 7; i++) {
        fn_80009170(&ring[i], &ring[i + 1], 0xff, 0xff, 0);
    }
    for (int i = 0; i < 4; i++) {
        if (actor->slots[i].flags & 1) {
            float p[3];
            IVec3 at;

            OwnerSlotGetPosition((int)actor, i, p);
            at.x = p[0];
            at.y = p[1];
            at.z = p[2];
            fn_80009170(&center, &at, 0, 0, 0xff);
        }
    }
    int slot = fn_800B26B8(actor);
    if (slot != 4) {
        float p[3];
        IVec3 at;

        OwnerSlotGetPosition((int)actor, slot, p);
        at.x = p[0];
        at.y = p[1];
        at.z = p[2];
        fn_80009170(&center, &at, 0xff, 0, 0);
    }
}

// The light block a model is drawn with; only the first word is used here.
struct Skin {
    int applyAmbient;   // 0x00
};

// Payload of the draw message.
struct ActorDrawMsg {
    char pad0[0x10];
    Skin skin;          // 0x10
};

// Render parameters of a model draw (same block as in FearActor and u_8003CC90).
struct ModelParams {
    int w0;             // 0x00
    float f4, f8, fC;   // 0x04
    int r, g, b, a;     // 0x10
    int w20, w24, w28, w2C;             // 0x20
    unsigned long color0, color1;       // 0x30
    int w38;            // 0x38
};

extern "C" ModelParams lbl_8039B6A0;    // the glow drawn below
extern "C" float lbl_804D4810;          // phase of the glow, -30 to 30

Actor* ActorGet(int index);
int PlayerInHost(Actor* actor);
int HandleToPlayer(int handle);
int PlayerTeam(int player);
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float t);
void ItemColorApply(int model, int color, int variant);
int ModelNodeIndex(int model, int name);
void ModelNodeSetupByName(int model, int node, int a, int b);
void Mtx34SetTranslation(Mtx34* m, const Vec3* v);
extern "C" void fn_8003F15C(int model, Mtx34* mtx, int count, Skin* skin, ModelParams* params, float alpha);
extern "C" void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);
extern "C" int fn_800C5E6C(void);
extern "C" int fn_800F7C64(int items, unsigned long hash);
extern "C" int fn_80162940(void* beh, int flags);

// The engine's inline clamp, as in u_801AE50C.
inline float Clamp(float x, float lo, float hi) {
    float r;

    if (x < lo) {
        r = lo;
    } else if (x > hi) {
        r = hi;
    } else {
        r = x;
    }
    return r;
}

// Colours the glow for one of the four effects, its strength following the phase; retail repeats this block for
// each effect, as FearActor does (SetGlow).
static inline void SetGlow(int r, int g, int b) {
    float t = Clamp(fabsf(lbl_804D4810) / 30.0f, 0.0f, 1.0f);

    lbl_8039B6A0.f8 = -90.0f;
    lbl_8039B6A0.r = r;
    lbl_8039B6A0.g = g;
    lbl_8039B6A0.b = b;
    lbl_8039B6A0.a = (int)(90.0f * t + 10.0f * (1.0f - t));
}

// Draws a character: the shaking bone, the team colour and tint, then the model itself, with the glow of the
// effect it carries in the item mode.
extern "C" int fn_800AF5D0(Actor* actor, ActorDrawMsg* msg) {
    if (actor->unk13C > 20000.0f) {
        ActorPlayAnim(actor->id, 0xDBE2CAE6, actor->id);
    }
    actor->unk13C = 0.0f;

    int model = fn_800AFD48(actor, 0, 0);
    Mtx34* place = (Mtx34*)fn_8003A1F0(model, (char*)actor->nodeF0, ModelAnimate(actor->model, 0, 0));

    if (!(actor->flags4C & 1)) {
        if (fn_80162940(&actor->beh, 0x100000) != 0) {
            int node = ModelNodeIndex(actor->model, actor->nodeE4);
            int bone = ModelFindBone(actor->model, actor->boneE0);

            if (node != -1) {
                ModelNodeSetupByName(actor->model, node, 1, 1);
            }
            if (bone != -1) {
                Vec3 jitter;
                Mtx34 shake;

                jitter.x = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                jitter.y = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                jitter.z = 1.5f - (float)(Rand() % 2048) / 4096.0f;
                Mtx34SetTranslation(&shake, &jitter);
                fn_8009FC6C(&place[bone], &place[bone], &shake);
            }
        } else {
            int node = ModelNodeIndex(actor->model, actor->nodeE4);

            if (node != -1) {
                ModelNodeSetupByName(actor->model, node, 0, 1);
            }
        }
    }

    Skin* skin = &msg->skin;

    if (fn_802A1D04() != 0) {
        int hidden;

        QueryGet(&hidden, 0x4B000000, 0x896F8C7F);
        if (hidden != 0 && PlayerInHost(ActorGet(fn_800C5E6C())) == 0) {
            hidden = 0;
        }
        if (hidden != 0) {
            ItemColorApply(actor->model, -1, -1);
        } else {
            ItemColorApply(actor->model, -1, PlayerTeam(HandleToPlayer(actor->id)));
        }

        unsigned long tint = actor->tint;

        if (tint != 0) {
            skin = SkinBlendTint(skin, tint >> 24, (tint >> 16) & 0xff, (tint >> 8) & 0xff,
                                 (float)(tint & 0xff) / 100.0f);
            skin->applyAmbient = 1;
        }
    }

    if (actor->unk8F8 == 6) {
        float length = (float)fn_800BA84C(9);
        float alpha = Clamp((length - actor->unk8FC) / length, 0.0f, 1.0f);

        if (alpha > 0.0f) {
            fn_8003F15C(model, place, actor->boneCount, skin, 0, alpha);
        }
    } else {
        lbl_804D4810 = lbl_804D4810 < 30.0f ? 1.0f + lbl_804D4810 : -30.0f;
        if (fn_802A1D04() == 2) {
            int items;

            QueryGet(&items, actor->id, 0x2DA8293C);
            if (fn_800F7C64(items, 0x32819B90) != 0) {
                SetGlow(0xff, 0x6a, 0x22);
                fn_8003F15C(model, place, actor->boneCount, skin, &lbl_8039B6A0, 1.0f);
            } else if (fn_800F7C64(items, 0x20A5AA68) != 0) {
                SetGlow(0x80, 0, 0x80);
                fn_8003F15C(model, place, actor->boneCount, skin, &lbl_8039B6A0, 1.0f);
            } else if (fn_800F7C64(items, 0x8B267329) != 0) {
                SetGlow(0, 0xff, 0x40);
                fn_8003F15C(model, place, actor->boneCount, skin, &lbl_8039B6A0, 1.0f);
            } else if (fn_800F7C64(items, 0x3BFF94C2) != 0) {
                SetGlow(0xff, 0xff, 0);
                fn_8003F15C(model, place, actor->boneCount, skin, &lbl_8039B6A0, 1.0f);
            } else {
                fn_8003F15C(model, place, actor->boneCount, skin, 0, 1.0f);
            }
        } else {
            fn_8003F15C(model, place, actor->boneCount, skin, 0, 1.0f);
        }
    }
    return 1;
}

extern int __float_nan[];

// fpclassify and sqrtf as in u_80272060.
static inline int FpClassifyF(float x)
{
    switch (*(unsigned long*)&x & 0x7F800000U) {
    case 0x7F800000U:
        if (*(unsigned long*)&x & 0x007FFFFFU) {
            return 1;
        }
        return 2;
    case 0:
        if (*(unsigned long*)&x & 0x007FFFFFU) {
            return 5;
        }
        return 3;
    default:
        return 4;
    }
}

static inline float SqrtF(float x)
{
    static const double _half = 0.5;
    static const double _three = 3.0;

    if (x > 0.0f) {
        double dmag = (double)x;
        double guess = __frsqrte(dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        return (float)(dmag * guess);
    } else if (x < 0.0) {
        return *(float*)__float_nan;
    } else if (FpClassifyF(x) == 1) {
        return *(float*)__float_nan;
    }
    return x;
}

PlaceF* fn_800C6448(void);
float fn_800C63D8(void);
struct ViewSet {
    int count;   // players on screen
};
ViewSet* LevelSlotCurrent(void);
extern "C" int fn_800390D8(int model, int id);
int fn_80049940(void);
void ScreenPrintf(const char* format, ...);
float Vec3DistSq(float* a, float* b);

// Picks the level of detail of a character from its distance to the camera, switches the model to it and
// returns the model.
extern "C" int fn_800AFD48(Actor* actor, int* out, int coarser) {
    PlaceF* camera = fn_800C6448();
    Vec3 to;
    Vec3 from;
    float distSq;
    int lod;

    from.x = camera->pos.x;
    from.y = camera->pos.y;
    from.z = camera->pos.z;
    to.x = actor->pos.x;
    to.y = actor->pos.y;
    to.z = actor->pos.z;
    distSq = Vec3DistSq(&from.x, &to.x);

    if ((actor->flags4C & 1) || HasCondition(actor->conditions, 0x12) == 1) {
        if (HasCondition(actor->conditions, 0x1f) == 1 && actor->lods->model != -1) {
            lod = 0;
        } else {
            lod = 4;
        }
    } else {
        distSq *= 0.02f * fn_800C63D8();
        for (lod = 10; lod >= 4; lod--) {
            int views = LevelSlotCurrent()->count;
            float distance = actor->lods[lod].distance;

            if (views == 2) {
                distance *= 0.25f;
            } else if (views > 2) {
                distance *= 0.125f;
            }
            if (distSq >= distance * distance) {
                break;
            }
        }
    }
    if (coarser != 0) {
        lod = lod + 1 < 9 ? lod + 1 : 9;
    }
    if (fn_80049940() != 0) {
        static unsigned int sToolHash = StrHash("TOOL");

        if (actor->type == sToolHash) {
            lod = lod < 6 ? lod : 6;
            if (HasCondition(actor->conditions, 0x46) != 0 && lod > 5) {
                lod = 10;
            }
        }
    }
    if (actor->trail != 0 && ExtraGetId((ExtraHolder*)actor->trail) == 1) {
        lod = lod < 6 ? lod : 6;
    }
    if (fn_800BA7FC(0x3b) != 0) {
        lod = fn_800BA84C(0xc);
        ScreenPrintf("Agent LOD %d\n", lod);
        ScreenPrintf("Agent LOD Distance %f\n", SqrtF(distSq));
    }
    if (lod < actor->lod) {
        actor->lod = lod;
    }
    if (out != 0) {
        *out = lod;
    }

    int model = actor->model;
    int id = actor->lods[lod].model;

    if ((unsigned short)model != id && id != -1) {
        model = fn_800390D8(model, id);
    }
    return model;
}

// The character's model at its current level of detail.
extern "C" int fn_800AFD20(Actor* actor) {
    return fn_800AFD48(actor, 0, 0);
}

struct ScannableBeam;
struct RailMsg41E;

int ScannableBeamSetParam(ScannableBeam* beam, RailMsg41E* msg);
int ScannableBeamInit(ScannableBeam* beam);
const char* OLTFindValue(unsigned long table, int id);
extern "C" void fn_800C9B68(Actor* actor);
extern "C" void fn_800C9C68(Actor* actor);
extern "C" int fn_801174B0(Actor* actor, Actor* target);
extern "C" void fn_801BDE6C(unsigned long hash, Actor* actor);
extern "C" int U80116B28SetTypeId(Actor* actor, int id);

// Sets a property of a character, the counterpart of fn_800B0E68: q->hash names the property, q->result holds
// the new value.
extern "C" int fn_800B0190(OwnerQuery* q) {
    Actor* actor = (Actor*)q->unk00;

    if (ScannableBeamSetParam((ScannableBeam*)actor, (RailMsg41E*)q) != 0) {
        return 1;
    }
    switch (q->hash) {
    case 0x7C18FE9E:
        actor->unk608 = q->result;
        return 1;
    case 0x169B5712:
        ConditionSetBit(actor->conditions, 1, q->result);
        break;
    case 0xBBF856E1:
        ConditionSetBit(actor->conditions, 0x2, (unsigned char)!q->result);
        return 1;
    case 0x03D3B158:
        fn_801BDE6C(q->result, actor);
        return 1;
    case 0xCD52CF56:
        if ((unsigned int)q->result != 0) {
            actor->flags4C |= 0x20000;
        } else {
            actor->flags4C &= ~0x20000;
        }
        break;
    case 0x319A925A:
        switch (q->result) {
        case 0x73A03716:
            actor->unk8F8 = 0;
            break;
        case 0x03BC8165:
            actor->unk8F8 = 1;
            break;
        case 0x00201CF6:
            actor->unk8F8 = 2;
            break;
        case 0x6F36EC3A:
            actor->unk8F8 = 3;
            break;
        case 0x03E7CF0D:
            actor->unk8F8 = 4;
            break;
        case 0x8F9A3AED:
            actor->unk8F8 = 5;
            break;
        case 0x001FF464:
            actor->unk8F8 = 6;
            break;
        }
        break;
    case 0x393882DB:
        switch (q->result) {
        case 0x00248028:
            ConditionUpdateBit(actor->conditions, 0x1b, 1);
            return 1;
        case 0x8999B0E7:
            ConditionUpdateBit(actor->conditions, 0x1b, 0);
            return 1;
        }
        break;
    case 0x53CF1359:
        ConditionUpdateBit(actor->conditions, 0x3, q->result);
        return 1;
    case 0x63F94A69:
        if (q->result != -1) {
            Msg400 info;

            if (SendMsg(q->result, 0x400, &info) == 0 || info.actor == 0 ||
                (ActorIsActive(info.actor) == 0 && (int)((unsigned long)info.actor->id >> 24) != 3) ||
                (!(info.actor->flags4C & 0x40) && (int)((unsigned long)info.actor->id >> 24) != 3)) {
                OLTFindValue(0xFFFFFFFF, actor->id);
                OLTFindValue(0xFFFFFFFF, q->result);
                return 0;
            }
            actor->slots[1].state = 2;
            actor->slots[1].target = q->result;
            actor->slots[1].timer = 3.4028235e38f;
            actor->slots[1].flags |= 2;
            actor->slots[1].flags |= 1;
            actor->slots[1].flags |= 0x10;
            actor->slots[1].alert = 1;
        } else {
            fn_800B35D0(actor);
        }
        return 1;
    case 0x1B104807:
        ConditionSetBit(actor->conditions, 0x1f, q->result);
        if (HasCondition(actor->conditions, 0x1c) != 0 || HasCondition(actor->conditions, 0x1d) != 0) {
            short model = ((OwnerInfo*)actor->info)->parts[0].model;

            if (model != -1) {
                if (q->result != 0) {
                    ModelLoadIds(&model, 1);
                } else {
                    ModelFreeIds(&model, 1);
                }
            }
        }
        return 1;
    case 0x04B8CC7F:
        actor->variant = q->result;
        ScannableBeamInit((ScannableBeam*)actor);
        return 1;
    case 0x8AEE3B5B:
        ConditionSetBit(actor->conditions, 0x20, q->result);
        return 1;
    case 0x00273A5D:
        actor->team = q->result;
        return 1;
    case 0x8E6BBF53: {
        unsigned long team = q->result;
        unsigned long* it;

        for (it = actor->known->Begin(); it != actor->known->End(); it++) {
            if (*it == team) {
                break;
            }
        }
        if (it == actor->known->End()) {
            *(unsigned long*)actor->known->Insert((char*)actor->known->End(), 4) = team;
        }
        return 1;
    }
    case 0xEE76EE16: {
        unsigned long team = q->result;
        unsigned long* it;

        for (it = actor->known->Begin(); it != actor->known->End(); it++) {
            if (*it == team) {
                actor->known->Erase((char*)it, 4);
                break;
            }
        }
        return 1;
    }
    case 0x9B94D332:
        ConditionUpdateBit(actor->conditions, 0x1e, q->result == 0 ? 1 : 0);
        return 1;
    case 0x5768FC7D:
        ConditionUpdateBit(actor->conditions, 0x1f, q->result);
        return 1;
    case 0xDD2A6F81:
        ConditionUpdateBit(actor->conditions, 0x20, q->result);
        return 1;
    case 0x0A9B5977:
        ConditionUpdateBit(actor->conditions, 0x21, q->result);
        return 1;
    case 0xCA4F2282:
        ConditionUpdateBit(actor->conditions, 0x22, q->result == 0 ? 1 : 0);
        return 1;
    case 0x6E01EDEE:
        ConditionSetBit(actor->conditions, 0x21, q->result);
        return 1;
    case 0xF30A7B62:
        ConditionSetBit(actor->conditions, 0x23, q->result);
        return 1;
    case 0xF86BC5C4:
        ConditionSetBit(actor->conditions, 0x3, q->result);
        return 1;
    case 0xF9D0235B:
        ConditionUpdateBit(actor->conditions, 0x19, q->result);
        return 1;
    case 0x91712AE0:
        ConditionUpdateBit(actor->conditions, 0x18, q->result);
        return 1;
    case 0x08783452:
        ConditionUpdateBit(actor->conditions, 0x23, q->result == 0 ? 1 : 0);
        return 1;
    case 0x77EE7124:
        ConditionSetBit(actor->conditions, 0x44, q->result == 0 ? 1 : 0);
        return 1;
    case 0x34AF08DF:
        ConditionUpdateBit(actor->conditions, 0x27, q->result == 0 ? 1 : 0);
        return 1;
    case 0xCB3587B5:
        ConditionUpdateBit(actor->conditions, 0x28, q->result == 0 ? 1 : 0);
        return 1;
    case 0xC5EA33FB:
        ((OwnerInfo*)actor->info)->unkE8 = q->result;
        return 1;
    case 0x3BF46B10:
        ((OwnerInfo*)actor->info)->unkEC = q->result;
        return 1;
    case 0x55279E32:
        ((OwnerInfo*)actor->info)->unkF0 = q->result;
        return 1;
    case 0x629FDA2C:
        ((OwnerInfo*)actor->info)->unkF8 = q->result;
        return 1;
    case 0xD3727177:
        ((OwnerInfo*)actor->info)->unkFC = q->result;
        return 1;
    case 0x32B7D415:
        ((OwnerInfo*)actor->info)->unk100 = q->result;
        return 1;
    case 0xD12A0E23:
        actor->unk5E8 = q->result;
        return 1;
    case 0x5923B6EF:
        ConditionUpdateBit(actor->conditions, 0x2c, q->result != 0);
        return 1;
    case 0x901310E9:
        ConditionUpdateBit(actor->conditions, 0x2e, q->result != 0);
        return 1;
    case 0xF6F6102A:
        ConditionUpdateBit(actor->conditions, 0x2d, q->result != 0);
        return 1;
    case 0xB97719BA:
        actor->unk23C = q->result;
        return 1;
    case 0x84DBCFE1:
        ConditionUpdateBit(actor->conditions, 0x2a, q->result != 0);
        return 1;
    case 0x4D9E13BB:
        ConditionSetBit(actor->conditions, 0x22, q->result != 0);
        return 1;
    case 0x6DD7C599:
        ConditionUpdateBit(actor->conditions, 0x2f, q->result != 0);
        return 1;
    case 0xF5D15BD4:
        ConditionUpdateBit(actor->conditions, 0x2b, q->result != 0);
        return 1;
    case 0xD0F4AD23:
        ConditionSetBit(actor->conditions, 0x3e, q->result != 0);
        return 1;
    case 0x601B1E0B:
        ConditionSetBit(actor->conditions, 0x3f, q->result != 0);
        return 1;
    case 0xBC526A8B:
        U80116B28SetTypeId(actor, q->result);
        return 1;
    case 0x5CE116F5: {
        Msg400 info;

        if (SendMsg(q->result, 0x400, &info) != 0 && info.actor != 0) {
            fn_801174B0(actor, info.actor);
        }
        return 1;
    }
    case 0x730F4D0B:
        if (q->result != 0) {
            fn_800C9C68(actor);
            ConditionUpdateBit(actor->conditions, 0x29, 1);
        } else {
            fn_800C9B68(actor);
            ConditionUpdateBit(actor->conditions, 0x29, 0);
        }
        break;
    }
    return 0;
}

extern "C" int fn_80019F88(int* data, Actor* actor);
extern "C" int fn_800B22F8(Actor* actor, int slot);
int HandleToPlayer(int handle);
int PlayerTeam(int player);
int ActorPlayAnim(int id, unsigned long anim, int flags);

// Answers a property query about a character: q->hash names the property, the value goes to q->result.
extern "C" int fn_800B0E68(OwnerQuery* q) {
    Actor* actor = (Actor*)q->unk00;

    if (fn_80019F88(&q->unk00, actor) != 0) {
        return 1;
    }
    switch (q->hash) {
    case 0x7C18FE9E:
        q->result = actor->unk608;
        return 1;
    case 0x03D3B158:
        q->result = *actor->unkC8;
        return 1;
    case 0xCD52CF56:
        q->result = actor->flags4C & 0x20000;
        break;
    case 0xBBF856E1:
        q->result = (unsigned char)!HasCondition(actor->conditions, 2);
        return 1;
    case 0x717E6E02:
        if (actor->hold != 0 && actor->hold->actor != 0) {
            q->result = actor->hold->actor->id;
        } else {
            q->result = -1;
        }
        return 1;
    case 0x319A925A:
        switch (actor->unk8F8) {
        case 0:
            q->result = 0x73A03716;
            break;
        case 1:
            q->result = 0x03BC8165;
            break;
        case 2:
            q->result = 0x00201CF6;
            break;
        case 3:
            q->result = 0x6F36EC3A;
            break;
        case 4:
            q->result = 0x03E7CF0D;
            break;
        case 5:
            q->result = 0x8F9A3AED;
            break;
        case 6:
            q->result = 0x001FF464;
            break;
        }
        return 1;
    case 0x8AEE3B5B:
        q->result = HasCondition(actor->conditions, 0x20) != 0;
        return 1;
    case 0x2750948D: {
        int slot = fn_800B26B8(actor);

        if (slot != 4) {
            q->result = fn_800B22F8(actor, slot);
        } else {
            q->result = 6;
        }
        return 1;
    }
    case 0x00273A5D:
        if (fn_802A1D04() != 0) {
            q->result = PlayerTeam(HandleToPlayer(actor->id));
        } else {
            q->result = actor->team;
        }
        return 1;
    case 0xBDC9494E:
        q->result = 1;
        return 1;
    case 0x9B94D332:
        q->result = !MemFlagIsSet(actor->conditions, 0x1e);
        return 1;
    case 0x5768FC7D:
        q->result = MemFlagIsSet(actor->conditions, 0x1f) != 0;
        return 1;
    case 0xDD2A6F81:
        q->result = MemFlagIsSet(actor->conditions, 0x20) != 0;
        return 1;
    case 0x0A9B5977:
        q->result = MemFlagIsSet(actor->conditions, 0x21) != 0;
        return 1;
    case 0xCA4F2282:
        q->result = !MemFlagIsSet(actor->conditions, 0x22);
        return 1;
    case 0x08783452:
        q->result = !MemFlagIsSet(actor->conditions, 0x23);
        return 1;
    case 0x17F428F8:
        q->result = ActorPlayAnim(actor->id, 0x17F428F8, 0x2000000);
        if (q->result == 0) {
            q->result = ((OwnerInfo*)actor->info)->anim150;
            q->result = (int)AssetFind(0x92234D44, q->result);
        }
        return 1;
    case 0xDFE0BC7A:
        if (actor->info != 0) {
            q->result = ((OwnerInfo*)actor->info)->type;
        } else {
            q->result = 0;
        }
        return 1;
    case 0x88B4A252:
        if (actor->info != 0) {
            q->result = ((OwnerInfo*)actor->info)->unkC;
        } else {
            q->result = 0;
        }
        return 1;
    case 0x6C47D293:
        if (actor->hold != 0 && actor->hold->unkBC != -1) {
            q->result = actor->hold->unkBC;
            return 1;
        }
        return 0;
    case 0x84DBCFE1:
        if (MemFlagIsSet(actor->conditions, 0x2a) != 0) {
            q->result = 1;
        } else {
            q->result = 0;
        }
        return 1;
    case 0x6DD7C599:
        if (MemFlagIsSet(actor->conditions, 0x2f) != 0) {
            q->result = 1;
        } else {
            q->result = 0;
        }
        return 1;
    case 0xF9D0235B:
        q->result = MemFlagIsSet(actor->conditions, 0x19) != 0;
        return 1;
    case 0x91712AE0:
        q->result = MemFlagIsSet(actor->conditions, 0x18) != 0;
        return 1;
    case 0x2DA8293C:
        q->result = actor->unk8EC;
        return 1;
    case 0xDFF3097A:
        q->result = actor->unk8F0;
        return 1;
    case 0x5A32795A:
        q->result = 1;
        return 1;
    }
    return 0;
}

// The "something was hit" message sent back to the other character.
struct ActorHitPointMsg {
    int unk00;
    int unk04;      // 0x04: set to 1
    char pad8[8];
    IVec3 pos;      // 0x10
    char pad1C[0xC];
};

// Message 0x41e of a character: which axis of its box answers (-1 for none).
extern "C" int fn_800B14F8(void* object, Actor* other) {
    if (object != 0) {
        Actor* actor = (Actor*)object;

        if ((int)((unsigned long)actor->id >> 24) == 1) {
            int axis;
            int sent = QueryGet(&axis, actor->id, 0x914B98A8);
            if (sent != 0 && axis >= 0) {
                Vec3 nearest;
                IVec3 aim;
                Vec3 dir;
                float along;
                float radius;

                ActorAim(&aim.x, actor, axis);
                dir.x = 0.000244140625f * aim.x;
                dir.y = 0.000244140625f * aim.y;
                dir.z = 0.000244140625f * aim.z;
                aim.x = other->pos.x - actor->pos.x;
                aim.y = other->pos.y - actor->pos.y;
                aim.z = other->pos.z - actor->pos.z;
                along = (dir.x * aim.x + dir.y * aim.y + dir.z * aim.z) /
                        (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                nearest.x = dir.x * along;
                nearest.y = dir.y * along;
                nearest.z = dir.z * along;
                if (along < 0.0f) {
                    radius = 1.1f * (other->unk900 - actor->box40[axis]);
                } else {
                    radius = 1.1f * (other->unk900 + actor->box40[axis + 3]);
                }
                if (nearest.x * nearest.x + nearest.y * nearest.y + nearest.z * nearest.z < radius * radius) {
                    Vec3 rest;
                    ActorHitPointMsg msg;

                    rest.x = -nearest.x;
                    rest.y = -nearest.y;
                    rest.z = -nearest.z;
                    rest.x += other->fpos.x;
                    rest.y += other->fpos.y;
                    rest.z += other->fpos.z;
                    fn_800E1098(&nearest, &nearest, radius);
                    nearest.x += rest.x;
                    nearest.y += rest.y;
                    nearest.z += rest.z;
                    msg.unk04 = 1;
                    msg.pos.x = nearest.x;
                    msg.pos.y = nearest.y;
                    msg.pos.z = nearest.z;
                    SendMsg(other->id, 0xc07, &msg);
                }
            }
            return 1;
        }
    }
    return 0;
}
