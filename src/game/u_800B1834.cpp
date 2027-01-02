// u_800B1834.cpp: owner behaviour-slot and animation bookkeeping.
// Drafted from the retail assembly; type and member names are descriptive guesses.

#include "game/types.h"
#include "game/msg.h"
#include "game/string.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef signed int    s32;

extern "C" int SendMsg(int to, int msg, void* data);

class Owner;

int   OwnerId(Owner* owner);
float OwnerValue(Owner* owner, Vec3* pos);
float OwnerValue(Owner* owner, void* actor);
void  BitClear(u32* flags, int bit);
void  ActorPlayAnim(int actor, u32 anim, int arg);

void VFree(void* p);
void TalkFree();
void TalkInit();

extern "C" void fn_800A4F28(void);
extern "C" void fn_800A51B8(void);
extern "C" void fn_800A5254(void);
extern "C" void fn_800A54E8(void);
extern "C" void fn_80026660(int a, void* callback, int c);
extern "C" void fn_800BF428(void);
extern "C" void fn_800BF4B0(void);
extern "C" void fn_8029B7D0(void);
extern "C" void fn_8029B920(void);
extern "C" void fn_800B2E34(void* object, int a, int b);
extern "C" void fn_800B3164(void* object, int a, int b);
extern "C" void fn_800BAA14(void);
extern "C" void fn_800AB47C(void);

extern "C" void fn_800B2BA4(void);
extern "C" void fn_800B4614(void);
extern "C" void fn_800B4EFC(void);
extern "C" void fn_800B98F8(void);
extern "C" void fn_800B9A8C(void);
extern "C" int  fn_800B84E4(void* a, void* b, float* outDist);
int NeoAgentIsCurrentSlot(int slot);               // 0x800A37CC
void OwnerUpdateSlot1(Owner* owner);
int NeoAgentIsCurrent(int value);                  // 0x800A3758
int OwnerFindSoundTarget(Owner* owner, int* actorId, float* pos, float* outPos,
                         int* outPriority, u32* outFlags, u32 requiredFlags,
                         u32 excludedFlags);
int OwnerFindSightTarget(Owner* owner, int* actorId, float* outPos, int* unk0C,
                         u32* unk14, int a, int b);
extern "C" void fn_8016D68C(void* dst, void* src);
extern "C" void* memset(void* dst, int value, u32 size);
extern "C" void FileFlushBuffer(void* dst, u32 size);
int HasCondition(void* object, int id);
int GroupMessageHandler(int msg, void* data);
extern float lbl_804D6DA0;
extern float lbl_804D6DA4;
extern float lbl_804D6D90;
extern float lbl_804D6D94;

extern "C" int   rand(void);
extern "C" void fn_800A3AF4(float value);
extern "C" void fn_800B9528(float value);
extern "C" void fn_800B4D94(float value);
extern "C" void fn_800B4414(float value);
extern "C" int fn_800B29FC(float value);
extern "C" void TalkUpdate(float value);
extern "C" void fn_8029B85C(float value);
extern float  lbl_804D6E48;
extern double lbl_804D6E50;

// Group table shared by the 0x800B8Exx/0x800B9xxx helpers.
extern u32  lbl_8039B728[];    // 13-entry global table
extern u32  lbl_804D2B90[2];   // 60-bit global flag set
extern u32* lbl_804D4830;      // group table base
extern int  lbl_804D4834;
extern int  lbl_804D4838;      // number of groups
extern int  lbl_804D4840;      // selected group index

extern "C" void fn_800B8ED0(void* a, void* b, void* c, void* d, void* e, void* f);
extern "C" void fn_800B912C(void* a, void* b, void* c, void* d, void* e, void* f);

// Per-group record, stride 0x78.
struct GroupData {
    s32   field00;   // 0x00
    u32   id;        // 0x04
    u32   flag;      // 0x08
    u32   field0C;   // 0x0c
    float x;         // 0x10
    float y;         // 0x14
    float z;         // 0x18
    u8    bone[0x10];// 0x1c
    u32   field2C;   // 0x2c
};

struct GroupEntry {
    u8         pad038[0x38];
    u32        field38;  // 0x38
    u8         pad03C[0x14];
    s32        field50;  // 0x50
    s32        field54;  // 0x54
    s32        field58;  // 0x58
    s32        field5C;  // 0x5c
    s32        field60;  // 0x60
    s32        field64;  // 0x64
    GroupData* data;     // 0x68
    u32        flags;    // 0x6c
    u32        asset;    // 0x70
    u32        field74;  // 0x74
};

class Actor;

extern "C" void* fn_800A3990(u32 handle);
extern "C" int fn_800BA7FC(int type);
void DebugDrawSphere(float x, float y, float z, float radius, int r, int g, int b, int a);

void BoneGetMatrix(Mtx34* out, void* bone);
void PlacementToMatrix(Mtx34* out, const PlaceF* in);
void ActorFn800231A8(Actor* actor);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorRefreshHostState(Actor* actor, int state);
void ObjSendC00(void* object, int value);
int  SelectionSetTest(u32 id);
extern "C" u32 fn_800BF2D0(void* p);

u32 AssetFind(u32 tag, u32 id);

extern u32   lbl_80344930[];   // animation ids, indexed by animation slot

// One of four behaviour slots, stride 0x28, starting at owner+0x144.
struct OwnerSlot {
    u32   flags;      // 0x00
    float unk04;      // 0x04
    float timer;      // 0x08
    s32   unk0C;      // 0x0c
    s32   state;      // 0x10
    s32   unk14;      // 0x14
    s32   actorId;    // 0x18
    Vec3  pos;        // 0x1c
};

// One of four animation entries, stride 0xc, starting at owner+0x1e4.
struct AnimEntry {
    s32   actorId;    // 0x00
    s32   anim;       // 0x04
    float time;       // 0x08
};

// Decides which actors a line of sight test ignores.
typedef int (*TraceFilter)(u32* p, u32 value);

// The aim settings of the actor type.
struct AimInfo {
    u8    pad00[0x0C];
    s32   typeId;     // 0x0c
    u8    pad10[0x28];
    float viewAngle;  // 0x38
};

class Owner {
public:
    u8        pad000[0x24];
    u32       cellX;             // 0x24  integer cell coordinates, converted to
    u32       cellY;             // 0x28  float when the owner is searched for
    u32       cellZ;             // 0x2c
    u8        pad030[0x08];
    s32       id;                // 0x38
    u8        pad03C[0x48];
    float     posX;              // 0x84
    float     posY;              // 0x88
    float     posZ;              // 0x8c
    u8        pad090[0x34];
    AimInfo*  aim;               // 0xc4
    u8        pad0C8[0x04];
    s32       model;             // 0xcc
    u8        pad0D0[0x20];
    s32       modelField;        // 0xf0
    u8        pad0F4[0x34];
    s32       field128;          // 0x128
    u8        pad12C[0x0C];
    float     dt;                // 0x138
    u8        pad13C[0x8];
    OwnerSlot slots[4];          // 0x144
    AnimEntry anims[4];          // 0x1e4
    u8        pad214[0x28];
    s32       field23c;          // 0x23c
    u8        pad240[0x30];
    u8        flags270[8];       // 0x270
    u8        pad278[0x35C];
    float     radius;            // 0x5d4
    u8        pad5D8[0x24];
    TraceFilter visCallback;      // 0x5fc
    u8        pad600[0x04];
    int     (*callback)(Owner*, int); // 0x604
    u8        pad608[0x300];
    void*     target;            // 0x908
};

// Behaviour slot `index` of `owner`.
static inline OwnerSlot* GetSlot(Owner* owner, int index)
{
    return (OwnerSlot*)((u8*)owner + index * 0x28 + 0x144);
}

// Full 0x20-byte payload of the 0x400 owner query.
struct OwnerQuery {
    void* actor;      // 0x00
    u32   unk04;      // 0x04
    u32   unk08;      // 0x08
    int   unk0C;      // 0x0c
    u8    pad10[0x10];
};

// Clears the flags of an active slot (retail repeats the three calls at every exit).
static inline void SlotDeactivate(OwnerSlot* slot)
{
    BitClear(&slot->flags, 2);
    BitClear(&slot->flags, 0);
    BitClear(&slot->flags, 1);
}

extern "C" void fn_800B1AB8(float time, void* ownerArg, int slotIndex, int anim);

void OwnerUpdateSlots(Owner* owner)
{
    if (owner == 0) {
        return;
    }

    int id = owner->field23c;
    if (id != -1) {
        OwnerSlot* slot = &owner->slots[2];
        OwnerQuery msg;
        if (SendMsg(id, 0x400, &msg) != 0 && msg.actor != 0) {
            float value = OwnerValue(owner, msg.actor);
            if (slot->actorId == id && value > 3500.0f) {
                BitClear(&slot->flags, 0);
                slot->actorId = -1;
                slot->state = 0;
                owner->slots[1].flags |= 2;
            } else if (slot->actorId != id && value < 2500.0f) {
                slot->state = 2;
                slot->actorId = id;
                slot->timer = 3.4028235e38f;
                slot->flags |= 2;
                slot->flags |= 1;
                slot->flags |= 0x10;
                slot->unk0C = 1;
                fn_800B1AB8(-1.0f, owner, 2, 1);
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        if ((owner->slots[i].flags & 0x10) == 0) {
            BitClear(&owner->slots[i].flags, 0);
            owner->slots[i].actorId = -1;
            owner->slots[i].state = 0;
        } else {
            OwnerSlot* slot = &owner->slots[i];
            if ((slot->flags & 1) != 0) {
                if (slot->actorId != -1 && owner->callback != 0 && owner->callback(owner, slot->actorId) == 0) {
                    SlotDeactivate(slot);
                } else {
                    OwnerQuery msg;
                    SendMsg(slot->actorId, 0x400, &msg);
                    int kind = (u32)slot->actorId >> 24;
                    if ((kind == 2 || kind == 0x13) && msg.unk0C == 0) {
                        SlotDeactivate(slot);
                    } else if ((slot->flags & 4) != 0) {
                        slot->timer -= owner->dt;
                        if (slot->timer <= 0.0f) {
                            SlotDeactivate(slot);
                        }
                    }
                }
            }
        }
    }
}

// Asks an actor for the value it knows by hash; returns what the handler returned. The String reply is released
// before the answer is used (retail repeats its null check). Same helper as in u_8011818C.
static inline int QueryNameSent(int target, u32 hash, int* out)
{
    QueryMsg q;
    int sent;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    sent = SendMsg(target, 0x41e, &q);
    *out = *(int*)&q.result;
    return sent;
}

static inline int QueryFloat(int actor, u32 hash, float* out)
{
    QueryMsg q;
    int sent;

    q.hash = hash;
    *(float*)&q.result = 0.0f;
    q.unk8 = 1;
    sent = SendMsg(actor, 0x41e, &q);
    *out = *(float*)&q.result;
    return sent;
}

// Highest animation index that the given behaviour slot may still play: the
// smaller of the slot's own limit and the animation of the resolved actor.
// The body of fn_800B22F8; retail also expands it in fn_800B1AB8 and fn_800B1F20.
static inline int SlotAnimLimit(void* ownerArg, int slotIndex)
{
    int actorId;
    int reply;

    if (ownerArg == 0) {
        return 4;
    }
    Owner* owner = (Owner*)ownerArg;
    OwnerSlot* slot = &owner->slots[slotIndex];
    int id = slot->actorId;
    if (id == -1) {
        return 4;
    }

    actorId = id;
    if (QueryNameSent(id, 0x6C47D293, &reply) != 0 && reply != -1) {
        actorId = reply;
    }
    for (int i = 0; i < 4; i++) {
        if (owner->anims[i].actorId == actorId) {
            if (slot->unk0C < owner->anims[i].anim) {
                return slot->unk0C;
            }
            return owner->anims[i].anim;
        }
    }
    return slot->unk0C;
}

extern "C" void fn_800B1AB8(float time, void* ownerArg, int slotIndex, int anim)
{
    Owner* owner;
    OwnerSlot* slot;
    int actorId;
    int i;
    int found = 0;
    if (ownerArg == 0) {
        return;
    }

    owner = (Owner*)ownerArg;
    slot = &owner->slots[slotIndex];
    actorId = slot->actorId;

    if (SlotAnimLimit(owner, slotIndex) > anim) {
        ActorPlayAnim(OwnerId(owner), lbl_80344930[anim], slot->actorId);
    }

    int reply;
    if (QueryNameSent(actorId, 0x6C47D293, &reply) != 0 && reply != -1) {
        actorId = reply;
    }

    for (i = 0; i < 4; i++) {
        if (owner->anims[i].actorId == actorId) {
            if (owner->anims[i].anim > anim) {
                owner->anims[i].anim = anim;
            }
            owner->anims[i].time = time;
            found = 1;
            break;
        }
    }

    if (!found) {
        for (i = 0; i < 4; i++) {
            if (owner->anims[i].actorId == -1) {
                owner->anims[i].actorId = actorId;
                owner->anims[i].anim = anim;
                owner->anims[i].time = time;
                owner->anims[(i + 1) % 4].actorId = -1;
                return;
            }
        }
    }
}

// Registry of active owner behaviour slots (8 entries, 16 bytes each).
struct OwnerSlotEntry {
    s32 id;    // 0x00
    u32 a;     // 0x04  callback
    u32 b;     // 0x08  callback argument
    s32 c;     // 0x0c  priority
};

extern OwnerSlotEntry lbl_80449568[8];
extern OwnerSlot      lbl_804495E8;   // shadow copy of the last added slot
extern float          lbl_804D2B78;   // time stamp of the last registration
extern float          lbl_804D6D44;

// Drop every registry entry that belongs to this owner.
void OwnerSlotRemove(void* ownerArg)
{
    OwnerSlotEntry* e;
    Owner* owner;
    int i;

    if (ownerArg == 0) {
        return;
    }
    owner = (Owner*)ownerArg;
    for (i = 0; i < 8; i++) {
        e = &lbl_80449568[i];
        if (e->id == OwnerId(owner)) {
            e->id = -1;
            e->a = 0;
            e->b = 0;
            e->c = 0;
        }
    }
}

// Register one of the owner's behaviour slots in the global slot registry,
// then attach the three caller values to it.
void OwnerSlotAdd(void* ownerArg, int index, u32 a, u32 b, u32 c)
{
    if (ownerArg == 0) {
        return;
    }
    Owner* owner = (Owner*)ownerArg;

    lbl_804495E8 = owner->slots[index];

    for (int i = 0; i < 8; i++) {
        if (lbl_80449568[i].id == -1 || lbl_80449568[i].id == OwnerId(owner)) {
            lbl_80449568[i].id = OwnerId(owner);
            lbl_80449568[i].a = a;
            lbl_80449568[i].b = b;
            lbl_80449568[i].c = c;
            lbl_804D2B78 = 2001.0f;
            return;
        }
    }
}

// Value stored in behaviour slot `index` at owner+0x158 (slot field 0x14).
extern "C" u32 fn_800B1ED4(Owner* owner, int index)
{
    if (owner == 0) {
        return 0;
    }
    OwnerSlot* slot = GetSlot(owner, index);
    return slot->unk14;
}

// Nonzero when behaviour slot `index` does not have its bit-1 flag set.
extern "C" u32 fn_800B1EF4(Owner* owner, int index)
{
    if (owner == 0) {
        return 0;
    }
    return !(GetSlot(owner, index)->flags & 2);
}

// Per-behaviour-slot animation entry: animation ids by slot index.
extern s32 lbl_80344920[];

// Fire the queued animation of behaviour slot `index`: play the slot's
// animation id when it has one, then play the slot's current animation.
extern "C" void fn_800B1F20(void* ownerArg, int index)
{
    if (ownerArg == 0) {
        return;
    }

    Owner* owner = (Owner*)ownerArg;
    OwnerSlot* slot = &owner->slots[index];
    if ((slot->flags & 2) == 0) {
        return;
    }
    BitClear(&slot->flags, 1);

    u32 anim = lbl_80344920[index];
    if (anim != 0xFFFFFFFF) {
        ActorPlayAnim(OwnerId(owner), anim, slot->actorId);
    }

    ActorPlayAnim(OwnerId(owner), lbl_80344930[SlotAnimLimit(owner, index)], slot->actorId);
}

// Point behaviour slot 1 at a new target actor: resolve the target through
// the 0x41e query, ignore the update when the target is unchanged, otherwise
// start the slot's "new target" timer.
extern "C" void fn_800B20B8(Owner* owner, int actorId)
{
    if (owner == 0) {
        return;
    }

    OwnerSlot* slot = &owner->slots[1];
    int target;
    if (QueryNameSent(actorId, 0x273A5D, &target) == 0) {
        target = 0;
    }

    int kind = (u32)actorId >> 24;
    if (kind == 0x13) {
        if (owner->target == 0 || target == 0 || owner->target == (void*)target) {
            return;
        }
    } else if (kind == 2) {
        if (owner->target == (void*)target) {
            return;
        }
    }

    if ((slot->flags & 1) != 0 && (slot->flags & 0x10) != 0) {
        return;
    }

    slot->state = 2;
    slot->actorId = actorId;
    slot->timer = 101.0f;
    slot->flags |= 2;
    slot->flags |= 1;
    BitClear(&slot->flags, 4);
    slot->unk0C = 1;
}

// Look up the animation entry registered for the resolved actor and lower
// `*limit` to its animation id. Returns 1 when it was found.
// The body of fn_800B21EC: retail repeats it inside fn_800B26B8.
static inline int FindAnimEntry(void* ownerArg, int actorId, int* limit)
{
    if (ownerArg == 0) {
        return 4;
    }

    Owner* owner = (Owner*)ownerArg;
    int reply;
    if (QueryNameSent(actorId, 0x6C47D293, &reply) != 0 && reply != -1) {
        actorId = reply;
    }
    for (int i = 0; i < 4; i++) {
        if (owner->anims[i].actorId == actorId) {
            if (limit != 0 && *limit > owner->anims[i].anim) {
                *limit = owner->anims[i].anim;
            }
            return 1;
        }
    }
    return 0;
}

// Retail calls this out of line from the two target searches.
#pragma auto_inline off
extern "C" int fn_800B21EC(void* ownerArg, int actorId, int* limit)
{
    int i;

    if (ownerArg == 0) {
        return 4;
    }

    Owner* owner = (Owner*)ownerArg;
    int reply;
    if (QueryNameSent(actorId, 0x6C47D293, &reply) != 0 && reply != -1) {
        actorId = reply;
    }
    for (i = 0; i < 4; i++) {
        if (owner->anims[i].actorId == actorId) {
            if (limit != 0 && *limit > owner->anims[i].anim) {
                *limit = owner->anims[i].anim;
            }
            return 1;
        }
    }
    return 0;
}
#pragma auto_inline on

extern "C" int fn_800B22F8(void* ownerArg, int slotIndex)
{
    int i;

    if (ownerArg == 0) {
        return 4;
    }
    Owner* owner = (Owner*)ownerArg;
    OwnerSlot* slot = &owner->slots[slotIndex];
    int id = slot->actorId;
    if (id == -1) {
        return 4;
    }

    int actorId = id;
    int reply;
    if (QueryNameSent(id, 0x6C47D293, &reply) != 0 && reply != -1) {
        actorId = reply;
    }
    for (i = 0; i < 4; i++) {
        if (owner->anims[i].actorId == actorId) {
            int limit = slot->unk0C;
            int anim = owner->anims[i].anim;
            return limit < anim ? limit : anim;
        }
    }
    return slot->unk0C;
}

// Store `value` into behaviour slot `index`, but only when it lies above the
// shared threshold. Returns 1 when the slot was written.
extern "C" int fn_800B2418(float value, Owner* owner, int index)
{
    if (owner == 0 || value <= 0.0f) {
        return 0;
    }
    OwnerSlot* slot = &owner->slots[index];
    slot->timer = value;
    slot->unk04 = value;
    return 1;
}

// Nonzero when behaviour slot `index` has both the active and the timed flag.
extern "C" u32 fn_800B2454(Owner* owner, int index)
{
    if (owner == 0) {
        return 0;
    }
    bool armed = false;
    u32 flags = ((OwnerSlot*)((u8*)owner + index * 0x28 + 0x144))->flags;
    if ((flags & 1) != 0 && (flags & 4) != 0) {
        armed = true;
    }
    return armed;
}

// Read the world position of behaviour slot `index` into `out`. Returns 1 when
// the slot is active, 0 otherwise; the position is written in both cases.
int OwnerSlotGetPosition(int ownerArg, int index, float* out)
{
    Owner* owner = (Owner*)ownerArg;
    if (owner == 0 || out == 0 || index >= 4 || index < 0) {
        return 0;
    }

    OwnerSlot* slot = &owner->slots[index];
    if ((slot->flags & 1) != 0) {
        if (out != 0) {
            OwnerQuery msg;
            if (index != 3 && slot->actorId != -1 && SendMsg(slot->actorId, 0x400, &msg) != 0 && msg.actor != 0) {
                Owner* actor = (Owner*)msg.actor;
                out[0] = (int)actor->cellX;
                out[1] = (int)actor->cellY;
                out[2] = (int)actor->cellZ;
            } else {
                out[0] = slot->pos.x;
                out[1] = slot->pos.y;
                out[2] = slot->pos.z;
            }
        }
        return 1;
    }

    out[0] = (int)owner->cellX;
    out[1] = (int)owner->cellY;
    out[2] = (int)owner->cellZ;
    return 0;
}

// Read the actor id backing behaviour slot `index` through the 0x400 query.
// Returns 1 and stores the actor when the slot is active, 0 otherwise.
extern "C" int fn_800B261C(u32 owner, int index, int* out)
{
    if (owner == 0) {
        return 0;
    }

    OwnerSlot* slot = &((Owner*)owner)->slots[index];
    if ((slot->flags & 1) != 0 && out != 0) {
        void* msg[8];
        int ok = SendMsg(slot->actorId, 0x400, msg);
        if (ok != 0 && msg[0] != 0) {
            *out = (int)msg[0];
            return 1;
        }
    }

    if (out != 0) {
        *out = 0;
    }
    return 0;
}

// OwnerSelectTargetSlot: rank the four behaviour slots and return the index of
// the best candidate. A lower slot kind wins; ties are broken by the slot
// flags, by whether the animation entry was found for the slot's actor, and by
// the squared distance between the slot position and the owner position.
// Kept as fn_800B26B8: other units still call it by this placeholder name.
extern "C" int fn_800B26B8(void* ownerArg)
{
    if (ownerArg == 0) {
        return 4;
    }

    Owner* owner = (Owner*)ownerArg;
    int i;

    float bestDist = 3.4028235e38f;
    int result = 4;
    int bestKind = 6;
    OwnerSlot* bestSlot = 0;
    int bestFound = 0;

    for (i = 0; i < 4; i++) {
        OwnerSlot* slot = &owner->slots[i];
        int kind = slot->unk0C;
        if ((slot->flags & 1) != 0 &&
            (slot->actorId == -1 || owner->callback == 0 || owner->callback(owner, slot->actorId) != 0)) {
            float dx = slot->pos.x - owner->posX;
            float dy = slot->pos.y - owner->posY;
            float dz = slot->pos.z - owner->posZ;
            int dist = (int)(dx * dx + dy * dy + dz * dz);

            if (kind > bestKind) {
                continue;
            }
            if (kind == 1 && dist < owner->radius * owner->radius) {
                if (dist < bestDist) {
                    result = i;
                    bestKind = kind;
                    bestSlot = slot;
                    bestFound = 0;
                    bestDist = dist;
                }
                continue;
            }

            int found = FindAnimEntry(owner, slot->actorId, &kind);
            if (found != 0 && kind == 5) {
                continue;
            }
            if (kind == bestKind) {
                if (found == 0 && bestFound == 1) {
                    continue;
                }
                if ((slot->flags & 2) == 0 && (bestSlot->flags & 2) != 0) {
                    continue;
                }
                if ((slot->flags & 4) != 0 && (bestSlot->flags & 4) == 0) {
                    continue;
                }
            }
            if (kind < bestKind || ((slot->flags & 4) == 0 && (bestSlot->flags & 4) != 0) ||
                (found == 1 && bestFound == 0) || ((slot->flags & 2) != 0 && (bestSlot->flags & 2) == 0) ||
                dist < bestDist) {
                result = i;
                bestKind = kind;
                bestSlot = slot;
                bestFound = found;
                bestDist = dist;
            }
        }
    }
    return result;
}

// Ages the slot registry; when it expires, runs the callback of the closest slot of the highest priority and
// empties the registry.
extern "C" int fn_800B29FC(float dt)
{
    if (lbl_804D2B78 > 0.0f) {
        lbl_804D2B78 -= dt;
        if (lbl_804D2B78 <= 0.0f) {
            OwnerQuery query;
            float bestValue = 9999999.0f;
            int best = -1;
            int bestPriority = -1;
            int i;

            for (i = 0; i < 8; i++) {
                OwnerSlotEntry* entry = &lbl_80449568[i];
                if (entry->id != -1 && SendMsg(entry->id, 0x400, &query) != 0 && query.actor != 0) {
                    float value = OwnerValue((Owner*)query.actor, &lbl_804495E8.pos);
                    if (entry->c > bestPriority) {
                        bestValue = value;
                        bestPriority = entry->c;
                        best = i;
                    } else if (bestPriority == entry->c && value < bestValue) {
                        bestValue = OwnerValue((Owner*)query.actor, &lbl_804495E8.pos);
                        best = i;
                    }
                }
            }
            if (best != -1 && lbl_80449568[best].a != 0) {
                void* object = fn_800A3990(lbl_80449568[best].id);
                ((void (*)(void*, u32))lbl_80449568[best].a)(object, lbl_80449568[best].b);
            }
            lbl_804D2B78 = -1.0f;
            for (i = 0; i < 8; i++) {
                lbl_80449568[i].id = -1;
                lbl_80449568[i].a = 0;
            }
        }
    }
    return 1;
}

//@@800B2BA4
// Empties the owner slot registry.
extern "C" void fn_800B2BA4(void)
{
    int i;

    lbl_804D2B78 = -1.0f;
    for (i = 0; i < 8; i++) {
        lbl_80449568[i].id = -1;
        lbl_80449568[i].a = 0;
    }
}
//@@end

// Reply of the 0x416 player query (0x10 bytes by the stack frame).
struct ActorReply {
    u8* actor;        // 0x00
    u8  pad04[0x0C];
};

// Age the four animation entries: each entry's timer counts down with the
// owner frame time and, once it expires, the entry's actor reference is
// dropped unless the actor is still alive.
int OwnerExpireAnimActors(void* actor)
{
    if (actor == 0) {
        return 0;
    }

    Owner* owner = (Owner*)actor;

    for (int i = 0; i < 4; i++) {
        if (owner->anims[i].time > 0.0f) {
            owner->anims[i].time -= owner->dt;
            if (owner->anims[i].time <= 0.0f) {
                owner->anims[i].actorId = -1;
                continue;
            }
        }

        int id = owner->anims[i].actorId;
        int kind = (u32)id >> 24;
        if (kind == 0x13) {
            ActorReply reply;
            reply.actor = 0;
            SendMsg(id, 0x416, &reply);
            if (reply.actor == 0) {
                owner->anims[i].actorId = -1;
            } else if (HasCondition(reply.actor + 0x270, 0xb)) {
                owner->anims[i].actorId = -1;
            }
        }
    }
    return 1;
}

// Query the actor behind `handle` and report whether it is still active.
extern "C" int fn_800B2D00(void* unused, u32 handle)
{
    u8 query[0x20];
    memset(query, 0, sizeof(query));
    if (SendMsg((int)handle, 0x400, query) == 0 || *(u8**)query == 0) {
        return 0;
    }
    u8* actor = *(u8**)query;
    switch (handle >> 24) {
    case 0x13:
        if (HasCondition(actor + 0x270, 0x0b) || *(int*)(query + 0x0c) == 0) {
            return 0;
        }
        return 1;
    case 0x02:
        return *(int*)(query + 0x0c) != 0;
    }
    return 1;
}

// Reset the instance if it is ready, then report success.
extern "C" int fn_800B2DC8(void* object)
{
    if (object == 0) {
        return 0;
    }
    if (NeoAgentIsCurrentSlot((int)object) != 0) {
        fn_800B2E34(object, 0, 0);
        fn_800B3164(object, 0, 0);
        OwnerUpdateSlot1((Owner*)object);
    }
    return 1;
}

// Refresh behaviour slot 3 from the nearest target found by the owner search;
// while the target stays valid the slot is kept, otherwise its timer runs down
// and the slot is cleared when it expires.
// fn_800B2E34
extern "C" void fn_800B2E34(void* ownerArg, int a, int b)
{
    if (ownerArg == 0) {
        return;
    }
    Owner* owner = (Owner*)ownerArg;
    OwnerSlot* slot = &owner->slots[3];

    Vec3 pos;
    pos.x = (int)owner->cellX;
    pos.y = (int)owner->cellY;
    pos.z = (int)owner->cellZ;

    int active;
    if (slot->actorId == -1 || owner->callback == 0 || owner->callback(owner, slot->actorId) != 0) {
        active = 1;
    } else {
        active = 0;
    }

    Vec3 foundPos;
    u32 flags;
    int actorId;
    int priority;

    if (OwnerFindSoundTarget(owner, &actorId, &pos.x, &foundPos.x, &priority, &flags, a, b) != 0) {
        slot->state = 1;
        if ((slot->flags & 1) != 0) {
            if (slot->actorId == actorId && slot->unk14 == flags && slot->unk0C == priority && active == 1) {
                BitClear(&slot->flags, 2);
                slot->timer = slot->unk04;
                slot->pos.x = foundPos.x;
                slot->pos.y = foundPos.y;
                slot->pos.z = foundPos.z;
            } else if (priority > slot->unk0C) {
                if (slot->timer > 0.0f && active == 1) {
                    slot->timer -= owner->dt;
                } else {
                    slot->flags |= 1;
                    slot->flags |= 2;
                    BitClear(&slot->flags, 2);
                    slot->actorId = actorId;
                    slot->unk0C = priority;
                    slot->unk14 = flags;
                    slot->timer = 0.0f;
                    slot->pos.x = foundPos.x;
                    slot->pos.y = foundPos.y;
                    slot->pos.z = foundPos.z;
                }
            } else {
                slot->flags |= 1;
                slot->flags |= 2;
                BitClear(&slot->flags, 2);
                slot->actorId = actorId;
                slot->unk0C = priority;
                slot->timer = 0.0f;
                slot->unk14 = flags;
                slot->pos.x = foundPos.x;
                slot->pos.y = foundPos.y;
                slot->pos.z = foundPos.z;
            }
        } else {
            slot->flags |= 1;
            slot->flags |= 2;
            BitClear(&slot->flags, 2);
            slot->actorId = actorId;
            slot->unk0C = priority;
            slot->timer = 0.0f;
            slot->unk14 = flags;
            slot->pos.x = foundPos.x;
            slot->pos.y = foundPos.y;
            slot->pos.z = foundPos.z;
        }
    } else if ((slot->flags & 1) != 0) {
        if (slot->timer >= 0.0f) {
            slot->flags |= 4;
            slot->timer -= owner->dt;
            if (slot->timer <= 0.0f || active == 0) {
                BitClear(&slot->flags, 0);
                BitClear(&slot->flags, 2);
            }
        }
    }
}

// Refresh behaviour slot 2: the target search only runs while the owner is
// flagged as ready, and the slot is tracked and timed out like slot 3.
extern "C" void fn_800B3164(void* ownerArg, int a, int b)
{
    if (ownerArg == 0) {
        return;
    }
    Owner* owner = (Owner*)ownerArg;
    OwnerSlot* slot = &owner->slots[2];

    int active;
    if (slot->actorId == -1 || owner->callback == 0 || owner->callback(owner, slot->actorId) != 0) {
        active = 1;
    } else {
        active = 0;
    }

    if (NeoAgentIsCurrent((int)owner) != 0) {
        Vec3 foundPos;
        u32 flags;
        int actorId;
        int priority;

        if (OwnerFindSightTarget(owner, &actorId, &foundPos.x, &priority, &flags, a, b) != 0) {
            slot->state = 2;
            if ((slot->flags & 1) != 0) {
                if (slot->actorId == actorId && slot->unk14 == flags && slot->unk0C == priority && active == 1) {
                    BitClear(&slot->flags, 2);
                    slot->timer = slot->unk04;
                } else if (priority > slot->unk0C) {
                    if (slot->timer > 0.0f && active == 1) {
                        slot->timer -= owner->dt;
                    } else {
                        slot->flags |= 1;
                        slot->flags |= 2;
                        BitClear(&slot->flags, 2);
                        slot->unk0C = priority;
                        slot->actorId = actorId;
                        slot->timer = 0.0f;
                        slot->unk14 = flags;
                        slot->pos.x = foundPos.x;
                        slot->pos.y = foundPos.y;
                        slot->pos.z = foundPos.z;
                    }
                } else {
                    slot->flags |= 1;
                    slot->flags |= 2;
                    BitClear(&slot->flags, 2);
                    slot->unk0C = priority;
                    slot->actorId = actorId;
                    slot->timer = 0.0f;
                    slot->unk14 = flags;
                    slot->pos.x = foundPos.x;
                    slot->pos.y = foundPos.y;
                    slot->pos.z = foundPos.z;
                }
            } else {
                slot->flags |= 1;
                slot->flags |= 2;
                BitClear(&slot->flags, 2);
                slot->unk0C = priority;
                slot->actorId = actorId;
                slot->timer = 0.0f;
                slot->unk14 = flags;
                slot->pos.x = foundPos.x;
                slot->pos.y = foundPos.y;
                slot->pos.z = foundPos.z;
            }
        } else if ((slot->flags & 1) != 0) {
            slot->flags |= 4;
            slot->timer -= owner->dt;
            if (slot->timer <= 0.0f || active == 0) {
                BitClear(&slot->flags, 0);
                BitClear(&slot->flags, 2);
            }
        }
    } else if ((slot->flags & 4) != 0) {
        slot->timer -= owner->dt;
        if (slot->timer <= 0.0f || active == 0) {
            BitClear(&slot->flags, 0);
            BitClear(&slot->flags, 2);
        }
    }
}

// Update behaviour slot 1 from its target query: resolve the slot's actor,
// run the slot timer and clear the slot's one-shot flag afterwards.
void OwnerUpdateSlot1(Owner* owner)
{
    if (owner == 0) {
        return;
    }

    OwnerSlot* slot = &owner->slots[1];
    OwnerQuery msg;
    if ((slot->flags & 1) != 0) {
        if (slot->actorId == -1 || owner->callback == 0 || owner->callback(owner, slot->actorId) != 0) {
            SendMsg(slot->actorId, 0x400, &msg);
            int kind = (u32)slot->actorId >> 24;
            if ((kind == 2 || kind == 0x13) && msg.unk0C == 0) {
                BitClear(&slot->flags, 2);
                BitClear(&slot->flags, 0);
                BitClear(&slot->flags, 1);
            } else if ((slot->flags & 4) != 0) {
                slot->timer -= owner->dt;
                if (slot->timer <= 0.0f) {
                    BitClear(&slot->flags, 0);
                    BitClear(&slot->flags, 2);
                }
            } else if ((slot->flags & 2) == 0 && (slot->flags & 0x10) == 0) {
                slot->flags |= 4;
            }
        } else {
            BitClear(&slot->flags, 2);
            BitClear(&slot->flags, 0);
            BitClear(&slot->flags, 1);
        }
    }
    BitClear(&slot->flags, 1);
}

// Clear all four behaviour slots and reset the animation entries.
extern "C" void fn_800B35D0(void* ownerArg)
{
    int i;

    if (ownerArg == 0) {
        return;
    }
    Owner* owner = (Owner*)ownerArg;
    for (i = 0; i < 4; i++) {
        BitClear(&owner->slots[i].flags, 0);
        owner->slots[i].actorId = -1;
        owner->slots[i].state = 0;
    }
    for (i = 0; i < 4; i++) {
        owner->anims[i].actorId = -1;
        owner->anims[i].anim = 6;
    }
}

// One 0x20-byte entry of the AI_NEO_SOUND_DATA target table.
struct ResetSlot2 {
    Vec3  pos;       // 0x00
    float value;     // 0x0c selection value, smaller wins
    int   priority;  // 0x10
    float radius;    // 0x14
    u32   flags;     // 0x18
    s32   actor;     // 0x1c
};
extern ResetSlot2 lbl_804497D0[16];

// One 0x1c-byte record of the AI_NEO_SIGHT_DATA sight table at lbl_80449610.
struct ResetSlot1 {
    Vec3  pos;        // 0x00
    s32   actor;      // 0x0c
    float value;      // 0x10 time left
    int   priority;   // 0x14
    u32   flags;      // 0x18
};
extern ResetSlot1 lbl_80449610[16];

// Save stream: remaining bytes, cursor, the running position that the reader advances on every take, and the
// status word the writers clear when the block does not fit in the remaining space.
struct StreamData {
    u8  pad00[4];
    int remaining;   // 0x04
    u8* cursor;      // 0x08
    int position;    // 0x0c
    int status;      // 0x10
};

// Take `size` bytes from the stream and return the data they started at.
static inline void* StreamTake(StreamData* stream, int size)
{
    void* data = stream->cursor;
    stream->position += size;
    stream->remaining -= size;
    stream->cursor += size;
    return data;
}

// Character mapping table of the CodeWarrior runtime (lower -> upper case).
extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// The engine's case-insensitive name hash.
inline u32 StrHash(const char* s)
{
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (u8)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Reads the leading tag of a block; 0 when it is not the hash of `name`.
static inline int StreamCheckTag(StreamData* stream, const char* name)
{
    if (stream->position < 4) {
        return 0;
    } else {
        u32* tag = (u32*)StreamTake(stream, 4);
        if (*tag == StrHash(name)) {
            return 1;
        } else {
            return 0;
        }
    }
}

extern "C" void* memcpy(void* dst, const void* src, u32 size);

// Copies `size` bytes to the stream.
static inline void StreamWrite(StreamData* stream, const void* data, int size)
{
    memcpy(stream->cursor, data, size);
    stream->position += size;
    stream->remaining -= size;
    stream->cursor += size;
}

// Type name of the AI_NEO_SIGHT_DATA entity.
extern const char* lbl_804D2B80;

// Load the AI_NEO_SIGHT_DATA block from `stream`: the leading word is the hash
// of the type name, followed by 16 0x1c-byte sight records copied into the
// global table. Returns 1 in every case.
extern "C" int fn_800B365C(StreamData* stream)
{
    if (stream->position < 0x1c4) {
        return 1;
    }
    if (!StreamCheckTag(stream, lbl_804D2B80)) {
        return 1;
    }
    for (int i = 0; i < 16; i++) {
        lbl_80449610[i] = *(ResetSlot1*)StreamTake(stream, sizeof(ResetSlot1));
    }
    return 1;
}

// Serialize the AI_NEO_SIGHT_DATA block into `stream`: the leading word is the
// hash of the type name, followed by the 16 0x1c-byte sight records taken from
// the global table. This is the writer counterpart of fn_800B365C; returns 1.
extern "C" int fn_800B3818(StreamData* stream)
{
    if (stream->remaining < 0x1c4) {
        stream->status = 0;
        return 1;
    }

    u32 hash = StrHash(lbl_804D2B80);
    StreamWrite(stream, &hash, 4);
    for (int i = 0; i < 16; i++) {
        *(ResetSlot1*)StreamTake(stream, sizeof(ResetSlot1)) = lbl_80449610[i];
    }
    return 1;
}

// ---- owner sight search ---------------------------------------------------
extern s32   lbl_804D4820;    // first word of the 16-bit sight-slot enable mask

extern "C" float fn_800A1418(float value);
extern "C" void* fn_8003A3F0(int model, int field, int anim);
extern "C" int   fn_80049940(void);
extern "C" int   fn_80019A04(void);
extern "C" int   fn_8001F928(void* owner, void* info, u32 flags, TraceFilter filter, int actor);
extern "C" int   fn_800B466C(u32* p, u32 value);
class Actor;
int  MemFlagIsSet(void* flags, int bit);
int  ModelAnimate(int model, char* name, int arg);
int  ModelFindBone(int model, int bone);
void ActorAim(int* out, const Actor* actor, int arg);
int  NeoAgentIsCurrent(int value);
int  HandleToPlayer(int handle);
int  PlayerTeam(int player);

float  __fabsf(float x);
double __frsqrte(double x);

// C stand-in for the shared VecNormalize of include/game/vecnorm.h (retail's ps_rsqrte/ps_res asm block), which may
// only be used once the whole unit flips to Matching: replace this with the include then.
inline float VecNormalize(Vec3* dst, const Vec3* src)
{
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        return 0.0f;
    }

    double x = src->x;
    double y = src->y;
    double z = src->z;
    double xx = x * x;
    double yy = y * y;
    double zz = z * z;
    double lengthSq = xx + yy + zz;
    double inv = __frsqrte(lengthSq);
    dst->x = (float)(x * inv);
    dst->y = (float)(y * inv);
    dst->z = (float)(z * inv);
    return (float)(lengthSq * inv);
}

// Squared length; retail adds the three products without contraction.
static inline float LengthSq(const Vec3* v)
{
    float xx = v->x * v->x;
    float yy = v->y * v->y;
    float zz = v->z * v->z;
    return xx + yy + zz;
}

// One bit of a flag array.
static inline u32 FlagTest(u32* flags, int bit)
{
    return flags[bit / 32] & (1 << (bit & 31));
}

struct IntVec {
    int x;
    int y;
    int z;
};

// A bone matrix: 3x3 rotation, then the position in world units.
struct SightMtx {
    int   rot[3][3];  // 0x00
    IntVec pos;       // 0x24
};

// The two end points of a line of sight test.
struct SightLine {
    IntVec from;  // 0x00
    IntVec to;    // 0x0c
};

// Pick the best visible actor out of the 16 AI_NEO_SIGHT_DATA entries: the
// entry with the lowest priority value whose position is inside the sight
// range and inside the view cone, has a live agent and passes the owner's
// visibility callback. Returns non-zero when an entry was accepted.
// fn_800B39DC
int OwnerFindSightTarget(Owner* owner, int* actorId, float* outPos,
                         int* outPriority, u32* outFlags, int requiredFlags, int excludedFlags)
{
    Vec3 offset;
    Vec3 dir;
    IntVec aim;
    Vec3 from;
    float minCos;
    float maxDistSq;

    if (MemFlagIsSet(owner->flags270, 0x1c) != 0) {
        maxDistSq = 350000.0f * 350000.0f;
        minCos = -1.0f;
    } else if (MemFlagIsSet(owner->flags270, 0x1b) != 0) {
        maxDistSq = 3500.0f * 3500.0f;
        minCos = fn_800A1418(60.0f);
    } else {
        maxDistSq = 350000.0f * 350000.0f;
        minCos = fn_800A1418(owner->aim->viewAngle);
    }

    float bestDistSq = maxDistSq;
    int bestPriority = 6;
    int bestResult;  // not initialised in retail either

    SightMtx* bones = (SightMtx*)fn_8003A3F0(owner->model, owner->modelField, ModelAnimate(owner->model, 0, 0));

    // Look from the eye bone when the actor names one, else from the actor's own position.
    IntVec pos;
    int bone;
    if (QueryNameSent(owner->id, 0x832DF50A, &bone) != 0 && bone != -1) {
        SightMtx* eye = &bones[ModelFindBone(owner->model, bone)];
        pos.x = eye->pos.x;
        pos.y = eye->pos.y;
        pos.z = eye->pos.z;
        ActorAim(&aim.x, (Actor*)eye, 1);
    } else {
        pos.x = owner->cellX;
        pos.y = owner->cellY;
        pos.z = owner->cellZ;
        ActorAim(&aim.x, (Actor*)owner, 1);
    }

    // The actor can also give the height to look from.
    float height;
    if (QueryFloat(owner->id, 0x52AB9E79, &height) != 0) {
        pos.z = (int)height;
    }

    from.x = (float)pos.x;
    from.y = (float)pos.y;
    from.z = (float)pos.z;
    aim.z = 0;
    dir.x = (float)aim.x * (1.0f / 4096.0f);
    dir.y = (float)aim.y * (1.0f / 4096.0f);
    dir.z = (float)aim.z * (1.0f / 4096.0f);

    for (int i = 0; i < 16; i++) {
        ResetSlot1* record = &lbl_80449610[i];
        if (!FlagTest((u32*)&lbl_804D4820, i)) {
            continue;
        }
        if ((excludedFlags & record->flags) != 0 || requiredFlags != (requiredFlags & record->flags) ||
            owner->id == record->actor) {
            continue;
        }

        int priority = record->priority;
        int result = fn_800B21EC(owner, record->actor, &priority);
        if (result != 0 && priority == 5) {
            continue;
        }

        int target;
        if (QueryNameSent(record->actor, 0x273A5D, &target) != 0 && owner->target != 0 && target != 0) {
            if (owner->target == (void*)target) {
                continue;
            }
            if (priority > 1) {
                priority = 1;
            }
        }

        if (fn_80049940() != 0) {
            int team = PlayerTeam(HandleToPlayer(record->actor));
            int ownTeam = PlayerTeam(HandleToPlayer(OwnerId(owner)));
            if (ownTeam == team) {
                continue;
            }
            if (priority > 1 && (record->flags & 0x80) == 0) {
                priority = 1;
            }
        }

        if (priority > bestPriority) {
            continue;
        }
        if (record->actor != -1 && owner->callback != 0 && owner->callback(owner, record->actor) == 0) {
            continue;
        }

        // Horizontal distance only.
        offset.x = record->pos.x - from.x;
        offset.y = record->pos.y - from.y;
        offset.z = record->pos.z - from.z;
        offset.z = 0.0f;
        float distSq = LengthSq(&offset);
        if (owner->aim->typeId == 0x12EC1 && owner->field128 != 0x12EC1) {
            distSq *= 0.1f;
        }
        if (distSq > maxDistSq) {
            continue;
        }
        if (priority == bestPriority && priority == 1 && distSq > owner->radius * owner->radius &&
            ((result == 0 && bestResult == 1) || (result == bestResult && distSq > bestDistSq))) {
            continue;
        }

        // The view cone.
        offset.z = 0.0f;
        dir.z = 0.0f;
        VecNormalize(&offset, &offset);
        VecNormalize(&dir, &dir);
        float dot = offset.x * dir.x + offset.y * dir.y + offset.z * dir.z;
        if ((record->flags & 0x80) != 0) {
            minCos = -1.0f;
        }
        if (!(dot >= minCos)) {
            continue;
        }

        SightLine line;
        line.from.x = (int)from.x;
        line.from.y = (int)from.y;
        line.from.z = (int)from.z;
        line.to.x = (int)record->pos.x;
        line.to.y = (int)record->pos.y;
        line.to.z = (int)record->pos.z;

        if (NeoAgentIsCurrent((int)owner) == 0) {
            continue;
        }

        OwnerQuery msg;
        if (SendMsg(record->actor, 0x400, &msg) == 0 || msg.actor == 0) {
            continue;
        }

        // The current target is only checked every eighth frame.
        u32 traceFlags = 0x2000A200;
        int skip = 0;
        if (owner->slots[2].actorId == record->actor && (owner->slots[2].flags & 1) != 0 &&
            ((owner->id & 0xFFFFFF) + fn_80019A04()) % 8 != 0) {
            skip = 1;
        }
        if ((record->flags & 0x80) != 0) {
            traceFlags |= 0x80000000;
        }
        if (skip == 0) {
            if (fn_8001F928(owner, &line, traceFlags, owner->visCallback != 0 ? owner->visCallback : fn_800B466C,
                            (int)msg.actor) != 0) {
                continue;
            }
        }

        bestResult = result;
        bestDistSq = distSq;
        bestPriority = priority;
        *outPriority = priority;
        *outFlags = record->flags;
        *actorId = record->actor;
        outPos[0] = record->pos.x;
        outPos[1] = record->pos.y;
        outPos[2] = record->pos.z;
    }

    return bestPriority != 6;
}


static inline void FlagSet(u32* flags, int bit)
{
    flags[bit / 32] |= 1 << (bit & 31);
}

// Store a sight entry: refresh the entry whose actor/priority/flags triple
// matches, otherwise take the first free slot of the 16-entry table. Returns 1
// when the entry was stored, 0 when the table is full.
// fn_800B42E0: the float goes last in the source (every retail caller loads its ints before the lfs of the value)
extern "C" int fn_800B42E0(float* pos, int actor, int priority, u32 flags, float value)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (FlagTest((u32*)&lbl_804D4820, i) && lbl_80449610[i].actor == actor &&
            lbl_80449610[i].priority == priority && lbl_80449610[i].flags == flags) {
            lbl_80449610[i].pos.x = pos[0];
            lbl_80449610[i].pos.y = pos[1];
            lbl_80449610[i].pos.z = pos[2];
            lbl_80449610[i].value = value;
            return 1;
        }
    }

    for (i = 0; i < 16; i++) {
        if (!FlagTest((u32*)&lbl_804D4820, i)) {
            lbl_80449610[i].actor = actor;
            lbl_80449610[i].priority = priority;
            lbl_80449610[i].flags = flags;
            lbl_80449610[i].value = value;
            lbl_80449610[i].pos.x = pos[0];
            lbl_80449610[i].pos.y = pos[1];
            lbl_80449610[i].pos.z = pos[2];
            FlagSet((u32*)&lbl_804D4820, i);
            return 1;
        }
    }
    return 0;
}

// True unless `p` already names `value` (a zero word never matches).
extern "C" int fn_800B466C(u32* p, u32 value)
{
    u32 current = p[0];
    if (current == 0 || current != value) {
        return 1;
    }
    return 0;
}

// Ages the actor spheres, moves them to their actor's cell and draws them when the debug view is on.
extern "C" void fn_800B4414(float dt)
{
    int i;

    for (i = 0; i < 16; i++) {
        ResetSlot1* sphere = &lbl_80449610[i];
        if (FlagTest((u32*)&lbl_804D4820, i)) {
            sphere->value -= dt;
            if (sphere->value <= 0.0f) {
                BitClear((u32*)&lbl_804D4820, i);
            } else {
                OwnerQuery query;
                if (SendMsg(sphere->actor, 0x400, &query) != 0 && query.actor != 0) {
                    Owner* actor = (Owner*)query.actor;
                    sphere->pos.x = (int)actor->cellX;
                    sphere->pos.y = (int)actor->cellY;
                    sphere->pos.z = (int)actor->cellZ;
                } else {
                    BitClear((u32*)&lbl_804D4820, i);
                }
            }
        }
    }
    if (fn_800BA7FC(0x32) != 0) {
        u8 colors[5][4] = {{0xFF, 0, 0, 0x80}, {0xFF, 0, 0, 0x60}, {0xFF, 0x80, 0, 0x60},
                           {0xFF, 0xFF, 0, 0x60}, {0, 0xFF, 0, 0x60}};
        for (i = 0; i < 16; i++) {
            if (FlagTest((u32*)&lbl_804D4820, i)) {
                ResetSlot1* sphere = &lbl_80449610[i];
                u8* c = colors[sphere->priority];
                DebugDrawSphere(sphere->pos.x, sphere->pos.y, sphere->pos.z, 1000.0f, c[0], c[1], c[2], c[3]);
            }
        }
    }
}

// Type name of the AI_NEO_SOUND_DATA entity and the mask of its active records.
extern const char* lbl_804D2B88;
extern s32         lbl_804D4828;

// Load the AI_NEO_SOUND_DATA block: the type-name hash, the active-entry mask and the 0x200-byte target table.
// The position runs backwards after the tag, as compiled.
extern "C" int fn_800B4690(StreamData* stream)
{
    if (stream->position < 0x208) {
        return 1;
    }
    if (!StreamCheckTag(stream, lbl_804D2B88)) {
        return 1;
    }

    memcpy(&lbl_804D4828, stream->cursor, 4);
    stream->position -= 4;
    stream->cursor += 4;
    memcpy(lbl_804497D0, stream->cursor, 0x200);
    stream->position -= 0x200;
    stream->cursor += 0x200;
    return 1;
}

// Write the AI_NEO_SOUND_DATA block back into `stream`: the type-name hash,
// the active-entry mask and the 16 0x20-byte target records. Returns 1 in
// every case.
extern "C" int fn_800B47EC(StreamData* stream)
{
    if (stream->remaining < 0x208) {
        stream->status = 0;
        return 1;
    }

    u32 hash = StrHash(lbl_804D2B88);
    StreamWrite(stream, &hash, 4);
    StreamWrite(stream, &lbl_804D4828, 4);
    StreamWrite(stream, lbl_804497D0, 0x200);
    return 1;
}

// Search the 16 AI_NEO_SOUND_DATA records for the best target: the active
// entry whose flags contain `requiredFlags` and avoid `excludedFlags`, which is
// not the owner's own actor, is inside the record's radius and passes the
// owner's visibility callback. Writes the winner's actor id, position,
// priority and flags. Returns non-zero when an entry was accepted.
// fn_800B4944 (descriptive name: OwnerFindSoundTarget)
int OwnerFindSoundTarget(Owner* owner, int* actorId, float* pos, float* outPos,
                         int* outPriority, u32* outFlags, u32 requiredFlags,
                         u32 excludedFlags)
{
    int i;
    float bestValue = 0.0f;
    int bestPriority = 6;
    int bestResult;  // not initialised in retail either

    for (i = 0; i < 16; i++) {
        ResetSlot2* record = &lbl_804497D0[i];
        if (!FlagTest((u32*)&lbl_804D4828, i)) {
            continue;
        }
        if ((excludedFlags & record->flags) != 0 || requiredFlags != (requiredFlags & record->flags) ||
            owner->id == record->actor) {
            continue;
        }

        int priority = record->priority;
        int result = fn_800B21EC(owner, record->actor, &priority);
        if (result != 0 && priority == 5) {
            continue;
        }

        int target;
        if (QueryNameSent(record->actor, 0x273A5D, &target) != 0 && owner->target != 0 && target != 0) {
            if (owner->target == (void*)target) {
                continue;
            }
            if (priority > 1) {
                priority = 1;
            }
        }

        if (fn_80049940() != 0) {
            int team = PlayerTeam(HandleToPlayer(record->actor));
            int ownTeam = PlayerTeam(HandleToPlayer(OwnerId(owner)));
            if (ownTeam == team) {
                continue;
            }
            if (priority > 1) {
                priority = 1;
            }
        }

        if (priority > bestPriority) {
            continue;
        }
        if (record->actor != -1 && owner->callback != 0 && owner->callback(owner, record->actor) == 0) {
            continue;
        }

        // Squared distance from the search position.
        float dx = pos[0] - record->pos.x;
        float dy = pos[1] - record->pos.y;
        float dz = pos[2] - record->pos.z;
        float distSq = dx * dx + dy * dy + dz * dz;
        if (owner->aim->typeId == 0x12EC1 && owner->field128 != 0x12EC1) {
            distSq *= 0.01f;
        }
        if (distSq > record->radius * record->radius) {
            continue;
        }
        if (priority == bestPriority && priority == 1 && distSq > owner->radius * owner->radius &&
            ((result == 0 && bestResult == 1) || (result == bestResult && bestValue < record->value))) {
            continue;
        }

        bestResult = result;
        bestValue = record->value;
        bestPriority = priority;
        *outPriority = priority;
        *outFlags = record->flags;
        *actorId = record->actor;
        outPos[0] = record->pos.x;
        outPos[1] = record->pos.y;
        outPos[2] = record->pos.z;
    }

    return bestPriority != 6;
}

// Register a sound target: update the active record matching actor, priority,
// radius and flags, or fill the first free slot. Returns 1 on success.
// fn_800B4C50 (descriptive name: SoundTargetAdd)
extern "C" int fn_800B4C50(float* pos, int actor, int priority, u32 flags, float value, float radius)
{
    int i;

    for (i = 0; i < 16; i++) {
        if (FlagTest((u32*)&lbl_804D4828, i) && lbl_804497D0[i].actor == actor &&
            lbl_804497D0[i].priority == priority && lbl_804497D0[i].radius == radius &&
            lbl_804497D0[i].flags == flags) {
            lbl_804497D0[i].value = value;
            lbl_804497D0[i].pos.x = pos[0];
            lbl_804497D0[i].pos.y = pos[1];
            lbl_804497D0[i].pos.z = pos[2];
            return 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (!FlagTest((u32*)&lbl_804D4828, i)) {
            lbl_804497D0[i].value = value;
            lbl_804497D0[i].priority = priority;
            lbl_804497D0[i].radius = radius;
            lbl_804497D0[i].flags = flags;
            lbl_804497D0[i].actor = actor;
            lbl_804497D0[i].pos.x = pos[0];
            lbl_804497D0[i].pos.y = pos[1];
            lbl_804497D0[i].pos.z = pos[2];
            FlagSet((u32*)&lbl_804D4828, i);
            return 1;
        }
    }
    return 0;
}

// Ages the fixed debug spheres and draws them when the debug view is on.
extern "C" void fn_800B4D94(float dt)
{
    int i;

    for (i = 0; i < 16; i++) {
        ResetSlot2* sphere = &lbl_804497D0[i];
        if (FlagTest((u32*)&lbl_804D4828, i)) {
            sphere->value -= dt;
            if (sphere->value < 0.0f) {
                BitClear((u32*)&lbl_804D4828, i);
            }
        }
    }
    if (fn_800BA7FC(0x32) != 0) {
        u8 colors[5][4] = {{0xFF, 0, 0, 0x40}, {0xFF, 0, 0, 0x20}, {0xFF, 0x80, 0, 0x20},
                           {0xFF, 0xFF, 0, 0x20}, {0, 0xFF, 0, 0x20}};
        for (i = 0; i < 16; i++) {
            if (FlagTest((u32*)&lbl_804D4828, i)) {
                ResetSlot2* sphere = &lbl_804497D0[i];
                u8* c = colors[sphere->priority];
                DebugDrawSphere(sphere->pos.x, sphere->pos.y, sphere->pos.z, sphere->radius, c[0], c[1], c[2],
                                c[3]);
            }
        }
    }
}

// ---- static table resets (defined last so callers above do not inline them) ----

extern ResetSlot1 lbl_80449610[16];
extern ResetSlot2 lbl_804497D0[16];
extern float      lbl_804D6D64;
extern float      lbl_804D6D98;
extern s32        lbl_804D4820;
extern s32        lbl_804D4828;

void fn_800B4614()
{
    for (int i = 0; i < 16; i++) {
        lbl_80449610[i].value = lbl_804D6D64;
    }
    lbl_804D4820 = 0;
}

void fn_800B4EFC()
{
    for (int i = 0; i < 16; i++) {
        lbl_804497D0[i].value = lbl_804D6D98;
        lbl_804497D0[i].actor = -1;
    }
    lbl_804D4828 = 0;
}
