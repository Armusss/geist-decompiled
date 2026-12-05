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
