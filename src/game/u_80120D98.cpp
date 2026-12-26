// u_80120D98.cpp: the base object shield actor
// (0x80120D98-0x80121BB4). Names are descriptive guesses; the code is matched
// against the retail DOL.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

// --- shared types for this unit (names/types are descriptive guesses) ---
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

HazardSpline lbl_8039EED8[4] = {0};      // 0x8039EED8, shield slots, handed out by the bits of lbl_804D2E1C
s32 lbl_804D2E18 = 2200;                 // 0x804D2E18, radius of the shields
u32 lbl_804D2E1C[1] = {0};               // 0x804D2E1C, slots in use

s32 lbl_804D4CB0;                        // 0x804D4CB0, the radius message was sent
s8 lbl_804D4CB4;                         // 0x804D4CB4, lbl_804D4CB0 is initialised
s32 lbl_804D4CB8;                        // 0x804D4CB8, the hum is on
s8 lbl_804D4CBC;                         // 0x804D4CBC
s32 lbl_804D4CC0;                        // 0x804D4CC0, sound handle of the hum
s8 lbl_804D4CC4;                         // 0x804D4CC4

// The zone walk takes the walker as an int (see the retail mangled name).
typedef s32 (*ZoneNodeFn)(u32, u32, f32, s32);

void SplineBitClearSpan(int, int, int, u32*);
void SplineClearNameHashes(SplineNameEntry*, int);
void ZoneUpdate(void*, IVec3*);
void ZoneWalkNodes(ZoneList*, ZoneNodeFn, int);
void ActorUpdate(Actor*, f32);
s32 FxFind(const char*);
s32 HazardZoneNodeCheck(s32 unused, f32 dist, void* walker, void* owner);
extern "C" s32 SendMsg(s32, s32, void*);
void MineSlotsNotify(s32);
extern "C" void fn_8016EEF4(s32);
extern "C" s32 fn_8016F120(s32, void*);

// SendMsg fills the leading word of a payload; the caller fills the rest.
struct MsgReply {
    u32 size;
    s32 sender;
};
struct MsgEvent {
    u32 size;
    s32 on;
    s32 target;
    u32 event;
};

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// 0x8039F408: assets of the capture shields and their hum.
SplineNameEntry lbl_8039F408[9] = {
    {"SHEILD_BLUE", 0xD9044CBB},
    {"SHEILD_RED", 0xD9044CBB},
    {"SHEILD_GREEN", 0xD9044CBB},
    {"SHEILD_YELLOW", 0xD9044CBB},
    {"CAPTURE_hum", 0x92234D44},
};

struct HazardMsgData;
s32 HazardMsgHandler(Actor* self, s32 msg, HazardMsgData* data, s32 arg);
void HazardUpdate(Actor* self, f32 dt);
s32 HazardActorInit(Actor* self);
void HazardSplineReset(Actor* self);

// 0x8039F498: actor type.
struct HazardActorType {
    s32 unk0;
    const char* name;
    s32 (*msg)(Actor*, s32, HazardMsgData*, s32);
    void (*update)(Actor*, f32);
    s32 (*init)(Actor*);
    void* unk14;
    void (*destroy)(Actor*);
    void* unk1C[5];
};
HazardActorType lbl_8039F498 = {
    0, "Base Object Shield", HazardMsgHandler, HazardUpdate, HazardActorInit, 0, HazardSplineReset,
};

// Clears the actor's spline span and the shared spline name-hash table.
void HazardSplineReset(Actor* self) {
    SplineBitClearSpan((int)self->zone, (int)lbl_8039EED8, 0x14c, lbl_804D2E1C);
    SplineClearNameHashes(lbl_8039F408, 9);
}

// Tells the holder that the shield was captured (on) or released. Retail loads both handles before the test at
// both call sites, so this is an inline taking them as arguments.
static inline void HazardNotify(s32 to, s32 target, s32 on) {
    if (to != -1) {
        MsgEvent ev;

        ev.target = target;
        ev.event = 0xeb9ee198;
        ev.on = on;
        SendMsg(to, 0xc14, &ev);
    }
}

// Per-frame hazard update: zone walk, capture-hum sound, base actor update.
void HazardUpdate(Actor* self, f32 dt) {
    HazardSpline* zone = self->zone;

    if (lbl_804D4CBC == 0) {
        lbl_804D4CB8 = 1;
        lbl_804D4CBC = 1;
    }
    if (lbl_804D4CC4 == 0) {
        lbl_804D4CC0 = -2;
        lbl_804D4CC4 = 1;
    }
    if (zone != 0) {
        MsgReply reply;

        self->flags &= 0xddffffff;
        ZoneUpdate(&zone->zoneObj, &self->pos);
        ZoneWalkNodes((ZoneList*)&zone->zoneObj, (ZoneNodeFn)HazardZoneNodeCheck, (int)self);
        SendMsg(self->handle, 0x41a, &reply);
        if ((self->flags & 0x22000000) == 0x22000000) {
            HazardNotify(reply.sender, self->handle, 1);
            if (lbl_804D4CB8 != 0) {
                MineSlotsNotify(self->handle);
                fn_8016EEF4(lbl_804D4CC0);
            }
            lbl_804D4CB8 = 0;
        } else {
            HazardNotify(reply.sender, self->handle, 0);
            if (lbl_804D4CB8 == 0) {
                lbl_804D4CB8 = 1;
                lbl_804D2E18 = 0x898;
                lbl_804D4CC0 = fn_8016F120(FxFind("capture_hum"), &self->pos);
            }
        }
        if (lbl_804D4CB8 != 0 && lbl_804D4CC0 == -2) {
            lbl_804D4CC0 = fn_8016F120(FxFind("capture_hum"), &self->pos);
        }
        ActorUpdate(self, dt);
    }
}

// --- hazard actor support (names/types are descriptive guesses) ---

// Payload of the messages this actor receives; word 0 is the owning actor.
struct HazardMsgData {
    Actor* owner;  // 0x00
    s32 hash;      // 0x04
    s32 unk08;     // 0x08
    s32 value;     // 0x0C
    s32 unk10;     // 0x10
    s32 unk14;     // 0x14
    s32 state;     // 0x18
};

f32 ZoneObjectSetSlot18(ZoneObject*, f32);
void ZoneObjectSetSlot14(ZoneObject*, u32);
s32 ZoneListInit(ZoneList*);
void ZoneInit(void*, Actor*, IVec3*, void*, int, f32);
void* SplineSlotAlloc(void*, int, u32*, int);
u32 AssetFind(u32, u32);
void ModelNodeSetup(s32, s32, s32, s32);
int ActorDefaultMsg(Actor*, int, void*, int);
s32 ActorInitBase(Actor*);
extern "C" s32 fn_80019F88(void*, Actor*);
extern "C" s32 fn_800FC3B8(s32);
extern "C" char* fn_800FD3FC(s32);
extern "C" void fn_80037EC0(s32 model, s32 texture, s32 set, u8 r, u8 g, u8 b, u8 a);

// Gives the hazard's sprite the colour of the given variant (inlined per site).
static inline void HazardSetSprite(Actor* self, s32 index) {
    HazardSpline* slot = self->zone;
    s32 ready = fn_800FC3B8(10);

    if (slot == 0) {
        return;
    }
    s32 asset = AssetFind(0xd9044cbb, 0x46266b2);

    if (ready == 0) {
        fn_80037EC0(self->model, asset, 1, 0x80, 0x80, 0x80, 0xff);
    } else {
        f32* rgba = (float*)fn_800FD3FC(index);

        fn_80037EC0(self->model, asset, 1,
                    (s32)(f32)(255.0 * rgba[0]),
                    (s32)(f32)(255.0 * rgba[1]),
                    (s32)(f32)(255.0 * rgba[2]),
                    (s32)(f32)(255.0 * rgba[3]));
    }
    slot->color = (ready == 0) ? -1 : index;
    ZoneListInit((ZoneList*)&slot->zoneObj);
}

// Message handler of the hazard actor.
s32 HazardMsgHandler(Actor* self, s32 msg, HazardMsgData* data, s32 arg) {
    s32 color;
    Actor* owner = data->owner;

    switch (msg) {
    case 0x41e:
        if (owner->zone == 0) {
            return -1;
        }
        switch (data->hash) {
        case 0x9BD4EF06:
            data->value = owner->zone->color;
            return 1;
        case 0x5C8F66F9:
            data->value = 0x6CE2B7E8;
            return 1;
        }
        return 0;
    case 0x41d:
        if (fn_80019F88(data, owner) != 0) {
            return 1;
        }
        switch (data->hash) {
        case 0x9BD4EF06:
            color = data->value;
            HazardSetSprite(owner, color);
            return 1;
        case 0xE982E1E0:
            lbl_804D2E18 = data->value;
            for (s32 i = 0; i < 4; i++) {
                if ((1 << (i & 31)) & lbl_804D2E1C[i / 32]) {
                    ZoneObjectSetSlot18(&lbl_8039EED8[i].zoneObj, (f32)lbl_804D2E18);
                }
            }
            return 1;
        }
        return 0;
    case 0x400:
        ActorDefaultMsg(self, msg, data, arg);
        data->state = 2;
        return 1;
    case 0xc14:
    default:
        return ActorDefaultMsg(self, msg, data, arg);
    }
}

// Sends a keyed integer (message 0x41D). The payload's String reply is destroyed before the caller's next store.
static inline void HazardSendValue(s32 to, u32 hash, s32 value) {
    QueryMsg msg;

    msg.hash = hash;
    *(s32*)&msg.result = value;
    msg.unk8 = 0;
    SendMsg(to, 0x41d, &msg);
}

// Creates the hazard's spline slot, models and zone.
s32 HazardActorInit(Actor* self) {
    if (lbl_804D4CB4 == 0) {
        lbl_804D4CB0 = 0;
        lbl_804D4CB4 = 1;
    }
    if (lbl_804D4CB0 == 0) {
        HazardSendValue(0x4b000000, 0xE982E1E0, 0x898);
        lbl_804D4CB0 = 1;
    }

    s32 result = ActorInitBase(self);
    if (result == 0) {
        return 0;
    }

    HazardSpline* slot = (HazardSpline*)SplineSlotAlloc(lbl_8039EED8, sizeof(HazardSpline), lbl_804D2E1C, 4);
    if (slot == 0) {
        return -1;
    }
    slot->unk04 = -1;
    self->zone = slot;

    ModelNodeSetup(self->model, AssetFind(0xd9044cbb, 0xbe327ee8), 0, 1);
    ModelNodeSetup(self->model, AssetFind(0xd9044cbb, 0x8201dc23), 0, 1);
    ModelNodeSetup(self->model, AssetFind(0xd9044cbb, 0x08665215), 0, 1);
    ModelNodeSetup(self->model, AssetFind(0xd9044cbb, 0x22674382), 0, 1);

    switch (*self->typeId) {
    case 0xBF29ECA3:
    case 0xBC2AFFF2:
        HazardSetSprite(self, 2);
        break;
    case 0xA9FDE824:
    case 0x4D1F3EB5:
        HazardSetSprite(self, 3);
        break;
    case 0xD9891A40:
    case 0x6C0D7F31:
        HazardSetSprite(self, 1);
        break;
    case 0xF4763D0A:
    case 0x366E03DB:
        HazardSetSprite(self, 0);
        break;
    }

    ZoneInit(&slot->zoneObj, self, &self->pos, slot->zoneCtx, 0x10, 2200.0f);
    ZoneObjectSetSlot14(&slot->zoneObj, 0);
    return result;
}

// --- zone-node walk callback ---

extern "C" s32 fn_800F7A90(s32);
extern "C" s32 fn_800F81EC(s32);
extern "C" s32 fn_800F8130(s32, s32);
extern "C" double sqrt(double);
u32 Fn800F8A98(u32);

// An actor visited by the zone walk; 0x30 holds its query callback.
struct HazardWalkTarget {
    u8 pad00[0x30];
    s32 (*query)(s32, void*);  // 0x30
    u8 pad34[4];               // 0x34
    u32 kind;                  // 0x38
    u8 pad3C[0x5F0];
    s32 handle;                // 0x62C
};

// The hazard owner the walk callback was registered for.
struct HazardWalkOwner {
    u8 pad00[0x38];
    s32 handle;   // 0x38
    u8 pad3C[0x68];
    HazardSpline* zone; // 0xA4
    u8 padA8[0x4];
    u32 flags;    // 0xAC
};

// Single-precision square root. An inline of its own: retail has freed the stack slot of the argument's int-to-double
// conversion again before the result is converted back.
static inline f32 SqrtF(double x) {
    return (f32)sqrt(x);
}

// Whole distance of a squared one (0 when it is not positive).
static inline s32 DistFromSquared(f32 squared) {
    s32 value = (s32)squared;

    if (value <= 0) {
        return 0;
    }
    return (s32)SqrtF(value);
}

// Name hash of the key that opens the hazard: by colour when the option is on, the shared key otherwise.
static inline s32 HazardKeyHash(HazardSpline* slot) {
    if (slot == 0) {
        return -1;
    }
    if (fn_800FC3B8(10) == 0) {
        return fn_800F7A90(Fn800F8A98(0x6b4b4a10));
    }
    switch ((u32)slot->color) {
    default:
    case 1:
        return Fn800F8A98(0x6b4b4a10);
    case 0:
        return Fn800F8A98(0x114f1979);
    case 2:
        return Fn800F8A98(0x21425b82);
    case 3:
        return Fn800F8A98(0xfad5ac93);
    case 4:
        return Fn800F8A98(0x6ba1bc35);
    case 5:
        return Fn800F8A98(0xdbec014d);
    case 6:
        return Fn800F8A98(0xe54b6bdb);
    case 7:
        return Fn800F8A98(0x154f7c95);
    }
}

// Message 0x6705: asks a character for its key inventory.
struct HazardKeyQuery {
    HazardWalkTarget* actor; // 0x00
    s32 inventory;           // 0x04, reply
    s32 unk08[2];            // 0x08
};

// Zone-node walk callback: refreshes the hazard radius from the walker's
// distance and checks whether the walker carries the hazard's type hash.
s32 HazardZoneNodeCheck(s32 unused, f32 dist, void* walkerPtr, void* ownerPtr) {
    HazardWalkTarget* walker = (HazardWalkTarget*)walkerPtr;
    HazardWalkOwner* owner = (HazardWalkOwner*)ownerPtr;
    HazardKeyQuery query;

    if (owner == 0) {
        return -1;
    }
    if (dist > (f32)(lbl_804D2E18 * lbl_804D2E18)) {
        if ((s32)(walker->kind >> 24) == 2) {
            if (walker->handle != owner->handle) {
                return 1;
            }
            lbl_804D2E18 = DistFromSquared(dist);
        }
    }
    query.actor = walker;
    if (walker->query(0x6705, &query) != 0) {
        s32 inventory = query.inventory;
        s32 hash = HazardKeyHash(owner->zone);
        s32 count = fn_800F81EC(inventory);

        if (fn_800FC3B8(10) == 0) {
            for (s32 i = 0; i < count; i++) {
                if (hash == fn_800F7A90(fn_800F8130(inventory, i))) {
                    owner->flags |= 0x22000000;
                    return 0;
                }
            }
        } else {
            for (s32 i = 0; i < count; i++) {
                if (hash == fn_800F8130(inventory, i)) {
                    owner->flags |= 0x22000000;
                    return 0;
                }
            }
        }
    }
    owner->flags &= 0xdfffffff;
    return 1;
}
