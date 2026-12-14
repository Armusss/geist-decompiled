// u_800EBBB8.cpp (0x800EBBB8-0x800ED6C0): split from u_800EB1B8. Only the small functions are written so far.
// Names are placeholders; the code is matched against the retail DOL.

#include <dolphin/gx.h>

void GfxFrameSwap(void);
void GfxFrameBegin(void);

extern "C" {
extern int lbl_804D4A28;
extern const GXColor lbl_804D7258;

void fn_800ED4CC(void);

void fn_800ECB10(int arg) {
    lbl_804D4A28 = arg;
}

// Ends the frame, starts the next one and clears it.
void fn_800ECB18(void) {
    GXColor clear = lbl_804D7258;
    GfxFrameSwap();
    GfxFrameBegin();
    GXSetCopyClear(clear, 0xFFFFFF);
    fn_800ED4CC();
}
}
