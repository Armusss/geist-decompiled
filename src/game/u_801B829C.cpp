// u_801B829C.cpp (0x801B829C-0x801B8FC0): a screen overlay actor ("Overlay" type, descriptor .data 0x803AB5A0).
// Split from the old u_801AE50C (0x801AE50C-0x801BEC4C). Names are descriptive guesses; matched against retail
// unless noted.
// Boundary evidence (split 2026-11-22): own .sdata2 0x804D8958-0x804D8988 (0.0f at 0x804D8958, 0x4330 double at
// 0x804D8980), .sdata 0x804D31C8-0x804D31F8, .sbss 0x804D5178-0x804D5188, .rodata 0x803485E8-0x80348640 (string pool:
// ghost-action names, "Overlay", "QUERY") and .data 0x803AB5A0-0x803AB5D0.

#include "game/string.h"
#include "game/actor.h"
#include "game/msg.h"

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s, u32 h) {
    int i;
    if (s == 0) {
        return 0;
    }
    for (i = 0; s[i] != 0; i++) {
        h = h * 31 + (u8)toupper(s[i]);
    }
    return h % 0xFFFFFFFF;
}

// Overlay state (descriptive guesses).
struct OverlayInfo {
    u8 pad00[0x18];
    int kind;           // 0x18
    u8 pad1C[0xDC - 0x1C];  // 0x30: float rate[20], 0x80: int texture[]
    int unkDC;          // 0xDC
};

struct OverlayData {
    int index;          // 0x00
    int texture;        // 0x04
    float rate;         // 0x08
    int unkC;           // 0x0C
    int unk10;          // 0x10
};

struct AnimMsg {
    int unk0;
    int sound;
    u32 anim;
    int asset;
    int unk10;
};

struct OverlayAnimMsg {
    int unk0;
    int unk4;
    int unk8;
    int unkC;
};

extern "C" int SendMsg(int target, int msg, void* data);
extern "C" void fn_80088700(void* fn, void* arg);
extern "C" void fn_8000F874(int tex);
extern "C" void fn_801E4850(void);
extern "C" int fn_80005A64(float dt);
extern "C" void fn_8000AE6C(int a, float dt);
extern "C" void fn_80007158(void);
extern "C" int fn_80007138(void);
extern "C" void fn_8000F60C(int tex);
extern "C" void fn_801E47F0(int a);
extern "C" void fn_801E47D0(int a);
extern "C" void fn_801E4A14(float dt);
extern "C" void fn_800886F0(void);
void PadUpdateAll(float dt);
void TimerUpdate(float dt);
int PadPressed(int pad, int a, int button);
void* VAlloc(int size);
void VFree(void* p);
int ActorDefaultMsg(Actor* actor, int msg, void* data, int arg);
void ActorUpdate(Actor* a, float dt);
int ActorInitBase(Actor* a);
int ActorPlayAnim(int handle, u32 anim, int arg);
int ActorIsActive(Actor* a);
int ActorTypeRegister(ActorType* type);
int AssetFind(u32 bank, u32 name);
void Draw2DBegin(void);
void Draw2DEnd(void);
void DrawTexQuad(int tex, float x, float y, float w, float h, u8 r, u8 g, u8 b, u8 a);
void DrawWhiteTexQuad(int tex, float x0, float y0, float x1, float y1);
void TextBegin(void);
void TextSetBox(int x0, int x1, int y0, int y1);
void TextSetMode(int mode);
void TextSetSize(int size);
void TextSetFlags(int a, int b);
const char* StrFindKey(u32 key, u32* len);
void TextDraw(const char* text, u32 len);
extern float gAspectScale;                  // 0x804D2520

int lbl_804D31C8 = 250;         // fade time of the first axis (ms)
int lbl_804D31CC = 500;         // fade time of the second axis (ms)
int lbl_804D31D0 = -1;          // texture shown
int lbl_804D31D4 = -1;          // texture to release
float lbl_804D31D8 = 1.0f;
int lbl_804D31DC = -1;          // second texture
int lbl_804D31E0 = 1;
int lbl_804D31E4 = 1;
float lbl_804D31E8 = 1.0f;      // x scale
float lbl_804D31EC = 1.0f;      // y scale
int lbl_804D31F0 = 1;

int lbl_804D5178;               // overlay state (0 = off)
int lbl_804D517C;
int lbl_804D5180;


int OverlayTick(Actor* a, float dt);

int OverlayMsg(Actor* a, int msg, void* data, int arg);
void OverlayUpdate(Actor* a, float dt);
int OverlayInit(Actor* a);
void OverlayDestroy(Actor* a);

ActorType gOverlayType = { 0, "Overlay", OverlayMsg, OverlayUpdate, OverlayInit, 0, OverlayDestroy };

extern "C" int fn_801B829C(int pass) {
    if (lbl_804D5178 != 0) {
        if (pass == -1) {
            u32 len = 0;
            float x;
            float y;

            Draw2DBegin();
            DrawTexQuad(-3, 0.0f, 0.0f, 640.0f, 480.0f, 0, 0, 0, 255);
            x = lbl_804D31E8 * (1.33f * (320.0f * (0.08f * lbl_804D31D8)) / gAspectScale);
            y = 1.3333334f * (lbl_804D31EC * (240.0f * (0.08f * lbl_804D31D8))) + 1.0f;
            if (lbl_804D31D0 != -1) {
                DrawWhiteTexQuad(lbl_804D31D0, 320.0f - x, 240.0f - y, 320.0f + x, 240.0f + y);
            }
            if (lbl_804D31DC != -1) {
                DrawWhiteTexQuad(lbl_804D31DC, 320.0f - x, 240.0f - y, 320.0f + x, 240.0f + y);
            }
            Draw2DEnd();
            TextBegin();
            if (lbl_804D5178 == 3) {
                switch (lbl_804D31E0) {
                case 1:
                    TextSetBox(0, 640, 0, 60);
                    TextSetMode(2);
                    TextSetSize(14);
                    TextSetFlags(2, 0);
                    TextDraw(StrFindKey(0x6349E9EB, &len), len);
                    break;
                case 2:
                    TextSetBox(0, 640, 0, 60);
                    TextSetMode(2);
                    TextSetSize(14);
                    TextSetFlags(2, 0);
                    TextDraw(StrFindKey(0x61622C75, &len), len);
                    break;
                case 0:
                    break;
                }
            }
            fn_801E4850();
        }
        return 1;
    }
    return 0;
}

extern "C" void fn_801B8488(void) {
    lbl_804D31D0 = -1;
    ActorTypeRegister(&gOverlayType);
}

void OverlayUpdate(Actor* a, float dt) {
    ActorUpdate(a, dt);
}

static inline int OverlayOnQuery(void* data) {
    Actor* actor = ((Actor**)data)[0];

    if (ActorPlayAnim(actor->handle, StrHash("QUERY", ((u32*)data)[2]), ((int*)data)[1])) {
        return 1;
    }
    if (((u32*)data)[2] == 0x7C44EC3D) {
        AnimMsg am;

        am.sound = 0;
        am.asset = -1;
        ((u32*)data)[3] = 0xF21581DE;
        am.anim = ((u32*)data)[3];
        am.asset = AssetFind(0xC0A77187, 0x0023BE9F);
        SendMsg(((int*)data)[1], 0x40B, &am);
    } else if (((u32*)data)[2] == 0x3CA34BD6) {
        if (((OverlayInfo*)actor->info)->kind == 0x3CA34BD6) {
            AnimMsg am;

            am.sound = 0;
            am.asset = -1;
            ((u32*)data)[3] = 0x3D831565;
            am.anim = ((u32*)data)[3];
            am.asset = AssetFind(0xC0A77187, 0x0023BE9F);
            SendMsg(((int*)data)[1], 0x40B, &am);
            return 1;
        }
        return 0;
    }
    return 1;
}

static inline int OverlayOnAnim(void* data) {
    Actor* actor = ((Actor**)data)[0];
    OverlayData* d = (OverlayData*)actor->data;
    OverlayAnimMsg m;

    if (ActorPlayAnim(actor->handle, ((u32*)data)[3], ((int*)data)[2])) {
        return 1;
    }
    if (d != 0 && lbl_804D5178 == 0) {
        d->unkC = ((int*)data)[2];
        fn_80088700((void*)OverlayTick, actor);
    }
    m.unk4 = ((int*)data)[2];
    m.unk8 = actor->handle;
    SendMsg(((int*)data)[2], 0x40C, &m);
    return 1;
}

static inline int OverlayOnStatus(void* data) {
    Actor* actor = ((Actor**)data)[0];

    ((int*)data)[1] = actor->id;
    ((int*)data)[3] = 1;
    ((float*)data)[4] = ActorIsActive(actor) ? 1.0f : 0.0f;
    ((float*)data)[5] = 0.0f;
    ((Actor**)data)[7] = actor;
    ((int*)data)[2] = 0;
    ((int*)data)[6] = 3;
    return 1;
}

static inline int OverlayOnSet(void* data) {
    Actor* actor = ((Actor**)data)[0];
    OverlayData* d = (OverlayData*)actor->data;

    switch (((int*)data)[1]) {
    case 0xF24B1D22:
        lbl_804D31E0 = ((int*)data)[3];
        return 1;
    case 0x951B113A:
        lbl_804D31F0 = ((int*)data)[3] != 0;
        return 1;
    case 0xA6E4D60E:
        d->index = ((int*)data)[3];
        d->texture = ((int*)((char*)actor->info + 0x80))[((int*)data)[3]];
        if (((int*)data)[3] < 20) {
            d->rate = ((float*)((char*)actor->info + 0x30))[((int*)data)[3]];
        }
        if (lbl_804D5178 != 0) {
            lbl_804D31D4 = lbl_804D31D0;
            fn_8000F874(d->texture);
            lbl_804D5178 = 2;
        }
        return 1;
    }
    return 0;
}

static inline int OverlayOnGet(void* data) {
    Actor* actor = ((Actor**)data)[0];
    OverlayData* d = (OverlayData*)actor->data;

    switch (((int*)data)[1]) {
    case 0xA6E4D60E:
        ((int*)data)[3] = d->index;
        return 1;
    case 0xF24B1D22:
        ((int*)data)[3] = lbl_804D31E0;
        return 1;
    case 0x951B113A:
        ((int*)data)[3] = lbl_804D31F0;
        return 1;
    }
    return 0;
}

int OverlayMsg(Actor* a, int msg, void* data, int arg) {
    int ret = 0;

    switch (msg) {
    case 0x40A:
        ret = OverlayOnQuery(data);
        break;
    case 0x409:
        ret = OverlayOnAnim(data);
        break;
    case 0x400:
        ret = OverlayOnStatus(data);
        break;
    case 0x41D:
        ret = OverlayOnSet(data);
        break;
    case 0x41E:
        ret = OverlayOnGet(data);
        break;
    }

    if (ret == 0) {
        return ActorDefaultMsg(a, msg, data, arg);
    }
    return ret == -999999 ? 0 : ret;
}

void OverlayDestroy(Actor* a) {
    if (a != 0) {
        if (a->data != 0) {
            VFree(a->data);
            a->data = 0;
        }
    }
}

int OverlayInit(Actor* a) {
    OverlayData* d;

    if (ActorInitBase(a) == 0) {
        return 0;
    }
    if (a->data == 0) {
        d = (OverlayData*)VAlloc(0x14);
        a->data = d;
    } else {
        d = (OverlayData*)a->data;
    }
    if (a->data == 0 || a->info == 0) {
        return 0;
    }
    d->index = 0;
    d->texture = ((int*)((char*)a->info + 0x80))[d->index];
    d->rate = ((float*)((char*)a->info + 0x30))[d->index];
    d->unk10 = ((OverlayInfo*)a->info)->unkDC;
    lbl_804D31E0 = 1;
    return 1;
}

// Reads the value the object `target` stores under `hash`.
inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Stores `value` under `hash` in the object `target`.
inline void QuerySet(int target, u32 hash, int value) {
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(target, 0x41D, &q);
}

struct OverlayHost {
    u8 pad00[0x38];
    int handle;         // 0x38
    u8 pad3C[0x58C - 0x3C];
    int pad;            // 0x58C
};

// Per-frame callback of the overlay: fades the picture in, waits for the host's button and fades out.
int OverlayTick(Actor* a, float dt) {
    OverlayData* d = (OverlayData*)a->data;

    if (d != 0) {
        fn_80005A64(dt);
        PadUpdateAll(dt);
        TimerUpdate(dt);
        fn_8000AE6C(0, dt);
        fn_80007158();
        switch (lbl_804D5178) {
        case 0:
            fn_8000F874(d->texture);
            if (d->unk10 != -1) {
                fn_8000F874(d->unk10);
            }
            lbl_804D5178 = 2;
            if (lbl_804D31F0 != 0) {
                lbl_804D5180 = 0;
                lbl_804D517C = 0;
                lbl_804D31EC = 0.0f;
                lbl_804D31E8 = 0.0f;
            } else {
                lbl_804D517C = lbl_804D31C8;
                lbl_804D5180 = lbl_804D31CC;
                lbl_804D31EC = 1.0f;
                lbl_804D31E8 = 1.0f;
            }
            int seen;
            QueryGet(&seen, 0x4B000000, 0xC6D2473B);
            if (seen == 0) {
                lbl_804D31E4 = 0;
                QuerySet(0x4B000000, 0xC6D2473B, 1);
                fn_801E47F0(-1);
                fn_801E47D0(1);
            }
            break;
        case 2:
            if (fn_80007138() == 0) {
                lbl_804D31D0 = d->texture;
                lbl_804D31D8 = d->rate;
                lbl_804D31DC = d->unk10;
                if (lbl_804D31D4 != -1) {
                    fn_8000F60C(lbl_804D31D4);
                    lbl_804D31D4 = -1;
                }
                lbl_804D517C = (int)((float)lbl_804D517C + dt);
                if (lbl_804D517C >= lbl_804D31C8) {
                    lbl_804D5180 = (int)((float)lbl_804D5180 + dt);
                    if (lbl_804D5180 >= lbl_804D31CC) {
                        lbl_804D5178 = 3;
                        ActorPlayAnim(a->handle, 0xBC6D52A7, 0);
                    }
                }
                if (lbl_804D517C > lbl_804D31C8) {
                    lbl_804D517C = lbl_804D31C8;
                }
                if (lbl_804D5180 > lbl_804D31CC) {
                    lbl_804D5180 = lbl_804D31CC;
                }
            }
            lbl_804D31E8 = (float)lbl_804D517C / (float)lbl_804D31C8;
            lbl_804D31EC = (float)lbl_804D5180 / (float)lbl_804D31CC;
            break;
        case 3:
            if (((d->unkC >> 24) & 0xFF) == 2) {
                Msg400 m;
                OverlayHost* host;

                if (SendMsg(d->unkC, 0x400, &m) != 0 && m.actor != 0) {
                    host = (OverlayHost*)m.actor;
                } else {
                    lbl_804D5178 = 4;
                    break;
                }
                {
                    fn_801E4A14(dt);
                    switch (lbl_804D31E0) {
                    case 1:
                        if (PadPressed(host->pad, 0, 4) == 1) {
                            lbl_804D5178 = 4;
                            ActorPlayAnim(a->handle, 0x7AE5FF65, host->handle);
                        }
                        break;
                    case 2:
                        if (PadPressed(host->pad, 0, 3) == 1) {
                            ActorPlayAnim(a->handle, 0x779385F3, host->handle);
                        }
                        break;
                    }
                    if (PadPressed(host->pad, 0, 0) == 1) {
                        ActorPlayAnim(a->handle, 0x070A1506, host->handle);
                    }
                    if (PadPressed(host->pad, 0, 1) == 1) {
                        ActorPlayAnim(a->handle, 0x6CD1384D, host->handle);
                    }
                    if (PadPressed(host->pad, 0, 5) == 1) {
                        ActorPlayAnim(a->handle, 0x6CD4B3B2, host->handle);
                    }
                    if (PadPressed(host->pad, 0, 6) == 1) {
                        ActorPlayAnim(a->handle, 0x2E1823B1, host->handle);
                    }
                }
            }
            break;
        case 4:
        default:
            lbl_804D5178 = 0;
            lbl_804D31D0 = -1;
            lbl_804D31DC = -1;
            fn_8000F60C(d->texture);
            fn_8000F60C(d->unk10);
            QuerySet(0x4B000000, 0xC6D2473B, lbl_804D31E4);
            fn_801E47D0(0);
            fn_800886F0();
            break;
        }
    }
    return 1;
}
