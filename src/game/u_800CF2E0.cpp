// u_800CF2E0.cpp (0x800CF2E0-0x800D0254): a game subsystem with AppMain hooks (fn_800CF2E0..fn_800CF390; the
// last registers the message handler fn_800CF3C0 through fn_80026660), split from the old u_800C5028 range.
// Boundary evidence: starts after the previous file's inline list virtuals (0x800CF2E0); own .sdata2 pool from
// 0x804D6FE8 (0.0f, 1.0f duplicated); .data 0x8039B8F8-0x8039B960, .rodata 0x80344BA0, .sdata 0x804D2BB8.
// The AppMain hooks read no data and could be their own small file.
// Names are descriptive guesses; unmatched against retail unless noted.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef signed long s32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void qsort(void* base, unsigned long n, unsigned long size, int (*cmp)(const void*, const void*));
void fn_80026660(int msg, void* handler, int arg);
void fn_800933D0(int anim);
void fn_8009337C(int anim);
int fn_80084540(int to, int msg, void* data, void* result);
int fn_800C5210(int to, int msg, void* data);
int SendMsg(int to, int msg, void* data);
void fn_800CC984(void);
void fn_800C748C(void);
}
void AnimUnref(int anim);
void AnimRef(int anim);


void VFree(void* p);

// The state block of the creature (8 bytes).
struct SubsysBlock {
    int state;              // 0x00: index into lbl_8039B920
    int flag;               // 0x04: the creature's type is one of lbl_8039B8F8
};

struct SubsysInfo {
    u32 id;                 // 0x00
    u8 pad04[0x18];
    int anim;               // 0x1C
    u8 pad20[0x174 - 0x20];
    u32 type;               // 0x174
};

// The creature (only the fields used here; the layout of u_801D9A70's Creature).
struct SubsysActor {
    u8 pad000[0x30];
    int (*msgFn)(int msg, void* data);  // 0x030
    u8 pad034[0xC4 - 0x34];
    SubsysInfo* info;       // 0x0C4
    int* unkC8;             // 0x0C8
    u8 pad0CC[0xFC - 0xCC];
    int unkFC;              // 0x0FC
    u8 pad100[4];
    void* update104;        // 0x104
    u8 pad108[4];
    void* update10C;        // 0x10C
    u8 pad110[0x130 - 0x110];
    SubsysBlock* block;     // 0x130
    u8 pad134[0x21C - 0x134];
    int unk21C;             // 0x21C
    int unk220;             // 0x220
    u8 pad224[8];
    void* target;           // 0x22C
    u8 pad230[0x268 - 0x230];
    int hp;                 // 0x268
    u8 pad26C[4];
    u8 conds[0x18];         // 0x270
    int unk288;             // 0x288
    u8 pad28C[0x5FC - 0x28C];
    void* fn5FC;            // 0x5FC
    void* fn600;            // 0x600
    u8 pad604[0x904 - 0x604];
    float health;           // 0x904
};

// One state of the creature (16 bytes): enter, may-leave and update callbacks and a name.
typedef int (*SubsysStateFunc)(void* actor);

struct SubsysState {
    SubsysStateFunc enter;                  // 0x00
    SubsysStateFunc canLeave;               // 0x04
    SubsysStateFunc update;                 // 0x08
    const char* name;                       // 0x0C
};

extern "C" {
int fn_800D022C(SubsysActor* c);
int fn_800D0224(SubsysActor* c);
int fn_800D0138(SubsysActor* c);
int fn_800D0114(SubsysActor* c);
int fn_800D0098(SubsysActor* c);
int fn_800CFF58(void* owner);
int fn_800CFD84(void* owner);
int fn_800CFC78(SubsysActor* c);
int fn_800CFC80(void* owner);
int fn_800CFF2C(SubsysActor* c);
int fn_800CFF24(SubsysActor* c);
int fn_800CFEA4(SubsysActor* c);
}

// Creature types that get the flag in fn_800CFB78 (0x8039B8F8), and their number.
u32 lbl_8039B8F8[] = {
    0x3585F2ED, 0xF63E7769, 0x70E9C213, 0x745A81AE, 0x570B183D,
    0x8FA80B9E, 0xBEA8CA88, 0x0BE90C1A, 0xF83F8EF6, 0x80F3B697,
};
int lbl_804D2BB8 = 10;

// The four states (0x8039B920): 0 idle, 1 follow, 2 reported, 3 attack.
SubsysState lbl_8039B920[4] = {
    { (SubsysStateFunc)fn_800D022C, (SubsysStateFunc)fn_800D0224, (SubsysStateFunc)fn_800D0138, "" },
    { (SubsysStateFunc)fn_800D0114, (SubsysStateFunc)fn_800D0098, (SubsysStateFunc)fn_800CFF58, "" },
    { (SubsysStateFunc)fn_800CFD84, (SubsysStateFunc)fn_800CFC78, (SubsysStateFunc)fn_800CFC80, "" },
    { (SubsysStateFunc)fn_800CFF2C, (SubsysStateFunc)fn_800CFF24, (SubsysStateFunc)fn_800CFEA4, "" },
};

void* VAlloc(int size);
int HasCondition(void* set, int i);
void ConditionSetBit(void* set, int i, int v);
void ConditionUpdateBit(void* set, int i, int v);
int MemFlagIsSet(void* set, int i);
void* FollowGetTargetObj(void* set);
void FollowSetTargetObj(void* set, void* target);
void FollowOffsetUpdate(void* p);
int AssetFind(u32 a, u32 b);
void CrouchSetFlag(int v);
struct Msg;
void RoomMsgState(Msg* m);
void Fn8021E654(int v);
extern "C" {
int fn_800B26B8(SubsysActor* a);
int fn_800B22F8(SubsysActor* a, int slot);
void fn_800B261C(SubsysActor* a, int slot, void** out);
void fn_800BBCA8(SubsysActor* a);
int fn_800BAF40(SubsysActor* a);
void fn_800BC56C(SubsysActor* a, void* target);
int fn_800B8D68(int a, int b, int c);
void fn_801BE9FC(SubsysActor* a);
void fn_801BEABC(u32 hash, int anim, SubsysActor* a);
}


extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHashSeed(const char* s, u32 h) {
    int i;

    if (s == 0) {
        return 0;
    }
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

struct Owner;
struct Actor;
int OwnerId(Owner* o);
int ActorPlayAnim(int owner, u32 anim, int arg);
const char* StrGetIndex(int index, u32* len);
Actor* PlayerGetPossessor(int id);
int PlayerHud(Actor* player);
void HudMessageN(int hud, const char* text, u32 len, float a, float b, float c, float d);
extern "C" {
int fn_80049940(void);
int fn_802A1D04(void);
String operator+(const String& a, const String& b);
void fn_8028C188(Buffer* b, char* data, int len);
}

// Message 0x400 (state query) as this creature reads it.
struct SubsysQuery {
    SubsysActor* actor;     // 0x00
    int ownerId;            // 0x04
    int unk08;              // 0x08
    int state;              // 0x0C
    float f10;              // 0x10
    float f14;              // 0x14
    int flags;              // 0x18
    int unk1C;              // 0x1C
};

// Message 0x41E (keyed query with a text reply).
struct SubsysNameMsg {
    SubsysActor* actor;     // 0x00
    u32 cmd;                // 0x04
    int unk08;              // 0x08
    Buffer result;          // 0x0C
};

// Messages 0x40A / 0xC14.
struct SubsysAnimQuery {
    SubsysActor* actor;     // 0x00
    int from;               // 0x04
    u32 anim;               // 0x08
    u32 result;             // 0x0C
};

// Message 0x40B payload (play an animation from an asset).
struct SubsysAnimMsg {
    int unk0;               // 0x00
    int unk4;               // 0x04
    u32 key;                // 0x08
    int asset;              // 0x0C
    int unk10;              // 0x10
};

static inline void SubsysStateName(Buffer* out, const char* s) {
    String name(s);
    String newline("\n");
    const String& text = name + newline;

    fn_8028C188(out, text.mData, text.mLength);
}

// Message payload of 0x800/0x801 sent to the subsystem (0x4E000000).
struct SubsysMsg {
    int unk0;               // 0x00
    int unk4;               // 0x04
    float value;            // 0x08
};

// Asks the target for a value; the reply is the first word of the answer string.
inline int QueryGet(int* out, int target, u32 hash) {
    QueryMsg q;
    int r;

    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    r = SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
    return r;
}

// Asks an asset for its target object (hash 0x040EFE5F, answer kind 2).
inline int QueryGetTarget(int asset) {
    QueryMsg q;

    q.hash = 0x040EFE5F;
    *(int*)&q.result = 0;
    q.unk8 = 2;
    SendMsg(asset, 0x41E, &q);
    return *(int*)&q.result;
}

//@@800CF2E0
extern "C" void fn_800CF2E0(void) {
}
//@@end
// Sends message 0x801 with a value to the subsystem.
extern "C" void fn_800CF2E4(float v);
void fn_800CF2E4(float v) {
    SubsysMsg m;
    int result;

    m.value = v;
    m.unk0 = 0;
    m.unk4 = 0;
    if (fn_800C5210(0x4E000000, 0x801, &m) == 0) {
        fn_80084540(0x4E000000, 0x801, &m, &result);
    }
}
//@@end
// Sends message 0x800 to the subsystem.
extern "C" void fn_800CF33C(void);
void fn_800CF33C(void) {
    SubsysMsg m;
    int result;

    m.unk0 = 0;
    m.unk4 = 0;
    if (fn_800C5210(0x4E000000, 0x800, &m) == 0) {
        fn_80084540(0x4E000000, 0x800, &m, &result);
    }
}
//@@end
//@@800CF390
extern "C" int fn_800CF3C0(int msg, int a, int* data);

// Registers the message 0x4E handler.
extern "C" void fn_800CF390(void) {
    fn_80026660(0x4E, (void*)fn_800CF3C0, 0);
}
//@@end
// Message handler of type 0x4E.
int fn_800CF3C0(int msg, int a, int* data) {
    int r;
    int result;

    r = fn_800C5210(0x4E000000, a, data);
    if (r == 0) {
        r = fn_80084540(0x4E000000, a, data, &result);
    }
    if (r == 0) {
        switch (a) {
        case 0x41D:
            switch (data[1]) {
            case 0xE9A7747A:
                CrouchSetFlag(data[3]);
                break;
            case 0xCF040EC2:
            case 0x117DC8CC:
                RoomMsgState((Msg*)data);
                break;
            }
            break;
        case 0x40D:
            Fn8021E654(data[1]);
            break;
        default:
            return 0;
        }
    }
    return r;
}
// Message handler of the creature (as ImpMsg in u_80251CB8.cpp).
extern "C" int fn_800CF4B4(int msg, void* data);
int fn_800CF4B4(int msg, void* data) {
    SubsysQuery q;
    SubsysAnimMsg am;

    switch (msg) {
    case 0x400: {
        SubsysQuery* m = (SubsysQuery*)data;
        SubsysActor* a = m->actor;

        m->ownerId = OwnerId((Owner*)a);
        m->state = (a->health > 0.0f) ? 1 : 0;
        m->f10 = 1.0f;
        m->f14 = 1.0f;
        if (a->info->type == 0x9B934DE4) {
            m->flags = 3;
        } else {
            m->flags = 2;
        }
        m->unk1C = 0;
        return 1;
    }
    case 0x41E: {
        SubsysNameMsg* m = (SubsysNameMsg*)data;
        SubsysBlock* b = m->actor->block;

        switch (m->cmd) {
        case 0xAD8576FA: {
            {
                String name(lbl_8039B920[b->state].name);
                String nl("\n");
                const String& text = name + nl;

                fn_8028C188(&m->result, text.mData, text.mLength);
            }
            return 0;
        }
        case 0xFF3C0C68:
            *(int*)&m->result = b->flag;
            return 1;
        case 0x5ED5BF20:
            *(u32*)&m->result = 0x8EB9A32A;
            return 1;
        }
        return 0;
    }
    case 0x40A: {
        SubsysAnimQuery* m = (SubsysAnimQuery*)data;
        SubsysActor* a;

        q.actor = m->actor;
        a = m->actor;
        q.ownerId = OwnerId((Owner*)a);
        m->actor->msgFn(0x400, &q);
        if (ActorPlayAnim(OwnerId((Owner*)a), StrHashSeed("QUERY", m->anim), m->from) != 0) {
            m->result = 0;
            return 1;
        }
        if (MemFlagIsSet(a->conds, 0xB) != 0) {
            return 1;
        }
        if (a->health > 0.0f && (q.flags & 2)) {
            if (m->anim == 0x3CA34BD6) {
                m->result = 0x1379C466;
                return 1;
            }
            if (m->anim == 0x7C44EC3D) {

                if (fn_80049940() != 0) {
                    m->result = 0xA53F7E23;
                    return 1;
                }
                am.unk4 = 0;
                am.asset = -1;
                m->result = 0xF21581DE;
                am.key = m->result;
                am.asset = AssetFind(0xC0A77187, 0x25A645);
                SendMsg(m->from, 0x40B, &am);
                return 1;
            }
        }
        return 0;
    }
    case 0xC14: {
        SubsysAnimQuery* m = (SubsysAnimQuery*)data;

        if (m->result == 0x7BF91F20 && fn_802A1D04() != 0) {
            SubsysInfo* info = m->actor->info;

            if (info != 0 && info->id == 0x80F3B697 && (int)(m->anim >> 24) == 2) {
                u32 len = 0;

                HudMessageN(PlayerHud(PlayerGetPossessor(m->anim)), StrGetIndex(AssetFind(0xBAA22E62, 0x2DF0C512), &len),
                            len, 1.0f, 1.0f, 1.0f, 15.0f);
                return 1;
            }
        }
        return 0;
    }
    }
    return 0;
}
// Update: runs the current state and moves to the state the creature wants (0 idle, 1 flag 5 set, 2 reported by
// 0x4B000000, 3 hp above 4).
// Picks the state the creature wants: 1 with memory flag 5, 2 (or back to 0 from 2) while 0x4B000000 reports,
// 3 with hp above 4, else 0. A one-use inline: retail tests `c` against null again right after
// fn_800CF914 has returned for a null `c` (cmplwi r25,0 at 0x800CF998), which only an inlined helper produces.
inline int SubsysPickState(SubsysActor* c) {
    int mode;
    int val;
    int hp;
    SubsysBlock* b;

    if (c == 0) {
        return 0;
    }
    hp = c->hp;
    b = c->block;
    if (MemFlagIsSet(c->conds, 5)) {
        mode = 1;
    } else if (QueryGet(&val, 0x4B000000, 0xE2A324C4) != 0 && val != 0) {
        if (b->state != 2) {
            return 2;
        }
        return 0;
    } else if (hp > 4) {
        mode = 3;
    } else {
        mode = 0;
    }
    if (mode == 1) {
        return 1;
    }
    if (mode == 3) {
        return 3;
    }
    return 0;
}

extern "C" int fn_800CF914(void* owner);
int fn_800CF914(void* owner) {
    SubsysActor* a;
    SubsysBlock* b;
    int next;

    if (owner == 0) {
        return 0;
    }
    a = (SubsysActor*)owner;
    b = a->block;
    if (HasCondition(a->conds, 10) || HasCondition(a->conds, 11)) {
        return 1;
    }
    if (lbl_8039B920[b->state].update(a) != 0) {
        next = SubsysPickState((SubsysActor*)owner);
        if (next != b->state && lbl_8039B920[b->state].canLeave(a) != 0) {
            lbl_8039B920[next].enter(a);
            ConditionSetBit(a->conds, 0x40, 0);
            ConditionSetBit(a->conds, 0x41, 0);
            ConditionSetBit(a->conds, 0x43, 0);
            ConditionSetBit(a->conds, 0x42, 0);
        }
    }
    return 1;
}
//@@800CFB38
// Destroy: drops the update callback and frees the state block (as CreatureFree in u_801D9A70.cpp).
extern "C" void fn_800CFB38(SubsysActor* a) {
    a->update104 = 0;
    VFree(a->block);
    a->block = 0;
}
//@@end
// Init: allocates the state block, enters state 0 and flags the creature types listed in lbl_8039B8F8.
extern "C" void fn_800CFB78(SubsysActor* c);
void fn_800CFB78(SubsysActor* c) {
    SubsysBlock* b;
    int i;

    c->update104 = (void*)fn_800CF914;
    b = (SubsysBlock*)VAlloc(sizeof(SubsysBlock));
    if (b == 0) {
        c->block = 0;
        return;
    }
    ConditionUpdateBit(c->conds, 0x19, 1);
    ConditionUpdateBit(c->conds, 0x18, 1);
    ConditionUpdateBit(c->conds, 0x23, 1);
    c->block = b;
    c->unkFC = 0;
    b->state = 0;
    b->flag = 0;
    lbl_8039B920[0].enter(c);
    for (i = 0; i < lbl_804D2BB8; i++) {
        if (c->info->id == lbl_8039B8F8[i]) {
            b->flag = 1;
            break;
        }
    }
    c->fn5FC = (void*)fn_800CC984;
    c->fn600 = (void*)fn_800CC984;
}
//@@800CFC78
extern "C" int fn_800CFC78(SubsysActor* c) {
    return 1;
}
//@@end
// State 2 update.
extern "C" int fn_800CFC80(void* owner);
int fn_800CFC80(void* owner) {
    int val;
    SubsysActor* c;
    int r;

    if (owner == 0) {
        return 0;
    }
    c = (SubsysActor*)owner;
    r = QueryGet(&val, 0x4B000000, 0xE2A324C4);
    if (r != 0 && val == 0) {
        fn_800BBCA8(c);
        c->unk288 = 0;
        return 1;
    }
    if (fn_800BAF40(c) == -1) {
        fn_800BBCA8(c);
        c->unk288 = 0;
        return 1;
    }
    return 0;
}

// State 2 enter.
extern "C" int fn_800CFD84(void* owner);
int fn_800CFD84(void* owner) {
    SubsysActor* c;
    int reply[4];

    if (owner == 0) {
        return 0;
    }
    c = (SubsysActor*)owner;
    c->block->state = 2;
    c->unk288 = 2;
    if ((u32)c->unkC8[3] >> 24) {
        int to = AssetFind(-1, c->unkC8[3]);

        to = QueryGetTarget(to);
        SendMsg(fn_800B8D68(to, 0, 0), 0x416, reply);
        fn_800BC56C(c, (void*)reply[0]);
        fn_801BE9FC(c);
        fn_801BEABC(0x4138C253, c->info->anim, c);
    }
    return 1;
}

// State 3 update.
extern "C" int fn_800CFEA4(SubsysActor* c);
int fn_800CFEA4(SubsysActor* c) {
    int slot;

    if (c == 0) {
        return 0;
    }
    slot = fn_800B26B8(c);
    if (slot != 4) {
        if (fn_800B22F8(c, slot) == 4) {
            c->hp = 4;
            return 1;
        }
    } else {
        c->hp = 4;
        return 1;
    }
    fn_800BBCA8(c);
    return 0;
}

extern "C" int fn_800CFF24(SubsysActor* c);
int fn_800CFF24(SubsysActor* c) {
    return 1;
}

// State 3 enter.
extern "C" int fn_800CFF2C(SubsysActor* c);
int fn_800CFF2C(SubsysActor* c) {
    if (c == 0) {
        return 0;
    }
    c->block->state = 3;
    c->unk288 = 0;
    return 1;
}

// State 1 update.
extern "C" int fn_800CFF58(void* owner);
int fn_800CFF58(void* owner) {
    SubsysActor* c = (SubsysActor*)owner;
    int slot;
    int hp;
    void* pick;

    if (c == 0) {
        return 0;
    }
    slot = fn_800B26B8(c);
    if (slot != 4) {
        hp = fn_800B22F8(c, slot);
        fn_800B261C(c, slot, &pick);
        if (hp != 4) {
            c->hp = hp;
            if (MemFlagIsSet(c->conds, 5)) {
                return 1;
            }
        }
    }
    if (c->unk220 == 0) {
        if (MemFlagIsSet(c->conds, 5)) {
            return 1;
        }
    } else if (c->unk220 == 2) {
        c->update10C = (void*)fn_800C748C;
        if (FollowGetTargetObj(c->conds) != c->target) {
            FollowSetTargetObj(c->conds, c->target);
            if (c->unk21C != 0) {
                fn_800BC56C(c, c->target);
            }
        }
        if (fn_800BAF40(c) == -1 && c->unk21C != 0) {
            FollowSetTargetObj(c->conds, 0);
            c->unk288 = 0;
        }
    }
    return 0;
}

// twin of u_801AADA8 FollowOffsetInit
extern "C" int fn_800D0098(SubsysActor* c);
int fn_800D0098(SubsysActor* c) {
    if (c == 0) {
        return 0;
    }
    c->update10C = (void*)FollowOffsetUpdate;
    if (c->unk220 == 4) {
        c->unk220 = 0;
    }
    if (HasCondition(c->conds, 0xD)) {
        ConditionSetBit(c->conds, 0xD, 0);
    }
    return 1;
}

// twin of u_801AADA8 FollowStateStart
extern "C" int fn_800D0114(SubsysActor* c);
int fn_800D0114(SubsysActor* c) {
    if (c == 0) {
        return 0;
    }
    c->block->state = 1;
    return 1;
}

// State 0 update.
extern "C" int fn_800D0138(SubsysActor* c);
int fn_800D0138(SubsysActor* c) {
    int val;
    int slot;
    int r;

    if (c == 0) {
        return 0;
    }
    slot = fn_800B26B8(c);
    r = QueryGet(&val, 0x4B000000, 0xE2A324C4);
    if (r != 0 && val != 0) {
        return 1;
    }
    if (slot != 4 && fn_800B22F8(c, slot) != 4) {
        c->hp = 0;
        return 1;
    }
    fn_800BBCA8(c);
    return 0;
}

extern "C" int fn_800D0224(SubsysActor* c);
int fn_800D0224(SubsysActor* c) {
    return 1;
}

// State 0 enter.
extern "C" int fn_800D022C(SubsysActor* c);
int fn_800D022C(SubsysActor* c) {
    if (c == 0) {
        return 0;
    }
    c->block->state = 0;
    c->unk288 = 0;
    return 1;
}
