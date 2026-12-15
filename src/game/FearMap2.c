// FearMap2.c: the in-game "Objectives" screen and its state machine (0x801FD994-0x80202AB8).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include <dolphin/types.h>

struct Actor;

// Functions with C++ linkage elsewhere in the game (declared outside the C block below).
#ifdef __cplusplus
#include "game/string.h"
#include "game/bufarray.h"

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
extern "C" {
#endif

typedef struct ObjEntry {
    int id;             // 0x00
    int group;          // 0x04
    u8 unk8[0x10 - 8];
    float timer;        // 0x10
    u8 unk14[0x18 - 0x14];
    int state;          // 0x18
    int done;           // 0x1C
    int flag;           // 0x20
    u8 unk24[4];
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
void fn_80202728(void);
int fn_80200670(int arg);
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
static void MapSetRoomColor(u32 room, u8 r, u8 g, u8 b) {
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

// TODO (not drafted yet, 0x2F0 bytes at 0x801FD994): first function of the unit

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
extern int lbl_804D52F8;        // camera slot used by the map
void fn_800C6760(int slot, int view);
void fn_800C5E9C(int arg);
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
extern int lbl_804D52EC;        // blink clock
void fn_801FEACC(int arg);
float fn_800A1394(float deg);   // sine of an angle in degrees

// 0x801FDF38 map screen update: advances the blink clock, draws, closes the map on the pad button and
// pulses the highlighted room's alpha.
void fn_801FDF38(int pad, float dt) {
    lbl_804D52EC += (int)dt;
    fn_801FEACC(0);
    if (PadPressed(pad, 0, 4) == 1) {
        GhostActionSetActive(0);
    } else if (lbl_804D336C != -1) {
        lbl_804D5304[lbl_804D336C].a = 16.0f * fn_800A1394(0.5f * lbl_804D52EC) + 32.0f;
    }
}
// 0x801FE008: empty hook (called from u_80157730).
void fn_801FE008(void) {
}

extern void* lbl_804D530C;      // objective records (VAlloc'd)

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
// TODO (not drafted yet, 0x268 bytes at 0x801FE068)
// TODO (not drafted yet, 0x7FC bytes at 0x801FE2D0)
// TODO (not drafted yet, 0x7E4 bytes at 0x801FEACC)
// TODO (not drafted yet, 0x6F4 bytes at 0x801FF2B0)
// TODO (not drafted yet, 0x3D4 bytes at 0x801FF9A4)
// TODO (not drafted yet, 0x8B8 bytes at 0x801FFD78)

// 0x80200630
void fn_80200630(void) {
    fn_80202534();
}

// 0x80200650
void fn_80200650(void) {
    fn_80202728();
}

// TODO (not drafted yet, 0x6B8 bytes at 0x80200670): draws the Objectives list
// TODO (not drafted yet, 0x2EC bytes at 0x80200D28)

// 0x80201014 advances the per-entry timers; returns 3 when every entry is ready, else the current state.
int ObjMenuAdvance(float dt) {
    float t = lbl_804D537C;
    int n = lbl_804D5374;
    ObjEntry* e = lbl_8049D6C0;
    int ok = 1;
    int i;
    float limit;
    for (i = 0; i < n; i++) {
        if (i != 0) {
            limit = (float)i * ((lbl_804D3384 - lbl_804D3380) / (float)n - 1.0f);
        } else {
            limit = 0.0f;
        }
        if (t <= limit) {
            ok = 0;
        } else if (e->timer > 0.0f) {
            ok = 0;
            e->timer = e->timer - dt;
            if (e->timer < 0.0f) {
                e->timer = 0.0f;
            }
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
        if (lbl_803BA090[1].exit != 0) {
            lbl_803BA090[1].exit();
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
    fn_80200670(arg);
}

// 0x80201430 pad callback: sets the up/down button flags from the scroll position.
void fn_80201430(int pos, int cursor, int count) {
    lbl_804D5388 = pos > 0;
    lbl_804D538C = cursor < count - 1;
}

// 0x80201460 marks an objective (and the rest of its group) done or not done, starting the "new objective" effect.
void ObjSetState(int id, int on) {
    ObjEntry* e;
    ObjEntry* p;
    int i;
    int n;
    int found;
    int fx;
    ObjFxRecord* r;
    e = 0;
    for (i = 0; i < lbl_804D5374; i++) {
        if (id == lbl_8049D6C0[i].id) {
            e = &lbl_8049D6C0[i];
            break;
        }
    }
    if (e != 0 && (e->state != on || e->done == on)) {
        if (e->group == 0x44FA364) {
            n = -1;
            for (i = 0; i < lbl_804D5374; i++) {
                if (id == lbl_8049D6C0[i].id) {
                    n = i;
                    break;
                }
            }
            e->state = on;
            if (on != 0) {
                fn_80201DC0(n);
            }
            n = n + 1;
            for (p = &lbl_8049D6C0[n]; n < lbl_804D5374 && e->group != p->group; p++) {
                if (on != 0) {
                    fn_80201DC0(n);
                }
                p->state = on;
                n++;
            }
        } else {
            n = -1;
            for (i = 0; i < lbl_804D5374; i++) {
                if (id == lbl_8049D6C0[i].id) {
                    n = i;
                    break;
                }
            }
            fn_80201DC0(n);
            e->done = (on == 0);
            e->state = on;
        }
        if (on != 0 && lbl_804D3390 != 0) {
            if (lbl_804D5348 == 0) {
                found = 0;
            } else {
                found = 1;
                if (lbl_804D5344 < 0x40) {
                    fx = AssetFind(0xBAA22E62, 0x2317C5B2);
                    for (i = 0; i < lbl_804D5344; i++) {
                        if (fx == lbl_8049D2C0[i].handle) {
                            found = 0;
                            break;
                        }
                    }
                    if (found) {
                        r = &lbl_8049D2C0[lbl_804D5344];
                        r->b = 1;
                        r->a = 1.0f;
                        r->c = 0.0f;
                        r->handle = fx;
                        lbl_804D5344++;
                    }
                }
            }
            if (found) {
                FxStart(FxFind("obj_new"), 0, 0);
            }
        }
    }
}
// TODO (not drafted yet, 0x6E4 bytes at 0x802016DC)
// TODO (not drafted yet, 0x19C bytes at 0x80201DC0)
extern ObjList* lbl_804D5380;   // objectives pointer list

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
extern MapColor lbl_804D5334;   // objective text colours
extern MapColor lbl_804D5338;
extern MapColor lbl_804D533C;
extern MapColor lbl_804D5340;
int fn_80202194(int handle, int msg, void* data);
void fn_80026660(int msg, void* fn, int arg);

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
// TODO (not drafted yet, 0x3A0 bytes at 0x80202194)
// TODO (not drafted yet, 0x1F4 bytes at 0x80202534)
// TODO (not drafted yet, 0x1E8 bytes at 0x80202728)

// 0x80202910 objective actor messages: some are swallowed while the referenced object is in a given state.
int ObjActorMsg(struct Actor* actor, int msg, ObjMsgData* d, int arg) {
    MsgFlags s1;
    MsgFlags s2;
    MsgFlags s3;
    if (msg == 3) {
        if (d->ref10 == 0 || SendMsg(d->ref10->id, 0x400, &s3) == 0 || (s3.flags & 1) == 0 || (s3.flags & 2) != 0) {
            return 1;
        }
        return 0;
    }
    if (msg < 3) {
        if (msg == 1 && d->ref20 != 0 && SendMsg(d->ref20->id, 0x400, &s1) != 0 && (s1.flags & 1) != 0
            && (s1.flags & 2) == 0 && (d->flags8 & 0x4000000) != 0) {
            return 0;
        }
    } else if (msg < 5 && d->ref1C != 0 && SendMsg(d->ref1C->id, 0x400, &s2) != 0 && (s2.flags & 1) != 0
               && (s2.flags & 2) == 0) {
        return 0;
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
