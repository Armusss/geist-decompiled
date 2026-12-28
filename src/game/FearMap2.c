// FearMap2.c: the in-game "Objectives" screen and its state machine (0x801FD994-0x80202AB8).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>
#include <dolphin/gx.h>

struct Actor;

// Functions with C++ linkage elsewhere in the game (declared outside the C block below).
#ifdef __cplusplus
#include "game/string.h"
#include "game/bufarray.h"
#include "game/types.h"

// From a shared header: names of the ghost actions (the table itself is unused here; its strings open the
// unit's .rodata pool at 0x803492FC).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// The objectives' pointer list (vtable 0x803BA0E0, destructor 0x80201FC0). Its base is the pointer array whose
// vtable is 0x8039B708 (destructor 0x800B8D00; GetAlignment/Commit/Append 0x800BA7A4/0x800BA6FC/0x800BA744, the
// copies FearMap2's vtable shares with u_800B5028): BufferArray<T*> with T unknown, written as void*.
class ObjList : public BufferArray<void*> {
public:
    ObjList() {}
    virtual ~ObjList();
};

void VFree(void* p);                                            // 0x8009DA3C
int PadPressed(int pad, int a, int button);                     // 0x800DC930
void GhostActionSetActive(int a);                               // 0x80215390
void TextSetStyle(int, int, int, int, int, int, int, int, int, int, int, int);
void TextSetBox(int x, int y, int width, int height);
void DebugText(const char* fmt, ...);
int AssetFind(unsigned long a, unsigned long b);                // 0x8007EB34
void TextureLoad(short* ids, int count);                        // 0x8000F738
int FxFind(const char* name);                                   // 0x80170834
int ActorDefaultMsg(struct Actor* a, int msg, void* data, int arg);   // 0x800E4C64
int ModelFindBone(int model, int name);                         // 0x80018AD4
int ModelBoneCount(int model);
int ModelNodeSetup(int model, int node, int a, int b);
void DebugPrintf(const char* fmt, ...);                         // 0x8000781C
int LevelFlagCurrent(void);
int GameEvent(int event, int arg);                              // 0x8007EA84
int RoomFindByHash(unsigned long hash);
extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }
inline u32 StrHash(const char* s) {
    u32 h;
    if (s == 0) {
        h = 0;
    } else {
        int i;
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}
const char* StrGetIndexSkip(int index);
void TextBegin(void);
void TextSetColor(int r, int g, int b, int a);
void TextSetSize(int size);
void TextSetMode(int mode);
void TextSetPosition(unsigned short x, unsigned short y);
void TextSetRect(int x0, int x1, int y0, int y1, int a, int b, int c, int d);
void TextSetOrigin(unsigned char mode, unsigned short x, unsigned short y);
void TextDrawChar(int c);
void TextDraw(const char* text, unsigned long len);
const char* StrGetIndex(int index, unsigned long* len);
void TextSetAlign(int align);
void GfxSetVtxDesc(int desc);
void GfxSetMaterial(void* material);
void GfxSetCullMode(GXCullMode mode);
int Fn80080FA8(void);
struct Actor* GetPlayer(void);
void ActorGetMatrix(Mtx34* m, const struct Actor* a);                 // 0x8009ED70
void MtxSetEuler(Mtx34* m, const Vec3* rot);                          // 0x8009FAC0
int ModelAnimate(int model, char* bones, int a);                // 0x8003AA9C
void ModelSetMatrix(int model, Mtx34* m, char* bones);          // 0x8003A66C
void* VAlloc(int size);                                         // 0x8009DA68
int ActorIsActive(struct Actor* a);
void Draw3DBeginLine(int texture, void* xf, float width);
void DrawLine(float* a, float* b, unsigned char r0, unsigned char g0, unsigned char b0, unsigned char a0,
              unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1);
void DrawDisableTexOffsets(void);
void ModelLoadBlockA(int* dst);
void ModelSaveBlockA(int* src);
extern "C" {
#endif

typedef struct ObjEntry {
    int id;             // 0x00
    int group;          // 0x04
    int asset;          // 0x08
    int type;           // 0x0C: 0xE0B6355E or 0x0AEB2139
    float timer;        // 0x10
    int current;        // 0x14: set by type 0x762F1B12
    int state;          // 0x18
    int done;           // 0x1C
    int flag;           // 0x20
    struct {
        u8 r, g, b, a;
    } color;            // 0x24
} ObjEntry;             // size 0x28

typedef struct ObjFxRecord {
    float a;
    int b;
    float c;
    int handle;
} ObjFxRecord;

typedef struct ObjRef {
    u8 unk0[0x38];
    int id;             // 0x38
} ObjRef;

typedef struct MsgFlags {
    u8 unk0[0x18];
    u32 flags;          // 0x18
    u32 unk1C;          // 0x1C
} MsgFlags;

typedef struct ObjMsgData {
    u8 unk0[8];
    u32 flags8;         // 0x08
    u8 unkC[4];
    ObjRef* ref10;      // 0x10
    u8 unk14[8];
    ObjRef* ref1C;      // 0x1C
    ObjRef* ref20;      // 0x20
} ObjMsgData;

typedef struct ObjActorData {
    u8 unk0[4];
    u32 flags;          // 0x04
} ObjActorData;

typedef struct ObjActor {
    u8 unk0[0xA4];
    ObjActorData* data; // 0xA4
} ObjActor;

typedef struct ObjState {
    int (*enter)(void);
    void (*exit)(void);
    int (*update)(float dt, int arg);
    int unkC;
} ObjState;

extern int lbl_804D5374;           // gObjCount
extern int lbl_804D5378;           // gObjState
extern float lbl_804D537C;          // gObjTime
extern int gObjCursor;          // 0x804D5384
extern int lbl_804D5388;        // gObjButtonUp
extern int lbl_804D538C;      // gObjButtonDown
extern float lbl_804D3380;            // gObjLo
extern float lbl_804D3384;            // gObjHi
extern ObjEntry lbl_8049D6C0[];  // gObjEntries
extern ObjState lbl_803BA090[];   // gObjStates

void fn_80202534(void);
void fn_802016DC(int id, int type);
void fn_80202728(float dt);
int fn_80200670(float dt, int arg);
void fn_80201430(int pos, int cursor, int count);
void fn_80201DC0(int index);
int SendMsg(int to, int msg, void* data);
void FxStart(int fx, int a, int b);
extern int lbl_804D3390;       // gObjFxEnabled
extern int lbl_804D5348;        // gObjFxActive
extern int lbl_804D5344;         // gObjFxCount
extern ObjFxRecord lbl_8049D2C0[];   // gObjFxRecords
extern int lbl_804D5330;         // gObjTexture

extern u32 lbl_804D52E8;        // bit per map: available
extern int lbl_804D3378[2];     // -1 when the map screen is disabled
extern int lbl_8049D2B0[4];     // per-map room id, -1 for none

// One RGBA colour per map room (MemAlloc'd; freed by fn_801FE00C).
typedef struct MapColor {
    u8 r, g, b, a;
} MapColor;

extern MapColor* lbl_804D5304;  // room colours
extern MapColor lbl_804D5308;   // saved colour of the highlighted room
extern int lbl_804D5318;        // room (bone) count of the map model
extern u16* lbl_804D531C;       // bone node ids of the map model
extern int lbl_804D336C;        // highlighted room, -1 for none
void* MemAlloc(int size, const char* file, int line);
void MemFree(void* p, const char* file, int line);
u16* fn_80037BAC(int model);
void fn_800390F4(int inst);
int fn_800391DC(int model);

// Sets the colour of map room `room` (a name hash). Retail has no out-of-line copy: fn_801FE2D0 inlines it
// twice (0x801FE7D8 and 0x801FE8EC: AssetFind, ModelFindBone, highlighted/other room store, else the
// DebugPrintf), and its message sits in the .rodata pool before fn_801FDC84's "FearMap2.c" (+0x47 < +0x7C),
// i.e. it is defined above fn_801FDC84.
void fn_80026660(int msg, void* fn, int arg);
static void MapSetRoomColor(u32 room, int r, int g, int b) {
    int bone = ModelFindBone(lbl_804D3378[0], AssetFind(0xF1754BF2, room));
    if (bone > -1 && bone < lbl_804D5318) {
        if (bone == lbl_804D336C) {
            lbl_804D5308.r = r;
            lbl_804D5308.g = g;
            lbl_804D5308.b = b;
        } else {
            lbl_804D5304[bone].r = r;
            lbl_804D5304[bone].g = g;
            lbl_804D5304[bone].b = b;
        }
    } else {
        DebugPrintf("Map:  can't find room %08x to set color to %d %d %d\n", room, r, g, b);
    }
}

// The map's camera: a placement and the lens values (only the fields set here are named).
typedef struct MapCamera {
    PlaceF place;       // 0x00
    u8 unk30[4];
    float f34;          // 0x34
    u8 unk38[8];
    float f40;          // 0x40
    float f44;          // 0x44
    float f48;          // 0x48
    int unk4C;          // 0x4C
    int unk50;          // 0x50
    int unk54;          // 0x54
    u8 unk58[8];
} MapCamera;            // size 0x60

typedef struct MapView {
    MapCamera cam;      // 0x00
    Vec3 eye;           // 0x60
    Vec3 center;        // 0x6C
} MapView;              // size 0x78

// The actors marked on the map.
typedef struct MapActor {
    u8 unk0[0x30];
    void (*handler)(int msg, void* data);   // 0x30
    u8 unk34[0x90 - 0x34];
    int model;          // 0x90
} MapActor;

typedef struct MapMarker {
    MapActor* actor;    // 0x00
    int shown;          // 0x04
} MapMarker;

typedef struct MapMarkerMsg {
    MapActor* actor;
    int unk4[3];
} MapMarkerMsg;

typedef struct MapBounds {
    IVec3 min;          // 0x00
    IVec3 max;          // 0x0C
} MapBounds;

// A model draw override block (the 15 words ModelLoadBlockA/ModelSaveBlockA copy).
typedef struct MapDrawBlock {
    int flags;          // 0x00
    int unk04[7];
    int r, g, b, a;     // 0x20
    int unk30[2];
    MapColor* colors;   // 0x38
} MapDrawBlock;         // size 0x3C

typedef struct MapRooms {
    int mask[8];            // 0x00: rooms that are shown
    MapDrawBlock colorBlock;    // 0x20
    MapDrawBlock markerBlock;   // 0x5C
    MapDrawBlock overrideBlock; // 0x98
} MapRooms;

// Lights handed to the model draw (fn_8003F15C).  The first 0x5C bytes have the layout of u_8018FAE8's
// GhostHintDrawParams; the names and the size are guesses from the stack frame.
typedef struct MapLights {
    int flags;                  // 0x00
    u8 colorTop[4];             // 0x04
    int blend;                  // 0x08
    int mode;                   // 0x0C
    u8 colorBot[4];             // 0x10
    Vec3 dir;                   // 0x14
    int unk20;                  // 0x20
    float scale;                // 0x24
    int unk28;                  // 0x28
    int unk2C;                  // 0x2C
    float colorA[4];            // 0x30
    float colorB[3];            // 0x40
    Vec3 dirEnd;                // 0x4C
    int priority;               // 0x58
    int flags5C;                // 0x5C
    float range;                // 0x60
    int unk64;                  // 0x64
    int unk68;                  // 0x68
    float color6C[4];           // 0x6C
    Vec3 pos;                   // 0x7C
    u8 unk88[0x94 - 0x88];
    int priority94;             // 0x94
    u8 unk98[0x204 - 0x98];
} MapLights;

extern MapView lbl_8049D208;    // camera and its targets
extern PlaceF gFearMtx;         // the player's placement, then the matrix drawn on the map
extern IVec3 lbl_803B9F88;      // view angles (4096 units a turn)
extern Vec3 lbl_803B9F94;       // view target
extern MapBounds lbl_803B9FA0;  // bounds of the shown rooms
extern MapRooms lbl_803B9FB8;
extern float lbl_804D3368;      // camera distance
extern int lbl_804D3370;        // override colour
extern int lbl_804D3374;        // override alpha
extern int lbl_804D52EC;        // blink clock
extern int lbl_804D52F0;        // follow the room under the cursor
extern int lbl_804D52F4;        // draw the room crosses
extern int lbl_804D52F8;        // camera slot used by the map
extern int lbl_804D52FC;        // room nearest to the view ray
extern int lbl_804D5300;        // room to use when none is found
extern MapMarker* lbl_804D530C; // marked actors (VAlloc'd)
extern int lbl_804D5310;        // number of marked actors
extern int lbl_804D5314;        // the override colour is on

void MtxTranspose(Mtx34* out, Mtx34* in);
void fn_800A0168(Mtx34* out, Mtx34* in);
void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
void fn_8009F7A8(MapCamera* cam, Vec3* dir);
float fn_800E1020(Vec3* v);
void fn_800A0100(void* m);
void fn_800A0094(Vec3* out, Vec3* in);
PlaceF* fn_8003A1F0(int model, char* bones, int anim);
void fn_8003F15C(int model, PlaceF* bones, int count, MapLights* lights, MapDrawBlock* block, float time);
void fn_8003D8F4(int model);
int fn_800C6AE8(MapCamera* cam, int a, int b, int c);
void fn_800092CC(void);
void fn_80009E10(void);
void fn_800C5E9C(int arg);
void fn_801D8A68(int a);
struct MapMsg;
int fn_801FE2D0(void* obj, int msg, struct MapMsg* m);
int fn_8001A14C(void* obj, int id);
void fn_801FFD78(PlaceF* place, u8 r, u8 g, u8 b);
void fn_8004320C(PlaceF* src, Mtx34* dst);
void fn_80009324(Mtx34* view, int mode);
int fn_80010448(int tex, int mode);
void fn_80010330(int tex, int mode);
u32 ObjActorFlag10(struct ObjActor* a);
Vec3* fn_801FF9A4(PlaceF* bones);

static inline void MapVecAdd(Vec3* out, Vec3* a, Vec3* b) {
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

static inline void MapVecSub(Vec3* out, Vec3* a, Vec3* b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

// The pose of the current map instance, on the stack of the caller.  Repeated block: fn_801FD994 and twice in
// fn_801FF2B0.
static inline PlaceF* MapPose(void) {
    if (lbl_804D5318 > -1) {
        char* pose = (char*)__alloca(lbl_804D5318 * 0x1C);
        int anim = ModelAnimate(lbl_804D3378[0], pose, 1);
        ModelSetMatrix(lbl_804D3378[0], 0, pose);
        return fn_8003A1F0(lbl_8049D2B0[0], pose, anim);
    }
    return 0;
}

// Points the camera at the target from the view angles.  Repeated block: fn_801FD994 and fn_801FE068.
static inline void MapPlaceCamera(void) {
    Vec3 rot;
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 dir;
    Mtx34 m;

    rot.z = 359.0f * (float)(lbl_803B9F88.z + 0x800) / 4096.0f;
    rot.y = 0.0f;
    rot.x = -359.0f * (float)(lbl_803B9F88.x + 0x800) / 4096.0f;
    MtxSetEuler(&m, &rot);
    fn_800A0168(&m, &m);
    fn_800A0030(&dir, &m, &up);
    lbl_8049D208.cam.place.pos.x = dir.x * lbl_804D3368 + lbl_803B9F94.x;
    lbl_8049D208.cam.place.pos.y = dir.y * lbl_804D3368 + lbl_803B9F94.y;
    lbl_8049D208.cam.place.pos.z = dir.z * lbl_804D3368 + lbl_803B9F94.z;
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    fn_8009F7A8(&lbl_8049D208.cam, &dir);
    lbl_8049D208.eye.x = 8.0f * (dir.x * lbl_804D3368) + lbl_803B9F94.x;
    lbl_8049D208.eye.y = 8.0f * (dir.y * lbl_804D3368) + lbl_803B9F94.y;
    lbl_8049D208.eye.z = 8.0f * (dir.z * lbl_804D3368) + lbl_803B9F94.z;
}

// Distance of `to` from the line through `point` and `from`, as the sine of the angle between them.
// Repeated block in fn_801FF9A4.
static inline float MapRayDistance(Vec3* point, Vec3* from, Vec3* to) {
    Vec3 dir;
    Vec3 cross;

    MapVecSub(&dir, to, from);
    float length = fn_800E1020(&dir);
    if (0.0f == length) {
        return 0.0f;
    }
    float x = from->x - point->x;
    float y = from->y - point->y;
    float z = from->z - point->z;
    cross.x = dir.y * z - dir.z * y;
    cross.y = dir.z * x - dir.x * z;
    cross.z = dir.x * y - dir.y * x;
    return fn_800E1020(&cross) / length;
}

// 0x801FD994 marks map `map` as available and moves the view to the player.
void fn_801FD994(int map) {
    int i;

    if ((lbl_804D52E8 & (1 << map)) == 0) {
        if (lbl_804D3378[0] != -1) {
            fn_8003D8F4(lbl_804D3378[0]);
            for (i = 0; i < lbl_804D5310; i++) {
                if (lbl_804D530C[i].shown != 0) {
                    fn_8003D8F4(lbl_804D530C[i].actor->model);
                }
            }
        }
        lbl_804D52E8 |= 1 << map;
        lbl_803B9F88.z = 0;
        lbl_803B9F88.x = 0x320;
        lbl_804D3368 = 35000.0f;
        struct Actor* player = GetPlayer();
        if (player != 0) {
            ActorGetMatrix((Mtx34*)&gFearMtx, player);
            lbl_803B9F94.x = gFearMtx.pos.x;
            lbl_803B9F94.y = gFearMtx.pos.y;
            lbl_803B9F94.z = gFearMtx.pos.z;
            MapPlaceCamera();
            PlaceF* bones = MapPose();
            if (bones != 0) {
                Vec3* room = fn_801FF9A4(bones);
                lbl_8049D208.center.x = room->x;
                lbl_8049D208.center.y = room->y;
                lbl_8049D208.center.z = room->z;
            }
        }
    }
}

// 0x801FDC84 binds the map model `model` (-1 for none): releases the old per-map instances and room colours,
// then makes four instances and fills every room with the default colour.
void fn_801FDC84(int model) {
    int k;
    int i;
    int j;
    if (lbl_804D3378[0] != -1) {
        for (k = 0; k < 4; k++) {
            fn_800390F4(lbl_8049D2B0[k]);
        }
        if (lbl_804D5304 != 0) {
            MemFree(lbl_804D5304, "FearMap2.c", 0x547);
            lbl_804D5304 = 0;
        }
    }
    lbl_804D3378[0] = model;
    if (model != -1) {
        lbl_804D5318 = ModelBoneCount(model);
        if (lbl_804D5318 > 0x100) {
            lbl_804D3378[0] = -1;
            return;
        }
        lbl_804D531C = fn_80037BAC(lbl_804D3378[0]);
        for (i = 0; i < 4; i++) {
            lbl_8049D2B0[i] = fn_800391DC(lbl_804D3378[0]);
            for (j = 0; j < lbl_804D5318; j++) {
                ModelNodeSetup(lbl_8049D2B0[i], lbl_804D531C[j], 0, 1);
            }
        }
        if (lbl_804D5318 > -1) {
            lbl_804D5304 = (MapColor*)MemAlloc(lbl_804D5318 * 4, "FearMap2.c", 0x56C);
            for (i = 0; i < lbl_804D5318; i++) {
                lbl_804D5304[i].r = 0x3C;
                lbl_804D5304[i].g = 0xAF;
                lbl_804D5304[i].b = 0xFF;
                lbl_804D5304[i].a = 8;
            }
        }
    }
}
void fn_800C6760(int slot, int view);
void fn_801FF2B0(int arg);
void fn_800C6560(int slot, int view);

// 0x801FDE34 opens map `map` (0-3) if it is available; prints "Map not available" otherwise.
int fn_801FDE34(int map) {
    if (map >= 0 && map < 4 && (lbl_804D52E8 & (1 << map))) {
        if (lbl_804D3378[0] != -1 && lbl_8049D2B0[map] != -1) {
            fn_800C6760(lbl_804D52F8, map);
            fn_800C5E9C(0);
            fn_801FF2B0(0);
            fn_800C6560(lbl_804D52F8, map);
            return 1;
        }
        TextSetStyle(0xAC, 0xB6, 0xC0, 0xFF, 0x10, 4, -1, -1, 2, 0, 0, 0);
        TextSetBox(0, 0x280, 0, 0x104);
        DebugText("Map not available");
    }
    return 0;
}
void fn_801FEACC(int unused, float dt);
float fn_800D8BE4(int pad, int stick, int axis, int raw);        // controller axis
float fn_800A1394(float deg);   // sine of an angle in degrees

// 0x801FDF38 map screen update: advances the blink clock, draws, closes the map on the pad button and
// pulses the highlighted room's alpha.
void fn_801FDF38(int pad, float dt) {
    lbl_804D52EC += (int)dt;
    fn_801FEACC(0, dt);
    if (PadPressed(pad, 0, 4) == 1) {
        GhostActionSetActive(0);
    } else if (lbl_804D336C != -1) {
        lbl_804D5304[lbl_804D336C].a = 16.0f * fn_800A1394(0.5f * lbl_804D52EC) + 32.0f;
    }
}
// 0x801FE008: empty hook (called from u_80157730).
void fn_801FE008(void) {
}

// 0x801FE00C releases the map buffers.
void fn_801FE00C(void) {
    if (lbl_804D5304 != 0) {
        MemFree(lbl_804D5304, "FearMap2.c", 0x4DF);
        lbl_804D5304 = 0;
    }
    if (lbl_804D530C != 0) {
        VFree(lbl_804D530C);
        lbl_804D530C = 0;
    }
}
// 0x801FE068 sets up the map screen: no map, the camera, the message handler and the marker list.
void fn_801FE068(void) {
    int i;

    lbl_804D52E8 = 0;
    lbl_804D3378[0] = -1;
    lbl_8049D2B0[0] = -1;
    lbl_8049D2B0[1] = -1;
    lbl_8049D2B0[2] = -1;
    lbl_8049D2B0[3] = -1;
    MapPlaceCamera();
    lbl_804D52F8 = fn_800C6AE8(&lbl_8049D208.cam, 0, 0, 0);
    lbl_8049D208.cam.f34 = 50.0f;
    lbl_8049D208.cam.f40 = 500000.0f;
    lbl_8049D208.cam.f44 = 470000.0f;
    lbl_8049D208.cam.f48 = 500000.0f;
    lbl_8049D208.cam.unk4C = 0;
    lbl_8049D208.cam.unk50 = 8;
    lbl_8049D208.cam.unk54 = 0x10;
    for (i = 0; i < 8; i++) {
        lbl_803B9FB8.mask[i] = 0;
    }
    lbl_804D336C = -1;
    fn_80026660(0x54, (void*)fn_801FE2D0, 0);
    lbl_804D5310 = 0;
    lbl_804D530C = (MapMarker*)VAlloc(0x400);
}
// The argument block of the map screen's messages (0x7600-0x7605); the words are reused per message.
typedef struct MapMsg {
    int unk0;           // 0x00
    union {
        int id;         // 0x04: a model id (0x7600), an event name (0x7601/2/5) or a room name (0x7603/4)
        const char* name;
    } u;
    int arg8;           // 0x08
    int argC;           // 0x0C
    int arg10;          // 0x10
    int arg14;          // 0x14
} MapMsg;

// Shows or hides the map room of bone node `id` and counts the marked actors standing in `room`; returns the bone
// index, -1 when the model has none. Retail repeats the block for messages 0x7601, 0x7602 and 0x7605.
static inline int MapShowBone(int id, int room, int show) {
    int j;
    int i;

    for (i = 0; i < lbl_804D5318; i++) {
        if (id == lbl_804D531C[i]) {
            if (show != 0) {
                if (!(lbl_803B9FB8.mask[i / 32] & (1 << (i & 31)))) {
                    lbl_803B9FB8.mask[i / 32] |= 1 << (i & 31);
                    if (room != 0) {
                        for (j = 0; j < lbl_804D5310; j++) {
                            if (fn_8001A14C(lbl_804D530C[j].actor, room) != 0) {
                                lbl_804D530C[j].shown++;
                            }
                        }
                    }
                    ModelNodeSetup(lbl_8049D2B0[0], id, 1, 0);
                }
            } else {
                if (lbl_803B9FB8.mask[i / 32] & (1 << (i & 31))) {
                    lbl_803B9FB8.mask[i / 32] &= ~(1 << (i & 31));
                    if (room != 0) {
                        for (j = 0; j < lbl_804D5310; j++) {
                            if (fn_8001A14C(lbl_804D530C[j].actor, room) != 0) {
                                lbl_804D530C[j].shown--;
                            }
                        }
                    }
                    ModelNodeSetup(lbl_8049D2B0[0], id, 0, 0);
                }
            }
            return i;
        }
    }
    return -1;
}

// Highlights (or un-highlights) the room of bone node `id` in the given colour.
static inline int MapHighlightBone(int id, int on, int r, int g, int b) {
    int i;

    if (on != 0) {
        for (i = 0; i < lbl_804D5318; i++) {
            if (id == lbl_804D531C[i]) {
                break;
            }
        }
        if (i != lbl_804D5318) {
            if (lbl_804D336C != -1) {
                lbl_804D5304[lbl_804D336C] = lbl_804D5308;
            }
            lbl_804D336C = i;
            lbl_804D5308 = lbl_804D5304[i];
            lbl_804D5304[lbl_804D336C].r = r;
            lbl_804D5304[lbl_804D336C].g = g;
            lbl_804D5304[lbl_804D336C].b = b;
            return 1;
        }
    } else {
        for (i = 0; i < lbl_804D5318; i++) {
            if (id == lbl_804D531C[i]) {
                break;
            }
        }
        if (i == lbl_804D336C) {
            lbl_804D5304[lbl_804D336C] = lbl_804D5308;
            lbl_804D336C = -1;
            return 1;
        }
    }
    return 0;
}

// 0x801FE2D0 handles the map screen's messages.
int fn_801FE2D0(void* obj, int msg, MapMsg* m) {
    switch (msg) {
    case 0x7600:
        fn_801FDC84(m->u.id);
        return 1;
    case 0x7601: {
        int room = RoomFindByHash(GameEvent(0xD9044CBB, m->u.id));
        return MapShowBone(m->u.id, room, 1) != -1;
    }
    case 0x7602: {
        int room = RoomFindByHash(GameEvent(0xD9044CBB, m->u.id));
        if (m->arg8 != 0) {
            MapShowBone(m->u.id, room, m->arg8);
        }
        return MapHighlightBone(m->u.id, m->arg8, m->argC, m->arg10, m->arg14);
    }
    case 0x7603:
        MapSetRoomColor(StrHash(m->u.name), m->arg8, m->argC, m->arg10);
        return 1;
    case 0x7604:
        MapSetRoomColor(StrHash(m->u.name), 0x3C, 0xAF, 0xFF);
        return 1;
    case 0x7605: {
        int room = RoomFindByHash(GameEvent(0xD9044CBB, m->u.id));
        return MapShowBone(m->u.id, room, 0) != -1;
    }
    }
    return 0;
}
// One-time initialisers behind the guard bytes at 0x804D5324 and 0x804D532C; the names and the form of the
// initialisers are guesses.
static inline float MapZeroTime(void) {
    return 0.0f;
}

static inline int MapFalse(void) {
    return 0;
}

// 0x801FEACC moves the map view with the controller: the sticks turn, zoom and pan, button 3 returns to the
// player.
void fn_801FEACC(int unused, float dt) {
    static float sIdle = MapZeroTime();
    static int sReturning = MapFalse();
    int reset = 0;
    Mtx34 m;
    Vec3 move;
    Vec3 localCenter;
    Vec3 local;
    Vec3 offset;
    float turnX = fn_800D8BE4(0, 0xC, 0, 0);

    if (-99.0f != turnX) {
        float turnY = fn_800D8BE4(0, 0xC, 1, 0);
        float zoomIn = fn_800D8BE4(0, 0xC, 3, 0);
        float zoomOut = fn_800D8BE4(0, 0xC, 2, 0);
        float panX = fn_800D8BE4(0, 0xC, 5, 0);
        float panY = fn_800D8BE4(0, 0xC, 4, 0);
        float scale = lbl_804D3368 / 10000.0f;

        if (scale < 1.0f) {
            scale = 1.0f;
        }
        if (0.0f != turnX) {
            lbl_803B9F88.x -= (int)(24.0f * turnX * dt / 16.666666f);
            if (lbl_803B9F88.x < 0) {
                lbl_803B9F88.x = 0;
            } else if (lbl_803B9F88.x > 0x3FF) {
                lbl_803B9F88.x = 0x3FF;
            }
        }
        if (0.0f != turnY) {
            lbl_803B9F88.z += (int)(24.0f * turnY * dt / 16.666666f);
            if (lbl_803B9F88.z < -0x7FF) {
                lbl_803B9F88.z += 0x1000;
            } else if (lbl_803B9F88.z > 0x800) {
                lbl_803B9F88.z -= 0x1000;
            }
        }
        if (0.0f != zoomIn || 0.0f != zoomOut) {
            lbl_804D3368 += scale * (384.0f * zoomIn * dt / 16.666666f);
            lbl_804D3368 -= scale * (384.0f * zoomOut * dt / 16.666666f);
            if (lbl_804D3368 < 1024.0f) {
                lbl_804D3368 = 1024.0f;
            } else if (lbl_804D3368 > 130000.0f) {
                lbl_804D3368 = 130000.0f;
            }
        }
        if (PadPressed(0, 0xC, 3) != 0) {
            sIdle = 0.0f;
            reset = 1;
            lbl_8049D208.center.x = gFearMtx.pos.x;
            lbl_8049D208.center.y = gFearMtx.pos.y;
            lbl_8049D208.center.z = gFearMtx.pos.z;
            sReturning = 1;
        }
        if (reset != 0 || (0.0f == panX && 0.0f == panY && 0.0f == turnX && 0.0f == turnY && 0.0f == zoomIn &&
                           0.0f == zoomOut)) {
            sIdle = -dt;
            if (sIdle < 0.0f) {
                MapVecSub(&offset, &lbl_8049D208.cam.place.pos, &lbl_803B9F94);
                fn_800A0030(&local, (Mtx34*)&lbl_8049D208, &offset);
                MapVecSub(&offset, &lbl_8049D208.cam.place.pos, &lbl_8049D208.center);
                fn_800A0030(&localCenter, (Mtx34*)&lbl_8049D208, &offset);
                MapVecSub(&offset, &localCenter, &local);
                lbl_804D3368 -= 0.1f * offset.y;
                if (lbl_804D3368 < 1024.0f) {
                    lbl_804D3368 = 1024.0f;
                } else if (lbl_804D3368 > 130000.0f) {
                    lbl_804D3368 = 130000.0f;
                }
                fn_800A0100(&lbl_8049D208);
                fn_800A0094(&offset, &offset);
                lbl_803B9F94.x -= 0.1f * offset.x;
                lbl_803B9F94.y -= 0.1f * offset.y;
                lbl_803B9F94.z -= 0.1f * offset.z;
            }
            if (sReturning != 0) {
                lbl_804D3368 += 0.1 * (35000.0f - lbl_804D3368);
                lbl_803B9F88.z += (int)(float)(0.1 * -lbl_803B9F88.z);
                lbl_803B9F88.x += (int)(float)(0.1 * (0x320 - lbl_803B9F88.x));
            }
            lbl_804D52F0 = 0;
        } else {
            sReturning = 0;
            sIdle = 1000.0f;
            if (0.0f != panX || 0.0f != panY) {
                move.x = panX;
                move.y = 0.0f;
                move.z = panY;
                fn_800A0168(&m, (Mtx34*)&lbl_8049D208);
                fn_800A0030(&move, &m, &move);
                float step = 72.0f * (scale * (dt / 16.666666f));
                move.x *= step;
                move.y *= step;
                move.z *= step;
                if (lbl_803B9F88.x > 0x200) {
                    move.z = 0.0f;
                }
                lbl_803B9F94.x += move.x;
                lbl_803B9F94.y += move.y;
                lbl_803B9F94.z += move.z;
                MapVecSub(&move, &lbl_803B9F94, &lbl_8049D208.center);
                lbl_804D52F0 = 1;
            }
        }
        MapPlaceCamera();
    }
}
// 0x801FF2B0 draws the map: the model with its room colours, the room crosses, the marked actors and the
// player's arrow.
void fn_801FF2B0(int arg) {
    Vec3 light = { 0.0f, 0.8f, 0.2f };
    int i;

    GXSetDither(0);
    PlaceF* bones = MapPose();
    if (bones != 0) {
        int saved[15];
        MapMarkerMsg msg;
        MapLights lights;

        fn_800A0100(&lbl_8049D208.cam);
        fn_800A0094(&light, &light);
        lights.flags = 1;
        lights.colorTop[0] = 8;
        lights.colorTop[1] = 8;
        lights.colorTop[2] = 8;
        lights.colorTop[3] = 0xFF;
        lights.blend = 2;
        lights.mode = 1;
        lights.dir = light;
        lights.unk20 = 0;
        lights.unk2C = 0;
        lights.colorA[0] = 1.0f;
        lights.colorA[1] = 1.0f;
        lights.colorA[2] = 1.0f;
        lights.colorA[3] = 1.0f;
        lights.dirEnd = light;
        lights.priority = -0x20;
        lights.flags5C = 1;
        lights.range = 16384.0f;
        lights.unk68 = 0;
        lights.color6C[0] = 1.0f;
        lights.color6C[1] = 1.0f;
        lights.color6C[2] = 1.0f;
        lights.color6C[3] = 1.0f;
        lights.pos = lbl_803B9F94;
        lights.priority94 = -0x20;

        if (lbl_804D5314 != 0) {
            lbl_803B9FB8.overrideBlock.r = lbl_804D3370;
            lbl_803B9FB8.overrideBlock.g = lbl_804D3370;
            lbl_803B9FB8.overrideBlock.b = lbl_804D3370;
            lbl_803B9FB8.overrideBlock.a = lbl_804D3374;
            fn_8003F15C(lbl_8049D2B0[0], bones, lbl_804D5318, &lights, &lbl_803B9FB8.overrideBlock, 1.0f);
        } else {
            fn_8003F15C(lbl_8049D2B0[0], bones, lbl_804D5318, &lights, 0, 1.0f);
        }
        for (i = 0; i < lbl_804D5310; i++) {
            if (lbl_804D530C[i].shown != 0 && ActorIsActive((struct Actor*)lbl_804D530C[i].actor)) {
                msg.actor = lbl_804D530C[i].actor;
                msg.actor->handler(0, &msg);
            }
        }
        fn_80009E10();
        fn_800C5E9C(0);
        if (lbl_804D52FC != lbl_804D336C) {
            lbl_804D5304[lbl_804D52FC].a = 0x20;
        }
        bones = MapPose();
        lbl_803B9FB8.colorBlock.colors = lbl_804D5304;
        fn_8003F15C(lbl_8049D2B0[0], bones, lbl_804D5318, 0, &lbl_803B9FB8.colorBlock, 1.0f);
        if (lbl_804D52F0 != 0) {
            Vec3* room = fn_801FF9A4(bones);
            lbl_8049D208.center.x = room->x;
            lbl_8049D208.center.y = room->y;
            lbl_8049D208.center.z = room->z;
        }
        if (lbl_804D52F4 != 0) {
            fn_800092CC();
            for (i = 0; i < lbl_804D5318; i++) {
                if (lbl_803B9FB8.mask[i / 32] & (1 << (i & 31))) {
                    u8 c = 0x40;
                    if (i == lbl_804D52FC) {
                        c = 0xFF;
                    }
                    Vec3 axisX = { 512.0f, 0.0f, 0.0f };
                    Vec3 axisY = { 0.0f, 512.0f, 0.0f };
                    Vec3 axisZ = { 0.0f, 0.0f, 512.0f };
                    Vec3 from;
                    Vec3 to;

                    fn_801D8A68(2);
                    Draw3DBeginLine(-3, 0, 4.0f);
                    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
                    MapVecAdd(&from, &bones[i].pos, &axisX);
                    MapVecSub(&to, &bones[i].pos, &axisX);
                    DrawLine(&from.x, &to.x, c, c, c, 0xFF, c, c, c, 0xFF);
                    MapVecAdd(&from, &bones[i].pos, &axisY);
                    MapVecSub(&to, &bones[i].pos, &axisY);
                    DrawLine(&from.x, &to.x, c, c, c, 0xFF, c, c, c, 0xFF);
                    MapVecAdd(&from, &bones[i].pos, &axisZ);
                    MapVecSub(&to, &bones[i].pos, &axisZ);
                    DrawLine(&from.x, &to.x, c, c, c, 0xFF, c, c, c, 0xFF);
                    DrawDisableTexOffsets();
                    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
                }
            }
        }
        ModelLoadBlockA(saved);
        for (i = 0; i < lbl_804D5310; i++) {
            if (lbl_804D530C[i].shown != 0 && ActorIsActive((struct Actor*)lbl_804D530C[i].actor)) {
                if (ObjActorFlag10((struct ObjActor*)lbl_804D530C[i].actor)) {
                    lbl_803B9FB8.markerBlock.r = 0;
                    lbl_803B9FB8.markerBlock.g = 0;
                    lbl_803B9FB8.markerBlock.b = 0xFF;
                    lbl_803B9FB8.markerBlock.a = 0x20;
                } else {
                    lbl_803B9FB8.markerBlock.r = 0xFF;
                    lbl_803B9FB8.markerBlock.g = 0;
                    lbl_803B9FB8.markerBlock.b = 0;
                    lbl_803B9FB8.markerBlock.a = 0x20;
                }
                ModelSaveBlockA((int*)&lbl_803B9FB8.markerBlock);
                msg.actor = lbl_804D530C[i].actor;
                msg.actor->handler(0, &msg);
            }
        }
        ModelSaveBlockA(saved);
        fn_80009E10();
        lbl_804D5304[lbl_804D52FC].a = 8;
        GXSetDither(1);
        u8 pulse = 64.0f * fn_800A1394((float)(lbl_804D52EC / 2)) + 192.0f;
        fn_801FFD78(&gFearMtx, pulse, pulse, 0x80);
    }
}

// 0x801FF9A4 finds the shown room nearest to the view ray (and collects the shown rooms' bounds); returns its
// position, or the player's when there is none.
Vec3* fn_801FF9A4(PlaceF* bones) {
    int best = -1;
    int i;
    float bestDistance = MapRayDistance(&lbl_8049D208.cam.place.pos, &lbl_8049D208.eye, &gFearMtx.pos);

    lbl_803B9FA0.min.x = lbl_803B9FA0.max.x = gFearMtx.pos.x;
    lbl_803B9FA0.min.y = lbl_803B9FA0.max.y = gFearMtx.pos.y;
    lbl_803B9FA0.min.z = lbl_803B9FA0.max.z = gFearMtx.pos.z;
    for (i = 0; i < lbl_804D5318; i++) {
        if (lbl_803B9FB8.mask[i / 32] & (1 << (i & 31))) {
            lbl_803B9FA0.min.x = lbl_803B9FA0.min.x < (int)bones[i].pos.x ? lbl_803B9FA0.min.x : (int)bones[i].pos.x;
            lbl_803B9FA0.min.y = lbl_803B9FA0.min.y < (int)bones[i].pos.y ? lbl_803B9FA0.min.y : (int)bones[i].pos.y;
            lbl_803B9FA0.min.z = lbl_803B9FA0.min.z < (int)bones[i].pos.z ? lbl_803B9FA0.min.z : (int)bones[i].pos.z;
            lbl_803B9FA0.max.x = lbl_803B9FA0.max.x > (int)bones[i].pos.x ? lbl_803B9FA0.max.x : (int)bones[i].pos.x;
            lbl_803B9FA0.max.y = lbl_803B9FA0.max.y > (int)bones[i].pos.y ? lbl_803B9FA0.max.y : (int)bones[i].pos.y;
            lbl_803B9FA0.max.z = lbl_803B9FA0.max.z > (int)bones[i].pos.z ? lbl_803B9FA0.max.z : (int)bones[i].pos.z;
            float distance = MapRayDistance(&lbl_8049D208.cam.place.pos, &lbl_8049D208.eye, &bones[i].pos);
            if (distance < bestDistance) {
                bestDistance = distance;
                best = i;
            }
        }
    }
    lbl_803B9FA0.min.x -= 30000;
    lbl_803B9FA0.min.y -= 30000;
    lbl_803B9FA0.min.z -= 30000;
    lbl_803B9FA0.max.x += 30000;
    lbl_803B9FA0.max.y += 30000;
    lbl_803B9FA0.max.z += 30000;
    if (best == -1) {
        lbl_804D52FC = lbl_804D5300;
        return &gFearMtx.pos;
    }
    lbl_804D52FC = best;
    return &bones[best].pos;
}

// 0x801FFD78 draws the player marker on the map model: a pyramid pointing up and four fins below it, in `place`.
void fn_801FFD78(PlaceF* place, u8 r, u8 g, u8 b) {
    Mtx34 view;

    fn_8004320C(place, &view);
    fn_80009324(&view, 0);
    GfxSetVtxDesc(2);
    GfxSetMaterial(0);
    if (fn_80010448(-4, 0) == 2) {
        fn_80010330(-4, 0);
    }
    fn_801D8A68(2);
    GfxSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXBegin(GX_TRIANGLES, GX_VTXFMT2, 12);
    GXPosition3f32(0.0f, 1024.0f, 0.0f);
    GXColor4u8(r, g, b, 0xC0);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-512.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, -512.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 1024.0f, 0.0f);
    GXColor4u8(r, g, b, 0xC0);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(512.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, -512.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 1024.0f, 0.0f);
    GXColor4u8(r, g, b, 0xC0);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(512.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, 512.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 1024.0f, 0.0f);
    GXColor4u8(r, g, b, 0xC0);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-512.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, 512.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXBegin(GX_QUADS, GX_VTXFMT2, 16);
    GXPosition3f32(0.0f, 0.0f, 256.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, -1024.0f, 256.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(256.0f, -1024.0f, 0.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(256.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, -256.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, -1024.0f, -256.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(256.0f, -1024.0f, 0.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(256.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, 256.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, -1024.0f, 256.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-256.0f, -1024.0f, 0.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-256.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 0.0f, -256.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, -1024.0f, -256.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-256.0f, -1024.0f, 0.0f);
    GXColor4u8(r, g, b, 8);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(-256.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, 0x80);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
}

// TODO (not drafted yet, 0x8B8 bytes at 0x801FFD78)

// 0x80200630
void fn_80200630(void) {
    fn_80202534();
}

// 0x80200650
void fn_80200650(float dt) {
    fn_80202728(dt);
}

extern MapColor lbl_804D5334;   // objective text colours: done and new, per entry type
extern MapColor lbl_804D5338;
extern MapColor lbl_804D533C;
extern MapColor lbl_804D5340;
extern ObjList* lbl_804D5380;   // the entries (indices) whose colour is still fading
extern float lbl_804D3388;      // fade length
extern float lbl_804D338C;      // fade delay

// Whether entry `index` is in the list of fading entries.  Repeated block: twice in fn_80200670.
static inline int ObjIsFading(int index) {
    int* p = (int*)lbl_804D5380->Begin();
    int* end = (int*)lbl_804D5380->End();
    for (; p != end; p++) {
        if (*p == index) {
            return 1;
        }
    }
    return 0;
}

// 0x80200670 scrolls and draws the Objectives list; a new entry is revealed by a fading edge that runs through
// its text.  Text control codes: 1 starts a run of characters, 2 a colour.
int fn_80200670(float dt, int title) {
    int i;

    if (lbl_804D5374 > 0) {
        if (lbl_804D5388 != 0 && PadPressed(1, 0, 0) == 1) {
            gObjCursor--;
        }
        if (lbl_804D538C != 0 && PadPressed(1, 0, 1) == 1) {
            gObjCursor++;
        }
        TextSetStyle(0xFF, 0xFF, 0xFF, 0xFF, 0x18, 0, 0, 0, 0, 0, 0, 0);
        TextSetBox(0x10, 0x270, 0x2E, 0x1B2);
        if (title != 0) {
            DebugText("Objectives");
        }
        TextSetSize(0x10);
        TextSetMode(0);
        TextSetPosition(0, -2);
        TextSetRect(0x32, 0x24E, 0x50, 0x190, gObjCursor, 0x7FFF, (int)fn_80201430, 0);

        for (i = 0; i < lbl_804D5374; i++) {
            ObjEntry* e = &lbl_8049D6C0[i];
            if (e->state != 0 && e->asset != -1 && e->done == 0) {
                int indent;
                int bulletX;

                TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                TextSetAlign(0);
                switch (e->group) {
                    case 0x44FA364:
                        TextSetSize(0xE);
                        TextSetOrigin(1, e->current != 0 ? -1 : 5, 0);
                        bulletX = 5;
                        indent = 0xE;
                        if (e->current != 0) {
                            TextDrawChar(lbl_804D5330);
                            DebugText(" ");
                        }
                        break;
                    case 0:
                        indent = 0x13;
                        if (e->current != 0) {
                            indent = 0xC;
                        }
                        TextSetSize(0xD);
                        if (i + 1 < lbl_804D5374 && e[1].group != 0 && e[1].group != 0x44FA364) {
                            TextSetOrigin(1, -1, indent);
                            bulletX = 1;
                            indent = 0x1A;
                        } else {
                            TextSetOrigin(1, -1, indent);
                            bulletX = 5;
                            indent = 0x1A;
                        }
                        if (e->current != 0) {
                            TextDrawChar(lbl_804D5330);
                            DebugText(" ");
                        } else {
                            DebugText("\xb7");
                        }
                        break;
                    default:
                        if (ObjIsFading(i) || e->current != 0) {
                            indent = 0x1D;
                        } else {
                            indent = 0x20;
                        }
                        TextSetSize(0xC);
                        if (i + 1 < lbl_804D5374 && (e[1].group == 0 || e[1].group == 0x44FA364)) {
                            TextSetOrigin(1, -1, indent);
                            bulletX = 5;
                            indent = 0x2B;
                        } else {
                            TextSetOrigin(1, -1, indent);
                            bulletX = 1;
                            indent = 0x2B;
                        }
                        if (ObjIsFading(i) || e->current != 0) {
                            TextDrawChar(lbl_804D5330);
                            DebugText(" ");
                        } else {
                            DebugText("-");
                        }
                        break;
                }

                unsigned long length;
                const char* text = StrGetIndex(e->asset, &length);
                int width = 6.0f * (e->timer / lbl_804D3380) + 0.99f;
                char buf[0x100];
                buf[0xFF] = 0;
                buf[0xFE] = 0;
                memset(buf, 1, 0x100);
                int alpha = 0xFF - width * 150 / 6;
                int copies = width * 2 + 1;
                int step = alpha / copies;
                int start = 0;
                int pos = 0;

                while (pos < (int)length) {
                    int more = 1;
                    int newline = 0;
                    int k;

                    while (more != 0 && pos < (int)length) {
                        if (buf[pos] != 0) {
                            buf[pos] = *text;
                        } else {
                            buf[pos] = 1;
                        }
                        switch (buf[pos]) {
                            case 1: {
                                text++;
                                pos++;
                                int n = strlen(text);
                                memcpy(&buf[pos], text, n + 1);
                                for (k = 0; k < n; k++) {
                                    if (buf[pos + k] == '\n') {
                                        break;
                                    }
                                }
                                if (k < n) {
                                    pos += k;
                                    text += k;
                                    buf[pos] = 0;
                                    newline = 1;
                                    more = 0;
                                } else {
                                    pos += strlen(text) + 1;
                                    text += strlen(text) + 1;
                                }
                                break;
                            }
                            case 2: {
                                buf[pos + 1] = text[1];
                                buf[pos + 2] = text[2];
                                buf[pos + 3] = text[3];
                                char* c = &buf[pos + 4];
                                *c = text[4];
                                if (c[-1] == -1 && c[-2] == -1 && c[-3] == -1) {
                                    c[-1] = e->color.b;
                                    c[-2] = e->color.g;
                                    c[-3] = e->color.r;
                                }
                                *c = alpha / copies;
                                pos += 5;
                                text += 5;
                                break;
                            }
                        }
                    }
                    TextSetColor(e->color.r, e->color.g, e->color.b, step & 0xFF);
                    int count = newline + (pos - start);
                    for (k = 0; k < copies; k++) {
                        if (k != width * 2) {
                            TextSetOrigin(1, -1, indent + width - k);
                        } else {
                            TextSetOrigin(1, bulletX, indent + width - k);
                        }
                        TextDraw(&buf[start], count);
                    }
                    start = pos;
                }
            }
        }
    }
    return lbl_804D5378;
}
// 0x80200D28 state update: fades the first pending entry from its "new" colour to the "done" colour.
int fn_80200D28(float dt) {
    u8 fr, fg, fb, tr, tg, tb;

    for (int i = 0; i < lbl_804D5380->Count() && i < 1; i++) {
        ObjEntry* e = &lbl_8049D6C0[*(int*)lbl_804D5380->mUnk0C];
        e->flag = (float)e->flag + dt;
        float t = ((float)e->flag - lbl_804D338C) / lbl_804D3388;
        float p = 0.0f > t ? 0.0f : t;
        float q = 1.0f - p;

        switch (e->type) {
            case 0xE0B6355E:
                fr = lbl_804D5340.r;
                fg = lbl_804D5340.g;
                fb = lbl_804D5340.b;
                tr = lbl_804D5338.r;
                tg = lbl_804D5338.g;
                tb = lbl_804D5338.b;
                break;
            case 0x0AEB2139:
                fr = lbl_804D533C.r;
                fg = lbl_804D533C.g;
                fb = lbl_804D533C.b;
                tr = lbl_804D5334.r;
                tg = lbl_804D5334.g;
                tb = lbl_804D5334.b;
                break;
        }
        if (p >= 1.0f) {
            switch (e->type) {
                case 0xE0B6355E:
                    e->color.r = lbl_804D5338.r;
                    e->color.g = lbl_804D5338.g;
                    e->color.b = lbl_804D5338.b;
                    e->color.a = lbl_804D5338.a;
                    break;
                case 0x0AEB2139:
                    e->color.r = lbl_804D5334.r;
                    e->color.g = lbl_804D5334.g;
                    e->color.b = lbl_804D5334.b;
                    e->color.a = lbl_804D5334.a;
                    break;
            }
            lbl_804D5380->Erase(lbl_804D5380->mUnk0C, sizeof(void*));
        } else {
            e->color.r = p * tr + q * fr;
            e->color.g = p * tg + q * fg;
            e->color.b = p * tb + q * fb;
        }
    }
    return lbl_804D5378;
}

// 0x80201014 advances the per-entry timers; returns 3 when every entry is ready, else the current state.
int ObjMenuAdvance(float dt) {
    ObjEntry* e = lbl_8049D6C0;
    int n = lbl_804D5374;
    int i;
    int ok = 1;
    float t = lbl_804D537C;
    float limit;
    for (i = 0; i < n; i++) {
        if (i != 0) {
            limit = (float)i * ((lbl_804D3384 - lbl_804D3380) / (float)n - 1.0f);
        } else {
            limit = 0.0f;
        }
        if (t > limit) {
            if (e->timer > 0.0f) {
                ok = 0;
                e->timer = e->timer - dt;
                if (e->timer < 0.0f) {
                    e->timer = 0.0f;
                }
            }
        } else {
            ok = 0;
        }
        e++;
    }
    return ok ? 3 : lbl_804D5378;
}

// 0x802010F8 resets the menu clock and clears every entry's flag.
int ObjMenuClearFlags(void) {
    int i;
    lbl_804D537C = 0.0f;
    for (i = 0; i < lbl_804D5374; i++) {
        lbl_8049D6C0[i].flag = 0;
    }
    return 1;
}

// 0x802011A4 resets the menu clock.
int ObjMenuResetClock(void) {
    lbl_804D537C = 0.0f;
    return 1;
}

// 0x802011B4 sets every entry's timer to the base delay and resets the clock.
int ObjMenuSetTimers(void) {
    int i;
    for (i = 0; i < lbl_804D5374; i++) {
        lbl_8049D6C0[i].timer = lbl_804D3380;
    }
    lbl_804D537C = 0.0f;
    return 1;
}

// 0x80201260 runs the objectives state machine for one frame.
void fn_80201260(float dt, int arg, int closing) {   // ObjMenuUpdate; called from other units
    int next;
    lbl_804D537C = lbl_804D537C + dt;
    if (lbl_804D5378 == 0 && lbl_803BA090[1].enter() != 0) {
        lbl_804D5378 = 1;
    }
    if (lbl_804D5378 != 1 && closing != 0) {
        if (lbl_803BA090[lbl_804D5378].exit != 0) {
            lbl_803BA090[lbl_804D5378].exit();
        }
        if (lbl_803BA090[1].enter != 0) {
            lbl_803BA090[1].enter();
        }
        lbl_804D5378 = 1;
    }
    if (lbl_804D5378 == 1 && closing == 0) {
        if (lbl_803BA090[lbl_804D5378].exit != 0) {
            lbl_803BA090[lbl_804D5378].exit();
        }
        if (lbl_803BA090[2].enter != 0) {
            lbl_803BA090[2].enter();
        }
        lbl_804D5378 = 2;
    }
    if (lbl_803BA090[lbl_804D5378].update != 0) {
        next = lbl_803BA090[lbl_804D5378].update(dt, arg);
        if (next != lbl_804D5378) {
            if (lbl_803BA090[lbl_804D5378].exit != 0) {
                lbl_803BA090[lbl_804D5378].exit();
            }
            lbl_804D5378 = next;
            if (lbl_803BA090[next].enter != 0) {
                lbl_803BA090[next].enter();
            }
        }
    }
    fn_80200670(dt, arg);
}

// 0x80201430 pad callback: sets the up/down button flags from the scroll position.
void fn_80201430(int pos, int cursor, int count) {
    lbl_804D5388 = pos > 0;
    lbl_804D538C = cursor < count - 1;
}

// The entry with the given id.  Repeated block: fn_80202194 (three times).
static inline ObjEntry* ObjFind(int id) {
    int i;
    for (i = 0; i < lbl_804D5374; i++) {
        if (id == lbl_8049D6C0[i].id) {
            return &lbl_8049D6C0[i];
        }
    }
    return 0;
}

// Its index, or -1.  Repeated block: fn_80202194 and twice in fn_802016DC.
static inline int ObjFindIndex(int id) {
    int i;
    for (i = 0; i < lbl_804D5374; i++) {
        if (id == lbl_8049D6C0[i].id) {
            return i;
        }
    }
    return -1;
}

// Queues a "new objective" message for the sound `key`; 0 when it is already there.  Repeated block: twice in
// fn_802016DC.
static inline int ObjAddMessage(unsigned long key) {
    if (lbl_804D5348 == 0) {
        return 0;
    }
    if (lbl_804D5344 < 0x40) {
        int handle = AssetFind(0xBAA22E62, key);
        int i;
        for (i = 0; i < lbl_804D5344; i++) {
            if (handle == lbl_8049D2C0[i].handle) {
                return 0;
            }
        }
        lbl_8049D2C0[lbl_804D5344].b = 1;
        lbl_8049D2C0[lbl_804D5344].a = 1.0f;
        lbl_8049D2C0[lbl_804D5344].c = 0.0f;
        lbl_8049D2C0[lbl_804D5344].handle = handle;
        lbl_804D5344++;
    }
    return 1;
}

// 0x80201460 marks an objective (and the rest of its group) done or not done, starting the "new objective" effect.
void ObjSetState(int id, int on) {
    ObjEntry* e;
    ObjEntry* p;
    int n;
    e = ObjFind(id);
    if (e != 0 && (e->state != on || e->done == on)) {
        if (e->group == 0x44FA364) {
            n = ObjFindIndex(id);
            e->state = on;
            if (on != 0) {
                fn_80201DC0(n);
            }
            n = n + 1;
            for (p = &lbl_8049D6C0[n]; n < lbl_804D5374; p++, n++) {
                if (e->group == p->group) {
                    break;
                }
                if (on != 0) {
                    fn_80201DC0(n);
                }
                p->state = on;
            }
        } else {
            fn_80201DC0(ObjFindIndex(id));
            e->done = (on == 0);
            e->state = on;
        }
        if (on != 0 && lbl_804D3390 != 0) {
            if (ObjAddMessage(0x2317C5B2)) {
                FxStart(FxFind("obj_new"), 0, 0);
            }
        }
    }
}
// 0x802016DC sets the type of objective `id` (and of the entries of its group).
void fn_802016DC(int id, int type) {
    int i;
    int index = ObjFindIndex(id);
    ObjEntry* e = &lbl_8049D6C0[index];

    if (id == 0x7B1007B1) {
        if (type == 0x9DF) {
            lbl_804D3390 = 1;
        } else if (type == 0x1314F) {
            lbl_804D3390 = 0;
        }
        return;
    }

    if (e->group == 0 && type == 0x0AEB2139) {
        for (i = index + 1; i < lbl_804D5374; i++) {
            ObjEntry next = lbl_8049D6C0[i];
            if (next.group == 0 || next.type == 0x0AEB2139 || next.group == 0x44FA364) {
                break;
            }
            fn_802016DC(next.id, 0x0AEB2139);
        }
    }
    if (e->group == 0x44FA364 && type == 0x0AEB2139) {
        for (i = index + 1; i < lbl_804D5374; i++) {
            ObjEntry next = lbl_8049D6C0[i];
            if (next.group == 0 && next.type != 0x0AEB2139) {
                fn_802016DC(next.id, 0x0AEB2139);
            } else if (next.group == 0x44FA364) {
                break;
            }
        }
    }

    if (e != 0 && type == 0x762F1B12) {
        for (i = 0; i < lbl_804D5374; i++) {
            if (lbl_8049D6C0[i].current != 0) {
                lbl_8049D6C0[i].current = 0;
            }
        }
        e->current = 1;
        return;
    }
    if (e != 0 && e->type != type) {
        e->type = type;
        switch (e->type) {
            case 0xE0B6355E:
                e->color.r = lbl_804D5338.r;
                e->color.g = lbl_804D5338.g;
                e->color.b = lbl_804D5338.b;
                e->color.a = lbl_804D5338.a;
                break;
            case 0xF77109E9:
                e->color.r = lbl_804D5340.r;
                e->color.g = lbl_804D5340.g;
                e->color.b = lbl_804D5340.b;
                e->color.a = lbl_804D5340.a;
                break;
            case 0x6AD79C84:
                e->color.r = lbl_804D533C.r;
                e->color.g = lbl_804D533C.g;
                e->color.b = lbl_804D533C.b;
                e->color.a = lbl_804D533C.a;
                break;
            case 0x0AEB2139:
                e->color.r = lbl_804D5334.r;
                e->color.g = lbl_804D5334.g;
                e->color.b = lbl_804D5334.b;
                e->color.a = lbl_804D5334.a;
                break;
            case 0x7B29883D:
                e->color.r = 100;
                e->color.g = 100;
                e->color.b = 100;
                e->color.a = 0xFF;
                break;
        }
        if (type != 0) {
            e->current = 0;
        }
        if (lbl_804D3390 != 0) {
            switch (type) {
                case 0x0AEB2139:
                    if (ObjAddMessage(0xA35CB68D)) {
                        FxStart(FxFind("obj_complete"), 0, 0);
                    }
                    fn_80201DC0(ObjFindIndex(id));
                    break;
                case 0x7B29883D:
                    if (ObjAddMessage(0xCDBA2E72)) {
                        FxStart(FxFind("obj_complete"), 0, 0);
                    }
                    break;
            }
        }
    }

    // when the last open entry of a set is completed, complete the set's header
    if (e->group != 0x44FA364 && index > 0 && e->type == 0x0AEB2139) {
        int header;
        int mask;
        int j;

        if (e->group == 0) {
            mask = 0;
            header = 0x44FA364;
        } else {
            header = 0;
            mask = -1;
        }
        for (j = index - 1; j >= 0 && lbl_8049D6C0[j].group != header; j--) {
        }
        if (j >= 0) {
            int done = 1;
            for (i = j + 1; i < lbl_804D5374; i++) {
                int group = lbl_8049D6C0[i].group;
                if (group == header || group == 0x44FA364) {
                    break;
                }
                if (lbl_8049D6C0[i].type != 0x0AEB2139 && (group == mask || (group & mask) != 0)) {
                    done = 0;
                    break;
                }
            }
            if (done) {
                fn_802016DC(lbl_8049D6C0[j].id, 0x0AEB2139);
            }
        }
    }
}
// 0x80201DC0 gives entry `index` its "new" colour and queues it; when another entry was waiting, the first one
// gets its "done" colour at once.
void fn_80201DC0(int index) {
    switch (lbl_8049D6C0[index].type) {
        case 0xE0B6355E:
            lbl_8049D6C0[index].color.r = lbl_804D5340.r;
            lbl_8049D6C0[index].color.g = lbl_804D5340.g;
            lbl_8049D6C0[index].color.b = lbl_804D5340.b;
            lbl_8049D6C0[index].color.a = lbl_804D5340.a;
            break;
        case 0x0AEB2139:
            lbl_8049D6C0[index].color.r = lbl_804D533C.r;
            lbl_8049D6C0[index].color.g = lbl_804D533C.g;
            lbl_8049D6C0[index].color.b = lbl_804D533C.b;
            lbl_8049D6C0[index].color.a = lbl_804D533C.a;
            break;
    }
    *(int*)lbl_804D5380->Insert(lbl_804D5380->mUnk0C + lbl_804D5380->mLength, sizeof(void*)) = index;
    if (lbl_804D5380->Count() > 1) {
        int head = *(int*)lbl_804D5380->mUnk0C;
        switch (lbl_8049D6C0[head].type) {
            case 0xE0B6355E:
                lbl_8049D6C0[head].color.r = lbl_804D5338.r;
                lbl_8049D6C0[head].color.g = lbl_804D5338.g;
                lbl_8049D6C0[head].color.b = lbl_804D5338.b;
                lbl_8049D6C0[head].color.a = lbl_804D5338.a;
                break;
            case 0x0AEB2139:
                lbl_8049D6C0[head].color.r = lbl_804D5334.r;
                lbl_8049D6C0[head].color.g = lbl_804D5334.g;
                lbl_8049D6C0[head].color.b = lbl_804D5334.b;
                lbl_8049D6C0[head].color.a = lbl_804D5334.a;
                break;
        }
        lbl_804D5380->Erase(lbl_804D5380->mUnk0C, sizeof(void*));
    }
}

// 0x80201F5C empties and deletes the objectives pointer list (called from AppMain).
void fn_80201F5C(void) {
    while ((unsigned long)lbl_804D5380->mLength / sizeof(void*) != 0) {
        lbl_804D5380->Erase(lbl_804D5380->mUnk0C, sizeof(void*));
    }
    if (lbl_804D5380 != 0) {
        delete lbl_804D5380;
        lbl_804D5380 = 0;
    }
}

// 0x80201FC0: the list's destructor (the base's Free and ~Buffer inline; `delete` frees with VFree).
ObjList::~ObjList() {
}

// 0x80202038 loads the objectives texture set and remembers its asset id.
void ObjLoadTextures(void) {
    short id[4];
    id[0] = AssetFind(0xF2E2BEB8, 0x3CC09F9A);
    TextureLoad(id, 1);
    lbl_804D5330 = AssetFind(0xF2E2BEB8, 0x3CC09F9A);
}
struct ObjCommand;
int fn_80202194(int handle, int msg, struct ObjCommand* data);

// 0x80202090 objectives system init: creates the pointer list, sets the text colours, registers the message
// handler and clears the effect records.
void fn_80202090(void) {
    lbl_804D5374 = 0;
    lbl_804D5380 = new ObjList;
    lbl_804D5334.r = 0x52;
    lbl_804D5334.g = 0x52;
    lbl_804D5334.b = 0x52;
    lbl_804D5334.a = 0xFF;
    lbl_804D5338.r = 0xFF;
    lbl_804D5338.g = 0x5D;
    lbl_804D5338.b = 0x5D;
    lbl_804D5338.a = 0xFF;
    lbl_804D533C.r = 0xFB;
    lbl_804D533C.g = 0xEA;
    lbl_804D533C.b = 0x22;
    lbl_804D533C.a = 0xFF;
    lbl_804D5340.r = 0x68;
    lbl_804D5340.g = 0xA9;
    lbl_804D5340.b = 0xF7;
    lbl_804D5340.a = 0xFF;
    fn_80026660(0x5C, (void*)fn_80202194, 0);
    memset(lbl_8049D2C0, 0, 0x400);
    lbl_804D5344 = 0;
    lbl_804D5348 = 0;
}
// The data of the objective messages (0x6900-0x6905).
typedef struct ObjCommand {
    int unk0;
    int id;             // 0x04
    int value;          // 0x08: group, type or state
    int key;            // 0x0C: asset key of a new entry
} ObjCommand;

// 0x80202194 the objectives' message handler: add, remove, set type, get type, set state, get state.
int fn_80202194(int handle, int msg, ObjCommand* data) {
    int i;

    switch (msg) {
        case 0x6900: {
            int key = data->key;
            int group = data->value;
            int id = data->id;
            if (lbl_804D5374 < 0x40 || ObjFind(id) != 0) {
                int index = ObjFindIndex(id);
                int n = lbl_804D5374;
                if (index == -1) {
                    lbl_804D5374++;
                } else {
                    n = index;
                }
                ObjEntry* e = &lbl_8049D6C0[n];
                e->id = id;
                e->group = group;
                e->asset = AssetFind(0xBAA22E62, key);
                e->state = 0;
                if (group == 0x44FA364) {
                    e->done = 0;
                } else {
                    e->done = 1;
                }
                e->current = 0;
                fn_802016DC(id, 0xE0B6355E);
            }
            return 1;
        }
        case 0x6901: {
            ObjEntry* e = ObjFind(data->id);
            if (e != 0) {
                i = e - lbl_8049D6C0 + 1;
                // retail bug: i is never advanced
                while (i < lbl_804D5374) {
                    lbl_8049D6C0[i - 1] = lbl_8049D6C0[i];
                }
                lbl_804D5374--;
            }
            return 1;
        }
        case 0x6902:
            fn_802016DC(data->id, data->value);
            return 1;
        case 0x6903: {
            ObjEntry* e = ObjFind(data->id);
            data->value = e != 0 ? e->type : 0;
            return 1;
        }
        case 0x6904:
            ObjSetState(data->id, data->value);
            return 1;
        case 0x6905: {
            ObjEntry* e = ObjFind(data->id);
            data->value = e != 0 ? e->state : 0;
            return 1;
        }
    }
    return 0;
}
// 0x80202534 draws the "new objective" messages, typing each one out.
void fn_80202534(void) {
    // the float initializers make these guarded (run-time) statics
    static int sX = (int)110.0f;
    static int sY = (int)530.0f;
    static int sWidth = (int)0.0f;
    static int sHeight = (int)150.0f;
    static int sSize = (int)16.0f;
    int i;

    if (lbl_804D5348 != 0) {
        switch (LevelFlagCurrent()) {
        case 1:
            for (i = 0; i < lbl_804D5344; i++) {
                ObjFxRecord* r = &lbl_8049D2C0[i];
                switch (r->b) {
                    case 1:
                        break;
                    case 2: {
                        TextBegin();
                        TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                        TextSetBox(sX, sY, sWidth, sHeight + sSize * i * 3 / 2);
                        TextSetSize(sSize);
                        TextSetMode(2);
                        TextSetAlign(8);
                        const char* text = StrGetIndexSkip(r->handle);
                        int length = strlen(text);
                        if (length < 0x80) {
                            char buf[0x80];
                            strncpy(buf, text, 0x80);
                            int shown = (int)r->c / 50;
                            if (shown < length) {
                                buf[shown] = 0;
                            }
                            DebugText(buf);
                        }
                        break;
                    }
                    case 3:
                        break;
                }
            }
            break;
        }
    }
}

// 0x80202728 ages the "new objective" messages: wait, show, fade, then remove.
void fn_80202728(float dt) {
    int i;
    int j;

    lbl_804D5348 = Fn80080FA8() ? 0 : 1;
    if (lbl_804D5348 != 0) {
        for (i = 0; i < lbl_804D5344; i++) {
            ObjFxRecord* r = &lbl_8049D2C0[i];
            float time = r->a - dt;
            int state = r->b;
            float elapsed = r->c + dt;
            if (state == 1 && time <= 0.0f) {
                state = 2;
                time += 4000.0f;
            }
            if (state == 2 && time <= 0.0f) {
                state = 3;
                time += 1.0f;
            }
            if (state == 3 && time <= 0.0f) {
                state = 0;
                time = 0.0f;
            }
            r->a = time;
            r->b = state;
            r->c = elapsed;
            if (state == 0) {
                lbl_804D5344--;
                for (j = i; j < lbl_804D5344; j++) {
                    lbl_8049D2C0[j].a = lbl_8049D2C0[j + 1].a;
                    lbl_8049D2C0[j].b = lbl_8049D2C0[j + 1].b;
                    lbl_8049D2C0[j].c = lbl_8049D2C0[j + 1].c;
                    lbl_8049D2C0[j].handle = lbl_8049D2C0[j + 1].handle;
                }
                i--;
            }
        }
    }
}

// 0x80202910 objective actor messages: some are swallowed while the referenced object is in a given state.
int ObjActorMsg(struct Actor* actor, int msg, ObjMsgData* d, int arg) {
    MsgFlags s3;
    MsgFlags s2;
    MsgFlags s1;
    switch (msg) {
        case 3:
            if (d->ref10 != 0 && SendMsg(d->ref10->id, 0x400, &s3) != 0 && (s3.flags & 1) != 0
                && (s3.flags & 2) == 0) {
                return 0;
            }
            return 1;
        case 4:
            if (d->ref1C != 0 && SendMsg(d->ref1C->id, 0x400, &s2) != 0 && (s2.flags & 1) != 0
                && (s2.flags & 2) == 0) {
                return 0;
            }
            break;
        case 1:
            if (d->ref20 != 0 && SendMsg(d->ref20->id, 0x400, &s1) != 0 && (s1.flags & 1) != 0
                && (s1.flags & 2) == 0 && (d->flags8 & 0x4000000) != 0) {
                return 0;
            }
            break;
    }
    return ActorDefaultMsg(actor, msg, d, arg);
}

// 0x80202A68 returns bit 4 of the objective's data flags.
u32 ObjActorFlag10(ObjActor* a) {
    return a->data->flags & 0x10;
}

// 0x80202A78 frees an objective actor's data block.
void ObjActorFreeData(ObjActor* a) {
    if (a->data != 0) {
        VFree(a->data);
        a->data = 0;
    }
}

#ifdef __cplusplus
}
#endif
