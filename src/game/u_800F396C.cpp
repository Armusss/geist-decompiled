// u_800F396C.cpp: weather / sky effect controller (0x800F396C-0x800F6CFC; the stream player after it is u_800F73C8).
// Keeps the current weather type per zone slot (clear, cloud, rain, ...), ramps the effect
// parameters.  Names are descriptive guesses; unmatched
// against retail so far.  Of the large update and draw functions,
// fn_800F4F0C is not drafted.

#include <dolphin/gx.h>

typedef unsigned long u32;
typedef unsigned char u8;
typedef unsigned short u16;

extern "C" {
void fn_80088C10(int id, const char* name, int a, int b, int c, int d, int e, int f);
void fn_80088FB0(int id, int on);
void fn_80088F0C(int id, int on);
void fn_8009425C(void);
void fn_800F9468(int on);
float fn_800A1394(float x);
int fn_800C5E6C(void);
void fn_800F4EE0(void);
}
extern int lbl_804D2C70;
float fn_80017084(float x);
extern "C" double cos(double x);
extern "C" int rand(void);

extern int AssetFind(u32 a, u32 b);

extern int lbl_804D2C68;        // strength of the drip layers
extern int lbl_804D4A84;        // weather Mode
extern int lbl_804D4A88;        // weather ParamA
extern int lbl_804D4A8C;        // weather Flag
extern float lbl_804D4A90;      // weather Fade
extern void (*lbl_804D4A94)(int);  // called with lbl_804D4A98 once fade 3 ends
extern int lbl_804D4A98;        // weather ArgB
extern int lbl_804D4A68;        // weather AssetA
extern int lbl_804D4A6C;        // weather AssetB
extern int lbl_804D4A70;        // weather AssetC
extern int lbl_804D4A74;        // weather AssetD
extern int lbl_804D4A78;        // weather AssetE
extern int lbl_804D4A7C;        // weather AssetF
extern int lbl_804D4A80;        // weather Zero
static int sWeatherUnk[3];      // .bss 0x80457BD0
static int sZoneMode[4];        // .bss 0x80457BDC
static int sZoneCur[4][3];      // .bss 0x80457BEC
static int sZonePrev[4][3];     // .bss 0x80457C1C
extern u32 lbl_8039CDC8[42];    // weather TypeIds (asset hashes; compared unsigned)
extern int lbl_804D4AAC;        // weather Cur
extern int lbl_804D4AA4;        // weather UnkA4
extern int lbl_804D4190;        // weather Unk4190
extern float lbl_804D4ADC;      // weather Level
extern float lbl_804D4B2C;      // weather RainA
extern float lbl_804D4B30;      // weather RainB
extern float lbl_804D4B00;      // weather F00
extern float lbl_804D4AF8;      // weather F98
extern float lbl_804D4AF0;      // weather F90
extern float lbl_804D4AEC;      // weather F8C
extern float lbl_804D4AFC;      // weather F9C
extern float lbl_804D4AF4;      // weather F94
extern float lbl_804D2D18;      // weather Sq
extern float lbl_804D2CB8;      // weather Base
extern int lbl_804D4AB0;        // weather B0
extern int lbl_804D4B38;        // weather AssetG
extern int lbl_80457C4C[128];   // weather Table
extern int lbl_804D4B4C;        // weather Init
extern char lbl_804D4B50;       // weather InitDone
extern int lbl_804D2C74;        // weather Enabled
extern int gWideScreen;
extern int lbl_804D2C78;        // weather drawing switch passed to fn_800F9468
extern float lbl_804D2CA8;      // second frame counter's rate
extern int lbl_804D4AA0;        // weather frame counter (fn_800F4ACC scrolls with it)
extern int lbl_804D4AA8;        // scaled frame counter
extern int lbl_804D4B34;        // ripple table position
extern int lbl_804D4B08;        // tint of the full-screen quad (green, blue)
extern int lbl_804D4B0C;
extern int lbl_804D4B10;        // flash effect: start values of the count/colour ramps
extern int lbl_804D4B14;
extern int lbl_804D4B18;
extern int lbl_804D4B1C;
extern int lbl_804D2D24;        // overlay colour
extern int lbl_804D2D28;
extern int lbl_804D2D2C;
extern int lbl_804D2D30;        // tint red
extern int lbl_804D2D34;        // ramp endpoints
extern int lbl_804D2D38;
extern int lbl_804D2D3C;
extern float lbl_804D2D40;
extern float lbl_804D2D44;
extern int lbl_804D2D48;
extern int lbl_804D2D4C;
extern int lbl_804D2D50;
extern float lbl_804D2D54;
extern float lbl_804D2D58;
extern float lbl_804D2D5C;      // flash effect: times
extern float lbl_804D2D60;

extern "C" {
void fn_800947C4(int mode, float t);
void fn_80097DD0(int a, float f);
void fn_800983FC(u8 r, u8 g, u8 b);
void fn_80096B30(u8 r, u8 g, u8 b);
void fn_8009877C(int mode, int texArg, float a, float b);
void fn_80098FB4(int a, int b);
int fn_80010448(int id, int alpha);
int fn_80010330(int id, int alpha);
}
void Draw2DBegin(void);
void Draw2DEnd(void);


// 0x800F396C: switch to the clear-sky fade.
void WeatherSetClear(int a, int b) {
    if (lbl_804D4A84 == 3) {
        return;
    }
    lbl_804D4A84 = 3;
    lbl_804D4A90 = 1000.0f;
    lbl_804D4A94 = (void (*)(int))a;
    lbl_804D4A98 = b;
}

// 0x800F3994: switch to the fast fade.
void WeatherSetFast(void) {
    lbl_804D4A88 = 0x1000;
    lbl_804D4A84 = 4;
    lbl_804D4A90 = 150.0f;
    lbl_804D4A8C = 1;
}

// 0x800F39B8: switch to the default fade.
void WeatherSetDefault(void) {
    if (lbl_804D4A84 == 1) {
        return;
    }
    lbl_804D4A84 = 1;
    lbl_804D4A90 = 1000.0f;
    lbl_804D4A88 = 0;
}

// Pushes the current layer intensity (lbl_804D4A88) to the sky layers of the current weather variant.
// Inline evidence: retail repeats this whole block five times in fn_800F39E0.
static inline void WeatherApplyLayers(void) {
    switch (lbl_804D4A80) {
    case 0:
        fn_80088C10(lbl_804D4A68, "NODRAW", 0, 0, 0, 0x40, 0, 0);
        fn_80088C10(lbl_804D4A6C, "CLOUD", 18000, 0, lbl_804D4A88, 1, 1, lbl_804D4A7C);
        fn_80088C10(lbl_804D4A70, "CLOUD", 0x4844, 0, lbl_804D4A88, -1, -1, lbl_804D4A7C);
        fn_80088C10(lbl_804D4A74, "TDRIL", 8000, 14000, lbl_804D4A88, 4, 1, 0x1000);
        fn_80088FB0(lbl_804D4A68, 0);
        fn_80088FB0(lbl_804D4A6C, 1);
        fn_80088FB0(lbl_804D4A70, 1);
        fn_80088FB0(lbl_804D4A74, 1);
        break;
    case 1:
        fn_80088C10(lbl_804D4A68, "ALPHA", 0, 0, 0, lbl_804D4A88 * 64 / 4096, 0, 0);
        fn_80088C10(lbl_804D4A6C, "RIPPLE", 0x1000, 0, lbl_804D4A88, 0, 0, 0);
        fn_80088C10(lbl_804D4A70, "RIPPLE", 0x2000, 0, lbl_804D4A88, 0, 0, 0);
        fn_80088C10(lbl_804D4A74, "NODRAW", 0x800, 0x2000, 0, 0, 1, 0);
        fn_80088FB0(lbl_804D4A68, 0);
        fn_80088FB0(lbl_804D4A6C, 1);
        fn_80088FB0(lbl_804D4A70, 1);
        fn_80088FB0(lbl_804D4A74, 0);
        break;
    }
}

// 0x800F39E0: advances the current weather fade by `dt` and applies the layers.
extern "C" void fn_800F39E0(float dt) {
    switch (lbl_804D4A84) {
    case 4:
        lbl_804D4A90 -= dt;
        if (lbl_804D4A8C != 0) {
            if (lbl_804D4A90 < 0.0f) {
                lbl_804D4A8C = 0;
                lbl_804D4A90 = 150.0f;
            } else {
                lbl_804D4A88 = 4096.0f * lbl_804D4A90 / 150.0f;
                WeatherApplyLayers();
            }
        } else if (lbl_804D4A90 < 0.0f) {
            lbl_804D4A90 = 0.0f;
            lbl_804D4A88 = 0x1000;
            lbl_804D4A84 = 2;
            WeatherApplyLayers();
        } else {
            lbl_804D4A88 = 4096.0f * (150.0f - lbl_804D4A90) / 150.0f;
            WeatherApplyLayers();
        }
        break;
    case 5:
        lbl_804D4A90 -= dt;
        if (lbl_804D4A90 > 0.0f) {
            lbl_804D2C68 = __abs((int)(1024.0f * (float)cos(3.1415927f * lbl_804D4A90 / 5000.0f))) + 0xC00;
        } else {
            lbl_804D2C68 = 0x1000;
            lbl_804D4A84 = 2;
        }
        fn_80088C10(lbl_804D4A74, "TDRIL", 8000, 14000, lbl_804D4A88, 4, 1, lbl_804D2C68);
        fn_80088C10(lbl_804D4A78, "TDRIL", 12000, 18000, 0x1000, 4, 1, lbl_804D2C68);
        break;
    case 1:
        lbl_804D4A90 -= dt;
        if (lbl_804D4A90 < 0.0f) {
            lbl_804D4A90 = 0.0f;
            lbl_804D4A88 = 0x1000;
            lbl_804D4A84 = 2;
        } else if (lbl_804D4A90 > 850.0f) {
            if ((rand() & 7) > 2) {
                lbl_804D4A88 = 0x1000 - (rand() & 0xFF);
            } else {
                lbl_804D4A88 = 0;
            }
        } else {
            lbl_804D4A88 = 4096.0f * (1000.0f - lbl_804D4A90) / 1000.0f;
        }
        WeatherApplyLayers();
        break;
    case 3:
        lbl_804D4A90 -= dt;
        if (lbl_804D4A90 < 0.0f) {
            lbl_804D4A88 = 0;
            lbl_804D4A90 = 0.0f;
            if (lbl_804D4A94 != 0) {
                lbl_804D4A94(lbl_804D4A98);
                lbl_804D4A94 = 0;
                lbl_804D4A98 = 0;
            }
        } else {
            lbl_804D4A88 = 4096.0f * lbl_804D4A90 / 1000.0f;
        }
        WeatherApplyLayers();
        break;
    case 2:
        return;
    }
}

// 0x800F45F8: register the sky layers.
void WeatherInit(void) {
    lbl_804D4A68 = AssetFind(0xF2E2BEB8, 0x909F25F5);
    lbl_804D4A6C = AssetFind(0xF2E2BEB8, 0x897D991A);
    lbl_804D4A70 = AssetFind(0xF2E2BEB8, 0xCAC810DD);
    lbl_804D4A74 = AssetFind(0xF2E2BEB8, 0xF733FFE9);
    lbl_804D4A78 = AssetFind(0xF2E2BEB8, 0x19528D48);
    lbl_804D4A7C = AssetFind(0xF2E2BEB8, 0x981B2243);
    lbl_804D4A88 = 0x1000;
    lbl_804D4A84 = 2;
    lbl_804D4A80 = 0;
    lbl_804D4A90 = 0.0f;
    lbl_804D4A94 = 0;
    lbl_804D4A98 = 0;
    fn_80088C10(lbl_804D4A68, "NODRAW", 0, 0, 0, 0x40, 0, 0);
    fn_80088C10(lbl_804D4A6C, "CLOUD", 18000, 0, lbl_804D4A88, 1, 1, lbl_804D4A7C);
    fn_80088C10(lbl_804D4A70, "CLOUD", 0x4844, 0, lbl_804D4A88, -1, -1, lbl_804D4A7C);
    fn_80088C10(lbl_804D4A74, "TDRIL", 8000, 14000, lbl_804D4A88, 4, 1, 0x1000);
    fn_80088FB0(lbl_804D4A68, 0);
    fn_80088FB0(lbl_804D4A6C, 1);
    fn_80088FB0(lbl_804D4A70, 1);
    fn_80088FB0(lbl_804D4A74, 1);
    fn_80088F0C(lbl_804D4A68, 1);
    fn_80088F0C(lbl_804D4A6C, 1);
    fn_80088F0C(lbl_804D4A70, 1);
    fn_80088F0C(lbl_804D4A74, 1);
}

// 0x800F47D8 .. 0x800F484C: plain setters.
void WeatherSetRainA(float v) { lbl_804D4B2C = v; }
void WeatherSetRainB(float v) { lbl_804D4B30 = v; }
void WeatherResetF00(void) { lbl_804D4B00 = 1.0f; }
void WeatherSetF98(float v) { lbl_804D4AF8 = v; }
void WeatherSetF90(float v) { lbl_804D4AF0 = v; }
void WeatherSetF8C(float v) { lbl_804D4AEC = v; }

// 0x800F480C: squared fog factor.
void WeatherSetSq(float v) {
    lbl_804D2D18 = fn_800A1394(90.0f * v);
    lbl_804D2D18 = lbl_804D2D18 * lbl_804D2D18;
}

void WeatherSetBase(float v) { lbl_804D2CB8 = v; }
void WeatherSetB0(int v) { lbl_804D4AB0 = v; }

// Screen effects of the weather (u_80093BF0.cpp); the colour arguments are bytes (callers mask them).
extern "C" {
void fn_80097EF8(int a);
void fn_80096DD0(u8 r, u8 g, u8 b, u8 a);
void fn_800950C8(u8 r, u8 g, u8 b, u8 a, float scale);
void fn_80094F80(u8 r, u8 g, u8 b, u8 a, float scale);
void fn_80097CDC(float f);
void fn_8009775C(float x, float y, float z, int a, int b);
void fn_800957C4(u8 r, u8 g, u8 b, u8 a);
void fn_800980F8(int a, float f);
void fn_800956A4(u8 r, u8 g, u8 b, u8 a);
void fn_800946C8(void);
void fn_800944D8(void);
void fn_800945CC(void);
void fn_800943DC(void);
void fn_8009426C(u8 a, u8 b, u8 c, u8 d, u8 e, u8 f, u8 g, u8 h, u8 i);
}
extern int lbl_804D4AB4;        // weather effect selectors / switches
extern int lbl_804D4AB8;
extern int lbl_804D4ABC;
extern int lbl_804D4AC0;
extern int lbl_804D4AC4;
extern int lbl_804D4AC8;
extern int lbl_804D4ACC;
extern int lbl_804D4AD0;
extern int lbl_804D4AD4;
extern float lbl_804D4AD8;
extern int lbl_804D2C80;        // colour of the 0x800957C4 effect
extern int lbl_804D2C84;
extern int lbl_804D2C88;
extern int lbl_804D2C8C;
extern int lbl_804D2C90;        // colour of the 0x800956A4 effect
extern int lbl_804D2C94;
extern int lbl_804D2C98;
extern int lbl_804D2C9C;
extern int lbl_804D2CA0;        // 0x8009775C arguments
extern int lbl_804D2CA4;
extern float lbl_804D2CAC;
extern float lbl_804D2CB0;
extern float lbl_804D2CB4;

// 0x800F4854: applies the selected weather screen effects (once the one-time latch is set up).
void WeatherLatchInit(void) {
    if (lbl_804D4B50 == 0) {
        lbl_804D4B4C = 0;
        lbl_804D4B50 = 1;
    }
    if (lbl_804D2C74 == 0) {
        return;
    }
    if (lbl_804D4AB4 == 1) {
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
    }
    if (lbl_804D4AB4 == 2) {
        fn_80097EF8(0);
    }
    if (lbl_804D4AB8 == 1) {
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
    }
    if (lbl_804D4AB8 == 2) {
        fn_800950C8(0xFF, 0xFF, 0xFF, 0xFF, 1.0f / 60.0f);
    }
    if (lbl_804D4AB8 == 3) {
        fn_80094F80(0xFF, 0xFF, 0xFF, 0xFF, 1.0f / 60.0f);
    }
    if (lbl_804D4ABC != 0) {
        if (lbl_804D4B4C == 0) {
            lbl_804D4B4C = 1;
            fn_80097CDC(127.0f);
        }
        fn_8009775C(lbl_804D2CAC, lbl_804D2CB0, lbl_804D2CB4, lbl_804D2CA0, lbl_804D2CA4);
    } else {
        lbl_804D4B4C = 0;
    }
    if (lbl_804D4AC0 != 0) {
        fn_800957C4(lbl_804D2C80, lbl_804D2C84, lbl_804D2C88, lbl_804D2C8C);
    }
    if (lbl_804D4AC4 != 0) {
        fn_800980F8(0, lbl_804D4AD8);
    }
    if (lbl_804D4AC8 != 0) {
        fn_800956A4(lbl_804D2C90, lbl_804D2C94, lbl_804D2C98, lbl_804D2C9C);
    }
    if (lbl_804D4ACC == 1) {
        fn_800946C8();
    }
    if (lbl_804D4ACC == 2) {
        fn_800944D8();
    }
    if (lbl_804D4ACC == 3) {
        fn_800945CC();
    }
    if (lbl_804D4AD4 == 1) {
        fn_800943DC();
        fn_800944D8();
    }
    if (lbl_804D4AD4 == 2) {
        fn_800943DC();
    }
    if (lbl_804D4AD0 == 1) {
        fn_8009426C(0xC9, 0xB4, 0x9A, 0, 0, 0, 0x40, 0x40, 0x40);
    }
    if (lbl_804D4AD0 == 2) {
        fn_8009426C(0, 0, 0x10, 0xC8, 0xC8, 0xC8, 0x20, 0x20, 0x20);
    }
}

#define WEATHER_LERP(a, b, t) ((t) * (float)((b) - (a)) + (float)(a))
#define WEATHER_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

struct WeatherOffset {
    float x, y, z;
};

// 0x800F4ACC: draw the screen effects of the current camera zone's weather.
extern "C" void fn_800F4ACC(void) {
    int cam;
    int i;

    if (lbl_804D2C70 == 0) {
        return;
    }
    cam = fn_800C5E6C();
    switch (sZoneCur[cam][sZoneMode[cam]]) {
    case 0x16:
        if (lbl_804D2CB8 > 100.0f) {
            fn_800947C4(0, 0.01f * lbl_804D2CB8);
        }
        break;
    }
    if (sZoneMode[cam] == 2) {
        return;
    }
    if (lbl_804D4AF4 != 0.0f) {
        WeatherOffset offset;
        u8 r;
        u8 g;
        u8 b;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.5f * lbl_804D4AF4;
        fn_8009877C((int)&offset, 0, (float)lbl_804D4AA0 / 384.0f, 2.0f * lbl_804D4AF4);
        fn_800983FC(lbl_804D2D30, lbl_804D4B08, lbl_804D4B0C);
        b = lbl_804D2D2C;
        r = lbl_804D2D24;
        g = lbl_804D2D28;
        fn_80096B30((float)r * lbl_804D4AF4 + 255.0f * (1.0f - lbl_804D4AF4),
                    (float)g * lbl_804D4AF4 + 255.0f * (1.0f - lbl_804D4AF4),
                    (float)b * lbl_804D4AF4 + 255.0f * (1.0f - lbl_804D4AF4));
    }
    if (lbl_804D4AFC != 0.0f) {
        int x = (int)WEATHER_LERP(lbl_804D2D34, lbl_804D2D38, lbl_804D4AFC);
        float strength = lbl_804D4AFC * (lbl_804D2D44 - lbl_804D2D40) + lbl_804D2D40;
        int count = (int)WEATHER_LERP(lbl_804D4B10, lbl_804D2D3C, lbl_804D4AFC);
        fn_80098FB4(x, 0);
        for (i = 0; i < count; i++) {
            fn_80097DD0(0, strength);
        }
    }
    if (lbl_804D4B00 != 0.0f) {
        float t = (lbl_804D4B00 * lbl_804D2D60 - (lbl_804D2D60 - lbl_804D2D5C)) / lbl_804D2D5C;
        int x = (int)WEATHER_LERP(lbl_804D4B14, lbl_804D2D48, lbl_804D4B00);
        float strength = lbl_804D4B00 * (lbl_804D2D54 - lbl_804D2D58) + lbl_804D2D58;
        int count = (int)WEATHER_LERP(lbl_804D4B18, lbl_804D2D4C, lbl_804D4B00);
        int shade;
        t = WEATHER_CLAMP(t, 0.0f, 1.0f);
        shade = (int)WEATHER_LERP(lbl_804D4B1C, lbl_804D2D50, t);
        fn_80098FB4(x, 0);
        for (i = 0; i < count; i++) {
            fn_80097DD0(0, strength);
        }
        fn_800983FC(shade, shade, shade);
    }
}

// 0x800F4EE0
void fn_800F4EE0(void) {
    if (lbl_804D2C70 != 0) {
        fn_800C5E6C();
    }
}

// 0x800F60B8: type id of the current weather in a zone slot.
int WeatherGetTypeId(int zone, int slot) {
    return lbl_8039CDC8[sZoneCur[zone][slot]];
}

// 0x800F60E4: set the weather of a zone slot by type id.
void WeatherSetByTypeId(int zone, int slot, int id) {
    int i;
    lbl_804D4AA4 = 0;
    lbl_804D4190 = 0;
    for (i = 0; i < 42; i++) {
        if (id == lbl_8039CDC8[i]) {
            sZonePrev[zone][slot] = sZoneCur[zone][slot];
            sZoneCur[zone][slot] = i;
            if (zone == 0 && slot == 0) {
                lbl_804D4AAC = i;
            }
        }
    }
    if (id == lbl_8039CDC8[17]) {
        lbl_804D4ADC = 1000.0f;
    }
    fn_8009425C();
    if (sZoneCur[zone][slot] == 0x17) {
        fn_800F9468(1);
    } else {
        fn_800F9468(0);
    }
}

// 0x800F6228: change the mode of a zone.
void WeatherSetZoneMode(int zone, int mode) {
    if (mode != sZoneMode[zone]) {
        sZoneMode[zone] = mode;
        fn_8009425C();
    }
}

// 0x800F6264: advance the weather timers and ramps by dt frames.
extern "C" void fn_800F6264(float dt) {
    int frames = (int)dt;
    int i;
    int j;

    lbl_804D4AA0 += frames;
    lbl_804D4AA4 += frames;
    lbl_804D4AA8 += (int)(dt * lbl_804D2CA8);
    if (lbl_804D4AAC != sZoneCur[0][0]) {
        WeatherSetByTypeId(0, 0, lbl_8039CDC8[lbl_804D4AAC]);
    }
    if (lbl_804D4ADC > 0.0f) {
        lbl_804D4ADC -= (float)frames;
        if (lbl_804D4ADC <= 0.0f) {
            for (i = 0; i < 4; i++) {
                for (j = 0; j < 3; j++) {
                    if (sZoneCur[i][j] == 0x11) {
                        sZoneCur[i][j] = sZonePrev[i][j];
                    }
                }
            }
            lbl_804D4ADC = 0.0f;
        }
    }
    if (lbl_804D2C78 == 0) {
        fn_800F9468(0);
    }
    if (sZoneCur[0][sZoneMode[0]] == 0x1E) {
        float rain;
        lbl_804D4B34 = (lbl_804D4B34 + 1) % 128;
        rain = lbl_804D4B2C;
        if (rain < 0.0f) {
            lbl_80457C4C[lbl_804D4B34] = 0;
        } else {
            float wave = fn_80017084(0.025f * (float)lbl_804D4AA0);
            int height = (int)(96.0f * rain);
            lbl_804D4B2C *= 0.25f;
            lbl_80457C4C[lbl_804D4B34] = (int)(12.0f * wave + (float)height);
        }
    }
    if (lbl_804D4AF4 < lbl_804D4AF0) {
        lbl_804D4AF4 += 0.01f * dt;
        if (lbl_804D4AF4 > lbl_804D4AF0) {
            lbl_804D4AF4 = lbl_804D4AF0;
        }
    } else if (lbl_804D4AF4 > lbl_804D4AF0) {
        lbl_804D4AF4 -= 0.01f * dt;
        if (lbl_804D4AF4 < lbl_804D4AF0) {
            lbl_804D4AF4 = lbl_804D4AF0;
        }
    }
    if (lbl_804D4AFC < lbl_804D4AF8) {
        lbl_804D4AFC += 0.001f * dt;
        if (lbl_804D4AFC > lbl_804D4AF8) {
            lbl_804D4AFC = lbl_804D4AF8;
        }
    } else if (lbl_804D4AFC > lbl_804D4AF8) {
        lbl_804D4AFC -= 0.001f * dt;
        if (lbl_804D4AFC < lbl_804D4AF8) {
            lbl_804D4AFC = lbl_804D4AF8;
        }
    }
    if (lbl_804D4B00 > 0.0f) {
        lbl_804D4B00 -= dt / lbl_804D2D60;
        if (lbl_804D4B00 < 0.0f) {
            lbl_804D4B00 = 0.0f;
        }
    }
}

// 0x800F671C: build the 128-entry ripple table.
// Inline (rule b): retail starts the i * 16 induction as a copy of the counter's zero (`li r30,0; mr r29,r30`),
// the inline-local zero copy, and colours the counter above the strength-reduced temps (an inline local).
static inline void WeatherFillRipple(int* table) {
    int i;
    for (i = 0; i < 0x80; i++) {
        table[i] = (int)(12.0f * fn_80017084(0.025f * (float)(i * 16)));
    }
}

void WeatherBuildTable(void) {
    WeatherFillRipple(lbl_80457C4C);
    lbl_804D4B38 = AssetFind(0xF2E2BEB8, 0xCB11C7AF);
}

// 0x800F6804: clear all weather slots.
void WeatherReset(void) {
    int i;
    int j;
    for (i = 0; i < 4; i++) {
        sZoneMode[i] = 0;
        for (j = 0; j < 3; j++) {
            sZoneCur[i][j] = 0;
            sZonePrev[i][j] = 0;
        }
    }
    lbl_804D4AFC = 0.0f;
    lbl_804D4AF8 = 0.0f;
    lbl_804D4AF4 = 0.0f;
    lbl_804D4AF0 = 0.0f;
    lbl_804D4AAC = 0;
    lbl_804D2CB8 = 100.0f;
}

// One point of the ripple trace: position, white, and the fade along the trace in the texture coordinate.
#define RIPPLE_VERTEX(x, y, fade)                  \
    do {                                           \
        GXPosition3f32(x, y, 0.0f);                \
        GXColor4u8(0xFF, 0xFF, 0xFF, 0xFF);        \
        GXTexCoord2f32(0.0f, fade);                \
        GXTexCoord2f32(0.0f, 0.0f);                \
    } while (0)

// 0x800F68AC: draw the ripple table as a line trace across the screen, with a dot at its head.
extern "C" void fn_800F68AC(void) {
    int i;
    float head;
    float pos;

    Draw2DBegin();
    GXEnableTexOffsets(GX_TEXCOORD0, 1, 1);
    if (fn_80010448(lbl_804D4B38, 0) == 2) {
        fn_80010330(lbl_804D4B38, 0);
    }
    GXSetLineWidth(0x20, GX_TO_ONE);
    head = (float)lbl_804D4B34 * (1.0f / 128.0f);
    GXBegin(GX_LINESTRIP, GX_VTXFMT2, lbl_804D4B34 + 1);
    for (i = 0; i <= lbl_804D4B34; i++) {
        float x;
        float y;
        float s;
        pos = 1.0f - (float)i * (1.0f / 128.0f);
        x = gWideScreen ? 440.0f * pos + 110.0f : 570.0f * pos + 50.0f;
        y = (float)(lbl_80457C4C[i] + 210);
        s = fn_800A1394(90.0f * (1.0f - (head - (1.0f - pos))));
        RIPPLE_VERTEX(x, y, 0.6f * (s * (s * (s * s))));
    }
    GXBegin(GX_LINESTRIP, GX_VTXFMT2, 0x80 - (lbl_804D4B34 + 1));
    for (i = lbl_804D4B34 + 1; i < 0x80; i++) {
        float x;
        float y;
        float s;
        pos = 1.0f - (float)i * (1.0f / 128.0f);
        x = gWideScreen ? 440.0f * pos + 110.0f : 570.0f * pos + 50.0f;
        y = (float)(lbl_80457C4C[i] + 210);
        s = fn_800A1394(90.0f * (1.0f - pos - head));
        RIPPLE_VERTEX(x, y, 0.6f * (s * (s * (s * s))));
    }
    GXSetPointSize(0x40, GX_TO_ONE);
    GXBegin(GX_POINTS, GX_VTXFMT2, 1);
    pos = 1.0f - (float)lbl_804D4B34 * (1.0f / 128.0f);
    RIPPLE_VERTEX(gWideScreen ? 440.0f * pos + 110.0f : 570.0f * pos + 50.0f,
                  (float)(lbl_80457C4C[lbl_804D4B34] + 210), 0.0f);
    GXEnableTexOffsets(GX_TEXCOORD0, 0, 0);
    Draw2DEnd();
}
