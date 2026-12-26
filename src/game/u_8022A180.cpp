// u_8022A180.cpp (0x8022A180-0x8022BA30), split from the old u_80226DE8 range: a follow/attack behaviour with
// its eight-entry enter/exit/update table 0x803BD168 (entries fn_8022AC74..fn_8022B1E8).
// Boundary evidence:
// - .sdata2: own pool 0x804D96F0-0x804D9720 (0.0f at 0x804D96F0, int-to-float double 0x804D9710); the previous
//   file has its own 0.0f at 0x804D967C, the next (MCG) its own 0.0f / double at 0x804D9728 / 0x804D9730.
// - .data 0x803BD168-0x803BD1C8 (the behaviour table); the next file starts with the MCG reset 0x8022BA30
//   listed in the MCG descriptor.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/owner.h"
#include "game/actor.h"
#include "game/msg.h"
#include "game/vecnorm.h"

void* VAlloc(int size);
void VFree(void* p);
void BehDone(Beh* b);                                     // 0x80162EBC
void BehUpdate(Owner* o, Beh* b);                         // 0x801632A8
void Fn8016295C(Owner* o, Beh* b);                        // 0x8016295C
extern "C" void fn_80027690(int handle);
void* FollowGetTargetObj(void* range);                    // 0x800A7A18
int OwnerId(Owner* o);                                    // 0x800A3A40
int Fn800F7DEC(int a, int b, int c, int d, void* e);      // 0x800F7DEC
int Fn800F7F5C(int a, int b, int c, int d, void* e, float f); // 0x800F7F5C
int HasCondition(void* conditions, int which);            // 0x800A7AC4
void BehReset(Beh* b);                                    // 0x801633D4
void ModelNodeSetup(int model, int node, int a, int b);  // 0x80038AE8
extern "C" int rand(void);

// The behaviour's own state (Beh +0x54).
struct FollowBehData {
    int state;    // 0x00
    int next;     // 0x04
    u32 flags;    // 0x08
    int handle;   // 0x0C: -1 when unused
    int unk10;    // 0x10
    int unk14;    // 0x14
    float unk18;  // 0x18
    float unk1C;  // 0x1C
};

typedef void (*BehStateFunc)(void* owner, void* beh);

struct BehState {
    BehStateFunc enter;
    BehStateFunc exit;
    BehStateFunc update;
};

extern "C" {
void fn_8022AC74(void* owner, void* beh);
void fn_8022ACA0(void* owner, void* beh);
void fn_8022ACCC(void* owner, void* beh);
void fn_8022ADCC(void* owner, void* beh);
void fn_8022AE18(void* owner, void* beh);
void fn_8022AF5C(void* owner, void* beh);
void fn_8022AFA8(void* owner, void* beh);
void fn_8022AFAC(void* owner, void* beh);
void fn_8022AFB0(void* owner, void* beh);
void fn_8022AFF8(void* owner, void* beh);
void fn_8022B000(void* owner, void* beh);
void fn_8022B004(void* owner, void* beh);
void fn_8022B008(void* owner, void* beh);
void fn_8022B040(void* owner, void* beh);
void fn_8022B078(void* owner, void* beh);
void fn_8022B0B0(void* owner, void* beh);
void fn_8022B0B8(void* owner, void* beh);
void fn_8022B1E8(void* owner, void* beh);
}

// State table (0x803BD168): enter, exit, update.
BehState gFollowBehStates[8] = {
    {fn_8022B1E8, fn_8022B004, fn_8022AF5C},
    {fn_8022B0B8, fn_8022B000, fn_8022AE18},
    {0, 0, 0},
    {0, 0, 0},
    {fn_8022B0B0, fn_8022AFF8, fn_8022ADCC},
    {fn_8022B078, fn_8022AFB0, fn_8022ACCC},
    {fn_8022B040, fn_8022AFAC, fn_8022ACA0},
    {fn_8022B008, fn_8022AFA8, fn_8022AC74},
};

// The attack request filled by fn_8022A180 and passed to Fn800F7F5C: a header pointing at its own data block.
struct AttackInfo {
    void* data;   // 0x00: points at the caller's data block
    float speed;  // 0x04: set by the lobbed shot (fn_8022A180 with alt)
    char pad8[0x1C];
};

extern "C" int fn_8022A180(Owner* o, AttackInfo* info, int alt);

extern "C" int SendMsg(int to, int msg, void* data);      // 0x800265D4
int BehTarget(Beh* b);                                    // 0x8016334C
int ModelFindBone(int model, int bone);                   // 0x80018AD4
int ModelAnimate(int model, char* name, int a);           // 0x8003AA9C
void ActorGetMatrix(Mtx34* out, const Actor* actor);            // 0x8009ED70
void Mtx34StoreColumn(Mtx34* m, const Vec3* v, int col);  // 0x800A02C0
extern "C" int fn_8003A3F0(int model, int node, int anim); // 0x8003A3F0
extern "C" void fn_800A025C(Vec3* out, Mtx34* m, int col); // 0x800A025C
extern "C" void fn_800A0168(Mtx33* out, Mtx34* m);       // 0x800A0168
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in); // 0x800A0030
extern "C" float fn_800A127C(float x);                   // 0x800A127C
extern "C" float fn_800A1394(float angle);               // 0x800A1394
extern "C" float fn_800A1418(float angle);               // 0x800A1418
extern "C" int fn_800F7C64(int channel, unsigned long id); // 0x800F7C64
extern "C" int fn_800FC3B8(int condition);               // 0x800FC3B8

extern int lbl_804D4EC0;  // position query id for characters
extern int lbl_804D4EC4;  // position query id for other objects


// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (user-approved helper, the same form as in u_800E0CB8.cpp).
inline float FastSqrt(float x) {
    register float r;
    float y;

    if (x <= 0.0f) {
        return 0.0f;
    } else {
        asm {
            lfs r, x
            ps_rsqrte r, r
            ps_res r, r
            stfs r, y
        }
        return y;
    }
}

inline float VecLenSq(const Vec3* v) { return v->x * v->x + v->y * v->y + v->z * v->z; }

// The 0x60-byte shot block the attack request points at.
struct AttackShot {
    Mtx33 rot;                                 // 0x00
    Vec3 pos;                                  // 0x24
    Vec3 origin;                               // 0x30
    Vec3 dir;                                  // 0x3C
    Actor* target;                             // 0x48
    float range;                               // 0x4C
    float unk50;                               // 0x50
    char pad54[8];                             // 0x54
    int bone;                                  // 0x5C
};

// Message 0x412: ask an object for its aim position.
struct AimQuery {
    Actor* obj;                                // 0x00
    int id;                                    // 0x04
    char pad8[0x2C];                           // 0x08
    int x, y, z;                               // 0x34
};

// The owner words this file reads past the shared Owner layout.
struct FollowOwner {
    char pad0[0x5C4];
    float spread;                              // 0x5C4: random aim cone of the lobbed shot
    float range;                               // 0x5C8
};

// Fill the attack request aimed at the behaviour's target from the gun bone; `alt` lobs the shot along a fixed
// height and sets its speed from the distance, otherwise the aim follows the bone direction with a random spread.
int fn_8022A180(Owner* o, AttackInfo* info, int alt) {
    int x, y, z;
    Actor* target;
    Placement* bones;
    IVec3* p;
    float dist;
    Mtx34 m;
    AimQuery q;
    MsgResult res;
    Vec3 side;
    Vec3 delta;
    Vec3 up;
    Vec3 dir;
    Vec3 flat;
    AttackShot* shot = (AttackShot*)info->data;

    if (!SendMsg(BehTarget(&o->beh), 0x400, &res)) return 0;
    target = (Actor*)res.p;
    shot->unk50 = 0.0f;
    if (alt) {
        shot->bone = ModelFindBone(o->model, o->boneId2);
    } else {
        shot->bone = ModelFindBone(o->model, o->boneId1);
    }
    if (target != 0 && shot->bone != -1) {
        shot->target = target;
        shot->range = ((FollowOwner*)o)->range;
        if (fn_800F7C64(o->beh.unk58, 0x20A5AA68) > 0 || fn_800FC3B8(0x12) != 0) {
            shot->range *= 1.5f;
        }
        q.obj = target;
        q.id = lbl_804D4EC0;
        if ((int)(target->handle >> 24) != 2) {
            q.id = lbl_804D4EC4;
        }
        if (q.id != -1) {
            if (SendMsg(target->handle, 0x412, &q)) {
                x = q.x;
                y = q.y;
                z = q.z;
            }
        } else {
            x = target->place.pos.x;
            y = target->place.pos.y;
            z = target->place.pos.z;
        }
        bones = (Placement*)fn_8003A3F0(o->model, o->nodeF0, ModelAnimate(o->model, 0, 0));
        if (alt) {
            ActorGetMatrix(&m, (Actor*)&bones[shot->bone]);
            shot->origin.x = m.m[2][1];
            shot->origin.y = m.m[2][2];
            shot->origin.z = m.m[2][3];
            shot->pos.x = m.m[2][1];
            shot->pos.y = m.m[2][2];
            shot->pos.z = m.m[2][3];
            p = &bones[shot->bone].pos;
            {
                int dx = x - p->x;
                int dy = y - p->y;
                delta.x = (float)dx;
                delta.y = (float)dy;
            }
            delta.z = 0.0f;
            delta.z = 1275.47f;
            {
                float sq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
                dist = FastSqrt(sq);
            }
            VecNormalize(&delta, &delta);
            ActorGetMatrix(&m, (Actor*)bones);
            fn_800A025C(&side, &m, 0);
            fn_800A025C(&up, &m, 2);
            up.x = side.y * delta.z - side.z * delta.y;
            up.y = side.z * delta.x - side.x * delta.z;
            up.z = side.x * delta.y - side.y * delta.x;
            side.x = delta.y * up.z - delta.z * up.y;
            side.y = delta.z * up.x - delta.x * up.z;
            side.z = delta.x * up.y - delta.y * up.x;
            Mtx34StoreColumn(&m, &side, 0);
            Mtx34StoreColumn(&m, &delta, 1);
            Mtx34StoreColumn(&m, &up, 2);
            shot->dir.x = delta.x;
            shot->dir.y = delta.y;
            shot->dir.z = delta.z;
            fn_800A0168(&shot->rot, &m);
            info->speed = 0.95f * dist / 1.1065f;
        } else {
            float ax;
            float az;
            float r;
            float angle;
            float spread;

            ActorGetMatrix(&m, (Actor*)&bones[shot->bone]);
            shot->origin.x = m.m[2][1];
            shot->origin.y = m.m[2][2];
            shot->origin.z = m.m[2][3];
            shot->pos.x = m.m[2][1];
            shot->pos.y = m.m[2][2];
            shot->pos.z = m.m[2][3];
            fn_800A025C(&dir, &m, 1);
            dir.z = 0.0f;
            VecNormalize(&dir, &dir);
            p = &bones[shot->bone].pos;
            {
                int dx = x - p->x;
                int dy = y - p->y;
                int dz = z - p->z;
                delta.x = (float)dx;
                delta.y = (float)dy;
                delta.z = (float)dz;
            }
            dist = FastSqrt(VecLenSq(&delta));
            VecNormalize(&delta, &delta);
            flat.x = delta.x;
            flat.y = delta.y;
            flat.z = 0.0f;
            VecNormalize(&flat, &flat);
            if (delta.x * dir.x + delta.y * dir.y + delta.z * dir.z < 0.9f) {
                delta.x = dir.x;
                delta.y = dir.y;
                delta.z = dir.z;
            }
            ActorGetMatrix(&m, (Actor*)bones);
            fn_800A025C(&side, &m, 0);
            fn_800A025C(&up, &m, 2);
            up.x = side.y * delta.z - side.z * delta.y;
            up.y = side.z * delta.x - side.x * delta.z;
            up.z = side.x * delta.y - side.y * delta.x;
            side.x = delta.y * up.z - delta.z * up.y;
            side.y = delta.z * up.x - delta.x * up.z;
            side.z = delta.x * up.y - delta.y * up.x;
            VecNormalize(&up, &up);
            VecNormalize(&side, &side);
            Mtx34StoreColumn(&m, &side, 0);
            Mtx34StoreColumn(&m, &delta, 1);
            Mtx34StoreColumn(&m, &up, 2);
            spread = ((FollowOwner*)o)->spread * ((float)rand() / 32767.0f);
            angle = (float)(rand() % 360);
            r = dist * fn_800A127C(spread);
            az = r * fn_800A1418(angle);
            ax = r * fn_800A1394(angle);
            delta.x = ax;
            delta.y = dist;
            delta.z = az;
            fn_800A0030(&delta, &m, &delta);
            shot->dir.x = delta.x;
            shot->dir.y = delta.y;
            shot->dir.z = delta.z;
            fn_800A0168(&shot->rot, &m);
        }
        return 1;
    }
    return 0;
}
//@@8022AC74
void fn_8022AC74(void* owner, void* beh) {
    if (beh) {
        FollowBehData* d = (FollowBehData*)((Beh*)beh)->data;
        if ((d->flags & 0x20) && (d->flags & 0x10)) {
            d->next = 0;
        }
    }
}
//@@end
//@@8022ACA0
void fn_8022ACA0(void* owner, void* beh) {
    if (beh) {
        FollowBehData* d = (FollowBehData*)((Beh*)beh)->data;
        if ((d->flags & 0x20) && (d->flags & 0x10)) {
            d->next = 0;
        }
    }
}
//@@end
//@@8022ACCC
void fn_8022ACCC(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        FollowBehData* d = (FollowBehData*)b->data;
        Owner* target = (Owner*)FollowGetTargetObj(o->conditions);

        if (target) {
            b->targetKind = 2;
            b->target = target->id;
        }
        if ((d->flags & 0x40) && (d->flags & 0x10)) {
            switch (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), 0)) {
            case 0x11D2C025:
                break;
            case 0x3DA260F7:
                break;
            case 0xC0BECF7E:
                d->next = 7;
                break;
            case 0x04A3E183:
                d->next = 0;
                break;
            }
        }
    }
}
//@@end
//@@8022ADCC
void fn_8022ADCC(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
//@@end
//@@8022AE18
void fn_8022AE18(void* owner, void* beh) {
    char buf[0x60];
    AttackInfo info;
    info.data = buf;

    if (!beh) {
        return;
    }
    {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        FollowBehData* d = (FollowBehData*)b->data;
        Owner* target = (Owner*)FollowGetTargetObj(o->conditions);

        if (target) {
            b->targetKind = 2;
            b->target = target->id;
        }
        if (fn_8022A180(o, &info, 0)) {
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x315A1A7F, OwnerId(o), &info, o->dt);
        }
        switch (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x6FAB23FE, OwnerId(o), 0)) {
        case 0xBEF8884D:
            break;
        case 0x7183F329:
        case 0x7183F5A1:
            if (!(d->unk18 < 0.0f)) {
                d->unk18 -= o->dt;
            }
            break;
        case 0x3DA260F7:
        default:
            d->next = 0;
            break;
        }
    }
}
//@@end
//@@8022AF5C
void fn_8022AF5C(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
//@@end
//@@8022AFA8
void fn_8022AFA8(void* owner, void* beh) {}
//@@end
//@@8022AFAC
void fn_8022AFAC(void* owner, void* beh) {}
//@@end
//@@8022AFB0
void fn_8022AFB0(void* owner, void* beh) {
    if (beh) {
        FollowBehData* d = (FollowBehData*)((Beh*)beh)->data;
        if (d->handle != -1) {
            fn_80027690(d->handle);
            d->handle = -1;
        }
    }
}
//@@end
//@@8022AFF8
void fn_8022AFF8(void* owner, void* beh) {
    if (!beh) {
        return;
    }
}
//@@end
//@@8022B000
void fn_8022B000(void* owner, void* beh) {}
//@@end
//@@8022B004
void fn_8022B004(void* owner, void* beh) {}
//@@end
//@@8022B008
void fn_8022B008(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B040
void fn_8022B040(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B078
void fn_8022B078(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B0B0
void fn_8022B0B0(void* owner, void* beh) {
    if (!beh) {
        return;
    }
}
//@@end
static inline float RandFrac() {
    return (float)rand() / 32767.0f;
}
static inline float FollowRandTime(FollowBehData* d) {
    return (float)(d->unk14 - d->unk10) * RandFrac() + (float)d->unk10;
}
//@@8022B0B8
void fn_8022B0B8(void* owner, void* beh) {
    char buf[0x60];
    AttackInfo info;
    info.data = buf;

    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;
        FollowBehData* d = (FollowBehData*)b->data;

        d->flags = 0;
        BehDone(b);
        d->unk18 = FollowRandTime(d);
        d->unk18 = 750.0f;
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x96224FCC, OwnerId(o), 0) == 0x04A3E183) {
            if (fn_8022A180(o, &info, 0)) {
                Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x96224FCC, OwnerId(o), &info, o->dt);
            }
        }
    }
}
//@@end
//@@8022B1E8
void fn_8022B1E8(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), 0) == 0x04A3E183) {
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), 0, 0.0f);
        }
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0xE6B71BCC, OwnerId(o), 0) == 0x04A3E183) {
            b->flags |= 0x10;
        }
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x968CBE3D, OwnerId(o), 0) == 0x04A3E183) {
            b->flags |= 0x20;
        }
    }
}
//@@end
//@@8022B308
extern "C" int fn_8022B308(void* owner, void* beh);
int fn_8022B308(void* owner, void* beh) {
    return 0;
}
//@@end
//@@8022B310
extern "C" int fn_8022B310(void* owner, void* beh, int msg);
int fn_8022B310(void* owner, void* beh, int msg) {
    Owner* o;
    Beh* b;
    FollowBehData* d;

    if (!beh) {
        return 0;
    }

    o = (Owner*)owner;
    b = (Beh*)beh;
    d = (FollowBehData*)b->data;
    if (HasCondition(o->conditions, 9) || HasCondition(o->conditions, 10) || HasCondition(o->conditions, 11)) {
        if (d->handle != -1) {
            fn_80027690(d->handle);
            d->handle = -1;
        }
        d->flags = 0;
        BehReset(b);
        BehDone(b);
        return 1;
    }
    switch (msg) {
    case 5:
        if (d->state == 4) {
            d->next = 1;
        }
        break;
    case 1:
        if (d->state == 0) {
            d->next = 4;
        }
        break;
    case 2:
        if (d->state == 0) {
            d->next = 5;
        }
        break;
    case 3:
        if (d->state == 0) {
            d->next = 6;
        }
        break;
    case 4:
        if (d->state == 0) {
            d->next = 7;
        }
        break;
    case 0:
        if (d->state != 0) {
            d->next = 0;
        }
        break;
    case 0x1B83833F:
        d->flags |= 0x10;
        d->next = 0;
        break;
    case 0x0020EE36: {
        char buf[0x60];
        AttackInfo info;
        info.data = buf;
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x0020EE36, OwnerId(o), 0) == 0x04A3E183) {
            if (!fn_8022A180(o, &info, 0)) {
                return 0;
            }
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0020EE36, OwnerId(o), &info, o->dt);
        }
        break;
    }
    case 0x0D19E338: {
        char buf[0x60];
        AttackInfo info;
        info.data = buf;
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), 0) == 0x04A3E183) {
            if (fn_8022A180(o, &info, 0)) {
                Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), &info, o->dt);
            }
        }
        break;
    }
    case 0xF829DB93:
        if (!(d->flags & 0x40)) {
            char buf[0x60];
            AttackInfo info;
            info.data = buf;
            if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), 0) == 0x04A3E183) {
                d->flags |= 0x40;
                if (!fn_8022A180(o, &info, 1)) {
                    return 0;
                }
                d->unk1C = 5000.0f;
                return Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0xF829DB93, OwnerId(o), &info, o->dt);
            }
        }
        break;
    case 0xE6B71BCC:
    case 0x968CBE3D:
        if (!(d->flags & 0x20)) {
            d->flags |= 0x20;
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, msg, OwnerId(o), 0, o->dt);
        }
        break;
    }
    return 1;
}
//@@end
//@@8022B714
extern "C" int fn_8022B714(void* owner, void* beh);
int fn_8022B714(void* owner, void* beh) {
    Owner* o;
    Beh* b;
    FollowBehData* d;

    if (!beh) {
        return 0;
    }

    o = (Owner*)owner;
    b = (Beh*)beh;
    d = (FollowBehData*)b->data;
    if (HasCondition(o->conditions, 9) || HasCondition(o->conditions, 10) || HasCondition(o->conditions, 11)) {
        if (d->handle != -1) {
            fn_80027690(d->handle);
            d->handle = -1;
        }
        if (Fn800F7DEC(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), 0) == 0x04A3E183) {
            Fn800F7F5C(o->beh.unk58, o->beh.unk5C, 0x0D19E338, OwnerId(o), 0, 0.0f);
        }
        ModelNodeSetup(o->model, o->nodeE4, 0, 1);
        d->flags = 0;
        BehReset(b);
        BehDone(b);
    } else {
        if (d->unk1C >= 0.0f) {
            d->unk1C -= o->dt;
        }
        if (gFollowBehStates[d->state].update) {
            gFollowBehStates[d->state].update(owner, beh);
        }
        if (d->next != d->state) {
            if (gFollowBehStates[d->state].exit) {
                gFollowBehStates[d->state].exit(owner, beh);
            }
            d->state = d->next;
            b->state = d->next;
            if (gFollowBehStates[d->state].enter) {
                gFollowBehStates[d->state].enter(owner, beh);
            }
        }
    }
    return 1;
}
//@@end
//@@8022B908
extern "C" int fn_8022B908(void* owner, void* beh);
int fn_8022B908(void* owner, void* beh) {
    FollowBehData* d;
    if (!beh) {
        return 0;
    }
    d = (FollowBehData*)((Beh*)beh)->data;
    if (d->handle != -1) {
        fn_80027690(d->handle);
        d->handle = -1;
    }
    VFree(d);
    return 1;
}
//@@end
//@@8022B964
extern "C" int fn_8022B964(void* owner, void* beh);
int fn_8022B964(void* owner, void* beh) {
    Beh* b = (Beh*)beh;
    FollowBehData* d;

    if (!b) {
        return 0;
    }
    d = (FollowBehData*)VAlloc(sizeof(FollowBehData));
    if (d == 0) {
        b->data = 0;
        return 0;
    }
    b->data = d;
    b->state = 0;
    d->state = 0;
    d->next = 0;
    d->handle = -1;
    d->flags = 0;
    d->unk10 = 500;
    d->unk14 = 750;
    d->unk18 = 0.0f;
    d->unk1C = 0.0f;
    if (gFollowBehStates[d->state].enter) {
        gFollowBehStates[d->state].enter(owner, b);
    }
    return 1;
}
//@@end
