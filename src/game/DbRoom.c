// DbRoom.c: the room database ("Loaded Rooms" debug page, DbRoom.c asserts) 0x80019A04-0x8002388C.
// Rooms (0x68 bytes each) hold a name, a bounding box, a list of portals and a link chain; the file finds
// rooms by name hash or position, tracks which rooms are loaded and visible, and draws the room debug text.
// Compiled as C++ although the file is called .c: it calls String/Buffer constructors and destructors.
// The file ends (0x80022B10-0x8002388C, moved here from u_80022B10 on 2026-12-04, Lead-approved) with the
// actor side of the rooms: linking an actor's box into the rooms it touches (per-layer node lists in the
// room, free list lbl_804D41E8, node array lbl_804D41EC), its visibility against the visible-room bitset
// sRoomsLoaded, and String::GetSpan (0x80023884), which emits __vt__6String, this file's last .data object.
// Those functions read only this file's data (lbl_80393C50, sRoomsLoaded, lbl_804D41D0-lbl_804D41EC).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/msg.h"
#include "game/string.h"


typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef short s16;
typedef signed char s8;
typedef signed long s32;
typedef float f32;

typedef struct Vec3 {
    float x, y, z;
} Vec3;
typedef struct IVec3 {
    int x, y, z;
} IVec3;
typedef struct IBox {
    IVec3 min, max;
} IBox;
typedef struct Mtx34 {
    float rot[9];
    Vec3 pos;
} Mtx34;
typedef struct Box {
    Vec3 min, max;
} Box;
// A float placement: rotation matrix and position (PlacementToMatrix turns it into a fixed-point Mtx34).
typedef struct PlaceF {
    float rot[9];
    Vec3 pos;
} PlaceF;
// The actor header the room code reads (u_80022B10's layout).
typedef struct Actor {
    u8 pad00[0x24];
    IVec3 pos;                   // 0x24
    int (*msgFn)(int, void*);    // 0x30
    s8 layer;                    // 0x34: which per-room object list (0..2)
    u8 pad35[3];
    u32 id;                      // 0x38
    void* model;                 // 0x3C
    void* ptr40;                 // 0x40
    s32 objIndex;                // 0x44: first node of the actor's own room list
    s32 objIndex2;               // 0x48: room-page actors: the frame (lbl_804D41F8) it was last drawn in
    u32 flags;                   // 0x4C
} Actor;

// A message: id at +4, argument at +0xc.
typedef struct Msg {
    int pad0;
    int id;
    int pad8;
    int arg;
} Msg;

// A portal between rooms (0x70 bytes).

typedef struct Portal {
    char name[0x1c];  // 0x00
    s16 id;     // 0x1c
    s16 other;  // 0x1e (also read as unsigned flag bits)
    int volCount;  // 0x20
    int* vols;     // 0x24
    u8 pad28[0x58 - 0x28];
    IBox box;      // 0x58
    u8 pad70[0x70 - 0x70];
} Portal;

// A way out of a room (0x10 bytes): the volume of the opening and the room behind it.
typedef struct RoomLink {
    int volume;  // 0x00: index into the volume table
    int room;    // 0x04
    u8 pad08[0x10 - 0x08];
} RoomLink;

// A room (0x68 bytes). The name hash is taken from the string at offset 0.
typedef struct Room {
    char name[0x1c];  // 0x00
    s16 state;        // 0x1c
    u8 pad1e[0x20 - 0x1e];
    IBox box;         // 0x20
    float fogNear;    // 0x38
    float fogFar;     // 0x3c
    u8 r, g, b;       // 0x40..0x42
    u8 pad43[0x44 - 0x43];
    int link;         // 0x44
    s32 head[3];      // 0x48: first node of the room's actor list, per actor layer
    int linkCount;    // 0x54
    RoomLink* links;  // 0x58
    int portalCount;  // 0x5c
    Portal* portals;  // 0x60
    int unk64;        // 0x64: what a floor hit in this room reports
} Room;

// A 0x48-byte table entry that is tested against with a box (e.g. a collision volume).
typedef struct Volume {
    char name[0x1c];  // 0x00
    u16 always;       // 0x1c: nonzero: the opening is not tested against the view
    u16 frame;        // 0x1e: last frame (lbl_804D41F8) the visible-room search went through it
    IBox box;         // 0x20
    int pointCount;   // 0x38
    Vec3* points;     // 0x3c
    int value40;      // 0x40: set by fn_8001BA30; 0 closes the opening for the visible-room search
    int result;       // 0x44: hash of the name
} Volume;

// Node of both the per-room actor lists and the per-actor room list (8 bytes): the actor, then the room
// index (signed byte; read as a key by the room link chains) and the next node index.
typedef struct ObjNode {
    Actor* actor;
    s32 owner : 8;
    s32 next : 24;
} ObjNode;

// A data block of the room file: its size, and its address once the file is loaded. Used by G number: the block is
// then a list of room indices (one byte each).
typedef struct RoomBlock {
    int size;
    u8* data;
} RoomBlock;

extern int lbl_804D41C8;       // number of data blocks
extern RoomBlock* lbl_804D41CC;
extern short lbl_804D41F8;
extern int lbl_804D41D0;       // number of rooms
extern Room* lbl_804D41D4;     // room table
extern int lbl_804D41D8;       // number of volumes
extern Volume* lbl_804D41DC;   // volume table
extern ObjNode* lbl_804D41EC;   // node array
extern s32 lbl_804D41E8;        // free node head
extern unsigned char __upper_map[256];
extern const IVec3 lbl_80341F8C;     // margin added around each room box when testing a point

extern "C" {
Mtx34* fn_800C64AC(void);                           // camera matrix
void fn_800A0168(Mtx34* out, Mtx34* in);            // invert
void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);    // transform a vector
void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);   // matrix multiply
void fn_8016D864(Box* out, void* bounds);
void fn_8016D920(Vec3* out, Box* box, int corner);  // corner of a box
void fn_800A02C0(PlaceF* place, Vec3* v, int col);  // sets a column of the rotation
void fn_8016DE2C(IBox* out, const IBox* in, const Mtx34* m);  // box transformed by a fixed matrix
}
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
extern "C" double __frsqrte(double);
extern "C" float __fres(float);
extern "C" float __fabsf(float);
void ActorGetMatrix(Mtx34* out, const Actor* actor);
void LinkInfoInit(void* p);
int ModelBoneHitBox(Box* boxA, Mtx34* mtxA, Box* boxB, Mtx34* mtxB);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Editor choice lists (unused by the game code; only their strings remain in the pool).
static const char* sOutsideModeNames[] = {
    "Never",
    "When Outside the Database",
    "Always",
};
static const char* sMaterialNames[] = {
    "With material", "No material", "Metal",  "Wood",   "Heavy Metal", "Metal Grate", "Rock",
    "Gravel",        "Dirt",        "Mud",    "Carpet", "Ice",         "Snow",        "Flesh",
    "Cloth",         "Leaves",      "Sand",   "Neon",   "Fire",        "Human Blood", "Alien Blood",
};

// Names of the database object types, by type id (.data 0x80393D04; not read by the game code).
const char* gDbObjectTypeNames[] = {
    "Default",
    "Foo",
    "Player",
    "AI Waypoint",
    "NOT USED",
    "NOT USED",
    "Volume Model",
    "Environment",
    "Environment Map",
    "Camera",
    "TriggerBox",
    "Rail",
    "Light",
    "NOT USED",
    "NOT USED",
    "Audio Launch",
    "Reverb Box",
    "AI Neo Path",
    "AI Neo Area",
    "AI Neo Agent",
    "Particle2 Emitter",
    "Simple Camera",
    "Head Camera",
    "Dexter Robot",
    "Possession Camera",
    "Splat",
    "Shockwave",
};

// The fog state saved/restored around the per-view room fog (0x14 bytes).
typedef struct FogColor {
    u8 r, g, b, a;
} FogColor;
typedef struct FogState {
    float start;     // 0x00
    int on;          // 0x04
    FogColor color;  // 0x08
    float fogNear;   // 0x0C
    float fogFar;    // 0x10
} FogState;

// A view frustum as ViewFrustumBuild/ViewFrustumUpdate (u_80015B64) write it: the plane count, then the planes.
typedef struct Frustum {
    int planeCount;       // 0x00
    float pad04[3];
    float planes[6][4];   // 0x10
} Frustum;

// This file's .bss (0x803DAE88-0x803DD17C), in retail order: functions that use several of these address
// them from one section base.
static Frustum sViewFrustum;               // room culling frustum of the current view
static Frustum sViewFrustumWide;           // the same, 25 degrees wider
static FogState sSavedFog;                 // fog state saved around the per-view room fog
static Room* sRoomPtrs[0x400];             // room pointers (filled when the room file is loaded)
static int sRoomGNumbers[0x400];           // per-room G number (shown on the "Loaded Rooms" page)
static u32 sRoomsLoaded[0x400 / 32];       // bitset of loaded (visible) rooms
static u32 sRoomsForceLoad[0x400 / 32];    // rooms always loaded (or'ed in)
static u32 sRoomsForceUnload[0x400 / 32];  // rooms never loaded (masked out)
static u32 sRoomsResident[0x400 / 32];     // copy of the loaded set, cleared as each room's streams go idle
extern "C" void fn_8001C23C(u32* bits, int n, Vec3* pos);   // marks the room around a position
extern "C" void* fn_800C6448(void);
void ScreenPrintf(const char* fmt, ...);

// RoomsPrintLoaded: the "Loaded Rooms" debug page: every loaded room by name and G number, '+' marking the
// room(s) around the camera. Only its auto-inlined copy in fn_80020414 is in the DOL (the out-of-line copy
// is dead-stripped by the linker); its strings are the first code strings of the pool, before the "\n" of
// fn_8001D258 and the "DbRoom.c" of fn_80020280, which is why it is defined this early.
static void RoomsPrintLoaded(void) {
    u32 bits[0x400 / 32];
    int i;

    fn_8001C23C(bits, 0x400, (Vec3*)((char*)fn_800C6448() + 0x24));
    ScreenPrintf("\nLoaded Rooms\n");
    ScreenPrintf("==================\n");
    for (i = 1; i < lbl_804D41D0; i++) {
        if (sRoomsLoaded[i / 32] & (1 << (i & 31))) {
            if (bits[i / 32] & (1 << (i & 31))) {
                ScreenPrintf("+");
            } else {
                ScreenPrintf(" ");
            }
            ScreenPrintf("    %s (G-%d),\n", lbl_804D41D4[i].name, sRoomGNumbers[i]);
        }
    }
    ScreenPrintf("\n");
}

inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// Name hash of a room (0 for a null name).
static inline u32 RoomNameHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// RoomGetCurrent
extern "C" short fn_80019A04(void) { return lbl_804D41F8; }

// RoomActorLowestY: lowest world Y of the eight corners of an actor's box, seen from the camera.
extern "C" float fn_80019A0C(Actor* actor) {
    Mtx34 cam = *fn_800C64AC();
    Mtx34 m;
    Mtx34 prod;
    Box box;
    Vec3 d;
    Vec3 v;
    float lowest;
    int i;

    ActorGetMatrix(&m, actor);
    fn_800A0168(&m, &m);
    d.x = m.pos.x - cam.pos.x;
    d.y = m.pos.y - cam.pos.y;
    d.z = m.pos.z - cam.pos.z;
    fn_800A0030(&d, &cam, &d);
    fn_8009FC6C(&prod, &cam, &m);
    prod.pos.x = d.x;
    prod.pos.y = d.y;
    prod.pos.z = d.z;
    fn_8016D864(&box, *(void**)((char*)actor + 0x3c));
    lowest = 3.4028235e38f;
    for (i = 0; i != 8; i++) {
        fn_8016D920(&v, &box, i);
        fn_800A0030(&v, &prod, &v);
        v.x += prod.pos.x;
        v.y += prod.pos.y;
        v.z += prod.pos.z;
        if (v.y < lowest) {
            lowest = v.y;
        }
    }
    return lowest;
}

// RoomActorVolume: result of the first volume an actor's box hits (0 if none).
extern "C" int fn_80019BA8(void* link, Actor* actor) {
    Mtx34 m;
    Mtx34 id;
    Box box;
    Box box2;
    int i;

    ActorGetMatrix(&m, actor);
    LinkInfoInit(&id);
    fn_8016D864(&box, link);
    for (i = 0; i < lbl_804D41D8; i++) {
        fn_8016D864(&box2, &lbl_804D41DC[i].box);
        if (ModelBoneHitBox(&box, &m, &box2, &id)) {
            return lbl_804D41DC[i].result;
        }
    }
    return 0;
}

// Handles the "set room state" messages: rooms whose name hash equals the argument get a new state.
static inline void RoomSetState(u32 hash, int state) {
    int i;
    int off;

    for (i = 0, off = 0; i != lbl_804D41D0; i++, off += sizeof(Room)) {
        Room* r = (Room*)((char*)lbl_804D41D4 + off);
        if (hash == RoomNameHash(r->name)) {
            r->state = state;
        }
    }
}

int RoomMsgState(Msg* m) {
    switch (m->id) {
    case (int)0xCF040EC2:
        RoomSetState(m->arg, 0x1000);
        return 1;
    case 0x117DC8CC:
        RoomSetState(m->arg, 0);
        return 1;
    case 0x1E381056:
        RoomSetState(m->arg, 0x800);
        return 1;
    case 0x6A6B4B34:
        RoomSetState(m->arg, 0x2000);
        return 1;
    }
    return 0;
}

// ActorMsgFlags: messages that set or clear an actor flag (0x200 / 0x100).
extern "C" int fn_80019F88(Msg* m, Actor* a) {
    switch (m->id) {
    case 0x16A8A76D:
        if (m->arg != 0) {
            a->flags |= 0x100;
        } else {
            a->flags &= ~0x100;
        }
        return 1;
    case 0x5FAE72FE:
        if (m->arg != 0) {
            a->flags |= 0x200;
        } else {
            a->flags &= ~0x200;
        }
        return 1;
    }
    return 0;
}

// The portal id's partner room, searched over all rooms.
int RoomPortalOther(int id) {
    int i;
    int j;

    for (i = 0; i < lbl_804D41D0; i++) {
        Room* r = &lbl_804D41D4[i];
        for (j = 0; j < r->portalCount; j++) {
            if (id == r->portals[j].id) {
                return lbl_804D41D4[i].portals[j].other;
            }
        }
    }
    return 0;
}

// Index of the room with the given name hash (0 if none).
int RoomFindByHash(u32 hash) {
    int i;

    for (i = 0; i < lbl_804D41D0; i++) {
        if (hash == RoomNameHash(lbl_804D41D4[i].name)) {
            return i;
        }
    }
    return 0;
}

// RoomLinkHas: walks a link chain for the byte key.
extern "C" int fn_8001A14C(Room* r, int key) {
    int i = r->link;

    while (i != -1) {
        ObjNode* e = &lbl_804D41EC[i];
        if (key == e->owner) {
            return 1;
        }
        i = e->next;
    }
    return 0;
}

// RoomFromIndex
extern "C" Room* fn_8001A194(int i) {
    if (i == 0) {
        return 0;
    }
    return &lbl_804D41D4[i];
}

static inline void IBoxGrow(IBox* b, const IVec3* m) {
    b->min.x -= m->x;
    b->min.y -= m->y;
    b->min.z -= m->z;
    b->max.x += m->x;
    b->max.y += m->y;
    b->max.z += m->z;
}

static inline int IBoxHasXYZ(IBox* b, int x, int y, int z) {
    int out = x - b->min.x;

    out |= y - b->min.y;
    out |= z - b->min.z;
    out |= b->max.x - x;
    out |= b->max.y - y;
    out |= b->max.z - z;
    return (out >> 31) == 0;
}

static inline int IBoxHas(const IBox* b, const IVec3* p) {
    int out = p->x - b->min.x;

    out |= p->y - b->min.y;
    out |= p->z - b->min.z;
    out |= b->max.x - p->x;
    out |= b->max.y - p->y;
    out |= b->max.z - p->z;
    return (out >> 31) == 0;
}

// RoomsListAt: like RoomsFindAtInt below, but walks the table by pointer. Inline: the same loop is in fn_8001A1B4,
// fn_8001D89C and fn_8001F928, stepping a room pointer (0x20..0x34 displacements) where the out-of-line
// RoomsFindAtInt adds an offset to the table on every pass.
static inline int RoomsListAt(const IVec3* p, int* out, int max) {
    int* wp = out;
    Room* r = lbl_804D41D4 + 1;   // index 0 means no room
    int i;
    int count = 0;

    for (i = 1; i < lbl_804D41D0; i++, r++) {
        IBox b = r->box;
        IBoxGrow(&b, &lbl_80341F8C);
        if (IBoxHas(&b, p)) {
            count++;
            *wp++ = i;
            if (count >= max) {
                break;
            }
        }
    }
    if (count == 0) {
        count = 1;
        *out = 0;
    }
    return count;
}

// RoomFindAt: index of the first room (from 1) whose box, grown by a margin, contains the point (0 if none).
extern "C" int fn_8001A1B4(Vec3* pos) {
    int hits[8];
    IVec3 p;

    if (pos == 0) {
        return 0;
    }
    p.x = (int)pos->x;
    p.y = (int)pos->y;
    p.z = (int)pos->z;
    RoomsListAt(&p, hits, 8);
    return hits[0];
}

extern "C" int fn_80031E48(IBox* a, IBox* b);           // integer boxes overlap

// The moving sphere of a cast.
typedef struct CastSphere {
    Vec3 pos;        // 0x00
    float radius;    // 0x0C
    u8 pad10[0xC];   // not written here; the size comes from this function's frame
} CastSphere;

// What the per-room and per-portal queries are given.
typedef struct CastQuery {
    int self;                          // 0x00: actor left out of the cast
    CastSphere* sphere;                // 0x04
    Vec3* move;                        // 0x08
    int (*filter)(void* hit, int arg); // 0x0C
    IBox box;                          // 0x10: everything the sphere sweeps
    int arg;                           // 0x28
} CastQuery;

// One contact of a mesh or actor query (0x34 bytes, the layout of u_8002A274's CollHit).
typedef struct CollHit {
    Vec3 point;      // 0x00
    Vec3 center;     // 0x0C: centre of the cast shape at the contact
    Vec3 normal;     // 0x18
    int surface;     // 0x24
    u8 pad28[0x34 - 0x28];
} CollHit;

// The part of a collected hit the filter is given.
typedef struct CastInfo {
    Actor* actor;    // 0x00: 0 for a portal
    int surface;     // 0x04
    u8 pad08[8];
    Vec3 point;      // 0x10
    Vec3 center;     // 0x1C
    Vec3 normal;     // 0x28
    u8 pad34[0x48 - 0x34];
} CastInfo;

typedef struct IVec2 {
    int x, y;
} IVec2;

// One collected hit (0x58 bytes), kept sorted by distance.
typedef struct CastHit {
    int unk00;
    float dist;      // 0x04: squared distance of the contact's centre from the start
    IVec2 unk08;
    CastInfo info;   // 0x10
} CastHit;

extern int lbl_804D2638;       // nonzero: the room meshes are tested too
extern void* lbl_804D4264;     // hits of the running cast (CastHit entries)
extern int lbl_804D4268;       // number of them
extern Vec3 lbl_80393D70;      // start of the running cast

extern "C" void fn_8016DFBC(IBox* out, const IBox* in);  // grows out to hold in
extern void* lbl_804D420C;     // contacts of a box cast against one mesh
extern void* lbl_804D4210;     // contacts of a sphere cast against one mesh

// What the box cast's queries are given.
typedef struct BoxCastQuery {
    int self;                          // 0x00
    Vec3* start;                       // 0x04
    Vec3* delta;                       // 0x08
    Vec3* axisX;                       // 0x0C
    Vec3* axisY;                       // 0x10
    Vec3* axisZ;                       // 0x14
    int (*filter)(void* hit, int arg); // 0x18
    int arg;                           // 0x1C
    IBox box;                          // 0x20
} BoxCastQuery;

extern "C" {
int fn_8002AD50(int index, Vec3* start, Vec3* delta, int mask, float radius, CollHit* out, int max);
int fn_8002CD5C(int index, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ, Vec3* delta, int mask, CollHit* out,
                int max);
void fn_8001B5E8(IBox* out, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ, Vec3* delta);
}

// The hit filter at the end of each cast query (retail repeats the block in all of them).
static inline int CastFilterHits(int (*filter)(void*, int), int arg) {
    if (filter != 0) {
        int result = 0;
        int k;

        for (k = 0; k < lbl_804D4268; k++) {
            result |= filter(&((CastHit*)lbl_804D4264)[k].info, arg);
            if (result & 1) {
                return 1;
            }
        }
        return (result >> 1) & 1;
    }
    return lbl_804D4268 > 0;
}

extern "C" void fn_8001A684(Room* room, CastQuery* q, int* count, int flags);
extern "C" int fn_8001AAB8(int portal, CastQuery* q, int* count, int flags);

// Casts a sphere along move against the rooms and their portals.  With a filter, returns whether it accepted a hit;
// else whether there was any.
extern "C" int fn_8001A30C(int self, Vec3* pos, Vec3* move, int flags, int (*filter)(void*, int), int arg,
                           float radius) {
    int count = 0;
    CastQuery q;
    CastSphere sphere;
    IBox end;
    int i;
    int j;

    if (lbl_804D2638 == 0) {
        flags |= 0x80000000;
    }
    if (pos == 0 || move == 0) {
        return 0;
    }

    int r = (int)radius;
    int x = (int)pos->x;
    int y = (int)pos->y;
    int z = (int)pos->z;
    int dx = (int)move->x;
    int dy = (int)move->y;
    int dz = (int)move->z;
    q.box.min.x = -r;
    q.box.min.y = -r;
    q.box.min.z = -r;
    q.box.max.x = r;
    q.box.max.y = r;
    q.box.max.z = r;
    q.box.min.x += x;
    q.box.min.y += y;
    q.box.min.z += z;
    q.box.max.x += x;
    q.box.max.y += y;
    q.box.max.z += z;
    end.min.x = q.box.min.x + dx;
    end.min.y = q.box.min.y + dy;
    end.min.z = q.box.min.z + dz;
    end.max.x = q.box.max.x + dx;
    end.max.y = q.box.max.y + dy;
    end.max.z = q.box.max.z + dz;
    fn_8016DFBC(&q.box, &end);

    sphere.pos.x = pos->x;
    sphere.pos.y = pos->y;
    sphere.pos.z = pos->z;
    sphere.radius = radius;
    q.sphere = &sphere;
    q.self = self;
    q.move = move;
    q.filter = filter;
    q.arg = arg;
    lbl_804D4268 = 0;
    lbl_80393D70.x = pos->x;
    lbl_80393D70.y = pos->y;
    lbl_80393D70.z = pos->z;

    for (i = 1; i < lbl_804D41D0; i++) {
        if (fn_80031E48(&q.box, &lbl_804D41D4[i].box)) {
            Room* room = &lbl_804D41D4[i];
            if ((flags & 0x80000000) == 0) {
                fn_8001A684(room, &q, &count, flags);
            }
            if ((flags & 0x40000000) == 0) {
                if ((flags & 0x02000000) == 0) {
                    for (j = 0; j < room->portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 0x10)) {
                            count = fn_8001AAB8(portal->id, &q, &count, flags);
                        }
                    }
                } else {
                    for (j = 0; j < room->portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 8)) {
                            count = fn_8001AAB8(portal->id, &q, &count, flags);
                        }
                    }
                }
            }
        }
        if (count >= 0x80) {
            break;
        }
    }

    return CastFilterHits(filter, arg);
}

// What an actor's query callback is given: message 3 (sphere cast) and 4 (box cast).
typedef struct SphereCastMsg {
    Actor* actor;         // 0x00
    CastSphere* sphere;   // 0x04
    Vec3* move;           // 0x08
    int flags;            // 0x0C
    int self;             // 0x10
    CollHit* out;         // 0x14
    int max;              // 0x18
} SphereCastMsg;

typedef struct BoxCastMsg {
    Actor* actor;         // 0x00
    Vec3* start;          // 0x04
    Vec3* axisX;          // 0x08
    Vec3* axisY;          // 0x0C
    Vec3* axisZ;          // 0x10
    Vec3* delta;          // 0x14
    int flags;            // 0x18
    int self;             // 0x1C
    u8 pad20[0x2C - 0x20];  // not set here
    CollHit* out;         // 0x2C
    int max;              // 0x30
} BoxCastMsg;

static inline int IMax(int a, int b) { return a > b ? a : b; }
static inline int IMin(int a, int b) { return a < b ? a : b; }

// Does an actor (its box of half extents at +0x40 around its position) come near the box of half size half around
// center? Retail has the block in both per-room queries.
static inline int ActorNearBox(const Actor* actor, const IVec3* center, const IVec3* half) {
    const IBox* b = (const IBox*)actor->ptr40;
    int dx = __abs(center->x - actor->pos.x);
    int dy = __abs(center->y - actor->pos.y);
    int dz = __abs(center->z - actor->pos.z);
    int x = IMin(IMax(b->min.x, dx), b->max.x);
    int y = IMin(IMax(b->min.y, dy), b->max.y);
    int z = IMin(IMax(b->min.z, dz), b->max.z);
    int r = IMax(IMax(__abs(b->max.x - b->min.x), __abs(b->max.y - b->min.y)), __abs(b->max.z - b->min.z));

    return !(x > half->x + r || y > half->y + r || z > half->z + r);
}

// Adds a contact to the cast's hits, nearest first. The same block is in all four queries.
static inline void CastHitInsert(Actor* actor, const CollHit* h) {
    int count = lbl_804D4268;
    int i;
    int j;
    float dist;

    if (count < 0x80) {
        float dx = h->center.x - lbl_80393D70.x;
        float dy = h->center.y - lbl_80393D70.y;
        float dz = h->center.z - lbl_80393D70.z;
        dist = dx * dx + dy * dy + dz * dz;
        for (i = 0; i < count; i++) {
            if (((CastHit*)lbl_804D4264)[i].dist > dist) {
                break;
            }
        }
        for (j = count; j > i; j--) {
            ((CastHit*)lbl_804D4264)[j] = ((CastHit*)lbl_804D4264)[j - 1];
        }
        ((CastHit*)lbl_804D4264)[i].dist = dist;
        ((CastHit*)lbl_804D4264)[i].info.actor = actor;
        ((CastHit*)lbl_804D4264)[i].info.point = h->point;
        ((CastHit*)lbl_804D4264)[i].info.center = h->center;
        ((CastHit*)lbl_804D4264)[i].info.normal = h->normal;
        ((CastHit*)lbl_804D4264)[i].info.surface = h->surface;
        lbl_804D4268++;
    }
}

static inline void IBoxCenterHalf(const IBox* b, IVec3* center, IVec3* half) {
    center->x = (b->min.x + b->max.x) / 2;
    center->y = (b->min.y + b->max.y) / 2;
    center->z = (b->min.z + b->max.z) / 2;
    half->x = (b->max.x - b->min.x) / 2;
    half->y = (b->max.y - b->min.y) / 2;
    half->z = (b->max.z - b->min.z) / 2;
}

// Asks the actors of a room near the swept sphere for their contacts.
extern "C" void fn_8001A684(Room* room, CastQuery* q, int* count, int flags) {
    CollHit hits[0x80];
    SphereCastMsg msg;
    IVec3 center;
    IVec3 half;
    int i;
    int j;
    int n;
    int max;

    if (*count >= 0x80) {
        return;
    }
    IBoxCenterHalf(&q->box, &center, &half);
    msg.sphere = q->sphere;
    msg.move = q->move;
    msg.flags = flags;
    msg.out = hits;
    msg.self = q->self;
    max = 0x80 - *count;
    for (i = room->head[0]; i != -1; i = lbl_804D41EC[i].next) {
        Actor* actor = lbl_804D41EC[i].actor;

        if (actor == (Actor*)q->self || !(actor->flags & 8) || actor->msgFn == 0) {
            continue;
        }
        if (max <= 0) {
            break;
        }
        if (!ActorNearBox(actor, &center, &half)) {
            continue;
        }
        msg.actor = actor;
        msg.max = max;
        n = actor->msgFn(3, &msg);
        for (j = 0; j < n; j++) {
            CastHitInsert(actor, &hits[j]);
        }
        *count += n;
        max -= n;
    }
}

// Contacts of the swept sphere with a portal's mesh. Retail takes them from *count again and returns the old value.
extern "C" int fn_8001AAB8(int portal, CastQuery* q, int* count, int flags) {
    int i;
    int n;

    if (*count >= 0x80) {
        return *count;
    }
    n = fn_8002AD50(portal, &q->sphere->pos, q->move, flags, q->sphere->radius, (CollHit*)lbl_804D4210,
                    0x80 - *count);
    for (i = 0; i < n; i++) {
        CastHitInsert(0, &((CollHit*)lbl_804D4210)[i]);
    }
    *count -= n;
    return *count + n;
}

extern "C" void fn_8001AF70(Room* room, BoxCastQuery* q, int* count, int flags);
extern "C" int fn_8001B3BC(int portal, BoxCastQuery* q, int* count, int flags);

// Casts an ellipsoid (half axes axisX/Y/Z) along delta against the rooms and their portals. With a filter, returns
// whether it accepted a hit; else whether there was any.
extern "C" int fn_8001ACD4(int self, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ, Vec3* delta, int flags,
                           int (*filter)(void*, int), int arg) {
    int count = 0;
    BoxCastQuery q;
    int i;
    int j;

    if (lbl_804D2638 == 0) {
        flags |= 0x80000000;
    }
    if (start == 0 || axisX == 0 || axisY == 0 || axisZ == 0 || delta == 0) {
        return 0;
    }
    fn_8001B5E8(&q.box, start, axisX, axisY, axisZ, delta);
    q.axisX = axisX;
    q.axisY = axisY;
    q.start = start;
    q.axisZ = axisZ;
    q.self = self;
    q.delta = delta;
    q.filter = filter;
    q.arg = arg;
    lbl_804D4268 = 0;
    lbl_80393D70.x = start->x;
    lbl_80393D70.y = start->y;
    lbl_80393D70.z = start->z;

    for (i = 1; i < lbl_804D41D0; i++) {
        if (fn_80031E48(&q.box, &lbl_804D41D4[i].box)) {
            Room* room = &lbl_804D41D4[i];
            if ((flags & 0x80000000) == 0) {
                fn_8001AF70(room, &q, &count, flags);
            }
            if ((flags & 0x40000000) == 0) {
                if ((flags & 0x02000000) == 0) {
                    for (j = 0; j < room->portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 0x10)) {
                            count = fn_8001B3BC(portal->id, &q, &count, flags);
                        }
                    }
                } else {
                    for (j = 0; j < room->portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 8)) {
                            count = fn_8001B3BC(portal->id, &q, &count, flags);
                        }
                    }
                }
            }
        }
        if (count >= 0x80) {
            break;
        }
    }

    return CastFilterHits(filter, arg);
}

// Asks the actors of a room near the swept ellipsoid for their contacts.
extern "C" void fn_8001AF70(Room* room, BoxCastQuery* q, int* count, int flags) {
    CollHit hits[0x80];
    BoxCastMsg msg;
    IVec3 center;
    IVec3 half;
    int i;
    int j;
    int n;
    int max;

    if (*count >= 0x80) {
        return;
    }
    IBoxCenterHalf(&q->box, &center, &half);
    msg.start = q->start;
    msg.axisX = q->axisX;
    msg.axisY = q->axisY;
    msg.axisZ = q->axisZ;
    msg.delta = q->delta;
    msg.flags = flags;
    msg.out = hits;
    msg.self = q->self;
    max = 0x80 - *count;
    for (i = room->head[0]; i != -1; i = lbl_804D41EC[i].next) {
        Actor* actor = lbl_804D41EC[i].actor;

        if (actor == (Actor*)q->self || !(actor->flags & 8) || actor->msgFn == 0) {
            continue;
        }
        if (max <= 0) {
            break;
        }
        if (!ActorNearBox(actor, &center, &half)) {
            continue;
        }
        msg.actor = actor;
        msg.max = max;
        n = actor->msgFn(4, &msg);
        for (j = 0; j < n; j++) {
            CastHitInsert(actor, &hits[j]);
        }
        *count += n;
        max -= n;
    }
}

// Contacts of the swept ellipsoid with a portal's mesh (same oddity as fn_8001AAB8).
extern "C" int fn_8001B3BC(int portal, BoxCastQuery* q, int* count, int flags) {
    int i;
    int n;

    if (*count >= 0x80) {
        return *count;
    }
    n = fn_8002CD5C(portal, q->start, q->axisX, q->axisY, q->axisZ, q->delta, flags, (CollHit*)lbl_804D420C,
                    0x80 - *count);
    for (i = 0; i < n; i++) {
        CastHitInsert(0, &((CollHit*)lbl_804D420C)[i]);
    }
    *count -= n;
    return *count + n;
}

// C stand-in for the shared VecNormalize asm block (include/game/vecnorm.h, as in u_800BAA14), which may only be
// used once the whole unit matches.
static inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// BoxCastBounds: the integer box swept by the ellipsoid with half axes axisX/Y/Z, moved from start along delta.
extern "C" void fn_8001B5E8(IBox* out, Vec3* start, Vec3* axisX, Vec3* axisY, Vec3* axisZ, Vec3* delta) {
    Vec3 dir;
    IBox end;
    Mtx34 fixed;
    PlaceF place;

    out->max.x = (int)VecNormalizeC(&dir, axisX);
    fn_800A02C0(&place, &dir, 0);
    out->min.x = -out->max.x;
    out->max.y = (int)VecNormalizeC(&dir, axisY);
    fn_800A02C0(&place, &dir, 1);
    out->min.y = -out->max.y;
    out->max.z = (int)VecNormalizeC(&dir, axisZ);
    fn_800A02C0(&place, &dir, 2);
    out->min.z = -out->max.z;
    place.pos.x = start->x;
    place.pos.y = start->y;
    place.pos.z = start->z;
    PlacementToMatrix(&fixed, &place);
    fn_8016DE2C(out, out, &fixed);

    int x = (int)start->x;
    int y = (int)start->y;
    int z = (int)start->z;
    int dx = (int)delta->x;
    int dy = (int)delta->y;
    int dz = (int)delta->z;
    out->min.x += x;
    out->min.y += y;
    out->min.z += z;
    out->max.x += x;
    out->max.y += y;
    out->max.z += z;
    end.min.x = out->min.x + dx;
    end.min.y = out->min.y + dy;
    end.min.z = out->min.z + dz;
    end.max.x = out->max.x + dx;
    end.max.y = out->max.y + dy;
    end.max.z = out->max.z + dz;
    fn_8016DFBC(out, &end);
}

extern int lbl_804D4258;       // nesting counter of room updates
extern int lbl_804D425C;
extern IVec3* lbl_804D4260;    // overrides the camera position for the room refresh

extern "C" void fn_8001C4B4(void);

// RoomVolumeSetFlags: set the field at +0x40 of the volume whose result id is given.
extern "C" int fn_8001BA30(int id, int value) {
    Volume* v = lbl_804D41DC;
    int i;

    for (i = 0; i < lbl_804D41D8; i++) {
        if (v->result == id) {
            v->value40 = value;
            return 1;
        }
        v++;
    }
    return 0;
}

// RoomSetLoadMode
extern "C" void fn_8001BA6C(IVec3* pos) {
    lbl_804D4260 = pos;
    if (lbl_804D4258 != 0) {
        lbl_804D425C = 0;
    } else {
        fn_8001C4B4();
    }
}

// RoomLock: nesting counter; unlocking clamps at zero.
extern "C" void fn_8001BAA8(int unlock) {
    if (unlock != 0) {
        u32 n = lbl_804D4258 - 1;
        lbl_804D4258 = n & (int)(-n & ~n) >> 31;
        return;
    }
    lbl_804D4258++;
}

// RoomRefresh
extern "C" void fn_8001BAE0(void) { fn_8001C4B4(); }

int BitsetAndAcc(u32* dst, u32* a, u32* b, int n);
void BitsetNot(u32* dst, u32* src, int n);
void BitsetOr(u32* dst, u32* a, u32* b, int n);
void BitsetNandClear(u32* a, u32* b, int n);
void BitsetClear(void* bits, int n);
void TextureFlushReleases(void);
void TextureFlushRequests(void);
void TurfReleaseFinished(void);
void TurfStartPending(void);
void StreamSlotsRelease(void);
void StreamSlotsStartPending(void);
void StreamCancelAll(void);
void StreamFlushQueues(void);
void ModelFlushRequests(void);
extern "C" {
void fn_8001C6F4(u32* bits, u32* covered, int n);
void fn_8001C8D0(u32* bits, u32* loaded, int n);
int fn_80007138(void);
void fn_80007158(void);
void fn_8003CF98(void);
void fn_80093180(void);
void fn_800930D0(void);
}
void BitClear(u32* bits, int n);
extern "C" void fn_8001BC84(void);
// The room bit of an object node; the unload checks test one bit in two sets, each
// computing the word index again.
static inline int BitTestAt(const u32* bits, int i) { return bits[i / 32] & (1 << (i & 31)); }

extern "C" void fn_8001BE34(u32* outAround, u32* bits, int n, Vec3* pos);

void BitsetCopy(void* dst, void* src, int n);

// RoomReloadAll: unloads every room, works out the wanted ones as RoomsRefresh does, and loads them all.
extern "C" void fn_8001BB00(void) {
    u32 none[0x400 / 32];
    u32 allowed[0x400 / 32];
    Vec3 pos;

    BitClear(none, 0x400);
    fn_8001C6F4(sRoomsLoaded, none, 0x400);
    BitsetClear(sRoomsLoaded, 0x400);
    if (lbl_804D4260 != 0) {
        pos.x = (float)lbl_804D4260->x;
        pos.y = (float)lbl_804D4260->y;
        pos.z = (float)lbl_804D4260->z;
    } else {
        PlaceF* cam = (PlaceF*)fn_800C6448();
        pos.x = cam->pos.x;
        pos.y = cam->pos.y;
        pos.z = cam->pos.z;
    }
    fn_8001BE34(0, sRoomsLoaded, 0x400, &pos);
    BitsetOr(sRoomsLoaded, sRoomsLoaded, sRoomsForceLoad, 0x400);
    BitsetNot(allowed, sRoomsForceUnload, 0x400);
    BitsetAndAcc(sRoomsLoaded, sRoomsLoaded, allowed, 0x400);
    fn_8001C8D0(sRoomsLoaded, none, 0x400);
    BitsetCopy(sRoomsResident, sRoomsLoaded, 0x400);
    fn_8001BC84();
    TurfReleaseFinished();
    fn_8003CF98();
    TextureFlushReleases();
    StreamSlotsRelease();
    fn_80093180();
    TurfStartPending();
    ModelFlushRequests();
    TextureFlushRequests();
    StreamSlotsStartPending();
    fn_800930D0();
    StreamFlushQueues();
}

// RoomRequestRefresh
extern "C" void fn_8001BC78(void) { lbl_804D425C = 1; }

// Message 6 (on/off) and the room-visibility messages 0x7207/0x7208 send these to the actor.
typedef struct ActorRoomMsg {
    Actor* actor;  // 0x00
    int on;        // 0x04
    int pad08[2];
} ActorRoomMsg;

int StreamSlotIdle(int index);
int BitsetToIndices(long* out, int outMax, u32* bits, int n);
void BitClear(u32* bits, int n);

// Sends 0x7207 to the actors of each room whose portal streams have all gone idle, once all of an actor's rooms
// are loaded, and marks the room as no longer resident.
extern "C" void fn_8001BC84(void) {
    int idx[0x400];
    int count = BitsetToIndices((long*)idx, 0x400, sRoomsResident, 0x400);
    int i;

    for (i = 0; i < count; i++) {
        int room = idx[i];
        Room* r = &lbl_804D41D4[room];
        int portalCount = r->portalCount;
        Portal* portal = r->portals;
        int j;
        int idle = 1;

        for (j = 0; j < portalCount; j++) {
            if (!StreamSlotIdle(portal->id)) {
                idle = 0;
                break;
            }
            portal++;
        }
        if (idle) {
            int node;

            BitClear(sRoomsResident, room);
            for (node = lbl_804D41D4[room].head[0]; node != -1; node = lbl_804D41EC[node].next) {
                Actor* actor = lbl_804D41EC[node].actor;

                if (actor->msgFn != 0) {
                    int link = actor->objIndex;
                    int all = 1;

                    while (link != -1) {
                        ObjNode* e = &lbl_804D41EC[link];
                        if (BitTestAt(sRoomsResident, e->owner) || !BitTestAt(sRoomsLoaded, e->owner)) {
                            all = 0;
                            break;
                        }
                        link = e->next;
                    }
                    if (all) {
                        ActorRoomMsg msg;

                        msg.actor = actor;
                        actor->flags |= 0x80;
                        actor->msgFn(0x7207, &msg);
                    }
                }
            }
        }
    }
}

extern "C" float fn_800E1020(Vec3* v);                          // length
void BitsetCopy(void* dst, void* src, int n);
int BitsetToIndices(long* out, int outMax, u32* bits, int n);

static inline void BitSetAt(u32* bits, int i) { bits[i / 32] |= 1 << (i & 31); }

// RoomsFindLoaded: the rooms around pos (copied into outAround), plus the rooms of its G block and of the G block
// behind the nearest opening of those rooms.
extern "C" void fn_8001BE34(u32* outAround, u32* bits, int n, Vec3* pos) {
    int idx[0x400];

    fn_8001C23C(bits, n, pos);
    if (outAround != 0) {
        BitsetCopy(outAround, bits, n);
    }
    if (BitsetToIndices((long*)idx, 0x400, bits, n) > 0) {
        int i;
        float best;
        RoomBlock* block;
        int gNumber;
        int bestG;
        best = 3.4028235e38f;
        gNumber = sRoomGNumbers[idx[0]];
        bestG = -1;
        block = &lbl_804D41CC[gNumber];

        for (i = 0; i < block->size; i++) {
            Room* room;
            int j;

            BitSetAt(bits, block->data[i]);
            room = &lbl_804D41D4[block->data[i]];
            for (j = 0; j < room->linkCount; j++) {
                RoomLink* link = &room->links[j];
                int g = sRoomGNumbers[link->room];

                if (gNumber != g) {
                    Volume* v = &lbl_804D41DC[link->volume];
                    Vec3 d;
                    float dist;
                    float cx;
                    float cy;
                    float cz;

                    cx = (float)v->box.max.x + (float)v->box.min.x;
                    cy = (float)v->box.max.y + (float)v->box.min.y;
                    cz = (float)v->box.max.z + (float)v->box.min.z;
                    cx *= 0.5f;
                    cy *= 0.5f;
                    cz *= 0.5f;
                    d.x = pos->x - cx;
                    d.y = pos->y - cy;
                    d.z = pos->z - cz;
                    dist = fn_800E1020(&d);
                    if (dist < best) {
                        best = dist;
                        bestG = g;
                    }
                }
            }
        }
        if (bestG != -1) {
            int count = lbl_804D41CC[bestG].size;
            u8* rooms = lbl_804D41CC[bestG].data;

            for (i = 0; i < count; i++) {
                BitSetAt(bits, rooms[i]);
            }
        }
    }
}

// RoomsRefresh: works out which rooms should be loaded (those around the camera or the override position, plus
// the forced ones, minus the unloaded ones), releases the ones no longer wanted and loads the new ones.
extern "C" void fn_8001C4B4(void) {
    Vec3 pos;
    u32 extra[0x400 / 32];
    u32 missing[0x400 / 32];
    u32 wanted[0x400 / 32];

    if (lbl_804D4260 != 0) {
        pos.x = (float)lbl_804D4260->x;
        pos.y = (float)lbl_804D4260->y;
        pos.z = (float)lbl_804D4260->z;
    } else {
        PlaceF* cam = (PlaceF*)fn_800C6448();
        pos.x = cam->pos.x;
        pos.y = cam->pos.y;
        pos.z = cam->pos.z;
    }
    fn_8001BE34(0, wanted, 0x400, &pos);
    BitsetOr(wanted, wanted, sRoomsForceLoad, 0x400);
    BitsetNot(extra, sRoomsForceUnload, 0x400);
    BitsetAndAcc(wanted, wanted, extra, 0x400);
    BitsetNot(extra, wanted, 0x400);
    if (BitsetAndAcc(extra, extra, sRoomsLoaded, 0x400) != 0) {
        fn_8001C6F4(extra, wanted, 0x400);
        TurfReleaseFinished();
        fn_8003CF98();
        TextureFlushReleases();
        StreamSlotsRelease();
        fn_80093180();
        BitsetNandClear(sRoomsLoaded, extra, 0x400);
    }
    BitsetNot(missing, sRoomsLoaded, 0x400);
    if (BitsetAndAcc(missing, missing, wanted, 0x400) != 0) {
        if (fn_80007138() != 0) {
            StreamCancelAll();
            BitsetClear(missing, 0x400);
            fn_8001C6F4(sRoomsLoaded, missing, 0x400);
            BitsetClear(sRoomsLoaded, 0x400);
            BitsetCopy(missing, wanted, 0x400);
        }
        BitsetOr(sRoomsResident, sRoomsResident, missing, 0x400);
        fn_8001C8D0(missing, sRoomsLoaded, 0x400);
        TurfReleaseFinished();
        fn_8003CF98();
        TextureFlushReleases();
        StreamSlotsRelease();
        fn_80093180();
        TurfStartPending();
        ModelFlushRequests();
        TextureFlushRequests();
        StreamSlotsStartPending();
        fn_800930D0();
        StreamFlushQueues();
        BitsetOr(sRoomsLoaded, sRoomsLoaded, missing, 0x400);
    } else {
        fn_80007158();
    }
}

// Per-frame room visibility state: the room the camera is in and its fog/ambient settings.
extern Room* lbl_804D4230;     // current room
extern int lbl_804D4234;
extern int lbl_804D4238;
extern int lbl_804D423C;
extern int lbl_804D4240;
extern int lbl_804D4244;

extern "C" {
void fn_8001C6F4(u32* bits, u32* covered, int n);
void fn_8001D89C(void);
void TurfReleaseFinished();
void fn_8003CF98(void);
void StreamSlotsRelease();
void fn_80093180(void);
}
void BitClear(u32* bits, int n);
void BitsetClear(void* bits, int n);
void TextureFlushReleases(void);

void ActorPlayAnim(int actor, u32 anim, int flags);


void TurfZoneTick(int room);
void TurfZoneStep(int room);
void StreamSlotTick(int slot);
void StreamSlotStep(int slot);

// fn_8001C6F4: for every room of `bits`, releases its turf zone and portal streams and turns off the actors of
// its lists that no room of `covered` still holds; every listed actor also loses flag 0x80 and gets
// message 0x7206.
extern "C" void fn_8001C6F4(u32* bits, u32* covered, int n) {
    int rooms[0x400];
    int count;
    int i;

    count = BitsetToIndices((long*)rooms, 0x400, bits, n);
    for (i = 0; i < count; i++) {
        int index = rooms[i];
        Room* room;
        Portal* portal;
        int portalCount;
        int layer;
        int j;

        TurfZoneTick(index);
        room = &lbl_804D41D4[index];
        portal = room->portals;
        portalCount = room->portalCount;
        for (j = 0; j < portalCount; j++) {
            StreamSlotTick(portal->id);
            portal++;
        }
        for (layer = 0; layer != 3; layer++) {
            for (j = lbl_804D41D4[index].head[layer]; j != -1; j = lbl_804D41EC[j].next) {
                ActorRoomMsg leave;
                int off = 1;
                Actor* actor = lbl_804D41EC[j].actor;
                if (actor->flags & 0x20) {
                    int m;
                    for (m = actor->objIndex; m != -1; m = lbl_804D41EC[m].next) {
                        int owner = lbl_804D41EC[m].owner;
                        if (covered[owner / 32] & (1 << (owner & 31))) {
                            off = 0;
                            break;
                        }
                    }
                    if (off != 0 && actor->msgFn != 0) {
                        ActorRoomMsg msg;
                        msg.actor = actor;
                        msg.on = 0;
                        if (actor->flags & 0x40) {
                            actor->msgFn(6, &msg);
                            ActorPlayAnim(actor->id, 0xB22A9C2C, 0x24000000);
                        }
                        actor->flags &= ~0x40;
                    }
                }
                leave.actor = actor;
                actor->flags &= ~0x80;
                actor->msgFn(0x7206, &leave);
            }
        }
    }
}

// fn_8001C8D0: the counterpart for rooms being loaded: turns on the actors of their lists that no room of `loaded`
// already holds, and adds each room to `loaded`.
extern "C" void fn_8001C8D0(u32* bits, u32* loaded, int n) {
    int rooms[0x400];
    int count;
    int i;

    count = BitsetToIndices((long*)rooms, 0x400, bits, n);
    for (i = 0; i < count; i++) {
        int index = rooms[i];
        Room* room;
        Portal* portal;
        int portalCount;
        int layer;
        int j;

        TurfZoneStep(index);
        room = &lbl_804D41D4[index];
        portal = room->portals;
        portalCount = room->portalCount;
        for (j = 0; j < portalCount; j++) {
            StreamSlotStep(portal->id);
            portal++;
        }
        for (layer = 0; layer != 3; layer++) {
            for (j = lbl_804D41D4[index].head[layer]; j != -1; j = lbl_804D41EC[j].next) {
                Actor* actor = lbl_804D41EC[j].actor;
                if (actor->flags & 0x20) {
                    int on = 1;
                    int m;
                    for (m = actor->objIndex; m != -1; m = lbl_804D41EC[m].next) {
                        int owner = lbl_804D41EC[m].owner;
                        if (loaded[owner / 32] & (1 << (owner & 31))) {
                            on = 0;
                            break;
                        }
                    }
                    if (on != 0 && actor->msgFn != 0) {
                        ActorRoomMsg msg;
                        msg.actor = actor;
                        msg.on = 1;
                        if (!(actor->flags & 0x40)) {
                            actor->msgFn(6, &msg);
                            ActorPlayAnim(actor->id, 0xD29DED53, 0x24000000);
                        }
                        actor->flags |= 0x40;
                    }
                }
            }
        }
        loaded[index / 32] |= 1 << (index & 31);
    }
}

// RoomActorUpdate: tells an actor when the rooms it is in (its own list) stop or start being loaded. loaded is the
// bitset of rooms being added, released the one of rooms being dropped, n bits each.
extern "C" void fn_8001CAAC(u32* loaded, u32* released, int n, Actor* actor) {
    ActorRoomMsg onMsg;
    ActorRoomMsg offMsg;
    ActorRoomMsg loadedMsg;
    ActorRoomMsg hiddenMsg;
    int count = 0x400;

    if (n < count) {
        count = n;
    }
    if (actor->flags & 0x20) {
        if (BitsetAndAcc(0, sRoomsLoaded, released, count)) {
            if (!BitsetAndAcc(0, loaded, sRoomsLoaded, count)) {
                if (actor->msgFn != 0) {
                    onMsg.actor = actor;
                    onMsg.on = 1;
                    if (!(actor->flags & 0x40)) {
                        actor->msgFn(6, &onMsg);
                        ActorPlayAnim(actor->id, 0xD29DED53, 0x24000000);
                    }
                    actor->flags |= 0x40;
                }
            }
        } else if (BitsetAndAcc(0, loaded, sRoomsLoaded, count)) {
            if (actor->msgFn != 0) {
                offMsg.actor = actor;
                offMsg.on = 0;
                if (actor->flags & 0x40) {
                    actor->msgFn(6, &offMsg);
                    ActorPlayAnim(actor->id, 0xB22A9C2C, 0x24000000);
                }
                actor->flags &= ~0x40;
            }
        }
    }
    if (actor->msgFn != 0) {
        int node = actor->objIndex;

        if (actor->flags & 0x80) {
            int visible = 0;

            while (node != -1) {
                ObjNode* e = &lbl_804D41EC[node];
                if (sRoomsLoaded[e->owner / 32] & (1 << (e->owner & 31))) {
                    visible = 1;
                    break;
                }
                node = e->next;
            }
            if (!visible) {
                hiddenMsg.actor = actor;
                actor->flags &= ~0x80;
                actor->msgFn(0x7208, &hiddenMsg);
            }
        } else {
            int all = 1;

            while (node != -1) {
                ObjNode* e = &lbl_804D41EC[node];
                if (BitTestAt(sRoomsResident, e->owner) || !BitTestAt(sRoomsLoaded, e->owner)) {
                    all = 0;
                    break;
                }
                node = e->next;
            }
            if (all) {
                loadedMsg.actor = actor;
                actor->flags |= 0x80;
                actor->msgFn(0x7207, &loadedMsg);
            }
        }
    }
}

// RoomsFindAtInt: indices of the rooms (from 1) whose grown box contains an integer point, at most max.
int RoomsFindAtInt(IVec3* p, int* out, int max) {
    int* next = out;
    int i;
    int count = 0;

    for (i = 1; i < lbl_804D41D0; i++) {
        IBox b = lbl_804D41D4[i].box;
        IBoxGrow(&b, &lbl_80341F8C);
        if (IBoxHas(&b, p)) {
            count++;
            *next++ = i;
            if (count >= max) {
                break;
            }
        }
    }
    if (count == 0) {
        count = 1;
        *out = 0;
    }
    return count;
}

// An actor found by the sphere queries, with its squared distance from the centre.
typedef struct NearActor {
    float dist;    // 0x00
    Actor* actor;  // 0x04
} NearActor;

extern NearActor* lbl_804D41F0;    // actors found by the running query
extern int lbl_804D41F4;           // number of them
int ModelBoneHitCapsule(Box* box, Mtx34* mtx, float radius, Vec3* center);
typedef void (*NearActorFn)(Actor* actor, void* arg, float dist);

// Is the actor already in the query's list? Inline: the same block in both sphere queries, leaving 1 or 0.
static inline int NearActorListed(const Actor* actor) {
    int i;

    for (i = 0; i < lbl_804D41F4; i++) {
        if (lbl_804D41F0[i].actor == actor) {
            return 1;
        }
    }
    return 0;
}

// RoomsActorsNear: lists (and passes to the callback) the actors (flag 0x10, type not in excluded) of the rooms the
// sphere touches whose position is within radius. Returns whether there was any.
extern "C" int fn_8001EAF8(IVec3* pos, int radius, NearActorFn fn, void* arg, u32* excluded) {
    int radiusSq = radius * radius;
    int i;

    lbl_804D41F4 = 0;
    for (i = 0; i < lbl_804D41D0; i++) {
        Room* room = &lbl_804D41D4[i];
        Box box;
        Vec3 center;

        center.x = (float)pos->x;
        center.y = (float)pos->y;
        center.z = (float)pos->z;
        fn_8016D864(&box, &room->box);
        if (ModelBoneHitCapsule(&box, 0, (float)radius, &center)) {
            ObjNode* node;
            for (int n = room->head[0]; n != -1; n = node->next) {
                node = &lbl_804D41EC[n];
                Actor* actor = node->actor;

                if (!(actor->flags & 0x10)) {
                    continue;
                }
                if (excluded != 0) {
                    int type = actor->id >> 24;
                    if (excluded[type / 32] & (1 << (type & 31))) {
                        continue;
                    }
                }
                if (NearActorListed(actor)) {
                    continue;
                }
                int dy = pos->y - actor->pos.y;
                int dz = pos->z - actor->pos.z;
                int dx = pos->x - actor->pos.x;
                int distSq = dx * dx + (dy * dy + dz * dz);
                if (distSq <= radiusSq && lbl_804D41F4 < 0x100) {
                    lbl_804D41F0[lbl_804D41F4].actor = actor;
                    lbl_804D41F0[lbl_804D41F4].dist = (float)distSq;
                    lbl_804D41F4++;
                }
            }
        }
    }
    if (lbl_804D41F4 > 0) {
        if (fn != 0) {
            for (i = 0; i < lbl_804D41F4; i++) {
                fn(lbl_804D41F0[i].actor, arg, lbl_804D41F0[i].dist);
            }
        }
        return 1;
    }
    return 0;
}

// RoomsActorsInSphere: like fn_8001EAF8, but tests each actor's box (at +0x40) against the sphere.
extern "C" int fn_8001ED98(IVec3* pos, int radius, NearActorFn fn, void* arg, u32* excluded) {
    int i;

    lbl_804D41F4 = 0;
    for (i = 0; i < lbl_804D41D0; i++) {
        Room* room = &lbl_804D41D4[i];
        Box box;
        Vec3 center;

        center.x = (float)pos->x;
        center.y = (float)pos->y;
        center.z = (float)pos->z;
        fn_8016D864(&box, &room->box);
        if (ModelBoneHitCapsule(&box, 0, (float)radius, &center)) {
            ObjNode* node;
            for (int n = room->head[0]; n != -1; n = node->next) {
                node = &lbl_804D41EC[n];
                Actor* actor = node->actor;

                if (!(actor->flags & 0x10)) {
                    continue;
                }
                if (excluded != 0) {
                    int type = actor->id >> 24;
                    if (excluded[type / 32] & (1 << (type & 31))) {
                        continue;
                    }
                }
                if (NearActorListed(actor)) {
                    continue;
                }
                Mtx34 m;
                Box actorBox;
                Vec3 p;

                ActorGetMatrix(&m, actor);
                p.x = (float)pos->x;
                p.y = (float)pos->y;
                p.z = (float)pos->z;
                fn_8016D864(&actorBox, actor->ptr40);
                if (ModelBoneHitCapsule(&actorBox, &m, (float)radius, &p)) {
                    int dy = pos->y - actor->pos.y;
                    int dz = pos->z - actor->pos.z;
                    int dx = pos->x - actor->pos.x;
                    int distSq = dx * dx + (dy * dy + dz * dz);

                    if (lbl_804D41F4 < 0x100) {
                        lbl_804D41F0[lbl_804D41F4].actor = actor;
                        lbl_804D41F0[lbl_804D41F4].dist = (float)distSq;
                        lbl_804D41F4++;
                    }
                }
            }
        }
    }
    if (lbl_804D41F4 > 0) {
        if (fn != 0) {
            for (i = 0; i < lbl_804D41F4; i++) {
                fn(lbl_804D41F0[i].actor, arg, lbl_804D41F0[i].dist);
            }
        }
        return 1;
    }
    return 0;
}

// RoomsSelectCurrent: picks the room under the camera from the visible set and caches its settings.
void RoomsSelectCurrent(void) {
    u32 bits[0x400 / 32];
    int idx[0x400];

    fn_8001C23C(bits, 0x400, (Vec3*)((char*)fn_800C6448() + 0x24));
    if (BitsetToIndices((long*)idx, 0x400, bits, 0x400) != 0) {
        lbl_804D4230 = &lbl_804D41D4[idx[0]];
        lbl_804D4234 = (int)(lbl_804D4230->fogNear / 8.0f);
        lbl_804D4238 = (int)(lbl_804D4230->fogFar / 8.0f);
        lbl_804D423C = lbl_804D4230->r;
        lbl_804D4240 = lbl_804D4230->g;
        lbl_804D4244 = lbl_804D4230->b;
    } else {
        lbl_804D4230 = lbl_804D41D4;
    }
}

// RoomsFrame: advances the frame counter and refreshes the rooms once a camera exists.
void RoomsFrame(void) {
    lbl_804D41F8++;
    if (lbl_804D41D4 != 0 && fn_800C64AC() != 0) {
        fn_8001D89C();
    }
}

// RoomsLoadedReset: clears the loaded-room bitset and lets the dependent subsystems free what they held.
void RoomsLoadedReset(void) {
    u32 bits[0x400 / 32];

    BitClear(bits, 0x400);
    fn_8001C6F4(sRoomsLoaded, bits, 0x400);
    TurfReleaseFinished();
    fn_8003CF98();
    TextureFlushReleases();
    StreamSlotsRelease();
    fn_80093180();
    BitsetClear(sRoomsLoaded, 0x400);
}

// RoomsMarkAt: sets the bit of the room(s) that contain a world position. A portal box wins over a room
// box; if no portal contains the point, the first room box that does is used.
extern "C" void fn_8001C23C(u32* bits, int n, Vec3* pos) {
    int px = (int)pos->x;
    int py = (int)pos->y;
    int pz = (int)pos->z;
    int found = 0;
    int r;
    int j;

    BitsetClear(bits, n);
    for (r = 1; r < lbl_804D41D0; r++) {
        Room* room = &lbl_804D41D4[r];
        for (j = 0; j < room->portalCount; j++) {
            if (IBoxHasXYZ(&room->portals[j].box, px, py, pz)) {
                found = 1;
                BitSetAt(bits, r);
                break;
            }
        }
    }
    if (!found) {
        for (r = 1; r < lbl_804D41D0; r++) {
            IBox* b = &lbl_804D41D4[r].box;
            if (IBoxHasXYZ(b, px, py, pz)) {
                found = 1;
                BitSetAt(bits, r);
                break;
            }
        }
    }
    if (!found) {
        for (r = 1; r < lbl_804D41D0; r++) {
            IBox* b = &lbl_804D41D4[r].box;
            if (IBoxHasXYZ(b, px, py, pz)) {
                BitSetAt(bits, r);
                return;
            }
        }
    }
}

// The 0x404-byte list block handed to fn_800137DC (a count, then the entries).
typedef struct VolList {
    int count;
    int items[0x100];
} VolList;

extern int lbl_804D2654;     // room volume updates on
extern int lbl_804D4228;     // material debug on
extern int lbl_804D263C;     // material debug: only this portal (modulo the count), or all when negative
extern int lbl_804D422C;     // material debug: index into lbl_80393CB0
extern int lbl_804D4214;     // room debug text on
extern int lbl_80393CB0[];   // material ids ("With material" -1, "No material" 0, then 0x81..)
extern VolList lbl_803DD194;
int TurfGetRegionBounds(int id, int* out);
int HuntBotHit(void* obj, float* p);
void LightsClearPending(void);
extern "C" {
void fn_80027CD8(Actor* actor, Vec3* pos, int arg);
void fn_80026B50(void* block, int a, int b);
void fn_800137DC(int id, int flag, VolList* list);
void fn_8002AAC4(int id, int material);
}

// A view the rooms are drawn for (0x80 bytes): the room it is in and the probe the hunters test.
typedef struct RoomView {
    int room;        // 0x00
    u8 pad04[0x10 - 0x04];
    Frustum probe;   // 0x10
} RoomView;

extern int lbl_804D2640;     // room fog on
extern int lbl_804D4200;     // number of views
extern RoomView* lbl_804D4204;
extern "C" {
void fn_80008AD8(void* state);   // save render state
void fn_8000895C(void* state);   // restore render state
}

// RoomProbeVolumes: tests a probe against the region volumes of a room's open portals and applies the ones it
// hits (mode 0: light the room's layer-1 actors from the volume centre and fill the shared list; mode 2: the
// caller's list; mode 1: no list); then the material debug and the room debug line break.
static inline void RoomProbeVolumes(int room, void* probe, int mode, VolList* list) {
    int i;
    int j;

    if (lbl_804D2654 != 0) {
        for (i = 0; i != lbl_804D41D4[room].portalCount; i++) {
            s16 flags = lbl_804D41D4[room].portals[i].other;
            if (!(flags & 4) && (flags & 8)) {
                Portal* pt = &lbl_804D41D4[room].portals[i];
                for (j = 0; j < pt->volCount; j++) {
                    Box b;
                    int id = (s16)pt->vols[j];
                    int hit;

                    if (TurfGetRegionBounds(id, (int*)&b) != 0) {
                        hit = HuntBotHit(probe, &b.min.x);
                        if (hit != -1) {
                            int flag = hit != 1;
                            if (mode == 0) {
                                Vec3 c;
                                Room* r;
                                s32 n;

                                c.x = b.max.x + b.min.x;
                                c.y = b.max.y + b.min.y;
                                c.z = b.max.z + b.min.z;
                                r = &lbl_804D41D4[room];
                                LightsClearPending();
                                for (n = r->head[1]; n != -1; n = lbl_804D41EC[n].next) {
                                    fn_80027CD8(lbl_804D41EC[n].actor, &c, 1);
                                }
                                fn_80026B50(&lbl_803DD194, 1, 0);
                                lbl_803DD194.count = 0;
                                fn_800137DC(id, flag, &lbl_803DD194);
                            } else {
                                fn_800137DC(id, flag, mode == 2 ? list : 0);
                            }
                        }
                    }
                }
            }
        }
    }
    if (lbl_804D4228 != 0) {
        for (i = 0; i != lbl_804D41D4[room].portalCount; i++) {
            Portal* pt = &lbl_804D41D4[room].portals[i];
            if ((pt->other & 0x10) &&
                (lbl_804D263C < 0 || i == lbl_804D263C % lbl_804D41D4[room].portalCount)) {
                fn_8002AAC4(pt->id, lbl_80393CB0[lbl_804D422C]);
            }
        }
    }
    if (lbl_804D4214 != 0) {
        ScreenPrintf("\n");
    }
}

// The fog of a view's room: its own fog when it has one, else the saved fog; the start comes from the room.
static inline void RoomApplyFog(int room) {
    FogState f;
    FogState saved;

    if (lbl_804D2640 != 0) {
        Room* r = &lbl_804D41D4[room];
        if (r->link & 2) {
            f.on = 1;
            f.color.r = r->r;
            f.color.g = r->g;
            f.color.b = r->b;
            f.color.a = 0xFF;
            f.fogNear = r->fogNear;
            f.fogFar = r->fogFar;
            f.start = r->state / 4096.0f;
            fn_8000895C(&f);
        } else {
            saved = sSavedFog;
            saved.start = r->state / 4096.0f;
            fn_8000895C(&saved);
        }
    }
}

// The lights chosen for an object (fn_80026B50 fills it for at most 8 of them).
typedef struct ActorLights {
    u8 header[0x20];
    u8 lights[8][0x3C];
} ActorLights;

// What an actor's handler is given to draw it (messages 0 and 9).
typedef struct ActorDrawMsg {
    Actor* actor;         // 0x00
    int clip;             // 0x04: result of the frustum test (0: partly inside)
    u8 pad08[0x10 - 0x08];
    ActorLights lights;   // 0x10
} ActorDrawMsg;

// ActorMarkLights: offers every light (list 1) of the rooms the actor is in to the light chooser.
// Inline: its position vector lies below the locals of the function around it.
static inline void ActorMarkLights(Actor* actor, int mask) {
    Vec3 pos;
    int link = actor->objIndex;

    pos.x = actor->pos.x;
    pos.y = actor->pos.y;
    pos.z = actor->pos.z;
    LightsClearPending();
    while (link != -1) {
        for (int k = lbl_804D41D4[lbl_804D41EC[link].owner].head[1]; k != -1; k = lbl_804D41EC[k].next) {
            fn_80027CD8(lbl_804D41EC[k].actor, &pos, mask);
        }
        link = lbl_804D41EC[link].next;
    }
}

void ClockCheckProximityTrigger(struct ClockProximitySource* source, struct ClockProximityTarget* target, void* arg);
int* ViewOctahedronBounds(int* model, const void* actor);
extern "C" void fn_80021D64(Room* room, void* probe);

// Inline: retail starts this loop with "li r31,0; mr r27,r31", the zero copy of an inlined body.
static inline void RoomsLightViewActors(void) {
    int i;

    for (i = 0; i < lbl_804D4200; i++) {
        Room* room = &lbl_804D41D4[lbl_804D4204[i].room];
        Frustum* probe = &lbl_804D4204[i].probe;

        if (lbl_804D4228 == 0) {
            for (int n = room->head[0]; n != -1; n = lbl_804D41EC[n].next) {
                Actor* actor = lbl_804D41EC[n].actor;

                if ((actor->flags & 0x1000) && actor->objIndex2 != lbl_804D41F8) {
                    Box b;

                    fn_8016D864(&b, ViewOctahedronBounds((int*)actor->model, actor));
                    if (HuntBotHit(probe, &b.min.x) != -1) {
                        ActorLights lights;

                        ActorMarkLights(actor, 0x20);
                        fn_80026B50(&lights, 0x20, 0);
                        ClockCheckProximityTrigger((struct ClockProximitySource*)actor,
                                                   (struct ClockProximityTarget*)&lights,
                                                   (void*)(room - lbl_804D41D4));
                    }
                }
            }
        }
    }
}

// RoomsTickViews: for every view, checks the proximity triggers (actor flag 0x1000) of the actors in the view's
// room that the view can see, giving them their lights.
extern "C" void fn_8001CE28(void) {
    lbl_804D41F8++;
    if (lbl_804D41D4 != 0) {
        RoomsLightViewActors();
    }
}

// RoomsDrawActors: draws the actors of every view's room, with the room's fog, and sends message 0 to the actors of
// the room's third list.
extern "C" void fn_8001D040(void) {
    int i;

    lbl_804D41F8++;
    if (lbl_804D41D4 != 0) {
        fn_80008AD8(&sSavedFog);
        for (i = 0; i < lbl_804D4200; i++) {
            RoomApplyFog(lbl_804D4204[i].room);
            fn_80021D64(&lbl_804D41D4[lbl_804D4204[i].room], &lbl_804D4204[i].probe);
            for (int n = lbl_804D41D4[lbl_804D4204[i].room].head[2]; n != -1; n = lbl_804D41EC[n].next) {
                Actor* actor = lbl_804D41EC[n].actor;
                ActorDrawMsg draw;

                draw.actor = actor;
                if (actor->msgFn != 0) {
                    actor->msgFn(0, &draw);
                }
                actor->objIndex2 = lbl_804D41F8;
            }
        }
        fn_8000895C(&sSavedFog);
    }
}

// RoomsDrawViews: for every view, the fog of its room (or the saved fog with the room's start) and the
// probe of the room's volumes; the render state is saved before and restored after.
extern "C" void fn_8001D258(void) {
    int i;

    if (lbl_804D41D4 != 0) {
        fn_80008AD8(&sSavedFog);
        for (i = 0; i < lbl_804D4200; i++) {
            RoomApplyFog(lbl_804D4204[i].room);
            RoomProbeVolumes(lbl_804D4204[i].room, &lbl_804D4204[i].probe, 0, 0);
        }
        fn_8000895C(&sSavedFog);
    }
}

// RoomProbe: the volume probe of one room for a hunter, with the caller's list if it gives one.
extern "C" void fn_8001D5DC(int room, void* probe, VolList* list) {
    RoomProbeVolumes(room, probe, list ? 2 : 1, list);
}

typedef struct Rect {
    float x0, y0, x1, y1;
} Rect;

// A room reached by the visible-room search (0x90 bytes): the part of the screen its openings leave.
typedef struct RoomPortalView {
    int room;         // 0x00
    u8 pad04[0x10 - 0x04];
    Rect rect;        // 0x10
    Frustum frustum;  // 0x20
} RoomPortalView;

extern RoomPortalView* lbl_804D4208;
extern int lbl_804D4084;       // nonzero: drawing the mirrored view
extern float gAspectScale;
extern "C" {
float fn_800097B4(void);                      // projection distance
int fn_800094D8(int item, int value);
void fn_800A0100(void* m);                    // selects the matrix used by fn_800A0094
void fn_800A0094(Vec3* out, Vec3* in);        // transforms a vector by the selected matrix
void fn_8001E370(Volume* v, Rect* out);       // screen rectangle of a volume
}
float Tan(float x);
Vec3* ReflectGetTarget(void);
int RectUnion(const Rect* a, const Rect* b, Rect* out);
int RectIntersect(const Rect* a, const Rect* b, Rect* out);
void ViewFrustumUpdate(float* out, const Vec3* eye, const Vec3* side, const Vec3* fwd, float angle, float fov,
                       float nearD, float farD);
void ViewFrustumBuild(float* out, const Vec3* eye, const Vec3* fwd, const Vec3* c0, const Vec3* c1, const Vec3* c2,
                      const Vec3* c3, float nearD, float farD);

// RoomViewAdd: lists a loaded room for drawing when its box is inside the frustum. Inline: the same block with its
// own box is in fn_8001D89C twice.
static inline void RoomViewAdd(int room, Frustum* f) {
    if (sRoomsLoaded[room / 32] & (1 << (room & 31))) {
        Box b;

        fn_8016D864(&b, &lbl_804D41D4[room].box);
        if (HuntBotHit(f, &b.min.x) != -1 && lbl_804D4200 < 0x20) {
            lbl_804D4204[lbl_804D4200].room = room;
            lbl_804D4204[lbl_804D4200].probe = *f;
            lbl_804D4200++;
        }
    }
}

// RoomPortalViewSet: fills dst for the room behind an opening of src's room; 0 if the opening is out of sight.
// Inline: each path leaves its 0 or 1 in a register that the caller tests.
static inline int RoomPortalViewSet(RoomPortalView* dst, RoomPortalView* src, RoomLink* link, Volume* v) {
    if (v->always != 0) {
        Box b;

        fn_8016D864(&b, &lbl_804D41D4[link->room].box);
        if (HuntBotHit(&sViewFrustum, &b.min.x) != -1) {
            dst->room = link->room;
            dst->rect.x0 = src->rect.x0;
            dst->rect.y0 = src->rect.y0;
            dst->rect.x1 = src->rect.x1;
            dst->rect.y1 = src->rect.y1;
            return 1;
        }
        return 0;
    } else {
        Box b;
        Rect r;
        Rect clip;

        fn_8016D864(&b, &v->box);
        if (HuntBotHit(&sViewFrustum, &b.min.x) == -1) {
            return 0;
        }
        fn_8001E370(v, &r);
        if (RectIntersect(&src->rect, &r, &clip)) {
            dst->room = link->room;
            dst->rect.x0 = clip.x0;
            dst->rect.y0 = clip.y0;
            dst->rect.x1 = clip.x1;
            dst->rect.y1 = clip.y1;
            return 1;
        }
        return 0;
    }
}

// RoomPortalViewFrustum: the frustum through the four corners of a view's rectangle (corners swapped in the mirrored
// view). Inline: its corner vectors lie below the locals of the inlines expanded before it.
static inline void RoomPortalViewFrustum(RoomPortalView* view, Mtx34* cam, Vec3* up, float dist, int farDist) {
    Frustum* f = &view->frustum;
    Vec3 c0;
    Vec3 c1;
    Vec3 c2;
    Vec3 c3;

    c0.x = view->rect.x0;
    c0.y = dist;
    c0.z = view->rect.y1;
    c1.x = view->rect.x1;
    c1.y = dist;
    c1.z = view->rect.y1;
    c2.x = view->rect.x0;
    c2.y = dist;
    c2.z = view->rect.y0;
    c3.x = view->rect.x1;
    c3.y = dist;
    c3.z = view->rect.y0;
    fn_800A0100(cam);
    fn_800A0094(&c0, &c0);
    fn_800A0094(&c1, &c1);
    fn_800A0094(&c2, &c2);
    fn_800A0094(&c3, &c3);
    c0.x += cam->pos.x;
    c0.y += cam->pos.y;
    c0.z += cam->pos.z;
    c1.x += cam->pos.x;
    c1.y += cam->pos.y;
    c1.z += cam->pos.z;
    c2.x += cam->pos.x;
    c2.y += cam->pos.y;
    c2.z += cam->pos.z;
    c3.x += cam->pos.x;
    c3.y += cam->pos.y;
    c3.z += cam->pos.z;
    if (lbl_804D4084 != 0) {
        ViewFrustumBuild((float*)f, &cam->pos, up, &c1, &c0, &c3, &c2, 1.0f, farDist);
    } else {
        ViewFrustumBuild((float*)f, &cam->pos, up, &c0, &c1, &c2, &c3, 1.0f, farDist);
    }
}

// Builds the list of rooms to draw: from the room(s) the eye is in, goes through every open volume the view can see,
// narrowing the screen rectangle, then gives each room reached a frustum of its own. Outside the rooms every
// loaded room in the view is listed.
extern "C" void fn_8001D89C(void) {
    static float aspect = 4.0f / 3.0f;
    int rooms[0x20];
    Mtx34 cam;
    Vec3 up;
    Vec3 fwd;
    IVec3 eye;
    float dist;
    float fov;
    int farDist;
    int* start;
    int startCount;
    int count;

    dist = fn_800097B4();
    farDist = fn_800094D8(9, -2);
    fov = fn_800094D8(2, -2);
    aspect = gAspectScale;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    fwd.x = 0.0f;
    fwd.y = 0.0f;
    fwd.z = 1.0f;
    cam = *fn_800C64AC();
    if (lbl_804D4084 != 0) {
        Vec3* target = ReflectGetTarget();
        eye.x = (int)target->x;
        eye.y = (int)target->y;
        eye.z = (int)target->z;
    } else {
        eye.x = (int)cam.pos.x;
        eye.y = (int)cam.pos.y;
        eye.z = (int)cam.pos.z;
    }
    fn_800A0100(&cam);
    fn_800A0094(&up, &up);
    fn_800A0094(&fwd, &fwd);
    ViewFrustumUpdate((float*)&sViewFrustum, &cam.pos, &fwd, &up, fov, aspect, 1.0f, farDist);
    ViewFrustumUpdate((float*)&sViewFrustumWide, &cam.pos, &fwd, &up, 25.0f + fov, aspect, 1.0f, farDist);

    start = rooms;
    startCount = RoomsListAt(&eye, start, 0x20);
    lbl_804D4200 = 0;
    count = startCount;
    if (rooms[0] == 0) {
        Tan(3.1415927f * (fov / 2.0f) / 180.0f);   // the result is not used here
        for (int i = 1; i < lbl_804D41D0; i++) {
            RoomViewAdd(i, &sViewFrustum);
        }
    } else {
        float h = dist * Tan(3.1415927f * (fov / 2.0f) / 180.0f);
        float w = h * aspect;

        for (int i = 0; i < startCount && i < 0x20; i++) {
            lbl_804D4208[i].room = *start++;
            lbl_804D4208[i].rect.x0 = -w;
            lbl_804D4208[i].rect.y0 = -h;
            lbl_804D4208[i].rect.x1 = w;
            lbl_804D4208[i].rect.y1 = h;
        }
        for (int i = 0; i < count && i < 0x20; i++) {
            Room* room = &lbl_804D41D4[lbl_804D4208[i].room];

            for (int j = 0; j < room->linkCount; j++) {
                RoomLink* link = &room->links[j];
                Volume* v = &lbl_804D41DC[link->volume];
                Box b;

                if (v->value40 == 0 || v->frame == lbl_804D41F8) {
                    continue;
                }
                v->frame = lbl_804D41F8;
                if (v->always == 0) {
                    fn_8016D864(&b, &v->box);
                    if (HuntBotHit(&sViewFrustum, &b.min.x) == -1) {
                        continue;
                    }
                }
                int found = 0;
                for (int k = 0; k < count; k++) {
                    if (link->room == lbl_804D4208[k].room) {
                        if (v->always != 0) {
                            lbl_804D4208[k].rect.x0 = -w;
                            lbl_804D4208[k].rect.y0 = -h;
                            lbl_804D4208[k].rect.x1 = w;
                            lbl_804D4208[k].rect.y1 = h;
                        } else {
                            Rect r;

                            fn_8001E370(v, &r);
                            RectUnion(&lbl_804D4208[k].rect, &r, &lbl_804D4208[k].rect);
                        }
                        found = 1;
                        break;
                    }
                }
                if (!found && RoomPortalViewSet(&lbl_804D4208[count], &lbl_804D4208[i], link, v)) {
                    count++;
                }
            }
        }
        for (int i = 0; i < count && i < 0x20; i++) {
            if (i < startCount) {
                lbl_804D4208[i].frustum = sViewFrustum;
            } else {
                RoomPortalViewFrustum(&lbl_804D4208[i], &cam, &up, dist, farDist);
            }
            RoomViewAdd(lbl_804D4208[i].room, &lbl_804D4208[i].frustum);
        }
    }
}

extern Mtx34 lbl_80449068;             // matrix fn_800A0094 transforms by
extern const IVec3 lbl_80341F98;       // margin around a volume when testing the eye
extern "C" void fn_8016E0E4(IBox* b, const IVec3* m);   // grows the box by m

// VolumeScreenRect: the screen rectangle the volume covers. When the eye is inside it (grown by a margin) this is
// the whole screen; else the triangles of its opening are moved into view space, clipped against the near plane
// and projected, and out bounds them.
extern "C" void fn_8001E370(Volume* v, Rect* out) {
    Mtx34 cam;
    Vec3 rel[3];
    Vec3 view[3];
    Vec3 proj[5];
    Vec3 clipped[5];
    IBox box;
    IVec3 margin;
    IVec3 eye;
    float dist;
    int i;

    dist = fn_800097B4();
    lbl_80449068 = cam = *fn_800C64AC();
    eye.x = (int)cam.pos.x;
    eye.y = (int)cam.pos.y;
    eye.z = (int)cam.pos.z;
    box = v->box;
    margin = lbl_80341F98;
    fn_8016E0E4(&box, &margin);
    if (IBoxHas(&box, &eye)) {
        float h = dist * Tan(3.1415927f * (fn_800094D8(2, -2) / 2.0f) / 180.0f);
        float w = h * gAspectScale;

        out->x0 = -w;
        out->y0 = -h;
        out->x1 = w;
        out->y1 = h;
        return;
    }
    out->x1 = -3.4028235e38f;
    out->y1 = -3.4028235e38f;
    out->x0 = 3.4028235e38f;
    out->y0 = 3.4028235e38f;
    for (i = 0; i < v->pointCount; i += 3) {
        Vec3* points = v->points;
        int inside;
        Vec3* w;
        int k;
        int count;
        float y;

        if (i == 0) {
            for (k = 0; k < 3; k++) {
                rel[k].x = points[k].x - (float)eye.x;
                rel[k].y = points[k].y - (float)eye.y;
                rel[k].z = points[k].z - (float)eye.z;
                fn_800A0094(&view[k], &rel[k]);
            }
        } else if (i == 3) {
            rel[0].x = points[0].x - (float)eye.x;
            rel[0].y = points[0].y - (float)eye.y;
            rel[0].z = points[0].z - (float)eye.z;
            fn_800A0094(&view[0], &rel[0]);
            rel[1].x = points[2].x - (float)eye.x;
            rel[1].y = points[2].y - (float)eye.y;
            rel[1].z = points[2].z - (float)eye.z;
            fn_800A0094(&view[1], &rel[1]);
            rel[2].x = points[4].x - (float)eye.x;
            rel[2].y = points[4].y - (float)eye.y;
            rel[2].z = points[4].z - (float)eye.z;
            fn_800A0094(&view[2], &rel[2]);
        }

        y = view[0].y;
        inside = y >= 0.0f;
        w = clipped;
        for (k = 0; k < 3; k++) {
            int next = (k + 1) % 3;
            float nextY;
            int nextInside;

            if (inside) {
                *w++ = view[k];
            }
            nextY = view[next].y;
            nextInside = nextY >= 0.0f;
            if (inside != nextInside) {
                float t = (0.0f - y) / (nextY - y);

                w->x = view[k].x + t * (view[next].x - view[k].x);
                w->y = 0.0f;
                w->z = view[k].z + t * (view[next].z - view[k].z);
                w++;
            }
            y = nextY;
            inside = nextInside;
        }

        count = w - clipped;
        for (k = 0; k < count && k < 3; k++) {
            float s = dist / (clipped[k].y > 1.0f ? clipped[k].y : 1.0f);

            proj[k].x = s * clipped[k].x;
            proj[k].y = s * clipped[k].y;
            proj[k].z = s * clipped[k].z;
            if (proj[k].x > out->x1) {
                out->x1 = proj[k].x;
            }
            if (proj[k].x < out->x0) {
                out->x0 = proj[k].x;
            }
            if (proj[k].z > out->y1) {
                out->y1 = proj[k].z;
            }
            if (proj[k].z < out->y0) {
                out->y0 = proj[k].z;
            }
        }
    }
}

extern "C" void fn_8016D724(IBox* out, const Box* b);   // float box -> integer box
extern "C" int fn_80031E48(IBox* a, IBox* b);           // integer boxes overlap
int ModelBoneHitReset(int model, const Box* box, int* out);

// What a line hit gives the filter (the info part of a collected hit).
typedef struct HitInfo {
    Actor* actor;     // 0x00
    IBox* line;       // 0x04
    int query;        // 0x08
    int kind;         // 0x0c: the hit's flags
    int unk10;        // 0x10
    int unk14;        // 0x14
    int unk18;        // 0x18
    int unk1c;        // 0x1c
    Actor* self;      // 0x20: who is casting
    int part;         // 0x24: room index
    u8 pad28[0x30 - 0x28];
    int data[6];      // 0x30: position, then normal (fixed point)
} HitInfo;

// Fills a line hit's info. Inline: the same stores in the same order in fn_800228F4 and fn_8001F718.
static inline void HitInfoFill(HitInfo* h, Actor* actor, IBox* line, int query, const IVec3* pos,
                               const IVec3* normal, int flags) {
    h->actor = actor;
    h->data[0] = pos->x;
    h->data[1] = pos->y;
    h->data[2] = pos->z;
    h->data[3] = normal->x;
    h->data[4] = normal->y;
    h->data[5] = normal->z;
    h->query = query;
    h->line = line;
    h->kind = flags;
    h->unk14 = 0;
    h->unk18 = 0;
    h->unk1c = -1;
    h->unk10 = -1;
}

typedef struct HitReport {
    Actor* target;    // 0x00
    Actor* actor;     // 0x04
    int kind;         // 0x08
    int part;         // 0x0c
    u8 pad10[0x14 - 0x10];
    int data[6];      // 0x14
} HitReport;

extern "C" int fn_8002198C(HitInfo* hit, HitReport* rep);
extern "C" int fn_8001F928(Actor* self, IBox* line, u32 query, int (*filter)(void*, int), int arg);

// RoomsFindFloor: casts downwards from pos (nudging it sideways up to four times when nothing is hit) and reports
// the hit: its height (returned), normal, kind, actor and the hit room's value at +0x64.
extern "C" int fn_8001F0DC(Actor* self, IVec3* pos, u32 query, IVec3* normal, int* kind, Actor** actor, int* hit,
                           int* roomValue) {
    IVec3 offsets[4] = {{1, 0, 0}, {-2, 0, 0}, {1, 1, 0}, {0, -2, 0}};
    HitReport rep = {0};
    IBox line;
    int i;

    if (lbl_804D2638 == 0) {
        query |= 0x80000000;
    }
    line.min = *pos;
    line.min.z += 0x20;
    line.max = *pos;
    line.max.z -= 0x8000;
    rep.target = self;
    for (i = 0; i < 4; i++) {
        if (fn_8001F928(self, &line, query | 0x14000000, (int (*)(void*, int))fn_8002198C, (int)&rep)) {
            if (normal != 0) {
                *normal = *(IVec3*)&rep.data[3];
            }
            if (kind != 0) {
                *kind = rep.kind;
            }
            if (actor != 0) {
                *actor = rep.actor;
            }
            if (hit != 0) {
                *hit = 1;
            }
            if (roomValue != 0) {
                int room = rep.part;

                if (room >= 0 && room < lbl_804D41D0) {
                    *roomValue = lbl_804D41D4[room].unk64;
                } else {
                    *roomValue = 0;
                }
            }
            return rep.data[2];
        }
        line.min.x += offsets[i].x;
        line.min.y += offsets[i].y;
        line.max.x += offsets[i].x;
        line.max.y += offsets[i].y;
    }
    if (hit != 0) {
        *hit = 0;
    }
    return pos->z;
}

// Runs the bone hit test of every volume model of the portals touched by `box` (rooms from 1).
extern "C" int fn_8001F368(const Box* box, int* out) {
    IBox ib;
    int i;
    Room* r;
    int j;
    Portal* p;
    int k;

    fn_8016D724(&ib, box);
    for (i = 1; i != lbl_804D41D0; i++) {
        r = &lbl_804D41D4[i];
        if (fn_80031E48(&ib, &r->box)) {
            for (j = 0; j != r->portalCount; j++) {
                p = &r->portals[j];
                if (fn_80031E48(&ib, &p->box)) {
                    for (k = 0; k != p->volCount; k++) {
                        ModelBoneHitReset(p->vols[k], box, out);
                    }
                }
            }
        }
    }
    return *out != 0;
}

struct TriCache;
extern "C" int fn_800353F8(TriCache* cache, Vec3* start, Vec3* end, Vec3* outPoint, Vec3* outNormal, int* outSurface,
                           u8* outShade);

// What the box hit test of the rooms is given.
typedef struct BoxHitQuery {
    Actor* self;                       // 0x00
    IBox* box;                         // 0x04: the tested box, in at's frame
    Actor* at;                         // 0x08: places the box
    int (*filter)(void*, int);         // 0x0C
    int arg;                           // 0x10
    u8 pad14[0x20 - 0x14];             // not set here
    IBox bounds;                       // 0x20: of the box, placed by at
} BoxHitQuery;

extern "C" void fn_80021A58(Room* room, BoxHitQuery* q, int* result);
extern "C" void fn_8009F5B0(Actor* actor);
extern "C" void fn_8009F50C(s32* out, const s32* in);
extern s32 lbl_80393C50[];      // box corner table (8 * 3 component indices)
int ModelBoneHitCylinder(int model, int box, int mtx);

// Bounds of a box (its six words) rotated by an actor.
static inline void BoxRotatedBounds(const int* box, Actor* at, IBox* out) {
    int maxz, maxy, maxx;
    int minz, miny, minx;
    s32 v[3];
    s32 t[3];
    int i;

    minx = 0x2000;
    miny = minx;
    minz = minx;
    maxx = -0x2000;
    maxy = maxx;
    maxz = maxx;
    fn_8009F5B0(at);
    for (i = 0; i < 8; i++) {
        v[0] = box[lbl_80393C50[i * 3 + 0]];
        v[1] = box[lbl_80393C50[i * 3 + 1]];
        v[2] = box[lbl_80393C50[i * 3 + 2]];
        fn_8009F50C(t, v);
        if (t[0] < minx) minx = t[0];
        if (t[1] < miny) miny = t[1];
        if (t[2] < minz) minz = t[2];
        if (t[0] > maxx) maxx = t[0];
        if (t[1] > maxy) maxy = t[1];
        if (t[2] > maxz) maxz = t[2];
    }
    out->min.x = minx;
    out->min.y = miny;
    out->min.z = minz;
    out->max.x = maxx;
    out->max.y = maxy;
    out->max.z = maxz;
}

// Does any volume model of the portal touch the query's box? Inline: leaves 1 or 0 for the caller to test.
static inline int PortalBoxHit(Portal* portal, BoxHitQuery* q) {
    int k;

    for (k = 0; k < portal->volCount; k++) {
        u16 id = portal->vols[k];
        Mtx34 m;
        Box b;

        ActorGetMatrix(&m, q->at);
        fn_8016D864(&b, q->box);
        if (ModelBoneHitCylinder(id, (int)&b, (int)&m)) {
            return 1;
        }
    }
    return 0;
}

// RoomsBoxHit: does the box (placed by at) hit anything in the rooms: their actors, then their portals' volumes.
extern "C" int fn_8001F45C(Actor* self, IBox* box, Actor* at, u32 flags, int (*filter)(void*, int), int arg) {
    int result = 0;
    BoxHitQuery q;
    int i;
    int j;

    if (lbl_804D2638 == 0) {
        flags |= 0x80000000;
    }
    BoxRotatedBounds((const int*)box, at, &q.bounds);
    q.bounds.min.x += at->pos.x;
    q.bounds.min.y += at->pos.y;
    q.bounds.min.z += at->pos.z;
    q.bounds.max.x += at->pos.x;
    q.bounds.max.y += at->pos.y;
    q.bounds.max.z += at->pos.z;
    q.box = box;
    q.filter = filter;
    q.arg = arg;
    q.self = self;
    q.at = at;
    for (i = 1; i < lbl_804D41D0; i++) {
        if (fn_80031E48(&q.bounds, &lbl_804D41D4[i].box)) {
            if ((flags & 0x80000000) == 0) {
                fn_80021A58(&lbl_804D41D4[i], &q, &result);
            }
            if (result == 0 && (flags & 0x40000000) == 0) {
                for (j = 0; j != lbl_804D41D4[i].portalCount; j++) {
                    result = PortalBoxHit(&lbl_804D41D4[i].portals[j], &q);
                    if (result) {
                        return result;
                    }
                }
            }
            if (result) {
                return result;
            }
        }
    }
    return result;
}

// RoomsLineHit: a cast along line against one triangle cache; without a cache, or when it misses, against the rooms.
extern "C" int fn_8001F718(Actor* self, IBox* line, u32 query, TriCache* cache, int (*filter)(void*, int), int arg) {
    if (cache != 0) {
        Vec3 start;
        Vec3 end;
        Vec3 pos;
        Vec3 normal;
        int surface;

        start.x = (float)line->min.x;
        start.y = (float)line->min.y;
        start.z = (float)line->min.z;
        end.x = (float)line->max.x;
        end.y = (float)line->max.y;
        end.z = (float)line->max.z;
        surface = query;
        if (fn_800353F8(cache, &start, &end, &pos, &normal, &surface, 0)) {
            if (filter != 0) {
                HitInfo info;
                IVec3 ipos;
                IVec3 inormal;

                ipos.x = (int)pos.x;
                ipos.y = (int)pos.y;
                ipos.z = (int)pos.z;
                inormal.x = (int)(4096.0f * normal.x);
                inormal.y = (int)(4096.0f * normal.y);
                inormal.z = (int)(4096.0f * normal.z);
                HitInfoFill(&info, 0, line, query, &ipos, &inormal, surface);
                return filter(&info, arg);
            }
            return 1;
        }
    }
    return fn_8001F928(self, line, query | 0x84000000, filter, arg);
}

int ModelBoneHitSphere(Vec3* from, Vec3* to, Box* box, Mtx34* mtx, Vec3* pos, Vec3* normal);
extern "C" {
void fn_8009F44C(IVec3* out, void* mtx, IVec3* in);   // into the frame of an integer matrix
int fn_800357E0(int model, Vec3* from, Vec3* to, Vec3* pos, Vec3* normal, int* flags, int a, int b);
int fn_80036BF0(Vec3* from, Vec3* to, Box* box, float* t, Vec3* pos);   // line against a box
void fn_800228F4(Actor* actor, int query, IBox* line, IVec3* pos, IVec3* normal, int flags, int room);
int fn_80022698(Actor* self, int (*filter)(void*, int), int arg);
}

// LineHitPortal: casts the line against a portal's model and records the hit; the portal's box stands in for a model
// that asks for it (0x01000000), unless the caller takes those as hits outright (0x04000000).
// Inline: the block is in fn_8001F928 twice, leaving 0 or 1 in a register that is or'ed into the caller's count.
static inline int LineHitPortal(Portal* portal, Vec3* from, Vec3* to, IBox* line, int query, int boxOk, int room) {
    int flags = query;
    Vec3 pos;
    Vec3 normal;

    if (fn_800357E0(portal->id, from, to, &pos, &normal, &flags, 0, 0)) {
        IVec3 ipos;
        IVec3 inormal;

        if (flags & 0x01000000) {
            Box b;

            if (boxOk) {
                return 1;
            }
            fn_8016D864(&b, &portal->box);
            if (fn_80036BF0(from, to, &b, 0, &pos) == 0) {
                return 0;
            }
            normal.x = 0.0f;
            normal.y = 0.0f;
            normal.z = 0.0f;
        }
        ipos.x = (int)pos.x;
        ipos.y = (int)pos.y;
        ipos.z = (int)pos.z;
        inormal.x = (int)(4096.0f * normal.x);
        inormal.y = (int)(4096.0f * normal.y);
        inormal.z = (int)(4096.0f * normal.z);
        fn_800228F4(0, query, line, &ipos, &inormal, flags, room);
        return 1;
    }
    return 0;
}

// LineNextRoom: the room behind the first opening the line meets farther along than the last one (0 if none).
// Inline: the result is left in a register (0 at the loop's end) before the caller copies and tests it.
static inline Room* LineNextRoom(Room* room, Vec3* from, Vec3* to, float* last) {
    RoomLink* links = room->links;
    int count = room->linkCount;
    int i;

    for (i = 0; i < count; i++) {
        Box b;
        float t;

        fn_8016D864(&b, &lbl_804D41DC[links[i].volume].box);
        if (fn_80036BF0(from, to, &b, &t, 0) && *last < t) {
            *last = t;
            return &lbl_804D41D4[links[i].room];
        }
    }
    return 0;
}

// Casts a line (its two ends in `line`) from the room(s) its start is in, through the openings it crosses, against the
// actors and portals of each room. Returns what fn_80022698 makes of the hits collected.
extern "C" int fn_8001F928(Actor* self, IBox* line, u32 query, int (*filter)(void*, int), int arg) {
    int rooms[8];
    Vec3 from;
    Vec3 to;
    int* start;
    int count;

    if (lbl_804D2638 == 0) {
        query |= 0x80000000;
    }
    from.x = line->min.x;
    from.y = line->min.y;
    from.z = line->min.z;
    to.x = line->max.x;
    to.y = line->max.y;
    to.z = line->max.z;
    start = rooms;
    count = RoomsListAt(&line->min, start, 8);
    if (count == 0 || rooms[0] == 0) {
        return 0;
    }
    lbl_804D4268 = 0;
    lbl_80393D70.x = line->min.x;
    lbl_80393D70.y = line->min.y;
    lbl_80393D70.z = line->min.z;
    for (int i = 0; i < count; start++, i++) {
        int index = *start;
        Room* room = &lbl_804D41D4[index];
        float last = 0.0f;

        do {
            if ((query & 0x80000000) == 0) {
                for (int n = room->head[0]; n != -1;) {
                    ObjNode* node = &lbl_804D41EC[n];
                    Actor* actor = node->actor;

                    if (actor != self && (actor->flags & 8)) {
                        Mtx34 m;
                        Box b;
                        IVec3 ipos;
                        IVec3 inormal;
                        Vec3 pos;
                        Vec3 normal;
                        IVec3 local;
                        IBox* bounds;

                        ActorGetMatrix(&m, actor);
                        fn_8016D864(&b, actor->ptr40);
                        bounds = (IBox*)actor->ptr40;
                        local.x = line->min.x - actor->pos.x;
                        local.y = line->min.y - actor->pos.y;
                        local.z = line->min.z - actor->pos.z;
                        fn_8009F44C(&local, actor, &local);
                        if (IBoxHas(bounds, &local)) {
                            ipos.x = line->min.x;
                            ipos.y = line->min.y;
                            ipos.z = line->min.z;
                            inormal.x = 0;
                            inormal.y = 0;
                            inormal.z = 0;
                            fn_800228F4(actor, query, line, &ipos, &inormal, query, index);
                        } else if (ModelBoneHitSphere((Vec3*)&from, (Vec3*)&to, (Box*)&b, (Mtx34*)&m, (Vec3*)&pos,
                                                      (Vec3*)&normal)) {
                            ipos.x = (int)pos.x;
                            ipos.y = (int)pos.y;
                            ipos.z = (int)pos.z;
                            inormal.x = (int)(4096.0f * normal.x);
                            inormal.y = (int)(4096.0f * normal.y);
                            inormal.z = (int)(4096.0f * normal.z);
                            fn_800228F4(actor, query, line, &ipos, &inormal, query, index);
                        }
                    }
                    n = node->next;
                }
            }
            if ((query & 0x40000000) == 0) {
                int portalCount = room->portalCount;
                int hit = 0;

                if ((query & 0x02000000) == 0) {
                    for (int j = 0; j < portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 0x10)) {
                            hit |= LineHitPortal(portal, &from, &to, line, query, query & 0x04000000, index);
                        }
                    }
                } else {
                    for (int j = 0; j < portalCount; j++) {
                        Portal* portal = &room->portals[j];
                        if (!(portal->other & 2) && (portal->other & 8)) {
                            hit |= LineHitPortal(portal, &from, &to, line, query, query & 0x04000000, index);
                        }
                    }
                }
                if (hit) {
                    break;
                }
            }
            room = LineNextRoom(room, &from, &to, &last);
        } while (room != 0);
    }
    return fn_80022698(self, filter, arg);
}

// fn_8001F928 with a float box, truncated to integers.
extern "C" int fn_800201E4(Actor* self, Box* b, u32 query, int (*filter)(void*, int), int arg) {
    IBox ib;

    ib.min.x = (int)b->min.x;
    ib.min.y = (int)b->min.y;
    ib.min.z = (int)b->min.z;
    ib.max.x = (int)b->max.x;
    ib.max.y = (int)b->max.y;
    ib.max.z = (int)b->max.z;
    return fn_8001F928(self, &ib, query, filter, arg);
}

extern "C" void MemFree(void* p, const char* file, int line);
extern void* lbl_804D4264;
extern void* lbl_804D420C;
extern void* lbl_804D4210;

// Frees the room database's tables.
extern "C" void fn_80020280(void) {
    if (lbl_804D41EC != 0) {
        MemFree(lbl_804D41EC, "DbRoom.c", 3153);
    }
    lbl_804D41EC = 0;
    if (lbl_804D41F0 != 0) {
        MemFree(lbl_804D41F0, "DbRoom.c", 3158);
    }
    lbl_804D41F0 = 0;
    if (lbl_804D4204 != 0) {
        MemFree(lbl_804D4204, "DbRoom.c", 3163);
    }
    lbl_804D4204 = 0;
    if (lbl_804D4208 != 0) {
        MemFree(lbl_804D4208, "DbRoom.c", 3168);
    }
    lbl_804D4208 = 0;
    if (lbl_804D4264 != 0) {
        MemFree(lbl_804D4264, "DbRoom.c", 3173);
    }
    lbl_804D4264 = 0;
    if (lbl_804D420C != 0) {
        MemFree(lbl_804D420C, "DbRoom.c", 3178);
    }
    lbl_804D420C = 0;
    if (lbl_804D4210 != 0) {
        MemFree(lbl_804D4210, "DbRoom.c", 3183);
    }
    lbl_804D4210 = 0;
}

extern int lbl_804D4218;   // debug toggle flipped by the pad
extern int lbl_804D421C;   // "Loaded Rooms" page on
extern int lbl_804D4224;
extern "C" int fn_800059D0(int button);
extern "C" void fn_8001BC84(void);
void ModelPhysicsReset(int a, int b);
void TurfReleaseFinished(void);
void StreamSlotsRelease(void);

static void RoomsReleaseUnloaded(void) {
    u32 bits[0x400 / 32];

    BitClear(bits, 0x400);
    fn_8001C6F4(sRoomsLoaded, bits, 0x400);
    TurfReleaseFinished();
    fn_8003CF98();
    TextureFlushReleases();
    StreamSlotsRelease();
    fn_80093180();
    BitsetClear(sRoomsLoaded, 0x400);
    lbl_804D425C = 0;
}

// RoomsUpdate: per-frame room work: debug pad keys, the current room, the "Loaded Rooms" page and the
// release of what the rooms that are no longer loaded held.
extern "C" int fn_80020414(void) {
    if (fn_800059D0(0) == 1) {
        if (lbl_804D4218 != 0) {
            lbl_804D4218 = 0;
        } else {
            lbl_804D4218 = 1;
        }
    }
    if (fn_800059D0(0) == 1) {
        fn_800094D8(1, -1);
    }
    if (fn_800059D0(0) == 1) {
        fn_800094D8(0, -1);
    }
    if (fn_800059D0(0) == 1) {
        fn_800094D8(4, -1);
    }
    if (fn_800059D0(0) == 1) {
        ModelPhysicsReset(0, -1);
    }
    RoomsSelectCurrent();
    if (lbl_804D4258 != 0) {
        lbl_804D425C = 0;
    } else {
        if (lbl_804D421C != 0) {
            if (lbl_804D4224 != 0) {
                goto done;
            }
            RoomsPrintLoaded();
        }
        if (lbl_804D425C != 0) {
            RoomsReleaseUnloaded();
        }
        fn_8001C4B4();
        fn_8001BC84();
    }
done:
    return 1;
}

extern "C" void* MemAlloc(int size, const char* file, int line);
extern "C" void memset(void*, int, u32);
extern int lbl_804D41FC;
int FileAddHandler(int tag, int (*handler)(void*, int, void*), void* arg);
extern "C" void fn_80026660(int tag, int (*handler)(void*, int, void*), void* arg);
extern "C" int fn_80021284(void* data, int size, void* arg);
extern "C" int fn_80020890(void* data, int size, void* arg);

// RoomsInit: allocates the room database's tables and registers its file chunk handlers. The four bitsets
// are this file's .bss statics: all four BitsetClear calls address them from the section base in r31.
extern "C" int fn_80020694(void) {
    void* p;

    p = MemAlloc(0x800, "DbRoom.c", 3033);
    lbl_804D41F0 = (NearActor*)p;
    if (p != 0) {
        memset(p, 0, 0x800);
    }
    p = MemAlloc(0x1000, "DbRoom.c", 3038);
    lbl_804D4204 = (RoomView*)p;
    if (p != 0) {
        memset(p, 0, 0x1000);
    }
    p = MemAlloc(0x1200, "DbRoom.c", 3043);
    lbl_804D4208 = (RoomPortalView*)p;
    if (p != 0) {
        memset(p, 0, 0x1200);
    }
    p = MemAlloc(0x2C00, "DbRoom.c", 3048);
    lbl_804D4264 = p;
    if (p != 0) {
        memset(p, 0, 0x2C00);
    }
    p = MemAlloc(0x1A00, "DbRoom.c", 3053);
    lbl_804D420C = p;
    if (p != 0) {
        memset(p, 0, 0x1A00);
    }
    p = MemAlloc(0x1A00, "DbRoom.c", 3058);
    lbl_804D4210 = p;
    if (p != 0) {
        memset(p, 0, 0x1A00);
    }
    lbl_804D41F8 = 0;
    lbl_804D41F4 = 0;
    lbl_804D41FC = 0;
    lbl_804D41E8 = 0;
    lbl_804D41D0 = 0;
    lbl_804D41EC = (ObjNode*)MemAlloc(0xB000, "DbRoom.c", 3073);
    if (lbl_804D41EC != 0) {
        FileAddHandler(0x23, fn_80021284, 0);
        fn_80026660(0x24, fn_80020890, 0);
        lbl_804D4258 = 0;
        lbl_804D4260 = 0;
        BitsetClear(sRoomsLoaded, 0x400);
        BitsetClear(sRoomsForceLoad, 0x400);
        BitsetClear(sRoomsForceUnload, 0x400);
        BitsetClear(sRoomsResident, 0x400);
    }
    lbl_804D4218 = 0;
    return 1;
}

extern "C" {
void FileFlushBuffer(void* p, int size);   // byte-swaps a block of words
void fn_800070C0(void* p);                 // byte-swaps a word
void fn_80007118(void* p);                 // byte-swaps a halfword
}

// Header of the room file chunk (0x20 bytes).
typedef struct RoomFile {
    s16 version;      // 0x00: 0x11
    s16 blockCount;   // 0x02
    u8 pad04[0x08 - 0x04];
    int roomCount;    // 0x08
    u8 pad0c[0x10 - 0x0c];
    int volumeCount;  // 0x10
    u8 pad14[0x18 - 0x14];
    int count18;      // 0x18: number of the 0x10-byte entries at the end of the file
    u8 pad1c[0x20 - 0x1c];
} RoomFile;

extern RoomFile* lbl_804D41C4;
extern int lbl_804D41E0;       // number of entries at lbl_804D41E4
extern void* lbl_804D41E4;

// The argument of the room script messages (the file handler's payload).
typedef struct RoomCommand {
    int pad0;       // 0x00
    u32 name;       // 0x04: name hash of the room (7202: the volume's result id)
    union {
        int value;  // 0x08
        float fog;
        struct {
            u8 r, g, b;
        } color;
    } arg1;
    union {
        int value;  // 0x0C
        float fog;
        struct {
            u8 r, g, b;
        } color;
    } arg2;
} RoomCommand;

void TurfFlagOff(int index);
void TurfFlagOn(int index);
void TurfFlagColor(int index, u8 r, u8 g, u8 b);
int RoomMsgState(Msg* m);

// RoomsScriptMessage: the handler of the room messages of the scripts: volume openings, portal flags, the turf flag
// of a room, its load mode, its fog colour and distances, and its state.
extern "C" int fn_80020890(void* data, int msg, void* arg) {
    RoomCommand* cmd = (RoomCommand*)arg;
    int i;

    switch (msg) {
    case 0x7202:
        return fn_8001BA30(cmd->name, cmd->arg1.value);
    case 7:
        for (i = 0; i < lbl_804D41D0; i++) {
            Room* room = &lbl_804D41D4[i];
            if (RoomNameHash(room->name) == cmd->arg1.value) {
                int j;

                for (j = 0; j < lbl_804D41D4[i].portalCount; j++) {
                    Portal* portal = &lbl_804D41D4[i].portals[j];
                    if (RoomNameHash(portal->name) == cmd->name) {
                        if (cmd->arg2.value == 0) {
                            portal->other |= 6;
                        } else {
                            portal->other &= ~6;
                        }
                    }
                }
                break;
            }
        }
        return 1;
    case 8:
        for (i = 0; i < lbl_804D41D0; i++) {
            Room* room = &lbl_804D41D4[i];
            if (RoomNameHash(room->name) == cmd->name) {
                switch (cmd->arg1.value) {
                case 0:
                    TurfFlagOff(i);
                    break;
                case 1:
                    TurfFlagOn(i);
                    break;
                case 2:
                    TurfFlagColor(i, cmd->arg2.color.r, cmd->arg2.color.g, cmd->arg2.color.b);
                    break;
                }
                return 1;
            }
        }
        return 0;
    case 0x7200:
        for (i = 0; i < lbl_804D41D0; i++) {
            Room* room = &lbl_804D41D4[i];
            if (RoomNameHash(room->name) == cmd->name) {
                switch (cmd->arg1.value) {
                case -1:
                    BitClear(sRoomsForceLoad, i);
                    BitClear(sRoomsForceUnload, i);
                    break;
                case 1:
                    BitClear(sRoomsForceUnload, i);
                    BitSetAt(sRoomsForceLoad, i);
                    break;
                case 0:
                    BitClear(sRoomsForceLoad, i);
                    BitSetAt(sRoomsForceUnload, i);
                    break;
                }
                return 1;
            }
        }
        return 0;
    case 0x180F:
        for (i = 0; i < lbl_804D41D0; i++) {
            Room* room = &lbl_804D41D4[i];
            if (RoomNameHash(room->name) == cmd->name) {
                lbl_804D41D4[i].r = cmd->arg1.color.r;
                lbl_804D41D4[i].g = cmd->arg1.color.g;
                lbl_804D41D4[i].b = cmd->arg1.color.b;
                lbl_804D41D4[i].link |= 2;
                return 1;
            }
        }
        return 0;
    case 0x1810:
        for (i = 0; i < lbl_804D41D0; i++) {
            Room* room = &lbl_804D41D4[i];
            if (RoomNameHash(room->name) == cmd->name) {
                lbl_804D41D4[i].fogNear = 8.0f * cmd->arg1.fog;
                lbl_804D41D4[i].fogFar = 8.0f * cmd->arg2.fog;
                lbl_804D41D4[i].link |= 2;
                return 1;
            }
        }
        return 0;
    case 0x41D:
        return RoomMsgState((Msg*)arg);
    case 0x7201:
        break;
    }
    return 0;
}

extern int lbl_804D41B0;
extern int lbl_804D41B4;
extern int lbl_804D41B8;
extern int lbl_804D41BC;
extern int lbl_804D41C0;
extern Room** lbl_804D4220;
extern "C" void fn_801D4C58(IBox* box);
extern "C" void fn_801D4C5C(IBox* box, short room);

// RoomsSetup: after the room file is loaded: the room pointer table, each room's links, actor lists and name hash,
// the level geometry of the portals (flag 0x10) and the volumes, and each room's G number.
extern "C" void fn_80020F58(void) {
    int i;
    int j;
    int links;

    lbl_804D41B8 = 0;
    lbl_804D41BC = 0;
    lbl_804D41C0 = 0;
    lbl_804D41B0 = 0;
    lbl_804D41B4 = 0;
    for (i = 0; i < lbl_804D41D0; i++) {
        sRoomPtrs[i] = &lbl_804D41D4[i];
    }
    lbl_804D4230 = lbl_804D41D4;
    lbl_804D4220 = &sRoomPtrs[1];
    links = 0;
    for (i = 0; i < lbl_804D41D0; i++) {
        lbl_804D41D4[i].links = &((RoomLink*)lbl_804D41E4)[links];
        lbl_804D41D4[i].head[0] = -1;
        lbl_804D41D4[i].head[1] = -1;
        lbl_804D41D4[i].head[2] = -1;
        lbl_804D41D4[i].unk64 = RoomNameHash(lbl_804D41D4[i].name);
        links += lbl_804D41D4[i].linkCount;
    }
    for (i = 0; i < lbl_804D41D0; i++) {
        for (j = 0; j != lbl_804D41D4[i].portalCount; j++) {
            Portal* portal = &lbl_804D41D4[i].portals[j];

            if (!(portal->other & 2) && (portal->other & 0x10)) {
                fn_801D4C5C(&portal->box, portal->id);
            }
        }
    }
    for (i = 1; i < lbl_804D41D8; i++) {
        fn_801D4C58(&lbl_804D41DC[i].box);
    }
    memset(sRoomGNumbers, 0, sizeof(sRoomGNumbers));
    for (i = 0; i < lbl_804D41C8; i++) {
        for (j = 0; j < lbl_804D41CC[i].size; j++) {
            sRoomGNumbers[lbl_804D41CC[i].data[j]] = i;
        }
    }
}

// Whether a table of `need` bytes is there. Same helper as in ModInfo.cpp. Inline: the test repeats before every table
// and retail truncates its result to a byte (clrlwi) before choosing the address or 0.
static inline bool Fits(int avail, int need) {
    return avail > 0 && need > 0;
}

// ObjNodesReset: puts every node on the free list. Inline: retail copies the zeroed loop counter into the offset
// register (`li r3,0; mr r4,r3`), as for the locals of an inlined helper.
static inline void ObjNodesReset(void) {
    int i;

    memset(lbl_804D41EC, 0, 0xB000);
    lbl_804D41E8 = 0;
    for (i = 0; i < 0x1600; i++) {
        lbl_804D41EC[i].actor = 0;
        lbl_804D41EC[i].owner = -1;
        lbl_804D41EC[i].next = i + 1;
    }
    lbl_804D41EC[0x15FF].next = -1;
}

// Room file chunk handler: rebuilds the free list of actor nodes, then byte-swaps the file and points its tables
// into it.
extern "C" int fn_80021284(void* data, int size, void* arg) {
    char* p = (char*)data;
    RoomFile* file;
    int left;
    int bytes;
    int total;
    int i;
    int j;

    ObjNodesReset();

    file = (RoomFile*)(size > 0 ? p : 0);
    lbl_804D41C4 = file;
    p += sizeof(RoomFile);
    left = size - sizeof(RoomFile);
    if (file == 0) {
        return 0;
    }
    fn_80007118(&file->version);
    fn_80007118(&file->blockCount);
    fn_800070C0(&file->roomCount);
    fn_800070C0(&file->volumeCount);
    fn_800070C0(&file->count18);
    if (file->version < 0x11) {
        return 0;
    }
    if (file->version > 0x11) {
        return 0;
    }
    lbl_804D41C8 = file->blockCount;
    lbl_804D41D0 = file->roomCount;
    lbl_804D41D8 = file->volumeCount;
    lbl_804D41E0 = file->count18;

    bytes = (file->blockCount * sizeof(RoomBlock) + 15) & ~15;
    lbl_804D41CC = (RoomBlock*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    FileFlushBuffer(lbl_804D41CC, bytes);
    total = 0;
    for (i = 0; i < file->blockCount; i++) {
        RoomBlock* block = &lbl_804D41CC[i];
        int blockSize = block->size;

        block->data = (u8*)(Fits(left, blockSize) ? p : 0);
        p += blockSize;
        left -= blockSize;
        total += blockSize;
    }
    bytes = ((total + 15) & ~15) - total;
    p += bytes;
    left -= bytes;

    bytes = file->roomCount * sizeof(Room);
    lbl_804D41D4 = (Room*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    for (i = 0; i < lbl_804D41D0; i++) {
        Room* room = &lbl_804D41D4[i];
        FileFlushBuffer(&room->box, sizeof(IBox));
        fn_800070C0(&room->linkCount);
        fn_800070C0(&room->links);
        fn_800070C0(&room->portalCount);
        fn_800070C0(&room->portals);
        fn_800070C0(&room->fogNear);
        fn_800070C0(&room->fogFar);
        fn_800070C0(&room->link);
        room->state = 0x1000;
    }
    for (i = 0; i < lbl_804D41D0; i++) {
        Room* room = &lbl_804D41D4[i];
        bytes = room->portalCount * sizeof(Portal);
        room->portals = (Portal*)(Fits(left, bytes) ? p : 0);
        p += bytes;
        left -= bytes;
        for (j = 0; j != room->portalCount; j++) {
            Portal* portal = &room->portals[j];
            fn_80007118(&portal->id);
            fn_80007118(&portal->other);
            fn_800070C0(&portal->volCount);
            bytes = portal->volCount * sizeof(int);
            portal->vols = (int*)(Fits(left, bytes) ? p : 0);
            p += bytes;
            left -= bytes;
            FileFlushBuffer(portal->vols, bytes);
            FileFlushBuffer(portal->pad28, 0x30);
            FileFlushBuffer(&portal->box, sizeof(IBox));
        }
    }

    bytes = file->volumeCount * sizeof(Volume);
    lbl_804D41DC = (Volume*)(Fits(left, bytes) ? p : 0);
    p += bytes;
    left -= bytes;
    for (i = 0; i < lbl_804D41D8; i++) {
        Volume* v = &lbl_804D41DC[i];
        fn_80007118(&v->always);
        fn_80007118(&v->frame);
        FileFlushBuffer(&v->box, sizeof(IBox));
        fn_800070C0(&v->pointCount);
        fn_800070C0(&v->points);
        fn_800070C0(&v->value40);
        fn_800070C0(&v->result);
    }
    for (i = 0; i < lbl_804D41D8; i++) {
        Volume* v = &lbl_804D41DC[i];
        bytes = v->pointCount * sizeof(Vec3);
        v->points = (Vec3*)(Fits(left, bytes) ? p : 0);
        p += bytes;
        left -= bytes;
        FileFlushBuffer(v->points, bytes);
        v->result = RoomNameHash(v->name);
        v->value40 = 1;
    }

    bytes = file->count18 * 0x10;
    lbl_804D41E4 = Fits(left, bytes) ? p : 0;
    FileFlushBuffer(lbl_804D41E4, bytes);
    return 1;
}

// The first word of an actor handle's top byte is its kind.
typedef struct ActorHead {
    u8 pad0[0x38];
    u32 handle;       // 0x38: kind in the top byte
} ActorHead;

#define ACTOR_KIND(a) ((int)(((ActorHead*)(a))->handle >> 24))

int PlayerInHost(Actor* a);

// Fills a hit report from a hit; a kind-0x13 actor does not hit a kind-2 target unless the player is in it.
extern "C" int fn_8002198C(HitInfo* hit, HitReport* rep) {
    if (rep->target != 0 && ACTOR_KIND(rep->target) == 2 && PlayerInHost(rep->target) == 0 && hit->actor != 0 &&
        ACTOR_KIND(hit->actor) == 0x13) {
        return 0;
    }
    rep->actor = hit->actor;
    rep->data[0] = hit->data[0];
    rep->data[1] = hit->data[1];
    rep->data[2] = hit->data[2];
    rep->data[3] = hit->data[3];
    rep->data[4] = hit->data[4];
    rep->data[5] = hit->data[5];
    rep->kind = hit->kind;
    rep->part = hit->part;
    return 1;
}

extern int lbl_804D4248;       // debug: draw the model boxes
extern int lbl_804D424C;       // debug: draw the boxes at Actor +0x40
extern int lbl_804D4250;       // debug: actor labels: 1 name, 2 id, 4 type, 8 state text
extern int lbl_804D4254;       // debug: labels for this actor type only (0: all)
extern int lbl_804D2650;       // debug: labels for this actor index only (negative: all)
extern int lbl_804D2644;       // debug: labels up to this distance
extern int lbl_804D2648;       // debug: label height above the actor
extern int lbl_804D264C;       // debug: label text size
void DebugDrawBoneBox(Vec3*, void*, int, int, int);
int* ViewOctahedronBounds(int* model, const void* actor);
const char* OLTFindValue(unsigned long table, int id);
void WorldToScreen(Vec3* out, Vec3* in);
void TextBegin(void);
void TextSetSize(int size);
void TextSetColor(int r, int g, int b, int a);
void DebugTextPos(int x, int y, int mode);
void DebugText(const char* fmt, ...);
void ScreenEffectSlotReserveAndCopy(ScreenEffectSlot* slot, int text, int size);
extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_8028BF80(Buffer* self, const char* format, ...);        // prints into the string
int fn_8028C188(Buffer* self, char* text, int length);         // appends
void fn_8028C258(Buffer* self, const char* text);              // appends a text
void fn_8028C338(Buffer* self, const char* text);              // sets the text
}

// Appends a string. Inline: takes the temporaries of the label's sums by reference (they die after the append).
static inline void StringAppend(String* s, const String& t) { fn_8028C188(s, t.mData, t.mLength); }

// ActorGetStateText: asks an actor for its state text; 0 if it has none.
// Inline: the query's reply is destroyed on both paths, each leaving 0 or 1 in a register the caller tests.
static inline int ActorGetStateText(u32 id, String* out) {
    QueryMsg m;

    m.hash = 0xAD8576FA;
    m.unk8 = 3;
    fn_8028C338(&m.result.name, "");
    SendMsg(id, 0x41E, &m);
    if (!m.result.name.Equals("")) {
        ScreenEffectSlotReserveAndCopy(out, (int)m.result.name.mData, m.result.name.mLength);
        return 1;
    }
    return 0;
}

// What an actor is asked (message 2) when a box touches it.
typedef struct BoxHitMsg {
    Actor* actor;  // 0x00
    IBox* box;     // 0x04
    Actor* at;     // 0x08
    Actor* self;   // 0x0C
} BoxHitMsg;

// RoomBoxHitActors: does the query's box hit an actor of the room that takes the hit (flag 8).
extern "C" void fn_80021A58(Room* room, BoxHitQuery* q, int* result) {
    IVec3 center;
    IVec3 half;
    int i;

    IBoxCenterHalf(&q->bounds, &center, &half);
    for (i = room->head[0]; i != -1; i = lbl_804D41EC[i].next) {
        Actor* actor = lbl_804D41EC[i].actor;

        if (actor == q->self || !(actor->flags & 8)) {
            continue;
        }
        if (!ActorNearBox(actor, &center, &half)) {
            continue;
        }

        Mtx34 m;
        Mtx34 atM;
        Box b;
        Box atB;

        ActorGetMatrix(&m, actor);
        ActorGetMatrix(&atM, q->at);
        fn_8016D864(&b, actor->ptr40);
        fn_8016D864(&atB, q->box);
        if (ModelBoneHitBox(&b, &m, &atB, &atM)) {
            if (actor->msgFn != 0) {
                BoxHitMsg msg;

                msg.actor = actor;
                msg.box = q->box;
                msg.at = q->at;
                msg.self = q->self;
                if (actor->msgFn(2, &msg)) {
                    if (q->filter != 0) {
                        if (q->filter(actor, q->arg)) {
                            *result = 1;
                            return;
                        }
                    } else {
                        *result = 1;
                        return;
                    }
                }
            } else {
                *result = 1;
                return;
            }
        }
    }
}

// Draws the actors of a room's first list that are inside the view, each at most once a frame, and their debug boxes
// and labels.
extern "C" void fn_80021D64(Room* room, void* probe) {
    int n = room->head[0];
    int mirrored = lbl_804D4084;

    for (; n != -1; n = lbl_804D41EC[n].next) {
        Actor* actor = lbl_804D41EC[n].actor;

        if (actor->objIndex2 == lbl_804D41F8) {
            continue;
        }
        if (!(actor->flags & 4)) {
            continue;
        }
        if ((actor->flags & 0x100) && mirrored == 0) {
            continue;
        }
        if ((actor->flags & 0x200) && mirrored != 0) {
            continue;
        }

        ActorDrawMsg draw;
        Box bounds;

        draw.actor = actor;
        IBox* modelBox = (IBox*)ViewOctahedronBounds((int*)actor->model, actor);
        fn_8016D864(&bounds, modelBox);
        draw.clip = HuntBotHit(probe, &bounds.min.x);
        if (draw.clip != -1) {
            if (draw.clip == 0) {
                draw.clip = HuntBotHit(&sViewFrustumWide, &bounds.min.x);
            }

            ActorMarkLights(actor, 8);
            fn_80026B50(&draw.lights, 8, 0);
            if (actor->msgFn != 0) {
                actor->msgFn(0, &draw);
                actor->msgFn(9, &draw);
            }
            if (lbl_804D4248 != 0 && actor->model != 0) {
                Mtx34 m;
                Box b;

                fn_8016D864(&b, actor->model);
                ActorGetMatrix(&m, actor);
                DebugDrawBoneBox(&b.min, &m, 0x80, 0xFF, 0x80);
            }
            if (lbl_804D424C != 0 && actor->ptr40 != 0) {
                Mtx34 m;
                Box b;

                fn_8016D864(&b, actor->ptr40);
                ActorGetMatrix(&m, actor);
                DebugDrawBoneBox(&b.min, &m, 0xFF, 0x80, 0x80);
            }
            if (lbl_804D4250 != 0 && (lbl_804D4254 == 0 || lbl_804D4254 == (int)(actor->id >> 24)) &&
                (lbl_804D2650 < 0 || lbl_804D2650 == (int)(actor->id & 0xFFFFFF))) {
                float x = actor->pos.x;
                float y = actor->pos.y;
                float z = actor->pos.z;
                Mtx34* cam = fn_800C64AC();
                Vec3 d;

                d.x = x - cam->pos.x;
                d.y = y - cam->pos.y;
                d.z = z - cam->pos.z;
                if (fn_800E1020(&d) < lbl_804D2644) {
                    String label("");
                    String text;

                    if (lbl_804D4250 & 1) {
                        const char* name = OLTFindValue(0xFFFFFFFF, actor->id);
                        if (name != 0) {
                            StringAppend(&label, String(name) + String("\n"));
                        } else {
                            fn_8028C258(&label, "???\n");
                        }
                    }
                    if (lbl_804D4250 & 2) {
                        fn_8028BF80(&text, "%08x (%d)\n", actor->id, actor->id & 0xFFFFFF);
                        StringAppend(&label, text);
                    }
                    if (lbl_804D4250 & 4) {
                        int type = actor->id >> 24;
                        if (type >= 0 && type < 27) {
                            StringAppend(&label, String(gDbObjectTypeNames[type]) + String("\n"));
                        }
                    }
                    if (lbl_804D4250 & 8) {
                        if (ActorGetStateText(actor->id, &text)) {
                            StringAppend(&label, text + String("\n"));
                        }
                    }
                    if (!label.Equals("")) {
                        Vec3 at;

                        TextBegin();
                        TextSetSize(lbl_804D264C);
                        TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                        at.x = actor->pos.x;
                        at.y = actor->pos.y;
                        at.z = actor->pos.z;
                        at.z += lbl_804D2648;
                        WorldToScreen(&at, &at);
                        DebugTextPos((int)at.x, (int)at.y, 2);
                        DebugText(label.mData);
                    }
                }
            }
        }
        actor->objIndex2 = lbl_804D41F8;
    }
}

// Functions not drafted yet (symbol names are still the placeholders):
// TODO (not drafted yet, 0x1DC bytes at 0x8001C6F4): fn_8001C6F4
// TODO (not drafted yet, 0x1DC bytes at 0x8001C8D0): fn_8001C8D0
// TODO (not drafted yet, 0x218 bytes at 0x8001CE28): fn_8001CE28
// TODO (not drafted yet, 0x218 bytes at 0x8001D040): fn_8001D040
// 0x80022554: QueryMsg's implicit destructor (game/msg.h; String reply at +0x0C, the double null test of the
// wrapped String), an out-of-line copy FearActor calls. It is not emitted here until its DbRoom user is drafted.
// 0x800225C8: String concatenation: a copy of a, then b's text (declared in game/string.h).
String operator+(const String& a, const String& b)
{
    String sum(a);
    fn_8028C188(&sum, b.mData, b.mLength);
    return sum;
}
// 0x80022638: String's destructor (inline ~String, emitted with __vt__6String; see String::GetSpan below).

// RoomsHitAdd: adds a line hit to the cast's hits, nearest first.
extern "C" void fn_800228F4(Actor* actor, int query, IBox* line, IVec3* pos, IVec3* normal, int flags, int room) {
    if (lbl_804D4268 < 0x80) {
        int count = lbl_804D4268;
        float dx = lbl_80393D70.x - (float)pos->x;
        float dy = lbl_80393D70.y - (float)pos->y;
        float dz = lbl_80393D70.z - (float)pos->z;
        float dist = dx * dx + dy * dy + dz * dz;
        int i;
        int j;
        HitInfo* info;

        for (i = 0; i < count; i++) {
            if (((CastHit*)lbl_804D4264)[i].dist > dist) {
                break;
            }
        }
        for (j = count; j > i; j--) {
            ((CastHit*)lbl_804D4264)[j] = ((CastHit*)lbl_804D4264)[j - 1];
        }
        ((CastHit*)lbl_804D4264)[i].unk00 = 0;
        ((CastHit*)lbl_804D4264)[i].dist = dist;
        info = (HitInfo*)&((CastHit*)lbl_804D4264)[i].info;
        HitInfoFill(info, actor, line, query, pos, normal, flags);
        info->part = room;
        lbl_804D4268++;
    }
}

// RoomsHitFilter: passes the collected hits to the filter, nearest first (actors are asked first, message 1; up to
// three hits are sorted at a time). Without a filter, returns whether an actor or portal took the hit.
extern "C" int fn_80022698(Actor* self, int (*filter)(void*, int), int arg) {
    int result = 0;
    int i = 0;
    int n = 0;

    if (filter != 0) {
        CastHit* list[3];

        for (;;) {
            while (i < lbl_804D4268 && n < 3) {
                CastHit* h = &((CastHit*)lbl_804D4264)[i++];
                Actor* actor = (Actor*)h->info.actor;

                if (actor != 0 && actor->msgFn != 0) {
                    HitInfo* info = (HitInfo*)&h->info;

                    info->self = self;
                    if (actor->msgFn(1, info)) {
                        float dx = lbl_80393D70.x - (float)info->data[0];
                        float dy = lbl_80393D70.y - (float)info->data[1];
                        float dz = lbl_80393D70.z - (float)info->data[2];

                        list[n++] = h;
                        h->dist = dx * dx + dy * dy + dz * dz;
                    }
                } else {
                    list[n++] = h;
                }
            }
            if (n <= 0) {
                break;
            }
            int k;
            for (k = 1; k < n; k++) {
                if (list[k]->dist > list[k - 1]->dist) {
                    CastHit* t = list[k];
                    list[k] = list[k - 1];
                    list[k - 1] = t;
                }
            }
            result |= filter(&list[n - 1]->info, arg);
            if (result & 1) {
                return 1;
            }
            n--;
        }
        return (result >> 1) & 1;
    }
    for (i = 0; i < lbl_804D4268; i++) {
        HitInfo* info = (HitInfo*)&((CastHit*)lbl_804D4264)[i].info;
        Actor* actor = info->actor;

        if (actor == 0 || actor->msgFn == 0) {
            break;
        }
        info->self = self;
        if (actor->msgFn(1, info)) {
            break;
        }
    }
    return i != lbl_804D4268;
}

// ---------------------------------------------------------------------------
// Actors in rooms (0x80022B10-0x8002388C).

// auto_inline off from here on (evidence carried over from u_80022B10, whose file started here): without it
// ActorSetOwnerLayer is inlined into ActorFn800231A8 and ActorUnlinkOwnerObjects into ActorAttachOwnerObjects.
#pragma auto_inline off

// Message block sent to an actor when its visibility changes.
struct ActorVisMsg {
    Actor* actor;
    s32 arg;
    s32 arg2;
    s32 arg3;
};

extern "C" {
void fn_8009F6E4(s32* out, Actor*);
}

u32 ActorVisibleFlag(Actor* a) {
    return a->flags & 0x80;
}

int ActorRefreshHostState(Actor* a, int host) {
    s32 type = a->id >> 24;
    if (type == 1 || type == 2 || type == 0x13 || type == 0x14 ||
        type == 6 || type == 9 || type == 0xa || type == 0xc || type == 8) {
        int found = 0;
        for (s32 i = a->objIndex; i != -1; i = lbl_804D41EC[i].next) {
            s32 o = lbl_804D41EC[i].owner;
            if (sRoomsLoaded[o / 32] & (1 << (o & 31))) {
                found = 1;
                break;
            }
        }
        if (host == -1) {
            a->flags |= 0x20;
            if (found) {
                if (a->msgFn) {
                    ActorVisMsg m;
                    m.actor = a;
                    m.arg = 1;
                    if (!(a->flags & 0x40)) {
                        a->msgFn(6, &m);
                        ActorPlayAnim(a->id, 0xd29ded53, 0x24000000);
                    }
                    a->flags |= 0x40;
                }
            } else {
                if (a->msgFn) {
                    ActorVisMsg m;
                    m.actor = a;
                    m.arg = 0;
                    if (a->flags & 0x40) {
                        a->msgFn(6, &m);
                        ActorPlayAnim(a->id, 0xb22a9c2c, 0x24000000);
                    }
                    a->flags &= ~0x40;
                }
            }
        } else {
            a->flags &= ~0x20;
            if (host == 1) {
                if (a->msgFn) {
                    ActorVisMsg m;
                    m.actor = a;
                    m.arg = 1;
                    if (!(a->flags & 0x40)) {
                        a->msgFn(6, &m);
                        ActorPlayAnim(a->id, 0xd29ded53, 0x24000000);
                    }
                    a->flags |= 0x40;
                }
            } else {
                if (a->msgFn) {
                    ActorVisMsg m;
                    m.actor = a;
                    m.arg = 0;
                    if (a->flags & 0x40) {
                        a->msgFn(6, &m);
                        ActorPlayAnim(a->id, 0xb22a9c2c, 0x24000000);
                    }
                    a->flags &= ~0x40;
                }
            }
        }
    }
    return 1;
}

int ActorIsActive(Actor* a) {
    return (a->flags & 0x1c) != 0;
}

int ActorFn80022D98(Actor* a, int arg) {
    a->flags &= ~0x101c;
    if (arg != 0) {
        s32 type = a->id >> 24;
        u32 bits = 0;
        if (a->ptr40 != 0) {
            if (type == 1 || type == 2 || type == 0x13 || type == 9 || type == 0xa)
                bits |= 8;
        }
        if (type == 1 || type == 2 || type == 0x13 || type == 0x14 ||
            type == 6 || type == 9 || type == 0x4a ||
            type == 0x57 || type == 0x58 || type == 0x5a || type == 0x5b)
            bits |= 4;
        if (a->ptr40 != 0) {
            if (type == 1 || type == 2 || type == 0x13 || type == 0xa || type == 9)
                bits |= 0x10;
        }
        if (type == 0x13)
            bits |= 0x1000;
        a->flags |= bits;
    }
    return 1;
}

void BitsetClear(void* bits, int nbits);

inline void FillOwnerBits(u32* bits, Actor* a) {
    if ((s32)(a->id >> 24) == 0xc)
        return;
    for (s32 i = a->objIndex; i != -1; i = lbl_804D41EC[i].next) {
        s32 o = lbl_804D41EC[i].owner;
        bits[o / 32] |= 1 << (o & 31);
    }
}

void ActorDetachOwnerObjects(Actor* a);
int ActorAttachOwnerObjects(Actor* a);

int ActorRelinkOwners(Actor* a) {
    if (a->model == 0)
        return 0;
    u32 before[32];
    u32 after[32];
    BitsetClear(before, 0x400);
    FillOwnerBits(before, a);
    ActorDetachOwnerObjects(a);
    ActorAttachOwnerObjects(a);
    BitsetClear(after, 0x400);
    FillOwnerBits(after, a);
    fn_8001CAAC(before, after, 0x400, a);
    return 1;
}

int ActorFn80022FD8(Actor* a) {
    return a->objIndex != -1;
}

void ActorUnlinkOwnerObjects(Actor* a) {
    u32 bits[32];
    u32 empty[32];
    BitsetClear(bits, 0x400);
    FillOwnerBits(bits, a);
    ActorDetachOwnerObjects(a);
    BitsetClear(empty, 0x400);
    fn_8001CAAC(bits, empty, 0x400, a);
    a->flags &= ~0x80;
}

inline s32 OwnerGetHead(int owner, s8 layer) {
    if (layer >= 0 && layer < 3)
        return lbl_804D41D4[owner].head[layer];
    return lbl_804D41D4[owner].head[0];
}

inline void OwnerSetHead(int owner, s8 layer, s32 v) {
    if (layer >= 0 && layer < 3)
        lbl_804D41D4[owner].head[layer] = v;
    else
        lbl_804D41D4[owner].head[0] = v;
}

int ActorSetOwnerLayer(Actor* a, int layer) {
    if (layer >= 0 && layer < 3) {
        a->layer = (s8)layer;
        if (ActorAttachOwnerObjects(a)) {
            u32 empty[32];
            u32 bits[32];
            BitsetClear(empty, 0x400);
            BitsetClear(bits, 0x400);
            FillOwnerBits(bits, a);
            fn_8001CAAC(empty, bits, 0x400, a);
            return 1;
        }
    }
    return 0;
}

int ActorSetOwnerLayer(Actor* a, int layer);

int ActorFn800231A8(Actor* a) {
    if ((s32)(a->id >> 24) == 0xc)
        return ActorSetOwnerLayer(a,1);
    return ActorSetOwnerLayer(a,0);
}

void ActorDetachOwnerObjects(Actor* a) {
    s32 i = a->objIndex;
    if (i >= 0 && i < 0x1600) {
        while (i != -1) {
            ObjNode* n = &lbl_804D41EC[i];
            s8 owner = (s8)n->owner;
            if (owner == -1)
                break;
            s32 next = n->next;
            if (next == i)
                break;
            s8 layer = a->layer;
            i = next;
            s32 h = OwnerGetHead(owner, layer);
            if (lbl_804D41EC[h].actor == a) {
                OwnerSetHead(owner, layer, lbl_804D41EC[h].next);
                lbl_804D41EC[h].actor = 0;
                lbl_804D41EC[h].next = lbl_804D41E8;
                lbl_804D41EC[h].owner = 0xff;
                lbl_804D41E8 = h;
            } else {
                s32 nx;
                while ((nx = lbl_804D41EC[h].next) != -1) {
                    s32 prev = h;
                    h = nx;
                    if (lbl_804D41EC[h].actor == a) {
                        lbl_804D41EC[prev].next = lbl_804D41EC[h].next;
                        lbl_804D41EC[h].actor = 0;
                        lbl_804D41EC[h].next = lbl_804D41E8;
                        lbl_804D41EC[h].owner = 0;
                        lbl_804D41E8 = h;
                        break;
                    }
                }
            }
            s32 j = a->objIndex;
            if ((s8)lbl_804D41EC[j].owner == owner) {
                a->objIndex = lbl_804D41EC[j].next;
                lbl_804D41EC[j].actor = 0;
                lbl_804D41EC[j].next = lbl_804D41E8;
                lbl_804D41EC[j].owner = 0xff;
                lbl_804D41E8 = j;
            } else {
                s32 nx;
                while ((nx = lbl_804D41EC[j].next) != -1) {
                    s32 prev = j;
                    j = nx;
                    if ((s8)lbl_804D41EC[j].owner == owner) {
                        lbl_804D41EC[prev].next = lbl_804D41EC[j].next;
                        lbl_804D41EC[j].actor = 0;
                        lbl_804D41EC[j].next = lbl_804D41E8;
                        lbl_804D41EC[j].owner = 0;
                        lbl_804D41E8 = j;
                        break;
                    }
                }
            }
        }
    }
    a->objIndex = -1;
    a->objIndex2 = -1;
}

void ActorNoOp234AC() {
}

inline void ActorModelBox(Actor* a, s32* box) {
    s32 maxz, maxy, maxx;
    s32 minz, miny, minx;
    int base;
    s32 v[3];
    s32 out[3];
    minx = 0x2000;
    miny = minx;
    minz = minx;
    maxx = -0x2000;
    maxy = maxx;
    maxz = maxx;
    base = (int)a->model;
    fn_8009F5B0(a);
    for (int i = 0; i < 8; i++) {
        v[0] = *(s32*)(base + lbl_80393C50[i * 3 + 0] * 4);
        v[1] = *(s32*)(base + lbl_80393C50[i * 3 + 1] * 4);
        v[2] = *(s32*)(base + lbl_80393C50[i * 3 + 2] * 4);
        fn_8009F50C(out, v);
        if (out[0] < minx) minx = out[0];
        if (out[1] < miny) miny = out[1];
        if (out[2] < minz) minz = out[2];
        if (out[0] > maxx) maxx = out[0];
        if (out[1] > maxy) maxy = out[1];
        if (out[2] > maxz) maxz = out[2];
    }
    box[0] = minx;
    box[1] = miny;
    box[2] = minz;
    box[3] = maxx;
    box[4] = maxy;
    box[5] = maxz;
}

int ActorAttachOwnerObjects(Actor* a) {
    if (a == 0 || a->model == 0)
        return 0;
    if (a->objIndex != -1)
        ActorUnlinkOwnerObjects(a);
    a->objIndex = -1;
    a->objIndex2 = -1;
    s32 off[3];
    s32 box[6];
    ActorModelBox(a, box);
    fn_8009F6E4(off, a);
    box[0] += off[0];
    box[1] += off[1];
    box[2] += off[2];
    box[3] += off[0];
    box[4] += off[1];
    box[5] += off[2];
    for (int i = 1; i < lbl_804D41D0; i++) {
        if (fn_80031E48((IBox*)box, &lbl_804D41D4[i].box)) {
            s32 idx = lbl_804D41E8;
            if (idx != -1) {
                ObjNode* n = &lbl_804D41EC[idx];
                lbl_804D41E8 = lbl_804D41EC[idx].next;
                n->actor = a;
                n->owner = i;
                n->next = OwnerGetHead(i, a->layer);
                OwnerSetHead(i, a->layer, idx);
            }
            idx = lbl_804D41E8;
            if (idx != -1) {
                ObjNode* n = &lbl_804D41EC[idx];
                lbl_804D41E8 = n->next;
                n->next = a->objIndex;
                n->owner = i;
                a->objIndex = idx;
            }
        }
    }
    return 1;
}

extern "C" void memset(void*, int, u32);
extern "C" void* memcpy(void*, const void*, u32);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void fn_8009F76C(void*);
extern "C" int fn_800090BC(Vec3*, Vec3*, u8, u8, u8);
void DebugDrawBoneBox(Vec3*, void*, int, int, int);
extern "C" void* fn_80037B6C(int);
extern "C" u32 fn_80037230(int, u16);

int ActorFn8002378C(Actor* a, int id, void* placement, int (*handler)(int, void*), void* boxA, void* boxB,
                    int flags) {
    memset(a, 0, 0x50);
    if (placement != 0)
        *(Mtx34*)a = *(Mtx34*)placement;
    else
        fn_8009F76C(a);
    a->msgFn = handler;
    a->id = (u32)id;
    a->ptr40 = boxB;
    a->model = boxA;
    a->objIndex = -1;
    a->objIndex2 = -1;
    a->flags = 0;
    ActorFn80022D98(a, 1);
    return ActorRefreshHostState(a, -1);
}

// String's GetSpan (room for the terminator): its definition here makes this file emit __vt__6String,
// the last object of this file's .data.
int String::GetSpan() {
    return 1;
}
