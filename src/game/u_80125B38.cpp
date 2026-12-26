// u_80125B38.cpp: the pickup key ("HOST_KEY_*") actor and its effect kind "Shield Key" (0x80125B38-0x80127274).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// One file (it was split at 0x80125DE4 before): the effect kind's update, the key's shutdown and the actor's functions share
// the key slot 0x8039F568, its use bits 0x804D2E30 and the string pool 0x80345990-0x80345AB8.

#include "game/string.h"
#include "game/msg.h"
#include "game/actor.h"

// The pickup "key" actor (0x80125D80-0x80127274): reports its position and time left on screen,
// resets after a timeout, and configures its model/colour when told which asset it represents.
typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here; its strings open the
// unit's .rodata pool at 0x80345990).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern "C" {
int SendMsg(int to, int msg, void* data);            // 0x800265D4
void FxStart(void* fx, int a, int b);                // 0x8016F390
void* memset(void* dst, int val, unsigned long n);
}

void* FxFind(const char* name);                      // 0x80170834
int Rand();                                          // 0x8000DDD0

inline int KeyQuerySend(int* out, int target, u32 hash) {
    QueryMsg m;
    int sent;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    sent = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return sent;
}

struct KeyData {
    u32 asset;               // 0x0
    Actor* actor;            // 0x4
    float timer;             // 0x8
    int unkC;                // 0xc
    int unk10;               // 0x10
    int unk14;               // 0x14
};

struct MsgTarget {
    char pad00[0x30];        // 0x00
    int (*send)(int msg, void* data); // 0x30
    char pad34[4];           // 0x34
    u32 flags;               // 0x38
};

struct KeyMsg {
    Actor* actor;            // 0x0
    MsgTarget* target;       // 0x4
    int unk8;                // 0x8
    int value;               // 0xc
    int reply;               // 0x10
};

// Model/team selection message for the "configure" query (0x1501), 0x2c bytes.
struct KeyConfigMsg {
    MsgTarget* object;       // 0x0
    int unk4;                // 0x4
    int team;                // 0x8
    int unkC;                // 0xc
    int unk10;               // 0x10
    int one;                 // 0x14
    int unk18;               // 0x18
    int unk1C;               // 0x1c
    float x;                 // 0x20
    float y;                 // 0x24
    float z;                 // 0x28
};

// Reply message for 0x400 (object in, result out), 0x20 bytes.
struct KeyResultMsg {
    void* object;            // 0x0
    int result;              // 0x4
    int unk8;                // 0x8
    int unkC;                // 0xc
    int unk10;               // 0x10
    int unk14;               // 0x14
    int unk18;               // 0x18
    int unk1C;               // 0x1c
};

struct ShowMsg {
    int unk0;
    int unk4;
    int unk8;
    int unkC;
};

// Hit report sent to the actor itself after the key's downward probe (0xC07).
struct HitMsg {
    Actor* actor;            // 0x0
    int one;                 // 0x4
    int unk8;                // 0x8
    int unkC;                // 0xc
    IVec3 pos;               // 0x10
    int unk1C;               // 0x1c
    int unk20;               // 0x20
    int unk24;               // 0x24
};

// The segment of a downward collision probe.
struct KeyProbe {
    IVec3 start;
    IVec3 end;
};

// Effect spawn request (0xC04).
struct FxSpawnMsg {
    int unk0;                // 0x0
    int id;                  // 0x4
    int unk8;                // 0x8
    int unkC;                // 0xc
    int unk10;               // 0x10
    int unk14;               // 0x14
    int unk18;               // 0x18
    int unk1C;               // 0x1c
};

// Sub-message payload of the key's 0xC14 message: `pos` is the requested drop point and
// `cmd` selects the sub-operation.
struct KeyEventMsg {
    int unk0;                // 0x0
    const float* pos;        // 0x4
    int unk8;                // 0x8
    u32 cmd;                 // 0xc
};

int ActorIsActive(Actor* a);                          // 0x80022D80
void ActorUpdate(Actor* a, float dt);                 // 0x800E48A0
int ActorDefaultMsg(Actor* a, int msg, void* data, int arg); // 0x800E4C64
u32 AssetFind(u32 table, u32 key);                    // 0x8007EB34
int ModelNodeSetup(int model, int asset, int a, int b); // 0x80038AE8
int HandleToPlayer(int handle);                       // 0x800FD720
int PlayerTeam(int player);                           // 0x800FD68C
void ScreenPrintf(const char* fmt, ...);              // 0x801EA9F0
int ActorInitBase(Actor* actor);                      // 0x800E6444
void* SplineSlotAlloc(void* slots, int size, u32* mask, int flag); // 0x801020E0
int PickupKeyQueryMsg(Actor* actor, int* data);       // 0x8012697C
int PickupKeySlotProbe(int* slot, int* out);          // 0x80127164
int PickupKeyCmdMsg(Actor* actor, KeyEventMsg* msg);  // 0x80126BD8

extern "C" {
int fn_800FC764(int a, int b);                        // 0x800FC764
int fn_800FD3DC();                                    // 0x800FD3DC
int fn_80019F88(int* data, Actor* actor);             // 0x80019F88
float* fn_800FD3FC(int id);                           // 0x800FD3FC
void fn_80037EC0(int a, int b, int c, int d, int e, int f, int g); // 0x80037EC0
int fn_8001F928(Actor* actor, int* probe, u32 mask, void (*cb)(), int* out); // 0x8001F928
int PickupKeyProbeHit(int* probe, int* hit);           // 0x80127240
int fn_800F8AF4(u32 id);                              // 0x800F8AF4
int fn_800FD424(int team);                            // 0x800FD424
int fn_801409EC(int id);                              // 0x801409EC
void fn_801633FC(u32 track, int state, int texture);  // 0x801633FC
}

int Fn80175D60(u32 track);                            // 0x80175D60
void SplineBitClearSpan(int slot, int slots, int size, u32* mask); // 0x801020B4

// A named asset: looked up by name hash and cached.
struct SplineNameEntry {
    const char* name;        // 0x0
    u32 group;               // 0x4
    u32 hash;                // 0x8
    int asset;               // 0xc
};
void SplineClearNameHashes(SplineNameEntry* names, int count); // 0x80101F3C

int PickupKeyMessage(Actor* a, int msg, void* dataPtr, int arg);
void PickupKeyUpdate(Actor* actor, float dt);
int PickupKeyInit(Actor* actor);
void HazardTrackEventShutdown(Actor* actor);
int HazardTrackEventMsg(u32* msg, int id, u32 track, int param);

KeyData lbl_8039F568[1] = {0};                        // the only key, handed out by the bit of lbl_804D2E30
u32 lbl_804D2E30[1] = {0};
int lbl_804D2E34 = 20;                                // seconds until a dropped key returns to its place

int lbl_804D4CD8;                                     // the return time has been published
signed char lbl_804D4CDC;                             // lbl_804D4CD8 is initialised

// Key models by colour.
SplineNameEntry lbl_8039F580[9] = {
    {"HOST_KEY_BLUE", 0xD9044CBB},
    {"HOST_KEY_RED", 0xD9044CBB},
    {"HOST_KEY_GREEN", 0xD9044CBB},
    {"HOST_KEY_YELLOW", 0xD9044CBB},
    {"HOST_KEY_BROWN", 0xD9044CBB},
    {"HOST_KEY_ORNAGE", 0xD9044CBB},
    {"HOST_KEY_PURPLE", 0xD9044CBB},
    {"HOST_KEY_PINK", 0xD9044CBB},
    {"HOST_KEY_GRAY", 0xD9044CBB},
};

// Name hash of each team.
int lbl_8039F610[9] = {
    0x114F1979, 0x6B4B4A10, 0x21425B82, 0xFAD5AC93, 0x6BA1BC35, 0xDBEC014D, 0xE54B6BDB, 0x154F7C95,
};

ActorType lbl_8039F634 = {
    0, "Base Shield Key", PickupKeyMessage, PickupKeyUpdate, PickupKeyInit, 0, HazardTrackEventShutdown,
};

// Effect kind record (0x2C bytes) as the registry in u_800EB1B8.cpp reads it.
struct EffectKind {
    const char* name;        // 0x00
    u32 hash;                // 0x04
    char pad08[0xC];         // 0x08
    void* create;            // 0x14
    void* destroy;           // 0x18
    int (*update)(u32* msg, int id, u32 track, int param); // 0x1C
    void* message;           // 0x20
    char pad24[4];           // 0x24
    void* onAdd;             // 0x28
};
EffectKind lbl_8039F664 = {
    "Shield Key", 0, {0}, 0, 0, HazardTrackEventMsg,
};

// Update of the "Shield Key" effect: when a key is out, returns it to its place (0x002026EF) or gives the effect the
// key colour of the holder's team (0x0B59E861).
int HazardTrackEventMsg(u32* msg, int id, u32 track, int param) {
    KeyData* key = 0;
    int found = Fn80175D60(track);

    KeyData* slot = lbl_8039F568;
    for (int i = 0; i < 1; i++, slot++) {
        if (lbl_804D2E30[i / 32] & (1 << (i & 31))) {
            key = slot;
            break;
        }
    }
    if (key == 0) {
        return 0;
    }

    switch (id) {
    case 0x002026EF:
        if (found == 0 && key->unk14 == 1) {
            key->unk14 = 0;
        }
        fn_800FC764(key->actor->id, param);
        break;

    case 0x0B59E861:
        if (found == 0) {
            int state;
            switch (fn_800F8AF4(*msg)) {
            case 0x6B4B4A10:
                state = fn_800FD424(1);
                break;
            case 0x114F1979:
                state = fn_800FD424(0);
                break;
            case 0x21425B82:
                state = fn_800FD424(2);
                break;
            case -0x52A536D:
                state = fn_800FD424(3);
                break;
            case 0x6BA1BC35:
                state = fn_800FD424(4);
                break;
            case -0x2413FEB3:
                state = fn_800FD424(5);
                break;
            case -0x1AB49425:
                state = fn_800FD424(6);
                break;
            case 0x154F7C95:
                state = fn_800FD424(7);
                break;
            default:
                state = fn_800FD424(1);
                break;
            }

            int texture = fn_801409EC(0xb);
            fn_801633FC(track, state, texture);
        }
        break;

    default:
        return 0;
    }
    return 1;
}

// Shuts the key down: drops the active state, then clears its slot and the nine name hashes.
void HazardTrackEventShutdown(Actor* actor) {
    if (actor->data == 0) {
        return;
    }

    KeyData* key = (KeyData*)actor->data;
    if (key->unk14 == 1) {
        key->unk14 = 0;
    }

    SplineBitClearSpan((int)actor->data, (int)lbl_8039F568, sizeof(KeyData), lbl_804D2E30);
    SplineClearNameHashes(lbl_8039F580, 9);
}

void PickupKeyUpdate(Actor* actor, float dt) {
    KeyData* d;
    int answer;

    d = (KeyData*)actor->data;
    KeyQuerySend(&answer, 0x4B000000, 0x9A5A9E33);
    if (d != 0) {
        if (ActorIsActive(actor)) {
            d->timer += dt;
            if (d->timer >= 1000.0f * (float)lbl_804D2E34) {
                if (fn_800FC764(actor->id, 0) == 0) {
                    float* p = ((float*)actor->def);
                    actor->place.pos.x = (int)p[0];
                    actor->place.pos.y = (int)p[1];
                    actor->place.pos.z = (int)p[2];
                }
                d->timer = 0.0f;
            }
            if (answer != 0) {
                ScreenPrintf("Key is at %d %d %d\n", actor->place.pos.x, actor->place.pos.y, actor->place.pos.z);
                ScreenPrintf("Key will reset in %.0f ms\n",
                             1000.0f * (float)lbl_804D2E34 - d->timer);
            }
        }
        ActorUpdate(actor, dt);
    }
}

// Handles the shared-timeout and model/colour configuration messages (0x41D); returns 1 when handled.
inline int KeyConfigure(Actor* actor, int* data) {
    int value;
    KeyData* dd;
    int query;

    if (fn_80019F88(data, actor) != 0) {
        return 1;
    }
    switch (data[1]) {
    case 0x9BD4EF06:
        dd = (KeyData*)actor->data;
        value = data[3];
        if (dd != 0) {
            KeyQuerySend(&query, 0x4B000000, 0x56CF46F2);
            if (query != 0) {
                int asset = AssetFind(0xD9044CBB, 0x3691C91A);

                ModelNodeSetup(actor->model, asset, 0, 1);
                asset = AssetFind(0xD9044CBB, 0xD1EB3B71);
                ModelNodeSetup(actor->model, asset, 1, 1);
            } else {
                int asset = AssetFind(0xD9044CBB, 0x3691C91A);
                float* c;

                ModelNodeSetup(actor->model, asset, 1, 1);
                c = fn_800FD3FC(value);
                fn_80037EC0(actor->model, asset, 1,
                            (int)(float)(255.0 * c[0]) & 0xFF,
                            (int)(float)(255.0 * c[1]) & 0xFF,
                            (int)(float)(255.0 * c[2]) & 0xFF,
                            (int)(float)(255.0 * c[3]) & 0xFF);
                asset = AssetFind(0xD9044CBB, 0xD1EB3B71);
                ModelNodeSetup(actor->model, asset, 0, 1);
            }
            dd->asset = value;
        }
        return 1;
    case 0xB55C799:
        lbl_804D2E34 = data[3];
        return 1;
    }
    return 0;
}

// Hands the key to the actor that touched it (0x405). Evidence for the inline: retail tests the key data for null a second
// time right after the caller has done so.
inline int KeyPickup(Actor* actor, KeyMsg* msg) {
    KeyData* d = (KeyData*)actor->data;
    KeyConfigMsg m;
    ShowMsg sm;
    int query;
    KeyResultMsg q;

    if (d == 0) {
        return 0;
    }
    if (msg->target == 0) {
        return 0;
    }
    memset(&m, 0, sizeof(m));
    m.object = msg->target;
    KeyQuerySend(&query, 0x4B000000, 0x56CF46F2);
    if (query != 0) {
        m.team = lbl_8039F610[PlayerTeam(HandleToPlayer((int)msg->target->flags))];
    } else {
        m.team = lbl_8039F610[d->asset];
    }
    m.one = 1;
    m.x = (float)actor->place.pos.x;
    m.y = (float)actor->place.pos.y;
    m.z = (float)actor->place.pos.z;
    if (msg->target->send(0x1501, &m) != 0) {
        sm.unk4 = 0;
        SendMsg(actor->id, 0xC00, &sm);
        d->timer = 0.0f;
        d->unk10 = 1;
        q.object = (void*)msg->target;
        msg->target->send(0x400, &q);
        d->unkC = q.result;
        FxStart(FxFind("key_pickup"), 0, 0);
        if ((int)(m.object->flags >> 24) == 2) {
            d->unk14 = 1;
        }
    } else {
        msg->reply = 0;
    }
    return 1;
}

// Message handler of the pickup key.
int PickupKeyMessage(Actor* a, int msg, void* dataPtr, int arg) {
    KeyData* d;
    Actor* actor;

    actor = (Actor*)((int*)dataPtr)[0];
    d = (KeyData*)actor->data;
    if (d == 0) {
        return 0;
    }
    switch (msg) {
    case 0x405:
        return KeyPickup(actor, (KeyMsg*)dataPtr);
    case 0xC14:
        return PickupKeyCmdMsg(actor, (KeyEventMsg*)dataPtr);
    case 0x41E:
        if (PickupKeyQueryMsg(actor, ((int*)dataPtr)) == 1) {
            return 1;
        }
        break;
    case 0x41D:
        if (KeyConfigure(actor, (int*)dataPtr) == 1) {
            return 1;
        }
        break;
    }
    return ActorDefaultMsg(a, msg, ((int*)dataPtr), arg);
}

static inline void KeyNodeColor(int model, int asset, float r, float g, float b, float a) {
    fn_80037EC0(model, asset, 1, (int)r & 0xFF, (int)g & 0xFF, (int)b & 0xFF, (int)a & 0xFF);
}

// Shows the key's model in the colour of asset `value`, unless the game says the key is hidden.
static inline void KeySetAsset(Actor* actor, int value) {
    KeyData* d = (KeyData*)actor->data;

    if (d != 0) {
        int answer;
        int asset;
        float* c;

        KeyQuerySend(&answer, 0x4B000000, 0x56CF46F2);
        if (answer != 0) {
            ModelNodeSetup(actor->model,
                           AssetFind(0xD9044CBB, 0x3691C91A), 0, 1);
            ModelNodeSetup(actor->model,
                           AssetFind(0xD9044CBB, 0xD1EB3B71), 1, 1);
        } else {
            asset = AssetFind(0xD9044CBB, 0x3691C91A);
            ModelNodeSetup(actor->model, asset, 1, 1);
            c = fn_800FD3FC(value);
            KeyNodeColor(actor->model, asset, 255.0 * c[0], 255.0 * c[1], 255.0 * c[2], 255.0 * c[3]);
            ModelNodeSetup(actor->model,
                           AssetFind(0xD9044CBB, 0xD1EB3B71), 0, 1);
        }
        d->asset = value;
    }
}

// Whether a downward probe from the key finds a slot owner.
static inline bool KeyOverSlot(Actor* actor) {
    KeyProbe probe;
    int handle;

    probe.start = actor->place.pos;
    probe.end = actor->place.pos;
    probe.end.z -= 0x7FFF;
    bool over = fn_8001F928(actor, &probe.start.x, 0x40000000,
                            (void (*)())PickupKeySlotProbe, &handle);
    return over;
}

static inline void KeyRegister(Actor* actor) {
    ShowMsg m2;
    ShowMsg m1;

    m1.unk8 = actor->id;
    m1.unkC = (int)0x901EEFA2;
    m1.unk4 = 0x5E5BCE3E;
    SendMsg(0x4B000000, 0xC14, &m1);
    m2.unk8 = actor->id;
    m2.unkC = 0x2840341C;
    m2.unk4 = 0;
    SendMsg(0x53000000, 0xC14, &m2);
}

// Probes below the key and reports the floor height found.
static inline void KeyDropToFloor(Actor* actor, int* probe, HitMsg* hm) {
    IVec3 hit;

    if (fn_8001F928(actor, probe, 0x80000000,
                    (void (*)())PickupKeyProbeHit, &hit.x) != 0) {
        hm->pos = hit;
        hm->pos.z += 0x190;
        hm->one = 1;
        hm->actor = actor;
        actor->handler(0xC07, hm);
    }
}

// Actor init: publish the shared key timeout, take a spline slot, set up the model nodes
// and send the spawn/effect messages. Returns 1 when the actor was configured.
int PickupKeyInit(Actor* actor) {
    KeyData* d;
    HitMsg hm;
    FxSpawnMsg fm;

    if (!lbl_804D4CDC) {
        lbl_804D4CD8 = 0;
        lbl_804D4CDC = 1;
    }
    if (lbl_804D4CD8 == 0) {
        {
            QueryMsg q;

            q.hash = 0x0B55C799;
            *(int*)&q.result = 0x14;
            q.unk8 = 0;
            SendMsg(0x4B000000, 0x41D, &q);
        }
        lbl_804D4CD8 = 1;
    }
    if (ActorInitBase(actor) == 0) {
        return 0;
    }
    d = (KeyData*)SplineSlotAlloc(lbl_8039F568, 0x18, lbl_804D2E30, 1);
    if (d == 0) {
        return 0;
    }
    d->actor = actor;
    d->timer = 0.0f;
    d->unkC = -1;
    d->unk10 = 0;
    actor->data = d;
    if (((u8*)actor->info) == 0) {
        return 0;
    }
    ModelNodeSetup(actor->model, AssetFind(0xD9044CBB, 0x368F6F11), 0, 1);
    ModelNodeSetup(actor->model, AssetFind(0xD9044CBB, 0x7DA1C2DA), 0, 1);
    ModelNodeSetup(actor->model, AssetFind(0xD9044CBB, 0x9BA7670C), 0, 1);
    ModelNodeSetup(actor->model, AssetFind(0xD9044CBB, 0xF748CD6B), 0, 1);
    switch (*(int*)((u8*)actor->info)) {
    case 0xBA60EF56:
        KeySetAsset(actor, 0);
        break;
    default:
        return 0;
    }
    actor->flags |= 0x20000000;
    KeyRegister(actor);
    KeyProbe probe;
    probe.start = actor->place.pos;
    probe.end = actor->place.pos;
    probe.end.z -= 0x7FFF;
    KeyDropToFloor(actor, &probe.start.x, &hm);
    if (*(int*)(((u8*)actor->info) + 0x94) != -1) {
        fm.id = *(int*)(((u8*)actor->info) + 0x94);
        fm.unk8 = 0;
        fm.unkC = 0;
        fm.unk10 = 0x1000;
        fm.unk14 = 0;
        fm.unk18 = 0;
        SendMsg(actor->id, 0xC04, &fm);
    }
    d->unk14 = 0;
    return 1;
}

// Query handler of the pickup key: answers the state/hash questions asked by other
// actors (current asset, key data pointer, owning player's team, ...). Returns 1 when
// the query was recognised.
int PickupKeyQueryMsg(Actor* actor, int* data) {
    KeyData* d;
    int answer;

    d = (KeyData*)actor->data;
    switch (data[1]) {
    case (int)0x9BD4EF06:
        data[3] = (int)d;
        return 1;
    case 0x5ED5BF20:
        if (ActorIsActive(actor) == 0 && lbl_8039F568[0].unkC < 0) {
            return 0;
        }
        KeyQuerySend(&answer, 0x4B000000, 0x56CF46F2);
        if (answer == 0) {
            data[3] = (int)0xEAFE2C46;
        } else if (lbl_8039F568[0].unkC < 0) {
            data[3] = (int)0xEAFE2C46;
        } else {
            switch (PlayerTeam(HandleToPlayer(lbl_8039F568[0].unkC))) {
            default: data[3] = (int)0xEAFE2C46; break;
            case 0: data[3] = 0x114F1979; break;
            case 1: data[3] = 0x6B4B4A10; break;
            case 2: data[3] = 0x21425B82; break;
            case 3: data[3] = (int)0xFAD5AC93; break;
            case 4: data[3] = 0x6BA1BC35; break;
            case 5: data[3] = (int)0xDBEC014D; break;
            case 6: data[3] = (int)0xE54B6BDB; break;
            case 7: data[3] = 0x154F7C95; break;
            }
        }
        return 1;
    case 0x029AE71B:
        data[3] = d->unk10;
        return 1;
    case 0x5C8F66F9:
        data[3] = 0x5E5BCE3E;
        return 1;
    case 0x12868306:
        data[3] = d->unkC;
        break;
    }
    return 0;
}

// Sub-message handler of the pickup key (message 0xC14). 0x6C345908 re-probes the ground
// under a caller-supplied position and picks one of the available asset variants;
// 0x56CF46F2 refreshes the model colours from the currently selected asset.
int PickupKeyCmdMsg(Actor* actor, KeyEventMsg* msg) {
    switch (msg->cmd) {
    case 0x6C345908: {
        const float* pos = msg->pos;
        int count = fn_800FD3DC();
        KeyData* d = (KeyData*)actor->data;
        HitMsg dropHit;
        HitMsg groundHit;
        ShowMsg show;
        IVec3 hitPos;
        KeyProbe probe;

        if (pos == 0) {
            return 1;
        }
        if (count == 0) {
            count = 1;
        }
        int x = (int)pos[0];
        int y = (int)pos[1];
        int z = (int)pos[2];

        d->unk10 = 0;
        dropHit.pos.x = x;
        dropHit.pos.y = y;
        dropHit.pos.z = z;
        dropHit.one = 1;
        dropHit.actor = actor;
        actor->handler(0xC07, &dropHit);

        probe.start = actor->place.pos;
        probe.end = actor->place.pos;
        probe.end.z -= 0x7FFF;
        if (fn_8001F928(actor, &probe.start.x, 0x80000000,
                        (void (*)())PickupKeyProbeHit, &hitPos.x) != 0) {
            groundHit.pos = hitPos;
            groundHit.pos.z += 0x190;
            groundHit.one = 1;
            groundHit.actor = actor;
            actor->handler(0xC07, &groundHit);
        }
        show.unk4 = 1;
        SendMsg(actor->id, 0xC00, &show);
        d->unkC = -1;

        if (KeyOverSlot(actor)) {
            return 1;
        }
        if (*(int*)((u8*)actor->info) == (int)0xBA60EF56) {
            KeySetAsset(actor, Rand() % count);
        }
        return 0;
    }
    case 0x56CF46F2:
        KeySetAsset(actor, 0);
        break;
    }
    return ActorDefaultMsg((Actor*)actor->id, 0xC14, msg, 0);
}

// Spline-slot owner probe (0x80127164): asks the slot's holder who owns it (message 0x400)
// and, when the reply names a live player, writes that owner through `out` and returns 1.
int PickupKeySlotProbe(int* slot, int* out) {
    Actor* owner;
    int answer;
    int reply[8];  // 0x400 query reply (owner, ownerId, ...)

    owner = (Actor*)*slot;
    if (owner != 0) {
        reply[0] = (int)owner;
        if (owner->handler(0x400, reply) != 0) {
            if (KeyQuerySend(&answer, reply[1], 0x5C8F66F9) != 0 && answer == 0x1AF27550) {
                *out = (int)owner;
                return 1;
            }
        }
    }
    return 0;
}

// Collision-probe callback of the pickup key: accepts the probe result `probe` when its
// first word is clear and copies the three hit coordinates out through `hit`.
extern "C" int PickupKeyProbeHit(int* probe, int* hit) {
    if (*(unsigned int*)probe == 0) {
        hit[0] = probe[0xc];
        hit[1] = probe[0xd];
        hit[2] = probe[0xe];
        return 1;
    }
    return 0;
}
