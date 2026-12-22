// AMC DDH EXI2 communication layer (the real AmcExi2Comm used by MetroTRK's EXI2_DDH_GCN connection; the dolsdk
// ships only stubs for it, src/dolphin/amcstubs). No reference source: written from the retail code. The file and
// library names are guesses.
#include <dolphin/os.h>
#include <dolphin/exi.h>
#include <dolphin/amc/AmcExi2Comm.h>
#include <string.h>

// Retail calls every small helper defined above its callers (EXI2_EnableInterrupts -> fn_8031E22C/fn_8031E3D0,
// EXI2_Init -> fn_8031E410), which the SDK flags would auto-inline.
#pragma auto_inline off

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

// The game's C++ DebugPrintf (DebugPrintf__FPCce in Cube): this unit is C++ for that reason.
void DebugPrintf(const char* fmt, ...);

static Exi2Control Ecb2;
static Exi2Control* Ecb = &Ecb2;
static u8 InputPending;
static int Selected;
static EXICallback MonitorCallback;
static u8* InputPendingPtr = &InputPending;

// The helpers still have placeholder names, so they keep C linkage like the placeholders in the game units.
extern "C" {

static void fn_8031E1EC(int exi, int tc);

// EXIImm for channel 2.
static int fn_8031DE10(void* buf, s32 len, u32 type, EXICallback callback) {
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
static void fn_8031E054(void) {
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
static void fn_8031E1EC(int exi, int tc) {
    if (exi) {
        __PIRegs[0] = (__PIRegs[0] & 0x1000) | 0x1000;
    }
    if (tc) {
        REG(0) = (REG(0) & 0x7F5) | 8;
    }
}

// EXISetExiCallback for channel 2.
static EXICallback fn_8031E22C(EXICallback exiCallback) {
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
static int fn_8031E298(u32 freq) {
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
static int fn_8031E318(void) {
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

static void fn_8031E3D0(void) {
    __OSMaskInterrupts(0x8000);
    __OSSetInterruptHandler(25, fn_8031E380);
    __OSUnmaskInterrupts(0x40);
}

static void fn_8031E410(void) {
    memset(&Ecb2, 0, sizeof(Exi2Control));
    REG(0) = 0;
    __SIRegs[15] = 0;
}

static void fn_8031E450(s32 chan, OSContext* context) {
    *InputPendingPtr = 1;
    if (MonitorCallback) {
        MonitorCallback(0, context);
    }
}

// Waits until the port is selected. Inlined helper in retail: EXI2_Init, EXI2_Poll, EXI2_ReadN and EXI2_WriteN (twice)
// repeat the loop, and each expansion leaves its own unused 4-byte stack slot for the local `ok` (EXI2_ReadN also
// copies the loop's result out of r3 into its own register).
static inline int Exi2Select(void) {
    int ok = 0;

    while (!ok) {
        ok = fn_8031E298(5);
    }
    return ok;
}

// Sends a 2-byte command word. Inlined helper in retail: the block repeats in the same four functions, and
// EXI2_WriteN's two commands use two separate stack slots (the parameter copies), below all of the caller's locals.
static inline void Exi2Command(u32 cmd) {
    fn_8031DE10(&cmd, 2, 1, 0);
    fn_8031E054();
}

void EXI2_Init(volatile unsigned char** inputPendingPtrRef, EXICallback monitorCallback) {
    BOOL enabled;
    u32 zero;
    u32 mode;
    int ok;

    *inputPendingPtrRef = InputPendingPtr;
    enabled = OSDisableInterrupts();
    MonitorCallback = monitorCallback;
    OSRestoreInterrupts(enabled);
    fn_8031E410();
    zero = 0;
    mode = 0x01000003;
    ok = Exi2Select();
    Exi2Command(0x80000000);
    fn_8031DE10(&mode, 4, 1, 0);
    fn_8031E054();
    fn_8031DE10(&zero, 4, 1, 0);
    fn_8031E054();
    fn_8031E318();
}

void EXI2_EnableInterrupts(void) {
    fn_8031E22C(fn_8031E450);
    fn_8031E3D0();
}

// Selects the port once and sends the read command (repeated identically in EXI2_Poll and EXI2_ReadN).
static inline int Exi2Open(void) {
    int ok;
    u32 status;

    if (Selected) {
        ok = 1;
    } else {
        ok = Exi2Select();
        if (!ok) {
            DebugPrintf("Can't select EXI2 port!\n");
            ok = 0;
        } else {
            Selected = 1;
            Exi2Command(0);
            fn_8031DE10(&status, 2, 0, 0);
            fn_8031E054();
        }
    }
    return ok;
}

int EXI2_Poll(void) {
    u32 n;

    if (!(__PIRegs[0] & 0x1000) && *InputPendingPtr == 0) {
        n = 0;
    } else {
        Exi2Open();
        fn_8031DE10(&n, 4, 0, 0);
        fn_8031E054();
        if (*InputPendingPtr == 0) {
            __PIRegs[0] &= 0x1000;
            *InputPendingPtr = 1;
        }
    }
    return n;
}

AmcExiError EXI2_ReadN(void* bytes, unsigned long length) {
    u8* buf = (u8*)bytes;
    int k;
    int n;
    u32 words;
    u32 word;
    u32 lastBytes;
    int rest;
    int i;
    u32 data;

    if (!Exi2Open()) {
        return AMC_EXI_UNSELECTED;
    }
    words = (length >> 2) + ((length & 3) ? 1 : 0);
    lastBytes = (length & 3) + (length & 1);
    rest = (int)length % 4;
    for (i = 0, word = 0; i < length; word++, i += 4) {
        fn_8031DE10(&data, (word < words - 1) ? 4 : (lastBytes == 2 ? 2 : 4), 0, 0);
        fn_8031E054();
        if (length - i >= 4) {
            n = 4;
        } else {
            n = rest;
        }
        for (k = 0; k < n; k++) {
            buf[i + k] = data >> ((3 - k) * 8);
        }
    }
    fn_8031E318();
    Selected = 0;
    *InputPendingPtr = 0;
    return AMC_EXI_NO_ERROR;
}

AmcExiError EXI2_WriteN(const void* bytes, unsigned long length) {
    u32 len = length;
    u32 status;
    u32 i;
    int ok;
    u32* buf = (u32*)bytes;
    u32 words;

    ok = Exi2Select();
    if (!ok) {
        return AMC_EXI_UNSELECTED;
    }
    Exi2Command(0x80000000);
    fn_8031DE10(&len, 4, 1, 0);
    fn_8031E054();
    words = (len >> 2) + ((len & 3) ? 1 : 0);
    for (i = 0; i < words; i++) {
        fn_8031DE10(buf++, (i < words - 1) ? 4 : (((len & 3) + (len & 1)) == 2 ? 2 : 4), 1, 0);
        fn_8031E054();
    }
    fn_8031E318();
    ok = Exi2Select();
    if (!ok) {
        return AMC_EXI_UNSELECTED;
    }
    Exi2Command(0x10000);
    fn_8031DE10(&status, 2, 0, 0);
    fn_8031E054();
    do {
        fn_8031DE10(&status, 2, 0, 0);
        fn_8031E054();
    } while (!((status >> 16) & 1));
    fn_8031E318();
    return AMC_EXI_NO_ERROR;
}

void EXI2_Reserve(void) {}

void EXI2_Unreserve(void) {}

}  // extern "C"
