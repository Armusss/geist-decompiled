#ifndef GAME_EMITTERTIMER_H
#define GAME_EMITTERTIMER_H

#include "game/bufarray.h"

// An emitter handle with its remaining time, and the growable array of them that the shell crab (u_8025ECF8.cpp)
// and the demon carrier (u_80294548.cpp) keep. Both type names are our own guesses. That it is ONE type of a
// shared header is proven: both files use the same two vtables (0x803C0060 / 0x803C0080, the array and the class
// derived from it), and the array's functions exist only once, at the end of u_8025ECF8 (the linker keeps the first
// copy of functions with the same mangled name).
struct EmitterTimer {
    int handle;
    int time;
};

class EmitterTimerList : public BufferArray<EmitterTimer> {
public:
    EmitterTimerList() {}
    virtual ~EmitterTimerList() {}
};

#endif
