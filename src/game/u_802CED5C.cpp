// u_802CED5C.cpp (0x802CED5C-0x802D1D7C). Names are descriptive guesses; the code is matched against the
// retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x802CED5C-0x802D439C unit, which held seven files):
//   own .rodata pool 0x8034C118 (the sActionNames header strings, "Blur", "finalboss_ringhit"); own .sdata2
//   pool 0x804DB010-0x804DB070. It ends with the weak ScreenEffectBuffer template methods (vtable
//   lbl_803C52E8, 0x802D1C24-0x802D1D7C); fn_802D1D7C reads lbl_804D3CD4 with the next file's handler.

#include "game/types.h"
#include "game/string.h"

typedef unsigned long u32;
typedef unsigned char u8;

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

int SendMsg(int to, int msg, void* data);
void* FxFind(const char* name);
int FxStart(void* fx, int a, int b);

struct HitSource {
    Placement place;                           // 0x00
    char pad30[8];
    unsigned long handle;                      // 0x38
};

struct Hitter {
    Placement place;                           // 0x00
    char pad30[0x50];
    int unk80;                                 // 0x80
    float unk84;                               // 0x84
    int unk88;                                 // 0x88
    char pad8C[0x10];
    float unk9C;                               // 0x9C
};

struct Msg400Reply {
    int unk0;
    int state;
    char pad8[0x18];
};

struct HitMsg407 {
    HitSource* target;                         // 0x00
    Hitter* source;                            // 0x04
    int unk8;                                  // 0x08
    float f0C;                                 // 0x0C
    int unk10;                                 // 0x10
    int unk14;                                 // 0x14
    IVec3 srcPos;                              // 0x18
    IVec3 delta0;                              // 0x24
    IVec3 delta1;                              // 0x30
    int unk3C, unk40, unk44, unk48;            // 0x3C
    float unk4C;                               // 0x4C
    char pad50[8];
    int unk58;                                 // 0x58
};

int fn_802CF860(HitSource* p, Hitter* source) {
    HitSource* target = p;
    Msg400Reply reply;
    HitMsg407 msg;
    if (target == 0) {
        return 0;
    }
    if (SendMsg(target->handle, 0x400, &reply) == 0 || reply.state == source->unk88 || (int)(target->handle >> 24) == 1) {
        return 0;
    }
    msg.source = source;
    msg.unk8 = source->unk88;
    msg.unk14 = source->unk80;
    msg.f0C = source->unk84;
    msg.unk4C = 1.0f;
    msg.delta1.x = target->place.pos.x - source->place.pos.x;
    msg.delta1.y = target->place.pos.y - source->place.pos.y;
    msg.delta1.z = target->place.pos.z - source->place.pos.z;
    msg.delta0 = msg.delta1;
    msg.srcPos.x = source->place.pos.x;
    msg.srcPos.y = source->place.pos.y;
    msg.srcPos.z = source->place.pos.z;
    msg.unk3C = msg.unk40 = msg.unk44 = msg.unk48 = 0;
    msg.target = target;
    msg.unk58 = 0;
    if ((int)(target->handle >> 24) == 2 && source->unk9C > 1.1920929e-07f) {
        FxStart(FxFind("finalboss_ringhit"), 0, 0);
    }
    SendMsg(target->handle, 0x407, &msg);
    return 1;
}

#include "game/msg.h"

void DeferAdd(int layer, Vec3* pos, void (*fn)(void*), void* arg);
int fn_802CFEA4(void* data);
extern Buffer* lbl_804D57E0;
void fn_802D02EC(void* arg);

// The object the 0x9/0x400/0x41D handler below works on.
struct RingObj {
    Placement place;                           // 0x00
    char pad30[8];
    unsigned long handle;                      // 0x38
    char pad3C[0x10];
    unsigned long flags4C;                     // 0x4C
    char pad50[0x18];
    float f68;                                 // 0x68
    float f6C;                                 // 0x6C
    float f70;                                 // 0x70
    float f74;                                 // 0x74
    char pad78[4];
    float f7C;                                 // 0x7C
    int i80;                                   // 0x80
    float f84;                                 // 0x84
    char pad88[8];
    unsigned long flags90;                     // 0x90
    char pad94[0x2C];
    float fC0;                                 // 0xC0
    float fC4;                                 // 0xC4
};

int fn_802CF9AC(int id, int msg, void* data) {
    Msg400* q0 = (Msg400*)data;
    RingObj* o0;
    q0->actor = 0;
    if (lbl_804D57E0 != 0) {
        RingObj* e;
        char* begin = lbl_804D57E0->mUnk0C;
        char* p = begin;
        for (; p != begin + lbl_804D57E0->mLength; p += 4) {
            e = *(RingObj**)p;
            if ((int)(e->handle & 0xFFFFFF) == id) {
                q0->actor = (Actor*)e;
                break;
            }
        }
    }
    o0 = (RingObj*)q0->actor;
    if (o0 == 0) {
        return 0;
    }
    switch (msg) {
    case 0x400: {
        Msg400* q = (Msg400*)data;
        RingObj* o = o0;
        if ((o->flags90 & 1) && o->fC4 < 0.0f) {
            q->state = 1;
        } else {
            q->state = 0;
        }
        q->f10 = 1.0f;
        q->f14 = 1.0f;
        q->flags = 0;
        q->unk1C = 0;
        return 1;
    }
    case 9: {
        RingObj* o = o0;
        Vec3 pos;
        pos.x = (float)o->place.pos.x;
        pos.y = (float)o->place.pos.y;
        pos.z = (float)o->place.pos.z;
        DeferAdd(4, &pos, fn_802D02EC, o);
        return 1;
    }
    case 0x41D: {
        Msg41D* m = (Msg41D*)data;
        RingObj* o = o0;
        switch (m->cmd) {
        case 0xCD52CF56:
            if (m->arg != 0) {
                o->flags4C |= 0x20000;
            } else {
                o->flags4C &= ~0x20000;
            }
            return 1;
        case 0x170B68B4:
            if (m->arg != 0) {
                o->flags90 |= 1;
            } else {
                o->fC4 = 1000.0f;
            }
            return 1;
        case 0x1FF464:
            if (m->arg != 0) {
                if (o->flags90 & 2) {
                    o->flags90 &= ~2;
                    o->fC0 = 1.0f;
                } else {
                    o->flags90 &= ~1;
                    o->f68 = o->f7C;
                    o->f6C = 3.0f * o->f68;
                    o->f74 = (o->f6C - o->f68) / o->f70;
                    o->f84 = 0.0f;
                    o->i80 = 0;
                }
            }
            return 1;
        default:
            return 0;
        }
    }
    case 1:
        return fn_802CFEA4(data);
    default:
        return 0;
    }
}

int fn_802CFC54(int msg, void* data) {
    switch (msg) {
    case 0x400: {
        Msg400* q = (Msg400*)data;
        RingObj* o = (RingObj*)q->actor;
        if ((o->flags90 & 1) && o->fC4 < 0.0f) {
            q->state = 1;
        } else {
            q->state = 0;
        }
        q->f10 = 1.0f;
        q->f14 = 1.0f;
        q->flags = 0;
        q->unk1C = 0;
        return 1;
    }
    case 9: {
        RingObj* o = (RingObj*)((Msg400*)data)->actor;
        Vec3 pos;
        pos.x = (float)o->place.pos.x;
        pos.y = (float)o->place.pos.y;
        pos.z = (float)o->place.pos.z;
        DeferAdd(4, &pos, fn_802D02EC, o);
        return 1;
    }
    case 0x41D: {
        Msg41D* m = (Msg41D*)data;
        RingObj* o = (RingObj*)m->actor;
        switch (m->cmd) {
        case 0xCD52CF56:
            if (m->arg != 0) {
                o->flags4C |= 0x20000;
            } else {
                o->flags4C &= ~0x20000;
            }
            return 1;
        case 0x170B68B4:
            if (m->arg != 0) {
                o->flags90 |= 1;
            } else {
                o->fC4 = 1000.0f;
            }
            return 1;
        case 0x1FF464:
            if (m->arg != 0) {
                if (o->flags90 & 2) {
                    o->flags90 &= ~2;
                    o->fC0 = 1.0f;
                } else {
                    o->flags90 &= ~1;
                    o->f68 = o->f7C;
                    o->f6C = 3.0f * o->f68;
                    o->f74 = (o->f6C - o->f68) / o->f70;
                    o->f84 = 0.0f;
                    o->i80 = 0;
                }
            }
            return 1;
        default:
            return 0;
        }
    }
    case 1:
        return fn_802CFEA4(data);
    default:
        return 0;
    }
}

// The weak list-class helpers (4-byte pointer elements) emitted after the file's own functions.
class ActionListBase : public Buffer {
public:
    virtual ~ActionListBase();
};

ActionListBase::~ActionListBase() {
    Free();
}

void ActionListArrayClear(void* begin, void* end);
void ActionListArrayNop(void* begin, void* end);

void ActionListArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    ActionListArrayClear(begin, (u8*)begin + (size & ~3u));
}

void ActionListArrayDestruct(void* self, void* begin, u32 size) {
    u32 start = (u32)begin;
    ActionListArrayNop((void*)start, (void*)(start + (size & ~3u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)begin, size);
}

int ActionListElementSize(void) {
    return 4;
}

void ActionListArrayClear(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}

void ActionListArrayNop(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}
