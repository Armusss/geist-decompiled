// u_80121BB4.cpp: hazard spline zones (0x80121BB4-0x8012318C), split from u_80120D98.cpp: .sdata2 repeats 0.0f and starts a
// new group here, and the file ends with its Buffer template functions. Names are descriptive guesses.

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

// --- hazard spline-zone creation ---

void ZoneInit(void*, Actor*, IVec3*, void*, int, f32);
u32 ZoneObjectSetSlot14(ZoneObject*, u32);
f32 ZoneObjectSetSlot18(ZoneObject*, f32);
s32 ZoneListInit(ZoneList*);
void ZoneUpdate(void*, IVec3*);
typedef s32 (*ZoneNodeFn)(u32, u32, f32, s32);
void ZoneWalkNodes(ZoneList*, ZoneNodeFn, int);
extern "C" s32 SendMsg(s32, s32, void*);

void* VAlloc(s32 size);
struct HazardSplineActor;
struct HazardSplineZone;
s32 HazardSplineZoneCheck(s32, f32, HazardSplineActor*, HazardSplineZone*);
void ZoneSetCallback(void*, s32, s32 (*)(s32, Actor*, Actor*), s32, Actor*);

// Dynamic list of hazard spline instances. The file's vtables 0x8039F4E8 (base array) and 0x8039F508 (this
// list) hold the four overrides below; see BufferPtrArray in game/bufarray.h for the shared shape.
class HazardZoneBase : public Buffer {
public:
    HazardZoneBase() {}
    virtual ~HazardZoneBase() { Free(); }

    u32 Count() const { return (u32)mLength >> 2; }
    void Resize(int bytes)
    {
        if (mOwned < (u32)(bytes + GetSpan())) {
            fn_8028B5FC(this, bytes, 1);
        }
        mLength = bytes;
    }
    HazardSplineZone** Begin() const { return (HazardSplineZone**)mUnk0C; }
    HazardSplineZone*& operator[](int i) const { return ((HazardSplineZone**)mUnk0C)[i]; }
    HazardSplineZone** End() const { return (HazardSplineZone**)(mUnk0C + mLength); }
};
class HazardZoneBuffer : public HazardZoneBase {
public:
    HazardZoneBuffer() {}
    virtual ~HazardZoneBuffer();
};
extern HazardZoneBuffer* lbl_804D4CC8;
extern s32 lbl_804D4CCC;

// The 0x4CC-byte hazard spline instance created for one zone.
struct HazardSplineZone {
    s32 id;          // 0x000
    Vec3 pos;        // 0x004
    s32 unk10;       // 0x010
    f32 unk14;       // 0x014
    f32 unk18;       // 0x018
    f32 unk1C;       // 0x01C
    f32 unk20;       // 0x020
    f32 unk24;       // 0x024
    f32 unk28;       // 0x028
    ZoneObject zone; // 0x02C
    s32 unk68;       // 0x068
    s32 unk6C;       // 0x06C
    f32 unk70;       // 0x070
    s32 unk74;       // 0x074
    s32 unk78;       // 0x078
    s32 unk7C;       // 0x07C
    s32 unk80;       // 0x080
    u8 buf84[0x40];  // 0x084
    u8 padC4[0x3C0]; // 0x0C4
    f32 unk484;      // 0x484
    f32 unk488;      // 0x488
    f32 unk48C;      // 0x48C
    u8 pad490[0x3C]; // 0x490
};

// Allocates and initialises one hazard spline zone; returns its serial number.
s32 HazardSplineZoneCreate(Actor* owner, s32 flag6, f32* vec, s32 flag8, f32 p1, f32 p2, f32 p3,
                           f32 p4) {
    HazardSplineZone* obj = (HazardSplineZone*)VAlloc(0x4cc);

    if (obj == 0) {
        return -1;
    }
    HazardSplineZone** slot = (HazardSplineZone**)lbl_804D4CC8->Insert((char*)lbl_804D4CC8->End(), 4);
    *slot = obj;

    s32 id = ++lbl_804D4CCC;
    obj->id = id;
    obj->unk10 = 1;
    obj->unk14 = p3;
    obj->unk18 = p4;
    obj->unk28 = 0.0f;
    obj->unk68 = flag8;
    obj->unk24 = 3.4028235e38f;
    obj->unk6C = flag6;
    obj->unk484 = p1;
    obj->unk488 = p2;
    obj->unk48C = 1.0f;
    obj->unk78 = 1;
    obj->unk7C = 0;
    obj->unk80 = 0;
    obj->pos.x = vec[0];
    obj->pos.y = vec[1];
    obj->pos.z = vec[2];

    s32 iv[3];
    iv[0] = (s32)vec[0];
    iv[1] = (s32)vec[1];
    iv[2] = (s32)vec[2];

    ZoneInit(&obj->zone, owner, (IVec3*)iv, obj->buf84, 0x40, p2);
    ZoneSetCallback(&obj->zone, (s32)HazardSplineZoneCheck,
                    (s32(*)(s32, Actor*, Actor*))HazardSplineZoneCheck, 0, (Actor*)obj);
    ZoneObjectSetSlot14(&obj->zone, 0);
    return lbl_804D4CCC;
}

// Creates one hazard spline zone from an integer position vector and seven
// spline parameters; returns its serial number.
s32 HazardCreateSpline(Actor* owner, s32 typeA, Vec3* vec, s32 typeB, f32 p1, f32 p2, f32 p3,
                       f32 p4, f32 p5, f32 p6, f32 p7) {
    HazardSplineZone* obj = (HazardSplineZone*)VAlloc(0x4cc);

    if (obj == 0) {
        return -1;
    }
    HazardSplineZone** slot = (HazardSplineZone**)lbl_804D4CC8->Insert((char*)lbl_804D4CC8->End(), 4);
    *slot = obj;

    f32 base = 0.0f;
    s32 id = ++lbl_804D4CCC;
    obj->id = id;
    obj->unk10 = 0;
    obj->unk14 = p3;
    obj->unk18 = p4;
    obj->unk28 = base;
    obj->unk68 = typeB;
    obj->unk24 = p7;
    obj->unk6C = typeA;
    obj->unk484 = p1;
    obj->unk488 = p2;
    obj->unk48C = p2 - p1;
    obj->unk78 = 1;
    obj->unk7C = 0;
    obj->unk80 = 0;
    obj->unk70 = base;
    obj->unk74 = -1;
    obj->unk1C = p5;
    obj->unk20 = p6;
    obj->pos.x = vec->x;
    obj->pos.y = vec->y;
    obj->pos.z = vec->z;

    s32 iv[3];
    iv[0] = (s32)vec->x;
    iv[1] = (s32)vec->y;
    iv[2] = (s32)vec->z;

    ZoneInit(&obj->zone, owner, (IVec3*)iv, obj->buf84, 0x40, p1);
    ZoneSetCallback(&obj->zone, (s32)HazardSplineZoneCheck, 0, 0, (Actor*)obj);
    ZoneObjectSetSlot14(&obj->zone, 0);
    return lbl_804D4CCC;
}

// Creates a hazard spline zone whose spline values come from the shared
// tables; returns its serial number.
s32 HazardCreate(Actor* owner, s32 typeA, Vec3* vec, s32 typeB, s32 typeC, f32 p1, f32 p2,
                 f32 p3, f32 p4) {
    HazardSplineZone* obj = (HazardSplineZone*)VAlloc(0x4cc);

    if (obj == 0) {
        return -1;
    }
    HazardSplineZone** slot = (HazardSplineZone**)lbl_804D4CC8->Insert((char*)lbl_804D4CC8->End(), 4);
    *slot = obj;

    s32 id = ++lbl_804D4CCC;
    obj->id = id;
    obj->unk10 = 1;
    obj->unk14 = p3;
    obj->unk18 = p4;
    obj->unk28 = 0.0f;
    obj->unk68 = typeB;
    obj->unk24 = 3.4028235e38f;
    obj->unk6C = typeA;
    obj->unk484 = p1;
    obj->unk488 = p2;
    obj->unk48C = 1.0f;
    obj->unk78 = 1;
    obj->unk7C = typeC;
    obj->unk80 = 0;
    obj->pos.x = vec->x;
    obj->pos.y = vec->y;
    obj->pos.z = vec->z;

    s32 iv[3];
    iv[0] = (s32)vec->x;
    iv[1] = (s32)vec->y;
    iv[2] = (s32)vec->z;

    ZoneInit(&obj->zone, owner, (IVec3*)iv, obj->buf84, 0x40, p2);
    ZoneSetCallback(&obj->zone, (s32)HazardSplineZoneCheck, (s32(*)(s32, Actor*, Actor*))HazardSplineZoneCheck, 0,
                    (Actor*)obj);
    ZoneObjectSetSlot14(&obj->zone, 0);
    return lbl_804D4CCC;
}

// Creates a hazard spline zone from an integer position vector and seven
// spline parameters, selecting the sprite set from typeC; returns its serial
// number. The symbol stays the placeholder fn_80122108: other units
// (u_80285ACC, u_80247EB0) call it through extern "C" declarations of that name.
extern "C" s32 fn_80122108(Actor* owner, s32 typeA, Vec3* vec, s32 typeB, s32 typeC, f32 p1, f32 p2,
                        f32 p3, f32 p4, f32 p5, f32 p6, f32 p7) {
    HazardSplineZone* obj = (HazardSplineZone*)VAlloc(0x4cc);

    if (obj == 0) {
        return -1;
    }
    HazardSplineZone** slot = (HazardSplineZone**)lbl_804D4CC8->Insert((char*)lbl_804D4CC8->End(), 4);
    *slot = obj;

    f32 base = 0.0f;
    s32 id = ++lbl_804D4CCC;
    obj->id = id;
    obj->unk10 = 0;
    obj->unk14 = p3;
    obj->unk18 = p4;
    obj->unk28 = base;
    obj->unk68 = typeB;
    obj->unk24 = p7;
    obj->unk6C = typeA;
    obj->unk484 = p1;
    obj->unk488 = p2;
    obj->unk48C = p2 - p1;
    obj->unk78 = 1;
    obj->unk7C = typeC;
    obj->unk80 = 0;
    obj->unk70 = base;
    obj->unk74 = -1;
    obj->unk1C = p5;
    obj->unk20 = p6;
    obj->pos.x = vec->x;
    obj->pos.y = vec->y;
    obj->pos.z = vec->z;

    s32 iv[3];
    iv[0] = (s32)vec->x;
    iv[1] = (s32)vec->y;
    iv[2] = (s32)vec->z;

    ZoneInit(&obj->zone, owner, (IVec3*)iv, obj->buf84, 0x40, p1);
    ZoneSetCallback(&obj->zone, (s32)HazardSplineZoneCheck, 0, 0, (Actor*)obj);
    ZoneObjectSetSlot14(&obj->zone, 0);
    return lbl_804D4CCC;
}

void ZoneFlagSet(ZoneList*, s32, s32);

// Sets the given flags on the hazard spline zone with the given serial number.
void HazardSetFlag(s32 id, s32 flagA, s32 flagB) {
    HazardSplineZone* found = 0;
    HazardSplineZone** end = lbl_804D4CC8->End();
    HazardSplineZone* z;
    HazardSplineZone** p = lbl_804D4CC8->Begin();

    for (; p != end; p++) {
        z = *p;
        if (z->id - id == 0) {
            found = z;
            break;
        }
    }
    if (found != 0) {
        ZoneFlagSet((ZoneList*)&found->zone, flagA, flagB);
    }
}

// Frees the hazard spline with serial number id and removes it from the list.
void HazardDestroy(s32 id) {
    HazardSplineZone** p = lbl_804D4CC8->Begin();
    HazardSplineZone** end = lbl_804D4CC8->End();

    while (p != end) {
        HazardSplineZone* obj = *p;
        if (obj->id - id == 0) {
            VFree(obj);
            lbl_804D4CC8->Erase((char*)p, 4);
            return;
        }
        p++;
    }
}

// Moves the hazard spline with serial number id to the given position.
void HazardMove(s32 id, Vec3* pos) {
    HazardSplineZone* found = 0;
    HazardSplineZone** end = lbl_804D4CC8->End();
    HazardSplineZone* z;
    HazardSplineZone** p = lbl_804D4CC8->Begin();

    for (; p != end; p++) {
        z = *p;
        if (z->id - id == 0) {
            found = z;
            break;
        }
    }
    if (found != 0) {
        found->pos.x = pos->x;
        found->pos.y = pos->y;
        found->pos.z = pos->z;
    }
}

// Enables or disables the hazard spline with serial number id.
void HazardSetActive(s32 id, s32 active) {
    HazardSplineZone* found = 0;
    HazardSplineZone** end = lbl_804D4CC8->End();
    HazardSplineZone* z;
    HazardSplineZone** p = lbl_804D4CC8->Begin();

    for (; p != end; p++) {
        z = *p;
        if (z->id - id == 0) {
            found = z;
            break;
        }
    }
    if (found == 0) {
        return;
    }
    if (active != 0) {
        found->unk78 = 1;
    } else {
        found->unk78 = 0;
    }
}

// Frees every hazard spline instance and clears the list.
void HazardSplineClearAll() {
    while (lbl_804D4CC8->Count() != 0) {
        VFree(*lbl_804D4CC8->Begin());
        lbl_804D4CC8->Erase((char*)lbl_804D4CC8->Begin(), 4);
    }
    delete lbl_804D4CC8;
}

// Destructor of the hazard spline-instance list (the deleting-destructor slot
// of its vtable): tears down the engine base object and releases the storage.

HazardZoneBuffer::~HazardZoneBuffer() {
}

// Draws a debug wire sphere for every hazard spline instance in the list; the
// first flag gates the whole debug view.
extern s32 lbl_804D4CD0;
void DebugDrawSphereWire(int, int, int, f32, f32, f32, f32);

void HazardDebugDrawSpheres() {
    HazardSplineZone** p = lbl_804D4CC8->Begin();

    if (lbl_804D4CD0 == 0) {
        return;
    }
    for (; p != lbl_804D4CC8->End(); p++) {
        HazardSplineZone* obj = *p;
        s32 r;
        s32 g;
        s32 b;

        if (obj->unk78 == 1) {
            r = 0xff;
            g = 0xa0;
            b = 0;
        } else {
            r = 0xa0;
            g = 0xff;
            b = 0;
        }
        DebugDrawSphereWire(r, g, b, obj->pos.x, obj->pos.y, obj->pos.z, obj->zone.radius);
    }
}

// --- per-frame update of every live hazard spline instance ---

extern float lbl_804D2E28;   // global time scale / last delta
extern Vec3 lbl_80345980;    // shared constant vector
extern "C" float fn_802A2080();
extern "C" s32 fn_8001A30C(f32, s32, Vec3*, Vec3*, u32, void*, void*);
struct HazardSplineQuery;
s32 HazardSplineProximityFx(HazardSplineQuery*, HazardSplineZone*);

// Advances every live hazard spline instance by dt: grows its lifetime timer,
// follows the zone it sits in, triggers the expiry message and finally drops
// the splines whose lifetime ran out. Returns 1.
s32 HazardSplineUpdateAll(f32 dt) {
    u32 i;
    HazardSplineZone* obj;
    HazardSplineZone** p;

    lbl_804D2E28 = dt;
    for (i = 0; i < lbl_804D4CC8->Count(); i++) {
        obj = (*lbl_804D4CC8)[i];

        if (obj->unk78 == 0) {
            continue;
        }
        if (obj->unk80 != 0) {
            obj->unk28 += dt * fn_802A2080();
        } else {
            obj->unk28 += dt;
        }
        switch (obj->unk10) {
        case 1: {
            IVec3 pos;

            pos.x = (s32)obj->pos.x;
            pos.y = (s32)obj->pos.y;
            pos.z = (s32)obj->pos.z;
            ZoneUpdate(&obj->zone, &pos);
            break;
        }
        case 2: {
            IVec3 pos;

            pos.x = (s32)obj->pos.x;
            pos.y = (s32)obj->pos.y;
            pos.z = (s32)obj->pos.z;
            ZoneUpdate(&obj->zone, &pos);
            break;
        }
        case 0:
        default: {
            Vec3 zero = lbl_80345980;
            IVec3 pos;
            f32 value = obj->unk48C * (obj->unk28 / obj->unk24) + obj->unk484;

            pos.x = (s32)obj->pos.x;
            pos.y = (s32)obj->pos.y;
            pos.z = (s32)obj->pos.z;
            ZoneObjectSetSlot18(&obj->zone, value);
            ZoneUpdate(&obj->zone, &pos);
            if (obj->unk74 != -1) {
                if (obj->unk70 <= 0.0f) {
                    fn_8001A30C(value, 0, &obj->pos, &zero, 0x82000000, (void*)HazardSplineProximityFx, obj);
                    obj->unk70 = 120.0f;
                } else {
                    obj->unk70 -= dt;
                }
            }
            break;
        }
        }
    }

    p = lbl_804D4CC8->Begin();
    while (p != lbl_804D4CC8->End()) {
        obj = *p;
        if (3.4028235e38f != obj->unk24 && obj->unk28 >= obj->unk24) {
            VFree(obj);
            lbl_804D4CC8->Erase((char*)p, 4);
        } else {
            p++;
        }
    }
    return 1;
}

// No-op hook kept for the spline code path that used to do work here.
void HazardSplineNoop() {}

// Initialises the global list of hazard spline instances: allocates the list
// object, sizes it and clears its used length.
s32 HazardZoneBufferInit() {
    lbl_804D4CCC = 0;

    lbl_804D4CC8 = new HazardZoneBuffer;
    lbl_804D4CC8->Resize(0);
    return 1;
}

// Base class of the hazard spline-instance list: its destructor tears down the
// engine base object and, when the delete flag is set, releases the storage.
class HazardZoneList : public Buffer {
public:
    virtual ~HazardZoneList();
    static void operator delete(void* p) { VFree(p); }
};

HazardZoneList::~HazardZoneList() {
    Free();
}

// --- spline zone proximity-effect callback ---

// Positions the spline zone probes against; the zone centre is compared with
// near, while from/to become the two endpoints of the spawned effect.
struct HazardSplineQuery {
    u8 pad00[0x10];
    Vec3 near;  // 0x10
    Vec3 from;  // 0x1C
    Vec3 to;    // 0x28
};

extern "C" int rand(void);
extern "C" void fn_80227DD8(f32, Vec3*, Vec3*, u8, u8, u8, s32, f32, f32, f32);
extern float lbl_804D2E20;
extern float lbl_804D2E24;

// C stand-in for the approved FastSqrt asm block (ps_rsqrte/ps_res), which may only be used once the whole
// unit matches.
static inline f32 HazardSqrt(f32 x) {
    f32 r;

    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = (f32)__fres((f32)__frsqrte(x));
    }
    return r;
}

// Spawns the spline's proximity effect when the queried point lies inside the
// spline's current radius. Returns 1.
s32 HazardSplineProximityFx(HazardSplineQuery* query, HazardSplineZone* zone) {
    Vec3 from;
    Vec3 to;

    from.x = query->from.x;
    from.y = query->from.y;
    from.z = query->from.z;
    to.x = query->to.x;
    to.y = query->to.y;
    to.z = query->to.z;

    u8 r;
    u8 g;
    u8 b;

    r = g = b = rand() % 16 + 16;

    f32 dx = zone->pos.x - query->near.x;
    f32 dy = zone->pos.y - query->near.y;
    f32 dz = zone->pos.z - query->near.z;
    f32 reach = zone->unk48C * (zone->unk28 / zone->unk24) + zone->unk484;

    fn_80227DD8(HazardSqrt(reach * reach - (dx * dx + dy * dy + dz * dz)), &from, &to, r, g, b,
                zone->unk74, 500.0f, 5000.0f, 3000.0f);
    return 1;
}

// --- spline zone hit callback ---

// The actor a spline zone tests against; 0x30 holds its message callback.
struct HazardSplineActor {
    u8 pad00[0x24];
    IVec3 pos;                     // 0x24
    void (*callback)(s32, void*);  // 0x30
    u8 pad34[0x4];
    u32 kind;                      // 0x38
    s32 unk3C;                     // 0x3C
    u8 pad40[0x44];
    s32* typeId;                   // 0x84
};

// Probe positions handed to the collision test.
struct SplineProbe {
    IVec3 zone;   // 0x00
    IVec3 actor;  // 0x0C
};

// Payload of message 0x416 (0x10 bytes): asks an object who it acts for.
struct SplineOwnerQuery {
    s32 reply;      // 0x00
    s32 unk04[3];   // 0x04
};

// Payload of message 0x408 (collision query).
struct SplineQueryMsg {
    HazardSplineActor* actor;  // 0x00
    s32 unk04;                 // 0x04
    s32 unk08;                 // 0x08
    u8 pad0C[4];               // 0x0C
    IVec3 pos;                 // 0x10
};

// Payload of message 0x407 (hit event).
struct SplineHitEvent {
    HazardSplineActor* actor;    // 0x00
    s32 reply;                   // 0x04
    s32 id;                      // 0x08
    f32 v1;                      // 0x0C
    f32 v2;                      // 0x10
    s32 type;                    // 0x14
    IVec3 zone;                  // 0x18
    u8 pad24[0xC];               // 0x24
    IVec3 delta;                 // 0x30
    u8 pad3C[0x8];               // 0x3C
    s32 unk44;                   // 0x44
    s32 unk48;                   // 0x48
    f32 unk4C;                   // 0x4C
    f32 unk50;                   // 0x50
    u8 pad54[0xC];               // 0x54
};

float RangeValueDistance2D(void* self);
extern "C" s32 fn_8001F928(s32, void*, u32, void*, void*);

// Hit record handed to the collision-test callback (0x48 bytes); the callback
// copies it verbatim into the caller's result buffer.
struct SplineHitData {
    Actor* actor;  // 0x00
    s32 unk04;     // 0x04
    s32 unk08;     // 0x08
    u32 flags;     // 0x0C
    s32 unk10;     // 0x10
    s32 unk14;     // 0x14
    s32 unk18;     // 0x18
    s32 unk1C;     // 0x1C
    s32 unk20;     // 0x20
    s32 unk24;     // 0x24
    Vec4 unk28;    // 0x28: copied as one 16-byte struct
    s32 unk38;     // 0x38
    Vec3 unk3C;    // 0x3C: copied as one 12-byte struct
};

// Context registered with the collision test: the spline zone, the actor that
// was tested and where the resulting hit record has to be written.
struct SplineHitCtx {
    HazardSplineZone* zone;    // 0x00
    HazardSplineActor* actor;  // 0x04
    SplineHitData* result;     // 0x08
};

// Collision-test callback: rejects the hit when the zone does not belong to the
// tested actor or when the actor's bone capsule misses the spline, otherwise
// copies the hit record out. Returns 1 when the hit has to be discarded.
s32 HazardSplineProbeFilter(SplineHitData* hit, SplineHitCtx* ctx);

static inline f32 HazardMax(f32 a, f32 b) { return a > b ? a : b; }

static inline f32 HazardClamp(f32 v, f32 lo, f32 hi) { return v < lo ? lo : v > hi ? hi : v; }

// Zone hit callback: refreshes the spline radius from the probe distance,
// tests the colliding actor and sends it the resulting hit message. Returns 1.
s32 HazardSplineZoneCheck(s32 event, f32 distSq, HazardSplineActor* actor, HazardSplineZone* zone) {
    if (zone == 0) {
        return 1;
    }
    if (actor == 0) {
        return 1;
    }
    s32 kind = actor->kind >> 24;

    if (kind != 2 && kind != 0x13 && kind != 1) {
        return 1;
    }
    if (kind == 1 && actor->typeId != 0 && actor->typeId[1] == 0x7e9acc12) {
        return 1;
    }

    f32 inner = zone->unk484;
    f32 outer = zone->unk488;
    f32 v1;
    f32 v2;
    f32 radius = RangeValueDistance2D(actor);
    f32 dist = HazardMax(HazardSqrt(distSq) - radius, 0.0f);

    if (dist > outer) {
        return 1;
    }
    if (dist <= inner) {
        v1 = zone->unk14;
        v2 = zone->unk1C;
    } else {
        f32 t = HazardClamp((dist - inner) / (outer - inner), 0.0f, 1.0f);

        v1 = zone->unk14 * (1.0f - t) + zone->unk18 * t;
        v2 = zone->unk1C * (1.0f - t) + zone->unk20 * t;
    }
    if (zone->unk10 == 1) {
        v1 *= 0.001f * lbl_804D2E28;
    }

    SplineHitEvent ev;
    SplineHitData result;
    SplineProbe probe;
    SplineQueryMsg query;
    SplineOwnerQuery source;
    SplineHitCtx ctx;

    source.reply = 0;
    SendMsg(zone->unk6C, 0x416, &source);

    probe.zone.x = (s32)zone->pos.x;
    probe.zone.y = (s32)zone->pos.y;
    probe.zone.z = (s32)zone->pos.z;
    probe.actor.x = actor->pos.x;
    probe.actor.y = actor->pos.y;
    probe.actor.z = actor->pos.z;
    ctx.actor = actor;
    ctx.zone = zone;
    ctx.result = &result;

    if (zone->unk68 == 0x2efc66ca && (s32)(actor->kind >> 24) != 2) {
        v1 = 0.0f;
    }

    query.actor = actor;
    query.unk04 = 0;
    query.unk08 = -1;
    query.pos.x = (s32)zone->pos.x;
    query.pos.y = (s32)zone->pos.y;
    query.pos.z = (s32)zone->pos.z;
    if (SendMsg(actor->kind, 0x408, &query) != 0 && query.unk04 != 0) {
        ev.reply = source.reply;
        ev.id = zone->unk6C;
        ev.v1 = v1;
        ev.v2 = v2;
        ev.type = zone->unk68;
        ev.unk4C = lbl_804D2E20;
        ev.unk50 = lbl_804D2E24;
        ev.unk44 = query.unk08;
        ev.actor = actor;
        ev.zone.x = 0;
        ev.zone.y = 0;
        ev.zone.z = 0;
        ev.delta.x = 0;
        ev.delta.y = 0;
        ev.delta.z = 0;
        actor->callback(0x407, &ev);
    } else if (fn_8001F928(zone->zone.unk10, &probe, 0x12002000, (void*)HazardSplineProbeFilter, &ctx) == 0) {
        ev.reply = source.reply;
        ev.id = zone->unk6C;
        ev.v1 = v1;
        ev.v2 = v2;
        ev.type = zone->unk68;
        ev.unk48 = result.flags;
        ev.unk4C = lbl_804D2E20;
        ev.unk50 = lbl_804D2E24;
        ev.unk44 = result.unk14;
        ev.actor = actor;
        ev.zone.x = (s32)zone->pos.x;
        ev.zone.y = (s32)zone->pos.y;
        ev.zone.z = (s32)zone->pos.z;
        ev.delta.x = actor->pos.x - ev.zone.x;
        ev.delta.y = actor->pos.y - ev.zone.y;
        ev.delta.z = actor->pos.z - ev.zone.z;
        actor->callback(0x407, &ev);
    }
    return 1;
}

// Bone-local probe point filled in by the collision test (0x18 bytes).
struct HazardProbePoint {
    f32 pos[3];     // 0x00
    f32 unk0C[3];   // 0x0C
};

void ActorGetMatrix(Mtx34*, const Actor*);
struct Box;
int ModelBoneHitCapsule(Box* box, Mtx34* mtx, f32 radius, Vec3* center);
extern "C" void fn_8016D864(HazardProbePoint*, s32);

// Spline collision-test callback (the probe filter registered by
// HazardSplineZoneCheck): drops hits that do not belong to the tested zone or
// that miss the spline's bone capsule, otherwise copies the hit record into the
// caller's result buffer. Returns 1 when the hit has to be discarded.
s32 HazardSplineProbeFilter(SplineHitData* hit, SplineHitCtx* ctx) {
    if (ctx == 0) {
        return 1;
    }
    if (hit == 0) {
        return 1;
    }
    if ((hit->flags & 0x200) != 0) {
        return 0;
    }

    HazardSplineActor* actor = (HazardSplineActor*)hit->actor;

    if (actor != 0) {
        Mtx34 matrix;
        HazardProbePoint point;

        ActorGetMatrix(&matrix, (Actor*)actor);
        fn_8016D864(&point, *(s32*)((u8*)actor + 0x40));
        if (actor != ctx->actor && (s32)actor->kind != ctx->zone->unk7C &&
            ModelBoneHitCapsule((Box*)&point, &matrix, 0.0f,
                                (Vec3*)&ctx->zone->pos) == 0) {
            return 1;
        }
    }
    *ctx->result = *hit;
    return 0;
}

// Quiesces the hazard spline storage pool, then releases the 4-byte-aligned
// range [start, start + size).
// The array overrides call the ScreenEffectBuffer versions directly.
void HazardSplineRangeReset(u8* start, u8* end);

void HazardSplineBufferClear(s32 self, u8* start, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)start, size);
    HazardSplineRangeReset(start, start + (size & 0xfffffffc));
}

// Quiesces the 4-byte-aligned prefix of the source range, then copies `size`
// bytes from src to dst.
void HazardBlockRangeReset(u8* start, u8* end);

void HazardBlockCopy(void* dst, u8* src, u32 size) {
    u32 start = (u32)src;

    HazardBlockRangeReset((u8*)start, (u8*)(start + (size & 0xfffffffc)));
    ((ScreenEffectBuffer*)dst)->ScreenEffectBuffer::Append((unsigned char*)src, size);
}

// Granularity, in bytes, of the block copy helpers above.
s32 HazardBlockAlign(void) { return 4; }

// Walks the 4-byte-aligned spline pool range [start, end) one word at a time.
// The per-word step does nothing for this pool, so only the counter is left.
void HazardSplineRangeReset(u8* start, u8* end) {
    u8* p;

    for (p = start; p < end; p += 4) {
    }
}

// Same walk as HazardSplineRangeReset, for the block-copy source range.
void HazardBlockRangeReset(u8* start, u8* end) {
    u8* p;

    for (p = start; p < end; p += 4) {
    }
}
