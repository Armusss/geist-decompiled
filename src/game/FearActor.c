// FearActor.c: the player ("Fear") actor (0x80045EBC-0x80064FD4).
// The player ghost possesses hosts, so this file holds its per-frame update, the host-dependent
// animation sets (two of them, selected by whether the player is inside a host), blur-hit reactions,
// camera field of view easing and the state machines for movement and actions.
//
// One source file (boundary check 2026-11-18): the unit's string pool (.rodata 0x80342880-0x80342C08) is a
// single pool with one copy of the POSSESS..SCAN header table and the file's own name "FearActor.c"; its
// .sdata2 pool (0x804D6280-0x804D6428) has no duplicated constant, and the same literals (0x804D6288 int-to-float,
// 0x804D6298 0.0f) are read from fn_800463F8 through fn_800647AC; the first and last five functions use the
// unit's own sdata/sbss (lbl_804D43E0/E4, lbl_804D270C). The .data 0x803940A0-0x80394158 and
// .bss 0x8041FFD8-0x80420038 are touched only from this range. So the range is not split.
// Names are descriptive guesses; the code is matched against the retail DOL.

typedef unsigned char u8;
typedef unsigned long u32;

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

// Controller-scheme and LOW/MEDIUM/HIGH names: unreferenced in the DOL (no pointer to them survives), kept for
// their pool slots 0x47-0x10A between the action names and "Blur Hit".
static const char* sControlSchemeNames[] = {
    "Menu mapping", "Fly Cam mapping", "Halo style", "Tomb Raider style", "Halo R2 style", "Tomb Raider R2 style",
    "GoldenEye style", "Metroid style", "Fear style", "Duke style", "Fear R2 style", "Tomb Raider R1 style",
};
static const char* sLevelNames[] = {"LOW", "MEDIUM", "HIGH"};

// One of the two animation sets of the player (see PlayerInHost).
struct PlayerAnimSet {
    u32 mHash;                // 0x00 kind of the set
    int mUnk04;               // 0x04 tuning record of the set
    u8 mUnk08[0x0C - 0x08];   // 0x08
    u32 mUnk0C;               // 0x0C name hash
    u8 mUnk10[0x14 - 0x10];   // 0x10
    u32 mUnk14;               // 0x14 id of the anim files below
    u32 mUnk18;               // 0x18
    u32 mUnk1C;               // 0x1C
    u32 mUnk20;               // 0x20
    u32 mUnk24;               // 0x24
    int mBank;                // 0x28 animation bank
    u8 mUnk2C[0x3C - 0x2C];   // 0x2C
    struct Part {
        int mModel;           // 0x00 model id (-1: none)
        int mUnk04[2];
    } mParts[11];             // 0x3C
    u8 mUnkC0[0x130 - 0xC0];  // 0xC0
    int mUnk130;              // 0x130 asset released with the set
    u8 mUnk134[0x138 - 0x134];// 0x134
    int mUnk138;              // 0x138 node shown while in the host
    u32 mUnk13C;              // 0x13C name of the hand joint
    u8 mUnk140[0x144 - 0x140];// 0x140
    u32 mUnk144;              // 0x144 asset name
    u32 mUnk148;              // 0x148 asset name
    u8 mUnk14C[0x16C - 0x14C];// 0x14C
    u32 mUnk16C;              // 0x16C trail
    u8 mUnk170[0x174 - 0x170];// 0x170
    const void* mUnk174;      // 0x174 slot callbacks
};

struct PlayerTargetIds;
// Object whose position follows the player.
struct PlayerAnchor {
    Quat mRot;                // 0x00
    Vec3 mPos;                // 0x10
};
struct IBox {
    IVec3 min;
    IVec3 max;
};

// Movement tuning record of the current set (0x88 bytes; the player points at it at 0x738).
struct PlayerTuning {
    u8 mUnk00[0x08];          // 0x00
    float mUnk08;             // 0x08
    float mUnk0C;             // 0x0C
    float mUnk10;             // 0x10
    float mUnk14;             // 0x14
    float mUnk18;             // 0x18
    float mUnk1C;             // 0x1C
    float mUnk20;             // 0x20
    float mUnk24;             // 0x24
    float mUnk28;             // 0x28
    float mUnk2C;             // 0x2C
    float mUnk30;             // 0x30
    float mUnk34;             // 0x34
    float mUnk38;             // 0x38
    float mUnk3C;             // 0x3C
    float mUnk40;             // 0x40
    float mUnk44;             // 0x44
    float mUnk48;             // 0x48
    float mUnk4C;             // 0x4C
    float mUnk50;             // 0x50
    float mUnk54;             // 0x54
    float mUnk58;             // 0x58
    float mUnk5C;             // 0x5C
    float mUnk60;             // 0x60
    float mUnk64;             // 0x64
    float mUnk68;             // 0x68
    float mUnk6C;             // 0x6C
    float mUnk70;             // 0x70
    float mUnk74;             // 0x74
    float mUnk78;             // 0x78
    float mUnk7C;             // 0x7C
    float mUnk80;             // 0x80
    float mUnk84;             // 0x84
};

// Where the weapon points (written by fn_80048BA8, handed to the effects).
struct PlayerAim {
    Mtx34 mMtx;               // 0x00
    Vec3 mPos;                // 0x30
    Vec3 mDir;                // 0x3C
    Actor* mTarget;           // 0x48
    float mSpeed;             // 0x4C
    float mUnk50;             // 0x50
    float mUnk54;             // 0x54
    int mHostId;              // 0x58
};

struct Actor {
    u8 mUnk00[0x30];            // 0x00
    int (*mHandler)(int msg, void* data);// 0x30
    u8 mUnk34[0x38 - 0x34];     // 0x34
    u32 mId;                    // 0x38
    u8 mUnk3C[0x4C - 0x3C];     // 0x3C
    u32 mFlags4C;               // 0x4C 0x400 = skip the update once
    u32 mFlags;                 // 0x50 0x200000 = inside a host
    int mModel54;               // 0x54 body model
    int mModel58;               // 0x58 weapon model
    int mUnk5C;                 // 0x5C
    int mUnk60;                 // 0x60
    int mUnk64;                 // 0x64 model
    int mUnk68;                 // 0x68 model
    PlayerAnimSet::Part* mUnk6C;// 0x6C parts of the current set
    int mUnk70;                 // 0x70
    int mUnk74;                 // 0x74
    int mUnk78;                 // 0x78
    int mUnk7C;                 // 0x7C
    int mUnk80;                 // 0x80
    int mUnk84;                 // 0x84
    int mUnk88;                 // 0x88
    u8 mUnk8C[0xBC - 0x8C];     // 0x8C
    int mUnkBC;                 // 0xBC
    int mUnkC0;                 // 0xC0
    int mUnkC4;                 // 0xC4
    int mUnkC8;                 // 0xC8 bone count
    u8 mUnkCC[0xD4 - 0xCC];     // 0xCC
    int mUnkD4;                 // 0xD4 animation
    u8 mUnkD8[0x11C - 0xD8];    // 0xD8
    int mUnk11C;                // 0x11C
    int mBoneCount120;          // 0x120
    u8 mUnk124[0x12C - 0x124];  // 0x124
    int mUnk12C;                // 0x12C animation
    u8 mUnk130[0x184 - 0x130];  // 0x130
    int mCamera;                // 0x184
    u8 mUnk188[0x1C0 - 0x188];  // 0x188
    PlaceF mUnk1C0;             // 0x1C0
    Vec3 mUnk1F0;               // 0x1F0
    u8 mUnk1FC[0x204 - 0x1FC];  // 0x1FC
    float mUnk204;              // 0x204
    u8 mUnk208[0x20C - 0x208];  // 0x208
    float mUnk20C;              // 0x20C
    u8 mUnk210[0x248 - 0x210];  // 0x210
    int mBody;                  // 0x248
    u8 mUnk24C[0x254 - 0x24C];  // 0x24C
    u32 mFlags254;              // 0x254
    u8 mUnk258[0x260 - 0x258];  // 0x258
    float mUnk260;              // 0x260
    u8 mUnk264[0x2F0 - 0x264];  // 0x264
    int mUnk2F0;                // 0x2F0
    int mPadState[4];           // 0x2F4 per pad
    u8 mUnk304[0x31C - 0x304];  // 0x304
    int mUnk31C;                // 0x31C button state (1: pressed, 3: held)
    u8 mUnk320[0x328 - 0x320];  // 0x320
    int mUnk328;                // 0x328 button state
    int mUnk32C;                // 0x32C button state
    u8 mUnk330[0x334 - 0x330];  // 0x330
    int mUnk334;                // 0x334
    u8 mUnk338[0x350 - 0x338];  // 0x338
    int mUnk350;                // 0x350 button state
    int mUnk354;                // 0x354
    int mUnk358;                // 0x358
    int mUnk35C;                // 0x35C
    int mUnk360;                // 0x360
    u8 mUnk364[0x380 - 0x364];  // 0x364
    int mUnk380;                // 0x380 button state
    u8 mUnk384[0x390 - 0x384];  // 0x384
    float mUnk390;              // 0x390
    float mUnk394;              // 0x394
    u8 mUnk398[0x584 - 0x398];  // 0x398
    u32 mFlags584;              // 0x584
    int mUnk588;                // 0x588
    int mUnk58C;                // 0x58C pad/controller number
    u8 mUnk590[4];              // 0x590
    float mUnk594;              // 0x594
    u8 mUnk598[0x5E4 - 0x598];  // 0x598
    int mUnk5E4;                // 0x5E4
    u8 mUnk5E8[0x5F0 - 0x5E8];  // 0x5E8
    u32 mUnk5F0;                // 0x5F0
    float mUnk5F4;              // 0x5F4
    float mUnk5F8;              // 0x5F8
    float mUnk5FC;              // 0x5FC
    u8 mUnk600[0x604 - 0x600];  // 0x600
    u8 mUnk604Info[0xC];        // 0x604
    float mUnk610;              // 0x610
    float mUnk614;              // 0x614 lowest allowed height
    float mUnk618;              // 0x618
    u8 mUnk61C[0x62C - 0x61C];  // 0x61C
    int mUnk62C;                // 0x62C
    float mUnk630;              // 0x630
    int mUnk634;                // 0x634
    u8 mUnk638[0x63C - 0x638];  // 0x638
    int mUnk63C;                // 0x63C
    u8 mUnk640[0x644 - 0x640];  // 0x640
    int mUnk644;                // 0x644
    u8 mUnk648[0x64C - 0x648];  // 0x648
    float mUnk64C;              // 0x64C
    Vec3 mUnk650;               // 0x650
    u8 mUnk65C[0x67C - 0x65C];  // 0x65C
    Vec3 mUnk67C;               // 0x67C
    Vec3 mUnk688;               // 0x688
    IVec3 mUnk694;              // 0x694
    u8 mUnk6A0[0x6E4 - 0x6A0];  // 0x6A0
    float mUnk6E4;              // 0x6E4
    u8 mUnk6E8[0x718 - 0x6E8];  // 0x6E8
    float mUnk718;              // 0x718
    u8 mUnk71C[0x72C - 0x71C];  // 0x71C
    float mUnk72C;              // 0x72C
    u8 mUnk730[0x734 - 0x730];  // 0x730
    float mUnk734;              // 0x734
    PlayerTuning* mUnk738;      // 0x738
    int mUnk73C;                // 0x73C
    u8 mUnk740[0x74C - 0x740];  // 0x740
    int mUnk74C;                // 0x74C
    int mUnk750;                // 0x750
    Actor*mUnk754;              // 0x754
    PlaceF mUnk758;             // 0x758
    float mUnk788;              // 0x788
    float mUnk78C;              // 0x78C
    float mUnk790;              // 0x790
    u8 mUnk794[0x7A4 - 0x794];  // 0x794
    int mMode;                  // 0x7A4
    int mUnk7A8;                // 0x7A8 next action mode
    u8 mUnk7AC[0x7B4 - 0x7AC];  // 0x7AC
    u32 mState;                 // 0x7B4
    u8 mUnk7B8[0x7CC - 0x7B8];  // 0x7B8
    int mUnk7CC;                // 0x7CC
    int mUnk7D0;                // 0x7D0
    u8 mUnk7D4[0x7E0 - 0x7D4];  // 0x7D4
    int mUnk7E0;                // 0x7E0
    u8 mUnk7E4[0x7F0 - 0x7E4];  // 0x7E4
    int mUnk7F0;                // 0x7F0
    u8 mUnk7F4[0x7FC - 0x7F4];  // 0x7F4
    float mUnk7FC;              // 0x7FC
    u8 mUnk800[0x818 - 0x800];  // 0x800
    int (*mUnk818)(Actor*);     // 0x818
    u8 mUnk81C[0x8F8 - 0x81C];  // 0x81C
    int mUnk8F8;                // 0x8F8
    u8 mUnk8FC[0x908 - 0x8FC];  // 0x8FC
    u32 mUnk908;                // 0x908 (in hosts of kind 0x13)
    u8 mUnk90C[0x960 - 0x90C];  // 0x90C
    int mUnk960;                // 0x960
    int mUnk964;                // 0x964
    u8 mUnk968[0x970 - 0x968];  // 0x968
    float mUnk970;              // 0x970
    int mUnk974;                // 0x974
    int mUnk978;                // 0x978
    u8 mUnk97C[0x9DC - 0x97C];  // 0x97C
    int mUnk9DC;                // 0x9DC
    u32 mUnk9E0;                // 0x9E0
    int mUnk9E4;                // 0x9E4
    u32 mUnk9E8;                // 0x9E8 menu opened after the death (0, 1: default)
    u8 mUnk9EC[0x9F0 - 0x9EC];  // 0x9EC
    SBox* mBoneBoxes;           // 0x9F0
    IBox mUnk9F4;               // 0x9F4
    IBox mUnkA0C;               // 0xA0C
    IBox mUnkA24;               // 0xA24
    u8 mUnkA3C[0x3C];           // 0xA3C zone
    u8 mUnkA78[0x1278 - 0xA78];  // 0xA78
    Actor* mUnk1278;            // 0x1278 object in reach that can be possessed
    int mUnk127C;               // 0x127C
    int mUnk1280;               // 0x1280
    int mUnk1284;               // 0x1284 model
    PlayerTargetIds* mUnk1288;  // 0x1288
    u8 mUnk128C[0x12B0 - 0x128C];// 0x128C
    int mUnk12B0;               // 0x12B0
    int mUnk12B4;               // 0x12B4
    int mUnk12B8[40];           // 0x12B8 more model nodes
    int mUnk1358[42];           // 0x1358
    int mUnk1400;               // 0x1400
    char* mBone1404;            // 0x1404
    char* mBone1408;            // 0x1408
    char* mBone140C;            // 0x140C
    char* mBone1410;            // 0x1410
    char* mBone1414;            // 0x1414
    char* mBone1418;            // 0x1418
    char* mBone141C;            // 0x141C
    Placement mUnk1420;         // 0x1420
    PlaceF mUnk1450;            // 0x1450
    Vec3 mUnk1480;              // 0x1480
    Vec3 mUnk148C;              // 0x148C
    Vec3 mUnk1498;              // 0x1498
    int mUnk14A4;               // 0x14A4
    int mHud;                   // 0x14A8
    int mUnk14AC;               // 0x14AC
    int mUnk14B0;               // 0x14B0
    int mUnk14B4;               // 0x14B4
    int mUnk14B8;               // 0x14B8
    int mFontA;                 // 0x14BC
    int mFontB;                 // 0x14C0
    float mUnk14C4;             // 0x14C4 blur shown (moves towards 0x14C8)
    float mUnk14C8;             // 0x14C8
    int mFontC;                 // 0x14CC
    int mFontD;                 // 0x14D0
    int mUnk14D4;               // 0x14D4
    int mUnk14D8;               // 0x14D8
    float mUnk14DC;             // 0x14DC focus effect shown (moves towards 0x14E0)
    float mUnk14E0;             // 0x14E0
    float mUnk14E4;             // 0x14E4 weather fade shown (moves towards 0x14E8)
    float mUnk14E8;             // 0x14E8
    float mUnk14EC;             // 0x14EC size of the shake of the font 0x14B4
    float mUnk14F0;             // 0x14F0 its time left
    int mUnk14F4;               // 0x14F4
    int mUnk14F8;               // 0x14F8
    float mUnk14FC;             // 0x14FC
    float mUnk1500;             // 0x1500
    float mUnk1504;             // 0x1504
    int mUnk1508;               // 0x1508 HUD element
    u8 mUnk150C[0x1514 - 0x150C];  // 0x150C
    u32 mUnk1514;               // 0x1514
    u8 mUnk1518[0x155C - 0x1518];  // 0x1518
    float mUnk155C;             // 0x155C
    u8 mUnk1560[0x15EC - 0x1560];// 0x1560
    int mUnk15EC;               // 0x15EC
    u8 mUnk15F0[0x1BA0 - 0x15F0];// 0x15F0
    Actor* mUnk1BA0;            // 0x1BA0
    int mUnk1BA4;               // 0x1BA4
    Vec3 mUnk1BA8;              // 0x1BA8
    float mUnk1BB4;             // 0x1BB4
    Vec3 mUnk1BB8;              // 0x1BB8
    Vec3 mUnk1BC4;              // 0x1BC4
    Quat mUnk1BD0;              // 0x1BD0
    Quat mUnk1BE0;              // 0x1BE0
    Quat mUnk1BF0;              // 0x1BF0
    int mUnk1C00;               // 0x1C00
    Vec3 mUnk1C04;              // 0x1C04
    IVec3 mUnk1C10;             // 0x1C10
    Vec3 mUnk1C1C[4];           // 0x1C1C Bezier control points
    Vec3* mUnk1C4C;             // 0x1C4C points of the path
    int mUnk1C50;               // 0x1C50 their count
    u8 mUnk1C54[0x1C5C - 0x1C54];// 0x1C54
    void (*mUnk1C5C)(Actor*, int);// 0x1C5C
    int mUnk1C60;               // 0x1C60
    int mUnk1C64;               // 0x1C64
    int mUnk1C68;               // 0x1C68
    int mUnk1C6C;               // 0x1C6C
    int mUnk1C70;               // 0x1C70
    int mUnk1C74;               // 0x1C74
    int mUnk1C78;               // 0x1C78
    int mUnk1C7C;               // 0x1C7C
    int mUnk1C80;               // 0x1C80
    int mUnk1C84;               // 0x1C84
    int mUnk1C88;               // 0x1C88
    int mUnk1C8C;               // 0x1C8C
    int mUnk1C90;               // 0x1C90
    int mUnk1C94;               // 0x1C94
    int mUnk1C98;               // 0x1C98
    int mUnk1C9C;               // 0x1C9C
    int mUnk1CA0;               // 0x1CA0
    int mUnk1CA4;               // 0x1CA4
    int mUnk1CA8;               // 0x1CA8
    int mUnk1CAC;               // 0x1CAC
    int mUnk1CB0;               // 0x1CB0
    int mUnk1CB4;               // 0x1CB4
    u8 mUnk1CB8[0x1CBC - 0x1CB8];  // 0x1CB8
    int mUnk1CBC;               // 0x1CBC
    u8 mUnk1CC0[0x1CC4 - 0x1CC0];// 0x1CC0
    int mUnk1CC4;               // 0x1CC4
    u8 mUnk1CC8[0x1CCC - 0x1CC8];// 0x1CC8
    int mUnk1CCC;               // 0x1CCC
    u8 mUnk1CD0[0x1CD8 - 0x1CD0];  // 0x1CD0
    int mUnk1CD8;               // 0x1CD8
    float mUnk1CDC;             // 0x1CDC
    float mUnk1CE0;             // 0x1CE0
    u8 mUnk1CE4[4];             // 0x1CE4
    float mUnk1CE8;             // 0x1CE8 cursor (0..1 of the screen)
    float mUnk1CEC;             // 0x1CEC
    float mUnk1CF0;             // 0x1CF0
    float mUnk1CF4;             // 0x1CF4
    float mUnk1CF8;             // 0x1CF8
    float mUnk1CFC;             // 0x1CFC
    int mUnk1D00;               // 0x1D00
    PlayerAim mAim;             // 0x1D04
    u8 mUnk1D60[0x1D64 - 0x1D60];// 0x1D60
    Actor* mUnk1D64;            // 0x1D64
    Actor* mUnk1D68;            // 0x1D68
    Actor* mUnk1D6C;            // 0x1D6C
    u8 mUnk1D70[0x1D88 - 0x1D70];// 0x1D70
    int mUnk1D88;               // 0x1D88
    u8 mUnk1D8C[0x1D94 - 0x1D8C];// 0x1D8C
    int mUnk1D94;               // 0x1D94
    int mUnk1D98;               // 0x1D98
    u32 mUnk1D9C;               // 0x1D9C
    int mUnk1DA0;               // 0x1DA0
    u8 mUnk1DA4[0x1DA8 - 0x1DA4];// 0x1DA4
    int mAnimSet;               // 0x1DA8 currently active animation set
    u8 mUnk1DAC[0x1DB4 - 0x1DAC];// 0x1DAC
    u32 mUnk1DB4;               // 0x1DB4
    u32 mUnk1DB8;               // 0x1DB8
    u8 mUnk1DBC[0x1DC0 - 0x1DBC];// 0x1DBC
    int mUnk1DC0;               // 0x1DC0
    int mUnk1DC4;               // 0x1DC4
    u8 mUnk1DC8[0x1DCC - 0x1DC8];// 0x1DC8
    int mUnk1DCC;               // 0x1DCC
    u8 mUnk1DD0[0x2610 - 0x1DD0];  // 0x1DD0
    int mUnk2610;               // 0x2610
    int mUnk2614;               // 0x2614
    int mUnk2618;               // 0x2618
    int mUnk261C;               // 0x261C
    int mUnk2620;               // 0x2620
    float mUnk2624;             // 0x2624
    float mUnk2628;             // 0x2628
    float mUnk262C;             // 0x262C
    float mUnk2630;             // 0x2630
    float mUnk2634;             // 0x2634
    float mUnk2638;             // 0x2638
    float mUnk263C;             // 0x263C
    float mUnk2640;             // 0x2640
    float mUnk2644;             // 0x2644
    float mUnk2648;             // 0x2648
    float mUnk264C;             // 0x264C
    float mUnk2650;             // 0x2650
    float mUnk2654;             // 0x2654
    float mUnk2658;             // 0x2658
    float mUnk265C;             // 0x265C
    float mUnk2660;             // 0x2660
    u8 mUnk2664[0x2668 - 0x2664];  // 0x2664
    float mUnk2668;             // 0x2668
    float mUnk266C;             // 0x266C
    float mUnk2670;             // 0x2670
    float mUnk2674;             // 0x2674
    float mUnk2678;             // 0x2678
    float mUnk267C;             // 0x267C
    float mUnk2680;             // 0x2680
    float mUnk2684;             // 0x2684 time in the phase of the weather pulse
    int mUnk2688;               // 0x2688 its phase (0-3)
    float mUnk268C;             // 0x268C
    float mUnk2690;             // 0x2690 phase of the glow (-lbl_804D2740 to lbl_804D2740)
    float mUnk2694;             // 0x2694 struggle meter (0-1)
    float mUnk2698;             // 0x2698 its rise per press when empty
    float mUnk269C;             // 0x269C its rise per press when full
    float mUnk26A0;             // 0x26A0 its fall when empty
    float mUnk26A4;             // 0x26A4 its fall when full
    int mUnk26A8;               // 0x26A8
    int mUnk26AC;               // 0x26AC
    int mUnk26B0;               // 0x26B0
    float mUnk26B4;             // 0x26B4
    float mUnk26B8;             // 0x26B8
    float mUnk26BC;             // 0x26BC
    float mUnk26C0;             // 0x26C0
    PlayerAnimSet* mSet[2];     // 0x26C4
    int mUnk26CC;               // 0x26CC
    int mUnk26D0;               // 0x26D0
    float mUnk26D4;             // 0x26D4
    int mUnk26D8;               // 0x26D8
    float mUnk26DC;             // 0x26DC
    int mUnk26E0;               // 0x26E0
    Actor* mHost;               // 0x26E4
    u32 mUnk26E8;               // 0x26E8
    u8 mUnk26EC[0x2730 - 0x26EC];// 0x26EC
    float mUnk2730;             // 0x2730
    float mUnk2734;             // 0x2734
    int mUnk2738;               // 0x2738
    int mUnk273C;               // 0x273C
    int mUnk2740;               // 0x2740
    u8 mUnk2744[0x2768 - 0x2744];// 0x2744
    int mUnk2768;               // 0x2768
    u8 mUnk276C[0x278C - 0x276C];// 0x276C
    float mFov;                 // 0x278C
    float mFovTarget;           // 0x2790
    u32 mUnk2794;               // 0x2794
    int mUnk2798;               // 0x2798
    int mUnk279C;               // 0x279C gun effect
    float mUnk27A0;             // 0x27A0
    u8 mUnk27A4[0x27AC - 0x27A4];  // 0x27A4
    int mUnk27AC;               // 0x27AC
    int mUnk27B0;               // 0x27B0
    u8 mUnk27B4[0x27D0 - 0x27B4];// 0x27B4
    float mUnk27D0;             // 0x27D0 meter still to give back
    float mUnk27D4;             // 0x27D4
    float mBlurA;               // 0x27D8
    float mBlurB;               // 0x27DC
    float mBlurD;               // 0x27E0
    float mBlurC;               // 0x27E4
    Vec3 mUnk27E8;              // 0x27E8 where the last blur hit came from
    int mUnk27F4;               // 0x27F4 who caused it
    int mUnk27F8;               // 0x27F8
    int mUnk27FC;               // 0x27FC
};

extern Actor* lbl_804D43E0;  // array of players (0x2800 bytes each)
extern int lbl_804D43E4;  // number of players (0 = not running)
extern int lbl_804D43F0;
extern int lbl_804D4484;
extern int lbl_804D26FC;
extern int lbl_804D27F8;
extern const float lbl_804D6280;
extern const double lbl_804D6288;

#ifdef __cplusplus
extern "C" {
#endif
int SendMsg(int to, int msg, void* data);
void fn_800C5E00(int body, int a, int b, int c, int d);
int fn_800A1BC8(int a, int b, int c, int d, int e);
int fn_800C5E6C(void);
int fn_802A1E90(void);
void fn_80093478(int anim, int a);
void fn_8016EEF4(int a);
int fn_800F9614(int camera);
void fn_8010FB1C(float dt);
int fn_8004A370(Actor* p, float dt);
#ifdef __cplusplus
}
#endif
int HookFalse0(void);
int fn_8007EF48(int a, int b, const char* name, int c, int d, int e, int f, int g, int h, int i);
int AnimBankGetSetCount(int a, int b, int c);
void AnimUnref(int anim);
void CameraSetFov(int camera, float fov);
void FontRelease(int font);
struct Player;
int PlayerMeterFull(Player* p);
void FearRegionSetup(int a, Actor* p);

// Whether the player is inside a host (selects which animation set is current).
static inline int PlayerInHostInline(Actor* a)
{
    int r;
    if (a == 0 || lbl_804D43E4 == 0) {
        r = 0;
    } else if (a->mFlags & 0x200000) {
        r = 1;
    } else {
        r = 0;
    }
    return r;
}

// 0x80045EBC: clears the blur-hit state
extern "C" int fn_80045EBC(Actor* a)
{
    a->mFlags &= ~2;
    a->mFlags &= ~0x20000000;
    a->mUnk27F4 = -1;
    return 1;
}

// Whether the player's host can show the blur of a hit (retail repeats this test, joined to 1 or 0, in
// fn_80045EE4 and fn_80058688).
static inline int HostAllowsBlur(Actor* p)
{
    if (PlayerInHostInline(p) == 1 && (int)(p->mHost->mId >> 24) != 1 && p->mSet[1]->mHash != 0x1091C &&
        p->mSet[1]->mHash != 0xA7F71344 && p->mSet[1]->mHash != 0x4624485 && p->mSet[1]->mHash != 0x13C05 &&
        p->mSet[1]->mHash != 0xE0AB9B4F && p->mSet[1]->mHash != 0xFFF5 && p->mSet[1]->mHash != 0x745A81AE &&
        p->mSet[1]->mHash != 0x8FA80B9E && p->mSet[1]->mHash != 0xBE90C1A && p->mSet[1]->mHash != 0x80F3B697 &&
        p->mSet[1]->mHash != 0xF63E7769 && p->mSet[1]->mHash != 0x8C3E2D96) {
        return 1;
    }
    return 0;
}

// 0x80045EE4: starts a blur-hit reaction unless the host kind or state forbids it
extern "C" int fn_80045EE4(float a, float b, float c, float d, float e, Actor* p)
{
    if (!HostAllowsBlur(p)) {
        return 0;
    }
    fn_800C5E00(p->mBody, 1, (int)d, (int)e, 0);
    fn_8007EF48(p->mBody, 1, "Blur Hit", 0, 0, 0, 0, 0, 0, (int)p);
    p->mFlags |= 2;
    p->mFlags |= 0x20000000;
    p->mState |= 0x40000;
    p->mState &= ~0x1000;
    p->mBlurA = a;
    p->mBlurB = c;
    p->mBlurC = b;
    p->mBlurD = c;
    return 1;
}

// 0x800460CC: switches the active animation set (releases the old set's animations, takes the new one's)
extern "C" void fn_800460CC(Actor* a, u32 set)
{
    int cur = a->mAnimSet;
    if (cur != set) {
        int i;
        int n;
        if (cur != 0 && a->mMode != 0xC && cur != 0) {
            n = AnimBankGetSetCount(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, cur);
            for (i = 0; i < n; i++) {
                AnimUnref(fn_800A1BC8(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, a->mAnimSet, i, 0));
            }
            a->mAnimSet = 0;
        }
        n = AnimBankGetSetCount(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, set);
        if (n > 0) {
            for (i = 0; i < n; i++) {
                fn_80093478(fn_800A1BC8(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, set, i, 0), 1);
            }
            a->mAnimSet = set;
        }
    }
}

// 0x800462C8: releases the active animation set
extern "C" void fn_800462C8(Actor* a)
{
    int i;
    int n;
    if (a->mMode == 0xC) {
        return;
    }
    if (a->mAnimSet != 0) {
        n = AnimBankGetSetCount(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, a->mAnimSet);
        for (i = 0; i < n; i++) {
            AnimUnref(fn_800A1BC8(0x3506D0CE, a->mSet[PlayerInHostInline(a)]->mBank, a->mAnimSet, i, 0));
        }
        a->mAnimSet = 0;
    }
}

// 0x800463F0
extern "C" int fn_800463F0(void)
{
    return lbl_804D27F8;
}

// 0x800463F8: eases the field of view towards its target
extern "C" void fn_800463F8(float dt, Actor** pp)
{
    Actor* a;
    dt = 0.05f * dt;
    a = *pp;
    if (a->mFov < a->mFovTarget) {
        a->mFov += dt;
        if (a->mFov > a->mFovTarget) {
            a->mFov = a->mFovTarget;
        }
    } else {
        a->mFov -= dt;
        if (a->mFov < a->mFovTarget) {
            a->mFov = a->mFovTarget;
        }
    }
    CameraSetFov(a->mCamera, (float)(int)a->mFov);
}

// Data the host kinds expose that the player reads (host kind 1 at 0x84, kind 0x13 at 0xC4).
struct HostKind1 {
    u32 mUnk00;       // 0x00 name hash
    u32 mHash;        // 0x04
    u8 mUnk08[0x1C - 0x08];
    u32 mUnk1C;       // 0x1C name hash
    u8 mUnk20[0x44 - 0x20];
    float mFov;       // 0x44
    u8 mUnk48[4];     // 0x48
    float mUnk4C;     // 0x4C
    u8 mUnk50[0x68 - 0x50];
    float mUnk68;     // 0x68
    float mUnk6C;     // 0x6C
    float mUnk70;     // 0x70
    float mUnk74;     // 0x74
    float mUnk78;     // 0x78
    float mUnk7C;     // 0x7C
    u8 mUnk80[0xE4 - 0x80];
    int mUnkE4;       // 0xE4 model file
    int mUnkE8;       // 0xE8 model file
};
struct HostKind19 {
    u32 mHash;        // 0x00
    u8 mUnk04[0x104 - 0x04];
    int mFov;
};
struct HostObj {
    u8 mUnk00[0x38];
    u32 mId;
    u8 mUnk3C[4];            // 0x3C
    IBox* mUnk40;            // 0x40
    u8 mUnk44[0x50 - 0x44];
    IBox mUnk50;             // 0x50 (kind 1)
    u8 mUnk68[0x84 - 0x68];
    HostKind1* mKind1;
    u32* mKind88;            // 0x88 (kind 1) starts with a name hash
    u8 mUnk8C[0x90 - 0x8C];
    int mModel90;            // 0x90 (kind 1)
    u8 mUnk94[0xC4 - 0x94];
    HostKind19* mKind19;     // 0xC4
    u32* mKind;              // 0xC8 name hash of the host
    int mModelCC;            // 0xCC
    u8 mUnkD0[0xE8 - 0xD0];
    PlayerAnimSet::Part* mPartsE8;// 0xE8
    u8 mUnkEC[0x270 - 0xEC];
    u8 mConditions[4];       // 0x270 (kind 0x13; larger)
};

// Keyed query with an integer reply (message 0x41E).
static inline void QueryInt(int target, u32 hash, int* out)
{
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
}

// Keyed command with an integer argument (message 0x41D).
static inline void SendInt(int target, u32 hash, int value)
{
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    SendMsg(target, 0x41D, &q);
}

// Message 0x2400 to the level: where a player stands.
struct PlayerPosMsg {
    int mUnk0;     // 0x00
    u32 mArg;      // 0x04
    int mUnk8;     // 0x08
    int* mPos;     // 0x0C
    int mResult;   // 0x10
    int mUnk14[3]; // 0x14
};

// fn_800495BC's body: retail repeats the message inside fn_800464A0, which comes before it.
static inline void AskPlayerSlot(Actor* a, u32 arg, int* out)
{
    PlayerPosMsg m;
    m.mArg = arg;
    m.mPos = (int*)((u8*)a + 0x24);
    if (out != 0 && *out == -1) {
        SendMsg(0x23000000, 0x2400, &m);
        *out = m.mResult;
    } else if (out == 0) {
        SendMsg(0x23000000, 0x2400, &m);
    }
}

// Where the player should end up (read back from the previous host).
struct PlayerReturnInfo {
    Actor* mActor;    // 0x00
    int mFlags;       // 0x04: 1 = position, 2 = angles, 4 = from a bone of mTarget
    int mTarget;      // 0x08
    int mUnk0C;       // 0x0C
    IVec3 mPos;       // 0x10
    IVec3 mRot;       // 0x1C
};

// The ghost's record of a possession (the player holds it at 0x26E0).
struct GhostSlot {
    Actor* mPlayer;    // 0x00
    Actor* mHost;      // 0x04
    u8 mUnk08[0x0C - 0x08];
    PlayerAnimSet* mSet;// 0x0C the host's animation set
    u8 mUnk10[0x78 - 0x10];
    int mUnk78;        // 0x78
    u8 mUnk7C[0x84 - 0x7C];
    int mUnk84;        // 0x84 the host's animations are loaded
};

// Message 0x40D sent to a player.
struct PlayerMsg40D {
    Actor* mFrom;      // 0x00
    int mUnk04;        // 0x04
    int mUnk08;        // 0x08
    int mUnk0C;        // 0x0C
};

struct Hud;
struct HudElem;
struct ExtraHolder;
struct SoundSlots;
struct Player;
float MusicProgress(void);
extern "C" void* fn_800F94C8(int camera);
extern "C" PlaceF* fn_800C6510(void* camera);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
extern "C" void fn_8009F190(IVec3* out, void* src);
void VecSwapXY2(IVec3* dst, IVec3* src);
int ActorPlayAnim(int actor, u32 anim, int arg);
int AssetFind(u32 table, u32 key);
extern "C" void fn_8005B3EC(Actor* p, int asset, int a);
extern "C" int fn_800F7C64(int emitter, int hash);
void MineSetStateByOwner(int owner, int value);
extern "C" void fn_80050EB0(Actor* p);
extern "C" void fn_80168B70(int a, int b, int c, int d, int e, int f);
extern "C" int fn_800758E4(Actor* p, void* a, int b, float dt);
void CameraActivate(u32 handle, int body);
void VFree(void* p);
extern "C" void fn_800390F4(int model);
extern "C" void fn_80090D6C(int anim);
extern "C" int fn_802A1D04(void);
void ItemColorApply(int handle, int color, int variant);
extern "C" void fn_80090DF8(int handle, int b);
void AnimBankUnref(u32 id, u32 anims);
void ModelFreeIds(short* ids, int count);
extern "C" int fn_800F81EC(int emitter);
extern "C" int fn_800F8130(int emitter, int i);
void Fn800F7F5C(int emitter, int id, int msg, int arg, void* info, float dt);
extern "C" void fn_8000F60C(int handle);
extern "C" IBox* fn_8003A18C(int model);
extern "C" IBox* fn_8003A1C0(int model);
SBox* ModelBoneBoxes(int model);
int ModelBoneCount(int model);
extern "C" int fn_80037C20(int model);
float ModelBoneMotionZ(int model);
int Fn800DF814(u32 table, int key);
void ActorGetMatrix(Mtx34* m, const Actor* a);
int ModelAnimate(int model, char* bone, int a);
void ModelSetMatrix(int model, Mtx34* m, char* bone);
void PlayerCallCallback824(void* owner);
int PlayerSetSlotCallbacks(void* owner, int kind, const void* id);
void PlayerApplyHeldSlotState(void* p);
extern "C" void fn_80090390(int a, int b);
extern "C" void fn_80064EE4(SoundSlots* s);
extern "C" void fn_80027690(int handle);
extern "C" void fn_80007244(float f);
extern "C" void fn_8010FE64(Actor* p, int hash);
void HudElemInit(Hud* hud, HudElem* elem);
extern "C" void fn_801E45C4(Actor* p);
void WeatherSetByTypeId(int id, int a, int type);
void ExtraTrailClear(ExtraHolder* holder);
void ExtraTrailInit(ExtraHolder* holder, unsigned long a, unsigned long b, char* data, unsigned long hash);
extern "C" int fn_8021284C(u32 handle);
extern "C" void fn_801E3714(float t);
extern const float lbl_804D629C;
extern int lbl_804D446C;
extern PlayerTuning* lbl_804D4488;  // one record per kind of host
extern u32 lbl_804D448C;
extern float lbl_804D2800;
extern float lbl_804D43FC;
extern float lbl_804D4400;
extern float lbl_804D4404;
extern float lbl_804D4408;
extern float lbl_804D440C;
extern float lbl_804D4410;
extern float lbl_804D4414;
extern float lbl_804D4418;
extern float lbl_804D441C;
extern float lbl_804D4420;
extern float lbl_804D4424;
extern float lbl_804D4428;
extern float lbl_804D442C;
extern float lbl_804D4430;
extern float lbl_804D4434;
extern float lbl_804D4438;
extern float lbl_804D443C;
extern float lbl_804D4440;
extern float lbl_804D4444;
extern float lbl_804D4448;
extern float lbl_804D444C;
extern float lbl_804D4450;

// Record of a body model node (0x1C bytes).
struct PlayerModelNode {
    u8 mUnk00[0x10];  // 0x00
    Vec3 mPos;        // 0x10
};

// Bounds and bone data of the two current models. Retail repeats this block and the next two in fn_800464A0 and
// fn_80047270.
static inline void ReadModelBounds(Actor* p)
{
    p->mUnkA0C = *fn_8003A18C(p->mModel58);
    p->mBoneBoxes = ModelBoneBoxes(p->mModel58);
    p->mBoneCount120 = ModelBoneCount(p->mModel58);
    p->mUnk1CBC = fn_80037C20(p->mModel58);
    p->mUnk64C = ModelBoneMotionZ(p->mModel58);
    p->mUnk9F4 = *fn_8003A18C(p->mModel54);
    p->mUnkA24 = *fn_8003A1C0(p->mModel54);
    p->mUnkC8 = ModelBoneCount(p->mModel54);
}

// Copies the first player's tuning record to the file's globals.
static inline void CopyTuning(void)
{
    lbl_804D440C = lbl_804D43E0->mUnk738->mUnk28;
    lbl_804D4410 = lbl_804D43E0->mUnk738->mUnk2C;
    lbl_804D4414 = lbl_804D43E0->mUnk738->mUnk18;
    lbl_804D4408 = lbl_804D43E0->mUnk738->mUnk30;
    lbl_804D43FC = lbl_804D43E0->mUnk738->mUnk40;
    lbl_804D4400 = lbl_804D43E0->mUnk738->mUnk44;
    lbl_804D4404 = lbl_804D43E0->mUnk738->mUnk48;
    lbl_804D4418 = lbl_804D43E0->mUnk738->mUnk74;
    lbl_804D441C = lbl_804D43E0->mUnk738->mUnk78;
    lbl_804D4420 = lbl_804D43E0->mUnk738->mUnk7C;
    lbl_804D4424 = lbl_804D43E0->mUnk738->mUnk08;
    lbl_804D4428 = lbl_804D43E0->mUnk738->mUnk0C;
    lbl_804D442C = lbl_804D43E0->mUnk738->mUnk10;
    lbl_804D4430 = lbl_804D43E0->mUnk738->mUnk14;
    lbl_804D4434 = lbl_804D43E0->mUnk738->mUnk1C;
    lbl_804D4438 = lbl_804D43E0->mUnk738->mUnk20;
    lbl_804D443C = lbl_804D43E0->mUnk738->mUnk24;
    lbl_804D4440 = lbl_804D43E0->mUnk738->mUnk80;
    lbl_804D4444 = lbl_804D43E0->mUnk738->mUnk84;
    lbl_804D4448 = lbl_804D43E0->mUnk738->mUnk68;
    lbl_804D444C = lbl_804D43E0->mUnk738->mUnk6C;
    lbl_804D4450 = lbl_804D43E0->mUnk738->mUnk70;
}

// Points the player at its tuning record.
static inline void LoadTuning(Actor* p, int record)
{
    int index = Fn800DF814(0x92D268F0, record);
    p->mUnk738 = &lbl_804D4488[index];
    CopyTuning();
}

// Height of the view above the player's origin, from two nodes of the weapon model.
static inline void ReadViewOffset(Actor* p, u8* table, PlaceF* m)
{
    Vec3* to;
    Vec3* from;
    from = &m->pos;
    to = from;
    if (table[p->mUnk12B4] != 0xFF) {
        to = &((PlayerModelNode*)p->mBone140C)[table[p->mUnk12B4]].mPos;
    }
    if (table[p->mUnk12B0] != 0xFF) {
        from = &((PlayerModelNode*)p->mBone140C)[table[p->mUnk12B0]].mPos;
    }
    p->mUnk1480.x = to->x - from->x;
    p->mUnk1480.y = to->y - from->y;
    p->mUnk1480.z = to->z - from->z;
    p->mUnk1480.x = 0.0f;
    p->mUnk1480.y = 0.0f;
    p->mUnk148C.x = p->mUnk1480.x;
    p->mUnk148C.y = p->mUnk1480.y;
    p->mUnk148C.z = p->mUnk1480.z;
    p->mUnk148C.z += -p->mUnkA0C.min.z;
    u32 hash = p->mSet[PlayerInHostInline(p)]->mHash;
    if (hash == 0x04624485 || hash == 0x13C05 || hash == 0xE0AB9B4F || hash == 0xFFF5) {
        p->mUnk148C.z += 50.0;
    }
    p->mUnk1498.x = p->mUnk148C.x;
    p->mUnk1498.y = p->mUnk148C.y;
    p->mUnk1498.z = p->mUnk148C.z;
}

// fn_800498D0's body: retail repeats it inside fn_80047270, which comes before it.
static inline u32 PlayerActorId(Actor* a)
{
    int i = a - lbl_804D43E0;
    if (i >= 0 && i < lbl_804D43E4) {
        return (i & 0xFFFFFF) | 0x2000000;
    }
    return 0xFFFFFFFF;
}

// 0x800464A0: leaves the host: tells it, releases the host's animation set and models and goes back to the ghost's own
extern "C" void fn_800464A0(GhostSlot* ghost)
{
    PlayerReturnInfo place;
    Placement view;
    Mtx34 mtx;
    Msg400 state;
    struct {
        Actor* mFrom;
        int mUnk04[3];
    } leave;
    IVec3 angles;
    PlayerMsg40D m;
    Actor* p = ghost->mPlayer;
    Actor* host = ghost->mHost;
    int emitter;
    int unused;
    int i;
    if (lbl_804D446C != 0) {
        p->mUnk1500 = 6800.0f * (1.0003f * MusicProgress());
    }
    if (p->mSet != 0 && p->mSet[1] != 0 && p->mSet[1]->mHash != 0x90663AD4) {
        fn_8009F190(&angles, p);
    } else {
        PlaceF* camera = fn_800C6510(fn_800F94C8(p->mCamera));
        PlacementToMatrix((Mtx34*)&view, camera);
        fn_8009F190(&angles, &view);
    }
    VecSwapXY2(&place.mRot, &angles);
    place.mPos.x = ((Placement*)p)->pos.x;
    place.mPos.y = ((Placement*)p)->pos.y;
    place.mPos.z = ((Placement*)p)->pos.z;
    place.mFlags = 3;
    if (ActorPlayAnim(ghost->mHost->mId, 0xFB2744AA, ghost->mPlayer->mId) == 0 &&
        (int)(ghost->mPlayer->mId >> 24) == 2 && ghost->mPlayer->mUnk738->mUnk08 > 0.0f) {
        SendMsg(ghost->mHost->mId, 0xC07, &place);
    }
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x50EC64DA), 1);
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x098E3BF0), 1);
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    QueryInt(p->mId, 0xDFF3097A, &unused);
    if (fn_800F7C64(emitter, 0x5FC4CF74) != 0 || fn_800F7C64(emitter, 0x78DE5990) != 0) {
        MineSetStateByOwner(p->mHost->mId, p->mHost->mId);
    }
    fn_800462C8(p);
    CameraSetFov(p->mCamera, lbl_804D629C);
    p->mFov = p->mFovTarget = lbl_804D629C;
    p->mFlags &= ~0x200000;
    p->mState &= ~0x1000000;
    p->mState &= ~0x80000;
    p->mState &= ~0x10000000;
    fn_80050EB0(p);
    fn_80168B70(0x100, -0x8C, 0xB98, -0x1BE, 0, 0);
    p->mUnk634 = fn_800758E4(p, p->mUnk604Info, 0, 100.0f);
    p->mUnk630 = p->mUnk614;
    SendMsg(p->mHost->mId, 0x401, &state);
    if (!(p->mUnk2730 <= 0.0f) || ActorPlayAnim(p->mHost->mId, 0xE9FE6189, 0) == 0) {
        m.mFrom = ghost->mPlayer;
        m.mUnk04 = 0;
        m.mUnk08 = 0x1000002;
        ghost->mPlayer->mHandler(0x40D, &m);
    }
    switch ((int)(ghost->mHost->mId >> 24)) {
    case 0x13: {
        QueryMsg q;
        if (p->mUnk2798 == -1) {
            leave.mUnk04[0] = 1;
            SendMsg(ghost->mHost->mId, 0xC00, &leave);
        }
        q.hash = 0x08783452;
        *(int*)&q.result = (u8)(p->mUnk7D0 == 0);
        SendMsg(ghost->mHost->mId, 0x41D, &q);
        break;
    }
    case 2: {
        PlayerMsg40D m;
        m.mFrom = ghost->mHost;
        m.mUnk04 = 0;
        m.mUnk08 = 2;
        ghost->mHost->mHandler(0x40D, &m);
        host->mFlags &= ~0x188;
        host->mUnk2794 = 0;
        CameraActivate(p->mCamera, host->mBody);
        break;
    }
    case 1: {
        struct {
            Actor* mFrom;
            int mUnk04[3];
        } done;
        leave.mUnk04[0] = 1;
        SendMsg(ghost->mHost->mId, 0xC00, &leave);
        done.mUnk04[0] = 0;
        SendMsg(ghost->mHost->mId, 6, &done);
        if (p->mBone1418 != 0) {
            VFree(p->mBone1418);
            p->mBone1418 = 0;
            fn_800390F4(p->mUnk64);
            p->mUnk64 = -1;
        }
        fn_80090D6C(p->mUnk12C);
        if (p->mBone141C != 0) {
            VFree(p->mBone141C);
            p->mBone141C = 0;
            fn_800390F4(p->mUnk68);
            p->mUnk68 = -1;
        }
        break;
    }
    }
    if (fn_802A1D04() != 0) {
        ItemColorApply(p->mModel58, p->mModel54, -1);
    }
    fn_800390F4(p->mModel54);
    p->mModel54 = p->mUnk5C;
    p->mModel58 = p->mUnk60;
    p->mUnk6C = p->mSet[0]->mParts;
    fn_80090DF8(p->mUnk7C, p->mModel54);
    fn_80090DF8(p->mUnkD4, p->mModel58);
    if (p->mSet[1] != 0) {
        short ids[11];
        AnimBankUnref(p->mSet[1]->mUnk14, p->mSet[1]->mUnk18);
        AnimBankUnref(p->mSet[1]->mUnk14, p->mSet[1]->mUnk1C);
        AnimBankUnref(p->mSet[1]->mUnk14, p->mSet[1]->mUnk24);
        ghost->mUnk84 = 0;
        for (i = 0; i < 11; i++) {
            if (p->mSet[1]->mParts[i].mModel >= 0) {
                ids[i] = p->mSet[1]->mParts[i].mModel;
            } else {
                ids[i] = -1;
            }
        }
        ModelFreeIds(ids, 11);
        if ((int)(ghost->mHost->mId >> 24) == 1) {
            short id = ((HostObj*)p->mHost)->mKind1->mUnkE4;
            if (id != 0) {
                ModelFreeIds(&id, 1);
            }
            id = ((HostObj*)p->mHost)->mKind1->mUnkE8;
            if (id != 0) {
                ModelFreeIds(&id, 1);
            }
        }
    }
    for (i = 0; i < fn_800F81EC(emitter); i++) {
        Fn800F7F5C(emitter, fn_800F8130(emitter, i), 0xE452286F, p->mId, 0, 0.0f);
    }
    if (p->mSet[1] != 0 && p->mSet[1]->mUnk130 != 0) {
        fn_8000F60C(AssetFind(0xF2E2BEB8, p->mSet[1]->mUnk130));
    }
    if (p->mBone1408 != 0) {
        VFree(p->mBone1408);
        p->mBone1408 = 0;
    }
    if (p->mBone1414 != 0) {
        VFree(p->mBone1414);
        p->mBone1414 = 0;
    }
    p->mUnk1400 = (int)p->mBone1404;
    p->mBone140C = p->mBone1410;
    ReadModelBounds(p);
    LoadTuning(p, p->mSet[0]->mUnk04);
    p->mUnk718 = 0.0f;
    ActorGetMatrix(&mtx, p);
    u8* table = (u8*)ModelAnimate(p->mModel58, p->mBone140C, 1);
    ModelSetMatrix(p->mModel58, &mtx, p->mBone140C);
    ReadViewOffset(p, table, (PlaceF*)&mtx);
    AskPlayerSlot(p, lbl_804D448C, 0);
    PlayerCallCallback824(p);
    PlayerSetSlotCallbacks(p, 2, p->mSet[0]->mUnk174);
    PlayerApplyHeldSlotState(p);
    fn_80090390(p->mUnk7C, 0);
    fn_80064EE4((SoundSlots*)&p->mUnk7C);
    if (p->mUnk1CCC != -1) {
        fn_80027690(p->mUnk1CCC);
        p->mUnk1CCC = -1;
    }
    fn_80007244(1.0f);
    fn_8010FE64(p, 0x2D3432C);
    HudElemInit((Hud*)p, (HudElem*)&p->mUnk1508);
    fn_801E45C4(p);
    WeatherSetByTypeId(p->mBody, 1, 0x24A738);
    SendInt(p->mId, 0x48194A0B, 1);
    p->mUnk610 = ((Placement*)p)->pos.z - p->mUnk64C;
    p->mUnk634 = fn_800758E4(p, p->mUnk604Info, 0, 100.0f);
    PlayerModelNode* root = (PlayerModelNode*)p->mBone140C;
    root->mPos.x = ((Placement*)p)->pos.x;
    root->mPos.y = ((Placement*)p)->pos.y;
    root->mPos.z = ((Placement*)p)->pos.z;
    p->mUnk67C.z = p->mUnk63C + (p->mUnk610 + p->mUnk64C);
    p->mSet[1] = 0;
    p->mUnk2618 = AssetFind(0xD9044CBB, p->mSet[0]->mUnk144);
    ExtraTrailClear((ExtraHolder*)&p->mUnk27B0);
    ExtraTrailInit((ExtraHolder*)&p->mUnk27B0, p->mId, p->mModel58, p->mBone140C, 0);
    fn_8021284C(p->mId);
    fn_801E3714(lbl_804D2800);
}

struct ZoneDash;
extern "C" int fn_800F7994(int id, u32 hash);
extern "C" int fn_800391DC(int id);
extern "C" void fn_801E46A0(Actor* p);
extern "C" void fn_80283DC4(u32 event);
extern "C" void fn_80283A44(u32 event);
extern "C" int fn_8020D4BC(Actor* host);
extern "C" void fn_800A1860(u32 id, u32 anims);
extern "C" void fn_8000F874(int handle);
extern "C" int FxStart(void* fx, int a, int b);
extern "C" PlaceF* fn_800C6414(int view);
extern "C" void fn_800A025C(Vec3* out, void* m, int row);
extern "C" int fn_80027A8C(float spread, int owner, Vec3* pos, Vec3* dir, Vec4* color, int delay, u32 flags);
extern "C" int fn_801E5B3C(int owner, int key, int life, u8 r, u8 g, u8 b);
extern "C" void fn_80064F24(SoundSlots* s, int a, int b, int c);
extern "C" void fn_800534C4(Actor* p);
void GunDestroyLiveEffect(unsigned long id);
void GunDestroyEffectSlot(unsigned long id);
void PlayerSetTurnPreset(Player* p, int mode);
void ZoneDashInit(ZoneDash* dash);
void ModelNodeSetup(int a, int b, int c, int d);
void CameraDeactivate(u32 handle, int body);
void* VAlloc(int size);
void ModelLoadIds(short* ids, int count);
int PlayerTeam(int handle);
void FixedToRad(Vec3* out, const IVec3* in);
void PlayerCallCallback81c(void* owner);
void PlayerSetHeldSlotIndex(void* owner, int slot);
int ModelNodeSetupByNameIndex(int model, int name, int a, int b);
extern "C" void fn_8016D6A8(Vec3* angle);
extern "C" void fn_80158B4C(int body);
int Fn800F8A98(u32 hash);
void HudBlockSet(void* unused, int* block, int value);
extern int lbl_804D4478;
extern void* lbl_803940D0[10];
extern float lbl_804D272C;
extern float lbl_804D2730;
extern float lbl_804D27FC;

// Message 0xC02: shows or hides a named node of the player's models.
struct PlayerMsgC02 {
    Actor* mFrom;      // 0x00
    u32 mNode;         // 0x04
    int mUnk08;        // 0x08
    int mUnk0C;        // 0x0C
    int mUnk10[3];     // 0x10
};

static inline int MaxInt(int a, int b)
{
    return a > b ? a : b;
}

// 0x80047270: enters a host: takes over its models, animation set and tuning and tells it
extern "C" void fn_80047270(GhostSlot* ghost)
{
    Actor* p = ghost->mPlayer;
    Actor* host = ghost->mHost;
    int emitter;
    int item;
    int i;
    struct {
        Actor* mFrom;
        int mUnk04[3];
    } enter;
    IVec3 angles;
    Vec3 rot;
    p->mFlags |= 0x200000;
    if ((int)(host->mId >> 24) == 1) {
        p->mFovTarget = ((HostObj*)host)->mKind1->mFov;
    } else if ((int)(p->mHost->mId >> 24) == 0x13) {
        p->mFovTarget = (float)((HostObj*)p->mHost)->mKind19->mFov;
    } else {
        CameraSetFov(p->mCamera, lbl_804D629C);
    }
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x50EC64DA), 0);
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x098E3BF0), 0);
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    QueryInt(p->mId, 0xDFF3097A, &item);
    if (p->mUnk279C != -1) {
        GunDestroyEffectSlot(p->mUnk279C);
        GunDestroyLiveEffect(p->mUnk279C);
        p->mUnk279C = -1;
    }
    PlayerSetTurnPreset((Player*)p, 0);
    p->mUnk204 = 0.0f;
    ZoneDashInit((ZoneDash*)&p->mUnk1D64);
    if ((int)(p->mHost->mId >> 24) == 2) {
        ZoneDashInit((ZoneDash*)&p->mHost->mUnk1D64);
    }
    if (item != -1) {
        int file = fn_800F7994(item, 0x69CABE6D);
        if (p->mUnk1284 != -1) {
            fn_800390F4(p->mUnk1284);
        }
        if (file != -1) {
            p->mUnk1284 = fn_800391DC(file);
        }
    }
    p->mUnk2668 = -9999.99f;
    fn_801E46A0(p);
    p->mSet[1] = ghost->mSet;
    p->mModel54 = fn_800391DC(p->mSet[1]->mParts[3].mModel);
    ModelNodeSetup(p->mModel54, AssetFind(0xD9044CBB, 0xB87B120F), 0, 1);
    p->mUnk2618 = AssetFind(0xD9044CBB, p->mSet[1]->mUnk144);
    switch ((int)(ghost->mHost->mId >> 24)) {
    case 2:
        host->mFlags |= 0x188;
        host->mUnk2794 = (u32)ghost->mPlayer;
        if (fn_802A1D04() == 3 && host->mUnk14F4 < 2) {
            SendInt(host->mId, 0x7FFCFD4F, 0xDAF75ADE);
            host->mUnk14F4++;
        }
        CameraDeactivate(p->mCamera, host->mBody);
        p->mModel58 = host->mModel58;
        break;
    case 0x13:
        if (fn_802A1D04() != 3) {
            u32 kind = *((HostObj*)host)->mKind;
            if (kind != 0xAF7258AD && kind != 0xFE14BFB5) {
                enter.mUnk04[0] = 0;
                SendMsg(ghost->mHost->mId, 0xC00, &enter);
            }
        }
        p->mModel58 = ((HostObj*)host)->mModelCC;
        fn_80283DC4(p->mSet[1]->mHash);
        if (p->mSet[1]->mUnk138 != 0) {
            PlayerMsgC02 m;
            m.mUnk08 = 0;
            m.mUnk0C = 1;
            m.mNode = AssetFind(0xD9044CBB, 0xEAB66145);
            SendMsg(p->mId, 0xC02, &m);
            m.mUnk08 = 1;
            m.mUnk0C = 0;
            m.mNode = AssetFind(0xD9044CBB, p->mSet[1]->mUnk138);
            SendMsg(p->mId, 0xC02, &m);
        }
        break;
    case 1: {
        struct {
            Actor* mFrom;
            int mUnk04[3];
        } done;
        enter.mUnk04[0] = 0;
        SendMsg(ghost->mHost->mId, 0xC00, &enter);
        p->mModel58 = ((HostObj*)host)->mModel90;
        fn_80283A44(p->mSet[1]->mHash);
        done.mUnk04[0] = 1;
        SendMsg(ghost->mHost->mId, 6, &done);
        if (((HostObj*)p->mHost)->mKind1->mUnkE4 != -1 && p->mBone1418 == 0) {
            Mtx34 m;
            p->mUnk64 = fn_800391DC(((HostObj*)p->mHost)->mKind1->mUnkE4);
            p->mBone1418 = (char*)VAlloc(ModelBoneCount(p->mUnk64) * sizeof(PlayerModelNode));
            ActorGetMatrix(&m, p);
            ModelAnimate(p->mUnk64, p->mBone1418, 1);
            PlayerModelNode* root = (PlayerModelNode*)p->mBone1418;
            root->mPos.x = 0.0f;
            root->mPos.y = 0.0f;
            root->mPos.z = 0.0f;
            ModelSetMatrix(p->mUnk64, &m, p->mBone1418);
            fn_80064F24((SoundSlots*)&p->mUnk12C, (int)p, p->mUnk64, p->mId);
        }
        if (((HostObj*)p->mHost)->mKind1->mUnkE8 != -1 && p->mBone141C == 0) {
            Mtx34 m;
            p->mUnk68 = fn_800391DC(((HostObj*)p->mHost)->mKind1->mUnkE8);
            p->mBone141C = (char*)VAlloc(ModelBoneCount(p->mUnk68) * sizeof(PlayerModelNode));
            ActorGetMatrix(&m, p);
            ModelAnimate(p->mUnk68, p->mBone141C, 1);
            PlayerModelNode* root = (PlayerModelNode*)p->mBone141C;
            root->mPos.x = 0.0f;
            root->mPos.y = 0.0f;
            root->mPos.z = 0.0f;
            ModelSetMatrix(p->mUnk68, &m, p->mBone141C);
        }
        break;
    }
    }
    fn_80090DF8(p->mUnk7C, p->mModel54);
    fn_80090DF8(p->mUnkD4, p->mModel58);
    if (fn_802A1D04() != 0) {
        ItemColorApply(p->mModel58, p->mModel54, PlayerTeam(p->mUnk14A4));
    }
    if (lbl_804D4478 == 0) {
        if (ghost->mUnk84 == 0) {
            fn_800A1860(p->mSet[1]->mUnk14, p->mSet[1]->mUnk18);
            fn_800A1860(p->mSet[1]->mUnk14, p->mSet[1]->mUnk1C);
            fn_800A1860(p->mSet[1]->mUnk14, p->mSet[1]->mUnk24);
            ghost->mUnk84 = 1;
        }
        if (fn_802A1D04() != 0 || p->mUnk1C98 != 0 || (int)(ghost->mHost->mId >> 24) == 1) {
            short ids[11];
            for (i = 0; i < 11; i++) {
                if (p->mSet[1]->mParts[i].mModel >= 0) {
                    ids[i] = p->mSet[1]->mParts[i].mModel;
                } else {
                    ids[i] = -1;
                }
            }
            ModelLoadIds(ids, 11);
            if ((int)(ghost->mHost->mId >> 24) == 1) {
                short id = ((HostObj*)p->mHost)->mKind1->mUnkE4;
                if (id != 0) {
                    ModelLoadIds(&id, 1);
                }
                id = ((HostObj*)p->mHost)->mKind1->mUnkE8;
                if (id != 0) {
                    ModelLoadIds(&id, 1);
                }
            }
        }
        for (i = 0; i < fn_800F81EC(emitter); i++) {
            Fn800F7F5C(emitter, fn_800F8130(emitter, i), 0xE452286F, p->mId, (void*)1, 0.0f);
        }
        if (p->mSet[1]->mUnk130 != 0) {
            fn_8000F874(AssetFind(0xF2E2BEB8, p->mSet[1]->mUnk130));
        }
    }
    switch ((int)(ghost->mHost->mId >> 24)) {
    case 2:
        p->mUnk6C = host->mUnk6C;
        break;
    case 0x13:
        p->mUnk6C = ((HostObj*)host)->mPartsE8;
        break;
    case 1:
        p->mUnk6C = ((PlayerAnimSet*)fn_8020D4BC(host))->mParts;
        break;
    }
    int bones;
    int weaponBones = 0;
    bones = ModelBoneCount(p->mModel54);
    for (i = 4; i <= 9; i++) {
        weaponBones = MaxInt(weaponBones, ModelBoneCount(p->mUnk6C[i].mModel));
    }
    bones = MaxInt(bones, 1);
    weaponBones = MaxInt(weaponBones, 1);
    p->mBone1408 = (char*)VAlloc(bones * sizeof(PlayerModelNode));
    p->mBone1414 = (char*)VAlloc(weaponBones * sizeof(PlayerModelNode));
    p->mUnk1400 = (int)p->mBone1408;
    p->mBone140C = p->mBone1414;
    {
        Mtx34 m;
        ActorGetMatrix(&m, p);
        ModelAnimate(p->mModel58, p->mBone140C, 1);
        PlayerModelNode* root = (PlayerModelNode*)p->mBone140C;
        root->mPos.x = 0.0f;
        root->mPos.y = 0.0f;
        root->mPos.z = 0.0f;
        ModelSetMatrix(p->mModel58, &m, p->mBone140C);
        ModelAnimate(p->mModel54, (char*)p->mUnk1400, 1);
        root = (PlayerModelNode*)p->mUnk1400;
        root->mPos.x = 0.0f;
        root->mPos.y = 0.0f;
        root->mPos.z = 0.0f;
        ModelSetMatrix(p->mModel54, (Mtx34*)&p->mUnk1450, (char*)p->mUnk1400);
    }
    ReadModelBounds(p);
    HudElemInit((Hud*)p, (HudElem*)&p->mUnk1508);
    LoadTuning(p, p->mSet[1]->mUnk04);
    fn_8009F190(&angles, host);
    FixedToRad(&rot, &angles);
    p->mUnk718 = rot.z;
    Mtx34 mtx;
    ActorGetMatrix(&mtx, p);
    u8* table = (u8*)ModelAnimate(p->mModel58, p->mBone140C, 1);
    ModelSetMatrix(p->mModel58, &mtx, p->mBone140C);
    ReadViewOffset(p, table, (PlaceF*)&mtx);
    PlayerSetSlotCallbacks(p, host->mId >> 24, p->mSet[1]->mUnk174);
    PlayerCallCallback81c(p);
    {
        QueryMsg q;
        q.hash = 0x08783452;
        SendMsg(host->mId, 0x41E, &q);
        if (*(int*)&q.result != 0) {
            PlayerSetHeldSlotIndex(p, 0);
        } else {
            PlayerSetHeldSlotIndex(p, 1);
        }
    }
    fn_80090390(p->mUnk7C, 0);
    fn_80064EE4((SoundSlots*)&p->mUnk7C);
    PlayerApplyHeldSlotState(p);
    p->mFlags &= ~0x1000002;
    p->mState &= ~8;
    p->mState &= ~0x40000;
    p->mState &= ~0x4000000;
    p->mState &= ~0x8000000;
    FxStart(lbl_803940D0[0], 0, 0);
    ModelNodeSetupByNameIndex(p->mUnk1284, (int)"MUZZLEFLASH", 0, 1);
    fn_8016D6A8(&p->mUnk1F0);
    if (fn_800F7C64(emitter, 0x806190E8) != 0 || fn_800F7C64(emitter, 0x2E3FB5) != 0) {
        Vec3 pos;
        Vec3 dir;
        Vec4 color;
        PlaceF* view = fn_800C6414(p->mBody);
        pos.x = view->pos.x;
        pos.y = view->pos.y;
        pos.z = view->pos.z;
        fn_800A025C(&dir, view, 1);
        color.w = 1.0f;
        color.x = 0.5f;
        color.y = 0.5f;
        color.z = 0.5f;
        p->mUnk1CCC = fn_80027A8C(lbl_804D2730, 2, &pos, &dir, &color, (int)lbl_804D272C, 0x88);
    }
    if (fn_800F7C64(emitter, 0x5FC4CF74) != 0 || fn_800F7C64(emitter, 0x78DE5990) != 0) {
        MineSetStateByOwner(ghost->mHost->mId, p->mId);
    }
    ActorPlayAnim(ghost->mHost->mId, 0x20D0B510, PlayerActorId(p));
    if (item == Fn800F8A98(0x806190E8)) {
        fn_8010FE64(p, 0x9350DA5D);
    } else {
        fn_8010FE64(p, 0xD6CD914B);
    }
    if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) == 0) {
        HudBlockSet(p, &p->mUnk1508, 1);
    }
    fn_80007244(1.0f);
    p->mUnk78 = 0;
    fn_80158B4C(p->mBody);
    if (ghost->mUnk78 != 0) {
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0xFF, 0xAE, 0x10);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0xC3, 0xFC, 0x29);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0x0E, 0xFF, 0x41);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0x65, 0xCE, 0xFF);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0xFF, 0xAE, 0x10);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0xC3, 0xFC, 0x29);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0x0E, 0xFF, 0x41);
        fn_801E5B3C(p->mId, p->mUnk12B4, 4000, 0x65, 0xCE, 0xFF);
    }
    fn_800534C4(p);
    if (ghost->mHost != 0 && (int)(ghost->mHost->mId >> 24) == 1) {
        HostKind1* kind = ((HostObj*)ghost->mHost)->mKind1;
        int a = kind->mUnk70;
        int b = kind->mUnk74;
        int c = kind->mUnk78;
        int d = kind->mUnk7C;
        int e = kind->mUnk68;
        int f = kind->mUnk6C;
        if (a != 0 || b != 0 || c != 0 || d != 0) {
            fn_80168B70(a, b, c, d, e, f);
        }
    }
    int node = AssetFind(0xD9044CBB, 0x50EC64DA);
    ModelNodeSetup(p->mModel58, node, 0, 1);
    if (fn_802A1D04() == 3) {
        PlayerSetHeldSlotIndex(p, 1);
    }
    ExtraTrailClear((ExtraHolder*)&p->mUnk27B0);
    ExtraTrailInit((ExtraHolder*)&p->mUnk27B0, p->mId, p->mModel58, p->mBone140C, p->mSet[1]->mUnk16C);
    fn_801E3714(lbl_804D27FC);
}



// 0x800495BC: asks the level for the player's slot (only when *out is still unset)
extern "C" void fn_800495BC(Actor* a, u32 arg, int* out)
{
    AskPlayerSlot(a, arg, out);
}

// 0x80049634: is the player inside a host of kind 1
extern "C" int fn_80049634(Actor* a)
{
    if (a->mHost != 0 && (int)(a->mHost->mId >> 24) == 1) {
        return 1;
    }
    return 0;
}

// 0x80049660: same checks as the blur-hit start, without side effects
extern "C" int fn_80049660(Actor* a)
{
    int ok = PlayerInHostInline(a) == 1;
    if (ok && (int)(a->mHost->mId >> 24) != 1 && (a->mSet[1]->mHash != 0x1091C) && a->mSet[1]->mHash != 0xA7F71344 &&
        a->mSet[1]->mHash != 0x4624485 && a->mSet[1]->mHash != 0x13C05 && a->mSet[1]->mHash != 0xE0AB9B4F &&
        a->mSet[1]->mHash != 0xFFF5 && a->mSet[1]->mHash != 0x745A81AE && a->mSet[1]->mHash != 0x8FA80B9E &&
        a->mSet[1]->mHash != 0xBE90C1A && a->mSet[1]->mHash != 0x80F3B697 && a->mSet[1]->mHash != 0xF63E7769 &&
        a->mSet[1]->mHash != 0x8C3E2D96) {
        return 1;
    }
    return 0;
}

// Whether the player is inside a host (1) or not (0).
int PlayerInHost(Actor* a)
{
    if (a == 0 || lbl_804D43E4 == 0) {
        return 0;
    }
    return (a->mFlags >> 21) & 1;
}

int PadPressed(int a, int b, int c);

// First player whose pad state for this slot is 1.
static inline Actor* PlayerWithPad(int pad)
{
    int j;
    for (j = 0; j < lbl_804D43E4; j++) {
        if (lbl_804D43E0[j].mPadState[pad] == 1) {
            return &lbl_804D43E0[j];
        }
    }
    return 0;
}

// 0x80049778: first player that pressed the button on a pad of this slot
extern "C" Actor* fn_80049778(int button, int pad)
{
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        if (PlayerWithPad(pad) != 0 && PadPressed(i, 0, button) == 1) {
            return &lbl_804D43E0[i];
        }
    }
    return 0;
}

// 0x80049840: player by its second id
extern "C" Actor* fn_80049840(int id)
{
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        if (id == lbl_804D43E0[i].mUnk58C) {
            return &lbl_804D43E0[i];
        }
    }
    return 0;
}

// Player that currently possesses the given actor id.
Actor* PlayerGetPossessor(int id)
{
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        if (id == (int)lbl_804D43E0[i].mId) {
            return &lbl_804D43E0[i];
        }
    }
    return 0;
}

// 0x800498D0: actor id of a player from its address (-1 if it is not one)
extern "C" u32 fn_800498D0(Actor* a)
{
    return PlayerActorId(a);
}

// 0x80049914: the player at the current slot
extern "C" Actor* fn_80049914(void)
{
    return lbl_804D43E0 + lbl_804D26FC;
}

int PlayerHud(Actor* a)
{
    return a->mHud;
}

int ActorCount(void)
{
    return lbl_804D43E4;
}

extern "C" void fn_80049938(int v)
{
    lbl_804D4484 = v;
}

extern "C" int fn_80049940(void)
{
    return lbl_804D43F0;
}

// The player that owns the current body (falls back to the first one in the level modes that allow it).
Actor* GetPlayer(void)
{
    int body = fn_800C5E6C();
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        if (body == lbl_804D43E0[i].mBody) {
            return &lbl_804D43E0[i];
        }
    }
    if ((lbl_804D43E4 > 0 && fn_802A1E90() == 7) || fn_802A1E90() == 8) {
        return lbl_804D43E0;
    }
    if (lbl_804D43E4 == 1) {
        return lbl_804D43E0;
    }
    return 0;
}




extern "C" void fn_800F7AF0(int a, int b);

int ModelAnimate(int model, char* bone, int a);
int ModelBoneCount(int model);
void AnimApply(int anim, char* bone, int a, int b);
void ActorGetMatrix(Mtx34* m, const Actor* a);
void ModelSetMatrix(int model, Mtx34* m, char* bone);
extern "C" int fn_8003A1F0(int model, char* bone, int anim);
// Bounding box (min, max).
struct Box {
    Vec3 min;
    Vec3 max;
};
extern "C" void fn_8016D864(Box* out, void* in);

// Message 0xC14 (0x10 bytes).
struct MsgC14 {
    int mUnk0;        // 0x00
    u32 mArg;         // 0x04
    u32 mFrom;        // 0x08
    u32 mKey;         // 0x0C
};
static inline void SendC14(int target, u32 from, u32 arg, u32 key)
{
    if (target != -1) {
        MsgC14 m;
        m.mFrom = from;
        m.mKey = key;
        m.mArg = arg;
        SendMsg(target, 0xC14, &m);
    }
}

// Animation of the weapon model at its bone; inside a kind-1 host the bone follows the host's matrix.
static inline int WeaponBoneAnim(Actor* p)
{
    int model;
    int anim;
    char* bone;
    int inHost = PlayerInHostInline(p);
    model = p->mModel58;
    if (inHost) {
        bone = p->mBone1414;
    } else {
        bone = p->mBone1410;
    }
    if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1 && ((HostObj*)p->mHost)->mKind1->mUnk4C == 0.0f) {
        Mtx34 hm;
        anim = ModelAnimate(model, bone, 1);
        AnimApply(p->mUnkD4, bone, anim, ModelBoneCount(p->mModel58));
        ActorGetMatrix(&hm, p->mHost);
        ModelSetMatrix(model, &hm, bone);
        anim = fn_8003A1F0(model, bone, anim);
    } else {
        anim = fn_8003A1F0(model, bone, ModelAnimate(model, 0, 0));
    }
    return anim;
}

// 0x80048428: applies the player's two keyed settings
extern "C" void fn_80048428(Actor** pp)
{
    Actor* a = *pp;
    int first;
    int second;
    QueryInt(a->mId, 0x2DA8293C, &first);
    QueryInt(a->mId, 0xDFF3097A, &second);
    fn_800F7AF0(first, second);
    a->mUnk2650 = 0.0f;
}

// 0x8004853C: ends the blur/font effects and resets the field of view for the current host
extern "C" void fn_8004853C(Actor** pp)
{
    Actor* a = *pp;
    HostObj* host;
    int kind;
    if (a->mFontA != -1) {
        FontRelease(a->mFontA);
        a->mFontA = -1;
    }
    if (a->mFontB != -1) {
        FontRelease(a->mFontB);
        a->mFontB = -1;
    }
    if (a->mUnk14B8 != -1) {
        fn_8016EEF4(a->mUnk14B8);
        a->mUnk14B8 = -1;
    }
    a->mFov = (float)fn_800F9614(a->mCamera);
    host = (HostObj*)a->mHost;
    kind = (int)(host->mId >> 24);
    if (kind == 1) {
        a->mFovTarget = host->mKind1->mFov;
    } else if (kind == 0x13) {
        a->mFovTarget = (float)host->mKind19->mFov;
    } else {
        a->mFovTarget = lbl_804D629C;
    }
}

int AINeoAgentFindByEvent(unsigned int event);
extern "C" Actor* fn_800A3990(int agent);
extern "C" int fn_800F81EC(int emitter);
extern "C" int fn_800F8130(int emitter, int i);
extern "C" u32 fn_800F7A90(int id);
extern "C" int fn_800F7D28(int emitter, int id);
extern "C" void fn_800F825C(int emitter, int id, int count);
int Fn800F840C(int emitter, int id, int count);
void PlacementToMatrix(Mtx34* m, const PlaceF* p);
extern "C" void fn_8016D68C(Vec3* out, Vec3* in);
void GhostNotify(void* p, int a, int b);
extern "C" void fn_80155A84(void* ghost, Actor* target, int a);
struct Hud;
struct HudElem;
void HudElemInit(Hud* hud, HudElem* elem);
void GfxMarkPlayerLit(u32 handle, int a, int b, float v, float v2);

// 0x8004862C: moves the player's place (and its keyed items) over to the body the event names
extern "C" void fn_8004862C(Actor* p, u32 event)
{
    p->mUnk1C98 = 1;
    if (p->mHost != 0) {
        Placement own;
        Placement saved;
        Placement place;
        Msg400 r;
        QueryMsg q;
        Actor* host = p->mHost;
        int agent = AINeoAgentFindByEvent(event);
        Actor* body = fn_800A3990(agent);
        int emitter;
        int bodyEmitter;
        int i;
        int n;
        struct {
            Actor* mFrom;
            int mUnk04[3];
        } m;
        Vec3 euler;
        float v;
        float max;
        own = *(Placement*)p;
        saved = *(Placement*)body;
        *(Placement*)body = own;
        QueryInt(host->mId, 0x2DA8293C, &emitter);
        QueryInt(body->mId, 0x2DA8293C, &bodyEmitter);
        n = fn_800F81EC(emitter);
        for (i = 0; i < n; i++) {
            int id = fn_800F8130(emitter, i);
            u32 type = fn_800F7A90(id);
            if (type != 0x9860B61C && type != 0x276198 && type != 0x1EB6CE) {
                int count = fn_800F7D28(emitter, id);
                fn_800F825C(emitter, id, count);
                Fn800F840C(bodyEmitter, id, count);
            }
        }
        PlacementToMatrix((Mtx34*)&place, &p->mUnk1C0);
        fn_8016D68C(&euler, &p->mUnk1F0);
        q.hash = 0x91712AE0;
        *(int*)&q.result = 1;
        SendMsg(agent, 0x41D, &q);
        GhostNotify(&p->mUnk26E0, 0, 0);
        fn_80155A84(&p->mUnk26E0, body, 0);
        *(Placement*)host = saved;
        ActorGetMatrix((Mtx34*)&p->mUnk1C0, (Actor*)&place);
        fn_8016D68C(&p->mUnk1F0, &euler);
        SendMsg(host->mId, 0x401, &r);
        p->mUnk2730 = r.f10;
        v = p->mUnk2730;
        max = p->mUnk2734;
        p->mUnk2730 = v < 0.0f ? 0.0f : (v > max ? max : v);
        HudElemInit((Hud*)p, (HudElem*)&p->mUnk1508);
        m.mFrom = host;
        m.mUnk04[0] = 0;
        SendMsg(host->mId, 0xC00, &m);
    }
    p->mUnk1C98 = 0;
}

// 0x80048A34: hands the camera over to the host of the given id (-1 just releases the ghost)
extern "C" void fn_80048A34(Actor* p, int id)
{
    p->mUnk1C98 = 1;
    if (id != -1) {
        if (p->mHost != 0) {
            GhostNotify(&p->mUnk26E0, 0, 0);
        }
        if (!PlayerInHostInline(p)) {
            if ((int)((u32)id >> 24) == 0x13) {
                GfxMarkPlayerLit(id, -1, 1, 1.0f, 1.0f);
            }
            struct {
                Actor* mHost;
                int mUnk04[3];
            } reply;
            reply.mHost = 0;
            SendMsg(id, 0x416, &reply);
            SendC14(id, p->mId, 0, 0x672F35C2);
            fn_80155A84(&p->mUnk26E0, reply.mHost, 0);
            p->mFov = p->mFovTarget;
            CameraSetFov(p->mCamera, (float)(int)p->mFov);
        }
    } else {
        GhostNotify(&p->mUnk26E0, 0, 0);
    }
    p->mUnk1C98 = 0;
}

float __fabsf(float f);
static inline int VecNonZero(const Vec3* v)
{
    return (__fabsf(v->x) > 1.1920929e-7f) + (__fabsf(v->y) > 1.1920929e-7f) + (__fabsf(v->z) > 1.1920929e-7f);
}
static inline float VecNormalize(Vec3* out, const Vec3* in)
{
    double x, y, z, len;
    float inv;

    if (VecNonZero(in) == 0) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = 0.0f;
        return 0.0f;
    }
    x = (double)in->x;
    y = (double)in->y;
    z = (double)in->z;
    len = x * x + y * y + z * z;
    inv = __frsqrte((float)len);
    out->x = (float)(x * inv);
    out->y = (float)(y * inv);
    out->z = (float)(z * inv);
    return __fres(inv);
}
static inline void VecCross(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

// Message 0x411: the joint named `mJoint`; the handler returns its placement.
struct PlayerJointMsg {
    int mUnk00;       // 0x00
    u32 mJoint;       // 0x04
    int mUnk08[2];    // 0x08
    u32 mPlace[9];    // 0x10
    IVec3 mPos;       // 0x34
};

// Interaction request passed between the player and what it hits.
struct PlayerUseArgs {
    Actor* mPlayer;   // 0x00
    int mUnk04;       // 0x04
    int mUnk08;       // 0x08
    int mUnk0C;       // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14
    int mUnk18;       // 0x18
    int mUnk1C;       // 0x1C
    Actor* mSender;   // 0x20
    int mUnk24;       // 0x24
    struct {
        int a, b;
    } mUnk28;         // 0x28
    IVec3 mUnk30;     // 0x30
    IVec3 mUnk3C;     // 0x3C
};

struct PlayerHitSegment {
    IVec3 mStart;
    IVec3 mEnd;
};

extern "C" void fn_8009F63C(Mtx34* out, Mtx34* in);
extern "C" void fn_8009F44C(IVec3* out, Mtx34* m, IVec3* in);
extern "C" float fn_800097B4(void);
extern "C" void fn_800E0E9C(IVec3* out, IVec3* in, int length);
extern "C" int fn_8001F928(Actor* obj, PlayerHitSegment* seg, u32 mask, void* callback, int* ctx);
extern "C" int fn_80063DA0(PlayerUseArgs* args, PlayerUseArgs* out);
extern "C" int fn_800FC3B8(int id);
int ModelFindBone(int model, int bone);
void HudMsgDispatch(void* a, int msg, void* data, int b);
extern "C" void fn_800A02C0(Mtx34* m, Vec3* v, int col);
void Mtx34StoreTranslation(Mtx34* m, const Vec3* pos);
void ActorAim(int* out, const Actor* a, int b);

// 0x80048BA8: works out where the player's weapon points: from the hand (or the view) through the cursor to the
// first thing hit, as a matrix, a start and a direction
extern "C" void fn_80048BA8(Actor* p, PlayerAim* aim, int follow)
{
    PlayerUseArgs hit;
    PlayerJointMsg joint;
    Placement view;
    Placement inverse;
    PlayerHitSegment seg;
    IVec3 ray;
    IVec3 to;
    int emitter;
    int blocked = 0;
    IVec3 at;
    if (p->mFlags & 0x10000000) {
        return;
    }
    lbl_804D43E0->mFlags |= 0x10000000;
    PlaceF* camera = fn_800C6510(fn_800F94C8(p->mCamera));
    PlacementToMatrix((Mtx34*)&view, camera);
    fn_8009F63C((Mtx34*)&inverse, (Mtx34*)&view);
    ray.x = 640.0f * (p->mUnk1CE8 - 0.5f);
    ray.y = fn_800097B4();
    ray.z = -(int)(480.0f * (p->mUnk1CEC - 0.5f));
    fn_8009F44C(&ray, (Mtx34*)&inverse, &ray);
    if (p->mUnk7E0 != 0) {
        *(Placement*)joint.mPlace = view;
    } else {
        joint.mJoint = AssetFind(0xF1754BF2, p->mSet[PlayerInHostInline(p)]->mUnk13C);
        if (ModelFindBone(p->mModel54, joint.mJoint) == -1) {
            joint.mJoint = AssetFind(0xF1754BF2, 0x7B91FFD5);
        }
        joint.mUnk00 = (int)p;
        p->mHandler(0x411, &joint);
    }
    seg.mStart = seg.mEnd = view.pos;
    if (p->mUnk1DCC == 0 || follow == 0) {
        fn_800E0E9C(&ray, &ray, 60000);
        seg.mEnd.x += ray.x;
        seg.mEnd.y += ray.y;
        seg.mEnd.z += ray.z;
    } else {
        seg.mEnd.x = ((Placement*)p->mUnk1D64)->pos.x;
        seg.mEnd.y = ((Placement*)p->mUnk1D64)->pos.y;
        seg.mEnd.z = ((Placement*)p->mUnk1D64)->pos.z;
        seg.mEnd.z += 200;
    }
    if (fn_8001F928(p, &seg, 0x1600A000, (void*)fn_80063DA0, (int*)&hit)) {
        PlayerHitSegment back;
        back.mStart = view.pos;
        back.mEnd = joint.mPos;
        if (fn_8001F928(p, &back, 0x1600A000, (void*)fn_80063DA0, (int*)&hit)) {
            blocked = 1;
        }
        at.x = hit.mUnk30.x;
        at.y = hit.mUnk30.y;
        at.z = hit.mUnk30.z;
    } else {
        at.x = seg.mEnd.x;
        at.y = seg.mEnd.y;
        at.z = seg.mEnd.z;
    }
    if (blocked) {
        float hx = at.x;
        float hy = at.y;
        float hz = at.z;
        float ex = seg.mEnd.x;
        float ey = seg.mEnd.y;
        float ez = seg.mEnd.z;
        aim->mDir.x = ex - hx;
        aim->mDir.y = ey - hy;
        aim->mDir.z = ez - hz;
        float jx = joint.mPos.x;
        float jy = joint.mPos.y;
        float jz = joint.mPos.z;
        float dx = (float)at.x - jx;
        float dy = (float)at.y - jy;
        float dz = (float)at.z - jz;
        dx *= 1.05f;
        dy *= 1.05f;
        dz *= 1.05f;
        aim->mPos.x = dx + jx;
        aim->mPos.y = dy + jy;
        aim->mPos.z = dz + jz;
    } else {
        at.x -= joint.mPos.x;
        at.y -= joint.mPos.y;
        at.z -= joint.mPos.z;
        if (p->mUnk1DCC != 0 && follow != 0) {
            at.x = ((Placement*)p->mUnk1D64)->pos.x - joint.mPos.x;
            at.y = ((Placement*)p->mUnk1D64)->pos.y - joint.mPos.y;
            at.z = ((Placement*)p->mUnk1D64)->pos.z - joint.mPos.z;
        }
        aim->mDir.x = at.x;
        aim->mDir.y = at.y;
        aim->mDir.z = at.z;
        aim->mPos.x = joint.mPos.x;
        aim->mPos.y = joint.mPos.y;
        aim->mPos.z = joint.mPos.z;
    }
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    if (fn_800F7C64(emitter, 0x20A5AA68) > 0 || fn_800FC3B8(0x12) != 0) {
        aim->mSpeed = 1.5f;
    } else {
        aim->mSpeed = 1.0f;
    }
    if (fn_802A1D04() == 3 && p->mUnk2798 != -1) {
        QueryMsg q;
        *(int*)&q.result = p->mId;
        q.hash = 0x0E4043D9;
        HudMsgDispatch(0, 0x41E, &q, 0);
        switch (*(int*)&q.result) {
        case 0:
            aim->mSpeed *= 0.6f;
            break;
        case 1:
            aim->mSpeed *= 0.8f;
            break;
        case 2:
            break;
        case 3:
            aim->mSpeed *= 1.2f;
            break;
        case 4:
            aim->mSpeed *= 1.4f;
            break;
        }
    }
    aim->mUnk50 = 0.0f;
    aim->mUnk54 = 1.0f;
    {
        Vec3 side;
        Vec3 dir;
        Vec3 up;
        dir.x = ray.x;
        dir.y = ray.y;
        dir.z = ray.z;
        VecNormalize(&dir, &dir);
        up.x = 0.0f;
        up.y = 0.0f;
        up.z = 1.0f;
        VecCross(&side, &dir, &up);
        fn_800A02C0(&aim->mMtx, &side, 0);
        fn_800A02C0(&aim->mMtx, &dir, 1);
        fn_800A02C0(&aim->mMtx, &up, 2);
        dir.x = joint.mPos.x;
        dir.y = joint.mPos.y;
        dir.z = joint.mPos.z;
        Mtx34StoreTranslation(&aim->mMtx, &dir);
    }
    aim->mTarget = p->mUnk1D64;
    if (p->mHost != 0) {
        aim->mHostId = p->mHost->mId;
    } else {
        aim->mHostId = -1;
    }
    if (p->mFlags254 & 2) {
        aim->mPos.x = ((Placement*)p)->pos.x;
        aim->mPos.y = ((Placement*)p)->pos.y;
        aim->mPos.z = ((Placement*)p)->pos.z;
        ActorGetMatrix(&aim->mMtx, p);
        ActorAim(&to.x, (Actor*)&view, 1);
        aim->mDir.x = to.x;
        aim->mDir.y = to.y;
        aim->mDir.z = to.z;
    }
}

// Per-pad options (0x18 bytes each, one per player).
struct PadOptions {
    int mUnk0;   // 0x00
    int mUnk4;   // 0x04
    int mUnk8;   // 0x08
    int mUnkC;   // 0x0C
    int mUnk10;  // 0x10
    int mUnk14;  // 0x14
};
extern PadOptions lbl_8041FFD8[4];
int ActorPlayAnim(int actor, u32 anim, int arg);
extern "C" int fn_802A1FA0(void);

// A player's pad settings as saved: retail runs the same block in fn_80049F70 and fn_80059BDC.
static inline void SavePadOptions(PadOptions* opt, Actor* p)
{
    fn_802A1FA0();
    opt->mUnk4 = p->mFlags254 & 1;
    opt->mUnk10 = p->mFlags584 & 1;
    if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) != 0) {
        opt->mUnk0 = 0;
    } else {
        opt->mUnk0 |= 2;
        opt->mUnk8 = p->mUnk588;
        opt->mUnk0 &= ~1;
    }
}

void VFree(void* p);
extern "C" void MemFree(void* p, const char* file, int line);
void ReleaseHandle8006DB7C(void* a);
void FxEmitterNoOp(Actor* actor);
void BeesDestroy(Actor* a);
struct ExtraHolder;
void ExtraTrailClear(ExtraHolder* holder);
extern "C" void fn_80163FB0(Actor* p);
extern "C" void fn_801E4608(Actor* p);
extern "C" void fn_80163A80(Actor* p);
extern int lbl_804D26F8;
extern PlayerTuning* lbl_804D4488;  // one record per kind of host

static int sEffectIds[8] = {
    0x114F1979, 0x6B4B4A10, 0x21425B82, 0xFAD5AC93, 0x6BA1BC35, 0xDBEC014D, 0xE54B6BDB, 0x154F7C95,
};

extern "C" int fn_802A1D04(void);
extern "C" int fn_800F7C64(int emitter, int hash);
void Fn800F7F5C(int emitter, int id, int msg, int arg, void* info, float dt);
int Fn800F8A98(u32 hash);
int HudBlockReady(void* unused, int* block);
int HuntBotPick(void* obj, int* out, float radius);
extern "C" void fn_800E1BD8(int pad, int a, int b, int c, int d);
int HandleToPlayer(int id);
int PlayerTeam(int handle);
float StatGet(int stat, int index, int who);
void TextBegin(void);
void TextSetColor(int r, int g, int b, int a);
void TextSizeScaled(int size);
void DebugTextPos(int x, int y, int mode);
void TextSetFlags(int flags, int value);
void TextSetAlign(int align);
const char* StrFindKey(u32 key, u32* len);
const char* StrFindKeySkip(u32 key);
void TextDraw(const char* text, u32 len);
void DebugText(const char* fmt, ...);
extern "C" int sprintf(char* str, const char* format, ...);
extern "C" void fn_80164138(Actor* a, int b);
extern "C" void fn_8016400C(void);
struct FxActor;
void FxEmitterDrawText(FxActor* actor);
Actor* ZoneGetLinked(Actor* actor);
extern int lbl_804D43F0;

// 0x800499E8: draws one player's screen text and drives its rumble (-1 draws the shared part)
extern "C" void fn_800499E8(int index, float dt)
{
    if (index >= 0 && index < lbl_804D43E4) {
        Actor* p = &lbl_804D43E0[index];
        if (HudBlockReady(p, &p->mUnk1508) != 0) {
            u32 hintLen;
            u32 warnLen;
            int emitter;
            int unused;
            int i;
            QueryInt(p->mId, 0x2DA8293C, &emitter);
            QueryInt(p->mId, 0xDFF3097A, &unused);
            for (i = 0; i < 8; i++) {
                if (fn_800F7C64(emitter, sEffectIds[i]) > 0) {
                    Fn800F7F5C(emitter, Fn800F8A98(sEffectIds[i]), 0x0B59E861, fn_800498D0(p), &p->mUnk1508, dt);
                    break;
                }
            }
            if (p->mUnk2654 > 0.0f) {
                warnLen = 0;
                if (p->mUnk15EC == 0) {
                    p->mUnk15EC = 1;
                }
                float alpha = p->mUnk2654 / 400.0f;
                if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                TextBegin();
                TextSetColor(0xFF, 0xFF, 0xFF, (u8)(255.0f * alpha));
                TextSizeScaled(0x18);
                DebugTextPos(0x140, 0x9C, 2);
                TextSetFlags(1, 0);
                const char* text = StrFindKey(0x2FCE4775, &warnLen);
                TextDraw(text, warnLen);
            }
            if (p->mUnk268C > 0.0f) {
                char buf[64];
                const char* format = StrFindKeySkip(0x8D0851C2);
                sprintf(buf, format, (int)(p->mUnk268C / 1000.0f) + 1);
                TextBegin();
                TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                TextSizeScaled(0x12);
                DebugTextPos(0x140, 0x68, 2);
                DebugText(buf);
                p->mUnk268C -= dt;
            }
            if (fn_802A1D04() == 3) {
                int target[3];
                int dist = HuntBotPick(p, target, 4000.0f);
                if (dist <= 0xF9B && p->mUnk2798 != -1) {
                    int power = 0x80 - dist / 32;
                    int time = dist / 40 + 0x32;
                    switch (p->mUnk26D0) {
                    case 0:
                        fn_800E1BD8(p->mUnk58C, 4, time, power, power);
                        p->mUnk26D4 = time * 2;
                        p->mUnk26D0 = 1;
                        break;
                    case 1:
                        p->mUnk26D4 -= p->mUnk14FC;
                        if (p->mUnk26D4 <= 0.0f) {
                            fn_800E1BD8(p->mUnk58C, 4, time, power, power);
                            p->mUnk26D4 = time * 4;
                            p->mUnk26D0 = 2;
                        }
                        break;
                    case 2:
                        p->mUnk26D4 -= p->mUnk14FC;
                        if (p->mUnk26D4 <= 0.0f) {
                            p->mUnk26D0 = 0;
                        }
                        break;
                    }
                }
            } else if (fn_802A1D04() == 1) {
                if (15.0f < StatGet(0x7BFB940D, 0, HandleToPlayer(p->mId))) {
                    hintLen = 0;
                    TextBegin();
                    TextSetColor(0xFF, 0xFF, 0xFF, 0xFF);
                    TextSizeScaled(0x12);
                    DebugTextPos(0x140, 0x39, 2);
                    TextSetAlign(4);
                    const char* text = StrFindKey(0x6E2D03B9, &hintLen);
                    TextDraw(text, hintLen);
                }
            }
        }
        fn_80164138(p, lbl_804D43F0);
        FxEmitterDrawText((FxActor*)p);
        Actor* linked = ZoneGetLinked(p);
        if (linked != 0) {
            SendC14(linked->mId, p->mId, 0, 0x640D1F4D);
        }
    } else if (index == -1) {
        fn_8016400C();
    }
}

// 0x80049F70: saves each pad's options and releases every player
extern "C" void fn_80049F70(void)
{
    int i;
    if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) != 0) {
        lbl_8041FFD8[0].mUnk0 = 0;
    }
    for (i = 0; i < lbl_804D43E4; i++) {
        if (lbl_804D43E0 == 0) {
            break;
        }
        fn_80163FB0(&lbl_804D43E0[i]);
        if (lbl_804D43F0 == 0) {
            PadOptions* opt;
            Actor* p;
            p = &lbl_804D43E0[i];
            opt = &lbl_8041FFD8[p->mUnk58C];
            SavePadOptions(opt, p);
        }
        ReleaseHandle8006DB7C(&lbl_804D43E0[i]);
        if (lbl_804D43E0[i].mUnk14B4 != -1) {
            FontRelease(lbl_804D43E0[i].mUnk14B4);
            lbl_804D43E0[i].mUnk14B4 = -1;
        }
        if (lbl_804D43E0[i].mUnk15EC == 1) {
            lbl_804D43E0[i].mUnk15EC = 0;
        }
        if (lbl_804D43E0[i].mBone1404 != 0) {
            VFree(lbl_804D43E0[i].mBone1404);
        }
        if (lbl_804D43E0[i].mBone1410 != 0) {
            VFree(lbl_804D43E0[i].mBone1410);
        }
        if (lbl_804D43E0[i].mBone1408 != 0) {
            VFree(lbl_804D43E0[i].mBone1408);
            lbl_804D43E0[i].mBone1408 = 0;
        }
        if (lbl_804D43E0[i].mBone1414 != 0) {
            VFree(lbl_804D43E0[i].mBone1414);
            lbl_804D43E0[i].mBone1414 = 0;
        }
        if (lbl_804D43E0[i].mBone141C != 0) {
            VFree(lbl_804D43E0[i].mBone141C);
            lbl_804D43E0[i].mBone141C = 0;
        }
        if (lbl_804D43E0[i].mUnk26A8 != -1) {
            fn_8016EEF4(lbl_804D43E0[i].mUnk26A8);
            lbl_804D43E0[i].mUnk26A8 = -1;
        }
        if (lbl_804D43E0[i].mUnk26AC != -1) {
            fn_8016EEF4(lbl_804D43E0[i].mUnk26AC);
            lbl_804D43E0[i].mUnk26AC = -1;
        }
        FxEmitterNoOp(&lbl_804D43E0[i]);
        fn_801E4608(&lbl_804D43E0[i]);
        BeesDestroy(&lbl_804D43E0[i]);
        ExtraTrailClear((ExtraHolder*)&lbl_804D43E0[i].mUnk27B0);
        fn_80163A80(&lbl_804D43E0[i]);
    }
    lbl_804D26F8 = -1;
    lbl_804D43E4 = 0;
    MemFree(lbl_804D4488, "FearActor.c", 0x4179);
    lbl_804D4488 = 0;
    VFree(lbl_804D43E0);
}

// 0x8004A254: per-frame update of every player, then the shared HUD and the "MainMenu" check
extern "C" int fn_8004A254(float dt)
{
    int i;
    int off;
    int full;
    struct {
        int mUnk0;
        const char* mText;
    } msg;
    off = 0;
    for (i = 0; i < lbl_804D43E4; i++) {
        Actor* p = (Actor*)((u8*)lbl_804D43E0 + off);
        if (p->mFlags4C & 0x400) {
            p->mFlags4C &= ~0x400;
        } else {
            fn_8004A370(p, dt);
        }
        off += sizeof(Actor);
    }
    fn_8010FB1C(dt);
    if (HookFalse0() == 0) {
        i = 0;
        full = 0;
        off = i;
        for (; i < lbl_804D43E4; i++) {
            if (PlayerMeterFull((Player*)((u8*)lbl_804D43E0 + off)) != 0) {
                full++;
            }
            off += sizeof(Actor);
        }
        if (full == lbl_804D43E4) {
            msg.mText = "MainMenu";
            SendMsg(0x38000000, 0x5600, &msg);
        }
    }
    if (lbl_804D43E4 == 1) {
        FearRegionSetup(0, lbl_804D43E0);
    }
    return 1;
}

float TimeScaleValue(void);
int HuntBotPickable(u32 handle);
int Fn80080FA8(void);
int Fn800816B0(void);
void PlayerAimUpdate(Player* p, float dt);
void PlayerChargeTick(float dt, Player* p);
void PlayerCallCallback820(void* owner);
void PlayerSelectHeldState(void* p);
void WeatherSetZoneMode(int zone, int mode);
void HostUpdate(Actor* a, float dt);
void ActorRelinkOwners(Actor* a);
void* ActorGet(int index);
int fn_8007EE6C(int font, int x, int y, int a, int b, int c);
extern "C" void fn_800FC764(u32 id, int a);
extern "C" int fn_800E2300(int on);
extern "C" void fn_80163918(float a, float b, float c, float d, float e, Hud* hud, HudElem* el);
extern "C" int fn_800C64FC(int view);
extern "C" int rand(void);
extern "C" void fn_8004E168(Actor* p, int index, float dt);
extern "C" void fn_8004BDB4(Actor* p, float dt);
extern "C" void fn_8004DD28(Actor* p, int index, float dt);
extern "C" void fn_8004AF9C(Actor* p, float dt);
extern int lbl_804D43B8;
extern int lbl_804D445C;
extern float lbl_804D26F0;
extern float lbl_804D26F4;
extern float lbl_804D2700;
extern float lbl_804D27B8;
extern float lbl_804D27BC;
extern float lbl_804D27C0;
extern float lbl_804D27C4;
extern float lbl_804D27C8;
extern float lbl_804D27CC;

// Reply block of camera message 0x1C01: `mMask` selects the fields to fill (0x40: the view).
struct CameraQuery {
    int mUnk00;        // 0x00
    u32 mMask;         // 0x04
    int mUnk08[8];     // 0x08
    int mView;         // 0x28
    int mUnk2C;        // 0x2C
};

// Retail leaves the expansion with `bge` over a branch: two returns.
static inline float LimitFloat(float x, float high)
{
    if (x < high) {
        return x;
    }
    return high;
}

static inline int PlayerIsPaused(Actor* p)
{
    if (p->mFlags & 0x00800000) {
        return 0;
    }
    switch (fn_802A1D04()) {
    case 4:
        return 1;
    }
    return 0;
}

// C stand-in for the shared FastSqrt block (u_800E0CB8), which may only be used once the whole unit matches.
static inline float FastSqrtC(float x)
{
    float r;
    if (x <= 0.0f) {
        r = 0.0f;
    } else {
        r = __fres((float)__frsqrte(x));
    }
    return r;
}

static inline float RandUnit() { return (float)rand() / 32767.0f; }

// Same message with a float argument, which retail converts only after the target's test.
static inline void SendC14Float(int target, u32 from, float arg, u32 key)
{
    if (target != -1) {
        MsgC14 m;
        m.mFrom = from;
        m.mKey = key;
        m.mArg = (int)arg;
        SendMsg(target, 0xC14, &m);
    }
}

// While another player's host is held: a button press fills the bar, which else runs down. Inline: its message lies
// below the one of the loop at the end of the caller in retail's frame.
static inline void PlayerExchangeTick(Actor* p, float dt)
{
    if (p->mUnk2798 != -1) {
        if (p->mUnk2794 != 0 && (PadPressed(p->mUnk58C, p->mUnk588, 0xA) & 1)) {
            p->mUnk27A0 += lbl_804D27BC * p->mUnk27A0 + lbl_804D27B8 * (1.0f - p->mUnk27A0);
            if (p->mUnk27A0 > 1.0f) {
                Actor* by = (Actor*)p->mUnk2794;
                if ((int)(by->mId >> 24) == 2) {
                    fn_80163918(1.0f, 1.0f, 1.0f, 0.8f, 800.0f, (Hud*)by, (HudElem*)&by->mUnk1508);
                }
                fn_80163918(1.0f, 1.0f, 1.0f, 0.8f, 800.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
                SendC14(((Actor*)p->mUnk2794)->mId, p->mId, 0, 0x771E036F);
                p->mUnk27A0 = 0.25f;
            }
        } else {
            p->mUnk27A0 -= 0.001f * dt * (lbl_804D27C4 * p->mUnk27A0 + lbl_804D27C0 * (1.0f - p->mUnk27A0));
            p->mUnk27A0 = p->mUnk27A0 > 0.0f ? p->mUnk27A0 : 0.0f;
        }
    }
}

// 0x8004A370: per-frame update of one player: meters, slow motion, aim, HUD, weather and nearby players
extern "C" int fn_8004A370(Actor* p, float dt)
{
    int mode = fn_802A1D04();
    if (PlayerIsPaused(p) == 1) {
        return 1;
    }
    if (mode == 0 || mode == 2 || mode == 1) {
        if (PlayerInHostInline(p) && p->mUnk273C == 0) {
            p->mUnk27D0 += 6800.0f * (dt / lbl_804D27C8);
            float room = 6800.0f * (1.0003f * MusicProgress()) - p->mUnk1500;
            p->mUnk27D0 = p->mUnk27D0 < room ? p->mUnk27D0 : room;
            p->mUnk27D4 = p->mUnk27D0;
        } else {
            if (p->mUnk27D0 > 1.1920928955078125e-07f) {
                float limit = 6800.0f * (dt / lbl_804D27CC);
                float step = p->mUnk27D0 < limit ? p->mUnk27D0 : limit;
                p->mUnk1500 += step;
                float max = 6800.0f * (1.0003f * MusicProgress());
                p->mUnk1500 = p->mUnk1500 < max ? p->mUnk1500 : max;
                p->mUnk27D0 -= step;
            }
        }
    } else if (fn_802A1D04() == 3) {
        if (HuntBotPickable(p->mId) != 0) {
            p->mFlags |= 8;
        } else if (0.0f != p->mUnk26C0) {
            p->mFlags |= 8;
            p->mFlags |= 0x100;
            p->mUnk26C0 += dt;
            if (p->mUnk26C0 > 4200.0f) {
                p->mUnk26C0 = 0.0f;
                fn_800FC764(p->mId, 0);
            }
        }
    }
    lbl_804D26FC = p - lbl_804D43E0;
    dt *= TimeScaleValue();
    int slowed = p->mFlags & 0x1000000;
    if (slowed != 0 && p->mUnk1500 > 0.0f) {
        if (lbl_804D43B8 == 0 && fn_802A1D04() == 0) {
            fn_800E2300(1);
            lbl_804D43B8 = 1;
        }
        p->mUnk14C8 = 0.0f;
        p->mUnk1278 = 0;
        FontRelease(p->mFontA);
        FontRelease(p->mFontB);
        p->mFontA = -1;
        p->mFontB = -2;
    } else if (lbl_804D43B8 == 1 && slowed == 0 && fn_802A1D04() == 0) {
        fn_800E2300(0);
        lbl_804D43B8 = 0;
    }
    if (HookFalse0() == 0) {
        if (Fn80080FA8() != 0 && HudBlockReady(p, &p->mUnk1508) != 0) {
            HudBlockSet(p, &p->mUnk1508, 0);
        }
        if (!(p->mFlags & 8)) {
            CameraQuery q;
            int cameraView;
            int hostView = -1;
            int oldHost = (int)p->mHost;
            int index = lbl_804D26FC;
            float step = dt * lbl_804D2700;
            PlayerAimUpdate((Player*)p, step);
            fn_8004E168(p, index, step);
            if (!(p->mFlags & 0x800)) {
                ActorRelinkOwners(p);
            }
            q.mMask = 0x40;
            SendMsg(p->mCamera, 0x1C01, &q);
            cameraView = q.mView;
            int view = fn_800C64FC(p->mBody);
            if (p->mHost != 0) {
                switch ((int)(p->mHost->mId >> 24)) {
                case 0x13:
                    break;
                case 1:
                    break;
                case 2:
                    hostView = p->mHost->mBody;
                    break;
                }
            }
            if ((p->mBody != fn_800C5E6C() && hostView != fn_800C5E6C()) || cameraView != view || Fn80080FA8() != 0 ||
                (p->mFlags & 0x1000000)) {
                PlayerCallCallback820(p);
                if (HudBlockReady(p, &p->mUnk1508) != 0) {
                    HudBlockSet(p, &p->mUnk1508, 0);
                }
            } else if (HudBlockReady(p, &p->mUnk1508) == 0) {
                HudBlockSet(p, &p->mUnk1508, 1);
            }
            if (oldHost != 0 && (int)p->mHost != oldHost) {
                p->mUnk26C0 = 0.001f;
            }
        }
        if (fn_802A1D04() == 3) {
            PlayerExchangeTick(p, dt);
            p->mUnk26BC += dt;
            if (p->mUnk26BC > 1500.0f) {
                p->mUnk26BC = 0.0f;
            }
        }
        if (fn_802A1D04() != 3 || p->mHost == 0 || p->mUnk273C != 0 || p->mUnk2798 != -1 || !(p->mUnk2730 > 0.0f)) {
            p->mUnk2650 = 200.0f;
        }
        fn_8004BDB4(p, dt);
        // Unused; the float initializer makes it a guarded (run-time) static, laid out before its guard byte.
        static int sUnused = (int)0.0f;
        if (Fn800816B0() != -1 && ((p->mFlags4C & 1) || (p->mFlags & 2) || (p->mFlags & 8))) {
            WeatherSetZoneMode(p->mBody, 2);
            if (p->mMode != 3 && p->mMode != 1 && p->mMode != 0) {
                int first;
                int second;
                QueryInt(p->mId, 0x2DA8293C, &first);
                QueryInt(p->mId, 0xDFF3097A, &second);
                PlayerApplyHeldSlotState(p);
                PlayerSelectHeldState(p);
                fn_800F7AF0(first, second);
            }
            fn_80007244(1.0f);
        } else if (PlayerInHostInline(p)) {
            WeatherSetZoneMode(p->mBody, 1);
            fn_80007244(1.0f);
        } else if (fn_802A1D04() != 3 || !(p->mFlags & 8)) {
            WeatherSetZoneMode(p->mBody, 0);
            if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) == 0) {
                fn_80007244(1.0f);
            }
        }
        PlayerChargeTick(dt, (Player*)p);
    }
    fn_8004DD28(p, lbl_804D26FC, dt);
    HostUpdate(p, dt);
    fn_8004AF9C(p, dt);
    if (fn_802A1D04() == 3 && p->mUnk2798 == -1 && !PlayerInHostInline(p)) {
        int i;
        for (i = 0; i < lbl_804D43E4; i++) {
            Actor* other = (Actor*)ActorGet(i);
            if (PlayerTeam(other->mUnk14A4) != PlayerTeam(p->mUnk14A4) && PlayerInHostInline(other) &&
                (int)(p->mId & 0xFFFFFF) != i) {
                float dx = ((Placement*)other)->pos.x;
                float dy = ((Placement*)other)->pos.y;
                float dz = ((Placement*)other)->pos.z;
                dx = ((Placement*)p)->pos.x - dx;
                dy = ((Placement*)p)->pos.y - dy;
                dz = ((Placement*)p)->pos.z - dz;
                float dist = dx * dx + dy * dy + dz * dz;
                if (dist < lbl_804D26F4) {
                    float root = FastSqrtC(dist);
                    float strength = (lbl_804D26F0 - root) / lbl_804D26F0 * 20.0f;
                    SendC14Float(other->mId, p->mId, strength, 0x23D64AF0);
                }
            }
        }
    }
    if (p->mUnk14B4 != -1) {
        p->mUnk14F0 -= dt;
        if (p->mUnk14F0 < 0.0f) {
            FontRelease(p->mUnk14B4);
            p->mUnk14B4 = -1;
        } else {
            float ry = RandUnit();
            fn_8007EE6C(p->mUnk14B4, (int)(1.0f + (p->mUnk14EC * RandUnit() + 0.5f * p->mUnk14EC)),
                        (int)(1.0f + (p->mUnk14EC * ry + 0.5f * p->mUnk14EC)), 0, 0, 0);
        }
    }
    if (fn_802A1D04() == 3 && PlayerInHostInline(p)) {
        if (lbl_804D445C != 0) {
            fn_8010FE64(p, 0x6596D416);
        } else {
            fn_8010FE64(p, 0xD6CD914B);
        }
    }
    if (p->mUnk2768 == 1 && p->mUnk2740 == 1) {
        p->mUnk2740 = 0;
        p->mUnk2768 = 0;
    }
    if (p->mUnk14F8 > 0) {
        p->mUnk14F8--;
    }
    return 1;
}

void PlayerInitGunState(void* p);
void PlayerSetActionMode(void* p, int mode);
float MusicProgress(void);
struct Hud;
struct HudElem;
void HudElemInit(Hud* hud, HudElem* elem);
extern "C" int fn_802A1D04(void);
extern "C" void fn_8001BA6C(void* p);
extern int lbl_804D4478;

void PlayerExtraMove(Player* p, float dt);
extern "C" int fn_800C5E74(int view);
extern "C" int fn_800C64FC(int view);
extern "C" void fn_800C6D08(float dt);
void PlayerModelAnimUpdate(float dt, void* owner);
void PlayerSubModelAnimUpdate(float dt, void* owner);
u32 FrameCountGet(void);
void Fn800F7F5C(int emitter, int id, int msg, int arg, void* info, float dt);
extern "C" void fn_8004F7C0(Actor* p);
extern "C" void fn_8004FDE0(Actor* p);
extern "C" void fn_8004F5C0(Actor* p);

// 0x8004AF9C: per-frame update of one player's models, camera tracking and effects
extern "C" void fn_8004AF9C(Actor* p, float dt)
{
    if (!(p->mFlags & 8)) {
        int emitter;
        int bodyEmitter;
        PlayerExtraMove((Player*)p, dt);
        fn_800C5E74(p->mBody);
        if (p->mMode != 0xC && !(p->mFlags & 0x8000)) {
            fn_800C64FC(p->mBody);
            fn_800C6D08(dt);
        }
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        QueryInt(p->mId, 0xDFF3097A, &bodyEmitter);
        fn_8004F7C0(p);
        PlayerModelAnimUpdate(dt, p);
        PlayerSubModelAnimUpdate(dt, p);
        lbl_804D43E0->mFlags &= ~0x10000000;
        if ((p->mId & 0xFFFFFF) == FrameCountGet() % lbl_804D43E4) {
            fn_80048BA8(p, &p->mAim, 1);
        }
        p->mUnk2624 = p->mAim.mDir.x;
        p->mUnk2628 = p->mAim.mDir.y;
        p->mUnk262C = p->mAim.mDir.z;
        p->mUnk2630 = p->mAim.mPos.x;
        p->mUnk2634 = p->mAim.mPos.y;
        p->mUnk2638 = p->mAim.mPos.z;
        Fn800F7F5C(emitter, bodyEmitter, 0x315A1A7F, fn_800498D0(p), &p->mAim, dt);
        Fn800F7F5C(emitter, bodyEmitter, 0x7D38803B, fn_800498D0(p), &p->mAim, dt);
        Fn800F7F5C(emitter, bodyEmitter, 0x24725EAA, fn_800498D0(p), &p->mAim, dt);
        fn_8004FDE0(p);
        fn_8004F5C0(p);
    }
}

// 0x8004B2A8: resets every player for a new level
extern "C" void fn_8004B2A8(void)
{
    Actor* p;
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        struct {
            Actor* mFrom;
            Actor* mPlayer;
            int mUnk08[4];
        } m;
        p = &lbl_804D43E0[i];
        PlayerInitGunState(p);
        PlayerSetActionMode(p, 3);
        m.mFrom = p;
        m.mPlayer = p;
        p->mHandler(0x800, &m);
        if (fn_802A1D04() == 0) {
            float v = 6800.0f * (1.0003f * MusicProgress());
            p->mUnk1500 = v;
            p->mUnk1504 = v;
            HudElemInit((Hud*)p, (HudElem*)&p->mUnk1508);
        }
    }
    fn_8001BA6C((u8*)p + 0x24);
    lbl_804D4478 = 0;
}

extern "C" void* MemAlloc(int size, const char* file, int line);
extern "C" void* memset(void* dst, int val, unsigned long n);
extern "C" void* fn_802A1EBC(u32 index);
int VarGroupObjCount(u32 key);
float VarGetFloat(u32 table, int index, u32 key);
void ActorTableSet(int base, int count);
int MinigameGetScratch(void);
void* FxFind(const char* name);
void ZoneLoadAsset(void);
void PlayerNoOp(void);
void AimNoop(Actor* player);
void PlayerInitGhostFx(void);
extern int lbl_804D43BC;
extern int lbl_804D43C0;
extern int lbl_804D43C4;
extern int lbl_804D43C8;
extern int lbl_804D43CC;
extern int lbl_804D43D0;
extern int lbl_804D43D4;
extern int lbl_804D43D8;
extern int lbl_804D43EC;
extern int lbl_804D43F4;
extern u32 lbl_804D4490;
extern void* lbl_804D4494;
extern void* lbl_804D4498;
extern void* lbl_804D449C;
extern int lbl_804D4454;
extern int lbl_804D2738;
extern float lbl_804D273C;
extern float lbl_804D2774;
extern "C" void fn_80051ADC(int index, int pad);

// 0x8004B378: level start, reads the tuning table, allocates the players and joins the pads that take part
extern "C" void fn_8004B378(void)
{
    int i;
    int joined = 0;
    lbl_804D4478 = 1;
    lbl_804D43BC = 0;
    lbl_804D43C0 = 0;
    lbl_804D43C4 = 0;
    lbl_804D43C8 = 0;
    lbl_804D43CC = 0;
    lbl_804D43D0 = 0;
    lbl_804D43D4 = 0;
    lbl_804D43D8 = 0;
    int kinds = VarGroupObjCount(0x92D268F0);
    lbl_804D4488 = (PlayerTuning*)MemAlloc(kinds * sizeof(PlayerTuning), "FearActor.c", 0x3C85);
    for (i = 0; i < kinds; i++) {
        lbl_804D4488[i].mUnk08 = VarGetFloat(0x92D268F0, i, 0xCC64F484);
        lbl_804D4488[i].mUnk0C = VarGetFloat(0x92D268F0, i, 0xD148C82D);
        lbl_804D4488[i].mUnk10 = VarGetFloat(0x92D268F0, i, 0x49F747D0);
        lbl_804D4488[i].mUnk14 = VarGetFloat(0x92D268F0, i, 0xBB56B407);
        lbl_804D4488[i].mUnk18 = VarGetFloat(0x92D268F0, i, 0x8480B13D);
        lbl_804D4488[i].mUnk1C = VarGetFloat(0x92D268F0, i, 0x7D53CF17);
        lbl_804D4488[i].mUnk20 = VarGetFloat(0x92D268F0, i, 0x77996AA4);
        lbl_804D4488[i].mUnk24 = VarGetFloat(0x92D268F0, i, 0xF6E19E6B);
        lbl_804D4488[i].mUnk28 = VarGetFloat(0x92D268F0, i, 0x81480F36);
        lbl_804D4488[i].mUnk2C = VarGetFloat(0x92D268F0, i, 0xF8D420DE);
        lbl_804D4488[i].mUnk30 = VarGetFloat(0x92D268F0, i, 0x6410FDEC);
        lbl_804D4488[i].mUnk34 = VarGetFloat(0x92D268F0, i, 0x1B8A5508);
        lbl_804D4488[i].mUnk38 = VarGetFloat(0x92D268F0, i, 0x62417FCF);
        lbl_804D4488[i].mUnk3C = VarGetFloat(0x92D268F0, i, 0x63FC36E2);
        lbl_804D4488[i].mUnk40 = VarGetFloat(0x92D268F0, i, 0x4308B958);
        lbl_804D4488[i].mUnk44 = VarGetFloat(0x92D268F0, i, 0xFDD37FA0);
        lbl_804D4488[i].mUnk48 = VarGetFloat(0x92D268F0, i, 0x9B01F30E);
        lbl_804D4488[i].mUnk4C = VarGetFloat(0x92D268F0, i, 0xC9ED405F);
        lbl_804D4488[i].mUnk50 = VarGetFloat(0x92D268F0, i, 0x5F8E5F79);
        lbl_804D4488[i].mUnk54 = VarGetFloat(0x92D268F0, i, 0x923D6235);
        lbl_804D4488[i].mUnk58 = VarGetFloat(0x92D268F0, i, 0xEBF3B8A3);
        lbl_804D4488[i].mUnk5C = VarGetFloat(0x92D268F0, i, 0x9FB4E608);
        lbl_804D4488[i].mUnk60 = VarGetFloat(0x92D268F0, i, 0xBDDDC70B);
        lbl_804D4488[i].mUnk64 = VarGetFloat(0x92D268F0, i, 0x86092F30);
        lbl_804D4488[i].mUnk68 = VarGetFloat(0x92D268F0, i, 0x9924F0AC);
        lbl_804D4488[i].mUnk6C = VarGetFloat(0x92D268F0, i, 0x7262B973);
        lbl_804D4488[i].mUnk70 = VarGetFloat(0x92D268F0, i, 0x618CDE08);
        lbl_804D4488[i].mUnk74 = VarGetFloat(0x92D268F0, i, 0x8E8DC852);
        lbl_804D4488[i].mUnk78 = VarGetFloat(0x92D268F0, i, 0x8E8DC853);
        lbl_804D4488[i].mUnk7C = VarGetFloat(0x92D268F0, i, 0x70F5A240);
        lbl_804D4488[i].mUnk80 = VarGetFloat(0x92D268F0, i, 0xE9657D0A);
        lbl_804D4488[i].mUnk84 = VarGetFloat(0x92D268F0, i, 0xBB5A669C);
    }
    for (i = 0; i < lbl_804D43E4; i++) {
        if (lbl_8041FFD8[i].mUnkC != 0) {
            joined++;
        }
    }
    lbl_804D43E0 = (Actor*)VAlloc(lbl_804D43E4 * sizeof(Actor));
    memset(lbl_804D43E0, 0, lbl_804D43E4 * sizeof(Actor));
    ActorTableSet((int)lbl_804D43E0, lbl_804D43E4);
    for (i = 0; i < lbl_804D43E4; i++) {
        lbl_804D43E0[i].mHud = i;
        lbl_804D43E0[i].mUnk7C = -1;
        lbl_804D43E0[i].mUnk80 = -1;
        lbl_804D43E0[i].mUnk84 = -1;
        lbl_804D43E0[i].mUnk88 = -1;
        lbl_804D43E0[i].mUnk1284 = -1;
    }
    if (lbl_804D43E4 > 1) {
        if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) != 0) {
            lbl_804D43F0 = 0;
            for (i = 0; i < lbl_804D43E4; i++) {
                lbl_8041FFD8[i].mUnkC = 1;
            }
        } else {
            lbl_804D43F0 = 1;
            if (joined == 0) {
                joined = lbl_804D43E4;
                for (i = 0; i < lbl_804D43E4; i++) {
                    lbl_8041FFD8[i].mUnkC = 1;
                }
            } else if (lbl_804D43E4 < joined) {
                joined = lbl_804D43E4;
            }
            lbl_804D43E4 = joined;
        }
    } else {
        lbl_804D43F0 = 0;
        lbl_8041FFD8[0].mUnkC = 1;
    }
    lbl_804D43EC = lbl_804D43E4;
    int pad = 0;
    for (i = 0; i < lbl_804D43E4; i++) {
        while (lbl_8041FFD8[pad].mUnkC == 0 && pad < 4) {
            pad++;
        }
        if (pad < 4) {
            fn_80051ADC(i, pad);
        }
        pad++;
    }
    if (lbl_804D43F0 != 0) {
        if (lbl_804D43E4 == 3 && MinigameGetScratch() != 0 && fn_800FC3B8(4) != 0) {
            fn_802A1EBC(4);
        } else {
            fn_802A1EBC(lbl_804D43E4 - 1);
        }
    }
    lbl_803940D0[0] = (void*)AssetFind(0x92234D44, 0x2FE6DCF6);
    lbl_804D448C = AssetFind(0x92234D44, 0xE81E61A8);
    lbl_804D4490 = AssetFind(0x92234D44, 0x9FCE89EE);
    lbl_804D4494 = FxFind("CAVERN_SOLDIERGRUNT");
    lbl_804D4498 = FxFind("Cord_Melee_Impact");
    lbl_804D449C = FxFind("Fire_BurningSkin");
    lbl_804D43F4 = AssetFind(0xD9044CBB, 0xB87B120F);
    ZoneLoadAsset();
    PlayerNoOp();
    AimNoop(lbl_804D43E0);
    PlayerInitGhostFx();
    int mode = fn_802A1D04();
    if (mode != 0) {
        lbl_804D4454 = 0;
        if (mode == 2 || mode == 1) {
            lbl_804D2738 = 1;
            lbl_804D273C = 60000.0f;
            lbl_804D27C8 = 30000.0f;
        } else {
            lbl_804D2738 = 0;
        }
    } else {
        lbl_804D4454 = 0;
        lbl_804D2738 = 1;
        lbl_804D273C = 240000.0f;
        lbl_804D27C8 = 4000.0f;
    }
    if (lbl_804D2774 > 0.0f) {
        int player;
        for (lbl_804D2738 = player = 0; player < lbl_804D43E4; player++) {
            SendInt((player & 0xFFFFFF) | 0x02000000, 0x530BE0C7, (int)lbl_804D2774);
        }
    }
    if (lbl_804D43F0 == 0) {
        for (i = 0; i < lbl_804D43E4; i++) {
            if (lbl_804D43E0[i].mUnk26CC != -1) {
                GfxMarkPlayerLit(lbl_804D43E0[i].mUnk26CC, -1, 1, 1.0f, 1.0f);
                fn_80155A84(&lbl_804D43E0[i].mUnk26E0, fn_800A3990(lbl_804D43E0[i].mUnk26CC), 0);
            }
        }
    }
}

int PlayerTeam(int handle);
extern "C" int fn_800F7C64(int emitter, int hash);
// Ids of the eight particle effects the player can switch on (.data 0x803940B0).
// 0x8004BD64: starts the player system with no players and registers its two level callbacks
extern "C" int fn_80054174(int i, int a, Actor** out);
extern "C" void fn_800519D8(int kind, void* data);
extern "C" void fn_80026680(int kind, void* fn, int arg);
extern "C" void fn_80026660(int kind, void* fn, int arg);
extern "C" int fn_8004BD64(void)
{
    lbl_804D43E4 = 0;
    fn_80026680(2, (void*)fn_800519D8, 0);
    fn_80026660(2, (void*)fn_80054174, 0);
    return 1;
}

extern "C" void fn_80039958(int model, Mtx34* m, int anim, IBox* a, IBox* b);
extern "C" void fn_8016DFBC(IBox* out, const IBox* in);

// 0x8004BDB4: in mode 1, restarts the headlight timer when the looked-at target answers
extern "C" void fn_8004BDB4(Actor* p, float dt)
{
    if (fn_802A1D04() == 1) {
        if (p->mUnk2654 > 0.0f) {
            p->mUnk2654 -= dt;
            if (p->mUnk2654 <= 0.0f) {
                p->mUnk2654 = 0.0f;
            }
        }
        if (p->mUnk62C != -1 && PlayerInHostInline(p)) {
            int emitter;
            int kind;
            QueryInt(p->mId, 0x2DA8293C, &emitter);
            QueryInt(p->mUnk62C, 0x5C8F66F9, &kind);
            if (kind == 0x1AF27550) {
                int value;
                int single;
                int team;
                int noValue;
                int found; // only set when an effect is found (no initialisation in retail)
                int i;
                int isOne;
                int sameTeam;
                QueryInt(0x4B000000, 0x6E9F5FB8, &value);
                noValue = value == 0;
                QueryInt(0x4B000000, 0xE90B5145, &single);
                isOne = single == 1;
                team = PlayerTeam(p->mUnk14A4);
                QueryInt(p->mUnk62C, 0x9BD4EF06, &value);
                sameTeam = team == value;
                if (noValue) {
                    for (i = 0; i < 8; i++) {
                        if (fn_800F7C64(emitter, sEffectIds[i]) && value == i) {
                            found = 1;
                            break;
                        }
                    }
                }
                if ((!noValue || found) && (!isOne || sameTeam)) {
                    p->mUnk2654 = 500.0f;
                }
            }
        }
    }
}

extern "C" Mtx34* fn_800C6448(void);
extern "C" void fn_8008F230(int anim, int a, int b, float f);
extern "C" int fn_80037C20(int model);
extern "C" IBox* fn_8003A18C(int model);
extern "C" IBox* fn_8003A1C0(int model);
SBox* ModelBoneBoxes(int model);
float ModelBoneMotionZ(int model);
void MtxGetEuler(Vec3* rot, const Mtx34* m);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);
int ActorPlayAnim(int actor, u32 anim, int arg);
int ModelBoneCount(int model);

// 0x8004C0F0: eases the player into the host position (state of the possession camera move)
extern "C" void fn_8004C0F0(Actor* p, float dt)
{
    Mtx34 m;
    Vec3 neg;
    Vec3 out;
    float x;
    float y;
    float z;
    p->mUnk1BB4 += dt / 250.0f;
    neg.x = -p->mUnk1480.x;
    neg.y = -p->mUnk1480.y;
    neg.z = -p->mUnk1480.z;
    fn_800A0168(&m, (Mtx34*)&p->mUnk1450);
    fn_800A0030(&out, &m, &neg);
    p->mUnk1C0.pos.x = p->mUnk1450.pos.x - out.x;
    p->mUnk1C0.pos.y = p->mUnk1450.pos.y - out.y;
    p->mUnk1C0.pos.z = p->mUnk1450.pos.z - out.z;
    MtxGetEuler(&p->mUnk1F0, fn_800C6448());
    p->mUnk1F0.z = 0.0f;
    p->mUnk1F0.x = 0.0f;
    p->mUnk1F0.y = 0.0f;
    p->mUnk688.x = 0.0f;
    p->mUnk688.y = 0.0f;
    x = p->mUnk1BB4 * (p->mUnk1BC4.x - p->mUnk1BB8.x) + p->mUnk1BB8.x;
    y = p->mUnk1BB4 * (p->mUnk1BC4.y - p->mUnk1BB8.y) + p->mUnk1BB8.y;
    z = p->mUnk1BB4 * (p->mUnk1BC4.z - p->mUnk1BB8.z) + p->mUnk1BB8.z;
    p->mUnk1BA8.x = x;
    p->mUnk1BA8.y = y;
    p->mUnk1BA8.z = z;
    p->mUnk1450.pos.x = x;
    p->mUnk1450.pos.y = y;
    p->mUnk1450.pos.z = z;
    p->mUnk1420.pos.x = p->mUnk1450.pos.x;
    p->mUnk1420.pos.y = p->mUnk1450.pos.y;
    p->mUnk1420.pos.z = p->mUnk1450.pos.z;
    if (p->mUnk1BB4 >= 1.0f) {
        struct {
            Actor* mTarget;
            float mUnk04;
            int mUnk08;
            int mUnk0C;
        } msg;
        p->mFlags &= ~0x8000;
        msg.mTarget = p->mUnk1BA0;
        msg.mUnk0C = 0;
        msg.mUnk04 = 0.0f;
        msg.mUnk08 = 0;
        p->mUnk1BA0->mHandler(0xC0C, &msg);
        fn_8008F230(p->mUnk7C, 0, 1, 0.0f);
        if (p->mUnk1C00 == 1) {
            p->mFlags &= ~2;
            p->mUnk1C00 = 0;
            ActorPlayAnim(p->mUnk1BA0->mId, 0x1B4D46CF, p->mId);
        } else {
            p->mUnk1C00 = 1;
        }
        p->mUnkA0C = *fn_8003A18C(p->mModel58);
        p->mBoneBoxes = ModelBoneBoxes(p->mModel58);
        p->mBoneCount120 = ModelBoneCount(p->mModel58);
        p->mUnk1CBC = fn_80037C20(p->mModel58);
        p->mUnk64C = ModelBoneMotionZ(p->mModel58);
        p->mUnk9F4 = *fn_8003A18C(p->mModel54);
        p->mUnkA24 = *fn_8003A1C0(p->mModel54);
        p->mUnkC8 = ModelBoneCount(p->mModel54);
    }
}

// Message 0x409 sent to the player's target.
struct PlayerMsg409 {
    Actor* mTarget;   // 0x00
    Actor* mFrom;     // 0x04
    u32 mFromId;      // 0x08
    int mArg;         // 0x0C
    u32 mId;          // 0x10
    int mUnk14;       // 0x14
    int mUnk18[2];    // 0x18
};

extern "C" float fn_8008F0EC(int anim, int a);
extern "C" void fn_8009F44C(IVec3* out, Mtx34* m, IVec3* in);
extern "C" void C_QUATSlerp(Quat* a, Quat* b, Quat* out, float t);
void BoneGetMatrix(Mtx34* out, void* bone);
extern "C" void fn_8009FC6C(Mtx34* out, Mtx34* a, Mtx34* b);
void EulerNormalize(Vec3* in, Vec3* out);
void RadToFixed(IVec3* out, const Vec3* in);
extern "C" void fn_8009F028(Actor* a, IVec3* angles);
extern "C" float fn_800E1020(Vec3* v);
extern "C" void fn_800E1098(Vec3* out, Vec3* in, float length);
void VecSwapXY(IVec3* dst, IVec3* src);
void FixedToRad(Vec3* out, const IVec3* in);

// 0x8004C3D4: moves the player along the possession camera path to the target
extern "C" void fn_8004C3D4(Actor* p, float dt)
{
    float x;
    float y;
    float z;
    int ix;
    int iy;
    int iz;
    IVec3 angles;
    IVec3 rel;
    Actor* target;
    if (p->mUnk78 == 1) {
        p->mUnk1BB4 = 1.0f - fn_8008F0EC(p->mUnk7C, 0) / 250.0f;
    }
    p->mUnk650.x = 0.0f;
    p->mUnk650.y = 0.0f;
    p->mUnk650.z = 0.0f;
    x = p->mUnk1BB4 * (p->mUnk1BC4.x - p->mUnk1BB8.x) + p->mUnk1BB8.x;
    y = p->mUnk1BB4 * (p->mUnk1BC4.y - p->mUnk1BB8.y) + p->mUnk1BB8.y;
    z = p->mUnk1BB4 * (p->mUnk1BC4.z - p->mUnk1BB8.z) + p->mUnk1BB8.z;
    ix = x;
    iy = y;
    iz = z;
    rel.x = ix;
    rel.y = iy;
    rel.z = iz;
    target = p->mUnk1BA0;
    rel.x -= ((Placement*)target)->pos.x;
    rel.y -= ((Placement*)target)->pos.y;
    rel.z -= ((Placement*)target)->pos.z;
    fn_8009F44C(&rel, (Mtx34*)target, &rel);
    p->mUnk1BA8.x = rel.x;
    p->mUnk1BA8.y = rel.y;
    p->mUnk1BA8.z = rel.z;
    p->mUnk67C.x = x;
    p->mUnk67C.y = y;
    p->mUnk67C.z = z;
    ((Placement*)p)->pos.x = ix;
    ((Placement*)p)->pos.y = iy;
    ((Placement*)p)->pos.z = iz;
    C_QUATSlerp(&p->mUnk1BD0, &p->mUnk1BE0, &p->mUnk1BF0, p->mUnk1BB4);
    if (p->mUnk78 == 1) {
        Mtx34 world;
        Mtx34 bone;
        BoneGetMatrix(&bone, &p->mUnk1BF0);
        ActorGetMatrix(&world, p->mUnk1BA0);
        fn_8009FC6C(&world, &bone, &world);
        MtxGetEuler(&p->mUnk688, &world);
        p->mUnk688.z -= 90.0f;
        EulerNormalize(&p->mUnk688, &p->mUnk688);
        RadToFixed(&angles, &p->mUnk688);
        fn_8009F028(p, &angles);
        p->mUnk67C.x = x;
        p->mUnk67C.y = y;
        p->mUnk67C.z = z;
    }
    if (p->mUnk1BB4 >= 1.0f) {
        PlayerMsg409 m;
        p->mFlags &= ~0x4000;
        p->mUnk688.x = 0.0f;
        p->mUnk688.y = 0.0f;
        m.mTarget = p->mUnk1BA0;
        m.mArg = p->mUnk1BA4;
        m.mFrom = p;
        m.mFromId = fn_800498D0(p);
        m.mId = m.mFromId;
        m.mUnk14 = 0;
        m.mTarget->mHandler(0x409, &m);
        p->mUnkA24.max.x += 0x4E20;
        p->mUnkA24.min.x -= 0x4E20;
        p->mUnkA24.max.y += 0x4E20;
        p->mUnkA24.min.y -= 0x4E20;
        p->mUnkA24.max.z += 0x4E20;
        p->mUnkA24.min.z -= 0x4E20;
    }
}

// 0x8004C710: steps the camera towards its target position and yaw, then calls the arrival callback
extern "C" void fn_8004C710(Actor* p, float speed, float turn)
{
    int posDone = 1;
    int angleDone = 1;
    Vec3 delta;
    Vec3 rot;
    IVec3 angles;
    int dist;
    int diff;
    float yaw;
    float d;
    p->mUnk650.x = 0.0f;
    p->mUnk650.y = 0.0f;
    p->mUnk650.z = 0.0f;
    delta.x = p->mUnk1C04.x - p->mUnk67C.x;
    delta.y = p->mUnk1C04.y - p->mUnk67C.y;
    delta.z = p->mUnk1C04.z - p->mUnk67C.z;
    delta.z = 0.0f;
    if (__fabs(fn_800E1020(&delta)) > speed) {
        posDone = 0;
        fn_800E1098(&delta, &delta, speed);
        p->mUnk67C.x += delta.x;
        p->mUnk67C.y += delta.y;
        p->mUnk67C.z += delta.z;
    } else {
        p->mUnk67C.x = p->mUnk1C04.x;
        p->mUnk67C.y = p->mUnk1C04.y;
    }
    diff = p->mUnk1C10.y - 4096.0f * (p->mUnk1F0.x / 360.0f);
    dist = __abs(diff);
    if (dist > (int)(4096.0f * turn / 360.0f)) {
        angleDone = 0;
        p->mUnk1F0.x += diff < 0 ? -turn : turn;
    } else {
        p->mUnk1F0.y = p->mUnk1C10.y;
    }
    VecSwapXY(&angles, &p->mUnk1C10);
    FixedToRad(&rot, &angles);
    yaw = rot.z;
    d = yaw - p->mUnk688.z;
    if (d > 180.0f) {
        d = -(360.0f - d);
    } else if (d < -180.0f) {
        d = -(-360.0f - d);
    }
    if (__fabs(d) > turn) {
        angleDone = 0;
        p->mUnk688.z += d < 0.0f ? -turn : turn;
    } else {
        p->mUnk688.z = yaw;
    }
    EulerNormalize(&p->mUnk688, &p->mUnk688);
    RadToFixed(&angles, &p->mUnk688);
    fn_8009F028(p, &angles);
    if (posDone && angleDone) {
        p->mFlags &= ~0x1000;
        p->mFlags |= 0x2000;
        if (p->mUnk1C5C) {
            p->mUnk1C5C(p, p->mUnk1C60);
        }
    }
}

struct GhostSlot;
struct FxActor;
int GhostPossessAttempt(GhostSlot* self);
int GhostPossessBegin(GhostSlot* self, GhostSlot* target, int mode);
int GhostPossessNotify(GhostSlot* self, GhostSlot* target, int mode);
void FxEmitterSetup(FxActor* actor, int owner);
extern "C" int fn_802837C4(int a);
int ArtImage(int event);
int GameEvent(int event, int arg);
const char* StrFindKeySkip(u32 key);
void HudMessage(int hud, const char* text, float r, float g, float b);
int AssetFind(u32 table, u32 key);
extern "C" int fn_8004D9CC(Actor* p, int value, Actor* target);
extern "C" void fn_8004FD70(Actor* a);

// fn_8004FD70's body: retail repeats the whole block inside fn_8004D2D8, which comes before it.
static inline void ReleaseBlurFx(Actor* a)
{
    if (a->mFontA != -1) {
        FontRelease(a->mFontA);
        a->mFontA = -1;
    }
    if (a->mFontB != -1) {
        FontRelease(a->mFontB);
        a->mFontB = -1;
    }
    if (a->mUnk14B8 != -1) {
        fn_8016EEF4(a->mUnk14B8);
        a->mUnk14B8 = -1;
    }
}

// Ids of the objects a player can act on (pointed to by the player at 0x1288).
struct PlayerTargetIds {
    u8 mUnk00[4];     // 0x00
    u32 mUnk04;       // 0x04
    u8 mUnk08[0x2C];  // 0x08
    u32 mUnk34;       // 0x34
    u8 mUnk38[0x14];  // 0x38
    u32 mUnk4C;       // 0x4C
    u8 mUnk50[0x2C];  // 0x50
    u32 mUnk7C;       // 0x7C
    u8 mUnk80[0x14];  // 0x80
    u32 mUnk94;       // 0x94
    u8 mUnk98[0x14];  // 0x98
    u32 mUnkAC;       // 0xAC
    u8 mUnkB0[0x14];  // 0xB0
    u32 mUnkC4;       // 0xC4
};

extern "C" int fn_8020B97C(void* obj);
int HostIsActive(Actor* p);
int Fn800816B0(void);
int HasCondition(void* conditions, int which);
float GfxOwnerBrightness(u32 id);
void PlayerResetGunMotionFlags(void* p);
Actor* ZoneGetLinked(Actor* actor);
extern "C" void fn_80163918(float a, float b, float c, float d, float e, Hud* hud, HudElem* el);
extern "C" int fn_800E7C44(Actor* p, u32 hash);
extern "C" void fn_800E7B5C(Actor* p, u32 hash, int time);
extern "C" int fn_800E7A64(Actor* p, u32 hash);
extern "C" int fn_80064038(Actor* p);
extern "C" void fn_8004D2D8(Actor* p, int emitter);
extern "C" int FxStart(void* fx, int a, int b);
void* FxFind(const char* name);
extern float lbl_804D279C;
extern float lbl_804D27A0;
extern float lbl_804D27A4;
extern float lbl_804D27A8;
extern float lbl_804D27AC;
extern float lbl_804D27B0;
extern float lbl_804D27B4;

// 0x8004C9C8: the action buttons: fills the struggle meters while held, else acts on what the player looks at
extern "C" void fn_8004C9C8(Actor* p)
{
    int mode = fn_802A1D04();
    int locked = 0;
    if (Fn800816B0() > -1 || fn_8020B97C(p) != 0 || HostIsActive(p) != 0 || p->mUnk2740 == 1 || p->mUnk354 != 0 ||
        p->mUnk358 != 0 || p->mUnk35C != 0 || p->mUnk360 != 0 || p->mUnk1500 <= 0.0f) {
        return;
    }
    if (p->mUnk2794 != 0) {
        QueryInt(((Actor*)p->mUnk2794)->mId, 0x015FE7E1, &locked);
    }
    if (p->mFlags & 0x08000000) {
        if (p->mUnk31C == 1 || p->mUnk31C == 3) {
            p->mUnk2694 += p->mUnk269C * p->mUnk2694 + p->mUnk2698 * (1.0f - p->mUnk2694);
            p->mUnk2694 = p->mUnk2694 < 1.0f ? p->mUnk2694 : 1.0f;
        } else {
            p->mUnk2694 -= 0.001f * p->mUnk14FC * (p->mUnk26A4 * p->mUnk2694 + p->mUnk26A0 * (1.0f - p->mUnk2694));
            p->mUnk2694 = p->mUnk2694 > 0.0f ? p->mUnk2694 : 0.0f;
        }
    } else if (mode == 0 && p->mUnk2794 != 0 && locked == 0) {
        if (p->mUnk31C == 1 || p->mUnk31C == 3) {
            HostObj* by = (HostObj*)p->mUnk2794;
            float boost;
            float step = lbl_804D27A0 * p->mUnk27A0 + lbl_804D279C * (1.0f - p->mUnk27A0);
            if (lbl_804D27AC > 1.0f) {
                boost = (lbl_804D27AC - 1.0f) * (1.0f - p->mUnk5FC) + 1.0f;
                if ((int)(by->mId >> 24) == 0x13 && *by->mKind == 0xFE14BFB5) {
                    boost = 0.5f * (boost - 1.0f) + 1.0f;
                }
            }
            step *= boost;
            step *= lbl_804D27B0;
            p->mUnk27A0 += step;
            if (p->mUnk27A0 > 1.0f) {
                SendC14(((Actor*)p->mUnk2794)->mId, p->mId, 0, 0x771E036F);
                fn_80163918(1.0f, 1.0f, 1.0f, 0.8f, 800.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
            }
        } else {
            float step = 0.001f * p->mUnk14FC * (lbl_804D27A8 * p->mUnk27A0 + lbl_804D27A4 * (1.0f - p->mUnk27A0));
            step *= lbl_804D27B4;
            p->mUnk27A0 -= step;
            p->mUnk27A0 = p->mUnk27A0 > 0.0f ? p->mUnk27A0 : 0.0f;
        }
        return;
    } else if (mode == 0 && p->mHost != 0 && (int)(p->mHost->mId >> 24) == 0x13 &&
               (*((HostObj*)p->mHost)->mKind == 0xAF7258AD || *((HostObj*)p->mHost)->mKind == 0xFE14BFB5) &&
               locked == 0) {
        if (p->mUnk31C == 1 || p->mUnk31C == 3) {
            p->mUnk27A0 += lbl_804D27A0 * p->mUnk27A0 + lbl_804D279C * (1.0f - p->mUnk27A0);
            if (p->mUnk27A0 > 1.0f) {
                Msg400 r;
                int next;
                QueryInt(p->mHost->mId, 0x6C47D293, &next);
                SendC14(p->mHost->mId, p->mId, 0, 0x771E036F);
                GhostNotify(&p->mUnk26E0, 0, 1);
                if (next != -1 && SendMsg(next, 0x400, &r) != 0 && r.actor != 0) {
                    fn_80155A84(&p->mUnk26E0, r.actor, 0);
                }
            }
        } else {
            p->mUnk27A0 -= 0.001f * p->mUnk14FC * (lbl_804D27A8 * p->mUnk27A0 + lbl_804D27A4 * (1.0f - p->mUnk27A0));
            p->mUnk27A0 = p->mUnk27A0 > 0.0f ? p->mUnk27A0 : 0.0f;
        }
    } else if (p->mUnk1D9C == p->mUnk1288->mUnk04 || p->mUnk1D9C == p->mUnk1288->mUnk7C) {
        int canPossess = 0;
        Actor* target = p->mUnk1D68;
        if (p->mUnk1D94 != 0) {
            if ((int)(target->mId >> 24) == 0x13) {
                HostObj* body = (HostObj*)fn_800A3990(target->mId);
                if (HasCondition(body->mConditions, 9) == 0 && HasCondition(body->mConditions, 0xA) == 0 &&
                    (GfxOwnerBrightness(target->mId) <= 0.0f || p->mUnk1C64 != 0 || lbl_804D43F0 != 0)) {
                    canPossess = 1;
                }
            } else {
                canPossess = 1;
            }
        }
        if (canPossess == 1) {
            if (fn_800E7C44(p, p->mUnk1D9C) == 0 && !(p->mFlags4C & 1) && p->mUnk26E8 == 0) {
                FxStart(FxFind("possessionICON"), 0, 0);
            }
            fn_800E7B5C(p, p->mUnk1D9C, fn_800E7A64(p, p->mUnk1D9C));
        } else {
            fn_800E7B5C(p, p->mUnk1D9C, 0);
        }
    }
    if (p->mUnk1D9C == p->mUnk1288->mUnk34) {
        if (p->mUnk1D94 != 0 && (p->mUnk31C == 1 || p->mUnk31C == 3)) {
            Actor* linked = ZoneGetLinked(p);
            PlayerResetGunMotionFlags(p);
            if ((int)(linked->mId >> 24) == 1) {
                fn_80064038(p);
            }
        }
    } else if (p->mUnk1D9C == p->mUnk1288->mUnkAC || p->mUnk1D9C == p->mUnk1288->mUnkC4) {
        if (p->mUnk1D94 != 0 && (p->mUnk31C == 1 || p->mUnk31C == 3) && p->mUnk1D68 != 0) {
            p->mUnk1D6C = 0;
            FxEmitterSetup((FxActor*)p, p->mUnk1D68->mId);
        }
    } else if ((p->mMode == 3 || p->mMode == 0 || p->mMode == 1 || p->mMode == 0x10) &&
               (!(p->mState & 0x00080000) || (p->mState & 0x02000000))) {
        if (p->mUnk588 == 5 || p->mUnk588 == 4) {
            if (p->mUnk1D9C == p->mUnk1288->mUnk04 || p->mUnk1D9C == p->mUnk1288->mUnk7C) {
                if (p->mUnk32C == 1 || p->mUnk32C == 3) {
                    int emitter;
                    QueryInt(p->mId, 0x2DA8293C, &emitter);
                    fn_8004D2D8(p, emitter);
                }
            } else if (p->mUnk31C == 1 || p->mUnk31C == 3) {
                int emitter;
                QueryInt(p->mId, 0x2DA8293C, &emitter);
                fn_8004D2D8(p, emitter);
            }
        } else if (p->mUnk31C == 1 || p->mUnk31C == 3) {
            int emitter;
            QueryInt(p->mId, 0x2DA8293C, &emitter);
            fn_8004D2D8(p, emitter);
        }
    }
}

// 0x8004D2D8: acts on the object under the reticle (possess, show its name or pass it on)
extern "C" void fn_8004D2D8(Actor* p, int emitter)
{
    PlayerMsg409 m;
    Actor* target = p->mUnk1D68;
    m.mTarget = target;
    m.mArg = p->mUnk1D9C;
    m.mFrom = p;
    m.mFromId = fn_800498D0(p);
    m.mId = m.mFromId;
    m.mUnk14 = 0;
    if (p->mUnk1D94 != 0) {
        if (p->mUnk1D9C == p->mUnk1288->mUnk04 || p->mUnk1D9C == p->mUnk1288->mUnk7C) {
            if (!(p->mState & 0x00800000) && 0.0f == p->mUnk2648) {
                if (!PlayerInHostInline(p) || ((int)(target->mId >> 24) == 1 && fn_802837C4(*(int*)((HostObj*)target)->mKind1) == 0)) {
                    // Retail really tests the kind twice (two `bne` in a row on one compare).
                    if ((int)(target->mId >> 24) != 1 ||
                        ((int)(target->mId >> 24) == 1 && fn_802837C4(*(int*)((HostObj*)target)->mKind1) != 0)) {
                        if (GhostPossessAttempt((GhostSlot*)&p->mUnk26E0)) {
                            ReleaseBlurFx(p);
                        }
                    } else {
                        FxEmitterSetup((FxActor*)p, target->mId);
                        p->mUnk1D6C = target;
                        ActorPlayAnim(target->mId, 0xDC35206A, p->mId);
                        int event = GameEvent(0xBAA22E62, ArtImage(*(int*)((HostObj*)target)->mKind1));
                        SendC14(p->mId, target->mId, event, 0xAF699ED0);
                    }
                } else if (p->mUnk273C == 0) {
                    GhostPossessBegin((GhostSlot*)&p->mUnk26E0, (GhostSlot*)target, 1);
                }
            }
        } else if (p->mUnk1D9C == p->mUnk1288->mUnk4C || p->mUnk1D9C == p->mUnk1288->mUnk94) {
            if (0.0f == p->mUnk2648) {
                if (GhostPossessNotify((GhostSlot*)&p->mUnk26E0, (GhostSlot*)target, 1) == 1 && (int)(target->mId >> 24) == 2) {
                    HudMessage(target->mUnk14A4, StrFindKeySkip(0xE7255CF3), 1.0f, 1.0f, 1.0f);
                }
            }
        } else if (p->mUnk1DA0 != 0 && fn_8004D9CC(p, p->mUnk1DA0, target)) {
            p->mUnk1DB8 = p->mUnk1DB4;
            p->mUnk1DB4 = AssetFind(0xC0A77187, 0xAA51D437);
        } else {
            m.mTarget->mHandler(0x409, &m);
        }
    }
}

extern "C" Mtx34* fn_800C6448(void);
extern "C" void fn_8009F63C(Mtx34* out, Mtx34* in);
extern "C" int fn_800758E4(Actor* p, void* a, int b, float dt);
extern "C" void fn_8008F230(int anim, int a, int b, float f);

// 0x8004D604: state enter, sets up the possession camera path from the view to the player
extern "C" int fn_8004D604(Actor* p)
{
    Placement view;
    Placement placement;
    Placement start;
    Placement inverse;
    IVec3 offset;
    IVec3 local;
    MtxGetEuler(&p->mUnk1F0, fn_800C6448());
    PlacementToMatrix((Mtx34*)&view, (PlaceF*)fn_800C6448());
    p->mUnk1F0.x = 0.0f;
    p->mUnk1F0.y = 0.0f;
    p->mUnk650.x = 0.0f;
    p->mUnk650.y = 0.0f;
    p->mUnk650.z = 0.0f;
    placement = view;
    ((Placement*)p)->pos.x = placement.pos.x;
    ((Placement*)p)->pos.y = placement.pos.y;
    start = view;
    offset.x = p->mUnk1480.x;
    offset.y = p->mUnk1480.y;
    offset.z = p->mUnk1480.z;
    fn_8009F63C((Mtx34*)&inverse, (Mtx34*)&placement);
    fn_8009F44C(&local, (Mtx34*)&inverse, &offset);
    placement.pos.x -= local.x;
    placement.pos.y -= local.y;
    placement.pos.z -= local.z;
    p->mUnk1450.pos.x = placement.pos.x;
    p->mUnk1450.pos.y = placement.pos.y;
    p->mUnk1450.pos.z = placement.pos.z;
    ((Placement*)p)->pos.z = p->mUnk1450.pos.z;
    p->mUnk634 = fn_800758E4(p, p->mUnk604Info, 0, 100.0f);
    ((Placement*)p)->pos.z = p->mUnk610 + p->mUnk64C;
    p->mUnk67C.x = ((Placement*)p)->pos.x;
    p->mUnk67C.y = ((Placement*)p)->pos.y;
    p->mUnk67C.z = ((Placement*)p)->pos.z;
    start.pos.x -= local.x;
    start.pos.y -= local.y;
    int drop = ((Placement*)p)->pos.z - (int)p->mUnk610;
    start.pos.z = ((Placement*)p)->pos.z;
    start.pos.z -= drop;
    start.pos.z += (int)p->mUnk148C.z;
    start.pos.z -= local.z;
    p->mUnk1BB8 = p->mUnk1450.pos;
    p->mUnk1BC4.x = start.pos.x;
    p->mUnk1BC4.y = start.pos.y;
    p->mUnk1BC4.z = start.pos.z;
    p->mUnk1BA8 = p->mUnk1450.pos;
    p->mFlags |= 0x8000;
    p->mUnk260 = 0.0f;
    p->mUnk1BB4 = 0.0f;
    fn_8008F230(p->mUnk7C, 0, 1, 250.0f);
    p->mFlags &= ~0x20000;
    return 1;
}

Actor* ZoneGetLinked(Actor* actor);
void PlayerExitHeldSlotState0C(void* owner);
void PlayerSetValue28(void* owner, int value);
void BoneSetMatrix(void* bone, Mtx34* m);
extern "C" void fn_800A025C(Vec3* out, void* m, int row);
extern "C" void fn_800A02C0(Mtx34* m, Vec3* v, int col);
extern "C" int fn_8008ED30(int anim, int a, char* pose, int model);

// 0x8004D9CC: starts the move into a host, if it has an animation for the given action
extern "C" int fn_8004D9CC(Actor* p, int value, Actor* target)
{
    IVec3 rel;
    Vec3 axisX;
    Vec3 axisY;
    Mtx34 hostMtx;
    Placement inverse;
    Mtx34 world;
    char pose[0x1BCC];
    rel.x = p->mUnk1420.pos.x - ((Placement*)target)->pos.x;
    rel.y = p->mUnk1420.pos.y - ((Placement*)target)->pos.y;
    rel.z = p->mUnk1420.pos.z - ((Placement*)target)->pos.z;
    fn_8009F44C(&rel, (Mtx34*)target, &rel);
    p->mUnk1BA8.x = rel.x;
    p->mUnk1BA8.y = rel.y;
    p->mUnk1BA8.z = rel.z;
    fn_8009F63C((Mtx34*)&inverse, (Mtx34*)target);
    ActorGetMatrix(&world, (Actor*)&inverse);
    fn_8009FC6C(&world, (Mtx34*)&p->mUnk1450, &world);
    fn_800A025C(&axisX, &world, 0);
    fn_800A025C(&axisY, &world, 1);
    axisX.x = -axisX.x;
    axisX.y = -axisX.y;
    axisX.z = -axisX.z;
    fn_800A02C0(&world, &axisX, 1);
    fn_800A02C0(&world, &axisY, 0);
    BoneSetMatrix(&p->mUnk1BD0, &world);
    p->mUnk1BF0.x = p->mUnk1BD0.x;
    p->mUnk1BF0.y = p->mUnk1BD0.y;
    p->mUnk1BF0.z = p->mUnk1BD0.z;
    p->mUnk1BF0.w = p->mUnk1BD0.w;
    int anim = fn_800A1BC8(0x3506D0CE, p->mSet[PlayerInHostInline(p)]->mBank, value, p->mUnk7D0, 0);
    int frames = ModelAnimate(p->mModel54, pose, 1);
    if (fn_8008ED30(anim, 0, pose, frames) == 0) {
        return 0;
    }
    ActorGetMatrix(&hostMtx, target);
    ModelSetMatrix(p->mModel54, &hostMtx, pose);
    PlaceF* bone = (PlaceF*)fn_8003A1F0(p->mModel54, pose, frames);
    p->mUnk1D64 = p->mUnk1D68 = p->mUnk1BA0 = ZoneGetLinked(p);
    p->mUnk1BA4 = p->mUnk1D9C;
    PlayerSetValue28(&p->mMode, value);
    fn_8009F63C((Mtx34*)&inverse, (Mtx34*)target);
    ActorGetMatrix(&world, (Actor*)&inverse);
    fn_8009FC6C(&world, (Mtx34*)bone, &world);
    BoneSetMatrix(&p->mUnk1BE0, &world);
    p->mFlags |= 0x4002;
    ActorPlayAnim(target->mId, 0x07747E6C, p->mId);
    p->mUnk650.x = 0.0f;
    p->mUnk650.y = 0.0f;
    p->mUnk650.z = 0.0f;
    p->mUnk260 = 0.0f;
    p->mUnk1BC4.x = bone->pos.x;
    p->mUnk1BC4.y = bone->pos.y;
    p->mUnk1BC4.z = bone->pos.z;
    p->mUnk1BB8.x = p->mUnk1450.pos.x;
    p->mUnk1BB8.y = p->mUnk1450.pos.y;
    p->mUnk1BB8.z = p->mUnk1450.pos.z;
    p->mUnk1BB4 = 0.0f;
    PlayerExitHeldSlotState0C(p);
    fn_8008F230(p->mUnk7C, 0, 1, 250.0f);
    p->mUnk204 = 0.0f;
    return 1;
}

void ScreenPrintf(const char* fmt, ...);
void DebugDrawBoneBox(Vec3* pos, void* mtx, int r, int g, int b);
int FxEmitterStateUpdate(FxActor* actor);
int FxEmitterUpdate(FxActor* actor);
int BeesUpdate(Actor* a);
extern "C" void fn_800647AC(Actor* a, float dt);
extern "C" void fn_80164CB8(Actor* a, int* hud, float dt);
extern "C" int fn_80050850(int a, int b, Actor* p);

// 0x8004DD28: per-frame update of one player's effects and debug printing
extern "C" void fn_8004DD28(Actor* p, int index, float dt)
{
    if (PlayerIsPaused(p) == 1) {
        return;
    }
    if (FxEmitterStateUpdate((FxActor*)p) == 1) {
        return;
    }
    FxEmitterUpdate((FxActor*)p);
    BeesUpdate(p);
    fn_800647AC(p, dt);
    fn_80164CB8(p, &p->mUnk1508, dt);
    if (p->mUnk264C > 0.0f) {
        p->mUnk264C -= dt;
        if (p->mUnk264C <= 0.0f) {
            ActorPlayAnim(p->mId, 0x3F1CB164, p->mId);
            if (p->mFontC != -1) {
                FontRelease(p->mFontC);
                p->mFontC = -1;
            }
            p->mFontC = fn_8007EF48(p->mBody, 1, "White In", 0, 0, 0xC, 0xC, 0xC, (int)fn_80050850, (int)p);
            p->mUnk264C = 0.0f;
        }
    }
    p->mUnk1CC4 = 0;
    if (p->mUnk1C78 != 0) {
        ScreenPrintf("Player Position %d: %d %d %d\n", p - lbl_804D43E0, ((Placement*)p)->pos.x, ((Placement*)p)->pos.y,
                     ((Placement*)p)->pos.z);
    }
    if (p->mUnk1C7C != 0) {
        IVec3* rows = (IVec3*)p;
        Placement camera;
        ScreenPrintf("Player %d Orientation X %d, %d, %d\n", p - lbl_804D43E0, rows[0].x, rows[0].y, rows[0].z);
        ScreenPrintf("Player %d Orientation Y %d, %d, %d\n", p - lbl_804D43E0, rows[1].x, rows[1].y, rows[1].z);
        ScreenPrintf("Player %d Orientation Z %d, %d, %d\n\n", p - lbl_804D43E0, rows[2].x, rows[2].y, rows[2].z);
        PlacementToMatrix((Mtx34*)&camera, (PlaceF*)fn_800C6448());
        IVec3* camRows = (IVec3*)&camera;
        ScreenPrintf("Camera %d Orientation X %d, %d, %d\n", p - lbl_804D43E0, camRows[0].x, camRows[0].y, camRows[0].z);
        ScreenPrintf("Camera %d Orientation Y %d, %d, %d\n", p - lbl_804D43E0, camRows[1].x, camRows[1].y, camRows[1].z);
        ScreenPrintf("Camera %d Orientation Z %d, %d, %d\n", p - lbl_804D43E0, camRows[2].x, camRows[2].y, camRows[2].z);
    }
    if (p->mUnk1C80 != 0) {
        ScreenPrintf("Velocity = %0.2f, %0.2f, %0.2f\n", p->mUnk650.x, p->mUnk650.y, p->mUnk650.z);
    }
    if (p->mUnk1C84 != 0) {
        Box box;
        Mtx34 mtx;
        fn_8016D864(&box, &p->mUnk9F4);
        ActorGetMatrix(&mtx, p);
        DebugDrawBoneBox(&box.min, &mtx, 0xFF, 0, 0);
    }
    if (p->mUnk1C88 != 0) {
        Box box;
        Mtx34 mtx;
        fn_8016D864(&box, &p->mUnkA0C);
        ActorGetMatrix(&mtx, p);
        DebugDrawBoneBox(&box.min, &mtx, 0, 0xFF, 0);
    }
    if (p->mUnk1C8C != 0) {
        Box box;
        Mtx34 mtx;
        fn_8016D864(&box, &p->mUnkA24);
        ActorGetMatrix(&mtx, p);
        DebugDrawBoneBox(&box.min, &mtx, 0, 0, 0xFF);
    }
    if (p->mUnk1C90 != 0) {
        ScreenPrintf("Camera Pitch = %0.9f\n", p->mUnk1F0.x);
    }
}

struct Player {
    void Update(float dt);
};
struct ExtraHolder;
struct ZoneDash;
void ZoneUpdate(void* zone, IVec3* pos);
void HudGaugesSubtract(Hud* hud, float amount);
void ZoneDashUpdate(ZoneDash* dash, Actor* actor);
void ZoneDashInit(ZoneDash* dash);
void ViewBezierPoint(double t, int* path, Vec3* out);
float ViewBezierSweepLen(int* path);
extern "C" void fn_8009F7A8(Mtx34* m, Vec3* dir);
int Fn800F7DEC(int emitter, int id, int msg, int who, void* data);
int ExtraGetId(ExtraHolder* h);
int ExtraTrailUpdate(ExtraHolder* holder, float dt);
void PlayerUpdateGunMotion(float dt, void* owner);
void PlayerUpdateStun(float dt, Player* owner, void* arg);
int HostIsActive(Actor* p);
void HostFreeVisuals(Actor* a);
void Fn8021E654(int value);
extern "C" u32 fn_800E1BD0(void);
extern "C" void fn_800E1B5C(u32 mask);
void HudMenuStartDefault(void);
void HudMenuStartByKey(u32 key);
extern "C" int fn_800515DC(int a, int b, Actor* p);
float StatGet(int stat, int index, int who);
int Rand(void);
void WeatherSetByTypeId(int id, int a, int type);
void WeatherSetSq(float v);
void WeatherSetF8C(float v);
extern "C" void fn_80050178(Actor* p, float dt);
extern "C" void fn_80050894(Actor* p);
extern "C" void fn_800503A8(Actor* p);
extern "C" void fn_800277E0(int id, Vec3* pos, Vec3* dir, float* color, int* delay, float* extra);
extern float lbl_803940A0[4];  // lengths of the four phases of the weather pulse
extern int lbl_804D270C;
extern float lbl_804D2734;
extern float lbl_804D2804;
extern float lbl_804D2810;

// 0x8004E168: per-frame player update: meters, scripted motion, buttons, timers, screen fades and noise
extern "C" void fn_8004E168(Actor* p, int index, float dt)
{
    Mtx34 m;
    Vec3 pos;
    Vec3 dir;
    int emitter;
    int bodyEmitter;
    float level;
    p->mUnk14FC = dt;
    if (p->mUnk1C68 == 0 && !(p->mFlags4C & 1)) {
        if (PlayerInHostInline(p) && (int)(p->mHost->mId >> 24) != 1 && lbl_804D4454 != 0) {
            float used;
            if (fn_8020B97C(p) == 0) {
                used = p->mUnk2734 * (dt / lbl_804D2734);
            } else {
                used = 0.0f;
            }
            float left = p->mUnk2730 - used;
            p->mUnk2730 = 0.0f > left ? 0.0f : left;
        } else if (!PlayerInHostInline(p) && lbl_804D2738 != 0) {
            float used;
            if (fn_8020B97C(p) == 0 && !(p->mState & 0x00400000) && !(p->mFlags & 0x04000000)) {
                used = 6800.0f * (dt / lbl_804D273C);
            } else {
                used = 0.0f;
            }
            if (p->mUnk273C == 0 && p->mUnk2740 == 0) {
                float left = p->mUnk1500 - used;
                p->mUnk1500 = 0.0f > left ? 0.0f : left;
                HudGaugesSubtract((Hud*)p, used);
            }
        }
    }
    ZoneUpdate(p->mUnkA3C, &((Placement*)p)->pos);
    fn_800C5E74(p->mBody);
    if (p->mFlags & 0x4000) {
        fn_8004C3D4(p, dt);
    }
    if (p->mFlags & 0x8000) {
        fn_8004C0F0(p, dt);
    }
    if (p->mFlags & 0x1000) {
        fn_8004C710(p, 0.8f * dt, 0.2f * dt);
    }
    if (p->mFlags & 0x04000000) {
        IVec3 angles;
        Quat rot;
        Quat to;
        Quat from;
        Vec3 euler;
        Vec3 delta;
        Vec3 point;
        p->mUnk650.x = 0.0f;
        p->mUnk650.y = 0.0f;
        p->mUnk650.z = 0.0f;
        p->mUnk1BB4 += dt;
        float travelled = 0.5f * lbl_804D2804 * p->mUnk1BB4 * p->mUnk1BB4;
        float t = LimitFloat(travelled / ViewBezierSweepLen((int*)&p->mUnk1C4C), 1.0f);
        float x = p->mUnk67C.x;
        float y = p->mUnk67C.y;
        float z = p->mUnk67C.z;
        ViewBezierPoint(t, (int*)&p->mUnk1C4C, &point);
        p->mUnk67C.x = point.x;
        p->mUnk67C.y = point.y;
        p->mUnk67C.z = point.z;
        delta.x = point.x - x;
        delta.y = point.y - y;
        delta.z = point.z - z;
        fn_8009F7A8(&m, &delta);
        BoneSetMatrix(&from, &m);
        delta.x = p->mUnk1C1C[3].x - x;
        delta.y = p->mUnk1C1C[3].y - y;
        delta.z = p->mUnk1C1C[3].z - z;
        fn_8009F7A8(&m, &delta);
        BoneSetMatrix(&to, &m);
        float blend = t * lbl_804D2810;
        C_QUATSlerp(&from, &to, &rot, blend < 0.0f ? 0.0f : (blend > 1.0f ? 1.0f : blend));
        BoneGetMatrix(&m, &rot);
        MtxGetEuler(&euler, &m);
        p->mUnk1F0.x = euler.x;
        p->mUnk688.z = euler.z;
        RadToFixed(&angles, &p->mUnk688);
        fn_8009F028(p, &angles);
        if (1.0f == t && p->mUnk1C5C) {
            p->mUnk1C5C(p, p->mUnk1C60);
        }
    }
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    QueryInt(p->mId, 0xDFF3097A, &bodyEmitter);
    if ((u32)Fn800F7DEC(emitter, bodyEmitter, 0x20EE36, PlayerActorId(p), 0) == 0xC0BECF7E) {
        ActorPlayAnim(p->mId, 0x553D805D, p->mId);
    }
    if (ExtraGetId((ExtraHolder*)&p->mUnk27B0) == 0) {
        PlayerUpdateGunMotion(dt, p);
    } else {
        ExtraTrailUpdate((ExtraHolder*)&p->mUnk27B0, dt);
    }
    if (!(p->mFlags & 4)) {
        PlayerUpdateStun(dt, (Player*)p, (void*)index);
    }
    ((Player*)p)->Update(dt);
    if (p->mUnk380 == 1) {
        if (p->mUnk1C64 == 1) {
            p->mUnk1C64 = 0;
            p->mUnk1C68 = 0;
        } else {
            p->mUnk1C64 = 1;
            p->mUnk1C68 = 1;
        }
    }
    if (!(p->mFlags & 0x20)) {
        if ((p->mId & 0xFFFFFF) == FrameCountGet() % lbl_804D43E4 || p->mUnk1D94 != 0) {
            // Retail makes the same call on both sides.
            if (PlayerInHostInline(p)) {
                ZoneDashUpdate((ZoneDash*)&p->mUnk1D64, p);
            } else {
                ZoneDashUpdate((ZoneDash*)&p->mUnk1D64, p);
            }
        }
        if (PlayerInHostInline(p) && !(p->mFlags & 8) && (p->mUnk26D8 != 0 || p->mUnk1C64 != 0) &&
            p->mUnk26DC <= 0.0f && p->mUnk273C == 0 && p->mUnk2798 == -1 && fn_8020B97C(p) == 0 && p->mUnk9E4 == 0 &&
            p->mUnk960 == 0 && p->mUnk964 == 0) {
            GhostNotify(&p->mUnk26E0, 1, 0);
            ZoneDashInit((ZoneDash*)&p->mUnk1D64);
        }
        fn_8004C9C8(p);
    }
    if (PlayerInHostInline(p) && Fn800816B0() <= -1 && fn_8020B97C(p) == 0 && HostIsActive(p) == 0 &&
        p->mUnk2740 != 1 && p->mUnk354 == 0 && p->mUnk358 == 0 && p->mUnk35C == 0 && p->mUnk360 == 0 &&
        p->mUnk5E4 != 0) {
        int pressed = 0;
        Actor* host = p->mHost;
        if (host != 0) {
            if ((int)(host->mId >> 24) == 1) {
                if (p->mUnk31C == 1 || p->mUnk31C == 3) {
                    pressed = 1;
                }
            } else if (p->mUnk328 == 1 || p->mUnk328 == 3) {
                pressed = 1;
            }
        }
        if (pressed == 1) {
            ActorPlayAnim(p->mId, 0xCF0164E2, p->mId);
            if (p->mHost != 0) {
                ActorPlayAnim(p->mHost->mId, 0xCF0164E2, p->mId);
                SendC14(p->mHost->mId, p->mId, 0, 0xCF0164E2);
            }
        }
    }
    p->mUnk263C -= dt;
    p->mUnk263C = p->mUnk263C > 0.0f ? p->mUnk263C : 0.0f;
    if (p->mState & 0x00020000) {
        p->mUnk2640 -= dt;
        if (p->mUnk2640 <= 0.0f) {
            p->mUnk2640 = 3000.0f;
            p->mState &= ~0x00010000;
            p->mState &= ~0x00020000;
            if (p->mUnk27F8 == 1) {
                u32 pads = fn_800E1BD0();
                fn_800E1B5C(pads & ~(1 << p->mUnk58C));
            }
            if (fn_802A1D04() != 3) {
                if (lbl_804D43F0 == 0) {
                    if (p->mUnk9E8 == 0 || p->mUnk9E8 == 1) {
                        HudMenuStartDefault();
                    } else {
                        HudMenuStartByKey(p->mUnk9E8);
                    }
                }
                p->mFontD = fn_8007EF48(p->mBody, 1, "Fade Out", 0, 0, 0xC, 0xC, 0xC, (int)fn_800515DC, (int)p);
            } else {
                int team = PlayerTeam(p->mUnk14A4);
                // Unused; the float initializer makes it a guarded (run-time) static, laid out before its guard byte.
                static int sUnused = (int)3.0f;
                if (0.0f != StatGet(0xE2D6A9C0, 1, team)) {
                    p->mFontD = fn_8007EF48(p->mBody, 1, "Fade Out", 0, 0, 0xC, 0xC, 0xC, (int)fn_800515DC, (int)p);
                }
                Actor* host = p->mHost;
                if (host != 0 && (int)(host->mId >> 24) == 2 &&
                    0.0f != StatGet(0xE2D6A9C0, 1, PlayerTeam(host->mUnk14A4))) {
                    host->mFontD =
                        fn_8007EF48(host->mBody, 1, "Fade Out", 0, 0, 0xC, 0xC, 0xC, (int)fn_800515DC, (int)host);
                }
            }
            HostFreeVisuals(p);
            Fn8021E654(0);
        }
    } else if (p->mState & 0x00010000) {
        p->mUnk2644 -= dt;
    }
    if (p->mUnk2648 > 0.0f) {
        p->mUnk2648 -= dt;
        p->mUnk2648 = p->mUnk2648 > 0.0f ? p->mUnk2648 : 0.0f;
        if (0.0f == p->mUnk2648) {
            SendInt(p->mId, 0x97F8D1A0, 0);
        }
    }
    if (p->mUnk26D8 != 0 || p->mUnk1C64 != 0) {
        if ((p->mUnk350 == 1 || p->mUnk350 == 3) && PadPressed(p->mUnk58C, 0, 8) == 0 &&
            PadPressed(p->mUnk58C, 0, 9) == 0) {
            p->mUnk26DC = 0.0f;
        } else {
            p->mUnk26DC = 750.0f;
        }
    } else {
        p->mUnk26DC = 750.0f;
    }
    p->mUnk2658 -= dt;
    if (p->mUnk2658 <= 0.0f) {
        p->mUnk2658 += (float)(Rand() % 4000 + 5000);
        int inHost = PlayerInHostInline(p);
        u32 asset = AssetFind(0x92234D44, p->mSet[inHost]->mUnk148);
        u32 kind = p->mSet[inHost]->mHash;
        if (kind == 0x04624485 || kind == 0x00013C05 || kind == 0xE0AB9B4F) {
            AskPlayerSlot(p, asset, 0);
        }
    }
    if (-9999.99f != p->mUnk2668 && 0.0f != p->mUnk2668) {
        p->mUnk2668 -= dt;
        if (p->mUnk2668 <= 0.0f) {
            p->mUnk2668 = 0.0f;
            if (p->mUnk14D4 == -1) {
                p->mUnk14D4 = fn_8007EF48(p->mBody, 1, "Lighten Loop", 0, 0, 0, 0, 0, 0, 0);
                p->mUnk14D8 = fn_8007EF48(p->mBody, 1, "Focus Loop", 0, 0, 0, 0, 0, 0, 0);
                p->mUnk14E0 = 1.0f;
            }
        }
    } else if (-9999.99f == p->mUnk2668) {
        p->mUnk14E0 = 0.0f;
        p->mUnk14DC = 0.0f;
        if (p->mUnk14D4 != -1) {
            FontRelease(p->mUnk14D4);
            p->mUnk14D4 = -1;
        }
        if (p->mUnk14D8 != -1) {
            FontRelease(p->mUnk14D8);
            p->mUnk14D8 = -1;
        }
    }
    if (p->mState & 0x00100000) {
        if (p->mUnk1CA0 == 0 && fn_802A1D04() == 0) {
            p->mUnk266C -= dt;
        }
        if (p->mUnk266C <= 0.0f) {
            p->mUnk266C = 0.0f;
        }
    } else {
        p->mUnk266C += dt;
        p->mUnk266C = p->mUnk266C < 5000.0f ? p->mUnk266C : 5000.0f;
    }
    if (PlayerInHostInline(p)) {
        p->mUnk2670 += dt;
    } else {
        p->mUnk2670 = 0.0f;
    }
    fn_80050178(p, dt);
    if (p->mHost != 0 && p->mSet[1] != 0 && p->mSet[1]->mHash == 0x754D16C9) {
        p->mUnk2684 += dt;
        while (p->mUnk2684 > lbl_803940A0[p->mUnk2688]) {
            p->mUnk2684 -= lbl_803940A0[p->mUnk2688];
            p->mUnk2688++;
            if (p->mUnk2688 >= 4) {
                p->mUnk2688 = 0;
            }
        }
        switch (p->mUnk2688) {
        case 0:
            WeatherSetByTypeId(p->mBody, 1, 0x24A738);
            WeatherSetSq(0.0f);
            break;
        case 1:
            WeatherSetByTypeId(p->mBody, 1, 0x04EF19F6);
            WeatherSetSq(p->mUnk2684 / lbl_803940A0[1]);
            break;
        case 2:
            WeatherSetByTypeId(p->mBody, 1, 0x04EF19F6);
            WeatherSetSq(1.0f);
            break;
        case 3:
            WeatherSetByTypeId(p->mBody, 1, 0x04EF19F6);
            WeatherSetSq(1.0f - p->mUnk2684 / lbl_803940A0[3]);
            break;
        }
    } else {
        p->mUnk2684 = 0.0f;
    }
    if (Fn800816B0() != -1) {
        ReleaseBlurFx(p);
    } else if (p->mFontA != -1) {
        float diff = p->mUnk14C8 - p->mUnk14C4;
        float speed;
        if (diff < 0.0) {
            speed = 0.0047f * dt;
        } else {
            speed = 0.0085f * dt;
        }
        if (speed > 1.0f) {
            speed = 1.0f;
        }
        level = diff * speed + p->mUnk14C4 - 1.1920928955078125e-07f;
        level = level < 0.0f ? 0.0f : (level > 1.0f ? 1.0f : level);
        p->mUnk14C4 = level;
        if (p->mUnk14C8 > 1.1920928955078125e-07f || p->mUnk14C4 > 1.1920928955078125e-07f) {
            int fade = (int)(255.0f * level);
            fn_8007EE6C(p->mFontA, 0, 0, 0xFF, 0xFF - fade, 0xFF - fade);
            fn_8007EE6C(p->mFontB, (int)(20.0f * level), 0, 0, 0, 0);
        } else {
            p->mUnk14C8 = 0.0f;
            p->mUnk14C4 = 0.0f;
            ReleaseBlurFx(p);
        }
    }
    if (p->mUnk14E8 > p->mUnk14E4) {
        if (0.0f == p->mUnk14E4) {
            FxStart(FxFind("BarrierPass_NPC"), 0, 0);
        }
        p->mUnk14E4 += 0.01f * dt;
        float target = p->mUnk14E8;
        p->mUnk14E4 = p->mUnk14E4 < target ? p->mUnk14E4 : target;
        p->mUnk14E4 = p->mUnk14E4 < 1.0f ? p->mUnk14E4 : 1.0f;
        WeatherSetF8C(p->mUnk14E4);
    } else {
        p->mUnk14E4 -= 0.003f * dt;
        float target = p->mUnk14E8;
        p->mUnk14E4 = p->mUnk14E4 > target ? p->mUnk14E4 : target;
        p->mUnk14E4 = p->mUnk14E4 > 0.0f ? p->mUnk14E4 : 0.0f;
        WeatherSetF8C(p->mUnk14E4);
    }
    if (p->mUnk14D4 != -1) {
        float diff = p->mUnk14E0 - p->mUnk14DC;
        float speed;
        if (diff < 0.0) {
            speed = 0.0047f * dt;
        } else {
            speed = 0.00015f * dt;
        }
        if (speed > 1.0f) {
            speed = 1.0f;
        }
        p->mUnk14DC += diff * speed;
        level = p->mUnk14DC;
        fn_8007EE6C(p->mUnk14D4, 0, 0, (int)(255.0f * level), 0, 0);
        fn_8007EE6C(p->mUnk14D8, (int)(20.0f * level), 0, 0, 0, 0);
    }
    p->mUnk26B4 += dt;
    p->mUnk26B8 -= dt;
    if (p->mUnk26B8 < 0.0f) {
        p->mUnk26B8 = 0.0f;
        if (lbl_804D270C != -1) {
            fn_8016EEF4(lbl_804D270C);
            lbl_804D270C = -1;
        }
    }
    fn_80050894(p);
    if (p->mUnk1CCC != -1) {
        PlaceF* view = fn_800C6414(p->mBody);
        pos.x = view->pos.x;
        pos.y = view->pos.y;
        pos.z = view->pos.z;
        fn_800A025C(&dir, view, 1);
        fn_800277E0(p->mUnk1CCC, &pos, &dir, 0, 0, 0);
    }
    fn_800503A8(p);
}

// 0x8004F5C0: poses the body and weapon models and merges their bounds
extern "C" void fn_8004F5C0(Actor* p)
{
    Mtx34 m;
    IBox box;
    char* bone;
    int model;
    ActorGetMatrix(&m, p);
    int inHost = PlayerInHostInline(p);
    model = p->mModel54;
    if (inHost) {
        bone = p->mBone1408;
    } else {
        bone = p->mBone1404;
    }
    fn_80039958(p->mModel54, &m, fn_8003A1F0(model, bone, ModelAnimate(model, 0, 0)), &p->mUnkA24, &p->mUnk9F4);
    p->mUnkA24.max.y += 0x80;
    fn_80039958(p->mModel58, &m, WeaponBoneAnim(p), &box, &p->mUnkA0C);
    fn_8016DFBC(&p->mUnkA24, &box);
}

extern "C" void* fn_800F94C8(int camera);
extern "C" PlaceF* fn_800C6510(void* camera);
void MtxSetEuler(Mtx34* m, const Vec3* euler);
extern "C" void fn_800A0168(Mtx34* out, Mtx34* in);
extern "C" void fn_800A0030(Vec3* out, Mtx34* m, Vec3* in);

// 0x8004F7C0: places the player's view point from the nodes of its models
extern "C" void fn_8004F7C0(Actor* p)
{
    Mtx34 inverse;
    Mtx34 rotation;
    PlaceF m;
    IVec3 point;
    IVec3 offset;
    Vec3 delta;
    Vec3 shift;
    if (p->mUnk818(p) & 0x2000) {
        ActorGetMatrix((Mtx34*)&m, p);
        u8* table = (u8*)ModelAnimate(p->mModel58, p->mBone140C, 1);
        ModelSetMatrix(p->mModel58, (Mtx34*)&m, p->mBone140C);
        Vec3* from = &m.pos;
        Vec3* to = &m.pos;
        if (table[p->mUnk12B4] != 0xFF) {
            to = &((PlayerModelNode*)p->mBone140C)[table[p->mUnk12B4]].mPos;
        }
        if (table[p->mUnk12B0] != 0xFF) {
            from = &((PlayerModelNode*)p->mBone140C)[table[p->mUnk12B0]].mPos;
        }
        p->mUnk1480.x = to->x - from->x;
        p->mUnk1480.y = to->y - from->y;
        p->mUnk1480.z = to->z - from->z;
        p->mUnk1480.x = 0.0f;
        p->mUnk1480.y = 0.0f;
        p->mUnk148C.x = p->mUnk1480.x;
        p->mUnk148C.y = p->mUnk1480.y;
        p->mUnk148C.z = p->mUnk1480.z;
        p->mUnk148C.z += ((Placement*)p)->pos.z - p->mUnk610;
        u32 hash = p->mSet[PlayerInHostInline(p)]->mHash;
        if (hash == 0x04624485 || hash == 0x13C05 || hash == 0xE0AB9B4F || hash == 0xFFF5) {
            p->mUnk148C.z += 50.0;
        }
    } else {
        p->mUnk148C.x = p->mUnk1498.x;
        p->mUnk148C.y = p->mUnk1498.y;
        p->mUnk148C.z = p->mUnk1498.z;
    }
    if (!(p->mFlags & 0x20000) && !(p->mFlags & 0x8000)) {
        PlaceF* view;
        u8* table = (u8*)ModelAnimate(p->mModel54, 0, 0);
        Vec3* to = &p->mUnk1450.pos;
        Vec3* from = &p->mUnk1450.pos;
        if (table[p->mUnk12B4] != 0xFF) {
            to = &((PlayerModelNode*)p->mUnk1400)[table[p->mUnk12B4]].mPos;
        }
        if (table[p->mUnk12B0] != 0xFF) {
            from = &((PlayerModelNode*)p->mUnk1400)[table[p->mUnk12B0]].mPos;
        }
        delta.x = to->x - from->x;
        delta.y = to->y - from->y;
        delta.z = to->z - from->z;
        fn_800A0030(&p->mUnk1480, (Mtx34*)&p->mUnk1450, &delta);
        p->mUnk1480.x = 0.0f;
        p->mUnk1480.y = 0.0f;
        p->mUnk148C.z += p->mUnk644;
        point.x = p->mUnk1480.x;
        point.y = p->mUnk1480.y;
        point.z = p->mUnk1480.z;
        if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1) {
            view = &p->mUnk1C0;
        } else {
            view = fn_800C6510(fn_800F94C8(p->mCamera));
        }
        p->mUnk1450 = *view;
        PlacementToMatrix((Mtx34*)&p->mUnk1420, &p->mUnk1450);
        fn_8009F63C(&inverse, (Mtx34*)&p->mUnk1420);
        fn_800A0168(&rotation, (Mtx34*)&p->mUnk1450);
        fn_8009F44C(&offset, &inverse, &point);
        fn_800A0030(&shift, &rotation, &p->mUnk1480);
        p->mUnk1450.pos.x -= shift.x;
        p->mUnk1450.pos.y -= shift.y;
        p->mUnk1450.pos.z -= shift.z;
        p->mUnk1420.pos.x -= offset.x;
        p->mUnk1420.pos.y -= offset.y;
        p->mUnk1420.pos.z -= offset.z;
        if (0.0f != p->mUnk7FC) {
            Vec3 euler;
            MtxGetEuler(&euler, (Mtx34*)&p->mUnk1450);
            euler.x += p->mUnk7FC;
            MtxSetEuler((Mtx34*)&p->mUnk1450, &euler);
            PlacementToMatrix((Mtx34*)&p->mUnk1420, &p->mUnk1450);
        }
        if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1 && 0.0f == ((HostObj*)p->mHost)->mKind1->mUnk4C) {
            IVec3 pos = p->mUnk1420.pos;
            p->mUnk1420 = *(Placement*)p->mHost;
            p->mUnk1420.pos = pos;
            ActorGetMatrix((Mtx34*)&p->mUnk1450, (Actor*)&p->mUnk1420);
        }
        int inHost = PlayerInHostInline(p);
        int model = p->mModel54;
        char* bone;
        if (inHost) {
            bone = p->mBone1408;
        } else {
            bone = p->mBone1404;
        }
        fn_8003A1F0(model, bone, ModelAnimate(model, 0, 0));
    }
}

extern "C" u8* fn_80039638(int model);
extern "C" int fn_800388A4(int model);
extern "C" int fn_800376F0(int model, int node);
extern "C" int fn_80027A58(int a, Vec3* anchor, Vec4* color, int delay, int b);
extern "C" void fn_800277B0(int handle, Vec3* anchor, Vec4* color, int* delay);
extern "C" void fn_80027690(int handle);
void ModelNodeSetup(int a, int b, int c, int d);
extern "C" int rand(void);
extern int lbl_804D43F4;
extern int lbl_804D43F8;
extern int lbl_804D277C;
extern float lbl_804D2780;
extern float lbl_804D2784;
extern float lbl_804D2788;
extern float lbl_804D278C;
extern float lbl_804D2790;
extern float lbl_804D2794;
extern float lbl_804D2798;
extern float lbl_804D4460;
extern float lbl_804D4464;
extern float lbl_804D4468;

// 0x8004FD70: releases the two fonts and the effect of the blur
extern "C" void fn_8004FD70(Actor* a)
{
    ReleaseBlurFx(a);
}

// 0x8004FDE0: the breath puffs coming out of the host's mouth
// Random value in 0..1 (the same inline as in the sibling units).

extern "C" void fn_8004FDE0(Actor* p)
{
    if (PlayerInHostInline(p)) {
        u8* nodes = fn_80039638(p->mModel54);
        int node = nodes[lbl_804D43F4];
        u8* weaponNodes = fn_80039638(p->mModel58);
        int weaponNode = weaponNodes[p->mUnk2618];
        if (lbl_804D43F4 != -1 && p->mUnk2618 != -1 && node != 0xFF && weaponNode != 0xFF && p->mMode != 0xC &&
            (fn_800388A4(p->mModel54) || lbl_804D43F8)) {
            int delay = lbl_804D277C + (int)(lbl_804D2780 * RandUnit());
            float sx;
            float sy;
            float sz;
            Vec4 color;
            Vec3 offset;
            Vec3 pos;
            Mtx34 m;
            u8* table;
            int index;
            Vec3* mouth;
            if (lbl_804D43F0) {
                delay *= 0.5f;
            }
            sx = lbl_804D4460 * RandUnit() + (1.0f - lbl_804D4460);
            sy = lbl_804D4464 * RandUnit() + (1.0f - lbl_804D4464);
            sz = lbl_804D4468 * RandUnit() + (1.0f - lbl_804D4468);
            color.x = lbl_804D2790 * sx;
            color.y = lbl_804D2794 * sy;
            color.z = lbl_804D2798 * sz;
            color.w = 1.0f;
            table = (u8*)ModelAnimate(p->mModel54, 0, 0);
            index = fn_800376F0(p->mModel54, lbl_804D43F4);
            offset.x = lbl_804D2784;
            offset.y = lbl_804D2788;
            offset.z = lbl_804D278C;
            fn_800A0168(&m, (Mtx34*)&p->mUnk1C0);
            fn_800A0030(&offset, &m, &offset);
            mouth = &((PlayerModelNode*)p->mUnk1400)[table[index]].mPos;
            pos.x = offset.x + mouth->x;
            pos.y = offset.y + mouth->y;
            pos.z = offset.z + mouth->z;
            if (p->mUnk2614 == -1) {
                p->mUnk2614 = fn_80027A58(1, &pos, &color, delay, 9);
            } else {
                fn_800277B0(p->mUnk2614, &pos, &color, &delay);
            }
            ModelNodeSetup(p->mModel58, p->mUnk2618, 1, 1);
        } else {
            if (p->mUnk2614 != -1) {
                fn_80027690(p->mUnk2614);
                p->mUnk2614 = -1;
            }
            ModelNodeSetup(p->mModel58, p->mUnk2618, 0, 1);
        }
    } else {
        if (p->mUnk2614 != -1) {
            fn_80027690(p->mUnk2614);
            p->mUnk2614 = -1;
        }
        ModelNodeSetup(p->mModel58, p->mUnk2618, 0, 1);
    }
}

extern int lbl_804D43F0;
extern float lbl_804D2718;
extern float lbl_804D271C;

void WeatherSetByTypeId(int id, int a, int type);
int WeatherGetTypeId(int id, int a);
void WeatherSetRainB(float rain);
extern "C" float fn_800A1394(float a);
extern "C" void fn_80163554(void* hud, float t);
extern "C" int fn_800E1C04(int chan, int mode, int time, int a, int b, int c, int d);
void* FxFind(const char* name);
extern "C" int FxStart(void* fx, int a, int b);

// 0x80050178: heartbeat effect (only while the player is a ghost)
extern "C" void fn_80050178(Actor* p, float dt)
{
    float old = p->mUnk2674;
    if (!PlayerInHostInline(p) && p->mUnk273C == 0 && p->mUnk2740 == 0) {
        float step = dt * (5.5f * p->mUnk267C);
        p->mUnk2674 += step;
        p->mUnk155C += step;
        if (p->mUnk267C <= 0.0f) {
            p->mUnk155C = 0.0f;
        }
        p->mUnk2678 = 0.25f * step + p->mUnk2678;
        if (p->mUnk2674 >= 5000.0f || (p->mUnk2674 >= 2500.0f && old < 2500.0f)) {
            FxStart(FxFind("Heartbeat_Single"), 0, 0);
            fn_800E1C04(p->mUnk58C, 4, 0x12C, 0x50, 0x50, 0x64, 0x64);
            p->mUnk2674 = 0.0f;
        }
        if (p->mUnk2678 >= 5000.0f) {
            p->mUnk2678 = 0.0f;
        }
        if (p->mUnk267C > 0.0f) {
            float t = 0.35f + p->mUnk2674 / 5000.0f;
            if (t > 1.0f) {
                t -= 1.0f;
            }
            fn_80163554(p, t);
            if (lbl_804D43F0 == 0) {
                WeatherSetByTypeId(p->mBody, 0, 0x5EAC46DA);
            }
            WeatherSetRainB(10.0f * fn_800A1394(360.0f * (p->mUnk2678 / 5000.0f)) + 10.0f);
        } else {
            if (WeatherGetTypeId(p->mBody, 0) == 0x5EAC46DA && p->mMode != 0xD && p->mMode != 0x18) {
                WeatherSetByTypeId(p->mBody, 0, 0x86DF6221);
            }
            p->mUnk2678 = 3750.0f;
        }
    } else {
        p->mUnk2674 = 0.0f;
    }
}

float MusicProgress(void);
static const float sFovTable[5] = { 4080.0f, 5440.0f, 6800.0f, 8160.0f, 9520.0f };
void HudMsgDispatch(void* a, int msg, void* data, int b);

// Field of view the player chose in the options (message 0x41E to the HUD).
static inline void OptionFov(Actor* p, float* out)
{
    QueryMsg q;
    *(int*)&q.result = p->mId;
    q.hash = 0x0E4043D9;
    HudMsgDispatch(0, 0x41E, &q, 0);
    *out = sFovTable[*(int*)&q.result];
}

// The most the player's own meter can hold (retail runs the same choice in fn_8005AB58 and fn_80060760).
static inline void GhostMaxValue(Actor* p, float* out)
{
    if (fn_802A1D04() == 3) {
        if (p->mUnk2798 != -1) {
            OptionFov(p, out);
        } else {
            *out = 6800.0f * (1.0003f * MusicProgress());
        }
    } else if (fn_802A1D04() != 0) {
        OptionFov(p, out);
    } else {
        *out = 6800.0f * (1.0003f * MusicProgress());
    }
}

extern "C" void fn_800770F8(Actor* p, float* a, float* b, float* c);
extern "C" float fn_800A1418(float value);
extern "C" void fn_800B42E0(Vec3* pos, int actor, int priority, u32 flags, float value);
extern "C" void fn_800B4C50(Vec3* pos, int actor, int priority, u32 flags, float value, float radius);

// The engine's inline Max, as in other units.
inline float Max(float a, float b) { return a > b ? a : b; }

// 0x800503A8: raises the noise/visibility events of the player (ghost or host)
extern "C" void fn_800503A8(Actor* p)
{
    Vec3 pos;
    u32 mask;
    int id = p->mId;
    int emitter;
    pos.x = ((Placement*)p)->pos.x;
    pos.y = ((Placement*)p)->pos.y;
    pos.z = ((Placement*)p)->pos.z;
    mask = 0;
    QueryInt(p->mId, 0xDFF3097A, &emitter);
    if (p->mUnk7D0 == 0) {
        mask |= 0x10;
    }
    if (fn_800F7A90(emitter) != 0x9860B61C) {
        mask |= 0x10;
    }
    if (p->mUnk273C != 0 && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1) {
        mask |= 4;
    } else if (PlayerInHostInline(p) && p->mUnk2670 < 8000.0f) {
        mask |= 0x20;
    }
    if (!PlayerInHostInline(p)) {
        if (p->mState & 0x400000) {
            return;
        }
        if (fn_802A1D04() == 3) {
            float b;
            float a;
            float scale;
            fn_800770F8(p, &a, &b, 0);
            float level = a > b ? a : b;
            if (p->mUnk26B4 < 500.0f || 0.0f != level) {
                scale = (500.0f - p->mUnk26B4) / 500.0f;
                scale = scale > level ? scale : level;
                scale = scale < 0.0f ? 0.0f : (scale > 1.0f ? 1.0f : scale);
                level = scale * (0.75f - 0.25f * fn_800A1418(360.0f * (p->mUnk26BC / 1500.0f)));
            } else {
                p->mUnk26BC = 750.0f;
            }
            if (!(level > 1.1920928955078125e-07f)) {
                return;
            }
        }
        fn_800B42E0(&pos, id, 1, mask | 1, 101.0f);
        fn_800B4C50(&pos, id, 4, mask | 1, 201.0f, 1001.0f);
    } else if ((int)(p->mHost->mId >> 24) == 1) {
        if (fn_800F7A90(emitter) == 0x9860B61C || p->mSet[1]->mHash == 0xEDEDAD42 || lbl_804D43F0 != 0) {
            fn_800B42E0(&pos, id, 4, mask | 0x40, 101.0f);
            fn_800B42E0(&pos, id, 1, mask | 1, 101.0f);
            fn_800B4C50(&pos, id, 4, mask | 1, 201.0f, 1001.0f);
        }
    } else {
        if (p->mFlags & 0x400000) {
            fn_800B42E0(&pos, id, 1, mask | 2, 101.0f);
        } else {
            fn_800B42E0(&pos, id, 4, mask | 2, 101.0f);
        }
        fn_800B42E0(&pos, id, 1, mask | 1, 101.0f);
        fn_800B4C50(&pos, id, 4, mask | 2, 201.0f, 5001.0f);
    }
}

// 0x800507B4: state enter, shows the "White Out" font
extern "C" void fn_800507B4(Actor* p)
{
    if (p->mFontC != -1) {
        FontRelease(p->mFontC);
        p->mFontC = -1;
    }
    p->mFontC = fn_8007EF48(p->mBody, 1, "White Out", 0, 0, 0xC, 0xC, 0xC, 0, (int)p);
    if (lbl_804D43F0 != 0) {
        p->mUnk264C = lbl_804D271C;
    } else {
        p->mUnk264C = lbl_804D2718;
    }
}

// Matrix query on the player (bone index first).
struct PlayerMtxArgs {
    Actor* mPlayer;   // 0x00
    short mBone;      // 0x04
    Placement* mBones;  // 0x08
    u8 mUnk0C[4];     // 0x0C
    Placement mMtx;   // 0x10
};
extern "C" Placement* fn_8003A3F0(int model, int a, int anim);

// 0x80050850: state exit, releases the third font
extern "C" int fn_80050850(int a, int b, Actor* p)
{
    if (p->mFontC != -1) {
        FontRelease(p->mFontC);
        p->mFontC = -1;
    }
    return 0;
}

void GhostNotify(void* p, int a, int b);
extern "C" void fn_800FC764(u32 id, int a);

// Context of a player query: the player first.
struct PlayerQueryArgs {
    u8 mUnk00[0xC];
    float mUnk0C;     // 0x0C
};
struct PlayerQuery {
    Actor* mPlayer;   // 0x00
    PlayerQueryArgs* mUnk04;  // 0x04
    int mUnk08;       // 0x08
    int mUnkC;        // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14
    int mUnk18;       // 0x18
    u8 mUnk1C[0x38 - 0x1C];
    int mId;          // 0x38
};

extern "C" int fn_80051188(PlayerQuery* q, int* out);
extern "C" int fn_8001F928(Actor* obj, PlayerHitSegment* seg, u32 mask, void* callback, int* ctx);
extern "C" int fn_800F8AF4(int id);
void Fn800F7F5C(int emitter, int id, int msg, int arg, void* info, float dt);

struct ExtraHolder;
int ActorPlayAnim(int actor, u32 anim, int arg);
void PlayerSetTurnPreset(Player* p, int mode);
void ExtraTrailAttach(ExtraHolder* h);
void fn_8006D038(void* p);
int ExtraCopy(ExtraHolder* dst, ExtraHolder* src);
void HostAction(Actor* a);
int ExtraGetId(ExtraHolder* h);
extern int lbl_804D4458;

// The same choice as GhostMaxValue, returning the value. Kept apart: here retail gives the two query blocks ascending
// stack slots (locals of the inline itself), in the users of GhostMaxValue descending ones (nested inline).
static inline float GhostMaxMeter(Actor* p)
{
    if (fn_802A1D04() == 3) {
        if (p->mUnk2798 != -1) {
            QueryMsg q;
            *(int*)&q.result = p->mId;
            q.hash = 0x0E4043D9;
            HudMsgDispatch(0, 0x41E, &q, 0);
            return sFovTable[*(int*)&q.result];
        }
        return 6800.0f * (1.0003f * MusicProgress());
    }
    if (fn_802A1D04() != 0) {
        QueryMsg q;
        *(int*)&q.result = p->mId;
        q.hash = 0x0E4043D9;
        HudMsgDispatch(0, 0x41E, &q, 0);
        return sFovTable[*(int*)&q.result];
    }
    return 6800.0f * (1.0003f * MusicProgress());
}

// 0x80050894: per-frame host/ghost transitions, field of view and the heartbeat strength
extern "C" void fn_80050894(Actor* p)
{
    int inHost = PlayerInHostInline(p);
    int state = 0;
    float range;
    if (p->mUnk9E4 != 0) {
        state = 5;
    } else if (inHost) {
        if (lbl_804D43F0 != 0 || lbl_804D4458 == 1) {
            state = 4;
        } else if (p->mUnk2730 <= 0.0f) {
            if (ActorPlayAnim(p->mHost->mId, 0xE9FE6189, 0)) {
                p->mUnk9E4 = 0;
                state = 3;
            } else {
                state = 2;
            }
        }
    } else {
        state = 1;
    }
    switch (state) {
    case 4:
        if (inHost && p->mUnk2730 <= 0.0f && p->mUnk273C == 0 && p->mUnk2740 == 0) {
            p->mUnk1500 -= 6800.0f * (1.0003f * MusicProgress());
            if (p->mMode != 0xD && p->mMode != 0x18) {
                p->mUnk650.x = 0.0f;
                p->mUnk650.y = 0.0f;
                p->mUnk650.z = 0.0f;
                PlayerSetTurnPreset((Player*)p, 0);
                if (p->mSet[1] != 0 && *(int*)((u8*)p->mSet[1] + 0x16C) != 0) {
                    ExtraTrailAttach((ExtraHolder*)&p->mUnk27B0);
                }
                fn_8006D038(p);
            }
        }
        break;
    case 3:
        if (inHost && p->mUnk2730 <= 0.0f && p->mUnk964 == 0 && p->mUnk960 == 0) {
            struct {
                Actor* mPlayer;
                int mUnk04;
                int mUnk08;
                int mUnk0C;
            } m;
            m.mPlayer = p;
            m.mUnk04 = 1;
            m.mUnk08 = 6;
            SendMsg(p->mId, 0x40D, &m);
            p->mUnk650.x = 0.0f;
            p->mUnk650.y = 0.0f;
            p->mUnk650.z = 0.0f;
            PlayerSetTurnPreset((Player*)p, 0);
            HostAction(p);
        }
        break;
    case 2:
        if (inHost && p->mUnk2730 <= 0.0f && p->mUnk273C == 0 && p->mUnk2740 == 0) {
            if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 0x13 && *(ExtraHolder**)((u8*)p->mHost + 0x5F0) != 0) {
                ExtraCopy(*(ExtraHolder**)((u8*)p->mHost + 0x5F0), (ExtraHolder*)&p->mUnk27B0);
            }
            GhostNotify(&p->mUnk26E0, 0, 1);
        }
        break;
    case 1:
        if (p->mUnk1500 <= 0.0f && p->mMode != 0xD && p->mMode != 0x18) {
            p->mUnk650.x = 0.0f;
            p->mUnk650.y = 0.0f;
            p->mUnk650.z = 0.0f;
            PlayerSetTurnPreset((Player*)p, 0);
            fn_8006D038(p);
            if (fn_802A1D04() == 2 || fn_802A1D04() == 1) {
                if (!(p->mFlags & 0x400)) {
                    SendC14(0x4B000000, p->mId, -1, 0x53D74347);
                }
            }
        }
        break;
    case 5:
        if (p->mUnk9E4 != 0 && p->mUnk27FC == 0 && p->mUnk964 == 0 && p->mUnk960 == 0) {
            struct {
                Actor* mPlayer;
                int mUnk04;
                int mUnk08;
                int mUnk0C;
            } m;
            p->mUnk1500 = 0.0f;
            m.mPlayer = p;
            m.mUnk04 = 1;
            m.mUnk08 = 6;
            SendMsg(p->mId, 0x40D, &m);
            p->mUnk650.x = 0.0f;
            p->mUnk650.y = 0.0f;
            p->mUnk650.z = 0.0f;
            PlayerSetTurnPreset((Player*)p, 0);
            HostAction(p);
        }
        break;
    }
    range = 0.2f * GhostMaxMeter(p);
    if (PlayerInHostInline(p)) {
        p->mUnk267C = 0.0f;
    } else {
        float meter = p->mUnk1500;
        if (meter > 0.0f && meter <= range) {
            p->mUnk267C = 1.0f - 0.5f * meter / range;
        } else {
            p->mUnk267C = 0.0f;
        }
    }
    p->mFlags &= ~0x400;
    if ((p->mState & 0x10000) && !(p->mState & 0x20000)) {
        int trail = ExtraGetId((ExtraHolder*)&p->mUnk27B0);
        if (lbl_804D43F0 != 0 && p->mUnk2644 <= 0.0f) {
            p->mUnk2640 = p->mUnk2644 = 1500.0f;
            trail = 2;
        }
        if (trail == 2) {
            p->mState |= 0x20000;
        }
    }
    p->mUnk1504 = p->mUnk1500;
}

// 0x80050EB0: looks for a target below the player and feeds the player's particle effects
extern "C" void fn_80050EB0(Actor* p)
{
    u32 ownerId = fn_800498D0(p);
    PlayerHitSegment seg;
    Vec3 pos;
    int hit[3];
    int i;
    int emitter;
    int other;
    seg.mStart = *(IVec3*)((u8*)p + 0x24);
    seg.mEnd = *(IVec3*)((u8*)p + 0x24);
    seg.mEnd.z -= 0x1000;
    if (fn_8001F928(p, &seg, 0x10000000, (void*)fn_80051188, hit)) {
        p->mUnk62C = hit[2];
    }
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    QueryInt(p->mUnk62C, 0x5C8F66F9, &other);
    i = fn_800F81EC(emitter) - 1;
    pos.x = ((Placement*)p)->pos.x;
    pos.y = ((Placement*)p)->pos.y;
    pos.z = ((Placement*)p)->pos.z;
    for (; i >= 0; i--) {
        int id = fn_800F8130(emitter, i);
        switch (fn_800F8AF4(id)) {
        case 0x154F7C95:
        case 0xFAD5AC93:
        case 0xE54B6BDB:
        case 0xDBEC014D:
        case 0x114F1979:
        case 0x6B4B4A10:
        case 0x21425B82:
        case 0x6BA1BC35:
            Fn800F7F5C(emitter, id, 0x2026EF, ownerId, &pos, p->mUnk14FC);
            fn_800F825C(emitter, id, 1);
            break;
        }
    }
}

// 0x80051188
extern "C" int fn_80051188(PlayerQuery* q, int* out)
{
    Actor* p = q->mPlayer;
    if (p != 0) {
        Msg400 m;
        if ((int)fn_800498D0(p) != -1 && !PlayerInHostInline(p)) {
            return 0;
        }
        m.actor = p;
        q->mPlayer->mHandler(0x400, &m);
        out[0] = q->mId;
        out[1] = q->mUnkC;
        out[2] = m.ownerId;
        return 1;
    }
    out[0] = q->mId;
    out[1] = q->mUnkC;
    out[2] = -1;
    return 1;
}

extern "C" void fn_80173DD0(int id);
int ActorFn80022FD8(Actor* actor);
void ActorUnlinkOwnerObjects(Actor* a);
void PlayerClearBlend(Player* p);
extern "C" int fn_80051744(int a, int b, Actor* p);
extern "C" void fn_80051788(Actor* p);
void ActorFn800231A8(Actor* actor);
extern "C" void fn_80027690(int handle);
extern "C" void fn_8005B3EC(Actor* p, int asset, int a);
extern "C" void fn_801E4608(Actor* p);
extern "C" void fn_80163FB0(Actor* p);
struct ExtraHolder;
void ExtraTrailRelease(ExtraHolder* h);
extern "C" void fn_80051ADC(int index, int pad);
extern "C" void fn_800A3210(Actor* a);
extern "C" void fn_8009F190(IVec3* out, void* src);
void VecSwapXY2(IVec3* dst, IVec3* src);
extern "C" void fn_8005B148(Actor* a, IVec3* pos, IVec3* rot);
extern "C" void fn_800F96E0(int camera);
int AssetFind(u32 table, u32 key);


// Moves a player to where a PlayerReturnInfo says. Retail repeats the block in fn_800512AC and fn_800541C0, with the
// copied zero of an inline's locals.
static inline int ApplyReturnInfo(PlayerReturnInfo* info)
{
    IVec3* rot = 0;
    IVec3* pos = 0;
    if (info->mFlags & 4) {
        PlayerMtxArgs m;
        IVec3 angles;
        m.mBone = -1;
        if (SendMsg(info->mTarget, 0x402, &m) == 0) {
            return 0;
        }
        fn_8009F190(&angles, &m.mMtx);
        VecSwapXY2(&info->mRot, &angles);
        info->mPos.x = m.mMtx.pos.x;
        info->mPos.y = m.mMtx.pos.y;
        info->mPos.z = m.mMtx.pos.z;
    }
    if (info->mFlags & 2) {
        rot = &info->mRot;
    }
    if (info->mFlags & 1) {
        pos = &info->mPos;
    }
    fn_8005B148(info->mActor, pos, rot);
    return 1;
}

// 0x800512AC: state enter, the player leaves its host and returns to its ghost form
extern "C" void fn_800512AC(Actor* p)
{
    int host = p->mUnk2798;
    fn_80173DD0(0);
    fn_80173DD0(2);
    if (ActorFn80022FD8(p) == 0) {
        ActorFn800231A8(p);
    }
    if (p->mFontD != -1) {
        FontRelease(p->mFontD);
    }
    if (p->mUnk14B4 != -1) {
        FontRelease(p->mUnk14B4);
        p->mUnk14B4 = -1;
    }
    if (p->mUnk2614 != -1) {
        fn_80027690(p->mUnk2614);
        p->mUnk2614 = -1;
    }
    if (p->mUnk261C != -1) {
        fn_80027690(p->mUnk261C);
        p->mUnk261C = -1;
    }
    fn_80051788(p);
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x50EC64DA), 0);
    fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x098E3BF0), 0);
    fn_801E4608(p);
    fn_80163FB0(p);
    ExtraTrailRelease((ExtraHolder*)&p->mUnk27B0);
    lbl_8041FFD8[p->mUnk58C].mUnk8 = p->mUnk588;
    lbl_8041FFD8[p->mUnk58C].mUnk4 = p->mFlags254 & 1;
    lbl_8041FFD8[p->mUnk58C].mUnk10 = p->mFlags584 & 1;
    fn_80051ADC(p - lbl_804D43E0, p->mUnk58C);
    p->mFontD = fn_8007EF48(p->mBody, 1, "Fade In", 0, 0, 0x18, 0x18, 0x18, (int)fn_80051744, (int)p);
    p->mUnk263C = 3000.0f;
    if (host != -1) {
        PlayerReturnInfo req;
        Msg400 r;
        IVec3 angles;
        Actor* body;
        SendMsg(host, 0x400, &r);
        req.mActor = p;
        req.mFlags = 3;
        fn_8009F190(&angles, p);
        VecSwapXY2(&req.mRot, &angles);
        req.mPos = *(IVec3*)((u8*)p + 0x24);
        body = r.actor;
        if (p->mHost != 0) {
            fn_800464A0((GhostSlot*)&p->mUnk26E0);
        }
        fn_800A3210(body);
        fn_80155A84(&p->mUnk26E0, r.actor, 0);
        p->mUnk2798 = host;
        body->mUnk8F8 = 0;
        ApplyReturnInfo(&req);
    }
    fn_800F96E0(p->mCamera);
    SendC14(0x4B000000, p->mId, 0, 0x6C345908);
    PlayerClearBlend((Player*)p);
}

// 0x800515DC: state exit, ends the possession effects
extern "C" int fn_800515DC(int a, int b, Actor* p)
{
    if (p->mFontD != -1) {
        p->mFontD = -1;
    }
    if (lbl_804D43F0 != 0) {
        int host = -1;
        if (p->mHost != 0 && p->mUnk2798 == -1) {
            host = p->mHost->mId;
        }
        GhostNotify(&p->mUnk26E0, 0, 1);
        fn_800FC764(p->mId, 0);
        if (host != -1) {
            fn_800FC764(host, 0);
        }
        SendInt(p->mUnk26CC, 0x7C18FE9E, -1);
        SendInt(p->mUnk26CC, 0x33032FA9, 0);
    }
    return 0;
}

// 0x80051744: state exit, releases the fourth font
extern "C" int fn_80051744(int a, int b, Actor* p)
{
    if (p->mFontD != -1) {
        FontRelease(p->mFontD);
        p->mFontD = -1;
    }
    return 0;
}

struct GhostSlot;
struct Player;
void StatSet(int stat, int index, int who, float value);
extern "C" void fn_80111404(Actor* p);
void GhostRecordReset(GhostSlot* slot);
extern "C" void fn_800390F4(int model);
extern "C" void fn_80090D6C(int anim);
extern "C" void fn_800F86A0(int emitter);
void PlayerResetOffset(Player* p);
extern "C" void fn_80064ED0(struct SoundSlots* s);

// 0x80051788: releases everything the player holds (models, fonts, effects and sounds)
extern "C" void fn_80051788(Actor* p)
{
    if (lbl_804D43F0 != 0) {
        StatSet(0x7BFB940D, 0, p->mHud, 0.0f);
        fn_80111404(p);
    }
    if (p->mHost != 0) {
        GhostNotify(&p->mUnk26E0, 0, 0);
        GhostRecordReset((GhostSlot*)&p->mUnk26E0);
        p->mUnk2794 = 0;
        p->mUnk2798 = -1;
    }
    if (p->mFontA != -1) {
        FontRelease(p->mFontA);
        p->mFontA = -1;
    }
    if (p->mFontB != -1) {
        FontRelease(p->mFontB);
        p->mFontB = -1;
    }
    if (p->mUnk14B8 != -1) {
        fn_8016EEF4(p->mUnk14B8);
        p->mUnk14B8 = -1;
    }
    if (p->mFontC != -1) {
        FontRelease(p->mFontC);
        p->mFontC = -1;
    }
    if (p->mUnk14B0 != -1) {
        FontRelease(p->mUnk14B0);
        p->mUnk14B0 = -1;
    }
    if (p->mUnk14B4 != -1) {
        FontRelease(p->mUnk14B4);
        p->mUnk14B4 = -1;
    }
    if (p->mUnk14D4 != -1) {
        FontRelease(p->mUnk14D4);
        p->mUnk14D4 = -1;
    }
    if (p->mUnk14D8 != -1) {
        FontRelease(p->mUnk14D8);
        p->mUnk14D8 = -1;
    }
    if (p->mUnk5C != -1) {
        fn_800390F4(p->mUnk5C);
        if (p->mUnk5C == p->mModel54) {
            p->mModel54 = -1;
        }
        p->mUnk5C = -1;
    }
    if (p->mUnk60 != -1) {
        fn_800390F4(p->mUnk60);
        if (p->mUnk60 == p->mModel58) {
            p->mModel58 = -1;
        }
        p->mUnk60 = -1;
    }
    if (p->mModel54 != -1) {
        fn_800390F4(p->mModel54);
        p->mModel54 = -1;
    }
    if (p->mModel58 != -1) {
        fn_800390F4(p->mModel58);
        p->mModel58 = -1;
    }
    fn_80090D6C(p->mUnk7C);
    p->mUnk7C = -1;
    fn_80090D6C(p->mUnkD4);
    p->mUnkD4 = -1;
    fn_80064ED0((SoundSlots*)&p->mUnk7C);
    fn_80064ED0((SoundSlots*)&p->mUnkD4);
    fn_800F86A0(p->mUnk127C);
    p->mUnk127C = -1;
    p->mUnk1280 = -1;
    PlayerResetOffset((Player*)p);
    if (ActorFn80022FD8(p) != 0) {
        ActorUnlinkOwnerObjects(p);
    }
    if (p->mUnk15EC == 1) {
        p->mUnk15EC = 0;
    }
}

// Player start (0x54 bytes) of the level file.
struct PlayerStart {
    u8 mUnk00[0xC];   // 0x00
    int mUnk0C;       // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14
    int mUnk18;       // 0x18
    int mUnk1C;       // 0x1C
    u8 mUnk20[0x18];  // 0x20
    int mUnk38[3];    // 0x38
    u8 mUnk44[0xC];   // 0x44
    u8 mUnk50[4];     // 0x50
};
extern PlayerStart* lbl_804D43DC;
extern int lbl_804D43E8;
extern int lbl_804D43EC;
extern "C" void FileFlushBuffer(void* p, int size);
extern "C" void fn_800070C0(void* p);
extern "C" void fn_800070E0(void* p, int size);

// 0x800519D8: level-load callback, reads the player starts
extern "C" void fn_800519D8(int kind, void* data)
{
    if (kind == 2) {
        short* h = (short*)data;
        fn_800070E0(h, 0x10);
        if (h[0] == 8) {
            int n;
            int i;
            lbl_804D43DC = (PlayerStart*)((u8*)data + 0x10);
            n = h[1] > 4 ? 4 : h[1];
            lbl_804D43E4 = n;
            lbl_804D43E8 = n;
            lbl_804D43EC = n;
            for (i = 0; i < lbl_804D43E4; i++) {
                PlayerStart* s = &lbl_804D43DC[i];
                FileFlushBuffer(s, 0xC);
                fn_800070C0(&s->mUnk10);
                fn_800070C0(&s->mUnk14);
                FileFlushBuffer(s->mUnk20, 0x18);
                FileFlushBuffer(s->mUnk38, 0xC);
                FileFlushBuffer(s->mUnk44, 0xC);
                fn_800070C0(&s->mUnk18);
                fn_800070C0(&s->mUnk1C);
                fn_800070C0(&s->mUnk0C);
            }
        }
    }
}

// Setup of a player at level start (fn_80051ADC): its parts in other files.
struct ModelCtx;
struct FearSlots;
struct FxActor;
struct ZoneObject;
struct ZoneList;
struct PlayerMsgArgs;
extern "C" int fn_800541C0(int msg, PlayerMsgArgs* args);
extern "C" int fn_8006353C(int kind, Actor* obj, Actor* p, float distSq);
typedef int (*ActorHandler)(int msg, void* msgData);
void ActorFn8002378C(Actor* actor, int id, void* placement, ActorHandler handler, void* boxA, void* boxB, int flags);
void ZoneActorSetup(Actor* actor);
extern "C" void fn_801656E4(Actor* p, HudElem* elem);
extern "C" void fn_8016523C(Actor* p, HudElem* elem);
unsigned char* NeoAgentFindRecord(void* key);
extern "C" void fn_8009F76C(Actor* p);
extern "C" void fn_80077330(Actor* p, PlayerStart* start);
void ActorStateClear(int* state);
void GhostRecordInit(GhostSlot* self, GhostSlot* owner, int hudSlot, void (*a)(GhostSlot*), void (*b)(GhostSlot*),
                     void (*enter)(GhostSlot*), void (*leave)(GhostSlot*), void (*update)(float));
void ModelCtxInit(ModelCtx* ctx, Vec3* src, int unused, Actor* actor, void* arg);
extern "C" int fn_800F8A30(int id);
extern "C" int fn_800EB1B8(int id, int index);
int Fn800F840C(int emitter, int id, int count);
struct AimBlock;
void AimInputInit(AimBlock* aim, int pad);
int ActorFn80022FD8(Actor* p);
void ActorFn800231A8(Actor* p);
void ZoneInit(void* zone, Actor* owner, IVec3* pos, void* data, int count, float radius);
void ZoneObjectSetSlot14(ZoneObject* obj, unsigned long value);
void ZoneSetCallback(void* zone, int a, int (*callback)(int, Actor*, Actor*), int b, Actor* owner);
void ZoneFlagSet(ZoneList* list, int flag, int on);
extern "C" void fn_800E7E20(Actor* p);
void FxEmitterClearState(FxActor* actor);
void BeesInit(Actor* a);
extern "C" void fn_801E4738(FearSlots* f);
extern "C" void fn_80111654(Actor* p);
extern "C" void fn_80111404(Actor* p);
extern "C" void fn_80088C10(int id, const char* name, int a, int b, int c, int d, int e, int f);
extern "C" void fn_80088FB0(int id, int on);
extern "C" void fn_80088F0C(int id, int on);
void HostReset(Actor* p);
extern float lbl_804D2770;

// The pad settings of a player: fn_80053D08's body, which retail repeats inside fn_80051ADC before it.
static inline void ApplyPadOptions(Actor* p, PadOptions* opt)
{
    p->mUnk588 = opt->mUnk8;
    if (p->mUnk588 == 0) {
        p->mFlags254 |= 1;
        opt->mUnk4 = 1;
        p->mUnk588 = 2;
    }
    if (opt->mUnk4) {
        p->mFlags254 |= 1;
    } else {
        p->mFlags254 &= ~1;
    }
    if (opt->mUnk10) {
        p->mFlags584 |= 1;
    } else {
        p->mFlags584 &= ~1;
    }
    if (!PlayerInHostInline(p)) {
        ActorPlayAnim(0x4E000000, 0xE0BD431C, fn_800498D0(p));
        ActorPlayAnim(0x38000000, 0xE0BD431C, fn_800498D0(p));
    } else {
        ActorPlayAnim(0x4E000000, 0x3C9C44F6, fn_800498D0(p));
        ActorPlayAnim(0x38000000, 0x3C9C44F6, fn_800498D0(p));
        ActorPlayAnim(p->mHost->mId, 0x24AFB4E1, fn_800498D0(p));
    }
}

// 0x80051ADC: sets up player `index` from its start record; `pad` selects its saved pad options
extern "C" void fn_80051ADC(int index, int pad)
{
    PlayerStart* start = &lbl_804D43DC[index];
    if (index < 4) {
        Actor* p = &lbl_804D43E0[index];
        int i;
        int aura;
        int lorbit;
        int spin;
        int spinBack;
        int rspin0;
        int rspin1;
        int rspin2;
        int rspin3;
        int daura0;
        int daura1;
        int extra;
        p->mUnk1D00 = 0;
        p->mUnk2610 = -1;
        p->mUnk27AC = -1;
        p->mUnk27D0 = 0.0f;
        p->mUnk27D4 = 0.0f;
        start->mUnk38[1] = 0;
        start->mUnk38[0] = 0;
        p->mFlags4C = start->mUnk1C;
        ActorFn8002378C(p, fn_800498D0(p), p, (ActorHandler)fn_800541C0, &p->mUnkA24, &p->mUnkA0C, p->mFlags4C);
        ZoneActorSetup(p);
        ZoneDashInit((ZoneDash*)&p->mUnk1D64);
        fn_801656E4(p, (HudElem*)&p->mUnk1508);
        if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) == 0) {
            HudBlockSet(p, &p->mUnk1508, 1);
        } else {
            HudBlockSet(p, &p->mUnk1508, 0);
        }
        int id = (index & 0xFFFFFF) | 0x2000000;
        p->mUnk14F8 = 0;
        p->mUnk14B0 = -1;
        p->mUnk14B4 = -1;
        p->mUnk14F4 = 0;
        p->mUnk14F0 = 0.0f;
        p->mUnk14EC = 0.0f;
        p->mUnk14B8 = -1;
        p->mFontA = -1;
        p->mFontB = -1;
        p->mUnk2674 = 0.0f;
        p->mUnk2678 = 3750.0f;
        p->mUnk267C = 0.0f;
        p->mUnk2684 = 0.0f;
        p->mUnk2688 = 0;
        p->mUnk2694 = 0.0f;
        p->mUnk2698 = 0.0f;
        p->mUnk269C = 0.0f;
        p->mUnk26A0 = 0.0f;
        p->mUnk26A4 = 0.0f;
        p->mUnk2680 = 0.0f;
        p->mUnk27A0 = 0.0f;
        p->mFontC = -1;
        p->mFontD = -1;
        p->mUnk14C4 = 0.0f;
        p->mUnk14C8 = 0.0f;
        p->mUnk14D4 = -1;
        p->mUnk14D8 = -1;
        p->mUnk14DC = 0.0f;
        p->mUnk14E0 = 0.0f;
        p->mUnk14E8 = 0.0f;
        p->mUnk14E4 = 0.0f;
        p->mUnk14FC = 0.0f;
        p->mUnk279C = -1;
        p->mUnk26BC = 0.0f;
        if (lbl_804D43F0 != 0) {
            if (fn_802A1D04() == 3) {
                p->mSet[0] = (PlayerAnimSet*)NeoAgentFindRecord((void*)0x39FBAEA4);
            } else {
                p->mSet[0] = (PlayerAnimSet*)NeoAgentFindRecord((void*)0x3BBB44F4);
            }
        }
        if (p->mSet[0] == 0) {
            p->mSet[0] = (PlayerAnimSet*)NeoAgentFindRecord((void*)0x040A726F);
        }
        p->mSet[1] = 0;
        p->mUnk6C = p->mSet[0]->mParts;
        p->mUnk12B0 = AssetFind(0xF1754BF2, 0x8C73DFA9);
        p->mUnk12B4 = AssetFind(0xF1754BF2, 0x0021C5E0);
        p->mUnk12B8[0] = AssetFind(0xF1754BF2, 0x0024805F);
        p->mUnk12B8[1] = AssetFind(0xF1754BF2, 0x7B91FFD5);
        p->mUnk12B8[2] = AssetFind(0xF1754BF2, 0xB87B120F);
        p->mUnk12B8[3] = AssetFind(0xF1754BF2, 0x922BF04E);
        p->mUnk12B8[4] = AssetFind(0xF1754BF2, 0x765B2B84);
        p->mUnk12B8[5] = AssetFind(0xF1754BF2, 0x04A53FC1);
        p->mUnk12B8[6] = AssetFind(0xF1754BF2, 0x0450B2BB);
        p->mUnk12B8[7] = AssetFind(0xF1754BF2, 0x04A48BC0);
        p->mUnk12B8[8] = AssetFind(0xF1754BF2, 0x044FFEBA);
        p->mUnk12B8[9] = AssetFind(0xF1754BF2, 0x922BF04F);
        p->mUnk12B8[10] = AssetFind(0xF1754BF2, 0x04B71843);
        p->mUnk12B8[11] = AssetFind(0xF1754BF2, 0x5C6263BD);
        p->mUnk12B8[12] = AssetFind(0xF1754BF2, 0xD5FCFDC3);
        p->mUnk12B8[13] = AssetFind(0xF1754BF2, 0x967DAAC6);
        p->mUnk12B8[14] = AssetFind(0xF1754BF2, 0x101844CC);
        p->mUnk12B8[15] = AssetFind(0xF1754BF2, 0xD9404234);
        p->mUnk12B8[16] = AssetFind(0xF1754BF2, 0x48874F6E);
        p->mUnk12B8[17] = AssetFind(0xF1754BF2, 0x8671DB2A);
        p->mUnk12B8[18] = AssetFind(0xF1754BF2, 0x90AEEEE4);
        p->mUnk12B8[19] = AssetFind(0xF1754BF2, 0x044E6CA4);
        p->mUnk12B8[20] = AssetFind(0xF1754BF2, 0x04A2F9AA);
        p->mUnk12B8[21] = AssetFind(0xF1754BF2, 0xA14F8EC6);
        p->mUnk12B8[22] = AssetFind(0xF1754BF2, 0xA14F8EC7);
        p->mUnk12B8[23] = AssetFind(0xF1754BF2, 0xA14F8EC8);
        p->mUnk12B8[24] = AssetFind(0xF1754BF2, 0xA14F8EC9);
        p->mUnk12B8[25] = AssetFind(0xF1754BF2, 0xA14F8ECA);
        p->mUnk12B8[26] = AssetFind(0xF1754BF2, 0xA14F8ECB);
        p->mUnk12B8[27] = AssetFind(0xF1754BF2, 0xA14F8ECC);
        p->mUnk12B8[28] = AssetFind(0xF1754BF2, 0xA14F8ECD);
        p->mUnk12B8[29] = AssetFind(0xF1754BF2, 0xA14F8ECE);
        p->mUnk12B8[30] = AssetFind(0xF1754BF2, 0xA14F8EE4);
        p->mUnk12B8[31] = AssetFind(0xF1754BF2, 0xA14F8EE5);
        p->mUnk12B8[32] = AssetFind(0xF1754BF2, 0xA14F8EE6);
        p->mUnk12B8[33] = AssetFind(0xF1754BF2, 0xA14F8EE7);
        p->mUnk12B8[34] = AssetFind(0xF1754BF2, 0xA14F8EE8);
        p->mUnk12B8[35] = AssetFind(0xF1754BF2, 0xA14F8EE9);
        p->mUnk12B8[36] = AssetFind(0xF1754BF2, 0xA14F8EEA);
        p->mUnk12B8[37] = AssetFind(0xF1754BF2, 0xA14F8EEB);
        p->mUnk12B8[38] = AssetFind(0xF1754BF2, 0xA14F8EEC);
        p->mUnk12B8[39] = AssetFind(0xF1754BF2, 0xA14F8EED);
        p->mUnk5C = fn_800391DC(p->mUnk6C[3].mModel);
        p->mUnk60 = fn_800391DC(p->mUnk6C[4].mModel);
        p->mModel54 = p->mUnk5C;
        p->mModel58 = p->mUnk60;
        p->mUnk64 = -1;
        p->mUnk68 = -1;
        p->mUnk9F4 = *fn_8003A18C(p->mUnk5C);
        p->mUnkA24 = *fn_8003A1C0(p->mModel54);
        p->mUnkC8 = ModelBoneCount(p->mUnk5C);
        p->mUnkA0C = *fn_8003A18C(p->mUnk60);
        p->mBoneBoxes = ModelBoneBoxes(p->mUnk60);
        p->mBoneCount120 = ModelBoneCount(p->mUnk60);
        p->mUnk1CBC = fn_80037C20(p->mUnk60);
        p->mUnk64C = ModelBoneMotionZ(p->mUnk60);
        fn_8009F76C(p);
        if (p->mBone1404 == 0) {
            Mtx34 m;
            p->mBone1404 = (char*)VAlloc(ModelBoneCount(p->mUnk5C) * sizeof(PlayerModelNode));
            p->mUnk1400 = (int)p->mBone1404;
            ActorGetMatrix(&m, p);
            ModelAnimate(p->mUnk5C, (char*)p->mUnk1400, 1);
            PlayerModelNode* root = (PlayerModelNode*)p->mUnk1400;
            root->mPos.x = 0.0f;
            root->mPos.y = 0.0f;
            root->mPos.z = 0.0f;
            ModelSetMatrix(p->mUnk5C, &m, (char*)p->mUnk1400);
        }
        if (p->mBone1410 == 0) {
            Mtx34 m;
            int bones = ModelBoneCount(p->mUnk6C[4].mModel);
            for (i = 5; i <= 9; i++) {
                if (bones < ModelBoneCount(p->mUnk6C[i].mModel)) {
                    bones = ModelBoneCount(p->mUnk6C[i].mModel);
                }
            }
            p->mBone1410 = (char*)VAlloc(bones * sizeof(PlayerModelNode));
            p->mBone140C = p->mBone1410;
            ActorGetMatrix(&m, p);
            ModelAnimate(p->mUnk60, p->mBone140C, 1);
            PlayerModelNode* root = (PlayerModelNode*)p->mBone140C;
            root->mPos.x = 0.0f;
            root->mPos.y = 0.0f;
            root->mPos.z = 0.0f;
            ModelSetMatrix(p->mUnk60, &m, p->mBone140C);
        }
        p->mUnk70 = -1;
        p->mUnk74 = -1;
        p->mUnk78 = 0;
        int record = Fn800DF814(0x92D268F0, p->mSet[0]->mUnk04);
        p->mUnk738 = &lbl_804D4488[record];
        lbl_804D4488[19].mUnk1C = 0.75f;
        lbl_804D4488[19].mUnk80 = 3.0f;
        lbl_804D4488[19].mUnk84 = 9.0f;
        CopyTuning();
        ActorGetMatrix((Mtx34*)&p->mUnk1450, p);
        p->mUnk1CB4 = 0;
        fn_80077330(p, start);
        ActorStateClear(&p->mUnk2F0);
        GhostRecordInit((GhostSlot*)&p->mUnk26E0, (GhostSlot*)p, p->mBody, (void (*)(GhostSlot*))fn_8004853C,
                        (void (*)(GhostSlot*))fn_80048428, fn_80047270, fn_800464A0, (void (*)(float))fn_800463F8);
        p->mUnk2794 = 0;
        p->mUnk2798 = -1;
        p->mUnk7C = -1;
        p->mUnkD4 = -1;
        p->mUnk12C = -1;
        fn_80064F24((SoundSlots*)&p->mUnk7C, (int)p, p->mModel54, id);
        fn_80064F24((SoundSlots*)&p->mUnkD4, (int)p, p->mModel58, id);
        Mtx34 mtx;
        ActorGetMatrix(&mtx, p);
        u8* table = (u8*)ModelAnimate(p->mModel58, p->mBone140C, 1);
        ModelSetMatrix(p->mModel58, &mtx, p->mBone140C);
        ReadViewOffset(p, table, (PlaceF*)&mtx);
        p->mUnk26DC = 750.0f;
        p->mUnk26D8 = 1;
        p->mUnk2614 = -1;
        p->mUnk261C = -1;
        p->mUnk2618 = AssetFind(0xD9044CBB, p->mSet[0]->mUnk144);
        if (!(p->mFlags & 0x10)) {
            ModelCtxInit((ModelCtx*)&p->mCamera, (Vec3*)p->mUnk604Info, (int)start, p, (void*)index);
        }
        p->mUnk127C = fn_800F8A30(p->mId);
        int item = Fn800F8A98((u32)p->mSet[0]->mUnk174);
        Fn800F840C(p->mUnk127C, item, 1);
        p->mUnk1280 = item;
        int ammo = fn_800EB1B8(item, 0);
        if (ammo != -1) {
            Fn800F840C(p->mUnk127C, ammo, 9999);
        }
        if (p->mUnk1280 != -1) {
            int file = fn_800F7994(p->mUnk1280, 0x69CABE6D);
            if (p->mUnk1284 != -1) {
                fn_800390F4(p->mUnk1284);
            }
            if (file != -1) {
                p->mUnk1284 = fn_800391DC(file);
            } else {
                p->mUnk1284 = -1;
            }
        }
        CameraSetFov(p->mCamera, lbl_804D629C);
        p->mFovTarget = lbl_804D629C;
        p->mFov = lbl_804D629C;
        int scheme = p->mUnk588;
        AimInputInit((AimBlock*)p->mPadState, pad);
        if (p->mFlags & 0x10) {
            p->mUnk588 = scheme;
        }
        p->mFlags = (p->mFlags & 0x10) | start->mUnk14;
        p->mFlags |= 0x2000000;
        if (ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) != 0) {
            p->mFlags |= 0x1000002;
        }
        if (ActorFn80022FD8(p) == 0) {
            ActorFn800231A8(p);
        }
        p->mUnk2624 = 0.0f;
        p->mUnk2628 = 0.0f;
        p->mUnk262C = 0.0f;
        p->mUnk2630 = 0.0f;
        p->mUnk2634 = 0.0f;
        p->mUnk2638 = 0.0f;
        if (lbl_804D43F0 != 0 || ActorPlayAnim(0x4E000000, 0xF4CEBF7B, 0x4E000000) != 0) {
            WeatherSetByTypeId(p->mBody, 0, 0x24A738);
        } else {
            WeatherSetByTypeId(p->mBody, 0, 0x86DF6221);
        }
        WeatherSetByTypeId(p->mBody, 1, 0x24A738);
        WeatherSetByTypeId(p->mBody, 2, 0x24A738);
        ExtraTrailInit((ExtraHolder*)&p->mUnk27B0, p->mId, p->mModel58, p->mBone140C, 0);
        if (fn_802A1D04() == 3) {
            if (p->mUnk2798 != -1) {
                QueryMsg q;
                *(int*)&q.result = p->mId;
                q.hash = 0x0E4043D9;
                HudMsgDispatch(0, 0x41E, &q, 0);
                p->mUnk1504 = p->mUnk1500 = sFovTable[*(int*)&q.result];
            } else {
                p->mUnk1504 = p->mUnk1500 = 6800.0f * (1.0003f * MusicProgress());
            }
        } else if (fn_802A1D04() != 0) {
            QueryMsg q;
            *(int*)&q.result = p->mId;
            q.hash = 0x0E4043D9;
            HudMsgDispatch(0, 0x41E, &q, 0);
            p->mUnk1504 = p->mUnk1500 = sFovTable[*(int*)&q.result];
        } else {
            p->mUnk1504 = p->mUnk1500 = 6800.0f * (1.0003f * MusicProgress());
        }
        p->mUnk1CD8 = 0;
        p->mUnk14AC = 0;
        p->mUnk1278 = 0;
        ZoneInit(p->mUnkA3C, p, &((Placement*)p)->pos, p->mUnkA78, 0x80, 1000.0f);
        ZoneObjectSetSlot14((ZoneObject*)p->mUnkA3C, 1);
        ZoneSetCallback(p->mUnkA3C, (int)fn_8006353C, (int (*)(int, Actor*, Actor*))fn_8006353C, (int)fn_8006353C, p);
        ZoneFlagSet((ZoneList*)p->mUnkA3C, -1, 1);
        ZoneFlagSet((ZoneList*)p->mUnkA3C, 2, 0);
        ZoneFlagSet((ZoneList*)p->mUnkA3C, 1, 0);
        ZoneFlagSet((ZoneList*)p->mUnkA3C, 0x13, 0);
        ZoneFlagSet((ZoneList*)p->mUnkA3C, 0xA, 0);
        fn_800E7E20(p);
        FxEmitterClearState((FxActor*)p);
        BeesInit(p);
        fn_801E4738((FearSlots*)p);
        fn_801E45C4(p);
        p->mUnk1C68 = 0;
        p->mUnk1C64 = 0;
        p->mUnk1CB0 = lbl_804D4484;
        p->mUnk1C98 = 0;
        p->mUnk1C6C = 0;
        p->mUnk1C70 = 200;
        p->mUnk1C74 = 5;
        p->mUnk1C9C = (u8)(lbl_804D43F0 == 0);
        p->mUnk1CA0 = 0;
        p->mUnk1CA4 = 0;
        p->mUnk1C78 = 0;
        p->mUnk1C7C = 0;
        p->mUnk1C80 = 0;
        p->mUnk1C84 = 0;
        p->mUnk1C88 = 0;
        p->mUnk1C8C = 0;
        p->mUnk1C90 = 0;
        p->mUnk1CA8 = 0;
        p->mUnk1CAC = 0;
        p->mUnk1C94 = 0;
        p->mUnk1C00 = 0;
        if (p->mFlags4C & 0x10000) {
            struct {
                Actor* mFrom;
                int mUnk04[3];
            } m;
            m.mFrom = p;
            m.mUnk04[0] = 0;
            p->mHandler(0xC00, &m);
        }
        if (!(p->mFlags & 0x10)) {
            fn_80111654(p);
        } else {
            fn_80111404(p);
        }
        p->mUnk1CDC = 0.05f;
        p->mUnk1CE0 = 0.05f;
        p->mUnk1CE4[0] = 0x80;
        p->mUnk1CE4[1] = 0x80;
        p->mUnk1CE4[2] = 0x80;
        p->mUnk1CE4[3] = 0xFF;
        p->mUnk1CE8 = 0.5f;
        p->mUnk1CEC = 0.5f;
        p->mUnk1CF0 = 0.0f;
        p->mUnk1CF4 = 0.5f;
        p->mUnk1CF8 = 0.5f;
        p->mUnk1CFC = 0.0f;
        p->mUnk263C = 0.0f;
        p->mUnk2640 = 3000.0f;
        p->mUnk2644 = 1500.0f;
        p->mUnk2648 = 0.0f;
        p->mUnk264C = 0.0f;
        p->mUnk2650 = 200.0f;
        p->mUnk2658 = 0.0f;
        p->mUnk2660 = 0.0f;
        p->mUnk265C = 0.0f;
        p->mUnk266C = 5000.0f;
        p->mUnk26A8 = -1;
        p->mUnk26AC = -1;
        p->mUnk26B0 = -1;
        p->mUnk26B4 = 3.4028235e+38f;
        p->mUnk26B8 = 0.0f;
        p->mUnk26D4 = 0.0f;
        p->mUnk26D0 = 0;
        if (lbl_804D43F0 != 0) {
            p->mFlags |= 0x100000;
        }
        p->mUnk26CC = AssetFind(0xFFFFFFFF, start->mUnk0C);
        p->mFlags |= 0x10;
        p->mUnk1CCC = -1;
        ApplyPadOptions(p, &lbl_8041FFD8[pad]);
        fn_8016523C(p, (HudElem*)&p->mUnk1508);
        SendC14(0x53000000, p->mId, 2, 0x2840341C);
        aura = AssetFind(0xF2E2BEB8, 0x79B7D8D2);
        lorbit = AssetFind(0xF2E2BEB8, 0xB4D05CCB);
        spin = AssetFind(0xF2E2BEB8, 0xDFDC6A4F);
        spinBack = AssetFind(0xF2E2BEB8, 0xF80BE3F2);
        rspin0 = AssetFind(0xF2E2BEB8, 0x4DCA0F72);
        rspin1 = AssetFind(0xF2E2BEB8, 0x4DD826F3);
        rspin2 = AssetFind(0xF2E2BEB8, 0xB99F58D5);
        rspin3 = AssetFind(0xF2E2BEB8, 0xB9AD7056);
        daura0 = AssetFind(0xF2E2BEB8, 0xDE6EC3B4);
        daura1 = AssetFind(0xF2E2BEB8, 0x60DB8A48);
        extra = AssetFind(0xF2E2BEB8, 0xC6AD619D);
        fn_8000F874(spin);
        fn_8000F874(extra);
        if (aura != -1) {
            fn_80088C10(aura, "AURA", 0xFF, 0xFF, 0xFF, 0, 0, 0);
            fn_80088FB0(aura, 1);
            fn_80088F0C(aura, 1);
        }
        if (lorbit != -1) {
            fn_80088C10(lorbit, "LORBIT", 0x14, 0x14, 0x14, 0x2BC, 0, 0);
            fn_80088FB0(lorbit, 1);
            fn_80088F0C(lorbit, 1);
        }
        if (spin != -1) {
            fn_80088C10(spin, "SPIN", 0x12C, 0, 0, 0, 0, 0);
            fn_80088FB0(spin, 1);
            fn_80088F0C(spin, 1);
        }
        if (spinBack != -1) {
            fn_80088C10(spinBack, "SPIN", -0x28, 0, 0, 0, 0, 0);
            fn_80088FB0(spinBack, 1);
            fn_80088F0C(spinBack, 1);
        }
        if (rspin0 != -1) {
            fn_80088C10(rspin0, "RSPIN", 0, 0, 0, 0, 0, 0);
            fn_80088FB0(rspin0, 1);
            fn_80088F0C(rspin0, 1);
        }
        if (rspin1 != -1) {
            fn_80088C10(rspin1, "RSPIN", 0, 0, 0, 0, 0, 0);
            fn_80088FB0(rspin1, 1);
            fn_80088F0C(rspin1, 1);
        }
        if (rspin2 != -1) {
            fn_80088C10(rspin2, "RSPIN", 0, 0, 0, 0, 0, 0);
            fn_80088FB0(rspin2, 1);
            fn_80088F0C(rspin2, 1);
        }
        if (rspin3 != -1) {
            fn_80088C10(rspin3, "RSPIN", 0, 0, 0, 0, 0, 0);
            fn_80088FB0(rspin3, 1);
            fn_80088F0C(rspin3, 1);
        }
        if (daura0 != -1) {
            fn_80088C10(daura0, "DAURA", 0x1E, 0x8C, 0xFF, aura, 0, 0);
            fn_80088FB0(daura0, 1);
            fn_80088F0C(daura0, 1);
        }
        if (daura1 != -1) {
            fn_80088C10(daura1, "DAURA", 0x1E, 0x8C, 0xFF, aura, 0, 0);
            fn_80088FB0(daura1, 1);
            fn_80088F0C(daura1, 1);
        }
        p->mUnk1358[0] = -1;
        p->mUnk1358[1] = -1;
        p->mUnk1358[2] = -1;
        p->mUnk1358[3] = -1;
        p->mUnk1358[4] = -1;
        p->mUnk1358[5] = -1;
        p->mUnk1358[6] = -1;
        p->mUnk1358[7] = -1;
        p->mUnk1358[8] = -1;
        p->mUnk1358[9] = -1;
        p->mUnk1358[10] = -1;
        p->mUnk1358[11] = -1;
        p->mUnk1358[12] = -1;
        p->mUnk1358[13] = -1;
        p->mUnk1358[14] = -1;
        p->mUnk1358[15] = -1;
        p->mUnk1358[16] = -1;
        p->mUnk1358[17] = -1;
        p->mUnk1358[18] = -1;
        p->mUnk1358[19] = -1;
        p->mUnk1358[20] = -1;
        p->mUnk1358[21] = -1;
        p->mUnk1358[22] = -1;
        p->mUnk1358[23] = -1;
        p->mUnk1358[24] = -1;
        p->mUnk1358[25] = -1;
        p->mUnk1358[26] = -1;
        p->mUnk1358[27] = -1;
        p->mUnk1358[28] = -1;
        p->mUnk1358[29] = -1;
        p->mUnk1358[30] = -1;
        p->mUnk1358[31] = -1;
        p->mUnk1358[32] = -1;
        p->mUnk1358[33] = -1;
        p->mUnk1358[34] = -1;
        p->mUnk1358[35] = -1;
        p->mUnk1358[36] = -1;
        p->mUnk1358[37] = -1;
        p->mUnk1358[38] = -1;
        p->mUnk1358[39] = -1;
        p->mUnk1358[40] = -1;
        p->mUnk1358[41] = -1;
        fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x50EC64DA), 1);
        fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x098E3BF0), 1);
        lbl_804D2770 = 0.0f;
        p->mUnk2620 = 0;
        p->mUnk27FC = 0;
        HostReset(p);
    }
}

// 0x800534C4: weather effect and screen window of the host kind the player has entered
extern "C" void fn_800534C4(Actor* p)
{
    switch ((int)p->mSet[1]->mHash) {
    case 0x00013C05:
    case 0x04624485:
    case 0xE0AB9B4F:
        WeatherSetByTypeId(p->mBody, 1, 0x13C05);
        fn_80168B70(0x10C, -0x80, 0x478, -0x1BE, 0, 0);
        break;
    case 0x8C3E2D96:
        WeatherSetByTypeId(p->mBody, 1, 0x8C3E2D96);
        fn_80168B70(0x10C, -0x80, 0x478, -0x1BE, 0, 0);
        break;
    case 0x0001091C:
    case 0xA7F71344:
        WeatherSetByTypeId(p->mBody, 1, 0x1091C);
        fn_80168B70(0x100, -0x76, 0x938, -0x1BE, 0, 0);
        break;
    case 0x6E51CDF1:
    case 0x737CF478:
    case 0x66B15822:
    case 0x29ED29A8:
    case 0x9EC9500A:
    case 0xB4870625:
        WeatherSetByTypeId(p->mBody, 1, 0x93B5D5BA);
        fn_80168B70(0x10C, -0x76, 0x1378, -0x1BE, 0, 0);
        break;
    case 0xE30870DE:
        fn_80168B70(0x104, -0x7A, 0x1E0, -0x1BE, 0, 0);
        break;
    case 0xEDD382AA:
        fn_80168B70(0x102, -0x56, 0x6A0, -0x1BE, 0, 0);
        break;
    case 0x397F8B3A:
        fn_80168B70(0x116, -0x74, 0x5B8, -0x1BE, 0, 0);
        break;
    case 0x5070C422:
    case 0x52259CC1:
    case 0x81206D27:
        fn_80168B70(0x104, -0x78, 0x858, -0x1BE, 0, 0);
        break;
    case 0x4E92CB85:
    case 0xD853C1B7:
        fn_80168B70(0x102, -0x70, 0x800, -0x1BE, 0, 0);
        break;
    case 0x73448161:
    case 0x6BAE4401:
        fn_80168B70(0x104, -0x74, 0x918, -0x1BE, 0, 0);
        break;
    case 0x835526FA:
        fn_80168B70(0x10C, -0x80, 0x938, -0x1BE, 0, 0);
        break;
    case 0x4580AE0D:
        fn_80168B70(0x108, -0x78, 0x538, -0x1BE, 0, 0);
        break;
    case 0x082E3B9E:
        fn_80168B70(0xFA, -0x74, 0x1BB8, -0x1BE, 0, 0);
        break;
    case 0x19873724:
    case 0xEDED775F:
    case 0xEDEDAD42:
        fn_80168B70(0x104, -0x78, 0x798, -0x1BE, 0, 0);
        break;
    case 0x0964BA64:
        fn_80168B70(0x10C, -0x7E, 0xC38, -0x1BE, 0, 0);
        break;
    case 0x766BE3F4:
        fn_80168B70(0xFE, -0x76, 0x19D8, -0x1BE, 0, 0);
        break;
    case 0x58908A41:
    case 0xEF83E138:
    case 0xDF9D37EF:
    case 0xDAB454EC:
    case 0xA4FBA9E1:
        fn_80168B70(0x104, -0x80, 0x1838, -0x1BE, 0, 0);
        break;
    case 0x76970213:
        fn_80168B70(0x102, -0x82, 0x1778, -0x1BE, 0, 0);
        break;
    case 0x00011BAC:
        WeatherSetByTypeId(p->mBody, 1, 0xA51CFA94);
        fn_80168B70(0x100, -0x8C, 0xB98, -0x1BE, 0, 0);
        break;
    case 0x8FA05C1A:
        WeatherSetByTypeId(p->mBody, 1, 0x8FA05C1A);
        fn_80168B70(0x10C, -0x82, 0x8F8, -0x1BE, 0, 0);
        break;
    case 0xA24B5280:
        fn_80168B70(0x100, -0x8C, 0x1198, -0x1BE, 0, 0);
        break;
    case 0xD2F77380:
        fn_80168B70(0xFE, -0x6A, 0x378, -0x1BE, 0, 0);
        break;
    case 0x28DE4F2F:
        fn_80168B70(0x106, -0x78, 0x5D8, -0x1BE, 0, 0);
        break;
    case 0xDB19C0A7:
    case 0x87905FBF:
        fn_80168B70(0xFE, -0x72, 0x1AB8, -0x1BE, 0, 0);
        break;
    case 0x908C31B6:
        fn_80168B70(0xFC, -0x5C, 0x7B8, -0x1BE, 0, 0);
        break;
    case 0x0000FFF5:
        WeatherSetByTypeId(p->mBody, 1, 0x24A738);
        fn_80168B70(0x106, -0x78, 0x3C0, -0x1BE, 0, 0);
        break;
    case 0x3BB8992E:
        fn_80168B70(0xFE, -0x76, 0x1D8, -0x1BE, 0, 0);
        break;
    case 0x3979D982:
        fn_80168B70(0xF0, -0xCC, 0x17B8, -0x1BE, 0, 0);
        break;
    case 0x04A86D09:
        WeatherSetByTypeId(p->mBody, 1, 0x04A86D09);
        fn_80168B70(0x10C, -0x80, 0x478, -0x1BE, 0, 0);
        break;
    case 0x5BC75A8C:
    case 0x7EB3AEC0:
    default:
        fn_80168B70(0x11E, -0x7C, 0xB98, -0x1BE, 0, 0);
        break;
    }
}

// 0x80053D08
// The pad settings of a player (the reverse of the save in fn_80049F70).
extern "C" void fn_80053D08(Actor* p, PadOptions* opt)
{
    ApplyPadOptions(p, opt);
}

// 0x80053F84
extern "C" void fn_80053F84(int v)
{
    lbl_8041FFD8[0].mUnk14 = v;
}

// 0x80053F94
extern "C" void fn_80053F94(int i, int on)
{
    if (on) {
        lbl_8041FFD8[i].mUnkC = 1;
    } else {
        lbl_8041FFD8[i].mUnkC = 0;
    }
}

// 0x80053FD4
extern "C" void fn_80053FD4(int i, int v)
{
    lbl_8041FFD8[i].mUnk8 = v;
}

extern "C" u32 fn_800E1BD0(void);
extern "C" void fn_800E1B5C(u32 mask);

// 0x80053FEC: turns a player's pad on or off in the active pad mask
extern "C" void fn_80053FEC(int i, int on)
{
    u32 mask = fn_800E1BD0();
    if (on == 1) {
        lbl_804D43E0[i].mUnk27F8 = 1;
        fn_800E1B5C(mask | (1 << lbl_804D43E0[i].mUnk58C));
    } else if (on == 0) {
        lbl_804D43E0[i].mUnk27F8 = 0;
        fn_800E1B5C(mask & ~(1 << lbl_804D43E0[i].mUnk58C));
    }
}

// 0x80054094
extern "C" void fn_80054094(int i, int on)
{
    if (on == 1) {
        lbl_804D43E0[i].mFlags254 |= 1;
        lbl_8041FFD8[i].mUnk4 = 1;
    } else {
        lbl_804D43E0[i].mFlags254 &= ~1;
        lbl_8041FFD8[i].mUnk4 = 0;
    }
}

// 0x80054104
extern "C" void fn_80054104(int i, int on)
{
    if (on == 1) {
        lbl_804D43E0[i].mFlags584 |= 1;
        lbl_8041FFD8[i].mUnk10 = 1;
    } else {
        lbl_804D43E0[i].mFlags584 &= ~1;
        lbl_8041FFD8[i].mUnk10 = 0;
    }
}


// 0x80054174: level callback, runs the player query for player i
extern "C" int fn_80054174(int i, int a, Actor** out)
{
    if (lbl_804D43E4 > 0) {
        *out = &lbl_804D43E0[i];
        return fn_800541C0(a, (PlayerMsgArgs*)out);
    }
    return 0;
}

struct FxActor;
struct PlayerSaveStream;
struct PlayerActionArgs;
struct PlayerReachArgs;
struct PlayerItemArgs;
struct PlayerRefillArgs;
struct PlayerFlagArgs;
struct PlayerPlaceArgs;
struct PlayerViewArgs;
struct PlayerJointArgs;
struct PlayerCmdArgs;
struct PlayerDrawArgs;
struct PlayerHitArgs;
struct PlayerRayArgs;
struct PlayerLoadArgs;
struct PlayerSettingArgs;
struct PlayerSignalArgs;
extern "C" int fn_800C5210(int target, int msg, void* data);
extern "C" int fn_80084540(int target, int msg, void* data, int* result);
extern "C" int fn_80055594(PlayerLoadArgs* args);
extern "C" int fn_80055B30(PlayerSignalArgs* args);
extern "C" int fn_800562E0(PlayerSettingArgs* args);
extern "C" int fn_80058688(PlayerSettingArgs* args);
extern "C" int fn_8005955C(PlayerActionArgs* args);
extern "C" int fn_800596FC(PlayerSaveStream* s);
extern "C" int fn_80059BDC(PlayerSaveStream* s);
extern "C" int fn_80059EA4(PlayerReachArgs* args);
extern "C" int fn_8005A4FC(PlayerItemArgs* args);
extern "C" int fn_8005A7A4(PlayerItemArgs* args);
extern "C" int fn_8005AB58(PlayerRefillArgs* args);
extern "C" int fn_8005ADAC(Actor** pp);
extern "C" int fn_8005B010(Actor** pp);
extern "C" int fn_8005CC5C(PlayerFlagArgs* args);
struct PlayerDamageMsg;
extern "C" int fn_8005CDE8(PlayerDamageMsg* m);
extern "C" int fn_8005FAD4(PlayerPlaceArgs* args);
extern "C" int fn_8005FCA4(PlayerPlaceArgs* args);
extern "C" int fn_8005FF50(PlayerMtxArgs* args);
extern "C" int fn_8006018C(PlayerJointArgs* args, int which);
extern "C" int fn_800603D0(PlayerMtxArgs* args);
extern "C" int fn_800605C4(PlayerMtxArgs* args);
extern "C" int fn_80060760(PlayerViewArgs* v);
extern "C" int fn_800608F8(PlayerCmdArgs* args);
extern "C" int fn_80060B7C(PlayerQuery* q);
extern "C" int fn_80060CF0(PlayerDrawArgs* args);
extern "C" int fn_80060E94(PlayerHitArgs* args);
extern "C" int fn_8006106C(PlayerRayArgs* args);
struct PlayerDrawMsg;
extern "C" int fn_800614E0(PlayerDrawMsg* m, int a, int b);
extern "C" int fn_80064FB0(SoundSlots* s, int msg, int* data);
int PlayerHandleSoundMsg(int unused, int msg, int* data);
void ActorFn80022D98(Actor* actor, int a);
void Fn8006CE5C(Player* p, int a, int b, int c, int d, int e, int f);
void fn_8006CF44(void* owner, int a, int b, unsigned int c, int d, int e, int f);
void FxEmitterStart(FxActor* actor, int owner);
void* OwnerGetInfo(u32 id);
extern "C" int fn_801D902C(PlaceF* place, Actor* exclude, void* source, void* blast);
extern "C" int fn_801D9114(PlaceF* place, Actor* exclude, void* source, u32 id);
extern "C" void fn_80037EC0(int model, int node, int mode, u8 r, u8 g, u8 b, u8 a);
extern "C" void fn_800381F8(int model, int mode, u8 r, u8 g, u8 b, u8 a);
extern int gWideScreen;

// The first words of most messages to a player.
struct PlayerMsgArgs {
    Actor* mPlayer;   // 0x00
    int mUnk04;       // 0x04
    int mUnk08;       // 0x08
    int mUnk0C;       // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14
    int mUnk18;       // 0x18
};
// Message 0x414: one frame of the player.
struct PlayerTickArgs {
    Actor* mPlayer;   // 0x00
    float mDt;        // 0x04
};
// Message 0x4002: shakes the player's pad.
struct PlayerRumbleArgs {
    Actor* mPlayer;   // 0x00
    u32 mKind;        // 0x04 name hash of the pattern
    int mTime;        // 0x08
    unsigned short mUnk0C;       // 0x0C
    unsigned short mUnk0E;       // 0x0E
    unsigned short mUnk10;       // 0x10
    unsigned short mUnk12;       // 0x12
};
// Message 0xC15: tints one node (-1: all) of the player's models.
struct PlayerTintArgs {
    Actor* mPlayer;   // 0x00
    int mNode;        // 0x04
    int mMode;        // 0x08
    u8 mColor[4];     // 0x0C
};

// Shows or hides a node of all the player's models. Retail repeats the null check of the player that its caller
// has just used, and evaluates the arguments before it.
static inline void SetupPlayerNode(Actor* p, int node, int a, int b)
{
    if (p != 0) {
        if (PlayerInHostInline(p)) {
            ModelNodeSetup(p->mModel54, node, a, b);
            ModelNodeSetup(p->mModel58, node, a, b);
        } else {
            ModelNodeSetup(p->mUnk5C, node, a, b);
            ModelNodeSetup(p->mUnk60, node, a, b);
        }
        ModelNodeSetup(p->mUnk64, node, a, b);
    }
}

// Makes player i the active one; retail checks the range again right after the caller did.
static inline void SetActivePlayer(int i)
{
    if (i < lbl_804D43E4 && i >= 0) {
        lbl_804D26FC = i;
    }
}

// The id of the host the player is in (-1: none). Retail joins both answers into one store in the caller and tests
// the player for null twice.
static inline int PlayerHostId(Actor* p)
{
    if (p != 0 && PlayerInHostInline(p) && p->mUnk2740 == 0) {
        return p->mHost->mId;
    }
    return -1;
}

// Messages 0x7401 and 0x7402: a blast seen from the current view (its data by id or in the message). Inlined: their
// matrices lie next to ApplyReturnInfo's, above the handler's own locals.
static inline int PlayerBlastById(PlayerMsgArgs* args)
{
    Actor* p = args->mPlayer;
    Placement place;
    place = *(Placement*)fn_800C6448();
    fn_801D9114((PlaceF*)&place, p, OwnerGetInfo(args->mUnk04), args->mUnk08);
    return 1;
}

static inline int PlayerBlastByData(PlayerMsgArgs* args)
{
    Actor* p = args->mPlayer;
    Placement place;
    place = *(Placement*)fn_800C6448();
    fn_801D902C((PlaceF*)&place, p, OwnerGetInfo(args->mUnk04), args);
    return 1;
}

// 0x800541C0: message handler of the player actor
extern "C" int fn_800541C0(int msg, PlayerMsgArgs* args)
{
    int result = 0;
    u32 id = PlayerActorId(args->mPlayer);
    if (msg != 0xC06 && fn_800C5210(id, msg, args) != 0) {
        return 1;
    }
    if (msg != 0xC06 && fn_80084540(id, msg, args, &result) != 0) {
        return 1;
    }
    switch (msg) {
    case 0x414:
        fn_8004A370(args->mPlayer, ((PlayerTickArgs*)args)->mDt);
        args->mPlayer->mFlags4C |= 0x400;
        return 1;
    case 0:
        return fn_800614E0((PlayerDrawMsg*)args, 0, 0);
    case 0x7300:
        return fn_800614E0((PlayerDrawMsg*)args, 0, 1);
    case 0x3300:
        return fn_800614E0((PlayerDrawMsg*)args, 1, 0);
    case 1:
        return fn_8006106C((PlayerRayArgs*)args);
    case 2:
        return fn_80060E94((PlayerHitArgs*)args);
    case 3:
        return fn_80060B7C((PlayerQuery*)args);
    case 4:
        return fn_80060CF0((PlayerDrawArgs*)args);
    case 0x400: {
        Msg400* m = (Msg400*)args;
        Actor* p = m->actor;
        if (PlayerInHostInline(p)) {
            m->actor = p->mHost;
            m->actor->mHandler(0x400, m);
            m->f10 = 1.0f;
            m->f14 = 1.0f;
        } else {
            m->f10 = 0.1f;
            m->f14 = 0.0f;
            m->flags = 1;
        }
        if (ActorFn80022FD8(p) == 0) {
            m->f10 = 0.0f;
            m->f14 = 0.0f;
        }
        m->actor = p;
        m->ownerId = PlayerActorId(p);
        m->state = p->mUnk1500 > 0.0f ? 1 : 0;
        m->unk1C = 0;
        return 1;
    }
    case 0x40A:
        return fn_800608F8((PlayerCmdArgs*)args);
    case 0x40B: {
        Actor* p = args->mPlayer;
        p->mUnk1DA0 = args->mUnk04;
        p->mUnk1D9C = args->mUnk08;
        if (args->mUnk0C != -1) {
            p->mUnk1DB4 = args->mUnk0C;
        }
        return 1;
    }
    case 0x401:
        return fn_80060760((PlayerViewArgs*)args);
    case 0xC00: {
        Actor* p = args->mPlayer;
        if (args->mUnk04 != 0) {
            p->mFlags &= ~8;
            p->mFlags &= ~0x800;
        } else if (args->mUnk04 == 0) {
            p->mFlags |= 8;
            p->mFlags |= 0x800;
        }
        ActorFn80022D98(p, args->mUnk04);
        return 1;
    }
    case 0x402:
        return fn_800605C4((PlayerMtxArgs*)args);
    case 0x403: {
        PlayerMtxArgs* m = (PlayerMtxArgs*)args;
        Actor* p = m->mPlayer;
        if (p != 0) {
            Placement* bones = fn_8003A3F0(p->mModel58, (int)p->mBone140C, ModelAnimate(p->mModel58, 0, 0));
            m->mBones = bones;
            if (m->mBone >= 0 && m->mBone < p->mBoneCount120) {
                m->mMtx = bones[m->mBone];
            } else {
                m->mMtx = *(Placement*)p;
            }
            return 1;
        }
        return 0;
    }
    case 0x41B:
        return fn_800603D0((PlayerMtxArgs*)args);
    case 0x411:
        return fn_8006018C((PlayerJointArgs*)args, 0);
    case 0x412:
        return fn_8006018C((PlayerJointArgs*)args, 1);
    case 0x41C:
        return fn_8005FF50((PlayerMtxArgs*)args);
    case 0x404:
    case 0x413:
        return fn_8005FCA4((PlayerPlaceArgs*)args);
    case 0x423:
        return fn_8005FAD4((PlayerPlaceArgs*)args);
    case 0x40C: {
        Actor* p = args->mPlayer;
        if (AnimBankGetSetCount(0x3506D0CE, p->mSet[PlayerInHostInline(p)]->mBank, p->mUnk7CC) > 2) {
            if (p->mFlags & 0x20) {
                PlayerApplyHeldSlotState(p);
            } else {
                PlayerSelectHeldState(p);
            }
        } else {
            PlayerSelectHeldState(p);
        }
        if (p->mUnk1C00 == 1) {
            p->mFlags &= ~2;
            p->mUnk1C00 = 0;
            ActorPlayAnim(p->mUnk1BA0->mId, 0x1B4D46CF, p->mId);
        } else {
            p->mUnk1C00 = 1;
        }
        if ((int)((u32)args->mUnk08 >> 24) == 1) {
            Msg400 m;
            SendMsg(args->mUnk08, 0x400, &m);
            if (((HostObj*)m.actor)->mKind1->mHash == 0xE9BFD030) {
                p->mUnk1C00 = 0;
            }
        }
        return 1;
    }
    case 0x407:
        return fn_8005CDE8((PlayerDamageMsg*)args);
    case 0x40D:
        return fn_8005CC5C((PlayerFlagArgs*)args);
    case 0x410:
        args->mUnk04 = args->mPlayer->mModel54;
        return 1;
    case 0x419:
        args->mUnk04 = (int)args->mPlayer->mSet[PlayerInHostInline(args->mPlayer)];
        return 1;
    case 0x415:
        return PlayerHandleSoundMsg((int)args->mPlayer, msg, (int*)args);
    case 0x1000: {
        int kind = args->mUnk04;
        Actor* p = args->mPlayer;
        IVec3 pos;
        IVec3 rot = {0, 0, 0};
        IVec3* to = 0;
        switch (kind) {
        case 3:
            gWideScreen = !gWideScreen;
            break;
        case 2: {
            PlaceF* view = (PlaceF*)fn_800C6448();
            to = &pos;
            pos.x = view->pos.x;
            pos.y = view->pos.y;
            pos.z = view->pos.z;
            break;
        }
        case 1:
        default:
            to = &p->mUnk694;
            break;
        }
        if (kind != 3) {
            fn_8005B148(p, to, &rot);
        }
        return 1;
    }
    case 0x6705: {
        Actor* p = args->mPlayer;
        if (p->mHost != 0) {
            return SendMsg(p->mHost->mId, 0x6705, args);
        }
        args->mUnk04 = p->mUnk127C;
        return 1;
    }
    case 0xC04:
        Fn8006CE5C((Player*)args->mPlayer, args->mUnk04, args->mUnk08, args->mUnk0C, args->mUnk10, args->mUnk14,
                   args->mUnk18);
        return 1;
    case 0xC08:
        fn_8006CF44(args->mPlayer, args->mUnk04, args->mUnk08, args->mUnk0C, args->mUnk10, args->mUnk14, args->mUnk18);
        return 1;
    case 0xC05:
        if (args->mPlayer->mUnk7C == -1) {
            return 0;
        }
        fn_80090390(args->mPlayer->mUnk7C, 0);
        return 1;
    case 0xC02: {
        Actor* p = args->mPlayer;
        if (!PlayerInHostInline(p)) {
            fn_8005B3EC(p, args->mUnk04, args->mUnk08);
        }
        SetupPlayerNode(p, args->mUnk04, args->mUnk08, args->mUnk0C);
        return 1;
    }
    case 0xC07:
        if (fn_80084540(id, msg, args, &result) != 0) {
            return result;
        }
        return ApplyReturnInfo((PlayerReturnInfo*)args);
    case 0x3000:
        return fn_8005B010((Actor**)args);
    case 0x3001:
        return fn_8005ADAC((Actor**)args);
    case 0x300B:
        args->mPlayer->mFlags4C &= ~1;
        return 1;
    case 0x5C00:
        if (args == 0) {
            return 0;
        }
        if (lbl_804D26FC == -1) {
            return 0;
        }
        args->mPlayer = &lbl_804D43E0[lbl_804D26FC];
        args->mUnk04 = (lbl_804D26FC & 0xFFFFFF) | 0x2000000;
        return 1;
    case 0x5C01: {
        if (args == 0) {
            return 0;
        }
        if (lbl_804D26FC == -1) {
            return 0;
        }
        int i = args->mUnk04 & 0xFFFFFF;
        if (i >= lbl_804D43E4 || i < 0) {
            return 0;
        }
        SetActivePlayer(i);
        return 0;
    }
    case 0xC0A:
        return fn_8005AB58((PlayerRefillArgs*)args);
    case 0x180C: {
        args->mUnk04 = PlayerHostId(args->mPlayer);
        return 1;
    }
    case 0x6706: {
        int emitter;
        QueryInt(args->mPlayer->mId, 0x2DA8293C, &emitter);
        Fn800F840C(emitter, Fn800F8A98(args->mUnk04), args->mUnk08);
        return 1;
    }
    case 0x6707: {
        int emitter;
        QueryInt(args->mPlayer->mId, 0x2DA8293C, &emitter);
        fn_800F825C(emitter, Fn800F8A98(args->mUnk04), args->mUnk08);
        return 1;
    }
    case 0x6708: {
        int emitter;
        QueryInt(args->mPlayer->mId, 0x2DA8293C, &emitter);
        args->mUnk0C = fn_800F7D28(emitter, Fn800F8A98(args->mUnk04));
        return 1;
    }
    case 0x6709: {
        int item;
        QueryInt(args->mPlayer->mId, 0xDFF3097A, &item);
        args->mUnk04 = fn_800F8AF4(item);
        return 1;
    }
    case 0x4002: {
        PlayerRumbleArgs* m = (PlayerRumbleArgs*)args;
        Actor* p = m->mPlayer;
        switch ((int)m->mKind) {
        case 0xE42AC27C:
            fn_800E1BD8(p->mUnk58C, 2, m->mTime, m->mUnk0C, m->mUnk10);
            return 1;
        case 0x80F43146:
            fn_800E1BD8(p->mUnk58C, 1, m->mTime, m->mUnk0C, m->mUnk10);
            return 1;
        case 0x90BF3291:
            fn_800E1C04(p->mUnk58C, 3, m->mTime, m->mUnk0C, m->mUnk10, m->mUnk0E, m->mUnk12);
            return 1;
        case 0x048F2379:
            fn_800E1C04(p->mUnk58C, 4, m->mTime, m->mUnk0C, m->mUnk10, m->mUnk0E, m->mUnk12);
            return 1;
        case 0x03D3BE2D:
            fn_800E1BD8(p->mUnk58C, 0, 0, 0, 0);
            return 1;
        default:
            return 0;
        }
    }
    case 0x4006:
        fn_800C5E00(args->mPlayer->mBody, 1, args->mUnk04, args->mUnk08, 0);
        return 1;
    case 0x1C00:
        return fn_80064FB0((SoundSlots*)&args->mPlayer->mCamera, msg, (int*)args);
    case 0x1501:
        return fn_8005A7A4((PlayerItemArgs*)args);
    case 0x1503:
        return fn_8005A4FC((PlayerItemArgs*)args);
    case 0x7100:
        return fn_80059BDC((PlayerSaveStream*)args);
    case 0x7101:
        return fn_800596FC((PlayerSaveStream*)args);
    case 0x41E:
        return fn_80058688((PlayerSettingArgs*)args);
    case 0x41D:
        return fn_800562E0((PlayerSettingArgs*)args);
    case 0xC14:
        return fn_80055B30((PlayerSignalArgs*)args);
    case 5:
        return 1;
    case 6:
        return fn_80055594((PlayerLoadArgs*)args);
    case 0x7401:
        return PlayerBlastById(args);
    case 0x7402:
        return PlayerBlastByData(args);
    case 0xC15: {
        PlayerTintArgs* m = (PlayerTintArgs*)args;
        Actor* p = m->mPlayer;
        if (m->mNode != -1) {
            fn_80037EC0(p->mModel54, m->mNode, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            fn_80037EC0(p->mModel58, m->mNode, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            if (p->mUnk68 != -1) {
                fn_80037EC0(p->mUnk68, m->mNode, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            }
        } else {
            fn_800381F8(p->mModel54, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            fn_800381F8(p->mModel58, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            if (p->mUnk68 != -1) {
                fn_800381F8(p->mUnk68, m->mMode, m->mColor[0], m->mColor[1], m->mColor[2], m->mColor[3]);
            }
        }
        return 1;
    }
    case 0xC06:
        return fn_8005955C((PlayerActionArgs*)args);
    case 0x1801:
        FxEmitterStart((FxActor*)args->mPlayer, args->mUnk04);
        return 1;
    case 0x180E:
        return fn_80059EA4((PlayerReachArgs*)args);
    case 0xA:
        if (!PlayerInHostInline(args->mPlayer) && lbl_804D43F0 != 0) {
            return 1;
        }
        return 0;
    }
    return 0;
}

extern int lbl_804D4470;
extern int lbl_804D4474;
extern "C" void* memcpy(void* dst, const void* src, u32 size);
extern "C" int strcmp(const char* a, const char* b);

int ActorPlayAnim(int actor, u32 anim, int arg);
void* FxFind(const char* name);
extern "C" int FxStart(void* fx, int a, int b);
extern "C" void fn_80283864(int a);

// Arguments of loading (on) or unloading the models and animations of a player's sets.
struct PlayerLoadArgs {
    Actor* mPlayer;   // 0x00
    int mLoad;        // 0x04
};
extern "C" void fn_8000F874(int handle);
extern "C" void fn_8000F60C(int handle);
extern "C" void fn_800A1860(u32 id, u32 anims);
void AnimBankUnref(u32 id, u32 anims);
void ModelLoadIds(short* ids, int count);
void ModelFreeIds(short* ids, int count);

// 0x80055594: loads or unloads the models and animations of both of a player's sets
extern "C" int fn_80055594(PlayerLoadArgs* args)
{
    Actor* p = args->mPlayer;
    short ids[22];
    int count;
    int i;
    int emitter;
    if (p == 0) {
        return 0;
    }
    count = 0;
    if (p->mSet[0] != 0) {
        short* out = ids;
        for (i = 0; i < 11; i++) {
            if (p->mSet[0]->mParts[i].mModel >= 0) {
                *out++ = p->mSet[0]->mParts[i].mModel;
                count++;
            }
        }
    }
    if (p->mSet[1] != 0) {
        short* out = &ids[count];
        for (i = 0; i < 11; i++) {
            if (p->mSet[1]->mParts[i].mModel >= 0) {
                *out++ = p->mSet[1]->mParts[i].mModel;
                count++;
            }
        }
    }
    QueryInt(p->mId, 0x2DA8293C, &emitter);
    if (emitter != -1) {
        for (i = 0; i < fn_800F81EC(emitter); i++) {
            Fn800F7F5C(emitter, fn_800F8130(emitter, i), 0xE452286F, p->mId, (void*)args->mLoad, 0.0f);
        }
    }
    if (args->mLoad) {
        ModelLoadIds(ids, count);
        if (p->mSet[0] != 0) {
            fn_8000F874(AssetFind(0xF2E2BEB8, p->mSet[0]->mUnk130));
        }
        if (p->mSet[1] != 0) {
            fn_8000F874(AssetFind(0xF2E2BEB8, p->mSet[1]->mUnk130));
        }
        for (i = 0; i != 2; i++) {
            if (p->mSet[i] != 0) {
                fn_800A1860(p->mSet[i]->mUnk14, p->mSet[i]->mUnk18);
                fn_800A1860(p->mSet[i]->mUnk14, p->mSet[i]->mUnk1C);
                fn_800A1860(p->mSet[i]->mUnk14, p->mSet[i]->mUnk24);
            }
        }
        if (p->mUnk1D94 != 0 && p->mUnk1DA0 != 0) {
            fn_800460CC(p, p->mUnk1DA0);
        }
    } else {
        ModelFreeIds(ids, count);
        if (p->mSet[0] != 0) {
            fn_8000F60C(AssetFind(0xF2E2BEB8, p->mSet[0]->mUnk130));
        }
        if (p->mSet[1] != 0) {
            fn_8000F60C(AssetFind(0xF2E2BEB8, p->mSet[1]->mUnk130));
        }
        for (i = 0; i != 2; i++) {
            if (p->mSet[i] != 0) {
                AnimBankUnref(p->mSet[i]->mUnk14, p->mSet[i]->mUnk18);
                AnimBankUnref(p->mSet[i]->mUnk14, p->mSet[i]->mUnk1C);
                AnimBankUnref(p->mSet[i]->mUnk14, p->mSet[i]->mUnk24);
            }
        }
        fn_800462C8(p);
    }
    return 1;
}

int ArtExists(int event);
void FxEmitterSetAsset(FxActor* actor, unsigned long id);
void HudElemSetTimer(Hud* hud, HudElem* e);
void SecretMarkUnlocked(u32 event);
void TimerAdd(int id, float (*func)(void* user), void* user, float delay);
extern "C" float fn_8005624C(Actor* p);

// Message 0xC14 as the player's handler reads it (the first word of MsgC14 becomes the receiver).
struct PlayerSignalArgs {
    Actor* mPlayer;   // 0x00
    int mArg;         // 0x04
    u32 mFrom;        // 0x08
    u32 mKey;         // 0x0C name hash of the signal
};
// Reply of message 0x41A: the actor linked to the receiver.
struct PlayerLinkMsg {
    Actor* mActor;    // 0x00
    u32 mId;          // 0x04
};
// Message 0xC18 to a linked actor.
struct PlayerBodyMsg {
    Actor* mActor;    // 0x00
    int mUnk04;       // 0x04
    int mUnk08;       // 0x08
    int mBody;        // 0x0C
};

// Unreferenced in the DOL (its code was dead-stripped); it holds pool slot 0x322 between "DAURA" and "Blur".
static const char* sMissingText[] = {"MISSING (%d)"};

// 0x80055B30: named signals sent to the player (message 0xC14)
extern "C" int fn_80055B30(PlayerSignalArgs* args)
{
    Actor* p = args->mPlayer;
    if (p == 0) {
        return 0;
    }
    switch ((int)args->mKey) {
    case 0x9A9CD162:
        p->mUnk27FC = 1;
        break;
    case 0xE363D9DB:
        p->mUnk27FC = 0;
        break;
    case 0x6C345908:
        if (p->mUnk2794 != 0 && fn_802A1D04() == 3 && (int)(((Actor*)p->mUnk2794)->mId >> 24) == 4) {
            fn_800FC764(((Actor*)p->mUnk2794)->mId, 0);
        }
        if (fn_802A1D04() == 3) {
            p->mFlags &= ~8;
            p->mFlags &= ~0x100;
            p->mUnk26C0 = 0.0f;
        }
        if (p->mUnk27F8 == 1) {
            u32 mask = fn_800E1BD0();
            fn_800E1B5C(mask | (1 << p->mUnk58C));
        }
        fn_800512AC(p);
        return 1;
    case 0x001FF464:
        SendC14(0x4B000000, PlayerActorId(p), args->mFrom, 0x7C3F4E3E);
        if (PlayerInHostInline(p) && (int)args->mFrom == (int)p->mHost->mId) {
            GhostNotify(&p->mUnk26E0, 1, 0);
        }
        if (fn_802A1D04() == 3) {
            p->mUnk26C0 = 0.001f;
        }
        return 1;
    case 0xEB9EE198:
        if ((p->mUnk2798 == -1 && p->mHost != 0) || p->mUnk2798 != -1) {
            PlayerLinkMsg link;
            PlayerBodyMsg m;
            Actor* host;
            u32 id;
            if (SendMsg(args->mFrom, 0x41A, &link) != -1 && (id = link.mId) != 0xFFFFFFFF && id >> 24 == 9) {
                if (p->mUnk2798 == -1 && p->mUnk2740 == 0) {
                    m.mUnk04 = 1;
                    m.mBody = p->mBody;
                    SendMsg(id, 0xC18, &m);
                    p->mUnk26D8 = 0;
                }
                if (p->mUnk2798 == -1) {
                    host = p->mHost;
                    if (host != 0 && (int)(host->mId >> 24) == 2) {
                        SendMsg(id, 0x41A, &link);
                        if (link.mId >> 24 == 9) {
                            m.mUnk04 = 1;
                            m.mBody = host->mBody;
                            SendMsg(link.mId, 0xC18, &m);
                        }
                    }
                }
            }
        }
        return 1;
    case 0x268BA0FF:
        if (p->mUnk1D6C != 0 && (int)(p->mUnk1D6C->mId >> 24) == 1 && ((HostObj*)p->mUnk1D6C)->mKind1 != 0 &&
            ArtExists(((HostObj*)p->mUnk1D6C)->mKind1->mUnk00)) {
            p->mFlags |= 8;
            TimerAdd(0, (float (*)(void*))fn_8005624C, p, 400.0f);
        }
        break;
    case 0x771E036F:
        if (p->mUnk26D8 == 1) {
            GhostNotify(&p->mUnk26E0, 1, 1);
        }
        return 1;
    case 0xF8629C97:
        HudElemSetTimer((Hud*)p, (HudElem*)&p->mUnk1508);
        return 1;
    case 0xE00D8842:
        HudBlockSet(p, &p->mUnk1508, 0);
        p->mFontD = fn_8007EF48(p->mBody, 1, "Fade Out", 0, 0, 3, 3, 3, 0, (int)p);
        if (fn_802A1D04() == 3) {
            PlayerMsg40D m;
            m.mUnk04 = 1;
            m.mUnk08 = 8;
            SendMsg(p->mId, 0x40D, &m);
            if (p->mHost != 0 && ((int)(p->mHost->mId >> 24) == 2 || (int)(p->mHost->mId >> 24) == 0x13)) {
                GhostNotify(&p->mUnk26E0, 1, 1);
            }
            ActorUnlinkOwnerObjects(p);
        }
        return 1;
    case 0xAF699ED0:
        FxEmitterSetAsset((FxActor*)p, args->mArg);
        SecretMarkUnlocked(args->mArg);
        return 1;
    case 0x0021C664:
        p->mFlags &= ~2;
        return 1;
    case 0x23D64AF0:
    case 0x934B9C11:
        if (!PlayerInHostInline(p)) {
            return 1;
        }
        if (p->mUnk14F0 < 500.0f || (float)args->mArg > p->mUnk14EC) {
            p->mUnk14EC = (float)args->mArg;
        }
        p->mUnk14F0 = 500.0f;
        if (p->mUnk14B4 == -1) {
            float ry = (float)rand() / 32767.0f;
            float rx = (float)rand() / 32767.0f;
            float half = 0.5f * p->mUnk14EC;
            p->mUnk14B4 = fn_8007EF48(p->mBody, 1, "Blur", (int)(1.0f + (p->mUnk14EC * rx + half)),
                                      (int)(1.0f + (p->mUnk14EC * ry + half)), 0, 0, 0, 0, (int)p);
        }
        return 1;
    case 0xE9FE6189:
        p->mUnk9E0 = args->mFrom;
        return 1;
    }
    return 0;
}

// 0x8005624C: state enter, fades in from the host kind 1
extern "C" float fn_8005624C(Actor* p)
{
    p->mFlags &= ~8;
    if (p->mUnk1D6C != 0 && (int)(p->mUnk1D6C->mId >> 24) == 1) {
        fn_80283864(*(int*)((HostObj*)p->mUnk1D6C)->mKind1);
        FxStart(FxFind("fadein"), 0, 0);
        ActorPlayAnim(p->mUnk1D6C->mId, 0x8B40C0DC, p->mId);
    }
    return 0.0f;
}

// Arguments of a host action event (message 0xC06).
struct PlayerActionArgs {
    Actor* mPlayer;   // 0x00
    u32 mHash;        // 0x04
    int mUnk08;       // 0x08
    int mTarget;      // 0x0C
    int mModel;       // 0x10
};

struct Msg;
struct CamMsg;
extern "C" int fn_80019F88(void* data, Actor* actor);
extern "C" void fn_800699A8(void* pad);
void PlayerSetHeldSlotMode(void* owner, int mode);
extern "C" void fn_801FDC84(int model);
void WeatherSetRainA(float v);
void WeatherResetF00(void);
void HudSetUnk1510(Hud* hud, int value);
void MinigameSetTeam(int i, int team);
void PlayerSetUnk5F0(Player* p, u32 v);
void PlayerSetUnk5F4(Player* p, int v);
void PlayerSetUnk5F8(Player* p, int v);
const char* StrGetIndex(int index, u32* length);
void HudMessageN(int hud, const char* text, u32 length, float r, float g, float b, float scale);
void HudTimerSet(int hud, float value);
int SaveCommand(int command, int arg);
extern "C" void fn_8006811C(Actor* p, u32 hash);
void FxEmitterStartTextOut(FxActor* actor);
int BeesSetTimeMsg(Msg* m);
int CamTuneSet(CamMsg* m);
extern "C" void fn_8009EC5C(void* out, void* in);
int MarkLookupEntryFlag(int id);
int SetFxFlag80(FxActor* actor, int enable);
int SetFxFlag100(FxActor* actor, int enable);
extern "C" void fn_8027D3E4(float v);
extern "C" void fn_802D1D7C(int on);
int PlayerHandleGunEvent(void* owner, void* data);
int VarObjKey(u32 table, int index);
int MovieIsUnlocked(int key);
void MovieMarkUnlocked(int key);
int Bonus2IsUnlocked(int event);
void Bonus2MarkUnlocked(u32 event);
void PlayerEnterIdle(void* owner);
void PlayerSetTuneA(float x);
void PlayerSetTuneB(float x);
void PlayerSetTuneC(float x);
void PlayerSetBobAmplitude(float x);
extern float lbl_804D274C;
extern float lbl_804D2750;
extern float lbl_804D2754;
extern float lbl_804D2758;
extern float lbl_804D275C;
extern float lbl_804D2760;
extern float lbl_804D2764;
extern float lbl_804D2768;
extern int lbl_804D276C;
extern float lbl_804D2778;

// Messages 0x41D and 0x41E: sets or reads one of the player's keyed settings.
struct PlayerSettingArgs {
    Actor* mPlayer;   // 0x00
    u32 mKey;         // 0x04 name hash of the setting
    int mUnk08;       // 0x08
    union {           // 0x0C
        int mValue;
        float mReal;
    };
};
// Message 0x404: moves an actor to a placement.
struct PlayerPlaceArgs {
    Actor* mPlayer;   // 0x00
    PlaceF* mPlace;   // 0x04
    int mUnk08[2];    // 0x08
};

// Turns a player on or off; retail tests the player for null after the callers have used it.
static inline void SetPlayerActive(Actor* p, int on)
{
    if (p != 0) {
        if (on) {
            p->mFlags &= ~0x800000;
        } else {
            p->mFlags |= 0x800000;
        }
    }
}

// Turns the player towards an actor where it stands. Inlined: its locals lie among those of the inlined QueryInt.
static inline void MovePlayerToFace(Actor* p, int id)
{
    Msg400 m;
    SendMsg(id, 0x400, &m);
    if (m.actor != 0) {
        Placement place;
        IVec3 to;
        PlayerPlaceArgs move;
        to.x = ((Placement*)m.actor)->pos.x - ((Placement*)p)->pos.x;
        to.y = ((Placement*)m.actor)->pos.y - ((Placement*)p)->pos.y;
        to.z = ((Placement*)m.actor)->pos.z - ((Placement*)p)->pos.z;
        to.z = 0;
        fn_8009EC5C(&place, &to);
        place.pos.x = ((Placement*)p)->pos.x;
        place.pos.y = ((Placement*)p)->pos.y;
        place.pos.z = ((Placement*)p)->pos.z;
        move.mPlace = (PlaceF*)&place;
        SendMsg(p->mId, 0x404, &move);
        ActorGetMatrix((Mtx34*)&p->mUnk1C0, p);
        MarkLookupEntryFlag(p->mId);
    }
}

// 0x800562E0: sets one of the player's keyed settings (message 0x41D)
extern "C" int fn_800562E0(PlayerSettingArgs* args)
{
    Actor* p = args->mPlayer;
    if (p == 0) {
        return 0;
    }
    if (fn_80019F88(args, p) != 0) {
        return 1;
    }
    switch ((int)args->mKey) {
    case 0xECE3C8B7: {
        int emitter;
        int i;
        int changed = 0;
        int endless = 0;
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        if (emitter != -1) {
            for (i = 0; i < fn_800F81EC(emitter); i++) {
                int id = fn_800F8130(emitter, i);
                if (p->mSet[1] != 0 && (u32)p->mSet[1]->mUnk174 == 0x020C054A) {
                    endless = 1;
                }
                u32 ammoA = Fn800F7DEC(emitter, id, 0xE6B71BCC, 0, 0);
                u32 ammoB = Fn800F7DEC(emitter, id, 0x968CBE3D, 0, 0);
                if ((ammoA == 0x04A3E183 || ammoA == 0x11D2C025) && !endless) {
                    changed = 1;
                    Fn800F7F5C(emitter, id, 0xE6B71BCC, p->mId, 0, p->mUnk14FC);
                }
                if ((ammoB == 0x04A3E183 || ammoB == 0x11D2C025) && !endless) {
                    changed = 1;
                    Fn800F7F5C(emitter, id, 0x968CBE3D, p->mId, 0, p->mUnk14FC);
                }
                int ammo = fn_800EB1B8(id, 0);
                if (ammo != -1) {
                    changed = 1;
                    Fn800F840C(emitter, ammo, 9999);
                }
                ammo = fn_800EB1B8(id, 1);
                if (ammo != -1) {
                    changed = 1;
                    Fn800F840C(emitter, ammo, 9999);
                }
            }
        }
        if (endless) {
            if (changed) {
                if (p->mUnk7D0 != 0) {
                    fn_800699A8(p->mPadState);
                    PlayerSetHeldSlotMode(p, 0xE);
                } else {
                    PlayerSetHeldSlotMode(p, 2);
                }
            }
        } else if (changed) {
            if (p->mUnk7D0 != 0) {
                fn_800699A8(p->mPadState);
                PlayerSetHeldSlotMode(p, 0xA);
            } else {
                PlayerSetHeldSlotMode(p, 2);
            }
        }
        break;
    }
    case 0xFA969430:
        p->mUnk1C64 = args->mValue;
        return 1;
    case 0xDF878051:
        if (args->mValue != 0) {
            p->mUnk1514 |= 0x40000000;
        } else {
            p->mUnk1514 &= ~0x40000000;
        }
        break;
    case 0x7B7A6C25:
        if (args->mValue != 0) {
            p->mUnk1514 |= 0x20000000;
        } else {
            p->mUnk1514 &= ~0x20000000;
        }
        break;
    case 0x78C53622:
        p->mUnk2620 = args->mValue;
        break;
    case 0xCEF0E981:
        p->mUnk1C98 = args->mValue;
        return 1;
    case 0x2732B246:
        fn_801FDC84(args->mValue);
        return 1;
    case 0x00E321FA: {
        Msg400 m;
        if (args->mValue == p->mUnk2798 || args->mValue == -1) {
            return 1;
        }
        if (SendMsg(args->mValue, 0x400, &m) != 0) {
            if (p->mUnk2798 != -1) {
                GhostPossessBegin((GhostSlot*)&p->mUnk26E0, (GhostSlot*)m.actor, 0);
            } else {
                fn_80155A84(&p->mUnk26E0, m.actor, 0);
            }
            p->mUnk2798 = args->mValue;
            if (fn_802A1D04() != 0) {
                fn_8005B3EC(p, AssetFind(0xD9044CBB, 0x50EC64DA), 0);
            }
        }
        return 1;
    }
    case 0x7C18FE9E:
        p->mUnk26CC = args->mValue;
        lbl_804D43DC[p - lbl_804D43E0].mUnk0C = GameEvent(-1, args->mValue);
        return 1;
    case 0x3B5BD387:
        WeatherSetByTypeId(p->mBody, 0, args->mValue);
        return 1;
    case 0xA7140990:
        WeatherSetByTypeId(p->mBody, 1, args->mValue);
        return 1;
    case 0x15E80557:
        WeatherSetByTypeId(p->mBody, 2, args->mValue);
        return 1;
    case 0x15E7C54E:
        WeatherSetRainA((float)args->mValue / 4096.0f);
        return 1;
    case 0x392F63E9:
        p->mUnk26D8 = args->mValue;
        return 1;
    case 0x640D1F4D:
        HudBlockSet(p, &p->mUnk1508, args->mValue);
        return 1;
    case 0x2B9216E5:
        HudSetUnk1510((Hud*)p, args->mValue);
        return 1;
    case 0xDE3EAAD7:
        SetPlayerActive(p, args->mValue);
        return 1;
    case 0x9BD4EF06:
        MinigameSetTeam(p->mUnk14A4, args->mValue);
        return 1;
    case 0xEACE7FD4:
        if (args->mValue == 1) {
            PlayerSetHeldSlotMode(p, 2);
            p->mUnk7D0 = 1;
        } else {
            PlayerSetHeldSlotMode(p, 1);
        }
        return 1;
    case 0x5CE116F5:
        fn_80048A34(p, AssetFind(0xFFFFFFFF, args->mValue));
        return 1;
    case 0x13F56499:
        fn_80048A34(p, args->mValue);
        return 1;
    case 0x497F770D:
        PlayerSetUnk5F0((Player*)p, args->mValue);
        return 1;
    case 0x448D0EB4:
        PlayerSetUnk5F4((Player*)p, args->mValue);
        return 1;
    case 0x4CDE648F:
        PlayerSetUnk5F8((Player*)p, args->mValue);
        return 1;
    case 0x869209FA:
        lbl_804D2778 = 0.01f * (float)args->mValue;
        return 1;
    case 0x901310E9:
        if (args->mValue != 0) {
            p->mFlags |= 0x80000000;
        } else {
            p->mFlags &= ~0x80000000;
        }
        break;
    case 0x8CC5F795:
        if (args->mValue != 0) {
            p->mFlags |= 0x40000000;
        } else {
            p->mFlags &= ~0x40000000;
        }
        break;
    case 0x7FFCFD4F: {
        u32 length;
        int text = AssetFind(0xBAA22E62, args->mValue);
        if (text != -1) {
            HudMessageN(p->mHud, StrGetIndex(text, &length), length, 1.0f, 1.0f, 1.0f, 16.0f);
        }
        return 1;
    }
    case 0x605236FE:
        HudTimerSet(p->mHud, (float)args->mValue);
        return 1;
    case 0x5A32795A:
        p->mUnk1C9C = args->mValue;
        return 1;
    case 0xFEF24188:
        if (fn_802A1D04() == 0) {
            if (args->mValue > lbl_804D4470) {
                lbl_804D4470 = args->mValue;
                HudMessage(p->mUnk14A4, StrFindKeySkip(0x4CD9C269), 1.0f, 1.0f, 1.0f);
                SaveCommand(6, 1);
            } else {
                lbl_804D4470 = args->mValue;
            }
        }
        break;
    case 0x712496F7:
        lbl_804D4474 = args->mValue;
        break;
    case 0x1E4E1CC7:
        fn_8006811C(p, args->mValue);
        return 1;
    case 0x6C486CDA:
        if (args->mValue != 0) {
            p->mFlags |= 0x400000;
        } else {
            p->mFlags &= ~0x400000;
        }
        return 1;
    case 0x5893D815:
        fn_8004862C(p, args->mValue);
        return 1;
    case 0x2E0B94AF:
        if (args->mValue != 0) {
            p->mState |= 0x2000000;
            p->mState |= 0x80000;
        } else {
            p->mState &= ~0x2000000;
            p->mState &= ~0x80000;
        }
        return 1;
    case 0x48194A0B:
        p->mUnk5E4 = args->mValue;
        return 1;
    case 0x02F756EE: {
        int item;
        int emitter;
        p->mUnk7F0 = args->mValue;
        QueryInt(p->mId, 0xDFF3097A, &item);
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        Fn800F7F5C(emitter, item, 0xE452286F, p->mId, (void*)1, 0.0f);
        return 1;
    }
    case 0x00272CAC: {
        Msg400 m;
        if (SendMsg(args->mValue, 0x400, &m) != 0 && m.actor != 0) {
            p->mUnk1D9C = 0x272CAC;
            p->mUnk1D94 = 1;
            p->mUnk1D68 = m.actor;
            p->mUnk1D6C = 0;
            FxEmitterSetup((FxActor*)p, args->mValue);
        } else if (fn_8020B97C(p) != 0) {
            FxEmitterStartTextOut((FxActor*)p);
        }
        return 1;
    }
    case 0x0023BE9F: {
        Msg400 m;
        SendMsg(args->mValue, 0x400, &m);
        if (m.actor != 0) {
            p->mUnk1D94 = 1;
            p->mUnk1D68 = m.actor;
            p->mUnk1D6C = 0;
            FxEmitterStart((FxActor*)p, args->mValue);
        }
        return 1;
    }
    case 0x4E400AF7:
        lbl_804D274C = (float)args->mValue / 255.0f;
        break;
    case 0x4E400AEC:
        lbl_804D2750 = (float)args->mValue / 255.0f;
        break;
    case 0x4E400AE7:
        lbl_804D2754 = (float)args->mValue / 255.0f;
        break;
    case 0xC8D38E5E:
        lbl_804D2758 = (float)args->mValue / 255.0f;
        break;
    case 0xC8388BD3:
        lbl_804D275C = (float)args->mValue / 255.0f;
        break;
    case 0xC7F2164E:
        lbl_804D2760 = (float)args->mValue / 255.0f;
        break;
    case 0x5367350D:
        lbl_804D276C = args->mValue;
        break;
    case 0xEC9D2AE1:
        lbl_804D2764 = (float)args->mValue / 255.0f;
        break;
    case 0x3C9B4208:
        lbl_804D2768 = (float)args->mValue / 255.0f;
        break;
    case 0x530BE0C7:
        lbl_804D2774 = (float)args->mValue;
        if (lbl_804D2774 > 0.0f) {
            lbl_804D2738 = 0;
        }
        return BeesSetTimeMsg((Msg*)args);
    case 0x6C012C36:
    case 0x63D27225:
    case 0x601ED99C:
    case 0x5BE24230:
    case 0x4C005FC3:
    case 0x19AA90DD:
    case 0xF421B0DE:
    case 0x1142F4FD:
    case 0xF1DA37DF:
    case 0xDBBDA304:
    case 0xD43A72CB:
    case 0xD9762A05:
    case 0xD02BD0D8:
    case 0xC64A147E:
    case 0xB61AA497:
    case 0xBBB5584D:
    case 0x8E381116:
    case 0x8C6E8B2C:
        return CamTuneSet((CamMsg*)args);
    case 0x31D2E665:
        p->mUnk1F0.x = 360.0f * ((float)args->mValue / 4096.0f);
        break;
    case 0x8622BE5A:
        MovePlayerToFace(p, args->mValue);
        break;
    case 0x97F8D1A0:
        if (args->mValue != 0) {
            p->mFlags584 |= 2;
        } else {
            p->mFlags584 &= ~2;
        }
        break;
    case 0x1635AE59:
        if (args->mValue != 0) {
            p->mFlags |= 0x2000000;
        } else {
            p->mFlags &= ~0x2000000;
        }
        break;
    case 0x85A6AF60:
        return SetFxFlag80((FxActor*)p, args->mValue);
    case 0x9E7D39D4:
        return SetFxFlag100((FxActor*)p, args->mValue);
    case 0x32C26CE2:
        p->mUnk1DB4 = AssetFind(0xC0A77187, args->mValue);
        break;
    case 0x60B3A4AB:
        fn_8027D3E4((float)args->mValue / 100.0f);
        return 1;
    case 0xF69066BD:
        fn_802D1D7C(args->mValue);
        return 1;
    case 0xF564548A:
        if (p->mUnk7D0 == 1 && args->mValue == 0) {
            PlayerSetHeldSlotIndex(p, 0);
            PlayerSetHeldSlotMode(p, 9);
        } else if (p->mUnk7D0 == 0 && args->mValue == 1) {
            PlayerSetHeldSlotIndex(p, 1);
            PlayerSetHeldSlotMode(p, 2);
        }
        return 1;
    case 0x55ED8542:
        if (args->mValue == 0) {
            int index = Fn800DF814(0x92D268F0, p->mSet[0]->mUnk04);
            p->mUnk738 = &lbl_804D4488[index];
        } else {
            int index = Fn800DF814(0x92D268F0, 0x46851B9F);
            p->mUnk738 = &lbl_804D4488[index];
        }
        CopyTuning();
        p->mUnk74C = args->mValue;
        return 1;
    case 0xEFD0F164:
        p->mUnk9DC = args->mValue;
        return 1;
    case 0x82ED35D5:
        p->mUnk978 = AssetFind(0x2FA2416F, args->mValue);
        return 1;
    case 0x0583FF6F:
        if (args->mValue == 0) {
            int index = Fn800DF814(0x92D268F0, p->mSet[0]->mUnk04);
            p->mUnk738 = &lbl_804D4488[index];
        } else {
            int index = Fn800DF814(0x92D268F0, 0x3A334DCE);
            p->mUnk738 = &lbl_804D4488[index];
        }
        CopyTuning();
        p->mUnk750 = args->mValue;
        p->mUnk788 = 0.0f;
        p->mUnk78C = 0.0f;
        p->mUnk790 = 0.0f;
        p->mState |= 0x40000;
        return 1;
    case 0x1037D272: {
        Msg400 m;
        SendMsg(args->mValue, 0x400, &m);
        p->mUnk754 = m.actor;
        ActorGetMatrix((Mtx34*)&p->mUnk758, p->mUnk754);
        return 1;
    }
    case 0x79FA3FBA:
        p->mUnk758.pos.z += (float)args->mValue;
        return 1;
    case 0x7386CCFC:
    case 0x7386CDEA:
    case 0x61ACC3D8:
    case 0x3B99A50D:
    case 0x3A90169B:
    case 0xE65BB939:
    case 0xAD6DA4DD:
    case 0xAA24D309:
        return PlayerHandleGunEvent(p, args);
    case 0x4B3F7504: {
        int i;
        int count = VarGroupObjCount(0xD8E68AB7);
        for (i = 0; i < count; i++) {
            u32 movie = VarObjKey(0xD8E68AB7, i);
            if (MovieIsUnlocked(movie) == 0) {
                MovieMarkUnlocked(movie);
            }
        }
        return 1;
    }
    case 0x98720206:
        p->mUnk738->mUnk80 = (float)args->mValue / 1000.0f;
        CopyTuning();
        return 1;
    case 0x051A4AB4:
        p->mUnk738->mUnk84 = (float)args->mValue / 1000.0f;
        CopyTuning();
        return 1;
    case 0xC178D8FF:
        p->mUnk72C = (float)args->mValue / 1000.0f;
        return 1;
    case 0xC7343442:
        p->mUnk738->mUnk1C = (float)args->mValue / 1000.0f;
        CopyTuning();
        return 1;
    case 0x1C1A4CC9: {
        Msg400 m;
        if (args->mValue != -1 && SendMsg(args->mValue, 0x400, &m) != 0 && m.actor != 0) {
            p->mUnk2794 = (u32)m.actor;
            p->mUnk27A0 = 0.0f;
            if (fn_802A1D04() == 3 && p->mUnk14F4 < 2) {
                SendInt(p->mId, 0x7FFCFD4F, 0xDAF75ADE);
                p->mUnk14F4++;
            }
        } else {
            p->mUnk2794 = 0;
        }
        return 1;
    }
    case 0xB49DCF7B:
        if (args->mValue != 0) {
            p->mFlags |= 0x8000000;
        } else {
            p->mFlags &= ~0x8000000;
        }
        return 1;
    case 0x44C3A02B:
        p->mUnk2694 = args->mReal;
        return 1;
    case 0x57265F4B:
        p->mUnk2698 = args->mReal;
        return 1;
    case 0x3166EB04:
        p->mUnk269C = args->mReal;
        return 1;
    case 0xCAE5A06F:
        p->mUnk26A0 = args->mReal;
        return 1;
    case 0xA5262C28:
        p->mUnk26A4 = args->mReal;
        return 1;
    case 0x2A7A4AE1:
        if (p->mSet[1] != 0 && Bonus2IsUnlocked(p->mSet[1]->mHash) == 0) {
            PlayerEnterIdle(p);
            Bonus2MarkUnlocked(p->mSet[1]->mHash);
        }
        return 1;
    case 0xE00D8842:
    case 0xC53F2FC6: {
        int menu = args->mValue;
        p->mUnk9E4 = 1;
        p->mUnk9E8 = menu;
        break;
    }
    case 0x5552EE02:
        PlayerSetTuneB((float)args->mValue / 100.0f);
        return 1;
    case 0x5552ED14:
        PlayerSetTuneA((float)args->mValue / 100.0f);
        return 1;
    case 0x4C603ECA:
        PlayerSetTuneC((float)args->mValue / 100.0f);
        return 1;
    case 0x4BA89083:
        PlayerSetBobAmplitude((float)args->mValue);
        return 1;
    case 0x99E99508:
        p->mUnk14A4 = args->mValue;
        return 1;
    case 0x234057DA:
        lbl_804D2738 = args->mValue;
        return 1;
    case 0x2B4784C0:
        p->mUnk268C = args->mReal;
        return 1;
    case 0xF2B87EB1:
        WeatherResetF00();
        return 1;
    }
    return 0;
}

extern "C" int fn_800C64E4(void);
int BeesGetTimeMsg(Msg* m);
int HudGetUnk1510(Hud* hud);
int ActorIsActive(Actor* p);
extern int lbl_803940B0[8];  // one stat key per item colour

// 0x80058688: reads one of the player's keyed settings (message 0x41E)
extern "C" int fn_80058688(PlayerSettingArgs* args)
{
    Actor* p = args->mPlayer;
    if (p == 0) {
        return 0;
    }
    switch ((int)args->mKey) {
    case 0x5ED5BF20: {
        int team = PlayerTeam(p->mUnk14A4);
        if (p->mUnk2794 != 0 && fn_802A1D04() != 3) {
            return 0;
        }
        if (fn_802A1D04() == 3 && !PlayerInHostInline(p) && p->mUnk73C == 0) {
            args->mValue = 0xDAB503CE;
            return 1;
        }
        switch (team) {
        default:
            args->mValue = 0;
            break;
        case 1:
            if (PlayerInHostInline(p)) {
                args->mValue = 0x8EB9A32A;
            } else {
                args->mValue = 0xFF13CD01;
            }
            break;
        case 0:
            if (PlayerInHostInline(p)) {
                args->mValue = 0xA78FF993;
            } else {
                args->mValue = 0x010843B8;
            }
            break;
        case 2:
            if (PlayerInHostInline(p)) {
                args->mValue = 0xEF89229C;
            } else {
                args->mValue = 0xB8343BCF;
            }
            break;
        case 3:
            if (PlayerInHostInline(p)) {
                args->mValue = 0x05C6D2AD;
            } else {
                args->mValue = 0x69AC8DDE;
            }
            break;
        case 4:
            if (PlayerInHostInline(p)) {
                args->mValue = 0xC062204F;
            } else {
                args->mValue = 0x027AF47C;
            }
            break;
        case 5:
            if (PlayerInHostInline(p)) {
                args->mValue = 0x9F01CD67;
            } else {
                args->mValue = 0xF7D0EA64;
            }
            break;
        case 6:
            if (PlayerInHostInline(p)) {
                args->mValue = 0x6D4CC9F5;
            } else {
                args->mValue = 0xF2E57F96;
            }
            break;
        case 7:
            if (PlayerInHostInline(p)) {
                args->mValue = 0x59F980AF;
            } else {
                args->mValue = 0x9BCFA01C;
            }
            break;
        }
        return 1;
    }
    case 0x9BD4EF06:
        args->mValue = PlayerTeam(p->mUnk14A4);
        return 1;
    case 0x7C18FE9E:
        args->mValue = p->mUnk26CC;
        return 1;
    case 0xFA969430:
        args->mValue = p->mUnk1C64;
        return 1;
    case 0xCEF0E981:
        args->mValue = p->mUnk1C98;
        return 1;
    case 0x00E321FA:
        args->mValue = p->mUnk2798;
        return 1;
    case 0x640D1F4D:
        args->mValue = HudBlockReady(p, &p->mUnk1508);
        return 1;
    case 0x2B9216E5:
        args->mValue = HudGetUnk1510((Hud*)p);
        return 1;
    case 0xABBA342A:
        args->mValue = p->mUnk588;
        return 1;
    case 0xFB169D6D:
        args->mValue = p->mFlags584 & 1;
        return 1;
    case 0x3C667387: {
        int emitter;
        int i;
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        for (i = 0; i < 8; i++) {
            if (fn_800F7C64(emitter, lbl_803940B0[i]) > 0) {
                args->mValue = 1;
                return 1;
            }
        }
        args->mValue = 0;
        return 1;
    }
    case 0x2DA8293C:
        if (p->mHost != 0) {
            return SendMsg(p->mHost->mId, 0x41E, args);
        }
        args->mValue = p->mUnk127C;
        return 1;
    case 0xDFF3097A:
        if (p->mHost != 0) {
            return SendMsg(p->mHost->mId, 0x41E, args);
        }
        args->mValue = p->mUnk1280;
        return 1;
    case 0x5A32795A:
        args->mValue = p->mUnk1C9C;
        return 1;
    case 0x1C1A4CC9:
        if (p->mUnk2794 != 0) {
            args->mValue = ((Actor*)p->mUnk2794)->mId;
        } else {
            args->mValue = -1;
        }
        return 1;
    case 0x6C47D293:
        if (PlayerInHostInline(p)) {
            args->mValue = p->mHost->mId;
        } else {
            args->mValue = -1;
        }
        return 1;
    case 0xDFFA4206: {
        CameraQuery q;
        int view;
        int current;
        int body;
        int hostBody = -1;
        if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 2) {
            hostBody = p->mHost->mBody;
        }
        q.mMask = 0x40;
        SendMsg(p->mCamera, 0x1C01, &q);
        view = q.mView;
        current = fn_800C64E4();
        body = fn_800C5E6C();
        if (ActorIsActive(p) != 0 &&
            ((p->mBody != body && hostBody != body) || (p->mFlags254 & 2) != 0 || view != current)) {
            if (lbl_804D43F0 != 0 && PlayerInHostInline((Actor*)ActorGet(body))) {
                if (fn_802A1D04() == 3) {
                    args->mValue = 1;
                } else {
                    args->mValue = 0;
                }
            } else {
                args->mValue = 1;
            }
        } else {
            args->mValue = 0;
        }
        return 1;
    }
    case 0x024C5A38:
        args->mValue = p->mUnk1CA4;
        return 1;
    case 0x00947E97:
        if (HostAllowsBlur(p)) {
            args->mValue = 1;
        } else {
            args->mValue = 0;
        }
        return 1;
    case 0x48194A0B:
        return p->mUnk5E4;
    case 0x02F756EE:
        return p->mUnk7F0;
    case 0x4E400AF7:
        args->mValue = (int)(255.0f * lbl_804D274C);
        break;
    case 0x4E400AEC:
        args->mValue = (int)(255.0f * lbl_804D2750);
        break;
    case 0x4E400AE7:
        args->mValue = (int)(255.0f * lbl_804D2754);
        break;
    case 0xC8D38E5E:
        args->mValue = (int)(255.0f * lbl_804D2758);
        break;
    case 0xC8388BD3:
        args->mValue = (int)(255.0f * lbl_804D275C);
        break;
    case 0xC7F2164E:
        args->mValue = (int)(255.0f * lbl_804D2760);
        break;
    case 0x5367350D:
        args->mValue = lbl_804D276C;
        break;
    case 0xEC9D2AE1:
        args->mValue = (int)(255.0f * lbl_804D2764);
        break;
    case 0x3C9B4208:
        args->mValue = (int)(255.0f * lbl_804D2768);
        break;
    case 0x530BE0C7:
        return BeesGetTimeMsg((Msg*)args);
    case 0xFEF24188:
        args->mValue = lbl_804D4470;
        break;
    case 0x712496F7:
        args->mValue = lbl_804D4474;
        break;
    case 0x00273A5D:
        if (fn_802A1D04() != 0) {
            args->mValue = PlayerTeam(HandleToPlayer(p->mId));
        } else {
            args->mValue = 0x8CD18EE1;
        }
        return 1;
    case 0x6C486CDA:
        if (p->mFlags & 0x400000) {
            args->mValue = 1;
        } else {
            args->mValue = 0;
        }
        return 1;
    case 0xF5946FEB:
        args->mValue = (int)(10000.0f * p->mUnk6E4);
        return 1;
    case 0x497F770D:
        args->mValue = p->mUnk5F0;
        return 1;
    case 0x448D0EB4:
        args->mValue = (u32)p->mUnk5F4;
        return 1;
    case 0x4CDE648F:
        args->mValue = (u32)p->mUnk5F8;
        return 1;
    case 0x2EAA5F62:
        args->mValue = (p->mState >> 28) & 1;
        return 1;
    case 0xB49DCF7B:
        args->mValue = (p->mFlags >> 27) & 1;
        return 1;
    case 0x44C3A02B:
        if (p->mFlags & 0x8000000) {
            args->mReal = p->mUnk2694;
            return 1;
        }
        args->mReal = 0.0f;
        return 0;
    case 0x57265F4B:
        args->mReal = p->mUnk2698;
        return 1;
    case 0x3166EB04:
        args->mReal = p->mUnk269C;
        return 1;
    case 0xCAE5A06F:
        args->mReal = p->mUnk26A0;
        return 1;
    case 0xA5262C28:
        args->mReal = p->mUnk26A4;
        return 1;
    case 0x2B4784C0:
        args->mReal = p->mUnk268C;
        return 1;
    case 0xA8E3212D:
        args->mValue = (int)p->mUnk1500;
        return 1;
    }
    return 0;
}

// 0x8005955C
extern "C" int fn_8005955C(PlayerActionArgs* args)
{
    Actor* p = args->mPlayer;
    if (p->mMode == 0x16) {
        if (args->mHash == 0x1B83833F) {
            Msg400 r;
            if (p->mUnkC4 != -1 || p->mUnk11C != -1) {
                p->mUnk7A8 = 0x16;
            } else if (p->mUnk7D0 != 0) {
                p->mUnk7A8 = 3;
            } else {
                p->mUnk7A8 = 1;
            }
            if (p->mHost != 0) {
                SendC14(p->mHost->mId, p->mId, args->mHash, 0x83A2F974);
            }
            PlayerSetActionMode(p, p->mUnk7A8);
            SendMsg(p->mUnkBC, 0x400, &r);
            args->mUnk08 = p->mUnkC0;
            args->mPlayer = r.actor;
            fn_800C5210(p->mUnkBC, 0xC06, args);
        } else {
            int inHost = PlayerInHostInline(p);
            if ((inHost && p->mModel54 == args->mModel) || (!inHost && p->mUnk5C == args->mModel)) {
                fn_800C5210(args->mTarget, 0xC06, args);
            } else {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

// Upper-case name hash (inlined header code: the same block is in other units, e.g. GunWithGrenade.cpp).
extern u8 __upper_map[256];
static inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(u8)c]; }
static inline u32 StrHash(const char* s)
{
    if (s == 0) {
        return 0;
    } else {
        u32 h = 0;
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (u8)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

// Block stream of the save data the two callbacks below read and write.
struct PlayerSaveStream {
    u8 mUnk00[4];     // 0x00
    int mUnk04;       // 0x04 goes down as data is taken
    u8* mCur;         // 0x08
    int mUnk0C;       // 0x0C goes up as data is taken
    int mUnk10;       // 0x10
};
// The three cursor updates repeat after every item taken: an inlined accessor.
static inline void* StreamTake(PlayerSaveStream* s, int size)
{
    void* at = s->mCur;
    s->mUnk0C += size;
    s->mUnk04 -= size;
    s->mCur += size;
    return at;
}
// Reads a block tag and compares it (inlined: retail returns its result through a register).
static inline int StreamReadTag(PlayerSaveStream* s, const char* name)
{
    if (s->mUnk0C < 4) {
        return 0;
    }
    if (*(u32*)StreamTake(s, 4) == StrHash(name)) {
        return 1;
    }
    return 0;
}
static inline void StreamWriteTag(PlayerSaveStream* s, const char* name)
{
    u32 hash = StrHash(name);
    memcpy(s->mCur, &hash, 4);
    StreamTake(s, 4);
}

extern int lbl_804D447C;
extern int lbl_804D4480;
int SaveIsNewBest(void);
int SaveCommand(int command, int arg);
int SaveGetBestLevel(int slot);
const char* SaveGetSlotName(int slot);
extern "C" int fn_8014FF10(const char* name);
char* LevelNameBuffer2();

// 0x800596FC: reads the "[PLAYER]" block of the save data
extern "C" int fn_800596FC(PlayerSaveStream* s)
{
    Actor* p;
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        p = &lbl_804D43E0[i];
        if (s->mUnk0C < 0x20) {
            return 1;
        }
        if (!StreamReadTag(s, "[PLAYER]")) {
            return 1;
        }
        lbl_804D4470 = *(int*)StreamTake(s, 4);
        lbl_804D4474 = *(int*)StreamTake(s, 4);
        lbl_804D447C = *(int*)StreamTake(s, 4);
        lbl_804D4480 = *(int*)StreamTake(s, 4);
        if (SaveIsNewBest()) {
            lbl_804D4470 = lbl_804D447C;
            lbl_804D4474 = lbl_804D4480;
        } else if (strcmp(LevelNameBuffer2(), "MAINMENU") == 0) {
            lbl_804D4470 = 0;
            lbl_804D4474 = 0;
        }
        fn_80053D08(p, (PadOptions*)StreamTake(s, sizeof(PadOptions)));
    }
    return 1;
}

// 0x80059BDC: writes the "[PLAYER]" block of the save data
extern "C" int fn_80059BDC(PlayerSaveStream* s)
{
    Actor* p;
    int i;
    for (i = 0; i < lbl_804D43E4; i++) {
        int slot;
        int level;
        p = &lbl_804D43E0[i];
        if (s->mUnk04 < 0x24) {
            s->mUnk10 = 0;
            return 1;
        }
        StreamWriteTag(s, "[PLAYER]");
        *(int*)StreamTake(s, 4) = lbl_804D4470;
        *(int*)StreamTake(s, 4) = lbl_804D4474;
        slot = SaveCommand(5, 0);
        level = SaveGetBestLevel(slot);
        int best = fn_8014FF10(SaveGetSlotName(slot));
        if (best == level) {
            lbl_804D447C = lbl_804D4470;
            lbl_804D4480 = lbl_804D4474;
        }
        *(int*)StreamTake(s, 4) = lbl_804D447C;
        *(int*)StreamTake(s, 4) = lbl_804D4480;
        SavePadOptions((PadOptions*)StreamTake(s, sizeof(PadOptions)), p);
    }
    return 1;
}

// 0x80059E94
extern "C" void fn_80059E94(void)
{
    lbl_804D4470 = 0;
    lbl_804D4474 = 0;
}

// C stand-in for the shared VecNormalize block (include/game/vecnorm.h), which may only be used once the
// whole unit matches (same stand-in as u_80237690).

// Arguments of the reach check below.
struct PlayerReachArgs {
    Actor* mPlayer;   // 0x00
    int mUnk04;       // 0x04
    int mTarget;      // 0x08
    int mBlocked;     // 0x0C set when the target is out of view or something is in the way
};
void ActorAim(int* out, const Actor* a, int b);
extern "C" float fn_800A109C(float x);
extern "C" int fn_800BA7FC(int flag);
extern "C" void fn_80009170(int* from, int* to, u8 r, u8 g, u8 b);
extern "C" void fn_800090BC(Vec3* from, Vec3* to, u8 r, u8 g, u8 b);
extern "C" int fn_8005A420(struct HostPos* h, float* out);
extern "C" int fn_8005A4CC(Actor** pp);

// 0x80059EA4: whether the target is inside the player's view and nothing is between their heads
extern "C" int fn_80059EA4(PlayerReachArgs* args)
{
    Actor* p = args->mPlayer;
    PlayerJointMsg joint;
    Msg400 r;
    PlayerHitSegment seg;
    int dir[3];
    Vec3 aim;
    Vec3 toTarget;
    Vec3 point;
    Vec3 from;
    Vec3 to;
    int hit;
    if (!SendMsg(args->mTarget, 0x400, &r) || r.actor == 0) {
        return 0;
    }
    ActorAim(dir, p, 1);
    aim.x = dir[0];
    aim.y = dir[1];
    aim.z = dir[2];
    dir[0] = ((Placement*)r.actor)->pos.x - ((Placement*)p)->pos.x;
    dir[1] = ((Placement*)r.actor)->pos.y - ((Placement*)p)->pos.y;
    dir[2] = ((Placement*)r.actor)->pos.z - ((Placement*)p)->pos.z;
    toTarget.x = dir[0];
    toTarget.y = dir[1];
    toTarget.z = dir[2];
    aim.z = 0.0f;
    toTarget.z = 0.0f;
    VecNormalize(&aim, &aim);
    VecNormalize(&toTarget, &toTarget);
    if (fn_800A109C(aim.x * toTarget.x + aim.y * toTarget.y + aim.z * toTarget.z) > p->mFov) {
        args->mBlocked = 0;
        return 1;
    }
    joint.mJoint = AssetFind(0xF1754BF2, 0x0021C5E0);
    if (SendMsg(p->mId, 0x411, &joint)) {
        seg.mStart = joint.mPos;
    } else {
        seg.mStart.x = ((Placement*)p)->pos.x;
        seg.mStart.y = ((Placement*)p)->pos.y;
        seg.mStart.z = ((Placement*)p)->pos.z;
    }
    joint.mJoint = AssetFind(0xF1754BF2, 0x922BF04E);
    if (SendMsg(args->mTarget, 0x411, &joint)) {
        seg.mEnd = joint.mPos;
    } else {
        seg.mEnd.x = ((Placement*)r.actor)->pos.x;
        seg.mEnd.y = ((Placement*)r.actor)->pos.y;
        seg.mEnd.z = ((Placement*)r.actor)->pos.z;
    }
    if (fn_800BA7FC(0x20)) {
        fn_80009170(&seg.mStart.x, &seg.mEnd.x, 0, 0, 0xFF);
        hit = fn_8001F928(p, &seg, 0x1000A200, (void*)fn_8005A420, (int*)&point);
        if (hit) {
            from.x = point.x;
            from.y = point.y;
            from.z = point.z;
            to.x = point.x;
            to.y = point.y;
            to.z = point.z;
            from.x += 100.0f;
            to.x -= 100.0f;
            fn_800090BC(&from, &to, 0xFF, 0, 0);
            from.x = point.x;
            from.y = point.y;
            from.z = point.z;
            to.x = point.x;
            to.y = point.y;
            to.z = point.z;
            from.y += 100.0f;
            to.y -= 100.0f;
            fn_800090BC(&from, &to, 0xFF, 0, 0);
            from.x = point.x;
            from.y = point.y;
            from.z = point.z;
            to.x = point.x;
            to.y = point.y;
            to.z = point.z;
            from.z += 100.0f;
            to.z -= 100.0f;
            fn_800090BC(&from, &to, 0xFF, 0, 0);
        }
    } else {
        hit = fn_8001F928(p, &seg, 0x1000A200, (void*)fn_8005A4CC, 0);
    }
    if (hit) {
        args->mBlocked = 0;
    } else {
        args->mBlocked = 1;
    }
    return 1;
}

static inline int HostNotKind19(Actor** pp)
{
    int r;
    if (*pp == 0) {
        r = 1;
    } else if ((int)((*pp)->mId >> 24) == 0x13) {
        r = 0;
    } else {
        r = 1;
    }
    return r;
}

struct HostPos {
    Actor* mHost;     // 0x00
    u8 mUnk04[0x30 - 0x04];
    int mPos[3];      // 0x30
};

// 0x8005A420: position of the host as floats (unless it is of kind 0x13)
extern "C" int fn_8005A420(HostPos* h, float* out)
{
    if (HostNotKind19(&h->mHost)) {
        out[0] = h->mPos[0];
        out[1] = h->mPos[1];
        out[2] = h->mPos[2];
        return 1;
    }
    return 0;
}

// 0x8005A4CC: whether the host in *pp is missing or not of kind 0x13
extern "C" int fn_8005A4CC(Actor** pp)
{
    Actor* h = *pp;
    if (h == 0) {
        return 1;
    }
    return (int)(h->mId >> 24) != 0x13;
}

// Arguments of an item pickup: up to three items with their counts, at a place.
struct PlayerItemArgs {
    Actor* mPlayer;   // 0x00
    int mUnk04;       // 0x04
    u32 mItem[3];     // 0x08
    int mCount[3];    // 0x14
    Vec3 mPos;        // 0x20
};
int EffectRowClass(int id);
extern "C" int fn_800F7994(int id, u32 hash);

// 0x8005A4FC: picks up the items that are weapons, if the player is close enough
extern "C" int fn_8005A4FC(PlayerItemArgs* args)
{
    Actor* p = args->mPlayer;
    if (p->mUnk1500 <= 0.0f) {
        return 0;
    }
    float dx = ((Placement*)p)->pos.x;
    float dy = ((Placement*)p)->pos.y;
    float dz = ((Placement*)p)->pos.z;
    dx -= args->mPos.x;
    dy -= args->mPos.y;
    dz -= args->mPos.z;
    if (fn_802A1D04() == 0 || __fabsf(dx * dx + dy * dy + dz * dz) <= 262144.0f) {
        int i;
        int count = 0;
        int emitter;
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        for (i = 0; i < 3; i++) {
            if (args->mItem[i] != 0) {
                int id = Fn800F8A98(args->mItem[i]);
                if (id != 0) {
                    int row = EffectRowClass(id);
                    if (PlayerInHostInline(p) && !(row & 2)) {
                        continue;
                    }
                    if (!PlayerInHostInline(p) && !(row & 1)) {
                        continue;
                    }
                    switch ((int)fn_800F7A90(id)) {
                    case 0x001EB6CE:
                    case (int)0x8CA7FE7C:
                        if (Fn800F840C(emitter, id, args->mCount[i])) {
                            FxStart(FxFind("multi_genericpickup"), 0, 0);
                            count++;
                        }
                        break;
                    }
                }
                if (count) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Message 0xC0A: give the player `mAmount` of a full meter; the handler sets mResult to 1 if it refuses.
struct PlayerGiveMsg {
    Actor* mFrom;     // 0x00
    float mAmount;    // 0x04
    int mResult;      // 0x08
    int mUnk0C;       // 0x0C
};
// Gives one item to the player (inlined: retail passes its result on in r3).
static inline int PlayerTakeItem(Actor* p, int id, int count)
{
    PlayerGiveMsg m;
    if (p->mUnk1500 < 1.0f) {
        return 0;
    }
    switch (fn_800F8AF4(id)) {
    case (int)0xECA3D57B:
        m.mAmount = 0.1f;
        break;
    case (int)0xECA3D5B9:
        m.mAmount = 0.3f;
        break;
    case (int)0xECA3D5F7:
        m.mAmount = 0.5f;
        break;
    case (int)0xA7D6DA15:
        m.mAmount = 1.0f;
        break;
    default: {
        int emitter;
        QueryInt(p->mId, 0x2DA8293C, &emitter);
        return Fn800F840C(emitter, id, count);
    }
    }
    m.mFrom = p;
    p->mHandler(0xC0A, &m);
    if (m.mResult == 1) {
        return 0;
    }
    return 1;
}

// 0x8005A7A4: picks up the items (ammunition and refills), if the player is close enough
extern "C" int fn_8005A7A4(PlayerItemArgs* args)
{
    Actor* p = args->mPlayer;
    if (p->mUnk1500 <= 0.0f) {
        return 0;
    }
    float dx = ((Placement*)p)->pos.x;
    float dy = ((Placement*)p)->pos.y;
    float dz = ((Placement*)p)->pos.z;
    dx -= args->mPos.x;
    dy -= args->mPos.y;
    dz -= args->mPos.z;
    if (fn_802A1D04() == 0 || __fabsf(dx * dx + dy * dy + dz * dz) <= 262144.0f) {
        int i;
        int count = 0;
        for (i = 0; i < 3; i++) {
            if (args->mItem[i] != 0) {
                int id = Fn800F8A98(args->mItem[i]);
                if (id != -1) {
                    int row = EffectRowClass(id);
                    if (PlayerInHostInline(p) && !(row & 2)) {
                        continue;
                    }
                    if (!PlayerInHostInline(p) && !(row & 1)) {
                        continue;
                    }
                    if (PlayerTakeItem(p, id, args->mCount[i])) {
                        int fx = fn_800F7994(id, 0x7D08164B);
                        if (fx != -1) {
                            FxStart((void*)fx, 0, 0);
                        }
                        count++;
                    }
                }
            }
        }
        if (count) {
            return 1;
        }
    }
    return 0;
}

// Arguments of a meter refill step.
// 0x8005AAF8: id of the player's host (-1 if the player is not inside one)
extern "C" u32 fn_8005AAF8(Actor* a)
{
    if (a != 0 && PlayerInHostInline(a) && a->mUnk2740 == 0) {
        return a->mHost->mId;
    }
    return 0xFFFFFFFF;
}

struct PlayerRefillArgs {
    Actor* mPlayer;   // 0x00
    float mRate;      // 0x04 fraction of the full meter
    int mWasFull;     // 0x08
};

// 0x8005AB58: refills the meter (the host's inside a host, else the player's own) by a fraction of its size
extern "C" int fn_8005AB58(PlayerRefillArgs* args)
{
    Actor* p = args->mPlayer;
    float max;
    float* value;
    if (PlayerInHostInline(p)) {
        value = &p->mUnk2730;
        max = p->mUnk2734;
    } else {
        value = &p->mUnk1500;
        GhostMaxValue(p, &max);
    }
    if (*value < 1.0f) {
        return 0;
    }
    if (*value == max) {
        args->mWasFull = 1;
    } else {
        args->mWasFull = 0;
    }
    *value += (float)(int)(max * args->mRate);
    if (*value > max) {
        *value = max;
    }
    return 1;
}

extern int lbl_804D270C;

void PlayerApplyHeldSlotState(void* p);
void PlayerSelectHeldState(void* p);

// Message 0xC07: move to `mPos`, facing `mRot`.
struct PlayerMoveMsg {
    Actor* mFrom;     // 0x00
    int mMode;        // 0x04
    int mUnk08[2];    // 0x08
    IVec3 mPos;       // 0x10
    IVec3 mRot;       // 0x1C
};
// Cross product of two fixed-point vectors (no rescale).
static inline void ICross(IVec3* out, const IVec3* a, const IVec3* b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}
void PlayerUpdateGunMotion(float dt, void* owner);
void WrapAngle(IVec3* out, IVec3* in);
extern "C" void fn_800E0CB8(IVec3* out, IVec3* in);
void Mtx3SetRow(int* m, const int* v, int row);
void HudBlockSet(void* unused, int* block, int value);
void Fn8008E33C(int anim, int a, float f);

// 0x8005ADAC: once flagged, re-levels the player along its aim and restarts its animations
extern "C" int fn_8005ADAC(Actor** pp)
{
    Actor* p = *pp;
    p->mFlags &= ~0x20000;
    if (!(p->mFlags4C & 1)) {
        return 1;
    }
    PlayerUpdateGunMotion(1.0f, p);
    p->mFlags4C &= ~1;
    PlayerMoveMsg m;
    IVec3 angles;
    IVec3 side;
    IVec3 forward;
    IVec3 up;
    m.mFrom = *pp;
    m.mPos = *(IVec3*)((u8*)p + 0x24);
    fn_8009F190(&angles, p);
    angles.z -= 0x400;
    WrapAngle(&angles, &angles);
    VecSwapXY2(&m.mRot, &angles);
    m.mRot.x = 0;
    m.mRot.y = 0;
    m.mFrom = p;
    m.mMode = 3;
    p->mHandler(0xC07, &m);
    up.x = 0;
    up.y = 0;
    up.z = 0x1000;
    ActorAim(&forward.x, p, 1);
    ICross(&side, &forward, &up);
    fn_800E0CB8(&side, &side);
    ICross(&forward, &up, &side);
    fn_800E0CB8(&forward, &forward);
    Mtx3SetRow((int*)p, &side.x, 0);
    Mtx3SetRow((int*)p, &forward.x, 1);
    Mtx3SetRow((int*)p, &up.x, 2);
    HudBlockSet(p, &p->mUnk1508, 1);
    Fn8008E33C(p->mUnk7C, 0, 0.0f);
    Fn8008E33C(p->mUnk7C, 1, 0.0f);
    Fn8008E33C(p->mUnk7C, 2, 0.0f);
    Fn8008E33C(p->mUnkD4, 0, 0.0f);
    Fn8008E33C(p->mUnkD4, 1, 0.0f);
    Fn8008E33C(p->mUnkD4, 2, 0.0f);
    return 1;
}

// 0x8005B010
extern "C" int fn_8005B010(Actor** pp)
{
    Actor* a = *pp;
    int first;
    int second;
    a->mFlags4C |= 1;
    a->mFlags |= 0x20000;
    PlayerApplyHeldSlotState(a);
    PlayerSelectHeldState(a);
    QueryInt(a->mId, 0x2DA8293C, &first);
    QueryInt(a->mId, 0xDFF3097A, &second);
    fn_800F7AF0(first, second);
    return 1;
}

int ActorIsActive(Actor* a);
void ActorRelinkOwners(Actor* a);
int ActorVisibleFlag(Actor* a);
extern "C" void fn_800C6C28(float dt);
extern "C" void fn_8009F028(Actor* a, IVec3* angles);
extern "C" int fn_800758E4(Actor* p, void* a, int b, float dt);

// 0x8005B148: places the player at `pos` facing `rot` (either may be null) and settles it
extern "C" void fn_8005B148(Actor* p, IVec3* pos, IVec3* rot)
{
    if (rot != 0) {
        IVec3 angles;
        VecSwapXY(&angles, rot);
        FixedToRad(&p->mUnk688, &angles);
        fn_8009F028(p, &angles);
    }
    if (pos != 0) {
        ((Placement*)p)->pos.x = pos->x;
        ((Placement*)p)->pos.y = pos->y;
        ((Placement*)p)->pos.z = pos->z;
        if (ActorIsActive(p)) {
            ActorRelinkOwners(p);
        }
        if (ActorVisibleFlag(p)) {
            p->mUnk610 = pos->z + 0x80;
            p->mUnk630 = p->mUnk610;
            p->mUnk634 = fn_800758E4(p, p->mUnk604Info, 0, 100.0f);
            if (p->mUnk614 > ((Placement*)p)->pos.z - p->mUnk64C) {
                ((Placement*)p)->pos.z = p->mUnk614 + p->mUnk64C;
                p->mUnk610 = p->mUnk614;
            }
        } else {
            p->mUnk610 = ((Placement*)p)->pos.z - p->mUnk64C;
        }
        PlayerAnchor* anchor = (PlayerAnchor*)p->mBone140C;
        anchor->mPos.x = ((Placement*)p)->pos.x;
        anchor->mPos.y = ((Placement*)p)->pos.y;
        anchor->mPos.z = ((Placement*)p)->pos.z;
    }
    p->mUnk67C.x = ((Placement*)p)->pos.x;
    p->mUnk67C.y = ((Placement*)p)->pos.y;
    p->mUnk67C.z = ((Placement*)p)->pos.z;
    p->mState &= ~0x800;
    PlayerApplyHeldSlotState(p);
    p->mUnk63C = 0;
    p->mUnk650.x = 0.0f;
    p->mUnk650.y = 0.0f;
    p->mUnk650.z = 0.0f;
    p->mUnk618 = 0.0f;
    ActorGetMatrix((Mtx34*)&p->mUnk1C0, p);
    ((Player*)p)->Update(100.0f);
    fn_800C6C28(100.0f);
    p->mUnk1F0.y = 0.0f;
    if (ActorIsActive(p)) {
        ActorRelinkOwners(p);
    }
    p->mUnk14E8 = 0.0f;
}

// Trail description passed to TrailCreate (layout of u_801E5B3C's TrailDesc).
struct TrailDesc {
    int unk0;               // 0x00
    int owner;              // 0x04
    int unk8;               // 0x08 model node
    int segments;           // 0x0C
    float width;            // 0x10
    float unk14;            // 0x14
    u8 pad18[8];            // 0x18
    float unk20;            // 0x20
    float unk24;            // 0x24
    float unk28;            // 0x28
    float unk2C;            // 0x2C
    int texture;            // 0x30
    u8 color[3];            // 0x34
    u8 pad37[0x3C - 0x37];  // 0x37 (39 of these fill the stack frame of fn_8005B3EC)
};
int TrailCreate(TrailDesc* desc);
void TrailDestroy(int trail);

// Hangs one trail on a node of the player's model. Retail repeats this block 39 times, each with its own stack slot.
static inline int AddTrail(Actor* p, const int* node, int segments, u8 r, u8 g, u8 b)
{
    TrailDesc d;
    d.owner = p->mId;
    d.width = 49.0f;
    d.unk14 = -4.0f;
    d.unk20 = 0.01f;
    d.unk24 = -5.0f;
    d.unk28 = 31.0f;
    d.unk2C = 0.3f;
    d.texture = AssetFind(0xF2E2BEB8, 0xC6AD619D);
    d.unk8 = *node;
    d.segments = segments;
    d.color[0] = r;
    d.color[1] = g;
    d.color[2] = b;
    return TrailCreate(&d);
}

// Removes the trails of the second set (nodes 0x130C-0x1354). Retail repeats this block and the next one twice.
static inline void DestroyTrailsB(Actor* p)
{
    if (p->mUnk1358[23] != -1) {
        TrailDestroy(p->mUnk1358[23]);
        TrailDestroy(p->mUnk1358[24]);
        TrailDestroy(p->mUnk1358[25]);
        TrailDestroy(p->mUnk1358[26]);
        TrailDestroy(p->mUnk1358[27]);
        TrailDestroy(p->mUnk1358[28]);
        TrailDestroy(p->mUnk1358[29]);
        TrailDestroy(p->mUnk1358[30]);
        TrailDestroy(p->mUnk1358[31]);
        TrailDestroy(p->mUnk1358[32]);
        TrailDestroy(p->mUnk1358[33]);
        TrailDestroy(p->mUnk1358[34]);
        TrailDestroy(p->mUnk1358[35]);
        TrailDestroy(p->mUnk1358[36]);
        TrailDestroy(p->mUnk1358[37]);
        TrailDestroy(p->mUnk1358[38]);
        TrailDestroy(p->mUnk1358[39]);
        TrailDestroy(p->mUnk1358[40]);
        TrailDestroy(p->mUnk1358[41]);
        p->mUnk1358[23] = -1;
        p->mUnk1358[24] = -1;
        p->mUnk1358[25] = -1;
        p->mUnk1358[26] = -1;
        p->mUnk1358[27] = -1;
        p->mUnk1358[28] = -1;
        p->mUnk1358[29] = -1;
        p->mUnk1358[30] = -1;
        p->mUnk1358[31] = -1;
        p->mUnk1358[32] = -1;
        p->mUnk1358[33] = -1;
        p->mUnk1358[34] = -1;
        p->mUnk1358[35] = -1;
        p->mUnk1358[36] = -1;
        p->mUnk1358[37] = -1;
        p->mUnk1358[38] = -1;
        p->mUnk1358[39] = -1;
        p->mUnk1358[40] = -1;
        p->mUnk1358[41] = -1;
    }
}

// Removes the trails of the first set (nodes 0x12B0-0x1308). Retail handles entry 16 twice, in both lists.
static inline void DestroyTrailsA(Actor* p)
{
    if (p->mUnk1358[0] != -1) {
        TrailDestroy(p->mUnk1358[0]);
        TrailDestroy(p->mUnk1358[1]);
        TrailDestroy(p->mUnk1358[5]);
        TrailDestroy(p->mUnk1358[7]);
        TrailDestroy(p->mUnk1358[8]);
        TrailDestroy(p->mUnk1358[9]);
        TrailDestroy(p->mUnk1358[10]);
        TrailDestroy(p->mUnk1358[11]);
        TrailDestroy(p->mUnk1358[12]);
        TrailDestroy(p->mUnk1358[13]);
        TrailDestroy(p->mUnk1358[14]);
        TrailDestroy(p->mUnk1358[15]);
        TrailDestroy(p->mUnk1358[16]);
        TrailDestroy(p->mUnk1358[16]);
        TrailDestroy(p->mUnk1358[17]);
        TrailDestroy(p->mUnk1358[18]);
        TrailDestroy(p->mUnk1358[19]);
        TrailDestroy(p->mUnk1358[20]);
        TrailDestroy(p->mUnk1358[21]);
        TrailDestroy(p->mUnk1358[22]);
        p->mUnk1358[0] = -1;
        p->mUnk1358[1] = -1;
        p->mUnk1358[5] = -1;
        p->mUnk1358[7] = -1;
        p->mUnk1358[8] = -1;
        p->mUnk1358[9] = -1;
        p->mUnk1358[10] = -1;
        p->mUnk1358[11] = -1;
        p->mUnk1358[12] = -1;
        p->mUnk1358[13] = -1;
        p->mUnk1358[14] = -1;
        p->mUnk1358[15] = -1;
        p->mUnk1358[16] = -1;
        p->mUnk1358[16] = -1;
        p->mUnk1358[17] = -1;
        p->mUnk1358[18] = -1;
        p->mUnk1358[19] = -1;
        p->mUnk1358[20] = -1;
        p->mUnk1358[21] = -1;
        p->mUnk1358[22] = -1;
    }
}

// 0x8005B3EC: adds (`on` 1) or removes one of the two sets of trails of the ghost's nodes; inside a host both go
extern "C" void fn_8005B3EC(Actor* p, int asset, int on)
{
    if (PlayerInHostInline(p)) {
        DestroyTrailsB(p);
        DestroyTrailsA(p);
    } else if (asset == AssetFind(0xD9044CBB, 0x098E3BF0)) {
        if (on == 1) {
            if (p->mUnk1358[23] == -1 && lbl_804D43F0 == 0) {
                p->mUnk1358[23] = AddTrail(p, &p->mUnk12B8[21], 500, 101, 137, 255);
                p->mUnk1358[24] = AddTrail(p, &p->mUnk12B8[22], 300, 255, 174, 16);
                p->mUnk1358[25] = AddTrail(p, &p->mUnk12B8[23], 500, 101, 137, 255);
                p->mUnk1358[26] = AddTrail(p, &p->mUnk12B8[24], 400, 255, 174, 16);
                p->mUnk1358[27] = AddTrail(p, &p->mUnk12B8[25], 700, 101, 137, 255);
                p->mUnk1358[28] = AddTrail(p, &p->mUnk12B8[26], 300, 255, 174, 16);
                p->mUnk1358[29] = AddTrail(p, &p->mUnk12B8[27], 600, 101, 137, 255);
                p->mUnk1358[30] = AddTrail(p, &p->mUnk12B8[28], 600, 255, 174, 16);
                p->mUnk1358[31] = AddTrail(p, &p->mUnk12B8[29], 400, 101, 137, 255);
                p->mUnk1358[32] = AddTrail(p, &p->mUnk12B8[30], 500, 101, 137, 255);
                p->mUnk1358[33] = AddTrail(p, &p->mUnk12B8[31], 400, 255, 174, 16);
                p->mUnk1358[34] = AddTrail(p, &p->mUnk12B8[32], 300, 101, 137, 255);
                p->mUnk1358[35] = AddTrail(p, &p->mUnk12B8[33], 500, 101, 137, 255);
                p->mUnk1358[36] = AddTrail(p, &p->mUnk12B8[34], 400, 255, 174, 16);
                p->mUnk1358[37] = AddTrail(p, &p->mUnk12B8[35], 300, 101, 137, 255);
                p->mUnk1358[38] = AddTrail(p, &p->mUnk12B8[36], 500, 101, 137, 255);
                p->mUnk1358[39] = AddTrail(p, &p->mUnk12B8[37], 300, 255, 174, 16);
                p->mUnk1358[40] = AddTrail(p, &p->mUnk12B8[38], 500, 101, 137, 255);
                p->mUnk1358[41] = AddTrail(p, &p->mUnk12B8[39], 400, 101, 137, 255);
            }
        } else {
            DestroyTrailsB(p);
        }
    } else if (asset == AssetFind(0xD9044CBB, 0x50EC64DA)) {
        if (on == 1) {
            if (p->mUnk1358[0] == -1) {
                p->mUnk1358[0] = AddTrail(p, &p->mUnk12B0, 500, 101, 137, 255);
                if (lbl_804D43F0 == 0) {
                    p->mUnk1358[7] = AddTrail(p, &p->mUnk12B8[5], 500, 255, 174, 16);
                    p->mUnk1358[8] = AddTrail(p, &p->mUnk12B8[6], 500, 101, 137, 255);
                    p->mUnk1358[1] = AddTrail(p, &p->mUnk12B4, 500, 101, 137, 255);
                    p->mUnk1358[22] = AddTrail(p, &p->mUnk12B8[20], 500, 101, 137, 255);
                    p->mUnk1358[21] = AddTrail(p, &p->mUnk12B8[19], 500, 255, 174, 16);
                    p->mUnk1358[12] = AddTrail(p, &p->mUnk12B8[10], 500, 255, 174, 16);
                    p->mUnk1358[5] = AddTrail(p, &p->mUnk12B8[3], 500, 101, 137, 255);
                    p->mUnk1358[11] = AddTrail(p, &p->mUnk12B8[9], 500, 101, 137, 255);
                    p->mUnk1358[20] = AddTrail(p, &p->mUnk12B8[18], 500, 255, 174, 16);
                    p->mUnk1358[16] = AddTrail(p, &p->mUnk12B8[14], 300, 101, 137, 255);
                    p->mUnk1358[9] = AddTrail(p, &p->mUnk12B8[7], 500, 101, 137, 255);
                    p->mUnk1358[14] = AddTrail(p, &p->mUnk12B8[12], 600, 255, 174, 16);
                    p->mUnk1358[13] = AddTrail(p, &p->mUnk12B8[11], 600, 101, 137, 255);
                    p->mUnk1358[18] = AddTrail(p, &p->mUnk12B8[16], 500, 101, 137, 255);
                    p->mUnk1358[15] = AddTrail(p, &p->mUnk12B8[13], 300, 255, 174, 16);
                    p->mUnk1358[10] = AddTrail(p, &p->mUnk12B8[8], 500, 101, 137, 255);
                    p->mUnk1358[19] = AddTrail(p, &p->mUnk12B8[17], 500, 101, 137, 255);
                    p->mUnk1358[17] = AddTrail(p, &p->mUnk12B8[15], 500, 255, 174, 16);
                }
            }
        } else {
            DestroyTrailsA(p);
        }
    }
}

// Arguments of a player flag change.
struct PlayerFlagArgs {
    Actor* mPlayer;   // 0x00
    int mOn;          // 0x04
    u32 mBits;        // 0x08
};
extern "C" void fn_8006B360(void* pads);
extern "C" void fn_80090390(int a, int b);

// 0x8005CC5C: sets or clears player flags; setting them resets the held item and the keyed settings
extern "C" int fn_8005CC5C(PlayerFlagArgs* args)
{
    Actor* p = args->mPlayer;
    if (args->mOn) {
        int first;
        int second;
        fn_8006B360(p->mPadState);
        p->mFlags |= args->mBits;
        p->mUnk73C = 0;
        if (p->mMode != 0x16) {
            fn_80090390(p->mUnk7C, 0);
            p->mUnk80 = -1;
            p->mUnk84 = -1;
            p->mUnk88 = -1;
            PlayerApplyHeldSlotState(p);
            PlayerSelectHeldState(p);
        }
        QueryInt(p->mId, 0x2DA8293C, &first);
        QueryInt(p->mId, 0xDFF3097A, &second);
        fn_800F7AF0(first, second);
    } else {
        p->mFlags &= ~args->mBits;
    }
    return 1;
}

// Message 0x407: damage (0x5C bytes). A receiver may change the amount before it passes the message on.
struct PlayerDamageMsg {
    Actor* mPlayer;   // 0x00 receiver
    Actor* mUnk04;    // 0x04
    int mSender;      // 0x08 id of the attacker
    float mAmount;    // 0x0C
    float mFraction;  // 0x10 part of the host's meter
    int mKind;        // 0x14 name hash of the kind of damage
    IVec3 mPos;       // 0x18 where it hit
    IVec3 mDir;       // 0x24
    IVec3 mFrom;      // 0x30 where it came from
    int mUnk3C;       // 0x3C
    int mUnk40;       // 0x40
    int mNode;        // 0x44 node that was hit
    int mUnk48;       // 0x48
    float mUnk4C;     // 0x4C
    float mUnk50;     // 0x50
    int mAlive;       // 0x54 reply: 0 = the player died
    int mUnk58;       // 0x58
};

struct ExtraMsg;
void HudElemSetPos(float x, float y, float z, Hud* hud, HudElem* e);
bool SpawnEffectParticleTinted(int* start, int* dir);
extern "C" void fn_8001EAF8(void* pos, int radius, int (*fn)(void*, int*), void* data, int a);
int fn_8007EFA4(int a, int b, const char* name, int c, int d, int e, int f);
int ActorAnimState(int owner, u32 anim);
int ModelBoneName(int model, int bone);
void ExtraTrailApply(ExtraHolder* h, ExtraMsg* msg);
extern "C" void fn_80075560(void* owner, float dt);
extern "C" void fn_8013F4B8(Actor* a, u32 handle);
extern "C" int fn_8005F64C(int target, u32 hash, int value);
extern "C" int fn_8005F6EC(int target, u32 hash, int* out);
extern "C" int fn_8005F794(void* a, int* data);
extern "C" void fn_8005F820(Actor* p, IVec3* from);
extern "C" void fn_8005F590(PlayerDamageMsg* d, const PlayerDamageMsg* s);
extern "C" void fn_80064EC4(void);
extern float lbl_804D2710;
extern float lbl_804D2714;
extern float lbl_804D27D0;  // blur of the hit 0xE0490B9B
extern float lbl_804D27D4;
extern float lbl_804D27D8;
extern float lbl_804D27DC;
extern float lbl_804D27E0;
extern float lbl_804D27E4;  // blur of the hit 0x1BA3EE4A
extern float lbl_804D27E8;
extern float lbl_804D27EC;
extern float lbl_804D27F0;
extern float lbl_804D27F4;

// Retail loads the second value first, as for the arguments of an inlined function.
static inline float MaxFloat(float a, float b)
{
    return a > b ? a : b;
}

static inline float ClampFloat(float x, float low, float high)
{
    return x < low ? low : (x > high ? high : x);
}

// 0x8005CDE8: damage to the player (message 0x407): feedback for its kind, then takes it off the host's meter
// (inside a host) or the ghost's own, and reports the death
extern "C" int fn_8005CDE8(PlayerDamageMsg* m)
{
    Actor* p = m->mPlayer;
    float damage = 0.0f;
    float drain = damage;
    int reported = 0;
    int friendly = 0;
    int emitter;
    Actor* host;
    if (p->mUnk273C != 0 && fn_802A1D04() == 0) {
        return 1;
    }
    if (fn_802A1D04() == 3 && (p->mUnk273C != 0 || p->mUnk2738 != 0)) {
        return 1;
    }
    if (fn_8020B97C(p) != 0 || p->mMode == 0xC) {
        return 1;
    }
    fn_8005F6EC(0x4B000000, 0x0E83B88B, &friendly);
    if (friendly == 0) {
        int team = PlayerTeam(p->mUnk14A4);
        if (team == PlayerTeam(HandleToPlayer(m->mSender)) && m->mSender != (int)PlayerActorId(p)) {
            return 1;
        }
    }
    if (HostIsActive(p) != 0) {
        return 1;
    }
    if (p->mMode != 0xD) {
        p->mUnk26B0 = m->mNode;
    }
    switch (m->mKind) {
    case 0x75715902:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        if (lbl_804D43F0 != 0) {
            m->mAmount *= 2.0f;
        }
        if (p->mUnk12B4 == ModelBoneName(p->mModel58, m->mNode)) {
            m->mAmount = 3.0f * m->mAmount;
        }
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 4000, 4000);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
            fn_8001EAF8((u8*)p + 0x24, 30000, fn_8005F794, m, 0);
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0xB4870625 &&
                p->mSet[1]->mUnk0C != 0x66B15822) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0x001F336D:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 1000, 16, 33);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
            fn_800C5E00(p->mBody, 1, 1000, 60, 0);
            fn_8007EF48(p->mBody, 1, "Blur Hit", 0, 0, 0, 0, 0, 0, (int)p);
            if (m->mSender != -1) {
                SendC14(m->mSender, p->mId, 0, 0x7BDA2B92);
            }
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0x66B15822 &&
                p->mSet[1]->mUnk0C != 0xB4870625) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0xB062628C:
        return 1;
    case 0x53D456BE:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 1000, 16, 33);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
            fn_800C5E00(p->mBody, 1, 1000, 60, 0);
            if (m->mSender != -1) {
                SendC14(m->mSender, p->mId, 0, 0x7BDA2B92);
            }
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0x66B15822 &&
                p->mSet[1]->mUnk0C != 0xB4870625) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0x1BA3EE4A:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 1000, 16, 33);
            damage = m->mAmount;
            fn_80163918(0.9f, 0.05f, 0.05f, 0.33f, 800.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
            fn_80045EE4(lbl_804D27E4 * m->mAmount, lbl_804D27EC, lbl_804D27E8, lbl_804D27F0 * m->mAmount, lbl_804D27F4, p);
            p->mUnk27E8.x = m->mFrom.x;
            p->mUnk27E8.y = m->mFrom.y;
            p->mUnk27E8.z = m->mFrom.z;
            p->mUnk27F4 = m->mSender;
            fn_800C5E00(p->mBody, 1, 1000, 60, 0);
            if (m->mSender != -1) {
                SendC14(m->mSender, p->mId, 0, 0x7BDA2B92);
            }
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0x66B15822 &&
                p->mSet[1]->mUnk0C != 0xB4870625) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0xE0490B9B:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 1000, 16, 33);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            p->mUnk27E8.x = m->mFrom.x;
            p->mUnk27E8.y = m->mFrom.y;
            p->mUnk27E8.z = m->mFrom.z;
            p->mUnk27F4 = m->mSender;
            fn_8005F820(p, &m->mFrom);
            fn_80045EE4(lbl_804D27D0, lbl_804D27D8, lbl_804D27D4, lbl_804D27DC, lbl_804D27E0, p);
            if (m->mSender != -1) {
                SendC14(m->mSender, p->mId, 0, 0x7BDA2B92);
            }
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0x66B15822 &&
                p->mSet[1]->mUnk0C != 0xB4870625) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0xB87F5DC2:
        p->mUnk2660 = MaxFloat(40.0f, p->mUnk2660);
        FxStart(lbl_804D4498, 0, 0);
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 1000, 16, 33);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            p->mUnk27E8.x = m->mFrom.x;
            p->mUnk27E8.y = m->mFrom.y;
            p->mUnk27E8.z = m->mFrom.z;
            p->mUnk27F4 = m->mSender;
            fn_8005F820(p, &m->mFrom);
            fn_80045EE4(3.4f, 3.4f, 200.0f, 260.0f, 700.0f, p);
            if (m->mSender != -1) {
                SendC14(m->mSender, p->mId, 0, 0x7BDA2B92);
            }
            if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1 &&
                p->mSet[1]->mHash != 0x1EFDFF && p->mSet[1]->mUnk0C != 0x737CF478 && p->mSet[1]->mUnk0C != 0x66B15822 &&
                p->mSet[1]->mUnk0C != 0xB4870625) {
                SpawnEffectParticleTinted(&m->mPos.x, &m->mDir.x);
            }
        }
        break;
    case 0x6D57DA0A:
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 4000, 4000);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
        }
        break;
    case 0x6D57E804:
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 2, 300, 5000, 5000);
            damage = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
        }
        break;
    case 0xB9FC42F5:
        if (PlayerInHostInline(p)) {
            if (lbl_804D43F0 != 0) {
                if (p->mUnk2740 != 0 &&
                    (p->mHost == 0 || ((int)(p->mHost->mId >> 24) == 1 &&
                                       ((int)p->mHost->mId == m->mSender || (int)p->mId == m->mSender)))) {
                    damage = 0.0f;
                } else {
                    p->mUnk265C = MaxFloat(200.0f, p->mUnk265C);
                    if (!(p->mState & 0x10000)) {
                        fn_800E1BD8(p->mUnk58C, 1, 700, 4000, 4000);
                        fn_800C5E00(p->mBody, 1, 1000, 45, 0);
                        fn_8007EF48(p->mBody, 1, "Blur Hit", 0, 0, 0, 0, 0, 0, (int)p);
                        damage = m->mAmount;
                        HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
                        fn_8005F820(p, &m->mFrom);
                    }
                }
            } else {
                p->mUnk265C = MaxFloat(200.0f, p->mUnk265C);
                fn_8007EF48(p->mBody, 1, "Blur Hit", 0, 0, 0, 0, 0, 0, (int)p);
                fn_800C5E00(p->mBody, 1, 1000, 45, 0);
                fn_8005F820(p, &m->mFrom);
                fn_80163918(0.9f, 0.05f, 0.05f, 0.5f, 1500.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
                fn_800E1BD8(p->mUnk58C, 1, 700, 4000, 4000);
                if (PlayerInHostInline(p)) {
                    if (m->mSender != (int)p->mId && (p->mFlags & 0x80000000)) {
                        damage = MaxFloat(m->mFraction * p->mUnk2730, 0.1f * p->mUnk2734);
                    } else if (m->mSender == (int)p->mId && (p->mFlags & 0x40000000)) {
                        damage = MaxFloat(m->mFraction * p->mUnk2730, 0.1f * p->mUnk2734);
                    } else {
                        damage = MaxFloat(m->mFraction * p->mUnk2730, lbl_804D2778 * p->mUnk2734);
                    }
                } else {
                    damage = 0.0f;
                }
            }
        }
        break;
    case 0x2EFC66CA:
        if (PlayerInHostInline(p)) {
            if (p->mUnk1C68 == 0 && p->mUnk2798 == -1 && !(p->mState & 0x10000) && HostIsActive(p) == 0 &&
                (lbl_804D43F0 != 0 || m->mSender != (int)p->mId)) {
                PlayerDamageMsg hit;
                p->mUnk2648 = lbl_804D43F0 != 0 ? lbl_804D2714 : lbl_804D2710;
                if (p->mUnk1CAC != 0) {
                    fn_8005F64C(p->mId, 0x97F8D1A0, 1);
                }
                fn_800E1BD8(p->mUnk58C, 1, 100, 4000, 4000);
                if (p->mUnk2730 - m->mAmount > 0.0f) {
                    GhostNotify(&p->mUnk26E0, 1, 0);
                    SendC14(p->mHost->mId, p->mId, 0, 0x2EFC66CA);
                }
                m->mAmount = 0.0f;
                fn_800B42E0(&p->mUnk67C, p->mId, 1, 0x201, 2001.0f);
                fn_800507B4(p);
                memset(&hit, 0, sizeof(hit));
                hit.mAmount = 0.0f;
                hit.mKind = 0xE0490B9B;
                hit.mPlayer = m->mPlayer;
                hit.mUnk04 = m->mUnk04;
                hit.mSender = m->mSender;
                hit.mPos.x = m->mPos.x;
                hit.mPos.y = m->mPos.y;
                hit.mPos.z = m->mPos.z;
                SendMsg(p->mId, 0x407, &hit);
            }
        } else {
            fn_800507B4(p);
            p->mUnk734 = 0.0f;
            p->mUnk2648 = lbl_804D43F0 != 0 ? lbl_804D2714 : lbl_804D2710;
        }
        break;
    case 0x013F97BA:
        if (PlayerInHostInline(p) && p->mUnk2798 == -1 && !(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 4000, 4000);
            GhostNotify(&p->mUnk26E0, 0, 0);
        }
        break;
    case 0x6A5089FD:
        if (PlayerInHostInline(p) && p->mUnk2798 == -1 && !(p->mState & 0x10000)) {
            PlayerDamageMsg hit;
            int target = p->mHost->mId;
            fn_800E1BD8(p->mUnk58C, 1, 100, 4000, 4000);
            GhostNotify(&p->mUnk26E0, 0, 0);
            fn_8005F64C(target, 0xD239ADCA, p->mId);
            memcpy(&hit, m, sizeof(hit));
            hit.mAmount = 0.0f;
            SendMsg(target, 0x407, &hit);
        }
        break;
    case 0x4B82E98D:
        p->mUnk265C = MaxFloat(120.0f, p->mUnk265C);
        damage = m->mAmount;
        drain = m->mAmount;
        HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
        fn_800E1BD8(p->mUnk58C, 4, 120, 5, 100);
        break;
    case 0x0021824C:
        damage = m->mAmount;
        drain = m->mAmount;
        fn_800E1BD8(p->mUnk58C, 1, 200, 0, 0);
        break;
    case 0xB3082735:
        damage = m->mAmount;
        drain = m->mAmount;
        fn_800E1BD8(p->mUnk58C, 2, 40, 0, 0);
        break;
    case 0xEA31D667:
        fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
        damage = m->mAmount;
        break;
    case 0x4C0B677C:
        fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
        HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
        fn_8007EFA4(p->mBody, 1, "Red Flash", 0, 0, 0, 0);
        damage = m->mAmount;
        AskPlayerSlot(p, (u32)lbl_804D4494, 0);
        break;
    case 0x403548D0:
        if (m->mNode == p->mUnk12B4) {
            m->mAmount = 3.0f * m->mAmount;
        }
        fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
        if (PlayerInHostInline(p)) {
            drain = damage = 0.0f;
        } else {
            damage = m->mAmount;
            drain = m->mAmount;
            if (fn_802A1D04() == 0 && m->mSender == (int)GetPlayer()->mId) {
                drain *= 0.5f;
            }
            if (p->mFontA == -1) {
                HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            }
            fn_800C5E00(p->mBody, 1, 1000, 45, 0);
        }
        fn_8005F820(p, &m->mFrom);
        break;
    case 0xF62EAC61:
        if (m->mNode == p->mUnk12B4) {
            m->mAmount = 3.0f * m->mAmount;
        }
        fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
        if (PlayerInHostInline(p)) {
            drain = damage = 0.0f;
        } else {
            damage = m->mAmount;
            drain = m->mAmount;
            fn_80163918(0.9f, 0.05f, 0.05f, 0.5f, 1500.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_800C5E00(p->mBody, 1, 1000, 500, 1);
        }
        fn_8005F820(p, &m->mFrom);
        break;
    case 0x8E6B7D5C:
        if (m->mSender == (int)p->mId && p->mHost != 0) {
            PlayerDamageMsg hit;
            memset(&hit, 0, sizeof(hit));
            fn_8005F590(&hit, m);
            SendMsg(p->mHost->mId, 0x407, &hit);
        }
        fn_800E1BD8(p->mUnk58C, 4, 200, 1, 150);
        HudElemSetPos(0.0f, 1.0f, 1.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
        if (p->mUnk2730 > 0.0f) {
            drain = 0.0f;
            damage = m->mAmount;
        }
        break;
    case 0x672F35C2:
        if (p->mUnk1500 <= 0.0f && lbl_804D43F0 != 0 && fn_802A1D04() != 3) {
            fn_800FC764(p->mId, 0);
            return 1;
        }
        break;
    case 0x8FC151EE:
        if (PlayerInHostInline(p)) {
            if (p->mUnk2730 > 0.0f) {
                HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
                fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
                damage = m->mAmount;
                drain = m->mAmount;
            }
        } else {
            drain = damage = 0.0f;
        }
        break;
    case 0x12DD2E2A:
    case 0x0020EE36:
    case 0x00010EF3:
        if (PlayerInHostInline(p)) {
            if (p->mUnk2730 > 0.0f) {
                float power;
                fn_80163918(0.75f, 0.15f, 0.15f, 0.5f, 750.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
                if (m->mKind != 0x00010EF3) {
                    if (p->mUnk26B8 <= 0.0f) {
                        AskPlayerSlot(p, (u32)lbl_804D4494, 0);
                        p->mUnk26B8 = 1000.0f;
                    }
                    if (lbl_804D270C == -1) {
                        lbl_804D270C = FxStart(lbl_804D449C, (int)fn_80064EC4, 0);
                    }
                } else {
                    fn_800C5E00(p->mBody, 1, 1000, 45, 0);
                }
                power = ClampFloat(0.0001f * m->mAmount, 0.0f, 1.0f);
                fn_800E1BD8(p->mUnk58C, 3, 100, (int)(90.0f * power + 10.0f), (int)(40.0f * (1.0f - power) + 5.0f));
                SendC14(p->mId, p->mId, 10, 0x934B9C11);
                damage = m->mAmount;
                drain = 0.0f;
                fn_8005F820(p, &m->mFrom);
            }
        } else {
            drain = damage = 0.0f;
        }
        break;
    case 0xA443F248:
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
            damage = m->mAmount;
            drain = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
        }
        break;
    case 0x001F0C31:
        if (!(p->mState & 0x10000)) {
            fn_800E1BD8(p->mUnk58C, 3, 200, 50, 100);
            damage = 0.0f;
            drain = m->mAmount;
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
        }
        break;
    case 0x03C5E451:
        if (PlayerInHostInline(p) && p->mHost != 0 && (int)(p->mHost->mId >> 24) != 1) {
            if (p->mUnk2730 > 0.0f) {
                HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
                fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
                damage = m->mAmount;
                drain = 0.0f;
                fn_8005F820(p, &m->mFrom);
            }
        } else {
            drain = damage = 0.0f;
        }
        break;
    case 0x6CA5F172:
        if (!(p->mState & 0x10000)) {
            if (PlayerInHostInline(p)) {
                damage = m->mAmount;
            } else {
                drain = m->mAmount;
            }
        }
        break;
    case 0x922BFFF1:
        drain = m->mAmount;
        break;
    case 0xC8759B80:
        if (PlayerInHostInline(p)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            damage = m->mAmount;
            fn_8005F820(p, &m->mFrom);
        }
        break;
    case 0x048AE2F6:
        if (PlayerInHostInline(p) && m->mSender != (int)p->mId) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
            damage = m->mAmount;
        }
        break;
    case 0xA349664A:
    default:
        if (PlayerInHostInline(p)) {
            fn_800E1BD8(p->mUnk58C, 1, 100, 0, 0);
            HudElemSetPos(0.75f, 0.15f, 0.15f, (Hud*)p, (HudElem*)&p->mUnk1508);
            fn_8005F820(p, &m->mFrom);
        }
        damage = m->mAmount;
        break;
    case 0x0253F063:
        return 0;
    case 0x705D0E3D:
        fn_80163918(0.9f, 0.05f, 0.05f, 0.33f, 800.0f, (Hud*)p, (HudElem*)&p->mUnk1508);
        return 1;
    }
    if (ExtraGetId((ExtraHolder*)&p->mUnk27B0) == 0) {
        ExtraTrailApply((ExtraHolder*)&p->mUnk27B0, (ExtraMsg*)m);
    }
    fn_8005F6EC(p->mId, 0x2DA8293C, &emitter);
    if (fn_800F7C64(emitter, 0x32819B90) != 0 || fn_800FC3B8(0x13) != 0) {
        damage = 0.5f * damage;
        drain = 0.5f * drain;
    }
    if (m->mKind != 0xEA31D667 && m->mKind != 0xB9FC42F5) {
        if (0.0f != damage) {
            damage *= 0.5f;
        }
        if (0.0f != drain) {
            drain *= 0.5f;
        }
    }
    if (ActorAnimState(p->mId, 0x51979712) == 1) {
        int percent = ActorPlayAnim(p->mId, 0x51979712, m->mSender);
        damage *= 0.01f * (float)percent;
        drain *= 0.01f * (float)percent;
    }
    if (p->mUnk1C68 == 0 && (0.0f == p->mUnk263C || m->mKind == 0xEA31D667)) {
        int died = 0;
        p->mUnk26B4 = 0.0f;
        if (p->mUnk2730 > 0.0f) {
            if (PlayerInHostInline(p) == 1) {
                host = p->mHost;
                if (host != 0 && (int)(host->mId >> 24) == 1) {
                    ActorPlayAnim(host->mId, 0xF667D4EF, p->mId);
                    SendC14(p->mHost->mId, p->mId, (int)damage, 0xDE64098E);
                    if (p->mUnk2730 - damage <= 0.0f && m->mKind != 0xA349664A) {
                        if (fn_802A1D04() == 0) {
                            damage = 0.0f;
                            if (p->mUnk2730 > 0.0001f) {
                                p->mUnk2730 = 0.0001f;
                                ActorPlayAnim(p->mHost->mId, 0xDC04E3D5, p->mId);
                            }
                        } else if (((HostObj*)host)->mKind1 != 0) {
                            p->mUnk2730 = 0.0f;
                            GhostNotify(&p->mUnk26E0, 0, 1);
                            p->mUnk1500 = 0.0f;
                            p->mUnk27D0 = 0.0f;
                            p->mFlags |= 0x400;
                            if (((HostObj*)host)->mKind1->mHash == 0xDCC384C1) {
                                PlayerDamageMsg hit;
                                memset(&hit, 0, sizeof(hit));
                                hit.mSender = m->mSender;
                                hit.mAmount = 10000.0f;
                                hit.mFraction = 0.75f;
                                hit.mKind = 0xB9FC42F5;
                                SendMsg(host->mId, 0x407, &hit);
                            }
                        }
                    }
                }
            }
            p->mUnk2730 -= damage;
            if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 2 && fn_802A1D04() == 3) {
                p->mHost->mUnk1500 = p->mUnk1500;
            }
            p->mUnk2730 = ClampFloat(p->mUnk2730, 0.0f, p->mUnk2734);
            if (p->mUnk2730 <= 0.0f) {
                int leave;
                p->mUnk2730 = 0.0f;
                died = 1;
                p->mFlags &= ~2;
                p->mFlags &= ~0x20000000;
                p->mState &= ~0x40000;
                p->mState &= ~8;
                p->mState &= ~0x8000000;
                p->mState |= 0x1000;
                p->mState &= ~0x10000000;
                if (fn_802A1D04() == 0) {
                    float z = p->mUnk610;
                    fn_80075560(p, 30.0f);
                    while (z != p->mUnk610) {
                        z = p->mUnk610;
                        fn_80075560(p, 30.0f);
                    }
                }
                leave = 0;
                fn_8005F6EC(0x4B000000, 0x2D88B734, &leave);
                if (leave != 0) {
                    fn_8013F4B8(p, PlayerActorId(p));
                }
                if (p->mHost != 0) {
                    ActorPlayAnim(p->mId, 0xDC8A96AD, p->mHost->mId);
                }
            }
        }
        if (p->mUnk1500 > 0.0f && p->mUnk2798 == -1) {
            float max;
            p->mUnk1500 -= drain;
            if (fn_802A1D04() == 3) {
                if (p->mUnk2798 != -1) {
                    QueryMsg q;
                    *(int*)&q.result = p->mId;
                    q.hash = 0x0E4043D9;
                    HudMsgDispatch(0, 0x41E, &q, 0);
                    max = sFovTable[*(int*)&q.result];
                } else {
                    max = 6800.0f * (1.0003f * MusicProgress());
                }
            } else if (fn_802A1D04() != 0) {
                QueryMsg q;
                *(int*)&q.result = p->mId;
                q.hash = 0x0E4043D9;
                HudMsgDispatch(0, 0x41E, &q, 0);
                max = sFovTable[*(int*)&q.result];
            } else {
                max = 6800.0f * (1.0003f * MusicProgress());
            }
            p->mUnk1500 = ClampFloat(p->mUnk1500, 0.0f, max);
            if (p->mUnk1500 <= 0.0f) {
                p->mUnk1500 = 0.0f;
                died = 1;
                ActorPlayAnim(p->mId, 0xF975D464, p->mId);
            }
        }
        if (fn_802A1D04() == 3 && PlayerInHostInline(p) && (int)(p->mHost->mId >> 24) == 2 && p->mUnk2730 <= 0.0f) {
            m->mAmount = p->mUnk2734;
            SendMsg(p->mHost->mId, 0x407, m);
            SendC14(0x4B000000, p->mId, p->mHost->mId, 0x7C3F4E3E);
        }
        if (died) {
            m->mAlive = 0;
            if ((m->mKind == 0x0020EE36 || m->mKind == 0x12DD2E2A || m->mKind == 0x8FC151EE) && p->mUnk2798 == -1 &&
                p->mHost != 0) {
                Msg400 state;
                SendMsg(p->mHost->mId, 0x401, &state);
                m->mAmount = state.f10;
                SendMsg(p->mHost->mId, 0x407, m);
                return 1;
            }
            if (p->mUnk2794 != 0) {
                SendC14(0x4B000000, ((Actor*)p->mUnk2794)->mId, p->mId, 0x7C3F4E3E);
                reported = 1;
            } else if (p->mHost != 0 && p->mUnk2798 == -1 && fn_802A1D04() == 3) {
                if ((int)(p->mHost->mId >> 24) == 2) {
                    SendC14(0x4B000000, p->mId, p->mHost->mId, 0x7C3F4E3E);
                    reported = 1;
                }
            } else if (fn_802A1D04() != 3 || PlayerInHostInline(p) || (int)((u32)m->mSender >> 24) == 2 ||
                       (int)((u32)m->mSender >> 24) == 0x13) {
                SendC14(0x4B000000, m->mSender, p->mId, 0x7C3F4E3E);
                reported = 1;
            }
        }
    } else {
        m->mAlive = 1;
    }
    if (fn_802A1D04() == 3 && !reported) {
        m->mAlive = 1;
    }
    return 1;
}

// 0x8005F590
extern "C" void fn_8005F590(PlayerDamageMsg* d, const PlayerDamageMsg* s)
{
    *d = *s;
}

// 0x8005F64C: sends a keyed command with an integer argument
extern "C" int fn_8005F64C(int target, u32 hash, int value)
{
    QueryMsg q;
    q.hash = hash;
    *(int*)&q.result = value;
    q.unk8 = 0;
    return SendMsg(target, 0x41D, &q);
}

// 0x8005F6EC: sends a keyed query and returns its integer reply
extern "C" int fn_8005F6EC(int target, u32 hash, int* out)
{
    QueryMsg q;
    int r;
    q.hash = hash;
    *(int*)&q.result = 0;
    q.unk8 = 0;
    r = SendMsg(target, 0x41E, &q);
    *out = *(int*)&q.result;
    return r;
}

extern "C" int fn_800B26B8(Actor* h);
extern "C" int fn_800B22F8(Actor* h, int a);
extern "C" void fn_800B20B8(Actor* h, int a);

// 0x8005F794
extern "C" int fn_8005F794(void* a, int* data)
{
    if ((int)(((Actor*)a)->mId >> 24) == 0x13) {
        Actor* h = (Actor*)a;
        if (h->mUnk908 == 0x8CD18EE1) {
            int r = fn_800B26B8(h);
            if (r == 4 || fn_800B22F8(h, r) > 1) {
                fn_800B20B8(h, data[2]);
                return 1;
            }
        }
    }
    return 0;
}

struct Hud;
struct HudElem;
void HudElemSetSlot(Hud* hud, HudElem* e, int index);
extern "C" void fn_800E0CB8(IVec3* out, IVec3* in);
void BoneSetMatrix(void* bone, Mtx34* m);

// 0x8005F820: points the player at the side a hit came from
extern "C" void fn_8005F820(Actor* p, IVec3* from)
{
    IVec3 dir;
    IVec3 local;
    fn_800E0CB8(&dir, from);
    fn_8009F44C(&local, (Mtx34*)p, &dir);
    int x = local.x;
    if (x > 0) {
        int y = local.y;
        if (x < __abs(y) && y > 0) {
            HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 2);
        } else if (x < __abs(y) && y < 0) {
            HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 3);
        } else {
            IVec3 aim;
            ActorAim(&aim.x, p, 1);
            aim.x = -aim.x;
            aim.y = -aim.y;
            int dot = (aim.x * dir.x + aim.y * dir.y + aim.z * dir.z) / 4096;
            int half = ((fn_800F9614(p->mCamera) * 4 / 3) << 12) / 90 / 2;
            if (0x1000 - dot > half) {
                HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 0);
            }
        }
    } else if (x <= 0) {
        int y = local.y;
        if (__abs(y) > __abs(x) && y > 0) {
            HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 2);
        } else if (__abs(y) > __abs(x) && y < 0) {
            HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 3);
        } else {
            IVec3 aim;
            ActorAim(&aim.x, p, 1);
            aim.x = -aim.x;
            aim.y = -aim.y;
            int dot = (aim.x * dir.x + aim.y * dir.y + aim.z * dir.z) / 4096;
            int half = ((fn_800F9614(p->mCamera) * 4 / 3) << 12) / 90 / 2;
            if (0x1000 - dot > half) {
                HudElemSetSlot((Hud*)p, (HudElem*)&p->mUnk1508, 1);
            }
        }
    }
}

// Arguments of a placement change.

// 0x8005FAD4: takes over a float placement (position, angles and the anchor)
extern "C" int fn_8005FAD4(PlayerPlaceArgs* args)
{
    Actor* p = args->mPlayer;
    if (args->mPlayer != 0) {
        PlacementToMatrix((Mtx34*)p, args->mPlace);
        MtxGetEuler(&p->mUnk688, (Mtx34*)args->mPlace);
        PlaceF* src = args->mPlace;
        p->mUnk67C.x = src->pos.x;
        p->mUnk67C.y = src->pos.y;
        p->mUnk67C.z = src->pos.z;
        PlaceF place;
        Quat rot;
        place = *args->mPlace;
        BoneSetMatrix(&rot, (Mtx34*)&place);
        PlayerAnchor* anchor = (PlayerAnchor*)p->mBone140C;
        anchor->mPos.x = place.pos.x;
        anchor->mPos.y = place.pos.y;
        anchor->mPos.z = place.pos.z;
        anchor = (PlayerAnchor*)p->mBone140C;
        anchor->mRot.x = rot.x;
        anchor->mRot.y = rot.y;
        anchor->mRot.z = rot.z;
        anchor->mRot.w = rot.w;
        if (!(p->mState & 0x40000)) {
            fn_800758E4(p, p->mUnk604Info, 1, 1.0f);
            p->mUnk610 = p->mUnk614;
            p->mUnk67C.z = p->mUnk610 + p->mUnk64C;
            ((PlayerAnchor*)p->mBone140C)->mPos.z = p->mUnk67C.z;
            ((Placement*)p)->pos.z = p->mUnk67C.z;
        } else {
            p->mUnk610 = ((Placement*)p)->pos.z - p->mUnk64C - p->mUnk63C;
        }
        return 1;
    }
    return 0;
}

// 0x8005FCA4: takes over a fixed-point placement (position, angles and the anchor)
extern "C" int fn_8005FCA4(PlayerPlaceArgs* args)
{
    Actor* p = args->mPlayer;
    if (args->mPlayer != 0) {
        Mtx34 m;
        PlaceF place;
        Quat rot;
        *(Placement*)p = *(Placement*)args->mPlace;
        ActorGetMatrix(&m, p);
        MtxGetEuler(&p->mUnk688, &m);
        p->mUnk718 = p->mUnk688.z;
        Placement* src = (Placement*)args->mPlace;
        p->mUnk67C.x = src->pos.x;
        p->mUnk67C.y = src->pos.y;
        p->mUnk67C.z = src->pos.z;
        ActorGetMatrix((Mtx34*)&place, (Actor*)args->mPlace);
        BoneSetMatrix(&rot, (Mtx34*)&place);
        PlayerAnchor* anchor = (PlayerAnchor*)p->mBone140C;
        anchor->mPos.x = place.pos.x;
        anchor->mPos.y = place.pos.y;
        anchor->mPos.z = place.pos.z;
        anchor = (PlayerAnchor*)p->mBone140C;
        anchor->mRot.x = rot.x;
        anchor->mRot.y = rot.y;
        anchor->mRot.z = rot.z;
        anchor->mRot.w = rot.w;
        if ((p->mState & 0x40000) || (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1)) {
            p->mUnk610 = ((Placement*)p)->pos.z - p->mUnk64C - p->mUnk63C;
        } else {
            int hit = fn_800758E4(p, p->mUnk604Info, 1, 1.0f);
            if (p->mUnk62C == -1 || hit == 1 || hit == 2) {
                p->mUnk610 = ((Placement*)p)->pos.z - p->mUnk64C - p->mUnk63C;
            } else {
                p->mUnk610 = p->mUnk614;
                p->mUnk67C.z = p->mUnk610 + p->mUnk64C;
                ((PlayerAnchor*)p->mBone140C)->mPos.z = p->mUnk67C.z;
                ((Placement*)p)->pos.z = p->mUnk67C.z;
            }
        }
        return 1;
    }
    return 0;
}

// 0x8005FF50: matrix of one of the weapon model's bones (the player's own matrix when the bone is out of range)
extern "C" int fn_8005FF50(PlayerMtxArgs* args)
{
    Placement* bones;
    Actor* p = args->mPlayer;
    if (args->mPlayer != 0) {
        Mtx34 m;
        ActorGetMatrix(&m, p);
        bones = (Placement*)WeaponBoneAnim(p);
        int bone = args->mBone;
        args->mBones = bones;
        if (bone >= 0 && bone < p->mBoneCount120) {
            args->mMtx = bones[bone];
        } else {
            ActorGetMatrix(&m, p);
            args->mMtx = *(Placement*)&m;
        }
        return 1;
    }
    return 0;
}

extern "C" int fn_8002B11C(int model, Box* box, int anim, PlayerQueryArgs* args, float f, int a, int b, int c, int d);

// Camera parameters of the player for the view.
struct PlayerViewArgs {
    Actor* mPlayer;   // 0x00
    u8 mUnk04[0xC];   // 0x04
    float mUnk10;     // 0x10
    float mUnk14;     // 0x14
    float mUnk18;     // 0x18
    float mFov;       // 0x1C
};
// The body model's bone animation at the pose set the host state selects.
static inline int BodyBoneAnim(Actor* p)
{
    int model;
    char* bone;
    int inHost = PlayerInHostInline(p);
    model = p->mModel54;
    if (inHost) {
        bone = p->mBone1408;
    } else {
        bone = p->mBone1404;
    }
    return fn_8003A1F0(model, bone, ModelAnimate(model, 0, 0));
}

// Arguments of the lookup of a model bone by its index in the animation.
struct PlayerJointArgs {
    Actor* mPlayer;   // 0x00
    int mJoint;       // 0x04 (negative: the player itself)
    Placement* mBones;  // 0x08
    char* mMap;       // 0x0C bone map of the animation
    Placement mMtx;   // 0x10
};

// 0x8006018C: placement of the bone joint `mJoint` of the body (`which` 0) or weapon (1) model
extern "C" int fn_8006018C(PlayerJointArgs* args, int which)
{
    Actor* p = args->mPlayer;
    if (args->mPlayer != 0) {
        char* map;
        Placement* bones;
        if (which == 0) {
            map = (char*)ModelAnimate(p->mModel54, 0, 0);
        } else {
            map = (char*)ModelAnimate(p->mModel58, 0, 0);
        }
        if (args->mJoint < 0) {
            args->mMtx = *(Placement*)p;
            args->mBones = 0;
            args->mMap = 0;
        } else if ((u8)map[args->mJoint] != 0xFF) {
            if (which == 0) {
                bones = fn_8003A3F0(p->mModel54, p->mUnk1400, ModelAnimate(p->mModel54, 0, 0));
            } else if (which == 1) {
                bones = fn_8003A3F0(p->mModel58, (int)p->mBone140C, ModelAnimate(p->mModel58, 0, 0));
            }
            args->mBones = bones;
            args->mMtx = bones[(u8)map[args->mJoint]];
            args->mMap = map;
        } else {
            args->mMtx = *(Placement*)p;
            args->mBones = 0;
            args->mMap = 0;
        }
        return 1;
    }
    return 0;
}

// 0x800603D0: matrix of one of the body's bones at its pose (the player's own matrix when out of range)
extern "C" int fn_800603D0(PlayerMtxArgs* args)
{
    Actor* p = args->mPlayer;
    Placement* bones;
    if (args->mPlayer != 0) {
        switch (p->mUnk78) {
        case 0:
            bones = (Placement*)BodyBoneAnim(p);
            break;
        case 1:
            bones = (Placement*)BodyBoneAnim(p);
            break;
        default:
            return 0;
        }
        args->mBones = bones;
        if (args->mBone >= 0 && args->mBone < p->mUnkC8) {
            args->mMtx = bones[args->mBone];
        } else {
            ActorGetMatrix((Mtx34*)&args->mMtx, p);
        }
        return 1;
    }
    return 0;
}

// 0x800605C4: matrix of one of the body's bones (the player's own matrix when the bone is out of range)
extern "C" int fn_800605C4(PlayerMtxArgs* args)
{
    Actor* p = args->mPlayer;
    Placement* m;
    if (p != 0) {
        switch (p->mUnk78) {
        case 0:
            m = fn_8003A3F0(p->mModel54, p->mUnk1400, ModelAnimate(p->mModel54, 0, 0));
            break;
        case 1:
            m = fn_8003A3F0(p->mModel54, p->mUnk1400, ModelAnimate(p->mModel54, 0, 0));
            break;
        default:
            return 0;
        }
        args->mBones = m;
        if (args->mBone >= 0 && args->mBone < p->mUnkC8) {
            args->mMtx = m[args->mBone];
        } else {
            args->mMtx = *(Placement*)p;
        }
        return 1;
    }
    return 0;
}

// 0x80060760
extern "C" int fn_80060760(PlayerViewArgs* v)
{
    Actor* p = v->mPlayer;
    v->mUnk10 = p->mUnk2730;
    v->mUnk14 = p->mUnk2734;
    v->mUnk18 = p->mUnk1500;
    GhostMaxValue(p, &v->mFov);
    return 1;
}

// Hash of `s` continuing from `h` (the seeded form of the upper-case name hash).
static inline u32 StrHash(const char* s, u32 h)
{
    if (s == 0) {
        return 0;
    } else {
        int i;
        for (i = 0; s[i] != 0; i++) {
            h *= 31;
            h += (u8)toupper(s[i]);
        }
        h %= 0xFFFFFFFF;
        return h;
    }
}

// Arguments of a command sent to the player.
struct PlayerCmdArgs {
    Actor* mPlayer;   // 0x00
    int mSender;      // 0x04
    u32 mCmd;         // 0x08
    u32 mReply;       // 0x0C
};

// 0x800608F8: runs the "QUERY" animation of the command, or answers the one command about a teammate
extern "C" int fn_800608F8(PlayerCmdArgs* args)
{
    Actor* p = args->mPlayer;
    if (p->mUnk2730 <= 0.0f) {
        return 0;
    }
    Msg400 m;
    m.actor = p;
    p->mHandler(0x400, &m);
    u32 anim = StrHash("QUERY", args->mCmd);
    if (ActorPlayAnim(fn_800498D0(p), anim, args->mSender)) {
        return 1;
    }
    if (fn_802A1D04() == 3) {
        if (args->mCmd == 0x3CA34BD6) {
            if (p->mHost != 0 && p->mUnk2798 == -1) {
                return 0;
            }
            if (p->mUnk2794 == 0) {
                if (p->mUnk2798 != -1) {
                    if (PlayerTeam(HandleToPlayer(args->mSender)) != PlayerTeam(HandleToPlayer(args->mPlayer->mId))) {
                        args->mReply = 0x1379C466;
                        return 1;
                    }
                } else if (PlayerInHostInline(p)) {
                    args->mReply = 0x7F044060;
                    return 1;
                }
            }
        }
    } else if (args->mCmd == 0x3CA34BD6) {
        if (PlayerInHostInline(p)) {
            args->mReply = 0x7F044060;
            return 1;
        }
    }
    return 0;
}

// 0x80060B7C: draws the player's weapon model at its bone
extern "C" int fn_80060B7C(PlayerQuery* q)
{
    Actor* p = q->mPlayer;
    Box box;
    if (p->mFlags & 0x80) {
        return 0;
    }
    int anim = WeaponBoneAnim(p);
    fn_8016D864(&box, &p->mUnkA0C);
    return fn_8002B11C(p->mModel58, &box, anim, q->mUnk04, q->mUnk04->mUnk0C, q->mUnk08, q->mUnkC, q->mUnk14, q->mUnk18);
}

// Arguments of the weapon-effect draw.
struct PlayerDrawArgs {
    Actor* mPlayer;   // 0x00
    int mUnk04;       // 0x04
    int mUnk08;       // 0x08
    int mUnk0C;       // 0x0C
    int mUnk10;       // 0x10
    int mUnk14;       // 0x14
    u32 mFlags;       // 0x18
    u8 mUnk1C[0x2C - 0x1C];
    int mUnk2C;       // 0x2C
    int mUnk30;       // 0x30
};
extern "C" int fn_8002D4E0(int model, Box* box, Mtx34* m, int anim, int a, int b, int c, int d, int e, u32 flags,
                           int f, int g);

// 0x80060CF0: draws an effect at the player's weapon bone
extern "C" int fn_80060CF0(PlayerDrawArgs* args)
{
    Actor* p = args->mPlayer;
    Box box;
    Mtx34 m;
    if (p->mFlags & 0x80) {
        return 0;
    }
    int anim = WeaponBoneAnim(p);
    fn_8016D864(&box, &p->mUnkA0C);
    ActorGetMatrix(&m, p);
    return fn_8002D4E0(p->mModel58, &box, &m, anim, args->mUnk04, args->mUnk08, args->mUnk0C, args->mUnk10,
                       args->mUnk14, (args->mFlags | 0x20000000) & ~0x10000000, args->mUnk2C, args->mUnk30);
}

// Arguments of a hit test against the player's weapon bones.
struct PlayerHitArgs {
    Actor* mPlayer;   // 0x00
    void* mBounds;    // 0x04
    Actor* mFrame;    // 0x08
};
void ShortBoxToBox(Box* d, const SBox* s);
int ModelBoneHitBox(Box* boxA, Mtx34* mtxA, Box* boxB, Mtx34* mtxB);

// 0x80060E94: whether the box hits one of the weapon bones
extern "C" int fn_80060E94(PlayerHitArgs* args)
{
    Actor* p = args->mPlayer;
    Mtx34 m;
    Box box;
    Box v;
    if (p->mBoneCount120 >= 0xFE) {
        return 0;
    }
    if (p->mFlags & 0x80) {
        return 0;
    }
    if (p->mBoneCount120 > 1) {
        Placement* bones = (Placement*)WeaponBoneAnim(p);
        ActorGetMatrix(&m, args->mFrame);
        fn_8016D864(&box, args->mBounds);
        for (int i = 0; i < p->mBoneCount120; i++) {
            ShortBoxToBox(&v, &p->mBoneBoxes[i]);
            if (ModelBoneHitBox((Box*)&box, (Mtx34*)&m, (Box*)&v, (Mtx34*)&bones[i])) {
                return 1;
            }
        }
        return 0;
    }
    return 1;
}

// Arguments of the test of a ray against the player's weapon model.
struct PlayerRayArgs {
    Actor* mPlayer;    // 0x00
    IBox* mRay;        // 0x04 origin and direction
    u32 mFlags;        // 0x08
    u8 mUnk0C[0x14 - 0x0C];
    int mBone;         // 0x14
    int mUnk18;        // 0x18
    int mModel;        // 0x1C
    Actor* mSource;    // 0x20
    u8 mUnk24[0x30 - 0x24];
    IVec3 mPos;        // 0x30
    IVec3 mNormal;     // 0x3C (4096 = 1)
};

int ModelBoneHitNearest(int org, int dir, int model, int bones, int* bone, Vec3* pos, Vec3* nrm, unsigned int* u);
// 0x18-byte per-bone record of the ray test (only the position is filled here).
struct BoneShape {
    Vec3 mPos;
    Vec3 mUnk0C;
};
extern "C" int fn_800331F8(Vec3* org, Vec3* dir, BoneShape* shape, void* mtx, Vec3* pos, Vec3* nrm, float* t);

// 0x8006106C: traces a ray against the weapon model (its head joint first) and reports the hit
extern "C" int fn_8006106C(PlayerRayArgs* args)
{
    Actor* p = args->mPlayer;
    BoneShape shape;
    Vec3 org;
    Vec3 dir;
    Vec3 pos;
    Vec3 nrm;
    Vec3 hitPos;
    Vec3 hitNrm;
    unsigned int u;
    float t;
    if (p->mFlags & 0x80) {
        return 0;
    }
    if ((args->mFlags & 0x08000000) && (int)((u32)args->mSource->mId >> 24) == 2) {
        if (!PlayerInHostInline(p)) {
            return 0;
        }
        if (fn_802A1D04() == 3) {
            return 0;
        }
        args->mFlags = (args->mFlags | 0x20000000) & ~0x10000000;
    }
    args->mModel = p->mModel58;
    if (args->mFlags & 0x20000000) {
        return 1;
    }
    org.x = args->mRay->min.x;
    org.y = args->mRay->min.y;
    org.z = args->mRay->min.z;
    dir.x = args->mRay->max.x;
    dir.y = args->mRay->max.y;
    dir.z = args->mRay->max.z;
    int anim = WeaponBoneAnim(p);
    int joint = AssetFind(0xF1754BF2, 0x0021C5E0);
    u8* map = (u8*)ModelAnimate(p->mModel58, 0, 0);
    if (map[joint] != 0xFF) {
        ShortBoxToBox((Box*)&shape, &ModelBoneBoxes(p->mModel58)[map[joint]]);
        if (fn_800331F8(&org, &dir, &shape, (char*)anim + map[joint] * 0x30, &hitPos, &hitNrm, &t)) {
            args->mPos.x = hitPos.x;
            args->mPos.y = hitPos.y;
            args->mPos.z = hitPos.z;
            args->mNormal.x = 4096.0f * hitNrm.x;
            args->mNormal.y = 4096.0f * hitNrm.y;
            args->mNormal.z = 4096.0f * hitNrm.z;
            args->mBone = joint;
            return 1;
        }
    }
    if (ModelBoneHitNearest((int)&org, (int)&dir, p->mModel58, anim, &args->mBone, &pos, &nrm, &u)) {
        args->mPos.x = pos.x;
        args->mPos.y = pos.y;
        args->mPos.z = pos.z;
        args->mNormal.x = 4096.0f * nrm.x;
        args->mNormal.y = 4096.0f * nrm.y;
        args->mNormal.z = 4096.0f * nrm.z;
        return 1;
    }
    return 0;
}

// RGBA colour (GXColor; the GX header cannot be included here).
struct ModelColor {
    u8 r, g, b, a;
};

// Render parameters of a model draw (copy of the block in u_8003CC90.cpp).
struct ModelParams {
    int w0;
    float f4, f8, fC;
    int w10, w14, w18, w1C, w20, w24, w28, w2C;
    ModelColor col[2];
    int w38;
};

// One light of a model draw, and the light set (copies of the blocks in u_8003CC90.cpp).
struct ModelLight {
    int type;
    float range;
    float angle;
    int applyAlpha;
    float color[4];
    Vec3 origin;
    Vec3 dir;
    int unk38;
};
struct ModelLights {
    int applyAmbient;
    ModelColor ambient;
    int count;
    int applySpecular;
    ModelColor specular;
    Vec3 specDir;
    ModelLight light[8];
};

extern "C" void fn_8003F15C(u32 model, PlaceF* bones, int count, ModelLights* lights, ModelParams* params,
                            float alpha);
extern "C" float fn_800A1394(float deg);  // sine of an angle in degrees
extern "C" float fn_800A1418(float deg);  // cosine of an angle in degrees
extern "C" float fn_800F95E4(int camera);
extern "C" void fn_800C60C4(int time, int arg);

static inline void VecSet(Vec3* v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

// Takes the root bone's placement as the body's and stands the model upright (shared by the two draws below).
static inline void BodyRootUpright(Actor* p, PlaceF* root)
{
    Mtx34 m;
    Vec3 v;
    p->mUnk1450 = *root;
    VecSet(&v, fn_800A1418(-90.0f), fn_800A1394(-90.0f), 0.0f);
    fn_800A02C0(&m, &v, 0);
    VecSet(&v, -fn_800A1394(-90.0f), fn_800A1418(-90.0f), 0.0f);
    fn_800A02C0(&m, &v, 1);
    VecSet(&v, 0.0f, 0.0f, 1.0f);
    fn_800A02C0(&m, &v, 2);
    fn_8009FC6C((Mtx34*)&p->mUnk1450, &m, (Mtx34*)&p->mUnk1450);
    PlacementToMatrix((Mtx34*)&p->mUnk1420, &p->mUnk1450);
}

// Light set of the two body draws: grey ambient and one light from below.
static inline void BodyDrawSetup(ModelLights& lights, ModelParams& params)
{
    lights.applyAmbient = 1;
    lights.ambient.r = 0x80;
    lights.ambient.g = 0x80;
    lights.ambient.b = 0x80;
    lights.ambient.a = 0xFF;
    lights.count = 1;
    lights.applySpecular = 0;
    lights.light[0].type = 0;
    lights.light[0].applyAlpha = 0;
    lights.light[0].color[0] = 0.5f;
    lights.light[0].color[1] = 0.5f;
    lights.light[0].color[2] = 0.5f;
    lights.light[0].dir.x = 0.0f;
    lights.light[0].dir.y = 0.0f;
    lights.light[0].dir.z = -1.0f;
    lights.light[0].unk38 = -0x20;
    params.w0 = 0x4000;
}

// One level of detail: the model file and the distance it is used from.
struct LodEntry {
    int mId;        // 0x00
    float mRange;   // 0x04
    int mUnk08;     // 0x08
};

// The object that picks a level of detail by the camera's distance.
struct LodObject {
    u8 mUnk00[0x24];
    IVec3 mPos;         // 0x24
    u8 mUnk30[0x4C - 0x30];
    u32 mFlags;         // 0x4C
    u8 mUnk50[0x58 - 0x50];
    int mModel;         // 0x58
    u8 mUnk5C[0x6C - 0x5C];
    LodEntry* mLevels;  // 0x6C
};

extern "C" int fn_800390D8(int model, int id);
int* LevelSlotCurrent();
extern float lbl_804D2704;
extern float lbl_804D2708;

// Body of fn_80064608 below: retail repeats it in fn_800614E0, for level 0 and level 1, with the reply used. The
// function keeps its own copy: through this inline its loop registers swap (retail lod r30, offset r31).
static inline int SelectLod(LodObject* obj, int level)
{
    if (level > 0) {
        return fn_800390D8(obj->mModel, obj->mLevels[level].mId);
    }
    int lod;
    if ((obj->mFlags & 1) && obj->mLevels[0].mId != -1) {
        if (obj->mModel >= 0) {
            return fn_800390D8(obj->mModel, obj->mLevels[0].mId);
        }
    } else {
        PlaceF* cam = (PlaceF*)fn_800C6448();
        IVec3 at;
        at.x = cam->pos.x;
        at.y = cam->pos.y;
        at.z = cam->pos.z;
        float dx = at.x - obj->mPos.x;
        float dy = at.y - obj->mPos.y;
        float dz = at.z - obj->mPos.z;
        float dist = dx * dx + dy * dy + dz * dz;
        for (lod = 10; lod >= 4; lod--) {
            int slot = *LevelSlotCurrent();
            float range = obj->mLevels[lod].mRange;
            if (slot == 2) {
                range *= lbl_804D2704;
            } else if (slot > 2) {
                range *= lbl_804D2708;
            }
            if (dist >= range * range) {
                break;
            }
        }
    }
    return fn_800390D8(obj->mModel, obj->mLevels[lod].mId);
}

// Message 0 (0x3300, 0x7300): draws the player.
struct PlayerDrawMsg {
    Actor* mPlayer;      // 0x00
    int mUnk04[3];       // 0x04
    ModelLights mLights; // 0x10
};

struct Skin;
extern "C" int fn_80158AFC(int id, void* msg);
void CrouchSpawnFx(Actor* a, int kind);
extern "C" void fn_80026B50(void* lights, int mask, int flag);
extern "C" void fn_8009F6E4(IVec3* out, Actor* p);
extern "C" void fn_8003E8DC(int model, IBox* box, Mtx34* m, void* lights);
void DeferAdd(int layer, Vec3* pos, void (*fn)(void*), void* arg);
void HostBehStop(Actor* host);
Skin* SkinBlendTint(Skin* skin, int r, int g, int b, float blend);
extern "C" void fn_800C5E9C(int on);
extern "C" void fn_80062B00(Actor* p);
extern "C" void fn_80062E54(Actor* p);
extern "C" void fn_80063190(Actor* p);
extern "C" void fn_8006228C(Actor* p, int model, int count, PlaceF* bones, PlayerDrawMsg* m, int kind, float alpha);
extern int gCamLetterbox;
extern int lbl_804D26E8;
extern int lbl_804D26EC;
extern float lbl_804D2740;
extern int lbl_804D2744;
extern int lbl_804D2748;
extern ModelParams lbl_803940F8;

// WeaponBoneAnim for the level of detail `model` of the weapon. Retail repeats the block in both cases of fn_800614E0.
static inline PlaceF* LodBoneAnim(Actor* p, int model)
{
    char* bone;
    int anim;
    if (PlayerInHostInline(p)) {
        bone = p->mBone1414;
    } else {
        bone = p->mBone1410;
    }
    if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1 && 0.0f == ((HostObj*)p->mHost)->mKind1->mUnk4C) {
        Mtx34 hm;
        anim = ModelAnimate(p->mModel58, bone, 1);
        AnimApply(p->mUnkD4, bone, anim, ModelBoneCount(p->mModel58));
        ActorGetMatrix(&hm, p->mHost);
        ModelSetMatrix(model, &hm, bone);
        return (PlaceF*)fn_8003A1F0(model, bone, anim);
    }
    return (PlaceF*)fn_8003A1F0(model, bone, ModelAnimate(p->mModel58, 0, 0));
}

// How visible the ghost is to a player inside a host (retail joins the answer into a copy, as an inline's result).
static inline float GhostVisibility(Actor* p)
{
    float a;
    float b;
    float alpha;
    fn_800770F8(p, &a, &b, 0);
    alpha = a > b ? a : b;
    if (p->mUnk26B4 < 500.0f || 0.0f != alpha) {
        alpha = ClampFloat(MaxFloat((500.0f - p->mUnk26B4) / 500.0f, alpha), 0.0f, 1.0f) *
                (0.75f - 0.25f * fn_800A1418(360.0f * (p->mUnk26BC / 1500.0f)));
    } else {
        p->mUnk26BC = 750.0f;
    }
    return alpha;
}

// 0x800614E0: draws the player: the ghost for the other views, the host's body for its own
extern "C" int fn_800614E0(PlayerDrawMsg* m, int lod, int b)
{
    Actor* p = m->mPlayer;
    int hostBody = -1;
    int visible = 0;
    int i;
    CameraQuery q;
    if (lod == 0 && b == 0) {
        if (fn_80158AFC(PlayerActorId(p), m) != 0) {
            return 1;
        }
    }
    if ((p->mFlags4C & 1) && lod != 0) {
        return 1;
    }
    q.mMask = 0x40;
    SendMsg(p->mCamera, 0x1C01, &q);
    int own = q.mView;
    int view = fn_800C64E4();
    if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 2) {
        hostBody = p->mHost->mBody;
    }
    if (fn_802A1D04() == 3 && p->mUnk2798 == -1 && p->mHost != 0 && p->mUnk2730 > 0.0f) {
        CrouchSpawnFx(p, 3);
    }
    if (p->mUnk2738 == 1) {
        for (i = 0; i < 42; i++) {
            if (p->mUnk1358[i] != -1) {
                SendMsg(p->mUnk1358[i], 0, m);
            }
        }
    }
    if ((p->mBody != fn_800C5E6C() && hostBody != fn_800C5E6C()) || own != view) {
        visible = 1;
    }
    if (gCamLetterbox != 0 && p->mBody + 1 == fn_800C5E6C()) {
        visible = 0;
    }
    if (visible) {
        int model;
        PlaceF* bones;
        if (lod == 0) {
            model = SelectLod((LodObject*)p, 0);
        } else {
            model = SelectLod((LodObject*)p, 1);
        }
        if (model < 0) {
            return 1;
        }
        Actor* viewer = GetPlayer();
        int viewerIsGhost = !PlayerInHostInline(viewer);
        int isGhost = !PlayerInHostInline(p);
        if (viewer == 0) {
            return 1;
        }
        if (!(p->mFlags & 0x100)) {
            if (isGhost) {
                if (!viewerIsGhost) {
                    fn_80026B50(&m->mLights, 0x80, 1);
                    if (m->mLights.count == 0) {
                        if (fn_802A1D04() != 3) {
                            return 1;
                        }
                    } else {
                        m->mLights.ambient.r = 0;
                        m->mLights.ambient.g = 0;
                        m->mLights.ambient.b = 0;
                        m->mLights.ambient.a = 0;
                        m->mLights.applyAmbient = 1;
                    }
                } else {
                    m->mLights.ambient.r = 0xFF;
                    m->mLights.ambient.g = 0xFF;
                    m->mLights.ambient.b = 0xFF;
                    m->mLights.ambient.a = 0xFF;
                    m->mLights.applyAmbient = 1;
                }
            }
            switch (p->mUnk78) {
            case 0:
                bones = LodBoneAnim(p, model);
                break;
            case 1:
                bones = LodBoneAnim(p, model);
                break;
            default:
                return 0;
            }
            IVec3 at;
            Vec3 pos;
            fn_8009F6E4(&at, p);
            VecSet(&pos, at.x, at.y, at.z);
            Mtx34StoreTranslation((Mtx34*)bones, &pos);
            if (lod == 0) {
                if (fn_802A1D04() == 3) {
                    float alpha = 1.0f;
                    if (!viewerIsGhost) {
                        alpha = GhostVisibility(p);
                    }
                    fn_8006228C(p, model, p->mBoneCount120, bones, m, 0, alpha);
                } else if (p->mUnk960 != 0) {
                    fn_8006228C(p, model, p->mBoneCount120, bones, m, 0, p->mUnk970);
                } else if (p->mFlags254 & 2) {
                    fn_8006228C(p, model, p->mBoneCount120, bones, m, 1, p->mUnk20C);
                } else {
                    fn_8006228C(p, model, p->mBoneCount120, bones, m, 1, 1.0f);
                }
            }
            if (!isGhost) {
                Mtx34 mtx;
                ActorGetMatrix(&mtx, p);
                mtx.m[2][3] += p->mUnkA0C.min.z;
                fn_8003E8DC(model, &p->mUnkA0C, &mtx, &m->mLights);
            }
            if (fn_802A1D04() == 3) {
                if (p->mUnk2798 != -1) {
                    fn_80063190(p);
                } else if (p->mHost == 0) {
                    fn_80063190(p);
                }
            } else {
                fn_80063190(p);
            }
        }
    } else {
        Actor* by = (Actor*)p->mUnk2794;
        if (by != 0) {
            switch ((int)(by->mId >> 24)) {
            case 0x13:
                break;
            case 2: {
                int body = by->mBody;
                by->mBody = p->mBody;
                m->mPlayer = by;
                by->mHandler(0, m);
                by->mBody = body;
                m->mPlayer = p;
                break;
            }
            default:
                return 0;
            }
        }
        if (!(p->mFlags & 0x100)) {
            PlaceF* bones;
            if ((int)p->mUnk5F0 != -1) {
                SendC14(p->mUnk5F0, p->mId, 0, 0xF6C28C61);
            }
            if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1 &&
                ((HostObj*)p->mHost)->mKind1->mHash == 0x90663AD4) {
                DeferAdd(4, &p->mUnk67C, (void (*)(void*))fn_80062E54, p);
                return 1;
            }
            if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 0x13 && ((HostObj*)p->mHost)->mKind19 != 0 &&
                ((HostObj*)p->mHost)->mKind19->mHash == 0x80F3B697) {
                DeferAdd(4, &p->mUnk67C, (void (*)(void*))fn_80062B00, p);
                return 1;
            }
            if (!(p->mState & 0x1000000) && lod == 0 && PlayerInHostInline(p)) {
                switch (p->mUnk78) {
                case 0:
                    bones = (PlaceF*)BodyBoneAnim(p);
                    break;
                case 1: {
                    // BodyRootUpright written out: retail gives its matrix the first stack slot, before the weapon's
                    Mtx34 upright;
                    Vec3 v;
                    PlaceF* root = (PlaceF*)BodyBoneAnim(p);
                    bones = root;
                    p->mUnk1450 = *root;
                    VecSet(&v, fn_800A1418(-90.0f), fn_800A1394(-90.0f), 0.0f);
                    fn_800A02C0(&upright, &v, 0);
                    VecSet(&v, -fn_800A1394(-90.0f), fn_800A1418(-90.0f), 0.0f);
                    fn_800A02C0(&upright, &v, 1);
                    VecSet(&v, 0.0f, 0.0f, 1.0f);
                    fn_800A02C0(&upright, &v, 2);
                    fn_8009FC6C((Mtx34*)&p->mUnk1450, &upright, (Mtx34*)&p->mUnk1450);
                    PlacementToMatrix((Mtx34*)&p->mUnk1420, &p->mUnk1450);
                    break;
                }
                default:
                    return 0;
                }
                if (p->mMode != 0xC && (p->mFlags & 0x02000000)) {
                    fn_800C60C4(500000, 1);
                }
                fn_8006228C(p, p->mModel54, p->mUnkC8, bones, m, 0, 1.0f);
            }
        }
    }
    if (HostIsActive(p) != 0) {
        HostBehStop(p);
    }
    return 1;
}

// The coloured glow of a host with one of four effects: its strength follows the phase at 0x2690. Retail repeats the
// block for each effect.
static inline void SetGlow(Actor* p, int kind, int r, int g, int b)
{
    float t = ClampFloat(__fabsf(p->mUnk2690) / lbl_804D2740, 0.0f, 1.0f);
    int size = lbl_804D26EC;
    if (kind == 1) {
        size = lbl_804D26E8;
    }
    lbl_803940F8.f8 = size;
    lbl_803940F8.w10 = r;
    lbl_803940F8.w14 = g;
    lbl_803940F8.w18 = b;
    lbl_803940F8.w1C = (int)((float)lbl_804D2744 * t + (float)lbl_804D2748 * (1.0f - t));
}

// 0x8006228C: draws one of the player's models at its bones (`kind` 1: the weapon), in the team's colour and with the
// tint or glow of its state
extern "C" void fn_8006228C(Actor* p, int model, int count, PlaceF* bones, PlayerDrawMsg* m, int kind, float alpha)
{
    if (!PlayerInHostInline(p)) {
        ModelLights* lights = &m->mLights;
        if (lbl_804D43F0 != 0 && fn_802A1D04() == 3) {
            m->mLights.ambient.r = 0xFF;
            m->mLights.ambient.g = 0xFF;
            m->mLights.ambient.b = 0xFF;
            m->mLights.ambient.a = 0xFF;
            m->mLights.applyAmbient = 1;
            float time = p->mUnk26B4;
            if (time < 300.0f) {
                m->mLights.ambient.r = 0xFF;
                m->mLights.ambient.g = 0;
                m->mLights.ambient.b = 0;
                m->mLights.ambient.a = 0xFF;
                lights = (ModelLights*)SkinBlendTint((Skin*)lights, 0xFF, 0, 0, time / 300.0f);
            } else if (time < 367.0f) {
                m->mLights.ambient.r = 0xFF;
                m->mLights.ambient.g = 0;
                m->mLights.ambient.b = 0;
                m->mLights.ambient.a = 0xFF;
                lights = (ModelLights*)SkinBlendTint((Skin*)lights, 0xFF, 0xFF, 0xFF, (time - 300.0f) / 67.0f);
            }
        }
        fn_8003F15C(model, bones, ModelBoneCount(model), lights, 0, alpha);
    } else if (lbl_804D43F0 != 0) {
        int hidden;
        QueryInt(0x4B000000, 0x896F8C7F, &hidden);
        int viewerIsGhost = !PlayerInHostInline((Actor*)ActorGet(fn_800C5E6C()));
        if (hidden && viewerIsGhost) {
            hidden = 0;
        }
        if (hidden) {
            ItemColorApply(p->mModel58, p->mModel54, -1);
        } else {
            ItemColorApply(p->mModel58, p->mModel54, PlayerTeam(p->mUnk14A4));
        }
        p->mUnk2690 = p->mUnk2690 < lbl_804D2740 ? 1.0f + p->mUnk2690 : -lbl_804D2740;
        if (fn_802A1D04() == 2) {
            int effects;
            QueryInt(p->mId, 0x2DA8293C, &effects);
            if (fn_800F7C64(effects, 0x32819B90) != 0) {
                SetGlow(p, kind, 0xFF, 0x6A, 0x22);
                fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, &lbl_803940F8, 1.0f);
            } else if (fn_800F7C64(effects, 0x20A5AA68) != 0) {
                SetGlow(p, kind, 0x80, 0, 0x80);
                fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, &lbl_803940F8, 1.0f);
            } else if (fn_800F7C64(effects, 0x8B267329) != 0) {
                SetGlow(p, kind, 0, 0xFF, 0x40);
                fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, &lbl_803940F8, 1.0f);
            } else if (fn_800F7C64(effects, 0x3BFF94C2) != 0) {
                SetGlow(p, kind, 0xFF, 0xFF, 0);
                fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, &lbl_803940F8, 1.0f);
            } else {
                float fade = 1.0f;
                if ((float)p->mUnk974 > 1500.0f) {
                    fade -= ((float)p->mUnk974 - 1500.0f) / 2000.0f;
                }
                fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, 0, fade);
            }
        } else {
            float fade = 1.0f;
            if (fn_802A1D04() == 1 && (float)p->mUnk974 > 1500.0f) {
                fade = 1.0f - ((float)p->mUnk974 - 1500.0f) / 2000.0f;
            }
            fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, 0, fade);
        }
    } else {
        fn_8003F15C(model, bones, ModelBoneCount(model), &m->mLights, 0, 1.0f);
    }
    fn_800C5E9C(1);
}

// 0x80062B00: draws the body model with the host's integer field of view
extern "C" void fn_80062B00(Actor* p)
{
    PlaceF* anim;
    switch (p->mUnk78) {
    case 0:
        anim = (PlaceF*)BodyBoneAnim(p);
        break;
    case 1:
        anim = (PlaceF*)BodyBoneAnim(p);
        BodyRootUpright(p, anim);
        break;
    default:
        return;
    }
    ModelLights lights;
    ModelParams params;
    BodyDrawSetup(lights, params);
    Actor* host = p->mHost;
    float fov = fn_800F95E4(p->mCamera);
    CameraSetFov(p->mCamera, (float)((HostObj*)host)->mKind19->mFov);
    fn_800C60C4(500000, 1);
    fn_8003F15C(p->mModel54, anim, p->mUnkC8, &lights, &params, 1.0f);
    CameraSetFov(p->mCamera, fov);
    fn_800C60C4(500000, 1);
}

// 0x80062E54: draws the body model with the host's field of view
extern "C" void fn_80062E54(Actor* p)
{
    PlaceF* anim;
    switch (p->mUnk78) {
    case 0:
        anim = (PlaceF*)BodyBoneAnim(p);
        break;
    case 1:
        anim = (PlaceF*)BodyBoneAnim(p);
        BodyRootUpright(p, anim);
        break;
    default:
        return;
    }
    ModelLights lights;
    ModelParams params;
    BodyDrawSetup(lights, params);
    Actor* host = p->mHost;
    float fov = fn_800F95E4(p->mCamera);
    CameraSetFov(p->mCamera, ((HostObj*)host)->mKind1->mFov);
    fn_800C60C4(500000, 1);
    fn_8003F15C(p->mModel54, anim, p->mUnkC8, &lights, &params, 1.0f);
    CameraSetFov(p->mCamera, fov);
    fn_800C60C4(500000, 1);
}

int fn_800C5E6C(void);
extern "C" float* fn_800FD424(int team);  // colour of a team
extern "C" int fn_801409EC(int index);
void ItemColorDrawQuadRange(int tex, int pos, int width, int height, float* color);
void StatRank(int stat, int index, int* leader, int count, int arg);
extern int gCamLetterbox;
extern const float lbl_804D6418;

// 0x80063190: draws the marker over the player for every other view that may see it
extern "C" void fn_80063190(Actor* p)
{
    Vec3 pos;
    int leader;
    if (lbl_804D43F0) {
        int view = fn_800C5E6C();
        int effects;
        int hidden;
        QueryInt(p->mId, 0x2DA8293C, &effects);
        QueryInt(0x4B000000, 0x896F8C7F, &hidden);
        int inHost = PlayerInHostInline(p);
        for (int i = 0; i < lbl_804D43E4; i++) {
            int found = 0;
            if (gCamLetterbox == 0 && view != lbl_804D43E0[i].mBody) {
                continue;
            }
            if (PlayerInHostInline(&lbl_804D43E0[i]) && !inHost && fn_802A1D04() != 3) {
                continue;
            }
            int who = p->mUnk14A4;
            float* color = fn_800FD424(PlayerTeam(who));
            float* extra;
            pos.x = ((Placement*)p)->pos.x;
            pos.y = ((Placement*)p)->pos.y;
            pos.z = ((Placement*)p)->pos.z;
            pos.z += lbl_804D6418;
            if (!hidden || !inHost) {
                ItemColorDrawQuadRange(fn_801409EC(1), (int)&pos, 0x60, 0x60, color);
            }
            int ranked;
            QueryInt(0x4B000000, 0xBDEDC248, &ranked);
            if (ranked) {
                StatRank(0xE2D6A9C0, 0, &leader, 1, 1);
                if (StatGet(0xE2D6A9C0, 0, who) == StatGet(0xE2D6A9C0, 0, leader)) {
                    ItemColorDrawQuadRange(fn_801409EC(2), (int)&pos, 0xC0, 0xC0, color);
                }
            }
            for (int j = 0; j < 8; j++) {
                if (fn_800F7C64(effects, lbl_803940B0[j])) {
                    found = 1;
                    extra = fn_800FD424(j);
                }
            }
            if (found) {
                ItemColorDrawQuadRange(fn_801409EC(3), (int)&pos, 0xC0, 0xC0, extra);
            }
        }
    }
}

// Arguments of the filter on the player's interaction requests (copied out when allowed).

int OwnerIsFollowing(void* owner);
extern "C" int fn_80116E08(void* owner);

// Messages 0x405 (enters the zone), 0x422 (stays) and 0x406 (leaves) to an object near a player.
struct PlayerZoneMsg {
    Actor* mObj;      // 0x00
    Actor* mPlayer;   // 0x04
    int mPlayerId;    // 0x08
};
struct PlayerZoneEnterMsg {
    Actor* mObj;      // 0x00
    Actor* mPlayer;   // 0x04
    int mPlayerId;    // 0x08
    int mDistSq;      // 0x0C
    int mTaken;       // 0x10 reply: 0 = drop it from the zone
};
// Message 0x6705: the effect emitter of an object.
struct EmitterMsg {
    Actor* mObj;      // 0x00
    int mEmitter;     // 0x04 reply
};
int ModelBoneHitCapsule(Box* box, Mtx34* mtx, float radius, Vec3* center);
int ZoneUnlinkNode(ZoneList* list, unsigned long node);
extern int lbl_804D2720;
extern float lbl_804D2724;
extern float lbl_804D2728;

// 0x8006353C: zone callback of the player: an object came into reach (`kind` 0), stays there (1) or left (2). While it
// stays, an object that can be possessed becomes the target and the ghost gets the screen tint. `distSq` is not in the
// callback's shared type; retail reads it from f1.
extern "C" int fn_8006353C(int kind, Actor* obj, Actor* p, float distSq)
{
    Msg400 state;
    state.actor = obj;
    obj->mHandler(0x400, &state);
    switch (kind) {
    case 1: {
        PlayerZoneMsg stay;
        stay.mPlayer = p;
        stay.mPlayerId = PlayerActorId(p);
        stay.mObj = obj;
        obj->mHandler(0x422, &stay);
        if ((int)((u32)state.ownerId >> 24) == 0x13 || (int)((u32)state.ownerId >> 24) == 2) {
            Msg400 owner;
            owner.actor = 0;
            SendMsg(state.ownerId, 0x400, &owner);
            if (owner.actor == state.actor) {
                Mtx34 mtx;
                Box box;
                Vec3 pos;
                int near = 0;
                float dx = ((Placement*)obj)->pos.x - ((Placement*)p)->pos.x;
                float dy = ((Placement*)obj)->pos.y - ((Placement*)p)->pos.y;
                float dz = ((Placement*)obj)->pos.z - ((Placement*)p)->pos.z;
                float dist = dx * dx + dy * dy + dz * dz;
                ActorGetMatrix(&mtx, obj);
                fn_8016D864(&box, ((HostObj*)obj)->mUnk40);
                pos.x = ((Placement*)p)->pos.x;
                pos.y = ((Placement*)p)->pos.y;
                pos.z = ((Placement*)p)->pos.z;
                if ((int)((u32)state.ownerId >> 24) == 0x13) {
                    if (state.actor->mUnk5F0 != 0 && ExtraGetId((ExtraHolder*)state.actor->mUnk5F0) != 0) {
                        if (dist < 147456.0f) {
                            near = 1;
                        } else {
                            near = 0;
                        }
                    } else {
                        near = 1;
                    }
                }
                if (ModelBoneHitCapsule((Box*)&box, (Mtx34*)&mtx, 100.0f, (Vec3*)&pos) != 0 && (state.state == 1 || near)) {
                    if (Fn800816B0() == -1) {
                        if (p->mUnk1278 == 0 || p->mUnk1278 != obj) {
                            p->mUnk1278 = obj;
                        }
                        p->mUnk14C8 = 1.0f;
                        if (p->mFontA == -1 && !PlayerInHostInline(p)) {
                            CameraQuery q;
                            q.mMask = 0x40;
                            SendMsg(p->mCamera, 0x1C01, &q);
                            int view = q.mView;
                            if (view == fn_800C64FC(p->mBody) && p->mUnk273C == 0) {
                                p->mFontA = fn_8007EF48(p->mBody, 1, "Tint Loop", 0, 0, 0xFF, 0xFF, 0xFF, 0, 0);
                                if (lbl_804D43F0 == 0) {
                                    p->mFontB = fn_8007EF48(p->mBody, 1, "Focus Loop", 0, 0, 0, 0, 0, 0, 0);
                                } else {
                                    p->mFontB = -1;
                                }
                            }
                        }
                    }
                } else if (p->mUnk1278 == obj) {
                    p->mUnk14C8 = 0.0f;
                    p->mUnk1278 = 0;
                }
            }
        }
        if ((int)((u32)state.ownerId >> 24) == 1) {
            HostObj* host = (HostObj*)state.actor;
            if ((host->mKind88 != 0 && *host->mKind88 == 0xC8BF92F2) ||
                (host->mKind1 != 0 && host->mKind1->mUnk00 == 0xCFEC1D72)) {
                Mtx34 mtx;
                Box box;
                Vec3 pos;
                ActorGetMatrix(&mtx, (Actor*)host);
                fn_8016D864(&box, &host->mUnk50);
                pos.x = ((Placement*)p)->pos.x;
                pos.y = ((Placement*)p)->pos.y;
                pos.z = ((Placement*)p)->pos.z;
                if (ModelBoneHitCapsule((Box*)&box, (Mtx34*)&mtx, 1500.0f, (Vec3*)&pos) != 0) {
                    if (p->mUnk1278 == 0 || p->mUnk1278 != obj) {
                        p->mUnk1278 = obj;
                    }
                    p->mUnk14C8 = 1.0f;
                    if (p->mFontA == -1 && !PlayerInHostInline(p)) {
                        CameraQuery q;
                        q.mMask = 0x40;
                        SendMsg(p->mCamera, 0x1C01, &q);
                        int view = q.mView;
                        if (view == fn_800C64FC(p->mBody) && p->mUnk273C == 0) {
                            p->mFontA = fn_8007EF48(p->mBody, 1, "Tint Loop", 0, 0, 0xFF, 0xFF, 0xFF, 0, 0);
                            p->mFontB = fn_8007EF48(p->mBody, 1, "Focus Loop", 0, 0, 0, 0, 0, 0, 0);
                            p->mUnk14B8 = FxStart(FxFind("Whisper"), 0, 0);
                            ActorPlayAnim(p->mUnk1278->mId, 0xE1480D7D, p->mId);
                        }
                    }
                } else if (p->mUnk1278 == obj) {
                    p->mUnk14C8 = 0.0f;
                    p->mUnk1278 = 0;
                }
            }
        }
        break;
    }
    case 0: {
        PlayerZoneEnterMsg enter;
        enter.mPlayer = p;
        enter.mPlayerId = PlayerActorId(p);
        enter.mObj = obj;
        enter.mDistSq = (int)distSq;
        enter.mTaken = 1;
        obj->mHandler(0x405, &enter);
        if (enter.mTaken == 0) {
            ZoneUnlinkNode((ZoneList*)p->mUnkA3C, (unsigned long)obj);
        }
        break;
    }
    case 2: {
        PlayerZoneMsg leave;
        leave.mPlayer = p;
        leave.mPlayerId = PlayerActorId(p);
        leave.mObj = obj;
        if (obj == p->mUnk1278) {
            p->mUnk1278 = 0;
            p->mUnk14C8 = 0.0f;
        }
        obj->mHandler(0x406, &leave);
        break;
    }
    }
    if (((int)((u32)state.ownerId >> 24) == 2 || (int)((u32)state.ownerId >> 24) == 0x13) && (state.flags & 1) &&
        PlayerInHostInline(p)) {
        EmitterMsg emitter;
        emitter.mObj = obj;
        obj->mHandler(0x6705, &emitter);
        if (fn_800F7C64(emitter.mEmitter, 0x1F5A5ED3) > 0 || fn_800FC3B8(0x11) != 0) {
            float dist = FastSqrtC(distSq);
            if (dist <= lbl_804D2724) {
                int power = (int)(lbl_804D2728 * (1.0f - dist / lbl_804D2724));
                fn_800E1BD8(p->mUnk58C, 2, lbl_804D2720, power, power);
            }
        }
    }
    return 1;
}

// 0x80063DA0: passes an interaction request on unless the player may not take it from this sender
extern "C" int fn_80063DA0(PlayerUseArgs* args, PlayerUseArgs* out)
{
    Actor* p = args->mPlayer;
    if (p != 0) {
        Msg400 m;
        m.actor = p;
        p->mHandler(0x400, &m);
        if ((int)((u32)m.ownerId >> 24) == 0x13) {
            Actor* obj = m.actor;
            int held;
            QueryInt(args->mSender->mId, 0x1C1A4CC9, &held);
            if (held == m.ownerId) {
                return 0;
            }
            int held2;
            QueryInt(m.ownerId, 0x1C1A4CC9, &held2);
            if (held2 == (int)args->mSender->mId) {
                return 0;
            }
            if (lbl_804D43F0 && fn_802A1D04() != 3 && obj && OwnerIsFollowing(obj) && !fn_80116E08(obj)) {
                return 0;
            }
        } else if ((int)((u32)m.ownerId >> 24) == 2) {
            Actor* obj = m.actor;
            if (lbl_804D43F0 && fn_802A1D04() != 3 && obj) {
                if (!PlayerInHostInline(obj)) {
                    return 0;
                }
            }
        }
    }
    *out = *args;
    return 1;
}

// Message 0x411 with only the joint filled in.
struct PlayerAttachMsg {
    int mUnk00;  // 0x00
    int mJoint;  // 0x04
    int mUnk08[2];
};

float ViewBezierSweepLen(int* path);
void TimerAdd(int id, float (*func)(void* user), void* user, float delay);
extern "C" float fn_80064418(Actor* p);
extern float lbl_804D2804;
extern float lbl_804D2808;
extern float lbl_804D280C;
extern float lbl_804D2814;
extern const float lbl_804D63D0;

// 0x80064038: starts the flight from the zone's linked actor: builds the curve and times its end
extern "C" int fn_80064038(Actor* p)
{
    Actor* target = ZoneGetLinked(p);
    if (target != 0) {
        Placement place = *(Placement*)target;
        PlayerAttachMsg msg;
        PlaceF m;
        PlaceF bone;
        PlayerAnchor from;
        PlayerAnchor to;
        Vec3 euler;
        Vec3 dir;
        Vec3 tangent;
        Vec3 delta;
        msg.mJoint = AssetFind(0xF1754BF2, 0x91F39A65);
        SendMsg(target->mId, 0x411, &msg);
        ActorGetMatrix((Mtx34*)&m, (Actor*)&place);
        fn_800A025C(&dir, &m, 2);
        float length = fn_800E1020(&p->mUnk1480);
        dir.x *= length;
        dir.y *= length;
        dir.z *= length;
        m.pos.x += dir.x;
        m.pos.y += dir.y;
        m.pos.z += dir.z;
        MtxGetEuler(&euler, (Mtx34*)&m);
        MtxSetEuler((Mtx34*)&m, &euler);
        BoneSetMatrix(&to, (Mtx34*)&m);
        to.mPos = m.pos;
        euler.x = p->mUnk1F0.x;
        euler.z = p->mUnk688.z;
        euler.y = 0.0f;
        MtxSetEuler((Mtx34*)&m, &euler);
        BoneSetMatrix(&from, (Mtx34*)&m);
        from.mPos = p->mUnk67C;
        p->mUnk1BA0 = target;
        p->mUnk1BA4 = p->mUnk1D9C;
        p->mUnk260 = 0.0f;
        p->mFlags |= 0x04000000 | 2;
        p->mUnk1C5C = 0;
        p->mUnk1C60 = 0;
        delta.x = to.mPos.x - from.mPos.x;
        delta.y = to.mPos.y - from.mPos.y;
        delta.z = to.mPos.z - from.mPos.z;
        float dist = fn_800E1020(&delta);
        p->mUnk1C1C[0] = from.mPos;
        p->mUnk1C1C[3] = to.mPos;
        BoneGetMatrix((Mtx34*)&bone, &from);
        fn_800A025C(&tangent, &bone, 1);
        float scale = dist * lbl_804D2808;
        tangent.x *= scale;
        tangent.y *= scale;
        tangent.z *= scale;
        p->mUnk1C1C[1].x = tangent.x + from.mPos.x;
        p->mUnk1C1C[1].y = tangent.y + from.mPos.y;
        p->mUnk1C1C[1].z = tangent.z + from.mPos.z;
        BoneGetMatrix((Mtx34*)&bone, &to);
        fn_800A025C(&tangent, &bone, 1);
        scale = -(dist * lbl_804D280C);
        tangent.x *= scale;
        tangent.y *= scale;
        tangent.z *= scale;
        p->mUnk1C1C[2].x = tangent.x + to.mPos.x;
        p->mUnk1C1C[2].y = tangent.y + to.mPos.y;
        p->mUnk1C1C[2].z = tangent.z + to.mPos.z;
        p->mUnk1C4C = p->mUnk1C1C;
        p->mUnk1C50 = 4;
        p->mUnk1BB4 = 0.0f;
        float area = lbl_804D63D0 * lbl_804D2804 * ViewBezierSweepLen((int*)&p->mUnk1C4C);
        float root = 0.0f;
        if (area > 0.0f) {
            root = __fres((float)__frsqrte(area));  // stand-in for FastSqrt (vecnorm.h)
        }
        TimerAdd(0, (float (*)(void*))fn_80064418, p, root / lbl_804D2804 - lbl_804D2814);
        return 1;
    }
    return 0;
}

// 0x80064418
extern "C" float fn_80064418(Actor* p)
{
    PlayerMsg409 m;
    m.mTarget = p->mUnk1BA0;
    m.mArg = p->mUnk1BA4;
    m.mFrom = p;
    m.mFromId = fn_800498D0(p);
    m.mId = m.mFromId;
    m.mUnk14 = 0;
    ((int (*)(int, void*))*(int*)((u8*)m.mTarget + 0x30))(0x409, &m);
    return 0.0f;
}

// 0x800644B4: attaches a model to one of the player's bones (0: body, 1: weapon)
extern "C" void fn_800644B4(Actor* p, int which, int model, int alt)
{
    char* bone;
    int anim;
    if (which == 0) {
        if (alt) {
            bone = p->mBone1408;
        } else {
            bone = p->mBone1404;
        }
        anim = ModelAnimate(p->mModel54, 0, 0);
        fn_8003A1F0(model, bone, anim);
    } else if (which == 1) {
        bone = alt ? p->mBone1414 : p->mBone1410;
        if (p->mHost != 0 && (int)(p->mHost->mId >> 24) == 1 && ((HostObj*)p->mHost)->mKind1->mUnk4C == 0.0f) {
            Mtx34 m;
            anim = ModelAnimate(p->mModel58, bone, 1);
            AnimApply(p->mUnkD4, bone, anim, ModelBoneCount(p->mModel58));
            ActorGetMatrix(&m, p->mHost);
            ModelSetMatrix(model, &m, bone);
            fn_8003A1F0(model, bone, anim);
        } else {
            fn_8003A1F0(model, bone, ModelAnimate(p->mModel58, 0, 0));
        }
    }
}

// 0x80064608: selects the model's level of detail (`level` when positive, else by distance to the camera)
extern "C" void fn_80064608(LodObject* obj, int level)
{
    if (level > 0) {
        fn_800390D8(obj->mModel, obj->mLevels[level].mId);
        return;
    }
    int lod;
    if ((obj->mFlags & 1) && obj->mLevels[0].mId != -1) {
        if (obj->mModel >= 0) {
            fn_800390D8(obj->mModel, obj->mLevels[0].mId);
            return;
        }
    } else {
        PlaceF* cam = (PlaceF*)fn_800C6448();
        IVec3 at;
        at.x = cam->pos.x;
        at.y = cam->pos.y;
        at.z = cam->pos.z;
        float dx = at.x - obj->mPos.x;
        float dy = at.y - obj->mPos.y;
        float dz = at.z - obj->mPos.z;
        float dist = dx * dx + dy * dy + dz * dz;
        for (lod = 10; lod >= 4; lod--) {
            int slot = *LevelSlotCurrent();
            float range = obj->mLevels[lod].mRange;
            if (slot == 2) {
                range *= lbl_804D2704;
            } else if (slot > 2) {
                range *= lbl_804D2708;
            }
            if (dist >= range * range) {
                break;
            }
        }
    }
    fn_800390D8(obj->mModel, obj->mLevels[lod].mId);
}

extern "C" int fn_80153B9C(int id);

// 0x800647AC: moves the cursor (0x1CE8) towards its goal, slower over a target, and colours it: red over an enemy that
// can be hit, blue over a friend or something usable, else green
extern "C" void fn_800647AC(Actor* p, float dt)
{
    if (p->mUnk334 != 0) {
        p->mUnk1CF4 = 0.2f * (p->mUnk390 - p->mUnk594);
        p->mUnk1CF4 = 0.5f + p->mUnk1CF4;
        p->mUnk1CF8 = 0.2f * p->mUnk394;
        if (p->mFlags254 & 1) {
            p->mUnk1CF8 = -p->mUnk1CF8;
        }
        p->mUnk1CF8 = 0.5f - p->mUnk1CF8;
        p->mUnk1CE4[0] = 0x80;
        p->mUnk1CE4[1] = 0x80;
        p->mUnk1CE4[2] = 0x80;
    } else if (p->mUnk588 != 7 && p->mUnk588 != 9) {
        p->mUnk1CF4 = 0.5f;
        p->mUnk1CF8 = 0.5f;
    } else {
        p->mUnk1CF4 = 0.5f;
        p->mUnk1CF8 = 0.5f;
    }
    if (p->mUnk1CE8 != p->mUnk1CF4 || p->mUnk1CEC != p->mUnk1CF8) {
        float dx = p->mUnk1CF4 - p->mUnk1CE8;
        float dy = p->mUnk1CF8 - p->mUnk1CEC;
        if (ZoneGetLinked(p) == 0) {
            if (dx < 0.0f) {
                float limit = -1.0f * dt / 1000.0f;
                if (!(dx > limit)) {
                    dx = limit;
                }
            } else {
                float limit = dt / 1000.0f;
                if (!(dx < limit)) {
                    dx = limit;
                }
            }
            if (dy < 0.0f) {
                float limit = -1.0f * dt / 1000.0f;
                if (!(dy > limit)) {
                    dy = limit;
                }
            } else {
                float limit = dt / 1000.0f;
                if (!(dy < limit)) {
                    dy = limit;
                }
            }
        } else {
            if (dx < 0.0f) {
                float limit = -1.5f * dt / 1000.0f;
                if (!(dx > limit)) {
                    dx = limit;
                }
            } else {
                float limit = 1.5f * dt / 1000.0f;
                if (!(dx < limit)) {
                    dx = limit;
                }
            }
            if (dy < 0.0f) {
                float limit = -1.5f * dt / 1000.0f;
                if (!(dy > limit)) {
                    dy = limit;
                }
            } else {
                float limit = 1.5f * dt / 1000.0f;
                if (!(dy < limit)) {
                    dy = limit;
                }
            }
        }
        p->mUnk1CE8 += dx;
        p->mUnk1CEC += dy;
    }
    Actor* linked = ZoneGetLinked(p);
    Actor* target = p->mUnk1D64;
    Actor* second = p->mUnk1D68;
    if ((target != 0 || second != 0) && p->mUnk1D88 == 1) {
        Msg400 other;
        Msg400 own;
        QueryMsg q;
        SendMsg(PlayerActorId(p), 0x400, &own);
        SendMsg(linked->mId, 0x400, &other);
        u32 kind = 0;
        int locked = 0;
        if (p->mUnk1DC0 != 0 && lbl_804D43F0 == 0) {
            *(int*)&q.result = 0;
            q.hash = 0x273A5D;
            SendMsg(linked->mId, 0x41E, &q);
            kind = *(u32*)&q.result;
            *(int*)&q.result = 0;
            q.hash = 0x4A1B522D;
            SendMsg(linked->mId, 0x41E, &q);
            locked = *(int*)&q.result;
        }
        if (target != 0 && locked == 0 &&
            ((p->mUnk1DC4 != 0 && lbl_804D43F0 != 0) ||
             (p->mUnk1DC0 != 0 && lbl_804D43F0 == 0 && kind != 0x8CD18EE1 && (own.flags & other.flags)))) {
            if (fn_802A1D04() != 0 &&
                PlayerTeam(HandleToPlayer(linked->mId)) == PlayerTeam(HandleToPlayer(p->mId))) {
                p->mUnk1CE4[0] = 0;
                p->mUnk1CE4[1] = 0xFF;
                p->mUnk1CE4[2] = 0x72;
            } else {
                p->mUnk1CE4[0] = 0xFF;
                p->mUnk1CE4[1] = 0;
                p->mUnk1CE4[2] = 0;
            }
        } else if (p->mUnk1DC0 != 0 && HandleToPlayer(linked->mId) != -1 &&
                   PlayerTeam(HandleToPlayer(linked->mId)) != PlayerTeam(p->mUnk14A4) && (own.flags & other.flags)) {
            p->mUnk1CE4[0] = 0xFF;
            p->mUnk1CE4[1] = 0;
            p->mUnk1CE4[2] = 0;
        } else if (fn_802A1D04() != 0 && p->mUnk1DC0 != 0) {
            int owner;
            QueryInt(linked->mId, 0x1E4326A, &owner);
            if (owner != 0 && owner != -1 &&
                PlayerTeam(HandleToPlayer(owner)) != PlayerTeam(HandleToPlayer(p->mId))) {
                p->mUnk1CE4[0] = 0xFF;
                p->mUnk1CE4[1] = 0;
                p->mUnk1CE4[2] = 0;
            } else {
                p->mUnk1CE4[0] = 0;
                p->mUnk1CE4[1] = 0x72;
                p->mUnk1CE4[2] = 0xFF;
            }
        } else if (p->mUnk1D94 != 0 || p->mUnk1D98 != 0) {
            p->mUnk1CE4[0] = 0;
            p->mUnk1CE4[1] = 0x72;
            p->mUnk1CE4[2] = 0xFF;
        } else {
            HostObj* host = (HostObj*)p->mUnk1D64;
            if (host != 0 && (int)(host->mId >> 24) == 1) {
                if (host->mKind1 != 0 && host->mKind1->mUnk1C == 0x942B64F0) {
                    if (fn_802A1D04() != 0) {
                        int enemy = 0;
                        int owner = fn_80153B9C(host->mId);
                        if (owner != -1) {
                            int team = PlayerTeam(HandleToPlayer(owner));
                            if (team != PlayerTeam(HandleToPlayer(p->mId))) {
                                enemy = 1;
                            }
                        }
                        if (enemy) {
                            p->mUnk1CE4[0] = 0xFF;
                            p->mUnk1CE4[1] = 0;
                            p->mUnk1CE4[2] = 0;
                        } else {
                            p->mUnk1CE4[0] = 0;
                            p->mUnk1CE4[1] = 0x72;
                            p->mUnk1CE4[2] = 0xFF;
                        }
                    } else {
                        p->mUnk1CE4[0] = 0xFF;
                        p->mUnk1CE4[1] = 0;
                        p->mUnk1CE4[2] = 0;
                    }
                } else {
                    p->mUnk1CE4[0] = 0;
                    p->mUnk1CE4[1] = 0xFF;
                    p->mUnk1CE4[2] = 0x72;
                }
            } else {
                p->mUnk1CE4[0] = 0;
                p->mUnk1CE4[1] = 0xFF;
                p->mUnk1CE4[2] = 0x72;
            }
        }
    } else {
        p->mUnk1CE4[0] = 0;
        p->mUnk1CE4[1] = 0xFF;
        p->mUnk1CE4[2] = 0x72;
    }
}

// 0x80064EC4
extern "C" void fn_80064EC4(void)
{
    lbl_804D270C = -1;
}

// Sound slot set (0x40 bytes).
struct SoundSlots {
    int mHandle;      // 0x00
    int mUnk4[3];     // 0x04
    int mUnk10[3];    // 0x10
    int mUnk1C[3];    // 0x1C
    int mUnk28[3];    // 0x28
    int mUnk34[3];    // 0x34
};

// 0x80064ED0
extern "C" void fn_80064ED0(SoundSlots* s)
{
    s->mUnk4[0] = -1;
    s->mUnk4[1] = -1;
    s->mUnk4[2] = -1;
}

static inline void SoundSlotsReset(SoundSlots* s)
{
    int i;
    for (i = 0; i < 3; i++) {
        s->mUnk1C[i] = -1;
        s->mUnk28[i] = 0;
        s->mUnk10[i] = 0;
        s->mUnk34[i] = 0x1000;
    }
}

// 0x80064EE4
extern "C" void fn_80064EE4(SoundSlots* s)
{
    SoundSlotsReset(s);
}

extern "C" int fn_80090EA4(int a, int b);
extern "C" void fn_80090DF8(int handle, int b);

// 0x80064F24
extern "C" void fn_80064F24(SoundSlots* s, int a, int b, int c)
{
    if (s->mHandle == -1) {
        s->mHandle = fn_80090EA4(c, b);
        SoundSlotsReset(s);
    } else {
        fn_80090DF8(s->mHandle, b);
    }
}

// 0x80064FB0: message handler, answers 0x1C00 with the handle
extern "C" int fn_80064FB0(SoundSlots* s, int msg, int* data)
{
    switch (msg) {
    case 0x1C00:
        data[2] = s->mHandle;
        return 1;
    }
    return 0;
}
