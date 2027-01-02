// u_801D0C18.cpp: 0x801D0C18-0x801D25CC, 12 functions. The "Fire" actor type.
// Split from u_801BF578 (0x801BF578-0x801D9A70). Evidence for the boundaries:
//   actor type descriptor 0x803AD370 {0, "Fire", fn_801D12D8, fn_801D1054, fn_801D0E10, 0, fn_801D0FCC, ...}
//   string pool 0x803488D8 (POSSESS..SCAN, "Fire", the firetwo/darksmoke texture paths, "imp_flame")
//   texture table 0x803AD3A0, tables 0x803AD420/0x803AD7D0, 0x803ADB80; .sdata2 0x804D8BA0-0x804D8BC8
//   fn_801D0C18 is called by ImpFireBallSpawn
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>

#include <string.h>
#include "game/types.h"
#include "game/actor.h"
#include "game/msg.h"

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Fires close to each other share one light: the group (VAlloc'd, 0x14 bytes) holds the light and the
// handles of up to four fires.
struct FireGroup {
    int light;                                 // 0x00 (-1: none)
    int members[4];                            // 0x04 (-1: free)
};

// Per-actor state (VAlloc'd, 0x34 bytes, at actor +0xA4).
struct Fire {
    int id;                                    // 0x00: the fire's handle
    float life;                                // 0x04
    void (*onOut)(int arg);                    // 0x08: called when the fire goes out
    float outTime;                             // 0x0C: time since it went out (-1 while burning)
    int onOutArg;                              // 0x10
    int sound;                                 // 0x14
    int emitters[4];                           // 0x18
    FireGroup* group;                          // 0x28
    float fade;                                // 0x2C
    int light;                                 // 0x30
};

// One particle group of an emitter description.
struct EmitterGroup {
    int asset;  // 0x00
    int unk4;   // 0x04
};

// Particle emitter description (0xEC bytes); one per emitter in .data. Same layout as in u_800D32E8.
struct EmitterDesc {
    Vec3 pos;               // 0x00
    float rot[4];           // 0x0C
    int unk1C;              // 0x1C
    int state;              // 0x20
    float field24;          // 0x24
    int field28;            // 0x28
    EmitterGroup groups[8]; // 0x2C
    float field6C;          // 0x6C
    float field70;          // 0x70
    float field74;          // 0x74
    float field78;          // 0x78
    int field7C;            // 0x7C
    float field80;          // 0x80
    float field84;          // 0x84
    int field88;            // 0x88
    float field8C;          // 0x8C
    float field90;          // 0x90
    float field94;          // 0x94
    int field98;            // 0x98
    int count9C;            // 0x9C
    void* listA0;           // 0xA0
    int countA4;            // 0xA4
    void* listA8;           // 0xA8
    float rampA[4];         // 0xAC
    float rampB[4];         // 0xBC
    u8 colorA[4];           // 0xCC
    u8 colorB[4];           // 0xD0
    u8 padD4[8];            // 0xD4
    int fieldDC;            // 0xDC
    int fieldE0;            // 0xE0
    int fieldE4;            // 0xE4
    int fieldE8;            // 0xE8
};

// Spawn request passed to fn_800C7E80 (0x38 bytes; only the fields set here are named).
struct FireSpawn {
    Vec3 pos;    // 0x00
    int unkC[4]; // 0x0C
    void* asset; // 0x1C
    int unk20;   // 0x20
    int unk24;   // 0x24
    int unk28;   // 0x28
    int unk2C[3]; // 0x2C
};

struct SplineNameEntry {
    const char* path;
    unsigned long bank;
    int unk8;
    int unkC;
};

extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_800C8198();
void* fn_800C7E80(void* desc);
int fn_8001F718(Actor* a, IVec3* ray, int b, int c, int (*cb)(Actor*, int*), int* out);
int fn_8001ED98(IVec3* center, int radius, int (*cb)(Actor*, FireGroup**), void* arg, int flag);
int fn_8016F120(int sound, IVec3* pos);
void fn_8016EEF4(int sound);
void fn_8016EDD8(int sound, IVec3* pos);
// 0x800D37FC is EmitterDescBlend__FfUlP5Actor... (float first): that prototype swaps two argument loads in
// fn_801D1054, so the old one stays for now.
void fn_800D37FC(int emitter, Actor* a, EmitterDesc* desc, void* fade, float t);
void fn_80027690(int light);
int fn_80027A58(int a, Vec3* pos, Vec4* color, int radius, int b);
void fn_800277B0(int light, Vec3* pos, int a, int* radius);
int fn_80212730(int id);
int fn_80212814(int handle, int a, int b, int c, int d, int e);
int fn_802127A0(int handle, int a, int b, void* c, int d, int e, int f);
int fn_8021284C(int handle);
int fn_800201E4(int a, Vec3* seg, int b, int c, int d);
void fn_8000F550(short* tex, int count);
}
void EmitterSetEnabled(u32 emitter, int on);   // 0x800D3430
int PlayerGetPossessor(int id);   // 0x80049888
int FxFind(const char* name);
void HazardSetActive(int light, int on);
void HazardMove(int light, Vec3* pos);
void HazardDestroy(int light);
void* AssetFind(unsigned long table, unsigned long key);
int HazardSplineZoneCreate(Actor* actor, int handle, float* pos, int type, float a, float b, float c, float d);
void SplineClearNameHashes(SplineNameEntry* entries, int count);
int SplineAssetResolve(SplineNameEntry* entries, int count, int index);
int ActorInitBase(Actor* actor);
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg);
void ActorUpdate(Actor* actor, float dt);
void EmitterDestroy(int emitter);
void TextureLoad(short* ids, int count);
int EmitterCreate(EmitterDesc* desc);
void EmitterAttach(int emitter, int owner, const char* name);
void ActorRender(Actor* actor);
void ActorFn800231A8(Actor* a);
void ActorUnlinkOwnerObjects(Actor* a);
int ActorFn80022FD8(Actor* a);
void ActorRelinkOwners(Actor* a);
int ActorIsActive(Actor* a);
void* VAlloc(int size);
void VFree(void* p);
int ActorPlayAnim(int handle, u32 hash, int arg);

extern "C" int fn_801D12D8(Actor* actor, int msg, void* data, int arg);
extern "C" void fn_801D1054(Actor* actor, float dt);
extern "C" int fn_801D0E10(Actor* actor);
extern "C" void fn_801D0FCC(Actor* actor);
extern "C" void fn_801D0FC8(Actor* actor);
extern "C" void fn_801D0FC4(Actor* actor);
extern "C" void fn_801D1A48(Fire* f);
extern "C" void fn_801D1D3C(Fire* f);
extern "C" int fn_801D0FA4(Actor* a, int* out);
extern "C" int fn_801D2114(Actor* actor, Fire* f);
extern "C" int fn_801D20BC(Actor* a, FireGroup** out);

ActorType lbl_803AD370 = {
    0, "Fire", fn_801D12D8, fn_801D1054, fn_801D0E10, 0, fn_801D0FCC,
    {(void*)fn_801D0FC8, (void*)fn_801D0FC4, 0, 0, 0},
};

SplineNameEntry lbl_803AD3A0[8] = {
    {"p:\\fear\\data\\particles\\firetwo\\OrangeGlow.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\particles\\firetwo\\fire01.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\particles\\firetwo\\fire02.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\particles\\firetwo\\fire03.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\particles\\firetwo\\fire04.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\common models\\fire_collision_box\\darksmoke.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\common models\\fire_collision_box\\darksmoke2.tga", 0xF2E2BEB8, 0, 0},
    {"p:\\fear\\data\\common models\\fire_collision_box\\darksmoke3.tga", 0xF2E2BEB8, 0, 0},
};

// Emitter descriptions and fade curves (not written out yet: 0x803AD420 and 0x803AD7D0).
extern EmitterDesc lbl_803AD420[4];
extern char lbl_803AD7D0[4][0xEC];

Vec4 lbl_803ADB80 = {1.0f, 0.4f, 0.0f, 1.0f};

inline void IVecToVec(Vec3* out, IVec3* in) {
    out->x = (float)in->x;
    out->y = (float)in->y;
    out->z = (float)in->z;
}

// Tells the light to switch on.
static inline void LightTurnOn(int light) {
    QueryMsg m;
    m.hash = 0xFCC8CDD8;
    *(int*)&m.result = 1;
    m.unk8 = 0;
    SendMsg(light, 0x41D, &m);
}

// Moves the group's light to the centre of its burning fires (or removes it).
inline void FireGroupLight(FireGroup* g) {
    int n = 0;
    if (g != 0) {
        MsgResult r;
        Vec3 c;
        int i;
        c.x = 0.0f;
        c.y = 0.0f;
        c.z = 0.0f;
        for (i = 0; i < 4; i++) {
            if (g->members[i] != -1 && SendMsg(g->members[i], 0x400, &r) && r.p != 0 &&
                ActorFn80022FD8((Actor*)r.p)) {
                Actor* a = (Actor*)r.p;
                n++;
                float x = a->place.pos.x;
                float y = a->place.pos.y;
                float z = a->place.pos.z;

                c.x += x;
                c.y += y;
                c.z += z;
            }
        }
        if (n > 0) {
            int radius;
            float inv;
            if (g->light == -1) {
                g->light = fn_80027A58(1, &c, &lbl_803ADB80, 2000, 9);
            }
            radius = (n / 4) * 2000 + 2000;
            inv = (float)(1 / n);
            c.x *= inv;
            c.y *= inv;
            c.z *= inv;
            fn_800277B0(g->light, &c, 0, &radius);
            LightTurnOn(g->light);
        } else {
            if (g->light != -1) {
                fn_80027690(g->light);
                g->light = -1;
            }
        }
    }
}

// Places a new fire on the ground under `pos`.
extern "C" int fn_801D0C18(Vec3* pos, void (*onOut)(int arg), int arg) {
    Fire* f;
    Actor* a;
    IVec3 ray[2];
    int ground[3];
    FireSpawn spawn;

    if (fn_800C8198() == 0) {
        return 0;
    }
    f = (Fire*)VAlloc(sizeof(Fire));
    memset(f, 0, sizeof(Fire));
    spawn.unk20 = 0x0D0270C1;
    spawn.asset = AssetFind(0x87DE5E6A, 0xD46C0A13);
    spawn.unk28 = -1;
    spawn.pos = *pos;
    a = (Actor*)fn_800C7E80(&spawn);
    if (a == 0) {
        VFree(f);
        return 0;
    }
    ray[0] = a->place.pos;
    ray[1] = a->place.pos;
    ray[0].z += 200;
    ray[1].z -= 100000;
    if (fn_8001F718(a, ray, 0, 0, fn_801D0FA4, ground)) {
        a->place.pos.z = ground[0];
    }
    a->data = f;
    a->type = &lbl_803AD370;
    f->id = a->id;
    f->life = 4800.0f;
    f->onOut = onOut;
    f->onOutArg = arg;
    f->outTime = -1.0f;
    f->group = 0;
    fn_801D1D3C(f);
    f->sound = fn_8016F120(FxFind("imp_flame"), &a->place.pos);
    f->light = HazardSplineZoneCreate(a, a->handle, (float*)pos, 0x20EE36, 0.0f, 800.0f, 10.0f, 1500.0f);
    if (f->light >= 0) {
        HazardSetActive(f->light, 0);
    }
    SplineClearNameHashes(lbl_803AD3A0, 8);
    if (fn_801D2114(a, f) == 0) {
        ActorRender(a);
        return 0;
    }
    return 1;
}

extern "C" int fn_801D0E10(Actor* actor) {
    Fire* f;
    Vec3 pos;

    if (ActorInitBase(actor) == 0) {
        actor->type = 0;
        return 0;
    }
    f = (Fire*)VAlloc(sizeof(Fire));
    memset(f, 0, sizeof(Fire));
    actor->data = f;
    actor->type = &lbl_803AD370;
    f->id = actor->id;
    f->life = 4800.0f;
    f->onOut = 0;
    f->onOutArg = 0;
    f->outTime = -1.0f;
    IVecToVec(&pos, &actor->place.pos);
    f->group = 0;
    fn_801D1D3C(f);
    f->sound = fn_8016F120(FxFind("imp_flame"), &actor->place.pos);
    f->light = HazardSplineZoneCreate(actor, actor->handle, (float*)&pos, 0x20EE36, 0.0f, 800.0f, 1500.0f, 10.0f);
    if (f->light >= 0) {
        HazardSetActive(f->light, 0);
    }
    SplineClearNameHashes(lbl_803AD3A0, 8);
    if (fn_801D2114(actor, f) == 0) {
        ActorRender(actor);
        return 0;
    }
    return 1;
}

// Ground probe callback of fn_801D0C18.
extern "C" int fn_801D0FA4(Actor* a, int* out) {
    out[0] = a->handle;
    out[1] = ((int*)a)[3];
    out[2] = -1;
    return 1;
}

extern "C" void fn_801D0FC4(Actor* actor) {}

extern "C" void fn_801D0FC8(Actor* actor) {}

extern "C" void fn_801D0FCC(Actor* actor) {
    Fire* f = (Fire*)actor->data;
    int i;

    for (i = 0; i < 4; i++) {
        EmitterDestroy(f->emitters[i]);
    }
    if (f->sound != -1) {
        fn_8016EEF4(f->sound);
        f->sound = -1;
    }
    HazardDestroy(f->light);
    fn_801D1A48(f);
    VFree(f);
}

inline bool ActorIsHidden(Actor* a) {
    bool hidden = false;
    if (a != 0 && ((a->flags4C & 0x40) || (a->flags4C & 1) || (int)(a->handle >> 24) == 0xC)) {
        hidden = true;
    }
    return hidden;
}

extern "C" void fn_801D1054(Actor* actor, float dt) {
    Fire* f = (Fire*)actor->data;
    int i;

    if (f->emitters[0] == -1) {
        fn_801D2114(actor, f);
    }
    if (f->life > 0.0f) {
        if (f->fade < 1.0f - f->life / 4800.0f) {
            float max;
            f->fade = 0.001f * dt + f->fade;
            max = 1.0f - f->life / 4800.0f;
            f->fade = f->fade < max ? f->fade : max;
            for (i = 0; i < 4; i++) {
                fn_800D37FC(f->emitters[i], actor, &lbl_803AD420[i], lbl_803AD7D0[i], f->fade);
            }
        }
        {
            Vec3 pos;
            IVecToVec(&pos, &actor->place.pos);
            HazardMove(f->light, &pos);
        }
    } else if (f->outTime < 0.0f) {
        f->outTime = 0.0f;
        for (int j = 0; j < 4; j++) {
            EmitterSetEnabled(f->emitters[j], 0);
        }
        if (f->sound != -1) {
            fn_8016EEF4(f->sound);
            f->sound = -1;
        }
        HazardDestroy(f->light);
        fn_801D1A48(f);
        if (f->onOut != 0) {
            f->onOut(f->onOutArg);
        }
    } else {
        f->outTime += dt;
        if (f->outTime > 5000.0f) {
            for (i = 0; i < 4; i++) {
                EmitterDestroy(f->emitters[i]);
            }
            ActorRender(actor);
            return;
        }
    }
    ActorRelinkOwners(actor);
    ActorUpdate(actor, dt);
    if (!ActorIsHidden(actor) && f->light >= 0) {
        HazardSetActive(f->light, 0);
    }
}

// Message 0x415: play an animation.
struct PlayAnimMsg {
    Actor* actor;  // 0x00
    int anim;      // 0x04
    int arg;       // 0x08
    int custom;    // 0x0C
    int params[1]; // 0x10
};

extern "C" int fn_801D12D8(Actor* self, int msg, void* data, int arg) {
    int* d = (int*)data;
    Actor* actor = (Actor*)d[0];
    Fire* f = (Fire*)actor->data;
    int i;

    switch (msg) {
    case 0xC00:
        if (d[1] != 0) {
            if (f->sound == -1) {
                f->sound = fn_8016F120(FxFind("imp_flame"), &actor->place.pos);
            }
            if (ActorFn80022FD8(actor) == 0) {
                ActorFn800231A8(actor);
            }
            for (i = 0; i < 4; i++) {
                EmitterDestroy(f->emitters[i]);
                f->emitters[i] = -1;
            }
        } else {
            for (i = 0; i < 4; i++) {
                EmitterSetEnabled(f->emitters[i], d[1]);
            }
            if (f->sound != -1) {
                fn_8016EEF4(f->sound);
                f->sound = -1;
            }
            if (ActorFn80022FD8(actor)) {
                ActorUnlinkOwnerObjects(actor);
            }
        }
        HazardSetActive(f->light, d[1]);
        FireGroupLight(f->group);
        break;
    case 0xC07: {
        Vec3 pos;
        ActorDefaultMsg(self, msg, data, arg);
        if (f->sound != -1) {
            fn_8016EDD8(f->sound, &actor->place.pos);
        }
        fn_801D1A48(f);
        fn_801D1D3C(f);
        IVecToVec(&pos, &actor->place.pos);
        HazardMove(f->light, &pos);
        return 1;
    }
    case 0x407:
        switch (d[5]) {
        case 0x11A6B:
            if ((int)((unsigned long)d[2] >> 24) == 2) {
                Actor* from = (Actor*)PlayerGetPossessor(d[2]);
                Vec3 seg[2];
                IVecToVec(&seg[0], &actor->place.pos);
                IVecToVec(&seg[1], &from->place.pos);
                if (fn_800201E4((int)from, seg, 0, 0, 0)) {
                    return 1;
                }
            }
            if (f->life > 0.0f) {
                f->life -= *(float*)&d[3];
                if (f->life <= 0.0f) {
                    ActorPlayAnim(f->id, 0xDC04E3D5, d[2]);
                }
            }
            break;
        default:
            return 1;
        }
        break;
    case 1:
        return 0;
    case 3:
    case 4:
        return 0;
    case 0x415: {
        PlayAnimMsg* m = (PlayAnimMsg*)data;

        if (m->anim != -1) {
            int r;

            if (m->custom != 0) {
                r = fn_802127A0(actor->handle, m->anim, m->arg, m->params, 1, 0, 0);
            } else {
                r = fn_80212814(actor->handle, m->anim, m->arg, 1, 0, 0);
            }
            fn_801D1A48(f);
            fn_801D1D3C(f);
            SendMsg(f->group->light, 0x415, m);
            return r;
        }
        return fn_8021284C(actor->handle);
    }
    case 6: {
        short tex[9];

        if (f->light >= 0) {
            if (d[1] == 1 && ActorIsActive(actor)) {
                HazardSetActive(f->light, 1);
            } else {
                HazardSetActive(f->light, 0);
            }
        }
        tex[0] = SplineAssetResolve(lbl_803AD3A0, 8, 0);
        tex[1] = SplineAssetResolve(lbl_803AD3A0, 8, 0);
        tex[2] = SplineAssetResolve(lbl_803AD3A0, 8, 5);
        tex[3] = SplineAssetResolve(lbl_803AD3A0, 8, 6);
        tex[4] = SplineAssetResolve(lbl_803AD3A0, 8, 7);
        tex[5] = SplineAssetResolve(lbl_803AD3A0, 8, 1);
        tex[6] = SplineAssetResolve(lbl_803AD3A0, 8, 2);
        tex[7] = SplineAssetResolve(lbl_803AD3A0, 8, 3);
        tex[8] = SplineAssetResolve(lbl_803AD3A0, 8, 4);
        if (d[1] != 0) {
            TextureLoad(tex, 9);
        } else {
            fn_8000F550(tex, 9);
        }
        break;
    }
    case 2:
    case 5:
    case 0x41E:
        break;
    }
    return ActorDefaultMsg(self, msg, data, arg);
}

// Leaves the fire's group; frees the group when it is empty.
// Removes `id` from the group; returns whether any member is left.
inline int FireGroupRemove(FireGroup* g, int id) {
    int busy = 0;

    for (int i = 0; i < 4; i++) {
        if (g->members[i] == id) {
            g->members[i] = -1;
        }
        if (g->members[i] != -1) {
            busy = 1;
        }
    }
    return busy;
}

// Retail calls this out of line (bl from fn_801D1054 and twice from fn_801D12D8).
#pragma auto_inline off
extern "C" void fn_801D1A48(Fire* f) {
    FireGroup* g = f->group;

    if (g != 0) {
        int busy = FireGroupRemove(g, f->id);

        FireGroupLight(f->group);
        if (!busy) {
            VFree(g);
        }
        f->group = 0;
    }
}
#pragma auto_inline on

// Joins a group of a fire nearby, or starts a new one.
extern "C" void fn_801D1D3C(Fire* f) {
    FireGroup* g;

    if (f->group == 0 && fn_80212730(f->id) == -1) {
        MsgResult r;
        g = 0;
        if (SendMsg(f->id, 0x400, &r) && r.p != 0 &&
            fn_8001ED98(&((Actor*)r.p)->place.pos, 2000, fn_801D20BC, &g, 0) && g != 0) {
            if (g->members[0] == -1) {
                g->members[0] = f->id;
                f->group = g;
            }
            if (g->members[1] == -1) {
                g->members[1] = f->id;
                f->group = g;
            }
            if (g->members[2] == -1) {
                g->members[2] = f->id;
                f->group = g;
            }
            if (g->members[3] == -1) {
                g->members[3] = f->id;
                f->group = g;
            }
        }
    }
    if (f->group == 0) {
        g = (FireGroup*)VAlloc(sizeof(FireGroup));
        if (g == 0) {
            return;
        }
        memset(g, -1, sizeof(FireGroup));
        g->members[0] = f->id;
        f->group = g;
    }
    FireGroupLight(f->group);
}

// Search callback: finds another fire's group.
extern "C" int fn_801D20BC(Actor* a, FireGroup** out) {
    if (a != 0 && (int)(a->handle >> 24) == 1 && a->info != 0 && ((int*)a->info)[1] == 0x20EE36) {
        FireGroup* g = ((Fire*)a->data)->group;
        if (g != 0) {
            *out = g;
        }
        return 1;
    }
    return 0;
}

// Creates the four particle emitters at the actor's position.
extern "C" int fn_801D2114(Actor* actor, Fire* f) {
    EmitterDesc desc;
    int i;
    float x, y, z;

    f->emitters[0] = f->emitters[1] = f->emitters[2] = f->emitters[3] = -1;
    lbl_803AD420[0].groups[0].asset = SplineAssetResolve(lbl_803AD3A0, 8, 0);
    lbl_803AD420[1].groups[0].asset = SplineAssetResolve(lbl_803AD3A0, 8, 0);
    lbl_803AD420[2].groups[0].asset = SplineAssetResolve(lbl_803AD3A0, 8, 5);
    lbl_803AD420[2].groups[1].asset = SplineAssetResolve(lbl_803AD3A0, 8, 6);
    lbl_803AD420[2].groups[2].asset = SplineAssetResolve(lbl_803AD3A0, 8, 7);
    lbl_803AD420[3].groups[0].asset = SplineAssetResolve(lbl_803AD3A0, 8, 1);
    lbl_803AD420[3].groups[1].asset = SplineAssetResolve(lbl_803AD3A0, 8, 2);
    lbl_803AD420[3].groups[2].asset = SplineAssetResolve(lbl_803AD3A0, 8, 3);
    lbl_803AD420[3].groups[3].asset = SplineAssetResolve(lbl_803AD3A0, 8, 4);
    x = actor->place.pos.x;
    y = actor->place.pos.y;
    z = actor->place.pos.z;
    for (i = 0; i < 4; i++) {
        desc = lbl_803AD420[i];
        desc.pos.x += x;
        desc.pos.y += y;
        desc.pos.z += z;
        f->emitters[i] = EmitterCreate(&desc);
        if (f->emitters[i] == -1) {
            return 0;
        }
        EmitterAttach(f->emitters[i], f->id, 0);
    }
    return 1;
}
