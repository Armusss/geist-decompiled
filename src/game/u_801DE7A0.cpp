// u_801DE7A0.cpp (0x801DE7A0-0x801E0850): trail effects (TrailCreate / TrailDestroy, the trail list classes
// with vtables .data 0x803ADD90 / 0x803ADDB0, per-frame update and draw), split from the old u_801D9A70 range.
// Boundary evidence:
// - start 0x801DE7A0: .sdata2 pool 0x804D8D28-0x804D8D60 (0.0f at 0x804D8D28 first read by fn_801DE7DC,
//   own int-to-float double 0x804D8D38); fn_801DE7A0 preloads the same texture (AssetFind 0xF2E2BEB8 /
//   0x17C7B021) that fn_801DE7DC uses, and is the trail module's load hook in fn_801E08CC.
// - .rodata 0x80348DD0-0x80348DF8, .data 0x803ADD28-0x803ADDD0, .sdata 0x804D3250-0x804D3280, .sbss
//   0x804D51F8-0x804D5220.
// - end 0x801E0850: the list classes' inline virtuals (base destructor 0x801E06F8, Commit / Append /
//   GetAlignment and the element hooks, slots of vtables 0x803ADD90 / 0x803ADDB0) are emitted last, as in the
//   Bees file. The module hooks after them are another file (u_801E0850): see there.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include <dolphin/gx.h>
#include "game/types.h"
#include "game/string.h"
#include "game/bufarray.h"
#include "game/msg.h"

#undef NULL
#define NULL 0   // C++ null for the object pointers below (the SDK headers define (void*)0)

// Trail description passed to TrailCreate (0x3C bytes; see u_802D3090.cpp).
struct Trail;

struct TrailDesc {
    Trail* trail;        // 0x00: the message handler stores the addressed trail here
    int owner;           // 0x04
    int asset;           // 0x08
    int segments;        // 0x0C
    float width;         // 0x10
    float unk14;         // 0x14
    float unk18;         // 0x18
    int unk1C;           // 0x1C
    float unk20;         // 0x20
    float unk24;         // 0x24
    float unk28;         // 0x28
    float unk2C;         // 0x2C
    int texture;         // 0x30
    unsigned char color[3]; // 0x34
    int id;              // 0x38: reply of the create message
};

// A live trail (0xA4 bytes): an actor-like object (position at +0x24, handle at +0x38, flag word at +0x4C,
// bounds at +0x50) whose points are a linked list in the node pool.
struct Trail {
    u8 pad00[0x24];
    IVec3 pos;           // 0x24: position of the newest node
    u8 pad30[0x38 - 0x30];
    u32 handle;          // 0x38
    u8 pad3C[0x4C - 0x3C];
    u32 flags;           // 0x4C: 0x20000 = runs on unscaled time
    int boundsMin[3];    // 0x50
    int boundsMax[3];    // 0x5C
    int owner;           // 0x68: -1 = being destroyed
    int asset;           // 0x6C
    u32 drawFlags;       // 0x70: fn_801DE7DC sets the low three bits
    int segments;        // 0x74: a node expires at this age
    int unk78;           // 0x78
    float width;         // 0x7C
    float unk80;         // 0x80
    float unk84;         // 0x84
    float unk88;         // 0x88
    float unk8C;         // 0x8C
    float unk90;         // 0x90
    float rise;          // 0x94: upward speed of the nodes
    short head;          // 0x98: newest node, -1 = none
    short tail;          // 0x9A: last node
    int texture;         // 0x9C
    u8 color[3];         // 0xA0
};

// The live trail list: vtables 0x803ADD90 (BufferArray<Trail*>) and 0x803ADDB0 (BufferPtrArray<Trail>); the
// base destructor 0x801E06F8 and the element hooks 0x801E0760-0x801E0850 are this file's template copies.
typedef BufferPtrArray<Trail> TrailList;

// Sizes the store exactly (the reserve the array's copy constructor does; as in u_801E3714).
static inline void ListResize(TrailList* list, u32 bytes) {
    if (list->mOwned < bytes + list->GetSpan()) {
        fn_8028B5FC(list, bytes, 1);
    }
    list->mLength = bytes;
}

// Trail segment pool node (0x34 bytes; free-list link at 0x32).
struct TrailNode {
    Vec3 pos;            // 0x00
    Vec3 unk0C;          // 0x0C
    Vec3 unk18;          // 0x18
    Vec3 dir;            // 0x24: direction from the node before it
    short age;           // 0x30
    short next;          // 0x32
};

extern TrailList* lbl_804D5200;
extern int lbl_804D5204;         // trail handle counter
extern TrailNode* lbl_804D5208;  // node pool
extern int lbl_804D520C;         // head of the pool's free list
extern Placement* lbl_804D5214;  // bone placements of the last owner asked
extern u8* lbl_804D5218;         // its bone remap table

int AssetFind(u32 group, u32 name);
void CrouchNop();
void CrouchAdvancePhases(float dt);
void CrouchInit();
void CrouchResetPhases();
void TimerModuleReset();
void TimerModuleUpdate(float dt);
void TimerModuleLoad();
void TimerModuleUnload();
extern "C" {
void fn_8000F874(int tex);
void fn_801E3AD4(void);
void fn_801E5D5C(void);
void fn_801E5D60(float dt);
void fn_801E3BBC(float dt);
void fn_801E5DD4(void);
void fn_801E3A88(void);
void fn_801E3E14(void);
void fn_801E5E44(void);
void fn_801DECA8(float dt);
void fn_8000F60C(int tex);
int fn_8000FECC(int tex);
void fn_800092CC(void);
void fn_801D8FC8(void);
void fn_8010F7EC(void);
int fn_801D89A4(int mode);
int fn_80010448(int tex, int mode);
void fn_80010330(int tex, int mode);
void fn_80105D84(int clock);
void PSVECScale(const Vec3* src, Vec3* dst, float scale);
void PSVECAdd(const Vec3* a, const Vec3* b, Vec3* out);
int SendMsg(int to, int msg, void* data);
void PSVECSubtract(const Vec3* a, const Vec3* b, Vec3* out);
float PSVECSquareMag(const Vec3* v);
}
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
void ActorFn800231A8(Actor* a);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorUnlinkOwnerObjects(Actor* a);
void ActorRelinkOwners(Actor* a);

//@@801DE7A0
// Preloads the trail texture (the same asset fn_801DE7DC draws with); the trail module's load hook.
extern "C" void fn_801DE7A0(void) {
    int tex = AssetFind(0xF2E2BEB8, 0x17C7B021);
    if (tex != -1) {
        fn_8000F874(tex);
    }
}
//@@end

extern "C" int fn_801DE990(TrailDesc* d);
extern "C" int fn_801DF840(int msg, void* data);
extern "C" void fn_801E00C0(Trail* t);

// Finds a live trail by its index (the low 24 bits of its handle). Inline: retail's found path branches to a second null test of the
// result (`bne; b` to `cmplwi r3,0`), the shape of an inlined return; written out in the caller it gives `beq`.
inline Trail* TrailFind(u32 index) {
    for (Trail** p = lbl_804D5200->Begin(); p != lbl_804D5200->End(); p++) {
        Trail* t = *p;
        if ((t->handle & 0xFFFFFF) - index == 0) {
            return t;
        }
    }
    return NULL;
}

u8 Rand(void);
extern int lbl_804D3250;        // least number of segments
extern float lbl_804D3254;
extern float lbl_804D3258;
extern float lbl_804D325C;
extern float lbl_804D3260;
extern float lbl_804D3264;
extern int lbl_804D3268;
extern int lbl_804D326C;
extern int lbl_804D3270;
extern float lbl_804D51FC;

// 0x801DE7DC: starts the standard trail for `asset` of `owner`, with a random number of extra segments.
// Returns the trail handle (retail keeps it in r3 through the search), -1 if it could not be created.
extern "C" int fn_801DE7DC(int owner, unsigned long asset) {
    TrailDesc d;
    int texture = AssetFind(0xF2E2BEB8, 0x17C7B021);

    d.owner = owner;
    d.asset = asset;
    d.segments = lbl_804D3250 + Rand();
    d.width = lbl_804D3254;
    d.unk14 = lbl_804D3258;
    d.unk20 = lbl_804D325C;
    d.unk24 = lbl_804D51FC;
    d.unk28 = lbl_804D3260;
    d.unk2C = lbl_804D3264;
    d.texture = texture;
    d.color[0] = lbl_804D3268;
    d.color[1] = lbl_804D326C;
    d.color[2] = lbl_804D3270;
    d.unk1C = 0;
    d.unk18 = 0.0f;

    int id = fn_801DE990(&d);

    if (id != -1) {
        Trail* t = TrailFind(id & 0xFFFFFF);

        t->drawFlags |= 7;
        t->unk78 = 4;
    }
    return id;
}

//@@801DE904
// Marks the trail with this handle for destruction.
void TrailDestroy(int id) {
    if (id == -1) {
        return;
    }
    Trail* t = TrailFind(id & 0xFFFFFF);
    if (t != NULL) {
        t->owner = -1;
    }
}
//@@end

//@@801DE960
int TrailCreate(TrailDesc* d) {
    d->unk1C = 0;
    d->unk18 = 0.0f;
    return fn_801DE990(d);
}
//@@end

// The next trail handle (kind 0x57). Inline: the same counter step is repeated in the message handler.
static inline int TrailNewHandle() {
    return (++lbl_804D5204 & 0xFFFFFF) | 0x57000000;
}

// Allocates a trail and appends it to the list. Inline: retail zeroes the result on failure and then tests it
// again (`bne; li r31,0; b` to `cmplwi r31,0`), the null check of an inlined allocator repeated by the caller.
static inline Trail* TrailAlloc() {
    Trail* t = (Trail*)VAlloc(sizeof(Trail));

    if (t == NULL) {
        return NULL;
    }
    *(Trail**)lbl_804D5200->Insert((char*)lbl_804D5200->End(), sizeof(Trail*)) = t;
    t->head = -1;
    t->tail = -1;
    return t;
}

//@@801DE990
// Creates a trail from the description; returns its handle, -1 if there is no memory.
extern "C" int fn_801DE990(TrailDesc* d) {
    Trail* t = TrailAlloc();

    if (t != NULL) {
        fn_8000F874(d->texture);
        t->drawFlags = d->unk1C;
        t->unk78 = 0;
        t->owner = d->owner;
        t->asset = d->asset;
        t->segments = d->segments;
        t->width = d->width;
        t->unk80 = d->unk14;
        t->unk84 = d->unk18;
        t->unk88 = d->unk20;
        t->unk90 = d->unk24;
        t->unk8C = d->unk28;
        t->rise = d->unk2C;
        t->texture = d->texture;
        t->color[0] = d->color[0];
        t->color[1] = d->color[1];
        t->color[2] = d->color[2];
        t->boundsMin[0] = -d->width;
        t->boundsMin[1] = -d->width;
        t->boundsMin[2] = -d->width;
        t->boundsMax[0] = d->width;
        t->boundsMax[1] = d->width;
        t->boundsMax[2] = d->width;

        int handle = TrailNewHandle();

        ActorFn8002378C((Actor*)t, handle, 0, fn_801DF840, t->boundsMin, 0, 0x20000);
        t->flags |= 0x20000;
        ActorFn800231A8((Actor*)t);
        return handle;
    }
    return -1;
}
//@@end

//@@801DEB6C
// Trail module shutdown: frees every live trail, empties the list, frees the segment pool and the list.
extern "C" void fn_801DEB6C(void) {
    while (lbl_804D5200->Count() != 0) {
        Trail* t = *lbl_804D5200->Begin();
        lbl_804D5200->Erase((char*)lbl_804D5200->Begin(), sizeof(Trail*));
        VFree(t);
    }
    ListResize(lbl_804D5200, 0);
    if (lbl_804D5208 != NULL) {
        VFree(lbl_804D5208);
        lbl_804D5208 = NULL;
    }
    delete lbl_804D5200;
}
//@@end

// 0x801DEC30: ~BufferPtrArray<Trail> (emitted here, after its first user).

extern int lbl_804D51F8;     // trail clock (whole frames)
extern int lbl_804D3278;
extern "C" float fn_802A2080(void);
extern "C" int fn_801DF198(Trail* t, float dt);

//@@801DECA8
// Per-frame trail update: advances the clock and updates every trail (on unscaled time when its flag says so);
// a trail whose update returns 0 is freed and removed.
extern "C" void fn_801DECA8(float dt) {
    Trail** p = lbl_804D5200->Begin();
    float raw = dt;

    float scale = fn_802A2080();
    lbl_804D3278 = -1;
    lbl_804D51F8 += (int)dt;
    dt *= scale;
    while (p != lbl_804D5200->End()) {
        Trail* t = *p;
        if (fn_801DF198(t, (t->flags & 0x20000) ? raw : dt) == 0) {
            VFree(t);
            lbl_804D5200->Erase((char*)p, sizeof(Trail*));
        } else {
            p++;
        }
    }
}
//@@end


extern "C" int fn_801DEF0C(int a, int b, void* c, void* d);
void MsgHandlerSetA(int type, int (*fn)(int, int, void*, void*), void* ctx);

//@@801DED94
// Trail module init: registers the trail message handler, creates the list and links the segment pool's free list.
extern "C" void fn_801DED94(void) {
    int i;

    MsgHandlerSetA(0x57, fn_801DEF0C, 0);
    lbl_804D5200 = new TrailList;
    lbl_804D5204 = 0;
    lbl_804D5208 = (TrailNode*)VAlloc(0x13800);
    for (i = 0; i < 0x5FF; i++) {
        lbl_804D5208[i].next = i + 1;
    }
    lbl_804D5208[i].next = -1;
    lbl_804D520C = 0;
}
//@@end

//@@801DEF0C
// The trail module's message handler: `to` is 0 for create / destroy requests, else a trail's index.
extern "C" int fn_801DEF0C(int to, int msg, void* data, void* ctx) {
    TrailDesc* d = (TrailDesc*)data;
    Trail* t = TrailFind(to);

    if (t != NULL) {
        d->trail = t;
    } else {
        d->trail = NULL;
    }
    if (to == 0) {
        switch (msg) {
        case 0x4200:
            d->id = TrailCreate(d);
            return d->id != -1;
        case 0x4201:
            TrailDestroy(d->owner);
            return 1;
        }
    } else {
        switch (msg) {
        case 0x4201:
            TrailFind(to);  // result unused: retail keeps only the search loop
            TrailDestroy(TrailNewHandle());
            break;
        case 0: {
            Trail* found = TrailFind(to);
            if (found != NULL) {
                fn_801E00C0(found);
            }
            break;
        }
        case 0x400:
            d->trail = TrailFind(to);
            break;
        }
    }
    return 0;
}
//@@end


// Reply of the 0x411 / 0x412 query to a trail's owner (0x40 bytes).
struct TrailAttachQuery {
    int unk0;            // 0x00
    int asset;           // 0x04: in
    Placement* bones;    // 0x08
    u8* remap;           // 0x0C
    Placement place;     // 0x10
};

extern "C" TrailNode* fn_801DF948(Trail* t, Vec3* pos);

//@@801DF198
// Updates one trail: ages and raises its nodes, frees the expired ones, extends it at the owner's position and
// refreshes its bounds. Returns 0 once a trail without an owner has no node left.
extern "C" int fn_801DF198(Trail* t, float dt) {
    int i;
    int step = (int)dt;
    float rise = step * t->rise;

    for (i = t->head; i != -1; i = lbl_804D5208[i].next) {
        lbl_804D5208[i].pos.z += rise;
        lbl_804D5208[i].age += step;
    }
    short last = t->head;

    if (last != -1) {
        if (lbl_804D5208[t->tail].age >= t->segments) {
            if (lbl_804D5208[last].age >= t->segments) {
                lbl_804D5208[t->tail].next = lbl_804D520C;
                lbl_804D520C = t->head;
                t->head = -1;
                t->tail = -1;
            } else {
                while (lbl_804D5208[lbl_804D5208[last].next].age < t->segments) {
                    last = lbl_804D5208[last].next;
                }
                lbl_804D5208[t->tail].next = lbl_804D520C;
                lbl_804D520C = lbl_804D5208[last].next;
                lbl_804D5208[last].next = -1;
                t->tail = last;
            }
        }
    }
    if (t->owner != -1) {
        TrailAttachQuery q;
        Placement* attach = NULL;
        float dist = 0.0f;

        if (lbl_804D3278 != t->owner) {
            int msg = 0x412;

            if (t->drawFlags & 2) {
                msg = 0x411;
            }

            q.asset = t->asset;
            if (SendMsg(t->owner, msg, &q) != 0) {
                if (q.bones != NULL && q.remap != NULL) {
                    lbl_804D3278 = t->owner;
                    lbl_804D5214 = q.bones;
                    lbl_804D5218 = q.remap;
                }
                attach = &q.place;
            }
        } else {
            if (t->asset > -1) {
                int bone = lbl_804D5218[t->asset];

                if (bone != 0xFF) {
                    attach = &lbl_804D5214[bone];
                } else {
                    attach = lbl_804D5214;
                }
            } else {
                attach = lbl_804D5214;
            }
        }
        if (attach != NULL) {
            Vec3 pos;
            Vec3 diff;

            pos.x = attach->pos.x;
            pos.y = attach->pos.y;
            pos.z = attach->pos.z;
            if (t->head != -1) {
                PSVECSubtract(&pos, &lbl_804D5208[t->head].pos, &diff);
                dist = PSVECSquareMag(&diff);
                if (dist > 1048576.0f) {
                    TrailNode* n = &lbl_804D5208[t->head];

                    n->unk18.x = 0.0f;
                    n->unk18.y = 0.0f;
                    n->unk18.z = 0.0f;
                    n->unk0C.x = 0.0f;
                    n->unk0C.y = 0.0f;
                    n->unk0C.z = 0.0f;
                }
            }
            if (!(dist > 0.0f && dist < 2.0f * (t->unk8C * t->unk8C))) {
                TrailNode* n = fn_801DF948(t, &pos);

                if (n != NULL && dist > 1048576.0f) {
                    n->unk18.x = 0.0f;
                    n->unk18.y = 0.0f;
                    n->unk18.z = 0.0f;
                    n->unk0C.x = 0.0f;
                    n->unk0C.y = 0.0f;
                    n->unk0C.z = 0.0f;
                }
            }
        }
    } else if (t->head == -1) {
        if (t->texture > -1) {
            fn_8000F60C(t->texture);
        }
        ActorUnlinkOwnerObjects((Actor*)t);
        return 0;
    }
    t->pos.x = lbl_804D5208[t->head].pos.x;
    t->pos.y = lbl_804D5208[t->head].pos.y;
    t->pos.z = lbl_804D5208[t->head].pos.z;
    i = t->head;
    if (i != -1) {
        Vec3 min = {1000000000.0f, 1000000000.0f, 10000000000.0f};
        Vec3 max = {-1000000000.0f, -1000000000.0f, -10000000000.0f};

        for (; i != -1; i = lbl_804D5208[i].next) {
            TrailNode* n = &lbl_804D5208[i];

            min.x = n->pos.x < min.x ? n->pos.x : min.x;
            min.y = n->pos.y < min.y ? n->pos.y : min.y;
            min.z = n->pos.z < min.z ? n->pos.z : min.z;
            max.x = n->pos.x > max.x ? n->pos.x : max.x;
            max.y = n->pos.y > max.y ? n->pos.y : max.y;
            max.z = n->pos.z > max.z ? n->pos.z : max.z;
        }
        PSVECSubtract(&min, &lbl_804D5208[t->head].pos, &min);
        PSVECSubtract(&max, &lbl_804D5208[t->head].pos, &max);
        t->boundsMin[0] = (int)min.x - t->width;
        t->boundsMin[1] = (int)min.y - t->width;
        t->boundsMin[2] = (int)min.z - t->width;
        t->boundsMax[0] = t->width + (int)max.x;
        t->boundsMax[1] = t->width + (int)max.y;
        t->boundsMax[2] = t->width + (int)max.z;
    }
    ActorRelinkOwners((Actor*)t);
    return 1;
}
//@@end


//@@801DF840
// A trail's message callback: unless the owner reports it hidden (message 0x41E), queues the trail's draw.
extern "C" int fn_801DF840(int msg, void* data) {
    Trail* t = *(Trail**)data;

    switch (msg) {
    case 0:
        if (t->head != -1) {
            if (!(t->drawFlags & 1)) {
                QueryMsg q;

                q.hash = 0xDFFA4206;
                *(int*)&q.result = 1;
                SendMsg(t->owner, 0x41E, &q);
                if (*(int*)&q.result != 0) {
                    DeferAdd(fn_8000FECC(t->texture), &lbl_804D5208[t->head].pos, (void (*)(void*))fn_801E00C0, t);
                }
            } else {
                DeferAdd(fn_8000FECC(t->texture), &lbl_804D5208[t->head].pos, (void (*)(void*))fn_801E00C0, t);
            }
        }
        break;
    }
    return 0;
}
//@@end

float fn_80017084(float degrees);
extern "C" void PSVECCrossProduct(const Vec3* a, const Vec3* b, Vec3* out);

extern "C" float __fres(float);
float __fabsf(float x);

// Normalizes src into dst and returns the old length (0 for a near-zero vector). Retail uses the shared asm
// VecNormalize (include/game/vecnorm.h); kept in C while the unit does not fully match.
static inline float VecNormalize(Vec3* dst, const Vec3* src) {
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

// Takes a node from the pool and makes it the trail's newest one. Inline: retail repeats the block for the
// first node and in the loop.
static inline TrailNode* TrailNodeAlloc(Trail* t) {
    int i = lbl_804D520C;

    if (i != -1) {
        lbl_804D520C = lbl_804D5208[i].next;
        lbl_804D5208[i].age = 0;
        if (t->tail == -1) {
            lbl_804D5208[i].next = -1;
            t->head = i;
            t->tail = i;
            return &lbl_804D5208[i];
        } else {
            lbl_804D5208[i].next = t->head;
            t->head = i;
            return &lbl_804D5208[i];
        }
    }
    return NULL;
}

//@@801DF948
// Extends a trail to pos. A smoothed trail gets up to four nodes per step, placed on a Hermite curve from the
// previous node. Returns the newest node, NULL if the pool is empty.
extern "C" TrailNode* fn_801DF948(Trail* t, Vec3* pos) {
    TrailNode* n;
    int isOnly = 0;
    int hasPrev = 1;
    TrailNode* prev;

    if (t->head != -1) {
        prev = &lbl_804D5208[t->head];
        if (t->head == t->tail) {
            isOnly = 1;
        }
    } else {
        prev = NULL;
        hasPrev = 0;
    }

    n = TrailNodeAlloc(t);
    if (n != NULL) {
        int failed = 0;
        TrailNode* nodes[4];
        int i;

        if (!isOnly && hasPrev && (t->drawFlags & 4)) {
            if (t->unk78 > 4) {
                t->unk78 = 4;
            }
            nodes[0] = n;
            for (i = 1; i < t->unk78; i++) {
                nodes[i] = TrailNodeAlloc(t);
                if (nodes[i] == NULL) {
                    failed = 1;
                    for (; i < t->unk78; i++) {
                        nodes[i] = NULL;
                    }
                    break;
                }
            }
            if (!failed) {
                n = nodes[t->unk78 - 1];
            }
        }
        n->pos.x = pos->x;
        n->pos.y = pos->y;
        n->pos.z = pos->z;
        if (t->unk8C != 0.0f) {
            int phase = t->handle << 5;

            n->pos.x += t->unk8C * fn_80017084(0.01f * (float)lbl_804D51F8 + (float)phase);
            n->pos.y += t->unk8C * fn_80017084(5.0f + (0.01f * (float)lbl_804D51F8 + (float)phase));
            n->pos.z += t->unk8C * fn_80017084(7.0f + (0.01f * (float)lbl_804D51F8 + (float)phase));
        }
        if (hasPrev) {
            Vec3 diff;
            Vec3 dir;

            PSVECSubtract(&n->pos, &prev->pos, &diff);
            float length = VecNormalize(&dir, &diff);

            if (dir.z != 1.0f) {
                Vec3 up = {0.0f, 0.0f, 1.0f};

                PSVECCrossProduct(&dir, &up, &n->unk0C);
            } else {
                n->unk0C.x = 1.0f;
                n->unk0C.y = 0.0f;
                n->unk0C.z = 0.0f;
            }
            PSVECCrossProduct(&n->unk0C, &dir, &n->unk18);
            n->dir.x = dir.x;
            n->dir.y = dir.y;
            n->dir.z = dir.z;
            if (isOnly) {
                lbl_804D5208[t->tail].unk0C.x = n->unk0C.x;
                lbl_804D5208[t->tail].unk0C.y = n->unk0C.y;
                lbl_804D5208[t->tail].unk0C.z = n->unk0C.z;
                lbl_804D5208[t->tail].unk18.x = n->unk18.x;
                lbl_804D5208[t->tail].unk18.y = n->unk18.y;
                lbl_804D5208[t->tail].unk18.z = n->unk18.z;
            }
            if (!isOnly && (t->drawFlags & 4)) {
                if (failed) {
                    for (i = 1; i < t->unk78; i++) {
                        if (nodes[i] != NULL) {
                            nodes[i]->pos.x = nodes[0]->pos.x;
                            nodes[i]->pos.y = nodes[0]->pos.y;
                            nodes[i]->pos.z = nodes[0]->pos.z;
                            nodes[i]->unk0C.x = nodes[0]->unk0C.x;
                            nodes[i]->unk0C.y = nodes[0]->unk0C.y;
                            nodes[i]->unk0C.z = nodes[0]->unk0C.z;
                            nodes[i]->unk18.x = nodes[0]->unk18.x;
                            nodes[i]->unk18.y = nodes[0]->unk18.y;
                            nodes[i]->unk18.z = nodes[0]->unk18.z;
                            nodes[i]->dir.x = nodes[0]->dir.x;
                            nodes[i]->dir.y = nodes[0]->dir.y;
                            nodes[i]->dir.z = nodes[0]->dir.z;
                            nodes[i]->age = nodes[0]->age;
                        }
                    }
                } else {
                    for (i = 0; i < t->unk78 - 1; i++) {
                        TrailNode* m = nodes[i];
                        float f = (float)(i + 1) / (1.0f + (float)t->unk78);
                        float f2 = f * f;
                        float f3 = f * f2;
                        float r = 1.0f - f;
                        float h01 = -2.0f * f3 + 3.0f * f2;
                        float h11 = f3 - f2;
                        float h10 = f + (f3 - 2.0f * f2);

                        m->pos.x = prev->pos.x + length * (n->dir.x * h11 + (n->dir.x * h01 + prev->dir.x * h10));
                        m->pos.y = prev->pos.y + length * (n->dir.y * h11 + (n->dir.y * h01 + prev->dir.y * h10));
                        m->pos.z = prev->pos.z + length * (n->dir.z * h11 + (n->dir.z * h01 + prev->dir.z * h10));
                        m->dir.x = prev->dir.x * r + n->dir.x * f;
                        m->dir.y = prev->dir.y * r + n->dir.y * f;
                        m->dir.z = prev->dir.z * r + n->dir.z * f;
                        m->unk18.x = prev->unk18.x * r + n->unk18.x * f;
                        m->unk18.y = prev->unk18.y * r + n->unk18.y * f;
                        m->unk18.z = prev->unk18.z * r + n->unk18.z * f;
                        m->unk0C.x = prev->unk0C.x * r + n->unk0C.x * f;
                        m->unk0C.y = prev->unk0C.y * r + n->unk0C.y * f;
                        m->unk0C.z = prev->unk0C.z * r + n->unk0C.z * f;
                    }
                }
            }
        }
    }
    return n;
}
//@@end

// One cross-section of a trail: the node, two points either side along each of its axes, and its colour.
struct TrailRing {
    Vec3 p[5];           // 0x00
    GXColor color;       // 0x3C
};

extern int lbl_804D5210;         // state returned by fn_801D89A4 while the trail is drawn

extern "C" void fn_801E047C(TrailRing* a, TrailRing* b, float t0, float t1);

// Builds a node's cross-section; alpha fades with the node's age. Inline: retail repeats the block for the
// first node and in the loop, each copy with its own pair of scratch vectors on the stack.
static inline void TrailRingSet(TrailRing* ring, TrailNode* n, float width, int segments, u8 r, u8 g, u8 b) {
    Vec3 side;
    Vec3 up;
    u8 alpha;

    PSVECScale(&n->unk0C, &side, width);
    PSVECScale(&n->unk18, &up, width);
    ring->p[0].x = n->pos.x;
    ring->p[0].y = n->pos.y;
    ring->p[0].z = n->pos.z;
    PSVECAdd(&n->pos, &side, &ring->p[1]);
    PSVECSubtract(&n->pos, &side, &ring->p[2]);
    PSVECAdd(&n->pos, &up, &ring->p[3]);
    PSVECSubtract(&n->pos, &up, &ring->p[4]);
    alpha = (segments - n->age) * 255 / segments;
    ring->color.r = r;
    ring->color.g = g;
    ring->color.b = b;
    ring->color.a = alpha;
}

//@@801E00C0
// Deferred draw of one trail: a textured strip through its nodes, newest first.
extern "C" void fn_801E00C0(Trail* t) {
    if (t->head != -1 && lbl_804D5208[t->head].next != -1) {
        float width = t->width;
        float v = 0.0f;
        u32 handle = t->handle;
        float scroll = t->unk90;
        int tex = t->texture;
        TrailRing ring[2];
        int cur;
        int i;

        fn_800092CC();
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        fn_801D8FC8();
        fn_8010F7EC();
        lbl_804D5210 = fn_801D89A4(0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GfxSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        switch (fn_80010448(tex, 1)) {
        case 2:
            fn_80010330(tex, 1);
            break;
        case 0:
            fn_80010448(-3, 1);
            break;
        case 1:
            break;
        }
        if (scroll) {
            fn_80105D84((handle << 5) + (int)(lbl_804D51F8 * scroll));
        }
        TrailRingSet(&ring[0], &lbl_804D5208[t->head], width, t->segments, t->color[0], t->color[1], t->color[2]);
        ring[0].color.a = 0;
        cur = 1;
        for (i = lbl_804D5208[t->head].next; i != -1; i = lbl_804D5208[i].next) {
            TrailRingSet(&ring[cur], &lbl_804D5208[i], width, t->segments, t->color[0], t->color[1], t->color[2]);
            cur = (cur + 1) & 1;
            if (t->drawFlags & 0x40) {
                fn_801E047C(&ring[cur], &ring[(cur + 1) & 1], v, v + t->unk88);
            } else {
                fn_801E047C(&ring[0], &ring[1], v, v + t->unk88);
            }
            v += t->unk88;
            width += t->unk80;
            if (t->drawFlags & 0x20) {
                if (width < t->unk84) {
                    width = t->unk84;
                }
            }
        }
        GfxSetCullMode(GX_CULL_FRONT);
        fn_801D89A4(lbl_804D5210);
    }
}
//@@end

// The two strips of a cross-section (indices into TrailRing::p), their texture s values and the alpha of each
// of the three points (only the middle one is opaque).
static int sStripOrder[2][3] = {{1, 0, 2}, {3, 0, 4}};
static float sStripS0[2][3] = {{0.0f, 0.5f, 1.0f}};
static float sStripS1[2][3] = {{0.0f, 0.5f, 1.0f}, {1.0f, 1.0f, 1.0f}};
static u8 sStripAlpha[3] = {0, 0xFF, 0};

//@@801E047C
// Draws the segment between two cross-sections as two crossed strips.
extern "C" void fn_801E047C(TrailRing* a, TrailRing* b, float t0, float t1) {
    int i;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 6);
    for (i = 0; i < 3; i++) {
        GXPosition3f32(a->p[sStripOrder[0][i]].x, a->p[sStripOrder[0][i]].y, a->p[sStripOrder[0][i]].z);
        GXColor4u8(a->color.r, a->color.g, a->color.b, sStripAlpha[i] & a->color.a);
        GXTexCoord2f32(sStripS0[0][i], t0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(b->p[sStripOrder[0][i]].x, b->p[sStripOrder[0][i]].y, b->p[sStripOrder[0][i]].z);
        GXColor4u8(b->color.r, b->color.g, b->color.b, sStripAlpha[i] & b->color.a);
        GXTexCoord2f32(sStripS1[0][i], t1);
        GXTexCoord2f32(0.0f, 0.0f);
    }
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 6);
    for (i = 0; i < 3; i++) {
        GXPosition3f32(a->p[sStripOrder[1][i]].x, a->p[sStripOrder[1][i]].y, a->p[sStripOrder[1][i]].z);
        GXColor4u8(a->color.r, a->color.g, a->color.b, sStripAlpha[i] & a->color.a);
        GXTexCoord2f32(sStripS0[0][i], t0);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(b->p[sStripOrder[1][i]].x, b->p[sStripOrder[1][i]].y, b->p[sStripOrder[1][i]].z);
        GXColor4u8(b->color.r, b->color.g, b->color.b, sStripAlpha[i] & b->color.a);
        GXTexCoord2f32(sStripS1[0][i], t1);
        GXTexCoord2f32(0.0f, 0.0f);
    }
}
//@@end

// 0x801E06F8-0x801E0850: the list's template copies (~BufferArray<Trail*>, Commit, Append, GetAlignment and the
// element loops), emitted after all of the file's own functions.
