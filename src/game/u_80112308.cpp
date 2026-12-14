// u_80112308.cpp: GX lighting / channel state cache (0x8010F850-0x80116B28).
// The first part (0x8010F850-0x80112308: effect clock/level, effect id lists, fn_80112158, fn_80112188) was moved
// here from CubeTev.cpp on 2026-12-13: those functions refer only to data at or after CubeTev's last data
// (.bss 0x8045E990 effect lists, which end exactly at this file's gLightsPool 0x8045EA78; .sbss 0x804D4C48..;
// .sdata 0x804D2DD0..; .sdata2 0x804D76B0..; .data 0x8039EC80), and fn_80112158/fn_80112188 read this file's
// gChanCur (0x8039ECC0) and light slot bitmap (0x8046B598). CubeTev's functions before 0x8010F850 use only
// lower addresses. The unit keeps its old name.
// Keeps a cached copy of the colour channel setup (lighting enable bits, ambient and material
// colours, colour sources) and pushes only the changes to GX; GfxSetMaterial applies a whole
// material description (and resets it when called with null).  Names are descriptive guesses;
// unmatched against retail so far.  Only the small helpers at the start of the file are drafted.

#include <dolphin/gx.h>

typedef unsigned long u32;
typedef unsigned char u8;

// Channel state defaults (0x8039ECA8) and current values (0x8039ECC0).
struct ChanState {
    int ambSrc0;            // 0x00
    int ambSrc1;            // 0x04
    GXColor ambColor;       // 0x08
    int matSrc0;            // 0x0C
    int matSrc1;            // 0x10
    GXColor matColor;       // 0x14
};
extern ChanState gChanDefaults;  // 0x8039ECA8
// Current values: two objects in retail (code addresses the material half from its own base, 0x8039ECCC).
struct ChanPart {
    int src0;               // 0x00 colour channel source
    int src1;               // 0x04 alpha channel source
    GXColor color;          // 0x08
};
extern ChanPart gAmbCur;         // 0x8039ECC0 ambient sources and colour
extern ChanPart gMatCur;         // 0x8039ECCC material sources and colour
// 0x8039ECD8: distance attenuation names (GX_DA_OFF..GX_DA_STEEP), no code reference in retail.
const char* gLightAttnNames[4] = {"Off", "Gentle", "Medium", "Steep"};
extern int gGfxApplied;          // 0x804D4C58
extern int gGfxWanted;           // 0x804D4C5C
extern int gGfxLightMask;        // 0x804D4C60
extern int gGfxUnk64;            // 0x804D4C64
extern int gGfxSpecular;         // 0x804D4C68
extern GXColor gGfxBlack;        // 0x804D2DF4
extern GXColor gGfxAmbient;      // 0x804D2DEC
extern GXColor gGfxMatDefault;   // 0x804D2DF0
extern int gGfxAmbientOnly;      // 0x804D2DE8

extern void GfxApplyChannels(void);   // 0x80114EC8
extern void GfxFlushState(void);      // 0x8010F7C0

// Caller-visible material description (0xE8 bytes or so); only the used fields are named.
struct GfxMaterial {
    int enable;             // 0x00
    int useAmb;             // 0x04
    int useSpec;            // 0x08
    u32 lightMask;          // 0x0C
    int unk10;              // 0x10
    int specular;           // 0x14
    int ambSrc0;            // 0x18
    int ambSrc1;            // 0x1C
    GXColor ambColor;       // 0x20
    int matSrc0;            // 0x24
    int matSrc1;            // 0x28
    GXColor matColor;       // 0x2C
};

// TODO (not drafted yet, 0x2CC bytes at 0x8010F850): texture upload helper
void GfxUndrafted_8010F850();

static float gTevTime;   // 0x804D4C48

// 0x8010FB1C stores the effect clock.
extern "C" void fn_8010FB1C(float t) {   // called from other units, keeps its placeholder name
    gTevTime = t;
}

// TODO (not drafted yet, 0x314 bytes at 0x8010FB24): effect setup helper
void GfxUndrafted_8010FB24();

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
void GfxUndrafted_8010FE6C();

extern "C" void fn_8011184C(void* p);

// 0x801113DC runs fn_8011184C on a non-null object.
extern "C" void fn_801113DC(void* p) {
    if (p != 0) {
        fn_8011184C(p);
    }
}

// TODO (not drafted yet, 0x250 bytes at 0x80111404): effect helper (called from other units)
void GfxUndrafted_80111404();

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
void GfxUndrafted_8011184C();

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

// 0x80112158 the current ambient colour while ambient-only lighting is applied, else null.
extern "C" GXColor* fn_80112158(void) {
    if (gGfxAmbientOnly != 0 && (gGfxApplied & 1)) {
        return &gAmbCur.color;
    }
    return 0;
}

// A light handed to fn_80112188 (this file's light objects).
struct TevLight {
    int type;          // 0x00: 0 takes two consecutive slots
    char pad4[0x38 - 4];
    int slot;          // 0x38: slot + 1, 0 when none
};
extern int gLightStats2[7];       // 0x8046B598 slot bitmap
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

// Luma of an RGB vector, clamped to 0..1.
float GfxLuma(float* rgb) {
    float v = rgb[0] * 0.299f + rgb[1] * 0.114f + rgb[2] * 0.587f;
    if (v < 0.0f) {
        v = 0.0f;
    }
    if (v > 1.0f) {
        v = 1.0f;
    }
    return v;
}

// 0x80112350: both lighting and ambient bits are set.
bool GfxLightingAmbientOn(void) {
    int r = 0;
    if ((gGfxApplied & 1) != 0 && (gGfxApplied & 8) != 0) {
        r = 1;
    }
    return r;
}

// 0x80112374: turn the channel-0/1 lighting enables on or off.
void GfxSetChannelEnables(int chan0, int chan1, int* out) {
    if (out != 0) {
        out[1] = chan0;
        out[2] = chan1;
    }
    if (chan0 != 0) {
        gGfxWanted |= 2;
    } else {
        gGfxWanted &= ~2;
    }
    if (chan1 != 0) {
        gGfxWanted |= 4;
    } else {
        gGfxWanted &= ~4;
    }
    if (gGfxApplied != gGfxWanted) {
        gGfxApplied = gGfxWanted;
        GfxApplyChannels();
        GfxFlushState();
    }
}

// 0x801123E4: turn the lighting enable on or off.
void GfxSetLightingEnable(int on, int* out) {
    int bits;
    if (out != 0) {
        *out = on;
    }
    bits = gGfxWanted & ~1;
    if (on != 0) {
        bits = gGfxWanted | 1;
    }
    gGfxWanted = bits;
    if (gGfxApplied != bits) {
        gGfxApplied = bits;
        GfxApplyChannels();
        GfxFlushState();
    }
}

// Is the cached material colour fully opaque or specular active?
inline int GfxBlendNeeded(void) {
    if (gMatCur.src1 == 0 && gMatCur.color.a < 0xFF) {
        return 1;
    }
    if (gGfxSpecular != 0) {
        return 1;
    }
    return 0;
}

// Colours compared as words (both are passed by value: retail copies each to the stack first).
inline int GfxColorNe(GXColor a, GXColor b) {
    return *(u32*)&a != *(u32*)&b;
}

// 0x8011243C: set the material colour of channel 0.
int GfxSetMatColor(GXColor* color, GfxMaterial* out) {
    if (out != 0) {
        out->matColor.r = color->r;
        out->matColor.g = color->g;
        out->matColor.b = color->b;
        out->matColor.a = color->a;
    }
    if (GfxColorNe(gMatCur.color, *color)) {
        gMatCur.color.r = color->r;
        gMatCur.color.g = color->g;
        gMatCur.color.b = color->b;
        gMatCur.color.a = color->a;
        if ((gGfxApplied & 8) != 0) {
            GXSetChanMatColor(GX_COLOR1, gGfxAmbient);
            GXSetChanMatColor(GX_ALPHA1, gMatCur.color);
        } else {
            GXSetChanMatColor(GX_COLOR0A0, gMatCur.color);
        }
    }
    return GfxBlendNeeded();
}

// 0x80112554: set the ambient colour of channel 0.
int GfxSetAmbColor(GXColor* color, GfxMaterial* out) {
    if (out != 0) {
        out->ambColor.r = color->r;
        out->ambColor.g = color->g;
        out->ambColor.b = color->b;
        out->ambColor.a = color->a;
    }
    if (GfxColorNe(gAmbCur.color, *color)) {
        gAmbCur.color.r = color->r;
        gAmbCur.color.g = color->g;
        gAmbCur.color.b = color->b;
        gAmbCur.color.a = color->a;
        if ((gGfxApplied & 8) == 0 && (gGfxApplied & 1) != 0 && (gGfxApplied & 2) != 0) {
            if (gGfxAmbientOnly == 0) {
                GXSetChanAmbColor(GX_COLOR0A0, gAmbCur.color);
            } else {
                GXColor c = {0, 0, 0, color->a};
                GXSetChanAmbColor(GX_COLOR0A0, c);
            }
        }
    }
    return GfxBlendNeeded();
}

// Push the colour channel setup (used by both functions below).
inline void GfxPushChanCtrl(void) {
    if ((gGfxApplied & 8) != 0) {
        GXSetChanCtrl(GX_ALPHA1, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)gMatCur.src1, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    } else if ((gGfxApplied & 1) != 0 && (gGfxApplied & 2) != 0) {
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, (GXColorSrc)gAmbCur.src0, (GXColorSrc)gMatCur.src0, gGfxLightMask,
                      GX_DF_CLAMP, GX_AF_SPOT);
        if (gGfxSpecular != 0) {
            GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, (GXColorSrc)gAmbCur.src1, (GXColorSrc)gMatCur.src1, gGfxSpecular,
                          GX_DF_CLAMP, GX_AF_SPOT);
        } else {
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, (GXColorSrc)gAmbCur.src1, (GXColorSrc)gMatCur.src1, GX_LIGHT_NULL,
                          GX_DF_NONE, GX_AF_NONE);
        }
    } else {
        GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)gMatCur.src0, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)gMatCur.src1, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    }
}

// 0x80112678: set the four colour-source selectors.
int GfxSetColorSrcs(int amb0, int amb1, int mat0, int mat1, GfxMaterial* out) {
    if (out != 0) {
        out->ambSrc0 = amb0;
        out->ambSrc1 = amb1;
        out->matSrc0 = mat0;
        out->matSrc1 = mat1;
    }
    if (gAmbCur.src0 != amb0 || gAmbCur.src1 != amb1 || gMatCur.src0 != mat0 || gMatCur.src1 != mat1) {
        gAmbCur.src0 = amb0;
        gAmbCur.src1 = amb1;
        gMatCur.src0 = mat0;
        gMatCur.src1 = mat1;
        GfxPushChanCtrl();
    }
    return GfxBlendNeeded();
}

// 0x8011284C: set the material sources and colour in one go.
int GfxSetSrcsAndColor(int* args, GfxMaterial* out) {
    int mat0 = args[0];
    int mat1 = args[1];
    int color = args[2];
    if (out != 0) {
        out->matSrc0 = mat0;
        out->matSrc1 = mat1;
        out->matColor = *(GXColor*)&color;
    }
    if (gMatCur.src0 != mat0 || gMatCur.src1 != mat1) {
        gMatCur.src0 = mat0;
        gMatCur.src1 = mat1;
        GfxPushChanCtrl();
    }
    if (*(int*)&gMatCur.color != color) {
        *(int*)&gMatCur.color = color;
        if ((gGfxApplied & 8) == 0) {
            GXSetChanMatColor(GX_COLOR0A0, gMatCur.color);
        } else {
            GXSetChanMatColor(GX_COLOR0, gGfxAmbient);
            GXSetChanMatColor(GX_ALPHA0, gMatCur.color);
        }
    }
    return GfxBlendNeeded();
}

// Per-frame light statistics and the light-array double buffer.
extern int gLightStats[7];       // 0x8046B5B4..0x8046B5CC
extern int gLightStats2[7];      // 0x8046B598..0x8046B5B0
extern int gLightsLoaded;        // 0x804D4C78
extern int gLightsDebug;           // 0x804D4C7C
extern int gLightsDisabled;        // 0x804D4C80
void ScreenPrintf(const char* fmt, ...);
extern int gLightsFrame;         // 0x804D4C70
extern int gLightsCalced;        // 0x804D4C74
extern u8* gLightsBuf;           // 0x804D4C6C
extern u8 gLightsPool[];         // 0x8045EA78
extern "C" void fn_801145FC(void);
extern "C" void fn_801140E8(int idx);
extern "C" void fn_8011498C(void);

// 0x80113A10: start a new lighting frame.
void GfxLightsBeginFrame(void) {
    gLightStats[0] = 0;
    gLightStats[1] = 0;
    gLightStats[2] = 0;
    gLightStats[3] = 0;
    gLightStats[4] = 0;
    gLightStats[5] = 0;
    gLightStats[6] = 0;
    if (gLightsDebug != 0) {
        ScreenPrintf("Lights Loaded %d (set %d)\n", gLightsCalced, gLightsFrame);
        ScreenPrintf("Lights Calced %d\n", gLightsLoaded);
    }
    gLightsLoaded = 0;
    gLightsCalced = 0;
    gLightsFrame = (gLightsFrame + 1) & 3;
    gLightsBuf = gLightsPool + gLightsFrame * 0x3200;
    GXSetArray((GXAttr)24, gLightsBuf, 0x40);
}

// 0x80113ACC: clear the second statistics block.
void GfxLightsClearStats(void) {
    gLightStats2[0] = 0;
    gLightStats2[1] = 0;
    gLightStats2[2] = 0;
    gLightStats2[3] = 0;
    gLightStats2[4] = 0;
    gLightStats2[5] = 0;
    gLightStats2[6] = 0;
}

// 0x80114040: allocate/look up a light by id (1..200); returns slot or -1.
int GfxLightSlot(int id) {
    if (gLightsDisabled != 0) {
        return -1;
    }
    int bit = id - 1;
    if (bit > -1 && bit < 200) {
        u32 mask = 1 << (bit & 0x1F);
        int word = bit / 32;
        if ((mask & gLightStats[word]) == 0) {
            gLightStats[word] |= mask;
            gLightsLoaded++;
            fn_801145FC();
            fn_801140E8(id - 1);
        }
        return id - 1;
    }
    return -1;
}

// 0x8011496C: thunk.
void GfxLightsFlush(void) {
    fn_8011498C();
}

extern int gFbA;                 // 0x804D4C94
extern int gFbB;                 // 0x804D4C98
extern int gFbC;                 // 0x804D4C88
extern int gFbD;                 // 0x804D4C8C
extern u8* gFbBase;              // 0x804D4C90
extern u8* gFbBase2;             // 0x804D4CA4
extern "C" u8* fn_802869DC(int size);
extern "C" void* fn_800A3990(void);
extern "C" void fn_800C7B14(void);
extern "C" float fn_8020D47C(void);
extern int MemFlagIsSet(void* flags, int bit);
extern void ConditionUpdateBit(void* flags, int bit, int on);

extern GXTexObj gFbTexObj;       // 0x8046B9D0
extern int gScreenWidth;         // 0x804D2568
extern int gScreenHeight;        // 0x804D256C

// 0x80115260: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into the IA8 copy texture.
extern "C" GXTexObj* fn_80115260(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = &gFbTexObj;
    GXInitTexObj(obj, gFbBase2, w, h, GX_TF_IA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_IA8, GX_FALSE);
    GXCopyTex(gFbBase2, clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

// 0x80115374: the same as an RGB565 texture.
extern "C" GXTexObj* fn_80115374(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = &gFbTexObj;
    GXInitTexObj(obj, gFbBase2, w, h, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(gFbBase2, clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

extern GXTexObj gFbTexObjs[32];  // 0x8046B5D0
extern u8* gFbLastPtr;           // 0x804D4C9C
extern int gFbLastSize;          // 0x804D4CA0

// Takes `size` bytes from the frame buffer pool, wrapping to the saved start once when the pool is full.
static inline void* GfxFbAlloc(int size) {
    if (gFbA + size > 0x14A000) {
        gFbA = gFbB;
        gFbC = gFbD;
        if (gFbA + size > 0x14A000) {
            return 0;
        }
    }
    gFbLastSize = size;
    gFbLastPtr = gFbBase + gFbA;
    gFbA += size;
    return gFbLastPtr;
}

// Next pool texture object, with a w x h image of format fmt in the pool; null when the pool is not set up or full.
static inline GXTexObj* GfxFbNewTex(int w, int h, GXTexFmt fmt) {
    GXTexObj* obj;
    void* image;
    if (gFbBase == 0) {
        return 0;
    }
    obj = &gFbTexObjs[gFbC++];
    if (gFbC >= 32) {
        gFbC = gFbD;
    }
    image = GfxFbAlloc(GXGetTexBufferSize(w, h, fmt, GX_FALSE, 0));
    if (image == 0) {
        return 0;
    }
    GXInitTexObj(obj, image, w, h, fmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return obj;
}

// 0x80115488: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into a new pool texture (GX_TF_IA8 from GX_TF_Z16).
extern "C" GXTexObj* fn_80115488(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = GfxFbNewTex(w, h, GX_TF_IA8);
    if (obj == 0) {
        return 0;
    }
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_Z16, GX_FALSE);
    GXCopyTex(GXGetTexObjData(obj), clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

// 0x8011566C: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into a new pool texture (GX_TF_I8 from GX_CTF_A8).
extern "C" GXTexObj* fn_8011566C(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = GfxFbNewTex(w, h, GX_TF_I8);
    if (obj == 0) {
        return 0;
    }
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_CTF_A8, GX_FALSE);
    GXCopyTex(GXGetTexObjData(obj), clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

// 0x80115850: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into a new pool texture (GX_TF_IA8 from GX_TF_IA8).
extern "C" GXTexObj* fn_80115850(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = GfxFbNewTex(w, h, GX_TF_IA8);
    if (obj == 0) {
        return 0;
    }
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_IA8, GX_FALSE);
    GXCopyTex(GXGetTexObjData(obj), clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

// 0x80115A34: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into a new pool texture (GX_TF_RGB565 from GX_TF_RGB565).
extern "C" GXTexObj* fn_80115A34(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = gScreenWidth;
    short h = gScreenHeight;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = GfxFbNewTex(w, h, GX_TF_RGB565);
    if (obj == 0) {
        return 0;
    }
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(GXGetTexObjData(obj), clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

// 0x80115E10: viewport rectangle as shorts.
void GfxGetViewportRect(short* out) {
    float vp[6];
    GXGetViewportv(vp);
    out[0] = (short)(int)vp[0];
    out[2] = (short)(int)vp[1];
    out[1] = (short)(int)(vp[0] + vp[2]);
    out[3] = (short)(int)(vp[1] + vp[3]);
}

// 0x80115EA0: roll the saved counters forward.
void GfxFbCommit(void) {
    gFbA = gFbB;
    gFbC = gFbD;
}

// 0x80115EB4: save or clear the counters.
void GfxFbSave(int keep) {
    if (keep != 0) {
        gFbB = gFbA;
        gFbD = gFbC;
        return;
    }
    gFbB = 0;
    gFbD = 0;
}

// 0x80115EE0: allocate the frame buffer pool.
void GfxFbInit(void) {
    gFbBase = fn_802869DC(0x14A000);
    gFbBase2 = gFbBase + 0xA5000;
    gFbA = 0;
    gFbB = 0;
    gFbD = 0;
}

struct CopyFilter {
    u8 aa;                  // 0x00
    u8 pattern[24];         // 0x01
    u8 vf;                  // 0x19
    u8 vfilter[7];          // 0x1A
};
extern CopyFilter gCopyFilters[];    // 0x8039ECE8

// 0x80115F28: select a copy filter preset.
void GfxSetCopyFilter(int i) {
    GXSetCopyFilter(gCopyFilters[i].aa, (u8(*)[2])gCopyFilters[i].pattern, gCopyFilters[i].vf, gCopyFilters[i].vfilter);
}

// Actor fields used by GfxOwnerBrightness and the look behaviour below.
struct LookActor {
    char pad0[0x268];
    int unk268;            // 0x268
    char pad26C[4];
    char conds[0x18];      // 0x270 condition bits / follow range
    int unk288;            // 0x288
};

// 0x80115F68: light brightness scale by owner type.
float GfxOwnerBrightness(u32 id) {
    switch ((int)(id >> 24)) {
    case 0x13: {
        LookActor* a = (LookActor*)fn_800A3990();
        if (a != 0) {
            if (MemFlagIsSet(a->conds, 0x18) != 0) {
                return 0.0f;
            }
            if (MemFlagIsSet(a->conds, 0x19) != 0) {
                return 0.5f;
            }
            return 1.0f;
        }
        return 0.0f;
    }
    case 1:
        fn_800C7B14();
        return fn_8020D47C();
    }
    return 0.0f;
}

// 0x8011600C: mark the player as lit / dark. Only the first float is read; the
// FearActor caller (fn_80048A34) passes (handle, -1, 1, v, v).
void GfxMarkPlayerLit(u32 handle, int arg1, int arg2, float v, float v2) {
    void* a = fn_800A3990();
    if (a != 0) {
        if (v < 1.0f) {
            ConditionUpdateBit((char*)a + 0x270, 0x19, 1);
        } else {
            ConditionUpdateBit((char*)a + 0x270, 0x18, 1);
        }
    }
}

// ---- Look/follow behaviour (0x80116078-0x80116B28): two states (0 idle, 1 following a target handle or a
// position) driven through the state table at 0x8039ED50; fn_80116814 gets/sets its properties.
struct Vec3 {
    float x;
    float y;
    float z;
};
struct LookData {
    int state;             // 0x00 current state
    int mode;              // 0x04 0 none, 1 position, 2 target handle
    float range;           // 0x08
    union {
        int target;        // 0x0C (mode 2)
        Vec3 pos;          // 0x0C (mode 1)
    } t;
};
struct LookBeh {
    char pad0[0xBC];
    int unkBC;             // 0xBC
    char padC0[0x18];
    void* update;          // 0xD8
    char padDC[4];
    LookData* data;        // 0xE0
};
typedef int (*LookStateFn)(LookActor* a, LookBeh* b);
struct LookState {
    LookStateFn enter;
    LookStateFn exit;
    LookStateFn update;
};
extern LookState gLookStates[2];   // 0x8039ED50
struct LookQuery {
    void* actor;
    char pad4[0x1C];
};

extern "C" int SendMsg(int to, int msg, void* data);   // 0x800265D4
void* VAlloc(int size);
void VFree(void* p);
void RangeResetPending(void* range);
void FollowSetTargetObj(void* range, void* obj);
void FollowSetTargetVec(void* range, Vec3* vec);
extern "C" void fn_800BBCA8(void* actor);
extern "C" int fn_800B26B8();
extern "C" void fn_800B261C(void* actor, int slot, void** target);
extern "C" int fn_800B1EF4(void* actor, int slot);
extern "C" void fn_800B1F20(void* actor, int slot);
extern "C" void fn_800B2418(float f, void* actor, int slot);
extern "C" int fn_800B22F8(void* actor, int slot);
extern "C" void fn_800B2454(void* actor, int slot);

// TODO (not drafted yet, 0x510 bytes at 0x80116078): state 1 update
extern "C" int fn_80116078(LookActor* a, LookBeh* b);

// 0x80116588 state 0 update (same code as u_80120D98's HazardTrackSlotStart).
extern "C" int fn_80116588(LookActor* a, LookBeh* b) {
    if (a == 0) {
        return 0;
    }

    int slot;
    LookData* d;
    void* target;

    d = b->data;
    slot = fn_800B26B8();
    fn_800B261C(a, slot, &target);
    if (slot == 1) {
        if (fn_800B1EF4(a, slot) == 0) {
            fn_800B1F20(a, slot);
            fn_800B2418(15000.0f, a, slot);
            a->unk268 = fn_800B22F8(a, slot);
            return 1;
        }
        fn_800B2454(a, slot);
    }
    if (d->mode != 0) {
        return 1;
    }
    return 0;
}

// 0x80116660 state 1 exit.
extern "C" int fn_80116660(LookActor* a, LookBeh* b) {
    RangeResetPending(a->conds);
    return 1;
}

// 0x80116688 state 0 exit.
extern "C" int fn_80116688(LookActor* a, LookBeh* b) {
    return 1;
}

// 0x80116690 state 1 enter: follow the target handle or the position.
extern "C" int fn_80116690(LookActor* a, LookBeh* b) {
    if (a == 0) {
        return 0;
    }
    LookData* d = b->data;
    d->state = 1;
    ConditionUpdateBit(a->conds, 3, 0);
    ConditionUpdateBit(a->conds, 4, 0);
    ConditionUpdateBit(a->conds, 0, 0);
    ConditionUpdateBit(a->conds, 6, 0);
    a->unk288 = 3;
    switch (d->mode) {
    case 0:
        break;
    case 2: {
        LookQuery q;
        SendMsg(d->t.target, 0x400, &q);
        FollowSetTargetObj(a->conds, q.actor);
        break;
    }
    case 1:
        FollowSetTargetVec(a->conds, &d->t.pos);
        break;
    }
    return 1;
}

// 0x8011676C state 0 enter.
extern "C" int fn_8011676C(LookActor* a, LookBeh* b) {
    if (a == 0) {
        return 0;
    }
    b->data->state = 0;
    ConditionUpdateBit(a->conds, 3, 0);
    ConditionUpdateBit(a->conds, 4, 0);
    ConditionUpdateBit(a->conds, 0, 0);
    ConditionUpdateBit(a->conds, 6, 0);
    a->unk288 = 0;
    return 1;
}

// 0x801167F8 message handler: nothing handled.
extern "C" int fn_801167F8(int msg) {
    switch (msg) {
    case 0xC14:
        return 0;
    }
    return 0;
}

// 0x80116814 gets (get != 0) or sets a property by hash: target handle, position, range.
extern "C" int fn_80116814(LookBeh* b, u32 hash, void* value, int get) {
    LookData* d = b->data;
    if (get == 0) {
        switch (hash) {
        case 0x0315C41D:
            d->t.target = *(int*)value;
            d->mode = 2;
            break;
        case 0x0329C15B:
            d->t.pos = *(Vec3*)value;
            d->mode = 1;
            break;
        case 0x033FA508:
            d->range = *(float*)value;
            break;
        default:
            return 0;
        }
    } else {
        switch (hash) {
        case 0x0315C41D:
            *(int*)value = d->t.target;
            break;
        case 0x0329C15B:
            *(Vec3*)value = d->t.pos;
            break;
        case 0x033FA508:
            *(float*)value = d->range;
            break;
        default:
            return 0;
        }
    }
    return 1;
}

// The state the behaviour should be in: 1 while it has something to follow.
static inline int LookWantedState(LookActor* a, LookBeh* b) {
    if (a == 0) {
        return 0;
    }
    if (b->data->mode != 0) {
        return 1;
    }
    return 0;
}

// 0x80116928 behaviour update: run the state, then switch states when needed.
extern "C" int fn_80116928(LookActor* a, void* bp) {
    if (a == 0) {
        return 0;
    }
    LookBeh* b = (LookBeh*)bp;
    LookData* d = b->data;
    if (b->unkBC != -1) {
        return 0;
    }
    if (gLookStates[d->state].update(a, b) != 0) {
        int want = LookWantedState(a, b);
        if (want != d->state) {
            if (gLookStates[d->state].exit(a, b) != 0) {
                gLookStates[want].enter(a, b);
            }
        }
    }
    return 1;
}

// 0x80116A40 frees the behaviour data.
extern "C" void fn_80116A40(LookActor* a, LookBeh* b) {
    if (a != 0) {
        VFree(b->data);
    }
}

// 0x80116A6C behaviour init.
extern "C" void fn_80116A6C(LookActor* a, void* bp) {
    if (a != 0) {
        LookBeh* b = (LookBeh*)bp;
        LookData* d = (LookData*)VAlloc(sizeof(LookData));
        if (d == 0) {
            b->data = 0;
            return;
        }
        b->update = (void*)fn_80116928;
        b->data = d;
        d->state = 0;
        d->mode = 0;
        d->t.target = -1;
        d->range = 1000.0f;
        fn_800BBCA8(a);
        RangeResetPending(a->conds);
        gLookStates[d->state].enter(a, b);
    }
}
