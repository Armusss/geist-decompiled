// Corona.cpp (0x80234784-0x80235388): corona (light flare) sprites drawn through a second GX FIFO thread.
// Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-11-29, split from the old 0x80234AD8-0x8023824C unit):
//   own .rodata pool "Out of coronas\n", "Corona.cpp" (0x8034A030); own .sdata2 pool 0x804D98F0-0x804D9920;
//   own .data 0x803BDA78/0x803BDA8C, .bss 0x8049F460/0x804A0180, .sbss 0x804D5450-0x804D546C.
//   The next file (0x80235388) reads none of these and shares lbl_803BDAA0 with the player-state code.
// 2026-12-04 (Lead-approved): the file starts at 0x80234784, not 0x80234AD8. The async draw helpers
//   0x80234784-0x80234AD8 (formerly u_80234784) work only on Corona's .bss (0x8049F460, 0x804A0180) and
//   .sbss (0x804D5450-0x804D5468, 0x804D545C used only by them), and their .sdata2 0x804D98E0-0x804D98F0 sits
//   just before Corona's own pool.

#include <dolphin/types.h>


extern int gGfxDisabled;        // 0x804D4084


extern int gAsyncThread;        // 0x804D5450
extern int gAsyncActive;        // 0x804D545C
extern int gAsyncDone;          // 0x804D5460
extern int gAsyncRequest;       // 0x804D5464
extern int gAsyncBusy;          // 0x804D5468
extern float gAsyncTimeout;     // 0x804D98E0
extern char gAsyncThreadObj[];  // 0x804A0180
extern "C" {
int OSGetTick(void);
void GXSetCurrentGXThread(void);
void OSYieldThread(void);
void OSResumeThread(void* t);
}

// Waits for the async draw thread to finish; returns the elapsed ticks (1 on timeout).
int AsyncDrawWait(void) {
    int start;
    int r;
    if (gAsyncThread == 0 || gAsyncActive == 0 || gGfxDisabled != 0) {
        r = 0;
    } else {
        float timeout = gAsyncTimeout;
        start = OSGetTick();
        while (gAsyncDone == 0) {
            int now = OSGetTick();
            if (timeout < (float)((u32)(now - start) / (*(u32*)0x800000F8 / 4000))) {
                GXSetCurrentGXThread();
                r = 1;
                gAsyncActive = 0;
                return r;
            }
            OSYieldThread();
        }
        GXSetCurrentGXThread();
        gAsyncActive = 0;
        r = OSGetTick() - start;
    }
    return r;
}

// Kicks the async draw thread.
void AsyncDrawKick(void) {
    if (gAsyncThread != 0 && gAsyncActive != 0 && gGfxDisabled == 0) {
        if (gAsyncBusy != 0) {
            OSResumeThread(gAsyncThreadObj);
        } else {
            gAsyncRequest = 1;
        }
    }
}

struct GfxSnapshot {
    float view[12];         // 0x804A0060
    float proj[2];          // 0x804A0090: fov scales (filled from +0x34 / +0x40 of the camera)
    float aspect;           // 0x804A0094
};

struct DrawJob {
    int valid;              // 0x00
    int data[11];           // 0x04
};

extern DrawJob gDrawJobs[0x40];     // 0x8049F460
extern u32 gAsyncSnapView[12];      // 0x804A0060
extern float gAsyncFovA;            // 0x804A0090
extern float gAsyncFovB;            // 0x804A0094
extern u8 gAsyncProj[0x1C];         // 0x804A009C
extern u8 gAsyncView[0x18];         // 0x804A00B8
extern u8 gAsyncMisc[0x18];         // 0x804A00D0
extern void* gAsyncFifo;            // 0x804D5458
extern "C" {
u32* fn_800C5DD8(void);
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

// Starts an async draw pass: snapshots the camera and replays the queued draw jobs.
extern "C" void fn_80234900(void) {
    DrawJob* j = gDrawJobs;
    int i;
    void* rd;
    void* wr;
    if (gAsyncThread == 0 || gGfxDisabled != 0) {
        return;
    }
    gAsyncActive = 0;
    for (i = 0x40; i != 0; i--, j++) {
        if (j->valid != 0) {
            u32* cam;
            gAsyncDone = 0;
            gAsyncBusy = 0;
            gAsyncRequest = 0;
            gAsyncActive = 1;
            cam = fn_800C5DD8();
            for (i = 0; i < 12; i++) {
                gAsyncSnapView[i] = cam[i];
            }
            gAsyncFovB = ((float*)cam)[0x10];
            gAsyncFovA = ((float*)cam)[0xD];
            fn_80008D7C();
            GXFlush();
            gAsyncFifo = GXGetGPFifo();
            GXGetFifoPtrs(gAsyncFifo, &rd, &wr);
            if (rd == wr) {
                fn_80008D7C();
                fn_80009E44(0, 1);
                fn_80009398(gAsyncFovA, 2);
                fn_80009398(gAsyncFovB, 3);
                fn_800098B8(gAsyncSnapView);
                fn_800092CC();
                GXGetProjectionv(gAsyncProj);
                GXGetViewportv(gAsyncView);
                fn_80008C78(gAsyncMisc);
                for (i = 0; i < 0x40; i++) {
                    if (gDrawJobs[i].valid != 0) {
                        fn_80235114(&gDrawJobs[i]);
                    }
                }
                fn_80008D7C();
                gAsyncActive = 0;
                return;
            }
            GXSetBreakPtCallback((void*)fn_80234F88);
            GXEnableBreakPt(wr);
            return;
        }
    }
}
