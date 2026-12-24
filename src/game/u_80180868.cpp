// u_80180868.cpp (0x80180868-0x80180F18), split from u_8017D794.
// Behaviour with descriptor 0x803A8568 (hash 0x712ED6C2; update fn_80180968, fn_80180868). Starts after the
// Hydragun descriptor's functions; fn_80180968 has its own int-to-float double (0x804D82C0 vs Hydragun 0x804D82A0).
// sdata2 0x804D82B0-0x804D82C8.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include "game/types.h"

struct Actor;

// The projectile object the behaviour runs on (only the fields used here).
struct BehHost {
    u8 pad00[0x68];
    Vec3 pos;             // 0x68
    Vec3 rot;             // 0x74
    Vec3 vel;             // 0x80
    u8 pad8C[0x28];
    Vec3 prev;            // 0xB4
    u8 padC0[0xC];
    int id;               // 0xCC
    u8 padD0[0x18];
    float scale;          // 0xE8
    void* trail;          // 0xEC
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
    float maxSpeed;       // 0x20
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

// Message 0x407 sent to the object that was hit (0x50 bytes).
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
void MtxSetEuler(Mtx34* m, const Vec3* rot);
int AssetFind(u32 group, u32 name);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void GunTrailEntryInit8017AFA4(void* block, void* sample, float dt);

extern "C" {
int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
int fn_80049940();
void fn_800E0E9C(int* out, int* in, int scale);
void fn_800E1098(void* out, void* in, float length);
void fn_8016D440(Vec3* out, Vec3* in);
int fn_80183F60();
int fn_80184080();
int fn_800391DC(int handle);
void fn_800390F4(int handle);
void fn_8003F15C(int link, void* m, int a, int b, int c, float f);

inline float Scaled(float a, float b) { return a * b; }

inline void Mtx33Scale(Mtx33* m, float s) {
    m->m[0][0] *= s;
    m->m[0][1] *= s;
    m->m[0][2] *= s;
    m->m[1][0] *= s;
    m->m[1][1] *= s;
    m->m[1][2] *= s;
    m->m[2][0] *= s;
    m->m[2][1] *= s;
    m->m[2][2] *= s;
}

void fn_80180868(void* behp, void* hostp) {
    BehHost* host = (BehHost*)hostp;
    PlaceF place;
    int h;

    MtxSetEuler((Mtx34*)&place, &host->rot);
    place.pos.x = host->pos.x;
    place.pos.y = host->pos.y;
    place.pos.z = host->pos.z;
    h = fn_800391DC(AssetFind(0x87DE5E6A, 0xA1DE86D1));
    // Scale written per element (user-approved exception 2026-12-11): a shared local makes CW create the product
    // before the m00 load (0.3f/m00 in f3/f1, retail f1/f3); retail's shape is what a scaling macro expands to.
    for (int r = 0; r < 3; r++) {
        place.rot.m[r][0] *= 0.3f * host->scale;
        place.rot.m[r][1] *= 0.3f * host->scale;
        place.rot.m[r][2] *= 0.3f * host->scale;
    }
    fn_8003F15C(h, &place, 1, 0, 0, 1.0f);
    fn_800390F4(h);
}

bool fn_80180968(const BehInst* beh, BehHost* host, float dt) {
    SweepCtx ctx1;
    SweepCtx ctx2;
    Vec3 delta;
    Vec3 step;
    Vec3 euler;
    int box1[6];
    int box2[6];
    PlaceF place;
    SweepHit hit1;
    SweepHit hit2;
    float x, y, z;
    float s;
    float max;

    host->prev.x = host->pos.x;
    host->prev.y = host->pos.y;
    host->prev.z = host->pos.z;
    ctx1.id = host->id;
    ctx1.hit = &hit1;
    box1[0] = host->pos.x;
    box1[1] = host->pos.y;
    box1[2] = host->pos.z;
    box1[3] = host->vel.x;
    box1[4] = host->vel.y;
    box1[5] = host->vel.z;
    fn_800E0E9C(&box1[3], &box1[3], 0x2000);
    box1[3] += box1[0];
    box1[4] += box1[1];
    box1[5] += box1[2];
    if (fn_8001F928(host, box1, 0x1200A000, fn_80183F60, &ctx1) != 0) {
        x = ctx1.hit->pos.x;
        y = ctx1.hit->pos.y;
        z = ctx1.hit->pos.z;
    } else {
        x = box1[3];
        y = box1[4];
        z = box1[5];
    }
    delta.x = x - host->pos.x;
    delta.y = y - host->pos.y;
    delta.z = z - host->pos.z;
    fn_800E1098(&delta, &delta, 8192.0f * dt / 1000.0f);
    max = beh->maxSpeed;
    host->vel.x += delta.x;
    host->vel.y += delta.y;
    host->vel.z += delta.z;
    if (host->vel.z * host->vel.z + (host->vel.x * host->vel.x + host->vel.y * host->vel.y) > max * max) {
        fn_800E1098(&host->vel, &host->vel, max);
    }
    s = dt / 1000.0f;
    step.x = host->vel.x * s;
    step.y = host->vel.y * s;
    step.z = host->vel.z * s;
    host->pos.x = host->vel.x + host->pos.x;
    host->pos.y = host->vel.y + host->pos.y;
    host->pos.z = host->vel.z + host->pos.z;
    fn_8016D440(&euler, &step);
    MtxSetEuler((Mtx34*)&place, &euler);
    place.pos.x = host->pos.x;
    place.pos.y = host->pos.y;
    place.pos.z = host->pos.z;
    PlacementToMatrix((Mtx34*)host, &place);
    ctx2.hit = &hit2;
    ctx2.id = host->id;
    box2[0] = host->prev.x;
    box2[1] = host->prev.y;
    box2[2] = host->prev.z;
    box2[3] = host->pos.x;
    box2[4] = host->pos.y;
    box2[5] = host->pos.z;
    if (fn_8001F928(host, box2, 0x1200A000, fn_80184080, &ctx2) != 0) {
        if (hit2.obj != 0) {
            ProjHitMsg msg;
            float damage;

            if (fn_80049940()) {
                damage = beh->damageB * host->scale;
                if ((int)(hit2.obj->handle >> 24) == 2) {
                    damage *= beh->factorB;
                }
            } else {
                damage = beh->damageA * host->scale;
                if ((int)(hit2.obj->handle >> 24) == 2) {
                    damage *= beh->factorA;
                }
            }
            msg.host = host;
            msg.unk14 = beh->unk1C;
            msg.damage = damage;
            msg.unk4C = beh->unk18;
            msg.vel.x = host->vel.x;
            msg.vel.y = host->vel.y;
            msg.vel.z = host->vel.z;
            msg.pos = hit2.pos;
            msg.unk48 = hit2.unk0C;
            msg.unk44 = hit2.unk14;
            msg.normal = hit2.normal;
            msg.unk40 = hit2.unk18;
            msg.unk3C = hit2.unk10;
            msg.obj = hit2.obj;
            msg.id = host->id;
            hit2.obj->handler(0x407, &msg);
            msg.unk14 = 0x2EFC66CA;
            hit2.obj->handler(0x407, &msg);
        }
        return false;
    } else {
        ActorGetMatrix((Mtx34*)&place, (Actor*)host);
        GunTrailEntryInit8017AFA4(host->trail, &place, dt);
        return true;
    }
}

// Behaviour descriptor: {hash, 0, update, 0, 0, 0, draw, 0, flags, 0}.
struct BehDesc {
    u32 hash;
    u32 unk04;
    bool (*update)(const BehInst* beh, BehHost* host, float dt);
    u32 unk0C;
    u32 unk10;
    u32 unk14;
    void (*draw)(void* beh, void* host);
    u32 unk1C;
    u32 flags;
    u32 unk24;
};

BehDesc lbl_803A8568 = {
    0x712ED6C2, 0, fn_80180968, 0, 0, 0, fn_80180868, 0, 1, 0,
};
}
