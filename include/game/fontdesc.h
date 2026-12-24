#ifndef GAME_FONTDESC_H
#define GAME_FONTDESC_H

// Payload of message 0x6000 to the font object (0x3D000000): create a text item.
struct FontDesc {
    int unk0;          // 0x00
    int target;        // 0x04
    int unk8;          // 0x08
    int layer;         // 0x0C
    int id;            // 0x10
    const char* name;  // 0x14
    float scale;       // 0x18
    int a;             // 0x1C
    int b;             // 0x20
    int c;             // 0x24
    int d;             // 0x28
    int e;             // 0x2C
    int handle;        // 0x30
};

#endif
