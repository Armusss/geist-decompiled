// u_8013CA38.cpp: the "ASR RIFLE" effect type. Only the create function is written so far; names are
// descriptive guesses and the code is matched against the retail DOL.

#include <dolphin/types.h>
#include "game/effect.h"
#include "game/types.h"
#include "game/msg.h"
#include "game/string.h"
#include <stdio.h>

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

struct SplineNameEntry {
    char* name;
    unsigned long group;
    unsigned long hash;
    int asset;
};

// HUD textures by file name.
SplineNameEntry lbl_803A4050[12] = {
    { "p:\\fear\\data\\hud\\CLOCK01.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\HOSTFLOAT01.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\HOSTLEAD01.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\HOSTKEY01.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\HOSTS01.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\GC_LOGO.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\effects\\blooddust\\ANI_BLOODDUST.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\Bonus3.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\Bonus6.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\Bonus9.tga", 0xF2E2BEB8 },
    { "P:\\Fear\\Data\\HUD\\radarexclaim.tga", 0xF2E2BEB8 },
    { "p:\\fear\\data\\hud\\HUDKEY.tga", 0xF2E2BEB8 },
};

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_80019A04();
void fn_8016EEF4(int handle);
void fn_800F86A0(int emitter);
}
void VFree(void* p);
int Fn80175D60(unsigned long arg);
int Fn800F8A98(u32);

void* VAlloc(int size);
void Fn800F840C(int emitter, int a, int b);
extern int lbl_804D4D28;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;
        type->hash = StrHash(name);
    }
    return type->hash;
}
struct AsrRifleDef {
    u8 pad00[0x4];
    int unk04;       // 0x04  ammunition item
    int unk08;       // 0x08  clip size
    float speed;     // 0x0C
    u8 pad10[0x4];
    int unk14;       // 0x14
    int charge;      // 0x18  added to AsrRifle.unk08 per shot
    int unk1C;       // 0x1C
    int maxCharge;   // 0x20
    u8 pad24[0x4];
    int unk28;       // 0x28
    int sparkFx;     // 0x2C
    int loopFx;      // 0x30
    u8 pad34[0x8];
    int reloadFx;    // 0x3C
    u8 pad40[0x8];
    int model;       // 0x48
    float recoil;    // 0x4C
    float unk50;     // 0x50
    u8 pad54[0x10];
    int unk64;       // 0x64  the same block for the grenades
    int unk68;       // 0x68
    float speed2;    // 0x6C
    float gravity2;  // 0x70
    int unk74;       // 0x74
    int charge2;     // 0x78
    u8 pad7C[0x4];
    int maxCharge2;  // 0x80
    u8 pad84[0xC];
    int grenadeFx;   // 0x90
    int reloadFx2;   // 0x94
    int model2;      // 0x98
    float recoil2;   // 0x9C
    u8 padA0[0x1C];
    int hud;         // 0xBC  HUD texture
};

// The gun's placement (only the fields read here).
struct AsrShot {
    u8 pad00[0x30];
    Vec3 pos;      // 0x30
    Vec3 dir;      // 0x3C
    int unk48;     // 0x48
    float unk4C;   // 0x4C
    u8 pad50[0x10];
};

struct AsrRifle {
    int unk00;
    float unk04;
    float unk08;
    float unk0C;
    float unk10;
    AsrRifleDef* def;
    int emitter;
    int unk1C;
    int unk20;
    float unk24;
    int unk28;
    u32 unk2C;         // 0x2C  owner handle
    u8 pad30[0x4];
    AsrShot shot;      // 0x34  the last message's shot block
    int unk94;
};

extern EffectType lbl_803A0F50;  // the "ASR RIFLE" type descriptor

extern EffectType lbl_803A0EF0;  // the "AsrGrenade" type descriptor
extern EffectType lbl_803A0F20;  // the "AsrBullet" type descriptor

extern "C" {
int SendMsg(int to, int msg, void* data);
int rand(void);
void fn_800E1098(void* out, void* in, float length);
float fn_800E1020(Vec3* v);
void fn_8016D440(Vec3* out, Vec3* in);
void fn_800C5E00(int a, int b, int c, int d, int e);
void fn_800B4C50(float* pos, int id, int a, int b, float f1, float f2);
void fn_80186A88(int owner, void* desc, int arg, int a, int b, float f);
void fn_800E0E9C(int* out, int* in, int scale);
}
struct Player;
void PlayerAnimOffUpdate(Player* player, float amount);
void ActorAim(int* out, const struct Actor* actor, int flag);
extern "C" void fn_8016EDD8(int handle, int* pos);
extern "C" int fn_800F7D28(int emitter, int id);
void* PlayerGetGunVec(void* owner);
void* FollowGetTargetObj(void* range);
extern "C" float fn_800CC2D0(struct AsrShooter* actor, int b, int c, int d);
extern "C" int fn_8001F928(void* obj, int* box, u32 mask, void* callback, void* ctx);
extern "C" int fn_80049940();
extern "C" int fn_8015B2A0(float dist, void* shot, u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1);
extern "C" double __frsqrte(double);
extern "C" float __fres(float);

// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (ps_rsqrte/ps_res); kept in C while the unit does not fully match (as u_80227DD8's FastSqrt).
inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

// Arguments of message 0x14967.
struct AsrFire {
    AsrShot* shot;  // 0x00
    float speed;    // 0x04
    float gravity;  // 0x08
    int animA;      // 0x0C
    int animB;      // 0x10
    int unk14;      // 0x14
    int unk18;      // 0x18
    int unk1C;      // 0x1C
    int unk20;      // 0x20
};

// Launch block (0x4C bytes) of a grenade.
struct AsrLaunch {
    Vec3 pos;          // 0x00
    Vec3 up;           // 0x0C
    Vec3 vel;          // 0x18
    Vec3 spin;         // 0x24
    Vec3 accel;        // 0x30
    u8 pad3C[0x10];    // 0x3C
};

// The shooting character (only the fields read here).
struct AsrShooter {
    u8 pad00[0x248];
    int model;              // 0x248
    u8 pad24C[0x24];
    char follow[0x19FC];    // 0x270
    int hasAnim;            // 0x1C6C
    int animA;              // 0x1C70
    int animB;              // 0x1C74
};

// The object the shooter has locked onto.
struct AsrTarget {
    u8 pad00[0x24];
    int pos[3];  // 0x24
};

// Query callback of the "AsrGrenade" type (descriptor 0x803A0EF0).
extern "C" u32 fn_8013CA38(EffectObj* obj, int msg) { return 0x3DA260F7; }

// Retail loads all three values before the first store (same helper as in u_8002A274 and u_80068004).
static inline void VecSet(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// Random value 0..1 (the same helper as in u_80064FD4, u_800D32E8 and u_802317E4).
static inline float RandUnit() { return (float)rand() / 32767.0f; }

// Message callback of the "AsrGrenade" type: message 0x14967 fires one grenade (same shape as
// u_800E39F4's fn_800E3A04).
extern "C" void fn_8013CACC(int arg, int busy, void* data, int owner);
extern "C" int fn_8013CA44(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8013CACC(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

// Fires one grenade: random spin, gravity from the fire message.  A player shooter adds the gun's velocity and
// plays the recoil animation; an AI shooter (busy == 1) lobs the grenade so that it lands on its target.
extern "C" void fn_8013CACC(int arg, int busy, void* data, int owner) {
    AsrShot* shot;
    AsrLaunch desc;
    Msg400 q;
    Msg400 q2;
    Vec3 up;

    EffectTypeHash(&lbl_803A0EF0);
    shot = ((AsrFire*)data)->shot;
    memset(&desc, 0, sizeof(desc));
    fn_800E1098(&desc.vel, &shot->dir, ((AsrFire*)data)->speed);
    desc.pos = shot->pos;
    fn_8016D440(&up, &shot->dir);
    desc.up = up;
    desc.spin.x = 800.0f * (rand() / 32767.0f) - 400.0f;
    desc.spin.y = 800.0f * (rand() / 32767.0f) - 400.0f;
    desc.spin.z = 800.0f * (rand() / 32767.0f) - 400.0f;
    VecSet(&desc.accel, 0.0f, 0.0f, -((AsrFire*)data)->gravity);
    if (busy == 0) {
        AsrShooter* t;
        Vec3* g;
        SendMsg(arg, 0x400, &q);
        t = (AsrShooter*)q.actor;
        g = (Vec3*)PlayerGetGunVec(t);
        {
            float x = g->x;
            float y = g->y;
            float z = g->z;
            x *= 1000.0f;
            y *= 1000.0f;
            z *= 1000.0f;
            desc.vel.x += x;
            desc.vel.y += y;
            desc.vel.z += z;
        }
        if (t->hasAnim == 0) {
            fn_800C5E00(t->model, 1, ((AsrFire*)data)->animA, ((AsrFire*)data)->animB, 0);
        } else {
            fn_800C5E00(t->model, 1, t->animA, t->animB, 0);
        }
        if (q.flags & 2) {
            fn_800B4C50(&shot->pos.x, arg, 1, 0, 1000.0f, 32000.0f);
        }
    } else if (busy == 1) {
        AsrShooter* t;
        AsrTarget* target;
        SendMsg(arg, 0x400, &q2);
        t = (AsrShooter*)q2.actor;
        target = (AsrTarget*)FollowGetTargetObj(t->follow);
        if (target != 0) {
            Vec3 d;
            float t1;
            float t2sq;
            float t2;
            desc.vel.x = 0.0f;
            desc.vel.y = 0.0f;
            desc.vel.z = 2000.0f;
            d.x = target->pos[0];
            d.y = target->pos[1];
            d.z = target->pos[2];
            d.x -= desc.pos.x;
            d.y -= desc.pos.y;
            d.z -= desc.pos.z;
            d.z = 0.0f;
            float height = fn_800CC2D0(t, 0, 0, 0) - desc.pos.z;
            t1 = -(desc.vel.z / desc.accel.z);
            t2sq = (height - 0.5f * desc.vel.z * t1) / (0.5f * desc.accel.z);
            t2 = FastSqrt(t2sq);
            float dist = fn_800E1020(&d);
            float time = t1 + t2;
            d.z = 0.0f;
            fn_800E1098(&d, &d, dist / time);
            desc.vel.x += d.x;
            desc.vel.y += d.y;
            desc.vel.z += d.z;
        }
    }
    fn_80186A88(owner, &desc, arg, shot->unk48, 0, shot->unk4C);
}

// Query callback of the "AsrBullet" type (descriptor 0x803A0F20).
extern "C" u32 fn_8013CF30(EffectObj* obj, int msg) { return 0x3DA260F7; }

// Message callback of the "AsrBullet" type: message 0x14967 fires one bullet.
extern "C" void fn_8013CFC4(int arg, int busy, void* data, int owner);
extern "C" int fn_8013CF3C(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8013CFC4(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

// A 0x48-byte hit record, copied out whole by the collision callback (laid out like u_8022CE78's
// QueryBlock48, whose copy has the same paired word moves).
struct QueryBlock48 {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;  // 0x00
    int p0[2];   // 0x28
    int p1[2];   // 0x30
    int f10;     // 0x38
    int p2[2];   // 0x3C
    int f11;     // 0x44
};

extern "C" u32 fn_8013D450(QueryBlock48* src, QueryBlock48* dst) {
    *dst = *src;
    return 1;
}

// The record filled by the line query (copied out by fn_8013D450).
struct AsrHitObj {
    u8 pad00[0x30];
    int (*handler)(int msg, void* data);  // 0x30
    u8 pad34[0x4];
    u32 handle;                           // 0x38
};

// Arguments of message 0x407 (damage) sent to the object that was hit.
struct AsrDamage {
    AsrHitObj* obj;  // 0x00
    void* shooter;   // 0x04
    int arg;         // 0x08
    float damage;    // 0x0C
    int unk10;       // 0x10
    int id;          // 0x14
    int point[3];    // 0x18
    int unk24[3];    // 0x24
    int vel[3];      // 0x30
    u8 unk3C[0x20];  // 0x3C  (size from the retail frame)
};

// Fires one bullet: an instant line query along the shot direction, damage to what it hits, then the tracer.
extern "C" void fn_8013CFC4(int arg, int busy, void* data, int owner) {
    float dist = 16384.0f;
    AsrShot* shot;
    AsrLaunch desc;
    QueryBlock48 hit;
    AsrDamage msg;
    Msg400 q;
    Msg400 q2;
    int box[6];
    Vec3 up;
    Vec3 d;

    EffectTypeHash(&lbl_803A0F20);
    shot = ((AsrFire*)data)->shot;
    memset(&desc, 0, sizeof(desc));
    fn_800E1098(&desc.vel, &shot->dir, ((AsrFire*)data)->speed);
    desc.pos = shot->pos;
    fn_8016D440(&up, &shot->dir);
    desc.up = up;
    if (busy == 0) {
        AsrShooter* t;
        Vec3* g;
        SendMsg(arg, 0x400, &q);
        t = (AsrShooter*)q.actor;
        g = (Vec3*)PlayerGetGunVec(t);
        {
            float x = g->x;
            float y = g->y;
            float z = g->z;
            x *= 1000.0f;
            y *= 1000.0f;
            z *= 1000.0f;
            desc.vel.x += x;
            desc.vel.y += y;
            desc.vel.z += z;
        }
        if (t->hasAnim == 0) {
            fn_800C5E00(t->model, 1, ((AsrFire*)data)->animA, ((AsrFire*)data)->animB, 0);
        } else {
            fn_800C5E00(t->model, 1, t->animA, t->animB, 0);
        }
        if (q.flags & 2) {
            fn_800B4C50(&shot->pos.x, arg, 1, 0, 1000.0f, 32000.0f);
        }
    }
    SendMsg(arg, 0x400, &q2);
    box[0] = (int)shot->pos.x;
    box[1] = (int)shot->pos.y;
    box[2] = (int)shot->pos.z;
    box[3] = (int)shot->dir.x;
    box[4] = (int)shot->dir.y;
    box[5] = (int)shot->dir.z;
    fn_800E0E9C(&box[3], &box[3], 0x3E800);
    box[3] = box[0] + box[3];
    box[4] = box[1] + box[4];
    box[5] = box[2] + box[5];
    if (fn_8001F928(q2.actor, box, 0x10002000, (void*)fn_8013D450, &hit) != 0) {
        if ((AsrHitObj*)hit.f0 != 0) {
            float damage;
            if (fn_80049940() != 0) {
                damage = 5100.0f * shot->unk4C;
            } else {
                damage = 5100.0f * shot->unk4C;
                if ((int)(((AsrHitObj*)hit.f0)->handle >> 24) == 2) {
                    damage *= 1.2f;
                }
            }
            msg.obj = (AsrHitObj*)hit.f0;
            msg.shooter = q2.actor;
            msg.arg = arg;
            msg.damage = damage;
            msg.id = 0x403548D0;
            msg.point[0] = hit.p1[0];
            msg.point[1] = hit.p1[1];
            msg.point[2] = hit.f10;
            msg.vel[0] = (int)desc.vel.x;
            msg.vel[1] = (int)desc.vel.y;
            msg.vel[2] = (int)desc.vel.z;
            msg.obj->handler(0x407, &msg);
        }
        d.x = hit.p1[0];
        d.y = hit.p1[1];
        d.z = hit.f10;
        d.x -= shot->pos.x;
        d.y -= shot->pos.y;
        d.z -= shot->pos.z;
        dist = fn_800E1020(&d);
    }
    fn_8015B2A0(dist, shot, 0x77, 0x39, 0xF0, 0x77, 0x39, 0xF0);
}

// "ASR RIFLE" reset callback.
extern "C" void fn_8013D4E8(EffectObj* obj) {
    AsrRifle* g = (AsrRifle*)obj->data;
    g->unk00 = 0;
    if (g->unk28 != -1) {
        fn_8016EEF4(g->unk28);
    }
}

// Moves a playing sound to the gun's aim point.  The handle test is made again after the caller's
// identical one (retail compares once and branches twice), so this was an inline.
static inline void AsrSoundFollow(int sound, int owner) {
    Msg400 q;
    int pos[3];

    if (sound != -1 && owner != -1) {
        if (SendMsg(owner, 0x400, &q) != 0 && q.actor != 0) {
            ActorAim(pos, (Actor*)q.actor, 1);
            fn_800E0E9C(pos, pos, 0x3E8);
            pos[0] += ((AsrTarget*)q.actor)->pos[0];
            pos[1] += ((AsrTarget*)q.actor)->pos[1];
            pos[2] += ((AsrTarget*)q.actor)->pos[2];
            fn_8016EDD8(sound, pos);
        }
    }
}

// "ASR RIFLE" update callback: reload, sound position, recoil decay and the owner's animation offset.
extern "C" void fn_8013D520(EffectObj* obj, float dt) {
    AsrRifle* g = (AsrRifle*)obj->data;
    AsrRifleDef* def = g->def;
    int ammo = fn_800F7D28(g->emitter, g->unk20);

    if (g->unk00 == 1) {
        if (g->unk24 < 3.0f && ammo > 0) {
            g->unk24 += dt / 1000.0f;
            if (fn_800F7D28(g->emitter, g->unk20) < 1) {
                Fn800F840C(g->emitter, g->unk20, 1);
            }
            g->unk04 = 0.0f;
            g->unk1C = 0;
        } else {
            g->unk04 += dt;
        }
    }
    if (g->unk94 != -1) {
        AsrSoundFollow(g->unk94, g->unk2C);
    }
    if (g->unk08 > 0.0f) {
        g->unk08 -= 0.001f * dt * def->unk1C;
        g->unk08 = (g->unk08 > 0.0f) ? g->unk08 : 0.0f;
    }
    g->unk10 -= dt;
    g->unk10 = (g->unk10 > 0.0f) ? g->unk10 : 0.0f;
    if (g->unk0C > 0.0f && 0.0f == g->unk10) {
        float amount = def->unk50 * dt;
        if (amount <= 0.0f) {
            g->unk0C = 0.0f;
        }
        if (g->unk0C > amount) {
            if ((int)(g->unk2C >> 24) == 2) {
                Msg400 q;
                SendMsg(g->unk2C, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.actor, -amount);
            }
            g->unk0C -= amount;
        } else {
            if ((int)(g->unk2C >> 24) == 2) {
                Msg400 q;
                SendMsg(g->unk2C, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.actor, -g->unk0C);
            }
            g->unk0C = 0.0f;
        }
    }
}

// "ASR RIFLE" query callback: ammunition and reload state.
extern "C" u32 fn_8013D7B8(EffectObj* obj, int msg) {
    AsrRifle* g = (AsrRifle*)obj->data;
    AsrRifleDef* def = g->def;

    switch (msg) {
    case 0x96224FCC:
    case 0x0020EE36:
        if (fn_800F7D28(g->emitter, g->unk20)) {
            return 0x04A3E183;
        }
        if (fn_800F7D28(obj->emitter, def->unk04)) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x0D19E338:
        if (g->unk00 == 1) {
            return 0x04A3E183;
        }
        return 0x3DA260F7;
    case 0xE6B71BCC:
        if (def->unk08 == fn_800F7D28(g->emitter, g->unk20)) {
            return 0x4848CA1E;
        }
        if (fn_800F7D28(obj->emitter, def->unk04)) {
            return 0x04A3E183;
        }
        return 0x11D2C025;
    case 0xF829DB93:
    case 0x42E50A3D:
        if (fn_800F7D28(g->emitter, def->unk64)) {
            return 0x04A3E183;
        }
        if (fn_800F7D28(obj->emitter, def->unk64)) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x9791AF51:
        if (g->unk00 == 2) {
            return 0x04A3E183;
        }
        return 0x3DA260F7;
    case 0x968CBE3D:
        if (def->unk68 == fn_800F7D28(g->emitter, def->unk64)) {
            return 0x4848CA1E;
        }
        if (fn_800F7D28(obj->emitter, def->unk64)) {
            return 0x04A3E183;
        }
        return 0x11D2C025;
    case 0x6FAB23FE: {
        float t;

        if (g->unk00 != 1 && g->unk00 != 2) {
            return 0x3DA260F7;
        }
        t = g->unk24 / 3.0f;
        if (t < 0.5f) {
            return 0x7183F329;
        }
        if (t < 1.0f) {
            return 0x7183F5A1;
        }
        return 0xBEF8884D;
    }
    }
    return 0x3DA260F7;
}

// One HUD element's placement for each screen layout.
struct HudLayout {
    int x, y, w, h;  // 0x00
    u8 r, g, b, a;   // 0x10
};

extern "C" {
int fn_8016F120(int fx, int* pos);
void fn_8016F118(int handle, int a, int b);
int FxStart(int fx, int a, int b);
int fn_800F8AF4(int item);
int fn_8013EB40(u32 key, HudLayout* out);
void fn_80163824(int player, u32 id, int a, int b, int c);
void fn_80163854(int player, int elem, int texture);
void fn_8000F550(short* ids, int count);
}
extern "C" int fn_800F825C(int emitter, int id, int count);
int Fn800F7F5C(int a, int b, int msg, int arg, void* data, float dt);
int PlayerGetPossessor(int arg);
int AssetFind(u32 table, u32 key);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void TextureLoad(short* ids, int count);
void GhostShotDrawBeam(int tex, float t, float v0, float v1, float u0, float u1, int x, int y, int w, int h, u8 r,
                       u8 g, u8 b, u8 a);
void GhostShotDrawSprite(int tex, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a, float s0, float t0, float s1,
                         float t1);

struct AsrColor {
    u8 r, g, b, a;
};
extern AsrColor lbl_803A0F7C[3];  // grenade HUD colours: full, half, almost empty

// The HUD element handed to message 0x0B59E861 (only the field written here).
struct AsrHudElem {
    u8 pad00[0x84];
    int texture;  // 0x84
};

inline float Min(float a, float b) { return a < b ? a : b; }

// Starts a sound at a position (the same helper as in u_800E2414 and the other guns; four expansions here).
inline int FxStartAt(int fx, Vec3* p) {
    int pos[3];
    int h;
    if (p) {
        pos[0] = p->x;
        pos[1] = p->y;
        pos[2] = p->z;
        h = fn_8016F120(fx, pos);
        fn_8016F118(h, 0, 100000);
    } else {
        h = FxStart(fx, 0, 0);
    }
    return h;
}

// Script query with an integer reply (the same helper as in the other guns).
inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

// "ASR RIFLE" message callback: single shots and the held trigger, grenades, both reloads, HUD, model loading.
extern "C" int fn_8013DA7C(EffectObj* obj, int msg, int arg, void* data, float dt) {
    AsrRifle* g = (AsrRifle*)obj->data;
    AsrRifleDef* def = g->def;
    int busy = Fn80175D60(arg);

    g->unk2C = arg;
    switch (msg) {
    case 0x0020EE36:
        if (g->unk00 == 1) {
            memcpy(&g->shot, data, sizeof(AsrShot));
        } else {
            AsrFire fire;
            Msg400 q;
            int kind;

            g->unk1C = 1;
            g->unk08 += def->charge;
            g->unk08 = Min(g->unk08, def->maxCharge);
            kind = (u32)arg >> 24;
            if (kind == 2) {
                SendMsg(arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.actor, def->recoil);
                g->unk0C += def->recoil;
                g->unk10 = 300.0f;
            }
            fire.shot = (AsrShot*)data;
            fire.speed = def->speed;
            fire.animA = def->unk14;
            fire.animB = (int)g->unk08;
            fire.unk18 = def->unk28;
            fire.unk1C = def->sparkFx;
            ((AsrShot*)data)->unk4C *= 0.4f * (1.0f + g->unk24 * g->unk24);
            if (fn_80019A04() - lbl_804D4D28 >= 3 && kind == 2) {
                FxStartAt(def->sparkFx, &fire.shot->pos);
                lbl_804D4D28 = fn_80019A04();
            }
            Fn800F7F5C(g->emitter, def->unk04, 0x14967, arg, &fire, dt);
            g->unk04 = 0.0f;
        }
        return 1;
    case 0x96224FCC: {
        int pos[3];

        if (g->unk00 != 1) {
            g->unk00 = 1;
            g->unk24 = 0.0f;
        }
        memcpy(&g->shot, data, sizeof(AsrShot));
        pos[0] = (int)g->shot.pos.x;
        pos[1] = (int)g->shot.pos.y;
        pos[2] = (int)g->shot.pos.z;
        g->unk28 = fn_8016F120(def->loopFx, pos);
        return 1;
    }
    case 0x315A1A7F:
        memcpy(&g->shot, data, sizeof(AsrShot));
        g->unk1C = 1;
        if (g->unk28 != -1) {
            int pos[3];

            pos[0] = (int)g->shot.pos.x;
            pos[1] = (int)g->shot.pos.y;
            pos[2] = (int)g->shot.pos.z;
            fn_8016EDD8(g->unk28, pos);
        }
        return 1;
    case 0x0D19E338:
        g->unk00 = 0;
        fn_8016EEF4(g->unk28);
        return 1;
    case 0xE6B71BCC: {
        int ammo;
        int spare;
        int n;
        int r;

        g->unk1C = 1;
        ammo = fn_800F7D28(g->emitter, g->unk20);
        if (ammo == def->unk08) {
            return 0;
        }
        spare = fn_800F7D28(obj->emitter, def->unk04);
        if (spare == 0) {
            return 0;
        }
        n = spare < 1 ? spare : 1;
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk04, n);
        }
        Fn800F840C(g->emitter, g->unk20, def->unk08 - ammo);
        return 1;
    }
    case 0xF829DB93:
        if (g->unk00 == 2) {
            memcpy(&g->shot, data, sizeof(AsrShot));
        } else {
            AsrFire fire;
            Msg400 q;

            g->unk1C = 1;
            if (fn_800F7D28(g->emitter, def->unk64) == 0) {
                return 0;
            }
            g->unk08 += def->charge2;
            g->unk08 = Min(g->unk08, def->maxCharge2);
            if ((int)((u32)arg >> 24) == 2) {
                SendMsg(arg, 0x400, &q);
                PlayerAnimOffUpdate((Player*)q.actor, def->recoil2);
                g->unk0C += def->recoil2;
                g->unk10 = 300.0f;
            }
            fire.shot = (AsrShot*)data;
            fire.speed = def->speed2;
            fire.gravity = def->gravity2;
            fire.animA = def->unk74;
            fire.animB = (int)g->unk08;
            Fn800F7F5C(g->emitter, def->unk64, 0x14967, arg, &fire, dt);
            g->unk94 = FxStartAt(def->grenadeFx, &fire.shot->pos);
            fn_800F825C(g->emitter, def->unk64, 1);
        }
        return 1;
    case 0x42E50A3D:
        if (g->unk00 != 2) {
            g->unk00 = 2;
        }
        memcpy(&g->shot, data, sizeof(AsrShot));
        return 1;
    case 0x9791AF51:
        g->unk00 = 0;
        return 1;
    case 0x968CBE3D: {
        int ammo;
        int spare;
        int n;
        int r;

        g->unk1C = 1;
        ammo = fn_800F7D28(g->emitter, def->unk64);
        if (ammo == def->unk68) {
            return 0;
        }
        spare = fn_800F7D28(obj->emitter, def->unk64);
        if (spare == 0) {
            return 0;
        }
        n = spare < def->unk68 - ammo ? spare : def->unk68 - ammo;
        Query(&r, arg, 0x41E, 0x5A32795A);
        if (r == 0) {
            fn_800F825C(obj->emitter, def->unk64, n);
        }
        Fn800F840C(g->emitter, def->unk64, n);
        return 1;
    }
    case 0x8FDD7599: {
        AsrShot* shot;

        shot = (AsrShot*)data;
        g->unk1C = 1;
        g->unk94 = FxStartAt(def->reloadFx, &shot->pos);
        return 1;
    }
    case 0xBC78F550: {
        AsrShot* shot;

        shot = (AsrShot*)data;
        g->unk1C = 1;
        g->unk94 = FxStartAt(def->reloadFx2, &shot->pos);
        return 1;
    }
    case 0x0B59E861: {
        AsrColor colors[2] = {{0xFF, 0x00, 0xFF, 0x00}, {0x33, 0x33, 0xD0, 0x00}};
        HudLayout box;
        int flash = 0;
        int count;
        int level;
        int tex;
        float ratio;

        if (busy != 0) {
            return 1;
        }
        ((AsrHudElem*)data)->texture = def->hud;

        // Clip bar; it flashes while the held trigger is empty.
        fn_8013EB40(fn_800F8AF4(def->unk04), &box);
        if (g->unk04 > 150.0f) {
            flash = 1;
            g->unk04 = 1.0f;
        }
        if (0.0f == g->unk04) {
            flash = 0;
        }
        count = fn_800F7D28(g->emitter, g->unk20) - 1;
        if (count < 0) {
            count = 0;
        }
        GhostShotDrawBeam(-3, 0.75f, 1.0f, 0.125f, 1.0f, (float)count / def->unk08, box.x, box.y, box.w,
                          box.h, colors[flash].r, colors[flash].g, colors[flash].b, box.a);

        int player = PlayerGetPossessor(arg);
        int spare = fn_800F7D28(obj->emitter, def->unk04);
        int ammo = fn_800F7D28(g->emitter, def->unk04);
        fn_80163824(player, 0x878DC2AD, spare, ammo, def->unk08);
        player = PlayerGetPossessor(arg);
        fn_80163854(player, player + 0x1508, def->hud);

        // Grenade bar: a dimmed full bar, then one third for each grenade left.
        fn_8013EB40(fn_800F8AF4(def->unk64), &box);
        count = fn_800F7D28(g->emitter, def->unk64);
        ratio = (float)count / def->unk68;
        level = 0;
        if (ratio <= 0.5f) {
            level = 1;
        }
        if (ratio <= 0.25f) {
            level = 2;
        }
        tex = AssetFind(0xF2E2BEB8, 0x935CB503);
        if (tex >= 0) {
            GhostShotDrawSprite(tex, box.x, box.y + 3, box.w, box.h, lbl_803A0F7C[level].r / 4u,
                                lbl_803A0F7C[level].g / 4u, lbl_803A0F7C[level].b / 4u, box.a, 1.0f, 0.5f, 1.0f,
                                0.999f);
        }
        tex = AssetFind(0xF2E2BEB8, 0x935CB503);
        if (tex >= 0 && count > 0) {
            int shown = count < 3 ? count : 3;
            GhostShotDrawSprite(tex, box.x, box.y + 3, box.w, box.h, lbl_803A0F7C[level].r, lbl_803A0F7C[level].g,
                                lbl_803A0F7C[level].b, box.a, 1.0f, 0.5f, 1.0f, 0.333f * (float)shown);
        }
        return 1;
    }
    case 0xE452286F: {
        int player = PlayerGetPossessor(arg);
        short models[2];
        short textures[2];

        models[0] = def->model;
        models[1] = def->model2;
        textures[0] = AssetFind(0xF2E2BEB8, 0x935CB503);
        textures[1] = AssetFind(0xF2E2BEB8, 0x6A8C4654);
        if ((int)data == 1) {
            ModelLoadIds(models, 2);
            TextureLoad(textures, 2);
        } else {
            ModelFreeIds(models, 2);
            fn_8000F550(textures, 2);
        }
        fn_80163854(player, player + 0x1508, def->hud);
        return 1;
    }
    case 0x141109BD: {
        short models[2];

        models[0] = def->model;
        models[1] = def->model2;
        if ((int)data == 1) {
            ModelLoadIds(models, 2);
        } else {
            ModelFreeIds(models, 2);
        }
        return 1;
    }
    }
    return 0;
}

// "ASR RIFLE" destroy callback.
extern "C" void fn_8013E7B4(EffectObj* obj) {
    AsrRifle* g = (AsrRifle*)obj->data;
    if (g->unk28 != -1) {
        fn_8016EEF4(g->unk28);
    }
    fn_800F86A0(g->emitter);
    VFree(g);
}

void* AsrRifleCreate(int a, int id) {
    EffectType* type = &lbl_803A0F50;
    AsrRifle* g;

    EffectTypeHash(type);
    g = (AsrRifle*)VAlloc(sizeof(AsrRifle));
    memset(g, 0, sizeof(AsrRifle));
    if (g == 0) {
        return 0;
    }
    g->def = (AsrRifleDef*)fn_800EB21C(id);
    g->unk20 = Fn800F8A98(0xB1F8B047);
    g->unk04 = 0.0f;
    g->unk28 = -1;
    g->unk24 = 0.0f;
    g->unk1C = 1;
    g->unk00 = 0;
    g->unk94 = -1;
    g->unk0C = 0.0f;
    g->unk10 = 0.0f;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    lbl_804D4D28 = fn_80019A04();
    Fn800F840C(g->emitter, g->unk20, g->def->unk08);
    Fn800F840C(g->emitter, g->def->unk04, 1);
    Fn800F840C(g->emitter, g->def->unk64, g->def->unk68);
    return g;
}


extern float lbl_804D2E88;

extern "C" float fn_8013E988(void) { return lbl_804D2E88; }

extern "C" void fn_8013E990(float v) { lbl_804D2E88 = v; }

struct HudLayoutEntry {
    int unk0;           // 0x00
    u32 key;            // 0x04
    HudLayout mode[6];  // 0x08: full, top, bottom (4:3), then the same for widescreen
};

extern HudLayoutEntry lbl_803A0F88[81];
extern int gWideScreen;
extern "C" {
int fn_800C5E6C(void);
int fn_802A1E90(void);
int fn_800FC3B8(int condition);
}
int ActorCount();

// The same table for the ten layouts of the second HUD set.
struct HudLayoutEntry10 {
    int unk0;            // 0x00
    u32 key;             // 0x04
    HudLayout mode[10];  // 0x08: 1-4 players (4:3), the same for widescreen, then two special 3-player layouts
};
extern HudLayoutEntry10 lbl_803A3808[10];

// Looks the HUD element `key` up in the second table for the current player count.
extern "C" int fn_8013E998(u32 key, HudLayout* out) {
    int player = fn_800C5E6C();
    int count = ActorCount();
    int mode = 0;
    int ws = gWideScreen;
    int wide;
    int i;

    if (player != -1) {
        switch (count) {
        case 1:
            mode = 0;
            break;
        case 2:
            mode = 1;
            break;
        case 3:
            mode = 2;
            break;
        case 4:
            mode = 3;
            break;
        }
    }
    wide = 0;
    if (ws != 0) {
        wide = 4;
    }
    mode += wide;
    if (count == 3 && fn_800FC3B8(4) != 0) {
        if (ws != 0) {
            mode = 9;
        } else {
            mode = 8;
        }
    }
    for (i = 0; i < 10; i++) {
        if (key == lbl_803A3808[i].key) {
            *out = lbl_803A3808[i].mode[mode];
            out->a = (int)(out->a * lbl_804D2E88);
            return 1;
        }
    }
    return 0;
}

// fn_8013F8E8 calls this one, so it was not auto-inlined there.
#pragma auto_inline off
// Looks the HUD element `key` up for the current split-screen layout; the alpha is scaled by
// lbl_804D2E88 (fn_8013E988/fn_8013E990).
extern "C" int fn_8013EB40(u32 key, HudLayout* out) {
    int player = fn_800C5E6C();
    int count = fn_802A1E90();
    int ws = gWideScreen;
    int wide;
    int mode = 0;
    int i;

    if (player != -1) {
        switch (count) {
        case 1:
        case 5:
            mode = 1;
            break;
        case 3:
            mode = 2;
            break;
        case 2:
            mode = 2;
            break;
        case 4:
        case 6:
            if (player == 0) {
                mode = 1;
            } else {
                mode = 2;
            }
            break;
        }
    }
    wide = 0;
    if (ws != 0) {
        wide = 3;
    }
    mode += wide;
    for (i = 0; i < 81; i++) {
        if (key == lbl_803A0F88[i].key) {
            *out = lbl_803A0F88[i].mode[mode];
            out->a = (int)(out->a * lbl_804D2E88);
            return 1;
        }
    }
    return 0;
}

#pragma auto_inline on

extern "C" void fn_8013ECCC(void) {}

static inline int HuntClamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float HuntClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

extern "C" void fn_8013EFB8(void) {}

// The hunt-mode state and settings (shared with u_80140A30, which names the fields).
struct HuntState {
    int state;          // 0x00
    float unk4;         // 0x04
    float timer;        // 0x08
    int reg[8];         // 0x0C
    float scores[8];    // 0x2C
    int slot;           // 0x4C
};

struct HuntConf {
    int unk0;           // 0x00
    int unk4;           // 0x04
    int enabled;        // 0x08
    int startTime;      // 0x0C
    int limit;          // 0x10
};

extern HuntState lbl_8046D5B8;
extern HuntConf lbl_803A4028;
extern HuntConf lbl_803A403C;  // saved copy of lbl_803A4028
extern u32 lbl_804D2E90;
void StatSet(int stat, int index, int who, float value);
extern "C" void fn_8013F130(void);
extern "C" void fn_8013EFBC(int key);
extern u32 lbl_804D2E94[2];
extern int lbl_804D4D30;
extern "C" int fn_800FD3EC(void);

// Sends one hunt setting to the script variables (message 0x41D).
static inline void HuntSendSetting(int target, u32 hash, int value) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(target, 0x41D, &q);
}

// Reads (get != 0) or writes one hunt setting, named by its hash; writes are clamped and reported.
extern "C" int fn_8013ECD0(int get, QueryMsg* q) {
    int handled = 0;

    switch (q->hash) {
    case 0xA887EF89:
        if (get) {
            *(int*)&q->result = lbl_803A4028.enabled;
        } else {
            lbl_803A4028.enabled = HuntClamp(*(int*)&q->result, 0, 1);
        }
        handled = 1;
        break;
    case 0xA8F9C0EE:
        if (get) {
            *(int*)&q->result = lbl_803A4028.startTime;
        } else {
            lbl_803A4028.startTime = HuntClamp(*(int*)&q->result, 5, 1200);
        }
        handled = 1;
        break;
    case 0xD1DA12E7:
        if (get) {
            *(float*)&q->result = lbl_8046D5B8.unk4;
        } else {
            lbl_8046D5B8.unk4 = HuntClampF(*(float*)&q->result, 5000.0f, 1200000.0f);
        }
        handled = 1;
        break;
    case 0x7C09D03F:
        if (get) {
            *(int*)&q->result = lbl_803A4028.unk0;
        } else {
            lbl_803A4028.unk0 = HuntClamp(*(int*)&q->result, 1, 50);
        }
        handled = 1;
        break;
    case 0x3C682FD8:
        if (get) {
            *(int*)&q->result = lbl_803A4028.unk4;
        } else {
            lbl_803A4028.unk4 = HuntClamp(*(int*)&q->result, 1, 50);
        }
        handled = 1;
        break;
    case 0xBECAF63A:
        if (get) {
            *(int*)&q->result = lbl_803A4028.limit;
        } else {
            lbl_803A4028.limit = HuntClamp(*(int*)&q->result, 1, 60);
        }
        handled = 1;
        break;
    case 0x31809F6F:
        if (get) {
            *(int*)&q->result = lbl_804D2E90;
        } else {
            lbl_804D2E90 = *(int*)&q->result;
        }
        handled = 1;
        break;
    }
    if (handled != 0 && get == 0) {
        fn_8013EFBC(q->hash);
    }
    return handled;
}

// A hunt setting changed (key = the setting's name hash).
extern "C" void fn_8013EFBC(int key) {
    switch (key) {
    case 0xA8F9C0EE:
        lbl_8046D5B8.unk4 = 1000.0f * lbl_803A4028.startTime;
        break;
    case 0x31809F6F:
        fn_8013F130();
        return;
    case 0x7C09D03F:
        StatSet(0xE2D6A9C0, 1, 0, lbl_803A4028.unk0);
        break;
    case 0x3C682FD8:
        StatSet(0xE2D6A9C0, 1, 1, lbl_803A4028.unk4);
        break;
    }
    if (lbl_804D2E90 == 0x77297F71) {
        lbl_803A403C = lbl_803A4028;
    }
}

// Applies the hunt preset (default or custom) by sending each setting.
extern "C" void fn_8013F130(void) {
    int i;

    for (i = 0; i < 2; i++) {
        if (lbl_804D2E90 == lbl_804D2E94[i]) {
            lbl_804D4D30 = i;
            break;
        }
    }
    switch (lbl_804D2E90) {
    case 0x77297F71:
        HuntSendSetting(0x4B000000, 0xA887EF89, lbl_803A403C.enabled);
        HuntSendSetting(0x4B000000, 0xA267AD6C, fn_800FD3EC());
        HuntSendSetting(0x4B000000, 0x7C09D03F, lbl_803A403C.unk0);
        HuntSendSetting(0x4B000000, 0x3C682FD8, lbl_803A403C.unk4);
        break;
    case 0xC00D5BD1:
        HuntSendSetting(0x4B000000, 0xA887EF89, 1);
        HuntSendSetting(0x4B000000, 0xA267AD6C, fn_800FD3EC());
        HuntSendSetting(0x4B000000, 0x7C09D03F, 7);
        HuntSendSetting(0x4B000000, 0x3C682FD8, 7);
        break;
    }
}

struct Unk8013F8D8 {
    u8 pad00[0x38];
    int unk38;  // 0x38
};

extern "C" int fn_8013F8D8(Unk8013F8D8* p, int* out) {
    *out = p->unk38;
    return 1;
}

// The spawn description handed to fn_800A2DE8 (laid out like u_801289D0's BotSpawn).
struct HuntSpawn {
    u32 hash;        // 0x00
    int a;           // 0x04
    int b;           // 0x08
    int unk0C[3];    // 0x0C
    Vec3 pos;        // 0x18
    u8 rot[0x10];    // 0x24
};

// A per-model record returned by fn_8003A18C (only the height is read here).
struct HuntModelInfo {
    int unk0;
    int unk4;
    int height;      // 0x08
};

struct HuntBotBody {
    u8 pad00[0x30];
    int model;       // 0x30
};

// The character spawned by fn_800A2DE8, or the actor the deer are spawned on (only the fields used here).
struct HuntActor {
    u8 pad00[0x24];
    IVec3 pos;              // 0x24
    u8 pad30[0x8];
    int id;                 // 0x38
    u8 pad3C[0x14];
    char conditions[0x34];  // 0x50
    Vec3 fpos;              // 0x84
    u8 pad90[0x58];
    HuntBotBody* body;      // 0xE8
    u8 padEC[0x80C];
    int unk8F8;             // 0x8F8
};

extern "C" {
int fn_8001F718(void* actor, IVec3* ray, int mask, void* skip, void* filter, int* out);
int fn_800A2DE8(void* desc, int a, int b, int c);
HuntActor* fn_800A3990(int handle);
HuntModelInfo* fn_8003A18C(int model);
void fn_8016D6A8(void* out);
int fn_800498D0(void* actor);
}
int HandleToPlayer(int handle);
float StatGet(int stat, int index, int who);
int OwnerIsFollowing(void* owner);
void ActorRelinkOwners(struct Actor* actor);

extern "C" void fn_8013F6C8(HuntActor* actor);

// Drops the player's deer under the actor (handle type 2); type 0x13 goes to fn_8013F6C8.
extern "C" void fn_8013F4B8(HuntActor* actor, u32 handle) {
    if (actor != 0) {
        if ((int)(handle >> 24) == 2) {
            int ground;
            IVec3 ray[2];
            HuntSpawn spawn;
            int i;
            int count;

            ray[0] = actor->pos;
            ray[1] = actor->pos;
            ray[1].z -= 0x1000;
            fn_8001F718(actor, ray, 0, 0, (void*)fn_8013F8D8, &ground);
            count = (int)StatGet(0x7BFB940D, 0, HandleToPlayer(fn_800498D0(actor)));
            for (i = 0; i < count; i++) {
                int bot;
                HuntActor* deer;

                spawn.b = 0;
                spawn.a = 0;
                spawn.hash = 0x8CFF50E3;
                spawn.pos.x = 0.0f;
                spawn.pos.y = 0.0f;
                spawn.pos.z = 0.0f;
                fn_8016D6A8(spawn.rot);
                spawn.pos.x = actor->pos.x;
                spawn.pos.y = actor->pos.y;
                spawn.pos.z = actor->pos.z;
                spawn.pos.z = ground;
                bot = fn_800A2DE8(&spawn, 0, 0, 0);
                if (bot == -1) {
                    break;
                }
                deer = fn_800A3990(bot);
                HuntModelInfo* info = fn_8003A18C(deer->body->model);
                deer->pos.z -= info->height;
                deer->fpos.z -= info->height;
                ActorRelinkOwners((Actor*)deer);
                deer->unk8F8 = 1;
            }
        } else if ((int)(handle >> 24) == 0x13) {
            fn_8013F6C8(actor);
        }
    }
}

// The same for the second handle type: the count is the follower's player's (or that of the actor's own slot).
extern "C" void fn_8013F6C8(HuntActor* actor) {
    int ground;
    IVec3 ray[2];
    HuntSpawn spawn;
    int index;
    int who;
    int i;
    int count;

    ray[0] = actor->pos;
    ray[1] = actor->pos;
    ray[1].z -= 0x1000;
    fn_8001F718(actor, ray, 0, actor->conditions, (void*)fn_8013F8D8, &ground);
    if (OwnerIsFollowing(actor) != 0) {
        index = 0;
        who = HandleToPlayer(actor->id);
    } else {
        index = 3;
        who = actor->id & 0xFFFFFF;
    }
    count = (int)StatGet(0x7BFB940D, index, who);
    for (i = 0; i < count; i++) {
        int bot;
        HuntActor* deer;

        spawn.b = 0;
        spawn.a = 0;
        spawn.hash = 0x8CFF50E3;
        spawn.pos.x = 0.0f;
        spawn.pos.y = 0.0f;
        spawn.pos.z = 0.0f;
        fn_8016D6A8(spawn.rot);
        spawn.pos.x = actor->pos.x;
        spawn.pos.y = actor->pos.y;
        spawn.pos.z = actor->pos.z;
        spawn.pos.z = ground;
        bot = fn_800A2DE8(&spawn, 0, 0, 0);
        if (bot == -1) {
            break;
        }
        deer = fn_800A3990(bot);
        HuntModelInfo* info = fn_8003A18C(deer->body->model);
        deer->pos.z -= info->height;
        deer->fpos.z -= info->height;
        ActorRelinkOwners((Actor*)deer);
        deer->unk8F8 = 1;
    }
}

int SplineAssetResolve(SplineNameEntry* entries, int count, int index);
void SplineClearNameHashes(SplineNameEntry* entries, int count);
int AssetFind(u32 table, u32 key);
extern "C" void fn_8000F874(int tex);  // texture acquire
extern "C" void fn_8000F60C(int tex);  // texture release


// Resolves and acquires one of the HUD textures.  Retail has this body inline twice in fn_8013F8E8 and
// once on its own as fn_801409EC.
static inline int HudNameTexture(int index) {
    int tex = SplineAssetResolve(lbl_803A4050, 12, index);
    fn_8000F874(tex);
    return tex;
}

// Eight slots of per-slot state (file statics: retail addresses all three from one base).
static int sSlotA[8][3];   // 0x8046D438
static int sSlotOn[8];     // 0x8046D498
static int sSlotB[8][8];   // 0x8046D4B8
extern int lbl_804D4D38;  // one bit per active slot

extern "C" {
int fn_800FD3DC(void);
float* fn_800FD424(int team);
}
void StatRank(int stat, int index, int* out, int count, int order);
int PlayerTeam(int player);
int MinigameFlagA(int team);
int TextSizeScaledOnce(int size);
int TextSizeScaled(int size);
void TextBegin();
void TextSetColor(int r, int g, int b, int a);
void TextSetAlign(int align);
void TextDrawChar(int tex);
void DebugTextPos(int x, int y, int z);
void DebugText(const char* fmt, ...);

// Hunt kill-report texts (retail keeps them in 1-entry tables indexed by Rand(), the last one plain).
static const char* sHuntKilled[] = {" killed "};
static const char* sHuntSuicide[] = {" kills himself"};
static const char* sHuntDied[] = {" died"};
static const char* sHuntTeamKill = " is a team killer -1 point.";

// Draws the other teams' scores of one hunt slot while it is shown (dt = 0 turns it off again).
extern "C" void fn_8013F8E8(int slot, float dt) {
    static int sCount = fn_800FD3DC();
    HudLayout layout;
    int rank[8];
    int count = fn_800FD3DC();

    StatRank(0xE2D6A9C0, 1, rank, count, 1);
    if (0.0f != dt) {
        lbl_804D4D38 |= 1 << slot;
    }
    if (lbl_804D4D38 & (1 << slot)) {
        int score;
        int width;
        int shown;
        int i;

        fn_8013EB40(0x7B79E794, &layout);
        TextSizeScaledOnce(layout.h);
        layout.y += (int)((float)(count / 2) * (1.8f * (float)layout.h));
        score = (int)StatGet(0xE2D6A9C0, 1, rank[0]);
        for (width = 4; score > 100; width++) {
            score /= 10;
        }
        width *= layout.h;
        width += layout.h / 2;
        shown = 0;
        for (i = 0; i < count; i++) {
            if (rank[i] != PlayerTeam(slot)) {
                int value = (int)StatGet(0xE2D6A9C0, 1, rank[i]);
                int tex;
                int x;
                float* color;
                float r;
                float g;
                float b;
                float a;

                if (value != sSlotB[slot][rank[i]]) {
                    sSlotB[rank[i]][i] = value;
                }
                if (MinigameFlagA(rank[i])) {
                    tex = HudNameTexture(4);
                } else {
                    tex = HudNameTexture(5);
                }
                color = fn_800FD424(rank[i]);
                r = color[0];
                g = color[1];
                b = color[2];
                a = color[3];
                a *= dt;
                TextBegin();
                TextSetColor((u8)(255.0f * r), (u8)(255.0f * g), (u8)(255.0f * b), (u8)(a * (float)layout.a));
                if (shown & 1) {
                    x = layout.x + layout.h;
                } else {
                    x = layout.x - width;
                }
                DebugTextPos(x, layout.y, 0);
                TextSetAlign(4);
                TextSizeScaled(layout.h);
                TextDrawChar(tex);
                DebugText(" %02d", value);
                if (shown & 1) {
                    layout.y -= (int)(1.8f * (float)layout.h);
                }
                shown++;
            }
        }
        sCount = count;
        if (0.0f == dt) {
            lbl_804D4D38 &= ~(1 << slot);
        }
    }
}

extern "C" void fn_8013FCEC(void) {}

struct HuntScreen {
    u8 pad00[0x1C];
    int players;  // 0x1C
};

extern "C" {
char* fn_800FD334(int player);
u32 fn_800FD6EC(int player);
}
int Rand();
void HudMessageN(int slot, const char* text, unsigned long len, float r, float g, float b, float scale);

// Writes a player's name in his team colour; returns the length with the terminator.
static inline int HuntColorName(char* buf, float* color, int player) {
    int r;
    int g;
    int b;
    int a;
    a = (int)(255.0f * color[3]);
    b = (int)(255.0f * color[2]);
    g = (int)(255.0f * color[1]);
    r = (int)(255.0f * color[0]);
    return sprintf(buf, "\x02%c%c%c%c\x01%s", r, g, b, a, fn_800FD334(player)) + 1;
}

// Tells every player of the hunt that `victim` was killed by `scorer` (-1: nobody).
extern "C" void fn_8013FCF0(HuntScreen* screen, int victim, int scorer) {
    float* victimColor = fn_800FD424(PlayerTeam(victim));
    float* scorerColor = fn_800FD424(PlayerTeam(scorer));
    char msg[0x100];
    char victimName[0x40];
    char scorerName[0x40];
    int victimLen = HuntColorName(victimName, victimColor, victim);
    int scorerLen = HuntColorName(scorerName, scorerColor, scorer);
    int i;

    for (i = 0; i < screen->players; i++) {
        u32 handle = fn_800FD6EC(i);
        int team = PlayerTeam(i);
        int len;

        if ((int)(handle >> 24) != 2) {
            continue;
        }
        if (victim == scorer) {
            if (team != PlayerTeam(victim)) {
                continue;
            }
            int pick = Rand() % 1;
            memcpy(msg, victimName, victimLen);
            len = sprintf(msg + victimLen, "\x02\xff\xff\xff\xff\x01%s", sHuntSuicide[pick]);
            len += victimLen;
            len++;
        } else if (victim == -1) {
            int pick = Rand() % 1;
            memcpy(msg, scorerName, scorerLen);
            len = sprintf(msg + scorerLen, "\x02\xff\xff\xff\xff\x01%s", sHuntDied[pick]);
            len += scorerLen;
            len++;
        } else if (team == PlayerTeam(scorer)) {
            if (team != PlayerTeam(victim)) {
                continue;
            }
            memcpy(msg, victimName, victimLen);
            len = sprintf(msg + victimLen, "\x02\xff\xff\xff\xff\x01%s", sHuntTeamKill);
            len += victimLen;
            len++;
        } else if (team == PlayerTeam(victim) || team == PlayerTeam(scorer)) {
            int pick = Rand() % 1;
            memcpy(msg, victimName, victimLen);
            len = sprintf(msg + victimLen, "\x02\xff\xff\xff\xff\x01%s", sHuntKilled[pick]);
            len += victimLen;
            len++;
            memcpy(msg + len, scorerName, scorerLen);
            len += scorerLen;
        } else {
            continue;
        }
        HudMessageN(i, msg, len, 1.0f, 1.0f, 1.0f, 20.0f);
    }
}


int GameEvent(int event, int arg);
int VarObjValue(u32 key, int index);
int VarFindInt(unsigned long group, unsigned long def, unsigned long name);
extern "C" {
void fn_80088C10(int id, const char* name, int a, int b, int c, int d, int e, int f);
void fn_80088FB0(int id, int on);
void fn_80088F0C(int id, int on);
}

// StrHash continued from an earlier hash (hash of a name with a suffix).
inline u32 StrHash(const char* s, u32 h) {
    if (s == 0) {
        return 0;
    } else {
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

// Puts out the texture 0x1EFED1 of the three parts of object `id` of a player's host (false if no player).
extern "C" int fn_80140030(int handle, u32 id, int isLod) {
    int player = HandleToPlayer(handle);
    u32 obj;
    int i;

    if (player != -1 && PlayerTeam(player) != -1) {
        obj = GameEvent(0x87DE5E6A, id & 0xFFFF);
        if (obj != 0xFFFFFFFF) {
            switch (isLod) {
            case 0:
                obj = StrHash("LOD0", obj);
                break;
            }
            for (i = 0; i < 3; i++) {
                int value = VarObjValue(obj, i);
                u32 part = GameEvent(0xC0A77187, value);
                if (part != 0) {
                    int tex = VarFindInt(0xD586BD9C, part, 0x1EFED1);
                    if (tex != -1) {
                        fn_80088FB0(tex, 0);
                        fn_80088F0C(tex, 0);
                    }
                }
            }
            return 1;
        }
    }
    return 0;
}

// The same, but swaps in the texture of the player's team colour.
extern "C" int fn_801401B8(int handle, u32 id, int isLod) {
    int player = HandleToPlayer(handle);
    int team;
    u32 obj;
    int i;

    if (player != -1) {
        team = PlayerTeam(player);
        if (team != -1) {
            obj = GameEvent(0x87DE5E6A, id & 0xFFFF);
            if (obj != 0xFFFFFFFF) {
                switch (isLod) {
                case 0:
                    obj = StrHash("LOD0", obj);
                    break;
                }
                for (i = 0; i < 3; i++) {
                    u32 color = 0;
                    int value = VarObjValue(obj, i);
                u32 part = GameEvent(0xC0A77187, value);
                    if (part != 0) {
                        int tex = VarFindInt(0xD586BD9C, part, 0x1EFED1);
                        int newTex;
                        switch (team) {
                        case 0:
                            color = 0x04C01173;
                            break;
                        case 1:
                            color = 0x04C01174;
                            break;
                        case 2:
                            color = 0x04C01175;
                            break;
                        case 3:
                            color = 0x04C01176;
                            break;
                        }
                        newTex = VarFindInt(0xD586BD9C, part, color);
                        if (tex != -1 && newTex != -1) {
                            fn_80088C10(tex, "TSWAP", 0, 0, 0, newTex, 0, 0);
                            fn_80088FB0(tex, 1);
                            fn_80088F0C(tex, 1);
                        }
                    }
                }
                return 1;
            }
        }
    }
    return 0;
}

void DebugTextPos(int x, int y, int z);
void TextSetBox(int left, int right, int top, int bottom);
void TextSetMode(int mode);
void TextSetSize(int size);

// Draws one player's hunt timer (`index` = its line); counts down in big digits in the last ten seconds.
extern "C" void fn_801403D0(int player, int index, float time) {
    int ms = (int)time;
    int minutes = ms / 60000;
    int seconds = (ms / 1000) % 60;
    int hundredths = (ms / 10) % 100;
    HudLayout layout;
    float* color;

    if (sSlotA[player][index] != 0) {
        sSlotA[player][index] = 0;
    }
    fn_8013E998(0x011BFB31, &layout);
    color = fn_800FD424(PlayerTeam(player));
    if (player == 0 && index > 0) {
        color = fn_800FD424(index);
    }
    layout.y -= layout.h * index * 2;
    TextBegin();
    DebugTextPos(layout.x, layout.y, 2);
    TextSizeScaled(layout.h);
    TextSetColor((u8)(255.0f * color[0]), (u8)(255.0f * color[1]), (u8)(255.0f * color[2]), layout.a);
    TextSetColor(255, 255, 255, layout.a);
    if (minutes > 0) {
        DebugText(" %d:%02d", minutes, seconds);
    } else {
        DebugText(" %d.%02d", seconds, hundredths);
    }
    if (minutes == 0 && seconds < 10) {
        float fade = hundredths / 100.0f;
        int size = (int)(30.0f * (1.0f - fade)) + 30;

        TextBegin();
        TextSetBox(0, 640, 0, size / 2 + 255);
        TextSetMode(2);
        TextSetSize(size);
        TextSetColor(255, 255, 255, (u8)(255.0f * fade));
        DebugText("%d", seconds + 1);
    }
}

// Formats a time in milliseconds as "minutes:seconds.hundredths".
extern "C" void fn_801406B0(char* buf, float time) {
    int ms = (int)time;
    sprintf(buf, "%d:%d.%d\n", ms / 60000, (ms / 1000) % 60, (ms / 10) % 100);
}

// Clears every slot (the same stores as fn_80140834, written out per slot).
void Fn80140778() {
    int i;
    int j;
    for (i = 0; i < 8; i++) {
        sSlotOn[i] = 0;
        for (j = 0; j < 3; j++) {
            sSlotA[i][j] = 0;
        }
        lbl_804D4D38 &= ~(1 << i);
        for (j = 0; j < 8; j++) {
            sSlotB[i][j] = 0;
        }
    }
}

extern "C" void fn_80140834(int i) {
    int j;
    sSlotOn[i] = 0;
    for (j = 0; j < 3; j++) {
        sSlotA[i][j] = 0;
    }
    lbl_804D4D38 &= ~(1 << i);
    for (j = 0; j < 8; j++) {
        sSlotB[i][j] = 0;
    }
}

extern "C" void fn_801408A8(int i, int j) { sSlotA[i][j] = 1; }

// A texture looked up by key in the asset table.
struct HudTexture {
    u32 key;     // 0x00
    int handle;  // 0x04
};

extern HudTexture lbl_803A4110[22];

extern "C" void fn_801408C8(void) {
    u32 i;
    for (i = 0; i < 22; i++) {
        fn_8000F60C(lbl_803A4110[i].handle);
    }
}

extern "C" void fn_80140918(void) {
    u32 i;
    for (i = 0; i < 22; i++) {
        lbl_803A4110[i].handle = AssetFind(0xF2E2BEB8, lbl_803A4110[i].key);
        fn_8000F874(lbl_803A4110[i].handle);
    }
}

extern "C" void fn_80140984(void) {
    u32 i;
    for (i = 0; i < 12; i++) {
        fn_8000F60C(SplineAssetResolve(lbl_803A4050, 12, i));
    }
    SplineClearNameHashes(lbl_803A4050, 12);
}

extern "C" int fn_801409EC(int index) { return HudNameTexture(index); }
