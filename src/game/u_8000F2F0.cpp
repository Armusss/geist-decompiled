// u_8000F2F0.cpp: texture table and render-state cache (0x8000F2F0-0x80012E04).
// - A table of textures (0x24 bytes each, ids are 12-bit indices with chained alternates) backed
//   by disc streaming slots (0x18 bytes each); load / free / prefetch walk the id chain and poke
//   the stream state machine.
// - A small cache of the current texture, fog / tint / blend settings that is flushed to GX by
//   the big frame-state setup function at the end.
// Names are descriptive guesses.

#include <dolphin/gx.h>

// Functions called from other units under their placeholder names (C linkage).
extern "C" void fn_8000F2F0(int* resident, int* total);
extern "C" void fn_8000F550(short* ids, int n);
extern "C" void fn_8000F60C(int id);
extern "C" void fn_8000F7E4(int id, char prio);
extern "C" void fn_8000F874(int id);
extern "C" int fn_8000F904(int id);
extern "C" int fn_8000F990(int id);
extern "C" void fn_8000FBFC(int on);
extern "C" int fn_8000FECC(int id);
extern "C" void fn_8000FF28(int on);
extern "C" void fn_8000FF7C();
extern "C" u32 fn_80010000(int id);
extern "C" void fn_800102C8(int id, u32 v);
extern "C" u32 fn_800102F8(int id);
extern "C" int fn_80010330(int id, int alpha);
extern "C" int fn_80010448(int id, int alpha);

struct StreamEntry;

// Disc streaming slot (0x18 bytes).
struct TexSlot {
    int tex;            // 0x00
    u32 pending;        // 0x04
    u16 state;          // 0x08: 0 free, 1 queued, 2 requested, 3 releasing
    short pad0A;
    int pad0C;
    int size;           // 0x10
    int pad14;
};

// Loaded streaming resource: the stream entry is embedded at +8 (priority at +10).
struct TexRes {
    GXTexObj* tex;      // 0x00: the data once its GX objects are built
    GXTexObj* data;     // 0x04: set when the stream finishes: a GX object per frame, then the images
    short pad08;
    char prio;          // 0x0A
    char pad0B;
};

// Texture table entry (0x24 bytes).
struct TexEntry {
    short kind;         // 0x00
    short unk02;        // 0x02 (returned by fn_8000FECC)
    short width;        // 0x04
    short height;       // 0x06
    short link;         // 0x08: next id in the chain
    short count;        // 0x0A: mip / frame count, also read as a short by fn_8000F904
    u32 flags;          // 0x0C
    u32 flags2;         // 0x10
    float scaleX;       // 0x14: texture scale of the layer
    float scaleY;       // 0x18
    TexRes* res;        // 0x1C
    int unk20;          // 0x20: animation times (offset in the file until loaded): the total, then one per frame
};

// Mangled C++ callees.
void StreamRead(int pri, StreamEntry* e, void (*done)(int, void*, void*), void* arg);
void StreamFree(void* p);
void GunStateTimerTick8017BAD0(void* p);
void GunStateStep8017BBBC(void* p);
void GunStateFinish8017BC5C(void* p);
void GunBlockClear8017BCD0(void* p);
int GunBlockClear8017BD20(void* p);

extern TexEntry* lbl_804D4130;
extern int lbl_804D4134;
extern TexSlot* lbl_804D4138;
extern int lbl_804D413C;
extern int lbl_804D4140;
extern int lbl_804D4144;
extern int lbl_804D2608;
extern int lbl_804D414C;
extern int lbl_804D25C8;
extern int lbl_804D261C;   // use the mipmaps
extern int lbl_804D4150;   // smallest mipmap level to use
extern int lbl_804D2604;
extern int lbl_804D25CC;

extern "C" {
void fn_801D8FC8(void);
void fn_80008C00(const char* msg);
void fn_800891C8(void);
void fn_8010D024(void);
void fn_8010CF00(void);
void fn_80010AEC(int id, int alpha);
void fn_80096390(int a, int b);
void fn_8010EF3C(void);
void fn_8010EF00(void);
void fn_801060C4(double f, u32* color);
void fn_801D8A68(int a);
float fn_802A2080(void);
}
void GfxFbCommit();
void GfxResetTev();
int FileAddHandler(int type, int (*fn)(void*, int), void* arg);
extern GXTexObj lbl_803DA920;
extern int lbl_804D2610;
void GfxGetViewportRect(short* out);
void* fn_80115A34(int a, int b, short* rect);


void TextureSlotDone(int result, void* arg, void* slotp);

// Total and resident streaming memory.
void fn_8000F2F0(int* resident, int* total) {
    int n = lbl_804D413C;
    TexSlot* s = lbl_804D4138;
    int r = 0;
    int t = 0;

    for (int i = 0; i < n; i++) {
        t += s->size;
        if (s->state == 1 || s->state == 4) {
            r += s->size;
        }
        s++;
    }
    if (resident != 0) {
        *resident = r;
    }
    if (total != 0) {
        *total = t;
    }
}

// Queue every slot that was requested.
void TextureFlushRequests() {
    if (lbl_804D4140 != 0 && lbl_804D2608 != 0) {
        lbl_804D4140 = 0;
        for (int i = 0; i < lbl_804D413C; i++) {
            TexSlot* s = &lbl_804D4138[i];
            if (s->state == 2) {
                s->state = 1;
                StreamRead(2, (StreamEntry*)&s->state, TextureSlotDone, s);
            }
        }
    }
}

// Release every slot marked for release.
void TextureFlushReleases() {
    if (lbl_804D4144 != 0 && lbl_804D2608 != 0) {
        lbl_804D4144 = 0;
        for (int i = 0; i < lbl_804D413C; i++) {
            TexSlot* s = &lbl_804D4138[i];
            if (s->state == 3) {
                if (s->pending != 0) {
                    s->state = 0;
                    StreamFree((void*)s->pending);
                    s->tex = 0;
                    s->pending = 0;
                } else {
                    lbl_804D4144 = 1;
                }
            }
        }
    }
}

// Stream completion callback.
void TextureSlotDone(int result, void* arg, void* slotp) {
    TexSlot* s = (TexSlot*)slotp;

    if (result > 0) {
        s->tex = 0;
        s->pending = (int)arg;
    } else if (result < 0) {
        int st = GunBlockClear8017BD20(&s->state);
        if (st == 2 || st == 1) {
            if (s->pending == 0) {
                StreamRead(2, (StreamEntry*)&s->state, TextureSlotDone, s);
            }
            s->state = 1;
        } else {
            s->tex = 0;
            s->pending = 0;
        }
    } else {
        GunBlockClear8017BCD0(&s->state);
        s->tex = 0;
        s->pending = 0;
    }
}

// Mark a list of texture ids (and their chains) for release.
void fn_8000F550(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        int v = *ids;
        int idx = v & 0xFFF;
        lbl_804D4144 = 1;
        if (idx != 0xFFF) {
            v = idx;
        }
        while (v >= 0 && v < lbl_804D4134) {
            TexEntry* e = &lbl_804D4130[v];
            GunStateTimerTick8017BAD0((char*)e->res + 8);
            v = e->link;
            idx = v & 0xFFF;
            if (idx != 0xFFF) {
                v = idx;
            }
        }
        ids++;
    }
}

void fn_8000F60C(int id) {
    lbl_804D4144 = 1;
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    while (id >= 0 && id < lbl_804D4134) {
        TexEntry* e = &lbl_804D4130[id];
        GunStateTimerTick8017BAD0((char*)e->res + 8);
        id = e->link;
        int idx = id & 0xFFF;
        if (idx != 0xFFF) {
            id = idx;
        }
    }
}

void TexturePrefetchIds(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        int v = *ids;
        int idx = v & 0xFFF;
        lbl_804D4140 = 1;
        if (idx != 0xFFF) {
            v = idx;
        }
        while (v >= 0 && v < lbl_804D4134) {
            TexEntry* e = &lbl_804D4130[v];
            TexRes* r = e->res;
            r->prio = 1;
            GunStateStep8017BBBC((char*)r + 8);
            v = e->link;
            idx = v & 0xFFF;
            if (idx != 0xFFF) {
                v = idx;
            }
        }
        ids++;
    }
}

void TextureLoad(short* ids, int n) {
    for (int i = 0; i < n; i++) {
        int v = *ids;
        int idx = v & 0xFFF;
        lbl_804D4140 = 1;
        if (idx != 0xFFF) {
            v = idx;
        }
        while (v >= 0 && v < lbl_804D4134) {
            TexEntry* e = &lbl_804D4130[v];
            TexRes* r = e->res;
            r->prio = 0;
            GunStateStep8017BBBC((char*)r + 8);
            v = e->link;
            idx = v & 0xFFF;
            if (idx != 0xFFF) {
                v = idx;
            }
        }
        ids++;
    }
}

void fn_8000F7E4(int id, char prio) {
    lbl_804D4140 = 1;
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    while (id >= 0 && id < lbl_804D4134) {
        TexEntry* e = &lbl_804D4130[id];
        TexRes* r = e->res;
        r->prio = prio;
        GunStateStep8017BBBC((char*)r + 8);
        id = e->link;
        int idx = id & 0xFFF;
        if (idx != 0xFFF) {
            id = idx;
        }
    }
}

void fn_8000F874(int id) {
    lbl_804D4140 = 1;
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    while (id >= 0 && id < lbl_804D4134) {
        TexEntry* e = &lbl_804D4130[id];
        TexRes* r = e->res;
        r->prio = 0;
        GunStateStep8017BBBC((char*)r + 8);
        id = e->link;
        int idx = id & 0xFFF;
        if (idx != 0xFFF) {
            id = idx;
        }
    }
}

int fn_8000F904(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id >= 0 && id < lbl_804D4134) {
        return lbl_804D4130[id].count;
    }
    return 0;
}

void GfxLoadTexObj(GXTexObj* obj, int map) {
    lbl_804D25C8 = -9999;
    fn_801D8FC8();
    GXLoadTexObj(obj, (GXTexMapID)map);
}

// Builds the GX texture objects in front of a texture's streamed data (one per frame when it is animated).
// 0 while the data has not arrived. Retail has this same block in fn_8000F990 and nine times in fn_80010AEC.
static inline int TextureBuild(TexEntry* e) {
    GXTexObj* obj = e->res->data;

    if (obj != 0) {
        char* img;
        GXTexWrapMode wrapS;
        GXTexWrapMode wrapT;
        GXTexFmt fmt;

        e->res->tex = obj;
        if (e->flags & 0x40) {
            fmt = GX_TF_I4;
        } else if (e->flags & 0x20000) {
            fmt = GX_TF_RGB565;
            e->flags |= 0x52000;
        } else if (e->flags & 2) {
            if (e->flags & 0x100) {
                fmt = GX_TF_IA8;
            } else {
                fmt = GX_TF_I8;
            }
        } else if ((e->flags & 1) == 0) {
            fmt = GX_TF_RGBA8;
        } else {
            fmt = GX_TF_CMPR;
        }
        wrapS = (GXTexWrapMode)(((e->flags >> 13) & 1) ^ 1);
        wrapT = (GXTexWrapMode)(((e->flags >> 18) & 1) ^ 1);
        if (e->flags & 8) {
            u16 w = e->width;
            u16 h = e->height;
            int n = e->count;
            u32 stride = GXGetTexBufferSize(w, h, fmt, 0, 0);
            img = (char*)(obj + n);
            for (int i = 0; i < n; i++) {
                GXInitTexObj(obj, img, w, h, fmt, wrapS, wrapT, 0);
                img += stride;
                obj++;
            }
        } else if ((e->flags & 4) && lbl_804D261C != 0) {
            GXInitTexObj(obj, (char*)obj + 0x20, e->width, e->height, fmt, wrapS, wrapT, 1);
            GXInitTexObjLOD(obj, GX_LIN_MIP_LIN, GX_LINEAR, lbl_804D4150, 2.0f, -0.5f, GX_FALSE, GX_FALSE, GX_ANISO_1);
        } else {
            GXInitTexObj(obj, (char*)obj + 0x20, e->width, e->height, fmt, wrapS, wrapT, 0);
        }
        return 1;
    }
    return 0;
}

// Whether a texture can be bound, building its GX objects on first use.
static inline int TextureReady(TexEntry* e) {
    if (e->res->tex != 0) {
        return 1;
    }
    if (TextureBuild(e)) {
        return 1;
    }
    return 0;
}

// The GX object of a texture (0 while it is not loaded).
int fn_8000F990(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id >= 0 && id < lbl_804D4134) {
        if (TextureReady(&lbl_804D4130[id])) {
            return (int)lbl_804D4130[id].res->tex;
        }
    }
    return 0;
}

void fn_8000FBFC(int on) {
    if (on != 0) {
        lbl_804D414C |= 8;
    } else {
        lbl_804D414C &= ~8;
    }
}

void GfxCaptureFrame(float f, int on, u8 r, u8 g, u8 b, u8 a) {
    if (on == 0) {
        lbl_804D414C &= ~4;
    } else {
        u32 color;
        short rect[4];

        fn_80096390(0xFF, 0);
        GfxFbCommit();
        GfxGetViewportRect(rect);
        GXLoadTexObj((GXTexObj*)fn_80115A34(0, 1, rect), GX_TEXMAP0);
        fn_801D8A68(1);
        color = (r << 24) | (g << 16) | (b << 8) | a;
        fn_8010EF3C();
        fn_8010EF00();
        u32 c2 = color;
        fn_801060C4(f, &c2);
        lbl_804D25C8 = -2;
        lbl_804D414C |= 4;
    }
}

extern int lbl_804D4080;
extern int lbl_804D25D8;
extern int lbl_804D25DC;
extern int lbl_804D25D0;

void GfxSetFogA(int v) {
    if (lbl_804D4080 != 0) {
        v = 0;
    }
    if (lbl_804D25D8 != v) {
        lbl_804D25D8 = v;
        lbl_804D25C8 = -2;
    }
}

void GfxSetFogB(int v) {
    if (lbl_804D4080 != 0) {
        v = 0;
    }
    if (lbl_804D25DC != v) {
        lbl_804D25DC = v;
        lbl_804D25C8 = -2;
    }
}

void GfxSetFogC(int v) {
    if (lbl_804D4080 != 0) {
        v = 0;
    }
    if (lbl_804D25D0 != v) {
        lbl_804D25D0 = v;
        lbl_804D25C8 = -2;
    }
}

int GfxFlag1Set() {
    return lbl_804D414C != 0;
}

extern u8 lbl_804D2614[8];

void GfxSetTint(int slot, u8* c) {
    if (slot < 0) {
        return;
    }
    if (slot >= 2) {
        return;
    }
    lbl_804D2614[slot * 4] = c[0];
    lbl_804D2614[slot * 4 + 1] = c[1];
    lbl_804D2614[slot * 4 + 2] = c[2];
    lbl_804D2614[slot * 4 + 3] = c[3];
}

extern u8 lbl_804D260C[4];

void GfxSetBlendColor(u8 r, u8 g, u8 b, u8 a, int mode) {
    lbl_804D260C[0] = r;
    lbl_804D260C[1] = g;
    lbl_804D260C[2] = b;
    lbl_804D260C[3] = a;
    if (mode != -3) {
        if (mode < -3) {
            if (mode == -5) {
                lbl_804D2610 = 4;
                return;
            }
            if (mode > -6) {
                lbl_804D2610 = 2;
                return;
            }
        } else if (mode < -1) {
            lbl_804D2610 = 2;
            return;
        }
    }
    lbl_804D2610 = 1;
    if (a != -1) {
        lbl_804D2610 = 8;
    }
}

// Select the current texture (or none) for the next draw.
void GfxSelectTexture(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id > -1 && id < lbl_804D4134 && lbl_804D2604 != 0) {
        if (lbl_804D25CC != id) {
            lbl_804D25CC = id;
            lbl_804D25C8 = -9999;
            fn_801D8FC8();
        }
    } else {
        lbl_804D25CC = -1;
        lbl_804D25C8 = -9999;
        fn_801D8FC8();
    }
}

int fn_8000FECC(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id > -1 && id < lbl_804D4134) {
        return lbl_804D4130[id].unk02;
    }
    return 1;
}

void GfxSetFlag2(int on) {
    if (on != 0) {
        lbl_804D414C |= 2;
    } else {
        lbl_804D414C &= ~2;
    }
}

void fn_8000FF28(int on) {
    if (on != 0) {
        lbl_804D414C |= 0x10;
    } else {
        lbl_804D414C &= ~0x10;
    }
}

void GfxSetFlag10B(int on) {
    if (on != 0) {
        lbl_804D414C |= 0x10;
    } else {
        lbl_804D414C &= ~0x10;
    }
}

void GfxSetFlag1(int on) {
    if (on != 0) {
        lbl_804D414C |= 1;
    } else {
        lbl_804D414C &= ~1;
    }
}

// Invalidate the cached render state.
void fn_8000FF7C() {
    lbl_804D25C8 = -9999;
    fn_801D8FC8();
}

extern int lbl_804D4148;

void GfxAdvanceTimer(float f) {
    float s = fn_802A2080();
    lbl_804D25C8 = -1;
    lbl_804D4148 += (int)(f * s);
    fn_801D8FC8();
}

u32 fn_80010000(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id < lbl_804D4134) {
        return lbl_804D4130[id].flags;
    }
    return 0;
}

void TextureReleaseAll() {
    lbl_804D4144 = 1;
    for (int i = 0; i < lbl_804D413C; i++) {
        GunStateFinish8017BC5C(&lbl_804D4138[i].state);
    }
    TextureFlushReleases();
}

void fn_800102C8(int id, u32 v) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (id >= lbl_804D4134) {
        return;
    }
    lbl_804D4130[id].flags2 = v;
}

u32 fn_800102F8(int id) {
    int i = id & 0xFFF;
    if (i != 0xFFF) {
        id = i;
    }
    if (id < lbl_804D4134) {
        return lbl_804D4130[id].flags2;
    }
    return 0;
}

int TextureFileLoad(void* file, int size);
int FileAddHandler(int type, int (*fn)(void*, int, void*), void* arg);
extern GXTexObj lbl_803DA920;
extern unsigned short lbl_803DA940[];
extern int lbl_804D25D4;
extern float lbl_804D6018;

// Registers the texture file handler and builds the 8x8 default (blank) texture.
void TextureSystemInit() {
    FileAddHandler(2, (int (*)(void*, int, void*))TextureFileLoad, 0);
    lbl_804D25D0 = 1;
    lbl_804D25D4 = 1;
    lbl_804D25C8 = -1;
    lbl_804D4140 = 0;
    lbl_804D4144 = 0;
    for (int i = 0; i < 8; i++) {
        int row = i / 4;
        int col = (i % 4) * 4;
        int a = row * 0x40 + col;
        int b = (row * 2 + 1) * 0x20 + col;
        lbl_803DA940[a] = 0;
        lbl_803DA940[a + 0x20] = 0;
        lbl_803DA940[a + 1] = 0;
        lbl_803DA940[a + 0x21] = 0;
        lbl_803DA940[a + 2] = 0;
        lbl_803DA940[a + 0x22] = 0;
        lbl_803DA940[a + 3] = 0;
        lbl_803DA940[a + 0x23] = 0;
        lbl_803DA940[b] = 0;
        lbl_803DA940[b + 0x20] = 0;
        lbl_803DA940[b + 1] = 0;
        lbl_803DA940[b + 0x21] = 0;
        lbl_803DA940[b + 2] = 0;
        lbl_803DA940[b + 0x22] = 0;
        lbl_803DA940[b + 3] = 0;
        lbl_803DA940[b + 0x23] = 0;
    }
    GXInitTexObj(&lbl_803DA920, lbl_803DA940, 8, 8, GX_TF_RGBA8, GX_REPEAT, GX_REPEAT, 0);
    GXInitTexObjLOD(&lbl_803DA920, GX_NEAR, GX_NEAR, lbl_804D6018, lbl_804D6018, lbl_804D6018, 0, 0,
                    GX_ANISO_1);
}

extern int lbl_804D4154;                // draw everything in one flat colour
extern int lbl_804D4158;                // draw everything untextured
extern const GXColor lbl_804D6000;      // the flat colours of fn_80010448 and fn_80010330
extern const GXColor lbl_804D6004;

// Render state -3: vertex colours only, no texture. Retail has this same block five times in fn_80010330 and
// fn_80010448.
static inline void SetupUntextured(int alpha) {
    int mode = 0;

    lbl_804D25C8 = -3;
    if (alpha != 0) {
        mode |= 8;
    } else {
        mode |= 1;
    }
    fn_801D8A68(mode);
    fn_8010D024();
}

// Simpler variant of fn_80010448: only the special modes, no check of the texture itself.
int fn_80010330(int textureId, int alpha) {
    int id = textureId;
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        id = idx;
    }
    if (lbl_804D4130 == 0) {
        SetupUntextured(alpha);
        return 1;
    }
    if (lbl_804D414C & 8) {
        return 0;
    }
    if (lbl_804D4154 != 0) {
        GXSetTevKColor(GX_KCOLOR0, lbl_804D6004);
        fn_8010CF00();
        return 1;
    }
    if (lbl_804D4158 != 0) {
        if (lbl_804D25C8 != -3) {
            SetupUntextured(alpha);
        }
        return 1;
    }
    fn_80010AEC(textureId, alpha);
    if ((lbl_804D4130[id].flags2 & 0x40000) == 0) {
        return 1;
    }
    return 8;
}

// Select the render state for a texture id; returns the GX blend mode to use.
int fn_80010448(int id, int alpha) {
    if (lbl_804D4130 == 0) {
        SetupUntextured(alpha);
        return 1;
    }
    if (lbl_804D4158 != 0) {
        id = -3;
    }
    if (lbl_804D4154 != 0) {
        GXSetTevKColor(GX_KCOLOR0, lbl_804D6000);
        fn_8010CF00();
        return 1;
    }
    if (lbl_804D4158 != 0) {
        id = -3;
    }
    int idx = id;
    if ((id & 0xFFF) != 0xFFF) {
        idx = id & 0xFFF;
    }
    if (lbl_804D414C != 0) {
        if ((lbl_804D414C & 0x10) != 0) {
            if (idx > -1 && idx < lbl_804D4134 && (lbl_804D4130[idx].flags & 0x8E00) != 0) {
                return 0;
            }
            lbl_804D25C8 = -2;
            return 1;
        }
        if ((lbl_804D414C & 8) != 0) {
            if (idx > -1 && idx < lbl_804D4134) {
                TexEntry* e = &lbl_804D4130[idx];
                if ((e->flags2 & 0x4000) == 0 && e->width != 0) {
                    if ((e->flags & 0xF00) != 0) {
                        return 0;
                    }
                    if (lbl_804D4130[idx].kind == 5 || lbl_804D4130[idx].kind == 1) {
                        return 0;
                    }
                    return 1;
                }
            }
            return 0;
        }
        if ((lbl_804D414C & 4) != 0) {
            if (idx > -1 && idx < lbl_804D4134) {
                TexEntry* e = &lbl_804D4130[idx];
                if ((e->flags & 0x8E00) != 0) {
                    return 0;
                }
                if ((e->flags2 & 0x4000) == 0) {
                    return 1;
                }
            }
            return 0;
        }
        if ((lbl_804D414C & 1) != 0) {
            if (idx > -1 && idx < lbl_804D4134 && (lbl_804D4130[idx].flags & 0x8E00) != 0) {
                return 0;
            }
            lbl_804D25C8 = -2;
            fn_801D8A68(lbl_804D2610);
            GXColor col = *(GXColor*)lbl_804D260C;
            GXSetTevKColor(GX_KCOLOR0, col);
            fn_8010CF00();
            return 8;
        }
        if ((lbl_804D414C & 2) != 0) {
            if (idx > -1 && idx < lbl_804D4134 && (lbl_804D4130[idx].flags & 0x8E00) != 0) {
                return 0;
            }
            lbl_804D25C8 = -2;
            fn_801D8A68(2);
            fn_8010D024();
            return 8;
        }
    }
    if (idx > -1 && idx < lbl_804D4134) {
        TexEntry* e = &lbl_804D4130[idx];
        if ((e->flags2 & 0x4000) == 0 && e->width != 0) {
            if ((e->flags & 0xF00) != 0) {
                return 2;
            }
            if (lbl_804D4130[idx].kind == 5 || lbl_804D4130[idx].kind == 1) {
                return 2;
            }
            if (e->unk02 > 2) {
                return 2;
            }
            fn_80010AEC(id, alpha);
            if ((lbl_804D4130[idx].flags2 & 0x40000) == 0) {
                return 1;
            }
            return 8;
        }
    }
    switch (id) {
    case -2:
        lbl_804D25C8 = -2;
        fn_801D8A68(2);
        fn_8010D024();
        return 1;
    case -3:
        if (lbl_804D25C8 != -3) {
            SetupUntextured(alpha);
        }
        return 1;
    case -4:
        if (lbl_804D25C8 != -4) {
            lbl_804D25C8 = -4;
            fn_801D8A68(2);
            fn_8010D024();
        }
        return 1;
    case -5:
        if (lbl_804D25C8 != -5) {
            lbl_804D25C8 = -5;
            fn_801D8A68(4);
            fn_8010D024();
        }
        return 1;
    case -1:
        if (lbl_804D25C8 != -1) {
            lbl_804D25C8 = -1;
            GXLoadTexObj(&lbl_803DA920, GX_TEXMAP0);
            fn_801D8A68(8);
            GfxResetTev();
        }
        return 1;
    }
    return 0;
}

// Slice of the file buffer: valid only if both the remaining size and the count are positive.
static inline void* Slice(void* p, int avail, int n) {
    if (avail > 0 && n > 0) {
        return p;
    }
    return 0;
}

// File handler for the texture bank: header (version 7), entry table, slot table, extra data.
int TextureFileLoad(void* file, int size) {
    int* hdr = (int*)file;
    if (size < 1) {
        hdr = 0;
    }
    char* body = (char*)file + 0x10;
    if (hdr[0] < 7) {
        fn_80008C00("Texture version mismatch (old data)");
        return 0;
    }
    if (hdr[0] > 7) {
        fn_80008C00("Texture version mismatch (old code)");
        return 0;
    }
    lbl_804D4134 = hdr[1];
    lbl_804D4130 = (TexEntry*)Slice(body, size - 0x10, lbl_804D4134 * 0x24);
    int rest = size - 0x10 - lbl_804D4134 * 0x24;
    char* slots = body + lbl_804D4134 * 0x24;
    lbl_804D413C = hdr[2];
    lbl_804D4138 = (TexSlot*)Slice(slots, rest, lbl_804D413C * 0x18);
    rest -= lbl_804D413C * 0x18;
    lbl_804D4138->state = 4;
    char* extra = 0;
    if (hdr[3] != 0) {
        extra = (char*)Slice(slots + lbl_804D413C * 0x18, rest, hdr[3]);
    }
    for (int i = 0; i < lbl_804D4134; i++) {
        TexEntry* e = &lbl_804D4130[i];
        e->unk20 = (int)extra + e->unk20;
        e->res = (TexRes*)((char*)lbl_804D4138 + (int)e->res * 0x18);
    }
    for (int i = 0; i < lbl_804D4134; i++) {
        TexEntry* e = &lbl_804D4130[i];
        if (e->width != 0) {
            int v = e->link;
            if ((v & 0xFFF) != 0xFFF) {
                v = v & 0xFFF;
            }
            while (v != -1) {
                TexEntry* c = &lbl_804D4130[v];
                if (c->kind == 1) {
                    e->flags |= 0x100;
                }
                if (c->unk02 != 1) {
                    e->unk02 = c->unk02;
                }
                if ((c->flags & 0x600) != 0) {
                    c->flags |= 0x20;
                }
                v = c->link;
                if ((v & 0xFFF) != 0xFFF) {
                    v = v & 0xFFF;
                }
            }
        }
    }
    fn_800891C8();
    return 1;
}

extern "C" {
void fn_8010EC10(float x, float y, int slot);
void fn_8010D258(int mask);
}
void CubeTevOneStageSwapD();
void TevSetupViewMtx(float x, float y);
void TevSetupViewScroll(float x, float y);
void TevSetupSkyMtx(void);
int GfxLightingAmbientOn(void);
void ReflectSetupTexMtx(int id);
// switches for the layer kinds
extern int lbl_804D25E0;    // base
extern int lbl_804D25E4;    // kind 1
extern int lbl_804D25E8;    // kind 3
extern int lbl_804D25EC;    // kind 2
extern int lbl_804D25F0;    // kind 4
extern int lbl_804D25F4;    // kind 7
extern int lbl_804D25F8;    // kind 8
extern int lbl_804D25FC;    // kind 10
extern int lbl_804D2600;    // kind 9

// The table index in a texture id. Retail has this same block three times in fn_80010AEC.
static inline int TextureIndex(int id) {
    int idx = id & 0xFFF;
    if (idx != 0xFFF) {
        return idx;
    }
    return id;
}

// The frame of an animated texture to show: from its time table and the clock, or else the requested frame wrapped to
// its frame count. Retail has this same block twice in fn_80010AEC.
static inline int TextureFrame(TexEntry* e, int frame) {
    if ((e->flags & 8) == 0) {
        return 0;
    }
    if ((e->flags & 0x10) == 0) {
        short* times = (short*)e->unk20;
        short total = times[0];
        int time = 0;

        if (total != 0) {
            int now = lbl_804D4148 % total;
            while (time <= now) {
                time += times[frame + 1];
                frame++;
                if (frame >= e->count || frame >= 16) {
                    frame = 0;
                }
            }
            frame--;
            if (frame < 0) {
                frame = e->count - 1;
            }
        }
    } else if (e->count != 0) {
        frame %= e->count;
    } else {
        frame = 0;
    }
    return frame;
}

// Loads a texture (or the blank one while it is not ready) into a GX map; without lbl_804D25D4 unfiltered.
// Retail has this same block ten times in fn_80010AEC.
static inline void TextureBind(int index, int frame, GXTexMapID map) {
    TexEntry* e = &lbl_804D4130[index];

    if (TextureReady(e)) {
        if (lbl_804D25D4 != 0) {
            GXLoadTexObj(e->res->tex + frame, map);
        } else {
            GXTexObj obj = e->res->tex[frame];
            GXInitTexObjLOD(&obj, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
            GXLoadTexObj(&obj, map);
        }
    } else {
        GXLoadTexObj(&lbl_803DA920, map);
    }
}

// Loads all layers of a texture into the GX maps and sets up the TEV stages and the blend mode for them, unless the
// texture is the current one. alpha: blend by alpha; bit 0x10 forces the setup.
void fn_80010AEC(int id, int alpha) {
    if (lbl_804D25C8 == id && (alpha & 0x10) == 0) {
        return;
    }
    lbl_804D25C8 = id;

    int index = TextureIndex(id);
    int flags = 0;
    int layers = 0;
    int mode;

    if (lbl_804D4130[index].kind == 5) {
        TextureBind(index, TextureFrame(&lbl_804D4130[index], (id >> 12) & 0xF), GX_TEXMAP0);
        CubeTevOneStageSwapD();
        mode = 8;
        if (lbl_804D4130[index].flags & 0x1000) {
            mode |= 0x200;
        }
        fn_801D8A68(mode);
        return;
    }

    fn_8010EC10(1.0f, 1.0f, 0);
    int start = (id >> 12) & 0xF;
    while (index != -1) {
        TexEntry* e = &lbl_804D4130[index];
        int frame = TextureFrame(e, start);

        switch (e->kind) {
        case 0:
            if ((layers & 1) == 0 && lbl_804D25E0 != 0) {
                layers |= 1;
                flags |= lbl_804D4130[index].flags;
                TextureBind(index, frame, GX_TEXMAP0);
            }
            break;
        case 1:
            if (lbl_804D25E4 != 0) {
                layers |= 2;
                flags |= lbl_804D4130[index].flags | 0x100;
                TextureBind(index, frame, GX_TEXMAP1);
            }
            break;
        case 3:
            if (lbl_804D25D0 != 0 && lbl_804D25E8 != 0) {
                layers |= 4;
                fn_8010EC10(e->scaleX, e->scaleY, 2);
                fn_8010EF3C();
                TextureBind(index, frame, GX_TEXMAP2);
            }
            break;
        case 2:
            if (lbl_804D25D8 != 0 && lbl_804D25EC != 0) {
                layers |= 8;
                fn_8010EC10(e->scaleX, e->scaleY, 4);
                TextureBind(index, frame, GX_TEXMAP4);
            }
            break;
        case 4:
            if (lbl_804D25DC != 0 && lbl_804D25F0 != 0) {
                layers |= 0x10;
                fn_8010EC10(e->scaleX, e->scaleY, 5);
                TextureBind(index, frame, GX_TEXMAP5);
            }
            break;
        case 7:
            if (lbl_804D25F4 != 0) {
                layers |= 0x40;
                fn_8010EF00();
                TextureBind(index, frame, GX_TEXMAP7);
            }
            break;
        case 8:
            if (lbl_804D25F8 != 0) {
                layers |= 0x80;
                TevSetupViewMtx(e->scaleX, e->scaleY);
                TextureBind(index, frame, GX_TEXMAP7);
            }
            break;
        case 10:
            if (lbl_804D25FC != 0) {
                layers |= 0x200;
                fn_8010EF3C();
                TevSetupSkyMtx();
                TextureBind(index, frame, GX_TEXMAP7);
            }
            break;
        case 9:
            if (lbl_804D2600 != 0) {
                layers |= 0x100;
                TevSetupViewScroll(e->scaleX, e->scaleY);
                TextureBind(index, frame, GX_TEXMAP6);
            }
            break;
        }
        index = TextureIndex(lbl_804D4130[index].link);
    }

    index = TextureIndex(id);
    if (GfxLightingAmbientOn()) {
        layers |= 0x10000;
    }
    if (lbl_804D25CC > 0) {
        layers |= 0x20;
        TextureBind(lbl_804D25CC, 0, GX_TEXMAP6);
    }
    if (flags & 0x400) {
        layers |= 0x40000;
    }
    if (flags & 0x800) {
        layers |= 0x80000;
    }
    fn_8010D258(layers);
    if (lbl_804D4130[index].flags & 0x20000) {
        ReflectSetupTexMtx(index);
    }

    mode = 0;
    if (flags & 0x200) {
        mode |= 2;
    } else if (flags & 0x400) {
        mode |= 4;
    } else if (flags & 0x800) {
        mode |= 0x10;
    } else if (flags & 0x80) {
        mode |= 0x20;
    } else if (flags & 0x100) {
        mode |= 8;
    } else if (alpha != 0) {
        mode |= 8;
    } else {
        mode |= 1;
    }
    if (flags & 0x1000) {
        mode |= 0x200;
    }
    fn_801D8A68(mode);
}
