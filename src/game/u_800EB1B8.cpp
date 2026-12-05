// u_800EB1B8.cpp (0x800EB1B8-0x800EBBB8): effect type registry. Only the tail is drafted so far: the weak
// pointer-array helpers of the registry's list class (4-byte elements), emitted after the file's own functions.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
typedef unsigned long u32;
typedef unsigned char u8;
#include "game/string.h"

// TODO (not drafted yet, 0x64 bytes at 0x800EB1B8)
// TODO (not drafted yet, 0x528 bytes at 0x800EB21C)
// TODO (not drafted yet, 0x88 bytes at 0x800EB744)
// TODO (not drafted yet, 0x294 bytes at 0x800EB834)

class EffectTypeListBase : public Buffer {
public:
    virtual ~EffectTypeListBase();
};

EffectTypeListBase::~EffectTypeListBase() {
    Free();
}

void EffectTypeArrayClear(void* begin, void* end);
void EffectTypeArrayNop(void* begin, void* end);

void EffectTypeArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    EffectTypeArrayClear(begin, (u8*)begin + (size & ~3u));
}

void EffectTypeArrayDestruct(void* self, void* begin, u32 size) {
    u32 start = (u32)begin;
    EffectTypeArrayNop((void*)start, (void*)(start + (size & ~3u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)begin, size);
}

int EffectTypeElementSize(void) {
    return 4;
}

void EffectTypeArrayClear(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}

void EffectTypeArrayNop(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}
