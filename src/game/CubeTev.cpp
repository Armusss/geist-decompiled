// CubeTev.cpp: TEV (texture environment) setups for full-screen effects and cube/sprite drawing
// (0x80104134-0x8010F850). Each setup function resets the GX state with a handful of texture
// coordinate generators, TEV stages and register writes that the SDK helpers would have issued.
// Names are descriptive guesses; the code is matched against the retail DOL.
// Boundary (moved 2026-12-13 from 0x80112308): every function from 0x8010F850 on refers only to data at or after
// the effect block (.bss 0x8045E990, .sbss 0x804D4C48, .sdata 0x804D2DD0, .sdata2 0x804D76B0, .data 0x8039EC80),
// while every function before it (up to fn_8010F7EC) uses data below those addresses (0x8045E800/0x8045E860,
// 0x804D4C20..0x804D4C44, 0x804D2DC4/0x804D2DC8, 0x804D7600..0x804D76AC, 0x8039EC50). The effect lists at
// 0x8045E990 end exactly at u_80112308's gLightsPool (0x8045EA78), and fn_80112158/fn_80112188 read u_80112308's
// gChanCur and light bitmap, so 0x8010F850-0x80112308 now lives in u_80112308.cpp.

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
extern int lbl_804D2DC4;          // gTevPrevA
extern int lbl_804D2DC8;          // gTevPrevB
static Mtx gTevBaseMtx;        // 0x8045E860
static GXTexObj gTevTexObjsLo[3];   // 0x8045E890 (fn_8010F110 initialises [0], fn_8010D258 loads [0] and [2])
static GXTexObj gTevTexObjs[4];   // 0x8045E8F0 (texture objects set up by the effect code)
static GXTexObj gTevWarpTexObj;   // 0x8045E970 (the indirect warp texture of fn_801060C4)
extern "C" float fn_80008C70(void);

extern "C" void fn_8000FF7C(void);
extern "C" void fn_80008C78(Mtx m);   // fetches the current camera matrix
extern "C" void* MemAlloc(int size, const char* file, int line);
extern "C" void MemFree(void* p, const char* file, int line);
extern int lbl_804D2DB8;   // gTevForcedLevel
extern int lbl_804D2DBC;         // gTevLevel
extern int lbl_804D4C24;      // gTevResetKey
extern void* lbl_804D4C28;   // gTevBufA
extern void* gTevBufB;   // 0x804D4C2C
extern void* gTevBufC;   // 0x804D4C30
extern void* lbl_804D4C34;   // gTevBufD
extern void* lbl_804D4C38;   // gTevBufE
extern void* lbl_804D4C3C;   // gTevBufF
extern void* gTevBufG;   // 0x804D4C40
extern void* gTevBufH;   // 0x804D4C44
extern Mtx lbl_8039EC50;        // gTevSkyMtx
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
    lbl_804D2DC4 = -1;
    lbl_804D2DC8 = -2;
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
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xFF);
    TevStageWords(stage, 0x8FC8F, 0x8FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xFF);
    TevStageWords(stage, 0x8F08F, 0x8E270);
    TevStageSelect(++stage);
    TevOrder(stage, 0xFF, 0xFF, 4);
    TevStageWords(stage, 0x8F0AF, 0x8E2F0);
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
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xFF);
    TevStageWords(stage, 0x8FFFF, 0x89FF4);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xFF);
    TevStageWords(stage, 0x8FFFF, 0x8E274);
    TevStageSelect(++stage);
    TevOrder(stage, 0xFF, 0xFF, 4);
    TevStageWords(stage, 0x8AFFF, 0x8E2F0);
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
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x08FC8F, 0x08FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x08F0AF, 0x08E2F0);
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
    PSMTXRotRad(m, 'z', 0.017453292f * (360.0f * ((float)(int)(phase & 0x3FFF) / 16383.0f)));
    GXLoadTexMtxImm(m, 0x24, GX_MTX2x4);
    PSMTXConcat(m, base, m);
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x27, GX_MTX2x4);
    PSMTXConcat(m, base, m);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x08FC8F, 0x08FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x48F0AF, 0x48E2F0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 1, 0xff);
    TevStageWords(stage, 0x08FC8F, 0x08FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 1, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x08F0AF, 0x08E2F0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0x08F0C2, 0x08E310);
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
    PSMTXRotRad(m, 'z', 0.017453292f * (360.0f * ((float)(int)(phase & 0x3FFF) / 16383.0f)));
    GXLoadTexMtxImm(m, 0x1E, GX_MTX2x4);
    PSMTXTrans(m, 0.0f, (float)(int)(phase & 0x1FFF) / 8191.0f, 0.0f);
    GXLoadTexMtxImm(m, 0x21, GX_MTX2x4);
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x08FC8F, 0x08FA70);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x08F08F, 0x08E270);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x08F0AF, 0x08E2F0);
}

// 0x801060C4 indirect "heat haze" warp: a texture object distorts the second texture coordinate.
extern "C" void fn_801060C4(float strength, GXColor* color) {   // called from other units
    float ind[2][3];
    Mtx m;
    float fov;
    lbl_804D2DC4 = -1;
    lbl_804D2DC8 = -2;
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
    GXLoadTexObj(&gTevWarpTexObj, GX_TEXMAP1);
    GXSetTevColor(GX_TEVREG0, *color);
    TexGen(0, 0, 0, 0x39, 0, 0x43);
    TexGen(1, 0, 1, 0x36, 0, 0x46);
    fov = fn_80008C70();
    C_MTXLightPerspective(m, fov, 1.3333334f, 0.5f, -0.5f, 0.5f, 0.5f);
    GXLoadTexMtxImm(m, 0x43, GX_MTX3x4);
    PSMTXScale(m, 1.0f, -1.0f, 1.0f);
    GXLoadTexMtxImm(m, 0x46, GX_MTX3x4);
    ind[0][0] = 0.0f;
    ind[0][1] = 0.04f * strength;
    ind[0][2] = 0.0f;
    ind[1][0] = ind[0][1];
    ind[1][1] = 0.0f;
    ind[1][2] = 0.0f;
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
    int stage = 0;
    TevOrder(stage, 0xff, 2, 0xff);
    TevStageWords(stage, 0x08FFFF, 0x0C9FB4);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0, 4);
    TevStageWords(stage, 0x18F8AF, 0x08BC70);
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
    TevRingMatrices(x, y);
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
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_BLUE, GX_CH_GREEN, GX_CH_RED, GX_CH_ALPHA);
    int stage = 0;
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage++, 0x088FFF, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage++, 0x788FF0, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage++, 0x00F84F, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage++, 0x00F840, 0x08FFF0);
    TevStageSelect(stage);
    TevOrder(stage, 6, 0, 0xff);
    TevStageWords(stage++, 0x38F840, 0x08FFF4);
    TevStageSelect(stage);
    TevOrder(stage, 7, 1, 4);
    TevStageWords(stage++, 0x08208A, 0x08BFF0);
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
    int stage = -1;
    TevStageSelect(++stage);
    TevOrder(stage, 0, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0xC0F04F, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 1, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0xC0F046, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 2, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0xC0F046, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 3, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0xC0F046, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 4, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0xC0F046, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 5, 0, 0xff);
    TevStageWords(stage, 0x0C2FF8, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 0xff);
    TevStageWords(stage, 0x08F046, 0x08FFF0);
    TevStageSelect(++stage);
    TevOrder(stage, 0xff, 0xff, 4);
    TevStageWords(stage, 0x08FA0F, 0x08BFF0);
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

extern "C" GXColor* fn_80112158(void);     // ambient colour while only ambient light is applied, else null
extern int lbl_804D2DC0;                   // colour scale of the ambient-only stage
extern GXColor lbl_804D2DCC;               // ambient colour used without one
static const GXColor gTevErrorColor = {0xFF, 0x00, 0xFF, 0xFF};   // 0x804D75D4: too many stages or coordinates

// One stage's colour or alpha environment with the inputs and the operation given apart. fn_8010D258 has this pair of
// writes for every stage, each time combining the register byte with the inputs first and with the operation last. Macros:
// as inline functions CW stops expanding them partway through the function, and TevStageWords combines the words in
// another order.
#define TEV_STAGE_COLOR(stage, in, op)                         \
    {                                                          \
        u32 c = ((0xC0 + (stage) * 2) << 24) | (in) | (op);    \
        BpWrite(c);                                            \
        GxState* g = __GXData;                                 \
        g->tevc[stage] = c;                                    \
        g->bpSentNot = 0;                                      \
    }
#define TEV_STAGE_ALPHA(stage, in, op)                         \
    {                                                          \
        u32 a = ((0xC1 + (stage) * 2) << 24) | (in) | (op);    \
        BpWrite(a);                                            \
        GxState* g = __GXData;                                 \
        g->teva[stage] = a;                                    \
        g->bpSentNot = 0;                                      \
    }

// Remembers the program's key; true when it is the loaded one already.
static inline int TevProgramLoaded(int mask, int color) {
    if (lbl_804D2DC4 == mask && lbl_804D2DC8 == color) {
        return true;
    }
    lbl_804D2DC4 = mask;
    lbl_804D2DC8 = color;
    return false;
}

// 0x8010D258 builds a TEV program from a mask of features: 1 base texture, 2 second texture, 4 detail bump,
// 8 gloss with a reflection (0x40 or 0x80, and 0x200 for the sky), 0x10 embossed bump, 0x20 or 0x100 light map,
// 0x10000 toon ramp, 0x40000 and 0x80000 final colour changes. The feature names are guesses.
extern "C" void fn_8010D258(int mask) {   // called from other units, keeps its placeholder name
    int color;          // colour and alpha input holding the light so far
    int alpha;
    int scale;
    int toonStage;
    int bumpStage;
    int bumpStage2;
    int bumpColor;
    int bumpAlpha;
    GXColor* ambient;
    int stage;
    int lightScale;
    int coord;

    ambient = fn_80112158();
    lightScale = lbl_804D2DC0;

    if (ambient != 0) {
        GXSetTevKColor(GX_KCOLOR0, *ambient);
        color = GX_CC_C2;
        alpha = GX_CA_RASA;
    } else {
        color = GX_CC_RASC;
        alpha = GX_CA_RASA;
        ambient = &lbl_804D2DCC;
        lightScale = 0;
    }
    if (TevProgramLoaded(mask, *(int*)ambient)) {
        return;
    }

    stage = 0;
    scale = 0;
    coord = stage;
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_RED);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    if (ambient != 0) {
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 4);
        GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K0);
        TEV_STAGE_COLOR(stage, 0xFACE, 0xF80000);
        TEV_STAGE_ALPHA(stage, 0xF770, 0xC80000);
        scale = lightScale;
        stage++;
    }
    if (mask & 0x10000) {
        toonStage = stage++;
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
    }
    bumpColor = color;
    bumpAlpha = alpha;
    if (mask & 0x10) {
        bumpStage = stage++;
        bumpStage2 = stage++;
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
    }

    if (mask & 0x20) {
        TexGen(0, 1, 5, 0x3C, 0, 0x7D);
        TevStageSelect(stage);
        TevOrder(stage, 0, 6, 4);
        TEV_STAGE_COLOR(stage, (color << 12) | 0xFF8, 0x80000);
        TEV_STAGE_ALPHA(stage, (alpha << 13) | 0x1FF0, 0x80000);
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
        stage++;
        coord = 1;
        scale = lbl_804D2DBC;
    } else if (mask & 0x100) {
        TexGen(0, 1, 0, 0x30, 0, 0x7D);
        TevStageSelect(stage);
        TevOrder(stage, 0, 6, 4);
        TEV_STAGE_COLOR(stage, (color << 12) | 0xFF8, 0x80000);
        TEV_STAGE_ALPHA(stage, (alpha << 13) | 0x1FF0, 0x80000);
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
        stage++;
        coord = 1;
    }
    if (mask & 2) {
        TexGen(coord, 1, 4, 0x1E, 0, 0x7D);
        TevStageSelect(stage);
        TevOrder(stage, coord, 1, 4);
        TEV_STAGE_COLOR(stage, (color << 12) | 0xFFF, 0x80000);
        TEV_STAGE_ALPHA(stage, (alpha << 7) | 0xF078, 0x80000);
        color = GX_CC_CPREV;
        alpha = GX_CA_APREV;
        stage++;
        coord++;
    }

    if (mask & 1) {
        if (mask & 4) {
            GXLoadTexObj(&gTevTexObjsLo[0], GX_TEXMAP3);
            TexGen(coord, 0, 0, 0x39, 0, 0x79);
            TevStageSelect(stage);
            TevOrder(stage, coord, 3, 4);
            TEV_STAGE_COLOR(stage, (color << 4) | 0xF80F, 0x480000);
            TEV_STAGE_ALPHA(stage, 0xFFF4, 0x480000);
            stage++;
            coord++;
            TexGen(coord, 1, 4, 0x24, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 2, 0xFF);
            TEV_STAGE_COLOR(stage, 0xF82F, 0x880000);
            TEV_STAGE_ALPHA(stage, 0xFFF0, 0x880000);
            stage++;
            coord++;
            TevStageSelect(stage);
            TevOrder(stage, 0xFF, 0xFF, 0xFF);
            TEV_STAGE_COLOR(stage, 0xFD24, 0x840000);
            TEV_STAGE_ALPHA(stage, 0xFFF0, 0x880000);
            stage++;
            TexGen(coord, 1, 4, 0x1E, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 0, 4);
            TEV_STAGE_COLOR(stage, (color << 4) | 0xF804, (scale << 20) | 0x80000);
            TEV_STAGE_ALPHA(stage, (alpha << 7) | 0xF070, 0x80000);
            stage++;
            coord++;
        } else {
            TexGen(coord, 1, 4, 0x1E, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 0, 4);
            TEV_STAGE_COLOR(stage, (color << 4) | 0xF80F, (scale << 20) | 0x80000);
            TEV_STAGE_ALPHA(stage, (alpha << 7) | 0xF070, 0x80000);
            stage++;
            coord++;
        }
    } else if (mask & 4) {
        GXLoadTexObj(&gTevTexObjsLo[0], GX_TEXMAP3);
        TexGen(coord, 0, 0, 0x39, 0, 0x79);
        TevStageSelect(stage);
        TevOrder(stage, coord, 3, 4);
        TEV_STAGE_COLOR(stage, (color << 4) | 0xF80F, 0x480000);
        TEV_STAGE_ALPHA(stage, 0xFFF4, 0x480000);
        stage++;
        coord++;
        TexGen(coord, 1, 4, 0x24, 0, 0x7D);
        TevStageSelect(stage);
        TevOrder(stage, coord, 2, 0xFF);
        TEV_STAGE_COLOR(stage, 0xF82F, 0x880000);
        TEV_STAGE_ALPHA(stage, 0xFFF0, 0x880000);
        stage++;
        coord++;
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 0xFF);
        TEV_STAGE_COLOR(stage, 0xFD24, 0x840000);
        TEV_STAGE_ALPHA(stage, 0xFFF0, 0x880000);
        stage++;
        TevStageSelect(stage);
        TevOrder(stage, coord, 0xFF, 4);
        TEV_STAGE_COLOR(stage, (color << 12) | 0xFF4, (scale << 20) | 0x80000);
        TEV_STAGE_ALPHA(stage, (alpha << 7) | 0xF070, 0x80000);
        stage++;
    } else if (color == GX_CC_RASC || color == GX_CC_C2) {
        // Nothing has used the light yet: pass it on.
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 4);
        TEV_STAGE_COLOR(stage, (color << 12) | 0xFFF, (scale << 20) | 0x80000);
        TEV_STAGE_ALPHA(stage, (alpha << 13) | 0x1FF0, 0x80000);
        stage++;
    }

    if (mask & 8) {
        if (mask & 0x40) {
            TexGen(coord, 0, 1, 0x36, 1, 0x76);
            TevStageSelect(stage);
            TevOrder(stage, coord, 7, 5);
            GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K2);
            TEV_STAGE_COLOR(stage, 0xF8EA, 0x480000);
            TEV_STAGE_ALPHA(stage, 0xFFF2, 0x480000);
            stage++;
            coord++;
            TexGen(coord, 1, 4, 0x2A, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 4, 5);
            TEV_STAGE_COLOR(stage, 0xF280, 0x80000);
            TEV_STAGE_ALPHA(stage, 0xF60A, 0x80000);
            stage++;
            coord++;
        } else if (mask & 0x80) {
            TexGen(coord, 1, 1, 0x33, 1, 0x76);
            TevStageSelect(stage);
            TevOrder(stage, coord, 7, 5);
            GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K2);
            TEV_STAGE_COLOR(stage, 0xF8EA, 0x480000);
            TEV_STAGE_ALPHA(stage, 0xFFF2, 0x480000);
            stage++;
            coord++;
            TexGen(coord, 1, 4, 0x2A, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 4, 5);
            TEV_STAGE_COLOR(stage, 0xF280, 0x80000);
            TEV_STAGE_ALPHA(stage, 0xF60A, 0x80000);
            stage++;
            coord++;
        }
        if (mask & 0x200) {
            TexGen(coord, 0, 0, 0x39, 1, 0x73);
            TevStageSelect(stage);
            TevOrder(stage, coord, 7, 5);
            GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K2);
            TEV_STAGE_COLOR(stage, 0xF8EA, 0x480000);
            TEV_STAGE_ALPHA(stage, 0xFFF2, 0x480000);
            stage++;
            coord++;
            TexGen(coord, 1, 4, 0x2A, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 4, 5);
            TEV_STAGE_COLOR(stage, 0xF280, 0x80000);
            TEV_STAGE_ALPHA(stage, 0xF60A, 0x80000);
            stage++;
            coord++;
        } else {
            TexGen(coord, 1, 4, 0x2A, 0, 0x7D);
            TevStageSelect(stage);
            TevOrder(stage, coord, 4, 5);
            TEV_STAGE_COLOR(stage, 0xFA80, 0x80000);
            TEV_STAGE_ALPHA(stage, 0xF60A, 0x80000);
            stage++;
            coord++;
        }
    }

    // The bump and toon stages come first in the program but use the coordinates after the others.
    if (mask & 0x10) {
        TexGen(coord, 1, 4, 0x2D, 0, 0x7D);
        TevStageSelect(bumpStage);
        TevOrder(bumpStage, coord, 5, 4);
        GXSetTevKColorSel((GXTevStageID)bumpStage, GX_TEV_KCSEL_K1);
        TEV_STAGE_COLOR(bumpStage, bumpColor | 0xF8E0, 0);
        TEV_STAGE_ALPHA(bumpStage, (bumpAlpha << 13) | 0x1FF0, 0);
        coord++;
        TexGen(coord, 2, coord + 0xB, 0x3C, 0, 0x7D);
        TevStageSelect(bumpStage2);
        TevOrder(bumpStage2, coord, 5, 0xFF);
        GXSetTevKColorSel((GXTevStageID)bumpStage2, GX_TEV_KCSEL_K1);
        TEV_STAGE_COLOR(bumpStage2, 0xF8E0, 0xC0000);
        TEV_STAGE_ALPHA(bumpStage2, 0x1FF0, 0);
        coord++;
    }
    if (mask & 0x10000) {
        GXLoadTexObj(&gTevTexObjsLo[2], GX_TEXMAP5);
        TexGen(coord, 0xA, 0x13, 0x3C, 0, 0x7D);
        TevStageSelect(toonStage);
        TevOrder(toonStage, coord, 5, 5);
        GXSetTevKColorSel((GXTevStageID)toonStage, GX_TEV_KCSEL_5_8);
        TEV_STAGE_COLOR(toonStage, 0xEA8F, 0x80000);
        TEV_STAGE_ALPHA(toonStage, 0xBFF0, 0x80000);
        coord++;
    }
    if (lbl_804D4C24 != 0) {
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 0xFF);
        GXSetTevKColorSel((GXTevStageID)stage, GX_TEV_KCSEL_K3);
        GXSetTevKAlphaSel((GXTevStageID)stage, GX_TEV_KASEL_K3_A);
        TEV_STAGE_COLOR(stage, 0xF0EF, 0x80000);
        TEV_STAGE_ALPHA(stage, 0xE370, 0x80000);
        stage++;
    }
    if (mask & 0x40000) {
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 0xFF);
        TEV_STAGE_COLOR(stage, 0xF01F, 0x80000);
        TEV_STAGE_ALPHA(stage, 0xDFF0, 0x80000);
        stage++;
    }
    if (mask & 0x80000) {
        TevStageSelect(stage);
        TevOrder(stage, 0xFF, 0xFF, 0xFF);
        TEV_STAGE_COLOR(stage, 0x1F0C, 0xC0000);
        TEV_STAGE_ALPHA(stage, 0xDFF0, 0x80000);
        stage++;
    }

    if (stage >= 16 || coord >= 8) {
        // Too many stages or coordinates for the hardware: draw in the error colour.
        TevStateReset();
        GXSetNumTevStages(1);
        GXSetNumIndStages(0);
        GXSetNumChans(0);
        GXSetNumTexGens(0);
        GfxSetChannelEnables(0, 0, 0);
        GXSetTevColor(GX_TEVREG0, gTevErrorColor);
        TevStageSelect(0);
        TevOrder(0, 0, 0, 0xFF);
        TevStageWords(0, 0x082FFF, 0x08DFF0);
        return;
    }
    GXSetNumTevStages(stage);
    GXSetNumIndStages(0);
    GXSetNumTexGens(coord);
    if (mask & 0x10018) {
        GXSetNumChans(2);
        GfxSetChannelEnables(1, 1, 0);
    } else {
        GXSetNumChans(1);
        GfxSetChannelEnables(1, 0, 0);
    }
}

// 0x8010E9F4 picks the quality level: a forced level (0-3) wins over the caller's.
void TevSetLevel(int level) {
    if (lbl_804D2DB8 >= 0 && lbl_804D2DB8 <= 3) {
        lbl_804D2DBC = lbl_804D2DB8;
        return;
    }
    lbl_804D2DBC = level;
}

// 0x8010EA18 sets konstant color 3, clearing the cached TEV state when the key changes.
void TevSetKColor3(int key, u8 r, u8 g, u8 b, u8 a) {
    if (lbl_804D4C24 != key) {
        lbl_804D4C24 = key;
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
    PSMTXConcat(lbl_8039EC50, m, m);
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
    if (lbl_804D4C28 != 0) {
        MemFree(lbl_804D4C28, "CubeTev.cpp", 253);
    }
    if (gTevBufB != 0) {
        MemFree(gTevBufB, "CubeTev.cpp", 256);
    }
    if (gTevBufC != 0) {
        MemFree(gTevBufC, "CubeTev.cpp", 259);
    }
    if (lbl_804D4C34 != 0) {
        MemFree(lbl_804D4C34, "CubeTev.cpp", 262);
    }
    if (lbl_804D4C38 != 0) {
        MemFree(lbl_804D4C38, "CubeTev.cpp", 265);
    }
    if (lbl_804D4C3C != 0) {
        MemFree(lbl_804D4C3C, "CubeTev.cpp", 268);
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

extern float lbl_804D2DB0;   // near distance of the effect projection
extern float lbl_804D2DB4;   // far distance
extern float lbl_804D4C20;
void TurfPlotPixel(u8* base, int width, int y, int x, u8 value);   // Turf.cpp

float __fabsf(float x);

// Square root through the reciprocal square root estimate. Retail has the paired-single asm block
// (lfs/ps_rsqrte/ps_res/stfs); kept in C while the unit does not fully match.
static inline float TevSqrt(float x) {
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres(__frsqrte(x));
    }
    return r;
}

// 0x8010F110 builds the effect lookup textures (depth, clamp ramp, radial ring and a 16x16 index map), clears
// the cached TEV state and loads the two post-transform matrices.
extern "C" void fn_8010F110(void) {   // called from other units, keeps its placeholder name
    int size;
    u8* buf;
    int depth;
    u32 i;
    u32 j;
    float v;
    float dx;
    float dy;
    float dist;
    int k;
    float near;
    float far;
    float range;
    float off;
    Mtx m;

    size = GXGetTexBufferSize(0x80, 0x100, GX_TF_I8, GX_FALSE, 0);
    buf = (u8*)MemAlloc(size, "CubeTev.cpp", 0x158);
    for (depth = 0x8000; depth < 0x10000; depth++) {
        int x = ((depth >> 8) & 0xFF) - 0x80;
        int y = depth & 0xFF;
        k = (int)(255.0f * (-64.0f / ((float)depth - 65536.0f)));
        if (k > 0xFF) {
            k = 0xFF;
        }
        if (k < 0) {
            k = 0;
        }
        TurfPlotPixel(buf, 0x80, y, x, k);
    }
    GXInitTexObj(&gTevTexObjs[0], buf, 0x80, 0x100, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&gTevTexObjs[0], GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(buf, size);
    lbl_804D4C34 = buf;

    size = GXGetTexBufferSize(8, 0x100, GX_TF_I8, GX_FALSE, 0);
    buf = (u8*)MemAlloc(size, "CubeTev.cpp", 0x1DF);
    for (i = 0; i < 0x100; i++) {
        for (j = 0; j < 8; j++) {
            v = (float)i / 255.0f;
            if (v < 0.0f) {
                v = 0.0f;
            }
            if (v > 1.0f) {
                v = 1.0f;
            }
            TurfPlotPixel(buf, 8, i, j, (int)(255.0f * v));
        }
    }
    GXInitTexObj(&gTevTexObjs[1], buf, 8, 0x100, GX_TF_I8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&gTevTexObjs[1], GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(buf, size);
    lbl_804D4C38 = buf;

    size = GXGetTexBufferSize(0x80, 0x80, GX_TF_I8, GX_FALSE, 0);
    buf = (u8*)MemAlloc(size, "CubeTev.cpp", 0x207);
    for (i = 0; i < 0x80; i++) {
        dy = (float)i - 128.0f;
        for (j = 0; j < 0x80; j++) {
            dx = (float)j - 128.0f;
            dist = TevSqrt(dy * dy + dx * dx) - 40.0f;
            if (dist < 0.0f) {
                v = 0.0f;
            } else {
                if (dist > 140.0f) {
                    dist = 140.0f;
                }
                v = fn_800A1394(90.0f * dist / 140.0f);
            }
            TurfPlotPixel(buf, 0x80, i, j, (int)(255.0f * v));
        }
    }
    GXInitTexObj(&gTevTexObjs[2], buf, 0x80, 0x80, GX_TF_I8, GX_MIRROR, GX_MIRROR, GX_FALSE);
    GXInitTexObjLOD(&gTevTexObjs[2], GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(buf, size);
    lbl_804D4C3C = buf;

    size = GXGetTexBufferSize(0x10, 0x10, GX_TF_I8, GX_FALSE, 0);
    buf = (u8*)MemAlloc(size, "CubeTev.cpp", 0x180);
    for (k = 0; k < 0x100; k++) {
        buf[((k << 3) & 0x18) + ((k << 4) & 0xC0) + ((k >> 2) & 0x20) + ((k >> 4) & 7)] = k;
    }
    GXInitTexObj(&gTevTexObjsLo[0], buf, 0x10, 0x10, GX_TF_I8, GX_CLAMP, GX_REPEAT, GX_FALSE);
    GXInitTexObjLOD(&gTevTexObjsLo[0], GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    DCFlushRange(buf, size);
    lbl_804D4C28 = buf;

    TevStateReset();

    near = lbl_804D2DB0;
    far = lbl_804D2DB4;
    off = lbl_804D4C20;
    range = far - near;
    PSMTXScale(m, 0.0f, 0.0f, 0.0f);
    m[0][2] = far / range;
    m[0][3] = far * near / range;
    m[1][2] = m[0][2] * off;
    m[1][3] = m[0][3] * off;
    m[2][2] = 1.0f;
    GXLoadTexMtxImm(m, 0x79, GX_MTX3x4);
    GXLoadTexMtxImm(lbl_8039EC50, 0x76, GX_MTX3x4);
}

// 0x8010F7C0 rebuilds the TEV program for the last feature mask, if one was set.
extern "C" void fn_8010F7C0(void) {   // called from other units, keeps its placeholder name
    if (lbl_804D2DC4 != -1) {
        fn_8010D258(lbl_804D2DC4);
    }
}

// 0x8010F7EC clears the cached TEV state (same body as TevResetCache).
extern "C" void fn_8010F7EC(void) {   // called from other units, keeps its placeholder name
    TevStateReset();
}
