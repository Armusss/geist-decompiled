// VMBase.c: the page-table half of the ARAM-backed virtual memory (hash page table, DSI/ISI fault handlers).
// No reference source in refs/: written from the retail code. The file name and every function and variable name
// are guesses (the Dolphin SDK ships a "VM" library with VMBase.c/VMMapping.c, but this is not it verbatim):
// this layer builds a 64 KB PowerPC hash page table (SDR1), maps 4 KB ARAM pages into the window
// 0x7E000000-0x80000000 on demand, and calls a user callback from the DSI/ISI handlers on a page fault.
// The game-side bookkeeping lives in game/VM.c and game/u_8028703C.cpp.
// Evidence for the compiler/flags: GC/1.3.2 prologue order (stwu first) with the SDK flag set (5 saved registers use
// _savegpr_27, so no -use_lmw_stmw), callees always defined after their callers (source order = text order), so
// nothing is inlined and no pragma is needed.
#include <dolphin.h>
#include <dolphin/os.h>

typedef struct PTE {
    u32 w0;  // bit 0: valid; low 6 bits: abbreviated page index
    u32 w1;  // RPN | R (0x100) | C (0x80)
} PTE;

// icbi has no CW intrinsic (retail: li r0,0 / icbi rA,r0 after isync), same inline asm form as dolphin_trk.c's __dcbfASM.
static inline void __icbi(register void* addr, register int offset) {
    asm { isync; icbi addr, offset }
}

// prototypes
void VMSetCallback(void (*callback)(u32 ea));
void VMAllocHashTable(void);
void VMAllocPageFlags(void);
void VMAllocPageEAs(void);
void VMClearHashTable(void);
void VMClearPageFlags(void);
void VMClearPageEAs(void);
void VMInvalidateTLB(void);
void VMEnableHashTable(void);
void VMInstallHandlers(void);
void VMDSIStub(void);
void VMDSISlot(void);
void VMDSIBack(void);
void VMDSIHandler(OSContext* context, u32 dar);
void VMISIStub(void);
void VMISISlot(void);
void VMISIBack(void);
void VMISIHandler(OSContext* context);
void VMDSICommon(void);
void VMISICommon(void);
void VMSwitchSDRPhys(void);
void VMSwitchSDRDone(void);
asm void VMSwitchSDR1(void);
void VMInvalidateEA(u32 ea);
void VMSetPageEA(u32 index, u32 ea);
void VMSetPageFlag(u32 index, int flag);
PTE* VMGetPTE(u32 ea);
u32 VMGetPTEAddr(PTE* pte);

// Declared in reverse address order: CW lays .sbss out last-declared first (retail: hash table at 0x804D5E60).
static u32 sSavedSDR1;
static u32 sSavedSR7;
static int sInitialized;
static void (*sFaultCallback)(u32 ea);
static u8* sPageFlags;
static u32* sPageEAs;
static PTE* sHashTable;

void VMInit(void (*callback)(u32 ea)) {
    BOOL level;
    u32 room;

    if (sInitialized == 0) {
        level = OSDisableInterrupts();
        sInitialized = 1;
        VMSetCallback(callback);
        room = 0x10000 - (u16)(u32)OSGetArenaLo();
        if (room >= 0x5000) {
            VMAllocPageFlags();
            VMAllocPageEAs();
            VMAllocHashTable();
        } else if (room >= 0x4000) {
            VMAllocPageEAs();
            VMAllocHashTable();
            VMAllocPageFlags();
        } else if (room >= 0x1000) {
            VMAllocPageFlags();
            VMAllocHashTable();
            VMAllocPageEAs();
        } else {
            VMAllocHashTable();
            VMAllocPageFlags();
            VMAllocPageEAs();
        }
        VMInstallHandlers();
        VMEnableHashTable();
        VMInvalidateTLB();
        OSRestoreInterrupts(level);
    }
}

void VMMapPage(u32 ea, u32 phys, u32 index) {
    PTE* pte = VMGetPTE(ea);
    BOOL level = OSDisableInterrupts();

    pte->w0 = 0x80000000 | ((ea >> 22) & 0x3F);
    pte->w1 = phys & 0x0FFFF000;
    DCStoreRange(pte, 8);
    VMInvalidateEA(ea);
    VMSetPageEA(index, ea);
    OSRestoreInterrupts(level);
}

void VMUnmapPage(u32 ea, u32 index) {
    BOOL level = OSDisableInterrupts();
    PTE* pte = VMGetPTE(ea);

    pte->w0 = 0;
    pte->w1 = 0;
    DCStoreRange(pte, 8);
    VMInvalidateEA(ea);
    VMSetPageEA(index, 0);
    VMSetPageFlag(index, 0);
    OSRestoreInterrupts(level);
}

u32 VMIsMapped(u32 ea) {
    return VMGetPTE(ea)->w0 >> 31;
}

u32 VMIsReferenced(u32 ea) {
    return (VMGetPTE(ea)->w1 >> 8) & 1;
}

u32 VMIsChanged(u32 ea) {
    return (VMGetPTE(ea)->w1 >> 7) & 1;
}

void VMSetChanged(u32 ea, int flag) {
    BOOL level = OSDisableInterrupts();
    PTE* pte = VMGetPTE(ea);

    if (flag) {
        pte->w1 |= 0x80;
    } else {
        pte->w1 &= ~0x80;
    }
    DCStoreRange(&pte->w1, 4);
    VMInvalidateEA(ea);
    OSRestoreInterrupts(level);
}

void VMSetReferenced(u32 ea, int flag) {
    BOOL level = OSDisableInterrupts();
    PTE* pte = VMGetPTE(ea);

    if (flag) {
        pte->w1 |= 0x100;
    } else {
        pte->w1 &= ~0x100;
    }
    DCStoreRange(&pte->w1, 4);
    VMInvalidateEA(ea);
    OSRestoreInterrupts(level);
}

// tlbie cannot be written in C: one asm function.
asm void VMInvalidateEA(register u32 ea) {
    nofralloc
    rlwinm r0, ea, 0, 14, 19
    tlbsync
    tlbie r0
    blr
}

void* VMGetPhysAddr(u32 ea) {
    return (void*)((VMGetPTE(ea)->w1 & 0x0FFFF000) + 0x80000000);
}

u32 VMGetPageEA(u32 index) {
    return sPageEAs[index];
}

void VMSetPageEA(u32 index, u32 ea) {
    sPageEAs[index] = ea;
}

void VMSetPageFlag(u32 index, int flag) {
    if (flag) {
        sPageFlags[index] = 1;
    } else {
        sPageFlags[index] = 0;
    }
}

void VMSetCallback(void (*callback)(u32 ea)) {
    sFaultCallback = callback;
}

void VMAllocHashTable(void) {
    u32 lo = (u32)OSGetArenaLo();

    sHashTable = (PTE*)(lo + 0x10000 - (lo & 0xFFFF));
    OSSetArenaLo(sHashTable + 0x2000);
    VMClearHashTable();
}

void VMAllocPageFlags(void) {
    sPageFlags = OSGetArenaLo();
    OSSetArenaLo(sPageFlags + 0x1000);
    VMClearPageFlags();
}

void VMAllocPageEAs(void) {
    sPageEAs = OSGetArenaLo();
    OSSetArenaLo(sPageEAs + 0x1000);
    VMClearPageEAs();
}

void VMClearHashTable(void) {
    BOOL level = OSDisableInterrupts();
    u32 size = 0x10000;
    u32 i;

    for (i = 0; i < size; i += 8) {
        *(u32*)((u8*)sHashTable + i) = 0;
        *(u32*)((u8*)sHashTable + i + 4) = 0;
    }
    DCStoreRange(sHashTable, 0x10000);
    VMInvalidateTLB();
    OSRestoreInterrupts(level);
}

void VMClearPageFlags(void) {
    int i;

    for (i = 0; i < 0x1000; i++) {
        *(u8*)((u32)sPageFlags + i) = 0;
    }
}

void VMClearPageEAs(void) {
    int n;
    int off = 0;

    for (n = 0x1000; n != 0; n--) {
        *(u32*)((u8*)sPageEAs + off) = 0;
        off += 4;
    }
}

// Writes every changed page back through the callback and clears its C bit.
void VMWriteBackChanged(void (*writeBack)(u32 ea)) {
    u32 i;
    BOOL level;
    PTE* pte;

    level = OSDisableInterrupts();
    for (i = 0; i < 0x2000; i++) {
        pte = &sHashTable[i];
        if ((pte->w0 & 0x80000000) && (pte->w1 & 0x80)) {
            writeBack(VMGetPTEAddr(pte));
            pte->w1 &= ~0x80;
            DCStoreRangeNoSync(&pte->w1, 4);
        }
    }
    PPCSync();
    VMInvalidateTLB();
    OSRestoreInterrupts(level);
}

PTE* VMGetPTE(u32 ea) {
    return (PTE*)((u32)sHashTable | ((ea >> 6) & 0xFFC0) | ((ea >> 19) & 0x38));
}

u32 VMGetPTEAddr(PTE* pte) {
    u32 off = (u32)pte - (u32)sHashTable;

    return ((off << 19) & 0x01C00000) | 0x7E000000 | ((off << 6) & 0x003FF000);
}

// tlbie / tlbsync have no C form: one asm function (64 TLB sets).
asm void VMInvalidateTLB(void) {
    nofralloc
    li r3, 0
    tlbsync
    li r0, 8
    mtctr r0
loop:
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    tlbie r3
    addi r3, r3, 0x1000
    bdnz loop
    blr
}

// Points SDR1 at the hash table. mfsr/mtsr/mfsdr1/mfmsr have no C form, so this is an asm function (prologue and
// frame are written out, retail interleaves `li r3,0` into the prologue).
asm void VMEnableHashTable(void) {
    nofralloc
    stwu r1, -16(r1)
    mflr r0
    li r3, 0
    stw r0, 20(r1)
    mfsr r0, 7
    mtsr 7, r3
    stw r0, sSavedSR7
    mfmsr r3
    mfsdr1 r4
    lwz r0, sHashTable
    clrlwi r5, r4, 16
    stw r4, sSavedSDR1
    rlwinm r0, r0, 0, 1, 15
    rlwinm r3, r3, 0, 28, 25
    add r4, r5, r0
    li r5, 0
    bl VMSwitchSDR1
    lwz r0, 20(r1)
    mtlr r0
    addi r1, r1, 16
    blr
}

// Runs with translation off (rfi to the physical address of the next block): switches SDR1, then rfi's back
// with IR|DR set. r3 = MSR with IR/DR cleared, r4 = new SDR1.
asm void VMSwitchSDR1(void) {
    nofralloc
    mtsrr1 r3
    lis r5, VMSwitchSDRPhys@ha
    addi r5, r5, VMSwitchSDRPhys@l
    clrlwi r5, r5, 1
    mtsrr0 r5
    rfi
entry VMSwitchSDRPhys
    sync
    mtsdr1 r4
    sync
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
    lis r5, VMSwitchSDRDone@ha
    addi r5, r5, VMSwitchSDRDone@l
    mtsrr0 r5
    rfi
entry VMSwitchSDRDone
    nop
    blr
}

// Hooks the DSI (0x300) and ISI (0x400) vectors: each gets a branch to our stub, the displaced first instruction
// is copied to the stub's first nop and a branch back to vector+4 is written to its second nop.
// Evidence for an inlined helper: retail repeats the whole displace-and-hook block for the two vectors (vector
// address, stub, slot and branch-back address are constants in each copy).
static inline void VMHookVector(u32 vecAddr, void (*stub)(void), u32* slot, u32* back) {
    u32* word;
    u32 old;
    u32 insn;
    u32 diff;
    u32 backDiff;

    diff = (u32)stub - vecAddr;
    insn = diff | 0x48000000;
    old = *(u32*)vecAddr;
    *(u32*)vecAddr = insn;
    DCFlushRangeNoSync((u32*)vecAddr, 4);
    __sync();
    __icbi((u32*)vecAddr, 0);

    word = slot;
    *word = old;
    DCFlushRangeNoSync(word, 4);
    __sync();
    __icbi(word, 0);

    word = back;
    backDiff = (u32)word - (vecAddr + 4);
    *word = (-backDiff & 0x03FFFFFF) | 0x48000000;
    DCFlushRangeNoSync(word, 4);
    __sync();
    __icbi(word, 0);
}

void VMInstallHandlers(void) {
    VMHookVector(0x80000300, VMDSIStub, (u32*)VMDSISlot, (u32*)VMDSIBack);
    VMHookVector(0x80000400, VMISIStub, (u32*)VMISISlot, (u32*)VMISIBack);
}

// DSI vector stub, same shape as OSExceptionVector in OS.c: faults inside the VM window (DSISR bit 1 = page not
// found) save the context and rfi to the common code below; every other fault runs the displaced vector
// instruction (patched into the first nop) and branches back.
asm void VMDSIStub(void) {
    nofralloc
    mtsprg 0, r4
    mtsprg 1, r5
    mtsprg 2, r6
    mfcr r4
    mtsprg 3, r4
    mfdar r5
    li r6, 126
    slwi r6, r6, 24
    cmplw r5, r6
    blt other
    mfdar r5
    li r6, 128
    slwi r6, r6, 24
    cmplw r5, r6
    bge other
    mfdsisr r5
    rlwinm r6, r5, 0, 1, 1
    cmplwi r6, 0
    beq other
    mfsprg r4, 3
    mtcr r4
    mfsprg r4, 0
    mfsprg r5, 1
    mfsprg r6, 2
    mtsprg 0, r4
    lwz r4, 0xC0
    stw r3, 12(r4)
    mfsprg r3, 0
    stw r3, 16(r4)
    stw r5, 20(r4)
    lhz r3, 418(r4)
    ori r3, r3, 2
    sth r3, 418(r4)
    mfcr r3
    stw r3, 128(r4)
    mflr r3
    stw r3, 132(r4)
    mfctr r3
    stw r3, 136(r4)
    mfxer r3
    stw r3, 140(r4)
    mfsrr0 r3
    stw r3, 408(r4)
    mfsrr1 r3
    stw r3, 412(r4)
    mr r5, r3
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
    lwz r3, 0xD4
    lis r5, VMDSICommon@ha
    addi r5, r5, VMDSICommon@l
    mtsrr0 r5
    rfi
other:
    mfsprg r4, 3
    mtcr r4
    mfsprg r4, 0
    mfsprg r5, 1
    mfsprg r6, 2
entry VMDSISlot
    nop
entry VMDSIBack
    nop
entry VMDSICommon
    stw r0, 0(r3)
    stw r1, 4(r3)
    stw r2, 8(r3)
    stmw r6, 24(r3)
    mfspr r0, 913
    stw r0, 424(r3)
    mfspr r0, 914
    stw r0, 428(r3)
    mfspr r0, 915
    stw r0, 432(r3)
    mfspr r0, 916
    stw r0, 436(r3)
    mfspr r0, 917
    stw r0, 440(r3)
    mfspr r0, 918
    stw r0, 444(r3)
    mfspr r0, 919
    stw r0, 448(r3)
    mfdar r4
    b VMDSIHandler
}

void VMDSIHandler(OSContext* context, u32 dar) {
    OSContext exceptionContext;

    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    sFaultCallback(dar);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}

// ISI vector stub: same as the DSI one with SRR0/SRR1 in place of DAR/DSISR (no page-not-found bit test).
asm void VMISIStub(void) {
    nofralloc
    mtsprg 0, r4
    mtsprg 1, r5
    mtsprg 2, r6
    mfcr r4
    mtsprg 3, r4
    mfsrr0 r5
    li r6, 126
    slwi r6, r6, 24
    cmplw r5, r6
    blt other
    mfsrr0 r5
    li r6, 128
    slwi r6, r6, 24
    cmplw r5, r6
    bge other
    mfsrr1 r5
    rlwinm r6, r5, 0, 1, 1
    cmplwi r6, 0
    beq other
    mfsprg r4, 3
    mtcr r4
    mfsprg r4, 0
    mfsprg r5, 1
    mfsprg r6, 2
    mtsprg 0, r4
    lwz r4, 0xC0
    stw r3, 12(r4)
    mfsprg r3, 0
    stw r3, 16(r4)
    stw r5, 20(r4)
    lhz r3, 418(r4)
    ori r3, r3, 2
    sth r3, 418(r4)
    mfcr r3
    stw r3, 128(r4)
    mflr r3
    stw r3, 132(r4)
    mfctr r3
    stw r3, 136(r4)
    mfxer r3
    stw r3, 140(r4)
    mfsrr0 r3
    stw r3, 408(r4)
    mfsrr1 r3
    stw r3, 412(r4)
    mr r5, r3
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
    lwz r3, 0xD4
    lis r5, VMISICommon@ha
    addi r5, r5, VMISICommon@l
    mtsrr0 r5
    rfi
other:
    mfsprg r4, 3
    mtcr r4
    mfsprg r4, 0
    mfsprg r5, 1
    mfsprg r6, 2
entry VMISISlot
    nop
entry VMISIBack
    nop
entry VMISICommon
    stw r0, 0(r3)
    stw r1, 4(r3)
    stw r2, 8(r3)
    stmw r6, 24(r3)
    mfspr r0, 913
    stw r0, 424(r3)
    mfspr r0, 914
    stw r0, 428(r3)
    mfspr r0, 915
    stw r0, 432(r3)
    mfspr r0, 916
    stw r0, 436(r3)
    mfspr r0, 917
    stw r0, 440(r3)
    mfspr r0, 918
    stw r0, 444(r3)
    mfspr r0, 919
    stw r0, 448(r3)
    b VMISIHandler
}

void VMISIHandler(OSContext* context) {
    OSContext exceptionContext;

    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    sFaultCallback(context->srr0);
    OSSetCurrentContext(context);
    OSLoadContext(context);
}
