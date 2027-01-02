// Script.c: the script virtual machine.  A script is an array of 12-byte function records; the code
// is a stream of 32-bit instruction words.  The low 5 bits of a word select one of 32 handlers
// (jump table at 0x80398148); each handler receives (instruction, vm) and returns 0 to continue,
// 1 to leave the current function, or a value above 0x40000000 for an error.
// (0x80083360-0x80085CDC)
// Names are descriptive guesses; struct layouts are partial and derived from the retail asm.

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;
typedef float f32;

#ifdef __cplusplus
extern "C" void* memset(void* dst, int val, u32 n);
extern "C" void* memcpy(void* dst, const void* src, u32 n);
extern "C" int strcmp(const char* a, const char* b);
void ArenaRelease(int arena);
int Rand(void);
int ArenaCreate(void);
int FileAddHandler(int tag, int (*handler)(void*, int, void*), void* arg);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);
void AnimTrackBindResource(void* vm);
void AnimTrackBindResourceId(void* vm);
void AnimTrackBindResourceSub(void* vm);
struct AnimTableEntry;
void ActorAnimTableSet(int owner, struct AnimTableEntry* table, unsigned long* count);
void ActorAnimRef(int id, int on);
void ActorAnimRef2(int id, int on);
u32 Crc32Compute(unsigned char* data, int size);
void LinkTableBuild(int index, int arg);
float fn_80017084(float x);
#else
#endif

#ifdef __cplusplus
// Disassembler and native call names (unreferenced in the DOL; kept for their slots at the start of this file's
// string pool, 0x803438F8-0x80343D46).
static const char* sScriptDebugText[] = {
    "Nothing, Honey!", "Invalid Instruction", "Invalid Function", "Read Error", "Write Error", "zero", "sp", "gp",
    "r0", "r1", "r2", "r3", "r4", "AT", "STR$", "t0", "t1", "t2", "t3", "t4", "t5", "f0", "f1", "f2", "f3", "f4",
    "f5", "f6", "f7", "stack_push", "stack_pop", "%d", "func_return", "funccall", "ObjMsgSend",
    "ScriptRegisterTypeHandler", "ScriptRegisterObjectHandlder", "Random", "_assert", "_syscall", "printf",
    "VNSDebugInit", "VNSDebugRegisterObj", "VNSDebugRegisterObjVar", "VNSDebugInitFinished", "VNSDebugRegisterEvent",
    "PopUp", "ScriptLoadAnimResources", "ScriptUnloadAnimResources", "ScriptRegisterVNSHandler", "funccal_ptr",
    "%08X", "(invalid)", "beq_f", "bne_f", "blt_f", "bgt_f", "ble_f", "bge_f", "*CMP_UNK*", "%s, %s, PC + $%04X",
    "bequ", "bneu", "bltu", "bgtu", "bleu", "bgeu", "*CMP_UNS_UNK*", "beq", "bne", "blt", "bgt", "ble", "bge", "itof",
    "%s, %s", "ftoi", "*CNV_UNK*", "jr", "%s", "j", "PC + $%04X", "mul_f", "div_f", "MULF_UNKNOWN", "%s, %s, %s",
    "mult", "div", "mod", "multu", "divu", "modu", "add_f", "sub_f", "ADD_FL_UNKNOWN", "add", "addu", "addi",
    "%s, %s, $%04X", "sub", "subu", "ADD_INT_UNKNOWN", "lui", "%s, $%04X", "sb", "sh", "sw", "sf", "%s, $%04X(%s)",
    "lb", "lbu", "lh", "lhu", "lw", "lf", "seq", "sneq", "slt", "sgt", "BAD INSTRUCTION", "sll", "srl", "sra",
    "%s, %s, %d", "sllv", "srlv", "slav", "andi", "ori", "xori", "%s, %s, $%04x", "and", "or", "xor", "not",
    "logical_and", "logical_or", "move", "negu", "mov_f", "neg_f", "*UNK_MOVE*", "nop", "[$%04X] : %-15s %s",
    "[$%04X] : ??????????", "PC",
};

extern "C" {
#endif

// Script machine state.  Integer registers start at 0 (r1 is the stack pointer, r3 the result),
// float registers start at 0x60.
struct ScriptFunc;
typedef struct ScriptFunc ScriptFunc;
struct ScriptEntry;
typedef struct ScriptBucket {
    struct ScriptEntry* entries[16];
} ScriptBucket;
typedef struct ScriptVM {
    /*0x00*/ int r[24];
    /*0x60*/ f32 f[8];
    /*0x80*/ int pc;
    /*0x84*/ u8* code;
    /*0x88*/ u8* data;
    /*0x8C*/ int unk8C;
    /*0x90*/ char* names;
    /*0x94*/ int functionCount;
    /*0x98*/ u8* functions;
    /*0x9C*/ u8 stack[0x2000];
    /*0x209C*/ u32 stackGuard;
    /*0x20A0*/ u8 unk20A0[0x20A8 - 0x20A0];
    /*0x20A8*/ int codeSize;
    /*0x20AC*/ int currentFunction;
} ScriptVM;

// Message handler registration: matches (id, msg) or, in the default list, only the message.
typedef struct ScriptEntry {
    /*0x00*/ u32 id;
    /*0x04*/ u32 msg;
    /*0x08*/ ScriptFunc* func;
    /*0x0C*/ int* data;
    /*0x10*/ struct ScriptEntry* next;
} ScriptEntry;

// One 12-byte function record of a script.
struct ScriptFunc {
    /*0x00*/ char* name;
    /*0x04*/ int entry;
    /*0x08*/ int field08;
};

typedef int (*ScriptOpFn)(int ins, ScriptVM* vm);

// The loaded script: its named function records (the same table u_80080F88 searches by name).
// Before loading, each pointer field holds the byte size of its block; the blocks follow the header.
typedef struct ScriptHeader {
    /*0x00*/ s16 version;  // 8
    /*0x02*/ s16 unk02;
    /*0x04*/ s16 count;
    /*0x06*/ s16 pad06;
    /*0x08*/ ScriptFunc* funcs;
    /*0x0C*/ struct ScriptReloc* relocs;
    /*0x10*/ char* names;
    /*0x14*/ u8* code;
    /*0x18*/ u8* image;    // the loaded script data (saved and restored by message 0x7101)
    /*0x1C*/ u8* unk1C;
    /*0x20*/ int unk20;
} ScriptHeader;

// Address fix-up of the code or data image.
typedef struct ScriptReloc {
    /*0x0*/ int offset;
    /*0x4*/ int value;
    /*0x8*/ u8 type;       // which part of the address goes where
    /*0x9*/ u8 section;    // 2: relative to unk1C, else to the data image
    /*0xA*/ u8 padA[2];
} ScriptReloc;

// Save/load request (messages 0x7100 save, 0x7101 load).
typedef struct MsgSave {
    /*0x00*/ void* actor;
    /*0x04*/ int size;     // room left
    /*0x08*/ u8* buf;
    /*0x0C*/ int used;
    /*0x10*/ int ok;
} MsgSave;

// Header of the saved, compressed script data.
typedef struct ScriptSaveHeader {
    /*0x00*/ int unk00;
    /*0x04*/ u16 size;     // compressed bytes
    /*0x06*/ u16 pad;      // bytes after them
} ScriptSaveHeader;


extern ScriptVM lbl_8043CAF0;       // the running machine
extern ScriptOpFn lbl_80398148[32]; // handler table
extern int lbl_804D4670;            // pending error code
extern int lbl_804D46A0;            // executed instruction counter
extern int lbl_804D46A4;            // return address of the running call
extern int lbl_804D29DC;            // call depth
extern int lbl_8044069C[0x40];      // call stack of function indices
extern ScriptHeader* lbl_804D4674;  // the loaded script
extern ScriptVM* lbl_804D4678;      // its machine
extern int lbl_804D468C;
extern int lbl_804D4690;
extern int lbl_804D4694;
extern int lbl_804D4698;
extern int lbl_804D469C;
extern u32 lbl_804D29D8;            // script arena
// The unit's .bss, in retail order. It is addressed from one pooled base, so it is defined here.
ScriptVM lbl_8043CAF0;              // 0x8043CAF0
ScriptEntry* lbl_8043EBA0[100];     // 0x8043EBA0, default handlers by object type
ScriptBucket lbl_8043ED30[100];     // 0x8043ED30, handlers by object type and id
int lbl_80440630[27];               // 0x80440630, last state of each button

// Global link tables (built by u_80085CDC's LinkTableBuild).
typedef struct LinkTable {
    /*0x0*/ int a;
    /*0x4*/ int count;
    /*0x8*/ f32 f;
} LinkTable;
extern LinkTable lbl_80440AA0[3];

typedef struct SlotVec {
    f32 x, y, z;
} SlotVec;

// The 0x3C-byte effect description of a timer (ScriptSlot::unk10), gathered into a list for drawing.
typedef struct SlotEffect {
    /*0x00*/ int unk00;
    /*0x04*/ f32 unk04;
    /*0x08*/ f32 unk08;
    /*0x0C*/ int unk0C;
    /*0x10*/ SlotVec scale;
    /*0x1C*/ int unk1C;
    /*0x20*/ SlotVec pos;
    /*0x2C*/ int unk2C[4];
} SlotEffect;

// 0x6C-byte blink timers: `on` alternates between random on and off periods.
typedef struct ScriptSlot {
    /*0x00*/ int used;
    /*0x04*/ int on;
    /*0x08*/ f32 timer;  // counts down through one on+off cycle
    /*0x0C*/ f32 onTime; // `on` while timer < onTime
    /*0x10*/ SlotEffect effect;
    /*0x4C*/ f32 offMin;
    /*0x50*/ f32 offMax; // 0: always on
    /*0x54*/ f32 onMin;
    /*0x58*/ f32 onMax;
    /*0x5C*/ int chance; // percent per frame to show the effect (fn_800857A8)
    /*0x60*/ u8 unk60[0x6C - 0x60];
} ScriptSlot;

typedef struct SlotEffectList {
    /*0x00*/ int unk00;
    /*0x04*/ int unk04;
    /*0x08*/ int count;
    /*0x0C*/ int unk0C;
    /*0x10*/ u8 unk10[0x20 - 0x10];
    /*0x20*/ SlotEffect effects[8];
} SlotEffectList;

typedef struct ScriptSlots {
    /*0x000*/ ScriptSlot slot[16];
    /*0x6C0*/ SlotEffectList list;
} ScriptSlots;
extern ScriptSlots lbl_80440AC4;
extern int lbl_804D29E0;            // effect drawing enabled

extern void fn_80026660(int type, void* func, int arg);
extern void fn_800390F4(int model);
extern int fn_800391DC(int model);
extern int fn_80037C20(int model);

// Message 0x5400 (set link table `index` to `model`, -1 = clear) and message 6 (load/unload: `index` != 0 loads).
typedef struct LinkTableMsg {
    /*0x0*/ int unk0;
    /*0x4*/ int index;
    /*0x8*/ int model;
    /*0xC*/ f32 f;
} LinkTableMsg;
extern int fn_800059D0(int button);
extern void fn_800C5E9C(int arg);
extern int fn_800094D8(int a, int b);
extern void* fn_800C6448(void);
extern void fn_80009E10(void);
extern ScriptFunc* lbl_804D4680;    // the script's "UpdateFrame" function
extern ScriptFunc* lbl_804D4684;    // the script's "KeyEvent" function
extern int lbl_804D4688;            // key events disabled

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

inline u32 StrHash(const char* s) {
    int i;
    u32 h;

    if (s == 0) {
        return 0;
    }
    h = 0;
    for (i = 0; s[i] != 0; i++) {
        h *= 31;
        h += (unsigned char)toupper(s[i]);
    }
    h %= 0xFFFFFFFF;
    return h;
}

// Reads a saved block's tag word and checks it against the hash of the block's name.
// (Same helper as in u_801CA16C.)
static inline int SaveCheckTag(MsgSave* m, const char* name) {
    if (m->used < 4) {
        return 0;
    } else {
        u32* p = (u32*)m->buf;

        m->used += 4;
        m->size -= 4;
        m->buf += 4;
        if (*p == StrHash(name)) {
            return 1;
        } else {
            return 0;
        }
    }
}

// Instruction fields.
#define INS_SUB(i) (((i) >> 5) & 7)
#define INS_OFF(i) ((int)((i) & 0xFFFF0000) >> 16)

extern void fn_800050B4(void);

// 0x80083360: run a script function to completion; returns the function's result (r3) or -1
int ScriptRun(ScriptFunc* func, ScriptVM* vm) {
    int savedPc;
    int state = -1;
    int savedFunc;
    int savedRet;
    int ret = lbl_804D4670;
    int res;
    if (ret > 0x40000000)
        return ret;
    savedPc = vm->pc;
    savedRet = lbl_804D46A4;
    lbl_804D46A4 = savedPc + 4;
    savedFunc = vm->currentFunction;
    vm->pc = func->entry;
    vm->currentFunction = (u32)((u8*)func - vm->functions) / 12;
    lbl_804D29DC++;
    if (lbl_804D29DC < 0x40)
        lbl_8044069C[lbl_804D29DC] = vm->currentFunction;
    do {
        if (state >= 0) {
            switch (state) {
            case 3:
                break;
            case 4:
            case 5:
                state = -1;
                break;
            }
        }
        res = lbl_80398148[*(u32*)(lbl_8043CAF0.code + lbl_8043CAF0.pc) & 0x1F](
            *(u32*)(lbl_8043CAF0.code + lbl_8043CAF0.pc), vm);
        if (res > 0x40000000)
            return -1;
        if (state >= 0 && res == 1 && state != 0) {
            vm->pc = savedPc;
            state = 2;
        }
        lbl_804D46A0++;
    } while (res == 0);
    if (lbl_804D29DC >= 0)
        lbl_804D29DC--;
    vm->pc = savedPc;
    vm->currentFunction = savedFunc;
    lbl_804D46A4 = savedRet;
    return vm->r[3];
}

// 0x800834C0: stack adjust (sub 0 = release n bytes of stack and clear them, otherwise grow)
int ScriptOpStack(int ins, ScriptVM* vm) {
    int n = (u32)ins >> 16;
    if (INS_SUB(ins) == 0) {
        if (n != 0) {
            vm->r[1] -= n;
            memset((void*)vm->r[1], 0, n);
        }
    } else {
        vm->r[1] += n;
    }
    vm->pc += 4;
    return 0;
}

extern int SendMsg(int to, int msg, void* data);
extern int fn_80084EF4(void* data);
extern int compress2(u8* dest, unsigned long* destLen, const u8* src, unsigned long srcLen, int level);
extern int uncompress(u8* dest, unsigned long* destLen, const u8* src, unsigned long srcLen);
extern int lbl_804D467C;            // size of the script data
int ScriptRun(ScriptFunc* func, ScriptVM* vm);

// Read argument `off` / 4 of a native call from the script stack (left unchanged when misaligned).
// The out pointer is a void*: with a typed int* CodeWarrior drops the unused argument reads retail keeps.
static inline void ScriptGetArg(ScriptVM* vm, int off, void* out) {
    u8* p = (u8*)vm->r[1] + off;
    if (!((u32)p & 3))
        *(int*)out = *(int*)p;
}

// The same for an argument that is passed on: retail keeps these in registers (fn_80083534).
static inline void ScriptGetValue(ScriptVM* vm, int off, int* out) {
    u8* p = (u8*)vm->r[1] + off;
    if (!((u32)p & 3))
        *out = *(int*)p;
}

// Find a function of the loaded script by its entry address.
static inline ScriptFunc* ScriptFindEntry(int entry) {
    int i;
    ScriptFunc* f;
    if (lbl_804D4674 == 0)
        return 0;
    f = lbl_804D4674->funcs;
    for (i = 0; i < lbl_804D4674->count; i++) {
        if (f->entry == entry)
            return f;
        f++;
    }
    return 0;
}

// 0x80083534: call (sub 0 = function by number or native, 1 = leave, 2 = function by entry address).
// The empty natives are calls whose bodies are compiled out of this build.
int fn_80083534(int ins, ScriptVM* vm) {
    switch (INS_SUB(ins)) {
    case 1:
        return 1;
    case 0: {
        int n = (u32)ins >> 16;
        if (n >= 0x8F00 && n <= 0x8F12) {
            switch (n) {
            case 0x8F00: {
                int to;
                int msg;
                int data;
                ScriptGetValue(vm, 0, &to);
                ScriptGetValue(vm, 4, &msg);
                ScriptGetValue(vm, 8, &data);
                vm->r[3] = SendMsg(to, msg, (void*)data);
                break;
            }
            case 0x8F01:
                AnimTrackBindResourceSub(vm);
                break;
            case 0x8F02:
                AnimTrackBindResourceId(vm);
                break;
            case 0x8F0F:
                AnimTrackBindResource(vm);
                break;
            case 0x8F10: {
                int owner;
                int table;
                int count;
                ScriptGetValue(vm, 0, &owner);
                ScriptGetValue(vm, 4, &table);
                ScriptGetValue(vm, 8, &count);
                ActorAnimTableSet(owner, (struct AnimTableEntry*)table, (unsigned long*)count);
                vm->r[3] = 0;
                break;
            }
            case 0x8F03:
                vm->r[3] = Rand();
                break;
            case 0x8F04: {
                int args[4];
                ScriptGetArg(vm, 0, &args[0]);
                ScriptGetArg(vm, 4, &args[1]);
                ScriptGetArg(vm, 8, &args[2]);
                ScriptGetArg(vm, 12, &args[3]);
                break;
            }
            case 0x8F05: {
                int args[10];
                int i;
                for (i = 0; i < 10; i++)
                    ScriptGetArg(vm, i * 4, &args[i]);
                vm->r[3] = 0;
                break;
            }
            case 0x8F07: {
                int args[3];
                ScriptGetArg(vm, 0, &args[0]);
                ScriptGetArg(vm, 4, &args[1]);
                ScriptGetArg(vm, 8, &args[2]);
                break;
            }
            case 0x8F08: {
                int args[3];
                ScriptGetArg(vm, 0, &args[0]);
                ScriptGetArg(vm, 4, &args[1]);
                ScriptGetArg(vm, 8, &args[2]);
                break;
            }
            case 0x8F09: {
                int a;
                int b;
                int c;
                int d;
                ScriptGetArg(vm, 0, &a);
                ScriptGetArg(vm, 4, &b);
                ScriptGetArg(vm, 8, &c);
                ScriptGetArg(vm, 12, &d);
                break;
            }
            case 0x8F0B: {
                int args[2];
                ScriptGetArg(vm, 0, &args[0]);
                ScriptGetArg(vm, 4, &args[1]);
                break;
            }
            case 0x8F0D: {
                int id;
                ScriptGetValue(vm, 0, &id);
                ActorAnimRef2(id, 1);
                break;
            }
            case 0x8F0E: {
                int id;
                ScriptGetValue(vm, 0, &id);
                ActorAnimRef2(id, 0);
                break;
            }
            case 0x8F11: {
                int id;
                ScriptGetValue(vm, 0, &id);
                ActorAnimRef(id, 1);
                break;
            }
            case 0x8F12: {
                int id;
                ScriptGetValue(vm, 0, &id);
                ActorAnimRef(id, 0);
                break;
            }
            }
        } else {
            if (n > vm->functionCount)
                return 0x40000002;
            ScriptRun((ScriptFunc*)(vm->functions + n * 12), vm);
        }
        break;
    }
    case 2: {
        ScriptFunc* f = ScriptFindEntry(*(int*)((u8*)vm + (((u32)ins >> 14) & 0x3FFFC)));
        vm->r[3] = (f != 0) ? ScriptRun(f, vm) : -1;
        break;
    }
    }
    vm->pc += 4;
    return 0;
}

// 0x800839A8: conditional branch comparing two float registers (sub = comparison)
int ScriptOpBranchFloat(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    f32 a = *(f32*)((u8*)vm + (((u32)ins >> 6) & 0x3C) + 0x60);
    f32 b = *(f32*)((u8*)vm + (((u32)ins >> 10) & 0x3C) + 0x60);
    int taken;
    switch (sub) {
    case 0: taken = (u8)(a == b); break;
    case 1: taken = (u8)(a != b); break;
    case 2: taken = (u8)(a < b); break;
    case 3: taken = (u8)(a > b); break;
    case 4: taken = (u8)(a <= b); break;
    case 5: taken = (u8)(a >= b); break;
    default: return 0x40000001;
    }
    if (taken)
        vm->pc += INS_OFF(ins);
    else
        vm->pc += 4;
    return 0;
}

// 0x80083AA8: conditional branch comparing two integer registers as unsigned values
int ScriptOpBranchUnsigned(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    u32 a = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 b = *(u32*)((u8*)vm + (((u32)ins >> 10) & 0x3C));
    u32 taken;
    switch (sub) {
    case 0: taken = (u8)(a == b); break;
    case 1: taken = (u8)(a != b); break;
    case 2: taken = (u8)(a < b); break;
    case 3: taken = (u8)(a > b); break;
    case 4: taken = (u8)(a <= b); break;
    case 5: taken = (u8)(a >= b); break;
    default: return 0x40000001;
    }
    if (taken)
        vm->pc += INS_OFF(ins);
    else
        vm->pc += 4;
    return 0;
}

// 0x80083BAC: conditional branch comparing two integer registers as signed values
int ScriptOpBranchSigned(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    s32 a = *(s32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    s32 b = *(s32*)((u8*)vm + (((u32)ins >> 10) & 0x3C));
    int taken;
    switch (sub) {
    case 0: taken = (u8)(a == b); break;
    case 1: taken = (u8)(a != b); break;
    case 2: taken = (u8)(a < b); break;
    case 3: taken = (u8)(a > b); break;
    case 4: taken = (u8)(a <= b); break;
    case 5: taken = (u8)(a >= b); break;
    default: return 0x40000001;
    }
    if (taken)
        vm->pc += INS_OFF(ins);
    else
        vm->pc += 4;
    return 0;
}

// 0x80083CB8: jump (sub 1 = to the address in a register, otherwise relative)
int ScriptOpJump(int ins, ScriptVM* vm) {
    if (INS_SUB(ins) == 1)
        vm->pc = *(int*)((u8*)vm + (((u32)ins >> 14) & 0x3FFFC));
    else
        vm->pc += INS_OFF(ins);
    return 0;
}

typedef union FloatBits {
    f32 f;
    u32 u;
} FloatBits;

// 0x80083CF0: float multiply (sub 0) / divide (sub 2): f[dst] = f[b] op f[a]
int ScriptOpFloatMul(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    f32 a = *(f32*)((u8*)vm + (((u32)ins >> 6) & 0x3C) + 0x60);
    FloatBits res;
    int dst;
    res.f = *(f32*)((u8*)vm + (((u32)ins >> 10) & 0x3C) + 0x60);
    dst = ((u32)ins >> 16) & 0xF;
    switch (sub) {
    case 0: res.f = res.f * a; break;
    case 2: res.f = a / res.f; break;
    default: return 0x40000001;
    }
    ((u32*)vm->f)[dst] = res.u;
    vm->pc += 4;
    return 0;
}

// 0x80083D88: integer multiply / divide / remainder
int ScriptOpIntMul(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    u32 a = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 b = *(u32*)((u8*)vm + (((u32)ins >> 10) & 0x3C));
    int dst = ((u32)ins >> 16) & 0xF;
    u32 res;
    switch (sub) {
    case 0: res = b * a; break;
    case 2: if ((s32)b != 0) res = (s32)a / (s32)b; else res = 0; break;
    case 3: if ((s32)b != 0) res = a / b; else res = 0; break;
    case 4: res = (s32)a % (s32)b; break;
    case 5: res = a % b; break;
    default: return 0x40000001;
    }
    *(u32*)((u8*)vm + dst * 4) = res;
    vm->pc += 4;
    return 0;
}

// 0x80083E54: float add (sub 0) / subtract (sub 3)
int ScriptOpFloatAdd(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    f32 a = *(f32*)((u8*)vm + (((u32)ins >> 6) & 0x3C) + 0x60);
    FloatBits res;
    int dst;
    res.f = *(f32*)((u8*)vm + (((u32)ins >> 10) & 0x3C) + 0x60);
    dst = ((u32)ins >> 16) & 0xF;
    switch (sub) {
    case 0: res.f = a + res.f; break;
    case 3: res.f = a - res.f; break;
    }
    ((u32*)vm->f)[dst] = res.u;
    vm->pc += 4;
    return 0;
}

// 0x80083ED0: integer add / subtract (sub 2 = add a signed 16-bit immediate)
int ScriptOpIntAdd(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int dstA = ((u32)ins >> 12) & 0xF;
    int dst = ((u32)ins >> 16) & 0xF;
    int a = vm->r[((u32)ins >> 8) & 0xF];
    int b = vm->r[((u32)ins >> 12) & 0xF];
    switch (sub) {
    case 0:
        b = a + b;
        break;
    case 1:
        b = (u32)a + (u32)b;
        break;
    case 2:
        b = a + (s16)((int)(ins & 0xFFFF0000) >> 16);
        dst = dstA;
        break;
    case 3:
        b = a - b;
        break;
    case 4:
        b = (u32)a - (u32)b;
        break;
    }
    *(int*)((u8*)vm + dst * 4) = b;
    vm->pc += 4;
    return 0;
}

// 0x80083F68: load an upper-half immediate into a register
int ScriptOpLoadHigh(int ins, ScriptVM* vm) {
    *(u32*)((u8*)vm + (((u32)ins >> 10) & 0x3C)) = ins & 0xFFFF0000;
    vm->pc += 4;
    return 0;
}

// Write val with width `sub` (0/1 byte, 2/3 halfword, 4/6 word) to addr; 0 or the misalignment error.
// Inline-helper evidence (retail ScriptOpStore/ScriptOpStorePtr): the misaligned paths load 0x40000004 and
// then still test it (cmpwi r3,0; bnelr), and `li r3,0` sits only at the join of the successful paths: the
// shape of an inlined function with early error returns.
inline int ScriptWriteMem(u8* addr, u32 val, int sub) {
    switch (sub & ~1) {
    case 0:
    case 1:
        *addr = val;
        break;
    case 2:
    case 3:
        if ((u32)addr & 1)
            return 0x40000004;
        *(u16*)addr = val;
        break;
    case 4:
    case 6:
        if ((u32)addr & 3)
            return 0x40000004;
        *(u32*)addr = val;
        break;
    }
    return 0;
}

// 0x80083F88: store a register to memory at base register + signed 16-bit offset
// (sub 0/1 = byte, 2/3 = halfword, 4/6 = word; sub 6 stores a float register)
int ScriptOpStore(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int base = ((u32)ins >> 8) & 0xF;
    int src = ((u32)ins >> 12) & 0xF;
    u32 val;
    int off = (int)(ins & 0xFFFF0000) >> 16;
    int err;
    if (sub == 6)
        val = ((u32*)vm->f)[src];
    else
        val = vm->r[src];
    err = ScriptWriteMem((u8*)vm->r[base] + off, val, sub);
    if (err != 0)
        return err;
    vm->pc += 4;
    return err;
}

// 0x80084050: store a register through a pointer register (addresses with bit 28 set are stack-relative)
int ScriptOpStorePtr(int ins, ScriptVM* vm) {
    u32 val = vm->r[((u32)ins >> 8) & 0xF];
    u32 addr = vm->r[((u32)ins >> 12) & 0xF];
    int sub = INS_SUB(ins);
    int err;
    if (addr & 0x10000000) {
        addr &= 0xFFFFFFF;
        addr += vm->r[1];
    }
    err = ScriptWriteMem((u8*)addr, val, sub);
    if (err != 0)
        return err;
    vm->pc += 4;
    return err;
}

// 0x80084100
int ScriptOpNop(int ins, ScriptVM* vm) {
    return 0;
}

// Read one value of width `sub` from addr into *out; 0 or the misalignment error.
// Inline-helper evidence (retail ScriptOpLoad): the misaligned path loads 0x40000003 and then still tests it
// (cmpwi r3,0; bnelr), and the value copy (mr r8,r0) plus `li r3,0` sit only at the join of the successful
// paths: the shape of an inlined function with an early error return and an out parameter.
inline int ScriptReadMem(u8* addr, int sub, u32* out) {
    u32 v;
    switch (sub) {
    case 0: v = *(s8*)addr; break;
    case 1: v = *(u8*)addr; break;
    case 2: v = *(s16*)addr; break;
    case 3: v = *(u16*)addr; break;
    case 4:
    case 6:
        if ((u32)addr & 3)
            return 0x40000003;
        v = *(u32*)addr;
        break;
    default: v = 0; break;
    }
    *out = v;
    return 0;
}

// 0x80084108: load from memory at base register + signed 16-bit offset (sub 6 loads a float register)
int ScriptOpLoad(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    u8* addr = (u8*)vm->r[((u32)ins >> 8) & 0xF] + (s16)((int)(ins & 0xFFFF0000) >> 16);
    int dst = ((u32)ins >> 12) & 0xF;
    u32 val;
    int err = ScriptReadMem(addr, sub, &val);
    if (err != 0)
        return err;
    if (sub == 6)
        ((u32*)vm->f)[dst] = val;
    else
        vm->r[dst] = val;
    vm->pc += 4;
    return err;
}

// 0x800841CC: convert float to int (sub 0) or int to float (sub 1)
int ScriptOpConvert(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int src = ((u32)ins >> 8) & 0xF;
    int dst = ((u32)ins >> 12) & 0xF;
    FloatBits res;
    switch (sub) {
    case 0:
        res.f = *(f32*)((u8*)vm + src * 4 + 0x60);
        vm->r[dst] = (int)res.f;
        break;
    case 1:
        res.f = (f32)vm->r[src];
        ((u32*)vm->f)[dst] = res.u;
        break;
    default:
        return 0x40000001;
    }
    vm->pc += 4;
    return 0;
}

// 0x8008427C: shift left (sub 0), logical right (sub 1), arithmetic right (sub 2) by an immediate
int ScriptOpShift(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int dst;
    u32 val = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 n;
    dst = ((u32)ins >> 12) & 0xF;
    n = (u32)ins >> 16;
    switch (sub) {
    case 0: val = val << n; break;
    case 1: val = val >> n; break;
    case 2: val = (s32)val >> n; break;
    default: return 0x40000001;
    }
    vm->r[dst] = val;
    vm->pc += 4;
    return 0;
}

// 0x800842F4: shift by a register: left (sub 0), logical right (sub 1), arithmetic right (sub 2)
int ScriptOpShiftReg(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int dst;
    u32 val = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 n = *(u32*)((u8*)vm + (((u32)ins >> 10) & 0x3C));
    u32 res;
    dst = ((u32)ins >> 16) & 0xF;
    switch (sub) {
    case 0: res = val << n; break;
    case 1: res = val >> n; break;
    case 2: res = (s32)val >> n; break;
    default: return 0x40000001;
    }
    vm->r[dst] = res;
    vm->pc += 4;
    return 0;
}

// 0x80084370: logical op with an immediate: and (sub 0), or (sub 1), xor (sub 2)
int ScriptOpLogicImm(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int dst;
    u32 val = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 imm;
    dst = ((u32)ins >> 12) & 0xF;
    imm = (u32)ins >> 16;
    switch (sub) {
    case 0: val = val & imm; break;
    case 1: val = val | imm; break;
    case 2: val = val ^ imm; break;
    default: return 0x40000001;
    }
    vm->r[dst] = val;
    vm->pc += 4;
    return 0;
}

// 0x800843E8: logical op on two registers: and (sub 0), or (sub 1), xor (sub 2), not (sub 3)
int ScriptOpLogic(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    u32 a = *(u32*)((u8*)vm + (((u32)ins >> 6) & 0x3C));
    u32 b = *(u32*)((u8*)vm + (((u32)ins >> 10) & 0x3C));
    int dst = ((u32)ins >> 16) & 0xF;
    switch (sub) {
    case 0: b = b & a; break;
    case 1: b = b | a; break;
    case 2: b = b ^ a; break;
    case 3: b = ~a; break;
    default: return 0x40000001;
    }
    vm->r[dst] = b;
    vm->pc += 4;
    return 0;
}

// 0x80084470: register move (sub 0 int, sub 1 float) and negate (sub 2 float, sub 3 int)
int ScriptOpMove(int ins, ScriptVM* vm) {
    int sub = INS_SUB(ins);
    int src = ((u32)ins >> 8) & 0xF;
    int dst = ((u32)ins >> 12) & 0xF;
    switch (sub) {
    case 0: vm->r[dst] = vm->r[src]; break;
    case 3: vm->r[dst] = -vm->r[src]; break;
    case 1: ((u32*)vm->f)[dst] = ((u32*)vm->f)[src]; break;
    case 2: *(f32*)((u8*)vm + dst * 4 + 0x60) = -*(f32*)((u8*)vm + src * 4 + 0x60); break;
    default: return 0x40000001;
    }
    vm->pc += 4;
    return 0;
}

// 0x8008452C
int ScriptOpSkip(int ins, ScriptVM* vm) {
    vm->pc += 4;
    return 0;
}

// A script data table: a count followed by key/value pairs.
typedef struct ScriptPair {
    int key;
    int value;
} ScriptPair;

// Evidence for the helpers: fn_80084540 tests tbl for null twice, the second time after it has computed the
// pair array and loaded the arguments.
static inline void ScriptTableGet(int* tbl, int key, int* out) {
    ScriptPair* p = (ScriptPair*)(tbl + 1);
    int i;
    if (tbl != 0) {
        for (i = 0; i < tbl[0]; i++) {
            if (key == p[i].key) {
                *out = p[i].value;
                break;
            }
        }
    }
}

static inline void ScriptTableSet(int* tbl, int key, int value) {
    ScriptPair* p = (ScriptPair*)(tbl + 1);
    int i;
    if (tbl != 0) {
        for (i = 0; i < tbl[0]; i++) {
            if (key == p[i].key) {
                p[i].value = value;
                break;
            }
        }
    }
}

// The handler registered for an object, with its data table.
static inline ScriptFunc* ScriptFindHandler(int type, int id, int msg, int** tbl) {
    ScriptFunc* func = 0;
    ScriptEntry* e;
    ScriptBucket* b;
    if (type >= 100) {
        return 0;
    }
    b = lbl_8043ED30;
    e = b[type].entries[id & 0xF];
    while (e != 0) {
        if ((int)e->id == id && (int)e->msg == msg) {
            func = e->func;
            *tbl = e->data;
            e = 0;
        } else {
            e = e->next;
        }
    }
    return func;
}

// The default handler of an object type (retail zeroes the result again on the out-of-range path).
static inline ScriptFunc* ScriptFindDefault(int type, int msg) {
    ScriptFunc* dflt = 0;
    ScriptEntry* e;
    if (type >= 100 || type < 0) {
        return 0;
    }
    e = lbl_8043EBA0[type];
    while (e != 0) {
        if ((int)e->msg == msg) {
            dflt = e->func;
            e = 0;
        } else {
            e = e->next;
        }
    }
    return dflt;
}

// 0x80084540: deliver message `msg` for object `id`: run its registered script handler, else the
// default handler for that object type.  Returns the script's result, 0 if nothing handled it.
// (Called with 3 or 4 arguments by other files.)
int fn_80084540(int id, int msg, int* args, int arg4) {
    int type = (u32)id >> 24;
    int ret = 0;
    ScriptFunc* func;
    int* tbl;
    ScriptVM* vm = &lbl_8043CAF0;
    func = ScriptFindHandler(type, id, msg, &tbl);
    if (func != 0) {
        if (msg == 0x7002) {
            if (tbl != 0) {
                ScriptTableGet(tbl, args[1], &args[2]);
            } else {
                args[2] = 0;
            }
            ret = 1;
        } else if (msg == 0x7003) {
            if (tbl != 0) {
                ScriptTableSet(tbl, args[1], args[2]);
            } else {
                args[2] = 0;
            }
            ret = 1;
        } else if (msg == 0x7000 && tbl != 0) {
            ((int*)vm->r[1])[0] = (int)tbl;
            ((int*)vm->r[1])[1] = id;
            ((int*)vm->r[1])[2] = msg;
            ((int*)vm->r[1])[3] = (int)args;
            ((int*)vm->r[1])[4] = arg4;
            ret = ScriptRun(func, vm);
        } else {
            ((int*)vm->r[1])[0] = id;
            ((int*)vm->r[1])[1] = msg;
            ((int*)vm->r[1])[2] = (int)args;
            ((int*)vm->r[1])[3] = arg4;
            ret = ScriptRun(func, vm);
        }
    }
    if (ret == 0) {
        ScriptFunc* dflt = ScriptFindDefault(type, msg);
        if (dflt != 0) {
            ((int*)vm->r[1])[0] = id;
            ((int*)vm->r[1])[1] = msg;
            ((int*)vm->r[1])[2] = (int)args;
            ((int*)vm->r[1])[3] = arg4;
            ret = ScriptRun(dflt, vm);
        }
    }
    return ret;
}

// ---- Functions not drafted yet (declarations only; retail assembly is used for them) ----
// 0x800847D8: per-frame script update: KeyEvent(button, state) for every button that is down or was just
// released, then UpdateFrame(frames)
int fn_800847D8(f32 frames) {
    int i;
    int state;
    if (lbl_804D4688 == 0 && lbl_804D4684 != 0) {
        for (i = 0; i < 27; i++) {
            state = fn_800059D0(i);
            if (lbl_80440630[i] != 0 && state == 0) {
                ((int*)lbl_804D4678->r[1])[1] = state;
                ((int*)lbl_804D4678->r[1])[0] = i;
                ScriptRun(lbl_804D4684, lbl_804D4678);
            }
            if (state != 0) {
                ((int*)lbl_804D4678->r[1])[1] = state;
                ((int*)lbl_804D4678->r[1])[0] = i;
                ScriptRun(lbl_804D4684, lbl_804D4678);
            }
            lbl_80440630[i] = state;
        }
    }
    if (lbl_804D4680 != 0) {
        ((int*)lbl_804D4678->r[1])[0] = (int)frames;
        ScriptRun(lbl_804D4680, lbl_804D4678);
    }
    return 1;
}
// Find a function of the loaded script by name.
inline ScriptFunc* ScriptFindFunc(const char* name) {
    int i;
    ScriptFunc* f;
    if (lbl_804D4674 == 0)
        return 0;
    f = lbl_804D4674->funcs;
    for (i = 0; i < lbl_804D4674->count; i++) {
        if (strcmp(f->name, name) == 0)
            return f;
        f++;
    }
    return 0;
}

// Run the function `name` of the loaded script, if it has one.
inline void ScriptRunNamed(const char* name) {
    ScriptVM* vm;
    ScriptFunc* f;
    vm = lbl_804D4678;
    f = ScriptFindFunc(name);
    if (f != 0)
        ScriptRun(f, vm);
}

// 0x800848F4: reset the script counters and run the script's "Init" function
void fn_800848F4(void) {
    lbl_804D468C = 0;
    lbl_804D4690 = 0;
    lbl_804D4694 = 0;
    lbl_804D4698 = 0;
    lbl_804D469C = 0;
    ScriptRunNamed("Init");
}

// 0x800849B8: run the script's "Term" function, release the script arena and clear the handler tables
void fn_800849B8(void) {
    int i;
    int j;
    ScriptRunNamed("Term");
    ArenaRelease(lbl_804D29D8);
    lbl_804D29D8 = -1;
    for (i = 0; i < 100; i++) {
        lbl_8043EBA0[i] = 0;
        for (j = 0; j < 16; j++)
            lbl_8043ED30[i].entries[j] = 0;
    }
}
// 0x80084CF4: actor message handler of the script objects (type 0x41): the script's own handler first,
// then save (0x7100) and load (0x7101) of the script data.
int fn_80084CF4(int id, int msg, void* data) {
    int result;
    if (fn_80084540((id & 0xFFFFFF) | 0x41000000, msg, (int*)data, (int)&result) == 0) {
        switch (msg) {
        case 0x7100:
            return fn_80084EF4(data);
        case 0x7101: {
            MsgSave* m;
            if (lbl_804D467C == 0)
                return 1;
            m = (MsgSave*)data;
            if (!SaveCheckTag(m, "[SCRIPT]"))
                return 1;
            {
                unsigned long size;
                ScriptSaveHeader* hdr = (ScriptSaveHeader*)m->buf;
                u8* src;
                int n;
                m->used += 8;
                m->size -= 8;
                m->buf += 8;
                size = lbl_804D467C;
                n = hdr->size + hdr->pad;
                src = m->buf;
                m->used += n;
                m->size -= n;
                m->buf += n;
                uncompress(lbl_804D4674->image, &size, src, hdr->size);
                Crc32Compute(lbl_804D4674->image, lbl_804D467C);
            }
            return 1;
        }
        }
        return 0;
    }
    return result;
}
int fn_80085150(u8* data, int size);

// 0x80084B34: create the script arena, register the script chunk and message handlers and clear the tables
int fn_80084B34(void) {
    int i;
    int j;
    lbl_804D4674 = 0;
    lbl_804D29D8 = ArenaCreate();
    if (lbl_804D29D8 == -1)
        return 0;
    FileAddHandler(0xF, (int (*)(void*, int, void*))fn_80085150, 0);
    fn_80026660(0x41, (void*)fn_80084CF4, 0);
    for (i = 0; i < 100; i++) {
        lbl_8043EBA0[i] = 0;
        for (j = 0; j < 16; j++)
            lbl_8043ED30[i].entries[j] = 0;
    }
    for (i = 0; i < 27; i++)
        lbl_80440630[i] = 0;
    return 1;
}
// Step over `n` bytes of the save buffer. Evidence for the helper: the same three updates repeat five times in
// fn_80084EF4, and the pad case loads hdr->pad once before all three.
static inline void SaveAdvance(MsgSave* m, int n) {
    m->used += n;
    m->size -= n;
    m->buf += n;
}

// 0x80084EF4: save the script data (message 0x7100): tag, header, one byte, then the compressed image
int fn_80084EF4(void* data) {
    MsgSave* m = (MsgSave*)data;
    ScriptSaveHeader* hdr;
    u8* dest;
    unsigned long len;
    u32 tag;
    int n;

    if (lbl_804D467C == 0)
        return 1;
    if (m->size < lbl_804D467C + 4) {
        m->ok = 0;
        return 1;
    }
    tag = StrHash("[SCRIPT]");
    memcpy(m->buf, &tag, 4);
    SaveAdvance(m, 4);
    hdr = (ScriptSaveHeader*)m->buf;
    SaveAdvance(m, 8);
    dest = m->buf;
    SaveAdvance(m, 1);
    hdr->unk00 = Crc32Compute(lbl_804D4674->image, lbl_804D467C);
    len = (int)(1.001f * (f32)lbl_804D467C) + 0xC;
    compress2(dest, &len, lbl_804D4674->image, lbl_804D467C, 9);
    n = len - 1;
    SaveAdvance(m, n);
    hdr->size = len;
    if (len & 3) {
        hdr->pad = 4 - (len & 3);
        SaveAdvance(m, hdr->pad);
    } else {
        hdr->pad = 0;
    }
    return 1;
}

// Point `field` (holding its block's size) at the block at `*p`, or at nothing when the block is empty.
// Evidence for the helper: the same test with a materialised flag (li 0 / li 1 / clrlwi.) repeats for each block.
#define SCRIPT_TAKE_BLOCK(field, type, data, size)                                                              \
    n = (int)(field);                                                                                        \
    (field) = (type)ScriptBlock(data, size, n);                                                                 \
    size -= n;                                                                                               \
    data += n

static inline u8* ScriptBlock(u8* p, int size, int n) {
    bool valid = size > 0 && n > 0;
    return valid ? p : 0;
}

// 0x80085150: script file handler: fix up the pointers of the loaded script and reset the machine
int fn_80085150(u8* data, int size) {
    int n;
    int i;
    int relocCount;
    ScriptVM* vm;

    lbl_804D4670 = 0;
    lbl_804D4674 = (ScriptHeader*)(size > 0 ? data : 0);
    size -= sizeof(ScriptHeader);
    data += sizeof(ScriptHeader);
    if (lbl_804D4674->version < 8) {
        lbl_804D4674 = 0;
        return 0;
    }
    if (lbl_804D4674->version > 8) {
        lbl_804D4674 = 0;
        return 0;
    }
    SCRIPT_TAKE_BLOCK(lbl_804D4674->funcs, ScriptFunc*, data, size);
    relocCount = (u32)lbl_804D4674->relocs / sizeof(ScriptReloc);
    SCRIPT_TAKE_BLOCK(lbl_804D4674->relocs, ScriptReloc*, data, size);
    SCRIPT_TAKE_BLOCK(lbl_804D4674->names, char*, data, size);
    SCRIPT_TAKE_BLOCK(lbl_804D4674->code, u8*, data, size);
    lbl_804D467C = n = (int)lbl_804D4674->image;
    lbl_804D4674->image = ScriptBlock(data, size, n);
    size -= n;
    data += n;
    lbl_804D4674->unk1C = ScriptBlock(data, size, (int)lbl_804D4674->unk1C);

    for (i = 0; i < lbl_804D4674->count; i++) {
        if (((u32)lbl_804D4674->funcs[i].name & 0x80000000) == 0)
            lbl_804D4674->funcs[i].name = lbl_804D4674->names + (int)lbl_804D4674->funcs[i].name;
    }

    vm = &lbl_8043CAF0;
    vm->r[0] = 0;
    vm->r[1] = (int)&vm->stack[0x1FE0];
    vm->r[2] = (int)lbl_804D4674->image;
    vm->r[9] = (int)lbl_804D4674->unk1C;
    vm->pc = 0;
    vm->stackGuard = 0xDEADBEEF;
    vm->code = lbl_804D4674->code;
    vm->data = lbl_804D4674->image;
    vm->functionCount = lbl_804D4674->count;
    vm->functions = (u8*)lbl_804D4674->funcs;
    vm->names = lbl_804D4674->names;
    vm->codeSize = 0;
    lbl_804D4678 = vm;

    for (i = 0; i < relocCount; i++) {
        ScriptReloc* rel = &lbl_804D4674->relocs[i];
        u32* addr = (u32*)(vm->code + rel->offset);
        int value = rel->value;
        int base;
        u32 ins = *addr;

        switch (rel->section) {
        case 2:
            base = vm->r[9];
            break;
        case 1:
        default:
            base = vm->r[2];
            break;
        }
        switch (rel->type) {
        case 2:
            addr[0] = ((value + base) & 0xFFFF0000) | (ins & 0xFFFF);
            addr[1] = ((rel->value + base) << 16) | (addr[1] & 0xFFFF);
            break;
        case 3:
            *(int*)(vm->data + rel->offset) = value + base;
            break;
        case 0:
            *addr = ((value + base) << 16) | (ins & 0xFFFF);
            break;
        case 1:
            *addr = ((value + base) & 0xFFFF0000) | (ins & 0xFFFF);
            break;
        }
    }
    return 1;
}

// The source file name, unreferenced in the DOL (probably left over from a compiled-out assert); it holds its
// slot in the string pool, between "[SCRIPT]" and "InitPostLoad".
static const char* sScriptFileName = "Script.c";

// 0x80085490: after loading: run "InitPostLoad" and look up the per-frame and key handlers
void fn_80085490(void) {
    ScriptRunNamed("InitPostLoad");
    lbl_804D4680 = ScriptFindFunc("UpdateFrame");
    lbl_804D4684 = ScriptFindFunc("KeyEvent");
}
// 0x80085600: advance the blink timers by dt
void fn_80085600(f32 dt) {
    int i;
    ScriptSlot* s;
    f32 on;
    for (i = 0; i < 16; i++) {
        s = &lbl_80440AC4.slot[i];
        if (s->used == 0)
            continue;
        if (0.0f == s->offMax) {
            s->on = 1;
            s->timer -= dt;
            if (s->timer < 0.0f)
                s->timer = 1000.0f;
        } else {
            s->on = s->timer < s->onTime;
            s->timer -= dt;
            if (s->timer < 0.0f) {
                f32 t;
                f32 off;
                t = (s->onMax - s->onMin) * (0.001f * (f32)(Rand() % 1000));
                on = t + s->onMin;
                t = (s->offMax - s->offMin) * (0.001f * (f32)(Rand() % 1000));
                off = t + s->offMin;
                s->onTime = on;
                s->timer = on + off;
            }
        }
    }
}
#define SLOT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SLOT_MAX(a, b) ((a) > (b) ? (a) : (b))

// 0x800857A8: gather the effects of the lit timers around the camera and build the link tables with them
void fn_800857A8(void) {
    int old5;
    int old6;
    u8* cam;
    int i;
    ScriptSlot* s;
    SlotEffectList* list;

    if (lbl_804D29E0 == 0)
        return;
    fn_800C5E9C(0);
    old5 = fn_800094D8(5, -2);
    fn_800094D8(5, 0);
    old6 = fn_800094D8(6, -2);
    fn_800094D8(6, 0);
    cam = (u8*)fn_800C6448();
    list = &lbl_80440AC4.list;
    list->count = 0;
    list->unk00 = 0;
    list->unk0C = 0;
    s = lbl_80440AC4.slot;
    for (i = 0; i < 16 && list->count < 8; i++, s++) {
        if (s->used == 0 || s->on == 0)
            continue;
        list->effects[list->count] = s->effect;
        list->effects[list->count].pos.x += ((SlotVec*)(cam + 0x24))->x;
        list->effects[list->count].pos.y += ((SlotVec*)(cam + 0x24))->y;
        list->effects[list->count].pos.z += ((SlotVec*)(cam + 0x24))->z;
        if (Rand() % 100 < s->chance) {
            f32 v = 0.5f * fn_80017084(s->timer) + 0.5f;
            f32 t = SLOT_MAX(0.0f, SLOT_MIN(1.0f, v));
            list->effects[list->count].scale.x *= t;
            list->effects[list->count].scale.y *= t;
            list->effects[list->count].scale.z *= t;
        }
        list->count++;
    }
    {
        int arg = list->count != 0 ? (int)list : 0;
        for (i = 0; i < 3; i++) {
            if (lbl_80440AA0[i].a != -1) {
                LinkTableBuild(i, arg);
                fn_80009E10();
            }
        }
    }
    fn_800094D8(5, old5);
    fn_800094D8(6, old6);
}
void fn_80085A94(void) {}
int fn_80085B30(int id, int msg, LinkTableMsg* m);

// 0x80085A98: clear the slot and link tables and register the message handler fn_80085B30 (type 0x25)
int fn_80085A98(void) {
    int i;
    for (i = 0; i < 3; i++)
        lbl_80440AA0[i].a = -1;
    for (i = 0; i < 16; i++)
        lbl_80440AC4.slot[i].used = 0;
    fn_80026660(0x25, (void*)fn_80085B30, 0);
    return 1;
}

// 0x80085B30: message handler for the link tables
int fn_80085B30(int id, int msg, LinkTableMsg* m) {
    short model;
    short ids[3];
    int n;
    int i;
    short* p;
    switch (msg) {
    case 0x5400:
        if ((m->model >= 0 || m->model == -1) && m->index >= 0 && m->index < 3) {
            if (lbl_80440AA0[m->index].a != -1) {
                model = lbl_80440AA0[m->index].a;
                fn_800390F4(model);
                ModelFreeIds(&model, 1);
            }
            if (m->model != -1) {
                model = m->model;
                ModelLoadIds(&model, 1);
                lbl_80440AA0[m->index].a = fn_800391DC(model);
                lbl_80440AA0[m->index].count = fn_80037C20(model);
                lbl_80440AA0[m->index].f = m->f;
            } else {
                lbl_80440AA0[m->index].a = -1;
            }
        }
        return 1;
    case 6:
        n = 0;
        p = ids;
        for (i = 0; i < 3; i++) {
            if (lbl_80440AA0[i].a != -1) {
                *p++ = lbl_80440AA0[i].a;
                n++;
            }
        }
        if (n != 0) {
            if (m->index != 0)
                ModelLoadIds(ids, n);
            else
                ModelFreeIds(ids, n);
        }
        return 1;
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
