// u_8012BC04.cpp (0x8012BC04-0x8012C5A0): the first "Proximity Mine" type.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345B60 (ghost action header +
// "Proximity Mine"); descriptor lbl_8039FED0 whose callbacks are exactly 0x8012BC04-0x8012C424 in reverse
// descriptor order (AiNoOp first, fn_8012C424 last); .sdata2 0x804D78E8-0x804D7900, .sdata 0x804D2E48-0x804D2E58,
// .sbss 0x804D4CE8-0x804D4CF0.

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"
#include "game/effect.h"
#include "game/actor.h"

void VFree(void* p);
void* VAlloc(int size);
void Fn800F840C(int emitter, int a, int b);
int Fn80175D60(unsigned long arg);
int PlayerGetPossessor(int arg);
int AssetFind(u32 table, u32 key);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void TextureLoad(short* ids, int count);
void ActorGetMatrix(Mtx34* m, Actor* a);
void MtxGetEuler(Vec3* rot, Mtx34* m);
int OwnerIsFollowing(void* owner);
void MineSetFlagByOwner(int owner, int on);
extern "C" void fn_800F86A0(int h);
extern "C" int fn_800F7D28(int a, int b);
extern "C" void fn_800F825C(int emitter, int id, int count);
extern "C" int fn_800F80DC(int a, int b, int c, int d, int e, float f);
extern "C" int fn_800F8A30(int a);
extern "C" void* fn_800EB21C(int id);
extern "C" void fn_8000F550(short* ids, int count);
extern "C" void* fn_800A3990(void* object);
extern "C" int fn_80116DC4(void* owner);
extern "C" void fn_80163824(int player, u32 id, int a, int b, int c);
extern "C" void fn_80163854(int player, int a, int b);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void fn_8012C7B4(int def, Vec3* pos, Vec3* rot, int owner, float f, int a, int b, int c, void* shot);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

struct AiGunInfo {
    int unk0;
    int unk4;
    int unk8;
    u8 pad0C[0x48 - 0x0C];
    int unk48;       // 0x48: mine def
    u8 pad4C[0xBC - 0x4C];
    int hud;         // 0xBC
};

struct MineShot {
    Mtx34 m;         // 0x00
    float x, y, z;   // 0x30
    u8 pad3C[0x58 - 0x3C];
    int owner;       // 0x58
    u8 pad5C[4];
};

// The mine launcher state (0x94 bytes). The last 0x60 bytes are the shooter's shot block.
struct AiGunData {
    int mode;        // 0x00
    float unk4;      // timer
    float unk8;      // rate
    int unkC;        // 0x0C
    float unk10;
    int unk14;
    int unk18;
    int unk1C;
    AiGunInfo* info; // 0x20
    int unk24;
    int unk28;
    int unk2C;       // owner handle
    u8 pad30[4];
    MineShot shot;   // 0x34
};

struct Msg411 {
    int unk0;
    int asset;
    int unk8;
    int unkC;
    Placement place;  // 0x10
};

struct MineHandle {
    u8 pad[0x38];
    int handle;
};

float sMineF = 1000.0f;  // 0x804D2E48
int sMineA = 2000;       // 0x804D2E4C
int sMineC = 800;        // 0x804D2E50
int sMineB = 800;        // 0x804D2E54

struct AiGunOwner {
    u8 pad00[8];
    int unk8;        // 0x08
    AiGunData* data; // 0x0C
};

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

// The "Proximity Mine" type descriptor (0x8039FED0), defined after its callbacks.
extern EffectType gMineType;
int sMineSlot;             // 0x804D4CE8
signed char sMineInit;     // 0x804D4CEC

void AiNoOp() {
}

void MineUpdate(EffectObj* obj, float dt) {
    AiGunData* d = (AiGunData*)obj->data;
    AiGunInfo* g = d->info;

    d->unk24 = 0;
    if (d->mode == 1) {
        float half = 0.5f;
        d->unk4 -= dt;
        if (d->unk4 < d->unk8 * half) {
            MineSetFlagByOwner(d->shot.owner, 1);
        }
        while (d->unk4 <= 0.0f) {
            Msg400 q;
            Msg411 grab;
            Mtx34 mtx;
            Vec3 pos;
            Vec3 rot;

            q.ownerId = d->unk2C;
            SendMsg(q.ownerId, 0x400, &q);
            grab.unk0 = (int)q.actor;
            grab.asset = AssetFind(0xF1754BF2, 0x7B91FFD5);
            SendMsg(q.ownerId, 0x411, &grab);
            ActorGetMatrix(&mtx, (Actor*)&grab.place);
            pos.x = grab.place.pos.x;
            pos.y = grab.place.pos.y;
            pos.z = grab.place.pos.z;
            MtxGetEuler(&rot, &mtx);
            fn_8012C7B4(g->unk48, &pos, &rot, q.ownerId, sMineF, sMineA, sMineB, sMineC, &d->shot);
            d->unk4 += d->unk8;
            fn_800F825C(d->unkC, g->unk4, 1);
        }
    }
}

int AiActionResult(AiGunOwner* owner, int action) {
    AiGunData* d = owner->data;
    AiGunInfo* g = d->info;
    int r;
    switch (action) {
    case 0xF829DB93:
    case 0x42E50A3D:
        return 0x4A3E183;
    case 0x96224FCC:
    case 0x20EE36:
        r = fn_800F7D28(d->unkC, g->unk4);
        if (r != 0) {
            return 0x4A3E183;
        }
        r = fn_800F7D28(owner->unk8, g->unk4);
        if (r != 0) {
            return 0xC0BECF7E;
        }
        return 0x11D2C025;
    case 0x0D19E338:
        if (d->mode == 1) {
            return 0x4A3E183;
        }
        return 0x3DA260F7;
    case 0x968CBE3D:
    case 0xE6B71BCC:
        r = fn_800F7D28(d->unkC, g->unk4);
        if (g->unk8 == r) {
            return 0x4848CA1E;
        }
        r = fn_800F7D28(owner->unk8, g->unk4);
        if (r != 0) {
            return 0x4A3E183;
        }
        return 0x11D2C025;
    }
    return 0x3DA260F7;
}

int MineMsg(EffectObj* obj, int msg, int arg, void* data, float dt) {
    AiGunData* d = (AiGunData*)obj->data;
    AiGunInfo* g = d->info;
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x0020EE36: {
        MineShot* shot = (MineShot*)data;
        Vec3 pos;
        Vec3 rot;

        d->unk24 = 1;
        pos.x = shot->x;
        pos.y = shot->y;
        pos.z = shot->z;
        MtxGetEuler(&rot, &shot->m);
        fn_8012C7B4(g->unk48, &pos, &rot, arg, sMineF, sMineA, sMineB, sMineC, shot);
        d->unk4 = d->unk8;
        d->unk28 = shot->owner;
        fn_800F825C(d->unkC, g->unk4, 1);
        return 1;
    }
    case 0xF829DB93:
        d->unk24 = 1;
        MineSetFlagByOwner(((MineShot*)data)->owner, 1);
        return 1;
    case 0x96224FCC:
        if (d->mode != 1) {
            d->mode = 1;
            d->unk4 = d->unk8;
        }
        memcpy(&d->shot, data, 0x60);
        d->unk2C = arg;
        d->unk4 = d->unk8;
        if ((int)((u32)arg >> 24) == 0x13) {
            void* owner = fn_800A3990((void*)arg);
            if (OwnerIsFollowing(owner)) {
                d->shot.owner = ((MineHandle*)fn_80116DC4(owner))->handle;
            }
        }
        return 1;
    case 0x315A1A7F:
        memcpy(&d->shot, data, 0x60);
        d->unk2C = arg;
        if ((int)((u32)arg >> 24) == 0x13) {
            void* owner = fn_800A3990((void*)arg);
            if (OwnerIsFollowing(owner)) {
                d->shot.owner = ((MineHandle*)fn_80116DC4(owner))->handle;
            }
        }
        return 1;
    case 0x0D19E338:
        d->mode = 0;
        return 1;
    case 0x968CBE3D:
    case 0xE6B71BCC: {
        int n;
        int m;
        int r;

        d->unk24 = 1;
        n = fn_800F7D28(d->unkC, g->unk4);
        if (n == g->unk8) {
            return 0;
        }
        m = fn_800F7D28(obj->emitter, g->unk4);
        if (m == 0) {
            return 0;
        }
        n = (m < g->unk8 - n) ? m : g->unk8 - n;
        {
            QueryMsg q;
            q.hash = 0x5A32795A;
            *(int*)&q.result = 0;
            q.unk8 = 0;
            SendMsg(arg, 0x41E, &q);
            r = *(int*)&q.result;
        }
        if (r == 0) {
            fn_800F825C(obj->emitter, g->unk4, n);
        }
        Fn800F840C(d->unkC, g->unk4, n);
        return 1;
    }
    case 0x8FDD7599:
        return 1;
    case 0x0B59E861:
        fn_800F7D28(d->unkC, g->unk4);
        if (busy != 0) {
            return 1;
        } else {
            int player = PlayerGetPossessor(arg);
            int a = fn_800F7D28(obj->emitter, g->unk4);
            int b = fn_800F7D28(d->unkC, g->unk4);

            fn_80163824(player, 0x878DC2AD, a, b, g->unk8);
            player = PlayerGetPossessor(arg);
            fn_80163854(player, player + 0x1508, g->hud);
        }
        return 1;
    case 0xE452286F: {
        short model;
        short tex;

        model = g->unk48;
        tex = AssetFind(0xF2E2BEB8, 0xDD15AC2A);
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
            TextureLoad(&tex, 1);
        } else {
            ModelFreeIds(&model, 1);
            fn_8000F550(&tex, 1);
        }
        return 1;
    }
    case 0x141109BD: {
        short model;

        model = g->unk48;
        if ((int)data == 1) {
            ModelLoadIds(&model, 1);
        } else {
            ModelFreeIds(&model, 1);
        }
        return 1;
    }
    }
    return 0;
}

struct MineBlock {
    u8 pad00[0xC];
    int handle;      // 0x0C
};

struct MineOwner {
    u8 pad00[0xC];
    MineBlock* block; // 0x0C
};

void MineBlockFree(MineOwner* o) {
    MineBlock* b = o->block;
    fn_800F86A0(b->handle);
    VFree(b);
}

void* MineCreate(int a, int id) {
    EffectType* type;
    AiGunData* d;

    if (sMineInit == 0) {
        sMineSlot = 0;
        sMineInit = 1;
    }
    type = &gMineType;
    EffectTypeHash(type);
    d = (AiGunData*)VAlloc(sizeof(AiGunData));
    memset(d, 0, sizeof(AiGunData));
    if (d == 0) {
        return 0;
    }
    d->info = (AiGunInfo*)fn_800EB21C(id);
    d->unk10 = 1000.0f;
    d->unk14 = 2000;
    d->unk18 = 2000;
    d->unk1C = 800;
    d->unk28 = -1;
    d->unk24 = 1;
    d->mode = 0;
    d->unk8 = 500.0f;
    d->unk4 = 0.0f;
    d->unkC = fn_800F8A30(fn_800F80DC(a, 1, -1, 800, 2000, 500.0f));
    Fn800F840C(d->unkC, d->info->unk4, d->info->unk8);
    return d;
}

EffectType gMineType = {
    "Proximity Mine", 0, {0, 0, 0}, MineCreate, (void (*)(EffectObj*))MineBlockFree, MineMsg,
    (unsigned long (*)(EffectObj*, int))AiActionResult, MineUpdate, (void (*)(EffectObj*))AiNoOp, 0,
};
