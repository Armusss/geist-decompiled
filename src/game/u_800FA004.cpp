// u_800FA004.cpp (0x800FA004-0x800FC2F4): the team base actors (coloured spawn pads).
// Split from the old u_800F73C8 (0x800F73C8-0x800FDDE4). Names are descriptive guesses; matched against retail
// unless noted.
// Boundary evidence (split 2026-11-22): own .sdata2 0x804D74A0-0x804D74F0 (0.0f, 0x4330 double at 0x804D74B0, -1.0f),
// .sbss 0x804D4BA0-0x804D4BD8, .sdata 0x804D2D78-0x804D2D88, .data 0x8039CF68 / 0x8039CFE8 / 0x8039E6E8 / 0x8039E70C
// and .rodata 0x80345388. The minigame file after it has its own 0x4330 double (0x804D74F0).


#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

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
extern "C" int fn_800FC3B8(int id);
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

extern "C" int SendMsg(int to, int msg, void* data);

static inline int SetVarInt(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    return SendMsg(target, 0x41D, &m);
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

// ---- team base actors (coloured spawn pads) ---------------------------------------------

// One bone pose of the pad's model (0x1C bytes).
struct TeamPose {
    Quat rot;               // 0x00
    Vec3 pos;               // 0x10
};

// Settings of one spray emitter of a team pad (0xEC bytes; only the fields set here are named).
struct TeamEmitterDesc {
    Vec3 pos;               // 0x00
    Quat rot;               // 0x0C
    int unk1C;              // 0x1C
    u8 pad20[4];
    float unk24;            // 0x24
    int unk28;              // 0x28
    int texture;            // 0x2C
    u8 unk30;               // 0x30
    u8 pad31[0x6C - 0x31];
    float size;             // 0x6C
    float height;           // 0x70
    float unk74;            // 0x74
    float unk78;            // 0x78
    int count;              // 0x7C
    float unk80;            // 0x80
    u8 pad84[4];
    int unk88;              // 0x88
    u8 pad8C[4];
    float life;             // 0x90
    float unk94;            // 0x94
    int unk98;              // 0x98
    int unk9C;              // 0x9C
    int unkA0;              // 0xA0
    int unkA4;              // 0xA4
    int unkA8;              // 0xA8
    float unkAC;            // 0xAC
    float unkB0;            // 0xB0
    float unkB4;            // 0xB4
    float alpha;            // 0xB8
    float unkBC;            // 0xBC
    float unkC0;            // 0xC0
    float unkC4;            // 0xC4
    float unkC8;            // 0xC8
    u8 color[4];            // 0xCC
    u8 padD0[4];
    int unkD4;              // 0xD4
    int unkD8;              // 0xD8
    u8 padDC[0xEC - 0xDC];
};

struct TeamBaseData {
    float timer;            // 0x00: time until the next colour roll
    int team;               // 0x04: current team colour (-1 = neutral)
    int owner;              // 0x08
    int slot[6];            // 0x0C ids of the emitters attached
    TeamEmitterDesc emitter[6];  // 0x24
    int active;             // 0x5AC
    float cooldown;         // 0x5B0
};

// The placement descriptor of a team pad (only the fields read here).
struct TeamBaseDesc {
    int* hash;              // 0x00: placement name hash
    u8 pad04[0x94 - 0x04];
    int anim94;             // 0x94: -1 none
};

// Payload of message 0xC04.
struct TeamAnimMsg {
    int pad0;
    int anim;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
};

struct TeamBase {
    u8 pad00[0x38];
    int handle;             // 0x38
    u8 pad3C[0x84 - 0x3C];
    TeamBaseDesc* desc;     // 0x84
    u8 pad88[4];
    int id;                 // 0x8C
    int model;              // 0x90
    u8 pad94[0x9C - 0x94];
    int bone;               // 0x9C (the model's bone poses)
    u8 padA0[4];
    TeamBaseData* data;     // 0xA4
    u8 padA8[0x110 - 0xA8];
    int anim110;            // 0x110
};

int AssetFind(u32 a, u32 b);
int Rand(void);
extern int gTeamNode0;     // 0x804D4BA0: model node of the team colours
extern int gTeamNode1;     // 0x804D4BA4: model node of the team colours
extern int gTeamNode2;     // 0x804D4BA8: model node of the team colours
extern int gTeamNode3;     // 0x804D4BAC: model node of the team colours
extern int gTeamNode4;     // 0x804D4BB0: model node of the team colours
extern int gTeamNode5;     // 0x804D4BB4: model node of the team colours
extern int gTeamNode6;     // 0x804D4BB8: model node of the team colours
extern int gTeamNode7;     // 0x804D4BBC: model node of the team colours
extern int lbl_804D4BC4;    // gTeamBaseAllowed
extern int lbl_804D4BC8;     // gTeamBaseRandom
extern int lbl_804D2D80;         // gTeamRollMs
extern float lbl_804D74A0;         // gTeamZero
extern float lbl_804D74A4;    // gTeamRollScale: (1000.0)
extern double gTeamColorScale;  // 0x804D74A8 (255.0)
extern float lbl_804D74B8;         // gTeamNone: (-1.0)
extern char lbl_80345388[16];  // gTeamDefaultColor
extern char lbl_8039CF68[];       // gTeamNames: (name table, "PH_Blue", ...)
extern TeamBaseData lbl_8039CFE8[4];  // gTeamSplineBase
extern u32 lbl_804D2D7C;      // gTeamSplineLen
extern "C" {
int SplineAssetResolve(char* names, int n, int i);                  // 0x80101FC8
void SplineBitClearSpan(void* a, void* b, int c, void* d);          // 0x801020B4
void SplineClearNameHashes(char* names, int n);                     // 0x80101F3C
void fn_800913EC(float dt, int a, void* out);
int ModelAnimate(int model, int bone, int a);                       // 0x8003AA9C
void AnimApply(int a, int b, int c, int d);                         // 0x8008F630
void ModelSetMatrix(int model, void* m, int bone);                  // 0x8003A66C
int ActorDefaultMsg(int a, int msg, void* data);                    // 0x800E4C64
void fn_80037EC0(int model, int node, int a, int r, int g, int b, int al);
void fn_800FB630(TeamBase* a);
int fn_800FBE88(TeamBase* a, int* m);
int fn_80019F88(int* m, TeamBase* a);
void ActorUpdate(float dt, void* a);
}
void ModelNodeSetup(int model, int node, int a, int b);
void* SplineSlotAlloc(void* base, int len, u32* d, int n);         // 0x801020E0
int ActorInitBase(Actor* a);
extern "C" {
void* memset(void* dst, int c, unsigned long n);
int fn_80090EA4(int handle, int model);
}
void EmitterDestroy(int id);                                        // 0x800D3694

// Hides the team colour nodes and clears the spline slots when the pad is destroyed.
void TeamBaseDestroy(TeamBase* a) {
    TeamBaseData* d = a->data;
    int i;
    if (d->active == 1) {
        for (i = 0; i < 6; i++) {
            EmitterDestroy(d->slot[i]);
            d->slot[i] = -1;
        }
        ModelNodeSetup(a->model, gTeamNode0, 0, 1);
        ModelNodeSetup(a->model, gTeamNode1, 0, 1);
        ModelNodeSetup(a->model, gTeamNode2, 0, 1);
        ModelNodeSetup(a->model, gTeamNode3, 0, 1);
        ModelNodeSetup(a->model, gTeamNode4, 0, 1);
        ModelNodeSetup(a->model, gTeamNode5, 0, 1);
        ModelNodeSetup(a->model, gTeamNode6, 0, 1);
        ModelNodeSetup(a->model, gTeamNode7, 0, 1);
        for (i = 0; i < 8; i++) {
            if (i == d->team) {
                ModelNodeSetup(a->model, SplineAssetResolve(lbl_8039CF68, 8, i), 1, 1);
            }
        }
    }
    SplineBitClearSpan(a->data, lbl_8039CFE8, 0x5B4, &lbl_804D2D7C);
    SplineClearNameHashes(lbl_8039CF68, 8);
}

// Sets the team colour of a pad: lights the two colour nodes with the team's colour (the neutral colour when
// the minigame has no team rule) and remembers the team.
static inline void TeamBaseSetTeam(TeamBase* a, int team) {
    TeamBaseData* d = a->data;
    float* c;

    if (team >= 0 && fn_800FC3B8(10) != 0) {
        c = (float*)fn_800FD3FC(team);
    } else {
        team = -1;
        c = (float*)lbl_80345388;
    }
    fn_80037EC0(a->model, AssetFind(0xD9044CBB, 0x10B6E46B), 1, (int)(float)(255.0 * c[0]) & 0xFF, (int)(float)(255.0 * c[1]) & 0xFF, (int)(float)(255.0 * c[2]) & 0xFF, (int)(float)(255.0 * c[3]) & 0xFF);
    fn_80037EC0(a->model, AssetFind(0xD9044CBB, 0xFF1A2296), 1, (int)(float)(255.0 * c[0]) & 0xFF, (int)(float)(255.0 * c[1]) & 0xFF, (int)(float)(255.0 * c[2]) & 0xFF, (int)(float)(255.0 * c[3]) & 0xFF);
    d->team = team;
}

// Per-frame update of a team pad: follows its bone, shows the active colour, and rolls a new
// colour when the timer runs out.
void TeamBaseUpdate(float dt, TeamBase* a) {
    TeamBaseData* d = a->data;
    int allowed = GetVarInt(0x4B000000, 0xF90653CA);
    int mask = GetVarInt(0x4B000000, 0x67FFEA96);
    char matBuf[0x34];
    float anim[3];
    int boneAnim;
    fn_800913EC(dt, 0, matBuf);
    boneAnim = ModelAnimate(a->model, a->bone, 1);
    ((float*)(&a->bone))[0] = ((float*)(&a->bone))[0];
    AnimApply(0, a->bone, boneAnim, a->id);
    if (d->active == 1) {
        int i;
        ModelNodeSetup(a->model, gTeamNode4, 1, 1);
        ModelNodeSetup(a->model, gTeamNode5, 1, 1);
        ModelNodeSetup(a->model, gTeamNode6, 1, 1);
        ModelNodeSetup(a->model, gTeamNode7, 1, 1);
        d->cooldown -= dt;
        if (d->cooldown <= lbl_804D74A0) {
            for (i = 0; i < 6; i++) {
                EmitterDestroy(d->slot[i]);
                d->slot[i] = -1;
            }
            ModelNodeSetup(a->model, gTeamNode0, 0, 1);
            ModelNodeSetup(a->model, gTeamNode1, 0, 1);
            ModelNodeSetup(a->model, gTeamNode2, 0, 1);
            ModelNodeSetup(a->model, gTeamNode3, 0, 1);
            ModelNodeSetup(a->model, gTeamNode4, 0, 1);
            ModelNodeSetup(a->model, gTeamNode5, 0, 1);
            ModelNodeSetup(a->model, gTeamNode6, 0, 1);
            ModelNodeSetup(a->model, gTeamNode7, 0, 1);
            for (i = 0; i < 8; i++) {
                if (i == d->team) {
                    ModelNodeSetup(a->model, SplineAssetResolve(lbl_8039CF68, 8, i), 1, 1);
                }
            }
            d->active = 0;
            d->owner = 0;
        }
    }
    if (lbl_804D4BC4 != 0 && d->owner == 0 && d->active == 0) {
        d->timer -= dt;
        if (d->timer <= lbl_804D74A0) {
            d->timer = lbl_804D74A4 * (float)lbl_804D2D80;
            if (lbl_804D4BC8 == 0) {
                do {
                    d->team = (d->team + 1) & 7;
                } while ((mask & 4 << d->team) == 0);
            } else {
                int r = Rand();
                d->team = r % mask;
            }
            if (fn_800FC3B8(10) == 0) {
                d->team = -1;
            } else {
                int reply[8];

                TeamBaseSetTeam(a, d->team);
                SendMsg(a->id, 0x41A, reply);
                if (reply[1] != -1) {
                    SetVarInt(reply[1], 0x9BD4EF06, d->team);
                }
            }
        }
    }
    ActorUpdate(dt, a);
}

// Message handler of a team pad: answers the team queries (0x41E) and the colour flags (0x400).
int TeamBaseMsg(int self, int msg, int* m) {
    TeamBase* a = (TeamBase*)m[0];
    if (msg == 0x41E) {
        int key = m[1];
        if (key == 0x5C8F66F9) {
            m[3] = 0x1AF27550;
            return 1;
        }
        if (key == -0x642B10FA) {
            m[3] = a->data->team;
            return 1;
        }
        if (key == 0x5ED5BF20) {
            switch (a->data->team) {
            case 0: m[3] = 0x188FEED7; break;
            case 1: m[3] = -0x1E62EE0; break;
            case 2: m[3] = 0x704EDEE; break;
            case 3: m[3] = 0x5FDBBEFD; break;
            case 4: m[3] = 0x891A39B; break;
            case 5: m[3] = -0x5E6FFE7D; break;
            case 6: m[3] = -0x3BE2174B; break;
            case 7: m[3] = -0x6B6410C5; break;
            default: m[3] = 0x74C335AA; break;
            }
            return 1;
        }
        return 0;
    }
    if (msg < 0x41E) {
        if (msg == 0x400) {
            TeamBaseData* d = a->data;
            ActorDefaultMsg(a->handle, 0x400, m);
            m[6] = 2;
            switch (d->team) {
            case 0: m[6] |= 4; break;
            case 1: m[6] |= 8; break;
            case 2: m[6] |= 0x10; break;
            case 3: m[6] |= 0x20; break;
            case 4: m[6] |= 0x40; break;
            case 5: m[6] |= 0x80; break;
            case 6: m[6] |= 0x100; break;
            case 7: m[6] |= 0x200; break;
            default: m[6] |= 0x200; break;
            }
            return 1;
        }
        if (msg < 0x400) {
            if (msg == 4) {
                return 0;
            }
        } else if (msg > 0x41C) {
            return fn_800FBE88(a, m);
        }
    } else {
        if (msg == 0xC14) {
            if (m[3] == 0x44A2E959) {
                int reply[4];
                reply[1] = a->id;
                reply[2] = m[1];
                reply[3] = 0x7C3F4E3E;
                return SendMsg(0x4B000000, 0xC14, reply);
            }
            if (m[3] == -0x14611E68) {
                a->data->owner = m[1];
                return 1;
            }
            return 0;
        }
        if (msg < 0xC14 && msg == 0xC00) {
            int reply[4];
            if (m[1] == 1) {
                reply[1] = a->id;
                reply[2] = 0x2840341C;
                reply[0] = 1;
                SendMsg(0x53000000, 0xC14, reply);
            } else {
                reply[1] = a->id;
                reply[2] = 0xEB4A0875;
                reply[0] = 1;
                SendMsg(0x53000000, 0xC14, reply);
            }
            return ActorDefaultMsg(a->handle, 0xC00, m);
        }
    }
    return ActorDefaultMsg(self, msg, m);
}

// Event sent to the minigame and to the HUD (message 0xC14).
struct TeamEvent {
    int unk0;               // 0x00
    int kind;               // 0x04
    int id;                 // 0x08
    u32 hash;               // 0x0C
};

// Sends a pad event. Inline: retail repeats the block, each time with a payload of its own.
static inline void TeamSendEvent(int to, int kind, int id, u32 hash) {
    TeamEvent e;
    e.id = id;
    e.hash = hash;
    e.kind = kind;
    SendMsg(to, 0xC14, &e);
}

// Creates a team pad: allocates its data, hides the colour nodes, picks the team colour from
// the placement name and announces itself to the minigame.
int TeamBaseCreate(TeamBase* a) {
    static int sInit = (int)0.0f;               // 0x804D4BCC
    TeamBaseData* d;
    int hash;
    if (sInit == 0) {
        SetVarInt(0x4B000000, 0xE90B5145, 1);
        SetVarInt(0x4B000000, 0x78F28F77, 0);
        SetVarInt(0x4B000000, 0xF0FB92DF, 7);
        sInit = 1;
    }
    if (ActorInitBase((Actor*)a) == 0) {
        return 0;
    }
    d = (TeamBaseData*)SplineSlotAlloc(lbl_8039CFE8, 0x5B4, &lbl_804D2D7C, 4);
    if (d == NULL) {
        return 0;
    }
    d->timer = -1.0f;
    a->data = d;
    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, 0x8295241), 0, 1);
    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, 0x8CA6B9AA), 0, 1);
    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, 0xC9F6A49B), 0, 1);
    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, 0xFD49E9DC), 0, 1);
    hash = *a->desc->hash;
    switch (hash) {
    case 0x2D9BAFB7:
        TeamBaseSetTeam(a, 2);
        break;
    case 0xC1D3654:
        TeamBaseSetTeam(a, 3);
        break;
    case 0x19D87129:
        TeamBaseSetTeam(a, 1);
        break;
    case 0x74A54FEE:
        TeamBaseSetTeam(a, 0);
        break;
    }
    fn_800FB630(a);
    d->active = 0;
    TeamSendEvent(0x4B000000, 0x1AF27550, a->id, 0x901EEFA2);
    TeamSendEvent(0x53000000, 1, a->id, 0x2840341C);
    return 1;
}

extern float lbl_804D74BC;     // gTeamActiveMs: (3000.0)
extern float lbl_804D74C0;    // gTeamAnimSpeed: (1.0)
extern int lbl_804D4BC0;         // gTeamAnimId
extern "C" {
void fn_80090390(int a, int b);
void fn_80090B74(float f, int a, int b, int c, int d);
int EmitterCreate(void* desc);                                      // 0x800D3D88
}

// Switches the pad on: lights the node of the current team colour and creates the six
// emitters that spray it.
void TeamBaseActivate(TeamBase* a) {
    TeamBaseData* d = a->data;
    int i;
    int team;
    char* e;
    for (i = 0; i < 8; i++) {
        if (i == d->team) {
            ModelNodeSetup(a->model, SplineAssetResolve(lbl_8039CF68, 8, i), 0, 1);
        }
    }
    team = d->team;
    if (team == 2) {
        ModelNodeSetup(a->model, gTeamNode2, 1, 1);
        ModelNodeSetup(a->model, gTeamNode6, 1, 1);
    } else if (team < 2) {
        if (team == 0) {
            ModelNodeSetup(a->model, gTeamNode0, 1, 1);
            ModelNodeSetup(a->model, gTeamNode4, 1, 1);
        } else if (team >= 0) {
            ModelNodeSetup(a->model, gTeamNode1, 1, 1);
            ModelNodeSetup(a->model, gTeamNode5, 1, 1);
        } else {
            ModelNodeSetup(a->model, gTeamNode3, 1, 1);
            ModelNodeSetup(a->model, gTeamNode7, 1, 1);
        }
    } else {
        ModelNodeSetup(a->model, gTeamNode3, 1, 1);
        ModelNodeSetup(a->model, gTeamNode7, 1, 1);
    }
    d->cooldown = lbl_804D74BC;
    fn_80090390(*(int*)((char*)a + 0x110), 0);
    fn_80090B74(lbl_804D74C0, *(int*)((char*)a + 0x110), 0, lbl_804D4BC0, 0);
    e = (char*)d;
    for (i = 0; i < 6; i++) {
        switch (d->team) {
        case 2:
            e[0xF0] = 0x31;
            e[0xF1] = (char)0xE2;
            e[0xF2] = 0x49;
            break;
        case 0:
            e[0xF0] = 0x33;
            e[0xF1] = 0x36;
            e[0xF2] = (char)0xE2;
            break;
        case 1:
            e[0xF0] = (char)0xD5;
            e[0xF1] = 0x22;
            e[0xF2] = 0x23;
            break;
        case 3:
            e[0xF0] = (char)0xF0;
            e[0xF1] = (char)0xF3;
            e[0xF2] = 0x5F;
            break;
        }
        d->slot[i] = EmitterCreate(e + 0x24);
        e += 0xEC;
    }
}

// Fills one spray emitter from a bone pose of the pad's model.
extern int lbl_804D2D78;
static inline void TeamEmitterSetup(TeamEmitterDesc* e, const TeamPose* pose, int count, float size, float height,
                                    float life, float alpha) {
    e->unk94 = 0.0f;
    e->color[0] = 0xA9;
    e->color[1] = 0xC1;
    e->color[2] = 0xFF;
    e->color[3] = 0xFF;
    e->unk98 = 1;
    e->count = count;
    e->unkA8 = 0;
    e->unkA4 = 0;
    e->unk88 = 0;
    e->unkA0 = 0;
    e->unk9C = 0;
    e->size = size;
    e->unkD8 = -1;
    e->unkD4 = -1;
    e->life = life;
    e->unk28 = 1;
    e->texture = lbl_804D2D78;
    e->unk30 = 0xFF;
    e->unkBC = 0.0f;
    e->unkC4 = 0.0f;
    e->unkC0 = 0.0f;
    e->unkC8 = 0.0f;
    e->rot.x = pose->rot.x;
    e->rot.y = pose->rot.y;
    e->rot.z = pose->rot.z;
    e->rot.w = pose->rot.w;
    e->pos.x = pose->pos.x;
    e->pos.y = pose->pos.y;
    e->pos.z = pose->pos.z;
    e->unk24 = -1.0f;
    e->unk80 = 4.0f;
    e->unkAC = 0.0f;
    e->unkB4 = 0.0f;
    e->unkB0 = 0.0f;
    e->alpha = alpha;
    e->unk78 = 10.0f;
    e->unk1C = 1;
    e->unk74 = 1.935f;
    e->height = height;
}

// 0x800FB630: sets up the pad's six spray emitters on their model nodes and hides the team colour nodes.
extern "C" void fn_800FB630(TeamBase* a) {
    TeamBaseData* d = a->data;
    TeamPose poses[6];
    int ids[6];
    u8* nodes;
    int i;

    lbl_804D2D78 = AssetFind(0xF2E2BEB8, 0xC4F263C6);
    if (a->anim110 == -1) {
        a->anim110 = fn_80090EA4(a->handle, a->model);
    }
    nodes = (u8*)ModelAnimate(a->model, 0, 0);
    ids[0] = AssetFind(0xF1754BF2, 0xD0716E95);
    ids[1] = AssetFind(0xF1754BF2, 0xD0716E96);
    ids[2] = AssetFind(0xF1754BF2, 0xD0716E97);
    ids[3] = AssetFind(0xF1754BF2, 0xD0716E98);
    ids[4] = AssetFind(0xF1754BF2, 0xD0716E99);
    ids[5] = AssetFind(0xF1754BF2, 0xD0716E9A);
    for (i = 0; i < 6; i++) {
        if (ids[i] >= 0 && nodes[ids[i]] != 0xFF) {
            poses[i] = ((TeamPose*)a->bone)[nodes[ids[i]]];
        } else {
            poses[i].rot.x = 0.0f;
            poses[i].rot.y = 0.0f;
            poses[i].rot.z = 0.0f;
            poses[i].rot.w = 1.0f;
            poses[i].pos.x = 0.0f;
            poses[i].pos.y = 0.0f;
            poses[i].pos.z = 0.0f;
        }
    }
    memset(d->emitter, 0, sizeof(d->emitter));
    TeamEmitterSetup(&d->emitter[0], &poses[0], 100, 102.485f, 107.365f, 1.33333f, 1.0f);
    TeamEmitterSetup(&d->emitter[1], &poses[1], 10, 17.4224f, 24.4577f, 0.4f, 0.3f);
    TeamEmitterSetup(&d->emitter[2], &poses[2], 10, 17.4224f, 24.4577f, 0.4f, 0.3f);
    TeamEmitterSetup(&d->emitter[3], &poses[3], 10, 17.4224f, 24.4577f, 0.4f, 0.3f);
    TeamEmitterSetup(&d->emitter[4], &poses[4], 10, 17.4224f, 24.4577f, 0.4f, 0.3f);
    TeamEmitterSetup(&d->emitter[5], &poses[5], 10, 17.4224f, 24.4577f, 0.4f, 0.3f);
    lbl_804D4BC0 = a->desc->anim94;
    if (lbl_804D4BC0 != -1) {
        TeamAnimMsg msg;
        msg.anim = lbl_804D4BC0;
        msg.unk8 = 0;
        msg.unkC = 0;
        msg.unk10 = 0x1000;
        msg.unk14 = 0;
        msg.unk18 = 0;
        SendMsg(a->id, 0xC04, &msg);
    }
    gTeamNode0 = AssetFind(0xD9044CBB, 0xE2AFE3CC);
    gTeamNode1 = AssetFind(0xD9044CBB, 0x0F924ABF);
    gTeamNode2 = AssetFind(0xD9044CBB, 0x739589B1);
    gTeamNode3 = AssetFind(0xD9044CBB, 0x1D1EFF66);
    gTeamNode4 = AssetFind(0xD9044CBB, 0xDAAF90EA);
    gTeamNode5 = AssetFind(0xD9044CBB, 0xDAAF90FA);
    gTeamNode6 = AssetFind(0xD9044CBB, 0xDAAF90EF);
    gTeamNode7 = AssetFind(0xD9044CBB, 0xDAAF9101);
    ModelNodeSetup(a->model, gTeamNode0, 0, 1);
    ModelNodeSetup(a->model, gTeamNode1, 0, 1);
    ModelNodeSetup(a->model, gTeamNode2, 0, 1);
    ModelNodeSetup(a->model, gTeamNode3, 0, 1);
    ModelNodeSetup(a->model, gTeamNode4, 1, 1);
    ModelNodeSetup(a->model, gTeamNode5, 1, 1);
    ModelNodeSetup(a->model, gTeamNode6, 1, 1);
    ModelNodeSetup(a->model, gTeamNode7, 1, 1);
}

// Message handler for the team pads' variable messages: the colour of the pad (0x9BD4EF06), the minigame's
// settings (allowed, random, roll time), a forwarded team message and the pad's on/off toggle.
extern "C" int fn_800FBE88(TeamBase* a, int* m) {
    if (fn_80019F88(m, a) != 0) {
        return 1;
    }
    switch (m[1]) {
    case 0x9BD4EF06: {
        TeamBaseSetTeam(a, m[3]);
        return 1;
    }
    case 0xE90B5145:
        lbl_804D4BC4 = m[3];
        return 1;
    case 0x78F28F77:
        lbl_804D4BC8 = m[3];
        return 1;
    case 0xF0FB92DF: {
        float t;

        lbl_804D2D80 = m[3];
        t = lbl_804D74A4 * (float)lbl_804D2D80;
        lbl_8039CFE8[0].timer = t;
        lbl_8039CFE8[1].timer = t;
        lbl_8039CFE8[2].timer = t;
        lbl_8039CFE8[3].timer = t;
        return 1;
    }
    case 0xE982E1E0: {
        int reply[2];

        SendMsg(a->id, 0x41A, reply);
        if (reply[1] != -1) {
            return SetVarInt(reply[1], 0xE982E1E0, m[3]);
        }
        break;
    }
    case 0x372C8784: {
        int i;
        TeamBaseData* d = a->data;

        if (d->active != 1) {
            d->active = 1;
            TeamBaseActivate(a);
        } else {
            for (i = 0; i < 6; i++) {
                EmitterDestroy(d->slot[i]);
                d->slot[i] = -1;
            }
            ModelNodeSetup(a->model, gTeamNode0, 0, 1);
            ModelNodeSetup(a->model, gTeamNode1, 0, 1);
            ModelNodeSetup(a->model, gTeamNode2, 0, 1);
            ModelNodeSetup(a->model, gTeamNode3, 0, 1);
            ModelNodeSetup(a->model, gTeamNode4, 0, 1);
            ModelNodeSetup(a->model, gTeamNode5, 0, 1);
            ModelNodeSetup(a->model, gTeamNode6, 0, 1);
            ModelNodeSetup(a->model, gTeamNode7, 0, 1);
            for (i = 0; i < 8; i++) {
                if (i == d->team) {
                    ModelNodeSetup(a->model, SplineAssetResolve(lbl_8039CF68, 8, i), 1, 1);
                }
            }
            TeamBaseActivate(a);
        }
        break;
    }
    }
    return 0;
}
