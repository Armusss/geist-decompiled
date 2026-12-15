// u_800F396C.cpp: weather / sky effect controller (0x800F396C-0x800F6CFC; the stream player after it is u_800F73C8).
// Keeps the current weather type per zone slot (clear, cloud, rain, ...), ramps the effect
// parameters.  Names are descriptive guesses; unmatched
// against retail so far.  Only the small helpers are drafted; the large update and draw
// functions (fn_800F39E0, fn_800F4ACC, fn_800F4F0C, fn_800F6264, fn_800F68AC, ...) are not.

typedef unsigned long u32;
typedef unsigned char u8;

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

extern int AssetFind(u32 a, u32 b);

extern int lbl_804D4A84;        // weather Mode
extern int lbl_804D4A88;        // weather ParamA
extern int lbl_804D4A8C;        // weather Flag
extern float lbl_804D4A90;      // weather Fade
extern int lbl_804D4A94;        // weather ArgA
extern int lbl_804D4A98;        // weather ArgB
extern int lbl_804D4A68;        // weather AssetA
extern int lbl_804D4A6C;        // weather AssetB
extern int lbl_804D4A70;        // weather AssetC
extern int lbl_804D4A74;        // weather AssetD
extern int lbl_804D4A78;        // weather AssetE
extern int lbl_804D4A7C;        // weather AssetF
extern int lbl_804D4A80;        // weather Zero
extern int lbl_80457BEC[][3];   // weather SlotA: current type per [zone*3 + slot]
extern int lbl_80457C1C[][3];   // weather SlotB: previous type
extern int lbl_80457BDC[];      // weather ZoneMode
extern int lbl_8039CDC8[];      // weather TypeIds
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


// 0x800F396C: switch to the clear-sky fade.
void WeatherSetClear(int a, int b) {
    if (lbl_804D4A84 == 3) {
        return;
    }
    lbl_804D4A84 = 3;
    lbl_804D4A90 = 1000.0f;
    lbl_804D4A94 = a;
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
void fn_80097DD0(int a, float f);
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

// 0x800F4EE0
void fn_800F4EE0(void) {
    if (lbl_804D2C70 != 0) {
        fn_800C5E6C();
    }
}

// 0x800F60B8: type id of the current weather in a zone slot.
int WeatherGetTypeId(int zone, int slot) {
    return lbl_8039CDC8[lbl_80457BEC[zone][slot]];
}

// 0x800F60E4: set the weather of a zone slot by type id.
void WeatherSetByTypeId(int zone, int slot, int id) {
    int i = 0;
    int* p = lbl_8039CDC8;
    int n = 14;
    lbl_804D4AA4 = 0;
    lbl_804D4190 = 0;
    do {
        if (id == p[0]) {
            lbl_80457C1C[zone][slot] = lbl_80457BEC[zone][slot];
            lbl_80457BEC[zone][slot] = i;
            if (zone == 0 && slot == 0) {
                lbl_804D4AAC = i;
            }
        }
        if (id == p[1]) {
            lbl_80457C1C[zone][slot] = lbl_80457BEC[zone][slot];
            lbl_80457BEC[zone][slot] = i + 1;
            if (zone == 0 && slot == 0) {
                lbl_804D4AAC = i + 1;
            }
        }
        if (id == p[2]) {
            lbl_80457C1C[zone][slot] = lbl_80457BEC[zone][slot];
            lbl_80457BEC[zone][slot] = i + 2;
            if (zone == 0 && slot == 0) {
                lbl_804D4AAC = i + 2;
            }
        }
        p += 3;
        i += 3;
        n--;
    } while (n != 0);
    if (id == lbl_8039CDC8[42]) {
        lbl_804D4ADC = 1000.0f;
    }
    fn_8009425C();
    if (lbl_80457BEC[zone][slot] == 0x17) {
        fn_800F9468(1);
    } else {
        fn_800F9468(0);
    }
}

// 0x800F6228: change the mode of a zone.
void WeatherSetZoneMode(int zone, int mode) {
    if (mode != lbl_80457BDC[zone]) {
        lbl_80457BDC[zone] = mode;
        fn_8009425C();
    }
}

// 0x800F671C: build the 128-entry ripple table.
void WeatherBuildTable(void) {
    int i;
    u32 ang = 0;
    int* p = lbl_80457C4C;
    for (i = 0; i < 0x80; i++) {
        float s = fn_80017084(0.025f * (float)(int)ang);
        *p = (int)(12.0f * s);
        p++;
        ang += 0x10;
    }
    lbl_804D4B38 = AssetFind(0xF2E2BEB8, 0xCB11C7AF);
}

// 0x800F6804: clear all weather slots.
void WeatherReset(void) {
    int i;
    for (i = 0; i < 4; i++) {
        lbl_80457BEC[i][0] = 0;
        lbl_80457C1C[i][0] = 0;
        lbl_80457BEC[i][1] = 0;
        lbl_80457C1C[i][1] = 0;
        lbl_80457BEC[i][2] = 0;
        lbl_80457C1C[i][2] = 0;
    }
    for (i = 0; i < 4; i++) {
        lbl_80457BDC[i] = 0;
    }
    lbl_804D4AFC = 0.0f;
    lbl_804D4AF8 = 0.0f;
    lbl_804D4AF4 = 0.0f;
    lbl_804D4AF0 = 0.0f;
    lbl_804D4AAC = 0;
    lbl_804D2CB8 = 100.0f;
}
