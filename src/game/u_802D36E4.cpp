// u_802D36E4.cpp (0x802D36E4-0x802D439C): a character behaviour with a small state machine; the same layout
// as ThermoBeh.cpp (check function, three state updates/exits/enters, msg, update, destroy, init).
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from u_802CED5C): own .sdata2 pool 0x804DB0E0-0x804DB0F8 (unsigned->float
// double + 0.0f, ThermoBeh's pool shape; the 0.0f duplicates 0x804DB0C4); state table lbl_803C5408 (0x60 bytes,
// as ThermoBeh's) points only at 0x802D38AC-0x802D3A10 and is read only by functions in this range; the
// check function 0x802D36E4 is a twin of ThermoCheck and is called only by the three state updates here.

#include <dolphin/types.h>
