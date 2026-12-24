// u_80237690.cpp (0x80237690-0x8023824C): the value-tween pool (16 slots of 0x3C bytes, bit mask in .sbss) and
// the team test used by the follow behaviour. Names are descriptive guesses; the code is matched against the
// retail DOL.
//
// Boundaries (2026-11-29, split from Corona): starts after SelfExplodeCreate (the SELF EXPLODE type's
// callbacks run in reverse descriptor order and end with the create function); every function here uses
// the .sbss lbl_804D5470 / .bss lbl_804A24E0 or the jump table 0x803BE1D8; own .sdata2 pool
// 0x804D9968-0x804D9990 (0.0f duplicated).

#include <dolphin/types.h>
#include <string.h>
#include "game/types.h"
#include "game/msg.h"

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches (same stand-in as u_802690C8).
float __fabsf(float f);

inline int VecNonZero(const Vec3* v) {
    return (__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) + (__fabsf(v->z) > 1.1920929e-7f);
}

inline float VecNormalize(Vec3* out, const Vec3* in) {
    double x, y, z, len;
    float inv;

    if (VecNonZero(in) == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return 0.0f;
    }
    x = (double)in->x;
    y = (double)in->y;
    z = (double)in->z;
    len = x * x + y * y + z * z;
    inv = __frsqrte((float)len);
    out->x = (float)(x * inv);
    out->y = (float)(y * inv);
    out->z = (float)(z * inv);
    return __fres(inv);
}

class Owner;

extern "C" {
int SendMsg(int to, int msg, void* data);
float fn_800A1418(float degrees);
float fn_80017084(float x);
void fn_80026660(int id, int (*fn)(int, int, void*), int arg);
int fn_800B21EC(Owner* owner, int other, int* out);
}

int BitsetFirstClear(u32* bits, int words, int n);
void BitClear(u32* bits, int bit);
int OwnerId(Owner* owner);
int HandleToPlayer(int handle);
int PlayerTeam(int player);
double fmod(double x, double y);

extern u32 lbl_804D5470;

inline float Clamp(float x, float lo, float hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// Start or end value of a tween: a vector, a colour or a single float, depending on the slot's type.
union TweenValue {
    Vec3 v;
    float f[4];
    u8 c[4];
};

// Message 0x3407: start a tween.
struct TweenReq {
    int unk0;               // 0x00
    int target;             // 0x04: handle that receives message 0x3409
    int arg;                // 0x08
    u32 type;               // 0x0C: value kind in the low half, easing in 0x0FFF0000, repeat mode in the top nibble
    float duration;         // 0x10
    TweenValue start;       // 0x14
    TweenValue end;         // 0x24
};

// Message 0x3408: stop a tween.
struct TweenStop {
    int unk0;               // 0x00
    int slot;               // 0x04
};

// Message 0x3409: the current value, sent to the target.
struct TweenValueMsg {
    int unk0;               // 0x00
    u32 type;               // 0x04
    int arg;                // 0x08
    TweenValue value;       // 0x0C
};

struct TweenSlot {
    u32 type;               // 0x00
    int target;             // 0x04
    int arg;                // 0x08
    float duration;         // 0x0C
    float speed;            // 0x10: 1 forward, -1 backward (ping-pong)
    float time;             // 0x14
    u32 ticks;              // 0x18
    TweenValue start;       // 0x1C
    TweenValue end;         // 0x2C
};

extern TweenSlot lbl_804A24E0[16];

void TweenApply(TweenSlot* s, float t);

extern "C" void fn_80237690(void) {
    memset(&lbl_804D5470, 0, 4);
}

extern "C" void fn_802376BC(float dt) {
    u32* pmask = &lbl_804D5470;
    u32 mask = *pmask;
    int whole = (int)dt;

    if (mask != 0) {
        int i;
        for (i = 0; i < 32; i++) {
            u32 bit = 1 << i;

            if (mask & bit) {
                TweenSlot* s = &lbl_804A24E0[i];
                int alive;

                s->time += dt * s->speed;
                s->ticks += whole;
                switch (s->type & 0xF0000000) {
                case 0x10000000:
                    if (s->time >= s->duration) {
                        s->time = fmod(s->time, s->duration);
                    }
                    alive = 1;
                    break;
                case 0x20000000:
                    if (s->time >= s->duration) {
                        s->speed = -1.0f;
                        s->time = s->duration - (float)fmod(s->time, s->duration);
                    } else if (s->time <= 0.0f) {
                        s->speed = 1.0f;
                        s->time = fmod(-s->time, s->duration);
                    }
                    alive = 1;
                    break;
                default:
                    if (s->time >= s->duration) {
                        alive = 0;
                    } else {
                        alive = 1;
                    }
                    break;
                }
                if (alive) {
                    float t;

                    switch (s->type & 0x0FFF0000) {
                    case 0x10000:
                        t = s->time / s->duration;
                        break;
                    case 0x20000:
                        t = 0.5f * fn_800A1418(180.0f * (s->time / s->duration)) + 0.5f;
                        break;
                    case 0x40000: {
                        float u = fn_800A1418(180.0f * (s->time / s->duration));

                        if (u < 0.0f) {
                            u = 1.0f + u;
                            u = -(1.0f - u * u);
                        } else {
                            u = 1.0f - u;
                            u = 1.0f - u * u;
                        }
                        t = 0.5f * u + 0.5f;
                        break;
                    }
                    case 0x80000:
                        t = 0.5f * fn_80017084((float)s->ticks / s->duration) + 0.5f;
                        break;
                    case 0x100000:
                        if (s->time < 0.5f * s->duration) {
                            t = 0.0f;
                        } else {
                            t = 1.0f;
                        }
                        break;
                    default:
                        t = 1.0f;
                        break;
                    }
                    TweenApply(s, Clamp(t, 0.0f, 1.0f));
                } else {
                    TweenApply(s, 1.0f);
                    mask &= ~bit;
                }
            }
        }
    }
    *pmask = mask;
}

int TweenMsg(int a, int msg, void* data);

extern "C" void fn_802379CC(void) {
    memset(&lbl_804D5470, 0, 4);
    memset(lbl_804A24E0, 0, sizeof(lbl_804A24E0));
    fn_80026660(0x5E, TweenMsg, 0);
}

int TweenMsg(int a, int msg, void* data) {
    TweenReq* req = (TweenReq*)data;

    if (msg == 0x3407) {
        int target;
        int arg;
        u32 type;
        float duration = req->duration;
        int idx;

        type = req->type;
        arg = req->arg;
        target = req->target;
        idx = BitsetFirstClear(&lbl_804D5470, 1, 16);
        if (idx != -1 && &req->start && &req->end) {
            TweenSlot* s = &lbl_804A24E0[idx];

            s->type = type;
            s->target = target;
            s->arg = arg;
            s->duration = duration;
            s->speed = 1.0f;
            s->time = 0.0f;
            (&lbl_804D5470)[idx / 32] |= 1 << (idx & 0x1F);
            s->ticks = 0;
            s->start = req->start;
            s->end = req->end;
        }
        return idx;
    } else if (msg == 0x3408) {
        TweenStop* stop = (TweenStop*)data;

        if (stop->slot >= 0 && stop->slot < 16) {
            BitClear(&lbl_804D5470, stop->slot);
        }
        return 1;
    }
    return 0;
}

// Sends the value at position t (0..1) of the slot to its target.
void TweenApply(TweenSlot* s, float t) {
    TweenValueMsg msg;

    msg.unk0 = 0;
    msg.type = s->type;
    msg.arg = s->arg;
    switch (s->type & 0xFFFF) {
    case 1:
        msg.value.f[0] = s->start.f[0] * (1.0f - t) + s->end.f[0] * t;
        msg.value.f[1] = s->start.f[1] * (1.0f - t) + s->end.f[1] * t;
        msg.value.f[2] = s->start.f[2] * (1.0f - t) + s->end.f[2] * t;
        break;
    case 2: {
        float inv = 1.0f - t;

        msg.value.f[0] = s->start.f[0] * inv + s->end.f[0] * t;
        msg.value.f[1] = s->start.f[1] * inv + s->end.f[1] * t;
        msg.value.f[2] = s->start.f[2] * inv + s->end.f[2] * t;
        VecNormalize(&msg.value.v, &msg.value.v);
        break;
    }
    case 4:
    case 8: {
        int v;

        v = (int)(s->start.c[0] * (1.0f - t) + s->end.c[0] * t);
        msg.value.c[0] = v < 0 ? 0 : v > 255 ? 255 : v;
        v = (int)(s->start.c[1] * (1.0f - t) + s->end.c[1] * t);
        msg.value.c[1] = v < 0 ? 0 : v > 255 ? 255 : v;
        v = (int)(s->start.c[2] * (1.0f - t) + s->end.c[2] * t);
        msg.value.c[2] = v < 0 ? 0 : v > 255 ? 255 : v;
        v = (int)(s->start.c[3] * (1.0f - t) + s->end.c[3] * t);
        msg.value.c[3] = v < 0 ? 0 : v > 255 ? 255 : v;
        break;
    }
    case 16:
    case 32:
        msg.value.f[0] = s->start.f[0] * (1.0f - t) + s->end.f[0] * t;
        break;
    }
    SendMsg(s->target, 0x3409, &msg);
}

// Team test used as a target filter: 1 when the candidate is on the same team as the owner's own target.
struct TeamTarget {
    struct HandleHolder* target;    // 0x00
};

struct HandleHolder {
    u8 pad00[0x38];
    int handle;                     // 0x38
};

extern "C" int fn_80237EF0(TeamTarget* self, HandleHolder* other) {
    if (self->target == 0) {
        return 1;
    }
    if (self->target != other) {
        if (PlayerTeam(HandleToPlayer(self->target->handle)) == PlayerTeam(HandleToPlayer(other->handle))) {
            return 1;
        }
    }
    return 0;
}

struct HostPlayer {
    u8 pad00[0x26E4];
    HandleHolder* held;             // 0x26E4
};

struct OwnerModel {
    u8 pad00[0x174];
    u32 id;                         // 0x174
};

class Owner {
public:
    u8 pad00[0xC4];
    OwnerModel* model;              // 0xC4
};

// Asks `target` for the handle stored under `hash` (0 or -1 when it has none).
inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Whether `other` is a valid target for the owner: not itself, alive, and on another team.
extern "C" int fn_80237F68(Owner* owner, int other) {
    Msg400 m;
    Msg400 m2;

    if (other == OwnerId(owner)) {
        return 0;
    }
    if (SendMsg(other, 0x400, &m) != 0 && m.actor != 0 && m.state == 1) {
        int limit;

        if (PlayerTeam(HandleToPlayer(OwnerId(owner))) == PlayerTeam(HandleToPlayer(other))) {
            return 0;
        }
        if (fn_800B21EC(owner, other, &limit) != 0 && limit == 5) {
            return 0;
        }
        if (PlayerTeam(HandleToPlayer(other)) == -1) {
            int who;

            QueryGet(&who, other, 0xDC13F8AB);
            if (who != 0) {
                return 0;
            }
            QueryGet(&who, other, 0x6C47D293);
            if (who == -1) {
                QueryGet(&who, other, 0x01E4326A);
            }
            if (who == -1) {
                return 0;
            }
            if (PlayerTeam(HandleToPlayer(OwnerId(owner))) == PlayerTeam(HandleToPlayer(who))) {
                return 0;
            }
        }
        if (((other >> 24) & 0xFF) == 2) {
            SendMsg(other, 0x400, &m2);
            if (m2.actor != 0) {
                HandleHolder* held = ((HostPlayer*)m2.actor)->held;

                if (held != 0 && ((held->handle >> 24) & 0xFF) == 1) {
                    return 0;
                }
            }
        }
        if (owner->model->id == 0x9B934DE4) {
            return 1;
        }
        if (m.flags & 2) {
            return 1;
        }
    }
    return 0;
}
