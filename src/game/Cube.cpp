// Cube.cpp: 0x80005800-0x8000DC24, the GameCube platform layer: controller input mapping and shadowing,
// OS/DVD/VI/GX initialization, file reads, per-frame GX state setup, frame begin/swap/end, fatal errors.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/pad.h>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <string.h>
#include <dolphin/vi.h>
#include <dolphin/dvd.h>
#include <dolphin/ar.h>
extern "C" void CARDInit(void);   // card.h does not compile as C++ (a parameter named new)

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

// Copy of a pad's state as the game sees it (0x10 bytes).
struct PadSnap {
    int connected;     // 0x00
    u16 buttons;       // 0x04
    s8 stickX;         // 0x06
    s8 stickY;         // 0x07
    s8 substickX;      // 0x08
    s8 substickY;      // 0x09
    u8 triggerRight;   // 0x0A
    u8 triggerLeft;    // 0x0B
    u8 analogA;        // 0x0C
    u8 analogB;        // 0x0D
    u8 pad0E[2];
};

extern PADStatus lbl_803CFEE0[4];   // latest controller poll
extern int lbl_80341280[][27];      // button map per control scheme
extern int lbl_804D3FE0;            // control scheme
extern int lbl_804D3FE4;            // pad shadow mode (0 off, 1 record, 2 replay)
extern PADStatus* lbl_804D3FE8;     // pad shadow buffer
extern int lbl_8034EE00[];          // per control scheme: the stick also counts as the d-pad
extern u32 lbl_8034EE14[4];         // PAD_CHANn_BIT of each controller

// Last frame's poll, and the auto-repeat counters of the d-pad (up, down, left, right) per controller.
struct PadHistory {
    PADStatus prev[4];  // 0x00
    int repeat[4][4];   // 0x30
};
extern PadHistory lbl_803CFF10;

extern "C" int fn_80005D64(int button, int player);
extern "C" void fn_800062EC(float dt);
extern "C" void fn_800E1EA0(float dt);

// PadShadow: mode 0 off, 1 record into / 2 replay from the given buffer.
int PadShadow(int mode, PADStatus* buffer) {
    switch (mode) {
    case 0:
        lbl_804D3FE4 = 0;
        lbl_804D3FE8 = 0;
        return 1;
    case 1:
        if (buffer != 0) {
            lbl_804D3FE8 = buffer;
            lbl_804D3FE4 = 1;
            return 1;
        }
        break;
    case 2:
        if (buffer != 0) {
            lbl_804D3FE8 = buffer;
            lbl_804D3FE4 = 2;
            return 1;
        }
        break;
    }
    return 0;
}

// PadSnapshot: copies the four pads into game format.
extern "C" void fn_80005878(PadSnap* out) {
    PADStatus* p = lbl_803CFEE0;
    int i;

    for (i = 0; i < 4; i++) {
        if (p->err == 0) {
            out->connected = 1;
            out->buttons = p->button;
            out->stickX = p->stickX;
            out->stickY = p->stickY;
            out->substickX = p->substickX;
            out->substickY = p->substickY;
            out->triggerRight = p->triggerRight;
            out->triggerLeft = p->triggerLeft;
            out->analogA = p->analogA;
            out->analogB = p->analogB;
        } else {
            out->connected = 0;
        }
        p++;
        out++;
    }
}

// PadAnyButton: nonzero if any pad has a button held.
extern "C" int fn_80005974(void) {
    PADStatus* p = lbl_803CFEE0;
    int i;
    for (i = 0; i < 4; i++) {
        if (p->button != 0)
            return 1;
        p++;
    }
    return 0;
}

// PadMapped: tests a mapped action for the player in bits 16-23 of the key.
extern "C" int fn_800059D0(u32 key) {
    int r;
    int player = (key >> 16) & 0xFF;
    u32 idx = key & 0xFF00FFFF;

    if (lbl_803CFEE0[player].err == 0) {
        r = fn_80005D64(lbl_80341280[lbl_804D3FE0][idx], player);
    } else {
        r = 0;
    }
    return r;
}

extern "C" {
void fn_800E2368(void);
}
void SystemPumpBusy(void);
void ARAMLevelLoaded(void);

extern u32 lbl_804D2580;   // system flag bits
extern GXTexObj* lbl_804D4118;   // texture drawn by the system thread
extern float lbl_804D4094;
extern float lbl_804D2560;

// PadShadowOff: resets the pad hardware wrapper and turns shadowing off.
extern "C" void fn_80005A38(void) {
    fn_800E2368();
    lbl_804D3FE4 = 0;
    lbl_804D3FE8 = 0;
}

void LoadingTick(void) {}

// retail calls this out of line (fn_80007F14)
#pragma auto_inline off
// PadUpdate: polls the pads (or replays the shadow buffer), resets the unplugged ones and runs the repeat counters.
extern "C" int fn_80005A64(float dt) {
    int i;
    u32 reset;

    for (i = 0; i < 4; i++) {
        lbl_803CFF10.prev[i] = lbl_803CFEE0[i];
    }
    if (lbl_804D3FE4 == 0) {
        PADRead(lbl_803CFEE0);
    } else {
        for (i = 0; i < 4; i++) {
            lbl_803CFEE0[i] = lbl_804D3FE8[i];
        }
    }
    PADClamp(lbl_803CFEE0);
    reset = 0;
    for (i = 0; i < 4; i++) {
        if (lbl_803CFEE0[i].err == -1) {
            reset |= lbl_8034EE14[i];
        }
    }
    if (reset != 0) {
        PADReset(reset);
    }
    fn_800062EC(dt);
    fn_800E1EA0(dt);
    return 1;
}
#pragma auto_inline on

// A button's state: 1 just pressed, 2 held, 0 up. The same block opens eleven cases of fn_80005D64 and the four
// directions of fn_800062EC.
static inline int PadButtonState(const PADStatus* pad, const PADStatus* prev, u16 mask) {
    u16 now = pad->button & mask;
    u16 before = prev->button & mask;
    u16 pressed = (before ^ now) & now;

    if (pressed != 0) {
        return 1;
    }
    if (now != 0) {
        return 2;
    }
    return 0;
}

// The same for a stick axis past +8 or -8, and for an analog button (cases of fn_80005D64).
static inline int PadAxisHigh(s8 now, s8 before) {
    if (now > 8) {
        if (before > 8) {
            return 2;
        }
        return 1;
    }
    return 0;
}

static inline int PadAxisLow(s8 now, s8 before) {
    if (now < -8) {
        if (before < -8) {
            return 2;
        }
        return 1;
    }
    return 0;
}

static inline int PadAnalogState(u8 now, u8 before) {
    if (now > 8) {
        if (before > 8) {
            return 2;
        }
        return 1;
    }
    return 0;
}

// PadButtonQuery: the state (0 up, 1 pressed, 2 held) of a logical button of a controller.
extern "C" int fn_80005D64(int button, int player) {
    PADStatus* prev = &lbl_803CFF10.prev[player];
    PADStatus* pad = &lbl_803CFEE0[player];
    int r = 0;

    switch (button) {
    case 1:
        return PadButtonState(pad, prev, PAD_BUTTON_START);
    case 2:
    case 9:
        if (lbl_8034EE00[lbl_804D3FE0] != 0) {
            r = PadAxisHigh(pad->stickX, prev->stickX);
        }
        if (r != 0) {
            return r;
        }
        return PadButtonState(pad, prev, PAD_BUTTON_RIGHT);
    case 3:
    case 8:
        if (lbl_8034EE00[lbl_804D3FE0] != 0) {
            r = PadAxisLow(pad->stickX, prev->stickX);
        }
        if (r != 0) {
            return r;
        }
        return PadButtonState(pad, prev, PAD_BUTTON_LEFT);
    case 4:
    case 6:
        if (lbl_8034EE00[lbl_804D3FE0] != 0) {
            r = PadAxisHigh(pad->stickY, prev->stickY);
        }
        if (r != 0) {
            return r;
        }
        return PadButtonState(pad, prev, PAD_BUTTON_UP);
    case 5:
    case 7:
        if (lbl_8034EE00[lbl_804D3FE0] != 0) {
            r = PadAxisLow(pad->stickY, prev->stickY);
        }
        if (r != 0) {
            return r;
        }
        return PadButtonState(pad, prev, PAD_BUTTON_DOWN);
    case 10:
        return PadButtonState(pad, prev, PAD_BUTTON_A);
    case 11:
        return PadButtonState(pad, prev, PAD_BUTTON_B);
    case 12:
        return PadAxisHigh(pad->substickX, prev->substickX);
    case 13:
        return PadAxisLow(pad->substickX, prev->substickX);
    case 14:
        return PadAxisHigh(pad->substickY, prev->substickY);
    case 15:
        return PadAxisLow(pad->substickY, prev->substickY);
    case 16:
        return PadButtonState(pad, prev, PAD_BUTTON_X);
    case 17:
        return PadButtonState(pad, prev, PAD_BUTTON_Y);
    case 18:
        return PadButtonState(pad, prev, PAD_TRIGGER_Z);
    case 20:
        return PadAnalogState(pad->triggerLeft, prev->triggerLeft);
    case 19:
        return PadAnalogState(pad->triggerRight, prev->triggerRight);
    }
    return 0;
}

// PadRepeatUpdate: the d-pad counters fill while a direction is used (up to 64) and drain otherwise.
extern "C" void fn_800062EC(float dt) {
    int ms = (int)dt;
    int i;

    for (i = 0; i < 4; i++) {
        PADStatus* pad = &lbl_803CFEE0[i];
        PADStatus* prev = &lbl_803CFF10.prev[i];
        int* repeat = lbl_803CFF10.repeat[i];
        int up = PadButtonState(pad, prev, PAD_BUTTON_UP);
        int down = PadButtonState(pad, prev, PAD_BUTTON_DOWN);
        int left = PadButtonState(pad, prev, PAD_BUTTON_LEFT);
        int right = PadButtonState(pad, prev, PAD_BUTTON_RIGHT);

        if (up != 0) {
            repeat[0] += ms;
            if (repeat[0] > 0x40) {
                repeat[0] = 0x40;
            }
            repeat[1] = 0;
        } else if (down != 0) {
            repeat[0] = 0;
            repeat[1] += ms;
            if (repeat[1] > 0x40) {
                repeat[1] = 0x40;
            }
        } else {
            repeat[0] -= ms;
            if (repeat[0] < 0) {
                repeat[0] = 0;
            }
            repeat[1] -= ms;
            if (repeat[1] < 0) {
                repeat[1] = 0;
            }
        }
        if (left != 0) {
            repeat[2] += ms;
            if (repeat[2] > 0x40) {
                repeat[2] = 0x40;
            }
            repeat[3] = 0;
        } else if (right != 0) {
            repeat[2] = 0;
            repeat[3] += ms;
            if (repeat[3] > 0x40) {
                repeat[3] = 0x40;
            }
        } else {
            repeat[2] -= ms;
            if (repeat[2] < 0) {
                repeat[2] = 0;
            }
            repeat[3] -= ms;
            if (repeat[3] < 0) {
                repeat[3] = 0;
            }
        }
    }
}

// LoadingSetState
extern "C" void fn_80006D20(GXTexObj* v) { lbl_804D4118 = v; }

extern "C" void fn_80006D28(void) {}

// SystemFlagsTest
extern "C" u32 fn_80007060(u32 mask) { return lbl_804D2580 & mask; }

// SystemFlagsSet: sets or clears the bits of mask.
extern "C" void fn_8000706C(int mask, int set) {
    if (set != 0) {
        lbl_804D2580 |= mask;
    } else {
        lbl_804D2580 &= ~mask;
    }
}

// FileFlushBuffer / fn_800070C0 / fn_800070E0 / fn_80007118: byte-swap helpers, hand-written assembly in retail.
// CW's __lwbrx/__lhbrx built-ins were tried first (AGENTS rule): C never gives retail's 16-byte frame with the
// parameter spills (and `and. r4,r4,r4` / subfc. are not compiler output). The prologue is spelled out because
// retail puts the cmplwi between the stwu and the spills, which `fralloc` does not emit.

// FileFlushBuffer: byte-swaps every 32-bit word of a buffer in place (little-endian data).
extern "C" asm void FileFlushBuffer(void* buf, int bytes) {
    nofralloc
    stwu r1, -16(r1)
    cmplwi r3, 0
    stw r3, 8(r1)
    stw r4, 12(r1)
    beq done
    and. r4, r4, r4
    beq done
    li r5, 4
loop:
    subfc. r4, r5, r4
    lwbrx r0, r4, r3
    stwx r0, r4, r3
    bne- loop
done:
    addi r1, r1, 16
    blr
}

// ByteSwap32: byte-swaps one 32-bit word in place.
extern "C" asm void fn_800070C0(void* p) {
    nofralloc
    stwu r1, -16(r1)
    cmplwi r3, 0
    stw r3, 8(r1)
    beq done
    lwbrx r0, r0, r3
    stwx r0, r0, r3
done:
    addi r1, r1, 16
    blr
}

// ByteSwap16Array: byte-swaps every 16-bit word of a buffer in place.
extern "C" asm void fn_800070E0(void* buf, int bytes) {
    nofralloc
    stwu r1, -16(r1)
    cmplwi r3, 0
    stw r3, 8(r1)
    stw r4, 12(r1)
    beq done
    and. r4, r4, r4
    beq done
    li r5, 2
loop:
    subfc. r4, r5, r4
    lhbrx r0, r4, r3
    sthx r0, r4, r3
    bne- loop
done:
    addi r1, r1, 16
    blr
}

// ByteSwap16: byte-swaps one 16-bit word in place.
extern "C" asm void fn_80007118(void* p) {
    nofralloc
    stwu r1, -16(r1)
    cmplwi r3, 0
    stw r3, 8(r1)
    beq done
    lhbrx r0, r0, r3
    sthx r0, r0, r3
done:
    addi r1, r1, 16
    blr
}

// SystemPump
extern "C" void fn_80007138(void) { SystemPumpBusy(); }

extern "C" void fn_8000719C(float v) { lbl_804D4094 = v; }

extern "C" float fn_800071A4(void) { return lbl_804D4094; }

extern "C" void fn_800071AC(void) { ARAMLevelLoaded(); }

// Swaps in a new value, returning the old one.
extern "C" float fn_80007244(float v) {
    float old = lbl_804D2560;

    lbl_804D2560 = v;
    return old;
}

extern "C" {
void fn_8003CF98(void);
void fn_80093180(void);
void fn_800930D0(void);
}
void StreamSlotsRelease(void);
void StreamSlotsStartPending(void);
void TurfReleaseFinished(void);
void TurfStartPending(void);
void TextureFlushReleases(void);
void ModelFlushRequests(void);
void TextureFlushRequests(void);

struct ScreenRect {
    short x0, x1, y0, y1;
};
extern ScreenRect lbl_804D400C;   // screen rectangle
extern int lbl_804D4084;
extern int lbl_804D2548;
extern float lbl_804D2540;
extern void (*lbl_804D405C)(int);   // reset callback
extern int lbl_804D4060;
extern int lbl_804D4048;
extern u8 lbl_804D403C, lbl_804D403D, lbl_804D403E;
extern u8 lbl_804D4040[4];   // clear color
extern int lbl_804D4024;
extern char lbl_8034EE8C[];
extern char lbl_803CFFE4[];

// ResourceFlush: lets every cache release and request what it queued.
extern "C" void fn_80007158(void) {
    StreamSlotsRelease();
    TurfReleaseFinished();
    fn_8003CF98();
    TextureFlushReleases();
    fn_80093180();
    StreamSlotsStartPending();
    TurfStartPending();
    ModelFlushRequests();
    TextureFlushRequests();
    fn_800930D0();
}

// SetScissorOffset: converts a position in 640x448 screen units to the current screen rectangle.
extern "C" void fn_800071CC(int x, int y) {
    ScreenRect* r = &lbl_804D400C;
    GXSetScissorBoxOffset(x * (r->x1 - r->x0) / 640, y * (r->y1 - r->y0) / 448);
}

extern "C" void fn_80008790(void (*a)(int), int b) {
    lbl_804D405C = a;
    lbl_804D4060 = b;
}

extern "C" void fn_8000879C(const char* s) { strcpy(lbl_8034EE8C, s); }

// Swaps in a new value, returning the old one.
extern "C" int fn_800087C8(int v) {
    int old = lbl_804D4048;
    lbl_804D4048 = v;
    return old;
}

extern "C" void fn_800087D8(u8 r, u8 g, u8 b) {
    lbl_804D403C = r;
    lbl_804D403D = g;
    lbl_804D403E = b;
}

extern "C" void fn_80008940(u8 r, u8 g, u8 b) {
    lbl_804D4040[0] = r;
    lbl_804D4040[1] = g;
    lbl_804D4040[2] = b;
    lbl_804D4040[3] = 0xFF;
}

int SysHeapFreeBytes(void) { return OSCheckHeap(lbl_804D4024); }

// GfxSetCullMode: swaps front/back culling when mirrored. The parameter is probably a GXCullMode in retail: with that
// type this function and the copies inlined in fn_80009E44 and others match; the name in symbols.txt says int.
void GfxSetCullMode(GXCullMode mode) {
    if (lbl_804D4084 == 0) {
        GXSetCullMode(mode);
    } else {
        if (mode == GX_CULL_FRONT) {
            mode = GX_CULL_BACK;
        } else if (mode == GX_CULL_BACK) {
            mode = GX_CULL_FRONT;
        }
        GXSetCullMode(mode);
    }
}

extern "C" void fn_80008B94(int mode) {
    if (lbl_804D2548 != mode) {
        lbl_804D2548 = mode;
        GXSetClipMode(GX_CLIP_ENABLE);
    }
}

// Disc error messages (.data 0x8034EE78); their literals open this file's string pool at 0x803414AC.
const char* lbl_8034EE78[5] = {
    "AN ERROR HAS OCCURRED. TURN THE\nPOWER OFF AND REFER TO THE NINTENDO\nGAMECUBE INSTRUCTION BOOKLET FOR\nFURTHER INSTRUCTIONS.",
    "            PLEASE INSERT THE\n                    Geist\n                 GAME DISC.",
    "THE DISC COVER IS OPEN. IF YOU WANT\nTO CONTINUE THE GAME, PLEASE CLOSE\nTHE DISC COVER.",
    "            PLEASE INSERT THE\n                    Geist\n                 GAME DISC.",
    "THE GAME DISC COULD NOT BE READ.\nPLEASE READ THE NINTENDO GAMECUBE\nINSTRUCTION BOOKLET FOR MORE\nINFORMATION.",
};


extern "C" float fn_80008C70(void) { return lbl_804D2540; }

extern "C" void fn_80008C78(void* m) { PSMTXCopy((float(*)[4])lbl_803CFFE4, (float(*)[4])m); }


extern "C" {
void fn_8000FF7C(void);
void fn_8010F7EC(void);
void fn_801D8FC8(void);
void fn_80013F50(void);
void fn_80040600(void);
double tan(double x);
}
void DeferFlush0to2(void);
void MeshNop0(void);

struct VtxDescSet {
    GXVtxDescList list[6];
};

struct DebugLine {
    int from[3];     // 0x00
    int to[3];     // 0x0C
    u8 r, g, b;      // 0x18
    u8 pad1b;
};

extern int lbl_804D4038;
extern int lbl_804D2530;
extern VtxDescSet lbl_8034F018[];
extern int lbl_803D712C[];
extern int lbl_803D7328[];
extern u32 lbl_804D4074;   // page faults this frame
extern u32 lbl_804D407C;   // page faults that wrote a page back
extern int lbl_804D4034;
extern DebugLine lbl_803D0114[0x400];
extern float lbl_804D2544;
extern int lbl_804D4050;
extern int lbl_804D4054;
extern int lbl_804D4058;
extern int lbl_804D2550;

// Draw2DBegin640x480
extern "C" void fn_80008CA4(void) {
    Mtx44 m;
    Mtx44 id;

    C_MTXOrtho(m, 480.0f, 0.0f, 0.0f, 640.0f, 0.0f, -1.0f);
    GXSetProjection(m, GX_ORTHOGRAPHIC);
    PSMTX44Identity(id);
    GXLoadPosMtxImm((float(*)[4])id, 0);
    GXSetCurrentMtx(0);
    lbl_804D4038 = 0;
}

// Draw2DBeginUnit
extern "C" void fn_80008D10(void) {
    Mtx44 m;
    Mtx44 id;

    C_MTXOrtho(m, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, -1.0f);
    GXSetProjection(m, GX_ORTHOGRAPHIC);
    PSMTX44Identity(id);
    GXLoadPosMtxImm((float(*)[4])id, 0);
    GXSetCurrentMtx(0);
    lbl_804D4038 = 0;
}

extern "C" void fn_80008D7C(void) {
    lbl_804D2530 = -1;
    fn_8000FF7C();
    fn_8010F7EC();
    fn_801D8FC8();
}

void GfxSetVtxDesc(int set) {
    if (set != lbl_804D2530) {
        GXClearVtxDesc();
        GXSetVtxDescv(lbl_8034F018[set].list);
        lbl_804D2530 = set;
    }
}

extern "C" void fn_80008DFC(int i) {
    lbl_803D712C[i] = lbl_804D4074 - lbl_803D712C[i];
    lbl_803D7328[i] = lbl_804D407C - lbl_803D7328[i];
}

extern "C" void fn_80008E34(int i) {
    lbl_803D712C[i] = lbl_804D4074;
    lbl_803D7328[i] = lbl_804D407C;
}

void GfxSetFogA(int on);
void GfxSetFogB(int on);
void GfxSetFogC(int on);
extern int lbl_804D4080;

// Stores the mode and switches the three fog flags for it.
extern "C" void fn_80008E5C(int mode) {
    lbl_804D4080 = mode;
    switch (mode) {
    case 0:
        GfxSetFogC(1);
        break;
    case 1:
        GfxSetFogC(1);
        break;
    case 2:
        GfxSetFogC(0);
        GfxSetFogB(0);
        GfxSetFogA(0);
        break;
    case 3:
        GfxSetFogC(0);
        GfxSetFogB(0);
        GfxSetFogA(0);
        break;
    }
}

extern "C" void fn_80008EF0(Vec* in, Vec* out) { PSMTX44MultVecSR((float(*)[4])lbl_803CFFE4, in, out); }

extern "C" void fn_80008F24(Vec* in, Vec* out) { PSMTXMultVec((float(*)[4])lbl_803CFFE4, in, out); }

extern "C" void fn_80008F58(void) { lbl_804D4034 = 0; }

// Queues a colored debug line whose end points are given as floats.
extern "C" void fn_800090BC(float* from, float* to, u8 r, u8 g, u8 b) {
    if (lbl_804D4034 < 0x400) {
        DebugLine* line = &lbl_803D0114[lbl_804D4034];
        line->from[0] = (int)from[0];
        line->from[1] = (int)from[1];
        line->from[2] = (int)from[2];
        line->to[0] = (int)to[0];
        line->to[1] = (int)to[1];
        line->to[2] = (int)to[2];
        lbl_804D4034++;
        line->r = r;
        line->g = g;
        line->b = b;
    }
}

// DebugLineAdd: queues a colored debug line (up to 1024 per frame).
extern "C" void fn_80009170(int* from, int* to, u8 r, u8 g, u8 b) {
    int n = lbl_804D4034;
    DebugLine* l;

    if (n >= 0x400) {
        return;
    }
    l = &lbl_803D0114[n];
    l->from[0] = from[0];
    l->from[1] = from[1];
    l->from[2] = from[2];
    l->to[0] = to[0];
    l->to[1] = to[1];
    l->to[2] = to[2];
    l->r = r;
    l->g = g;
    l->b = b;
    lbl_804D4034 = n + 1;
}

// Focal length in pixels for a field of view.
extern "C" float fn_800097B4(void) { return 240.0f * (float)tan(1.5707964f - lbl_804D2544 / 2.0f); }

extern "C" void fn_80009E10(void) {
    lbl_804D2548 = -2;
    DeferFlush0to2();
    fn_80013F50();
    fn_80040600();
    MeshNop0();
}

extern "C" int fn_8000A9E0(void) {
    if (lbl_804D4050 != 0 && lbl_804D4054 != 0) {
        return 1;
    }
    return 0;
}

extern "C" void fn_8000AA08(void) { lbl_804D4058 = 0; }

extern "C" void fn_8000AA14(void) { lbl_804D4058 = 1; }

extern "C" void fn_8000ADD0(int v) { lbl_804D2550 = v; }

extern "C" void fn_8000ADD8(void) {}

extern "C" {
void fn_8004065C(void);
void fn_801D8D30(void);
void fn_80234DAC(void);
void fn_800F724C(void);
void fn_801D8D3C(void);
int fn_80286EAC(void);
void fn_800E23CC(void);
void fn_8000BC5C(int arg);
void* MemAlloc(int size, const char* file, int line);
void MemFree(void* p, const char* file, int line);
}
void TevResetCache(void);
void TevFreeBuffers(void);
void TurfInit(void);
void TurfShutdown(void);
void MeshNop1(void);
void TextureReleaseAll(void);
void GfxLightsClearStats(void);
void ModelTableInit(void);
void TextureSystemInit(void);
void MeshEnable(void);
void DeferNop(void);
void DeferShutdown(void);
void MemShutdown(void);
void ARQReset(void);
extern float gAspectScale;
extern float lbl_804D2540;
extern int lbl_804D404C;
extern OSThread* lbl_804D40E8;
extern int lbl_804D40FC;
extern int lbl_804D40F0;
extern int lbl_804D40EC;
extern int lbl_804D4110;
extern int lbl_804D4070;
extern int lbl_804D4078;

struct CameraState {
    GXRenderModeObj mode;   // 0x00: the adjusted video mode
    u32 arBlocks[10];       // 0x3C: ARInit's block list
    Mtx44 pos;       // 0x64: view matrix
    Mtx nrm;         // 0xA4 (stride 0x40)
    u8 pad_[0xE4 - 0xA4 - sizeof(Mtx)];
    Mtx44 proj;      // 0xE4
    float frustum[1];  // 0x124: written by ViewFrustumUpdate
};
extern CameraState lbl_803CFF80;

// Loads a camera's projection and position/normal matrices into GX. Retail holds the block of fn_800092CC in
// fn_8000BC5C too, on the camera pointer that function already holds.
static inline void LoadCameraMatrices(CameraState* c) {
    GXSetProjection(c->proj, GX_PERSPECTIVE);
    GXLoadPosMtxImm(c->pos, 0);
    GXLoadNrmMtxImm(c->nrm, 0);
    GXSetCurrentMtx(0);
}

// LoadCameraMatrices: the current camera's.
extern "C" void fn_800092CC(void) {
    CameraState* c = &lbl_803CFF80;

    GXSetProjection(c->proj, GX_PERSPECTIVE);
    GXLoadPosMtxImm(c->pos, 0);
    GXLoadNrmMtxImm(c->nrm, 0);
    GXSetCurrentMtx(0);
}

extern "C" void fn_800097F0(void) {
    CameraState* c = &lbl_803CFF80;

    GXSetProjection(c->proj, GX_PERSPECTIVE);
    GXLoadPosMtxImm(c->pos, 0);
    GXLoadNrmMtxImm(c->nrm, 0);
    GXSetCurrentMtx(0);
}

// LoadModelMatrix: concatenates a matrix with the view matrix and loads it into GX slot `slot`.
extern "C" void fn_80009324(Mtx m, int slot) {
    // 4x4 buffers: retail's frame puts the two matrices 0x40 apart.
    Mtx44 c;
    Mtx44 n;

    PSMTXConcat((float(*)[4])lbl_803CFFE4, m, c);
    GXLoadPosMtxImm(c, slot);
    PSMTXInvXpose(c, n);
    GXLoadNrmMtxImm(n, slot);
    GXSetCurrentMtx(slot);
    lbl_804D4038 = 1;
}

extern const float lbl_804D5EA4;    // -1.0f; retail negates it at run time

// TextureProjectionMatrix: out = lightPerspective * in.
extern "C" void fn_80009848(Mtx out, Mtx in, float fov) {
    Mtx m;
    float trans = -lbl_804D5EA4 / 2.0f;

    C_MTXLightPerspective(m, lbl_804D2540 + fov, gAspectScale, 0.5f, -0.5f, trans, trans);
    PSMTXConcat(m, in, out);
}

extern "C" void fn_8000AE40(void) {
    TurfShutdown();
    fn_8004065C();
    MeshNop1();
    TextureReleaseAll();
}

extern "C" void fn_8000AFB0(void) {
    GfxLightsClearStats();
    TurfInit();
    ModelTableInit();
    TextureSystemInit();
    MeshEnable();
    DeferNop();
    lbl_804D4034 = 0;
    TevResetCache();
    fn_801D8D30();
    fn_80234DAC();
    lbl_804D404C = VIGetRetraceCount();
}

extern "C" void fn_8000B000(void) {
    fn_800F724C();
    ARQReset();
    DeferShutdown();
    TevFreeBuffers();
    fn_801D8D3C();
    MemShutdown();
}

extern "C" void fn_8000B5CC(void) {
    if (lbl_804D40FC != 0 && lbl_804D40E8 != 0) {
        OSResumeThread(lbl_804D40E8);
    }
}

extern "C" void fn_8000C328(void) { lbl_804D40F0 = 1; }

// Idle loop: adds fn_80286EAC() to the counter forever (retail has no epilogue).
extern "C" void fn_8000C334(void) {
    for (;;) {
        lbl_804D40EC += fn_80286EAC();
    }
}

// FrameCountersAdd
extern "C" void fn_8000C354(int a, int b, int c, int d, int doExtra) {
    lbl_804D4074 += 1;
    lbl_804D4078 = lbl_804D4078 + d;
    if (doExtra != 0) {
        lbl_804D407C += 1;
    }
}


extern "C" void fn_80006558(int on) {
    if (on != 0) {
        lbl_804D40FC = 1;
    } else {
        lbl_804D2580 |= 1;
        lbl_804D40FC = 0;
        lbl_804D4110 = 0;
        GXSetCurrentGXThread();
    }
}

// retail calls this out of line (fn_800067F8)
#pragma auto_inline off
extern "C" void fn_800065A4(void) {
    fn_8000BC5C(0);
    fn_8000BC5C(-1);
    lbl_804D4070 = 0;
}
#pragma auto_inline on

// retail calls this out of line (fn_8000B034)
#pragma auto_inline off
extern "C" void fn_80005CEC(void) {
    PADStatus* p = lbl_803CFEE0;

    memset((char*)p + 0x30, 0, 0x30);
    memset((char*)p, 0, 0x30);
    memset((char*)p + 0x60, 0, 0x40);
    PADInit();
    fn_800E23CC();
    lbl_804D3FE0 = 0;
    lbl_804D3FE4 = 0;
    lbl_804D3FE8 = 0;
}
#pragma auto_inline on

// Empty in retail (variadic stubs): the game's own OSReport/OSPanic do nothing in this build.
extern "C" void OSReport(const char* msg, ...) {}
extern "C" void OSPanic(const char* file, int line, const char* msg, ...) {}

extern int lbl_804D252C;
extern float lbl_804D2538;
extern float lbl_804D253C;
extern float lbl_804D254C;
extern int lbl_804D4064;

struct FogParams {
    float a;      // 0x00
    int b;        // 0x04
    u8 color[4];  // 0x08
    float c;      // 0x0C
    float d;      // 0x10
};

// FogGetParams
extern "C" void fn_80008AD8(FogParams* out) {
    out->b = lbl_804D252C;
    out->color[0] = lbl_804D4040[0];
    out->color[1] = lbl_804D4040[1];
    out->color[2] = lbl_804D4040[2];
    out->color[3] = lbl_804D4040[3];
    out->c = lbl_804D2538;
    out->d = lbl_804D253C;
    out->a = lbl_804D254C;
}

void GfxLightsBeginFrame(void);

// FrameSetup: resets render state at the start of a frame unless `skip` is set.
extern "C" void fn_80009E44(int arg, int skip) {
    if (skip != 0) {
        lbl_804D4064 = arg;
        fn_8000BC5C(-1);
    } else {
        lbl_804D2548 = -2;
        DeferFlush0to2();
        fn_80013F50();
        fn_80040600();
        MeshNop0();
        GfxSetCullMode(GX_CULL_FRONT);
        lbl_804D4064 = arg;
        fn_8000BC5C(-1);
        GfxLightsBeginFrame();
    }
}

extern GXRenderModeObj* lbl_804D4020;   // video mode in use
extern float lbl_804D2564;
extern void* lbl_804D3FF0;   // external frame buffers
extern void* lbl_804D3FF4;
extern void* lbl_804D3FF8;   // the one being copied to
extern int lbl_804D4044;     // display copy gamma
extern int lbl_804D257C;     // nonzero: display lists do not save the GX context
extern u32 lbl_804D402C;     // retrace count of the last swap
extern int lbl_804D2524;     // VI is still blanked
extern "C" {
int fn_80007254(u8* vfilter, float gamma, float scale);
void fn_8000B970(void);
}

// Sets up the EFB to XFB copy from the current video mode and gamma. Retail has this same block in fn_800065D8 and
// fn_8000C030.
static inline void DispCopySetup() {
    u8 vfilter[7];
    float gamma;

    GXSetDispCopyGamma((GXGamma)lbl_804D4044);
    GXSetDispCopySrc(0, 0, lbl_804D4020->fbWidth, lbl_804D4020->efbHeight);
    GXSetDispCopyDst(lbl_804D4020->fbWidth, lbl_804D4020->xfbHeight);
    GXSetDispCopyYScale((float)lbl_804D4020->xfbHeight / (float)lbl_804D4020->efbHeight);
    gamma = lbl_804D2560 + lbl_804D4094;
    if (gamma < 0.0f) {
        gamma = 0.0f;
    } else if (gamma > 2.0f) {
        gamma = 2.0f;
    }
    fn_80007254(vfilter, gamma, lbl_804D2564);
    GXSetCopyFilter(lbl_804D4020->aa, lbl_804D4020->sample_pattern, GX_TRUE, vfilter);
}

// Copies the frame buffer out to the screen and switches buffers (the system thread's frame end).
// retail calls this out of line (fn_800067F8)
#pragma auto_inline off
extern "C" void fn_800065D8(void) {
    lbl_804D4070 = 1;
    DispCopySetup();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXCopyDisp(lbl_804D3FF8, lbl_804D2580 & 1);
    lbl_804D402C = VIGetRetraceCount();
    VISetNextFrameBuffer(lbl_804D3FF8);
    if (lbl_804D2524 != 0) {
        VISetBlack(FALSE);
        lbl_804D2524 = 0;
    }
    VIFlush();
    lbl_804D3FF8 = lbl_804D3FF8 == lbl_804D3FF0 ? lbl_804D3FF4 : lbl_804D3FF0;
    if (lbl_804D257C != 0) {
        GXSetMisc(GX_MT_DL_SAVE_CONTEXT, 0);
    } else {
        GXSetMisc(GX_MT_DL_SAVE_CONTEXT, 1);
    }
    fn_8000B970();
}
#pragma auto_inline on

struct TrailBuffer {
    float* verts;   // 0x00: xyz vertex ring
    int count;      // 0x04
    int end;        // 0x08
    int max;        // 0x0C
    u8 base[4];     // 0x10
    float dr;       // 0x14
    float dg;       // 0x18
    float db;       // 0x1C
    float da;       // 0x20
};
void TrailBufferInit(TrailBuffer* t, float* points, u32 count, u32 a, u32 b, u32 c, u32 d, u8 r, u8 g, u8 bl, u8 al);
void GfxSetMaterial(void* material);
void CubeTevOneStageTextured();
void GfxLoadTexObj(GXTexObj* obj, int map);
extern "C" {
void fn_800065D8(void);
void fn_80006D2C(int a, int b);
void fn_800E1BD8(int a, int b, int c, int d, int e);
void fn_801D8A68(int mode);
void MusicStop(void);
}
extern int lbl_804D4114;            // trail buffers are set up
extern int lbl_804D4068;
extern u8 lbl_8034F198[4][4];       // trail colours, one per controller
extern float lbl_803DA0C0[4][32][3];
extern TrailBuffer lbl_803DA6C0[4];

// The same four rumble-motor calls appear three times in retail (fn_800067F8 and fn_800065D8's callers).
static inline void PadStopRumble() {
    fn_800E1BD8(0, 0, 1, 0, 0);
    fn_800E1BD8(1, 0, 1, 0, 0);
    fn_800E1BD8(2, 0, 1, 0, 0);
    fn_800E1BD8(3, 0, 1, 0, 0);
}

// Sets up the four controller trails once. Retail holds this same block in fn_800067F8 and fn_80006D2C.
static inline void TrailInitOnce() {
    if (lbl_804D4114 == 0) {
        lbl_804D4114 = 1;
        for (int i = 0; i < 4; i++) {
            u8 r = lbl_8034F198[i][0];
            u8 g = lbl_8034F198[i][1];
            u8 b = lbl_8034F198[i][2];
            TrailBufferInit(&lbl_803DA6C0[i], lbl_803DA0C0[i][0], 32, r, g, b, 0xFF, r >> 1, g >> 1, b >> 1, 0);
        }
    }
}

// The reset-button handling. Retail has this same block in SystemPoll, fn_800067F8 and fn_8000786C, ahead of
// SystemPoll's own definition, so it is an inline helper (-inline auto cannot inline a later function).
static inline void SystemResetPoll() {
    if (lbl_804D4068 == 0) {
        if (OSGetResetButtonState() != 0) {
            lbl_804D4050 = 1;
        }
        if (lbl_804D4050 != 0 && OSGetResetButtonState() == 0) {
            lbl_804D4054 = 1;
            PadStopRumble();
        }
        if (lbl_804D4050 != 0 && lbl_804D4054 != 0 && lbl_804D4058 == 0) {
            lbl_804D4050 = 0;
            lbl_804D4054 = 0;
            PADRecalibrate(0xF0000000);
            MusicStop();
            if (lbl_804D405C != 0) {
                lbl_804D405C(lbl_804D4060);
            }
            VISetBlack(TRUE);
            VIFlush();
            VIWaitForRetrace();
            if (DVDCheckDisk()) {
                OSReport("Resetting: code=%d\n", lbl_804D2550);
                PadStopRumble();
                OSResetSystem(0, lbl_804D2550, 0);
            } else {
                PadStopRumble();
                OSReport("Resetting: Hot Reset\n", lbl_804D2550);
                OSResetSystem(1, 0, 0);
            }
        }
    }
}

// SystemThread: watches the reset button and redraws the last picture each time the thread is resumed.
extern "C" void fn_800067F8(void) {
    lbl_804D40E8 = OSGetCurrentThread();
    TrailInitOnce();
    for (;;) {
        OSSuspendThread(lbl_804D40E8);
        OSCheckActiveThreads();
        SystemResetPoll();
        GXSetCurrentGXThread();
        fn_800065D8();
        if (lbl_804D4118 != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaUpdate(GX_FALSE);
            GXSetColorUpdate(GX_TRUE);
            GfxSetCullMode(GX_CULL_NONE);
            GfxLoadTexObj(lbl_804D4118, 0);
            fn_801D8A68(2);
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
            GXBegin(GX_QUADS, GX_VTXFMT2, 4);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(0.0f, 0.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(0.0f, 1.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(0.0f, 1.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(1.0f, 1.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(1.0f, 1.0f);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(1.0f, 0.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(1.0f, 0.0f);
            GXTexCoord2f32(0.0f, 0.0f);
        }
        fn_80006D2C(-4, 0);
        fn_800065A4();
    }
}
extern int lbl_804D411C;   // trail phase
extern "C" float fn_800A1418(float x);   // cosine of a scaled angle
extern "C" float fn_800A1394(float x);   // sine of a scaled angle
void Draw2DBegin();
void Draw2DEnd();
void Draw3DBeginLineSimple(float width, int mode);
struct DrawStrip;
void DrawLineStrip(DrawStrip* s, u8 r, u8 g, u8 b, u8 a);
void DrawClearTexOffsets();
void TrailBufferPush(TrailBuffer* t, float* pos);

// Draws the four controller trails circling the screen (the system thread's "busy" picture).
extern "C" void fn_80006D2C(int mode, int bright) {
    Draw2DBegin();
    TrailInitOnce();
    for (int i = 0; i < 4; i++) {
        int t = lbl_804D411C + i * 0xC1C;
        float a = t / 50.0f;
        float x = 0.125f * fn_800A1418(a) + 0.875f;
        float y = 0.125f * fn_800A1394(a) + 0.875f;
        float px = 80.0f * (x * fn_800A1418(t / 5.0f)) + 530.0f;
        float py = 25.0f * (y * fn_800A1394(t / 7.0f)) + 45.0f;
        char c = 0x40;
        if (bright != 0) {
            c = 0x80;
        }
        float pos[3] = {0.0f, 0.0f, 0.0f};
        pos[0] = px;
        pos[1] = py;
        TrailBufferPush(&lbl_803DA6C0[i], pos);
        Draw3DBeginLineSimple(6.0f, mode);
        DrawLineStrip((DrawStrip*)&lbl_803DA6C0[i], c, c, c, 0xFF);
        DrawClearTexOffsets();
        Draw3DBeginLineSimple(4.0f, mode);
        DrawLineStrip((DrawStrip*)&lbl_803DA6C0[i], c, c, c, 0xFF);
        DrawClearTexOffsets();
        c = 0x80;
        if (bright != 0) {
            c = 0xFF;
        }
        Draw3DBeginLineSimple(3.0f, mode);
        DrawLineStrip((DrawStrip*)&lbl_803DA6C0[i], c, c, c, 0xFF);
        DrawClearTexOffsets();
    }
    Draw2DEnd();
    lbl_804D411C += 5;
}
// Builds the 7-tap vertical copy filter: `gamma` times 64 is the total weight, `scale` of it goes to the middle
// three taps and the rest to the four side taps; the first taps of each group take the remainder. Returns whether
// every tap fits in 6 bits.
extern "C" int fn_80007254(u8* vfilter, float gamma, float scale) {
    float total = gamma * 64.0f;
    float middle = total * scale;
    float side = total - middle;
    int middleExtra = (int)middle % 3;
    u8 middleShare = middle / 3.0f;
    int sideExtra = (int)side % 4;
    u8 sideShare = side * 0.25f;

    u8 sideTap[4];
    u8 middleTap[3];
    int i;

    for (i = 0; i < 4; i++) {
        if (i < sideExtra) {
            sideTap[i] = sideShare + 1;
        } else {
            sideTap[i] = sideShare;
        }
    }
    for (i = 0; i < 3; i++) {
        if (i < middleExtra) {
            middleTap[i] = middleShare + 1;
        } else {
            middleTap[i] = middleShare;
        }
    }
    vfilter[0] = sideTap[0];
    vfilter[1] = sideTap[2];
    vfilter[2] = middleTap[0];
    vfilter[3] = middleTap[1];
    vfilter[4] = middleTap[2];
    vfilter[5] = sideTap[1];
    vfilter[6] = sideTap[3];
    return ((vfilter[0] | vfilter[1] | vfilter[2] | vfilter[3] | vfilter[4] | vfilter[5] | vfilter[6]) & ~0x3F) == 0;
}

extern "C" int fn_80010448(int id, int a);

// A screen rectangle in unit coordinates.
struct UnitRect {
    float x0, y0, x1, y1;
};

// Fills count rectangles of the screen with black (z = 0.1).
extern "C" void fn_80007400(int count, UnitRect* rects) {
    int verts = count * 4;

    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    fn_80008D10();
    fn_80010448(-3, 0);
    GXBegin(GX_QUADS, GX_VTXFMT2, verts);
    for (int i = count; i != 0; i--) {
        GXPosition3f32(rects->x0, rects->y0, 0.1f);
        GXColor4u8(0, 0, 0, 0xFF);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(rects->x0, rects->y1, 0.1f);
        GXColor4u8(0, 0, 0, 0xFF);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(rects->x1, rects->y1, 0.1f);
        GXColor4u8(0, 0, 0, 0xFF);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(rects->x1, rects->y0, 0.1f);
        GXColor4u8(0, 0, 0, 0xFF);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        rects++;
    }
}
// Draws count black line segments (two points each) over the screen.
extern "C" void fn_8000761C(int count, void* data) {
    float (*points)[2] = (float (*)[2])data;
    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    fn_80008D10();
    fn_80010448(-3, 0);
    int verts = count * 2;
    GXSetLineWidth(6, GX_TO_ZERO);
    GXBegin(GX_LINES, GX_VTXFMT2, verts);
    for (int i = verts; i != 0; i--) {
        GXPosition3f32((*points)[0], (*points)[1], 0.1f);
        GXColor4u8(0, 0, 0, 0xFF);
        GXTexCoord2f32(0.0f, 0.0f);
        GXTexCoord2f32(0.0f, 0.0f);
        points++;
    }
}
// Debug text output, compiled out in retail (the body is empty; only the varargs spill remains).
void DebugPrintf(const char* fmt, ...)
{
}
extern int lbl_804D4068;
extern "C" void fn_80008304(int status);
extern "C" void fn_80007F14(void);
// The disc check while idle. Retail has it inside FileReadSync, ahead of SystemIdle's own definition, so it is an
// inline helper.
static inline void SystemDiscCheck() {
    int status;
    if (lbl_804D4068 == 0) {
        status = DVDGetDriveStatus();
        fn_80008304(status);
        if (DVDCheckDisk() && status == 2) {
            fn_80007F14();
        }
    }
}

extern OSMutex gDVDMutex;

// Reads from the disc and waits for it, handling disc errors and the reset button meanwhile.
extern "C" int fn_8000786C(DVDFileInfo* fi, void* dst, int size, int offset) {
    int status;

    OSLockMutex(&gDVDMutex);
    fn_80008304(DVDGetDriveStatus());
    DVDReadAsyncPrio(fi, dst, size, offset, 0, 2);
    do {
        status = DVDGetCommandBlockStatus(&fi->cb);
        switch (status) {
        case DVD_STATE_FATAL_ERROR:
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            OSUnlockMutex(&gDVDMutex);
            int done = 0;
            while (done == 0) {
                OSYieldThread();
                status = DVDGetCommandBlockStatus(&fi->cb);
                switch (status) {
                case DVD_STATE_FATAL_ERROR:
                case DVD_STATE_NO_DISK:
                case DVD_STATE_COVER_OPEN:
                case DVD_STATE_WRONG_DISK:
                case DVD_STATE_RETRY:
                    break;
                default:
                    done = 1;
                    break;
                }
            }
            OSLockMutex(&gDVDMutex);
            break;
        }
        SystemResetPoll();
    } while (status != 0);
    OSUnlockMutex(&gDVDMutex);
    return size;
}

extern int lbl_804D2588;

// Same wait as fn_8000786C, also running the disc check every pass.
int FileReadSync(void* file, void* dst, int size, int offset) {
    int wait = 100000;
    int status;

    OSLockMutex(&gDVDMutex);
    fn_80008304(DVDGetDriveStatus());
    DVDReadAsyncPrio((DVDFileInfo*)file, dst, size, offset, 0, 2);
    do {
        status = DVDGetCommandBlockStatus(&((DVDFileInfo*)file)->cb);
        fn_80008304(status);
        SystemDiscCheck();
        SystemResetPoll();
        if (wait <= 0) {
            wait = lbl_804D2588;
        } else {
            wait--;
        }
    } while (status != 0);
    OSUnlockMutex(&gDVDMutex);
    return size;
}

// Polls the drive while idle: runs the disc-error handler when the cover is open and no disc is in.
void SystemIdle(void) { SystemDiscCheck(); }
extern int lbl_804D4108;
extern "C" {
void fn_800EBED8(int style, int height);
void fn_800EC0C4(int style, int height);
void fn_800EBCC4(int style, int height);
void fn_800ECB18(void);
void fn_801EA880(const char* fmt, GXColor color, int x, int y, int w, int h, int flags);
void fn_801EAEAC(void);
}
float LoadingTime();

// Shows the "insert the game disc" box while the drive reports status 2, handling the reset button.
extern "C" void fn_80007F14(void) {
    OSTick start = OSGetTick();
    OSTick now = OSGetTick();
    int status = DVDGetDriveStatus();

    while (status == 2 && (float)OSTicksToMilliseconds(now - start) < 250.0f) {
        now = OSGetTick();
        status = DVDGetDriveStatus();
    }
    if (status == 2) {
        const char* msg = lbl_8034EE78[1];
        int lines = 0;
        const char* c;

        lbl_804D4108 = 1;
        GXColor color = {200, 200, 200, 255};
        for (c = msg; *c != '\0'; c++) {
            if (*c == '\n') {
                lines++;
            }
        }
        lbl_804D4068 = 1;
        int height = (lines + 1) * 25 + 40;
        PadStopRumble();
        fn_800EBED8(0x21C, height);
        LoadingTime();
        status = DVDGetDriveStatus();
        int y = 480 - (480 - height) / 2 - 20;
        while (status == 2) {
            fn_80005A64(LoadingTime());
            fn_800ECB18();
            fn_800EC0C4(0x21C, height);
            fn_801EA880(msg, color, 0x46, y, 14, 16, 0);
            fn_801EAEAC();
            if (OSGetResetButtonState() != 0) {
                while (OSGetResetButtonState() != 0) {
                }
                PadStopRumble();
                PADRecalibrate(0xF0000000);
                if (lbl_804D405C != 0) {
                    lbl_804D405C(lbl_804D4060);
                }
                VISetBlack(TRUE);
                VIFlush();
                VIWaitForRetrace();
                if (DVDCheckDisk()) {
                    MusicStop();
                    PadStopRumble();
                    OSReport("Stats: %d %d", DVDCheckDisk(), DVDGetDriveStatus());
                    OSResetSystem(0, lbl_804D2550, 0);
                } else {
                    PadStopRumble();
                    OSReport("Resetting: Hot Reset\n", lbl_804D2550);
                    OSResetSystem(1, 0, 0);
                }
            }
            status = DVDGetDriveStatus();
        }
        fn_800EBCC4(0x21C, height);
        fn_800ECB18();
        lbl_804D4068 = 0;
    }
}
extern int lbl_804D410C;   // fn_80008304 turned the GX thread flag off
extern int lbl_804D40FC;
extern int lbl_804D4110;

// Shows the message for a disc error status until it clears, handling the reset button (statuses without a
// message only undo the previous call's changes).
extern "C" void fn_80008304(int status) {
    const char* msg;
    int show;

    switch (status) {
    case DVD_STATE_FATAL_ERROR:
        show = 1;
        msg = lbl_8034EE78[0];
        break;
    case DVD_STATE_NO_DISK:
        show = 1;
        msg = lbl_8034EE78[1];
        break;
    case DVD_STATE_COVER_OPEN:
        show = 1;
        msg = lbl_8034EE78[2];
        break;
    case DVD_STATE_WRONG_DISK:
        show = 1;
        msg = lbl_8034EE78[3];
        break;
    case DVD_STATE_RETRY:
        show = 1;
        msg = lbl_8034EE78[4];
        break;
    default:
        if (lbl_804D4108 != 0) {
            lbl_804D4108 = 0;
            if (lbl_804D410C != 0) {
                lbl_804D410C = 0;
                lbl_804D40FC = 1;
            }
        }
        return;
    }
    if (lbl_804D4108 != show && show != 0 && lbl_804D40FC != 0) {
        lbl_804D40FC = 0;
        lbl_804D410C = 1;
        lbl_804D2580 |= 1;
        lbl_804D4110 = 0;
        GXSetCurrentGXThread();
    }
    GXColor color = {200, 200, 200, 255};
    int lines = 0;
    const char* c;
    lbl_804D4108 = show;
    for (c = msg; *c != '\0'; c++) {
        if (*c == '\n') {
            lines++;
        }
    }
    lbl_804D4068 = 1;
    int height = (lines + 1) * 25 + 40;
    PadStopRumble();
    fn_800EBED8(0x21C, height);
    LoadingTime();
    int drive = status;
    int y = 480 - (480 - height) / 2 - 20;
    while (drive == status || drive == DVD_STATE_WAITING || (drive == DVD_STATE_BUSY && !DVDCheckDisk())) {
        fn_80005A64(LoadingTime());
        fn_800ECB18();
        fn_800EC0C4(0x21C, height);
        fn_801EA880(msg, color, 0x46, y, 14, 16, 0);
        fn_801EAEAC();
        if (status != DVD_STATE_FATAL_ERROR && OSGetResetButtonState() != 0) {
            while (OSGetResetButtonState() != 0) {
            }
            PadStopRumble();
            PADRecalibrate(0xF0000000);
            if (lbl_804D405C != 0) {
                lbl_804D405C(lbl_804D4060);
            }
            VISetBlack(TRUE);
            VIFlush();
            VIWaitForRetrace();
            if (status != DVD_STATE_NO_DISK && status != DVD_STATE_COVER_OPEN && status != DVD_STATE_WRONG_DISK &&
                status != DVD_STATE_MOTOR_STOPPED && status != DVD_STATE_RETRY && DVDCheckDisk()) {
                MusicStop();
                PadStopRumble();
                OSReport("Stats: %d %d", DVDCheckDisk(), DVDGetDriveStatus());
                OSResetSystem(0, lbl_804D2550, 0);
            } else {
                PadStopRumble();
                OSReport("Resetting: Hot Reset\n", lbl_804D2550);
                OSResetSystem(1, 0, 0);
            }
        }
        drive = DVDGetDriveStatus();
    }
    fn_800EBCC4(0x21C, height);
    fn_800ECB18();
    lbl_804D4068 = 0;
}
extern GXColor lbl_804D2528;   // fog off colour (black)
extern int lbl_804D252C;
extern float lbl_804D2534;
extern float lbl_804D2538;
extern float lbl_804D253C;
extern float lbl_804D2558;
extern float lbl_804D254C;
extern int lbl_804D2578;
extern int lbl_804D406C;
void TevSetLevel(int level);
int GetDebugTextState();
void ResetDebugTextState();
extern "C" {
int fn_801D89A4(int mode);
void fn_8003DCBC(int value);
}

// Assert screen texts of code that is not in the DOL (unreferenced); they hold their slots in this file's string
// pool between the reset messages and the texts of GfxFrameSwap.
static const char* sAssertText[] = {
    "Hang at token %d\n",
    "Cube.cpp",
    "Idle timed out\n",
    "ASSERT %s(%d): %s, %s\n",
    "ASSERT Failed inside of scene render:  %s (%d) %s %s\n",
    "ASSERT Failed: %s (%d)\n\n",
    "%s\n\n",
    "Press Start to Ignore, A to Continue,\n",
    "B to Debug, ",
    "Z to Ignore All",
    "",
};

extern "C" void fn_80008BC8(void) { OSPanic("Cube.cpp", 0xCA8, ""); }
extern "C" void fn_80008C00(void) { OSPanic("Cube.cpp", 0xC7E, ""); }
void FatalError(const char* msg) { OSPanic("Cube.cpp", 0xC5F, ""); }

// Loads the current fog settings into GX. Retail has this same block in fn_800094D8 and fn_800098B8.
static inline void FogLoad() {
    if (lbl_804D252C != 0) {
        GXColor color = *(GXColor*)lbl_804D4040;
        GXSetFog(GX_FOG_LIN, lbl_804D2538, lbl_804D253C, 8.0f, 48000.0f + lbl_804D2534, color);
        lbl_804D406C = 0;
        if (lbl_804D254C < 0.25f) {
            TevSetLevel(3);
        } else if (lbl_804D254C < 0.75f) {
            TevSetLevel(0);
        } else if (lbl_804D254C < 1.25f) {
            TevSetLevel(1);
        } else {
            TevSetLevel(2);
        }
    } else {
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, lbl_804D2528);
        lbl_804D406C = 0;
        TevSetLevel(1);
    }
}

extern GXColor lbl_804D255C;   // fog colour saved by fn_800087E8

// Sets the fog colour for the current draw mode (mode 0: reload the stored fog settings).
extern "C" void fn_800087E8(int mode, u8 r, u8 g, u8 b) {
    GXColor color = {0, 0, 0, 255};

    color.r = r;
    color.g = g;
    color.b = b;
    if (lbl_804D252C != 0) {
        lbl_804D406C = mode;
        lbl_804D255C.r = color.r;
        lbl_804D255C.g = color.g;
        lbl_804D255C.b = color.b;
        lbl_804D255C.a = color.a;
        if (mode != 0) {
            GXSetFog(GX_FOG_LIN, lbl_804D2538, lbl_804D253C, 8.0f, 48000.0f + lbl_804D2534, color);
        } else {
            FogLoad();
        }
    }
}

// FogSetParams: stores the settings and loads them if any of them changed.
extern "C" void fn_8000895C(FogParams* in) {
    if (lbl_804D252C != in->b || *(int*)lbl_804D4040 != *(int*)in->color || lbl_804D2538 != in->c ||
        lbl_804D253C != in->d || lbl_804D254C != in->a) {
        lbl_804D252C = lbl_804D2578 != 0 ? in->b : 0;
        lbl_804D4040[0] = in->color[0];
        lbl_804D4040[1] = in->color[1];
        lbl_804D4040[2] = in->color[2];
        lbl_804D4040[3] = in->color[3];
        lbl_804D2538 = in->c;
        lbl_804D253C = in->d;
        lbl_804D254C = in->a;
        FogLoad();
    }
}

void Draw3DBeginLine(int texture, void* xf, float width);
void DrawLine(float* a, float* b, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
              unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1);
void DrawDisableTexOffsets();

// Draws the queued debug lines.
extern "C" void fn_80008F64(void) {
    if (lbl_804D4034 != 0) {
        Draw3DBeginLine(-4, 0, 2.0f);
        for (int i = 0; i < lbl_804D4034; i++) {
            DebugLine* l = &lbl_803D0114[i];
            float from[3];
            float to[3];
            from[0] = l->from[0];
            from[1] = l->from[1];
            from[2] = l->from[2];
            to[0] = l->to[0];
            to[1] = l->to[1];
            to[2] = l->to[2];
            DrawLine(from, to, l->r, l->g, l->b, 0xFF, l->r, l->g, l->b, 0xFF);
        }
        DrawDisableTexOffsets();
    }
}

// Puts the current view matrix (lbl_803CFFE4) in front of count matrices and builds their normal matrices.
extern "C" void fn_800091D4(Mtx* src, Mtx* dst, f32 (*nrm)[3][3], int count) {
    Mtx inv;

    if (count == 0) {
        return;
    }
    if (count > 1) {
        PSMTXConcatArray((float(*)[4])lbl_803CFFE4, src, dst, count);
    } else {
        PSMTXConcat((float(*)[4])lbl_803CFFE4, src[0], dst[0]);
    }
    for (int i = 0; i < count; i++) {
        PSMTXInvXpose(dst[i], inv);
        nrm[i][0][0] = inv[0][0];
        nrm[i][0][1] = inv[0][1];
        nrm[i][0][2] = inv[0][2];
        nrm[i][1][0] = inv[1][0];
        nrm[i][1][1] = inv[1][1];
        nrm[i][1][2] = inv[1][2];
        nrm[i][2][0] = inv[2][0];
        nrm[i][2][1] = inv[2][1];
        nrm[i][2][2] = inv[2][2];
    }
}
extern "C" int fn_800094D8(int id, int value);

// The float form of GfxSetting (below): gets (value -2) or sets the fog distances and the field of view; other
// settings are passed on as integers.
// The larger of two values: retail compares with the bound already loaded in the result register.
static inline float FovAtLeast(float lo, float fov) {
    if (lo > fov) {
        return lo;
    }
    return fov;
}

extern "C" float fn_80009398(float value, int id) {
    switch (id) {
    case 3:
        if (value == -2.0f) {
            return lbl_804D2534;
        }
        lbl_804D2534 = value;
        break;
    case 8:
        if (value == -2.0f) {
            return lbl_804D2538;
        }
        lbl_804D2538 = value;
        break;
    case 9:
        if (value == -2.0f) {
            return lbl_804D253C;
        }
        lbl_804D253C = value;
        break;
    case 2:
        if (value == -2.0f) {
            return lbl_804D2540;
        }
        {
            float fov = FovAtLeast(1.0f, value) * lbl_804D2558;
            fov = fov * gAspectScale < 159.0f ? fov : 159.0f / gAspectScale;
            lbl_804D2540 = fov;
            lbl_804D2544 = 3.1415927f * fov / 180.0f;
        }
        break;
    default:
        return (float)fn_800094D8(id, (int)value);
    }
    return 0.0f;
}

// Keeps the field of view, scaled by the aspect, under 159 degrees (retail: `bge` over a branch).
static inline float LimitFov(float fov) {
    if (fov * gAspectScale < 159.0f) {
        return fov;
    }
    return 159.0f / gAspectScale;
}

// GfxSetting: gets (value -2) or sets one of the renderer's settings.
extern "C" int fn_800094D8(int id, int value) {
    switch (id) {
    case 6:
        return fn_801D89A4(value);
    case 3:
        if (value == -2) {
            return (int)lbl_804D2534;
        }
        lbl_804D2534 = (float)value;
        break;
    case 5:
        if (value == -2) {
            return lbl_804D252C;
        }
        {
            u8 on = value != 0 && lbl_804D2578 != 0;
            lbl_804D252C = on != 0;
            FogLoad();
        }
        break;
    case 8:
        if (value == -2) {
            return (int)lbl_804D2538;
        }
        lbl_804D2538 = (float)value;
        break;
    case 9:
        if (value == -2) {
            return (int)lbl_804D253C;
        }
        lbl_804D253C = (float)value;
        break;
    case 2:
        if (value == -2) {
            return (int)lbl_804D2540;
        }
        {
            float fov = 1.0f > (float)value ? 1.0f : (float)value;
            fov *= lbl_804D2558;
            fov = LimitFov(fov);
            lbl_804D2540 = fov;
            lbl_804D2544 = 3.1415927f * fov / 180.0f;
        }
        break;
    case 11:
        if (value == -2) {
            return GetDebugTextState();
        }
        ResetDebugTextState();
        break;
    case 12:
        if (value != -2) {
            fn_8003DCBC(value);
        }
        break;
    }
    return 0;
}
// Camera placement handed to fn_800098B8.
struct CameraView {
    Vec right;    // 0x00
    Vec forward;  // 0x0C
    Vec up;       // 0x18
    Vec pos;      // 0x24
};

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the whole
// unit matches (retail uses ps_rsqrte/ps_res here); copied from u_80068004.
static inline void VecNormalizeC(Vec* dst, const Vec* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        float x = src->x;
        float y = src->y;
        float z = src->z;
        float r = __frsqrte(x * x + y * y + z * z);
        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
    }
}

void FxSetScrollPoints(float* from, float* to);
struct Vec3;  // same layout as Vec
void ViewFrustumUpdate(float* out, const Vec3* eye, const Vec3* side, const Vec3* fwd, float angle, float fov,
                       float nearDist, float farDist);
struct ShadowLightInfo;
void ShadowSetLight(ShadowLightInfo* info);
void TurfSetDef(int huntArg, int* def);
void ModelSaveBlockB(int* src);
void DeferSetEye(Vec3* eye);
extern float lbl_804D2544;

// Builds the view and projection matrices for a camera, reloads fog and matrices, and passes the camera on to the
// frustum, shadow, turf, model and defer code.
extern "C" void fn_800098B8(CameraView* view) {
    CameraState* c = &lbl_803CFF80;
    CameraView v = *view;
    Vec right, up, dir, pos, eye;

    dir = v.forward;
    FxSetScrollPoints(&dir.x, &v.pos.x);
    right = v.right;
    up = v.up;
    dir.x = -v.forward.x;
    dir.y = -v.forward.y;
    dir.z = -v.forward.z;
    pos = v.pos;
    c->pos[0][0] = right.x;
    c->pos[0][1] = right.y;
    c->pos[0][2] = right.z;
    c->pos[0][3] = -PSVECDotProduct(&right, &pos);
    c->pos[1][0] = up.x;
    c->pos[1][1] = up.y;
    c->pos[1][2] = up.z;
    c->pos[1][3] = -PSVECDotProduct(&up, &pos);
    c->pos[2][0] = dir.x;
    c->pos[2][1] = dir.y;
    c->pos[2][2] = dir.z;
    c->pos[2][3] = -PSVECDotProduct(&dir, &pos);
    c->pos[3][0] = 0.0f;
    c->pos[3][1] = 0.0f;
    c->pos[3][2] = 0.0f;
    c->pos[3][3] = 1.0f;
    C_MTXPerspective(c->proj, lbl_804D2540, gAspectScale, 8.0f, 48000.0f + lbl_804D2534);
    if (lbl_804D2534 > 500000.0f) {
        PSMTXScaleApply(c->proj, c->proj, 1.0f, 1.0f, 3.0f);
    }
    GXSetProjection(c->proj, GX_PERSPECTIVE);
    FogLoad();
    GXLoadPosMtxImm(c->pos, 0);
    GXSetCurrentMtx(0);
    lbl_804D4038 = 0;
    PSMTXInvXpose(c->pos, c->nrm);
    GXLoadNrmMtxImm(c->nrm, 0);
    eye = view->pos;
    up = v.up;
    dir = v.forward;
    VecNormalizeC(&up, &up);
    VecNormalizeC(&dir, &dir);
    ViewFrustumUpdate(c->frustum, (const Vec3*)&eye, (const Vec3*)&up, (const Vec3*)&dir, lbl_804D2540 + 20.0f, gAspectScale, 8.0f,
                      48000.0f + lbl_804D2534 - 1.0f);
    ShadowSetLight((ShadowLightInfo*)c->frustum);
    TurfSetDef((int)c->frustum, (int*)&v.right);
    ModelSaveBlockB((int*)&v.right);
    DeferSetEye((Vec3*)&eye);
}
void ScreenPrintf(const char* fmt, ...);
void GunNoOp8017BD74();
void TextDebugFlush();
void AsyncDrawKick();
extern "C" int fn_8000D084(int y);
extern GXFifoObj* lbl_804D401C;
extern int lbl_804D408C;    // show the FIFO statistics
extern int lbl_804D4100;    // peak FIFO use in bytes
extern char lbl_804D4104;   // set once lbl_804D4100 has been initialised

// Start of a frame: resets the frame state, draws the overlays and optionally prints the FIFO statistics.
void GfxFrameBegin(void) {
    lbl_804D2548 = -2;
    DeferFlush0to2();
    fn_80013F50();
    fn_80040600();
    MeshNop0();
    fn_8000BC5C(0);
    fn_8000D084(0x1D1);
    GunNoOp8017BD74();
    if (lbl_804D2580 & 4) {
        fn_80006D2C(-3, lbl_804D2580 & 8);
    }
    TextDebugFlush();
    fn_801EAEAC();
    fn_8000BC5C(-1);
    GXSetDrawSync(0x123);
    lbl_804D4070 = 0;
    if (lbl_804D408C != 0) {
        void* read;
        void* write;
        if (lbl_804D4104 == 0) {
            lbl_804D4100 = 0;
            lbl_804D4104 = 1;
        }
        GXGetFifoPtrs(lbl_804D401C, &read, &write);
        int used = (int)write - (int)read;
        if ((int)read > (int)write) {
            used = 0xA8000 - (int)read + (int)write;
        }
        if (used > lbl_804D4100) {
            lbl_804D4100 = used;
        }
        ScreenPrintf("FIFO used %d (%.1f%%)\n", used, 100.0f * (float)used / 688128.0f);
        ScreenPrintf("     peak %d\n", lbl_804D4100);
    }
    AsyncDrawKick();
}

void PadUpdateAll(float dt);
int PadPressed(int pad, int a, int button);
int PadFindPressedPlayer(int a, int button);
void ScreenPrintf(const char* fmt, ...);
u32 StreamHeapFreeSize();
int AsyncDrawWait(void);
extern "C" void fn_8000C030(void);
extern "C" void fn_8000B970(void);
extern int lbl_804D40DC;    // ticks spent waiting for the asynchronous draw
extern int lbl_804D4090;    // show the virtual memory statistics
extern int lbl_804D2570;    // dither setting in use
extern int lbl_804D2574;    // dither setting wanted
extern int lbl_804D257C;    // nonzero: display lists do not save the GX context

// A counter as a percentage of a total.
#define PERCENT(count, total) (100.0f * ((float)(count) / (float)(total)))

// End of a frame: shows it (waiting for a button while frames are being stepped), runs the disc and reset checks,
// prints and clears the virtual memory statistics and applies the dither and display list settings.
void GfxFrameSwap(void) {
    lbl_804D4070 = 1;
    lbl_804D40DC += AsyncDrawWait();
    fn_8000C030();
    if (lbl_804D2580 & 2) {
        int player = PadFindPressedPlayer(0, 2);
        int held = 1;
        while (player > -1) {
            fn_80005A64(10.0f);
            PadUpdateAll(10.0f);
            if (held == 1) {
                if (PadPressed(player, 0, 2) == 0) {
                    held = 0;
                }
            } else if (PadPressed(player, 0, 2) == 1) {
                LoadingTime();
                break;
            }
        }
    }
    SystemDiscCheck();
    SystemResetPoll();
    if (lbl_804D4090 != 0) {
        ScreenPrintf("Page Faults %d (%d writes)\n", lbl_804D4074, lbl_804D407C);
        if (lbl_804D4074 == 0) {
            lbl_804D4074 = 1;
        }
        if (lbl_804D407C == 0) {
            lbl_804D407C = 1;
        }
        ScreenPrintf("  Update   %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[0], lbl_804D4074),
                     PERCENT(lbl_803D7328[0], lbl_804D407C));
        ScreenPrintf("    AI     %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[12], lbl_804D4074),
                     PERCENT(lbl_803D7328[12], lbl_804D407C));
        ScreenPrintf("    Foo    %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[10], lbl_804D4074),
                     PERCENT(lbl_803D7328[10], lbl_804D407C));
        ScreenPrintf("    Player %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[11], lbl_804D4074),
                     PERCENT(lbl_803D7328[11], lbl_804D407C));
        ScreenPrintf("    Emit   %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[113], lbl_804D4074),
                     PERCENT(lbl_803D7328[113], lbl_804D407C));
        ScreenPrintf("    FX     %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[5], lbl_804D4074),
                     PERCENT(lbl_803D7328[5], lbl_804D407C));
        ScreenPrintf("    Link   %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[14], lbl_804D4074),
                     PERCENT(lbl_803D7328[14], lbl_804D407C));
        ScreenPrintf("    Phys   %2.0f%% (%2.0f%%)\n", PERCENT(lbl_803D712C[13], lbl_804D4074),
                     PERCENT(lbl_803D7328[13], lbl_804D407C));
        ScreenPrintf("VM Latency  %d\n", lbl_804D4078);
        ScreenPrintf("VM Idle Writes %d\n", lbl_804D40EC);
        lbl_804D40EC = 0;
        for (int i = 0; i < 127; i++) {
            lbl_803D712C[i] = 0;
            lbl_803D7328[i] = 0;
        }
        ScreenPrintf("VM Working Mem %d\n", StreamHeapFreeSize());
    }
    lbl_804D4074 = 0;
    lbl_804D407C = 0;
    lbl_804D4078 = 0;
    GXSetDrawSync(0xABC);
    if (lbl_804D2574 != lbl_804D2570) {
        GXSetDither(lbl_804D2574 != 0);
        lbl_804D2570 = lbl_804D2574;
    }
    if (lbl_804D257C != 0) {
        GXSetMisc(GX_MT_DL_SAVE_CONTEXT, 0);
    } else {
        GXSetMisc(GX_MT_DL_SAVE_CONTEXT, 1);
    }
    fn_8000B970();
}
// SystemPoll: the reset-button check other modules call while busy.
void SystemPoll(void) { SystemResetPoll(); }
// SystemReset: recalibrates the pads and resets the console. The same code as the inner block of SystemResetPoll,
// which is inlined earlier in the file, so it cannot call this function.
extern "C" void fn_8000AC60(void) {
    PADRecalibrate(0xF0000000);
    MusicStop();
    if (lbl_804D405C != 0) {
        lbl_804D405C(lbl_804D4060);
    }
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    if (DVDCheckDisk()) {
        OSReport("Resetting: code=%d\n", lbl_804D2550);
        PadStopRumble();
        OSResetSystem(0, lbl_804D2550, 0);
    } else {
        PadStopRumble();
        OSReport("Resetting: Hot Reset\n", lbl_804D2550);
        OSResetSystem(1, 0, 0);
    }
}

// Waits for the asynchronous draw (adding the wait to the frame counter) and sets the copy clear colour.
void GfxFrameEnd(void)
{
    GXColor c = {lbl_804D403C, lbl_804D403D, lbl_804D403E, 0};
    lbl_804D40DC += AsyncDrawWait();
    GXSetCopyClear(c, 0xFFFFFF);
}
void ReflectAddTime(float dt);
void ModelFrameBegin(float dt);
void GfxAdvanceTimer(float dt);
void TevNoop(float dt);
void ScratchNop(void);
extern int gWideScreen;
extern float lbl_804D2554;

// Start of a frame: sets the aspect scale and advances the graphics timers, unless paused is 1.
extern "C" void fn_8000AE6C(int paused, float dt) {
    if (paused != 1) {
        if (gWideScreen != 0) {
            gAspectScale = 1.7f * lbl_804D2554;
        } else {
            gAspectScale = 1.28f * lbl_804D2554;
        }
        ReflectAddTime(dt);
        ModelFrameBegin(dt);
        GfxAdvanceTimer(dt);
        TevNoop(dt);
        ScratchNop();
    }
}
void StreamSetFile(const char* file);
void ModelStatsReset();
extern "C" void fn_80228ACC(void);
extern int lbl_804D4098;
extern int lbl_804D409C;
extern int lbl_804D40A0;
extern int lbl_804D40A4;
extern int lbl_804D40A8;
extern int lbl_804D40AC;
extern int lbl_804D40B0;
extern int lbl_804D40B4;
extern int lbl_804D40B8;
extern int lbl_804D40BC;
extern int lbl_804D40C0;
extern int lbl_804D40C4;

// Clears twelve counters and opens the file's stream: the same name with the extension replaced by GSF.
extern "C" int fn_8000AEF4(const char* fileName) {
    char path[256];

    lbl_804D4098 = 0;
    lbl_804D40AC = 0;
    lbl_804D409C = 0;
    lbl_804D40A0 = 0;
    lbl_804D40A4 = 0;
    lbl_804D40A8 = 0;
    lbl_804D40B0 = 0;
    lbl_804D40B4 = 0;
    lbl_804D40B8 = 0;
    lbl_804D40BC = 0;
    lbl_804D40C0 = 0;
    lbl_804D40C4 = 0;

    strcpy(path, fileName);
    int len = strlen(fileName);
    if (len >= 4) {
        path[len - 3] = 'G';
        path[len - 2] = 'S';
        path[len - 1] = 'F';
        path[len] = '\0';
    }
    StreamSetFile(path);
    ModelStatsReset();
    fn_80228ACC();
    return 1;
}
extern GXRenderModeObj* lbl_804D4020;   // video mode in use
extern int lbl_804D2568, lbl_804D256C;   // frame buffer width, EFB height
extern float lbl_804D2564;
extern int sProgressive;
extern void* lbl_804D3FF0;   // external frame buffers
extern void* lbl_804D3FF4;
extern void* lbl_804D3FF8;   // the one being copied to
extern void* lbl_804D4018;   // GX FIFO
extern GXFifoObj* lbl_804D401C;
extern u8* lbl_804D2584;     // system thread stack
// The idle thread's stack; the use of the other 0x800 bytes of the symbol is not known.
struct IdleStackArea {
    u8 stack[0x1000];
    u8 rest[0x800];
};
extern IdleStackArea lbl_803D88C0;
extern void* gPresetVMemBlock;
extern GXDrawSyncCallback sTickHook;
extern int lbl_804D40E0;    // show the CPU/GPU load meter (fn_8000D084)
static u32 sCpuTicks[16];   // last frames' CPU and GPU times; retail 0x803D7524 and 0x803D7564 (inside lbl_803D7328's symbol size)
static u32 sGpuTicks[16];
static OSThread sSystemThread;   // retail 0x803D75A8 (inside lbl_803D7328's symbol size)

void TextFontInit();
int StoreAramInit();
void DeferInit();
void DrawTrailBuildDirections();
void ShadowUpdate();
void TickTimer(int code);
void AramSetTransferCallback(void (*callback)(u32 addr, void* page, int pageIndex, u32 elapsed, int copied));
void AramInit(u32 size, u32 pageCount, u32 pageState);
void AramMapVirtualRange(u32 addr, u32 size);
void MemSetCallback(void* cb);
void MemInit();
extern "C" {
void fn_8010F110(void);
void fn_801D8D40(void);
void fn_801E3524(float s);
void fn_80234EE0(void);
void fn_800F7350(void);
void fn_8016E764(void);
void fn_80286E14(void);
void fn_8000C384(int a);
}

// Picks the video mode (mode, or one for the TV format) and derives the vertical filter weights. Retail has this
// same block in fn_8000B034 and fn_8000B604.
static inline void RenderModeSetup(GXRenderModeObj* mode) {
    DebugPrintf("Boot progressive SRAM status:  %d\n", OSGetProgressiveMode());
    if (mode != 0) {
        lbl_804D4020 = mode;
    } else {
        switch (VIGetTvFormat()) {
        case VI_NTSC:
            lbl_804D4020 = sProgressive != 0 ? &GXNtsc480Prog : &GXNtsc480IntDf;
            DebugPrintf("CubeReInit: Progressive=%d\n", sProgressive);
            GXAdjustForOverscan(lbl_804D4020, &lbl_803CFF80.mode, 0, 16);
            lbl_804D4020 = &lbl_803CFF80.mode;
            break;
        case VI_PAL:
            DebugPrintf("CubeReInit: PAL mode\n");
            lbl_804D4020 = &GXPal528IntDf;
            break;
        case VI_MPAL:
            DebugPrintf("CubeReInit: MPAL mode\n");
            lbl_804D4020 = &GXMpal480IntDf;
            break;
        default:
            OSPanic("Cube.cpp", 0x38D, "InitRenderMode:  invalid TV format\n");
            break;
        }
    }
    lbl_804D4020->viWidth = 660;
    lbl_804D4020->viXOrigin = 30;
    lbl_804D2568 = lbl_804D4020->fbWidth;
    lbl_804D256C = lbl_804D4020->efbHeight;
    if (sProgressive != 0) {
        lbl_804D2560 = 1.0f;
        lbl_804D2564 = 0.75f;
    } else {
        float middle = 0.0f;
        float total = 0.0f;
        for (int i = 0; i < 7; i++) {
            total += lbl_804D4020->vfilter[i];
        }
        for (int j = 2; j < 5; j++) {
            middle += lbl_804D4020->vfilter[j];
        }
        lbl_804D2560 = total / 64.0f;
        lbl_804D2564 = middle / total;
    }
}

// System start-up: heaps, video mode, frame buffers, GX, and the system thread.
extern "C" void fn_8000B034(GXRenderModeObj* mode) {
    CameraState* c = &lbl_803CFF80;

    OSInit();
    OSInitMutex(&gDVDMutex);
    DVDInit();
    VIInit();
    CARDInit();
    fn_80005CEC();
    ARInit(c->arBlocks, 10);
    ARQInit();
    ARAlloc(0x880000);
    TextFontInit();
    StoreAramInit();
    RenderModeSetup(mode);
    void* aram = (void*)ARAlloc(0x6C0000);
    AramInit(0xE0A000, (u32)aram, 0x6C0000);
    AramMapVirtualRange(0x7E000000, 0x6C0000);
    gPresetVMemBlock = (void*)0x7E000000;
    DebugPrintf("Virtual memory of %d bytes initialized at ARAM address 0x%08x\n", 0x6C0000, aram);
    AramSetTransferCallback((void (*)(u32, void*, int, u32, int))fn_8000C354);
    OSSetIdleFunction((OSIdleFunction)fn_8000C334, 0, lbl_803D88C0.stack + sizeof(lbl_803D88C0.stack), sizeof(lbl_803D88C0.stack));

    u8* lo = (u8*)OSGetArenaLo();
    u8* hi = (u8*)OSGetArenaHi();
    lbl_804D3FF0 = (void*)OSRoundUp32B(lo);
    u32 size = ((lbl_804D4020->fbWidth + 15) & 0xFFF0) * lbl_804D4020->xfbHeight * 2;
    lbl_804D3FF4 = (void*)OSRoundUp32B((u8*)lbl_804D3FF0 + size);
    memset(lbl_804D3FF0, 0, size);
    memset(lbl_804D3FF4, 0, size);
    lbl_804D3FF8 = lbl_804D3FF4;
    OSSetArenaLo((void*)OSRoundUp32B((u8*)lbl_804D3FF4 + size));
    lo = (u8*)OSGetArenaLo();
    hi = (u8*)OSGetArenaHi();
    lo = (u8*)OSInitAlloc(lo, hi, 1);
    OSSetArenaLo(lo);
    MemSetCallback((void*)(hi - lo));
    lbl_804D4024 = OSCreateHeap((void*)OSRoundUp32B(lo), (void*)OSRoundDown32B(hi));
    OSSetCurrentHeap(lbl_804D4024);
    OSSetArenaLo((void*)OSRoundDown32B(hi));
    fn_80286E14();
    MemInit();
    lbl_804D4018 = MemAlloc(0xA8000, "Cube.cpp", 0x71B);
    lbl_804D401C = GXInit(lbl_804D4018, 0xA8000);
    VIConfigure(lbl_804D4020);
    fn_8000C384(0);
    GfxFrameEnd();
    GXCopyDisp(lbl_804D3FF8, GX_TRUE);
    GXCopyDisp(lbl_804D3FF8, GX_TRUE);
    VISetNextFrameBuffer(lbl_804D3FF0);
    lbl_804D3FF8 = lbl_804D3FF4;
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VISetBlack(FALSE);
    fn_800F7350();
    fn_8016E764();
    DeferInit();
    DrawTrailBuildDirections();
    fn_8010F110();
    fn_801D8D40();
    ShadowUpdate();
    fn_801E3524(0.015625f);
    fn_80234EE0();
    sTickHook = GXSetDrawSyncCallback((GXDrawSyncCallback)TickTimer);
    lbl_804D40E0 = 0;
    strcpy(lbl_8034EE8C, "");
    if (OSCreateThread(&sSystemThread, (void* (*)(void*))fn_800067F8, 0, lbl_804D2584 + 0x1000, 0x1000, 14,
                       OS_THREAD_ATTR_DETACH)) {
        OSYieldThread();
        OSResumeThread(&sSystemThread);
        VISetPreRetraceCallback((VIRetraceCallback)fn_8000B5CC);
    }
}
// Rebuilds GX and the video setup with a new video mode, keeping the FIFO.
extern "C" void fn_8000B604(GXRenderModeObj* mode) {
    GXFifoObj tmp;
    void* tmpFifo = MemAlloc(0x10000, "Cube.cpp", 0x6DF);
    GXFifoObj* fifo = GXGetCPUFifo();
    void* base = GXGetFifoBase(fifo);
    u32 size = GXGetFifoSize(fifo);

    GXAbortFrame();
    GXInitFifoBase(&tmp, tmpFifo, 0x10000);
    GXSetCPUFifo(&tmp);
    GXSetGPFifo(&tmp);
    RenderModeSetup(mode);
    lbl_804D401C = GXInit(base, size);
    fn_8000C384(0);
    VIConfigure(lbl_804D4020);
    VISetNextFrameBuffer(lbl_804D3FF0);
    lbl_804D3FF8 = lbl_804D3FF4;
    VISetBlack(TRUE);
    VIFlush();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VIWaitForRetrace();
    VISetBlack(FALSE);
    MemFree(tmpFifo, "Cube.cpp", 0x6F2);
}
extern int lbl_804D4028;    // collect GP performance metrics
extern "C" void fn_801D8994(int mode);

// Prepares GX for the next frame after a copy: metrics, view rectangle, caches and fog.
extern float lbl_804D2554;
extern int gWideScreen;
void AnimSetRect(float x0, float y0, float x1, float y1);
extern "C" void fn_8000BC5C(int index);

extern "C" void fn_8000B970(void) {
    if (lbl_804D4028 != 0) {
        GXSetDrawSync(0xFEEB);
        GXClearGPMetric();
    }
    fn_8000BC5C(-1);
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    FogLoad();
    fn_801D8994(0);
}

// Sets the viewport, scissor, aspect and screen rectangle from a view in fractions of the frame buffer.
extern "C" void fn_8000BA8C(float x, float y, float w, float h, float aspect, float fovScale) {
    AnimSetRect(x, y, x + w, y + h);
    x *= lbl_804D2568;
    w *= lbl_804D2568;
    y *= lbl_804D256C;
    h *= lbl_804D256C;
    GXSetViewport(x, y, w, h, 0.0f, 1.0f);
    int left = (int)x;
    int top = (int)y;
    GXSetScissor(left, top, (u32)(int)w, (u32)(int)h);
    lbl_804D2554 = aspect;
    gAspectScale = gWideScreen != 0 ? 1.7f * lbl_804D2554 : 1.28f * lbl_804D2554;
    lbl_804D2558 = fovScale;
    lbl_804D400C.x0 = left;
    lbl_804D400C.x1 = (short)(x + w);
    lbl_804D400C.y0 = top;
    lbl_804D400C.y1 = (short)(y + h);
}

// One of the view rectangles fn_8000BC5C can select (in fractions of the frame buffer).
struct ViewRect {
    float x, y, w, h;
    float aspect;     // 0x10
    float fovScale;   // 0x14
    int clear;        // 0x18: draw a full screen quad first
};
extern ViewRect lbl_8034EEAC[];
extern int lbl_804D4064;
extern float lbl_804D2554;
extern float lbl_804D2558;
extern int gWideScreen;
void AnimSetRect(float x0, float y0, float x1, float y1);
extern "C" {
void* fn_800C6448(void);
void fn_8004320C(void* obj, Mtx out);
void fn_8010CF00(void);
void fn_801D8FC8(void);
void fn_8000FF7C(void);
void fn_8010F7EC(void);
}

// Selects a view rectangle (-1: the current one): viewport, scissor, aspect, and optionally a clearing quad.
extern "C" void fn_8000BC5C(int index) {
    CameraState* c = &lbl_803CFF80;
    ViewRect* v = index == -1 ? &lbl_8034EEAC[lbl_804D4064] : &lbl_8034EEAC[index];
    float x = v->x * lbl_804D2568;
    float w = v->w * lbl_804D2568;
    float y = v->y * lbl_804D256C;
    float h = v->h * lbl_804D256C;

    GXSetViewport(x, y, w, h, 0.0f, 1.0f);
    int left = (int)x;
    int top = (int)y;
    GXSetScissor(left, top, (u32)(int)w, (u32)(int)h);
    lbl_804D2554 = v->aspect;
    gAspectScale = gWideScreen != 0 ? 1.7f * lbl_804D2554 : 1.28f * lbl_804D2554;
    lbl_804D2558 = v->fovScale;
    lbl_804D400C.x0 = left;
    lbl_804D400C.x1 = (short)(x + w);
    lbl_804D400C.y0 = top;
    lbl_804D400C.y1 = (short)(y + h);
    AnimSetRect(v->x, v->y, v->x + v->w, v->y + v->h);
    if (v->clear != 0) {
        Mtx model;
        Mtx44 nrm;    // retail's frame gives these two 0x40 bytes each
        Mtx44 view;
        GXColor color = {255, 255, 255, 255};

        fn_8004320C(fn_800C6448(), model);
        PSMTXConcat(c->pos, model, (float(*)[4])view);
        GXLoadPosMtxImm((float(*)[4])view, 0);
        PSMTXInvXpose((float(*)[4])view, (float(*)[4])nrm);
        GXLoadNrmMtxImm((float(*)[4])nrm, 0);
        GXSetCurrentMtx(0);
        lbl_804D4038 = 1;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, color);
        fn_8010CF00();
        fn_801D8A68(1);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GfxSetCullMode(GX_CULL_NONE);
        GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
        GXBegin(GX_QUADS, GX_VTXFMT5, 4);
        GXPosition3f32(-30000.0f, 29950.0f, -30000.0f);
        GXPosition3f32(-30000.0f, 29950.0f, 30000.0f);
        GXPosition3f32(30000.0f, 29950.0f, 30000.0f);
        GXPosition3f32(30000.0f, 29950.0f, -30000.0f);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        fn_8000FF7C();
        fn_801D8FC8();
        fn_8010F7EC();
        LoadCameraMatrices(c);
    }
}
extern int lbl_804D4044;    // display copy gamma
extern int lbl_804D4028;
extern int lbl_804D40F4;    // frame swap in progress
extern char lbl_804D40F8;   // set once lbl_804D40F4 has been initialised
extern u32 lbl_804D402C;    // retrace count of the last swap
extern u32 lbl_804D4030;    // retraces to wait before aborting a frame
extern int lbl_804D2524;    // VI is still blanked
extern int lbl_804D40D4;    // tick of the last swap
extern u32 lbl_804D40D8;    // CPU time of the frame in ticks
void MemNop(void* buffer, void* (*alloc)(int), void (*release)(void*));
void StreamUpdate();
void StreamHeapFlush();
void ClockFreeTexturePages();
extern "C" {
void fn_8000C93C(void);
void fn_8000CE28(void);
int fn_80007254(u8* vfilter, float gamma, float scale);
void* fn_8000D024(int size);
void fn_8000D054(void* p);
}

// Retail has this same block in fn_8000C384 and fn_8000C93C.
static inline void DispCopyModeSetup() {
    GXSetDispCopySrc(0, 0, lbl_804D4020->fbWidth, lbl_804D4020->efbHeight);
    GXSetDispCopyDst(lbl_804D4020->fbWidth, lbl_804D4020->xfbHeight);
    GXSetDispCopyYScale((float)lbl_804D4020->xfbHeight / (float)lbl_804D4020->efbHeight);
    GXSetCopyFilter(lbl_804D4020->aa, lbl_804D4020->sample_pattern, GX_TRUE, lbl_804D4020->vfilter);
}

// Shows the frame just copied and switches to the other frame buffer. Retail has this same block in fn_8000C030 and
// fn_8000C93C.
static inline void ShowFrame() {
    VISetNextFrameBuffer(lbl_804D3FF8);
    if (lbl_804D2524 != 0) {
        VISetBlack(FALSE);
        lbl_804D2524 = 0;
    }
    VIFlush();
    VIWaitForRetrace();
    lbl_804D3FF8 = lbl_804D3FF8 == lbl_804D3FF0 ? lbl_804D3FF4 : lbl_804D3FF0;
}

// Copies the frame out and shows it, loading textures while GX finishes drawing.
extern "C" void fn_8000C030(void) {
    if (lbl_804D40F8 == 0) {
        lbl_804D40F4 = 1;
        lbl_804D40F8 = 1;
    }
    DispCopySetup();
    if (lbl_804D40F4 == 0) {
        if (lbl_804D4028 != 0) {
            fn_8000C93C();
            return;
        }
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        MemNop(lbl_804D3FF8, fn_8000D024, fn_8000D054);
        GXCopyDisp(lbl_804D3FF8, lbl_804D2580 & 1);
        lbl_804D40D8 = OSGetTick() - lbl_804D40D4 - lbl_804D40DC;
        lbl_804D40F0 = 0;
        lbl_804D40DC = 0;
        GXFlush();
        GXSetDrawDoneCallback(fn_8000C328);
        GXSetDrawDone();
        GXFlush();
        OSTick start = OSGetTick();
        while (lbl_804D40F0 == 0) {
            OSTick now = OSGetTick();
            lbl_804D40EC += fn_80286EAC();
            if ((float)OSTicksToMilliseconds(now - start) > 150.0f) {
                fn_8000C93C();
                return;
            }
        }
        lbl_804D40D4 = OSGetTick();
        StreamUpdate();
        StreamHeapFlush();
        lbl_804D40D8 += OSGetTick() - lbl_804D40D4;
        if (lbl_804D4048 != 0) {
            int count;
            while ((count = (int)VIGetRetraceCount()) < lbl_804D404C + (lbl_804D4048 + 1)) {
                VIWaitForRetrace();
            }
            lbl_804D404C = count;
        } else {
            lbl_804D402C = VIGetRetraceCount();
        }
        ShowFrame();
        lbl_804D40D4 = OSGetTick();
    }
    ClockFreeTexturePages();
    lbl_804D40F4 = 0;
}
// Full-screen viewport and copy setup from the video mode; with partial 0 also the pixel format, gamma, culling and
// the vertex formats 0..7.
extern "C" void fn_8000C384(int partial) {
    GXSetViewport(0.0f, 0.0f, lbl_804D4020->fbWidth, lbl_804D4020->efbHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, lbl_804D4020->fbWidth, lbl_804D4020->efbHeight);
    DispCopyModeSetup();
    if (partial == 0) {
        GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
        GXCopyDisp(lbl_804D3FF8, GX_TRUE);
        GXSetDispCopyGamma(GX_GM_1_0);
        GfxSetCullMode(GX_CULL_FRONT);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX1, GX_TEX_ST, GX_S16, 10);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxDesc(GX_VA_TEX1, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX1, GX_TEX_ST, GX_S16, 10);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_NBT, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_NBT, GX_NRM_NBT, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_S16, 12);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxDesc(GX_VA_NBT, GX_INDEX16);
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_NBT, GX_NRM_NBT3, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX0, GX_TEX_ST, GX_S16, 12);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_S16, 4);
        GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_S16, 0);
        GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX1, GX_TEX_ST, GX_S16, 0);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
        GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    }
}
// Waits for GX to finish the frame; after lbl_804D4030 retraces it aborts the frame and re-initialises GX and VI.
extern "C" void fn_8000C93C(void) {
    int aborted = 0;

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    DispCopyModeSetup();
    GXCopyDisp(lbl_804D3FF8, GX_TRUE);
    GXSetDrawSync(0xB00B);
    lbl_804D402C = 0;
    while (GXReadDrawSync() != 0xB00B && !aborted) {
        if (lbl_804D402C >= lbl_804D4030) {
            OSReport("---------WARNING : ABORTING FRAME----------\n");
            aborted = 1;
            fn_8000CE28();

            GXRenderModeObj* mode = lbl_804D4020;
            void* buffer = MemAlloc(0x10000, "Cube.cpp", 0x6DF);
            GXFifoObj* cpuFifo = GXGetCPUFifo();
            void* base = GXGetFifoBase(cpuFifo);
            u32 size = GXGetFifoSize(cpuFifo);
            GXFifoObj fifo;

            GXAbortFrame();
            GXInitFifoBase(&fifo, buffer, 0x10000);
            GXSetCPUFifo(&fifo);
            GXSetGPFifo(&fifo);
            RenderModeSetup(mode);
            lbl_804D401C = GXInit(base, size);
            fn_8000C384(0);
            VIConfigure(lbl_804D4020);
            VISetNextFrameBuffer(lbl_804D3FF0);
            lbl_804D3FF8 = lbl_804D3FF4;
            VISetBlack(TRUE);
            VIFlush();
            VIWaitForRetrace();
            VIWaitForRetrace();
            VIWaitForRetrace();
            VISetBlack(FALSE);
            MemFree(buffer, "Cube.cpp", 0x6F2);

            GXSetGPMetric((GXPerf0)0x23, (GXPerf1)0x16);
            // raw BP and XF register loads
            GXWGFifo.u8 = 0x61;
            GXWGFifo.u32 = 0x2402C004;
            GXWGFifo.u8 = 0x61;
            GXWGFifo.u32 = 0x23000020;
            GXWGFifo.u8 = 0x10;
            GXWGFifo.u16 = 0;
            GXWGFifo.u16 = 0x1006;
            GXWGFifo.u32 = 0x84400;
        }
    }
    ShowFrame();
}
// Diagnoses a GP hang from the XF/rasterizer metrics and the FIFO status (as the SDK demo library does).
extern "C" void fn_8000CE28(void) {
    u32 xfWaitOut0, xfWaitIn0, clocks0, rasBusy0;
    u32 xfWaitOut1, xfWaitIn1, clocks1, rasBusy1;
    GXBool readIdle, cmdIdle, junk;
    GXBool xfOutStopped, xfInStopped, clocksRunning, rasRunning;

    GXReadXfRasMetric(&xfWaitIn0, &xfWaitOut0, &rasBusy0, &clocks0);
    GXReadXfRasMetric(&xfWaitIn1, &xfWaitOut1, &rasBusy1, &clocks1);
    xfOutStopped = (xfWaitOut1 - xfWaitOut0) == 0;
    xfInStopped = (xfWaitIn1 - xfWaitIn0) == 0;
    clocksRunning = (clocks1 - clocks0) != 0;
    rasRunning = (rasBusy1 - rasBusy0) != 0;
    GXGetGPStatus(&junk, &junk, &readIdle, &cmdIdle, &junk);
    OSReport("GP status %d%d%d%d%d%d --> ", readIdle, cmdIdle, xfOutStopped, xfInStopped, clocksRunning, rasRunning);
    if (!xfInStopped && clocksRunning) {
        OSReport("GP hang due to XF stall bug.\n");
    } else if (!xfOutStopped && xfInStopped && clocksRunning) {
        OSReport("GP hang due to unterminated primitive.\n");
    } else if (!cmdIdle && xfOutStopped && xfInStopped && clocksRunning) {
        OSReport("GP hang due to illegal instruction.\n");
    } else if (readIdle && cmdIdle && xfOutStopped && xfInStopped && clocksRunning && rasRunning) {
        OSReport("GP appears to be not hung (waiting for input).\n");
    } else {
        OSReport("GP is in unknown state.\n");
    }
}
extern int lbl_804D40E4;    // next slot of the frame time history
extern u32 sTickTime;       // GPU time of the frame in ticks (written by TickTimer)
void GfxSetBlendMode(int type, int src, int dst, int op);
void TextSetBox(int left, int right, int top, int bottom);
void TextSetStyle(int red, int green, int blue, int alpha, int size, int align, int x, int y, int textMode,
                  int originMode, int originX, int originY);
void DebugText(const char* fmt, ...);

// Retail builds the constant colour from its four parts in a zero-initialised local and passes a copy, twelve times
// in fn_8000D084, so it is an inline helper.
static inline void SetKColor(u8 r, u8 g, u8 b, u8 a) {
    GXColor color = {r, g, b, a};
    GXSetTevKColor(GX_KCOLOR0, color);
}

// One bar of the meter: a dark track and the load on it (1.0 = one 60 Hz frame, 2.0 the whole track), green, yellow
// or red by load. Retail has this same block twice in
// fn_8000D084; it is a macro because CW does not expand an inline function of this size.
// Uses the locals bottom, top, right and shown.
#define DRAW_LOAD_BAR(y, load) {                                                                              \
    SetKColor(0x23, 0x23, 0x23, 0xFF);                                                                        \
    top = (y) - 4.0f;                                                                                         \
    bottom = (y) - 12.0f;                                                                                     \
    right = 620.0f;                                                                                           \
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);                                                                         \
    GXPosition3f32(470.0f, bottom, 0.0f);                                                                     \
    GXPosition3f32(470.0f, top, 0.0f);                                                                        \
    GXPosition3f32(right, top, 0.0f);                                                                         \
    GXPosition3f32(right, bottom, 0.0f);                                                                      \
    shown = (load);                                                                                           \
    if ((load) < 0.8f) {                                                                                      \
        SetKColor(0, 0x46, 0, 0xFF);                                                                          \
    } else if ((load) < 1.0f) {                                                                               \
        SetKColor(0x46, 0x46, 0, 0xFF);                                                                       \
    } else if ((load) < 2.0f) {                                                                               \
        SetKColor(0x46, 0, 0, 0xFF);                                                                          \
    } else {                                                                                                  \
        SetKColor(0xFF, 0, 0, 0xFF);                                                                          \
        shown = 2.0f;                                                                                         \
    }                                                                                                         \
    right = 75.0f * shown + 470.0f;                                                                           \
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);                                                                         \
    GXPosition3f32(470.0f, bottom, 0.0f);                                                                     \
    GXPosition3f32(470.0f, top, 0.0f);                                                                        \
    GXPosition3f32(right, top, 0.0f);                                                                         \
    GXPosition3f32(right, bottom, 0.0f);                                                                      \
}

// Draws the CPU and GPU load meter (averages of the last 16 frames) with its bottom edge at y, when it is on.
// Returns the y above it.
extern "C" int fn_8000D084(int y) {
    CameraState* c = &lbl_803CFF80;
    float bottom, top, right, shown;

    if (lbl_804D40E0 != 0) {
        sCpuTicks[lbl_804D40E4] = lbl_804D40D8;
        sGpuTicks[lbl_804D40E4] = sTickTime;
        lbl_804D40E4++;
        lbl_804D40D8 = 0;
        sTickTime = 0;
        lbl_804D40E4 &= 15;
        for (int i = 0; i < 16; i++) {
            lbl_804D40D8 += sCpuTicks[i];
            sTickTime += sGpuTicks[i];
        }
        float cpu = lbl_804D40D8 * 0.0625f / 670000.0f;
        float gpu = sTickTime * 0.0625f / 670000.0f;

        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        fn_8010CF00();
        fn_80008CA4();
        GXSetLineWidth(6, GX_TO_ONE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_NONE);
        GfxSetBlendMode(1, 4, 5, 3);
        SetKColor(0, 0, 0, 0x7F);
        GXBegin(GX_QUADS, GX_VTXFMT5, 4);
        GXPosition3f32(380.0f, y, 0.0f);
        GXPosition3f32(380.0f, y - 80, 0.0f);
        GXPosition3f32(625.0f, y - 80, 0.0f);
        GXPosition3f32(625.0f, y, 0.0f);
        DRAW_LOAD_BAR(y - 30, cpu);
        DRAW_LOAD_BAR(y - 45, gpu);

        // the marks for one frame at 60 and at 30 Hz
        SetKColor(0xFF, 0xC0, 0xC0, 0x80);
        GXBegin(GX_LINES, GX_VTXFMT5, 2);
        GXPosition3f32(545.0f, y - 30, 0.0f);
        GXPosition3f32(545.0f, y - 62, 0.0f);
        GXBegin(GX_LINES, GX_VTXFMT5, 2);
        GXPosition3f32(620.0f, y - 30, 0.0f);
        GXPosition3f32(620.0f, y - 62, 0.0f);

        TextSetStyle(0xFF, 0xFF, 0xFF, 0xFF, 10, 0, 0, 0, 0, 0, 0, 0);
        TextSetBox(385, 640, 0, y - 5);
        DebugText("Processor Utilization");
        TextSetStyle(0xFF, 0xFF, 0xFF, 0xFF, 9, 2, -2, 0, 1, 0, 0, 0);
        TextSetBox(0, 465, 0, y - 30);
        DebugText("CPU:%3d", (int)(100.0f * cpu));
        TextSetBox(0, 465, 0, y - 45);
        DebugText("GPU:%3d", (int)(100.0f * gpu));
        TextSetStyle(0xFF, 0xFF, 0xFF, 0xFF, 8, 0, 0, 0, 1, 0, 0, 0);
        TextSetBox(0, 545, 0, y - 60);
        DebugText("60hz");
        TextSetBox(0, 620, 0, y - 60);
        DebugText("30hz");
        fn_8000FF7C();
        GXSetProjection(c->proj, GX_PERSPECTIVE);
        GXLoadPosMtxImm(c->pos, 0);
        GXLoadNrmMtxImm(c->nrm, 0);
        GXSetCurrentMtx(0);
        return y - 85;
    }
    return y;
}

extern "C" void* fn_8000D024(int size) { return MemAlloc(size, "Cube.cpp", 0x24A); }
extern "C" void fn_8000D054(void* p) { MemFree(p, "Cube.cpp", 0x243); }
