// u_8028703C.cpp: ARAM page transfer helpers (names are descriptive guesses).

#include "game/types.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
typedef long long s64;

// OS / runtime
extern "C" s64 OSGetTime(void);
extern "C" void* __RAS_OSDisableInterrupts_begin(void);
extern "C" void OSRestoreInterrupts(void* state);
extern "C" u32 ARGetDMAStatus(void);
extern "C" void ARStartDMA(u32 dir, void* dram, u32 aram, u32 len);
extern "C" void DCFlushRange(void* addr, u32 len);
extern "C" void DCInvalidateRange(void* addr, u32 len);
extern "C" void ICInvalidateRange(void* addr, u32 len);
extern "C" u32 __ARGetInterruptStatus(void);
extern "C" void __ARClearInterrupt(void);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int SendMsg(int to, int msg, void* data);
extern "C" void PPCHalt(void);

// Audio driver / ARAM manager (callees are still fn_ placeholders in symbols.txt).
extern "C" void* VMGetPhysAddr(void);
extern "C" u32 VMGetPageEA(void);
extern "C" int VMIsChanged(int stream);
extern "C" void VMUnmapPage(int stream, int page);
extern "C" void VMMapPage(u32 addr, void* page, int pageIndex);

int VMAllocPageAny();

// Audio ARAM page pool base, transfer state and optional transfer callback.
extern "C" u32 lbl_804D3798;
extern "C" u32 lbl_804D5660;
extern "C" u8* lbl_804D565C;
extern "C" void (*lbl_804D5668)(u32 addr, void* page, int pageIndex, u32 elapsed, int copied);
extern "C" u32 lbl_804D5658;
extern "C" int lbl_804D566C;
extern "C" u32* gAramPageTable;
extern "C" u32* lbl_804D569C;

// OS arena allocation
extern "C" void* OSGetArenaLo(void);
extern "C" void OSSetArenaLo(u32 lo);

// Audio driver registration helper (placeholder name) and its callback.
extern "C" void VMInit(void (*callback)(u32 addr));
void AramTransferPage(u32 addr);
extern "C" void fn_80287E84(int msg, int* data);

// Helpers of this unit, defined below.
extern "C" void fn_8028750C(u32 handle);
extern "C" u32 fn_8028757C(u32 handle);
int AramPageIsResident(u32 addr);
int AramPageIsMapped(u32 addr);
inline void AramReportUnmappedAddress(u32 addr);

// Converts the current OS time to the audio transfer timestamp unit
// (microseconds, as OSTicksToMicroseconds: ticks * 8 / (bus clock / 4 / 125000)).
static inline u32 AramTimerNow(void)
{
    return (u32)((OSGetTime() << 3) / (*(volatile u32*)0x800000F8UL / 4 / 125000));
}

// Writes the pending 4 KB transfer buffer into the ARAM page belonging to `page`.
void AramWritePageFromDmaBuffer(u32 page)
{
    void* src = VMGetPhysAddr();
    int intr;
    void* irq = __RAS_OSDisableInterrupts_begin();
    while (ARGetDMAStatus() != 0) {
    }
    intr = __ARGetInterruptStatus() & 0xFFFF;
    DCFlushRange(src, 0x1000);
    ARStartDMA(0, src, fn_8028757C(page), 0x1000);
    while (ARGetDMAStatus() != 0) {
    }
    if (intr == 0) {
        __ARClearInterrupt();
    }
    OSRestoreInterrupts(irq);
    fn_8028750C(page);
}

// Saves/stages one 4 KB ARAM page: hands a finished audio stream page over to the
// ARAM manager, loads the page for `addr` into main memory, and reports timings.
void AramTransferPage(u32 addr)
{
    u32 start = AramTimerNow();
    u32 aligned = addr & 0xFFFFF000;
    u8* page;
    int copied = 0;
    int pageIndex = VMAllocPageAny();
    u32 stream;
    int intr;
    void* irq;
    page = lbl_804D565C + pageIndex * 0x1000;
    stream = VMGetPageEA();
    irq = __RAS_OSDisableInterrupts_begin();
    while (ARGetDMAStatus() != 0) {
    }
    intr = __ARGetInterruptStatus() & 0xFFFF;

    if (stream != 0) {
        if (VMIsChanged(stream) != 0) {
            fn_8028750C(stream);
            copied = 1;
            DCFlushRange(page, 0x1000);
            ARStartDMA(0, page, fn_8028757C(stream), 0x1000);
            while (ARGetDMAStatus() != 0) {
            }
        }
        VMUnmapPage(stream, pageIndex);
    }

    if (AramPageIsResident(aligned) != 0) {
        ARStartDMA(1, page, fn_8028757C(aligned), 0x1000);
        while (ARGetDMAStatus() != 0) {
        }
        DCInvalidateRange(page, 0x1000);
        ICInvalidateRange(page, 0x1000);
    } else if (AramPageIsMapped(aligned) == 0) {
        AramReportUnmappedAddress(aligned);
    }

    if (intr == 0) {
        __ARClearInterrupt();
    }

    VMMapPage(aligned, page, pageIndex);
    OSRestoreInterrupts(irq);

    if (lbl_804D5668 != 0) {
        lbl_804D5668(addr, page, pageIndex, AramTimerNow() - start, copied);
    }
}

// Retail calls this out of line from AramMapVirtualRange.
#pragma auto_inline off
// Reads the pending page count of the last ARAM transfer.
u32 AramGetPendingPageCount(void)
{
    return lbl_804D3798;
}
#pragma auto_inline on

// Retail calls this out of line from AramMapVirtualRange.
#pragma auto_inline off
// Reads the ARAM manager's current page state.
u32 AramGetPageState(void)
{
    return lbl_804D5660;
}
#pragma auto_inline on

// AramGetTransferState: returns the ARAM transfer state word polled by the
// audio driver. Kept under its placeholder name because u_80285ACC.cpp calls it.
extern "C" u32 lbl_804D5664;

extern "C" u32 fn_802872F4(void)
{
    return lbl_804D5664;
}

// Installs the ARAM transfer completion callback.
void AramSetTransferCallback(void (*callback)(u32 addr, void* page, int pageIndex, u32 elapsed, int copied))
{
    lbl_804D5668 = callback;
}

void AramAllocPageBuffer(void);
void AramInitPageTable(void);

// Initialises the ARAM manager once: derives the page count from the requested
// transfer size, installs the transfer callback and carves the ARAM window out
// of the current OS arena.
void AramInit(u32 size, u32 pageCount, u32 pageState)
{
    if (lbl_804D566C == 0) {
        void* irq = __RAS_OSDisableInterrupts_begin();
        lbl_804D566C = 1;
        lbl_804D3798 = pageCount;
        lbl_804D5660 = pageState;
        lbl_804D5658 = size;
        lbl_804D5664 = size >> 12;
        VMInit(AramTransferPage);
        AramAllocPageBuffer();
        AramInitPageTable();
        lbl_804D565C = (u8*)OSGetArenaLo();
        OSSetArenaLo((u32)lbl_804D565C + lbl_804D5658);
        OSRestoreInterrupts(irq);
    }
}

// Clears the ARAM page descriptor table (0x4000 bytes) taken from
// the current OS arena.
void AramInitPageTable(void)
{
    gAramPageTable = (u32*)OSGetArenaLo();
    OSSetArenaLo((u32)&gAramPageTable[0x1000]);
    int off = 0;
    for (int n = 0x1000; n != 0; n--) {
        *(u32*)((u8*)gAramPageTable + off) = 0;
        off += 4;
    }
}

// Allocates the ARAM page descriptor table (0x8000 bytes) from the OS arena and
// zero-fills it. The table is indexed by 4 KB page number.
void AramAllocPageBuffer(void)
{
    u32 lo = (u32)OSGetArenaLo();
    lbl_804D569C = (u32*)lo;
    OSSetArenaLo(lo + 0x8000);

    int off = 0;
    for (int n = 0x2000; n != 0; n--) {
        *(u32*)((u8*)lbl_804D569C + off) = 0;
        off += 4;
    }
}

// Returns the ARAM residency flag of the 4 KB page containing `addr`.
int AramPageIsResident(u32 addr)
{
    return lbl_804D569C[(addr >> 12) & 0x1FFF] >> 31;
}

// Sets the resident/allocation bit of the page descriptor for `handle`.
// Kept under its placeholder name because VM.c calls it.
extern "C" void fn_8028750C(u32 handle)
{
    lbl_804D569C[(handle >> 12) & 0x1FFF] |= 0x80000000;
}

// Reports a virtual address that was never handed out by VMAlloc, then halts.
inline void AramReportUnmappedAddress(u32 addr)
{
    char msg[0x408];
    sprintf(msg, "Virtual address (%x) has not been allocated. Call VMAlloc on virtual address ranges before using them.", addr);
    PPCHalt();
}

// Returns non-zero when the ARAM page descriptor for `addr` has been allocated.
int AramPageIsMapped(u32 addr)
{
    return (lbl_804D569C[(addr >> 12) & 0x1FFF] & 0x7FFFFFFF) != 0;
}

// Returns the ARAM page descriptor flags for `addr`; reports the address and
// halts if it was never allocated.
// Kept under its placeholder name because other units call it.
extern "C" u32 fn_8028757C(u32 addr)
{
    u32 flags = lbl_804D569C[(addr >> 12) & 0x1FFF] & 0x7FFFFFFF;
    if (flags != 0) {
        return flags;
    }
    AramReportUnmappedAddress(addr);
    return 0;
}

// ARAM page allocation cursor state.
extern "C" char lbl_804D56A8;
extern "C" u32 lbl_804D56A4;
extern "C" u32 lbl_804D56A0;

// Maps `size` bytes of virtual address space starting at `addr` onto free ARAM
// pages, one 4 KB page at a time. Returns 0 when ARAM has no room left.
int AramMapVirtualRange(u32 addr, u32 size)
{
    if (lbl_804D56A8 == 0) {
        lbl_804D56A4 = 0;
        lbl_804D56A8 = 1;
    }

    u32 firstPage = AramGetPendingPageCount() >> 12;
    u32 pageState = AramGetPageState();
    u32 lastPage = firstPage + (pageState >> 12);

    if (lbl_804D56A4 < firstPage) {
        lbl_804D56A4 = firstPage;
    }

    if (lbl_804D56A0 + size > AramGetPageState()) {
        return 0;
    }

    for (u32 offset = 0; offset < size; offset += 0x1000) {
        u32 vaddr = addr + offset;
        do {
            lbl_804D56A4++;
            if (lbl_804D56A4 >= lastPage) {
                lbl_804D56A4 = firstPage;
            }
        } while (gAramPageTable[lbl_804D56A4] != 0);

        gAramPageTable[lbl_804D56A4] = vaddr;
        lbl_804D569C[(vaddr >> 12) & 0x1FFF] = lbl_804D56A4 << 12;
        lbl_804D56A0 += 0x1000;
    }
    return 1;
}

// One block of the ARAM page descriptor free list (links at 0x80/0x84).
struct AramPageFreeNode {
    u8 pad[0x80];
    AramPageFreeNode* next;
    AramPageFreeNode* prev;
};

void VFree(void* ptr);
extern "C" AramPageFreeNode* lbl_804D56B0;

// AramFreePageList: unlinks and frees every block on the ARAM page descriptor
// free list. Kept under its placeholder name because u_80157730.cpp calls it.
static inline void AramPageNodeFree(AramPageFreeNode* node)
{
    if (node != 0) {
        if (node->prev != 0) {
            node->prev->next = node->next;
        }
        if (node->next != 0) {
            node->next->prev = node->prev;
        }
        if (node == lbl_804D56B0) {
            lbl_804D56B0 = node->next;
        }
        VFree(node);
    }
}

extern "C" void fn_802876F0(void)
{
    while (lbl_804D56B0 != 0) {
        AramPageNodeFree(lbl_804D56B0);
    }
}

int AramPageNodeMessageHandler(u32 handle, int msg, int* data, int flag);

// Engine event/timer registration (placeholder callee).
extern "C" void fn_80026660(int slot, int (*callback)(u32, int, int*, int), int arg);
extern "C" u32 lbl_804D56B4;

// Resets the ARAM page free list and (re)registers the page-table maintenance
// timer that AramPageNodeMessageHandler services.
extern "C" void fn_80287764(void)
{
    lbl_804D56B0 = 0;
    lbl_804D56B4 = 0;
    fn_80026660(0x60, AramPageNodeMessageHandler, 0);
}

// Source of a pending ARAM page transfer: the owning object (if any) and the
// value handed to the page at +0x44.
struct AramPageSource {
    u8 pad[0x38];
    int ownerId; // 0x38
};

struct AramPageTransfer {
    AramPageSource* source; // 0x0
    u32 value;              // 0x4
};

struct AramPage {
    u8 pad[0x44];
    u32 value; // 0x44
};

// Seeds the ARAM page at `page` from a transfer request and tells the owning
// object that the page became ready (msg 0x407).
int AramPageSetupFromTransfer(AramPageTransfer* req, AramPage* page)
{
    page->value = req->value;
    if (req->source != 0) {
        SendMsg(req->source->ownerId, 0x407, page);
    }
    return 0;
}

// Copies the 0x48-byte ARAM page state record from `src` to `dst` and reports
// success. The record is 18 words assembled from the caller's transfer state.
struct AramPageStateRecord {
    u32 value[18];
};

// The record as retail copies it: ten words, two pairs, a word, a pair and a word (the pairs move as
// 8-byte units, the same shape as StructCopy18 in u_8029E714).
struct AramPageStateBlock {
    u32 f0, f1, f2, f3, f4, f5, f6, f7, f8, f9;
    u32 p0[2];
    u32 p1[2];
    u32 f10;
    u32 p2[2];
    u32 f11;
};

int AramCopyPageStateRecord(AramPageStateRecord* src, AramPageStateRecord* dst)
{
    *(AramPageStateBlock*)dst = *(AramPageStateBlock*)src;
    return 1;
}

// ARAM page nodes are 0x88-byte records kept on the lbl_804D56B0 list. A node
// starts with 0x30 bytes of transfer state that is copied to and from request
// buffers, followed by the page handle and its scheduling state.
struct AramPageNode {
    PlaceF place;            // 0x00: orientation and position
    void (*callback)(int msg, int* data); // 0x30: message handler
    u32 pad34;               // 0x34
    int id;                  // 0x38
    void* state;             // 0x3c
    u32 pad40;               // 0x40
    int field44;             // 0x44
    u32 pad48;               // 0x48
    u32 flags;               // 0x4c
    int enabled;             // 0x50
    int field54;             // 0x54
    float f58;               // 0x58
    float f5C;               // 0x5c
    float f60;               // 0x60
    float f64;               // 0x64
    int i68;                 // 0x68
    int i6C;                 // 0x6c
    int i70;                 // 0x70
    int i74;                 // 0x74
    int i78;                 // 0x78
    int i7C;                 // 0x7c
    AramPageNode* next;      // 0x80
    AramPageNode* prev;      // 0x84
};

void* VAlloc(int size);
extern "C" void* memset(void* dst, int value, u32 size);
extern "C" int fn_802127A0(u32 id, int param1, int param2, int* data, int flag1, int flag2, int flag3);
extern "C" int fn_80212814(u32 id, int param1, int param2, int flag1, int flag2, int flag3);
extern "C" int fn_8021284C(u32 id);
// Late functions of this unit (defined below).
int AramPageUpdateNodeState(u32 handle, int* data);

// Initial page settings (audio driver defaults).
extern "C" const float lbl_804DA4B0;
extern "C" const float lbl_804DA4B4;
extern "C" const float lbl_804DA4B8;

// The same three stores in both users (create and message 0x3FD77BF5).
static inline void AramPageNodeSetRange(AramPageNode* node, int value)
{
    node->i74 = 100;
    node->i78 = value;
    node->i7C = 100;
}

// Returns the ARAM page node whose handle id matches `key`.
static inline AramPageNode* AramFindPageNode(int key)
{
    AramPageNode* node = (AramPageNode*)lbl_804D56B0;
    for (; node != 0; node = node->next) {
        if ((node->id & 0xFFFFFF) == key) {
            return node;
        }
    }
    return 0;
}

// Message handler for the ARAM page node list: looks the page up by handle and
// services creation, transfer, timing and teardown requests.
int AramPageNodeMessageHandler(u32 handle, int msg, int* data, int flag)
{
    int key = handle & 0xFFFFFF;
    AramPageNode* node = AramFindPageNode(key);

    data[0] = (int)node;

    switch (msg) {
    case 0x400: {
        AramPageNode* found = AramFindPageNode(key);
        if (found != 0) {
            data[0] = (int)found;
            return 1;
        }
        return 0;
    }
    case 0: {
        AramPageNode* found = (AramPageNode*)lbl_804D56B0;
        for (; found != 0; found = found->next) {
            if ((found->id & 0xFFFFFF) == key) {
                break;
            }
        }
        return 1;
    }
    case 0x414:
        return AramPageUpdateNodeState(handle, data);
    case 0x415: {
        AramPageNode* found = AramFindPageNode(key);
        if (found != 0) {
            if (data[1] != -1) {
                found->field54 = data[1];
                if (data[3] != 0) {
                    return fn_802127A0(found->id, data[1], data[2], data + 4, 1, 0, 0);
                }
                return fn_80212814(found->id, data[1], data[2], 1, 0, 0);
            }
            found->field54 = 0;
            return fn_8021284C(found->id);
        }
        return 0;
    }
    case 0x411: {
        AramPageNode* found = AramFindPageNode(key);
        if (found != 0) {
            *(PlaceF*)(data + 4) = found->place;
            return 1;
        }
        return 0;
    }
    case 0x413: {
        AramPageNode* found = AramFindPageNode(key);
        if (found != 0) {
            found->place = *(PlaceF*)data[1];
            return 1;
        }
        return 0;
    }
    case 0x41D: {
        AramPageNode* found = AramFindPageNode(key);
        switch (data[1]) {
        case 0x210E6C:
            if (found != 0) {
                if (found->prev != 0) {
                    found->prev->next = found->next;
                }
                if (found->next != 0) {
                    found->next->prev = found->prev;
                }
                if (found == (AramPageNode*)lbl_804D56B0) {
                    lbl_804D56B0 = (AramPageFreeNode*)found->next;
                }
                VFree(found);
            }
            break;
        case 0x7A281983:
            if (data[3] != 0) {
                found->enabled = 1;
                found->flags |= 4;
            } else {
                found->enabled = 0;
                found->flags &= ~4;
            }
            break;
        case 0x77C17F6F:
            found->f58 = (float)data[3];
            break;
        case 0x3FD77BF5:
            found->f5C = (float)data[3];
            AramPageNodeSetRange(found, (int)found->f5C);
            break;
        case -0x705E9F6E:
            found->f64 = (float)data[3];
            break;
        default:
            return 0;
        }
        return 1;
    }
    case 0x41E: {
        switch (data[1]) {
        case 0x12D80: {
        AramPageNode* found = (AramPageNode*)VAlloc(0x88);
        int id;
        if (found != 0) {
            lbl_804D56B4++;
            memset(found, 0, 0x88);
            found->id = (lbl_804D56B4 & 0xFFFFFF) | 0x60000000;
            found->callback = fn_80287E84;
            found->field44 = -1;
            found->state = (u8*)found + 0x68;
            found->flags = 0x40;
            found->f64 = lbl_804DA4B0;
            found->enabled = 0;
            found->f58 = lbl_804DA4B4;
            found->f5C = lbl_804DA4B8;
            found->i68 = -100;
            found->i6C = 0;
            found->i70 = -100;
            AramPageNodeSetRange(found, (int)found->f5C);
            found->next = (AramPageNode*)lbl_804D56B0;
            found->prev = 0;
            if (lbl_804D56B0 != 0) {
                ((AramPageNode*)lbl_804D56B0)->prev = found;
            }
            lbl_804D56B0 = (AramPageFreeNode*)found;
            id = found->id;
        } else {
            id = 0;
        }
        data[3] = id;
        break;
        }
        default:
            return 0;
        }
        return 1;
    }
    default:
        return 0;
    }
}

// Actor / owner interfaces used by the page FX update below.
struct Actor;

void ActorRelinkOwners(Actor* actor);
int OwnerGetInfo(u32 ownerId);
void ActorGetMatrix(Mtx34* out, const Actor* actor);

extern "C" PlaceF* fn_800C6448(void);
extern "C" void fn_800A025C(Vec3* out, Mtx34* mtx, int axis);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);
extern "C" float fn_800E1020(Vec3* v);
extern "C" int fn_800201E4(int ownerInfo, float* dir, u32 flags,
                           void (*callback)(void), void* state);
extern "C" int fn_8001A30C(float amount, int ownerInfo, float* pos, float* dir,
                           u32 flags, void (*callback)(void), void* params);

extern "C" float lbl_804DA4A0;
extern "C" float lbl_804DA4A4;

static inline void AramVecScale(Vec3* out, const Vec3* v, float s)
{
    out->x = v->x * s;
    out->y = v->y * s;
    out->z = v->z * s;
}

static inline void AramVecAdd(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

// Parameters for the page FX emitter started by fn_8001A30C.
struct AramPageFxParams {
    u32 pad00;        // 0x00
    int ownerInfo;    // 0x04
    u32 ownerId;      // 0x08
    float scale;      // 0x0c
    float pad10;      // 0x10
    u32 hash;         // 0x14
    u32 pad18[13];    // 0x18
    float f4c;        // 0x4c
    u32 pad50[2];     // 0x50
    u32 zero58;       // 0x58
};

// Per-frame page update (message 0x414): relinks the node's owners, keeps the
// node positioned relative to its matrix and restarts the page FX emitter.
int AramPageUpdateNodeState(u32 handle, int* data)
{
    AramPageNode* node = AramFindPageNode(handle & 0xFFFFFF);
    if (node != 0) {
        switch (node->enabled) {
        case 1: {
            node->flags |= 4;
            ActorRelinkOwners((Actor*)node);

            float amount = *(float*)(data + 1);
            int ownerInfo = OwnerGetInfo(node->field54);
            node->f60 = node->f5C;
            if (ownerInfo != 0) {
                Vec3 vec2;
                Vec3 vec1;
                Vec3 vec0;
                PlaceF mtx;
                AramPageFxParams params;
                AramPageStateRecord state;

                if ((int)((u32)node->field54 >> 24) == 2) {
                    mtx = *fn_800C6448();
                } else {
                    ActorGetMatrix((Mtx34*)&mtx, (Actor*)node);
                }

                fn_800A025C(&vec0, (Mtx34*)&mtx, 1);
                AramVecScale(&vec1, &vec0, lbl_804DA4A0);
                AramVecAdd(&vec1, &vec1, &mtx.pos);

                fn_800E1098(&vec2, &vec0, node->f5C);
                AramVecAdd(&vec2, &vec1, &vec2);

                params.ownerInfo = OwnerGetInfo(node->field54);
                params.ownerId = node->field54;
                params.scale = node->f58 * amount / lbl_804DA4A0;
                params.hash = 0x44DC6AB;
                params.f4c = lbl_804DA4A4;
                params.zero58 = 0;

                if (fn_800201E4(ownerInfo, &vec1.x, 0x12000000,
                                (void (*)(void))AramCopyPageStateRecord,
                                &state) != 0) {
                    vec2.x = (float)(int)state.value[12];
                    vec2.y = (float)(int)state.value[13];
                    vec2.z = (float)(int)state.value[14];
                    vec1.x = vec2.x - mtx.rot.m[0][0];
                    vec1.y = vec2.y - mtx.rot.m[0][1];
                    vec1.z = vec2.z - mtx.rot.m[0][2];
                    node->f60 = fn_800E1020(&vec1);
                    fn_800E1098(&vec1, &vec0, node->f60);
                } else {
                    fn_800E1098(&vec1, &vec0, node->f5C);
                }

                fn_8001A30C(node->f64, ownerInfo, &mtx.pos.x, &vec1.x, 0x12000000,
                            (void (*)(void))AramPageSetupFromTransfer, &params);
            }
        }
        }
        return 1;
    }
    return 0;
}

// Message handler of a page node: forwards the message to AramPageNodeMessageHandler together with
// the handle of the object that sent it (first word of the message data).
extern "C" void fn_80287E84(int msg, int* data)
{
    AramPageNodeMessageHandler(*(u32*)(data[0] + 0x38), msg, data, 0);
}
