// u_80140A30.cpp: the "Hunt Bot" (FearHuntEvent) HUD screen.
// Split out of the 0x8013xxxx game code; the screen descriptor sits in .data next to the
// fear-action table. Names are descriptive guesses; code is matched against the retail DOL.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" {
int SendMsg(int target, int msg, void* data);                 // 0x800265D4
void* memset(void* dst, int val, unsigned long n);
double sqrt(double x);
}

int PlayerTeam(int player);                                   // 0x800FD68C
int PlayerGetPossessor(int player);                           // 0x800FD6EC? (see uses)
int HandleToPlayer(int handle);                               // 0x800FD720
void* OwnerGetInfo(u32 owner);                                // 0x8002394C
void* ActorGet(int id);                                       // 0x802A2024
int GameEvent(int a, int b);                                  // 0x8007EA84
void GhostNotify(void* link, int a, int b);                   // 0x80154594
void StatAdd(int hash, int type, int who, float amount);      // 0x80120C80
float StatGet(int hash, int type, int who);                   // 0x80120C14
const char* StrFindKeySkip(u32 key);                          // 0x80086364
void DebugText(const char* format, ...);                      // 0x801EB188
void DebugTextPos(int x, int y, int flag);                    // 0x8007E570
int TextSizeScaled(int size);                                 // 0x8007E1E8
void TextBegin(void);                                         // 0x801ED0C8
void TextSetMode(int mode);                                   // 0x801ED1A0
void TextSetSize(int size);                                   // 0x801ED2A0
void TextSetColor(int r, int g, int b, int a);                // 0x801ED1E4
void TextSetBox(int x0, int x1, int y0, int y1);              // 0x801ED3FC
void Fn80140778(void);                                        // 0x80140778

extern "C" void fn_800872BC(int level, const char* format, ...); // 0x800872BC
extern "C" void* fn_800A3990(u32 handle);                                // 0x800A3990
extern "C" void fn_800A31A0(int a);                                      // 0x800A31A0
extern "C" int fn_800B949C(u32 hash, void* out, int count, int flag);    // 0x800B949C
extern "C" void fn_800B969C(void);                                       // 0x800B969C
extern "C" void fn_800F8ED0(void);                                       // 0x800F8ED0
extern "C" void fn_800FC764(int a, int b);                    // 0x800FC764
extern "C" int fn_800FD3EC(void);                             // 0x800FD3EC
extern "C" void* fn_800FD424(int team);                                  // 0x800FD424
extern "C" u32 fn_800FD6EC(int i);                                       // 0x800FD6EC
void fn_800FD424_alt(void);                                   // unused placeholder
void HudSlotFlagSet(int a);                                      // 0x800FF4E4
void fn_80101F00(int a);                                      // 0x80101F00
extern "C" void fn_8010FE38(void* actor, int a);              // 0x8010FE38
extern "C" void fn_8010FE64(void* actor, int hash);           // 0x8010FE64
extern "C" void fn_80116E30(void* actor);                     // 0x80116E30
float fn_80120C14(u32 hash, int a, int b);                    // 0x80120C14
int fn_80120C80(u32 hash, int a, int b);                      // 0x80120C80
void StatRegister(int hash, int type, int who, float value, void (*fn)(void*), void* arg); // 0x80120D28
void StatReset();                                             // 0x80120D60
extern "C" void fn_8013E998(u32 hash, void* out);                        // 0x8013E998
extern "C" void fn_8013EB40(u32 hash, void* out);                        // 0x8013EB40
extern "C" int fn_8013ECD0(int a, void* data);                           // 0x8013ECD0
extern "C" void fn_8013EFB8(void);                                       // 0x8013EFB8
extern "C" int fn_8013FCF0(void* screen, int a, int b);       // 0x8013FCF0
extern "C" void fn_801403D0(int a, int b, float c);                      // 0x801403D0
extern "C" void fn_801408C8(void);                                       // 0x801408C8
extern "C" void fn_80140918(void);                                       // 0x80140918
extern "C" void fn_8016D6A8(void* rot);                       // 0x8016D6A8

// Description of an actor to create, for fn_800A2DE8.
struct SpawnDesc {
    u32 type;               // 0x00
    int unk04;              // 0x04
    int unk08;              // 0x08
    char pad0C[0x0C];
    float x, y, z;          // 0x18
    char rot[0x0C];         // 0x24
    char pad30[8];          // 0x30: the size comes from the frame of HuntBotReset
};
extern "C" int fn_800A2DE8(SpawnDesc* desc, int a, int b, int c); // 0x800A2DE8: returns the new handle, -1 on failure

struct HudPos {
    float x, y, z;
    int size;
};

struct HudAnchor {
    float x, y, z;
    int size;
    u8 color[4];
};

// Payload for message 0xC14 (fear-hunt events).
struct C14Msg {
    int unk0;
    int index;
    u32 handle;
    u32 key;
};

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

struct HuntScreen {
    char pad0[8];
    int mode;           // 0x08
    u32 flags;          // 0x0C
    const char* title;  // 0x10
    int minutes;        // 0x14
    char pad18[4];
    int count;          // 0x1C
    char pad20[4];
    u32 handles[8];     // 0x24
    char pad44[0x80];
    int unkC4;          // 0xC4
    char padC8[0x20];
    int unkE8[8];       // 0xE8
    int ids[8];         // 0x108
    u32 teamMask;       // 0x128
};

extern HuntConf lbl_803A4028;      // 0x803A4028

// One entry of the fear-action table (0x803A41C0).
struct HuntEntry {
    const char* name;
    int unk4;
    int score;
    float unkC;
    float unk10;
    int flag;
};

static HuntEntry sEntries[9] = {
    { "POSSESS", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "GHOSTACTION", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "SLIP", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HIJACK", 0, 1000, 1600.0f, 3600.0f, 0 },
    { "HOSTACTION", 0, 1000, 1600.0f, 4033.0f, 1 },
    { "EXCHANGE", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "H_HIJACK", 0, 1000, 1600.0f, 3600.0f, 1 },
    { "TALK", 0, 1000, 1120.0f, 3600.0f, 1 },
    { "SCAN", 0, 1000, 1120.0f, 3600.0f, 1 },
};

struct HuntScreenType {
    const char* name;
    void (*init)(void);
    void (*enter)(HuntScreen*);
    void (*exit)(HuntScreen*);
    void (*update)(HuntScreen*, float);
    void (*draw)(HuntScreen*, int);
    int (*msg)(void*, int, int*);
    void (*reset)(HuntScreen*);
};

int HuntBotMsg(void* owner, int msg, int* data);
void HuntBotDraw(HuntScreen* screen, int pass);
void HuntBotUpdate(HuntScreen* screen, float dt);
void HuntBotExit(HuntScreen* screen);
void HuntBotEnter(HuntScreen* screen);
void HuntBotInit(void);
void HuntBotReset(HuntScreen* screen);
int HuntBotPick(void* obj, int* out, float radius);
void HuntBotSetFlag(int i);
int HuntBotPickable(u32 handle);
int HuntBotScore(void* screen, u32 handle, u32 index);
int HuntBotHit(void* obj, float* p);  // 0x80142E0C

static HuntScreenType sHuntBotScreen = {
    "Hunt Bot", HuntBotInit, HuntBotEnter, HuntBotExit, HuntBotUpdate, HuntBotDraw, HuntBotMsg, HuntBotReset,
};

// .data flags, in address order.
static int sFlagA[8] = {0};       // 0x803A42B8
static int sFlagB[8] = {0};       // 0x803A42D8
static int sFlagC[16] = {0};       // 0x803A42F8

// .bss
HuntState lbl_8046D5B8;      // 0x8046D5B8: HuntBotReset reaches the two arrays below from this one
static int sShownScore[8];   // 0x8046D608
static u32 sSlots[16];       // 0x8046D628

// .sbss, in address order.
int lbl_804D4D48;            // active
float lbl_804D4D4C;          // accumulated time
int lbl_804D4D50;            // mask
int lbl_804D4D54;            // mask 2
int lbl_804D4D58;            // mask 3
int lbl_804D4D5C;
int lbl_804D4D60;
int lbl_804D4D64;
int lbl_804D4D68;
int lbl_804D4D6C;
int lbl_804D4D70;
int lbl_804D4D74;

static inline void SendQuery(int target, u32 hash, int value) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(target, 0x41D, &q);
}

static inline void QueryValue(int target, u32 hash, int* out) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// The same as a function result: retail reads the answer before it destroys the message in HuntBotReset.
static inline int GetQuery(int target, u32 hash) {
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    return *(int*)&q.result;
}

int HuntBotMsg(void* owner, int msg, int* data) {
    switch (msg) {
    case 0xC14: {
        u32 handle;
        int index;
        index = data[1];
        handle = data[2];
        switch (data[3]) {
        case 0x7C3F4E3E:
            fn_800872BC(0x40000, "FearHuntEvent( SCOREPOINT, 0x%08X, 0x%08X )", handle, index);
            return HuntBotScore(owner, handle, index);
        case 0x6C345908: {
            int player = HandleToPlayer(handle);
            PlayerTeam(player);
            if (player < 0 || player > 7) {
                return 1;
            }
            if (lbl_804D4D50 & (1 << player)) {
                lbl_804D4D50 &= ~(1 << player);
            }
            return 1;
        }
        case 0x901EEFA2:
            fn_800872BC(0x40000, "FearHuntEvent( REGISTEROBJECT, 0x%08X, 0x%08X )", handle, index);
            return 0;
        case 0x0020A893:
            return lbl_8046D5B8.reg[index] = 1;
        }
        return 0;
    }
    case 0x41E:
        return fn_8013ECD0(1, data);
    case 0x41D:
        return fn_8013ECD0(0, data);
    }
    return 0;
}

void HuntBotDraw(HuntScreen* screen, int pass) {
    if (!lbl_804D4D48) {
        return;
    }

    if (pass == -1) {
        switch (lbl_8046D5B8.state) {
        case 0:
            if (!lbl_804D4D64) {
                int i;
                lbl_804D4D64 = 1;
                for (i = 0; i < screen->count; i++) {
                    SendQuery(fn_800FD6EC(i), 0xDE3EAAD7, 0);
                }
            }
            TextBegin();
            TextSetSize(0x14);
            TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
            TextSetMode(2);
            TextSetBox(0, 0x280, 0, 0x150);
            DebugText(StrFindKeySkip(0xCE12257A));
            break;
        case 1:
            if (!lbl_804D4D6C) {
                if (lbl_804D4D64 == 1) {
                    lbl_804D4D64 = 0;
                }
                lbl_804D4D6C = 1;
            }
            if (!lbl_804D4D68) {
                lbl_804D4D68 = 1;
            }
            TextBegin();
            TextSetSize(0x14);
            TextSetColor(0xFF, 0xFF, 0xFF, (u8)(255.0f * (lbl_8046D5B8.timer / 1200.0f)));
            TextSetMode(2);
            TextSetBox(0, 0x280, 0, 0x150);
            DebugText(StrFindKeySkip(0xCE12257A));
            break;
        case 2:
            if (!lbl_804D4D70) {
                if (lbl_804D4D68 == 1) {
                    int i;
                    lbl_804D4D68 = 0;
                    for (i = 0; i < screen->count; i++) {
                        SendQuery(fn_800FD6EC(i), 0xDE3EAAD7, 1);
                    }
                }
                lbl_804D4D70 = 1;
            }
            if (lbl_803A4028.enabled != 0) {
                fn_801403D0(0, 0, lbl_8046D5B8.unk4);
            }
            break;
        case 3:
            if (lbl_804D4D5C == 1) {
                lbl_804D4D5C = 0;
            }
            lbl_804D4D6C = 0;
            lbl_804D4D70 = 0;
            break;
        }
        {
            int i;
            for (i = 0; i < screen->count; i++) {
                u32 h = fn_800FD6EC(i);
                if ((int)(h >> 24) == 2) {
                    int team = PlayerTeam(i);
                    void* pos = fn_800FD424(team);
                    int score = (int)StatGet(0xE2D6A9C0, 1, team);
                    Vec3 color;
                    switch (i) {
                    case 0:
                        fn_8013E998(0x4DA3732E, &color);
                        break;
                    case 1:
                        fn_8013E998(0xB584A00D, &color);
                        break;
                    case 2:
                        fn_8013E998(0x1D65CCEC, &color);
                        break;
                    case 3:
                        fn_8013E998(0x8546F9CB, &color);
                        break;
                    }
                    if (sFlagC[i] == 0) {
                        sShownScore[i] = score;
                        sFlagC[i] = 1;
                    }
                    TextBegin();
                    TextSetColor((u8)(255.0f * ((float*)pos)[0]), (u8)(255.0f * ((float*)pos)[1]),
                                 (u8)(255.0f * ((float*)pos)[2]), 0xFF);
                    TextSizeScaled(((HudPos*)&color)->size);
                    DebugTextPos((int)((float*)pos)[0], (int)((float*)pos)[1], 2);
                    DebugText(" %02d", score);
                    if (sShownScore[i] != score) {
                        sShownScore[i] = score;
                    }
                    if (sFlagB[i] == 0) {
                        sFlagB[i] = 1;
                    }
                }
            }
        }
    } else {
        if (GetQuery(fn_800FD6EC(pass), 0x640D1F4D) != 0) {
            int team = PlayerTeam(pass);
            if (lbl_8046D5B8.scores[team] > 0.0f) {
                int limit = lbl_803A4028.limit;
                int total = (int)(1000.0f * (float)limit - lbl_8046D5B8.scores[team]);
                int minutes = total / 60000;
                int sec = total / 1000;
                int min = sec / 60;
                int cs = total / 10;
                int secRem = sec - min * 60;
                int frac = cs - (cs / 100) * 100;
                void* pos = fn_800FD424(team);
                HudAnchor anchor;
                if (!lbl_804D4D60) {
                    fn_8013EB40(0x1A93D158, &anchor);
                    lbl_804D4D60 = 1;
                }
                TextBegin();
                TextSetColor((u8)(255.0f * ((float*)pos)[0]), (u8)(255.0f * ((float*)pos)[1]),
                             (u8)(255.0f * ((float*)pos)[2]), anchor.color[3]);
                TextSizeScaled(anchor.size);
                DebugTextPos((int)((float*)pos)[0], (int)((float*)pos)[1], 0);
                if (minutes > 0) {
                    DebugText("%d:%02d", minutes, secRem);
                } else {
                    DebugText("%d.%02d", secRem, frac);
                }
            }
        }
    }
}

void HuntBotUpdate(HuntScreen* screen, float dt) {
    if (!lbl_804D4D48) {
        return;
    }

    lbl_804D4D4C += dt;
    switch (lbl_8046D5B8.state) {
    default:
        lbl_8046D5B8.state = 2;
        break;
    case 0: {
        float t = lbl_8046D5B8.timer - dt;
        lbl_8046D5B8.timer = t;
        if (t <= 0.0f) {
            lbl_8046D5B8.state = 1;
            lbl_8046D5B8.timer = 1200.0f;
        }
        break;
    }
    case 1: {
        float t = lbl_8046D5B8.timer - dt;
        lbl_8046D5B8.timer = t;
        if (t <= 0.0f) {
            int i;
            lbl_8046D5B8.timer = 0.0f;
            lbl_8046D5B8.state = 2;
            for (i = 0; i < screen->count; i++) {
                int type = (int)(screen->handles[i] >> 24);
                if (type == 2) {
                    struct {
                        int unk0;
                        int unk4;
                        int unk8;
                        int unkC;
                    } m;
                    m.unk4 = 0;
                    m.unk8 = 0x01000002;
                    SendMsg(screen->handles[i], 0x40D, &m);
                } else if (type == 0x13) {
                    struct {
                        int unk0;
                        int unk4;
                        int unk8;
                        int unkC;
                    } m;
                    fn_800A3990(screen->handles[i]);
                    m.unk4 = 1;
                    SendMsg(screen->handles[i], 0xC00, &m);
                }
            }
        }
        break;
    }
    case 2: {
        int i;
        int redraw = 0;
        int teams;
        u32 seen;
        int hosts;
        for (i = 0; i < screen->count; i++) {
            if ((int)(screen->handles[i] >> 24) == 2 &&
                *((int*)OwnerGetInfo(screen->handles[i]) + 0x358 / 4) == 1 && (int)screen->handles[i] != -1) {
                C14Msg m;
                m.handle = 0x4B000000;
                m.key = 0xF8629C97;
                m.index = 1;
                SendMsg(screen->handles[i], 0xC14, &m);
            }
        }
        if (lbl_803A4028.enabled != 0) {
            float t = lbl_8046D5B8.unk4 - dt;
            lbl_8046D5B8.unk4 = t;
            if (t <= 0.0f) {
                lbl_8046D5B8.unk4 = 0.0f;
                redraw = 1;
            }
        }
        teams = 0;
        seen = 0;
        hosts = 0;
        for (i = 0; i < screen->count; i++) {
            if ((int)fn_80120C14(0xE2D6A9C0, 1, PlayerTeam(i)) > 0) {
                if (screen->unkE8[i] != 0) {
                    seen |= 1;
                } else {
                    seen |= 2;
                }
                if ((int)(fn_800FD6EC(i) >> 24) == 2) {
                    hosts++;
                }
                {
                    u32 bit = 4 << PlayerTeam(HandleToPlayer(screen->handles[i]));
                    if ((seen & bit) == 0) {
                        seen |= bit;
                        teams++;
                    }
                }
            }
        }
        if (teams < 2) {
            redraw = 1;
        }
        if (hosts < 1) {
            redraw = 1;
        }
        if ((seen & 1) == 0 || (seen & 2) == 0) {
            redraw = 1;
        }
        for (i = 0; i < 8; i++) {
            if (screen->teamMask & (4 << i)) {
                if (lbl_8046D5B8.reg[i] != 0) {
                    lbl_8046D5B8.reg[i] = 0;
                    lbl_8046D5B8.scores[i] += dt;
                    if (lbl_8046D5B8.scores[i] >= 1000.0f * (float)lbl_803A4028.limit) {
                        lbl_8046D5B8.slot = i;
                        redraw = 1;
                    }
                } else {
                    lbl_8046D5B8.scores[i] = 0.0f;
                }
            }
        }
        if (redraw == 1) {
            for (i = 0; i < screen->count; i++) {
                fn_80101F00(i);
                u32 h = screen->handles[i];
                QueryMsg q;
                q.hash = 0x640D1F4D;
                *(int*)&q.result = 0;
                q.unk8 = 0;
                SendMsg(h, 0x41D, &q);
            }
            HudSlotFlagSet(-1);
            lbl_8046D5B8.state = 3;
            lbl_8046D5B8.timer = 5000.0f;
            {
                C14Msg m;
                m.index = 1;
                m.handle = 0x4B000000;
                m.key = 0xF8629C97;
                SendMsg(0x20000000, 0xC14, &m);
            }
        }
        break;
    }
    case 3:
        HuntBotReset(screen);
        break;
    }
}

void HuntBotExit(HuntScreen* screen) {
    int i;

    if (!lbl_804D4D48) {
        return;
    }
    lbl_804D4D48 = 0;
    for (i = 0; i < screen->count; i++) {
        int r;
        QueryValue(screen->handles[i], 0x00E321FA, &r);
        if (r != -1) {
            int buf[8];
            SendMsg(r, 0x400, buf);
            fn_800A31A0(buf[0]);
            SendQuery(screen->handles[i], 0x00E321FA, -1);
        }
    }
    for (i = 0; i < 8; i++) {
        if (sFlagC[i] == 1) {
            sFlagC[i] = 0;
        }
        if (sFlagB[i] == 1) {
            sFlagB[i] = 0;
        }
    }
    if (lbl_804D4D64 == 1) {
        lbl_804D4D64 = 0;
    }
    if (lbl_804D4D68 == 1) {
        lbl_804D4D68 = 0;
    }
    if (lbl_804D4D5C == 1) {
        lbl_804D4D5C = 0;
    }
    if (lbl_804D4D60 == 1) {
        lbl_804D4D60 = 0;
    }
    Fn80140778();
    fn_801408C8();
}

void HuntBotEnter(void* screenp) {
    HuntScreen* screen = (HuntScreen*)screenp;
    int i;

    if (!lbl_804D4D48) {
        return;
    }

    {
        QueryMsg q;
        q.hash = 0x31809F6F;
        *(int*)&q.result = 0xC00D5BD1;
        q.unk8 = 2;
        SendMsg(0x4B000000, 0x41D, &q);
    }
    SendQuery(0x4B000000, 0xA8F9C0EE, 0x12C);
    SendQuery(0x4B000000, 0x7C09D03F, 7);
    SendQuery(0x4B000000, 0x3C682FD8, 7);
    SendQuery(0x4B000000, 0xBECAF63A, 0xF);

    if (screen->mode != 0) {
        String s;
        if (screen->minutes == 0) {
            lbl_803A4028.enabled = 0;
        } else {
            lbl_803A4028.enabled = 1;
            lbl_803A4028.startTime = screen->minutes * 60;
        }
        {
            QueryMsg q;
            q.hash = 0x7C09D03F;
            *(int*)&q.result = (int)screen->title;
            fn_8013ECD0(0, &q);
            q.hash = 0x3C682FD8;
            fn_8013ECD0(0, &q);
        }
        for (i = 0; i < 0x15; i++) {
            switch (i) {
            case 2: {
                QueryMsg q;
                q.hash = 0x0E83B88B;
                *(int*)&q.result = (screen->flags >> 2) & 1;
                q.unk8 = 0;
                SendMsg(0x4B000000, 0x41D, &q);
                break;
            }
            }
        }
        (void)s;
    }

    fn_8013EFB8();
    fn_80140918();

    {
        int a;
        int b;
        fn_800B949C(0x0612B26A, &a, 1, 1);
        fn_800B949C(0xBAA51EE3, &b, 1, 1);
        for (i = 0; i < screen->count; i++) {
            u32 h = screen->handles[i];
            void* p;
            SendQuery(h, 0x00E321FA, -1);
            if ((int)(h >> 24) == 0x13) {
                int obj = (int)fn_800A3990(h);
                p = (screen->unkE8[0] == 1) ? (void*)&b : (void*)&a;
                *(int*)(*(int*)(obj + 0xC8) + 0xC) = GameEvent(-1, (int)p);
            } else if ((int)(h >> 24) == 2) {
                int buf[8];
                SendMsg(h, 0x400, buf);
                p = (screen->unkE8[0] == 1) ? (void*)&b : (void*)&a;
                SendQuery(h, 0x7C18FE9E, (int)p);
            }
        }
    }
}

void HuntBotInit(void) {
    lbl_804D4D48 = 1;
    memset(&lbl_8046D5B8, 0, 0x50);
    lbl_8046D5B8.state = 0;
    lbl_8046D5B8.timer = 3000.0f;
    lbl_8046D5B8.unk4 = 1000.0f * (float)lbl_803A4028.startTime;
    sFlagA[0] = 0;
    sFlagA[1] = 0;
    sFlagA[2] = 0;
    sFlagA[3] = 0;
    sFlagA[4] = 0;
    sFlagA[5] = 0;
    sFlagA[6] = 0;
    sFlagA[7] = 0;
}

// Sets the screen up for a new round: tells every bot, gives each player their id and (where wanted) a bot of
// their own, and clears the statistics, scores and flags.
void HuntBotReset(HuntScreen* screen) {
    C14Msg start;
    int i;

    lbl_804D4D54 = 0;
    lbl_804D4D58 = 0;
    lbl_8046D5B8.state = 0;
    lbl_8046D5B8.timer = 3000.0f;
    lbl_8046D5B8.unk4 = 1000.0f * (float)lbl_803A4028.startTime;
    fn_800F8ED0();
    fn_800B969C();
    lbl_804D4D74 = fn_800B949C(0x53FA489C, &sSlots[0], 0x10, 1);
    for (i = 0; i < lbl_804D4D74; i++) {
        C14Msg m;
        m.key = 0x2840341C;
        m.handle = sSlots[i];
        m.index = 4;
        SendMsg(0x53000000, 0xC14, &m);
    }

    for (i = 0; i < screen->count; i++) {
        char* actor;
        u32 handle = screen->handles[i];
        int kind = (int)(handle >> 24);

        if (kind == 2) {
            char* a = (char*)ActorGet(handle & 0xFFFFFF);
            fn_800FC764(screen->handles[i], 0);
            fn_8010FE64(a, 0x6596D416);
            fn_8010FE38(a, 2);
            actor = a;
        } else if (kind == 0x13) {
            char* a = (char*)fn_800A3990(handle);
            fn_800FC764(screen->handles[i], 0);
            start.index = 3;
            SendMsg(screen->handles[i], 0xC00, &start);
            actor = a;
        } else {
            continue;
        }
        SendQuery(screen->handles[i], 0x0C343772, screen->ids[i]);
        if (screen->unkE8[i] != 0) {
            Msg400 state;
            int bot = GetQuery(screen->handles[i], 0x00E321FA);

            if (bot == -1 || SendMsg(bot, 0x400, &state) == 0 || state.actor == 0) {
                SpawnDesc desc;

                desc.unk08 = 0;
                desc.unk04 = 0;
                desc.type = 0xDBE151DC;
                desc.x = 0.0f;
                desc.y = 0.0f;
                desc.z = 0.0f;
                fn_8016D6A8(desc.rot);
                desc.x = (float)*(int*)(actor + 0x24);
                desc.y = (float)*(int*)(actor + 0x28);
                desc.z = (float)*(int*)(actor + 0x2C);
                bot = fn_800A2DE8(&desc, 0, 0, 0);
                if (bot != -1) {
                    SendQuery(screen->handles[i], 0x00E321FA, bot);
                    SendQuery(screen->handles[i], 0x5A32795A, 1);
                }
                {
                    char* a = (char*)fn_800A3990(bot);
                    *(int*)(a + 0x8F8) = 0;
                }
            }
        }
    }

    StatReset();
    for (i = 0; i < 8; i++) {
        if (screen->teamMask & (4 << i)) {
            StatRegister(0xE2D6A9C0, 1, i, (float)lbl_803A4028.unk0, 0, 0);
            StatRegister(0x77F4B07F, 1, i, 0.0f, 0, 0);
            StatRegister(0x044338B5, 1, i, 0.0f, 0, 0);
        }
    }
    for (i = 0; i < screen->count; i++) {
        StatRegister(0x77F4B07F, 0, i, 0.0f, 0, 0);
        StatRegister(0x044338B5, 0, i, 0.0f, 0, 0);
    }
    lbl_8046D5B8.slot = -1;
    for (i = 0; i < screen->unkC4; i++) {
        lbl_8046D5B8.reg[i] = 0;
        lbl_8046D5B8.scores[i] = 0.0f;
    }
    for (i = 0; i < 8; i++) {
        sFlagA[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        if (sFlagC[i] == 1) {
            sFlagC[i] = 0;
        }
        if (sFlagB[i] == 1) {
            sFlagB[i] = 0;
        }
        sShownScore[i] = 0;
    }
    if (lbl_804D4D64 == 1) {
        lbl_804D4D64 = 0;
    }
    if (lbl_804D4D68 == 1) {
        lbl_804D4D68 = 0;
    }
    if (lbl_804D4D5C == 1) {
        lbl_804D4D5C = 0;
    }
    if (lbl_804D4D60 == 1) {
        lbl_804D4D60 = 0;
    }
    lbl_804D4D6C = 0;
    lbl_804D4D70 = 0;
    Fn80140778();
}

int HuntBotPick(void* obj, int* out, float radius) {
    int i;
    float best;
    float ox, oy, oz;

    if (!obj || !out) {
        return radius;
    }
    ox = (float)*(int*)((char*)obj + 0x24);
    oy = (float)*(int*)((char*)obj + 0x28);
    oz = (float)*(int*)((char*)obj + 0x2C);
    best = radius * radius;
    for (i = 0; i < lbl_804D4D74; i++) {
        int buf[8];
        char* p;
        float dx, dy, dz;
        float d;
        SendMsg(sSlots[i], 0x400, buf);
        p = (char*)buf[0];
        dx = (float)*(int*)(p + 0x24) - ox;
        dy = (float)*(int*)(p + 0x28) - oy;
        dz = (float)*(int*)(p + 0x2C) - oz;
        d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            best = d;
            out[0] = (int)dx;
            out[1] = (int)dy;
            out[2] = (int)dz;
        }
    }
    {
        int d = (int)best;
        if (d <= 0) {
            return 0;
        }
        return (int)(float)sqrt((double)d);
    }
}

void HuntBotSetFlag(int i) {
    sFlagA[i] = 1;
}

// The grab link of a player or a creature.
static inline u32 HuntHandleLink(u32 handle) {
    u32 obj = 0;
    switch (handle >> 24) {
    case 2:
        obj = PlayerGetPossessor(handle) + 0x26E0;
        break;
    case 0x13: {
        u32 o = (u32)fn_800A3990(handle);
        u32 v = *(u32*)(o + 0x5EC);
        if (v != 0) {
            obj = v + 0x10;
        }
        break;
    }
    }
    return obj;
}

int HuntBotPickable(u32 handle) {
    int player = HandleToPlayer(handle);
    if (player == -1) {
        u32 obj = HuntHandleLink(handle);
        if (obj != 0 && *(u32*)(obj + 4) != 0) {
            return ((1 << player) & HandleToPlayer(*(int*)(*(int*)(obj + 4) + 0x38))) != 0;
        }
        return 1;
    }
    return (lbl_804D4D54 & (1 << player)) != 0;
}

// The possession / grab link of a player or a creature, and the actor on its other end.
struct HuntTarget {
    u8 pad00[0x38];
    int handle;         // 0x38
};

struct HuntLink {
    int unk0;
    HuntTarget* target; // 0x04
    u8 pad08[0x48];
    float time;         // 0x50
};

// Scores a point for the attacker's team: counts the stats once per attacker, then, when the team does not
// win on stats, releases every grab the bot has on a player of that team.
int HuntBotScore(void* arg, u32 handle, u32 index) {
    HuntScreen* screen = (HuntScreen*)arg;
    int scorer = HandleToPlayer(index);
    int team = PlayerTeam(scorer);
    int victim = HandleToPlayer(handle);
    int victimTeam = PlayerTeam(victim);
    int i;
    int j;
    if (scorer == -1) {
        return 0;
    }
    if (!(lbl_804D4D50 & (1 << scorer))) {
        lbl_804D4D50 |= 1 << scorer;
        StatAdd(0xE2D6A9C0, 1, team, -1.0f);
        StatAdd(0x77F4B07F, 0, scorer, 1.0f);
        StatAdd(0x77F4B07F, 1, team, 1.0f);
        if (victim != -1) {
            StatAdd(0x044338B5, 0, victim, 1.0f);
            StatAdd(0x044338B5, 1, victimTeam, 1.0f);
        }
        if (StatGet(0xE2D6A9C0, 1, team) > 0.0f) {
            fn_8013FCF0(screen, victim, scorer);
        } else {
            for (j = 0; j < fn_800FD3EC(); j++) {
                if (team == PlayerTeam(j)) {
                    lbl_804D4D54 |= 1 << j;
                    lbl_804D4D58 |= 1 << (j * 4);
                    HuntLink* link = 0;
                    int found = 0;
                    int byCreature = 0;
                    switch ((int)(screen->handles[j] >> 24)) {
                    case 2:
                        link = (HuntLink*)(PlayerGetPossessor(screen->handles[j]) + 0x26E0);
                        if (link != 0 && link->target != 0 &&
                            link->target->handle < (int)screen->handles[screen->count - 1]) {
                            GhostNotify(link, 0, 0);
                        } else if (link != 0 && link->target != 0 &&
                                   link->target->handle > (int)screen->handles[screen->count - 1]) {
                            found = 1;
                        }
                        break;
                    case 0x13: {
                        u8* actor = (u8*)fn_800A3990(screen->handles[j]);
                        u8* state = *(u8**)(actor + 0x5EC);
                        if (state != 0) {
                            link = (HuntLink*)(state + 0x10);
                        }
                        if (link != 0 && link->target != 0 &&
                            link->target->handle < (int)screen->handles[screen->count - 1]) {
                            fn_80116E30(actor);
                        } else if (link != 0 && link->target != 0 &&
                                   link->target->handle > (int)screen->handles[screen->count - 1]) {
                            found = 1;
                            byCreature = 1;
                        }
                        break;
                    }
                    }
                    if (found) {
                        for (i = 0; i < screen->count; i++) {
                            u8* player = 0;
                            u8* actor = 0;
                            u32 id = -1;
                            HuntLink* held = 0;
                            switch ((int)(screen->handles[i] >> 24)) {
                            case 2:
                                player = (u8*)PlayerGetPossessor(screen->handles[i]);
                                id = *(u32*)(player + 0x38);
                                held = (HuntLink*)(player + 0x26E0);
                                break;
                            case 0x13: {
                                actor = (u8*)fn_800A3990(screen->handles[i]);
                                u8* state = *(u8**)(actor + 0x5EC);
                                if (state != 0) {
                                    held = (HuntLink*)(state + 0x10);
                                    id = *(u32*)(actor + 0x38);
                                }
                                break;
                            }
                            }
                            if (held != 0 && held->target != 0 &&
                                held->target->handle == (int)screen->handles[j]) {
                                int time = (int)held->time;
                                if (player == 0) {
                                    fn_80116E30(actor);
                                } else {
                                    *(float*)(player + 0x26C0) = 0.001f;
                                    GhostNotify(held, 0, 0);
                                }
                                if (byCreature && time < 1 && !HuntBotPickable(id)) {
                                    fn_800FC764(id, 0);
                                }
                            }
                        }
                    }
                    if ((int)screen->handles[j] != -1) {
                        C14Msg msg;
                        msg.handle = 0x4B000000;
                        msg.key = 0xE00D8842;
                        msg.index = 0;
                        SendMsg(screen->handles[j], 0xC14, &msg);
                    }
                }
            }
        }
    }
    return 1;
}

// Tests a box (p[0..2] = min corner, p[3..5] = max corner) against the six planes (x, y, z, d) at obj+0x10: -1 when it is
// outside one of them, 0 when it crosses one, 1 when it is inside all. For each plane ps_sel picks the corner farthest
// along the normal and the one opposite. Written in assembly because retail works on paired singles
// (psq_l / ps_sel / ps_madds0 / ps_sum1 / ps_cmpo1), which the compiler does not emit from C. It also uses f14 without saving it, which
// a compiler never does: the original was assembly too.
asm int HuntBotHit(register void* obj, register float* p) {
    nofralloc
    psq_l f5, 0(p), 0, 0
    addi r8, obj, 0x10
    lfs f6, 8(p)
    li r7, 6
    psq_l f7, 12(p), 0, 0
    li r3, 1
    lfs f8, 20(p)
    mtctr r7
next:
    psq_l f9, 0(r8), 0, 0
    psq_l f10, 8(r8), 0, 0
    ps_sel f11, f9, f5, f7
    ps_sel f12, f10, f6, f8
    addi r8, r8, 16
    ps_sel f13, f9, f7, f5
    ps_sel f14, f10, f8, f6
    ps_mul f3, f9, f11
    ps_mul f4, f9, f13
    ps_madds0 f1, f12, f10, f3
    ps_madds0 f2, f14, f10, f4
    ps_neg f9, f10
    ps_sum1 f1, f1, f3, f3
    ps_sum1 f2, f2, f4, f4
    ps_cmpo1 cr0, f1, f9
    ps_cmpo1 cr1, f2, f9
    ble+ cr0, notOutside
    li r3, -1
    blr
notOutside:
    ble+ cr1, inside
    li r3, 0
inside:
    bdnz next
    blr
}
