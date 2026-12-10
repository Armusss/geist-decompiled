// u_801E3714.cpp (0x801E3714-0x801E47D0), split from the old u_801E241C range: a particle effect built on two
// Buffer-derived arrays (vtables 0x803B3AC0 / 0x803B3AE0) with its sbss state 0x804D5230-0x804D5240.
// Boundary evidence: own .sdata2 pool 0x804D8E00-0x804D8E60 (0.0f 0x804D8E34, double 0x804D8E28) between the Plant
// file's and the credits file's (0.0f 0x804D8E60); .rodata 0x80348F08-0x80348F18; .sdata 0x804D32A0-0x804D32A8.
// The four helpers fn_801E45C4..fn_801E4738 (called only from FearActor.cpp) use no data, so their file is not
// proven; they are kept here, the cut at 0x801E47D0 is the first function that touches the credits data.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/types.h"
#include "game/bufarray.h"
#include "game/msg.h"

struct Actor;
void ActorGetMatrix(Mtx34* m, Actor* a);
void ActorFn800231A8(Actor* a);
void ActorFn8002378C(Actor* actor, int a, int b, int c, int d, int e, int f);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
extern "C" {
int SendMsg(int to, int msg, void* data);
int rand();
void fn_800A025C(float* v, Mtx34* m, int row);
void fn_8004320C(PlaceF* src, Mtx34* dst);
void PSMTXRotRad(Mtx34* m, char axis, float rad);
void PSMTXConcat(Mtx34* a, Mtx34* b, Mtx34* out);
void PSMTXMultVec(Mtx34* m, Vec3* src, Vec3* dst);
}

// One of the 64 sparks of an effect (0x14 bytes): a direction, a remaining life and its decay rate.
struct Spark {
    Vec3 dir;     // 0x00
    float life;   // 0x0C
    float rate;   // 0x10
};

// A spark effect object (0x5AC bytes): an actor-like object (bounds at +0x50, flag word at +0x68, owner handle
// at +0x6C, view matrix at +0x70, position at +0xA0) followed by its sparks. Name is a guess.
struct Particle {
    char pad00[0x50];
    int bounds[6];       // 0x50
    unsigned long flags; // 0x68
    int owner;           // 0x6C
    Mtx34 view;          // 0x70
    Vec3 pos;            // 0xA0
    Spark sparks[64];    // 0xAC
};

// The particle list: vtables 0x803B3AC0 (BufferArray<Particle*>) and 0x803B3AE0 (BufferPtrArray<Particle>).
typedef BufferPtrArray<Particle> WordList;

// Sizes the store exactly (the same reserve the array's copy constructor does).
static inline void ListResize(WordList* list, u32 bytes) {
    if (list->mOwned < bytes + list->GetSpan()) {
        fn_8028B5FC(list, bytes, 1);
    }
    list->mLength = bytes;
}

extern WordList* lbl_804D5230;
extern int lbl_804D523C;
extern u32 lbl_804D5238;
extern int lbl_804D5234;
extern Vec3 lbl_80348F08;
extern float lbl_804D8E30;

//@@801E3714
extern int lbl_804D32A4;

extern "C" void fn_801E3714(float t);
void fn_801E3714(float t) {
    lbl_804D32A4 = (int)(255.0f * t);
}
//@@end
int fn_801E3EA4(int msg, Particle** pp);

// Creates an effect for `owner` and returns its handle (-1 if out of memory).
extern "C" int fn_801E3738(int owner, int unused, int arg);
int fn_801E3738(int owner, int unused, int arg) {
    int handle;
    int i;
    Particle* p = (Particle*)VAlloc(sizeof(Particle));
    PlaceF m;
    Vec3 fwd;

    if (p == 0) {
        return -1;
    }
    *(Particle**)lbl_804D5230->Insert((char*)lbl_804D5230->End(), sizeof(Particle*)) = p;
    lbl_804D523C++;
    handle = (lbl_804D523C & 0xFFFFFF) | 0x58000000;
    p->owner = owner;
    p->bounds[0] = -0x200;
    p->bounds[1] = -0x200;
    p->bounds[2] = -0x200;
    p->bounds[3] = 0x200;
    p->bounds[4] = 0x200;
    p->bounds[5] = 0x200;
    ActorFn8002378C((Actor*)p, handle, arg, (int)fn_801E3EA4, (int)p->bounds, 0, 0);
    ActorFn800231A8((Actor*)p);
    ActorGetMatrix((Mtx34*)&m, (Actor*)p);
    fn_800A025C(&fwd.x, (Mtx34*)&m, 1);
    fwd.x *= 256.0f;
    fwd.y *= 256.0f;
    fwd.z *= 256.0f;
    m.pos.x += fwd.x;
    m.pos.y += fwd.y;
    m.pos.z += fwd.z;
    fn_8004320C(&m, &p->view);
    p->pos.x = m.pos.x;
    p->pos.y = m.pos.y;
    p->pos.z = m.pos.z;
    for (i = 0; i < 64; i++) {
        Vec3 axis = lbl_80348F08;
        Mtx34 rot;
        Mtx34 rz;
        Mtx34 rx;

        PSMTXRotRad(&rx, 'y', 0.017453292f * ((float)(i * 5) + (float)((rand() & 0x3FFF) * 5) / 16383.0f));
        PSMTXRotRad(&rz, 'z', 0.017453292f * (10.0f + 30.0f * (float)(rand() & 0x3FFF) / 16383.0f));
        PSMTXConcat(&rx, &rz, &rot);
        PSMTXMultVec(&rot, &axis, &p->sparks[i].dir);
        p->sparks[i].life = 2.0f + (float)(rand() & 0x3FFF) / 16383.0f;
        p->sparks[i].rate = 0.5f + (float)(rand() & 0x3FFF) / 16383.0f;
        p->sparks[i].life = 3.0f * (float)(rand() & 0x3FFF) / 16383.0f;
    }
    return handle;
}
//@@801E3A88
int AssetFind(u32 table, u32 key);
extern "C" void fn_8000F874(int tex);
extern "C" int fn_8000FECC(int tex);
extern int lbl_804D32A0;
extern int lbl_804D5234;

extern "C" void fn_801E3A88(void);
void fn_801E3A88(void) {
    lbl_804D32A0 = AssetFind(0xF2E2BEB8, 0x748B5005);
    if (lbl_804D32A0 != -1) {
        fn_8000F874(lbl_804D32A0);
        lbl_804D5234 = fn_8000FECC(lbl_804D32A0);
    }
}
//@@end
//@@801E3AD4
extern WordList* lbl_804D5230;
extern int lbl_804D523C;

extern "C" void fn_801E3AD4(void);
void fn_801E3AD4(void) {
    while (lbl_804D5230->Count() != 0) {
        VFree(*(void**)lbl_804D5230->Begin());
        lbl_804D5230->Erase((char*)lbl_804D5230->Begin(), sizeof(u32));
    }
    lbl_804D523C = 0;
    delete lbl_804D5230;
}
//@@end
// TODO (not drafted yet, 0x78 bytes at 0x801E3B44)
// fn_801E3B44
// Per-frame update: counts the warp clock up and respawns every spark whose life has run out.
extern "C" void fn_801E3BBC(float dt);
void fn_801E3BBC(float dt) {
    int i;
    Particle** it;
    float rate;

    it = lbl_804D5230->Begin();
    lbl_804D5238 += (int)dt;
    rate = dt * lbl_804D8E30;
    for (; it != lbl_804D5230->End(); it++) {
        Particle* p = *it;

        if (p->flags & 1) {
            p->flags &= ~1;
            for (i = 0; i < 64; i++) {
                p->sparks[i].life -= rate * p->sparks[i].rate;
                if (p->sparks[i].life < 0.0f) {
                    Vec3 axis = lbl_80348F08;
                    Mtx34 rot;
                    Mtx34 rz;
                    Mtx34 rx;

                    PSMTXRotRad(&rx, 'y', 0.017453292f * ((float)(i * 5) + (float)((rand() & 0x3FFF) * 5) / 16383.0f));
                    PSMTXRotRad(&rz, 'z', 0.017453292f * (10.0f + 30.0f * (float)(rand() & 0x3FFF) / 16383.0f));
                    PSMTXConcat(&rx, &rz, &rot);
                    PSMTXMultVec(&rot, &axis, &p->sparks[i].dir);
                    p->sparks[i].life = 2.0f + (float)(rand() & 0x3FFF) / 16383.0f;
                    p->sparks[i].rate = 0.5f + (float)(rand() & 0x3FFF) / 16383.0f;
                }
            }
        }
    }
}
//@@801E3E14
extern "C" void fn_801E3E14(void);
void fn_801E3E14(void) {
    lbl_804D5230 = new WordList;
    ListResize(lbl_804D5230, 0);
    lbl_804D523C = 0;
}
//@@end
// The effect's message callback: when the owner reports it is shown (message 0x41E reply non-zero), queues the
// deferred draw fn_801E3F5C at the effect's position.
extern "C" void fn_801E3F5C(void* arg);

int fn_801E3EA4(int msg, Particle** pp) {
    Particle* p = *pp;

    switch (msg) {
    case 0: {
        QueryMsg q;

        q.hash = 0xDFFA4206;
        *(int*)&q.result = 1;
        SendMsg(p->owner, 0x41E, &q);
        if (*(int*)&q.result != 0) {
            DeferAdd(lbl_804D5234, &p->pos, fn_801E3F5C, p);
        }
        break;
    }
    }
    return 0;
}
// TODO (not drafted yet, 0x510 bytes at 0x801E3F5C)
// fn_801E3F5C
// TODO (not drafted yet, 0x68 bytes at 0x801E446C)
// fn_801E446C
// 0x801E446C-0x801E45C4: BufferArray<Particle*>'s destructor, Commit, Append, GetAlignment and range loops
// (include/game/bufarray.h), instantiated at the end of the file.
// Preloads two textures of the Fear screen.
extern "C" void fn_801E45C4(void);
void fn_801E45C4(void) {
    AssetFind(0xF2E2BEB8, 0xC6E5603E);
    AssetFind(0xF2E2BEB8, 0x98909881);
}
//@@801E4608
// The fear object's two banks of 32 slot handles at +0x82C (FearActor.cpp calls these).
struct FearSlots {
    u8 pad00[0x82C];
    int slots[2][32];  // 0x82C
};

extern "C" void fn_801E4608(FearSlots* f);
void fn_801E4608(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}
//@@end
// 0x801E46A0 and 0x801E4738 are the same loop again (the three clear the same two banks of slots).
extern "C" void fn_801E46A0(FearSlots* f);
void fn_801E46A0(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}

extern "C" void fn_801E4738(FearSlots* f);
void fn_801E4738(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}
