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
