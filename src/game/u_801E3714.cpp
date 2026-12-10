// u_801E3714.cpp (0x801E3714-0x801E47D0), split from the old u_801E241C range: a particle effect built on two
// Buffer-derived arrays (vtables 0x803B3AC0 / 0x803B3AE0) with its sbss state 0x804D5230-0x804D5240.
// Boundary evidence: own .sdata2 pool 0x804D8E00-0x804D8E60 (0.0f 0x804D8E34, double 0x804D8E28) between the Plant
// file's and the credits file's (0.0f 0x804D8E60); .rodata 0x80348F08-0x80348F18; .sdata 0x804D32A0-0x804D32A8.
// The four helpers fn_801E45C4..fn_801E4738 (called only from FearActor.cpp) use no data, so their file is not
// proven; they are kept here, the cut at 0x801E47D0 is the first function that touches the credits data.
// Names are descriptive guesses; unmatched against retail unless noted.

#include <dolphin/types.h>
#include "game/bufarray.h"

// The particle list: vtables 0x803B3AC0 (BufferArray<Particle*>) and 0x803B3AE0 (BufferPtrArray<Particle>).
struct Particle;   // name is a guess
typedef BufferPtrArray<Particle> WordList;

// Sizes the store exactly (the same reserve the array's copy constructor does).
static inline void ListResize(WordList* list, u32 bytes) {
    if (list->mOwned < bytes + list->GetSpan()) {
        fn_8028B5FC(list, bytes, 1);
    }
    list->mLength = bytes;
}

//@@801E3714
extern int lbl_804D32A4;

extern "C" void fn_801E3714(float t);
void fn_801E3714(float t) {
    lbl_804D32A4 = (int)(255.0f * t);
}
//@@end
// TODO (not drafted yet, 0x350 bytes at 0x801E3738)
// fn_801E3738
//@@801E3A88
int AssetFind(u32 table, u32 key);
extern "C" void fn_8000F874(int tex);
extern "C" int fn_8000FECC(int tex);
extern int lbl_804D32A0;
extern int lbl_804D5234;

extern "C" void fn_801E3A88(void);
void fn_801E3A88(void) {
    lbl_804D32A0 = AssetFind(0xF2E2BEB8, 0x748B5005);
    if (lbl_804D32A0 != -1) {
        fn_8000F874(lbl_804D32A0);
        lbl_804D5234 = fn_8000FECC(lbl_804D32A0);
    }
}
//@@end
//@@801E3AD4
extern WordList* lbl_804D5230;
extern int lbl_804D523C;

extern "C" void fn_801E3AD4(void);
void fn_801E3AD4(void) {
    while (lbl_804D5230->Count() != 0) {
        VFree(*(void**)lbl_804D5230->Begin());
        lbl_804D5230->Erase((char*)lbl_804D5230->Begin(), sizeof(u32));
    }
    lbl_804D523C = 0;
    delete lbl_804D5230;
}
//@@end
// TODO (not drafted yet, 0x78 bytes at 0x801E3B44)
// fn_801E3B44
// TODO (not drafted yet, 0x258 bytes at 0x801E3BBC)
// fn_801E3BBC
//@@801E3E14
extern "C" void fn_801E3E14(void);
void fn_801E3E14(void) {
    lbl_804D5230 = new WordList;
    ListResize(lbl_804D5230, 0);
    lbl_804D523C = 0;
}
//@@end
// TODO (not drafted yet, 0xB8 bytes at 0x801E3EA4)
// fn_801E3EA4
// TODO (not drafted yet, 0x510 bytes at 0x801E3F5C)
// fn_801E3F5C
// TODO (not drafted yet, 0x68 bytes at 0x801E446C)
// fn_801E446C
// 0x801E446C-0x801E45C4: BufferArray<Particle*>'s destructor, Commit, Append, GetAlignment and range loops
// (include/game/bufarray.h), instantiated at the end of the file.
// Preloads two textures of the Fear screen.
extern "C" void fn_801E45C4(void);
void fn_801E45C4(void) {
    AssetFind(0xF2E2BEB8, 0xC6E5603E);
    AssetFind(0xF2E2BEB8, 0x98909881);
}
//@@801E4608
// The fear object's two banks of 32 slot handles at +0x82C (FearActor.cpp calls these).
struct FearSlots {
    u8 pad00[0x82C];
    int slots[2][32];  // 0x82C
};

extern "C" void fn_801E4608(FearSlots* f);
void fn_801E4608(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}
//@@end
// 0x801E46A0 and 0x801E4738 are the same loop again (the three clear the same two banks of slots).
extern "C" void fn_801E46A0(FearSlots* f);
void fn_801E46A0(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}

extern "C" void fn_801E4738(FearSlots* f);
void fn_801E4738(FearSlots* f) {
    int i;
    int j;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 32; j++) {
            f->slots[i][j] = -1;
        }
    }
}
