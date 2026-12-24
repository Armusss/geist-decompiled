// u_80150300.cpp: possession host-type dispatch tables (0x80150300-0x80153C10).
// Per-host-type records (id, four callbacks, separator) and the state machine that
// drives them. Names are descriptive guesses; the code is matched against the retail DOL.

#include <math.h>
#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN", "",
};

struct Actor;

// Per-actor state block (VAlloc'd, 0x58 bytes). The first word is the index into
// the host-type table; the three trail handles live at 0x4C.
struct HostState {
    int index;          // 0x00
    int sub;            // 0x04
    int owner;          // 0x08
    int unk0C;          // 0x0C
    int unk10;          // 0x10
    int unk14;          // 0x14
    float f18;          // 0x18
    int unk1C;          // 0x1C
    float f20;          // 0x20
    float f24;          // 0x24
    float f28;          // 0x28
    int unk2C;          // 0x2C
    int unk30;          // 0x30
    int unk34;          // 0x34
    int unk38;          // 0x38
    float f3C;          // 0x3C
    float f40;          // 0x40
    float f44;          // 0x44
    float f48;          // 0x48
    int trail[3];       // 0x4C
};

typedef int (*HostMsgFunc)(int msg, Actor* actor);
typedef int (*HostEnterFunc)(Actor* actor);
typedef int (*HostCheckFunc)(Actor* actor, int next);
typedef int (*HostUpdateFunc)(Actor* actor);

// Root bone of a host's pose block (actor +0xF0): the animation's root motion.
struct Bone {
    char pad0[0x10];     // 0x00
    float x, y, z;       // 0x10
};

// Host description (actor +0xC4).
struct HostParams {
    u32 id;              // 0x00
    char pad04[4];       // 0x04
    float tiltLimit;     // 0x08
    char pad0C[0xB8];    // 0x0C
    float turnRate;      // 0xC4
};

struct Actor {
    char pad00[0x24];    // 0x00
    int i24;             // 0x24 position (fixed point)
    int i28;             // 0x28
    int i2C;             // 0x2C
    int msgFn;           // 0x30
    char pad34[4];       // 0x34
    int i38;             // 0x38
    char pad3C[4];       // 0x3C
    int i40;             // 0x40
    char pad44[0xC];     // 0x44
    char obj50[0x34];    // 0x50
    float f84;           // 0x84
    float f88;           // 0x88
    float f8C;           // 0x8C
    char pad90[0x34];    // 0x90
    int iC4;             // 0xC4
    char padC8[4];       // 0xC8
    int iCC;             // 0xCC
    int iD0;             // 0xD0
    int iD4;             // 0xD4
    char padD8[0x18];    // 0xD8
    char* bones;         // 0xF0
    char padF4[0x18];    // 0xF4
    void (*fn10C)();     // 0x10C
    HostUpdateFunc fn110;// 0x110
    char pad114[4];      // 0x114
    void (*fn118)();     // 0x118
    char pad11C[0x18];   // 0x11C
    HostState* state;    // 0x134
    float dt;            // 0x138
    char pad13C[0xD8];   // 0x13C
    int i214;            // 0x214
    char pad218[8];      // 0x218
    int i220;            // 0x220
    char pad224[0x1C];   // 0x224
    float pos[3];        // 0x240
    Vec3 rot;            // 0x24C
    char pad258[0x14];   // 0x258
    int i26C;            // 0x26C
    int i270;            // 0x270
    char pad274[8];      // 0x274
    float f27C;          // 0x27C
    char pad280[4];      // 0x280
    float f284;          // 0x284
    int i288;            // 0x288
    char pad28C[0x364];  // 0x28C
    void* p5F0;          // 0x5F0
    char pad5F4[0x2A0];  // 0x5F4
    char obj894[0x70];   // 0x894
    float f904;          // 0x904
};

// Trail description passed to TrailCreate.
struct TrailDesc {
    int unk0;            // 0x00
    int owner;           // 0x04
    int unk8;            // 0x08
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
    char pad37[9];       // 0x37
};

// One entry of the host-type table at 0x803A5488 (0x18 bytes).
struct HostType {
    u32 id;                 // 0x00
    HostEnterFunc enter;    // 0x04
    HostCheckFunc check;    // 0x08
    HostUpdateFunc update;  // 0x0C
    HostMsgFunc msg;        // 0x10
    const char* sep;        // 0x14
};

extern HostType lbl_803A5488[];

struct MsgHdr {
    Actor* actor;   // 0x00
    int cmd;        // 0x04
    int unk08;      // 0x08
};

// Message 0x41E: hash query whose reply is a text string.
struct MsgTextQuery {
    int unk00;      // 0x00
    int hash;       // 0x04
    int unk08;      // 0x08
    String text;    // 0x0C
};

struct MsgC14 {
    int unk00;      // 0x00
    int unk04;      // 0x04
    int unk08;      // 0x08
    int hash;       // 0x0C
};

// Query message used by the host-type check callback (msg 0x400).
struct HostQuery {
    Actor* actor;   // 0x00
    int value;      // 0x04
    int pad08[4];   // 0x08
    int flags;      // 0x18
};

typedef void (*HostQueryFunc)(int msg, HostQuery* query);

// A pair of actors registered in the global host list.
struct HostEntry {
    Actor* lead;    // 0x00
    Actor* trail;   // 0x04
};

// Message 0x420: list query; hash 0x381B348D asks for up to `max` actor ids, copied to `list`.
struct ListMsg {
    int unk00;      // 0x00
    u32 hash;       // 0x04
    int max;        // 0x08
    int count;      // 0x0C
    int* list;      // 0x10
};

// Mangled C++ callees.
int ModelAnimate(int model, char* bones, int a);        // 0x8003AA9C
void AnimApply(int anim, char* bones, int a, int count);// 0x8008F630
void SplineQuatRotateRange(float t, float* bones, int from, int to, u32 id); // 0x801011B4
void ModelSetMatrix(int model, Mtx34* m, char* bones);  // 0x8003A66C
void ActorGetMatrix(Mtx34* m, const Actor* a);                // 0x8009ED70
void BoneGetMatrix(Mtx34* m, void* bone);               // 0x800A0EF0
void MtxGetEuler(Vec3* rot, const Mtx34* m);                  // 0x8009FB94
void MtxSetEuler(Mtx34* m, const Vec3* rot);                  // 0x8009FAC0
void PlacementToMatrix(Mtx34* m, const PlaceF* p);            // 0x8009EF04
void EulerNormalize(Vec3* in, Vec3* out);               // 0x8016D55C
void Vec3Set(Vec3* v, float x, float y, float z);       // 0x8016D67C
struct Box;
int ModelBoneHitSphere(Vec3* from, Vec3* to, Box* box, Mtx34* mtx, Vec3* pos, Vec3* normal); // 0x8001877C
int HasCondition(void* conditions, int which);          // 0x800A7AC4
void* VAlloc(int size);                                 // 0x8009DA68
void VFree(void* p);                                    // 0x8009DA3C
int AssetFind(u32 table, u32 name);                     // 0x8007EB34
int ModelFindBone(int model, int id);                   // 0x80018AD4
int ModelBoneName(int model, int bone);                         // 0x80018B44
int OwnerId(Actor* a);                                  // 0x800A3A40
int TrailCreate(TrailDesc* desc);                       // 0x801DE960
void TrailDestroy(int trail);                           // 0x801DE904
void ActorPlayAnim(int actor, u32 anim, int a);         // 0x800C5654
void TalkPlay(int actor, int id);                       // 0x800DDA24

extern "C" {
String operator+(const String& a, const String& b);   // 0x800225C8
void fn_8028C188(Buffer* b, char* data, int len);       // 0x8028C188
int fn_80116E08(Actor* actor);                          // 0x80116E08
Actor* fn_80116DC4(Actor* actor);                         // 0x80116DC4
void fn_800CB8BC(Actor* actor, int a, int b, int c);    // 0x800CB8BC
int fn_8008EA9C(int a, int b);                          // 0x8008EA9C
void fn_80152990(Actor* actor);                         // 0x80152990
void* memset(void* dst, int c, unsigned long n);
void fn_800913EC(int anim, float dt, Vec3* out);        // 0x800913EC
void fn_800A0168(Mtx34* out, Mtx34* in);                // 0x800A0168
void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);        // 0x800A0030
void fn_8016D864(void* out, int handle);                // 0x8016D864
int fn_8001F718(Actor* a, IVec3* ray, int mask, void* skip,
                int (*filter)(int*, int*), int* out);   // 0x8001F718
void fn_801537E8(Actor* actor, int arg);                // 0x801537E8
void fn_80162610(Actor* actor, void* obj, u32 hash);    // 0x80162610
int fn_8016325C(void* obj);                             // 0x8016325C
int fn_80212730(int id);                                // 0x80212730
void fn_8008DE4C(int a, int b, int c, int d);           // 0x8008DE4C
int fn_80018814(int model, int bone, void* table, int n);// 0x80018814
void SendMsg(int to, int msg, void* data);              // 0x800265D4
int fn_800A1BC8(int a, int b, u32 hash, int c, int d);  // 0x800A1BC8
void fn_80090974(int id, int a, int b, float t, int c,
                 HostMsgFunc cb, Actor* actor);         // 0x80090974
void fn_80120AC0(float t, u32 hash, int n, int id);    // 0x80120AC0
void fn_800FC764(int actor, int flag);                  // 0x800FC764
int fn_802A1D04(void);                                  // 0x802A1D04
void fn_800CDD10(void);                                 // 0x800CDD10
void fn_8008F230(int actor, int id, int on, float value);// 0x8008F230
int fn_80153A64(int* arg, int* out);                    // 0x80153A64
int fn_80153B28(int id);                                // 0x80153B28
int fn_80153B9C(int id);                                // 0x80153B9C
int rand(void);                                         // 0x802F2CFC
extern int lbl_8046DDA8[16];
extern float lbl_804D2F10;
extern HostEntry* lbl_803A5968[];
extern int lbl_804D4E20;
}
int ZoneClassifyDirection(void* self, Vec3* dir);
int ConditionSetBit(void* cond, int bit, int set);
int RangeResetFields(void* range);

// Local (this unit) functions.
int PossessHostMsg(int msg, void* data);                   // 0x80150300
int PossessHostUpdate(Actor* a);                           // 0x80150494
void HostTypeTrails(Actor* a);                          // 0x80150614
void HostTypeFree(Actor* a);                            // 0x8015074C
void HostTypeInit(int owner, Actor* a);                 // 0x801507D4

int HostTypeMsgA(int msg, void* a);                     // 0x80150B18
int HostTypeMsgB(int msg, Actor* a);                    // 0x80150C14
int HostTypeCheckA(Actor* a, int next);                 // 0x80150D94
int HostTypeCheckB(Actor* a, int next);                 // 0x80150DB4
int HostTypeCheckC(Actor* a, int next);                 // 0x80150E84
int HostTypeCheckD(Actor* a, int next);                 // 0x80150F30
int HostTypeCheckE(Actor* a, int next);                 // 0x80151004
int HostTypeUpdateC(Actor* a);                          // 0x80151068
int HostTypeUpdateD(Actor* a);                          // 0x801510D0
int HostTypeUpdateE(Actor* a);                          // 0x8015115C
int HostTypeUpdateF(Actor* a);                          // 0x801511B8
int HostTypeUpdateG(Actor* a);                          // 0x8015136C
int HostTypeUpdateH(Actor* a);                          // 0x801514CC
int HostTypeUpdateI(Actor* a);                          // 0x80151674
int HostTypeUpdateJ(Actor* a);                          // 0x80151828
int HostTypeUpdateK(Actor* a);                          // 0x801519EC

int HostTypeEnter2F(Actor* a);                          // 0x80151B38
int HostTypeEnter2E(Actor* a);                          // 0x80151B9C
int HostTypeEnter22(Actor* a);                          // 0x80151C00
int HostTypeEnter21(Actor* a);                          // 0x80151C60
int HostTypeEnter15(Actor* a);                          // 0x80151CC4
int HostTypeEnter14(Actor* a);                          // 0x80151D28
int HostTypeEnter29(Actor* a);                          // 0x80151D88
int HostTypeEnter28(Actor* a);                          // 0x80151DE8
int HostTypeEnter1C(Actor* a);                          // 0x80151E48
int HostTypeEnter1B(Actor* a);                          // 0x80151EA4
int HostTypeEnter0F(Actor* a);                          // 0x80151F04
int HostTypeEnter0E(Actor* a);                          // 0x80151F64
int HostTypeEnter2C(Actor* a);                          // 0x80151FC0
int HostTypeEnter2B(Actor* a);                          // 0x80152020
int HostTypeEnter1F(Actor* a);                          // 0x80152080
int HostTypeEnter1E(Actor* a);                          // 0x801520DC
int HostTypeEnter12(Actor* a);                          // 0x8015213C
int HostTypeEnter11(Actor* a);                          // 0x8015219C
int HostTypeEnter0C(Actor* a);                          // 0x801521F8
int HostTypeEnter0B(void* p);                           // 0x801522AC
int HostTypeEnter0A(Actor* a);                          // 0x801523D8
int HostTypeEnter27(Actor* a);                          // 0x80152488
int HostTypeEnter1A(Actor* a);                          // 0x801524E0
int HostTypeEnter0D(Actor* a);                          // 0x80152538
int HostTypeEnter2A(Actor* a);                          // 0x80152590
int HostTypeEnter1D(Actor* a);                          // 0x801525E8
int HostTypeEnter10(Actor* a);                          // 0x80152640
int HostTypeEnter09(Actor* a);                          // 0x80152698
int HostTypeEnter2D(Actor* a);                          // 0x80152780
int HostTypeEnter20(Actor* a);                          // 0x801527DC
int HostTypeEnter13(Actor* a);                          // 0x80152838
int HostTypeEnter06(Actor* a);                          // 0x80152894
int HostTypeEnter03(Actor* a);                          // 0x801528E8
int HostTypeEnter00(Actor* a);                          // 0x80152938

static inline int PossessHostCheck(void* data) {
    Actor* a = ((MsgHdr*)data)->actor;

    if (a == 0) {
        return 1;
    }
    if (fn_80116E08(a) == 0) {
        return 1;
    }
    return 0;
}

int PossessHostMsg(int msg, void* data) {
    MsgHdr* m = (MsgHdr*)data;
    Actor* a = *(Actor**)data;
    HostState* s = a->state;

    switch (msg) {
    case 0x3300:
        return PossessHostCheck(data);
    case 0xC06:
        if (m->cmd == 0x46341C3A || m->cmd == 0x239807 || m->cmd == 0x4A5C9FC) {
            fn_800CB8BC(a, a->iC4, s->unk2C, a->i26C);
        }
        return 0;
    case 0x41E: {
        Msg41E* q = (Msg41E*)data;

        switch (q->cmd) {
        case 0xAD8576FA: {
            String name(lbl_803A5488[s->index].sep);
            String sep("\n");
            const String& text = name + sep;

            fn_8028C188(&q->result, text.mData, text.mLength);
            return 0;
        }
        }
        return 0;
    }
    }
    return 0;
}

int PossessHostUpdate(Actor* a) {
    int next;
    HostState* s;
    int ok;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    if (s->f20 > 0.0f) {
        s->f20 = s->f20 - a->dt;
    }
    if ((fn_8008EA9C(a->iD4, 0) == 0 || fn_8008EA9C(a->iD4, 0) == 2) &&
        HasCondition(&a->i270, 13) == 0 && HasCondition(&a->i270, 10) == 0) {
        lbl_803A5488[s->index].enter(a);
    }
    if (a->i220 == 4) {
        fn_80152990(a);
        next = s->index;
    } else {
        next = lbl_803A5488[s->index].update(a);
    }
    if (next != s->index) {
        ok = lbl_803A5488[s->index].check(a, next);
        if (ok != 0) {
            lbl_803A5488[next].enter(a);
        }
    }
    HostTypeTrails(a);
    return 1;
}

void HostTypeTrails(Actor* a) {
    HostState* s;
    int i;

    s = a->state;
    if (fn_80116E08(a) != 0) {
        for (i = 0; i != 3; i++) {
            if (s->trail[i] >= 0) {
                TrailDestroy(s->trail[i]);
                s->trail[i] = -1;
            }
        }
    } else if (s->trail[0] < 0 && s->trail[1] < 0 && s->trail[2] < 0) {
        TrailDesc d;

        d.owner = a->i38;
        d.width = 49.0f;
        d.unk14 = -4.0f;
        d.unk20 = 0.01f;
        d.unk24 = -5.0f;
        d.unk28 = 31.0f;
        d.unk2C = 0.3f;
        d.texture = AssetFind(0xF2E2BEB8, 0x98909881);
        d.segments = 500;
        d.color[0] = 0xC3;
        d.color[1] = 0xFC;
        d.color[2] = 0xC8;
        d.unk8 = ModelFindBone(a->iCC, lbl_8046DDA8[0]);
        s->trail[0] = TrailCreate(&d);
        s->trail[1] = -1;
        s->trail[2] = -1;
    }
}

void HostTypeFree(Actor* a) {
    HostState* s;
    int i;

    s = a->state;
    for (i = 0; i != 3; i++) {
        if (s->trail[i] >= 0) {
            TrailDestroy(s->trail[i]);
            s->trail[i] = -1;
        }
    }
    a->fn110 = 0;
    VFree(a->state);
    a->state = 0;
}

void HostTypeInit(int owner, Actor* a) {
    HostState* s;

    if (a != 0) {
        a->fn110 = PossessHostUpdate;
        a->fn118 = fn_800CDD10;
        s = (HostState*)VAlloc(0x58);
        if (s == 0) {
            a->state = 0;
        } else {
            s->owner = owner;
            s->unk0C = -1;
            s->unk10 = -1;
            s->unk38 = 0;
            s->unk14 = 0;
            s->f28 = -1.0f;
            a->state = s;
            s->f18 = 0.0f;
            s->unk1C = 0;
            s->f24 = 3000.0f * ((float)rand() / 32767.0f) + 3000.0f;
            s->f20 = 0.0f;
            s->unk2C = 0;
            s->unk30 = -1;
            s->unk34 = 1;
            s->f48 = 0.0f;
            s->f3C = 0.0f;
            s->f40 = 0.0f;
            s->f44 = 0.0f;
            if (a->f904 > 0.0f) {
                s->index = 0;
                s->sub = 0;
            } else {
                s->index = 0xB;
                s->sub = 0xC;
            }
            lbl_8046DDA8[0] = AssetFind(0xF1754BF2, 0x21C5E0);
            lbl_8046DDA8[1] = AssetFind(0xF1754BF2, 0x24805F);
            lbl_8046DDA8[2] = AssetFind(0xF1754BF2, 0x101844CC);
            lbl_8046DDA8[3] = AssetFind(0xF1754BF2, 0x48874F6E);
            lbl_8046DDA8[4] = AssetFind(0xF1754BF2, 0x4A53FC1);
            lbl_8046DDA8[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
            lbl_8046DDA8[6] = AssetFind(0xF1754BF2, 0xD9404234);
            lbl_8046DDA8[7] = AssetFind(0xF1754BF2, 0x450B2BB);
            lbl_8046DDA8[8] = AssetFind(0xF1754BF2, 0x922BF04E);
            lbl_8046DDA8[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
            lbl_8046DDA8[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
            lbl_8046DDA8[11] = AssetFind(0xF1754BF2, 0x4A2F9AA);
            lbl_8046DDA8[12] = AssetFind(0xF1754BF2, 0x4A48BC0);
            lbl_8046DDA8[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
            lbl_8046DDA8[14] = AssetFind(0xF1754BF2, 0x44E6CA4);
            lbl_8046DDA8[15] = AssetFind(0xF1754BF2, 0x44FFEBA);
            s->trail[0] = -1;
            s->trail[1] = -1;
            s->trail[2] = -1;
        }
    }
}

int HostTypeMsgA(int msg, void* aArg) {
    HostState* s;

    if (aArg == 0) {
        return 0;
    }
    Actor* a = (Actor*)aArg;
    s = a->state;
    switch (msg) {
    case 0x1B83833F:
        lbl_803A5488[s->index].check((Actor*)aArg, s->sub);
        lbl_803A5488[s->sub].enter((Actor*)aArg);
        break;
    case 0x46341C3A:
    case 0x239807:
    case 0x4A5C9FC:
        fn_800CB8BC(a, a->iC4, s->unk2C, a->i26C);
        break;
    }
    return 1;
}

int HostTypeMsgB(int msg, Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    switch (msg) {
    case 0x1B83833F:
        lbl_803A5488[s->index].check(a, s->sub);
        lbl_803A5488[s->sub].enter(a);
        if (fn_8016325C(a->obj894) != 0) {
            fn_80162610(a, a->obj894, 0x1B83833F);
        }
        break;
    case 0x20EE36:
        if (fn_8016325C(a->obj894) == 4) {
            fn_80162610(a, a->obj894, 0x20EE36);
        } else if (fn_8016325C(a->obj894) == 5) {
            fn_80162610(a, a->obj894, 0xF829DB93);
        }
        break;
    case 0x4A5C9FC:
    case 0x239807:
    case 0x46341C3A:
        fn_800CB8BC(a, a->iC4, s->unk2C, a->i26C);
        break;
    }
    return 1;
}

int HostTypeCheckA(Actor* a, int next) {
    if (a == 0) {
        return 0;
    }
    a->state->sub = next;
    return 1;
}

int HostTypeCheckB(Actor* a, int next) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    ConditionSetBit(&a->i270, 0, 0);
    a->pos[0] = 0.0f;
    a->pos[1] = 0.0f;
    a->pos[2] = 0.0f;
    if (s->index % 13 == 10 && next % 13 != 10) {
        s->sub = next;
    }
    ConditionSetBit(&a->i270, 4, 0);
    return 1;
}

int HostTypeCheckC(Actor* a, int next) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    ConditionSetBit(&a->i270, 0, 0);
    a->pos[0] = 0.0f;
    a->pos[1] = 0.0f;
    a->pos[2] = 0.0f;
    if (next % 13 != 10) {
        s->sub = next;
    }
    ConditionSetBit(&a->i270, 4, 0);
    return 0;
}

int HostTypeCheckD(Actor* a, int next) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    if (fn_8016325C(a->obj894) == 6) {
        fn_80162610(a, a->obj894, 0xE6B71BCC);
    } else if (fn_8016325C(a->obj894) == 7) {
        fn_80162610(a, a->obj894, 0x968CBE3D);
    }
    s->sub = next;
    ConditionSetBit(&a->i270, 0, 0);
    if (fn_8016325C(a->obj894) != 0) {
        fn_80162610(a, a->obj894, 0x1B83833F);
    }
    return 1;
}

int HostTypeCheckE(Actor* a, int next) {
    if (a == 0) {
        return 0;
    }
    a->state->sub = next;
    if (fn_8016325C(a->obj894) != 0) {
        fn_80162610(a, a->obj894, 0x1B83833F);
    }
    return 1;
}

int HostTypeUpdateC(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    if (a->p5F0 == 0 || fn_80212730(a->i38) != -1) {
        fn_80152990(a);
    }
    return s->index;
}

int HostTypeUpdateD(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    fn_80152990(a);
    if (HasCondition(&a->i270, 9) != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    return s->index;
}

int HostTypeUpdateE(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    fn_80152990(a);
    fn_80162610(a, a->obj894, 0x1B83833F);
    return s->sub;
}

// Index of a host-type record row: 13 sub-states per host, plus an offset.
static inline int SeqIndex(int row, int base, int off) {
    return row * 13 + base + off;
}

int HostTypeUpdateF(Actor* a) {
    HostState* s;
    int slotIdx;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    fn_80152990(a);
    if (HasCondition(&a->i270, 9) != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    if ((HasCondition(&a->i270, 4) != 0) && HasCondition(&a->i270, 9) == 0 &&
        (HasCondition(&a->i270, 10) == 0 && s->f20 <= 0.0f)) {
        ConditionSetBit(&a->i270, 4, 0);
        return 10;
    }
    slotIdx = ZoneClassifyDirection(a, (Vec3*)a->pos);
    if (slotIdx == 3) {
        slotIdx = 0;
    }
    if (fn_8016325C(a->obj894) == 4 || fn_8016325C(a->obj894) == 5) {
        return 3 + a->i288 * 13 + slotIdx;
    }
    if (fn_8016325C(a->obj894) == 6 || fn_8016325C(a->obj894) == 7) {
        return 6 + a->i288 * 13 + slotIdx;
    }
    if (s->unk38 != a->i26C) {
        return slotIdx + a->i26C * 13;
    }
    if (s->unk34 != slotIdx) {
        return slotIdx + a->i26C * 13;
    }
    return s->index;
}

int HostTypeUpdateG(Actor* a) {
    HostState* s;
    int slotIdx;
    int state;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    slotIdx = ZoneClassifyDirection(a, (Vec3*)a->pos);
    if (slotIdx == 3) {
        slotIdx = 0;
    }
    fn_80152990(a);
    state = HasCondition(&a->i270, 9);
    if (state != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    state = HasCondition(&a->i270, 4);
    if ((state != 0) && HasCondition(&a->i270, 9) == 0 &&
        (HasCondition(&a->i270, 10) == 0 && s->f20 <= 0.0f)) {
        ConditionSetBit(&a->i270, 4, 0);
        return 10;
    }
    if (fabsf(a->f284) < 1.0f) {
        return slotIdx + (a->i26C * 13 + s->sub);
    }
    if (a->i288 != 0) {
        return a->i26C * 13 + 9;
    }
    return s->index;
}

int HostTypeUpdateH(Actor* a) {
    HostState* s;
    int slotIdx;
    int state;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    fn_80152990(a);
    slotIdx = ZoneClassifyDirection(a, (Vec3*)a->pos);
    if (slotIdx == 3) {
        slotIdx = 0;
    }
    state = HasCondition(&a->i270, 9);
    if (state != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    state = HasCondition(&a->i270, 4);
    if ((state != 0) && HasCondition(&a->i270, 9) == 0 &&
        (HasCondition(&a->i270, 10) == 0 && s->f20 <= 0.0f)) {
        ConditionSetBit(&a->i270, 4, 0);
        return 10;
    }
    if (s->unk38 != a->i26C) {
        return slotIdx + (a->i26C * 13 + 3);
    } else {
        if (s->unk34 != slotIdx) {
            return slotIdx + (a->i26C * 13 + 3);
        } else {
            state = fn_8016325C(a->obj894);
            if (state == 6 || fn_8016325C(a->obj894) == 7) {
                return slotIdx + (a->i288 * 13 + 6);
            } else {
                state = fn_8016325C(a->obj894);
                if (state == 0) {
                    return slotIdx + a->i288 * 13;
                } else {
                    slotIdx = s->index;
                }
            }
        }
    }
    return slotIdx;
}

int HostTypeUpdateI(Actor* a) {
    HostState* s;
    float f;
    int slotIdx;
    int state;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    slotIdx = ZoneClassifyDirection(a, (Vec3*)a->pos);
    if (slotIdx == 3) {
        slotIdx = 0;
    }
    fn_80152990(a);
    state = HasCondition(&a->i270, 9);
    if (state != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    state = HasCondition(&a->i270, 4);
    if ((state != 0) && HasCondition(&a->i270, 9) == 0 &&
        (HasCondition(&a->i270, 10) == 0 && s->f20 <= 0.0f)) {
        ConditionSetBit(&a->i270, 4, 0);
        return 10;
    }
    if (s->unk38 != a->i26C) {
        return slotIdx + (a->i26C * 13 + 3);
    } else {
        state = fn_8016325C(a->obj894);
        if (state == 6 || fn_8016325C(a->obj894) == 7) {
            return slotIdx + (a->i288 * 13 + 6);
        } else {
            state = fn_8016325C(a->obj894);
            if (state == 0) {
                return slotIdx + a->i288 * 13;
            } else {
                f = a->f284;
                if (f < 0.0f) {
                    f = -f;
                }
                if (f > 35.0f) {
                    return 9;
                } else {
                    return s->index;
                }
            }
        }
    }
    return slotIdx;
}

int HostTypeUpdateJ(Actor* a) {
    HostState* s;
    float f;
    int slotIdx;
    int state;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    fn_80152990(a);
    state = HasCondition(&a->i270, 9);
    if (state != 0 && HasCondition(&a->i270, 10) == 0 &&
        HasCondition(&a->i270, 11) == 0) {
        return 0xB;
    }
    state = HasCondition(&a->i270, 4);
    if ((state != 0) && HasCondition(&a->i270, 9) == 0 &&
        (HasCondition(&a->i270, 10) == 0 && s->f20 <= 0.0f)) {
        ConditionSetBit(&a->i270, 4, 0);
        return 10;
    }
    slotIdx = ZoneClassifyDirection(a, (Vec3*)a->pos);
    if (slotIdx == 3) {
        slotIdx = 0;
    }
    state = fn_8016325C(a->obj894);
    if (state == 4 || fn_8016325C(a->obj894) == 5) {
        return slotIdx + (a->i288 * 13 + 3);
    } else {
        state = fn_8016325C(a->obj894);
        if (state == 6 || fn_8016325C(a->obj894) == 7) {
            return slotIdx + (a->i288 * 13 + 6);
        } else if (s->unk38 != a->i26C) {
            return slotIdx + a->i26C * 13;
        } else {
            f = a->f284;
            if (f < 0.0f) {
                f = -f;
            }
            if (f > 35.0f) {
                return 9;
            } else {
                return s->index;
            }
        }
    }
    return slotIdx;
}

int HostTypeUpdateK(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    if ((s->f24 = s->f24 - a->dt) <= 0.0f) {
        int text;

        {
            MsgTextQuery msg;

            msg.text.mData = 0;
            msg.hash = 0x1512C7;
            msg.unk08 = 0;
            SendMsg(0x4B000000, 0x41E, &msg);
            text = (int)msg.text.mData;
        }
        if (text != 0) {
            int id = OwnerId(a);
            fn_80120AC0(0.0f, 0x7BFB940D, 3, id & 0xFFFFFF);
        }
        if (fn_80116E08(a) != 0) {
            Actor* o = fn_80116DC4(a);
            if (o != 0 && (int)((u32)o->i38 >> 24) == 0x13) {
                fn_800FC764(o->i38, 0);
            }
        }
        if (fn_802A1D04() != 3) {
            int id = OwnerId(a);
            fn_800FC764(id, 0);
        }
    }
    return s->index;
}

#define ENTER_HEAD   HostState* s;
#define ENTER_BEGIN  if (a == 0) { return 0; } s = a->state;

int HostTypeEnter2F(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2F;
    s->sub = 0x29;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter2E(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2E;
    s->sub = 0x28;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter22(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x22;
    s->sub = 0x1C;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter21(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x21;
    s->sub = 0x1B;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter15(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x15;
    s->sub = 0x0F;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter14(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x14;
    s->sub = 0x0E;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter29(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x29;
    s->sub = 0x29;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter28(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x28;
    s->sub = 0x28;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter1C(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1C;
    s->sub = 0x1C;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter1B(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1B;
    s->sub = 0x1B;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter0F(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x0F;
    s->sub = 0x0F;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter0E(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x0E;
    s->sub = 0x0E;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter2C(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2C;
    s->sub = 0x2C;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter2B(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2B;
    s->sub = 0x2B;
    fn_801537E8(a, -1);
    s->unk38 = 3;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter1F(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1F;
    s->sub = 0x1F;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter1E(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1E;
    s->sub = 0x1E;
    fn_801537E8(a, -1);
    s->unk38 = 2;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter12(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x12;
    s->sub = 0x12;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 2;
    return 1;
}

int HostTypeEnter11(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x11;
    s->sub = 0x11;
    fn_801537E8(a, -1);
    s->unk38 = 1;
    s->unk34 = 1;
    return 1;
}

int HostTypeEnter0C(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    a->fn10C = (void (*)())RangeResetFields;
    s->index = 0x0C;
    s->sub = 0x0C;
    s->unk38 = 0;
    s->unk34 = 0;
    s->f24 = lbl_804D2F10;
    fn_8008DE4C(a->iD4, 0, s->unk0C, 0x18);
    if (HasCondition(&a->i270, 10) == 0) {
        ConditionSetBit(&a->i270, 10, 1);
        ActorPlayAnim(a->i38, 0xDC04E3D5, a->i38);
    }
    return 1;
}

// Bone index used for a host's possession effect.
static inline int HostBoneIndex(Actor* a) {
    int n = a->i214;

    if (n == -1) {
        return 8;
    }
    n = fn_80018814(a->iCC, ModelBoneName(a->iCC, n), lbl_8046DDA8, 0x10);
    if (n == -1) {
        return 8;
    }
    return n;
}

int HostTypeEnter0B(void* p) {
    HostState* s;
    MsgC14 msg;
    int id;
    Actor* a = (Actor*)p;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    s->index = 0x0B;
    s->sub = 0x0C;
    s->unk38 = 0;
    s->unk34 = 0;
    ConditionSetBit(&a->i270, 0, 1);
    if (a->p5F0 == 0 || fn_80212730(a->i38) != -1) {
        fn_801537E8(a, HostBoneIndex(a));
    }
    id = OwnerId(a);
    int obj = OwnerId(a);
    if (obj != -1) {
        msg.unk08 = id;
        msg.hash = 0x274B01CB;
        msg.unk04 = 0;
        SendMsg(obj, 0xC14, &msg);
    }
    TalkPlay(OwnerId(a), 8);
    return 1;
}

int HostTypeEnter0A(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    s->sub = s->index;
    s->index = 10;
    s->f20 = 1500.0f;
    s->unk38 = 0;
    s->unk34 = 0;
    fn_801537E8(a, HostBoneIndex(a));
    return 1;
}

int HostTypeEnter27(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x27;
    s->sub = 0x27;
    s->unk38 = 3;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter1A(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1A;
    s->sub = 0x1A;
    s->unk38 = 2;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter0D(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x0D;
    s->sub = 0x0D;
    s->unk38 = 1;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter2A(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2A;
    s->sub = 0x2A;
    s->unk38 = 3;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter1D(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x1D;
    s->sub = 0x1D;
    s->unk38 = 2;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter10(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x10;
    s->sub = 0x10;
    s->unk38 = 1;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter09(Actor* a) {
    HostState* s;

    if (a == 0) {
        return 0;
    }
    s = a->state;
    s->sub = 0;
    s->index = 9;
    s->unk38 = 0;
    s->unk34 = 0;
    if (a->f284 > 0.0f) {
        s->unk0C = s->unk0C = fn_800A1BC8(*(int*)(a->iC4 + 0x14), *(int*)(a->iC4 + 0x1C), 0x22B02743, 0, 0);
    } else {
        s->unk0C = s->unk0C = fn_800A1BC8(*(int*)(a->iC4 + 0x14), *(int*)(a->iC4 + 0x1C), 0xA1B7BA66, 0, 0);
    }
    fn_80090974(a->iD4, 0, s->unk0C, 1.0f, 0x11, lbl_803A5488[9].msg, a);
    return 1;
}

int HostTypeEnter2D(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x2D;
    s->sub = 0x27;
    s->unk38 = 3;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter20(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x20;
    s->sub = 0x1A;
    s->unk38 = 2;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter13(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0x13;
    s->sub = 0x0D;
    s->unk38 = 1;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter06(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 6;
    s->sub = 0;
    s->unk38 = 0;
    s->unk34 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter03(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 3;
    s->sub = 3;
    s->unk38 = 0;
    fn_801537E8(a, -1);
    return 1;
}

int HostTypeEnter00(Actor* a) {
    ENTER_HEAD
    ENTER_BEGIN
    s->index = 0;
    s->sub = 0;
    fn_801537E8(a, -1);
    s->unk38 = 0;
    return 1;
}

// Turn step for this frame (as TurnRate2 in u_802BF114.cpp).
static inline float TurnRate(Actor* a) {
    return ((HostParams*)a->iC4)->turnRate * a->dt / 1000.0f;
}

// Keyed query with an integer reply (as in Credits.cpp).
static inline int Query(int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    return *(int*)&m.result;
}

// Height of the ground under a host: first the actors the rules object lists (bone hit spheres),
// then the world (fn_8001F718, which also reports the floor ids). -999999 when nothing is below.
static inline float HostGroundHeight(Actor* a) {
    HostState* s = a->state;
    int ground[3];
    IVec3 ray[2];
    Msg400 info;
    ListMsg list;
    int ids[8];
    Vec3 seg[2];
    int i;
    int n;
    int* id;

    memset(ground, 0, sizeof(ground));
    ray[0].x = a->i24;
    ray[0].y = a->i28;
    ray[0].z = a->i2C;
    ray[1] = ray[0];
    ray[1].z -= 25000;
    SendMsg(OwnerId(a), 0x400, &info);
    list.hash = 0x381B348D;
    list.max = 8;
    list.list = ids;
    list.count = 0;
    SendMsg(0x4B000000, 0x420, &list);
    n = list.count;
    id = ids;
    seg[0].x = ray[0].x;
    seg[0].y = ray[0].y;
    seg[0].z = ray[0].z;
    seg[1].x = ray[1].x;
    seg[1].y = ray[1].y;
    seg[1].z = ray[1].z;
    for (i = 0; i < n; i++) {
        Mtx34 m;
        char box[0x18];
        Vec3 hit;
        Vec3 normal;

        SendMsg(*id, 0x400, &info);
        ActorGetMatrix(&m, info.actor);
        fn_8016D864(box, info.actor->i40);
        if (ModelBoneHitSphere((Vec3*)&seg[0], (Vec3*)&seg[1], (Box*)box, (Mtx34*)&m, (Vec3*)&hit, (Vec3*)&normal)) {
            return hit.z;
        }
        id++;
    }
    if (fn_8001F718(a, ray, 0x4000000, a->obj50, fn_80153A64, ground)) {
        s->unk2C = ground[1];
        s->unk30 = ground[2];
        return ground[0];
    }
    return -999999.0f;
}

// Per-frame motion of a possessed host: root motion, ground height and the model matrix.
void fn_80152990(Actor* a) {
    PlaceF place;
    Mtx34 matrix;
    Vec3 rot;
    Vec3 delta;
    HostState* s = a->state;

    fn_800913EC(a->iD4, a->dt, &delta);
    int anim = ModelAnimate(a->iCC, a->bones, 1);
    AnimApply(a->iD4, a->bones, anim, a->iD0);
    if (!HasCondition(&a->i270, 10) && !HasCondition(&a->i270, 9) && !HasCondition(&a->i270, 11)) {
        int spine = ModelFindBone(a->iCC, AssetFind(0xF1754BF2, 0x922BF04E));
        int neck = ModelFindBone(a->iCC, AssetFind(0xF1754BF2, 0x21C5E0));
        SplineQuatRotateRange(a->rot.x * 0.5f, (float*)a->bones, spine, spine, ((HostParams*)a->iC4)->id);
        SplineQuatRotateRange(a->rot.x * 1.75, (float*)a->bones, neck, neck, ((HostParams*)a->iC4)->id);
    }
    if (!HasCondition(&a->i270, 13) && !HasCondition(&a->i270, 12)) {
        float x = a->rot.x;
        float limit = ((HostParams*)a->iC4)->tiltLimit;
        a->rot.x = x < -limit ? -limit : (x > limit ? limit : x);
        float h = HostGroundHeight(a);
        if (h != -999999.0f) {
            float fall = a->f8C - s->f48 - 6000.0f * a->dt * 0.001f;
            a->f8C = ((Bone*)a->bones)->z + (h > fall ? h : fall);
            if (fall > h) {
                a->i26C = 0;
            }
            s->f48 = ((Bone*)a->bones)->z;
        }
        a->i2C = (int)a->f8C;
        Bone* bone = (Bone*)a->bones;
        bone->x = 0.0f;
        bone->y = 0.0f;
        bone->z = 0.0f;
        if (HasCondition(&a->i270, 0)) {
            s->f3C += delta.x;
            s->f40 += delta.y;
            s->f44 += delta.z;
            ActorGetMatrix(&matrix, a);
            fn_800A0168(&matrix, &matrix);
            fn_800A0030(&delta, &matrix, &delta);
            a->pos[0] = delta.x;
            a->pos[1] = delta.y;
            a->pos[2] = delta.z;
            a->pos[2] = 0.0f;
            float scale = 1000.0f / a->dt;
            a->pos[0] *= scale;
            a->pos[1] *= scale;
            a->pos[2] *= scale;
        } else {
            float turn = a->f284;
            float tilt = a->f27C;
            if (turn > 1.1920929e-07f) {
                float rate = TurnRate(a);
                a->rot.z += rate < turn ? rate : turn;
            } else if (turn < -1.1920929e-07f) {
                float rate = TurnRate(a);
                a->rot.z += -rate > turn ? -rate : turn;
            }
            if (tilt > 1.1920929e-07f) {
                float rate = TurnRate(a);
                a->rot.x += rate < tilt ? rate : tilt;
            } else if (tilt < -1.1920929e-07f) {
                float rate = TurnRate(a);
                a->rot.x += -rate > tilt ? -rate : tilt;
            }
        }
        EulerNormalize(&a->rot, &a->rot);
        int floor = Query(a->i38, 0x41E, 0x1C1A4CC9);
        if (floor != 0 && floor != -1) {
            ConditionSetBit(&a->i270, 0x2D, 0);
        } else {
            ConditionSetBit(&a->i270, 0x2D, 1);
        }
        Vec3Set(&rot, a->rot.z, 0.0f, 0.0f);
        EulerNormalize(&rot, &rot);
        MtxSetEuler((Mtx34*)&place, &rot);
        place.pos.x = (float)a->i24;
        place.pos.y = (float)a->i28;
        place.pos.z = (float)a->i2C;
        PlacementToMatrix((Mtx34*)a, &place);
        ModelSetMatrix(a->iCC, (Mtx34*)&place, a->bones);
    } else if (HasCondition(&a->i270, 12)) {
        HostGroundHeight(a);
        if (fn_8008EA9C(a->iD4, 0) != 0) {
            if (HasCondition(&a->i270, 12)) {
                BoneGetMatrix((Mtx34*)&place, a->bones);
                MtxGetEuler(&a->rot, (Mtx34*)&place);
                PlacementToMatrix((Mtx34*)a, &place);
                Bone* bone = (Bone*)a->bones;
                a->f84 = bone->x;
                a->f88 = bone->y;
                a->f8C = bone->z;
                bone = (Bone*)a->bones;
                a->i24 = (int)bone->x;
                a->i28 = (int)bone->y;
                a->i2C = (int)bone->z;
            } else {
                Vec3Set(&rot, a->rot.z, 0.0f, 0.0f);
                EulerNormalize(&rot, &rot);
                MtxSetEuler((Mtx34*)&place, &rot);
                place.pos.x = (float)a->i24;
                place.pos.y = (float)a->i28;
                place.pos.z = (float)a->i2C;
                PlacementToMatrix((Mtx34*)a, &place);
            }
        }
        ModelSetMatrix(a->iCC, 0, a->bones);
    } else {
        float h = HostGroundHeight(a);
        if (h != -999999.0f) {
            float fall = a->f8C - s->f48 - 6000.0f * a->dt * 0.001f;
            a->f8C = ((Bone*)a->bones)->z + (h > fall ? h : fall);
            if (fall > h) {
                a->i26C = 0;
            }
            s->f48 = ((Bone*)a->bones)->z;
        }
        a->i2C = (int)a->f8C;
        Bone* bone = (Bone*)a->bones;
        bone->x = 0.0f;
        bone->y = 0.0f;
        bone->z = 0.0f;
        ActorGetMatrix(&matrix, a);
        fn_800A0168(&matrix, &matrix);
        fn_800A0030(&delta, &matrix, &delta);
        a->pos[0] = delta.x;
        a->pos[1] = delta.y;
        a->pos[2] = delta.z;
        a->pos[2] = 0.0f;
        float scale = 1000.0f / a->dt;
        a->pos[0] *= scale;
        a->pos[1] *= scale;
        a->pos[2] *= scale;
        Vec3Set(&rot, a->rot.z, 0.0f, 0.0f);
        EulerNormalize(&rot, &rot);
        MtxSetEuler((Mtx34*)&place, &rot);
        place.pos.x = (float)a->i24;
        place.pos.y = (float)a->i28;
        place.pos.z = (float)a->i2C;
        PlacementToMatrix((Mtx34*)a, &place);
        ModelSetMatrix(a->iCC, (Mtx34*)&place, a->bones);
    }
}

// Enter a host-type state: allocate the type's action id and prime the state block.
void fn_801537E8(Actor* a, int arg) {
    HostState* s;
    if (a == 0) {
        return;
    }
    s = a->state;
    s->f3C = 0.0f;
    s->f40 = 0.0f;
    s->f44 = 0.0f;
    ConditionSetBit(&a->i270, 0xC, 0);
    if (arg != -1) {
        s->unk0C = fn_800A1BC8(*(int*)(a->iC4 + 0x14), *(int*)(a->iC4 + 0x1C),
                               lbl_803A5488[s->index].id, arg, 0);
    } else {
        s->unk0C = fn_800A1BC8(*(int*)(a->iC4 + 0x14), *(int*)(a->iC4 + 0x1C),
                               lbl_803A5488[s->index].id, 0, 0);
    }
    fn_80090974(a->iD4, 0, s->unk0C, 1.0f, 9, lbl_803A5488[s->index].msg, a);
    if (arg != -1) {
        if (HasCondition(&a->i270, 0xE) != 0) {
            fn_8008F230(a->iD4, 0, 0, 0.0f);
            fn_8008F230(a->iD4, 1, 0, 0.0f);
            ConditionSetBit(&a->i270, 0xE, 0);
        } else if (s->f28 >= 0.0f) {
            fn_8008F230(a->iD4, 0, 1, s->f28);
            s->f28 = -1.0f;
        } else if (s->unk10 == s->unk0C) {
            fn_8008F230(a->iD4, 0, 0, 0.0f);
            fn_8008F230(a->iD4, 1, 0, 0.0f);
        } else if (a->i288 != 0 && a->i26C != 0) {
            if (s->unk14 == a->i288) {
                fn_8008F230(a->iD4, 0, 0, 0.0f);
                fn_8008F230(a->iD4, 1, 0, 0.0f);
            } else {
                fn_8008F230(a->iD4, 0, 1, 100.0f);
                fn_8008F230(a->iD4, 1, 1, 100.0f);
            }
        } else {
            fn_8008F230(a->iD4, 0, 1, 150.0f);
            fn_8008F230(a->iD4, 1, 1, 150.0f);
        }
    }
    s->unk14 = a->i288;
    s->unk10 = s->unk0C;
}

// Check callback for the host descriptor: query the target actor (msg 0x400).
int fn_80153A64(int* arg, int* out) {
    HostQuery msg;
    Actor* a = (Actor*)arg[0];
    int type;
    if (a != 0) {
        msg.actor = a;
        ((HostQueryFunc)msg.actor->msgFn)(0x400, &msg);
        type = (int)(*(u32*)(arg[0] + 0x38) >> 24);
        if ((type == 0x13 || type == 2) && (msg.flags & 2) == 0) {
            return 0;
        }
        out[0] = arg[0xE];
        out[1] = arg[3];
        out[2] = msg.value;
        return 1;
    } else {
        out[0] = arg[0xE];
        out[1] = arg[3];
        out[2] = -1;
        return 1;
    }
}

// Find the partner actor whose lead slot carries the given host id.
int fn_80153B28(int id) {
    int n = lbl_804D4E20;
    HostEntry* e;
    for (int i = 0; i < n; i++) {
        e = lbl_803A5968[i];
        if (e->lead != 0 && id == e->lead->i38 && e->trail != 0) {
            return lbl_803A5968[i]->trail->i38;
        }
    }
    return -1;
}

// Find the partner actor whose trail slot carries the given host id.
int fn_80153B9C(int id) {
    int n = lbl_804D4E20;
    HostEntry* e;
    for (int i = 0; i < n; i++) {
        e = lbl_803A5968[i];
        if (e->trail != 0 && id == e->trail->i38 && e->lead != 0) {
            return lbl_803A5968[i]->lead->i38;
        }
    }
    return -1;
}
