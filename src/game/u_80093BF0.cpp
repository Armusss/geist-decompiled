// u_80093BF0.cpp (0x80093BF0-0x8009C74C), split from the old u_8008DCDC range: 2D/screen-space drawing
// through GX (immediate quads at 0xCC008000, colours, the screen rectangle set by AnimSetRect) and its sinit.
// Boundary evidence (the cut at 0x80093BF0):
// - .sdata2: this file's pool starts at 0x804D6960 and has its own copies of constants the previous file
//   (u_8008DCDC.cpp, pool 0x804D6938-0x804D6960) also has: 0.0f 0x804D69BC vs 0x804D6938, 1.0f 0x804D69C0 vs
//   0x804D6948, the int-to-float doubles 0x804D69D0/0x804D6A10 vs 0x804D6958/0x804D6940. Last reader of the old
//   pool is fn_80093B3C, first reader of the new one is fn_80093BF0. (fn_80093B3C is now BufferConstruct<AnimItem>.)
// - The 4-byte colour constants at 0x804D6960-0x804D69B8 (local GXColor initialisers, never merged) are laid out
//   in exact reverse order of their using functions from fn_80093BF0 (0x804D69B8) down to fn_8009851C
//   (0x804D6960): one contiguous run, consistent with a single file; no float constant is duplicated after it.
// - .sbss: this file touches 0x804D4728-0x804D4763 (screen rect, draw state), the previous file only
//   0x804D4718-0x804D4727; .sdata 0x804D2A50-0x804D2B74 vs the previous file's 0x804D2A48.
// - .ctors 0x80341208 holds fn_8009C6CC, the last function here (this file's static initialiser).
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/gx.h>

typedef unsigned char u8;
typedef unsigned short u16;

// Engine graphics wrappers (Cube.cpp / CubeTev.cpp).
void GfxSetBlendMode(int type, int src, int dst, int op);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
extern "C" void fn_80008D10(void);
extern "C" void fn_8000FF7C(void);
extern "C" void fn_800097F0(void);
extern "C" void fn_8010CF00(void);
extern "C" void fn_8010D024(void);
void GfxLoadTexObj(GXTexObj* obj, int map);   // 0x8000F944
void GfxResetTev(void);
void GfxFbCommit();
void GfxSetCopyFilter(int mode);
void CubeTevSetupChannelSwap();
void CubeTevOneStageTextured();
extern "C" void fn_80009E10();
extern "C" GXTexObj* fn_80115C18(void* copy);
extern "C" void* fn_80115260(int a, int b, int c);
extern "C" void* fn_80115374(int a, int b, int c);
extern "C" void* fn_80115850(int a, int b, int c);
extern "C" void fn_80106AE0(float sx, float sy);
extern "C" void fn_80107BD8(float sx, float sy);
extern "C" void fn_80107514(float sx, float sy);
extern "C" void* fn_80115488(int a, int b, int c);
extern "C" void fn_8010829C();
extern "C" void fn_80108528();
extern "C" void fn_8010883C();
void CubeTevSetupIndirectTwo();
void CubeTevOneStageSwapC();
void CubeTevSetupTwoTexGens();
void CubeTevSetupRingAndBlend(float sx, float sy);
void CubeTevSetupRingIndirect(float sx, float sy);
void CubeTevSetupRingBlend15(float sx, float sy);
void CubeTevSetupRingSix(float sx, float sy);
void CubeTevSetupRingPairs(float sx, float sy);
extern "C" void fn_8010F7EC();
extern "C" void fn_8010CDD8();
extern float lbl_804D4738;
extern "C" void* fn_80115A34(int a, int b, short* rect);
extern "C" int fn_80010448(int id, int alpha);
extern "C" int fn_80010330(int id, int alpha);

int CreditsTipVisible();

extern int lbl_804D4154;
// The exposure history of fn_8009775C.
struct GlareHistory {   // lbl_80448340 (0x420 bytes)
    float samples[256];   // 0x000: ring of the last brightness samples
    GXTexObj tex;         // 0x400: the 16 x 16 shrunk copy as a texture
};
extern GlareHistory lbl_80448340;
extern u8 lbl_80448760[];
extern int lbl_804D4744;
extern float lbl_804D4748;
extern int lbl_804D2568;    // screen width
extern int lbl_804D256C;    // screen height
extern u8 lbl_80448B60[12][2];   // copy filter sample pattern
extern u8 lbl_804D474C[7];       // copy filter vertical weights

extern void* lbl_804D475C;
extern int lbl_804D4760;

extern "C" void fn_80098244(int r, int g, int b);
extern "C" void fn_80099D74(int a, int b, int c, int alpha);
// Rectangle in frame-buffer pixels (same layout as Cube.cpp's ScreenRect).
struct ScreenRect {
    short x0, x1, y0, y1;
};

// Draws the current texture (texture coordinates set by AnimSetRect) with colour (r, g, b, a) into the screen area
// rect (0: whole screen).
extern "C" void fn_8009C4A4(const ScreenRect* rect, int r, int g, int b, int a);
extern "C" GXTexObj* fn_8011566C(GXBool clear, u8 sync, const ScreenRect* rect);
void CubeTevOneStageSwapB();
void CubeTevSetupKonstSteps();
void CubeTevSetupKonstQuad();
extern "C" void fn_8009B940(float t);
extern "C" void fn_80099F18(int mode, float t);
extern "C" void fn_8009925C(int alpha, float time, float strength);
struct Vec3 {
    float x, y, z;
};

extern "C" void fn_8009ADC8(const Vec3* offset, float time, float strength);
extern float lbl_804D4728;
extern float lbl_804D472C;
// 1 / screen width and height (defined with the static initialiser at the end).
extern float lbl_804D4730;
extern float lbl_804D4734;
// Texture coordinates of the right and bottom edge, and the size of the area between the edges (AnimSetRect).
float lbl_804D2A50 = 1.0f;
float lbl_804D2A54 = 1.0f;
float lbl_804D2A58 = 1.0f;
float lbl_804D2A5C = 1.0f;
float lbl_804D2A60 = 0.00390625f;    // 1/256

// The simple mesh drawn by MeshDraw (u_800448D0.cpp has the same types).
struct MeshVertex {
    float x, y, z;
    float u, v;
    u8 r, g, b, a;
};

// Lines (type 3) use range.start and range.count as their two vertex indices (MeshDrawPrim).
struct MeshPrim {
    int material;
    int type;
    union {
        short idx[4];
        struct {
            int start;
            int count;
        } range;
    };
};

struct Mesh {
    int unk0;
    MeshVertex* verts;
    MeshPrim* prims;
    short numVerts;
    short numPrims;
};

void MeshDraw(Mesh* mesh);
void GfxSetBlendColor(u8 r, u8 g, u8 b, u8 a, int mode);
void GfxSetFlag1(int on);
extern "C" float fn_800A1394(float degrees);   // sine of an angle in degrees

extern "C" double pow(double x, double y);
extern "C" double sin(double x);
extern "C" double cos(double x);
extern "C" double sqrt(double x);
extern int __float_nan[];

// The distorted screen is drawn as a grid of GRID_CELLS x GRID_CELLS cells, two triangles each.
enum {
    GRID_CELLS = 16,
    GRID_POINTS = GRID_CELLS + 1,
    GRID_VERTS = GRID_POINTS * GRID_POINTS,
    GRID_PRIMS = GRID_CELLS * GRID_CELLS * 2,
};

// Fills the whole screen with colour (r, g, b).
extern "C" void fn_80093BF0(u8 r, u8 g, u8 b);
void fn_80093BF0(u8 r, u8 g, u8 b) {
    if (lbl_804D4154 == 0) {
        GXColor c = {0, 0, 0, 255};
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 1.0f;
        float y1 = 1.0f;
        c.r = r;
        c.g = g;
        c.b = b;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, c);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_NONE);
        GfxSetBlendMode(0, 1, 0, 3);
        GXBegin(GX_QUADS, GX_VTXFMT5, 4);
        GXPosition3f32(x0, y0, 0.0f);
        GXPosition3f32(x0, y1, 0.0f);
        GXPosition3f32(x1, y1, 0.0f);
        GXPosition3f32(x1, y0, 0.0f);
        GfxSetCullMode(GX_CULL_FRONT);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Sets up the line-drawing state and draws with full alpha.
extern "C" void fn_80093D18(int a, int b, int c);
void fn_80093D18(int a, int b, int c) {
    GfxSetVtxDesc(2);
    fn_80008D10();
    GfxSetMaterial(0);
    GXSetLineWidth(0x18, GX_TO_ONE);
    fn_8010D024();
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GfxSetCullMode(GX_CULL_NONE);
    GfxSetBlendMode(1, 4, 5, 3);
    fn_80099D74(a, b, c, 0xFF);
}
// Draws texture tex (or, without one, a copy of the cleared frame buffer) with effect mode at time t.
extern "C" void fn_80093DE4(int mode, int texArg, float t);
void fn_80093DE4(int mode, int texArg, float t) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            fn_80009E10();
            fn_80093D18(0, 0, 0);
            GfxSetCopyFilter(0);
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_NONE);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);
            fn_80099F18(mode, t);
            fn_8000FF7C();
            fn_800097F0();
            GfxSetCullMode(GX_CULL_FRONT);
        }
    }
}
// Releases image id (when in state 2), sets the flat 2D state and draws with the given colour.
extern "C" void fn_80093F88(int id, int a, int b, int c, int d);
void fn_80093F88(int id, int a, int b, int c, int d) {
    if (fn_80010448(id, 0) == 2) {
        fn_80010330(id, 0);
    }
    GfxSetVtxDesc(2);
    fn_80008D10();
    GfxSetMaterial(0);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    GfxSetCullMode(GX_CULL_NONE);
    fn_8009C4A4(0, a, b, c, d);
}
// Draws the previous frame-buffer copy (if any), then takes a new copy.
extern "C" void fn_80094030();
void fn_80094030() {
    if (lbl_804D4154 == 0) {
        GfxFbCommit();
        if (lbl_804D475C != 0) {
            GXTexObj* tex = fn_80115C18(lbl_804D475C);
            GfxSetCopyFilter(0);
            lbl_804D475C = fn_80115260(0, 1, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            GfxSetBlendMode(3, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxLoadTexObj(tex, 0);
            CubeTevOneStageTextured();
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
        } else {
            GfxSetCopyFilter(0);
            lbl_804D475C = fn_80115260(0, 1, 0);
        }
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws the frame-buffer copy with the given alpha, then takes a new copy.
extern "C" void fn_80094150(int alpha);
void fn_80094150(int alpha) {
    if (lbl_804D4154 == 0) {
        if (lbl_804D475C != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetDstAlpha(GX_TRUE, 0xFF);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxLoadTexObj((GXTexObj*)lbl_804D475C, 0);
            CubeTevOneStageTextured();
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, alpha);
            GXSetDstAlpha(GX_FALSE, 0);
        }
        GfxSetCopyFilter(0);
        lbl_804D475C = fn_80115374(0, 0, 0);
        fn_8000FF7C();
        fn_800097F0();
    }
}

// Clears the two cached words.
extern "C" void fn_8009425C();
void fn_8009425C() {
    lbl_804D475C = 0;
    lbl_804D4760 = 0;
}

extern "C" void fn_801062F4(float x, float y);

// Draws the frame-buffer copy with two colour registers (colour0, colour1), tinted by (r, g, b).
extern "C" void fn_8009426C(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, int r, int g, u8 b);
void fn_8009426C(u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, int r, int g, u8 b) {
    if (lbl_804D4154 == 0) {
        GfxFbCommit();
        GfxSetCopyFilter(2);
        GfxLoadTexObj((GXTexObj*)fn_80115850(0, 1, 0), 0);
        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);

        GXColor color0 = {0, 0, 0, 255};
        color0.r = r0;
        color0.g = g0;
        color0.b = b0;
        GXSetTevColor(GX_TEVREG0, color0);
        GXColor color1 = {0, 0, 0, 255};
        color1.r = r1;
        color1.g = g1;
        color1.b = b1;
        GXSetTevColor(GX_TEVREG1, color1);

        fn_801062F4(lbl_804D2A50 / (160.0f * lbl_804D4738), lbl_804D2A54 / 160.0f);
        GfxSetBlendMode(0, 1, 0, 3);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        fn_8009C4A4(0, r, g, b, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Copies the frame buffer and draws it back through fn_80106AE0 (cell size 160.0f).
extern "C" void fn_800943DC();
void fn_800943DC() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_80106AE0(lbl_804D2A50 / (160.0f * lbl_804D4738), lbl_804D2A54 / 160.0f);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Copies the frame buffer and draws it back through fn_80107BD8 (cell size 120.0f).
extern "C" void fn_800944D8();
void fn_800944D8() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115850(0, 1, 0);
        {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_80107BD8(lbl_804D2A50 / (120.0f * lbl_804D4738), lbl_804D2A54 / 120.0f);
            GfxSetBlendMode(3, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Copies the frame buffer and draws it back through fn_80107BD8 (cell size 120.0f).
extern "C" void fn_800945CC();
void fn_800945CC() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_80107BD8(lbl_804D2A50 / (120.0f * lbl_804D4738), lbl_804D2A54 / 120.0f);
            GfxSetBlendMode(0, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Copies the frame buffer and draws it back through fn_80107514 (cell size 120.0f).
extern "C" void fn_800946C8();
void fn_800946C8() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_80107514(lbl_804D2A50 / (120.0f * lbl_804D4738), lbl_804D2A54 / 120.0f);
            GfxSetBlendMode(1, 4, 1, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0x7F);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Zoom blur: draws the frame-buffer copy (or tex) over the screen with its edges pulled in by 1 - 1/scale.
extern "C" void fn_800947C4(int source, float scale);
void fn_800947C4(int source, float scale) {
    if (lbl_804D4154 == 0 && scale > 1.0f) {
        GXTexObj* tex;
        if (source != 0) {
            tex = (GXTexObj*)source;
        } else {
            GfxFbCommit();
            GfxSetCopyFilter(0);
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GXTexObj obj = *tex;
            GXInitTexObjLOD(&obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
            GfxLoadTexObj(&obj, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GfxSetBlendMode(0, 1, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);

            float inset = 0.5f * (1.0f - 1.0f / scale);
            float u0 = lbl_804D4728 * (1.0f - inset) + lbl_804D2A50 * inset;
            float u1 = lbl_804D2A50 * (1.0f - inset) + lbl_804D4728 * inset;
            float v0 = lbl_804D472C * (1.0f - inset) + lbl_804D2A54 * inset;
            float v1 = lbl_804D2A54 * (1.0f - inset) + lbl_804D472C * inset;

            GXBegin(GX_QUADS, GX_VTXFMT2, 4);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(u0, v0);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(0.0f, 1.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(u0, v1);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(1.0f, 1.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(u1, v1);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(1.0f, 0.0f, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(u1, v0);
            GXTexCoord2f32(0.0f, 0.0f);

            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Blends the current frame-buffer copy with a second copy (dark).
extern "C" void fn_80094ABC();
void fn_80094ABC() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tex2;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxSetCopyFilter(0);
            tex2 = (GXTexObj*)fn_80115488(0, 1, 0);
            GfxLoadTexObj(tex, 0);
            GXLoadTexObj(tex2, GX_TEXMAP1);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_8010829C();
            GfxSetBlendMode(1, 4, 2, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0x20, 0x20, 0x20, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Blends the current frame-buffer copy with a second copy (full).
extern "C" void fn_80094BD4();
void fn_80094BD4() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tex2;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115850(0, 1, 0);
        {
            GfxSetCopyFilter(0);
            tex2 = (GXTexObj*)fn_80115488(0, 1, 0);
            GfxLoadTexObj(tex, 0);
            GXLoadTexObj(tex2, GX_TEXMAP1);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_8010829C();
            GfxSetBlendMode(1, 4, 1, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Combines two frame-buffer copies and tints them (r, g, b).
extern "C" void fn_80094CEC(int r, int g, int b);
void fn_80094CEC(int r, int g, int b) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tex2;
        GfxFbCommit();
        GfxSetCopyFilter(2);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            tex2 = (GXTexObj*)fn_80115850(0, 1, 0);
            GfxLoadTexObj(tex, 0);
            GXLoadTexObj(tex2, GX_TEXMAP1);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            fn_80108528();
            GfxSetBlendMode(0, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws a bilinear-filtered frame-buffer copy through CubeTevSetupRingSix (scale sx, sy), faded to black by alpha.
extern "C" void fn_80094E20(float sx, float sy, float alpha);
void fn_80094E20(float sx, float sy, float alpha) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(0);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupRingSix(sx * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * sy);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0, 0, 0, (u8)(255.0f * alpha));
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws a frame-buffer copy through CubeTevSetupRingPairs (grey TEV colour) with colour (r, g, b, a).
extern "C" void fn_80094F80(int r, int g, int b, int a, float scale);
void fn_80094F80(int r, int g, int b, int a, float scale) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            static const GXColor grey = {200, 200, 200, 255};
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            GXSetTevColor(GX_TEVREG0, grey);
            CubeTevSetupRingPairs(scale * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * scale);
            GfxSetBlendMode(1, 4, 1, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws a frame-buffer copy through CubeTevSetupRingPairs (grey TEV colour) with colour (r, g, b, a).
extern "C" void fn_800950C8(int r, int g, int b, int a, float scale);
void fn_800950C8(int r, int g, int b, int a, float scale) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(0);
        tex = (GXTexObj*)fn_80115850(0, 1, 0);
        {
            static const GXColor grey = {200, 200, 200, 255};
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            GXSetTevColor(GX_TEVREG0, grey);
            CubeTevSetupRingPairs(scale * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * scale);
            GfxSetBlendMode(1, 4, 1, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws a frame-buffer copy through CubeTevSetupRingAndBlend at the given scale with colour (r, g, b, a).
extern "C" void fn_80095210(int r, int g, int b, int a, float scale);
void fn_80095210(int r, int g, int b, int a, float scale) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupRingAndBlend(scale * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * scale);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws two frame-buffer copies through CubeTevSetupRingIndirect at the given scale with colour (r, g, b, a).
extern "C" void fn_80095344(int r, int g, int b, int a, float scale);
void fn_80095344(int r, int g, int b, int a, float scale) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tex2;
        GfxFbCommit();
        GfxSetCopyFilter(0);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            tex2 = (GXTexObj*)fn_80115488(0, 1, 0);
            GfxLoadTexObj(tex, 0);
            GXLoadTexObj(tex2, GX_TEXMAP1);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupRingIndirect(scale * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * scale);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Copies the frame buffer to a texture and draws it back full-screen.
extern "C" void fn_80095490();
void fn_80095490() {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        GfxSetCopyFilter(0);
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupChannelSwap();
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws a frame-buffer copy through CubeTevSetupRingBlend15 at the given scale with colour (r, g, b, a).
extern "C" void fn_80095570(int r, int g, int b, int a, float scale);
void fn_80095570(int r, int g, int b, int a, float scale) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GfxFbCommit();
        tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        if (tex != 0) {
            GfxLoadTexObj(tex, 0);
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupRingBlend15(scale * (lbl_804D2A50 / lbl_804D4738), lbl_804D2A54 * scale);
            GfxSetBlendMode(1, 4, 5, 3);
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws two frame-buffer copies through the two-stage indirect TEV with colour (r, g, b, a).
extern "C" void fn_800956A4(int r, int g, int b, int a);
void fn_800956A4(int r, int g, int b, int a) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tex2;
        GfxFbCommit();
        GfxSetCopyFilter(0);
        tex = (GXTexObj*)fn_80115850(0, 1, 0);
        tex2 = (GXTexObj*)fn_80115488(0, 1, 0);
        GfxLoadTexObj(tex, 0);
        GXLoadTexObj(tex2, GX_TEXMAP1);
        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);
        CubeTevSetupIndirectTwo();
        GfxSetBlendMode(1, 4, 5, 3);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        fn_8009C4A4(0, r, g, b, a);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws a frame-buffer copy with colour (r, g, b, a).
extern "C" void fn_800957C4(int r, int g, int b, int a);
void fn_800957C4(int r, int g, int b, int a) {
    if (lbl_804D4154 == 0) {
        GfxFbCommit();
        GfxSetCopyFilter(0);
        GfxLoadTexObj((GXTexObj*)fn_80115488(0, 1, 0), 0);
        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);
        fn_8010883C();
        GfxSetBlendMode(1, 4, 5, 3);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        fn_8009C4A4(0, r, g, b, a);
        fn_8000FF7C();
        fn_800097F0();
    }
}
int AssetFind(u32 bank, u32 name);
void GfxResetTev();
extern "C" void fn_8010475C(u32 phase);
extern "C" void fn_8009A580(u8 alpha, float time, float scale);

// Draws the effect of asset 0xF2E2BEB8/0x17C7B021 at the given alpha; phase scales its animation.
extern "C" void fn_800958CC(u8 alpha, float phase);
void fn_800958CC(u8 alpha, float phase) {
    if (lbl_804D4154 == 0) {
        int id = AssetFind(0xF2E2BEB8, 0x17C7B021);

        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);
        if (fn_80010448(id, 0) == 2) {
            fn_80010330(id, 0);
        }
        GfxResetTev();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        fn_8010475C((int)(0.5f * phase));
        fn_8009A580(alpha, 0.0f, 1.0f);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws texture tex through fn_8009925C (a, b), then darkens the screen. rect is unused (u_8003CC90.cpp passes one).
extern "C" void fn_800959C8(GXTexObj* tex, const ScreenRect* rect, float a, float b);
void fn_800959C8(GXTexObj* tex, const ScreenRect* rect, float a, float b) {
    if (lbl_804D4154 == 0) {
        fn_8010F7EC();
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        GfxResetTev();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(1, 4, 5, 3);
        GfxLoadTexObj(tex, 0);
        fn_8009925C(0x7F, a, b);
        fn_8010CDD8();
        GfxSetBlendMode(1, 6, 7, 3);
        fn_8009C4A4(0, 0, 0, 0, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Motion blur: draws tex full-screen level times as a two-triangle mesh, each pass shifted by a further 1/128 of the
// texture and weighted 127 / pass, then draws the result back into rect.
// Retail addresses the three initialiser images with their own lis/addi (here: from the pooled .rodata base).
extern "C" void fn_80095AD8(int level, GXTexObj* tex, const ScreenRect* rect);
void fn_80095AD8(int level, GXTexObj* tex, const ScreenRect* rect) {
    if (lbl_804D4154 == 0) {
        static float step = 1.0f / 128.0f;
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        GfxResetTev();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxLoadTexObj(tex, 0);
        GfxSetBlendMode(1, 4, 5, 3);

        float shift = step;
        for (int i = level; i > 0; i--, shift += step) {
            MeshVertex verts[4] = {
                {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 255, 255, 255, 127},
                {0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 255, 255, 255, 127},
                {1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 255, 255, 255, 127},
                {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 255, 255, 255, 127},
            };
            int alpha = 0x7F / (level - i + 1);
            MeshPrim prims[2] = {{-2, 0, {0, 0, 0, 0}}, {-2, 0, {0, 0, 0, 0}}};
            Mesh mesh = {0, verts, prims, 4, 2};

            prims[0].idx[0] = 0;
            prims[0].idx[1] = 1;
            prims[0].idx[2] = 2;
            prims[1].idx[0] = 2;
            prims[1].idx[1] = 3;
            prims[1].idx[2] = 0;

            verts[0].u = verts[1].u = shift * lbl_804D2A58 + lbl_804D4728;
            verts[2].u = verts[3].u = (1.0f - shift) * lbl_804D2A58 + lbl_804D4728;
            verts[0].v = verts[3].v = shift * lbl_804D2A5C + lbl_804D472C;
            verts[1].v = verts[2].v = (1.0f - shift) * lbl_804D2A5C + lbl_804D472C;
            verts[0].a = verts[1].a = verts[2].a = verts[3].a = alpha;

            MeshDraw(&mesh);
        }

        GfxSetBlendMode(1, 6, 7, 3);
        fn_8009C4A4(rect, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws texture tex full-screen with parameter t. rect is unused (u_8003CC90.cpp passes one).
extern "C" void fn_80095D60(GXTexObj* tex, const ScreenRect* rect, float t);
void fn_80095D60(GXTexObj* tex, const ScreenRect* rect, float t) {
    if (lbl_804D4154 == 0) {
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        GfxResetTev();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(1, 6, 7, 3);
        GfxLoadTexObj(tex, 0);
        fn_8009B940(t);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws a quad over rect (frame-buffer pixels; 0: the whole screen) in 0..1 screen coordinates. Inline in retail: the
// same block is in fn_80095E28 (twice) and fn_80096390.
static inline void DrawScreenQuad(const ScreenRect* rect) {
    float x0 = 0.0f;
    float x1 = 1.0f;
    float y0 = 0.0f;
    float y1 = 1.0f;
    if (rect != 0) {
        x0 = rect->x0 * lbl_804D4730;
        x1 = rect->x1 * lbl_804D4730;
        y0 = rect->y0 * lbl_804D4734;
        y1 = rect->y1 * lbl_804D4734;
    }
    GXBegin(GX_QUADS, GX_VTXFMT5, 4);
    GXPosition3f32(x0, y0, 0.0f);
    GXPosition3f32(x0, y1, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXPosition3f32(x1, y0, 0.0f);
}
// Draws tex (drawn into screen area rect) with colour (r, g, b) taken away: first fills the area with the inverse
// colour (subtract blend), then adds it back (logic-op blend) and draws the texture over it.
extern "C" void fn_80095E28(u8 r, u8 g, u8 b, GXTexObj* tex, const ScreenRect* rect);
void fn_80095E28(u8 r, u8 g, u8 b, GXTexObj* tex, const ScreenRect* rect) {
    if (lbl_804D4154 == 0) {
        fn_80008D10();
        GfxSetMaterial(0);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);

        GXColor black = {0, 0, 0, 0};
        GXColor inverse = {0, 0, 0, 255};
        inverse.r = 255 - r;
        inverse.g = 255 - g;
        inverse.b = 255 - b;
        GfxSetVtxDesc(5);
        fn_8010CF00();
        GXSetTevKColor(GX_KCOLOR0, black);
        GfxSetBlendMode(2, 1, 1, 10);
        DrawScreenQuad(rect);

        GXSetTevKColor(GX_KCOLOR0, inverse);
        GfxSetBlendMode(3, 1, 1, 3);
        DrawScreenQuad(rect);

        GfxLoadTexObj(tex, 0);
        GfxSetVtxDesc(2);
        GfxResetTev();
        GfxSetBlendMode(1, 6, 7, 3);
        fn_8009C4A4(rect, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws texture tex (drawn into screen area rect) masked by alpha > ref with colour (r, g, b) (blend mode 3).
extern "C" void fn_800961A0(u8 ref, int r, int g, int b, GXTexObj* tex, const ScreenRect* rect);
void fn_800961A0(u8 ref, int r, int g, int b, GXTexObj* tex, const ScreenRect* rect) {
    if (lbl_804D4154 == 0) {
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageSwapC();
        fn_80008D10();
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetAlphaCompare(GX_GREATER, ref, GX_AOP_AND, GX_ALWAYS, 0);
        GfxLoadTexObj(tex, 0);
        GfxSetBlendMode(3, 1, 1, 3);
        fn_8009C4A4(rect, r, g, b, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    }
}
// Draws texture tex (drawn into screen area rect) masked by alpha > ref with colour (r, g, b) (blend mode 1).
extern "C" void fn_80096298(u8 ref, int r, int g, int b, GXTexObj* tex, const ScreenRect* rect);
void fn_80096298(u8 ref, int r, int g, int b, GXTexObj* tex, const ScreenRect* rect) {
    if (lbl_804D4154 == 0) {
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageSwapC();
        fn_80008D10();
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetAlphaCompare(GX_GREATER, ref, GX_AOP_AND, GX_ALWAYS, 0);
        GfxLoadTexObj(tex, 0);
        GfxSetBlendMode(1, 1, 1, 3);
        fn_8009C4A4(rect, r, g, b, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    }
}
// Writes alpha to the destination alpha over screen area rect (0: whole screen); colour is left alone.
extern "C" void fn_80096390(u8 alpha, const ScreenRect* rect);
void fn_80096390(u8 alpha, const ScreenRect* rect) {
    if (lbl_804D4154 == 0) {
        GXColor c = {0, 0, 0, 0};
        c.a = alpha;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, c);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_FALSE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(2, 4, 6, 3);
        DrawScreenQuad(rect);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// A rectangle from (x0, y0) to (x1, y1) as two triangles. Inline in retail: the same six vertices are written for
// each bar of fn_80096584 and fn_800967B8.
static inline void EmitBar(float x0, float y0, float x1, float y1) {
    GXPosition3f32(x0, y0, 0.0f);
    GXPosition3f32(x0, y1, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXPosition3f32(x1, y0, 0.0f);
    GXPosition3f32(x0, y0, 0.0f);
}
// Draws black bars width / 2 pixels wide at the left and right edges.
extern "C" void fn_80096584(int width);
void fn_80096584(int width) {
    if (lbl_804D4154 == 0) {
        GXColor black = {0, 0, 0, 255};
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, black);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(2, 4, 6, 3);

        float bar = 0.5f * width;
        float left = bar / 640.0f;
        float right = (640.0f - bar) / 640.0f;
        GXBegin(GX_TRIANGLES, GX_VTXFMT5, 12);
        EmitBar(0.0f, 0.0f, left, 1.0f);
        EmitBar(right, 0.0f, 1.0f, 1.0f);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws black bars at the top and bottom edges: height / 2 lines each, or fixed ones while the credits tip is up.
extern "C" void fn_800967B8(int height);
void fn_800967B8(int height) {
    if (lbl_804D4154 == 0) {
        GXColor black = {0, 0, 0, 255};
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, black);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(2, 4, 6, 3);

        if (CreditsTipVisible()) {
            GXBegin(GX_TRIANGLES, GX_VTXFMT5, 12);
            EmitBar(0.0f, 0.0f, 1.0f, 0.048f);
            EmitBar(0.0f, 0.754f, 1.0f, 1.0f);
        } else {
            float bar = 0.5f * height;
            float top = bar / 480.0f;
            float bottom = (480.0f - bar) / 480.0f;
            GXBegin(GX_TRIANGLES, GX_VTXFMT5, 12);
            EmitBar(0.0f, 0.0f, 1.0f, top);
            EmitBar(0.0f, bottom, 1.0f, 1.0f);
        }
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws a full-screen quad in colour (r, g, b) with the current TEV blend mode (source * 0, dest + source).
extern "C" void fn_80096B30(u8 r, u8 g, u8 b) {
    if (lbl_804D4154 == 0) {
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(1, 0, 2, 3);

        GXColor color = {0, 0, 0, 255};
        color.r = r;
        color.g = g;
        color.b = b;
        GXSetTevKColor(GX_KCOLOR0, color);
        DrawScreenQuad(0);

        fn_8000FF7C();
        fn_800097F0();
    }
}
// Cube.cpp builds the filter as fn_80007254(vfilter, gamma, scale); here the two floats pass through in f1 and f2.
extern "C" int fn_80007254(u8* vfilter, float gamma, float scale);
extern "C" void fn_801D8A68(int mode);
void CubeTevOneStageModulate();

// Copies the frame buffer through a copy filter built from (gamma, scale) and draws it back.
extern "C" void fn_80096C74(float gamma, float scale);
void fn_80096C74(float gamma, float scale) {
    fn_80007254(lbl_804D474C, gamma, scale);
    GfxFbCommit();
    GXSetCopyFilter(GX_FALSE, lbl_80448B60, GX_TRUE, lbl_804D474C);
    GXTexObj* tex = (GXTexObj*)fn_80115A34(0, 1, 0);
    if (tex != 0) {
        GfxLoadTexObj(tex, 0);
        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);
        fn_801D8A68(1);
        CubeTevOneStageModulate();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
        fn_8000FF7C();
        fn_800097F0();
        GfxSetCopyFilter(0);
    }
}
// Sets the colour (144, 255, 160) scaled by f, unless drawing is disabled.
extern "C" void fn_80096D5C(float f);
void fn_80096D5C(float f) {
    if (lbl_804D4154 == 0) {
        fn_80098244((u8)(144.0f * f), (u8)(255.0f * f), (u8)(160.0f * f));
    }
}
// Glow (fn_80096DD0): screen areas of the four blurred pictures, each half the size of the one before.
ScreenRect lbl_804D2A64 = {0, 160, 0, 120};
ScreenRect lbl_804D2A6C = {400, 480, 0, 60};
ScreenRect lbl_804D2A74 = {0, 40, 300, 330};
ScreenRect lbl_804D2A7C = {400, 420, 300, 316};
// Screen areas where the four taps of the 2nd to 4th picture are drawn (those of the 1st are locals).
ScreenRect lbl_804D2A84 = {401, 481, 1, 61};
ScreenRect lbl_804D2A8C = {483, 563, 1, 61};
ScreenRect lbl_804D2A94 = {401, 481, 63, 123};
ScreenRect lbl_804D2A9C = {483, 563, 63, 123};
ScreenRect lbl_804D2AA4 = {1, 41, 301, 331};
ScreenRect lbl_804D2AAC = {43, 83, 301, 331};
ScreenRect lbl_804D2AB4 = {1, 41, 333, 363};
ScreenRect lbl_804D2ABC = {43, 83, 333, 363};
ScreenRect lbl_804D2AC4 = {401, 421, 301, 317};
ScreenRect lbl_804D2ACC = {423, 443, 301, 317};
ScreenRect lbl_804D2AD4 = {401, 421, 319, 335};
ScreenRect lbl_804D2ADC = {423, 443, 319, 335};
// Areas copied to textures for the taps: the ones above, one pixel up and left.
ScreenRect lbl_804D2AE4 = {0, 160, 0, 120};
ScreenRect lbl_804D2AEC = {164, 324, 0, 120};
ScreenRect lbl_804D2AF4 = {0, 160, 124, 244};
ScreenRect lbl_804D2AFC = {164, 324, 124, 244};
ScreenRect lbl_804D2B04 = {400, 480, 0, 60};
ScreenRect lbl_804D2B0C = {484, 564, 0, 60};
ScreenRect lbl_804D2B14 = {400, 480, 64, 124};
ScreenRect lbl_804D2B1C = {484, 564, 64, 124};
ScreenRect lbl_804D2B24 = {0, 40, 300, 330};
ScreenRect lbl_804D2B2C = {44, 84, 300, 330};
ScreenRect lbl_804D2B34 = {0, 40, 334, 364};
ScreenRect lbl_804D2B3C = {44, 84, 334, 364};
ScreenRect lbl_804D2B44 = {400, 420, 300, 316};
ScreenRect lbl_804D2B4C = {424, 444, 300, 316};
ScreenRect lbl_804D2B54 = {400, 420, 320, 336};
ScreenRect lbl_804D2B5C = {424, 444, 320, 336};
// Weights of the four pictures in the final pass.
GXColor lbl_804D2B64 = {128, 128, 128, 255};
GXColor lbl_804D2B68 = {96, 96, 96, 255};
GXColor lbl_804D2B6C = {64, 64, 64, 255};
GXColor lbl_804D2B70 = {32, 32, 32, 255};

// Glow: draws the frame buffer into the alpha channel at four sizes, four one-pixel-shifted taps each, blends the taps
// into four blurred pictures and adds those to the screen with colour (r, g, b, a).
extern "C" void fn_80096DD0(int r, int g, int b, int a);
void fn_80096DD0(int r, int g, int b, int a) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        GXTexObj* tap0;
        GXTexObj* tap1;
        GXTexObj* tap2;
        GXTexObj* tap3;
        GfxFbCommit();
        tex = (GXTexObj*)fn_80115850(0, 1, 0);
        GXInitTexObjLOD(tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GfxLoadTexObj(tex, 0);
        GfxSetVtxDesc(2);
        fn_80008D10();
        GfxSetMaterial(0);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GfxSetBlendMode(0, 1, 0, 3);
        GXSetColorUpdate(GX_FALSE);
        GXSetAlphaUpdate(GX_TRUE);
        fn_8010D024();
        fn_8009C4A4(0, 0, 0, 0, 0);
        CubeTevOneStageSwapB();
        {
            ScreenRect area0 = {1, 161, 1, 121};
            ScreenRect area1 = {163, 323, 1, 121};
            ScreenRect area2 = {1, 161, 123, 243};
            ScreenRect area3 = {163, 323, 123, 243};
            fn_8009C4A4(&area0, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&area1, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&area2, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&area3, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2A84, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2A8C, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2A94, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2A9C, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2AA4, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2AAC, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2AB4, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2ABC, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2AC4, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2ACC, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2AD4, 0xFF, 0xFF, 0xFF, 200);
            fn_8009C4A4(&lbl_804D2ADC, 0xFF, 0xFF, 0xFF, 200);
        }
        CubeTevSetupKonstSteps();
        {
            GXColor konst = {255, 255, 255, 200};
            GXSetTevKColor(GX_KCOLOR0, konst);
        }
        tap0 = fn_8011566C(0, 1, &lbl_804D2AE4);
        tap1 = fn_8011566C(0, 1, &lbl_804D2AEC);
        tap2 = fn_8011566C(0, 1, &lbl_804D2AF4);
        tap3 = fn_8011566C(0, 1, &lbl_804D2AFC);
        GXInitTexObjLOD(tap0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap1, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap3, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(tap0, GX_TEXMAP1);
        GXLoadTexObj(tap1, GX_TEXMAP2);
        GXLoadTexObj(tap2, GX_TEXMAP3);
        GXLoadTexObj(tap3, GX_TEXMAP4);
        fn_8009C4A4(&lbl_804D2A64, 0xFF, 0xFF, 0xFF, 32);
        tap0 = fn_8011566C(0, 1, &lbl_804D2B04);
        tap1 = fn_8011566C(0, 1, &lbl_804D2B0C);
        tap2 = fn_8011566C(0, 1, &lbl_804D2B14);
        tap3 = fn_8011566C(0, 1, &lbl_804D2B1C);
        GXInitTexObjLOD(tap0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap1, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap3, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(tap0, GX_TEXMAP1);
        GXLoadTexObj(tap1, GX_TEXMAP2);
        GXLoadTexObj(tap2, GX_TEXMAP3);
        GXLoadTexObj(tap3, GX_TEXMAP4);
        fn_8009C4A4(&lbl_804D2A6C, 0xFF, 0xFF, 0xFF, 32);
        tap0 = fn_8011566C(0, 1, &lbl_804D2B24);
        tap1 = fn_8011566C(0, 1, &lbl_804D2B2C);
        tap2 = fn_8011566C(0, 1, &lbl_804D2B34);
        tap3 = fn_8011566C(0, 1, &lbl_804D2B3C);
        GXInitTexObjLOD(tap0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap1, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap3, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(tap0, GX_TEXMAP1);
        GXLoadTexObj(tap1, GX_TEXMAP2);
        GXLoadTexObj(tap2, GX_TEXMAP3);
        GXLoadTexObj(tap3, GX_TEXMAP4);
        fn_8009C4A4(&lbl_804D2A74, 0xFF, 0xFF, 0xFF, 32);
        tap0 = fn_8011566C(0, 1, &lbl_804D2B44);
        tap1 = fn_8011566C(0, 1, &lbl_804D2B4C);
        tap2 = fn_8011566C(0, 1, &lbl_804D2B54);
        tap3 = fn_8011566C(0, 1, &lbl_804D2B5C);
        GXInitTexObjLOD(tap0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap1, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap3, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(tap0, GX_TEXMAP1);
        GXLoadTexObj(tap1, GX_TEXMAP2);
        GXLoadTexObj(tap2, GX_TEXMAP3);
        GXLoadTexObj(tap3, GX_TEXMAP4);
        fn_8009C4A4(&lbl_804D2A7C, 0xFF, 0xFF, 0xFF, 32);
        CubeTevSetupKonstQuad();
        GfxSetBlendMode(1, 4, 1, 3);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        tap0 = fn_8011566C(0, 1, &lbl_804D2A64);
        tap1 = fn_8011566C(0, 1, &lbl_804D2A6C);
        tap2 = fn_8011566C(0, 1, &lbl_804D2A74);
        tap3 = fn_8011566C(0, 1, &lbl_804D2A7C);
        GXInitTexObjLOD(tap0, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap1, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap2, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXInitTexObjLOD(tap3, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GXLoadTexObj(tap0, GX_TEXMAP0);
        GXLoadTexObj(tap1, GX_TEXMAP1);
        GXLoadTexObj(tap2, GX_TEXMAP2);
        GXLoadTexObj(tap3, GX_TEXMAP3);
        GXSetTevKColor(GX_KCOLOR0, lbl_804D2B64);
        GXSetTevKColor(GX_KCOLOR1, lbl_804D2B68);
        GXSetTevKColor(GX_KCOLOR2, lbl_804D2B6C);
        GXSetTevKColor(GX_KCOLOR3, lbl_804D2B70);
        fn_8009C4A4(0, r, g, b, a);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Exposure glare: measures the brightness of a 16 x 16 shrunk copy of the alpha channel, keeps a running average of
// the last 256 samples (rise or fall samples are added per call) and brightens the screen while the average is above
// threshold, or darkens it while below.
extern "C" void fn_8009775C(float threshold, float gain, float colour, int rise, int fall);
void fn_8009775C(float threshold, float gain, float colour, int rise, int fall) {
    if (lbl_804D4154 == 0) {
        GfxFbCommit();
        GXTexObj* tex = (GXTexObj*)fn_80115850(0, 1, 0);
        GXInitTexObjLOD(tex, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageSwapC();
        fn_80008D10();
        GXSetColorUpdate(GX_FALSE);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GfxSetBlendMode(1, 1, 0, 3);
        GfxLoadTexObj(tex, 0);
        ScreenRect rect = {0, 16, 0, 16};
        fn_8009C4A4(&rect, 0xFF, 0xFF, 0xFF, 0xFF);
        GXSetTexCopySrc(0, 0, 16, 16);
        GXSetTexCopyDst(16, 16, GX_CTF_A8, GX_FALSE);
        GXCopyTex(lbl_80448760, GX_FALSE);
        GXPixModeSync();

        float average = lbl_804D4748 / 256.0f;
        int i;
        int max = 0;
        float sum = 0.0f;
        for (i = 0; i < 256; i++) {
            sum += lbl_804D2A60 * (lbl_80448760[i] * lbl_804D2A60);
            if (max < lbl_80448760[i]) {
                max = lbl_80448760[i];
            }
        }
        float value = 0.25f * sum + 0.75f * (max * lbl_804D2A60);
        int count = value > average ? rise : fall;
        for (int j = 0; j < count; j++) {
            lbl_804D4748 += value - lbl_80448340.samples[lbl_804D4744];
            lbl_80448340.samples[lbl_804D4744] = value;
            lbl_804D4744 = (lbl_804D4744 + 1) % 256;
        }

        GfxResetTev();
        GXSetColorUpdate(GX_TRUE);
        int grey;
        int alpha;
        if (average > threshold) {
            grey = (u8)(gain * (average - threshold));
            alpha = 0xFF;
            GfxSetBlendMode(3, 1, 1, 3);
        } else {
            grey = (u8)colour;
            alpha = (u8)(255.0f * (1.0f - average / threshold));
            GfxSetBlendMode(1, 4, 1, 3);
        }
        fn_8009C4A4(0, grey, grey, grey, alpha);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Clears the glare history to 0.5 and sets up its texture; level (0..1) seeds the running sum.
extern "C" void fn_80097CDC(float level);
void fn_80097CDC(float level) {
    for (int i = 0; i < 256; i++) {
        lbl_80448340.samples[i] = 0.5f;
    }
    lbl_804D4744 = 0;
    lbl_804D4748 = 256.0f * level;
    GXInitTexObj(&lbl_80448340.tex, lbl_80448760, 16, 16, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
}
// Adds texture texArg (or a frame-buffer copy) over the screen with the given alpha.
extern "C" void fn_80097DD0(int texArg, float alpha);
void fn_80097DD0(int texArg, float alpha) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxSetCopyFilter(2);
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115850(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 2, 4, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, (u8)(255.0f * alpha));
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) additively.
extern "C" void fn_80097EF8(int texArg);
void fn_80097EF8(int texArg) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115850(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 2, 2, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, 0xFF);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) with colour (r, g, b, a).
extern "C" void fn_80097FF0(int r, int g, int b, int a, int texArg);
void fn_80097FF0(int r, int g, int b, int a, int texArg) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115850(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009C4A4(0, r, g, b, a);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) with the alpha clamped to 0..1.
extern "C" void fn_800980F8(int texArg, float alpha);
void fn_800980F8(int texArg, float alpha) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (alpha > 1.0f) {
            alpha = 1.0f;
        } else if (alpha < 0.0f) {
            alpha = 0.0f;
        }
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxSetCopyFilter(0);
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115850(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009C4A4(0, 0xFF, 0xFF, 0xFF, (u8)(255.0f * alpha));
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// fn_80095E28's two passes over the whole screen: takes (255 - r, g, b) away and adds it back with a logic-op blend.
void fn_80098244(int r, int g, int b) {
    if (lbl_804D4154 == 0) {
        GXColor black = {0, 0, 0, 0};
        GXColor inverse = {0, 0, 0, 255};
        inverse.r = 255 - r;
        inverse.g = 255 - g;
        inverse.b = 255 - b;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GXSetTevKColor(GX_KCOLOR0, black);
        GfxSetBlendMode(2, 1, 1, 10);
        DrawScreenQuad(0);

        GXSetTevKColor(GX_KCOLOR0, inverse);
        GfxSetBlendMode(3, 1, 1, 3);
        DrawScreenQuad(0);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws colour (r, g, b) over the whole screen with blend type 1 (source and destination factors 1).
extern "C" void fn_800983FC(u8 r, u8 g, u8 b);
void fn_800983FC(u8 r, u8 g, u8 b) {
    if (lbl_804D4154 == 0) {
        GXColor c = {255, 0, 0, 0};
        c.r = r;
        c.g = g;
        c.b = b;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, c);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(1, 1, 1, 3);
        DrawScreenQuad(0);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// The same with blend type 3.
extern "C" void fn_8009851C(u8 r, u8 g, u8 b);
void fn_8009851C(u8 r, u8 g, u8 b) {
    if (lbl_804D4154 == 0) {
        GXColor c = {0, 0, 0, 255};
        c.r = r;
        c.g = g;
        c.b = b;
        GfxSetVtxDesc(5);
        GfxSetMaterial(0);
        GXSetTevKColor(GX_KCOLOR0, c);
        fn_8010CF00();
        fn_80008D10();
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetAlphaUpdate(GX_TRUE);
        GXSetColorUpdate(GX_TRUE);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSetBlendMode(3, 1, 1, 3);
        DrawScreenQuad(0);
        fn_8000FF7C();
        fn_800097F0();
    }
}
// Draws texture texArg (or a frame-buffer copy) through fn_8009925C three times, each pass 5 time units behind.
extern "C" void fn_8009863C(int texArg, float time, float scale);
void fn_8009863C(int texArg, float time, float scale) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009925C(0xFF, time, scale);
            fn_8009925C(0x80, time - 5.0f, scale);
            fn_8009925C(0x40, time - 10.0f, scale);
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) through fn_8009ADC8 with point filtering.
extern "C" void fn_8009877C(const Vec3* offset, int texArg, float time, float strength);
void fn_8009877C(const Vec3* offset, int texArg, float time, float strength) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_NONE);
            GfxSetBlendMode(1, 4, 5, 3);
            GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
            GfxLoadTexObj(tex, 0);
            fn_8009ADC8(offset, time, strength);
            fn_8000FF7C();
            fn_800097F0();
            GfxSetCullMode(GX_CULL_FRONT);
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) through fn_8009B940 at time t.
extern "C" void fn_800988A8(int texArg, float t);
void fn_800988A8(int texArg, float t) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxSetCopyFilter(0);
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_NONE);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);
            fn_8009B940(t);
            fn_8000FF7C();
            fn_800097F0();
            GfxSetCullMode(GX_CULL_FRONT);
        }
    }
}
// Draws the frame-buffer copy (or the texture at source) over the screen, its right and lower copies shifted by
// (dx, dy) pixels, through the two-texture-coordinate TEV setup.
extern "C" void fn_800989AC(int source, float dx, float dy);
void fn_800989AC(int source, float dx, float dy) {
    if (lbl_804D4154 == 0) {
        GXTexObj* tex;
        if (source != 0) {
            tex = (GXTexObj*)source;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            float du = dx / lbl_804D2568;
            float dv = dy / lbl_804D256C;
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevSetupTwoTexGens();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 1, 0, 3);
            GXInitTexObjFilter(tex, GX_LINEAR, GX_LINEAR);
            GfxLoadTexObj(tex, 0);

            float x0 = 0.0f;
            float y0 = 0.0f;
            float x1 = 1.0f;
            float y1 = 1.0f;
            GXBegin(GX_QUADS, GX_VTXFMT2, 4);
            GXPosition3f32(x0, y0, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(lbl_804D2A58 * (x0 + du) + lbl_804D4728, lbl_804D2A5C * (y0 + dv) + lbl_804D472C);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(x0, y1, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(lbl_804D2A58 * (x0 + du) + lbl_804D4728, lbl_804D2A5C * (y1 - dv) + lbl_804D472C);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(x1, y1, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(lbl_804D2A58 * (x1 - du) + lbl_804D4728, lbl_804D2A5C * (y1 - dv) + lbl_804D472C);
            GXTexCoord2f32(0.0f, 0.0f);
            GXPosition3f32(x1, y0, 0.0f);
            GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);
            GXTexCoord2f32(lbl_804D2A58 * (x1 - du) + lbl_804D4728, lbl_804D2A5C * (y0 + dv) + lbl_804D472C);
            GXTexCoord2f32(0.0f, 0.0f);
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) over itself in steps along the screen direction (x, y): one quad per
// pixel of length, each a little further out in texture coordinates.
extern "C" void fn_80098C2C(int x, int y, int texArg);
void fn_80098C2C(int x, int y, int texArg) {
    GXTexObj* tex;
    if (lbl_804D4154 == 0) {
        int len2 = x * x + y * y;
        int n;
        if (len2 <= 0) {
            n = 0;
        } else {
            n = (int)(float)sqrt((double)len2);
        }
        float length = n;
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);

            float dx = x / length;
            float dy = y / length;
            int half = (int)length / 2;
            for (float i = 0.0f; i < length; i += 1.0f) {
                float px = dx * i;
                float py = dy * i;
                MeshVertex verts[4] = {
                    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0xFF, 0xFF, 0xFF, 0x3F},
                    {0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0xFF, 0xFF, 0xFF, 0x3F},
                    {1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0xFF, 0xFF, 0xFF, 0x3F},
                    {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0xFF, 0xFF, 0xFF, 0x3F},
                };
                MeshPrim prims[2] = {{-2, 0, {0, 0, 0}}, {-2, 0, {0, 0, 0}}};
                Mesh mesh = {0, verts, prims, 4, 2};
                float ox = px * (1.0f / 512.0f);
                float oy = py * (1.0f / 448.0f);
                verts[0].v = verts[3].v = lbl_804D472C;
                verts[1].v = verts[2].v = lbl_804D2A54;
                verts[0].u = verts[1].u = lbl_804D4728;
                verts[2].u = verts[3].u = lbl_804D2A50;
                prims[0].idx[0] = 0;
                prims[0].idx[1] = 1;
                prims[0].idx[2] = 3;
                prims[1].idx[0] = 3;
                prims[1].idx[1] = 1;
                prims[1].idx[2] = 2;
                verts[0].x = verts[1].x = ox;
                verts[2].x = verts[3].x = 1.0f + ox;
                verts[0].y = verts[3].y = oy;
                verts[1].y = verts[2].y = 1.0f + oy;
                verts[0].a = verts[1].a = verts[2].a = verts[3].a = 0xFF / half;
                MeshDraw(&mesh);
            }
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}
// Draws texture texArg (or a frame-buffer copy) count times, each pass shrunk by another 1/128 from every edge and
// fainter.
extern "C" void fn_80098FB4(int count, int texArg);
void fn_80098FB4(int count, int texArg) {
    if (lbl_804D4154 == 0) {
        static float sStep = 1.0f / 128.0f;
        GXTexObj* tex;
        if (texArg != 0) {
            tex = (GXTexObj*)texArg;
        } else {
            GfxFbCommit();
            tex = (GXTexObj*)fn_80115A34(0, 1, 0);
        }
        if (tex != 0) {
            GfxSetVtxDesc(2);
            fn_80008D10();
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetColorUpdate(GX_TRUE);
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
            GfxSetCullMode(GX_CULL_FRONT);
            GfxSetBlendMode(1, 4, 5, 3);
            GfxLoadTexObj(tex, 0);

            float inset = sStep;
            for (int i = count; i > 0; i--) {
                MeshVertex verts[4] = {
                    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0xFF, 0xFF, 0xFF, 0x7F},
                    {0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0xFF, 0xFF, 0xFF, 0x7F},
                    {1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0xFF, 0xFF, 0xFF, 0x7F},
                    {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0xFF, 0xFF, 0xFF, 0x7F},
                };
                MeshPrim prims[2] = {{-2, 0, {0, 0, 0}}, {-2, 0, {0, 0, 0}}};
                Mesh mesh = {0, verts, prims, 4, 2};
                prims[0].idx[0] = 0;
                prims[0].idx[1] = 1;
                prims[0].idx[2] = 2;
                prims[1].idx[0] = 2;
                prims[1].idx[1] = 3;
                prims[1].idx[2] = 0;
                float u0 = inset * lbl_804D2A58 + lbl_804D4728;
                float u1 = (1.0f - inset) * lbl_804D2A58 + lbl_804D4728;
                float v0 = inset * lbl_804D2A5C + lbl_804D472C;
                float v1 = (1.0f - inset) * lbl_804D2A5C + lbl_804D472C;
                verts[0].u = verts[1].u = u0;
                verts[2].u = verts[3].u = u1;
                verts[0].v = verts[3].v = v0;
                verts[1].v = verts[2].v = v1;
                verts[0].a = verts[1].a = verts[2].a = verts[3].a = 0x7F / (count - i + 1);
                MeshDraw(&mesh);
                inset += sStep;
            }
            fn_8000FF7C();
            fn_800097F0();
        }
    }
}

// Stores a rectangle (x0, y0, x1, y1) as origin and size.
void AnimSetRect(float x0, float y0, float x1, float y1) {
    lbl_804D4728 = x0;
    lbl_804D472C = y0;
    lbl_804D2A50 = x1;
    lbl_804D2A54 = y1;
    lbl_804D2A58 = x1 - x0;
    lbl_804D2A5C = y1 - y0;
}

// One-dimensional Perlin noise (integer hash, smoothing, cosine interpolation, octaves). Inlined helpers: the hash
// appears six times and the whole chain twice in fn_8009925C.
static inline float NoiseHash(int x) {
    x = (x << 13) ^ x;
    return 1.0f - ((x * (x * x * 15731 + 789221) + 1376312589) & 0x7FFFFFFF) / 1073741824.0f;
}

static inline float NoiseSmooth(int x) {
    float center = NoiseHash(x);
    float left = NoiseHash(x - 1);
    float right = NoiseHash(x + 1);
    return center * 0.5f + left * 0.25f + right * 0.25f;
}

static inline float NoiseInterpolate(float a, float b, float t) {
    float c = (float)cos(t * 3.1415927f);
    float f = (1.0f - c) * 0.5f;
    return a * (1.0f - f) + b * f;
}

static inline float NoiseAt(float x) {
    int i = (int)x;
    float t = x - i;
    float a = NoiseSmooth(i);
    float b = NoiseSmooth(i + 1);
    return NoiseInterpolate(a, b, t);
}

static inline float PerlinNoise(float x, float persistence, int octaves) {
    float amplitude, frequency;
    float total = 0.0f;
    for (int i = 0; i < octaves; i++) {
        frequency = pow(2.0, (float)i);
        amplitude = pow(persistence, (float)i);
        total += NoiseAt(x * frequency) * amplitude;
    }
    return total;
}

// Draws the current texture over the whole screen as a grid displaced by noise that changes with time.
void fn_8009925C(int alpha, float time, float strength) {
    MeshVertex verts[GRID_VERTS];
    MeshPrim prims[GRID_PRIMS];
    Mesh mesh = {0, verts, prims, GRID_VERTS, GRID_PRIMS};
    float t = 0.007f * time;
    int x, y;
    int n = 0;
    for (y = 0; y < GRID_POINTS; y++) {
        for (x = 0; x < GRID_POINTS; x++) {
            float fx = (float)x / GRID_CELLS;
            float fy = (float)y / GRID_CELLS;
            verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
            verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
            verts[n].x = strength * PerlinNoise(1000.0f * fy + t, 0.5f, 1) + fx;
            verts[n].y = strength * PerlinNoise(1000.0f * fx + t, 0.5f, 1) + fy;
            verts[n].z = 0.0f;
            verts[n].r = 255;
            verts[n].g = 255;
            verts[n].b = 255;
            verts[n].a = alpha;
            n++;
        }
    }
    n = 0;
    for (y = 0; y < GRID_CELLS; y++) {
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = y * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + GRID_POINTS;
            prims[n].idx[2] = prims[n].idx[0] + 1;
            n++;
        }
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = (y + 1) * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + 1;
            prims[n].idx[2] = prims[n].idx[1] - GRID_POINTS;
            n++;
        }
    }
    MeshDraw(&mesh);
}
// Draws the outline of the screen as four lines in colour (r, g, b, alpha).
void fn_80099D74(int r, int g, int b, int alpha) {
    MeshVertex verts[4];
    MeshPrim prims[4];
    Mesh mesh = {0, verts, prims, 4, 4};
    GfxSetBlendColor(r, g, b, alpha, -3);
    GfxSetFlag1(1);

    verts[0].u = 0.0f;
    verts[0].v = 0.0f;
    verts[0].x = 0.0f;
    verts[0].y = 1.0f;
    verts[0].z = 0.0f;
    verts[0].r = r;
    verts[0].g = g;
    verts[0].b = b;
    verts[0].a = alpha;
    verts[1].u = 1.0f;
    verts[1].v = 0.0f;
    verts[1].x = 1.0f;
    verts[1].y = 1.0f;
    verts[1].z = 0.0f;
    verts[1].r = r;
    verts[1].g = g;
    verts[1].b = b;
    verts[1].a = alpha;
    verts[2].u = 1.0f;
    verts[2].v = 1.0f;
    verts[2].x = 1.0f;
    verts[2].y = 0.0f;
    verts[2].z = 0.0f;
    verts[2].r = r;
    verts[2].g = g;
    verts[2].b = b;
    verts[2].a = alpha;
    verts[3].u = 0.0f;
    verts[3].v = 1.0f;
    verts[3].x = 0.0f;
    verts[3].y = 0.0f;
    verts[3].z = 0.0f;
    verts[3].r = r;
    verts[3].g = g;
    verts[3].b = b;
    verts[3].a = alpha;

    prims[0].material = -3;
    prims[0].type = 3;
    prims[0].range.start = 0;
    prims[0].range.count = 1;
    prims[1].material = -3;
    prims[1].type = 3;
    prims[1].range.start = 1;
    prims[1].range.count = 2;
    prims[2].material = -3;
    prims[2].type = 3;
    prims[2].range.start = 2;
    prims[2].range.count = 3;
    prims[3].material = -3;
    prims[3].type = 3;
    prims[3].range.start = 3;
    prims[3].range.count = 0;

    MeshDraw(&mesh);
    fn_80009E10();
    GfxSetFlag1(0);
}
// Draws the current texture over the whole screen as a grid with a travelling sine wave; mode advances the wave
// and pulses the vertical stretch, t scales the sideways displacement.
void fn_80099F18(int mode, float t) {
    MeshVertex verts[GRID_VERTS];
    MeshPrim prims[GRID_PRIMS];
    Mesh mesh = {0, verts, prims, GRID_VERTS, GRID_PRIMS};
    int x, y, n;
    int angle = mode * 360;
    float stretch = 0.001 * fn_800A1394(angle / 750.0f) + 0.001;
    t *= 0.08f;

    n = 0;
    for (y = 0; y < GRID_POINTS; y++) {
        for (x = 0; x < GRID_POINTS; x++) {
            float fx = (float)x / GRID_CELLS;
            float fy = (float)y / GRID_CELLS;
            float s = fn_800A1394(720.0f * fy + angle / 250.0f);
            verts[n].u = t * s + (fx * lbl_804D2A58 + lbl_804D4728);
            verts[n].v = (fy - 0.5f) * stretch + (fy * lbl_804D2A5C + lbl_804D472C);
            verts[n].x = fx;
            verts[n].y = fy;
            verts[n].z = 0.0f;
            verts[n].r = 255;
            verts[n].g = 255;
            verts[n].b = 255;
            verts[n].a = 255;
            n++;
        }
    }
    n = 0;
    for (y = 0; y < GRID_CELLS; y++) {
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = y * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + GRID_POINTS;
            prims[n].idx[2] = prims[n].idx[0] + 1;
            n++;
        }
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = (y + 1) * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + 1;
            prims[n].idx[2] = prims[n].idx[1] - GRID_POINTS;
            n++;
        }
    }
    MeshDraw(&mesh);
}
// The game's MSL sqrtf (inline in its math.h), as in ode/matrix.cpp.
static inline int FpClassifyf(float x) {
    switch (*(unsigned long*)&x & 0x7F800000U) {
    case 0x7F800000U:
        if (*(unsigned long*)&x & 0x007FFFFFU) {
            return 1;
        }
        return 2;
    case 0:
        if (*(unsigned long*)&x & 0x007FFFFFU) {
            return 5;
        }
        return 3;
    default:
        return 4;
    }
}

static inline float Sqrtf(float x) {
    static const double _half = 0.5;
    static const double _three = 3.0;

    if (x > 0.0f) {
        double dmag = (double)x;
        double guess = __frsqrte(dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        guess = _half * guess * (_three - guess * guess * dmag);
        return (float)(dmag * guess);
    } else if (x < 0.0) {
        return *(float*)__float_nan;
    } else if (FpClassifyf(x) == 1) {
        return *(float*)__float_nan;
    }
    return x;
}

// The smaller value. Inlined: retail loads the 255.0f before the converted alpha and evaluates the product once.
static inline float Minf(float a, float b) {
    return a < b ? a : b;
}

// Draws the current texture over the whole screen as a slowly waving grid, tinted (192, 210, 255) and fading out
// towards the middle. scale: size of the texture area.
extern "C" void fn_8009A580(u8 alpha, float time, float scale);
void fn_8009A580(u8 alpha, float time, float scale) {
    MeshVertex verts[GRID_VERTS];
    MeshPrim prims[GRID_PRIMS];
    Mesh mesh = {0, verts, prims, GRID_VERTS, GRID_PRIMS};
    int n;
    int x, y;
    for (y = 0; y < GRID_POINTS; y++) {
        for (x = 0; x < GRID_POINTS; x++) {
            float fx = (float)x / GRID_CELLS;
            float fy = (float)y / GRID_CELLS;
            float dx = 0.5f * ((8.5f - x) / GRID_POINTS);
            float dy = 0.5f * ((8.5f - y) / GRID_POINTS);
            float dist = Sqrtf(dx * dx + dy * dy);
            float fade;
            n = y * GRID_POINTS + x;
            verts[n].u = scale * fx + 0.25f * (float)sin(fy + time) / GRID_CELLS;
            verts[n].v = 0.05 * time * scale + (0.25f * (float)cos(fx + time) / GRID_CELLS + fy);
            verts[n].x = fx;
            verts[n].y = fy;
            verts[n].z = 0.0f;
            fade = (float)sin(1.5707964f * dist);
            verts[n].r = 192;
            verts[n].g = 210;
            verts[n].b = 255;
            verts[n].a = Minf(255.0f, fade * alpha);
        }
    }
    n = 0;
    for (y = 0; y < GRID_CELLS; y++) {
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = y * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + GRID_POINTS;
            prims[n].idx[2] = prims[n].idx[0] + 1;
            n++;
        }
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = (y + 1) * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + 1;
            prims[n].idx[2] = prims[n].idx[1] - GRID_POINTS;
            n++;
        }
    }
    MeshDraw(&mesh);
}
static inline float Absf(float x) {
    return x < 0.0f ? -x : x;
}

// Draws the current texture over the whole screen as a grid with a wave running through it (time, strength), pulled
// by offset (x, y) and zoomed by offset z. The edge of the grid stays in place.
void fn_8009ADC8(const Vec3* offset, float time, float strength) {
    MeshVertex verts[GRID_VERTS];
    MeshPrim prims[GRID_PRIMS];
    Mesh mesh = {0, verts, prims, GRID_VERTS, GRID_PRIMS};
    int n;
    int x, y;
    float phase;
    strength *= 0.025f;
    phase = 6.2831855f * time;
    for (y = 1; y < GRID_CELLS; y++) {
        for (x = 1; x < GRID_CELLS; x++) {
            float fx = (float)x / GRID_CELLS;
            float fy = (float)y / GRID_CELLS;
            float dx = 0.5f * ((8.5f - x) / GRID_POINTS);
            float dy = 0.5f * ((8.5f - y) / GRID_POINTS);
            float dist = Sqrtf(dx * dx + dy * dy);
            float wave = (float)sin(phase + (2.0f * fx + 4.0f * fy));
            float zoom = 4.0f * offset->z * (0.45f - dist) + strength * wave;
            float sx = (float)sin(fx + phase);
            float ox = dx * (strength * sx) - zoom * dx + offset->x * (0.25f - Absf(dx));
            float sy = (float)sin(fy + phase);
            float oy = zoom * dy + dy * (strength * sy) + offset->y * (0.25f - Absf(dy));
            n = y * GRID_POINTS + x;
            verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
            verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
            verts[n].x = fx + ox;
            verts[n].y = fy - oy;
            verts[n].z = 0.0f;
            verts[n].r = 255;
            verts[n].g = 255;
            verts[n].b = 255;
            verts[n].a = 255;
        }
    }
    for (y = 0; y < GRID_POINTS; y++) {
        float fx = 0.0f;
        float fy = (float)y / GRID_CELLS;
        n = y * GRID_POINTS;
        verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
        verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
        verts[n].x = fx;
        verts[n].y = fy;
        verts[n].z = 0.0f;
        verts[n].r = verts[GRID_POINTS + 1].r;
        verts[n].g = verts[GRID_POINTS + 1].g;
        verts[n].b = verts[GRID_POINTS + 1].b;
        verts[n].a = verts[GRID_POINTS + 1].a;
    }
    for (y = 0; y < GRID_POINTS; y++) {
        float fx = 1.0f;
        float fy = (float)y / GRID_CELLS;
        n = y * GRID_POINTS + GRID_CELLS;
        verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
        verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
        verts[n].x = fx;
        verts[n].y = fy;
        verts[n].z = 0.0f;
        verts[n].r = verts[GRID_POINTS + 1].r;
        verts[n].g = verts[GRID_POINTS + 1].g;
        verts[n].b = verts[GRID_POINTS + 1].b;
        verts[n].a = verts[GRID_POINTS + 1].a;
    }
    for (x = 1; x < GRID_CELLS; x++) {
        float fx = (float)x / GRID_CELLS;
        float fy = 0.0f;
        verts[x].u = fx * lbl_804D2A58 + lbl_804D4728;
        verts[x].v = fy * lbl_804D2A5C + lbl_804D472C;
        verts[x].x = fx;
        verts[x].y = fy;
        verts[x].z = 0.0f;
        verts[x].r = verts[GRID_POINTS + 1].r;
        verts[x].g = verts[GRID_POINTS + 1].g;
        verts[x].b = verts[GRID_POINTS + 1].b;
        verts[x].a = verts[GRID_POINTS + 1].a;
    }
    for (x = 1; x < GRID_CELLS; x++) {
        float fx = (float)x / GRID_CELLS;
        float fy = 1.0f;
        n = GRID_CELLS * GRID_POINTS + x;
        verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
        verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
        verts[n].x = fx;
        verts[n].y = fy;
        verts[n].z = 0.0f;
        verts[n].r = verts[GRID_POINTS + 1].r;
        verts[n].g = verts[GRID_POINTS + 1].g;
        verts[n].b = verts[GRID_POINTS + 1].b;
        verts[n].a = verts[GRID_POINTS + 1].a;
    }
    n = 0;
    for (y = 0; y < GRID_CELLS; y++) {
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = y * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + GRID_POINTS;
            prims[n].idx[2] = prims[n].idx[0] + 1;
            n++;
        }
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = (y + 1) * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + 1;
            prims[n].idx[2] = prims[n].idx[1] - GRID_POINTS;
            n++;
        }
    }
    MeshDraw(&mesh);
}
// Draws the current texture over the whole screen as a grid bulged by t; when t is negative the grid shrinks away
// from the screen edges and the gaps are filled with black.
void fn_8009B940(float t) {
    MeshVertex verts[GRID_VERTS];
    MeshPrim prims[GRID_PRIMS];
    Mesh mesh = {0, verts, prims, GRID_VERTS, GRID_PRIMS};
    Mesh border = {0, verts, prims, GRID_VERTS, 0};
    int x, y;
    int n = 0;
    for (y = 0; y < GRID_POINTS; y++) {
        for (x = 0; x < GRID_POINTS; x++) {
            float fx = (float)x / GRID_CELLS;
            float fy = (float)y / GRID_CELLS;
            verts[n].u = fx * lbl_804D2A58 + lbl_804D4728;
            verts[n].v = fy * lbl_804D2A5C + lbl_804D472C;
            float waveX = (float)sin(3.1415f * fy);
            verts[n].x = fx - (8.5f - x) * (t * waveX) / GRID_POINTS / 2.0f;
            float waveY = (float)sin(3.1415f * fx);
            verts[n].y = fy - (8.5f - y) * (t * waveY) / GRID_POINTS / 2.0f;
            verts[n].z = 0.0f;
            verts[n].r = 255;
            verts[n].g = 255;
            verts[n].b = 255;
            verts[n].a = 255;
            n++;
        }
    }
    n = 0;
    for (y = 0; y < GRID_CELLS; y++) {
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = y * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + GRID_POINTS;
            prims[n].idx[2] = prims[n].idx[0] + 1;
            n++;
        }
        for (x = 0; x < GRID_CELLS; x++) {
            prims[n].material = 0;
            prims[n].type = 0;
            prims[n].idx[0] = (y + 1) * GRID_POINTS + x;
            prims[n].idx[1] = prims[n].idx[0] + 1;
            prims[n].idx[2] = prims[n].idx[1] - GRID_POINTS;
            n++;
        }
    }
    MeshDraw(&mesh);
    if (t < 0.0f) {
        for (n = 0; n < GRID_VERTS; n++) {
            verts[n].b = 0;
            verts[n].g = 0;
            verts[n].r = 0;
            verts[n].a = 255;
        }
        n = 0;
        for (x = 1; x < GRID_CELLS; x++) {
            prims[n].idx[0] = 0;
            prims[n].idx[1] = x;
            prims[n].idx[2] = x + 1;
            n++;
        }
        for (x = 1; x < GRID_CELLS; x++) {
            prims[n].idx[0] = GRID_CELLS * GRID_POINTS;
            prims[n].idx[1] = x + prims[n].idx[0] + 1;
            prims[n].idx[2] = x + prims[n].idx[0];
            n++;
        }
        for (y = 1; y < GRID_CELLS; y++) {
            prims[n].idx[0] = 0;
            prims[n].idx[1] = y * GRID_POINTS + GRID_POINTS;
            prims[n].idx[2] = y * GRID_POINTS;
            n++;
        }
        for (y = 1; y < GRID_CELLS; y++) {
            prims[n].idx[0] = GRID_CELLS;
            prims[n].idx[1] = y * GRID_POINTS + GRID_CELLS;
            prims[n].idx[2] = prims[n].idx[1] + GRID_POINTS;
            n++;
        }
        border.numPrims = n;
        MeshDraw(&border);
    }
}
void fn_8009C4A4(const ScreenRect* rect, int r, int g, int b, int a) {
    float x0 = 0.0f;
    float x1 = 1.0f;
    float y0 = 0.0f;
    float y1 = 1.0f;
    if (rect != 0) {
        x0 = rect->x0 * lbl_804D4730;
        x1 = rect->x1 * lbl_804D4730;
        y0 = rect->y0 * lbl_804D4734;
        y1 = rect->y1 * lbl_804D4734;
    }
    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
    GXPosition3f32(x0, y0, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(lbl_804D4728, lbl_804D472C);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x0, y1, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(lbl_804D4728, lbl_804D2A54);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(lbl_804D2A50, lbl_804D2A54);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y0, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(lbl_804D2A50, lbl_804D472C);
    GXTexCoord2f32(0.0f, 0.0f);
}
// Static initialisers (__sinit_u_80093BF0_cpp, the .ctors entry): reciprocal screen size and aspect ratio.
float lbl_804D4730 = 1.0f / lbl_804D2568;
float lbl_804D4734 = 1.0f / lbl_804D256C;
float lbl_804D4738 = (float)lbl_804D2568 / lbl_804D256C;
