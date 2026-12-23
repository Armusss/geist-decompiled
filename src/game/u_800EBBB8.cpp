// u_800EBBB8.cpp (0x800EBBB8-0x800ED6C0): split from u_800EB1B8.  Loading-screen text boxes and their
// soft round textures; partly written.
// Names are placeholders; the code is matched against the retail DOL.

#include <dolphin/gx.h>
#include <math.h>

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

// One corner of the box textures' 64 x 64 vertex grid.
struct BoxVertex {
    float x, y;
};

// Square root through the reciprocal square root estimate (as in u_80227DD8).  Retail has the paired-single
// asm block (lfs/ps_rsqrte/ps_res/stfs); kept in C while the unit does not fully match.
static inline float FastSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

void fn_800ED150(BoxVertex* vertices, float* alpha, GXColor color);

// Ends the frame, starts the next one and clears it (a copy of fn_800ECB18's body: calling this from it moves its stack slots).
static inline void NextClearedFrame(void) {
    GXColor clear = lbl_804D7258;
    GfxFrameSwap();
    GfxFrameBegin();
    GXSetCopyClear(clear, 0xFFFFFF);
    fn_800ED4CC();
}

// The box itself: the frame, then the inside 3 units in.  Inline evidence: the same block in every
// function below, and fn_800EC0C4 only matches with it.
static inline void DrawBox(int x, int y, int width, int height) {
    fn_800ECE14(lbl_804D2C3C, x, y, width, height, 6.0f);
    fn_800ECE14(lbl_804D2C38, x + 3, y - 3, width - 6, height - 6, 6.0f);
}

// Shrinks a box towards its middle over 200 ms (inlined whole into fn_800EBCC4 and fn_800EC614).
static inline void CloseBox(int x, int y, int width, int height) {
    float time = 0.0f;

    LoadingTime();
    for (;;) {
        time += LoadingTime();
        if (time >= 200.0f) {
            break;
        }
        NextClearedFrame();
        int current = height * (1.0f - time / 200.0f);
        int bottom = y + (current - height) / 2;
        DrawBox(x, bottom, width, current);
    }
    GfxFrameSwap();
    GfxFrameBegin();
    GfxFrameSwap();
    GfxFrameBegin();
}

// Grows a box from its middle over 200 ms (inlined whole into fn_800EBED8 and fn_800EC80C).
static inline void OpenBox(int x, int y, int width, int height) {
    float time = 0.0f;

    LoadingTime();
    for (;;) {
        time += LoadingTime();
        if (time >= 200.0f) {
            break;
        }
        NextClearedFrame();
        int current = height * time / 200.0f;
        int bottom = y + (current - height) / 2;
        DrawBox(x, bottom, width, current);
    }
}

// Closes a centered box.
void fn_800EBCC4(int width, int height) {
    int x = (640 - width) / 2;
    int y = 480 - (480 - height) / 2;

    CloseBox(x, y, width, height);
}

// Opens a centered box.
void fn_800EBED8(int width, int height) {
    int x = (640 - width) / 2;
    int y = 480 - (480 - height) / 2;

    OpenBox(x, y, width, height);
}

// Draws the box at full size.
void fn_800EC0C4(int width, int height) {
    int x = (640 - width) / 2;
    int y = 480 - (480 - height) / 2;

    DrawBox(x, y, width, height);
}

// Changes the height of a centered box over 200 ms (the time starts in proportion to the old height).
void fn_800EC214(int width, int oldHeight, int newHeight) {
    int x = (640 - width) / 2;
    int oldBottom = 480 - (480 - oldHeight) / 2;
    int newBottom = 480 - (480 - newHeight) / 2;
    float time;
    int current;
    int y;

    if (newBottom < oldBottom) {
        time = 200.0f * ((float)newBottom / oldBottom);
    } else {
        time = 200.0f * ((float)oldBottom / newBottom);
    }
    LoadingTime();
    for (;;) {
        time += LoadingTime();
        time = time < 200.0f ? time : 200.0f;
        if (newBottom < oldBottom) {
            current = newHeight * (2.0f - time / 200.0f);
        } else {
            current = newHeight * time / 200.0f;
        }
        y = newBottom + (current - newHeight) / 2;
        if (time >= 200.0f) {
            break;
        }
        NextClearedFrame();
        DrawBox(x, y, width, current);
    }
    NextClearedFrame();
    DrawBox(x, y, width, current);
}

// Closes the box at (x, y).
void fn_800EC614(int x, int y, int width, int height) {
    CloseBox(x, y, width, height);
}

// Opens the box at (x, y).
void fn_800EC80C(int x, int y, int width, int height) {
    OpenBox(x, y, width, height);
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

// Draws a soft round spot of the given size centered at (x, y).
void fn_800ECB60(GXColor color, float x, float y, float width, float height) {
    float alpha[64][64];
    BoxVertex vertices[64][64];
    int i;
    int j;

    for (i = 0; i < 64; i++) {
        for (j = 0; j < 64; j++) {
            vertices[i][j].x = x - width * 0.5f + width * i / 63.0f;
            vertices[i][j].y = y - height * 0.5f + height * j / 63.0f;

            float dx = i - 31.5f;
            float dy = j - 31.5f;
            float distance = FastSqrt(dx * dx + dy * dy);

            if (distance >= 31.5f) {
                alpha[i][j] = 0.0f;
            } else {
                alpha[i][j] = color.a * (1.0f - (float)sin(distance / 31.5f)) / 255.0f;
            }
        }
    }
    fn_800ED150(&vertices[0][0], &alpha[0][0], color);
}

// Draws a box from (x, y) down to (x + width, y - height) with soft round corners of the given size.
void fn_800ECE14(GXColor color, float x, float y, float width, float height, float radius) {
    float alpha[64][64];
    BoxVertex vertices[64][64];
    int i;
    int j;

    for (i = 0; i < 64; i++) {
        for (j = 0; j < 64; j++) {
            if (i < 32) {
                vertices[i][j].x = x - radius * 0.5f + radius * i / 63.0f;
            } else {
                vertices[i][j].x = x + width - radius * 0.5f + radius * i / 63.0f;
            }
            if (j < 32) {
                vertices[i][j].y = y + radius * 0.5f - radius * j / 63.0f;
            } else {
                vertices[i][j].y = y - height + radius * 0.5f - radius * j / 63.0f;
            }

            float dx = i - 31.5f;
            float dy = j - 31.5f;
            float distance = FastSqrt(dx * dx + dy * dy);

            if (distance >= 31.5f) {
                alpha[i][j] = 0.0f;
            } else {
                alpha[i][j] = color.a * (1.0f - (float)sin(distance / 31.5f)) / 255.0f;
            }
        }
    }
    fn_800ED150(&vertices[0][0], &alpha[0][0], color);
}
}
