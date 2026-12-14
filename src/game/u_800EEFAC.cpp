// u_800EEFAC.cpp: "Slippable Foo" actor type (0x800EEFAC-0x800F0374, split from u_800EB1B8).
// Four slots of 0x24 bytes (owner+0xA4), each with a small state machine: the state function pointer at +0x20.
// Names are descriptive guesses; partly drafted, NonMatching.

typedef unsigned long u32;

struct SlipSlot {
    int id;                // 0x00 actor handle (type in the top byte)
    char pad4[0x10];
    int font14;            // 0x14
    int font18;            // 0x18
    int anim1C;            // 0x1C
    void* state;           // 0x20 state function, null when idle
};
struct SlipOwner {
    char pad0[0x38];
    int handle;            // 0x38
    char pad3C[0xA4 - 0x3C];
    SlipSlot* slots;       // 0xA4
};
struct SlipActor {
    char pad0[0x50];
    u32 flags50;           // 0x50
    char pad54[0x7B4 - 0x54];
    u32 flags7B4;          // 0x7B4
};
// Message 0xC14 payload {pad, arg, id, hash}.
struct SlipMsgC14 {
    int pad0;
    int arg4;
    int id;
    u32 hash;
};
// Message 0x40D payload.
struct SlipMsg40D {
    int pad0;
    int arg4;
    int arg8;
};

void VFree(void* p);
void FontRelease(int font);
SlipActor* ActorGet(int id);
void ActorPlayAnim(int handle, unsigned long anim, int handle2);   // 0x800C5654
extern "C" int SendMsg(int to, int msg, void* data);                // 0x800265D4
extern "C" int fn_802A1D04(void);
extern "C" void fn_8000706C(int a, int b);

// TODO (not drafted yet, 0x168 bytes at 0x800EEFAC)
extern "C" void fn_800EEFAC(void);

// 0x800EF114 releases the slots' fonts and frees the slots.
extern "C" void fn_800EF114(SlipOwner* o) {
    SlipSlot* s = o->slots;
    if (s != 0) {
        int i;
        for (i = 0; i < 4; i++, s++) {
            if (s->font18 != -1) {
                FontRelease(s->font18);
            }
            if (s->font14 != -1) {
                FontRelease(s->font14);
            }
        }
        VFree(o->slots);
        o->slots = 0;
    }
}

// TODO (not drafted yet, 0x198 bytes at 0x800EF19C)
// TODO (not drafted yet, 0x940 bytes at 0x800EF334): message handler

extern "C" void fn_800EFD64(SlipOwner* o, SlipSlot* slots, int i);

// 0x800EFC74 slot state: release the font, pick the next state and let the actor go.
extern "C" void fn_800EFC74(SlipOwner* o, SlipSlot* slots, int i) {
    if (slots[i].font14 != -1) {
        FontRelease(slots[i].font14);
        slots[i].font14 = -1;
    }
    if (slots[i].anim1C == -1) {
        slots[i].state = 0;
    } else {
        slots[i].state = (void*)fn_800EFD64;
    }
    SlipActor* a = ActorGet(slots[i].id & 0xFFFFFF);
    a->flags7B4 &= ~0x400000;
    SlipMsg40D m;
    m.arg4 = 0;
    m.arg8 = 2;
    SendMsg(0x4E000000, 0x40D, &m);
    ActorPlayAnim(o->handle, 0x72F817A1, o->handle);
    ActorGet(slots[i].id & 0xFFFFFF)->flags50 &= ~0x4000000;
}

// 0x800EFD64 idle slot state.
extern "C" void fn_800EFD64(SlipOwner* o, SlipSlot* slots, int i) {
}

// 0x800EFD68 enters the release state.
extern "C" void fn_800EFD68(SlipOwner* o, SlipSlot* slots, int i) {
    slots[i].state = (void*)fn_800EFC74;
}

// TODO (not drafted yet, 0x134 bytes at 0x800EFD80)

// 0x800EFEB4 slot finished: free the actor, tell it, restore the animation.
extern "C" int fn_800EFEB4(SlipOwner* o, int unused, SlipSlot* s) {
    SlipMsg40D m2;
    if ((int)((u32)s->id >> 24) == 2) {
        ActorGet(s->id & 0xFFFFFF)->flags50 &= ~2;
    }
    if (s->id != -1) {
        SlipMsgC14 m;
        m.id = s->id;
        m.hash = 0xE363D9DB;
        m.arg4 = 0;
        SendMsg(s->id, 0xC14, &m);
    }
    m2.arg4 = 0;
    SendMsg(0x4E000000, 0x40D, &m2);
    ActorPlayAnim(s->anim1C, 0x9100E28C, s->anim1C);
    if (s->state == (void*)fn_800EFD64) {
        s->state = 0;
    } else {
        s->anim1C = -1;
    }
    return 1;
}

extern "C" void fn_800EFF88(SlipOwner* o, SlipSlot* slots, int i);
// TODO (not drafted yet, 0x1CC bytes at 0x800EFF88)

// 0x800F0154 enters the 0x800EFF88 state.
extern "C" void fn_800F0154(SlipOwner* o, SlipSlot* slots, int i) {
    slots[i].state = (void*)fn_800EFF88;
}

// TODO (not drafted yet, 0x1B4 bytes at 0x800F016C)

// 0x800F0320
extern "C" void fn_800F0320(void) {
}

// 0x800F0324
extern "C" int fn_800F0324(SlipOwner* o, int unused, SlipSlot* s) {
    if (fn_802A1D04() == 0) {
        fn_8000706C(0xC, 1);
    }
    s->state = (void*)fn_800F0154;
    return 1;
}
