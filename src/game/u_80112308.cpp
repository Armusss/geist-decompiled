// u_80112308.cpp: GX lighting / channel state cache (0x8010F850-0x80116B28).
// The first part (0x8010F850-0x80112308: effect clock/level, effect id lists, fn_80112158, fn_80112188) was moved
// here from CubeTev.cpp on 2026-12-13: those functions refer only to data at or after CubeTev's last data
// (.bss 0x8045E990 effect lists, which end exactly at this file's lbl_8045EA78 0x8045EA78; .sbss 0x804D4C48..;
// .sdata 0x804D2DD0..; .sdata2 0x804D76B0..; .data 0x8039EC80), and fn_80112158/fn_80112188 read this file's
// gChanCur (0x8039ECC0) and light slot bitmap (0x8046B598). CubeTev's functions before 0x8010F850 use only
// lower addresses. The unit keeps its old name.
// Keeps a cached copy of the colour channel setup (lighting enable bits, ambient and material
// colours, colour sources) and pushes only the changes to GX; GfxSetMaterial applies a whole
// material description (and resets it when called with null).  Names are descriptive guesses;
// every function has a draft, not all match yet.

#include <dolphin/gx.h>
#include <dolphin/os.h>
#include "game/types.h"
#include "game/msg.h"

struct Owner;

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
ChanState gChanDefaults = {1, 1, {0, 0, 0, 0xFF}, 1, 1, {0xFF, 0xFF, 0xFF, 0xFF}};  // 0x8039ECA8
// Current values: two objects in retail (code addresses the material half from its own base, 0x8039ECCC).
struct ChanPart {
    int src0;               // 0x00 colour channel source
    int src1;               // 0x04 alpha channel source
    GXColor color;          // 0x08
};
ChanPart lbl_8039ECC0 = {1, 1, {0, 0, 0, 0xFF}};              // gAmbCur: ambient sources and colour
ChanPart lbl_8039ECCC = {1, 1, {0xFF, 0xFF, 0xFF, 0xFF}};    // gMatCur: material sources and colour
// 0x8039ECD8: distance attenuation names (GX_DA_OFF..GX_DA_STEEP), no code reference in retail.
const char* gLightAttnNames[4] = {"Off", "Gentle", "Medium", "Steep"};
extern int lbl_804D4C58;          // gGfxApplied
extern int lbl_804D4C5C;           // gGfxWanted
extern int lbl_804D4C60;        // gGfxLightMask
extern int gGfxUnk64;            // 0x804D4C64
extern int lbl_804D4C68;         // gGfxSpecular
extern GXColor gGfxBlack;        // 0x804D2DF4
extern GXColor lbl_804D2DEC;      // gGfxAmbient
extern GXColor gGfxMatDefault;   // 0x804D2DF0
extern int lbl_804D2DE8;      // gGfxAmbientOnly

extern "C" void fn_80114EC8(void);    // applies the colour channel setup
extern "C" void fn_8010F7C0(void);      // 0x8010F7C0

// A hardware light of a material with the id it was built for.
struct TevLightObj {
    int id;             // 0x00: GX_LIGHT_NULL when unused
    GXLightObj obj;     // 0x04
    int index;          // 0x44: indexed load when >= 0
};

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
    GXColor matDefault;     // 0x30
    int unk34;              // 0x34
    int unk38;              // 0x38
    GXColor ambient;        // 0x3C
    TevLightObj lights[8];  // 0x40
};

// The viewer of a screen effect (only the fields read here).
struct TevFxViewer {
    char pad0[0x24];
    IVec3 pos;          // 0x24
    char pad30[0x15D4];
    int size;           // 0x1604: on-screen width the offsets are scaled to
};

// One on-screen effect marker.
struct TevFxMark {
    float x;            // 0x00: offset from the screen centre
    float y;            // 0x04
    int state;          // 0x08: 1 = shown this frame
    int active;         // 0x0C
    u32 tex;            // 0x10
    float alpha;        // 0x14
};

// Screen position, size and colour of a HUD element (HudLayout of u_8013CA38.cpp, filled by fn_8013EB40).
struct TevFxLayout {
    int x, y, w, h;         // 0x00
    u8 r, g, b, a;          // 0x10
};

// The viewer's markers, one group per effect kind, and the HUD element they are drawn on.
struct TevFxSlots {
    char pad0[0x38];
    int id;                 // 0x38
    char pad3C[0x14CC];
    int hudBlock[2];        // 0x1508
    char pad1510[0xE4];
    int hash;               // 0x15F4: texture group
    u32 level;              // 0x15F8
    TevFxLayout layout;     // 0x15FC
    int unk1610;            // 0x1610: cleared once the HUD block is ready
    int reset;              // 0x1614
    TevFxMark kind0;        // 0x1618
    TevFxMark kind2[4];     // 0x1630
    TevFxMark kind3[7];     // 0x1690
    TevFxMark kind1[8];     // 0x1738
    TevFxMark kind4[16];    // 0x17F8
    TevFxMark kind5[22];    // 0x1978
    TevFxMark extra;        // 0x1B88
};

extern "C" int SendMsg(int to, int msg, void* data);   // 0x800265D4
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
struct Actor;
void ActorGetMatrix(Mtx34* m, const Actor* a);
extern "C" int fn_802A1D04();
extern float lbl_804D2DD0;       // marker fade rate
extern float lbl_804D2DD4;       // squared range in split screen mode 3
extern float lbl_804D2DD8;       // squared range otherwise
extern int lbl_804D4C54;         // long marker range

extern "C" void* fn_800A3990(int id);
extern "C" int fn_80116E08(void* a);
struct Actor* PlayerGetPossessor(int id);
int PlayerInHost(Actor* a);
static float gTevTime;   // 0x804D4C48
static float gTevFxScale;            // 0x804D4C50

// Asks object `id` for an integer property.
static inline void TevFxQuery(u32* out, int id, u32 hash, int arg) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = arg;
    SendMsg(id, 0x41E, &q);
    *out = *(u32*)&q.result;
}

// 0x8010F850 places the marker of actor `target` around the viewer, within the current effect range.
extern "C" void fn_8010F850(TevFxViewer* o, TevFxMark* mark, int id, int target) {
    Vec3 d;
    Msg400 info;
    Mtx34 mtx;

    TevFxQuery(&mark->tex, id, 0x5ED5BF20, 2);
    if (mark->tex == 0xDAB503CE || mark->tex == 0xFFFFFFFF) {
        mark->active = 0;
        return;
    }
    SendMsg(target, 0x400, &info);
    float range = gTevFxScale;
    float range2 = range * range;
    TevFxViewer* a = (TevFxViewer*)info.actor;
    int dx = a->pos.x - o->pos.x;
    int dy = a->pos.y - o->pos.y;
    int dz = a->pos.z - o->pos.z;
    d.x = dx;
    d.y = dy;
    d.z = dz;
    float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
    if (dist2 > range2) {
        mark->active = 0;
        return;
    }
    d.z = 0.0f;
    ActorGetMatrix(&mtx, (Actor*)o);
    fn_800A0030(&d, &mtx, &d);
    d.z = 0.0f;
    if (fn_802A1D04() != 3 && d.y < 0.0f) {
        mark->active = 0;
        return;
    }
    mark->active = 1;
    float inv = 1.0f / range;
    d.x *= inv;
    d.y *= inv;
    d.z *= inv;
    float half = o->size * 0.5f;
    d.x *= half;
    d.y *= half;
    d.z *= half;
    mark->x = d.x;
    mark->y = d.y;
    if (fn_802A1D04() == 3) {
        mark->alpha += gTevTime * (lbl_804D2DD0 * (0.1f + (1.0f - dist2 / range2)));
        mark->alpha = (mark->alpha > 255.0f) ? -255.0f : mark->alpha;
    }
}

// 0x8010FB1C stores the effect clock.
extern "C" void fn_8010FB1C(float t) {   // called from other units, keeps its placeholder name
    gTevTime = t;
}

// 0x8010FB24 the same for an object that is its own target, with fixed split screen ranges.
extern "C" void fn_8010FB24(TevFxViewer* o, TevFxMark* mark, int id) {
    Vec3 d;
    Msg400 info;
    Mtx34 mtx;

    TevFxQuery(&mark->tex, id, 0x5ED5BF20, 2);
    if (mark->tex == 0xDAB503CE || mark->tex == 0xFFFFFFFF) {
        mark->active = 0;
        return;
    }
    SendMsg(id, 0x400, &info);
    TevFxViewer* a = (TevFxViewer*)info.actor;
    int dx = a->pos.x - o->pos.x;
    int dy = a->pos.y - o->pos.y;
    int dz = a->pos.z - o->pos.z;
    d.x = dx;
    d.y = dy;
    d.z = dz;
    float dist2 = d.x * d.x + d.y * d.y + d.z * d.z;
    float range = lbl_804D4C54 ? 8400.0f : gTevFxScale;
    if (dist2 > (fn_802A1D04() != 3 ? lbl_804D2DD8 : lbl_804D2DD4)) {
        mark->active = 0;
        return;
    }
    d.z = 0.0f;
    ActorGetMatrix(&mtx, (Actor*)o);
    fn_800A0030(&d, &mtx, &d);
    d.z = 0.0f;
    if (fn_802A1D04() != 3 && d.y < 0.0f) {
        mark->active = 0;
        return;
    }
    mark->active = 1;
    float inv = 1.0f / range;
    d.x *= inv;
    d.y *= inv;
    d.z *= inv;
    float half = o->size * 0.5f;
    d.x *= half;
    d.y *= half;
    d.z *= half;
    mark->x = d.x;
    mark->y = d.y;
    if (fn_802A1D04() == 3) {
        float t = dist2 / lbl_804D2DD4;
        if (t > 0.58f) {
            mark->alpha = 255.0f;
        } else {
            mark->alpha += gTevTime * ((0.001f + (1.0f - t)) * lbl_804D2DD0);
        }
        mark->alpha = (mark->alpha > 255.0f) ? -255.0f : mark->alpha;
    }
}

// The effect fields of the object handed to fn_8010FE38/fn_8010FE64.
struct TevFxOwner {
    char pad0[0x15F4];
    int hash;      // 0x15f4
    u32 level;     // 0x15f8
    char unk15FC[0x14];   // 0x15fc
};
// Per-level effect settings (0x8039EC80).
struct TevFxLevel {
    int w;         // 0x0: marker size on screen
    int h;         // 0x4
    float scale;   // 0x8
};
extern TevFxLevel lbl_8039EC80[3];   // gTevFxLevels

// 0x8010FE38 selects one of the three effect levels (larger values are ignored).
extern "C" void fn_8010FE38(TevFxOwner* o, u32 level) {   // called from other units, keeps its placeholder name
    if (level < 3) {
        o->level = level;
        gTevFxScale = lbl_8039EC80[o->level].scale;
    }
}

// 0x8010FE64 sets the effect's texture hash.
extern "C" void fn_8010FE64(TevFxOwner* o, int hash) {   // called from other units, keeps its placeholder name
    o->hash = hash;
}

extern "C" void fn_8011184C(void* p);
extern "C" int fn_800FC3B8(int id);
extern "C" int fn_800C5E6C(void);
extern "C" int fn_802A1E90(void);                             // screen layout
extern "C" float* fn_800FD424(int team);                      // RGBA colour of a team
extern "C" float fn_8013E988(void);                           // HUD fade
extern "C" int fn_8013EB40(u32 key, TevFxLayout* out);        // looks a HUD element up
int MinigameGetScratch();
int VarFindInt(unsigned long group, unsigned long def, unsigned long name);
int PlayerHud(Actor* player);
int PlayerTeam(int player);
int HudBlockReady(void* unused, int* block);
void GhostShotDrawSprite(int tex, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a, float u0, float v0, float u1,
                         float v1);
extern int gWideScreen;          // 0x804D4008
extern float gAspectScale;       // 0x804D2520
extern float lbl_804D2DDC;       // size falloff of the kind 4 markers
extern float lbl_804D2DE0;       // the same with the long marker range

extern "C" float __fabsf(float);
extern "C" double __fabs(double);

// Effect id lists, one per kind (fn_80111F58 adds, fn_80111DF4 removes; -1 = free slot).
static int gTevFxKind3[7];    // 0x8045E990
static int gTevFxKind2[4];    // 0x8045E9AC
static int gTevFxKind1[8];    // 0x8045E9BC
static int gTevFxKind4[16];   // 0x8045E9DC
static int gTevFxKind5[22];   // 0x8045EA1C
static int gTevFxKind0;          // 0x804D4C4C (kind 0: a single id)

// Fits a screen position to the display's aspect ratio (either pointer may be null). Inline in retail: the same block
// nine times in fn_8010FE6C, and the kind 4 loop tests the addresses of a marker's own fields for null.
static inline void TevFxAspect(float* x, float* y) {
    if (gAspectScale >= 1.0f) {
        if (x) {
            *x = 1.3333334f * (*x / gAspectScale);
        }
    } else {
        if (y) {
            *y = *y * gAspectScale / 1.3333334f;
        }
    }
}

// 0x8010FE6C draws the marker panel and every marker on it, coloured by team.
extern "C" void fn_8010FE6C(void* p) {
    TevFxSlots* o = (TevFxSlots*)p;
    float white[4];
    float grey[4];
    float single[4];
    float x;
    float y;
    float* color;
    float falloff;
    int mode = fn_802A1D04();

    if (fn_802A1D04() != 0 && MinigameGetScratch() != 0 && fn_800FC3B8(1) == 0) {
        return;
    }
    if (fn_800C5E6C() != -1 && (fn_802A1E90() == 5 || fn_802A1E90() == 1) && gWideScreen == 1 && fn_802A1D04() == 3) {
        lbl_804D4C54 = 1;
        falloff = lbl_804D2DE0;
    } else {
        lbl_804D4C54 = 0;
        falloff = lbl_804D2DDC;
    }

    int plain;      // object 0x4B000000's property 0x896F8C7F: no team colours for the host's side
    {
        QueryMsg q;
        q.hash = 0x896F8C7F;
        *(int*)&q.result = 0;
        q.unk8 = 0;
        SendMsg(0x4B000000, 0x41E, &q);
        plain = *(int*)&q.result;
    }
    if (mode == 3) {
        plain = 0;
    }
    int inHost = PlayerInHost((Actor*)o);
    if (o->reset == 1) {
        o->reset = 0;
        fn_8011184C(o);
    }

    float fade = fn_8013E988();
    fn_8013EB40(0x04A21AE6, &o->layout);
    if (o->kind0.state == 0) {
        o->kind0.state = 1;
    } else {
        float px;
        float py;
        int tex = VarFindInt(0x486A4EA9, o->hash, mode == 3 ? 0xC13BEEED : 0x5EBDED02);
        px = o->layout.x;
        py = o->layout.y;
        TevFxAspect(&px, &py);
        if (tex >= 0) {
            GhostShotDrawSprite(tex, (int)px, (int)py, o->layout.w, o->layout.h, o->layout.r, o->layout.g, o->layout.b,
                                (u8)(int)(o->layout.a * fade), 1.0f, 1.0f, 1.0f, 1.0f);
        }
    }

    for (int i = 0; i < 4; i++) {
        if (gTevFxKind2[i] != -1 && o->id != gTevFxKind2[i] && o->kind2[i].active == 1) {
            if (o->kind2[i].state == 0) {
                o->kind2[i].state = 1;
            }
            int tex = VarFindInt(0x486A4EA9, o->hash, o->kind2[i].tex);
            if (tex >= 0) {
                if (inHost != 0 && plain != 0) {
                    white[0] = 0.75f;
                    white[1] = 0.75f;
                    white[2] = 0.75f;
                    white[3] = 1.0f;
                    color = white;
                } else {
                    switch ((int)o->kind2[i].tex) {
                    case 0x010843B8:
                    case 0xA78FF993:
                        color = fn_800FD424(0);
                        break;
                    case 0xFF13CD01:
                    case 0x8EB9A32A:
                        color = fn_800FD424(1);
                        break;
                    case 0xB8343BCF:
                    case 0xEF89229C:
                        color = fn_800FD424(2);
                        break;
                    case 0x05C6D2AD:
                    case 0x69AC8DDE:
                        color = fn_800FD424(3);
                        break;
                    case 0x027AF47C:
                    case 0xC062204F:
                        color = fn_800FD424(4);
                        break;
                    case 0xF7D0EA64:
                    case 0x9F01CD67:
                        color = fn_800FD424(5);
                        break;
                    case 0x6D4CC9F5:
                    case 0xF2E57F96:
                        color = fn_800FD424(6);
                        break;
                    case 0x59F980AF:
                    case 0x9BCFA01C:
                        color = fn_800FD424(7);
                        break;
                    default:
                        color = fn_800FD424(PlayerTeam(PlayerHud((Actor*)o)));
                        break;
                    }
                }
                x = o->layout.x + (int)o->kind2[i].x;
                y = o->layout.y + (int)o->kind2[i].y;
                TevFxAspect(&x, &y);
                GhostShotDrawSprite(tex, (int)x, (int)y, lbl_8039EC80[o->level].w, lbl_8039EC80[o->level].h, (u8)(int)(255.0f * color[0]),
                                    (u8)(int)(255.0f * color[1]), (u8)(int)(255.0f * color[2]), (u8)(int)(190.0f * (color[3] * fade)), 1.0f, 1.0f,
                                    1.0f, 1.0f);
            }
        }
    }
    for (int i = 0; i < 7; i++) {
        if (gTevFxKind3[i] != -1 && o->kind3[i].active == 1) {
            if (o->kind3[i].state == 0) {
                o->kind3[i].state = 1;
            }
            int tex = VarFindInt(0x486A4EA9, o->hash, o->kind3[i].tex);
            if (tex >= 0) {
                if (inHost != 0 && plain != 0) {
                    white[0] = 0.75f;
                    white[1] = 0.75f;
                    white[2] = 0.75f;
                    white[3] = 1.0f;
                    color = white;
                } else {
                    switch ((int)o->kind3[i].tex) {
                    case 0x010843B8:
                    case 0xA78FF993:
                        color = fn_800FD424(0);
                        break;
                    case 0xFF13CD01:
                    case 0x8EB9A32A:
                        color = fn_800FD424(1);
                        break;
                    case 0xB8343BCF:
                    case 0xEF89229C:
                        color = fn_800FD424(2);
                        break;
                    case 0x05C6D2AD:
                    case 0x69AC8DDE:
                        color = fn_800FD424(3);
                        break;
                    case 0x027AF47C:
                    case 0xC062204F:
                        color = fn_800FD424(4);
                        break;
                    case 0xF7D0EA64:
                    case 0x9F01CD67:
                        color = fn_800FD424(5);
                        break;
                    case 0x6D4CC9F5:
                    case 0xF2E57F96:
                        color = fn_800FD424(6);
                        break;
                    case 0x59F980AF:
                    case 0x9BCFA01C:
                        color = fn_800FD424(7);
                        break;
                    default:
                        color = fn_800FD424(PlayerTeam(PlayerHud((Actor*)o)));
                        break;
                    }
                }
                x = o->layout.x + (int)o->kind3[i].x;
                y = o->layout.y + (int)o->kind3[i].y;
                TevFxAspect(&x, &y);
                GhostShotDrawSprite(tex, (int)x, (int)y, (int)(float)lbl_8039EC80[o->level].w,
                                    (int)(float)lbl_8039EC80[o->level].h, (u8)(int)(255.0f * color[0]),
                                    (u8)(int)(255.0f * color[1]), (u8)(int)(255.0f * color[2]), (u8)(int)(255.0f * (color[3] * fade)), 1.0f, 1.0f,
                                    1.0f, 1.0f);
            }
        }
    }
    if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
        for (int i = 0; i < 22; i++) {
            if (gTevFxKind5[i] != -1 && o->kind5[i].active == 1) {
                if (o->kind5[i].state == 0) {
                    o->kind5[i].state = 1;
                }
                white[0] = 0.75f;
                white[1] = 0.75f;
                white[2] = 0.75f;
                white[3] = 1.0f;
                int tex = VarFindInt(0x486A4EA9, o->hash, o->kind5[i].tex);
                x = o->layout.x + (int)o->kind5[i].x;
                y = o->layout.y + (int)o->kind5[i].y;
                TevFxAspect(&x, &y);
                GhostShotDrawSprite(tex, (int)x, (int)y, lbl_8039EC80[o->level].w, lbl_8039EC80[o->level].h, (u8)(int)(255.0f * white[0]),
                                    (u8)(int)(255.0f * white[1]), (u8)(int)(255.0f * white[2]), (u8)(int)(255.0f * (white[3] * fade)), 1.0f, 1.0f,
                                    1.0f, 1.0f);
            }
        }
    }
    for (int i = 0; i < 8; i++) {
        if (gTevFxKind1[i] != -1) {
            int tex = VarFindInt(0x486A4EA9, o->hash, o->kind1[i].tex);
            if (o->kind1[i].active == 1 && tex >= 0) {
                if (o->kind1[i].state == 0) {
                    o->kind1[i].state = 1;
                }
                switch ((int)o->kind1[i].tex) {
                case 0x188FEED7:
                    color = fn_800FD424(0);
                    break;
                case 0xFE19D120:
                    color = fn_800FD424(1);
                    break;
                case 0x0704EDEE:
                    color = fn_800FD424(2);
                    break;
                case 0x5FDBBEFD:
                    color = fn_800FD424(3);
                    break;
                case 0x0891A39B:
                    color = fn_800FD424(4);
                    break;
                case 0xA1900183:
                    color = fn_800FD424(5);
                    break;
                case 0xC41DE8B5:
                    color = fn_800FD424(6);
                    break;
                case 0x949BEF3B:
                    color = fn_800FD424(7);
                    break;
                default:
                    grey[0] = 0.5f;
                    grey[1] = 0.5f;
                    grey[2] = 0.5f;
                    grey[3] = 1.0f;
                    color = grey;
                    break;
                }
                x = o->layout.x + (int)o->kind1[i].x;
                y = o->layout.y + (int)o->kind1[i].y;
                TevFxAspect(&x, &y);
                GhostShotDrawSprite(tex, (int)x, (int)y, lbl_8039EC80[o->level].w, lbl_8039EC80[o->level].h, (u8)(int)(255.0f * color[0]),
                                    (u8)(int)(255.0f * color[1]), (u8)(int)(255.0f * color[2]), (u8)(int)(255.0f * (color[3] * fade)), 1.0f, 1.0f,
                                    1.0f, 1.0f);
            }
        }
    }
    for (int i = 0; i < 16; i++) {
        if (gTevFxKind4[i] != -1) {
            int tex = VarFindInt(0x486A4EA9, o->hash, 0x79032027);
            if (o->kind4[i].active == 1 && tex >= 0) {
                if (o->kind4[i].state == 0) {
                    o->kind4[i].state = 1;
                }
                x = o->layout.x + (int)o->kind4[i].x;
                y = o->layout.y + (int)o->kind4[i].y;
                TevFxAspect(&x, &y);
                TevFxAspect(&o->kind4[i].x, &o->kind4[i].y);
                // Markers shrink with the distance from the viewer.
                float dist2 = __fabsf(o->kind4[i].x * o->kind4[i].x + o->kind4[i].y * o->kind4[i].y);
                float scale = 1.5f - dist2 * falloff;
                scale = scale > 1.5f ? 1.5f : scale;
                GhostShotDrawSprite(tex, (int)x, (int)y, (int)(scale * lbl_8039EC80[o->level].w),
                                    (int)(scale * lbl_8039EC80[o->level].h), 0xE0, 0x10, 0x10,
                                    (u8)(int)(fade * (float)__fabs(o->kind4[i].alpha)), 1.0f, 1.0f, 1.0f, 1.0f);
            }
        }
    }
    if (gTevFxKind0 != -1 && o->extra.active == 1) {
        if (o->extra.state == 0) {
            o->extra.state = 1;
        }
        int tex = VarFindInt(0x486A4EA9, o->hash, o->extra.tex);
        if (tex >= 0) {
            if (inHost != 0 && plain != 0) {
                single[0] = 0.75f;
                single[1] = 0.75f;
                single[2] = 0.75f;
                single[3] = 1.0f;
                color = single;
            } else {
                switch ((int)o->extra.tex) {
                case 0x114F1979:
                    color = fn_800FD424(0);
                    break;
                case 0x6B4B4A10:
                    color = fn_800FD424(1);
                    break;
                case 0x21425B82:
                    color = fn_800FD424(2);
                    break;
                case 0xFAD5AC93:
                    color = fn_800FD424(3);
                    break;
                case 0x6BA1BC35:
                    color = fn_800FD424(4);
                    break;
                case 0xDBEC014D:
                    color = fn_800FD424(5);
                    break;
                case 0xE54B6BDB:
                    color = fn_800FD424(6);
                    break;
                case 0x154F7C95:
                    color = fn_800FD424(7);
                    break;
                case 0xEAFE2C46:
                    single[0] = 0.75f;
                    single[1] = 0.75f;
                    single[2] = 0.75f;
                    single[3] = 1.0f;
                    color = single;
                    break;
                default:
                    color = fn_800FD424(PlayerTeam(PlayerHud((Actor*)o)));
                    break;
                }
            }
            x = o->layout.x + (int)o->extra.x;
            y = o->layout.y + (int)o->extra.y;
            TevFxAspect(&x, &y);
            GhostShotDrawSprite(tex, (int)x, (int)y, lbl_8039EC80[o->level].w, lbl_8039EC80[o->level].h, (u8)(int)(255.0f * color[0]),
                                (u8)(int)(255.0f * color[1]), (u8)(int)(255.0f * color[2]), (u8)(int)(255.0f * (color[3] * fade)), 1.0f, 1.0f,
                                1.0f, 1.0f);
        }
    }
    if (o->unk1610 != 0 && HudBlockReady(o, o->hudBlock) != 0) {
        o->unk1610 = 0;
    }
}

// 0x801113DC runs fn_8011184C on a non-null object.
extern "C" void fn_801113DC(void* p) {
    if (p != 0) {
        fn_8011184C(p);
    }
}

// 0x80111404 clears the shown state of every marker slot.
extern "C" void fn_80111404(TevFxSlots* o) {
    int i;
    if (o->kind0.state == 1) {
        o->kind0.state = 0;
    }
    if (o->extra.state == 1) {
        o->extra.state = 0;
    }
    for (i = 0; i < 7; i++) {
        if (o->kind3[i].state == 1) {
            o->kind3[i].state = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (o->kind2[i].state == 1) {
            o->kind2[i].state = 0;
        }
    }
    for (i = 0; i < 8; i++) {
        if (o->kind1[i].state == 1) {
            o->kind1[i].state = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        if (o->kind4[i].state == 1) {
            o->kind4[i].state = 0;
        }
    }
    for (i = 0; i < 22; i++) {
        if (o->kind5[i].state == 1) {
            o->kind5[i].state = 0;
        }
    }
    o->reset = 1;
}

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

// The viewer as this function reads it, and the pieces of the other actors it looks at.
struct TevFxSelf {
    char pad0[0x38];
    u32 id;             // 0x38
};
struct TevFxGhost {
    char pad0[0xC];
    int unkC;
};
struct TevFxHost {
    char pad0[0x130];
    TevFxGhost* ghost;  // 0x130
};
struct TevFxLink {
    char pad0[0x38];
    int unk38;
};
struct TevFxPlayer {
    char pad0[0x26E4];
    TevFxLink* link;    // 0x26E4
    char pad26E8[0xB0];
    int unk2798;        // 0x2798
};

// 0x8011184C places every listed marker around the viewer.
extern "C" void fn_8011184C(void* p) {
    TevFxSlots* o = (TevFxSlots*)p;
    Msg400 info;
    u32 target;
    int flags;
    int flag;
    int i;

    SendMsg(((TevFxSelf*)p)->id, 0x400, &info);
    flags = info.flags;
    int single = gTevFxKind0;
    TevFxQuery(&target, single, 0x12868306, 2);
    if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
        for (i = 0; i < 22; i++) {
            if (gTevFxKind5[i] != -1) {
                SendMsg(gTevFxKind5[i], 0x400, &info);
                fn_8010FB24((TevFxViewer*)p, &o->kind5[i], gTevFxKind5[i]);
            }
        }
    }
    flag = flags & 1;
    for (i = 0; i < 4; i++) {
        int id = gTevFxKind2[i];
        if (id != -1 && (int)((TevFxSelf*)p)->id != id) {
            if (target == id) {
                o->kind2[i].active = 0;
            } else {
                SendMsg(id, 0x400, &info);
                if (info.f10 != 0.0f && (flag || (info.flags & 2))) {
                    if (fn_802A1D04() == 3) {
                        TevFxPlayer* pl = (TevFxPlayer*)PlayerGetPossessor(gTevFxKind2[i]);
                        if (pl->unk2798 == -1 && pl->link != 0 && pl->link->unk38 != 0) {
                            o->kind2[i].active = 0;
                        } else {
                            fn_8010FB24((TevFxViewer*)p, &o->kind2[i], gTevFxKind2[i]);
                        }
                    } else {
                        TevFxPlayer* pl = (TevFxPlayer*)PlayerGetPossessor(gTevFxKind2[i]);
                        u32 value;
                        TevFxQuery(&value, 0x4B000000, 0x896F8C7F, 0);
                        if ((int)value == 1 && pl->unk2798 == -1 && !PlayerInHost((Actor*)pl)) {
                            o->kind2[i].active = 0;
                        } else {
                            fn_8010FB24((TevFxViewer*)p, &o->kind2[i], gTevFxKind2[i]);
                        }
                    }
                } else {
                    o->kind2[i].active = 0;
                }
            }
        }
    }
    for (i = 0; i < 7; i++) {
        int id = gTevFxKind3[i];
        if (id != -1) {
            if (target == id) {
                o->kind3[i].active = 0;
            } else {
                SendMsg(id, 0x400, &info);
                if (info.f10 != 0.0f && (flag || (info.flags & 2))) {
                    if (fn_802A1D04() == 3) {
                        TevFxHost* a = (TevFxHost*)fn_800A3990(gTevFxKind3[i]);
                        TevFxGhost* g = a->ghost;
                        if (g != 0 && g->unkC == -1 && fn_80116E08(a)) {
                            o->kind3[i].active = 0;
                        } else {
                            fn_8010FB24((TevFxViewer*)p, &o->kind3[i], gTevFxKind3[i]);
                        }
                    } else {
                        TevFxHost* a = (TevFxHost*)fn_800A3990(gTevFxKind3[i]);
                        TevFxGhost* g = a->ghost;
                        u32 value;
                        TevFxQuery(&value, 0x4B000000, 0x896F8C7F, 0);
                        // Retail bug: a null `g` is read.
                        if ((int)value == 1 && (g != 0 || g->unkC == -1) && !fn_80116E08(a)) {
                            o->kind3[i].active = 0;
                        } else {
                            fn_8010FB24((TevFxViewer*)p, &o->kind3[i], gTevFxKind3[i]);
                        }
                    }
                } else {
                    o->kind3[i].active = 0;
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (gTevFxKind1[i] != -1) {
            fn_8010FB24((TevFxViewer*)p, &o->kind1[i], gTevFxKind1[i]);
        }
    }
    for (i = 0; i < 16; i++) {
        if (gTevFxKind4[i] != -1) {
            fn_8010FB24((TevFxViewer*)p, &o->kind4[i], gTevFxKind4[i]);
        }
    }
    single = gTevFxKind0;
    if (single != -1) {
        u32 value;
        TevFxQuery(&value, single, 0x029AE71B, 2);
        if (value == 0) {
            fn_8010FB24((TevFxViewer*)p, &o->extra, gTevFxKind0);
        } else if (((TevFxSelf*)p)->id != target) {
            fn_8010F850((TevFxViewer*)p, &o->extra, gTevFxKind0, target);
        } else {
            o->extra.active = 0;
        }
    }
}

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
    if (lbl_804D2DE8 != 0 && (lbl_804D4C58 & 1)) {
        return &lbl_8039ECC0.color;
    }
    return 0;
}

// A light handed to fn_80112188 (this file's light objects).
struct TevLight {
    int type;          // 0x00: 0 takes two consecutive slots
    char pad4[0x38 - 4];
    int slot;          // 0x38: slot + 1, 0 when none
};
extern int lbl_8046B598[7];       // gLightStats2: slot bitmap
extern TevLight* lbl_8046B278[];   // gLightSlots

// Reserves a run of free slots (of 200) in the bitmap: `bits` shifted to each position of a word; the first slot, or -1.
static inline int LightSlotsReserve(u32 bits, int positions, int limit) {
    int n;
    int w;
    int b;
    for (w = 0; w < 7; w++) {
        for (b = 0, n = w * 32; b < positions; n++, b++) {
            if (!((bits << b) & lbl_8046B598[w]) && n < limit) {
                lbl_8046B598[w] |= bits << b;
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
            lbl_8046B278[s] = l;
            lbl_8046B278[s + 1] = 0;
            l->slot = s + 1;
            return s + 1;
        }
    } else {
        s = LightSlotsReserve(1, 32, 200);
        if (s > -1) {
            lbl_8046B278[s] = l;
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
    if ((lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 8) != 0) {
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
        lbl_804D4C5C |= 2;
    } else {
        lbl_804D4C5C &= ~2;
    }
    if (chan1 != 0) {
        lbl_804D4C5C |= 4;
    } else {
        lbl_804D4C5C &= ~4;
    }
    if (lbl_804D4C58 != lbl_804D4C5C) {
        lbl_804D4C58 = lbl_804D4C5C;
        fn_80114EC8();
        fn_8010F7C0();
    }
}

// 0x801123E4: turn the lighting enable on or off.
void GfxSetLightingEnable(int on, int* out) {
    int bits;
    if (out != 0) {
        *out = on;
    }
    bits = lbl_804D4C5C & ~1;
    if (on != 0) {
        bits = lbl_804D4C5C | 1;
    }
    lbl_804D4C5C = bits;
    if (lbl_804D4C58 != bits) {
        lbl_804D4C58 = bits;
        fn_80114EC8();
        fn_8010F7C0();
    }
}

// Is the cached material colour fully opaque or specular active?
inline int GfxBlendNeeded(void) {
    if (lbl_8039ECCC.src1 == 0 && lbl_8039ECCC.color.a < 0xFF) {
        return 1;
    }
    if (lbl_804D4C68 != 0) {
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
    if (GfxColorNe(lbl_8039ECCC.color, *color)) {
        lbl_8039ECCC.color.r = color->r;
        lbl_8039ECCC.color.g = color->g;
        lbl_8039ECCC.color.b = color->b;
        lbl_8039ECCC.color.a = color->a;
        if ((lbl_804D4C58 & 8) != 0) {
            GXSetChanMatColor(GX_COLOR1, lbl_804D2DEC);
            GXSetChanMatColor(GX_ALPHA1, lbl_8039ECCC.color);
        } else {
            GXSetChanMatColor(GX_COLOR0A0, lbl_8039ECCC.color);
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
    if (GfxColorNe(lbl_8039ECC0.color, *color)) {
        lbl_8039ECC0.color.r = color->r;
        lbl_8039ECC0.color.g = color->g;
        lbl_8039ECC0.color.b = color->b;
        lbl_8039ECC0.color.a = color->a;
        if ((lbl_804D4C58 & 8) == 0 && (lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 2) != 0) {
            if (lbl_804D2DE8 == 0) {
                GXSetChanAmbColor(GX_COLOR0A0, lbl_8039ECC0.color);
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
    if ((lbl_804D4C58 & 8) != 0) {
        GXSetChanCtrl(GX_ALPHA1, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src1, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    } else if ((lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 2) != 0) {
        GXSetChanCtrl(GX_COLOR0, GX_ENABLE, (GXColorSrc)lbl_8039ECC0.src0, (GXColorSrc)lbl_8039ECCC.src0, lbl_804D4C60,
                      GX_DF_CLAMP, GX_AF_SPOT);
        if (lbl_804D4C68 != 0) {
            GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, (GXColorSrc)lbl_8039ECC0.src1, (GXColorSrc)lbl_8039ECCC.src1, lbl_804D4C68,
                          GX_DF_CLAMP, GX_AF_SPOT);
        } else {
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, (GXColorSrc)lbl_8039ECC0.src1, (GXColorSrc)lbl_8039ECCC.src1, GX_LIGHT_NULL,
                          GX_DF_NONE, GX_AF_NONE);
        }
    } else {
        GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src0, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src1, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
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
    if (lbl_8039ECC0.src0 != amb0 || lbl_8039ECC0.src1 != amb1 || lbl_8039ECCC.src0 != mat0 || lbl_8039ECCC.src1 != mat1) {
        lbl_8039ECC0.src0 = amb0;
        lbl_8039ECC0.src1 = amb1;
        lbl_8039ECCC.src0 = mat0;
        lbl_8039ECCC.src1 = mat1;
        GfxPushChanCtrl();
    }
    return GfxBlendNeeded();
}

// 0x8011284C: set the material sources and colour in one go.
int GfxSetSrcsAndColor(int* args, GfxMaterial* out) {
    int mat0 = args[0];
    int mat1 = args[1];
    GXColor color = *(GXColor*)&args[2];
    if (out != 0) {
        out->matSrc0 = mat0;
        out->matSrc1 = mat1;
        out->matColor = color;
    }
    if (lbl_8039ECCC.src0 != mat0 || lbl_8039ECCC.src1 != mat1) {
        lbl_8039ECCC.src0 = mat0;
        lbl_8039ECCC.src1 = mat1;
        GfxPushChanCtrl();
    }
    if (GfxColorNe(lbl_8039ECCC.color, color)) {
        lbl_8039ECCC.color = color;
        if ((lbl_804D4C58 & 8) != 0) {
            GXSetChanMatColor(GX_COLOR1, lbl_804D2DEC);
            GXSetChanMatColor(GX_ALPHA1, lbl_8039ECCC.color);
        } else {
            GXSetChanMatColor(GX_COLOR0A0, lbl_8039ECCC.color);
        }
    }
    return GfxBlendNeeded();
}

// 0x80112AB0 applies a material description; null restores the channel defaults.
int GfxSetMaterial(void* p) {
    GfxMaterial* m = (GfxMaterial*)p;
    int i;

    if (m != 0) {
        int bits = lbl_804D4C5C & ~1;
        if (m->enable != 0) {
            bits = lbl_804D4C5C | 1;
        }
        lbl_804D4C5C = bits;
        bits = lbl_804D4C5C & ~2;
        if (m->useAmb != 0) {
            bits = lbl_804D4C5C | 2;
        }
        lbl_804D4C5C = bits;
        bits = lbl_804D4C5C & ~4;
        if (m->useSpec != 0) {
            bits = lbl_804D4C5C | 4;
        }
        lbl_804D4C5C = bits;
        lbl_8039ECC0 = *(ChanPart*)&m->ambSrc0;
        lbl_8039ECCC = *(ChanPart*)&m->matSrc0;
        if (m->enable != 0) {
            lbl_804D4C60 = m->lightMask;
            gGfxUnk64 = m->unk10;
            lbl_804D4C68 = m->specular;
            gGfxMatDefault.r = m->matDefault.r;
            gGfxMatDefault.g = m->matDefault.g;
            gGfxMatDefault.b = m->matDefault.b;
            gGfxMatDefault.a = m->matDefault.a;
            bits = lbl_804D4C5C & ~8;
            if (m->unk38 != 0) {
                bits = lbl_804D4C5C | 8;
            }
            lbl_804D4C5C = bits;
            lbl_804D2DEC.r = m->ambient.r;
            lbl_804D2DEC.g = m->ambient.g;
            lbl_804D2DEC.b = m->ambient.b;
            lbl_804D2DEC.a = m->ambient.a;
            for (i = 0; i < 8; i++) {
                GXLightID id = (GXLightID)m->lights[i].id;
                if (id != GX_LIGHT_NULL) {
                    if (m->lights[i].index > -1) {
                        GXLoadLightObjIndx(m->lights[i].index, id);
                    } else {
                        GXLoadLightObjImm(&m->lights[i].obj, id);
                    }
                }
            }
        } else {
            lbl_804D4C60 = 0;
            gGfxUnk64 = 0;
            lbl_804D4C68 = 0;
            gGfxMatDefault.r = gGfxBlack.r;
            gGfxMatDefault.g = gGfxBlack.g;
            gGfxMatDefault.b = gGfxBlack.b;
            gGfxMatDefault.a = gGfxBlack.a;
            lbl_804D4C5C &= ~8;
            lbl_804D2DEC.r = gGfxBlack.r;
            lbl_804D2DEC.g = gGfxBlack.g;
            lbl_804D2DEC.b = gGfxBlack.b;
            lbl_804D2DEC.a = gGfxBlack.a;
        }
    } else {
        lbl_804D4C5C &= ~1;
        lbl_804D4C5C &= ~2;
        lbl_804D4C5C &= ~4;
        lbl_8039ECC0 = *(ChanPart*)&gChanDefaults.ambSrc0;
        lbl_8039ECCC = *(ChanPart*)&gChanDefaults.matSrc0;
        lbl_804D4C60 = 0;
        gGfxUnk64 = 0;
        lbl_804D4C68 = 0;
        gGfxMatDefault.r = gGfxBlack.r;
        gGfxMatDefault.g = gGfxBlack.g;
        gGfxMatDefault.b = gGfxBlack.b;
        gGfxMatDefault.a = gGfxBlack.a;
        lbl_804D4C5C &= ~8;
        lbl_804D2DEC.r = gGfxBlack.r;
        lbl_804D2DEC.g = gGfxBlack.g;
        lbl_804D2DEC.b = gGfxBlack.b;
        lbl_804D2DEC.a = gGfxBlack.a;
    }
    lbl_804D4C58 = lbl_804D4C5C;
    fn_80114EC8();
    fn_8010F7C0();
    return GfxBlendNeeded();
}

// Per-frame light statistics and the light-array double buffer.
extern int lbl_8046B5B4[7];       // gLightStats:..0x8046B5CC
extern int lbl_8046B598[7];      // 0x8046B598..0x8046B5B0
extern int lbl_804D4C78;        // gLightsLoaded
extern int lbl_804D4C7C;           // gLightsDebug
extern int gLightsDisabled;        // 0x804D4C80
void ScreenPrintf(const char* fmt, ...);
extern int lbl_804D4C70;         // gLightsFrame
extern int lbl_804D4C74;        // gLightsCalced
extern u8* lbl_804D4C6C;           // gLightsBuf
extern u8 lbl_8045EA78[];         // gLightsPool
struct TevLightParams;
extern GXColor lbl_804D2DF8;          // full ambient / material colour used by the channel setup
extern "C" void fn_80113AF4(TevLightObj* l, TevLightParams* p, int id, int useColor);
extern "C" void fn_80113DBC(TevLightObj* l, TevLightParams* p, int id, int useColor);
int GfxLightSlot(int id);
extern "C" void fn_801145FC(int idx);
extern "C" void fn_801140E8(int idx);
extern "C" void fn_8011498C(GXLightObj* obj, TevLightParams* p, int useColor);
extern "C" void fn_80114C4C(GXLightObj* obj, TevLightParams* p, int useColor);
void GfxLightsFlush(GXLightObj* obj, TevLightParams* p, int useColor);

// Parameters of one light as the file stores them.
struct TevLightParams {
    int type;           // 0x00: 0 specular (two slots), 1 point, 2 spot
    float dist;         // 0x04
    float spot;         // 0x08
    int useAlpha;       // 0x0C: the light also takes part in the alpha channel
    float color[4];     // 0x10
    Vec3 pos;           // 0x20
    Vec3 dir;           // 0x2C
    int slot;           // 0x38: hardware slot + 1 (fn_80112188), 0 when none
};
extern "C" void fn_80008F24(Vec3* in, Vec3* out);   // position transform
extern "C" void fn_80008EF0(Vec3* in, Vec3* out);   // direction transform
extern float lbl_804D2DFC;       // distance attenuation reference brightness
extern float lbl_804D2E00;
extern GXDistAttnFn lbl_804D2E04;
extern "C" double sqrt(double);

// Stand-in for the shared VecNormalize asm helper (game/vecnorm.h, as in u_800265C8): that helper may only be
// used once the unit fully matches. Returns the length.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    float len = 0.0f;

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        len = (float)sqrt(src->x * src->x + src->y * src->y + src->z * src->z);
        float inv = 1.0f / len;
        dst->x = src->x * inv;
        dst->y = src->y * inv;
        dst->z = src->z * inv;
    }
    return len;
}

static inline int TevColorByte(float f) {
    int v = (int)(255.0f * f);
    return ((v < 0 ? 0 : v) > 255) ? 255 : (v < 0 ? 0 : v);
}

// Colours the light from its parameters, or leaves it black.
static inline void TevLightColor(GXLightObj* obj, TevLightParams* p, int useColor) {
    if (useColor != 0) {
        GXColor c;
        c.r = TevColorByte(p->color[0]);
        c.g = TevColorByte(p->color[1]);
        c.b = TevColorByte(p->color[2]);
        c.a = TevColorByte(p->color[3]);
        GXInitLightColor(obj, c);
    } else {
        GXInitLightColor(obj, gGfxBlack);
    }
}

// Places the light at its transformed position.
static inline void TevLightPosition(GXLightObj* obj, TevLightParams* p) {
    Vec3 pos;
    pos.x = p->pos.x;
    pos.y = p->pos.y;
    pos.z = p->pos.z;
    fn_80008F24(&pos, &pos);
    GXInitLightPos(obj, pos.x, pos.y, pos.z);
}

// Aims a spot light along its transformed direction.
static inline void TevLightAim(GXLightObj* obj, TevLightParams* p) {
    Vec3 dir;
    dir.x = p->dir.x;
    dir.y = p->dir.y;
    dir.z = p->dir.z;
    fn_80008EF0(&dir, &dir);
    VecNormalize(&dir, &dir);
    GXInitLightDir(obj, dir.x, dir.y, dir.z);
}

// The same for a specular light.
static inline void TevLightSpecularAim(GXLightObj* obj, TevLightParams* p) {
    Vec3 dir;
    dir.x = p->dir.x;
    dir.y = p->dir.y;
    dir.z = p->dir.z;
    fn_80008EF0(&dir, &dir);
    VecNormalize(&dir, &dir);
    GXInitSpecularDir(obj, dir.x, dir.y, dir.z);
}

static inline void TevLightDistance(GXLightObj* obj, TevLightParams* p) {
    GXInitLightDistAttn(obj, p->dist * lbl_804D2DFC, lbl_804D2E00, lbl_804D2E04);
}

// A set of lights and the colours of the thing they shine on (ModelLights of u_8003CC90.cpp, ScrollItemAnim of
// u_800886C8.cpp).
struct TevLightSet {
    int useAmbient;         // 0x00
    GXColor ambient;        // 0x04
    int count;              // 0x08
    int useSpecular;        // 0x0C: with option 2, the first hardware light is a specular one along specDir
    GXColor specular;       // 0x10
    Vec3 specDir;           // 0x14
    TevLightParams lights[8];   // 0x20
};

// Sets a colour from its components. Inline in retail: fn_80112D84 loads the four components last to first before
// storing any of them, the order of by-value arguments of an inlined call.
static inline void GfxColorSet(GXColor* c, u8 r, u8 g, u8 b, u8 a) {
    c->r = r;
    c->g = g;
    c->b = b;
    c->a = a;
}

// The light's colour as the ambient colour of `out`.
static inline void GfxAmbientFromLight(GfxMaterial* out, TevLightParams* l) {
    out->ambient.r = TevColorByte(l->color[0]);
    out->ambient.g = TevColorByte(l->color[1]);
    out->ambient.b = TevColorByte(l->color[2]);
    out->ambient.a = TevColorByte(l->color[3]);
}

// 0x80112D84 builds the material of a light set (null: unlit). Option bits: 1 specular lights, 2 the set's own
// specular light, 4 point and spot lights, 0x10 only the first light, black, with its colour in the ambient colour,
// 0x20 vertex material colours, 0x40/0x80 full ambient from the register/vertices, 0x100 the set's ambient colour.
extern "C" void fn_80112D84(TevLightSet* set, int options, GfxMaterial* out, float specScale) {
    out->enable = 0;
    out->lightMask = 0;
    out->unk10 = 0;
    out->specular = 0;
    out->ambSrc0 = 1;
    out->ambSrc1 = 1;
    out->ambColor.r = lbl_804D2DF8.r;
    out->ambColor.g = lbl_804D2DF8.g;
    out->ambColor.b = lbl_804D2DF8.b;
    out->ambColor.a = lbl_804D2DF8.a;
    out->matSrc0 = 1;
    out->matSrc1 = 1;
    out->matColor.r = gGfxBlack.r;
    out->matColor.g = gGfxBlack.g;
    out->matColor.b = gGfxBlack.b;
    out->matColor.a = gGfxBlack.a;
    out->matDefault.r = gGfxBlack.r;
    out->matDefault.g = gGfxBlack.g;
    out->matDefault.b = gGfxBlack.b;
    out->matDefault.a = gGfxBlack.a;
    out->unk38 = 0;
    out->ambient.r = gGfxBlack.r;
    out->ambient.g = gGfxBlack.g;
    out->ambient.b = gGfxBlack.b;
    out->ambient.a = gGfxBlack.a;
    for (int i = 0; i < 8; i++) {
        out->lights[i].id = GX_LIGHT_NULL;
    }
    if (set == 0) {
        return;
    }

    out->enable = 1;
    out->useAmb = 1;
    out->useSpec = 0;
    if (options & 0x40) {
        out->ambSrc0 = 0;
        out->ambSrc1 = 0;
        out->ambColor.r = lbl_804D2DF8.r;
        out->ambColor.g = lbl_804D2DF8.g;
        out->ambColor.b = lbl_804D2DF8.b;
        out->ambColor.a = lbl_804D2DF8.a;
    } else if (options & 0x80) {
        out->ambSrc0 = 1;
        out->ambSrc1 = 1;
        out->ambColor.r = lbl_804D2DF8.r;
        out->ambColor.g = lbl_804D2DF8.g;
        out->ambColor.b = lbl_804D2DF8.b;
        out->ambColor.a = lbl_804D2DF8.a;
    } else if (options & 0x100) {
        out->ambSrc0 = 0;
        out->ambSrc1 = 0;
        GfxColorSet(&out->ambColor, set->ambient.r, set->ambient.g, set->ambient.b, set->ambient.a);
    } else if (set->useAmbient != 0) {
        out->ambSrc0 = 0;
        out->ambSrc1 = 0;
        out->ambColor.r = set->ambient.r;
        out->ambColor.g = set->ambient.g;
        out->ambColor.b = set->ambient.b;
        out->ambColor.a = set->ambient.a;
    } else {
        out->ambSrc0 = 0;
        out->ambSrc1 = 0;
        out->ambColor.r = lbl_804D2DF8.r;
        out->ambColor.g = lbl_804D2DF8.g;
        out->ambColor.b = lbl_804D2DF8.b;
        out->ambColor.a = lbl_804D2DF8.a;
    }
    if (options & 0x20) {
        out->matSrc0 = 1;
        out->matSrc1 = 1;
    } else if (options & 0x80) {
        out->matSrc0 = 0;
        out->matSrc1 = 1;
    } else {
        out->matSrc0 = 0;
        out->matSrc1 = 0;
    }
    out->matColor.r = gGfxBlack.r;
    out->matColor.g = gGfxBlack.g;
    out->matColor.b = gGfxBlack.b;
    out->matColor.a = gGfxBlack.a;
    float scale = specScale < 0.0f ? 0.0f : (specScale > 1.0f ? 1.0f : specScale);
    out->matDefault.r = (int)(set->specular.r * scale);
    out->matDefault.g = (int)(set->specular.g * scale);
    out->matDefault.b = (int)(set->specular.b * scale);
    out->matDefault.a = 0xFF;

    if (!(options & 0x10)) {
        TevLightParams* l;
        int count = set->count;
        int id = 1;
        int i = 0;
        int n = 0;
        if ((options & 2) && set->useSpecular != 0) {
            GXLightObj* obj = &out->lights[0].obj;
            out->unk10 |= 1;
            out->lights[0].index = -0x20;
            out->lights[0].id = GX_LIGHT0;
            GXInitLightColor(obj, gGfxBlack);
            Vec3 dir;
            dir.x = set->specDir.x;
            dir.y = set->specDir.y;
            dir.z = set->specDir.z;
            fn_80008EF0(&dir, &dir);
            VecNormalize(&dir, &dir);
            GXInitSpecularDir(obj, dir.x, dir.y, dir.z);
            GXInitLightAttn(obj, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
            GXInitLightAttn(obj, 0.0f, 0.0f, 1.0f, 24.0f, 0.0f, -23.0f);
            id <<= 1;
            n = 1;
        }
        // Retail bug: a light of an unknown type is never skipped, so the loop would not end.
        for (;;) {
            if (id >= 0x100 || i >= count) {
                break;
            }
            l = &set->lights[i];
            TevLightObj* light = &out->lights[n];
            lbl_804D4C74++;
            light->index = -0x20;
            switch (l->type) {
            case 0:
                if (options & 1) {
                    out->lightMask |= id;
                    if (l->useAlpha != 0) {
                        out->specular |= id;
                    }
                    light->index = GfxLightSlot(l->slot);
                    if (light->index > -1) {
                        light->id = id;
                    } else {
                        fn_80113DBC(light, l, id, 1);
                        lbl_804D4C78++;
                    }
                    id <<= 1;
                    n++;
                }
                i++;
                break;
            case 1:
                if (options & 4) {
                    out->lightMask |= id;
                    if (l->useAlpha != 0) {
                        out->specular |= id;
                    }
                    light->index = GfxLightSlot(l->slot);
                    if (light->index > -1) {
                        light->id = id;
                    } else {
                        light->id = id;
                        TevLightColor(&light->obj, l, 1);
                        TevLightPosition(&light->obj, l);
                        TevLightDistance(&light->obj, l);
                        GXInitLightSpot(&light->obj, 180.0f, GX_SP_FLAT);
                        lbl_804D4C78++;
                    }
                    id <<= 1;
                    n++;
                }
                i++;
                break;
            case 2:
                if (options & 4) {
                    out->lightMask |= id;
                    if (l->useAlpha != 0) {
                        out->specular |= id;
                    }
                    light->index = GfxLightSlot(l->slot);
                    if (light->index > -1) {
                        light->id = id;
                    } else {
                        fn_80113AF4(light, l, id, 1);
                        lbl_804D4C78++;
                    }
                    id <<= 1;
                    n++;
                }
                i++;
                break;
            }
        }
    } else {
        out->unk38 = 1;
        out->ambient.r = gGfxBlack.r;
        out->ambient.g = gGfxBlack.g;
        out->ambient.b = gGfxBlack.b;
        out->ambient.a = gGfxBlack.a;
        int count = set->count;
        int id = 1;
        int i = 0;
        int n = 0;
        for (;;) {
            if (id > 1 || i >= count) {
                break;
            }
            TevLightParams* l = &set->lights[i];
            TevLightObj* light = &out->lights[n];
            lbl_804D4C74++;
            lbl_804D4C78++;
            switch (l->type) {
            case 0:
                if (options & 1) {
                    out->lightMask |= id;
                    fn_80113DBC(light, l, id, 0);
                    GfxAmbientFromLight(out, l);
                    id <<= 1;
                    n++;
                }
                break;
            case 1:
                if (options & 4) {
                    out->lightMask |= id;
                    light->id = id;
                    TevLightColor(&light->obj, l, 0);
                    TevLightPosition(&light->obj, l);
                    TevLightDistance(&light->obj, l);
                    GXInitLightSpot(&light->obj, 180.0f, GX_SP_FLAT);
                    GfxAmbientFromLight(out, l);
                    id <<= 1;
                    n++;
                }
                break;
            case 2:
                if (options & 4) {
                    out->lightMask |= id;
                    fn_80113AF4(light, l, id, 0);
                    GfxAmbientFromLight(out, l);
                    id <<= 1;
                    n++;
                }
                break;
            }
            i++;
        }
    }
}

// 0x80113A10: start a new lighting frame.
void GfxLightsBeginFrame(void) {
    lbl_8046B5B4[0] = 0;
    lbl_8046B5B4[1] = 0;
    lbl_8046B5B4[2] = 0;
    lbl_8046B5B4[3] = 0;
    lbl_8046B5B4[4] = 0;
    lbl_8046B5B4[5] = 0;
    lbl_8046B5B4[6] = 0;
    if (lbl_804D4C7C != 0) {
        ScreenPrintf("Lights Loaded %d (set %d)\n", lbl_804D4C74, lbl_804D4C70);
        ScreenPrintf("Lights Calced %d\n", lbl_804D4C78);
    }
    lbl_804D4C78 = 0;
    lbl_804D4C74 = 0;
    lbl_804D4C70 = (lbl_804D4C70 + 1) & 3;
    lbl_804D4C6C = lbl_8045EA78 + lbl_804D4C70 * 0x3200;
    GXSetArray((GXAttr)24, lbl_804D4C6C, 0x40);
}

// 0x80113ACC: clear the second statistics block.
void GfxLightsClearStats(void) {
    lbl_8046B598[0] = 0;
    lbl_8046B598[1] = 0;
    lbl_8046B598[2] = 0;
    lbl_8046B598[3] = 0;
    lbl_8046B598[4] = 0;
    lbl_8046B598[5] = 0;
    lbl_8046B598[6] = 0;
}

// 0x80113AF4 builds a spot light.
extern "C" void fn_80113AF4(TevLightObj* l, TevLightParams* p, int id, int useColor) {
    l->id = id;
    TevLightColor(&l->obj, p, useColor);
    TevLightPosition(&l->obj, p);
    TevLightAim(&l->obj, p);
    TevLightDistance(&l->obj, p);
    GXInitLightSpot(&l->obj, p->spot, GX_SP_COS);
}

// 0x80113DBC builds a specular light.
extern "C" void fn_80113DBC(TevLightObj* l, TevLightParams* p, int id, int useColor) {
    l->id = id;
    TevLightColor(&l->obj, p, useColor);
    TevLightSpecularAim(&l->obj, p);
    GXInitLightAttn(&l->obj, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f);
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
        if ((mask & lbl_8046B5B4[word]) == 0) {
            lbl_8046B5B4[word] |= mask;
            lbl_804D4C78++;
            fn_801145FC(id - 1);
            fn_801140E8(id - 1);
        }
        return id - 1;
    }
    return -1;
}

// 0x801140E8 refreshes the hardware object(s) of slot `idx` after the view moved.
extern "C" void fn_801140E8(int idx) {
    TevLightParams* p = (TevLightParams*)lbl_8046B278[idx];
    GXLightObj* obj = (GXLightObj*)(lbl_804D4C6C + idx * sizeof(GXLightObj));

    switch (p->type) {
    case 0:
        TevLightColor(obj, p, 1);
        TevLightSpecularAim(obj, p);
        TevLightSpecularAim(obj + 1, (TevLightParams*)lbl_8046B278[idx]);
        break;
    case 1:
        TevLightColor(obj, p, 1);
        TevLightPosition(obj, p);
        TevLightDistance(obj, p);
        break;
    case 2:
        fn_8011498C(obj, p, 1);
        break;
    }
    DCFlushRangeNoSync(obj, sizeof(GXLightObj));
}

// 0x801145FC builds the hardware object(s) of slot `idx`.
extern "C" void fn_801145FC(int idx) {
    TevLightParams* p = (TevLightParams*)lbl_8046B278[idx];
    GXLightObj* obj = (GXLightObj*)(lbl_804D4C6C + idx * sizeof(GXLightObj));

    switch (p->type) {
    case 0:
        fn_80114C4C(obj, p, 1);
        TevLightSpecularAim(obj + 1, (TevLightParams*)lbl_8046B278[idx]);
        GXInitLightColor(obj + 1, gGfxBlack);
        GXInitLightAttn(obj + 1, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f);
        GXInitLightAttn(obj + 1, 0.0f, 0.0f, 1.0f, 24.0f, 0.0f, -23.0f);
        break;
    case 1:
        TevLightColor(obj, p, 1);
        TevLightPosition(obj, p);
        TevLightDistance(obj, p);
        GXInitLightSpot(obj, 180.0f, GX_SP_FLAT);
        break;
    case 2:
        GfxLightsFlush(obj, p, 1);
        break;
    }
}

// 0x8011496C: thunk.
// Retail hands three arguments straight through (fn_801145FC sets them for this call).
void GfxLightsFlush(GXLightObj* obj, TevLightParams* p, int useColor) {
    fn_8011498C(obj, p, useColor);
}

// 0x8011498C a spot light in an existing hardware object.
extern "C" void fn_8011498C(GXLightObj* obj, TevLightParams* p, int useColor) {
    TevLightColor(obj, p, useColor);
    TevLightPosition(obj, p);
    TevLightAim(obj, p);
    TevLightDistance(obj, p);
    GXInitLightSpot(obj, p->spot, GX_SP_COS);
}

// 0x80114C4C a specular light in an existing hardware object.
extern "C" void fn_80114C4C(GXLightObj* obj, TevLightParams* p, int useColor) {
    TevLightColor(obj, p, useColor);
    TevLightSpecularAim(obj, p);
    GXInitLightAttn(obj, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f);
}

// 0x80114EC8 applies every colour channel setting from the cached state.
extern "C" void fn_80114EC8(void) {
    if ((lbl_804D4C58 & 8) != 0) {
        GXSetChanAmbColor(GX_COLOR0A0, lbl_804D2DF8);
        GXSetChanMatColor(GX_COLOR0A0, gGfxBlack);
        if ((lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 2) != 0) {
            GXSetChanCtrl(GX_COLOR0, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, lbl_804D4C60, GX_DF_CLAMP, GX_AF_SPOT);
        } else {
            GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        }
        GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanMatColor(GX_COLOR1, lbl_804D2DEC);
        GXSetChanMatColor(GX_ALPHA1, lbl_8039ECCC.color);
        GXSetChanCtrl(GX_COLOR1, GX_DISABLE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        GXSetChanCtrl(GX_ALPHA1, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src1, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    } else {
        if ((lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 2) != 0) {
            if (lbl_804D2DE8 == 0) {
                GXSetChanAmbColor(GX_COLOR0A0, lbl_8039ECC0.color);
            } else {
                GXColor c = {0, 0, 0, lbl_8039ECC0.color.a};
                GXSetChanAmbColor(GX_COLOR0A0, c);
            }
            GXSetChanMatColor(GX_COLOR0A0, lbl_8039ECCC.color);
            GXSetChanCtrl(GX_COLOR0, GX_ENABLE, (GXColorSrc)lbl_8039ECC0.src0, (GXColorSrc)lbl_8039ECCC.src0,
                          lbl_804D4C60, GX_DF_CLAMP, GX_AF_SPOT);
            if (lbl_804D4C68 != 0) {
                GXSetChanCtrl(GX_ALPHA0, GX_ENABLE, (GXColorSrc)lbl_8039ECC0.src1, (GXColorSrc)lbl_8039ECCC.src1,
                              lbl_804D4C68, GX_DF_CLAMP, GX_AF_SPOT);
            } else {
                GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, (GXColorSrc)lbl_8039ECC0.src1, (GXColorSrc)lbl_8039ECCC.src1,
                              GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
            }
        } else {
            GXSetChanMatColor(GX_COLOR0A0, lbl_8039ECCC.color);
            GXSetChanCtrl(GX_COLOR0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src0, GX_LIGHT_NULL, GX_DF_NONE,
                          GX_AF_NONE);
            GXSetChanCtrl(GX_ALPHA0, GX_DISABLE, GX_SRC_VTX, (GXColorSrc)lbl_8039ECCC.src1, GX_LIGHT_NULL, GX_DF_NONE,
                          GX_AF_NONE);
        }
        if ((lbl_804D4C58 & 1) != 0 && (lbl_804D4C58 & 4) != 0 && GfxColorNe(gGfxMatDefault, lbl_804D2DF8)) {
            GXSetChanAmbColor(GX_COLOR1A1, lbl_804D2DF8);
            GXSetChanMatColor(GX_COLOR1A1, gGfxMatDefault);
            GXSetChanCtrl(GX_COLOR1, GX_ENABLE, GX_SRC_REG, GX_SRC_REG, gGfxUnk64, GX_DF_NONE, GX_AF_SPEC);
            GXSetChanCtrl(GX_ALPHA1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        } else {
            GXSetChanMatColor(GX_COLOR1A1, lbl_804D2DF8);
            GXSetChanCtrl(GX_COLOR1A1, GX_DISABLE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
        }
    }
}

extern int lbl_804D4C94;                 // gFbA
extern int lbl_804D4C98;                 // gFbB
extern int lbl_804D4C88;                 // gFbC
extern int lbl_804D4C8C;                 // gFbD
extern u8* lbl_804D4C90;              // gFbBase
extern u8* lbl_804D4CA4;             // gFbBase2
extern "C" u8* fn_802869DC(int size);
extern "C" void fn_800C7B14(void);
extern "C" float fn_8020D47C(void);
extern int MemFlagIsSet(void* flags, int bit);
extern void ConditionUpdateBit(void* flags, int bit, int on);

extern GXTexObj lbl_8046B9D0;       // gFbTexObj
extern int lbl_804D2568;         // gScreenWidth
extern int lbl_804D256C;        // gScreenHeight

// 0x80115260: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into the IA8 copy texture.
extern "C" GXTexObj* fn_80115260(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = lbl_804D2568;
    short h = lbl_804D256C;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = &lbl_8046B9D0;
    GXInitTexObj(obj, lbl_804D4CA4, w, h, GX_TF_IA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_IA8, GX_FALSE);
    GXCopyTex(lbl_804D4CA4, clear);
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
    short w = lbl_804D2568;
    short h = lbl_804D256C;
    if (rect != 0) {
        x = rect[0];
        y = rect[2];
        w = rect[1] - x;
        h = rect[3] - y;
    }
    GXTexObj* obj = &lbl_8046B9D0;
    GXInitTexObj(obj, lbl_804D4CA4, w, h, GX_TF_RGB565, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    GXSetTexCopySrc(x, y, w, h);
    GXSetTexCopyDst(w, h, GX_TF_RGB565, GX_FALSE);
    GXCopyTex(lbl_804D4CA4, clear);
    if (sync) {
        GXPixModeSync();
    }
    GXInvalidateTexAll();
    return obj;
}

extern GXTexObj lbl_8046B5D0[32];  // gFbTexObjs
extern u8* lbl_804D4C9C;           // gFbLastPtr
extern int lbl_804D4CA0;          // gFbLastSize

// Next pool texture object, with a w x h image of format fmt in the pool (wrapping to the saved start once when
// the pool is full); null when the pool is not set up or full.
static inline GXTexObj* GfxFbNewTex(int w, int h, GXTexFmt fmt) {
    GXTexObj* obj;
    int size;
    u8* image;
    if (lbl_804D4C90 == 0) {
        return 0;
    }
    obj = &lbl_8046B5D0[lbl_804D4C88];
    lbl_804D4C88++;
    if (lbl_804D4C88 >= 32) {
        lbl_804D4C88 = lbl_804D4C8C;
    }
    size = GXGetTexBufferSize(w, h, fmt, GX_FALSE, 0);
    if (lbl_804D4C94 + size <= 0x14A000) {
        lbl_804D4CA0 = size;
        lbl_804D4C9C = image = lbl_804D4C90 + lbl_804D4C94;
        lbl_804D4C94 += size;
    } else {
        lbl_804D4C94 = lbl_804D4C98;
        lbl_804D4C88 = lbl_804D4C8C;
        if (lbl_804D4C94 + size <= 0x14A000) {
            lbl_804D4CA0 = size;
            lbl_804D4C9C = image = lbl_804D4C90 + lbl_804D4C94;
            lbl_804D4C94 += size;
        } else {
            return 0;
        }
    }
    GXInitTexObj(obj, image, w, h, fmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    return obj;
}

// 0x80115488: copy the frame buffer (or the rectangle {x0, x1, y0, y1}) into a new pool texture (GX_TF_IA8 from GX_TF_Z16).
extern "C" GXTexObj* fn_80115488(GXBool clear, u8 sync, short* rect) {
    short x = 0;
    short y = 0;
    short w = lbl_804D2568;
    short h = lbl_804D256C;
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
    short w = lbl_804D2568;
    short h = lbl_804D256C;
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
    short w = lbl_804D2568;
    short h = lbl_804D256C;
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
    short w = lbl_804D2568;
    short h = lbl_804D256C;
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

// 0x80115C18 copies a texture into the pool; returns the copy, or null when the pool cannot take it.
extern "C" GXTexObj* fn_80115C18(GXTexObj* src) {
    int w = GXGetTexObjWidth(src);
    int h = GXGetTexObjHeight(src);
    GXTexFmt fmt = GXGetTexObjFmt(src);
    GXTexObj* obj = GfxFbNewTex(w, h, fmt);
    if (obj == 0) {
        return 0;
    }
    void* from = OSPhysicalToCached(GXGetTexObjData(src));
    void* to = OSPhysicalToCached(GXGetTexObjData(obj));
    u32 size = GXGetTexBufferSize(w, h, fmt, GX_FALSE, 1);
    memcpy(to, from, size);
    *obj = *src;
    GXInitTexObjData(obj, to);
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
    lbl_804D4C94 = lbl_804D4C98;
    lbl_804D4C88 = lbl_804D4C8C;
}

// 0x80115EB4: save or clear the counters.
void GfxFbSave(int keep) {
    if (keep != 0) {
        lbl_804D4C98 = lbl_804D4C94;
        lbl_804D4C8C = lbl_804D4C88;
        return;
    }
    lbl_804D4C98 = 0;
    lbl_804D4C8C = 0;
}

// 0x80115EE0: allocate the frame buffer pool.
void GfxFbInit(void) {
    lbl_804D4C90 = fn_802869DC(0x14A000);
    lbl_804D4CA4 = lbl_804D4C90 + 0xA5000;
    lbl_804D4C94 = 0;
    lbl_804D4C98 = 0;
    lbl_804D4C8C = 0;
}

struct CopyFilter {
    u8 aa;                  // 0x00
    u8 pattern[24];         // 0x01
    u8 vf;                  // 0x19
    u8 vfilter[7];          // 0x1A
};
extern CopyFilter lbl_8039ECE8[];    // gCopyFilters

// 0x80115F28: select a copy filter preset.
void GfxSetCopyFilter(int i) {
    GXSetCopyFilter(lbl_8039ECE8[i].aa, (u8(*)[2])lbl_8039ECE8[i].pattern, lbl_8039ECE8[i].vf, lbl_8039ECE8[i].vfilter);
}

// Actor fields used by GfxOwnerBrightness and the look behaviour below.
struct LookActor {
    char pad0[0x30];
    int (*msgFn)(int msg, void* data);   // 0x30
    char pad34[0x234];
    int unk268;            // 0x268
    char pad26C[4];
    char conds[0x18];      // 0x270 condition bits / follow range
    int unk288;            // 0x288
};

// 0x80115F68: light brightness scale by owner type.
float GfxOwnerBrightness(u32 id) {
    switch ((int)(id >> 24)) {
    case 0x13: {
        LookActor* a = (LookActor*)fn_800A3990(id);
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
    void* a = fn_800A3990(handle);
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
    void (*event)(u32 hash, LookActor* a);   // 0x00
    char pad4[0xB8];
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
extern LookState lbl_8039ED50[2];   // gLookStates
struct LookQuery {
    void* actor;
    char pad4[0x1C];
};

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
extern "C" int fn_800BAF40(void* actor);
extern "C" void fn_800BC56C(void* actor, void* target);
extern "C" void fn_800BC5A8(void* actor, Vec3* pos);
float OwnerValue(Owner* o, void* target);
float OwnerValue(Owner* o, Vec3* pos);
int FollowLineCheck(Actor* actor, Actor* target);
int FollowLineCheckPos(void* actor, float* pos);

// Value of the followed target as the actor sees it, or -1.
static inline float LookTargetValue(LookActor* a, LookData* d) {
    switch (d->mode) {
    case 0:
        break;
    case 2:
        if (d->t.target != -1) {
            Msg400 q;
            if (SendMsg(d->t.target, 0x400, &q) != 0 && q.actor != 0) {
                return OwnerValue((Owner*)a, (void*)q.actor);
            }
        }
        return -1.0f;
    case 1:
        return OwnerValue((Owner*)a, &d->t.pos);
    }
    return -1.0f;
}

// Is the way to the followed target clear?
static inline int LookLineCheck(LookActor* a, LookData* d) {
    switch (d->mode) {
    case 0:
        break;
    case 2: {
        Msg400 q;
        SendMsg(d->t.target, 0x400, &q);
        return FollowLineCheck((Actor*)a, (Actor*)q.actor);
    }
    case 1:
        return FollowLineCheckPos(a, (float*)&d->t.pos);
    }
    return 0;
}

// Starts moving to the followed target.
static inline void LookStartMove(LookActor* a, LookData* d) {
    switch (d->mode) {
    case 0:
        break;
    case 2: {
        Msg400 q;
        SendMsg(d->t.target, 0x400, &q);
        fn_800BC56C(a, q.actor);
        break;
    }
    case 1:
        fn_800BC5A8(a, &d->t.pos);
        break;
    }
}

// 0x80116078 state 1 update.
extern "C" int fn_80116078(LookActor* a, LookBeh* b) {
    if (a == 0) {
        return 0;
    }

    LookData* d = b->data;
    int slot = fn_800B26B8();
    void* target;

    fn_800B261C(a, slot, &target);
    if (slot < 4) {
        if (fn_800B1EF4(a, slot) == 0) {
            if (target != 0 && target != a) {
                Msg400 q;
                q.actor = (Actor*)target;
                ((LookActor*)target)->msgFn(0x400, &q);
            }
        } else {
            fn_800B2454(a, slot);
        }
    }

    if (d->t.target == -1) {
        return 1;
    }
    if (d->mode == 0) {
        return 1;
    }
    if (d->mode == 2) {
        Msg400 q;
        if (SendMsg(d->t.target, 0x400, &q) == 0 || q.actor == 0) {
            d->t.target = -1;
            d->mode = 0;
            return 1;
        }
    }

    if (LookTargetValue(a, d) < d->range) {
        if (d->mode == 2) {
            u32 kind;
            TevFxQuery(&kind, d->t.target, 0x7C18FE9E, 0);
            if ((int)kind != -1 && (int)(kind >> 24) == 0x13) {
                Msg400 q;
                if (SendMsg(kind, 0x400, &q) != 0 && q.actor != 0 && MemFlagIsSet(((LookActor*)q.actor)->conds, 0xB)) {
                    b->event(0x30A0D567, a);
                    return 0;
                }
            }
        }
        b->event(0x3147A953, a);
        d->mode = 0;
        RangeResetPending(a->conds);
        return 1;
    }

    if (LookLineCheck(a, d) != 0) {
        if (d->mode == 2 && (int)((u32)d->t.target >> 24) == 3) {
            u32 open;
            u32 kind;
            TevFxQuery(&open, d->t.target, 0x33032FA9, 0);
            TevFxQuery(&kind, d->t.target, 0x7C18FE9E, 0);
            if ((int)open != 0) {
                if ((int)kind != -1 && (int)(kind >> 24) == 0x13) {
                    Msg400 q;
                    if (SendMsg(kind, 0x400, &q) != 0 && q.actor != 0 &&
                        MemFlagIsSet(((LookActor*)q.actor)->conds, 0xB)) {
                        b->event(0x30A0D567, a);
                    }
                } else {
                    b->event(0x6D5846FD, a);
                }
            } else {
                b->event(0x30A0D567, a);
            }
        } else {
            b->event(0x6D5846FD, a);
        }
    }

    if (fn_800BAF40(a) == -1) {
        LookStartMove(a, d);
        if (fn_800BAF40(a) == -1) {
            b->event(0xACBEC0A8, a);
        }
    }
    return 0;
}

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
    if (lbl_8039ED50[d->state].update(a, b) != 0) {
        int want = LookWantedState(a, b);
        if (want != d->state) {
            if (lbl_8039ED50[d->state].exit(a, b) != 0) {
                lbl_8039ED50[want].enter(a, b);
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
        lbl_8039ED50[d->state].enter(a, b);
    }
}
