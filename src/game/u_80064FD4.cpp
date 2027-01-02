// u_80064FD4.cpp: the Player class implementation (0x80064FD4-0x80067FF8).
// Player update/movement, its pad input handling, the possession and action sub-updates, and the
// model/bone pose blending. Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;

// A 0x48-byte pose record copied around by fn_80067558.
struct Pose48 {
    u32 w[18];
};

// Movement tuning record reached through Player+0x738.
struct MoveCfg {
    char pad00[0x30];
    float speed;        // 0x030
    float unk34;        // 0x034
    char pad38[4];
    float angle;        // 0x03C
    float stepRate;     // 0x040: step-cycle units per ms at speed 1
    float bobDiv;       // 0x044: divides the sine for the vertical bob (0 = no bob)
    float swayDiv;      // 0x048: the same for the sideways sway
};

// The object the player possesses, and the player's handle to it (0x26E4).
struct PossessedObject {
    char pad00[0x30];
    float unk30;        // 0x030
    float unk34;        // 0x034
    float unk38;        // 0x038
    float unk3C;        // 0x03C
    char pad40[0x14];
    float unk54;        // 0x054: extra push velocity
};

struct PossessedHost {
    char pad00[0x38];
    u32 flags38;        // 0x038 (type byte in the top 8 bits)
    char pad3C[0x48];
    PossessedObject* obj; // 0x084
};

// Host object queried by PlayerQueryPlace (its first field is the possessed object).
struct QueryObj {
    char pad00[0x38];
    int id;             // 0x038
};

struct PlaceQueryOwner {
    void* obj;          // 0x000
    char pad04[0x18];
    Vec3 rot;           // 0x01C
    Vec3 pos;           // 0x028
};

// One bone record of a model (0x1C bytes).
struct PlayerBone {
    char pad00[0x10];
    Vec3 pos;           // 0x10
};

// Payload of message 0x412: an asset handle going in, a position coming back (0x40 bytes).
struct PlayerAimQuery {
    int unk00;
    int asset;          // 0x04
    char pad08[0x2C];
    IVec3 pos;          // 0x34
};

// Raw pad input state at Player+0x40 (six 32-bit samples).
struct PadState {
    int v[6];
};

struct Player {
    void Update(float dt);
    void UpdateMove(float dt);

    char pad0[0x24];
    IVec3 pos;          // 0x024: 20.12 fixed point
    char pad30[8];
    int handle;         // 0x38
    char pad3C[4];
    PadState* pad;      // 0x040
    char pad44[0xC];
    u32 flags;          // 0x50
    int model54;        // 0x54
    int model58;        // 0x58
    char pad5C[0x128];
    int model;          // 0x184
    char pad188[0x38];
    PlaceF place;       // 0x1C0
    Vec3 offset;        // 0x1F0
    Vec3 unk1FC;        // 0x1FC
    float unk208;       // 0x208
    float unk20C;       // 0x20C
    float unk210;       // 0x210
    float unk214;       // 0x214
    float unk218;       // 0x218
    float unk21C;       // 0x21C
    float unk220;       // 0x220
    float unk224;       // 0x224
    float unk228;       // 0x228
    float unk22C;       // 0x22C
    float unk230;       // 0x230
    float unk234;       // 0x234
    float unk238;       // 0x238
    float unk23C;       // 0x23C
    char pad240[0xC];
    float unk24C;       // 0x24C
    char pad250[4];
    u32 flags254;       // 0x254
    float unk258;       // 0x258: target of 0x25C
    float unk25C;       // 0x25C
    float stepPhase;    // 0x260: step/bob cycle, sine table units
    float swayPhase;    // 0x264: the same for the hover sway
    float unk268;       // 0x268
    int unk26C;         // 0x26C
    float unk270;       // 0x270
    int unk274;         // 0x274
    float unk278;       // 0x278
    float unk27C;       // 0x27C
    float unk280;       // 0x280
    float unk284;       // 0x284
    float unk288;       // 0x288
    PlaceF anim;        // 0x28C
    void* unk2BC;       // 0x2BC
    Mtx34 unk2C0;       // 0x2C0
    char pad2F0[0xC];
    int unk2FC;         // 0x2FC
    int unk300;         // 0x300
    char pad304[0x2C];
    int unk330;         // 0x330
    int unk334;         // 0x334
    char pad338[0x58];
    float unk390;       // 0x390
    float unk394;       // 0x394
    float unk398;       // 0x398
    char pad39C[0x1EC];
    int unk588;         // 0x588
    char pad58C[0x14];
    float unk5A0;       // 0x5A0
    char pad5A4[0x6C];
    float unk610;       // 0x610
    char pad614[0x10];
    int unk624;         // 0x624
    char pad628[0x28];
    Vec3 vel;           // 0x650
    char pad65C[0x20];
    float unk67C;       // 0x67C
    float unk680;       // 0x680
    float unk684;       // 0x684
    Vec3 unk688;        // 0x688
    char pad694[0xA4];
    MoveCfg* unk738;    // 0x738
    int unk73C;         // 0x73C
    char pad740[0xC];
    int unk74C;         // 0x74C
    int unk750;         // 0x750
    char pad754[0x50];
    int state;          // 0x7A4
    char pad7A8[0xC];
    u32 flags7B4;       // 0x7B4
    char pad7B8[0x28];
    int unk7E0;         // 0x7E0
    char pad7E4[0xAD0];
    int bone;           // 0x12B4
    char pad12B8[0x148];
    PlayerBone* bones1400; // 0x1400
    char pad1404[8];
    PlayerBone* bones140C; // 0x140C
    char pad1410[0x78];
    float unk1488;      // 0x1488
    char pad148C[8];
    float unk1494;      // 0x1494
    char pad1498[0x7FC];
    int unk1C94;        // 0x1C94
    char pad1C98[0x10];
    int state1CA8;      // 0x1CA8
    char pad1CAC[4];
    int unk1CB0;        // 0x1CB0
    char pad1CB4[0xD4];
    int unk1D88;        // 0x1D88
    char pad1D8C[0x34];
    int unk1DC0;        // 0x1DC0
    int unk1DC4;        // 0x1DC4
    int unk1DC8;        // 0x1DC8
    int unk1DCC;        // 0x1DCC
    char pad1DD0[0x8F4];
    u32* hostType[2];   // 0x26C4
    char pad26CC[0x18];
    PossessedHost* unk26E4; // 0x26E4
};

// The standalone model/animation context set up by fn_80067D80.
struct RawQuat {
    u32 w[4];
};

struct ModelCtx {
    void* model;        // 0x000
    RawQuat rot0;       // 0x004
    RawQuat rot14;      // 0x014
    RawQuat rot24;      // 0x024
    float unk34;        // 0x034
    int unk38;          // 0x038
    Mtx34 mtx;          // 0x03C
    float unk6C;        // 0x06C
    float unk70;        // 0x070
    float unk74;        // 0x074
    float unk78;        // 0x078
    float unk7C;        // 0x07C
    float unk80;        // 0x080
    float unk84;        // 0x084
    float unk88;        // 0x088
    float unk8C;        // 0x08C
    float unk90;        // 0x090
    float unk94;        // 0x094
    float unk98;        // 0x098
    float unk9C;        // 0x09C
    float unkA0;        // 0x0A0
    float unkA4;        // 0x0A4
    float unkA8;        // 0x0A8
    float unkAC;        // 0x0AC
    float unkB0;        // 0x0B0
    int unkB4;          // 0x0B4
    float unkB8;        // 0x0B8
    u16 unkBC;          // 0x0BC
    char padBE[6];
    void* unkC4;        // 0x0C4
    char padC8[4];
    int unkCC;          // 0x0CC
    int unkD0;          // 0x0D0
    float unkD4;        // 0x0D4
    float unkD8;        // 0x0D8
    float unkDC;        // 0x0DC
    float unkE0;        // 0x0E0
    float unkE4;        // 0x0E4
    int unkE8;          // 0x0E8
    float unkEC;        // 0x0EC
    int unkF0;          // 0x0F0
    float unkF4;        // 0x0F4
    float unkF8;        // 0x0F8
    float unkFC;        // 0x0FC
    float unk100;       // 0x100
    char pad104[0x34];
    void* unk138;       // 0x138
    PlaceF place13C;    // 0x13C
};

struct Actor;
void* ZoneGetLinked(Actor* a);   // 0x800D1BE0

void MtxSetEuler(Mtx34* m, const Vec3* rot);                     // 0x8009FAC0
void BoneSetMatrix(void* bone, Mtx34* m);                  // 0x800A0AC4
void BoneGetMatrix(Mtx34* m, void* bone);                  // 0x800A0EF0
void ActorGetMatrix(Mtx34* m, const Actor* a);                   // 0x8009ED70
void PlacementToMatrix(Mtx34* m, const PlaceF* p);               // 0x8009EF04
void RadToFixed(IVec3* out, const Vec3* in);                     // 0x8016D220
void VecSwapXY2(IVec3* out, IVec3* in);                    // 0x8016D18C
void MakeVec(IVec3* out, int x, int y, int z);             // 0x8016D430
int PadPressed(int, int, int);                             // 0x800DC930

// Action names that open the unit's string pool in retail (0x80342C20); unreferenced in the DOL.
static const char* sPlayerActionNames[] = {"POSSESS",    "GHOSTACTION", "SLIP",     "HIJACK", "HOSTACTION",
                                           "EXCHANGE",   "H_HIJACK",    "TALK",     "SCAN"};

extern "C" {
int SendMsg(int to, int msg, void* data);
void C_QUATSlerp(const Quat* p, const Quat* q, Quat* r, float t); // 0x8030D4D0
void fn_8016D68C(Vec3* dst, Vec3* src);                    // 0x8016D68C
void fn_8016D648(Vec3* out, Vec3* a, Vec3* b);             // 0x8016D648
void fn_8016D6A8(void* p);                                 // 0x8016D6A8
void fn_800F94F8(int model, int frame);                    // 0x800F94F8
void* fn_800F9724(Mtx34* m, void* arg);                    // 0x800F9724
void fn_800F96E0(void* model);                             // 0x800F96E0
void fn_800F9578(void* model, void* p);                    // 0x800F9578
void* fn_800C9874(void* p, void* arg);                     // 0x800C9874
void fn_8009F028(void* out, void* vec);                    // 0x8009F028
void fn_800A0420(void* out, void* m);                      // 0x800A0420
int fn_80049634();                                         // 0x80049634
void fn_800C9830(void* p);                                 // 0x800C9830
void fn_800C97EC(void* p);                                 // 0x800C97EC
void fn_8001BA6C(void* p);                                 // 0x8001BA6C
float fn_800D8BE4(int, int, int, int);                     // 0x800D8BE4
void fn_800A0168(Mtx34* out, Mtx33* m);                    // 0x800A0168
void fn_800A0030(Vec3* out, void* m, Vec3* v);             // 0x800A0030
float fn_800A1394(float x);                                // 0x800A1394
float fn_800A1418(float x);                                // 0x800A1418
void fn_800A025C(Vec3* out, Mtx34* m, int col);              // 0x800A025C
void fn_800A02C0(Mtx34* m, Vec3* v, int col);              // 0x800A02C0
void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);          // 0x8009FC6C
void fn_8009F63C(void* out, void* src);                    // 0x8009F63C
float fn_800E1020(Vec3* v);                                // 0x800E1020
void fn_800E1098(Vec3* out, Vec3* in, float length);        // 0x800E1098
int fn_8001ACD4(Player* p, Vec3* cur, Vec3* a, Vec3* b, Vec3* c,
                Vec3* vel, int flags, int (*cb)(void*, Vec3*),
                Vec3* out);                                // 0x8001ACD4
void fn_8009F7A8(Mtx33* out, Vec3* v);                     // 0x8009F7A8
int fn_800A1624(int angle);                                // 0x800A1624
int fn_800201E4(void* actor, Vec3* seg, int flags, int (*cb)(Pose48*, Pose48*), Pose48* out); // 0x800201E4
void fn_800E0E9C(int* out, int* in, int length);           // 0x800E0E9C
void fn_800CB8BC(Player* p, u32* type, int a, int kind);   // 0x800CB8BC
int rand(void);
}
void PlayerResetGunTimer(void* owner);

// C++-mangled engine helpers.
u8* ModelAnimate(int model, char* bones, int a);           // 0x8003AA9C
void ModelSetMatrix(int model, Mtx34* m, char* bones);     // 0x8003A66C
void LinkInfoInit(void* info);
void Vec3Set(Vec3* v, float x, float y, float z);
void DebugPrintf(const char* format, ...);
int PlayerInHost(Actor* a);                                // 0x80049750
void ActorAim(int* out, const Actor* a, int idx);                // 0x8009F700
float fn_80017084(float angle);                            // 0x80017084

// Other functions of this file (forward declarations; the base at 0x80064FD4 calls the later ones).
void PlayerPoseUpdate(Player* p, float dt);                // 0x800666B4
void PlayerGroundMove(Player* p, float dt);                // 0x800656EC
void PlayerAirMove(Player* p, float dt);                   // 0x80065F58
void PlayerAnimOffUpdate(Player* p, float dt);             // 0x80065F48
void PlayerModelUpdate(Player* p);                         // 0x8006766C
void PlayerStepMove(Player* p, float dt);                  // 0x800653B4
void PlayerExtraMove(Player* p, float dt);                 // 0x800652E0
void PlayerSetTurnPreset(Player* p, int mode);             // 0x800665B8
int PlayerQueryPlace(void* owner, Vec3* out);              // 0x8006660C
int Pose48Copy(Pose48* src, Pose48* dst);                  // 0x80067558
void PlayerClearBlend(Player* p);                          // 0x800675F0
void PlayerBeginBlend(Player* p, PlaceF* src, float f);    // 0x800675FC
void PlayerNoOp();                                         // 0x80067D60
void PlayerResetOffset(Player* p);                         // 0x80067D64
void ModelCtxInit(ModelCtx* p, Vec3* src, int unused, Actor* actor, void* arg); // 0x80067D80
void PlayerStaticInit();                                   // 0x80067FE4

// File-scope state, retail .sdata (writable tuning values).
static const Vec3 sPushVec = {0.0f, -1000.0f, 200.0f};  // 0x80342C08
static const Vec3 sZeroVec = {0.0f, 0.0f, 0.0f};        // 0x80342C14
static float sCfg00 = 5.0f;      // 0x804D2818
static float sCfg01 = 7.0f;      // 0x804D281C
static float sCfg02 = 8.0f;      // 0x804D2820
static float sCfg03 = 10.0f;     // 0x804D2824
static float sCfg04 = 10.0f;     // 0x804D2828
static float sCfg05 = 10.0f;     // 0x804D282C
static float sCfg06 = 200.0f;    // 0x804D2830
static float sCfg07 = 350.0f;    // 0x804D2834
static float sCfg08 = 60.0f;     // 0x804D2838
static float sCfg09 = 80.0f;     // 0x804D283C
static float sCfg10 = 50.0f;     // 0x804D2840
static float sCfg11 = 50.0f;     // 0x804D2844
static float sCfg12 = 0.01f;     // 0x804D2848
static float sCfg13 = 0.005f;    // 0x804D284C
static float sCfg14 = 0.5f;      // 0x804D2850
static float sCfg15 = 7.0f;      // 0x804D2854
static float sCfg16 = 0.5f;      // 0x804D2858
static float sCfg17 = -3000.0f;  // 0x804D285C
static float sCfg18 = 0.00001f;  // 0x804D2860
static float sCfg19 = 0.0004f;   // 0x804D2864
static float sCfg20 = 85.0f;     // 0x804D2868
static float sCfg21 = 0.00015f;  // 0x804D286C
static float sCfg22 = 1000.0f;   // 0x804D2870
static float sCfg23 = 500.0f;    // 0x804D2874
static int sFlagPair[2] = {1, 0}; // 0x804D2878

static Vec3 sHeadOffset = {2.8f, 17.0f, -9.4f};   // 0x80394158 (.data)
static Vec3 sLastHead;                             // 0x80420038 (.bss)

// Retail .sbss state.
static int sUnk44B0;     // 0x804D44B0 (air control enable flag)
static float sUnk44B4;   // 0x804D44B4
static float sUnk44B8;   // 0x804D44B8
static float sUnk44BC;   // 0x804D44BC
static float sUnk44C0;   // 0x804D44C0
static float sCfg07Copy; // 0x804D44C4
static float sCfg09Copy; // 0x804D44C8
static int sLiftActive;   // 0x804D44CC
static float sUnk44D0;   // 0x804D44D0
static float sAngleX;    // 0x804D44E4
static float sAngleZ;    // 0x804D44E8

// Name query (message 0x41E). Retail loads the target before constructing the reply String, so the query is an
// inline taking the target and the hash.
static inline int PlayerQueryName(int target, unsigned long hash) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    return *(int*)&q.result;
}

void Player::Update(float dt) {
    Vec3 v;
    Quat qOut;
    Quat qTgt;
    Quat qCur;
    PlaceF p;
    float px, py, pz;
    float ox, oy, oz, ratio, inv;

    if (state != 0xC && !(flags & 0x8000)) {
        PlayerModelUpdate(this);
    }
    unk1FC.x = 0.0f;
    unk1FC.y = 0.0f;
    unk1FC.z = 0.0f;
    fn_8016D68C(&v, &unk688);
    if (!(flags & 4)) {
        PlayerPoseUpdate(this, dt);
        PlayerGroundMove(this, dt);
        PlayerAirMove(this, dt);
    }
    fn_8016D648(&v, &v, &offset);
    if (!(flags & 0x60000)) {
        px = place.pos.x;
        py = place.pos.y;
        pz = place.pos.z;
        MtxSetEuler((Mtx34*)&place.rot, &v);
        place.pos.x = px;
        place.pos.y = py;
        place.pos.z = pz;
    }
    fn_800F94F8(model, (int)unk238);
    float v238 = unk238;
    if (v238 < unk23C) {
        unk238 = dt * unk278 + v238;
        if (unk238 > unk23C) {
            unk238 = unk23C;
        }
    } else {
        unk238 = v238 - dt * unk278;
        if (unk238 < unk23C) {
            unk238 = unk23C;
        }
    }
    unk23C = 0.0f;
    float limit = unk284;
    if (limit) {
        float t = unk288 + dt;
        t = (t < limit) ? t : limit;
        unk288 = t;
        if (unk288 == unk284) {
            unk284 = 0.0f;
        } else {
            p = place;
            ratio = unk288 / unk284;
            inv = 1.0f - ratio;
            ox = anim.pos.x * inv + p.pos.x * ratio;
            oy = anim.pos.y * inv + p.pos.y * ratio;
            oz = anim.pos.z * inv + p.pos.z * ratio;
            BoneSetMatrix(&qCur, (Mtx34*)&p.rot);
            BoneSetMatrix(&qTgt, (Mtx34*)&anim.rot);
            C_QUATSlerp(&qTgt, &qCur, &qOut, ratio);
            BoneGetMatrix((Mtx34*)&p.rot, &qOut);
            p.pos.x = ox;
            p.pos.y = oy;
            p.pos.z = oz;
            place = p;
        }
    }
}

// Extra external-push velocity, then the possession movement update.
void PlayerExtraMove(Player* p, float dt) {
    Vec3 v;
    Mtx34 m;

    if (fn_80049634() != 0) {
        if (p->unk26E4->obj->unk54 != 0.0f) {
            fn_800A0168(&m, &p->place.rot);
            float f = p->unk26E4->obj->unk54;
            v.x = 0.0f;
            v.y = f;
            v.z = 0.0f;
            fn_800A0030(&v, &m, &v);
            p->unk1FC.x += v.x;
            p->unk1FC.y += v.y;
            p->unk1FC.z += v.z;
        }
    }
    PlayerStepMove(p, dt);
}

// Stepping-stone / climbing move: while in state 0x1CA8 == 1, move relative to the pad and
// tilt the host placement, else turn the effect off.
// Retail evaluates the three values right to left before storing them (PlayerStepMove).
static inline void StepSet(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

void PlayerStepMove(Player* p, float dt) {
    Mtx34 rotX;
    Mtx34 rotZ;
    Mtx34 tmp;
    Mtx34 m34;
    PlaceF out;
    Vec3 axis;
    Vec3 axis2;

    if (p->state1CA8 == 1) {
        Vec3 off = {0.0f, 0.0f, 0.0f};
        off.y = sCfg17;
        if (sLiftActive == 0) {
            fn_800C9830((void*)p->unk2BC);
            sLiftActive = 1;
            fn_8001BA6C(&p->pos);
        }
        if (PadPressed(0, 0, 10)) {
            sCfg17 += dt;
        } else if (PadPressed(0, 0, 11)) {
            sCfg17 -= dt;
        }
        sAngleX = 0.1f * (dt * fn_800D8BE4(0, 0, 3, 0)) + sAngleX;
        StepSet(&axis, 1.0f, 0.0f, 0.0f);
        fn_800A02C0(&rotX, &axis, 0);
        StepSet(&axis, 0.0f, fn_800A1418(sAngleX), fn_800A1394(sAngleX));
        fn_800A02C0(&rotX, &axis, 1);
        StepSet(&axis, 0.0f, -fn_800A1394(sAngleX), fn_800A1418(sAngleX));
        fn_800A02C0(&rotX, &axis, 2);

        sAngleZ = 0.1f * (dt * fn_800D8BE4(0, 0, 0, 0)) + sAngleZ;
        StepSet(&axis2, fn_800A1418(sAngleZ), fn_800A1394(sAngleZ), 0.0f);
        fn_800A02C0(&rotZ, &axis2, 0);
        StepSet(&axis2, -fn_800A1394(sAngleZ), fn_800A1418(sAngleZ), 0.0f);
        fn_800A02C0(&rotZ, &axis2, 1);
        StepSet(&axis2, 0.0f, 0.0f, 1.0f);
        fn_800A02C0(&rotZ, &axis2, 2);

        fn_8009FC6C(&rotZ, &rotZ, &rotX);
        fn_800A0030(&off, &rotZ, &off);
        Vec3 world;
        fn_8009F63C(&tmp, p);
        ActorGetMatrix(&m34, (Actor*)&tmp);
        fn_800A0030(&world, &m34, &off);
        Vec3 neg;
        neg.x = -world.x;
        neg.y = -world.y;
        neg.z = -world.z;
        fn_8009F7A8(&out.rot, &neg);
        out.pos.x = p->unk67C + world.x;
        out.pos.y = p->unk680 + world.y;
        out.pos.z = p->unk684 + world.z;
        PlacementToMatrix(&p->unk2C0, &out);
    } else if (sLiftActive != 0) {
        fn_800C97EC((void*)p->unk2BC);
        sLiftActive = 0;
        fn_8001BA6C(0);
    }
}

// Retail's "bge; b; fmr" shape after storing the new speed: inlines with two returns.
static inline float SpeedCap(float v, float max) {
    if (v < max) {
        return v;
    }
    return max;
}

static inline float SpeedFloor(float v, float min) {
    if (v > min) {
        return v;
    }
    return min;
}

// Ground movement: picks a speed target from the stick and the state, moves the player
// forward and clamps it against the walkable bounds.
void PlayerGroundMove(Player* p, float dt) {
    Vec3 dir;
    fn_8016D6A8(&dir);

    if (p->state1CA8 == 1) {
        return;
    }

    PossessedHost* host = p->unk26E4;
    float speed;
    int limit;
    if (host != 0 && (int)(host->flags38 >> 24) == 1) {
        PossessedObject* obj = host->obj;
        float ratio = obj->unk38 / 4096.0f;
        speed = 360.0f * ratio;
        limit = (int)obj->unk34;
        if (limit < 0) {
            limit = (int)p->unk738->angle;
        }
        if (limit > 90) {
            limit = 90;
        }
        if (speed < 0.0f) {
            speed = p->unk738->speed;
        }
    } else {
        speed = p->unk738->speed;
        limit = (int)p->unk738->angle;
    }

    if (p->unk1C94 != 0) {
        u32 bit = p->flags & 0x100000;
        if (p->unk1DCC != 0) {
            speed *= 0.5f;
        } else if (ZoneGetLinked((Actor*)p) != 0) {
            int go = 0;
            if (p->unk1DC0 != 0) {
                if (bit == 0) {
                    go = 1;
                } else if (p->unk1DC4 != 0) {
                    go = 1;
                }
            } else if (p->unk1DC4 != 0 && bit != 0) {
                go = 1;
            }
            if (go && p->unk1DC8 != 0 && p->unk1D88 != 0) {
                speed *= 0.5f;
            }
        }
    }

    if (p->unk394 == 0.0f) {
        p->unk24C = 0.0f;
    } else if (p->unk73C != 3) {
        p->unk24C = 0.0f;
    } else if (p->unk390 != 0.0f) {
        p->unk24C = 0.0f;
    } else {
        p->unk24C += dt;
    }

    float mag = p->unk398;
    if (mag < 0.0f) {
        if (p->unk21C > 0.0f) {
            p->unk228 = 0.00015f;
            p->unk22C = 1000.0f;
            p->unk230 = sUnk44D0;
            p->unk234 = 500.0f;
        }
    } else if (p->unk21C < 0.0f) {
        p->unk228 = 0.00015f;
        p->unk22C = 1000.0f;
        p->unk230 = sUnk44D0;
        p->unk234 = 500.0f;
    }

    switch (p->unk7E0) {
    case 1:
        mag *= sUnk44BC;
        break;
    case 2:
        mag *= sUnk44C0;
        break;
    case 3:
        mag *= 0.4f;
        break;
    case 4:
        mag *= sUnk44B4;
        break;
    case 5:
        mag *= sUnk44B8;
        break;
    }

    if (p->unk334 != 0) {
        float a = p->unk394;
        if (p->flags254 & 1) {
            a = -a;
        }
        if (a < -0.6f) {
            mag = (0.6f + a) / 0.39999998f;
        } else if (a > 0.6f) {
            mag = (a - 0.6f) / 0.39999998f;
        } else {
            mag = 0.0f;
        }
        mag += p->unk5A0;
    }
    p->unk21C = mag;

    float target;
    if (p->unk330 != 0 && p->unk398 == 0.0f) {
        float a = p->unk394;
        if (p->flags254 & 1) {
            a = -a;
        }
        dir.x = a * (float)limit;
        p->offset.x = (dir.x - p->offset.x) * (p->unk280 * dt) + p->offset.x;
    } else if (p->unk588 == 8) {
        dir.x = 0.0f;
        p->offset.x = (dir.x - p->offset.x) * (p->unk280 * dt) + p->offset.x;
    } else {
        if (mag - p->unk5A0 != 0.0f) {
            PlayerResetGunTimer((Actor*)p);
            p->unk24C = 0.0f;
        }

        target = speed * mag;
        if (target == 0.0f) {
            if (p->unk214 == 0.0f) {
                p->unk218 = p->unk738->unk34;
                p->unk228 = 0.00015f;
                p->unk22C = 1000.0f;
                p->unk230 = sUnk44D0;
                p->unk234 = 500.0f;
            } else {
                p->unk218 = p->unk220;
            }
        } else if (p->unk224 == 0.0f) {
            p->unk218 = p->unk738->unk34;
            p->unk228 = 0.00015f;
            p->unk22C = 1000.0f;
            p->unk230 = sUnk44D0;
            p->unk234 = 500.0f;
        }

        if (p->unk22C > 0.0f) {
            if (dt > p->unk22C) {
                float old = p->unk22C;
                p->unk22C = 0.0f;
                p->unk234 -= dt - old;
            } else {
                p->unk22C -= dt;
            }
            p->unk218 = 0.00015f;
        } else if (p->unk234 > 0.0f) {
            p->unk234 -= dt;
            p->unk218 = sUnk44D0;
        } else {
            p->unk218 += (sCfg18 / 1000.0f) * dt;
            if (p->unk218 > 0.0004f) {
                p->unk218 = 0.0004f;
            }
        }

        if (p->unk214 != 0.0f) {
            float ratio = p->unk214 / 85.0f;
            p->unk220 = ratio < 0.0f ? -ratio : ratio;
        }

        float cur = p->unk214;
        float diff = target - cur;
        if (cur < target) {
            float acc = (p->unk218 * dt) * (diff * 7.0f + 0.5f);
            p->unk214 = cur + acc;
            p->unk214 = SpeedCap(p->unk214, target);
        } else if (cur > target) {
            float acc = (p->unk218 * dt) * (diff * 7.0f - 0.5f);
            p->unk214 = cur + acc;
            p->unk214 = SpeedFloor(p->unk214, target);
        }
        p->offset.x = p->unk214 * dt + p->offset.x;
    }

    if (p->unk274 != 0 && p->unk1CB0 == 0) {
        int hit = 0;
        QueryObj* q = (QueryObj*)ZoneGetLinked((Actor*)p);
        if (q != 0) {
            u32 type = ((u32)q->id) >> 24;
            if (type == 2 || type == 0x13) {
                hit = 1;
            }
        }
        if ((q == 0 || hit == 0) && p->unk334 == 0 && p->unk330 == 0) {
            float lim;
            if (p->unk588 != 9) {
                lim = p->unk270;
            } else {
                lim = p->unk270 * 0.5f;
            }
            if (p->unk24C >= lim) {
                float edge = (float)p->unk26C;
                float pos = p->offset.x;
                float absTurn = p->unk394 < 0.0f ? -p->unk394 : p->unk394;
                float push = absTurn - 0.5f;
                if (pos < edge) {
                    float step;
                    if (p->unk588 != 9) {
                        step = push * (p->unk268 * dt);
                    } else {
                        step = push * ((3.0f * p->unk268) * 0.5f * dt);
                    }
                    p->offset.x = pos + step;
                    if (p->offset.x > edge) {
                        p->offset.x = edge;
                    }
                } else if (pos > edge) {
                    float step;
                    if (p->unk588 != 9) {
                        step = push * (p->unk268 * dt);
                    } else {
                        step = push * ((3.0f * p->unk268) * 0.5f * dt);
                    }
                    p->offset.x = pos - step;
                    if (p->offset.x < edge) {
                        p->offset.x = edge;
                    }
                }
            }
        }
    }

    float bound = (float)limit;
    if (p->offset.x > bound) {
        p->offset.x = bound;
    } else if (p->offset.x < -bound) {
        p->offset.x = -bound;
    }
    if (p->offset.y > 800.0f) {
        p->offset.y = 800.0f;
    } else if (p->offset.y < -800.0f) {
        p->offset.y = -800.0f;
    }
    p->unk224 = target;
}

void PlayerAnimOffUpdate(Player* p, float dt) {
    p->offset.x += dt;
}

// Air control / gravity blend. Moves the player along the air-control vector and
// blends the horizontal speed toward its target using the stick deflection.
void PlayerAirMove(Player* p, float dt) {
    Vec3 pos = sPushVec;
    float len = fn_800E1020(&pos);

    if (PlayerInHost((Actor*)p) != 0) {
        p->unk208 = 0.0f;
        p->flags254 &= ~2u;
        return;
    }

    float speed;
    if ((p->flags7B4 & 0x100000) != 0) {
        speed = 1.0f;
    } else {
        speed = 0.0f;
    }
    if (sUnk44B0 == 0) {
        p->unk208 = 0.0f;
        speed = 0.0f;
    } else if (speed > 0.61f) {
        float target = (speed - 0.61f) / 0.39f;
        speed = (0.0025f * dt) * (target - p->unk208);
    } else {
        float target = 0.0f;
        speed = (0.0075f * dt) * (target - p->unk208);
    }
    p->unk208 += speed;

    if (p->unk208 != 0.0f) {
        PlaceF tmp;
        Mtx34 mtx;
        Mtx34 rotA;
        Mtx34 rotB;
        Vec3 res[2];
        Vec3 world;
        Vec3 delta;
        Vec3 vel;
        Vec3 cur;
        Vec3 axis;
        Vec3 axis2;
        IVec3 aim;
        Vec3 fwd0;
        Vec3 fwd1;
        Vec3 fwd2;
        float ang;
        float s;
        float c;

        ang = -p->offset.x;
        axis.x = 1.0f;
        axis.y = 0.0f;
        axis.z = 0.0f;
        fn_800A02C0(&rotA, &axis, 0);
        s = fn_800A1394(ang);
        c = fn_800A1418(ang);
        axis.x = 0.0f;
        axis.y = c;
        axis.z = s;
        fn_800A02C0(&rotA, &axis, 1);
        s = fn_800A1418(ang);
        c = fn_800A1394(ang);
        axis.x = 0.0f;
        axis.y = -c;
        axis.z = s;
        fn_800A02C0(&rotA, &axis, 2);

        float turn = 1.7578125f * p->unk390;
        p->unk210 = 0.0043945313f * (turn - p->unk210) + p->unk210;

        s = fn_800A1394(p->unk210);
        c = fn_800A1418(p->unk210);
        axis2.x = c;
        axis2.y = s;
        axis2.z = 0.0f;
        fn_800A02C0(&rotB, &axis2, 0);
        s = fn_800A1418(p->unk210);
        c = fn_800A1394(p->unk210);
        axis2.x = -c;
        axis2.y = s;
        axis2.z = 0.0f;
        fn_800A02C0(&rotB, &axis2, 1);
        axis2.x = 0.0f;
        axis2.y = 0.0f;
        axis2.z = 1.0f;
        fn_800A02C0(&rotB, &axis2, 2);

        fn_8009FC6C(&rotB, &rotB, &rotA);
        fn_800A0030(&pos, &rotB, &pos);
        fn_8009F63C(&tmp, p);
        ActorGetMatrix(&mtx, (Actor*)&tmp);
        fn_800A0030(&world, &mtx, &pos);

        vel.x = world.x * p->unk208;
        vel.y = world.y * p->unk208;
        vel.z = world.z * p->unk208;

        cur.x = p->place.pos.x;
        cur.y = p->place.pos.y;
        cur.z = p->place.pos.z;

        int d0 = p->pad->v[0] - p->pad->v[3];
        int d1 = p->pad->v[4] - p->pad->v[1];
        float f0 = (float)d0;
        float f1 = (float)d1;
        float scale = 0.5f * ((f0 < f1) ? f1 : f0);

        ActorAim((int*)&aim, (Actor*)p, 0);
        fwd0.x = (float)aim.x;
        fwd0.y = (float)aim.y;
        fwd0.z = (float)aim.z;
        fn_800E1098(&fwd0, &fwd0, scale);

        ActorAim((int*)&aim, (Actor*)p, 1);
        fwd1.x = (float)aim.x;
        fwd1.y = (float)aim.y;
        fwd1.z = (float)aim.z;
        fn_800E1098(&fwd1, &fwd1, scale);

        ActorAim((int*)&aim, (Actor*)p, 2);
        fwd2.x = (float)aim.x;
        fwd2.y = (float)aim.y;
        fwd2.z = (float)aim.z;
        fn_800E1098(&fwd2, &fwd2, 0.25f * (float)(p->pad->v[5] - p->pad->v[2]));

        if (fn_8001ACD4(p, &cur, &fwd0, &fwd1, &fwd2, &vel, 0x1000,
                        PlayerQueryPlace, res) == 1) {
            delta.x = res[1].x - p->place.pos.x;
            delta.y = res[1].y - p->place.pos.y;
            delta.z = res[1].z - p->place.pos.z;
            p->unk208 = fn_800E1020(&delta) / len;
        }

        p->unk1FC.x += vel.x;
        p->unk1FC.y += vel.y;
        p->unk1FC.z += vel.z;

        if (p->unk208 > 0.005f) {
            p->flags254 |= 2u;
            p->unk27C = 15.380859f;
            p->unk278 = 0.3f;
        } else {
            p->flags254 &= ~2u;
            p->unk27C = 2.1972656f;
            p->unk278 = 0.1f;
            p->flags7B4 &= ~0x100000u;
        }
    } else {
        p->flags254 &= ~2u;
    }

    if (p->unk208 > 0.0f) {
        if (p->unk208 > 0.8f) {
            p->unk20C = 0.0f;
        } else {
            p->unk20C = 1.0f - p->unk208;
        }
    } else {
        p->unk20C = 1.0f;
    }
}

// Turn-rate preset for a movement mode (1 = fast, else normal).
void PlayerSetTurnPreset(Player* p, int mode) {
    if (mode == 1) {
        p->flags254 |= 2;
        p->unk27C = 15.380859f;
        p->unk278 = 0.3f;
    } else {
        p->flags254 &= ~2;
        p->unk27C = 2.1972656f;
        p->unk278 = 0.1f;
        p->flags7B4 &= ~0x100000;
    }
}

// Queries the current placement from the possessed object; returns 0 when unavailable.
int PlayerQueryPlace(void* owner, Vec3* out) {
    PlaceQueryOwner* self = (PlaceQueryOwner*)owner;
    QueryObj* obj = (QueryObj*)self->obj;
    struct Msg {
        char pad[0x18];
        u32 flags;
    } msg;

    if (obj != 0) {
        if (SendMsg(obj->id, 0x400, &msg) != 0) {
            if ((msg.flags & 1) == 0) {
                return 0;
            }
        } else {
            return 0;
        }
    }
    out->x = self->pos.x;
    out->y = self->pos.y;
    out->z = self->pos.z;
    out[1].x = self->rot.x;
    out[1].y = self->rot.y;
    out[1].z = self->rot.z;
    return 1;
}

// The pose update's view of a Pose48: the trace result holds the hit position.
struct PoseHit {
    char pad00[0x30];
    IVec3 pos;          // 0x30
    char pad3C[0xC];
};

// Limits a value to a range. Retail loads the upper tuning bound before the first compare, as for an inline's
// argument, in both noise loops of PlayerPoseUpdate.
static inline float ClampF(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Random value 0..1 (the same helper as in u_800D32E8 and u_802317E4).
static inline float RandUnit() { return (float)rand() / 32767.0f; }

static inline float fabsf(float x) { return __fabsf(x); }

// Head bob and body sway. On foot without the possession flags: a slow idle bob plus the lean; in a host of type
// 0xFFF5: a hover that shrinks near walls (three traces); otherwise the walk cycle and its footstep events.
void PlayerPoseUpdate(Player* p, float dt) {
    if (PlayerInHost((Actor*)p) == 0 && !(p->state & 0x10000) && p->unk74C == 0) {
        p->unk1FC.z = 0.0f;
        float lean = fabsf(p->unk394);
        if (lean > 0.61f) {
            p->unk258 = -310.0f * ((lean - 0.61f) / 0.39f);
        } else {
            p->unk258 = 0.0f;
        }
        if (p->flags7B4 & 0x08000000) {
            p->unk258 = 0.0f;
        }
        if (p->unk334 != 0 || p->unk330 != 0) {
            p->unk258 = 0.0f;
        }
        if (p->unk25C != p->unk258) {
            if (p->unk25C > p->unk258) {
                p->unk25C += dt * (0.005f * (p->unk258 - p->unk25C));
                if (p->unk25C < p->unk258) {
                    p->unk25C = p->unk258;
                }
            } else {
                p->unk25C += dt * (0.005f * (p->unk258 - p->unk25C));
                if (p->unk25C > p->unk258) {
                    p->unk25C = p->unk258;
                }
            }
        }
        if (sUnk44B0 != 0) {
            p->unk1FC.z = p->unk25C;
        }
        if (p->flags7B4 & 0x08000000) {
            p->stepPhase += 2.0f * dt;
        } else {
            p->stepPhase += dt;
        }
        while (p->stepPhase > 4095.0f) {
            p->stepPhase -= 4095.0f;
        }
        int bob;
        if (p->unk750 != 0) {
            bob = (int)(sCfg14 * fn_800A1624((int)p->stepPhase));
            p->unk1FC.z += bob;
        } else if (p->flags7B4 & 0x08000000) {
            bob = (int)(sCfg13 * fn_800A1624((int)p->stepPhase));
            p->unk1FC.z += bob;
        } else {
            bob = (int)(sCfg12 * fn_800A1624((int)p->stepPhase));
            p->unk1FC.z += bob;
        }
        if (lean > 0.61f) {
            if (p->unk2FC != 0) {
                p->unk23C = -p->unk27C;
            } else if (p->unk300 != 0) {
                p->unk23C = p->unk27C;
            }
        } else {
            p->unk23C = 0.0f;
        }
    } else if (p->hostType[1] != 0 && *p->hostType[1] == 0xFFF5) {
        static float noise = 0.0f;
        static float time = 0.0f;
        PoseHit hit;
        PlaceF place;
        Mtx34 mtx;
        Vec3 side[2];
        Vec3 up[2];
        Vec3 down[2];
        Vec3 sway;
        IVec3 sideDir;
        IVec3 upDir;
        IVec3 downDir;
        Vec3 d;

        time += dt;
        side[0].x = (float)p->pos.x;
        side[0].y = (float)p->pos.y;
        side[0].z = (float)p->pos.z;
        up[0].x = (float)p->pos.x;
        up[0].y = (float)p->pos.y;
        up[0].z = (float)p->pos.z;
        down[0].x = (float)p->pos.x;
        down[0].y = (float)p->pos.y;
        down[0].z = (float)p->pos.z;
        ActorAim((int*)&sideDir, (Actor*)p, 1);
        ActorAim((int*)&upDir, (Actor*)p, 2);
        downDir.x = -upDir.x;
        downDir.y = -upDir.y;
        downDir.z = -upDir.z;
        fn_800E0E9C((int*)&sideDir, (int*)&sideDir, 1250);
        fn_800E0E9C((int*)&upDir, (int*)&upDir, 1250);
        fn_800E0E9C((int*)&downDir, (int*)&downDir, 1250);
        sideDir.x += p->pos.x;
        sideDir.y += p->pos.y;
        sideDir.z += p->pos.z;
        upDir.x += p->pos.x;
        upDir.y += p->pos.y;
        upDir.z += p->pos.z;
        downDir.x += p->pos.x;
        downDir.y += p->pos.y;
        downDir.z += p->pos.z;
        side[1].x = (float)sideDir.x;
        side[1].y = (float)sideDir.y;
        side[1].z = (float)sideDir.z;
        up[1].x = (float)upDir.x;
        up[1].y = (float)upDir.y;
        up[1].z = (float)upDir.z;
        down[1].x = (float)downDir.x;
        down[1].y = (float)downDir.y;
        down[1].z = (float)downDir.z;

        // Distance to the nearest wall on the three sides.
        float dist = 1250.0f;
        if (fn_800201E4(p, side, 0, Pose48Copy, (Pose48*)&hit) != 0) {
            d.x = (float)hit.pos.x;
            d.y = (float)hit.pos.y;
            d.z = (float)hit.pos.z;
            d.x -= side[0].x;
            d.y -= side[0].y;
            d.z -= side[0].z;
            float len = fn_800E1020(&d);
            dist = dist < len ? dist : len;
        }
        if (fn_800201E4(p, up, 0, Pose48Copy, (Pose48*)&hit) != 0) {
            d.x = (float)hit.pos.x;
            d.y = (float)hit.pos.y;
            d.z = (float)hit.pos.z;
            d.x -= up[0].x;
            d.y -= up[0].y;
            d.z -= up[0].z;
            float len = fn_800E1020(&d);
            dist = dist < len ? dist : len;
        }
        if (fn_800201E4(p, down, 0, Pose48Copy, (Pose48*)&hit) != 0) {
            d.x = (float)hit.pos.x;
            d.y = (float)hit.pos.y;
            d.z = (float)hit.pos.z;
            d.x -= down[0].x;
            d.y -= down[0].y;
            d.z -= down[0].z;
            float len = fn_800E1020(&d);
            dist = dist < len ? dist : len;
        }
        dist = ClampF(dist, 256.0f, 1250.0f);
        float scale = (dist - 256.0f) / 994.0f;
        scale = ClampF(scale, 0.1f, 1.0f);

        p->swayPhase += dt * sCfg04;
        while (p->swayPhase > 4095.0f) {
            p->swayPhase -= 4095.0f;
            noise = fn_80017084(0.003f * time);
            noise *= sCfg10;
            sCfg07Copy += noise;
            sCfg07Copy = ClampF(sCfg07Copy, sCfg06, sCfg07);
            sCfg04 = sCfg00 + (sCfg01 - sCfg00) * RandUnit();
        }
        sway.x = scale * (float)fn_800A1624((int)p->stepPhase) / sCfg07Copy;
        sway.y = 0.0f;
        sway.z = 0.0f;
        fn_8009F63C(&place, p);
        ActorGetMatrix(&mtx, (Actor*)&place);
        fn_800A0030(&sway, &mtx, &sway);
        p->unk1FC.x -= sway.x;
        p->unk1FC.y -= sway.y;
        p->unk1FC.z -= sway.z;

        p->stepPhase += dt * sCfg05;
        while (p->stepPhase > 4095.0f) {
            p->stepPhase -= 4095.0f;
            noise = fn_80017084(0.003f * (500.0f + time));
            noise *= sCfg11;
            sCfg09Copy += noise;
            sCfg09Copy = ClampF(sCfg09Copy, sCfg08, sCfg09);
            sCfg05 = sCfg02 + (sCfg03 - sCfg02) * RandUnit();
        }
        p->unk1FC.z -= scale * ((float)fn_800A1624((int)p->stepPhase) / sCfg09Copy);
    } else if (!(p->flags & 0x4000) && !(p->flags7B4 & 0x40000)) {
        Vec3 vel;
        vel.x = p->vel.x;
        vel.y = p->vel.y;
        vel.z = p->vel.z;
        vel.z = 0.0f;
        float speed = fn_800E1020(&vel);
        float before = p->stepPhase;
        if (speed > 0.0f) {
            p->stepPhase += p->unk738->stepRate * (dt * speed);
        }
        float after = p->stepPhase;
        while (p->stepPhase > 8192.0f) {
            p->stepPhase -= 8192.0f;
        }
        float phase;
        int firstHalf;
        if (p->stepPhase > 4095.0f) {
            phase = p->stepPhase - 4095.0f;
            firstHalf = 0;
        } else {
            phase = p->stepPhase;
            firstHalf = 1;
        }
        if (0.0f != p->unk738->bobDiv) {
            p->unk1FC.z = (float)fn_800A1624((int)phase) / p->unk738->bobDiv;
            if (firstHalf == 0) {
                p->unk23C = (float)fn_800A1624((int)(phase / 2.0f)) / p->unk738->swayDiv;
            } else {
                p->unk23C = (float)-fn_800A1624((int)(phase / 2.0f)) / p->unk738->swayDiv;
            }
        } else {
            p->unk1FC.z = 0.0f;
            p->unk23C = 0.0f;
        }

        int step = 0;
        if ((before <= 2048.0f && after > 2048.0f) || (before <= 6144.0f && after > 6144.0f)) {
            step = 1;
        }
        // These two hosts also step at the ends of each half cycle.
        if (PlayerInHost((Actor*)p) != 0 && (*p->hostType[1] == 0x1091C || *p->hostType[1] == 0xA7F71344) &&
            ((before <= 4096.0f && after > 4096.0f) || (before <= 8192.0f && after > 8192.0f))) {
            step = 1;
        }
        if (step == 1) {
            int kind;
            if (speed <= 1.7f) {
                kind = 2;
            } else {
                kind = 3;
            }
            fn_800CB8BC(p, p->hostType[PlayerInHost((Actor*)p)], p->unk624, kind);
        }
    } else {
        // Settle back to rest.
        if (p->unk1FC.z < 0.0f) {
            p->unk1FC.z += 1.0f;
        } else if (p->unk1FC.z > 0.0f) {
            p->unk1FC.z -= 1.0f;
        }
        if (p->unk23C < 0.0f) {
            p->unk23C += 1.0f;
            if (p->unk23C > 0.0f) {
                p->unk23C = 0.0f;
            }
        } else if (p->unk23C > 0.0f) {
            p->unk23C -= 1.0f;
            if (p->unk23C < 0.0f) {
                p->unk23C = 0.0f;
            }
        }
    }
}

// The record as retail copies it: ten words, two pairs, a word, a pair and a word (the pairs move as
// 8-byte units, the same shape as StructCopy18 in u_8029E714).
struct Pose48Block {
    u32 f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;
    u32 p0[2];
    u32 p1[2];
    u32 f10;
    u32 p2[2];
    u32 f11;
};

// Copies a 0x48-byte pose record.
int Pose48Copy(Pose48* src, Pose48* dst) {
    *(Pose48Block*)dst = *(Pose48Block*)src;
    return 1;
}

void PlayerClearBlend(Player* p) {
    p->unk284 = 0.0f;
}

// Starts a 0x284/0x288 blend from `src` (the animation placement).
void PlayerBeginBlend(Player* p, PlaceF* src, float f) {
    p->unk284 = f;
    p->unk288 = 0.0f;
    p->anim = *src;
}

// 0x8006766C places the player model: from the head bone when it rides another body, from the root bone
// (plus the held item's offset) on foot, or from the possession animation.
void PlayerModelUpdate(Player* p) {
    u32 flags = p->flags;
    if (flags & 0x40000) {
        PlaceF bm;
        Mtx34 rotMtx;
        PlaceF m;
        Vec3 rot;
        u8* names = ModelAnimate(p->model58, 0, 0);
        BoneGetMatrix((Mtx34*)&bm, &p->bones140C[names[p->bone]]);
        const Vec3* head = &p->bones140C[names[p->bone]].pos;
        bm.pos.x = head->x;
        bm.pos.y = head->y;
        bm.pos.z = head->z;
        int side = PlayerInHost((Actor*)p);
        m = bm;
        u32 type = *p->hostType[side];
        if (type == 0x1091C || type == 0xA7F71344) {
            Vec3Set(&rot, -90.0f, 0.0f, 90.0f);
        } else {
            Vec3Set(&rot, 0.0f, 0.0f, 90.0f);
        }
        MtxSetEuler(&rotMtx, &rot);
        m.pos.x = 0.0f;
        m.pos.y = 0.0f;
        m.pos.z = 0.0f;
        fn_8009FC6C((Mtx34*)&m, &rotMtx, (Mtx34*)&m);
        m.pos.x = bm.pos.x;
        m.pos.y = bm.pos.y;
        m.pos.z = bm.pos.z;
        bm = m;
        const Vec3* head2 = &p->bones140C[names[p->bone]].pos;
        bm.pos.x = head2->x;
        bm.pos.y = head2->y;
        bm.pos.z = head2->z;
        p->place = bm;
    } else if (!(flags & 0x20000) && !(flags & 0x8000)) {
        int found = 0;
        const PlayerBone* root = p->bones140C;
        p->place.pos.x = root->pos.x;
        p->place.pos.y = root->pos.y;
        p->place.pos.z = root->pos.z;
        if (p->unk26E4 != 0) {
            found = PlayerQueryName(p->unk26E4->flags38, 0x7D45BF64);
            if ((int)(p->unk26E4->flags38 >> 24) == 1) {
                PlayerAimQuery q;
                q.asset = p->bone;
                SendMsg(p->handle, 0x412, &q);
                p->place.pos.x = q.pos.x;
                p->place.pos.y = q.pos.y;
                p->place.pos.z = q.pos.z;
            }
        }
        if (p->flags & 0x04000000) {
            p->place.pos.z += (int)p->unk1488;
        } else if (found == 0) {
            p->place.pos.z = p->place.pos.z - (p->place.pos.z - (int)p->unk610);
            p->place.pos.z += (int)p->unk1494;
        }
    } else {
        PlaceF m;
        Mtx34 bm;
        Vec3 v;
        const PlayerBone* root;
        u8* names = ModelAnimate(p->model54, 0, 0);
        BoneGetMatrix(&bm, &p->bones1400[names[p->bone]]);
        const Vec3* head = &p->bones1400[names[p->bone]].pos;
        ((PlaceF*)&bm)->pos.x = head->x;
        ((PlaceF*)&bm)->pos.y = head->y;
        ((PlaceF*)&bm)->pos.z = head->z;
        m = *(PlaceF*)&bm;
        fn_800A025C(&v, (Mtx34*)&m, 0);
        fn_800A02C0((Mtx34*)&p->place, &v, 2);
        fn_800A025C(&v, (Mtx34*)&m, 2);
        v.x = -v.x;
        v.y = -v.y;
        v.z = -v.z;
        fn_800A02C0((Mtx34*)&p->place, &v, 0);
        fn_800A025C(&v, (Mtx34*)&m, 1);
        fn_800A02C0((Mtx34*)&p->place, &v, 1);
        p->place.pos.x = ((PlaceF*)&bm)->pos.x;
        p->place.pos.y = ((PlaceF*)&bm)->pos.y;
        p->place.pos.z = ((PlaceF*)&bm)->pos.z;
        if (sFlagPair[0] != 0 && PlayerInHost((Actor*)p) != 0 && p->hostType[1] != 0 &&
            *p->hostType[1] == 0xBF1791D3) {
            Mtx34 rotMtx;
            Mtx34 world;
            Vec3 ofs;
            char pose[0x1BCC];
            LinkInfoInit(&world);
            ModelAnimate(p->model54, pose, 1);
            ModelSetMatrix(p->model54, &world, pose);
            ofs.x = sHeadOffset.x;
            ofs.y = sHeadOffset.y;
            ofs.z = sHeadOffset.z;
            root = &p->bones1400[7];
            p->place.pos.x = root->pos.x;
            p->place.pos.y = root->pos.y;
            p->place.pos.z = root->pos.z;
            fn_800A0168(&rotMtx, &p->place.rot);
            fn_800A0030(&ofs, &rotMtx, &ofs);
            p->place.pos.x += ofs.x;
            p->place.pos.y += ofs.y;
            p->place.pos.z += ofs.z;
            root = &p->bones1400[7];
            float x = root->pos.x;
            float y = root->pos.y;
            float z = root->pos.z;
            float dx = x - sLastHead.x;
            float dy = y - sLastHead.y;
            float dz = z - sLastHead.z;
            sLastHead.x = x;
            sLastHead.y = y;
            sLastHead.z = z;
            DebugPrintf("Delta: %.2f, %.2f, %.2f\n", dx, dy, dz);
        }
    }
}

void PlayerNoOp() {}

void PlayerResetOffset(Player* p) {
    p->unk208 = 0.0f;
    p->offset.y = 0.0f;
    p->offset.x = -2.4609375f;
    p->offset.z = 0.0f;
}

// Initializes the player's model and movement state.
void ModelCtxInit(ModelCtx* p, Vec3* src, int unused, Actor* actor, void* arg) {
    IVec3 fixed;
    IVec3 swapped;
    IVec3 vec;
    Mtx34 mtx;

    RadToFixed(&fixed, (Vec3*)((char*)src + 0x84));
    VecSwapXY2(&swapped, &fixed);
    MakeVec(&vec, swapped.z, swapped.y, swapped.x);
    fn_8009F028(&mtx, &vec);
    fn_800A0420(&p->rot0, &mtx);
    p->rot24.w[0] = p->rot0.w[0];
    p->rot24.w[1] = p->rot0.w[1];
    p->rot24.w[2] = p->rot0.w[2];
    p->rot24.w[3] = p->rot0.w[3];
    p->rot14.w[0] = p->rot0.w[0];
    p->rot14.w[1] = p->rot0.w[1];
    p->rot14.w[2] = p->rot0.w[2];
    p->rot14.w[3] = p->rot0.w[3];
    p->unk34 = 0.0f;
    p->unk38 = 1;
    p->unk6C = -2.4609375f;
    p->unk70 = 0.0f;
    p->unk74 = 0.0f;
    ActorGetMatrix(&p->mtx, actor);
    p->unk78 = 0.0f;
    p->unk7C = 0.0f;
    p->unk80 = 0.0f;
    p->unkB8 = 0.0f;
    p->unkBC = 0;
    p->unk90 = 0.0f;
    p->unk94 = 0.0f;
    p->unk98 = 0.0f;
    p->unk9C = 1.0f;
    p->unkA0 = 0.0f;
    p->unkA4 = sCfg21;
    p->unkA8 = sCfg22;
    p->unkAC = sUnk44D0;
    p->unkB0 = sCfg23;
    p->unkC4 = arg;
    p->unk100 = 0.0f;
    p->model = fn_800F9724(&p->mtx, arg);
    p->place13C = *(PlaceF*)actor;
    p->unk138 = fn_800C9874(&p->place13C, arg);
    fn_800F96E0(p->model);
    fn_800F9578(p->model, &p->unk78);
    p->unkD4 = 0.0f;
    p->unkD8 = 0.0f;
    p->unkDC = 0.0f;
    p->unkE0 = 0.0f;
    p->unkEC = 1000.0f;
    p->unkE4 = 0.06f;
    p->unkF0 = 1;
    p->unkCC = 0;
    p->unkFC = 0.00017578126f;
    p->unk84 = 0.0f;
    p->unk88 = 0.0f;
    p->unk8C = 0.0f;
    p->unkD0 = 0;
    p->unkE8 = -2;
    p->unkF8 = 2.1972656f;
    p->unkF4 = 0.1f;
    sUnk44B4 = 0.35f;
    sUnk44B8 = 0.21f;
    sUnk44BC = 0.065f;
    sUnk44C0 = 0.017f;
}

// Static initializer for the two tuning globals.
void PlayerStaticInit() {
    sCfg07Copy = sCfg07;
    sCfg09Copy = sCfg09;
}
