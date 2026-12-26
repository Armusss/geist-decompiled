// u_802D3090.cpp (0x802D3090-0x802D36E4): a hashed behaviour (table lbl_803C53E0, hash 0x3194066B).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .sdata2 pool 0x804DB0C0-0x804DB0E0 (0.0f duplicated
// in the neighbours); table lbl_803C53E0 points only at functions in this range.

#include <dolphin/types.h>
#include "game/types.h"
#include <string.h>
#include "game/fabs.h"

struct Actor;

// The object the projectile homes on (only the fields used here).
struct HomeTarget {
    u8 pad00[0x24];
    IVec3 cell;           // 0x24
    u8 pad30[0x8];
    int handle;           // 0x38
};

// The host object the behaviour runs on (only the fields used here).
void ActorGetMatrix(Mtx34* m, const Actor* a);
void TrailDestroy(int trail);
void VFree(void* p);
struct BehHost {
    u8 pad00[0x24];
    IVec3 cell;           // 0x24
    u8 pad30[0x8];
    int handle;           // 0x38
    u8 pad3C[0x2C];
    Vec3 pos;             // 0x68
    Vec3 rot;             // 0x74
    Vec3 vel;             // 0x80
    u8 pad8C[0x28];
    Vec3 target;          // 0xB4
    u8 padC0[0x8];
    int link;             // 0xC8
    int id;               // 0xCC
    u8 padD0[0x14];
    HomeTarget* home;     // 0xE4
    float scale;          // 0xE8
    u8 padEC[0x4];
    void* trail;            // 0xF0: the TrailRef while the behaviour runs
};

struct TrailRef {
    int handle;
    int unk04;
};

struct BehInst;

struct BehHooks {
    void* unk00[3];
    int (*blocked)(const BehInst* beh, BehHost* host, void* hit);  // 0x0C
};

struct BehInst {
    int unk00;
    int damageA;          // 0x04
    int damageB;          // 0x08
    float factorA;        // 0x0C
    float factorB;        // 0x10
    u8 pad14[0x4];
    float unk18;          // 0x18
    int unk1C;            // 0x1C
    u8 pad20[0xC];
    int unk2C;            // 0x2C
    int trailAsset;       // 0x30
    u8 pad34[0x10];
    BehHooks* hooks;      // 0x44
};

struct HitTarget {
    u8 pad00[0x30];
    int (*handler)(int msg, void* data);  // 0x30
    u8 pad34[0x4];
    u32 handle;           // 0x38: top byte is the object kind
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

// Payload of message 0x412: an asset handle going in, a position coming back (0x40 bytes).
struct AimQuery {
    int unk00;
    int asset;            // 0x04
    u8 pad08[0x2C];
    IVec3 pos;            // 0x34
};

// Trail description passed to TrailCreate (0x3C bytes).
struct TrailDesc {
    int unk0;            // 0x00
    int owner;           // 0x04
    int asset;           // 0x08
    int segments;        // 0x0C
    float width;         // 0x10
    float unk14;         // 0x14
    char pad18[8];       // 0x18
    float unk20;         // 0x20
    float unk24;         // 0x24
    float unk28;         // 0x28
    float unk2C;         // 0x2C
    int texture;         // 0x30
    unsigned char color[3]; // 0x34
    char pad37[5];       // 0x37
};

void MtxSetEuler(Mtx34* m, const Vec3* rot);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void EulerNormalize(Vec3* dst, Vec3* src);
int AssetFind(u32 group, u32 name);
int TrailCreate(TrailDesc* desc);
void TrailDestroy(int trail);
void VFree(void* p);
void* VAlloc(int size);

extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
int fn_80049940();
void fn_8016D440(Vec3* out, Vec3* in);
void fn_8016D614(Vec3* out, Vec3* a, Vec3* b);
void fn_8016D4EC(Vec3* out, Vec3* e);
void fn_8016F120(int a, IVec3* pos);
float fn_800E1020(Vec3* v);
void fn_800E1098(Vec3* out, Vec3* in, float length);
void fn_8003F15C(int link, void* m, int a, int b, int c, float f);
int fn_80183DD0();
}

// Turn rate of the homing shot.
extern "C" float lbl_804D3CD8 = 50.0f;

static inline float Clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }

extern "C" bool fn_802D3090(const void* behp, void* hostp, float dt) {
    const BehInst* beh = (const BehInst*)behp;
    BehHost* host = (BehHost*)hostp;
    SweepCtx ctx;
    Vec3 euler;
    Vec3 fwd;
    Vec3 delta;
    Vec3 turn;
    Vec3 dir;
    int box[6];
    SweepHit hit;

    ctx.hit = &hit;
    ctx.id = host->id;
    box[0] = host->target.x;
    box[1] = host->target.y;
    box[2] = host->target.z;
    box[3] = host->pos.x;
    box[4] = host->pos.y;
    box[5] = host->pos.z;
    fn_8016D440(&euler, &host->vel);
    host->rot.z = euler.z;
    if (host->home != 0) {
        HomeTarget* home = host->home;
        AimQuery q;
        PlaceF place;
        int x, y, z;

        q.asset = AssetFind(0xF1754BF2, 0x0021C5E0);
        if (SendMsg(home->handle, 0x412, &q) != 0) {
            x = q.pos.x;
            y = q.pos.y;
            z = q.pos.z;
        } else {
            x = home->cell.x;
            y = home->cell.y;
            z = home->cell.z;
        }
        x -= host->cell.x;
        y -= host->cell.y;
        z -= host->cell.z;
        delta.x = x;
        delta.y = y;
        delta.z = z;
        fn_8016D440(&turn, &delta);
        fn_8016D440(&dir, &host->vel);
        fn_8016D614(&turn, &turn, &dir);
        EulerNormalize(&turn, &turn);
        float angle = FAbs(turn.z) + FAbs(turn.x);
        float t = Clamp(0.001f * (lbl_804D3CD8 * dt) / angle, 0.0f, 1.0f);
        dir.z += turn.z * t;
        dir.x += turn.x * t;
        fn_8016D4EC(&fwd, &dir);
        MtxSetEuler((Mtx34*)&place, &dir);
        place.pos.x = host->cell.x;
        place.pos.y = host->cell.y;
        place.pos.z = host->cell.z;
        PlacementToMatrix((Mtx34*)host, &place);
        fn_800E1098(&host->vel, &fwd, fn_800E1020(&host->vel));
    }
    if (fn_8001F928(host, box, 0x12002000, fn_80183DD0, &ctx) != 0) {
        if (beh->hooks != 0 && beh->hooks->blocked != 0) {
            return beh->hooks->blocked(beh, host, &hit) == 0;
        }
        fn_8016F120(beh->unk2C, &hit.pos);
        if (hit.obj != 0) {
            ProjHitMsg msg;
            float damage;

            if (fn_80049940()) {
                damage = beh->damageB * host->scale;
                if ((int)(hit.obj->handle >> 24) == 2) {
                    damage *= beh->factorB;
                }
            } else {
                damage = beh->damageA * host->scale;
                if ((int)(hit.obj->handle >> 24) == 2) {
                    damage *= beh->factorA;
                }
            }
            msg.host = host;
            msg.id = host->id;
            msg.unk14 = beh->unk1C;
            msg.damage = damage;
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

extern "C" void fn_802D3554(void* behp, void* hostp) {
    BehHost* host = (BehHost*)hostp;

    if (host->link != -1) {
        Mtx34 m2;
        Mtx34 m;
        ActorGetMatrix(&m, (Actor*)host);
        ActorGetMatrix(&m2, (Actor*)host);
        fn_8003F15C(host->link, &m, 2, 0, 0, 1.0f);
    }
}

extern "C" void fn_802D35B8(void* behp, void* hostp) {
    BehHost* host = (BehHost*)hostp;

    void* p = host->trail;

    if (p != 0) {
        TrailRef* t = (TrailRef*)p;
        TrailDestroy(t->handle);
        VFree(t);
        host->trail = 0;
    }
}

extern "C" bool fn_802D3610(const void* behp, void* hostp) {
    const BehInst* beh = (const BehInst*)behp;
    BehHost* host = (BehHost*)hostp;
    TrailRef* t;
    TrailDesc d;

    t = (TrailRef*)VAlloc(8);
    host->trail = t;
    if (t == 0) {
        return false;
    }
    memset(&d, 0, sizeof(d));
    d.segments = 500;
    d.unk14 = 0.0f;
    d.unk20 = 1.0f;
    d.unk24 = 0.0f;
    d.unk28 = 50.0f;
    d.unk2C = 0.0f;
    d.texture = -3;
    d.color[0] = 0xFF;
    d.color[1] = 0x32;
    d.color[2] = 0x32;
    d.width = 30.0f;
    d.owner = host->handle;
    d.asset = beh->trailAsset;
    t->handle = TrailCreate(&d);
    return true;
}

// Behaviour descriptor: {hash, start, update, 0, 0, stop, draw, 0, 0, 0}.
struct BehDesc {
    u32 hash;
    bool (*start)(const void* beh, void* host);
    bool (*update)(const void* beh, void* host, float dt);
    u32 unk0C;
    u32 unk10;
    void (*stop)(void* beh, void* host);
    void (*draw)(void* beh, void* host);
    u32 unk1C;
    u32 unk20;
    u32 unk24;
};

extern "C" BehDesc lbl_803C53E0 = {
    0x3194066B, fn_802D3610, fn_802D3090, 0, 0, fn_802D35B8, fn_802D3554, 0, 0, 0,
};
