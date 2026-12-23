// u_80294548.cpp (0x80294548-0x80299F0C): the DemonCarrier host actor ("CarrierDemon_flame",
// "DemonCarrier_ShootSpikes", ..., bones BONE_RIGHTREARLEG01 ...) and its behaviour table. The old u_80294548
// range (0x80294548-0x8029C0AC) held four files; the other three are u_80299F0C.cpp (SpitAndSqueal effect),
// u_8029A5E4.cpp and u_8029B070.cpp. Boundary evidence for the end at 0x80299F0C:
// - .sdata2: this file's pool is 0x804DA650-0x804DA720 (0.0f at 0x804DA658, int-to-float double 0x804DA688);
//   the next file has its own 0.0f at 0x804DA720. fn_80299994..fn_80299E60 (the last functions here) read the behaviour table
//   0x803C3050, whose entries are this file's fn_802997DC..fn_8029994C.
// - .rodata: string pool 0x8034B688-0x8034B7C0 starting with the ghost-action name table (POSSESS..SCAN); the
//   next file's pool starts with its own copy of the table at 0x8034B7C0.
// - .data 0x803C2C08-0x803C30B0, .sdata 0x804D3810-0x804D3848, .sbss 0x804D5708-0x804D5718 and .bss
//   0x804A44F8-0x804A4598 are referenced only from this range.
// No duplicated constant inside the range, so it stays one file.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/owner.h"
#include "game/msg.h"
#include "game/bufarray.h"

// An emitter and its remaining time, kept in two growable arrays.
struct CarrierEmitter {
    int handle;
    int time;
};
typedef BufferArray<CarrierEmitter> CarrierList;

// The carrier's own state block at owner +0x134.
struct CarrierData {
    int state;          // 0x00: current state (index into the 0x18-byte state table 0x803C2CE0)
    int next;           // 0x04: state to return to
    u8 pad08[0x14 - 0x08];
    int sound;          // 0x14
    u8 pad18[0x1C - 0x18];
    Owner* owner;       // 0x1C
    int unk20;          // 0x20
    int unk24;          // 0x24
    u8 pad28[0x2C - 0x28];
    float unk2C;        // 0x2C
    u8 pad30[0x38 - 0x30];
    float unk38;        // 0x38
    u8 pad3C[0x40 - 0x3C];
    int blur;           // 0x40: handle from fn_8007EF48("Blur"), -1 when none
    float unk44;        // 0x44
    int unk48;          // 0x48
    int hazard;         // 0x4C
    u8 pad50[0x54 - 0x50];
    CarrierList* emitters;     // 0x54
    CarrierList* list;         // 0x58
};

// The behaviour-state block at owner +0x130 as this file uses it.
struct CarrierBehState {
    u8 pad00[0x18];
    int unk18;          // 0x18
    u8 pad1C[0x28 - 0x1C];
    float unk28;        // 0x28
    u8 pad2C[0x30 - 0x2C];
    int unk30;          // 0x30
    u8 pad34[0x38 - 0x34];
    u32 flags;          // 0x38
};


// Type data at owner +0xC4 (animation bank and set).
struct CarrierInfo {
    u8 pad00[0x14];
    int bank;           // 0x14
    int sounds;         // 0x18
    int set;            // 0x1C
};

// Payload of this file's message handlers.
struct CarrierMsg {
    Owner* owner;       // 0x00
    int arg;            // 0x04
    int unk08;          // 0x08
    int result;         // 0x0C
    char mtx[0x30];     // 0x10
};

// One 0x18-byte entry of the state table (0x803C2CE0): animation name, four hooks and the state's name.
struct CarrierStateDef {
    int anim;
    void (*enter)(Owner* o);            // 0x04
    int (*leave)(Owner* o, int next);   // 0x08
    int (*update)(Owner* o);            // 0x0C
    void* unk10;                        // 0x10
    const char* name;       // 0x14
};
extern CarrierStateDef lbl_803C2CE0[];

extern "C" {
int fn_80297CDC(void* p);
void fn_80294564(CarrierData* d, void* p);
void fn_80298718(void* p, int a, int b, float t);
}
int HasCondition(void* conditions, int bit);
void ConditionSetBit(void* cond, int bit, int value);
void HazardSetActive(int hazard, int on);
int ZoneClassifyDirection(void* self, Vec3* dir);
struct ExtraHolder;
void ExtraTrailAttach(ExtraHolder* h);
extern "C" int fn_80212730(int handle);
extern void* lbl_804D3828;
extern "C" void* fn_8016F120(void* fx, IVec3* pos);
extern "C" int fn_8016325C(Beh* b);
extern void* lbl_804D382C;
int Rand(void);
extern "C" int rand(void);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" int fn_80295398(CarrierMsg* m);
extern "C" int fn_80298A60(Owner* o);
extern "C" int fn_80299588(Owner* o);
extern "C" void fn_800A1860(unsigned long bank, unsigned long anim);
void AnimBankUnref(unsigned long bank, unsigned long anim);
extern "C" void fn_8028C188(void* out, char* data, int len);
Actor* GetPlayer();
int PlayerInHost(Actor* a);
void EmitterSetEnabled(unsigned long emitter, int on);
void FontRelease(int font);
int fn_8007EF48(int id, int layer, const char* name, int a, int b, int c, int d, int e, int callback, int arg);
extern "C" int fn_800AFD20(void* actor);
int ModelAnimate(int model, char* bones, int a);
extern "C" Mtx34* fn_8003A1F0(int model, int node, int anim);
extern "C" void fn_8003F15C(int model, void* mtx, int anim, void* a, int* params, float f);
extern "C" int fn_80162940(void* beh, int flags);
void ModelNodeSetup(int model, int node, int a, int b);
int ModelFindBone(int model, int id);
void Mtx34SetTranslation(Mtx34* m, const Vec3* v);
extern "C" void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);
extern float lbl_804D3840;
extern float lbl_804D3844;
extern "C" int fn_8008EA9C(int sound, int a);
extern "C" int fn_8008E964(int sound);
int ActorPlayAnim(int actor, unsigned long anim, int arg);
void HazardMove(int hazard, Vec3* pos);
void EmitterDestroy(int emitter);
void fn_8007EE6C(int index, int a, int b, int c, int d, int e);
extern int lbl_804D3810;
extern int lbl_804D570C;

// Draw parameter blocks of fn_80295398 (0x803C2EFC-0x803C2FEC).
static int sCarrierDrawA[15] = {0x114, 0x42480000, (int)0xBF800000, 0, 0, 0xC8, 0xFF, 0xC8, 0x2D, 0xFF, 0xFF, 0xFF, 0xFF,
                                -1, 0};
static int sCarrierDrawB[15] = {0x40, 0, 0, 0x40A00000, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, -1, 0};
static int sCarrierDrawC[15] = {0x100, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, -1, 0};
static int sCarrierDrawD[15] = {0x1034, 0, (int)0xC1280000, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, -1, 0};

// Sends the state's name followed by a newline into a 0x41E reply (the same helper as u_802D77AC's).
static inline void CarrierStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Asks the actor's own 0x41E handler whether it is the carrier's attack state (inlined into fn_8029509C).
static inline int CarrierInState11(Owner* o) {
    QueryMsg q;

    q.hash = 0x3D3B158;
    SendMsg(o->id, 0x41E, &q);
    if (*(int*)&q.result == 0xB) {
        return 1;
    }
    return 0;
}
void* VAlloc(int size);
void VFree(void* p);

//@@80294548
// For-each callback: keep the highest owner id.
extern "C" int fn_80294548(Owner* o, int* best);
int fn_80294548(Owner* o, int* best) {
    if (*best < o->id) {
        *best = o->id;
    }
    return 1;
}
//@@end
// TODO (not drafted yet, 0x758 bytes at 0x80294564)
// fn_80294564
// Message handler of the carrier in its normal form.
extern "C" int fn_80294CBC(int msg, void* data) {
    CarrierMsg* m = (CarrierMsg*)data;
    Owner* o = m->owner;
    CarrierBehState* bs = (CarrierBehState*)o->state;

    switch (msg) {
    case 0:
        return fn_80295398(m);
    case 0x3300:
        return !(bs->flags & 1);
    case 6: {
        CarrierInfo* info = (CarrierInfo*)o->info;
        if (info) {
            if (m->arg) {
                fn_800A1860(info->bank, info->sounds);
            } else {
                AnimBankUnref(info->bank, info->sounds);
            }
        }
        return 0;
    }
    case 0x407:
        return fn_80298A60(o);
    case 0x41E: {
        CarrierData* d = (CarrierData*)o->unk134;
        switch (m->arg) {
        case 0x3D3B158:
            m->result = 0xA;
            return 1;
        case (int)0xAD8576FA:
            CarrierStateName((Buffer*)&m->result, lbl_803C2CE0[d->state].name);
            return 0;
        }
        return 0;
    }
    case 0xC14: {
        Actor* player = GetPlayer();
        switch (m->result) {
        case (int)0xFCFCA566: {
            CarrierData* d = (CarrierData*)o->unk134;
            CarrierEmitter* e;
            for (e = d->list->Begin(); e != d->list->End(); e++) {
                EmitterSetEnabled(e->handle, 0);
            }
            for (e = d->emitters->Begin(); e != d->emitters->End(); e++) {
                EmitterSetEnabled(e->handle, 0);
            }
            return 1;
        }
        case 0x7BDA2B92: {
            CarrierData* d = (CarrierData*)o->unk134;
            if (d) {
                if (d->blur == -1) {
                    float x = (float)rand() / 32767.0f;
                    float y = (float)rand() / 32767.0f;
                    d->blur = fn_8007EF48(-1, 0, "Blur", (int)(lbl_804D3840 * y + 0.5f * lbl_804D3840),
                                          (int)(lbl_804D3840 * x + 0.5f * lbl_804D3840), 0, 0, 0, 0, 0);
                }
                d->unk44 = lbl_804D3840;
            }
            return 1;
        }
        }
        return 0;
    }
    case 0x3000: {
        CarrierData* d = (CarrierData*)o->unk134;
        if (d->blur != -1) {
            FontRelease(d->blur);
            d->blur = -1;
        }
        return 0;
    }
    case 0xC00: {
        CarrierData* d = (CarrierData*)o->unk134;
        if (m->arg == 0 && d->blur != -1) {
            FontRelease(d->blur);
            d->blur = -1;
        }
        return 0;
    }
    }
    return 0;
}
//@@80295094
extern "C" float fn_80295094(void);
float fn_80295094(void) {
    return 0.0f;
}
//@@end
// Message handler of the carrier's state 11 effect actor.
extern "C" int fn_8029509C(int msg, void* data) {
    CarrierMsg* m = (CarrierMsg*)data;
    Owner* o = m->owner;

    switch (msg) {
    case 0x41E:
        switch (m->arg) {
        case 0x3D3B158:
            m->result = 0xB;
            return 1;
        }
        return 0;
    case 0: {
        int link;
        Mtx34* bones;

        if (!CarrierInState11(o)) {
            return 0;
        }
        link = fn_800AFD20(o);
        bones = fn_8003A1F0(link, o->nodeF0, ModelAnimate(o->model, 0, 0));
        fn_8003F15C(link, bones, o->anim, m->mtx, 0, 1.0f);
        o->unk13C = 0.0f;
        if (fn_80162940(&o->beh, 0x100000)) {
            int bone;
            Vec3 v;
            Mtx34 mtx;

            if (o->nodeE4 != -1) {
                ModelNodeSetup(o->model, o->nodeE4, 1, 1);
            }
            bone = ModelFindBone(o->model, o->unkE0);
            v.x = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            v.y = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            v.z = 1.5f - (float)(Rand() % 2048) / 4096.0f;
            Mtx34SetTranslation(&mtx, &v);
            if (bone != -1) {
                fn_8009FC6C(&bones[bone], &bones[bone], &mtx);
            }
        } else if (o->nodeE4 != -1) {
            ModelNodeSetup(o->model, o->nodeE4, 0, 1);
        }
        return 1;
    }
    case 0x407:
        return fn_80299588(o);
    }
    return 0;
}
// Update: draws the carrier, fading the two effect layers by the behaviour timer while the player hosts someone.
extern "C" int fn_80295398(CarrierMsg* m) {
    Owner* o = m->owner;
    int link;
    CarrierBehState* bs = (CarrierBehState*)o->state;
    int anim;
    Mtx34* bones;

    o->unk13C = 0.0f;
    link = fn_800AFD20(o);
    anim = ModelAnimate(o->model, 0, 0);
    bones = fn_8003A1F0(link, o->nodeF0, anim);
    if (PlayerInHost(GetPlayer())) {
        float t = (bs->flags & 1) ? bs->unk28 / 500.0f : 1.0f - bs->unk28 / 500.0f;
        float f = (t < 0.0f) ? 0.0f : ((t > 1.0f) ? 1.0f : t);

        if (0.0f == f && lbl_804D3810 == 0) {
            return 1;
        }
        if (f < 0.5f) {
            sCarrierDrawC[11] = sCarrierDrawC[7] = (int)(255.0f * (2.0f * f - 1.0f));
            fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawC, 1.0f);
            if (lbl_804D570C == 1) {
                fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawA, 1.0f);
                fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawB, 1.0f);
            } else if (lbl_804D570C == 2) {
                int other = ((int*)o->unkE8)[6];
                if (other != -1) {
                    fn_8003F15C(other, fn_8003A1F0(other, o->nodeF0, anim), o->anim, 0, sCarrierDrawD, 1.0f);
                }
            }
        } else {
            sCarrierDrawC[7] = (int)(255.0f * (1.0f - 2.0f * f));
            fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawC, 1.0f);
            fn_8003F15C(link, bones, o->anim, m->mtx, 0, 1.0f);
        }
    } else if (bs->flags & 1) {
        fn_8003F15C(link, bones, o->anim, m->mtx, 0, 1.0f);
    } else {
        fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawA, 1.0f);
        fn_8003F15C(link, bones, o->anim, m->mtx, sCarrierDrawB, 1.0f);
    }
    return 1;
}
// Per-frame tick: ages the emitters and the blur, then runs the state table.
extern "C" int fn_80295634(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    CarrierEmitter* e;
    int next;

    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    if (HasCondition(o->conditions, 0x1C) || fn_8008EA9C(o->unkD4, 0) == 0 || fn_8008EA9C(o->unkD4, 0) == 2) {
        if (!HasCondition(o->conditions, 0xD) && !HasCondition(o->conditions, 9) && !HasCondition(o->conditions, 0xA) &&
            !HasCondition(o->conditions, 0xB)) {
            lbl_803C2CE0[d->state].enter(o);
        }
        if (HasCondition(o->conditions, 0x1C) && fn_8008E964(o->unkD4)) {
            ActorPlayAnim(o->id, 0xB2CB0AA4, o->id);
        }
        if (HasCondition(o->conditions, 0x1C) && HasCondition(o->conditions, 0xD) && fn_8008E964(o->unkD4)) {
            ActorPlayAnim(o->id, 0xB2CB0AA4, o->id);
            ConditionSetBit(o->conditions, 0x1C, 0);
            ConditionSetBit(o->conditions, 0x1D, 1);
        }
    }
    for (e = d->emitters->Begin(); e != d->emitters->End(); e++) {
        e->time = e->time - o->dt;
    }
    while (d->emitters->Count() != 0 && (*d->emitters)[0].time < 0) {
        EmitterDestroy((*d->emitters)[0].handle);
        d->emitters->Erase((char*)d->emitters->Begin(), sizeof(CarrierEmitter));
    }
    for (e = d->list->Begin(); e != d->list->End(); e++) {
        e->time = e->time - o->dt;
    }
    while (d->list->Count() != 0 && (*d->list)[0].time < 0) {
        EmitterDestroy((*d->list)[0].handle);
        d->list->Erase((char*)d->list->Begin(), sizeof(CarrierEmitter));
    }
    HazardMove(d->hazard, &o->pos);
    if (d->blur != -1) {
        d->unk44 -= 0.001f * o->dt * lbl_804D3844;
        if (d->unk44 < 0.0f) {
            FontRelease(d->blur);
            d->blur = -1;
        } else {
            float r = (float)rand() / 32767.0f;
            float x = d->unk44 * r + 0.5f * d->unk44;
            x = (x > 1.0f) ? x : 1.0f;
            r = (float)rand() / 32767.0f;
            float y = d->unk44 * r + 0.5f * d->unk44;
            y = (y > 1.0f) ? y : 1.0f;
            fn_8007EE6C(d->blur, (int)x, (int)y, 0, 0, 0);
        }
    }
    if (d->unk38 > 0.0f) {
        d->unk38 -= o->dt / o->unk91C;
    }
    if (o->unk220 == 4) {
        fn_80297CDC(o);
        next = d->state;
    } else {
        CarrierBehState* bs = (CarrierBehState*)o->state;
        next = lbl_803C2CE0[d->state].update(o);
        if (bs->unk18 == 1) {
            bs->unk18 = 3;
            next = 4;
        }
    }
    if (next != d->state && lbl_803C2CE0[d->state].leave(o, next)) {
        lbl_803C2CE0[next].enter(o);
    }
    return 1;
}
// TODO (not drafted yet, 0x198 bytes at 0x80295B1C)
// fn_80295B1C
// TODO (not drafted yet, 0x4B4 bytes at 0x80295CB4)
// fn_80295CB4
// TODO (not drafted yet, 0x194 bytes at 0x80296168)
// fn_80296168
// TODO (not drafted yet, 0x14C bytes at 0x802962FC)
// fn_802962FC
// TODO (not drafted yet, 0x328 bytes at 0x80296448)
// fn_80296448
//@@80296770
extern "C" int fn_80296770(void* p, int next) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->next = next;
    if (d->state == 0xA) {
        HazardSetActive(d->hazard, 0);
    } else if (d->state == 0xB) {
        ConditionSetBit(((Owner*)p)->conditions, 5, 0);
    }
    return 1;
}
//@@end
//@@802967DC
extern "C" int fn_802967DC(void* p, int next) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    ConditionSetBit(o->conditions, 0, 0);
    o->moveDir.x = 0.0f;
    o->moveDir.y = 0.0f;
    o->moveDir.z = 0.0f;
    if (d->state == 1 && next != 1) {
        d->next = next;
    }
    ConditionSetBit(o->conditions, 4, 0);
    return 1;
}
//@@end
//@@80296874
extern "C" int fn_80296874(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    ConditionSetBit(o->conditions, 0, 0);
    o->moveDir.x = 0.0f;
    o->moveDir.y = 0.0f;
    o->moveDir.z = 0.0f;
    ConditionSetBit(o->conditions, 4, 0);
    d->unk2C = 3000.0f;
    return 0;
}
//@@end
//@@802968F0
extern "C" int fn_802968F0(void* p);
int fn_802968F0(void* p) {
    if (p == 0) {
        return 0;
    }
    ((CarrierData*)((Owner*)p)->unk134)->unk2C = 0.0f;
    return 1;
}
//@@end
//@@80296914
extern "C" int fn_80296914(void* p);
int fn_80296914(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    fn_80297CDC(p);
    return d->state;
}
//@@end
//@@80296954
extern "C" int fn_80296954(void* p);
int fn_80296954(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    if (d->list->Count() == 0) {
        fn_80294564(d, p);
    }
    return d->state;
}
//@@end
//@@802969A8
extern "C" int fn_802969A8(void* p);
int fn_802969A8(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    if (HasCondition(((Owner*)p)->conditions, 9)) {
        return 2;
    }
    fn_80297CDC(p);
    return d->state;
}
//@@end
//@@80296A10
extern "C" int fn_80296A10(void* p);
int fn_80296A10(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    if (HasCondition(((Owner*)p)->conditions, 9)) {
        return 2;
    }
    fn_80297CDC(p);
    return d->state;
}
//@@end
//@@80296A78
extern "C" int fn_80162610(Owner* o, Beh* b, u32 key);
extern "C" int fn_80296A78(void* p) {
    CarrierData* d;
    Owner* carried;
    CarrierBehState* bs;
    int dir;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    carried = d->owner;
    dir = ZoneClassifyDirection(o, &o->moveDir);
    bs = (CarrierBehState*)o->state;
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (bs->unk30 != 2) {
        return dir + 0xD;
    }
    if (o->unk288 == 0) {
        return 0x11;
    }
    if (d->unk24 != dir) {
        return dir + 0x12;
    }
    if (fn_8016325C(&carried->beh) == 0) {
        return dir + 0xD;
    }
    if ((fn_8016325C(&carried->beh) == 6 || fn_8016325C(&carried->beh) == 7) &&
        fn_80162610(carried, &carried->beh, 0x968CBE3D) != 0) {
        return dir + 0xD;
    }
    fn_80297CDC(o);
    return d->state;
}
//@@end
//@@80296BB4
extern "C" int fn_80296BB4(void* p) {
    CarrierData* d;
    Owner* carried;
    CarrierBehState* bs;
    int dir;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    carried = d->owner;
    dir = ZoneClassifyDirection(o, &o->moveDir);
    bs = (CarrierBehState*)o->state;
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (bs->unk30 != 2) {
        return 0xC;
    }
    if (o->unk288 != 0) {
        return dir + 0x12;
    }
    if (fn_8016325C(&carried->beh) == 0) {
        return 0xC;
    }
    if (fn_8016325C(&carried->beh) == 6 || fn_8016325C(&carried->beh) == 7) {
        return 0xC;
    }
    fn_80297CDC(o);
    return d->state;
}
//@@end
//@@80296CC0
extern "C" int fn_80296CC0(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    ZoneClassifyDirection(p, &((Owner*)p)->moveDir);
    if (HasCondition(((Owner*)p)->conditions, 9)) {
        return 2;
    }
    if (((Owner*)p)->unk26C == 0) {
        return 0xB;
    }
    fn_80297CDC(p);
    return d->state;
}
//@@end
//@@80296D44
extern "C" int fn_80296D44(void* p) {
    CarrierData* d;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    ZoneClassifyDirection(o, &o->moveDir);
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (fn_8016325C(&o->beh) == 0) {
        return 0xC;
    }
    fn_80297CDC(o);
    return d->state;
}
//@@end
//@@80296DFC
extern "C" int fn_80296DFC(void* p) {
    CarrierData* d;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    ZoneClassifyDirection(o, &o->moveDir);
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (fn_8016325C(&o->beh) == 0) {
        return 7;
    }
    fn_80297CDC(o);
    return d->state;
}
//@@end
//@@80296EB4
extern "C" int fn_80296EB4(void* p);
int fn_80296EB4(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    fn_80297CDC(p);
    return d->state;
}
//@@end
// TODO (not drafted yet, 0x174 bytes at 0x80296EF4)
// fn_80296EF4
// TODO (not drafted yet, 0x1A0 bytes at 0x80297068)
// fn_80297068
//@@80297208
void RangeResetFields(void* p);
extern "C" void fn_8016EEF4(int sound);
int ActorPlayAnim(int actor, u32 anim, int arg);
extern "C" int fn_80297208(void* p) {
    CarrierData* d;
    CarrierBehState* bs;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    bs = (CarrierBehState*)o->state;
    if (d->list->Count() == 0) {
        fn_80294564(d, o);
    }
    fn_80294564(d, o);
    o->unk10C = (void*)RangeResetFields;
    d->state = 3;
    d->next = 3;
    d->unk2C = 3000.0f;
    if (!(bs->flags & 1)) {
        bs->flags |= 1;
        bs->unk28 = 0.0f;
    }
    if (d->sound != -1) {
        fn_8016EEF4(d->sound);
        d->sound = -1;
    }
    if (HasCondition(o->conditions, 0xA) == 0) {
        ConditionSetBit(o->conditions, 0xA, 1);
        ActorPlayAnim(o->id, 0xDC04E3D5, o->id);
    }
    return 1;
}
//@@end
//@@8029730C
extern void* lbl_804D3824;
extern "C" int fn_8029730C(void* p) {
    CarrierData* d;
    CarrierBehState* bs;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    bs = (CarrierBehState*)o->state;
    if (d->list->Count() == 0) {
        fn_80294564(d, o);
    }
    d->state = 2;
    d->next = 3;
    if (!(bs->flags & 1)) {
        bs->flags |= 1;
        bs->unk28 = 0.0f;
    }
    fn_80298718(o, 0, 0x10, 1.0f);
    fn_8016F120(lbl_804D3824, &o->place.pos);
    ConditionSetBit(o->conditions, 0, 1);
    HazardSetActive(d->hazard, 0);
    return 1;
}
//@@end
//@@802973E0
extern "C" int fn_802973E0(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    if (d->state != 1) {
        d->next = d->state;
    }
    d->state = 1;
    d->unk38 = 2000.0f;
    fn_80298718(o, 0, 0, 1.0f);
    fn_8016F120(lbl_804D3828, &o->place.pos);
    ConditionSetBit(o->conditions, 4, 0);
    ConditionSetBit(o->conditions, 0, 1);
    return 1;
}
//@@end
//@@8029747C
extern "C" int fn_8029747C(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    d->state = 0xB;
    d->next = 0xC;
    d->unk24 = 0;
    fn_80298718(o, 0, 0, 1.0f);
    ConditionSetBit(o->conditions, 0x2F, 0);
    ConditionSetBit(o->conditions, 5, 1);
    HazardSetActive(d->hazard, 1);
    return 1;
}
//@@end
//@@80297514
extern "C" int fn_80297514(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    d->state = 0xA;
    d->next = 0xA;
    d->unk24 = 0;
    fn_80298718(o, 0, 0, 1.0f);
    ConditionSetBit(o->conditions, 0x2E, 0);
    ConditionSetBit(o->conditions, 0x2F, 1);
    HazardSetActive(d->hazard, 1);
    return 1;
}
//@@end
//@@802975A8
extern "C" int fn_802975A8(void* p);
int fn_802975A8(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 9;
    d->next = 10;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    fn_8016F120(lbl_804D382C, &((Owner*)p)->place.pos);
    return 1;
}
//@@end
//@@80297618
extern "C" int fn_80297618(void* p);
int fn_80297618(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 8;
    d->next = 12;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297674
extern "C" int fn_80297674(void* p);
int fn_80297674(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 7;
    d->next = 12;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@802976D0
extern "C" int fn_802976D0(void* p);
int fn_802976D0(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 6;
    d->next = 6;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297728
extern "C" int fn_80297728(void* p);
int fn_80297728(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 5;
    d->next = 6;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    d->unk48 = Rand() % 2 + 4;
    return 1;
}
//@@end
//@@802977A8
extern "C" int fn_802977A8(void* p);
int fn_802977A8(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 20;
    d->next = 20;
    d->unk24 = 2;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297800
extern "C" int fn_80297800(void* p);
int fn_80297800(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 19;
    d->next = 19;
    d->unk24 = 1;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297858
extern "C" int fn_80297858(void* p);
int fn_80297858(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 21;
    d->next = 21;
    d->unk24 = 3;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@802978B0
extern "C" int fn_802978B0(void* p);
int fn_802978B0(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 18;
    d->next = 18;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297908
extern "C" int fn_80297908(void* p);
int fn_80297908(void* p) {
    CarrierData* d;
    Beh* b;
    int r;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    b = &d->owner->beh;
    d->state = 0x11;
    d->next = 0x11;
    r = fn_8016325C(b);
    if (r == 4 || r == 5) {
        fn_80298718(p, 0, 0, 1.0f);
    }
    return 1;
}
//@@end
//@@80297980
extern "C" int fn_80297980(void* p);
int fn_80297980(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 16;
    d->next = 16;
    d->unk20 = 1;
    d->unk24 = 3;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@802979E0
extern "C" int fn_802979E0(void* p);
int fn_802979E0(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 15;
    d->next = 15;
    d->unk20 = 1;
    d->unk24 = 2;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297A40
extern "C" int fn_80297A40(void* p);
int fn_80297A40(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 14;
    d->next = 14;
    d->unk20 = 1;
    d->unk24 = 1;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297A9C
extern "C" int fn_80297A9C(void* p);
int fn_80297A9C(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 13;
    d->next = 13;
    d->unk20 = 1;
    d->unk24 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297AFC
extern "C" int fn_80297AFC(void* p);
int fn_80297AFC(void* p) {
    CarrierData* d;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 12;
    d->next = 12;
    d->unk20 = 0;
    fn_80298718(p, 0, 0, 1.0f);
    return 1;
}
//@@end
//@@80297B54
extern "C" int fn_80297B54(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    if (o == 0) {
        return 0;
    }
    d = (CarrierData*)o->unk134;
    d->state = 4;
    d->next = 0xC;
    d->unk20 = 0;
    if (o->trail == 0 || fn_80212730(o->id) != -1) {
        fn_80298718(o, 0, 0x10, 1.0f);
    } else {
        ExtraTrailAttach((ExtraHolder*)o->trail);
        ConditionSetBit(o->conditions, 9, 1);
    }
    return 1;
}
//@@end
//@@80297BF4
extern void* lbl_804D381C;
extern "C" int rand(void);
int AnimBankGetSetCount(int bank, int set, int anim);
// State 0: plays a random animation of the state's set; with none, falls through to state 12.
extern "C" int fn_80297BF4(void* p) {
    CarrierData* d;
    CarrierInfo* info;
    int n;
    if (p == 0) {
        return 0;
    }
    d = (CarrierData*)((Owner*)p)->unk134;
    d->state = 0;
    d->next = 12;
    info = (CarrierInfo*)((Owner*)p)->info;
    n = AnimBankGetSetCount(info->bank, info->set, lbl_803C2CE0[d->state].anim);
    fn_8016F120(lbl_804D381C, &((Owner*)p)->place.pos);
    if (n > 0) {
        fn_80298718(p, rand() % n, 0, 1.0f);
    } else {
        fn_80297AFC(p);
    }
    return 1;
}
//@@end
// TODO (not drafted yet, 0x874 bytes at 0x80297CDC)
// fn_80297CDC
// TODO (not drafted yet, 0x1C8 bytes at 0x80298550)
// fn_80298550
// TODO (not drafted yet, 0x348 bytes at 0x80298718)
// fn_80298718
// TODO (not drafted yet, 0xB28 bytes at 0x80298A60)
// fn_80298A60
// TODO (not drafted yet, 0x228 bytes at 0x80299588)
// fn_80299588
// ---------------------------------------------------------------------------------------------------
// The carrier's sub-behaviour: an eight-entry enter/exit/update table (0x803C3050) driven by the generic
// behaviour runner, laid out like the imp's attack behaviour in u_80252F2C.cpp.

struct CarrierBehData {
    int state;   // 0x00
    int next;    // 0x04
    int unk8;    // 0x08
    u32 flags;   // 0x0C
    u8 pad10[0xC];
};

typedef void (*BehStateFunc)(void* owner, void* beh);

struct BehState {
    BehStateFunc enter;
    BehStateFunc exit;
    BehStateFunc update;
};

void BehUpdate(Owner* o, Beh* b);                         // 0x801632A8
void BehDone(Beh* b);                                     // 0x80162EBC
void BehReset(Beh* b);                                    // 0x801633D4
void Fn8016295C(Owner* o, Beh* b);                        // 0x8016295C

void CarrierBehState0Enter(void* owner, void* beh);
void CarrierBehState0Exit(void* owner, void* beh);
void CarrierBehState0Update(void* owner, void* beh);
void CarrierBehState4Enter(void* owner, void* beh);
void CarrierBehState4Exit(void* owner, void* beh);
void CarrierBehState4Update(void* owner, void* beh);
void CarrierBehState5Enter(void* owner, void* beh);
void CarrierBehState5Exit(void* owner, void* beh);
void CarrierBehState5Update(void* owner, void* beh);

BehState gCarrierBehStates[8] = {
    { CarrierBehState0Enter, CarrierBehState0Exit, CarrierBehState0Update },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { CarrierBehState4Enter, CarrierBehState4Exit, CarrierBehState4Update },
    { CarrierBehState5Enter, CarrierBehState5Exit, CarrierBehState5Update },
    { 0, 0, 0 },
    { 0, 0, 0 },
};

//@@802997B0
extern "C" void fn_802997B0(Owner* o, void* fx);
void fn_802997B0(Owner* o, void* fx) {
    fn_8016F120(fx, &o->place.pos);
}
//@@end
//@@802997DC
void CarrierBehState5Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
//@@end
//@@80299828
void CarrierBehState4Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
//@@end
//@@80299874
void CarrierBehState0Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
//@@end
//@@802998C0
void CarrierBehState5Exit(void* owner, void* beh) {}
//@@end
//@@802998C4
void CarrierBehState4Exit(void* owner, void* beh) {}
//@@end
//@@802998C8
void CarrierBehState0Exit(void* owner, void* beh) {}
//@@end
//@@802998CC
void CarrierBehState5Enter(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;
        CarrierBehData* d = ((CarrierBehData*)b->data);

        d->flags = 0;
        d->next = 0;
        d->unk8 = 0;
        BehDone(b);
    }
}
//@@end
//@@8029990C
void CarrierBehState4Enter(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;
        CarrierBehData* d = ((CarrierBehData*)b->data);

        d->flags = 0;
        d->next = 0;
        d->unk8 = 0;
        BehDone(b);
    }
}
//@@end
//@@8029994C
void CarrierBehState0Enter(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;
        CarrierBehData* d = ((CarrierBehData*)b->data);

        d->flags = 0;
        d->next = 0;
        d->unk8 = 0;
        BehDone(b);
    }
}
//@@end
//@@8029998C
extern "C" int fn_8029998C(void* owner, void* beh);
int fn_8029998C(void* owner, void* beh) {
    return 0;
}
//@@end
// TODO (not drafted yet, 0x3BC bytes at 0x80299994)
// fn_80299994
//@@80299D50
extern "C" int fn_80299D50(void* owner, void* beh);
int fn_80299D50(void* owner, void* beh) {
    Beh* b = (Beh*)beh;
    CarrierBehData* d;
    Owner* o = (Owner*)owner;

    if (!b) {
        return 0;
    }
    d = ((CarrierBehData*)b->data);
    if (HasCondition(o->conditions, 9) || HasCondition(o->conditions, 10) || HasCondition(o->conditions, 11)) {
        d->flags = 0;
        BehReset(b);
        BehDone(b);
    } else {
        if (gCarrierBehStates[d->state].update) {
            gCarrierBehStates[d->state].update(o, b);
        }
    }
    return 1;
}
//@@end
//@@80299E28
extern "C" int fn_80299E28(void* owner, void* beh);
int fn_80299E28(void* owner, void* beh) {
    if (!beh) {
        return 0;
    }
    VFree(((CarrierBehData*)((Beh*)beh)->data));
    return 1;
}
//@@end
//@@80299E60
extern "C" int fn_80299E60(void* owner, void* beh);
int fn_80299E60(void* owner, void* beh) {
    Beh* b = (Beh*)beh;
    CarrierBehData* d;

    if (!b) {
        return 0;
    }
    d = (CarrierBehData*)VAlloc(sizeof(CarrierBehData));
    if (d == 0) {
        b->data = 0;
        return 0;
    }
    b->data = d;
    b->state = 0;
    d->state = 0;
    d->next = 0;
    d->unk8 = 0;
    d->flags = 0;
    if (gCarrierBehStates[d->state].enter) {
        gCarrierBehStates[d->state].enter(owner, b);
    }
    return 1;
}
//@@end
