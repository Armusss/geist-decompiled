// u_80142E88.cpp: the main menu behaviour ("Mainmenu Bot"): its screens (player join panels, level pickers, match
// rules, options, save slots, bot roster), and the level progress bookkeeping (zone and unlock tables, the "Z_BASE",
// "Z_Office" ... names, the host unlock count).
// Names are descriptive guesses; the code is matched against the retail DOL.

#include "game/msg.h"

typedef unsigned char u8;
typedef unsigned long u32;
typedef signed long s32;

extern "C" {
int stricmp(const char* a, const char* b);
int strcmp(const char* a, const char* b);
char* strupr(char* s);
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
}

// A ghost or host action: name, hold time and distances (the table itself is not used here).
struct ActionDef {
    const char* name;  // 0x00
    int unk04;         // 0x04
    int unk08;         // 0x08
    float unk0C;       // 0x0c
    float unk10;       // 0x10
    int unk14;         // 0x14
};

// A behaviour table entry: name and callbacks.
struct BotDef {
    const char* name;  // 0x00
    void* create;      // 0x04
    void* load;        // 0x08
    void* unload;      // 0x0c
    void* update;      // 0x10
    void* draw;        // 0x14
    void* unk18;       // 0x18
    void* unk1C;       // 0x1c
};

// A zone name and the progress flags set for it (lbl_803A5008, 22 entries).
struct ZoneFlag {
    const char* name;  // 0x00
    u32 mask;          // 0x04
};

// One unlock step (lbl_803A50B8, 17 entries).
struct UnlockEntry {
    const char* name;  // 0x00  zone it opens
    u32 flags;         // 0x04  progress flags to add
    u32 threshold;     // 0x08  count at which it unlocks
    u32 key;           // 0x0c  string key announced to the player
    int unk10;         // 0x10
};

// A level of one of the level pickers.
struct LevelName {
    const char* name;  // 0x00
    int kind;          // 0x04
    u32 pictureKey;    // 0x08
    int picture;       // 0x0c  texture found for pictureKey
    int unk10;         // 0x10
};

// A text looked up by key (StrResolveRef fills text and length in).
struct StrRef {
    const char* name;  // 0x00
    const char* text;  // 0x04
    u32 key;           // 0x08
    u32 length;        // 0x0c
};

// A setting with a list of choices.
struct SettingList {
    StrRef title;      // 0x00
    StrRef* items;     // 0x10
    int count;         // 0x14
    int selected;      // 0x18
};

// A texture looked up by key.
struct MenuTexture {
    u32 key;           // 0x00
    int texture;       // 0x04
};

struct MenuColor {
    u8 r, g, b, a;
    MenuColor(u8 red, u8 green, u8 blue, u8 alpha) : r(red), g(green), b(blue), a(alpha) {}
};

// A save slot's panel on the save screen.
struct SaveSlotPanel {
    int x;             // 0x00
    int y;             // 0x04
    int copyTo1;       // 0x08  the slots a copy of this one can go to, first choice first
    int copyTo2;       // 0x0c
    u32 titleKey;      // 0x10
    int used;          // 0x14  answer of save command 9 for the slot
};

enum { ZONE_FLAG_COUNT = 22, UNLOCK_COUNT = 17, LEVEL_NAME_COUNT = 14, PLAYER_COUNT = 4, ROSTER_COUNT = 8,
       SAVE_SLOT_COUNT = 3 };

// The first zone after the ones named after places ("RaimiAndRabbit" and on).
enum { ZONE_FLAG_PAIRS = 17 };

// What the menu keeps while a match runs (0x8046DAFC, 0xDC bytes).
struct SlotBanks {
    u32 mask;                    // 0x00: mask of valid slots
    int banks[4][PLAYER_COUNT];  // 0x04: the four settings of each player
    int unk44;                   // 0x44: menu mode (lbl_804D2ED8)
    int level[3];                // 0x48: selected level of mode 0, 1 and 2
    int botCount;                // 0x54
    int playerCount;             // 0x58
    int character[ROSTER_COUNT]; // 0x5c
    int skill[ROSTER_COUNT];     // 0x7c
    int column[ROSTER_COUNT];    // 0x9c
    int kind[ROSTER_COUNT];      // 0xbc
};

// The options being edited, as they were when the options screen opened.
struct OptionValues {
    int wideScreen;    // 0x00
    int hints;         // 0x04
    int volumeB;       // 0x08
    int volumeA;       // 0x0c
    float brightness;  // 0x10
    int option3;       // 0x14
    int toggle;        // 0x18
};

// Callbacks of a menu line: change the value by a step, read it (the argument is the line's id).
typedef void (*MenuStepFn)(int);
typedef int (*MenuGetFn)(int);

struct MenuItem;
struct MenuLabel;
struct MenuPage;
struct MenuKeyList;

void MenuLabelInit(MenuLabel* label, u8 kind, const char* text, int a, int b, int c);
void MenuKeyListAdd(MenuKeyList* list, u32 key);
void MenuPageAdd(MenuPage* page, void* item, int id);
void MenuPageClear(MenuPage* page);
void MenuPageShow(MenuPage* page, int setup);
int MenuPageInput(MenuPage* page);
void MenuCursorNext(MenuPage* page);
void MenuCursorPrev(MenuPage* page);

// Menu items (same classes as u_802154B0.cpp; their virtual functions and tables live elsewhere).
struct MenuItem {
    u32 flags;          // 0x00 (bit 0 enabled)
    int rect[4];        // 0x04
    float hold0;        // 0x14
    float hold;         // 0x18
    virtual void v0();  // table pointer at 0x1c
    MenuItem(int x0, int y0, int x1, int y1);
    static void* operator new(unsigned long size) { return VAlloc(size); }
};

// A text line.
struct MenuLabel : MenuItem {
    const char* text;   // 0x20
    u8 kind;            // 0x24
    u8 style;           // 0x25
    float scale;        // 0x28
    int arg0;           // 0x2c
    int arg1;           // 0x30
    int arg2;           // 0x34  text length
    virtual void v0();
    MenuLabel(int x0, int y0, int x1, int y1, u8 k, const char* t, int a, int b, int c) : MenuItem(x0, y0, x1, y1) {
        MenuLabelInit(this, k, t, a, b, c);
    }
    // A text with button pictures in it (StrFindKey gives its length).
    MenuLabel(int x0, int y0, int x1, int y1, u8 k, const char* t, u32 length) : MenuItem(x0, y0, x1, y1) {
        MenuLabelInit(this, k, t, 0, 0, length);
        flags |= 0x8000;
    }
};

// A line with a value picked from a list of texts.
struct MenuKeyList : MenuLabel {
    const char* caption;    // 0x38
    const char* keys[12];   // 0x3c
    int keyCount;           // 0x6c
    MenuStepFn step;      // 0x70
    MenuGetFn get;        // 0x74
    virtual void v0();
    MenuKeyList(int x0, int y0, int x1, int y1, u8 k, const char* t, MenuStepFn stepFn, MenuGetFn getFn, int id)
        : MenuLabel(x0, y0, x1, y1, k, 0, 0, 0, 0) {
        caption = t;
        step = stepFn;
        get = getFn;
        arg1 = id;
        keyCount = 0;
    }
};

// A line with a value shown as a number.
struct MenuSlider : MenuItem {
    float scale;            // 0x20
    u8 kind;                // 0x24
    u8 style;               // 0x25
    char caption[30];       // 0x26
    MenuStepFn step;      // 0x44
    MenuGetFn get;        // 0x48
    int arg;                // 0x4c
    virtual void v0();
    MenuSlider(int x0, int y0, int x1, int y1, u8 k, const char* t, MenuStepFn stepFn, MenuGetFn getFn, int a)
        : MenuItem(x0, y0, x1, y1) {
        scale = 1.0f;
        step = stepFn;
        get = getFn;
        arg = a;
        kind = k;
        strcpy(caption, t);
        strcat(caption, "          ");
        style = 2;
    }
};

// A menu page (see u_802154B0.cpp).
struct MenuPage {
    MenuItem* items[20];  // 0x00
    int itemCount;        // 0x50
    int cursor;           // 0x54
    int pairs[10];        // 0x58
    int pairCount;        // 0x80
    int minFree;          // 0x84
    int unk88[10];        // 0x88
    int unkb0;            // 0xb0
    int unkb4;            // 0xb4
    int unkb8[4];         // 0xb8
    MenuPage() {
        minFree = 0;
        itemCount = 0;
        unkb4 = 0;
        MenuPageClear(this);
        unkb0 = 0;
    }
};

const char* StrFindKey(u32 key, u32* length);
const char* StrFindKeySkip(u32 key);
void StrResolveRef(StrRef* ref);
int AssetFind(u32 table, u32 key);
int PadPressed(int pad, int a, int button);
int PadFindPressedPlayer(int a, int button);
int PadFirstPressedChannel();
int PlayerStateValue(int player, int state);
void TextBegin();
void TextSetMode(int mode);
void TextSetAlign(int align);
void TextSetColor(int r, int g, int b, int a);
void TextSetSize(int size);
void TextSetBox(int left, int right, int bottom, int top);
void TextSetFlags(int a, int b);
void TextDraw(const char* text, u32 length);
void DebugText(const char* format, ...);
void ScreenPrintf(const char* format, ...);
void GhostShotDrawSprite(int texture, int x, int y, int w, int h, u8 r, u8 g, u8 b, u8 a, float u0, float v0,
                         float u1, float v1);
void Draw2DBegin();
void Draw2DEnd();
void DrawSetTexture(int texture);
void DrawVertex(u8 r, u8 g, u8 b, u8 a, float x, float y, float u, float v);
void DrawFlush();
int SaveCommand(int command, int arg);
void SaveSetSlotName(int slot, const char* name);
int SaveGetBestLevel(int slot);
int SaveResetOptions();
int StoreCardDone();
int Fn800816B0();
int ActorPlayAnim(int id, u32 hash, int from);
int SltRelease(int handle);
void EmitterSetChannelWeight(int index, float value);
void MinigameSaveRules(int* rules);
void MinigameLoadRules(int* rules);
void MinigameSetScratch(int value);

// Option getters and setters (neighbouring units).
extern "C" {
int SendMsg(int to, int msg, void* data);
u32 OSGetSoundMode();
void FxStart(int handle, int a, int b);
int fn_8016E758();
void fn_8016E6D8(int value);
int fn_80170C30();
void fn_80170DD4(int value);
int fn_80170CBC();
void fn_80170D48(int value);
float fn_800071A4();
void fn_8000719C(float value);
void fn_80053F94(int player, int on);
void fn_80053FD4(int player, int value);
void fn_80053FEC(int player, int value);
void fn_80054094(int player, int value);
void fn_80054104(int player, int value);
void fn_801587B8(int mode);
float fn_800A1394(float angle);  // sine
int Rand();
int FxFind(const char* name);
void fn_80059E94();
float fn_800A1418(float angle);  // cosine
float fn_802A1DA4();             // time
int fn_8013ECD0(int get, QueryMsg* q);
void fn_8021E9FC(MenuPage* page, int a, int alpha);
void fn_8021E668(MenuPage* page, int step);
void fn_8021F120(MenuPage* page, float dt);
}

void OptionStep3(int step);
int OptionGet3();
void VolumeAdjustA(int step);
int VolumeGetA();
void VolumeAdjustB(int step);
int VolumeGetB();
void OptionToggle(int step);
int OptionGet();
void BrightnessAdjust(int step);
int BrightnessGet();
void WideScreenStep(int step);
int WideScreenOn();

void MinigameSetRule(int rule, int value);
void ModInfoResetCount();
void StrResolveArray(StrRef* refs, int count);
void FontRelease(int font);
void ClearSelection();

extern "C" {
int fn_80053F84(int level);
void fn_80049938(int on);
void fn_80007244(float scale);
void fn_80008790(void (*fn)(), int a, void* list);
void fn_8000F874(int tex);  // texture acquire
void fn_8000F60C(int tex);  // texture release
}

extern int gSaveLoaded;     // defined elsewhere
extern int lbl_804D2EB8;    // font of the menu, or -1
extern float lbl_804D2F0C;  // time before the join screen takes input

// This file's functions that are used before their definition.
extern "C" {
MenuColor fn_80143668(int row);
void fn_80144634();
void fn_80144A8C();
void fn_80144D8C(float dt);
void fn_80145378();
void fn_80145C78(int step);
int fn_80145D68(int id);
void fn_80145F00(float dt);
void fn_80146318(float dt);
void fn_80146738(float dt);
void fn_80146B50();
void fn_80147B18(int step, int id);
int fn_80147D5C(int id);
void fn_80147EE0();
void fn_80148218(float dt);
void fn_801484B4();
void fn_80149010(float dt);
void fn_80149AC0();
void fn_8014A27C();
void fn_8014A648(float dt);
void fn_8014AA94();
void fn_8014AE88(float dt);
void fn_8014B46C(float dt);
void fn_8014B824(float dt);
void fn_8014BB20(float dt);
void fn_8014BD5C();
void fn_8014C0C0(float dt);
void fn_8014C4BC(SettingList* a, SettingList* b, SettingList* c);
int fn_8014CC10(void* self, int msg, QueryMsg* m);
void fn_8014CF5C(void* self, int pass);
void fn_8014DCCC(int x, int y, int w, int h, int r, int g, int b, int a);
void fn_8014E46C();
void fn_8014E6C8();
void fn_8014E9DC(void* self, float dt);
void fn_8014FA70(void* self);
}

ActionDef gActionDefs[9] = {  // 0x803A4338: ghost and host actions (not referenced by this file)
    {"POSSESS", 0, 1000, 1600.0f, 3600.0f, 0},
    {"GHOSTACTION", 0, 1000, 1600.0f, 3600.0f, 0},
    {"SLIP", 0, 1000, 1600.0f, 3600.0f, 0},
    {"HIJACK", 0, 1000, 1600.0f, 3600.0f, 0},
    {"HOSTACTION", 0, 1000, 1600.0f, 4033.0f, 1},
    {"EXCHANGE", 0, 1000, 1600.0f, 3600.0f, 1},
    {"H_HIJACK", 0, 1000, 1600.0f, 3600.0f, 1},
    {"TALK", 0, 1000, 1120.0f, 3600.0f, 1},
    {"SCAN", 0, 1000, 1120.0f, 3600.0f, 1},
};

char gBuildTime[256] = "00:42:10";     // 0x803A4410: build time (not referenced by this file)

char gBuildDate[256] = "Jul  6 2005";  // 0x803A4510: build date (not referenced by this file)

int lbl_803A4610[4] = { 0, 0, 0, 0 };  // 0x803A4610: cursor on each player's join panel (0 or 1)

int lbl_803A4620[4] = { 0, 0, 0, 0 };  // 0x803A4620: cursor on each player's settings panel (0-3)

int lbl_803A4630[4] = { 0, 0, 0, 0 };  // 0x803A4630: panel state of each player (PanelState)

float gChannelWeights[3] = { 0.5f, 1.5f, 2.5f };  // 0x803A4640: weights picked by the fifth setting

BotDef lbl_803A464C = {  // 0x803A464C
    "Mainmenu Bot", (void*)fn_8014FA70, (void*)fn_8014E46C, (void*)fn_8014E6C8,
    (void*)fn_8014E9DC, (void*)fn_8014CF5C, (void*)fn_8014CC10, 0,
};

LevelName lbl_803A466C[14] = {  // 0x803A466C: story levels
    {"01A_X", 3, 0xCBF4F50E, 0, 0},
    {"01B_X", 3, 0xC03E662D, 0, 0},
    {"02A_X", 3, 0x0E081256, 0, 0},
    {"02B_X", 3, 0x552318EE, 0, 0},
    {"03A_X", 3, 0xF5BE5A90, 0, 0},
    {"MOTORCYCLE_TEST", 3, 0xFB766C61, 0, 0},
    {"03A_X_1HELIPAD", 3, 0x39EC5F16, 0, 0},
    {"03B_X", 3, 0xEA07CBAF, 0, 0},
    {"04A_X_SUMMIT", 3, 0x201B2A6D, 0, 0},
    {"04A_X", 3, 0x8AA30D51, 0, 0},
    {"04B_X", 3, 0x7EEC7E70, 0, 0},
    {"04C_X", 3, 0x7335EF8F, 0, 0},
    {"05A_X", 3, 0x1F87C012, 0, 0},
    {"LEVEL_SELECT", 3, 0x5A22C770, 0, 0},
};

StrRef lbl_803A4784[14] = {  // 0x803A4784: story level titles
    {0, 0, 0xB35EA870, 0},
    {0, 0, 0xB35EAC31, 0},
    {0, 0, 0xB35F1CCF, 0},
    {0, 0, 0xB35F2090, 0},
    {0, 0, 0xB35F912E, 0},
    {0, 0, 0x0AC25BF7, 0},
    {0, 0, 0x637AE801, 0},
    {0, 0, 0xB35F94EF, 0},
    {0, 0, 0x916A431F, 0},
    {0, 0, 0xB360058D, 0},
    {0, 0, 0xB360094E, 0},
    {0, 0, 0xB3600D0F, 0},
    {0, 0, 0xB36079EC, 0},
    {0, 0, 0xF54E75A5, 0},
};

StrRef gSlotNames[4] = {  // 0x803A4864: save slot names (debug text)
    {0, "Disabled", 0, 0},
    {0, "Slot 0", 0, 0},
    {0, "Slot 1", 0, 0},
    {0, "Slot 2", 0, 0},
};

LevelName lbl_803A48A4[12] = {  // 0x803A48A4: levels of mode 1
    {"Z_BASE", 1, 0x627170F0, 0, 1},
    {"Z_COMPLEX", 1, 0x509EA4A0, 0, 1},
    {"Z_SUBWAY", 1, 0xB243CE96, 0, 1},
    {"Z_Storage_01B", 1, 0xA2EE200D, 0, 1},
    {"Z_Medical_02B", 1, 0x468F5AC2, 0, 1},
    {"Z_Helipad", 1, 0xE87ED868, 0, 1},
    {"Z_Summit", 1, 0xA0DC1E9B, 0, 1},
    {"Z_Boss", 1, 0x561EC27A, 0, 1},
    {"Z_Catacombs", 1, 0xAE4B4997, 0, 1},
    {"Z_Arena", 0, 0xF8D86F77, 0, 1},
    {"Z_Raid", 0, 0xDC4A3EFA, 0, 1},
    {"Z_Office", 0, 0xEF03392C, 0, 1},
};

StrRef gMode1Titles[12] = {  // 0x803A4994: level titles of mode 1
    {0, 0, 0x9AD4183F, 0},
    {0, 0, 0xDC2D3862, 0},
    {0, 0, 0x5443CE9D, 0},
    {0, 0, 0xD74BDB42, 0},
    {0, 0, 0x6D4DFE84, 0},
    {0, 0, 0xD63A3F2A, 0},
    {0, 0, 0x4D8C0E99, 0},
    {0, 0, 0x9AD44CDB, 0},
    {0, 0, 0x00A0475C, 0},
    {0, 0, 0x776DE7BC, 0},
    {0, 0, 0xC1D13815, 0},
    {0, 0, 0xEE867F65, 0},
};

LevelName lbl_803A4A54[12] = {  // 0x803A4A54: levels of mode 0
    {"Z_BASE", 0, 0xF71B5ED2, 0, 1},
    {"Z_COMPLEX", 0, 0x509EA4A0, 0, 1},
    {"Z_SUBWAY", 0, 0xB243CE96, 0, 1},
    {"Z_Storage_01B", 0, 0x676806AE, 0, 1},
    {"Z_Medical_02B", 0, 0x0B094163, 0, 1},
    {"Z_Helipad", 0, 0xACF8BF09, 0, 1},
    {"Z_Summit", 0, 0x862A5FDA, 0, 1},
    {"Z_Boss", 0, 0x543A4779, 0, 1},
    {"Z_Catacombs", 0, 0x73A06478, 0, 1},
    {"Z_Arena", 0, 0xFDE822D8, 0, 1},
    {"Z_Raid", 0, 0xE4B61B79, 0, 1},
    {"Z_Office", 0, 0x8BE9F1EB, 0, 1},
};

StrRef gMode0Titles[12] = {  // 0x803A4B44: level titles of mode 0
    {0, 0, 0x9AD4183F, 0},
    {0, 0, 0xDC2D3862, 0},
    {0, 0, 0x5443CE9D, 0},
    {0, 0, 0xD74BDB42, 0},
    {0, 0, 0x6D4DFE84, 0},
    {0, 0, 0xD63A3F2A, 0},
    {0, 0, 0x4D8C0E99, 0},
    {0, 0, 0x9AD44CDB, 0},
    {0, 0, 0x00A0475C, 0},
    {0, 0, 0x776DE7BC, 0},
    {0, 0, 0xC1D13815, 0},
    {0, 0, 0xEE867F65, 0},
};

LevelName lbl_803A4C04[5] = {  // 0x803A4C04: hunt levels (mode 2)
    {"HUNT_COMBAT", 2, 0xB6E3B699, 0, 0},
    {"HUNT_DEADGARDEN", 2, 0xFC08A23E, 0, 0},
    {"HUNT_ARENA", 2, 0x69725BA2, 0, 0},
    {"HUNT_RAID", 2, 0x21FCA16F, 0, 0},
    {"HUNT_HEAVEN", 2, 0xFB93F240, 0, 0},
};

StrRef gHuntTitles[5] = {  // 0x803A4C68: level titles of the hunt mode
    {0, 0, 0xD7815FF2, 0},
    {0, 0, 0x3FDB7942, 0},
    {0, 0, 0x776DE7BC, 0},
    {0, 0, 0xC1D13815, 0},
    {0, 0, 0xF1364CC9, 0},
};

StrRef gChoiceTexts1[2] = {  // 0x803A4CB8: choice texts
    {0, 0, 0x9268A6AF, 0},
    {0, 0, 0xBAAC5799, 0},
};

StrRef gOnOffTexts[2] = {  // 0x803A4CD8: the two choices of an on/off setting
    {0, 0, 0xBAAC3221, 0},
    {0, 0, 0x9268A6CD, 0},
};

StrRef gChoiceTexts2[10] = {  // 0x803A4CF8: choice texts
    {0, 0, 0x04B90D82, 0},
    {0, 0, 0x04B90D83, 0},
    {0, 0, 0x04B90D84, 0},
    {0, 0, 0x04B90D85, 0},
    {0, 0, 0x04B90D86, 0},
    {0, 0, 0x04B90D87, 0},
    {0, 0, 0x04B90D88, 0},
    {0, 0, 0x04B90D89, 0},
    {0, 0, 0x04B90D8A, 0},
    {0, 0, 0x04B90D8B, 0},
};

StrRef gChoiceTexts3[2] = {  // 0x803A4D98: choice texts
    {0, 0, 0x9AD94C51, 0},
    {0, 0, 0x543701E6, 0},
};

StrRef gChoiceTexts4[2] = {  // 0x803A4DB8: choice texts
    {0, 0, 0xBAABCFBA, 0},
    {0, 0, 0x9ACC360D, 0},
};

StrRef gBotSkillTexts[4] = {  // 0x803A4DD8: handicap texts of a bot
    {0, 0, 0x9AD57570, 0},
    {0, 0, 0x4B6E26D5, 0},
    {0, 0, 0x9AD6D259, 0},
    {0, 0, 0x55B8C05E, 0},
};

StrRef gSetting1Texts[2] = {  // 0x803A4E18: choices of the first setting
    {0, 0, 0x9AD6D1AA, 0},
    {0, 0, 0x49C50D66, 0},
};

StrRef gCharacterTexts[17] = {  // 0x803A4E38: character texts
    {0, 0, 0xCEACFED9, 0},
    {0, 0, 0x4F578E74, 0},
    {0, 0, 0xA02887D9, 0},
    {0, 0, 0x4030C127, 0},
    {0, 0, 0xE329D21A, 0},
    {0, 0, 0x41BD76D4, 0},
    {0, 0, 0x24DE14A0, 0},
    {0, 0, 0x476BFBD2, 0},
    {0, 0, 0xCB638ED8, 0},
    {0, 0, 0x9AE4A138, 0},
    {0, 0, 0x4F5241BF, 0},
    {0, 0, 0x6432D473, 0},
    {0, 0, 0xA0233B24, 0},
    {0, 0, 0xC531C4E5, 0},
    {0, 0, 0x402B7472, 0},
    {0, 0, 0x815AD252, 0},
    {0, 0, 0xE3248565, 0},
};

StrRef gPlayerSkillTexts[5] = {  // 0x803A4F48: handicap texts of a player
    {0, 0, 0xB725265D, 0},
    {0, 0, 0xB725265C, 0},
    {0, 0, 0xC3D7E857, 0},
    {0, 0, 0xC3D7E858, 0},
    {0, 0, 0xC3D7E859, 0},
};

StrRef lbl_803A4F98[3] = {  // 0x803A4F98: choice texts
    {0, 0, 0x009A8FB9, 0},
    {0, 0, 0xC093FF5B, 0},
    {0, 0, 0x3620C423, 0},
};

StrRef gSetting5Texts[3] = {  // 0x803A4FC8: choices of the fifth setting
    {0, 0, 0x53CAE45C, 0},
    {0, 0, 0x4B6E26D5, 0},
    {0, 0, 0x3D02A7F7, 0},
};

MenuTexture gModePictures[2] = {  // 0x803A4FF8: pictures of the first setting's choices
    {0xC18DBFC5, 0},
    {0x43DA67C1, 0},
};

ZoneFlag lbl_803A5008[22] = {  // 0x803A5008: zones and their progress flags
    {"Z_BASE", 63},
    {"Z_COMPLEX", 0},
    {"Z_SUBWAY", 63},
    {"Z_Storage_01B", 0},
    {"Z_Medical_02B", 0},
    {"Z_Helipad", 0},
    {"Z_Summit", 0},
    {"Z_Boss", 0},
    {"Z_Catacombs", 0},
    {"Z_Arena", 63},
    {"Z_Raid", 63},
    {"Z_Office", 0},
    {"HUNT_COMBAT", 63},
    {"HUNT_DEADGARDEN", 0},
    {"HUNT_ARENA", 63},
    {"HUNT_RAID", 0},
    {"HUNT_HEAVEN", 0},
    {"RaimiAndRabbit", 0},
    {"TowelGirlAndBat", 0},
    {"ChefAndRat", 0},
    {"VolksAndRoach", 0},
    {"AnnaSMGAndImp", 0},
};

UnlockEntry lbl_803A50B8[17] = {  // 0x803A50B8: unlock steps
    {"Z_Office", 31, 2, 0x66F5E226, 0xD3A6F56A},
    {"Z_Storage_01B", 31, 4, 0x63C60C31, 0x8D37616D},
    {"RaimiAndRabbit", 31, 6, 0xD1EDEA6C, 0xC4EB5EA8},
    {"Z_Medical_02B", 31, 8, 0x0C28E447, 0x359A3983},
    {"TowelGirlAndBat", 31, 10, 0x7669ECE2, 0x3217BE26},
    {"Z_Helipad", 31, 12, 0x041AA8CF, 0x2D8BFE0B},
    {"ChefAndRat", 31, 14, 0x9B640DB0, 0xDD0921F4},
    {"HUNT_RAID", 31, 16, 0x9B6AC574, 0xDD0FD9B8},
    {"HUNT_DEADGARDEN", 31, 18, 0x1BB8CD46, 0xD5C52482},
    {"Z_Summit", 31, 20, 0x6E9FE397, 0xDB50F6DB},
    {"VolksAndRoach", 31, 22, 0xD22CB0B1, 0xC52A24ED},
    {"Z_COMPLEX", 31, 24, 0x0CBD2E66, 0x362E83A2},
    {"HUNT_HEAVEN", 31, 26, 0x5AF3C985, 0xC7A4DCC9},
    {"Z_Boss", 31, 28, 0x9B63B557, 0xDD08C99B},
    {"AnnaSMGAndImp", 31, 30, 0x872A57F8, 0x8BE3AA3C},
    {"Z_Catacombs", 31, 32, 0x7C133D5D, 0x0E843399},
    {"", 31, 99, 0, 0},
};

SaveSlotPanel lbl_803A520C[3] = {  // 0x803A520C: save slot panels
    {60, 200, 1, 2, 0x3EB49112, 0},
    {260, 200, 0, 2, 0x3EB49113, 0},
    {460, 200, 0, 1, 0x3EB49114, 0},
};

int lbl_803A5254[9] = { 1, 3, 5, 7, 10, 15, 20, 25, 50 };  // 0x803A5254: choices of a rule

int lbl_803A5278[11] = { 1, 3, 5, 7, 10, 15, 20, 25, 30, 50, 0 };  // 0x803A5278: choices of a rule (0: no limit)

int gColumnBase[6] = { 110, 110, 210, 355, 500, 65 };  // 0x803A52A4: panel column positions

int gRowBase[8] = { 392, 350, 308, 266, 224, 182, 140, 98 };  // 0x803A52BC: panel row positions

SettingList lbl_8046D668;                    // 0x8046D668: controls page 1
SettingList gSoloSetting2;                    // 0x8046D684: controls page 2, three settings
SettingList gSoloSetting3;                    // 0x8046D6A0
SettingList gSoloSetting4;                    // 0x8046D6BC
SettingList lbl_8046D6D8;                    // 0x8046D6D8: story level picker
SettingList lbl_8046D6F4;                    // 0x8046D6F4: save slot picker (debug)
SettingList gSettingList1[PLAYER_COUNT];      // 0x8046D710: the five settings of each player
SettingList gSettingList2[PLAYER_COUNT];      // 0x8046D780
SettingList gSettingList3[PLAYER_COUNT];      // 0x8046D7F0
SettingList gSettingList4[PLAYER_COUNT];      // 0x8046D860
SettingList gSettingList5[PLAYER_COUNT];      // 0x8046D8D0
SettingList gMode1Picker;                    // 0x8046D940: level picker of mode 1
SettingList gMode0Picker;                    // 0x8046D95C: level picker of mode 0
SettingList gHuntPicker;                    // 0x8046D978: level picker of mode 2 (hunt)
SettingList gUnusedLists[PLAYER_COUNT];      // 0x8046D994: 0x70 bytes no code of this file refers to
int gRosterCharacter[ROSTER_COUNT];              // 0x8046DA04: roster: character (0: none)
int gRosterSkill[ROSTER_COUNT];              // 0x8046DA24: roster: skill or handicap
int gRosterColumn[ROSTER_COUNT];              // 0x8046DA44: roster: column reached (2: ready)
int gRosterKind[ROSTER_COUNT];              // 0x8046DA64: roster: 0 empty, 1 player, 2 bot
int gRosterCursorColumn[PLAYER_COUNT];              // 0x8046DA84: roster cursor of each player: column (2-4)
int gRosterCursorRow[PLAYER_COUNT];              // 0x8046DA94: roster cursor of each player: row (0-7)
int lbl_8046DAA4[6];                         // 0x8046DAA4: menu sounds (MenuSound)
int gSettingValue1[PLAYER_COUNT];              // 0x8046DABC: first setting of each player
int gSettingValue2[PLAYER_COUNT];              // 0x8046DACC: second setting
int gSettingValue3[PLAYER_COUNT];              // 0x8046DADC: third setting
int gSettingValue4[PLAYER_COUNT];              // 0x8046DAEC: fourth setting
SlotBanks lbl_8046DAFC;                      // 0x8046DAFC
int gRulesBefore[4];                         // 0x8046DBD8: match rules as they were when the screen opened
int lbl_8046DBE8[4];                         // 0x8046DBE8: match rules being edited
MenuPage lbl_8046DBF8;                       // 0x8046DBF8: match rules page
OptionValues lbl_8046DCC0;                   // 0x8046DCC0
MenuPage lbl_8046DCDC;                       // 0x8046DCDC: options page

// Panel positions: 6 pixels under gRowBase. The column array has two entries more than gColumnBase; retail copies
// them too, reading the first two row positions.
int gColumnX[ROSTER_COUNT] = {  // 0x803A52DC
    gColumnBase[0], gColumnBase[1], gColumnBase[2], gColumnBase[3],
    gColumnBase[4], gColumnBase[5], gColumnBase[6], gColumnBase[7],
};
int gRowY[ROSTER_COUNT] = {  // 0x803A52FC
    gRowBase[0] - 6, gRowBase[1] - 6, gRowBase[2] - 6, gRowBase[3] - 6,
    gRowBase[4] - 6, gRowBase[5] - 6, gRowBase[6] - 6, gRowBase[7] - 6,
};

extern int lbl_804D2EB0;    // level to select on the story picker
extern int lbl_804D2EB4;    // level to select on the other pickers
extern int lbl_804D2EBC;    // current screen (MenuState)
extern int lbl_804D2EC0;    // next screen
extern int lbl_804D2EC4;    // previous screen
extern int lbl_804D2EC8;    // screen the menu starts on
extern int lbl_804D2ECC;    // save slot in use, or -1
extern int lbl_804D2EDC;
extern int lbl_804D2ED0;
extern int lbl_804D2ED4;
extern int lbl_804D2ED8;    // menu mode (0, 1, 2; 3: none)
extern int lbl_804D2EE0;    // alpha of everything drawn
extern int lbl_804D2EE4;    // colour of a line that is not selected
extern int lbl_804D2EE8;
extern int lbl_804D2EEC;
extern int lbl_804D2EF0;    // colour of the selected line (lbl_804D4DD8 is added)
extern int lbl_804D2EF4;
extern int lbl_804D2EF8;
extern int lbl_804D2EFC;    // colour of the panel behind a screen
extern int lbl_804D2F00;
extern int lbl_804D2F04;
extern int lbl_804D2F08;
extern int lbl_804D4D78;    // cursor of the first screen
extern int lbl_804D4D7C;    // cursors of the screens
extern int lbl_804D4D80;
extern int lbl_804D4D84;    // cursor of the solo settings page
extern int lbl_804D4D88;    // cursor of the story picker
extern int lbl_804D4E00;    // selected save slot
extern int lbl_804D4E04;    // what the save screen is asking
extern int lbl_804D4E08;    // colour of the selected save slot's picture
extern int lbl_804D4E0C;
extern int lbl_804D4E10;
extern int lbl_804D4E14;
extern void* lbl_804D4DB4;  // the menu actor
extern int lbl_804D4DC4;    // story level to load
extern int lbl_804D4D8C;
extern int lbl_804D4D90;
extern int lbl_804D4D94;
extern int lbl_804D4D98;
extern int lbl_804D4D9C;    // key of the roster's message, or 0
extern int lbl_804D4DA0;    // players in the roster
extern int lbl_804D4DA4;    // when set every zone counts as unlocked
extern int lbl_804D4DA8;    // the current screen has been set up
extern int lbl_804D4DAC;    // the memory card needs to be read again
extern float lbl_804D4DB0;  // screen fade time
extern int lbl_804D4DB8;    // the roster can be edited
extern int lbl_804D4DBC;    // mask of the players that joined
extern int lbl_804D4DC0;    // mask of the players that are ready
extern int lbl_804D4DC8;    // bots in the roster
extern int lbl_804D4DCC;    // the cheat was entered
extern int lbl_804D4DD0;    // buttons of the cheat entered so far
extern float lbl_804D4DD4;  // time since the first of them
extern int lbl_804D4DD8;    // pulse of the selected line's colour
extern u32 lbl_804D4DDC;    // host unlock progress count
extern int lbl_804D4DE0;
extern float lbl_804D4DE4;
extern int lbl_804D4DE8;    // the attract loop is playing
extern int lbl_804D4DEC;    // panel behind the screen: centre and size
extern int lbl_804D4DF0;
extern int lbl_804D4DF4;
extern int lbl_804D4DF8;
extern int lbl_804D4DFC;
extern float lbl_804D4E18;
extern float lbl_804D4E1C;
extern int lbl_804D5860;    // u_800DE0C4.cpp
extern int gWideScreen;     // 0x804D4008

enum MenuSound { SOUND_NAVIGATE, SOUND_SELECT, SOUND_BACK, SOUND_BUZZER, SOUND_SLIDER, SOUND_TOGGLE };

// State of a player's panel on the join screen.
enum PanelState { PANEL_OUT, PANEL_JOINED, PANEL_SETTINGS, PANEL_READY };

enum RosterKind { ROSTER_EMPTY, ROSTER_PLAYER, ROSTER_BOT };

enum { STATE_FADE = 20 };

// Fades out to another screen (the same block is repeated all over this file).
static inline void MenuGoto(int state)
{
    lbl_804D2EC4 = lbl_804D2EBC;
    lbl_804D2EC0 = state;
    lbl_804D4DB0 = 0.0f;
    lbl_804D2EBC = STATE_FADE;
}

// Sets the panel behind the screen (the same four stores are repeated by every screen's setup).
static inline void MenuSetPanel(int x, int y, int w, int h)
{
    lbl_804D4DEC = x;
    lbl_804D4DF0 = y;
    lbl_804D4DF4 = w;
    lbl_804D4DF8 = h;
}

// Text colours and sizes of a menu line (the same two blocks are repeated by every screen).
static inline void MenuTextSelected(int size)
{
    TextSetColor((lbl_804D2EF0 + lbl_804D4DD8) & 0xFF, (lbl_804D2EF4 + lbl_804D4DD8) & 0xFF,
                 (lbl_804D2EF8 + lbl_804D4DD8) & 0xFF, lbl_804D2EE0 & 0xFF);
    TextSetSize(size);
}

static inline void MenuTextNormal(int size)
{
    TextSetColor(lbl_804D2EE4 & 0xFF, lbl_804D2EE8 & 0xFF, lbl_804D2EEC & 0xFF, lbl_804D2EE0 & 0xFF);
    TextSetSize(size);
}

// Is a roster row a player? (retail keeps the answer as a word: fn_80142E9C adds to it, fn_801437D4 tests it twice)
static inline int RosterIsPlayer(int row)
{
    if (gRosterKind[row] == ROSTER_PLAYER) {
        return 1;
    }
    return 0;
}

// Asks an actor for the value named by a hash (message 0x41E); same helper as u_80125DE4.cpp.
static inline int KeyQuerySend(int* out, int target, u32 hash)
{
    QueryMsg m;
    int sent;

    m.hash = hash;
    *(int*)&m.result = 0;
    m.unk8 = 0;
    sent = SendMsg(target, 0x41E, &m);
    *out = *(int*)&m.result;
    return sent;
}

// The first unlock step that the current count has not reached yet (null when all are done).
static inline UnlockEntry* UnlockFind()
{
    int i;

    for (i = 0; i < UNLOCK_COUNT; i++) {
        if (lbl_804D4DDC < lbl_803A50B8[i].threshold) {
            return &lbl_803A50B8[i];
        }
    }
    return 0;
}

// Advances the unlock count and applies the steps passed; returns the text of the first one (0: none). Retail has
// this same block in HostUnlockName, fn_8014E9DC (twice) and fn_8014FA70.
static inline const char* UnlockAdvance(int delta)
{
    UnlockEntry* before = UnlockFind();
    UnlockEntry* after;
    UnlockEntry* e;
    u32 length;

    lbl_804D4DDC += delta;
    after = UnlockFind();
    if (before != 0 && after != 0 && after != before) {
        for (e = before; e != after; e++) {
            u32 i;

            for (i = 0; i != ZONE_FLAG_COUNT; i++) {
                if (stricmp(lbl_803A5008[i].name, e->name) == 0) {
                    lbl_803A5008[i].mask |= e->flags;
                }
            }
        }
        return StrFindKey(before->key, &length);
    }
    return 0;
}

// 0x80142E88
extern "C" void fn_80142E88()
{
    lbl_804D2ED8 = 3;
}

// 0x80142E94
extern "C" int fn_80142E94()
{
    return lbl_804D2ED8;
}

// 0x80142E9C: draws the roster screen: for each of the eight rows the slot (player or bot), the character and the
// skill or handicap, with the arrows of the column being edited, and the message at the bottom.
extern "C" void fn_80142E9C()
{
    u32 length = -1;
    int playerIcon;
    int botIcon;
    int box;
    int arrow;
    int i;

    TextBegin();
    TextSetMode(2);
    TextSetAlign(4);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(16);
    TextSetBox(0, 640, 0, 450);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0xD63BCDF8, &length), length);
    playerIcon = AssetFind(0xF2E2BEB8, 0xDAB45817);
    botIcon = AssetFind(0xF2E2BEB8, 0x8302FD71);
    box = AssetFind(0xF2E2BEB8, 0x58DFFE11);
    arrow = AssetFind(0xF2E2BEB8, 0x803C9EEE);
    for (i = 0; i < ROSTER_COUNT; i++) {
        GhostShotDrawSprite(box, gColumnX[2], gRowY[i], 145, 96, 255, 255, 255, lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
        GhostShotDrawSprite(box, gColumnX[3], gRowY[i], 145, 96, 255, 255, 255, lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
        GhostShotDrawSprite(box, gColumnX[4], gRowY[i], 145, 96, 255, 255, 255, lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    for (i = 0; i < ROSTER_COUNT; i++) {
        MenuColor color = fn_80143668(i);
        int left;

        if (gRosterKind[i] == ROSTER_PLAYER) {
            GhostShotDrawSprite(playerIcon, gColumnX[0], gRowY[i], 51, 51, color.r, color.g, color.b, color.a,
                                1.0f, 1.0f, 1.0f, 1.0f);
            TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
            TextSetSize(16);
            left = gColumnX[0] - 70;
            TextSetBox(left, left + 140, 0, gRowY[i] + 16);
            DebugText("%d", i + 1);
        } else {
            GhostShotDrawSprite(botIcon, gColumnX[0], gRowY[i], 38, 38, color.r, color.g, color.b, color.a, 1.0f,
                                1.0f, 1.0f, 1.0f);
        }
        if (gRosterColumn[i] == 0 && gRosterCharacter[i] != 0) {
            if ((lbl_804D2ED8 != 2 && gRosterCharacter[i] > 1) || (lbl_804D2ED8 == 2 && gRosterCharacter[i] > 9)) {
                GhostShotDrawSprite(arrow, gColumnX[2] + 4, gRowY[i] + 4, 165, 115, 0, 255, 0, lbl_804D2EE0,
                                    1.0f, 1.0f, 1.0f, 0.875f);
            }
            if ((lbl_804D2ED8 != 2 && gRosterCharacter[i] < 8) || (lbl_804D2ED8 == 2 && gRosterCharacter[i] < 16)) {
                GhostShotDrawSprite(arrow, gColumnX[2] - 4, gRowY[i] + 4, 165, 115, 0, 255, 0, lbl_804D2EE0,
                                    1.0f, 1.0f, 0.875f, 1.0f);
            }
        } else if (gRosterColumn[i] == 1) {
            if (gRosterSkill[i] > 0) {
                GhostShotDrawSprite(arrow, gColumnX[3] + 4, gRowY[i] + 4, 165, 115, 0, 255, 0, lbl_804D2EE0,
                                    1.0f, 1.0f, 1.0f, 0.875f);
            }
            if (gRosterSkill[i] < RosterIsPlayer(i) + 3) {
                GhostShotDrawSprite(arrow, gColumnX[3] - 4, gRowY[i] + 4, 165, 115, 0, 255, 0, lbl_804D2EE0,
                                    1.0f, 1.0f, 0.875f, 1.0f);
            }
        }
        TextSetSize(12);
        TextSetColor(color.r, color.g, color.b, color.a);
        left = gColumnX[2] - 70;
        TextSetBox(left, left + 140, 0, gRowY[i] + 12);
        TextSetFlags(2, 0);
        TextDraw(gCharacterTexts[gRosterCharacter[i]].text, gCharacterTexts[gRosterCharacter[i]].length);
        if (gRosterColumn[i] >= 1) {
            left = gColumnX[3] - 70;
            TextSetBox(left, left + 140, 0, gRowY[i] + 12);
            TextSetFlags(2, 0);
            if (gRosterKind[i] == ROSTER_PLAYER) {
                TextDraw(gPlayerSkillTexts[gRosterSkill[i]].text, gPlayerSkillTexts[gRosterSkill[i]].length);
            } else {
                TextDraw(gBotSkillTexts[gRosterSkill[i]].text, gBotSkillTexts[gRosterSkill[i]].length);
            }
        }
        if (gRosterColumn[i] >= 2) {
            left = gColumnX[4] - 70;
            TextSetBox(left, left + 140, 0, gRowY[i] + 12);
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0xC091F5D5, &length), length);
            if (gRosterKind[i] == ROSTER_PLAYER) {
                GhostShotDrawSprite(playerIcon, gColumnX[5], gRowY[gRosterCursorRow[i]], 32, 32, color.r, color.g,
                                    color.b, color.a,
                                    1.0f, 1.0f, 1.0f, 1.0f);
            }
        }
    }
    if (lbl_804D4D9C != 0) {
        const char* text;
        int size;
        u8 c = (int)(30.0f * fn_800A1394(fn_802A1DA4() / 2.5f)) + 225;

        TextSetColor(c, c, c, lbl_804D2EE0 & 0xFF);
        TextSetBox(0, 640, 0, 64);
        text = StrFindKey(lbl_804D4D9C, &length);
        size = 15;
        if ((int)length > 30) {
            size = 12;
        }
        TextSetSize(size);
        TextSetFlags(2, 0);
        TextDraw(text, length);
    }
}

// 0x80143668: the color of the character in a roster row.
extern "C" MenuColor fn_80143668(int row)
{
    switch (gRosterCharacter[row]) {
    case 0:
        return MenuColor(0x80, 0x80, 0x80, lbl_804D2EE0);
    case 1:
    case 9:
    case 10:
        return MenuColor(0x87, 0xC3, 0xFF, lbl_804D2EE0);
    case 2:
    case 11:
    case 12:
        return MenuColor(0xFF, 0x87, 0xAC, lbl_804D2EE0);
    case 3:
    case 13:
    case 14:
        return MenuColor(0x99, 0xFF, 0x87, lbl_804D2EE0);
    case 4:
    case 15:
    case 16:
        return MenuColor(0xFF, 0xEF, 0x87, lbl_804D2EE0);
    case 5:
        return MenuColor(0xA3, 0x8F, 0x36, lbl_804D2EE0);
    case 6:
        return MenuColor(0xFF, 0x91, 0, lbl_804D2EE0);
    case 7:
        return MenuColor(0xC6, 0x47, 0xFF, lbl_804D2EE0);
    case 8:
        return MenuColor(0xEB, 0x3E, 0xF1, lbl_804D2EE0);
    }
}

// Is another player's cursor on this roster row? (retail repeats the block in both cursor moves of fn_801437D4)
static inline int RosterRowTaken(int row)
{
    u32 i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        if (gRosterKind[i] == ROSTER_PLAYER && row == gRosterCursorRow[i]) {
            return 1;
        }
    }
    return 0;
}

// Keeps the roster for the next time the menu opens (the same copy is in fn_80144634).
static inline void RosterSave()
{
    int i;

    lbl_8046DAFC.playerCount = lbl_804D4DA0;
    lbl_8046DAFC.botCount = lbl_804D4DC8;
    for (i = 0; i < ROSTER_COUNT; i++) {
        lbl_8046DAFC.character[i] = gRosterCharacter[i];
        lbl_8046DAFC.skill[i] = gRosterSkill[i];
        lbl_8046DAFC.column[i] = gRosterColumn[i];
        lbl_8046DAFC.kind[i] = gRosterKind[i];
    }
}

// 0x801437D4: roster screen: moves each player's cursor, edits the rows and checks that the match can start.
extern "C" void fn_801437D4(float dt)
{
    int pad;
    int i;
    int ready;
    int mixed;

    for (pad = 0; pad < PLAYER_COUNT; pad++) {
        if ((lbl_804D4DBC & (1 << pad)) && lbl_804D4DB8 == 1) {
            int back = PadPressed(pad, 0, 4);
            int select = PadPressed(pad, 0, 3);
            int left = PadPressed(pad, 0, 5);
            int right = PadPressed(pad, 0, 6);
            int up = PadPressed(pad, 0, 0);
            int down = PadPressed(pad, 0, 1);

            if (PadPressed(pad, 0, 16) == 1) {
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                lbl_804D2EC8 = 5;
                fn_80144A8C();
            } else if (back == 1 || back == 3) {
                lbl_804D4D9C = 0;
                switch (gRosterCursorColumn[pad]) {
                case 2:
                    if (gRosterKind[gRosterCursorRow[pad]] == ROSTER_PLAYER) {
                        FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                        lbl_804D4DB8 = 0;
                        RosterSave();
                        switch (lbl_804D2ED8) {
                        case 1:
                            MenuGoto(14);
                            break;
                        case 0:
                            MenuGoto(15);
                            break;
                        case 2:
                            MenuGoto(16);
                            break;
                        }
                    } else if (gRosterKind[gRosterCursorRow[pad]] == ROSTER_BOT) {
                        gRosterCharacter[gRosterCursorRow[pad]] = 0;
                        gRosterKind[gRosterCursorRow[pad]] = ROSTER_EMPTY;
                        gRosterCursorColumn[pad] = 4;
                        lbl_804D4DC8--;
                    }
                    break;
                case 3:
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gRosterCursorColumn[pad]--;
                    gRosterColumn[gRosterCursorRow[pad]] = 0;
                    break;
                case 4:
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    if (gRosterCharacter[gRosterCursorRow[pad]] != 0) {
                        gRosterCursorColumn[pad]--;
                        gRosterColumn[gRosterCursorRow[pad]] = 1;
                    }
                    break;
                }
            } else if (select == 1 || select == 3) {
                gRosterCursorColumn[pad]++;
                switch (gRosterCursorColumn[pad]) {
                case 2:
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gRosterColumn[gRosterCursorRow[pad]] = 0;
                    break;
                case 3:
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gRosterColumn[gRosterCursorRow[pad]] = 1;
                    break;
                case 4:
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gRosterColumn[gRosterCursorRow[pad]] = 2;
                    break;
                case 5:
                    if (gRosterCharacter[gRosterCursorRow[pad]] == 0) {
                        FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                        gRosterCursorColumn[pad] = 2;
                        if (lbl_804D2ED8 != 2) {
                            gRosterCharacter[gRosterCursorRow[pad]] = 1;
                        } else {
                            gRosterCharacter[gRosterCursorRow[pad]] = 9;
                        }
                        if (gRosterKind[gRosterCursorRow[pad]] == ROSTER_EMPTY) {
                            gRosterKind[gRosterCursorRow[pad]] = ROSTER_BOT;
                            lbl_804D4DC8++;
                        }
                    } else {
                        gRosterCursorColumn[pad]--;
                    }
                    break;
                }
            } else if (up == 1 || up == 3) {
                FxStart(lbl_8046DAA4[SOUND_NAVIGATE], 0, 0);
                if (gRosterCursorColumn[pad] == 4) {
                    int row = gRosterCursorRow[pad];

                    // Only rows without a player, or the player's own row.
                    for (;;) {
                        if (row > 0) {
                            row--;
                        } else {
                            row = ROSTER_COUNT - 1;
                        }
                        if (!RosterRowTaken(row)) {
                            int player = RosterIsPlayer(row);

                            if ((player == 1 && row == pad) || player == 0) {
                                break;
                            }
                        }
                    }
                    gRosterCursorRow[pad] = row;
                    gRosterCursorColumn[pad] = 4;
                }
            } else if (down == 1 || down == 3) {
                FxStart(lbl_8046DAA4[SOUND_NAVIGATE], 0, 0);
                if (gRosterCursorColumn[pad] == 4) {
                    int row;
                    int found = 0;

                    for (row = gRosterCursorRow[pad]; row < ROSTER_COUNT; row++) {
                        if (!RosterRowTaken(row)) {
                            int player = RosterIsPlayer(row);

                            if ((player == 1 && row == pad) || player == 0) {
                                gRosterCursorRow[pad] = row;
                                gRosterCursorColumn[pad] = 4;
                                found = 1;
                                break;
                            }
                        }
                    }
                    if (!found) {
                        gRosterCursorRow[pad] = pad;
                    }
                }
            } else if (left == 1 || left == 3) {
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                switch (gRosterCursorColumn[pad]) {
                case 4:
                    break;
                case 2:
                    if (lbl_804D2ED8 != 2) {
                        if (gRosterCharacter[gRosterCursorRow[pad]] > 1) {
                            gRosterCharacter[gRosterCursorRow[pad]]--;
                        }
                    } else {
                        if (gRosterCharacter[gRosterCursorRow[pad]] > 9) {
                            gRosterCharacter[gRosterCursorRow[pad]]--;
                        }
                    }
                    break;
                case 3:
                    if (gRosterKind[gRosterCursorRow[pad]] == ROSTER_PLAYER) {
                        if (gRosterSkill[gRosterCursorRow[pad]] > 0) {
                            gRosterSkill[gRosterCursorRow[pad]]--;
                        }
                    } else {
                        if (gRosterSkill[gRosterCursorRow[pad]] > 0) {
                            gRosterSkill[gRosterCursorRow[pad]]--;
                        }
                    }
                    break;
                }
            } else if (right == 1 || right == 3) {
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                switch (gRosterCursorColumn[pad]) {
                case 4:
                    break;
                case 2:
                    if (lbl_804D2ED8 != 2) {
                        if (gRosterCharacter[gRosterCursorRow[pad]] < 8) {
                            gRosterCharacter[gRosterCursorRow[pad]]++;
                        }
                    } else {
                        if (gRosterCharacter[gRosterCursorRow[pad]] == 0) {
                            gRosterCharacter[gRosterCursorRow[pad]] = 9;
                        } else if (gRosterCharacter[gRosterCursorRow[pad]] < 16) {
                            gRosterCharacter[gRosterCursorRow[pad]]++;
                        }
                    }
                    break;
                case 3:
                    if (gRosterKind[gRosterCursorRow[pad]] == ROSTER_PLAYER) {
                        if ((u32)gRosterSkill[gRosterCursorRow[pad]] < 4) {
                            gRosterSkill[gRosterCursorRow[pad]]++;
                        }
                    } else {
                        if ((u32)gRosterSkill[gRosterCursorRow[pad]] < 3) {
                            gRosterSkill[gRosterCursorRow[pad]]++;
                        }
                    }
                    break;
                }
            }
        }
    }

    ready = 1;
    mixed = 1;
    for (i = 0; i < ROSTER_COUNT; i++) {
        if (gRosterColumn[i] != 2 && gRosterCharacter[i] != 0) {
            lbl_804D4D9C = 0;
            ready = 0;
        }
    }
    if (lbl_804D2ED8 == 2) {
        // The hunt characters come in pairs (9 and 10, 11 and 12, ...), one for each side.
        int first[4];
        int second[4];
        int j;

        for (i = 0; i < 4; i++) {
            first[i] = 0;
            second[i] = 0;
        }
        mixed = 0;
        for (i = 0; i < ROSTER_COUNT; i++) {
            if (gRosterCharacter[i] != 0) {
                int side = (gRosterCharacter[i] - 9) % 2;
                int color = (gRosterCharacter[i] - 9) / 2;

                if (side) {
                    second[color]++;
                } else {
                    first[color]++;
                }
            }
        }
        for (i = 0; i < 4; i++) {
            if (second[i] > 0) {
                for (j = 0; j < 4; j++) {
                    if (first[j] > 0 && i != j) {
                        mixed = 1;
                    }
                }
            }
        }
        if (ready) {
            if (!mixed) {
                ready = 0;
                lbl_804D4D9C = 0xCD42D52A;
            } else {
                lbl_804D4D9C = 0xB8BA03F8;
                for (i = 0; i < 4; i++) {
                    if (first[i] > 0 && second[i] > 0) {
                        lbl_804D4D9C = 0x7F1B3B84;
                        mixed = 0;
                        ready = 0;
                    }
                }
            }
        }
    } else {
        int count = 0;
        int seen = 0;

        for (i = 0; i < ROSTER_COUNT; i++) {
            if (gRosterCharacter[i] != 0 && (seen & (1 << gRosterCharacter[i])) == 0) {
                seen |= 1 << gRosterCharacter[i];
                count++;
            }
        }
        if (count < 2) {
            ready = 0;
            lbl_804D4D9C = 0x1BD84948;
        } else if (ready) {
            lbl_804D4D9C = 0xB8BA03F8;
        }
    }

    pad = PadFindPressedPlayer(0, 2);
    if (lbl_804D4DB8 == 1 && pad >= 0) {
        if (ready == 1 && mixed == 1) {
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            lbl_804D4D9C = 0;
            fn_80144634();
        } else {
            FxStart(lbl_8046DAA4[SOUND_BUZZER], 0, 0);
        }
    }
}

// Writes a variable of the actor `target` (message 0x41D); same helper as u_800F73C8.cpp.
static inline void SetVarInt(int target, u32 hash, int value)
{
    QueryMsg m;

    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

// The level the game is asked to load (message 0x5600).
struct LoadLevelMsg {
    int unk0;           // 0x00
    const char* level;  // 0x04
    int unk8[2];        // 0x08: not set here
};

// 0x80144634: hands the roster to the match's script, remembers it and asks for the level to load.
extern "C" void fn_80144634()
{
    int i;
    int players = 0;
    int bots;
    int value;
    int row;

    lbl_804D2ED4 = 1;
    bots = lbl_804D4DA0;
    for (i = 0; i < ROSTER_COUNT; i++) {
        if (gRosterCharacter[i] != 0) {
            if (gRosterKind[i] == ROSTER_PLAYER) {
                row = players++;
            } else {
                row = bots++;
            }
            if (lbl_804D2ED8 != 2) {
                value = (row << 16) | (gRosterCharacter[i] - 1);
            } else {
                int character = gRosterCharacter[i] - 9;

                value = (row << 16) | ((character % 2) << 4) | (character / 2);
            }
            SetVarInt(0x4B000000, 0x4531C86F, value);
            SetVarInt(0x4B000000, 0x6B6D9FD6, (row << 16) | gRosterSkill[i]);
        }
    }
    SetVarInt(0x4B000000, 0xDE1D5536, lbl_804D4DC8);
    SetVarInt(0x4B000000, 0x0C343772, lbl_804D2ED4);
    RosterSave();

    LoadLevelMsg load;

    load.unk0 = 0;
    if (lbl_804D2ED8 == 1) {
        load.level = lbl_803A48A4[gMode1Picker.selected].name;
    } else if (lbl_804D2ED8 == 0) {
        load.level = lbl_803A4A54[gMode0Picker.selected].name;
    } else if (lbl_804D2ED8 == 2) {
        load.level = lbl_803A4C04[gHuntPicker.selected].name;
    }
    SendMsg(0x38000000, 0x5600, &load);
}

// 0x80144A8C: fills the roster: as it was left, or (when starting from the menu) with the players that joined.
extern "C" void fn_80144A8C()
{
    int i;
    int empty = -1;

    lbl_804D4DA0 = 0;
    lbl_804D4DC8 = 0;
    if (lbl_804D2EC8 != 5) {
        lbl_804D4DA0 = lbl_8046DAFC.playerCount;
        lbl_804D4DC8 = lbl_8046DAFC.botCount;
        for (i = 0; i < ROSTER_COUNT; i++) {
            gRosterColumn[i] = lbl_8046DAFC.column[i];
            gRosterCharacter[i] = lbl_8046DAFC.character[i];
            gRosterSkill[i] = lbl_8046DAFC.skill[i];
            gRosterKind[i] = lbl_8046DAFC.kind[i];
            if (i < PLAYER_COUNT && gRosterKind[i] == ROSTER_PLAYER) {
                gRosterCursorColumn[i] = gRosterColumn[i] + 2;
                gRosterCursorRow[i] = i;
            }
        }
    } else {
        for (i = 0; i < ROSTER_COUNT; i++) {
            gRosterColumn[i] = 0;
            if (i < PLAYER_COUNT) {
                gRosterSkill[i] = 2;
                gRosterCursorColumn[i] = 2;
                gRosterCursorRow[i] = i;
                if (lbl_804D4DBC & (1 << i)) {
                    lbl_804D4DA0++;
                    if (lbl_804D2ED8 != 2) {
                        gRosterCharacter[i] = i + 1;
                    } else {
                        gRosterCharacter[i] = (i & 1) + (i * 2 + 9);
                    }
                    gRosterKind[i] = ROSTER_PLAYER;
                } else {
                    if (empty < 0) {
                        empty = i;
                    }
                    gRosterCharacter[i] = 0;
                    gRosterSkill[i] = 1;
                    gRosterKind[i] = 0;
                }
            } else {
                gRosterCharacter[i] = 0;
                gRosterSkill[i] = 1;
                gRosterKind[i] = 0;
            }
        }
        // A player alone gets one bot to play against.
        if (lbl_804D4DA0 == 1) {
            if (lbl_804D2ED8 != 2) {
                gRosterCharacter[empty] = Rand() % 3 + 2;
            } else {
                gRosterCharacter[empty] = Rand() % 3 * 2 + 12;
            }
            lbl_804D4DC8 = 1;
            gRosterColumn[empty] = 2;
            gRosterKind[empty] = 2;
        }
    }
    lbl_804D4DB8 = 1;
    lbl_804D4DEC = 320;
    lbl_804D4DF0 = 240;
    lbl_804D4DF4 = 0;
    lbl_804D4DF8 = 0;
}

// Is one of the pads that may use the menus pressing this button? (retail repeats the block for each button of a page)
static inline int MenuPressed(int button)
{
    int pad = PadFindPressedPlayer(0, button);

    if (pad > -1 && PlayerStateValue(pad, button) != 0) {
        return 1;
    }
    return 0;
}

// Moves around a page with the pad; returns -1 for back, 1 for select and 0 otherwise.
static inline int MenuPageRun(MenuPage* page)
{
    if (MenuPressed(4)) {
        return -1;
    }
    if (MenuPressed(1)) {
        MenuCursorNext(page);
    } else if (MenuPressed(0)) {
        MenuCursorPrev(page);
    } else if (MenuPressed(3)) {
        return 1;
    } else if (MenuPressed(5)) {
        fn_8021E668(page, -1);
    } else if (MenuPressed(6)) {
        fn_8021E668(page, 1);
    }
    return 0;
}

// Puts the fourth setting of every player on the value of the last option.
// (retail has the block twice in fn_80144D8C)
static inline void OptionToggleApply()
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        gSettingValue4[i] = lbl_804D2ED0;
        fn_80053FEC(i, gSettingValue4[i]);
    }
}

// Was this button of pad 4 just pressed? (retail narrows the answer to a byte and then tests it as a word)
static inline u8 CheatButton(int button)
{
    return PadPressed(3, 0, button) == 1;
}

// 0x80144D8C: options screen: watches pad 4 for a button sequence, moves around the page and keeps or puts back the
// options.
extern "C" void fn_80144D8C(float dt)
{
    int b4 = CheatButton(4);
    int b10 = CheatButton(10);
    int b11 = CheatButton(11);
    int b9 = CheatButton(9);
    int b8 = CheatButton(8);
    int b16 = CheatButton(16);

    if (lbl_804D4DD0 != 0) {
        lbl_804D4DD4 += dt;
        if (lbl_804D4DD4 > 1000.0f) {
            lbl_804D4DD0 = 0;
        }
    }
    switch (lbl_804D4DD0) {
    case 0:
        if (b9) {
            lbl_804D4DD0 = 1;
            lbl_804D4DD4 = 0.0f;
        }
        break;
    case 1:
        if (b4 || b10 || b11 || b9 || b16) {
            lbl_804D4DD0 = 0;
        } else if (b8) {
            lbl_804D4DD0 = 2;
        }
        break;
    case 2:
        if (b4 || b10 || b11 || b9 || b8) {
            lbl_804D4DD0 = 0;
        } else if (b16) {
            lbl_804D4DD0 = 3;
        }
        break;
    case 3:
        if (b4 || b10 || b11 || b9 || b8) {
            lbl_804D4DD0 = 0;
        } else if (b16) {
            lbl_804D4DD0 = 4;
        }
        break;
    case 4:
        if (b4 || b10 || b11 || b9 || b16) {
            lbl_804D4DD0 = 0;
        } else if (b8) {
            lbl_804D4DD0 = 5;
        }
        break;
    case 5:
        break;
    }
    fn_8021F120(&lbl_8046DCDC, dt);
    MenuPageInput(&lbl_8046DCDC);
    switch (MenuPageRun(&lbl_8046DCDC)) {
    case -1:
        if (lbl_804D4DD0 == 5) {
            lbl_804D4DCC = 1;
            FxStart(FxFind("CheatEnabled"), 0, 0);
        }
        fn_80170DD4(lbl_8046DCC0.volumeA);
        fn_80170D48(lbl_8046DCC0.volumeB);
        fn_8000719C(lbl_8046DCC0.brightness);
        SetVarInt(0x4B000000, 0xC6D2473B, lbl_8046DCC0.hints);
        gWideScreen = lbl_8046DCC0.wideScreen;
        fn_8016E6D8(lbl_8046DCC0.option3);
        lbl_804D2ED0 = lbl_8046DCC0.toggle;
        OptionToggleApply();
        MenuPageClear(&lbl_8046DCDC);
        MenuGoto(5);
        break;
    case 1:
        SaveCommand(1, 0);
        SaveCommand(14, 0);
        OptionToggleApply();
        MenuPageClear(&lbl_8046DCDC);
        MenuGoto(5);
        break;
    }
}

// 0x80145378: opens the options screen: notes the current values and builds the page.
extern "C" void fn_80145378()
{
    MenuLabel* label;
    MenuKeyList* list;
    MenuSlider* slider;
    const char* text;
    u32 length;

    fn_801587B8(0x30);
    StoreCardDone();
    lbl_804D4DAC = 0;
    lbl_8046DCC0.wideScreen = gWideScreen;
    KeyQuerySend(&lbl_8046DCC0.hints, 0x4B000000, 0xC6D2473B);
    lbl_8046DCC0.volumeB = fn_80170CBC();
    lbl_8046DCC0.volumeA = fn_80170C30();
    lbl_8046DCC0.brightness = fn_800071A4();
    lbl_8046DCC0.option3 = fn_8016E758();
    lbl_8046DCC0.toggle = lbl_804D2ED0;

    label = new MenuLabel(0, 400, 640, 440, 21, StrFindKeySkip(0x590C5A50), 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8046DCDC, label, -1);

    list = new MenuKeyList(0, 340, 640, 380, 21, StrFindKeySkip(0xFF502868), WideScreenStep,
                           (MenuGetFn)WideScreenOn, 0);
    MenuKeyListAdd(list, 0xBAABCFBA);
    MenuKeyListAdd(list, 0x9ACC360D);
    MenuPageAdd(&lbl_8046DCDC, list, -1);

    slider = new MenuSlider(0, 300, 640, 340, 21, StrFindKeySkip(0x7937E73F), BrightnessAdjust,
                            (MenuGetFn)BrightnessGet, 0);
    MenuPageAdd(&lbl_8046DCDC, slider, -1);

    list = new MenuKeyList(0, 260, 640, 300, 21, StrFindKeySkip(0x5293A87F), OptionToggle, (MenuGetFn)OptionGet, 0);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8046DCDC, list, -1);

    list = new MenuKeyList(0, 220, 640, 260, 21, StrFindKeySkip(0xFA19E28D), fn_80145C78, fn_80145D68, 0);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8046DCDC, list, -1);

    slider = new MenuSlider(0, 180, 640, 220, 21, StrFindKeySkip(0x1E41CE02), VolumeAdjustB, (MenuGetFn)VolumeGetB,
                            0);
    MenuPageAdd(&lbl_8046DCDC, slider, -1);

    slider = new MenuSlider(0, 140, 640, 180, 21, StrFindKeySkip(0x9D5D9905), VolumeAdjustA, (MenuGetFn)VolumeGetA,
                            0);
    MenuPageAdd(&lbl_8046DCDC, slider, -1);

    list = new MenuKeyList(0, 100, 640, 140, 21, StrFindKeySkip(0xB0AEF77A), OptionStep3, (MenuGetFn)OptionGet3, 0);
    MenuKeyListAdd(list, 0x9AD94C51);
    MenuKeyListAdd(list, 0x543701E6);
    MenuKeyListAdd(list, 0x6D9807AC);
    MenuPageAdd(&lbl_8046DCDC, list, -1);

    text = StrFindKey(0x5A5B0A91, &length);
    label = new MenuLabel(0, 60, 640, 60, 13, text, length);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8046DCDC, label, -1);

    MenuPageShow(&lbl_8046DCDC, 1);
    lbl_804D4DD0 = 0;
    MenuSetPanel(320, 240, 450, 260);
}

// 0x80145B24: steps a three-way option (wraps around)
void OptionStep3(int delta)
{
    int v = fn_8016E758();

    v += delta;

    if (v < 0) {
        v = 2;
    } else if (v > 2) {
        v = 0;
    }
    fn_8016E6D8(v);
}

// 0x80145B70: reads the three-way option
int OptionGet3()
{
    return fn_8016E758();
}

// 0x80145B90: changes a volume by steps of four (0-100)
void VolumeAdjustA(int steps)
{
    int v = fn_80170C30();
    int c;

    v += steps * 4;

    if (v < 0) {
        c = 0;
    } else {
        c = 100;
        if (v <= 100) {
            c = v;
        }
    }
    fn_80170DD4(c);
}

// 0x80145BE4: reads the first volume
int VolumeGetA()
{
    return fn_80170C30();
}

// 0x80145C04: changes the second volume by steps of four (0-100)
void VolumeAdjustB(int steps)
{
    int v = fn_80170CBC();
    int c;

    v += steps * 4;

    if (v < 0) {
        c = 0;
    } else {
        c = 100;
        if (v <= 100) {
            c = v;
        }
    }
    fn_80170D48(c);
}

// 0x80145C58: reads the second volume
int VolumeGetB()
{
    return fn_80170CBC();
}

// 0x80145C78: toggles the hints option (kept by the actor 0x4B000000)
extern "C" void fn_80145C78(int step)
{
    int on;

    KeyQuerySend(&on, 0x4B000000, 0xC6D2473B);
    on = on != 1;
    SetVarInt(0x4B000000, 0xC6D2473B, on);
}

// 0x80145D68: the hints option
extern "C" int fn_80145D68(int id)
{
    int on;

    KeyQuerySend(&on, 0x4B000000, 0xC6D2473B);
    return on;
}

// 0x80145DF4: toggles a two-state option
void OptionToggle(int delta)
{
    lbl_804D2ED0 = (lbl_804D2ED0 + delta) & 1;
}

// 0x80145E08: reads the two-state option
int OptionGet()
{
    return lbl_804D2ED0;
}

// 0x80145E10: changes the brightness by steps of 0.05, limited to +-0.5
void BrightnessAdjust(int steps)
{
    float v = 0.05f * (float)steps + fn_800071A4();

    if (v > 0.5f) {
        v = 0.5f;
    } else if (v < -0.5f) {
        v = -0.5f;
    }
    fn_8000719C(v);
}

// 0x80145E88: brightness as a percentage
int BrightnessGet()
{
    return (int)(100.0f * (0.5f + fn_800071A4()));
}

// 0x80145EC4: steps the widescreen option (0-1)
void WideScreenStep(int delta)
{
    int v = gWideScreen + delta;

    if (v < 0) {
        v = 0;
    } else if (v > 1) {
        v = 1;
    }
    gWideScreen = v;
}

// 0x80145EEC: is widescreen on?
int WideScreenOn()
{
    return gWideScreen != 0;
}

// TODO (not drafted yet, 0x418 bytes at 0x80145F00): level progress / game state routine

// TODO (not drafted yet, 0x420 bytes at 0x80146318): level progress / game state routine

// TODO (not drafted yet, 0x418 bytes at 0x80146738): level progress / game state routine

// Moves a cursor down or up a list of `count` lines, going round, with the menu sound when it really moved (retail has
// each block twice).
static inline void CursorDown(int* cursor, int count)
{
    int before = *cursor;

    (*cursor)++;
    if (*cursor >= count) {
        *cursor = 0;
    }
    if (*cursor != before) {
        FxStart(lbl_8046DAA4[SOUND_NAVIGATE], 0, 0);
    }
}

static inline void CursorUp(int* cursor, int count)
{
    int before = *cursor;

    (*cursor)--;
    if (*cursor < 0) {
        *cursor = count - 1;
    }
    if (*cursor != before) {
        FxStart(lbl_8046DAA4[SOUND_NAVIGATE], 0, 0);
    }
}

// Next and previous choice of a setting, going round (retail repeats both blocks for every setting of the join screen).
static inline void SettingNext(SettingList* list)
{
    list->selected++;
    if (list->selected >= list->count) {
        list->selected = 0;
    }
}

static inline void SettingPrev(SettingList* list)
{
    list->selected--;
    if (list->selected < 0) {
        list->selected = list->count - 1;
    }
}

// The same test as ZoneHasFlags, which retail has inlined in the level pickers (it is defined after them).
static inline int ZoneOpen(const char* name, u32 mask)
{
    u32 i;

    if (lbl_804D4DA4 != 0) {
        return 1;
    }
    for (i = 0; i != ZONE_FLAG_COUNT; i++) {
        if (stricmp(name, lbl_803A5008[i].name) == 0 && (mask & lbl_803A5008[i].mask) != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x80145F00: level picker of the hunt mode.
extern "C" void fn_80145F00(float dt)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        int left = PadPressed(i, 0, 5);
        int right = PadPressed(i, 0, 6);
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D98, 2);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D98, 2);
        } else if (right == 1) {
            switch (lbl_804D4D98) {
            case 0:
                SettingNext(&gHuntPicker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A4C04[gHuntPicker.selected].name, 4)) {
                    SettingNext(&gHuntPicker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (left == 1) {
            switch (lbl_804D4D98) {
            case 0:
                SettingPrev(&gHuntPicker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A4C04[gHuntPicker.selected].name, 4)) {
                    SettingPrev(&gHuntPicker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (select == 1) {
            lbl_804D2EB4 = gHuntPicker.selected;
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            lbl_8046DAFC.level[2] = gHuntPicker.selected;
            switch (lbl_804D4D98) {
            case 0:
                MenuGoto(19);
                break;
            case 1:
                MenuGoto(17);
                break;
            }
        } else if (back == 1) {
            FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
            lbl_8046DAFC.level[2] = gHuntPicker.selected;
            MenuGoto(13);
            lbl_804D2EC8 = 5;
            lbl_804D2EB4 = -1;
        }
    }
}

// 0x80146318: level picker of mode 0.
extern "C" void fn_80146318(float dt)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        int left = PadPressed(i, 0, 5);
        int right = PadPressed(i, 0, 6);
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D94, 2);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D94, 2);
        } else if (right == 1) {
            switch (lbl_804D4D94) {
            case 0:
                SettingNext(&gMode0Picker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A4A54[gMode0Picker.selected].name, 1)) {
                    SettingNext(&gMode0Picker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (left == 1) {
            switch (lbl_804D4D94) {
            case 0:
                SettingPrev(&gMode0Picker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A4A54[gMode0Picker.selected].name, 1)) {
                    SettingPrev(&gMode0Picker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (select == 1) {
            lbl_804D2EB4 = gMode0Picker.selected;
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            switch (lbl_804D4D94) {
            case 0:
                lbl_8046DAFC.level[0] = gMode0Picker.selected;
                MenuGoto(19);
                break;
            case 1:
                lbl_8046DAFC.level[0] = gMode0Picker.selected;
                MenuGoto(17);
                break;
            }
        } else if (back == 1) {
            FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
            lbl_8046DAFC.level[0] = gMode0Picker.selected;
            MenuGoto(13);
            lbl_804D2EC8 = 5;
            lbl_804D2EB4 = -1;
        }
    }
}

// 0x80146738: level picker of mode 1.
extern "C" void fn_80146738(float dt)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        int left = PadPressed(i, 0, 5);
        int right = PadPressed(i, 0, 6);
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D90, 2);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D90, 2);
        } else if (right == 1) {
            switch (lbl_804D4D90) {
            case 0:
                SettingNext(&gMode1Picker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A48A4[gMode1Picker.selected].name, 2)) {
                    SettingNext(&gMode1Picker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (left == 1) {
            switch (lbl_804D4D90) {
            case 0:
                SettingPrev(&gMode1Picker);
                FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                while (!ZoneOpen(lbl_803A48A4[gMode1Picker.selected].name, 2)) {
                    SettingPrev(&gMode1Picker);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                }
                break;
            }
        } else if (select == 1) {
            lbl_804D2EB4 = gMode1Picker.selected;
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            lbl_8046DAFC.level[1] = gMode1Picker.selected;
            switch (lbl_804D4D90) {
            case 0:
                MenuGoto(19);
                break;
            case 1:
                MenuGoto(17);
                break;
            }
        } else if (back == 1) {
            FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
            lbl_8046DAFC.level[1] = gMode1Picker.selected;
            MenuGoto(13);
            lbl_804D2EC8 = 5;
            lbl_804D2EB4 = -1;
        }
    }
}

// Is one of the bonus zones (the entries after the named places) open?
static inline int BonusZoneOpen()
{
    int i;

    if (lbl_804D4DA4 != 0) {
        return 1;
    }
    for (i = 0; i < ZONE_FLAG_COUNT - ZONE_FLAG_PAIRS; i++) {
        if (lbl_803A5008[ZONE_FLAG_PAIRS + i].mask != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x80146B50: opens the match rules screen: reads the rules and builds the page for the current mode.
extern "C" void fn_80146B50()
{
    MenuLabel* label;
    MenuKeyList* list;
    const char* text;
    u8 kind;
    int step;
    int y;
    int left;
    int right;
    int i;
    u32 length;

    MinigameSaveRules(lbl_8046DBE8);
    if (lbl_804D2ED8 == 2) {
        QueryMsg q;

        q.hash = 0x7C09D03F;
        fn_8013ECD0(1, &q);
        lbl_8046DBE8[1] = *(int*)&q.result;
    }
    for (i = 0; i < 4; i++) {
        gRulesBefore[i] = lbl_8046DBE8[i];
    }
    y = 430;
    left = 0;
    right = 640;

    label = new MenuLabel(left, y, right, y + 20, 20, StrFindKeySkip(0x166CB4F2), 0, 0, 0);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8046DBF8, label, -1);

    switch (lbl_804D2ED8) {
    case 0:
        kind = 17;
        step = 30;
        y = 355;
        break;
    case 1:
        kind = 14;
        step = 24;
        y = 380;
        left = 0;
        right = 640;
        break;
    case 2:
        kind = 19;
        step = 29;
        y = 300;
        break;
    }

    list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xD7A321B1), (MenuStepFn)fn_80147B18, fn_80147D5C, 0);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xC0902F38), (MenuStepFn)fn_80147B18, fn_80147D5C, 1);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xD681239C), (MenuStepFn)fn_80147B18, fn_80147D5C, 2);
    MenuKeyListAdd(list, 0xBAAC3221);
    MenuKeyListAdd(list, 0x9268A6CD);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x6263610E), (MenuStepFn)fn_80147B18, fn_80147D5C, 4);
    MenuKeyListAdd(list, 0x9AD5C288);
    MenuKeyListAdd(list, 0x9ADDC041);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    if (lbl_804D2ED8 == 2) {
        text = StrFindKeySkip(0xC03F8939);
    } else {
        text = StrFindKeySkip(0x9DA31E30);
    }
    list = new MenuKeyList(left, y, right, y + step, kind, text, (MenuStepFn)fn_80147B18, fn_80147D5C, 21);
    MenuKeyListAdd(list, 0x04B90D83);
    MenuKeyListAdd(list, 0x04B90D85);
    MenuKeyListAdd(list, 0x04B90D87);
    MenuKeyListAdd(list, 0x04B90D89);
    MenuKeyListAdd(list, 0x9268A30D);
    MenuKeyListAdd(list, 0x9268A312);
    MenuKeyListAdd(list, 0x9268A32C);
    MenuKeyListAdd(list, 0x9268A331);
    MenuKeyListAdd(list, 0x9268A389);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xCC7EC297), (MenuStepFn)fn_80147B18, fn_80147D5C, 22);
    MenuKeyListAdd(list, 0x04B90D83);
    MenuKeyListAdd(list, 0x04B90D85);
    MenuKeyListAdd(list, 0x04B90D87);
    MenuKeyListAdd(list, 0x04B90D89);
    MenuKeyListAdd(list, 0x9268A30D);
    MenuKeyListAdd(list, 0x9268A312);
    MenuKeyListAdd(list, 0x9268A32C);
    MenuKeyListAdd(list, 0x9268A331);
    MenuKeyListAdd(list, 0x9268A34B);
    MenuKeyListAdd(list, 0x9268A389);
    MenuKeyListAdd(list, 0x49E70413);
    MenuPageAdd(&lbl_8046DBF8, list, -1);
    y -= step;
    if (lbl_804D2ED8 != 2) {
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x036357ED), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 3);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x00618481), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 6);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x56EB0347), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 5);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        if (BonusZoneOpen()) {
            list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x6D0076BE), (MenuStepFn)fn_80147B18,
                                   fn_80147D5C, 8);
            MenuKeyListAdd(list, 0xBAAC3221);
            MenuKeyListAdd(list, 0x9268A6CD);
            MenuPageAdd(&lbl_8046DBF8, list, -1);
            y -= step;
        }
    }
    switch (lbl_804D2ED8) {
    case 0:
        break;
    case 1:
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xECD30A11), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 9);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xBBD3C1F7), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 10);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0x1017BD94), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 23);
        MenuKeyListAdd(list, 0x04B90D83);
        MenuKeyListAdd(list, 0x04B90D84);
        MenuKeyListAdd(list, 0x04B90D85);
        MenuKeyListAdd(list, 0x04B90D86);
        MenuKeyListAdd(list, 0x04B90D87);
        MenuKeyListAdd(list, 0x04B90D88);
        MenuKeyListAdd(list, 0x04B90D89);
        MenuKeyListAdd(list, 0x04B90D8A);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        y -= step;
        list = new MenuKeyList(left, y, right, y + step, kind, StrFindKeySkip(0xE5D1E49C), (MenuStepFn)fn_80147B18,
                               fn_80147D5C, 12);
        MenuKeyListAdd(list, 0xBAAC3221);
        MenuKeyListAdd(list, 0x9268A6CD);
        MenuPageAdd(&lbl_8046DBF8, list, -1);
        break;
    case 2:
        break;
    }

    text = StrFindKey(0xCB4B2965, &length);
    label = new MenuLabel(0, 40, 640, 58, 11, text, length);
    label->flags &= ~1;
    label->flags |= 2;
    MenuPageAdd(&lbl_8046DBF8, label, -1);

    MenuPageShow(&lbl_8046DBF8, 1);
    MenuSetPanel(320, 240, 450, 260);
}

// Position of a value in a list of choices (0 when it is not one of them).
static inline int MenuValueIndex(const int* values, int count, const int& value)
{
    int i;

    for (i = 0; i < count; i++) {
        if (values[i] == value) {
            return i;
        }
    }
    return 0;
}

// 0x80147B18: steps a match rule (the id of the menu line): bits 0-14 of rule 0 are on/off switches, rules 21 and 22
// are picked from a list of values, rule 23 goes from 1 to 7.
extern "C" void fn_80147B18(int step, int id)
{
    switch (id) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14: {
        int bit = 1 << id;
        int on = (lbl_8046DBE8[0] & bit) != 0;

        if (on == 1 && step == -1) {
            lbl_8046DBE8[0] &= ~bit;
        } else if (on == 0 && step == 1) {
            lbl_8046DBE8[0] |= bit;
        }
        break;
    }
    case 21: {
        int index = MenuValueIndex(lbl_803A5254, 9, lbl_8046DBE8[1]);

        index += step;

        if (index < 0) {
            index = 8;
        } else if (index == 9) {
            index = 0;
        }
        lbl_8046DBE8[1] = lbl_803A5254[index];
        break;
    }
    case 22: {
        int index = MenuValueIndex(lbl_803A5278, 11, lbl_8046DBE8[2]);

        index += step;

        if (index < 0) {
            index = 10;
        } else if (index == sizeof(lbl_803A5278) / sizeof(int)) {
            index = 0;
        }
        lbl_8046DBE8[2] = lbl_803A5278[index];
        break;
    }
    case 23: {
        int value = lbl_8046DBE8[3] - 1;

        value += step;

        lbl_8046DBE8[3] = (value > 6 ? 0 : (value < 0 ? 6 : value)) + 1;
        break;
    }
    }
}

// 0x80147D5C: the choice a match rule is at (counterpart of fn_80147B18).
extern "C" int fn_80147D5C(int id)
{
    int i;
    switch (id) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        return (lbl_8046DBE8[0] & (1 << id)) != 0;
    case 21:
        for (i = 0; i < 9; i++) {
            if (lbl_8046DBE8[1] == lbl_803A5254[i]) {
                return i;
            }
        }
        return 0;
    case 22:
        for (i = 0; i < 11; i++) {
            if (lbl_8046DBE8[2] == lbl_803A5278[i]) {
                return i;
            }
        }
        return 0;
    case 23:
        return lbl_8046DBE8[3] - 1;
    }
    return 0;
}

// 0x80147EE0: draws the mode picker: the three modes and the description of the selected one.
extern "C" void fn_80147EE0()
{
    u32 length = -1;

    TextBegin();
    TextSetMode(2);
    TextSetAlign(4);
    TextSetSize(27);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetBox(0, 640, 0, 450);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0x16CF3EB9, &length), length);
    TextSetBox(0, 640, 0, 340);
    TextSetFlags(2, 0);
    if (lbl_804D4D8C == 0) {
        MenuTextSelected(25);
    } else {
        MenuTextNormal(23);
    }
    TextDraw(StrFindKey(0xBAAC35AB, &length), length);
    DebugText("\n");
    TextSetFlags(2, 0);
    if (lbl_804D4D8C == 1) {
        MenuTextSelected(25);
    } else {
        MenuTextNormal(23);
    }
    TextDraw(StrFindKey(0xBAAC06C9, &length), length);
    DebugText("\n");
    TextSetFlags(2, 0);
    if (lbl_804D4D8C == 2) {
        MenuTextSelected(25);
    } else {
        MenuTextNormal(23);
    }
    TextDraw(StrFindKey(0x9AD71D01, &length), length);
    TextSetSize(16);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetBox(0, 640, 72, 200);
    TextSetFlags(2, 0);
    TextDraw(lbl_803A4F98[lbl_804D4D8C].text, lbl_803A4F98[lbl_804D4D8C].length);
    TextSetBox(0, 640, 0, 72);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0x6CBE80DD, &length), length);
}

// 0x80148218: mode picker: up and down pick one of the three modes, A or start opens its level picker.
extern "C" void fn_80148218(float dt)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        PadPressed(i, 0, 5);
        PadPressed(i, 0, 6);
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D8C, 3);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D8C, 3);
        } else if (select == 1) {
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            switch (lbl_804D4D8C) {
            case 1:
                MenuGoto(14);
                lbl_804D2ED8 = 1;
                break;
            case 0:
                MenuGoto(15);
                lbl_804D2ED8 = 0;
                break;
            case 2:
                MenuGoto(16);
                lbl_804D2ED8 = 2;
                break;
            }
            if (lbl_8046DAFC.unk44 != lbl_804D2ED8) {
                MinigameSetScratch(0);
            }
            lbl_8046DAFC.unk44 = lbl_804D2ED8;
        } else if (back == 1) {
            FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
            if (lbl_8046DAFC.unk44 != lbl_804D2ED8) {
                MinigameSetScratch(0);
            }
            lbl_8046DAFC.unk44 = lbl_804D2ED8;
            MenuGoto(12);
            lbl_804D2EC8 = 5;
        }
    }
}

extern "C" void fn_801485F0(int player);

// 0x801484B4: draws the join screen: the four player panels, the title, and the start line once every joined player is
// ready.
// Out of line in retail: fn_8014CF5C calls it.
#pragma auto_inline off
extern "C" void fn_801484B4()
{
    u32 length = -1;

    fn_801485F0(0);
    fn_801485F0(1);
    fn_801485F0(2);
    fn_801485F0(3);
    TextBegin();
    TextSetMode(2);
    TextSetSize(16);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetAlign(4);
    TextSetFlags(2, 0);
    TextSetBox(0, 640, 0, 50);
    TextDraw(StrFindKey(0x6CBE80DD, &length), length);
    if (lbl_804D4DC0 > 0 && lbl_804D4DBC == lbl_804D4DC0) {
        MenuTextSelected(18);
        TextSetBox(0, 640, 0, 82);
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0xB8BA03F8, &length), length);
    }
}
#pragma auto_inline on

extern "C" void fn_80148B88(int player);

// 0x801485F0: draws a player's panel on the join screen.
extern "C" void fn_801485F0(int player)
{
    switch (lbl_803A4630[player]) {
    case PANEL_OUT: {
        u32 length = -1;

        TextBegin();
        TextSetMode(2);
        TextSetAlign(4);
        MenuTextSelected(25);
        switch (player) {
        case 0:
            TextSetBox(0, 320, 240, 382);
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0x921B49B5, &length), length);
            break;
        case 1:
            TextSetBox(320, 640, 240, 382);
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0x265FB8B6, &length), length);
            break;
        case 2:
            TextSetBox(0, 320, 0, 164);
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0xBAA427B7, &length), length);
            break;
        case 3:
            TextSetBox(320, 640, 0, 164);
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0x4EE896B8, &length), length);
            break;
        }
        break;
    }
    case PANEL_JOINED: {
        u32 length = -1;

        TextBegin();
        TextSetMode(2);
        TextSetSize(16);
        TextSetAlign(4);
        switch (player) {
        case 0:
            TextSetBox(0, 320, 240, 390);
            break;
        case 1:
            TextSetBox(320, 640, 240, 390);
            break;
        case 2:
            TextSetBox(0, 320, 0, 170);
            break;
        case 3:
            TextSetBox(320, 640, 0, 170);
            break;
        }
        TextSetFlags(2, 0);
        if (lbl_803A4610[player] == 0) {
            MenuTextSelected(18);
        } else {
            MenuTextNormal(16);
        }
        TextDraw(gSettingList1[player].title.text, gSettingList1[player].title.length);
        DebugText(": ");
        TextDraw(gSettingList1[player].items[gSettingList1[player].selected].text, gSettingList1[player].items[gSettingList1[player].selected].length);
        DebugText("\n");
        TextSetFlags(2, 0);
        if (lbl_803A4610[player] == 1) {
            MenuTextSelected(18);
        } else {
            MenuTextNormal(16);
        }
        TextDraw(StrFindKey(0xFD356751, &length), length);
        DebugText("\n");
        break;
    }
    case PANEL_SETTINGS:
        fn_80148B88(player);
        break;
    case PANEL_READY: {
        u32 length = -1;

        TextBegin();
        TextSetMode(2);
        TextSetAlign(4);
        MenuTextNormal(23);
        switch (player) {
        case 0:
            TextSetFlags(2, 0);
            TextSetBox(0, 320, 240, 382);
            TextDraw(StrFindKey(0xDBBE5413, &length), length);
            break;
        case 1:
            TextSetFlags(2, 0);
            TextSetBox(320, 640, 240, 382);
            TextDraw(StrFindKey(0x10A48F54, &length), length);
            break;
        case 2:
            TextSetFlags(2, 0);
            TextSetBox(0, 320, 0, 164);
            TextDraw(StrFindKey(0x458ACA95, &length), length);
            break;
        case 3:
            TextSetFlags(2, 0);
            TextSetBox(320, 640, 0, 164);
            TextDraw(StrFindKey(0x7A7105D6, &length), length);
            break;
        }
        break;
    }
    }
}

// 0x80148B88: the four settings of a player's panel.
extern "C" void fn_80148B88(int player)
{
    TextBegin();
    TextSetMode(2);
    TextSetSize(12);
    TextSetAlign(4);
    switch (player) {
    case 0:
        TextSetBox(0, 320, 240, 390);
        break;
    case 1:
        TextSetBox(320, 640, 240, 390);
        break;
    case 2:
        TextSetBox(0, 320, 0, 170);
        break;
    case 3:
        TextSetBox(320, 640, 0, 170);
        break;
    }
    TextSetFlags(2, 0);
    if (lbl_803A4620[player] == 0) {
        MenuTextSelected(14);
    } else {
        MenuTextNormal(12);
    }
    TextDraw(gSettingList2[player].title.text, gSettingList2[player].title.length);
    DebugText(": ");
    TextDraw(gSettingList2[player].items[gSettingList2[player].selected].text, gSettingList2[player].items[gSettingList2[player].selected].length);
    DebugText("\n");
    TextSetFlags(2, 0);
    if (lbl_803A4620[player] == 1) {
        MenuTextSelected(14);
    } else {
        MenuTextNormal(12);
    }
    TextDraw(gSettingList3[player].title.text, gSettingList3[player].title.length);
    DebugText(": ");
    TextDraw(gSettingList3[player].items[gSettingList3[player].selected].text, gSettingList3[player].items[gSettingList3[player].selected].length);
    DebugText("\n");
    TextSetFlags(2, 0);
    if (lbl_803A4620[player] == 2) {
        MenuTextSelected(14);
    } else {
        MenuTextNormal(12);
    }
    TextDraw(gSettingList4[player].title.text, gSettingList4[player].title.length);
    DebugText(": ");
    TextDraw(gSettingList4[player].items[gSettingList4[player].selected].text, gSettingList4[player].items[gSettingList4[player].selected].length);
    DebugText("\n");
    TextSetFlags(2, 0);
    if (lbl_803A4620[player] == 3) {
        MenuTextSelected(14);
    } else {
        MenuTextNormal(12);
    }
    TextDraw(gSettingList5[player].title.text, gSettingList5[player].title.length);
    DebugText(": ");
    TextDraw(gSettingList5[player].items[gSettingList5[player].selected].text, gSettingList5[player].items[gSettingList5[player].selected].length);
    DebugText("\n");
}


// Keeps the players' settings while the menu is away (the same copy is made twice below).
static inline void PlayerSettingsSave()
{
    int i;

    lbl_8046DAFC.mask = lbl_804D4DBC;
    for (i = 0; i < PLAYER_COUNT; i++) {
        lbl_8046DAFC.banks[0][i] = gSettingValue1[i];
        lbl_8046DAFC.banks[1][i] = gSettingValue3[i];
        lbl_8046DAFC.banks[2][i] = gSettingValue2[i];
        lbl_8046DAFC.banks[3][i] = gSettingValue4[i];
    }
}

// Changes the state of a player's panel and the joined and ready masks that follow from it (fn_80149AC0 has the whole
// switch four times; here the state is always a constant).
static inline void PanelSetState(int player, int state)
{
    switch (state) {
    case PANEL_OUT:
        lbl_803A4630[player] = PANEL_OUT;
        lbl_804D4DC0 &= ~(1 << player);
        lbl_804D4DBC &= ~(1 << player);
        break;
    case PANEL_JOINED:
        lbl_803A4630[player] = PANEL_JOINED;
        lbl_804D4DC0 &= ~(1 << player);
        lbl_804D4DBC |= 1 << player;
        break;
    case PANEL_SETTINGS:
        lbl_803A4630[player] = PANEL_SETTINGS;
        break;
    case PANEL_READY:
        lbl_803A4630[player] = PANEL_READY;
        lbl_804D4DC0 |= 1 << player;
        break;
    }
}

// 0x80149010: join screen: lets each player join, change his settings and get ready.
extern "C" void fn_80149010(float dt)
{
    int i;
    int j;

    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int select = PadPressed(i, 0, 3);
        int left = PadPressed(i, 0, 5);
        int right = PadPressed(i, 0, 6);
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        switch (lbl_803A4630[i]) {
        case PANEL_OUT:
            if (select == 1) {
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
                PanelSetState(i, PANEL_JOINED);
                lbl_804D4DBC |= 1 << i;
            } else if (back == 1) {
                FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                PlayerSettingsSave();
                MenuGoto(5);
            }
            break;
        case PANEL_JOINED:
            if (down == 1) {
                CursorDown(&lbl_803A4610[i], 2);
            } else if (up == 1) {
                CursorUp(&lbl_803A4610[i], 2);
            } else if (right == 1) {
                switch (lbl_803A4610[i]) {
                case 0:
                    SettingNext(&gSettingList1[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue1[i] = gSettingList1[i].selected + 2;
                    fn_80053FD4(i, gSettingValue1[i]);
                    break;
                }
            } else if (left == 1) {
                switch (lbl_803A4610[i]) {
                case 0:
                    SettingPrev(&gSettingList1[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue1[i] = gSettingList1[i].selected + 2;
                    fn_80053FD4(i, gSettingValue1[i]);
                    break;
                }
            } else if (select == 1) {
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
                switch (lbl_803A4610[i]) {
                case 1:
                    PanelSetState(i, PANEL_SETTINGS);
                    break;
                default:
                    lbl_804D4DC0 |= 1 << i;
                    PanelSetState(i, PANEL_READY);
                    break;
                }
            } else if (back == 1) {
                FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                lbl_804D4DBC &= ~(1 << i);
                PanelSetState(i, PANEL_OUT);
            }
            break;
        case PANEL_SETTINGS:
            if (down == 1) {
                CursorDown(&lbl_803A4620[i], 4);
            } else if (up == 1) {
                CursorUp(&lbl_803A4620[i], 4);
            } else if (right == 1) {
                switch (lbl_803A4620[i]) {
                case 0:
                    SettingNext(&gSettingList2[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue2[i] = gSettingList2[i].selected;
                    fn_80054094(i, gSettingValue2[i]);
                    break;
                case 1:
                    SettingNext(&gSettingList3[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue3[i] = gSettingList3[i].selected;
                    fn_80054104(i, gSettingValue3[i]);
                    break;
                case 2:
                    SettingNext(&gSettingList4[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue4[i] = gSettingList4[i].selected;
                    fn_80053FEC(i, gSettingValue4[i]);
                    break;
                case 3:
                    SettingNext(&gSettingList5[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    EmitterSetChannelWeight(i, gChannelWeights[gSettingList5[i].selected]);
                    break;
                }
            } else if (left == 1) {
                switch (lbl_803A4620[i]) {
                case 0:
                    SettingPrev(&gSettingList2[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue2[i] = gSettingList2[i].selected;
                    fn_80054094(i, gSettingValue2[i]);
                    break;
                case 1:
                    SettingPrev(&gSettingList3[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue3[i] = gSettingList3[i].selected;
                    fn_80054104(i, gSettingValue3[i]);
                    break;
                case 2:
                    SettingPrev(&gSettingList4[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    gSettingValue4[i] = gSettingList4[i].selected;
                    fn_80053FEC(i, gSettingValue4[i]);
                    break;
                case 3:
                    SettingPrev(&gSettingList5[i]);
                    FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
                    EmitterSetChannelWeight(i, gChannelWeights[gSettingList5[i].selected]);
                    break;
                }
            } else if (select == 1) {
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
                PanelSetState(i, PANEL_JOINED);
                lbl_803A4610[i] = 0;
            } else if (back == 1) {
                FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                PanelSetState(i, PANEL_JOINED);
                lbl_803A4610[i] = 0;
            }
            break;
        case PANEL_READY:
            if (PadPressed(i, 0, 2) == 1) {
                if (lbl_804D4DBC == lbl_804D4DC0) {
                    FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
                    PlayerSettingsSave();
                    MenuGoto(13);
                    for (j = 0; j < PLAYER_COUNT; j++) {
                        fn_80053F94(j, lbl_804D4DBC & (1 << j));
                    }
                } else {
                    FxStart(lbl_8046DAA4[SOUND_BUZZER], 0, 0);
                }
            } else if (back == 1) {
                FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                lbl_804D4DC0 &= ~(1 << i);
                PanelSetState(i, PANEL_JOINED);
            }
            break;
        }
    }
}

// 0x80149AC0: opens the join screen: sets up the settings of the four players and applies them. Written out player by
// player: the fourth player's fourth setting is picked from the first player's value (original bug).
extern "C" void fn_80149AC0()
{
    fn_801587B8(0);
    StoreCardDone();
    lbl_804D4DAC = 0;

    gSettingList3[0].title.key = 0x1A7BCCE1;
    StrResolveRef(&gSettingList3[0].title);
    gSettingList3[0].items = gOnOffTexts;
    gSettingList3[0].count = 2;
    gSettingList3[0].selected = gSettingValue3[0];
    gSettingList2[0].title.key = 0x58BA54E5;
    StrResolveRef(&gSettingList2[0].title);
    gSettingList2[0].items = gOnOffTexts;
    gSettingList2[0].count = 2;
    gSettingList2[0].selected = gSettingValue2[0];
    gSettingList1[0].title.key = 0xC0A739E3;
    StrResolveRef(&gSettingList1[0].title);
    gSettingList1[0].items = gSetting1Texts;
    gSettingList1[0].count = 2;
    gSettingList1[0].selected = gSettingValue1[0] - 2;
    gSettingList4[0].title.key = 0x5293A87F;
    StrResolveRef(&gSettingList4[0].title);
    gSettingList4[0].items = gOnOffTexts;
    gSettingList4[0].count = 2;
    gSettingList4[0].selected = gSettingValue4[0];
    gSettingList5[0].title.key = 0xD3B9E6B4;
    StrResolveRef(&gSettingList5[0].title);
    gSettingList5[0].items = gSetting5Texts;
    gSettingList5[0].count = 3;
    gSettingList5[0].selected = 1;

    gSettingList3[1].title.key = 0x1A7BCCE1;
    StrResolveRef(&gSettingList3[1].title);
    gSettingList3[1].items = gOnOffTexts;
    gSettingList3[1].count = 2;
    gSettingList3[1].selected = gSettingValue3[1];
    gSettingList2[1].title.key = 0x58BA54E5;
    StrResolveRef(&gSettingList2[1].title);
    gSettingList2[1].items = gOnOffTexts;
    gSettingList2[1].count = 2;
    gSettingList2[1].selected = gSettingValue2[1];
    gSettingList1[1].title.key = 0xC0A739E3;
    StrResolveRef(&gSettingList1[1].title);
    gSettingList1[1].items = gSetting1Texts;
    gSettingList1[1].count = 2;
    gSettingList1[1].selected = gSettingValue1[1] - 2;
    gSettingList4[1].title.key = 0x5293A87F;
    StrResolveRef(&gSettingList4[1].title);
    gSettingList4[1].items = gOnOffTexts;
    gSettingList4[1].count = 2;
    gSettingList4[1].selected = gSettingValue4[1];
    gSettingList5[1].title.key = 0xD3B9E6B4;
    StrResolveRef(&gSettingList5[1].title);
    gSettingList5[1].items = gSetting5Texts;
    gSettingList5[1].count = 3;
    gSettingList5[1].selected = 1;

    gSettingList3[2].title.key = 0x1A7BCCE1;
    StrResolveRef(&gSettingList3[2].title);
    gSettingList3[2].items = gOnOffTexts;
    gSettingList3[2].count = 2;
    gSettingList3[2].selected = gSettingValue3[2];
    gSettingList2[2].title.key = 0x58BA54E5;
    StrResolveRef(&gSettingList2[2].title);
    gSettingList2[2].items = gOnOffTexts;
    gSettingList2[2].count = 2;
    gSettingList2[2].selected = gSettingValue2[2];
    gSettingList1[2].title.key = 0xC0A739E3;
    StrResolveRef(&gSettingList1[2].title);
    gSettingList1[2].items = gSetting1Texts;
    gSettingList1[2].count = 2;
    gSettingList1[2].selected = gSettingValue1[2] - 2;
    gSettingList4[2].title.key = 0x5293A87F;
    StrResolveRef(&gSettingList4[2].title);
    gSettingList4[2].items = gOnOffTexts;
    gSettingList4[2].count = 2;
    gSettingList4[2].selected = gSettingValue4[2];
    gSettingList5[2].title.key = 0xD3B9E6B4;
    StrResolveRef(&gSettingList5[2].title);
    gSettingList5[2].items = gSetting5Texts;
    gSettingList5[2].count = 3;
    gSettingList5[2].selected = 1;

    gSettingList3[3].title.key = 0x1A7BCCE1;
    StrResolveRef(&gSettingList3[3].title);
    gSettingList3[3].items = gOnOffTexts;
    gSettingList3[3].count = 2;
    gSettingList3[3].selected = gSettingValue3[3];
    gSettingList2[3].title.key = 0x58BA54E5;
    StrResolveRef(&gSettingList2[3].title);
    gSettingList2[3].items = gOnOffTexts;
    gSettingList2[3].count = 2;
    gSettingList2[3].selected = gSettingValue2[3];
    gSettingList1[3].title.key = 0xC0A739E3;
    StrResolveRef(&gSettingList1[3].title);
    gSettingList1[3].items = gSetting1Texts;
    gSettingList1[3].count = 2;
    gSettingList1[3].selected = gSettingValue1[3] - 2;
    gSettingList4[3].title.key = 0x5293A87F;
    StrResolveRef(&gSettingList4[3].title);
    gSettingList4[3].items = gOnOffTexts;
    gSettingList4[3].count = 2;
    gSettingList4[3].selected = gSettingValue4[0];
    gSettingList5[3].title.key = 0xD3B9E6B4;
    StrResolveRef(&gSettingList5[3].title);
    gSettingList5[3].items = gSetting5Texts;
    gSettingList5[3].count = 3;
    gSettingList5[3].selected = 1;

    fn_80053FD4(0, gSettingValue1[0]);
    fn_80053FD4(1, gSettingValue1[1]);
    fn_80053FD4(2, gSettingValue1[2]);
    fn_80053FD4(3, gSettingValue1[3]);
    fn_80054104(0, gSettingValue3[0]);
    fn_80054104(1, gSettingValue3[1]);
    fn_80054104(2, gSettingValue3[2]);
    fn_80054104(3, gSettingValue3[3]);
    fn_80054094(0, gSettingValue2[0]);
    fn_80054094(1, gSettingValue2[1]);
    fn_80054094(2, gSettingValue2[2]);
    fn_80054094(3, gSettingValue2[3]);
    fn_80053FEC(0, gSettingValue4[0]);
    fn_80053FEC(1, gSettingValue4[1]);
    fn_80053FEC(2, gSettingValue4[2]);
    fn_80053FEC(3, gSettingValue4[3]);

    PanelSetState(0, lbl_803A4630[0]);
    PanelSetState(1, lbl_803A4630[1]);
    PanelSetState(2, lbl_803A4630[2]);
    PanelSetState(3, lbl_803A4630[3]);
    MenuSetPanel(320, 250, 580, 310);
}

// TODO (not drafted yet, 0x3CC bytes at 0x8014A27C): level progress / game state routine

// TODO (not drafted yet, 0x44C bytes at 0x8014A648): level progress / game state routine

// TODO (not drafted yet, 0x3F4 bytes at 0x8014AA94): level progress / game state routine

// TODO (not drafted yet, 0x5E4 bytes at 0x8014AE88): level progress / game state routine

// TODO (not drafted yet, 0x3B8 bytes at 0x8014B46C): level progress / game state routine

// Asks the game to load a story level.
static inline void StoryLevelLoad()
{
    LoadLevelMsg load;

    load.unk0 = 0;
    load.level = lbl_803A466C[lbl_804D4DC4].name;
    SendMsg(0x38000000, 0x5600, &load);
}

// "Game Slot:" comes before "\n\n" and "Finished" in the string pool, though the code that uses it is
// fn_8014E9DC: probably a dead-stripped function of this place. Unreferenced here.
static const char* sGameSlotText = "Game Slot:";

// 0x8014AA94: draws the save screen: the three slots (with the level each got to) and the question asked.
extern "C" void fn_8014AA94()
{
    u32 length = -1;
    int i;
    int picture;

    TextBegin();
    TextSetMode(2);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(27);
    TextSetBox(0, 640, 0, 440);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0x9DAB57EC, &length), length);
    picture = AssetFind(0xF2E2BEB8, 0x77626143);
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        if (i == lbl_804D4E00) {
            GhostShotDrawSprite(picture, lbl_803A520C[i].x + 60, lbl_803A520C[i].y + 66, 180, 200, lbl_804D4E08,
                                lbl_804D4E0C, lbl_804D4E10, lbl_804D4E14, 1.0f, 1.0f, 1.0f, 1.0f);
            TextSetSize(22);
        } else {
            GhostShotDrawSprite(picture, lbl_803A520C[i].x + 60, lbl_803A520C[i].y + 66, 180, 200, 16, 16, 16, 192,
                                1.0f, 1.0f, 1.0f, 1.0f);
            TextSetSize(16);
        }
        TextSetFlags(2, 0);
        TextSetBox(lbl_803A520C[i].x - 30, lbl_803A520C[i].x + 150, lbl_803A520C[i].y - 60, lbl_803A520C[i].y + 140);
        TextDraw(StrFindKey(lbl_803A520C[i].titleKey, &length), length);
        TextSetSize(16);
        DebugText("\n\n");
        if (lbl_803A520C[i].used == 1) {
            int level = SaveGetBestLevel(i);

            DebugText(level == 99 ? "Finished" : lbl_803A4784[level].text + 4);
        } else {
            TextSetFlags(2, 0);
            TextDraw(StrFindKey(0xBFDEA17F, &length), length);
        }
    }
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(20);
    TextSetBox(0, 640, 100, 160);
    switch (lbl_804D4E04) {
    case 1:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x7B45F066, &length), length);
        break;
    case 2:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0xED7844C2, &length), length);
        break;
    case 3:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x667A878C, &length), length);
        break;
    }
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(16);
    TextSetBox(0, 640, 0, 72);
    switch (lbl_804D4E04) {
    case 1:
    case 2:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0xDF61DB75, &length), length);
        break;
    case 3:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0xA9CB11E9, &length), length);
        break;
    default:
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x64E37CA0, &length), length);
        break;
    }
}

// 0x8014B824: input of the solo settings screen of the first player (setting and "start" lines).
extern "C" void fn_8014B824(float dt)
{
    int back = PadPressed(0, 0, 4);
    int start = PadPressed(0, 0, 2);
    int select = PadPressed(0, 0, 3);
    select |= start;
    int left = PadPressed(0, 0, 5);
    int right = PadPressed(0, 0, 6);
    int up = PadPressed(0, 0, 0);
    int down = PadPressed(0, 0, 1);

    if (down == 1) {
        CursorDown(&lbl_804D4D80, 2);
    } else if (up == 1) {
        CursorUp(&lbl_804D4D80, 2);
    } else if (right == 1) {
        if (lbl_804D4D80 == 0) {
            SettingNext(&lbl_8046D668);
            FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
            gSettingValue1[0] = lbl_8046D668.selected + 2;
            fn_80053FD4(0, gSettingValue1[0]);
        }
    } else if (left == 1) {
        if (lbl_804D4D80 == 0) {
            SettingPrev(&lbl_8046D668);
            FxStart(lbl_8046DAA4[SOUND_TOGGLE], 0, 0);
            gSettingValue1[0] = lbl_8046D668.selected + 2;
            fn_80053FD4(0, gSettingValue1[0]);
        }
    } else if (select == 1) {
        FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
        if (lbl_804D4D80 != 1) {
            int i;

            for (i = 0; i < PLAYER_COUNT; i++) {
                fn_80053F94(i, 0);
            }
            fn_80053F94(0, 1);
            lbl_804D4DC4 = lbl_8046D6D8.selected;
            fn_80053F84(lbl_804D2EDC);
            ModInfoResetCount();
            StoryLevelLoad();
        } else {
            MenuGoto(9);
        }
        lbl_804D2EDC = 0;
    } else if (back == 1) {
        FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
        MenuGoto(lbl_804D4DFC);
    }
}


// 0x8014BB20: input of the screen with the two lines "story level" (load the first one) and "other".
extern "C" void fn_8014BB20(float dt)
{
    int i;

    lbl_804D2ED8 = 3;
    for (i = 0; i < PLAYER_COUNT; i++) {
        int back = PadPressed(i, 0, 4);
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D7C, 2);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D7C, 2);
        } else if (select == 1) {
            FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            switch (lbl_804D4D7C) {
            case 0: {
                int j;

                lbl_804D2EDC = i;
                for (j = 0; j < PLAYER_COUNT; j++) {
                    fn_80053F94(j, 0);
                }
                fn_80053F94(0, 1);
                lbl_804D4DC4 = 0;
                fn_80053F84(lbl_804D2EDC);
                StoryLevelLoad();
                break;
            }
            case 1:
                lbl_804D2EDC = i;
                MenuGoto(8);
                break;
            }
        } else if (back == 1) {
            FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
            MenuGoto(5);
        }
    }
}


// One line of the join screen: selected in the pulsing colour, size 25, else 23.
static inline void JoinLineStyle(int line)
{
    if (lbl_804D4D78 == line) {
        MenuTextSelected(25);
    } else {
        MenuTextNormal(23);
    }
    TextSetFlags(2, 0);
}

// fn_8014CF5C calls it (auto inlining would expand it there).
#pragma auto_inline off
// 0x8014BD5C: draws the first screen: the three lines, the pictures above and below and "press start".
extern "C" void fn_8014BD5C()
{
    u32 length = -1;

    GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0xB6E97621), 320, 364, 256, 256, 255, 255, 255, lbl_804D2EE0, 1.0f,
                        1.0f, 1.0f, 1.0f);
    TextBegin();
    TextSetMode(2);
    TextSetBox(0, 640, 0, 288);
    TextSetSize(23);
    TextSetAlign(4);
    JoinLineStyle(0);
    TextDraw(StrFindKey(0x9AF9550A, &length), length);
    DebugText("\n");
    JoinLineStyle(1);
    TextDraw(StrFindKey(0x21A6840C, &length), length);
    DebugText("\n");
    JoinLineStyle(2);
    TextDraw(StrFindKey(0x590C5A50, &length), length);
    GhostShotDrawSprite(AssetFind(0xF2E2BEB8, 0x612C24C1), 320, 120, 256, 256, 255, 255, 255, lbl_804D2EE0, 1.0f,
                        1.0f, 1.0f, 1.0f);
    if (lbl_804D2F0C <= 0.0f) {
        TextSetBox(0, 640, 0, 72);
        TextSetSize(16);
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextSetFlags(2, 0);
        TextSetAlign(4);
        TextDraw(StrFindKey(0xCF506289, &length), length);
    }
}
#pragma auto_inline on


// 0x8014C0C0: input of the first screen. With the cheat on, holding three buttons while choosing the first line
// starts it; choosing another line with buttons held sets the match rules of the cheats.
extern "C" void fn_8014C0C0(float dt)
{
    int i;

    if (lbl_804D2F0C > 0.0f) {
        lbl_804D2F0C -= dt;
        return;
    }
    for (i = 0; i < PLAYER_COUNT; i++) {
        int start = PadPressed(i, 0, 2);
        int select = PadPressed(i, 0, 3);
        select |= start;
        int up = PadPressed(i, 0, 0);
        int down = PadPressed(i, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D78, 3);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D78, 3);
        } else if (lbl_804D4D78 == 0 && select == 1 && i == 0) {
            if (lbl_804D4DCC != 0 && PadPressed(i, 0, 11) == 2 && PadPressed(i, 0, 16) == 2 &&
                PadPressed(i, 0, 9) == 2) {
                fn_80049938(1);
                FxStart(FxFind("CheatStart"), 0, 0);
            } else {
                fn_80049938(0);
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            }
            MenuGoto(11);
            lbl_804D2EDC = 0;
        } else if (lbl_804D4D78 != 0 && select == 1) {
            int cheated = 0;

            MinigameSetRule(18, 0);
            MinigameSetRule(15, 0);
            MinigameSetRule(19, 0);
            MinigameSetRule(16, 0);
            MinigameSetRule(17, 0);
            MinigameSetRule(20, 0);
            if (lbl_804D4DCC != 0) {
                if (PadPressed(i, 0, 11) == 2) {
                    MinigameSetRule(16, 1);
                    cheated = 1;
                }
                if (PadPressed(i, 0, 10) == 2) {
                    MinigameSetRule(15, 1);
                    cheated = 1;
                }
                if (PadPressed(i, 0, 16) == 2) {
                    MinigameSetRule(18, 1);
                    cheated = 1;
                }
                if (PadPressed(i, 0, 8) == 2) {
                    MinigameSetRule(19, 1);
                    cheated = 1;
                }
                if (PadPressed(i, 0, 9) == 2) {
                    MinigameSetRule(17, 1);
                    cheated = 1;
                }
            }
            if (cheated) {
                FxStart(FxFind("CheatStart"), 0, 0);
            } else {
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
            }
            switch (lbl_804D4D78) {
            case 1:
                MinigameSetScratch(0);
                MenuGoto(12);
                break;
            case 2:
                MenuGoto(18);
                break;
            }
        }
    }
}


// A line of the solo settings page: "title: choice".
static inline void SoloLine(SettingList* list, int line)
{
    TextSetFlags(2, 0);
    if (lbl_804D4D84 == line) {
        MenuTextSelected(21);
    } else {
        MenuTextNormal(19);
    }
    TextDraw(list->title.text, list->title.length);
    DebugText(": ");
    TextDraw(list->items[list->selected].text, list->items[list->selected].length);
    DebugText("\n");
}

// fn_8014CF5C calls it (auto inlining would expand it there).
#pragma auto_inline off
// 0x8014C4BC: draws the solo settings page (three settings).
extern "C" void fn_8014C4BC(SettingList* a, SettingList* b, SettingList* c)
{
    u32 length = -1;

    TextBegin();
    TextSetMode(2);
    TextSetAlign(4);
    TextSetFlags(2, 0);
    TextSetSize(27);
    TextSetBox(0, 640, 0, 432);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextDraw(StrFindKey(0x6D3F3432, &length), length);
    TextSetBox(0, 640, 0, 275);
    SoloLine(a, 0);
    SoloLine(b, 1);
    SoloLine(c, 2);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(16);
    TextSetFlags(2, 0);
    TextSetBox(0, 640, 0, 72);
    TextDraw(StrFindKey(0x6CBE80DD, &length), length);
}
#pragma auto_inline on


// 0x8014C858: looks the level pictures up and acquires the textures of the menu (fn_8014E6C8 releases them).
extern "C" void fn_8014C858()
{
    for (u32 i = 0; i < LEVEL_NAME_COUNT; i++) {
        lbl_803A466C[i].picture = AssetFind(0xF2E2BEB8, lbl_803A466C[i].pictureKey);
    }
    for (u32 i = 0; i < 12; i++) {
        lbl_803A48A4[i].picture = AssetFind(0xF2E2BEB8, lbl_803A48A4[i].pictureKey);
    }
    for (u32 i = 0; i < 12; i++) {
        lbl_803A4A54[i].picture = AssetFind(0xF2E2BEB8, lbl_803A4A54[i].pictureKey);
    }
    for (u32 i = 0; i < 5; i++) {
        lbl_803A4C04[i].picture = AssetFind(0xF2E2BEB8, lbl_803A4C04[i].pictureKey);
    }
    for (u32 i = 0; i < 2; i++) {
        gModePictures[i].texture = AssetFind(0xF2E2BEB8, gModePictures[i].key);
    }
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xB6E97621));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x612C24C1));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x77626143));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF7DAB617));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF7E8CD98));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF93B01B0));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF91ED2AE));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF92CEA2F));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF875B8A2));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xF8CA45A8));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xDF16785B));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x1AE23BC4));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xA2D20B99));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xDE9DCF02));
    for (u32 i = 0; i < 2; i++) {
        fn_8000F874(gModePictures[i].texture);
    }
    for (u32 i = 0; i < LEVEL_NAME_COUNT; i++) {
        fn_8000F874(lbl_803A466C[i].picture);
    }
    for (u32 i = 0; i < 12; i++) {
        fn_8000F874(lbl_803A48A4[i].picture);
    }
    for (u32 i = 0; i < 12; i++) {
        fn_8000F874(lbl_803A4A54[i].picture);
    }
    for (u32 i = 0; i < 5; i++) {
        fn_8000F874(lbl_803A4C04[i].picture);
    }
    fn_8000F874(AssetFind(0xF2E2BEB8, 0xDAB45817));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x7BEFDCFA));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x7BFDF47B));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x7C0C0BFC));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x7C1A237D));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x803C9EEE));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x58DFFE11));
    fn_8000F874(AssetFind(0xF2E2BEB8, 0x8302FD71));
}


// 0x8014CC10: message handler of the menu bot: 0x41D carries the two commands keyed by their name hash.
extern "C" int fn_8014CC10(void* self, int msg, QueryMsg* m)
{
    switch (msg) {
    case 0x41E:
        return 0;
    case 0x41D:
        switch (m->hash) {
        case 0x99488D00:
            lbl_804D2EBC = lbl_804D2EC0;
            lbl_804D4DA8 = 0;
            return 1;
        case 0x3ED25761:
            if (*(int*)&m->result == 0) {
                lbl_804D4DE8 = 1;
            } else if (*(int*)&m->result == 1) {
                lbl_804D4DE8 = 0;
            }
            return 1;
        default:
            return 0;
        }
    default:
        return 0;
    }
}

// The options as they are handed over by messages 0x7104 (read) and 0x7105 (write).
struct OptionRecord {
    int wideScreen;    // 0x00
    int brightness;    // 0x04  percentage
    int hints;         // 0x08
    int volumeB;       // 0x0c
    int volumeA;       // 0x10
    int toggle;        // 0x14
    int soundMode2;    // 0x18  is option3 (the sound mode) 2?
};

struct OptionMsg {
    int unk00;             // 0x00
    OptionRecord* options; // 0x04
};

// 0x8014CCB4: fills the record with the current options.
extern "C" int fn_8014CCB4(void* data)
{
    OptionRecord* options = ((OptionMsg*)data)->options;

    options->wideScreen = gWideScreen;
    options->brightness = BrightnessGet();
    options->hints = fn_80145D68(0);
    options->volumeB = fn_80170CBC();
    options->volumeA = fn_80170C30();
    options->toggle = lbl_804D2ED0;
    options->soundMode2 = fn_8016E758() == 2 ? 1 : 0;
    return 1;
}

// 0x8014CDA8: applies the options of the record; the sound mode only while the console is set to stereo.
extern "C" int fn_8014CDA8(void* data)
{
    OptionRecord* options = ((OptionMsg*)data)->options;

    gWideScreen = options->wideScreen;
    fn_8000719C((float)options->brightness / 100.0f - 0.5f);
    SetVarInt(0x4B000000, 0xC6D2473B, options->hints);
    fn_80170D48(options->volumeB);
    fn_80170DD4(options->volumeA);
    if (OSGetSoundMode() == 1) {
        fn_8016E6D8(options->soundMode2 + 1);
    }
    lbl_804D2ED0 = options->toggle;
    OptionToggleApply();
    return 1;
}

// 0x8014A27C: draws the story level picker.
extern "C" void fn_8014A27C()
{
    u32 length = -1;

    GhostShotDrawSprite(lbl_803A466C[lbl_8046D6D8.selected].picture, 320, 268, 320, 182, 255, 255, 255,
                        lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
    TextBegin();
    TextSetMode(2);
    TextSetAlign(4);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(27);
    TextSetBox(0, 640, 0, 432);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0xF54E75A5, &length), length);
    if (lbl_804D4E1C > 0.0f) {
        TextSetBox(40, 600, 0, 150);
        TextSetSize(17);
        TextSetFlags(2, 0);
        u8 shade = (int)(40.0f * fn_800A1394(fn_802A1DA4() / 2.5f)) + 215;
        TextSetColor(shade, shade, shade, 255);
        TextSetAlign(1);
        DebugText(StrFindKeySkip(0xC81C9A28));
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextSetSize(16);
        TextSetBox(0, 640, 0, 72);
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x526A6D7D, &length), length);
    } else {
        TextSetBox(0, 640, 0, 168);
        TextSetSize(19);
        TextSetFlags(2, 0);
        if (lbl_804D4D88 == 0) {
            MenuTextSelected(21);
        } else {
            MenuTextNormal(19);
        }
        TextDraw(lbl_8046D6D8.items[lbl_8046D6D8.selected].text, lbl_8046D6D8.items[lbl_8046D6D8.selected].length);
        if (lbl_804D2EC4 == 5) {
            TextSetBox(0, 640, 0, 120);
            if (lbl_804D4D88 == 1) {
                MenuTextSelected(21);
            } else {
                MenuTextNormal(19);
            }
            DebugText(lbl_8046D6F4.title.text);
            DebugText(lbl_8046D6F4.items[lbl_8046D6F4.selected].text);
        }
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextSetSize(16);
        TextSetBox(0, 640, 0, 72);
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x6CBE80DD, &length), length);
    }
}

// 0x8014A648: story level picker: level and save slot; saving takes a moment (lbl_804D4E1C counts down).
extern "C" void fn_8014A648(float dt)
{
    int count = 2;

    if (lbl_804D2EC4 == 11) {
        count = 1;
    }
    if (lbl_804D4E1C > 0.0f) {
        lbl_804D4E1C -= dt;
        if (lbl_804D4E1C < 1.0f) {
            lbl_804D4E1C = 1.0f;
        }
        if (lbl_804D4E1C < 9900.0f) {
            int select = PadPressed(0, 0, 3);
            int back = PadPressed(0, 0, 4);

            if (select == 1 || select == 3) {
                FxStart(lbl_8046DAA4[SOUND_SELECT], 0, 0);
                SaveCommand(2, 0);
            } else if (back == 1 || back == 3) {
                lbl_804D4E1C = 0.0f;
                lbl_804D2EB0 = -1;
                FxStart(lbl_8046DAA4[SOUND_BACK], 0, 0);
                MenuGoto(5);
            }
        }
    } else {
        SettingList* story = &lbl_8046D6D8;
        int* sounds = lbl_8046DAA4;
        SettingList* slot = &lbl_8046D6F4;
        int back = PadPressed(0, 0, 4);
        int start = PadPressed(0, 0, 2);
        int select = PadPressed(0, 0, 3);
        select |= start;
        int left = PadPressed(0, 0, 5);
        int right = PadPressed(0, 0, 6);
        int up = PadPressed(0, 0, 0);
        int down = PadPressed(0, 0, 1);

        if (down == 1) {
            CursorDown(&lbl_804D4D88, count);
        } else if (up == 1) {
            CursorUp(&lbl_804D4D88, count);
        } else if (right == 1) {
            switch (lbl_804D4D88) {
            case 0:
                SettingNext(story);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                break;
            case 1:
                SettingNext(slot);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                break;
            }
        } else if (left == 1) {
            switch (lbl_804D4D88) {
            case 0:
                SettingPrev(story);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                break;
            case 1:
                SettingPrev(slot);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                break;
            }
        } else if (select == 1) {
            FxStart(sounds[SOUND_SELECT], 0, 0);
            lbl_804D2EDC = 0;
            lbl_804D2EB0 = story->selected;
            if (lbl_804D2ECC >= 0) {
                SaveSetSlotName(lbl_804D2ECC, lbl_803A466C[lbl_804D2EB0].name);
                if (story->selected < story->count - 1) {
                    lbl_804D4E1C = 10000.0f;
                } else {
                    SaveCommand(2, 0);
                }
            } else {
                SaveCommand(11, slot->selected - 1);
                SaveCommand(4, slot->selected - 1);
                MenuGoto(8);
            }
        } else if (back == 1) {
            lbl_804D2EB0 = -1;
            FxStart(sounds[SOUND_BACK], 0, 0);
            MenuGoto(5);
        }
    }
}

// 0x8014AE88: the save screen: pick a slot, copy it, delete it or start from it.
extern "C" void fn_8014AE88(float dt)
{
    int* sounds = lbl_8046DAA4;

    lbl_804D4E18 += dt;

    int back = PadPressed(0, 0, 4);
    int start = PadPressed(0, 0, 2);
    int select = PadPressed(0, 0, 3);
    select |= start;
    int left = PadPressed(0, 0, 5);
    int right = PadPressed(0, 0, 6);
    PadPressed(0, 0, 0);
    PadPressed(0, 0, 1);
    int remove = PadPressed(0, 0, 19);
    int copy = PadPressed(0, 0, 18);

    if (right == 1) {
        switch (lbl_804D4E04) {
        case 0:
            if (lbl_804D4E00 < SAVE_SLOT_COUNT - 1) {
                lbl_804D4E00++;
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
            }
            break;
        case 1:
            lbl_804D4E04 = 2;
            FxStart(sounds[SOUND_TOGGLE], 0, 0);
            break;
        }
    } else if (left == 1) {
        switch (lbl_804D4E04) {
        case 0:
            if (lbl_804D4E00 > 0) {
                lbl_804D4E00--;
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
            }
            break;
        case 2:
            FxStart(sounds[SOUND_TOGGLE], 0, 0);
            lbl_804D4E04 = 1;
            break;
        case 1:
            break;
        }
    } else if (copy == 1) {
        FxStart(sounds[SOUND_SELECT], 0, 0);
        SaveSlotPanel* panel = &lbl_803A520C[lbl_804D4E00];
        if (!lbl_803A520C[panel->copyTo1].used) {
            if (SaveCommand(12, lbl_804D4E00 | (panel->copyTo1 << 16)) &&
                SaveCommand(6, 0) == 1) {
                lbl_803A520C[lbl_803A520C[lbl_804D4E00].copyTo1].used = 1;
            }
        } else if (!lbl_803A520C[panel->copyTo2].used) {
            if (SaveCommand(12, lbl_804D4E00 | (panel->copyTo2 << 16)) && SaveCommand(6, 0)) {
                lbl_803A520C[lbl_803A520C[lbl_804D4E00].copyTo2].used = 1;
            }
        } else {
            lbl_804D4E04 = 3;
        }
    } else if (remove == 1) {
        FxStart(sounds[SOUND_SELECT], 0, 0);
        if (lbl_803A520C[lbl_804D4E00].used == 1) {
            lbl_804D4E04 = 1;
        }
    } else if (select == 1) {
        FxStart(sounds[SOUND_SELECT], 0, 0);
        switch (lbl_804D4E04) {
        case 0:
            lbl_804D2EDC = 0;
            SaveCommand(4, lbl_804D4E00);
            if (lbl_803A520C[lbl_804D4E00].used == 1) {
                lbl_804D2ECC = lbl_804D4E00;
                MenuGoto(10);
            } else {
                fn_80059E94();
                SaveSetSlotName(lbl_804D4E00, lbl_803A466C[0].name);
                MenuGoto(8);
            }
            break;
        case 1:
            lbl_804D4E04 = 0;
            break;
        case 2:
            SaveCommand(11, lbl_804D4E00);
            SaveCommand(6, 0);
            lbl_804D4E04 = 0;
            lbl_803A520C[lbl_804D4E00].used = 0;
            break;
        case 3:
            lbl_804D4E04 = 0;
            break;
        }
    } else if (back == 1) {
        FxStart(sounds[SOUND_BACK], 0, 0);
        if (lbl_804D4E04 > 0) {
            lbl_804D4E04 = 0;
        } else {
            lbl_804D2ECC = -1;
            MenuGoto(5);
        }
    }

    switch (lbl_804D4E04) {
    case 0:
        lbl_804D4E08 = 96;
        lbl_804D4E0C = 224;
        lbl_804D4E10 = 96;
        lbl_804D4E14 = 224;
        break;
    case 1:
    case 2:
        lbl_804D4E08 = 224;
        lbl_804D4E0C = 96;
        lbl_804D4E10 = 96;
        lbl_804D4E14 = 224;
        break;
    case 3:
        lbl_804D4E08 = 96;
        lbl_804D4E0C = 96;
        lbl_804D4E10 = 224;
        lbl_804D4E14 = 224;
        break;
    }

    float pulse = 0.5f + 0.5f * __fabsf(fn_800A1394(lbl_804D4E18 * 0.125f));

    lbl_804D4E08 *= pulse;
    lbl_804D4E0C *= pulse;
    lbl_804D4E10 *= pulse;
    lbl_804D4E14 *= pulse;
}

// 0x8014B46C: the solo player's settings page with three of the settings.
extern "C" void fn_8014B46C(float dt)
{
    SettingList* second = &gSoloSetting2;
    int* sounds = lbl_8046DAA4;
    SettingList* third = &gSoloSetting3;
    SettingList* fourth = &gSoloSetting4;
    int back = PadPressed(0, 0, 4);
    int start = PadPressed(0, 0, 2);
    int select = PadPressed(0, 0, 3);
    select |= start;
    int left = PadPressed(0, 0, 5);
    int right = PadPressed(0, 0, 6);
    int up = PadPressed(0, 0, 0);
    int down = PadPressed(0, 0, 1);

    if (down == 1) {
        CursorDown(&lbl_804D4D84, 3);
    } else if (up == 1) {
        CursorUp(&lbl_804D4D84, 3);
    } else if (right == 1) {
            switch (lbl_804D4D84) {
            case 0:
                SettingNext(second);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue2[0] = second->selected;
                fn_80054094(0, gSettingValue2[0]);
                break;
            case 1:
                SettingNext(third);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue3[0] = third->selected;
                fn_80054104(0, gSettingValue3[0]);
                break;
            case 2:
                SettingNext(fourth);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue4[0] = fourth->selected;
                fn_80053FEC(0, gSettingValue4[0]);
                break;
            }
    } else if (left == 1) {
            switch (lbl_804D4D84) {
            case 0:
                SettingPrev(second);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue2[0] = second->selected;
                fn_80054094(0, gSettingValue2[0]);
                break;
            case 1:
                SettingPrev(third);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue3[0] = third->selected;
                fn_80054104(0, gSettingValue3[0]);
                break;
            case 2:
                SettingPrev(fourth);
                FxStart(sounds[SOUND_TOGGLE], 0, 0);
                gSettingValue4[0] = fourth->selected;
                fn_80053FEC(0, gSettingValue4[0]);
                break;
            }
    } else if (select == 1) {
        FxStart(sounds[SOUND_SELECT], 0, 0);
        MenuGoto(8);
        lbl_804D4D80 = 0;
    } else if (back == 1) {
        FxStart(sounds[SOUND_BACK], 0, 0);
        MenuGoto(8);
        lbl_804D4D80 = 0;
    }
}

// 0x8014CEDC: sets the next state from a menu choice (0 or 1).
extern "C" void fn_8014CEDC(int choice) {
    switch (choice) {
    case 0:
        lbl_804D2EC8 = 5;
        break;
    case 1:
        switch (lbl_8046DAFC.unk44) {
        case 1:
            lbl_804D2EC8 = 14;
            break;
        case 0:
            lbl_804D2EC8 = 15;
            break;
        case 2:
            lbl_804D2EC8 = 16;
            break;
        }
        break;
    }
    lbl_804D4DA8 = 0;
}

// Draws a level picker: the level's picture, the title, the level's name and "options" as the two lines to pick from
// (retail has the same block for the pickers of the three modes).
static inline void DrawLevelPicker(int texture, u32 titleKey, u32 nameKey, int cursor)
{
    u32 length = -1;

    GhostShotDrawSprite(texture, 320, 268, 320, 182, 255, 255, 255, lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
    TextBegin();
    TextSetMode(2);
    TextSetAlign(4);
    TextSetSize(27);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetBox(0, 640, 0, 432);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(titleKey, &length), length);
    if (cursor == 0) {
        MenuTextSelected(21);
    } else {
        MenuTextNormal(19);
    }
    TextSetBox(0, 640, 0, 170);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(nameKey, &length), length);
    if (cursor == 1) {
        MenuTextSelected(21);
    } else {
        MenuTextNormal(19);
    }
    TextSetBox(0, 640, 0, 135);
    TextDraw(StrFindKey(0x166CB4F2, &length), length);
    TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
    TextSetSize(16);
    TextSetBox(0, 640, 0, 72);
    TextSetFlags(2, 0);
    TextDraw(StrFindKey(0x6CBE80DD, &length), length);
}

// 0x8014CF5C: draw callback: the panel and the current screen (the one being left while fading).
extern "C" void fn_8014CF5C(void* self, int pass)
{
    int state;

    if (pass != -1 || Fn800816B0() != -1 || lbl_804D4DE4 > 0.0f) {
        return;
    }
    if (lbl_804D4DE0 == 1) {
        return;
    }
    state = lbl_804D2EC4;
    if (lbl_804D2EBC != STATE_FADE) {
        state = lbl_804D2EBC;
    }
    if (lbl_804D4DF4 != 0) {
        fn_8014DCCC(lbl_804D4DEC, lbl_804D4DF0, lbl_804D4DF4, lbl_804D4DF8, lbl_804D2EFC, lbl_804D2F00, lbl_804D2F04,
                    lbl_804D2F08);
    }
    switch (state) {
    case 4:
        break;
    case 5:
        fn_8014BD5C();
        break;
    case 6:
        break;
    case 7: {
        u32 length = -1;

        TextBegin();
        TextSetMode(2);
        TextSetBox(0, 640, 0, 312);
        TextSetSize(19);
        TextSetAlign(4);
        if (lbl_804D4D7C == 0) {
            MenuTextSelected(21);
        } else {
            MenuTextNormal(19);
        }
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x2109F1BF, &length), length);
        DebugText("\n");
        if (lbl_804D4D7C == 1) {
            MenuTextSelected(21);
        } else {
            MenuTextNormal(19);
        }
        TextSetFlags(2, 0);
        TextDraw(StrFindKey(0x2DEFFAFD, &length), length);
        TextSetBox(0, 640, 0, 72);
        TextSetSize(16);
        TextSetFlags(2, 0);
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextSetAlign(4);
        TextDraw(StrFindKey(0x6CBE80DD, &length), length);
        break;
    }
    case 8: {
        u32 length = -1;

        GhostShotDrawSprite(gModePictures[lbl_8046D668.selected].texture, 320, 288, 320, 320, 255, 255, 255,
                            lbl_804D2EE0, 1.0f, 1.0f, 1.0f, 1.0f);
        TextBegin();
        TextSetMode(2);
        TextSetAlign(4);
        TextSetFlags(2, 0);
        TextSetSize(27);
        TextSetBox(0, 640, 0, 432);
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextDraw(StrFindKey(0xFD356751, &length), length);
        TextSetFlags(2, 0);
        TextSetBox(0, 640, 0, 170);
        if (lbl_804D4D80 == 0) {
            MenuTextSelected(21);
        } else {
            MenuTextNormal(19);
        }
        TextDraw(lbl_8046D668.title.text, lbl_8046D668.title.length);
        DebugText(": ");
        TextDraw(lbl_8046D668.items[lbl_8046D668.selected].text, lbl_8046D668.items[lbl_8046D668.selected].length);
        DebugText("\n");
        TextSetFlags(2, 0);
        if (lbl_804D4D80 == 1) {
            MenuTextSelected(21);
        } else {
            MenuTextNormal(19);
        }
        TextDraw(StrFindKey(0x6D3F3432, &length), length);
        DebugText("\n");
        TextSetFlags(2, 0);
        TextSetColor(255, 255, 255, lbl_804D2EE0 & 0xFF);
        TextSetSize(16);
        TextSetBox(0, 640, 0, 72);
        TextDraw(StrFindKey(0x6CBE80DD, &length), length);
        break;
    }
    case 9:
        fn_8014C4BC(&gSoloSetting2, &gSoloSetting3, &gSoloSetting4);
        break;
    case 10:
        fn_8014A27C();
        break;
    case 11:
        fn_8014AA94();
        break;
    case 12:
        fn_801484B4();
        break;
    case 13:
        fn_80147EE0();
        break;
    case 14:
        DrawLevelPicker(lbl_803A48A4[gMode1Picker.selected].picture, 0xBAAC06C9,
                        gMode1Picker.items[gMode1Picker.selected].key, lbl_804D4D90);
        break;
    case 15:
        DrawLevelPicker(lbl_803A4A54[gMode0Picker.selected].picture, 0xBAAC35AB,
                        gMode0Picker.items[gMode0Picker.selected].key, lbl_804D4D94);
        break;
    case 16:
        DrawLevelPicker(lbl_803A4C04[gHuntPicker.selected].picture, 0x9AD71D01,
                        gHuntPicker.items[gHuntPicker.selected].key, lbl_804D4D98);
        break;
    case 17:
        fn_8021E9FC(&lbl_8046DBF8, 0, 0);
        break;
    case 18:
        fn_8021E9FC(&lbl_8046DCDC, 0, 0);
        break;
    case 19:
        fn_80142E9C();
        break;
    case 20:
    case 21:
        break;
    }
}

// 0x8014DCCC: draws the glowing panel behind a screen: a box around (x, y) that fades out over 13 pixels with round
// corners. Every piece is a fan from the centre to two points of the edge.
extern "C" void fn_8014DCCC(int x, int y, int w, int h, int r, int g, int b, int a)
{
    float c;
    float s;
    float nextC;
    float nextS;
    float cx;
    float cy;
    float halfW;
    float halfH;
    float angle;
    int i;

    Draw2DBegin();
    halfW = w / 2.0f;
    halfH = h / 2.0f;
    cx = x;
    cy = y;
    angle = 0.0f;

    c = 13.0f * fn_800A1418(90.0f);
    s = 13.0f * fn_800A1394(90.0f);
    DrawSetTexture(-3);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (s + halfH), 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (s + halfH), 1.0f, 1.0f);
    DrawFlush();
    DrawSetTexture(-3);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (-s - halfH), 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (-s - halfH), 1.0f, 1.0f);
    DrawFlush();

    c = 13.0f * fn_800A1418(0.0f);
    s = 13.0f * fn_800A1394(0.0f);
    DrawSetTexture(-3);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (s + halfH), 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (-s - halfH), 1.0f, 1.0f);
    DrawFlush();
    DrawSetTexture(-3);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (s + halfH), 1.0f, 1.0f);
    DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (-s - halfH), 1.0f, 1.0f);
    DrawFlush();

    for (i = 1; i <= 3; i++) {
        angle += 30.0f;
        nextC = 13.0f * fn_800A1418(angle);
        nextS = 13.0f * fn_800A1394(angle);
        DrawSetTexture(-3);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (s + halfH), 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (nextC + halfW), cy + (nextS + halfH), 1.0f, 1.0f);
        DrawFlush();
        DrawSetTexture(-3);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (s + halfH), 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (-nextC - halfW), cy + (nextS + halfH), 1.0f, 1.0f);
        DrawFlush();
        DrawSetTexture(-3);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (c + halfW), cy + (-s - halfH), 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (nextC + halfW), cy + (-nextS - halfH), 1.0f, 1.0f);
        DrawFlush();
        DrawSetTexture(-3);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, a, cx, cy, 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (-c - halfW), cy + (-s - halfH), 1.0f, 1.0f);
        DrawVertex(r, g, b, 0, cx + (-nextC - halfW), cy + (-nextS - halfH), 1.0f, 1.0f);
        DrawFlush();
        c = nextC;
        s = nextS;
    }
    Draw2DEnd();
}

// 0x8014E46C: load callback: resolves the text tables, finds the menu sounds and restores the settings when the menu
// does not start on the first screen.
extern "C" void fn_8014E46C()
{
    int i;

    StrResolveArray(gChoiceTexts1, 2);
    StrResolveArray(gOnOffTexts, 2);
    StrResolveArray(gChoiceTexts2, 10);
    StrResolveArray(gChoiceTexts3, 2);
    StrResolveArray(gChoiceTexts4, 2);
    StrResolveArray(gSetting1Texts, 2);
    StrResolveArray(lbl_803A4784, 14);
    StrResolveArray(gMode1Titles, 12);
    StrResolveArray(gMode0Titles, 12);
    StrResolveArray(gHuntTitles, 5);
    StrResolveArray(gBotSkillTexts, 4);
    StrResolveArray(gCharacterTexts, 17);
    StrResolveArray(gPlayerSkillTexts, 5);
    StrResolveArray(lbl_803A4F98, 3);
    StrResolveArray(gSetting5Texts, 3);
    if (gSaveLoaded == 2) {
        SaveCommand(8, 0);
    }
    lbl_8046DAA4[SOUND_NAVIGATE] = FxFind("navigate");
    lbl_8046DAA4[SOUND_SELECT] = FxFind("select");
    lbl_8046DAA4[SOUND_BACK] = FxFind("back");
    lbl_8046DAA4[SOUND_BUZZER] = FxFind("Buzzer");
    lbl_8046DAA4[SOUND_SLIDER] = FxFind("Slider");
    lbl_8046DAA4[SOUND_TOGGLE] = FxFind("Toggle");
    lbl_804D2EBC = 5;
    lbl_804D4DA8 = 0;
    if (lbl_804D2EC8 != 5) {
        lbl_804D2EBC = lbl_804D2EC8;
        lbl_804D4DBC = lbl_8046DAFC.mask;
        for (i = 0; i < PLAYER_COUNT; i++) {
            gSettingValue1[i] = lbl_8046DAFC.banks[0][i];
            gSettingValue3[i] = lbl_8046DAFC.banks[1][i];
            gSettingValue2[i] = lbl_8046DAFC.banks[2][i];
            gSettingValue4[i] = lbl_8046DAFC.banks[3][i];
            fn_80053F94(i, lbl_804D4DBC & (1 << i));
            fn_80053FD4(i, gSettingValue1[i]);
            fn_80054104(i, gSettingValue3[i]);
            fn_80054094(i, gSettingValue2[i]);
            fn_80053FEC(i, gSettingValue4[i]);
        }
    }
    fn_80007244(1.0f);
}


// 0x8014E6C8: unload callback: releases the font and the textures fn_8014C858 acquired.
extern "C" void fn_8014E6C8()
{
    if (lbl_804D2EB8 != -1) {
        FontRelease(lbl_804D2EB8);
    }
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xB6E97621));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x612C24C1));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x77626143));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF7DAB617));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF7E8CD98));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF93B01B0));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF91ED2AE));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF92CEA2F));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF875B8A2));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xF8CA45A8));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xDF16785B));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x1AE23BC4));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xA2D20B99));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xDE9DCF02));
    for (u32 i = 0; i < 2; i++) {
        fn_8000F60C(gModePictures[i].texture);
    }
    for (u32 i = 0; i < LEVEL_NAME_COUNT; i++) {
        fn_8000F60C(lbl_803A466C[i].picture);
    }
    for (u32 i = 0; i < 12; i++) {
        fn_8000F60C(lbl_803A48A4[i].picture);
    }
    for (u32 i = 0; i < 12; i++) {
        fn_8000F60C(lbl_803A4A54[i].picture);
    }
    for (u32 i = 0; i < 5; i++) {
        fn_8000F60C(lbl_803A4C04[i].picture);
    }
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0xDAB45817));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x7BEFDCFA));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x7BFDF47B));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x7C0C0BFC));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x7C1A237D));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x803C9EEE));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x58DFFE11));
    fn_8000F60C(AssetFind(0xF2E2BEB8, 0x8302FD71));
    lbl_804D2EC8 = 5;
    lbl_8046D6D8.selected = 0;
}


// Clears the save slots' panels and starts reading them again (retail has the block twice).
static inline void SaveSlotsClear()
{
    int i;

    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        lbl_803A520C[i].used = 0;
        SaveCommand(11, i);
    }
}

// Takes back the unlocks of every zone except the ones marked as kept (0x20), and the unlock count (retail has the
// block three times).
static inline void ZonesReset()
{
    int i;

    for (i = 0; i < ZONE_FLAG_COUNT; i++) {
        if ((lbl_803A5008[i].mask & 0x20) == 0) {
            lbl_803A5008[i].mask = 0;
        }
    }
    lbl_804D4DDC = 0;
}

// Reads the save slots again and works out what is unlocked (retail has the block twice).
static inline void SaveSlotsReload()
{
    int i;

    fn_801587B8(0);
    lbl_804D5860 = 0;
    SaveCommand(8, 0);
    for (i = 0; i < SAVE_SLOT_COUNT; i++) {
        lbl_803A520C[i].used = SaveCommand(9, i);
    }
    ZonesReset();
    UnlockAdvance(SaveResetOptions());
}

// 0x8014E9DC: update callback: the attract loop's restart, the fade, the current screen (each one sets itself up the
// first time) and the memory card.
extern "C" void fn_8014E9DC(void* self, float dt)
{
    int i;
    int count;

    if (lbl_804D4DE4 > 0.0f) {
        lbl_804D4DE4 -= dt;
    }
    if (Fn800816B0() != -1) {
        if (PadFirstPressedChannel() != -1) {
            ActorPlayAnim(0x4E000000, 0x290FE5C1, 0x4E000000);
            lbl_804D4DE4 = 500.0f;
            SltRelease(0);
            SltRelease(0);
        }
        return;
    }
    if (PadFirstPressedChannel() != -1) {
        ActorPlayAnim(0x4E000000, 0x290FE5C1, 0x4E000000);
    }
    ScreenPrintf("AttractLoopPlaying=%d\n", lbl_804D4DE8);
    if (lbl_804D4DE8 != 0) {
        return;
    }

    lbl_804D4DD8 = (int)(40.0f * fn_800A1394(fn_802A1DA4() / 2.5f)) - 40;
    if (lbl_804D2EBC == STATE_FADE) {
        lbl_804D4DB0 += dt;
        if (lbl_804D4DB0 >= 400.0f) {
            lbl_804D4DB0 = 400.0f;
            lbl_804D2EBC = lbl_804D2EC0;
            lbl_804D4DA8 = 0;
            lbl_804D4DE0 = 0;
        }
    } else {
        lbl_804D4DB0 = lbl_804D4DB0 - dt > 0.0f ? lbl_804D4DB0 - dt : 0.0f;
    }
    if (lbl_804D4DE0 == 1) {
        return;
    }

    switch (lbl_804D2EBC) {
    case 4:
        if (lbl_804D4DA8 == 0) {
            lbl_804D4DA8 = 1;
        }
        if (PadFindPressedPlayer(0, 2) != -1 || PadFindPressedPlayer(0, 3) != -1) {
            MenuGoto(5);
        }
        break;
    case 5:
        if (lbl_804D4DA8 == 0) {
            lbl_804D4DBC = 0;
            lbl_804D4DC0 = 0;
            lbl_804D2ED8 = 3;
            lbl_803A4630[0] = PANEL_OUT;
            lbl_803A4630[1] = PANEL_OUT;
            lbl_803A4630[2] = PANEL_OUT;
            lbl_803A4630[3] = PANEL_OUT;
            MenuSetPanel(320, 220, 300, 160);
            lbl_804D2ECC = -1;
            lbl_804D4DA8 = 1;
        }
        fn_8014C0C0(dt);
        break;
    case 7:
        if (lbl_804D4DA8 == 0) {
            lbl_804D4DA8 = 1;
        }
        fn_8014BB20(dt);
        break;
    case 8:
        if (lbl_804D4DA8 == 0) {
            lbl_8046D668.title.key = 0xC0A739E3;
            StrResolveRef(&lbl_8046D668.title);
            lbl_8046D668.items = gSetting1Texts;
            lbl_8046D668.count = 2;
            lbl_8046D668.selected = gSettingValue1[0] - 2;
            fn_80053FD4(0, gSettingValue1[0]);
            fn_80054094(0, gSettingValue2[0]);
            fn_80054104(0, gSettingValue3[0]);
            fn_80053FEC(0, gSettingValue4[0]);
            for (i = 0; i < PLAYER_COUNT; i++) {
                fn_80053F94(i, 0);
            }
            fn_80053F94(0, 1);
            MenuSetPanel(320, 133, 540, 100);
            if (lbl_804D2EC4 == 10 || lbl_804D2EC4 == 11) {
                lbl_804D4DFC = lbl_804D2EC4;
            }
            lbl_804D4DA8 = 1;
        }
        fn_8014B824(dt);
        break;
    case 9:
        if (lbl_804D4DA8 == 0) {
            gSoloSetting2.title.key = 0x58BA54E5;
            StrResolveRef(&gSoloSetting2.title);
            gSoloSetting2.items = gOnOffTexts;
            gSoloSetting2.count = 2;
            gSoloSetting2.selected = gSettingValue2[0];
            gSoloSetting3.title.key = 0x1A7BCCE1;
            StrResolveRef(&gSoloSetting3.title);
            gSoloSetting3.items = gOnOffTexts;
            gSoloSetting3.count = 2;
            gSoloSetting3.selected = gSettingValue3[0];
            gSoloSetting4.title.key = 0x5293A87F;
            StrResolveRef(&gSoloSetting4.title);
            gSoloSetting4.items = gOnOffTexts;
            gSoloSetting4.count = 2;
            gSoloSetting4.selected = gSettingValue4[0];
            for (i = 0; i < PLAYER_COUNT; i++) {
                fn_80053F94(i, 0);
            }
            fn_80053F94(0, 1);
            MenuSetPanel(320, 225, 460, 128);
            lbl_804D4DA8 = 1;
        }
        fn_8014B46C(dt);
        break;
    case 10:
        if (lbl_804D4DA8 == 0) {
            if (lbl_804D2ECC >= 0) {
                count = SaveGetBestLevel(lbl_804D2ECC) + 1;
                if ((u32)count >= LEVEL_NAME_COUNT) {
                    count = LEVEL_NAME_COUNT - 1;
                }
            } else {
                count = LEVEL_NAME_COUNT;
            }
            lbl_8046D6D8.title.key = 0xC03DB7B6;
            StrResolveRef(&lbl_8046D6D8.title);
            lbl_8046D6D8.count = count;
            lbl_8046D6D8.items = lbl_803A4784;
            if (lbl_804D2EB0 > 0) {
                lbl_8046D6D8.selected = lbl_804D2EB0;
            } else if (lbl_804D2ECC >= 0) {
                lbl_8046D6D8.selected = count - 1;
            } else {
                lbl_8046D6D8.selected = 0;
            }
            lbl_8046D6F4.title.text = "Game Slot:";
            lbl_8046D6F4.items = gSlotNames;
            lbl_8046D6F4.count = 4;
            lbl_8046D6F4.selected = 3;
            MenuSetPanel(320, 133, 300, 110);
            lbl_804D4E1C = 0.0f;
            lbl_804D4DA8 = 1;
        }
        fn_8014A648(dt);
        break;
    case 11:
        if (lbl_804D4DA8 == 0) {
            lbl_804D5860 = 1;
            for (i = 0; i < SAVE_SLOT_COUNT; i++) {
                lbl_803A520C[i].used = 0;
                SaveCommand(11, i);
            }
            fn_801587B8(0);
            StoreCardDone();
            lbl_804D4DAC = 0;
            for (i = 0; i < SAVE_SLOT_COUNT; i++) {
                lbl_803A520C[i].used = SaveCommand(9, i);
            }
            lbl_804D4E18 = 0.0f;
            MenuSetPanel(320, 230, 0, 0);
            lbl_804D2ECC = -1;
            lbl_804D5860 = 0;
            lbl_8046D6D8.selected = 0;
            lbl_804D4DA8 = 1;
        }
        fn_8014AE88(dt);
        break;
    case 12:
        if (lbl_804D4DA8 == 0) {
            fn_80149AC0();
            lbl_804D4DA8 = 1;
        }
        fn_80149010(dt);
        break;
    case 13:
        if (lbl_804D4DA8 == 0) {
            MenuSetPanel(320, 240, 560, 260);
            lbl_804D4DA8 = 1;
        }
        fn_80148218(dt);
        break;
    case 14:
        if (lbl_804D4DA8 == 0) {
            gMode1Picker.title.key = 0xC03DB7B6;
            StrResolveRef(&gMode1Picker.title);
            gMode1Picker.items = gMode1Titles;
            gMode1Picker.count = 12;
            if (lbl_804D2EB4 > 0) {
                gMode1Picker.selected = lbl_804D2EB4;
            } else if (lbl_804D2EC8 != 5) {
                lbl_804D2ED8 = lbl_8046DAFC.unk44;
                gMode1Picker.selected = lbl_8046DAFC.level[1];
            } else {
                gMode1Picker.selected = 0;
            }
            MenuSetPanel(320, 152, 200, 40);
            lbl_804D4DA8 = 1;
        }
        fn_80146738(dt);
        break;
    case 15:
        if (lbl_804D4DA8 == 0) {
            gMode0Picker.title.key = 0xC03DB7B6;
            StrResolveRef(&gMode0Picker.title);
            gMode0Picker.items = gMode0Titles;
            gMode0Picker.count = 12;
            if (lbl_804D2EB4 > 0) {
                gMode0Picker.selected = lbl_804D2EB4;
            } else if (lbl_804D2EC8 != 5) {
                lbl_804D2ED8 = lbl_8046DAFC.unk44;
                gMode0Picker.selected = lbl_8046DAFC.level[0];
            } else {
                gMode0Picker.selected = 0;
            }
            MenuSetPanel(320, 152, 200, 40);
            lbl_804D4DA8 = 1;
        }
        fn_80146318(dt);
        break;
    case 16:
        if (lbl_804D4DA8 == 0) {
            gHuntPicker.title.key = 0xC03DB7B6;
            StrResolveRef(&gHuntPicker.title);
            gHuntPicker.items = gHuntTitles;
            gHuntPicker.count = 5;
            if (lbl_804D2EB4 > 0) {
                gHuntPicker.selected = lbl_804D2EB4;
            } else if (lbl_804D2EC8 != 5) {
                lbl_804D2ED8 = lbl_8046DAFC.unk44;
                gHuntPicker.selected = lbl_8046DAFC.level[2];
            } else {
                gHuntPicker.selected = 0;
            }
            MenuSetPanel(320, 152, 200, 40);
            lbl_804D4DA8 = 1;
        }
        fn_80145F00(dt);
        break;
    case 17:
        if (lbl_804D4DA8 == 0) {
            fn_80146B50();
            lbl_804D4DA8 = 1;
        }
        fn_8021F120(&lbl_8046DBF8, dt);
        MenuPageInput(&lbl_8046DBF8);
        switch (MenuPageRun(&lbl_8046DBF8)) {
        case -1:
            MenuPageClear(&lbl_8046DBF8);
            MenuGoto(lbl_804D2EC4);
            break;
        case 1:
            MinigameLoadRules(lbl_8046DBE8);
            MinigameSetScratch(1);
            MenuPageClear(&lbl_8046DBF8);
            MenuGoto(19);
            break;
        }
        break;
    case 18:
        if (lbl_804D4DA8 == 0) {
            fn_80145378();
            lbl_804D4DA8 = 1;
        }
        fn_80144D8C(dt);
        break;
    case 19:
        if (lbl_804D4DA8 == 0) {
            fn_80144A8C();
            lbl_804D4DA8 = 1;
        }
        fn_801437D4(dt);
        break;
    case 6:
    case 20:
    case 21:
        break;
    }

    lbl_804D2EE0 = (int)(255.0f - 0.6375f * lbl_804D4DB0);

    switch (StoreCardDone()) {
    case -1:
        SaveSlotsClear();
        ZonesReset();
        if (lbl_804D2EBC == 10 ||
            ((lbl_804D2EBC == STATE_FADE || lbl_804D2EBC == STATE_FADE + 1) && lbl_804D2EC0 == 10)) {
            lbl_804D2EB0 = -1;
            MenuGoto(11);
        }
        break;
    case 0:
        if (lbl_804D4DAC == 1 && lbl_804D2EBC != STATE_FADE && lbl_804D2EBC != STATE_FADE + 1 && lbl_804D2EBC != 5) {
            if (lbl_804D2EBC == 11) {
                lbl_804D5860 = 1;
            }
            SaveSlotsReload();
            lbl_804D4DAC = 0;
            if (lbl_804D2EBC == 8 || lbl_804D2EBC == 9 ||
                ((lbl_804D2EBC == STATE_FADE || lbl_804D2EBC == STATE_FADE + 1) &&
                 (lbl_804D2EC0 == 8 || lbl_804D2EC0 == 9))) {
                lbl_804D2EB0 = -1;
                MenuGoto(11);
            }
        }
        break;
    case 1:
        if (lbl_804D2EBC != 5 && lbl_804D2EBC != STATE_FADE && lbl_804D2EBC != STATE_FADE + 1) {
            if (lbl_804D2EBC == 11) {
                lbl_804D5860 = 1;
            }
            SaveSlotsReload();
            if (lbl_804D2EBC == 8 || lbl_804D2EBC == 9 ||
                ((lbl_804D2EBC == STATE_FADE || lbl_804D2EBC == STATE_FADE + 1) &&
                 (lbl_804D2EC0 == 8 || lbl_804D2EC0 == 9))) {
                lbl_804D2EB0 = -1;
                MenuGoto(11);
            }
        } else {
            lbl_804D4DAC = 1;
        }
        break;
    }
}

// 0x8014FA70: create callback: resets the menu's state, the default settings and the unlocked zones from the save.
extern "C" void fn_8014FA70(void* self)
{
    int i;

    fn_80008790(ClearSelection, 0, &lbl_8046D668);
    lbl_804D4DB4 = self;
    lbl_804D2EBC = -1;
    lbl_804D4DC4 = 0;
    lbl_804D4DC8 = 0;
    lbl_804D2ED4 = 1;
    lbl_804D2ED8 = 3;
    lbl_804D2EDC = -1;
    lbl_804D4DBC = 0;
    lbl_804D4DC0 = 0;
    for (i = 0; i < PLAYER_COUNT; i++) {
        gSettingValue1[i] = 2;
        gSettingValue2[i] = 1;
        gSettingValue3[i] = 0;
        gSettingValue4[i] = 1;
    }
    ZonesReset();
    UnlockAdvance(SaveResetOptions());
    lbl_804D2EB0 = -1;
    lbl_804D2EB4 = -1;
    lbl_804D4DAC = 0;
    lbl_804D4DD0 = 0;
    lbl_804D4DCC = 0;
}


// 0x8014FCB4: does a zone have all the given progress flags?
int ZoneHasFlags(const char* name, u32 mask)
{
    u32 i;

    if (lbl_804D4DA4 != 0) {
        return 1;
    }
    for (i = 0; i != ZONE_FLAG_COUNT; i++) {
        if (stricmp(name, lbl_803A5008[i].name) == 0 && (mask & lbl_803A5008[i].mask) != 0) {
            return 1;
        }
    }
    return 0;
}

// 0x8014FD54: how many more pickups until the next unlock (HostUnlockCount)
int HostUnlockCount()
{
    UnlockEntry* e = lbl_803A50B8;
    int i;

    for (i = 0; i < 16; e++, i++) {
        if (lbl_804D4DDC < e->threshold) {
            return lbl_803A50B8[i].threshold - lbl_804D4DDC;
        }
    }
    return 0;
}

// 0x8014FDA8: advances the count and applies the unlocks passed. Same block as UnlockAdvance, written out: retail's
// registers here are those of a function's own locals, and the callers that inline the block come before it.
const char* HostUnlockName(int delta)
{
    UnlockEntry* before = UnlockFind();
    UnlockEntry* after;
    UnlockEntry* e;
    u32 i;
    u32 length;

    lbl_804D4DDC += delta;
    after = UnlockFind();
    if (before != 0 && after != 0 && after != before) {
        for (e = before; e != after; e++) {
            for (i = 0; i != ZONE_FLAG_COUNT; i++) {
                if (stricmp(lbl_803A5008[i].name, e->name) == 0) {
                    lbl_803A5008[i].mask |= e->flags;
                }
            }
        }
        return StrFindKey(before->key, &length);
    }
    return 0;
}

// 0x8014FEE4: unlock entry by index
extern "C" UnlockEntry* fn_8014FEE4(int index)
{
    if (index < 0 || index > UNLOCK_COUNT - 1) {
        return 0;
    }
    return &lbl_803A50B8[index];
}

// 0x8014FF10: index of a level name, or 99
extern "C" u32 fn_8014FF10(char* name)
{
    u32 i;

    strupr(name);
    for (i = 0; i < LEVEL_NAME_COUNT; i++) {
        if (strcmp(lbl_803A466C[i].name, name) == 0) {
            return i;
        }
    }
    return 99;
}

// 0x8014FF88: clears a selection
void ClearSelection()
{
    lbl_804D2EBC = -1;
}

// 0x8014FF94: stores a value in a bank for a valid slot
extern "C" void fn_8014FF94(int bank, int slot, int value)
{
    if ((lbl_8046DAFC.mask & (1 << slot)) == 0) {
        return;
    }
    switch (bank) {
    case 0:
        lbl_8046DAFC.banks[0][slot] = value;
        break;
    case 1:
        lbl_8046DAFC.banks[1][slot] = value;
        break;
    case 2:
        lbl_8046DAFC.banks[2][slot] = value;
        break;
    case 3:
        lbl_8046DAFC.banks[3][slot] = value;
        break;
    }
}
