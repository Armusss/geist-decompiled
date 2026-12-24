// u_80221100.cpp: "GhostBees" swarm effect state (0x80221100-0x80222D60).
// A swarm of bee actors orbits a centre point near its owner: a state machine (idle / flying out / hovering /
// returning / dying) moves them with spring-like steering, spawns them with trails, and tears them down.
// Boundary evidence (end 0x80222D60, was 0x80222C08): 0x80222C08 is the BeeBase deleting destructor (it
// stores vtable 0x803BC9B4) and 0x80222C70-0x80222D40 are the element helpers in slots 0x10-0x18 of the
// BeeBase / BeeList vtables 0x803BC9B4 / 0x803BC9D4; nothing else references them. CW emits these inline
// virtuals after the file's own functions. The next file's .sdata2 pool starts at 0x804D95E0 with its own
// 0.0f (this file's pool 0x804D9530-0x804D95E0 starts with 0.0f).
// Data: .rodata 0x80349AD0-0x80349B38 (shared action names, "", "GhostBees State:  %s\n", "SPIN"),
// .data 0x803BC9A0-0x803BC9F8 (state names, the two vtables), .sdata 0x804D3460-0x804D3468 (1, -1),
// .sbss 0x804D53F8 (debug overlay switch, read only here), .sdata2 0x804D9530-0x804D95E0.
// Names are descriptive guesses; the code is matched against the retail DOL.

#define fabs(x) __fabs(x)

typedef unsigned char u8;
typedef unsigned long u32;

#include "game/bufarray.h"
#include "game/types.h"

// Reply buffer of the 0x411 placement query.
struct PlaceQuery {
    int unk0;
    u32 hash;
    int pad[2];
    Placement place;
};

// Descriptor for SendMsg(0x6300) / (0x6303) sound-like effect messages.
struct FxMsgA {
    int unk0;
    u32 hash;
    const char* name;
    int unkC;
    int value;
    u8 pad[0x30 - 0x14];
};

struct FxMsgB {
    int unk0;
    u32 hash;
    int flag;
    int pad;
};

struct TrailDesc {
    int unk0;
    int target;
    u32 hashA;
    int count;
    float f10;
    float f14;
    float f18;
    float f1c;
    float f20;
    float f24;
    float f28;
    float f2c;
    u32 hashB;
    u8 r, g, b;
    u8 pad[5];
};

struct SpawnDesc {
    Vec3 pos;
    u8 pad[0x1c - 0xc];
    u32 type;
    u8 pad2[0x38 - 0x20];
};

struct HitDesc {
    int unk0;
    int unk4;
    int unk8;
    float amount;
    int unk10;
    int unk14;
    u8 pad[0x5c - 0x18];
};

// Show/hide message for the bee actors.
struct ShowMsg {
    int unk0;
    int show;
    int unk8[2];
};

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Names of the five swarm states for the debug overlay (all empty in retail).
static const char* sStateNames[5] = {"", "", "", "", ""};

struct Actor;

struct Bee;
// The swarm's bee list: vtables 0x803BC9B4 (BufferArray<Bee*>) and 0x803BC9D4 (BufferPtrArray<Bee>).
typedef BufferPtrArray<Bee> BeeList;

extern "C" {
int fn_80049940();
int SendMsg(int to, int msg, void* data);
int rand(void);
void* memset(void* dst, int value, u32 size);
void fn_800E1098(Vec3* out, Vec3* in, float length);
float fn_800E1020(Vec3* v);
void fn_8016D4EC(Vec3* out, Vec3* in);
void fn_8016D864(void* mtx, int handle);
void* fn_800C7E80(void* place);
void fn_8028B2D4(BeeList* list);
}

int PlayerInHost(Actor* actor);
void ActorAim(int* out, const Actor* actor, int flag);
void ActorRender(Actor* actor);
void TrailDestroy(int trail);
void VFree(void* p);
void* VAlloc(int size);
void ActorPlayAnim(int handle, u32 anim, int arg);
void ActorGetMatrix(Mtx34* out, const Actor* actor);
void Vec3Set(Vec3* v, float x, float y, float z);
struct Box;
int ModelBoneHitSphere(Vec3* from, Vec3* to, Box* box, Mtx34* mtx, Vec3* pos, Vec3* normal);
struct PlaceF;
void ActorSetPlacement(Actor* actor, PlaceF* place);
int TrailCreate(TrailDesc* desc);
int ActorFn80022FD8(Actor* actor);
void ActorFn800231A8(Actor* actor);
u32 AssetFind(u32 table, u32 key);

int lbl_804D3460 = 1;
u32 lbl_804D3464 = 0xFFFFFFFF;
int lbl_804D53F8;  // debug overlay switch (never set in retail)
void ScreenPrintf(const char* format, ...);

// One bee of the swarm (0x38 bytes).
struct Bee {
    Actor* actor;   // 0x00
    int trail[3];   // 0x04
    float speed;    // 0x10
    Vec3 pos;       // 0x14
    Vec3 vel;       // 0x20
    Vec3 steer;     // 0x2c
};

// The swarm state hung off the owner actor at +0x9ec (0xac bytes).
void* VAlloc(int size);
void VFree(void* p);

struct BeesState {
    static void* operator new(u32 size) { return VAlloc(size); }
    static void operator delete(void* p) { VFree(p); }
    int state;               // 0x00
    float timer;             // 0x04
    u32 flags;               // 0x08
    BeeList bees;            // 0x0c
    Vec3 center;             // 0x20
    float sumDist;           // 0x2c
    float minDist;           // 0x30
    float maxDist;           // 0x34
    float unk38;             // 0x38
    float unk3c;             // 0x3c
    float unk40;             // 0x40
    float unk44;             // 0x44
    float unk48;             // 0x48
    float speed;             // 0x4c
    float unk50;             // 0x50
    int spawnCount;          // 0x54
    int unk58;               // 0x58
    float spawnTimer;        // 0x5c
    float time;              // 0x60
    float unk64;             // 0x64
    float unk68;             // 0x68
    float unk6c;             // 0x6c
    float unk70;             // 0x70
    int unk74;               // 0x74
    float unk78;             // 0x78
    float unk7c;             // 0x7c
    float unk80;             // 0x80
    float unk84;             // 0x84
    float unk88;             // 0x88
    float unk8c;             // 0x8c
    float unk90;             // 0x90
    float unk94;             // 0x94
    float unk98;             // 0x98
    float unk9c;             // 0x9c
    float unka0;             // 0xa0
    float unka4;             // 0xa4
    float unka8;             // 0xa8
};

struct Actor {
    Mtx33 rot;               // 0x00
    IVec3 pos;               // 0x24
    u8 unk30[0x38 - 0x30];
    int handle;              // 0x38
    u8 unk3c[0x40 - 0x3c];
    int unk40;               // 0x40
    u8 unk44[0x4c - 0x44];
    u32 flags;               // 0x4c
    u8 unk50[0xac - 0x50];
    u32 flags2;              // 0xac
    u8 unkb0[0x118 - 0xb0];
    float unk118;            // 0x118
    u8 unk11c[0x9ec - 0x11c];
    BeesState* bees;         // 0x9ec
    u8 unk9f0[0x14fc - 0x9f0];
    float dt;                // 0x14fc
    u8 unk1500[0x1c68 - 0x1500];
    int unk1c68;             // 0x1c68
    u8 unk1c6c[0x26e4 - 0x1c6c];
    Actor* link;             // 0x26e4  the actor the player is linked to
};

struct Msg {
    Actor* actor;   // 0x00
    int msg;        // 0x04
    int unk08;      // 0x08
    int value;      // 0x0c
};

inline float VecLengthSq(const Vec3* v)
{
    float lengthSq = v->x * v->x + v->y * v->y + v->z * v->z;
    return lengthSq;
}

// Squared length. Two forms: the component one is contracted to fmadds in retail (distance to the owner), the
// vector one is not (distance to the swarm centre).
inline float LengthSq(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

// Random value from 0 to 1. The same inline is in u_8022ED88 (swarm).
inline float RandUnit()
{
    return (float)rand() / 32767.0f;
}

inline float Clamp01(float t)
{
    float lo = 0.0f;
    float hi = 1.0f;
    float r;
    if (t < lo) {
        r = lo;
    } else if (t > hi) {
        r = hi;
    } else {
        r = t;
    }
    return r;
}

// Overall speed scale of the swarm, from the state's blend parameters.
extern "C" float fn_80221100(Actor* actor)  // BeesSpeedScale; called by other units under this name
{
    BeesState* s = actor->bees;
    float r;
    if (s->flags & 1) {
        float a = s->unk64 * s->unk64;
        float t = (s->sumDist - a) / (s->unk6c * s->unk6c - a);
        float u = Clamp01(t);
        float v;
        r = s->unk68 * (1.0f - u) + s->unk70 * u;
        v = Clamp01(s->time / (1000.0f * (float)s->unk74));
        r *= s->unk78 * v + (1.0f - v);
    } else {
        r = 1.0f;
    }
    return r;
}

int BeesSetTimeMsg(Msg* m)
{
    BeesState* s = m->actor->bees;
    switch (m->msg) {
    case 0x530BE0C7:
        s->unk38 = (float)m->value;
        s->timer = 0.0f;
        return 1;
    default:
        return 0;
    }
}

int BeesGetTimeMsg(Msg* m)
{
    BeesState* s = m->actor->bees;
    switch (m->msg) {
    case 0x530BE0C7:
        m->value = (int)s->unk38;
        return 1;
    default:
        return 0;
    }
}

// Number of components whose magnitude is above the float epsilon.
inline int VecNonZero(const Vec3* v)
{
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);

    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f);
}

// C stand-in for the shared VecNormalize of include/game/vecnorm.h (retail's ps_rsqrte/ps_res asm block), which may
// only be used once the whole unit flips to Matching: replace this with the include then. BeesUpdate, and with it
// every function of the unit, is exact with the include. Returns the (approximate) length.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    double x, y, z, len, inv;

    if (VecNonZero(src) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        return 0.0f;
    }
    x = (double)src->x;
    y = (double)src->y;
    z = (double)src->z;
    {
        double xx = x * x;
        double yy = y * y;
        double zz = z * z;

        len = xx + yy + zz;
    }
    inv = __frsqrte(len);
    dst->x = (float)(x * inv);
    dst->y = (float)(y * inv);
    dst->z = (float)(z * inv);
    return __fres(len);
}

// Frees the swarm's bees and resets the counters.
inline void BeesFreeAll(BeesState* s)
{
    while (s->bees.Count() != 0) {
        Bee* b = *s->bees.Begin();
        ActorRender(b->actor);
        TrailDestroy(b->trail[0]);
        TrailDestroy(b->trail[1]);
        TrailDestroy(b->trail[2]);
        VFree(*(void**)s->bees.Begin());
        s->bees.Erase((char*)s->bees.Begin(), 4);
    }
}

inline void BeesFreeReset(BeesState* s)
{
    BeesFreeAll(s);
    s->time = 0.0f;
    s->spawnTimer = 0.0f;
    s->flags &= ~1;
    s->flags &= ~2;
}

void BeesSpawn(Actor* actor, BeesState* s, int count);

// Tells every bee actor to show or hide itself (message 0xC00) when the swarm's hidden flag changes.
inline void BeesShow(BeesState* s, int show)
{
    if (((s->flags & 2) ? 0 : 1) == show) {
        return;
    }
    if (s->flags & 1) {
        Bee** p = s->bees.Begin();
        ShowMsg m;

        m.show = show;
        for (; p != s->bees.End(); p++) {
            SendMsg((*p)->actor->handle, 0xC00, &m);
        }
    }
    if (show) {
        s->flags &= ~2;
    } else {
        s->flags |= 2;
    }
}

// Moves an actor to a float position. Inline: retail loads the actor once for the three stores and again after them.
inline void ActorSetPos(Actor* a, const Vec3* pos)
{
    a->pos.x = (int)pos->x;
    a->pos.y = (int)pos->y;
    a->pos.z = (int)pos->z;
}

int BeesUpdate(Actor* a)
{
    Bee** p;
    BeesState* s = a->bees;
    Placement place;
    PlaceQuery q;
    if (s == 0 || fn_80049940() != 0 || (a->flags & 1) != 0 || lbl_804D3460 == 0) {
        return 1;
    }
    s->timer += a->dt;
    q.hash = lbl_804D3464;
    if (SendMsg(a->handle, 0x411, &q) != 0) {
        place = q.place;
    } else {
        place = *(Placement*)a;
    }
    if (PlayerInHost(a) != 0 || s->unk38 < 0.0f) {
        switch (s->state) {
        case 0:
            s->timer = 0.0f;
            break;
        case 1:
        case 2:
            s->timer = 0.0f;
            s->state = 3;
            break;
        case 3:
            if (s->timer > s->unk40 && PlayerInHost(a) != 0) {
                s->timer = 0.0f;
                s->state = 4;
            } else {
                float cx = (float)place.pos.x;
                float cy = (float)place.pos.y;
                float cz = (float)place.pos.z;
                Vec3 aim;
                int ang[3];
                Bee** p;
                ActorAim(ang, (Actor*)&place, 1);
                aim.x = (float)ang[0];
                aim.y = (float)ang[1];
                aim.z = (float)ang[2];
                fn_800E1098(&aim, &aim, 1000.0f);
                cx += aim.x;
                cy += aim.y;
                cz += aim.z;
                for (p = s->bees.Begin(); p != s->bees.End(); p++) {
                    Bee* b = *p;
                    b->steer.x = cx - b->pos.x;
                    b->steer.y = cy - b->pos.y;
                    b->steer.z = cz - b->pos.z;
                }
            }
            break;
        case 4: {
            float cx = (float)place.pos.x;
            float cy = (float)place.pos.y;
            float cz = (float)place.pos.z;
            Bee** p;
            for (p = s->bees.Begin(); p != s->bees.End(); p++) {
                Bee* b = *p;
                b->steer.x = b->pos.x - cx;
                b->steer.y = b->pos.y - cy;
                b->steer.z = b->pos.z - cz;
            }
            if (s->minDist > s->unk44 * s->unk44) {
                BeesFreeReset(s);
                s->state = 0;
            }
            break;
        }
        }
    } else {
        switch (s->state) {
        case 0:
            if (s->unk38 >= 0.0f && s->timer > s->unk38) {
                BeesSpawn(a, s, s->spawnCount);
                s->state = 1;
                ActorPlayAnim(a->handle, 0x6EB086CB, a->handle);
            }
            break;
        case 1:
        case 2: {
            float cx = (float)place.pos.x;
            float cy = (float)place.pos.y;
            float cz = (float)place.pos.z;
            Bee** p;
            for (p = s->bees.Begin(); p != s->bees.End(); p++) {
                Bee* b = *p;
                b->steer.x = cx - b->pos.x;
                b->steer.y = cy - b->pos.y;
                b->steer.z = cz - b->pos.z;
            }
            if (s->state == 1 && s->minDist < 64000000.0f) {
                ActorPlayAnim(a->handle, 0x48E9C4D8, a->handle);
                s->state = 2;
            }
            if (s->unk58 > 0) {
                float interval = 60000.0f / (float)s->unk58;
                s->spawnTimer += a->dt;
                while (s->spawnTimer > interval) {
                    s->spawnTimer -= interval;
                    BeesSpawn(a, s, 1);
                }
            }
            if (RandUnit() < s->unka4) {
                u32 r = rand();
                int k = r % s->bees.Count();
                Bee* pick = 0;
                Bee** p2 = s->bees.Begin();
                Bee** end = s->bees.End();
                for (; p2 != end; p2++) {
                    if (k == 0) {
                        pick = *p2;
                        break;
                    }
                    k--;
                }
                if (pick != 0) {
                    pick->speed = s->speed * s->unka8;
                }
            }
            break;
        }
        case 3:
        case 4:
            s->timer = 0.0f;
            s->state = 2;
            break;
        }
    }
    if ((s->flags & 1) != 0) {
        float sx, sy, sz;
        float scale;
        PlaceF aMtx;
        char camMtx[24];
        if (PlayerInHost(a) == 0) {
            float a2 = s->unk80 * s->unk80;
            float u = Clamp01((s->sumDist - a2) / (s->unk84 * s->unk84 - a2));
            scale = s->unk88 * (1.0f - u) + s->unk8c * u;
        } else {
            scale = s->unk8c;
        }
        sx = 0.0f;
        sy = 0.0f;
        sz = 0.0f;
        s->sumDist = 0.0f;
        s->minDist = 3.4028235e38f;
        s->maxDist = 0.0f;
        fn_8016D864(camMtx, a->unk40);
        ActorGetMatrix((Mtx34*)&aMtx, a);
        for (p = s->bees.Begin(); p != s->bees.End(); p++) {
            Bee* b = *p;
            Vec3 force[3];
            PlaceF m;
            Vec3 oldPos;
            Vec3 acc;
            float w[3];
            Vec3 toCenter;
            Vec3 toBee;
            Vec3 rnd;
            Vec3 hitA, hitB;
            float beeX, beeY, beeZ;
            int i;
            oldPos.x = b->pos.x;
            oldPos.y = b->pos.y;
            oldPos.z = b->pos.z;
            beeX = oldPos.x - aMtx.pos.x;
            beeY = oldPos.y - aMtx.pos.y;
            beeZ = oldPos.z - aMtx.pos.z;
            w[0] = scale * s->unk90;
            force[0].x = b->steer.x;
            force[0].y = b->steer.y;
            force[0].z = b->steer.z;
            force[1].x = s->center.x - oldPos.x;
            force[1].y = s->center.y - oldPos.y;
            force[1].z = s->center.z - oldPos.z;
            w[1] = scale * s->unk98;
            w[1] *= VecLengthSq(&force[1]) / (s->unk94 * s->unk94);
            toCenter.x = s->center.x - aMtx.pos.x;
            toCenter.y = s->center.y - aMtx.pos.y;
            toCenter.z = s->center.z - aMtx.pos.z;
            toBee.x = beeX;
            toBee.y = beeY;
            toBee.z = beeZ;
            VecNormalize(&toCenter, &toCenter);
            VecNormalize(&toBee, &toBee);
            w[2] = s->unk9c * ((1.0f / s->unka0)
                               * ((toCenter.x * toBee.x + toCenter.y * toBee.y + toCenter.z * toBee.z)
                                  - s->unka0));
            if (w[2] > 0.0f) {
                float r1 = RandUnit();
                Vec3Set(&rnd, 360.0f * RandUnit(), 90.0f * r1 - 45.0f, 0.0f);
                fn_8016D4EC(&force[2], &rnd);
            }
            if (b->speed > s->speed) {
                w[0] *= 1.5f;
                w[1] *= 0.4f;
                w[2] *= 0.4f;
            }
            acc.x = 0.0f;
            acc.y = 0.0f;
            acc.z = 0.0f;
            for (i = 0; i < 3; i++) {
                if (w[i] <= 0.0f || VecNonZero(&force[i]) == 0) {
                    continue;
                }
                fn_800E1098(&force[i], &force[i], w[i]);
                acc.x += force[i].x;
                acc.y += force[i].y;
                acc.z += force[i].z;
            }
            if (VecNonZero(&acc) != 0) {
                fn_800E1098(&acc, &acc, 0.001f * (s->unk50 * a->dt));
            }
            b->vel.x += acc.x;
            b->vel.y += acc.y;
            b->vel.z += acc.z;
            if (fn_800E1020(&b->vel) > b->speed) {
                fn_800E1098(&b->vel, &b->vel, b->speed);
            }
            {
                float dtk = 0.001f * a->dt;
                float moveX = b->vel.x * dtk;
                float moveY = b->vel.y * dtk;
                float moveZ = b->vel.z * dtk;
                b->pos.x += moveX;
                b->pos.y += moveY;
                b->pos.z += moveZ;
            }
            if (b->speed > s->speed) {
                b->speed = b->speed - 0.2f * a->dt;
                if (b->speed < s->speed) {
                    b->speed = s->speed;
                }
            } else if (b->speed < s->speed) {
                b->speed = 0.2f * a->dt + b->speed;
                if (b->speed > s->speed) {
                    b->speed = s->speed;
                }
            }
            {
                float dx = b->pos.x - aMtx.pos.x;
                float dy = b->pos.y - aMtx.pos.y;
                float dz = b->pos.z - aMtx.pos.z;
                float dist2 = LengthSq(dx, dy, dz);
                s->minDist = s->minDist < dist2 ? s->minDist : dist2;
                s->maxDist = s->maxDist > dist2 ? s->maxDist : dist2;
                s->sumDist += dist2;
            }
            sx += b->pos.x;
            sy += b->pos.y;
            sz += b->pos.z;
            if (a->unk1c68 == 0 && PlayerInHost(a) == 0
                && ModelBoneHitSphere(&b->pos, &oldPos, (Box*)camMtx, (Mtx34*)&aMtx, &hitA, &hitB)
                       != 0) {
                HitDesc hd;
                float u;
                memset(&hd, 0, 0x5c);
                hd.unk8 = -1;
                hd.unk14 = 0x1F0C31;
                hd.amount = 0.001f * (s->unk48 * a->dt);
                u = Clamp01(s->time / (1000.0f * (float)s->unk74));
                hd.amount *= s->unk78 * u + (1.0f - u);
                SendMsg(a->handle, 0x407, &hd);
            }
            ActorSetPos(b->actor, &b->pos);
            b->actor->unk118 = b->pos.z;
            b->actor->flags2 |= 0x800000;
            ActorGetMatrix((Mtx34*)&m, b->actor);
            ActorSetPlacement(b->actor, &m);
            if (ActorFn80022FD8(b->actor) == 0) {
                ActorFn800231A8(b->actor);
            }
        }
        {
            float inv = 1.0f / (float)s->bees.Count();
            s->center.x = sx * inv;
            s->center.y = sy * inv;
            s->center.z = sz * inv;
        }
        s->sumDist = s->sumDist / (float)s->bees.Count();
        if (PlayerInHost(a) != 0 && (int)((u32)a->link->handle >> 24) != 1) {
            BeesShow(s, 0);
        } else {
            BeesShow(s, 1);
        }
        if (PlayerInHost(a) == 0) {
            s->time = s->time + a->dt;
        }
    }
    if (lbl_804D53F8 != 0) {
        ScreenPrintf("GhostBees State:  %s\n", sStateNames[s->state]);
    }
    return 1;
}

void BeesDestroy(Actor* a)
{
    void* state = a->bees;
    if (state != 0) {
        BeesState* s = (BeesState*)state;
        if (s->bees.Count() != 0) {
            BeesFreeReset(s);
        }
        delete s;
        a->bees = 0;
    }
}

void BeesInit(Actor* a)
{
    if (fn_80049940() != 0) {
        a->bees = 0;
    } else {
        BeesState* s = new BeesState;
        a->bees = s;
        s->state = 0;
        s->timer = 0.0f;
        s->unk38 = -1.0f;
        s->unk3c = 12000.0f;
        s->unk40 = 8000.0f;
        s->unk44 = 8000.0f;
        s->unk48 = 100.0f;
        s->speed = 2000.0f;
        s->unk50 = 10000.0f;
        s->spawnCount = 15;
        s->unk58 = 0;
        s->spawnTimer = 0.0f;
        s->unk80 = 2000.0f;
        s->unk84 = 4000.0f;
        s->unk88 = 0.6f;
        s->unk8c = 0.1f;
        s->unk90 = 1.0f;
        s->unk94 = 500.0f;
        s->unk98 = 1.0f;
        s->unk9c = 0.6f;
        s->unka0 = 0.4f;
        s->unka4 = 0.005f;
        s->unka8 = 3.0f;
        s->time = 0.0f;
        s->unk64 = 400.0f;
        s->unk68 = 0.85f;
        s->unk6c = 3000.0f;
        s->unk70 = 1.0f;
        s->unk74 = 60;
        s->unk78 = 0.5f;
        s->unk7c = 5.0f;
        lbl_804D3464 = AssetFind(0xF1754BF2, 0x21C5E0);
    }
}

void BeesSpawn(Actor* actor, BeesState* s, int count)
{
    float px = (float)actor->pos.x;
    float py = (float)actor->pos.y;
    float pz = (float)actor->pos.z;
    SpawnDesc sd;
    TrailDesc td;
    FxMsgA fa;
    FxMsgB fb;
    int n;
    memset(&sd, 0, 0x38);
    sd.type = AssetFind(0x87DE5E6A, 0xC414C358);
    memset(&fa, 0, 0x30);
    memset(&fb, 0, 0x10);
    fa.name = "SPIN";
    fa.hash = AssetFind(0xF2E2BEB8, 0x140D0842);
    fa.value = 300;
    SendMsg(0x3F000000, 0x6300, &fa);
    fb.hash = fa.hash;
    fb.flag = 1;
    SendMsg(0x3F000000, 0x6303, &fb);
    fa.name = "SPIN";
    fa.hash = AssetFind(0xF2E2BEB8, 0xA7263B9F);
    fa.value = -400;
    SendMsg(0x3F000000, 0x6300, &fa);
    fb.hash = fa.hash;
    fb.flag = 1;
    SendMsg(0x3F000000, 0x6303, &fb);
    td.target = -1;
    td.hashA = 0;
    td.count = 500;
    td.f10 = 20.0f;
    td.f14 = -4.0f;
    td.f20 = 0.01f;
    td.f24 = -10.0f;
    td.f28 = 50.0f;
    td.f2c = 0.0f;
    td.hashB = AssetFind(0xF2E2BEB8, 0x4BD29352);
    td.r = 0xFA;
    td.g = 0xFA;
    td.b = 0xFA;
    for (n = 0; n < count; n++) {
        Bee* b = (Bee*)VAlloc(0x38);
        Bee** slot;
        Vec3 rnd;
        if (b == 0) {
            break;
        }
        slot = (Bee**)s->bees.Insert((char*)s->bees.End(), 4);
        *slot = b;
        {
            float r1 = RandUnit();
            Vec3Set(&rnd, 360.0f * RandUnit(), 20.0f * r1 - 10.0f, 0.0f);
        }
        fn_8016D4EC(&b->pos, &rnd);
        fn_800E1098(&b->pos, &b->pos, s->unk3c);
        b->pos.x = b->pos.x + px;
        b->pos.y = b->pos.y + py;
        b->pos.z = b->pos.z + pz;
        b->vel.x = 1.0f;
        b->vel.y = 0.0f;
        b->vel.z = 0.0f;
        b->steer.x = 0.0f;
        b->steer.y = 0.0f;
        b->steer.z = 0.0f;
        sd.pos = b->pos;
        b->actor = (Actor*)fn_800C7E80(&sd);
        if (b->actor == 0) {
            VFree(*(void**)(s->bees.End() - 1));
            fn_8028B2D4(&s->bees);
        } else {
            td.target = b->actor->handle;
            td.f2c = -0.5f;
            td.f10 = 20.0f;
            td.hashB = AssetFind(0xF2E2BEB8, 0x4BD29352);
            td.hashA = AssetFind(0xF1754BF2, 0x934819A5);
            b->trail[0] = TrailCreate(&td);
            td.hashB = AssetFind(0xF2E2BEB8, 0x4BD29352);
            td.hashA = AssetFind(0xF1754BF2, 0x934819A4);
            td.f2c = 0.0f;
            td.f10 = 50.0f;
            b->trail[1] = TrailCreate(&td);
            td.hashB = AssetFind(0xF2E2BEB8, 0x4BD29352);
            td.hashA = AssetFind(0xF1754BF2, 0x934819A6);
            td.f2c = 0.5f;
            td.f10 = 20.0f;
            b->trail[2] = TrailCreate(&td);
            b->speed = s->speed;
        }
    }
    s->flags |= 1;
    s->flags &= ~2;
}
