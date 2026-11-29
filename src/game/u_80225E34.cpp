// u_80225E34.cpp (0x80225E34-0x80227DD8): a host's player state callbacks (hang / grab / seat states),
// its camera zoom states (FOV printf "CurrentFOV = %0.9f", "zoom_out", "zoom_level1") and its 25-entry host
// behaviour table 0x803BCA60. The old u_80226DE8 range (0x80226DE8-0x8022EC64) held five files: this one,
// u_80227DD8, u_8022A180, u_8022BA30 (MCG effect) and u_8022CE78. Boundary evidence:
// - start 0x80225E34 (moved from u_80222D60, which ended at 0x80226DE8): the player state callbacks
//   PlayerHangExit (0x80225E34) .. PlayerSeatUpdateC fill entries 1-22 of this file's host table 0x803BCA60
//   (enter/update pairs at 0x803BCAA8 .. 0x803BD094; entry 1's enter is fn_80226DE8), read .sdata2
//   0x804D9658 / .rodata 0x80349C28 just before this file's pools, and are instruction-for-instruction the
//   same code as u_8022CE78's host states. CamTuneInit (0x80225D50) ends the camera tunables of u_80222D60.
// - .sdata2: this file's pool is 0x804D9660-0x804D9678 (0.0f at 0x804D9660); the next file has its own 0.0f at
//   0x804D967C. fn_80227B9C (last function here) is the last reader of the first pool, fn_80227DD8 the first of
//   the second.
// - .rodata 0x80349C28-0x80349CB8 (the seat offset, POSSESS..SCAN, then the FOV strings); .data
//   0x803BCA60-0x803BD168 (the host table, read by fn_80227AB8..fn_80227B5C); .bss 0x8049EF08 (zoom assets);
//   .sbss 0x804D5408-0x804D5418 (zoom tunables); .sdata2 0x804D9658-0x804D9678 (int->float magic first).
// Names are descriptive guesses; the whole file matches retail.

#include "game/types.h"
#include "game/string.h"
#include "game/msg.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};

struct Actor;
int PlayerInHost(Actor* a);
void PlayerResetGunTimer(void* p);
void PlayerSetValue4(void* p, int v);
void PlayerSetActionMode(void* p, int mode);
void PlayerSetHeldSlotIndex(void* p, int v);
int PlayerGetHeldSlotIndex(void* p);
void PlayerSetHeldSlotMode(void* p, int v);
void PlayerSelectCollisionUpdate(void* p, float dt);
void MarkLookupEntryFlag(int id);
int OwnerGetInfo(u32 id);

extern "C" {
int SendMsg(int to, int msg, void* data);
void fn_800769A0(float dt, void* p);
int fn_800A384C(void* o);
int fn_800A1BC8(int a, int b, int c, int d, int e);
void fn_80155A84(void* a, void* b, int c);
int fn_80175EFC(int id);
void fn_80050EB0(void* p);
int fn_80227594(int msg, void* data);
int fn_802272D4(void* p);
int fn_80226E78(void* p);
int fn_80212730(int id);
void fn_8009F63C(void* m, int a);
void fn_8009F44C(void* out, void* m, void* in);
}

int HasCondition(void* conds, int bit);

// Variable query: the reply word is the first word of the string.
inline int QueryVar(int target, u32 hash) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, 0x41E, &m);
    return *(int*)&m.result;
}

// Camera view parameters of a host (target +0x84).
struct ZoomView {
    u8 pad00[0x44];
    float fov;              // 0x44
    u8 pad48[0x58 - 0x48];
    float zoomable;         // 0x58: zoom mode (0 none; bit 0 / bit 2 tested as an int)
    float zoom1;            // 0x5C: first zoom level's field of view
    float zoom2;            // 0x60: second zoom level's field of view
};

void WeatherSetBase(float v);
void CameraSetFov(int camera, float fov);
static float sZoomBase;     // 0x804D5408
static float sZoomNear;     // 0x804D540C
static float sZoomFar;      // 0x804D5410
static float sZoomStep;     // 0x804D5414
int AssetFind(u32 table, u32 key);  // 0x8007EB34
int sZoomAssets[22];        // 0x8049EF08 (.bss, 0x58 bytes)

// One node query (0x41E), answered into a string the receiver overwrites with its node id.
inline void Query(int* out, int target, int msg, u32 hash) {
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    SendMsg(target, msg, &m);
    *out = *(int*)&m.result;
}

// The host/player object, as laid out in u_80222D60.cpp's player state callbacks.
struct HostInfo {
    int type;               // 0x00
    u8 pad04[0x14 - 0x04];
    int animA;              // 0x14
    int animB;              // 0x18
    int animC;              // 0x1C
};
struct Player {
    u8 pad00[0x24];
    int pos[3];             // 0x24
    int pad30[2];
    int handle;             // 0x38
    u8 pad3C[0x50 - 0x3C];
    u32 flags;              // 0x50
    u8 pad54[0x78 - 0x54];
    int unk78;              // 0x78
    u8 pad7C[0x84 - 0x7C];
    struct ZoomView* view;  // 0x84
    u8 pad88[0x8C - 0x88];
    void* fn8C;             // 0x8C
    u8 pad90[0x98 - 0x90];
    int v98;                // 0x98
    u8 pad9C[0xA4 - 0x9C];
    int vA4;                // 0xA4
    u8 padA8[0xC4 - 0xA8];
    int vC4;                // 0xC4
    u8 padC8[0xF0 - 0xC8];
    int vF0;                // 0xF0
    u8 padF4[0xFC - 0xF4];
    int vFC;                // 0xFC
    u8 pad100[0x11C - 0x100];
    int v11C;               // 0x11C
    u8 pad120[0x184 - 0x120];
    int camera;             // 0x184
    u8 pad188[0x314 - 0x188];
    int v314;               // 0x314
    u8 pad318[0x31C - 0x318];
    int v31C;               // 0x31C
    u8 pad320[0x328 - 0x320];
    int v328;               // 0x328: zoom button state
    u8 pad32C[0x34C - 0x32C];
    int v34C;               // 0x34C
    u8 pad350[0x638 - 0x350];
    int v638;               // 0x638
    u8 pad63C[0x678 - 0x63C];
    u32 flags678;           // 0x678
    float x67C;             // 0x67C
    float y680;             // 0x680
    float z684;             // 0x684
    u8 pad688[0x73C - 0x688];
    int hostIndex;          // 0x73C
    u8 pad740[0x7A4 - 0x740];
    int sub7A4;             // 0x7A4: movement sub-state object
    int v7A8;               // 0x7A8: action mode to go back to
    u8 pad7AC[0x7B4 - 0x7AC];
    u32 flags7B4;           // 0x7B4
    u8 pad7B8[0x7D0 - 0x7B8];
    int v7D0;               // 0x7D0
    u8 pad7D4[0x7E0 - 0x7D4];
    int zoomLevel;          // 0x7E0
    float zoom;             // 0x7E4
    float fovStep;          // 0x7E8: field of view change per frame unit
    float fovGoal;          // 0x7EC
    u8 pad7F0[0x14FC - 0x7F0];
    float f14FC;            // 0x14FC
    u8 pad1500[0x1D04 - 0x1500];
    char buf[0x50];         // 0x1D04
    u8 pad1D54[0x26C4 - 0x1D54];
    HostInfo* hosts[2];     // 0x26C4 (indexed by PlayerInHost)
    u8 pad26CC[0x26E0 - 0x26CC];
    int obj26E0;            // 0x26E0
    Player* target;         // 0x26E4
    Player* held;           // 0x26E8
    u8 pad26EC[0x279C - 0x26EC];
    int v279C;              // 0x279C
};
// ---- player state callbacks --------------------------------------------------------------


// Per-host-type behaviour table (25 entries of 0x48 bytes), as in GunWithGrenade.cpp.
struct HostType {
    void (*enter)(Player* p);
    void (*update)(Player* p, int arg, float dt);
    void (*msg)(Player* p);
    u32 actions[14];
    void* name;
};

extern HostType gZoomHostTypes[25];  // defined at the end of the file

// Exit of the hang state: back to the normal movement sub-state.
void PlayerHangExit(float dt, Player* p) {
    p->v638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (p->vC4 == -1) {
        if (p->v7D0 != 0) {
            PlayerSetValue4(&p->sub7A4, 3);
        } else {
            PlayerSetValue4(&p->sub7A4, 1);
        }
    } else {
        PlayerSetValue4(&p->sub7A4, 0x16);
    }
}

void PlayerHangResetAnim(Player* p) {
    p->fn8C = NULL;
    if (p->vC4 != -1) {
        p->v98 = p->vC4;
    }
    if (p->v11C == -1) {
        return;
    }
    p->vF0 = p->v11C;
}

void PlayerHangEnter(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSetValue4(&p->sub7A4, 0x15);
    if (p->v279C == -1 || fn_80175EFC(p->v279C) != 0) {
        PlayerSetValue4(&p->sub7A4, 3);
        fn_80155A84(&p->obj26E0, p->held, 1);
    }
}

//@@80225F7C
void PlayerGrabEnterA(Player* p) {
    Player* held = p->held;
    int info;
    int special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gZoomHostTypes[21].actions[tbl], special, 0);
    p->fn8C = (void*)fn_80227594;
    p->vA4 = 0x19;
    p->vF0 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x1C), gZoomHostTypes[21].actions[tbl], special, 0);
    p->vFC = 0x19;
    PlayerSetValue4(&p->sub7A4, 0x15);
}
//@@end

void PlayerGrabUpdate(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if (PlayerGetHeldSlotIndex(p) != 0) {
        PlayerSetValue4(&p->sub7A4, 2);
    } else {
        PlayerSetValue4(&p->sub7A4, 1);
    }
    PlayerInHost((Actor*)p);
    fn_80226E78(p);
}

void PlayerHostSync(Player* p) {
    PlayerInHost((Actor*)p);
    p->unk78 = 0;
    p->flags &= ~0x20000;
    {
        QueryMsg m;
        m.hash = 0x6A0D51C0;
        SendMsg(p->target->handle, 0x41E, &m);
        p->v98 = *(int*)&m.result;
    }
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->target->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 1);
        }
    } else {
        PlayerSetHeldSlotIndex(p, 1);
        if (p->v98 == -1) {
            PlayerSetActionMode(p, 3);
        }
    }
}

void PlayerHangHold(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    if ((p->flags7B4 & 1) != 0) {
        p->flags7B4 &= ~1;
    } else {
        p->flags |= 0x20000;
        p->unk78 = 1;
    }
}

//@@802262BC
static inline void HeldCheckA(Player* held, int* info, int* special) {
    if ((int)((u32)held->handle >> 24) == 0x13) {
        *info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            *special = 1;
        }
    }
}
void PlayerGrabEnterB(Player* p) {
    int info;
    int special = 0;
    HeldCheckA(p->held, &info, &special);
    int idx = PlayerInHost((Actor*)p);
    int tbl = p->hostIndex;
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gZoomHostTypes[19].actions[tbl], special, 0);
    p->fn8C = (void*)fn_80227594;
    p->vA4 = 0x19;
    HostInfo* host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gZoomHostTypes[19].actions[tbl], 0, 0);
    p->vFC = 0x19;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end

void PlayerReleaseHeld(Player* p) {
    fn_80155A84(&p->obj26E0, p->held, 1);
}

void PlayerHangEnterC(Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    p->flags |= 0x20000;
    p->unk78 = 1;
    PlayerSetValue4(&p->sub7A4, 0x13);
}

//@@802264A4
void PlayerGrabEnterC(Player* p) {
    int info;
    int idx;
    Player* held;
    int tbl;
    int special;
    HostInfo* host;
    idx = PlayerInHost((Actor*)p);
    held = p->held;
    tbl = p->hostIndex;
    special = 0;
    if ((int)((u32)held->handle >> 24) == 0x13) {
        info = fn_800A384C(held);
        if (HasCondition((char*)held + 0x270, 0xB) != 0) {
            special = 1;
        }
    }
    p->v98 = fn_800A1BC8(*(int*)(info + 0x14), *(int*)(info + 0x18), gZoomHostTypes[18].actions[tbl], special, 0);
    p->fn8C = (void*)fn_80227594;
    p->vA4 = 0x59;
    host = p->hosts[idx];
    p->vF0 = fn_800A1BC8(host->animA, host->animC, gZoomHostTypes[18].actions[tbl], 0, 0);
    p->vFC = 0x59;
    QueryMsg m;
    m.hash = 0x8783452;
    SendMsg(p->held->handle, 0x41E, &m);
    if (*(int*)&m.result != 0) {
        PlayerSetHeldSlotIndex(p, 0);
    } else {
        PlayerSetHeldSlotIndex(p, 1);
    }
}
//@@end

void PlayerClearFlag40000(Player* p) {
    p->flags &= ~0x40000;
}

void PlayerIdleUpdate(float dt, Player* p) {
    PlayerResetGunTimer(p);
    p->v638 = 1;
    p->flags7B4 &= ~1;
    PlayerSelectCollisionUpdate(p, dt);
}

void PlayerRideEnter(Player* p) {
    PlayerResetGunTimer(p);
    p->flags |= 0x40000;
    fn_80050EB0(p);
    PlayerInHost((Actor*)p);
    PlayerSetHeldSlotMode(p, 3);
}

static const int sSeatOffset[3] = {0, -840, 912};   // 0x80349C28

// While riding on a rivet host: moves the player onto the host's seat position.
static inline void PlayerSnapToSeat(Player* p) {
    int target;
    int v[3];
    u8 m[0x30];
    target = OwnerGetInfo(fn_80212730(p->handle));
    v[0] = sSeatOffset[0];
    v[1] = sSeatOffset[1];
    v[2] = sSeatOffset[2];
    fn_8009F63C(m, target);
    fn_8009F44C(v, m, v);
    v[0] += *(int*)(target + 0x24);
    v[1] += *(int*)(target + 0x28);
    v[2] += *(int*)(target + 0x2C);
    p->pos[0] = v[0];
    p->pos[1] = v[1];
    p->pos[2] = v[2];
    p->x67C = (float)v[0];
    p->y680 = (float)v[1];
    p->z684 = (float)v[2];
    MarkLookupEntryFlag(p->handle);
}

void PlayerSeatUpdate(float dt, Player* p) {
    p->v638 = 1;
    p->flags7B4 &= ~1;
    if (p->hosts[1]->type == 0x66B15822) {
        PlayerSnapToSeat(p);
    }
    if ((p->flags & 2) != 0 || (p->flags & 8) != 0) {
        PlayerSetValue4(&p->sub7A4, 3);
    } else {
        fn_800769A0(dt, p);
        PlayerSelectCollisionUpdate(p, dt);
        PlayerSetValue4(&p->sub7A4, 5);
        if (p->v314 == 0) {
            PlayerSetValue4(&p->sub7A4, 3);
        } else {
            PlayerResetGunTimer(p);
        }
        fn_80226E78(p);
    }
}

void PlayerSeatEnter(Player* p) {
    Player* target;
    PlayerInHost((Actor*)p);
    target = p->target;
    p->v98 = *(int*)(*(int*)((char*)target + 0x84) + 0x98);
    p->fn8C = (void*)fn_80227594;
    *(int*)((char*)p + 0xA4) = 1;
    p->vF0 = *(int*)(*(int*)((char*)target + 0x84) + 0x94);
    p->vFC = 1;
}

void PlayerSeatUpdateB(float dt, Player* p) {
    if (p->hosts[1]->type == 0x66B15822) {
        PlayerSnapToSeat(p);
    }
    QueryVar(p->handle, 0x2DA8293C);
    QueryVar(p->handle, 0xDFF3097A);
    p->v638 = 0;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    p->v7D0 = 1;
    if ((p->flags678 & 0x80) != 0) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 3);
    } else {
        PlayerSetValue4(&p->sub7A4, 3);
    }
    fn_802272D4(p);
    fn_80226E78(p);
}

void PlayerHostLeave(Player* p) {
    int idx = PlayerInHost((Actor*)p);
    int type = p->hosts[idx]->type;
    if (type == 0x54E34D35 || type == 0x6B6F4068) {
        p->v98 = -1;
    } else {
        QueryMsg m;
        m.hash = 0x6A0D51C0;
        SendMsg(p->target->handle, 0x41E, &m);
        p->v98 = *(int*)&m.result;
    }
}

void PlayerSeatUpdateC(float dt, Player* p) {
    if (p->hosts[1]->type == 0x66B15822) {
        PlayerSnapToSeat(p);
    }
    p->v638 = 1;
    p->flags7B4 &= ~1;
    fn_800769A0(dt, p);
    PlayerSelectCollisionUpdate(p, dt);
    if ((p->flags678 & 0x80) != 0) {
        p->flags678 &= ~0x80;
        PlayerSetActionMode(p, 1);
    }
    PlayerSetValue4(&p->sub7A4, 1);
    p->v7D0 = 0;
    PlayerSetActionMode(p, 3);
}


// Back to the host's idle animation (its 0x6A0D51C0 variable) after leaving the seat.
extern "C" void fn_80226DE8(Player* p);
void fn_80226DE8(Player* p) {
    {
        QueryMsg m;
        m.hash = 0x6A0D51C0;
        SendMsg(p->target->handle, 0x41E, &m);
        p->v98 = *(int*)&m.result;
    }
    p->v7D0 = 0;
}
// Per-frame zoom of a host that has a zoomable view: steps the zoom level on
// the zoom button and moves the field of view (or the weather base) towards it.
extern "C" int fn_80049940(void);
extern "C" float fn_800F95E4(int camera);                  // camera's field of view
void ScreenPrintf(const char* format, ...);
void* FxFind(const char* name);                              // 0x80170834
extern "C" int FxStart(void* fx, int a, int b);              // 0x8016F390
extern float lbl_804D3468;
extern float lbl_804D346C;

int fn_80226E78(void* p_) {
    Player* p = (Player*)p_;
    Player* t = p->target;
    int prev = p->zoomLevel;

    if (t != NULL && (int)((u32)t->handle >> 24) == 1) {
        ZoomView* v = t->view;
        float zoom1;
        float zoom2;

        if (v->zoomable == 0.0f) {
            return 0;
        }
        zoom1 = v->zoom1;
        zoom2 = v->zoom2;
        if (fn_80049940() == 0) {
            if (p->v34C != 0) {
                p->zoomLevel = 5;
            } else if (p->v328 != 0) {
                p->zoomLevel = 4;
            } else {
                p->zoomLevel = 0;
            }
        } else if (p->v328 == 1 || p->v328 == 3) {
            switch (p->zoomLevel) {
            case 0:
                p->zoomLevel = 4;
                break;
            case 4:
                p->zoomLevel = 5;
                break;
            case 5:
                p->zoomLevel = 0;
                break;
            }
        }
        switch ((int)t->view->zoomable) {
        case 1:
        case 5:
            if (p->zoomLevel != 0) {
                p->flags7B4 |= 0x01000000;
            } else {
                p->flags7B4 &= ~0x01000000;
            }
            if (p->zoomLevel != prev) {
                switch (p->zoomLevel) {
                case 4:
                    p->fovStep = (zoom1 - fn_800F95E4(p->camera)) / lbl_804D3468;
                    p->fovGoal = zoom1;
                    break;
                case 5:
                    p->fovStep = (zoom2 - fn_800F95E4(p->camera)) / lbl_804D346C;
                    p->fovGoal = zoom2;
                    break;
                case 0:
                    p->fovStep = 0.0f;
                    break;
                }
                if (((int)t->view->zoomable & 4) == 0) {
                    p->fovStep = 0.0f;
                }
            }
            if (p->fovStep != 0.0f) {
                float fov = fn_800F95E4(p->camera);
                float delta = p->fovStep * p->f14FC;
                float next;

                ScreenPrintf("CurrentFOV = %0.9f\n", fov);
                ScreenPrintf("deltaFOV = %0.9f\n", delta);
                if (fn_80049940() == 0) {
                    if (fov > p->fovGoal) {
                        next = fov + delta;
                        if (next < p->fovGoal) {
                            next = p->fovGoal;
                            p->fovStep = 0.0f;
                        }
                    } else if (fov < p->fovGoal) {
                        next = fov + delta;
                        if (next > p->fovGoal) {
                            next = p->fovGoal;
                            p->fovStep = 0.0f;
                        }
                    }
                } else {
                    next = fov + delta;
                    if (next < p->fovGoal) {
                        next = p->fovGoal;
                        p->fovStep = 0.0f;
                    }
                }
                CameraSetFov(p->camera, next);
            } else {
                switch (p->zoomLevel) {
                case 0:
                    CameraSetFov(p->camera, t->view->fov);
                    break;
                case 4:
                    CameraSetFov(p->camera, zoom1);
                    break;
                case 5:
                    CameraSetFov(p->camera, zoom2);
                    break;
                }
            }
            break;
        case 2:
        case 6:
            switch (p->zoomLevel) {
            case 0:
                p->zoom += sZoomStep * (sZoomBase - p->zoom);
                break;
            case 4:
                p->zoom += sZoomStep * (sZoomNear - p->zoom);
                break;
            case 5:
                p->zoom += sZoomStep * (sZoomFar - p->zoom);
                break;
            }
            WeatherSetBase(p->zoom);
            break;
        }
    }
    if (p->zoomLevel != prev) {
        if (prev < p->zoomLevel) {
            FxStart(FxFind("zoom_out"), 0, 0);
        } else {
            FxStart(FxFind("zoom_level1"), 0, 0);
        }
    }
    return 0;
}
// Seat check: with charge (or a gun host with ammo) and no 0xF8C4B41D block, ask
// the anim set which action the stick selects; 1 when the player stands up.
extern "C" int fn_800498D0(void* p);
int Fn800F7DEC(int a, int b, int c, int d, void* e);
extern "C" int fn_802272D4(void* p_) {
    Player* p = (Player*)p_;
    int a = QueryVar(p->handle, 0x2DA8293C);
    int b = QueryVar(p->handle, 0xDFF3097A);
    int idx = PlayerInHost((Actor*)p);

    if (p->v314 >= 1 || (p->hosts[idx]->type == 0x54E34D35 && p->v31C >= 1) ||
        (p->hosts[idx]->type == 0x6B6F4068 && p->v31C >= 1)) {
        {
            QueryMsg m;
            m.hash = 0xF8C4B41D;
            SendMsg(p->target->handle, 0x41E, &m);
            if (*(int*)&m.result == 1) {
                return 0;
            }
        }
        PlayerResetGunTimer(p);
        switch (Fn800F7DEC(a, b, 0x0020EE36, fn_800498D0(p), 0)) {
        case 0x04A3E183:
            PlayerSetHeldSlotMode(p, 5);
            return 1;
        case 0x11D2C025:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        case 0xC0BECF7E:
            break;
        case 0x3DA260F7:
            if (p->sub7A4 == 5) {
                PlayerSetHeldSlotMode(p, 3);
            }
            break;
        }
    } else if (p->sub7A4 == 5) {
        PlayerSetHeldSlotMode(p, 3);
    }
    return 0;
}
// Message 0xC06: ask the target whether it knows the node for a given message.
struct NodeQuery {
    int unk0;
    int msg;
    int unk8;
    int target;
    int unk10[4];
};

int ActorPlayAnim(int anim, u32 name, int arg);             // 0x800C5654
void Fn800F7F5C(int a, int b, int c, int d, void* e, float f); // 0x800F7F5C
extern "C" void fn_80048BA8(void* a, void* buf, int flag); // 0x80048BA8
extern "C" int fn_800C5210(int target, int msg, void* data); // 0x800C5210

// Anim-event handler of the host states (Player::fn8C): the same node messages
// as GunMsg (u_800E9418.cpp).
int fn_80227594(int msg, void* data) {
    Player* a = (Player*)data;
    NodeQuery nq;

    nq.target = a->handle;
    nq.msg = msg;
    if (fn_800C5210(a->handle, 0xC06, &nq) == 1) {
        return 0;
    }

    int q1;
    int q2;
    Query(&q1, a->handle, 0x41E, 0x2DA8293C);
    Query(&q2, a->handle, 0x41E, 0xDFF3097A);

    switch (msg) {
    case 0x1B83833F:
        if (a->sub7A4 == 5) {
            if (Fn800F7DEC(q1, q2, 0x20EE36, fn_800498D0(a), 0) != 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 3);
            } else {
                PlayerSetActionMode(a, a->v7A8);
            }
        } else if (a->sub7A4 == 8) {
            if (Fn800F7DEC(q1, q2, 0xF829DB93, fn_800498D0(a), 0) != 0x04A3E183) {
                PlayerSetHeldSlotMode(a, 3);
            } else {
                PlayerSetActionMode(a, a->v7A8);
            }
        } else if (a->sub7A4 == 0xD) {
            a->flags7B4 |= 0x20000;
        } else {
            PlayerSetActionMode(a, a->v7A8);
        }
        break;
    case 0x20EE36:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        Fn800F7F5C(q1, q2, 0xE6B71BCC, fn_800498D0(a), a->buf, a->f14FC);
        if (a->target != NULL) {
            ActorPlayAnim(a->target->handle, 0x8B3AF095, a->handle);
        }
        break;
    case 0xF829DB93:
        fn_80048BA8(a, a->buf, 0);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0x9791AF51:
    case 0x96224FCC:
    case 0x42E50A3D:
    case 0x0D19E338:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0xE6B71BCC:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    case 0x968CBE3D:
        fn_80048BA8(a, a->buf, 1);
        Fn800F7F5C(q1, q2, msg, fn_800498D0(a), a->buf, a->f14FC);
        break;
    }
    return 0;
}
// Zoom reset (two identical copies): back to the base zoom and, when the
// target's view allows zooming, to its normal field of view.
extern "C" void fn_80227998(Player* p);
void fn_80227998(Player* p) {
    p->zoomLevel = 0;
    p->zoom = sZoomBase;
    WeatherSetBase(sZoomBase);
    p->flags7B4 &= ~0x01000000;
    Player* t = p->target;
    if (t != NULL && (int)((u32)t->handle >> 24) == 1) {
        ZoomView* v = t->view;
        if ((int)v->zoomable & 1) {
            CameraSetFov(p->camera, v->fov);
        }
    }
}
extern "C" void fn_80227A28(Player* p);
void fn_80227A28(Player* p) {
    p->zoomLevel = 0;
    p->zoom = sZoomBase;
    WeatherSetBase(sZoomBase);
    p->flags7B4 &= ~0x01000000;
    Player* t = p->target;
    if (t != NULL && (int)((u32)t->handle >> 24) == 1) {
        ZoomView* v = t->view;
        if ((int)v->zoomable & 1) {
            CameraSetFov(p->camera, v->fov);
        }
    }
}
//@@80227AB8
extern "C" void* fn_80227AB8(Player* p);
void* fn_80227AB8(Player* p) {
    return gZoomHostTypes[p->sub7A4].name;
}
//@@end
//@@80227AD4
extern "C" void fn_80227AD4(Player* p);
void fn_80227AD4(Player* p) {
    if (gZoomHostTypes[p->sub7A4].msg) {
        gZoomHostTypes[p->sub7A4].msg(p);
    }
}
//@@end
//@@80227B18
extern "C" void fn_80227B18(Player* p, int arg, float dt);
void fn_80227B18(Player* p, int arg, float dt) {
    if (gZoomHostTypes[p->sub7A4].update) {
        gZoomHostTypes[p->sub7A4].update(p, arg, dt);
    }
}
//@@end
//@@80227B5C
extern "C" void fn_80227B5C(Player* p);
void fn_80227B5C(Player* p) {
    if (gZoomHostTypes[p->sub7A4].enter) {
        gZoomHostTypes[p->sub7A4].enter(p);
    }
}
//@@end
// Startup: look up the zoom effect assets and set the zoom tunables.
extern "C" void fn_80227B9C(void);
void fn_80227B9C(void) {
    sZoomAssets[0] = AssetFind(0xF1754BF2, 0x0021C5E0);
    sZoomAssets[1] = AssetFind(0xF1754BF2, 0x0024805F);
    sZoomAssets[2] = AssetFind(0xF1754BF2, 0x101844CC);
    sZoomAssets[3] = AssetFind(0xF1754BF2, 0x48874F6E);
    sZoomAssets[4] = AssetFind(0xF1754BF2, 0x04A53FC1);
    sZoomAssets[5] = AssetFind(0xF1754BF2, 0x967DAAC6);
    sZoomAssets[6] = AssetFind(0xF1754BF2, 0xD9404234);
    sZoomAssets[7] = AssetFind(0xF1754BF2, 0x0450B2BB);
    sZoomAssets[8] = AssetFind(0xF1754BF2, 0x922BF04E);
    sZoomAssets[9] = AssetFind(0xF1754BF2, 0x8C73DFA9);
    sZoomAssets[10] = AssetFind(0xF1754BF2, 0x90AEEEE4);
    sZoomAssets[11] = AssetFind(0xF1754BF2, 0x04A2F9AA);
    sZoomAssets[12] = AssetFind(0xF1754BF2, 0x04A48BC0);
    sZoomAssets[13] = AssetFind(0xF1754BF2, 0x8671DB2A);
    sZoomAssets[14] = AssetFind(0xF1754BF2, 0x044E6CA4);
    sZoomAssets[15] = AssetFind(0xF1754BF2, 0x044FFEBA);
    sZoomBase = 100.0f;
    sZoomNear = 400.0f;
    sZoomFar = 1000.0f;
    sZoomStep = 0.25f;
}

// The host behaviour table (0x803BCA60): enter / update / message callbacks and
// the 14 per-host action hashes of each sub-state.
void PlayerDashStart(Actor* a);
void PlayerDashCheck(Actor* a);
struct LargeActor;
void LargeActorResetFlags(LargeActor* a);

HostType gZoomHostTypes[25] = {
    {0, 0, 0,
     {0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4, 0x002237D4},
     0},
    {fn_80226DE8, (void (*)(Player*, int, float))PlayerSeatUpdateC, 0,
     {0xA8BE217B, 0x744B56B9, 0x90A41C8E, 0x29D70F30, 0xA81C49F3, 0x0A798111, 0x35FC8E1C, 0xA9D72F66, 0x8254AA67, 0xD3193F08, 0x81548F05, 0x40EC2F58, 0xB1BEC6A3, 0x11042941},
     0},
    {0, 0, 0,
     {0x34CD59AA, 0xD84584AC, 0x23823037, 0x30B56155, 0x454C4232, 0x58FCAF54, 0x83AE54E9, 0xB0B5625F, 0x230C033E, 0x9101D67D, 0x4C4E12E0, 0xFFE79C2D, 0x140F6F82, 0x1F644124},
     0},
    {PlayerHostLeave, (void (*)(Player*, int, float))PlayerSeatUpdateB, 0,
     {0x02A1A099, 0xC5D70D57, 0x3BE1446C, 0x5514778E, 0xD9DF8711, 0xC1BBEDAF, 0xE424C17A, 0x2FEB2D44, 0x3BDD7485, 0xDC50BD66, 0x1C29E8A3, 0x5BC381B6, 0x1A596FC1, 0x0A32E1DF},
     0},
    {0, 0, 0,
     {0x6DB3B0E5, 0x3940E623, 0x5599ABF8, 0xEECC9E9A, 0x6D11D95D, 0xCF6F107B, 0xFAF21D86, 0x6ECCBED0, 0x474A39D1, 0x980ECE72, 0x464A1E6F, 0x05E1BEC2, 0x76B4560D, 0xD5F9B8AB},
     0},
    {PlayerSeatEnter, (void (*)(Player*, int, float))PlayerSeatUpdate, 0,
     {0xCE83F460, 0x50AEF7E2, 0xF9A70A2D, 0x5D8FEACB, 0xCD335EE8, 0x1F00AC8A, 0x0F98B35F, 0x2AD0A655, 0x7DC7F2F4, 0xCD4789F3, 0x2A2D8316, 0x4D42FBA3, 0xB681A038, 0xCEC2725A},
     0},
    {0, 0, 0,
     {0x48C2836E, 0xEEDBF5F0, 0x5D9BEABB, 0xEAC74C59, 0x352969F6, 0x1E731698, 0x6351AAED, 0x6ACB32E3, 0xA1FD1802, 0x69CB1781, 0x82F9C724, 0xB6563131, 0x5FD68346, 0xE93D7468},
     0},
    {0, 0, 0,
     {0x21820DA8, 0xA708E7AA, 0x659ED5B5, 0x557847D3, 0x8FC97230, 0x4D5A7E52, 0xD4E55167, 0xE41CB3DD, 0x1669CD3C, 0x22B5E8FB, 0xAAF73BDE, 0x78E156AB, 0xC3957780, 0x8F04A822},
     0},
    {0, 0, 0,
     {0x48C24DC9, 0xEEDBC04B, 0x5D9BB516, 0xEAC716B4, 0x35293451, 0x1E72E0F3, 0x63517548, 0x6ACAFD3E, 0xA1FCE25D, 0x69CAE1DC, 0x82F9917F, 0xB655FB8C, 0x5FD64DA1, 0xE93D3EC3},
     0},
    {0, 0, 0,
     {0x64DDF349, 0x306B2887, 0x4CC3EE5C, 0xE5F6E0FE, 0x643C1BC1, 0xC69952DF, 0xF21C5FEA, 0x65F70134, 0x3E747C35, 0x8F3910D6, 0x3D7460D3, 0xFD0C0126, 0x6DDE9871, 0xCD23FB0F},
     0},
    {0, 0, 0,
     {0x51979943, 0xF50FC445, 0x404C6FD0, 0x4D7FA0EE, 0x621681CB, 0x75C6EEED, 0xA0789482, 0xCD7FA1F8, 0x3FD642D7, 0xADCC1616, 0x69185279, 0x1CB1DBC6, 0x30D9AF1B, 0x3C2E80BD},
     0},
    {0, 0, 0,
     {0x1DE2C92C, 0xA369A32E, 0x61FF9139, 0x51D90357, 0x8C2A2DB4, 0x49BB39D6, 0xD1460CEB, 0xE07D6F61, 0x12CA88C0, 0x1F16A47F, 0xA757F762, 0x7542122F, 0xBFF63304, 0x8B6563A6},
     0},
    {(void (*)(Player*))PlayerDashStart, (void (*)(Player*, int, float))PlayerDashCheck, (void (*)(Player*))LargeActorResetFlags,
     {0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236, 0x72C27236},
     0},
    {PlayerRideEnter, (void (*)(Player*, int, float))PlayerIdleUpdate, PlayerClearFlag40000,
     {0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6, 0x1F6F94F6},
     0},
    {0, 0, 0,
     {0xF8B4BD22, 0x15C99AE0, 0x7F083F75, 0x97491197, 0x992AA79A, 0xD9168F38, 0x300A8583, 0x17C1FC4D, 0xC6CCBB0E, 0xF8BEAB6F, 0x0565F02C, 0x3D96C7BF, 0xC420B84A, 0x6797EB68},
     0},
    {0, 0, 0,
     {0x1DE2FED1, 0xA369D8D3, 0x61FFC6DE, 0x51D938FC, 0x8C2A6359, 0x49BB6F7B, 0xD1464290, 0xE07DA506, 0x12CABE65, 0x1F16DA24, 0xA7582D07, 0x754247D4, 0xBFF668A9, 0x8B65994B},
     0},
    {0, 0, 0,
     {0x3FE4C227, 0x5CF99FE5, 0xC638447A, 0xDE79169C, 0xE05AAC9F, 0x2046943D, 0x773A8A88, 0x5EF20152, 0x0DFCC013, 0x3FEEB074, 0x4C95F531, 0x84C6CCC4, 0x0B50BD4F, 0xAEC7F06D},
     0},
    {0, 0, 0,
     {0x38243A5E, 0xDB9C6560, 0x26D910EB, 0x340C4209, 0x48A322E6, 0x5C539008, 0x8705359D, 0xB40C4313, 0x2662E3F2, 0x9458B731, 0x4FA4F394, 0x033E7CE1, 0x17665036, 0x22BB21D8},
     0},
    {PlayerGrabEnterC, (void (*)(Player*, int, float))PlayerHangEnterC, PlayerReleaseHeld,
     {0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C, 0x672F359C},
     0},
    {PlayerGrabEnterB, (void (*)(Player*, int, float))PlayerHangHold, 0,
     {0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466, 0x1379C466},
     0},
    {PlayerHostSync, (void (*)(Player*, int, float))PlayerGrabUpdate, 0,
     {0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85, 0x1C1A4B85},
     0},
    {PlayerGrabEnterA, (void (*)(Player*, int, float))PlayerHangEnter, 0,
     {0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89, 0x672F1D89},
     0},
    {PlayerHangResetAnim, (void (*)(Player*, int, float))PlayerHangExit, 0,
     {0x02A1A099, 0xC5D70D57, 0x3BE1446C, 0x5514778E, 0xD9DF8711, 0xC1BBEDAF, 0xE424C17A, 0x2FEB2D44, 0x3BDD7485, 0xDC50BD66, 0x1C29E8A3, 0x5BC381B6, 0x1A596FC1, 0x0A32E1DF},
     0},
    {0, 0, 0,
     {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000},
     0},
    {0, 0, 0,
     {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000},
     0},
};
