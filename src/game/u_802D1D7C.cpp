// u_802D1D7C.cpp (0x802D1D7C-0x802D221C): a hashed message handler (table lbl_803C5328, hash 0x65130EF6).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .sdata2 pool 0x804DB070-0x804DB0A0 (its 0.0f duplicates
// 0x804DB010; it ends with 1.0f + alignment padding); handler table lbl_803C5328 points only at 0x802D1D84 and
// 0x802D21C4; fn_802D1D7C reads lbl_804D3CD4 with fn_802D1D84; no .rodata pool.

#include <dolphin/types.h>
#include "game/types.h"

struct Actor;

// The host object the behaviour runs on (only the fields used here).
struct BehHost {
    u8 pad00[0x24];
    int cell[3];          // 0x24
    u8 pad30[0x38];
    Vec3 pos;             // 0x68
    u8 pad74[0xC];
    Vec3 vel;             // 0x80
    u8 pad8C[0x28];
    Vec3 target;          // 0xB4
    u8 padC0[0x4];
    float range;          // 0xC4
    int link;             // 0xC8
    int id;               // 0xCC
    u8 padD0[0x18];
    float scale;          // 0xE8
};

struct BehInst;

struct BehHooks {
    void* unk00[3];
    int (*blocked)(const BehInst* beh, BehHost* host, void* hit);  // 0x0C
};

struct BehInst {
    int unk00;
    int countA;           // 0x04
    int countB;           // 0x08
    u8 pad0C[0xC];
    float unk18;          // 0x18
    int unk1C;            // 0x1C
    u8 pad20[0x14];
    float unk34;          // 0x34
    float unk38;          // 0x38
    float unk3C;          // 0x3C
    float unk40;          // 0x40
    BehHooks* hooks;      // 0x44
};

struct HitTarget {
    u8 pad00[0x30];
    int (*handler)(int msg, void* data);  // 0x30
    u8 pad34[0x4];
    int handle;           // 0x38
};

// Result of a sweep (0x48 bytes).
struct SweepHit {
    HitTarget* obj;       // 0x00
    u8 pad04[0x8];
    int unk0C;            // 0x0C
    int unk10;            // 0x10
    int unk14;            // 0x14
    int unk18;            // 0x18
    u8 pad1C[0x14];
    IVec3 pos;            // 0x30
    IVec3 normal;         // 0x3C
};

struct SweepCtx {
    SweepHit* hit;
    int id;
};

// Message 0x407 sent to the object that was hit (0x5C bytes).
struct ProjHitMsg {
    HitTarget* obj;       // 0x00
    BehHost* host;        // 0x04
    int id;               // 0x08
    float damage;         // 0x0C
    int unk10;            // 0x10
    int unk14;            // 0x14
    IVec3 pos;            // 0x18
    IVec3 normal;         // 0x24
    IVec3 vel;            // 0x30
    int unk3C;            // 0x3C
    int unk40;            // 0x40
    int unk44;            // 0x44
    int unk48;            // 0x48
    float unk4C;          // 0x4C
    int unk50[3];         // 0x50
};

void ActorGetMatrix(Mtx34* m, const Actor* a);

extern "C" {
int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
int fn_80049940();
void fn_80158C3C(Vec3* pos, u32 hash, int a, int b, int c, int d, int e);
void fn_80122108(float a, float b, float c, float d, float e, float f, int h, int id, Vec3* pos, int k, float g,
                 int id2);
void fn_8003F15C(int link, void* m, int a, int b, int c, float f);
int fn_80183DD0();
int fn_802A1D04();
}

// Range under which a hit on the owner's own object is ignored.
extern "C" float lbl_804D3CD0 = 100.0f;
// Extra effect switch, set by fn_802D1D7C.
extern "C" int lbl_804D3CD4 = 1;

extern "C" void fn_802D1D7C(int on) {
    lbl_804D3CD4 = on;
}

extern "C" bool fn_802D1D84(const void* behp, void* hostp) {
    const BehInst* beh = (const BehInst*)behp;
    BehHost* host = (BehHost*)hostp;
    SweepCtx ctx;
    int box[6];
    SweepHit hit;
    float f;

    ctx.hit = &hit;
    ctx.id = -1;
    if (((host->id >> 24) & 0xFF) == 2) {
        ctx.id = -1;
    } else {
        ctx.id = host->id;
    }
    box[0] = host->target.x;
    box[1] = host->target.y;
    box[2] = host->target.z;
    box[3] = host->pos.x;
    box[4] = host->pos.y;
    box[5] = host->pos.z;
    if (fn_8001F928(host, box, 0x12002000, fn_80183DD0, &ctx) != 0) {
        if (beh->hooks != 0 && beh->hooks->blocked != 0) {
            return beh->hooks->blocked(beh, host, &hit) == 0;
        }
        if (hit.obj != 0 && hit.obj->handle == host->id && host->range < lbl_804D3CD0) {
            return true;
        }
        host->pos.x = host->target.x;
        host->pos.y = host->target.y;
        host->pos.z = host->target.z;
        host->cell[0] = host->target.x;
        host->cell[1] = host->target.y;
        host->cell[2] = host->target.z;
        if (fn_80049940()) {
            f = beh->countB * host->scale;
        } else {
            f = beh->countA * host->scale;
        }
        fn_80158C3C(&host->pos, 0x040A726F, -1, -1, -1, -1, -1);
        fn_80122108(beh->unk34, beh->unk38, f, 0.0f, beh->unk3C, beh->unk40, 0, host->id, &host->pos, beh->unk1C,
                    500.0f, host->id);
        fn_80122108(beh->unk34, beh->unk38, f, 0.0f, beh->unk3C, beh->unk40, 0, host->id, &host->pos, 0x2EFC66CA,
                    1000.0f, host->id);
        if (fn_802A1D04() == 3) {
            fn_80122108(beh->unk34, beh->unk38, 5680.0f, 0.0f, beh->unk3C, beh->unk40, 0, host->id, &host->pos,
                        0x403548D0, 1000.0f, host->id);
        } else if (lbl_804D3CD4 != 0) {
            fn_80122108(beh->unk34, beh->unk38, 15000.0f, 15000.0f, 0.15f, 0.1f, 0, host->id, &host->pos,
                        0xB9FC42F5, 500.0f, host->id);
        }
        if (hit.obj != 0) {
            ProjHitMsg msg;

            msg.host = host;
            msg.id = host->id;
            msg.unk14 = 0x76764749;
            msg.damage = 0.0f;
            msg.unk4C = beh->unk18;
            msg.vel.x = host->vel.x;
            msg.vel.y = host->vel.y;
            msg.vel.z = host->vel.z;
            msg.pos.x = hit.pos.x;
            msg.pos.y = hit.pos.y;
            msg.pos.z = hit.pos.z;
            msg.unk48 = hit.unk0C;
            msg.unk44 = hit.unk14;
            msg.normal.x = hit.normal.x;
            msg.normal.y = hit.normal.y;
            msg.normal.z = hit.normal.z;
            msg.unk40 = hit.unk18;
            msg.unk3C = hit.unk10;
            msg.obj = hit.obj;
            hit.obj->handler(0x407, &msg);
        }
        return false;
    }
    return true;
}

extern "C" void fn_802D21C4(void* behp, void* hostp) {
    BehHost* host = (BehHost*)hostp;

    if (host->link != -1) {
        Mtx34 m;
        ActorGetMatrix(&m, (Actor*)host);
        fn_8003F15C(host->link, &m, 1, 0, 0, 1.0f);
    }
}

// Behaviour descriptor: {hash, 0, update, 0, 0, 0, draw, 0, 0, 0}.
struct BehDesc {
    u32 hash;
    u32 unk04;
    bool (*update)(const void* beh, void* host);
    u32 unk0C;
    u32 unk10;
    u32 unk14;
    void (*draw)(void* beh, void* host);
    u32 unk1C;
    u32 unk20;
    u32 unk24;
};

extern "C" BehDesc lbl_803C5328 = {
    0x65130EF6, 0, fn_802D1D84, 0, 0, 0, fn_802D21C4, 0, 0, 0,
};
