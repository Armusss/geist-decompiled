// u_80068004.cpp: player stamina, push-away and terrain/target helpers (0x80068004-0x8006C604).
// Tuning setters for the player's movement curves, the stamina meters at Player+0x5E8..0x600, the
// actor repel push, the weapon/aim target search and the player pad-driven camera nudges.
// Names are descriptive guesses; unmatched against retail so far.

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
    u32 pushed;                     // 0x2DC
    float pushDist;                 // 0x2E0
    int fxA;                        // 0x2E4
    int fxB;                        // 0x2E8
    float rumbleTime;               // 0x2EC
    int unk2F0;                     // 0x2F0
    float stamina;                  // 0x2F4
    float meter;                    // 0x2F8
    u32 assistTarget;               // 0x2FC actor handle, -1 = none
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

struct PadActor;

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
double fn_800E1020(Vec3* v);
void fn_800E1098(double scale, Vec3* in, Vec3* out);
int fn_8001F928(Actor* a, int* box, int mask, void* cb, int arg);
int rand(void);
void fn_8016F018(int fx, int level);
void fn_80163918(double a, double b, double c, double d, double e, Player* p, void* at);
}
void WeatherSetB0(int v);
void ActorGetMatrix(Mtx34* m, Actor* a);
extern "C" void fn_800A0030(void* out, void* m, void* v);
int TargetSlotUsable(int** slot, int* arg);

int RepelPush(float strength, float swirl, float lift, float inner, float outer, Player* self, Vec3* pos, int arg);

// ---- Pad-driven aim / panic input records ----

extern int lbl_804D4500;
extern int lbl_804D4504;
int FxFind(const char* name);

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
u32 PlayerMeterFull(Player* p) {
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

// Whether player `index` may use the input behind `state` (1 for the inputs that are never blocked).
u32 PlayerStateValue(int index, int state) {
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
            fn_800E1098(scale, &pushed, &pushed);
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
    Actor* possessed = *(Actor**)((u8*)p + 0x26E4);
    Actor* target = *(Actor**)((u8*)p + 0x2794);
    u32 typePossessed = possessed ? (*(u32*)((u8*)possessed + 0x38) >> 24) : 0;
    u32 typeTarget = target ? (*(u32*)((u8*)target + 0x38) >> 24) : 0;
    if (possessed != NULL && typePossessed == 2) {
        near = true;
    } else if (target != NULL && typeTarget == 2) {
        near = true;
    } else if (target != NULL && typeTarget == 0x13) {
        near = true;
    } else if (possessed != NULL && typePossessed == 0x13 &&
               (*(int*)((u8*)possessed + 0x8F8) == 1 || *(int*)((u8*)possessed + 0x8F8) == 2)) {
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

// TODO (not drafted yet, 0x17E8 bytes at 0x80069B78): player weapon-aim target search and lock-on.
void PlayerAimUpdate(Player* p, float dt);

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
void AimInputInit(float* a, int mode) {
    int i;
    for (i = 0; i < 0x26; i++) {
        a[i] = 0.0f;
        a[0x2C + i] = 99999.0f;
        a[0x52 + i] = 0.0f;
        ((int*)a)[0x78 + i] = 1;
    }
    for (i = 0; i < 6; i++) {
        a[0x26 + i] = 0.0f;
        a[0xB1 + i] = 0.0f;
        ((int*)a)[0x9E + i] = 1;
    }
    ((int*)a)[0xB7] = 0;
    a[0xB8] = 9999999.0f;
    ((int*)a)[0xB9] = -1;
    ((int*)a)[0xBA] = -1;
    a[0xBB] = 0.0f;
    ((int*)a)[0xBC] = 1;
    ((int*)a)[0xA4] = 0;
    ((int*)a)[0xA6] = mode;
    a[0xA7] = 0.0f;
    a[0xA8] = 0.0f;
    a[0xA9] = 0.0f;
    a[0xBE] = 0.0f;
    ((int*)a)[0xBF] = -1;
    a[0xC0] = 700.0f;
    a[0xC1] = 800.0f;
    a[0xC2] = 0.0f;
    a[0xC3] = 0.0f;
    a[0xBD] = -lbl_804D44F8;
    a[0xAD] = 0.0f;
    a[0xAE] = 0.0f;
    a[0xAF] = 0.0f;
    a[0xB0] = 2000.0f;
    lbl_804D4500 = FxFind("panic_1");
    lbl_804D4504 = FxFind("panic_2");
    lbl_804D44F8 = 250.0f;
    lbl_804D44FC = 800.0f;
    lbl_804D2880 = 0.65f;
    lbl_804D2884 = 0.25f;
    lbl_804D2888 = 0.2f;
    lbl_804D288C = 0.866f;
}

// What the pad-driven aim reads from the two actors it is given.
struct PadActor {
    u8 pad000[0x38];
    int id;                 // 0x038
    u8 pad03C[0x270 - 0x3C];
    u8 conditions[0xC];     // 0x270
    float turn;             // 0x27C
};

void ActorAim(int* out, Actor* a, int b);
void FollowGetTargetPos(void* conditions, Vec3* out);
extern "C" int SendMsg(int to, int msg, void* data);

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
    fn_800A0030(&local, &mtx, self->conditions);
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

// TODO (not drafted yet, 0x964 bytes at 0x8006BCA0): per-frame aim assist update.
void AimAssistUpdate(float* a, Player* p, Actor* target);
