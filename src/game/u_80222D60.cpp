// u_80222D60.cpp: rivet puzzle actor and camera tunables
// (0x80222D60-0x80225E34; the player state callbacks 0x80225E34-0x80226DE8 moved to u_80225E34.cpp, whose
// host table 0x803BCA60 lists them; the unit was u_80222C08 until its first 0x158 bytes moved to the Bees unit).
// The huge 0x80222D60 is not drafted.  Then the rivet actor
// (state, messages, variable set, create / init / destroy), the camera tunables (the table at
// 0x8049EE68 with its message setter and per-frame ramp update).
// Boundary evidence (start 0x80222D60): 0x80222C08-0x80222D60 is the BeeBase deleting destructor and
// the element helpers of the Bees list classes, referenced only from the Bees vtables 0x803BC9B4 /
// 0x803BC9D4 (u_80221100.cpp); this file's .sdata2 pool starts at 0x804D95E0 with its own 0.0f (the
// Bees pool 0x804D9530-0x804D95E0 starts with 0.0f too).
// Names are descriptive guesses; unmatched against retail so far.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

// From a shared header: names of the ghost actions (unused here). They open this file's string pool
// at 0x80349BA4, followed by "Rivet Panel", which nothing in the DOL references.
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};
static const char* sRivetPanelName[] = {"Rivet Panel"};

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

float sqrtf(float x);
extern "C" {
int SendMsg(int to, int msg, void* data);
void* memset(void* p, int c, u32 n);
void* VAlloc(int size);
void VFree(void* p);
int fn_80019F88(void* m, void* actor);
void fn_802A2078(float f);
void fn_802A2054(float f);
void fn_802A209C(int mode);
int fn_80049940(void);
void PlayerSetValue4(void* p, int v);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int v);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSelectCollisionUpdate(void* p, float dt);
void fn_800769A0(void* p, float dt);
int fn_800A384C(void* o);
int fn_800A1BC8(int a, int b, int c, int d, int e);
void fn_80155A84(void* a, void* b, int c);
int fn_80175EFC(void);
void fn_80050EB0(void* p);
void fn_80227594(void);
void fn_802272D4(void* p);
void fn_80226E78(void* p);
void fn_80212730(int id);
void MarkLookupEntryFlag(int id);
int OwnerGetInfo(u32 id);
void fn_8009F63C(void* m, int a);
void fn_8009F44C(void* out, void* m, void* in);
void fn_80038474(int model, int node, int a, int b);
}
struct Actor;
int PlayerInHost(Actor* player);
int ActorDefaultMsg(Actor* a, int msg, void* data, int arg);
int ActorInitBase(Actor* a);
void PlayerSetHeldSlotMode(void* p, int v);
void PlayerResetGunTimer(void* p);
void ModelNodeSetup(int model, int node, int a, int b);
int ModelFindBone(int model, int bone);
int AssetFind(u32 a, u32 b);
int ActorPlayAnim(int handle, u32 hash, int arg);
void* ActorGet(int i);

int HasCondition(void* conds, int bit);

// Variable query: the reply word is the first word of the string.
inline int QueryVar(int target, u32 hash) {
    QueryMsg m;
    *(int*)&m.result = 0;
    m.hash = hash;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    return *(int*)&m.result;
}

// ---- rivet puzzle actor ------------------------------------------------------------------

// Rivet state (Actor + 0xA4, 0xF8 bytes).
struct RivetData {
    int placed[9];          // 0x00 required order of the rivet ids
    int count;              // 0x24
    int cursor;             // 0x28: index into `placed` being asked for
    int have[9];            // 0x2C per slot: bone exists
    float glow[9];          // 0x50 glow fade timers
    int mode;               // 0x74: selected rivet
    int result;             // 0x78: tick interval
    int state;              // 0x7C
    int unk80;              // 0x80: free-play flag
    float timer;            // 0x84
    int unk88;              // 0x88: player id
    PlaceF start;           // 0x8C: start placement
    PlaceF target;          // 0xBC: target placement
    float duration;         // 0xEC
    float elapsed;          // 0xF0
    int outcome;            // 0xF4
};

struct RivetActor {
    u8 pad00[0x38];
    int handle;             // 0x38
    u8 pad3C[0x88 - 0x3C];
    int unk88;              // 0x88
    u8 pad8C[4];

    int model;              // 0x90
    u8 pad94[0xA4 - 0x94];
    RivetData* data;        // 0xA4
};


extern int lbl_804D5400;      // gRivetBusyFlag
extern "C" {
void fn_8006811C(void* p, u32 hash);
int fn_800498D0(void* p);
void C_QUATSlerp(float* a, float* b, float* out, float t);
void fn_80037EC0(int model, int node, int a, int r, int g, int b, int al);
int FxStart(int a, int b, int c);
int fn_8001F0DC(void* a, int* pos, u32 mask, int b, int c, int d, int* out, int e);
void fn_8016D440(float* out, float* v);
}
void LinkInfoInit(void* m);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void MtxSetEuler(Mtx34* m, const Vec3* rot);
void MtxGetEuler(Vec3* rot, const Mtx34* m);
void BoneGetMatrix(Mtx34* m, void* bone);
void BoneSetMatrix(void* outQuat, Mtx34* m);
void PlacementToMatrix(Mtx34* m, const PlaceF* place);
void ActorUpdate(Actor* a, float dt);
int TimerAdd(int id, float (*func)(void*), void* user, float delay);
void PlayerSetHeldSlotMode(void* p, int v);
void PlayerResetGunTimer(void* p);
void* PlayerGetPossessor(int i);
int PadPressed(int pad, int kind, int button);
void ModelNodeSetup(int model, int node, int a, int b);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
int ActorPlayAnim(int handle, u32 hash, int arg);
float RivetPlayerBusy(void* player);
int RivetSelect(RivetData* d, RivetActor* a);

// Shows rivet node `i` hidden/lit-up setup used when a round ends.
static inline void RivetNodesReset(RivetData* d, RivetActor* a) {
    float zero = 0.0f;
    int i;
    for (i = 0; i < 9; i++) {
        int node = AssetFind(0xD9044CBB, i + 0x732D446F);
        if (node >= 0) {
            fn_80037EC0(a->model, node, 1, 0xFF, 0xFF, 0xFF, 0xFF);
            ModelNodeSetup(a->model, node, 0, 0);
        }
        d->glow[i] = zero;
    }
}

// Releases the controlled player after a round: sets its hold mode and schedules the busy flag.
static inline void RivetReleasePlayer(char* pl) {
    PlayerSetHeldSlotMode(pl, 9);
    fn_8006811C(pl, 0x1F309F82);
    TimerAdd(0, RivetPlayerBusy, pl, 1000.0f);
}

// Retail's "bge; b; fmr" on the ease ratio: a two-value inline.
static inline float RivetMin(float a, float b) {
    return a < b ? a : b;
}

// Eases the controlled player toward the target pose; returns 0 when finished.
static inline int RivetEasePlayer(RivetData* d, float dt) {
    float dur = d->duration;
    if (d->elapsed == dur) {
        return 0;
    } else {
        float t = d->elapsed + dt;
        char* pl;
        if (t < dur) {
            dur = t;
        }
        d->elapsed = dur;
        pl = (char*)PlayerGetPossessor(d->unk88);
        if (pl == NULL) {
            return 0;
        }
        {
            float qa[4];
            float qb[4];
            float qc[4];
            float m[12];
            float e[3];
            float k;
            float inv;
            *(float*)(pl + 0x650) = 0.0f;
            *(float*)(pl + 0x654) = 0.0f;
            *(float*)(pl + 0x658) = 0.0f;
            k = RivetMin(d->elapsed / d->duration, 1.0f);
            inv = 1.0f - k;
            BoneSetMatrix(qa, (Mtx34*)&d->start);
            BoneSetMatrix(qb, (Mtx34*)&d->target);
            C_QUATSlerp(qa, qb, qc, k);
            *(float*)(pl + 0x67C) = d->start.pos.x * inv + d->target.pos.x * k;
            *(float*)(pl + 0x680) = d->start.pos.y * inv + d->target.pos.y * k;
            *(float*)(pl + 0x684) = d->start.pos.z * inv + d->target.pos.z * k;
            BoneGetMatrix((Mtx34*)m, qc);
            MtxGetEuler((Vec3*)e, (Mtx34*)m);
            *(float*)(pl + 0x1F0) = e[0];
            *(float*)(pl + 0x690) = e[2];
            MtxSetEuler((Mtx34*)m, (Vec3*)(pl + 0x688));
            m[9] = *(float*)(pl + 0x67C);
            m[10] = *(float*)(pl + 0x680);
            m[11] = *(float*)(pl + 0x684);
            PlacementToMatrix((Mtx34*)pl, (PlaceF*)m);
            return 1;
        }
    }
}

// Starts the pose ease toward rivet `idx` (state 1).
static inline void RivetStartEase(RivetData* d, RivetActor* a, char* pl, int idx, int fromNode,
                                  int toNode) {
    float from[12];
    float to[12];
    QueryMsg q;
    float delta[3];
    int fb[3];
    int hit;
    float fl;
    q.unk8 = 0;
    q.hash = AssetFind(0xF1754BF2, fromNode);
    if (SendMsg(a->handle, 0x411, &q) == 0) {
        LinkInfoInit(from);
    } else {
        ActorGetMatrix((Mtx34*)from, (Actor*)&q);
    }
    q.hash = AssetFind(0xF1754BF2, toNode);
    if (SendMsg(a->handle, 0x411, &q) == 0) {
        LinkInfoInit(to);
    } else {
        ActorGetMatrix((Mtx34*)to, (Actor*)&q);
    }
    fb[0] = (int)to[9];
    fb[1] = (int)to[10];
    fb[2] = (int)to[11];
    fl = (float)fn_8001F0DC(a, fb, 0x80000000, 0, 0, 0, &hit, 0);
    if (hit != 0) {
        to[11] = fl + *(float*)(pl + 0x64C) + (*(float*)(pl + 0x1EC) - (float)*(int*)(pl + 0x2C));
    }
    delta[0] = from[9] - to[9];
    delta[1] = from[10] - to[10];
    delta[2] = from[11] - to[11];
    fn_8016D440(to, delta);
    MtxSetEuler((Mtx34*)&d->target, (Vec3*)to);
    d->target.pos.x = to[9];
    d->target.pos.y = to[10];
    d->target.pos.z = to[11];
    d->duration = 500.0f;
    d->elapsed = 0.0f;
    {
        int i;
        for (i = 0; i < 12; i++) {
            ((float*)&d->start)[i] = *(float*)(pl + 0x1C0 + i * 4);
        }
        d->start.pos.x = (float)*(int*)(pl + 0x24);
        d->start.pos.y = (float)*(int*)(pl + 0x28);
        d->start.pos.z = (float)*(int*)(pl + 0x2C);
    }
    (void)idx;
}

// Main update of the rivet puzzle: drives the round state machine (show the pattern, wait for
// the player's input, judge it) and fades the rivet glows.
void RivetUpdate(float dt, RivetActor* a) {
    RivetData* d = a->data;
    int i;
    if (d != NULL) {
        char* pl;
        switch (d->state) {
        case 1:
            pl = (char*)PlayerGetPossessor(d->unk88);
            if (pl != NULL) {
                fn_8006811C(pl, 0xDD028756);
                PlayerResetGunTimer(pl);
                *(int*)(pl + 0x26D8) = 0;
                if (*(int*)(pl + 0x7D0) == 0) {
                    PlayerSetHeldSlotMode(pl, 2);
                }
            }
            d->timer = 0.0f;
            d->cursor = 0;
            d->state = 2;
            d->outcome = 0;
            if (d->have[4] == 0) {
                int pick = 0;
                if (d->have[0] == 0 && (pick = 1, d->have[1] == 0) && (pick = 2, d->have[2] == 0) &&
                    (pick = 3, d->have[3] == 0) && (pick = 5, d->have[5] == 0) &&
                    (pick = 6, d->have[6] == 0) && (pick = 7, d->have[7] == 0) &&
                    (pick = 8, d->have[8] == 0)) {
                    pick = 9;
                }
                if (pick == 9) {
                    pl = (char*)PlayerGetPossessor(d->unk88);
                    if (pl != NULL) {
                        RivetReleasePlayer(pl);
                    }
                    d->state = 0;
                } else {
                    char* p2 = (char*)PlayerGetPossessor(d->unk88);
                    if (p2 != NULL) {
                        d->mode = pick;
                        RivetStartEase(d, a, p2, pick, 0x429A14B6, pick + 0x144E4B52);
                    }
                }
            } else {
                pl = (char*)PlayerGetPossessor(d->unk88);
                if (pl != NULL) {
                    d->mode = 4;
                    RivetStartEase(d, a, pl, 4, 0x429A14B6, 0x144E4B56);
                }
            }
            break;
        case 2:
            if (!RivetEasePlayer(d, dt)) {
                d->timer = 1300.0f;
                d->state = 0xB;
            }
            break;
        case 3:
            d->timer += dt;
            if ((float)d->result < d->timer) {
                d->timer -= (float)d->result;
                ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[d->cursor] + 0x5EDEF91D), 0, 0);
                ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[d->cursor] - 0x29273EC3), 0, 0);
                d->cursor++;
                if (d->cursor < d->count) {
                    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[d->cursor] + 0x5EDEF91D), 1, 0);
                    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[d->cursor] - 0x29273EC3), 1, 0);
                    FxStart(AssetFind(0x92234D44, 0xF307998F), 0, 0);
                } else {
                    d->timer = 0.0f;
                    d->cursor = 0;
                    d->state = 4;
                }
            }
            break;
        case 4:
            if (d->outcome == -1) {
                d->state = 7;
                break;
            }
            if (d->outcome == 1) {
                d->state = 6;
                break;
            }
            if (!RivetEasePlayer(d, dt)) {
                int handled = 0;
                pl = (char*)PlayerGetPossessor(d->unk88);
                if (pl != NULL) {
                    PlayerResetGunTimer(pl);
                    if (PadPressed(*(int*)(pl + 0x58C), 0, 10) == 1 ||
                        PadPressed(*(int*)(pl + 0x58C), 0, 11) == 1) {
                        int hA = QueryVar(*(int*)(pl + 0x38), 0x2DA8293C);
                        int hB = QueryVar(*(int*)(pl + 0x38), 0xDFF3097A);
                        if (Fn800F7DEC(hA, hB, 0xF829DB93, fn_800498D0(pl), 0) != 0x4A3E183) {
                            d->state = 0xC;
                            d->timer = 0.0f;
                        } else {
                            PlayerSetHeldSlotMode(pl, 8);
                            d->state = 5;
                            handled = 1;
                            d->timer = 600.0f;
                        }
                    }
                }
                if (!handled) {
                    RivetSelect(d, a);
                }
            }
            pl = (char*)PlayerGetPossessor(d->unk88);
            if (pl != NULL && PadPressed(*(int*)(pl + 0x58C), 0, 4) != 0) {
                SendMsg(d->unk88, 0x40C, NULL);
                pl = (char*)PlayerGetPossessor(d->unk88);
                if (pl != NULL) {
                    RivetReleasePlayer(pl);
                }
                if (d->unk80 == 0) {
                    RivetNodesReset(d, a);
                }
                d->state = 0;
            }
            break;
        case 5: {
            float t = d->timer - dt;
            float z = 0.0f;
            if (z < t) {
                z = t;
            }
            d->timer = z;
            if (0.0f == d->timer) {
                if (d->unk80 == 0) {
                    if (d->mode + 0x144E4B52 == d->placed[d->cursor]) {
                        d->glow[d->mode] = 900.0f;
                        d->cursor++;
                        if (d->cursor == d->count) {
                            d->outcome = 1;
                        }
                        ActorPlayAnim(a->handle, 0x4A601EE, a->handle);
                    } else {
                        d->outcome = -1;
                    }
                } else {
                    d->glow[d->mode] = 900.0f;
                    ActorPlayAnim(a->handle, 0x4A601EE, a->handle);
                }
                d->state = 4;
                lbl_804D5400 = 0;
            } else {
                lbl_804D5400 = 1;
            }
            break;
        }
        case 6:
            d->state = 8;
            d->timer = 2000.0f;
            break;
        case 7:
            d->state = 9;
            d->timer = 2000.0f;
            break;
        case 8:
            d->timer -= dt;
            if (d->timer < 0.0f) {
                pl = (char*)PlayerGetPossessor(d->unk88);
                if (pl != NULL) {
                    RivetReleasePlayer(pl);
                }
                d->state = 10;
                ActorPlayAnim(a->handle, 0xBB80CBE3, a->handle);
            }
            break;
        case 9:
            d->timer -= dt;
            if (d->timer < 0.0f) {
                pl = (char*)PlayerGetPossessor(d->unk88);
                if (pl != NULL) {
                    RivetReleasePlayer(pl);
                }
                RivetNodesReset(d, a);
                d->state = 0;
                ActorPlayAnim(a->handle, 0x20CF1E, a->handle);
            }
            break;
        case 10:
            if (d->unk80 != 0) {
                d->state = 0;
            }
            break;
        case 0xB:
            d->timer -= dt;
            if (d->timer < 0.0f) {
                if (d->unk80 == 0) {
                    d->timer = 0.0f;
                    d->state = 3;
                    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[0] + 0x5EDEF91D), 1, 0);
                    ModelNodeSetup(a->model, AssetFind(0xD9044CBB, d->placed[0] - 0x29273EC3), 1, 0);
                    FxStart(AssetFind(0x92234D44, 0xF307998F), 0, 0);
                } else {
                    d->timer = 0.0f;
                    d->cursor = 0;
                    d->state = 4;
                }
            }
            break;
        case 0xC: {
            char* p2 = (char*)PlayerGetPossessor(d->unk88);
            pl = (char*)PlayerGetPossessor(d->unk88);
            if (pl != NULL) {
                RivetReleasePlayer(pl);
            }
            RivetNodesReset(d, a);
            if (p2 != NULL) {
                PlayerSetHeldSlotMode(p2, 0xB);
            }
            d->state = 0;
            ActorPlayAnim(a->handle, 0xA6D68DCD, a->handle);
            break;
        }
        }
    }
    {
        float zero = 0.0f;
        for (i = 0; i < 9; i++) {
            if (zero < d->glow[i]) {
                float v = d->glow[i] - dt;
                float c = zero;
                int node;
                if (zero < v) {
                    c = v;
                }
                node = AssetFind(0xD9044CBB, i + 0x732D446F);
                if (node >= 0) {
                    int lvl;
                    ModelNodeSetup(a->model, node, 1, 0);
                    lvl = (int)(-255.0f * (c / 900.0f));
                    fn_80037EC0(a->model, node, 1, 0xFF, (lvl + 0xFF) & 0xFF, (lvl + 0xFF) & 0xFF, 0xFF);
                }
                d->glow[i] = c;
            }
        }
    }
    ActorUpdate((Actor*)a, dt);
}

// Sets the "busy" flag of a player object (0x26D8) and returns 0.
float RivetPlayerBusy(void* player) {
    *(int*)((char*)player + 0x26D8) = 1;
    return 0.0f;
}

// Clears the rivet state and hides/queries the rivet nodes; returns 1 when the state exists.
// Records which rivet bones the model has.
static inline void RivetFindBones(RivetActor* a) {
    RivetData* d = a->data;
    if (d != NULL) {
        for (int i = 0; i < 9; i++) {
            int bone = ModelFindBone(a->model, AssetFind(0xF1754BF2, i + 0x144E4B52));
            if (bone == -1) {
                d->have[i] = 0;
            } else {
                d->have[i] = 1;
            }
        }
    }
}

static inline int RivetReset(RivetActor* a) {
    RivetData* d = a->data;
    int i;
    if (d != NULL) {
        memset(d, 0, 0xF8);
        d->count = 0;
        d->cursor = 0;
        d->result = 0;
        d->mode = 4;
        d->state = 0;
        d->unk80 = 0;
        d->unk88 = 0;
        d->duration = 0.0f;
        d->elapsed = 0.0f;
        for (i = 0; i < 9; i++) {
            int node = AssetFind(0xD9044CBB, i + 0x732D446F);
            if (node >= 0) {
                ModelNodeSetup(a->model, node, 0, 0);
            }
            node = AssetFind(0xD9044CBB, i - 0x14D8F371);
            if (node >= 0) {
                ModelNodeSetup(a->model, node, 0, 0);
            }
        }
        RivetFindBones(a);
        return 1;
    }
    return 0;
}

static inline void RivetAdd(RivetData* d, int id) {
    int n = d->count;
    int* p = d->placed;
    int found = 0;
    for (; n > 0; n--, p++) {
        if (id == *p) {
            found = 1;
            break;
        }
    }
    if (!found) {
        d->placed[d->count] = id;
        d->count++;
    }
}

inline u32 StrHash(u32 h, const char* s) {
    const char* p;
    if (s == 0) {
        return 0;
    }
    for (p = s; *p != 0; p++) {
        h = h * 31 + (unsigned char)toupper(*s++);
    }
    h = h % 0xFFFFFFFF;
    return h;
}

void TextSetSize(int n);
void TextSetColor(int r, int g, int b, int a);
void TextBegin(void);
void DebugTextPos(int x, int y, int z);
void DebugText(const char* s, ...);

int RivetVarSet(int* m);

// 0x80349B34: rivet positions (relative to the panel)
struct RivetGrid {
    Vec3 pos[9];
};
extern const RivetGrid gRivetPos;
extern double gRivetBias;       // 0x804D9608
extern "C" {
int fn_8001F0DC(void* a, int* pos, u32 mask, int b, int c, int d, int* out, int e);
void fn_8016D440(float* out, float* v);
}
void LinkInfoInit(void* m);
void* PlayerGetPossessor(int i);                                    // 0x80049888
int PadPressed(int pad, int kind, int button);                      // 0x800DC930

// The player actor fields the rivet selection reads.
struct RivetPlayer {
    Placement place;                  // 0x000
    u8 pad030[0x1C0 - 0x30];
    PlaceF view;                      // 0x1C0
    u8 pad1F0[0x254 - 0x1F0];
    u32 controls;                     // 0x254
    u8 pad258[0x58C - 0x258];
    int pad;                          // 0x58C
    u8 pad590[0x64C - 0x590];
    float height;                     // 0x64C
};

// Message 0x411: a node's placement, read back through ActorGetMatrix.
struct RivetNodeMsg {
    int unk0;                         // 0x00
    u32 hash;                         // 0x04
    int unk8;                         // 0x08
    int unkC;                         // 0x0C
    u8 node[0x30];                    // 0x10
};

static inline void RivetNodeMatrix(int handle, u32 node, Mtx34* out) {
    RivetNodeMsg q;
    q.hash = AssetFind(0xF1754BF2, node);
    if (SendMsg(handle, 0x411, &q) == 0) {
        LinkInfoInit(out);
    } else {
        ActorGetMatrix(out, (const Actor*)q.node);
    }
}

// Rivet selection: moves the cursor over the 3x3 rivet grid with the pad, eases the cursor
// model to the chosen rivet and returns 1 when the selection changed.
int RivetSelect(RivetData* d, RivetActor* a) {
    RivetPlayer* pl = (RivetPlayer*)PlayerGetPossessor(d->unk88);
    if (pl != NULL) {
        u32 flip = pl->controls & 1;
        int sel = d->mode;
        int upStick = flip + 6;
        int downStick = flip ? 6 : 7;
        int up = flip ? 1 : 0;
        int down = flip ? 0 : 1;
        int next;
        if ((PadPressed(pl->pad, 0, up) != 0 || PadPressed(pl->pad, 2, upStick) != 0) && sel > 2) {
            sel -= 3;
        }
        if ((PadPressed(pl->pad, 0, down) != 0 || PadPressed(pl->pad, 2, downStick) != 0) && sel < 6) {
            sel += 3;
        }
        if ((PadPressed(pl->pad, 0, 5) != 0 || PadPressed(pl->pad, 2, 2) != 0) && sel % 3 != 0) {
            sel -= 1;
        }
        if ((PadPressed(pl->pad, 0, 6) != 0 || PadPressed(pl->pad, 2, 3) != 0) && sel % 3 != 2) {
            sel += 1;
        }
        if (sel < 0) {
            next = 0;
        } else {
            next = 9;
            if (sel <= 9) {
                next = sel;
            }
        }
        if (d->have[next] != 0 && d->mode != next && next >= 0 && next < 9) {
            RivetGrid grid = gRivetPos;
            float dist = 0.0f;
            float dist2 =
                (grid.pos[d->mode].x - grid.pos[next].x) * (grid.pos[d->mode].x - grid.pos[next].x) +
                (grid.pos[d->mode].y - grid.pos[next].y) * (grid.pos[d->mode].y - grid.pos[next].y) +
                (grid.pos[d->mode].z - grid.pos[next].z) * (grid.pos[d->mode].z - grid.pos[next].z);
            if (dist2 > dist) {
                dist = sqrtf(dist2);
            }
            pl = (RivetPlayer*)PlayerGetPossessor(d->unk88);
            if (pl != NULL) {
                PlaceF to;
                PlaceF from;
                d->mode = next;
                RivetNodeMatrix(a->handle, 0x429A14B6, (Mtx34*)&from);
                RivetNodeMatrix(a->handle, next + 0x144E4B52, (Mtx34*)&to);
                IVec3 cell;
                Vec3 euler;
                Vec3 delta;
                int hit;
                cell.x = (int)from.pos.x;
                cell.y = (int)from.pos.y;
                cell.z = (int)from.pos.z;
                float ground =
                    (float)fn_8001F0DC(a, (int*)&cell, 0x80000000, 0, 0, 0, &hit, 0);
                if (hit != 0) {
                    to.pos.z = ground + pl->height + (pl->view.pos.z - (float)pl->place.pos.z);
                }
                delta.x = to.pos.x - from.pos.x;
                delta.y = to.pos.y - from.pos.y;
                delta.z = to.pos.z - from.pos.z;
                fn_8016D440(&euler.x, &delta.x);
                MtxSetEuler((Mtx34*)&d->target, &euler);
                d->target.pos.x = from.pos.x;
                d->target.pos.y = from.pos.y;
                d->target.pos.z = from.pos.z;
                d->start = pl->view;
                d->start.pos.x = (float)pl->place.pos.x;
                d->start.pos.y = (float)pl->place.pos.y;
                d->start.pos.z = (float)pl->place.pos.z;
                d->duration = 300.0f * dist;
                d->elapsed = 0.0f;
            }
            return 1;
        }
    }
    return 0;
}

// Message handler of the rivet actor: draws the status text (message 0), answers variable
// queries and the 0x409 "attach" command.
int RivetMsg(void* self, int msg, int* m, int arg) {
    RivetActor* a;
    RivetData* d;
    switch (msg) {
    case 0:
        if (((RivetActor*)m[0])->data != NULL) {
            switch (((RivetActor*)m[0])->data->state) {
            case 0xB:
                TextBegin();
                TextSetSize(0x18);
                TextSetColor(0, 0xFF, 0, 0xFF);
                DebugTextPos(0x140, 0xFC, 2);
                DebugText("Ready");
                break;
            case 5:
                break;
            case 8:
                TextBegin();
                TextSetSize(0x18);
                TextSetColor(0, 0xFF, 0, 0xFF);
                DebugTextPos(0x140, 0xFC, 2);
                DebugText("SUCCESS");
                break;
            case 9:
                TextBegin();
                TextSetSize(0x18);
                TextSetColor(0, 0xFF, 0, 0xFF);
                DebugTextPos(0x140, 0xFC, 2);
                DebugText("INCORRECT RIVET PLACEMENT");
                break;
            }
        }
        break;
    case 3:
    case 4:
        return 0;
    case 0x40A: {
        u32 h = StrHash(m[2], "QUERY");
        a = (RivetActor*)m[0];
        if (ActorPlayAnim(a->handle, h, m[1]) != 0) {
            return 1;
        }
        d = ((RivetActor*)m[0])->data;
        if (d != NULL && d->count != 0 && m[2] == 0x7C44EC3D && d->state == 0) {
            struct {
                int unk0;
                int unk4;
                int unk8;
                int unkC;
            } rq;
            rq.unk4 = 0;
            m[3] = -0xDEA7E22;
            rq.unk8 = m[3];
            rq.unkC = AssetFind(0xC0A77187, 0x4B8CC42);
            SendMsg(m[1], 0x40B, &rq);
            return 1;
        }
        return 0;
    }
    case 0x409:
        a = (RivetActor*)m[0];
        if (ActorPlayAnim(a->handle, m[3], m[2]) != 0) {
            return 1;
        }
        d = ((RivetActor*)m[0])->data;
        if (d != NULL && d->state == 0) {
            d->state = 1;
            d->unk88 = m[2];
            return 1;
        }
        return 0;
    case 0x41D:
        if (RivetVarSet(m) != 0) {
            return 1;
        }
        break;
    }
    return ActorDefaultMsg((Actor*)self, msg, m, arg);
}

// Retail loads the message value before testing the actor's state in all three cases below.
static inline void RivetPlace(RivetActor* a, int slot) {
    RivetData* d = a->data;
    if (d != NULL && d->count < 9) {
        int id = slot + 0x144E4B51;
        if (id >= 0x144E4B52 && id < 0x144E4B5B && d->have[slot - 1] != 0) {
            RivetAdd(d, id);
        }
    }
}

static inline void RivetSetResult(RivetActor* a, int result) {
    if (a->data != NULL) {
        a->data->result = result;
    }
}

static inline void RivetSetFree(RivetActor* a, int value) {
    if (a->data != NULL) {
        a->data->unk80 = value;
    }
}

// Variable set messages of the rivet actor: reset (0x4DF34DF1), place a rivet (0x4DF1917D),
// result (0x4ED697EB) and mode (-0x585189D8).
int RivetVarSet(int* m) {
    RivetActor* a = (RivetActor*)m[0];
    if (fn_80019F88(m, a) != 0) {
        return 1;
    }
    switch (m[1]) {
    case 0x4DF34DF1:
        RivetReset(a);
        break;
    case 0x4DF1917D:
        RivetPlace(a, m[3]);
        break;
    case 0x4ED697EB:
        RivetSetResult(a, m[3]);
        break;
    case -0x585189D8:
        RivetSetFree(a, m[3]);
        break;
    default:
        return 0;
    }
    return 1;
}

// Frees the rivet state.
void RivetDestroy(RivetActor* a) {
    if (a->data != NULL) {
        VFree(a->data);
        a->data = NULL;
    }
}

extern "C" void fn_80038474(int model, int node, int a, int b);

// Creates the rivet state: resets it, pre-places the rivets whose bones exist and shows
// the base node.
int RivetCreate(RivetActor* a) {
    if (ActorInitBase((Actor*)a) == 0) {
        a->unk88 = 0;
        return 0;
    }
    if (a->data == NULL) {
        a->data = (RivetData*)VAlloc(0xF8);
    }
    if (RivetReset(a)) {
        RivetPlace(a, 4);
        RivetPlace(a, 5);
        RivetPlace(a, 6);
        RivetSetResult(a, 1000);
    }
    fn_80038474(a->model, AssetFind(0xF1754BF2, 0x429A14B6), 0, 0);
    return 1;
}

// ---- camera tunables ---------------------------------------------------------------------
// The tunables live at 0x8049EE68: a mode word, an enable flag, the two current values
// (cur0, cur1) and four presets (walk, climb, ride, hang) of
// {value0, hold0, value1, hold1, ...}.  Each pair of ramps (value, delay, duration) eases
// cur0/cur1 from the old preset value to the new one.
struct CamTune {
    int mode;               // 0x00 (ee68)
    int active;             // 0x04 (ee6c)
    float cur0;             // 0x08 (ee70)
    float cur1;             // 0x0C (ee74)
    float a0;               // 0x10 (ee78)
    float a1;               // 0x14 (ee7c)
    float a2;               // 0x18 (ee80)
    float a3;               // 0x1C (ee84)
    float a4;               // 0x20 (ee88)
    float a5;               // 0x24 (ee8c)
    float a6;               // 0x28 (ee90)
    float a7;               // 0x2C (ee94)
    float b0;               // 0x30 (ee98)
    float b1;               // 0x34 (ee9c)
    float b2;               // 0x38 (eea0)
    float b3;               // 0x3C (eea4)
    float b4;               // 0x40 (eea8)
    float b5;               // 0x44 (eeac)
    float b6;               // 0x48 (eeb0)
    float b7;               // 0x4C (eeb4)
    float c0;               // 0x50 (eeb8)
    float c1;               // 0x54 (eebc)
    float c2;               // 0x58 (eec0)
    float c3;               // 0x5C (eec4)
    float c4;               // 0x60 (eec8)
    float c5;               // 0x64 (eecc)
    float c6;               // 0x68 (eed0)
    float c7;               // 0x6C (eed4)
    float d0;               // 0x70 (eed8)
    float d1;               // 0x74 (eedc)
    float d2;               // 0x78 (eee0)
    float d3;               // 0x7C (eee4)
    float d4;               // 0x80 (eee8)
    float d5;               // 0x84 (eeec)
    float d6;               // 0x88 (eef0)
    float d7;               // 0x8C (eef4)
    float delay0;           // 0x90 (eef8)
    float timer0;           // 0x94 (eefc)
    float delay1;           // 0x98 (ef00)
    float timer1;           // 0x9C (ef04)
};

extern CamTune lbl_8049EE68;        // gCamTune

struct CamMsg {
    void* actor;            // 0x00
    int hash;               // 0x04
    int unk08;
    int value;              // 0x0C
};

static inline float CamScaled(int v) {
    return 0.001f * (float)v;
}

// Camera tunable variable set messages (values arrive in 1/1000ths).
int CamTuneSet(CamMsg* m) {
    void* actor = m->actor;

    switch (m->hash) {
    case 0x601ED99C:
        lbl_8049EE68.a0 = CamScaled(m->value);
        return 1;
    case -0x71C7EEEA:
        lbl_8049EE68.a1 = CamScaled(m->value);
        return 1;
    case 0x4C005FC3:
        lbl_8049EE68.a2 = CamScaled(m->value);
        return 1;
    case 0x1142F4FD:
        lbl_8049EE68.a3 = CamScaled(m->value);
        return 1;
    case 0x63D27225:
        lbl_8049EE68.a4 = CamScaled(m->value);
        return 1;
    case -0xE25C821:
        lbl_8049EE68.a5 = CamScaled(m->value);
        return 1;
    case -0xBDE4F22:
        lbl_8049EE68.a6 = CamScaled(m->value);
        return 1;
    case -0x2FD42F28:
        lbl_8049EE68.a7 = CamScaled(m->value);
        return 1;
    case 0x6C012C36:
        lbl_8049EE68.b0 = CamScaled(m->value);
        return 1;
    case 0x5BE24230:
        lbl_8049EE68.b1 = CamScaled(m->value);
        return 1;
    case 0x19AA90DD:
        lbl_8049EE68.b2 = CamScaled(m->value);
        return 1;
    case -0x49E55B69:
        lbl_8049EE68.b3 = CamScaled(m->value);
        return 1;
    case -0x2BC58D35:
        lbl_8049EE68.b4 = CamScaled(m->value);
        return 1;
    case -0x2689D5FB:
        lbl_8049EE68.b5 = CamScaled(m->value);
        return 1;
    case -0x24425CFC:
        lbl_8049EE68.b6 = CamScaled(m->value);
        return 1;
    case -0x39B5EB82:
        lbl_8049EE68.b7 = CamScaled(m->value);
        return 1;
    case -0x739174D4:
        lbl_8049EE68.active = m->value;
        return 1;
    case -0x444AA7B3:
        if (PlayerInHost((Actor*)actor) == 0) {
            lbl_8049EE68.cur0 = lbl_8049EE68.a0;
            lbl_8049EE68.cur1 = lbl_8049EE68.a4;
            lbl_8049EE68.delay0 = lbl_8049EE68.a1;
            lbl_8049EE68.timer0 = lbl_8049EE68.a3;
            lbl_8049EE68.delay1 = lbl_8049EE68.a5;
            lbl_8049EE68.timer1 = lbl_8049EE68.a7;
            lbl_8049EE68.mode = 0;
        } else {
            lbl_8049EE68.cur0 = lbl_8049EE68.b0;
            lbl_8049EE68.cur1 = lbl_8049EE68.b4;
            lbl_8049EE68.delay0 = lbl_8049EE68.b1;
            lbl_8049EE68.timer0 = lbl_8049EE68.b3;
            lbl_8049EE68.delay1 = lbl_8049EE68.b5;
            lbl_8049EE68.timer1 = lbl_8049EE68.b7;
            lbl_8049EE68.mode = 1;
        }
        return 1;
    }
    return 0;
}

// Eases `cur` from `lo` toward `hi` while `timer` runs out (after `delay` ran out).
static inline void CamRamp(float dt, float& delay, float& timer, float& cur, float& lo, float& hi,
                           float& dur) {
    float zero = 0.0f;
    if (delay > zero) {
        delay -= dt;
        delay = (delay > zero) ? delay : zero;
    } else if (timer > zero) {
        timer -= dt;
        timer = (timer > zero) ? timer : zero;
        cur = (hi - lo) * ((dur - timer) / dur) + lo;
    }
}


// Per-frame camera tunable update: picks the preset for the player's state and eases toward it.
void CamTuneUpdate(float dt) {
    char* p = (char*)ActorGet(0);
    fn_802A209C(lbl_8049EE68.active);
    if (lbl_8049EE68.active == 1 && p != NULL && fn_80049940() == 0 && (*(u32*)(p + 0x4C) & 1) == 0) {
        if (PlayerInHost((Actor*)p) == 0) {
            if (lbl_8049EE68.mode == 1) {
                lbl_8049EE68.cur0 = lbl_8049EE68.a0;
                lbl_8049EE68.cur1 = lbl_8049EE68.a4;
                lbl_8049EE68.delay0 = lbl_8049EE68.a1;
                lbl_8049EE68.timer0 = lbl_8049EE68.a3;
                lbl_8049EE68.delay1 = lbl_8049EE68.a5;
                lbl_8049EE68.timer1 = lbl_8049EE68.a7;
                lbl_8049EE68.mode = 0;
            }
            if (lbl_8049EE68.mode == 2) {
                lbl_8049EE68.cur0 = lbl_8049EE68.a2;
                lbl_8049EE68.cur1 = lbl_8049EE68.a6;
                lbl_8049EE68.delay0 = 0.0f;
                lbl_8049EE68.timer0 = 0.0f;
                lbl_8049EE68.delay1 = 0.0f;
                lbl_8049EE68.timer1 = 0.0f;
                lbl_8049EE68.mode = 0;
            }
            if (lbl_8049EE68.mode == 3) {
                lbl_8049EE68.cur0 = lbl_8049EE68.a2;
                lbl_8049EE68.cur1 = lbl_8049EE68.a6;
                lbl_8049EE68.delay0 = 0.0f;
                lbl_8049EE68.timer0 = 0.0f;
                lbl_8049EE68.delay1 = 0.0f;
                lbl_8049EE68.timer1 = 0.0f;
                lbl_8049EE68.mode = 0;
            }
            CamRamp(dt, lbl_8049EE68.delay0, lbl_8049EE68.timer0, lbl_8049EE68.cur0, lbl_8049EE68.a0, lbl_8049EE68.a2, lbl_8049EE68.a3);
            CamRamp(dt, lbl_8049EE68.delay1, lbl_8049EE68.timer1, lbl_8049EE68.cur1, lbl_8049EE68.a4, lbl_8049EE68.a6, lbl_8049EE68.a7);
        } else if (*(u32*)(p + 0x7B4) & 0x10000000) {
            if (lbl_8049EE68.mode == 1) {
                lbl_8049EE68.cur0 = lbl_8049EE68.c0;
                lbl_8049EE68.cur1 = lbl_8049EE68.c4;
                lbl_8049EE68.delay0 = lbl_8049EE68.c1;
                lbl_8049EE68.timer0 = lbl_8049EE68.c3;
                lbl_8049EE68.delay1 = lbl_8049EE68.c5;
                lbl_8049EE68.timer1 = lbl_8049EE68.c7;
                lbl_8049EE68.mode = 2;
            }
            if (lbl_8049EE68.mode == 3) {
                lbl_8049EE68.cur0 = lbl_8049EE68.c2;
                lbl_8049EE68.cur1 = lbl_8049EE68.c6;
                lbl_8049EE68.delay0 = 0.0f;
                lbl_8049EE68.timer0 = 0.0f;
                lbl_8049EE68.delay1 = 0.0f;
                lbl_8049EE68.timer1 = 0.0f;
                lbl_8049EE68.mode = 2;
            }
            CamRamp(dt, lbl_8049EE68.delay0, lbl_8049EE68.timer0, lbl_8049EE68.cur0, lbl_8049EE68.a0, lbl_8049EE68.a2, lbl_8049EE68.a3);
            CamRamp(dt, lbl_8049EE68.delay1, lbl_8049EE68.timer1, lbl_8049EE68.cur1, lbl_8049EE68.a4, lbl_8049EE68.a6, lbl_8049EE68.a7);
        } else {
            if (*(int*)(p + 0x960) == 1 || *(int*)(p + 0x9E4) != 0) {
                if (lbl_8049EE68.mode != 4) {
                    lbl_8049EE68.cur0 = lbl_8049EE68.d0;
                    lbl_8049EE68.cur1 = lbl_8049EE68.d4;
                    lbl_8049EE68.delay0 = lbl_8049EE68.d1;
                    lbl_8049EE68.timer0 = lbl_8049EE68.d3;
                    lbl_8049EE68.delay1 = lbl_8049EE68.d5;
                    lbl_8049EE68.timer1 = lbl_8049EE68.d7;
                    lbl_8049EE68.mode = 4;
                }
                CamRamp(dt, lbl_8049EE68.delay0, lbl_8049EE68.timer0, lbl_8049EE68.cur0, lbl_8049EE68.d0, lbl_8049EE68.d2, lbl_8049EE68.d3);
                CamRamp(dt, lbl_8049EE68.delay1, lbl_8049EE68.timer1, lbl_8049EE68.cur1, lbl_8049EE68.d4, lbl_8049EE68.d6, lbl_8049EE68.d7);
            } else {
                if (lbl_8049EE68.mode == 0) {
                    lbl_8049EE68.cur0 = lbl_8049EE68.b0;
                    lbl_8049EE68.cur1 = lbl_8049EE68.b4;
                    lbl_8049EE68.delay0 = lbl_8049EE68.b1;
                    lbl_8049EE68.timer0 = lbl_8049EE68.b3;
                    lbl_8049EE68.delay1 = lbl_8049EE68.b5;
                    lbl_8049EE68.timer1 = lbl_8049EE68.b7;
                    lbl_8049EE68.mode = 1;
                }
                if (lbl_8049EE68.mode == 2) {
                    lbl_8049EE68.cur0 = lbl_8049EE68.b2;
                    lbl_8049EE68.cur1 = lbl_8049EE68.b6;
                    lbl_8049EE68.delay0 = 0.0f;
                    lbl_8049EE68.timer0 = 0.0f;
                    lbl_8049EE68.delay1 = 0.0f;
                    lbl_8049EE68.timer1 = 0.0f;
                    lbl_8049EE68.mode = 1;
                }
                if (lbl_8049EE68.mode == 3) {
                    lbl_8049EE68.cur0 = lbl_8049EE68.b2;
                    lbl_8049EE68.cur1 = lbl_8049EE68.b6;
                    lbl_8049EE68.delay0 = 0.0f;
                    lbl_8049EE68.timer0 = 0.0f;
                    lbl_8049EE68.delay1 = 0.0f;
                    lbl_8049EE68.timer1 = 0.0f;
                    lbl_8049EE68.mode = 1;
                }
                CamRamp(dt, lbl_8049EE68.delay0, lbl_8049EE68.timer0, lbl_8049EE68.cur0, lbl_8049EE68.b0, lbl_8049EE68.b2, lbl_8049EE68.b3);
                CamRamp(dt, lbl_8049EE68.delay1, lbl_8049EE68.timer1, lbl_8049EE68.cur1, lbl_8049EE68.b4, lbl_8049EE68.b6, lbl_8049EE68.b7);
            }
        }
    } else {
        lbl_8049EE68.mode = 3;
        lbl_8049EE68.cur0 = 1.0f;
        lbl_8049EE68.cur1 = 1.0f;
    }
    fn_802A2078(lbl_8049EE68.cur0);
    fn_802A2054(lbl_8049EE68.cur1);
}

void CamTuneNop(void) {
}

// Resets the easing state to its idle values.
extern "C" void fn_80225CF8(void);

// CamTuneReset (called from another unit as fn_80225CF8)
void fn_80225CF8(void) {
    float one = 1.0f;
    float zero = 0.0f;
    lbl_8049EE68.cur0 = one;
    lbl_8049EE68.cur1 = one;
    lbl_8049EE68.delay0 = zero;
    lbl_8049EE68.timer0 = zero;
    lbl_8049EE68.delay1 = zero;
    lbl_8049EE68.timer1 = zero;
    fn_802A2078(lbl_8049EE68.cur0);
    fn_802A2054(lbl_8049EE68.cur1);
}

// Default tunables.
void CamTuneInit(void) {
    CamTune& g = lbl_8049EE68;
    g.active = 1;
    g.mode = 0;
    g.cur0 = 0.1f;
    g.cur1 = 1.0f;
    g.a0 = 0.1f;
    g.a1 = 1000.0f;
    g.a2 = 0.1f;
    g.a3 = 2000.0f;
    g.a4 = 0.2f;
    g.a5 = 500.0f;
    g.a6 = 1.0f;
    g.a7 = 1500.0f;
    g.b0 = 0.1f;
    g.b1 = 1000.0f;
    g.b2 = 1.0f;
    g.b3 = 2000.0f;
    g.b4 = 1.0f;
    g.b5 = 1000.0f;
    g.b6 = 1.0f;
    g.b7 = 2000.0f;
    g.c0 = 0.1f;
    g.c1 = 0.0f;
    g.c2 = 0.1f;
    g.c3 = 0.0f;
    g.c4 = 1.2f;
    g.c5 = 0.0f;
    g.c6 = 1.2f;
    g.c7 = 0.0f;
    g.d0 = 0.5f;
    g.d1 = 450.0f;
    g.d2 = 0.15f;
    g.d3 = 1500.0f;
    g.d4 = 0.5f;
    g.d5 = 0.0f;
    g.d6 = 1.0f;
    g.d7 = 0.0f;
    g.delay0 = 0.0f;
    g.timer0 = 0.0f;
    g.delay1 = 0.0f;
    g.timer1 = 0.0f;
}
