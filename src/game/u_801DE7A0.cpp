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

#include "game/types.h"
#include "game/string.h"
#include "game/bufarray.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0


// Trail description passed to TrailCreate (0x3C bytes; see u_802D3090.cpp).
struct TrailDesc {
    int unk0;            // 0x00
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
    char pad37[5];       // 0x37
};

// A live trail (only the fields read here).
struct Trail {
    u8 pad00[0x38];
    u32 handle;          // 0x38
    u8 pad3C[0x4C - 0x3C];
    u32 flags;           // 0x4C: 0x20000 = runs on unscaled time
    u8 pad50[0x68 - 0x50];
    int state;           // 0x68: -1 = being destroyed
    u8 pad6C[0x70 - 0x6C];
    u32 drawFlags;       // 0x70: fn_801DE7DC sets the low three bits
    u8 pad74[0x78 - 0x74];
    int unk78;           // 0x78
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
    u8 pad00[0x32];
    short next;          // 0x32
};

extern TrailList* lbl_804D5200;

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
}

//@@801DE7A0
// Preloads the trail texture (the same asset fn_801DE7DC draws with); the trail module's load hook.
extern "C" void fn_801DE7A0(void) {
    int tex = AssetFind(0xF2E2BEB8, 0x17C7B021);
    if (tex != -1) {
        fn_8000F874(tex);
    }
}
//@@end

// TODO (not drafted yet, 0x1DC bytes at 0x801DE990)
extern "C" int fn_801DE990(TrailDesc* d);

// Finds a live trail by handle (low 24 bits). Inline: retail's found path branches to a second null test of the
// result (`bne; b` to `cmplwi r3,0`), the shape of an inlined return; written out in the caller it gives `beq`.
inline Trail* TrailFind(int id) {
    for (Trail** p = lbl_804D5200->Begin(); p != lbl_804D5200->End(); p++) {
        Trail* t = *p;
        if ((t->handle & 0xFFFFFF) - (id & 0xFFFFFF) == 0) {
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
        Trail* t = TrailFind(id);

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
    Trail* t = TrailFind(id);
    if (t != NULL) {
        t->state = -1;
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

extern int lbl_804D5204;
extern TrailNode* lbl_804D5208;
extern int lbl_804D520C;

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

    dt *= fn_802A2080();
    lbl_804D3278 = -1;
    lbl_804D51F8 += (int)raw;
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

// TODO (not drafted yet, 0x28C bytes at 0x801DEF0C)


// TODO (not drafted yet, 0x6A8 bytes at 0x801DF198)


// TODO (not drafted yet, 0x108 bytes at 0x801DF840)
extern "C" void fn_801DF840(void);

// TODO (not drafted yet, 0x778 bytes at 0x801DF948)
extern "C" void fn_801DF948(void);

// TODO (not drafted yet, 0x3BC bytes at 0x801E00C0)
extern "C" void fn_801E00C0(void);

// TODO (not drafted yet, 0x27C bytes at 0x801E047C)
extern "C" void fn_801E047C(void);

// 0x801E06F8-0x801E0850: the list's template copies (~BufferArray<Trail*>, Commit, Append, GetAlignment and the
// element loops), emitted after all of the file's own functions.
