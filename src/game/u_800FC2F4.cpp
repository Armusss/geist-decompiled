// u_800FC2F4.cpp (0x800FC2F4-0x800FDDE4): the minigame engine: rules, scratch, streaks, player teams and bots, colour names.
// Split from the old u_800F73C8 (0x800F73C8-0x800FDDE4). Names are descriptive guesses; matched against retail
// unless noted.
// Boundary evidence (split 2026-11-22): own .sdata2 0x804D74F0-0x804D7500 (0x4330 double, 15.0), .sdata
// 0x804D2D88-0x804D2D9C, the minigame state .data 0x8039E730/0x8039E748 and the name tables 0x8039E8A8-0x8039EA28,
// .bss 0x8045D9B0, .rodata 0x80345410 (memory-check / colour strings).


#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

// From a shared header: names of the ghost actions (the table itself is unused here; its strings open the
// unit's .rodata pool at 0x80345410, as in u_800FDDE4 at 0x80345680).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Difficulty names (unused here; retail pool 0x80345457, right after the action names, before "MAINMENU").
static const char* sDifficultyNames[] = {
    "Easy", "Normal", "Hard", "xXxtreme",
};

struct StreamNode;
struct EffectKind;
struct EffectInst;
struct Emitter;
struct Vector;
struct CamObj;
struct Shake;
struct GameType;
struct Minigame;

// Functions called from other units under their placeholder names.
extern "C" float fn_800F7920(u32 row, u32 key);
extern "C" int fn_800F7994(u32 row, u32 key);
extern "C" void fn_800F7A90(u32 row);
extern "C" int fn_800F7AF0(u32 emitter, u32 row);
extern "C" int fn_800F7C64(u32 emitter, int row);
extern "C" int fn_800F7D28(u32 emitter, u32 row);
extern "C" int fn_800F80DC(u32 handle);
extern "C" int fn_800F8130(u32 handle, int i);
extern "C" int fn_800F81EC(u32 handle);
extern "C" int fn_800F825C(u32 handle, u32 row, int n);
extern "C" void fn_800F86A0(u32 handle);
extern "C" u32 fn_800F8A30(int user);
extern "C" u32 fn_800F8AF4(u32 row);
extern "C" void fn_800F8ED0(void);
extern "C" void fn_800F9468(int on);
extern "C" int fn_800F94C8(u32 handle);
extern "C" void fn_800F94F8(u32 handle, short v);
extern "C" void fn_800F9578(u32 handle, int v);
extern "C" float fn_800F95E4(u32 handle);
extern "C" int fn_800F9614(u32 handle);
extern "C" void fn_800F96E0(u32 handle);
extern "C" u32 fn_800F9724(int owner, int id);
extern "C" u32 fn_800FC3B8(int id);
extern "C" int fn_800FC764(u32 who, int arg);
extern "C" char* fn_800FD334(int i);
extern "C" int fn_800FD3DC(void);
extern "C" int fn_800FD3EC(void);
extern "C" char* fn_800FD3FC(int i);
extern "C" char* fn_800FD424(int i);
extern "C" const char* fn_800FD44C(int c);
extern "C" const char* fn_800FD5C4(int c);
extern "C" int fn_800FD6EC(int i);
extern "C" void fn_800FD924(int arg);
extern "C" void fn_800FD998(void);
extern "C" void fn_800FDA10(void);
extern "C" void fn_800FDA90(void);
extern "C" void fn_800FDC48(void);
extern "C" void fn_800FDC78(void);

extern "C" void fn_80026660(int msg, void* fn, int arg);
extern "C" int SendMsg(int to, int msg, void* data);

static inline void SetVarInt(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

static inline int GetVarInt(int target, u32 hash) {
    QueryMsg m;
    *(int*)&m.result = 0;
    m.hash = hash;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    return *(int*)&m.result;
}

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// ---- minigame engine / player teams ------------------------------------------------------

struct GameType {
    const char* name;       // 0x00
    void (*init)(void* mg);     // 0x04
    void (*reset)(void* mg);    // 0x08
    void (*term)(void* mg);     // 0x0C
    void (*update)(void* mg);   // 0x10
    void (*draw)(void* mg, int arg);    // 0x14
    u8 pad18[4];
    void (*restart)(void* mg);  // 0x1C
};

struct Minigame {
    int type;               // 0x00 (0x8039E748)
    int unk04;
    int unk08;              // 0x08
    u32 flags;              // 0x0C
    int unk10;              // 0x10
    int unk14;              // 0x14
    int unk18;              // 0x18
    int count;              // 0x1C: number of players
    int bots;               // 0x20
    int handle[8];          // 0x24
    char name[8][16];       // 0x44
    int unkC4;              // 0xC4
    int team[8];            // 0xC8
    u8 padE8[0x12C - 0xE8];
    u32 flags12C;           // 0x12C
    u32 flags130;           // 0x130
    int state;              // 0x134
    u8 pad138[0x160 - 0x138];
};

extern Minigame lbl_8039E748;              // gMinigame
extern GameType* lbl_8039E730[6];         // gGameTypes
extern char gTeamColors[9][16];         // 0x803E9938
extern char gTeamColors2[9][16];        // 0x803E98A8
extern char lbl_8045D9B0[0x40];         // gTeamNameBuf

extern "C" {
int fn_802A1FA0(void);
int strlen(const char* s);
char* strncpy(char* d, const char* s, u32 n);
int strncmp(const char* a, const char* b, u32 n);
int sprintf(char* s, const char* fmt, ...);
void fn_800872BC(int level, const char* format, ...);
int fn_80142E94(void);
int fn_800B705C(void);
int fn_80153B9C(int id);                                    // 0x80153B9C
void fn_80140984(void);
void fn_801289D0(GameType* t);
void HudRefreshSlots(void* hud);                            // 0x800FE518
void fn_800094D8(int a, int b);
void fn_802A1D0C(void);
void fn_802D1D7C(int a);
void fn_8027D3E4(float f);
void fn_8014C858(void);
}
void BotEngineInit(void);
void BotEngineShutdown(void);
const char* StrFindKeySkip(u32 key);                        // 0x80086364
void StatSet(int a, int b, int c, float v);                 // 0x80120AC0
int Rand(void);                                             // 0x8000DDD0
void* PlayerGetPossessor(int i);                            // 0x80049888
void EmitterSetMode(int m);                                 // 0x800D8BD4
int ActorCount(void);                                       // 0x80049930

extern int lbl_804D2D88;      // gMinigameLevel
extern int lbl_804D2D90;      // gStatThreshold
extern int lbl_804D2D94;            // gStatMid
extern int lbl_804D2D98;           // gStatHigh
extern double gStatBias;        // 0x804D74F0
extern float lbl_804D74F8;     // gMinigameZoom

extern "C" int fn_800FDDE4(u32 handle, int msg, int* data);   // message handler of the next unit
int MinigameMsgB(u32 handle, int msg, int* data);

// Stores/returns the minigame's scratch word.
void MinigameSetScratch(int v) {
    *(int*)((char*)&lbl_8039E748 + 8) = v;
}

int MinigameGetScratch(void) {
    return *(int*)((char*)&lbl_8039E748 + 8);
}

// Sets rule flag `id` (0..0x13 bits, 0x14.. dedicated words).
void MinigameSetRule(int id, int on) {
    switch (id) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
        if (on != 0) {
            lbl_8039E748.flags |= 1 << id;
        } else {
            lbl_8039E748.flags &= ~(1 << id);
        }
        break;
    case 21:
        lbl_8039E748.unk10 = on;
        break;
    case 22:
        lbl_8039E748.unk14 = on;
        break;
    case 23:
        lbl_8039E748.unk18 = on;
        break;
    }
}

// Rules 0-20 are bits of the flag word (one case range: CW lowers it as a compare, not a jump table).
u32 fn_800FC3B8(int id) {
    switch (id) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20:
        return lbl_8039E748.flags & 1 << id;
    case 21:
        return lbl_8039E748.unk10;
    case 22:
        return lbl_8039E748.unk14;
    case 23:
        return lbl_8039E748.unk18;
    }
    return 0;
}

// Loads the rule words from `p` (4 words).
void MinigameLoadRules(int* p) {
    if (p == NULL) {
        return;
    }
    lbl_8039E748.flags = p[0];
    lbl_8039E748.unk10 = p[1];
    lbl_8039E748.unk14 = p[2];
    lbl_8039E748.unk18 = p[3];
}

// Saves the rule words to `p` (4 words).
void MinigameSaveRules(int* p) {
    if (p == NULL) {
        return;
    }
    p[0] = lbl_8039E748.flags;
    p[1] = lbl_8039E748.unk10;
    p[2] = lbl_8039E748.unk14;
    p[3] = lbl_8039E748.unk18;
}

// Picks the game type from the name of the running level file.
int SysCheckMemory(void) {
    char name[0x401];
    char* path = (char*)fn_802A1FA0();
    int len = strlen(path);
    int slash = -1;
    int i;
    int start;
    int dot;
    int n;
    for (i = 0; i < len; i++) {
        if (path[i] == '\\' || path[i] == '/') {
            slash = i;
        }
    }
    start = slash + 1;
    dot = len;
    for (i = start; i < len; i++) {
        if (path[i] == '.') {
            dot = i;
            break;
        }
    }
    n = dot - slash - 1;
    strncpy(name, path + slash + 1, n);
    name[dot - slash - 1] = 0;
    for (i = 0; i < n; i++) {
        unsigned char c = name[i];
        name[i] = (c == 0xFF) ? 0xFF : __upper_map[c];
    }
    if (strncmp(name, "MAINMENU", 8) == 0) {
        fn_800872BC(0x40000, "Minigame : GameType FEAR_MAIN_MENU");
        return 4;
    }
    if (strncmp(name, "CREDITS", 7) == 0) {
        fn_800872BC(0x40000, "Minigame : GameType FEAR_CREDITS");
        return 5;
    }
    if (strncmp(name, "HUNT_", 5) == 0) {
        fn_800872BC(0x40000, "Minigame : GameType FEAR_HUNT");
        return 3;
    }
    if (strncmp(name, "EVAC_", 5) == 0) {
        fn_800872BC(0x40000, "Minigame : GameType FEAR_HUNT (evac detected)");
        return 3;
    }
    {
        int mode = fn_80142E94();
        if (mode == 2) {
            fn_800872BC(0x40000, "Default Minigame : GameType FEAR_STORY_MODE");
        } else {
            if (mode < 2) {
                if (mode == 0) {
                    fn_800872BC(0x40000, "Minigame : GameType FEAR_DM");
                    return 2;
                }
                if (mode >= 0) {
                    fn_800872BC(0x40000, "Minigame : GameType FEAR_CTH");
                    return 1;
                }
            } else if (mode == 4) {
                fn_800872BC(0x40000, "Default Minigame : GameType FEAR_STORY_MODE");
                return 0;
            }
            fn_800872BC(0x40000, "Minigame : GameType FEAR_STORY_MODE");
        }
    }
    return 0;
}

static inline int PlayerSlotOf(int handle) {
    int i;
    do {
        for (i = 0; i < lbl_8039E748.count; i++) {
            if (lbl_8039E748.handle[i] == handle) {
                return i;
            }
        }
    } while ((int)((u32)handle >> 24) == 0x13 && (handle = fn_80153B9C(handle), (int)((u32)handle >> 24) == 2) &&
             *(int*)((char*)PlayerGetPossessor(handle) + 0x2740) == 0);
    return -1;
}

void MinigameStreakUp(u32 handle);
void MinigameStreakDown(u32 handle);

extern "C" {
int fn_802A1D04(void);
u32 fn_800B8B64(int a, int b, int c, void* fn, int d);
u32 fn_800B8D68(u32 a, u32 b, int c);
void fn_8009F190(void* out, void* in);
void VecSwapXY2(void* a, void* b);                                  // 0x8016D18C
}
int HuntBotPickable(u32 who);                                       // 0x80142864
int MinigameIsArenaMap(void);

// Finds a target or spawn point for actor `who` and links the two (variable 0x7C18FE9E on
// both, spawn command 0xC07).  Returns 1 when one was found.
int fn_800FC764(u32 who, int arg) {
    u32 found = 0xFFFFFFFF;
    u32 pick;
    if (who == 0xFFFFFFFF) {
        return 0;
    }
    MinigameStreakDown(who);
    if (fn_802A1D04() == 3) {
        if (HuntBotPickable(who) != 0) {
            int msg[2];
            msg[0] = 1;
            msg[1] = 8;
            SendMsg(who, 0x40D, msg);
            return 1;
        }
        if (who != 0xFFFFFFFF) {
            int m[4];
            m[1] = arg;
            m[2] = 0x4B000000;
            m[3] = 0x6C345908;
            if (SendMsg(who, 0xC14, m) == 0) {
                return 0;
            }
        } else {
            return 0;
        }
    } else {
        if (who != 0xFFFFFFFF) {
            int m[4];
            m[1] = arg;
            m[2] = 0x4B000000;
            m[3] = 0x6C345908;
            if (SendMsg(who, 0xC14, m) == 0) {
                return 0;
            }
        } else {
            return 0;
        }
    }
    if (who >> 24 == 2 || who >> 24 == 0x13) {
        int mode = fn_802A1D04();
        if (mode == 1 || mode == 2) {
            int slot = PlayerSlotOf(who);
            int team;
            if (slot < 0 || lbl_8039E748.count <= slot) {
                team = -1;
            } else {
                team = lbl_8039E748.team[slot];
            }
            if (team < 8 && team >= 0) {
                found = fn_800B8B64(0, 0, 1, (void*)MinigameIsArenaMap, 0);
            }
        } else if (fn_802A1D04() == 3) {
            int info[8];
            SendMsg(who, 0x400, info);
            if ((info[6] & 2) == 0) {
                found = fn_800B8D68(0, 0x612B26A, 1);
            } else {
                found = fn_800B8D68(0, 0xBAA51EE3, 1);
            }
        }
    }
    pick = found;
    if (found == 0xFFFFFFFF) {
        int holder = GetVarInt(who, 0x7C18FE9E);
        int ok = 1;
        if (ok) {
            int back = GetVarInt(holder, 0x7C18FE9E);
            int mode = GetVarInt(holder, 0x040EFE5F);
            if (back == (int)who) {
                pick = holder;
            } else if (mode == 0) {
                int alt = GetVarInt(holder, 0x03D3B158);
                pick = found;
                if (alt != 0) {
                    pick = fn_800B8D68(0, alt, 1);
                }
            } else {
                pick = fn_800B8D68(mode, 0, 1);
            }
        }
    }
    if (pick == 0xFFFFFFFF) {
        return 0;
    }
    {
        char info[0x44];
        char mtx[0x24];
        float v[3];
        int msg[4];
        SendMsg(pick, 0x402, info);
        msg[3] = 3;
        fn_8009F190(v, mtx);
        VecSwapXY2(v, v);
        SendMsg(who, 0xC07, msg);
        SetVarInt(who, 0x7C18FE9E, pick);
        SetVarInt(pick, 0x7C18FE9E, who);
        SetVarInt(pick, 0x33032FA9, 1);
        MinigameStreakUp(who);
        return 1;
    }
}

// Is the current level one of the four deathmatch-style maps?
int MinigameIsArenaMap(void) {
    switch (fn_800B705C()) {
    case 0xD5B0588:
    case -0x5B49449E:
    case -0x5D3DBB55:
    case 0x5BE2B379:
        return 1;
    }
    return 0;
}

// Awards a "kill streak" step to the player `handle` when the match counters allow it.
void MinigameStreakUp(u32 handle) {
    if (handle >> 24 == 0x13) {
        if (PlayerSlotOf(handle) == -1) {
            int streak = GetVarInt(0x4B000000, 0x82A1DD29);
            if (streak < 3) {
                int enabled = GetVarInt(0x4B000000, 0xD199C84A);
                if (enabled != 0) {
                    int level = 0;
                    int r = Rand();
                    int q = r / 100 + (r >> 31);
                    if (r + (q - (q >> 31)) * -100 < lbl_804D2D90) {
                        int roll;
                        r = Rand();
                        q = r / 100 + (r >> 31);
                        roll = r + (q - (q >> 31)) * -100;
                        if (lbl_804D2D98 < roll) {
                            level = 9;
                        } else if (lbl_804D2D94 < roll) {
                            level = 6;
                        } else {
                            level = 3;
                        }
                        SetVarInt(handle, 0x82A1DD29, level);
                        SetVarInt(0x4B000000, 0x82A1DD29, streak + 1);
                    }
                    StatSet(0x7BFB940D, 3, handle & 0xFFFFFF, (float)level);
                }
            }
        }
    }
}

// Takes back one streak step from the player `handle`.
void MinigameStreakDown(u32 handle) {
    if (handle >> 24 == 0x13) {
        if (PlayerSlotOf(handle) == -1) {
            int streak = GetVarInt(0x4B000000, 0x82A1DD29);
            if (streak != 0) {
                int enabled = GetVarInt(0x4B000000, 0xD199C84A);
                if (enabled != 0) {
                    int mine = GetVarInt(handle, 0x82A1DD29);
                    if (mine != 0) {
                        SetVarInt(0x4B000000, 0x82A1DD29, streak - 1);
                    }
                }
            }
        }
    }
}

// Name string for player slot `i`.
char* fn_800FD334(int i) {
    sprintf(lbl_8045D9B0, "%s", lbl_8039E748.name[i]);
    return lbl_8045D9B0;
}

u32 MinigameFlagB(int i) {
    u32 v = lbl_8039E748.flags130 & 4 << i;
    return (-v | v) >> 31;
}

u32 MinigameFlagA(int i) {
    u32 v = lbl_8039E748.flags12C & 4 << i;
    return (-v | v) >> 31;
}

int fn_800FD3DC(void) {
    return lbl_8039E748.unkC4;
}

int fn_800FD3EC(void) {
    return lbl_8039E748.count;
}

char* fn_800FD3FC(int i) {
    if (i < 0 || i >= 8) {
        i = 8;
    }
    return gTeamColors[i];
}

char* fn_800FD424(int i) {
    if (i < 0 || i >= 8) {
        i = 8;
    }
    return gTeamColors2[i];
}

// English name of player colour `c`.
const char* fn_800FD44C(int c) {
    switch (c) {
    case 2:
        return "Green";
    case 3:
        return "Yellow";
    case 1:
        return "Red";
    case 0:
        return "Blue";
    case 4:
        return "Brown";
    case 5:
        return "Orange";
    case 6:
        return "Purple";
    case 7:
        return "Pink";
    default:
        return "INVALID";
    }
}

// Localised name of player colour `c` (the first four come from the string table).
const char* ColorNameLocal(int c) {
    const char* r;
    switch (c) {
    case 2:
        r = StrFindKeySkip(0xBFFCEB35);
        break;
    case 3:
        r = StrFindKeySkip(0x5DA3CE62);
        break;
    case 1:
        r = StrFindKeySkip(0xBAAC3D43);
        break;
    case 0:
        r = StrFindKeySkip(0x9AD441C8);
        break;
    case 4:
        r = "Brown";
        break;
    case 5:
        r = "Orange";
        break;
    case 6:
        r = "Purple";
        break;
    case 7:
        r = "Pink";
        break;
    default:
        r = "INVALID";
    }
    return r;
}

// Localised team name for colour `c`.
const char* fn_800FD5C4(int c) {
    const char* r;
    switch (c) {
    case 2:
        r = StrFindKeySkip(0x4030C127);
        break;
    case 3:
        r = StrFindKeySkip(0xE329D21A);
        break;
    case 1:
        r = StrFindKeySkip(0xA02887D9);
        break;
    case 0:
        r = StrFindKeySkip(0x4F578E74);
        break;
    case 4:
        r = "Brown Team";
        break;
    case 5:
        r = "Orange Team";
        break;
    case 6:
        r = "Purple Team";
        break;
    case 7:
        r = "Pink Team";
        break;
    default:
        r = "INVALID";
    }
    return r;
}

// Team of player slot `i` (-1 when out of range).
int PlayerTeam(int i) {
    if (i >= 0 && i < lbl_8039E748.count) {
        return lbl_8039E748.team[i];
    }
    return -1;
}

void MinigameSetTeam(int i, int team) {
    if (i < 0) {
        return;
    }
    if (i >= lbl_8039E748.count) {
        return;
    }
    lbl_8039E748.team[i] = team;
}

// Handle of player slot `i` (-1 when out of range).
int fn_800FD6EC(int i) {
    if (i >= 0 && i < lbl_8039E748.count) {
        return lbl_8039E748.handle[i];
    }
    return -1;
}

// Finds the slot of player `handle`; remaps a possessed host to its possessor.
int HandleToPlayer(int handle) {
    int i;
    for (;;) {
        for (i = 0; i < lbl_8039E748.count; i++) {
            if (lbl_8039E748.handle[i] == handle) {
                return i;
            }
        }
        if ((int)((u32)handle >> 24) == 0x13) {
            int h = fn_80153B9C(handle);
            if ((int)((u32)h >> 24) == 2 && *(int*)((char*)PlayerGetPossessor(h) + 0x2740) == 0) {
                handle = h;
                continue;
            }
        }
        return -1;
    }
}

// Removes the (non-local) player `handle` from the player list.
void MinigameRemovePlayer(int handle) {
    int i;
    int slot = -1;

    for (i = 0; i < lbl_8039E748.count; i++) {
        if (lbl_8039E748.handle[i] == handle) {
            slot = i;
            break;
        }
    }
    if (slot != -1 && slot >= ActorCount()) {
        lbl_8039E748.count--;
        lbl_8039E748.handle[slot] = -1;
    }
}

// Adds a bot player with handle `handle`; returns its slot (-1 when full).
int MinigameAddBot(int handle) {
    int slot;
    const char* fmt;
    if (lbl_8039E748.count >= 8) {
        return -1;
    }
    slot = lbl_8039E748.bots + ActorCount();
    lbl_8039E748.bots++;
    lbl_8039E748.handle[slot] = handle;
    fmt = StrFindKeySkip(0x32405BBF);
    sprintf(lbl_8039E748.name[slot], fmt, (slot - ActorCount()) + 1);
    return slot;
}

// Calls the current game type's update hook while the engine is running.
void fn_800FD924(int arg) {
    if (lbl_8039E748.state == 1 && lbl_8039E748.type >= 0 &&
        lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) &&
        lbl_8039E730[lbl_8039E748.type] != NULL && lbl_8039E730[lbl_8039E748.type]->draw != NULL) {
        lbl_8039E730[lbl_8039E748.type]->draw(&lbl_8039E748, arg);
    }
}

void fn_800FD998(void) {
    switch (lbl_8039E748.state) {
    case 1:
        if (lbl_8039E748.type >= 0 && lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) &&
            lbl_8039E730[lbl_8039E748.type] != NULL && lbl_8039E730[lbl_8039E748.type]->update != NULL) {
            lbl_8039E730[lbl_8039E748.type]->update(&lbl_8039E748);
        }
        break;
    case 0:
        break;
    }
}

// Shuts the minigame engine down.
void fn_800FDA10(void) {
    fn_800872BC(0x40000, "Minigame : Terminating minigame engine");
    if (lbl_8039E748.type >= 0 && lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) &&
        lbl_8039E730[lbl_8039E748.type] != NULL && lbl_8039E730[lbl_8039E748.type]->term != NULL) {
        lbl_8039E730[lbl_8039E748.type]->term(&lbl_8039E748);
    }
    BotEngineShutdown();
    fn_80140984();
}

// Restarts the current game: rebuilds the player list and runs the type's reset / restart hooks.
void fn_800FDA90(void) {
    int n;
    int i;
    lbl_8039E748.state = 1;
    fn_801289D0(lbl_8039E730[lbl_8039E748.type]);
    n = ActorCount();
    lbl_8039E748.count = lbl_8039E748.bots + n;
    for (i = 0; i < n; i++) {
        lbl_8039E748.handle[i] = (i & 0xFFFFFF) | 0x2000000;
        SetVarInt(lbl_8039E748.handle[i], 0x99E99508, i);
        sprintf(lbl_8039E748.name[i], StrFindKeySkip(0x1B149A29), i + 1);
    }
    HudRefreshSlots(&lbl_8039E748);
    if (lbl_8039E748.type >= 0 && lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) && lbl_8039E730[lbl_8039E748.type] != NULL &&
        lbl_8039E730[lbl_8039E748.type]->reset != NULL) {
        lbl_8039E730[lbl_8039E748.type]->reset(&lbl_8039E748);
    }
    fn_800872BC(0x40000, "Minigame : Reseting current game");
    if (lbl_8039E748.type >= 0 && lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) && lbl_8039E730[lbl_8039E748.type] != NULL &&
        lbl_8039E730[lbl_8039E748.type]->restart != NULL) {
        lbl_8039E730[lbl_8039E748.type]->restart(&lbl_8039E748);
    }
}

void fn_800FDC48(void) {
    if (lbl_8039E748.type == 4) {
        fn_8014C858();
    }
}

// Starts the minigame engine: registers the message handlers and picks the game type.
void fn_800FDC78(void) {
    fn_800872BC(0x40000, "Minigame : Minigame engine intializing");
    BotEngineInit();
    fn_80026660(0x4B, (void*)fn_800FDDE4, 0);
    fn_80026660(0x52, (void*)MinigameMsgB, 0);
    fn_800094D8(0xB, lbl_804D2D88);
    lbl_8039E748.state = 2;
    lbl_8039E748.bots = 0;
    lbl_8039E748.count = 0;
    lbl_8039E748.type = SysCheckMemory();
    fn_802A1D0C();
    if (lbl_8039E748.type >= 0 && lbl_8039E748.type < sizeof(lbl_8039E730) / sizeof(lbl_8039E730[0]) &&
        lbl_8039E730[lbl_8039E748.type] != NULL && lbl_8039E730[lbl_8039E748.type]->init != NULL) {
        lbl_8039E730[lbl_8039E748.type]->init(&lbl_8039E748);
    }
    fn_802D1D7C(1);
    fn_8027D3E4(lbl_804D74F8);
    if (lbl_8039E748.type == 0) {
        EmitterSetMode(0);
    } else {
        EmitterSetMode(1);
    }
}

// Message handler (type 0x52): message 0x1002 with flag 1 tells the HUD to refresh.
// The 0x5600 screen request (16 bytes, as in Credits.cpp).
struct ScreenMsg {
    int unk0;
    const char* name;
    int unk8;
    int unkC;
};

int MinigameMsgB(u32 handle, int msg, int* data) {
    ScreenMsg m;
    switch (msg) {
    case 0x1002:
        switch (data[1]) {
        case 1:
            m.unk0 = 0;
            m.name = 0;
            SendMsg(0x38000000, 0x5600, &m);
            break;
        case 0:
            break;
        }
        break;
    }
    return 0;
}
