// u_8013CA38.cpp: the "ASR RIFLE" effect type. Only the create function is written so far; names are
// descriptive guesses and the code is matched against the retail DOL.

#include <dolphin/types.h>
#include "game/effect.h"
#include <stdio.h>

extern "C" {
void* fn_800EB21C(int id);
int fn_800F80DC(int a);
int fn_800F8A30(int a);
int fn_80019A04();
void fn_8016EEF4(int handle);
void fn_800F86A0(int emitter);
}
void VFree(void* p);
int Fn80175D60(unsigned long arg);
int Fn800F8A98(u32);

void* VAlloc(int size);
void Fn800F840C(int emitter, int a, int b);
extern int lbl_804D4D28;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

inline u32 EffectTypeHash(EffectType* type) {
    if (type->hash == 0) {
        const char* name = type->name;
        type->hash = StrHash(name);
    }
    return type->hash;
}
struct AsrRifleDef {
    u8 pad00[0x4];
    int unk04;
    int unk08;
    u8 pad0C[0x58];
    int unk64;
    int unk68;
};

struct AsrRifle {
    int unk00;
    float unk04;
    u8 pad08[0x4];
    float unk0C;
    float unk10;
    AsrRifleDef* def;
    int emitter;
    int unk1C;
    int unk20;
    float unk24;
    int unk28;
    u8 pad2C[0x68];
    int unk94;
};

extern EffectType lbl_803A0F50;  // the "ASR RIFLE" type descriptor

// Query callback of the "AsrGrenade" type (descriptor 0x803A0EF0).
extern "C" u32 fn_8013CA38(EffectObj* obj, int msg) { return 0x3DA260F7; }

// Message callback of the "AsrGrenade" type: message 0x14967 fires one grenade (same shape as
// u_800E39F4's fn_800E3A04).
extern "C" void fn_8013CACC(int arg, int busy, void* data, int owner);
extern "C" int fn_8013CA44(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8013CACC(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

// Query callback of the "AsrBullet" type (descriptor 0x803A0F20).
extern "C" u32 fn_8013CF30(EffectObj* obj, int msg) { return 0x3DA260F7; }

// Message callback of the "AsrBullet" type: message 0x14967 fires one bullet.
extern "C" void fn_8013CFC4(int arg, int busy, void* data, int owner);
extern "C" int fn_8013CF3C(EffectObj* obj, int msg, int arg, void* data, float dt) {
    int busy = Fn80175D60(arg);

    switch (msg) {
    case 0x14967:
        fn_8013CFC4(arg, busy, data, obj->unk0);
        return 1;
    }
    return 0;
}

// A 0x48-byte hit record, copied out whole by the collision callback (laid out like u_8022CE78's
// QueryBlock48, whose copy has the same paired word moves).
struct QueryBlock48 {
    int f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;  // 0x00
    int p0[2];   // 0x28
    int p1[2];   // 0x30
    int f10;     // 0x38
    int p2[2];   // 0x3C
    int f11;     // 0x44
};

extern "C" u32 fn_8013D450(QueryBlock48* src, QueryBlock48* dst) {
    *dst = *src;
    return 1;
}

// "ASR RIFLE" reset callback.
extern "C" void fn_8013D4E8(EffectObj* obj) {
    AsrRifle* g = (AsrRifle*)obj->data;
    g->unk00 = 0;
    if (g->unk28 != -1) {
        fn_8016EEF4(g->unk28);
    }
}

// "ASR RIFLE" destroy callback.
extern "C" void fn_8013E7B4(EffectObj* obj) {
    AsrRifle* g = (AsrRifle*)obj->data;
    if (g->unk28 != -1) {
        fn_8016EEF4(g->unk28);
    }
    fn_800F86A0(g->emitter);
    VFree(g);
}

void* AsrRifleCreate(int a, int id) {
    EffectType* type = &lbl_803A0F50;
    AsrRifle* g;

    EffectTypeHash(type);
    g = (AsrRifle*)VAlloc(sizeof(AsrRifle));
    memset(g, 0, sizeof(AsrRifle));
    if (g == 0) {
        return 0;
    }
    g->def = (AsrRifleDef*)fn_800EB21C(id);
    g->unk20 = Fn800F8A98(0xB1F8B047);
    g->unk04 = 0.0f;
    g->unk28 = -1;
    g->unk24 = 0.0f;
    g->unk1C = 1;
    g->unk00 = 0;
    g->unk94 = -1;
    g->unk0C = 0.0f;
    g->unk10 = 0.0f;
    g->emitter = fn_800F8A30(fn_800F80DC(a));
    lbl_804D4D28 = fn_80019A04();
    Fn800F840C(g->emitter, g->unk20, g->def->unk08);
    Fn800F840C(g->emitter, g->def->unk04, 1);
    Fn800F840C(g->emitter, g->def->unk64, g->def->unk68);
    return g;
}


extern float lbl_804D2E88;

extern "C" float fn_8013E988(void) { return lbl_804D2E88; }

extern "C" void fn_8013E990(float v) { lbl_804D2E88 = v; }

// One HUD element's placement for each screen layout.
struct HudLayout {
    int x, y, w, h;  // 0x00
    u8 r, g, b, a;   // 0x10
};

struct HudLayoutEntry {
    int unk0;           // 0x00
    u32 key;            // 0x04
    HudLayout mode[6];  // 0x08: full, top, bottom (4:3), then the same for widescreen
};

extern HudLayoutEntry lbl_803A0F88[81];
extern int gWideScreen;
extern "C" {
int fn_800C5E6C(void);
int fn_802A1E90(void);
int fn_800FC3B8(int condition);
}
int ActorCount();

// The same table for the ten layouts of the second HUD set.
struct HudLayoutEntry10 {
    int unk0;            // 0x00
    u32 key;             // 0x04
    HudLayout mode[10];  // 0x08: 1-4 players (4:3), the same for widescreen, then two special 3-player layouts
};
extern HudLayoutEntry10 lbl_803A3808[10];

// Looks the HUD element `key` up in the second table for the current player count.
extern "C" int fn_8013E998(u32 key, HudLayout* out) {
    int player = fn_800C5E6C();
    int count = ActorCount();
    int mode = 0;
    int ws = gWideScreen;
    int wide;
    int i;

    if (player != -1) {
        switch (count) {
        case 1:
            mode = 0;
            break;
        case 2:
            mode = 1;
            break;
        case 3:
            mode = 2;
            break;
        case 4:
            mode = 3;
            break;
        }
    }
    wide = 0;
    if (ws != 0) {
        wide = 4;
    }
    mode += wide;
    if (count == 3 && fn_800FC3B8(4) != 0) {
        if (ws != 0) {
            mode = 9;
        } else {
            mode = 8;
        }
    }
    for (i = 0; i < 10; i++) {
        if (key == lbl_803A3808[i].key) {
            *out = lbl_803A3808[i].mode[mode];
            out->a = (int)(out->a * lbl_804D2E88);
            return 1;
        }
    }
    return 0;
}

// Looks the HUD element `key` up for the current split-screen layout; the alpha is scaled by
// lbl_804D2E88 (fn_8013E988/fn_8013E990).
extern "C" int fn_8013EB40(u32 key, HudLayout* out) {
    int player = fn_800C5E6C();
    int count = fn_802A1E90();
    int ws = gWideScreen;
    int wide;
    int mode = 0;
    int i;

    if (player != -1) {
        switch (count) {
        case 1:
        case 5:
            mode = 1;
            break;
        case 3:
            mode = 2;
            break;
        case 2:
            mode = 2;
            break;
        case 4:
        case 6:
            if (player == 0) {
                mode = 1;
            } else {
                mode = 2;
            }
            break;
        }
    }
    wide = 0;
    if (ws != 0) {
        wide = 3;
    }
    mode += wide;
    for (i = 0; i < 81; i++) {
        if (key == lbl_803A0F88[i].key) {
            *out = lbl_803A0F88[i].mode[mode];
            out->a = (int)(out->a * lbl_804D2E88);
            return 1;
        }
    }
    return 0;
}

extern "C" void fn_8013ECCC(void) {}

extern "C" void fn_8013EFB8(void) {}

// The hunt-mode state and settings (shared with u_80140A30, which names the fields).
struct HuntState {
    int state;          // 0x00
    float unk4;         // 0x04
    float timer;        // 0x08
    int reg[8];         // 0x0C
    float scores[8];    // 0x2C
    int slot;           // 0x4C
};

struct HuntConf {
    int unk0;           // 0x00
    int unk4;           // 0x04
    int enabled;        // 0x08
    int startTime;      // 0x0C
    int limit;          // 0x10
};

extern HuntState lbl_8046D5B8;
extern HuntConf lbl_803A4028;
extern HuntConf lbl_803A403C;  // saved copy of lbl_803A4028
extern u32 lbl_804D2E90;
void StatSet(int stat, int index, int who, float value);
extern "C" void fn_8013F130(void);

// A hunt setting changed (key = the setting's name hash).
extern "C" void fn_8013EFBC(int key) {
    switch (key) {
    case 0xA8F9C0EE:
        lbl_8046D5B8.unk4 = 1000.0f * lbl_803A4028.startTime;
        break;
    case 0x31809F6F:
        fn_8013F130();
        return;
    case 0x7C09D03F:
        StatSet(0xE2D6A9C0, 1, 0, lbl_803A4028.unk0);
        break;
    case 0x3C682FD8:
        StatSet(0xE2D6A9C0, 1, 1, lbl_803A4028.unk4);
        break;
    }
    if (lbl_804D2E90 == 0x77297F71) {
        lbl_803A403C = lbl_803A4028;
    }
}

struct Unk8013F8D8 {
    u8 pad00[0x38];
    int unk38;  // 0x38
};

extern "C" int fn_8013F8D8(Unk8013F8D8* p, int* out) {
    *out = p->unk38;
    return 1;
}

extern "C" void fn_8013FCEC(void) {}

// Formats a time in milliseconds as "minutes:seconds.hundredths".
extern "C" void fn_801406B0(char* buf, float time) {
    int ms = (int)time;
    sprintf(buf, "%d:%d.%d\n", ms / 60000, (ms / 1000) % 60, (ms / 10) % 100);
}

// Eight slots of per-slot state (file statics: retail addresses all three from one base).
static int sSlotA[8][3];   // 0x8046D438
static int sSlotOn[8];     // 0x8046D498
static int sSlotB[8][8];   // 0x8046D4B8
extern int lbl_804D4D38;  // one bit per active slot

// Clears every slot (the same stores as fn_80140834, written out per slot).
void Fn80140778() {
    int i;
    int j;
    for (i = 0; i < 8; i++) {
        sSlotOn[i] = 0;
        for (j = 0; j < 3; j++) {
            sSlotA[i][j] = 0;
        }
        lbl_804D4D38 &= ~(1 << i);
        for (j = 0; j < 8; j++) {
            sSlotB[i][j] = 0;
        }
    }
}

extern "C" void fn_80140834(int i) {
    int j;
    sSlotOn[i] = 0;
    for (j = 0; j < 3; j++) {
        sSlotA[i][j] = 0;
    }
    lbl_804D4D38 &= ~(1 << i);
    for (j = 0; j < 8; j++) {
        sSlotB[i][j] = 0;
    }
}

extern "C" void fn_801408A8(int i, int j) { sSlotA[i][j] = 1; }

struct SplineNameEntry {
    char* name;
    u32 group;
    u32 hash;
    int asset;
};
int SplineAssetResolve(SplineNameEntry* entries, int count, int index);
void SplineClearNameHashes(SplineNameEntry* entries, int count);
int AssetFind(u32 table, u32 key);
extern "C" void fn_8000F874(int tex);  // texture acquire
extern "C" void fn_8000F60C(int tex);  // texture release

// A texture looked up by key in the asset table.
struct HudTexture {
    u32 key;     // 0x00
    int handle;  // 0x04
};

extern SplineNameEntry lbl_803A4050[12];  // HUD textures by file name ("CLOCK01.tga", ...)
extern HudTexture lbl_803A4110[22];

extern "C" void fn_801408C8(void) {
    u32 i;
    for (i = 0; i < 22; i++) {
        fn_8000F60C(lbl_803A4110[i].handle);
    }
}

extern "C" void fn_80140918(void) {
    u32 i;
    for (i = 0; i < 22; i++) {
        lbl_803A4110[i].handle = AssetFind(0xF2E2BEB8, lbl_803A4110[i].key);
        fn_8000F874(lbl_803A4110[i].handle);
    }
}

extern "C" void fn_80140984(void) {
    u32 i;
    for (i = 0; i < 12; i++) {
        fn_8000F60C(SplineAssetResolve(lbl_803A4050, 12, i));
    }
    SplineClearNameHashes(lbl_803A4050, 12);
}

extern "C" int fn_801409EC(int index) {
    int tex = SplineAssetResolve(lbl_803A4050, 12, index);
    fn_8000F874(tex);
    return tex;
}
