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

extern BehState gFollowBehStates[8];

// The attack request filled by fn_8022A180 and passed to Fn800F7F5C: a header pointing at its own data block.
struct AttackInfo {
    void* data;   // 0x00: points at the caller's data block
    int unk4;     // 0x04
    char pad8[0x1C];
};

extern "C" int fn_8022A180(Owner* o, AttackInfo* info, int alt);

// TODO (not drafted yet, 0xAF4 bytes at 0x8022A180)
// fn_8022A180
//@@8022AC74
extern "C" void fn_8022AC74(void* owner, void* beh);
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
extern "C" void fn_8022ACA0(void* owner, void* beh);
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
extern "C" void fn_8022ACCC(void* owner, void* beh);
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
extern "C" void fn_8022ADCC(void* owner, void* beh);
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
extern "C" void fn_8022AE18(void* owner, void* beh);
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
extern "C" void fn_8022AF5C(void* owner, void* beh);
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
extern "C" void fn_8022AFA8(void* owner, void* beh);
void fn_8022AFA8(void* owner, void* beh) {}
//@@end
//@@8022AFAC
extern "C" void fn_8022AFAC(void* owner, void* beh);
void fn_8022AFAC(void* owner, void* beh) {}
//@@end
//@@8022AFB0
extern "C" void fn_8022AFB0(void* owner, void* beh);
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
extern "C" void fn_8022AFF8(void* owner, void* beh);
void fn_8022AFF8(void* owner, void* beh) {
    if (!beh) {
        return;
    }
}
//@@end
//@@8022B000
extern "C" void fn_8022B000(void* owner, void* beh);
void fn_8022B000(void* owner, void* beh) {}
//@@end
//@@8022B004
extern "C" void fn_8022B004(void* owner, void* beh);
void fn_8022B004(void* owner, void* beh) {}
//@@end
//@@8022B008
extern "C" void fn_8022B008(void* owner, void* beh);
void fn_8022B008(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B040
extern "C" void fn_8022B040(void* owner, void* beh);
void fn_8022B040(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B078
extern "C" void fn_8022B078(void* owner, void* beh);
void fn_8022B078(void* owner, void* beh) {
    if (beh) {
        Beh* b = (Beh*)beh;

        ((FollowBehData*)b->data)->flags = 0;
        BehDone(b);
    }
}
//@@end
//@@8022B0B0
extern "C" void fn_8022B0B0(void* owner, void* beh);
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
extern "C" void fn_8022B0B8(void* owner, void* beh);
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
extern "C" void fn_8022B1E8(void* owner, void* beh);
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
