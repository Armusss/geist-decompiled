// u_800EBBB8.cpp (0x800EBBB8-0x800ED6C0): split from u_800EB1B8. Only the small functions are written so far.
// Names are placeholders; the code is matched against the retail DOL.

#include <dolphin/gx.h>

void GfxFrameSwap(void);
void GfxFrameBegin(void);
float LoadingTime(void);

extern "C" {
extern int lbl_804D4A28;
extern GXColor lbl_804D7258;

// The colors of the frame's box (lbl_804D2C3C) and of its inside (lbl_804D2C38).
extern GXColor lbl_804D2C38;
extern GXColor lbl_804D2C3C;

void fn_800ED4CC(void);
void fn_800ECE14(GXColor color, float x, float y, float width, float height, float radius);

// Ends the frame, starts the next one and clears it (a copy of fn_800ECB18's body: calling this from it moves its stack slots).
static inline void NextClearedFrame(void) {
    GXColor clear = lbl_804D7258;
    GfxFrameSwap();
    GfxFrameBegin();
    GXSetCopyClear(clear, 0xFFFFFF);
    fn_800ED4CC();
}

// The box itself: the frame, then the inside 3 units in (the same block in all three functions below).
static inline void DrawBox(int x, int y, int width, int height) {
    fn_800ECE14(lbl_804D2C3C, x, y, width, height, 6.0f);
    fn_800ECE14(lbl_804D2C38, x + 3, y - 3, width - 6, height - 6, 6.0f);
}

// Closes a centered text box of the given size: it shrinks towards its middle over 200 ms.
void fn_800EBCC4(int width, int height) {
    int x = (640 - width) / 2;
    int bottom = 480 - (480 - height) / 2;
    float time = 0.0f;

    LoadingTime();
    for (;;) {
        time += LoadingTime();
        if (time >= 200.0f) {
            break;
        }
        NextClearedFrame();
        int current = height * (1.0f - time / 200.0f);
        int y = bottom + (current - height) / 2;
        DrawBox(x, y, width, current);
    }
    GfxFrameSwap();
    GfxFrameBegin();
    GfxFrameSwap();
    GfxFrameBegin();
}

// Opens the box: it grows from its middle over 200 ms.
void fn_800EBED8(int width, int height) {
    int x = (640 - width) / 2;
    int bottom = 480 - (480 - height) / 2;
    float time = 0.0f;

    LoadingTime();
    for (;;) {
        time += LoadingTime();
        if (time >= 200.0f) {
            break;
        }
        NextClearedFrame();
        int current = height * time / 200.0f;
        int y = bottom + (current - height) / 2;
        DrawBox(x, y, width, current);
    }
}

// Draws the box at full size.
void fn_800EC0C4(int width, int height) {
    int x = (640 - width) / 2;
    int y = 480 - (480 - height) / 2;

    DrawBox(x, y, width, height);
}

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
