// u_802997DC.cpp (0x802997DC-0x80299F0C): the demon carrier's sub-behaviour, split from u_80294548.cpp.
// Boundary evidence: .sdata2 has a second 0.0f at 0x804DA718, read only by fn_80299994 (the carrier's own 0.0f is
// 0x804DA658), and .data is padded to 8 bytes in front of this file's only object, the state table 0x803C3050.
// fn_802997B0 (called by u_80290C58.cpp) in front of the cut reads no data, so it could belong to either file.
// Names are descriptive guesses.

#include <dolphin/types.h>
#include "game/owner.h"
#include "game/msg.h"

void* VAlloc(int size);
void VFree(void* p);
int OwnerId(Owner* o);
int HasCondition(void* conditions, int bit);
int Fn80161FF4(Owner* o, void* buf, float f);
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f);
int Fn800F7DEC(int a, int b, int c, int d, void* e);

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

void CarrierBehState5Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
void CarrierBehState4Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
void CarrierBehState0Update(void* owner, void* beh) {
    if (beh) {
        Owner* o = (Owner*)owner;
        Beh* b = (Beh*)beh;

        BehUpdate(o, b);
        Fn8016295C(o, b);
    }
}
void CarrierBehState5Exit(void* owner, void* beh) {}
void CarrierBehState4Exit(void* owner, void* beh) {}
void CarrierBehState0Exit(void* owner, void* beh) {}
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
extern "C" int fn_8029998C(void* owner, void* beh);
int fn_8029998C(void* owner, void* beh) {
    return 0;
}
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
extern "C" int fn_80299E28(void* owner, void* beh);
int fn_80299E28(void* owner, void* beh) {
    if (!beh) {
        return 0;
    }
    VFree(((CarrierBehData*)((Beh*)beh)->data));
    return 1;
}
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
