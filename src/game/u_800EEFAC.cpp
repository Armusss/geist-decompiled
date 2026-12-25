// u_800EEFAC.cpp: "Slippable Foo" actor type (0x800EEFAC-0x800F0374, split from u_800EB1B8).
// Four slots of 0x24 bytes (owner+0xA4), each with a small state machine: the state function pointer at +0x20.
// Names are descriptive guesses; partly drafted, NonMatching.

typedef unsigned long u32;
typedef unsigned char u8;

#include "game/string.h"
#include "game/types.h"

extern "C" double sqrt(double x);
float __fabsf(float x);

struct SlipSlot {
    int id;                // 0x00 actor handle (type in the top byte)
    int unk4;              // 0x04
    int unk8;              // 0x08
    int unkC;              // 0x0C
    float timer10;         // 0x10
    int font14;            // 0x14
    int font18;            // 0x18
    int anim1C;            // 0x1C
    void* state;           // 0x20 state function, null when idle
};
struct SlipDef {
    char pad0[0x24];
    u32 asset24;           // 0x24
};
// Record at SlipOwner+0x84 (only the fields read here).
struct SlipInfo {
    char pad0[0x18];
    int unk18;
    char pad1C[0xB8 - 0x1C];
    void* fxB8;
};
struct SlipOwner {
    char pad0[0x24];
    int pos[3];            // 0x24
    char pad30[0x38 - 0x30];
    int handle;            // 0x38
    char pad3C[0x4C - 0x3C];
    u32 flags4C;           // 0x4C
    char pad50[0x80 - 0x50];
    SlipDef* def;          // 0x80
    SlipInfo* info;        // 0x84
    char pad88[0x8C - 0x88];
    int unk8C;             // 0x8C
    int model;             // 0x90
    char pad94[0x9C - 0x94];
    int unk9C;             // 0x9C
    char padA0[0xA4 - 0xA0];
    SlipSlot* slots;       // 0xA4
    char padA8[0xAC - 0xA8];
    u32 flagsAC;           // 0xAC
};
// The 0x98 bytes allocated at SlipOwner::slots.
struct SlipData {
    SlipSlot slot[4];
    u32 flags90;           // 0x90: bit 0 set while the joint effect is off
    int effect94;          // 0x94
};
struct SlipActor {
    char pad0[0x50];
    u32 flags50;           // 0x50
    char pad54[0x1F0 - 0x54];
    float unk1F0;          // 0x1F0
    char pad1F4[0x248 - 0x1F4];
    int unk248;            // 0x248
    char pad24C[0x7B4 - 0x24C];
    u32 flags7B4;          // 0x7B4
};
// Message 0xC14 payload {pad, arg, id, hash}.
struct SlipMsgC14 {
    int pad0;
    int arg4;
    int id;
    u32 hash;
};
// Reply of message 0x41E: the handler writes a name or a number.
struct QueryResult {
    String name;
};
struct QueryMsg {
    int unk0;
    u32 hash;
    int unk8;
    QueryResult result;
};
struct SlipMsgC00 {
    int pad0;
    int on;
    int pad8[2];
};
// Message 0x410 (handler fills it, unused here) and 0x1C00 payloads.
struct SlipMsgQuad {
    int words[4];
};
// Message 0x411: the joint named `joint`; the handler returns its placement.
struct SlipMsg411 {
    int pad0;
    int joint;             // 0x04
    int pad8[2];
    u32 place[9];          // 0x10
    int pos[3];            // 0x34
};
// Message 0xC07: move to `pos`.
struct SlipMsgC07 {
    int pad0;
    int mode;              // 0x04
    int pad8[2];
    IVec3 pos;             // 0x10
};
// Message 0x40D payload.
struct SlipMsg40D {
    int pad0;
    int arg4;
    int arg8;
};

// The player actor (only the fields read here).
struct SlipHost {
    char pad0[0x38];
    u32 id;                // 0x38
};
struct SlipPlayer {
    char pad0[0x24];
    int pos[3];            // 0x24
    char pad30[0x1C0 - 0x30];
    Mtx34 mtx;             // 0x1C0
    char pad1F0[0x26E4 - 0x1F0];
    SlipHost* host;        // 0x26E4
};
// Data of the messages fn_800EF334 handles (message 0x400 replies with the layout of game/msg.h).
struct SlipHandlerMsg {
    SlipOwner* owner;      // 0x00
    int arg4;              // 0x04
    int arg8;              // 0x08
    u32 argC;              // 0x0C
    union {
        float f;
        int i;
    } arg10;               // 0x10
    union {
        float f;
        int i;
    } arg14;               // 0x14
    int arg18;             // 0x18
    SlipOwner* arg1C;      // 0x1C
};
// Message 0x40B payload.
struct SlipMsg40B {
    int pad0;
    int unk4;
    int unk8;
    int unkC;
};

class Actor;
int ActorIsActive(Actor* a);
int PlayerInHost(Actor* a);
Actor* GetPlayer();
int ActorDefaultMsg(Actor* a, int msg, void* data, int arg);
extern "C" {
void fn_800A025C(Vec3* out, Mtx34* m, int column);
int fn_800388A4(int model, int node);
int fn_800F9614(u32 handle);
int fn_8016F120(void* fx, int* pos);
}

extern unsigned char __upper_map[];

// Name hash of the engine (the same inline helpers as in u_800A6F18).
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

// The hash carried on from an earlier one.
inline unsigned int StrHash(const char* s, unsigned int h) {
    if (s == 0) {
        h = 0;
    } else {
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (unsigned char)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
    }
    return h;
}

// Stand-in for the shared VecNormalize asm helper (game/vecnorm.h, as in u_800265C8): that helper may only be
// used once the unit fully matches. Returns the length.
inline float VecNormalize(Vec3* dst, const Vec3* src) {
    float az = __fabsf(src->z);
    float ay = __fabsf(src->y);
    float ax = __fabsf(src->x);
    float len = 0.0f;

    if ((ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0) {
        dst->x = 0.0f;
        dst->y = 0.0f;
        dst->z = 0.0f;
    } else {
        len = (float)sqrt(src->x * src->x + src->y * src->y + src->z * src->z);
        float inv = 1.0f / len;
        dst->x = src->x * inv;
        dst->y = src->y * inv;
        dst->z = src->z * inv;
    }
    return len;
}

// The zero test of VecNormalize on its own (retail repeats the same code in fn_800EF334).
inline int VecIsZero(const Vec3* v) {
    float az = __fabsf(v->z);
    float ay = __fabsf(v->y);
    float ax = __fabsf(v->x);
    return (ax > 1.1920929e-7f) + (ay > 1.1920929e-7f) + (az > 1.1920929e-7f) == 0;
}

// From a shared header: names of the ghost actions; with the type name below they precede "QUERY" in retail's
// string pool (both are unreferenced here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};
static const char* sTypeName[] = {"Slippable Foo"};

void VFree(void* p);
void FontRelease(int font);
SlipActor* ActorGet(int id);
int ActorPlayAnim(int handle, unsigned long anim, int handle2);   // 0x800C5654
extern "C" int SendMsg(int to, int msg, void* data);                // 0x800265D4
extern "C" int fn_802A1D04(void);
extern "C" void fn_8000706C(int a, int b);
class Actor;
int ActorInitBase(Actor* a);
void ActorUpdate(Actor* a, float dt);
int AssetFind(u32 type, u32 id);
u8* ModelAnimate(int model, char* anim, int flag);
void* VAlloc(int size);
void WrapAngle(IVec3* out, IVec3* in);
void VecSwapXY2(IVec3* out, IVec3* in);
int fn_8007EF48(int owner, int kind, const char* name, int a, int b, int c, int d, int e, int callback,
                int arg);
extern "C" {
void* memset(void* dst, int value, u32 size);
void* fn_8003A3F0(int model, int node, u8* anim);
int fn_801E3738(int a, int model, void* joint);
int fn_80212730(int handle);
void fn_8009F190(IVec3* out, void* place);
int fn_80007138(void);
}
extern u32 lbl_804D2C48;            // 0x26E140
extern int lbl_804D2C4C;            // the four assets looked up at init
extern int lbl_804D2C50;
extern int lbl_804D2C54;
extern int lbl_804D2C58;
typedef void (*SlipStateFn)(SlipOwner* o, SlipSlot* slots, int i, float dt);

// 0x800EEFAC: init: look up the assets, find the joint and allocate the slots.
extern "C" int fn_800EEFAC(SlipOwner* o) {
    int result;
    u8* joints;
    void* joint;
    SlipData* data;

    result = ActorInitBase((Actor*)o);
    o->flags4C |= 0x20000;
    lbl_804D2C4C = AssetFind(0xD9044CBB, 0x26E140);
    lbl_804D2C50 = AssetFind(0xF1754BF2, 0x26E140);
    lbl_804D2C54 = AssetFind(0xD9044CBB, 0x91F39A65);
    lbl_804D2C58 = AssetFind(0xF1754BF2, 0x91F39A65);
    joints = ModelAnimate(o->model, 0, 0);
    if (joints[lbl_804D2C58] != 0xFF) {
        joint = (char*)fn_8003A3F0(o->model, o->unk9C, joints) + joints[lbl_804D2C58] * 0x30;
    } else if (joints[lbl_804D2C50] != 0xFF) {
        joint = (char*)fn_8003A3F0(o->model, o->unk9C, joints) + joints[lbl_804D2C50] * 0x30;
    } else {
        joint = o;
    }
    data = (SlipData*)VAlloc(sizeof(SlipData));
    memset(data, 0, sizeof(SlipData));
    o->slots = data->slot;
    data->effect94 = fn_801E3738(o->unk8C, o->model, joint);
    return result;
}

// 0x800EF114 releases the slots' fonts and frees the slots.
extern "C" void fn_800EF114(SlipOwner* o) {
    SlipSlot* s = o->slots;
    if (s != 0) {
        int i;
        for (i = 0; i < 4; i++, s++) {
            if (s->font18 != -1) {
                FontRelease(s->font18);
            }
            if (s->font14 != -1) {
                FontRelease(s->font14);
            }
        }
        VFree(o->slots);
        o->slots = 0;
    }
}

// 0x800EF19C: update: run the slot states and switch the joint effect with the host's state.
extern "C" void fn_800EF19C(SlipOwner* o, float dt) {
    SlipData* data = (SlipData*)o->slots;
    int i;
    int host;

    for (i = 0; i < 4; i++) {
        if (data->slot[i].state != 0) {
            ((SlipStateFn)data->slot[i].state)(o, data->slot, i, dt);
        }
    }
    host = fn_80212730(o->handle);
    if (host != -1 && (int)((u32)host >> 24) == 1) {
        int info[7];
        if (SendMsg(host, 0x400, info) != 0) {
            int found;
            int state;
            SlipMsgC00 m;
            {
                QueryMsg q;
                q.hash = 0x251E4A;
                *(int*)&q.result = 0;
                q.unk8 = 0;
                found = SendMsg(host, 0x41E, &q);
                state = *(int*)&q.result;
            }
            if (found != 0 && state == 1) {
                if ((data->flags90 & 1) == 0) {
                    data->flags90 |= 1;
                    o->flagsAC |= 0x2000000;
                    m.on = 0;
                    SendMsg(data->effect94, 0xC00, &m);
                }
            } else if (data->flags90 & 1) {
                data->flags90 &= ~1;
                o->flagsAC &= ~0x2000000;
                m.on = 1;
                SendMsg(data->effect94, 0xC00, &m);
            }
        }
    }
    ActorUpdate((Actor*)o, dt);
}
extern "C" void fn_800F016C(SlipOwner* o, SlipSlot* slots, int i);

// Move the host of slot `i` to the target joint; 0 when the target asset is gone. Inline: retail repeats the
// whole body in fn_800EF334 and fn_800EFF88 (fn_800EFF88 keeps its own copy: calling this from it scores
// slightly worse).
static inline int SlipMoveHost(SlipOwner* o, SlipSlot* slots, int i) {
    int id = slots[i].id;
    SlipActor* a = ActorGet(id & 0xFFFFFF);
    SlipMsgQuad info;
    int target;

    SendMsg(slots[i].id, 0x1C00, &info);
    target = AssetFind(0xFFFFFFFF, o->def->asset24);
    if (target == -1) {
        fn_8000706C(0xC, 0);
        if (ActorPlayAnim(o->handle, 0xA1895D65, o->handle) == 0 &&
            ActorPlayAnim(o->handle, 0x72F817A1, o->handle) != 0) {
            SlipSlot* s = &slots[i];
            FontRelease(s->font18);
            FontRelease(s->font14);
            s->font18 = -1;
            s->font14 = -1;
        }
        return 0;
    } else {
        IVec3 angle;
        SlipMsgQuad query;
        SlipMsg411 joint;
        SlipMsgC07 move;
        IVec3 swapped;

        SendMsg(target, 0x410, &query);
        joint.joint = lbl_804D2C50;
        SendMsg(target, 0x411, &joint);
        fn_8009F190(&angle, joint.place);
        angle.z += 0x800;
        WrapAngle(&angle, &angle);
        VecSwapXY2(&swapped, &angle);
        move.pos = *(IVec3*)joint.pos;
        move.mode = 3;
        SendMsg(id, 0xC07, &move);
        a->unk1F0 = 0.0f;
        ActorPlayAnim(o->handle, 0xA1895D65, o->handle);
        a->flags50 &= ~0x4000000;
        return 1;
    }
}

// 0x800EF334: message handler. The actor comes in the message data; `handle` is its id.
extern "C" int fn_800EF334(int handle, int msg, void* data, int arg) {
    SlipHandlerMsg* m = (SlipHandlerMsg*)data;
    SlipOwner* o = m->owner;
    SlipData* slots = (SlipData*)o->slots;

    switch (msg) {
        case 0x400:
            m->arg4 = o->unk8C;
            m->argC = 1;
            m->arg10.f = ActorIsActive((Actor*)o) ? 1.0f : 0.0f;
            m->arg14.f = 0.0f;
            m->arg1C = o;
            m->arg8 = 0;
            m->arg18 = 1;
            return 1;
        case 0x40A:
            if (ActorPlayAnim(handle, StrHash("QUERY", m->arg8), m->arg4) == 0 && m->arg8 == 0x3CA34BD6) {
                u8* joints = ModelAnimate(o->model, 0, 0);
                if (slots->flags90 & 1) {
                    return 0;
                }
                if (joints[lbl_804D2C58] != 0xFF && !fn_800388A4(o->model, lbl_804D2C54)) {
                    return 0;
                }
                if (joints[lbl_804D2C50] != 0xFF && !fn_800388A4(o->model, lbl_804D2C4C)) {
                    return 0;
                }
                SlipPlayer* p = (SlipPlayer*)GetPlayer();
                Vec3 dir;
                Vec3 diff;
                fn_800A025C(&dir, &p->mtx, 1);
                dir.z = 0.0f;
                VecNormalize(&dir, &dir);
                diff.x = (float)(o->pos[0] - p->pos[0]);
                diff.y = (float)(o->pos[1] - p->pos[1]);
                diff.z = (float)(o->pos[2] - p->pos[2]);
                diff.z = 0.0f;
                VecNormalize(&diff, &diff);
                if (VecIsZero(&dir) || VecIsZero(&diff)) {
                    return 0;
                }
                if (dir.x * diff.x + dir.y * diff.y + dir.z * diff.z < 0.707f) {
                    return 0;
                }
                SlipMsg40B q;
                if (o->info != 0) {
                    q.unk4 = o->info->unk18;
                    q.unkC = -1;
                } else {
                    q.unk4 = 0;
                    q.unkC = -1;
                }
                m->argC = 0x26E140;
                SendMsg(m->arg4, 0x40B, &q);
                return 1;
            }
            return 0;
        case 0x409:
            if (slots->flags90 & 1) {
                return 1;
            }
            if (m->argC == lbl_804D2C48) {
                if (m->arg8 != -1) {
                    SlipMsgC14 release;
                    release.id = o->handle;
                    release.hash = 0x9A9CD162;
                    release.arg4 = 0;
                    SendMsg(m->arg8, 0xC14, &release);
                }
                SlipMsgQuad info;
                SendMsg(m->arg8, 0x1C00, &info);
                int index = -1;
                for (int i = 0; i < 4; i++) {
                    if (slots->slot[i].state == 0) {
                        index = i;
                        i = 4;
                    }
                }
                if (index == -1) {
                    return 0;
                }
                SlipSlot* s = &slots->slot[index];
                s->id = m->arg8;
                s->unk4 = m->arg10.i;
                s->unk8 = m->arg14.i;
                s->unkC = fn_800F9614(info.words[2]);
                s->timer10 = (float)s->unkC;
                s->font14 = -1;
                ActorPlayAnim(handle, m->argC, m->arg8);
                if ((int)((u32)m->arg8 >> 24) == 2) {
                    SlipMsg40D joint;
                    joint.arg4 = 1;
                    joint.arg8 = 2;
                    SendMsg(m->arg8, 0x40D, &joint);
                    SendMsg(0x4E000000, 0x40D, &joint);
                    s->state = (void*)fn_800F016C;
                    fn_8016F120(o->info->fxB8, o->pos);
                } else {
                    s->state = 0;
                    SlipMoveHost(o, slots->slot, index);
                }
                return 1;
            }
            break;
        case 0x41E:
            if (m->arg4 == (int)0xDFFA4206) {
                u8* joints = ModelAnimate(o->model, 0, 0);
                SlipPlayer* p = (SlipPlayer*)GetPlayer();
                if (!PlayerInHost((Actor*)p) || (p->host != 0 && (p->host->id >> 24) == 0x13)) {
                    if (ActorIsActive((Actor*)o) && !(slots->flags90 & 1)) {
                        if (joints[lbl_804D2C58] != 0xFF && fn_800388A4(o->model, lbl_804D2C54)) {
                            m->argC = 1;
                        } else if (joints[lbl_804D2C50] != 0xFF && fn_800388A4(o->model, lbl_804D2C4C)) {
                            m->argC = 1;
                        } else {
                            m->argC = 0;
                        }
                    } else {
                        m->argC = 0;
                    }
                } else {
                    m->argC = 0;
                }
                return 1;
            }
            break;
        case 1:
            if ((m->arg8 & 0x04000000) && !(m->arg8 & 0x800)) {
                return 0;
            }
            break;
        case 3:
        case 4:
            return 0;
        case 2:
        default:
            break;
    }
    return ActorDefaultMsg((Actor*)handle, msg, data, arg);
}

extern "C" void fn_800EFD64(SlipOwner* o, SlipSlot* slots, int i);

// 0x800EFC74 slot state: release the font, pick the next state and let the actor go.
extern "C" void fn_800EFC74(SlipOwner* o, SlipSlot* slots, int i) {
    if (slots[i].font14 != -1) {
        FontRelease(slots[i].font14);
        slots[i].font14 = -1;
    }
    if (slots[i].anim1C == -1) {
        slots[i].state = 0;
    } else {
        slots[i].state = (void*)fn_800EFD64;
    }
    SlipActor* a = ActorGet(slots[i].id & 0xFFFFFF);
    a->flags7B4 &= ~0x400000;
    SlipMsg40D m;
    m.arg4 = 0;
    m.arg8 = 2;
    SendMsg(0x4E000000, 0x40D, &m);
    ActorPlayAnim(o->handle, 0x72F817A1, o->handle);
    ActorGet(slots[i].id & 0xFFFFFF)->flags50 &= ~0x4000000;
}

// 0x800EFD64 idle slot state.
extern "C" void fn_800EFD64(SlipOwner* o, SlipSlot* slots, int i) {
}

// 0x800EFD68 enters the release state.
extern "C" void fn_800EFD68(SlipOwner* o, SlipSlot* slots, int i) {
    slots[i].state = (void*)fn_800EFC74;
}

extern "C" int fn_800EFEB4(SlipOwner* o, int unused, SlipSlot* s);

// 0x800EFD80 slot state: once the loading wait is over, white in and end the slot.
// Drops the slot's early font and restarts its timer. Inline: retail works on a copy of the slot pointer here.
static inline void SlipFadeRestart(SlipSlot* s) {
    if (s->timer10 <= 100.0f && s->font18 != -1) {
        FontRelease(s->font18);
        s->font18 = -1;
    }
    s->timer10 = 120.0f;
}

extern "C" void fn_800EFD80(SlipOwner* o, SlipSlot* slots, int i) {
    SlipSlot* s = &slots[i];
    SlipActor* a = ActorGet(s->id & 0xFFFFFF);

    if (fn_80007138() == 0) {
        SlipFadeRestart(&slots[i]);
        slots[i].state = (void*)fn_800EFD68;
        slots[i].anim1C = o->handle;
        if (fn_802A1D04() == 0) {
            fn_8000706C(0xC, 0);
            fn_8007EF48(-1, 0, "White In", 0, 0, 8, 8, 8, (int)fn_800EFEB4, (int)&slots[i]);
        } else {
            fn_8007EF48(a->unk248, 1, "White In", 0, 0, 8, 8, 8, (int)fn_800EFEB4, (int)&slots[i]);
        }
    }
}

// 0x800EFEB4 slot finished: free the actor, tell it, restore the animation.
extern "C" int fn_800EFEB4(SlipOwner* o, int unused, SlipSlot* s) {
    SlipMsg40D m2;
    if ((int)((u32)s->id >> 24) == 2) {
        ActorGet(s->id & 0xFFFFFF)->flags50 &= ~2;
    }
    if (s->id != -1) {
        SlipMsgC14 m;
        m.id = s->id;
        m.hash = 0xE363D9DB;
        m.arg4 = 0;
        SendMsg(s->id, 0xC14, &m);
    }
    m2.arg4 = 0;
    SendMsg(0x4E000000, 0x40D, &m2);
    ActorPlayAnim(s->anim1C, 0x9100E28C, s->anim1C);
    if (s->state == (void*)fn_800EFD64) {
        s->state = 0;
    } else {
        s->anim1C = -1;
    }
    return 1;
}

// 0x800EFF88 slot state: move the host to the target joint, or give up when the target asset is gone.
extern "C" void fn_800EFF88(SlipOwner* o, SlipSlot* slots, int i) {
    int id = slots[i].id;
    SlipActor* a = ActorGet(id & 0xFFFFFF);
    SlipMsgQuad info;
    int target;
    int ok;

    SendMsg(slots[i].id, 0x1C00, &info);
    target = AssetFind(0xFFFFFFFF, o->def->asset24);
    if (target == -1) {
        fn_8000706C(0xC, 0);
        if (ActorPlayAnim(o->handle, 0xA1895D65, o->handle) == 0 &&
            ActorPlayAnim(o->handle, 0x72F817A1, o->handle) != 0) {
            SlipSlot* s = &slots[i];
            FontRelease(s->font18);
            FontRelease(s->font14);
            s->font18 = -1;
            s->font14 = -1;
        }
        ok = 0;
    } else {
        IVec3 angle;
        SlipMsgQuad query;
        SlipMsg411 joint;
        SlipMsgC07 move;
        IVec3 swapped;

        SendMsg(target, 0x410, &query);
        joint.joint = lbl_804D2C50;
        SendMsg(target, 0x411, &joint);
        fn_8009F190(&angle, joint.place);
        angle.z += 0x800;
        WrapAngle(&angle, &angle);
        VecSwapXY2(&swapped, &angle);
        move.pos = *(IVec3*)joint.pos;
        move.mode = 3;
        SendMsg(id, 0xC07, &move);
        a->unk1F0 = 0.0f;
        ActorPlayAnim(o->handle, 0xA1895D65, o->handle);
        a->flags50 &= ~0x4000000;
        ok = 1;
    }
    ActorGet(slots[i].id & 0xFFFFFF);
    if (ok != 0) {
        slots[i].state = (void*)fn_800EFD80;
    } else {
        slots[i].state = (void*)fn_800EFD64;
    }
}

// 0x800F0154 enters the 0x800EFF88 state.
extern "C" void fn_800F0154(SlipOwner* o, SlipSlot* slots, int i) {
    slots[i].state = (void*)fn_800EFF88;
}

extern "C" void fn_800F0320(void);
extern "C" int fn_800F0324(SlipOwner* o, int unused, SlipSlot* s);

// 0x800F016C slot state: start the focus loop and white out.
extern "C" void fn_800F016C(SlipOwner* o, SlipSlot* slots, int i) {
    SlipSlot* s = &slots[i];
    SlipActor* a = ActorGet(s->id & 0xFFFFFF);

    a->flags7B4 |= 0x400000;
    s->state = (void*)fn_800F0154;
    if (fn_802A1D04() == 0) {
        s->font14 = fn_8007EF48(-1, 0, "Focus Loop", 0x18, 0, 0, 0, 0, 0, 0);
        s->font18 = fn_8007EF48(-1, 0, "White Out", 0, 0, 0xC, 0xC, 0xC, (int)fn_800F0324, (int)s);
        if (s->font18 == -1) {
            s->state = (void*)fn_800F0154;
        } else {
            s->state = (void*)fn_800F0320;
        }
    } else {
        s->font14 = fn_8007EF48(a->unk248, 1, "Focus Loop", 0x18, 0, 0, 0, 0, 0, 0);
        s->font18 = fn_8007EF48(a->unk248, 1, "White Out", 0, 0, 0xC, 0xC, 0xC, (int)fn_800F0324, (int)s);
        if (s->font18 == -1) {
            s->state = (void*)fn_800F0154;
        } else {
            s->state = (void*)fn_800F0320;
        }
    }
}

// 0x800F0320
extern "C" void fn_800F0320(void) {
}

// 0x800F0324
extern "C" int fn_800F0324(SlipOwner* o, int unused, SlipSlot* s) {
    if (fn_802A1D04() == 0) {
        fn_8000706C(0xC, 1);
    }
    s->state = (void*)fn_800F0154;
    return 1;
}
