#ifndef _DOLPHIN_AMC_AMCEXI2_H_
#define _DOLPHIN_AMC_AMCEXI2_H_

// Channel-2 EXI helpers (src/dolphin/amcExi2/AmcExi2.c) used by AmcExi2Comm.cpp. File and function names are guesses.
#include <dolphin/os.h>
#include <dolphin/exi.h>

#ifdef __cplusplus
extern "C" {
#endif

int fn_8031DE10(void* buf, s32 len, u32 type, EXICallback callback);
void fn_8031E054(void);
void fn_8031E1EC(int exi, int tc);
EXICallback fn_8031E22C(EXICallback exiCallback);
int fn_8031E298(u32 freq);
int fn_8031E318(void);
void fn_8031E3D0(void);
void fn_8031E410(void);

#ifdef __cplusplus
}
#endif

#endif
