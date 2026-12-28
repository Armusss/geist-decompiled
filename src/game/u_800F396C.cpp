// u_800F396C.cpp: weather / sky effect controller (0x800F396C-0x800F6CFC; the stream player after it is u_800F73C8).
// Keeps the current weather type per zone slot (clear, cloud, rain, ...), ramps the effect
// parameters.  Names are descriptive guesses; unmatched
// against retail so far.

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
static int lbl_80457C4C[129];   // .bss 0x80457C4C: weather ripple table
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

struct WeatherOffset {
    float x, y, z;
};

extern "C" {
void fn_800947C4(int mode, float t);
void fn_80097DD0(int a, float f);
void fn_800983FC(u8 r, u8 g, u8 b);
void fn_80096B30(u8 r, u8 g, u8 b);
void fn_8009877C(const struct WeatherOffset* offset, int texArg, float time, float strength);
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

// Tints the screen by white faded towards (r, g, b) by t.
// Inline evidence: retail repeats this whole block in fn_800F4ACC and fn_800F4F0C, blue first each time.
static inline void WeatherTintBlend(u8 r, u8 g, u8 b, float t) {
    b = (int)((float)b * t + 255.0f * (1.0f - t));
    r = (int)((float)r * t + 255.0f * (1.0f - t));
    g = (int)((float)g * t + 255.0f * (1.0f - t));
    fn_80096B30(r, g, b);
}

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
    if (lbl_804D4AF4) {
        WeatherOffset offset;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.5f * lbl_804D4AF4;
        fn_8009877C(&offset, 0, (float)lbl_804D4AA0 / 384.0f, 2.0f * lbl_804D4AF4);
        fn_800983FC(lbl_804D2D30, lbl_804D4B08, lbl_804D4B0C);
        WeatherTintBlend(lbl_804D2D24, lbl_804D2D28, lbl_804D2D2C, lbl_804D4AF4);
    }
    if (lbl_804D4AFC) {
        int x = (int)WEATHER_LERP(lbl_804D2D34, lbl_804D2D38, lbl_804D4AFC);
        float strength = lbl_804D4AFC * (lbl_804D2D44 - lbl_804D2D40) + lbl_804D2D40;
        int count = (int)WEATHER_LERP(lbl_804D4B10, lbl_804D2D3C, lbl_804D4AFC);
        fn_80098FB4(x, 0);
        for (i = 0; i < count; i++) {
            fn_80097DD0(0, strength);
        }
    }
    if (lbl_804D4B00) {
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

extern "C" {
void fn_80093DE4(float t, int mode, int texArg);
void fn_80094030(void);
void fn_80094150(u8 alpha);
void fn_80094ABC(void);
void fn_80094BD4(void);
void fn_80094CEC(int r, int g, int b);
void fn_80094E20(float sx, float sy, float alpha);
void fn_80095210(u8 r, u8 g, u8 b, u8 a, float scale);
void fn_80095344(u8 r, u8 g, u8 b, u8 a, float scale);
void fn_80095490(void);
void fn_80095570(u8 r, u8 g, u8 b, u8 a, float scale);
void fn_800958CC(float time, u8 alpha);
void fn_80096C74(float a, float b);
void fn_80097FF0(int r, int g, int b, int a, int texArg);
void fn_80098244(int r, int g, int b);
void fn_8009863C(int a, float time, float strength);
void fn_800989AC(int source, float dx, float dy);
void fn_800770F8(struct Actor* player, float* outY, float* outX, float* outRate);
float fn_800A1418(float x);
void fn_800F68AC(void);
}
Actor* GetPlayer(void);

extern int lbl_804D2C7C;        // alpha of the 0x800958CC effect
extern int lbl_804D2CBC;        // shade before the blur passes, 0 = none
extern int lbl_804D2CC0;        // number of blur passes
extern int lbl_804D2CC4;        // tint colour
extern int lbl_804D2CC8;
extern int lbl_804D2CCC;
extern int lbl_804D2CD0;        // 0x80098FB4 argument
extern float lbl_804D2CD4;      // settings of the types 24, 28 and 34-37 (WeatherDrawCustom)
extern float lbl_804D2CD8;
extern float lbl_804D2CDC;
extern float lbl_804D2CE0;
extern int lbl_804D2CE4;
extern int lbl_804D2CE8;
extern int lbl_804D2CEC;
extern int lbl_804D2CF0;
extern int lbl_804D2CF4;
extern int lbl_804D2CF8;
extern int lbl_804D2CFC;
extern int lbl_804D2D00;        // settings of type 27
extern int lbl_804D2D04;
extern int lbl_804D2D08;
extern int lbl_804D2D0C;
extern float lbl_804D2D10;
extern float lbl_804D2D14;
extern int lbl_804D2D1C;        // colour the zone tint fades to (red, blue; green is lbl_804D4B04)
extern int lbl_804D2D20;
extern int lbl_804D4B04;
extern int lbl_804D2D64;        // settings of type 29
extern float lbl_804D2D68;
extern int lbl_804D4B20;
extern int lbl_804D4B24;
extern int lbl_804D4B28;
extern float lbl_804D4AE0;
extern int lbl_804D4AE4;
extern int lbl_804D4AE8;
extern int lbl_804D4B3C;        // type 28: time of the next change, and its one-time latch
extern char lbl_804D4B40;
extern int lbl_804D4B44;        // type 28: phase 0-3, and its one-time latch
extern char lbl_804D4B48;

// Draws the effect set up by lbl_804D2CD4-lbl_804D2CFC.
// Inline evidence: retail repeats this whole block five times in fn_800F4F0C.
static inline void WeatherDrawCustom(void) {
    fn_80096C74(lbl_804D2CD4, lbl_804D2CD8);
    for (int i = 0; i < lbl_804D2CE4; i++) {
        fn_80097DD0(0, lbl_804D2CDC);
    }
    if (lbl_804D4AE4 != 0) {
        fn_800950C8(0xFF, 0xFF, 0xFF, 0xFF, lbl_804D2CE0);
    }
    if (lbl_804D2CEC != 0) {
        fn_80098FB4(lbl_804D2CEC, 0);
    }
    if (lbl_804D2CF0 != 0) {
        fn_80096B30(lbl_804D2CF4, lbl_804D2CF8, lbl_804D2CFC);
    }
    for (int i = 0; i < lbl_804D2CE8; i++) {
        fn_800958CC((float)lbl_804D4AA8, 0xFF);
    }
}

// 0x800F4F0C: draws the full-screen effects of the current camera zone's weather type.
extern "C" void fn_800F4F0C(void) {
    int cam;
    int i;

    if (lbl_804D2C70 == 0) {
        return;
    }
    cam = fn_800C5E6C();
    if (sZoneMode[cam] != 2 && lbl_804D4AB0 == 1) {
        fn_800958CC((float)lbl_804D4AA8, lbl_804D2C7C);
    }
    switch (sZoneCur[cam][sZoneMode[cam]]) {
    case 2:
        fn_800983FC(lbl_804D2CBC, lbl_804D2CBC, lbl_804D2CBC);
        fn_80097DD0(0, 1.0f);
        fn_80096B30(lbl_804D2CC4, lbl_804D2CC8, lbl_804D2CCC);
        fn_80097DD0(0, 0.5f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        break;
    case 1:
        if (lbl_804D2CBC != 0) {
            fn_800983FC(lbl_804D2CBC, lbl_804D2CBC, lbl_804D2CBC);
        }
        if (lbl_804D4AE0) {
            fn_800980F8(0, lbl_804D4AE0);
        }
        if (lbl_804D2CC0 > 0) {
            fn_80097DD0(0, 1.0f);
        }
        fn_80096B30(lbl_804D2CC4, lbl_804D2CC8, lbl_804D2CCC);
        if (lbl_804D2CC0 > 1) {
            fn_80097DD0(0, 0.5f);
            for (i = 2; i < lbl_804D2CC0; i++) {
                fn_80097DD0(0, 0.6f);
            }
        }
        break;
    case 41:
        fn_80096B30(0x96, 0x96, 0xFF);
        if (lbl_804D2CBC != 0) {
            fn_800983FC(lbl_804D2CBC, lbl_804D2CBC, lbl_804D2CBC);
        }
        if (lbl_804D4AE0) {
            fn_800980F8(0, lbl_804D4AE0);
        }
        if (lbl_804D2CC0 > 0) {
            fn_80097DD0(0, 1.0f);
        }
        if (lbl_804D2CC0 > 1) {
            fn_80097DD0(0, 0.5f);
            for (i = 2; i < lbl_804D2CC0; i++) {
                fn_80097DD0(0, 0.6f);
            }
        }
        break;
    case 38:
        if (lbl_804D2CBC != 0) {
            fn_800983FC(lbl_804D2CBC, lbl_804D2CBC, lbl_804D2CBC);
        }
        if (lbl_804D4AE0) {
            fn_800980F8(0, lbl_804D4AE0);
        }
        if (lbl_804D2CC0 > 0) {
            fn_80097DD0(0, 1.0f);
        }
        fn_80096B30(lbl_804D2CC4, lbl_804D2CC8, lbl_804D2CCC);
        if (lbl_804D2CC0 > 1) {
            fn_80097DD0(0, 0.5f);
            for (i = 2; i < lbl_804D2CC0; i++) {
                fn_80097DD0(0, 0.6f);
            }
        }
        fn_800989AC(0, lbl_804D4B30, lbl_804D4B30);
        break;
    case 3:
        fn_800983FC(lbl_804D2CBC, lbl_804D2CBC, lbl_804D2CBC);
        fn_80097DD0(0, 1.0f);
        fn_80096B30(lbl_804D2CC4, lbl_804D2CC8, lbl_804D2CCC);
        fn_80097EF8(0);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        break;
    case 4:
        fn_800983FC(lbl_804D2CC4 / 4, lbl_804D2CC8 / 4, lbl_804D2CCC / 4);
        fn_80097EF8(0);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        break;
    case 5:
        fn_80098FB4(lbl_804D2CD0, 0);
        break;
    case 6:
        fn_80098FB4(lbl_804D2CD0, 0);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        break;
    case 10:
        fn_800983FC(0x40, 0x40, 0x40);
        fn_80097DD0(0, 1.0f);
        fn_800989AC(0, 5.0f, 5.0f);
        fn_80096B30(lbl_804D2CC4, lbl_804D2CC8, lbl_804D2CCC);
        fn_80097DD0(0, 0.5f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        break;
    case 11:
        fn_800983FC(0x40, 0x40, 0x40);
        fn_80097DD0(0, 1.0f);
        fn_80096B30(0x89, 0x86, 0x76);
        fn_80097DD0(0, 0.5f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80097DD0(0, 0.6f);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        break;
    case 12:
        fn_80094CEC(0xFF, 0xFA, 0xEB);
        fn_800950C8(0xFF, 0xFF, 0xFF, 0xFF, 1.0f / 40.0f);
        break;
    case 8:
        fn_80094BD4();
        break;
    case 9:
        fn_80094ABC();
        break;
    case 13:
        fn_80095570(0, 8, 0x10, 0xFF, 1.0f / 75.0f);
        break;
    case 14:
        fn_80095344(0x10, 0x10, 0x10, 0xFF, 1.0f / 175.0f);
        break;
    case 15:
        fn_800958CC((float)lbl_804D4AA8, lbl_804D2C7C);
        fn_800980F8(0, 1.0f);
        fn_800944D8();
        fn_80094150(0xA5);
        break;
    case 16:
        fn_800956A4(0x7E, 0xB4, 0xFF, 0xC0);
        break;
    case 17: {
        float shade;
        if (lbl_804D4ADC <= 600.0f) {
            shade = 256.0f * (lbl_804D4ADC / 600.0f);
            fn_80094BD4();
        } else {
            shade = 256.0f * ((1000.0f - lbl_804D4ADC) / 400.0f);
        }
        fn_800983FC(shade, shade, shade);
        break;
    }
    case 18:
        fn_80094030();
        break;
    case 19:
        fn_80096B30(0, 0xFF, 0);
        break;
    case 20:
        fn_800980F8(0, 1.0f);
        break;
    case 21:
        fn_80097FF0(0xCB, 0xD1, 0x7A, 0xFF, 0);
        break;
    case 7: {
        float x;
        float y;
        float rate;
        float t;
        fn_800770F8(GetPlayer(), &y, &x, &rate);
        x = 1.0f - (0.5f * fn_800A1418(180.0f * x) + 0.5f);
        rate = 1.0f - (0.5f * fn_800A1418(180.0f * rate) + 0.5f);
        t = 1.0f - (0.75f * rate + (0.5f * (1.0f - y) + 0.5f * x));
        t = WEATHER_CLAMP(t, 0.0f, 1.0f);
        fn_800983FC(0, 0xC, 0x18);
        fn_80094150((int)(180.0f * t));
        break;
    }
    case 39:
        fn_80096B30(0x80, 0xFF, 0xFF);
        fn_80097DD0(0, 0.6f);
        break;
    case 28:    // the custom effect, broken up by short flashes at random times
        if (lbl_804D4B40 == 0) {
            lbl_804D4B3C = 0;
            lbl_804D4B40 = 1;
        }
        if (lbl_804D4B48 == 0) {
            lbl_804D4B44 = 0;
            lbl_804D4B48 = 1;
        }
        if (lbl_804D4AA4 > 720) {
            switch (lbl_804D4B44) {
            case 0:
                lbl_804D4190 = 0;
                if (lbl_804D4AA4 > lbl_804D4B3C) {
                    lbl_804D4B3C = lbl_804D4AA4 + 100 + (rand() & 0x7F);
                    lbl_804D4B44 = 1;
                }
                break;
            case 1:
                lbl_804D4190 = 0;
                fn_80098244(0xFF, 0xC0, 0xFF);
                if (lbl_804D4AA4 > lbl_804D4B3C) {
                    lbl_804D4190 = 1;
                    lbl_804D4B3C = lbl_804D4AA4 + 500 + (rand() & 0xFF);
                    lbl_804D4B44 = 2;
                }
                return;
            case 2:
                lbl_804D4190 = 1;
                if (lbl_804D4AA4 > lbl_804D4B3C) {
                    lbl_804D4B3C = lbl_804D4AA4 + 100 + (rand() & 0x7F);
                    lbl_804D4B44 = 3;
                }
                break;
            case 3:
                lbl_804D4190 = 0;
                fn_80098244(0xC0, 0xFF, 0xC0);
                if (lbl_804D4AA4 > lbl_804D4B3C) {
                    lbl_804D4190 = 1;
                    lbl_804D4B3C = lbl_804D4AA4 + 350 + (rand() & 0x1FF);
                    lbl_804D4B44 = 0;
                }
                return;
            }
        } else {
            lbl_804D4B44 = lbl_804D4B3C = 0;
        }
        // fall through
    case 24:
        WeatherDrawCustom();
        break;
    case 25:
        fn_800980F8(0, 1.0f);
        fn_80096DD0(0xFF, 0xFF, 0xFF, 0xC0);
        fn_800943DC();
        break;
    case 26:
        if (0.0f != lbl_804D2D18) {
            float size = lbl_804D2D18 * fn_800A1394((float)(lbl_804D4AA0 * 360 / 2000));
            fn_80094E20(0.015 * size, 0.015 * size, 0.9f);
            fn_80094E20(0.01 * size, 0.01 * size, 0.95f);
            fn_80094E20(0.008 * size, 0.008 * size, 1.0f);
        }
        break;
    case 27:
        fn_80096B30(lbl_804D2D00, lbl_804D2D04, lbl_804D2D08);
        if (lbl_804D4AE8 != 0) {
            fn_80096C74(lbl_804D2D10, lbl_804D2D14);
            if (lbl_804D2D0C != 0) {
                fn_800946C8();
            }
        }
        break;
    case 29:
        fn_80095210(lbl_804D4B20, lbl_804D4B24, lbl_804D4B28, lbl_804D2D64, lbl_804D2D68);
        if (lbl_804D4B2C) {
            float size = fn_800A1394(90.0f * lbl_804D4B2C);
            fn_80094E20(0.015 * size, 0.015 * size, 0.9f);
            fn_80094E20(0.01 * size, 0.01 * size, 0.95f);
            fn_80094E20(0.008 * size, 0.008 * size, 1.0f);
        }
        break;
    case 30:
        fn_800F68AC();
        break;
    case 31:
        fn_80095490();
        fn_800946C8();
        break;
    case 32:
        if (lbl_804D4B2C) {
            if (lbl_804D4B2C > 0.8f) {
                int shade = (int)(255.0f * (5.0f * (lbl_804D4B2C - 0.8f)));
                fn_800983FC(shade, shade, shade);
            }
            fn_80093DE4(lbl_804D4B2C, lbl_804D4AA0, 0);
            lbl_804D4B2C *= 0.95;
            if (lbl_804D4B2C < 0.1f) {
                lbl_804D4B2C = 0.0f;
            }
        }
        break;
    case 33:
        if (lbl_804D4B2C) {
            fn_8009863C(0, (float)(lbl_804D4AA0 * 3), 0.005 * lbl_804D4B2C);
        }
        break;
    case 34:
        lbl_804D4190 = 1;
        WeatherDrawCustom();
        break;
    case 35:
        lbl_804D4190 = 0;
        fn_80098244(0xC0, 0xFF, 0xC0);
        WeatherDrawCustom();
        break;
    case 36:
        lbl_804D4190 = 0;
        fn_80098244(0xFF, 0xFF, 0xFF);
        WeatherDrawCustom();
        break;
    case 37:
        lbl_804D4190 = 0;
        WeatherDrawCustom();
        break;
    case 40:
        fn_80096B30(0x96, 0x96, 0xFF);
        break;
    }
    if (sZoneMode[cam] == 2) {
        return;
    }
    if (lbl_804D4AB0 == 2) {
        fn_800958CC((float)lbl_804D4AA8, lbl_804D2C7C);
    }
    if (lbl_804D4AEC) {
        WeatherOffset offset;
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.5f * lbl_804D4AEC;
        fn_8009877C(&offset, 0, (float)lbl_804D4AA0 / 512.0f, lbl_804D4AEC);
        WeatherTintBlend(lbl_804D2D1C, lbl_804D4B04, lbl_804D2D20, lbl_804D4AEC);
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
