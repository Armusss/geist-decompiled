// u_80231550.cpp (0x80231550-0x802317E4): create/destroy of the extra-trail holder list and its
// BufferPtrArray template block.
// Split from the old 0x80231550-0x80234AD8 unit (2026-12-04). Evidence: the template block
// (0x802315C0 / 0x8023168C destructors, Commit/Append/GetAlignment and the two range loops at
// 0x802316F4-0x802317E4, include/game/bufarray.h) closes a file here; the next code repeats the block
// for its own list. The list is lbl_804D5440 (.sbss of u_80230504, whose functions insert/erase the
// ExtraHolder pointers), and nothing in between claims data, so this piece is most likely the tail of
// u_80230504's file (boundary move reported to the Lead, not applied). Own data: the two vtables
// 0x803BD9E8 (BufferArray<ExtraHolder*>) and 0x803BDA08 (BufferPtrArray<ExtraHolder>).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/bufarray.h"

struct ExtraHolder;

typedef BufferPtrArray<ExtraHolder> ExtraHolderList;

extern ExtraHolderList* lbl_804D5440;   // u_80230504's holder list

// Empties and deletes the holder list (called from AppMain).
void ShotArrayShutdown(void) {
    if (lbl_804D5440->Count() != 0) {
        lbl_804D5440->Erase((char*)lbl_804D5440->Begin(),
                            (lbl_804D5440->End() - lbl_804D5440->Begin()) * sizeof(ExtraHolder*));
    }
    delete lbl_804D5440;
    lbl_804D5440 = 0;
}

// 0x802315C0 is ExtraHolderList's deleting destructor, emitted here for the delete above.

// Creates the holder list (called from AppMain).
void ShotArrayInit(void) {
    lbl_804D5440 = new ExtraHolderList;
}
