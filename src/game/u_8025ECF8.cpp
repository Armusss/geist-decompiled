// u_8025ECF8.cpp: shell crab enemy ("ShellCrab", 0x8025ECF8-0x802665A8).
// An armoured crab with a roll attack, a melee claw, a laser and a roar, driven by a table of
// 0x31 states (enter / leave / update / event per state).  The per-actor block (VAlloc'd,
// 0xBC bytes) holds the current and requested state, two animation handles, a damage flag
// word, a voice-effect handle and the timers the update functions advance.
// Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"

typedef unsigned long u32;
typedef unsigned char u8;

// One ghost or host action (as in u_80140A30.cpp and u_80142E88.cpp).
struct ActionDef {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

// From a shared header: the ghost and host actions (not referenced by this file).
ActionDef lbl_803BFA68[9] = {  // 0x803BFA68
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

// The two sets of blend weights of the three spit animations (slots 2-4), and the same weights divided by their
// fade-in times (lbl_804D36C8 / lbl_804D36CC, see ShellTablesInit): the blend speed per second.
Vec3 gSpitWeightsA = { 0.2f, 0.3f, 1.0f };  // 0x803BFB40
Vec3 gSpitWeightsB = { 0.8f, 0.8f, 1.0f };  // 0x803BFB4C
Vec3 gSpitRatesA = { 0.0f, 0.0f, 0.0f };    // 0x803BFB58
Vec3 gSpitRatesB = { 0.0f, 0.0f, 0.0f };    // 0x803BFB64

// Root bone: the translation column of its matrix lives at 0x10.
struct Bone {
    char pad0[0x10];
    Vec3 pos;
};

// Growable character buffer (code at 0x8028B1E4-0x8028C5xx).
class Buffer {
public:
    Buffer();                                  // 0x8028BA9C
    virtual ~Buffer();                         // 0x8028B9C0
    virtual void Release(char* p);

    char* mData;
    int mLength;
    int mUnk0C;
    int mOwned;
    char* Erase(char* pos, int size);  // 0x8028B35C
    char* Insert(char* pos, int size); // 0x8028B3BC
    void Free();                       // 0x8028B960
};

void* VAlloc(int size);                                         // 0x8009DA68
void VFree(void* p);                                            // 0x8009DA3C

// Name buffer of the crab: two stacked classes, each with its own vtable (0x803C0060 / 0x803C0080).
class String : public Buffer {
public:
    String();                                  // 0x8028C500
    String(const char* s);                     // 0x8028C400
    virtual ~String() {}
};

String operator+(const String& a, const String& b); // 0x800225C8

class ShellNameBase : public Buffer {
public:
    ShellNameBase() {}
    virtual ~ShellNameBase() { Free(); }
    static void* operator new(unsigned long n) { return VAlloc(n); }
    static void operator delete(void* p) { VFree(p); }
};

class ShellName : public ShellNameBase {
public:
    ShellName() {}
    virtual ~ShellName() {}
};

struct Actor;

// Per-actor state block (VAlloc'd, 0xBC bytes).
struct ShellBeh {
    int owner;          // 0x00
    int animA;          // 0x04
    int animB;          // 0x08
    int animC;          // 0x0C
    int animD;          // 0x10
    int animE;          // 0x14
    char pad18[0x28 - 0x18];
    float blend[3];     // 0x28
    float* rate;        // 0x34
    float* ceil;        // 0x38
    int i3C;            // 0x3C
    int i40;            // 0x40
    int state;          // 0x44
    int next;           // 0x48
    u32 hash4C;         // 0x4C
    int i50;            // 0x50
    int i54;            // 0x54
    int i58;            // 0x58
    float f5C;          // 0x5C
    float f60;          // 0x60
    u32 flags;          // 0x64: 2 = hurt, 4 = airborne, 8 = turning done
    int fx;             // 0x68
    float f6C;          // 0x6C
    float f70;          // 0x70
    float timer;        // 0x74
    float limit;        // 0x78
    int i7C;            // 0x7C
    float f80;          // 0x80
    float f84;          // 0x84
    float f88;          // 0x88
    float f8C;          // 0x8C
    int i90;            // 0x90
    float f94;          // 0x94
    float f98;          // 0x98
    float ground;       // 0x9C: last ground height
    ShellName* name;   // 0xA0
    float fA4;          // 0xA4
    float posX;         // 0xA8
    float posY;         // 0xAC
    float posZ;         // 0xB0
    float dist;         // 0xB4
    float fB8;          // 0xB8
};

// The shell crab's per-type definition data (at actor+0xC4).
struct ShellData {
    char pad0[0x14];
    int i14;            // 0x14
    char pad18[4];
    int i1C;            // 0x1C
    char pad20[0x10];
    int i30;            // 0x30
    char pad34[0x8C];
    float turnRate;     // 0xC0
};

// Second per-type block (at actor+0xC8).
struct ShellData2 {
    char pad0[0x18];
    float f18;          // 0x18
    float f1C;          // 0x1C
    char pad20[0x0C];
    float heading;      // 0x2C
};

struct Actor {
    char pad00[0x24];
    int i24;            // 0x24
    int i28;            // 0x28
    int i2C;            // 0x2C
    char pad30[8];
    int handle;         // 0x38
    char pad3C[4];
    void* ptr40;        // 0x40
    char pad44[0x40];
    Vec3 eye;           // 0x84
    char pad90[0x34];
    ShellData* data;    // 0xC4
    ShellData2* data2;  // 0xC8
    int model;          // 0xCC
    int boneCount;      // 0xD0
    int anim;           // 0xD4
    char padD8[0x18];
    Bone* bones;        // 0xF0
    char padF4[0x14];
    int unk108;         // 0x108
    char pad10C[4];
    int (*cb110)(Actor*);       // 0x110
    char pad114[4];
    void (*cb118)(void);        // 0x118
    char pad11C[0x18];
    ShellBeh* beh;      // 0x134
    float dt;           // 0x138
    char pad13C[0x104];
    float f240;         // 0x240
    float f244;         // 0x244
    float f248;         // 0x248
    Vec3 euler;         // 0x24C
    float f258;         // 0x258: aim angle
    float f25C;         // 0x25C: aim speed
    char pad260[0x10];
    char conditions[0xC];   // 0x270
    float f27C;         // 0x27C
    char pad280[4];
    float f284;         // 0x284
    char pad288[0x2B0 - 0x288];
    float f2B0;         // 0x2B0
    char pad2B4[0x5F4 - 0x2B4];
    void* h5F4;         // 0x5F4: effect
    char pad5F8[0x658 - 0x5F8];
    char zones[0x894 - 0x658];  // 0x658: ZoneList
    char animState[0x70];   // 0x894
    float f904;         // 0x904
};

// One entry of the state dispatch table (0x18 bytes).
struct ShellState {
    u32 type;                                   // 0x00
    int (*enter)(Actor* a);                     // 0x04
    int (*setState)(Actor* a, int state);       // 0x08
    int (*update)(Actor* a);                    // 0x0C
    int (*event)(int msg, Actor* a);            // 0x10
    const char* name;                           // 0x14
};

// Hit message (0x407) payload.
struct HitInfo {
    int unk00[2];
    int source;         // 0x08
    float force;        // 0x0C
    char pad10[0x14 - 0x10];
    u32 key;            // 0x14
    int pos[3];         // 0x18
    int dir[3];         // 0x24
    int back[3];        // 0x30
    char pad3C[0x4C - 0x3C];
    float f4C;          // 0x4C
    float f50;          // 0x50
    char pad54[0x5C - 0x54];
};

// Message 0xC14 payload (effect trigger).
struct FxMsg {
    int unk0;
    int a;
    int id;
    u32 key;
};

// Mangled C++ callees.
int ModelAnimate(int model, char* bones, int a);               // 0x8003AA9C
void BoneGetMatrix(Mtx34* m, void* bone);                       // 0x800A0EF0
void MtxGetEuler(Vec3* rot, const Mtx34* m);                          // 0x8009FB94
void PlacementToMatrix(Mtx34* m, const PlaceF* p);                    // 0x8009EF04
void ActorAim(int* out, const Actor* a, int n);                       // 0x8009F700
void FollowSetTargetVec(void* follow, Vec3* v);                 // 0x800A78E4
int HasCondition(void* conditions, int which);                  // 0x800A7AC4
int ConditionSetBit(void* cond, int bit, int set);              // 0x800A7A54
int ConditionUpdateBit(void* cond, int bit, int set);           // 0x800A7B08
int MemFlagIsSet(void* flags, int bit);                         // 0x800A7B78
void* VAlloc(int size);                                         // 0x8009DA68
void VFree(void* p);                                            // 0x8009DA3C
u32 AssetFind(u32 table, u32 key);                              // 0x8007EB34
int FxFind(const char* name);                                   // 0x80170834
int ActorPlayAnim(int actor, u32 anim, int arg);
void ActorGetMatrix(Mtx34* m, const Actor* a);                         // 0x8009ED70                // 0x800C5654
void FontRelease(int id);                                       // 0x8007EEA4
int ActorCount(void);                                           // 0x80049930
struct ShellPlayer;
ShellPlayer* ActorGet(int index);                               // 0x802A2024
struct ZoneList;
typedef int (*ZoneWalkFn)(u32, u32, float, int);
void ZoneWalkNodes(ZoneList* list, ZoneWalkFn fn, int arg);     // 0x800D1534
int AnimBankGetSetCount(int bank, int set, int type);           // 0x800A1AC4
void Vec3Set(Vec3* v, float x, float y, float z);               // 0x8016D67C
void EulerNormalize(Vec3* out, Vec3* in);                       // 0x8016D55C
void MtxSetEuler(Mtx34* m, const Vec3* rot);                          // 0x8009FAC0
void ModelSetMatrix(int model, Mtx34* m, char* bones);          // 0x8003A66C
void AnimApply(int anim, char* bones, int a, int count);        // 0x8008F630
void Fn8008E33C(int anim, int slot, float f);                   // 0x8008E33C
void Fn800910FC(int anim, int slot, float f);                   // 0x800910FC
void SplineHermiteEval(float t, Vec3* p0, Vec3* t0, Vec3* p1, Vec3* t1, Vec3* out);  // 0x80100EB0

extern "C" {
int SendMsg(int to, int msg, void* data);
int rand(void);
float __fabsf(float f);
inline float fabsf(float x) { return __fabsf(x); }
float fn_800CC2D0(Actor* a, int b, int c, int d);
float fn_800E1020(Vec3* v);
void fn_8016D440(Vec3* angles, Vec3* v);
int fn_8016325C(void* anim);
int fn_8016F120(int fx, int* pos);
void fn_8016EEF4(int fx);
void fn_801D55CC(void* effect);
void fn_8008DE4C(int anim, int slot, int a, int b);
void fn_80090138(int anim);
void fn_8008F4F0(int anim, int a, float f);
void fn_80090974(int anim, int a, int h, float f, int b, void* fn, void* arg);
int fn_800A1BC8(int a, int b, u32 type, int c, int d);
void fn_800CDD10(void);
void fn_8016D864(void* out, void* in);
int fn_80018674(void* a, void* b, void* c, void* d);
void fn_800E0CB8(int* in, int* out);
void* memset(void* p, int c, unsigned long n);
float fn_8008E5CC(int anim, int slot);
int fn_8008E964(int anim);
void fn_8008F230(int anim, int slot, int b, float f);
int fn_8008DCDC(int anim, int slot, int b, int c);
void fn_800913EC(int anim, Vec3* move, float dt);
void fn_800A0168(Mtx34* out, Mtx34* in);
void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
float fn_800A1394(float deg);
int fn_8008E7D0(int anim);
void fn_8009F7A8(Mtx34* out, Vec3* v);
void fn_800A025C(Vec3* out, Mtx34* m, int col);
float fn_800A109C(float x);
void fn_800C5E00(int view, int a, int b, int c, int d);
void fn_800E1098(float limit, Vec3* out, Vec3* in);
int fn_800E1C04(int chan, int mode, int time, int a, int b, int c, int d);
void fn_8016D4EC(Vec3* out, Vec3* angles);
void fn_8016EDD8(int fx, int* pos);
void fn_8008F378(int anim);
void fn_8008F4E8(int anim, int slot);
void fn_8008F4EC(int anim, int slot);
void fn_8028B2D4(void);
}

extern int lbl_804D3740;
extern int lbl_804D3744;
extern int lbl_804D3748;
extern int lbl_804D374C;
extern int lbl_804D3750;
extern int lbl_804D3754;
extern int lbl_804D3758;
extern float lbl_804D36E4;
extern float lbl_804D36E8;
extern int lbl_804D54FC;
extern ShellState lbl_803BFB70[];
extern u32 lbl_803C0008[10];
extern u32 lbl_804A2A00[10];
extern u32 lbl_804D3760;
extern u32 lbl_804D3764;
extern u32 lbl_804D3768;
int ShellCrabMsg(int msg, int* data);
int ShellCrabUpdate(Actor* a);

int ShellRollDustStart(Actor* a, Vec3* euler);
// The 0x411/0x412 query: where the node named `asset` is.
struct BoneQuery {
    int unk0;
    u32 asset;
    char pad8[0x2C];
    IVec3 pos;          // 0x34
};

// Message 0xC07: launches one of the pooled projectiles.
struct SpitMsg {
    int unk0;
    int unk4;
    int unk8[2];
    IVec3 pos;          // 0x10
    int unk1C[3];
};

// Message 0x400 reply.
struct SpitReply {
    void* obj;
    int unk4[7];
};

// The fields of the target character that the aim leads by.
struct ShellTarget {
    char pad0[0x650];
    Vec3 dir;           // 0x650
    float speed;        // 0x65c
};

// Small float helpers. Retail repeats each of these blocks in fn_80261480, fn_80261D58 and fn_80264D5C, with the
// chosen bound loaded into the result register first.
inline float FMin(float a, float b) { return a < b ? a : b; }
inline float FMax(float a, float b) { return a > b ? a : b; }
inline float FSign(float v) { return v < 0.0f ? -1.0f : 1.0f; }
// The same in statement form: retail tests v in place, and loads both bounds before the first test.
inline float FLimit(float v, float lo, float hi) {
    if (v < lo) {
        v = lo;
    } else if (v > hi) {
        v = hi;
    }
    return v;
}
// Evidence: fn_80265ACC converts the clamped argument in the stack slot below the one of the result.
inline int IClamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float FClamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// A player, as the ground shake reads it.
struct ShellPlayer {
    char pad0[0x248];
    int view;           // 0x248
    char pad24C[0x58C - 0x24C];
    int rumble;         // 0x58C
    char pad590[0x67C - 0x590];
    Vec3 eye;           // 0x67C
};

extern float lbl_804D36D0;  // smallest and largest rolling distance
extern float lbl_804D36D4;
extern float lbl_804D3708;  // fn_800C5E00 arguments, far and near
extern float lbl_804D370C;
extern float lbl_804D5500;
extern float lbl_804D3710;
extern float lbl_804D3714;  // rumble arguments, far and near
extern float lbl_804D3718;
extern float lbl_804D371C;
extern float lbl_804D3720;
extern float lbl_804D3724;
extern float lbl_804D3728;
extern float lbl_804D5504;  // full strength distance
extern float lbl_804D372C;  // zero strength distance

inline float FLerp(float a, float b, float t) { return t * (b - a) + a; }

// Shakes and rumbles every player near the rolling crab.  The same loop stands in fn_80261480 and fn_80261D58.
inline void ShellShakePlayers(Actor* a) {
    for (int i = 0; i < ActorCount(); i++) {
        ShellPlayer* p = ActorGet(i);
        Vec3 d;

        d.x = p->eye.x - a->eye.x;
        d.y = p->eye.y - a->eye.y;
        d.z = p->eye.z - a->eye.z;
        float t = 1.0f - (fn_800E1020(&d) - lbl_804D5504) / (lbl_804D372C - lbl_804D5504);
        t = FLimit(t, 0.0f, 1.0f);
        if (t > 0.0f) {
            fn_800C5E00(p->view, 1, (int)FLerp(lbl_804D3708, lbl_804D370C, t),
                        (int)FLerp(lbl_804D5500, lbl_804D3710, t), 0);
            int time = (int)FLerp(lbl_804D3714, lbl_804D3718, t);
            int low = (int)FLerp(lbl_804D371C, lbl_804D3720, t);
            int high = (int)FLerp(lbl_804D3724, lbl_804D3728, t);
            fn_800E1C04(p->rumble, 3, time, low, low, high, high);
        }
    }
}

inline void VecCross(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

inline float VecDot(const Vec3* a, const Vec3* b) { return a->x * b->x + a->y * b->y + a->z * b->z; }

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches: retail does the length math with ps_rsqrte/ps_res here.
inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// Speeds *speed up towards a target `diff` away, or brakes once the stopping distance is reached (the same block
// stands in fn_80261480, fn_80261D58 and fn_80264D5C).
inline void SpeedApproach(Actor* a, float* speed, float diff, float accel, float limit) {
    if (fabsf(diff) > 0.5f * fabsf(*speed * *speed) / accel) {
        *speed += 0.001f * (a->dt * (accel * FSign(diff)));
    } else if (*speed > 1.1920929e-07f) {
        *speed = FMax(0.0f, *speed - 0.001f * (accel * a->dt));
    } else if (*speed < 1.1920929e-07f) {
        *speed = FMin(0.0f, *speed + 0.001f * (accel * a->dt));
    } else {
        *speed = 0.0f;
    }
    *speed = FClamp(*speed, -limit, limit);
}

struct Owner;
struct Beh;
void* FollowGetTargetObj(void* conditions);
void FollowSetTargetObj(void* conditions, void* target);
void BehUpdate(Owner* o, Beh* b);
extern "C" {
void fn_80162610(Actor* a, void* anim, u32 msg);
void fn_800E0E9C(IVec3* out, IVec3* in, int length);
void fn_800E1098(float limit, Vec3* out, Vec3* in);
void fn_80122108(int a, int b, Vec3* pos, u32 hash, int c, float d, float e, float f, float g, float h, float i,
                 float j);
}
extern int lbl_804D3738;
extern int lbl_804D375C;
extern float lbl_804D36D8;
extern float lbl_804D36DC;
extern float lbl_804D36EC;
extern float lbl_804D36F4;
extern float lbl_804D36F8;
extern float lbl_804D36FC;
extern float lbl_804D3700;
extern float lbl_804D3704;
extern float lbl_804D3730;
extern float lbl_804D373C;
extern float lbl_804D54F8;

// rand() scaled to 0..1.
static inline float RandUnit() {
    return (float)rand() / 32767.0f;
}

// 0x802600AC: animation events of the crab's spit attack (with the landing effects).
extern "C" int fn_802600AC(int msg_, void* aArg) {
    Actor* a = (Actor*)aArg;
    ShellBeh* b = a->beh;

    switch (msg_) {
    case 0x1B83833F:
        lbl_803BFB70[b->state].setState(a, b->next);
        lbl_803BFB70[b->next].enter(a);
        if (fn_8016325C(a->animState) != 0) {
            fn_80162610(a, a->animState, 0x1B83833F);
        }
        break;
    case 0x45D9554: {
        BoneQuery query;
        Vec3 pos;

        query.asset = AssetFind(0xF1754BF2, 0x751D9886);
        SendMsg(a->handle, 0x411, &query);
        pos.x = (float)query.pos.x;
        pos.y = (float)query.pos.y;
        pos.z = (float)query.pos.z;
        fn_80122108(0, a->handle, &pos, 0xB87F5DC2, a->handle, 2000.0f, 2000.0f, 500.0f, 500.0f, 0.75f, 0.4f, 500.0f);
        query.asset = AssetFind(0xF1754BF2, 0x751D98C2);
        SendMsg(a->handle, 0x411, &query);
        pos.x = (float)query.pos.x;
        pos.y = (float)query.pos.y;
        pos.z = (float)query.pos.z;
        fn_80122108(0, a->handle, &pos, 0xB87F5DC2, a->handle, 2000.0f, 2000.0f, 500.0f, 500.0f, 0.75f, 0.4f, 500.0f);
        fn_8016F120(lbl_804D3750, &a->i24);
        break;
    }
    case 0x20EE36:
    case (int)0xF829DB93:
        if (HasCondition(a->conditions, 0x39) != 0) {
            return 1;
        }
        if (fn_8016325C(a->animState) == 4) {
            fn_80162610(a, a->animState, 0x20EE36);
            if (b->fx == -1) {
                b->fx = fn_8016F120(lbl_804D3758, &a->i24);
            }
        } else if (fn_8016325C(a->animState) == 5) {
            if (lbl_804D375C == 1) {
                fn_80162610(a, a->animState, 0xF829DB93);
                break;
            }
            {
                SpitMsg msg;
                BoneQuery query;
                SpitReply reply;
                Vec3 side;

                msg.unk4 = 1;

                Vec3 up = { 0.0f, 0.0f, 1.0f };
                IVec3 start;
                Vec3 lead;
                Actor* target = (Actor*)FollowGetTargetObj(a->conditions);

                int i;
                if (target == 0) {
                    return 1;
                }

                int step = (lbl_804D375C - 1) * lbl_804D3738;
                IVec3 at;
                float fx, fy, fz;

                query.asset = AssetFind(0xF1754BF2, 0x21C5E0);
                if (SendMsg(target->handle, 0x412, &query) != 0) {
                    at.x = query.pos.x;
                    at.y = query.pos.y;
                    at.z = query.pos.z;
                    fx = (float)at.x;
                    fy = (float)at.y;
                    fz = (float)at.z;
                } else {
                    at.x = target->i24;
                    at.y = target->i28;
                    at.z = target->i2C;
                    fx = (float)at.x;
                    fy = (float)at.y;
                    fz = (float)at.z;
                }
                if (RandUnit() < lbl_804D373C && (int)((u32)target->handle >> 24) == 2) {
                    fn_800E1098(((ShellTarget*)target)->speed * lbl_804D36DC, &lead, &((ShellTarget*)target)->dir);
                    fx += lead.x;
                    fy += lead.y;
                    fz += lead.z;
                    at.x = (int)fx;
                    at.y = (int)fy;
                    at.z = (int)fz;
                }
                fx -= a->eye.x;
                fy -= a->eye.y;
                fz -= a->eye.z;

                side.x = up.y * fz - up.z * fy;
                side.y = up.z * fx - up.x * fz;
                side.z = up.x * fy - up.y * fx;
                fn_800E1098(128.0f, &side, &side);

                start.x = (int)side.x;
                start.y = (int)side.y;
                start.z = (int)side.z;
                fn_800E0E9C(&start, &start, -step / 2);
                at.x += start.x;
                at.y += start.y;
                at.z += start.z;
                for (i = 0; i < lbl_804D375C && i < 10; i++) {
                    IVec3 off;

                    off.x = (int)side.x;
                    off.y = (int)side.y;
                    off.z = (int)side.z;
                    fn_800E0E9C(&off, &off, i * step / (lbl_804D375C - 1));
                    msg.pos.x = off.x + at.x;
                    msg.pos.y = off.y + at.y;
                    msg.pos.z = off.z + at.z;
                    SendMsg(lbl_804A2A00[i], 0xC07, &msg);
                    SendMsg(lbl_804A2A00[i], 0x400, &reply);
                    if (reply.obj != 0) {
                        FollowSetTargetObj(a->conditions, reply.obj);
                        BehUpdate((Owner*)a, (Beh*)a->animState);
                        fn_80162610(a, a->animState, 0x7EB0F3EF);
                    }
                }
                FollowSetTargetObj(a->conditions, target);
                BehUpdate((Owner*)a, (Beh*)a->animState);
            }
        }
        break;
    }
    return 1;
}

// 0x80260788: animation events of the crab's spit attack.
extern "C" int fn_80260788(int msg_, void* aArg) {
    Actor* a = (Actor*)aArg;

    switch (msg_) {
    case 0x1B83833F:
        if (fn_8016325C(a->animState) != 0) {
            fn_80162610(a, a->animState, 0x1B83833F);
        }
        break;
    case 0x20EE36:
    case (int)0xF829DB93:
        if (HasCondition(a->conditions, 0x39) != 0) {
            return 1;
        }
        if (fn_8016325C(a->animState) == 4) {
            fn_80162610(a, a->animState, 0x20EE36);
        } else if (fn_8016325C(a->animState) == 5) {
            if (lbl_804D375C == 1) {
                fn_80162610(a, a->animState, 0xF829DB93);
                break;
            }
            {
                SpitMsg msg;
                BoneQuery query;
                SpitReply reply;
                Vec3 side;

                msg.unk4 = 1;

                Vec3 up = { 0.0f, 0.0f, 1.0f };
                IVec3 start;
                Vec3 lead;
                Actor* target = (Actor*)FollowGetTargetObj(a->conditions);

                int i;
                if (target == 0) {
                    return 1;
                }

                int step = (lbl_804D375C - 1) * lbl_804D3738;
                IVec3 at;
                float fx, fy, fz;

                query.asset = AssetFind(0xF1754BF2, 0x21C5E0);
                if (SendMsg(target->handle, 0x412, &query) != 0) {
                    at.x = query.pos.x;
                    at.y = query.pos.y;
                    at.z = query.pos.z;
                    fx = (float)at.x;
                    fy = (float)at.y;
                    fz = (float)at.z;
                } else {
                    at.x = target->i24;
                    at.y = target->i28;
                    at.z = target->i2C;
                    fx = (float)at.x;
                    fy = (float)at.y;
                    fz = (float)at.z;
                }
                if (RandUnit() < lbl_804D373C && (int)((u32)target->handle >> 24) == 2) {
                    fn_800E1098(((ShellTarget*)target)->speed * lbl_804D36DC, &lead, &((ShellTarget*)target)->dir);
                    fx += lead.x;
                    fy += lead.y;
                    fz += lead.z;
                    at.x = (int)fx;
                    at.y = (int)fy;
                    at.z = (int)fz;
                }
                fx -= a->eye.x;
                fy -= a->eye.y;
                fz -= a->eye.z;

                side.x = up.y * fz - up.z * fy;
                side.y = up.z * fx - up.x * fz;
                side.z = up.x * fy - up.y * fx;
                fn_800E1098(128.0f, &side, &side);

                start.x = (int)side.x;
                start.y = (int)side.y;
                start.z = (int)side.z;
                fn_800E0E9C(&start, &start, -step / 2);
                at.x += start.x;
                at.y += start.y;
                at.z += start.z;
                for (i = 0; i < lbl_804D375C && i < 10; i++) {
                    IVec3 off;

                    off.x = (int)side.x;
                    off.y = (int)side.y;
                    off.z = (int)side.z;
                    fn_800E0E9C(&off, &off, i * step / (lbl_804D375C - 1));
                    msg.pos.x = off.x + at.x;
                    msg.pos.y = off.y + at.y;
                    msg.pos.z = off.z + at.z;
                    SendMsg(lbl_804A2A00[i], 0xC07, &msg);
                    SendMsg(lbl_804A2A00[i], 0x400, &reply);
                    if (reply.obj != 0) {
                        FollowSetTargetObj(a->conditions, reply.obj);
                        BehUpdate((Owner*)a, (Beh*)a->animState);
                        fn_80162610(a, a->animState, 0x7EB0F3EF);
                    }
                }
                FollowSetTargetObj(a->conditions, target);
                BehUpdate((Owner*)a, (Beh*)a->animState);
            }
        }
        break;
    }
    return 1;
}
void ShellCrabFree(Actor* a);
void ShellCrabInit(int owner, Actor* a);
int ShellCrabEvent(int msg, void* owner);
int ShellCrabEventSimple(int msg, void* p);
int ShellCrabAnimCb(int msg, void* data);
int ShellEnterBoneSnap(Actor* a, int next);
int ShellEnterBoneSnapMsg(Actor* a, int next);
bool ShellLeaveGuard(Actor* a, int next);
bool ShellLeaveHurt(Actor* a, int next);
int ShellLeaveA(Actor* a, int next);
bool ShellLeaveB(Actor* a, int next);
bool ShellLeaveC(Actor* a, int next);
int ShellLeaveD(Actor* a, int next);
int ShellLeaveE(Actor* a, int next);
int ShellLeaveF(Actor* a, int next);
int ShellGetState(Actor* a);
int ShellStepAndAim(Actor* a);
extern "C" int fn_80261480(Actor* a);
int ShellUpdateState(Actor* a);
extern "C" int fn_80261D58(Actor* a);
int ShellUpdateTurn(Actor* a);
int ShellUpdateB(Actor* a);
int ShellUpdateC(Actor* a);
int ShellUpdateD(Actor* a);
int ShellUpdateE(Actor* a);
int ShellUpdateF(Actor* a);
int ShellUpdateG(Actor* a);
int ShellUpdateH(Actor* a);
int ShellUpdateI(Actor* a);
int ShellUpdateJ(Actor* a);
int ShellUpdateK(Actor* a);
int ShellUpdateL(Actor* a);
int ShellUpdateM(Actor* a);
int ShellUpdateN(Actor* a);
int ShellUpdateStateB(Actor* a);
extern "C" int fn_8026328C(Actor* a);
int ShellEnter30(Actor* a);
int ShellEnter2F(Actor* a);
int ShellEnter2E(Actor* a);
int ShellEnter2D(Actor* a);
int ShellEnter2C(Actor* a);
int ShellEnter2B(Actor* a);
int ShellEnter2A(Actor* a);
int ShellEnter29(Actor* a);
int ShellEnter28(Actor* a);
int ShellEnter27(Actor* a);
int ShellEnter26(Actor* a);
int ShellEnter25(Actor* a);
int ShellEnter24(Actor* a);
int ShellEnter23(Actor* a);
int ShellEnter02(Actor* a);
int ShellEnter1B(Actor* a);
int ShellEnter19(Actor* a);
int ShellEnter1A(Actor* a);
int ShellEnter18(Actor* a);
int ShellEnter17(Actor* a);
int ShellEnter16(Actor* a);
int ShellEnter12(Actor* a);
int ShellEnter13(Actor* a);
int ShellEnter11(Actor* a);
int ShellEnter15(Actor* a);
int ShellEnter10(Actor* a);
int ShellEnter0F(Actor* a);
int ShellEnter14(Actor* a);
int ShellEnter0E(Actor* a);
int ShellEnter0D(Actor* a);
int ShellEnter0C(Actor* a);
int ShellEnter0B(Actor* a);
int ShellEnter0A(Actor* a);
int ShellEnter09(Actor* a);
int ShellEnter05(Actor* a);
int ShellEnter22(Actor* a);
int ShellEnter21(Actor* a);
int ShellEnter20(Actor* a);
int ShellEnter1F(Actor* a);
int ShellEnter1E(Actor* a);
int ShellEnter1D(Actor* a);
int ShellEnter1C(Actor* a);
int ShellEnter08(Actor* a);
int ShellEnter07(Actor* a);
int ShellEnter06(Actor* a);
int ShellEnter04(Actor* a);
int ShellEnter03(Actor* a);
int ShellEnter01(Actor* a);
int ShellEnter00(Actor* a);
extern "C" void fn_80264D5C(Actor* a);
extern "C" void fn_80265ACC(Actor* a, int flags);
int ShellCrabHitCb(u32 unused, Actor* other, void* owner);

typedef int (*ShellLeaveFn)(Actor* a, int state);
typedef int (*ShellEventFn)(int msg, Actor* a);

// The state table: animation type, enter, leave, update and animation event of every state.  The leave functions
// return bool or int, and the plain event function takes a void*.
ShellState lbl_803BFB70[0x31] = {  // 0x803BFB70
    { 0x3333CFE5, ShellEnter00, ShellLeaveF, ShellUpdateN, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x00
    { 0x53713D4A, ShellEnter01, ShellLeaveE, fn_8026328C, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x01
    { 0x806E6EB5, ShellEnter02, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x02
    { 0xBE52F5F5, ShellEnter03, ShellLeaveE, ShellUpdateH, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x03
    { 0x9B614950, ShellEnter04, ShellLeaveE, ShellUpdateF, (ShellEventFn)fn_802600AC, "" },  // 0x04
    { 0x0C0BE05E, ShellEnter05, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x05
    { 0x4EEC3630, ShellEnter06, ShellLeaveE, ShellUpdateF, (ShellEventFn)fn_802600AC, "" },  // 0x06
    { 0x2F6FDB0E, ShellEnter07, ShellLeaveE, ShellUpdateD, (ShellEventFn)fn_802600AC, "" },  // 0x07
    { 0xED089D27, ShellEnter08, ShellLeaveE, ShellUpdateD, (ShellEventFn)fn_802600AC, "" },  // 0x08
    { 0xF3BEC2F2, ShellEnter09, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x09
    { 0xF4922E38, ShellEnter0A, ShellLeaveF, ShellUpdateM, (ShellEventFn)fn_802600AC, "" },  // 0x0A
    { 0xFF1868C3, ShellEnter0B, ShellLeaveE, ShellUpdateC, (ShellEventFn)fn_802600AC, "" },  // 0x0B
    { 0x8419B301, ShellEnter0C, (ShellLeaveFn)ShellLeaveB, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x0C
    { 0x9A9C6CED, ShellEnter0D, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x0D
    { 0xF3BEC2F2, ShellEnter0E, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x0E
    { 0xFF1868C3, ShellEnter0F, ShellLeaveE, ShellUpdateJ, (ShellEventFn)fn_802600AC, "" },  // 0x0F
    { 0xFF1868C3, ShellEnter10, ShellLeaveE, ShellUpdateJ, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x10
    { 0x53713D4A, ShellEnter11, ShellLeaveF, ShellUpdateK, (ShellEventFn)fn_802600AC, "" },  // 0x11
    { 0x8419B301, ShellEnter12, ShellLeaveF, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x12
    { 0xF3BEC2F2, ShellEnter13, ShellLeaveF, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x13
    { 0xF4922E38, ShellEnter14, ShellLeaveF, ShellUpdateL, (ShellEventFn)fn_802600AC, "" },  // 0x14
    { 0x8419B301, ShellEnter15, ShellLeaveF, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x15
    { 0x087E4586, ShellEnter16, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x16
    { 0x0C1758EF, ShellEnter17, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x17
    { 0x03A87E11, ShellEnter18, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x18
    { 0xBB82A890, ShellEnter19, ShellLeaveE, ShellUpdateI, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x19
    { 0x78047B98, ShellEnter1A, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x1A
    { 0xE0490B9B, ShellEnter1B, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x1B
    { 0x53713D4A, ShellEnter1C, ShellLeaveF, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x1C
    { 0x045D9554, ShellEnter1D, (ShellLeaveFn)ShellLeaveC, ShellUpdateG, (ShellEventFn)fn_802600AC, "" },  // 0x1D
    { 0xC63A8A62, ShellEnter1E, (ShellLeaveFn)ShellLeaveC, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x1E
    { 0x0026772E, ShellEnter1F, ShellLeaveA, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x1F
    { 0xD271BEC6, ShellEnter20, ShellLeaveF, ShellUpdateE, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x20
    { 0x7C1C7B1D, ShellEnter21, ShellLeaveF, ShellUpdateE, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x21
    { 0xD37310A0, ShellEnter22, (ShellLeaveFn)ShellLeaveHurt, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x22
    { 0x183CCF25, ShellEnter23, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x23
    { 0x0021D542, ShellEnter24, ShellLeaveF, ShellUpdateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x24
    { 0xF5B57DD7, ShellEnter25, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x25
    { 0xC4E12350, ShellEnter26, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x26
    { 0x0026772E, ShellEnter27, ShellLeaveD, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x27
    { 0xE443B302, ShellEnter28, ShellEnterBoneSnapMsg, ShellUpdateTurn, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x28
    { 0x702CB612, ShellEnter29, ShellLeaveE, ShellUpdateStateB, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x29
    { 0x7CDFDBA8, ShellEnter2A, ShellLeaveE, fn_80261D58, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2A
    { 0xC458FC67, ShellEnter2B, ShellLeaveE, fn_80261D58, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2B
    { 0x1F1BB10B, ShellEnter2C, ShellLeaveE, fn_80261D58, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2C
    { 0xC458FC67, ShellEnter2D, ShellLeaveF, fn_80261480, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2D
    { 0xA9319333, ShellEnter2E, ShellEnterBoneSnap, ShellUpdateState, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2E
    { 0x03E7CF0D, ShellEnter2F, (ShellLeaveFn)ShellLeaveGuard, ShellStepAndAim, (ShellEventFn)ShellCrabEventSimple, "" },  // 0x2F
    { 0x001FF464, ShellEnter30, (ShellLeaveFn)ShellLeaveGuard, ShellGetState, 0, "" },  // 0x30
};

// Asset keys of the ten pooled projectiles (looked up by ShellCrabInit).
u32 lbl_803C0008[10] = {  // 0x803C0008
    0xC5CC5AB4, 0xC5CC5AB5, 0xC5CC5AB6, 0xC5CC5AB7, 0xC5CC5AB8,
    0xC5CC5AB9, 0xC5CC5ABA, 0xC5CC5ABB, 0xC5CC5ABC, 0xC5CC5AD2,
};

// End tangents of the curve that eases the aim blend (fn_80264D5C).
Vec3 gEaseTangentIn = { -1.0f, 0.0f, 0.0f };   // 0x803C0030
Vec3 gEaseTangentOut = { -1.0f, 0.0f, 0.0f };  // 0x803C003C
Vec3 lbl_803C0048 = { 0.0f, 0.0f, 1.0f };      // 0x803C0048: up, used by fn_80261D58
Vec3 lbl_803C0054 = { 0.0f, 0.0f, 1.0f };      // 0x803C0054: up, used by fn_80261480

void ShellNameArrayClear(void* begin, void* end);
void ShellNameArrayNop(void* begin, void* end);
// Base Commit/Append (0x8028BC2C / 0x8028BC28) of the Buffer classes in u_8028A8D4.cpp, which the
// array overrides here call directly. Class and member names are guesses.
class ScreenEffectBuffer {
public:
    void Commit(int start, unsigned long size);
    void Append(unsigned char* data, unsigned long size);
};

// Array helpers for the 8-byte-element name table (compiler-style construct/destruct loops).
void ShellNameArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->Commit((int)begin, size);
    ShellNameArrayClear(begin, (char*)begin + (size & ~7));
}

void ShellNameArrayDestruct(void* self, void* begin, u32 size) {
    char* p = (char*)begin;
    ShellNameArrayNop(p, p + (size & ~7));
    ((ScreenEffectBuffer*)self)->Append((unsigned char*)begin, size);
}

int ShellReturnEight(void) {
    return 8;
}

void ShellNameArrayClear(void* begin, void* end) {
    for (char* p = (char*)begin; p < (char*)end; p += 8) {
    }
}

void ShellNameArrayNop(void* begin, void* end) {
    for (char* p = (char*)begin; p < (char*)end; p += 8) {
    }
}

inline void VecDivide(Vec3* out, const Vec3* v, float f) {
    out->x = v->x / f;
    out->y = v->y / f;
    out->z = v->z / f;
}

extern float lbl_804D36C8;  // 0.1f (.sdata)
extern float lbl_804D36CC;  // 0.3f (.sdata)

// Static initialiser: derives the blend speeds of the spit animations from their weights.
void ShellTablesInit(void) {
    VecDivide(&gSpitRatesA, &gSpitWeightsA, lbl_804D36C8);
    VecDivide(&gSpitRatesB, &gSpitWeightsB, lbl_804D36CC);
}


// One emitter spawn group and one particle record, as read by EmitterCreate.
struct ShellEmitGroup {
    u32 asset;          // 0x00
    u8 alpha;           // 0x04
};

struct ShellParticle {
    Vec3 pos;           // 0x00
    float f0C;          // 0x0C
    float f10;          // 0x10
    float f14;          // 0x14
    float f18;          // 0x18
    int i1C;            // 0x1C
    float f20;          // 0x20
    float f24;          // 0x24
};

// Particle emitter description (0xEC bytes) passed to EmitterCreate.
struct ShellEmitter {
    Vec3 pos;                   // 0x00
    float rot[4];               // 0x0C
    int i1C;                    // 0x1C
    int i20;                    // 0x20
    float f24;                  // 0x24
    int groupCount;             // 0x28
    ShellEmitGroup groups[8];   // 0x2C
    float f6C;                  // 0x6C
    float f70;                  // 0x70
    float f74;                  // 0x74
    float f78;                  // 0x78
    int i7C;                    // 0x7C
    float f80;                  // 0x80
    float f84;                  // 0x84
    int i88;                    // 0x88
    float f8C;                  // 0x8C
    float f90;                  // 0x90
    float f94;                  // 0x94
    int i98;                    // 0x98
    int count9C;                // 0x9C
    ShellParticle* listA0;      // 0xA0
    int countA4;                // 0xA4
    ShellParticle* listA8;      // 0xA8
    float fAC[8];               // 0xAC
    u8 color0[4];               // 0xCC
    u8 color1[4];               // 0xD0
    int iD4;                    // 0xD4
    int iD8;                    // 0xD8
    int iDC;                    // 0xDC
    int iE0;                    // 0xE0
    int iE4;                    // 0xE4
    int iE8;                    // 0xE8
};

extern ShellParticle lbl_804A2A14;
extern ShellParticle lbl_804A2A40;
u32 EmitterCreate(ShellEmitter* e);                             // 0x800D3D88
void EmitterSetEnabled(u32 e, int on);                          // 0x800D3430
extern "C" void BoneSetMatrix(float* out, Mtx34* m);            // 0x800A0AC4
extern "C" void fn_800A02C0(Mtx34* m, Vec3* v, int col);

struct ShellHandleRec {
    u32 handle;
    int unk;
};

// Spawns the two roll-dust emitters at the actor's feet and records their handles.
int ShellRollDustStart(Actor* a, Vec3* euler) {
    ShellBeh* b = a->beh;
    Mtx34 m;
    Vec3 right;
    Vec3 up;
    Vec3 p;
    ShellEmitter e;
    ShellEmitter e2;
    double h = fn_800CC2D0(a, 0, 0, 0);
    ShellHandleRec* rec;
    u32 handle;
    int i;

    fn_8009F7A8(&m, euler);
    fn_800A025C(&right, &m, 1);
    fn_800A025C(&up, &m, 2);
    right.x *= -1.0f;
    right.y *= -1.0f;
    right.z *= -1.0f;
    fn_800A02C0(&m, &right, 2);
    fn_800A02C0(&m, &up, 1);
    p = a->eye;
    p.z = h;
    e.pos = p;
    BoneSetMatrix(e.rot, &m);
    e.i1C = 0;
    e.i20 = 2;
    e.f24 = 1.0f;
    e.groupCount = 3;
    e.groups[0].asset = lbl_804D3760;
    e.groups[0].alpha = 0xFF;
    e.groups[1].asset = lbl_804D3764;
    e.groups[1].alpha = 0xFF;
    e.groups[2].asset = lbl_804D3768;
    e.groups[2].alpha = 0xFF;
    e.f6C = 20.0f;
    e.f70 = 20.0f;
    e.f74 = 25.175f;
    e.f78 = 33.755f;
    e.i7C = 0x3C;
    e.f80 = 7.0f;
    e.f84 = 1.0f;
    e.i88 = 0x10;
    e.f8C = 0.0f;
    e.f90 = 1.0f;
    e.f94 = 450.0f;
    e.i98 = 0;
    e.count9C = 1;
    e.listA0 = &lbl_804A2A14;
    lbl_804A2A14.pos = p;
    lbl_804A2A14.f0C = -1.0f;
    lbl_804A2A14.f10 = 0.0f;
    lbl_804A2A14.f14 = 0.0f;
    lbl_804A2A14.f18 = 0.0f;
    lbl_804A2A14.i1C = 0;
    lbl_804A2A14.f20 = 8.009f;
    lbl_804A2A14.f24 = 0.0f;
    e.countA4 = 0;
    for (i = 0; i < 8; i++) {
        e.fAC[i] = 0.0f;
    }
    e.color0[0] = 0x96;
    e.color0[1] = 0xA0;
    e.color0[2] = 0x96;
    e.color0[3] = 0xFF;
    e.color1[0] = 0x96;
    e.color1[1] = 0xA0;
    e.color1[2] = 0x96;
    e.color1[3] = 0xFF;
    e.iD4 = -1;
    e.iD8 = -1;
    e.iDC = 0;
    e.iE0 = 0;
    e.iE4 = 0;
    handle = EmitterCreate(&e);
    EmitterSetEnabled(handle, 1);
    rec = (ShellHandleRec*)((Buffer*)b->name)->Insert((char*)(b->name->mUnk0C + b->name->mLength), 8);
    rec->handle = handle;
    rec->unk = 0;

    e2.pos = p;
    BoneSetMatrix(e2.rot, &m);
    e2.i1C = 0;
    e2.i20 = 2;
    e2.f24 = 1.0f;
    e2.groupCount = 3;
    e2.groups[0].asset = lbl_804D3760;
    e2.groups[0].alpha = 0xFF;
    e2.groups[1].asset = lbl_804D3764;
    e2.groups[1].alpha = 0xFF;
    e2.groups[2].asset = lbl_804D3768;
    e2.groups[2].alpha = 0xFF;
    e2.f6C = 20.0f;
    e2.f70 = 20.0f;
    e2.f74 = 25.175f;
    e2.f78 = 33.755f;
    e2.i7C = 0x14;
    e2.f80 = 17.0f;
    e2.f84 = 1.0f;
    e2.i88 = 0x10;
    e2.f8C = 0.0f;
    e2.f90 = 1.0f;
    e2.f94 = 3984.0f;
    e2.i98 = 0;
    e2.count9C = 1;
    e2.listA0 = &lbl_804A2A40;
    lbl_804A2A40.pos = p;
    lbl_804A2A40.f0C = -1.0f;
    lbl_804A2A40.f10 = 0.0f;
    lbl_804A2A40.f14 = 0.0f;
    lbl_804A2A40.f18 = 0.0f;
    lbl_804A2A40.i1C = 0;
    lbl_804A2A40.f20 = 12.253f;
    lbl_804A2A40.f24 = 0.0f;
    e2.countA4 = 0;
    for (i = 0; i < 8; i++) {
        e2.fAC[i] = 0.0f;
    }
    e2.color0[0] = 0x96;
    e2.color0[1] = 0xA0;
    e2.color0[2] = 0x96;
    e2.color0[3] = 0xFF;
    e2.color1[0] = 0x96;
    e2.color1[1] = 0xA0;
    e2.color1[2] = 0x96;
    e2.color1[3] = 0xFF;
    e2.iD4 = -1;
    e2.iD8 = -1;
    e2.iDC = 0;
    e2.iE0 = 0;
    e2.iE4 = 0;
    handle = EmitterCreate(&e2);
    EmitterSetEnabled(handle, 1);
    rec = (ShellHandleRec*)((Buffer*)b->name)->Insert((char*)(b->name->mUnk0C + b->name->mLength), 8);
    rec->handle = handle;
    rec->unk = 0;
    return 0;
}

extern "C" {
void fn_8000F550(short* ids, int n);
void fn_8028C188(Buffer* b, char* data, int len);
}
int fn_8007EF48(int, int, const char*, int, int, int, int, int, int, int);
int fn_8007EE6C(int, int, int, int, int, int);
void EmitterDestroy(int handle);                                // 0x800D3694
void TextureLoad(short* ids, int n);                            // 0x8000F738
extern int lbl_804D375C;

// Releases every emitter handle in the name buffer, the voice fx and the font text.
static inline void ShellReleaseEffects(ShellBeh* b) {
    while (((u32)b->name->mLength >> 3) != 0) {
        EmitterDestroy(*(int*)b->name->mUnk0C);
        ((Buffer*)b->name)->Erase((char*)b->name->mUnk0C, 8);
    }
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
    if (b->i7C != -1) {
        FontRelease(b->i7C);
        b->i7C = -1;
    }
}

// Appends "<state name>\n" to the debug text in the message.
static inline void ShellAppendStateName(int* data, ShellBeh* b) {
    String first(lbl_803BFB70[b->state].name);
    String second("\n");
    const String& joined = first + second;
    fn_8028C188((Buffer*)&data[3], joined.mData, joined.mLength);
}

// The argument of ShellCrabAnimCb: the crab and the animation layer it started.
struct ShellAnimArg {
    Actor* actor; // 0x0
    int layer;    // 0x4
};

// Actor message handler.
// The message handler's cases: inlines, as in the other behaviour files (their locals lie on the stack case by case,
// the last case lowest, and retail returns the 1 it has just stored).
static inline int ShellMsgQuery(int* data) {
    ShellBeh* b = ((Actor*)data[0])->beh;
    switch (data[1]) {
    case (int)0xAD8576FA:
        ShellAppendStateName(data, b);
        return 0;
    }
    return 0;
}

static inline int ShellMsgCommand(int* data) {
    ShellBeh* b = ((Actor*)data[0])->beh;
    switch (data[1]) {
    case -0x6DEECEFA:
        b->i40 = 1;
        return 1;
    }
    return 0;
}

static inline int ShellMsgNotify(int* data) {
    int key = data[3];
    Actor* a = (Actor*)data[0];
    ShellBeh* b = a->beh;
    switch (key) {
    case 0x1F1BB10B:
        b->flags |= 2;
        return 1;
    case 0x4C96D432: {
        ShellAnimArg* arg = (ShellAnimArg*)VAlloc(sizeof(ShellAnimArg));
        int h = fn_800A1BC8(a->data->i14, a->data->i1C, 0xA55895E6, data[1], 0);
        arg->actor = a;
        arg->layer = data[1] + 3;
        fn_8008F4F0(a->anim, data[1] + 3, 1.0f);
        fn_80090974(a->anim, data[1] + 3, h, 1.0f, 0x10, (void*)ShellCrabAnimCb, arg);
        return 1;
    }
    case -0x5B03CCA3:
        return 1;
    case 0x665BF55F:
        if (data[1] != 0) {
            lbl_804D375C = data[1];
        }
        return 1;
    case 0x7BDA2B92:
        if (b->i7C == -1) {
            b->i7C = fn_8007EF48(-1, 0, "Blur", (int)(lbl_804D36EC * RandUnit() + 0.5f * lbl_804D36EC),
                                 (int)(lbl_804D36EC * RandUnit() + 0.5f * lbl_804D36EC), 0, 0, 0, 0, 0);
        }
        b->f80 = lbl_804D36EC;
        return 1;
    }
    return 0;
}

static inline int ShellMsgLoadTextures(int* data) {
    short ids[3] = { lbl_804D3760, lbl_804D3764, lbl_804D3768 };
    if (data[1] != 0) {
        TextureLoad(ids, 3);
    } else {
        fn_8000F550(ids, 3);
    }
    return 0;
}

static inline int ShellMsgFree(int* data) {
    ShellReleaseEffects(((Actor*)data[0])->beh);
    return 0;
}

static inline int ShellMsgReset(int* data) {
    ShellBeh* b = ((Actor*)data[0])->beh;
    if (data[1] == 0) {
        while (((u32)b->name->mLength >> 3) != 0) {
            EmitterDestroy(*(int*)b->name->mUnk0C);
            ((Buffer*)b->name)->Erase((char*)b->name->mUnk0C, 8);
        }
    }
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
    if (b->i7C != -1) {
        FontRelease(b->i7C);
        b->i7C = -1;
    }
    return 0;
}

int ShellCrabMsg(int msg, int* data) {
    switch (msg) {
    case 0x41E:
        return ShellMsgQuery(data);
    case 0x41D:
        return ShellMsgCommand(data);
    case 0xC14:
        return ShellMsgNotify(data);
    case 6:
        return ShellMsgLoadTextures(data);
    case 0x3000:
        return ShellMsgFree(data);
    case 0xC00:
        return ShellMsgReset(data);
    }
    return 0;
}

extern "C" {
int fn_8008EA9C(int anim, int slot);
void fn_80090390(int anim, int slot);
void fn_80037EC0(int model, u32 hash, int a, int r, int g, int bl, int al);
void fn_800E1098(float limit, Vec3* out, Vec3* in);
}

static inline float ShellRandJitter(float scale) {
    float r = (float)rand() / 32767.0f;
    float v = 0.5f * scale + scale * r;
    return v > 1.0f ? v : 1.0f;
}

// Per-frame update: eases the tint and voice effects, trails the player, ages the dust emitters,
// eases the three blend weights and picks the next state.
int ShellCrabUpdate(Actor* a) {
    ShellBeh* b = a->beh;
    int next = -1;
    int i;
    int tint;

    if (b->i54 < b->i50) {
        b->i54 = (int)(0.5f * a->dt + (float)b->i54);
        if (b->i50 < b->i54) {
            b->i54 = b->i50;
        }
    } else if (b->i50 < b->i54) {
        b->i54 = (int)-(0.5f * a->dt - (float)b->i54);
        if (b->i54 < b->i50) {
            b->i54 = b->i50;
        }
    }
    if (b->i7C != -1) {
        b->f80 = -(0.001f * a->dt * 50.0f - b->f80);
        if (0.0f <= b->f80) {
            float v1 = ShellRandJitter(b->f80);
            float v2 = ShellRandJitter(b->f80);
            fn_8007EE6C(b->i7C, (int)v2, (int)v1, 0, 0, 0);
        } else {
            FontRelease(b->i7C);
            b->i7C = -1;
        }
    }
    tint = (0xFF - b->i54) & 0xFF;
    fn_80037EC0(a->model, b->hash4C, 1, 0xFF, tint, tint, 0xFF);
    if (b->state != 0x28 && b->state != 0x2E && b->state != 0x2A && b->state != 0x2C &&
        b->state != 0x2B && b->state != 0x2D && b->state != 0x29 && b->state != 0x24) {
        Vec3 d;
        float lim;
        d.x = a->data2->f18 - a->eye.x;
        d.y = a->data2->f1C - a->eye.y;
        d.z = 0.0f;
        lim = 0.001f * a->dt * 100.0f;
        if (lim < fn_800E1020(&d)) {
            fn_800E1098(lim, &d, &d);
        }
        a->eye.x += d.x;
        a->eye.y += d.y;
        a->eye.z += d.z;
        a->i24 = (int)a->eye.x;
        a->i28 = (int)a->eye.y;
        a->i2C = (int)a->eye.z;
    }
    {
        ShellBeh* nb = a->beh;
        int* rec;
        for (rec = (int*)(nb->name->mUnk0C); rec != (int*)(nb->name->mUnk0C + nb->name->mLength); rec += 2) {
            rec[1] = (int)((float)rec[1] + a->dt);
        }
        while (((u32)nb->name->mLength >> 3) != 0) {
            int* first = (int*)nb->name->mUnk0C;
            if ((float)first[1] <= 600.0f) {
                break;
            }
            EmitterDestroy(first[0]);
            ((Buffer*)nb->name)->Erase((char*)nb->name->mUnk0C, 8);
        }
    }
    for (i = 0; i < 3; i++) {
        if (fn_8008EA9C(a->anim, i + 2) == 1 && b->blend[i] < b->ceil[i]) {
            float v = (float)(0.001 * (double)a->dt * (double)b->rate[i] + (double)b->blend[i]);
            b->blend[i] = v;
            if (b->blend[i] >= b->ceil[i]) {
                b->blend[i] = b->ceil[i];
            }
            fn_8008F4F0(a->anim, i + 2, b->blend[i]);
        } else if (fn_8008EA9C(a->anim, i + 2) == 2) {
            b->blend[i] = (float)(0.001 * (double)a->dt * -(double)b->rate[i] + (double)b->blend[i]);
            if (b->blend[i] > 0.0f) {
                fn_8008F4F0(a->anim, i + 2, b->blend[i]);
            } else {
                b->blend[i] = 0.0f;
                fn_80090390(a->anim, i + 2);
            }
        }
    }
    if (b->state != 0x2F && b->state != 0x30) {
        if (HasCondition(a->conditions, 9) == 0) {
            if (HasCondition(a->conditions, 4) == 0 || HasCondition(a->conditions, 9) != 0 ||
                HasCondition(a->conditions, 10) != 0) {
                if (b->state != 2 && HasCondition(a->conditions, 0xD) != 0) {
                    fn_80264D5C(a);
                    next = b->state;
                }
            } else if (b->state == 0) {
                ConditionSetBit(a->conditions, 4, 0);
                next = 2;
            } else if (b->state == 0x24) {
                ConditionSetBit(a->conditions, 4, 0);
                next = (b->flags & 4) ? 0x29 : 0x25;
            } else if ((u32)(b->state - 0x2B) > 1) {
                ConditionSetBit(a->conditions, 4, 0);
            }
        } else {
            ConditionSetBit(a->conditions, 10, 1);
            next = 0x2F;
            if (b->fx != -1) {
                fn_8016EEF4(b->fx);
                b->fx = -1;
            }
        }
    }
    if (next < 0 || next == b->state) {
        next = lbl_803BFB70[b->state].update(a);
    }
    if (next >= 0 && next != b->state && lbl_803BFB70[b->state].setState(a, next) != 0) {
        lbl_803BFB70[next].enter(a);
    }
    return 1;
}

// Detach the sound handle, free the String and the state block (message 0x401).
void ShellCrabFree(Actor* a) {
    if (a != 0 && a->beh != 0) {
        ShellBeh* b = a->beh;
        if (b->i7C != -1) {
            FontRelease(b->i7C);
            b->i7C = -1;
        }
        while (((u32)b->name->mLength >> 3) != 0) {
            fn_8028B2D4();
        }
        delete b->name;
        VFree(a->beh);
        a->cb110 = 0;
        a->beh = 0;
    }
}

// Steps the crab's four-way counter and remembers the old value. Retail repeats this in both branches below.
static inline void ShellCrabCount(ShellBeh* b) {
    lbl_804D54FC = b->i90;
    b->i90 = (b->i90 + 1) % 4;
}

int ShellCrabEvent(int msg, void* owner) {
    Actor* a = (Actor*)owner;
    ShellBeh* b = a->beh;

    if (b->state == 1) {
        switch (msg) {
        case 0x1B83833F:
            if (b->state == 1) {
                int n = b->next;
                if (b->state != n) {
                    if (n == 0x23 && b->f94 > 1.1920929e-07f) {
                        b->next = b->state;
                    } else if (n == 0x16 && b->i90 == 3) {
                        b->next = b->state;
                    }
                }
                ShellCrabCount(b);
                lbl_803BFB70[b->state].setState(a, b->next);
                lbl_803BFB70[b->next].enter(a);
            } else {
                ShellCrabCount(b);
                fn_80265ACC(a, 0x10);
            }
            break;
        }
    }
    return 1;
}

int ShellCrabEventSimple(int msg, void* p) {
    Actor* a = (Actor*)p;
    ShellBeh* b = a->beh;

    switch (msg) {
    case 0x1B83833F:
        lbl_803BFB70[b->state].setState(a, b->next);
        lbl_803BFB70[b->next].enter(a);
        break;
    case -0x68C67389:
        if (a->handle != -1) {
            FxMsg m;
            m.id = a->handle;
            m.key = 0xEC1B94EE;
            m.a = 0;
            SendMsg(a->handle, 0xC14, &m);
        }
        break;
    case 0x703BA9B7:
        if (a->handle != -1) {
            FxMsg m;
            m.id = a->handle;
            m.key = 0x5A326F65;
            m.a = 0;
            SendMsg(a->handle, 0xC14, &m);
        }
        break;
    }
    return 1;
}

// Animation event: blends the next animation for the actor and frees the event block.
int ShellCrabAnimCb(int msg, void* p) {
    int* data = (int*)p;
    Actor* a = (Actor*)data[0];

    switch (msg) {
    case 0x1B83833F:
        int h = fn_800A1BC8(a->data->i14, a->data->i1C, 0x06C8BBAB, data[1] - 3, 0);
        fn_8008F4F0(a->anim, data[1], 1.0f);
        fn_80090974(a->anim, data[1], h, 1.0f, 0, 0, 0);
        break;
    }
    VFree(data);
    return 1;
}

int ShellEnterBoneSnap(Actor* a, int next) {
    ShellBeh* b = a->beh;
    PlaceF place;

    a->f240 = 0.0f;
    a->f244 = 0.0f;
    a->f248 = 0.0f;
    BoneGetMatrix((Mtx34*)&place, a->bones);
    MtxGetEuler(&a->euler, (Mtx34*)&place);
    place.pos.x = a->bones->pos.x;
    place.pos.y = a->bones->pos.y;
    place.pos.z = a->bones->pos.z;
    PlacementToMatrix((Mtx34*)a, &place);
    a->eye.x = place.pos.x;
    a->eye.y = place.pos.y;
    a->eye.z = place.pos.z;
    ConditionSetBit(a->conditions, 0x33, 0);
    b->next = next;
    b->flags &= ~4;
    return 1;
}

int ShellEnterBoneSnapMsg(Actor* a, int next) {
    ShellBeh* b = a->beh;
    PlaceF place;
    Vec3 d;
    float len;
    Vec3 angles;

    a->f240 = 0.0f;
    a->f244 = 0.0f;
    a->f248 = 0.0f;
    BoneGetMatrix((Mtx34*)&place, a->bones);
    MtxGetEuler(&a->euler, (Mtx34*)&place);
    place.pos.x = a->bones->pos.x;
    place.pos.y = a->bones->pos.y;
    place.pos.z = a->bones->pos.z;
    PlacementToMatrix((Mtx34*)a, &place);
    a->eye.x = place.pos.x;
    a->eye.y = place.pos.y;
    a->eye.z = place.pos.z;
    d.x = a->eye.x;
    d.y = a->eye.y;
    d.z = a->eye.z;
    d.x -= b->posX;
    d.y -= b->posY;
    d.z -= b->posZ;
    len = fn_800E1020(&d);
    b->dist = len;
    fn_8016D440(&angles, &d);
    b->fB8 = angles.z;
    if (a->handle != -1) {
        FxMsg msg;
        msg.id = a->handle;
        msg.key = 0x0563C6EA;
        msg.a = 0;
        SendMsg(a->handle, 0xC14, &msg);
    }
    b->next = next;
    return 1;
}

bool ShellLeaveGuard(Actor* a, int next) {
    ShellBeh* b = a->beh;

    if (b->state == 2 && b->next == 2) {
        return false;
    }
    b->next = next;
    return false;
}

bool ShellLeaveHurt(Actor* a, int next) {
    ShellBeh* b = a->beh;

    b->next = next;
    b->i50 = 0;
    if (next == 0x30) {
        return true;
    }
    ConditionSetBit(a->conditions, 0x34, 0);
    ConditionSetBit(a->conditions, 0x35, 0);
    return false;
}

int ShellLeaveA(Actor* a, int next) {
    a->beh->next = next;
    ConditionUpdateBit(a->conditions, 4, 0);
    if (next == 0x30) {
        return 1;
    }
    return 0;
}

bool ShellLeaveB(Actor* a, int next) {
    ShellBeh* b = a->beh;
    bool r = next == 0x30;

    b->next = next;
    b->i90 = 0;
    b->f98 = 0.0f;
    b->f94 = 0.0f;
    return r;
}

bool ShellLeaveC(Actor* a, int next) {
    ShellBeh* b = a->beh;

    b->next = next;
    b->i90 = 0;
    return next == 0x30;
}

int ShellLeaveD(Actor* a, int next) {
    ShellBeh* b = a->beh;

    b->next = next;
    ConditionSetBit(a->conditions, 0x37, 0);
    ConditionUpdateBit(a->conditions, 4, 0);
    b->i90 = 0;
    b->f98 = 0.0f;
    b->f94 = 0.0f;
    if (next == 0x30) {
        return 1;
    }
    return 0;
}

int ShellLeaveE(Actor* a, int next) {
    a->beh->next = next;
    if (next == 0x30) {
        return 1;
    }
    return 0;
}

int ShellLeaveF(Actor* a, int next) {
    a->beh->next = next;
    return 1;
}

int ShellGetState(Actor* a) {
    if (a != 0) {
        return a->beh->state;
    }
    return 0;
}

int ShellStepAndAim(Actor* a) {
    ShellBeh* b = a->beh;
    Vec3 p;
    int v[3];

    fn_80264D5C(a);
    ActorAim(v, a, 1);
    v[0] *= 1000;
    v[1] *= 1000;
    v[2] *= 1000;
    v[0] += a->i24;
    v[1] += a->i28;
    v[2] += a->i2C;
    p.x = (float)v[0];
    p.y = (float)v[1];
    p.z = (float)v[2];
    FollowSetTargetVec(a->conditions, &p);
    return b->state;
}

// State 0x2D: finishes the last lap around the circle centred on beh->pos and stops at the start point (beh->dist and
// beh->fB8 from there).
extern "C" int fn_80261480(Actor* a) {
    ShellBeh* b = a->beh;
    int done = 0;
    PlaceF place;
    Vec3 after;
    Vec3 before;
    Vec3 d;
    Vec3 left;
    Vec3 unitBefore;
    Vec3 unitAfter;
    Vec3 axis;
    Vec3 angles;

    d.x = a->eye.x - b->posX;
    d.y = a->eye.y - b->posY;
    d.z = a->eye.z - b->posZ;
    float len = fn_800E1020(&d);
    fn_8016D440(&left, &d);
    left.z -= b->fB8;
    EulerNormalize(&left, &left);

    // The angle that the crab's own rotation turned in this step.
    BoneGetMatrix((Mtx34*)&place, a->bones);
    fn_800A025C(&before, (Mtx34*)&place, 1);
    fn_80264D5C(a);
    BoneGetMatrix((Mtx34*)&place, a->bones);
    fn_800A025C(&after, (Mtx34*)&place, 1);
    if ((after.y * before.z - after.z * before.y) * d.x + (after.z * before.x - after.x * before.z) * d.y +
            (after.x * before.y - after.y * before.x) * d.z > 0.0f) {
        if (left.z > 0.0f) {
            left.z -= 360.0f;
        }
    } else if (left.z < 0.0f) {
        left.z += 360.0f;
    }

    // Length of the arc that is left, and how much the roll has to stretch to cover it in whole turns.
    float arc = fabsf(3.1415927f * (2.0f * (left.z / 360.0f)) * b->dist);
    if (b->f70 < 0.0f) {
        float turns = 0.0f;

        while (turns < arc) {
            turns += 7539.8228f;
        }
        b->f70 = arc / turns;
        float stretch = arc / (turns - 7539.8228f);
        if (1.0f - b->f70 > stretch - 1.0f) {
            b->f70 = stretch;
        }
    }

    fn_800E1098(1.0f, &unitBefore, &before);
    fn_800E1098(1.0f, &unitAfter, &after);
    float step = 7539.8228f * (fn_800A109C(VecDot(&unitBefore, &unitAfter)) / 360.0f);
    step *= b->f70;
    if (step > fabsf(arc)) {
        done = 1;
        step = fabsf(arc);
    }
    if (step > 0.0f) {
        FollowGetTargetObj(a->conditions);
        float diff = FLimit(b->dist, lbl_804D36D0, lbl_804D36D4) - len;
        float time = arc / (step / (0.001f * a->dt));
        SpeedApproach(a, &b->f6C, diff, 1000.0f, 5000.0f);
        b->f6C = diff / time;
        len += 0.001f * (b->f6C * a->dt);
        if (done) {
            len = b->dist;
        }

        float angle = 360.0f * (step / (6.2831855f * b->dist));
        VecCross(&axis, &after, &before);
        VecNormalizeC(&axis, &axis);
        VecNormalizeC(&d, &d);
        if (VecDot(&axis, &d) < 0.0f) {
            angle = -angle;
        }
        fn_8016D440(&angles, &d);
        angles.z += angle;
        if (done) {
            angles.z = b->fB8;
        }
        fn_8016D4EC(&d, &angles);
        fn_800E1098(len, &d, &d);
        a->eye.x = d.x + b->posX;
        a->eye.y = d.y + b->posY;
        a->eye.z = d.z + b->posZ;
        VecCross(&after, &lbl_803C0054, &d);
        fn_8009F7A8((Mtx34*)&place, &after);
        place.pos.x = a->eye.x;
        place.pos.y = a->eye.y;
        place.pos.z = a->eye.z;
        PlacementToMatrix((Mtx34*)a, &place);
        MtxGetEuler(&a->euler, (Mtx34*)&place);
        Bone* bone = a->bones;
        bone->pos.x = a->eye.x;
        bone->pos.y = a->eye.y;
        bone->pos.z = a->eye.z;
    }
    ShellShakePlayers(a);
    fn_8016EDD8(b->fx, &a->i24);
    ZoneWalkNodes((ZoneList*)a->zones, (ZoneWalkFn)ShellCrabHitCb, (int)a);
    if (done) {
        b->next = 0x2E;
        return 0x2E;
    }
    return b->state;
}

int ShellUpdateState(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ShellBeh* b = a->beh;
    fn_80264D5C(a);
    return b->state;
}

// Allocate the state block and look up the assets and effects the crab uses.
void ShellCrabInit(int owner, Actor* a) {
    if (a == 0) {
        return;
    }
    ShellBeh* b = (ShellBeh*)VAlloc(0xBC);
    if (b == 0) {
        a->beh = 0;
        return;
    }
    a->beh = b;
    a->cb110 = ShellCrabUpdate;
    a->cb118 = fn_800CDD10;
    b->owner = owner;
    b->f5C = 0.0f;
    b->f60 = 0.0f;
    b->flags = 0;
    b->hash4C = AssetFind(0xD9044CBB, 0x8C443E02);
    b->i50 = 0;
    b->i54 = 0;
    b->fx = -1;
    b->i7C = -1;
    b->f98 = 0.0f;
    b->f94 = 0.0f;
    b->fA4 = 1.0f;
    b->i90 = 0;
    b->f84 = 1.0f;
    b->f88 = 1.0f;
    b->f8C = 0.0f;
    b->i40 = 0;
    b->i58 = 0;
    b->name = new ShellName();
    b->animA = -1;
    b->animB = -1;
    b->animC = -1;
    b->animD = -1;
    b->animE = -1;
    b->blend[0] = 0.0f;
    b->blend[1] = 0.0f;
    b->blend[2] = 0.0f;
    for (int i = 0; i < 10; i++) {
        lbl_804A2A00[i] = AssetFind(0x57F77CF9, lbl_803C0008[i]);
    }
    b->state = 1;
    b->next = 0x22;
    b->i3C = -1;
    lbl_804D3760 = AssetFind(0xF2E2BEB8, 0x0A8B74B2);
    lbl_804D3764 = AssetFind(0xF2E2BEB8, 0x0A36E7AC);
    lbl_804D3768 = AssetFind(0xF2E2BEB8, 0x0A28D02B);
    ConditionSetBit(a->conditions, 1, 1);
    if (a->h5F4 != 0) {
        fn_801D55CC(a->h5F4);
        a->h5F4 = 0;
    }
    ConditionUpdateBit(a->conditions, 0x25, 0);
    lbl_804D3740 = FxFind("crab_roll2");
    lbl_804D3744 = FxFind("crab_pain");
    lbl_804D3748 = FxFind("shell_pain2");
    lbl_804D3750 = FxFind("crab_meele");
    lbl_804D3754 = FxFind("shell_roar2");
    lbl_804D3758 = FxFind("shell_laser");
    lbl_804D374C = FxFind("crab_pain");
}

// States 0x2A-0x2C: rolls around the circle centred on beh->pos, leaning into the turn and raising dust.
extern "C" int fn_80261D58(Actor* a) {
    ShellBeh* b = a->beh;
    PlaceF place;
    Vec3 after;
    Vec3 before;
    Vec3 delta;
    Vec3 unitBefore;
    Vec3 unitAfter;
    Vec3 d;
    Vec3 axis;
    Vec3 toTarget;
    Vec3 angles;
    Vec3 dust;

    if (b->f8C < lbl_804D36F8) {
        b->f8C += a->dt;
        if (b->f8C > lbl_804D36F8) {
            b->f8C = lbl_804D36F8;
        }
        if (b->f8C < lbl_804D36FC) {
            b->f84 = lbl_804D36F4 * (b->f8C / lbl_804D36FC);
        } else if (b->f8C > lbl_804D3700) {
            b->f84 = lbl_804D36F4 * (lbl_804D36F8 - b->f8C) / (lbl_804D36F8 - lbl_804D3700);
        } else {
            b->f84 = lbl_804D36F4;
        }
        b->f88 = 0.8f * (b->f8C / lbl_804D36F8) + 0.2f;
    }

    // Two steps: the second one advances the animation by the extra spin.
    BoneGetMatrix((Mtx34*)&place, a->bones);
    fn_800A025C(&before, (Mtx34*)&place, 1);
    fn_80264D5C(a);
    BoneGetMatrix((Mtx34*)&place, a->bones);
    fn_800A025C(&after, (Mtx34*)&place, 1);
    float dt = a->dt;
    a->dt = b->f84 * dt;
    fn_80264D5C(a);
    a->dt = dt;

    fn_800E1098(1200.0f, &unitBefore, &before);
    fn_800E1098(1200.0f, &unitAfter, &after);
    delta.x = unitAfter.x - unitBefore.x;
    delta.y = unitAfter.y - unitBefore.y;
    delta.z = unitAfter.z - unitBefore.z;
    float step = fn_800E1020(&delta);
    step *= b->f88;
    if (step > 0.0f) {
        d.x = a->eye.x - b->posX;
        d.y = a->eye.y - b->posY;
        d.z = a->eye.z - b->posZ;
        float len = fn_800E1020(&d);
        float radius;
        Actor* target = (Actor*)FollowGetTargetObj(a->conditions);
        if (target != 0) {
            toTarget.x = (float)target->i24;
            toTarget.y = (float)target->i28;
            toTarget.z = (float)target->i2C;
            toTarget.x -= b->posX;
            toTarget.y -= b->posY;
            toTarget.z -= b->posZ;
            radius = fn_800E1020(&toTarget);
        } else {
            radius = len;
        }
        radius = FLimit(radius, lbl_804D36D0, lbl_804D36D4);
        SpeedApproach(a, &b->f6C, radius - len, 100.0f, 500.0f);
        len += 0.001f * (b->f6C * a->dt);

        float angle = 360.0f * (step / (6.2831855f * len));
        VecCross(&axis, &after, &before);
        VecNormalizeC(&axis, &axis);
        VecNormalizeC(&d, &d);
        if (VecDot(&axis, &d) < 0.0f) {
            angle = -angle;
        }
        float lean = 15.0f * (b->f6C / 500.0f);
        lean *= -FSign(angle);
        fn_8016D440(&angles, &d);
        angles.z += angle;
        dust.x = a->eye.x;
        dust.y = a->eye.y;
        dust.z = a->eye.z;
        fn_8016D4EC(&d, &angles);
        fn_800E1098(len, &d, &d);
        a->eye.x = d.x + b->posX;
        a->eye.y = d.y + b->posY;
        a->eye.z = d.z + b->posZ;
        VecCross(&after, &lbl_803C0048, &d);
        fn_8016D440(&angles, &after);
        angles.z += lean;
        EulerNormalize(&angles, &angles);
        fn_8016D4EC(&after, &angles);
        fn_8009F7A8((Mtx34*)&place, &after);
        place.pos.x = a->eye.x;
        place.pos.y = a->eye.y;
        place.pos.z = a->eye.z;
        PlacementToMatrix((Mtx34*)a, &place);
        MtxGetEuler(&a->euler, (Mtx34*)&place);
        Bone* bone = a->bones;
        bone->pos.x = a->eye.x;
        bone->pos.y = a->eye.y;
        bone->pos.z = a->eye.z;

        // The dust flies back along the path, and up.
        dust.x -= a->eye.x;
        dust.y -= a->eye.y;
        dust.z -= a->eye.z;
        VecNormalizeC(&dust, &dust);
        dust.z += 0.4f;
        VecNormalizeC(&dust, &dust);
        if (b->f84 > 1.1920929e-07f) {
            ShellRollDustStart(a, &dust);
        }
    }
    ShellShakePlayers(a);
    fn_8016EDD8(b->fx, &a->i24);
    ZoneWalkNodes((ZoneList*)a->zones, (ZoneWalkFn)ShellCrabHitCb, (int)a);
    if (b->state == 0x2B && HasCondition(a->conditions, 0x24) == 0 && HasCondition(a->conditions, 0x25) == 0) {
        b->next = 0x2C;
    }
    if (b->state == 0x2B && HasCondition(a->conditions, 0x33) != 0) {
        b->f70 = -1.0f;
        b->next = 0x2D;
    }
    return b->state;
}

// Turn towards the heading, then step.
int ShellUpdateTurn(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ShellBeh* b = a->beh;
    if ((b->flags & 8) != 0) {
        fn_80264D5C(a);
    } else {
        float d = a->data2->heading - a->euler.z;
        while (d > 90.0f) {
            d -= 180.0f;
        }
        while (d < -90.0f) {
            d += 180.0f;
        }
        if (fabsf(d) < 5.0f) {
            b->flags |= 8;
            fn_80265ACC(a, 0x418);
        } else if (d > 1.1920929e-07f) {
            a->euler.z += FMin(0.001f * (a->data->turnRate * a->dt), d);
        } else if (d < -1.1920929e-07f) {
            a->euler.z += FMax(-(0.001f * (a->data->turnRate * a->dt)), d);
        }
        fn_80264D5C(a);
    }
    return b->state;
}

int ShellUpdateB(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x24) || HasCondition(a->conditions, 0x25)) {
        if ((b->flags & 2) != 0) {
            return 0x28;
        }
        return 0x2A;
    }
    if (fn_8016325C(a->animState) == 4) {
        return 0x26;
    }
    if (HasCondition(a->conditions, 6) == 0) {
        return 0x26;
    }
    return b->state;
}

int ShellUpdateC(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 6) != 0) {
        return 10;
    }
    if (fn_8016325C(a->animState) != 4 && fn_8016325C(a->animState) != 5) {
        return 10;
    }
    return b->state;
}

int ShellUpdateD(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 6) != 0) {
        return 1;
    }
    if (fn_8016325C(a->animState) != 4 && fn_8016325C(a->animState) != 5) {
        return 1;
    }
    return b->state;
}

int ShellUpdateE(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 6) != 0) {
        return 0x22;
    }
    if (HasCondition(a->conditions, 0x34) == 0 && HasCondition(a->conditions, 0x35) == 0) {
        return 0x22;
    }
    return b->state;
}

int ShellUpdateF(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 6) != 0) {
        return 5;
    }
    if (fn_8016325C(a->animState) != 4 && fn_8016325C(a->animState) != 5) {
        return 5;
    }
    return b->state;
}

int ShellUpdateG(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ShellBeh* b = a->beh;
    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x30) == 0 && b->next == 0x1D) {
        b->next = 0x1E;
    }
    return b->state;
}

int ShellUpdateH(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ShellBeh* b = a->beh;
    a->f258 = 0.0f;
    a->f2B0 = 0.0f;
    fn_80264D5C(a);
    return b->state;
}

int ShellUpdateStateB(Actor* a) {
    if (a == 0) {
        return 0;
    }
    ShellBeh* b = a->beh;
    fn_80264D5C(a);
    return b->state;
}

int ShellUpdateI(Actor* a) {
    ShellBeh* b = a->beh;

    b->timer += a->dt;
    fn_80264D5C(a);
    if (b->timer > b->limit) {
        if (HasCondition(a->conditions, 0x2F)) {
            b->i58 = 1;
        }
        ConditionSetBit(a->conditions, 0x2F, 0);
    }
    if (fn_8016325C(a->animState) == 4) {
        return 3;
    }
    if (HasCondition(a->conditions, 0x3A)) {
        return 9;
    }
    if (HasCondition(a->conditions, 6)) {
        return 0x1A;
    }
    if (HasCondition(a->conditions, 0x2F) == 0 && b->i58 == 0) {
        return 0x1B;
    }
    return b->state;
}

int ShellUpdateJ(Actor* a) {
    ShellBeh* b = a->beh;

    b->timer += a->dt;
    fn_80264D5C(a);
    if (HasCondition(a->conditions, 6) != 0) {
        return 0x14;
    }
    if (fn_8016325C(a->animState) != 4 && fn_8016325C(a->animState) != 5) {
        return 0x14;
    }
    return b->state;
}

int ShellUpdateK(Actor* a) {
    ShellBeh* b = a->beh;

    b->timer += a->dt;
    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x30) != 0) {
        return 0x14;
    }
    if (HasCondition(a->conditions, 0x34) || HasCondition(a->conditions, 0x35) ||
        MemFlagIsSet(a->conditions, 0x25) || b->timer > 250.0f) {
        return 0x13;
    }
    if (fn_8016325C(a->animState) == 5) {
        return 0x13;
    }
    if (HasCondition(a->conditions, 6) != 0) {
        return 1;
    }
    return b->state;
}

int ShellUpdateL(Actor* a) {
    ShellBeh* b = a->beh;
    float chance;

    b->timer += a->dt;
    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x30) != 0) {
        return 0x15;
    }
    if (HasCondition(a->conditions, 0x34) != 0 || HasCondition(a->conditions, 0x35) != 0 ||
        MemFlagIsSet(a->conditions, 0x25) != 0) {
        return 0x15;
    }
    if (fn_8016325C(a->animState) == 5) {
        chance = 0.3f * (a->f904 / (float)a->data->i30) + 0.2f;
        if ((float)rand() / 32767.0f < chance) {
            return 0x10;
        }
        return 0xF;
    }
    if (b->timer > 1000.0f) {
        return 0x12;
    }
    if (HasCondition(a->conditions, 6) != 0) {
        return 0x15;
    }
    return b->state;
}

int ShellUpdateM(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x30) != 0) {
        return 0xC;
    }
    if (HasCondition(a->conditions, 0x37) != 0) {
        return 0xD;
    }
    if (HasCondition(a->conditions, 0x34) != 0 || HasCondition(a->conditions, 0x35) != 0 ||
        HasCondition(a->conditions, 0x3A) == 0) {
        return 0xC;
    }
    if (fn_8016325C(a->animState) == 5) {
        return 0xB;
    }
    if (HasCondition(a->conditions, 6) != 0) {
        return 0xC;
    }
    return b->state;
}

// The n-th animation of a type in the actor's animation bank.
inline int ShellFindAnim(Actor* a, u32 type, int n) {
    return fn_800A1BC8(a->data->i14, a->data->i1C, type, n, 0);
}

// Starts the three spit animations of a set on slots 2-4, blending in with the given weights and speeds, unless one
// of them is still playing.  The same block stands four times in fn_8026328C, and each copy loads the state block
// before its own null check of the actor.
inline void ShellPlaySpit(Actor* a, u32 type, Vec3* weights, Vec3* rates) {
    ShellBeh* b = a->beh;
    int anim0;
    int anim1;
    int anim2;

    if (a != 0 && fn_8008EA9C(a->anim, 2) != 1 && fn_8008EA9C(a->anim, 3) != 1 && fn_8008EA9C(a->anim, 4) != 1) {
        b->ceil = &weights->x;
        b->rate = &rates->x;
        anim0 = ShellFindAnim(a, type, 0);
        anim1 = ShellFindAnim(a, type, 1);
        anim2 = ShellFindAnim(a, type, 2);
        if (fn_8008E7D0(anim0) != 0 && fn_8008E7D0(anim1) != 0 && fn_8008E7D0(anim2) != 0) {
            ConditionSetBit(a->conditions, 0x1C, 0);
            fn_8008F4F0(a->anim, 2, b->blend[0]);
            fn_8008F4F0(a->anim, 3, b->blend[1]);
            fn_8008F4F0(a->anim, 4, b->blend[2]);
            fn_80090974(a->anim, 2, anim0, 1.0f, 0x10, (void*)fn_80260788, a);
            fn_80090974(a->anim, 3, anim1, 1.0f, 0x10, (void*)fn_80260788, a);
            fn_80090974(a->anim, 4, anim2, 1.0f, 0x10, (void*)fn_80260788, a);
        }
    }
}

// State 1: waits for the conditions that start another state, and meanwhile fires spit salvos.
extern "C" int fn_8026328C(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->next == b->state && b->f94 < 1.1920929e-07f) {
        b->timer += a->dt;
    }
    if (b->timer > 1000.0f && b->f94 < 1.1920929e-07f) {
        b->timer = 0.0f;
        b->flags |= 0x40;
    }
    fn_80264D5C(a);
    if (b->state != 1) {
        return b->state;
    }
    if (HasCondition(a->conditions, 6) != 0) {
        b->next = 0x23;
    }
    if (HasCondition(a->conditions, 0x30) != 0) {
        b->next = 0x1C;
    }
    if (HasCondition(a->conditions, 0x37) != 0) {
        return 0x27;
    }
    if (HasCondition(a->conditions, 0x2F) != 0) {
        b->next = 0x16;
    }
    if (fn_8016325C(a->animState) == 4) {
        return 3;
    }
    if (HasCondition(a->conditions, 0x3A) != 0) {
        return 9;
    }
    if (fn_8016325C(a->animState) == 5) {
        if (MemFlagIsSet(a->conditions, 0x25) == 0 && b->f94 < 1.1920929e-07f) {
            if ((float)rand() / 32767.0f > lbl_804D3704) {
                ShellPlaySpit(a, 0x1126BA1D, &gSpitWeightsA, &gSpitRatesA);
            } else {
                ShellPlaySpit(a, 0x01EC717E, &gSpitWeightsA, &gSpitRatesA);
            }
        } else if (MemFlagIsSet(a->conditions, 0x25) != 0 && b->f94 > 0.9999999f) {
            if ((float)rand() / 32767.0f < lbl_804D3704) {
                ShellPlaySpit(a, 0x6696CD04, &gSpitWeightsB, &gSpitRatesB);
            } else {
                ShellPlaySpit(a, 0xD3E716F7, &gSpitWeightsB, &gSpitRatesB);
            }
        }
    }
    return b->state;
}

int ShellUpdateN(Actor* a) {
    ShellBeh* b = a->beh;

    fn_80264D5C(a);
    if (HasCondition(a->conditions, 0x30) != 0) {
        return 0x1D;
    }
    if (fn_8016325C(a->animState) == 4) {
        return 3;
    }
    if (fn_8016325C(a->animState) == 5) {
        return 0x22;
    }
    if (HasCondition(a->conditions, 6) != 0) {
        return 0x23;
    }
    return b->state;
}

// State 0x30: dead; park both animation slots and announce it once.
int ShellEnter30(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x30;
    b->next = 0x30;
    fn_8008DE4C(a->anim, 0, b->animA, 0x10);
    fn_8008DE4C(a->anim, 1, b->animB, 0x10);
    if (HasCondition(a->conditions, 10) == 0) {
        ConditionSetBit(a->conditions, 10, 1);
        ActorPlayAnim(a->handle, 0xDC04E3D5, a->handle);
    }
    return 1;
}

int ShellEnter2F(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x2F;
    b->next = 0x30;
    ActorPlayAnim(a->handle, 0xDC04E3D5, a->handle);
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter2E(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x2E;
    b->next = 0x24;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x418);
    return 1;
}

int ShellEnter2D(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x2D;
    b->next = 0x2D;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x408);
    return 1;
}

int ShellEnter2C(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x2C;
    b->next = 0x24;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x418);
    return 1;
}

int ShellEnter2B(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->state != 0x2B) {
        b->f8C = 0.0f;
    }
    b->state = 0x2B;
    b->next = 0x2B;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x408);
    return 1;
}

int ShellEnter2A(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x2A;
    b->next = 0x2B;
    b->f6C = 0.0f;
    if (HasCondition(a->conditions, 0x24) != 0) {
        b->i3C = 0;
    } else {
        b->i3C = 1;
    }
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x418);
    b->fx = fn_8016F120(lbl_804D3740, &a->i24);
    return 1;
}

int ShellEnter29(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x29;
    b->next = 0x24;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x408);
    return 1;
}

int ShellEnter28(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x28;
    b->next = 0x24;
    b->flags |= 4;
    b->flags &= ~2;
    b->flags &= ~8;
    b->posX = a->eye.x;
    b->posY = a->eye.y;
    b->posZ = a->eye.z;
    fn_80090138(a->anim);
    b->fx = fn_8016F120(lbl_804D3740, &a->i24);
    return 1;
}

int ShellEnter27(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x27;
    b->i50 = 0xFF;
    ConditionUpdateBit(a->conditions, 4, 1);
    ConditionSetBit(a->conditions, 0x37, 1);
    b->next = 1;
    fn_8016F120(lbl_804D3754, &a->i24);
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter26(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x26;
    if (fn_8016325C(a->animState) == 4) {
        b->next = 0;
    } else {
        b->next = 0x1D;
    }
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter25(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x25;
    if (HasCondition(a->conditions, 6) != 0) {
        b->next = 0x24;
    } else {
        b->next = 0x1D;
    }
    if (a->handle != -1) {
        FxMsg m;
        m.id = a->handle;
        m.key = 0xEC1B94EE;
        m.a = 0;
        SendMsg(a->handle, 0xC14, &m);
    }
    fn_80265ACC(a, 0x410);
    fn_8016F120(lbl_804D3748, &a->i24);
    return 1;
}

int ShellEnter24(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x24;
    b->next = 0x24;
    ConditionSetBit(a->conditions, 0xE, 1);
    if (a->handle != -1) {
        FxMsg m;
        m.id = a->handle;
        m.key = 0x5A36ACDA;
        m.a = 0;
        SendMsg(a->handle, 0xC14, &m);
    }
    fn_80265ACC(a, 0x408);
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
    return 1;
}

int ShellEnter23(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x23;
    b->i50 = 0;
    if ((b->flags & 2) != 0) {
        b->next = 0x28;
    } else {
        b->next = 0x24;
    }
    fn_80265ACC(a, 0x410);
    fn_8016F120(lbl_804D3744, &a->i24);
    return 1;
}

int ShellEnter02(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 2;
    b->next = 0;
    ConditionSetBit(a->conditions, 0xE, 1);
    fn_80265ACC(a, 0x10);
    fn_8016F120(lbl_804D374C, &a->i24);
    return 1;
}

int ShellEnter1B(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x1B;
    if (HasCondition(a->conditions, 6) != 0) {
        b->next = 1;
    } else {
        b->next = 0x27;
    }
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter19(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->state != 0x19) {
        b->timer = 0.0f;
        b->i58 = 0;
        if (a->handle != -1) {
            FxMsg m;
            m.id = a->handle;
            m.key = 0x843F5271;
            m.a = 0;
            SendMsg(a->handle, 0xC14, &m);
        }
    }
    b->state = 0x19;
    b->next = 0x19;
    b->limit = (lbl_804D36E8 - lbl_804D36E4) * (a->f904 / (float)a->data->i30) + lbl_804D36E4;
    fn_80265ACC(a, 0x400);
    return 1;
}

int ShellEnter1A(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x1A;
    b->next = 0x24;
    fn_8016F120(lbl_804D3744, &a->i24);
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter18(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x18;
    b->next = 0x19;
    b->timer = 0.0f;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter17(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x17;
    b->next = 0x19;
    b->timer = 0.0f;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter16(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x16;
    b->next = 0x17;
    b->timer = 0.0f;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter12(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x12;
    b->next = 0x11;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter13(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x13;
    b->next = 0x14;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter11(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x11;
    b->next = 0x11;
    b->timer = 0.0f;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter15(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x15;
    b->next = 1;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter10(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x10;
    b->next = 0x14;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter0F(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0xF;
    b->next = 0x14;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter14(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->state == 1 || b->state == 0x13) {
        b->timer = 0.0f;
    }
    b->state = 0x14;
    b->next = 0x14;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter0E(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0xE;
    b->next = 0x14;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter0D(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0xD;
    b->next = 0x27;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter0C(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0xC;
    b->next = 1;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter0B(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0xB;
    b->next = 10;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter0A(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 10;
    b->next = 10;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter09(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 9;
    b->next = 10;
    fn_80265ACC(a, 0x10);
    return 1;
}

int ShellEnter05(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 5;
    b->next = 1;
    b->i90 = 0;
    b->f98 = 0.0f;
    ConditionUpdateBit(a->conditions, 0x25, 0);
    if (b->fx != -1) {
        fn_8016EEF4(b->fx);
        b->fx = -1;
    }
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter22(Actor* a) {
    ShellBeh* b = a->beh;

    ConditionSetBit(a->conditions, 0x36, 0);
    b->state = 0x22;
    b->next = 1;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter21(Actor* a) {
    ShellBeh* b = a->beh;

    ConditionSetBit(a->conditions, 0x36, 1);
    b->state = 0x21;
    b->next = 0x21;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter20(Actor* a) {
    ShellBeh* b = a->beh;

    ConditionSetBit(a->conditions, 0x36, 1);
    b->state = 0x20;
    b->next = 0x20;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter1F(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x1F;
    b->i50 = 0xFF;
    if (HasCondition(a->conditions, 0x35) != 0) {
        b->next = 0x21;
    } else {
        b->next = 0x20;
    }
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter1E(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x1E;
    b->next = 1;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter1D(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 0x1D;
    b->next = 0x1D;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter1C(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->state != 0x1C) {
        b->timer = 0.0f;
    }
    b->state = 0x1C;
    b->next = 0x1D;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter08(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 8;
    b->next = 1;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter07(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 7;
    b->next = 1;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter06(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 6;
    b->next = 0;
    fn_80265ACC(a, 0);
    return 1;
}

int ShellEnter04(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 4;
    b->next = 4;
    fn_80265ACC(a, 0x400);
    return 1;
}

int ShellEnter03(Actor* a) {
    ShellBeh* b = a->beh;

    b->state = 3;
    b->next = 4;
    a->f258 = 0.0f;
    a->f2B0 = 0.0f;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter01(Actor* a) {
    ShellBeh* b = a->beh;

    if (b->state != 1) {
        b->timer = 0.0f;
    }
    b->next = 1;
    b->state = 1;
    fn_80265ACC(a, 0x410);
    return 1;
}

int ShellEnter00(Actor* a) {
    ShellBeh* b = a->beh;

    b->next = 0;
    b->state = 0;
    fn_80265ACC(a, 0);
    return 1;
}

// One of the three spit animations (slots 2-4) is playing.
inline int ShellSpitPlaying(Actor* a) {
    if (fn_8008EA9C(a->anim, 2) == 1 || fn_8008EA9C(a->anim, 3) == 1 || fn_8008EA9C(a->anim, 4) == 1) {
        return 1;
    }
    return 0;
}

// Turns the root motion of this frame into the actor's horizontal velocity.  Inlined twice in fn_80264D5C, each time
// with its own matrix.
inline void ShellSetVelocity(Actor* a, Vec3* move) {
    Mtx34 m;

    ActorGetMatrix(&m, a);
    fn_800A0168(&m, &m);
    fn_800A0030(move, &m, move);
    if (a->dt > 0.0f) {
        a->f240 = move->x;
        a->f244 = move->y;
        a->f248 = move->z;
        a->f248 = 0.0f;
        float k = 1000.0f / a->dt;
        a->f240 *= k;
        a->f244 *= k;
        a->f248 *= k;
    } else {
        a->f240 = 0.0f;
        a->f244 = 0.0f;
        a->f248 = 0.0f;
    }
}

// Per-frame step shared by all states: eases the aim blend, restarts a finished state animation, turns the aim angle
// and picks its two aim poses, then animates the model and places the actor.
extern "C" void fn_80264D5C(Actor* a) {
    ShellBeh* b = a->beh;
    PlaceF place;
    Vec3 move;

    if (MemFlagIsSet(a->conditions, 0x25) != 0 || (b->flags & 0x40) != 0) {
        b->fA4 = 1.0f;
    } else {
        b->fA4 = 0.0f;
    }
    if (!ShellSpitPlaying(a)) {
        if (b->f98 < b->fA4) {
            b->f98 += 0.002f * a->dt;
            if (b->f98 > b->fA4) {
                b->f98 = b->fA4;
            }
        } else if (b->f98 > b->fA4) {
            b->f98 -= 0.002f * a->dt;
            if (b->f98 < b->fA4) {
                b->f98 = b->fA4;
            }
        }
    }
    if (1.0f == b->f98 && (b->flags & 0x40) != 0) {
        b->flags &= ~0x40;
        if (MemFlagIsSet(a->conditions, 0x25) == 0) {
            b->fA4 = 0.0f;
        }
    }
    {
        Vec3 out;
        Vec3 p0 = { 0.0f, 0.0f, 0.0f };
        Vec3 p1 = { 1.0f, 1.0f, 0.0f };

        SplineHermiteEval(b->f98, &p0, &gEaseTangentIn, &p1, &gEaseTangentOut, &out);
        b->f94 = FClamp(out.y, 0.0f, 1.0f);
    }
    b->f94 = fn_800A1394(180.0f * b->f98 - 90.0f);
    b->f94 = 0.5f * (1.0f + b->f94);
    b->f94 = FClamp(b->f94, 0.0f, 1.0f);
    fn_8008F4F0(a->anim, 1, b->f94);

    if (HasCondition(a->conditions, 0x1C) != 0 || fn_8008EA9C(a->anim, 0) == 0 || fn_8008EA9C(a->anim, 0) == 2) {
        if (HasCondition(a->conditions, 0xD) == 0 && HasCondition(a->conditions, 9) == 0 &&
            HasCondition(a->conditions, 10) == 0 && HasCondition(a->conditions, 0xB) == 0 && b->state != 0x28 &&
            b->state != 0x2B && b->state != 0x2D && b->state != 0x2E && b->state != 0x19 && b->state != 0x1C) {
            lbl_803BFB70[b->state].enter(a);
        }
        if (HasCondition(a->conditions, 0x1C) != 0 && fn_8008E964(a->anim) != 0) {
            ActorPlayAnim(a->handle, 0xB2CB0AA4, a->handle);
        }
        if (HasCondition(a->conditions, 0x1C) != 0 && HasCondition(a->conditions, 0xD) != 0 &&
            fn_8008E964(a->anim) != 0) {
            ActorPlayAnim(a->handle, 0xB2CB0AA4, a->handle);
            ConditionSetBit(a->conditions, 0x1C, 0);
            ConditionSetBit(a->conditions, 0x1D, 1);
        }
    }

    if (0.0f != a->f2B0 || 0.0f != a->f258) {
        int sign = 1;

        if ((int)(a->f2B0 - a->f258) < 0) {
            sign = -1;
        }
        SpeedApproach(a, &a->f25C, a->f2B0 - a->f258, 500.0f, 360.0f);
        a->f258 += 0.001f * (a->f25C * a->dt);
        float target = a->f2B0;
        if ((float)sign != FSign(target - a->f258) || fabsf(a->f258 - target) < 2.0f) {
            a->f258 = target;
            a->f25C = 0.0f;
        }
    }

    if ((b->flags & 0x10) != 0) {
        int pose;
        float blend;

        if (b->state == 4 || b->state == 3 || b->state == 5 || b->state == 0x15 || b->state == 9 ||
            b->state == 10 || b->state == 0xB || b->state == 0xC || b->state == 0xD || b->state == 0xE ||
            b->state == 0xF || b->state == 0x10 || b->state == 0x12 || b->state == 0x13 || b->state == 0x14) {
            float pos = (108.0f + a->f258) / 108.0f;
            int n = (int)pos;
            if (n < 0) {
                pose = 0;
            } else {
                pose = 1;
                if (n <= 1) {
                    pose = n;
                }
            }
            blend = pos - (float)pose;
        } else if (b->state == 7 || b->state == 8) {
            if (a->f258 > 0.0f) {
                pose = 0;
            } else {
                pose = 2;
            }
            blend = fabsf(a->f258) / 90.0f;
        } else {
            float pos = (90.0f + a->f258) / 45.0f;
            int n = (int)pos;
            if (n < 0) {
                pose = 0;
            } else {
                pose = 3;
                if (n <= 3) {
                    pose = n;
                }
            }
            blend = pos - (float)pose;
        }
        blend = FClamp(blend, 0.0f, 1.0f);
        fn_8008F4F0(a->anim, 0, 1.0f);
        fn_8008F4F0(a->anim, 1, blend);
        if (pose != b->i3C) {
            float time = fn_8008E5CC(a->anim, 0);
            int flags;

            b->animA = ShellFindAnim(a, lbl_803BFB70[b->state].type, pose);
            b->animB = ShellFindAnim(a, lbl_803BFB70[b->state].type, pose + 1);
            b->i3C = pose;
            fn_8008F230(a->anim, 0, 0, 0.0f);
            fn_8008F230(a->anim, 0, 0, 0.0f);
            flags = fn_8008DCDC(a->anim, 0, 0, 0);
            fn_80090974(a->anim, 0, b->animA, 1.0f, flags, (void*)lbl_803BFB70[b->state].event, a);
            fn_80090974(a->anim, 1, b->animB, 1.0f, flags, 0, 0);
            Fn800910FC(a->anim, 0, 1.0f);
            Fn8008E33C(a->anim, 0, time);
            Fn8008E33C(a->anim, 1, time);
        }
    }

    fn_800913EC(a->anim, &move, a->dt);
    int anim = ModelAnimate(a->model, (char*)a->bones, 1);
    AnimApply(a->anim, (char*)a->bones, anim, a->boneCount);
    if (HasCondition(a->conditions, 0xC) != 0) {
        if (fn_8008EA9C(a->anim, 0) != 0 && HasCondition(a->conditions, 0xC) != 0) {
            BoneGetMatrix((Mtx34*)&place, a->bones);
            MtxGetEuler(&a->euler, (Mtx34*)&place);
            PlacementToMatrix((Mtx34*)a, &place);
            Bone* bone = a->bones;
            a->eye.x = bone->pos.x;
            a->eye.y = bone->pos.y;
            a->eye.z = bone->pos.z;
            bone = a->bones;
            a->i24 = (int)bone->pos.x;
            a->i28 = (int)bone->pos.y;
            a->i2C = (int)bone->pos.z;
        }
        ModelSetMatrix(a->model, 0, (char*)a->bones);
    } else if (HasCondition(a->conditions, 0xD) != 0) {
        float ground = fn_800CC2D0(a, 0, 0, 0);

        if (-999999.0f != ground) {
            a->eye.z = ground + a->bones->pos.z;
            a->bones->pos.z = 0.0f;
        }
        ShellSetVelocity(a, &move);
        MtxSetEuler((Mtx34*)&place, &a->euler);
        place.pos.x = (float)a->i24;
        place.pos.y = (float)a->i28;
        place.pos.z = (float)a->i2C;
        PlacementToMatrix((Mtx34*)a, &place);
        Bone* bone = a->bones;
        bone->pos.x = 0.0f;
        bone->pos.y = 0.0f;
        bone->pos.z = 0.0f;
        ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->bones);
    } else {
        Vec3 pitch;

        if (b->state != 0x28 && b->state != 0x2E) {
            float ground = fn_800CC2D0(a, 0, 0, 0);

            if (-999999.0f != ground) {
                a->eye.z = ground + a->bones->pos.z;
                b->ground = ground;
            }
        } else {
            a->eye.z = b->ground + a->bones->pos.z;
        }
        a->i2C = (int)a->eye.z;
        Bone* bone = a->bones;
        bone->pos.x = 0.0f;
        bone->pos.y = 0.0f;
        bone->pos.z = 0.0f;
        if (a->f284 > 1.1920929e-07f) {
            a->euler.z += FMin(0.001f * (a->data->turnRate * a->dt), a->f284);
        } else if (a->f284 < -1.1920929e-07f) {
            a->euler.z += FMax(-(0.001f * (a->data->turnRate * a->dt)), a->f284);
        }
        if (HasCondition(a->conditions, 0) != 0) {
            ShellSetVelocity(a, &move);
        }
        EulerNormalize(&a->euler, &a->euler);
        Vec3Set(&pitch, a->euler.z, 0.0f, 0.0f);
        EulerNormalize(&pitch, &pitch);
        MtxSetEuler((Mtx34*)&place, &pitch);
        place.pos.x = (float)a->i24;
        place.pos.y = (float)a->i28;
        place.pos.z = (float)a->i2C;
        PlacementToMatrix((Mtx34*)a, &place);
        ModelSetMatrix(a->model, (Mtx34*)&place, (char*)a->bones);
    }
}

// Starts the animations of the current state on slots 0 and 1: two variants of the state's animation set, blended by
// the aim (states with fewer than three variants do not blend).
extern "C" void fn_80265ACC(Actor* a, int flags) {
    ShellBeh* b = a->beh;
    int play = 1;
    float speed;
    float blend;

    if ((flags & 0x400) != 0) {
        play = 1;
        flags &= ~0x400;
    }
    if (HasCondition(a->conditions, 0xC) != 0) {
        ConditionSetBit(a->conditions, 0xC, 0);
        ConditionSetBit(a->conditions, 0xE, 1);
        fn_8008F4E8(a->anim, 0);
        fn_8008F378(a->anim);
        fn_8008F4EC(a->anim, 0);
    }
    speed = 1.0f;
    b->flags &= ~0x10;
    int animA = ShellFindAnim(a, 0x6A55B03C, b->i90);
    int animB = ShellFindAnim(a, 0x2B849BEF, b->i90);
    if (b->state == 0x25) {
        speed = lbl_804D3730;
    }
    if (play != 0) {
        if (b->state == 1) {
            animA = ShellFindAnim(a, 0x6A55B03C, b->i90);
            animB = ShellFindAnim(a, 0x2B849BEF, b->i90);
        } else if (b->state == 0x16) {
            animA = ShellFindAnim(a, 0xD2FE0D21, lbl_804D54FC);
            animB = ShellFindAnim(a, 0x087E4586, lbl_804D54FC);
        } else if (b->state == 0x1C) {
            animA = ShellFindAnim(a, 0xCDC93FA1, lbl_804D54FC);
            animB = ShellFindAnim(a, 0x485013DC, lbl_804D54FC);
        } else if (b->state == 3 || b->state == 4 || b->state == 5 || b->state == 0xC || b->state == 0xD ||
                   b->state == 9 || b->state == 10 || b->state == 0xB) {
            float pos;
            int pose;

            b->flags |= 0x10;
            pos = (108.0f + a->f258) / 108.0f;
            pose = IClamp((int)pos, 0, 1);
            blend = pos - (float)pose;
            if (blend < 0.0f) {
                blend = 0.0f;
            } else if (blend > 1.0f) {
                blend = 1.0f;
            }
            animA = ShellFindAnim(a, lbl_803BFB70[b->state].type, pose);
            animB = ShellFindAnim(a, lbl_803BFB70[b->state].type, pose + 1);
        } else if (b->state == 0x1E) {
            animA = ShellFindAnim(a, lbl_803BFB70[b->state].type, 0);
            animB = ShellFindAnim(a, lbl_803BFB70[b->state].type, 1);
        } else {
            animA = ShellFindAnim(a, lbl_803BFB70[b->state].type, lbl_804D54FC);
            animB = ShellFindAnim(a, lbl_803BFB70[b->state].type, lbl_804D54FC);
        }
    }
    // Retail looks up these animations too, but does not use the results.
    ShellFindAnim(a, 0x239825, b->flags & 1);
    if (b->state == 0x2A || b->state == 0x2B || b->state == 0x2C || b->state == 0x2D) {
        blend = 0.0f;
        b->flags &= ~0x10;
        ShellFindAnim(a, lbl_803BFB70[b->state].type, b->i3C);
        speed = lbl_804D36D8;
    } else if (AnimBankGetSetCount(a->data->i14, a->data->i1C, lbl_803BFB70[b->state].type) < 3) {
        blend = 0.0f;
        b->flags &= ~0x10;
        ShellFindAnim(a, lbl_803BFB70[b->state].type, 0);
    } else if (b->state == 0x16) {
        blend = 0.0f;
        b->flags &= ~0x10;
        ShellFindAnim(a, lbl_803BFB70[b->state].type, lbl_804D54FC);
    }
    if (fn_8008E7D0(animB) != 0) {
        ConditionSetBit(a->conditions, 0x1C, 0);
    }
    ConditionSetBit(a->conditions, 0, play != 0);
    if (HasCondition(a->conditions, 0xE) != 0) {
        fn_8008F230(a->anim, 0, 0, 0.0f);
        fn_8008F230(a->anim, 1, 0, 0.0f);
        fn_8008F230(a->anim, 2, 0, 0.0f);
        fn_8008F230(a->anim, 3, 0, 0.0f);
        fn_8008F230(a->anim, 4, 0, 0.0f);
        ConditionSetBit(a->conditions, 0xE, 0);
    } else {
        fn_8008F230(a->anim, 0, 1, lbl_804D54F8);
        fn_8008F230(a->anim, 1, 1, lbl_804D54F8);
        fn_8008F230(a->anim, 2, 0, 0.0f);
        fn_8008F230(a->anim, 3, 0, 0.0f);
        fn_8008F230(a->anim, 4, 0, 0.0f);
    }
    if ((animA != b->animA || animB != b->animB || b->state == 0x1D || b->i40 != 0) && play != 0) {
        b->animA = animA;
        b->animB = animB;
        b->i40 = 0;
        if (b->state != 1) {
            fn_80090974(a->anim, 0, animA, speed, flags | 8, (void*)lbl_803BFB70[b->state].event, a);
            fn_80090974(a->anim, 1, animB, speed, flags | 8, 0, 0);
        } else {
            fn_80090974(a->anim, 0, animA, speed, flags | 8, (void*)ShellCrabEvent, a);
            fn_80090974(a->anim, 1, animB, speed, flags | 8, 0, 0);
        }
    }
    fn_8008F4F0(a->anim, 0, 1.0f);
    if (b->state == 1 || b->state == 0x16 || b->state == 0x1C || b->state == 0x1E || b->state == 0x23) {
        fn_8008F4F0(a->anim, 1, b->f94);
    } else {
        fn_8008F4F0(a->anim, 1, blend);
    }
}

// Touch damage: when the bounding boxes overlap, hit the other actor away from the crab.
int ShellCrabHitCb(u32 unused, Actor* other, void* owner) {
    if (other == 0 || owner == 0) {
        return 0;
    }
    Actor* self = (Actor*)owner;
    char boxA[24];
    char boxB[24];
    Mtx34 mA;
    Mtx34 mB;

    fn_8016D864(boxA, self->ptr40);
    fn_8016D864(boxB, other->ptr40);
    ActorGetMatrix(&mA, self);
    ActorGetMatrix(&mB, other);
    if (fn_80018674(boxA, &mA, boxB, &mB) != 0) {
        HitInfo hit;

        memset(&hit, 0, 0x5C);
        hit.source = self->handle;
        hit.force = 800.0f * (0.001f * self->dt);
        hit.key = 0x53D456BE;
        hit.f4C = 10.0f;
        hit.f50 = 1.5f;
        hit.pos[0] = self->i24;
        hit.pos[1] = self->i28;
        hit.pos[2] = self->i2C;
        hit.dir[0] = hit.pos[0] - other->i24;
        hit.dir[1] = hit.pos[1] - other->i28;
        hit.dir[2] = hit.pos[2] - other->i2C;
        fn_800E0CB8(hit.dir, hit.dir);
        hit.back[0] = -hit.dir[0];
        hit.back[1] = -hit.dir[1];
        hit.back[2] = -hit.dir[2];
        SendMsg(other->handle, 0x407, &hit);
    }
    return 1;
}
