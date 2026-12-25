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
// The arrays are created with `new`; like most of the game's arrays they have a second vtable that differs
// only in the destructor.
class CarrierList : public BufferArray<CarrierEmitter> {
public:
    CarrierList() {}
    virtual ~CarrierList() {}
};

// The carrier's own state block at owner +0x134.
struct CarrierData {
    int state;          // 0x00: current state (index into the 0x18-byte state table 0x803C2CE0)
    int next;           // 0x04: state to return to
    int host;           // 0x08: first argument of the set-up (fn_80295CB4)
    int anim;           // 0x0C: animation now playing
    int prevAnim;       // 0x10
    int sound;          // 0x14
    int unk18;          // 0x18
    Owner* owner;       // 0x1C: the carried host
    int unk20;          // 0x20
    int unk24;          // 0x24
    float unk28;        // 0x28
    float unk2C;        // 0x2C
    float unk30;        // 0x30
    int hosted;         // 0x34: bit 2 of the behaviour flags; the carried host follows the carrier
    float unk38;        // 0x38
    int unk3C;          // 0x3C
    int blur;           // 0x40: handle from fn_8007EF48("Blur"), -1 when none
    float unk44;        // 0x44
    int unk48;          // 0x48
    int hazard;         // 0x4C
    int unk50;          // 0x50
    CarrierList* emitters;     // 0x54
    CarrierList* list;         // 0x58
    Vec3 unk5C;                // 0x5C
};

// The carried host's block at its +0x134 while the carrier holds it.
struct CarriedData {
    Placement place;    // 0x00: the carrier's placement at set-up
    Owner* carrier;     // 0x30
};

// Payload of the hit message (same layout as the trail message of ExtraTrailApply).
struct ExtraMsg {
    Owner* actor;       // 0x00: the one that was hit
    Owner* source;      // 0x04: cached OwnerGetInfo(handle)
    int handle;         // 0x08
    float value;        // 0x0C
    u8 pad10[4];        // 0x10
    u32 type;           // 0x14
    IVec3 pos;          // 0x18
    IVec3 dir;          // 0x24
    IVec3 vel;          // 0x30
    u8 pad3C[0x44 - 0x3C];
    int bone;           // 0x44
    u8 pad48[4];        // 0x48
    float dt;           // 0x4C
    float scale;        // 0x50
    int handled;        // 0x54
    int unk58;          // 0x58
};

// The behaviour-state block at owner +0x130 as this file uses it.
struct CarrierBehState {
    u8 pad00[0x10];
    void* carried;      // 0x10: the host the carrier holds
    u8 pad14[0x18 - 0x14];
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
    u8 pad00[0x8];
    float maxPitch;     // 0x08: limit of the pitch kept at owner +0x24C
    u8 pad0C[0x14 - 0xC];
    int bank;           // 0x14
    int sounds;         // 0x18
    int set;            // 0x1C
    u8 pad20[0x30 - 0x20];
    int maxHealth;      // 0x30
    u8 pad34[0xC0 - 0x34];
    float turnRate;     // 0xC0: per second
};

// The model's bone block (owner +0xF0) as this file uses it: the root bone's translation.
struct CarrierBones {
    u8 pad00[0x10];
    Vec3 root;          // 0x10
};

// The condition block at owner +0x270 also holds the steering inputs.
struct CarrierInput {
    u8 pad00[0xC];
    float pitch;        // 0x0C
    u8 pad10[4];
    float yaw;          // 0x14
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
    int (*enter)(void* p);              // 0x04
    int (*leave)(void* p, int next);    // 0x08
    int (*update)(void* p);             // 0x0C
    int (*msg)(int msg, void* p);       // 0x10: passed on to the animation
    const char* name;       // 0x14
};

extern "C" {
int fn_80296168(int msg, void* p);
int fn_802962FC(int msg, void* p);
int fn_80296448(int msg, void* p);
int fn_80296770(void* p, int next);
int fn_802967DC(void* p, int next);
int fn_80296874(void* p);
int fn_802968F0(void* p);
int fn_80296914(void* p);
int fn_80296954(void* p);
int fn_802969A8(void* p);
int fn_80296A10(void* p);
int fn_80296A78(void* p);
int fn_80296BB4(void* p);
int fn_80296CC0(void* p);
int fn_80296D44(void* p);
int fn_80296DFC(void* p);
int fn_80296EB4(void* p);
int fn_80296EF4(void* p);
int fn_80297068(void* p);
int fn_80297208(void* p);
int fn_8029730C(void* p);
int fn_802973E0(void* p);
int fn_8029747C(void* p);
int fn_80297514(void* p);
int fn_802975A8(void* p);
int fn_80297618(void* p);
int fn_80297674(void* p);
int fn_802976D0(void* p);
int fn_80297728(void* p);
int fn_802977A8(void* p);
int fn_80297800(void* p);
int fn_80297858(void* p);
int fn_802978B0(void* p);
int fn_80297908(void* p);
int fn_80297980(void* p);
int fn_802979E0(void* p);
int fn_80297A40(void* p);
int fn_80297A9C(void* p);
int fn_80297AFC(void* p);
int fn_80297B54(void* p);
int fn_80297BF4(void* p);
}

// One entry of the fear-action table (the same table as in u_80140A30 and u_802541D4).
struct HuntEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

// From a shared header; nothing in this file uses the table (0x803C2C08).
static HuntEntry sEntries[9] = {
    { "POSSESS", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "GHOSTACTION", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "SLIP", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HIJACK", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HOSTACTION", 0, 1000, 1600.0f, 4033.0f, 1 },
    { "EXCHANGE", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "H_HIJACK", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "TALK", 0, 1000, 1120.0f, 3600.0f, 1 },
    { "SCAN", 0, 1000, 1120.0f, 3600.0f, 1 },
};

// The carrier's states (0x803C2CE0).
CarrierStateDef lbl_803C2CE0[22] = {
    { 0x002237D4, fn_80297BF4, (int (*)(void*, int))fn_802968F0, fn_80296A10, fn_80296168, "" },
    { (int)0x806E6EB5, fn_802973E0, fn_802967DC, fn_802969A8, fn_80296168, "" },
    { 0x00010860, fn_8029730C, fn_80296770, fn_80296914, fn_80296168, "" },
    { 0x00010860, fn_80297208, (int (*)(void*, int))fn_80296874, fn_80296954, 0, "" },
    { (int)0x85C2B439, fn_80297B54, fn_80296770, fn_80296EB4, fn_802962FC, "" },
    { 0x2E913969, fn_80297728, fn_80296770, fn_80296A10, fn_80296168, "" },
    { (int)0xC80EC791, fn_802976D0, fn_80296770, fn_80296DFC, fn_80296448, "" },
    { (int)0x9E67EC4D, fn_80297674, fn_80296770, fn_80296A10, fn_80296168, "" },
    { 0x3173CD40, fn_80297618, fn_80296770, fn_80296D44, fn_80296448, "" },
    { (int)0xB46F624C, fn_802975A8, fn_80296770, fn_80296A10, fn_80296168, "" },
    { 0x766A16B4, fn_80297514, fn_80296770, fn_80296CC0, fn_80296168, "" },
    { (int)0xBB85EAA6, fn_8029747C, fn_80296770, fn_80296A10, fn_80296168, "" },
    { 0x3333CFE5, fn_80297AFC, fn_80296770, fn_80296EF4, fn_80296168, "" },
    { 0x5FDF6B4E, fn_80297A9C, fn_80296770, fn_80297068, fn_80296168, "" },
    { (int)0x98A7F4A1, fn_80297A40, fn_80296770, fn_80297068, fn_80296168, "" },
    { 0x7CAD00A2, fn_802979E0, fn_80296770, fn_80297068, fn_80296168, "" },
    { (int)0xFDBA045A, fn_80297980, fn_80296770, fn_80297068, fn_80296168, "" },
    { 0x0020EE36, fn_80297908, fn_80296770, fn_80296BB4, fn_80296448, "" },
    { (int)0xAC172B5A, fn_802978B0, fn_80296770, fn_80296A78, fn_80296448, "" },
    { 0x175C8CCE, fn_80297800, fn_80296770, fn_80296A78, fn_80296448, "" },
    { (int)0xB1540EA7, fn_802977A8, fn_80296770, fn_80296A78, fn_80296448, "" },
    { 0x23AAAF86, fn_80297858, fn_80296770, fn_80296A78, fn_80296448, "" },
};

// Names of the model's draw layers (0x803C2EF0); unreferenced in the DOL.
static const char* sCarrierLayerNames[3] = { "Complete", "Refraction", "Aura" };

extern "C" {
void fn_80297CDC(void* p);
void fn_80294564(CarrierData* d, void* p);
void fn_80298718(Owner* o, int a, int flags, float t);
}
int HasCondition(void* conditions, int bit);
void ConditionSetBit(void* cond, int bit, int value);
void HazardSetActive(int hazard, int on);
int ZoneClassifyDirection(void* self, Vec3* dir);
struct ExtraHolder;
void ExtraTrailAttach(ExtraHolder* h);
extern "C" int fn_80212730(int handle);
extern "C" void* fn_8016F120(void* fx, IVec3* pos);
extern "C" int fn_8016325C(Beh* b);
int Rand(void);
extern "C" int rand(void);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" int fn_80295398(CarrierMsg* m);
extern "C" int fn_80298A60(Owner* o, struct ExtraMsg* hit);
struct ExtraMsg;
extern "C" int fn_80299588(Owner* o, ExtraMsg* hit);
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
struct CarrierDraw;
extern "C" void fn_8003F15C(int model, void* mtx, int anim, void* a, CarrierDraw* params, float f);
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

// Draw parameters of fn_8003F15C.
struct CarrierDraw {
    int flags;              // 0x00
    float unk04;
    float unk08;
    float unk0C;
    int color[4];           // 0x10: r, g, b, a
    int tint[4];            // 0x20
    int unk30;
    int unk34;
    int unk38;
};

// Draw parameter blocks of fn_80295398 (0x803C2EFC-0x803C2FEC).
static CarrierDraw sCarrierDrawA = { 0x114, 50.0f, -1.0f, 0.0f, { 200, 255, 200, 45 }, { 255, 255, 255, 255 }, -1, -1, 0 };
static CarrierDraw sCarrierDrawB = { 0x40, 0.0f, 0.0f, 5.0f, { 255, 255, 255, 255 }, { 255, 255, 255, 255 }, -1, -1, 0 };
static CarrierDraw sCarrierDrawC = { 0x100, 0.0f, 0.0f, 0.0f, { 255, 255, 255, 255 }, { 255, 255, 255, 255 }, -1, -1, 0 };
static CarrierDraw sCarrierDrawD = { 0x1034, 0.0f, -10.5f, 0.0f, { 255, 0, 0, 255 }, { 255, 255, 255, 255 }, -1, -1, 0 };

// Random value in 0..1 (the same inline as in the sibling units).
static inline float RandUnit() {
    return (float)rand() / 32767.0f;
}

static inline float Min(float a, float b) {
    return a < b ? a : b;
}

static inline float Max(float a, float b) {
    return a > b ? a : b;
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
int AssetFind(u32 bank, u32 name);

// Sends the keyed command 0x41D to an actor. Retail builds and destroys the whole payload, including the
// unused String, twice in fn_80299588.
static inline void CarrierSend41D(int id) {
    QueryMsg q;

    q.hash = 0x34BCCF8D;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(id, 0x41D, &q);
}
void ModelFreeIds(short* ids, int count);
void ModelLoadIds(short* ids, int count);
void TextureLoad(short* ids, int count);
void fn_8000F550(short* ids, int count);
extern "C" void fn_8000F60C(int handle);
extern "C" void fn_8000F874(int handle);
extern "C" void fn_8016EEF4(int sound);
struct Actor;
int HazardCreate(Actor* owner, int id, Vec3* pos, int name, int target, float a, float b, float c, float d);
extern "C" void fn_80212814(int hazard, int id, int a, int b, int c, int d);
extern "C" void fn_800CDD10(void);
extern float lbl_804D3830;
extern void* lbl_804D3814;
extern void* lbl_804D3818;
extern void* lbl_804D381C;
extern void* lbl_804D3820;
extern void* lbl_804D3824;
extern void* lbl_804D3828;
extern void* lbl_804D382C;
void* FxFind(const char* name);
int ExtraGetId(ExtraHolder* h);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void ModelSetMatrix(int model, Mtx34* m, char* bones);
void AnimApply(int anim, char* bones, int a, int count);
extern "C" void fn_800913EC(int anim, float time, Vec3* out);
extern "C" int fn_800A1BC8(int bank, int set, int anim, int a, int b);
extern "C" int fn_8008E7D0(int anim);
extern "C" void fn_80090974(int anim, int slot, int id, float t, int flags, void* data, void* owner);
extern "C" void fn_8008F230(int anim, int slot, int a, float time);
extern "C" void fn_800902F0(int anim);
extern "C" void fn_801D55CC(void* p);
struct ExtraMsg;
void ExtraTrailApply(ExtraHolder* h, ExtraMsg* msg);
extern "C" int fn_802A1D04(void);
extern "C" float fn_800CC2D0(Owner* o, int a, int* b, int c);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);
extern "C" void fn_8016D4EC(Vec3* out, Vec3* angles);
extern "C" void fn_8016D648(Vec3* out, Vec3* a, Vec3* b);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
int MemFlagIsSet(void* flags, int bit);
void BoneGetMatrix(Mtx34* m, void* bone);
void MtxGetEuler(Vec3* out, const Mtx34* m);
void MtxSetEuler(Mtx34* m, const Vec3* euler);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
void EulerNormalize(Vec3* out, Vec3* in);
void Vec3Set(Vec3* v, float x, float y, float z);
extern "C" int fn_8020B97C(Actor* a);
extern "C" void fn_800B20B8(Owner* o, u32 handle);
bool SpawnEffectParticleTinted(int* start, int* dir);
void HostUpdateBehaviourState(void* p);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int Fn80161FF4(Owner* o, void* buf, float f);
int OwnerId(Owner* o);
extern "C" int fn_80162610(Owner* o, Beh* b, u32 key);
extern "C" int fn_80295634(void* p);
extern int lbl_804D5708;
extern int lbl_804A44F8[7];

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
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Particle emitter description (same layout as in u_802C9818.cpp).
struct EmitterForce {
    Vec3 pos;           // 0x00
    f32 f0c, f10, f14, f18;
    int f1c;
    f32 f20, f24;
    int f28;
};

struct EmitterDesc {
    Vec3 pos;           // 0x00
    f32 rot[4];         // 0x0c
    s32 f1c;            // 0x1c
    s32 f20;            // 0x20
    f32 f24;            // 0x24
    s32 count;          // 0x28: textures used
    s32 tex0;           // 0x2c
    u8 alpha0;          // 0x30
    s32 tex1;           // 0x34
    u8 alpha1;          // 0x38
    s32 tex2;           // 0x3c
    u8 alpha2;          // 0x40
    u8 pad41[0x2b];     // 0x41
    f32 f6c, f70, f74, f78;
    s32 f7c;            // 0x7c
    f32 f80, f84;
    s32 f88;            // 0x88
    f32 f8c, f90, f94;
    s32 f98, f9c;
    EmitterForce* force;  // 0xa0
    s32 fa4;
    f32 fa8, fac, fb0, fb4, fb8, fbc, fc0, fc4, fc8;
    u8 color[8];        // 0xcc
    s32 fd4, fd8, fdc, fe0, fe4;
    s32 fe8;            // never set here; the size gives retail's stack spacing
};

u32 EmitterCreate(EmitterDesc* desc);
extern EmitterForce lbl_804A456C;

// Reply of message 0x412: where the owner's bone `asset` is.
struct CarrierBoneQuery {
    void* owner;         // 0x00
    int asset;           // 0x04: in
    Placement* bones;    // 0x08
    u8* remap;           // 0x0C
    Placement place;     // 0x10
};

// Data of emitter message 0x415.
struct CarrierFlameMsg {
    int unk0;            // 0x00
    int owner;           // 0x04
    int asset;           // 0x08
    int unkC;            // 0x0C
    Placement place;     // 0x10: not set here (retail's stack leaves room for it)
};

// Puts the flame on one of the four leg bones, or at the carrier when the owner does not answer. Inline:
// retail repeats the block once per bone.
static inline void CarrierFlamePlace(EmitterDesc* desc, CarrierFlameMsg* msg, CarrierBoneQuery* q, Owner* o,
                                     const char* bone, float x, float y, float z) {
    q->asset = msg->asset = desc->fe4 = AssetFind(0xF1754BF2, StrHash(bone));
    q->owner = o;
    if (SendMsg(o->id, 0x412, q) != 0) {
        desc->pos.x = q->place.pos.x;
        desc->pos.y = q->place.pos.y;
        desc->pos.z = q->place.pos.z;
    } else {
        desc->pos.x = x;
        desc->pos.y = y;
        desc->pos.z = z;
    }
}

// Every so often (6, 12, 18 or 24 calls apart) starts a flame on a random leg and remembers its emitter.
extern "C" void fn_80294564(CarrierData* d, void* p) {
    Owner* o = (Owner*)p;
    int leg = Rand() % 4;
    static int sDelay = 0;

    if (sDelay <= d->unk50++) {
        sDelay = (Rand() % 4 + 1) * 6;
        d->unk50 = 0;

        float x = o->place.pos.x;
        float y = o->place.pos.y;
        float z = o->place.pos.z;
        EmitterDesc desc;
        CarrierFlameMsg msg;
        CarrierBoneQuery q;

        memset(&desc, 0, sizeof(desc));
        desc.rot[0] = -1.0f;
        desc.rot[1] = -0.0f;
        desc.rot[2] = 0.0f;
        desc.rot[3] = 0.0f;
        desc.f1c = 0;
        desc.f20 = 2;
        desc.f24 = -107374176.0f;
        desc.count = 1;
        desc.tex0 = lbl_804A44F8[6];
        desc.alpha0 = 0xFE;
        desc.f6c = 4.081f;
        desc.f70 = 3.061f;
        desc.f74 = 3.865f;
        desc.f78 = 20.0f;
        desc.f7c = 50;
        desc.f80 = 30.0f;
        desc.f84 = 1.0f;
        desc.f88 = 2;
        desc.f8c = 0.0f;
        desc.f90 = 0.333f;
        desc.f94 = 0.0f;
        desc.f98 = 1;
        desc.f9c = 1;
        lbl_804A456C.pos.x = 0.0f;
        lbl_804A456C.pos.y = 0.0f;
        lbl_804A456C.pos.z = 0.0f;
        lbl_804A456C.f0c = -1.0f;
        lbl_804A456C.f10 = 0.0f;
        lbl_804A456C.f14 = 0.0f;
        lbl_804A456C.f18 = 0.0f;
        lbl_804A456C.f1c = 0;
        lbl_804A456C.f20 = 5.0f;
        lbl_804A456C.f24 = 0.0f;
        desc.force = &lbl_804A456C;
        desc.fac = 2.0f;
        desc.fb4 = 0.333f;
        desc.fc8 = 0.333f;
        desc.color[0] = 0xFF;
        desc.color[1] = 0xFF;
        desc.color[2] = 0xFF;
        desc.color[3] = 0xFF;
        desc.color[4] = 0xFF;
        desc.color[5] = 0xFF;
        desc.color[6] = 0xFF;
        desc.color[7] = 0xFF;
        desc.fd4 = -1;
        desc.fd8 = -1;
        desc.fe0 = o->id;

        switch (leg) {
        case 0:
            CarrierFlamePlace(&desc, &msg, &q, o, "BONE_RIGHTREARLEG01", x, y, z);
            break;
        case 1:
            CarrierFlamePlace(&desc, &msg, &q, o, "BONE_LEFTREARLEG01", x, y, z);
            break;
        case 2:
            CarrierFlamePlace(&desc, &msg, &q, o, "BONE_LOWLEFT_ARM01", x, y, z);
            break;
        case 3:
            CarrierFlamePlace(&desc, &msg, &q, o, "BONE_LOWLEFT_ARM02", x, y, z);
            break;
        }

        u32 emitter = EmitterCreate(&desc);

        EmitterSetEnabled(emitter, 1);
        msg.unkC = 0;
        msg.owner = desc.fe0;
        SendMsg(emitter, 0x415, &msg);

        CarrierEmitter* e =
            (CarrierEmitter*)d->list->Insert((char*)d->list->End(), sizeof(CarrierEmitter));

        e->handle = emitter;
        e->time = 0x258;
    }
}

// Starts the screen blur with a random strength. Inline: retail keeps the data pointer in the register of an inline's local.
static inline void CarrierBlurStart(Owner* o) {
    CarrierData* d = (CarrierData*)o->unk134;
    if (d) {
        if (d->blur == -1) {
            d->blur = fn_8007EF48(-1, 0, "Blur", (int)(lbl_804D3840 * RandUnit() + 0.5f * lbl_804D3840),
                                  (int)(lbl_804D3840 * RandUnit() + 0.5f * lbl_804D3840), 0, 0, 0, 0, 0);
        }
        d->unk44 = lbl_804D3840;
    }
}

// Message handler of the carrier in its normal form.
extern "C" int fn_80294CBC(int msg, CarrierMsg* m) {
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
        return fn_80298A60(o, (ExtraMsg*)m);
    case 0x41E: {
        CarrierData* d = (CarrierData*)o->unk134;
        switch (m->arg) {
        case 0x3D3B158:
            m->result = 0xA;
            return 1;
        case (int)0xAD8576FA: {
            String name(lbl_803C2CE0[d->state].name);
            String newline("\n");
            const String& text = name + newline;

            fn_8028C188(&m->result, text.mData, text.mLength);
            return 0;
        }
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
            CarrierBlurStart(o);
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
// Case 0 of fn_8029509C: draws the carrier in its attack form. Inline: with it retail's registers come out (the link
// goes straight to its register, the owner ranks last).
static inline int CarrierDrawAttack(CarrierMsg* m) {
    Owner* o = m->owner;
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

extern "C" int fn_8029509C(int msg, CarrierMsg* m) {
    Owner* o = m->owner;

    switch (msg) {
    case 0x41E:
        switch (m->arg) {
        case 0x3D3B158:
            m->result = 0xB;
            return 1;
        }
        return 0;
    case 0:
        return CarrierDrawAttack(m);
    case 0x407:
        return fn_80299588(o, (ExtraMsg*)m);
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
            sCarrierDrawC.tint[3] = sCarrierDrawC.color[3] = (int)(255.0f * (2.0f * f - 1.0f));
            fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawC, 1.0f);
            if (lbl_804D570C == 1) {
                fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawA, 1.0f);
                fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawB, 1.0f);
            } else if (lbl_804D570C == 2) {
                int other = ((int*)o->unkE8)[6];
                if (other != -1) {
                    fn_8003F15C(other, fn_8003A1F0(other, o->nodeF0, anim), o->anim, 0, &sCarrierDrawD, 1.0f);
                }
            }
        } else {
            sCarrierDrawC.color[3] = (int)(255.0f * (1.0f - 2.0f * f));
            fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawC, 1.0f);
            fn_8003F15C(link, bones, o->anim, m->mtx, 0, 1.0f);
        }
    } else if (bs->flags & 1) {
        fn_8003F15C(link, bones, o->anim, m->mtx, 0, 1.0f);
    } else {
        fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawA, 1.0f);
        fn_8003F15C(link, bones, o->anim, m->mtx, &sCarrierDrawB, 1.0f);
    }
    return 1;
}
// Per-frame tick: ages the emitters and the blur, then runs the state table.
extern "C" int fn_80295634(void* p) {
    Owner* o;
    CarrierData* d;
    CarrierEmitter* e;
    int next;

    if (p == 0) {
        return 0;
    }
    o = (Owner*)p;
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
            fn_8007EE6C(d->blur, (int)Max(d->unk44 * RandUnit() + 0.5f * d->unk44, 1.0f),
                        (int)Max(d->unk44 * RandUnit() + 0.5f * d->unk44, 1.0f), 0, 0, 0);
        }
    }
    if (d->unk38 > 0.0f) {
        d->unk38 -= o->dt / o->unk91C;
    }
    if (o->unk220 == 4) {
        fn_80297CDC(p);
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
// Tear-down of the carrier's host data.
extern "C" void fn_80295B1C(void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;
    int i;

    o->unk110 = 0;
    d = (CarrierData*)o->unk134;
    if (d->sound != -1) {
        fn_8016EEF4(d->sound);
        d->sound = -1;
    }
    short model = AssetFind(0x87DE5E6A, 0x33BBF494);
    ModelFreeIds(&model, 1);
    short texture = lbl_804D5708;
    fn_8000F550(&texture, 1);
    for (i = 0; i < 7; i++) {
        fn_8000F60C(lbl_804A44F8[i]);
    }
    if (d->hosted) {
        VFree(d->owner->unk134);
    }
    while (d->emitters->Count() != 0) {
        EmitterDestroy((*d->emitters)[0].handle);
        d->emitters->Erase((char*)d->emitters->Begin(), sizeof(CarrierEmitter));
    }
    delete d->emitters;
    while (d->list->Count() != 0) {
        EmitterDestroy((*d->list)[0].handle);
        d->list->Erase((char*)d->list->Begin(), sizeof(CarrierEmitter));
    }
    delete d->list;
    if (d->blur != -1) {
        FontRelease(d->blur);
        d->blur = -1;
    }
    VFree(d);
    o->unk134 = 0;
}
// Set-up of the carrier's host data; loads its emitters, textures, effects and model.
extern "C" void fn_80295CB4(int host, void* p) {
    Owner* o;
    CarrierData* d;
    CarriedData* c;
    int i;

    if (p) {
        o = (Owner*)p;
        d = (CarrierData*)VAlloc(sizeof(CarrierData));
        if (d == 0) {
            o->unk134 = 0;
            return;
        }
        o->unk110 = (void*)fn_80295634;
        o->unk118 = (void*)fn_800CDD10;
        o->unk134 = d;
        o->unk91C = lbl_804D3830;
        d->host = host;
        d->unk2C = 0.0f;
        d->sound = -1;
        d->unk18 = 0;
        d->hosted = (((CarrierBehState*)o->state)->flags >> 2) & 1;
        d->owner = 0;
        d->anim = -1;
        d->prevAnim = -1;
        d->unk18 = 0;
        d->unk20 = 0;
        d->unk24 = 0;
        d->unk3C = 0;
        d->unk28 = 0.0f;
        d->unk2C = 0.0f;
        d->unk38 = 0.0f;
        d->unk30 = 0.0f;
        d->unk50 = 0;
        d->blur = -1;
        d->unk44 = 0.0f;
        d->unk5C.x = 0.0f;
        d->unk5C.y = 0.0f;
        d->unk5C.z = 0.0f;
        d->state = 0xC;
        d->next = 0xC;
        d->emitters = new CarrierList;
        d->list = new CarrierList;
        d->hazard = HazardCreate((Actor*)o, o->id, &o->pos, 0x53D456BE, o->id, o->unk900, 0.4f * o->unk900, 2000.0f,
                                 100.0f);
        fn_80212814(d->hazard, o->id, 0, 1, 0, 0);
        HazardSetActive(d->hazard, 0);
        ConditionSetBit(o->conditions, 0x2D, 1);
        if (d->hosted) {
            c = (CarriedData*)VAlloc(sizeof(CarriedData));
            if (c == 0) {
                VFree(d);
                o->unk134 = 0;
                return;
            }
            d->owner = (Owner*)((CarrierBehState*)o->state)->carried;
            d->owner->unk134 = c;
            c->carrier = o;
            c->place = o->place;
            d->owner->unk13C = 0.0f;
        }
        lbl_804D5708 = AssetFind(0xF2E2BEB8, 0xEDA570C7);
        lbl_804A44F8[0] = AssetFind(0xF2E2BEB8, 0x24FD8A0A);
        lbl_804A44F8[1] = AssetFind(0xF2E2BEB8, 0x7FC2F808);
        lbl_804A44F8[2] = AssetFind(0xF2E2BEB8, 0x78C352AA);
        lbl_804A44F8[3] = AssetFind(0xF2E2BEB8, 0x1663D828);
        lbl_804A44F8[4] = AssetFind(0xF2E2BEB8, 0x1671EFA9);
        lbl_804A44F8[5] = AssetFind(0xF2E2BEB8, 0x1680072A);
        lbl_804A44F8[6] = AssetFind(0xF2E2BEB8, 0x917C8076);
        short texture = lbl_804D5708;
        TextureLoad(&texture, 1);
        for (i = 0; i < 7; i++) {
            fn_8000F874(lbl_804A44F8[i]);
        }
        if ((int)lbl_804D3814 == -1) {
            lbl_804D3814 = FxFind("CarrierDemon_flame");
        }
        if ((int)lbl_804D3818 == -1) {
            lbl_804D3818 = FxFind("DemonCarrier_ShootSpikes");
        }
        if ((int)lbl_804D381C == -1) {
            lbl_804D381C = FxFind("DemonCarrier_Chillin");
        }
        if ((int)lbl_804D3820 == -1) {
            lbl_804D3820 = FxFind("DemonCarrier_Walk");
        }
        if ((int)lbl_804D3824 == -1) {
            lbl_804D3824 = FxFind("DemonCarrier_SustainDamage");
        }
        if ((int)lbl_804D3828 == -1) {
            lbl_804D3828 = FxFind("DemonCarrier_SustainDamage");
        }
        if ((int)lbl_804D382C == -1) {
            lbl_804D382C = FxFind("CarrierDemon_Attack");
        }
        short model = AssetFind(0x87DE5E6A, 0x33BBF494);
        ModelLoadIds(&model, 1);
    }
}
// Message handler of the carrier's state table: the attack ends.
extern "C" int fn_80296168(int msg, void* p) {
    Owner* o = (Owner*)p;

    if (o == 0) {
        return 0;
    }
    if (CarrierInState11(o)) {
        return 1;
    }
    switch (msg) {
    case 0x1B83833F: {
        Owner* carried;
        CarrierData* d = (CarrierData*)o->unk134;
        carried = d->owner;


        if (((CarrierBehState*)o->state)->unk30 == 2 && fn_8016325C(&carried->beh) != 0) {
            fn_80162610(carried, &carried->beh, 0x1B83833F);
        }
        lbl_803C2CE0[d->state].leave(o, d->next);
        lbl_803C2CE0[d->next].enter(o);
        break;
    }
    case 0x46341C3A:
        break;
    }
    return 1;
}
// Animation-end handler while the carrier puts its host down: the host leaves its behaviour, plays its own animation
// once (condition 10), and the state table moves on to the next state.
extern "C" int fn_802962FC(int msg, void* p) {
    if (p == 0) {
        return 0;
    }
    Owner* o = (Owner*)p;
    switch (msg) {
    case 0x1B83833F: {
        Owner* carried;
        CarrierData* d;
        CarrierBehState* bs = (CarrierBehState*)o->state;

        d = (CarrierData*)o->unk134;
        carried = d->owner;
        if (bs->unk30 == 2 && fn_8016325C(&carried->beh) != 0) {
            fn_80162610(carried, &carried->beh, 0x1B83833F);
        }
        d->hosted = 0;
        ((CarrierBehState*)o->state)->flags &= ~4;
        bs->unk18 = 2;
        bs->unk30 = 0;
        if (HasCondition(carried->conditions, 10) == 0) {
            ConditionSetBit(carried->conditions, 10, 1);
            ActorPlayAnim(carried->id, 0xDC04E3D5, carried->id);
        }
        lbl_803C2CE0[d->state].leave(o, d->next);
        lbl_803C2CE0[d->next].enter(o);
        break;
    }
    }
    return 1;
}
// Message handler of the carrier's state table: attack and spike commands.
extern "C" int fn_80296448(int msg, void* p) {
    Owner* o = (Owner*)p;
    CarrierData* d;

    if (o == 0) {
        return 0;
    }
    if (CarrierInState11(o)) {
        switch (msg) {
        case 0x20EE36:
            if (fn_8016325C(&o->beh) == 4) {
                fn_80162610(o, &o->beh, 0x20EE36);
            } else if (fn_8016325C(&o->beh) == 5) {
                fn_80162610(o, &o->beh, 0xF829DB93);
            }
            break;
        }
        return 1;
    }
    d = (CarrierData*)o->unk134;
    switch (msg) {
    case 0x1B83833F: {
        Owner* carried = d->owner;
        CarrierBehState* bs = (CarrierBehState*)o->state;

        if (bs->unk30 == 2) {
            if (fn_8016325C(&carried->beh) != 0) {
                fn_80162610(carried, &carried->beh, 0x1B83833F);
            }
        } else if (bs->unk30 == 1) {
            switch (fn_8016325C(&o->beh)) {
            case 4:
                d->unk48--;
                if (d->unk48 <= 0) {
                    fn_80162610(o, &o->beh, 0x1B83833F);
                    bs->unk30 = 0;
                    d->next = 7;
                }
                break;
            case 5:
                fn_80162610(o, &o->beh, 0x1B83833F);
                bs->unk30 = 0;
                break;
            }
        }
        lbl_803C2CE0[d->state].leave(o, d->next);
        lbl_803C2CE0[d->next].enter(o);
        break;
    }
    case 0x20EE36:
        if (fn_802A1D04() == 0 && fn_8020B97C(GetPlayer())) {
            return 1;
        }
        if (((CarrierBehState*)o->state)->unk30 == 1) {
            if (fn_8016325C(&o->beh) == 4) {
                fn_80162610(o, &o->beh, 0x20EE36);
                fn_8016F120(lbl_804D3818, &o->place.pos);
            } else if (fn_8016325C(&o->beh) == 5) {
                fn_80162610(o, &o->beh, 0xF829DB93);
            }
        }
        break;
    case 0x46341C3A:
        break;
    }
    return 1;
}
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
// State update: picks the next state from the behaviour mode (1: own animation, 2: the carried host's) and
// times out to state 0.
extern "C" int fn_80296EF4(void* p) {
    CarrierData* d;
    CarrierBehState* bs;
    Owner* carried;
    int dir;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0xC;
    }
    d = (CarrierData*)o->unk134;
    bs = (CarrierBehState*)o->state;
    dir = ZoneClassifyDirection(o, &o->moveDir);
    carried = d->owner;
    fn_80297CDC(o);
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (o->unk26C != 0) {
        return dir + 0xD;
    }
    if (bs->unk30 == 2) {
        if (fn_8016325C(&carried->beh) == 4 || fn_8016325C(&carried->beh) == 5) {
            return 0x11;
        }
    } else if (bs->unk30 == 1) {
        if (fn_8016325C(&o->beh) == 4) {
            return 5;
        }
        if (fn_8016325C(&o->beh) == 5) {
            return 8;
        }
        if (HasCondition(o->conditions, 0x2E)) {
            return 9;
        }
    }
    d->unk2C += o->dt / o->unk91C;
    if (d->unk2C >= 12000.0f) {
        return 0;
    }
    return d->state;
}
// State update: picks the next state from the carried host's behaviour.
extern "C" int fn_80297068(void* p) {
    CarrierData* d;
    Owner* carried;
    CarrierBehState* bs;
    int dir;
    Owner* o = (Owner*)p;
    if (o == 0) {
        return 0xC;
    }
    d = (CarrierData*)o->unk134;
    bs = (CarrierBehState*)o->state;
    carried = d->owner;
    fn_80297CDC(o);
    dir = ZoneClassifyDirection(o, &o->moveDir);
    if (HasCondition(o->conditions, 9)) {
        return 2;
    }
    if (HasCondition(o->conditions, 4) && d->unk38 <= 0.0f) {
        return 1;
    }
    if (bs->unk30 == 2) {
        if (fn_8016325C(&carried->beh) == 4 || fn_8016325C(&carried->beh) == 5) {
            return dir + 0x12;
        }
        if ((fn_8016325C(&carried->beh) == 6 || fn_8016325C(&carried->beh) == 7) &&
            fn_80162610(carried, &carried->beh, 0x968CBE3D) != 0) {
            return dir + 0xD;
        }
    } else if (bs->unk30 == 1) {
        if (fn_8016325C(&o->beh) == 4) {
            return 5;
        }
        if (fn_8016325C(&o->beh) == 5) {
            return 8;
        }
        if (HasCondition(o->conditions, 0x2E)) {
            return 9;
        }
    }
    if (o->unk26C == 0) {
        return 0xC;
    }
    if (d->unk24 != dir) {
        return dir + 0xD;
    }
    d->unk2C = 0.0f;
    return d->state;
}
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
        fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
    fn_80298718((Owner*)p, 0, 0, 1.0f);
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
        fn_80298718((Owner*)p, rand() % n, 0, 1.0f);
    } else {
        fn_80297AFC(p);
    }
    return 1;
}
//@@end
// The carrier's per-frame movement: follows the animation, turns by the steering inputs and keeps the carried
// host's placement.
void fn_80297CDC(void* p) {
    CarrierData* d;
    CarrierBones* bones;
    Owner* o = (Owner*)p;

    d = (CarrierData*)o->unk134;

    if (!CarrierInState11(o)) {
        PlaceF place;
        Vec3 face;
        Vec3 vel;

        fn_800913EC(o->unkD4, o->dt, &vel);
        int frame = ModelAnimate(o->model, (char*)o->nodeF0, 1);

        AnimApply(o->unkD4, (char*)o->nodeF0, frame, o->anim);
        if (!HasCondition(o->conditions, 0xD) && !HasCondition(o->conditions, 0xC)) {
            CarrierInfo* info = (CarrierInfo*)o->info;
            float height;

            float pitchNow = o->rot.x;
            float limit = info->maxPitch;

            o->rot.x = pitchNow < -limit ? -limit : (pitchNow > limit ? limit : pitchNow);
            if (HasCondition(o->conditions, 0xA)) {
                ActorGetMatrix((Mtx34*)&place, (Actor*)o);
                bones = (CarrierBones*)o->nodeF0;
                bones->root.x = 0.0f;
                bones->root.y = 0.0f;
                bones->root.z = 0.0f;
                ModelSetMatrix(o->model, (Mtx34*)&place, (char*)o->nodeF0);
                return;
            }
            if (d->hosted) {
                CarriedData* c = (CarriedData*)d->owner->unk134;
                PlaceF bone;
                Vec3 boneRot;
                Vec3 ownRot;

                bone.pos.x = o->pos.x;
                bone.pos.y = o->pos.y;
                bone.pos.z = o->pos.z;
                BoneGetMatrix((Mtx34*)&bone, (void*)o->nodeF0);
                MtxGetEuler(&boneRot, (Mtx34*)&bone);
                ActorGetMatrix((Mtx34*)&bone, (Actor*)o);
                MtxGetEuler(&ownRot, (Mtx34*)&bone);
                fn_8016D648(&boneRot, &boneRot, &ownRot);
                MtxSetEuler((Mtx34*)&bone, &boneRot);
                PlacementToMatrix((Mtx34*)&c->place, &bone);
            }
            height = fn_800CC2D0(o, 1, &d->unk3C, 0);
            if (height != -999999.0f) {
                o->pos.z = height + ((CarrierBones*)o->nodeF0)->root.z;
            }
            o->place.pos.z = o->pos.z;
            bones = (CarrierBones*)o->nodeF0;
            bones->root.x = 0.0f;
            bones->root.y = 0.0f;
            bones->root.z = 0.0f;
            if (HasCondition(o->conditions, 0)) {
                PlaceF turn;
                float perSecond;

                d->unk5C.x += vel.x;
                d->unk5C.y += vel.y;
                d->unk5C.z += vel.z;
                ActorGetMatrix((Mtx34*)&turn, (Actor*)o);
                fn_800A0168((Mtx34*)&turn, (Mtx34*)&turn);
                fn_800A0030(&vel, (Mtx34*)&turn, &vel);
                o->moveDir.x = vel.x;
                o->moveDir.y = vel.y;
                o->moveDir.z = vel.z;
                o->moveDir.z = 0.0f;
                perSecond = 1000.0f / o->dt;
                o->moveDir.x *= perSecond;
                o->moveDir.y *= perSecond;
                o->moveDir.z *= perSecond;
            } else {
                float yaw = ((CarrierInput*)o->conditions)->yaw;
                float pitch = ((CarrierInput*)o->conditions)->pitch;

                if (yaw > 1.1920929e-7f) {
                    float step = ((CarrierInfo*)o->info)->turnRate * o->dt / 1000.0f;
                    o->rot.z += step < yaw ? step : yaw;
                } else if (yaw < -1.1920929e-7f) {
                    float step = -(((CarrierInfo*)o->info)->turnRate * o->dt / 1000.0f);
                    o->rot.z += step > yaw ? step : yaw;
                }
                if (pitch > 1.1920929e-7f) {
                    float step = ((CarrierInfo*)o->info)->turnRate * o->dt / 1000.0f;
                    o->rot.x += step < pitch ? step : pitch;
                } else if (pitch < -1.1920929e-7f) {
                    float step = -(((CarrierInfo*)o->info)->turnRate * o->dt / 1000.0f);
                    o->rot.x += step > pitch ? step : pitch;
                }
            }
            EulerNormalize(&o->rot, &o->rot);
            if (d->unk24 == 0 && !HasCondition(o->conditions, 0) && !MemFlagIsSet(o->conditions, 4)) {
                float speed = fn_800E1020(&o->moveDir);

                fn_8016D4EC(&o->moveDir, &o->rot);
                fn_800E1098(&o->moveDir, &o->moveDir, speed);
            }
            Vec3Set(&face, o->rot.z, 0.0f, 0.0f);
            EulerNormalize(&face, &face);
            MtxSetEuler((Mtx34*)&place, &face);
            place.pos.x = o->place.pos.x;
            place.pos.y = o->place.pos.y;
            place.pos.z = o->place.pos.z;
            PlacementToMatrix((Mtx34*)o, &place);
            ModelSetMatrix(o->model, (Mtx34*)&place, (char*)o->nodeF0);
        } else if (HasCondition(o->conditions, 0xC)) {
            fn_800CC2D0(o, 1, &d->unk3C, 0);
            if (fn_8008EA9C(o->unkD4, 0)) {
                if (HasCondition(o->conditions, 0xC)) {
                    BoneGetMatrix((Mtx34*)&place, (void*)o->nodeF0);
                    MtxGetEuler(&o->rot, (Mtx34*)&place);
                    PlacementToMatrix((Mtx34*)o, &place);
                    bones = (CarrierBones*)o->nodeF0;
                    o->pos.x = bones->root.x;
                    o->pos.y = bones->root.y;
                    o->pos.z = bones->root.z;
                    bones = (CarrierBones*)o->nodeF0;
                    o->place.pos.x = bones->root.x;
                    o->place.pos.y = bones->root.y;
                    o->place.pos.z = bones->root.z;
                } else {
                    Vec3Set(&face, o->rot.z, 0.0f, 0.0f);
                    EulerNormalize(&face, &face);
                    MtxSetEuler((Mtx34*)&place, &face);
                    place.pos.x = o->place.pos.x;
                    place.pos.y = o->place.pos.y;
                    place.pos.z = o->place.pos.z;
                    PlacementToMatrix((Mtx34*)o, &place);
                }
            }
            ModelSetMatrix(o->model, 0, (char*)o->nodeF0);
        } else {
            PlaceF turn;
            float height;
            float perSecond;

            height = fn_800CC2D0(o, 1, &d->unk3C, 0);
            if (height != -999999.0f) {
                o->pos.z = height + ((CarrierBones*)o->nodeF0)->root.z;
                ((CarrierBones*)o->nodeF0)->root.z = 0.0f;
            }
            o->place.pos.z = o->pos.z;
            bones = (CarrierBones*)o->nodeF0;
            bones->root.x = 0.0f;
            bones->root.y = 0.0f;
            bones->root.z = 0.0f;
            ActorGetMatrix((Mtx34*)&turn, (Actor*)o);
            fn_800A0168((Mtx34*)&turn, (Mtx34*)&turn);
            fn_800A0030(&vel, (Mtx34*)&turn, &vel);
            o->moveDir.x = vel.x;
            o->moveDir.y = vel.y;
            o->moveDir.z = vel.z;
            o->moveDir.z = 0.0f;
            perSecond = 1000.0f / o->dt;
            o->moveDir.x *= perSecond;
            o->moveDir.y *= perSecond;
            o->moveDir.z *= perSecond;
            Vec3Set(&face, o->rot.z, 0.0f, 0.0f);
            EulerNormalize(&face, &face);
            MtxSetEuler((Mtx34*)&place, &face);
            place.pos.x = o->place.pos.x;
            place.pos.y = o->place.pos.y;
            place.pos.z = o->place.pos.z;
            PlacementToMatrix((Mtx34*)o, &place);
            ModelSetMatrix(o->model, (Mtx34*)&place, (char*)o->nodeF0);
        }
    }
}
// Message handler of the state 11 effect actor: keeps the carried host at the carrier.
extern "C" int fn_80298550(Owner* o) {
    CarriedData* c;
    CarrierData* d;

    if (o == 0) {
        return 0;
    }
    if (!CarrierInState11(o)) {
        return 0;
    }
    c = (CarriedData*)o->unk134;
    d = (CarrierData*)c->carrier->unk134;
    if (d->hosted && ExtraGetId((ExtraHolder*)o->trail) == 0) {
        Vec3 v;

        fn_800913EC(o->unkD4, o->dt, &v);
        int frame = ModelAnimate(o->model, (char*)o->nodeF0, 1);
        AnimApply(o->unkD4, (char*)o->nodeF0, frame, o->anim);
        if (d->hosted) {
            o->place = c->place;
        }
        Mtx34 mtx;
        ActorGetMatrix(&mtx, (Actor*)o);
        ModelSetMatrix(o->model, &mtx, (char*)o->nodeF0);
    }
    return 1;
}
// Starts the current state's animation (on the carrier and on the carried host).
void fn_80298718(Owner* o, int a, int flags, float t) {
    CarrierData* d;
    Owner* carried;
    int same;
    int done = 0;
    int carriedDone = 0;

    if (o) {
        CarrierInfo* info;

        d = (CarrierData*)o->unk134;
        carried = d->owner;

        d->unk5C.x = 0.0f;
        d->unk5C.y = 0.0f;
        d->unk5C.z = 0.0f;
        ConditionSetBit(o->conditions, 0xC, 0);
        info = (CarrierInfo*)o->info;
        d->anim = fn_800A1BC8(info->bank, d->hosted ? info->sounds : info->set, lbl_803C2CE0[d->state].anim, a, 0);
        if (fn_8008E7D0(d->anim)) {
            done = 1;
        }
        flags |= 9;
        fn_80090974(o->unkD4, 0, d->anim, t, flags, lbl_803C2CE0[d->state].msg, o);
        d->unk30 = o->pos.z;
        same = d->prevAnim == d->anim;
        if (same) {
            fn_8008F230(o->unkD4, 0, 1, 0.0f);
        } else {
            fn_8008F230(o->unkD4, 0, 1, 100.0f);
        }
        if (d->hosted) {
            if (d->state == 4 && carried->trail != 0) {
                ExtraMsg msg;

                fn_800902F0(carried->unkD4);
                ExtraTrailAttach((ExtraHolder*)carried->trail);
                msg.dt = 1.0f;
                msg.scale = 0.0f;
                msg.type = 0xB9FC42F5;
                Vec3 diff;
                diff.x = carried->pos.x - o->pos.x;
                diff.y = carried->pos.y - o->pos.y;
                diff.z = carried->pos.z - o->pos.z;
                msg.vel.x = (int)diff.x;
                msg.vel.y = (int)diff.y;
                msg.vel.z = (int)diff.z;
                msg.pos.x = (int)carried->pos.x;
                msg.pos.y = (int)carried->pos.y;
                msg.pos.z = (int)carried->pos.z;
                ExtraTrailApply((ExtraHolder*)carried->trail, &msg);
                if (carried->unk5F4) {
                    fn_801D55CC(carried->unk5F4);
                    carried->unk5F4 = 0;
                }
            } else {
                int anim = fn_800A1BC8(((CarrierInfo*)o->info)->bank, ((CarrierInfo*)carried->info)->set,
                                       lbl_803C2CE0[d->state].anim, a, 0);
                if (HasCondition(o->conditions, 0x1C) && fn_8008E7D0(anim)) {
                    carriedDone = 1;
                }
                fn_80090974(carried->unkD4, 0, anim, t, flags, lbl_803C2CE0[d->state].msg, carried);
                if (same) {
                    fn_8008F230(carried->unkD4, 0, 1, 0.0f);
                } else {
                    fn_8008F230(carried->unkD4, 0, 1, 100.0f);
                }
            }
        } else {
            carriedDone = 1;
        }
        if (done && carriedDone) {
            ConditionSetBit(o->conditions, 0x1C, 0);
            ConditionSetBit(o->conditions, 0x1D, 1);
        }
        d->prevAnim = d->anim;
    }
}
extern float lbl_804D3834;   // damage factors of three hit types
extern float lbl_804D3838;
extern float lbl_804D383C;
// The two emitter forces of the hit effect (one 0x58-byte object).
struct CarrierHitForces {
    EmitterForce sparks;    // 0x00
    EmitterForce cloud;     // 0x2C
};
extern CarrierHitForces lbl_804A4514;
extern "C" int fn_800C5210(int to, int msg, void* data);
extern "C" int fn_80084540(int to, int msg, void* data, void* out);
extern "C" void fn_8009F7A8(Mtx34* m, Vec3* dir);
extern "C" void fn_80090390(int fx, int a);
extern "C" void fn_802C2AEC(int* pos, int* vec, void* color, int mgr, int a, int b, int c, float f1,
                            float f2, float f3, float f4);
void* OwnerGetInfo(unsigned long id);
void BoneSetMatrix(void* out, Mtx34* m);

// Stores three components. Inline: retail converts all of a hit position before storing any of it.
static inline void CarrierSetVec(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Starts one of the hit emitters and remembers it. Inline: retail repeats the block once per emitter.
static inline void CarrierStartEmitter(CarrierData* d, EmitterDesc* desc, int time) {
    u32 emitter = EmitterCreate(desc);

    EmitterSetEnabled(emitter, 1);

    CarrierEmitter* e = (CarrierEmitter*)d->emitters->Insert((char*)d->emitters->End(), sizeof(CarrierEmitter));

    e->handle = emitter;
    e->time = time;
}

// Hit handler of the carrier: scales the damage by the hit type, throws the hit particles and takes the health
// off; breaks the armour when the health gets low.
extern "C" int fn_80298A60(Owner* o, ExtraMsg* hit) {
    int result = fn_800C5210(o->id, 0x407, hit);
    if (result != 0) {
        return result;
    }
    int reply;
    result = fn_80084540(o->id, 0x407, hit, &reply);
    if (result != 0) {
        return result;
    }
    if (o == 0) {
        return 0;
    }
    CarrierData* d = (CarrierData*)o->unk134;
    CarrierBehState* b = (CarrierBehState*)o->state;

    hit->handled = 1;
    float damage = hit->value;

    if ((int)((u32)hit->handle >> 24) == 0x13) {
        Owner* source = (Owner*)OwnerGetInfo(hit->handle);
        if (source == 0) {
            return 1;
        }
        u32 kind = *(u32*)source->info;
        if (kind == 0x0D028AC2 || kind == 0x2889735F) {
            return 1;
        }
    }
    switch (hit->type) {
    case 0xC8759B80:
        damage *= lbl_804D3834;
        break;
    case 0x6D57DA0A:
        damage *= lbl_804D3838;
        break;
    case 0xCF0262AA:
        damage *= lbl_804D383C;
        break;
    }
    if (MemFlagIsSet(o->conditions, 0xA)) {
        damage = 0.0f;
    }
    fn_800B20B8(o, hit->handle);
    if (d->hosted) {
        return 1;
    }
    if (!(b->flags & 1) || b->unk28 < 500.0f) {
        return 1;
    }
    if (o->health <= 0.0f) {
        return 1;
    }
    if (d->hosted && o->health <= ((CarrierInfo*)o->info)->maxHealth - 10.0f) {
        HostUpdateBehaviourState(o);
        if (!(b->flags & 1)) {
            b->flags |= 1;
            b->unk28 = 0.0f;
        }
    }
    if (hit->source == 0) {
        hit->source = (Owner*)OwnerGetInfo(hit->handle);
    }

    PlaceF place;
    Vec3 v;
    Owner* source = hit->source;
    Owner* actor = hit->actor;

    int dx = actor->place.pos.x - source->place.pos.x;
    int dy = actor->place.pos.y - source->place.pos.y;
    int dz = actor->place.pos.z - source->place.pos.z;
    v.x = dx;
    v.y = dy;
    v.z = dz;
    fn_8009F7A8((Mtx34*)&place, &v);
    v.x = hit->pos.x;
    v.y = hit->pos.y;
    v.z = hit->pos.z;
    place.pos = v;

    Vec3 ang;
    Mtx34 rot;
    ang.z = 0.0f;
    ang.x = -90.0f;
    ang.y = 0.0f;
    MtxSetEuler(&rot, &ang);
    fn_8009FC6C((Mtx34*)&place, &rot, (Mtx34*)&place);

    EmitterDesc desc;

    CarrierSetVec(&desc.pos, hit->pos.x, hit->pos.y, hit->pos.z);
    BoneSetMatrix(desc.rot, (Mtx34*)&place);
    desc.f1c = 0;
    desc.f20 = 2;
    desc.f24 = -107374176.0f;
    desc.count = 2;
    desc.tex0 = lbl_804A44F8[1];
    desc.alpha0 = 0xFE;
    desc.tex1 = lbl_804A44F8[2];
    desc.alpha1 = 0xFE;
    desc.f6c = 11.8f;
    desc.f70 = 11.8f;
    desc.f74 = 5.0f;
    desc.f78 = 15.0f;
    desc.f7c = 100;
    desc.f80 = 25.0f;
    desc.f84 = 1.0f;
    desc.f88 = 0x10;
    desc.f8c = 0.0f;
    desc.f90 = 0.5f;
    desc.f94 = 837.0f;
    desc.f98 = 1;
    desc.f9c = 1;
    CarrierSetVec(&desc.pos, hit->pos.x, hit->pos.y, hit->pos.z);
    BoneSetMatrix(&lbl_804A4514.sparks.f0c, (Mtx34*)&place);
    lbl_804A4514.sparks.f1c = 0;
    lbl_804A4514.sparks.f20 = 2.0f;
    lbl_804A4514.sparks.f24 = 0.0f;
    desc.force = &lbl_804A4514.sparks;
    desc.fa4 = 0;
    desc.fac = 1.0f;
    desc.fb0 = 0.0f;
    desc.fb4 = 0.233f;
    desc.fb8 = 0.0f;
    desc.fbc = 1.0f;
    desc.fc0 = 0.0f;
    desc.fc4 = 0.0f;
    desc.fc8 = 0.55f;
    desc.color[0] = 0xD6;
    desc.color[1] = 0xE4;
    desc.color[2] = 0x99;
    desc.color[3] = 0xFF;
    desc.color[4] = 0xD6;
    desc.color[5] = 0xE4;
    desc.color[6] = 0x99;
    desc.color[7] = 0xFF;
    desc.fd4 = -1;
    desc.fd8 = -1;
    desc.fdc = 0;
    desc.fe0 = 0;
    desc.fe4 = 0;
    CarrierStartEmitter(d, &desc, 0x190);

    CarrierSetVec(&desc.pos, hit->pos.x, hit->pos.y, hit->pos.z);
    BoneSetMatrix(desc.rot, (Mtx34*)&place);
    desc.f1c = 0;
    desc.f20 = 2;
    desc.f24 = -107374176.0f;
    desc.count = 1;
    desc.tex0 = lbl_804A44F8[0];
    desc.alpha0 = 0xFE;
    desc.f6c = 4.838f;
    desc.f70 = 5.379f;
    desc.f74 = 0.0f;
    desc.f78 = 0.5f;
    desc.f7c = 1;
    desc.f80 = 45.0f;
    desc.f84 = 1.0f;
    desc.f88 = 0x10;
    desc.f8c = 0.0f;
    desc.f90 = 0.167f;
    desc.f94 = 837.0f;
    desc.f98 = 0;
    desc.f9c = 0;
    desc.fa4 = 0;
    desc.fac = 1.0f;
    desc.fb0 = 0.0f;
    desc.fb4 = 0.167f;
    desc.fb8 = 0.0f;
    desc.fbc = 0.0f;
    desc.fc0 = 0.0f;
    desc.fc4 = 0.0f;
    desc.fc8 = 0.1f;
    desc.color[0] = 0xD6;
    desc.color[1] = 0xE4;
    desc.color[2] = 0x99;
    desc.color[3] = 0xFF;
    desc.color[4] = 0xD6;
    desc.color[5] = 0xE4;
    desc.color[6] = 0x99;
    desc.color[7] = 0xFF;
    desc.fd4 = -1;
    desc.fd8 = -1;
    desc.fdc = 0;
    desc.fe0 = 0;
    desc.fe4 = 0;
    CarrierStartEmitter(d, &desc, 0x64);

    CarrierSetVec(&desc.pos, hit->pos.x, hit->pos.y, hit->pos.z);
    BoneSetMatrix(desc.rot, (Mtx34*)&place);
    desc.f1c = 0;
    desc.f20 = 2;
    desc.f24 = -107374176.0f;
    desc.count = 3;
    desc.tex0 = lbl_804A44F8[3];
    desc.alpha0 = 0xFE;
    desc.tex1 = lbl_804A44F8[4];
    desc.alpha1 = 0xFE;
    desc.tex2 = lbl_804A44F8[5];
    desc.alpha2 = 0xFE;
    desc.f6c = 11.8f;
    desc.f70 = 11.8f;
    desc.f74 = 11.3f;
    desc.f78 = 20.0f;
    desc.f7c = 6;
    desc.f80 = 4.0f;
    desc.f84 = 1.0f;
    desc.f88 = 0x10;
    desc.f8c = 0.0f;
    desc.f90 = 1.0f;
    desc.f94 = 837.0f;
    desc.f98 = 1;
    desc.f9c = 1;
    CarrierSetVec(&lbl_804A4514.cloud.pos, hit->pos.x, hit->pos.y, hit->pos.z);
    // Turns the first emitter's force again, not the second's (retail does the same).
    BoneSetMatrix(&lbl_804A4514.sparks.f0c, (Mtx34*)&place);
    lbl_804A4514.cloud.f1c = 0;
    lbl_804A4514.cloud.f20 = 2.0f;
    lbl_804A4514.cloud.f24 = 0.0f;
    desc.force = &lbl_804A4514.cloud;
    desc.fa4 = 0;
    desc.fac = 0.0f;
    desc.fb0 = 0.0f;
    desc.fb4 = 0.0f;
    desc.fb8 = 0.0f;
    desc.fbc = 0.0f;
    desc.fc0 = 0.0f;
    desc.fc4 = 0.0f;
    desc.fc8 = 0.333f;
    desc.color[0] = 0xD6;
    desc.color[1] = 0xE4;
    desc.color[2] = 0x99;
    desc.color[3] = 0xFF;
    desc.color[4] = 0xD6;
    desc.color[5] = 0xE4;
    desc.color[6] = 0x99;
    desc.color[7] = 0xFF;
    desc.fd4 = -1;
    desc.fd8 = -1;
    desc.fdc = 0;
    desc.fe0 = 0;
    desc.fe4 = 0;
    CarrierStartEmitter(d, &desc, 0x2BC);

    u8 color[4];
    color[0] = 0x18;
    color[1] = 0x11;
    color[2] = 0xB0;
    color[3] = 0xFF;
    fn_802C2AEC(&hit->pos.x, &hit->dir.x, color, lbl_804D5708, 0xFF, 0x32, 1, 500.0f, 800.0f, 300.0f, 15.0f);

    if (!(b->flags & 1) && o->health <= ((CarrierInfo*)o->info)->maxHealth - 10.0f) {
        b->flags |= 1;
        b->unk28 = 0.0f;
    }
    o->health -= damage;
    o->unk214 = hit->bone;
    o->health = Min(o->health, ((CarrierInfo*)o->info)->maxHealth);
    if (o->health <= 0.0f) {
        if (HasCondition(o->conditions, 0xC)) {
            ConditionSetBit(o->conditions, 0xC, 0);
            fn_80090390(o->unkD4, 0);
        }
        ConditionSetBit(o->conditions, 9, 1);
        hit->handled = 0;
    } else {
        ConditionSetBit(o->conditions, 4, 1);
    }
    if (hit->type != 0x6CA5F172) {
        fn_800B20B8(o, hit->handle);
    }
    return 1;
}

// Hit handler of the carried host: damages the carrier.
extern "C" int fn_80299588(Owner* o, ExtraMsg* hit) {
    Owner* carrier;
    CarrierData* d;
    float damage;

    if (o == 0) {
        return 0;
    }
    carrier = ((CarriedData*)o->unk134)->carrier;
    d = (CarrierData*)carrier->unk134;
    hit->handled = 1;
    if (!d->hosted) {
        return 1;
    }
    fn_800B20B8(carrier, hit->handle);
    switch (hit->type) {
    case 0xB9FC42F5:
    case 0x75715902:
        damage = hit->value * 0.25f;
        break;
    default:
        damage = 0.0f;
        break;
    }
    if (o->health <= 0.0f) {
        return 1;
    }
    SpawnEffectParticleTinted(&hit->pos.x, &hit->dir.x);
    if (damage > 0.0f) {
        o->health -= damage;
        o->unk214 = hit->bone;
        if (o->health <= 0.0f) {
            if (d->list->Count() == 0) {
                fn_80294564(d, o);
            }
            HostUpdateBehaviourState(((CarriedData*)o->unk134)->carrier);
            CarrierSend41D(o->id);
        }
        if (hit->type != 0x6CA5F172) {
            fn_800B20B8(o, hit->handle);
        }
        CarrierSend41D(o->id);
    }
    return 1;
}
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

// Leaves the current state, takes the requested one and enters it. Inlined three times into fn_80299994
// (retail repeats the whole block in each case).
static inline void CarrierBehApply(Owner* o, CarrierBehData* d) {
    if (gCarrierBehStates[d->state].exit) {
        gCarrierBehStates[d->state].exit(o, &o->beh);
    }
    d->state = d->next;
    o->beh.state = d->next;
    if (o->beh.callback) {
        o->beh.callback(o, &o->beh, d->unk8);
    }
    if (gCarrierBehStates[d->state].enter) {
        gCarrierBehStates[d->state].enter(o, &o->beh);
    }
}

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
// Command handler of the sub-behaviour.
extern "C" int fn_80299994(void* owner, void* beh, int msg) {
    Beh* b = (Beh*)beh;
    Owner* o;
    CarrierBehData* d;

    if (!b) {
        return 0;
    }
    d = (CarrierBehData*)b->data;
    o = (Owner*)owner;
    switch (msg) {
    case 1:
        d->next = 4;
        d->unk8 = 1;
        if (d->state == 0) {
            CarrierBehApply(o, d);
        }
        break;
    case 2:
        d->next = 5;
        d->unk8 = 2;
        if (d->state == 0) {
            CarrierBehApply(o, d);
        }
        break;
    case 0x1B83833F: {
        char buf[96];

        Fn80161FF4(o, buf, 0.0f);
        Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), buf, 0.0f);
        Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), buf, 0.0f);
        CarrierBehApply(o, d);
        break;
    }
    case 0x20EE36: {
        char buf[96];

        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x20EE36, OwnerId(o), 0) == 0x04A3E183) {
            if (!Fn80161FF4(o, buf, 0.0f)) {
                return 0;
            }
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x20EE36, OwnerId(o), buf, 0.0f);
        }
        break;
    }
    case 0xF829DB93: {
        char buf[96];

        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), 0) == 0x04A3E183) {
            if (!Fn80161FF4(o, buf, 0.0f)) {
                return 0;
            }
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), buf, 0.0f);
        }
        break;
    }
    }
    return 1;
}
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
