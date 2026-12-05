// u_800EB1B8.cpp (0x800EB1B8-0x800EBBB8): effect type registry. Only the tail is drafted so far: the weak
// pointer-array helpers of the registry's list class (4-byte elements), emitted after the file's own functions.
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/types.h"
typedef unsigned long u32;
typedef unsigned char u8;
#include "game/string.h"


extern Buffer* lbl_804D4A20;
void* VAlloc(int size);
int GameEvent(int a, int b);                        // 0x8007EA84
int fn_800F7994(int a, u32 b);
int Fn800F8A98(u32 hash);

void fn_800EB1B8(int self, int mode) {
    int ev;
    if (mode == 0) {
        ev = GameEvent(0xC0A77187, fn_800F7994(self, 0x7395AD8C));
    } else {
        ev = GameEvent(0xC0A77187, fn_800F7994(self, 0x9DBCFB35));
    }
    Fn800F8A98(ev);
}

class EffectTypeListBase : public Buffer {
public:
    virtual ~EffectTypeListBase();
};

EffectTypeListBase::~EffectTypeListBase() {
    Free();
}

struct EffectTypeDef {
    u32 mKey;  // 0x00
    u32 mEvent0;  // 0x04
    int f08;  // 0x08
    float f0C;  // 0x0C
    float f10;  // 0x10
    int f14;  // 0x14
    int f18;  // 0x18
    int f1C;  // 0x1C
    int f20;  // 0x20
    int f24;  // 0x24
    int f28;  // 0x28
    int f2C;  // 0x2C
    int f30;  // 0x30
    int f34;  // 0x34
    int f38;  // 0x38
    int f3C;  // 0x3C
    int f40;  // 0x40
    int f44;  // 0x44
    int f48;  // 0x48
    float f4C;  // 0x4C
    float f50;  // 0x50
    float f54;  // 0x54
    float f58;  // 0x58
    float f5C;  // 0x5C
    float f60;  // 0x60
    u32 mEvent1;  // 0x64
    int f68;  // 0x68
    float f6C;  // 0x6C
    float f70;  // 0x70
    int f74;  // 0x74
    int f78;  // 0x78
    int f7C;  // 0x7C
    int f80;  // 0x80
    int f84;  // 0x84
    int f88;  // 0x88
    int f8C;  // 0x8C
    int f90;  // 0x90
    int f94;  // 0x94
    int f98;  // 0x98
    float f9C;  // 0x9C
    float fA0;  // 0xA0
    float fA4;  // 0xA4
    float fA8;  // 0xA8
    float fAC;  // 0xAC
    float fB0;  // 0xB0
    int fB4;  // 0xB4
    int fB8;  // 0xB8
    int fBC;  // 0xBC
};

float fn_800F7920(int a, u32 b);
u32 fn_800F8AF4(int id);

EffectTypeDef* fn_800EB21C(int handle) {
    EffectTypeDef* def = 0;
    int ev;
    u32 key = fn_800F8AF4(handle);
    EffectTypeDef* e;
    char* begin = lbl_804D4A20->mUnk0C;
    char* p = begin;
    for (; p != begin + lbl_804D4A20->mLength; p += 4) {
        e = *(EffectTypeDef**)p;
        if (e->mKey == key) {
            def = e;
            break;
        }
    }
    if (def == 0) {
        def = (EffectTypeDef*)VAlloc(0xC0);
        if (def == 0) {
            return 0;
        }
        def->mKey = key;
        ev = GameEvent(0xC0A77187, fn_800F7994(handle, 0x7395AD8C));
        def->mEvent0 = Fn800F8A98(ev);
        def->f08 = (int)fn_800F7920(handle, 0xD13A54F2);
        def->f0C = fn_800F7920(handle, 0xC0FFB63B);
        def->f10 = fn_800F7920(handle, 0x9F3AD110);
        def->f14 = (int)fn_800F7920(handle, 0xFCBDBA1F);
        def->f20 = (int)fn_800F7920(handle, 0xEE2EC1D9);
        def->f18 = (int)fn_800F7920(handle, 0xABDAB024);
        def->f1C = (int)fn_800F7920(handle, 0x1F99F148);
        def->f24 = (int)fn_800F7920(handle, 0xBA683B26);
        def->f28 = fn_800F7994(handle, 0xAC019F2C);
        def->f2C = fn_800F7994(handle, 0x92055F7E);
        def->f30 = fn_800F7994(handle, 0x96205479);
        def->f34 = fn_800F7994(handle, 0x4E40473D);
        def->f38 = fn_800F7994(handle, 0x623B6846);
        def->f3C = fn_800F7994(handle, 0x830FF2F6);
        def->f40 = fn_800F7994(handle, 0xDD164DAD);
        def->f44 = fn_800F7994(handle, 0xBD3CAF80);
        def->f48 = fn_800F7994(handle, 0xC66596C0);
        def->f4C = fn_800F7920(handle, 0x08D0A72D);
        def->f50 = fn_800F7920(handle, 0x7C8FE851);
        def->f54 = fn_800F7920(handle, 0x3F6F3E49);
        def->f58 = fn_800F7920(handle, 0x2F1BBE77);
        def->f5C = fn_800F7920(handle, 0xE8700E7D);
        def->f60 = fn_800F7920(handle, 0x323BD08F);
        ev = GameEvent(0xC0A77187, fn_800F7994(handle, 0x9DBCFB35));
        def->mEvent1 = Fn800F8A98(ev);
        def->f68 = (int)fn_800F7920(handle, 0xA9E161A9);
        def->f6C = fn_800F7920(handle, 0xFE8A3DA4);
        def->f70 = fn_800F7920(handle, 0xB9FD3887);
        def->f74 = (int)fn_800F7920(handle, 0xFCBDBA1F);
        def->f80 = (int)fn_800F7920(handle, 0xEE2EC1D9);
        def->f78 = (int)fn_800F7920(handle, 0xABDAB024);
        def->f7C = (int)fn_800F7920(handle, 0x1F99F148);
        def->f84 = (int)fn_800F7920(handle, 0xE48F88CF);
        def->f88 = fn_800F7994(handle, 0xAC019F2C);
        def->f8C = fn_800F7994(handle, 0x92055F7E);
        def->f90 = fn_800F7994(handle, 0x6E56393C);
        def->f94 = fn_800F7994(handle, 0xEF12AD9F);
        def->f98 = fn_800F7994(handle, 0xA5BAB617);
        def->f9C = fn_800F7920(handle, 0xB60BA7A4);
        def->fA0 = fn_800F7920(handle, 0xB60BA7A4);
        def->fA4 = fn_800F7920(handle, 0x89EBFD00);
        def->fA8 = fn_800F7920(handle, 0x79987D2E);
        def->fAC = fn_800F7920(handle, 0xE2951CE6);
        def->fB0 = fn_800F7920(handle, 0x2C60DEF8);
        def->fB4 = fn_800F7994(handle, 0xAB2B652C);
        def->fB8 = fn_800F7994(handle, 0x353C185E);
        def->fBC = fn_800F7994(handle, 0x643EF0EF);
        *(EffectTypeDef**)lbl_804D4A20->Insert(lbl_804D4A20->mUnk0C + lbl_804D4A20->mLength, 4) = def;
    }
    return def;
}

void fn_800EB744(void) {
    if (lbl_804D4A20 != 0) {
        char* p;
        while ((p = lbl_804D4A20->mUnk0C) != p + lbl_804D4A20->mLength) {
            VFree(*(void**)p);
            lbl_804D4A20->Erase(p, 4);
        }
        delete lbl_804D4A20;
        lbl_804D4A20 = 0;
    }
}

struct EffectKind;
void EffectKindRegister(EffectKind* kind);
extern EffectKind gAshBulletType;
extern EffectKind gAugType;
extern EffectKind gBulletType;
extern EffectKind gDamageAreaType;
extern EffectKind gDogMeleeType;
extern EffectKind gExtinguisherType;
extern EffectKind gFoamType;
extern EffectKind gFuelType;
extern EffectKind gGrenadeEffectType;
extern EffectKind gGunWithGrenadeType;
extern EffectKind gHealthPowerupType;
extern EffectKind gHermitSpitType;
extern EffectKind gHomingType;
extern EffectKind gImpFireType;
extern EffectKind gMcgType;
extern EffectKind gOverUnderType;
extern EffectKind gPistolType;
extern EffectKind gRivetEffectType;
extern EffectKind gRocketType;
extern EffectKind gRpgType;
extern EffectKind gSelfExplodeType;
extern EffectKind gSniperRoundType;
extern EffectKind gSniperType;
extern EffectKind gSpiritGunType;
extern EffectKind gSpitAndSquealType;
extern EffectKind gSplineGunType;
extern EffectKind gStatueAmmoType;
extern EffectKind gStatueBeamType;
extern EffectKind gTentacleSpitType;
extern EffectKind gToolType;
extern EffectKind lbl_8039CC78;
extern EffectKind lbl_8039F664;
extern EffectKind lbl_8039FED0;
extern EffectKind lbl_8039FFD0;
extern EffectKind lbl_803A0000;
extern EffectKind lbl_803A0060;
extern EffectKind lbl_803A0EF0;
extern EffectKind lbl_803A0F20;
extern EffectKind lbl_803A0F50;
extern EffectKind lbl_803A8508;
extern EffectKind lbl_803A8538;
extern EffectKind lbl_803A8F08;
extern EffectKind lbl_803A8FA8;
extern EffectKind lbl_803ACAD8;
extern EffectKind lbl_803BD1F8;
extern EffectKind lbl_803BD224;
extern EffectKind lbl_803C0310;
extern EffectKind lbl_803C49F0;

void fn_800EB834(void) {
    EffectKindRegister(&lbl_8039CC78);
    EffectKindRegister(&gPistolType);
    EffectKindRegister(&gAugType);
    EffectKindRegister(&gOverUnderType);
    EffectKindRegister(&gSpiritGunType);
    EffectKindRegister(&lbl_8039FED0);
    EffectKindRegister(&lbl_803A0000);
    EffectKindRegister(&lbl_803A0F50);
    EffectKindRegister(&gRpgType);
    EffectKindRegister(&lbl_803A8538);
    EffectKindRegister(&gSplineGunType);
    EffectKindRegister(&gSpitAndSquealType);
    EffectKindRegister(&lbl_803A8FA8);
    EffectKindRegister(&gImpFireType);
    EffectKindRegister(&gExtinguisherType);
    EffectKindRegister(&lbl_803ACAD8);
    EffectKindRegister(&gDogMeleeType);
    EffectKindRegister(&gToolType);
    EffectKindRegister(&gMcgType);
    EffectKindRegister(&gSelfExplodeType);
    EffectKindRegister(&gGunWithGrenadeType);
    EffectKindRegister(&gHermitSpitType);
    EffectKindRegister(&gFuelType);
    EffectKindRegister(&gStatueBeamType);
    EffectKindRegister(&gBulletType);
    EffectKindRegister(&gGrenadeEffectType);
    EffectKindRegister(&gHomingType);
    EffectKindRegister(&lbl_8039FFD0);
    EffectKindRegister(&lbl_8039F664);
    EffectKindRegister(&lbl_803A0060);
    EffectKindRegister(&lbl_803A0F20);
    EffectKindRegister(&lbl_803A0EF0);
    EffectKindRegister(&gRocketType);
    EffectKindRegister(&gHealthPowerupType);
    EffectKindRegister(&lbl_803A8508);
    EffectKindRegister(&gTentacleSpitType);
    EffectKindRegister(&lbl_803A8F08);
    EffectKindRegister(&gFoamType);
    EffectKindRegister(&gAshBulletType);
    EffectKindRegister(&gSniperType);
    EffectKindRegister(&gSniperRoundType);
    EffectKindRegister(&gRivetEffectType);
    EffectKindRegister(&lbl_803BD1F8);
    EffectKindRegister(&lbl_803BD224);
    EffectKindRegister(&lbl_803C0310);
    EffectKindRegister(&lbl_803C49F0);
    EffectKindRegister(&gStatueAmmoType);
    EffectKindRegister(&gDamageAreaType);
    if (lbl_804D4A20 == 0) {
        lbl_804D4A20 = new EffectTypeListBase;
    }
}

void EffectTypeArrayClear(void* begin, void* end);
void EffectTypeArrayNop(void* begin, void* end);

void EffectTypeArrayConstruct(void* self, void* begin, u32 size) {
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Commit((int)begin, size);
    EffectTypeArrayClear(begin, (u8*)begin + (size & ~3u));
}

void EffectTypeArrayDestruct(void* self, void* begin, u32 size) {
    u32 start = (u32)begin;
    EffectTypeArrayNop((void*)start, (void*)(start + (size & ~3u)));
    ((ScreenEffectBuffer*)self)->ScreenEffectBuffer::Append((unsigned char*)begin, size);
}

int EffectTypeElementSize(void) {
    return 4;
}

void EffectTypeArrayClear(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}

void EffectTypeArrayNop(void* begin, void* end) {
    for (u32* p = (u32*)begin; p < (u32*)end; p++) {
    }
}
