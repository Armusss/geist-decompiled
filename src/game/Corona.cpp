// Corona.cpp (0x80234784-0x80235388): corona (light flare) sprites drawn through a second GX FIFO thread.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x80234AD8-0x8023824C unit):
//   own .rodata pool "Out of coronas\n", "Corona.cpp" (0x8034A030); own .sdata2 pool 0x804D98F0-0x804D9920;
//   own .data 0x803BDA78/0x803BDA8C, .bss 0x8049F460/0x804A0180, .sbss 0x804D5450-0x804D546C.
//   The next file (0x80235388) reads none of these and shares gHostStateTable with the player-state code.
// 2026-12-04 (Lead-approved): the file starts at 0x80234784, not 0x80234AD8. The async draw helpers
//   0x80234784-0x80234AD8 (formerly u_80234784) work only on Corona's .bss (0x8049F460, 0x804A0180) and
//   .sbss (0x804D5450-0x804D5468, 0x804D545C used only by them), and their .sdata2 0x804D98E0-0x804D98F0 sits
//   just before Corona's own pool.

#include <dolphin/types.h>
#include "game/types.h"


extern int lbl_804D4084;        // gGfxDisabled


extern int lbl_804D5450;        // gAsyncThread: (set once at init: whether the async pass is available)
extern int lbl_804D545C;        // gAsyncActive
extern int lbl_804D5460;          // gAsyncDone
extern int lbl_804D5464;       // gAsyncRequest
extern int lbl_804D5468;          // gAsyncBusy
extern char lbl_804A0180[];  // gAsyncThreadObj
extern "C" {
int OSGetTick(void);
void GXSetCurrentGXThread(void);
void OSYieldThread(void);
void OSResumeThread(void* t);
}

// Waits for the async draw thread to finish (at most 100 ms); returns the elapsed ticks (1 on timeout).
int AsyncDrawWait(void) {
    if (lbl_804D5450 != 0 && lbl_804D545C != 0 && lbl_804D4084 == 0) {
        u32 start = OSGetTick();
        while (lbl_804D5460 == 0) {
            if ((float)((OSGetTick() - start) / ((*(u32*)0x800000F8 / 4) / 1000)) > 100.0f) {
                GXSetCurrentGXThread();
                lbl_804D545C = 0;
                return 1;
            }
            OSYieldThread();
        }
        GXSetCurrentGXThread();
        lbl_804D545C = 0;
        return OSGetTick() - start;
    }
    return 0;
}

// Kicks the async draw thread.
void AsyncDrawKick(void) {
    if (lbl_804D5450 != 0 && lbl_804D545C != 0 && lbl_804D4084 == 0) {
        if (lbl_804D5468 != 0) {
            OSResumeThread(lbl_804A0180);
        } else {
            lbl_804D5464 = 1;
        }
    }
}

// One queued corona (0x30 bytes).
struct DrawJob {
    int valid;              // 0x00: slot in use
    int active;             // 0x04: still being drawn
    float pos[3];           // 0x08
    int texture;            // 0x14: -2 when free
    float fade;             // 0x18
    u8 state[0x14];         // 0x1C: render state saved with fn_80008AD8
};

// The camera the async pass snapshots (only the fields read here).
struct AsyncCamera {
    Mtx34 view;             // 0x00
    float pad30;            // 0x30
    float fovA;             // 0x34
    float pad38[2];         // 0x38
    float fovB;             // 0x40
};

struct CoronaSnap {
    Mtx34 view;             // 0x00
    float fovA;             // 0x30
    float fovB;             // 0x34
};

// The corona draw state (.bss 0x8049F460, 0xD20 bytes).
struct CoronaState {
    DrawJob jobs[0x40];     // 0x000
    CoronaSnap snap;        // 0xC00: camera snapshot
    u8 pad38[4];            // 0xC38
    u8 proj[0x1C];          // 0xC3C
    u8 viewport[0x18];      // 0xC58
    u8 misc[0x30];          // 0xC70
    u8 fifo[0x80];          // 0xCA0: GXFifoObj the async pass renders through
    u8 thread[0x320];       // 0xD20: OSThread (0x318 bytes) plus padding
    u8 stack[0x2000];       // 0x1040
};

extern CoronaState lbl_8049F460;
extern void* lbl_804D5458;            // gAsyncFifo
extern "C" {
void* MemAlloc(int size, const char* file, int line);
void GXSetCPUFifo(void* fifo);
void GXSetGPFifo(void* fifo);
void GXInitFifoBase(void* fifo, void* base, u32 size);
void GXInitFifoPtrs(void* fifo, void* read, void* write);
void GXDisableBreakPt(void);
void GXGetGPStatus(u8* overhi, u8* underlow, u8* readIdle, u8* cmdIdle, u8* brkpt);
void OSSuspendThread(void* t);
int OSCreateThread(void* thread, void* (*func)(void*), void* param, void* stack, u32 stackSize, int priority, u16 attr);
void GXProject(float x, float y, float z, void* mtx, void* proj, void* viewport, float* sx, float* sy, float* sz);
void GXPeekZ(u16 x, u16 y, u32* z);
void GXSetZMode(int compareEnable, int func, int updateEnable);
void fn_80008AD8(void* state);
void fn_8000895C(void* state);
void fn_8000FF7C(void);
float fn_800A1418(float deg);
int fn_80142E94(void);
AsyncCamera* fn_800C5DD8(void);
void fn_80008D7C(void);
void GXFlush(void);
void* GXGetGPFifo(void);
void GXGetFifoPtrs(void* fifo, void** read, void** write);
void fn_80009E44(int a, int b);
void fn_80009398(float f, int n);
void fn_800098B8(void* m);
void fn_800092CC(void);
void GXGetProjectionv(void* p);
void GXGetViewportv(void* v);
void fn_80008C78(void* p);
void fn_80235114(DrawJob* j);
void GXSetBreakPtCallback(void* cb);
void GXEnableBreakPt(void* p);
void fn_80234F88(void);
}
void ScreenPrintf(const char* fmt, ...);
void Draw3DBeginPoint(int texture, void* arg, float size);
void DrawPoint(float* pos, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void DrawDisablePointOffsets(void);
extern void* lbl_804D5454;      // gAsyncFifoBuf
extern int lbl_803BDA78[5];
extern int lbl_803BDA8C[5];

// Starts an async draw pass: snapshots the camera and replays the queued draw jobs.
extern "C" void fn_80234900(void) {
    CoronaState* s = &lbl_8049F460;
    DrawJob* j;
    int n;
    if (lbl_804D5450 != 0 && lbl_804D4084 == 0) {
        lbl_804D545C = 0;
        for (n = 0, j = s->jobs; n < 0x40; n++, j++) {
            if (j->valid != 0) {
                AsyncCamera* cam;
                void* rd;
                void* wr;
                lbl_804D5460 = 0;
                lbl_804D5468 = 0;
                lbl_804D5464 = 0;
                lbl_804D545C = 1;
                cam = fn_800C5DD8();
                CoronaSnap* snap = &s->snap;
                snap->view = cam->view;
                snap->fovB = cam->fovB;
                snap->fovA = cam->fovA;
                fn_80008D7C();
                GXFlush();
                lbl_804D5458 = GXGetGPFifo();
                GXGetFifoPtrs(lbl_804D5458, &rd, &wr);
                if ((int)rd == (int)wr) {
                    DrawJob* p;
                    int i;
                    fn_80008D7C();
                    fn_80009E44(0, 1);
                    fn_80009398(snap->fovA, 2);
                    fn_80009398(snap->fovB, 3);
                    fn_800098B8(&snap->view);
                    fn_800092CC();
                    GXGetProjectionv(s->proj);
                    GXGetViewportv(s->viewport);
                    fn_80008C78(s->misc);
                    for (i = 0, p = s->jobs; i < 0x40; i++, p++) {
                        if (p->valid != 0) {
                            fn_80235114(p);
                        }
                    }
                    fn_80008D7C();
                    lbl_804D545C = 0;
                    return;
                }
                GXSetBreakPtCallback((void*)fn_80234F88);
                GXEnableBreakPt(wr);
                return;
            }
        }
    }
}

// Frees every corona slot.
extern "C" void fn_80234AD8(void) {
    for (int i = 0; i < 0x40; i++) {
        DrawJob* j = &lbl_8049F460.jobs[i];
        j->valid = 0;
        j->active = 0;
        j->fade = 0.0f;
        j->pos[0] = 0.0f;
        j->pos[1] = 0.0f;
        j->pos[2] = 0.0f;
        j->texture = -2;
    }
}

// Adds a corona at pos (reuses the slot already holding that position, else the first free one).
extern "C" void fn_80234BE0(float* pos, int texture) {
    if (lbl_804D5450 != 0 && lbl_804D4084 == 0) {
        DrawJob* free = 0;
        for (int i = 0; i < 0x40; i++) {
            DrawJob* j = &lbl_8049F460.jobs[i];
            if (j->valid == 0) {
                if (free == 0) {
                    free = j;
                }
            } else {
                float dx = pos[0] - j->pos[0];
                float dy = pos[1] - j->pos[1];
                float dz = pos[2] - j->pos[2];
                float az = __fabsf(dz);
                float ay = __fabsf(dy);
                float ax = __fabsf(dx);
                if ((ax > 1.1920929e-07f) + (ay > 1.1920929e-07f) + (az > 1.1920929e-07f) == 0) {
                    j->active = 1;
                    fn_80008AD8(j->state);
                    return;
                }
            }
        }
        if (free != 0) {
            free->valid = 1;
            free->active = 1;
            free->pos[0] = pos[0];
            free->pos[1] = pos[1];
            free->pos[2] = pos[2];
            free->texture = texture;
            fn_80008AD8(free->state);
        } else {
            ScreenPrintf("Out of coronas\n");
        }
    }
}

// Clears the corona slots and records whether the async pass is available.
extern "C" void fn_80234DAC(void) {
    fn_80234AD8();
    lbl_804D5450 = (fn_80142E94() == 3) ? 1 : 0;
}

extern "C" void* fn_80234FC8(void* arg);

// Creates the async draw thread and its private GX FIFO.
extern "C" void fn_80234EE0(void) {
    CoronaState* s = &lbl_8049F460;
    void* gpFifo;
    GXFlush();
    gpFifo = GXGetGPFifo();
    lbl_804D5454 = MemAlloc(0x10000, "Corona.cpp", 0x119);
    GXInitFifoBase(s->fifo, lbl_804D5454, 0x10000);
    GXSetCPUFifo(gpFifo);
    GXSetGPFifo(gpFifo);
    OSCreateThread(s->thread, fn_80234FC8, 0, s->stack + 0x2000, 0x2000, 1, 1);
}

// GX breakpoint callback: wakes the async thread, or flags that the break was reached first.
extern "C" void fn_80234F88(void) {
    if (lbl_804D5464 != 0) {
        OSResumeThread(lbl_804A0180);
    } else {
        lbl_804D5468 = 1;
    }
}

// Async draw thread: replays the queued coronas through its own FIFO, then suspends until kicked again.
extern "C" void* fn_80234FC8(void* arg) {
    CoronaState* s = &lbl_8049F460;
    CoronaSnap* snap = &s->snap;
    DrawJob* j;
    int i;
    void* rd;
    void* wr;
    u8 overhi, underlow, readIdle, cmdIdle, brkpt;
    for (;;) {
        GXSetCurrentGXThread();
        GXFlush();
        GXGetFifoPtrs(lbl_804D5458, &rd, &wr);
        GXSetCPUFifo(s->fifo);
        GXSetGPFifo(s->fifo);
        GXInitFifoPtrs(lbl_804D5458, rd, wr);
        GXDisableBreakPt();
        fn_80008D7C();
        fn_80009E44(0, 1);
        fn_80009398(snap->fovA, 2);
        fn_80009398(snap->fovB, 3);
        fn_800098B8(snap);
        fn_800092CC();
        GXGetProjectionv(s->proj);
        GXGetViewportv(s->viewport);
        fn_80008C78(s->misc);
        for (i = 0, j = s->jobs; i < 0x40; i++, j++) {
            if (j->valid != 0) {
                fn_80235114(j);
            }
        }
        fn_80008D7C();
        GXFlush();
        do {
            GXGetGPStatus(&overhi, &underlow, &readIdle, &cmdIdle, &brkpt);
        } while (readIdle == 0);
        GXGetFifoPtrs(s->fifo, &rd, &wr);
        GXSetCPUFifo(lbl_804D5458);
        GXSetGPFifo(lbl_804D5458);
        GXInitFifoPtrs(s->fifo, rd, wr);
        lbl_804D5460 = 1;
        OSSuspendThread(s->thread);
    }
}

inline float Clamp(float x, float lo, float hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// Draws one corona: fades it by whether its screen position is in front of the depth buffer, then retires it.
extern "C" void fn_80235114(DrawJob* j) {
    CoronaState* s = &lbl_8049F460;
    float sx, sy, sz;
    int px, py;
    u32 depth;
    int visible = 0;
    float fade;
    float alpha;
    GXProject(j->pos[0], j->pos[1], j->pos[2], s->misc, s->proj, s->viewport, &sx, &sy, &sz);
    if (j->active != 0 && sx >= 0.0f && sx < 640.0f && sy >= 0.0f && sy < 480.0f) {
        px = (int)sx;
        py = (int)sy;
        for (int i = 0; i < 5; i++) {
            int x = px + lbl_803BDA78[i];
            int y = py + lbl_803BDA8C[i];
            if (x >= 0 && x < 640 && y >= 0 && y < 480) {
                GXPeekZ(x, y, &depth);
                if ((int)(16777215.0f * sz) <= depth) {
                    visible = 1;
                    break;
                }
            }
        }
    }
    fade = j->fade;
    fade += visible ? 0.15f : -fade;
    fade = Clamp(fade, 0.0f, 1.0f);
    j->fade = fade;
    alpha = 1.0f - (0.5f * fn_800A1418(180.0f * fade) + 0.5f);
    if (alpha > 1.1920929e-07f) {
        fn_8000FF7C();
        fn_8000895C(j->state);
        Draw3DBeginPoint(j->texture, 0, 42.5f);
        GXSetZMode(0, 7, 0);
        DrawPoint(j->pos, 255, 255, 255, (u8)(int)(255.0f * alpha));
        DrawDisablePointOffsets();
    }
    if (fade > 1.1920929e-07f) {
        j->active = 0;
    } else {
        j->valid = 0;
        j->active = 0;
        j->fade = 0.0f;
        j->pos[0] = 0.0f;
        j->pos[1] = 0.0f;
        j->pos[2] = 0.0f;
        j->texture = -2;
    }
}
