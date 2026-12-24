// Turf.cpp: "turf" zones, regions that are streamed in from disc and drawn as patches of tiles
// (0x80012E04-0x8001598C). A zone owns a list of 0x44-byte items that are stored on disc as
// offsets and turned into pointers when the zone is streamed in; the callbacks here do the
// reverse when it is released.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>

struct TurfItem {
    int id;                 // 0x00
    int texture;            // 0x04
    int vtxCount;           // 0x08
    u32 flags;              // 0x0C
    int stamp;              // 0x10
    Vec min;                // 0x14 bounds
    Vec max;                // 0x20
    u32 offA;               // 0x2C display list
    int listSize;           // 0x30
    int offB;               // 0x34
    int table;              // 0x38
    int offC;               // 0x3C
    int offD;               // 0x40
};                          // size 0x44

struct TurfZone {
    int handleCount;        // 0x00
    int itemCount;          // 0x04
    int countA;             // 0x08
    int countB;             // 0x0C
    int unk10;              // 0x10
    int countC;             // 0x14
    int countD;             // 0x18
    int* handles;           // 0x1C
    u16 state;              // 0x20
    u8 unk22[0x28 - 0x22];
    int size;               // 0x28
    u8 unk2C[0x30 - 0x2C];
    TurfItem* items;        // 0x30
    int baseA;              // 0x34
    int baseB;              // 0x38
    int baseC;              // 0x3C
    int baseD;              // 0x40
    int baseE;              // 0x44
};                          // size 0x48

struct TurfFlag {
    int mode;               // 0 off, 1 on, 2 colored
    u8 r, g, b, a;
};

struct StreamEntry;

extern "C" void MemFree(void* p, const char* file, int line);
extern "C" void* MemAlloc(int size, const char* file, int line);
extern "C" void fn_80008C00(const char* msg);
extern "C" void fn_800050B4(void* p, int value, int size);
extern u8 lbl_803ADFA0[];         // was gTurfTable
struct TurfDef {
    int w[9];
    Vec pos;                // 0x24
};
extern TurfDef lbl_803DAA40;        // was gTurfDef

int StreamRead(int type, StreamEntry* entry, void (*cb)(int, void*, void*), void* arg);   // 0x8017C32C
void StreamFree(void* p);                         // 0x8017C1F4
int GunBlockClear8017BD20(void* p);               // 0x8017BD20
void GunBlockClear8017BCD0(void* p);              // 0x8017BCD0
void GunStateTimerTick8017BAD0(void* p);          // 0x8017BAD0
void GunStateStep8017BBBC(void* p);               // 0x8017BBBC
void GunStateFinish8017BC5C(void* p);             // 0x8017BC5C
extern "C" void fn_8000F60C(int handle);
extern "C" void fn_8000F874(int handle);
int FileAddHandler(int type, int (*handler)(void*, int, void*), void* arg);   // 0x8001950C

struct TurfRegion {
    float bounds[6];        // 0x00
    s16* indices;           // 0x18 items of the zone drawn for this region
    s16 count;              // 0x1C
    s16 zone;               // 0x1E
};
extern int lbl_804D2620;       // was gTurfPassFlag
extern "C" void fn_80008B94(int a);
extern int lbl_804D2630;        // was gTurfEnabled
extern int lbl_804D2624;    // was gTurfDrawEnabled
extern u32 lbl_804D262C;        // was lbl_804D262C
extern int lbl_804D4160;        // was gTurfHuntArg
extern int lbl_804D4164;          // was gTurfStamp
extern int* lbl_804D4168;        // was gTurfHeader
extern TurfZone* lbl_804D416C;    // was gTurfZones
extern void* lbl_804D4170;      // was gTurfRegions
extern int lbl_804D4174;        // was gTurfUnk4174
extern int lbl_804D4178;        // was gTurfUnk4178
extern int lbl_804D417C;      // was gTurfZoneCount
extern int lbl_804D4180;    // was gTurfRegionCount
extern TurfFlag* lbl_804D4184;    // was gTurfFlags
extern int lbl_804D4188;    // was gTurfLoadedDirty
extern int lbl_804D418C;   // was gTurfReleaseDirty
extern int lbl_804D4194;           // was gTurfMode

void TurfZoneCallback(int cmd, void* arg, void* zone);   // 0x800130CC
void TurfZoneStart(TurfZone* zone, int mem);             // 0x800145B8
int TurfFileHandler(void* data, int size, void* unused); // 0x800142CC

// Turns a zone's item offsets back into relative values and clears the item list.
static inline void TurfZoneRelease(TurfZone* zone) {
    int i = 0;
    int off = 0;
    if (zone->items != 0) {
        for (; i < zone->itemCount; i++) {
            TurfItem* item = (TurfItem*)((u8*)zone->items + off);
            off += 0x44;
            item->offA -= zone->baseA;
            item->offB = (item->offB - zone->baseB) / 12;
            item->offC = (item->offC - zone->baseC) / 4;
            item->offD = (item->offD - zone->baseD) / 4;
        }
    }
    zone->items = 0;
    zone->baseA = 0;
    zone->baseB = 0;
    zone->baseC = 0;
    zone->baseD = 0;
    zone->baseE = 0;
}

// 0x80012E04 stores one byte into an 8x4-tiled texture buffer.
void TurfPlotPixel(u8* base, int width, int y, int x, u8 value) {
    *(u8*)(x % 8 + (y % 4) * 8 + ((y / 4) * (width / 8) + x / 8) * 32 + (int)base) = value;
}

// 0x80012E64
extern "C" void fn_80012E64(int mode) {   // TurfSetMode; called from other units
    lbl_804D4194 = mode;
}

// 0x80012E6C counts the bytes of resident zones and of all zones.
extern "C" void fn_80012E6C(int* resident, int* total) {   // TurfCountSizes; called from other units
    TurfZone* zone = lbl_804D416C;
    int size;
    int resSum = 0;
    int allSum = 0;
    int i;
    for (i = 0; i < lbl_804D417C; i++) {
        size = zone->size;
        allSum += size;
        if (zone->state == 1 || zone->state == 4) {
            resSum += size;
        }
        zone++;
    }
    if (resident != 0) {
        *resident = resSum;
    }
    if (total == 0) {
        return;
    }
    *total = allSum;
}

// 0x80012ECC re-queues zones that finished loading but were not yet started.
void TurfStartPending(void) {
    int off;
    int i;
    TurfZone* zone;
    if (lbl_804D4188 != 0 && lbl_804D2630 != 0) {
        off = 0;
        lbl_804D4188 = 0;
        for (i = 0; i < lbl_804D417C; i++) {
            zone = (TurfZone*)((u8*)lbl_804D416C + off);
            if (zone->state == 2) {
                zone->state = 1;
                StreamRead(0x2A, (StreamEntry*)&zone->state, TurfZoneCallback, 0);
            }
            off += 0x48;
        }
    }
}

// 0x80012F78 releases zones whose streaming finished (state 3).
void TurfReleaseFinished(void) {
    int off;
    int i;
    TurfZone* zone;
    if (lbl_804D418C != 0 && lbl_804D2630 != 0) {
        off = 0;
        lbl_804D418C = 0;
        for (i = 0; i < lbl_804D417C; i++) {
            zone = (TurfZone*)((u8*)lbl_804D416C + off);
            if (zone->state == 3) {
                if (zone->items != 0) {
                    zone->state = 0;
                    TurfZoneRelease(zone);
                    StreamFree(0);
                } else {
                    lbl_804D418C = 1;
                }
            }
            off += 0x48;
        }
    }
}

// 0x800130CC stream callback for a zone: cmd > 0 means data arrived, cmd < 0 an error/cancel.
void TurfZoneCallback(int cmd, void* arg, void* zonePtr) {
    TurfZone* zone = (TurfZone*)zonePtr;
    int r;
    if (cmd < 1) {
        if (cmd < 0) {
            r = GunBlockClear8017BD20(&zone->state);
            if (r == 2 || r == 1) {
                if (zone->items == 0) {
                    StreamRead(0x2A, (StreamEntry*)&zone->state, TurfZoneCallback, zone);
                }
                zone->state = 1;
            } else {
                TurfZoneRelease(zone);
            }
        } else {
            GunBlockClear8017BCD0(&zone->state);
            TurfZoneRelease(zone);
        }
    } else if (arg == 0) {
        TurfZoneRelease(zone);
    } else {
        TurfZoneStart(zone, (int)arg);
    }
}

// 0x80013394 ticks a zone's timer state and releases its handles.
void TurfZoneTick(int index) {
    TurfZone* zone;
    int i;
    if (index >= 0 && index < lbl_804D417C) {
        lbl_804D418C = 1;
        zone = &lbl_804D416C[index];
        GunStateTimerTick8017BAD0(&zone->state);
        for (i = 0; i < zone->handleCount; i++) {
            fn_8000F60C(zone->handles[i]);
        }
    }
}

// 0x80013424 steps a zone's state and releases its handles (the other direction).
void TurfZoneStep(int index) {
    TurfZone* zone;
    int i;
    if (index >= 0 && index < lbl_804D417C) {
        lbl_804D4188 = 1;
        zone = &lbl_804D416C[index];
        GunStateStep8017BBBC(&zone->state);
        for (i = 0; i < zone->handleCount; i++) {
            fn_8000F874(zone->handles[i]);
        }
    }
}

// 0x800134B4 turns a zone flag off.
void TurfFlagOff(int index) {
    if (index < 0) {
        return;
    }
    if (index >= lbl_804D417C) {
        return;
    }
    lbl_804D4184[index].mode = 0;
}

// 0x800134DC turns a zone flag on.
void TurfFlagOn(int index) {
    if (index < 0) {
        return;
    }
    if (index >= lbl_804D417C) {
        return;
    }
    lbl_804D4184[index].mode = 1;
}

// 0x80013504 gives a zone flag a color.
void TurfFlagColor(int index, u8 r, u8 g, u8 b) {
    if (index < 0) {
        return;
    }
    if (index >= lbl_804D417C) {
        return;
    }
    lbl_804D4184[index].mode = 2;
    lbl_804D4184[index].r = r;
    lbl_804D4184[index].g = g;
    lbl_804D4184[index].b = b;
    lbl_804D4184[index].a = 0xFF;
}

// 0x80013560 finishes all zones, releases what is left and frees the flag table.
void TurfShutdown(void) {
    int i;
    int off = 0;
    lbl_804D418C = 1;
    for (i = 0; i < lbl_804D417C; i++) {
        GunStateFinish8017BC5C((u8*)lbl_804D416C + off + 0x20);
        off += 0x48;
    }
    TurfReleaseFinished();
    if (lbl_804D4184 != 0) {
        MemFree(lbl_804D4184, "Turf.cpp", 0x466);
        lbl_804D4184 = 0;
    }
}

// 0x80013710 registers the zone file handler and clears the module state.
void TurfInit(void) {
    FileAddHandler(0x2A, TurfFileHandler, 0);
    lbl_804D4168 = 0;
    lbl_804D416C = 0;
    lbl_804D4170 = 0;
    lbl_804D4174 = 0;
    lbl_804D4178 = 0;
    lbl_804D4184 = 0;
    lbl_804D417C = 0;
    lbl_804D4180 = 0;
    lbl_804D4188 = 0;
    lbl_804D418C = 0;
}

// 0x8001376C stores the hunt argument and a 12-word draw definition.
void TurfSetDef(int huntArg, int* def) {
    lbl_804D4160 = huntArg;
    lbl_803DAA40 = *(TurfDef*)def;
}

// The material a region is drawn with; only copied as a whole here (8-byte aligned, 0x280 bytes).
struct GfxMaterial {
    f64 data[0x50];
};

// What a deferred (translucent) item keeps until it is drawn.
struct TurfDrawObj {
    GfxMaterial material;   // 0x000
    u8 unk280[0x14];        // 0x280
    TurfItem* item;         // 0x294
    int unk298;             // 0x298
    int texture;            // 0x29C
};

void GfxSetVtxDesc(int format);
void TevSetBaseMtx(Mtx src);
void TevSetKColor2(GXColor* color);
void GfxSetMaterial(void* obj);
void GfxSetCullMode(GXCullMode mode);
void GfxSelectTexture(int texture);
void GfxSetFogC(int on);
void GfxSetLightingEnable(int on, int* out);
int GfxSetColorSrcs(int amb0, int amb1, int mat0, int mat1, GfxMaterial* out);
int GfxSetAmbColor(GXColor* color, GfxMaterial* out);
int GfxSetMatColor(GXColor* color, GfxMaterial* out);
TurfItem* FxDispatchScrollSource(u32* source);
int HuntBotHit(void* obj, float* box);
void DeferAdd(int priority, Vec* pos, void (*draw)(void*), void* arg);
void* ScratchBAlloc(int size);
void fn_80008AD8(void* state);   // save render state
extern "C" void fn_800092CC(void);
extern "C" void fn_8000895C(void* p);
extern "C" u32 fn_80010000(int id);
extern "C" int fn_80010330(int id, int a);
extern "C" int fn_80010448(int id, int a);
extern "C" u32 fn_800102F8(int id);
extern "C" int fn_8000FECC(int id);
extern "C" void fn_80112D84(void* record, int mode, void* out, float scale);
extern "C" void fn_8016D864(float* out, int* in);
extern "C" void fn_800147C0(TurfItem* item);
extern "C" void fn_80013FBC(TurfDrawObj* obj);
extern int lbl_804D4000;        // primitives drawn
extern int lbl_804D4190;
extern u32 lbl_804D2628;

// The item list of the zone a region belongs to (the body of TurfRegionItems, which retail also has inline here).
static inline TurfItem* RegionItems(TurfRegion* region) {
    s16 zone = region->zone;
    if (zone >= 0 && zone < lbl_804D417C) {
        return lbl_804D416C[zone].items;
    }
    return 0;
}

// Draws an item from its display list (or through the software path). Retail repeats the whole block for the
// scroll-source item.
static inline void TurfDrawItem(TurfItem* item) {
    if (item->offA != 0 && item->listSize != 0) {
        if (lbl_804D4190 == 0) {
            if (item->flags & 1) {
                lbl_804D4000 += item->vtxCount / 3;
            } else {
                lbl_804D4000 += item->vtxCount - 2;
            }
            GXSetArray(GX_VA_POS, (void*)item->offB, 12);
            GXSetArray(GX_VA_NRM, (void*)item->table, 12);
            GXSetArray(GX_VA_CLR0, (void*)item->offC, 4);
            GXSetArray(GX_VA_TEX0, (void*)item->offD, 4);
            GXSetArray(GX_VA_TEX1, (void*)item->offD, 4);
            GXCallDisplayList((void*)item->offA, item->listSize);
        } else {
            fn_800147C0(item);
        }
    }
}

// Queues a translucent item to be drawn later, sorted by its centre. Retail repeats the whole block.
static inline void TurfDeferItem(TurfItem* item, GfxMaterial* material, int param, int texture) {
    int priority = fn_8000FECC(item->id);
    TurfDrawObj* obj = (TurfDrawObj*)ScratchBAlloc(sizeof(TurfDrawObj));
    obj->item = item;
    obj->unk298 = param;
    obj->texture = texture;
    fn_80008AD8(obj->unk280);
    obj->material = *material;
    Vec center;
    PSVECAdd(&item->max, &item->min, &center);
    PSVECScale(&center, &center, 0.5f);
    DeferAdd(priority, &center, (void (*)(void*))fn_80013FBC, obj);
}

// 0x800137DC draws the items of a region; translucent ones are deferred.
extern "C" void fn_800137DC(int index, int flag, void* lights) {
    TurfRegion* region;
    TurfFlag* zoneFlag;
    TurfItem* items;
    GfxMaterial material;
    float box[6];
    int bounds[6];
    int param;
    int i;

    if (lbl_804D2624 == 0) {
        return;
    }
    if (index < 0 || index >= lbl_804D4180) {
        return;
    }
    region = (TurfRegion*)lbl_804D4170 + index;
    zoneFlag = &lbl_804D4184[region->zone];
    items = RegionItems(region);
    if (items == 0) {
        return;
    }
    GfxSetVtxDesc(6);
    TevSetBaseMtx(0);
    fn_800092CC();
    if (lbl_804D4194 == 0) {
        fn_80112D84(lights, 0xAE, &material, 1.0f);
    } else {
        fn_80112D84(lights, 1, &material, 1.0f);
    }
    GfxSetMaterial(&material);
    GXColor color = *(GXColor*)&lbl_804D262C;
    TevSetKColor2(&color);
    bounds[0] = region->bounds[0];
    bounds[1] = region->bounds[1];
    bounds[2] = region->bounds[2];
    bounds[3] = region->bounds[3];
    bounds[4] = region->bounds[4];
    bounds[5] = region->bounds[5];
    fn_8016D864(box, bounds);
    param = HuntBotHit((void*)lbl_804D4160, box);
    fn_80008B94(param);
    for (i = 0; i < region->count; i++) {
        int texture = -1;
        int blend;
        TurfItem* item = &items[region->indices[i]];
        if (lbl_804D4194 != 0 && (fn_800102F8(item->id) & 0x20000)) {
            continue;
        }
        if (item->stamp == lbl_804D4164) {
            continue;
        }
        item->stamp = lbl_804D4164;
        if (lights == 0 || (item->flags & 0x20) || (fn_80010000(item->id) & 0x10000)) {
            GfxSetLightingEnable(0, (int*)&material);
            blend = GfxSetColorSrcs(0, 0, 1, 1, &material);
        } else {
            GfxSetLightingEnable(1, (int*)&material);
            if (lbl_804D4194 == 0) {
                if (zoneFlag->mode == 2) {
                    GXColor amb = *(GXColor*)&zoneFlag->r;
                    GfxSetAmbColor(&amb, &material);
                    blend = GfxSetColorSrcs(0, 0, 0, 1, &material);
                } else if (zoneFlag->mode == 0 && item->texture >= 0) {
                    texture = item->texture;
                    GXColor amb = *(GXColor*)&lbl_804D2628;
                    GfxSetAmbColor(&amb, &material);
                    blend = GfxSetColorSrcs(0, 0, 0, 1, &material);
                } else {
                    GXColor amb = *(GXColor*)&lbl_804D2628;
                    GfxSetAmbColor(&amb, &material);
                    blend = GfxSetColorSrcs(1, 0, 0, 1, &material);
                }
            } else {
                GXColor amb = *(GXColor*)&lbl_804D2628;
                GfxSetAmbColor(&amb, &material);
                GXColor mat = *(GXColor*)&lbl_804D262C;
                GfxSetMatColor(&mat, &material);
                GfxSetColorSrcs(0, 0, 0, 0, &material);
                blend = 0;
            }
        }
        if (!(item->flags & 0x10000) && blend != 1) {
            if (lbl_804D4194 == 0) {
                if (!(fn_80010000(item->id) & 0x80000)) {
                    Vec center;
                    center.x = 0.5f * (item->max.x + item->min.x);
                    center.y = 0.5f * (item->max.y + item->min.y);
                    center.z = 0.5f * (item->max.z + item->min.z);
                    PSVECSubtract(&center, &lbl_803DAA40.pos, &center);
                    GfxSetFogC(PSVECDotProduct(&center, &center) < 100000000.0f);
                } else {
                    GfxSetFogC(1);
                }
                GfxSelectTexture(texture);
            }
            switch (fn_80010448(item->id, 0)) {
            case 0:
                break;
            case 2:
                if (lbl_804D4194 == 0) {
                    TurfDeferItem(item, &material, param, texture);
                }
                break;
            case 8:
                item = FxDispatchScrollSource((u32*)item);
                if (item == 0) {
                    break;
                }
            default:
                TurfDrawItem(item);
                break;
            }
        } else if (lbl_804D4194 == 0) {
            TurfDeferItem(item, &material, param, texture);
        }
    }
    fn_80008B94(0);
    GfxSetFogC(1);
    GfxSelectTexture(-1);
}

// 0x80013EDC copies a region's first six words (its bounds) out, if drawing is enabled.
int TurfGetRegionBounds(int index, int* out) {
    float* region;
    float* bounds = (float*)out;
    if (lbl_804D2624 == 0) {
        return 0;
    }
    if (index < 0 || index >= lbl_804D4180) {
        return 0;
    }
    region = (float*)((u8*)lbl_804D4170 + index * 0x20);
    bounds[0] = region[0];
    bounds[1] = region[1];
    bounds[2] = region[2];
    bounds[3] = region[3];
    bounds[4] = region[4];
    bounds[5] = region[5];
    return 1;
}

// 0x80013F50 starts a new draw pass: bumps the stamp so every item is drawn once.
extern "C" void fn_80013F50(void) {   // TurfBeginPass; called from other units
    lbl_804D2620 = 1;
    lbl_804D4164++;
    fn_80008B94(0);
}

// 0x80013F88 returns the item list of the zone a region belongs to (or null).
TurfItem* TurfRegionItems(TurfRegion* region) {
    s16 zone = region->zone;
    if (zone >= 0 && zone < lbl_804D417C) {
        return lbl_804D416C[zone].items;
    }
    return 0;
}
// 0x80013FBC draws one turf item of an object.
extern "C" void fn_80013FBC(TurfDrawObj* obj) {
    TurfItem* item = obj->item;
    if (item != 0) {
        GfxSetVtxDesc(6);
        fn_800092CC();
        TevSetBaseMtx(0);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_TRUE);
        fn_8000895C(obj->unk280);
        GfxSetMaterial(obj);
        fn_80008B94(obj->unk298);
        GfxSetCullMode(GX_CULL_FRONT);
        GfxSelectTexture(obj->texture);
        GXColor color = *(GXColor*)&lbl_804D262C;
        TevSetKColor2(&color);
        if (!(fn_80010000(obj->item->id) & 0x80000)) {
            Vec center;
            center.x = 0.5f * (obj->item->max.x + obj->item->min.x);
            center.y = 0.5f * (obj->item->max.y + obj->item->min.y);
            center.z = 0.5f * (obj->item->max.z + obj->item->min.z);
            PSVECSubtract(&center, &lbl_803DAA40.pos, &center);
            GfxSetFogC(PSVECDotProduct(&center, &center) < 100000000.0f);
        } else {
            GfxSetFogC(1);
        }
        if (fn_80010330(obj->item->id, 1) != 8) {
            TurfDrawItem(obj->item);
        } else {
            TurfItem* source = FxDispatchScrollSource((u32*)item);
            if (source != 0) {
                TurfDrawItem(source);
            }
        }
        GfxSetFogC(1);
        GfxSelectTexture(-1);
    }
}


// 0x800142CC file handler for a turf data file: checks the version and carves the tables out of the block.
int TurfFileHandler(void* data, int size, void* unused) {
    bool ok;
    int n;
    int avail;
    int pad;
    int mem;
    int i;
    int off;
    lbl_804D4168 = (int*)data;
    if (size < 1) {
        lbl_804D4168 = 0;
    }
    if (*lbl_804D4168 < 9) {
        fn_80008C00("TRC version mismatch (old code)");
        return 0;
    }
    if (*lbl_804D4168 < 10) {
        lbl_804D417C = lbl_804D4168[1];
        ok = false;
        n = lbl_804D417C * 0x48;
        if (size - 0x20 > 0 && n > 0) {
            ok = true;
        }
        lbl_804D416C = (TurfZone*)(lbl_804D4168 + 8);
        if (!ok) {
            lbl_804D416C = 0;
        }
        pad = ((n + 0x1F) & ~0x1F) - lbl_804D417C * 0x48;
        mem = (int)(lbl_804D4168 + 8) + pad + n;
        avail = (size - 0x20 - lbl_804D417C * 0x48) - pad;
        lbl_804D4184 = (TurfFlag*)MemAlloc(lbl_804D417C << 3, "Turf.cpp", 0x229);
        fn_800050B4(lbl_804D4184, 0, lbl_804D417C << 3);
        ok = false;
        lbl_804D4180 = lbl_804D4168[2];
        if (avail > 0 && lbl_804D4180 * 0x20 > 0) {
            ok = true;
        }
        lbl_804D4170 = (void*)mem;
        if (!ok) {
            lbl_804D4170 = 0;
        }
        avail = avail - lbl_804D4180 * 0x20;
        mem = mem + lbl_804D4180 * 0x20;
        n = lbl_804D4168[3];
        ok = false;
        if (avail > 0 && n * 2 > 0) {
            ok = true;
        }
        lbl_804D4174 = mem;
        if (!ok) {
            lbl_804D4174 = 0;
        }
        pad = ((n * 2 + 0x1F) & ~0x1F) - n * 2;
        ok = false;
        mem = mem + n * 2 + pad;
        if ((avail - n * 2) - pad > 0 && lbl_804D4168[4] * 4 > 0) {
            ok = true;
        }
        lbl_804D4178 = mem;
        if (!ok) {
            lbl_804D4178 = 0;
        }
        mem = mem + ((lbl_804D4168[4] * 4 + 0x1F) & ~0x1F);
        off = 0;
        for (i = 0; i < lbl_804D417C; i++) {
            int* h = (int*)((u8*)lbl_804D416C + off + 0x1C);
            off += 0x48;
            *h = lbl_804D4178 + *h * 4;
        }
        off = 0;
        for (i = 0; i < lbl_804D4180; i++) {
            int* r = (int*)((u8*)lbl_804D4170 + off + 0x18);
            off += 0x20;
            *r = lbl_804D4174 + *r * 2;
        }
        if (lbl_804D4168[5] == 0) {
            off = 0;
            for (i = 0; i < lbl_804D417C; i++) {
                TurfZone* z = (TurfZone*)((u8*)lbl_804D416C + off);
                z->state = 4;
                TurfZoneStart(z, mem);
                off += 0x48;
                mem += z->size;
            }
        }
        return 1;
    }
    fn_80008C00("TRC version mismatch (old data)");
    return 0;
}

// 0x800145B8 carves a zone's item, offset and table arrays out of its block and turns the stored offsets into pointers.
void TurfZoneStart(TurfZone* zone, int mem) {
    bool ok;
    int count;
    int bytes;
    int avail;
    int pad;
    int p;
    int n;
    int i;
    int off;
    ok = false;
    count = zone->itemCount;
    bytes = count * 0x44;
    if (zone->size > 0 && bytes > 0) {
        ok = true;
    }
    zone->items = (TurfItem*)(ok ? mem : 0);
    pad = ((bytes + 0x1F) & ~0x1F) - bytes;
    avail = (zone->size - bytes) - pad;
    n = zone->countA;
    p = mem + bytes + pad;
    ok = false;
    if (avail > 0 && n > 0) {
        ok = true;
    }
    zone->baseA = ok ? p : 0;
    count = zone->countB;
    pad = ((n + 0x1F) & ~0x1F) - n;
    ok = false;
    avail = (avail - n) - pad;
    bytes = count * 0xC;
    p = p + n + pad;
    if (avail > 0 && bytes > 0) {
        ok = true;
    }
    zone->baseB = ok ? p : 0;
    zone->unk10 = 0x798;
    zone->baseC = (int)lbl_803ADFA0;
    pad = ((bytes + 0x1F) & ~0x1F) - bytes;
    n = zone->countC;
    avail = (avail - bytes) - pad;
    p = p + bytes + pad;
    ok = false;
    bytes = n * 4;
    if (avail > 0 && bytes > 0) {
        ok = true;
    }
    zone->baseD = ok ? p : 0;
    pad = ((bytes + 0x1F) & ~0x1F) - bytes;
    p = p + bytes + pad;
    ok = false;
    if ((avail - bytes) - pad > 0 && zone->countD << 2 > 0) {
        ok = true;
    }
    if (!ok) {
        p = 0;
    }
    zone->baseE = p;
    off = 0;
    for (i = 0; i < zone->itemCount; i++) {
        TurfItem* item = (TurfItem*)((u8*)zone->items + off);
        off += 0x44;
        item->offA = zone->baseA + item->offA;
        item->offB = zone->baseB + item->offB * 0xC;
        item->table = zone->baseC;
        item->offC = zone->baseD + item->offC * 4;
        item->offD = zone->baseE + item->offD * 4;
    }
}

// One vertex of a turf display list: indices into the item's arrays.
struct TurfVertex {
    u16 pos;                // 0x0 into offB (Vec)
    u16 nrm;                // 0x2 into table (Vec)
    u16 clr;                // 0x4 into offC (4 bytes)
    u16 tex0;               // 0x6 into offD (2 s16)
    u16 tex1;               // 0x8 into offD (2 s16)
};                          // size 0xA

// The vertices of a display list start after 12 bytes (alignment and the draw command).
#define TURF_LIST_HEADER 12
#define TURF_VERTEX(item, off, n) ((TurfVertex*)((u8*)(item)->offA + ((off) + (n) * (int)sizeof(TurfVertex)) + TURF_LIST_HEADER))

// Sends one vertex to the GX FIFO at half alpha. Retail repeats this block 20 times, and every copy reads the
// item's array pointers again. A macro, not an inline: only block-scoped locals give retail's instructions.
#define TurfSendVertex(item, vertex) { \
    s16* tex1; \
    s16* tex0; \
    u8* clr; \
    Vec* pos; \
    Vec* nrm; \
    pos = (Vec*)(item)->offB + (vertex)->pos; \
    nrm = (Vec*)(item)->table + (vertex)->nrm; \
    clr = (u8*)(item)->offC + (vertex)->clr * 4; \
    tex0 = (s16*)(item)->offD + (vertex)->tex0 * 2; \
    tex1 = (s16*)(item)->offD + (vertex)->tex1 * 2; \
    GXPosition3f32(pos->x, pos->y, pos->z); \
    GXNormal3f32(nrm->x, nrm->y, nrm->z); \
    GXColor4u8(clr[0], clr[1], clr[2], 0x7F); \
    GXTexCoord2s16(tex0[0], tex0[1]); \
    GXTexCoord2s16(tex1[0], tex1[1]); \
}

// 0x800147C0 draws an item as a wireframe: the edges of its triangles (or of the quads its strip is made of).
extern "C" void fn_800147C0(TurfItem* item) {
    int count = 0;
    if (item->flags & 2) {
        if (lbl_804D4190 == 1) {
            int vtxCount = item->vtxCount;
            for (int off = 0; off < (vtxCount - 2) * (int)sizeof(TurfVertex); off += sizeof(TurfVertex)) {
                u16 a = TURF_VERTEX(item, off, 0)->pos;
                u16 b = TURF_VERTEX(item, off, 1)->pos;
                u16 c = TURF_VERTEX(item, off, 2)->pos;
                if (a != b && b != c && c != a) {
                    count++;
                }
            }
        } else {
            int vtxCount = item->vtxCount;
            for (int off = 0; off < (vtxCount - 3) * (int)sizeof(TurfVertex); off += 2 * sizeof(TurfVertex)) {
                u16 a = TURF_VERTEX(item, off, 0)->pos;
                u16 b = TURF_VERTEX(item, off, 1)->pos;
                u16 c = TURF_VERTEX(item, off, 2)->pos;
                u16 d = TURF_VERTEX(item, off, 3)->pos;
                if (a != b && b != c && c != a && d != c) {
                    count++;
                }
            }
        }
    } else {
        count = item->vtxCount / 3;
    }
    GfxSetVtxDesc(0);
    GXSetLineWidth(12, GX_TO_ONE);
    if (item->flags & 2) {
        if (lbl_804D4190 == 1) {
            GXBegin(GX_LINES, GX_VTXFMT0, count * 6);
            int vtxCount = item->vtxCount;
            for (int off = 0; off < (vtxCount - 2) * (int)sizeof(TurfVertex); off += sizeof(TurfVertex)) {
                u16 a = TURF_VERTEX(item, off, 0)->pos;
                u16 b = TURF_VERTEX(item, off, 1)->pos;
                u16 c = TURF_VERTEX(item, off, 2)->pos;
                if (a != b && b != c && c != a) {
                    TurfSendVertex(item, TURF_VERTEX(item, off, 0));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 1));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 1));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 2));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 2));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 0));
                }
            }
        } else {
            GXBegin(GX_LINES, GX_VTXFMT0, count * 8);
            int vtxCount = item->vtxCount;
            for (int off = 0; off < (vtxCount - 3) * (int)sizeof(TurfVertex); off += 2 * sizeof(TurfVertex)) {
                u16 a = TURF_VERTEX(item, off, 0)->pos;
                u16 b = TURF_VERTEX(item, off, 1)->pos;
                u16 c = TURF_VERTEX(item, off, 2)->pos;
                u16 d = TURF_VERTEX(item, off, 3)->pos;
                if (a != b && b != c && c != a && d != c) {
                    TurfSendVertex(item, TURF_VERTEX(item, off, 0));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 1));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 1));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 3));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 3));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 2));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 2));
                    TurfSendVertex(item, TURF_VERTEX(item, off, 0));
                }
            }
        }
    } else {
        GXBegin(GX_LINES, GX_VTXFMT0, count * 6);
        int vtxCount = item->vtxCount;
        for (int off = 0; off < vtxCount * (int)sizeof(TurfVertex); off += 3 * sizeof(TurfVertex)) {
            TurfSendVertex(item, TURF_VERTEX(item, off, 0));
            TurfSendVertex(item, TURF_VERTEX(item, off, 1));
            TurfSendVertex(item, TURF_VERTEX(item, off, 1));
            TurfSendVertex(item, TURF_VERTEX(item, off, 2));
            TurfSendVertex(item, TURF_VERTEX(item, off, 2));
            TurfSendVertex(item, TURF_VERTEX(item, off, 0));
        }
    }
    GfxSetVtxDesc(6);
}
