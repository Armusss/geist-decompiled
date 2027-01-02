// u_800BAA14.cpp: navigation graph / path-following helpers (0x800BAA14-0x800C5028).
// An actor follows a route through a node graph (graph handles at 0x804D2B98/0x804D2B9C, route tables at
// 0x804499D0). Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

struct Actor;

// Graph search types (u_800F14A8.cpp).
struct GraphLink {
    int active;
    int arg;    // the RouteLink of a route graph link
    int target;
    GraphLink* next;
};
struct SearchState {
    int depth;
    int node;
    float cost;
    float estimate;
    int linkIndex;
    SearchState* parent; // 0x14
    GraphLink* link;
    SearchState* prev;
    SearchState* next;
};

struct GraphQuery {
    int path[16];     // 0x00 node ids, -1 terminated
    int pathArgs[16]; // 0x40
    float result;     // 0x80
    int mode;         // 0x84
    int endNode;      // 0x88
    SearchState* open;
    SearchState* closed;
};

typedef float (*SearchCostFn)(int from, int to, int arg, void* ctx, SearchState* state);
typedef int (*SearchGoalFn)(int node, int goal, SearchState* state);

// A waypoint either holds a position or the actor that marks it.
union WpPos {
    Vec3 v;
    Actor* target;
};

// One step of the actor's route.
struct Waypoint {
    WpPos at;     // 0x00
    int kind;     // 0x0c (1 = position, 2 = actor)
    int leg;      // 0x10 route leg the point was cut from, -1 for none
    int edge;     // 0x14 edge of that leg
    int dir;      // 0x18 way round the leg's outline (-1 or 1)
    int edge0;    // 0x1c edge the detour started from
};

// Placement of an actor: a rotation in 20.12 fixed point (fn_8009F76C sets it to the identity) and a position.
struct NavPlacement {
    int rot[9]; // 0x00
    IVec3 pos;  // 0x24
};

// The record an actor was made from; only its id is used here.
struct ActorClass {
    u8 unk0[4]; // 0x00
    u32 id;     // 0x04 (0x255C25 = the graph node actors)
};

struct ActorDef {
    u8 unk0[0xc]; // 0x00
    u32 id;       // 0x0c
};

// Sent (message 0x40A) to the actor a route ends at once its waypoint is reached.
struct NavArriveMsg {
    Actor* to; // 0x00
    u32 from;  // 0x04
    u32 id;    // 0x08
    int unkC;  // 0x0c not set here
};

// An integer box (route extents, actor collision box).
struct RouteBounds {
    int min[3]; // 0x00
    int max[3]; // 0x0c
};

// Actor placement lives at 0x24; the navigation state sits in the tail of the actor record.
struct Actor {
    u8 unk0[0x24];          // 0x00
    IVec3 pos;              // 0x24
    int (*handler)(int msg, void* data); // 0x30
    u8 unk34[4];            // 0x34
    u32 handle;             // 0x38
    u8 unk3c[0x68 - 0x3c];  // 0x3c
    ActorClass* cls;        // 0x68
    u8 unk6c[0x84 - 0x6c];  // 0x6c
    Vec3 worldPos;          // 0x84
    u8 unk90[0xa8 - 0x90];  // 0x90
    RouteBounds box;        // 0xa8 collision box, relative to pos
    u8 unkc0[4];            // 0xc0
    ActorDef* def;          // 0xc4
    u8 unkc8[0x138 - 0xc8]; // 0xc8
    float unk138;           // 0x138 added to the replan timer every update
    u8 unk13c[0x240 - 0x13c]; // 0x13c
    Vec3 velocity;          // 0x240 units per second
    u8 unk24c[0x270 - 0x24c]; // 0x24c
    u8 flags[0x50];         // 0x270 condition bits
    int navMode;            // 0x2c0 (0 = route table, 1 = graph)
    int navCurRoute;        // 0x2c4
    int navLinkA;           // 0x2c8
    int navLinkB;           // 0x2cc
    int navRoute;           // 0x2d0
    float unk2d4;           // 0x2d4 time since the last plan
    float unk2d8;           // 0x2d8 time after which to plan again
    Waypoint wp[15];        // 0x2dc
    Waypoint goal;          // 0x4bc final target
    Waypoint exit;          // 0x4dc point on the edge shared with the next route (kind 0 = none yet)
    GraphQuery query;       // 0x4fc
    int navPathIndex;       // 0x590 step of query.path the actor is on
    int navGoalRoute;       // 0x594 route of the final target
    int unk598;             // 0x598
    float unk59c;          // 0x59c
    u8 unk5a0[0x900 - 0x5a0]; // 0x5a0
    float radius;           // 0x900
    u8 unk904[0x20];        // 0x904 size taken from the stack probe in NavDebugDraw
};

// Global tuning block for the navigation code (0x34 bytes).
struct NavTuning {
    int none0;       // 0x00
    u8 unk4[8];      // 0x04
    int none0c;      // 0x0c
    u8 unk10[8];     // 0x10
    int range18;     // 0x18
    int range1c;     // 0x1c
    int range20;     // 0x20
    int range24;     // 0x24
    int range28;     // 0x28
    int range2c;     // 0x2c
    u8 unk30[4];     // 0x30
};

// One closed outline of a route: edge e runs from verts[e] to verts[e + 1] (wrapping).
struct RouteLeg {
    int count;     // 0x00 edges
    float minX;    // 0x04
    float maxX;    // 0x08
    float minY;    // 0x0c
    float maxY;    // 0x10
    u8 unk14[8];   // 0x14
    Vec3* normals; // 0x1c one per edge
    int* verts;    // 0x20 indices into RouteInfo::verts
    int* unk24;    // 0x24 `count` words, like verts
    u8 unk28[8];   // 0x28
};

// Link data of the route graph: the edge through which one route leads to the next.
struct RouteLink {
    int route; // 0x00
    int unk4;  // 0x04
    int leg;   // 0x08
    int edge;  // 0x0c
};

struct RouteTri {
    int v[3]; // 0x00 indices into RouteInfo::verts
    int unkC; // 0x0c
};

struct RouteInfo {
    u8 unk0[0x38];     // 0x00
    u32 id;            // 0x38
    u8 unk3c[0x14];    // 0x3c
    RouteBounds bounds; // 0x50
    int vertCount;     // 0x68
    int triCount;      // 0x6c
    int legCount;      // 0x70
    int unk74;         // 0x74
    Vec3* verts;       // 0x78
    RouteTri* tris;    // 0x7c
    RouteLeg* legs;    // 0x80
    int unk84;         // 0x84
    u32 flags;         // 0x88
    u8 unk8c[0xc];     // 0x8c
};

// Message block passed to the route/item message handlers.
struct RouteMsg {
    RouteInfo* route; // 0x00
    int tag;          // 0x04
    int unk8;         // 0x08
    int value;        // 0x0c
};

// One item record of the level data; its arrays follow it there.
struct RouteItem {
    u8 unk0[0x50]; // 0x00
    int count;     // 0x50
    void* unk54;   // 0x54 `count` entries of 12 bytes
    void* unk58;   // 0x58 `count` entries of 12 bytes
    int unk5c;     // 0x5c
    void* unk60;   // 0x60 `count` - 1 words
    u8 unk64[0xc]; // 0x64
};

struct RouteTable {
    int version;   // 0x00 6
    int count;     // 0x04
    int linkCount; // 0x08
    int unkC;      // 0x0c
};

extern "C" void* memset(void* dst, int val, u32 n);
extern "C" void FileFlushBuffer(void* dst, int size); // byte-swaps a block of words
extern "C" void fn_8009F76C(int* rot);
void ActorGetMatrix(Mtx34* m, const Actor* actor);
int ConditionUpdateBit(void* cond, int bit, int set);
int HasCondition(void* cond, int bit);
extern "C" int fn_8001F45C(Actor* actor, RouteBounds* box, Actor* self, u32 mask, int a, int b);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);

extern NavTuning lbl_8039B728; // nav tuning block, also read by u_800B1834 as a u32 table // 0x8039B728
extern u8 lbl_804D2B90[8];      // 0x804D2B90
extern int gNavGraphB;       // 0x804D2B98
extern int gNavGraph;        // 0x804D2B9C
extern RouteTable* gRoutes;  // 0x804D4848
struct RouteBlock {
    int count;
    int* list;
};
extern RouteTable* gItems;      // 0x804D484C
extern RouteLink* lbl_804D4850; // the links between routes (gRoutes->linkCount)
extern int lbl_804D485C;        // non-zero: every route follower plans again
extern int lbl_804D4860;        // debug: the per-route values were fetched
extern int lbl_804D4864;        // debug: draw only one route
extern int lbl_804D4868;        // debug: that route
extern int lbl_804D486C;        // cleared by the item loader, like the next five
extern int lbl_804D4870;
extern int lbl_804D4874;
extern int lbl_804D4878;
extern int lbl_804D487C;
extern int lbl_804D4880;
extern int lbl_8044F400[128];

// A point of a path under construction (scratch pool, 0x2c bytes).
struct PathNode {
    Waypoint wp;    // 0x00
    int blocked;    // 0x20 bit 0: failed from the front, bit 1: failed from the back
    PathNode* prev; // 0x24
    PathNode* next; // 0x28
};

// A candidate path of the detour search, kept in a list sorted by length.
struct Path {
    PathNode* head;  // 0x00
    PathNode* front; // 0x04 node reached when working from the start
    PathNode* back;  // 0x08 node reached when working from the end
    int dir;         // 0x0c > 0: extend the front, otherwise the back
    int frontTries;  // 0x10 hits on the same edge in a row
    int backTries;   // 0x14
    int done;        // 0x18
    int count;       // 0x1c nodes
    float length;    // 0x20
    Path* next;      // 0x24
};

enum { kMaxPathNodes = 5957, kMaxPaths = 512 };

// .bss at 0x804499D0, reached from one anchor (gRouteList): the route table, the per-route member lists, the
// item table and the pools of the detour search (up to 0x8044F400).
static RouteInfo* gRouteList[128];
static RouteBlock gRouteBlocks[128];
static RouteItem* gRouteItems[64];
static u32 gPathNodeBits[kMaxPathNodes / 32 + 1]; // 0x8044A0D0
static u32 gPathBits[kMaxPaths / 32 + 1];         // 0x8044A3BC
static Path gPaths[kMaxPaths];                    // 0x8044A400

extern PathNode* gPathNodes; // node pool of the detour search (kMaxPathNodes)
extern Path* lbl_804D4858;     // shortest open path

void VFree(void* p);
void GraphDestroy(u32 graph);

u32 GraphGetNodeData(u32 graph, int node);
int GraphFindBestLink(u32 graph, SearchCostFn cost, void* ctx, int* a, int* b);
u32 GraphCreate(void);
int GraphFindNode(u32 graph, u32 data);
extern "C" void fn_800BE218(int a, int b, IVec3* pos);
int GraphAllocNodes(u32 graph, int count);
int GraphSetNode(u32 graph, int index, u32 data, int flag);
int GraphAddLink(u32 graph, int from, int to, int arg);
float GraphSearchFrom(u32 graph, int mode, int start, void* ctx, SearchCostFn cost, SearchGoalFn isGoal,
                      int goalArg, GraphQuery* query);
float GraphSearchTo(u32 graph, int mode, int start, int goal, void* ctx, SearchCostFn cost,
                    SearchCostFn estimate, GraphQuery* query);
void* VAlloc(int size);
extern "C" int SendMsg(int to, int msg, void* data);
void* ScratchAAlloc(int size);
void ScratchAReset();
int BitsetFirstClear(u32* bits, int words, int count);
void BitClear(u32* bits, int bit);
void DebugPrintf(const char* format, ...);
float Vec2DistSq(float* a, float* b);
void DebugDrawSphereWire(int r, int g, int b, float x, float y, float z, float radius);
extern "C" int fn_800BA7FC(int id);                             // 0x800BA7FC: debug channel enabled
extern "C" void fn_800090BC(Vec3* a, Vec3* b, int r, int g, int bl); // 0x800090BC: debug line
extern "C" void fn_80009170(IVec3* a, IVec3* b, u8 r, u8 g, u8 bl);    // 0x80009170: debug line
extern "C" int fn_800A3854();                                          // 0x800A3854: agent count
extern "C" Actor* fn_800A3990(int handle);                             // 0x800A3990: agent by handle
u32 OLTFindValue(u32 table, int id);
int GraphQueryInit(GraphQuery* query);
int NavUpdateRoute(void* owner);
extern "C" void fn_800BC5E4(Actor* actor, Actor* target);
extern "C" void fn_800BCE68(Actor* actor, Vec3* target);
extern "C" void fn_800BDC34(void* owner, Actor* target);
extern "C" void fn_800BDF24(void* owner, Vec3* target); // 0x800BDF24
extern "C" void fn_800BBCA8(void* owner);
extern "C" float fn_800A1394(float deg);
extern "C" float fn_800A1418(float deg);
extern "C" float fn_800E1020(Vec3* v);                          // 0x800E1020: length
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length); // 0x800E1098: set length
#define fabsf(x) __fabsf(x)
float ActorAimAngleToPos(void* self, Vec3* pos);
int MemFlagIsSet(void* flags, int bit);
void ConditionSetBit(void* flags, int bit, int value);
int NeoAgentIsCurrent(int value); // callers pass the actor pointer
struct Owner;
int OwnerId(Owner* o);
// TODO (not drafted yet, 0x384 bytes at 0x800C2B0C): distance from a position to a route's path
extern "C" int fn_800C2B0C(Vec3* pos, RouteInfo* route, float* outDist);
extern "C" void fn_80026660(int kind, void* cb, int arg);
extern "C" void fn_80026680(int kind, void* cb, int arg);
// Load the item records (registered for data kind 0x11).
extern "C" void fn_800C451C(int kind, void* buf, int size);
int NavItemMsg(int index, int msg, RouteMsg* out);
int NavRouteMsg(int index, int msg, RouteMsg* out);
// Load the route records (registered for data kind 0x12).
extern "C" void fn_800C411C(int kind, u8* data, int size);
extern "C" int fn_800B9388(u32 id, int skipUnused);
extern "C" int fn_800B949C(u32 id, u32* out, int max, int includeUnused);

float NavLinkCost(int from, int to, int arg, void* ctx, SearchState* state); // 0x800BECC8
float NavTargetLinkCost(int from, int to, int arg, void* ctx, SearchState* state);
extern "C" int fn_800BC2AC(Actor* actor, Vec3* target); // 0x800BC2AC
// Estimate callback of the route graph search
extern "C" float fn_800C3A10(int from, int to, int arg, void* ctx, SearchState* state);
// Cost callback of the route graph search
extern "C" float fn_800C3AD0(int from, int to, int arg, void* ctx, SearchState* state);
// The middle of the edge a link leads through, moved off it to both sides
extern "C" int fn_800C3F3C(Actor* actor, RouteLink* link, Vec3* nearSide, Vec3* farSide);
extern "C" int fn_800C1AD8(Actor* actor, Path* path, PathNode* node, PathNode* at, int dir);
extern "C" int fn_800C2000(Actor* actor, RouteInfo* route, PathNode* node, Vec3* from);
extern "C" int fn_800C2254(Path** out, Path* path);
extern "C" void fn_800C2514(Vec3* from, Vec3* to);
// 0x800C27D4: the next edge round the outline whose point is free, -1 for none
extern "C" int fn_800C27D4(RouteInfo* route, Actor* actor, int leg, int edge, int dir, Vec3* from, Vec3* out);
// The point that goes round an edge
extern "C" void fn_800C2E90(RouteInfo* route, int leg, int edge, int dir, Actor* actor, Vec3* out);
extern "C" int fn_800C30FC(RouteInfo* route, RouteLink* skipA, RouteLink* skipB, Vec3* from, Vec3* to, float* outT,
                           int* outLeg, int* outEdge, float radius);
extern "C" void fn_800BF66C(Actor* actor); // 0x800BF66C
extern "C" void fn_800BFD6C(Actor* actor); // 0x800BFD6C
float NavRouteCost(int from, int to, int arg, void* ctx, SearchState* state);

#define NAV_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

// NavInit (reset the navigation tuning block)
extern "C" void fn_800BAA14() {
    memset(&lbl_8039B728, 0, 0x34);
    memset(lbl_804D2B90, 0, 8);
    lbl_8039B728.none0c = -1;
    lbl_8039B728.none0 = -1;
    lbl_8039B728.range1c = 7500;
    lbl_8039B728.range20 = 3000;
    lbl_8039B728.range24 = 3000;
    lbl_8039B728.range28 = 200;
    lbl_8039B728.range18 = 100;
    lbl_8039B728.range2c = 100;
}

// NavFindLinkNodes
extern "C" int fn_800BAA90(Actor* actor, u32* nodeA, u32* nodeB) {
    int a, b;
    if (!actor || !nodeA || !nodeB) {
        return 0;
    }
    if (GraphFindBestLink(gNavGraph, NavLinkCost, actor, &a, &b)) {
        *nodeA = GraphGetNodeData(gNavGraph, a);
        *nodeB = GraphGetNodeData(gNavGraph, b);
        return 1;
    }
    return 0;
}

// NavLinkClosest: the point on the link between the actor's two nearest graph nodes that is closest to it.
extern "C" int fn_800BAB34(Actor* actor, Vec3* out) {
    Actor* node;
    int a, b;
    Vec3 from;
    Vec3 to;
    if (!actor || !out) {
        return 0;
    }
    if (GraphFindBestLink(gNavGraph, NavLinkCost, actor, &a, &b)) {
        if (SendMsg(GraphGetNodeData(gNavGraph, a), 0x400, &node) == 0) {
            return 0;
        }
        from.x = node->pos.x;
        from.y = node->pos.y;
        from.z = node->pos.z;
        if (SendMsg(GraphGetNodeData(gNavGraph, b), 0x400, &node) == 0) {
            return 0;
        }
        to.x = node->pos.x;
        to.y = node->pos.y;
        to.z = node->pos.z;
        float dy = to.y - from.y;
        float ey = actor->pos.y - from.y;
        float dx = to.x - from.x;
        float ex = actor->pos.x - from.x;
        float dz = to.z - from.z;
        float ez = actor->pos.z - from.z;
        float t = (dz * ez + dx * ex + dy * ey) / (dz * dz + dx * dx + dy * dy);
        if (t < 0.0f) {
            out->x = from.x;
            out->y = from.y;
            out->z = from.z;
        } else if (t > 1.0f) {
            out->x = to.x;
            out->y = to.y;
            out->z = to.z;
        } else {
            dx *= t;
            dy *= t;
            dz *= t;
            out->x = dx + from.x;
            out->y = dy + from.y;
            out->z = dz + from.z;
        }
        return 1;
    }
    return 0;
}

// NavSetMode: switch between route-table and graph following.
extern "C" void fn_800BBCA8(void* owner);
extern "C" void fn_800BAEE4(Actor* actor, int mode) {
    if (actor->navMode != mode) {
        actor->navMode = mode;
        fn_800BBCA8(actor);
        if (mode == 1) {
            actor->navLinkA = -1;
            actor->navLinkB = -1;
        }
    }
}

// NavRouteStatus: classify the actor's route index.
extern "C" int fn_800BAF40(Actor* actor) {
    int r = actor->navRoute;
    if (r == -1) {
        return -1;
    }
    if (r == -2) {
        return -2;
    }
    if (r >= 0) {
        return -3;
    }
    return -1;
}

// NavGetRouteNormal: copy one edge normal of a route leg, or zero on failure.
extern "C" int fn_800BAF78(Vec3* out, int route, int leg, int index) {
    if (gRoutes && route >= 0 && route < gRoutes->count) {
        Vec3* p = &gRouteList[route]->legs[leg].normals[index];
        out->x = p->x;
        out->y = p->y;
        out->z = p->z;
        return 1;
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    return 0;
}

// NavLinkSteer: turn a movement along a route edge: the move is replaced by one along the edge, as long as the move
// times the cosine between them (at least a quarter).
extern "C" int fn_800BAFF8(float t, float left, Actor* actor, Vec3* dir, int leg, int edge, Vec3* out) {
    RouteInfo* route = gRouteList[actor->navCurRoute];
    Vec3* v0 = &route->verts[route->legs[leg].verts[edge]];
    Vec3* v1 = &route->verts[route->legs[leg].verts[(edge + 1) % route->legs[leg].count]];
    Vec3 along;
    Vec3 unit;
    float length = fn_800E1020(dir);
    along.x = v1->x - v0->x;
    along.y = v1->y - v0->y;
    along.z = v1->z - v0->z;
    fn_800E1098(&unit, dir, length);
    float dot = along.x * unit.x + along.y * unit.y + along.z * unit.z;
    float edgeLength = fn_800E1020(&along);
    if (length < 1.1920929e-7f) {
        out->x = actor->worldPos.x;
        out->y = actor->worldPos.y;
        out->z = actor->worldPos.z;
        return 0;
    }
    if (edgeLength < 1.1920929e-7f) {
        out->x = actor->worldPos.x;
        out->y = actor->worldPos.y;
        out->z = actor->worldPos.z;
        return 0;
    }
    float c = dot / (edgeLength * length);
    float sign = c < 0.0f ? -1.0f : 1.0f;
    c = fabsf(c);
    float scale = NAV_CLAMP(c, 0.25f, 1.0f);
    float step = scale * sign;
    fn_800E1098(&along, &along, step * length);
    along.x += actor->worldPos.x;
    along.y += actor->worldPos.y;
    along.z += actor->worldPos.z;
    out->x = along.x;
    out->y = along.y;
    out->z = along.z;
    out->z = actor->worldPos.z;
    return 0;
}

// Asks the actor behind `target` (message 0x41E) for the handle stored under a name hash.
static inline int NavQueryName(int* out, int target, unsigned long hash) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    int ok = SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
    return ok;
}

// NavSweep: whether the segment crosses an outline of the route. The links the actor and its owner are about to go
// through are left out.
// Out of line in retail: fn_800C4A30 and others call it.
#pragma auto_inline off
extern "C" int fn_800BB218(Actor* actor, int route, Vec3* from, Vec3* to, Actor* self, float* t, int* leg, int* edge,
                           float radius) {
    RouteInfo* info;
    RouteLink* own;
    RouteLink* other = 0;
    int owner;
    if (route != -1) {
        info = gRouteList[route];
        if (actor != 0) {
            if (actor->navPathIndex != -1) {
                own = (RouteLink*)actor->query.pathArgs[actor->navPathIndex];
            } else {
                own = 0;
            }
        } else {
            own = 0;
        }
        if (NavQueryName(&owner, actor->handle, 0x1C1A4CC9) != 0 && owner != -1 && (int)((u32)owner >> 24) == 0x13) {
            MsgResult reply;
            if (SendMsg(owner, 0x400, &reply) != 0) {
                Actor* target = (Actor*)reply.p;
                if (target != 0 && target->navPathIndex != -1) {
                    other = (RouteLink*)target->query.pathArgs[target->navPathIndex];
                }
            }
        }
        if (fn_800C30FC(info, own, other, from, to, t, leg, edge, radius) != 0) {
            return 1;
        }
    }
    return 0;
}
#pragma auto_inline on

// RouteScan: inline copy of the route search used by NavUpdateRoute, fn_800BC5E4 and fn_800BCE68.
static inline int RouteScan(Vec3* pos) {
    Vec3 p;
    float dist;
    int iz;
    int iy;
    int ix;
    int i;
    int best = -999999;
    int found = -1;
    if (pos == 0) {
        return -1;
    }
    if (gRoutes == 0) {
        return -1;
    }
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    p.z += 200.0f;
    ix = (int)p.x;
    iy = (int)p.y;
    iz = (int)p.z;
    for (i = 0; i < gRoutes->count; i++) {
        RouteInfo* r = gRouteList[i];
        int outside = ix - r->bounds.min[0];
        outside |= iy - r->bounds.min[1];
        outside |= iz - r->bounds.min[2];
        outside |= r->bounds.max[0] - ix;
        outside |= r->bounds.max[1] - iy;
        if ((outside >> 31) == 0 && fn_800C2B0C(&p, r, &dist) != 0 && dist > (float)best) {
            best = (int)dist;
            found = i;
        }
    }
    return found;
}

static inline void RouteBlockRemove(int route, int id) {
    int i;
    for (i = 0; i < gRouteBlocks[route].count; i++) {
        if (id == gRouteBlocks[route].list[i]) {
            gRouteBlocks[route].list[i] = -1;
            break;
        }
    }
}

static inline int RouteBlockAdd(int route, int id) {
    int i;
    int slot = -1;
    for (i = 0; i < gRouteBlocks[route].count; i++) {
        if (id == gRouteBlocks[route].list[i]) {
            return 1;
        }
        if (gRouteBlocks[route].list[i] == -1 && slot == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        return 0;
    }
    gRouteBlocks[route].list[slot] = id;
    return 1;
}

static inline int RouteBlockUsed(int route) {
    int i;
    int used = 0;
    for (i = 0; i < gRouteBlocks[route].count; i++) {
        if (gRouteBlocks[route].list[i] != -1) {
            used++;
        }
    }
    return used;
}

// The member-list helpers below are inlined at every use in fn_800BC5E4 and fn_800BCE68 (identical blocks, each with
// its own OwnerId call and range check).
static inline int RouteMemberAdd(int route, Actor* actor) {
    int id = OwnerId((Owner*)actor);
    if (id == -1 || route < 0 || route >= gRoutes->count) {
        return 0;
    }
    return RouteBlockAdd(route, id);
}

static inline void RouteMemberRemove(int route, Actor* actor) {
    int id = OwnerId((Owner*)actor);
    if (id != -1 && route >= 0 && route < gRoutes->count) {
        RouteBlockRemove(route, id);
    }
}

// WaypointPos: where a waypoint is now; an actor waypoint without an actor, and any other kind, is the walker itself.
// Retail repeats this block (all three arms) six times in fn_800C045C and three times in fn_800C1AD8.
static inline void WaypointPos(Vec3* out, Actor* actor, Waypoint* wp) {
    if (wp->kind == 2) {
        Actor* target = wp->at.target;
        if (target == 0) {
            out->x = actor->pos.x;
            out->y = actor->pos.y;
            out->z = actor->pos.z;
        } else {
            out->x = target->pos.x;
            out->y = target->pos.y;
            out->z = target->pos.z;
        }
    } else if (wp->kind == 1) {
        out->x = wp->at.v.x;
        out->y = wp->at.v.y;
        out->z = wp->at.v.z;
    } else {
        out->x = actor->pos.x;
        out->y = actor->pos.y;
        out->z = actor->pos.z;
    }
}

// The initialiser is not a constant expression in retail (guarded static in NavDebugDraw).
static inline float NavProbeRadius() {
    return 382.0f;
}

static inline void NavToInt(IVec3* out, const Vec3* v) {
    out->x = (int)v->x;
    out->y = (int)v->y;
    out->z = (int)v->z;
}

// NavDebugDraw: draw the route triangles, the link edges, the route outlines and the actors' waypoints, each behind
// its own debug channel.
extern "C" void fn_800BB3A0() {
    int i;
    int j;
    if (gRoutes == 0) {
        return;
    }
    if (lbl_804D4860 == 0) {
        lbl_804D4860 = 1;
        for (i = 0; i < gRoutes->count; i++) {
            lbl_8044F400[i] = OLTFindValue(0x70EABB2D, 0x12000000 | (i & 0xFFFFFF));
        }
    }
    if (fn_800BA7FC(0x22)) {
        for (i = 0; i < gRoutes->count; i++) {
            if (lbl_804D4864 == 0 || lbl_804D4868 == i) {
                for (j = 0; j < gRouteList[i]->triCount; j++) {
                    IVec3 a;
                    IVec3 b;
                    IVec3 c;
                    RouteTri* tri = &gRouteList[i]->tris[j];
                    Vec3* va = &gRouteList[i]->verts[tri->v[0]];
                    Vec3* vb = &gRouteList[i]->verts[tri->v[1]];
                    Vec3* vc = &gRouteList[i]->verts[tri->v[2]];
                    NavToInt(&a, va);
                    NavToInt(&b, vb);
                    NavToInt(&c, vc);
                    fn_80009170(&a, &b, 0, 255, 0);
                    fn_80009170(&b, &c, 0, 255, 0);
                    fn_80009170(&c, &a, 0, 255, 0);
                }
            }
        }
    }
    if (fn_800BA7FC(0x24)) {
        for (i = 0; i < gRoutes->linkCount; i++) {
            Actor probe;
            Vec3 nearSide;
            Vec3 farSide;
            static float radius = NavProbeRadius();
            probe.radius = radius;
            fn_800C3F3C(&probe, &lbl_804D4850[i], &nearSide, &farSide);
            fn_800090BC(&nearSide, &farSide, 0, 0, 255);
        }
    }
    if (fn_800BA7FC(0x23)) {
        for (i = 0; i < gRoutes->count; i++) {
            if (lbl_804D4864 == 0 || lbl_804D4868 == i) {
                for (j = 0; j < gRouteList[i]->legCount; j++) {
                    int e;
                    RouteLeg* leg = &gRouteList[i]->legs[j];
                    for (e = 0; e < leg->count; e++) {
                        IVec3 a;
                        IVec3 b;
                        Vec3* va = &gRouteList[i]->verts[leg->verts[e]];
                        Vec3* vb = &gRouteList[i]->verts[leg->verts[(e + 1) % leg->count]];
                        NavToInt(&a, va);
                        NavToInt(&b, vb);
                        fn_80009170(&a, &b, 255, 0, 0);
                    }
                }
            }
        }
    }
    if (gItems != 0 && fn_800BA7FC(0x26)) {
        for (i = 0; i < fn_800A3854(); i++) {
            Actor* actor = fn_800A3990(0x13000000 | (i & 0xFFFFFF));
            if (actor != 0) {
                for (j = 0; j <= actor->navRoute; j++) {
                    if (actor->wp[j].kind == 1) {
                        fn_800090BC(&actor->worldPos, &actor->wp[j].at.v, 255, 255, 0);
                    } else {
                        Vec3 pos;
                        pos.x = actor->wp[j].at.target->pos.x;
                        pos.y = actor->wp[j].at.target->pos.y;
                        pos.z = actor->wp[j].at.target->pos.z;
                        fn_800090BC(&actor->worldPos, &pos, 255, 255, 0);
                    }
                }
            }
        }
    }
}

// NavWaypointTarget: where the waypoint being walked to is (the actor's own position when it has none). Unless
// condition bit 0xd is set, the height is the actor's own.
extern "C" void fn_800BB8B8(Actor* actor, Vec3* out) {
    if (actor == 0 || out == 0) {
        return;
    }
    if (actor->navRoute >= 0) {
        WaypointPos(out, actor, &actor->wp[actor->navRoute]);
        if (MemFlagIsSet(actor->flags, 0xd) == 0) {
            out->z = actor->pos.z;
        }
    } else {
        out->x = actor->worldPos.x;
        out->y = actor->worldPos.y;
        out->z = actor->worldPos.z;
    }
}

// Go to an actor or a position, by the actor's mode: the bodies of fn_800BC56C and fn_800BC5A8, which fn_800BBAC0
// (earlier in the unit) has inline twice.
static inline void GoToActor(Actor* actor, Actor* target) {
    if (actor->navMode == 0) {
        fn_800BC5E4(actor, target);
    } else if (actor->navMode == 1) {
        fn_800BDC34(actor, target);
    }
}

static inline void GoToPos(Actor* actor, Vec3* target) {
    if (actor->navMode == 0) {
        fn_800BCE68(actor, target);
    } else if (actor->navMode == 1) {
        fn_800BDF24(actor, target);
    }
}

// NavNextWaypoint: drop the waypoint just reached. At the edge into the next route of the planned path, plan the way
// through that route (or on to the goal). Returns 0 once there is nothing left to walk.
extern "C" int fn_800BBAC0(Actor* actor) {
    actor->navRoute--;
    if (actor->navRoute == -1) {
        actor->unk598 = -1;
    }
    NavUpdateRoute(actor);
    ConditionSetBit(actor->flags, 0x26, 1);
    ConditionSetBit(actor->flags, 0x27, 0);
    ConditionSetBit(actor->flags, 0x28, 0);
    if (actor->navMode == 0 && actor->navPathIndex != -1 &&
        actor->navCurRoute == actor->query.path[actor->navPathIndex]) {
        actor->navPathIndex++;
        actor->exit.kind = 0;
        if (actor->navPathIndex == 16 || actor->query.path[actor->navPathIndex] == -1) {
            if (actor->goal.kind == 1) {
                GoToPos(actor, &actor->goal.at.v);
            } else if (actor->goal.kind == 2) {
                GoToActor(actor, actor->goal.at.target);
            }
        } else if (actor->goal.kind == 1) {
            GoToPos(actor, &actor->goal.at.v);
        } else if (actor->goal.kind == 2) {
            GoToActor(actor, actor->goal.at.target);
        }
        return 1;
    }
    return actor->unk598 != -1;
}

// retail calls it from fn_800BAEE4, fn_800BC5E4, fn_800BCE68 and fn_800BDA0C
#pragma auto_inline off
// NavReset: forget the actor's route and plan, then find the route it stands in again.
extern "C" void fn_800BBCA8(void* owner) {
    Actor* actor = (Actor*)owner;
    if (owner != 0) {
        GraphQueryInit(&actor->query);
        actor->navPathIndex = -1;
        actor->unk2d8 = 1000.0f;
        actor->navRoute = -1;
        if (actor->def->id == 0x03C46091) {
            actor->unk59c = 900.0f;
        } else if (actor->def->id == 0x2C3FD46C) {
            actor->unk59c = 2000.0f;
        } else {
            actor->unk59c = 45.0f;
        }
        actor->navCurRoute = RouteScan(&actor->worldPos);
        if (actor->navCurRoute != -1) {
            RouteMemberAdd(actor->navCurRoute, actor);
        }
        actor->goal.kind = 0;
        actor->exit.kind = 0;
    }
}
#pragma auto_inline on

extern "C" int fn_800BC01C(void* owner, Vec3* target);

// NavSteerToActor: steer toward another actor's position.
extern "C" int fn_800BBF9C(Actor* actor, Actor* target) {
    Vec3 pos;
    pos.x = target->pos.x;
    pos.y = target->pos.y;
    pos.z = target->pos.z;
    return fn_800BC01C(actor, &pos);
}

extern "C" void fn_800BC5E4(Actor* actor, Actor* target);
extern "C" void fn_800BDC34(void* owner, Actor* target); // 0x800BDC34
extern "C" void fn_800BCE68(Actor* actor, Vec3* target);

// retail calls it from fn_800BC01C
#pragma auto_inline off
// NavCanReach: 1 when the position is in the actor's route or the route graph leads to the route it is in (the actor
// is added to that route's member list).
extern "C" int fn_800BC2AC(Actor* actor, Vec3* target) {
    int route;
    GraphQuery query;
    if (actor == 0 || target == 0) {
        return 0;
    }
    if (gRoutes == 0) {
        return 0;
    }
    route = RouteScan(target);
    if (actor->navCurRoute == -1 || route == -1) {
        return 0;
    }
    if (route == actor->navCurRoute) {
        return 1;
    }
    if (!RouteMemberAdd(route, actor)) {
        return 0;
    }
    GraphQueryInit(&query);
    int lost = 1e9f ==
               GraphSearchTo(gNavGraphB, 3, actor->navCurRoute, route, actor, fn_800C3AD0, fn_800C3A10, &query);
    return lost ? 0 : 1;
}
#pragma auto_inline on

// Go to another actor.
extern "C" void fn_800BC56C(Actor* actor, Actor* target) {
    GoToActor(actor, target);
}

// Go to a position.
extern "C" void fn_800BC5A8(Actor* actor, Vec3* target) {
    GoToPos(actor, target);
}

extern "C" void fn_800C045C(Actor* actor, Vec3* from, Vec3* to);

// StartRouteTo: copy of NavSetTarget, which retail emits later. Retail repeats it, with its null checks of a local's
// address, in fn_800BC5E4 and (twice) in fn_800BCE68.
static inline void StartRouteTo(Actor* actor, Vec3* target) {
    if (actor == 0 || target == 0) {
        return;
    }
    if (gRoutes != 0) {
        Vec3 pos;
        actor->navRoute = 0;
        actor->wp[0].at.v.x = target->x;
        actor->wp[0].at.v.y = target->y;
        actor->wp[0].at.v.z = target->z;
        actor->wp[0].kind = 1;
        actor->wp[0].leg = -1;
        actor->wp[0].edge = -1;
        actor->wp[0].dir = -1;
        pos.x = actor->pos.x;
        pos.y = actor->pos.y;
        pos.z = actor->pos.z;
        fn_800C045C(actor, &pos, target);
    }
}

// WaypointInsertFirst: put a position in front of the actor's waypoints (the same block three times in retail).
static inline void WaypointInsertFirst(Actor* actor, Vec3* pos) {
    int i;
    for (i = actor->navRoute; i >= 0; i--) {
        Waypoint* w = &actor->wp[i];
        w[1] = w[0];
    }
    actor->wp[0].at.v.x = pos->x;
    actor->wp[0].at.v.y = pos->y;
    actor->wp[0].at.v.z = pos->z;
    actor->wp[0].kind = 1;
    actor->wp[0].leg = -1;
    actor->wp[0].edge = -1;
    actor->wp[0].dir = -1;
    actor->navRoute++;
}

// Head for another actor along the route table. When it is on another route, plan the routes in between and go to
// the edge that leads to the next one first.
extern "C" void fn_800BC5E4(Actor* actor, Actor* target) {
    Vec3 to;
    Vec3 from;
    Vec3 farSide;
    Vec3 nearSide;
    int route;
    int i;
    if (actor == 0 || target == 0) {
        return;
    }
    if (gRoutes != 0 && (actor->goal.kind != 2 || actor->goal.at.target != target || actor->navRoute == -1 ||
                         actor->unk598 == -2)) {
        fn_800BBCA8(actor);
        if (NeoAgentIsCurrent((int)actor) == 0) {
            actor->wp[0].at.target = target;
            actor->wp[0].kind = 2;
            actor->navRoute = 0;
            actor->unk598 = -2;
            actor->goal.kind = 2;
            actor->goal.at.target = target;
            return;
        }
        to.x = target->pos.x;
        to.y = target->pos.y;
        to.z = target->pos.z;
        from.x = actor->pos.x;
        from.y = actor->pos.y;
        from.z = actor->pos.z;
        route = RouteScan(&to);
        actor->navGoalRoute = route;
        if (actor->navCurRoute == -1 || route == -1) {
            return;
        }
        if (route != actor->navCurRoute && RouteMemberAdd(route, actor)) {
            if (MemFlagIsSet(actor->flags, 0x2a)) {
                RouteMemberRemove(route, actor);
                return;
            }
            if (1e9f == GraphSearchTo(gNavGraphB, 3, actor->navCurRoute, route, actor, fn_800C3AD0, fn_800C3A10,
                                      &actor->query)) {
                RouteMemberRemove(route, actor);
                return;
            }
            actor->goal.kind = 2;
            actor->goal.at.target = target;
            for (i = 0; i < 15 && actor->query.path[i + 1] != -1; i++) {
                RouteMemberAdd(actor->query.path[i], actor);
            }
            actor->navPathIndex = 1;
            fn_800C3F3C(actor, (RouteLink*)actor->query.pathArgs[actor->navPathIndex], &nearSide, &farSide);
            actor->exit.kind = 1;
            actor->exit.at.v.x = nearSide.x;
            actor->exit.at.v.y = nearSide.y;
            actor->exit.at.v.z = nearSide.z;
            StartRouteTo(actor, &nearSide);
            if (actor->navRoute > -1 && actor->navRoute < 15) {
                WaypointInsertFirst(actor, &farSide);
            }
        } else if (route == actor->navCurRoute) {
            actor->goal.kind = 2;
            actor->goal.at.target = target;
            actor->wp[0].at.target = target;
            actor->wp[0].kind = 2;
            actor->navRoute = 0;
            fn_800C045C(actor, &from, &to);
        }
        ConditionSetBit(actor->flags, 0x26, 1);
        ConditionSetBit(actor->flags, 0x27, 0);
        ConditionSetBit(actor->flags, 0x28, 0);
    }
}

// Non-zero when two positions differ (retail does the three subtractions first, then the three tests).
static inline int VecDiffers(Vec3* a, Vec3* b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    dx = fabsf(dx);
    dy = fabsf(dy);
    dz = fabsf(dz);
    return (dx > 1.1920929e-7f) + (dy > 1.1920929e-7f) + (dz > 1.1920929e-7f);
}

// Head for a position along the route table (see fn_800BC5E4). Once an exit point is known, only the way to it is
// planned again.
extern "C" void fn_800BCE68(Actor* actor, Vec3* target) {
    Vec3 farSide;
    Vec3 nearSide;
    Vec3 farSide2;
    Vec3 nearSide2;
    int route;
    int i;
    if (actor == 0 || target == 0) {
        return;
    }
    if (gRoutes != 0 &&
        (actor->goal.kind != 1 ||
         VecDiffers(&actor->goal.at.v, target) ||
         actor->navRoute == -1 || actor->unk598 == -2)) {
        fn_800BBCA8(actor);
        if (NeoAgentIsCurrent((int)actor) == 0) {
            actor->wp[0].at.v.x = target->x;
            actor->wp[0].at.v.y = target->y;
            actor->wp[0].at.v.z = target->z;
            actor->wp[0].kind = 1;
            actor->navRoute = 0;
            actor->unk598 = -2;
            actor->goal.kind = 1;
            actor->goal.at.v.x = target->x;
            actor->goal.at.v.y = target->y;
            actor->goal.at.v.z = target->z;
            return;
        }
        route = RouteScan(target);
        if (actor->navCurRoute == -1 || route == -1) {
            return;
        }
        if (route != actor->navCurRoute && RouteMemberAdd(route, actor)) {
            if (MemFlagIsSet(actor->flags, 0x2a)) {
                RouteMemberRemove(route, actor);
                return;
            }
            if (1e9f == GraphSearchTo(gNavGraphB, 3, actor->navCurRoute, route, actor, fn_800C3AD0, fn_800C3A10,
                                      &actor->query)) {
                RouteMemberRemove(route, actor);
                return;
            }
            if (actor->exit.kind == 0) {
                actor->goal.kind = 1;
                actor->goal.at.v.x = target->x;
                actor->goal.at.v.y = target->y;
                actor->goal.at.v.z = target->z;
                for (i = 0; i < 15 && actor->query.path[i + 1] != -1; i++) {
                    RouteMemberAdd(actor->query.path[i], actor);
                }
                actor->navPathIndex = 1;
                fn_800C3F3C(actor, (RouteLink*)actor->query.pathArgs[actor->navPathIndex], &nearSide, &farSide);
                actor->exit.kind = 1;
                actor->exit.at.v.x = nearSide.x;
                actor->exit.at.v.y = nearSide.y;
                actor->exit.at.v.z = nearSide.z;
                StartRouteTo(actor, &nearSide);
                if (actor->navRoute >= 0 && actor->navRoute < 15) {
                    WaypointInsertFirst(actor, &farSide);
                }
            } else {
                fn_800C3F3C(actor, (RouteLink*)actor->query.pathArgs[actor->navPathIndex], &nearSide2, &farSide2);
                StartRouteTo(actor, &nearSide2);
                if (actor->navRoute >= 0 && actor->navRoute < 15) {
                    WaypointInsertFirst(actor, &farSide2);
                }
            }
        } else if (route == actor->navCurRoute) {
            actor->goal.kind = 1;
            actor->goal.at.v.x = target->x;
            actor->goal.at.v.y = target->y;
            actor->goal.at.v.z = target->z;
            actor->wp[0].at.v.x = target->x;
            actor->wp[0].at.v.y = target->y;
            actor->wp[0].at.v.z = target->z;
            actor->wp[0].kind = 1;
            actor->navRoute = 0;
            fn_800C045C(actor, &actor->worldPos, target);
        }
        ConditionSetBit(actor->flags, 0x26, 1);
        ConditionSetBit(actor->flags, 0x27, 0);
        ConditionSetBit(actor->flags, 0x28, 0);
    }
}

// NavSetRouteFlags: store a per-route value, returns it (4 on a bad index).
int NavSetRouteFlags(int route, int value) {
    if (route < 0 || route > gRoutes->count) {
        return 4;
    }
    gRouteList[route]->unk74 = value;
    return gRouteList[route]->unk74;
}

extern "C" int fn_800BEF9C(int route) {
    if (route < 0 || route > gRoutes->count) {
        return 4;
    }
    return gRouteList[route]->unk74;
}

// NavRouteBounds: pointer to a route's bounding box.
RouteBounds* NavRouteBounds(int route) {
    if (gRoutes == 0) {
        return 0;
    }
    if (route < 0 || route >= gRoutes->count) {
        return 0;
    }
    return &gRouteList[route]->bounds;
}

// NavShutdown: release route blocks and graphs.
extern "C" void fn_800BF428() {
    int i;
    for (i = 0; i < 128; i++) {
        if (gRouteBlocks[i].list != 0) {
            VFree(gRouteBlocks[i].list);
        }
    }
    if (gNavGraphB != -1) {
        GraphDestroy(gNavGraphB);
        gNavGraphB = -1;
    }
    if (gNavGraph != -1) {
        GraphDestroy(gNavGraph);
        gNavGraph = -1;
    }
}

// NavInitRoutes: clear the route, item and member tables, create the route graph and register the loaders and message
// handlers of the item (0x11) and route (0x12) records.
extern "C" void fn_800BF4B0() {
    int i;
    for (i = 0; i < 64; i++) {
        gRouteItems[i] = 0;
    }
    fn_80026680(0x11, (void*)fn_800C451C, 0);
    fn_80026660(0x11, (void*)NavItemMsg, 0);
    for (i = 0; i < 128; i++) {
        gRouteList[i] = 0;
        gRouteBlocks[i].list = 0;
    }
    gNavGraphB = GraphCreate();
    fn_80026680(0x12, (void*)fn_800C411C, 0);
    fn_80026660(0x12, (void*)NavRouteMsg, 0);
}

// NavBuildLink: link two graph nodes whose data match the given ids (building the graph on first use).
extern "C" int fn_800BADAC(int idA, int idB) {
    int count;
    int* ids;
    int i;
    int nodeA = -1;
    int nodeB = -1;
    count = fn_800B9388(0x255C25, 1);
    ids = (int*)VAlloc(count << 2);
    fn_800B949C(0x255C25, (u32*)ids, count, 1);
    if (gNavGraph == -1) {
        gNavGraph = GraphCreate();
        GraphAllocNodes(gNavGraph, count);
        for (i = 0; i < count; i++) {
            GraphSetNode(gNavGraph, i, ids[i], 1);
        }
    }
    for (i = 0; i < count; i++) {
        if (idA == ids[i]) {
            nodeA = i;
        }
        if (idB == ids[i]) {
            nodeB = i;
        }
        if (nodeA >= 0 && nodeB >= 0) {
            break;
        }
    }
    VFree(ids);
    if (nodeA < 0 || nodeB < 0) {
        return 0;
    }
    return GraphAddLink(gNavGraph, nodeA, nodeB, 0);
}

// NavSetTarget: restart the actor's route at a position. Same body as StartRouteTo; written out because calling the
// inline here compiles the early return differently from retail.
void NavSetTarget(Actor* actor, Vec3* target) {
    if (actor == 0 || target == 0) {
        return;
    }
    if (gRoutes != 0) {
        Vec3 pos;
        actor->navRoute = 0;
        actor->wp[0].at.v.x = target->x;
        actor->wp[0].at.v.y = target->y;
        actor->wp[0].at.v.z = target->z;
        actor->wp[0].kind = 1;
        actor->wp[0].leg = -1;
        actor->wp[0].edge = -1;
        actor->wp[0].dir = -1;
        pos.x = actor->pos.x;
        pos.y = actor->pos.y;
        pos.z = actor->pos.z;
        fn_800C045C(actor, &pos, target);
    }
}

struct NavStopCtx {
    int (*test)(int a, int b, void* arg);
    void* arg;
};

// NavStopTest: goal test for graph searches, forwards the two node data words to a callback.
int NavStopTest(int node, int ctxp, SearchState* state) {
    NavStopCtx* ctx = (NavStopCtx*)ctxp;
    if (state != 0 && state->parent != 0) {
        int a = GraphGetNodeData(gNavGraph, node);
        int b = GraphGetNodeData(gNavGraph, state->parent->node);
        return ctx->test(b, a, ctx->arg);
    }
    return 0;
}

// NavTrack: advance the actor along its current route.
int NavTrack(Actor* actor) {
    if (actor == 0) {
        return 0;
    }
    if (actor->navMode == 0) {
        if (gRoutes == 0) {
            return 0;
        }
        if (actor->navRoute != -1) {
            fn_800BFD6C(actor);
        }
    } else {
        if (gNavGraph == 0) {
            return 0;
        }
        fn_800BF66C(actor);
    }
    return 1;
}

// NavSteerTo: plan a route to a position; returns 1 when one was found.
extern "C" int fn_800BC01C(void* owner, Vec3* target) {
    if (((Actor*)owner)->navMode == 0) {
        return fn_800BC2AC((Actor*)owner, target);
    } else if (((Actor*)owner)->navMode == 1) {
        Actor* actor = (Actor*)owner;
        int b, a;
        if (owner == 0 || target == 0) {
            return 0;
        }
        if (actor->navLinkA == -1 && actor->navLinkB == -1 &&
            GraphFindBestLink(gNavGraph, NavLinkCost, actor, &actor->navLinkA, &actor->navLinkB) == 0) {
            return 0;
        }
        if (GraphFindBestLink(gNavGraph, NavTargetLinkCost, target, &a, &b)) {
            int to;
            int link = actor->navLinkB;
            if (a == link) {
                to = b;
            } else if (b == link) {
                to = a;
            } else if (a == actor->navLinkA) {
                to = b;
            } else {
                to = a;
            }
            if (GraphSearchTo(gNavGraph, 2, link, to, actor, NavRouteCost, 0, &actor->query) != 1e9f) {
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

// NavSteerToGraph: graph-only variant of NavSteerTo.
int NavSteerToGraph(void* owner, Vec3* targetPos) {
    int a, b;
    Actor* actor = (Actor*)owner;
    Vec3* target = targetPos;
    if (owner == 0 || target == 0) {
        return 0;
    }
    if (actor->navLinkA == -1 && actor->navLinkB == -1 &&
        GraphFindBestLink(gNavGraph, NavLinkCost, actor, &actor->navLinkA, &actor->navLinkB) == 0) {
        return 0;
    }
    if (GraphFindBestLink(gNavGraph, NavTargetLinkCost, target, &a, &b) != 0) {
        int to;
        if (a == actor->navLinkB) {
            to = b;
        } else if (b == actor->navLinkB) {
            to = a;
        } else if (a == actor->navLinkA) {
            to = b;
        } else if (b == actor->navLinkA) {
            to = a;
        } else {
            to = a;
        }
        if (GraphSearchTo(gNavGraph, 2, actor->navLinkB, to, actor, NavRouteCost, 0, &actor->query) != 1e9f) {
            return 1;
        }
    }
    return 0;
}

// NavItemMsg: message handler for the item records (0x80449FD0 table).
int NavItemMsg(int index, int msg, RouteMsg* out) {
    int result = 0;
    if (index < 0 || index > gItems->count) {
        return 0;
    }
    out->route = (RouteInfo*)gRouteItems[index];
    if (out == 0) {
        return result;
    }
    if (gItems == 0) {
        return result;
    }
    if (msg == 0xC00) {
        return result;
    }
    return result;
}

// NavItemEvent
int NavItemEvent(int msg, void* data) {
    int result = 0;
    if (data != 0) {
        if (gItems != 0) {
            switch (msg) {
            case 0xC00:
                result = 0;
                break;
            default:
                result = 0;
                break;
            }
        }
    }
    return result;
}

// NavRouteMsg: message handler for the route records; gets and sets the route flags.
int NavRouteMsg(int index, int msg, RouteMsg* out) {
    if (index < 0 || index > gRoutes->count) {
        return 0;
    }
    out->route = gRouteList[index];
    if (out == 0 || gRoutes == 0) {
        return 0;
    }
    switch (msg) {
    case 0xC00: {
        RouteInfo* route = out->route;
        if (out->tag != 0) {
            route->flags |= 1;
            GraphSetNode(gNavGraphB, route->id & 0xFFFFFF, 0, 1);
        } else {
            route->flags &= ~1;
            GraphSetNode(gNavGraphB, route->id & 0xFFFFFF, 0, 0);
        }
        return 1;
    }
    case 0x41E: {
        RouteInfo* route = out->route;
        switch (out->tag) {
        case 0x5E79B514:
            if (route->flags & 2) {
                out->value = 1;
            } else {
                out->value = 0;
            }
            return 1;
        }
        return 0;
    }
    case 0x41D: {
        RouteInfo* route = out->route;
        switch (out->tag) {
        case 0x5E79B514:
            if (out->value != 0) {
                route->flags |= 2;
            } else {
                route->flags &= ~2;
            }
            return 1;
        }
        return 0;
    }
    }
    return 0;
}

// NavRouteEvent: same handler through a message callback (the route is already in the block).
int NavRouteEvent(int msg, RouteMsg* data) {
    if (data == 0 || gRoutes == 0) {
        return 0;
    }
    switch (msg) {
    case 0xC00: {
        RouteInfo* route = data->route;
        if (data->tag != 0) {
            route->flags |= 1;
            GraphSetNode(gNavGraphB, route->id & 0xFFFFFF, 0, 1);
        } else {
            route->flags &= ~1;
            GraphSetNode(gNavGraphB, route->id & 0xFFFFFF, 0, 0);
        }
        return 1;
    }
    case 0x41E: {
        RouteInfo* route = data->route;
        switch (data->tag) {
        case 0x5E79B514:
            if (route->flags & 2) {
                data->value = 1;
            } else {
                data->value = 0;
            }
            return 1;
        }
        return 0;
    }
    case 0x41D: {
        RouteInfo* route = data->route;
        switch (data->tag) {
        case 0x5E79B514:
            if (data->value != 0) {
                route->flags |= 2;
            } else {
                route->flags &= ~2;
            }
            return 1;
        }
        return 0;
    }
    }
    return 0;
}

// C stand-in for the shared VecNormalize asm block (include/game/vecnorm.h, as in u_80068004), which may only be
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

// NavRouteCost: search cost of a graph link (its squared length). A link that turns back from the way the search came
// (from the actor's position for the first link) is refused.
float NavRouteCost(int from, int to, int arg, void* ctx, SearchState* state) {
    Actor* found;
    Vec3 dir;
    Vec3 in;
    Vec3 back;
    Actor* a;
    Actor* b;
    Actor* actor = (Actor*)ctx;
    if (SendMsg(GraphGetNodeData(gNavGraph, from), 0x400, &found)) {
        a = found;
    }
    if (SendMsg(GraphGetNodeData(gNavGraph, to), 0x400, &found)) {
        b = found;
    }
    if (a == 0 || b == 0) {
        return 1e9f;
    }
    float ax = a->pos.x;
    float ay = a->pos.y;
    float az = a->pos.z;
    dir.x = b->pos.x - ax;
    dir.y = b->pos.y - ay;
    dir.z = b->pos.z - az;
    float yy = dir.y * dir.y;
    float xx = dir.x * dir.x;
    float xy = xx + yy;
    float zz = dir.z * dir.z;
    float cost = zz + xy;
    if (state != 0) {
        if (state->parent == 0) {
            in.x = ax - actor->worldPos.x;
            in.y = ay - actor->worldPos.y;
            in.z = az - actor->worldPos.z;
            VecNormalizeC(&in, &in);
            VecNormalizeC(&dir, &dir);
            if (in.x * dir.x + in.y * dir.y + in.z * dir.z < -0.5f) {
                return 1e9f;
            }
        } else if (SendMsg(GraphGetNodeData(gNavGraph, state->node), 0x400, &found) && found != 0) {
            back.x = found->pos.x;
            back.y = found->pos.y;
            back.z = found->pos.z;
            back.x = ax - back.x;
            back.y = ay - back.y;
            back.z = az - back.z;
            VecNormalizeC(&dir, &dir);
            VecNormalizeC(&back, &back);
            if (back.x * dir.x + back.y * dir.y + back.z * dir.z < -0.5f) {
                return 1e9f;
            }
        }
    }
    return cost;
}

// NavTargetLinkCost: squared distance from a position to the segment between two graph nodes (-1 if the
// position projects outside the segment).
float NavTargetLinkCost(int from, int to, int arg, void* ctx, SearchState* state) {
    Actor* node;
    Actor* a;
    Vec3* p = (Vec3*)ctx;
    if (SendMsg(GraphGetNodeData(gNavGraph, from), 0x400, &node) == 0) {
        return -1.0f;
    }
    a = node;
    if (SendMsg(GraphGetNodeData(gNavGraph, to), 0x400, &node) == 0) {
        return -1.0f;
    }
    {
        float ay = a->pos.y;
        float dy = node->pos.y - ay;
        float ey = p->y - ay;
        float ax = a->pos.x;
        float dx = node->pos.x - ax;
        float ex = p->x - ax;
        float az = a->pos.z;
        float dz = node->pos.z - az;
        float ez = p->z - az;
        float t = (dz * ez + dx * ex + dy * ey) / (dz * dz + dx * dx + dy * dy);
        if (t < 0.0f) {
            return ey * ey + ex * ex + ez * ez;
        }
        if (t > 1.0f) {
            return -1.0f;
        }
        dy *= t;
        dx *= t;
        dz *= t;
        ey -= dy;
        ex -= dx;
        ez -= dz;
        return ey * ey + ex * ex + ez * ez;
    }
}

// NavLinkCost: search cost of the link between two graph nodes for an actor: the squared distance to it plus the
// angle the actor would have to turn (-1 when its end is more than 90 degrees off or the actor is past it).
float NavLinkCost(int from, int to, int arg, void* ctx, SearchState* state) {
    Actor* node;
    Actor* a;
    Actor* actor = (Actor*)ctx;
    Vec3 end;
    float dist;
    if (SendMsg(GraphGetNodeData(gNavGraph, from), 0x400, &node) == 0) {
        return -1.0f;
    }
    a = node;
    if (SendMsg(GraphGetNodeData(gNavGraph, to), 0x400, &node) == 0) {
        return -1.0f;
    }
    end.x = node->pos.x;
    end.y = node->pos.y;
    end.z = node->pos.z;
    float ax = a->pos.x;
    float ay = a->pos.y;
    float az = a->pos.z;
    float dx = end.x - ax;
    float dy = end.y - ay;
    float dz = end.z - az;
    float ex = actor->pos.x - ax;
    float ey = actor->pos.y - ay;
    float ez = actor->pos.z - az;
    float angle = fabsf(ActorAimAngleToPos(actor, &end));
    if (angle > 90.0f) {
        return -1.0f;
    }
    float t = (dz * ez + dx * ex + dy * ey) / (dz * dz + dx * dx + dy * dy);
    if (t < 0.0f) {
        dist = ey * ey + ex * ex + ez * ez;
    } else if (t > 1.0f) {
        return -1.0f;
    } else {
        ey -= dy * t;
        ex -= dx * t;
        ez -= dz * t;
        dist = ey * ey + ex * ex + ez * ez;
    }
    return dist + angle;
}

// NavFindRoute: index of the route whose box contains the position (best-scoring), or -1.
extern "C" int fn_800BF2D0(Vec3* pos) {
    Vec3 p;
    float dist;
    int ix;
    int iy;
    int iz;
    int i;
    int best = -999999;
    int found = -1;
    if (pos == 0) {
        return -1;
    }
    if (gRoutes == 0) {
        return -1;
    }
    p.x = pos->x;
    p.y = pos->y;
    p.z = pos->z;
    p.z += 200.0f;
    ix = (int)p.x;
    iy = (int)p.y;
    iz = (int)p.z;
    for (i = 0; i < gRoutes->count; i++) {
        RouteInfo* r = gRouteList[i];
        int outside = ix - r->bounds.min[0];
        outside |= iy - r->bounds.min[1];
        outside |= iz - r->bounds.min[2];
        outside |= r->bounds.max[0] - ix;
        outside |= r->bounds.max[1] - iy;
        if ((outside >> 31) == 0 && fn_800C2B0C(&p, r, &dist) != 0 && dist > (float)best) {
            best = (int)dist;
            found = i;
        }
    }
    return found;
}

// NavUpdateRoute: track which route an actor is in, keeping the per-route member lists current.
int NavUpdateRoute(void* owner) {
    Actor* actor;
    int route;
    int cur;
    int id;
    if (owner == 0) {
        return -1;
    }
    actor = (Actor*)owner;
    route = RouteScan(&actor->worldPos);
    cur = actor->navCurRoute;
    if (route != cur && route != -1) {
        id = OwnerId((Owner*)actor);
        if (id != -1 && cur >= 0 && cur < gRoutes->count) {
            RouteBlockRemove(cur, id);
        }
        id = OwnerId((Owner*)actor);
        if (id != -1 && route >= 0 && route < gRoutes->count) {
            RouteBlockAdd(route, id);
        }
    }
    actor->navCurRoute = route;
    return actor->navCurRoute;
}

// Retail has an empty function here (4 bytes).
void NavNop() {
}

// NavReplan: search a route for the actor with a caller-supplied goal test and build its waypoint list.
extern "C" void fn_800BDA0C(void* owner, int (*test)(int, int, void*), void* arg) {
    Actor* actor;
    NavStopCtx ctx;
    Actor* target[10];
    int count;
    int k;
    int n;
    if (owner != 0) {
        actor = (Actor*)owner;
        fn_800BBCA8(actor);
        actor->goal.kind = 1;
        if ((actor->navLinkA != -1 || actor->navLinkB != -1 ||
             GraphFindBestLink(gNavGraph, NavLinkCost, actor, &actor->navLinkA, &actor->navLinkB) != 0) &&
            (ctx.test = test, ctx.arg = arg,
             GraphSearchFrom(gNavGraph, 2, actor->navLinkB, actor, NavRouteCost, NavStopTest, (int)&ctx,
                             &actor->query) != 1e9f)) {
            count = 0;
            k = 0;
            if (SendMsg(GraphGetNodeData(gNavGraph, actor->query.endNode), 0x400, target) != 0) {
                actor->wp[0].at.target = target[0];
                actor->wp[0].kind = 2;
                actor->wp[0].leg = -1;
                actor->wp[0].edge = -1;
                actor->wp[0].dir = -1;
                actor->goal.kind = 2;
                actor->goal.at.target = target[0];
            }
            for (n = 0; actor->query.path[n] != -1; n++) {
                count++;
            }
            actor->navRoute = count - 1;
            actor->unk598 = -3;
            for (n = count; n > 1; n--, k++) {
                if (SendMsg(GraphGetNodeData(gNavGraph, actor->query.path[k]), 0x400, target) != 0) {
                    actor->wp[n - 1].at.target = target[0];
                    actor->wp[n - 1].kind = 2;
                    actor->wp[n - 1].leg = -1;
                    actor->wp[n - 1].edge = -1;
                    actor->wp[n - 1].dir = -1;
                }
            }
        }
    }
}

// NavGraphChase: plan a graph route to another actor and queue the nodes as waypoints. Nothing is done while the
// current plan still ends at one of the target's two nodes.
extern "C" void fn_800BDC34(void* owner, Actor* target) {
    Actor* actor;
    int node = -1;
    MsgResult found;
    int a, b;
    int last;
    int count;
    int k;
    int i;
    actor = (Actor*)owner;
    if (owner == 0 || target == 0) {
        return;
    }
    if (actor->goal.kind == 2 && actor->goal.at.target == target && actor->navRoute != -1) {
        for (i = 0; actor->query.path[i] != -1; i++) {
            last = actor->query.path[i];
        }
        if (!GraphFindBestLink(gNavGraph, NavLinkCost, target, &a, &b)) {
            return;
        }
        if (a == last || b == last) {
            return;
        }
    }
    fn_800BBCA8(owner);
    actor->goal.kind = 2;
    actor->goal.at.target = target;
    if (actor->navLinkA == -1 && actor->navLinkB == -1 &&
        !GraphFindBestLink(gNavGraph, NavLinkCost, actor, &actor->navLinkA, &actor->navLinkB)) {
        return;
    }
    int kind = target->handle >> 24;
    if (kind == 3 && target->cls->id == 0x255C25) {
        node = GraphFindNode(gNavGraph, target->handle);
    }
    if (node == -1 && GraphFindBestLink(gNavGraph, NavLinkCost, target, &a, &b)) {
        if (fn_800BA7FC(0x27)) {
            fn_800BE218(a, b, &target->pos);
        }
        if (a == actor->navLinkB) {
            node = b;
        } else if (b == actor->navLinkB) {
            node = a;
        } else if (a == actor->navLinkA) {
            node = b;
        } else if (b == actor->navLinkA) {
            node = a;
        } else {
            node = a;
        }
    }
    if (node == -1) {
        return;
    }
    if (1e9f == GraphSearchTo(gNavGraph, 2, actor->navLinkB, node, actor, NavRouteCost, 0, &actor->query)) {
        return;
    }
    count = 0;
    k = 0;
    if (SendMsg(GraphGetNodeData(gNavGraph, node), 0x400, &found)) {
        actor->wp[0].at.target = (Actor*)found.p;
        actor->wp[0].kind = 2;
        actor->wp[0].leg = -1;
        actor->wp[0].edge = -1;
        actor->wp[0].dir = -1;
    }
    for (; actor->query.path[count] != -1; count++) {
    }
    actor->navRoute = count - 1;
    actor->unk598 = -3;
    while (--count != 0) {
        if (SendMsg(GraphGetNodeData(gNavGraph, actor->query.path[k++]), 0x400, &found)) {
            actor->wp[count].at.target = (Actor*)found.p;
            actor->wp[count].kind = 2;
            actor->wp[count].leg = -1;
            actor->wp[count].edge = -1;
            actor->wp[count].dir = -1;
        }
    }
}

// NavGraphMoveTo: plan a graph route to a position and queue the nodes as waypoints. Nothing is done while the
// current plan already leads there.
extern "C" void fn_800BDF24(void* owner, Vec3* target) {
    Actor* actor = (Actor*)owner;
    MsgResult found;
    IVec3 pos;
    int a, b;
    int node;
    int count;
    int k;
    if (owner == 0 || target == 0) {
        return;
    }
    if (actor->goal.kind == 1 && !VecDiffers(&actor->goal.at.v, target) && actor->navRoute != -1) {
        return;
    }
    fn_800BBCA8(owner);
    actor->goal.kind = 1;
    actor->goal.at.v.x = target->x;
    actor->goal.at.v.y = target->y;
    actor->goal.at.v.z = target->z;
    if (actor->navLinkA == -1 && actor->navLinkB == -1 &&
        !GraphFindBestLink(gNavGraph, NavLinkCost, actor, &actor->navLinkA, &actor->navLinkB)) {
        return;
    }
    if (!GraphFindBestLink(gNavGraph, NavTargetLinkCost, target, &a, &b)) {
        return;
    }
    if (fn_800BA7FC(0x27)) {
        NavToInt(&pos, target);
        fn_800BE218(a, b, &pos);
    }
    if (a == actor->navLinkB) {
        node = b;
    } else if (b == actor->navLinkB) {
        node = a;
    } else if (a == actor->navLinkA) {
        node = b;
    } else if (b == actor->navLinkA) {
        node = a;
    } else {
        node = a;
    }
    if (1e9f == GraphSearchTo(gNavGraph, 2, actor->navLinkB, node, actor, NavRouteCost, 0, &actor->query)) {
        return;
    }
    count = 0;
    k = 0;
    if (SendMsg(GraphGetNodeData(gNavGraph, node), 0x400, &found)) {
        actor->wp[0].at.target = (Actor*)found.p;
        actor->wp[0].kind = 2;
        actor->wp[0].leg = -1;
        actor->wp[0].edge = -1;
        actor->wp[0].dir = -1;
    }
    for (; actor->query.path[count] != -1; count++) {
    }
    actor->navRoute = count - 1;
    actor->unk598 = -3;
    while (--count != 0) {
        if (SendMsg(GraphGetNodeData(gNavGraph, actor->query.path[k++]), 0x400, &found)) {
            actor->wp[count].at.target = (Actor*)found.p;
            actor->wp[count].kind = 2;
            actor->wp[count].leg = -1;
            actor->wp[count].edge = -1;
            actor->wp[count].dir = -1;
        }
    }
}

// NavDebugDrawLink: draw the link between two graph nodes, a sphere at its end and, for a position, the closest
// point on the link (red before its start, blue past its end, green on it).
extern "C" void fn_800BE218(int a, int b, IVec3* pos) {
    Actor* found;
    Actor* from = 0;
    Actor* to = 0;
    Vec3 start;
    Vec3 end;
    Vec3 point;
    Vec3 closest;
    if (SendMsg(GraphGetNodeData(gNavGraph, a), 0x400, &found)) {
        from = found;
    }
    if (SendMsg(GraphGetNodeData(gNavGraph, b), 0x400, &found)) {
        to = found;
    }
    if (from == 0 || to == 0) {
        return;
    }
    fn_80009170(&from->pos, &to->pos, 255, 255, 0);
    DebugDrawSphereWire(255, 255, 0, (float)to->pos.x, (float)to->pos.y, (float)to->pos.z, 100.0f);
    if (pos != 0) {
        float t;
        start.x = from->pos.x;
        start.y = from->pos.y;
        start.z = from->pos.z;
        end.x = to->pos.x;
        end.y = to->pos.y;
        end.z = to->pos.z;
        point.x = pos->x;
        point.y = pos->y;
        point.z = pos->z;
        closest.x = end.x - start.x;
        closest.y = end.y - start.y;
        closest.z = end.z - start.z;
        t = (closest.z * (point.z - start.z) + closest.x * (point.x - start.x) + closest.y * (point.y - start.y)) /
            (closest.z * closest.z + closest.x * closest.x + closest.y * closest.y);
        if (t < 0.0f) {
            fn_800090BC(&point, &start, 255, 0, 0);
        } else if (t > 1.0f) {
            fn_800090BC(&point, &end, 0, 0, 255);
        } else {
            closest.x *= t;
            closest.y *= t;
            closest.z *= t;
            closest.x += start.x;
            closest.y += start.y;
            closest.z += start.z;
            fn_800090BC(&point, &closest, 0, 255, 0);
        }
    }
}

// NavReplanGoal: plan the way to the final target again. fn_800BFD6C has this block twice; the first copy is written
// out there because only that form gives retail's hoisted address.
static inline void NavReplanGoal(Actor* actor) {
    if (actor->goal.kind == 1) {
        GoToPos(actor, &actor->goal.at.v);
    } else {
        GoToActor(actor, actor->goal.at.target);
    }
}

// NavGraphFollow: per-frame update of an actor following a graph route: drop the waypoint once reached and plan
// again when it takes too long.
extern "C" void fn_800BF66C(Actor* actor) {
    Vec3 to;
    Vec3 pos;
    float radiusSq;
    if (actor->navRoute == -1) {
        return;
    }
    WaypointPos(&to, actor, &actor->wp[actor->navRoute]);
    pos.x = actor->pos.x;
    pos.y = actor->pos.y;
    pos.z = actor->pos.z;
    radiusSq = actor->radius * actor->radius;
    if (fn_800BA7FC(0x25)) {
        int i;
        for (i = actor->navRoute; i >= 0; i--) {
            Vec3 next;
            Vec3 point;
            WaypointPos(&point, actor, &actor->wp[i]);
            if (i == actor->navRoute) {
                fn_800090BC(&actor->worldPos, &point, 255, 0, 0);
                DebugDrawSphereWire(255, 0, 0, point.x, point.y, point.z, 100.0f);
            } else {
                WaypointPos(&next, actor, &actor->wp[i + 1]);
                fn_800090BC(&next, &point, 255, 255, 0);
                DebugDrawSphereWire(255, 255, 0, point.x, point.y, point.z, 100.0f);
            }
        }
    }
    if ((Vec2DistSq(&pos.x, &to.x) < radiusSq && actor->navRoute != 0) ||
        Vec2DistSq(&pos.x, &to.x) < actor->unk59c * actor->unk59c) {
        if (fn_800BBAC0(actor)) {
            if (actor->wp[actor->navRoute].kind == 2) {
                int node = GraphFindNode(gNavGraph, actor->wp[actor->navRoute].at.target->handle);
                if (node != -1) {
                    actor->navLinkA = actor->navLinkB;
                    actor->navLinkB = node;
                }
            }
            if (actor->wp[0].kind == 2) {
                NavArriveMsg msg;
                msg.to = actor->wp[0].at.target;
                msg.id = 0x3B54AE5;
                msg.from = actor->handle;
                msg.to->handler(0x40A, &msg);
            }
        }
    }
    actor->unk2d4 += actor->unk138;
    if (actor->unk2d4 > actor->unk2d8 || lbl_804D485C != 0) {
        if (actor->navRoute != 0 || actor->wp[0].kind == 2) {
            actor->unk2d4 = 0.0f;
            if (actor->goal.kind == 2) {
                GoToActor(actor, actor->goal.at.target);
            } else if (actor->goal.kind == 1) {
                GoToPos(actor, &actor->goal.at.v);
            }
        }
    }
}

// NavRouteFollow: per-frame update of an actor following the route table: drop the planned path when a route on it
// is closed, follow a moving target into its new route, drop the waypoint once reached and plan again when it takes
// too long.
extern "C" void fn_800BFD6C(Actor* actor) {
    int i;
    float radiusSq;
    if (actor->unk598 == -2 && NeoAgentIsCurrent((int)actor)) {
        if (actor->unk598 == -2) {
            if (actor->goal.kind == 1) {
                Vec3* target = &actor->goal.at.v;
                if (actor->navMode == 0) {
                    fn_800BCE68(actor, target);
                } else if (actor->navMode == 1) {
                    fn_800BDF24(actor, target);
                }
            } else {
                GoToActor(actor, actor->goal.at.target);
            }
        }
    }
    if (actor->unk598 == -1) {
        return;
    }
    int cur = actor->navCurRoute;
    int index = actor->navPathIndex;
    if (cur != -1) {
        if (!(gRouteList[cur]->flags & 1)) {
            actor->navRoute = -1;
        } else if (index != -1) {
            i = index + 1;
            while (actor->navPathIndex == 16 && actor->query.path[actor->navPathIndex] != -1) {
                if (!(gRouteList[actor->query.path[i]]->flags & 1)) {
                    NavReplanGoal(actor);
                }
            }
        }
    }
    if (actor->navRoute == -2) {
        return;
    }
    if (actor->unk598 == -3) {
        Vec3 to;
        Vec3 pos;
        WaypointPos(&to, actor, &actor->wp[actor->navRoute]);
        pos.x = actor->pos.x;
        pos.y = actor->pos.y;
        pos.z = actor->pos.z;
        radiusSq = actor->radius * actor->radius;
        if (actor->wp[0].kind == 2) {
            Vec3 target;
            target.x = actor->wp[0].at.target->pos.x;
            target.y = actor->wp[0].at.target->pos.y;
            target.z = actor->wp[0].at.target->pos.z;
            if (NeoAgentIsCurrent((int)actor)) {
                if (actor->navGoalRoute != RouteScan(&target) && NeoAgentIsCurrent((int)actor)) {
                    GoToActor(actor, actor->wp[0].at.target);
                }
            }
        }
        if ((Vec2DistSq(&pos.x, &to.x) < radiusSq && actor->navRoute != 0) ||
            Vec2DistSq(&pos.x, &to.x) < actor->unk59c * actor->unk59c) {
            if (fn_800BBAC0(actor)) {
                if (actor->wp[0].kind == 2) {
                    NavArriveMsg msg;
                    msg.to = actor->wp[0].at.target;
                    msg.from = actor->handle;
                    msg.id = 0x3B54AE5;
                    msg.to->handler(0x40A, &msg);
                }
            }
        }
    }
    actor->unk2d4 += actor->unk138;
    if (actor->unk2d4 > actor->unk2d8 || lbl_804D485C != 0) {
        if (NeoAgentIsCurrent((int)actor)) {
            if (actor->navRoute != 0 || actor->wp[0].kind == 2) {
                actor->unk2d4 = 0.0f;
                if (actor->goal.kind == 2) {
                    actor->unk598 = -2;
                    GoToActor(actor, actor->goal.at.target);
                } else if (actor->goal.kind == 1) {
                    actor->unk598 = -2;
                    GoToPos(actor, &actor->goal.at.v);
                }
            }
        }
    }
}

// The path list helpers below are repeated blocks of fn_800C045C (free three times, insert and duplicate test twice);
// the dead branch retail keeps after their early exits is an inlined return.
static inline void PathNodeFree(PathNode* node) {
    BitClear(gPathNodeBits, node - gPathNodes);
}

static inline void PathUnlink(Path* path) {
    Path* p = lbl_804D4858;
    if (path == p) {
        lbl_804D4858 = p->next;
        return;
    }
    while (p != 0 && p->next != path) {
        p = p->next;
    }
    if (p != 0) {
        p->next = path->next;
    }
}

static inline void PathFree(Path* path) {
    PathNode* node;
    Path* p;
    for (node = path->head; node != 0; node = node->next) {
        PathNodeFree(node);
    }
    p = lbl_804D4858;
    if (p == path) {
        lbl_804D4858 = path->next;
        BitClear(gPathBits, path - gPaths);
        return;
    }
    while (p != 0 && p->next != path) {
        p = p->next;
    }
    if (p != 0) {
        p->next = path->next;
    }
    BitClear(gPathBits, path - gPaths);
}

// Keep the list sorted by length.
static inline void PathInsert(Path* path) {
    Path* p = lbl_804D4858;
    if (p == 0) {
        lbl_804D4858 = path;
        return;
    }
    if (path->length < p->length) {
        path->next = p;
        lbl_804D4858 = path;
        return;
    }
    while (p->next != 0 && p->next->length < path->length) {
        p = p->next;
    }
    path->next = p->next;
    p->next = path;
}

// 1 when the path already goes round the same edge the same way at another node.
static inline int PathHasEdge(Path* path, PathNode* node) {
    PathNode* n;
    for (n = path->head; n != 0; n = n->next) {
        if (n->wp.leg == node->wp.leg && n->wp.edge == node->wp.edge && n->wp.dir == node->wp.dir && node != n) {
            return 1;
        }
    }
    return 0;
}

// Plan the actor's waypoints from one position to another inside its route: start with the straight line and, where
// it hits an edge of the route's outlines, try both ways round (shortest path first), then drop the points that are
// not needed. `to` is moved off the walls first.
extern "C" void fn_800C045C(Actor* actor, Vec3* from, Vec3* to) {
    Vec3 a;
    Vec3 b;
    Vec3 push;
    float t;
    int leg;
    int edge;
    Path* copy;
    RouteInfo* route;
    Path* path;
    PathNode* node;
    int i;

    ScratchAReset();
    gPathNodes = (PathNode*)ScratchAAlloc(0x40000);
    route = gRouteList[actor->navCurRoute];
    b.x = to->x;
    b.y = to->y;
    b.z = to->z;
    b.x += 1.0f;
    i = 0;
    while ((fn_800C30FC(route, 0, 0, to, &b, &t, &leg, &edge, actor->radius) != 0 ||
            fn_800C30FC(route, 0, 0, &b, to, &t, &leg, &edge, actor->radius) != 0) &&
           i < 3) {
        Vec3* n = &route->legs[leg].normals[edge];
        Vec3* v0;
        Vec3* v1;
        float x0, y0, z0;
        float dx, dy, dz;
        float x, y, z;
        float wx, wy, wz;
        float s;
        push.x = n->x;
        push.y = n->y;
        push.z = n->z;
        v0 = &route->verts[route->legs[leg].verts[edge]];
        v1 = &route->verts[route->legs[leg].verts[(edge + 1 + route->legs[leg].count) % route->legs[leg].count]];
        x0 = v0->x;
        y0 = v0->y;
        z0 = v0->z;
        dx = v1->x;
        dy = v1->y;
        dz = v1->z;
        dx -= x0;
        dy -= y0;
        dz -= z0;
        wx = to->x - x0;
        wy = to->y - y0;
        wz = to->z - z0;
        s = (wx * dx + wy * dy + wz * dz) / (dx * dx + dy * dy + dz * dz);
        dx *= s;
        dy *= s;
        dz *= s;
        fn_800E1098(&push, &push, 1.5f * actor->radius);
        x = dx + x0;
        y = dy + y0;
        z = dz + z0;
        to->x = x + push.x;
        to->y = y + push.y;
        to->z = z + push.z;
        b.x = to->x;
        b.y = to->y;
        b.z = to->z;
        b.x += 1.0f;
        i++;
    }
    if (i == 3) {
        actor->navRoute = -1;
        actor->unk598 = -1;
        return;
    }

    fn_800C2514(from, to);
    while ((path = lbl_804D4858) != 0 && path->done != 1) {
        int leftOk;
        int rightOk;
        Path* cur;
        PathNode* at;
        PathNode* left;
        PathNode* right;
        int bit;
        if (path->frontTries == 2 && path->backTries == 2) {
            PathFree(path);
            continue;
        }
        if (path->dir > 0 && path->frontTries == 2) {
            path->dir *= -1;
        } else if (path->dir < 0 && path->backTries == 2) {
            path->dir *= -1;
        }
        if (lbl_804D4858->dir > 0) {
            WaypointPos(&a, actor, &lbl_804D4858->front->wp);
            WaypointPos(&b, actor, &lbl_804D4858->front->next->wp);
            node = lbl_804D4858->front;
        } else {
            WaypointPos(&a, actor, &lbl_804D4858->back->wp);
            WaypointPos(&b, actor, &lbl_804D4858->back->prev->wp);
            node = lbl_804D4858->back;
        }
        if (fn_800BA7FC(0x27)) {
            PathNode* n;
            DebugPrintf("Active Search: %d\n", lbl_804D4858 - gPaths);
            for (n = lbl_804D4858->head; n != 0; n = n->next) {
                DebugPrintf("Nav Info: %d %d %d\n", n->wp.leg, n->wp.edge, n->wp.dir);
                DebugPrintf("Nav Point: %.5f %.5f %.5f\n", n->wp.at.v.x, n->wp.at.v.y, n->wp.at.v.z);
            }
            DebugPrintf("-----------------------------\n");
        }
        if (fn_800C30FC(route, 0, 0, &a, &b, &t, &leg, &edge, actor->radius) != 0) {
            if (leg == node->wp.leg && (edge == node->wp.edge || edge == node->wp.edge0)) {
                // The same edge again: go on to the next one, and give up on this end after two.
                if (lbl_804D4858->dir > 0) {
                    if (lbl_804D4858->frontTries == 2) {
                        lbl_804D4858->dir *= -1;
                        continue;
                    } else if (lbl_804D4858->frontTries == 1) {
                        edge = (edge + node->wp.dir + route->legs[leg].count) % route->legs[leg].count;
                        lbl_804D4858->frontTries++;
                    } else {
                        lbl_804D4858->frontTries = 1;
                        lbl_804D4858->dir *= -1;
                        continue;
                    }
                } else {
                    if (lbl_804D4858->backTries == 2) {
                        lbl_804D4858->dir *= -1;
                        continue;
                    } else if (lbl_804D4858->backTries == 1) {
                        edge = (edge + node->wp.dir + route->legs[leg].count) % route->legs[leg].count;
                        lbl_804D4858->backTries++;
                    } else {
                        lbl_804D4858->backTries = 1;
                        lbl_804D4858->dir *= -1;
                        continue;
                    }
                }
            } else if (lbl_804D4858->dir > 0) {
                lbl_804D4858->frontTries = 0;
            } else {
                lbl_804D4858->backTries = 0;
            }

            // Split: this path takes the edge one way round, a copy of it the other way.
            copy = 0;
            leftOk = 1;
            rightOk = 1;
            cur = lbl_804D4858;
            if (fn_800C2254(&copy, lbl_804D4858) == 0) {
                actor->navRoute = -1;
                actor->unk598 = -1;
                return;
            }
            bit = BitsetFirstClear(gPathNodeBits, kMaxPathNodes / 32 + 1, kMaxPathNodes);
            if (bit == -1) {
                actor->navRoute = -1;
                actor->unk598 = -1;
                return;
            }
            gPathNodeBits[bit / 32] |= 1 << (bit & 31);
            left = &gPathNodes[bit];
            bit = BitsetFirstClear(gPathNodeBits, kMaxPathNodes / 32 + 1, kMaxPathNodes);
            if (bit == -1) {
                actor->navRoute = -1;
                actor->unk598 = -1;
                return;
            }
            gPathNodeBits[bit / 32] |= 1 << (bit & 31);
            right = &gPathNodes[bit];
            left->blocked = 0;
            left->wp.leg = leg;
            left->wp.edge = edge;
            left->wp.edge0 = edge;
            left->wp.dir = -1;
            right->blocked = 0;
            right->wp.leg = leg;
            right->wp.edge = edge;
            right->wp.edge0 = edge;
            right->wp.dir = 1;
            if (fn_800C2000(actor, route, left, &a) == 0) {
                leftOk = 0;
            }
            if (fn_800C2000(actor, route, right, &a) == 0) {
                rightOk = 0;
            }
            if (lbl_804D4858->dir > 0) {
                at = copy->front;
            } else {
                at = copy->back;
            }
            if (leftOk) {
                fn_800C1AD8(actor, cur, left, node, lbl_804D4858->dir);
            } else {
                PathNodeFree(left);
            }
            if (rightOk) {
                fn_800C1AD8(actor, copy, right, at, lbl_804D4858->dir);
            } else {
                PathNodeFree(right);
            }
            if (PathHasEdge(cur, left)) {
                leftOk = 0;
            }
            if (PathHasEdge(copy, right)) {
                rightOk = 0;
            }
            PathUnlink(cur);
            if (leftOk) {
                cur->count++;
                PathInsert(cur);
            } else {
                PathFree(cur);
            }
            if (rightOk) {
                copy->count++;
                PathInsert(copy);
            } else {
                PathFree(copy);
            }
        } else if (lbl_804D4858->dir > 0) {
            // Free way: move on to the next node of this end that is not checked yet, done when the ends meet.
            node->blocked |= 1;
            for (; node != 0; node = node->next) {
                if (node == lbl_804D4858->back) {
                    lbl_804D4858->done = 1;
                    break;
                }
                if ((node->blocked & 1) == 0) {
                    lbl_804D4858->front = node;
                    break;
                }
            }
        } else {
            node->blocked |= 2;
            for (; node->prev != 0; node = node->prev) {
                if (node == lbl_804D4858->front) {
                    lbl_804D4858->done = 1;
                    break;
                }
                if ((node->blocked & 2) == 0) {
                    lbl_804D4858->back = node;
                    break;
                }
            }
        }
    }

    if (path != 0) {
        PathNode* n;
        // Drop every point whose neighbours can see each other.
        n = path->head;
        while (n->next->next != 0) {
            WaypointPos(&a, actor, &n->wp);
            WaypointPos(&b, actor, &n->next->next->wp);
            if (fn_800C30FC(route, 0, 0, &a, &b, &t, &leg, &edge, actor->radius) == 0) {
                lbl_804D4858->count--;
                PathNodeFree(n->next);
                n->next->next->prev = n;
                n->next = n->next->next;
                n = lbl_804D4858->head;
            } else {
                n = n->next;
            }
        }
        // The waypoints are stored last one first; wp[0] is the target itself.
        n = lbl_804D4858->head->next;
        while (n->next != 0) {
            n = n->next;
        }
        actor->navRoute = lbl_804D4858->count - 2;
        n = n->prev;
        for (i = 1; n->prev != 0; i++) {
            actor->wp[i] = n->wp;
            n = n->prev;
        }
        actor->unk598 = -3;
    } else {
        actor->navRoute = -1;
        actor->unk598 = -1;
    }
}

// NavPathInsert: link a node into a path next to `at` (after it when dir > 0, before it otherwise) and update the
// path's length.
extern "C" int fn_800C1AD8(Actor* actor, Path* path, PathNode* node, PathNode* at, int dir) {
    Vec3 d;
    Vec3 atPos;
    Vec3 otherPos;
    Vec3 nodePos;
    PathNode* other = dir > 0 ? at->next : at->prev;
    WaypointPos(&atPos, actor, &at->wp);
    WaypointPos(&otherPos, actor, &other->wp);
    WaypointPos(&nodePos, actor, &node->wp);
    d.x = atPos.x - otherPos.x;
    d.y = atPos.y - otherPos.y;
    d.z = atPos.z - otherPos.z;
    path->length -= fn_800E1020(&d);
    d.x = atPos.x - nodePos.x;
    d.y = atPos.y - nodePos.y;
    d.z = atPos.z - nodePos.z;
    path->length += fn_800E1020(&d);
    d.x = nodePos.x - otherPos.x;
    d.y = nodePos.y - otherPos.y;
    d.z = nodePos.z - otherPos.z;
    path->length += fn_800E1020(&d);
    if (dir > 0) {
        node->prev = at;
        node->next = at->next;
        at->next->prev = node;
        at->next = node;
    } else {
        node->next = at;
        node->prev = at->prev;
        at->prev->next = node;
        at->prev = node;
    }
    return 1;
}

// NavPlacePoint: the point that goes round the node's edge. When it is off the routes or walled in, the edge is moved
// on; 0 when there is no edge left.
extern "C" int fn_800C2000(Actor* actor, RouteInfo* route, PathNode* node, Vec3* from) {
    Vec3 p;
    Vec3 q;
    float t;
    int leg;
    int edge;
    fn_800C2E90(route, node->wp.leg, node->wp.edge, node->wp.dir, actor, &p);
    q.x = p.x;
    q.y = p.y;
    q.z = p.z;
    q.x += 1.0f;
    if (RouteScan(&p) == -1 || fn_800C30FC(route, 0, 0, &q, &p, &t, &leg, &edge, actor->radius) != 0 ||
        fn_800C30FC(route, 0, 0, &p, &q, &t, &leg, &edge, actor->radius) != 0) {
        node->wp.edge = fn_800C27D4(route, actor, node->wp.leg, node->wp.edge, node->wp.dir, from, &p);
        if (node->wp.edge == -1) {
            return 0;
        }
    }
    node->wp.kind = 1;
    node->wp.at.v.x = p.x;
    node->wp.at.v.y = p.y;
    node->wp.at.v.z = p.z;
    return 1;
}

// NavPathCopy: a copy of a path with its own nodes, 0 when a pool is full.
extern "C" int fn_800C2254(Path** out, Path* path) {
    PathNode* dst;
    PathNode* src;
    PathNode* node;
    int bit;
    *out = 0;
    bit = BitsetFirstClear(gPathBits, kMaxPaths / 32 + 1, kMaxPaths);
    if (bit == -1) {
        return 0;
    }
    gPathBits[bit / 32] |= 1 << (bit & 31);
    *out = &gPaths[bit];
    bit = BitsetFirstClear(gPathNodeBits, kMaxPathNodes / 32 + 1, kMaxPathNodes);
    if (bit == -1) {
        return 0;
    }
    gPathNodeBits[bit / 32] |= 1 << (bit & 31);
    node = &gPathNodes[bit];
    dst = node;
    (*out)->done = path->done;
    (*out)->length = path->length;
    (*out)->next = 0;
    (*out)->count = path->count;
    (*out)->frontTries = path->frontTries;
    (*out)->backTries = path->backTries;
    (*out)->dir = path->dir;
    (*out)->head = node;
    (*out)->head->wp = path->head->wp;
    (*out)->head->blocked = path->head->blocked;
    (*out)->head->prev = 0;
    src = path->head->next;
    if (path->head == path->front) {
        (*out)->front = (*out)->head;
    }
    for (; src != 0; src = src->next) {
        bit = BitsetFirstClear(gPathNodeBits, kMaxPathNodes / 32 + 1, kMaxPathNodes);
        if (bit == -1) {
            return 0;
        }
        gPathNodeBits[bit / 32] |= 1 << (bit & 31);
        node = &gPathNodes[bit];
        node->wp = src->wp;
        node->blocked = src->blocked;
        node->prev = dst;
        node->next = 0;
        dst->next = node;
        if (src == path->front) {
            (*out)->front = node;
        }
        if (src == path->back) {
            (*out)->back = node;
        }
        dst = dst->next;
    }
    return 1;
}

// NavPathInit: empty the path and node pools and start with the straight path between the two positions.
extern "C" void fn_800C2514(Vec3* from, Vec3* to) {
    Vec3 d;
    Vec3* v;
    int i;
    for (i = 0; i < kMaxPaths / 32 + 1; i++) {
        gPathBits[i] = 0;
    }
    for (i = 0; i < sizeof(gPathNodeBits) / sizeof(u32); i++) {
        gPathNodeBits[i] = 0;
    }
    gPathNodes[0].prev = 0;
    gPathNodes[0].next = &gPathNodes[1];
    gPathNodes[0].blocked = 0;
    gPathNodes[0].wp.leg = -1;
    gPathNodes[0].wp.edge = -1;
    gPathNodes[0].wp.edge0 = -1;
    gPathNodes[0].wp.dir = -1;
    gPathNodes[0].wp.kind = 1;
    v = &gPathNodes[0].wp.at.v;
    v->x = from->x;
    v->y = from->y;
    v->z = from->z;
    gPathNodes[1].prev = &gPathNodes[0];
    gPathNodes[1].next = 0;
    gPathNodes[1].blocked = 1;
    gPathNodes[1].wp.leg = -1;
    gPathNodes[1].wp.edge = -1;
    gPathNodes[1].wp.edge0 = -1;
    gPathNodes[1].wp.dir = -1;
    gPathNodes[1].wp.kind = 1;
    v = &gPathNodes[1].wp.at.v;
    v->x = to->x;
    v->y = to->y;
    v->z = to->z;
    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    gPaths[0].head = gPathNodes;
    gPaths[0].next = 0;
    gPaths[0].done = 0;
    gPaths[0].length = fn_800E1020(&d);
    lbl_804D4858 = &gPaths[0];
    lbl_804D4858->count = 2;
    lbl_804D4858->front = &gPathNodes[0];
    lbl_804D4858->back = &gPathNodes[1];
    lbl_804D4858->frontTries = 0;
    lbl_804D4858->backTries = 0;
    lbl_804D4858->dir = 1;
    // Both end nodes are taken. A loop: retail keeps the address of the node bits in a register.
    for (i = 0; i < 2; i++) {
        gPathNodeBits[i / 32] |= 1 << (i & 31);
    }
    gPathBits[0] |= 1;
}

#define NAV_MIN(a, b) ((a) < (b) ? (a) : (b))
#define NAV_MAX(a, b) ((a) > (b) ? (a) : (b))
#define NAV_ABS(x) ((x) < 0.0f ? -(x) : (x))

// NavNextEdge: step round the leg's outline from `edge` until the point that goes round an edge is on a route and
// can be walked to; -1 when the walk comes back to the start.
extern "C" int fn_800C27D4(RouteInfo* route, Actor* actor, int leg, int edge, int dir, Vec3* from, Vec3* out) {
    float t;
    int hitLeg;
    int hitEdge;
    int e;
    RouteLeg* legs = route->legs;
    for (e = (edge + dir + legs[leg].count) % legs[leg].count; e != edge;
         e = (e + dir + legs[leg].count) % legs[leg].count) {
        RouteLink* other = 0;
        fn_800C2E90(route, leg, e, dir, actor, out);
        if (RouteScan(out) != -1) {
            RouteLink* own = actor->navPathIndex != -1 ? (RouteLink*)actor->query.pathArgs[actor->navPathIndex] : 0;
            int owner;
            if (NavQueryName(&owner, actor->handle, 0x1C1A4CC9) != 0 && owner != -1 &&
                (int)((u32)owner >> 24) == 0x13) {
                MsgResult info;
                if (SendMsg(owner, 0x400, &info) != 0 && info.p != 0 && ((Actor*)info.p)->navPathIndex != -1) {
                    other = (RouteLink*)((Actor*)info.p)->query.pathArgs[((Actor*)info.p)->navPathIndex];
                }
            }
            if (fn_800C30FC(route, own, other, from, out, &t, &hitLeg, &hitEdge, actor->radius) == 0 &&
                fn_800C30FC(route, own, other, out, from, &t, &hitLeg, &hitEdge, actor->radius) == 0) {
                return e;
            }
            if (hitLeg != leg) {
                return e;
            }
        }
    }
    return -1;
}

// Plucker coordinates of the line from a to b.
static inline void NavPlucker(float* l, const Vec3* a, const Vec3* b) {
    l[0] = a->x * b->y - b->x * a->y;
    l[1] = a->x * b->z - b->x * a->z;
    l[2] = a->x - b->x;
    l[3] = a->y * b->z - b->y * a->z;
    l[4] = a->z - b->z;
    l[5] = b->y - a->y;
}

// Which way one line passes the other (their permuted inner product).
static inline float NavPluckerSide(const float* a, const float* b) {
    return a[0] * b[4] + a[1] * b[5] + a[2] * b[3] + a[3] * b[2] + a[4] * b[0] + a[5] * b[1];
}

// NavFloorUnder: whether the route has a triangle below the position, and that triangle's mean height.
extern "C" int fn_800C2B0C(Vec3* pos, RouteInfo* route, float* outDist) {
    Vec3 to;
    float ray[6];
    int i;
    to.x = pos->x;
    to.y = pos->y;
    to.z = pos->z - 32767.0f;
    NavPlucker(ray, pos, &to);
    for (i = 0; i < route->triCount; i++) {
        Vec3* v0 = &route->verts[route->tris[i].v[0]];
        Vec3* v1 = &route->verts[route->tris[i].v[1]];
        Vec3* v2 = &route->verts[route->tris[i].v[2]];
        float e0[6];
        float e1[6];
        float e2[6];
        float s0;
        float s1;
        float s2;
        NavPlucker(e0, v0, v1);
        NavPlucker(e1, v1, v2);
        NavPlucker(e2, v2, v0);
        s0 = NavPluckerSide(ray, e0);
        if (NAV_ABS(s0) < 0.01f) {
            s0 = 0.0f;
        }
        s1 = NavPluckerSide(ray, e1);
        if (NAV_ABS(s1) < 0.01f) {
            s1 = 0.0f;
        }
        s2 = NavPluckerSide(ray, e2);
        if (NAV_ABS(s2) < 0.01f) {
            s2 = 0.0f;
        }
        if (NAV_ABS(s0) < 0.01f || NAV_ABS(s1) < 0.01f || NAV_ABS(s2) < 0.01f ||
            (s0 < 0.0f && s1 < 0.0f && s2 < 0.0f) || (s0 > 0.0f && s1 > 0.0f && s2 > 0.0f)) {
            if (NAV_MIN(v0->z, NAV_MIN(v1->z, v2->z)) < pos->z) {
                *outDist = (v0->z + v1->z + v2->z) / 3.0f;
                return 1;
            }
        }
    }
    return 0;
}

// C stand-in for the approved FastSqrt asm block (ps_rsqrte/ps_res, u_800E0CB8.cpp), which may only be used once
// the whole unit matches.
inline float NavSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = (float)__fres((float)__frsqrte(x));
    }
    return r;
}

// Max and min as functions: retail loads the right operand first here (arguments are evaluated right to left).
static inline float NavLarger(float a, float b) {
    return a > b ? a : b;
}
static inline int NavSmaller(int a, int b) {
    return a < b ? a : b;
}

// NavCornerPoint: the point that goes round one end of an edge (the first vertex when going backwards, else the
// second): pushed out past the end of the edge and away from it by 1.5 times the walker's size.
extern "C" void fn_800C2E90(RouteInfo* route, int leg, int edge, int dir, Actor* actor, Vec3* out) {
    Vec3 d;
    Vec3 n;
    Vec3* p;
    Vec3* v0 = &route->verts[route->legs[leg].verts[edge]];
    Vec3* v1 = &route->verts[route->legs[leg].verts[(edge + 1) % route->legs[leg].count]];
    d.x = v1->x - v0->x;
    d.y = v1->y - v0->y;
    d.z = 0.0f;
    if (dir == -1) {
        fn_800E1098(&d, &d, -(1.5f * NavLarger(actor->unk59c, actor->radius)));
        out->x = v0->x;
        out->y = v0->y;
        out->z = v0->z;
        out->z = v0->z - NavSmaller(actor->box.min[2], -10);
    } else {
        fn_800E1098(&d, &d, 1.5f * NavLarger(actor->unk59c, actor->radius));
        out->x = v1->x;
        out->y = v1->y;
        out->z = v1->z;
        out->z = v1->z - NavSmaller(actor->box.min[2], -10);
    }
    p = &route->legs[leg].normals[edge];
    n.x = p->x;
    n.y = p->y;
    n.z = p->z;
    fn_800E1098(&n, &n, 1.5f * NavLarger(actor->unk59c, actor->radius));
    out->x += d.x;
    out->y += d.y;
    out->z += d.z;
    out->x += n.x;
    out->y += n.y;
    out->z += n.z;
}

// Sweep a circle from one position to another against the outlines of a route (in the xy plane). Reports the first
// edge hit and how far along the move (0..1) it is; the edges two links lead through can be left out.
extern "C" int fn_800C30FC(RouteInfo* route, RouteLink* skipA, RouteLink* skipB, Vec3* from, Vec3* to, float* outT,
                           int* outLeg, int* outEdge, float radius) {
    Vec3 dir;
    Vec3 a;
    Vec3 b;
    float radiusSq;
    float minX;
    float maxX;
    float minY;
    float maxY;
    int i;
    int e;

    a.x = from->x;
    a.y = from->y;
    a.z = from->z;
    b.x = to->x;
    b.y = to->y;
    b.z = to->z;
    a.z = 0.0f;
    b.z = 0.0f;
    dir.x = b.x - a.x;
    dir.y = b.y - a.y;
    dir.z = b.z - a.z;
    dir.z = 0.0f;
    minX = NAV_MIN(a.x, b.x) - radius;
    maxX = radius + NAV_MAX(a.x, b.x);
    minY = NAV_MIN(a.y, b.y) - radius;
    maxY = radius + NAV_MAX(a.y, b.y);
    radiusSq = radius * radius;
    *outT = 1.1f;

    for (i = 0; i < route->legCount; i++) {
        if (minX > route->legs[i].maxX || minY > route->legs[i].maxY || maxX < route->legs[i].minX ||
            maxY < route->legs[i].minY) {
            continue;
        }
        if (fn_800BA7FC(0x28)) {
            // Debug view: a circle at both ends and the line between them.
            int angle;
            for (angle = 0; angle < 360; angle += 10) {
                Vec3 p;
                Vec3 q;
                p = a;
                q = a;
                p.x += (int)(radius * fn_800A1394((float)angle));
                p.y += (int)(radius * fn_800A1418((float)angle));
                q.x += (int)(radius * fn_800A1394(15.0f + (float)angle));
                q.y += (int)(radius * fn_800A1418(15.0f + (float)angle));
                fn_800090BC(&p, &q, 255, 0, 255);
                p = b;
                q = b;
                p.x += (int)(radius * fn_800A1394((float)angle));
                p.y += (int)(radius * fn_800A1418((float)angle));
                q.x += (int)(radius * fn_800A1394(15.0f + (float)angle));
                q.y += (int)(radius * fn_800A1418(15.0f + (float)angle));
                fn_800090BC(&p, &q, 255, 0, 255);
                fn_800090BC(&a, &b, 255, 0, 255);
            }
        }
        for (e = 0; e < route->legs[i].count; e++) {
            Vec3* v0;
            Vec3* v1;
            Vec3* n;
            RouteLeg* l;
            float ax, bx, ay, by;
            float ex, ey, ez;
            float wx, wy, wz;
            float cx, cy, cz;
            float s, t, u, det;
            float distSq;
            if (skipA != 0 && skipA->leg == i && skipA->edge == e) {
                continue;
            }
            if (skipB != 0 && skipB->leg == i && skipB->edge == e) {
                continue;
            }
            l = &route->legs[i];
            ax = route->verts[l->verts[e]].x;
            ay = route->verts[l->verts[e]].y;
            bx = route->verts[l->verts[(e + 1) % l->count]].x;
            by = route->verts[l->verts[(e + 1) % l->count]].y;
            if (minX > ax && minX > bx) {
                continue;
            }
            if (minY > ay && minY > by) {
                continue;
            }
            if (maxX < ax && maxX < bx) {
                continue;
            }
            if (maxY < ay && maxY < by) {
                continue;
            }
            v0 = &route->verts[l->verts[e]];
            v1 = &route->verts[l->verts[(e + 1) % l->count]];
            n = &route->legs[i].normals[e];
            ex = v1->x - v0->x;
            ey = v1->y - v0->y;
            ez = v1->z - v0->z;
            wx = a.x - v0->x;
            wy = a.y - v0->y;
            wz = 0.0f;
            // Only edges in front of the start that the move heads into.
            if (wx * n->x + wy * n->y + wz * n->z < 0.0f) {
                continue;
            }
            if (dir.x * n->x + dir.y * n->y + dir.z * n->z > 0.0f) {
                continue;
            }
            // Already touching the edge?
            s = (ex * wx + ey * wy + ez * wz) / (ex * ex + ey * ey + ez * ez);
            s = NAV_MAX(0.0f, s);
            s = NAV_MIN(1.0f, s);
            cx = ex * s;
            cy = ey * s;
            cx += v0->x;
            cy += v0->y;
            cx -= a.x;
            cy -= a.y;
            cz = 0.0f;
            distSq = cx * cx + cy * cy + cz * cz;
            if (distSq < radiusSq) {
                *outT = 0.0f;
                *outLeg = i;
                *outEdge = e;
                return 1;
            }
            // Cross the move with the edge pushed out by the radius.
            wx = n->x * radius;
            wy = n->y * radius;
            wx = v0->x + wx;
            wy = v0->y + wy;
            wx -= a.x;
            wy -= a.y;
            det = ex * dir.y - ey * dir.x;
            u = (dir.x * wy - dir.y * wx) / det;
            s = (ex * wy - ey * wx) / det;
            if (u >= 0.0f && u <= 1.0f && s >= 0.0f && s <= 1.0f) {
                if (s < *outT) {
                    *outT = s;
                    *outLeg = i;
                    *outEdge = e;
                }
            } else if (u < 0.0f) {
                // Past the start of the edge: the corner itself.
                wx = v0->x - a.x;
                wy = v0->y - a.y;
                wz = 0.0f;
                s = (wx * dir.x + wy * dir.y + wz * dir.z) / (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                cx = dir.x * s;
                cy = dir.y * s;
                cx += a.x;
                cy += a.y;
                cx -= v0->x;
                cy -= v0->y;
                cz = 0.0f;
                distSq = cx * cx + cy * cy + cz * cz;
                if (distSq > radiusSq) {
                    continue;
                }
                t = s - NavSqrt(radiusSq - distSq) / fn_800E1020(&dir);
                if (t >= 0.0f && t <= 1.0f && t < *outT) {
                    *outT = t;
                    *outLeg = i;
                    *outEdge = e;
                }
            } else if (u > 1.0f) {
                wx = v1->x - a.x;
                wy = v1->y - a.y;
                wz = 0.0f;
                s = (wx * dir.x + wy * dir.y + wz * dir.z) / (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                cx = dir.x * s;
                cy = dir.y * s;
                cx += a.x;
                cy += a.y;
                cx -= v1->x;
                cy -= v1->y;
                cz = 0.0f;
                distSq = cx * cx + cy * cy + cz * cz;
                if (distSq > radiusSq) {
                    continue;
                }
                t = s - NavSqrt(radiusSq - distSq) / fn_800E1020(&dir);
                if (t >= 0.0f && t <= 1.0f && t < *outT) {
                    *outT = t;
                    *outLeg = i;
                    *outEdge = e;
                }
            }
        }
    }
    return *outT <= 1.0f;
}

// Retail repeats this block three times (twice in fn_800C3AD0, once in fn_800C3F3C), each time with the constant as the
// second factor, as it comes out of an inline's parameter.
static inline void NavScale(Vec3* out, const Vec3* v, float scale) {
    out->x = v->x * scale;
    out->y = v->y * scale;
    out->z = v->z * scale;
}

// The middle of the edge a link leads through, moved back from it by 1.5 times the walker's size.
static inline void NavLinkSide(Actor* actor, RouteLink* link, Vec3* out) {
    if (actor != 0 && link != 0 && out != 0) {
        RouteInfo* route = gRouteList[link->route];
        int edge = link->edge;
        Vec3* normal = &route->legs[link->leg].normals[edge];
        Vec3* v0 = &route->verts[route->legs[link->leg].verts[edge]];
        Vec3* v1 = &route->verts[route->legs[link->leg].verts[(edge + 1) % route->legs[link->leg].count]];
        float scale;
        Vec3 n;
        n.x = normal->x;
        n.y = normal->y;
        n.z = normal->z;
        Vec3 sum;
        sum.x = v0->x;
        sum.y = v0->y;
        sum.z = v0->z;
        sum.x += v1->x;
        sum.y += v1->y;
        sum.z += v1->z;
        NavScale(out, &sum, 0.5f);
        scale = -(1.5f * NavLarger(actor->unk59c, actor->radius));
        n.x *= scale;
        n.y *= scale;
        n.z *= scale;
        out->x += n.x;
        out->y += n.y;
        out->z += n.z;
    }
}

// The middle of the edge a link leads through.
static inline void NavLinkMiddle(Actor* actor, RouteLink* link, Vec3* out) {
    if (actor != 0 && link != 0 && out != 0) {
        RouteInfo* route = gRouteList[link->route];
        int edge = link->edge;
        Vec3* v1;
        Vec3* v0 = &route->verts[route->legs[link->leg].verts[edge]];
        v1 = &route->verts[route->legs[link->leg].verts[(edge + 1) % route->legs[link->leg].count]];
        Vec3 sum;
        sum.x = v0->x;
        sum.y = v0->y;
        sum.z = v0->z;
        sum.x += v1->x;
        sum.y += v1->y;
        sum.z += v1->z;
        NavScale(out, &sum, 0.5f);
    }
}

// NavRouteEstimate: estimate callback of the route graph search: a route whose flag 2 is set (its answer to the query
// 0x5E79B514, see NavRouteMsg) is not to be entered.
extern "C" float fn_800C3A10(int from, int to, int arg, void* ctx, SearchState* state) {
    int value = 0x12000000 | (from & 0xFFFFFF); // the route's handle, then its answer
    if (from != to) {
        if (NavQueryName(&value, value, 0x5E79B514) != 0 && value == 1) {
            return 1e9f;
        }
    }
    return 0.0f;
}

// NavRouteLinkCost: cost callback of the route graph search: the distance from where the route is entered to the
// middle of the next edge, up to six times as much the fuller the route is; a full route is refused.
extern "C" float fn_800C3AD0(int from, int to, int arg, void* ctx, SearchState* state) {
    Vec3 d;
    Vec3 end;
    Vec3 start;
    float used;
    Actor* actor = (Actor*)ctx;
    if (state == 0 || state->link == 0) {
        start.x = actor->worldPos.x;
        start.y = actor->worldPos.y;
        start.z = actor->worldPos.z;
    } else {
        NavLinkSide(actor, (RouteLink*)state->link->arg, &start);
    }
    if (!RouteMemberAdd(to, actor)) {
        return 1e9f;
    }
    used = (float)RouteBlockUsed(to) / (float)gRouteBlocks[to].count;
    RouteMemberRemove(to, actor);
    NavLinkMiddle(actor, (RouteLink*)arg, &end);
    d.x = end.x - start.x;
    d.y = end.y - start.y;
    d.z = end.z - start.z;
    float length = fn_800E1020(&d);
    return length * (5.0f * used + 1.0f);
}

// NavLinkSides: the middle of the edge a link leads through, moved off it along the normal by 1.5 times the walker's
// size: `farSide` back from it, `nearSide` the other way.
extern "C" int fn_800C3F3C(Actor* actor, RouteLink* link, Vec3* nearSide, Vec3* farSide) {
    if (actor == 0 || link == 0 || farSide == 0) {
        return 0;
    }
    RouteInfo* route = gRouteList[link->route];
    int edge = link->edge;
    Vec3* v0 = &route->verts[route->legs[link->leg].verts[edge]];
    Vec3* v1 = &route->verts[route->legs[link->leg].verts[(edge + 1) % route->legs[link->leg].count]];
    Vec3 sum;
    sum.x = v0->x;
    sum.y = v0->y;
    sum.z = v0->z;
    sum.x += v1->x;
    sum.y += v1->y;
    sum.z += v1->z;
    NavScale(farSide, &sum, 0.5f);
    nearSide->x = farSide->x;
    nearSide->y = farSide->y;
    nearSide->z = farSide->z;

    Vec3* normal = &route->legs[link->leg].normals[link->edge];
    Vec3 back;
    back.x = normal->x;
    back.y = normal->y;
    back.z = normal->z;
    float scale = -(1.5f * NavLarger(actor->radius, actor->unk59c));
    back.x *= scale;
    back.y *= scale;
    back.z *= scale;
    farSide->x += back.x;
    farSide->y += back.y;
    farSide->z += back.z;

    normal = &route->legs[link->leg].normals[link->edge];
    Vec3 forth;
    forth.x = normal->x;
    forth.y = normal->y;
    forth.z = normal->z;
    scale = 1.5f * NavLarger(actor->radius, actor->unk59c);
    forth.x *= scale;
    forth.y *= scale;
    forth.z *= scale;
    nearSide->x += forth.x;
    nearSide->y += forth.y;
    nearSide->z += forth.z;
    return 1;
}

static inline bool NavDataHas(int left, int bytes) {
    return left > 0 && bytes != 0;
}

static inline int NavPadWords(int rest) {
    if (rest != 0) {
        rest = 4 - rest;
    }
    return rest;
}

// Step over an array of `count` words in the data, padded to a multiple of four words.
static inline void NavSkipWords(u8*& data, int& left, int count) {
    int rest = count % 4;
    data += count * sizeof(int);
    left -= count * sizeof(int);
    if (rest != 0) {
        rest = NavPadWords(rest);
        data += rest * sizeof(int);
        left -= rest * sizeof(int);
    }
}

// NavRoutesLoad: take the route records and the links between them out of the level data.
extern "C" void fn_800C411C(int kind, u8* data, int size) {
    int i;
    int j;
    NavPlacement place;
    if (kind != 0x12) {
        return;
    }
    if (data == 0) {
        return;
    }
    gRoutes = (RouteTable*)(NavDataHas(size, sizeof(RouteTable)) ? data : 0);
    size -= sizeof(RouteTable);
    data += sizeof(RouteTable);
    FileFlushBuffer(gRoutes, sizeof(RouteTable));
    if (gRoutes->version != 6) {
        gRoutes = 0;
        return;
    }
    for (i = 0; i < gRoutes->count; i++) {
        gRouteList[i] = (RouteInfo*)(NavDataHas(size, sizeof(RouteInfo)) ? data : 0);
        data += sizeof(RouteInfo);
        size -= sizeof(RouteInfo);
        gRouteList[i]->unk74 = 4;
        gRouteList[i]->flags = 0;
        FileFlushBuffer(gRouteList[i], sizeof(RouteInfo));
        gRouteList[i]->flags |= 1;
        if (gRouteList[i]->vertCount != 0) {
            gRouteList[i]->verts = (Vec3*)data;
            data += gRouteList[i]->vertCount * sizeof(Vec3);
            size -= gRouteList[i]->vertCount * sizeof(Vec3);
            FileFlushBuffer(gRouteList[i]->verts, gRouteList[i]->vertCount * sizeof(Vec3));
        } else {
            gRouteList[i]->verts = 0;
        }
        if (gRouteList[i]->triCount != 0) {
            gRouteList[i]->tris = (RouteTri*)data;
            data += gRouteList[i]->triCount * sizeof(RouteTri);
            size -= gRouteList[i]->triCount * sizeof(RouteTri);
            FileFlushBuffer(gRouteList[i]->tris, gRouteList[i]->triCount * sizeof(RouteTri));
        } else {
            gRouteList[i]->tris = 0;
        }
        if (gRouteList[i]->legCount != 0) {
            gRouteList[i]->legs = (RouteLeg*)data;
            data += gRouteList[i]->legCount * sizeof(RouteLeg);
            size -= gRouteList[i]->legCount * sizeof(RouteLeg);
            FileFlushBuffer(gRouteList[i]->legs, gRouteList[i]->legCount * sizeof(RouteLeg));
            for (j = 0; j < gRouteList[i]->legCount; j++) {
                gRouteList[i]->legs[j].verts = (int*)data;
                NavSkipWords(data, size, gRouteList[i]->legs[j].count);
                gRouteList[i]->legs[j].unk24 = (int*)data;
                NavSkipWords(data, size, gRouteList[i]->legs[j].count);
                gRouteList[i]->legs[j].normals = (Vec3*)data;
                data += gRouteList[i]->legs[j].count * sizeof(Vec3);
                size -= gRouteList[i]->legs[j].count * sizeof(Vec3);
                FileFlushBuffer(gRouteList[i]->legs[j].verts, gRouteList[i]->legs[j].count * sizeof(int));
                FileFlushBuffer(gRouteList[i]->legs[j].unk24, gRouteList[i]->legs[j].count * sizeof(int));
                FileFlushBuffer(gRouteList[i]->legs[j].normals, gRouteList[i]->legs[j].count * sizeof(Vec3));
            }
        } else {
            gRouteList[i]->legs = 0;
        }
        gRouteBlocks[i].count = gRouteList[i]->unk84;
        gRouteBlocks[i].list = (int*)VAlloc(gRouteBlocks[i].count * sizeof(int));
        for (j = 0; j < gRouteBlocks[i].count; j++) {
            gRouteBlocks[i].list[j] = -1;
        }
        fn_8009F76C(place.rot);
        ActorFn8002378C((Actor*)gRouteList[i], 0x12000000 | (i & 0xFFFFFF), &place, (ActorHandler)NavRouteEvent,
                        &gRouteList[i]->bounds, &gRouteList[i]->bounds, 0);
    }
    bool hasLinks = size > 0 && gRoutes->linkCount * sizeof(RouteLink) != 0;
    lbl_804D4850 = (RouteLink*)(hasLinks ? data : 0);
    FileFlushBuffer(lbl_804D4850, gRoutes->linkCount * sizeof(RouteLink));
    GraphAllocNodes(gNavGraphB, gRoutes->count);
    for (i = 0; i < gRoutes->linkCount; i++) {
        GraphAddLink(gNavGraphB, lbl_804D4850[i].route, lbl_804D4850[i].unk4, (int)&lbl_804D4850[i]);
    }
    lbl_804D4860 = 0;
}

// NavItemsLoad: take the item records out of the level data.
extern "C" void fn_800C451C(int kind, void* buf, int size) {
    u8* data = (u8*)buf;
    int i;
    lbl_804D486C = 0;
    lbl_804D4870 = 0;
    lbl_804D4874 = 0;
    lbl_804D4878 = 0;
    lbl_804D487C = 0;
    lbl_804D4880 = 0;
    if (kind != 0x11) {
        return;
    }
    if (buf == 0) {
        return;
    }
    gItems = (RouteTable*)(size > 0 ? data : 0);
    size -= sizeof(RouteTable);
    data += sizeof(RouteTable);
    FileFlushBuffer(gItems, sizeof(RouteTable));
    if (gItems->version != 2) {
        return;
    }
    for (i = 0; i < gItems->count; i++) {
        gRouteItems[i] = (RouteItem*)(size > 0 ? data : 0);
        data += sizeof(RouteItem);
        size -= sizeof(RouteItem);
        FileFlushBuffer(gRouteItems[i], sizeof(RouteItem));
        if (gRouteItems[i]->count != 0) {
            gRouteItems[i]->unk54 = data;
            data += gRouteItems[i]->count * 12;
            gRouteItems[i]->unk58 = data;
            data += gRouteItems[i]->count * 12;
            size -= gRouteItems[i]->count * 24;
            gRouteItems[i]->unk60 = data;
            data += (gRouteItems[i]->count - 1) * sizeof(int);
            size -= (gRouteItems[i]->count - 1) * sizeof(int);
        } else {
            gRouteItems[i]->unk54 = 0;
            gRouteItems[i]->unk58 = 0;
        }
        NavPlacement place;
        fn_8009F76C(place.rot);
        ActorFn8002378C((Actor*)gRouteItems[i], 0x11000000 | (i & 0xFFFFFF), &place, NavItemEvent, 0, 0, 0);
    }
}

static inline void NavPlaceActor(Actor* actor, const Vec3* at) {
    actor->worldPos.x = at->x;
    actor->worldPos.y = at->y;
    actor->worldPos.z = at->z;
    actor->pos.x = (int)actor->worldPos.x;
    actor->pos.y = (int)actor->worldPos.y;
    actor->pos.z = (int)actor->worldPos.z;
}

// NavMoveActor: move the actor by its velocity, sliding along the edge of its route that is in the way. Returns 0 when
// the box is blocked at the new position, 0.5 when only the slid position was blocked, 1 otherwise.
extern "C" float fn_800C4A30(Actor* actor) {
    Mtx34 m;
    RouteBounds box;
    Vec3 from;
    Vec3 to;
    Vec3 result;
    Vec3 hit;
    Vec3 move;
    float t;
    int leg;
    int edge;
    float t2;
    int leg2;
    int edge2;
    float dt;

    ActorGetMatrix(&m, actor);
    dt = actor->unk138 / 1000.0f;
    move.x = actor->velocity.x * dt;
    move.y = actor->velocity.y * dt;
    move.z = actor->velocity.z * dt;
    from.x = actor->worldPos.x;
    from.y = actor->worldPos.y;
    from.z = actor->worldPos.z;
    to.x = from.x + move.x;
    to.y = from.y + move.y;
    to.z = from.z + move.z;
    hit.x = from.x;
    hit.y = from.y;
    hit.z = from.z;
    hit.x = to.x;
    hit.y = to.y;
    hit.z = to.z;
    result.x = to.x;
    result.y = to.y;
    result.z = to.z;
    ConditionUpdateBit(actor->flags, 7, 0);
    if (fn_800BB218(actor, actor->navCurRoute, &from, &hit, actor, &t, &leg, &edge, actor->radius)) {
        ConditionUpdateBit(actor->flags, 7, 1);
        fn_800BAFF8(t, fn_800E1020(&move) * (1.0f - t), actor, &move, leg, edge, &hit);
        move.x *= t;
        move.y *= t;
        move.z *= t;
        from.x += move.x;
        from.y += move.y;
        from.z += move.z;
        to.x = from.x;
        to.y = from.y;
        to.z = from.z;
        if (fn_800BB218(actor, actor->navCurRoute, &from, &hit, actor, &t2, &leg2, &edge2, actor->radius)) {
            if (leg != leg2 || (leg == leg2 && edge != edge2)) {
                result.x = from.x;
                result.y = from.y;
                result.z = from.z;
            } else {
                result.x = hit.x;
                result.y = hit.y;
                result.z = hit.z;
            }
        } else {
            result.x = hit.x;
            result.y = hit.y;
            result.z = hit.z;
        }
    }
    // The collision check below is written out twice: retail tests its condition directly, so it was not an inline
    // function returning the result.
    {
        Mtx34 boxMtx;
        Vec3 d;
        box = actor->box;
        box.min[2] += 100;
        ActorGetMatrix(&boxMtx, actor);
        d.x = to.x - (float)actor->pos.x;
        d.y = to.y - (float)actor->pos.y;
        d.z = to.z - (float)actor->pos.z;
        fn_800A0030(&d, &boxMtx, &d);
        box.max[0] += (int)d.x;
        box.max[1] += (int)d.y;
        box.max[2] += (int)d.z;
        if (!HasCondition(actor->flags, 1) && fn_8001F45C(actor, &box, actor, 0x40000000, 0, 0)) {
            return 0.0f;
        }
    }
    NavPlaceActor(actor, &to);
    float dx = fabsf(to.x - result.x);
    float dy = fabsf(to.y - result.y);
    float dz = fabsf(to.z - result.z);
    if ((dx > 1.1920929e-7f) + (dy > 1.1920929e-7f) + (dz > 1.1920929e-7f) != 0) {
        Mtx34 boxMtx;
        Vec3 d;
        box = actor->box;
        box.min[2] += 100;
        ActorGetMatrix(&boxMtx, actor);
        d.x = result.x - (float)actor->pos.x;
        d.y = result.y - (float)actor->pos.y;
        d.z = result.z - (float)actor->pos.z;
        fn_800A0030(&d, &boxMtx, &d);
        box.max[0] += (int)d.x;
        box.max[1] += (int)d.y;
        box.max[2] += (int)d.z;
        if (!HasCondition(actor->flags, 1) && fn_8001F45C(actor, &box, actor, 0x40000000, 0, 0)) {
            return 0.5f;
        }
    }
    NavPlaceActor(actor, &result);
    return 1.0f;
}
