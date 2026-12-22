// AMC DDH EXI2 communication layer (the real AmcExi2Comm used by MetroTRK's EXI2_DDH_GCN connection; the dolsdk
// ships only stubs for it, src/dolphin/amcstubs). No reference source: written from the retail code. The file and
// library names are guesses.
// The retail data shows two source files here: each half has one initialized pointer and each pointer starts its own
// 8-byte aligned .sdata block, and the driver calls the small channel helpers out of line although the flags inline
// them within one file.
#include <dolphin/os.h>
#include <dolphin/exi.h>
#include <dolphin/amc/AmcExi2.h>
#include <dolphin/amc/AmcExi2Comm.h>

// The game's C++ DebugPrintf (DebugPrintf__FPCce in Cube): this unit is C++ for that reason.
void DebugPrintf(const char* fmt, ...);

static u8 InputPending;
static int Selected;
static EXICallback MonitorCallback;
static u8* InputPendingPtr = &InputPending;

// The interrupt callback still has a placeholder name, so it keeps C linkage.
extern "C" {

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
