// u_801289D0.cpp (0x801289D0-0x80128EC8): the FearAIBot bot engine (start/shutdown/init/message handler).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split from u_80127D80): own .rodata pool 0x80345AB8 (the "FearAIBot : ..." strings,
// no ghost action header), .data 0x8039F788-0x8039F7C8 (engine state + hash table), .sdata2 0x804D78C0 (0.0f and
// its own int-to-float double).

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    int i;
    u32 h;
    if (s == 0) {
        h = 0;
    } else {
        h = 0;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// Description handed to the bot spawner (descriptive guess).
struct BotSpawn {
    u32 hash;        // 0x00
    int a;           // 0x04
    int b;           // 0x08
    int unkC[3];     // 0x0C
    float pos[3];    // 0x18
    u8 matrix[0x10]; // 0x24
};

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4
extern "C" void fn_800872BC(int flags, const char* fmt, ...);        // debug log

// Bot engine state (shared .bss block at 0x8039F788).
struct BotEngine {
    int maxBots;     // 0x00
    int count;       // 0x04
    int slot[7];     // 0x08
    int unk24;       // 0x24
};
extern BotEngine lbl_8039F788;
extern int lbl_8039F7AC[7]; // bot spawn-point list handed to fn_800B93DC (own .data object, 0x1C bytes)

inline void QueryGet(int* out, int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
}

// Same body as BotQuerySet in u_80127D80; retail inlines it here, so this unit has its own copy.
inline int QuerySet(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    return SendMsg(target, 0x41D, &m);
}

// Animation set of a character type (three words used here).
struct AiAnimSet {
    u8 pad00[0x14];
    int a14;         // 0x14
    int a18;         // 0x18
    int a1C;         // 0x1C
};

// The actor a character is currently targeting / carried by.
struct AiTarget {
    u8 pad00[0x38];
    u32 handle;      // 0x38: type in the top byte
    u8 pad3C[0x270 - 0x3C];
    u8 conditions[4]; // 0x270
};

// Current / next state of a character (a Player-style state record).
struct AiStateRec {
    int cur;         // 0x00
    int next;        // 0x04
    int unk8;        // 0x08
    int unkC;        // 0x0C
};

// Enemy character actor (descriptive guess; only the fields used in this file).
struct Actor {
    u8 pad00[0x24];
    int px;          // 0x24
    int py;          // 0x28
    int pz;          // 0x2C
    u8 pad30[0x38 - 0x30];
    int handle;      // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;       // 0x50
    u8 pad54[0x58 - 0x54];
    int model;       // 0x58
    u8 pad5C[0x78 - 0x5C];
    int hold;        // 0x78
    int unk7C;       // 0x7C
    u8 pad80[0x8C - 0x80];
    void* cb8C;      // 0x8C
    u8 pad90[0x98 - 0x90];
    int anim98;      // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int animFlagA4;  // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int animC4;      // 0xC4
    u8 padC8[0xE4 - 0xC8];
    void* cbE4;      // 0xE4
    u8 padE8[0xF0 - 0xE8];
    int animF0;      // 0xF0
    u8 padF4[0xFC - 0xF4];
    int animFlagFC;  // 0xFC
    u8 pad100[0x11C - 0x100];
    int anim11C;     // 0x11C
    u8 pad120[0x2F4 - 0x120];
    u8 sub2F4[0x20]; // 0x2F4
    int unk314;      // 0x314
    int unk318;      // 0x318
    u8 pad31C[4];
    u32 flags320;    // 0x320
    u8 pad324[4];
    int unk328;      // 0x328
    u8 pad32C[0x38C - 0x32C];
    float f38C;      // 0x38C
    float f390;      // 0x390
    float f394;      // 0x394
    float f398;      // 0x398
    u8 pad39C[0x638 - 0x39C];
    int unk638;      // 0x638
    u8 pad63C[0x678 - 0x63C];
    u32 flags678;    // 0x678
    u8 pad67C[0x73C - 0x67C];
    int variant;     // 0x73C
    u8 pad740[0x7A4 - 0x740];
    AiStateRec state;   // 0x7A4
    u32 flags7B4;    // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int unk7D0;      // 0x7D0
    int unk7D4;      // 0x7D4
    float unk7D8;    // 0x7D8
    u8 pad7DC[0x14FC - 0x7DC];
    float unk14FC;   // 0x14FC
    u8 pad1500[0x1D04 - 0x1500];
    u8 unk1D04[0x26B0 - 0x1D04];
    int unk26B0;     // 0x26B0
    u8 pad26B4[0x26C4 - 0x26B4];
    AiAnimSet* set[7]; // 0x26C4
    u8 sub26E0[4];   // 0x26E0
    Actor* host;   // 0x26E4
    AiTarget* target; // 0x26E8
    u8 pad26EC[0x279C - 0x26EC];
    int unk279C;     // 0x279C
};

extern "C" int fn_800B93DC(int* list, int a, int* out, int b, int c);
extern "C" int fn_800A2DE8(void* desc, int a, int b, int c);
extern "C" void fn_800A3990(int id);
extern "C" void fn_800A31A0();
extern "C" void fn_8016D6A8(void* m);
int MinigameAddBot();
void MinigameRemovePlayer(int id);

// Rule (b) candidate, needs a Lead/user decision: retail keeps the string pointer below h/i, which GC/1.3.2 only
// produces when the block-form StrHash is inlined through another inline (docs/regalloc.md "StrHash pointer/index swap").
inline u32 NameHash(const char* name) { return StrHash(name); }

void BotEngineStart(const char** names) {
    fn_800872BC(0x40000, "FearAIBot : Starting up bots");
    int bot;
    for (int n = 0; n < lbl_8039F788.maxBots; n++) {
        BotSpawn spawn;
        int target;
        Actor* found[8];
        u32 h = NameHash(names[0]);
        if (lbl_8039F788.count != 7) {
            spawn.b = 0;
            spawn.a = 0;
            spawn.hash = h;
            spawn.pos[0] = 0.0f;
            spawn.pos[1] = 0.0f;
            spawn.pos[2] = 0.0f;
            fn_8016D6A8(spawn.matrix);
            int r = fn_800B93DC(lbl_8039F7AC, 7, &target, 1, 1);
            if (r > 0 && target != -1 && SendMsg(target, 0x400, found) != 0) {
                spawn.pos[0] = (float)found[0]->px;
                spawn.pos[1] = (float)found[0]->py;
                spawn.pos[2] = (float)found[0]->pz;
            }
            bot = fn_800A2DE8(&spawn, 0, 0, 0);
            if (bot != -1) {
                if (MinigameAddBot() == -1) {
                    fn_800A3990(bot);
                    fn_800A31A0();
                } else {
                    lbl_8039F788.slot[lbl_8039F788.count++] = bot;
                    int tag;
                    QueryGet(&tag, 0x4B000000, 0xC343772);
                    QuerySet(bot, 0xC343772, tag);
                }
            }
        }
    }
}

void BotEngineShutdown() {
    fn_800872BC(0x40000, "FearAIBot : Terminating bots");
    while (lbl_8039F788.count > 0) {
        fn_800872BC(0x40000, "FearAIBot : Removing last bot");
        if (lbl_8039F788.count == 0) {
            fn_800872BC(0x40000, "FearAIBot : No more bots to remove!!");
        } else {
            int id;
            int* slot = &lbl_8039F788.slot[lbl_8039F788.count - 1];
            id = *slot;
            MinigameRemovePlayer(id);
            fn_800A3990(id);
            fn_800A31A0();
            lbl_8039F788.count--;
            *slot = -1;
        }
    }
}

void BotEngineInit() {
    fn_800872BC(0x40000, "FearAIBot : Initializing bot engine");
    lbl_8039F788.count = 0;
    lbl_8039F788.slot[0] = -1;
    lbl_8039F788.slot[1] = -1;
    lbl_8039F788.slot[2] = -1;
    lbl_8039F788.slot[3] = -1;
    lbl_8039F788.slot[4] = -1;
    lbl_8039F788.slot[5] = -1;
    lbl_8039F788.slot[6] = -1;
}

int BotEngineMsg(int self, int msg, void* data) {
    int* d = (int*)data;
    switch (msg) {
    case 0x41E:
        switch (d[1]) {
        case -0x21E2AACA:
            d[3] = lbl_8039F788.count;
            return 1;
        case -0x6B56663: {
            int i = d[3];
            if (i >= 0 && i < lbl_8039F788.count) {
                d[3] = lbl_8039F788.slot[i];
            } else {
                d[3] = -1;
            }
            return 1;
        }
        }
        return 0;
    case 0x41D:
        switch (d[1]) {
        case -0x21E2AACA:
            lbl_8039F788.maxBots = d[3];
            return 1;
        }
        return 0;
    }
    return 0;
}
