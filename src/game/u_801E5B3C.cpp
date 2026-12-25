// u_801E5B3C.cpp (0x801E5B3C-0x801E65F0), split from the old u_801E241C range: a trail/beam effect with a GX
// draw pass (.bss 0x8049B8E8, .sbss 0x804D5270-0x804D527C, .sdata 0x804D32F0-0x804D32F8).
// Boundary evidence: own .sdata2 pool 0x804D8E80-0x804D8ED8 (0.0f 0x804D8E80, double 0x804D8EC0); the next file
// starts with the Sniper reset 0x801E65F0 listed in the Sniper descriptor 0x803B3B00.
// Up to 16 beams circle their owner (message 0x412 gives the owner's position), each drags a trail and draws a
// coloured quad; message type 0x5A answers 0x411/0x412 with a beam's position.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <dolphin/gx.h>
#include "game/types.h"
#include "game/actor.h"

// One beam (0x90 bytes): an actor-like object (rotation at +0x00, integer position at +0x24, bounds at +0x50).
struct Beam {
    Mtx33 rot;              // 0x00
    IVec3 ipos;             // 0x24
    char pad30[0x20];       // 0x30
    int bounds[6];          // 0x50
    Vec3 pos;               // 0x68
    int owner;              // 0x74
    int key;                // 0x78
    int phase;              // 0x7C
    int life;               // 0x80
    int age;                // 0x84
    int trail;              // 0x88
    u8 color[3];            // 0x8C
};

// Trail description passed to TrailCreate (layout of u_80180F18's TrailDesc).
struct TrailDesc {
    int unk0;               // 0x00
    int owner;              // 0x04
    int unk8;               // 0x08
    int segments;           // 0x0C
    float width;            // 0x10
    float unk14;            // 0x14
    char pad18[8];          // 0x18
    float unk20;            // 0x20
    float unk24;            // 0x24
    float unk28;            // 0x28
    float unk2C;            // 0x2C
    int texture;            // 0x30
    u8 color[3];            // 0x34
    char pad37[9];          // 0x37
};

// Message 0x411/0x412 payload: the reply is an integer position at +0x34.
struct BeamPosMsg {
    int unk0;               // 0x00
    int key;                // 0x04
    char pad08[0x2C];       // 0x08
    int pos[3];             // 0x34
};

int TrailCreate(TrailDesc* desc);
void TrailDestroy(int trail);
void ActorFn800231A8(Actor* a);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ActorUnlinkOwnerObjects(Actor* a);
void ActorRelinkOwners(Actor* a);
int AssetFind(u32 table, u32 key);
void MsgHandlerSetA(int type, int (*fn)(int, int, void*, void*), void* ctx);
void DeferAdd(int priority, Vec3* pos, void (*draw)(void*), void* arg);
int Fn800816B0();
Actor* GetPlayer();
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
void CubeTevSetupWarp(u32 phase);

extern "C" {
void fn_8009F76C(void* m);
void fn_8000F874(int tex);
int fn_8000FECC(int tex);
int SendMsg(int to, int msg, void* data);
float fn_800A1394(float deg);
float fn_800A1418(float deg);
int fn_800F94C8(int handle);
int fn_800C64E4(void);
PlaceF* fn_800C6448(void);
void fn_8004320C(PlaceF* src, Mtx34* dst);
void fn_80009324(Mtx34* view, int mode);
int fn_80010448(int tex, int mode);
void fn_80010330(int tex, int mode);

int fn_801E5B3C(int owner, int key, int life, u8 r, u8 g, u8 b);
void fn_801E5D5C(void);
void fn_801E5D60(float dt);
void fn_801E5DD4(void);
void fn_801E5E44(void);
int fn_801E5E80(int index, int msg, BeamPosMsg* data);
void fn_801E5F18(int i, float dt);
int fn_801E623C(int msg, Beam** pp);
void fn_801E62BC(Beam* b);
int fn_801E65E8(void);
}

Beam lbl_8049B8E8[16];     // the beams
int lbl_804D32F0 = -1;     // beam texture
int lbl_804D32F4 = -1;     // trail texture
int lbl_804D5270;          // bit i: beam i in use
int lbl_804D5274;          // draw priority of the beam texture
int lbl_804D5278;          // the last updated beam is at most 1100 ticks old

// Starts a beam around `owner` that lives `life` ticks (0: until removed); returns its handle or -1.
int fn_801E5B3C(int owner, int key, int life, u8 r, u8 g, u8 b) {
    int i;
    int handle;
    Beam* p;
    TrailDesc d;

    if (owner != -1) {
        for (i = 0; i < 16; i++) {
            if (!(lbl_804D5270 & (1 << i))) {
                break;
            }
        }
        if (i < 16) {
            p = &lbl_8049B8E8[i];
            p->owner = owner;
            handle = ((p - lbl_8049B8E8 + 1) & 0xFFFFFF) | 0x5A000000;
            p->key = key;
            lbl_804D5270 |= 1 << i;
            p->phase = i * 0x180;
            p->age = 0;
            p->life = life;
            p->color[0] = r;
            p->color[1] = g;
            p->color[2] = b;
            p->pos.x = 0.0f;
            p->pos.y = 0.0f;
            p->pos.z = 0.0f;
            p->bounds[0] = -0x30;
            p->bounds[1] = -0x30;
            p->bounds[2] = -0x30;
            p->bounds[3] = 0x30;
            p->bounds[4] = 0x30;
            p->bounds[5] = 0x30;
            fn_8009F76C(p);
            ActorFn8002378C((Actor*)p, handle, 0, (ActorHandler)fn_801E623C, p->bounds, 0, 0);
            ActorFn800231A8((Actor*)p);
            d.owner = handle;
            d.unk8 = -1;
            d.segments = 500;
            d.width = 49.0f;
            d.unk14 = -4.0f;
            d.unk20 = 0.01f;
            d.unk24 = -5.0f;
            d.unk28 = 23.0f;
            d.unk2C = 0.3f;
            d.texture = lbl_804D32F4;
            d.color[0] = r;
            d.color[1] = g;
            d.color[2] = b;
            p->trail = TrailCreate(&d);
            return handle;
        }
    }
    return -1;
}

void fn_801E5D5C(void) {
}

// Per-frame update of every active beam.
void fn_801E5D60(float dt) {
    int i;

    if (lbl_804D5270 != 0) {
        for (i = 0; i < 16; i++) {
            if (lbl_804D5270 & (1 << i)) {
                fn_801E5F18(i, dt);
            }
        }
    }
}

// Loads the beam texture (and its draw priority) and the trail texture.
void fn_801E5DD4(void) {
    lbl_804D32F0 = AssetFind(0xF2E2BEB8, 0xF80BE3F2);
    if (lbl_804D32F0 != -1) {
        fn_8000F874(lbl_804D32F0);
        lbl_804D5274 = fn_8000FECC(lbl_804D32F0);
    }
    lbl_804D32F4 = AssetFind(0xF2E2BEB8, 0x98909881);
    if (lbl_804D32F4 != -1) {
        fn_8000F874(lbl_804D32F4);
    }
}

// twin of u_8028703C fn_80287764
void fn_801E5E44(void) {
    lbl_804D5270 = 0;
    lbl_804D5278 = 0;
    MsgHandlerSetA(0x5A, (int (*)(int, int, void*, void*))fn_801E5E80, 0);
}

// Message handler of type 0x5A: 0x411/0x412 report the beam's position.
int fn_801E5E80(int index, int msg, BeamPosMsg* data) {
    Beam* p;

    if (index != 0) {
        if (index > 0 && index < 17) {
            p = &lbl_8049B8E8[index - 1];
        } else {
            p = 0;
        }
        switch (msg) {
        case 0x411:
        case 0x412:
            data->pos[0] = (int)p->pos.x;
            data->pos[1] = (int)p->pos.y;
            data->pos[2] = (int)p->pos.z;
            return 1;
        }
    }
    return 0;
}

// Ages beam `i`, removes it at the end of its life (dropping the trail first), else moves it on its circle
// around the owner.
void fn_801E5F18(int i, float dt) {
    Beam* p = &lbl_8049B8E8[i];
    float sign;
    float t;
    float angle;
    float a;
    BeamPosMsg m;

    p->age = (int)((float)p->age + dt);
    lbl_804D5278 = (float)p->age > 1100.0f ? 0 : 1;
    if (p->life > 0 && p->age > p->life) {
        lbl_804D5270 &= ~(1 << i);
        if (p->trail != -1) {
            TrailDestroy(p->trail);
            p->trail = -1;
        }
        ActorUnlinkOwnerObjects((Actor*)p);
        return;
    }
    sign = (i & 1) ? -1 : 1;
    if (p->life > 0) {
        t = (float)p->age / (float)p->life;
        if (p->trail != -1 && t > 0.95f) {
            TrailDestroy(p->trail);
            p->trail = -1;
        }
        if (t > 0.75f) {
            dt *= 1.0f - (t - 0.75f) / 0.25f;
        }
    }
    p->phase += (int)dt;
    m.key = p->key;
    if (SendMsg(p->owner, 0x412, &m) != 0) {
        angle = 1440.0f * (float)(p->phase & 0xFFF) / 4095.0f;
        a = angle * sign;
        p->pos.x = m.pos[0];
        p->pos.y = m.pos[1];
        p->pos.z = m.pos[2];
        p->pos.x += 256.0f * fn_800A1394(a);
        p->pos.y += 256.0f * fn_800A1418(a);
        p->pos.z += 192.0f * fn_800A1394(0.25f * angle);
        p->ipos.x = (int)p->pos.x;
        p->ipos.y = (int)p->pos.y;
        p->ipos.z = (int)p->pos.z;
        ActorRelinkOwners((Actor*)p);
    }
}

// The beam's message callback: queues the deferred draw while the player is in the beam's room.
int fn_801E623C(int msg, Beam** pp) {
    Beam* p = *pp;

    switch (msg) {
    case 0:
        if (Fn800816B0() == -1) {
            if (fn_800C64E4() == fn_800F94C8(GetPlayer()->unk184)) {
                DeferAdd(lbl_804D5274, &p->pos, (void (*)(void*))fn_801E62BC, p);
            }
        }
        break;
    }
    return 0;
}

// Deferred draw: a camera-facing quad in the beam's colour, fading out over the last quarter of its life.
void fn_801E62BC(Beam* p) {
    int alpha;
    PlaceF place;
    Mtx34 view;

    if (p->life > 0) {
        float t = (float)p->age / (float)p->life;
        if (t > 0.75f) {
            alpha = (int)(255.0f * (1.0f - (t - 0.75f) / 0.25f));
        } else {
            alpha = 255;
        }
    } else {
        alpha = 255;
    }
    place = *fn_800C6448();
    place.pos.x = p->pos.x;
    place.pos.y = p->pos.y;
    place.pos.z = p->pos.z;
    fn_8004320C(&place, &view);
    fn_80009324(&view, 0);
    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    switch (fn_80010448(lbl_804D32F0, 1)) {
    case 2:
        fn_80010330(lbl_804D32F0, 1);
        break;
    case 0:
    case 8:
        fn_80010448(-3, 1);
        break;
    }
    GfxSetCullMode(GX_CULL_NONE);
    CubeTevSetupWarp(p->phase);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, 4);
    GXPosition3f32(-48.0f, 0.0f, -48.0f);
    GXColor4u8(p->color[0], p->color[1], p->color[2], alpha);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(48.0f, 0.0f, -48.0f);
    GXColor4u8(p->color[0], p->color[1], p->color[2], alpha);
    GXTexCoord2f32(1.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-48.0f, 0.0f, 48.0f);
    GXColor4u8(p->color[0], p->color[1], p->color[2], alpha);
    GXTexCoord2f32(0.0f, 1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(48.0f, 0.0f, 48.0f);
    GXColor4u8(p->color[0], p->color[1], p->color[2], alpha);
    GXTexCoord2f32(1.0f, 1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
}

// Whether the last updated beam is still young (age <= 1100).
int fn_801E65E8(void) {
    return lbl_804D5278;
}
