// u_80127D80.cpp (0x80127274-0x801289D0): global option get/set dispatcher and bot spawn helpers ahead of the
// FearAIBot engine. Names are descriptive guesses; the code is matched against the retail DOL.
//
// Boundaries (2026-12-05, split of the old 0x80127D80-0x80136FE4 file into its retail units): own .data
// 0x8039F6B0-0x8039F788 (the option block), .sdata 0x804D2E38 and .sdata2 from 0x804D78A8 (the option dispatcher's
// two float limits, then 1000.0f and the int-to-float double; the next unit repeats the double at 0x804D78C8).
// The unit starts at 0x80127274 (Lead-approved move, 2026-12-05): fn_80127274 and the empty fn_80127D7C left the
// pickup key file because fn_80127274 shares lbl_8039F6B0/lbl_804D2E38 with fn_80127D80, calls it, and its .sdata2
// pool (0x804D78A8) runs straight into this unit's. The file keeps its name (as in a59256a: names are identifiers,
// not boundaries). BotQuerySet stays here with its only caller fn_80128310.

#include "game/string.h"
#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

extern "C" int SendMsg(int to, int msg, void* data);                 // 0x800265D4
extern "C" void fn_80127D80(int id);                                 // 0x80127D80, the "option changed" handler below

// ---- Option blocks of the settings message below (names are descriptive guesses) ----
// The 0x64-byte option block at 0x8039F6B0: 25 consecutive words, meanings unknown.
struct KeyOptions {
    int unk00;               // 0x00
    int unk04;               // 0x04
    int unk08;               // 0x08
    int unk0C;               // 0x0c
    int unk10;               // 0x10
    int unk14;               // 0x14
    int unk18;               // 0x18
    int unk1C;               // 0x1c
    int unk20;               // 0x20
    int unk24;               // 0x24
    int unk28;               // 0x28
    int unk2C;               // 0x2c
    int unk30;               // 0x30
    int unk34;               // 0x34
    int unk38;               // 0x38
    int unk3C;               // 0x3c
    int unk40;               // 0x40
    int unk44;               // 0x44
    int unk48;               // 0x48
    int unk4C;               // 0x4c
    int unk50;               // 0x50
    int unk54;               // 0x54
    int unk58;               // 0x58
    int unk5C;               // 0x5c
    int unk60;               // 0x60
};

// The 0x54-byte block at 0x8045E768 (SplineState in u_80100EB0.cpp): `maxKeys` actor ids in `entries`.
struct KeyLimits {
    char pad00[4];           // 0x00
    float unk04;             // 0x04
    char pad08[4];           // 0x08
    int maxKeys;             // 0x0c
    int entries[16];         // 0x10
    int unk50;               // 0x50
};

extern "C" KeyOptions lbl_8039F6B0;      // 0x8039F6B0
extern "C" KeyLimits lbl_8045E768;       // 0x8045E768
extern "C" int lbl_804D2E38;             // 0x804D2E38
extern "C" KeyOptions lbl_8039F714;      // 0x8039F714: copy of the option block

// One get/set request of the settings dispatcher: `id` names the option, `value` carries
// the number (an int, or a float for the camera-distance option).
union SettingValue {
    int i;
    float f;
};

struct SettingMsg {
    int unk0;                // 0x0
    int id;                  // 0x4
    int unk8;                // 0x8
    SettingValue value;      // 0xc
};

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

// Global option get/set dispatcher. With `mode` 0 the value carried by `msg` is clamped
// and stored into the global option block (then the change is announced with the option
// id); otherwise the stored value is copied back into the message. Returns 1 when the
// option id was recognised.
extern "C" int fn_80127274(int mode, SettingMsg* msg) {
    int handled = 0;
    int maxKeys = lbl_8045E768.maxKeys;

    switch (msg->id) {
    case -0x57781077: {                  // 0xA887EF89
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk04;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk04 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x57063F12: {                  // 0xA8F9C0EE
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk08;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk08 = CLAMP(v, 5, 0x4B0);
        }
        handled = 1;
        break;
    }
    case -0x2E25ED19: {                  // 0xD1DA12E7
        if (mode != 0) {
            msg->value.f = lbl_8045E768.unk04;
        } else {
            float v = msg->value.f;
            lbl_8045E768.unk04 = CLAMP(v, 5000.0f, 1200000.0f);
        }
        handled = 1;
        break;
    }
    case -0x16FA55FE: {                  // 0xE905AA02
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk00;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk00 = CLAMP(v, 1, 0x32);
        }
        handled = 1;
        break;
    }
    case 0x6E9F5FB8: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk0C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk0C = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x0402983E: {                  // 0xFBFD67C2
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk10;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk10 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x42123DB8: {                  // 0xBDEDC248
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk14;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk14 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x63CA6632: {                  // 0x9C3599CE
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk18;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk18 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x3D6E4CD3: {                  // 0xC291B32D
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk1C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk1C = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x0E1CEE7E: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk20;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk20 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x02D7303A: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk48;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk48 = CLAMP(v, 1, maxKeys);
        }
        handled = 1;
        break;
    }
    case -0x06F9AC36: {                  // 0xF90653CA
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk24;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk24 = CLAMP(v, 1, 8);
        }
        handled = 1;
        break;
    }
    case -0x3E720AE8: {                  // 0xC18DF518
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk28;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk28 = CLAMP(v, -5, 5);
        }
        handled = 1;
        break;
    }
    case 0x01512C7: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk2C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk2C = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x167D1E20: {                  // 0xE982E1E0
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk4C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk4C = CLAMP(v, 0x400, 0x2000);
        }
        handled = 1;
        break;
    }
    case -0x16F4AEBB: {                  // 0xE90B5145
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk50;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk50 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x78F28F77: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk54;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk54 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x0F046D21: {                  // 0xF0FB92DF
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk58;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk58 = CLAMP(v, 1, 0x78);
        }
        handled = 1;
        break;
    }
    case 0x0B55C799: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk5C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk5C = CLAMP(v, 1, 300);
        }
        handled = 1;
        break;
    }
    case -0x65A561CD: {                  // 0x9A5A9E33
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk60;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk60 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x1783A79C: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk30;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk30 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x2E6637B6: {                  // 0xD199C84A
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk34;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk34 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x2D88B734: {
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk38;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk38 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x3CAA1712: {                  // 0xC355E8EE
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk3C;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk3C = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x76907381: {                  // 0x896F8C7F
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk40;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk40 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case -0x1D5CDB3C: {                  // 0xE2A324C4
        if (mode != 0) {
            msg->value.i = lbl_8039F6B0.unk44;
        } else {
            int v = msg->value.i;
            lbl_8039F6B0.unk44 = CLAMP(v, 0, 1);
        }
        handled = 1;
        break;
    }
    case 0x31809F6F: {
        if (mode != 0) {
            msg->value.i = lbl_804D2E38;
        } else {
            lbl_804D2E38 = msg->value.i;
        }
        handled = 1;
        break;
    }
    }

    if (handled != 0 && mode == 0) {
        fn_80127D80(msg->id);
    }
    return handled;
}

// PickupKeyNoop: empty trailing function of the unit (retail is a bare `blr`).
// u_80100EB0.cpp calls it under the placeholder name, so the symbol keeps it.
extern "C" void fn_80127D7C() {
}

extern "C" void fn_80128310();
int BotQuerySet(int target, u32 hash, int value);
extern "C" int fn_800FD3EC(void);                                   // 0x800FD3EC
extern "C" u32 lbl_8039F778[4];         // 0x8039F778: the four preset game-mode hashes
extern "C" int lbl_804D4CE0;            // 0x804D4CE0: index of the active preset mode

// Message 0xC00: show/hide (`visible` at +4).
struct ShowMsg {
    int unk0;                // 0x0
    int visible;             // 0x4
    int unk8;                // 0x8
    int unkC;                // 0xc
};

// Message 0x41A reply: the linked actor id at +4.
struct LinkMsg {
    int unk0;                // 0x0
    int link;                // 0x4
};

// Keyed 0x41D set with an integer argument (the body of BotQuerySet).
static inline int QuerySet(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    return SendMsg(target, 0x41D, &m);
}

// KeysShow/KeyLinksShow: one-use inlines, user-approved exception 2026-12-11. Loop temp-order rule (docs/regalloc.md
// "Temp order in loops"): retail's counter ranks as an inline local; ~10 plain rewrites of the loops did not reorder.
static inline void KeysShow(void) {
    ShowMsg show;
    LinkMsg link;
    int i;

    for (i = 0; i < lbl_8039F6B0.unk48; i++) {
        show.visible = 1;
        SendMsg(lbl_8045E768.entries[i], 0xC00, &show);
        show.visible = lbl_8039F6B0.unk18;
        SendMsg(lbl_8045E768.entries[i], 0x41A, &link);
        SendMsg(link.link, 0xC00, &show);
    }
    show.visible = 0;
    for (; i < lbl_8045E768.maxKeys; i++) {
        SendMsg(lbl_8045E768.entries[i], 0xC00, &show);
        SendMsg(lbl_8045E768.entries[i], 0x41A, &link);
        SendMsg(link.link, 0xC00, &show);
    }
}

static inline void KeyLinksShow(void) {
    ShowMsg show;
    LinkMsg link;
    int i;

    show.visible = lbl_8039F6B0.unk18;
    SendMsg(lbl_8045E768.unk50, 0xC00, &show);
    for (i = 0; i < lbl_8039F6B0.unk48; i++) {
        SendMsg(lbl_8045E768.entries[i], 0x41A, &link);
        SendMsg(link.link, 0xC00, &show);
    }
}

// Option-changed handler: pushes the new value of option `id` to the actors that use it.
extern "C" void fn_80127D80(int id) {
    switch (id) {
    case 0xA8F9C0EE:
        lbl_8045E768.unk04 = 1000.0f * lbl_8039F6B0.unk08;
        break;
    case 0x02D7303A:
        KeysShow();
        break;
    case 0x9C3599CE:
        KeyLinksShow();
        break;
    case 0x31809F6F:
        fn_80128310();
        return;
    case 0xE982E1E0:
        QuerySet(lbl_8045E768.entries[0], 0xE982E1E0, lbl_8039F6B0.unk4C);
        break;
    case 0xE90B5145:
        QuerySet(lbl_8045E768.entries[0], 0xE90B5145, lbl_8039F6B0.unk50);
        break;
    case 0x78F28F77:
        QuerySet(lbl_8045E768.entries[0], 0x78F28F77, lbl_8039F6B0.unk54);
        break;
    case 0xF0FB92DF:
        QuerySet(lbl_8045E768.entries[0], 0xF0FB92DF, lbl_8039F6B0.unk58);
        break;
    case 0x0B55C799:
        QuerySet(lbl_8045E768.unk50, 0x0B55C799, lbl_8039F6B0.unk5C);
        break;
    }
    if (lbl_804D2E38 == 0x77297F71) {
        lbl_8039F714 = lbl_8039F6B0;
    }
}

// Game-mode change: remember which of the four preset modes is active, then load the mode's
// option preset into the bot settings (custom mode 0x77297F71 restores the saved option block).
extern "C" void fn_80128310() {
    int i;

    for (i = 0; i < 4; i++) {
        if (lbl_804D2E38 == lbl_8039F778[i]) {
            lbl_804D4CE0 = i;
            break;
        }
    }
    switch (lbl_804D2E38) {
    case 0x77297F71:
        BotQuerySet(0x4B000000, 0xE905AA02, lbl_8039F714.unk00);
        BotQuerySet(0x4B000000, 0xA887EF89, lbl_8039F714.unk04);
        BotQuerySet(0x4B000000, 0xBDEDC248, lbl_8039F714.unk14);
        BotQuerySet(0x4B000000, 0xFBFD67C2, lbl_8039F714.unk10);
        BotQuerySet(0x4B000000, 0x6E9F5FB8, lbl_8039F714.unk0C);
        BotQuerySet(0x4B000000, 0xC291B32D, lbl_8039F714.unk1C);
        BotQuerySet(0x4B000000, 0x9C3599CE, lbl_8039F714.unk18);
        BotQuerySet(0x4B000000, 0x0E1CEE7E, lbl_8039F714.unk20);
        BotQuerySet(0x4B000000, 0xA267AD6C, fn_800FD3EC());
        BotQuerySet(0x4B000000, 0xE90B5145, lbl_8039F714.unk50);
        BotQuerySet(0x4B000000, 0xF90653CA, lbl_8039F714.unk24);
        BotQuerySet(0x4B000000, 0xC18DF518, lbl_8039F714.unk28);
        BotQuerySet(0x4B000000, 0x001512C7, lbl_8039F714.unk2C);
        BotQuerySet(0x4B000000, 0x2D88B734, 1);
        BotQuerySet(0x4B000000, 0xC355E8EE, lbl_8039F714.unk3C);
        BotQuerySet(0x4B000000, 0x896F8C7F, 0);
        BotQuerySet(0x4B000000, 0xE2A324C4, 0);
        break;
    case 0xC00D5BD1:
        BotQuerySet(0x4B000000, 0xE905AA02, 15);
        BotQuerySet(0x4B000000, 0xA887EF89, 1);
        BotQuerySet(0x4B000000, 0xBDEDC248, 0);
        BotQuerySet(0x4B000000, 0xFBFD67C2, 1);
        BotQuerySet(0x4B000000, 0x6E9F5FB8, 0);
        BotQuerySet(0x4B000000, 0xC291B32D, 0);
        BotQuerySet(0x4B000000, 0x9C3599CE, 1);
        BotQuerySet(0x4B000000, 0x0E1CEE7E, 1);
        BotQuerySet(0x4B000000, 0xE90B5145, 1);
        BotQuerySet(0x4B000000, 0xC18DF518, -1);
        BotQuerySet(0x4B000000, 0x001512C7, 1);
        BotQuerySet(0x4B000000, 0x2D88B734, 1);
        BotQuerySet(0x4B000000, 0xC355E8EE, 1);
        BotQuerySet(0x4B000000, 0x896F8C7F, 0);
        BotQuerySet(0x4B000000, 0xE2A324C4, 0);
        break;
    case 0xF34BFDA9:
        BotQuerySet(0x4B000000, 0xE905AA02, 15);
        BotQuerySet(0x4B000000, 0xA887EF89, 1);
        BotQuerySet(0x4B000000, 0xBDEDC248, 0);
        BotQuerySet(0x4B000000, 0xFBFD67C2, 1);
        BotQuerySet(0x4B000000, 0x6E9F5FB8, 1);
        BotQuerySet(0x4B000000, 0xC291B32D, 0);
        BotQuerySet(0x4B000000, 0x9C3599CE, 0);
        BotQuerySet(0x4B000000, 0x0E1CEE7E, 1);
        BotQuerySet(0x4B000000, 0xE90B5145, 0);
        BotQuerySet(0x4B000000, 0xC18DF518, -1);
        BotQuerySet(0x4B000000, 0x001512C7, 1);
        BotQuerySet(0x4B000000, 0x2D88B734, 1);
        BotQuerySet(0x4B000000, 0xC355E8EE, 1);
        BotQuerySet(0x4B000000, 0x896F8C7F, 0);
        BotQuerySet(0x4B000000, 0xE2A324C4, 0);
        break;
    case 0xBE3C4734:
        BotQuerySet(0x4B000000, 0xE905AA02, 15);
        BotQuerySet(0x4B000000, 0xA887EF89, 1);
        BotQuerySet(0x4B000000, 0xBDEDC248, 0);
        BotQuerySet(0x4B000000, 0xFBFD67C2, 1);
        BotQuerySet(0x4B000000, 0x6E9F5FB8, 0);
        BotQuerySet(0x4B000000, 0xC291B32D, 0);
        BotQuerySet(0x4B000000, 0x9C3599CE, 1);
        BotQuerySet(0x4B000000, 0x0E1CEE7E, 1);
        BotQuerySet(0x4B000000, 0xE90B5145, 0);
        BotQuerySet(0x4B000000, 0xC18DF518, -1);
        BotQuerySet(0x4B000000, 0x001512C7, 1);
        BotQuerySet(0x4B000000, 0x2D88B734, 1);
        BotQuerySet(0x4B000000, 0xC355E8EE, 1);
        BotQuerySet(0x4B000000, 0x896F8C7F, 0);
        BotQuerySet(0x4B000000, 0xE2A324C4, 0);
        break;
    }
}

int BotQuerySet(int target, u32 hash, int value) {
    return QuerySet(target, hash, value);
}
