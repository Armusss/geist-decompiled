// Channel-2 EXI access for the AMC debug hardware: the EXIBios routines (EXIImm, EXISync, EXISelect, EXIDeselect, ...)
// cut down to one channel. Used by AmcExi2Comm.cpp. No reference source: written from the retail code. The file and
// function names are guesses.
// The retail data shows two source files here: each half has one initialized pointer and each pointer starts its own
// 8-byte aligned .sdata block, and the driver calls the small channel helpers out of line although the flags inline
// them within one file.
#include <dolphin/os.h>
#include <dolphin/exi.h>
#include <dolphin/amc/AmcExi2.h>
#include <string.h>

#define STATE_DMA      1
#define STATE_IMM      2
#define STATE_BUSY     3
#define STATE_SELECTED 4

#define CHAN 2
#define REG(idx) (__EXIRegs[(CHAN * 5) + (idx)])

// The EXIBios channel control block, cut down to the fields this driver uses.
typedef struct Exi2Control {
    EXICallback exiCallback;  // 0x00
    EXICallback tcCallback;   // 0x04
    EXICallback extCallback;  // 0x08
    volatile u32 state;       // 0x0C
    int immLen;               // 0x10
    u8* immBuf;               // 0x14
} Exi2Control;

static Exi2Control Ecb2;
static Exi2Control* Ecb = &Ecb2;

// EXIImm for channel 2.
int fn_8031DE10(void* buf, s32 len, u32 type, EXICallback callback) {
    s32 chan = CHAN;
    BOOL enabled;
    u32 data;
    int i;

    enabled = OSDisableInterrupts();
    if ((Ecb->state & STATE_BUSY) || !(Ecb->state & STATE_SELECTED)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }

    Ecb->tcCallback = callback;
    if (Ecb->tcCallback) {
        fn_8031E1EC(0, 1);
        __OSUnmaskInterrupts(0x200000U >> (chan * 3));
    }

    Ecb->state |= STATE_IMM;
    if (type != 0) {
        data = 0;
        for (i = 0; i < len; i++) {
            data |= ((u8*)buf)[i] << ((3 - i) * 8);
        }
        REG(4) = data;
    }

    Ecb->immBuf = (u8*)buf;
    Ecb->immLen = (type != 1) ? len : 0;
    REG(3) = (type << 2) | 1 | ((len - 1) << 4);
    OSRestoreInterrupts(enabled);
    return 1;
}

// EXIBios's CompleteTransfer (retail folds the channel into the absolute data-register address).
static inline void CompleteTransfer(s32 chan) {
    u8* buf;
    u32 data;
    int i;
    int len;

    if (Ecb->state & STATE_BUSY) {
        if (Ecb->state & STATE_IMM) {
            if ((len = Ecb->immLen) != 0) {
                buf = Ecb->immBuf;
                data = __EXIRegs[(chan * 5) + 4];
                for (i = 0; i < len; i++) {
                    *buf++ = data >> ((3 - i) * 8);
                }
            }
        }
        Ecb->state &= ~STATE_BUSY;
    }
}

// EXISync for channel 2.
void fn_8031E054(void) {
    BOOL enabled;

    while (Ecb->state & STATE_SELECTED) {
        if (!(REG(3) & 1)) {
            enabled = OSDisableInterrupts();
            CompleteTransfer(CHAN);
            OSRestoreInterrupts(enabled);
            return;
        }
    }
}

// Clears the debug (PI) and channel-2 transfer-complete interrupts.
void fn_8031E1EC(int exi, int tc) {
    if (exi) {
        __PIRegs[0] = (__PIRegs[0] & 0x1000) | 0x1000;
    }
    if (tc) {
        REG(0) = (REG(0) & 0x7F5) | 8;
    }
}

// EXISetExiCallback for channel 2.
EXICallback fn_8031E22C(EXICallback exiCallback) {
    EXICallback prev;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    if (exiCallback) {
        __OSUnmaskInterrupts(0x40);
    } else {
        __OSMaskInterrupts(0x40);
    }
    prev = Ecb->exiCallback;
    Ecb->exiCallback = exiCallback;
    OSRestoreInterrupts(enabled);
    return prev;
}

// EXISelect for channel 2, device 0.
int fn_8031E298(u32 freq) {
    BOOL enabled;
    u32 cpr;

    enabled = OSDisableInterrupts();
    if (Ecb->state & STATE_SELECTED) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    Ecb->state |= STATE_SELECTED;
    cpr = REG(0);
    cpr &= 0x405;
    cpr |= 0x80 | (freq << 4);
    REG(0) = cpr;
    OSRestoreInterrupts(enabled);
    return 1;
}

// EXIDeselect for channel 2.
int fn_8031E318(void) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    if (!(Ecb->state & STATE_SELECTED)) {
        OSRestoreInterrupts(enabled);
        return 0;
    }
    Ecb->state &= ~STATE_SELECTED;
    REG(0) &= 0x405;
    OSRestoreInterrupts(enabled);
    return 1;
}

// Debug (PI) interrupt handler.
static void fn_8031E380(__OSInterrupt interrupt, OSContext* context) {
    EXICallback callback;

    __PIRegs[0] = (__PIRegs[0] & 0x1000) | 0x1000;
    callback = Ecb->exiCallback;
    if (callback) {
        callback(CHAN, context);
    }
}

void fn_8031E3D0(void) {
    __OSMaskInterrupts(0x8000);
    __OSSetInterruptHandler(25, fn_8031E380);
    __OSUnmaskInterrupts(0x40);
}

void fn_8031E410(void) {
    memset(&Ecb2, 0, sizeof(Exi2Control));
    REG(0) = 0;
    __SIRegs[15] = 0;
}
