// CubeTev.cpp: TEV (texture environment) setups for full-screen effects and cube/sprite drawing
// (0x80104134-0x80112308). Each setup function resets the GX state with a handful of texture
// coordinate generators, TEV stages and register writes that the SDK helpers would have issued.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/gx.h>
#include <dolphin/mtx.h>

// The game's view of the GX library state (only the TEV words and the "BP sent" flag are touched).
struct GxState {
    u16 unk0;
    u16 bpSentNot;     // 0x02
    u8 unk4[0x130 - 4];
    u32 tevc[16];      // 0x130
    u32 teva[16];      // 0x170
};
extern GxState* __GXData;

// Writes one raster (BP) register to the graphics FIFO.
static inline void BpWrite(u32 value) {
    GXWGFifo.u8 = 0x61;
    GXWGFifo.u32 = value;
}

// Shared TEV bookkeeping that every setup function clears first (3 words per cached texture slot).
struct TevSlot {
    int kind;    // 0 none, 1 scale matrix, 2 translate matrix
    float x;
    float y;
};
static TevSlot gTevSlots[8];   // 0x8045E800
extern int gTevPrevA;          // 0x804D2DC4
extern int gTevPrevB;          // 0x804D2DC8
static Mtx gTevBaseMtx;        // 0x8045E860
static GXTexObj gTevTexObjsLo[3];   // 0x8045E890 (fn_8010F110 initialises [0], fn_8010D258 loads [0] and [2])
static GXTexObj gTevTexObjs[5];   // 0x8045E8F0 (texture objects set up by the effect code)
extern "C" float fn_80008C70(void);

extern "C" void fn_8000FF7C(void);
extern "C" void fn_80008C78(Mtx m);   // fetches the current camera matrix
extern "C" void* MemAlloc(int size, const char* file, int line);
extern "C" void MemFree(void* p, const char* file, int line);
extern int gTevForcedLevel;   // 0x804D2DB8
extern int gTevLevel;         // 0x804D2DBC
extern int gTevResetKey;      // 0x804D4C24
extern void* gTevBufA;   // 0x804D4C28
extern void* gTevBufB;   // 0x804D4C2C
extern void* gTevBufC;   // 0x804D4C30
extern void* gTevBufD;   // 0x804D4C34
extern void* gTevBufE;   // 0x804D4C38
extern void* gTevBufF;   // 0x804D4C3C
extern void* gTevBufG;   // 0x804D4C40
extern void* gTevBufH;   // 0x804D4C44
extern Mtx gTevSkyMtx;        // 0x8039EC50
extern "C" float fn_800A1394(float x);   // sine of a scaled angle
extern "C" float fn_800A1418(float x);   // cosine of a scaled angle
void GfxSetChannelEnables(int a, int b, int* c);   // 0x80112374

static inline void TevOrder(int stage, int coord, int map, int color) {
    GXSetTevOrder((GXTevStageID)stage, (GXTexCoordID)coord, (GXTexMapID)map, (GXChannelID)color);
}

static inline void TexGen(int dst, int func, int src, int mtx, int norm, int post) {
    GXSetTexCoordGen2((GXTexCoordID)dst, (GXTexGenType)func, (GXTexGenSrc)src, mtx, (GXBool)norm, post);
}

static inline void TevStateReset() {
    gTevPrevA = -1;
    gTevPrevB = -2;
    gTevSlots[0].kind = 0;
    gTevSlots[1].kind = 0;
    gTevSlots[2].kind = 0;
    gTevSlots[3].kind = 0;
    gTevSlots[4].kind = 0;
    gTevSlots[5].kind = 0;
    gTevSlots[6].kind = 0;
    gTevSlots[7].kind = 0;
    PSMTXIdentity(gTevBaseMtx);
    fn_8000FF7C();
}

// Starts a stage: selects its register block and clears the "BP sent" flag.
static inline void TevStageSelect(int stage) {
    BpWrite((0x10 + stage) << 24);
    __GXData->bpSentNot = 0;
}

// Writes a TEV color-env/alpha-env pair of constant bits for a stage (the SDK's In/Op words, packed).
static inline void TevStageWords(int stage, u32 colorBits, u32 alphaBits) {
    int s2 = stage * 2;
    u32 c = ((0xC0 + s2) << 24) | colorBits;
    u32 a = ((0xC1 + s2) << 24) | alphaBits;
    BpWrite(c);
    GxState* g = __GXData;
    g->tevc[stage] = c;
    g->bpSentNot = 0;
    BpWrite(a);
    g = __GXData;
    g->teva[stage] = a;
    g->bpSentNot = 0;
}

// 0x80104134 n stages, each texture coordinate generated from a position matrix.
extern "C" void fn_80104134(int n) {   // called from other units, keeps its placeholder name
    int i;
    int mtx;
    int stage;
    GXSetNumTevStages(n);
    GXSetNumTexGens(n);
    mtx = 0x1E;
    for (i = 0; i < n; i++) {
        TexGen(i, 0, 0, mtx, 0, 0x7D);
        mtx += 3;
    }
    TevStageSelect(0);
    stage = 0;
    TevOrder(0, 0, 0, 0xFF);
    TevStageWords(stage, 0x88FFF, 0x89FF0);
    for (i = 1; i < n; i++) {
        stage++;
        TevStageSelect(stage);
        TevOrder(stage, i, i, 0xFF);
        TevStageWords(stage, 0x8F08F, 0x8E270);
    }
}

// 0x801042F4 animated warp: two scaled/rotated texture matrices driven by a 10-bit phase.
void CubeTevSetupWarp(u32 phase) {
    Mtx scale;
    Mtx rot;
    Mtx m;
    float ang;
    float a2;
    float sy;
    float sx;
    TevStateReset();
    GXSetNumTevStages(3);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    ang = 360.0f * ((float)(int)(phase & 0x3FF) / 1023.0f);
    a2 = 2.0f * ang;
    sx = fn_800A1394(3.0f * ang);
    sy = 0.15f * sx + 0.75f;
    sx = fn_800A1394(a2);
    PSMTXScale(scale, 0.15f * sx + 0.75f, sy, 1.0f);
    PSMTXTrans(m, -0.5f, -0.5f, 0.0f);
    PSMTXRotRad(rot, 'z', 0.017453292f * ang);
    PSMTXConcat(rot, m, m);
    PSMTXConcat(scale, m, m);
    PSMTXTransApply(m, m, 0.5f, 0.5f, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    sx = fn_800A1394(a2);
    sy = 0.15f * sx + 0.75f;
    sx = fn_800A1394(4.0f * ang);
    PSMTXScale(scale, 0.15f * sx + 0.75f, sy, 1.0f);
    PSMTXTrans(m, -0.5f, -0.5f, 0.0f);
    PSMTXRotRad(rot, 'z', 0.017453292f * -ang);
    PSMTXConcat(rot, m, m);
    PSMTXConcat(scale, m, m);
    PSMTXTransApply(m, m, 0.5f, 0.5f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xFF);
    TevStageWords(0, 0x8FC8F, 0x8FA70);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xFF);
    TevStageWords(1, 0x8F08F, 0x8E270);
    TevStageSelect(2);
    TevOrder(2, 0xFF, 0xFF, 4);
    TevStageWords(2, 0x8F0AF, 0x8E2F0);
}

// 0x8010475C two scrolling texture matrices (phase in 13/12-bit fixed point).
extern "C" void fn_8010475C(u32 phase) {   // called from other units, keeps its placeholder name
    Mtx m;
    TevStateReset();
    GXSetNumTevStages(3);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, 0.5f, -((float)(int)(phase & 0xFFF) / 4095.0f), 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xFF);
    TevStageWords(0, 0x8FFFF, 0x89FF4);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xFF);
    TevStageWords(1, 0x8FFFF, 0x8E274);
    TevStageSelect(2);
    TevOrder(2, 0xFF, 0xFF, 4);
    TevStageWords(2, 0x8AFFF, 0x8E2F0);
}

// 0x80104AAC tinted four-layer wobble (seven stages): the phase drives two small texture offsets.
extern "C" void fn_80104AAC(u32 phase, u8 r, u8 g, u8 b) {   // called from other units
    Mtx m;
    float ang;
    double dy;
    double dx;
    TevStateReset();
    GXColor color = {r, g, b, 0xFF};
    GXSetTevColor(GX_TEVREG2, color);
    GXSetNumTevStages(7);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(4);
    GfxSetChannelEnables(1, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    TexGen(2, 1, 4, 0x24, 0, 0x7D);
    TexGen(3, 1, 4, 0x27, 0, 0x7D);
    ang = 360.0f * ((float)(int)(phase & 0x7FF) / 2047.0f);
    dx = (float)(0.005 * fn_800A1394(ang));
    dy = (float)(0.005 * fn_800A1418(ang));
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    dx = 0.02 + dx;
    dy = 0.02 + dy;
    PSMTXTransApply(m, m, (float)dx, (float)dy, 0.0f);
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    PSMTXTrans(m, 0.5f, (float)(int)(phase & 0x3FFF) / -16383.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    PSMTXTransApply(m, m, (float)dx, (float)dy, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xFF);
    TevStageWords(stage, 0x8FC8F, 0x8FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xFF);
    TevStageWords(stage, 0x4C8FF0, 0x48FF80);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xFF);
    TevStageWords(stage, 0x8FC8F, 0x8FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xFF);
    TevStageWords(stage, 0x8C8FF0, 0x88FF80);
    TevStageSelect(++stage);
    TevOrder(stage, 0xFF, 0xFF, 0xFF);
    TevStageWords(stage, 0x0C2FF4, 0x183FA0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xFF, 0xFF, 0xFF);
    TevStageWords(stage, 0x086FF0, 0x08FF80);
    TevStageSelect(++stage);
    TevOrder(stage, 0xFF, 0xFF, 4);
    TevStageWords(stage, 0x8F0AF, 0x8E2F0);
}

// 0x80105188 rotating texture matrix for the stage-0 coordinates.
extern "C" void fn_80105188(float angle) {   // called from other units
    Mtx m;
    Mtx rot;
    TevStateReset();
    PSMTXTrans(m, -0.5f, -0.5f, 0.0f);
    PSMTXRotRad(rot, 'z', 0.017453292f * angle);
    PSMTXConcat(rot, m, m);
    PSMTXTransApply(m, m, 0.5f, 0.5f, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
}

// 0x80105260 four swirling texture matrices driven by a 15-bit phase.
extern "C" void fn_80105260(u32 phase) {   // called from other units
    Mtx m;
    float t;
    TevStateReset();
    GXSetNumTevStages(5);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(4);
    GfxSetChannelEnables(1, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    TexGen(2, 1, 4, 0x24, 0, 0x7D);
    TexGen(3, 1, 4, 0x27, 0, 0x7D);
    t = (float)(int)(phase & 0x7FFF) / 32767.0f;
    PSMTXRotRad(m, 'z', 0.017453292f * (360.0f * t));
    PSMTXTransApply(m, m, 0.0f, -t, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXRotRad(m, 'z', 0.017453292f * (-360.0f * t));
    PSMTXTransApply(m, m, 0.5f, t, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    PSMTXTrans(m, 0.5f, t, 0.0f);
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    PSMTXTrans(m, t, 0.5f, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08FC8F, 0x08FA70);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xff);
    TevStageWords(1, 0x08F08F, 0x08E270);
    TevStageSelect(2);
    TevOrder(2, 2, 0, 0xff);
    TevStageWords(2, 0x08F08F, 0x08E270);
    TevStageSelect(3);
    TevOrder(3, 3, 0, 0xff);
    TevStageWords(3, 0x08F08F, 0x08E270);
    TevStageSelect(4);
    TevOrder(4, 0xff, 0xff, 4);
    TevStageWords(4, 0x08F0AF, 0x08E2F0);
}

// 0x8010576C seven-stage rotating/scrolling blend with a quarter-turn base matrix.
extern "C" void fn_8010576C(u32 phase) {   // called from other units
    Mtx base;
    Mtx m;
    TevStateReset();
    GXSetNumTevStages(7);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(4);
    GfxSetChannelEnables(1, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    TexGen(2, 1, 4, 0x24, 0, 0x7D);
    TexGen(3, 1, 4, 0x27, 0, 0x7D);
    PSMTXRotRad(base, 'z', -1.5707964f);
    PSMTXRotRad(m, 'z', 0.017453292f * 360.0f * ((float)(int)(phase & 0x3FFF) / 16383.0f));
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    PSMTXConcat(m, base, m);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    PSMTXConcat(m, base, m);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08FC8F, 0x08FA70);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xff);
    TevStageWords(1, 0x08F08F, 0x08E270);
    TevStageSelect(2);
    TevOrder(2, 0xff, 0xff, 4);
    TevStageWords(2, 0x48F0AF, 0x48E2F0);
    TevStageSelect(3);
    TevOrder(3, 2, 1, 0xff);
    TevStageWords(3, 0x08FC8F, 0x08FA70);
    TevStageSelect(4);
    TevOrder(4, 3, 1, 0xff);
    TevStageWords(4, 0x08F08F, 0x08E270);
    TevStageSelect(5);
    TevOrder(5, 0xff, 0xff, 4);
    TevStageWords(5, 0x08F0AF, 0x08E2F0);
    TevStageSelect(6);
    TevOrder(6, 0xff, 0xff, 0xff);
    TevStageWords(6, 0x08F0C2, 0x08E310);
}

// 0x80105D84 rotating and scrolling two-stage blend.
extern "C" void fn_80105D84(u32 phase) {   // called from other units
    Mtx m;
    TevStateReset();
    GXSetNumTevStages(3);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(1, 0, 0);
    TexGen(0, 1, 4, 0x1E, 0, 0x7D);
    TexGen(1, 1, 4, 0x21, 0, 0x7D);
    PSMTXRotRad(m, 'z', 0.017453292f * 360.0f * ((float)(int)(phase & 0x3FFF) / 16383.0f));
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08FC8F, 0x08FA70);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xff);
    TevStageWords(1, 0x08F08F, 0x08E270);
    TevStageSelect(2);
    TevOrder(2, 0xff, 0xff, 4);
    TevStageWords(2, 0x08F0AF, 0x08E2F0);
}

// 0x801060C4 indirect "heat haze" warp: a texture object distorts the second texture coordinate.
extern "C" void fn_801060C4(float strength, GXColor* color) {   // called from other units
    float ind[2][3];
    Mtx m;
    float fov;
    gTevPrevA = -1;
    gTevPrevB = -2;
    gTevSlots[0].kind = 0;
    gTevSlots[1].kind = 0;
    gTevSlots[2].kind = 0;
    gTevSlots[3].kind = 0;
    gTevSlots[4].kind = 0;
    gTevSlots[5].kind = 0;
    gTevSlots[6].kind = 0;
    gTevSlots[7].kind = 0;
    PSMTXIdentity(gTevBaseMtx);
    fn_8000FF7C();
    GXSetNumTevStages(1);
    GXSetNumIndStages(1);
    GXSetNumChans(0);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0, 0, 0);
    GXLoadTexObj(&gTevTexObjs[4], GX_TEXMAP1);
    GXSetTevColor(GX_TEVREG0, *color);
    TexGen(0, 0, 0, 0x39, 0, 0x43);
    TexGen(1, 0, 1, 0x36, 0, 0x46);
    fov = fn_80008C70();
    C_MTXLightPerspective(m, fov, 1.3333334f, 0.5f, -0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(m, 0x43, GX_MTX3x4);
    PSMTXScale(m, 1.0f, -1.0f, 1.0f);
    GXLoadTexMtxImm(m, 0x46, GX_MTX3x4);
    ind[0][1] = 0.04f * strength;
    ind[0][0] = 0.0f;
    ind[0][2] = 0.0f;
    ind[1][2] = 0.0f;
    ind[1][1] = 0.0f;
    ind[1][0] = ind[0][1];
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, ind, 1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08F82F, 0x083FF0);
}

// Six texture matrices offsetting the picture around a hexagon (x horizontally, y vertically).
static inline void TevRingMatrices(float x, float y) {
    Mtx m;
    float hx;
    float hy;
    float nx;
    PSMTXTrans(m, x, 0.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, -1.0f * x, 0.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    hx = 0.5f * x;
    hy = 0.866f * y;
    PSMTXTrans(m, hx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    nx = -0.5f * x;
    PSMTXTrans(m, nx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    hy = -0.866f * y;
    PSMTXTrans(m, hx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x2A, GX_MTX2x4);
    PSMTXTrans(m, nx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x2D, GX_MTX2x4);
}

// Seven texture coordinates sampling a hexagon around each pixel (center and six corners).
static inline void TevRingTexCoords(float x, float y) {
    TevRingMatrices(x, y);
    TexGen(0, 1, 4, 0x3C, 0, 0x7D);
    TexGen(1, 1, 4, 0x1E, 0, 0x7D);
    TexGen(2, 1, 4, 0x21, 0, 0x7D);
    TexGen(3, 1, 4, 0x24, 0, 0x7D);
    TexGen(4, 1, 4, 0x27, 0, 0x7D);
    TexGen(5, 1, 4, 0x2A, 0, 0x7D);
    TexGen(6, 1, 4, 0x2D, 0, 0x7D);
}

// 0x801062F4 hexagonal ring of seven offset samples (a spread, x horizontally and y vertically scaled).
extern "C" void fn_801062F4(float x, float y) {   // called from other units
    TevStateReset();
    GXSetNumTevStages(9);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(7);
    GfxSetChannelEnables(0, 0, 0);
    TevRingTexCoords(x, y);
    GXColor c = {0x55, 0x55, 0x55, 0x55};
    GXSetTevColor(GX_TEVREG2, c);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x00F86F, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x00F860, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x00F860, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x00F860, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage, 0x00F860, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage, 0x38F860, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x0C8FF0, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x3B0FA0, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0x08240F, 0x08DFF0);
}

// 0x80106AE0 the same seven-sample ring with thirteen stages (blends a texture with its offsets).
extern "C" void fn_80106AE0(float x, float y) {   // called from other units
    TevStateReset();
    GXSetNumTevStages(13);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(7);
    GfxSetChannelEnables(0, 0, 0);
    TevRingTexCoords(x, y);
    int stage = 0;
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage++, 0x488FFF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage++, 0x48820F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage++, 0x48820F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage++, 0x48820F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage++, 0x48820F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage++, 0x48820F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage++, 0x3B28CF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 6, 0, 4);
    TevStageWords(stage++, 0x08820F, 0x08BFF0);
}

// 0x80107514 seven-stage averaging of the hexagon samples.
extern "C" void fn_80107514(float x, float y) {   // called from other units
    TevStateReset();
    GXSetNumTevStages(7);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(7);
    GfxSetChannelEnables(0, 0, 0);
    TevRingTexCoords(x, y);
    GXColor c = {0x55, 0x55, 0x55, 0x55};
    GXSetTevColor(GX_TEVREG1, c);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x00F84F, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage, 0x38F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 4);
    TevStageWords(stage, 0x1C0FF8, 0x08BFF0);
}

// 0x80107BD8 same as the previous setup with a different final combine.
extern "C" void fn_80107BD8(float x, float y) {   // called from other units
    TevStateReset();
    GXSetNumTevStages(7);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(7);
    GfxSetChannelEnables(0, 0, 0);
    TevRingTexCoords(x, y);
    GXColor c = {0x55, 0x55, 0x55, 0x55};
    GXSetTevColor(GX_TEVREG1, c);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x00F84F, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage, 0x38F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 4);
    TevStageWords(stage, 0x1C8FF0, 0x08BFF0);
}

// 0x8010829C indirect distortion of the main picture by a texture: two stages, one indirect stage.
extern "C" void fn_8010829C(void) {   // placeholder name kept: checked below
    float ind[2][3];
    GXColorS10 bias;
    TevStateReset();
    GXLoadTexObj(&gTevTexObjs[0], GX_TEXMAP2);
    TexGen(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    bias.r = 0;
    bias.g = 0;
    bias.b = 0;
    bias.a = 300;
    GXSetTevColorS10(GX_TEVREG2, bias);
    ind[0][0] = 0.0f;
    ind[0][1] = 0.5f;
    ind[0][2] = 0.0f;
    ind[1][0] = 0.5f;
    ind[1][1] = 0.0f;
    ind[1][2] = 0.0f;
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, ind, 1);
    GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_T, GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    TevOrder(0, 0xff, 2, 0xff);
    TevStageWords(0, 0x08FFFF, 0x0C9FB4);
    TevStageSelect(1);
    TevOrder(1, 0xff, 0, 4);
    TevStageWords(1, 0x18F8AF, 0x08BC70);
    GXSetNumTevStages(2);
    GXSetNumIndStages(1);
    GXSetNumTexGens(1);
    GXSetNumChans(1);
    GfxSetChannelEnables(0, 0, 0);
}

// 0x80108528 four-stage grey/colour combine on one texture coordinate.
extern "C" void fn_80108528(void) {   // placeholder name kept: checked below
    TevStateReset();
    GXSetNumTevStages(4);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0, 0, 0);
    TexGen(0, 1, 4, 0x3C, 0, 0x7D);
    int stage = 0;
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 4);
    TevStageWords(stage++, 0x38F8AF, 0x08BFF0);
    TevStageSelect(stage);
    TevOrder(stage, 0, 1, 4);
    TevStageWords(stage++, 0x08F8A0, 0x081FF0);
    TevStageSelect(stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage++, 0x48F000, 0x081FF0);
    TevStageSelect(stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage++, 0x58F00F, 0x081FF0);
}

// 0x8010883C indirect warp of the main picture by a second texture (one indirect stage).
extern "C" void fn_8010883C(void) {   // placeholder name kept: checked below
    float ind[2][3];
    TevStateReset();
    GXSetNumTevStages(2);
    GXSetNumIndStages(1);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0, 0, 0);
    GXLoadTexObj(&gTevTexObjs[0], GX_TEXMAP1);
    TexGen(0, 1, 0, 0x3C, 0, 0x7D);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    ind[0][0] = 0.0f;
    ind[0][1] = 0.5f;
    ind[0][2] = 0.0f;
    ind[1][0] = 0.5f;
    ind[1][1] = 0.0f;
    ind[1][2] = 0.0f;
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD0, GX_TEXMAP0);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, ind, 1);
    GXSetTevIndirect(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_T, GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    TevOrder(0, 0xff, 1, 0xff);
    TevStageWords(0, 0x08FFFF, 0x0C9FE4);
    TevStageSelect(1);
    TevOrder(1, 0xff, 0xff, 4);
    TevStageWords(1, 0x08AFFF, 0x08BC70);
}

// 0x8010C398 single textured stage, channel 0 enabled
void CubeTevOneStageTextured() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(1,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08F8AF, 0x08BFF0);
}

// 0x8010C4C0 single stage with a red-replicating swap table
void CubeTevOneStageSwapA() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08AC9F, 0x08DFF4);
}

// 0x8010C600 single stage with a red-replicating swap table (second constant set)
void CubeTevOneStageSwapB() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08AFFF, 0x3B9674);
}

// 0x8010C740 single stage with a red-replicating swap table (third constant set)
void CubeTevOneStageSwapC() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08AFFF, 0x08F2F4);
}

// 0x8010C880 two stages: texture and environment-mapped texture coordinate
extern "C" void fn_8010C880() {   // called from other units
    TevStateReset();
    GXSetNumTevStages(2);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x1e,0,0x7d);
    TexGen(1,1,5,0x1e,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08FA8F, 0x08F674);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 4);
    TevStageWords(1, 0x08FFF0, 0x08F604);
}

// 0x8010CA48 single stage with a red-replicating swap table (fourth constant set)
void CubeTevOneStageSwapD() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08F8AF, 0x08F2F4);
}

// 0x8010CB88 single stage, channel 0 enabled, modulate-like constants
void CubeTevOneStageModulate() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(1,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08A89F, 0x08BFF0);
}

// 0x8010CCB0 single stage, channel 0 enabled (alpha pass)
extern "C" void fn_8010CCB0() {   // called from other units
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(1,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x088FFA, 0x089FF0);
}

// 0x8010CDD8 single stage with no color channel
extern "C" void fn_8010CDD8() {   // called from other units
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(1,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x088FFF, 0x089FF0);
}

// 0x8010CF00 single stage using the konstant color 0 / alpha 0 with no texture
extern "C" void fn_8010CF00() {   // called from other units
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GfxSetChannelEnables(0,0,0);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    TevStageSelect(0);
    TevOrder(0, 0xff, 0xff, 4);
    TevStageWords(0, 0x08EFFF, 0x08DFF0);
}

// 0x8010D024 single stage showing only the rasterized vertex color
extern "C" void fn_8010D024() {   // called from other units
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GfxSetChannelEnables(1,0,0);
    TevStageSelect(0);
    TevOrder(0, 0xff, 0xff, 4);
    TevStageWords(0, 0x08AFFF, 0x08BFF0);
}

// 0x80108A60 hexagon ring plus an extra scaled sample (eight stages)
void CubeTevSetupRingAndBlend(float x, float y) {
    Mtx m;
    Mtx scale;
    float hx;
    float hy;
    float nx;
    TevStateReset();
    GXSetNumTevStages(8);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(8);
    GfxSetChannelEnables(0,0,0);
    GXLoadTexObj(&gTevTexObjs[2], GX_TEXMAP1);
    PSMTXTrans(m, x, 0.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x1e, GX_MTX2x4);
    PSMTXTrans(m, (float)(-1.0f * x), 0.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    hx = (float)(0.5f * x);
    hy = (float)(0.865999997f * y);
    PSMTXTrans(m, hx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    nx = (float)(-0.5f * x);
    PSMTXTrans(m, nx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    hy = (float)(-0.865999997f * y);
    PSMTXTrans(m, hx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x2a, GX_MTX2x4);
    PSMTXTrans(m, nx, hy, 0.0f);
    GXLoadTexMtxImm(m, 0x2d, GX_MTX2x4);
    PSMTXScale(scale, 2.0f, 2.0f, 1.0f);
    GXLoadTexMtxImm(scale, 0x30, GX_MTX2x4);
    TexGen(0,1,4,0x3c,0,0x7d);
    TexGen(1,1,4,0x1e,0,0x7d);
    TexGen(2,1,4,0x21,0,0x7d);
    TexGen(3,1,4,0x24,0,0x7d);
    TexGen(4,1,4,0x27,0,0x7d);
    TexGen(5,1,4,0x2a,0,0x7d);
    TexGen(6,1,4,0x2d,0,0x7d);
    TexGen(7,1,4,0x30,0,0x7d);
    GXColor c = {0x2A, 0x2A, 0x2A, 0x2A};
    GXSetTevColor(GX_TEVREG1, c);
    int stage = 0;
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage++, 0x488FFF, 0x48FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage++, 0x00F84F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 7, 1, 4);
    TevStageWords(stage++, 0x08208A, 0x08BFF0);
}

// 0x80109204 three stages with two channel-swap tables
void CubeTevSetupChannelSwap() {
    TevStateReset();
    GXSetNumTevStages(3);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    int stage = 0;
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 4);
    TevStageWords(stage++, 0x78FA8F, 0x78F675);
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 4);
    TevStageWords(stage++, 0xB8FA8F, 0xB8F67A);
    TevStageSelect(stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage++, 0x08FC4F, 0x08F930);
}

// 0x801094B4 hexagon ring whose eighth sample is perturbed through an indirect stage
void CubeTevSetupRingIndirect(float x, float y) {
    float ind[2][3];
    TevStateReset();
    GXLoadTexObj(&gTevTexObjs[0], GX_TEXMAP2);
    TevRingTexCoords(x, y);
    TexGen(7,1,4,0x3c,0,0x7d);
    GXColor c = {0x55, 0x55, 0x55, 0x55};
    GXSetTevColor(GX_TEVREG1, c);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_GREEN, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    ind[0][0] = 0.0f;
    ind[0][1] = 0.5f;
    ind[0][2] = 0.0f;
    ind[1][0] = 0.5f;
    ind[1][1] = 0.0f;
    ind[1][2] = 0.0f;
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD7, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, ind, 1);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x488FFF, 0x48FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x00F84F, 0x08FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF4);
    TevStageSelect(++stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage, 0x38F840, 0x08FFF4);
    GXSetTevIndirect(GX_TEVSTAGE7, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_T, GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    TevOrder(stage, 0xff, 2, 4);
    TevStageWords(stage, 0x08209A, 0x08BFF8);
    GXSetNumTevStages(8);
    GXSetNumIndStages(1);
    GXSetNumTexGens(8);
    GXSetNumChans(1);
    GfxSetChannelEnables(0,0,0);
}

// 0x8010A888 two-stage indirect warp (texture coordinate 1 drives the indirect stage)
void CubeTevSetupIndirectTwo() {
    float ind[2][3];
    TevStateReset();
    GXSetNumTevStages(2);
    GXSetNumIndStages(1);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0,0,0);
    GXLoadTexObj(&gTevTexObjs[0], GX_TEXMAP2);
    TexGen(0,1,0,0x3c,0,0x7d);
    TexGen(1,1,4,0x3c,0,0x7d);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    ind[0][0] = 0.0f;
    ind[0][1] = 0.5f;
    ind[0][2] = 0.0f;
    ind[1][0] = 0.5f;
    ind[1][1] = 0.0f;
    ind[1][2] = 0.0f;
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexMtx(GX_ITM_0, ind, 1);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08F8AF, 0x08FFF0);
    GXSetTevIndirect(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_T, GX_ITM_0, GX_ITW_0, GX_ITW_0, GX_FALSE, GX_FALSE, GX_ITBA_OFF);
    TevOrder(1, 0xff, 2, 4);
    TevStageWords(1, 0x080FFF, 0x08F2F4);
}


// 0x80109CD4 hexagon ring plus an extra scaled sample (fifteen stages, two per sample)
void CubeTevSetupRingBlend15(float x, float y) {
    Mtx scale;
    TevStateReset();
    GXSetNumTevStages(0xf);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(8);
    GfxSetChannelEnables(0,0,0);
    GXLoadTexObj(&gTevTexObjs[2], GX_TEXMAP1);
    TevRingTexCoords(x, y);
    TexGen(7,1,4,0x30,0,0x7d);
    GXColor c = {0x2A, 0x2A, 0x2A, 0x2A};
    GXSetTevColor(GX_TEVREG1, c);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_GREEN, GX_CH_RED, GX_CH_ALPHA);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x088FFF, 0x08FFF0);
    TevStageSelect(1);
    TevOrder(1, 0, 0, 0xff);
    TevStageWords(1, 0x788FF0, 0x08FFF4);
    TevStageSelect(2);
    TevOrder(2, 1, 0, 0xff);
    TevStageWords(2, 0x00F84F, 0x08FFF0);
    TevStageSelect(3);
    TevOrder(3, 1, 0, 0xff);
    TevStageWords(3, 0x00F840, 0x08FFF4);
    TevStageSelect(4);
    TevOrder(4, 2, 0, 0xff);
    TevStageWords(4, 0x00F840, 0x08FFF0);
    TevStageSelect(5);
    TevOrder(5, 2, 0, 0xff);
    TevStageWords(5, 0x00F840, 0x08FFF4);
    TevStageSelect(6);
    TevOrder(6, 3, 0, 0xff);
    TevStageWords(6, 0x00F840, 0x08FFF0);
    TevStageSelect(7);
    TevOrder(7, 3, 0, 0xff);
    TevStageWords(7, 0x00F840, 0x08FFF4);
    TevStageSelect(8);
    TevOrder(8, 4, 0, 0xff);
    TevStageWords(8, 0x00F840, 0x08FFF0);
    TevStageSelect(9);
    TevOrder(9, 4, 0, 0xff);
    TevStageWords(9, 0x00F840, 0x08FFF4);
    TevStageSelect(10);
    TevOrder(10, 5, 0, 0xff);
    TevStageWords(10, 0x00F840, 0x08FFF0);
    TevStageSelect(11);
    TevOrder(11, 5, 0, 0xff);
    TevStageWords(11, 0x00F840, 0x08FFF4);
    TevStageSelect(12);
    TevOrder(12, 6, 0, 0xff);
    TevStageWords(12, 0x00F840, 0x08FFF0);
    TevStageSelect(13);
    TevOrder(13, 6, 0, 0xff);
    TevStageWords(13, 0x38F840, 0x08FFF4);
    TevStageSelect(14);
    TevOrder(14, 7, 1, 4);
    TevStageWords(14, 0x08208A, 0x08BFF0);
}

// 0x8010AAD0 six-sample hexagon ring (no center sample)
void CubeTevSetupRingSix(float x, float y) {
    TevStateReset();
    GXSetNumTevStages(6);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(6);
    GfxSetChannelEnables(0,0,0);
    TevRingMatrices(x, y);
    TexGen(0,1,4,0x1e,0,0x7d);
    TexGen(1,1,4,0x21,0,0x7d);
    TexGen(2,1,4,0x24,0,0x7d);
    TexGen(3,1,4,0x27,0,0x7d);
    TexGen(4,1,4,0x2a,0,0x7d);
    TexGen(5,1,4,0x2d,0,0x7d);
    GXColor c = {0x55, 0x55, 0x55, 0x55};
    GXSetTevColor(GX_TEVREG1, c);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x00F84F, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x00F840, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 4);
    TevStageWords(stage, 0x30F840, 0x08BFF0);
}

// 0x8010B0E4 six hexagon samples combined in pairs (thirteen stages)
void CubeTevSetupRingPairs(float x, float y) {
    TevStateReset();
    GXSetNumTevStages(0xd);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(6);
    GfxSetChannelEnables(0,0,0);
    TevRingMatrices(x, y);
    TexGen(0,1,4,0x1e,0,0x7d);
    TexGen(1,1,4,0x21,0,0x7d);
    TexGen(2,1,4,0x24,0,0x7d);
    TexGen(3,1,4,0x27,0,0x7d);
    TexGen(4,1,4,0x2a,0,0x7d);
    TexGen(5,1,4,0x2d,0,0x7d);
    GXColor c = {0x7F, 0x7F, 0x7F, 0x7F};
    GXSetTevColor(GX_TEVREG1, c);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(1);
    TevOrder(1, 0xff, 0xff, 0xff);
    TevStageWords(1, 0xC0F04F, 0x08FFF0);
    TevStageSelect(2);
    TevOrder(2, 1, 0, 0xff);
    TevStageWords(2, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(3);
    TevOrder(3, 0xff, 0xff, 0xff);
    TevStageWords(3, 0xC0F046, 0x08FFF0);
    TevStageSelect(4);
    TevOrder(4, 2, 0, 0xff);
    TevStageWords(4, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(5);
    TevOrder(5, 0xff, 0xff, 0xff);
    TevStageWords(5, 0xC0F046, 0x08FFF0);
    TevStageSelect(6);
    TevOrder(6, 3, 0, 0xff);
    TevStageWords(6, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(7);
    TevOrder(7, 0xff, 0xff, 0xff);
    TevStageWords(7, 0xC0F046, 0x08FFF0);
    TevStageSelect(8);
    TevOrder(8, 4, 0, 0xff);
    TevStageWords(8, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(9);
    TevOrder(9, 0xff, 0xff, 0xff);
    TevStageWords(9, 0xC0F046, 0x08FFF0);
    TevStageSelect(10);
    TevOrder(10, 5, 0, 0xff);
    TevStageWords(10, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(11);
    TevOrder(11, 0xff, 0xff, 0xff);
    TevStageWords(11, 0x08F046, 0x08FFF0);
    TevStageSelect(12);
    TevOrder(12, 0xff, 0xff, 4);
    TevStageWords(12, 0x08FA0F, 0x08BFF0);
}

// 0x8010BB10 six stages: texture, konstant color and four constant-alpha steps
void CubeTevSetupKonstSteps() {
    TevStateReset();
    GXSetNumTevStages(6);
    GXSetNumChans(1);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TexGen(1,1,4,0x3c,0,0x7d);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08FFFF, 0x3B9A74);
    TevStageSelect(1);
    TevOrder(1, 0xff, 0xff, 4);
    TevStageWords(1, 0x08FFFF, 0x28E2F4);
    TevStageSelect(2);
    TevOrder(2, 1, 1, 4);
    TevStageWords(2, 0x08FFFF, 0x08F284);
    TevStageSelect(3);
    TevOrder(3, 1, 2, 4);
    TevStageWords(3, 0x08FFFF, 0x08F284);
    TevStageSelect(4);
    TevOrder(4, 1, 3, 4);
    TevStageWords(4, 0x08FFFF, 0x08F284);
    TevStageSelect(5);
    TevOrder(5, 1, 4, 4);
    TevStageWords(5, 0x08FFFF, 0x08F284);
}

// 0x8010BE8C five stages: four textures each scaled by one konstant color, then combined
void CubeTevSetupKonstQuad() {
    TevStateReset();
    GXSetNumTevStages(5);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(4);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TexGen(1,1,4,0x3c,0,0x7d);
    TexGen(2,1,4,0x3c,0,0x7d);
    TexGen(3,1,4,0x3c,0,0x7d);
    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKColorSel(GX_TEVSTAGE2, GX_TEV_KCSEL_K2);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K3);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08F8EF, 0x08FFF0);
    TevStageSelect(1);
    TevOrder(1, 1, 1, 0xff);
    TevStageWords(1, 0x08F8E0, 0x08FFF0);
    TevStageSelect(2);
    TevOrder(2, 2, 2, 0xff);
    TevStageWords(2, 0x08F8E0, 0x08FFF0);
    TevStageSelect(3);
    TevOrder(3, 3, 3, 0xff);
    TevStageWords(3, 0x08F8E0, 0x08FFF0);
    TevStageSelect(4);
    TevOrder(4, 0xff, 0xff, 4);
    TevStageWords(4, 0x08F0AF, 0x08BFF0);
}

// 0x8010C1E8 two stages with no color channel
void CubeTevSetupTwoTexGens() {
    TevStateReset();
    GXSetNumTevStages(2);
    GXSetNumIndStages(0);
    GXSetNumChans(0);
    GXSetNumTexGens(2);
    GfxSetChannelEnables(0,0,0);
    TexGen(0,1,0,0x3c,0,0x7d);
    TexGen(1,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 0xff);
    TevStageWords(0, 0x08F8DF, 0x08FFF0);
    TevStageSelect(1);
    TevOrder(1, 1, 0, 0xff);
    TevStageWords(1, 0x08F8D0, 0x08DFF0);
}

// 0x8010D130 restore the default one-stage modulate-like TEV setup
void GfxResetTev() {
    TevStateReset();
    GXSetNumTevStages(1);
    GXSetNumIndStages(0);
    GXSetNumChans(1);
    GXSetNumTexGens(1);
    GfxSetChannelEnables(1,0,0);
    TexGen(0,1,4,0x3c,0,0x7d);
    TevStageSelect(0);
    TevOrder(0, 0, 0, 4);
    TevStageWords(0, 0x08FA8F, 0x08F670);
}

// TODO (not drafted yet, 0x179C bytes at 0x8010D258): builds a TEV program from a bit mask of features (dynamic stage count, registers and texgens)

// 0x8010E9F4 picks the quality level: a forced level (0-3) wins over the caller's.
void TevSetLevel(int level) {
    if (gTevForcedLevel >= 0 && gTevForcedLevel <= 3) {
        gTevLevel = gTevForcedLevel;
        return;
    }
    gTevLevel = level;
}

// 0x8010EA18 sets konstant color 3, clearing the cached TEV state when the key changes.
void TevSetKColor3(int key, u8 r, u8 g, u8 b, u8 a) {
    if (gTevResetKey != key) {
        gTevResetKey = key;
        TevStateReset();
    }
    GXColor c = {r, g, b, a};
    GXSetTevKColor(GX_KCOLOR3, c);
}

// 0x8010EAE8 sets konstant color 2 from a color.
void TevSetKColor2(GXColor* color) {
    GXColor c = *color;
    GXSetTevKColor(GX_KCOLOR2, c);
}

// 0x8010EB18 sets konstant color 1 to a grey level (0..1) with full alpha.
void TevSetKColor1Grey(float level) {
    u8 v = (int)(255.0f * level);
    GXColor c = {v, v, v, 0xFF};
    GXSetTevKColor(GX_KCOLOR1, c);
}

// 0x8010EB70 loads a translating texture matrix into a slot unless it is already cached there.
extern "C" void fn_8010EB70(float x, float y, int slot) {   // TevSlotTranslate; called from other units
    Mtx m;
    int same;
    TevSlot* s = &gTevSlots[slot];
    if (s->kind == 2 && s->x == x && s->y == y) {
        same = true;
    } else {
        same = false;
        s->kind = 2;
        s->x = x;
        s->y = y;
    }
    if (!same) {
        PSMTXTrans(m, x, y, 1.0f);
        GXLoadTexMtxImm(m, slot * 3 + 0x1E, GX_MTX2x4);
    }
}

// 0x8010EC10 the same for a scaling texture matrix.
extern "C" void fn_8010EC10(float x, float y, int slot) {   // TevSlotScale; called from other units
    Mtx m;
    int same;
    TevSlot* s = &gTevSlots[slot];
    if (s->kind == 1 && s->x == x && s->y == y) {
        same = true;
    } else {
        same = false;
        s->kind = 1;
        s->x = x;
        s->y = y;
    }
    if (!same) {
        PSMTXScale(m, x, y, 1.0f);
        GXLoadTexMtxImm(m, slot * 3 + 0x1E, GX_MTX2x4);
    }
}

// 0x8010ECB0 view-dependent texture matrix 0x33: camera rotation turned into small texture offsets.
void TevSetupViewMtx(float x, float y) {
    Mtx cam;
    Mtx rx;
    Mtx ry;
    Mtx rz;
    Mtx out;
    fn_80008C78(cam);
    PSMTXInverse(cam, cam);
    PSMTXConcat(cam, gTevBaseMtx, cam);
    PSMTXRotRad(rx, 'X', 0.017453292f * (0.05f * cam[0][3]));
    PSMTXRotRad(ry, 'Y', 0.017453292f * (0.05f * cam[1][3]));
    PSMTXRotRad(rz, 'Z', 0.017453292f * (0.05f * cam[2][3]));
    PSMTXInvXpose(cam, cam);
    PSMTXConcat(rx, cam, out);
    PSMTXConcat(ry, out, out);
    PSMTXConcat(rz, out, out);
    PSMTXScaleApply(out, out, 64.0f * x, 64.0f * y, 0.0f);
    GXLoadTexMtxImm(out, 0x33, GX_MTX3x4);
}

// 0x8010EDE4 view-dependent texture matrix 0x30: camera translation scaled into texture space.
void TevSetupViewScroll(float x, float y) {
    Mtx cam;
    Mtx scale;
    Mtx m;
    float sx;
    float sy;
    fn_80008C78(cam);
    PSMTXInverse(cam, cam);
    PSMTXConcat(cam, gTevBaseMtx, m);
    sx = 0.01f * x;
    sy = 0.01f * y;
    m[0][3] = m[0][3] * sx;
    m[1][3] = m[1][3] * sy;
    PSMTXScale(scale, sx, sy, 0.0f);
    PSMTXConcat(scale, m, m);
    GXLoadTexMtxImm(m, 0x30, GX_MTX3x4);
}

// 0x8010EEA0 sky texture matrix 0x73: the base matrix transposed (translation cleared) times a fixed matrix.
void TevSetupSkyMtx(void) {
    Mtx m;
    PSMTXTranspose(gTevBaseMtx, m);
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[2][3] = 0.0f;
    PSMTXConcat(gTevSkyMtx, m, m);
    GXLoadTexMtxImm(m, 0x73, GX_MTX3x4);
}

// 0x8010EF00 texture matrix 0x36: inverse transpose of the base matrix.
extern "C" void fn_8010EF00(void) {   // TevLoadNormalMtx; called from other units
    Mtx m;
    PSMTXInvXpose(gTevBaseMtx, m);
    GXLoadTexMtxImm(m, 0x36, GX_MTX3x4);
}

// 0x8010EF3C texture matrix 0x39: the base matrix itself.
extern "C" void fn_8010EF3C(void) {   // TevLoadBaseMtx; called from other units
    GXLoadTexMtxImm(gTevBaseMtx, 0x39, GX_MTX3x4);
}

// 0x8010EF6C sets the base matrix from a matrix, or from the camera when none is given.
void TevSetBaseMtx(Mtx src) {
    if (src != 0) {
        PSMTXCopy(src, gTevBaseMtx);
    } else {
        fn_80008C78(gTevBaseMtx);
    }
}

// 0x8010EFAC
void TevNoop(void) {
}

// 0x8010EFB0 releases the effect buffers.
void TevFreeBuffers(void) {
    if (gTevBufA != 0) {
        MemFree(gTevBufA, "CubeTev.cpp", 253);
    }
    if (gTevBufB != 0) {
        MemFree(gTevBufB, "CubeTev.cpp", 256);
    }
    if (gTevBufC != 0) {
        MemFree(gTevBufC, "CubeTev.cpp", 259);
    }
    if (gTevBufD != 0) {
        MemFree(gTevBufD, "CubeTev.cpp", 262);
    }
    if (gTevBufE != 0) {
        MemFree(gTevBufE, "CubeTev.cpp", 265);
    }
    if (gTevBufF != 0) {
        MemFree(gTevBufF, "CubeTev.cpp", 268);
    }
    if (gTevBufG != 0) {
        MemFree(gTevBufG, "CubeTev.cpp", 271);
    }
    if (gTevBufH != 0) {
        MemFree(gTevBufH, "CubeTev.cpp", 274);
    }
}

// 0x8010F0AC clears the cached TEV state.
void TevResetCache(void) {
    TevStateReset();
}

// TODO (not drafted yet, 0x6B0 bytes at 0x8010F110): builds the effect lookup textures (MemAlloc buffers at lines 0x158..)
void CubeTevUndrafted_8010F110();

extern "C" void fn_8010D258(int mask);

// 0x8010F7C0 rebuilds the TEV program for the last feature mask, if one was set.
extern "C" void fn_8010F7C0(void) {   // called from other units, keeps its placeholder name
    if (gTevPrevA != -1) {
        fn_8010D258(gTevPrevA);
    }
}

// 0x8010F7EC clears the cached TEV state (same body as TevResetCache).
extern "C" void fn_8010F7EC(void) {   // called from other units, keeps its placeholder name
    TevStateReset();
}

// TODO (not drafted yet, 0x2CC bytes at 0x8010F850): texture upload helper
void CubeTevUndrafted_8010F850();

static float gTevTime;   // 0x804D4C48

// 0x8010FB1C stores the effect clock.
extern "C" void fn_8010FB1C(float t) {   // called from other units, keeps its placeholder name
    gTevTime = t;
}

// TODO (not drafted yet, 0x314 bytes at 0x8010FB24): effect setup helper
void CubeTevUndrafted_8010FB24();

// The effect fields of the object handed to fn_8010FE38/fn_8010FE64.
struct TevFxOwner {
    char pad0[0x15F4];
    int hash;      // 0x15f4
    u32 level;     // 0x15f8
    char unk15FC[0x14];   // 0x15fc
};
// Per-level effect settings (0x8039EC80).
struct TevFxLevel {
    int unk0;
    int unk4;
    float scale;   // 0x8
};
extern TevFxLevel gTevFxLevels[3];   // 0x8039EC80
static float gTevFxScale;            // 0x804D4C50

// 0x8010FE38 selects one of the three effect levels (larger values are ignored).
extern "C" void fn_8010FE38(TevFxOwner* o, u32 level) {   // called from other units, keeps its placeholder name
    if (level < 3) {
        o->level = level;
        gTevFxScale = gTevFxLevels[o->level].scale;
    }
}

// 0x8010FE64 sets the effect's texture hash.
extern "C" void fn_8010FE64(TevFxOwner* o, int hash) {   // called from other units, keeps its placeholder name
    o->hash = hash;
}

// TODO (not drafted yet, 0x1570 bytes at 0x8010FE6C): main effect draw
void CubeTevUndrafted_8010FE6C();

extern "C" void fn_8011184C(void* p);

// 0x801113DC runs fn_8011184C on a non-null object.
extern "C" void fn_801113DC(void* p) {
    if (p != 0) {
        fn_8011184C(p);
    }
}

// TODO (not drafted yet, 0x250 bytes at 0x80111404): effect helper (called from other units)
void CubeTevUndrafted_80111404();

int VarGroupVarCount(u32 key);
int VarObjValue2(u32 key, int index);
extern "C" void fn_8000F874(int id);   // texture acquire

// 0x80111654 resets the effect fields to the default texture group and acquires its textures.
extern "C" void fn_80111654(TevFxOwner* o) {   // called from other units, keeps its placeholder name
    int n;
    int i;
    o->hash = 0x6596D416;
    o->level = 0;
    memset(o->unk15FC, 0, sizeof(o->unk15FC));
    n = VarGroupVarCount(0x486A4EA9);
    for (i = 0; i < n; i++) {
        fn_8000F874(VarObjValue2(o->hash, i));
    }
}

// Effect id lists, one per kind (fn_80111F58 adds, fn_80111DF4 removes; -1 = free slot).
static int gTevFxKind3[7];    // 0x8045E990
static int gTevFxKind2[4];    // 0x8045E9AC
static int gTevFxKind1[8];    // 0x8045E9BC
static int gTevFxKind4[16];   // 0x8045E9DC
static int gTevFxKind5[22];   // 0x8045EA1C
static int gTevFxKind0;          // 0x804D4C4C (kind 0: a single id)
extern "C" void fn_80026660(int type, void* handler, int arg);
extern "C" int fn_80111D94(int id, int msg, struct TevMsgC14* m);

// 0x801116E4 registers the effect message handler and clears every list.
extern "C" void fn_801116E4(void) {   // called from other units, keeps its placeholder name
    int i;
    fn_80026660(0x53, (void*)fn_80111D94, 0);
    gTevFxKind0 = -1;
    for (i = 0; i < 4; i++) {
        gTevFxKind2[i] = -1;
    }
    for (i = 0; i < 7; i++) {
        gTevFxKind3[i] = -1;
    }
    for (i = 0; i < 8; i++) {
        gTevFxKind1[i] = -1;
    }
    for (i = 0; i < 16; i++) {
        gTevFxKind4[i] = -1;
    }
    for (i = 0; i < 22; i++) {
        gTevFxKind5[i] = -1;
    }
}

// TODO (not drafted yet, 0x548 bytes at 0x8011184C): effect helper
void CubeTevUndrafted_8011184C();

extern "C" int fn_80111F58(int a, int b);
extern "C" int fn_80111DF4(int a, int b);

// Payload of message 0xC14: {pad, arg, arg, hash}.
struct TevMsgC14 {
    int pad0;
    int arg4;    // 0x4
    int arg8;    // 0x8
    u32 hash;    // 0xc
};

// 0x80111D94 message handler (registered for type 0x53 by fn_801116E4): 0xC14 runs one of two effect commands.
extern "C" int fn_80111D94(int id, int msg, TevMsgC14* m) {
    if (msg == 0xC14) {
        int b = m->arg4;
        if (m->hash == 0x2840341C) {
            return fn_80111F58(m->arg8, b);
        }
        if (m->hash == 0xEB4A0875) {
            return fn_80111DF4(m->arg8, b);
        }
    }
    return 0;
}

// 0x80111DF4 removes an effect id from whichever list holds it; 0 when it is in none.
extern "C" int fn_80111DF4(int id, int kind) {
    int i;
    if (gTevFxKind0 == id) {
        gTevFxKind0 = -1;
    }
    for (i = 0; i < 8; i++) {
        if (id == gTevFxKind1[i]) {
            gTevFxKind1[i] = -1;
            return 1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (id == gTevFxKind2[i]) {
            gTevFxKind2[i] = -1;
            return 1;
        }
    }
    for (i = 0; i < 22; i++) {
        if (id == gTevFxKind5[i]) {
            gTevFxKind5[i] = -1;
            return 1;
        }
    }
    for (i = 0; i < 7; i++) {
        if (id == gTevFxKind3[i]) {
            gTevFxKind3[i] = -1;
            return 1;
        }
    }
    for (i = 0; i < 16; i++) {
        if (id == gTevFxKind4[i]) {
            gTevFxKind4[i] = -1;
            return 1;
        }
    }
    return 0;
}

// 0x80111F58 adds an effect id to the list of its kind (kept once); 0 when the list is full.
extern "C" int fn_80111F58(int id, int kind) {
    int i;
    switch (kind) {
    case 0:
        if (gTevFxKind0 == -1) {
            gTevFxKind0 = id;
        }
        return 1;
    case 5:
        for (i = 0; i < 22; i++) {
            if (id == gTevFxKind5[i]) {
                return 1;
            }
            if (gTevFxKind5[i] == -1) {
                gTevFxKind5[i] = id;
                return 1;
            }
        }
        return 0;
    case 1:
        for (i = 0; i < 8; i++) {
            if (id == gTevFxKind1[i]) {
                return 1;
            }
            if (gTevFxKind1[i] == -1) {
                gTevFxKind1[i] = id;
                return 1;
            }
        }
        return 0;
    case 2:
        for (i = 0; i < 4; i++) {
            if (id == gTevFxKind2[i]) {
                return 1;
            }
            if (gTevFxKind2[i] == -1) {
                gTevFxKind2[i] = id;
                return 1;
            }
        }
        return 0;
    case 3:
        for (i = 0; i < 7; i++) {
            if (id == gTevFxKind3[i]) {
                return 1;
            }
            if (gTevFxKind3[i] == -1) {
                gTevFxKind3[i] = id;
                return 1;
            }
        }
        return 0;
    case 4:
        for (i = 0; i < 16; i++) {
            if (id == gTevFxKind4[i]) {
                return 1;
            }
            if (gTevFxKind4[i] == -1) {
                gTevFxKind4[i] = id;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

// Channel state (u_80112308): current values at 0x8039ECC0.
struct TevChanState {
    int ambSrc0;          // 0x00
    int ambSrc1;          // 0x04
    GXColor ambColor;     // 0x08
};
extern TevChanState gChanCur;   // 0x8039ECC0
extern int gGfxApplied;         // 0x804D4C58
extern int gGfxAmbientOnly;     // 0x804D2DE8

// 0x80112158 the current ambient colour while ambient-only lighting is applied, else null.
extern "C" GXColor* fn_80112158(void) {
    if (gGfxAmbientOnly != 0 && (gGfxApplied & 1)) {
        return &gChanCur.ambColor;
    }
    return 0;
}

// A light handed to fn_80112188 (u_80112308's light objects).
struct TevLight {
    int type;          // 0x00: 0 takes two consecutive slots
    char pad4[0x38 - 4];
    int slot;          // 0x38: slot + 1, 0 when none
};
extern int gLightStats2[7];       // 0x8046B598 slot bitmap (u_80112308)
extern TevLight* gLightSlots[];   // 0x8046B278

// Reserves a run of free slots (of 200) in the bitmap: `bits` shifted to each position of a word; the first slot, or -1.
static inline int LightSlotsReserve(u32 bits, int positions, int limit) {
    int n;
    int w;
    int b;
    for (w = 0; w < 7; w++) {
        for (b = 0, n = w * 32; b < positions; n++, b++) {
            if (!((bits << b) & gLightStats2[w]) && n < limit) {
                gLightStats2[w] |= bits << b;
                return b + w * 32;
            }
        }
    }
    return -1;
}

// 0x80112188 gives a light its slot(s); returns slot + 1 (also stored in the light), or -1.
extern "C" int fn_80112188(TevLight* l) {
    int s;
    if (l->type == 0) {
        s = LightSlotsReserve(3, 31, 199);
        if (s > -1) {
            gLightSlots[s] = l;
            gLightSlots[s + 1] = 0;
            l->slot = s + 1;
            return s + 1;
        }
    } else {
        s = LightSlotsReserve(1, 32, 200);
        if (s > -1) {
            gLightSlots[s] = l;
            l->slot = s + 1;
            return s + 1;
        }
    }
    l->slot = 0;
    return -1;
}
