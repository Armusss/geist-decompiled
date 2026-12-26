// u_801E47D0.cpp (0x801E47D0-0x801E5B3C), split from the old u_801E241C range: the credits tip screens
// (CreditsTipReset/Update/Show callers) with .sbss 0x804D5240-0x804D5270 and .sdata 0x804D32A8-0x804D32F0.
// Boundary evidence: own .sdata2 pool 0x804D8E60-0x804D8E80 (0.0f 0x804D8E60, double 0x804D8E70); the next file
// has its own 0.0f at 0x804D8E80 (scan cut exactly at fn_801E5B3C).
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/string.h"
#include "game/msg.h"

extern "C" int SendMsg(int to, int msg, void* data);
int Fn800816B0(void);
void CreditsTipDraw(void);
void CreditsTipShow(int key);
int AssetFind(u32 table, u32 key);
const char* StrGetIndex(int index, u32* len);
void TextBegin(void);
void TextSetRect(int x0, int x1, int y0, int y1, int a, int b, int c, int d);
void TextSetStyle(int r, int g, int b, int a, int e, int f, int g2, int h, int i, int j, int k, int l);
void TextSetFlags(int a, int b);
void TextDraw(const char* text, u32 len);
extern "C" void fn_801E4BBC(void);
extern "C" void fn_801E58BC(int a, int pos, int len);
extern "C" float fn_800A1394(float x);
extern float lbl_804D32A8;
extern float lbl_804D32AC;
extern float lbl_804D32B4;
extern int gWideScreen;
extern int lbl_804D5248;
extern int lbl_804D5250;
extern u32 lbl_804D5254;
extern int lbl_804D32BC;
extern int lbl_804D32C0;
extern int lbl_804D32C4;
extern int lbl_804D32C8;
extern float lbl_804D32CC;
extern int lbl_804D32D0;

inline int Query(int target, int msg, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    return *(int*)&m.result;
}

void CreditsTipReset(void);
void CreditsTipUpdate(float dt);
void CreditsTipNop(void);

extern int lbl_804D5258;      // tips enabled
extern int lbl_804D525C;
extern int lbl_804D32B8;      // current tip, -1 = none
extern int lbl_804D5244;
extern float lbl_804D5240;    // tip timer
extern float lbl_804D32B0;
extern int lbl_804D524C;
extern float lbl_804D526C;
extern int lbl_804D32D4;      // box colour: r, g, b, a
extern int lbl_804D32D8;
extern int lbl_804D32DC;
extern int lbl_804D32E0;
extern int lbl_804D32E4;      // steps of one rounded corner
extern float lbl_804D32E8;    // corner radius
extern float lbl_804D32EC;    // outline width
extern int lbl_804D5260;      // outline colour: r, g, b
extern int lbl_804D5264;
extern int lbl_804D5268;

void Draw2DBegin(void);
void Draw2DEnd(void);
void DrawSetTexture(int texture);
void DrawVertex(u8 r, u8 g, u8 b, u8 a, float x, float y, float u, float v);
void DrawFlush(void);
void Draw3DBeginLineSimple(float width, int mode);
void DrawLine2D(float* p0, float* p1, u8 r0, u8 g0, u8 b0, u8 a0, u8 r1, u8 g1, u8 b1, u8 a1);
void DrawClearTexOffsets(void);
extern "C" float fn_800A1418(float x);   // cosine, in degrees

//@@801E47D0
extern "C" void fn_801E47D0(int on);
void fn_801E47D0(int on) {
    lbl_804D5258 = on;
}
//@@end
//@@801E47D8
extern "C" int fn_801E47D8(void);
int fn_801E47D8(void) {
    return lbl_804D32B8 != -1;
}
//@@end
//@@801E47F0
extern "C" void fn_801E47F0(int tip);
void fn_801E47F0(int tip) {
    if (lbl_804D5258 == 0 || (lbl_804D5258 != 0 && lbl_804D525C != 0)) {
        lbl_804D32B8 = tip;
        lbl_804D5244 = 4;
        lbl_804D5240 = lbl_804D32B0;
        lbl_804D524C = 0;
        lbl_804D525C = 0;
    }
}
//@@end
//@@801E4830
extern "C" void fn_801E4830(void);
void fn_801E4830(void) {
    CreditsTipReset();
}
//@@end
//@@801E4850
extern "C" void fn_801E4850(void);
void fn_801E4850(void) {
    if (Query(0x4B000000, 0x41E, 0xC6D2473B) != 0 || lbl_804D5248 != 0) {
        if (Fn800816B0() > -1) {
            CreditsTipDraw();
        }
        if (gWideScreen != 0) {
            lbl_804D32C4 = 23;
            lbl_804D32C0 = 316;
        } else {
            lbl_804D32C4 = 30;
            lbl_804D32C0 = 420;
        }
        if (lbl_804D32B8 != -1) {
            int x0 = lbl_804D32C4;
            int x1 = x0 + lbl_804D32C0;
            int y1 = lbl_804D32C8;
            int y0 = y1 - (int)lbl_804D32CC;

            fn_801E4BBC();
            TextBegin();
            TextSetRect(x0, x1, y0, y1, lbl_804D524C, lbl_804D5250, (int)fn_801E58BC, 0);
            TextSetStyle(255, 255, 255, (u8)lbl_804D32D0, lbl_804D32BC, 4, 0, 0, 0, 0, -2, 0);
            TextSetFlags(2, 0);
            if (lbl_804D5244 != 4 && lbl_804D5244 != 5) {
                const char* text = StrGetIndex(lbl_804D32B8, &lbl_804D5254);
                TextDraw(text, lbl_804D5254);
            }
        }
    }
}
//@@end
//@@801E4A14
extern "C" void fn_801E4A14(float dt);
void fn_801E4A14(float dt) {
    CreditsTipUpdate(dt);
    if (lbl_804D32B8 != -1) {
        lbl_804D5240 = (lbl_804D5240 - dt > 0.0f) ? lbl_804D5240 - dt : 0.0f;
    }
}
//@@end
//@@801E4A74
extern "C" void fn_80026660(int channel, int (*callback)(int, int, int), int unk);
extern "C" int fn_801E4AC4(int a, int b, int c);

extern "C" void fn_801E4A74(void);
void fn_801E4A74(void) {
    fn_80026660(0x59, fn_801E4AC4, 0);
    lbl_804D5244 = 0;
    lbl_804D32B8 = -1;
    lbl_804D5240 = 0.0f;
    lbl_804D526C = 0.0f;
    CreditsTipNop();
}
//@@end
//@@801E4AC4
extern "C" int fn_801E4AC4(int a, int msg, int data);
int fn_801E4AC4(int a, int msg, int data) {
    if (msg == 0xC14) {
        int key = *(int*)(data + 0xC);

        if (Fn800816B0() > -1) {
            CreditsTipShow(key);
            return 1;
        }
        if (key == (int)0xAA9CD166 || key == (int)0xA8FD5AA8) {
            CreditsTipShow(key);
        } else if (key == (int)0xB0A2D779) {
            lbl_804D5248 = 1;
        } else if (key == 0x35ECC5C0) {
            lbl_804D525C = 1;
        } else {
            int tip = AssetFind(0xBAA22E62, key);

            if (lbl_804D5258 == 0 || (lbl_804D5258 != 0 && lbl_804D525C != 0)) {
                lbl_804D32B8 = tip;
                lbl_804D5244 = 4;
                lbl_804D5240 = lbl_804D32B0;
                lbl_804D524C = 0;
                lbl_804D525C = 0;
            }
        }
        return 1;
    }
    return 0;
}
//@@end
// One triangle fan piece of the tip box, from the centre to the edge (x0, y0)-(x1, y1), and the outline of that edge.
// A macro and not an inline: retail works out x1/y1 only after the vertex x0/y0 is sent, and all eight copies share one
// pair of line end points.
#define DRAW_TIP_EDGE(x0, y0, x1, y1)                                                            \
    DrawSetTexture(-3);                                                                          \
    DrawVertex(lbl_804D32D4, lbl_804D32D8, lbl_804D32DC, lbl_804D32E0, cx, cy, 1.0f, 1.0f);      \
    DrawVertex(lbl_804D32D4, lbl_804D32D8, lbl_804D32DC, lbl_804D32E0, cx, cy, 1.0f, 1.0f);      \
    DrawVertex(lbl_804D32D4, lbl_804D32D8, lbl_804D32DC, lbl_804D32E0, x0, y0, 1.0f, 1.0f);      \
    DrawVertex(lbl_804D32D4, lbl_804D32D8, lbl_804D32DC, lbl_804D32E0, x1, y1, 1.0f, 1.0f);      \
    DrawFlush();                                                                                 \
    from[0] = x0;                                                                                \
    from[1] = y0;                                                                                \
    from[2] = 0.0f;                                                                              \
    to[0] = x1;                                                                                  \
    to[1] = y1;                                                                                  \
    to[2] = 0.0f;                                                                                \
    Draw3DBeginLineSimple(lbl_804D32EC, -3);                                                     \
    DrawLine2D(from, to, lbl_804D5260, lbl_804D5264, lbl_804D5268, 255, lbl_804D5260, lbl_804D5264, lbl_804D5268, 255); \
    DrawClearTexOffsets()

// Draws the rounded box behind the tip text as pieces of a fan around its centre: first the four straight edges, then
// the four corners together in lbl_804D32E4 steps.
void fn_801E4BBC(void) {
    int left = lbl_804D32C4;
    int right = left + lbl_804D32C0;
    float px;
    float py;
    float nx;
    float ny;
    float cx;
    float cy;
    float halfWidth;
    float halfHeight;
    float step;
    float angle;
    float from[3];
    float to[3];
    int i;

    Draw2DBegin();
    halfWidth = (right - left) / 2.0f;
    halfHeight = lbl_804D526C / 2.0f;
    cx = (right + left) / 2.0f;
    cy = lbl_804D32C8 - halfHeight;
    step = 90.0f / lbl_804D32E4;
    angle = 0.0f;

    px = lbl_804D32E8 * fn_800A1418(90.0f);
    py = lbl_804D32E8 * fn_800A1394(90.0f);
    DRAW_TIP_EDGE(cx + (px + halfWidth), cy + (py + halfHeight), cx + (-px - halfWidth), cy + (py + halfHeight));
    DRAW_TIP_EDGE(cx + (px + halfWidth), cy + (-py - halfHeight), cx + (-px - halfWidth), cy + (-py - halfHeight));

    px = lbl_804D32E8 * fn_800A1418(0.0f);
    py = lbl_804D32E8 * fn_800A1394(0.0f);
    DRAW_TIP_EDGE(cx + (px + halfWidth), cy + (py + halfHeight), cx + (px + halfWidth), cy + (-py - halfHeight));
    DRAW_TIP_EDGE(cx + (-px - halfWidth), cy + (py + halfHeight), cx + (-px - halfWidth), cy + (-py - halfHeight));

    for (i = 1; i <= lbl_804D32E4; i++) {
        angle += step;
        nx = lbl_804D32E8 * fn_800A1418(angle);
        ny = lbl_804D32E8 * fn_800A1394(angle);
        DRAW_TIP_EDGE(cx + (px + halfWidth), cy + (py + halfHeight), cx + (nx + halfWidth), cy + (ny + halfHeight));
        DRAW_TIP_EDGE(cx + (-px - halfWidth), cy + (py + halfHeight), cx + (-nx - halfWidth), cy + (ny + halfHeight));
        DRAW_TIP_EDGE(cx + (px + halfWidth), cy + (-py - halfHeight), cx + (nx + halfWidth), cy + (-ny - halfHeight));
        DRAW_TIP_EDGE(cx + (-px - halfWidth), cy + (-py - halfHeight), cx + (-nx - halfWidth), cy + (-ny - halfHeight));
        px = nx;
        py = ny;
    }
    Draw2DEnd();
}
//@@801E58BC
inline int Min(int a, int b) { return a > b ? b : a; }

void fn_801E58BC(int a, int pos, int len) {
    switch (lbl_804D5244) {
    case 1:
        if (0.0f == lbl_804D5240) {
            if (pos < len) {
                lbl_804D5244 = 2;
                lbl_804D5240 = lbl_804D32AC;
            } else {
                lbl_804D5244 = 5;
                lbl_804D5240 = lbl_804D32B4;
            }
        }
        lbl_804D5250 = lbl_804D5250 + 1;
        lbl_804D5250 = Min(lbl_804D5250, (int)lbl_804D5254);
        break;
    case 2: {
        float t = 1.0f - lbl_804D5240 / lbl_804D32AC;

        lbl_804D32D0 = 255.0f * (1.0f - fn_800A1394(180.0f * t));
        if (t >= 0.5f) {
            lbl_804D524C = pos;
            lbl_804D5244 = 3;
        }
        break;
    }
    case 3:
        lbl_804D32D0 = 255.0f * (1.0f - fn_800A1394(180.0f * (1.0f - lbl_804D5240 / lbl_804D32AC)));
        lbl_804D5250 = 1;
        if (0.0f == lbl_804D5240) {
            lbl_804D5244 = 1;
            lbl_804D5240 = lbl_804D32A8;
        }
        break;
    case 4: {
        float h = lbl_804D32CC;
        float lim = 1.0f - lbl_804D5240 / lbl_804D32B0;
        lim *= h;
        float v = lbl_804D526C;
        bool hit = v <= lim;

        if (hit) {
            lbl_804D526C = lim;
        }
        if (!hit) {
            lbl_804D5240 = lbl_804D32B0 * (1.0f - v / h);
        }
        if (0.0f == lbl_804D5240) {
            lbl_804D5244 = 1;
            lbl_804D5240 = lbl_804D32A8;
            lbl_804D5250 = 1;
        }
        break;
    }
    case 5: {
        float h = lbl_804D32CC;
        float lim = lbl_804D5240 / lbl_804D32B4 * h;
        float v = lbl_804D526C;
        bool hit = v >= lim;

        if (hit) {
            lbl_804D526C = lim;
        }
        if (!hit) {
            lbl_804D5240 = lbl_804D32B4 * (1.0f - v / h);
        }
        if (0.0f == lbl_804D5240) {
            lbl_804D5244 = 0;
            lbl_804D32B8 = -1;
            lbl_804D526C = 0.0f;
            lbl_804D5248 = 0;
        }
        break;
    }
    }
}
//@@end
