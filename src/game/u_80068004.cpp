// u_80068004.cpp: player stamina, push-away and terrain/target helpers (0x80068004-0x8006C604).
// Tuning setters for the player's movement curves, the stamina meters at Player+0x5E8..0x600, the
// actor repel push, the weapon/aim target search and the player pad-driven camera nudges.
// Names are descriptive guesses. The aim block sits in the player at +0x2F4.

#include "game/types.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

struct Actor;

// Digital inputs of an aim block; the first eight are named by the debug print of PlayerAimUpdate.
enum {
    IN_FORWARD,
    IN_BACKWARD,
    IN_LEFT,
    IN_RIGHT,
    IN_STRAFE_LEFT,
    IN_STRAFE_RIGHT,
    IN_LOOK_UP,
    IN_LOOK_DOWN,
    IN_COUNT = 38
};

// Analog axes of an aim block; the first four are named by the same debug print.
enum {
    AXIS_STRAFE,
    AXIS_TURN,
    AXIS_MOVE,
    AXIS_LOOK,
    AXIS_COUNT = 6
};

// Idle sway of one view axis: `pos` swings between random limits.
struct AimSway {
    float limit;            // 0x0
    float speed;            // 0x4
    float pos;              // 0x8
};

// The aim input block of a player (Player+0x2F4), also filled on the stack for a computer-driven actor.
struct AimBlock {
    int input[IN_COUNT];            // 0x000 state of each digital input
    float axis[AXIS_COUNT];         // 0x098
    float time[IN_COUNT];           // 0x0B0 time since the input was last pressed
    int remap[IN_COUNT];            // 0x148 0 = default button, else an entry of lbl_80394168
    int enabled[IN_COUNT];          // 0x1E0
    int axisEnabled[AXIS_COUNT];    // 0x278
    u32 options;                    // 0x290 1 = swapped sticks, 2 = mirrored
    int layout;                     // 0x294 button layout
    int pad;                        // 0x298 controller number
    AimSway turnSway;               // 0x29C
    AimSway lookSway;               // 0x2A8
    Vec3 leanPos;                   // 0x2B4 world point `leanDist` in front of the player
    float leanDist;                 // 0x2C0
    float push[AXIS_COUNT];         // 0x2C4 push from RepelPush, by axis
    int pushed;                     // 0x2DC
    float pushDist;                 // 0x2E0
    int fxA;                        // 0x2E4
    int fxB;                        // 0x2E8
    float rumbleTime;               // 0x2EC
    int unk2F0;                     // 0x2F0
    float stamina;                  // 0x2F4
    float meter;                    // 0x2F8
    int assistTarget;               // 0x2FC actor handle, -1 = none
    float assistDist;               // 0x300
    float assistScale;              // 0x304
    float ratio;                    // 0x308
    float charge;                   // 0x30C
};

// Movement tuning record of the player's current set (PlayerTuning in FearActor.c).
struct AimTuning {
    u8 pad00[0x8];
    float unk08;            // 0x08
    float unk0C;            // 0x0C
    u8 pad10[0x48];
    float turnSwaySpeed;    // 0x58
    float lookSwaySpeed;    // 0x5C
    float turnSwayLimit;    // 0x60
    float lookSwayLimit;    // 0x64
};

// The actor a player possesses or fights with, as far as this unit looks into it.
struct PadActor {
    u8 pad000[0x38];
    u32 id;                 // 0x038 handle, actor type in the top byte
    u8 pad03C[0x270 - 0x3C];
    u8 conditions[0xC];     // 0x270
    float turn;             // 0x27C
    u8 pad280[0x8F8 - 0x280];
    int mode;               // 0x8F8
};

// The player actor, as far as this unit looks into it.
struct Player {
    u8 pad000[0x24];
    IVec3 pos;              // 0x024
    u8 pad030[0x20];
    u32 flags50;            // 0x050
    u8 pad054[0x200];
    u32 flags254;           // 0x254 1 = inverted look
    u8 pad258[0x9C];
    AimBlock aim;           // 0x2F4
    u8 pad604[0x74];
    u32 flags678;           // 0x678
    Vec3 eye;               // 0x67C
    u8 pad688[0xB0];
    AimTuning* tuning;      // 0x738
    u8 pad73C[0x26C8 - 0x73C];
    u32* unk26C8;           // 0x26C8
    u8 pad26CC[0x18];
    PadActor* possessed;    // 0x26E4
    u8 pad26E8[0xAC];
    PadActor* target;       // 0x2794
    int unk2798;            // 0x2798
};

// Functions called from other units under their placeholder names.
extern "C" void fn_8006811C(Player* p, int set);
extern "C" void fn_800699A8(AimBlock* aim);
extern "C" float fn_800699B8(Player* p);
extern "C" void fn_8006B360(u32* s);

extern float lbl_804D2880;
extern float lbl_804D2884;
extern float lbl_804D2888;
extern float lbl_804D288C;
extern int lbl_804D44F4;
extern float lbl_804D44F8;
extern float lbl_804D44FC;
extern float lbl_804D28A8;

extern "C" {
float fn_800A1418(float x);
Player* fn_80049840(int index);
int fn_80049940(void);
float fn_800E1020(Vec3* v);
void fn_800E1098(Vec3* out, Vec3* in, float length);
int fn_8001F928(Actor* a, int* box, int mask, void* cb, int arg);
int rand(void);
void fn_8016F018(int fx, int level);
void fn_80163918(double a, double b, double c, double d, double e, Player* p, void* at);
}
void WeatherSetB0(int v);
void ActorGetMatrix(Mtx34* m, Actor* a);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
int TargetSlotUsable(int** slot, int* arg);

int RepelPush(float strength, float swirl, float lift, float inner, float outer, Player* self, Vec3* pos, int arg);

// ---- Pad-driven aim / panic input records ----

extern int lbl_804D4500;
extern int lbl_804D4504;
int FxFind(const char* name);

void ActorAim(int* out, Actor* a, int b);
int FollowGetTargetPos(void* conditions, Vec3* out);
extern "C" int SendMsg(int to, int msg, void* data);
int PlayerInHost(Actor* a);
int AssetFind(u32 table, u32 key);
int PadPressed(int pad, int layout, int button);
int PadGetState(void);
float fn_80017084(float x);
void ScreenPrintf(const char* format, ...);
extern "C" {
int fn_802A1D04(void);
int fn_800BA7FC(int id);
float fn_800D8BE4(int pad, int layout, int axis, int swapped);
void fn_8009F63C(Mtx34* out, Actor* a);
void fn_8009F44C(IVec3* out, Mtx34* m, IVec3* in);
void fn_800A0168(Mtx34* out, Mtx34* in);
void fn_800A025C(Vec3* out, Mtx34* m, int row);
PlaceF* fn_800C6448(void);
int FxStart(int fx, int a, int b);
void fn_8016EEF4(int handle);
int fn_800E1C04(int pad, int mode, int time, int a, int b, int c, int d);
}

void AimInputFromPad(float* a, Player* p, Actor* target);
void AimAssistUpdate(float* a, Player* p, Actor* target);

extern float lbl_804D2890;
extern float lbl_804D2894;
extern float lbl_804D2898;
extern float lbl_804D289C;
extern float lbl_804D28A0;
extern float lbl_804D28A4;
extern float lbl_804D44F0;
extern float lbl_804D4508;      // turn speed of the aim assist
extern float lbl_804D450C;      // look speed of the aim assist
extern int lbl_80394168[10];    // pad button behind each AimBlock::remap value (sRemapNames), -1 = none

// Sets the walk-bob amplitude curve.
void PlayerSetBobAmplitude(float x) {
    lbl_804D288C = (x >= 0.0f) ? fn_800A1418(x) : 0.866f;
}

void PlayerSetTuneC(float x) {
    lbl_804D2888 = (x >= 0.0f) ? x : 0.2f;
}

void PlayerSetTuneB(float x) {
    lbl_804D2884 = (x >= 0.0f) ? x : 0.25f;
}

void PlayerSetTuneA(float x) {
    lbl_804D2880 = (x >= 0.0f) ? x : 0.65f;
}

void PlayerSetUnk5F8(Player* p, int v) {
    p->aim.assistScale = (float)v;
}

void PlayerSetUnk5F4(Player* p, int v) {
    p->aim.assistDist = (float)v;
}

void PlayerSetUnk5F0(Player* p, u32 v) {
    p->aim.assistTarget = v;
}

// 1 when the meter holds at least 180000.
int PlayerMeterFull(Player* p) {
    return p->aim.meter >= 180000.0f;
}

// Allows (1) or blocks (0) every digital input. Retail repeats this unrolled loop in all 20 cases below.
static inline void AimEnableInputs(Player* p, int on) {
    int i;
    for (i = 0; i < IN_COUNT; i++)
        p->aim.enabled[i] = on;
}

// The same for the analog axes.
static inline void AimEnableAxes(Player* p, int on) {
    int i;
    for (i = 0; i < AXIS_COUNT; i++)
        p->aim.axisEnabled[i] = on;
}

// Selects which inputs the player may use, by the name hash of a control set (message 0x1E4E1CC7).
void fn_8006811C(Player* p, int set) {
    switch (set) {
    case 0x1F309F82:
        AimEnableInputs(p, 1);
        AimEnableAxes(p, 1);
        break;
    case 0xDD028756:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0x88F2B2EC:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        p->aim.enabled[IN_LOOK_UP] = 1;
        p->aim.enabled[IN_LOOK_DOWN] = 1;
        p->aim.enabled[IN_LEFT] = 1;
        p->aim.enabled[IN_RIGHT] = 1;
        AimEnableAxes(p, 0);
        p->aim.axisEnabled[AXIS_TURN] = 1;
        p->aim.axisEnabled[AXIS_LOOK] = 1;
        break;
    case 0xE7BD948D:
        AimEnableInputs(p, 0);
        p->aim.enabled[IN_LOOK_UP] = 1;
        p->aim.enabled[IN_LOOK_DOWN] = 1;
        p->aim.enabled[IN_LEFT] = 1;
        p->aim.enabled[IN_RIGHT] = 1;
        AimEnableAxes(p, 0);
        p->aim.axisEnabled[AXIS_TURN] = 1;
        p->aim.axisEnabled[AXIS_LOOK] = 1;
        break;
    case 0xCA8F88FA:
        AimEnableInputs(p, 1);
        p->aim.enabled[12] = 0;
        p->aim.enabled[11] = 0;
        p->aim.enabled[8] = 0;
        p->aim.enabled[9] = 0;
        AimEnableAxes(p, 1);
        break;
    case 0x715E302E:
        AimEnableInputs(p, 1);
        p->aim.enabled[IN_FORWARD] = 0;
        p->aim.enabled[IN_BACKWARD] = 0;
        p->aim.enabled[IN_STRAFE_LEFT] = 0;
        p->aim.enabled[IN_STRAFE_RIGHT] = 0;
        p->aim.enabled[13] = 0;
        AimEnableAxes(p, 1);
        p->aim.axisEnabled[AXIS_MOVE] = 0;
        p->aim.axisEnabled[AXIS_STRAFE] = 0;
        break;
    case 0x0BD5EB4A:
        AimEnableInputs(p, 1);
        p->aim.enabled[IN_FORWARD] = 0;
        p->aim.enabled[IN_BACKWARD] = 0;
        p->aim.enabled[IN_STRAFE_LEFT] = 0;
        p->aim.enabled[IN_STRAFE_RIGHT] = 0;
        p->aim.enabled[IN_LEFT] = 0;
        p->aim.enabled[IN_RIGHT] = 0;
        p->aim.enabled[IN_LOOK_UP] = 0;
        p->aim.enabled[IN_LOOK_DOWN] = 0;
        AimEnableAxes(p, 1);
        p->aim.axisEnabled[AXIS_MOVE] = 0;
        p->aim.axisEnabled[AXIS_STRAFE] = 0;
        p->aim.axisEnabled[AXIS_TURN] = 0;
        p->aim.axisEnabled[AXIS_LOOK] = 0;
        break;
    case 0xC881617C:
        AimEnableInputs(p, 1);
        p->aim.enabled[IN_FORWARD] = 0;
        p->aim.enabled[IN_BACKWARD] = 0;
        p->aim.enabled[IN_STRAFE_LEFT] = 0;
        p->aim.enabled[IN_STRAFE_RIGHT] = 0;
        p->aim.enabled[13] = 0;
        p->aim.enabled[11] = 0;
        p->aim.enabled[8] = 0;
        p->aim.enabled[9] = 0;
        AimEnableAxes(p, 1);
        p->aim.axisEnabled[AXIS_MOVE] = 0;
        p->aim.axisEnabled[AXIS_STRAFE] = 0;
        break;
    case 0x7CCBFF12:
        AimEnableInputs(p, 1);
        p->aim.enabled[IN_FORWARD] = 0;
        p->aim.enabled[IN_BACKWARD] = 0;
        p->aim.enabled[IN_STRAFE_LEFT] = 0;
        p->aim.enabled[IN_STRAFE_RIGHT] = 0;
        p->aim.enabled[13] = 0;
        p->aim.enabled[11] = 0;
        AimEnableAxes(p, 1);
        p->aim.axisEnabled[AXIS_MOVE] = 0;
        p->aim.axisEnabled[AXIS_STRAFE] = 0;
        break;
    case 0xF0F8E694:
        AimEnableInputs(p, 0);
        p->aim.enabled[14] = 1;
        p->aim.enabled[23] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0xABE5342D:
        AimEnableInputs(p, 1);
        p->aim.enabled[26] = 0;
        p->aim.enabled[24] = 0;
        p->aim.enabled[25] = 0;
        p->aim.enabled[27] = 0;
        p->aim.enabled[11] = 0;
        p->aim.enabled[8] = 0;
        p->aim.enabled[9] = 0;
        AimEnableAxes(p, 1);
        break;
    case 0x3DE42F88:
        AimEnableInputs(p, 1);
        p->aim.enabled[24] = 0;
        p->aim.enabled[25] = 0;
        p->aim.enabled[27] = 0;
        p->aim.enabled[11] = 0;
        p->aim.enabled[8] = 0;
        AimEnableAxes(p, 1);
        break;
    case 0x9FCFE3FB:
        AimEnableInputs(p, 1);
        p->aim.enabled[24] = 0;
        p->aim.enabled[27] = 0;
        p->aim.enabled[11] = 0;
        p->aim.enabled[8] = 0;
        AimEnableAxes(p, 1);
        break;
    case 0xAE7B8896:
        AimEnableInputs(p, 0);
        p->aim.enabled[13] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0xB5D5E938:
        AimEnableInputs(p, 0);
        p->aim.enabled[11] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0x9EFADC5E:
        AimEnableInputs(p, 1);
        p->aim.enabled[13] = 0;
        AimEnableAxes(p, 1);
        break;
    case 0x53860517:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        p->aim.enabled[26] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0x2E7154D1:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        p->aim.enabled[25] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0xE39DFE17:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        p->aim.enabled[24] = 1;
        AimEnableAxes(p, 0);
        break;
    case 0xE49D5941:
        AimEnableInputs(p, 0);
        p->aim.enabled[10] = 1;
        p->aim.enabled[14] = 1;
        p->aim.enabled[23] = 1;
        AimEnableAxes(p, 0);
        break;
    }
}

// Names of the remappable actions and of the AimBlock::remap values. Not referenced in the DOL (their users were
// stripped); the strings are at the start of this unit's pool.
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};
static const char* sRemapNames[] = {
    "DEFAULT", "OFF", "A BUTTON", "B BUTTON", "X BUTTON", "Y BUTTON", "LEFT TRIGGER", "RIGHT TRIGGER", "Z BUTTON",
};

// Whether player `index` may use the input behind `state` (1 for the inputs that are never blocked).
int PlayerStateValue(int index, int state) {
    Player* p = fn_80049840(index);
    switch (state) {
    case 15:
        return p->aim.enabled[24];
    case 12:
        return p->aim.enabled[25];
    case 14:
        return p->aim.enabled[26];
    case 13:
        return p->aim.enabled[27];
    }
    return 1;
}

// Pushes `self` away from the position of `other`.
int ActorRepel(Actor* self, Actor* other, float strength, float swirl, float lift, float inner, float outer) {
    if (other == NULL)
        return 0;
    {
        Vec3 pos;
        pos.x = (float)((int*)other)[0x24 / 4];
        pos.y = (float)((int*)other)[0x28 / 4];
        pos.z = (float)((int*)other)[0x2C / 4];
        return RepelPush(strength, swirl, lift, inner, outer, (Player*)self, &pos, (int)other);
    }
}

// Pushes the player away from `pos` within the outer radius; sound and weather react to the push.
int RepelPush(float strength, float swirl, float lift, float inner, float outer, Player* self, Vec3* pos, int arg) {
    Vec3 delta;
    Vec3 pushed;
    int box[6];
    Mtx34 mtx;
    double dist;
    int hit;
    delta.x = (float)((int*)self)[0x24 / 4] - pos->x;
    delta.y = (float)((int*)self)[0x28 / 4] - pos->y;
    delta.z = (float)((int*)self)[0x2C / 4] - pos->z;
    dist = fn_800E1020(&delta);
    if (dist <= outer) {
        box[0] = ((int*)self)[0x24 / 4];
        box[1] = ((int*)self)[0x28 / 4];
        box[2] = ((int*)self)[0x2C / 4];
        box[3] = (int)pos->x;
        box[4] = (int)pos->y;
        box[5] = (int)pos->z;
        hit = fn_8001F928((Actor*)self, box, 0x12000000, (void*)TargetSlotUsable, arg);
        if (strength < 0.0f)
            lbl_804D44F4 |= 4;
        if (hit == 0) {
            float scale;
            float amp;
            float fall;
            self->aim.pushDist = (float)dist;
            self->aim.pushed = 1;
            if (dist < inner) {
                scale = strength;
                if (strength < 0.0f)
                    scale = 0.0f;
            } else {
                scale = (1.0f - (float)(dist - inner) / (outer - inner)) * strength;
            }
            pushed = delta;
            fn_800E1098(&pushed, &pushed, scale);
            ActorGetMatrix(&mtx, (Actor*)self);
            fn_800A0030(&pushed, &mtx, &pushed);
            amp = (float)(2.0f * swirl) * ((float)rand() / 32767.0f) - swirl + 1.0f;
            fall = (float)rand() / 32767.0f;
            self->aim.push[AXIS_MOVE] = (float)(pushed.y * amp + self->aim.push[AXIS_MOVE]);
            self->aim.push[AXIS_STRAFE] = (float)(pushed.x * amp + self->aim.push[AXIS_STRAFE]);
            self->aim.push[AXIS_TURN] = (float)(scale * ((2.0f * lift) * fall - lift) + self->aim.push[AXIS_TURN]) * 0.5f;
            {
                int vol = (int)(2048.0f * (1.0f - self->aim.pushDist / outer)) + 0x800;
                if (0.0f != strength) {
                    WeatherSetB0(1);
                    if (self->aim.fxA != -1)
                        fn_8016F018(self->aim.fxA, vol);
                    if (self->aim.fxB != -1)
                        fn_8016F018(self->aim.fxB, vol);
                }
            }
            return 1;
        }
    }
    return 0;
}

void fn_800699A8(AimBlock* aim) {
    aim->stamina = -lbl_804D44F8;
}

// Stamina as a fraction: negative stamina scales by one constant, positive by another.
float fn_800699B8(Player* p) {
    float r;
    if (p->aim.stamina < 0.0f) {
        return p->aim.stamina / lbl_804D44F8;
    }
    if (fn_80049940() != 0) {
        return -0.5f;
    }
    r = p->aim.stamina / lbl_804D44FC;
    return r < 1.0f ? r : 1.0f;
}

// Charge-up meter: grows while a hostile possessed target is near, and fires the ready effect.
void PlayerChargeTick(double dt, Player* p) {
    bool near = false;
    PadActor* possessed = p->possessed;
    PadActor* target = p->target;
    u32 typePossessed = possessed ? (possessed->id >> 24) : 0;
    u32 typeTarget = target ? (target->id >> 24) : 0;
    if (possessed != NULL && typePossessed == 2) {
        near = true;
    } else if (target != NULL && typeTarget == 2) {
        near = true;
    } else if (target != NULL && typeTarget == 0x13) {
        near = true;
    } else if (possessed != NULL && typePossessed == 0x13 &&
               (possessed->mode == 1 || possessed->mode == 2)) {
        near = true;
    }
    if (near) {
        if (p->aim.charge < lbl_804D28A8) {
            p->aim.charge = (float)(p->aim.charge + dt);
            if (lbl_804D28A8 <= p->aim.charge) {
                p->aim.charge = lbl_804D28A8;
                if ((p->flags50 & 0x100000) == 0)
                    fn_80163918(1.0, 1.0, 1.0, 0.8f, 800.0f, p, (u8*)p + 0x1508);
            }
        }
        p->aim.ratio = p->aim.charge / lbl_804D28A8;
    } else {
        p->aim.charge = 0.0f;
        p->aim.ratio = 0.0f;
    }
}

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches: retail does the length math with ps_rsqrte/ps_res here.
static inline float VecNormalizeC(Vec3* dst, const Vec3* src) {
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

// C stand-in for the shared FastSqrt block (u_800E0CB8), under the same rule.
static inline float FastSqrtC(float x) {
    float r;
    if (x <= 0.0f)
        r = 0.0f;
    else
        r = __fres((float)__frsqrte(x));
    return r;
}

// Retail converts all three values before the first store, both times this is used (same helper as in
// u_8002A274.cpp).
static inline void VecSet(Vec3* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Random value in 0..1.
static inline float RandUnit(void) {
    return (float)rand() / 32767.0f;
}

// Reads the player's pad into the aim block, mixes in the input of the possessed host or of the actor that
// fights for control, then applies the control options, the idle sway and the push of RepelPush.
void PlayerAimUpdate(Player* p, float dt) {
    AimBlock other;             // input of a computer-driven host
    AimBlock* aim = &p->aim;
    AimBlock* block = NULL;     // input to mix in
    float keep = 1.0f;          // chance to keep the player's own digital input
    float lookMix = 0.0f;
    float turnMix = 0.0f;
    float strafeMix = 0.0f;
    int hostFires = 0;
    int noInput8 = 0;
    int i;

    if (p->flags50 & 2) {
        for (i = 0; i < IN_COUNT; i++) {
            aim->input[i] = 0;
            aim->time[i] = 99999.0f;
        }
        aim->axis[0] = 0.0f;
        aim->axis[1] = 0.0f;
        aim->axis[2] = 0.0f;
        aim->axis[3] = 0.0f;
        aim->axis[4] = 0.0f;
        aim->axis[5] = 0.0f;
    } else {
        if (PlayerInHost((Actor*)p)) {
            PadActor* host = NULL;
            static float sWave = 0.0f;      // 0x804D4510
            float wave;
            float bob;

            sWave += dt;
            wave = fn_80017084(0.04f * sWave);
            if (fn_802A1D04() == 0) {
                if (p->target != NULL && (int)(p->target->id >> 24) == 0x13) {
                    host = p->target;
                    lbl_804D44F0 += dt;
                    lbl_804D44F0 = lbl_804D44F0 < 4000.0f ? lbl_804D44F0 : 4000.0f;
                    block = &other;
                    AimInputFromPad((float*)block, (Player*)p->target, (Actor*)p);
                } else if ((int)(p->possessed->id >> 24) == 0x13) {
                    host = p->possessed;
                    lbl_804D44F0 = 0.0f;
                    if (host->mode == 1 || host->mode == 2) {
                        block = &other;
                        AimInputFromPad((float*)block, (Player*)host, (Actor*)p);
                    }
                } else {
                    lbl_804D44F0 = 0.0f;
                }
                if (block != NULL) {
                    float mix;
                    Vec3 to;

                    bob = wave * lbl_804D2888;
                    mix = (lbl_804D2880 + lbl_804D2884) * 0.5f;
                    mix += bob;
                    if ((int)(p->possessed->id >> 24) == 0x13) {
                        float grow = 0.5 + lbl_804D44F0 / 4000.0f;
                        mix *= grow < 1.5f ? grow : 1.5f;
                    }
                    mix *= p->aim.ratio;
                    mix = mix < 1.0f ? mix : 1.0f;
                    if (FollowGetTargetPos(host->conditions, &to)) {
                        int look[3];
                        Vec3 dir;
                        Vec3 facing;
                        float t;
                        float limit;

                        dir.x = to.x - p->eye.x;
                        dir.y = to.y - p->eye.y;
                        dir.z = to.z - p->eye.z;
                        ActorAim(look, (Actor*)p, 1);
                        VecSet(&facing, (float)look[0], (float)look[1], (float)look[2]);
                        t = (fn_800E1020(&dir) - 2000.0f) / 4000.0f;
                        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
                        limit = lbl_804D288C - (2.0f - lbl_804D288C) * t;
                        VecNormalizeC(&dir, &dir);
                        VecNormalizeC(&facing, &facing);
                        strafeMix = mix;
                        if (dir.x * facing.x + dir.y * facing.y + dir.z * facing.z < limit) {
                            lookMix = 1.0f;
                            turnMix = lookMix;
                        } else {
                            lookMix = mix;
                            turnMix = mix;
                        }
                    }
                    if (fn_800BA7FC(0x2C)) {
                        lookMix = 0.0f;
                        turnMix = lookMix;
                        strafeMix = lookMix;
                        mix = lookMix;
                    }
                    keep = 1.0f - mix;
                }
            } else {
                int type;

                host = p->possessed;
                type = host->id >> 24;
                if (type == 2) {
                    Player* driver = (Player*)host;

                    block = &driver->aim;
                    if (p->unk2798 == -1 && fn_802A1D04() == 3)
                        noInput8 = 1;
                    for (i = 0; i < IN_COUNT; i++) {
                        block->input[i] = PadPressed(block->pad, block->layout, i);
                        if (block->input[i] == -99)
                            block->input[i] = 0;
                    }
                    for (i = 0; i < AXIS_COUNT; i++) {
                        block->axis[i] = fn_800D8BE4(block->pad, block->layout, i, 0);
                        if (block->axis[i] == -99.0f)
                            block->axis[i] = 0.0f;
                    }
                    if (driver->flags254 & 1)
                        block->axis[AXIS_LOOK] = -block->axis[AXIS_LOOK];
                    bob = wave * lbl_804D2894;
                    keep = (lbl_804D2890 + bob) * driver->aim.ratio;
                    strafeMix = 1.0f - keep;
                } else if (p->target != NULL && (int)(p->target->id >> 24) == 0x13) {
                    block = &other;
                    AimInputFromPad((float*)block, (Player*)p->target, (Actor*)p);
                    hostFires = 1;
                    bob = wave * lbl_804D28A4;
                    strafeMix = (lbl_804D28A0 + bob) * p->aim.ratio;
                    keep = 1.0f - strafeMix;
                } else if (type == 0x13) {
                    if (p->unk2798 == -1 && fn_802A1D04() == 3)
                        noInput8 = 1;
                    if (host->mode == 1 || host->mode == 2) {
                        block = &other;
                        AimInputFromPad((float*)block, (Player*)host, (Actor*)p);
                        bob = wave * lbl_804D289C;
                        keep = lbl_804D2898 + bob;
                        strafeMix = 1.0f - keep;
                    }
                }
                lookMix = strafeMix;
                turnMix = strafeMix;
            }
        }

        for (i = 0; i < IN_COUNT; i++) {
            aim->time[i] += dt;
            if (aim->remap[i] == 0)
                aim->input[i] = PadPressed(aim->pad, aim->layout, i);
            else if (lbl_80394168[aim->remap[i]] != -1)
                aim->input[i] = PadPressed(aim->pad, 0, lbl_80394168[aim->remap[i]]);
            else
                aim->input[i] = 0;
            if (noInput8 && i == 8)
                aim->input[i] = 0;
            if (block != NULL) {
                if (i != 14 && i != 23 && i != 10 && RandUnit() >= keep) {
                    aim->input[i] = block->input[i];
                } else if (i == 14 || i == 23) {
                    if (hostFires == 1)
                        aim->input[i] = block->input[i];
                }
            }
            if (aim->input[i] == -99) {
                aim->input[i] = 0;
            } else if (aim->input[i] == 1) {
                if (aim->time[i] <= 300.0f)
                    aim->input[i] = 3;
                aim->time[i] = 0.0f;
            }
        }

        {
            int swapped = aim->options & 1;

            for (i = 0; i < AXIS_COUNT; i++) {
                aim->axis[i] = fn_800D8BE4(aim->pad, aim->layout, i, swapped);
                if (aim->axis[i] == -99.0f)
                    aim->axis[i] = 0.0f;
                if (i == AXIS_LOOK && (p->flags254 & 1)) {
                    int t;
                    aim->axis[AXIS_LOOK] = -aim->axis[AXIS_LOOK];
                    t = aim->input[IN_LOOK_UP];
                    aim->input[IN_LOOK_UP] = aim->input[IN_LOOK_DOWN];
                    aim->input[IN_LOOK_DOWN] = t;
                }
            }
        }

        AimAssistUpdate((float*)p, NULL, NULL);

        if (aim->options & 2) {
            int t;
            p->aim.axis[AXIS_MOVE] = -p->aim.axis[AXIS_MOVE];
            p->aim.axis[AXIS_STRAFE] = -p->aim.axis[AXIS_STRAFE];
            p->aim.axis[AXIS_TURN] = -p->aim.axis[AXIS_TURN];
            p->aim.axis[AXIS_LOOK] = -p->aim.axis[AXIS_LOOK];
            t = p->aim.input[IN_FORWARD];
            p->aim.input[IN_FORWARD] = p->aim.input[IN_BACKWARD];
            p->aim.input[IN_BACKWARD] = t;
            t = p->aim.input[IN_LEFT];
            p->aim.input[IN_LEFT] = p->aim.input[IN_RIGHT];
            p->aim.input[IN_RIGHT] = t;
            t = p->aim.input[IN_LOOK_UP];
            p->aim.input[IN_LOOK_UP] = p->aim.input[IN_LOOK_DOWN];
            p->aim.input[IN_LOOK_DOWN] = t;
            t = p->aim.input[IN_STRAFE_LEFT];
            p->aim.input[IN_STRAFE_LEFT] = p->aim.input[IN_STRAFE_RIGHT];
            p->aim.input[IN_STRAFE_RIGHT] = t;
        }

        // A host that cannot walk turns with the move controls too.
        if (p->possessed != NULL && ((int)(p->possessed->id >> 24) == 1 || (int)(p->possessed->id >> 24) == 0x13)) {
            AimTuning* tuning = p->tuning;
            if (0.0f == tuning->unk08 && 0.0f == tuning->unk0C) {
                aim->input[IN_LEFT] = aim->input[IN_LEFT] > aim->input[IN_STRAFE_LEFT] ? aim->input[IN_LEFT] : aim->input[IN_STRAFE_LEFT];
                aim->input[IN_RIGHT] = aim->input[IN_RIGHT] > aim->input[IN_STRAFE_RIGHT] ? aim->input[IN_RIGHT] : aim->input[IN_STRAFE_RIGHT];
                aim->input[IN_LOOK_UP] = aim->input[IN_LOOK_UP] > aim->input[IN_FORWARD] ? aim->input[IN_LOOK_UP] : aim->input[IN_FORWARD];
                // Retail stores this one in IN_RIGHT, not in IN_LOOK_DOWN.
                aim->input[IN_RIGHT] = aim->input[IN_LOOK_DOWN] > aim->input[IN_BACKWARD] ? aim->input[IN_LOOK_DOWN] : aim->input[IN_BACKWARD];
                if (0.0f == aim->axis[AXIS_TURN])
                    aim->axis[AXIS_TURN] = aim->axis[AXIS_STRAFE];
                if (0.0f == aim->axis[AXIS_LOOK]) {
                    aim->axis[AXIS_LOOK] = aim->axis[AXIS_MOVE];
                    if (p->flags254 & 1)
                        aim->axis[AXIS_LOOK] = -aim->axis[AXIS_LOOK];
                }
            }
        }

        if (block != NULL) {
            for (i = 0; i < AXIS_COUNT; i++) {
                float mix;
                float own;
                if (i == AXIS_LOOK) {
                    mix = lookMix;
                    own = 1.0f - lookMix;
                } else if (i == AXIS_TURN || i == 4) {
                    mix = turnMix;
                    own = 1.0f - turnMix;
                } else {
                    mix = strafeMix;
                    own = 1.0f - strafeMix;
                }
                aim->axis[i] *= own;
                aim->axis[i] += mix * block->axis[i];
            }
        }

        for (i = 0; i < IN_COUNT; i++) {
            if (aim->enabled[i] == 0)
                aim->input[i] = 0;
        }
        for (i = 0; i < AXIS_COUNT; i++) {
            if (aim->axisEnabled[i] == 0)
                aim->axis[i] = 0.0f;
        }
        if ((p->flags50 & 0x100000) && !PlayerInHost((Actor*)p)) {
            aim->input[8] = 0;
            aim->input[9] = 0;
        }
        if (aim->unk2F0 == 0)
            aim->input[13] = 0;
        if (aim->input[19] != 0) {
            aim->axis[AXIS_STRAFE] = aim->axis[AXIS_TURN];
            aim->axis[AXIS_TURN] = 0.0f;
        }
        if (0.0f == aim->axis[AXIS_TURN])
            aim->axis[AXIS_TURN] = aim->axis[4];

        if (aim->options & 1) {
            float f;
            int t;
            f = p->aim.axis[AXIS_STRAFE];
            p->aim.axis[AXIS_STRAFE] = p->aim.axis[AXIS_TURN];
            p->aim.axis[AXIS_TURN] = f;
            f = p->aim.axis[AXIS_MOVE];
            p->aim.axis[AXIS_MOVE] = p->aim.axis[AXIS_LOOK];
            p->aim.axis[AXIS_LOOK] = f;
            if (p->flags254 & 1) {
                p->aim.axis[AXIS_LOOK] = -p->aim.axis[AXIS_LOOK];
                p->aim.axis[AXIS_MOVE] = -p->aim.axis[AXIS_MOVE];
            }
            t = p->aim.input[IN_LEFT];
            p->aim.input[IN_LEFT] = p->aim.input[IN_STRAFE_LEFT];
            p->aim.input[IN_STRAFE_LEFT] = t;
            t = p->aim.input[IN_RIGHT];
            p->aim.input[IN_RIGHT] = p->aim.input[IN_STRAFE_RIGHT];
            p->aim.input[IN_STRAFE_RIGHT] = t;
            t = p->aim.input[IN_FORWARD];
            p->aim.input[IN_FORWARD] = p->aim.input[IN_LOOK_UP];
            p->aim.input[IN_LOOK_UP] = t;
            t = p->aim.input[IN_BACKWARD];
            p->aim.input[IN_BACKWARD] = p->aim.input[IN_LOOK_DOWN];
            p->aim.input[IN_LOOK_DOWN] = t;
        }

        {
            float len = FastSqrtC(aim->axis[AXIS_MOVE] * aim->axis[AXIS_MOVE] + aim->axis[AXIS_STRAFE] * aim->axis[AXIS_STRAFE]);
            if (len > 1.0f) {
                float inv = 1.0f / len;
                aim->axis[AXIS_MOVE] *= inv;
                aim->axis[AXIS_STRAFE] *= inv;
            }
        }

        if (p->unk26C8 != NULL && (*p->unk26C8 == 0xFFF5 || *p->unk26C8 == 0x745A81AE)) {
            switch (p->aim.layout) {
            case 2:
            case 4:
                aim->axis[AXIS_LOOK] = (p->flags254 & 1) ? -aim->axis[AXIS_MOVE] : aim->axis[AXIS_MOVE];
                aim->axis[AXIS_TURN] = aim->axis[AXIS_STRAFE];
                break;
            case 3:
            case 5:
                aim->axis[AXIS_LOOK] = (p->flags254 & 1) ? -aim->axis[AXIS_MOVE] : aim->axis[AXIS_MOVE];
                break;
            }
        }

        // Input 17 leans: turning becomes strafing around the point `leanDist` ahead.
        if (aim->input[17] != 0) {
            if (!(p->flags678 & 0x40)) {
                Mtx34 mtx;
                IVec3 ofs;

                ofs.x = 0;
                ofs.y = (int)p->aim.leanDist;
                ofs.z = 0;
                fn_8009F63C(&mtx, (Actor*)p);
                fn_8009F44C(&ofs, &mtx, &ofs);
                VecSet(&p->aim.leanPos, (float)(p->pos.x + ofs.x), (float)(p->pos.y + ofs.y), (float)(p->pos.z + ofs.z));
            }
            p->flags678 |= 0x40;
            aim->axis[AXIS_STRAFE] = aim->axis[AXIS_TURN];
            aim->axis[AXIS_TURN] = 0.0f;
        } else {
            p->flags678 &= ~0x40;
        }
    }

    if (-1.0f != p->tuning->turnSwayLimit) {
        while (0.0f == aim->turnSway.limit) {
            aim->turnSway.limit = p->tuning->turnSwayLimit * RandUnit();
            aim->turnSway.speed = p->tuning->turnSwaySpeed * RandUnit() + 0.1f;
        }
        if (aim->turnSway.pos < aim->turnSway.limit) {
            aim->turnSway.pos += aim->turnSway.speed * dt;
            if (aim->turnSway.pos >= aim->turnSway.limit) {
                aim->turnSway.limit = -(p->tuning->turnSwayLimit * RandUnit());
                aim->turnSway.speed = p->tuning->turnSwaySpeed * -RandUnit() - 0.1f;
            }
        }
        if (aim->turnSway.pos > aim->turnSway.limit) {
            aim->turnSway.pos += aim->turnSway.speed * dt;
            if (aim->turnSway.pos <= aim->turnSway.limit) {
                aim->turnSway.limit = p->tuning->turnSwayLimit * RandUnit();
                aim->turnSway.speed = p->tuning->turnSwaySpeed * RandUnit() + 0.1f;
            }
        }
        aim->axis[AXIS_TURN] += aim->turnSway.speed;
    } else {
        aim->turnSway.limit = 0.0f;
        aim->turnSway.speed = 0.0f;
        aim->turnSway.pos = 0.0f;
    }

    // Retail tests the speed here, not the limit.
    if (-1.0f != p->tuning->lookSwaySpeed) {
        while (0.0f == aim->lookSway.limit) {
            aim->lookSway.limit = p->tuning->lookSwayLimit * RandUnit();
            aim->lookSway.speed = p->tuning->lookSwaySpeed * RandUnit() + 0.1f;
        }
        if (aim->lookSway.pos < aim->lookSway.limit) {
            aim->lookSway.pos += aim->lookSway.speed * dt;
            if (aim->lookSway.pos >= aim->lookSway.limit) {
                aim->lookSway.limit = -(p->tuning->lookSwayLimit * RandUnit());
                aim->lookSway.speed = p->tuning->lookSwaySpeed * -RandUnit() - 0.1f;
            }
        }
        if (aim->lookSway.pos > aim->lookSway.limit) {
            aim->lookSway.pos += aim->lookSway.speed * dt;
            if (aim->lookSway.pos <= aim->lookSway.limit) {
                aim->lookSway.limit = p->tuning->lookSwayLimit * RandUnit();
                aim->lookSway.speed = p->tuning->lookSwaySpeed * RandUnit() + 0.1f;
            }
        }
        aim->axis[AXIS_LOOK] += aim->lookSway.speed;
    } else {
        aim->lookSway.limit = 0.0f;
        aim->lookSway.speed = 0.0f;
        aim->lookSway.pos = 0.0f;
    }

    // The push replaces strafe and move (the player's own values come back below) and adds to the others.
    {
        float own[AXIS_COUNT];

        for (i = 0; i < AXIS_COUNT; i++) {
            if (aim->pushed == 1) {
                if (0.0f != aim->push[i]) {
                    if (i == AXIS_STRAFE || i == AXIS_MOVE) {
                        own[i] = aim->axis[i];
                        aim->axis[i] = aim->push[i];
                    } else {
                        aim->axis[i] += aim->push[i];
                    }
                    aim->axis[i] = aim->axis[i] < -1.0f ? -1.0f : (aim->axis[i] > 1.0f ? 1.0f : aim->axis[i]);
                    lbl_804D44F4 |= 2;
                }
            } else {
                aim->push[i] = 0.0f;
            }
        }
        if (__fabsf(aim->push[AXIS_STRAFE]) > 0.007f || __fabsf(aim->push[AXIS_MOVE]) > 0.007f)
            lbl_804D44F4 |= 1;
        if ((!(lbl_804D44F4 & 1) && aim->pushed == 1) || (lbl_804D44F4 & 4)) {
            if (aim->pushed == 1 || (lbl_804D44F4 & 4)) {
                if (0.0f != aim->push[AXIS_MOVE])
                    aim->axis[AXIS_MOVE] += own[AXIS_MOVE];
                if (0.0f != aim->push[AXIS_STRAFE])
                    aim->axis[AXIS_STRAFE] += own[AXIS_STRAFE];
            } else {
                if (0.0f != aim->push[AXIS_MOVE])
                    aim->axis[AXIS_MOVE] += 0.1f * own[AXIS_MOVE];
                if (0.0f != aim->push[AXIS_STRAFE])
                    aim->axis[AXIS_STRAFE] += 0.1f * own[AXIS_STRAFE];
            }
            lbl_804D44F4 &= ~2;
        } else {
            if (0.0f != aim->push[AXIS_MOVE])
                aim->axis[AXIS_MOVE] += 0.1f * own[AXIS_MOVE];
            if (0.0f != aim->push[AXIS_STRAFE])
                aim->axis[AXIS_STRAFE] += 0.1f * own[AXIS_STRAFE];
        }
    }
    lbl_804D44F4 &= ~1;
    p->aim.push[AXIS_STRAFE] = p->aim.push[AXIS_MOVE] = p->aim.push[AXIS_TURN] = p->aim.push[AXIS_LOOK] = 0.0f;

    // "panic" sounds and pad rumble while something pushes the player.
    if (p->aim.pushed == 0) {
        if (p->aim.fxA != -1) {
            fn_8016EEF4(p->aim.fxA);
            p->aim.fxA = -1;
        }
        if (p->aim.fxB != -1) {
            fn_8016EEF4(p->aim.fxB);
            p->aim.fxB = -1;
        }
        p->aim.rumbleTime = 0.0f;
    } else {
        if (p->aim.fxA == -1) {
            p->aim.fxA = FxStart(lbl_804D4500, 0, 0);
            fn_8016F018(p->aim.fxA, 0);
        }
        if (p->aim.fxB == -1) {
            p->aim.fxB = FxStart(lbl_804D4504, 0, 0);
            fn_8016F018(p->aim.fxB, 0);
        }
        p->aim.rumbleTime -= dt;
        if (p->aim.rumbleTime < 0.0f) {
            fn_800E1C04(p->aim.pad, 4, 300, 80, 80, 100, 100);
            p->aim.rumbleTime += 770.0f;
        }
    }
    p->aim.pushed = 0;
    p->aim.pushDist = 9999999.0f;

    if (PadGetState()) {
        ScreenPrintf("\nAnalog\n");
        ScreenPrintf("Move = %0.9f\n", aim->axis[AXIS_MOVE]);
        ScreenPrintf("Turn = %0.9f\n", aim->axis[AXIS_TURN]);
        ScreenPrintf("Look = %0.9f\n", aim->axis[AXIS_LOOK]);
        ScreenPrintf("Strafe = %0.9f\n", aim->axis[AXIS_STRAFE]);
        ScreenPrintf("\nDigital\n");
        ScreenPrintf("Forward = %d\n", aim->input[IN_FORWARD]);
        ScreenPrintf("Backward = %d\n", aim->input[IN_BACKWARD]);
        ScreenPrintf("Left = %d\n", aim->input[IN_LEFT]);
        ScreenPrintf("Right = %d\n", aim->input[IN_RIGHT]);
        ScreenPrintf("Strafe Left = %d\n", aim->input[IN_STRAFE_LEFT]);
        ScreenPrintf("Strafe Right = %d\n", aim->input[IN_STRAFE_RIGHT]);
        ScreenPrintf("Look Up = %d\n", aim->input[IN_LOOK_UP]);
        ScreenPrintf("Look Down = %d\n", aim->input[IN_LOOK_DOWN]);
    }
}

// Clears one 0x30-word input sample.
void fn_8006B360(u32* s) {
    int i;
    for (i = 0; i < 0x26; i++)
        s[i] = 0;
    ((float*)s)[0x26] = 0.0f;
    ((float*)s)[0x27] = 0.0f;
    ((float*)s)[0x28] = 0.0f;
    ((float*)s)[0x29] = 0.0f;
    ((float*)s)[0x2A] = 0.0f;
    ((float*)s)[0x2B] = 0.0f;
}

void AimNoop(Actor* player) {
}

// Resets the whole aim input block (0x310 bytes) and caches the "panic" effect ids.
void AimInputInit(float* a, int pad) {
    int i;
    AimBlock* aim = (AimBlock*)a;
    for (i = 0; i < IN_COUNT; i++) {
        aim->input[i] = 0;
        aim->time[i] = 99999.0f;
        aim->remap[i] = 0;
        aim->enabled[i] = 1;
    }
    for (i = 0; i < AXIS_COUNT; i++) {
        aim->axis[i] = 0.0f;
        aim->push[i] = 0.0f;
        aim->axisEnabled[i] = 1;
    }
    aim->pushed = 0;
    aim->pushed = 0;            // stored twice in retail
    aim->pushDist = 9999999.0f;
    aim->fxA = -1;
    aim->fxB = -1;
    aim->rumbleTime = 0.0f;
    aim->unk2F0 = 1;
    aim->options = 0;
    aim->pad = pad;
    aim->turnSway.limit = 0.0f;
    aim->turnSway.speed = 0.0f;
    aim->turnSway.pos = 0.0f;
    aim->meter = 0.0f;
    aim->assistTarget = -1;
    aim->assistDist = 700.0f;
    aim->assistScale = 800.0f;
    aim->ratio = 0.0f;
    aim->charge = 0.0f;
    aim->stamina = -lbl_804D44F8;
    aim->leanPos.x = 0.0f;
    aim->leanPos.y = 0.0f;
    aim->leanPos.z = 0.0f;
    aim->leanDist = 2000.0f;
    lbl_804D4500 = FxFind("panic_1");
    lbl_804D4504 = FxFind("panic_2");
    lbl_804D44F8 = 250.0f;
    lbl_804D44FC = 800.0f;
    lbl_804D2880 = 0.65f;
    lbl_804D2884 = 0.25f;
    lbl_804D2888 = 0.2f;
    lbl_804D288C = 0.866f;
}

// Stick value from a signed offset with a dead zone, clamped to -1..1. Retail repeats this block for both
// axes.
static inline void PadAxis(float* out, float value, float dead, float range) {
    float sign = (value < 0.0f) ? -1.0f : 1.0f;

    *out = (__fabsf(value) - dead) / range * sign;
    *out = (*out < -1.0f) ? -1.0f : ((*out > 1.0f) ? 1.0f : *out);
}

// Asks `to` for a value by hash (message 0x41E). Retail repeats the query with both destructor null checks.
static inline int PadQuery(int to, u32 hash) {
    QueryMsg q;
    *(int*)&q.result = 0;
    q.hash = hash;
    q.unk8 = 0;
    SendMsg(to, 0x41E, &q);
    return *(int*)&q.result;
}

// 0x8006B648: fills the aim input block from the computer-driven actor's aim and its turn towards the
// target.
void AimInputFromPad(float* a, Player* p, Actor* target) {
    PadActor* self = (PadActor*)p;
    Player* view = (Player*)target;
    AimBlock* block = (AimBlock*)a;
    int aim[3];
    Vec3 dir;
    Vec3 to;
    Vec3 local;
    Mtx34 mtx;
    float dot;
    int i;

    ActorAim(aim, target, 0);
    dir.x = (float)aim[0];
    dir.y = (float)aim[1];
    dir.z = (float)aim[2];
    dir.z = 0.0f;
    VecNormalizeC(&dir, &dir);

    FollowGetTargetPos(self->conditions, &to);
    to.x -= view->eye.x;
    to.y -= view->eye.y;
    to.z -= view->eye.z;
    to.z = 0.0f;
    VecNormalizeC(&to, &to);

    dot = dir.x * to.x + dir.y * to.y + dir.z * to.z;

    for (i = 0; i < 38; i++) {
        block->input[i] = 0;
        block->time[i] = 99999.0f;
    }
    block->axis[0] = 0.0f;
    block->axis[1] = 0.0f;
    block->axis[2] = 0.0f;
    block->axis[3] = 0.0f;
    block->axis[4] = 0.0f;
    block->axis[5] = 0.0f;

    PadAxis(&block->axis[1], dot, 0.087f, 0.62f);
    PadAxis(&block->axis[3], self->turn, 3.0f, 7.0f);

    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(&local, &mtx, (Vec3*)self->conditions);
    VecNormalizeC(&local, &local);

    block->axis[0] = (local.x < 0.0f) ? -1.0f : ((local.x > 0.0f) ? 1.0f : 0.0f);
    block->axis[2] = (local.y > 0.0f) ? 1.0f : ((local.y < 0.0f) ? -1.0f : 0.0f);

    block->input[8] = PadQuery(self->id, 0x77AF3940);
    block->input[9] = PadQuery(self->id, 0xCB366D36);

    if (view->aim.options & 1) {
        float t = block->axis[0];
        block->axis[0] = block->axis[1];
        block->axis[1] = t;
        t = block->axis[2];
        block->axis[2] = block->axis[3];
        block->axis[3] = t;
        if (view->flags254 & 1) {
            block->axis[3] = -block->axis[3];
            block->axis[2] = -block->axis[2];
        }
    }
}

// Message 0x411: placement query; the reply position is at +0x34.
struct PlaceQueryMsg {
    int unk00;              // 0x00
    int node;               // 0x04
    u8 pad08[0x2C];         // 0x08
    IVec3 pos;              // 0x34
};

// 0x8006BCA0: steers the player towards the assist target (message of PlayerSetUnk5F0..5F8): pushes strafe and
// move to keep the wanted distance, and turn and look to face it. Only the first argument is used, and it is
// the player, not the aim block.
void AimAssistUpdate(float* a, Player* unusedP, Actor* unusedTarget) {
    PlaceF* camera;
    Player* p = (Player*)a;
    Mtx34 mtx;
    PlaceQueryMsg q;
    Mtx34 inv;
    Vec3 to;
    Vec3 local;
    Vec3 step;
    int look[3];
    Vec3 forward;
    Vec3 side;
    Vec3 up;
    Vec3 dir;
    float away;
    float dx;
    float dy;
    float turnDot;
    float lookDot;
    float amount;

    if (p->aim.assistTarget == -1)
        return;

    q.node = AssetFind(0xF1754BF2, 0x046B8BB2);
    SendMsg(p->aim.assistTarget, 0x411, &q);
    to.x = p->eye.x - (float)q.pos.x;
    to.y = p->eye.y - (float)q.pos.y;
    to.z = p->eye.z - (float)q.pos.z;
    to.z = 0.0f;
    away = p->aim.assistDist - fn_800E1020(&to);
    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(&local, &mtx, &to);
    fn_800E1098(&step, &local, away);
    dx = __fabsf(step.x) / p->aim.assistScale;
    dy = __fabsf(step.y) / p->aim.assistScale;
    if (away < 0.0f) {
        if (dx > 0.05f) {
            if (local.x < -20.0f)
                p->aim.axis[AXIS_STRAFE] += dx;
            else if (local.x > 20.0f)
                p->aim.axis[AXIS_STRAFE] -= dx;
        }
        if (dy > 0.05f) {
            if (local.y > 20.0f)
                p->aim.axis[AXIS_MOVE] -= dy;
            else if (local.y < -20.0f)
                p->aim.axis[AXIS_MOVE] += dy;
        }
    }

    // Turn: the sign comes from the player's side vector, the amount from how far the target is behind.
    ActorAim(look, (Actor*)p, 0);
    look[2] = 0;
    side.x = (float)look[0];
    side.y = (float)look[1];
    side.z = (float)look[2];
    VecNormalizeC(&side, &side);
    VecNormalizeC(&dir, &to);
    turnDot = dir.x * side.x + dir.y * side.y + dir.z * side.z;
    ActorAim(look, (Actor*)p, 1);
    look[2] = 0;
    forward.x = (float)look[0];
    forward.y = (float)look[1];
    forward.z = (float)look[2];
    VecNormalizeC(&forward, &forward);
    amount = 1.0f + (dir.x * forward.x + dir.y * forward.y + dir.z * forward.z);
    if (turnDot < 0.0f)
        p->aim.axis[AXIS_TURN] += amount * lbl_804D4508;
    else if (turnDot > 0.0f)
        p->aim.axis[AXIS_TURN] -= amount * lbl_804D4508;

    // Look: the same in the camera's vertical plane.
    camera = fn_800C6448();
    to.x = camera->pos.x - (float)q.pos.x;
    to.y = camera->pos.y - (float)q.pos.y;
    to.z = camera->pos.z - (float)q.pos.z;
    fn_800A0030(&local, (Mtx34*)camera, &to);
    local.x = 0.0f;
    fn_800A0168(&inv, (Mtx34*)camera);
    fn_800A0030(&to, &inv, &local);
    fn_800A025C(&up, (Mtx34*)camera, 2);
    VecNormalizeC(&up, &up);
    VecNormalizeC(&dir, &to);
    lookDot = dir.x * up.x + dir.y * up.y + dir.z * up.z;
    fn_800A025C(&forward, (Mtx34*)camera, 1);
    VecNormalizeC(&forward, &forward);
    amount = 1.0f + (dir.x * forward.x + dir.y * forward.y + dir.z * forward.z);
    if (lookDot < 0.0f)
        p->aim.axis[AXIS_LOOK] += amount * lbl_804D450C;
    else if (lookDot > 0.0f)
        p->aim.axis[AXIS_LOOK] -= amount * lbl_804D450C;
}
