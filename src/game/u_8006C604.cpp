// u_8006C604.cpp: player actor code (0x8006C604-0x800776FC): gun motion, ghost effects, messages.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

// Returns 0 when the object stored in *slot is `other` or is of kind 0x13,
// 1 otherwise (including when the slot is empty). Name is a guess.
int TargetSlotUsable(int** slot, int* other)
{
    int* p = *slot;

    if ((p != other && p != 0 && (int)((unsigned)p[14] >> 24) != 0x13) || p == 0)
        return 1;
    return 0;
}

typedef unsigned long u32;
typedef unsigned char u8;

extern "C" void fn_80064EE4(void*);
int PlayerGunVecNonZero(void*);
extern "C" int fn_8020B97C(void*);
extern "C" int fn_80049940(void);
extern "C" int fn_800498D0(void*);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" float sqrtf(float);

// The vertical motion state at 0x604 of a player-like object (names are guesses).
struct PlayerGroundState
{
    /*0x00*/ int normal[3];     // 4.12 fixed point
    /*0x0C*/ float height;
    /*0x10*/ float floor;
    /*0x14*/ float fallSpeed;
    /*0x18*/ short unk18;
    /*0x1C*/ float drop;
    /*0x20*/ int unk20;
    /*0x24*/ int unk24;
    /*0x28*/ int groundId;
    /*0x2C*/ float lastHeight;
    /*0x30*/ int result;
    /*0x34*/ int active;
    /*0x38*/ int unk38;
    /*0x3C*/ int unk3C[3];
    /*0x48*/ float offset;
    /*0x4C*/ float velocity[3]; // the owner's 0x650
    /*0x58*/ int unk58[10];
    /*0x80*/ float position;
};

typedef void (*SlotEventFn)();

// One held-item handle with the state of its three slots: what is shown now and what is pending.
struct PlayerHeldSlots
{
    /*0x00*/ int handle;
    /*0x04*/ int item[3];       // -1: empty
    /*0x10*/ SlotEventFn onEvent[3];
    /*0x1C*/ int nextItem[3];
    /*0x28*/ int nextFlags[3];
    /*0x34*/ int nextSpeed[3];  // 4.12 fixed point
    /*0x40*/ int unk40;
    /*0x44*/ int unk44;
    /*0x48*/ int unk48;
    /*0x4C*/ u8 pad4C[0xC];
};

// Speeds and accelerations of a motion set.
struct PlayerMotionSet
{
    /*0x00*/ u8 pad00[0x74];
    /*0x74*/ float jumpForward;
    /*0x78*/ float jumpUp;
    /*0x7C*/ float gravity;
};

// The player, as far as the functions of this file name its fields. Names are guesses from use.
struct Player
{
    /*0x000*/ u8 pad000[0x38];
    /*0x038*/ int id;
    /*0x03C*/ u8 pad03C[0x40];
    /*0x07C*/ PlayerHeldSlots held;
    /*0x0D4*/ PlayerHeldSlots heldB;
    /*0x12C*/ PlayerHeldSlots heldC;
    /*0x184*/ u8 pad184[0x1C0 - 0x184];
    /*0x1C0*/ Mtx34 viewMtx;
    /*0x1F0*/ u8 pad1F0[0x604 - 0x1F0];
    /*0x604*/ PlayerGroundState ground;
    /*0x688*/ u8 pad688[0x738 - 0x688];
    /*0x738*/ PlayerMotionSet* motionSet;
    /*0x73C*/ u8 pad73C[0x7A4 - 0x73C];
    /*0x7A4*/ int state;
    /*0x7A8*/ int nextState;
    /*0x7AC*/ int unk7AC;
    /*0x7B0*/ int unk7B0;
    /*0x7B4*/ u32 flags;
    /*0x7B8*/ u8 pad7B8[0x18];
    /*0x7D0*/ int heldSlotIndex;
    /*0x7D4*/ u8 pad7D4[0x38];
    /*0x80C*/ void (*enter)(void* owner);
    /*0x810*/ void (*update)(float dt, void* owner, void* arg);
    /*0x814*/ void (*leave)(void* owner);
};

// Per-frame update of the stun/freeze timers of a player-like object
// (name is a guess; offsets are transcribed from the retail code).
void PlayerUpdateStun(float dt, void* owner, void* arg)
{
    u8* p = (u8*)owner;

    fn_80064EE4(p + 0x7C);
    fn_80064EE4(p + 0xD4);

    u32 flags = *(u32*)(p + 0x7B4);
    if ((flags & 0x80000) != 0 && (flags & 0x2000000) == 0 && PlayerGunVecNonZero(p) != 0)
    {
        *(float*)(p + 0x804) -= dt;
        if (*(float*)(p + 0x804) <= 0.0f)
        {
            QueryMsg m;
            m.hash = 0x7FFCFD4F;
            *(int*)&m.result = 0xE6669026;
            SendMsg(fn_800498D0(p), 0x41D, &m);
            *(float*)(p + 0x804) = 10000.0f;
        }
    }
    else
    {
        *(float*)(p + 0x804) = 5000.0f;
    }

    if (*(u32*)(p + 0x7B4) & 1)
    {
        *(u32*)(p + 0x7B4) &= ~0x20u;
        *(u32*)(p + 0x7B4) &= ~0x40u;
        *(u32*)(p + 0x7B4) &= ~0x100u;
        *(u32*)(p + 0x7B4) &= ~0x200u;
    }

    *(float*)(p + 0x7D8) -= dt;
    if (*(float*)(p + 0x7D8) < 0.0f)
        *(float*)(p + 0x7D8) = 0.0f;

    if (fn_8020B97C(p) != 0 || *(int*)(p + 0x960) == 1 || fn_80049940() != 0)
        *(float*)(p + 0x7D8) = 10000.0f;

    (*(void (**)(float, void*, void*))(p + 0x810))(dt, p, arg);

    if (*(u32*)(p + 0x7B4) & 0x80000)
        *(float*)(p + 0x64C) = (float)(-*(int*)(p + 0xA14));
}

extern "C" void fn_8008F230(int slots, int index, int flag, float value);
extern "C" void fn_80090390(int slots, int index);
extern "C" SlotEventFn fn_800904F0(int slots, int index);
extern "C" void fn_80090778(int slots, int index, int a, int b, int c, void* owner, float value);
extern "C" void fn_80090974(int slots, int index, int a, float value, int b, SlotEventFn onEvent, void* owner);

// Refreshes the two groups of three player slots from their pending values
// (name is a guess; the offsets are transcribed from the retail code).
void PlayerUpdateHeldSlots(void* owner)
{
    Player* p = (Player*)owner;
    int i;

    for (i = 0; i < 3; i++)
    {
        if (p->held.item[i] != p->held.nextItem[i])
            fn_8008F230(p->held.handle, i, 1, 100.0f);
        else
            fn_8008F230(p->held.handle, i, 1, 0.0f);

        if (p->held.nextItem[i] != -1)
        {
            if (p->held.nextItem[i] != p->held.item[i] || fn_800904F0(p->held.handle, i) != p->held.onEvent[i])
            {
                if (p->held.onEvent[i] != 0)
                    fn_80090974(p->held.handle, i, p->held.nextItem[i], (float)p->held.nextSpeed[i] / 4096.0f,
                                p->held.nextFlags[i], p->held.onEvent[i], p);
                else
                    fn_80090778(p->held.handle, i, p->held.nextItem[i], p->held.nextFlags[i], p->id, p,
                                (float)p->held.nextSpeed[i] / 4096.0f);
            }
        }
        else
        {
            fn_80090390(p->held.handle, i);
            if (i != 0)
                p->unk7AC = 0;
        }
        p->held.item[i] = p->held.nextItem[i];

        if (p->heldB.item[i] != p->heldB.nextItem[i])
            fn_8008F230(p->heldB.handle, i, 1, 100.0f);
        else
            fn_8008F230(p->heldB.handle, i, 1, 0.0f);

        if (p->heldB.nextItem[i] != -1)
        {
            if (p->heldB.nextItem[i] != p->heldB.item[i] || fn_800904F0(p->heldB.handle, i) != p->heldB.onEvent[i])
            {
                if (p->heldB.onEvent[i] != 0)
                    fn_80090974(p->heldB.handle, i, p->heldB.nextItem[i], (float)p->heldB.nextSpeed[i] / 4096.0f,
                                p->heldB.nextFlags[i], p->heldB.onEvent[i], p);
                else
                    fn_80090778(p->heldB.handle, i, p->heldB.nextItem[i], p->heldB.nextFlags[i], p->id, p,
                                (float)p->heldB.nextSpeed[i] / 4096.0f);
            }
        }
        else
        {
            fn_80090390(p->heldB.handle, i);
        }
        p->heldB.item[i] = p->heldB.nextItem[i];
    }
}

// Returns the player's held-slot word at 0x7D0 (name is a guess).
int PlayerGetHeldSlotIndex(void* owner)
{
    return *(int*)((u8*)owner + 0x7D0);
}

// Sets the player's held-slot word at 0x7D0 (name is a guess).
void PlayerSetHeldSlotIndex(void* owner, int index)
{
    *(int*)((u8*)owner + 0x7D0) = index;
}

extern "C" int fn_802A1D04(void);
// Retail calls this as (int handle, float* out) (see 0x8006E66C); the older
// call sites in this draft still pass a leading float and need revisiting.
extern "C" void fn_800913EC(int handle, float scale, void* out);

// C++-mangled helper of another unit (Fiif).
void Fn8008E33C(int slot, int hand, float value);

// Clears the player's held slots and resets the action state to 0x15 (name is a guess).
void PlayerResetHeldSlots(void* owner)
{
    int i;
    u8* q;

    fn_802A1D04();

    q = (u8*)owner;
    i = 0;
    do
    {
        fn_80090390(*(int*)((u8*)owner + 0x7C), i);
        fn_80090390(*(int*)((u8*)owner + 0xD4), i);
        *(int*)(q + 0x80) = -1;
        i++;
        *(int*)(q + 0xD8) = -1;
        q += 4;
    } while (i < 3);

    if (*(void (**)(void*))((u8*)owner + 0x814) != 0)
        (*(void (**)(void*))((u8*)owner + 0x814))(owner);

    *(int*)((u8*)owner + 0x7A4) = 0x15;
    *(u32*)((u8*)owner + 0x7B4) |= 1;

    if (*(void (**)(void*))((u8*)owner + 0x80C) != 0)
        (*(void (**)(void*))((u8*)owner + 0x80C))(owner);

    PlayerUpdateHeldSlots(owner);

    fn_800913EC(*(int*)((u8*)owner + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)((u8*)owner + 0xD4), 1.0f, 0);

    *(int*)((u8*)owner + 0x7A8) = 0x15;
}

// Runs the player's reset callback pair, sets the action state to 0x14 and
// refreshes the held slots (name is a guess).
void PlayerEnterIdle(void* owner)
{
    u8* p = (u8*)owner;

    if (*(void (**)(void*))(p + 0x814) != 0)
        (*(void (**)(void*))(p + 0x814))(p);

    *(int*)(p + 0x7A4) = 0x14;
    *(u32*)(p + 0x7B4) |= 1;

    if (*(void (**)(void*))(p + 0x80C) != 0)
        (*(void (**)(void*))(p + 0x80C))(p);

    PlayerUpdateHeldSlots(p);

    fn_800913EC(*(int*)(p + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)(p + 0xD4), 1.0f, 0);
}

// Picks the player's held-slot state from the slot word at 0x7D0
// (name is a guess).
void PlayerSelectHeldState(void* owner)
{
    u8* p = (u8*)owner;

    if (*(int*)(p + 0x7D0) != 0)
        *(int*)(p + 0x7A8) = 3;
    else
        *(int*)(p + 0x7A8) = 1;
}

// Pushes the held-slot state selected by the word at 0x7D0 into the action
// state, unless the object is already in state 1 (name is a guess).
void PlayerApplyHeldSlotState(void* owner)
{
    u8* p = (u8*)owner;

    if (*(int*)(p + 0x7D0) != 0)
    {
        if (*(void (**)(void*))(p + 0x814) != 0)
            (*(void (**)(void*))(p + 0x814))(p);

        *(int*)(p + 0x7A4) = 3;
        *(u32*)(p + 0x7B4) |= 1;

        if (*(void (**)(void*))(p + 0x80C) != 0)
            (*(void (**)(void*))(p + 0x80C))(p);

        PlayerUpdateHeldSlots(p);

        fn_800913EC(*(int*)(p + 0x7C), 1.0f, 0);
        fn_800913EC(*(int*)(p + 0xD4), 1.0f, 0);
    }
    else
    {
        if (*(int*)(p + 0x960) == 1)
            return;

        if (*(void (**)(void*))(p + 0x814) != 0)
            (*(void (**)(void*))(p + 0x814))(p);

        *(int*)(p + 0x7A4) = 1;
        *(u32*)(p + 0x7B4) |= 1;

        if (*(void (**)(void*))(p + 0x80C) != 0)
            (*(void (**)(void*))(p + 0x80C))(p);

        PlayerUpdateHeldSlots(p);

        fn_800913EC(*(int*)(p + 0x7C), 1.0f, 0);
        fn_800913EC(*(int*)(p + 0xD4), 1.0f, 0);
    }
}


// Forwards a float value to both of the player's held-weapon slots when the
// player is in action state 0x16 (name is a guess).
void Fn8006CD84(Player* player, int hand, float value)
{
    u8* p = (u8*)player;

    if (*(int*)(p + 0x7A4) == 0x16)
    {
        Fn8008E33C(*(int*)(p + 0x7C), hand, value);
        Fn8008E33C(*(int*)(p + 0xD4), hand, value);
    }
}

extern "C" void fn_8008FFFC(int slot, int value);
void Fn800901AC(int slot, int value);

// Clears (flag == 0) or sets (flag != 0) the two held-weapon slots of a player
// that is in action state 0x16 (name is a guess; offsets are from retail).
void Fn8006CDE8(Player* player, int value, int flag)
{
    u8* p = (u8*)player;

    if (*(int*)(p + 0x7A4) == 0x16)
    {
        if (flag != 0)
        {
            fn_8008FFFC(*(int*)(p + 0x7C), value);
            fn_8008FFFC(*(int*)(p + 0xD4), value);
        }
        else
        {
            Fn800901AC(*(int*)(p + 0x7C), value);
            Fn800901AC(*(int*)(p + 0xD4), value);
        }
    }
}

// Stores one pending held-slot entry into both slot groups and enters action
// state 0x16 (name is a guess; offsets are from retail).
void Fn8006CE5C(Player* player, int item, int index, int flags, int speed,
                int param6, int param7)
{
    player->held.nextItem[index] = item;
    player->held.nextFlags[index] = flags;
    player->held.nextSpeed[index] = speed;
    player->held.unk40 = param6;
    player->held.unk44 = param7;
    player->heldB.nextItem[index] = item;
    player->heldB.nextFlags[index] = flags;
    player->heldB.nextSpeed[index] = speed;
    player->heldB.unk40 = param6;
    player->heldB.unk44 = 0;

    if ((flags & 0x10) != 0)
    {
        player->held.unk48 = -1;
        player->heldB.unk48 = -1;
    }
    else
    {
        player->held.unk48 = item;
        player->heldB.unk48 = item;
    }

    if (player->leave != 0)
        player->leave(player);

    player->state = 0x16;
    player->flags |= 1;

    if (player->enter != 0)
        player->enter(player);

    PlayerUpdateHeldSlots(player);

    fn_800913EC(player->held.handle, 1.0f, 0);
    fn_800913EC(player->heldB.handle, 1.0f, 0);
}

// Stores one pending held-slot entry into both slot groups and refreshes the
// three stream slots (name is a guess; offsets are from retail).
void fn_8006CF44(void* owner, int item, int index, unsigned int flags, int speed,
                 int param6, int param7)
{
    Player* p = (Player*)owner;

    p->heldC.nextItem[index] = item;
    p->heldC.nextFlags[index] = flags;
    p->heldC.nextSpeed[index] = speed;
    p->heldC.unk40 = param6;
    p->heldC.unk44 = param7;

    if ((flags & 0x10) != 0)
        p->heldC.unk48 = -1;
    else
        p->heldC.unk48 = item;

    for (int i = 0; i < 3; i++)
    {
        fn_8008F230(p->heldC.handle, i, 1, 0.0f);

        if (p->heldC.nextItem[i] != -1)
            fn_80090778(p->heldC.handle, i, p->heldC.nextItem[i], p->heldC.nextFlags[i], p->id, p,
                        (float)p->heldC.nextSpeed[i] / 4096.0f);
        else
            fn_80090390(p->heldC.handle, i);
    }
}

// Enters the player's held-slot action state 0x0D and refreshes the slots
// (name is a guess; offsets are from retail).
void fn_8006D038(void* owner)
{
    u8* p = (u8*)owner;

    *(u32*)(p + 0x50) |= 0x1000002;
    *(u32*)(p + 0x7B4) |= 0x10000;

    if (*(void (**)(void*))(p + 0x814) != 0)
        (*(void (**)(void*))(p + 0x814))(p);

    *(int*)(p + 0x7A4) = 0xD;
    *(u32*)(p + 0x7B4) |= 1;

    if (*(void (**)(void*))(p + 0x80C) != 0)
        (*(void (**)(void*))(p + 0x80C))(p);

    PlayerUpdateHeldSlots(p);

    fn_800913EC(*(int*)(p + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)(p + 0xD4), 1.0f, 0);
}

// Leaves the player's held-slot action state 0x0C and refreshes the slots
// (name is a guess; offsets are from retail).
void PlayerExitHeldSlotState0C(void* owner)
{
    u8* p = (u8*)owner;

    if (*(void (**)(void))(p + 0x814) != 0)
        (*(void (**)(void))(p + 0x814))();

    *(int*)(p + 0x7A4) = 0xC;
    *(u32*)(p + 0x7B4) |= 1;

    if (*(void (**)(void*))(p + 0x80C) != 0)
        (*(void (**)(void*))(p + 0x80C))(p);

    PlayerUpdateHeldSlots(p);

    fn_800913EC(*(int*)(p + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)(p + 0xD4), 1.0f, 0);
}

// Stores a value at offset 0x28 of the object (a setter; name is a guess).
void PlayerSetValue28(void* owner, int value)
{
    *(int*)((u8*)owner + 0x28) = value;
}

// Stores an int at offset 4 of the object (a setter; name is a guess).
void PlayerSetValue4(void* owner, int value)
{
    *(int*)((u8*)owner + 4) = value;
}

// Clears the player's held slots and re-enters the given action mode when the
// game state allows it (name is a guess; offsets are transcribed from retail).
void PlayerSetHeldSlotMode(void* owner, int mode)
{
    u8* q;
    int i;

    if (fn_802A1D04() != 0 && (mode == 1 || mode == 0))
        return;

    q = (u8*)owner;
    i = 0;
    do
    {
        fn_80090390(*(int*)((u8*)owner + 0x7C), i);
        fn_80090390(*(int*)((u8*)owner + 0xD4), i);
        *(int*)(q + 0x80) = -1;
        i++;
        *(int*)(q + 0xD8) = -1;
        q += 4;
    } while (i < 3);

    if (*(int*)((u8*)owner + 0x960) == 1 && (u32)mode <= 1)
        return;

    if (*(void (**)(void*))((u8*)owner + 0x814) != 0)
        (*(void (**)(void*))((u8*)owner + 0x814))(owner);

    *(int*)((u8*)owner + 0x7A4) = mode;
    *(u32*)((u8*)owner + 0x7B4) |= 1;

    if (*(void (**)(void*))((u8*)owner + 0x80C) != 0)
        (*(void (**)(void*))((u8*)owner + 0x80C))(owner);

    PlayerUpdateHeldSlots(owner);

    fn_800913EC(*(int*)((u8*)owner + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)((u8*)owner + 0xD4), 1.0f, 0);
}

// Switches the player to the given held-item action mode and refreshes the
// held slots (name is a guess; offsets are transcribed from retail).
void PlayerSetActionMode(void* owner, int mode)
{
    if (*(int*)((u8*)owner + 0x960) == 1 && (mode == 1 || mode == 0))
        return;

    if (*(void (**)(void*))((u8*)owner + 0x814) != 0)
        (*(void (**)(void*))((u8*)owner + 0x814))(owner);

    *(int*)((u8*)owner + 0x7A4) = mode;
    *(u32*)((u8*)owner + 0x7B4) |= 1;

    if (*(void (**)(void*))((u8*)owner + 0x80C) != 0)
        (*(void (**)(void*))((u8*)owner + 0x80C))(owner);

    PlayerUpdateHeldSlots(owner);

    fn_800913EC(*(int*)((u8*)owner + 0x7C), 1.0f, 0);
    fn_800913EC(*(int*)((u8*)owner + 0xD4), 1.0f, 0);
}

// Callbacks installed on the player when it holds a given item (offsets are
// transcribed from retail; field names are guesses).
struct PlayerSlotCallbacks
{
    void (*unk80C)();
    void (*unk810)();
    void (*unk814)();
    void (*unk818)();
    int unk81C;
    int unk820;
    int unk824;
    int unk828;
};

// One row of the held-item callback tables in .data (name and id pointers,
// then the callbacks copied into the player). Field names are guesses.
struct PlayerSlotDef
{
    const char* name;
    const void* id;
    PlayerSlotCallbacks callbacks;
};

extern "C" PlayerSlotDef lbl_803948C0[];
extern "C" PlayerSlotDef lbl_80394190[];

// Installs the callback set of the held item `id` for the given slot kind
// (1 = no item, otherwise a weapon). Returns 1 when a row matched, 0 if not.
int PlayerSetSlotCallbacks(void* owner, int kind, const void* id)
{
    PlayerSlotCallbacks* callbacks = (PlayerSlotCallbacks*)((u8*)owner + 0x80C);

    if (kind == 1)
    {
        for (int i = 0; i < 9; i++)
        {
            if (id == lbl_803948C0[i].id)
            {
                *callbacks = lbl_803948C0[i].callbacks;
                return 1;
            }
        }
    }
    else
    {
        for (int i = 0; i < 0x2E; i++)
        {
            if (id == lbl_80394190[i].id)
            {
                *callbacks = lbl_80394190[i].callbacks;
                return 1;
            }
        }
    }

    return 0;
}

extern "C" void* memset(void*, int, unsigned long);
extern "C" u8 __upper_map[256];

void AiLoadAssets(void);
extern "C" void fn_80136DC8(void);
extern "C" void fn_8013A0CC(void);
extern "C" void fn_8018B100(void);
extern "C" void fn_801963E0(void);
void AiLoadAssets_801B8080(void);
extern "C" void fn_801C9F50(void);
extern "C" void fn_801D09FC(void);
extern "C" void fn_801EA660(void);
extern "C" void fn_801F157C(void);
extern "C" void fn_80209A14(void);
extern "C" void fn_80210B64(void);
extern "C" void fn_80227B9C(void);
extern "C" void fn_8023704C(void);

void GunLoadAssets();
void GrenadeLoadSounds();
void InitGhostActionAssets();
void GunHostLoadSounds();
void HostLoadSounds();

// Lazily computed name hash used to fill the `id` fields of the held-item
// tables (name is a guess; the shape is transcribed from retail).
static inline u32 PlayerNameHash(const char* name)
{
    u32 hash = 0;
    int count = 0;
    const u8* p = (const u8*)name;

    if (p == 0)
        return 0;

    while (*p != 0)
    {
        u32 c;
        if ((signed char)*p == -1)
            c = 0xFFFFFFFF;
        else
            c = __upper_map[*p];
        hash *= 31;
        hash += c & 0xFF;
        p++;
        count++;
    }

    return hash % 0xFFFFFFFF;
}

// State block at player+0x7A4 reset by PlayerInitGunState (offsets and field
// names are guesses; sizes come from the retail memset).
struct PlayerGunState
{
    int field_00;
    int field_04;
    int field_08;
    int field_0C;
    u32 flags;
    int field_14;
    u8 pad_18[0xC];
    float f24;
    int field_28;
    int field_2C;
    int field_30;
    float f34;
    u8 pad_38[4];
    int field_3C;
    float f40;
    u8 pad_44[0x8];
    int field_4C;
    int field_50;
    int field_54;
    float f58;
    float f5C;
    float f60;
    u8 pad_64[0x24];
};

// Initialises the player's gun/held-item state, hashes the held-item tables
// and loads the assets of every weapon type (name is a guess; offsets and
// calls are transcribed from retail).
void PlayerInitGunState(void* owner)
{
    u8* p = (u8*)owner;
    PlayerGunState* state = (PlayerGunState*)(p + 0x7A4);
    PlayerSlotDef* def;
    int i;

    memset(state, 0, 0x88);

    state->flags = 0;
    state->field_00 = 3;
    state->field_04 = 3;
    state->field_08 = 0;
    state->field_0C = 0;
    state->field_14 = -1;
    state->f24 = 0.0f;
    state->field_28 = 0;
    state->field_2C = 1;
    state->field_30 = 0;
    state->f34 = 10000.0f;
    state->field_3C = 0;
    state->f40 = 100.0f;
    state->field_50 = -1;
    state->field_54 = -1;
    state->field_4C = 0;
    state->f58 = 0.0f;
    state->f5C = 0.0f;
    state->f60 = 5000.0f;

    def = lbl_80394190;
    for (i = 0; i < 0x17; i++)
    {
        def[0].id = (const void*)PlayerNameHash(def[0].name);
        def[1].id = (const void*)PlayerNameHash(def[1].name);
        def += 2;
    }

    for (i = 0; i < 9; i++)
        lbl_803948C0[i].id = (const void*)PlayerNameHash(lbl_803948C0[i].name);

    if (*(int*)(p + 0x26E4) == 0)
        PlayerSetSlotCallbacks(p, 2, *(const void**)(*(int*)(p + 0x26C4) + 0x174));
    else
        PlayerSetSlotCallbacks(p, *(u32*)(*(int*)(p + 0x26E4) + 0x38) >> 24,
                               *(const void**)(*(int*)(p + 0x26C8) + 0x174));

    state->flags &= ~0x20u;
    state->flags &= ~0x40u;
    state->flags &= ~0x100u;
    state->flags &= ~0x200u;

    GunLoadAssets();
    AiLoadAssets();
    fn_80136DC8();
    fn_8013A0CC();
    GrenadeLoadSounds();
    fn_8018B100();
    fn_801963E0();
    AiLoadAssets_801B8080();
    fn_801C9F50();
    fn_801D09FC();
    fn_801EA660();
    fn_801F157C();
    fn_80209A14();
    fn_80210B64();
    InitGhostActionAssets();
    fn_80227B9C();
    fn_8023704C();
    GunHostLoadSounds();
    HostLoadSounds();
}

// Resets the player's gun timer (player+0x7D8) to its default value. Name is
// a guess; the offset is transcribed from retail.
// auto_inline off: retail calls it (fn_800769A0) instead of inlining.
#pragma auto_inline off
void PlayerResetGunTimer(void* owner)
{
    *(float*)((u8*)owner + 0x7D8) = 10000.0f;
}
#pragma auto_inline on

// Calls the player's callback at offset 0x824 if one is installed
// (name is a guess; the offset is transcribed from retail).
void PlayerCallCallback824(void* owner)
{
    if (*(void (**)(void))((u8*)owner + 0x824) != 0)
        (*(void (**)(void))((u8*)owner + 0x824))();
}

// Calls the player's callback at offset 0x820 if one is installed
// (name is a guess; the offset is transcribed from retail).
void PlayerCallCallback820(void* owner)
{
    if (*(void (**)(void))((u8*)owner + 0x820) != 0)
        (*(void (**)(void))((u8*)owner + 0x820))();
}

// Calls the player's callback at offset 0x81C if one is installed
// (name is a guess; the offset is transcribed from retail).
void PlayerCallCallback81c(void* owner)
{
    if (*(void (**)(void))((u8*)owner + 0x81C) != 0)
        (*(void (**)(void))((u8*)owner + 0x81C))();
}

extern "C" int lbl_804D2960;
extern "C" float lbl_804D296C;
extern "C" float lbl_804D2970;
extern "C" float lbl_804D2978;
extern "C" float lbl_804D297C;
extern "C" float lbl_804D2980;
extern "C" float lbl_804D2984;
extern "C" float lbl_804D2988;
extern "C" float lbl_804D298C;

void WeatherSetF98(float value);
int ActorPlayAnim(int actor, unsigned long anim, int mask);
extern "C" int rand(void);

// Handles one gun/held-item message (message ids and offsets are transcribed
// from retail; names are guesses). Returns 0 for an unknown message.
int PlayerHandleGunEvent(void* owner, void* data)
{
    u8* p = (u8*)owner;
    u8* d = (u8*)data;
    int msg = *(int*)(d + 4);

    if (msg == 0x3B99A50D)
    {
        *(float*)(p + 0x7A0) = (float)*(u32*)(d + 0xC);
        return 1;
    }

    if (msg < 0x3B99A50D)
    {
        if (msg == (int)0xE65BB939)
        {
            lbl_804D2960 = *(int*)(d + 0xC) != 0;
            return 1;
        }

        if (msg < (int)0xE65BB939)
        {
            if (msg == (int)0xAD6DA4DD)
            {
                if (*(int*)(d + 0xC) < 1)
                {
                    lbl_804D298C = -1.0f;
                    lbl_804D2988 = lbl_804D298C;
                }
                else
                {
                    lbl_804D2978 = lbl_804D296C;
                    lbl_804D297C = lbl_804D2970;
                    lbl_804D298C = (float)*(u32*)(d + 0xC);
                    lbl_804D2988 = lbl_804D298C;
                }
                return 1;
            }

            if (msg < (int)0xAD6DA4DD && msg == (int)0xAA25D309)
            {
                if (*(int*)(d + 0xC) != 0)
                {
                    *(float*)(p + 0x798) = -1.0f;
                    *(float*)(p + 0x79C) =
                        360.0f * ((float)(u32)rand() / 32767.0f);
                    *(float*)(p + 0x7A0) = -1.0f;
                    if (*(int*)(p + 0x794) == 0)
                    {
                        ActorPlayAnim(*(int*)(p + 0x38), 0x7B3A7CF7,
                                      *(int*)(p + 0x38));
                        *(int*)(p + 0x794) = 1;
                    }
                }
                else if (*(int*)(p + 0x794) != 0)
                {
                    WeatherSetF98(0.0f);
                    ActorPlayAnim(*(int*)(p + 0x38), 0xEC152137,
                                  *(int*)(p + 0x38));
                    *(int*)(p + 0x794) = 0;
                }
                return 1;
            }
        }
        else if (msg == 0x3A90169B)
        {
            *(float*)(p + 0x79C) = (float)*(u32*)(d + 0xC);
            return 1;
        }
    }
    else
    {
        if (msg == 0x7386CCFC)
        {
            if (lbl_804D2988 > 0.0f)
                lbl_804D2984 = (float)*(u32*)(d + 0xC);
            else
                lbl_804D2970 = (float)*(u32*)(d + 0xC);
            return 1;
        }

        if (msg < 0x7386CCFC)
        {
            if (msg == 0x61ACC3D8)
            {
                *(float*)(p + 0x798) = (float)*(u32*)(d + 0xC);
                return 1;
            }
        }
        else if (msg == 0x7386CDEA)
        {
            if (lbl_804D2988 > 0.0f)
                lbl_804D2980 = (float)*(u32*)(d + 0xC);
            else
                lbl_804D296C = (float)*(u32*)(d + 0xC);
            return 1;
        }
    }

    return 0;
}

// Stores a value into a global float (looks like a scale/time setter; the
// global's meaning is a guess).
extern "C" float lbl_804D2948;

void SetGlobalFloat8006DB74(float value)
{
    lbl_804D2948 = value;
}

// Releases the handle stored at +0x708 and marks the slot empty (-1).
// The owner type and the callee's contract are guesses.
extern "C" void fn_8016EEF4(int handle);

void ReleaseHandle8006DB7C(void* owner)
{
    u8* p = (u8*)owner;
    int handle = *(int*)(p + 0x708);

    if (handle != -1)
    {
        fn_8016EEF4(handle);
        *(int*)(p + 0x708) = -1;
    }
}

// --- helpers and data used by PlayerUpdateGunMotion -----------------------

struct Actor;
struct PlaceF;

// Animation/model helpers defined in other units (the names are their C++
// manglings; the parameter types and meanings are guesses).
int ModelBoneCount(int model);
char* ModelAnimate(int model, char* anim, int flag);
void AnimApply(int slots, char* anim, int animData, int boneCount);
void PlacementToMatrix(Mtx34* mtx, PlaceF* place);
int PlayerInHost(Actor* actor);
void ActorGetMatrix(Mtx34* out, Actor* actor);
void ModelSetMatrix(int model, Mtx34* mtx, char* anim);
void ActorRelinkOwners(Actor* actor);
void SplineQuatRotateRamp(float* anim, float value, int boneA, int boneB,
                          unsigned long owner);
void SplineQuatRotateRange(float value, float* anim, int boneA, int boneB,
                           unsigned long owner);

int AnimTrackAnimate(int actor, int model, int count, void* out);
extern "C" int fn_8003A1F0(int, int, int);
extern "C" void fn_8009F63C(void*, void*);
extern "C" void fn_8009F44C(void*, void*, void*);
extern "C" float fn_800E1020(float*);
extern "C" void fn_800E1098(float, float*, float*);
extern "C" void fn_8008F4EC(int, int);
extern "C" int fn_800F94C8(int);
extern "C" int fn_800C64E4(void);
extern "C" float fabsf(float);
void PlayerCollisionMove(void*, float*);
void PlayerGunFxUpdate(float, void*);
extern "C" void fn_80075F94(float dt, u8* p, float* move);
extern "C" void fn_80075560(u8* p, float dt);

// Per-frame motion update of a player holding an item: advances the streamed
// slot offsets, integrates the drift/random walk of the hand, moves the model
// and picks the animation. Message ids and offsets are transcribed from
// retail; the name and the field meanings are guesses.
void PlayerUpdateGunMotion(float dt, void* owner)
{
    u8* p = (u8*)owner;
    float streamPos[3];
    float move[3];
    float delta[3];
    float pred[3];
    float vx;
    float vy;
    float vz;
    Mtx34 mtx;
    int i;

    streamPos[0] = 0.0f;
    streamPos[1] = 0.0f;
    streamPos[2] = 0.0f;
    move[0] = 0.0f;
    move[1] = 0.0f;
    move[2] = 0.0f;

    *(int*)(p + 0x660) = 0;
    *(int*)(p + 0x664) = 0;
    *(int*)(p + 0x668) = 0;
    *(int*)(p + 0x640) = 0;

    if (p != 0 && (*(u32*)(p + 0x4C) & 1) != 0)
    {
        int handle = fn_800498D0(p);
        int boneCount = ModelBoneCount(*(int*)(p + 0x58));
        char* anim;
        int place;

        AnimTrackAnimate(handle, *(int*)(p + 0x58), boneCount, *(void**)(p + 0x140C));
        anim = ModelAnimate(*(int*)(p + 0x58), 0, 0);
        place = fn_8003A1F0(*(int*)(p + 0x58), *(int*)(p + 0x140C), (int)anim);
        PlacementToMatrix((Mtx34*)p, (PlaceF*)place);

        *(float*)(p + 0x67C) = (float)*(int*)(p + 0x24);
        *(float*)(p + 0x680) = (float)*(int*)(p + 0x28);
        *(float*)(p + 0x684) = (float)*(int*)(p + 0x2C);
        return;
    }

    fn_800913EC(*(int*)(p + 0xD4), dt, streamPos);
    *(int*)(p + 0x660) += (int)streamPos[0];
    *(int*)(p + 0x664) += (int)streamPos[1];

    if ((*(u32*)(p + 0x50) & 4) == 0)
    {
        fn_8009F63C(&mtx, p);

        vx = *(float*)(p + 0x650);
        vy = *(float*)(p + 0x654);
        vz = *(float*)(p + 0x658);
        if (vx != 0.0f || vy != 0.0f || vz != 0.0f)
        {
            move[0] = vx * dt;
            move[1] = vy * dt;
            move[2] = vz * dt;
        }

        if (*(u32*)(p + 0x7B4) & 0x20)
            *(int*)(p + 0x660) = 0;
        if (*(u32*)(p + 0x7B4) & 0x40)
            *(int*)(p + 0x664) = 0;

        fn_8009F44C((void*)(p + 0x66C), &mtx, (void*)(p + 0x660));

        if (fabsf(move[0]) > 0.0f || fabsf(move[1]) > 0.0f ||
            fabsf(move[2]) > 1.0f)
        {
            *(float*)(p + 0x6CC) = move[0];
            *(float*)(p + 0x6D0) = move[1];
            *(float*)(p + 0x6D4) = move[2];
            PlayerCollisionMove(p, move);

            if (!(fabsf(*(float*)(p + 0x650)) > 0.0f ||
                  fabsf(*(float*)(p + 0x654)) > 0.0f ||
                  fabsf(*(float*)(p + 0x658)) > 0.0f))
            {
                move[0] = 0.0f;
                move[1] = 0.0f;
                move[2] = 0.0f;
            }
        }
        else if ((PlayerInHost((Actor*)p) == 0 ||
                  (*(u32*)(*(int*)(p + 0x26E4) + 0x38) >> 24) != 1) &&
                 *(int*)(p + 0x7A4) != 0xC)
        {
            delta[0] = *(float*)(p + 0x67C) - *(float*)(p + 0x6D8);
            delta[1] = *(float*)(p + 0x680) - *(float*)(p + 0x6DC);
            delta[2] = *(float*)(p + 0x684) - *(float*)(p + 0x6E0);

            if (fn_800E1020(delta) < 0.01f)
            {
                delta[0] = *(float*)(p + 0x6CC);
                delta[1] = *(float*)(p + 0x6D0);
                delta[2] = *(float*)(p + 0x6D4);
            }

            if (fn_800E1020(delta) < 0.01f)
            {
                float randA = (float)rand() / 32767.0f;
                float randB = (float)rand() / 32767.0f;

                delta[2] = -1.0f;
                delta[1] = randA / 20.0f - 0.1f;
                delta[0] = randB / 20.0f - 0.1f;
            }

            fn_800E1098(0.75f, delta, delta);
            PlayerCollisionMove(p, delta);

            if (fn_800E1020(delta) > 1.0f)
            {
                move[0] = delta[0];
                move[1] = delta[1];
                move[2] = delta[2];
            }
            else
            {
                move[0] = 0.0f;
                move[1] = 0.0f;
                move[2] = 0.0f;
            }
        }

        *(float*)(p + 0x6D8) = *(float*)(p + 0x67C);
        *(float*)(p + 0x6DC) = *(float*)(p + 0x680);
        *(float*)(p + 0x6E0) = *(float*)(p + 0x684);

        if (dt == 0.0f)
        {
            *(float*)(p + 0x650) = 0.0f;
            *(float*)(p + 0x654) = 0.0f;
            *(float*)(p + 0x658) = 0.0f;
        }
        else
        {
            float scale = 1.0f / dt;

            *(float*)(p + 0x650) = move[0] * scale;
            *(float*)(p + 0x654) = move[1] * scale;
            *(float*)(p + 0x658) = move[2] * scale;
        }

        pred[0] = move[0] + (float)*(int*)(p + 0x66C);
        pred[1] = move[1] + (float)*(int*)(p + 0x670);
        pred[2] = move[2] + (float)*(int*)(p + 0x674);

        fn_80075F94(dt, p, pred);

        *(float*)(p + 0x67C) += move[0] + (float)*(int*)(p + 0x66C);
        *(float*)(p + 0x680) += move[1] + (float)*(int*)(p + 0x670);
        if ((*(u32*)(p + 0x7B4) & 0x100) == 0)
            *(float*)(p + 0x684) += move[2];
        else if (move[2] < 0.0f)
            *(float*)(p + 0x684) += move[2];

        fn_80075560(p, dt);

        if ((*(u32*)(p + 0x50) & 0x20000) == 0)
        {
            *(int*)(p + 0x24) = (int)*(float*)(p + 0x67C);
            *(int*)(p + 0x28) = (int)*(float*)(p + 0x680);
            *(int*)(p + 0x2C) = (int)*(float*)(p + 0x684);
        }
        else
        {
            *(float*)(p + 0x1474) = *(float*)(p + 0x67C);
            *(float*)(p + 0x1478) = *(float*)(p + 0x680);
            *(float*)(p + 0x147C) = *(float*)(p + 0x684);
            *(int*)(p + 0x1444) = (int)*(float*)(p + 0x67C);
            *(int*)(p + 0x1448) = (int)*(float*)(p + 0x680);
            *(int*)(p + 0x144C) = (int)*(float*)(p + 0x684);
        }

        if (*(u32*)(p + 0x678) & 0x20)
        {
            fn_8008F4EC(*(int*)(p + 0x7C), 0);
            *(u32*)(p + 0x678) &= ~0x20u;
        }
    }

    *(float*)(p + 0x65C) = fn_800E1020((float*)(p + 0x650));

    {
        char* anim = *(char**)(p + 0x140C);
        int animData;
        int boneCount;

        *(float*)(anim + 0x10) = *(float*)(p + 0x67C);
        *(float*)(anim + 0x14) = *(float*)(p + 0x680);
        *(float*)(anim + 0x18) = *(float*)(p + 0x684);

        animData = (int)ModelAnimate(*(int*)(p + 0x58), anim, 1);
        boneCount = ModelBoneCount(*(int*)(p + 0x58));
        AnimApply(*(int*)(p + 0xD4), anim, animData, boneCount);

        if ((*(u32*)(p + 0x7B4) & 0x100) == 0)
            *(int*)(p + 0x63C) = (int)streamPos[2];

        i = *(int*)(p + 0x78);
        if (i == 1)
        {
            u8 msgData[0x18];

            *(short*)(msgData + 4) = 0;
            SendMsg(*(int*)(*(int*)(p + 0x1BA0) + 0x38), 0x402, msgData);
            ActorGetMatrix(&mtx, (Actor*)(msgData + 0x10));
            ModelSetMatrix(*(int*)(p + 0x58), &mtx, anim);
        }
        else if (i == 0)
        {
            int host;
            int value;

            *(float*)(anim + 0x10) = 0.0f;
            *(float*)(anim + 0x14) = 0.0f;
            *(float*)(anim + 0x18) = 0.0f;

            if (anim[*(int*)(p + 0x12C4)] != (char)0xFF &&
                anim[*(int*)(p + 0x12B4)] != (char)0xFF)
            {
                if (fn_802A1D04() == 0)
                {
                    value = fn_800F94C8(*(int*)(p + 0x184));
                    if (fn_800C64E4() == value)
                    {
                        host = PlayerInHost((Actor*)p);
                        SplineQuatRotateRamp(
                            (float*)anim, *(float*)(p + 0x1F0),
                            (u8)anim[*(int*)(p + 0x12C4)],
                            (u8)anim[*(int*)(p + 0x12B4)],
                            *(u32*)(*(int*)(p + 0x26C4 + host * 4)));
                        goto matrix_done;
                    }
                }

                if (fn_802A1D04() != 0)
                {
                    float val = *(float*)(p + 0x1F0) * 0.5f;
                    int bone = (u8)anim[*(int*)(p + 0x12C4)];

                    host = PlayerInHost((Actor*)p);
                    SplineQuatRotateRange(val, (float*)anim, bone, bone,
                                          *(u32*)(*(int*)(p + 0x26C4 + host * 4)));
                    bone = (u8)anim[*(int*)(p + 0x12B8)];
                    host = PlayerInHost((Actor*)p);
                    SplineQuatRotateRange(val, (float*)anim, bone, bone,
                                          *(u32*)(*(int*)(p + 0x26C4 + host * 4)));
                }
            }

        matrix_done:
            ActorGetMatrix(&mtx, (Actor*)p);
            ModelSetMatrix(*(int*)(p + 0x58), &mtx, anim);
        }
    }

    if (PlayerInHost((Actor*)p) != 0 &&
        *(float*)(*(int*)(p + 0x738) + 8) > 0.0f)
    {
        if (ActorPlayAnim(*(int*)(*(int*)(p + 0x26E4) + 0x38), 0xFB2744AA,
                          *(int*)(p + 0x38)) == 0)
        {
            u32* dst = (u32*)*(int*)(p + 0x26E4);
            const u32* src = (const u32*)p;

            for (i = 0; i < 0xC; i++)
                dst[i] = src[i];
            ActorRelinkOwners((Actor*)p);
        }
    }

    PlayerGunFxUpdate(dt, p);

    if (*(float*)(p + 0x734) < 1.0f)
    {
        float timer = *(float*)(p + 0x734) + dt / 4000.0f;

        *(float*)(p + 0x734) = timer;
        *(float*)(p + 0x734) = timer < 1.0f ? timer : 1.0f;
    }
}

extern "C" int fn_8021284C(int);
extern "C" int fn_80212814(int, int, int, int, int, int);
extern "C" int fn_802127A0(int, int, int, int*, int, int, int);

// Handles message 0x415 for the audio object referenced by the message data:
// releases the channel when the id is -1, otherwise starts the sound with or
// without the extra parameter block. Message id and callees are transcribed
// from retail; the name and the data layout are guesses.
int PlayerHandleSoundMsg(int unused, int msg, int* data)
{
    int result;

    switch (msg) {
    case 0x415: {
        int id = data[1];
        int obj = data[0];

        if (id != -1) {
            if (data[3] != 0)
                result = fn_802127A0(*(int*)(obj + 0x38), id, data[2], data + 4,
                                     1, 0, 0);
            else
                result = fn_80212814(*(int*)(obj + 0x38), id, data[2], 1, 0, 0);
        } else {
            result = fn_8021284C(*(int*)(obj + 0x38));
        }
        break;
    }
    default:
        result = 0;
        break;
    }

    return result;
}

struct Player;

int AssetFind(unsigned long, unsigned long);
void PlayerModelUpdate(Player* player);
extern "C" void fn_800C64FC(int);
// Defined as (int slot, float dt) in u_800C5028.cpp; this caller passes only f1
// (r3 is left over from the previous call), so the float-only prototype is
// kept here: declaring (int, float) would force an int argument and change bytes.
extern "C" void fn_800C6D08(float);

// Per-frame model/animation update of a player-like object, including the
// host-tracking matrix copies done for state 1 and the per-state model matrix
// setup. Offsets and message ids are transcribed from retail; the name and the
// field meanings are guesses.
void PlayerModelAnimUpdate(float dt, void* owner)
{
    u8* p = (u8*)owner;
    float stream[3];
    Mtx34 mtx;
    int animData;
    int boneCount;
    int state;

    if ((*(u32*)(p + 0x50) & 0x4000) != 0 || (*(u32*)(p + 0x50) & 0x8000) != 0)
    {
        float f0;
        float f1;
        float f2;
        float f3;
        float* anim = (float*)*(int*)(p + 0x1400);

        fn_800913EC(*(int*)(p + 0x7C), dt, stream);
        animData = (int)ModelAnimate(*(int*)(p + 0x54), (char*)anim, 1);
        f0 = anim[0];
        f1 = anim[1];
        f2 = anim[2];
        f3 = anim[3];
        boneCount = ModelBoneCount(*(int*)(p + 0x54));
        AnimApply(*(int*)(p + 0x7C), (char*)anim, animData, boneCount);
        anim[0] = f0;
        anim[1] = f1;
        anim[2] = f2;
        anim[3] = f3;
        goto after_anim;
    }

    if (*(u32*)(p + 0x4C) & 1)
    {
        u8 msg[0x10];

        boneCount = ModelBoneCount(*(int*)(p + 0x54));
        AnimTrackAnimate(*(int*)(p + 0x38), *(int*)(p + 0x54), boneCount,
                    *(void**)(p + 0x1400));
        if (PlayerInHost((Actor*)p) == 0)
        {
            *(int*)(msg + 4) = AssetFind(0xD9044CBB, 0x50EC64DA);
            *(int*)(msg + 8) = 1;
            *(int*)(msg + 12) = 1;
            SendMsg(*(int*)(p + 0x38), 0xC02, msg);
        }
        goto finished;
    }

    fn_800913EC(*(int*)(p + 0x7C), dt, stream);
    animData = (int)ModelAnimate(*(int*)(p + 0x54), *(char**)(p + 0x1400), 1);
    if (*(u32*)(p + 0x50) & 0x200)
    {
        float g0;
        float g1;
        float g2;
        float g3;
        float* anim = (float*)*(int*)(p + 0x1400);

        g0 = anim[0];
        g1 = anim[1];
        g2 = anim[2];
        g3 = anim[3];
        boneCount = ModelBoneCount(*(int*)(p + 0x54));
        AnimApply(*(int*)(p + 0x7C), (char*)anim, animData, boneCount);
        anim[0] = g0;
        anim[1] = g1;
        anim[2] = g2;
        anim[3] = g3;
        *(int*)(p + 0x78) = 0;
        *(u32*)(p + 0x50) &= ~0x200u;
    }
    else
    {
        boneCount = ModelBoneCount(*(int*)(p + 0x54));
        AnimApply(*(int*)(p + 0x7C), *(char**)(p + 0x1400), animData, boneCount);
    }

after_anim:
    state = *(int*)(p + 0x78);
    if (state == 1)
    {
        float* anim;

        ActorGetMatrix(&mtx, (Actor*)*(int*)(p + 0x1BA0));
        if (*(u32*)(p + 0x50) & 0x4000)
        {
            anim = (float*)*(int*)(p + 0x1400);
            anim[0] = *(float*)(p + 0x1BF0);
            anim[1] = *(float*)(p + 0x1BF4);
            anim[2] = *(float*)(p + 0x1BF8);
            anim[3] = *(float*)(p + 0x1BFC);
            anim = (float*)*(int*)(p + 0x1400);
            anim[4] = *(float*)(p + 0x1BA8);
            anim[5] = *(float*)(p + 0x1BAC);
            anim[6] = *(float*)(p + 0x1BB0);
        }
        else if (*(u32*)(p + 0x50) & 0x8000)
        {
            *(float*)(p + 0x1474) = *(float*)(p + 0x1BA8);
            *(float*)(p + 0x1478) = *(float*)(p + 0x1BAC);
            *(float*)(p + 0x147C) = *(float*)(p + 0x1BB0);
            *(int*)(p + 0x1444) = (int)*(float*)(p + 0x1BA8);
            *(int*)(p + 0x1448) = (int)*(float*)(p + 0x1BAC);
            *(int*)(p + 0x144C) = (int)*(float*)(p + 0x1BB0);
        }
        ModelSetMatrix(*(int*)(p + 0x54), &mtx, *(char**)(p + 0x1400));
    }
    else if (state >= 0)
    {
        float* anim = (float*)*(int*)(p + 0x1400);

        anim[4] = 0.0f;
        anim[5] = 0.0f;
        anim[6] = 0.0f;
        ModelSetMatrix(*(int*)(p + 0x54), (Mtx34*)(p + 0x1450),
                       *(char**)(p + 0x1400));
    }

    if (*(int*)(p + 0x7A4) == 0xC || (*(u32*)(p + 0x50) & 0x8000) != 0)
    {
        PlayerModelUpdate((Player*)p);
        fn_800C64FC(*(int*)(p + 0x248));
        fn_800C6D08(1.0f);
    }

finished:
    ;
}

// Applies the animation of the secondary (0x12C) model when it has one.
// Offsets are transcribed from retail; the name and the field meanings are
// guesses.
void PlayerSubModelAnimUpdate(float dt, void* owner)
{
    u8* p = (u8*)owner;
    float stream[4];

    if (*(int*)(p + 0x12C) != -1)
    {
        int animData;

        fn_800913EC(*(int*)(p + 0x12C), dt, stream);
        animData = (int)ModelAnimate(*(int*)(p + 0x64),
                                     *(char**)(p + 0x1418), 1);
        AnimApply(*(int*)(p + 0x12C), *(char**)(p + 0x1418), animData,
                  ModelBoneCount(*(int*)(p + 0x64)));
    }
}

// --- the two held-item effect handles --------------------------------------

extern "C" int FxStart(int id, int arg1, int arg2);
extern "C" void fn_8016F018(int handle, int value);
extern "C" int lbl_804D452C;
extern "C" int lbl_804D4530;

// Moves a loop volume towards `limit` (at most 0x1000) by 1.25 per time unit.
static inline void PlayerFxVolumeApproach(int* volume, int limit, float dt)
{
    int target = 0x1000;
    int cur;

    if (limit < 0x1000)
        target = limit;
    cur = *volume;
    if (target < cur)
    {
        *volume = cur - (int)(1.25f * dt);
        if (*volume < target)
            *volume = target;
    }
    else
    {
        *volume = cur + (int)(1.25f * dt);
        if (*volume > target)
            *volume = target;
    }
}

// Ticks the two effect handles a player carries while holding an item (the
// charge sparkle at 0x708 and the pick-up glow at 0x710): starts / stops the
// effects and ramps their intensity toward a speed-dependent cap. Field
// offsets, effect ids and constants are transcribed from retail; the name and
// the field meanings are guesses.
void PlayerGunFxUpdate(float dt, void* owner)
{
    u8* p = (u8*)owner;
    int limit;

    if (PlayerInHost((Actor*)p) != 0)
    {
        if (*(int*)(p + 0x708) != -1)
        {
            fn_8016EEF4(*(int*)(p + 0x708));
            *(int*)(p + 0x708) = -1;
        }

        if (**(int**)(p + 0x26C8) == 0x1091C ||
            **(int**)(p + 0x26C8) == (int)0xA7F71344)
        {
            if (*(int*)(p + 0x710) == -1)
                *(int*)(p + 0x710) = FxStart(lbl_804D4530, 0, 0);

            limit = (int)(1500.0f +
                          (2596.0f * *(float*)(p + 0x65C)) /
                              *(float*)(*(int*)(p + 0x738) + 8));
            PlayerFxVolumeApproach((int*)(p + 0x714), limit, dt);

            if (*(int*)(p + 0x314) != 0)
                *(int*)(p + 0x714) = 0;

            if (*(int*)(p + 0x710) != -1)
                fn_8016F018(*(int*)(p + 0x710), *(int*)(p + 0x714));
        }
        else if (*(int*)(p + 0x710) != -1)
        {
            fn_8016EEF4(*(int*)(p + 0x710));
            *(int*)(p + 0x710) = -1;
        }
    
    }
    else
    {
        if (*(int*)(p + 0x708) == -1 &&
            ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) == 0 &&
            fn_80049940() == 0)
        {
            *(int*)(p + 0x708) = FxStart(lbl_804D452C, 0, 0);
            *(int*)(p + 0x70C) = 0xC80;
        }

        if (*(int*)(p + 0x710) != -1)
        {
            fn_8016EEF4(*(int*)(p + 0x710));
            *(int*)(p + 0x710) = -1;
        }

        limit = (int)(3200.0f +
                      (896.0f * *(float*)(p + 0x65C)) /
                          *(float*)(*(int*)(p + 0x738) + 8));
        PlayerFxVolumeApproach((int*)(p + 0x70C), limit, dt);

        if (*(int*)(p + 0x708) != -1)
            fn_8016F018(*(int*)(p + 0x708), *(int*)(p + 0x70C));
    }
}

void* OwnerGetInfo(u32);
void ActorAim(int*, Actor*, int);
void DebugPrintf(const char* fmt, ...);
extern "C" int fn_8001ACD4(void*, float*, float*, float*, float*, float*, u32,
                           u32 (*)(int*, float*), void*);
extern "C" void fn_80045EBC(void*);
extern "C" void fn_800A0168(void*, void*);
extern "C" void fn_800A0030(void*, void*, void*);
u32 PlayerCollisionCallback(int*, float*);
struct Plane
{
    Vec3 n;
    float d;
};

int PlaneToPlace(PlaceF* out, Plane* plane);

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Tells whether a vector is (nearly) zero. Inline: same test and name as in u_8002A274; retail repeats the block.
static inline int VecIsZero(const Vec3* v)
{
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);

    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0;
}

extern "C" int lbl_804D4518;   // prints the collision steps
extern "C" int lbl_804D451C;   // number of normals in lbl_80394A28
extern "C" int lbl_804D4520;
extern "C" int lbl_804D4524;   // number of contacts
extern "C" int lbl_804D4528;   // number of contacts of the previous iteration
extern "C" int lbl_804D4534;

// Player collision work area, .bss 0x80420048-0x8042386C in this order. Separate variables: retail keeps one
// base register for the section and a pointer of its own to each part (addi r21,r22,0x380c; stfs f4,0x4(r21)).
// The names are guesses from their use.
static Plane sContacts[0x100];         // 0x80420048
static int sContactHit[0x100];         // 0x80421048: set on contacts that block each other
static Plane sPrevContacts[0x100];     // 0x80421448
static int sPrevContactHit[0x100];     // 0x80422448
static float sContactDepth[0x100];     // 0x80422848: distance from the origin of the move to the contact
static Vec3 sContactPoint[0x100];      // 0x80422C48
static Vec3 sMotion;                   // 0x80423848
static Vec3 sPrevMotion;               // 0x80423854
static Vec3 sMoveOrigin;               // 0x80423860

extern "C" Vec3 lbl_80394A28;   // sum of the contact normals

extern "C" float __fabsf(float);
extern "C" double __frsqrte(double);
extern "C" float __fres(float);

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches: retail does the length math with ps_rsqrte/ps_res here. Returns the old length.
static inline float VecNormalizeC(Vec3* dst, const Vec3* src)
{
    float len;
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0)
    {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
        len = 0.0f;
    }
    else
    {
        double x = src->x;
        double y = src->y;
        double z = src->z;
        double r = __frsqrte(x * x + y * y + z * z);

        dst->x = x * r;
        dst->y = y * r;
        dst->z = z * r;
        len = __fres(r);
    }
    return len;
}

// Smaller and larger of two values. Inline: retail loads both values before the compare, the second one first.
static inline float Min(float a, float b)
{
    return (a < b) ? a : b;
}

static inline float Max(float a, float b)
{
    return (a > b) ? a : b;
}

static inline float Clamp(float x, float lo, float hi)
{
    return (x < lo) ? lo : (x > hi) ? hi : x;
}

// Retail loads all three values before the first store (same helper as in u_8002A274 and u_80068004).
static inline void VecSet(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// Dot product. Inline: the collision functions below repeat the same y, x, z multiply-add chain.
static inline float VecDot(const Vec3* a, const Vec3* b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// Dot product with a vector given by its parts. Inline: retail loads and multiplies the constants of the up
// vector (0, 0, 1), which a plain expression would fold away.
static inline float VecDotXyz(float x, float y, float z, const Vec3* v)
{
    return x * v->x + y * v->y + z * v->z;
}

// Tells whether two points are closer than the square root of `limit`. Inline: retail turns the compare
// into a 0/1 value (mfcr, srwi.) before testing it.
static inline int PointsNear(const Vec3* a, const Vec3* b, float limit)
{
    float x = a->x - b->x;
    float y = a->y - b->y;
    float z = a->z - b->z;

    return x * x + y * y + z * z < limit;
}

// What the collision query reports back: the slide normal and the point where the move stops.
struct CollisionResult
{
    Vec3 normal;                               // 0x00
    Vec3 point;                                // 0x0C
};

// Player collision: queries the level collision system with the player's
// motion, slides the motion along the contact planes (iterating a few times
// until it settles) and writes the corrected motion back into `motion`. The
// retail debug output calls it "Player Collision". Offsets and constants are
// transcribed from retail; the helper semantics and the name are guesses.
void PlayerCollisionMove(void* owner, float* motion)
{
    u8* p = (u8*)owner;
    Vec3 up = {0.0f, 0.0f, 1.0f};
    IVec3 raw;
    Vec3 ref0;
    Vec3 ref1;
    Vec3 ref2;
    Vec3 pos;
    CollisionResult contact;
    Vec3 prev;
    Vec3 nrm;
    Vec3 normMotion;
    Vec3 tmpVec;
    Mtx34 mtx;
    int i;
    int j;
    int iter;
    int touching = 0;
    int slide;
    float accX;
    float accY;
    float accZ;

    lbl_804D4520 = *(int*)(p + 0x740);
    if (lbl_804D4518 != 0)
    {
        DebugPrintf("\n--------------------\n");
        DebugPrintf("Start Player Collision\n");
    }

    if ((int)(*(u32*)(p + 0x62c) >> 24) == 2)
    {
        u8* info = (u8*)OwnerGetInfo(*(u32*)(p + 0x62c));

        if (*(u32*)(info + 0x7b4) & 0x40000)
            *(u32*)(p + 0x7b4) |= 0x40000;
    }

    pos = *(Vec3*)(p + 0x67c);
    pos.z += *(float*)(*(int*)(p + 0x738) + 0x68);

    ActorAim(&raw.x, (Actor*)p, 0);
    VecSet(&ref0, raw.x, raw.y, raw.z);
    fn_800E1098(*(float*)(*(int*)(p + 0x738) + 0x6c), &ref0.x, &ref0.x);

    ActorAim(&raw.x, (Actor*)p, 1);
    VecSet(&ref1, raw.x, raw.y, raw.z);
    fn_800E1098(*(float*)(*(int*)(p + 0x738) + 0x6c), &ref1.x, &ref1.x);

    ActorAim(&raw.x, (Actor*)p, 2);
    VecSet(&ref2, raw.x, raw.y, raw.z);
    if (*(u32*)(p + 0x7b4) & 0x80000)
        fn_800E1098(1.0f + *(float*)(*(int*)(p + 0x738) + 0x6c), &ref2.x, &ref2.x);
    else
        fn_800E1098(0.5f * *(float*)(*(int*)(p + 0x738) + 0x70) + *(float*)(*(int*)(p + 0x738) + 0x6c),
                    &ref2.x, &ref2.x);

    accX = accY = accZ = 0.0f;
    sMotion.x = motion[0];
    sMotion.y = motion[1];
    sMotion.z = motion[2];
    iter = 0;
    slide = 0;

    do
    {
        lbl_804D4524 = 0;
        *(float*)(p + 0x6bc) = 3.4028235e+38f;
        *(float*)(p + 0x6c0) = 0.0f;
        *(float*)(p + 0x6c4) = 0.0f;
        *(float*)(p + 0x6c8) = 0.0f;
        contact.normal.x = 0.0f;
        contact.normal.y = 0.0f;
        contact.normal.z = 0.0f;
        contact.point.x = 0.0f;
        contact.point.y = 0.0f;
        contact.point.z = 0.0f;

        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\tCollision Test from:   %f %f %f\n", pos.x, pos.y, pos.z);
            DebugPrintf("\tCollision Test motion: %f %f %f\n", sMotion.x, sMotion.y,
                        sMotion.z);
        }

        *(float*)(p + 0x14e8) = 0.0f;
        sPrevMotion = sMotion;
        sMoveOrigin = pos;

        if (fn_8001ACD4(p, &pos.x, &ref0.x, &ref1.x, &ref2.x, &sMotion.x, 0x10000000,
                        PlayerCollisionCallback, &contact) != 0)
        {
            if (*(void**)(p + 0x828) != 0)
                (*(void (**)(void*))(p + 0x828))(p);

            if (lbl_804D4518 != 0)
            {
                DebugPrintf("\tCollision Test hit 0: %f %f %f\n", contact.normal.x, contact.normal.y,
                            contact.normal.z);
                DebugPrintf("\tCollision Test hit 1: %f %f %f\n", contact.point.x, contact.point.y,
                            contact.point.z);
            }

            if (touching == 0 || (touching == 1 && !PointsNear(&prev, &contact.point, 1.22f)))
            {
                if (lbl_804D4518 != 0)
                    DebugPrintf("\tSliding\n");

                if (fn_800E1020(motion) > 0.99f)
                {
                    if (!(*(u32*)(p + 0x7b4) & 0x40000) && !(*(u32*)(p + 0x7b4) & 0x8000000))
                    {
                        accX = contact.point.x - pos.x;
                        accY = contact.point.y - pos.y;
                        accZ = 0.0f;
                    }
                    else
                    {
                        accX = contact.point.x - pos.x;
                        accY = contact.point.y - pos.y;
                        accZ = contact.point.z - pos.z;
                    }
                }

                if (*(u32*)(p + 0x50) & 0x20000000)
                    fn_80045EBC(p);

                if (lbl_804D4518 != 0)
                    DebugPrintf("\tPartial MotionVectorResult: %.2f %.2f %.2f\n", accX, accY, accZ);

                sMotion.x -= accX;
                sMotion.y -= accY;
                sMotion.z -= accZ;
                pos.x += accX;
                pos.y += accY;
                pos.z += accZ;
                prev = contact.point;
                VecNormalizeC(&nrm, &sMotion);

                for (i = 0; i < lbl_804D4524; i++)
                {
                    Plane hit;

                    if (!(*(u32*)(p + 0x7b4) & 0x40000) && !(*(u32*)(p + 0x7b4) & 0x8000000))
                    {
                        hit.n.x = sContacts[i].n.x;
                        hit.n.y = sContacts[i].n.y;
                        hit.n.z = 0.0f;
                        hit.d = 0.0f;
                    }
                    else
                    {
                        hit.n.x = sContacts[i].n.x;
                        hit.n.y = sContacts[i].n.y;
                        hit.n.z = sContacts[i].n.z;
                        hit.d = 0.0f;
                    }

                    if (!VecIsZero(&hit.n))
                    {
                        PlaceF frame;
                        PlaceF back;
                        Vec3 local;

                        // drop the part of the motion that goes into the plane
                        PlaneToPlace(&frame, &hit);
                        fn_800A0168(&back, &frame);
                        fn_800A0030(&local, &frame, &nrm);
                        local.y = 0.0f;
                        fn_800A0030(&nrm, &back, &local);

                        if (fn_800E1020(&nrm.x) < 0.05f)
                        {
                            nrm.x = 0.0f;
                            nrm.y = 0.0f;
                            nrm.z = 0.0f;
                            break;
                        }
                        VecNormalizeC(&nrm, &nrm);

                        if (((*(u32*)(p + 0x7b4) & 0x40000) || (*(u32*)(p + 0x7b4) & 0x8000000)) && nrm.z > 0.0f)
                        {
                            if (VecDot(&hit.n, &up) < 0.5f)
                                slide = 1;
                        }
                        else if (VecDot(&hit.n, &up) < 0.25f)
                        {
                            slide = 1;
                        }

                        if ((PlayerInHost((Actor*)p) == 0 ||
                             (int)(*(u32*)(*(int*)(p + 0x26e4) + 0x38) >> 24) != 1) &&
                            *(int*)(p + 0x7a4) != 0xc)
                        {
                            float radius;

                            if ((*(u32*)(p + 0x7b4) & 0x40000) || (*(u32*)(p + 0x7b4) & 0x8000000))
                                radius = *(float*)(*(int*)(p + 0x738) + 0x6c);
                            else
                                radius = 0.98f * *(float*)(*(int*)(p + 0x738) + 0x6c);

                            if (lbl_804D4518 != 0)
                            {
                                DebugPrintf("\tClosest dist: %.2f\n", sContactDepth[i]);
                                DebugPrintf("\t\tCol Point: %f %f %f\n", sContactPoint[i].x,
                                            sContactPoint[i].y, sContactPoint[i].z);
                            }

                            if (sContactDepth[i] < radius)
                            {
                                Vec3 corr;
                                float push;
                                float least;
                                float amount;

                                for (j = 0; j < i; j++)
                                {
                                    IVec3 side;

                                    ActorAim(&side.x, (Actor*)p, 1);   // result unused in retail too
                                }

                                corr.x = pos.x - sContactPoint[i].x;
                                corr.y = pos.y - sContactPoint[i].y;
                                corr.z = pos.z - sContactPoint[i].z;
                                if (!(*(u32*)(p + 0x7b4) & 0x40000) && !(*(u32*)(p + 0x7b4) & 0x8000000))
                                    corr.z = 0.0f;

                                push = 0.05f * (Max(radius, *(float*)(*(int*)(p + 0x738) + 0x6c)) -
                                                sContactDepth[i]);
                                least = Min(0.05f * *(float*)(*(int*)(p + 0x738) + 0x6c), 5.0f);
                                if ((*(u32*)(p + 0x7b4) & 0x40000) || (*(u32*)(p + 0x7b4) & 0x8000000))
                                    amount = Max(push, 2.0f * least);
                                else
                                    amount = Max(push, least);
                                if (least <= 1.5f)
                                    amount = 0.0f;

                                if (((*(u32*)(p + 0x7b4) & 0x40000) || (*(u32*)(p + 0x7b4) & 0x8000000)) &&
                                    sContactPoint[i].z < pos.z - 0.75f * ref2.z)
                                    corr.z = 0.0f;

                                amount = Min(amount,
                                             1.0f + (Max(radius, *(float*)(*(int*)(p + 0x738) + 0x6c)) -
                                                     sContactDepth[i]));

                                if (lbl_804D4518 != 0)
                                {
                                    DebugPrintf("Correcting %.2f units\n", amount);
                                    DebugPrintf("Correcting %.2f %.2f dir\n", corr.x, corr.y);
                                }

                                fn_800E1098(amount, &corr.x, &corr.x);
                                accX += corr.x;
                                accY += corr.y;
                                accZ += corr.z;
                                *(float*)(p + 0x6c0) = 0.0f;
                                *(float*)(p + 0x6c4) = 0.0f;
                                *(float*)(p + 0x6c8) = 0.0f;
                            }
                        }
                    }
                }

                ActorGetMatrix(&mtx, (Actor*)p);
                fn_800A0030(&tmpVec, &mtx, &sMotion);
                VecNormalizeC(&normMotion, &sMotion);

                {
                    float dot = VecDot(&nrm, &normMotion);
                    float len;

                    if (0.0f == dot)
                        dot = 0.01f;

                    len = fn_800E1020(&tmpVec.x);
                    sMotion.x = dot * (len * nrm.x);
                    sMotion.y = dot * (len * nrm.y);
                    sMotion.z = dot * (len * nrm.z);
                }

                if (lbl_804D4518 != 0)
                    DebugPrintf("\tSlide Vector: %.2f %.2f %.2f\n", sMotion.x, sMotion.y,
                                sMotion.z);
            }
            else
            {
                sMotion.x = 0.0f;
                sMotion.y = 0.0f;
                sMotion.z = 0.0f;
            }

            touching = 1;
        }
        else
        {
            touching = 0;
            accX += sMotion.x;
            accY += sMotion.y;
            accZ += sMotion.z;
            sMotion.x = 0.0f;
            sMotion.y = 0.0f;
            sMotion.z = 0.0f;

            if (fn_800E1020(motion) < 1.0f)
                accX = accY = 0.0f;
        }

        for (i = 0; i < lbl_804D4524; i++)
        {
            sPrevContacts[i].n.x = sContacts[i].n.x;
            sPrevContacts[i].n.y = sContacts[i].n.y;
            sPrevContacts[i].n.z = sContacts[i].n.z;
            sPrevContactHit[i] = sContactHit[i];
            sContactHit[i] = 0;
        }

        lbl_804D4528 = lbl_804D4524;
        lbl_804D451C = 0;
        lbl_80394A28.x = 0.0f;
        lbl_80394A28.y = 0.0f;
        lbl_80394A28.z = 0.0f;
        iter++;

        if (lbl_804D4518 != 0)
            DebugPrintf("\tEnd iteration\n");
    } while ((0.0f != sMotion.x || 0.0f != sMotion.y) && iter <= 5);

    for (i = 0; i < 0x100; i++)
    {
        sPrevContacts[i].n.x = 0.0f;
        sPrevContacts[i].n.y = 0.0f;
        sPrevContacts[i].n.z = 0.0f;
    }
    lbl_804D4528 = 0;

    if (lbl_804D4518 != 0)
        DebugPrintf("MotionVectorResult: %.2f %.2f %.2f\n", accX, accY, accZ);

    if (slide != 0 && accZ > 0.0f)
        accZ = Min(accZ, motion[2]);

    motion[0] = accX;
    motion[1] = accY;
    motion[2] = accZ;
    *(int*)(p + 0x740) = lbl_804D451C;
    lbl_804D451C = 0;
    lbl_80394A28.x = 0.0f;
    lbl_80394A28.y = 0.0f;
    lbl_80394A28.z = 0.0f;

    if (lbl_804D4518 != 0)
    {
        DebugPrintf("End Player Collision\n");
        DebugPrintf("--------------\n\n");
    }
}

extern "C" void fn_800A02C0(int, float*, int);
extern "C" float sqrtf(float);

// C stand-in for the shared FastSqrt block (u_800E0CB8), under the same rule as VecNormalizeC.
static inline float FastSqrtC(float x)
{
    float r;

    if (x <= 0.0f)
        r = 0.0f;
    else
        r = __fres((float)__frsqrte(x));
    return r;
}

// The frame of a plane, written to a placement: columns 0..2 are a tangent, the normal and another tangent;
// the position is the point of the plane closest to the origin. Returns 0 for a zero normal. Same code as
// fn_8002F108 (u_8002A274), whose callers show the types. The name is ours.
int PlaneToPlace(PlaceF* out, Plane* plane)
{
    Vec3 v;

    if (VecIsZero(&plane->n))
        return 0;
    fn_800A02C0((int)out, &plane->n.x, 1);
    if (__fabsf(plane->n.x) < 1.1920929e-7f && __fabsf(plane->n.y) < 1.1920929e-7f)
    {
        VecSet(&v, 0.0f, plane->n.z, 0.0f);
    }
    else if (__fabsf(plane->n.x) > __fabsf(plane->n.y))
    {
        float len = FastSqrtC(plane->n.x * plane->n.x + plane->n.z * plane->n.z);

        v.y = 0.0f;
        v.x = plane->n.z / len;
        v.z = -plane->n.x / len;
    }
    else
    {
        float len = FastSqrtC(plane->n.y * plane->n.y + plane->n.z * plane->n.z);

        v.x = 0.0f;
        v.y = plane->n.z / len;
        v.z = -plane->n.y / len;
    }
    VecNormalizeC(&v, &v);
    fn_800A02C0((int)out, &v.x, 2);
    VecSet(&v, plane->n.y * v.z - plane->n.z * v.y, plane->n.z * v.x - plane->n.x * v.z,
           plane->n.x * v.y - plane->n.y * v.x);
    fn_800A02C0((int)out, &v.x, 0);
    VecSet(&out->pos, plane->n.x * -plane->d, plane->n.y * -plane->d, plane->n.z * -plane->d);
    return 1;
}

// --- collision query callback ---------------------------------------------

extern "C" Vec3 lbl_80394A34;   // where the first of the summed contacts stops the player

extern "C" int fn_80049914(void);
extern "C" int fn_80212730(void);
extern "C" int fn_800A3990(u32 id);
int HasCondition(void* obj, int msg);
extern "C" float sqrtf(float);

// Candidate contact handed to the callback (names are guesses, except the ones the debug text gives).
struct CollisionContact
{
    Actor* actor;                              // 0x00: null for the level
    int unk4[3];                               // 0x04
    Vec3 point;                                // 0x10: "Col Point"
    Vec3 stop;                                 // 0x1C: "Stop Point"
    Vec3 normal;                               // 0x28: "Normal"
};

// Tells whether two vectors are (nearly) the same: VecIsZero of the difference, kept in registers.
static inline int VecIsNear(const Vec3* a, const Vec3* b)
{
    float az = __fabsf(a->z - b->z);
    float ay = __fabsf(a->y - b->y);
    float ax = __fabsf(a->x - b->x);

    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0;
}

// a - b.
static inline void VecSub(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

// Debug text about one contact. Inline: retail repeats these three calls after each of its eleven verdicts.
static inline void PlayerPrintContact(const CollisionContact* contact)
{
    DebugPrintf("\t\tStop Point: %f %f %f\n", contact->stop.x, contact->stop.y, contact->stop.z);
    DebugPrintf("\t\tCol Point: %f %f %f\n", contact->point.x, contact->point.y, contact->point.z);
    DebugPrintf("\t\tNormal:     %f %f %f\n", contact->normal.x, contact->normal.y, contact->normal.z);
}

// Keeps the closest contact point (seen from above) of anything but a kind 2 actor. Inline: retail repeats
// the block seven times, each with its own difference vector.
static inline void PlayerTrackClosest(u8* p, const CollisionContact* contact)
{
    if (contact->actor == 0 || (int)(*(u32*)((u8*)contact->actor + 0x38) >> 24) != 2)
    {
        Vec3 d;
        float len;

        VecSub(&d, &contact->point, &sMoveOrigin);
        d.z = 0.0f;
        len = fn_800E1020(&d.x);
        if (len < *(float*)(p + 0x6BC))
        {
            *(float*)(p + 0x6BC) = len;
            *(float*)(p + 0x6C0) = contact->point.x;
            *(float*)(p + 0x6C4) = contact->point.y;
            *(float*)(p + 0x6C8) = contact->point.z;
        }
    }
}

// Reports the summed contact normal and the stop point. Inline: retail repeats the block five times.
static inline void PlayerWriteContact(CollisionResult* out, Vec3* normal)
{
    VecNormalizeC(normal, &lbl_80394A28);
    out->normal.x = normal->x;
    out->normal.y = normal->y;
    out->normal.z = normal->z;
    out->point.x = lbl_80394A34.x;
    out->point.y = lbl_80394A34.y;
    out->point.z = lbl_80394A34.z;
}

// Adds a contact normal to the sum. Inline: retail repeats the block three times.
static inline void PlayerAddNormal(const CollisionContact* contact)
{
    lbl_80394A28.x += contact->normal.x;
    lbl_80394A28.y += contact->normal.y;
    lbl_80394A28.z += contact->normal.z;
    lbl_804D451C++;
}

// Out block of the 0x400 "who am I" query the collision system sends to both
// objects involved in a contact (field meanings are guesses).
struct CollisionQuery
{
    Actor* owner;
    int id;
    int field_08;
    int valid;
    int field_10;
    int field_14;
    int mask;
    int field_1C;
};

typedef void (*CollisionQueryFn)(int, void*);

struct CollisionQueryTarget
{
    u8 pad[0x30];
    CollisionQueryFn handler;
};

// Asks an actor for a value by its hash. Inline: retail reads the receiver before the message is constructed.
static inline int ActorQueryInt(int to, u32 hash, int* reply)
{
    QueryMsg msg;
    int found;

    *(int*)&msg.result = 0;
    msg.hash = hash;
    msg.unk8 = 0;
    found = SendMsg(to, 0x41E, &msg);
    *reply = *(int*)&msg.result;
    return found;
}

// Collision callback installed in the level collision query (fn_8001ACD4).
// It receives one candidate contact and decides whether the contact blocks the
// move; accepted contacts are accumulated in the collision globals and the
// resulting slide normal goes to `out`.
// Returns 0 (no collision), 1 (stop, or the contact list is full) or 2 (collision recorded).
// Offsets and constants are transcribed from retail; the name and the field
// meanings are guesses.
u32 PlayerCollisionCallback(int* contactData, float* outData)
{
    CollisionContact* contact = (CollisionContact*)contactData;
    CollisionResult* out = (CollisionResult*)outData;
    u8* p = (u8*)fn_80049914();
    CollisionQuery hit;
    CollisionQuery player;
    Vec3 acc;
    Vec3 nrm;
    Vec3 flat;
    Vec3 vec;
    Vec3 dir;
    float fwdX;
    float fwdY;
    float fwdZ;
    float height;
    float dot;
    int known;
    int i;

    VecNormalizeC(&dir, &sPrevMotion);

    if (*(int*)(p + 0x634) == 0 || *(int*)(p + 0x634) == 4 || *(int*)(p + 0x634) == 3)
    {
        fwdX = 0.000244140625f * *(int*)(p + 0x604);
        fwdY = 0.000244140625f * *(int*)(p + 0x608);
        fwdZ = 0.000244140625f * *(int*)(p + 0x60c);
    }
    else
    {
        fwdX = fwdY = 0.0f;
        fwdZ = 1.0f;
    }

    VecSub(&vec, &contact->point, (Vec3*)(p + 0x67C));
    height = vec.z;
    VecNormalizeC(&vec, &vec);

    if (((*(u32*)(p + 0x7B4) & 0x40000) || (*(u32*)(p + 0x7B4) & 0x8000000)) &&
        VecDotXyz(0.0f, 0.0f, 1.0f, &dir) < -0.94f && VecDot(&vec, &dir) < 0.0f &&
        contact->actor != 0 &&
        height > 0.85f * (*(float*)(*(int*)(p + 0x738) + 0x70) + *(float*)(*(int*)(p + 0x738) + 0x6c)) +
                     *(float*)(p + 0x684))
    {
        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tNo collide - hitting something above us in the air while falling\n");
            DebugPrintf("\t\tDot = %3.2f\n", VecDot(&vec, &dir));
            PlayerPrintContact(contact);
        }
        return 0;
    }

    if (VecDot(&vec, &dir) < -0.707f && fn_800E1020(&vec.x) > 1.5f)
    {
        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tNo collide - collision behind us\n");
            DebugPrintf("\t\tDot = %3.2f\n", VecDot(&vec, &dir));
            PlayerPrintContact(contact);
        }
        return 0;
    }

    VecSub(&vec, &contact->stop, (Vec3*)(p + 0x67C));
    VecNormalizeC(&vec, &vec);

    if (VecDot(&vec, &dir) < 0.0f &&
        (lbl_804D4534 != 0 || VecDot(&vec, &vec) > 0.5f * *(float*)(*(int*)(p + 0x738) + 0x6c)))
    {
        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tNo collide - stop behind us\n");
            DebugPrintf("\t\tDot = %3.2f\n", VecDot(&vec, &dir));
            PlayerPrintContact(contact);
        }
        return 0;
    }

    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;

    if (fn_800E1020(&sPrevMotion.x) > 1.5f &&
        VecDotXyz(0.0f, 0.0f, 1.0f, &sPrevMotion) < 0.98f && height < 1.5f)
        contact->point.z = contact->stop.z;

    if (!(*(u32*)(p + 0x7B4) & 0x40000) && !(*(u32*)(p + 0x7B4) & 0x8000000))
    {
        float slope = Max(VecDotXyz(fwdX, fwdY, fwdZ, &contact->normal),
                          VecDotXyz(0.0f, 0.0f, 1.0f, &contact->normal));

        if (!(*(u32*)(p + 0x678) & 0x200))
        {
            if (slope > 0.5f &&
                contact->point.z < *(float*)(p + 0x684) - 0.9f * (*(float*)(*(int*)(p + 0x738) + 0x70) -
                                                                *(float*)(*(int*)(p + 0x738) + 0x6c)))
            {
                if (lbl_804D4518 != 0)
                {
                    DebugPrintf("\t\tCulled floor\n");
                    PlayerPrintContact(contact);
                }
                return 0;
            }

            if (slope > 0.95f)
            {
                if (lbl_804D4518 != 0)
                {
                    DebugPrintf("\t\tCulled floor\n");
                    PlayerPrintContact(contact);
                }
                return 0;
            }
        }
    }

    for (i = 0; i < lbl_804D4528; i++)
    {
        if (VecIsNear(&sPrevContacts[i].n, &contact->normal) ||
            VecDot(&sPrevContacts[i].n, &contact->normal) > 0.9984f)
        {
            VecNormalizeC(&nrm, &sMotion);

            flat = contact->normal;
            if (!(*(u32*)(p + 0x7B4) & 0x40000) && !(*(u32*)(p + 0x7B4) & 0x8000000))
                flat.z = 0.0f;

            if (fn_800E1020(&flat.x) < 0.1f)
            {
                if (lbl_804D4518 != 0)
                {
                    DebugPrintf("\t\tNo collision..'Small' normal after flatten\n");
                    PlayerPrintContact(contact);
                }
                return 0;
            }
            VecNormalizeC(&flat, &flat);

            dot = VecDot(&nrm, &flat);
            if (dot < -0.707f)
            {
                lbl_80394A34 = sMoveOrigin;
                PlayerWriteContact(out, &acc);
                PlayerTrackClosest(p, contact);
                if (lbl_804D4518 != 0)
                {
                    DebugPrintf("\t\tCollide and stop...going into normal\n");
                    PlayerPrintContact(contact);
                }
                return 1;
            }

            if (sPrevContactHit[i] != 0 && dot < 0.08f)
            {
                lbl_80394A34 = sMoveOrigin;
                PlayerWriteContact(out, &acc);
                PlayerTrackClosest(p, contact);
                if (lbl_804D4518 != 0)
                {
                    DebugPrintf("\t\tCollide and stop...stuck normal\n");
                    PlayerPrintContact(contact);
                }
                return 1;
            }

            if (lbl_804D4518 != 0)
            {
                DebugPrintf("\t\tNo collision..previous normal\n");
                PlayerPrintContact(contact);
            }
            return 0;
        }
    }

    if (contact->actor != 0)
    {
        hit.owner = contact->actor;
        ((CollisionQueryTarget*)hit.owner)->handler(0x400, &hit);

        player.owner = (Actor*)fn_80049914();
        ((CollisionQueryTarget*)player.owner)->handler(0x400, &player);

        if (hit.valid == 0)
            return 0;

        if ((u32)hit.id == *(u32*)(p + 0x27F4) || hit.id == fn_80212730())
            return 0;

        switch ((int)((u32)hit.id >> 24))
        {
        case 0x13:
        {
            u8* obj = (u8*)fn_800A3990(hit.id);

            if (!(player.mask & 2) && !(hit.mask & 2))
            {
                int reply;

                if (ActorQueryInt(hit.id, 0x365F2878, &reply) != 0 && reply == 1)
                    return 0;
            }
            else
            {
                if (PlayerInHost(player.owner) == 0)
                    return 0;
                if (!(hit.mask & 2))
                    return 0;
            }

            if (!(player.mask & hit.mask))
                return 0;
            if (HasCondition(obj + 0x270, 0xB) != 0 || HasCondition(obj + 0x270, 0xA) != 0)
                return 0;
            break;
        }

        case 1:
            if (PlayerInHost(player.owner) == 0 && hit.mask == 2)
                return 0;
            break;

        case 2:
            if (PlayerInHost(player.owner) == 0)
                return 0;
            if (PlayerInHost(hit.owner) == 0)
                return 0;
            break;

        default:
            if (!(player.mask & hit.mask))
                return 0;
            break;
        }
    }

    known = 0;
    for (i = 0; i < lbl_804D4524; i++)
    {
        if (VecDot(&sContacts[i].n, &contact->normal) > 0.98f)
        {
            known = 1;
            break;
        }
    }

    if (known == 0 && lbl_804D4524 < 0x100)
    {
        Plane* plane = &sContacts[lbl_804D4524];
        Vec3* point = &sContactPoint[lbl_804D4524];
        Vec3 d;

        plane->n.x = contact->normal.x;
        plane->n.y = contact->normal.y;
        plane->n.z = contact->normal.z;
        plane->d = -VecDot(&contact->normal, &contact->point);
        point->x = contact->point.x;
        point->y = contact->point.y;
        point->z = contact->point.z;
        VecSub(&d, &contact->point, &sMoveOrigin);
        sContactDepth[lbl_804D4524] = fn_800E1020(&d.x);

        for (i = 0; i < lbl_804D4524; i++)
        {
            // facing planes, or a new contact in front of an earlier plane
            if (VecDot(&sContacts[i].n, &contact->normal) < 0.08f ||
                sContacts[i].d + VecDot(&sContacts[i].n, &contact->point) > 1.1920929e-7f)
            {
                sContactHit[i] = 1;
                sContactHit[lbl_804D4524] = 1;
            }
        }
        lbl_804D4524++;
    }

    if (lbl_804D451C == 0)
    {
        lbl_80394A34.x = contact->stop.x;
        lbl_80394A34.y = contact->stop.y;
        lbl_80394A34.z = contact->stop.z;
        PlayerAddNormal(contact);
        PlayerWriteContact(out, &acc);
        PlayerTrackClosest(p, contact);

        if (lbl_804D4524 < 0x100)
        {
            if (lbl_804D4518 != 0)
            {
                DebugPrintf("\t\tCollision\n");
                PlayerPrintContact(contact);
            }
            PlayerTrackClosest(p, contact);
            return 2;
        }

        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tCollision (now full)\n");
            PlayerPrintContact(contact);
        }
        PlayerTrackClosest(p, contact);
        return 1;
    }

    if (__fabsf(lbl_80394A34.x - contact->stop.x) > 5.0f || __fabsf(lbl_80394A34.y - contact->stop.y) > 5.0f)
    {
        PlayerAddNormal(contact);
        PlayerWriteContact(out, &acc);
        lbl_804D451C = 0;
        lbl_80394A28.x = 0.0f;
        lbl_80394A28.y = 0.0f;
        lbl_80394A28.z = 0.0f;
        PlayerTrackClosest(p, contact);
        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tCollision...stop case 2\n");
            PlayerPrintContact(contact);
        }
        return 1;
    }

    if (known == 0)
        PlayerAddNormal(contact);
    PlayerWriteContact(out, &acc);
    PlayerTrackClosest(p, contact);

    if (lbl_804D4524 < 0x100)
    {
        if (lbl_804D4518 != 0)
        {
            DebugPrintf("\t\tCollision\n");
            PlayerPrintContact(contact);
        }
        return 2;
    }

    if (lbl_804D4518 != 0)
    {
        DebugPrintf("\t\tCollision (now full)\n");
        PlayerPrintContact(contact);
    }
    return 1;
}

int PlayerUpdateGunSway(void*, int, float dt);
int PlayerUpdateMotionBrake(void*, int, float dt);
int PlayerUpdateMotionPath(void*, float);
extern "C" void fn_80074018(u8* p, int mode, float dt);

// Picks the post-collision update path from the movement flags at +0x7B4. A
// blocked / host move resets the state word at +0x634, sets flag 8 and runs the
// matching motion handler; otherwise it falls through to the plain motion
// update. Offsets and flag bits are transcribed from retail; the name and the
// flag meanings are guesses.
void PlayerSelectCollisionUpdate(void* owner, float dt)
{
    u8* p = (u8*)owner;
    u32 flags = *(u32*)(p + 0x7B4);

    if (flags & 0x40000)
    {
        *(int*)(p + 0x634) = 0;
        *(u32*)(p + 0x7B4) |= 8;
        PlayerUpdateGunSway(p, 1, dt);
    }
    else if (flags & 0x4000000)
    {
        *(int*)(p + 0x634) = 0;
        *(u32*)(p + 0x7B4) |= 8;
        PlayerUpdateMotionBrake(p, 1, dt);
    }
    else if (flags & 0x8000000)
    {
        PlayerUpdateMotionPath(p, dt);
    }
    else
    {
        fn_80074018(p, 1, dt);
    }
}

// Picks the post-collision motion update from the movement flags at +0x7B4:
// a blocked / host move resets the state word at +0x634, sets flag 8 and runs
// the matching motion handler, otherwise it falls through to the plain motion
// update. Same dispatch shape as PlayerSelectCollisionUpdate, but forwards the
// caller's mode word instead of a literal 1. Offsets and flag bits are
// transcribed from retail; the name and the flag meanings are guesses.
void PlayerDispatchMotionUpdate(void* owner, int mode, float dt)
{
    u8* p = (u8*)owner;
    u32 flags = *(u32*)(p + 0x7B4);

    if (flags & 0x40000)
    {
        *(int*)(p + 0x634) = 0;
        *(u32*)(p + 0x7B4) |= 8;
        PlayerUpdateGunSway(p, mode, dt);
    }
    else if (flags & 0x4000000)
    {
        *(int*)(p + 0x634) = 0;
        *(u32*)(p + 0x7B4) |= 8;
        PlayerUpdateMotionBrake(p, mode, dt);
    }
    else if (flags & 0x8000000)
    {
        PlayerUpdateMotionPath(p, dt);
    }
    else
    {
        fn_80074018(p, mode, dt);
    }
}

// --- per-frame motion integration -----------------------------------------
// Helpers defined in other units (plain C symbols from retail).
void PlayerResetGunTimer(void* owner);;
void PlayerCalcMotionTarget(float dt, Player* player, float* out);
extern "C" int fn_800F7C64(void*, unsigned long);
extern "C" int fn_800FC3B8(int);
extern "C" void fn_800495BC(void*, int, int);
extern "C" float lbl_804D4548;
int VarFindInt(unsigned long, unsigned long, unsigned long);

// Per-frame motion update of a player-like object: announces the motion
// message (0x41E) and then, depending on the "in host" flag (0x1000), either
// integrates the stick-driven velocity against the tracked position or snaps
// the object to the host player's state. The name and the field meanings are
// guesses; offsets, flag bits and constants are transcribed from retail
// (0x8007215C).
int PlayerUpdateMotionInput(float dt, void* owner)
{
    u8* p = (u8*)owner;
    String s;
    int data[3];
    u8* state;
    float scale;
    float xScale;
    float yScale;
    float zScale;
    Mtx34 mtx;
    Mtx34 inv;
    Mtx34 back;
    float target[3];
    float move[3];
    float pos[3];
    int result;
    float v;

    data[1] = 0x2DA8293C;
    data[2] = 0;
    *(int*)&s = 0;
    SendMsg(*(int*)(p + 0x38), 0x41E, data);

    state = *(u8**)(p + 0x738);
    scale = *(float*)(p + 0x734);
    xScale = *(float*)(state + 0x10) * scale;
    yScale = *(float*)(state + 0x14) * scale;
    zScale = *(float*)(state + 0x2C) * scale;

    *(u32*)(p + 0x7B4) |= 8;
    *(u32*)(p + 0x7B4) |= 0x40000;
    *(u32*)(p + 0x7B4) &= ~0x1000u;

    if (fn_800F7C64(*(void**)&s, 0x3BFF94C2) == 0)
        fn_800FC3B8(0xF);

    if ((*(u32*)(p + 0x7B4) & 0x1000) == 0)
    {
        PlayerResetGunTimer(p);
        ActorGetMatrix(&mtx, (Actor*)p);
        fn_800A0030(pos, &mtx, (float*)(p + 0x650));

        move[0] = 0.0f;
        move[1] = 0.0f;
        move[2] = 0.0f;

        v = *(float*)(p + 0x394);
        if (v > 0.0f)
        {
            move[1] = fabsf(v) * xScale;
            PlayerResetGunTimer(p);
        }
        else if (v < 0.0f)
        {
            move[1] = -fabsf(v) * xScale;
            PlayerResetGunTimer(p);
        }

        v = *(float*)(p + 0x38C);
        if (v < 0.0f)
        {
            move[0] = -fabsf(v) * yScale;
            PlayerResetGunTimer(p);
        }
        else if (v > 0.0f)
        {
            move[0] = fabsf(v) * yScale;
            PlayerResetGunTimer(p);
        }

        fn_800A0168(&inv, (Mtx34*)(p + 0x1C0));
        move[1] += lbl_804D4548;
        fn_800A0030(move, &inv, move);
        fn_800A0030(move, &mtx, move);

        PlayerCalcMotionTarget(dt, (Player*)p, target);
        fn_800A0168(&inv, (Mtx34*)(p + 0x1C0));
        fn_800A0030(target, &inv, target);
        fn_800A0030(target, &mtx, target);

        move[0] += target[0];
        move[1] += target[1];
        move[2] += target[2];

        if (pos[0] != move[0])
        {
            if (pos[0] < move[0])
            {
                pos[0] = dt * zScale + pos[0];
                if (pos[0] > move[0])
                    pos[0] = move[0];
            }
            if (pos[0] > move[0])
            {
                pos[0] = pos[0] - dt * zScale;
                if (pos[0] < move[0])
                    pos[0] = move[0];
            }
        }
        if (pos[1] != move[1])
        {
            if (pos[1] < move[1])
            {
                pos[1] = dt * zScale + pos[1];
                if (pos[1] > move[1])
                    pos[1] = move[1];
            }
            if (pos[1] > move[1])
            {
                pos[1] = pos[1] - dt * zScale;
                if (pos[1] < move[1])
                    pos[1] = move[1];
            }
        }
        if (pos[2] != move[2])
        {
            if (pos[2] < move[2])
            {
                pos[2] = dt * zScale + pos[2];
                if (pos[2] > move[2])
                    pos[2] = move[2];
            }
            if (pos[2] > move[2])
            {
                pos[2] = pos[2] - dt * zScale;
                if (pos[2] < move[2])
                    pos[2] = move[2];
            }
        }

        if (pos[2] == 0.0f)
            pos[2] = -(*(float*)(state + 0x7C) * dt);

        fn_800A0168(&back, &mtx);
        fn_800A0030((float*)(p + 0x650), &back, pos);

        if (*(float*)(p + 0x658) <= -20.0f)
            *(float*)(p + 0x658) = -20.0f;
        else if (*(float*)(p + 0x658) < -20.0f)
            *(float*)(p + 0x658) = -20.0f;

        if (*(int*)(p + 0x73C) != 4)
            *(u32*)(p + 0x678) |= 0x80;

        result = 0;
        *(int*)(p + 0x73C) = 4;
    }
    else
    {
        int host = PlayerInHost((Actor*)p);
        int id = VarFindInt(0x7982059Cu,
                            *(u32*)(*(u8**)(p + host * 4 + 0x26C4) + 0x15C),
                            0xCD35FA9Du);
        float zero;

        fn_800495BC(p, id, 0);
        zero = 0.0f;
        result = 1;
        *(u32*)(p + 0x7B4) &= ~0x40000u;
        *(u32*)(p + 0x7B4) &= ~0x8000000u;
        *(u32*)(p + 0x7B4) &= ~0x4000000u;
        *(u32*)(p + 0x7B4) &= ~8u;
        *(float*)(p + 0x658) = zero;
        *(u32*)(p + 0x610) = *(u32*)(p + 0x614);
        *(float*)(p + 0x618) = zero;
    }

    return result;
}

// Per-frame motion update of a player-like object along its tracked path: like
// PlayerUpdateMotionInput it announces the motion message (0x41E), but the
// non-host path clamps the current velocity towards the next path point
// instead of taking a stick-derived velocity. Name and field meanings are
// guesses; offsets, flag bits and constants are transcribed from retail
// (0x800725F8).
int PlayerUpdateMotionSeek(float dt, void* owner)
{
    u8* p = (u8*)owner;
    String s;
    int data[3];
    u8* state;
    float scale;
    float lengthLimit;
    float speed;
    Mtx34 mtx;
    Mtx34 inv;
    Mtx34 back;
    float target[3];
    float move[3];
    float pos[3];
    int result;

    data[1] = 0x2DA8293C;
    data[2] = 0;
    *(int*)&s = 0;
    SendMsg(*(int*)(p + 0x38), 0x41E, data);

    state = *(u8**)(p + 0x738);
    scale = *(float*)(p + 0x734);
    lengthLimit = *(float*)(state + 0x10) * scale;
    speed = *(float*)(state + 0x2C) * scale;

    *(u32*)(p + 0x7B4) |= 8;
    *(u32*)(p + 0x7B4) |= 0x40000;
    *(u32*)(p + 0x7B4) &= ~0x1000u;

    if (fn_800F7C64(*(void**)&s, 0x3BFF94C2) == 0)
        fn_800FC3B8(0xF);

    if ((*(u32*)(p + 0x7B4) & 0x1000) == 0)
    {
        PlayerResetGunTimer(p);
        ActorGetMatrix(&mtx, (Actor*)p);
        fn_800A0030(pos, &mtx, (float*)(p + 0x650));

        if (fn_800E1020(pos) > lengthLimit)
            fn_800E1098(lengthLimit, pos, pos);

        fn_800A0168(&inv, (Mtx34*)(p + 0x1C0));
        move[0] = 0.0f;
        move[1] = 0.0f;
        move[2] = 0.0f;
        fn_800A0030(move, &inv, move);
        fn_800A0030(move, &mtx, move);

        PlayerCalcMotionTarget(dt, (Player*)p, target);
        fn_800A0168(&inv, (Mtx34*)(p + 0x1C0));
        fn_800A0030(move, &inv, target);
        fn_800A0030(move, &mtx, move);

        if (pos[0] != move[0])
        {
            if (pos[0] < move[0])
            {
                pos[0] = dt * speed + pos[0];
                if (pos[0] > move[0])
                    pos[0] = move[0];
            }
            if (pos[0] > move[0])
            {
                pos[0] = pos[0] - dt * speed;
                if (pos[0] < move[0])
                    pos[0] = move[0];
            }
        }
        if (pos[1] != move[1])
        {
            if (pos[1] < move[1])
            {
                pos[1] = dt * speed + pos[1];
                if (pos[1] > move[1])
                    pos[1] = move[1];
            }
            if (pos[1] > move[1])
            {
                pos[1] = pos[1] - dt * speed;
                if (pos[1] < move[1])
                    pos[1] = move[1];
            }
        }
        if (pos[2] != move[2])
        {
            if (pos[2] < move[2])
            {
                pos[2] = dt * speed + pos[2];
                if (pos[2] > move[2])
                    pos[2] = move[2];
            }
            if (pos[2] > move[2])
            {
                pos[2] = pos[2] - dt * speed;
                if (pos[2] < move[2])
                    pos[2] = move[2];
            }
        }

        if (pos[2] == 0.0f)
            pos[2] = -(*(float*)(state + 0x7C) * dt);

        fn_800A0168(&back, &mtx);
        fn_800A0030((float*)(p + 0x650), &back, pos);

        if (*(float*)(p + 0x658) <= -20.0f)
            *(float*)(p + 0x658) = -20.0f;
        else if (*(float*)(p + 0x658) < -20.0f)
            *(float*)(p + 0x658) = -20.0f;

        if (*(int*)(p + 0x73C) != 4)
            *(u32*)(p + 0x678) |= 0x80;

        result = 0;
        *(int*)(p + 0x73C) = 4;
    }
    else
    {
        int host = PlayerInHost((Actor*)p);
        int id = VarFindInt(0x7982059Cu,
                            *(u32*)(*(u8**)(p + host * 4 + 0x26C4) + 0x15C),
                            0xCD35FA9Du);
        float zero;

        fn_800495BC(p, id, 0);
        zero = 0.0f;
        result = 1;
        *(u32*)(p + 0x7B4) &= ~0x40000u;
        *(u32*)(p + 0x7B4) &= ~0x8000000u;
        *(u32*)(p + 0x7B4) &= ~0x4000000u;
        *(u32*)(p + 0x7B4) &= ~8u;
        *(float*)(p + 0x658) = zero;
        *(u32*)(p + 0x610) = *(u32*)(p + 0x614);
        *(float*)(p + 0x618) = zero;
    }

    return result;
}

// Per-frame motion target of a player-like object. Announces the motion
// message (0x41E) when the object has a message target, then either snaps the
// tracked velocity (0x72C) to the host state's limits or eases it towards them.
// The name and the field meanings are guesses; offsets, hashes and constants
// are transcribed from retail (0x800729E0).
void PlayerCalcMotionTarget(float dt, Player* player, float* out)
{
    u8* p = (u8*)player;
    String s;
    int data[2];
    int active = 0;
    u8* state;

    if (*(float*)(*(u8**)(p + 0x738) + 0x80) <= 0.0f)
    {
        *(float*)(p + 0x72C) = 0.0f;
    }
    else
    {
        if (*(int*)(p + 0x26E4) != 0)
        {
            data[1] = 0x06AB33CB;
            SendMsg(*(int*)(*(u8**)(p + 0x26E4) + 0x38), 0x41E, data);
            active = *(int*)&s;
        }
        else if (*(int*)(p + 0x74C) == 1)
        {
            active = 1;
        }

        state = *(u8**)(p + 0x738);
        if (*(int*)(p + 0x31C) != 0)
        {
            *(float*)(p + 0x730) = *(float*)(state + 0x84);
        }
        else
        {
            *(float*)(p + 0x730) = *(float*)(state + 0x80);
        }

        if (active == 0)
        {
            *(float*)(p + 0x72C) = 0.0f;
        }
        else
        {
            state = *(u8**)(p + 0x738);
            if (*(float*)(p + 0x72C) < *(float*)(state + 0x80))
            {
                *(float*)(p + 0x72C) = *(float*)(state + 0x80);
            }
            else if (*(float*)(p + 0x72C) < *(float*)(p + 0x730))
            {
                *(float*)(p + 0x72C) = *(float*)(p + 0x72C) + 0.05f * dt;
                if (*(float*)(p + 0x72C) > *(float*)(p + 0x730))
                {
                    *(float*)(p + 0x72C) = *(float*)(p + 0x730);
                }
            }
            else if (*(float*)(p + 0x72C) > *(float*)(p + 0x730))
            {
                *(float*)(p + 0x72C) = *(float*)(p + 0x72C) - 0.003f * dt;
                if (*(float*)(p + 0x72C) < *(float*)(p + 0x730))
                {
                    *(float*)(p + 0x72C) = *(float*)(p + 0x730);
                }
            }
        }
    }

    out[0] = 0.0f;
    out[1] = *(float*)(p + 0x72C);
    out[2] = 0.0f;
}

// Per-frame positional offset of a player-like object: takes the host state's
// vertical offset (0x74) in the object's local frame and adds it to the
// tracked position (0x650). Returns 1. Offsets and hashes are transcribed from
// retail (0x80072B90); the name is a guess.
int PlayerApplyFrameOffset(Player* player)
{
    Vec3 offset;
    Mtx34 mtx;

    VecSet(&offset, 0.0f, player->motionSet->jumpForward, 0.0f);

    fn_800A0168(&mtx, &player->viewMtx);
    fn_800A0030(&offset, &mtx, &offset);

    player->ground.velocity[0] += offset.x;
    player->ground.velocity[1] += offset.y;
    player->ground.velocity[2] += offset.z;
    player->ground.velocity[2] += player->motionSet->jumpUp;

    int host = PlayerInHost((Actor*)player);
    int value = VarFindInt(0x7982059C, *(u32*)(((int*)((u8*)player + 0x26C4))[host] + 0x15C), 0x22EC2E);

    fn_800495BC(player, value, 0);
    return 1;
}

// Per-frame motion update of a player-like object: ticks the three action
// timers at +0x2664/+0x265C/+0x2660, announces the motion message (0x41E),
// then rebuilds the tracked position from the actor matrix and brakes the
// speed at +0x658 by the animation rate. If the "in host" flag (0x1000) was
// set and the speed crossed zero, the move flags are cleared and 1 returned.
// Name and field meanings are guesses; offsets, flag bits and constants are
// transcribed from retail (0x80072C74).
extern "C" int lbl_804D2904;
extern "C" float lbl_804D2908;
extern "C" float lbl_804D290C;
extern "C" float lbl_804D2910;
extern "C" float fn_80221100(void*);

int PlayerUpdateMotionBrake(void* owner, int mode, float dt)
{
    u8* p = (u8*)owner;
    float pos[3];
    int data[3];
    String s;
    Mtx34 mtx;
    Mtx34 inv;
    int reversed = 0;
    int stop;
    float speed;

    data[1] = 0x2DA8293C;
    data[2] = 0;
    *(int*)&s = 0;
    SendMsg(*(int*)(p + 0x38), 0x41E, data);

    stop = 0;

    if (*(float*)(p + 0x2664) > 0.0f)
    {
        *(float*)(p + 0x2664) -= dt;
        if (*(float*)(p + 0x2664) < 0.0f)
            *(float*)(p + 0x2664) = 0.0f;
    }
    else if (*(float*)(p + 0x265C) > 0.0f)
    {
        *(float*)(p + 0x265C) -= dt;
        if (*(float*)(p + 0x265C) < 0.0f)
            *(float*)(p + 0x265C) = 0.0f;
    }
    else if (*(float*)(p + 0x2660) > 0.0f)
    {
        *(float*)(p + 0x2660) -= dt;
        if (*(float*)(p + 0x2660) < 0.0f)
            *(float*)(p + 0x2660) = 0.0f;
    }

    if (fn_800F7C64(*(void**)&s, 0x8B267329u) != 0 || fn_800FC3B8(0x10) != 0)
        PlayerInHost((Actor*)p);

    if (fn_800F7C64(*(void**)&s, 0x3BFF94C2u) != 0 || fn_800FC3B8(0xF) != 0)
        stop = 1;

    if (*(u32*)(p + 0x7B4) & 0x1000)
    {
        reversed = 1;
        *(float*)(p + 0x658) = -(0.5f * *(float*)(p + 0x658));
        *(u32*)(p + 0x7B4) &= ~0x1000u;
    }

    PlayerResetGunTimer(p);
    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(pos, &mtx, (float*)(p + 0x650));
    fn_800A0168(&inv, &mtx);
    fn_800A0030((float*)(p + 0x650), &inv, pos);

    speed = *(float*)(p + 0x658);
    if (speed > -20.0f)
    {
        if (!stop)
            *(float*)(p + 0x658) =
                speed - *(float*)(*(int*)(p + 0x738) + 0x7C) * dt;
        else
            *(float*)(p + 0x658) =
                speed - 0.85f *
                            (*(float*)(*(int*)(p + 0x738) + 0x7C) * dt);

        if (reversed == 1 && speed > 0.0f &&
            *(float*)(p + 0x658) < 0.0f)
        {
            *(u32*)(p + 0x7B4) &= ~0x40000u;
            *(u32*)(p + 0x7B4) &= ~0x8000000u;
            *(u32*)(p + 0x7B4) &= ~0x4000000u;
            *(u32*)(p + 0x7B4) &= ~8u;
            *(float*)(p + 0x658) = 0.0f;
            *(u32*)(p + 0x610) = *(u32*)(p + 0x614);
            *(float*)(p + 0x618) = 0.0f;
            return 1;
        }

        if (*(float*)(p + 0x658) < -20.0f)
            *(float*)(p + 0x658) = -20.0f;
    }
    else
    {
        *(float*)(p + 0x658) = -20.0f;
    }

    if (*(int*)(p + 0x73C) != 4)
        *(u32*)(p + 0x678) |= 0x80;

    *(int*)(p + 0x73C) = 4;
    return 0;
}

// Per-frame motion update of a player-like object walking a path: runs the
// small state machine at +0x720, announces the motion message (0x41E), then
// advances the tracked position from the actor matrix with the state's axis
// scales. If the "in host" flag (0x1000) is set and the speed reached zero,
// the move flags are cleared and 1 returned. Name and field meanings are
// guesses; offsets, flag bits and constants are transcribed from retail
// (0x80072F60).
int PlayerUpdateMotionPath(void* owner, float dt)
{
    u8* p = (u8*)owner;

    switch (*(int*)(p + 0x720))
    {
    case 1:
        if (*(float*)(p + 0x658) <= 0.0f)
        {
            *(int*)(p + 0x720) = 2;
            *(float*)(p + 0x724) = 0.0f;
        }
        break;

    case 2:
        *(float*)(p + 0x724) += dt;
        if (lbl_804D2904 == 0 || *(float*)(p + 0x724) >= lbl_804D2908 ||
            *(int*)(p + 0x328) == 0)
        {
            *(float*)(p + 0x724) = 0.0f;
            *(int*)(p + 0x720) = 3;
            *(float*)(p + 0x658) = -0.1f;
        }
        break;
    }

    if ((*(u32*)(p + 0x7B4) & 0x1000) &&
        *(float*)(p + 0x658) <= 0.0f)
    {
        int host = PlayerInHost((Actor*)p);
        int id = VarFindInt(0x7982059Cu,
                            *(u32*)(*(u8**)(p + host * 4 + 0x26C4) + 0x15C),
                            0xCD35FA9Du);
        float zero;

        fn_800495BC(p, id, 0);
        zero = 0.0f;
        *(int*)(p + 0x720) = 0;
        *(u32*)(p + 0x7B4) &= ~0x40000u;
        *(u32*)(p + 0x7B4) &= ~0x8000000u;
        *(u32*)(p + 0x7B4) &= ~0x4000000u;
        *(u32*)(p + 0x7B4) &= ~8u;
        *(float*)(p + 0x658) = zero;
        *(u32*)(p + 0x610) = *(u32*)(p + 0x614);
        *(float*)(p + 0x618) = zero;
        return 1;
    }

    float pos[3];
    int data[3];
    String s;
    Mtx34 mtx;
    Mtx34 inv;
    float xScale;
    float yScale;
    float zScale;
    float moveX = 0.0f;
    float moveZ = 0.0f;
    float v;
    int scaleDown = 0;

    data[1] = 0x2DA8293C;
    data[2] = 0;
    *(int*)&s = 0;
    SendMsg(*(int*)(p + 0x38), 0x41E, data);

    if (lbl_804D2904 == 1)
    {
        switch (*(int*)(p + 0x720))
        {
        case 3:
            xScale = lbl_804D290C;
            yScale = lbl_804D2910;
            zScale = *(float*)(*(int*)(p + 0x738) + 0x2C);
            break;

        case 0:
        case 1:
        case 2:
            xScale = *(float*)(*(int*)(p + 0x738) + 0x10);
            yScale = *(float*)(*(int*)(p + 0x738) + 0x14);
            zScale = *(float*)(*(int*)(p + 0x738) + 0x2C);
            break;
        }
    }
    else
    {
        xScale = *(float*)(*(int*)(p + 0x738) + 0x10);
        yScale = *(float*)(*(int*)(p + 0x738) + 0x14);
        zScale = *(float*)(*(int*)(p + 0x738) + 0x2C);
    }

    float scale = *(float*)(p + 0x734);
    xScale *= scale;
    yScale *= scale;
    zScale *= scale;

    if (*(float*)(p + 0x2664) > 0.0f)
    {
        xScale *= 0.0f;
        yScale *= 0.0f;
        *(float*)(p + 0x2664) -= dt;
        if (*(float*)(p + 0x2664) < 0.0f)
            *(float*)(p + 0x2664) = 0.0f;
    }
    else if (*(float*)(p + 0x265C) > 0.0f)
    {
        xScale *= 0.76f;
        yScale *= 0.76f;
        *(float*)(p + 0x265C) -= dt;
        if (*(float*)(p + 0x265C) < 0.0f)
            *(float*)(p + 0x265C) = 0.0f;
    }
    else if (*(float*)(p + 0x2660) > 0.0f)
    {
        xScale *= 0.85f;
        yScale *= 0.85f;
        *(float*)(p + 0x2660) -= dt;
        if (*(float*)(p + 0x2660) < 0.0f)
            *(float*)(p + 0x2660) = 0.0f;
    }

    if (*(int*)(p + 0x9EC) != 0)
    {
        float k = fn_80221100(p);
        xScale *= k;
        yScale *= k;
    }

    if ((fn_800F7C64(*(void**)&s, 0x8B267329u) != 0 ||
         fn_800FC3B8(0x10) != 0) &&
        PlayerInHost((Actor*)p) != 0)
        scaleDown = 1;

    if (scaleDown)
    {
        xScale *= 1.5f;
        yScale *= 1.5f;
        zScale *= 1.5f;
    }

    PlayerResetGunTimer(p);
    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(pos, &mtx, (float*)(p + 0x650));

    v = *(float*)(p + 0x394);
    if (v > 0.0f)
    {
        moveX = fabsf(v) * xScale;
        PlayerResetGunTimer(p);
    }
    else if (v < 0.0f)
    {
        moveX = -fabsf(v) * xScale;
        PlayerResetGunTimer(p);
    }

    v = *(float*)(p + 0x38C);
    if (v < 0.0f)
    {
        moveZ = -fabsf(v) * yScale;
        PlayerResetGunTimer(p);
    }
    else if (v > 0.0f)
    {
        moveZ = fabsf(v) * yScale;
        PlayerResetGunTimer(p);
    }

    if (pos[0] != moveZ)
    {
        if (pos[0] < moveZ)
        {
            pos[0] = dt * zScale + pos[0];
            if (pos[0] > moveZ)
                pos[0] = moveZ;
        }
        if (pos[0] > moveZ)
        {
            pos[0] = pos[0] - dt * zScale;
            if (pos[0] < moveZ)
                pos[0] = moveZ;
        }
    }

    if (pos[1] != moveX)
    {
        if (pos[1] < moveX)
        {
            pos[1] = dt * zScale + pos[1];
            if (pos[1] > moveX)
                pos[1] = moveX;
        }
        if (pos[1] > moveX)
        {
            pos[1] = pos[1] - dt * zScale;
            if (pos[1] < moveX)
                pos[1] = moveX;
        }
    }

    fn_800A0168(&inv, &mtx);
    fn_800A0030((float*)(p + 0x650), &inv, pos);

    int state = *(int*)(p + 0x720);
    if (state == 1 || state == 3)
    {
        if (*(float*)(p + 0x658) > -20.0f)
        {
            *(float*)(p + 0x658) -=
                *(float*)(*(int*)(p + 0x738) + 0x7C) * dt;
            if (*(float*)(p + 0x658) < -20.0f)
                *(float*)(p + 0x658) = -20.0f;
        }
        else
        {
            *(float*)(p + 0x658) = -20.0f;
        }
    }
    else if (state == 2)
    {
        *(float*)(p + 0x658) = 0.0f;
    }

    if (*(int*)(p + 0x73C) != 4)
        *(u32*)(p + 0x678) |= 0x80;

    *(int*)(p + 0x73C) = 4;
    return 0;
}

int VarFindInt(unsigned long, unsigned long, unsigned long);
extern "C" void fn_800495BC(void*, int, int);

// Starts the player's gun-charge effect once: advances the charge timer, sets
// the charge flag and starts the charge variable (name and fields are guesses;
// offsets are transcribed from retail).
int PlayerStartGunCharge(void* owner)
{
    u8* p = (u8*)owner;

    if (*(int*)(p + 0x634) != 1 && *(int*)(p + 0x720) == 0) {
        *(float*)(p + 0x658) =
            *(float*)(p + 0x658) + *(float*)(*(int*)(p + 0x738) + 0x78);
        *(int*)(p + 0x720) = 1;
        *(u32*)(p + 0x7B4) |= 0x8000000;
        *(u32*)(p + 0x7B4) &= ~0x1000u;

        int host = PlayerInHost((Actor*)p);
        int value = VarFindInt(
            0x7982059C, *(u32*)(((int*)(p + 0x26C4))[host] + 0x15C),
            0x22EC2E);

        fn_800495BC(p, value, 0);
        return 1;
    }
    return 0;
}

// Asks `target` for the name stored under `hash` (message 0x41E). The same query is an inline helper in
// u_800D14A8 and u_80136884; retail shows its inlined String destructor here.
static inline void PlayerQueryName(int* out, int target, unsigned long hash)
{
    QueryMsg q;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Asks `target` for the name stored under `hash` (message 0x41E) and returns its first word. Inline: retail
// repeats the block with its inlined String destructor.
static inline int PlayerQueryName(int target, int msg, u32 hash)
{
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    return *(int*)&m.result;
}

extern "C" float fn_80221100(void*);

// Per-frame update of the player's gun/hand offset: damps the hand velocities
// by the active aim/recoil timers and by the two movement-mode words, runs the
// collision helpers on the hand position and applies the resulting aim sway.
// Message ids, hashes, offsets and constants are transcribed from retail; the
// name and the field meanings are guesses.
int PlayerUpdateGunSway(void* owner, int arg, float dt)
{
    u8* p = (u8*)owner;
    float x = *(float*)(*(int*)(p + 0x738) + 0x10) * *(float*)(p + 0x734);
    float y = *(float*)(*(int*)(p + 0x738) + 0x14) * *(float*)(p + 0x734);
    float z = *(float*)(*(int*)(p + 0x738) + 0x2C) * *(float*)(p + 0x734);
    float zero = 0.0f;
    int b1 = 0;
    int b2 = 0;
    int q = PlayerQueryName(*(int*)(p + 0x38), 0x41E, 0x2DA8293C);

    if (*(float*)(p + 0x2664) > zero)
    {
        x = x * zero;
        y = y * zero;
        *(float*)(p + 0x2664) = *(float*)(p + 0x2664) - dt;
        if (*(float*)(p + 0x2664) < zero)
            *(float*)(p + 0x2664) = zero;
    }
    else if (*(float*)(p + 0x265C) > zero)
    {
        float k = 0.76f;
        x = x * k;
        y = y * k;
        *(float*)(p + 0x265C) = *(float*)(p + 0x265C) - dt;
        if (*(float*)(p + 0x265C) < zero)
            *(float*)(p + 0x265C) = zero;
    }
    else if (*(float*)(p + 0x2660) > zero)
    {
        float k = 0.85f;
        x = x * k;
        y = y * k;
        *(float*)(p + 0x2660) = *(float*)(p + 0x2660) - dt;
        if (*(float*)(p + 0x2660) < zero)
            *(float*)(p + 0x2660) = zero;
    }

    if (*(int*)(p + 0x9EC) != 0)
    {
        float s = fn_80221100(p);
        x = x * s;
        y = y * s;
    }

    if ((fn_800F7C64((void*)q, 0x8B267329) != 0 || fn_800FC3B8(0x10) != 0) &&
        PlayerInHost((Actor*)p) != 0)
        b1 = 1;

    if (b1)
    {
        float k = 1.5f;
        x = x * k;
        y = y * k;
        z = z * k;
    }

    if (*(u32*)(p + 0x7B4) & 0x200000)
    {
        int mode = *(int*)(p + 0x748);

        if (mode == 1)
        {
            float k = 1.75f;
            x = x * k;
            y = y * k;
            z = z * k;
        }
        else if (mode < 1)
        {
            if (mode >= 0)
            {
                float k = 1.5f;
                x = x * k;
                y = y * k;
                z = z * k;
            }
        }
        else if (mode < 3)
        {
            float k = 2.0f;
            x = x * k;
            y = y * k;
            z = z * k;
        }
    }

    {
        int mode = *(int*)(p + 0x7E0);

        if (mode == 3)
        {
            float k = 0.5f;
            x = x * k;
            y = y * k;
            z = z * k;
        }
        else if (mode < 3)
        {
            if (mode == 1)
            {
                float k = 0.5f;
                x = x * k;
                y = y * k;
                z = z * k;
            }
            else if (mode > 0)
            {
                float k = 0.25f;
                x = x * k;
                y = y * k;
                z = z * k;
            }
        }
        else if (mode == 5)
        {
            float k = 0.25f;
            x = x * k;
            y = y * k;
            z = z * k;
        }
        else if (mode < 5)
        {
            float k = 0.5f;
            x = x * k;
            y = y * k;
            z = z * k;
        }
    }

    if (fn_800F7C64((void*)q, 0x3BFF94C2) != 0 || fn_800FC3B8(0xF) != 0)
        b2 = 1;

    if (*(u32*)(p + 0x7B4) & 0x1000)
    {
        int host = PlayerInHost((Actor*)p);
        int value = VarFindInt(
            0x7982059C, *(u32*)(*(int*)(p + host * 4 + 0x26C4) + 0x15C),
            0xCD35FA9D);

        fn_800495BC(p, value, 0);
        *(u32*)(p + 0x7B4) &= ~0x40000u;
        *(u32*)(p + 0x7B4) &= ~0x8000000u;
        *(u32*)(p + 0x7B4) &= ~0x4000000u;
        *(u32*)(p + 0x7B4) &= ~0x8u;
        *(float*)(p + 0x658) = 0.0f;
        *(float*)(p + 0x610) = *(float*)(p + 0x614);
        *(float*)(p + 0x618) = 0.0f;
        return 1;
    }

    {
        Mtx34 mtx;
        Mtx34 rot;
        float vec[3];
        float tx;
        float tz;
        float v;

        PlayerResetGunTimer(p);
        ActorGetMatrix(&mtx, (Actor*)p);
        fn_800A0030(vec, &mtx, (float*)(p + 0x650));

        tz = 0.0f;
        if (*(float*)(p + 0x394) > 0.0f)
        {
            tz = fabsf(*(float*)(p + 0x394)) * x;
            PlayerResetGunTimer(p);
        }
        else if (*(float*)(p + 0x394) < 0.0f)
        {
            tz = -fabsf(*(float*)(p + 0x394)) * x;
            PlayerResetGunTimer(p);
        }

        tx = 0.0f;
        if (*(float*)(p + 0x38C) < 0.0f)
        {
            tx = -fabsf(*(float*)(p + 0x38C)) * y;
            PlayerResetGunTimer(p);
        }
        else if (*(float*)(p + 0x38C) > 0.0f)
        {
            tx = fabsf(*(float*)(p + 0x38C)) * y;
            PlayerResetGunTimer(p);
        }

        if (arg == 0)
        {
            tx = 0.0f;
            tz = tx;
        }

        v = vec[0];
        if (v != tx)
        {
            if (v < tx)
            {
                v = v + dt * z;
                vec[0] = v;
                if (v > tx)
                    vec[0] = tx;
            }
            v = vec[0];
            if (v > tx)
            {
                v = v - dt * z;
                vec[0] = v;
                if (v < tx)
                    vec[0] = tx;
            }
        }

        v = vec[1];
        if (v != tz)
        {
            if (v < tz)
            {
                v = v + dt * z;
                vec[1] = v;
                if (v > tz)
                    vec[1] = tz;
            }
            v = vec[1];
            if (v > tz)
            {
                v = v - dt * z;
                vec[1] = v;
                if (v < tz)
                    vec[1] = tz;
            }
        }

        fn_800A0168(&rot, &mtx);
        fn_800A0030((float*)(p + 0x650), &rot, vec);
    }

    if (*(u32*)(p + 0x50) & 0x20000000)
    {
        *(float*)(p + 0x27E0) = *(float*)(p + 0x27E0) - dt;

        if (*(float*)(p + 0x27E0) <= 0.0f ||
            *(int*)(p + 0x964) != 0 || *(int*)(p + 0x960) != 0 ||
            *(int*)(p + 0x9E4) != 0)
        {
            fn_80045EBC(p);
        }
        else
        {
            float t = *(float*)(p + 0x27E0) / *(float*)(p + 0x27DC);
            float a = 0.75f * *(float*)(p + 0x27D8);

            fn_800E1098(a * t + a, (float*)(p + 0x650),
                        (float*)(p + 0x27E8));
            *(float*)(p + 0x658) =
                (*(float*)(p + 0x27D8) *
                 (*(float*)(p + 0x27E0) / *(float*)(p + 0x27DC))) /
                *(float*)(p + 0x27E4);
        }
    }

    if (*(float*)(p + 0x658) > -20.0f &&
        (*(u32*)(p + 0x50) & 0x20000000) == 0)
    {
        if (!b2)
        {
            *(float*)(p + 0x658) =
                *(float*)(p + 0x658) -
                *(float*)(*(int*)(p + 0x738) + 0x7C) * dt;
        }
        else
        {
            *(float*)(p + 0x658) =
                *(float*)(p + 0x658) -
                0.85f *
                    (*(float*)(*(int*)(p + 0x738) + 0x7C) * dt);
        }

        if (*(float*)(p + 0x658) < -20.0f)
            *(float*)(p + 0x658) = -20.0f;
    }
    else if ((*(u32*)(p + 0x50) & 0x20000000) == 0)
    {
        *(float*)(p + 0x658) = -20.0f;
    }

    if (*(int*)(p + 0x73C) != 4)
        *(u32*)(p + 0x678) |= 0x80;
    *(int*)(p + 0x73C) = 4;

    return 0;
}

int ActorCount();
Actor* ActorGet(int index);
int Fn800F7DEC(int, int, int, int, void*);

// Looks up two named variables through a 0x41E message, turns their values into
// a 0..1 ratio and applies a per-frame slide to the player's position. The
// names and offsets are guesses transcribed from the retail code.
int PlayerSlideByVar(void* owner)
{
    u8* p = (u8*)owner;
    int nameA;
    int nameB;
    float scale;
    float t;

    {
        String msgName;
        int msg[3];

        msg[1] = 0x2DA8293C;
        msg[2] = 0;
        *(int*)&msgName = 0;
        SendMsg(*(int*)(p + 0x38), 0x41E, msg);
        nameA = *(int*)&msgName;
    }

    {
        String msgName;
        int msg[3];

        msg[1] = 0xDFF3097A;
        msg[2] = 0;
        *(int*)&msgName = 0;
        SendMsg(*(int*)(p + 0x38), 0x41E, msg);
        nameB = *(int*)&msgName;
    }

    scale = 0.0f;
    t = (float)(u32)Fn800F7DEC(nameA, nameB, (int)0x6FAB23FE,
                              fn_800498D0(p), 0) /
        1500.0f;
    if (t > scale)
        scale = t;

    if (*(int*)(p + 0x634) == 1)
        return 0;

    if (fn_800F7C64((void*)nameA, 0x3BFF94C2) == 0 && fn_800FC3B8(0xF) == 0)
    {
        float vec[3];
        Mtx34 mtx;

        vec[0] = 0.0f;
        vec[1] = 4.0f * scale + 2.0f;
        vec[2] = 2.5f * scale + 1.5f;
        ActorGetMatrix(&mtx, (Actor*)p);
        fn_800A0168(&mtx, &mtx);
        fn_800A0030(vec, &mtx, vec);
        *(float*)(p + 0x650) = *(float*)(p + 0x650) + vec[0];
        *(float*)(p + 0x654) = *(float*)(p + 0x654) + vec[1];
        *(float*)(p + 0x658) = *(float*)(p + 0x658) + vec[2];
    }

    *(u32*)(p + 0x7B4) |= 0x40000;
    *(u32*)(p + 0x7B4) &= ~0x1000u;

    {
        int host = PlayerInHost((Actor*)p);
        int id = VarFindInt(0x7982059C,
                            *(u32*)(*(int*)(p + host * 4 + 0x26C4) + 0x15C),
                            0x8E17604A);
        fn_800495BC(p, id, 0);
    }

    return 1;
}

// Jumps from the ground: refused while another actor's 0x62C word names this player or while 0x634 is 1.
// Name and field meanings are guesses.
extern "C" int fn_80073E80(u8* p)
{
    int i;
    int name;

    for (i = 0; i < ActorCount(); i++)
    {
        int target = *(int*)((u8*)ActorGet(i) + 0x62C);

        if (target == *(int*)(p + 0x38))
            return 0;
    }

    name = PlayerQueryName(*(int*)(p + 0x38), 0x41E, 0x2DA8293C);

    if (*(int*)(p + 0x634) != 1)
    {
        int host;
        int id;

        if (fn_800F7C64((void*)name, 0x3BFF94C2) == 0 && fn_800FC3B8(0xF) == 0)
            *(float*)(p + 0x658) += *(float*)(*(int*)(p + 0x738) + 0x78);
        else
            *(float*)(p + 0x658) += 1.2f * *(float*)(*(int*)(p + 0x738) + 0x78);

        *(u32*)(p + 0x7B4) |= 0x40000;
        *(u32*)(p + 0x7B4) &= ~0x1000u;

        host = PlayerInHost((Actor*)p);
        id = VarFindInt(0x7982059C,
                        *(u32*)(((int*)(p + 0x26C4))[host] + 0x15C),
                        0x22EC2E);
        fn_800495BC(p, id, 0);
        return 1;
    }

    return 0;
}

extern "C" float fn_800A1418(float degrees);
void MtxSetEuler(Mtx34* mtx, Vec3* euler);

// The owner's 0x407 message: damage.
struct PlayerDamageMsg
{
    int unk0;
    void* sender;
    int unk8;
    float damage;
    int unk10;
    u32 hash;
    int unk18[11];
    int bone;
    int unk48;
    float unk4C;
    int unk50[3];
};

struct GhostFxPair
{
    int speed[2];
};

extern "C" GhostFxPair lbl_804D2990;

// Per-frame ground movement of a player-like object: scales the walk speeds and the acceleration by the active
// effects, moves the local velocity towards the stick input, and picks the walk animation state (0x73C) from the
// stick's strength and the direction of the move. `mode` 0 ignores the stick. Name and field meanings are guesses.
extern "C" void fn_80074018(u8* p, int mode, float dt)
{
    Mtx34 inv;
    Mtx34 mtx;
    Vec3 local;
    Vec3 dir;
    Vec3 forward = {0.0f, 1.0f, 0.0f};
    Vec3 right = {1.0f, 0.0f, 0.0f};
    int name = PlayerQueryName(*(int*)(p + 0x38), 0x41E, 0x2DA8293C);
    int boost = 0;
    int moved;
    int attached;
    u32 flags;
    int direction;
    int oldState;
    float speedY;
    float targetX;
    float targetY;
    float speedX;
    float accel;
    float stickX;
    float stickY;
    float stick;

    *(int*)(p + 0x720) = 0;
    local.x = 0.0f;
    local.y = 0.0f;
    local.z = 0.0f;
    speedY = *(float*)(*(u8**)(p + 0x738) + 0x8) * *(float*)(p + 0x734);
    speedX = *(float*)(*(u8**)(p + 0x738) + 0xC) * *(float*)(p + 0x734);
    accel = *(float*)(*(u8**)(p + 0x738) + 0x28) * *(float*)(p + 0x734);

    if (*(float*)(p + 0x2664) > 0.0f)
    {
        speedY *= 0.0f;
        speedX *= 0.0f;
        *(float*)(p + 0x2664) -= dt;
        if (*(float*)(p + 0x2664) < 0.0f)
            *(float*)(p + 0x2664) = 0.0f;
    }
    else if (*(float*)(p + 0x265C) > 0.0f)
    {
        speedY *= 0.76f;
        speedX *= 0.76f;
        *(float*)(p + 0x265C) -= dt;
        if (*(float*)(p + 0x265C) < 0.0f)
            *(float*)(p + 0x265C) = 0.0f;
    }
    else if (*(float*)(p + 0x2660) > 0.0f)
    {
        speedY *= 0.85f;
        speedX *= 0.85f;
        *(float*)(p + 0x2660) -= dt;
        if (*(float*)(p + 0x2660) < 0.0f)
            *(float*)(p + 0x2660) = 0.0f;
    }

    if (*(float*)(p + 0x648) > 0.0f)
    {
        float blend = *(float*)(p + 0x648);
        float scale;
        int type = 0;

        if (*(int**)(p + 0x26C8) != 0)
            type = **(int**)(p + 0x26C8);
        switch (type)
        {
            case 0x1091C:
            case 0xA7F71344:
                scale = 0.35f * blend + (1.0f - blend);
                break;
            default:
                scale = 0.4f * blend + (1.0f - blend);
                break;
        }
        speedY *= scale;
        speedX *= scale;
    }

    if (*(void**)(p + 0x9EC) != 0)
    {
        float scale = fn_80221100(p);

        speedY *= scale;
        speedX *= scale;
    }

    if ((fn_800F7C64((void*)name, 0x8B267329) != 0 || fn_800FC3B8(0x10) != 0) && PlayerInHost((Actor*)p) != 0)
        boost = 1;
    if (boost != 0)
    {
        speedY *= 1.5f;
        speedX *= 1.5f;
        accel *= 1.5f;
    }

    if (*(u32*)(p + 0x7B4) & 0x200000)
    {
        switch (*(int*)(p + 0x748))
        {
            case 0:
                speedY *= 1.5f;
                speedX *= 1.5f;
                accel *= 1.5f;
                break;
            case 1:
                speedY *= 1.75f;
                speedX *= 1.75f;
                accel *= 1.75f;
                break;
            case 2:
                speedY *= 2.0f;
                speedX *= 2.0f;
                accel *= 2.0f;
                break;
        }
    }

    if (*(u32*)(p + 0x7B4) & 0x100000)
    {
        speedY *= *(float*)(p + 0x744);
        accel *= *(float*)(p + 0x744);
        *(float*)(p + 0x394) = 1.0f;
        if (*(int*)(p + 0x26A8) == -1)
            *(int*)(p + 0x26A8) = FxStart(lbl_804D2990.speed[0], 0, 0);
        if (*(int*)(p + 0x26AC) == -1)
            *(int*)(p + 0x26AC) = FxStart(lbl_804D2990.speed[1], 0, 0);
    }
    else
    {
        if (*(int*)(p + 0x26A8) != -1)
        {
            fn_8016EEF4(*(int*)(p + 0x26A8));
            *(int*)(p + 0x26A8) = -1;
        }
        if (*(int*)(p + 0x26AC) != -1)
        {
            fn_8016EEF4(*(int*)(p + 0x26AC));
            *(int*)(p + 0x26AC) = -1;
        }
    }

    switch (*(int*)(p + 0x7E0))
    {
        case 1:
            speedY *= 0.5f;
            speedX *= 0.5f;
            accel *= 0.5f;
            break;
        case 2:
            speedY *= 0.25f;
            speedX *= 0.25f;
            accel *= 0.25f;
            break;
        case 3:
            speedY *= 0.5f;
            speedX *= 0.5f;
            accel *= 0.5f;
            break;
        case 4:
            speedY *= 0.5f;
            speedX *= 0.5f;
            accel *= 0.5f;
            break;
        case 5:
            speedY *= 0.25f;
            speedX *= 0.25f;
            accel *= 0.25f;
            break;
    }

    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(&local, &mtx, p + 0x650);

    stickY = *(float*)(p + 0x394);
    targetY = 0.0f;
    moved = 0;
    if (stickY > 0.0f)
    {
        targetY = __fabsf(stickY) * speedY;
        PlayerResetGunTimer(p);
        moved = 1;
    }
    else if (stickY < 0.0f)
    {
        targetY = -__fabsf(stickY) * speedY;
        PlayerResetGunTimer(p);
        moved = 1;
    }
    stickX = *(float*)(p + 0x38C);
    targetX = 0.0f;
    if (stickX < 0.0f)
    {
        targetX = -__fabsf(stickX) * speedX;
        PlayerResetGunTimer(p);
        moved = 1;
    }
    else if (stickX > 0.0f)
    {
        targetX = __fabsf(stickX) * speedX;
        PlayerResetGunTimer(p);
        moved = 1;
    }
    if (mode == 0)
        targetY = targetX = 0.0f;

    // Hurts a player that keeps moving for longer than the set's limit (-1: no limit).
    if (-1.0f != *(float*)(*(u8**)(p + 0x738) + 0x50))
    {
        if (moved == 1 && *(int*)(p + 0x334) == 0 && *(int*)(p + 0x330) == 0)
            *(float*)(p + 0x71C) += dt;
        else
            *(float*)(p + 0x71C) = 0.0f;
        if (*(float*)(p + 0x71C) > *(float*)(*(u8**)(p + 0x738) + 0x50))
        {
            PlayerDamageMsg damage;
            QueryMsg command;

            damage.sender = p;
            if (*(void**)(p + 0x26E4) != 0)
                damage.damage = *(float*)(*(u8**)(p + 0x738) + 0x54) * *(float*)(p + 0x2734);
            else
                damage.damage = 6800.0f * *(float*)(*(u8**)(p + 0x738) + 0x54);
            damage.hash = 0x4C0B677C;
            damage.bone = -1;
            damage.unk4C = 0.0f;
            SendMsg(fn_800498D0(p), 0x407, &damage);
            command.hash = 0x7FFCFD4F;
            *(int*)&command.result = 0xB32DAF42;
            SendMsg(fn_800498D0(p), 0x41D, &command);
            *(float*)(p + 0x71C) = 0.0f;
        }
    }

    flags = *(u32*)(p + 0x7B4);
    attached = flags & 0x80000;
    if (attached != 0 && *(float*)(p + 0x648) < 1.0f)
    {
        *(float*)(p + 0x648) += 0.001f * (2.5f * *(float*)(p + 0x14FC));
        *(float*)(p + 0x648) = Clamp(*(float*)(p + 0x648), 0.0f, 1.0f);
        *(float*)(p + 0x64C) = (float)-*(int*)(p + 0xA14);
    }
    else if (attached == 0 && (flags & 0x2000000) == 0 &&
             *(float*)(p + 0x648) > 0.0f)
    {
        *(float*)(p + 0x648) -= 0.001f * (2.5f * *(float*)(p + 0x14FC));
        *(float*)(p + 0x648) = Clamp(*(float*)(p + 0x648), 0.0f, 1.0f);
        *(float*)(p + 0x64C) = (float)-*(int*)(p + 0xA14);
    }

    {
        int type = 0;

        if (*(int**)(p + 0x26C8) != 0)
            type = **(int**)(p + 0x26C8);
        switch (type)
        {
            case 0x1091C:
            case 0xA7F71344:
                *(int*)(p + 0x644) = (int)(150.0f * (fn_800A1418(180.0f * *(float*)(p + 0x648)) - 1.0f) / 2.0f);
                break;
            default:
                *(int*)(p + 0x644) = (int)(300.0f * (fn_800A1418(180.0f * *(float*)(p + 0x648)) - 1.0f) / 2.0f);
                break;
        }
    }

    if (*(int*)(p + 0x334) != 0 || *(int*)(p + 0x330) != 0)
        targetY = targetX = 0.0f;

    if (local.x != targetX)
    {
        if (local.x < targetX)
        {
            local.x += dt * accel;
            local.x = Min(local.x, targetX);
        }
        else if (local.x > targetX)
        {
            local.x -= dt * accel;
            local.x = Max(local.x, targetX);
        }
    }
    if (local.y != targetY)
    {
        if (local.y < targetY)
        {
            local.y += dt * accel;
            local.y = Min(local.y, targetY);
        }
        else if (local.y > targetY)
        {
            local.y -= dt * accel;
            local.y = Max(local.y, targetY);
        }
    }

    if (*(u32*)(p + 0x7B4) & 0x800000)
    {
        local.x = 0.0f;
        local.y = 0.0f;
    }

    if (*(u32*)(p + 0x678) & 0x40)
    {
        // circles around: the sideways step over the circumference of the circle of radius 0x5B4
        float turn = 360.0f * (local.x * dt / (3.1415927f * (2.0f * *(float*)(p + 0x5B4))));

        *(float*)(p + 0x690) += turn;
        MtxSetEuler(&mtx, (Vec3*)(p + 0x688));
        PlacementToMatrix((Mtx34*)p, (PlaceF*)&mtx);
        fn_800A0168(&inv, &mtx);
        fn_800A0030(p + 0x650, &inv, &local);
    }
    else
    {
        fn_800A0168(&inv, &mtx);
        fn_800A0030(p + 0x650, &inv, &local);
    }

    if (*(u32*)(p + 0x50) & 0x20000000)
    {
        *(float*)(p + 0x27E0) -= dt;
        *(u32*)(p + 0x7B4) |= 0x40000;
        *(u32*)(p + 0x7B4) &= ~0x1000u;
        if (*(float*)(p + 0x27E0) <= 0.0f || *(int*)(p + 0x964) != 0 || *(int*)(p + 0x960) != 0 ||
            *(int*)(p + 0x9E4) != 0)
        {
            fn_80045EBC(p);
        }
        else
        {
            float push = 0.75f * *(float*)(p + 0x27D8);

            fn_800E1098(push * (*(float*)(p + 0x27E0) / *(float*)(p + 0x27DC)) + push, (float*)(p + 0x650),
                        (float*)(p + 0x27E8));
            *(float*)(p + 0x658) = *(float*)(p + 0x27D8) * (*(float*)(p + 0x27E0) / *(float*)(p + 0x27DC)) /
                                   *(float*)(p + 0x27E4);
        }
    }

    stick = *(float*)(p + 0x394) * *(float*)(p + 0x394) + *(float*)(p + 0x38C) * *(float*)(p + 0x38C);
    if (VecIsZero(&local))
    {
        direction = -1;
    }
    else
    {
        float dot;

        VecNormalizeC(&dir, &local);
        dot = forward.x * dir.x + forward.y * dir.y + forward.z * dir.z;
        if (dot > -0.707f && dot < 0.707f)
        {
            if (right.x * dir.x + right.y * dir.y + right.z * dir.z > 0.0f)
                direction = 3;
            else
                direction = 2;
        }
        else if (dot <= -0.707f)
        {
            direction = 1;
        }
        else
        {
            direction = 0;
        }
    }

    oldState = *(int*)(p + 0x73C);
    if (stick > 0.5f)
    {
        switch (direction)
        {
            case 0:
                *(int*)(p + 0x73C) = 3;
                break;
            case 1:
                *(int*)(p + 0x73C) = 0xD;
                break;
            case 3:
                *(int*)(p + 0x73C) = 0xA;
                break;
            case 2:
                *(int*)(p + 0x73C) = 9;
                break;
        }
    }
    else if (stick > 0.125f)
    {
        switch (direction)
        {
            case 0:
                *(int*)(p + 0x73C) = 2;
                break;
            case 1:
                *(int*)(p + 0x73C) = 0xC;
                break;
            case 3:
                *(int*)(p + 0x73C) = 8;
                break;
            case 2:
                *(int*)(p + 0x73C) = 7;
                break;
        }
    }
    else if (stick > 0.0f)
    {
        switch (direction)
        {
            case 0:
                *(int*)(p + 0x73C) = 1;
                break;
            case 1:
                *(int*)(p + 0x73C) = 0xB;
                break;
            case 3:
                *(int*)(p + 0x73C) = 6;
                break;
            case 2:
                *(int*)(p + 0x73C) = 5;
                break;
        }
    }
    else
    {
        *(int*)(p + 0x73C) = 0;
    }
    if (oldState != *(int*)(p + 0x73C))
        *(u32*)(p + 0x678) |= 0x80;
}

int ActorPlayAnim(int actor, unsigned long anim, int arg);
void EulerNormalize(Vec3* out, Vec3* in);
void MtxGetEuler(Vec3* euler, Mtx34* mtx);
void WeatherSetF98(float value);
float fn_80017084(float value);
extern "C" float fn_800A1394(float degrees);
extern "C" float lbl_804D2944;
extern "C" float lbl_804D294C;
extern "C" float lbl_804D2950;
extern "C" float lbl_804D2954;
extern "C" float lbl_804D2958;
extern "C" float lbl_804D295C;
extern "C" float lbl_804D2964;
extern "C" float lbl_804D2968;
extern "C" float lbl_804D2974;

// Message 0x423: hands the receiver a new placement.
struct PlayerPlaceMsg
{
    int unk0;
    PlaceF* place;
    int unk8;
    int unkC;
};

// Per-frame movement of a player-like object that swings around a point (the placement at 0x758, at the distance
// lbl_804D2944): turns the stick into the angular velocity at 0x788, adds the shake at 0x794-0x7A0, turns the
// placement and sends the resulting one with message 0x423. Name and field meanings are guesses.
extern "C" void fn_80074D68(u8* p, float dt)
{
    float speedY;
    float speedX;
    float accel;
    float alongAccel = lbl_804D2950;
    float same;
    float strength;
    float rate;
    float x;
    float y;
    float z;
    Mtx34 inv;
    PlaceF place;
    Vec3 target;
    Vec3 offset;
    PlayerPlaceMsg msg;
    Vec3 euler;
    Vec3 from;
    Vec3 to;
    Vec3 stick;

    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    speedY = *(float*)(*(u8**)(p + 0x738) + 0x8) * *(float*)(p + 0x734);
    speedX = *(float*)(*(u8**)(p + 0x738) + 0xC) * *(float*)(p + 0x734);

    if (*(float*)(p + 0x394) > 0.0f)
    {
        target.y = __fabsf(*(float*)(p + 0x394)) * speedY;
        PlayerResetGunTimer(p);
    }
    else if (*(float*)(p + 0x394) < 0.0f)
    {
        target.y = -__fabsf(*(float*)(p + 0x394)) * speedY;
        PlayerResetGunTimer(p);
    }
    else
    {
        target.y = 0.0f;
    }
    if (*(float*)(p + 0x38C) < 0.0f)
    {
        target.x = -__fabsf(*(float*)(p + 0x38C)) * speedX;
        PlayerResetGunTimer(p);
    }
    else if (*(float*)(p + 0x38C) > 0.0f)
    {
        target.x = __fabsf(*(float*)(p + 0x38C)) * speedX;
        PlayerResetGunTimer(p);
    }
    else
    {
        target.x = 0.0f;
    }

    // moves the distance towards the wanted one
    if (lbl_804D2944 < lbl_804D2948)
    {
        lbl_804D2944 += 0.001f * (lbl_804D294C * dt);
        if (lbl_804D2944 > lbl_804D2948)
            lbl_804D2944 = lbl_804D2948;
    }
    else if (lbl_804D2944 > lbl_804D2948)
    {
        lbl_804D2944 -= 0.001f * (lbl_804D294C * dt);
        if (lbl_804D2944 < lbl_804D2948)
            lbl_804D2944 = lbl_804D2948;
    }

    if (lbl_804D2960 != 0)
    {
        // the more the wanted velocity points against the current one, the closer to lbl_804D2954
        if (VecIsZero((Vec3*)(p + 0x788)) || VecIsZero(&target))
        {
            accel = alongAccel;
        }
        else
        {
            VecNormalizeC(&from, (Vec3*)(p + 0x788));
            VecNormalizeC(&to, &target);
            same = 0.5f * (1.0f + (from.x * to.x + from.y * to.y + from.z * to.z));
            accel = (1.0f - same) * lbl_804D2954 + same * alongAccel;
        }
        VecSet(&stick, *(float*)(p + 0x394), *(float*)(p + 0x38C), 0.0f);
        strength = fn_800E1020(&stick.x);
        rate = (1.0f - strength) * lbl_804D2958 + strength * accel;
    }
    else
    {
        rate = lbl_804D295C;
    }

    if (*(float*)(p + 0x788) != target.x)
    {
        if (*(float*)(p + 0x788) < target.x)
        {
            *(float*)(p + 0x788) += dt * rate;
            *(float*)(p + 0x788) = Min(*(float*)(p + 0x788), target.x);
        }
        else if (*(float*)(p + 0x788) > target.x)
        {
            *(float*)(p + 0x788) -= dt * rate;
            *(float*)(p + 0x788) = Max(*(float*)(p + 0x788), target.x);
        }
    }
    if (*(float*)(p + 0x78C) != target.y)
    {
        if (*(float*)(p + 0x78C) < target.y)
        {
            *(float*)(p + 0x78C) += dt * rate;
            *(float*)(p + 0x78C) = Min(*(float*)(p + 0x78C), target.y);
        }
        else if (*(float*)(p + 0x78C) > target.y)
        {
            *(float*)(p + 0x78C) -= dt * rate;
            *(float*)(p + 0x78C) = Max(*(float*)(p + 0x78C), target.y);
        }
    }

    // blends the shake range over the time set by PlayerHandleGunEvent
    if (lbl_804D2988 > 0.0f)
    {
        lbl_804D2988 -= dt;
        if (lbl_804D2988 <= 0.0f)
        {
            lbl_804D2988 = lbl_804D298C = -1.0f;
            lbl_804D296C = lbl_804D2980;
            lbl_804D2970 = lbl_804D2984;
        }
        else
        {
            float t = lbl_804D2988 / lbl_804D298C;

            lbl_804D296C = t * (lbl_804D2980 - lbl_804D2978) + lbl_804D2978;
            lbl_804D2970 = t * (lbl_804D2984 - lbl_804D297C) + lbl_804D297C;
        }
    }

    if (*(int*)(p + 0x794) != 0)
    {
        float low;

        lbl_804D2968 += dt;
        WeatherSetF98(1.0f);
        low = lbl_804D296C;
        *(float*)(p + 0x798) = (lbl_804D2970 - low) * fn_80017084(0.01f * lbl_804D2968) + low;
        if (*(float*)(p + 0x7A0) > 0.0f)
        {
            *(float*)(p + 0x7A0) -= dt;
            if (*(float*)(p + 0x7A0) <= 0.0f)
            {
                ActorPlayAnim(*(int*)(p + 0x38), 0xEC152137, *(int*)(p + 0x38));
                *(int*)(p + 0x794) = 0;
            }
        }
    }
    else if (*(float*)(p + 0x798) > 0.0f)
    {
        WeatherSetF98(0.0f);
        *(float*)(p + 0x798) -= lbl_804D2974 * dt;
        if (*(float*)(p + 0x798) < 0.0f)
            *(float*)(p + 0x798) = 0.0f;
    }
    else if (*(float*)(p + 0x798) < 0.0f)
    {
        WeatherSetF98(0.0f);
        *(float*)(p + 0x798) += lbl_804D2974 * dt;
        if (*(float*)(p + 0x798) > 0.0f)
            *(float*)(p + 0x798) = 0.0f;
    }
    else
    {
        WeatherSetF98(0.0f);
    }

    MtxGetEuler(&euler, (Mtx34*)(p + 0x758));
    euler.z += *(float*)(p + 0x788) * dt / 30.0f;
    euler.x += *(float*)(p + 0x78C) * dt / 30.0f;
    if (0.0f != *(float*)(p + 0x798))
    {
        euler.z += 0.001f * (dt * (*(float*)(p + 0x798) * fn_800A1394(*(float*)(p + 0x79C))));
        euler.x += 0.001f * (dt * (*(float*)(p + 0x798) * fn_800A1418(*(float*)(p + 0x79C))));
    }
    euler.x = Clamp(euler.x, -lbl_804D2964, lbl_804D2964);
    EulerNormalize(&euler, &euler);
    MtxSetEuler((Mtx34*)(p + 0x758), &euler);

    offset.x = 0.0f;
    offset.y = lbl_804D2944;
    offset.z = 0.0f;
    fn_800A0168(&inv, p + 0x758);
    fn_800A0030(&offset, &inv, &offset);
    x = *(float*)(p + 0x77C) + offset.x;
    y = *(float*)(p + 0x780) + offset.y;
    z = *(float*)(p + 0x784) + offset.z;
    msg.place = &place;
    *(float*)(p + 0x690) += *(float*)(p + 0x788) * dt / 30.0f;
    MtxSetEuler((Mtx34*)msg.place, (Vec3*)(p + 0x688));
    msg.place->pos.x = x;
    msg.place->pos.y = y;
    msg.place->pos.z = z;
    SendMsg(*(int*)(p + 0x38), 0x423, &msg);
}

extern "C" void fn_8009F5B0(const void* owner);
extern "C" void fn_8009F50C(int* out, const int* in);
extern "C" int fn_8001F0DC(void* owner, IVec3* pos, int flags, PlayerGroundState* state, int* out,
                           void** hit, int* found, int a);
extern "C" int fn_800758E4(u8* p, PlayerGroundState* g, int flag, float dt);
extern "C" float lbl_804D2914;
extern "C" float lbl_804D2918;
extern "C" float lbl_804D291C;
extern "C" float lbl_804D2920;
extern "C" float lbl_804D2924;
extern "C" float lbl_804D2928;

// Per-frame ground follow and fall damage of a player-like object. Name is a guess.
extern "C" void fn_80075560(u8* p, float dt)
{
    PlayerGroundState* g = (PlayerGroundState*)(p + 0x604);
    int reply = 0;

    if (*(u8**)(p + 0x26E4) != 0)
        PlayerQueryName(&reply, *(int*)(*(u8**)(p + 0x26E4) + 0x38), 0x7D45BF64);

    if (g->active != 0 && reply == 0)
    {
        u32 flags = *(u32*)(p + 0x7B4);

        if ((flags & 8) || (flags & 0x08000000))
        {
            fn_800758E4(p, g, 1, dt);
            g->height = g->position - g->offset;
            g->result = 0;
            if (g->height < g->floor)
            {
                g->height = g->floor;
                g->position = g->height + g->offset;
                *(u32*)(p + 0x7B4) |= 0x1000;
            }
            else
            {
                *(u32*)(p + 0x7B4) &= ~0x1000u;
            }
        }
        else if ((*(u32*)(p + 0x50) & 0x04000000) == 0)
        {
            g->result = fn_800758E4(p, g, 1, dt);
            g->position = (float)g->unk38 + (g->height + g->offset);
        }
    }
    else if (*(u32*)(p + 0x7B4) & 8)
    {
        g->height = (float)*(int*)(p + 0x2C) - g->offset;
        g->result = 0;
    }

    if (g->result == 1 ||
        (g->result == 0 && (*(u32*)(p + 0x7B4) & 8) && (*(u32*)(p + 0x7B4) & 0x40000) && g->velocity[2] < 0.0f))
    {
        *(u32*)(p + 0x678) |= 0x400;
        *(float*)(p + 0x728) += g->lastHeight - g->height;
    }
    else if (*(u32*)(p + 0x678) & 0x400)
    {
        *(u32*)(p + 0x678) &= ~0x400u;
        *(float*)(p + 0x728) += g->lastHeight - g->height;
        if (PlayerInHost((Actor*)p))
        {
            float fall = -*(float*)(p + 0x728);
            float low;
            float middle;
            float high;
            PlayerDamageMsg msg;

            if (fn_80049940())
            {
                high = lbl_804D2920;
                middle = lbl_804D2924;
                low = lbl_804D2928;
            }
            else
            {
                high = lbl_804D2914;
                middle = lbl_804D2918;
                low = lbl_804D291C;
            }
            msg.hash = 0xEA31D667;
            if (fall >= high)
            {
                msg.damage = *(float*)(p + 0x2734);
                SendMsg(*(int*)(p + 0x38), 0x407, &msg);
            }
            else if (fall >= middle)
            {
                float half = *(float*)(p + 0x2734) / 2.0f;
                float part = (fall - middle) / (high - middle);

                msg.damage = part * half + half;
                SendMsg(*(int*)(p + 0x38), 0x407, &msg);
            }
            else if (fall > low)
            {
                float half = *(float*)(p + 0x2734) / 2.0f;
                float part = (fall - low) / (middle - low);

                msg.damage = part * half;
                SendMsg(*(int*)(p + 0x38), 0x407, &msg);
            }
        }
        *(float*)(p + 0x728) = 0.0f;
    }
    g->lastHeight = g->height;
}

// Turns a velocity into the ground plane, keeping its length and never pointing down. Inline: retail repeats
// the whole block in fn_800758E4.
static inline void PlayerGroundVelocity(Vec3* out, Player* player, float dt)
{
    float nx = 0.000244140625f * player->ground.normal[0];
    float ny = 0.000244140625f * player->ground.normal[1];
    float nz = 0.000244140625f * player->ground.normal[2];
    float cz = player->ground.velocity[0] * ny - player->ground.velocity[1] * nx;
    float cx = player->ground.velocity[1] * nz - player->ground.velocity[2] * ny;
    float cy = player->ground.velocity[2] * nx - player->ground.velocity[0] * nz;

    out->y = nz * cx - nx * cz;
    out->z = nx * cy - ny * cx;
    out->x = ny * cz - nz * cy;
    fn_800E1098(dt * fn_800E1020(player->ground.velocity), &out->x, &out->x);
    out->z = (0.0f > out->z) ? 0.0f : out->z;
}

// Moves a player-like object along the ground: finds the floor under it, attaches it to what it stands on and
// integrates the fall. Returns 0 standing, 1/2 falling, 3 rising onto the floor, 4 a large step. Name is a
// guess.
extern "C" int fn_800758E4(u8* p, PlayerGroundState* g, int flag, float dt)
{
    int found;
    void* hit = 0;
    IVec3 normal;
    IVec3 local;
    IVec3 pos;
    Vec3 before;
    Vec3 after;
    float floor;
    float diff;

    normal.x = 0;
    normal.y = 0;
    normal.z = 0;
    normal.y = g->unk18 << 8;
    fn_8009F5B0(p);
    fn_8009F50C(&local.x, &normal.x);

    {
        float az = __fabsf(*(float*)(p + 0x658));
        float ax = __fabsf(*(float*)(p + 0x650));
        float ay = __fabsf(*(float*)(p + 0x654));

        if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) != 0)
            PlayerGroundVelocity(&before, (Player*)p, dt);
        else
            before.z = 0.0f;
    }

    pos.x = *(int*)(p + 0x24);
    pos.y = *(int*)(p + 0x28);
    if ((*(u32*)(p + 0x7B4) & 0x40000) || (*(u32*)(p + 0x7B4) & 0x08000000) ||
        (int)(*(u32*)(p + 0x62C) >> 24) == 2 || (int)(*(u32*)(p + 0x62C) >> 24) == 0x13)
    {
        pos.z = *(int*)(p + 0x2C);
    }
    else
    {
        pos.z = (int)(before.z + ((float)*(int*)(p + 0x2C) + *(float*)(p + 0x1488)));
    }

    found = 0;
    floor = (float)fn_8001F0DC(p, &pos, 0x08000000, g, &g->unk20, &hit, &found, 0);
    if (fn_80049940() == 0)
        fn_8001F0DC(p, &pos, 0x0A000000, 0, &g->unk20, 0, 0, 0);
    if (found == 0 && *(float*)(p + 0x1494) <= 64.0f)
    {
        pos.z += 0xFA;
        floor = (float)fn_8001F0DC(p, &pos, 0x08000000, g, &g->unk20, &hit, &found, 0);
    }
    if (found != 0)
    {
        PlayerGroundVelocity(&after, (Player*)p, dt);
        if (__fabsf(g->floor - floor) > 3.0f)
            g->floor = floor;
    }
    else
    {
        return 0;
    }

    if (hit != 0)
    {
        if (!PlayerInHost((Actor*)p) &&
            ((int)(*(u32*)((u8*)hit + 0x38) >> 24) == 2 || (int)(*(u32*)((u8*)hit + 0x38) >> 24) == 4))
            g->groundId = -1;
        else
            g->groundId = *(int*)((u8*)hit + 0x38);
    }
    else
    {
        g->groundId = -1;
    }

    if (hit != 0)
    {
        if (PlayerQueryName(*(int*)((u8*)hit + 0x38), 0x41E, 0xAFDE81D6))
            fn_80212814(*(int*)(p + 0x38), g->groundId, -1, 0, 0, 0);
        else
            fn_8021284C(*(int*)(p + 0x38));
    }
    else
    {
        fn_8021284C(*(int*)(p + 0x38));
    }

    diff = g->floor - g->lastHeight;
    if (diff > 0.0f)
    {
        float up = (before.z > after.z) ? before.z : after.z;
        if (diff >= 192.0f + up && flag != 0 && hit != 0)
            return 4;
        g->height = g->floor;
        return 3;
    }
    if (diff < 0.0f)
    {
        float height;

        if ((*(u32*)(p + 0x7B4) & 0x40000) == 0)
            g->fallSpeed += dt * *(float*)(*(int*)(p + 0x738) + 0x7C);
        if (g->fallSpeed < -20.0f)
            g->fallSpeed = -20.0f;
        height = g->height - g->fallSpeed * dt;
        if (height < g->floor || flag == 0)
        {
            g->height = g->floor;
            g->fallSpeed = 0.0f;
            g->drop -= g->height - g->floor;
            return 0;
        }
        g->drop -= g->height - height;
        g->height = height;
        if (diff < -192.0f * dt / 100.0f)
            return 1;
        g->drop = 0.0f;
        return 2;
    }
    g->drop = 0.0f;
    return 0;
}

// Clears the gun-motion flag bits of a player and resets two model offsets
// (name is a guess; offsets and masks are transcribed from retail).
void PlayerResetGunMotionFlags(void* owner)
{
    u8* p = (u8*)owner;
    float zero = 0.0f;

    *(u32*)(p + 0x7B4) &= ~0x00040000u;
    *(u32*)(p + 0x7B4) &= ~0x08000000u;
    *(u32*)(p + 0x7B4) &= ~0x04000000u;
    *(u32*)(p + 0x7B4) &= ~0x00000008u;
    *(float*)(p + 0x658) = zero;
    *(float*)(p + 0x610) = *(float*)(p + 0x614);
    *(float*)(p + 0x618) = zero;
}

int MinigameGetScratch(void);
float ZoneGetUnkC4(void);
float ZoneGetUnkC8(void);
void ScreenPrintf(const char* format, ...);
extern "C" Mtx34* fn_800C6414(int view);
extern "C" void fn_800A025C(Vec3* out, Mtx34* m, int row);
extern "C" void fn_8016D440(Vec3* out, Vec3* in);
extern "C" void fn_8016D4EC(Vec3* out, Vec3* in);
extern "C" void fn_8016D614(Vec3* out, Vec3* a, Vec3* b);
extern "C" void fn_80009170(void* from, void* to, int r, int g, int b);
extern "C" float lbl_804D28B8;   // AimAssistSlowdownPct (name from the debug text)
extern "C" float lbl_804D28BC;
extern "C" float lbl_804D28C0;
extern "C" float lbl_804D28C4;
extern "C" float lbl_804D28C8;
extern "C" float lbl_804D28CC;
extern "C" float lbl_804D28D0;
extern "C" float lbl_804D28D4;
extern "C" float lbl_804D28D8;
extern "C" float lbl_804D28DC;
extern "C" float lbl_804D28E0;
extern "C" float lbl_804D28E4;
extern "C" float lbl_804D28E8;
extern "C" float lbl_804D28EC;
extern "C" float lbl_804D28F0;
extern "C" float lbl_804D28F4;
extern "C" float lbl_804D28F8;
extern "C" float lbl_804D28FC;
extern "C" float lbl_804D2900;
extern "C" float lbl_804D454C;
extern "C" int lbl_804D4550;     // shows the debug text

// Aim assist of a player with a gun: turns the player with the actor it aims at (0x1DAC). Compares the yaw to the
// target now with the one after this frame's move (`move`) and turn, and turns by a part of the
// difference that depends on the distance, the speed, the turn speed and how far off the aim is. The factor names
// come from the debug text; the other names are guesses.
extern "C" void fn_80075F94(float dt, u8* p, float* move)
{
    PlaceF place;
    Vec3 toTarget;
    Vec3 alpha;
    Vec3 forward;
    Vec3 forwardAngles;
    Vec3 targetAngles;
    Vec3 alphaPrime;
    Vec3 nextToTarget;
    Vec3 nextForward;
    Vec3 nextForwardAngles;
    Vec3 nextTargetAngles;
    Vec3 deltaAlpha;
    u8* target;
    Mtx34* view;
    float nextY;
    float nextX;
    float distance;
    float nextZ;
    float velX;
    float velY;
    float velZ;
    float targetX;
    float targetY;
    float targetZ;
    float inner;
    float outer;
    float coneModifier;
    float turned;
    float turn;
    float distancePct;
    float velocityPct;
    float rotationPct;
    float speedPct;
    float rotation;

    if (fn_802A1D04() != 0)
    {
        if (MinigameGetScratch() != 0 && fn_800FC3B8(0) == 0)
            return;
    }
    else if (*(int*)(p + 0x1CB0) != 0)
    {
        return;
    }
    if (*(int*)(p + 0x7D0) == 0)
        return;
    if (*(u8**)(p + 0x26E4) != 0 && (int)(*(u32*)(*(u8**)(p + 0x26E4) + 0x38) >> 24) == 1 &&
        *(u8**)(*(u8**)(p + 0x26E4) + 0x84) != 0 &&
        *(u32*)(*(u8**)(*(u8**)(p + 0x26E4) + 0x84) + 0x1C) != 0x942B64F0)
        return;
    target = *(u8**)(p + 0x1DAC);
    if (target == 0)
        return;

    if ((int)(*(u32*)(target + 0x38) >> 24) == 0x13)
    {
        float perTime = 1.0f / dt;

        velX = *(float*)(target + 0x240) * perTime;
        velY = *(float*)(target + 0x244) * perTime;
        velZ = *(float*)(target + 0x248) * perTime;
    }
    else if ((int)(*(u32*)(target + 0x38) >> 24) == 2)
    {
        velX = *(float*)(target + 0x650);
        velY = *(float*)(target + 0x654);
        velZ = *(float*)(target + 0x658);
    }

    // the yaw between the view and the target
    targetX = *(int*)(target + 0x24);
    targetY = *(int*)(target + 0x28);
    targetZ = *(int*)(target + 0x2C);
    toTarget.x = targetX - *(float*)(p + 0x67C);
    toTarget.y = targetY - *(float*)(p + 0x680);
    toTarget.z = targetZ - *(float*)(p + 0x684);
    view = fn_800C6414(*(int*)(p + 0x248));
    fn_800A025C(&forward, view, 1);
    toTarget.z = 0.0f;
    forward.z = 0.0f;
    VecNormalizeC(&forward, &forward);
    VecNormalizeC(&toTarget, &toTarget);
    fn_8016D440(&forwardAngles, &forward);
    fn_8016D440(&targetAngles, &toTarget);
    fn_8016D614(&alpha, &forwardAngles, &targetAngles);

    // the same after this frame's move and turn
    nextX = *(float*)(p + 0x67C) + move[0];
    nextY = *(float*)(p + 0x680) + move[1];
    nextZ = *(float*)(p + 0x684) + move[2];
    nextX -= velX;
    nextY -= velY;
    nextZ -= velZ;
    fn_8016D440(&forwardAngles, &forward);
    turned = dt * *(float*)(p + 0x6E4);
    forwardAngles.z -= turned;
    fn_8016D4EC(&nextForward, &forwardAngles);
    nextToTarget.x = targetX - nextX;
    nextToTarget.y = targetY - nextY;
    nextToTarget.z = targetZ - nextZ;
    nextToTarget.z = 0.0f;
    nextForward.z = 0.0f;
    distance = VecNormalizeC(&nextToTarget, &nextToTarget);
    VecNormalizeC(&nextForward, &nextForward);
    fn_8016D440(&nextForwardAngles, &nextForward);
    fn_8016D440(&nextTargetAngles, &nextToTarget);
    fn_8016D614(&alphaPrime, &nextForwardAngles, &nextTargetAngles);

    inner = 4096.0f - 4096.0f * (ZoneGetUnkC4() / 180.0f);
    outer = 4096.0f - 4096.0f * (ZoneGetUnkC8() / 180.0f);
    if (*(int*)(p + 0x1DB0) > inner)
        coneModifier = 1.0f;
    else if (*(int*)(p + 0x1DB0) < outer)
        coneModifier = 0.0f;
    else
        coneModifier = 1.0f - (inner - *(int*)(p + 0x1DB0)) / (inner - outer);

    EulerNormalize(&alpha, &alpha);
    EulerNormalize(&alphaPrime, &alphaPrime);
    fn_8016D614(&deltaAlpha, &alphaPrime, &alpha);
    turn = deltaAlpha.z * (lbl_804D28B8 * coneModifier);

    if (distance > lbl_804D28BC)
    {
        if (distance < lbl_804D28C4)
        {
            if (distance < lbl_804D28C0)
            {
                distancePct = (distance - lbl_804D28BC) / (lbl_804D28C0 - lbl_804D28BC);
                distancePct *= lbl_804D28CC - lbl_804D28C8;
                distancePct += lbl_804D28C8;
            }
            else
            {
                distancePct = (distance - lbl_804D28C0) / (lbl_804D28C4 - lbl_804D28C0);
                distancePct *= lbl_804D28D0 - lbl_804D28CC;
                distancePct += lbl_804D28CC;
            }
        }
        else
        {
            distancePct = lbl_804D28D0;
        }
    }
    else
    {
        distancePct = lbl_804D28C8;
    }

    if (*(float*)(p + 0x65C) > lbl_804D28D4)
    {
        if (*(float*)(p + 0x65C) < lbl_804D28DC)
        {
            if (*(float*)(p + 0x65C) < lbl_804D28D8)
            {
                velocityPct = (*(float*)(p + 0x65C) - lbl_804D28D4) / (lbl_804D28D8 - lbl_804D28D4);
                velocityPct *= lbl_804D28E0 - lbl_804D454C;
                velocityPct += lbl_804D454C;
            }
            else
            {
                velocityPct = (*(float*)(p + 0x65C) - lbl_804D28D8) / (lbl_804D28DC - lbl_804D28D8);
                velocityPct *= lbl_804D28E4 - lbl_804D28E0;
                velocityPct += lbl_804D28E0;
            }
        }
        else
        {
            velocityPct = lbl_804D28E4;
        }
    }
    else
    {
        velocityPct = lbl_804D454C;
    }

    rotation = *(float*)(p + 0x6E4);
    if (rotation < 0.0f)
        rotation = -rotation;
    if (rotation > lbl_804D28E8)
    {
        if (rotation < lbl_804D28F0)
        {
            if (rotation < lbl_804D28EC)
            {
                rotationPct = (rotation - lbl_804D28E8) / (lbl_804D28EC - lbl_804D28E8);
                rotationPct *= lbl_804D28F8 - lbl_804D28F4;
                rotationPct += lbl_804D28F4;
            }
            else
            {
                rotationPct = (rotation - lbl_804D28EC) / (lbl_804D28F0 - lbl_804D28EC);
                rotationPct *= lbl_804D28FC - lbl_804D28F8;
                rotationPct += lbl_804D28F8;
            }
        }
        else
        {
            rotationPct = lbl_804D28FC;
        }
    }
    else
    {
        rotationPct = lbl_804D28F4;
    }

    if (0.0f != velocityPct)
        speedPct = rotationPct * velocityPct;
    else if (0.0f == rotation)
        speedPct = 0.0f;
    else
        speedPct = rotationPct;

    if (lbl_804D4550 != 0)
    {
        fn_80009170(*(u8**)(p + 0x1DAC) + 0x24, p + 0x24, 0xFF, 0, 0);
        ScreenPrintf("Alpha = %0.9f\n", alpha.z);
        ScreenPrintf("AlphaPrime = %0.9f\n", alphaPrime.z);
        ScreenPrintf("DeltaAlpha.yaw = %0.9f\n", deltaAlpha.z);
        ScreenPrintf("DeltaAlpha.yaw * AimAssistSlowdownPct = %0.9f\n", deltaAlpha.z * lbl_804D28B8);
        ScreenPrintf("Distance Pct = %0.9f\n", distancePct);
        ScreenPrintf("Velocity Pct = %0.9f\n", velocityPct);
        ScreenPrintf("Rotation Pct = %0.9f\n", rotationPct);
        ScreenPrintf("OuterConeModifier = %0.9f\n", coneModifier);
        ScreenPrintf("Final delta = %0.9f\n", speedPct * (turn * distancePct));
    }

    *(float*)(p + 0x690) -= speedPct * (Clamp(turn, -lbl_804D2900, lbl_804D2900) * distancePct);
    EulerNormalize((Vec3*)(p + 0x688), (Vec3*)(p + 0x688));
    MtxSetEuler((Mtx34*)&place, (Vec3*)(p + 0x688));
    place.pos.x = *(float*)(p + 0x67C);
    place.pos.y = *(float*)(p + 0x680);
    place.pos.z = *(float*)(p + 0x684);
    PlacementToMatrix((Mtx34*)p, &place);
}

void RadToFixed(IVec3* out, const Vec3* in);
struct Actor;
void* ZoneGetLinked(Actor* actor);
void MarkLookupEntryFlag(int id);
extern "C" void fn_8009F028(void* owner, IVec3* angles);
extern "C" float lbl_804D28B0;
extern "C" float lbl_804D28B4;
extern "C" float lbl_804D292C;
extern "C" float lbl_804D2930;
extern "C" float lbl_804D2934;
extern "C" float lbl_804D2938;
extern "C" float lbl_804D293C;
extern "C" float lbl_804D2940;
extern "C" float lbl_804D4538;
extern "C" float lbl_804D453C;
extern "C" float lbl_804D4540;
extern "C" float lbl_804D4544;
extern "C" float lbl_804D4554;

// Difference of two angles in degrees, taken the short way round.
static inline float AngleDifference(float a, float b)
{
    float from = a;

    if (__fabsf(a - b) > 180.0f)
    {
        if (a < b)
            from = a + 360.0f;
        else
            b += 360.0f;
    }
    return from - b;
}

// Restarts the turn acceleration ramp. Inline: retail repeats the four stores at each use.
static inline void PlayerResetTurnRamp(u8* p)
{
    *(float*)(p + 0x6F8) = lbl_804D2938;
    *(float*)(p + 0x6FC) = lbl_804D293C;
    *(float*)(p + 0x700) = lbl_804D4554;
    *(float*)(p + 0x704) = lbl_804D2940;
}

// Per-frame turning (yaw) of a player-like object: scales the stick input, accelerates the turn speed, applies
// it and keeps the yaw within the allowed arc. Name is a guess.
extern "C" void fn_800769A0(u8* p, float dt)
{
    int boost;
    int slow;
    int flag50;
    int name;
    float rate;
    float arc;
    float input;
    float step;
    float diff;
    float delta;
    IVec3 fixed;

    if (*(int*)(p + 0x1CA8) == 1)
        return;

    boost = 0;
    slow = 0;
    flag50 = *(u32*)(p + 0x50) & 0x100000;
    name = PlayerQueryName(*(int*)(p + 0x38), 0x41E, 0x2DA8293C);
    if ((fn_800F7C64((void*)name, 0x8B267329) != 0 || fn_800FC3B8(0x10) != 0) && PlayerInHost((Actor*)p))
        boost = 1;

    if (*(u8**)(p + 0x26E4) != 0 && (int)(*(u32*)(*(u8**)(p + 0x26E4) + 0x38) >> 24) == 1)
    {
        u8* d = *(u8**)(*(u8**)(p + 0x26E4) + 0x84);
        arc = *(float*)(d + 0x3C);
        rate = *(float*)(d + 0x40);
        if (arc < 0.0f)
            arc = *(float*)(*(u8**)(p + 0x738) + 0x4C);
        if (rate < 0.0f)
            rate = *(float*)(*(u8**)(p + 0x738) + 0x1C);
    }
    else
    {
        arc = *(float*)(*(u8**)(p + 0x738) + 0x4C);
        rate = *(float*)(*(u8**)(p + 0x738) + 0x1C);
    }

    if (*(int*)(p + 0x2FC) != 3 && *(int*)(p + 0x300) != 3 && *(int*)(p + 0x2FC) <= 1 &&
        *(int*)(p + 0x300) <= 1)
        *(u32*)(p + 0x678) &= ~0x100u;
    if (*(u32*)(p + 0x678) & 0x100)
        slow = 1;

    if (0.0f != *(float*)(p + 0x390) - *(float*)(p + 0x594))
        PlayerResetGunTimer(p);

    input = *(float*)(p + 0x390);
    switch (*(int*)(p + 0x7E0))
    {
        case 1:
            input *= lbl_804D4540;
            break;
        case 2:
            input *= lbl_804D4544;
            break;
        case 3:
            input *= 0.5f;
            break;
        case 4:
            input *= lbl_804D4538;
            break;
        case 5:
            input *= lbl_804D453C;
            break;
    }

    if (input < 0.0f)
    {
        if (*(float*)(p + 0x6EC) > 0.0f)
            PlayerResetTurnRamp(p);
    }
    else if (*(float*)(p + 0x6EC) < 0.0f)
    {
        PlayerResetTurnRamp(p);
    }

    if (*(int*)(p + 0x334) != 0)
    {
        if (input < -0.6f)
            input = (0.6f + input) / 0.4f;
        else if (input > 0.6f)
            input = (input - 0.6f) / 0.4f;
        else
            input = 0.0f;
        input += *(float*)(p + 0x594);
    }
    *(float*)(p + 0x6EC) = input;

    rate *= 0.32768f * input;
    if (boost != 0 || slow != 0)
        rate *= 1.5f;

    if (*(int*)(p + 0x1C94) != 0)
    {
        if (*(int*)(p + 0x1DCC) != 0)
        {
            rate *= 0.5f;
            *(float*)(p + 0x6E4) *= 0.5f;
        }
        else if (ZoneGetLinked((Actor*)p) != 0 &&
                 ((*(int*)(p + 0x1DC0) != 0 && flag50 == 0) || (*(int*)(p + 0x1DC4) != 0 && flag50 != 0)) &&
                 *(int*)(p + 0x1DC8) != 0 && *(int*)(p + 0x1D88) != 0)
        {
            rate *= 0.5f;
            *(float*)(p + 0x6E4) *= 0.5f;
        }
    }

    if (0.0f == rate)
    {
        if (0.0f == *(float*)(p + 0x6E4))
        {
            *(float*)(p + 0x6E8) = *(float*)(*(u8**)(p + 0x738) + 0x20);
            PlayerResetTurnRamp(p);
        }
        else
        {
            *(float*)(p + 0x6E8) = *(float*)(p + 0x6F0);
        }
    }
    else
    {
        if ((rate < 0.0f && *(float*)(p + 0x6F4) >= 0.0f) || (rate > 0.0f && *(float*)(p + 0x6F4) <= 0.0f))
        {
            *(float*)(p + 0x6E4) = 0.0f;
            *(float*)(p + 0x6E8) = *(float*)(*(u8**)(p + 0x738) + 0x20);
            PlayerResetTurnRamp(p);
        }
        if (*(float*)(p + 0x6FC) > 0.0f)
        {
            if (dt > *(float*)(p + 0x6FC))
            {
                float rest = dt - *(float*)(p + 0x6FC);
                *(float*)(p + 0x6FC) = 0.0f;
                *(float*)(p + 0x704) = *(float*)(p + 0x704) - rest;
            }
            else
            {
                *(float*)(p + 0x6FC) -= dt;
            }
            *(float*)(p + 0x6E8) = lbl_804D2938;
        }
        else if (*(float*)(p + 0x704) > 0.0f)
        {
            *(float*)(p + 0x704) -= dt;
            *(float*)(p + 0x6E8) = lbl_804D4554;
        }
        else
        {
            *(float*)(p + 0x6E8) = lbl_804D292C / 1000.0f * dt + *(float*)(p + 0x6E8);
            if (*(float*)(p + 0x6E8) > lbl_804D2930)
                *(float*)(p + 0x6E8) = lbl_804D2930;
        }
        if (0.0f != *(float*)(p + 0x6E4))
            *(float*)(p + 0x6F0) = __fabsf(*(float*)(p + 0x6E4) / lbl_804D2934);
    }

    diff = rate - *(float*)(p + 0x6E4);
    if (*(float*)(p + 0x6E4) < rate)
    {
        if (boost == 0 && slow == 0)
            step = *(float*)(p + 0x6E8) * dt;
        else
            step = 1.5f * (*(float*)(p + 0x6E8) * dt);
        step *= diff * lbl_804D28B0 + lbl_804D28B4;
        *(float*)(p + 0x6E4) += step;
        if (*(float*)(p + 0x6E4) > rate)
            *(float*)(p + 0x6E4) = rate;
    }
    else if (*(float*)(p + 0x6E4) > rate)
    {
        if (boost == 0 && slow == 0)
            step = *(float*)(p + 0x6E8) * dt;
        else
            step = 1.5f * (*(float*)(p + 0x6E8) * dt);
        step *= diff * lbl_804D28B0 - lbl_804D28B4;
        *(float*)(p + 0x6E4) += step;
        if (*(float*)(p + 0x6E4) < rate)
            *(float*)(p + 0x6E4) = rate;
    }

    delta = -(dt * *(float*)(p + 0x6E4));
    *(float*)(p + 0x690) += delta;
    EulerNormalize((Vec3*)(p + 0x688), (Vec3*)(p + 0x688));

    if (360.0f != arc)
    {
        float center = *(float*)(p + 0x718);
        float off = AngleDifference(center, *(float*)(p + 0x690));
        float half = arc / 2.0f;

        if (off > half)
        {
            *(float*)(p + 0x690) = center - half;
            EulerNormalize((Vec3*)(p + 0x688), (Vec3*)(p + 0x688));
        }
        else if (off < -half)
        {
            *(float*)(p + 0x690) = center + half;
            EulerNormalize((Vec3*)(p + 0x688), (Vec3*)(p + 0x688));
        }
    }

    RadToFixed(&fixed, (Vec3*)(p + 0x688));
    fn_8009F028(p, &fixed);
    *(float*)(p + 0x6F4) = rate;
    if (0.0f != delta)
        MarkLookupEntryFlag(*(int*)(p + 0x38));
}

// Resets the gun-motion vector and the aim offset of a player
// (name is a guess; offsets are transcribed from retail).
void PlayerResetGunMotion(void* owner)
{
    u8* p = (u8*)owner;

    float zero = 0.0f;

    *(float*)(p + 0x650) = zero;
    *(float*)(p + 0x654) = zero;
    *(float*)(p + 0x658) = zero;
    *(float*)(p + 0x620) = zero;
    *(float*)(p + 0x684) = *(float*)(p + 0x610) -
                           (float)*(int*)(*(int*)(p + 0x40) + 8);
}

// Tells whether the player's gun-motion vector is non-zero
// (name is a guess; offsets are transcribed from retail).
int PlayerGunVecNonZero(void* owner)
{
    u8* p = (u8*)owner;
    float zero = 0.0f;

    if (zero != *(float*)(p + 0x650) || zero != *(float*)(p + 0x654) ||
        zero != *(float*)(p + 0x658))
        return 1;
    return 0;
}

extern "C" int fn_800F7C64(void*, unsigned long);
extern "C" int fn_800FC3B8(int);
int PlayerInHost(Actor* actor);
void ActorGetMatrix(Mtx34* out, Actor* actor);
extern "C" void fn_800A0030(void*, void*, void*);

// The player's local motion (the motion vector run through its matrix) as a fraction of the motion set's
// maximum speeds (the set at 0x738 has a second pair used while flag 0x40000 is set). `rate` is the value at
// 0x6E4 against the run speed. Any output may be null. Names are guesses.
extern "C" void fn_800770F8(u8* p, float* outY, float* outX, float* outRate)
{
    Mtx34 mtx;
    Vec3 local;
    int name;
    float speed;

    ActorGetMatrix(&mtx, (Actor*)p);
    fn_800A0030(&local, &mtx, p + 0x650);
    if (*(u32*)(p + 0x7B4) & 0x40000) {
        if (outY != 0)
            *outY = __fabsf(local.y / *(float*)(*(u8**)(p + 0x738) + 0x10));
        if (outX != 0)
            *outX = __fabsf(local.x / *(float*)(*(u8**)(p + 0x738) + 0x14));
    } else {
        if (outY != 0)
            *outY = __fabsf(local.y / *(float*)(*(u8**)(p + 0x738) + 0x8));
        if (outX != 0)
            *outX = __fabsf(local.x / *(float*)(*(u8**)(p + 0x738) + 0xC));
    }

    speed = 0.32768f * *(float*)(*(u8**)(p + 0x738) + 0x1C);
    PlayerQueryName(&name, *(int*)(p + 0x38), 0x2DA8293C);
    if (fn_800F7C64((void*)name, 0x8B267329) != 0 || fn_800FC3B8(0x10) != 0) {
        if (PlayerInHost((Actor*)p) != 0)
            speed *= 1.5f;
    } else if (*(u32*)(p + 0x678) & 0x100) {
        speed *= 1.5f;
    }
    if (outRate != 0)
        *outRate = __fabsf(*(float*)(p + 0x6E4) / speed);
}

// Returns the address of the gun-motion vector of a player (name is a guess).
float* PlayerGetGunVec(void* owner)
{
    return (float*)((u8*)owner + 0x650);
}

int FxFind(const char* name);
// Looks up the two ghost speed effects (names from the retail string pool).
void PlayerInitGhostFx(void)
{
    lbl_804D2990.speed[0] = FxFind("Ghost_Speed_01_L");
    lbl_804D2990.speed[1] = FxFind("Ghost_Speed_02_L");
}

void FixedToRad(Vec3* out, const IVec3* in);
extern "C" int fn_8001F0DC(void* owner, IVec3* pos, int flags, PlayerGroundState* state, int* out,
                           void** hit, int* found, int a);
extern "C" int fn_802A1D04(void);

// Resets the player's motion state at a spawn point: `spawn` holds the fixed-point angles at 0x38 and the
// position at 0x44. Also clears the collision contacts and reloads the tuning values. Names are guesses.
extern "C" void fn_80077330(void* owner, void* spawn)
{
    u8* p = (u8*)owner;
    u8* s = (u8*)spawn;
    IVec3 pos;
    int i;
    int j;

    FixedToRad((Vec3*)(p + 0x688), (IVec3*)(s + 0x38));
    fn_8009F028(p, (IVec3*)(s + 0x38));
    *(IVec3*)(p + 0x24) = *(IVec3*)(s + 0x44);
    *(float*)(p + 0x67C) = *(int*)(s + 0x44);
    *(float*)(p + 0x680) = *(int*)(s + 0x48);
    *(float*)(p + 0x684) = *(int*)(s + 0x4C);
    pos = *(IVec3*)(p + 0x24);
    *(float*)(p + 0x620) = 0.0f;
    *(float*)(p + 0x614) = *(float*)(p + 0x610) = fn_8001F0DC(p, &pos, 0, 0, 0, 0, 0, 0);
    *(int*)(p + 0x638) = 1;
    *(IVec3*)(p + 0x694) = *(IVec3*)(p + 0x24);
    *(float*)(p + 0x650) = 0.0f;
    *(float*)(p + 0x654) = 0.0f;
    *(float*)(p + 0x658) = 0.0f;
    *(int*)(p + 0x6A0) = 0;
    *(int*)(p + 0x6A4) = 0;
    *(int*)(p + 0x6A8) = 0;
    *(int*)(p + 0x6AC) = 0;
    *(int*)(p + 0x6B0) = 0;
    *(int*)(p + 0x6B4) = 0;
    *(int*)(p + 0x6B8) = 0;
    *(Vec3*)(p + 0x6D8) = *(Vec3*)(p + 0x67C);
    *(float*)(p + 0x6CC) = 0.0f;
    *(float*)(p + 0x6D0) = 0.0f;
    *(float*)(p + 0x6D4) = 0.0f;

    for (i = 0; i < 0x100; i++) {
        for (j = 0; j < 4; j++) {
            (&sContacts[i].n.x)[j] = 0.0f;
            (&sPrevContacts[i].n.x)[j] = 0.0f;
        }
        sContactHit[i] = 0;
        sPrevContactHit[i] = 0;
    }

    lbl_804D452C = FxFind("ghostwind");
    lbl_804D4530 = FxFind("Fido_Pant");
    *(int*)(p + 0x708) = -1;
    lbl_804D4524 = 0;
    lbl_804D4528 = 0;
    *(float*)(p + 0x6E4) = 0.0f;
    *(float*)(p + 0x6E8) = 0.0f;
    *(float*)(p + 0x6EC) = 0.0f;
    *(float*)(p + 0x6F0) = 1.0f;
    *(float*)(p + 0x6F4) = 0.0f;
    PlayerResetTurnRamp(p);
    *(float*)(p + 0x718) = 0.0f;
    *(float*)(p + 0x71C) = 0.0f;
    *(float*)(p + 0x734) = 1.0f;
    *(float*)(p + 0x744) = 1.39f;
    *(int*)(p + 0x748) = 0;
    lbl_804D4538 = 0.44f;
    lbl_804D453C = 0.25f;
    if (fn_802A1D04() == 0) {
        lbl_804D4540 = 0.065f;
        lbl_804D4544 = 0.012f;
    } else {
        lbl_804D4540 = 0.075f;
        lbl_804D4544 = 0.025f;
    }
    lbl_804D2964 = 30.0f;
    lbl_804D2944 = 45000.0f;
    lbl_804D2948 = 45000.0f;
    lbl_804D2960 = 1;
    *(int*)(p + 0x720) = 0;
    *(float*)(p + 0x724) = 0.0f;
    *(float*)(p + 0x728) = 0.0f;
    *(int*)(p + 0x74C) = 0;
    if (fn_802A1D04() == 0) {
        lbl_804D28F4 = 1.0f;
        lbl_804D28F8 = 0.74f;
        lbl_804D28FC = 0.4f;
        lbl_804D2900 = 10.0f;
    } else {
        lbl_804D28F4 = 0.4f;
        lbl_804D28F8 = 0.74f;
        lbl_804D28FC = 1.0f;
        lbl_804D2900 = 2.5f;
    }
}
