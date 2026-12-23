// u_802154B0.cpp: front-end menus (0x802154B0-0x80221100): the pause/options/controls/debug menus, menu
// item helpers and the menu input state. Names are descriptive guesses; the code is matched against the
// retail DOL.

#include <dolphin/gx.h>

// From a shared header: names of the ghost actions (the table itself is unused here).
static const char* sActionNames[] = {
    "POSSESS", "GHOSTACTION", "SLIP", "HIJACK", "HOSTACTION", "EXCHANGE", "H_HIJACK", "TALK", "SCAN",
};
// Unreferenced in the DOL (no pointer to it survives); kept for its pool slot before "MainMenu".
static const char* sLoadingText = "Loading...";
const char* lbl_804D3458 = "MainMenu";

void* VAlloc(int size);
u32 StrFindKeySkip(u32 key);
unsigned long AssetFind(unsigned long type, unsigned long name);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);

struct MenuItem;
struct MenuOps;
struct MenuLabel;
struct MenuButtonC;

// A menu entry (button/toggle/slider state shared by the menu screens).
struct MenuItemBase {
    u32 flags;     // 0x00 (bit 0 enabled, bit 16 pressed)
    int arg0;      // 0x04
    int arg1;      // 0x08
    int arg2;      // 0x0c
    int arg3;      // 0x10
    float hold0;   // 0x14
    float hold;    // 0x18
};

struct MenuItem : MenuItemBase {
    virtual void draw(int alpha);
    virtual void v1();
    virtual void tick(float dt);
    virtual int canFocus();          // vtable offset 0x14
    virtual void defocus();          // 0x18
    virtual void layout();           // 0x1c
    virtual void select();           // 0x20
    virtual void activate(int flag); // vtable offset 0x24
    virtual void open();             // 0x28
    virtual void close();            // vtable offset 0x2c
    MenuItem(int a, int b, int c, int d);
    static void* operator new(unsigned long size) { return VAlloc(size); }
};

// The menu screen that is currently shown.
struct MenuScreen {
    u8 unk0[0x50];   // 0x000
    u32 flags50;     // 0x050 (0x800000: the pause menu may not open)
    u8 unk54[0x254 - 0x54];
    u32 flag254;     // 0x254
    u8 unk258[0x584 - 0x258];
    u32 flag584;     // 0x584
    int count588;    // 0x588
    int bit58c;      // 0x58c
    u8 unk590[0x14a8 - 0x590];
    int handle14a8;  // 0x14a8
};

// Menu item classes: each adds its own callback and argument after the common head.
struct MenuButtonA : MenuItem {
    void (*onPress)(int); // 0x20
    int arg;              // 0x24

    // A shortcut-only button (built inline twice in fn_80217C3C).
    MenuButtonA(int x, int y, int w, int h, void (*f)(int), int a) : MenuItem(x, y, w, h) {
        onPress = f;
        arg = a;
        flags &= ~1;
    }
};
// Items drawn as one texture (vtable lbl_803BC8B0, drawn by fn_8021FBCC).
struct MenuButtonB : MenuItem {
    int tex;              // 0x20
    float scale;          // 0x24
    void (*onPress)(int); // 0x28
    int arg;              // 0x2c

    MenuButtonB(int x, int y, int w, int h, u32 name) : MenuItem(x, y, w, h) {
        scale = 1.0f;
        tex = AssetFind(0xF2E2BEB8, name);
        onPress = 0;
        arg = 0;
    }
};
struct MenuButtonC : MenuItem {
    u8 unk20[0xc];
    void (*onPress)(int); // 0x2c
    int arg;              // 0x30
};
// A slider: a caption with a bar below it (drawn by fn_8021F454).
struct MenuButtonD : MenuItem {
    float scale;               // 0x20
    u8 kind;                   // 0x24
    u8 style;                  // 0x25
    char text[0x1e];           // 0x26
    void (*onPress)(int, int); // 0x44
    int (*value)(int);         // 0x48 (percent of the bar)
    int arg;                   // 0x4c

    MenuButtonD(int x, int y, int w, int h, u8 k, const char* t, void (*f)(int, int), int (*g)(int), int a)
        : MenuItem(x, y, w, h) {
        scale = 1.0f;
        onPress = f;
        value = g;
        arg = a;
        kind = k;
        strcpy(text, t);
        strcat(text, "          ");
        style = 2;
    }
    // The caption from a key hash. Evidence: in fn_8021B6E8 the first slider looks its text up after the fields
    // are stored, the other two before the constructor.
    MenuButtonD(int x, int y, int w, int h, u8 k, u32 key, void (*f)(int, int), int (*g)(int), int a)
        : MenuItem(x, y, w, h) {
        scale = 1.0f;
        onPress = f;
        value = g;
        arg = a;
        kind = k;
        strcpy(text, (const char*)StrFindKeySkip(key));
        strcat(text, "          ");
        style = 2;
    }
};
// A sprite button whose picture is picked from a list by the selector (spriteCount is left to VAlloc).
struct MenuButtonE : MenuButtonB {
    int sprites[12];            // 0x30
    int spriteCount;            // 0x60
    float unk64;                // 0x64
    void (*onChange)(int, int); // 0x68
    int (*select)(int arg);     // 0x6c

    MenuButtonE(int x, int y, int w, int h, u32 name, int (*get)(int)) : MenuButtonB(x, y, w, h, name) {
        unk64 = 1.0f;
        onChange = 0;
        select = get;
        arg = 0;
    }
    // Same shape as MenuKeyListAdd (the count is tested before the asset is looked up).
    void AddSprite(u32 name);
};
struct MenuButtonF : MenuItem {
    u8 unk20[0x10];
    int arg;                   // 0x30
    u8 unk34[0x3c];
    void (*onPress)(int, int); // 0x70
};
struct MenuOps {
    u8 unk0[0x24];
    void (*activate)(MenuItem* item, int flag); // 0x24
    u8 unk28[4];
    void (*close)(MenuItem* item);              // 0x2c
};

// Message block of the menu command message (0xC14).
struct MenuMsgData {
    u8 unk0[8];
    u32 target; // 0x08
    int key;    // 0x0c
};

// A menu page: owned strings plus up to five (label, id) shortcut pairs.
struct MenuPage {
    MenuItem* items[20]; // 0x00
    int itemCount;    // 0x50
    int cursor;       // 0x54
    struct {
        void* label;
        int id;
    } pairs[5];       // 0x58
    int pairCount;    // 0x80
    int minFree;      // 0x84
    void (*tick)(int, float); // 0x88 (pad, frame time)
    void (*draw)(int, int); // 0x8c (the page's own picture)
    void (*onOpen)(int);  // 0x90
    void (*onClose)(int); // 0x94
    int unk98;
    void* callback;   // 0x9c
    int unka0;        // 0xa0
    int state;        // 0xa4
    int unka8;        // 0xa8 (page is open)
    int timer;        // 0xac
    int unkb0;        // 0xb0
    int unkb4;        // 0xb4
    MenuLabel* title; // 0xb8
    MenuButtonC* okButton;     // 0xbc
    MenuButtonC* cancelButton; // 0xc0
    int unkc4;                 // 0xc4

    MenuPage();
};

inline void MenuButtonE::AddSprite(u32 name) {
    if (spriteCount < 12) {
        sprites[spriteCount] = AssetFind(0xF2E2BEB8, name);
        spriteCount++;
    }
}

// The menu pages, in .bss order. The page builders address them from one base register, so they are defined
// here. lbl_8049E688/E750/E8E0/EA70/ED90 are only reached through that base.
MenuPage lbl_8049E2A0;
MenuPage lbl_8049E368;
MenuPage lbl_8049E430;
MenuPage lbl_8049E4F8;
MenuPage lbl_8049E5C0;
MenuPage lbl_8049E688;
MenuPage lbl_8049E750;
MenuPage lbl_8049E818;
MenuPage lbl_8049E8E0;
MenuPage lbl_8049E9A8;
MenuPage lbl_8049EA70;
MenuPage lbl_8049EB38;
MenuPage lbl_8049EC00;
MenuPage lbl_8049ECC8;
MenuPage lbl_8049ED90;
// The stack of open pages (lbl_804D345C is its top); reached through the same base register.
MenuPage* lbl_8049EE58[4];

// A label item: text plus three user words.
struct MenuLabel : MenuItem {
    const char* text; // 0x20
    u8 kind;          // 0x24
    u8 style;         // 0x25
    u8 pad26[2];
    float scale;      // 0x28
    int arg0;         // 0x2c
    int arg1;         // 0x30
    int arg2;         // 0x34

    // Same fields as MenuLabelInit (an inline constructor: retail folds the "<missing string>" choice at
    // fn_802177F4's constant text without pooling the literal there).
    MenuLabel(int x, int y, int w, int h, u8 k, const char* t, int a, int b, int c) : MenuItem(x, y, w, h) {
        kind = k;
        style = 2;
        scale = 1.0f;
        text = t ? t : "<missing string>";
        arg0 = a;
        arg1 = b;
        arg2 = c;
    }
    MenuLabel(int x, int y, int w, int h, u8 k, u32 key, int a, int b, int c);
    // Label over a text that is not terminated: len characters are drawn (flag 0x8000). Evidence: the page
    // builders set the flag inside the null check of operator new, so it is part of the constructor.
    MenuLabel(int x, int y, int w, int h, u8 k, const char* t, u32 len);
};

// A choice line: a label (left as "<missing string>") with a title, up to twelve value texts and the value's
// getter and setter.
struct MenuKeyList : MenuLabel {
    const char* title;          // 0x38
    const char* keys[12];       // 0x3c
    int keyCount;               // 0x6c
    void (*onChange)(int, int); // 0x70
    int (*value)(int);          // 0x74

    MenuKeyList(int x, int y, int w, int h, u8 k, const char* t, void (*f)(int, int), int (*g)(int))
        : MenuLabel(x, y, w, h, k, (const char*)0, 0, 0, 0) {
        title = t;
        onChange = f;
        value = g;
        arg1 = 0;
        keyCount = 0;
    }
    MenuKeyList(int x, int y, int w, int h, u8 k, u32 key, void (*f)(int, int), int (*g)(int))
        : MenuLabel(x, y, w, h, k, (const char*)0, 0, 0, 0) {
        title = (const char*)StrFindKeySkip(key);
        onChange = f;
        value = g;
        arg1 = 0;
        keyCount = 0;
    }
    // MenuKeyListAdd without the key lookup (the debug menu's "Off"/"On").
    void AddText(const char* t) {
        if (keyCount < 12) {
            keys[keyCount] = t;
            keyCount++;
        }
    }
};



extern "C" void fn_80026660(int kind, void* cb, int arg);
extern "C" void fn_80054094(int handle, int value);
extern "C" void fn_80053FEC(int handle, int value);
extern "C" void fn_80054104(int handle, int value);
extern "C" void fn_80053FD4(int handle, int value);
extern "C" int fn_802A1D04();
extern "C" void fn_8014FF94(int kind, int handle, int value);
extern "C" u32 fn_800E1BD0();
extern "C" void fn_800C6448();
int HookFalse0();
void HookNop0();
void HookNop1();
extern "C" void fn_8001BC78();
// Menu screen handler (defined after MenuEnter).
extern "C" void fn_8021E09C(MenuPage* page);
extern "C" void fn_8001BB00();
extern "C" void fn_8017BDC0();
void LevelFlagPop();
void SAMPause(int playing);
extern "C" void fn_80173DD0(int v);
extern "C" void fn_800E2300(int v);
extern "C" void fn_8013E990(float v);
extern "C" void fn_801EB060(int v);
void MenuClose();
extern "C" int fn_800498D0(MenuScreen* screen);
int ActorPlayAnim(int a, u32 hash, int b);
extern "C" void fn_80142E88();
int GunPoolFreeSize8017BA2C();
extern "C" void fn_8002FD68();
extern int lbl_804D3444;
extern int lbl_804D3448;
extern int lbl_804D3454;
extern int lbl_804D3440;
extern int lbl_804D53EC;
extern int lbl_804D3438;
int PlayerStateValue(int a, int b);
int PadFindPressedPlayer(int a, int b);
extern float lbl_804D53BC;
extern "C" float fn_800071A4();
extern "C" void fn_8000719C(float v);
extern "C" void fn_8014CEDC(int v);
void SaveCommand(int a, int b);
extern "C" int fn_802A1FA0();
void MenuReturnToMain(MenuPage* page);
const char* LevelFileName();
extern "C" int fn_80010448(int a, int b);
extern "C" void fn_80010330(int a, int b);
extern "C" void fn_801D8A68(int a);
extern "C" void fn_8010475C(int a);
extern int lbl_804D343C;
extern u32 lbl_804D53B8;
extern "C" void fn_80201260(float f, int a, int b);
int PadPressed(int pad, int a, int b);
extern "C" void FxStart(int handle, int a, int b);
extern "C" void fn_8021DCF4();
int MenuMsg(int sender, int msg, MenuMsgData* data);
extern int lbl_804D53C8;
extern GXTexObj* lbl_804D53F0; // the captured game picture behind the menu
extern "C" int SendMsg(int to, int msg, void* data);
void TextSysInit();
void GfxFbSave(int n);
void GfxFbCommit();
void GfxSetCopyFilter(int n);
extern "C" int fn_80115850(int a, int b, int c);
extern "C" void fn_801EAEAC();
// TODO (not drafted yet, 0x6EC bytes at 0x8022034C): draw the current menu screen
extern "C" void fn_8022034C(int alpha);
// Draw one menu page.
extern "C" void fn_8021E9FC(MenuPage* widget, int a, int alpha);

extern int gWideScreen;         // 0x804D4008
extern int lbl_804D345C;        // current menu selection index (also read by u_8021427C)
extern int lbl_804D3434;        // 0x804D3434
extern int lbl_804D3430;        // 0x804D3430
extern int lbl_804D53E0;        // menu active state
extern MenuScreen* lbl_804D53DC; // current screen
extern float lbl_804D53C0;      // 0x804D53C0
extern int lbl_804D53C4;        // 0x804D53C4
extern int lbl_804D53CC;        // 0x804D53CC
extern int lbl_804D53D0;        // 0x804D53D0
extern int lbl_804D53D4;        // 0x804D53D4 (also used by u_8021427C)
extern int lbl_804D53E4;        // 0x804D53E4
extern int lbl_804D53E8;        // 0x804D53E8 (not 0: the pad does not open the menu)
extern int lbl_804D53F4;        // 0x804D53F4
extern u8 lbl_803BC970[];       // menu item ops table
extern int lbl_804D344C;        // 0x804D344C
extern int lbl_804D3450;        // 0x804D3450
extern "C" void FxStart(int handle, int a, int b);
extern "C" void fn_8000F60C(int x);
extern "C" void fn_8000F874(int x);
u32 StrFindKeySkip(u32 key);
void VFree(void* p);


// MenuIsCurrent: whether a screen is the current one (0: whether any selection is set).
extern "C" int fn_80215C04(MenuScreen* screen) {
    if (lbl_804D53E0 == 0) {
        return 0;
    }
    if (screen != 0) {
        if (screen == lbl_804D53DC && lbl_804D345C > -1) {
            return 1;
        }
        return 0;
    }
    return lbl_804D345C != -1;
}

// MenuReset: clear the menu state and register the menu message handler.
extern "C" void fn_80217AFC() {
    lbl_804D53DC = 0;
    lbl_804D3434 = -1;
    lbl_804D53C0 = 0.0f;
    lbl_804D53C4 = 0;
    lbl_804D53CC = 0;
    lbl_804D53D0 = 0;
    lbl_804D3430 = 1;
    lbl_804D53D4 = 0;
    lbl_804D53E4 = 0;
    fn_80026660(0x20, (void*)MenuMsg, 0);
}

// WideScreenToggle: flip the wide-screen flag by an increment.
void WideScreenToggle(int delta) {
    gWideScreen = (gWideScreen + delta) & 1;
}

bool WideScreenIsOn() {
    return gWideScreen != 0;
}

u32 MenuScreenFlag254() {
    return lbl_804D53DC->flag254 & 1;
}

u32 MenuScreenFlag584() {
    return lbl_804D53DC->flag584 & 1;
}

int MenuScreenCount() {
    return lbl_804D53DC->count588 - 2;
}

void Fn8021E654(int value) {
    lbl_804D53F4 = value != 0;
}

extern "C" int fn_80220A38() {
    return lbl_804D53E0;
}

void MenuNop1() {
}

// MenuItemTick: count the hold timer down to zero.
void MenuItemTick(float dt, MenuItem* item) {
    item->hold = item->hold - dt;
    if (item->hold < 0.0f) {
        item->hold = 0.0f;
    }
}

void MenuNop2() {
}

extern "C" void fn_80220A6C() {
}

extern "C" void fn_80220A70() {
}

extern "C" void fn_80220A74() {
}

extern "C" void fn_80220A78() {
}

void MenuItemRelease(MenuItem* item) {
    item->flags &= ~0x10000;
    item->hold = item->hold0;
}

void MenuItemClearPress(MenuItem* item) {
    item->flags &= ~0x10000;
}

int MenuItemPress(MenuItem* item) {
    if (item->flags & 1) {
        item->flags |= 0x10000;
        return 1;
    }
    return 0;
}

// MenuItem constructor (the vtable is at lbl_803BC970).
MenuItem::MenuItem(int a, int b, int c, int d) {
    flags = 1;
    arg0 = a;
    arg1 = b;
    arg2 = c;
    arg3 = d;
    hold0 = 0.0f;
    hold = 0.0f;
}

void MenuToggleA(int delta) {
    int v = ((lbl_804D53DC->flag254 & 1) + delta) & 1;
    fn_80054094(lbl_804D53DC->handle14a8, v);
    if (fn_802A1D04() != 0) {
        fn_8014FF94(2, lbl_804D53DC->handle14a8, v);
    }
}

void MenuToggleB(int delta) {
    u32 v = fn_800E1BD0();
    v = v & (1 << lbl_804D53DC->bit58c);
    v = (-v | v) >> 31;
    v = (v + delta) & 1;
    fn_80053FEC(lbl_804D53DC->handle14a8, v);
    if (fn_802A1D04() != 0) {
        fn_8014FF94(3, lbl_804D53DC->handle14a8, v);
    }
}

u32 MenuBitState() {
    u32 v = fn_800E1BD0();
    v = v & (1 << lbl_804D53DC->bit58c);
    return (-v | v) >> 31;
}

void MenuToggleC(int delta) {
    int v = ((lbl_804D53DC->flag584 & 1) + delta) & 1;
    fn_80054104(lbl_804D53DC->handle14a8, v);
    if (fn_802A1D04() != 0) {
        fn_8014FF94(1, lbl_804D53DC->handle14a8, v);
    }
}

void MenuStepCount(int delta) {
    lbl_804D53DC->count588 += delta;
    if (lbl_804D53DC->count588 > 3) {
        lbl_804D53DC->count588 = 2;
    } else if (lbl_804D53DC->count588 < 2) {
        lbl_804D53DC->count588 = 3;
    }
    fn_80053FD4(lbl_804D53DC->handle14a8, lbl_804D53DC->count588);
    if (fn_802A1D04() != 0) {
        fn_8014FF94(0, lbl_804D53DC->handle14a8, lbl_804D53DC->count588);
    }
}

void MenuHookToggle() {
    if (HookFalse0() != 0) {
        HookNop1();
        fn_8001BC78();
    } else {
        fn_800C6448();
        HookNop0();
    }
}

int MenuHookState() {
    return HookFalse0();
}

void MenuArmWidget() {
    MenuPage* w;
    if (lbl_804D345C == -1) {
        return;
    }
    lbl_804D53D4 = 1;
    w = lbl_8049EE58[lbl_804D345C];
    w->callback = (void*)fn_8021DCF4;
    w->unka0 = 0;
    if (w->state != 1) {
        w->timer = 500;
    }
    w->state = 3;
}

void MenuScreenRun(MenuPage* page) {
    fn_8021E09C(page);
}

// MenuItemActivate: invoke the item class's activate slot when it is not held.
void MenuItemActivate(MenuItem* item) {
    if (0.0f == item->hold) {
        item->activate(1);
    }
}

// MenuPageShut: run the close hooks of a page that is open. The same block is in MenuPageClose,
// MenuPageClose2 and MenuPageCloseResetPad (written out there: through this inline they stop matching); here
// only the inline form gives retail's registers in the loop that follows.
static inline void MenuPageShut(MenuPage* page) {
    int i;
    if (page->unka8 == 1) {
        if (page->onOpen != 0) {
            page->onClose(0);
        }
        for (i = 0; i < page->itemCount; i++) {
            page->items[i]->close();
        }
        page->unka8 = 0;
    }
}

extern "C" int fn_80007138();
extern int lbl_804D53D8;

// MenuPageUpdate: run the page's open / active / closing state; returns 0 when the page is not shown.
extern "C" int fn_8021F120(MenuPage* page, float dt) {
    MenuItem** p;
    int i;

    switch (page->state) {
    case 0:
        lbl_804D53EC = 0;
        return 0;
    case 1:
        lbl_804D53EC = 1;
        if (lbl_804D53CC != 0 || lbl_804D3430 == 0) {
            if (fn_80007138() == 0) {
                if (page->tick != 0) {
                    page->tick(0, dt);
                }
                page->timer += dt;
                if (page->timer > 500.0f) {
                    page->state = 2;
                }
            } else {
                lbl_804D53D8 = 1;
            }
        }
        return 1;
    case 3:
        lbl_804D53EC = 1;
        lbl_804D53D4 = 1;
        page->timer -= dt;
        if (page->timer < 0) {
            MenuPageShut(page);
            page->state = 0;
            lbl_804D53EC = 0;
            lbl_804D53D4 = 0;
            if (page->callback != 0) {
                ((void (*)(MenuPage*))page->callback)((MenuPage*)page->unka0);
                page->callback = 0;
            }
        }
        return 1;
    case 2:
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->tick(dt);
            p++;
        }
        lbl_804D53D4 = 0;
        lbl_804D53EC = 0;
        if (page->tick != 0) {
            page->tick(0, dt);
        }
        return 1;
    }
    return 0;
}

// Show / hide the sprites of an E button.
extern "C" void fn_8021F804(MenuButtonE* b) {
    int i;
    for (i = 0; i < b->spriteCount; i++) {
        fn_8000F60C(b->sprites[i]);
    }
}

extern "C" void fn_8021F864(MenuButtonE* b) {
    int i;
    for (i = 0; i < b->spriteCount; i++) {
        fn_8000F874(b->sprites[i]);
    }
}

void MenuItemActivate2(MenuItem* item) {
    if (0.0f == item->hold) {
        item->activate(1);
    }
}

void GfxSetVtxDesc(int v);
void GfxSetMaterial(void* m);
void CubeTevOneStageTextured();
extern "C" void fn_80008D10();
void GfxSetCullMode(int mode);
void Draw2DBegin();
void Draw2DEnd();
void DrawTexQuad(int tex, float x, float y, float w, float h, u8 r, u8 g, u8 b, u8 a);

// Evidence for this helper: fn_8021F8C4 repeats the `hold < 500.0f` test right after its own one, and both
// callers multiply the alpha by a 1.0f loaded from .sdata2 (a literal 1.0f would be folded away; fn_802200A8
// has the same shape with the label's scale field).
inline void MenuItemDrawTex(MenuButtonB* item, int alpha, float scale) {
    float hold = item->hold;
    if (hold < 500.0f) {
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageTextured();
        fn_80008D10();
        GXSetAlphaUpdate(1);
        GXSetColorUpdate(1);
        GXSetZMode(0, GX_LEQUAL, 0);
        GfxSetCullMode(0);
        fn_801D8A68(8);
        Draw2DBegin();
        DrawTexQuad(item->tex, item->arg0, item->arg1, item->arg2, item->arg3, 0xF7, 0xEF, 0xDF,
                    (int)((500.0f - hold) / 500.0f * (alpha * scale)));
        Draw2DEnd();
    }
}

// Draws an E button: picks the sprite from the selector callback (-3 when none), then draws it.
extern "C" void fn_8021F8C4(MenuButtonE* b, int alpha) {
    int i;
    if (b->hold < 500.0f) {
        i = -1;
        if (b->select != 0) {
            i = b->select(b->arg);
            if (i < 0) {
                i = -1;
            } else if (i > b->spriteCount - 1) {
                i = -1;
            }
        }
        if (i > -1) {
            b->tex = b->sprites[i];
        } else {
            b->tex = -3;
        }
        MenuItemDrawTex(b, alpha, 1.0f);
    }
}

// Draws an F button's texture, fading it out over the first 500 units of its hold timer.
extern "C" void fn_8021FBCC(MenuButtonB* b, int alpha) {
    MenuItemDrawTex(b, alpha, 1.0f);
}

void MenuItemActivate3(MenuItem* item) {
    if (0.0f == item->hold) {
        item->activate(1);
    }
}

void MenuButtonDFire(MenuButtonD* b, int arg) {
    if (0.0f == b->hold && b->onPress != 0) {
        b->onPress(arg, b->arg);
        FxStart(lbl_804D3450, 0, 0);
    }
}

void MenuButtonEFire(MenuButtonE* b, int arg) {
    if (0.0f == b->hold && b->onChange != 0) {
        b->onChange(arg, b->arg);
        FxStart(lbl_804D344C, 0, 0);
    }
}

void MenuButtonFFire(MenuButtonF* b, int arg) {
    if (0.0f == b->hold && b->onPress != 0) {
        b->onPress(arg, b->arg);
        FxStart(lbl_804D344C, 0, 0);
    }
}

// Show / hide the sprite of a B button.
extern "C" void fn_8021FB30(MenuButtonB* b) {
    fn_8000F60C(b->tex);
}

extern "C" void fn_8021FB54(MenuButtonB* b) {
    fn_8000F874(b->tex);
}

void MenuButtonBFire(MenuButtonB* b) {
    if (0.0f == b->hold && b->onPress != 0) {
        b->onPress(b->arg);
        FxStart(lbl_804D344C, 0, 0);
    }
}

void MenuButtonCFire(MenuButtonC* b) {
    if (0.0f == b->hold && b->onPress != 0) {
        b->onPress(b->arg);
        FxStart(lbl_804D344C, 0, 0);
    }
}

void TextSetStyle(int r, int g, int b, int a, int font, int flags, int c, int d, int e, int f, int g2, int h);
void TextSetBox(int x, int y, int w, int h);
void TextSetFlags(int a, int b);
void TextDraw(const char* text, u32 len);
void DebugText(const char* fmt, ...);
float fn_800A1394(float angle);

// Draws a label, fading it out over the first 500 units of its hold timer; flag 0x10000 makes it pulse.
extern "C" void fn_802200A8(MenuLabel* label, int alpha) {
    int flags = 4;
    int font = 0;
    int dy = 0;
    int c = 0xDF;
    float hold = label->hold;
    if (hold < 500.0f) {
        alpha = (500.0f - hold) / 500.0f * (alpha * label->scale);
        if (label->flags & 2) {
            flags |= 1;
            dy = -0x28;
            font = 5;
            c = 0x15F;
        }
        if (label->flags & 0x10000) {
            c += (int)(32.0f * fn_800A1394(360.0f * (lbl_804D53B8 & 0x3FF) / 1023.0f));
        } else {
            c -= 0x80;
        }
        TextSetStyle((c - 0x18) & 0xFF, (c - 0x10) & 0xFF, c & 0xFF, alpha & 0xFF, label->kind + font, flags, -1, -1,
                     label->style, 0, 0, 0);
        TextSetBox(label->MenuItemBase::arg0, label->MenuItemBase::arg2, label->MenuItemBase::arg1 + dy,
                   label->arg3);
        TextSetFlags(2, 0);
        if (label->flags & 0x8000) {
            TextDraw(label->text, label->arg2);
        } else {
            DebugText(label->text);
        }
    }
}

void MenuButtonAFire(MenuButtonA* b) {
    if (0.0f == b->hold && b->onPress != 0) {
        b->onPress(b->arg);
        FxStart(lbl_804D344C, 0, 0);
    }
}

// MenuPageAdd: append an owned string (and optionally a shortcut pair) to a page.
void MenuPageAdd(MenuPage* page, void* itemp, int id) {
    MenuItem* item = (MenuItem*)itemp;
    if (page->itemCount >= 20) {
        return;
    }
    page->items[page->itemCount] = item;
    if (id != -1 && page->pairCount < 5) {
        page->pairs[page->pairCount].label = item;
        page->pairs[page->pairCount].id = id;
        page->pairCount++;
    }
    page->itemCount++;
}

// MenuPageClear: free a page's strings and reset it.
void MenuPageClear(MenuPage* page) {
    int i;
    for (i = 0; i < page->itemCount; i++) {
        VFree(page->items[i]);
    }
    page->itemCount = 0;
    page->pairCount = 0;
    page->tick = 0;
    page->draw = 0;
    page->onOpen = 0;
    page->onClose = 0;
    page->unk98 = 0;
    page->state = 0;
    page->unka8 = 0;
    page->minFree = 0;
}

// The static initialiser (__sinit) clears the fifteen pages through this constructor.
inline MenuPage::MenuPage() {
    minFree = 0;
    itemCount = 0;
    unkb4 = 0;
    MenuPageClear(this);
    unkb0 = 0;
}

// MenuPageFree: close a page and free its items. Evidence: fn_8021696C repeats this block sixteen times.
static inline void MenuPageFree(MenuPage* page) {
    MenuPageShut(page);
    MenuPageClear(page);
}

// MenuTerm: close and free every page the current mode built (see fn_802177F4).
extern "C" void fn_8021696C() {
    GfxFbSave(0);
    switch (lbl_804D53E0) {
    case 2:
        MenuPageFree(&lbl_8049E368);
        MenuPageFree(&lbl_8049E430);
        MenuPageFree(&lbl_8049E4F8);
        MenuPageFree(&lbl_8049E5C0);
        MenuPageFree(&lbl_8049E688);
        if (fn_802A1D04() != 0) {
            MenuPageFree(&lbl_8049ECC8);
        }
        MenuPageFree(&lbl_8049E750);
        MenuPageFree(&lbl_8049E818);
        MenuPageFree(&lbl_8049E8E0);
        MenuPageFree(&lbl_8049E9A8);
        MenuPageFree(&lbl_8049EA70);
        break;
    case 3:
    case 4:
        MenuPageFree(&lbl_8049E368);
        MenuPageFree(&lbl_8049E430);
        MenuPageFree(&lbl_8049E4F8);
        MenuPageFree(&lbl_8049E5C0);
        MenuPageFree(&lbl_8049E688);
        if (fn_802A1D04() != 0) {
            MenuPageFree(&lbl_8049ECC8);
        }
        MenuPageFree(&lbl_8049EB38);
        break;
    case 0:
    case 1:
        break;
    }
    lbl_804D345C = -1;
}

void GhostHintUpdate(float dt);
void GhostShotExit();
void GhostHintReset();
void GhostHintShutdown();
unsigned long AssetFind(unsigned long type, unsigned long name);
int FxFind(const char* name);
extern "C" void fn_8021D0B8();
extern "C" void fn_8021C818();
extern "C" void fn_8021C13C();
extern "C" void fn_8021B6E8();
extern "C" void fn_8021981C();
extern "C" void fn_8021AA14();
extern "C" void fn_80219260();
extern "C" void fn_80218BF8();
extern "C" void fn_80218650();
extern "C" void fn_80217C3C();
extern "C" void fn_802181EC();

// MenuInit: builds the menu pages for the current front-end mode and looks up the menu sounds.
extern "C" void fn_802177F4() {
    switch (fn_802A1D04()) {
    case 4:
        lbl_804D3434 = -1;
        lbl_804D3430 = 0;
        lbl_804D53E0 = 1;
        break;
    case 0: {
        MenuLabel* label;

        fn_8021D0B8();
        fn_8021C818();
        fn_8021C13C();
        fn_8021B6E8();
        fn_8021981C();
        fn_8021AA14();
        fn_80219260();
        fn_80218BF8();
        fn_80218650();
        label = new MenuLabel(0, 0x19A, 0x280, 0x1C2, 0x15, "", 0, 0, 0);
        label->flags &= ~1;
        label->flags |= 2;
        MenuPageAdd(&lbl_8049E9A8, label, -1);
        lbl_8049E9A8.tick = (void (*)(int, float))GhostHintUpdate;
        lbl_8049E9A8.draw = (void (*)(int, int))GhostShotExit;
        lbl_8049E9A8.onOpen = (void (*)(int))GhostHintReset;
        lbl_8049E9A8.onClose = (void (*)(int))GhostHintShutdown;
        lbl_8049E9A8.unk98 = 0;
        lbl_8049E9A8.unkb0 = 0;
        fn_802181EC();
        lbl_804D3430 = 1;
        lbl_804D345C = -1;
        lbl_804D343C = AssetFind(0xF2E2BEB8, 0x17C7B021);
        fn_8000F874(lbl_804D343C);
        lbl_804D53E0 = 2;
        break;
    }
    case 1:
    case 2:
    case 3:
        fn_8021D0B8();
        fn_8021C818();
        fn_8021C13C();
        fn_8021B6E8();
        fn_8021981C();
        fn_8021AA14();
        fn_80217C3C();
        lbl_804D3430 = 1;
        lbl_804D345C = -1;
        lbl_804D343C = AssetFind(0xF2E2BEB8, 0x17C7B021);
        fn_8000F874(lbl_804D343C);
        lbl_804D53E0 = 4;
        break;
    case 6:
    case 7:
    case 8:
        fn_8021D0B8();
        fn_8021C818();
        fn_8021C13C();
        fn_8021B6E8();
        fn_8021981C();
        fn_8021AA14();
        fn_80217C3C();
        lbl_804D3430 = 1;
        lbl_804D345C = -1;
        lbl_804D343C = AssetFind(0xF2E2BEB8, 0x17C7B021);
        fn_8000F874(lbl_804D343C);
        lbl_804D53E0 = 3;
        break;
    default:
        lbl_804D53E0 = 0;
        break;
    }
    lbl_804D3440 = FxFind("fadein");
    lbl_804D3444 = FxFind("back");
    lbl_804D3448 = FxFind("select");
    lbl_804D344C = FxFind("Toggle");
    lbl_804D3450 = FxFind("Slider");
    lbl_804D3454 = FxFind("navigate");
}

// MenuKeyListAdd: add the hash of a key name to the list.
void MenuKeyListAdd(MenuKeyList* list, u32 key) {
    const char* text = (const char*)StrFindKeySkip(key);
    if (list->keyCount < 12) {
        list->keys[list->keyCount] = text;
        list->keyCount++;
    }
}

// MenuLabelInit
void MenuLabelInit(MenuLabel* label, u8 kind, const char* text, int a, int b, int c) {
    label->kind = kind;
    label->style = 2;
    label->scale = 1.0f;
    label->text = text ? text : "<missing string>";
    label->arg0 = a;
    label->arg1 = b;
    label->arg2 = c;
}

// The label constructor the menu builders use: the text comes from a key hash (fn_80217C3C).
inline MenuLabel::MenuLabel(int x, int y, int w, int h, u8 k, u32 key, int a, int b, int c) : MenuItem(x, y, w, h) {
    MenuLabelInit(this, k, (const char*)StrFindKeySkip(key), a, b, c);
}

inline MenuLabel::MenuLabel(int x, int y, int w, int h, u8 k, const char* t, u32 len) : MenuItem(x, y, w, h) {
    MenuLabelInit(this, k, t, 0, 0, len);
    flags |= 0x8000;
}

int GhostHintDebugDraw();
void MenuMainMenu();
void MenuGotoScreen(const char* name);
extern "C" void fn_8021A15C();

// Builds the in-game menu page: level, main menu and "go to screen" labels and two hidden buttons.
extern "C" void fn_80217C3C() {
    MenuLabel* label;
    MenuButtonA* button;

    lbl_8049EB38.tick = 0;
    lbl_8049EB38.draw = (void (*)(int, int))GhostHintDebugDraw;
    lbl_8049EB38.onOpen = 0;
    lbl_8049EB38.onClose = 0;
    lbl_8049EB38.unk98 = 0;
    label = new MenuLabel(0, 0, 0x280, 0x74, 0x12, 0xFAF8B963, (int)fn_8021A15C, 0, 0);
    label->hold0 = 3000.0f;
    MenuPageAdd(&lbl_8049EB38, label, -1);
    label = new MenuLabel(0, 0, 0x280, 0x56, 0x12, 0x7BCF3935, (int)MenuMainMenu, 0, 0);
    label->hold0 = 3000.0f;
    MenuPageAdd(&lbl_8049EB38, label, -1);
    label = new MenuLabel(0, 0, 0x280, 0x38, 0x12, 0x57004844, (int)MenuGotoScreen, (int)lbl_804D3458, 0);
    label->hold0 = 3000.0f;
    MenuPageAdd(&lbl_8049EB38, label, -1);
    button = new MenuButtonA(0, 0, 0, 0, 0, 0);
    MenuPageAdd(&lbl_8049EB38, button, 2);
    button = new MenuButtonA(0, 0, 0, 0, 0, 0);
    MenuPageAdd(&lbl_8049EB38, button, 4);
}

void ExtrasMenuUpdate(float dt);
void ExtrasMenuDraw(int a, int b);
void WhiteOutInit();
void WhiteOutShutdown();
int MenuPageWatch(int pad);
void MenuSelectPage(MenuPage* page);
const char* StrFindKey(u32 key, u32* len);
extern "C" void GhostHintInput(int pad, float dt);
void GhostHintDrawText(int unused, unsigned long frame);
extern "C" void GhostHintInit(int index);
extern "C" void GhostHintFreeModelIds();
void FearObjRelease(int idx);
extern "C" void fn_801FD994(int map);
extern "C" int fn_801FDE34(int map);
extern "C" void fn_801FDF38(int pad, float dt);

// The heading of a page: a line whose text comes from a key with an explicit length. Evidence: the same
// block ends fn_80218650, fn_80218BF8 and fn_80219260, and the text pointer only stays in one register
// (no copy after StrFindKey) when it is a local of an inline function.
static inline void MenuPageAddHeading(MenuPage* page, u8 kind, u32 key) {
    u32 len;
    const char* text = StrFindKey(key, &len);
    MenuLabel* label = new MenuLabel(0, 0x14, 0x280, 0x3C, kind, text, len);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(page, label, -1);
}

// Page builder for lbl_8049EA70.
extern "C" void fn_802181EC() {
    MenuPageAdd(&lbl_8049EA70, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuArmWidget, 0), 0xD);
    MenuPageAdd(&lbl_8049EA70, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E750), 0xE);
    MenuPageAdd(&lbl_8049EA70, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E8E0), 0xF);
    MenuPageAdd(&lbl_8049EA70, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E818), 0xC);
    MenuPageAdd(&lbl_8049EA70, new MenuButtonA(0, 0, 0, 0, 0, 0), 4);
    lbl_8049EA70.tick = (void (*)(int, float))ExtrasMenuUpdate;
    lbl_8049EA70.draw = ExtrasMenuDraw;
    lbl_8049EA70.onOpen = (void (*)(int))WhiteOutInit;
    lbl_8049EA70.onClose = (void (*)(int))WhiteOutShutdown;
    lbl_8049EA70.unk98 = 1;
    lbl_8049EA70.unkb0 = 4;
}

// Page builder for lbl_8049E8E0: the ghost hints.
extern "C" void fn_80218650() {
    MenuLabel* label;

    label = new MenuLabel(0, 0x19A, 0x280, 0x1C2, 0x15, 0xA22DEE4A, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E8E0, label, -1);
    MenuPageAdd(&lbl_8049E8E0, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuArmWidget, 0), 0xF);
    MenuPageAdd(&lbl_8049E8E0, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E750), 0xE);
    MenuPageAdd(&lbl_8049E8E0, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E818), 0xC);
    MenuPageAdd(&lbl_8049E8E0, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049EA70), 0xD);
    lbl_8049E8E0.tick = GhostHintInput;
    lbl_8049E8E0.draw = (void (*)(int, int))GhostHintDrawText;
    lbl_8049E8E0.onOpen = GhostHintInit;
    lbl_8049E8E0.onClose = (void (*)(int))GhostHintFreeModelIds;
    lbl_8049E8E0.unk98 = 1;

    MenuPageAddHeading(&lbl_8049E8E0, 0xA, 0x8F9722CF);
    lbl_8049E8E0.unkb0 = 2;
    lbl_8049E8E0.minFree += 0xA000;
}

// Page builder for lbl_8049E818: the pause page watched by MenuPageWatch.
extern "C" void fn_80218BF8() {
    MenuLabel* label;

    label = new MenuLabel(0, 0x19A, 0x280, 0x1C2, 0x15, 0x92362948, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E818, label, -1);
    MenuPageAdd(&lbl_8049E818, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuArmWidget, 0), 0xC);
    MenuPageAdd(&lbl_8049E818, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E750), 0xE);
    MenuPageAdd(&lbl_8049E818, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E8E0), 0xF);
    MenuPageAdd(&lbl_8049E818, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049EA70), 0xD);

    MenuPageAddHeading(&lbl_8049E818, 0xE, 0x634835B4);
    lbl_8049E818.minFree += 0x800;
    lbl_8049E818.tick = 0;
    lbl_8049E818.draw = (void (*)(int, int))MenuPageWatch;
    lbl_8049E818.onOpen = 0;
    lbl_8049E818.onClose = 0;
    lbl_8049E818.unk98 = 0;
    lbl_8049E818.unkb0 = 3;
}

// Page builder for lbl_8049E750: the fear map.
extern "C" void fn_80219260() {
    MenuLabel* label;

    label = new MenuLabel(0, 0x19A, 0x280, 0x1C2, 0x15, 0xA94B50CA, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E750, label, -1);
    MenuPageAdd(&lbl_8049E750, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuArmWidget, 0), 0xE);
    MenuPageAdd(&lbl_8049E750, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E8E0), 0xF);
    MenuPageAdd(&lbl_8049E750, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049E818), 0xC);
    MenuPageAdd(&lbl_8049E750, new MenuButtonA(0, 0, 0, 0, (void (*)(int))MenuSelectPage, (int)&lbl_8049EA70), 0xD);
    lbl_8049E750.tick = fn_801FDF38;
    lbl_8049E750.draw = (void (*)(int, int))fn_801FDE34;
    lbl_8049E750.onOpen = fn_801FD994;
    lbl_8049E750.onClose = FearObjRelease;
    lbl_8049E750.unk98 = 0;
    lbl_8049E750.minFree += 0x200000;

    MenuPageAddHeading(&lbl_8049E750, 0xA, 0x8F9722CF);
    lbl_8049E750.minFree += 0xA000;
    lbl_8049E750.unkb0 = 1;
}

extern "C" void fn_8021A298(MenuPage* page);
extern "C" void fn_8021AE24(MenuPage* page);

// Page builder for lbl_8049E688: the pause menu. The restart and quit lines ask for a confirmation page in mode 0
// of fn_802A1D04 only.
extern "C" void fn_8021981C() {
    MenuLabel* label;
    int y = 0x17C;

    label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x51859D16, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E688, label, -1);
    y -= 0x50;
    label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0xE7838E52, (int)MenuArmWidget, 0, 0);
    MenuPageAdd(&lbl_8049E688, label, -1);
    y -= 0x28;
    label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x0201C30C, (int)MenuScreenRun, (int)&lbl_8049E5C0, 0);
    MenuPageAdd(&lbl_8049E688, label, -1);
    y -= 0x28;
    if (fn_802A1D04() == 0) {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x8DE5DA7D, (int)fn_8021AE24, (int)&lbl_8049EC00, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
    } else {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x8DE5DA7D, (int)fn_8021A15C, 0, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
    }
    y -= 0x28;
    if (fn_802A1D04() != 0) {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x7BCF3935, (int)MenuMainMenu, 0, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
        y -= 0x28;
    } else {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x51B3A95D, (int)fn_8021A298, (int)&lbl_8049ED90, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
        y -= 0x28;
    }
    if (fn_802A1D04() == 0) {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x4276E7CA, (int)fn_8021AE24, (int)&lbl_8049ECC8, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
    } else {
        label = new MenuLabel(0, y, 0x280, y + 0x28, 0x15, 0x4276E7CA, (int)MenuScreenRun, (int)&lbl_8049ECC8, 0);
        MenuPageAdd(&lbl_8049E688, label, -1);
    }
    MenuPageAddHeading(&lbl_8049E688, 0xE, 0xBD3B9829);
    lbl_8049E688.minFree += 0x2800;
}

void MenuAdjustLevel(int steps);
int MenuLevelPercent();
void VolumeAdjustA(int step);
int VolumeGetA();
void VolumeAdjustB(int step);
int VolumeGetB();
void OptionStep3(int step);
int OptionGet3();

// Page builder for lbl_8049E5C0: the options menu.
extern "C" void fn_8021B6E8() {
    MenuLabel* label;
    MenuKeyList* list;
    MenuButtonD* slider;

    label = new MenuLabel(0, 0x17C, 0x280, 0x1A4, 0x15, 0x907E5DEE, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E5C0, label, -1);
    list = new MenuKeyList(0, 0x140, 0x280, 0x168, 0x15, 0xFF502868, (void (*)(int, int))WideScreenToggle,
                           (int (*)(int))WideScreenIsOn);
    MenuKeyListAdd(list, 0xBAABCFBA);
    MenuKeyListAdd(list, 0x9ACC360D);
    MenuPageAdd(&lbl_8049E5C0, list, -1);
    slider = new MenuButtonD(0, 0x118, 0x280, 0x140, 0x15, 0x7937E73F, (void (*)(int, int))MenuAdjustLevel,
                             (int (*)(int))MenuLevelPercent, 0);
    MenuPageAdd(&lbl_8049E5C0, slider, -1);
    slider = new MenuButtonD(0, 0xF0, 0x280, 0x118, 0x15, (const char*)StrFindKeySkip(0x1E41CE02),
                             (void (*)(int, int))VolumeAdjustB, (int (*)(int))VolumeGetB, 0);
    MenuPageAdd(&lbl_8049E5C0, slider, -1);
    slider = new MenuButtonD(0, 0xC8, 0x280, 0xF0, 0x15, (const char*)StrFindKeySkip(0x9D5D9905),
                             (void (*)(int, int))VolumeAdjustA, (int (*)(int))VolumeGetA, 0);
    MenuPageAdd(&lbl_8049E5C0, slider, -1);
    list = new MenuKeyList(0, 0xA0, 0x280, 0xC8, 0x15, (const char*)StrFindKeySkip(0xB0AEF77A),
                           (void (*)(int, int))OptionStep3, (int (*)(int))OptionGet3);
    MenuKeyListAdd(list, 0x9AD94C51);
    MenuKeyListAdd(list, 0x543701E6);
    MenuKeyListAdd(list, 0x6D9807AC);
    MenuPageAdd(&lbl_8049E5C0, list, -1);
    label = new MenuLabel(0, 0x78, 0x280, 0xA0, 0x15, 0xA8D8734E, (int)MenuScreenRun, (int)&lbl_8049E430, 0);
    MenuPageAdd(&lbl_8049E5C0, label, -1);
    label = new MenuLabel(0, 0x50, 0x280, 0x78, 0x15, 0x68483F13, (int)MenuArmWidget, 0, 0);
    MenuPageAdd(&lbl_8049E5C0, label, -1);
    MenuPageAddHeading(&lbl_8049E5C0, 0xE, 0x4DC6C9F5);
    lbl_8049E5C0.minFree += 0x4800;
}

int TextLayoutMeasure(const char* text, int font);
void TextSetStyle(int r, int g, int b, int a, int font, int flags, int c, int d, int e, int f, int g2, int h);
void TextSetBox(int x, int y, int w, int h);
void TextSetFlags(int a, int b);
void DebugText(const char* fmt, ...);
float fn_800A1394(float angle);

// Draws a slider: the caption, then a bar filled to the value's percentage.
extern "C" void fn_8021F454(MenuButtonD* b, int alpha) {
    // A variable, not a literal: retail multiplies the alpha by a 1.0f loaded from .sdata2.
    float scale = 1.0f;
    float hold = b->hold;
    if (hold < 500.0f) {
        int a;
        int c = 0xDF;
        float left;
        float right;
        float fill;
        float top;
        float bottom;
        int textWidth;
        int barWidth;

        a = (500.0f - hold) / 500.0f * (alpha * scale);
        if (b->flags & 0x10000) {
            c += (int)(32.0f * fn_800A1394(360.0f * (lbl_804D53B8 & 0x3FF) / 1023.0f));
        } else {
            c -= 0x80;
        }
        TextSetStyle((c - 0x18) & 0xFF, (c - 0x10) & 0xFF, c & 0xFF, a & 0xFF, b->kind, 4, -1, -1, b->style,
                     0, 0, 0);
        TextSetBox(b->arg0, b->arg2, b->arg1, b->arg3);
        TextSetFlags(2, 0);
        DebugText(b->text);
        textWidth = TextLayoutMeasure(b->text, b->kind);
        barWidth = TextLayoutMeasure("          ", b->kind);
        right = textWidth + ((b->arg2 - b->arg0) / 2 - textWidth / 2);
        left = right - barWidth;
        if (b->value != 0) {
            float percent = b->value(b->arg) / 100.0f;
            fill = barWidth * percent + left;
        } else {
            fill = right;
        }
        top = b->arg1 + (b->arg3 - b->arg1) / 2 - ((b->kind >> 1) & 0x7F);
        bottom = top + b->kind;
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageTextured();
        fn_80008D10();
        GXSetAlphaUpdate(1);
        GXSetColorUpdate(1);
        GXSetZMode(0, GX_LEQUAL, 0);
        GfxSetCullMode(0);
        fn_801D8A68(8);
        Draw2DBegin();
        DrawTexQuad(-3, left, top, right, bottom, c - 0x18, c - 0x10, c, (int)(0.25f * a));
        DrawTexQuad(-3, left, top, fill, bottom, c - 0x18, c - 0x10, c, a);
        Draw2DEnd();
    }
}

void MenuSendValue(int value);

// Page builder for lbl_8049E4F8: the advanced controls menu.
extern "C" void fn_8021C13C() {
    MenuLabel* label;
    MenuKeyList* list;

    label = new MenuLabel(0, 0x17C, 0x280, 0x19E, 0xF, "Controls Advanced Menu", 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E4F8, label, -1);
    list = new MenuKeyList(0, 0x149, 0x280, 0x16B, 0xF, 0x58BA54E5, (void (*)(int, int))MenuToggleA,
                           (int (*)(int))MenuScreenFlag254);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8049E4F8, list, -1);
    list = new MenuKeyList(0, 0x127, 0x280, 0x149, 0xF, 0x1A7BCCE1, (void (*)(int, int))MenuToggleC,
                           (int (*)(int))MenuScreenFlag584);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8049E4F8, list, -1);
    list = new MenuKeyList(0, 0x105, 0x280, 0x127, 0xF, 0x5293A87F, (void (*)(int, int))MenuToggleB,
                           (int (*)(int))MenuBitState);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8049E4F8, list, -1);
    label = new MenuLabel(0, 0xE3, 0x280, 0x105, 0xF, "Return to Controls Menu", (int)MenuArmWidget, 0, 0);
    MenuPageAdd(&lbl_8049E4F8, label, -1);
    MenuPageAddHeading(&lbl_8049E4F8, 0xE, 0x4DC6C9F5);
    lbl_8049E4F8.minFree += 0x4800;
}

// Page builder for lbl_8049E430: the controls menu.
extern "C" void fn_8021C818() {
    MenuLabel* label;
    MenuButtonE* sprite;
    MenuKeyList* list;

    label = new MenuLabel(0, 0x186, 0x280, 0x1A8, 0xF, "Controls Menu", 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E430, label, -1);
    sprite = new MenuButtonE(0xAA, 0x84, 0x1C2, 0x1B4, 0, (int (*)(int))MenuScreenCount);
    sprite->flags &= ~1;
    sprite->flags |= 2;
    sprite->AddSprite(0xC18DBFC5);
    sprite->AddSprite(0x43DA67C1);
    MenuPageAdd(&lbl_8049E430, sprite, -1);
    lbl_8049E430.minFree += 0x30000;
    list = new MenuKeyList(0, 0x98, 0x280, 0xBA, 0xF, "Control Map", (void (*)(int, int))MenuStepCount,
                           (int (*)(int))MenuScreenCount);
    MenuKeyListAdd(list, 0x9AD6D1AA);
    MenuKeyListAdd(list, 0x49C50D66);
    MenuPageAdd(&lbl_8049E430, list, -1);
    label = new MenuLabel(0, 0x76, 0x280, 0x98, 0xF, "Advanced Options", (int)MenuScreenRun, (int)&lbl_8049E4F8,
                          0);
    MenuPageAdd(&lbl_8049E430, label, -1);
    label = new MenuLabel(0, 0x54, 0x280, 0x76, 0xF, "Return to Options Menu", (int)MenuArmWidget, 0, 0);
    MenuPageAdd(&lbl_8049E430, label, -1);
    MenuPageAddHeading(&lbl_8049E430, 0xE, 0x4DC6C9F5);
    lbl_8049E430.minFree += 0x4800;
}

// Page builder for lbl_8049E368: the debug menu.
extern "C" void fn_8021D0B8() {
    MenuLabel* label;
    MenuKeyList* list;

    label = new MenuLabel(0, 0x168, 0x280, 0x190, 0x15, "Debug Menu", 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8049E368, label, -1);
    label = new MenuLabel(0, 0x118, 0x280, 0x140, 0x15, "Warp to Start", (int)MenuSendValue, 1, 0);
    MenuPageAdd(&lbl_8049E368, label, -1);
    label = new MenuLabel(0, 0xF0, 0x280, 0x118, 0x15, "Warp to Camera", (int)MenuSendValue, 2, 0);
    MenuPageAdd(&lbl_8049E368, label, -1);
    list = new MenuKeyList(0, 0xC8, 0x280, 0xF0, 0x15, "Fly Camera", (void (*)(int, int))MenuHookToggle,
                           (int (*)(int))MenuHookState);
    list->AddText("Off");
    list->AddText("On");
    MenuPageAdd(&lbl_8049E368, list, -1);
    label = new MenuLabel(0, 0xA0, 0x280, 0xC8, 0x15, "Return to Pause Menu", (int)MenuArmWidget, 0, 0);
    MenuPageAdd(&lbl_8049E368, label, -1);
    MenuPageAddHeading(&lbl_8049E368, 0xE, 0xBD3B9829);
    lbl_8049E368.minFree += 0x2800;
}

float fn_800A1394(float angle);

// Draw the armed page if there is one, else the current screen (the block repeats six times in
// fn_80215654 and again in fn_80215B40).
static inline void MenuDrawCurrent(int widget, int alpha) {
    if (lbl_804D345C > -1 && (lbl_804D3430 == 0 || lbl_804D53CC != 0)) {
        fn_8021E9FC(lbl_8049EE58[lbl_804D345C], widget, alpha);
    } else {
        fn_8022034C(alpha);
    }
}

// Menu fade: draws the menu with the alpha of the running fade and steps the capture flags.
extern "C" void fn_80215654() {
    switch (lbl_804D53E0) {
    case 0:
        break;
    case 1:
        MenuDrawCurrent(0, 0xFF);
        break;
    case 4:
        if (lbl_804D53D0 == 1) {
            if (lbl_804D53C0 < 0.0f) {
                lbl_804D53C0 = 0.0f;
                lbl_804D53D0 = 3;
            } else if (500.0f == lbl_804D53C0) {
                lbl_804D53C4 = 0;
                lbl_804D53CC = 1;
            }
            float t = fn_800A1394(90.0f * (500.0f - lbl_804D53C0) / 500.0f);
            int alpha = (int)(255.0f * t * t);
            MenuDrawCurrent(0, alpha);
        } else if (lbl_804D53D0 == 2) {
            if (lbl_804D53C0 < 0.0f) {
                lbl_804D53D0 = 0;
                fn_8013E990(1.0f);
            } else {
                float t = fn_800A1394(90.0f * lbl_804D53C0 / 500.0f);
                int alpha = (int)(255.0f * t * t);
                MenuDrawCurrent(0, alpha);
            }
        } else if (lbl_804D53D0 == 3) {
            MenuDrawCurrent(0, 0xFF);
        }
        break;
    default:
        if (lbl_804D3430 != 0) {
            if (lbl_804D53C4 != 0) {
                if (lbl_804D53C0 < 0.0f) {
                    lbl_804D53C0 = 0.0f;
                    lbl_804D53C4 = 0;
                    lbl_804D53CC = 1;
                }
                fn_801EAEAC();
                float t = fn_800A1394(90.0f * (500.0f - lbl_804D53C0) / 500.0f);
                int alpha = (int)(255.0f * t * t);
                MenuDrawCurrent(0, alpha);
                if (lbl_804D53C4 != 0) {
                    GfxFbSave(0);
                }
            } else if (lbl_804D53D0 == 2) {
                if (lbl_804D53C0 < 0.0f) {
                    lbl_804D53D0 = 0;
                } else {
                    fn_801EAEAC();
                    float t = fn_800A1394(90.0f * lbl_804D53C0 / 500.0f);
                    int alpha = (int)(255.0f * t * t);
                    MenuDrawCurrent(0, alpha);
                }
            }
        }
        break;
    }
}

// MenuFramePrepare: capture the framebuffer when the menu opens or is resumed.
extern "C" void fn_80215A24() {
    if ((lbl_804D53E0 >= 2 || lbl_804D53E0 < 0) && lbl_804D3430 != 0) {
        if (lbl_804D53C4 != 0) {
            GfxFbSave(0);
            GfxFbCommit();
            GfxSetCopyFilter(2);
            lbl_804D53F0 = (GXTexObj*)fn_80115850(0, 1, 0);
            GfxFbSave(1);
            if (lbl_804D53E0 == 4) {
                lbl_804D53C4 = 0;
                lbl_804D53CC = 1;
            }
        } else if (lbl_804D53D0 == 2) {
            if (!(lbl_804D53C0 < 0.0f)) {
                GfxFbSave(0);
                GfxFbCommit();
                GfxSetCopyFilter(2);
                lbl_804D53F0 = (GXTexObj*)fn_80115850(0, 1, 0);
            }
        } else if (lbl_804D53C8 != 0) {
            GfxFbSave(0);
            GfxFbCommit();
            GfxSetCopyFilter(2);
            lbl_804D53F0 = (GXTexObj*)fn_80115850(0, 1, 0);
            lbl_804D53C8 = 0;
        }
    }
}

// MenuDraw: draw the current screen or widget page; returns 1 if the menu is showing.
extern "C" int fn_80215B40(int widget) {
    if ((u32)lbl_804D53E0 <= 1 || lbl_804D53E0 == 4) {
        return 0;
    } else if (lbl_804D53CC != 0 || lbl_804D53D0 == 1) {
        TextSysInit();
        if (widget != -1) {
            MenuDrawCurrent(widget, 0xFF);
            fn_801EAEAC();
        }
        return 1;
    } else {
        return 0;
    }
}

// MenuMsg: handle the menu open/close command messages.
int MenuMsg(int sender, int msg, MenuMsgData* data) {
    MenuScreen* screen[10];
    switch (msg) {
    case 0xC14:
        switch (data->key) {
        case -0x79D6369:
            if (lbl_804D53E0 == 4 || lbl_804D53E0 == 3) {
                lbl_804D3434 = -1;
                fn_8021E09C(&lbl_8049EB38);
                return 1;
            }
            break;
        case 0x1C19D386:
            if (lbl_804D53E0 == 2) {
                if ((int)(data->target >> 24) == 2) {
                    SendMsg(data->target, 0x400, screen);
                    lbl_804D53DC = screen[0];
                }
                lbl_804D3434 = -1;
                fn_8021E09C(&lbl_8049E9A8);
                return 1;
            }
            break;
        }
        return 0;
    }
    return 0;
}

// fn_8021DC40: close the current page and clear the selection.
extern "C" void fn_8021DC40() {
    MenuPage* page = lbl_8049EE58[lbl_804D345C];
    if (page->unkb4 != 0) {
        MenuPageClear(page);
    }
    lbl_804D345C = -1;
    MenuClose();
}

// MenuPageClose: close a page (running the item close hooks) and re-arm its widget.
void MenuPageClose(MenuPage* page) {
    MenuItem** p;
    int i;
    if (page->unka8 == 1) {
        if (page->onOpen != 0) {
            page->onClose(0);
        }
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->close();
            p++;
        }
        page->unka8 = 0;
    }
    MenuPageClear(page);
    MenuArmWidget();
}

struct MenuNameMsg {
    int unk0;
    const char* name;
    u8 unk8[16];
};

// MenuGotoScreen: ask the front end to switch to a named screen.
void MenuGotoScreen(const char* name) {
    MenuNameMsg msg;
    MenuPage* page;
    MenuPage* armed;
    msg.name = name;
    if (name == lbl_804D3458) {
        fn_80142E88();
    }
    SendMsg(0x38000000, 0x5600, &msg);
    if (lbl_804D345C != -1) {
        lbl_804D53D4 = 1;
        page = lbl_8049EE58[lbl_804D345C];
        if (page->unkb4 != 0) {
            MenuPageClear(page);
        }
        armed = lbl_8049EE58[lbl_804D345C];
        armed->callback = (void*)fn_8021DC40;
        armed->unka0 = 0;
        if (armed->state != 1) {
            armed->timer = 500;
        }
        armed->state = 3;
    }
}

void LevelLoadNames(const char* path, int* drive, char* dir, char* name, char* ext);

// The 0x5600 screen request as sent by fn_8021A15C (16 bytes on its stack).
struct MenuLevelMsg {
    int unk0;
    const char* name;
    u8 unk8[8];
};

// MenuGotoLevelScreen: ask the front end for the screen named after the current level file.
extern "C" void fn_8021A15C() {
    int drive;
    MenuLevelMsg msg;
    char dir[0x100];
    char name[0x100];
    char ext[0x100];
    MenuPage* page;
    MenuPage* armed;
    LevelLoadNames((const char*)fn_802A1FA0(), &drive, dir, name, ext);
    msg.name = name;
    if (name == lbl_804D3458) {
        fn_80142E88();
    }
    SendMsg(0x38000000, 0x5600, &msg);
    if (lbl_804D345C != -1) {
        lbl_804D53D4 = 1;
        page = lbl_8049EE58[lbl_804D345C];
        if (page->unkb4 != 0) {
            MenuPageClear(page);
        }
        armed = lbl_8049EE58[lbl_804D345C];
        armed->callback = (void*)fn_8021DC40;
        armed->unka0 = 0;
        if (armed->state != 1) {
            armed->timer = 500;
        }
        armed->state = 3;
    }
}

int SaveIsNewBest();
void MenuPageClose2(MenuPage* page);
void MenuPageCloseResetPad(MenuPage* arg);

// Builds and opens the page shown after a game result (its message depends on SaveIsNewBest).
extern "C" void fn_8021A298(MenuPage* page) {
    MenuLabel* label;
    const char* text;

    label = new MenuLabel(0, 0x17C, 0x280, 0x1A4, 0x15, 0xE61644C6, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(page, label, -1);
    if (SaveIsNewBest() != 0) {
        text = (const char*)StrFindKeySkip(0xA6A8832C);
    } else {
        text = (const char*)StrFindKeySkip(0x1F94E304);
    }
    label = new MenuLabel(0x3C, 0x12C, 0x244, 0x154, 0xE, text, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(page, label, -1);
    label = new MenuLabel(0, 0xDC, 0x280, 0x104, 0x12, 0x9268A6AF, (int)MenuPageClose2, (int)page, 0);
    MenuPageAdd(page, label, -1);
    label = new MenuLabel(0, 0xBE, 0x280, 0xE6, 0x12, 0xBAAC5799, (int)MenuPageCloseResetPad, (int)page, 0);
    MenuPageAdd(page, label, -1);
    MenuPageAddHeading(page, 0xE, 0xBD3B9829);
    page->minFree += 0x2800;
    page->unkb4 = 1;
    fn_8021E09C(page);
}

struct SysObj {
    u8 unk0[0x30];
    void (*onMsg)(int code, void* data); // 0x30
};

struct SysMsgOut {
    SysObj* obj;
    int unk4[3];
};

struct SysCall {
    SysObj* obj;
    int value;
    u8 unk8[16];
};

// MenuSendValue: send a value to the system object, then close the current page.
void MenuSendValue(int value) {
    SysMsgOut out;
    SysCall call;
    MenuPage* page;
    MenuPage* armed;
    SendMsg(0x2000000, 0x5C00, &out);
    call.obj = out.obj;
    call.value = value;
    out.obj->onMsg(0x1000, &call);
    HookNop1();
    if (lbl_804D345C != -1) {
        lbl_804D53D4 = 1;
        page = lbl_8049EE58[lbl_804D345C];
        if (page->unkb4 != 0) {
            MenuPageClear(page);
        }
        armed = lbl_8049EE58[lbl_804D345C];
        armed->callback = (void*)fn_8021DC40;
        armed->unka0 = 0;
        if (armed->state != 1) {
            armed->timer = 500;
        }
        armed->state = 3;
    }
    fn_8001BC78();
}

// MenuPageOpen: run the page's hooks the first time it is shown.
static inline void MenuPageOpen(MenuPage* page) {
    MenuItem** p;
    int i;
    if (page->state != 3) {
        page->timer = 0;
    }
    if (page->unka8 == 0) {
        if (lbl_804D53E4 == 0 && page->minFree > GunPoolFreeSize8017BA2C()) {
            fn_8002FD68();
            lbl_804D53E4 = 1;
        }
        if (page->onOpen != 0) {
            page->onOpen(0);
        }
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->open();
            p++;
        }
        page->unka8 = 1;
    }
    page->state = 1;
}

// MenuPageSetup: lay out every item and focus the first focusable one.
static inline void MenuPageSetup(MenuPage* page) {
    page->cursor = 0;
    while (page->cursor < page->itemCount) {
        page->items[page->cursor]->layout();
        page->cursor++;
    }
    page->cursor = 0;
    for (; page->cursor < page->itemCount; page->cursor++) {
        if (page->items[page->cursor]->canFocus() != 0) {
            break;
        }
    }
    if (page->cursor == page->itemCount) {
        page->cursor = -1;
    }
}

// MenuReturn: pop back to the previous page.
extern "C" void fn_8021DCF4() {
    MenuPage* prev;
    MenuPage* page = lbl_8049EE58[lbl_804D345C];
    if (page->unkb4 != 0) {
        MenuPageClear(page);
    }
    lbl_804D345C--;
    if (lbl_804D345C > -1) {
        prev = lbl_8049EE58[lbl_804D345C];
        MenuPageOpen(prev);
        FxStart(lbl_804D3444, 0, 0);
    } else {
        MenuClose();
    }
}

// MenuEnter: push a page and focus its first focusable item.
void MenuEnter(MenuPage* page) {
    lbl_804D345C++;
    lbl_8049EE58[lbl_804D345C] = page;
    MenuPageSetup(page);
    MenuPageOpen(page);
    FxStart(lbl_804D3448, 0, 0);
}

void LevelFlagPush(int flag);
extern "C" void fn_80173DF8(int v);
extern "C" int fn_802A1DAC();

// MenuOpenPage: open a page from the game (pausing it first) or push it from the current page.
extern "C" void fn_8021E09C(MenuPage* page) {
    MenuPage* cur;

    if ((lbl_804D345C != -1 || lbl_804D53D4 == 0) && lbl_804D345C < 3) {
        if (lbl_804D345C == -1 && (lbl_804D53F4 != 1 || page == &lbl_8049EB38)) {
            lbl_804D53D4 = 1;
            if (lbl_804D53D0 != 0) {
                lbl_804D53D0 = 0;
                lbl_804D53C0 = 500.0f - lbl_804D53C0;
            } else {
                lbl_804D53C0 = 500.0f;
            }
            switch (lbl_804D53E0) {
            case 1:
                lbl_804D53C4 = 0;
                break;
            case 4:
                if (fn_802A1DAC() != 3) {
                    LevelFlagPush(3);
                }
                lbl_804D53C4 = 1;
                lbl_804D53CC = 0;
                lbl_804D53D0 = 1;
                SAMPause(1);
                fn_80173DF8(0);
                fn_80173DF8(1);
                fn_80173DF8(2);
                fn_80173DF8(4);
                fn_80173DF8(6);
                fn_80173DF8(7);
                fn_80173DF8(8);
                fn_80173DF8(9);
                fn_80173DF8(0xB);
                fn_80173DF8(0xC);
                fn_80173DF8(0xD);
                fn_80173DF8(0xE);
                fn_80173DF8(0xF);
                fn_80173DF8(0x10);
                fn_80173DF8(0x11);
                fn_800E2300(1);
                break;
            default:
                if (fn_802A1DAC() != 3) {
                    LevelFlagPush(3);
                }
                lbl_804D53C4 = 1;
                lbl_804D53CC = 0;
                SAMPause(1);
                fn_80173DF8(0);
                fn_80173DF8(1);
                fn_80173DF8(2);
                fn_80173DF8(4);
                fn_80173DF8(6);
                fn_80173DF8(7);
                fn_80173DF8(8);
                fn_80173DF8(9);
                fn_80173DF8(0xB);
                fn_80173DF8(0xC);
                fn_80173DF8(0xD);
                fn_80173DF8(0xE);
                fn_80173DF8(0xF);
                fn_80173DF8(0x10);
                fn_80173DF8(0x11);
                fn_800E2300(1);
                break;
            }
            lbl_804D345C++;
            lbl_8049EE58[lbl_804D345C] = page;
            MenuPageSetup(page);
            MenuPageOpen(page);
            FxStart(lbl_804D3448, 0, 0);
        } else if (lbl_804D53F4 != 1 || page == &lbl_8049EB38) {
            lbl_804D53D4 = 1;
            cur = lbl_8049EE58[lbl_804D345C];
            cur->callback = (void*)MenuEnter;
            cur->unka0 = (int)page;
            if (cur->state != 1) {
                cur->timer = 500;
            }
            cur->state = 3;
        }
    }
}

// MenuCursorNext: move the cursor to the next focusable item (wrapping).
void MenuCursorNext(MenuPage* page) {
    int i;
    for (i = page->cursor + 1; i < page->itemCount; i++) {
        if (page->items[i]->canFocus() != 0) {
            page->items[page->cursor]->defocus();
            page->cursor = i;
            FxStart(lbl_804D3454, 0, 0);
            return;
        }
    }
    for (i = 0; i < page->cursor; i++) {
        if (page->items[i]->canFocus() != 0) {
            page->items[page->cursor]->defocus();
            page->cursor = i;
            FxStart(lbl_804D3454, 0, 0);
            return;
        }
    }
}

// Activates the focused item of a page, if any.
extern "C" void fn_8021E668(MenuPage* page, int flag) {
    if (page->cursor != -1) {
        page->items[page->cursor]->activate(flag);
    }
}

// MenuCursorPrev: move the cursor to the previous focusable item (wrapping).
void MenuCursorPrev(MenuPage* page) {
    int i;
    for (i = page->cursor - 1; i > -1; i--) {
        if (page->items[i]->canFocus() != 0) {
            page->items[page->cursor]->defocus();
            page->cursor = i;
            FxStart(lbl_804D3454, 0, 0);
            return;
        }
    }
    for (i = page->itemCount - 1; i > page->cursor; i--) {
        if (page->items[i]->canFocus() != 0) {
            page->items[page->cursor]->defocus();
            page->cursor = i;
            FxStart(lbl_804D3454, 0, 0);
            return;
        }
    }
}

// MenuPageShow: (re)open a page, optionally laying its items out first.
void MenuPageShow(MenuPage* page, int setup) {
    if (setup != 0) {
        MenuPageSetup(page);
    }
    MenuPageOpen(page);
}

// MenuReplace: replace the current page.
void MenuReplace(MenuPage* page) {
    int top = lbl_804D345C;
    MenuPage* cur;
    lbl_8049EE58[top] = page;
    cur = lbl_8049EE58[top];
    MenuPageSetup(cur);
    MenuPageOpen(cur);
    FxStart(lbl_804D3440, 0, 0);
}

// MenuSelectPage: play the page's select cue, then open it (or hand it to the current page).
void MenuSelectPage(MenuPage* page) {
    MenuPage* cur;
    switch (page->unkb0) {
    case 1:
        ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0xCB2B18BE, 0);
        break;
    case 2:
        ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x044CEF3E, 0);
        break;
    case 3:
        ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x5A7E5498, 0);
        break;
    case 4:
        ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x5A7E5498, 0);
        break;
    }
    if (lbl_804D345C > -1) {
        cur = lbl_8049EE58[lbl_804D345C];
        cur->callback = (void*)MenuReplace;
        cur->unka0 = (int)page;
        if (cur->state != 1) {
            cur->timer = 500;
        }
        cur->state = 3;
        lbl_804D53D4 = 1;
    } else {
        fn_8021E09C(page);
    }
}

// MenuAdjustLevel: step the level value by the given amount, clamped to +-0.5.
void MenuAdjustLevel(int steps) {
    float cur = fn_800071A4();
    cur = 0.05f * (float)steps + cur;
    if (cur > 0.5f) {
        cur = 0.5f;
    } else if (cur < -0.5f) {
        cur = -0.5f;
    }
    fn_8000719C(cur);
}

// MenuLevelPercent: current level as a 0-100 value.
int MenuLevelPercent() {
    return (int)(100.0f * (0.5f + fn_800071A4()));
}

// MenuMainMenu: leave to the main menu.
void MenuMainMenu() {
    MenuNameMsg msg;
    MenuPage* page;
    MenuPage* armed;
    fn_8014CEDC(1);
    msg.name = lbl_804D3458;
    if (msg.name == lbl_804D3458) {
        fn_80142E88();
    }
    SendMsg(0x38000000, 0x5600, &msg);
    if (lbl_804D345C != -1) {
        lbl_804D53D4 = 1;
        page = lbl_8049EE58[lbl_804D345C];
        if (page->unkb4 != 0) {
            MenuPageClear(page);
        }
        armed = lbl_8049EE58[lbl_804D345C];
        armed->callback = (void*)fn_8021DC40;
        armed->unka0 = 0;
        if (armed->state != 1) {
            armed->timer = 500;
        }
        armed->state = 3;
    }
}

// MenuPageClose2: same as MenuPageClose (a second page type shares the code shape).
void MenuPageClose2(MenuPage* page) {
    MenuItem** p;
    int i;
    if (page->unka8 == 1) {
        if (page->onOpen != 0) {
            page->onClose(0);
        }
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->close();
            p++;
        }
        page->unka8 = 0;
    }
    MenuPageClear(page);
    MenuArmWidget();
}

// MenuPageCloseResetPad: close hook that also resets the pad modes.
void MenuPageCloseResetPad(MenuPage* arg) {
    MenuPage* page;
    MenuItem** p;
    int i;
    SaveCommand(1, fn_802A1FA0());
    SaveCommand(6, 0);
    page = arg;
    if (page->unka8 == 1) {
        if (page->onOpen != 0) {
            page->onClose(0);
        }
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->close();
            p++;
        }
        page->unka8 = 0;
    }
    MenuPageClear(page);
    MenuArmWidget();
}

// MenuPageWatch: per-frame update of a page that closes on a button press.
int MenuPageWatch(int pad) {
    if (lbl_8049E818.state == 1) {
        fn_80201260(lbl_804D53BC, 0, 1);
    } else {
        fn_80201260(lbl_804D53BC, 0, 0);
    }
    if (PadPressed(pad, 0, 4) == 1 && lbl_804D53D4 == 0) {
        lbl_804D53D4 = 1;
        MenuArmWidget();
    }
    return 0;
}

// Page builder for lbl_8049ECC8 (only when fn_802A1D04 is not 0).
extern "C" void fn_8021AA14() {
    MenuLabel* label;

    if (fn_802A1D04() != 0) {
        label = new MenuLabel(0, 0x154, 0x280, 0x17C, 0x15, 0xDC36BA72, 0, 0, 0);
        label->flags &= ~1;
        label->flags |= 2;
        MenuPageAdd(&lbl_8049ECC8, label, -1);
        label = new MenuLabel(0, 0xDC, 0x280, 0x104, 0x15, 0x9268A6AF, (int)MenuArmWidget, 0, 0);
        MenuPageAdd(&lbl_8049ECC8, label, -1);
        label = new MenuLabel(0, 0xB4, 0x280, 0xDC, 0x15, 0xBAAC5799, (int)MenuGotoScreen, (int)lbl_804D3458, 0);
        MenuPageAdd(&lbl_8049ECC8, label, -1);
        lbl_8049ECC8.unkb4 = 0;
        MenuPageAddHeading(&lbl_8049ECC8, 0xE, 0xBD3B9829);
        lbl_8049ECC8.minFree += 0x2800;
    }
}

static inline int PairHit(int id) {
    int pad;
    u8 r;
    if (lbl_804D53EC != 0 || lbl_804D53D4 != 0) {
        return 0;
    }
    if (lbl_804D3434 > -1 && PlayerStateValue(lbl_804D3434, id) != 0) {
        r = PadPressed(lbl_804D3434, 0, id) == 1;
        return r;
    }
    pad = PadFindPressedPlayer(0, id);
    if (pad > -1 && PlayerStateValue(pad, id) != 0) {
        lbl_804D3438 = pad;
        return 1;
    }
    return 0;
}

// MenuPageInput: trigger the first shortcut pair whose button is pressed; returns 1 if one fired.
int MenuPageInput(MenuPage* page) {
    int id;
    MenuPage* w;
    int i;
    for (i = 0, w = page; i < page->pairCount; w = (MenuPage*)((u8*)w + 8), i++) {
        id = w->pairs[0].id;
        if (PairHit(id)) {
            ((MenuItem*)page->pairs[i].label)->select();
            return 1;
        }
    }
    return 0;
}

extern "C" void fn_8000706C(int a, int b);
int Fn800816B0();
int fn_80158BE0();
extern "C" MenuScreen* fn_80049840(int id);
extern "C" MenuScreen* fn_80049778(int button, int pad);
void HudTimerReset(int slot);

// MenuUpdate: runs the menu fade, opens the menu when a player asks for it, and passes the input to the page on
// top. Shortcut ids: 0 / 1 move the cursor, 5 / 6 step the focused item, 3 selects, 4 goes back, 2 closes the menu.
extern "C" void fn_80215C60(float dt) {
    MenuPage* page;
    MenuPage* armed;

    fn_8000706C(2, lbl_804D53E8);
    lbl_804D53BC = dt;
    lbl_804D53B8 += (int)dt;
    if (lbl_804D53E0 == 0) {
        return;
    }
    if (lbl_804D53E0 != 4) {
        if (lbl_804D53D0 == 0) {
            lbl_804D53C0 -= dt;
        } else if (fn_80007138() == 0) {
            if (500.0f == lbl_804D53C0) {
                lbl_804D53CC = 0;
                GfxFbSave(0);
                LevelFlagPop();
                lbl_804D53D0 = 2;
            }
            lbl_804D53C0 -= dt;
        } else {
            lbl_804D53D8 = 1;
        }
        if (lbl_804D3430 != 0 && lbl_804D53C4 != 0 && lbl_804D53C0 < 0.0f) {
            fn_801EB060(3);
        }
    } else {
        if (lbl_804D53D0 == 1 && 500.0f == lbl_804D53C0) {
            fn_801EB060(3);
        }
        if (fn_80007138() == 0) {
            lbl_804D53C0 -= dt;
        } else {
            lbl_804D53D8 = 1;
        }
    }

    if (lbl_804D345C == -1) {
        if (Fn800816B0() != -1) {
            return;
        }
        if (fn_80158BE0() != 0) {
            return;
        }
        switch (lbl_804D53E0) {
        case 3:
        case 4:
            if (lbl_804D53E8 == 0 && lbl_804D53D4 == 0) {
                lbl_804D3434 = PadFindPressedPlayer(0, 2);
            } else {
                lbl_804D3434 = -1;
            }
            if (lbl_804D3434 > -1) {
                lbl_804D53DC = fn_80049840(lbl_804D3434);
                if (lbl_804D53DC != 0 && lbl_8049E688.state == 0 && lbl_804D53D0 == 0 &&
                    !(lbl_804D53DC->flags50 & 0x800000)) {
                    lbl_804D345C = -1;
                    fn_8021E09C(&lbl_8049E688);
                }
            }
            break;
        case 2:
            lbl_804D3434 = lbl_804D53E8 == 0 ? PadFindPressedPlayer(0, 2) : -1;
            if (lbl_804D3434 > -1) {
                lbl_804D53DC = fn_80049840(lbl_804D3434);
                if (lbl_804D53DC != 0 && lbl_8049E688.state == 0 && lbl_804D53D0 == 0 &&
                    !(lbl_804D53DC->flags50 & 0x800000)) {
                    lbl_804D345C = -1;
                    fn_8021E09C(&lbl_8049E688);
                }
            } else if ((lbl_804D53DC = fn_80049778(0xC, 0x19)) != 0) {
                lbl_804D345C = -1;
                fn_8021E09C(&lbl_8049E818);
                ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x5A7E5498, 0);
                HudTimerReset(0);
            } else if ((lbl_804D53DC = fn_80049778(0xE, 0x1A)) != 0) {
                lbl_804D345C = -1;
                fn_8021E09C(&lbl_8049E750);
                ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0xCB2B18BE, 0);
                HudTimerReset(0);
            } else if ((lbl_804D53DC = fn_80049778(0xF, 0x18)) != 0) {
                lbl_804D345C = -1;
                fn_8021E09C(&lbl_8049E8E0);
                ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x044CEF3E, 0);
                HudTimerReset(0);
            } else if ((lbl_804D53DC = fn_80049778(0xD, 0x1B)) != 0) {
                lbl_804D345C = -1;
                fn_8021E09C(&lbl_8049EA70);
                ActorPlayAnim(fn_800498D0(lbl_804D53DC), 0x044CEF3E, 0);
                HudTimerReset(0);
            }
            break;
        default:
            break;
        }
        return;
    }

    fn_8021F120(lbl_8049EE58[lbl_804D345C], dt);
    if (lbl_804D345C == -1) {
        return;
    }
    if (MenuPageInput(lbl_8049EE58[lbl_804D345C]) != 0) {
        return;
    }
    if (lbl_804D53EC == 1) {
        return;
    }
    if (PairHit(1)) {
        MenuCursorNext(lbl_8049EE58[lbl_804D345C]);
    } else if (PairHit(0)) {
        MenuCursorPrev(lbl_8049EE58[lbl_804D345C]);
    } else if (PairHit(5)) {
        fn_8021E668(lbl_8049EE58[lbl_804D345C], -1);
    } else if (PairHit(6)) {
        fn_8021E668(lbl_8049EE58[lbl_804D345C], 1);
    } else if (lbl_804D53D4 != 1) {
        if (PairHit(4)) {
            MenuArmWidget();
        } else if (PairHit(3)) {
            page = lbl_8049EE58[lbl_804D345C];
            if (page->cursor != -1) {
                page->items[page->cursor]->select();
            }
        } else if (PairHit(2)) {
            if (lbl_804D345C != -1) {
                lbl_804D53D4 = 1;
                page = lbl_8049EE58[lbl_804D345C];
                if (page->unkb4 != 0) {
                    MenuPageClear(page);
                }
                armed = lbl_8049EE58[lbl_804D345C];
                armed->callback = (void*)fn_8021DC40;
                armed->unka0 = 0;
                if (armed->state != 1) {
                    armed->timer = 500;
                }
                armed->state = 3;
            }
        }
    }
}

inline void MenuQuad(f32 x0, f32 y0, f32 x1, f32 y1, u8 r, u8 g, u8 b, u8 a) {
    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
    GXPosition3f32(x0, y0, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(0.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x0, y1, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(0.0f, 1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y1, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(1.0f, 1.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(x1, y0, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(1.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
}

// MenuDimScreen: darken the screen behind the menu with a full-screen quad.
extern "C" void fn_802154B0(int alpha) {
    if (fn_80010448(lbl_804D343C, 0) == 2) {
        fn_80010330(lbl_804D343C, 0);
    }
    fn_801D8A68(8);
    fn_8010475C(lbl_804D53B8 >> 2);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    MenuQuad(0.0f, 0.0f, 1.0f, 1.0f, 0x48, 0x48, 0x48, alpha);
}

// MenuConfirmPageInit: fill in the title and the two buttons of a confirmation page.
void MenuConfirmPageInit(MenuPage* page) {
    MenuLabel* title = page->title;
    const char* text;
    if (page == &lbl_8049EC00) {
        text = (const char*)StrFindKeySkip(0x9CE42C96);
        title->text = text ? text : "<missing string>";
    } else {
        text = (const char*)StrFindKeySkip(0xE7D3A1E6);
        title->text = text ? text : "<missing string>";
    }
    MenuButtonC* ok = page->okButton;
    ok->onPress = (void (*)(int))MenuPageClose;
    ok->arg = (int)page;
    MenuButtonC* cancel = page->cancelButton;
    cancel->onPress = (void (*)(int))MenuReturnToMain;
    cancel->arg = (int)page;
}

const char* LevelFileName();
void MenuConfirmPageInit(MenuPage* page);

// Builds and opens a confirmation page (restart the level for lbl_8049EC00, quit to the main menu otherwise).
extern "C" void fn_8021AE24(MenuPage* page) {
    MenuLabel* label;
    const char* text;
    const char* name;

    if (page == &lbl_8049EC00) {
        text = (const char*)StrFindKeySkip(0x99166366);
    } else {
        text = (const char*)StrFindKeySkip(0x450C9734);
    }
    label = new MenuLabel(0, 0x17C, 0x280, 0x1A4, 0x15, text, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(page, label, -1);
    if (SaveIsNewBest() != 0) {
        text = (const char*)StrFindKeySkip(0xA6A8832C);
    } else {
        text = (const char*)StrFindKeySkip(0x1F94E304);
    }
    label = new MenuLabel(0x3C, 0x12C, 0x244, 0x154, 0xE, text, 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(page, label, -1);
    page->title = label;
    label = new MenuLabel(0, 0xDC, 0x280, 0x104, 0x12, 0x9268A6AF, (int)MenuConfirmPageInit, (int)page, 0);
    MenuPageAdd(page, label, -1);
    page->okButton = (MenuButtonC*)label;
    if (page == &lbl_8049EC00) {
        name = LevelFileName();
    } else {
        name = lbl_804D3458;
    }
    label = new MenuLabel(0, 0xBE, 0x280, 0xE6, 0x12, 0xBAAC5799, (int)MenuGotoScreen, (int)name, 0);
    MenuPageAdd(page, label, -1);
    page->cancelButton = (MenuButtonC*)label;
    MenuPageAddHeading(page, 0xE, 0xBD3B9829);
    page->minFree += 0x2800;
    page->unkb4 = 1;
    fn_8021E09C(page);
}

void GfxLoadTexObj(GXTexObj* obj, int map);
extern "C" GXTexObj* fn_80115A34(int a, int b, int c);
extern "C" void fn_80009E10();
extern "C" void fn_800097F0();
extern "C" void fn_8000FF7C();

// Draws one menu page: its picture (captured to a texture first when the items have to lie on top), then the
// items with the fade of the page timer.
extern "C" void fn_8021E9FC(MenuPage* page, int widget, int alpha) {
    GXTexObj* capture = 0;
    int fade;
    int ownPicture = 0;
    MenuItem** p;
    int i;

    if (page->timer > 0) {
        float t = fn_800A1394((float)(page->timer * 90) / 500.0f);
        fade = (int)(255.0f * t * t);
    } else {
        fade = 0;
    }
    if (page->draw != 0 && page->unk98 != 0) {
        ownPicture = 1;
    }
    if (fade != 0 && ownPicture == 0 && page->draw != 0) {
        if (lbl_804D3430 != 0) {
            GXColor color = {0, 0, 0, 0};
            GXSetCopyClear(color, 0xFFFFFF);
            fn_80115A34(1, 1, 0);
        }
        page->draw(widget, 0xFF);
        if (lbl_804D3430 != 0) {
            fn_80009E10();
            fn_801EAEAC();
            GfxSetCopyFilter(0);
            capture = fn_80115A34(1, 1, 0);
        }
    }
    switch (lbl_804D53E0) {
    case 4:
        fn_8022034C(alpha);
        if (capture != 0) {
            GfxLoadTexObj(capture, 0);
            CubeTevOneStageTextured();
            fn_801D8A68(2);
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
            MenuQuad(0.0f, 0.0f, 1.0f, 1.0f, fade, fade, fade, 0xFF);
        }
        fn_8000FF7C();
        break;
    case 1:
        break;
    default:
        if (lbl_804D3430 != 0) {
            fn_8022034C(alpha);
            if (ownPicture != 0) {
                fn_800097F0();
                page->draw(widget, fade);
            } else if (capture != 0) {
                GfxLoadTexObj(capture, 0);
                CubeTevOneStageTextured();
                fn_801D8A68(2);
                GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
                MenuQuad(0.0f, 0.0f, 1.0f, 1.0f, fade, fade, fade, 0xFF);
            }
            fn_8000FF7C();
        }
        break;
    }
    if (fade != 0) {
        p = page->items;
        for (i = 0; i < page->itemCount; i++) {
            (*p)->draw(fade);
            p++;
        }
    }
}

// MenuClose: leave the menu (state 4: resume the game, otherwise start the fade-in).
void MenuClose() {
    switch (lbl_804D53E0) {
    case 4:
        if (lbl_804D53D0 == 1) {
            lbl_804D53C0 = 500.0f - lbl_804D53C0;
        } else {
            lbl_804D53C0 = 500.0f;
        }
        if (lbl_804D53E4 != 0) {
            fn_8001BB00();
            fn_8017BDC0();
            lbl_804D53E4 = 0;
        }
        LevelFlagPop();
        SAMPause(0);
        fn_80173DD0(0);
        fn_80173DD0(1);
        fn_80173DD0(2);
        fn_80173DD0(4);
        fn_80173DD0(6);
        fn_80173DD0(7);
        fn_80173DD0(8);
        fn_80173DD0(9);
        fn_80173DD0(0xB);
        fn_80173DD0(0xC);
        fn_80173DD0(0xD);
        fn_80173DD0(0xE);
        fn_80173DD0(0xF);
        fn_80173DD0(0x10);
        fn_80173DD0(0x11);
        fn_800E2300(0);
        lbl_804D53D0 = 0;
        lbl_804D53C8 = 1;
        fn_8013E990(1.0f);
        break;
    case 1:
        break;
    default:
        if (lbl_804D53C4 != 0) {
            lbl_804D53C4 = 0;
            lbl_804D53C0 = 500.0f - lbl_804D53C0;
            LevelFlagPop();
            lbl_804D53D0 = 2;
        } else {
            lbl_804D53D0 = 1;
            lbl_804D53C0 = 500.0f;
        }
        SAMPause(0);
        fn_80173DD0(0);
        fn_80173DD0(1);
        fn_80173DD0(2);
        fn_80173DD0(4);
        fn_80173DD0(6);
        fn_80173DD0(7);
        fn_80173DD0(8);
        fn_80173DD0(9);
        fn_80173DD0(0xB);
        fn_80173DD0(0xC);
        fn_80173DD0(0xD);
        fn_80173DD0(0xE);
        fn_80173DD0(0xF);
        fn_80173DD0(0x10);
        fn_80173DD0(0x11);
        fn_800E2300(0);
        if (lbl_804D53E4 != 0) {
            fn_8001BB00();
            fn_8017BDC0();
            lbl_804D53E4 = 0;
        }
        break;
    }
    fn_801EB060(2);
    FxStart(lbl_804D3440, 0, 0);
}

// MenuReturnToMain: clear the confirmation page and go back to the main (or named) screen.
void MenuReturnToMain(MenuPage* page) {
    MenuNameMsg msg;
    MenuPage* cur;
    MenuPage* armed;
    MenuPageClear(page);
    if (page == &lbl_8049EC00) {
        msg.name = LevelFileName();
    } else {
        msg.name = lbl_804D3458;
        fn_80142E88();
    }
    SendMsg(0x38000000, 0x5601, &msg);
    if (lbl_804D345C != -1) {
        lbl_804D53D4 = 1;
        cur = lbl_8049EE58[lbl_804D345C];
        if (cur->unkb4 != 0) {
            MenuPageClear(cur);
        }
        armed = lbl_8049EE58[lbl_804D345C];
        armed->callback = (void*)fn_8021DC40;
        armed->unka0 = 0;
        if (armed->state != 1) {
            armed->timer = 500;
        }
        armed->state = 3;
    }
}

int sprintf(char* s, const char* fmt, ...);

// Draws a choice line: the title and the current value's text, then as a label.
extern "C" void fn_8021FDC4(MenuKeyList* list, int alpha) {
    char buffer[0x100];
    int i;

    if (list->hold < 500.0f) {
        i = -1;
        if (list->value != 0) {
            i = list->value(list->arg1);
            if (i < 0) {
                i = -1;
            } else if (i > list->keyCount - 1) {
                i = -1;
            }
        }
        if (i > -1) {
            sprintf(buffer, "%s: %s", list->title, list->keys[i]);
        } else {
            sprintf(buffer, "%s: <unknown>", list->title);
        }
        list->text = buffer;
        fn_802200A8(list, alpha);
    }
}

// A full-screen quad that shows the texture inset by (s, t) on each side.
inline void MenuQuadZoom(f32 s, f32 t, u8 r, u8 g, u8 b, u8 a) {
    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(s, t);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(0.0f, 1.0f, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(s, 1.0f - t);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(1.0f, 1.0f, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(1.0f - s, 1.0f - t);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(1.0f, 0.0f, 0.0f);
    GXColor4u8(r, g, b, a);
    GXTexCoord2f32(1.0f - s, t);
    GXTexCoord2f32(0.0f, 0.0f);
}

void GfxSetCullMode(int mode);

// MenuDrawBackground: the captured picture (zoomed in as the menu opens) under the dimming quad.
extern "C" void fn_8022034C(int alpha) {
    switch (lbl_804D53E0) {
    case 4:
        GfxSetVtxDesc(2);
        GfxSetMaterial(0);
        CubeTevOneStageTextured();
        fn_80008D10();
        GXSetAlphaUpdate(1);
        GXSetColorUpdate(1);
        GfxSetCullMode(0);
        fn_801D8A68(8);
        if (lbl_804D53F0 != 0) {
            GfxLoadTexObj(lbl_804D53F0, 0);
            GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
            MenuQuad(0.0f, 0.0f, 1.0f, 1.0f, 0x46, 0x50, 0x69, 0xFF);
        }
        fn_802154B0(0xFF);
        fn_8013E990((float)(0xFF - alpha) / 255.0f);
        break;
    case 1:
        break;
    default:
        if (lbl_804D3430 != 0) {
            GfxSetVtxDesc(2);
            GfxSetMaterial(0);
            CubeTevOneStageTextured();
            fn_80008D10();
            GXSetAlphaUpdate(1);
            GXSetColorUpdate(1);
            GfxSetCullMode(0);
            fn_801D8A68(8);
            if (lbl_804D53F0 != 0) {
                GfxLoadTexObj(lbl_804D53F0, 0);
                GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
                MenuQuadZoom(0.2f * alpha / 255.0f, 0.15f * alpha / 255.0f, 0x46, 0x50, 0x69, alpha);
            }
            fn_802154B0(alpha);
        }
        break;
    }
}
