// u_80125B38.cpp: the "HOST_KEY" events (0x80125B38-0x80125DE4), split from u_80120D98.cpp. Their table and slot are the
// ones of the pickup keys, so these two functions really open the file of u_80125DE4.cpp. Names are descriptive guesses.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

// Types shared with u_80120D98.cpp (names/types are descriptive guesses).
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef int s32;
typedef float f32;

struct ZoneList;
// A named asset: looked up by name hash and cached.
struct SplineNameEntry {
    const char* name; // 0x00
    u32 group;        // 0x04
    u32 hash;         // 0x08
    s32 asset;        // 0x0C
};

// Zone record filled in by ZoneInit (u_800D14A8.cpp).
struct ZoneObject {
    u8 pad00[0x10];
    s32 unk10;      // 0x10
    u32 slot14;     // 0x14
    f32 radius;     // 0x18
    u8 pad1C[0x20];
};

// One 0x14C-byte spline slot as handed out by SplineSlotAlloc.
struct HazardSpline {
    s32 color;          // 0x00
    s32 unk04;          // 0x04
    ZoneObject zoneObj; // 0x08
    u8 zoneCtx[0x108];  // 0x44
};

struct Actor {
    u8 pad00[0x24];
    IVec3 pos;        // 0x24
    u8 pad30[0x54];   // 0x30
    s32* typeId;      // 0x84
    u8 pad88[0x4];    // 0x88
    s32 handle;       // 0x8C
    s32 model;        // 0x90
    u8 pad94[0x10];   // 0x94
    HazardSpline* zone; // 0xA4
    u8 padA8[0x4];    // 0xA8
    u32 flags;        // 0xAC
};

void SplineBitClearSpan(int, int, int, u32*);
void SplineClearNameHashes(SplineNameEntry*, int);

// Global the hazard messages are registered in, plus the shared flag word that
// says whether the hazard message pump is running.
struct HazardTrackEvent {
    u8 pad00[0x04];
    Actor* actor;  // 0x04
    u8 pad08[0x0C];
    s32 state;     // 0x14
};

extern HazardTrackEvent lbl_8039F568[1];
extern u32 lbl_804D2E30[1];

extern "C" s32 fn_800F8AF4(u32);
extern "C" s32 fn_800FD424(s32);
extern "C" void fn_800FC764(s32, s32);
extern "C" s32 fn_801409EC(s32);
extern "C" void fn_801633FC(u32, s32, s32);
s32 Fn80175D60(u32);

// Message handler of the hazard track actor: maps the hashed name in the
// message payload to one of the seven animation states of the track.
s32 HazardTrackEventMsg(u32* msg, s32 id, u32 track, s32 param) {
    HazardTrackEvent* ev = 0;
    s32 found = Fn80175D60(track);

    HazardTrackEvent* slot = lbl_8039F568;
    for (s32 i = 0; i < 1; i++, slot++) {
        if (lbl_804D2E30[i / 32] & (1 << (i & 31))) {
            ev = slot;
            break;
        }
    }
    if (ev == 0) {
        return 0;
    }

    switch (id) {
    case 0x002026EF:
        if (found == 0 && ev->state == 1) {
            ev->state = 0;
        }
        fn_800FC764(ev->actor->handle, param);
        break;

    case 0x0B59E861:
        if (found == 0) {
            s32 state;
            switch (fn_800F8AF4(*msg)) {
            case 0x6B4B4A10:
                state = fn_800FD424(1);
                break;
            case 0x114F1979:
                state = fn_800FD424(0);
                break;
            case 0x21425B82:
                state = fn_800FD424(2);
                break;
            case -0x52A536D:
                state = fn_800FD424(3);
                break;
            case 0x6BA1BC35:
                state = fn_800FD424(4);
                break;
            case -0x2413FEB3:
                state = fn_800FD424(5);
                break;
            case -0x1AB49425:
                state = fn_800FD424(6);
                break;
            case 0x154F7C95:
                state = fn_800FD424(7);
                break;
            default:
                state = fn_800FD424(1);
                break;
            }

            s32 texture = fn_801409EC(0xb);
            fn_801633FC(track, state, texture);
        }
        break;

    default:
        return 0;
    }
    return 1;
}

// Nine name-hash entries the hazard track event registers and clears.
extern SplineNameEntry lbl_8039F580[];

// Shuts the hazard track event down: drops the active state, then clears the
// spline span and the nine name hashes it owns.
void HazardTrackEventShutdown(Actor* self) {
    if (self->zone == 0) {
        return;
    }

    HazardTrackEvent* ev = (HazardTrackEvent*)self->zone;
    if (ev->state == 1) {
        ev->state = 0;
    }

    SplineBitClearSpan((int)self->zone, (int)lbl_8039F568, 0x18, lbl_804D2E30);
    SplineClearNameHashes(lbl_8039F580, 9);
}
