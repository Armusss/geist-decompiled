// u_801E241C.cpp (0x801E241C-0x801E3714): the "Plant" fear actor ("[FEAR_FOO_PLANT]"). The old u_801E241C range
// (0x801E241C-0x801E7DE0) held six files: this one, u_801E3714, u_801E47D0 (credits tips), u_801E5B3C,
// u_801E65F0 (Sniper effect) and u_801E72E0 (SniperRound effect + host states). Boundary evidence for the end:
// - .data: the actor descriptor 0x803ADF68 lists fn_801E241C, fn_801E2584, fn_801E29B0, fn_801E2DF8, fn_801E3324,
//   fn_801E335C; fn_801E3524 reads the 0x5B20-byte table 0x803ADFA0 that follows it (to 0x803B3AC0).
// - .sdata2: own pool 0x804D8DB0-0x804D8E00 (0.0f 0x804D8DC8, int-to-float double 0x804D8DC0); the next file has
//   its own 0.0f at 0x804D8E34 and double at 0x804D8E28. .rodata pool 0x80348EA0-0x80348F08 (POSSESS..SCAN,
//   "Plant", "[FEAR_FOO_PLANT]", "QUERY"); .sbss 0x804D5228-0x804D5230.
// Names are descriptive guesses; unmatched against retail unless noted.

#include "game/types.h"
#include "game/actor.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h = h * 31 + (u8)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

inline u32 StrHash(const char* s, u32 h) {
    int i;

    if (s == 0) {
        return 0;
    }
    for (i = 0; s[i] != 0; i++) {
        h = h * 31 + (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Type parameters of the plant (Actor::info).
struct PlantInfo {
    char pad0[0x18];
    int unk18;              // 0x18
    char pad1C[0x14];
    float rate;             // 0x30
    float unk34;            // 0x34: 0 = the plant tints itself while it grows
    char pad38[0x48];
    int texture;            // 0x80
    char pad84[0x10];
    int anim;               // 0x94
    char pad98[0x14];
    void* fx;               // 0xAC
};

// Per-plant state (0x34 bytes, VAlloc'd).
struct PlantData {
    int unk0;               // 0x00
    int rate;               // 0x04
    float timer;            // 0x08
    int id;                 // 0x0C: the actor's handle
    int state;              // 0x10: 0 idle, 1 active, 2 started by message, 3 dying, 4 dead
    void* fx;               // 0x14
    u8 r, g, b;             // 0x18
    int alpha;              // 0x1C
    int emitter;            // 0x20
    short texture;          // 0x24
    short anim;             // 0x26
    int enabled;            // 0x28
    float prev;             // 0x2C
    float accum;            // 0x30
};

// Save-game stream handed to the pack/unpack callbacks.
struct PlantStream {
    Actor* actor;
    int remain;
    u8* ptr;
    int count;
    int status;
};

// Particle emitter description (0xEC bytes) passed to EmitterCreate.
struct EmitterDesc {
    Vec3 pos;               // 0x00
    float unkC;             // 0x0C
    float unk10;            // 0x10
    float unk14;            // 0x14
    float unk18;            // 0x18
    int unk1C;              // 0x1C
    int unk20;              // 0x20
    float unk24;            // 0x24
    int unk28;              // 0x28
    int texture;            // 0x2C
    unsigned char unk30;    // 0x30
    char pad31[0x3B];
    float unk6C;
    float unk70;
    float unk74;
    float unk78;
    int unk7C;
    float unk80;
    float unk84;
    int unk88;
    float unk8C;
    float unk90;
    float unk94;
    int unk98;
    int unk9C;
    int unkA0;
    int unkA4;
    int unkA8;
    float unkAC;
    float unkB0;
    float unkB4;
    float unkB8;
    float unkBC;
    float unkC0;
    float unkC4;
    float unkC8;
    unsigned char color[4];
    char padD0[4];
    int unkD4;
    int unkD8;
    int unkDC;
    int unkE0;
    int unkE4;
    char padE8[4];
};

// Reply of message 0xC00 (the actor's effect object).
struct FxMsg {
    Actor* obj;             // 0x00
    int unk4;               // 0x04
    int unk8;               // 0x08
    int unkC;               // 0x0C
};

// Message 0xC02: attach an asset to an object (0x1C bytes); the object is returned in obj.
struct FxSetMsg {
    Actor* obj;             // 0x00
    int asset;              // 0x04
    int unk8;               // 0x08
    int unkC;               // 0x0C
    u8 pad10[0xC];
};

// Message 0xC15: tint an object.
struct TintMsg {
    int unk0;               // 0x00
    int asset;              // 0x04
    int unk8;               // 0x08
    u8 color[4];            // 0x0C
};

// Message 0x400 reply.
struct InspectMsg {
    Actor* actor;
    int id;
    int unk8;
    int unkC;
    float active;
    float unk14;
    int unk18;
    Actor* unk1C;
};

// Message 0x407: damage.
struct DamageMsg {
    Actor* actor;           // 0x00
    int unk04;              // 0x04
    int from;               // 0x08
    float damage;           // 0x0C
    int unk10;              // 0x10
    u32 type;               // 0x14
    u8 pad18[0x44];
};

struct HostMsg {
    Actor* target;
    int host;
    u32 anim;
    u32 key;
};

struct AnimMsg {
    int unk0;
    int unk4;
    u32 key;
    int asset;
    int unk10;
};

int ActorIsActive(Actor* a);                                // 0x80022D80
extern "C" int SendMsg(int target, int msg, void* data);    // 0x800265D4
int AssetFind(u32 bank, u32 key);                           // 0x8007EB34
int Fn80080FA8(void);
void* VAlloc(int size);
void VFree(void* p);
int ActorPlayAnim(int handle, u32 anim, int arg);           // 0x800C5654
void ActorUpdate(Actor* a, float dt);                       // 0x800E48A0
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg); // 0x800E4C64
int ActorInitBase(Actor* a);                                // 0x800E6444
void TextureLoad(short* ids, int count);
void EmitterDestroy(int emitter);
int EmitterCreate(EmitterDesc* desc);
Actor* GetPlayer(void);
int PlayerInHost(Actor* player);
void CrouchSpawnFx(Actor* a, int b);
extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
void fn_8000F550(short* ids, int count);
int fn_80019F88(void* data, Actor* a);
void* fn_80027A8C(float scale, int mode, Vec3* a, Vec3* b, void* data, int flags, int count);
void fn_80027690(void* p);
int fn_800498D0(Actor* player);
int fn_80090EA4(int id, int model);
void fn_80090974(int ctl, int layer, int anim, int c, void* cb, void* data, float w);
int fn_8016F120(void* fx, int* pos);
}

extern float lbl_804D5228;
extern Vec3 lbl_803ADFA0[];

extern "C" {
void fn_801E241C(PlantStream* s);
void fn_801E2584(PlantStream* s);
void fn_801E29B0(Actor* a, float dt);
int fn_801E2DF8(Actor* a, int msg, void* data, int arg);
int fn_801E335C(Actor* a);
void fn_801E3324(Actor* a);
}

ActorType lbl_803ADF68 = { 0, "Plant", fn_801E2DF8, fn_801E29B0, fn_801E335C, 0, fn_801E3324, fn_801E2584,
                           fn_801E241C };

// Takes n bytes off the front of a load stream and returns where they were.
inline void* StreamTake(PlantStream* s, int n) {
    void* p = s->ptr;
    s->count += n;
    s->remain -= n;
    s->ptr += n;
    return p;
}

// Load callback: unpack the plant state from a save-game stream.
void fn_801E241C(PlantStream* s) {
    PlantData* d;
    u32* tag;
    u32 hash;
    int ok;
    Actor* a = s->actor;

    if (s->count >= 0xC) {
        if (s->count < 4) {
            ok = 0;
        } else {
            tag = (u32*)StreamTake(s, 4);
            hash = StrHash("[FEAR_FOO_PLANT]");
            if (*tag == hash) {
                ok = 1;
            } else {
                ok = 0;
            }
        }
        if (ok) {
            d = (PlantData*)a->data;
            memcpy(d, s->ptr, 4);
            s->count -= 4;
            s->ptr += 4;
            memcpy((char*)d + 4, s->ptr, 4);
            s->count -= 4;
            s->ptr += 4;
        }
    }
}

// Save callback: pack the plant state into a save-game stream.
void fn_801E2584(PlantStream* s) {
    PlantData* d = (PlantData*)s->actor->data;
    u32 hash;

    if (d == 0) {
        return;
    }
    if (s->remain < 0xC) {
        s->status = 0;
        return;
    }
    hash = StrHash("[FEAR_FOO_PLANT]");
    memcpy(s->ptr, &hash, 4);
    s->count += 4;
    s->remain -= 4;
    s->ptr += 4;
    memcpy(s->ptr, d, 4);
    s->count += 4;
    s->remain -= 4;
    s->ptr += 4;
    memcpy(s->ptr, (char*)d + 4, 4);
    s->count += 4;
    s->remain -= 4;
    s->ptr += 4;
}

// Creates the plant's emitter and effects.
extern "C" void fn_801E26FC(Actor* a);
void fn_801E26FC(Actor* a) {
    PlantData* d = (PlantData*)a->data;
    EmitterDesc ed;
    FxMsg fm;
    FxSetMsg cm;
    Vec3 dir;
    Vec3 pos;
    float color[4];

    fn_8016F120(((PlantInfo*)a->info)->fx, &a->place.pos.x);
    memset(&ed, 0, sizeof(ed));
    ed.pos.x = (float)a->place.pos.x;
    ed.pos.y = (float)a->place.pos.y;
    ed.pos.z = (float)a->place.pos.z;
    ed.unkC = 0.0f;
    ed.unk10 = -1.0f;
    ed.unk14 = 0.0f;
    ed.unk18 = 0.0f;
    ed.unk1C = 1;
    ed.unk7C = 100;
    ed.unk80 = 3.0f;
    ed.unk28 = 1;
    ed.texture = d->texture;
    ed.unk30 = 100;
    ed.unk78 = 10.0f;
    ed.unk74 = 3.43f;
    ed.unk6C = 35.9692f;
    ed.unk70 = 36.4487f;
    ed.unk90 = 1.0f;
    ed.unk94 = 0.0f;
    ed.unk98 = 1;
    ed.color[0] = 255;
    ed.color[1] = 255;
    ed.color[2] = 255;
    ed.color[3] = 255;
    ed.unkA8 = 0;
    ed.unkA4 = 0;
    ed.unkD4 = -1;
    ed.unkD8 = -1;
    ed.unk88 = 0;
    ed.unk24 = 0.0f;
    ed.unkAC = 0.0f;
    ed.unkB4 = 0.0f;
    ed.unkB0 = 0.0f;
    ed.unkB8 = 0.666667f;
    ed.unkBC = 0.0f;
    ed.unkC4 = 0.1f;
    ed.unkC0 = 0.0f;
    ed.unkC8 = 0.0f;
    ed.unk9C = 0;
    ed.unkA0 = 0;
    d->emitter = EmitterCreate(&ed);
    fm.unk4 = 1;
    SendMsg(d->emitter, 0xC00, &fm);
    if (fm.obj != 0) {
        fm.obj->flags4C |= 0x20000;
    }
    cm.asset = AssetFind(0xD9044CBB, 0x216D8D);
    cm.unk8 = 1;
    cm.unkC = 1;
    SendMsg(d->id, 0xC02, &cm);
    if (cm.obj != 0) {
        cm.obj->flags4C |= 0x20000;
    }
    pos.x = (float)a->place.pos.x;
    pos.y = (float)a->place.pos.y;
    pos.z = (float)a->place.pos.z;
    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 1.0f;
    color[0] = 0.0f;
    color[1] = 1.0f;
    color[2] = 0.0705882f;
    color[3] = 1.0f;
    d->fx = fn_80027A8C(360.0f, 1, &pos, &dir, color, 0x2EE, 9);
}

// Stops the plant's emitter and effects (it starts dying).
inline void PlantStop(Actor* a) {
    PlantData* d = (PlantData*)a->data;

    EmitterDestroy(d->emitter);
    fn_8000F550(&d->texture, 1);
    fn_80027690(d->fx);
    d->state = 3;
}

// Hurts the player's ghost while it is not in a host; stops the plant once it has given enough.
inline void PlantHurt(Actor* a, float dt) {
    PlantData* d;
    int player;
    InspectMsg q;

    lbl_804D5228 += dt;
    d = (PlantData*)a->data;
    player = fn_800498D0(GetPlayer());
    SendMsg(player, 0x400, &q);
    if ((int)((u32)player >> 24) == 2 && PlayerInHost(q.actor) == 0) {
        DamageMsg m;

        m.damage = 0.001f * ((float)d->rate * (-1.0f * (d->prev - d->timer)));
        d->accum += m.damage;
        if (d->accum < -3204.0f) {
            if (d->state != 3) {
                PlantStop(a);
            }
        } else {
            m.type = 0x6CA5F172;
            m.from = a->id;
            SendMsg(player, 0x407, &m);
        }
    }
}

// Update callback.
void fn_801E29B0(Actor* a, float dt) {
    PlantData* d = (PlantData*)a->data;

    switch (d->state) {
    case 1:
    case 2:
        d->prev = d->timer;
        d->timer -= dt;
        if (d->timer <= 0.0f && 0.0f == ((PlantInfo*)a->info)->unk34) {
            TintMsg m;

            m.asset = AssetFind(0xD9044CBB, 0x6E4C24D2);
            m.unk8 = 1;
            if (d->r < 0x88) {
                d->r++;
                d->g -= 4;
                d->b--;
            }
            m.color[0] = d->r;
            m.color[1] = d->g;
            m.color[2] = d->b;
            m.color[3] = 0xFF;
            SendMsg(d->id, 0xC15, &m);
            d->timer = 327.0f;
            d->prev += d->timer;
        }
        if (d->state == 1) {
            PlantHurt(a, dt);
        }
        break;
    case 3: {
        TintMsg m;

        m.asset = AssetFind(0xD9044CBB, 0x216D8D);
        m.unk8 = 1;
        m.color[0] = 0xFF;
        m.color[1] = 0xFF;
        m.color[2] = 0xFF;
        d->alpha -= (int)(255.0f * (0.001f * dt) / 0.5f);
        d->prev = d->timer;
        d->timer -= dt;
        if (0.0f != d->timer) {
            if (d->timer < 0.0f) {
                d->timer = 0.0f;
            }
            PlantHurt(a, dt);
        }
        m.color[3] = d->alpha;
        if (d->alpha <= 0 && d->prev <= 0.0f) {
            d->alpha = 0;
            m.color[3] = 0;
            d->state = 4;
            ActorPlayAnim(d->id, 0x048561B8, d->id);
        }
        SendMsg(d->id, 0xC15, &m);
        break;
    }
    }
    ActorUpdate(a, dt);
}

extern "C" int fn_801E32D4(int ctl, Actor* a);

// Starts the plant's animation and effects.
inline int PlantStart(Actor* a, PlantData* d) {
    if (a->anim == -1) {
        a->anim = fn_80090EA4(a->id, a->model);
        if (a->anim == -1) {
            return 0;
        }
    }
    fn_80090974(a->anim, 0, d->anim, 0x10, (void*)fn_801E32D4, a, 1.0f);
    d->state = 1;
    fn_801E26FC(a);
    return 1;
}

// Message callback.
int fn_801E2DF8(Actor* a, int msg, void* data, int arg) {
    switch (msg) {
    case 0x40A: {
        HostMsg* m = (HostMsg*)data;
        PlantData* d = (PlantData*)m->target->data;
        AnimMsg am;

        if (d == 0) {
            return 0;
        }
        if (d->enabled != 1) {
            return 0;
        }
        if (ActorPlayAnim((int)a, StrHash("QUERY", m->anim), m->host)) {
            return 1;
        }
        if (m->anim == 0x3CA34BD6 && d->state == 0) {
            am.unk4 = 0;
            am.asset = -1;
            m->key = 0x3D831565;
            am.key = m->key;
            am.asset = AssetFind(0xC0A77187, 0x03E481D8);
            SendMsg(m->host, 0x40B, &am);
        }
        return 1;
    }
    case 0x409: {
        PlantData* d;
        Actor* host;
        Actor* target;

        target = ((Actor**)data)[0];
        host = ((Actor**)data)[1];
        d = (PlantData*)target->data;

        if (ActorPlayAnim((int)a, ((u32*)data)[3], ((int*)data)[2])) {
            return 1;
        }
        if (target != 0 && host != 0 && d->state == 0) {
            return PlantStart(target, d);
        }
        return 1;
    }
    case 0x405:
        ((int*)data)[4] = 0;
        return 1;
    case 0x400: {
        Actor* t = ((InspectMsg*)data)->actor;
        InspectMsg* m = (InspectMsg*)data;

        m->id = t->id;
        m->unkC = 1;
        m->active = ActorIsActive(t) ? 1.0f : 0.0f;
        m->unk14 = 0.0f;
        m->unk1C = t;
        m->unk8 = 0;
        m->unk18 = 3;
        return 1;
    }
    case 0x41D: {
        PlantData* d;
        Actor* t = ((Actor**)data)[0];

        if (fn_80019F88(data, t) != 0) {
            return 1;
        }
        switch (((int*)data)[1]) {
        case 0x03E481D8: {
            d = (PlantData*)t->data;

            if (((int*)data)[3] == 1 && d->state == 0) {
                if (PlantStart(t, d)) {
                    d->state = 2;
                    return 1;
                }
                return 0;
            }
            return 0;
        }
        case 0x27624C28: {
            d = (PlantData*)t->data;

            if (d != 0) {
                d->enabled = ((int*)data)[3];
                return 1;
            }
            return 0;
        }
        }
        return 0;
    }
    case 0: {
        Actor* t = ((Actor**)data)[0];
        PlantData* d = (PlantData*)t->data;

        if (Fn80080FA8() == 0 && d->state == 0 && d->enabled == 1) {
            CrouchSpawnFx(t, 1);
        }
        return ActorDefaultMsg(a, msg, data, arg);
    }
    case 1: {
        u32 flags = ((u32*)data)[2];
        PlantData* d = (PlantData*)(((Actor**)data)[0])->data;
        Actor* o;

        if (flags & 0x08000000) {
            return 0;
        }
        if (d->state != 0) {
            return 0;
        }
        o = ((Actor**)data)[8];
        if (o != 0 && (int)(o->handle >> 24) == 0x13 && (flags & 0x04000000)) {
            return 0;
        }
        break;
    }
    case 3:
    case 4:
        return 0;
    }
    return ActorDefaultMsg(a, msg, data, arg);
}

// Animation callback: the plant stops when its animation ends.
int fn_801E32D4(int ctl, Actor* a) {
    PlantStop(a);
    return 1;
}

// Destroy callback.
void fn_801E3324(Actor* a) {
    VFree(a->data);
    a->data = 0;
}

// Init callback.
int fn_801E335C(Actor* a) {
    PlantData* d;
    FxSetMsg fm;
    TintMsg tm;

    if (ActorInitBase(a) == 0) {
        a->type = 0;
        return 0;
    }
    if (a->data == 0) {
        d = (PlantData*)VAlloc(0x34);
        if (d == 0) {
            return 0;
        }
        a->data = d;
    } else {
        d = (PlantData*)a->data;
    }
    d->rate = (int)((PlantInfo*)a->info)->rate;
    d->unk0 = ((PlantInfo*)a->info)->unk18;
    d->id = a->handle;
    d->state = 0;
    d->r = 0x7D;
    d->g = 0x88;
    d->b = 0x43;
    d->alpha = 0xFF;
    d->timer = 327.0f;
    d->prev = 327.0f;
    d->emitter = -1;
    d->anim = ((PlantInfo*)a->info)->anim;
    d->texture = ((PlantInfo*)a->info)->texture;
    d->fx = (void*)-1;
    d->enabled = 1;
    d->accum = 0.0f;
    TextureLoad(&d->texture, 1);
    fm.asset = AssetFind(0xD9044CBB, 0x216D8D);
    fm.unk8 = 0;
    fm.unkC = 1;
    SendMsg(d->id, 0xC02, &fm);
    if (0.0f == ((PlantInfo*)a->info)->unk34) {
        tm.asset = AssetFind(0xD9044CBB, 0x6E4C24D2);
        tm.unk8 = 1;
        tm.color[0] = 0x7D;
        tm.color[1] = 0x88;
        tm.color[2] = 0x43;
        tm.color[3] = 0xFF;
        SendMsg(d->id, 0xC15, &tm);
    }
    a->flags4C |= 0x20000;
    return 1;
}

// Scales the plant's shared point table (lbl_803ADFA0, 0x5B20 bytes) by s.
extern "C" void fn_801E3524(float s);
void fn_801E3524(float s) {
    int i;

    for (i = 0; i < 0x792; i++) {
        lbl_803ADFA0[i + 2].x *= s;
        lbl_803ADFA0[i + 2].y *= s;
        lbl_803ADFA0[i + 2].z *= s;
    }
}
