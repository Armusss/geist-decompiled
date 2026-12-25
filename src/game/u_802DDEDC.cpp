// u_802DDEDC.cpp: memory card UI and card state machines (0x802DDEDC-0x802E2F08).
// MemCard.c: the "memory card needs to be formatted / saving / loading" message box, and the
// CARDGuide1 check-file, format (Fig2) and save-file state machines that talk to the SDK card
// functions and report progress with OSReport.  The later functions (0x802E0B1C on) are the
// save/load menu pages built on top of them.  Names are descriptive guesses; unmatched against
// retail so far.

#include "game/string.h"
#include "game/msg.h"
#include "game/types.h"

typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define NULL 0

struct Color4 {
    u8 r, g, b, a;
};

// SDK card types (only the parts used here).
struct CARDFileInfo {
    int chan;       // 0x00
    int fileNo;     // 0x04
    int offset;     // 0x08
    int length;     // 0x0C
    u16 iBlock;     // 0x10
};

struct CARDStat {
    char fileName[32];      // 0x00
    u32 length;             // 0x20
    u32 time;               // 0x24
    u8 gameName[4];         // 0x28
    u8 company[2];          // 0x2C
    u8 bannerFormat;        // 0x2E
    u8 pad2F;
    u32 iconAddr;           // 0x30
    u16 iconFormat;         // 0x34
    u16 iconSpeed;          // 0x36
    u32 commentAddr;        // 0x38
    u32 offsetBanner;       // 0x3C
    u32 offsetBannerTlut;   // 0x40
    u32 offsetIcon[8];      // 0x44
    u32 offsetIconTlut;     // 0x64
    u32 offsetData;         // 0x68
};

extern "C" {
int sprintf(char* s, const char* fmt, ...);
char* strcpy(char* dst, const char* src);
char* strstr(const char* s, const char* sub);
void* memset(void* dst, int c, u32 n);
void OSReport(const char* msg, ...);
void OSPanic(const char* file, int line, const char* msg, ...);
u16 OSGetFontEncode(void);
void DCFlushRange(void* addr, u32 nBytes);
void DCInvalidateRange(void* addr, u32 nBytes);
char* strncpy(char* dst, const char* src, u32 n);
void* memcpy(void* dst, const void* src, u32 n);
int CARDRead(CARDFileInfo* info, void* buf, int length, int offset);
int CARDProbe(int chan);
int CARDProbeEx(int chan, int* memSize, int* sectorSize);
int CARDMount(int chan, void* workArea, void* detachCallback);
int CARDUnmount(int chan);
int CARDCheck(int chan);
int CARDFormat(int chan);
int CARDUnformat(int chan);
int CARDOpen(int chan, const char* name, CARDFileInfo* info);
int CARDClose(CARDFileInfo* info);
int CARDCreate(int chan, const char* name, u32 size, CARDFileInfo* info);
int CARDWrite(CARDFileInfo* info, void* buf, int length, int offset);
int CARDFastDelete(int chan, int fileNo);
int CARDRename(int chan, const char* oldName, const char* newName);
int CARDGetStatus(int chan, int fileNo, CARDStat* stat);
int CARDSetStatus(int chan, int fileNo, CARDStat* stat);
int CARDFreeBlocks(int chan, int* bytesNotUsed, int* filesNotUsed);
}

// Functions called from other units under their placeholder names.
struct CardSaveDesc;
struct Actor;
struct Beh;
extern "C" int fn_802DDEDC(float dt, int msgId, int flag, int mode);
extern "C" int fn_802DE64C(int msgId, int* out);
extern "C" void fn_802E14B0(const char* fileName, const char* title, const char* subtitle, int size,
                        int* buf, int dataSize, const void* icon, const void* banner,
                        CardSaveDesc* desc);
extern "C" int fn_802E1728(int* m, int flagB);
extern "C" int fn_802E1B38(int* m);
extern "C" int fn_802E1BBC(int* m, int op);
extern "C" void fn_802E1C10(int* m);
extern "C" void fn_802E1C1C(int* m);
extern "C" void fn_802E1C48(int* m, int chan, CardSaveDesc* desc, void* workArea);
extern "C" int fn_802E29F0(void);
extern "C" int fn_802E29F8(Actor* a, Beh* beh, int msg);
extern "C" int fn_802E2C30(Actor* a, Beh* beh);
extern "C" int fn_802E2D98(void* unused, Beh* beh);
extern "C" int fn_802E2DD0(Actor* a, Beh* beh);

float LoadingTime(void);
extern "C" {
int fn_800059D0(int button);
void fn_800EBED8(int style, int height);
void fn_800EC0C4(int style, int height);
void fn_800EC214(int style, int oldHeight, int newHeight);
void fn_800ECB18(void);
void fn_800EBBB8(float scale, int x, int y);
void fn_801EA880(const char* text, Color4* color, int x, int y, int font, int a, int b);
void fn_801EAEAC(void);
}

// One message of the card message table: text, a choice count and up to five
// (label, result) choices.  The table ends with an id of -0x80.
struct CardChoice {
    const char* label;      // 0x00
    int result;             // 0x04
};

struct CardMsg {
    int id;                 // 0x00
    const char* text;       // 0x04
    int count;              // 0x08: <0 timed message, else number of choices
    int defaultSel;         // 0x0C
    CardChoice choice[5];   // 0x10
};

// Message table, one block per font encoding (0x803C57F0).
CardMsg gCardMsgs[2][25] = {
    {  // language 0
        { -16, "THE MEMORY CARD IN SLOT %s IS CORRUPTED AND\nNEEDS TO BE FORMATTED.\nDO YOU WANT TO FORMAT?", 3, 0, {{"RETRY",4},{"FORMAT MEMORY CARD",1},{"CONTINUE WITHOUT %s",2},{NULL,0},{NULL,0}} },
        { -19, "THE MEMORY CARD IN SLOT %s IS DAMAGED\nAND CANNOT BE USED.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -18, "THE MEMORY CARD IN SLOT %s IS INCOMPATIBLE\nWITH THIS GAME AND CANNOT BE USED.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -17, "NO MEMORY CARD FOUND IN SLOT %s.  PLEASE\nINSERT A MEMORY CARD WITH AT LEAST 1 FILE\nAND 2 BLOCKS OF FREE SPACE TO SAVE GAME\nDATA.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -26, "THE GEIST FILE IN SLOT %s IS CORRUPT AND\nMUST BE DELETED.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -27, "THERE IS RESTORABLE DATA ON THE MEMORY CARD\nIN SLOT %s. THIS DATA WILL BE RESTORED.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -29, "THERE IS NOT ENOUGH SPACE ON THE MEMORY\nCARD IN SLOT %s.  GEIST REQUIRES 1 FILE AND 2\nBLOCKS TO CREATE A NEW SAVE FILE.", 3, 0, {{"RETRY",4},{"MANAGE MEMORY CARD",5},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0}} },
        { -28, "THERE IS NOT ENOUGH SPACE ON THE MEMORY\nCARD IN SLOT %s.  GEIST REQUIRES 1 FILE AND 2\nBLOCKS TO CREATE A NEW SAVE FILE.", 3, 0, {{"RETRY",4},{"MANAGE MEMORY CARD (UNSAVED DATA WILL BE LOST)",5},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0}} },
        { -38, "THE GEIST FILE ON THE MEMORY CARD IN SLOT %s\nIS CORRUPTED.  THIS FILE NEEDS TO BE DELETED.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -39, "THE GEIST FILE CANNOT BE FOUND ON THE\nMEMORY CARD IN SLOT %s.", 2, 1, {{"OKAY",1},{"RETRY",4},{NULL,0},{NULL,0},{NULL,0}} },
        { -37, "READ COMPLETE.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -36, "READ FAILED.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -15, "THE DEVICE IN SLOT %s IS NOT SUPPORTED.\nREPLACE WITH A MEMORY CARD.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -59, "DO YOU WANT TO OVERWRITE THE GEIST SAVE FILE\nON THE MEMORY CARD IN SLOT %s?", 2, 1, {{"YES",1},{"NO",2},{NULL,0},{NULL,0},{NULL,0}} },
        { -58, "COMPLETED.", -1500, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -57, "SAVE FAILED.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -56, "THE MEMORY CARD IN SLOT %s IS DAMAGED\nAND CANNOT BE USED.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -14, "THE MEMORY CARD IN SLOT %s IS CORRUPTED AND\nNEEDS TO BE FORMATTED.\nDO YOU WANT TO FORMAT?", 3, 0, {{"RETRY",4},{"FORMAT MEMORY CARD",1},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0}} },
        { -13, "FORMATTING THE MEMORY CARD IN SLOT %s WILL\nERASE ALL PREVIOUSLY SAVED DATA.  CONTINUE?", 2, 1, {{"YES",1},{"NO",2},{NULL,0},{NULL,0},{NULL,0}} },
        { -12, "FAILED TO FORMAT THE MEMORY CARD. THE\nMEMORY CARD IS DAMAGED AND CANNOT BE USED.", 2, 0, {{"RETRY",4},{"CONTINUE WITHOUT %s",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -11, "FAILED TO FORMAT THE MEMORY CARD IN SLOT %s\nBECAUSE IT WAS REMOVED.  OPERATION WILL\nCONTINUE.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -10, "FORMAT COMPLETE.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -3, "FORMATTING MEMORY CARD IN SLOT %s\nPLEASE DO NOT TOUCH THE MEMORY CARD\nOR POWER BUTTON.", -100, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -2, "WRITING TO THE MEMORY CARD.\nPLEASE DO NOT TOUCH THE MEMORY\nCARD IN SLOT %s OR POWER BUTTON.", -1500, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -0x80, NULL, 0, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
    },
    {  // language 1
        { -16, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\315\n\203f\201[\203^\202\252\202\261\202\355\202\352\202\304\202\242\202\351\202\314\202\305\217\211\212\372\n\211\273\202\252\225K\227v\202\305\202\267", 2, 0, {{"\217\211\212\372\211\273\202\267\202\351",1},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",2},{NULL,0},{NULL,0},{NULL,0}} },
        { -19, "\203X\203\215\203b\203g%s\202\311\202\263\202\263\202\301\202\304\202\242\202\351\n\202\340\202\314\202\315\202\261\202\355\202\352\202\304\202\242\202\351\202\314\202\305\n\216g\227p\202\305\202\253\202\334\202\271\202\361", 2, 0, {{"\203\212\203g\203\211\203C",4},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -18, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\n\202\315\202\261\202\314\203Q\201[\203\200\202\305\202\315\216g\227p\202\305\202\253\202\334\n\202\271\202\361", 2, 0, {{"\203\212\203g\203\211\203C",4},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -17, "\203X\203\215\203b\203g%s\202\311\211\275\202\340\202\263\202\263\202\301\202\304\202\242\202\334\202\271\202\361", 2, 0, {{"\203\212\203g\203\211\203C",4},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -26, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\203J\201[\203h\202\311\202\315\n\202\261\202\355\202\352\202\275\203f\201[\203^\202\252\221\266\215\335\202\265\202\334\202\267\n\202\261\202\314\203f\201[\203^\202\315\215\355\217\234\202\263\202\352\202\334\202\267", 1, 0, {{"\215\355\217\234",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -27, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\311\n\202\315\217C\225\234\211\302\224\202\310\202\261\202\355\202\352\202\275\203f\201[\203^\202\252\n\221\266\215\335\202\265\202\334\202\267\201B\n\202\261\202\314\203f\201[\203^\202\360\217C\225\234\202\265\202\334\202\267\201B", 1, 0, {{"\217C\225\234",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -29, "There is not enough space on the Memory Card in\nSlot %s. GEIST requires 1 FILE and 2 blocks to\ncreate a new save file.", 3, 0, {{"Retry",4},{"Manage Memory Card",5},{"Continue without %s",3},{NULL,0},{NULL,0}} },
        { -28, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\311\202\315\n\217\225\252\202\310\213\363\202\253\227e\227\312\202\252\202\240\202\350\202\334\202\271\202\361\201B\n\202\261\202\314\203f\203\202\202\360\203Z\201[\203u\202\267\202\351\202\311\202\3151\202\302\202\314\n\213\363\202\253\203t\203@\203C\203\213\202\306\201A\202W\203u\203\215\203b\203N\202\314\213\363\202\253\n\227e\227\312\202\252\225K\227v\202\305\202\267\201B\n", 3, 0, {{"\203\212\203g\203\211\203C",4},{"\203\212\203Z\203b\203g\202\265\202\304\226{\221\314\203\201\203\202\203\212\201[\203J\201[\203h\n\211\346\226\312\202\326\201i\203Z\201[\203u\202\263\202\352\202\304\202\242\202\310\202\242\n\203f\201[\203^\202\315\216\270\202\355\202\352\202\334\202\267\201B)",5},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0}} },
        { -38, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\203J\201[\203h\202\311\202\315\n\202\261\202\355\202\352\202\275\203f\201[\203^\202\252\221\266\215\335\202\265\202\334\202\267\n\202\261\202\314\203f\201[\203^\202\315\215\355\217\234\202\263\202\352\202\334\202\267", 1, 0, {{"\215\355\217\234",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -39, "\203X\203\215\203b\203g%s\202\311\202\315\203f\203\202\203t\203@\203C\203\213\202\252\n\221\266\215\335\202\265\202\334\202\271\202\361\201B\n", 2, 1, {{"\202\315\202\242",1},{"\203\212\203g\203\211\203C",4},{NULL,0},{NULL,0},{NULL,0}} },
        { -37, "Read Complete.\n", 1, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -36, "Read Failed.", 1, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -15, "\203X\203\215\203b\203g%s\202\311\202\263\202\263\202\301\202\304\202\242\202\351\n\202\340\202\314\202\315\216g\227p\202\305\202\253\202\334\202\271\202\361", 2, 0, {{"\203\212\203g\203\211\203C",4},{"%\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -59, "\203X\203\215\203b\203g%sGEIST\202\314\203t\203@\203C\203\213\202\360\n\217\343\217\221\202\253\202\265\202\334\202\267\202\251", 2, 1, {{"\202\315\202\242",1},{"\202\242\202\242\202\246",2},{NULL,0},{NULL,0},{NULL,0}} },
        { -58, "Save Complete", -1500, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -56, "\203X\203\215\203b\203g%s\202\311\202\263\202\263\202\301\202\304\202\242\202\351\n\202\340\202\314\202\315\202\261\202\355\202\352\202\304\202\242\202\351\202\314\202\305\n\216g\227p\202\305\202\253\202\334\202\271\202\361", 2, 0, {{"\203\212\203g\203\211\203C",4},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0},{NULL,0}} },
        { -57, "Save Failed.", 1, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -14, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\315\201A\221\274\202\314\n\203}\201[\203P\203b\203g\227p\202\311\203t\203H\201[\203}\203b\203g\202\263\202\352\202\304\202\242\n\202\334\202\267\201B", 3, 0, {{"\203\212\203g\203\211\203C",4},{"\203t\203H\201[\203}\203b\203g",1},{"%s\202\265\202\310\202\242\202\305\216n\202\337\202\351",3},{NULL,0},{NULL,0}} },
        { -13, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\360\n\217\211\212\372\211\273\202\265\202\334\202\267\202\251\201B\n", 2, 1, {{"\202\315\202\242",1},{"\202\242\202\242\202\246",2},{NULL,0},{NULL,0},{NULL,0}} },
        { -12, "Failed to format the\nMemory Card in Slot %s.\n", 1, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -11, "Failed to format the\nMemory Card in Slot %s\nbecuase it was removed.\nOperation (%s) will continue.", 1, 0, {{"Okay",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -10, "FORMAT COMPLETE.", 1, 0, {{"OKAY",1},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -3, "\203X\203\215\203b\203g%s\202\314\203\201\203\202\203\212\201[\203J\201[\203h\202\360\203t\203H\201[\203}\203b\203g\222\206\202\305\202\267\201B\n\203\201\203\202\203\212\201[\203J\201[\203h\201A\202\340\202\265\202\255\202\315\223d\214\271\203X\203C\203b\203`\202\311\216\350\202\360\n\220G\202\352\202\310\202\242\202\305\202\255\202\276\202\263\202\242\201B\n", 0, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -2, "Please Do Not Touch Memory Card\nin Slot %s or Power Button.", 0, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
        { -0x80, NULL, 0, 0, {{NULL,0},{NULL,0},{NULL,0},{NULL,0},{NULL,0}} },
    },
};
extern char lbl_804A4A88[0x20];        // gCardVerb
extern u32 lbl_804A4AA8[256];      // gCardCrcTable
extern Color4 lbl_804D3D90;       // gCardTextColor
extern int lbl_804D3D94;           // gCardTextFont
extern int lbl_804D3D98;              // gCardTextX
extern int lbl_804D3D9C;         // gCardLineHeight
extern int lbl_804D3DA0;         // gCardChoiceStep
extern int lbl_804D3DA4;           // gCardBoxStyle
extern int lbl_804D3DA8;          // gCardBoxMargin
extern int lbl_804D3DAC;            // gCardCursorX
extern int lbl_804D3DB0;            // gCardCursorY
extern int lbl_804D5854;          // sCardBoxHeight
extern int lbl_804D5858;       // sCardChoiceHeight
extern int lbl_804D585C;            // sCardBoxMade
extern int lbl_804D5860;           // sCardIsSaving
extern int lbl_804D5864;                // sCardSel
extern int lbl_804D5828;        // sCardOverwriteOk
extern float lbl_804DB29C;       // gCardInputDelay

static inline u32 CardCrc(u32* data, u32 len) {
    u32 crc = 0;
    u32 i;
    for (i = 0; i < len; i++) {
        crc = (crc << 8) ^ lbl_804A4AA8[((crc >> 24) ^ (int)((char*)data)[i]) & 0xFF];
    }
    return crc;
}

static int CardVerifyCrc(u32* data, u32 size) {
    u32 saved = *data;
    *data = 0;
    if ((int)data[1] <= 0 || (int)data[2] <= 0 || data[1] + data[2] > size) {
        return 0;
    }
    {
        u32 crc = CardCrc(data, data[1] + data[2]);
        if (saved == crc) {
            return 1;
        }
        OSReport("CRCVerifyCRC Error: CRCs doesn't match!!\nSaved CRC  = 0x%x\nActual CRC = 0x%x\n", saved, crc);
        return 0;
    }
}

static inline CardMsg* CardMsgFind(int id) {
    int i = 0;
    CardMsg* tbl = gCardMsgs[OSGetFontEncode() & 0xFFFF];
    for (; tbl[i].id != -0x80; i++) {
        if (id == tbl[i].id) {
            return &tbl[i];
        }
    }
    return NULL;
}

static inline int CardCountLines(const char* s) {
    int n = 0;
    for (; *s != 0; s++) {
        if (*s == '\n') {
            n++;
        }
    }
    return n;
}

// Shows message `msgId`; returns the chosen result (or 0 while undecided, 1 when a timed
// message has run out).
// CardMsgShow (called by other units under its placeholder name)
int fn_802DDEDC(float dt, int msgId, int flag, int mode) {
    static int sShownId = 0;            // 0x804D5868
    static float sTimer = 0.0f;         // 0x804D5870
    static float sDelay = 0.0f;         // 0x804D5878
    bool fresh = false;
    u32 accept = 0;
    CardMsg* msg;
    int i;
    int count;
    char line[260];
    char fmt[256];

    if (sShownId != msgId) {
        if (sTimer > 0.0f) {
            while (sTimer > 0.0f) {
                msg = CardMsgFind(sShownId);
                if (msg != NULL) {
                    if ((mode == 2 || mode == 1) && lbl_804D5860 == 0) {
                        sprintf(lbl_804A4A88, OSGetFontEncode() != 0 ? "\x83\x8d\x81[\x83h" : "loading");
                    } else {
                        sprintf(lbl_804A4A88, OSGetFontEncode() != 0 ? "\x83Z\x81[\x83u" : "saving");
                    }
                    sprintf(fmt, "%s\n\n", msg->text);
                    sprintf(line, fmt, flag == 0 ? "A" : "B");
                } else {
                    strcpy(line, "NO MESSAGE");
                }
                {
                    int y = (0x1E0 - (0x1E0 - lbl_804D5854) / 2) - lbl_804D3DA8;
                    Color4 color;
                    sTimer -= LoadingTime();
                    fn_800ECB18();
                    fn_800EC0C4(lbl_804D3DA4, lbl_804D5854);
                    color = lbl_804D3D90;
                    fn_801EA880(line, &color, lbl_804D3D98, y, lbl_804D3D94, 0x10, 0);
                    fn_801EAEAC();
                }
            }
        }
        fresh = true;
        sShownId = msgId;
    }
    msg = CardMsgFind(msgId);
    if (msg == NULL) {
        count = 0;
        lbl_804D5864 = 0;
    } else {
        if (fresh) {
            lbl_804D5864 = msg->defaultSel;
            if ((mode == 2 || mode == 1) && lbl_804D5860 == 0) {
                sprintf(lbl_804A4A88, OSGetFontEncode() != 0 ? "\x83\x8d\x81[\x83h" : "LOADING");
            } else {
                sprintf(lbl_804A4A88, OSGetFontEncode() != 0 ? "\x83Z\x81[\x83u" : "SAVING");
            }
        }
        sprintf(fmt, "%s\n\n", msg->text);
        sprintf(line, fmt, flag == 0 ? "A" : "B");
        count = msg->count;
        if (fresh) {
            const char* text = msg->text;
            if (lbl_804D585C == 0) {
                lbl_804D5854 = lbl_804D3DA8 * 2 + lbl_804D3D9C * (CardCountLines(line) + 2);
                lbl_804D5858 = lbl_804D3D9C * (CardCountLines(text) + 2);
                fn_800EBED8(lbl_804D3DA4, lbl_804D5854);
                lbl_804D585C = 1;
            } else {
                int h = lbl_804D3DA8 * 2 + lbl_804D3D9C * (CardCountLines(line) + 2);
                lbl_804D5858 = lbl_804D3D9C * (CardCountLines(text) + 2);
                if (h != lbl_804D5854) {
                    fn_800EC214(lbl_804D3DA4, lbl_804D5854, h);
                    lbl_804D5854 = h;
                }
            }
            sDelay = lbl_804DB29C;
            if (count < 0) {
                sTimer = (float)(-count);
            }
        }
        fn_800ECB18();
        fn_800EC0C4(lbl_804D3DA4, lbl_804D5854);
        {
            Color4 color = lbl_804D3D90;
            int y = (0x1E0 - (0x1E0 - lbl_804D5854) / 2) - lbl_804D3DA8;
            fn_801EA880(line, &color, lbl_804D3D98, y, lbl_804D3D94, 0x10, 0);
            if (count > 0) {
                int font = lbl_804D3D94;
                for (i = 0; i < msg->count; i++) {
                    if (msg->choice[i].result == 5) {
                        font = 9;
                    }
                }
                y -= lbl_804D5858;
                for (i = 0; i < msg->count; i++) {
                    const char* label;
                    if (strstr(msg->choice[i].label, "%s") == 0) {
                        label = msg->choice[i].label;
                    } else {
                        sprintf(fmt, msg->choice[i].label, lbl_804A4A88);
                        label = fmt;
                    }
                    color = lbl_804D3D90;
                    fn_801EA880(label, &color, lbl_804D3D98 + 0x1E, y, font, 0x10, 0);
                    if (i == lbl_804D5864) {
                        fn_800EBBB8(dt, lbl_804D3DAC + 100, y + lbl_804D3DB0);
                    }
                    y -= lbl_804D3DA0;
                }
            }
        }
        fn_801EAEAC();
    }
    if (count < 0) {
        sTimer -= dt;
        if (sTimer <= 0.0f) {
            return 1;
        }
    } else if (sDelay <= 0.0f) {
        if (fn_800059D0(0xD) == 1) {
            lbl_804D5864--;
        }
        if (fn_800059D0(0xE) == 1) {
            lbl_804D5864++;
        }
        if (lbl_804D5864 < 0) {
            lbl_804D5864 = count - 1;
        }
        lbl_804D5864 = lbl_804D5864 % count;
        accept = (fn_800059D0(0x14) == 1);
    } else {
        sDelay -= dt;
        accept = 0;
    }
    if (accept == 0 || msg == NULL) {
        return 0;
    }
    return msg->choice[lbl_804D5864].result;
}

// Looks up message `msgId`: returns its choice count (1 for timed messages, with *out set to 1)
// or 0 when missing; a single-choice message stores its result in *out.
// CardMsgQuery (called by other units under its placeholder name)
int fn_802DE64C(int msgId, int* out) {
    CardMsg* msg = CardMsgFind(msgId);
    int count;
    if (msg != NULL) {
        count = msg->count;
        if (count < 0) {
            if (out != NULL) {
                *out = 1;
            }
            return 1;
        }
        if (count == 1 && out != NULL) {
            *out = msg->choice[msg->defaultSel].result;
        }
        return count;
    }
    return 0;
}

// Debug trace of the CARDGuide1 check-file state.
void CardCheckPrintState(int state) {
    static int sPrev = (int)0xDEADF00D;
    if (state != sPrev) {
        sPrev = state;
        switch (state) {
        case 0xD0: OSReport("CARD_GUIDE1_CHECK_STAT_START\n"); break;
        case 0xD1: OSReport("CARD_GUIDE1_CHECK_STAT_OPEN_FILE\n"); break;
        case 0xD2: OSReport("CARD_GUIDE1_CHECK_STAT_OPEN_TEMP\n"); break;
        case 0xD3: OSReport("CARD_GUIDE1_CHECK_STAT_CHECK_TEMP\n"); break;
        case 0xD6: OSReport("CARD_GUIDE1_CHECK_STAT_DELETE_TEMP\n"); break;
        case 0xD4: OSReport("CARD_GUIDE1_CHECK_STAT_DELETE_FILE\n"); break;
        case 0xD5: OSReport("CARD_GUIDE1_CHECK_STAT_RESTORE_TEMP\n"); break;
        case 0xD7: OSReport("CARD_GUIDE1_CHECK_STAT_SPACE\n"); break;
        case 4: OSReport("CARD_GUIDE1_RTRN_REBOOT\n"); break;
        case 2: OSReport("CARD_GUIDE1_RTRN_CONTINUE\n"); break;
        case 1: OSReport("CARD_GUIDE1_RTRN_DONE\n"); break;
        case 0: OSReport("CARD_GUIDE1_RTRN_ERROR\n"); break;
        case -0x1A: OSReport("CARD_GUIDE1_CHECK_MESG_DELETE\n"); break;
        case -0x1B: OSReport("CARD_GUIDE1_CHECK_MESG_RESTORE\n"); break;
        case -0x1D: OSReport("CARD_GUIDE1_CHECK_MESG_SPACE_INIT\n"); break;
        case -0x1C: OSReport("CARD_GUIDE1_CHECK_MESG_SPACE\n"); break;
        default: OSPanic("MemCard.c", 0xE56, "DebugPrint case not supported"); break;
        }
    }
}

// Save description handed to the card state machines.
struct CardSaveDesc {
    char name[0x20];        // 0x00
    int size;               // 0x20
    u32* data;              // 0x24
    u8 pad28[0x36 - 0x28];
    u8 bannerFormat;        // 0x36
    u8 pad37;
    u32 iconAddr;           // 0x38
    u16 iconFormat;         // 0x3C
    u8 pad3E[0x40 - 0x3E];
    u32 commentAddr;        // 0x40
    int iconCount;          // 0x44
    u16 iconSpeed[8];       // 0x48
    u16 iconAnim;           // 0x58
    u8 saved;               // 0x5A
};

// State block of the check-file state machine (accessed as an int array in retail).
struct CardCheck {
    int chan;               // 0x00
    CardSaveDesc* desc;     // 0x04
    int mode;               // 0x08
    int state;              // 0x0C
    u8 pad10[0x2C - 0x10];
    char tmpName[0x20];     // 0x2C
    int tmpFileNo;          // 0x4C
    char name[0x20];        // 0x50
    int fileNo;             // 0x70
    int flagA;              // 0x74
    int flagB;              // 0x78
};

// One helper per step of the check-file machine. Retail pools their OSReport strings last step first,
// so they are defined in that order.
static void CardCheckSpace(CardCheck* c) {
    int filesFree;
    int bytesFree;
    int r = CARDFreeBlocks(c->chan, &bytesFree, &filesFree);
    int need = c->desc->size;

    OSReport(" CARDFreeBlocks(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD7;
        break;
    case 0:
        if (filesFree >= 1 && bytesFree >= need) {
            c->state = 1;
        } else if (c->flagA != 0) {
            c->state = -0x1C;
        } else {
            c->state = -0x1D;
        }
        break;
    case -3:
    case -6:
    case -0x80:
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckDeleteTemp(CardCheck* c) {
    int r;

    if (c->tmpFileNo == -1) {
        r = 0;
    } else {
        r = CARDFastDelete(c->chan, c->tmpFileNo);
    }
    OSReport(" CARDFastDelete(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD6;
        break;
    case 0:
        c->state = 1;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckRestoreTemp(CardCheck* c) {
    int r = CARDRename(c->chan, c->tmpName, c->name);

    if (r == 0) {
        c->fileNo = c->tmpFileNo;
    }
    OSReport(" CARDRename(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD5;
        break;
    case 0:
        c->state = 1;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckDeleteFile(CardCheck* c) {
    int r;

    if (c->fileNo == -1) {
        r = 0;
    } else {
        r = CARDFastDelete(c->chan, c->fileNo);
    }
    OSReport(" CARDFastDelete(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD4;
        break;
    case 0:
        c->state = 0xD5;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckTemp(CardCheck* c) {
    CARDStat stat;
    int r = CARDGetStatus(c->chan, c->tmpFileNo, &stat);

    OSReport(" CARDGetStatus(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD3;
        break;
    case 0:
        if (stat.commentAddr <= stat.length - 0x40U) {
            c->state = 0xD4;
        } else {
            c->state = 0xD6;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckOpenTemp(CardCheck* c) {
    CARDFileInfo info;
    int r = CARDOpen(c->chan, c->tmpName, &info);

    if (r == 0) {
        c->tmpFileNo = info.fileNo;
    } else {
        c->tmpFileNo = -1;
    }
    OSReport(" CARDOpen(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD2;
        break;
    case 0:
        c->state = 0xD3;
        break;
    case -4:
        if (c->tmpFileNo == -1 && c->fileNo == -1) {
            c->state = 0xD7;
        } else {
            c->state = 1;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardCheckOpenFile(CardCheck* c) {
    CARDFileInfo info;
    int r;

    memset(&info, 0, sizeof(info));
    r = CARDOpen(c->chan, c->name, &info);
    if (r == 0) {
        c->fileNo = info.fileNo;
    } else {
        c->fileNo = -1;
    }
    OSReport(" CARDOpen(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xD1;
        break;
    case 0:
    case -4:
        c->state = 0xD2;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

int CardGuide1CheckFile(CardCheck* c, int flagB) {
    c->flagB = flagB;
    CardCheckPrintState(c->state);
    switch (c->state) {
    case 0xD0:
        strcpy(c->name, (const char*)c->desc);
        sprintf(c->tmpName, "%c%s", 0x21, c->name);
        c->state = 0xD1;
        return -1;
    case 0xD1:
        CardCheckOpenFile(c);
        return -1;
    case 0xD2:
        CardCheckOpenTemp(c);
        return -1;
    case 0xD3:
        CardCheckTemp(c);
        return -1;
    case 0xD4:
        CardCheckDeleteFile(c);
        return -1;
    case 0xD5:
        CardCheckRestoreTemp(c);
        return -1;
    case 0xD6:
        CardCheckDeleteTemp(c);
        return -1;
    case 0xD7:
        if (c->flagB == 0) {
            c->state = 1;
        } else {
            CardCheckSpace(c);
        }
        return -1;
    case -0x1A:
        switch (c->mode) {
        case 1:
            c->state = 0xD6;
            break;
        case 0:
        default:
            c->state = -0x1A;
            break;
        }
        return -0x1A;
    case -0x1B:
        switch (c->mode) {
        case 1:
            c->state = 0xD4;
            break;
        case 0:
        default:
            c->state = -0x1B;
            break;
        }
        return -0x1B;
    case -0x1D:
        switch (c->mode) {
        case 3:
            c->state = 2;
            break;
        case 4:
            c->state = 0xD0;
            break;
        case 5:
            c->state = 4;
            break;
        case 0:
        default:
            c->state = -0x1D;
            break;
        }
        return -0x1D;
    case -0x1C:
        switch (c->mode) {
        case 3:
            c->state = 2;
            break;
        case 4:
            c->state = 0xD0;
            break;
        case 5:
            c->state = 4;
            break;
        case 0:
        default:
            c->state = -0x1C;
            break;
        }
        return -0x1C;
    case 4:
        c->state = 0xD0;
        return 4;
    case 1:
        c->state = 0xD0;
        if (c->fileNo == -1) {
            return 3;
        }
        return 1;
    case 2:
        c->state = 0xD0;
        return 2;
    case 0:
        c->state = 0xD0;
        return 0;
    }
    OSPanic("MemCard.c", 0xC09, "Illegal state in CARDGuide1CheckFile\n");
    return 0;
}

// Debug trace of the format (Fig2) state.
void CardFig2PrintState(int state) {
    static int sPrev = (int)0xDEADF00D;
    if (state != sPrev) {
        sPrev = state;
        switch (state) {
        case 0xB0: OSReport("CARD_GUIDE1_FIG2_STAT_START\n"); break;
        case 0xB1: OSReport("CARD_GUIDE1_FIG2_STAT_PROBE\n"); break;
        case 0xB2: OSReport("CARD_GUIDE1_FIG2_STAT_MOUNT\n"); break;
        case 0xB3: OSReport("CARD_GUIDE1_FIG2_STAT_CHECK\n"); break;
        case 0xB4: OSReport("CARD_GUIDE1_FIG2_STAT_SECTOR\n"); break;
        case 0xB5: OSReport("CARD_GUIDE1_FIG2_STAT_FORMAT\n"); break;
        case 0xB6: OSReport("CARD_GUIDE1_FIG2_STAT_UNMOUNT\n"); break;
        case 1: OSReport("CARD_GUIDE1_RTRN_DONE\n"); break;
        case 2: OSReport("CARD_GUIDE1_RTRN_CONTINUE\n"); break;
        case -0x10: OSReport("CARD_GUIDE1_FIG2_MESG_CORRUPT\n"); break;
        case -0x13: OSReport("CARD_GUIDE1_FIG2_MESG_DAMAGED\n"); break;
        case -0x12: OSReport("CARD_GUIDE1_FIG2_MESG_NOSUPPORT\n"); break;
        case -0x0F: OSReport("CARD_GUIDE1_FIG2_MESG_WRONGDEVICE\n"); break;
        case -0x11: OSReport("CARD_GUIDE1_FIG2_MESG_NOCARD\n"); break;
        case -0x0E: OSReport("CARD_GUIDE1_FIG2_MESG_ENCODING\n"); break;
        case -0x0D: OSReport("CARD_GUIDE1_FIG2_MESG_FORMAT_SURE\n"); break;
        case -0x0C: OSReport("CARD_GUIDE1_FIG2_MESG_FORMAT_FAILED\n"); break;
        case -0x0B: OSReport("CARD_GUIDE1_FIG2_MESG_FORMAT_FAILED_NOCARD\n"); break;
        case -0x0A: OSReport("CARD_GUIDE1_FIG2_MESG_FORMAT_DONE\n"); break;
        default: OSPanic("MemCard.c", 0xB9F, "Illegal state in DEBUGPrintState\n"); break;
        }
    }
}

// State block of the format (Fig2) state machine.
struct CardFig2Ctx {
    int unk00;              // 0x00
    int unk04;              // 0x04
    int unk08;              // 0x08
    int cardState;          // 0x0C
    int* ext;               // 0x10 (+0x2C: format confirmed)
    int unk14;              // 0x14
    int chan;               // 0x18
    int mode;               // 0x1C
    int unk20;              // 0x20
    int state;              // 0x24
    void* workArea;         // 0x28
    int sectorSize;         // 0x2C
    int memSize;            // 0x30
};

static void CardFig2Unmount(CardFig2Ctx* c) {
    int r = CARDUnmount(c->chan);

    OSReport(" CARDUnFormat(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xB6;
        break;
    case 0:
        c->state = -0x13;
        break;
    default:
        OSReport("Unexpeted Error = %d\n", r);
        c->state = -0x13;
        break;
    }
}

static void CardFig2Format(CardFig2Ctx* c) {
    static int sFormatDelay = 0x1E;     // 0x804D583C
    int r;

    if (sFormatDelay > 0) {
        sFormatDelay--;
        r = -1;
    } else {
        r = CARDFormat(c->chan);
        OSReport(" CARDFormat(): %d\n", r);
    }
    switch (r) {
    case -3:
        c->state = -0xB;
        sFormatDelay = 0x1E;
        break;
    case -1:
        c->state = 0xB5;
        break;
    case 0:
        c->state = -0xA;
        sFormatDelay = 0x1E;
        break;
    default:
        OSReport("Unexpeted Error = %d\n", r);
        c->state = -0xC;
        c->cardState = CARDProbe(c->unk00);
        sFormatDelay = 0x1E;
        break;
    }
}

static void CardFig2Check(CardFig2Ctx* c) {
    int r = CARDCheck(c->chan);

    OSReport(" CARDCheck(): %d\n", r);
    switch (r) {
    case -3:
        c->state = 0xB0;
        break;
    case -1:
        c->state = 0xB3;
        break;
    case -6:
        c->state = -0x10;
        break;
    case -0xD:
        c->state = -0xE;
        break;
    case -5:
        c->state = -0x13;
        break;
    case 0:
        c->state = 1;
        break;
    default:
        OSReport("Unexpeted Error = %d\n", r);
        c->state = -0x13;
        break;
    }
}

static void CardFig2Mount(CardFig2Ctx* c) {
    int r = CARDMount(c->chan, c->workArea, 0);

    OSReport(" CARDMount(): %d\n", r);
    switch (r) {
    case -2:
        c->state = -0xF;
        break;
    case -3:
        c->state = 0xB0;
        break;
    case -1:
        c->state = 0xB2;
        break;
    case -6:
    case 0:
        c->state = 0xB3;
        break;
    case -0xD:
        c->state = -0xE;
        break;
    case -5:
    case -0x80:
        c->state = -0x13;
        break;
    default:
        OSReport("Unexpeted Error = %d\n", r);
        c->state = -0x13;
        break;
    }
}

static void CardFig2Probe(CardFig2Ctx* c) {
    int r = CARDProbeEx(c->chan, &c->memSize, &c->sectorSize);

    c->ext[0x2C / 4] = 0;
    OSReport(" CARDProbeEx(): %d\n", r);
    switch (r) {
    case -3:
        c->state = -0x11;
        break;
    case -1:
        c->state = 0xB1;
        break;
    case -2:
        c->state = -0xF;
        break;
    case 0:
        c->state = 0xB4;
        break;
    default:
        OSReport("Unexpeted Error = %d\n", r);
        c->state = -0x13;
        break;
    }
}

int CardGuideFig2(CardFig2Ctx* c) {
    CardFig2PrintState(c->state);
    switch (c->state) {
    case 0xB0:
        c->state = 0xB1;
        return -1;
    case 0xB1:
        CardFig2Probe(c);
        return -1;
    case 0xB4:
        if (c->sectorSize == 0x2000) {
            c->state = 0xB2;
        } else {
            c->state = -0x12;
        }
        return -1;
    case 0xB2:
        CardFig2Mount(c);
        return -1;
    case 0xB3:
        CardFig2Check(c);
        return -1;
    case 0xB5:
        CardFig2Format(c);
        return -3;
    case 0xB6:
        CardFig2Unmount(c);
        return -1;
    case -0x13:
        switch (c->mode) {
        case 4:
            c->state = 0xB0;
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x13;
            break;
        }
        return -0x13;
    case -0x12:
        switch (c->mode) {
        case 4:
            c->state = 0xB0;
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x12;
            break;
        }
        return -0x12;
    case -0x11:
        switch (c->mode) {
        case 4:
            c->state = 0xB0;
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x11;
            break;
        }
        return -0x11;
    case -0x10:
        switch (c->mode) {
        case 4:
            c->state = 0xB0;
            break;
        case 1:
            c->state = -0xD;
            break;
        case 2:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x10;
            break;
        }
        return -0x10;
    case -0xF:
        switch (c->mode) {
        case 4:
            c->state = 0xB0;
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0xF;
            break;
        }
        return -0xF;
    case -0xE:
        switch (c->mode) {
        case 1:
            c->state = -0xD;
            break;
        case 3:
            c->state = 2;
            break;
        case 4:
            c->state = 0xB0;
            break;
        case 0:
        case 2:
        default:
            c->state = -0xE;
            break;
        }
        return -0xE;
    case -0xD:
        switch (c->mode) {
        case 1:
            c->state = 0xB5;
            break;
        case 2:
            c->state = 0xB0;
            break;
        case 0:
        default:
            c->state = -0xD;
            break;
        }
        return -0xD;
    case -0xC:
        switch (c->mode) {
        case 4:
            if (c->ext[0x2C / 4] == 1) {
                c->state = 0xB0;
            } else {
                c->state = -0xC;
            }
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0xC;
            break;
        }
        return -0xC;
    case -0xB:
        switch (c->mode) {
        case 1:
            c->state = 0xB0;
            break;
        case 0:
        default:
            c->state = -0xB;
            break;
        }
        return -0xB;
    case -0xA:
        switch (c->mode) {
        case 1:
            c->state = 0xB0;
            break;
        case 0:
        default:
            c->state = -0xA;
            break;
        }
        return -0xA;
    case 1:
        c->state = 0xB0;
        return 1;
    case 2:
        c->state = 0xB0;
        return 2;
    case 0:
        c->state = 0xB0;
        return 0;
    }
    OSPanic("MemCard.c", 0x8F0, "Illegal state in CARDGuideFig2\n");
    return 2;
}

// Debug trace of the save-file state.
void CardSavePrintState(int state) {
    static int sPrev = (int)0xDEADF00D;
    if (state != sPrev) {
        sPrev = state;
        switch (state) {
        case 0xE0: OSReport("CARD_GUIDE1_SAVE_STAT_START\n"); break;
        case 0xE1: OSReport("CARD_GUIDE1_SAVE_STAT_OPEN_FILE\n"); break;
        case 0xE2: OSReport("CARD_GUIDE1_SAVE_STAT_CREATE_TEMP\n"); break;
        case 0xE3: OSReport("CARD_GUIDE1_SAVE_STAT_GETSTATUS\n"); break;
        case 0xE4: OSReport("CARD_GUIDE1_SAVE_STAT_WRITE_TEMP\n"); break;
        case 0xE5: OSReport("CARD_GUIDE1_SAVE_STAT_SETSTATUS\n"); break;
        case 0xE6: OSReport("CARD_GUIDE1_SAVE_STAT_CLOSE_TEMP\n"); break;
        case 0xE7: OSReport("CARD_GUIDE1_SAVE_STAT_DELETE_FILE\n"); break;
        case 0xE8: OSReport("CARD_GUIDE1_SAVE_STAT_RENAME\n"); break;
        case 0xE9: OSReport("CARD_GUIDE1_SAVE_STAT_CLOSE_FILE\n"); break;
        case 0xEA: OSReport("CARD_GUIDE1_SAVE_STAT_WRITE_NOTEMP\n"); break;
        case 1: OSReport("CARD_GUIDE1_RTRN_DONE\n"); break;
        case 2: OSReport("CARD_GUIDE1_RTRN_CONTINUE\n"); break;
        case 0: OSReport("CARD_GUIDE1_RTRN_ERROR\n"); break;
        case 5: OSReport("CARD_GUIDE1_RTRN_NO_OVERWRITE\n"); break;
        case -0x3B: OSReport("CARD_GUIDE1_SAVE_MESG_OVERWRITE\n"); break;
        case -0x3A: OSReport("CARD_GUIDE1_SAVE_MESG_DONE\n"); break;
        case -0x39: OSReport("CARD_GUIDE1_SAVE_MESG_FAILED\n"); break;
        case -0x38: OSReport("CARD_GUIDE1_SAVE_MESG_FAILED\n"); break;
        default: OSPanic("MemCard.c", 0x887, "DebugPrint case not supported"); break;
        }
    }
}

// State block of the save-file state machine, as the outer object.
struct CardSave {
    u8 pad00[0xA8];
    int unkA8;              // 0xA8
    u8 padAC[4];
    int chan;               // 0xB0
    int mode;               // 0xB4
    CardSaveDesc* desc;     // 0xB8
    int state;              // 0xBC
    char tmpName[0x20];     // 0xC0
    CARDFileInfo tmpInfo;   // 0xE0
    int tmpFileNo;          // 0xF4
    CARDStat stat;          // 0xF8
    char name[0x20];        // 0x164
    CARDFileInfo info;      // 0x184
    int fileNo;             // 0x198
    int useTemp;            // 0x19C
};

static void CardSaveCloseFile(CardSave* c) {
    int r;

    if (c->fileNo == -1) {
        r = 0;
    } else {
        r = CARDClose(&c->info);
    }
    OSReport(" CARDClose(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xE9;
        break;
    case 0:
        c->desc->saved = 1;
        c->unkA8 = 0;
        c->state = -0x3A;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveRename(CardSave* c) {
    int r = CARDRename(c->chan, c->tmpName, c->name);

    OSReport(" CARDRename(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xE8;
        break;
    case 0:
        c->state = 0xE9;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveDeleteFile(CardSave* c) {
    int r;

    if (c->fileNo == -1) {
        r = 0;
    } else {
        r = CARDFastDelete(c->chan, c->fileNo);
    }
    switch (r) {
    case -1:
        c->state = 0xE7;
        break;
    case 0:
        c->state = 0xE8;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveCloseTemp(CardSave* c) {
    int r = CARDClose(&c->tmpInfo);

    OSReport(" CARDClose(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xE6;
        break;
    case 0:
        c->state = 0xE7;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveSetStatus(CardSave* c) {
    int i;
    int r;

    c->stat.commentAddr = c->desc->commentAddr;
    c->stat.iconAddr = c->desc->iconAddr;
    c->stat.bannerFormat = (c->stat.bannerFormat & 0xFC) | c->desc->bannerFormat;
    c->stat.bannerFormat = (c->stat.bannerFormat & 0xFB) | (u8)c->desc->iconAnim;
    for (i = 0; (u32)i < (u32)c->desc->iconCount; i++) {
        u16 mask = ~(3 << (i * 2));
        c->stat.iconFormat = (c->stat.iconFormat & mask) | (c->desc->iconFormat << (i * 2));
        c->stat.iconSpeed = (c->stat.iconSpeed & mask) | (c->desc->iconSpeed[i] << (i * 2));
    }
    if ((u32)c->desc->iconCount < 8) {
        c->stat.iconFormat = c->stat.iconFormat & ~(3 << (c->desc->iconCount * 2));
        c->stat.iconSpeed = c->stat.iconSpeed & ~(3 << (c->desc->iconCount * 2));
    }
    if (c->useTemp != 0) {
        r = CARDSetStatus(c->chan, c->tmpFileNo, &c->stat);
    } else {
        r = CARDSetStatus(c->chan, c->fileNo, &c->stat);
    }
    switch (r) {
    case -1:
        c->state = 0xE5;
        break;
    case 0:
        if (c->useTemp != 0) {
            c->state = 0xE6;
        } else {
            c->state = 0xE9;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveWriteTemp(CardSave* c) {
    int r = CARDWrite(&c->tmpInfo, c->desc->data, c->desc->size, 0);

    OSReport(" CARDWrite(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xE4;
        break;
    case 0:
        c->state = 0xE5;
        break;
    case -5:
        c->state = -0x38;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveWriteNoTemp(CardSave* c) {
    int r = CARDWrite(&c->info, c->desc->data, c->desc->size, 0);

    OSReport(" CARDWrite(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xEA;
        break;
    case 0:
        c->state = 0xE5;
        break;
    case -5:
        c->state = -0x38;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveGetStatus(CardSave* c) {
    int r;

    if (c->useTemp != 0) {
        r = CARDGetStatus(c->chan, c->tmpFileNo, &c->stat);
    } else {
        r = CARDGetStatus(c->chan, c->fileNo, &c->stat);
    }
    OSReport(" CARDGetStatus(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xE3;
        break;
    case 0:
        if (c->useTemp != 0) {
            c->state = 0xE4;
        } else {
            c->state = 0xEA;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveCreateTemp(CardSave* c) {
    int r = CARDCreate(c->chan, c->tmpName, c->desc->size, &c->tmpInfo);

    OSReport(" CARDCreate(): %d\n", r);
    if (r == 0) {
        c->tmpFileNo = c->tmpInfo.fileNo;
    }
    switch (r) {
    case -1:
        c->state = 0xE2;
        break;
    case 0:
        c->state = 0xE3;
        break;
    case -8:
    case -9:
        c->useTemp = 0;
        c->state = 0xEA;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardSaveOpenFile(CardSave* c) {
    int r = CARDOpen(c->chan, c->name, &c->info);

    OSReport(" CARDOpen(): %d\n", r);
    if (r == 0) {
        c->fileNo = c->info.fileNo;
    } else if (r == -4) {
        c->fileNo = -1;
    }
    switch (r) {
    case -1:
        c->state = 0xE1;
        break;
    case -4:
        c->state = 0xE2;
        break;
    case 0:
        if (c->desc->saved == 0) {
            c->state = -0x3B;
        } else {
            c->state = 0xE2;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

int CardGuide1SaveFile(CardSave* c) {
    u32* data;
    u32 size;
    u32 len;

    CardSavePrintState(c->state);
    switch (c->state) {
    case 0xE0:
        strcpy(c->name, (const char*)c->desc);
        sprintf(c->tmpName, "%c%s", 0x21, c->name);
        c->fileNo = -1;
        c->tmpFileNo = -1;
        data = c->desc->data;
        size = c->desc->size;
        *data = 0;
        len = data[2] + data[1] > size ? size : data[2] + data[1];
        *data = CardCrc(data, len);
        DCFlushRange(data, len);
        c->state = 0xE1;
        c->useTemp = 1;
        return -1;
    case 0xE1:
        CardSaveOpenFile(c);
        return -1;
    case 0xE2:
        CardSaveCreateTemp(c);
        return -2;
    case 0xE3:
        CardSaveGetStatus(c);
        return -2;
    case 0xE4:
        CardSaveWriteTemp(c);
        return -2;
    case 0xE5:
        CardSaveSetStatus(c);
        return -2;
    case 0xE6:
        CardSaveCloseTemp(c);
        return -2;
    case 0xE7:
        CardSaveDeleteFile(c);
        return -2;
    case 0xE8:
        CardSaveRename(c);
        return -2;
    case 0xE9:
        CardSaveCloseFile(c);
        return -2;
    case 0xEA:
        CardSaveWriteNoTemp(c);
        return -2;
    case 1:
        c->state = 0xE0;
        return 1;
    case 2:
        c->state = 0xE0;
        return 2;
    case 0:
        c->state = 0xE0;
        return 0;
    case 5:
        c->state = 0xE0;
        return 5;
    case -0x3B:
        switch (c->mode) {
        case 1:
            if (c->desc->saved == 0 && lbl_804D5828 == 1) {
                c->state = 5;
            } else {
                c->state = 0xE2;
            }
            break;
        case 2:
            c->state = 1;
            break;
        case 0:
        default:
            c->state = -0x3B;
            break;
        }
        return -0x3B;
    case -0x3A:
        switch (c->mode) {
        case 1:
            c->state = 1;
            break;
        case 0:
        default:
            c->state = -0x3A;
            break;
        }
        return -0x3A;
    case -0x39:
        switch (c->mode) {
        case 1:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x39;
            break;
        }
        return -0x39;
    case -0x38:
        switch (c->mode) {
        case 4:
            c->state = 0;
            break;
        case 3:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x38;
            break;
        }
        return -0x38;
    }
    OSPanic("MemCard.c", 0x56C, "Illegal state in CARDGuide1SaveFile\n");
    return 0;
}

// Debug trace of the read-file state.
void CardReadPrintState(int state) {
    static int sPrev = (int)0xDEADF00D;
    if (state != sPrev) {
        sPrev = state;
        switch (state) {
        case 0xC0: OSReport("CARD_GUIDE1_READ_STAT_START\n"); break;
        case 0xC1: OSReport("CARD_GUIDE1_READ_STAT_OPEN\n"); break;
        case 0xC2: OSReport("CARD_GUIDE1_READ_STAT_GETSTATUS\n"); break;
        case 0xC3: OSReport("CARD_GUIDE1_READ_STAT_READ\n"); break;
        case 0xC4: OSReport("CARD_GUIDE1_READ_STAT_CRC_CHECK\n"); break;
        case 0xC5: OSReport("CARD_GUIDE1_READ_STAT_CLOSE\n"); break;
        case 0xC6: OSReport("CARD_GUIDE1_READ_STAT_DELETE\n"); break;
        case 1: OSReport("CARD_GUIDE1_RTRN_DONE\n"); break;
        case 3: OSReport("CARD_GUIDE1_RTRN_NOFILE\n"); break;
        case 2: OSReport("CARD_GUIDE1_RTRN_CONTINUE\n"); break;
        case 0: OSReport("CARD_GUIDE1_RTRN_ERROR\n"); break;
        case -0x26: OSReport("CARD_GUIDE1_READ_MESG_CORRUPT_FILE\n"); break;
        case -0x27: OSReport("CARD_GUIDE1_READ_MESG_NOFILE\n"); break;
        case -0x25: OSReport("CARD_GUIDE1_READ_MESG_DONE\n"); break;
        case -0x24: OSReport("CARD_GUIDE1_READ_MESG_FAILED\n"); break;
        default: OSPanic("MemCard.c", 0x503, "DebugPrint case not supported"); break;
        }
    }
}

// State block of the read-file state machine.
struct CardRead {
    int chan;               // 0x00
    CardSaveDesc* desc;     // 0x04
    int mode;               // 0x08
    int state;              // 0x0C
    CARDFileInfo info;      // 0x10
    CARDStat stat;          // 0x24
    int fileNo;             // 0x90
    int corrupt;            // 0x94
};

static void CardReadDeleteFile(CardRead* c) {
    int r = CARDFastDelete(c->chan, c->fileNo);

    OSReport(" CARDFastDelete(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xC6;
        break;
    case 0:
        if (c->corrupt == 1) {
            c->state = 3;
        } else {
            c->state = 1;
        }
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardReadCloseFile(CardRead* c) {
    int r = CARDClose(&c->info);

    if (r == 0) {
        c->desc->saved = 1;
    }
    OSReport(" CARDClose(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xC5;
        break;
    case 0:
        c->state = 1;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardReadData(CardRead* c) {
    int r = CARDRead(&c->info, c->desc->data, c->desc->size, 0);

    OSReport(" CARDRead(): %d\n", r);
    if (r == 0) {
        DCInvalidateRange(c->desc->data, c->desc->size);
    }
    switch (r) {
    case -1:
        c->state = 0xC3;
        break;
    case 0:
        c->state = 0xC4;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardReadGetStatus(CardRead* c) {
    int r = CARDGetStatus(c->chan, c->fileNo, &c->stat);

    OSReport(" CARDGetStatus(): %d\n", r);
    switch (r) {
    case -1:
        c->state = 0xC2;
        break;
    case 0:
        c->state = 0xC3;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

static void CardReadOpenFile(CardRead* c) {
    int r = CARDOpen(c->chan, c->desc->name, &c->info);

    OSReport(" CARDOpen(): %d\n", r);
    if (r == 0) {
        c->fileNo = c->info.fileNo;
    } else if (r == -4) {
        c->fileNo = -1;
    }
    switch (r) {
    case -4:
        c->state = -0x27;
        break;
    case -1:
        c->state = 0xC1;
        break;
    case 0:
        c->state = 0xC2;
        break;
    default:
        OSReport("Unexpected Error %d\n", r);
        c->state = 0;
        break;
    }
}

int CardGuide1ReadFile(CardRead* c) {
    CardReadPrintState(c->state);
    switch (c->state) {
    case 0xC0:
        c->corrupt = 1;
        DCInvalidateRange(c->desc->data, c->desc->size);
        c->state = 0xC1;
        return -1;
    case 0xC1:
        CardReadOpenFile(c);
        return -1;
    case 0xC2:
        CardReadGetStatus(c);
        return -1;
    case 0xC3:
        CardReadData(c);
        return -1;
    case 0xC4:
        if (CardVerifyCrc(c->desc->data, c->desc->size)) {
            c->state = 0xC5;
        } else {
            c->state = -0x26;
        }
        return -1;
    case 0xC5:
        CardReadCloseFile(c);
        return -1;
    case 0xC6:
        CardReadDeleteFile(c);
        return -1;
    case -0x26:
        switch (c->mode) {
        case 1:
            c->corrupt = 1;
            c->state = 0xC6;
            break;
        case 0:
        default:
            c->state = -0x26;
            break;
        }
        return -0x26;
    case -0x27:
        switch (c->mode) {
        case 1:
            c->state = 3;
            break;
        case 4:
            c->state = 0xC0;
            break;
        case 0:
        default:
            c->state = -0x27;
            break;
        }
        return -0x27;
    case -0x25:
        switch (c->mode) {
        case 1:
            c->state = 1;
            break;
        case 0:
        default:
            c->state = -0x25;
            break;
        }
        return -0x25;
    case -0x24:
        switch (c->mode) {
        case 1:
            c->state = 2;
            break;
        case 0:
        default:
            c->state = -0x24;
            break;
        }
        return -0x24;
    case 3:
        c->state = 0xC0;
        return 3;
    case 1:
        c->state = 0xC0;
        return 1;
    case 2:
        c->state = 0xC0;
        return 2;
    case 0:
        c->state = 0xC0;
        return 0;
    }
    OSPanic("MemCard.c", 0x313, "Illegal state in CARDGuide1ReadFile\n");
    return 0;
}

// Fills a save buffer (title, subtitle, banner, icon and payload) and its description.
// CardSaveBufferInit (called by other units under its placeholder name)
void fn_802E14B0(const char* fileName, const char* title, const char* subtitle, int size,
                 int* buf, int dataSize, const void* icon, const void* banner,
                 CardSaveDesc* desc) {
    *buf = 0;
    buf[2] = dataSize;
    buf[1] = 0x204C;
    strncpy((char*)(buf + 3), title, 0x20);
    strncpy((char*)(buf + 0xB), subtitle, 0x20);
    memcpy(buf + 0x613, icon, 0x800);
    memcpy(buf + 0x13, banner, 0x1800);
    strncpy(desc->name, fileName, 0x20);
    desc->size = size;
    desc->data = (u32*)buf;
    desc->bannerFormat = 2;
    desc->commentAddr = 0xC;
    desc->iconAddr = 0x4C;
    desc->iconFormat = 2;
    desc->iconCount = 1;
    desc->iconAnim = 4;
    desc->iconSpeed[0] = 3;
    desc->iconSpeed[1] = 0;
}

// State block of the card manager.  The sub-blocks are the per-operation contexts above.
struct CardMgr {
    int chan;               // 0x00
    int state;              // 0x04
    int result;             // 0x08
    int cardState;          // 0x0C
    int* ext;               // 0x10 (+0x2C: changed flag, +0x28: pointer to a flag word)
    int mode;               // 0x14
    u8 pad18[0x34 - 0x18];
    u8 check[0x70 - 0x34];  // 0x34: check-file context
    u8 pad70[0xA8 - 0x70];
    int unkA8;              // 0xA8
};

// Chooses the next state after the check-file pass.
void CardInitStatCheck(int* m) {
    if (m[0x14 / 4] == 2) {
        m[8 / 4] = CardGuide1CheckFile((CardCheck*)(m + 0x34 / 4), 0);
    } else {
        m[8 / 4] = CardGuide1CheckFile((CardCheck*)(m + 0x34 / 4), 1);
    }
    switch (m[8 / 4]) {
    case 1:
        switch (m[0x14 / 4]) {
        case 1:
            m[4 / 4] = 1;
            break;
        case 3:
            m[4 / 4] = 0xA3;
            break;
        case 2:
            m[4 / 4] = 0xA4;
            break;
        default:
            OSPanic("MemCard.c", 0x1F1, "Bad Command in FUNC_INIT_STAT_CHECK\n");
            break;
        }
        break;
    case 3:
        switch (m[0x14 / 4]) {
        case 1:
            m[4 / 4] = 3;
            break;
        case 3:
            m[4 / 4] = 0xA3;
            break;
        case 2:
            m[4 / 4] = 3;
            break;
        default:
            OSPanic("MemCard.c", 0x208, "Bad Command in FUNC_INIT_STAT_CHECK\n");
            break;
        }
        break;
    case 4:
        m[4 / 4] = 4;
        break;
    case 0:
        m[4 / 4] = 0xA1;
        break;
    case 2:
        m[4 / 4] = 2;
        break;
    case -1:
        m[4 / 4] = 0xA2;
        break;
    }
}

// Top-level card state machine: dispatches to the Fig2 / check / save / read contexts.
// CardGuide1Init (called by other units under its placeholder name)
int fn_802E1728(int* m, int flagB) {
    int r = CARDProbe(m[0]);
    int state;
    if (m[3] != (int)0xDEADF00D && r != m[3]) {
        m[3] = r;
        ((CardSaveDesc*)m[0x2E])->saved = 0;
        ((int*)m[4])[0x2C / 4] = 1;
        if (((int**)m[4])[0x28 / 4] != NULL) {
            *((int**)m[4])[0x28 / 4] = 1;
        }
    }
    m[7] = flagB;
    m[0xF] = flagB;
    m[0x6A] = flagB;
    m[0x2D] = flagB;
    state = m[1];
    switch (state) {
    case 0xA0:
        m[9] = 0xB0;
        m[6] = m[0];
        m[0x10] = 0xD0;
        m[0xD] = m[0];
        m[0x2A] = 0;
        m[0xE] = m[4];
        m[0x2F] = 0xE0;
        m[0x2C] = m[0];
        m[0x2E] = m[4];
        m[0x6B] = 0xC0;
        m[0x68] = m[0];
        m[0x69] = m[4];
        m[2] = -1;
        switch (m[5]) {
        case 1:
            m[1] = 0xA1;
            break;
        case 3:
            m[1] = 0xA3;
            break;
        case 2:
            m[1] = 0xA4;
            break;
        case 0:
            m[1] = 0xA0;
            break;
        }
        break;
    case 0xA1:
        m[2] = CardGuideFig2((CardFig2Ctx*)m);
        switch (m[2]) {
        case 1:
            m[3] = CARDProbe(m[0]);
            if (m[5] == 2) {
                m[1] = 0xA4;
            } else {
                m[1] = 0xA2;
            }
            break;
        case 2:
            if (m[5] == 2) {
                m[1] = 2;
            } else if (m[5] == 3) {
                m[1] = 2;
            } else {
                m[1] = 2;
            }
            break;
        }
        break;
    case 0xA2:
        CardInitStatCheck(m);
        break;
    case 0xA3:
        m[2] = CardGuide1SaveFile((CardSave*)m);
        switch (m[2]) {
        case 1:
            m[1] = 1;
            break;
        case 0:
            m[1] = 0xA1;
            break;
        case -1:
            m[1] = 0xA3;
            break;
        case 2:
            m[1] = 2;
            break;
        case 5:
            m[1] = 5;
            break;
        }
        break;
    case 0xA4:
        m[2] = CardGuide1ReadFile((CardRead*)(m + 0x68));
        switch (m[2]) {
        case 1:
            m[1] = 1;
            break;
        case 3:
            m[1] = 3;
            break;
        case 0:
            m[1] = 0xA1;
            break;
        case -1:
            m[1] = 0xA4;
            break;
        case 2:
            m[1] = 2;
            break;
        }
        break;
    case 1:
        m[1] = 0xA0;
        m[5] = 0;
        return 1;
    case 3:
        m[1] = 0xA0;
        m[5] = 0;
        return 3;
    case 4:
        m[1] = 0xA0;
        m[5] = 0;
        return 4;
    case 0:
        m[1] = 0xA0;
        m[5] = 0;
        return 0;
    case 2:
        m[1] = 0xA1;
        m[5] = 0;
        return 2;
    case 5:
        m[1] = 0xA0;
        m[5] = 0;
        return 5;
    default:
        OSPanic("MemCard.c", 0x164, "Illegal state in CARDGuide1Init\n");
        return 0;
    }
    r = m[2];
    if (r >= 0) {
        r = -1;
    }
    return r;
}

// Detects a card swap; returns 1 when the card state changed.
// CardChanged (called by other units under its placeholder name)
int fn_802E1B38(int* m) {
    int r = CARDProbe(m[0]);
    int old = m[3];

    if (old != (int)0xDEADF00D && r != old) {
        m[3] = r;
        ((CardSaveDesc*)m[0x2E])->saved = 0;
        ((int*)m[4])[0x2C / 4] = 1;
        if (((int**)m[4])[0x28 / 4] != NULL) {
            *((int**)m[4])[0x28 / 4] = 1;
        }
        return 1;
    }
    return 0;
}

// Starts an operation on an idle manager.
// CardStartOp (called by other units under its placeholder name)
int fn_802E1BBC(int* m, int op) {
    if (m[0x14 / 4] != 0) {
        return 0;
    }
    if (m[4 / 4] != 0xA1) {
        m[4 / 4] = 0xA0;
    }
    m[0x14 / 4] = op;
    if (m[0x14 / 4] == 3 && m[4 / 4] != 0xA1) {
        m[4 / 4] = 0xA2;
    }
    return 1;
}

// CardSetBusy (called by other units under its placeholder name)
void fn_802E1C10(int* m) {
    m[0xA8 / 4] = 1;
}

// Resets the state of the sub-machines.
// CardResetStates (called by other units under its placeholder name)
void fn_802E1C1C(int* m) {
    m[4 / 4] = 0xA1;
    m[0x24 / 4] = 0xB0;
    m[0x40 / 4] = 0xD0;
    m[0xBC / 4] = 0xE0;
    m[0x1AC / 4] = 0xC0;
}

// Builds the CRC32 table and sets up the manager for `chan`.
// CardMgrInit (called by other units under its placeholder name)
static inline void CardMakeCrcTable(void) {
    u32 i;
    u32 v;
    u32* p = lbl_804A4AA8;
    for (i = 0; i < 256; i++, p++) {
        int bit;
        v = i << 24;
        for (bit = 0; bit < 8; bit++) {
            if (v & 0x80000000) {
                v = (v << 1) ^ 0x04C11DB7;
            } else {
                v = v << 1;
            }
        }
        *p = v;
    }
}

void fn_802E1C48(int* m, int chan, CardSaveDesc* desc, void* workArea) {
    CardMakeCrcTable();
    m[1] = 0xA0;
    m[5] = 0;
    m[0] = chan;
    m[3] = 0xDEADF00D;
    m[4] = (int)desc;
    ((CardSaveDesc*)m[4])->saved = 0;
    memset(workArea, 0, 0xA000);
    m[10] = (int)workArea;
}

// ---- aim helper behaviour (0x802E1D84-0x802E2F08) ----------------------------------------
// A behaviour block that picks bone targets on a target actor and tells it about them.

extern unsigned char __upper_map[256];
inline int toupper(int c) { return (c == -1) ? -1 : (int)__upper_map[(unsigned char)c]; }

extern "C" int SendMsg(int to, int msg, void* data);

inline void SetVar(int target, u32 hash, int value) {
    QueryMsg m;
    m.hash = hash;
    *(int*)&m.result = value;
    m.unk8 = 0;
    SendMsg(target, 0x41D, &m);
}

struct TargetInfo {
    u8 pad00[0x24];
    int x;                  // 0x24
    int y;                  // 0x28
    int z;                  // 0x2C
};

struct BehData {
    int cur;                // 0x00
    int next;               // 0x04
    int arg;                // 0x08
    int bone[4];            // 0x0C
    float timer;            // 0x1C
};

struct Beh {
    u8 pad00[0x10];
    int state;              // 0x10
    u16 nearMin;            // 0x14
    u16 nearMax;            // 0x16
    u16 farMin;             // 0x18
    u16 farMax;             // 0x1A
    u8 pad1C[0x2C - 0x1C];
    u32 flags;              // 0x2C
    u8 pad30[0x4C - 0x30];
    void (*onState)(void* owner, Beh* beh, int arg);    // 0x4C
    u8 pad50[4];
    BehData* data;          // 0x54
};

struct Actor {
    u8 pad00[0x38];
    int handle;             // 0x38
    u8 pad3C[0x84 - 0x3C];
    Vec3 pos;               // 0x84
    u8 pad90[0xCC - 0x90];
    int model;              // 0xCC
    u8 padD0[0xF0 - 0xD0];
    char* pose;             // 0xF0
    u8 padF4[0x138 - 0xF4];
    float dt;               // 0x138
    u8 pad13C[0x26C - 0x13C];
    int mode;               // 0x26C
    char conds[0x5C8 - 0x270]; // 0x270
    float unk5C8;           // 0x5C8
    u8 pad5CC[0x894 - 0x5CC];
    Beh beh;                // 0x894
    int idA;                // 0x8EC
    int idB;                // 0x8F0
};

struct AimPacket {
    u8 pad00[0x24];
    Vec3 pos;               // 0x24
    Vec3 pos2;              // 0x30
    Vec3 dir;               // 0x3C
    int target;             // 0x48
    float unk4C;            // 0x4C
    float unk50;            // 0x50
    float unk54;            // 0x54
    u8 pad58[4];
    int bone;               // 0x5C
};

int BehTarget(Beh* beh);
TargetInfo* OwnerGetInfo(u32 id);
struct Owner;
float OwnerValue(Owner* owner, void* target);
int OwnerId(Actor* a);
void BehUpdate(Actor* a, Beh* beh);
void BehDone(Beh* beh);
void BehReset(Beh* beh);
int HasCondition(void* flags, int bit);
int ModelFindBone(int model, int bone);
void* VAlloc(int size);
void VFree(void* p);
int AssetFind(u32 a, u32 b);
void ActorGetMatrix(Mtx34* m, const void* actor);
void Mtx34StoreColumn(Mtx34* m, const Vec3* v, int col);
extern "C" {
int rand(void);
float sqrtf(float x);
int fn_800F7C64(int a, u32 hash);
int fn_800FC3B8(int a);
int fn_8003AA9C(int model, int a, int b);
int fn_8003A3F0(int model, char* pose, int anim);
void fn_800A025C(Vec3* out, Mtx34* m, int col);
void fn_800A0168(AimPacket* p, Mtx34* m);
int Fn800F7DEC(int a, int b, u32 hash, int c, void* d);
void Fn800F7F5C(float f, int a, int b, u32 hash, int c, void* d);
}
extern u32 lbl_803C6318[4];        // gAimBoneNames
struct AimState {
    void (*enter)(Actor* a, Beh* beh);
    void (*exit)(Actor* a, Beh* beh);
    int (*update)(Actor* a, void* b);
};
extern AimState lbl_803C6328[8];      // gAimStates
extern float lbl_804D3DB8;           // gAimDirFast
extern float lbl_804D3DBC;           // gAimThreshA
extern float lbl_804D3DC0;           // gAimThreshB
extern float lbl_804D3DC4;           // gAimThreshC

static inline void AimNormalize(Vec3* v) {
    float ax = v->x < 0.0f ? -v->x : v->x;
    float ay = v->y < 0.0f ? -v->y : v->y;
    float az = v->z < 0.0f ? -v->z : v->z;
    if (!(ax > 1.1920929e-07f) && !(ay > 1.1920929e-07f) && !(az > 1.1920929e-07f)) {
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
    } else {
        float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
        v->x *= inv;
        v->y *= inv;
        v->z *= inv;
    }
}

// Aims `p` from the actor's bone at the target's position (offset up by `up`).
int AimPacketBuild(float up, Actor* a, AimPacket* p) {
    TargetInfo* t;
    Mtx34 m;
    Vec3 d;
    Vec3 rx;
    Vec3 rz;
    Vec3 up3;
    Vec3 fwd;
    char* bones;
    int pose;
    int tx, ty, tz, tzu;

    BehTarget(&a->beh);
    t = OwnerGetInfo(BehTarget(&a->beh));
    if (t == NULL) {
        return 0;
    }
    p->target = (int)t;
    p->unk4C = a->unk5C8;
    if (fn_800F7C64(a->idA, 0x20A5AA68) > 0 || fn_800FC3B8(0x12) != 0) {
        p->unk4C = p->unk4C * 1.5f;
    }
    tx = t->x;
    ty = t->y;
    tz = t->z;
    tzu = (int)((float)tz + 250.0f);
    pose = fn_8003A3F0(a->model, a->pose, fn_8003AA9C(a->model, 0, 0));
    ActorGetMatrix(&m, (void*)(pose + p->bone * 0x30));
    p->pos2.x = m.m[0][3];
    p->pos2.y = m.m[1][3];
    p->pos2.z = m.m[2][3];
    p->pos.x = m.m[0][3];
    p->pos.y = m.m[1][3];
    p->pos.z = m.m[2][3];
    {
        float* bp = (float*)(pose + p->bone * 0x30 + 0x24);
        d.x = (float)(tx - (int)bp[0]);
        d.y = (float)(ty - (int)bp[1]);
        d.z = (float)((tzu + (int)up) - (int)bp[2]);
    }
    AimNormalize(&d);
    ActorGetMatrix(&m, (void*)pose);
    fn_800A025C(&rx, &m, 0);
    fn_800A025C(&rz, &m, 2);
    rz.x = rx.y * d.z - rx.z * d.y;
    rz.y = rx.z * d.x - rx.x * d.z;
    rz.z = rx.x * d.y - rx.y * d.x;
    rx.x = d.y * rz.z - d.z * rz.y;
    rx.y = d.z * rz.x - d.x * rz.z;
    rx.z = d.x * rz.y - d.y * rz.x;
    Mtx34StoreColumn(&m, &rx, 0);
    Mtx34StoreColumn(&m, &d, 1);
    Mtx34StoreColumn(&m, &rz, 2);
    p->unk54 = 0.0f;
    switch (a->mode) {
    case 0:
        p->unk50 = 0.0f;
        break;
    case 1:
        p->unk50 = 0.33f;
        break;
    case 2:
        p->unk50 = 0.67f;
        break;
    case 3:
        p->unk50 = 1.0f;
        break;
    }
    p->dir = d;
    fn_800A0168(p, &m);
    return 1;
}

static inline void BehSelectRange(Actor* a, Beh* beh, int hasInfo) {
    float dist;
    beh->flags = 0;
    if (!HasCondition(a->conds, 9) || !HasCondition(a->conds, 10) || !HasCondition(a->conds, 0xB)) {
        if (beh->state == 0) {
            beh->flags |= 1;
            beh->flags |= 2;
        }
        if (BehTarget(beh) != -1) {
            TargetInfo* t = OwnerGetInfo(BehTarget(beh));
            if (t != NULL) {
                dist = OwnerValue((Owner*)a, t);
                if (dist >= (float)beh->nearMin && dist <= (float)beh->nearMax) {
                    beh->flags |= 4;
                }
                if (dist >= (float)beh->farMin && dist <= (float)beh->farMax) {
                    beh->flags |= 8;
                }
                if (beh->flags == 0) {
                    if (dist >= (float)beh->nearMin) {
                        beh->flags = 0x80;
                    } else {
                        beh->flags = 0x40;
                    }
                }
            }
        }
    }
}

void AimBehUpdate(Actor* a, void* behArg) {
    BehData* d;
    if (behArg == NULL) {
        return;
    }
    Beh* beh = (Beh*)behArg;
    d = beh->data;
    BehUpdate(a, beh);
    BehSelectRange(a, beh, 0);
    d->timer -= a->dt;
    if (d->timer <= 0.0f) {
        int id = OwnerId(a);
        if (Fn800F7DEC(a->idA, a->idB, 0xF829DB93, id, 0) == 0x4A3E183) {
            int i;
            for (i = 0; i < 4; i++) {
                int bone = d->bone[i];
                if (bone != -1) {
                    AimPacket pk;
                    d->bone[i] = -1;
                    pk.bone = bone;
                    if (AimPacketBuild(0.0f, a, &pk)) {
                        Fn800F7F5C(0.0f, a->idA, a->idB, 0xF829DB93, OwnerId(a), &pk);
                    }
                }
                SetVar(a->handle, 0x42E653B, -1);
                d->next = 0;
            }
        }
    }
}

void AimBehScan(Actor* a, void* behArg) {
    if (behArg == NULL) {
        return;
    }
    Beh* beh = (Beh*)behArg;
    BehUpdate(a, beh);
    BehSelectRange(a, beh, 0);
}

void AimBehNop1(void) {
}

void AimBehNop2(void) {
}

void AimBehPick(Actor* a, Beh* beh) {
    BehData* d;
    Vec3 dir;
    int n;
    int i;
    int j;
    TargetInfo* t;
    if (beh == NULL) {
        return;
    }
    d = beh->data;
    BehDone(beh);
    BehTarget(&a->beh);
    t = OwnerGetInfo(BehTarget(&a->beh));
    if (t == NULL) {
        d->next = 0;
        return;
    }
    dir.x = (float)t->x - a->pos.x;
    dir.y = (float)t->y - a->pos.y;
    dir.z = (float)t->z - a->pos.z;
    AimNormalize(&dir);
    memset(d->bone, 0xFF, 0x10);
    {
        float r = (float)rand() / 32767.0f;
        if (r >= lbl_804D3DC4) {
            if (r >= lbl_804D3DC4 + lbl_804D3DC0) {
                if (r >= lbl_804D3DBC + lbl_804D3DC4 + lbl_804D3DC0) {
                    n = 1;
                } else {
                    n = 2;
                }
            } else {
                n = 3;
            }
        } else {
            n = 4;
        }
    }
    for (i = n; i-- > 0;) {
        float best = -1.1f;
        for (j = 0; j < 4; j++) {
            Mtx34 m;
            Vec3 col;
            int bone;
            float dot;
            QueryMsg q;
            q.unk8 = 0;
            SendMsg(a->handle, 0x411, &q);
            ActorGetMatrix(&m, &q);
            fn_800A025C(&col, &m, 1);
            dot = dir.z * col.z + dir.x * col.x + dir.y * col.y;
            bone = ModelFindBone(a->model, lbl_803C6318[j]);
            if (best < dot && d->bone[0] != bone && d->bone[1] != bone && d->bone[2] != bone &&
                d->bone[3] != bone) {
                d->bone[i] = bone;
                best = dot;
            }
        }
        SetVar(a->handle, 0x42E653B, d->bone[i]);
        d->timer = lbl_804D3DB8;
    }
}

void AimBehReset(void* unused, Actor* a) {
    BehData* d;
    if (a != NULL) {
        d = ((Beh*)a)->data;
        d->next = 0;
        d->arg = 0;
        BehDone((Beh*)a);
    }
}

// AimBehFalse (called by other units under its placeholder name)
int fn_802E29F0(void) {
    return 0;
}

static inline void AimEnter(Actor* a, BehData* d) {
    if (lbl_803C6328[d->cur].enter != NULL) {
        lbl_803C6328[d->cur].enter(a, &a->beh);
    }
}

// AimBehMsg (called by other units under its placeholder name)
int fn_802E29F8(Actor* a, Beh* beh, int msg) {
    BehData* d;
    if (beh == NULL) {
        return 0;
    }
    d = beh->data;
    if (msg == 1) {
        d->next = 4;
        d->arg = 1;
        if (d->cur == 0) {
            if (lbl_803C6328[0].exit != NULL) {
                lbl_803C6328[0].exit(a, &a->beh);
            }
            d->cur = d->next;
            a->beh.state = d->next;
            if (a->beh.onState != NULL) {
                a->beh.onState(a, &a->beh, d->arg);
            }
            AimEnter(a, d);
        }
    } else if (msg < 1) {
        if (msg >= 0) {
            d->next = 0;
            d->arg = 0;
            if (lbl_803C6328[d->cur].exit != NULL) {
                lbl_803C6328[d->cur].exit(a, &a->beh);
            }
            d->cur = d->next;
            a->beh.state = d->next;
            if (a->beh.onState != NULL) {
                a->beh.onState(a, &a->beh, d->arg);
            }
            AimEnter(a, d);
        }
    } else if (msg == 0x1B83833F) {
        if (lbl_803C6328[d->cur].exit != NULL) {
            lbl_803C6328[d->cur].exit(a, &a->beh);
        }
        d->cur = d->next;
        a->beh.state = d->next;
        if (a->beh.onState != NULL) {
            a->beh.onState(a, &a->beh, d->arg);
        }
        AimEnter(a, d);
    }
    return 1;
}

// AimBehTick (called by other units under its placeholder name)
int fn_802E2C30(Actor* a, Beh* beh) {
    BehData* d;
    if (beh == NULL) {
        return 0;
    }
    d = beh->data;
    if (HasCondition(a->conds, 9) || HasCondition(a->conds, 10) || HasCondition(a->conds, 0xB)) {
        BehReset(beh);
        BehDone(beh);
    } else {
        if (lbl_803C6328[d->cur].update != NULL) {
            lbl_803C6328[d->cur].update(a, beh);
        }
        if (d->next != d->cur) {
            if (lbl_803C6328[d->cur].exit != NULL) {
                lbl_803C6328[d->cur].exit(a, (Beh*)beh);
            }
            d->cur = d->next;
            beh->state = d->next;
            if (beh->onState != NULL) {
                beh->onState(a, beh, d->arg);
            }
            if (lbl_803C6328[d->cur].enter != NULL) {
                lbl_803C6328[d->cur].enter(a, (Beh*)beh);
            }
        }
    }
    return 1;
}

// AimBehFree (called by other units under its placeholder name)
int fn_802E2D98(void* unused, Beh* beh) {
    if (beh == NULL) {
        return 0;
    }
    VFree(beh->data);
    return 1;
}

// AimBehInit (called by other units under its placeholder name)
int fn_802E2DD0(Actor* a, Beh* beh) {
    BehData* d;
    if (beh == NULL) {
        return 0;
    }
    if (a == NULL) {
        return 0;
    }
    d = (BehData*)VAlloc(0x20);
    if (d == NULL) {
        beh->data = NULL;
        return 0;
    }
    beh->data = d;
    beh->state = 0;
    d->cur = 0;
    d->next = 0;
    d->arg = 0;
    if (lbl_803C6328[d->cur].enter != NULL) {
        lbl_803C6328[d->cur].enter(a, beh);
    }
    lbl_803C6318[0] = AssetFind(0xF1754BF2, 0x25357BEE);
    lbl_803C6318[1] = AssetFind(0xF1754BF2, 0x7E9E82);
    lbl_803C6318[2] = AssetFind(0xF1754BF2, 0xB49CC4C1);
    lbl_803C6318[3] = AssetFind(0xF1754BF2, 0x824BB112);
    return 1;
}
