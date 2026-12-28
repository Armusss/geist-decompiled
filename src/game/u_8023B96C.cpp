// u_8023B96C.cpp: match rules / scoreboard setup (0x8023B96C-0x8023E7E0).
// A table of match-rule variables (score limit, time limit, handicap, ...) is read and
// written through 0x41D/0x41E messages keyed by name hash, mirrored into a menu/HUD, and
// the match phases (countdown, play, results) are driven from RulesUpdate.  Names are
// descriptive guesses; the code is matched against the retail DOL.

#include "game/msg.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned char u8;

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void* memset(void* dst, int c, unsigned long n);
}

// Match rule variables (0x803BE310, defaults copy at 0x803BE354).
struct RulesVars {
    int scoreLimit;     // 0x00 0..100
    int timed;          // 0x04 0..1
    int timeLimit;      // 0x08 5..1200
    int opt0C;          // 0x0C 0..1
    int players;        // 0x10 1..8
    int handicap;       // 0x14 -5..5
    int opt18;          // 0x18 0..1
    int count;          // 0x1C 1..list size
    int opt20;          // 0x20 0..1
    int opt24;          // 0x24 0..1
    int opt28;          // 0x28 5..120
    int opt2C;          // 0x2C 0..1
    int opt30;          // 0x30 0..1
    int opt34;          // 0x34 0..1
    int opt38;          // 0x38 0..1
    int opt3C;          // 0x3C 0..1
    int opt40;          // 0x40 0..1
};

// Match phase state (0x804A28A0, 0x50 bytes).
struct RulesState {
    int phase;          // 0x00
    float timeLeft;     // 0x04
    float fade;         // 0x08
    int count;          // 0x0C
    int list[16];       // 0x10
};

// Game object being set up: handles of the players and a few settings.
struct Game {
    char pad00[8];
    int f08;                // 0x08
    int f0C;                // 0x0C
    int f10;                // 0x10
    int f14;                // 0x14
    char pad18[4];
    int count;              // 0x1C
    char pad20[4];
    u32 handle[0x28];       // 0x24
    int count2;             // 0xC4
    int team[16];           // 0xC8
    int ids[8];             // 0x108
    u32 mask;               // 0x128
};

// 0xC14 message: player-to-player event.
struct EventMsg {
    int unk00;              // 0x00
    int arg;                // 0x04
    int from;               // 0x08
    u32 key;                // 0x0C
};

struct OwnerInfo {
    char pad00[0x358];
    int f358;               // 0x358
};

struct ActorInfo {
    char pad00[0xC8];
    struct { char pad00[0xC]; int f0C; }* c8;   // 0xC8
};

extern "C" {
int SendMsg(int to, int msg, void* data);
int fn_800FD3EC(void);
void fn_8013FCF0(int a, int b, int c);
void fn_8013E998(u32 hash, int* out);
void fn_801403D0(int a, int b, float f);
void fn_80140918(void);
void fn_801408C8(void);
void fn_800F8ED0(void);
void fn_800B969C(void);
void fn_800B949C(u32 hash, int* out, int a, int b);
int fn_800A3990(u32 handle);
int fn_800A3854(void);
void fn_800FC764(u32 a, int b);
void fn_8010FE64(int a, int hash);
void fn_8010FE38(int a, int b);
u32 fn_800FD6EC(int i);
float* fn_800FD424(void);
}
void HudSlotFlagSet(int a);
void HudMessagePush(int slot, const char* text, float r, float g, float b, float scale);

int HandleToPlayer(int handle);
int PlayerTeam(int player);
u32 StrFindKeySkip(u32 key);
void StatAdd(int a, int b, int c, float v);
float StatGet(int a, int b, int c);
void StatSet(int a, int b, int c, float v);
void StatRegister(int a, int b, int c, float v, void (*fn)(void*), void* p);
void TextBegin();
void TextSetSize(int s);
void TextSetColor(int r, int g, int b, int a);
void TextSetMode(int m);
void TextSetBox(int a, int b, int c, int d);
void TextSizeScaled(int s);
void DebugTextPos(int a, int b, int c);
void DebugText(const char* fmt, ...);
int ActorGet(int id);
OwnerInfo* OwnerGetInfo(u32 handle);
void ItemColorSendMode1(int i);
void ItemColorSendMode0(int i);
void Fn80140778();
int GameEvent(int a, int b);

// Data owned by other files.
extern RulesVars lbl_803BE310;
extern RulesVars lbl_803BE354;
extern u32 lbl_803BE398[4];
RulesState lbl_804A28A0;
int gRulesShownScore[8];
int gRulesScoreB[8];
extern int lbl_804D34D8;
extern int lbl_804D5478;
extern int lbl_804D5480;
extern int lbl_804D5484;
extern int lbl_804D5488;
extern int lbl_804D548C;
extern int lbl_804D5490;
extern int lbl_804D5494;


// Send one rule variable to a target (set request, message 0x41D).
static inline void SendVar(int to, u32 key, int value) {
    QueryMsg m;

    m.hash = key;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(to, 0x41D, &m);
}

// SendVar with an explicit value type (RulesStart sends a string hash as type 2).
static inline void SendVarType(int to, u32 key, int value, int type) {
    QueryMsg m;

    m.hash = key;
    *(int*)&m.result = value;
    m.unk8 = type;
    SendMsg(to, 0x41D, &m);
}

// Ask a target for one rule variable (get request, message 0x41E).
static inline int GetVar(int to, u32 key) {
    QueryMsg m;

    m.hash = key;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(to, 0x41E, &m);
    return *(int*)&m.result;
}

static inline void VarIO(int isGet, int* slot, int* msg, int lo, int hi) {
    if (isGet != 0) {
        msg[3] = *slot;
    } else {
        int v = msg[3];

        *slot = v < lo ? lo : (v > hi ? hi : v);
    }
}

void RulesVarChanged(int key);
void RulesSyncMenu();
int RulesPlayerMsg(int from, u32 key, int arg1, int arg2);
void RulesEnd(Game* g);

void RulesInit();
void RulesStart(Game* g);
void RulesShutdown();
void RulesUpdate(float dt, Game* g);
void RulesDraw(Game* g, int sel);
int RulesMsg(int to, int msg, int* data);

// The unit's .data (0x803BE3A8-0x803BE540): the action table, the rule-set descriptor and the per-slot flags.
struct RulesAction {
    const char* name;       // 0x00
    int unk04;              // 0x04
    int unk08;              // 0x08
    float unk0C;            // 0x0C
    float unk10;            // 0x10
    int unk14;              // 0x14
};

struct RulesDesc {
    const char* name;
    void (*init)();
    void (*start)(Game*);
    void (*shutdown)();
    void (*update)(float, Game*);
    void (*draw)(Game*, int);
    int (*msg)(int, int, int*);
    void (*end)(Game*);
};

RulesAction gRulesActions[9] = {
    {"POSSESS", 0, 1000, 1600.0f, 3600.0f, 0},
    {"GHOSTACTION", 0, 1000, 1600.0f, 3600.0f, 0},
    {"SLIP", 0, 1000, 1600.0f, 3600.0f, 0},
    {"HIJACK", 0, 1000, 1600.0f, 3600.0f, 0},
    {"HOSTACTION", 0, 1000, 1600.0f, 4033.0f, 1},
    {"EXCHANGE", 0, 1000, 1600.0f, 3600.0f, 1},
    {"H_HIJACK", 0, 1000, 1600.0f, 3600.0f, 1},
    {"TALK", 0, 1000, 1120.0f, 3600.0f, 1},
    {"SCAN", 0, 1000, 1120.0f, 3600.0f, 1},
};

RulesDesc gRulesDesc = {
    "DM Bot", RulesInit, RulesStart, RulesShutdown, RulesUpdate, RulesDraw, RulesMsg, RulesEnd,
};

int gRulesSlotA[8] = {0};
int gRulesSlotB[8] = {0};
int gRulesSlotC[8] = {0};
int gRulesSlotD[8] = {0};
int gRulesSlotE[8] = {0};

// 0x8023B96C: get (isGet != 0) or set one rule variable from a message.
int RulesVarAccess(int isGet, int* msg) {
    int handled = 0;
    int count = lbl_804A28A0.count;

    switch (msg[1]) {
    case 0xA887EF89:
        VarIO(isGet, &lbl_803BE310.timed, msg, 0, 1);
        handled = 1;
        break;
    case 0xA8F9C0EE:
        VarIO(isGet, &lbl_803BE310.timeLimit, msg, 5, 0x4B0);
        handled = 1;
        break;
    case 0xD1DA12E7:
        if (isGet != 0) {
            *(float*)&msg[3] = lbl_804A28A0.timeLeft;
        } else {
            float f = *(float*)&msg[3];

            lbl_804A28A0.timeLeft = f < 5000.0f ? 5000.0f : (f > 1200000.0f ? 1200000.0f : f);
        }
        handled = 1;
        break;
    case 0xE905AA02:
        VarIO(isGet, &lbl_803BE310.scoreLimit, msg, 0, 100);
        handled = 1;
        break;
    case 0xBDEDC248:
        VarIO(isGet, &lbl_803BE310.opt0C, msg, 0, 1);
        handled = 1;
        break;
    case 0x02D7303A:
        VarIO(isGet, &lbl_803BE310.count, msg, 1, count);
        handled = 1;
        break;
    case 0xF90653CA:
        VarIO(isGet, &lbl_803BE310.players, msg, 1, 8);
        handled = 1;
        break;
    case 0xC18DF518:
        VarIO(isGet, &lbl_803BE310.handicap, msg, -5, 5);
        handled = 1;
        break;
    case 0x001512C7:
        VarIO(isGet, &lbl_803BE310.opt18, msg, 0, 1);
        handled = 1;
        break;
    case 0xE90B5145:
        VarIO(isGet, &lbl_803BE310.opt20, msg, 0, 1);
        handled = 1;
        break;
    case 0x78F28F77:
        VarIO(isGet, &lbl_803BE310.opt24, msg, 0, 1);
        handled = 1;
        break;
    case 0xF0FB92DF:
        VarIO(isGet, &lbl_803BE310.opt28, msg, 5, 0x78);
        handled = 1;
        break;
    case 0x1783A79C:
        VarIO(isGet, &lbl_803BE310.opt2C, msg, 0, 1);
        handled = 1;
        break;
    case 0xD199C84A:
        VarIO(isGet, &lbl_803BE310.opt30, msg, 0, 1);
        handled = 1;
        break;
    case 0x2D88B734:
        VarIO(isGet, &lbl_803BE310.opt34, msg, 0, 1);
        handled = 1;
        break;
    case 0xC355E8EE:
        VarIO(isGet, &lbl_803BE310.opt38, msg, 0, 1);
        handled = 1;
        break;
    case 0x896F8C7F:
        VarIO(isGet, &lbl_803BE310.opt3C, msg, 0, 1);
        handled = 1;
        break;
    case 0xE2A324C4:
        VarIO(isGet, &lbl_803BE310.opt40, msg, 0, 1);
        handled = 1;
        break;
    case 0x31809F6F:
        if (isGet != 0) {
            msg[3] = lbl_804D34D8;
        } else {
            lbl_804D34D8 = msg[3];
        }
        handled = 1;
        break;
    }
    if (handled != 0 && isGet == 0) {
        RulesVarChanged(msg[1]);
    }
    return handled;
}

// 0x8023C134: empty hook. RulesStart calls it in retail, so it is not inlined.
#pragma auto_inline off
void RulesNop() {
}
#pragma auto_inline on

// 0x8023C138: react to a changed rule variable.
void RulesVarChanged(int key) {
    switch (key) {
    case 0x02D7303A:
        break;
    case 0xA8F9C0EE:
        lbl_804A28A0.timeLeft = 1000.0f * (float)lbl_803BE310.timeLimit;
        break;
    case 0x31809F6F:
        RulesSyncMenu();
        return;
    case 0xE90B5145:
        SendVar(lbl_804A28A0.list[0], 0xE90B5145, lbl_803BE310.opt20);
        break;
    case 0x78F28F77:
        SendVar(lbl_804A28A0.list[0], 0x78F28F77, lbl_803BE310.opt24);
        break;
    case 0xF0FB92DF:
        SendVar(lbl_804A28A0.list[0], 0xF0FB92DF, lbl_803BE310.opt28);
        break;
    }
    if (lbl_804D34D8 == 0x77297F71) {
        lbl_803BE354.scoreLimit = lbl_803BE310.scoreLimit;
        lbl_803BE354.timed = lbl_803BE310.timed;
        lbl_803BE354.timeLimit = lbl_803BE310.timeLimit;
        lbl_803BE354.opt0C = lbl_803BE310.opt0C;
        lbl_803BE354.players = lbl_803BE310.players;
        lbl_803BE354.handicap = lbl_803BE310.handicap;
        lbl_803BE354.opt18 = lbl_803BE310.opt18;
        lbl_803BE354.count = lbl_803BE310.count;
        lbl_803BE354.opt20 = lbl_803BE310.opt20;
        lbl_803BE354.opt24 = lbl_803BE310.opt24;
        lbl_803BE354.opt28 = lbl_803BE310.opt28;
        lbl_803BE354.opt2C = lbl_803BE310.opt2C;
        lbl_803BE354.opt30 = lbl_803BE310.opt30;
        lbl_803BE354.opt34 = lbl_803BE310.opt34;
        lbl_803BE354.opt38 = lbl_803BE310.opt38;
        lbl_803BE354.opt3C = lbl_803BE310.opt3C;
        lbl_803BE354.opt40 = lbl_803BE310.opt40;
    }
}

// 0x8023C41C: push the rules of the selected preset mode to the menu.
void RulesSyncMenu() {
    int i;

    for (i = 0; i < 3; i++) {
        if (lbl_804D34D8 == lbl_803BE398[i]) {
            lbl_804D5478 = i;
            break;
        }
    }
    switch (lbl_804D34D8) {
    case 0x77297F71:
        SendVar(0x4B000000, 0xE905AA02, lbl_803BE354.scoreLimit);
        SendVar(0x4B000000, 0xA887EF89, lbl_803BE354.timed);
        SendVar(0x4B000000, 0xBDEDC248, lbl_803BE354.opt0C);
        SendVar(0x4B000000, 0xA267AD6C, fn_800FD3EC());
        SendVar(0x4B000000, 0xE90B5145, lbl_803BE354.opt20);
        SendVar(0x4B000000, 0xF90653CA, lbl_803BE354.players);
        SendVar(0x4B000000, 0xC18DF518, lbl_803BE354.handicap);
        SendVar(0x4B000000, 0x001512C7, lbl_803BE354.opt18);
        SendVar(0x4B000000, 0xC355E8EE, lbl_803BE354.opt38);
        SendVar(0x4B000000, 0x896F8C7F, 0);
        SendVar(0x4B000000, 0xE2A324C4, 0);
        break;
    case 0xE2C7F0EF:
        SendVar(0x4B000000, 0xE905AA02, 15);
        SendVar(0x4B000000, 0xA887EF89, 1);
        SendVar(0x4B000000, 0xBDEDC248, 0);
        SendVar(0x4B000000, 0x6E9F5FB8, 0);
        SendVar(0x4B000000, 0x1B95702C, 0);
        SendVar(0x4B000000, 0xE90B5145, 0);
        SendVar(0x4B000000, 0xC18DF518, -1);
        SendVar(0x4B000000, 0x001512C7, 1);
        SendVar(0x4B000000, 0xC355E8EE, 1);
        SendVar(0x4B000000, 0x896F8C7F, 0);
        SendVar(0x4B000000, 0xE2A324C4, 0);
        break;
    case 0x3D23AB6C:
        SendVar(0x4B000000, 0xE905AA02, 15);
        SendVar(0x4B000000, 0xA887EF89, 1);
        SendVar(0x4B000000, 0xBDEDC248, 0);
        SendVar(0x4B000000, 0x6E9F5FB8, 0);
        SendVar(0x4B000000, 0x1B95702C, 0);
        SendVar(0x4B000000, 0xE90B5145, 0);
        SendVar(0x4B000000, 0xC18DF518, -1);
        SendVar(0x4B000000, 0x001512C7, 1);
        SendVar(0x4B000000, 0xC355E8EE, 1);
        SendVar(0x4B000000, 0x896F8C7F, 0);
        SendVar(0x4B000000, 0xE2A324C4, 0);
        break;
    }
}

// 0x8023D0BC: message handler of the rules object.
int RulesMsg(int to, int msg, int* data) {
    switch (msg) {
    case 0xC14:
        return RulesPlayerMsg(to, data[3], data[2], data[1]);
    case 0x41E:
        return RulesVarAccess(1, data);
    case 0x41D:
        return RulesVarAccess(0, data);
    case 0x420:
        switch (data[1]) {
        case 0x381B348D:
            data[3] = (data[2] < lbl_804A28A0.count) ? data[2] : lbl_804A28A0.count;
            {
                int* src = lbl_804A28A0.list;
                void* dst = (void*)data[4];
                memcpy(dst, src,
                   ((data[2] < lbl_804A28A0.count) ? data[2] : lbl_804A28A0.count) << 2);
            }
            return 1;
        }
        return 0;
    }
    return 0;
}

// 0x8023D1B8: player-to-player event (0xC14).
int RulesPlayerMsg(int from, u32 key, int arg1, int arg2) {
    switch (key) {
    case 0x53D74347: {
        int pa = HandleToPlayer(arg2);
        int pb;
        int sc;

        PlayerTeam(pa);
        pb = HandleToPlayer(arg1);
        PlayerTeam(pb);
        if (pb == -1) {
            return 0;
        }
        if (pa == -1) {
            fn_8013FCF0(from, -1, pb);
        } else {
            const char* name = (const char*)StrFindKeySkip(0xCEFFE6B);

            HudMessagePush(pb, name, 1.0f, 1.0f, 1.0f, 22.0f);
        }
        sc = GetVar(arg1, 0x9BD4EF06);
        StatAdd(0xE2D6A9C0, 0, pb, -1.0f);
        StatAdd(0xE2D6A9C0, 1, sc, -1.0f);
        return 1;
    }
    case 0x7C3F4E3E: {
        int pa = HandleToPlayer(arg2);
        int ta = PlayerTeam(pa);
        int pb = HandleToPlayer(arg1);
        int tb = PlayerTeam(pb);

        if (pa == -1 || pb == -1) {
            return 0;
        }
        fn_8013FCF0(from, pb, pa);
        if (ta == tb && pa != pb) {
            if (lbl_803BE310.handicap != 0) {
                int x;

                if (lbl_803BE310.opt2C != 0) {
                    x = (float)((lbl_803BE310.handicap / __abs(lbl_803BE310.handicap)) * (1 << __abs(lbl_803BE310.handicap)));
                } else {
                    x = (float)lbl_803BE310.handicap;
                }

                StatAdd(0xE2D6A9C0, 1, tb, (float)x);
                StatAdd(0xE2D6A9C0, 0, pb, (float)x);
            }
            return 1;
        }
        int sc = GetVar(arg1, 0x9BD4EF06);

        if (pa == pb) {
            StatAdd(0xE2D6A9C0, 0, pb, -1.0f);
            StatAdd(0xE2D6A9C0, 1, sc, -1.0f);
        } else {
            StatAdd(0xE2D6A9C0, 0, pb, 1.0f);
            StatAdd(0xE2D6A9C0, 1, sc, 1.0f);
        }
        return 1;
    }
    case 0x901EEFA2:
        switch (arg2) {
        case 0x1AF27550:
            if (lbl_804A28A0.count < 16) {
                lbl_804A28A0.list[lbl_804A28A0.count++] = arg1;
            }
            return 1;
        }
        return 0;
    }
    return 0;
}

// 0x8023D5AC: draw the phase banner and the per-player scores.
void RulesDraw(Game* g, int sel) {
    if (lbl_804D5480 != 0 && sel == -1) {
        switch (lbl_804A28A0.phase) {
        case 0:
            if (lbl_804D5488 == 0) {
                lbl_804D5488 = 1;
                for (int i = 0; i < g->count; i++) {
                    SendVar(fn_800FD6EC(i), 0xDE3EAAD7, 0);
                }
            }
            if (lbl_804D5488 == 1) {
                TextBegin();
                TextSetSize(0x18);
                TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                TextSetMode(2);
                TextSetBox(0, 0x280, 0, 0x150);
                DebugText((const char*)StrFindKeySkip(0xBAAC35AB));
            }
            break;
        case 1:
            if (lbl_804D5490 == 0) {
                if (lbl_804D5488 == 1) {
                    lbl_804D5488 = 0;
                }
                lbl_804D5490 = 1;
            }
            if (lbl_804D548C == 0) {
                lbl_804D548C = 1;
            }
            if (lbl_804D548C == 1) {
                TextBegin();
                TextSetSize(0x18);
                TextSetColor(0xFF, 0xFF, 0xFF, (int)(255.0f * (lbl_804A28A0.fade / 1200.0f)) & 0xFF);
                TextSetMode(2);
                TextSetBox(0, 0x280, 0, 0x150);
                DebugText((const char*)StrFindKeySkip(0xBAAC35AB));
            }
            break;
        case 2:
            if (lbl_804D5494 == 0) {
                if (lbl_804D548C == 1) {
                    lbl_804D548C = 0;
                    for (int i = 0; i < g->count; i++) {
                        SendVar(fn_800FD6EC(i), 0xDE3EAAD7, 1);
                    }
                }
                lbl_804D5494 = 1;
            }
            if (lbl_803BE310.timed != 0) {
                fn_801403D0(0, 0, lbl_804A28A0.timeLeft);
            }
            break;
        case 3:
            if (lbl_804D5484 == 1) {
                lbl_804D5484 = 0;
            }
            lbl_804D5490 = 0;
            lbl_804D5494 = 0;
            break;
        }
        for (int i = 0; i < g->count; i++) {
            u32 h = fn_800FD6EC(i);

            if ((int)(h >> 24) == 2) {
                int pos[4];
                int score;
                float* col;

                ActorGet(i);
                if (gRulesSlotA[i] != 0) {
                    gRulesSlotA[i] = 0;
                }
                {
                    int team = PlayerTeam(i);

                    col = fn_800FD424();
                    score = (int)StatGet(0xE2D6A9C0, 1, team);
                }
                switch (i) {
                case 0:
                    fn_8013E998(0x4DA3732E, pos);
                    break;
                case 1:
                    fn_8013E998(0xB584A00D, pos);
                    break;
                case 2:
                    fn_8013E998(0x1D65CCEC, pos);
                    break;
                case 3:
                    fn_8013E998(0x8546F9CB, pos);
                    break;
                }
                if (gRulesSlotC[i] == 0) {
                    gRulesShownScore[i] = score;
                    gRulesSlotC[i] = 1;
                }
                if (score != gRulesShownScore[i]) {
                    gRulesShownScore[i] = score;
                }
                if (gRulesSlotB[i] == 0) {
                    gRulesSlotB[i] = 1;
                }
                TextBegin();
                TextSetColor((int)(255.0f * col[0]) & 0xFF, (int)(255.0f * col[1]) & 0xFF,
                             (int)(255.0f * col[2]) & 0xFF, 0xFF);
                TextSizeScaled(pos[3]);
                DebugTextPos(pos[0], pos[1], 2);
                DebugText("%02d", score);
            }
        }
    }
}

// 0x8023DAA4: per-frame match update (phases 0..3).
void RulesUpdate(float dt, Game* g) {
    if (lbl_804D5480 != 0) {
        switch (lbl_804A28A0.phase) {
        default:
            lbl_804A28A0.phase = 2;
            break;
        case 0:
            lbl_804A28A0.fade -= dt;
            if (lbl_804A28A0.fade <= 0.0f) {
                lbl_804A28A0.phase = 1;
                lbl_804A28A0.fade = 1200.0f;
            }
            break;
        case 1:
            lbl_804A28A0.fade -= dt;
            if (lbl_804A28A0.fade <= 0.0f) {
                lbl_804A28A0.fade = 0.0f;
                lbl_804A28A0.phase = 2;
                for (int i = 0; i < g->count; i++) {
                    ItemColorSendMode0(i);
                }
            }
            break;
        case 2: {
                int done = 0;

                for (int i = 0; i < g->count; i++) {
                    if ((int)(g->handle[i] >> 24) == 2 && OwnerGetInfo(g->handle[i])->f358 == 1 && (int)g->handle[i] != -1) {
                        EventMsg m;

                        m.from = 0x4B000000;
                        m.key = 0xF8629C97;
                        m.arg = 1;
                        SendMsg(g->handle[i], 0xC14, &m);
                    }
                }
                if (lbl_803BE310.timed != 0) {
                    lbl_804A28A0.timeLeft -= dt;
                    if (lbl_804A28A0.timeLeft <= 0.0f) {
                        lbl_804A28A0.timeLeft = 0.0f;
                        done = 1;
                    }
                }
                if (lbl_803BE310.scoreLimit > 0) {
                    for (int i = 0; i < 8; i++) {
                        if ((g->mask & (4 << i)) != 0) {
                            if ((int)StatGet(0xE2D6A9C0, 1, i) >= lbl_803BE310.scoreLimit) {
                                done = 1;
                            }
                        }
                    }
                }
                if (done == 1) {
                    EventMsg m;

                    for (int i = 0; i < g->count; i++) {
                        ItemColorSendMode1(i);
                        SendVar(g->handle[i], 0x640D1F4D, 0);
                    }
                    HudSlotFlagSet(-1);
                    lbl_804A28A0.phase = 3;
                    lbl_804A28A0.fade = 5000.0f;
                    m.from = 0x4B000000;
                    m.key = 0xF8629C97;
                    m.arg = 0x1E0B3621;
                    SendMsg(0x20000000, 0xC14, &m);
                }
            break;
        }
        case 3:
            RulesEnd(g);
            break;
        }
    }
}

// 0x8023DDAC: shut the rules object down.
void RulesShutdown() {
    int i;

    if (lbl_804D5480 != 0) {
        lbl_804D5480 = 0;
        for (i = 0; i < 8; i++) {
            if (gRulesSlotC[i] == 1) {
                gRulesSlotC[i] = 0;
            }
            if (gRulesSlotB[i] == 1) {
                gRulesSlotB[i] = 0;
            }
            if (gRulesSlotD[i] == 1) {
                gRulesSlotD[i] = 0;
            }
        }
        Fn80140778();
        fn_801408C8();
    }
}

// 0x8023DEF0: start a match from the game object's setup.
void RulesStart(Game* g) {
    int i;
    int bc, c0, c4, c8;

    if (lbl_804D5480 != 0) {
        SendVarType(0x4B000000, 0x31809F6F, 0xE2C7F0EF, 2);
        SendVar(0x4B000000, 0x02D7303A, lbl_804A28A0.count);
        SendVar(0x4B000000, 0xA8F9C0EE, 300);
        SendVar(0x4B000000, 0xF90653CA, 8);
        if (g->f08 != 0) {
            int t = g->f14;

            if (t == 0) {
                lbl_803BE310.timed = 0;
            } else {
                lbl_803BE310.timed = 1;
                lbl_803BE310.timeLimit = t * 60;
            }
            lbl_803BE310.scoreLimit = g->f10;
            for (i = 0; i < 0x15; i++) {
                switch (i) {
                case 2:
                    SendVar(0x4B000000, 0x0E83B88B, (g->f0C >> 2) & 1);
                    break;
                case 3:
                    lbl_803BE310.opt3C = (g->f0C >> 3) & 1;
                    break;
                }
            }
        }
        fn_80140918();
        RulesNop();
        for (i = 0; i < g->count; i++) {
            StatRegister(0xE2D6A9C0, 0, i, 0.0f, 0, 0);
        }
        i = 0;
        do {
            if ((g->mask & (4 << i)) != 0) {
                StatRegister(0xE2D6A9C0, 1, i, 0.0f, 0, 0);
            }
            i++;
        } while (i < 8);
        fn_800B949C(0xA4B6BB62, &c0, 1, 1);
        fn_800B949C(0xA2C244AB, &bc, 1, 1);
        fn_800B949C(0x5BE2B379, &c4, 1, 1);
        fn_800B949C(0x0D5B0588, &c8, 1, 1);
        for (i = 0; i < g->count; i++) {
            if ((int)(g->handle[i] >> 24) == 0x13) {
                ActorInfo* a = (ActorInfo*)fn_800A3990(g->handle[i]);

                switch (g->team[i]) {
                case 0:
                    a->c8->f0C = GameEvent(-1, c0);
                    break;
                case 1:
                    a->c8->f0C = GameEvent(-1, bc);
                    break;
                case 2:
                    a->c8->f0C = GameEvent(-1, c4);
                    break;
                case 3:
                    a->c8->f0C = GameEvent(-1, c8);
                    break;
                }
            }
        }
    }
}

// 0x8023E334: reset the rules state.
void RulesInit() {
    int i;

    lbl_804D5480 = 1;
    memset(&lbl_804A28A0, 0, 0x50);
    lbl_804A28A0.phase = 0;
    lbl_804A28A0.fade = 3000.0f;
    lbl_804A28A0.timeLeft = 1000.0f * (float)lbl_803BE310.timeLimit;
    for (i = 0; i < 8; i++) {
        gRulesSlotA[i] = 0;
    }
}

// 0x8023E3D8: end the match and clear the per-player state.
void RulesEnd(Game* g) {
    int i;
    int k;

    lbl_804A28A0.phase = 0;
    lbl_804A28A0.fade = 3000.0f;
    lbl_804A28A0.timeLeft = 1000.0f * (float)lbl_803BE310.timeLimit;
    fn_800F8ED0();
    fn_800B969C();
    for (i = 0; i < g->count2; i++) {
        StatSet(0xE2D6A9C0, 1, i, 0.0f);
    }
    for (u32 j = 0; (int)j < fn_800A3854(); j++) {
        fn_800FC764((j & 0xFFFFFF) | 0x13000000, 0);
    }
    for (i = 0; i < g->count; i++) {
        u32 h;

        StatSet(0x7BFB940D, 0, i, 0.0f);
        StatSet(0xE2D6A9C0, 0, i, 0.0f);
        h = g->handle[i];
        if ((int)(h >> 24) != 0x13) {
            int a = ActorGet(h & 0xFFFFFF);

            fn_800FC764(g->handle[i], 0);
            fn_8010FE64(a, 0x2D3432C);
            fn_8010FE38(a, 1);
        } else {
            int m[4];

            m[1] = 1;
            SendMsg(h, 0xC00, m);
        }
        SendVar(g->handle[i], 0x0C343772, g->ids[i]);
    }
    for (i = lbl_804A28A0.count - 1; i >= 0; i--) {
        int m[4];

        m[1] = 0;
        SendMsg(lbl_804A28A0.list[i], 0xC00, m);
        for (k = i; k < lbl_804A28A0.count; k++) {
            lbl_804A28A0.list[k] = lbl_804A28A0.list[k + 1];
        }
        lbl_804A28A0.count--;
    }
    SendVar(0x4B000000, 0xF90653CA, g->count2);
    for (i = 0; i < 8; i++) {
        gRulesSlotA[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        if (gRulesSlotC[i] == 1) {
            gRulesSlotC[i] = 0;
        }
        if (gRulesSlotB[i] == 1) {
            gRulesSlotB[i] = 0;
        }
        if (gRulesSlotD[i] == 1) {
            gRulesSlotD[i] = 0;
        }
        gRulesShownScore[i] = 0;
        gRulesScoreB[i] = 0;
    }
    if (lbl_804D5488 == 1) {
        lbl_804D5488 = 0;
    }
    if (lbl_804D548C == 1) {
        lbl_804D548C = 0;
    }
    if (lbl_804D5484 == 1) {
        lbl_804D5484 = 0;
    }
    lbl_804D5490 = 0;
    lbl_804D5494 = 0;
    Fn80140778();
}
